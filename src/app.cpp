// SPDX-License-Identifier: GPL-2.0-only
#include "app.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>

#include "log.h"

namespace fpvwin {

namespace {

int64_t steady_ms() {
  using clk = std::chrono::steady_clock;
  return std::chrono::duration_cast<std::chrono::milliseconds>(clk::now().time_since_epoch()).count();
}

double steady_s() { return steady_ms() * 1e-3; }

}  // namespace

App *App::s_instance = nullptr;

App::App() = default;

App::~App() { shutdown(); }

void App::log_sink_trampoline(kp::LogLevel lvl, const char *line) {
  if (s_instance) s_instance->append_log(lvl, line);
}

std::string App::timestamp_str() {
  const auto t_c = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
  std::tm tm_buf{};
  localtime_s(&tm_buf, &t_c);
  char stamp[32];
  std::snprintf(stamp, sizeof(stamp), "%04d%02d%02d-%02d%02d%02d", tm_buf.tm_year + 1900, tm_buf.tm_mon + 1,
                tm_buf.tm_mday, tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec);
  return stamp;
}

std::string App::recordings_dir() const {
  auto dir = std::filesystem::path(Settings::config_dir()) / "recordings";
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  return dir.string();
}

void App::init_logging() {
  s_instance = this;
  _log_path = (std::filesystem::path(Settings::config_dir()) / "fpv_for_windows.log").string();
  {
    std::lock_guard<std::mutex> lk(_log_m);
    _log_file = std::fopen(_log_path.c_str(), "a");
  }
  kp::set_log_sink(&App::log_sink_trampoline);
  KP_LOGI("FPV for Windows ready");
}

void App::append_log(kp::LogLevel lvl, const char *line) {
  std::lock_guard<std::mutex> lk(_log_m);
  const auto now = std::chrono::system_clock::now();
  const auto t_c = std::chrono::system_clock::to_time_t(now);
  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
  std::tm tm_buf{};
  localtime_s(&tm_buf, &t_c);
  static constexpr char kTag[] = {'D', 'I', 'W', 'E'};
  const char tag = kTag[std::clamp(static_cast<int>(lvl), 0, 3)];
  char prefix[32];
  std::snprintf(prefix, sizeof(prefix), "%02d:%02d:%02d.%03lld %c ", tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec,
                static_cast<long long>(ms), tag);
  std::string full = std::string(prefix) + (line ? line : "");
  if (_log_file) {
    std::fprintf(_log_file, "%s\n", full.c_str());
    std::fflush(_log_file);
  }
  _log_ring.push_back(std::move(full));
  while (_log_ring.size() > 300) _log_ring.pop_front();
}

bool App::init(HWND hwnd, int width, int height) {
  init_logging();
  _settings.load();
  sidebar_open = _settings.sidebar_open;
  spectrum_dock_open = _settings.spectrum_dock_open;

  if (!_renderer.init(hwnd, width, height)) {
    KP_LOGE("Direct3D 11 initialization failed");
    return false;
  }

  // Forward completed frames to DVR recorder when recording
  _renderer.set_full_frame_callback([this](const uint8_t *rgbx, int w, int h) {
    if (_dvr.is_recording()) _dvr.push_frame(rgbx, w, h);
  });

  _radio = std::make_unique<kp::Radio>([this](const kp::Frame &f) { _renderer.post_frame(f); });
  update_card_label();
  apply_picture_settings();
  apply_signal_settings(false);

  _worker_stop = false;
  _usb_worker = std::thread(&App::usb_worker_loop, this);
  return true;
}

void App::shutdown() {
  _replay.stop();
  _dvr.stop();
  if (_wake_locked) {
    SetThreadExecutionState(ES_CONTINUOUS);
    _wake_locked = false;
  }
  _worker_stop = true;
  if (_usb_worker.joinable()) _usb_worker.join();
  if (_radio) {
    _radio->close();
    _radio.reset();
  }
  _renderer.set_full_frame_callback(nullptr);
  _renderer.shutdown();
  _settings.sidebar_open = sidebar_open;
  _settings.spectrum_dock_open = spectrum_dock_open;
  _settings.save();
  kp::set_log_sink(nullptr);
  s_instance = nullptr;
  std::lock_guard<std::mutex> lk(_log_m);
  if (_log_file) {
    std::fclose(_log_file);
    _log_file = nullptr;
  }
}

void App::on_resize(int width, int height) { _renderer.resize(width, height); }

void App::on_usb_device_change() {
  _rescan_now = true;
  _retry_after_ms = 0;
}

void App::select_adapter(int idx) {
  _selected_adapter = std::max(0, idx);
  request_connect();
}

void App::usb_worker_loop() {
  while (!_worker_stop.load()) {
    do_connect_step();
    for (int i = 0; i < 10 && !_worker_stop.load(); ++i) {
      if (_rescan_now.load()) break;
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }
}

void App::do_connect_step() {
  const int64_t now = steady_ms();

  if (_radio && _radio->is_open()) {
    if (!_want_connected.load()) {
      KP_LOGI("usb: closing adapter by user request");
      _radio->close();
      _renderer.clear();
      std::lock_guard<std::mutex> lk(_usb_m);
      _link_state = LinkState::NoAdapter;
      _link_detail = "Getrennt";
      return;
    }
    if (_radio->dead()) {
      KP_LOGW("usb: radio stopped/wedged; reopening adapter");
      _renderer.hold_picture(4500);
      {
        std::lock_guard<std::mutex> lk(_usb_m);
        _link_state = LinkState::Reopening;
        _link_detail = "USB-Verbindung wird neu gestartet...";
      }
      _radio->close();
      _retry_after_ms = now + 800;
      _rescan_now = false;
      return;
    }
    return;
  }

  if (!_want_connected.load()) return;

  const bool force_scan = _rescan_now.exchange(false);
  if (!force_scan && now < _retry_after_ms) return;

  auto devs = UsbMonitor::scan_adapters();
  {
    std::lock_guard<std::mutex> lk(_usb_m);
    _adapters = devs;
  }

  if (devs.empty()) {
    _failures = 0;
    std::lock_guard<std::mutex> lk(_usb_m);
    if (_switch_deadline_ms > now) {
      _link_state = LinkState::SwitchingUsb3;
      _link_detail = "Adapter startet im USB-3-Modus neu...";
      _retry_after_ms = now + 350;
    } else {
      _switch_deadline_ms = 0;
      _link_state = LinkState::NoAdapter;
      _link_detail = "Kein Realtek RTL8812BU/8822BU-Adapter erkannt.";
      _retry_after_ms = now + 1000;
    }
    return;
  }

  const int sel_idx = _selected_adapter.load();
  const UsbAdapterInfo *pick = nullptr;
  if (sel_idx >= 0 && sel_idx < static_cast<int>(devs.size())) {
    pick = &devs[sel_idx];
  } else {
    pick = &devs[0];
    for (const auto &d : devs) {
      if (d.winusb_ok && d.superspeed) { pick = &d; break; }
      if (d.winusb_ok && !pick->winusb_ok) pick = &d;
    }
  }

  if (!pick->winusb_ok) {
    std::lock_guard<std::mutex> lk(_usb_m);
    _link_state = LinkState::NeedsWinUsb;
    _link_detail = pick->label + " gefunden, aber Zugriff verweigert (" + pick->open_error +
                   "). Bitte WinUSB-Treiber mit Zadig installieren.";
    _retry_after_ms = now + 2000;
    return;
  }

  const bool force_u3 = _want_usb3_force.exchange(false);
  if (!pick->superspeed && (force_u3 || _switch_attempts < 2)) {
    std::string sw_status;
    {
      std::lock_guard<std::mutex> lk(_usb_m);
      _link_state = LinkState::SwitchingUsb3;
      _link_detail = "Schalte " + pick->label + " auf USB 3 (SuperSpeed) um...";
    }
    const bool req = UsbMonitor::request_usb3(*pick, sw_status, force_u3);
    KP_LOGI("usb3 switch: %s", sw_status.c_str());
    ++_switch_attempts;
    if (req) {
      _switch_deadline_ms = now + 5000;
      _retry_after_ms = now + 800;
      return;
    }
    if (!force_u3 && sw_status.find("already_tried") != std::string::npos) {
      std::lock_guard<std::mutex> lk(_usb_m);
      _link_state = LinkState::Usb2Only;
      _link_detail = "Adapter läuft auf USB 2. Video benötigt einen direkten USB-3-Port/Kabel ohne USB-2-Hub.";
      _retry_after_ms = now + 3000;
      return;
    }
  }

  {
    std::lock_guard<std::mutex> lk(_usb_m);
    _link_state = (_failures > 0) ? LinkState::Reopening : LinkState::Opening;
    _link_detail = "Initialisiere " + pick->label + " (~5 s)...";
  }

  try {
    _radio->open(-1);
    _failures = 0;
    _switch_attempts = 0;
    _switch_deadline_ms = 0;
    {
      std::lock_guard<std::mutex> lk(_usb_m);
      _link_state = _radio->superspeed() ? LinkState::Running : LinkState::Usb2Only;
      _link_detail = pick->label + (_radio->superspeed() ? " (USB 3 SuperSpeed)" : " (USB 2 - eingeschränkt)");
    }
    _need_radio_up_ui = true;
  } catch (const std::exception &e) {
    ++_failures;
    KP_LOGE("usb: open failed (%d): %s", _failures, e.what());
    {
      std::lock_guard<std::mutex> lk(_usb_m);
      _link_state = LinkState::Failed;
      _link_detail = std::string("Öffnen fehlgeschlagen: ") + e.what();
    }
    _retry_after_ms = now + (_failures < 3 ? 1500 : 4000);
  }
}

void App::on_radio_opened() {
  _keeping_up.radio_up();
  _last_banks_seen = -1;
  _last_banks_moved_ms = steady_ms();
  apply_picture_settings();
  apply_signal_settings(false);
  _radio->set_conceal(_dbg_conceal);
  _radio->set_app_gain(_dbg_app_gain);
  _radio->set_blind_spot_repair_debug(_dbg_dc_allow);

  if (_renderer.test_card_on()) _renderer.set_test_card(false);
  if (_replay.is_playing()) _replay.stop();

  if (_sweep_wanted && spectrum_dock_open) {
    update_sweep_span();
  } else if (_settings.channel_mhz > 0) {
    _radio->watch(_settings.channel_mhz * 1e6);
  } else {
    _radio->scan(0.0);
  }
}

void App::update_wake_lock() {
  const bool active = (_status.open && (_status.mode == RadioMode::Watch || _status.mode == RadioMode::Scan ||
                                        _status.mode == RadioMode::Sweep)) ||
                      _dvr.is_recording() || _renderer.test_card_on() || _replay.is_playing();
  if (active != _wake_locked) {
    _wake_locked = active;
    if (active) SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED);
    else SetThreadExecutionState(ES_CONTINUOUS);
  }
}

void App::tick() {
  const int64_t now = steady_ms();
  if (_need_radio_up_ui.exchange(false)) {
    on_radio_opened();
  }
  poll_radio(now);
  update_wake_lock();
}

void App::poll_radio(int64_t now_ms) {
  if (!_radio || !_radio->is_open()) {
    _status = RadioStatusData{};
    _status.open = false;
    _cpu_behind = false;
    return;
  }

  if (now_ms - _last_status_poll_ms >= 200) {
    _last_status_poll_ms = now_ms;
    _status = parse_radio_status(_radio->status_json());

    if (!_status.pilots.empty()) {
      _found.clear();
      for (const auto &p : _status.pilots) {
        _found.push_back(FoundPilot{p.mhz, p.name, p.snr_db, p.std_name});
      }
      std::sort(_found.begin(), _found.end(), [](const FoundPilot &a, const FoundPilot &b) {
        return a.snr_db > b.snr_db;
      });
    }

    if (_prev_mode == RadioMode::Scan && _status.mode == RadioMode::Watch) {
      _no_video_found = _found.empty();
      if (_status.watch_hz > 0) {
        const double mhz = _status.watch_hz * 1e-6;
        auto ch = nearest_channel(mhz, _settings.band, kSameChannelMhz);
        _settings.choose(ch, mhz);
        _settings.save();
        update_card_label();
      }
    } else if (_status.mode == RadioMode::Scan) {
      _no_video_found = false;
    }
    _prev_mode = _status.mode;

    const bool watching = (_status.mode == RadioMode::Watch);
    _cpu_behind = _keeping_up.update(_status, watching, now_ms);

    if (_status.banks >= 0 && _status.banks != _last_banks_seen) {
      _last_banks_seen = _status.banks;
      _last_banks_moved_ms = now_ms;
    }
  }

  const bool need_spec = spectrum_dock_open || (_status.mode == RadioMode::Sweep);
  if (need_spec && (now_ms - _last_spec_poll_ms >= 100)) {
    _last_spec_poll_ms = now_ms;
    const Plan pl = plan_for(_settings.spectrum_system, _settings.band, _settings.dji_model);
    _spectrum = parse_spectrum(_radio->spectrum_json(pl.span_lo * 1e6, pl.span_hi * 1e6));
    if (_spectrum.valid && !_spectrum.empty() && _settings.spectrum_waterfall &&
        (_status.mode == RadioMode::Sweep || _status.mode == RadioMode::Scan)) {
      float top_db = 40.0f;
      for (float v : _spectrum.db)
        if (!std::isnan(v) && v > top_db) top_db = std::ceil(v / 10.0f) * 10.0f;
      _renderer.push_waterfall_row(_spectrum.db.data(), static_cast<int>(_spectrum.db.size()), top_db);
    }
  }

  const bool need_full = channel_matrix_open || (_status.mode == RadioMode::Scan) || (_status.mode == RadioMode::Sweep);
  if (need_full && (now_ms - _last_full_spec_poll_ms >= 250)) {
    _last_full_spec_poll_ms = now_ms;
    _full_spectrum = parse_spectrum(_radio->spectrum_json(kLowSpanLo * 1e6, kMainSpanHi * 1e6));
  }
}

void App::render_video(const CanvasRect &video_rect) { _renderer.begin_frame(_settings, video_rect); }

void App::present() { _renderer.end_frame(_settings.vsync); }

void App::update_card_label() {
  if (_settings.channel_mhz <= 0) {
    _renderer.set_card_label("");
    return;
  }
  auto ch = nearest_channel(_settings.channel_mhz, _settings.band, kSameChannelMhz);
  if (ch.has_value()) _renderer.set_card_label(ch->name());
  else _renderer.set_card_label(std::to_string(_settings.channel_mhz));
}

void App::tune_channel(const Channel &ch) { tune_mhz(static_cast<double>(ch.mhz), ch); }

void App::tune_band_slot(int ch_1_to_8) {
  auto chs = channels_of(_settings.band);
  const int idx = std::clamp(ch_1_to_8 - 1, 0, static_cast<int>(chs.size()) - 1);
  tune_channel(chs[idx]);
}

void App::step_channel(int delta) {
  auto chs = channels_of(_settings.band);
  int cur = 0;
  for (int i = 0; i < static_cast<int>(chs.size()); ++i) {
    if (chs[i].mhz == _settings.channel_mhz) { cur = i; break; }
  }
  const int next = (cur + delta + static_cast<int>(chs.size())) % static_cast<int>(chs.size());
  tune_channel(chs[next]);
}

void App::tune_mhz(double mhz, const std::optional<Channel> &ch) {
  _sweep_wanted = false;
  _no_video_found = false;
  _settings.choose(ch.has_value() ? ch : nearest_channel(mhz, _settings.band, kSameChannelMhz), mhz);
  _settings.save();
  update_card_label();
  if (_renderer.test_card_on()) _renderer.set_test_card(false);
  if (_replay.is_playing()) _replay.stop();
  if (_radio && _radio->is_open()) {
    _renderer.clear();
    _radio->watch(mhz * 1e6);
  }
}

void App::start_scan() {
  _sweep_wanted = false;
  _no_video_found = false;
  _found.clear();
  if (_renderer.test_card_on()) _renderer.set_test_card(false);
  if (_replay.is_playing()) _replay.stop();
  if (_radio && _radio->is_open()) {
    _renderer.clear();
    _radio->scan(_settings.channel_mhz > 0 ? _settings.channel_mhz * 1e6 : 0.0);
  } else {
    show_toast("Kein Adapter verbunden – Scan benötigt angeschlossenen USB-3-Adapter.");
  }
}

void App::toggle_sweep(bool on) {
  _sweep_wanted = on;
  if (!_radio || !_radio->is_open()) {
    if (on) show_toast("Kein Adapter verbunden – Spektrum-Sweep benötigt angeschlossenen Adapter.");
    return;
  }
  if (on) {
    _renderer.clear_waterfall();
    update_sweep_span();
  } else {
    if (_settings.channel_mhz > 0) _radio->watch(_settings.channel_mhz * 1e6);
    else _radio->idle();
  }
}

void App::update_sweep_span() {
  if (!_radio || !_radio->is_open()) return;
  const Plan pl = plan_for(_settings.spectrum_system, _settings.band, _settings.dji_model);
  _renderer.clear();
  _radio->sweep(pl.span_lo * 1e6, pl.span_hi * 1e6);
}

void App::stop_radio_activity() {
  _sweep_wanted = false;
  if (_radio && _radio->is_open()) _radio->idle();
}

void App::apply_signal_settings(bool retune_if_needed) {
  if (!_radio) return;
  bool need_retune = false;
  if (_radio->set_watch_rate(_settings.rate40 ? 1 : 2)) need_retune = true;
  if (_radio->set_gain(_settings.gain_auto ? -1.0 : static_cast<double>(_settings.gain_db))) need_retune = true;
  if (_radio->set_offset_tuning(_settings.offset_tune)) need_retune = true;
  _radio->set_diversity(_settings.diversity);
  _radio->set_blind_spot_repair(_settings.blind_spot_repair);
  if (retune_if_needed && need_retune && _radio->is_open() && _status.mode == RadioMode::Watch &&
      _settings.channel_mhz > 0) {
    _radio->watch(_settings.channel_mhz * 1e6);
  }
}

void App::apply_picture_settings() {
  kp::PictureOpts p;
  p.comb = _settings.comb;
  p.smooth_lines = _settings.smooth_lines;
  p.strips = !_settings.vsync;
  if (_radio) _radio->set_picture(p);
  _replay.set_picture(p);
}

void App::save_settings() {
  _settings.sidebar_open = sidebar_open;
  _settings.spectrum_dock_open = spectrum_dock_open;
  _settings.save();
}

void App::request_connect() {
  _want_connected = true;
  _switch_attempts = 0;
  _failures = 0;
  _retry_after_ms = 0;
  _rescan_now = true;
}

void App::request_disconnect() {
  _want_connected = false;
  _rescan_now = true;
}

void App::request_usb3_switch(bool force) {
  _want_connected = true;
  _want_usb3_force = force;
  _switch_attempts = 0;
  _retry_after_ms = 0;
  _rescan_now = true;
}

void App::toggle_dvr() {
  if (_dvr.is_recording()) {
    const std::string p = _dvr.current_path();
    const uint64_t n = _dvr.frames_written();
    _dvr.stop();
    show_toast("DVR gespeichert (" + std::to_string(n) + " Frames): " +
                   std::filesystem::path(p).filename().string(),
               4.0);
    return;
  }
  const int w = _renderer.preview_width() > 0 ? _renderer.preview_width() : 720;
  const int h = _renderer.preview_height() > 0 ? _renderer.preview_height() : 576;
  const int fps = (_status.video.locked && _status.video.fps > 20.0)
                      ? std::clamp(static_cast<int>(std::lround(_status.video.fps)), 25, 60)
                      : 30;
  const std::string path = (std::filesystem::path(recordings_dir()) / ("dvr-" + timestamp_str() + ".mp4")).string();
  if (_dvr.start(path, w, h, fps)) {
    show_toast("DVR-Aufnahme gestartet: " + std::filesystem::path(path).filename().string(), 3.0);
  } else {
    show_toast("DVR-Fehler: " + _dvr.last_error(), 4.0);
  }
}

void App::take_screenshot() {
  std::vector<uint8_t> rgbx;
  int w = 0, h = 0;
  if (!_renderer.copy_snapshot(rgbx, w, h)) {
    show_toast("Kein Bild für Screenshot verfügbar.");
    return;
  }
  const std::string path = (std::filesystem::path(recordings_dir()) / ("shot-" + timestamp_str() + ".png")).string();
  std::string err;
  if (DvrRecorder::save_png(path, rgbx.data(), w, h, &err)) {
    KP_LOGI("screenshot saved -> %s", path.c_str());
    show_toast("Screenshot gespeichert: " + std::filesystem::path(path).filename().string(), 3.5);
  } else {
    show_toast("Screenshot fehlgeschlagen: " + err, 4.0);
  }
}

void App::open_recordings_folder() {
  const std::string dir = recordings_dir();
  ShellExecuteA(nullptr, "open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void App::open_zadig_website() {
  ShellExecuteA(nullptr, "open", "https://zadig.akeo.ie/", nullptr, nullptr, SW_SHOWNORMAL);
}

void App::open_device_manager() {
  ShellExecuteA(nullptr, "open", "devmgmt.msc", nullptr, nullptr, SW_SHOWNORMAL);
}

void App::open_iq_replay_dialog(HWND owner) {
  wchar_t file_buf[MAX_PATH]{};
  OPENFILENAMEW ofn{};
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = owner;
  ofn.lpstrFilter = L"IQ-Aufnahmen (*.cs16)\0*.cs16\0Alle Dateien (*.*)\0*.*\0";
  ofn.lpstrFile = file_buf;
  ofn.nMaxFile = MAX_PATH;
  ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
  if (!GetOpenFileNameW(&ofn)) return;

  const int n = WideCharToMultiByte(CP_UTF8, 0, file_buf, -1, nullptr, 0, nullptr, nullptr);
  if (n <= 1) return;
  std::string path(static_cast<size_t>(n - 1), '\0');
  WideCharToMultiByte(CP_UTF8, 0, file_buf, -1, path.data(), n, nullptr, nullptr);

  if (_radio && _radio->is_open()) {
    _sweep_wanted = false;
    _radio->idle();
  }
  if (_renderer.test_card_on()) _renderer.set_test_card(false);
  _renderer.clear();

  kp::PictureOpts p;
  p.comb = _settings.comb;
  p.smooth_lines = _settings.smooth_lines;
  p.strips = !_settings.vsync;

  if (_replay.start(path, [this](const kp::Frame &f) { _renderer.post_frame(f); }, p)) {
    show_toast("IQ-Wiedergabe gestartet: " + _replay.status_summary(), 3.5);
  } else {
    show_toast("Konnte .cs16-Datei nicht öffnen.");
  }
}

void App::stop_iq_replay() {
  _replay.stop();
  _renderer.clear();
  show_toast("IQ-Wiedergabe gestoppt.");
}

void App::set_test_card(bool on) {
  if (on) {
    if (_replay.is_playing()) _replay.stop();
    if (_radio && _radio->is_open()) {
      _sweep_wanted = false;
      _radio->idle();
    }
  }
  _renderer.set_test_card(on);
  show_toast(on ? "Testbild aktiviert (30 fps, kein Adapter erforderlich)" : "Testbild deaktiviert");
}

void App::start_stream_test(int rate_sel, double seconds) {
  if (!_radio || !_radio->is_open()) {
    show_toast("Kein Adapter verbunden – USB-Stream-Test benötigt Adapter.");
    return;
  }
  _sweep_wanted = false;
  _renderer.clear();
  _radio->stream_test(rate_sel, seconds);
  show_toast("USB-Stream-Test gestartet...");
}

void App::start_iq_recording(double seconds) {
  if (!_radio || !_radio->is_open()) {
    show_toast("Kein Adapter verbunden – IQ-Aufnahme benötigt laufenden Kanal.");
    return;
  }
  const std::string prefix = (std::filesystem::path(recordings_dir()) / ("rec-" + timestamp_str())).string();
  _radio->record(seconds, prefix);
  show_toast("IQ-Aufnahme (" + std::to_string(static_cast<int>(seconds)) + " s) -> " + prefix + ".cs16", 4.5);
}

void App::set_debug_conceal(bool on) {
  _dbg_conceal = on;
  if (_radio) _radio->set_conceal(on);
}
void App::set_debug_app_gain(bool on) {
  _dbg_app_gain = on;
  if (_radio) _radio->set_app_gain(on);
}
void App::set_debug_dc_allow(bool on) {
  _dbg_dc_allow = on;
  if (_radio) _radio->set_blind_spot_repair_debug(on);
}

LinkState App::link_state() const {
  std::lock_guard<std::mutex> lk(_usb_m);
  return _link_state;
}

std::string App::link_headline() const {
  switch (link_state()) {
    case LinkState::NoAdapter: return "Kein Adapter";
    case LinkState::NeedsWinUsb: return "WinUSB-Treiber fehlt";
    case LinkState::SwitchingUsb3: return "Wechsle zu USB 3...";
    case LinkState::Usb2Only: return "Nur USB 2 erkannt";
    case LinkState::Opening: return "Starte Radio...";
    case LinkState::Reopening: return "Starte Radio neu...";
    case LinkState::Running: return "Bereit";
    case LinkState::Failed: return "Adapter-Problem";
  }
  return "";
}

std::string App::link_detail() const {
  std::lock_guard<std::mutex> lk(_usb_m);
  return _link_detail;
}

std::vector<UsbAdapterInfo> App::adapters() const {
  std::lock_guard<std::mutex> lk(_usb_m);
  return _adapters;
}

void App::show_toast(const std::string &msg, double duration_s) {
  _toast = msg;
  _toast_until_s = steady_s() + duration_s;
}

std::string App::current_toast() const {
  if (_toast.empty() || steady_s() > _toast_until_s) return {};
  return _toast;
}

std::vector<std::string> App::recent_logs() const {
  std::lock_guard<std::mutex> lk(_log_m);
  return {_log_ring.begin(), _log_ring.end()};
}

}  // namespace fpvwin
