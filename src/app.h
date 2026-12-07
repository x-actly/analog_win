// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "channels.h"
#include "d3d_renderer.h"
#include "dvr_recorder.h"
#include "iq_replay.h"
#include "log.h"
#include "radio.h"
#include "settings.h"
#include "status_parse.h"
#include "usb_monitor.h"

namespace fpvwin {

enum class LinkState {
  NoAdapter,
  NeedsWinUsb,
  SwitchingUsb3,
  Usb2Only,
  Opening,
  Running,
  Reopening,
  Failed,
};

struct FoundPilot {
  double mhz = 0.0;
  std::string name;
  float snr_db = 0.0f;
  std::string std_name;
};

class App {
 public:
  App();
  ~App();

  bool init(HWND hwnd, int width, int height);
  void shutdown();
  void on_resize(int width, int height);
  void on_usb_device_change();

  // Main-thread per-frame tick (polls status/spectrum, updates waterfall & wake-lock)
  void tick();
  void render_video(const CanvasRect &video_rect);
  void present();

  // Tuning & Scan
  void tune_channel(const Channel &ch);
  void tune_mhz(double mhz, const std::optional<Channel> &ch = std::nullopt);
  void tune_band_slot(int ch_1_to_8);
  void step_channel(int delta);
  void start_scan();
  void toggle_sweep(bool on);
  void update_sweep_span();
  void stop_radio_activity();

  void apply_signal_settings(bool retune_if_needed = true);
  void apply_picture_settings();
  void save_settings();

  // Connection & Adapter controls
  void request_connect();
  void request_disconnect();
  void request_usb3_switch(bool force = false);
  void select_adapter(int idx);
  int selected_adapter() const { return _selected_adapter.load(); }

  // DVR MP4 Recording & PNG Screenshots
  void toggle_dvr();
  bool is_dvr_recording() const { return _dvr.is_recording(); }
  double dvr_elapsed_s() const { return _dvr.elapsed_seconds(); }
  uint64_t dvr_frames() const { return _dvr.frames_written(); }
  void take_screenshot();
  void open_recordings_folder();
  void open_zadig_website();
  void open_device_manager();

  // Offline .cs16 IQ Replay
  void open_iq_replay_dialog(HWND owner);
  void stop_iq_replay();
  bool is_iq_replaying() const { return _replay.is_playing(); }
  float iq_replay_progress() const { return _replay.progress(); }
  std::string iq_replay_summary() const { return _replay.status_summary(); }
  bool iq_replay_loop() const { return _replay.loop(); }
  void set_iq_replay_loop(bool on) { _replay.set_loop(on); }

  // Tools / Diagnostics
  void set_test_card(bool on);
  bool test_card_on() const { return _renderer.test_card_on(); }
  void start_stream_test(int rate_sel, double seconds);
  void start_iq_recording(double seconds);

  // Debug switches
  void set_debug_conceal(bool on);
  void set_debug_app_gain(bool on);
  void set_debug_dc_allow(bool on);
  bool debug_conceal() const { return _dbg_conceal; }
  bool debug_app_gain() const { return _dbg_app_gain; }
  bool debug_dc_allow() const { return _dbg_dc_allow; }

  // Accessors
  Settings &settings() { return _settings; }
  const Settings &settings() const { return _settings; }
  D3DRenderer &renderer() { return _renderer; }

  LinkState link_state() const;
  std::string link_headline() const;
  std::string link_detail() const;
  std::vector<UsbAdapterInfo> adapters() const;

  const RadioStatusData &status() const { return _status; }
  const SpectrumData &spectrum() const { return _spectrum; }
  const SpectrumData &full_spectrum() const { return _full_spectrum; }
  const std::vector<FoundPilot> &found_pilots() const { return _found; }
  bool scan_found_nothing() const { return _no_video_found; }
  bool cpu_behind() const { return _cpu_behind; }

  void show_toast(const std::string &msg, double duration_s = 3.2);
  std::string current_toast() const;

  std::vector<std::string> recent_logs() const;
  std::string log_path() const { return _log_path; }
  std::string recordings_dir() const;

  bool sidebar_open = true;
  bool spectrum_dock_open = false;
  bool channel_matrix_open = false;
  bool ui_visible = true;
  bool fullscreen = false;

  std::function<void(bool)> on_fullscreen_toggle;

 private:
  void init_logging();
  void append_log(kp::LogLevel lvl, const char *line);
  void usb_worker_loop();
  void do_connect_step();
  void on_radio_opened();
  void update_card_label();
  void poll_radio(int64_t now_ms);
  void update_wake_lock();
  static std::string timestamp_str();

  static App *s_instance;
  static void log_sink_trampoline(kp::LogLevel lvl, const char *line);

  Settings _settings;
  D3DRenderer _renderer;
  DvrRecorder _dvr;
  IqReplay _replay;
  std::unique_ptr<kp::Radio> _radio;
  KeepingUp _keeping_up;

  // USB / connection state
  mutable std::mutex _usb_m;
  LinkState _link_state = LinkState::NoAdapter;
  std::string _link_detail;
  std::vector<UsbAdapterInfo> _adapters;
  std::atomic<int> _selected_adapter{0};
  std::atomic<bool> _worker_stop{false};
  std::atomic<bool> _want_connected{true};
  std::atomic<bool> _rescan_now{true};
  std::atomic<bool> _want_usb3_force{false};
  std::atomic<bool> _need_radio_up_ui{false};
  std::thread _usb_worker;
  int _switch_attempts = 0;
  int64_t _switch_deadline_ms = 0;
  int64_t _retry_after_ms = 0;
  int _failures = 0;

  // Polled state
  RadioStatusData _status;
  SpectrumData _spectrum;
  SpectrumData _full_spectrum;
  std::vector<FoundPilot> _found;
  RadioMode _prev_mode = RadioMode::Unknown;
  bool _no_video_found = false;
  bool _cpu_behind = false;
  int64_t _last_status_poll_ms = 0;
  int64_t _last_spec_poll_ms = 0;
  int64_t _last_full_spec_poll_ms = 0;
  int64_t _last_banks_moved_ms = 0;
  int64_t _last_banks_seen = -1;
  bool _sweep_wanted = false;
  bool _wake_locked = false;

  // Toast
  std::string _toast;
  double _toast_until_s = 0.0;

  // Debug flags
  bool _dbg_conceal = true;
  bool _dbg_app_gain = true;
  bool _dbg_dc_allow = true;

  // Logging
  mutable std::mutex _log_m;
  FILE *_log_file = nullptr;
  std::string _log_path;
  std::deque<std::string> _log_ring;
};

}  // namespace fpvwin
