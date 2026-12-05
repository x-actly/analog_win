// SPDX-License-Identifier: GPL-2.0-only
#include "ui.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace fpvwin {

namespace {

// Studio Graphite + Telemetry Amber / Emerald desktop palette (distinct from Android/mobile styling)
constexpr ImVec4 kAmber = {0.94f, 0.64f, 0.16f, 1.0f};
constexpr ImVec4 kAmberSoft = {0.82f, 0.53f, 0.12f, 1.0f};
constexpr ImVec4 kEmerald = {0.16f, 0.80f, 0.46f, 1.0f};
constexpr ImVec4 kRed = {0.93f, 0.30f, 0.32f, 1.0f};
constexpr ImVec4 kViolet = {0.66f, 0.54f, 0.98f, 1.0f};
constexpr ImVec4 kMuted = {0.60f, 0.63f, 0.69f, 1.0f};
constexpr ImVec4 kText = {0.93f, 0.94f, 0.96f, 1.0f};

void muted_note(const char *txt) {
  ImGui::PushStyleColor(ImGuiCol_Text, kMuted);
  ImGui::TextWrapped("%s", txt);
  ImGui::PopStyleColor();
}

bool desktop_segmented(const char *id, const std::vector<std::string> &labels, int &selected) {
  bool changed = false;
  ImGui::PushID(id);
  const float avail = ImGui::GetContentRegionAvail().x;
  const int n = static_cast<int>(labels.size());
  const float gap = 3.0f;
  const float w = std::max(32.0f, (avail - gap * (n - 1)) / std::max(1, n));
  for (int i = 0; i < n; ++i) {
    if (i > 0) ImGui::SameLine(0.0f, gap);
    const bool active = (i == selected);
    if (active) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.84f, 0.54f, 0.11f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.94f, 0.63f, 0.16f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.74f, 0.46f, 0.08f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.08f, 0.09f, 1.0f));
    } else {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.175f, 0.21f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.24f, 0.29f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.19f, 0.21f, 0.25f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_Text, kText);
    }
    if (ImGui::Button(labels[i].c_str(), ImVec2(w, 26.0f))) {
      if (selected != i) {
        selected = i;
        changed = true;
      }
    }
    ImGui::PopStyleColor(4);
  }
  ImGui::PopID();
  return changed;
}

}  // namespace

void Ui::apply_theme() {
  ImGuiStyle &s = ImGui::GetStyle();
  s.WindowRounding = 0.0f;
  s.ChildRounding = 5.0f;
  s.FrameRounding = 4.0f;
  s.PopupRounding = 5.0f;
  s.TabRounding = 4.0f;
  s.GrabRounding = 3.0f;
  s.ScrollbarRounding = 4.0f;
  s.WindowPadding = ImVec2(10.0f, 8.0f);
  s.FramePadding = ImVec2(8.0f, 4.0f);
  s.ItemSpacing = ImVec2(7.0f, 6.0f);
  s.WindowBorderSize = 1.0f;
  s.FrameBorderSize = 1.0f;
  s.ScrollbarSize = 11.0f;

  ImVec4 *c = s.Colors;
  c[ImGuiCol_Text] = kText;
  c[ImGuiCol_TextDisabled] = ImVec4(0.46f, 0.49f, 0.55f, 1.00f);
  c[ImGuiCol_WindowBg] = ImVec4(0.105f, 0.114f, 0.137f, 1.00f);
  c[ImGuiCol_ChildBg] = ImVec4(0.125f, 0.137f, 0.165f, 1.00f);
  c[ImGuiCol_PopupBg] = ImVec4(0.12f, 0.13f, 0.16f, 0.98f);
  c[ImGuiCol_Border] = ImVec4(0.20f, 0.22f, 0.27f, 1.00f);
  c[ImGuiCol_FrameBg] = ImVec4(0.155f, 0.168f, 0.204f, 1.00f);
  c[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.22f, 0.265f, 1.00f);
  c[ImGuiCol_FrameBgActive] = ImVec4(0.24f, 0.26f, 0.315f, 1.00f);
  c[ImGuiCol_Button] = ImVec4(0.175f, 0.19f, 0.23f, 1.00f);
  c[ImGuiCol_ButtonHovered] = ImVec4(0.23f, 0.25f, 0.305f, 1.00f);
  c[ImGuiCol_ButtonActive] = ImVec4(0.84f, 0.54f, 0.11f, 1.00f);
  c[ImGuiCol_CheckMark] = kAmber;
  c[ImGuiCol_SliderGrab] = kAmber;
  c[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.74f, 0.28f, 1.00f);
  c[ImGuiCol_Header] = ImVec4(0.175f, 0.19f, 0.23f, 1.00f);
  c[ImGuiCol_HeaderHovered] = ImVec4(0.23f, 0.25f, 0.30f, 1.00f);
  c[ImGuiCol_HeaderActive] = ImVec4(0.27f, 0.30f, 0.36f, 1.00f);
  c[ImGuiCol_Tab] = ImVec4(0.13f, 0.14f, 0.175f, 1.00f);
  c[ImGuiCol_TabHovered] = ImVec4(0.22f, 0.24f, 0.29f, 1.00f);
  c[ImGuiCol_TabSelected] = ImVec4(0.22f, 0.24f, 0.29f, 1.00f);
  c[ImGuiCol_TabSelectedOverline] = kAmber;
  c[ImGuiCol_Separator] = ImVec4(0.21f, 0.23f, 0.28f, 1.00f);
  c[ImGuiCol_PlotHistogram] = kAmber;
  c[ImGuiCol_TableHeaderBg] = ImVec4(0.145f, 0.158f, 0.192f, 1.00f);
  c[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
  c[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.025f);
  c[ImGuiCol_TableBorderLight] = ImVec4(0.20f, 0.22f, 0.27f, 0.70f);
}

int Ui::bars_for_snr(float snr_db) {
  if (snr_db >= 24.0f) return 4;
  if (snr_db >= 16.0f) return 3;
  if (snr_db >= 9.0f) return 2;
  if (snr_db >= 3.0f) return 1;
  return 0;
}

void Ui::draw_signal_bars(ImDrawList *dl, float x, float y, float w, float h, int bars, unsigned col_on,
                          unsigned col_off) {
  const float gap = 2.0f;
  const float bw = (w - gap * 3.0f) / 4.0f;
  for (int i = 0; i < 4; ++i) {
    const float bh = h * (0.28f + 0.24f * i);
    const float bx = x + i * (bw + gap);
    const float by = y + (h - bh);
    dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, y + h), (i < bars) ? col_on : col_off, 1.0f);
  }
}

CanvasRect Ui::compute_video_rect(const App &app, int win_w, int win_h) const {
  const float fw = static_cast<float>(win_w);
  const float fh = static_cast<float>(win_h);
  if (!app.ui_visible) return CanvasRect{0.0f, 0.0f, fw, fh};

  const float top = kTopBarH;
  const float bot = kStatusBarH + (app.spectrum_dock_open ? kSpectrumH : 0.0f);
  const float right = app.sidebar_open ? std::min(kSidebarW, fw * 0.42f) : 0.0f;
  return CanvasRect{0.0f, top, std::max(0.0f, fw - right), std::max(0.0f, fh - top - bot)};
}

void Ui::draw(App &app, int win_w, int win_h) {
  const CanvasRect canvas = compute_video_rect(app, win_w, win_h);
  if (app.ui_visible) {
    draw_top_toolbar(app, win_w);
    draw_bottom_statusbar(app, win_w, win_h);
    if (app.sidebar_open) draw_right_inspector(app, win_w, win_h);
    if (app.spectrum_dock_open) draw_bottom_spectrum_dock(app, win_w, win_h);
    if (app.channel_matrix_open) draw_channel_matrix(app, canvas);
  }
  draw_canvas_overlays(app, canvas);
}

void Ui::draw_top_toolbar(App &app, int win_w) {
  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(static_cast<float>(win_w), kTopBarH), ImGuiCond_Always);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 7.0f));
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.088f, 0.095f, 0.114f, 1.0f));

  ImGuiWindowFlags fl = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
  if (ImGui::Begin("##TopToolbar", nullptr, fl)) {
    auto &s = app.settings();
    const auto &st = app.status();
    const auto ls = app.link_state();

    // Brand + clickable Status Badge
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(kAmber, "FPV");
    ImGui::SameLine(0.0f, 4.0f);
    ImGui::TextUnformatted("for Windows");
    ImGui::SameLine(0.0f, 12.0f);

    ImVec4 badge_col = kMuted;
    if (app.test_card_on()) badge_col = kAmber;
    else if (st.open && st.video.locked) badge_col = kEmerald;
    else if (ls == LinkState::Running) badge_col = kEmerald;
    else if (ls == LinkState::Opening || ls == LinkState::Reopening || ls == LinkState::SwitchingUsb3) badge_col = kAmber;
    else if (ls == LinkState::NeedsWinUsb || ls == LinkState::Failed || ls == LinkState::Usb2Only) badge_col = kRed;

    const std::string badge_txt = app.test_card_on() ? "TESTBILD"
                                                     : (st.open ? (st.video.locked ? "LIVE" : "BEREIT")
                                                                : app.link_headline());
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(badge_col.x * 0.22f, badge_col.y * 0.22f, badge_col.z * 0.22f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(badge_col.x * 0.34f, badge_col.y * 0.34f, badge_col.z * 0.34f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, badge_col);
    if (ImGui::Button(badge_txt.c_str(), ImVec2(0.0f, 26.0f))) {
      app.sidebar_open = true;
      _select_inspector_tab = 2;  // jump directly to USB & Diagnose tab
    }
    ImGui::PopStyleColor(3);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\nKlicken für USB- & Treiber-Details", app.link_detail().c_str());

    ImGui::SameLine(0.0f, 12.0f);
    ImGui::TextDisabled("|");
    ImGui::SameLine(0.0f, 12.0f);

    // Quick Band Combo
    const auto &bands = all_bands();
    int bidx = band_index(s.band);
    ImGui::SetNextItemWidth(108.0f);
    if (ImGui::BeginCombo("##TopBand", bands[bidx].label)) {
      for (int i = 0; i < static_cast<int>(bands.size()); ++i) {
        if (ImGui::Selectable(bands[i].label, i == bidx)) {
          s.band = bands[i].code;
          s.save();
          if (st.open && st.mode == RadioMode::Sweep && s.spectrum_system == ChannelSystem::Analog) {
            app.update_sweep_span();
          }
        }
      }
      ImGui::EndCombo();
    }

    ImGui::SameLine(0.0f, 4.0f);
    if (ImGui::Button("<", ImVec2(26.0f, 26.0f))) app.step_channel(-1);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Vorheriger Kanal ([)");

    ImGui::SameLine(0.0f, 3.0f);
    auto chs = channels_of(s.band);
    std::string cur_ch_label = (s.channel_mhz > 0) ? (std::to_string(s.channel_mhz) + " MHz") : "Kanal wählen";
    for (const auto &c : chs) {
      if (c.mhz == s.channel_mhz) {
        cur_ch_label = c.name() + " · " + std::to_string(c.mhz) + " MHz";
        break;
      }
    }
    ImGui::SetNextItemWidth(132.0f);
    if (ImGui::BeginCombo("##TopCh", cur_ch_label.c_str())) {
      for (const auto &c : chs) {
        std::string item = c.name() + "  (" + std::to_string(c.mhz) + " MHz)";
        if (ImGui::Selectable(item.c_str(), c.mhz == s.channel_mhz)) app.tune_channel(c);
      }
      ImGui::EndCombo();
    }

    ImGui::SameLine(0.0f, 3.0f);
    if (ImGui::Button(">", ImVec2(26.0f, 26.0f))) app.step_channel(+1);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Nächster Kanal (])");

    ImGui::SameLine(0.0f, 10.0f);
    const bool scanning = (st.open && st.mode == RadioMode::Scan);
    if (scanning) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.76f, 0.44f, 0.10f, 1.0f));
      if (ImGui::Button("Scan stoppen (S)", ImVec2(0.0f, 26.0f))) app.stop_radio_activity();
      ImGui::PopStyleColor();
    } else {
      if (ImGui::Button("Band-Scan (S)", ImVec2(0.0f, 26.0f))) app.start_scan();
    }

    ImGui::SameLine(0.0f, 6.0f);
    {
      const size_t n_found = app.found_pilots().size();
      char mbtn[48];
      if (n_found > 0) std::snprintf(mbtn, sizeof(mbtn), "Alle Kanäle (%zu) (C)", n_found);
      else std::snprintf(mbtn, sizeof(mbtn), "Alle Kanäle (C)");
      if (app.channel_matrix_open) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.84f, 0.54f, 0.11f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.08f, 0.09f, 1.0f));
      } else if (n_found > 0) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.34f, 0.22f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, kEmerald);
      }
      if (ImGui::Button(mbtn, ImVec2(0.0f, 26.0f))) app.channel_matrix_open = !app.channel_matrix_open;
      if (app.channel_matrix_open || n_found > 0) ImGui::PopStyleColor(2);
      if (ImGui::IsItemHovered()) ImGui::SetTooltip("Alle 6 Bänder & 48 Kanäle mit Signalanzeige öffnen (C)");
    }

    ImGui::SameLine(0.0f, 6.0f);
    if (app.spectrum_dock_open) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.84f, 0.54f, 0.11f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.08f, 0.09f, 1.0f));
    }
    if (ImGui::Button("Spektrum (G)", ImVec2(0.0f, 26.0f))) {
      app.spectrum_dock_open = !app.spectrum_dock_open;
      if (!app.spectrum_dock_open && st.open && st.mode == RadioMode::Sweep) app.toggle_sweep(false);
    }
    if (app.spectrum_dock_open) ImGui::PopStyleColor(2);

    // Right-aligned desktop layout controls
    const float right_group_w = 340.0f;
    const float avail_x = ImGui::GetWindowWidth() - right_group_w - 10.0f;
    if (avail_x > ImGui::GetCursorPosX() + 10.0f) ImGui::SameLine(avail_x);
    else ImGui::SameLine(0.0f, 12.0f);

    if (app.test_card_on()) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.55f, 0.34f, 1.0f));
      if (ImGui::Button("Testbild: AN", ImVec2(92.0f, 26.0f))) app.set_test_card(false);
      ImGui::PopStyleColor();
    } else {
      if (ImGui::Button("Testbild", ImVec2(76.0f, 26.0f))) app.set_test_card(true);
    }

    ImGui::SameLine(0.0f, 5.0f);
    if (ImGui::Button(app.sidebar_open ? "Leiste aus" : "Leiste ein", ImVec2(84.0f, 26.0f))) {
      app.sidebar_open = !app.sidebar_open;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Rechten Inspector ein-/ausblenden (Tab / M)");

    ImGui::SameLine(0.0f, 5.0f);
    if (ImGui::Button("UI aus", ImVec2(58.0f, 26.0f))) app.ui_visible = false;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Alle Leisten ausblenden (H)");

    ImGui::SameLine(0.0f, 5.0f);
    if (ImGui::Button(app.fullscreen ? "Fenster" : "Vollbild", ImVec2(72.0f, 26.0f))) {
      if (app.on_fullscreen_toggle) app.on_fullscreen_toggle(!app.fullscreen);
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Vollbild umschalten (F11 / Alt+Enter / Doppelklick)");
  }
  ImGui::End();
  ImGui::PopStyleColor();
  ImGui::PopStyleVar();
}

void Ui::draw_bottom_statusbar(App &app, int win_w, int win_h) {
  ImGui::SetNextWindowPos(ImVec2(0.0f, static_cast<float>(win_h) - kStatusBarH), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(static_cast<float>(win_w), kStatusBarH), ImGuiCond_Always);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 4.0f));
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.082f, 0.088f, 0.106f, 1.0f));

  ImGuiWindowFlags fl = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
  if (ImGui::Begin("##StatusBar", nullptr, fl)) {
    const auto &st = app.status();
    const auto &s = app.settings();
    const auto lat = app.renderer().latency();

    if (st.open) {
      ImGui::TextColored(st.usb3 ? kEmerald : kRed, "%s", st.usb3 ? "USB 3" : "USB 2");
      ImGui::SameLine(0.0f, 10.0f);
      ImGui::TextDisabled("|");
      ImGui::SameLine(0.0f, 10.0f);

      if (st.mode == RadioMode::Watch) {
        ImGui::TextColored(st.video.locked ? kEmerald : kAmber, "%s%s %.0f fps",
                           st.video.std_name.empty() ? "Suche Sync..." : st.video.std_name.c_str(),
                           (st.video.locked && !st.video.colour) ? " S/W" : "", st.video.fps);
        ImGui::SameLine(0.0f, 12.0f);
        if (st.snr_db.has_value()) {
          ImGui::Text("SNR %.1f dB", *st.snr_db);
          ImGui::SameLine(0.0f, 12.0f);
        }
        ImGui::Text("Gain %.0f dB (%s)", st.gain_db, st.gain_auto ? "Auto" : "Man");
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::Text("%.0f MS/s", st.watch_msps);
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::TextColored(st.load() > 0.85 ? kAmber : kMuted, "CPU %.0f%%", st.load() * 100.0);
      } else if (st.mode == RadioMode::Scan) {
        ImGui::TextColored(kAmber, "Band-Scan: Schritt %d / %d (%zu gefunden)", st.scan_step,
                           std::max(1, st.scan_steps), app.found_pilots().size());
      } else if (st.mode == RadioMode::Sweep) {
        ImGui::TextColored(kAmber, "Spektrum-Sweep aktiv (%d Durchläufe)", app.spectrum().sweeps);
      } else if (st.mode == RadioMode::Test) {
        ImGui::TextColored(kAmber, "USB-Test: %.0f MS/s · %lld/%lld Blöcke · %lld Lücken",
                           st.test.rate_msps, static_cast<long long>(st.test.banks),
                           static_cast<long long>(st.test.expected), static_cast<long long>(st.test.seq_gaps));
      } else {
        ImGui::TextColored(kMuted, "Adapter bereit (Idle)");
      }
    } else {
      ImGui::TextColored(app.link_state() == LinkState::NeedsWinUsb ? kRed : kMuted, "%s",
                         app.link_detail().c_str());
    }

    // Right side: Latency + Monitor Hz + Vsync indicator
    char right_buf[128];
    if (lat.valid) {
      std::snprintf(right_buf, sizeof(right_buf), "Latenz %.1f / %.1f ms  |  %.0f Hz  |  %s",
                    lat.top_ms, lat.bottom_ms, lat.refresh_hz,
                    s.vsync ? "Vsync" : (lat.tearing ? "Low-Latency (Tearing)" : "Low-Latency"));
    } else {
      std::snprintf(right_buf, sizeof(right_buf), "%.0f Hz  |  %s", lat.refresh_hz,
                    s.vsync ? "Vsync" : (lat.tearing ? "Low-Latency (Tearing)" : "Low-Latency"));
    }
    const float rw = ImGui::CalcTextSize(right_buf).x;
    const float rx = ImGui::GetWindowWidth() - rw - 12.0f;
    if (rx > ImGui::GetCursorPosX() + 16.0f) {
      ImGui::SameLine(rx);
      ImGui::TextColored(kMuted, "%s", right_buf);
    }
  }
  ImGui::End();
  ImGui::PopStyleColor();
  ImGui::PopStyleVar();
}

void Ui::draw_right_inspector(App &app, int win_w, int win_h) {
  const float sw = std::min(kSidebarW, win_w * 0.42f);
  const float sh = std::max(100.0f, static_cast<float>(win_h) - kTopBarH - kStatusBarH);
  ImGui::SetNextWindowPos(ImVec2(static_cast<float>(win_w) - sw, kTopBarH), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(sw, sh), ImGuiCond_Always);

  ImGuiWindowFlags fl = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
  if (ImGui::Begin("##RightInspector", nullptr, fl)) {
    if (ImGui::BeginTabBar("##InspectorTabs", ImGuiTabBarFlags_FittingPolicyResizeDown)) {
      auto tab_flags = [&](int idx) {
        return (_select_inspector_tab == idx) ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
      };
      if (ImGui::BeginTabItem("Empfänger", nullptr, tab_flags(0))) {
        draw_inspector_receiver(app);
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("Bild & VR", nullptr, tab_flags(1))) {
        draw_inspector_picture_view(app);
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("USB & Tools", nullptr, tab_flags(2))) {
        draw_inspector_usb_tools(app);
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("Tasten", nullptr, tab_flags(3))) {
        draw_inspector_shortcuts();
        ImGui::EndTabItem();
      }
      _select_inspector_tab = -1;
      ImGui::EndTabBar();
    }
  }
  ImGui::End();
}

void Ui::draw_inspector_receiver(App &app) {
  auto &s = app.settings();
  const auto &st = app.status();

  // ---- Section 1: Channels & Band Scan ----
  if (ImGui::CollapsingHeader("Kanäle & Band-Scan", ImGuiTreeNodeFlags_DefaultOpen)) {
    const auto &bands = all_bands();
    int bidx = band_index(s.band);
    {
      // Band buttons with green dot indicator if any channel in that band has a detected signal
      const float avail_b = ImGui::GetContentRegionAvail().x;
      const int nb = static_cast<int>(bands.size());
      const float bgap = 3.0f;
      const float bw = std::max(32.0f, (avail_b - bgap * (nb - 1)) / std::max(1, nb));
      for (int bi = 0; bi < nb; ++bi) {
        if (bi > 0) ImGui::SameLine(0.0f, bgap);
        const bool active = (bi == bidx);
        bool band_has_sig = false;
        for (const auto &c : channels_of(bands[bi].code)) {
          for (const auto &fp : app.found_pilots()) {
            if (std::fabs(fp.mhz - c.mhz) < kSameChannelMhz) { band_has_sig = true; break; }
          }
          if (!band_has_sig && st.open && st.mode == RadioMode::Watch && st.video.locked &&
              std::fabs(s.channel_mhz - c.mhz) < 1.5) {
            band_has_sig = true;
          }
          if (band_has_sig) break;
        }
        if (active) {
          ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.84f, 0.54f, 0.11f, 1.0f));
          ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.94f, 0.63f, 0.16f, 1.0f));
          ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.08f, 0.09f, 1.0f));
        } else {
          ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.175f, 0.21f, 1.0f));
          ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.24f, 0.29f, 1.0f));
          ImGui::PushStyleColor(ImGuiCol_Text, kText);
        }
        const ImVec2 bp0 = ImGui::GetCursorScreenPos();
        std::string bcode(1, bands[bi].code);
        if (ImGui::Button((bcode + "##b" + std::to_string(bi)).c_str(), ImVec2(bw, 26.0f))) {
          s.band = bands[bi].code;
          s.save();
          if (st.open && st.mode == RadioMode::Sweep && s.spectrum_system == ChannelSystem::Analog) {
            app.update_sweep_span();
          }
        }
        ImGui::PopStyleColor(3);
        if (band_has_sig) {
          ImGui::GetWindowDrawList()->AddCircleFilled(
              ImVec2(bp0.x + bw - 6.0f, bp0.y + 6.0f), 3.2f,
              active ? IM_COL32(16, 48, 26, 255) : IM_COL32(38, 215, 118, 255));
        }
      }
    }
    ImGui::TextColored(kMuted, "%s", bands[band_index(s.band)].label);
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 104.0f);
    if (ImGui::SmallButton("Alle 48 Kanäle")) app.channel_matrix_open = !app.channel_matrix_open;

    // Compact 2x4 Desktop Channel Grid
    auto chs = channels_of(s.band);
    const float avail = ImGui::GetContentRegionAvail().x;
    const float gap = 5.0f;
    const float cw = (avail - gap * 3.0f) / 4.0f;
    const float ch_h = 46.0f;

    for (int i = 0; i < 8; ++i) {
      if (i % 4 != 0) ImGui::SameLine(0.0f, gap);
      const auto &ch = chs[i];
      const bool chosen = (s.channel_mhz == ch.mhz);
      float best_snr = -1.0f;
      for (const auto &fp : app.found_pilots()) {
        if (std::fabs(fp.mhz - ch.mhz) < kSameChannelMhz) best_snr = std::max(best_snr, fp.snr_db);
      }
      const int bars = (best_snr >= 0.0f) ? bars_for_snr(best_snr) : 0;

      ImGui::PushID(i);
      if (chosen) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.84f, 0.54f, 0.11f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.94f, 0.63f, 0.16f, 1.0f));
      } else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.155f, 0.17f, 0.205f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.21f, 0.23f, 0.28f, 1.0f));
      }
      const ImVec2 p0 = ImGui::GetCursorScreenPos();
      if (ImGui::Button("##ch", ImVec2(cw, ch_h))) app.tune_channel(ch);
      ImGui::PopStyleColor(2);

      ImDrawList *dl = ImGui::GetWindowDrawList();
      const ImU32 name_col = chosen ? IM_COL32(18, 20, 24, 255) : IM_COL32(236, 240, 246, 255);
      const ImU32 freq_col = chosen ? IM_COL32(36, 30, 18, 230) : IM_COL32(150, 160, 175, 255);
      dl->AddText(ImVec2(p0.x + 8.0f, p0.y + 6.0f), name_col, ch.name().c_str());
      char fb[16];
      std::snprintf(fb, sizeof(fb), "%d", ch.mhz);
      dl->AddText(ImVec2(p0.x + 8.0f, p0.y + 24.0f), freq_col, fb);
      if (bars > 0) {
        draw_signal_bars(dl, p0.x + cw - 24.0f, p0.y + 8.0f, 17.0f, 11.0f, bars,
                         chosen ? IM_COL32(20, 24, 28, 230) : IM_COL32(38, 205, 118, 255),
                         IM_COL32(80, 88, 100, 100));
      }
      ImGui::PopID();
    }

    // Scan Progress / Found Pilots Table
    const bool scanning = (st.open && st.mode == RadioMode::Scan);
    if (scanning) {
      const float frac = (st.scan_steps > 0) ? static_cast<float>(st.scan_step) / st.scan_steps : 0.0f;
      char prog[64];
      std::snprintf(prog, sizeof(prog), "Scanne %d / %d...", st.scan_step, std::max(1, st.scan_steps));
      ImGui::ProgressBar(frac, ImVec2(-1.0f, 18.0f), prog);
    }

    const auto &found = app.found_pilots();
    if (!found.empty()) {
      ImGui::Spacing();
      if (ImGui::BeginTable("##FoundTable", 4,
                            ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Kanal", ImGuiTableColumnFlags_WidthFixed, 54.0f);
        ImGui::TableSetupColumn("MHz", ImGuiTableColumnFlags_WidthFixed, 56.0f);
        ImGui::TableSetupColumn("Norm", ImGuiTableColumnFlags_WidthFixed, 52.0f);
        ImGui::TableSetupColumn("SNR", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        for (size_t i = 0; i < found.size(); ++i) {
          const auto &fp = found[i];
          auto ch = nearest_channel(fp.mhz, s.band, kSameChannelMhz);
          ImGui::TableNextRow();
          ImGui::TableSetColumnIndex(0);
          std::string lbl = ch ? ch->name() : fp.name;
          if (ImGui::Selectable((lbl + "##f" + std::to_string(i)).c_str(), false,
                                ImGuiSelectableFlags_SpanAllColumns)) {
            app.tune_mhz(fp.mhz, ch);
          }
          ImGui::TableSetColumnIndex(1);
          ImGui::Text("%.0f", fp.mhz);
          ImGui::TableSetColumnIndex(2);
          ImGui::TextUnformatted(fp.std_name.empty() ? "—" : fp.std_name.c_str());
          ImGui::TableSetColumnIndex(3);
          ImGui::TextColored(kEmerald, "%.1f dB", fp.snr_db);
        }
        ImGui::EndTable();
      }
    } else if (app.scan_found_nothing()) {
      ImGui::TextColored(kAmber, "Kein analoges Signal beim Scan gefunden.");
    }
  }

  ImGui::Spacing();

  // ---- Section 2: RF / Diversity / Gain ----
  if (ImGui::CollapsingHeader("HF-Empfang & Diversity", ImGuiTreeNodeFlags_DefaultOpen)) {
    ImGui::Text("Abtastrate");
    int rate_idx = s.rate40 ? 1 : 0;
    if (desktop_segmented("##Rate", {"20 MS/s", "40 MS/s"}, rate_idx)) {
      s.rate40 = (rate_idx == 1);
      s.save();
      app.apply_signal_settings(true);
    }
    if (st.fallback) {
      ImGui::TextColored(kAmber, "Fallback auf 20 MS/s aktiv (Dropouts bei 40 MS/s).");
    }

    ImGui::Spacing();
    ImGui::Text("Antennen-Diversity");
    int div_idx = (s.diversity == kp::Diversity::Off) ? 0 : (s.diversity == kp::Diversity::Best) ? 1 : 2;
    if (desktop_segmented("##Div", {"Off (A)", "Best", "Combine"}, div_idx)) {
      s.diversity = (div_idx == 0) ? kp::Diversity::Off : (div_idx == 1) ? kp::Diversity::Best : kp::Diversity::Combine;
      s.save();
      app.apply_signal_settings(false);
    }
    if (st.antennas.present && st.mode == RadioMode::Watch) {
      if (ImGui::BeginTable("##AntTable", 3, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextColored(kMuted, "Ant A");
        ImGui::Text("%.1f dB", st.antennas.snr_a);
        ImGui::TableSetColumnIndex(1);
        ImGui::TextColored(kMuted, "Ant B");
        ImGui::Text("%.1f dB", st.antennas.snr_b);
        ImGui::TableSetColumnIndex(2);
        if (st.antennas.diversity == kp::Diversity::Combine) {
          ImGui::TextColored(kEmerald, "Kombiniert");
          ImGui::TextColored(kEmerald, "%.1f dB", st.antennas.snr_c);
        } else {
          ImGui::TextColored(kEmerald, "Aktiv");
          ImGui::TextColored(kEmerald, "Antenne %s", st.antennas.active == 0 ? "A" : "B");
        }
        ImGui::EndTable();
      }
    }

    ImGui::Spacing();
    ImGui::Text("Verstärkung (Gain)");
    int g_idx = s.gain_auto ? 0 : 1;
    if (desktop_segmented("##GainMode", {"Auto-AGC", "Manuell"}, g_idx)) {
      s.gain_auto = (g_idx == 0);
      s.save();
      app.apply_signal_settings(true);
    }
    if (!s.gain_auto) {
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::SliderFloat("##GainSlider", &s.gain_db, 0.0f, Settings::kGainMax, "Gain: %.0f dB")) {
        s.save();
        app.apply_signal_settings(true);
      }
    } else if (st.open) {
      ImGui::TextColored(kMuted, "Aktuelles Auto-Gain: %.0f dB", st.gain_db);
    }

    ImGui::Spacing();
    ImGui::BeginDisabled(!s.rate40);
    if (ImGui::Checkbox("Offset-Tuning (neben Kanal abstimmen)", &s.offset_tune)) {
      s.save();
      app.apply_signal_settings(true);
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
      ImGui::SetTooltip("Verschiebt den DC-Blind-Spot bei 40 MS/s aus dem Bildbereich.");
    }

    if (ImGui::Checkbox("Blind Spot Repair (DC-Korrektur)", &s.blind_spot_repair)) {
      s.save();
      app.apply_signal_settings(false);
    }
    if (ImGui::IsItemHovered()) {
      ImGui::SetTooltip("Entfernt Streifen/Geisterkonturen bei starkem Signal (v. a. bei 20 MS/s).");
    }
  }
}

void Ui::draw_inspector_picture_view(App &app) {
  auto &s = app.settings();

  if (ImGui::CollapsingHeader("Bildverarbeitung & Latenz", ImGuiTreeNodeFlags_DefaultOpen)) {
    if (ImGui::Checkbox("Comb Filter (Kammfilter)", &s.comb)) {
      s.save();
      app.apply_picture_settings();
    }
    muted_note("Reduziert Farbsäume an OSD-Text und feinen Details.");

    if (ImGui::Checkbox("Smooth Lines (Deinterlacing)", &s.smooth_lines)) {
      s.save();
      app.apply_picture_settings();
    }
    muted_note("Saubere Diagonalen ohne Treppeneffekte.");

    if (ImGui::Checkbox("Vsync (Vollständige Frames)", &s.vsync)) {
      s.save();
      app.apply_picture_settings();
    }
    muted_note("Aus: Zeilen-Strips + DXGI Allow-Tearing für minimale Latenz.");

    ImGui::Spacing();
    if (ImGui::Checkbox("Helligkeit anpassen (HLG)", &s.brightness_set)) s.save();
    if (s.brightness_set) {
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::SliderFloat("##Bright", &s.brightness, 0.0f, 1.0f, "Helligkeit: %.0f%%")) s.save();
    }
  }

  ImGui::Spacing();

  if (ImGui::CollapsingHeader("Seitenverhältnis & Skalierung", ImGuiTreeNodeFlags_DefaultOpen)) {
    int ar_idx = s.wide ? 1 : 0;
    if (desktop_segmented("##AR", {"4:3", "16:9"}, ar_idx)) {
      s.wide = (ar_idx == 1);
      s.save();
    }
    int fit_idx = static_cast<int>(s.fit);
    if (desktop_segmented("##Fit", {"Fit", "Stretch", "Crop"}, fit_idx)) {
      s.fit = static_cast<FitMode>(fit_idx);
      s.save();
    }
    if (!s.goggles) {
      float pct = s.scale * 100.0f;
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::SliderFloat("##Scale", &pct, 50.0f, 150.0f, "Größe: %.0f%%")) {
        s.scale = std::clamp(pct / 100.0f, Settings::kScaleMin, Settings::kScaleMax);
        s.save();
      }
    }
  }

  ImGui::Spacing();

  if (ImGui::CollapsingHeader("Brillen- / VR-Modus (Side-by-Side)", ImGuiTreeNodeFlags_DefaultOpen)) {
    if (ImGui::Checkbox("Side-by-Side Stereo aktivieren", &s.goggles)) s.save();
    if (s.goggles) {
      float gpct = s.goggles_scale * 100.0f;
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::SliderFloat("##GScale", &gpct, 50.0f, 150.0f, "Größe: %.0f%%")) {
        s.goggles_scale = std::clamp(gpct / 100.0f, Settings::kScaleMin, Settings::kScaleMax);
        s.save();
      }
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::SliderFloat("##EyeSp", &s.eye_spacing, -1.0f, 1.0f, "Augenabstand: %.2f")) s.save();
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::SliderFloat("##EyeX", &s.eye_offset_x, -1.0f, 1.0f, "Versatz X: %.2f")) s.save();
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::SliderFloat("##EyeY", &s.eye_offset_y, -1.0f, 1.0f, "Versatz Y: %.2f")) s.save();
      if (ImGui::SmallButton("Ausrichtung zurücksetzen")) {
        s.goggles_scale = 1.0f;
        s.eye_spacing = 0.0f;
        s.eye_offset_x = 0.0f;
        s.eye_offset_y = 0.0f;
        s.save();
      }
    }
  }
}

void Ui::draw_inspector_usb_tools(App &app) {
  const auto &st = app.status();
  const auto devs = app.adapters();

  if (ImGui::CollapsingHeader("USB-Adapter & WinUSB-Status", ImGuiTreeNodeFlags_DefaultOpen)) {
    if (devs.empty()) {
      ImGui::TextColored(kMuted, "Kein Realtek RTL8812BU/8822BU-Adapter gefunden.");
    } else {
      for (const auto &d : devs) {
        ImGui::Text("%s", d.label.c_str());
        ImGui::TextColored(kMuted, "  ID %04X:%04X · Bus %d Port %s", d.vid, d.pid, d.bus, d.port_path.c_str());
        ImGui::TextColored(d.superspeed ? kEmerald : kAmber, "  Speed: %s",
                           d.superspeed ? "USB 3 SuperSpeed" : "USB 2");
        ImGui::SameLine();
        ImGui::TextColored(d.winusb_ok ? kEmerald : kRed, "  |  WinUSB: %s",
                           d.winusb_ok ? "OK" : d.open_error.c_str());
      }
    }

    if (app.link_state() == LinkState::NeedsWinUsb) {
      ImGui::Spacing();
      ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.24f, 0.11f, 0.11f, 0.9f));
      ImGui::BeginChild("##ZadigBox", ImVec2(-1.0f, 94.0f), ImGuiChildFlags_Borders);
      ImGui::TextColored(kRed, "WinUSB-Treiber erforderlich (Zadig):");
      ImGui::TextWrapped(
          "1. Zadig starten -> Options -> List All Devices.\n"
          "2. Adapter (0BDA:B812 / 2357:0115) wählen -> WinUSB -> Replace Driver.\n"
          "3. Falls nach USB-3-Wechsel erneut nötig, Schritt 2 wiederholen.");
      ImGui::EndChild();
      ImGui::PopStyleColor();
    }

    ImGui::Spacing();
    if (ImGui::Button("Verbinden", ImVec2(98.0f, 26.0f))) app.request_connect();
    ImGui::SameLine();
    if (ImGui::Button("Trennen", ImVec2(80.0f, 26.0f))) app.request_disconnect();
    ImGui::SameLine();
    if (ImGui::Button("USB 3 Switch", ImVec2(-1.0f, 26.0f))) app.request_usb3_switch(true);
  }

  ImGui::Spacing();

  if (ImGui::CollapsingHeader("Diagnose, Stream-Test & IQ-Aufnahme", ImGuiTreeNodeFlags_DefaultOpen)) {
    bool tc = app.test_card_on();
    if (ImGui::Checkbox("Testbild aktivieren (ohne Adapter)", &tc)) app.set_test_card(tc);

    ImGui::Spacing();
    ImGui::Text("USB-Stream-Test (5 s)");
    if (ImGui::Button("40 MS/s testen", ImVec2(140.0f, 26.0f))) app.start_stream_test(1, 5.0);
    ImGui::SameLine();
    if (ImGui::Button("20 MS/s testen", ImVec2(-1.0f, 26.0f))) app.start_stream_test(2, 5.0);
    if (st.test.present) {
      ImGui::TextColored(st.test.done ? kEmerald : kAmber,
                         "%s: %.0f MS/s · %lld/%lld Blöcke · %lld Lücken · %lld Restarts",
                         st.test.done ? "Fertig" : "Läuft", st.test.rate_msps,
                         static_cast<long long>(st.test.banks), static_cast<long long>(st.test.expected),
                         static_cast<long long>(st.test.seq_gaps), static_cast<long long>(st.test.restarts));
    }

    ImGui::Spacing();
    ImGui::Text("Roh-IQ aufnehmen (.cs16)");
    if (ImGui::Button("2 s", ImVec2(72.0f, 26.0f))) app.start_iq_recording(2.0);
    ImGui::SameLine();
    if (ImGui::Button("5 s", ImVec2(72.0f, 26.0f))) app.start_iq_recording(5.0);
    ImGui::SameLine();
    if (ImGui::Button("10 s", ImVec2(72.0f, 26.0f))) app.start_iq_recording(10.0);

    ImGui::Spacing();
    bool conceal = app.debug_conceal();
    if (ImGui::Checkbox("KP_CONCEAL (Torn Frames ausblenden)", &conceal)) app.set_debug_conceal(conceal);
    bool app_gain = app.debug_app_gain();
    if (ImGui::Checkbox("KP_APP_GAIN (App-AGC)", &app_gain)) app.set_debug_app_gain(app_gain);
    bool dc_allow = app.debug_dc_allow();
    if (ImGui::Checkbox("KP_DC (DC-Repair zulassen)", &dc_allow)) app.set_debug_dc_allow(dc_allow);
  }

  ImGui::Spacing();

  if (ImGui::CollapsingHeader("Telemetrie & Live-Log", ImGuiTreeNodeFlags_DefaultOpen)) {
    if (st.open) {
      ImGui::TextColored(kMuted, "Blöcke: %lld · Drop S/Q/D: %lld/%lld/%lld · Restarts: %lld",
                         static_cast<long long>(st.banks), static_cast<long long>(st.stream_dropped),
                         static_cast<long long>(st.queue_dropped), static_cast<long long>(st.decode_dropped),
                         static_cast<long long>(st.restarts));
      ImGui::TextColored(kMuted, "DSP-Last: %.0f%% · Decode-Last: %.0f%%",
                         st.dsp_load * 100.0, st.decode_load * 100.0);
    }
    ImGui::BeginChild("##LogScroll", ImVec2(-1.0f, 150.0f), ImGuiChildFlags_Borders);
    const auto logs = app.recent_logs();
    for (const auto &line : logs) ImGui::TextUnformatted(line.c_str());
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 10.0f) ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
  }
}

void Ui::draw_inspector_shortcuts() {
  ImGui::Text("PC-Tastenkürzel & Maussteuerung");
  ImGui::Spacing();
  if (ImGui::BeginTable("##KeyTable", 2, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn("Taste / Aktion", ImGuiTableColumnFlags_WidthFixed, 128.0f);
    ImGui::TableSetupColumn("Funktion", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    const std::pair<const char *, const char *> rows[] = {
        {"C", "Alle Bänder & 48 Kanäle (6x8 Matrix mit Signalanzeige)"},
        {"1 – 8", "Kanal 1 bis 8 im aktuellen Band"},
        {"[ / ]", "Vorheriger / nächster Kanal"},
        {"S", "Band-Scan starten / stoppen"},
        {"G", "Spektrumanalysator ein- / ausblenden"},
        {"Tab oder M", "Rechte Inspector-Leiste ein / aus"},
        {"H", "Alle UI-Leisten ausblenden (Reines Video)"},
        {"F11 / Alt+Enter", "Vollbild umschalten"},
        {"Doppelklick Video", "Vollbild umschalten"},
        {"Klick im Spektrum", "Direkt auf analogen Träger abstimmen"},
        {"Strg+Klick Slider", "Zahlenwert direkt per Tastatur eingeben"},
    };
    for (const auto &[k, v] : rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextColored(kAmber, "%s", k);
      ImGui::TableSetColumnIndex(1);
      ImGui::TextWrapped("%s", v);
    }
    ImGui::EndTable();
  }
}

void Ui::draw_bottom_spectrum_dock(App &app, int win_w, int win_h) {
  const float right_w = app.sidebar_open ? std::min(kSidebarW, win_w * 0.42f) : 0.0f;
  const float dock_w = std::max(260.0f, static_cast<float>(win_w) - right_w);
  const float dock_y = static_cast<float>(win_h) - kStatusBarH - kSpectrumH;

  ImGui::SetNextWindowPos(ImVec2(0.0f, dock_y), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(dock_w, kSpectrumH), ImGuiCond_Always);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 6.0f));

  ImGuiWindowFlags fl = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                        ImGuiWindowFlags_NoScrollbar;
  if (ImGui::Begin("##SpectrumDock", nullptr, fl)) {
    auto &s = app.settings();
    const auto &st = app.status();
    const auto &sp = app.spectrum();
    const bool sweeping = (st.open && st.mode == RadioMode::Sweep);

    // Mini header bar inside Spectrum Dock
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(kAmber, "5,8-GHz-Spektrumanalysator");
    ImGui::SameLine(0.0f, 12.0f);

    // Compact System Dropdown
    const char *sys_names[] = {"Analog", "DJI", "HDZero"};
    int sys_idx = static_cast<int>(s.spectrum_system);
    ImGui::SetNextItemWidth(92.0f);
    if (ImGui::Combo("##SpecSys", &sys_idx, sys_names, 3)) {
      s.spectrum_system = static_cast<ChannelSystem>(sys_idx);
      s.save();
      if (sweeping) app.update_sweep_span();
    }

    if (s.spectrum_system == ChannelSystem::Dji) {
      ImGui::SameLine(0.0f, 6.0f);
      const char *dji_names[] = {"V1/V2", "O3", "O4"};
      int midx = s.dji_model;
      ImGui::SetNextItemWidth(82.0f);
      if (ImGui::Combo("##SpecDjiMod", &midx, dji_names, 3)) {
        s.dji_model = midx;
        s.save();
      }
    }

    ImGui::SameLine(0.0f, 10.0f);
    if (sweeping) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.78f, 0.25f, 0.22f, 1.0f));
      if (ImGui::Button("Sweep Stop", ImVec2(92.0f, 24.0f))) app.toggle_sweep(false);
      ImGui::PopStyleColor();
    } else {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.84f, 0.54f, 0.11f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.08f, 0.09f, 1.0f));
      if (ImGui::Button("Sweep Start", ImVec2(96.0f, 24.0f))) app.toggle_sweep(true);
      ImGui::PopStyleColor(2);
    }

    // Wi-Fi / sweep info inline
    if (sp.valid) {
      std::string wifi_str;
      for (const auto &sig : sp.signals) {
        if (sig.kind != SignalKind::Wifi) continue;
        if (!wifi_str.empty()) wifi_str += ", ";
        wifi_str += sig.label + (sig.active ? "" : " (idle)");
      }
      if (!wifi_str.empty()) {
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::TextColored(kViolet, "Wi-Fi: %s", wifi_str.c_str());
      }
    }

    // Close dock button on far right
    ImGui::SameLine(dock_w - 34.0f);
    if (ImGui::Button("X", ImVec2(24.0f, 24.0f))) {
      app.spectrum_dock_open = false;
      if (sweeping) app.toggle_sweep(false);
    }

    const Plan plan = plan_for(s.spectrum_system, s.band, s.dji_model);

    // ---- Wide Interactive Graph with Y/X Axis & Mouse Crosshair ----
    const float gw = ImGui::GetContentRegionAvail().x;
    const float gh = std::max(100.0f, ImGui::GetContentRegionAvail().y - 30.0f);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 p1 = ImVec2(p0.x + gw, p0.y + gh);
    ImGui::InvisibleButton("##WideSpecGraph", ImVec2(gw, gh));

    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p0, p1, IM_COL32(14, 16, 20, 255), 5.0f);
    dl->AddRect(p0, p1, IM_COL32(46, 52, 64, 255), 5.0f);

    const float plot_l = p0.x + 40.0f;
    const float plot_r = p1.x - 10.0f;
    const float plot_t = p0.y + 18.0f;
    const float plot_b = p1.y - 20.0f;
    const float span_mhz = static_cast<float>(plan.span_hi - plan.span_lo);

    auto x_of = [&](double mhz) {
      return plot_l + static_cast<float>((mhz - plan.span_lo) / span_mhz) * (plot_r - plot_l);
    };
    auto mhz_of = [&](float x) {
      return plan.span_lo + ((x - plot_l) / std::max(1.0f, plot_r - plot_l)) * span_mhz;
    };

    float top_db = 40.0f;
    if (sp.valid) {
      for (float v : sp.db)
        if (!std::isnan(v) && v > top_db) top_db = std::ceil(v / 10.0f) * 10.0f;
    }
    auto y_of = [&](float db) {
      const float t = std::clamp(db / top_db, 0.0f, 1.0f);
      return plot_b - t * (plot_b - plot_t);
    };
    auto db_of = [&](float y) {
      return std::clamp((plot_b - y) / std::max(1.0f, plot_b - plot_t), 0.0f, 1.0f) * top_db;
    };

    // Horizontal dB grid + left axis labels
    for (int d = 0; d <= static_cast<int>(top_db); d += 10) {
      const float y = y_of(static_cast<float>(d));
      dl->AddLine(ImVec2(plot_l, y), ImVec2(plot_r, y), IM_COL32(42, 47, 58, 170));
      char db_lbl[12];
      std::snprintf(db_lbl, sizeof(db_lbl), "%2d", d);
      dl->AddText(ImVec2(p0.x + 8.0f, y - 7.0f), IM_COL32(125, 134, 148, 220), db_lbl);
    }

    // Air signals (Wi-Fi / DJI / HDZero / Digital)
    if (sp.valid) {
      for (const auto &sig : sp.signals) {
        const float x0 = std::clamp(x_of(sig.lo_mhz), plot_l, plot_r);
        const float x1 = std::clamp(x_of(sig.hi_mhz), plot_l, plot_r);
        if (x1 <= x0 + 1.0f) continue;
        ImU32 fill = (sig.kind == SignalKind::Wifi)
                         ? (sig.active ? IM_COL32(168, 138, 250, 52) : IM_COL32(168, 138, 250, 22))
                         : IM_COL32(56, 189, 248, 42);
        ImU32 edge = (sig.kind == SignalKind::Wifi) ? IM_COL32(178, 148, 255, 175) : IM_COL32(56, 189, 248, 185);
        dl->AddRectFilled(ImVec2(x0, plot_t), ImVec2(x1, plot_b), fill);
        dl->AddLine(ImVec2(x0, plot_t), ImVec2(x0, plot_b), edge);
        dl->AddLine(ImVec2(x1, plot_t), ImVec2(x1, plot_b), edge);
        dl->AddText(ImVec2(x0 + 4.0f, plot_t + 2.0f), edge, sig.label.c_str());
      }
    }

    // Active sweep band cursor
    if (sp.valid && sp.at_mhz > 0.0) {
      const float sw0 = std::clamp(x_of(sp.at_mhz - sp.at_width_mhz * 0.5), plot_l, plot_r);
      const float sw1 = std::clamp(x_of(sp.at_mhz + sp.at_width_mhz * 0.5), plot_l, plot_r);
      dl->AddRectFilled(ImVec2(sw0, plot_t), ImVec2(sw1, plot_b), IM_COL32(245, 158, 11, 28));
    }

    // Channel markers
    for (const auto &m : plan.markers) {
      if (m.mhz < plan.span_lo || m.mhz > plan.span_hi) continue;
      const float x = x_of(m.mhz);
      const bool chosen = (s.channel_mhz > 0 && std::fabs(m.mhz - s.channel_mhz) < 1.5);
      dl->AddLine(ImVec2(x, plot_t), ImVec2(x, plot_b),
                  chosen ? IM_COL32(245, 165, 36, 220) : IM_COL32(75, 82, 98, 115), chosen ? 2.0f : 1.0f);
      const ImVec2 ts = ImGui::CalcTextSize(m.name.c_str());
      dl->AddText(ImVec2(x - ts.x * 0.5f, m.wide ? (p0.y + 2.0f) : (plot_b + 3.0f)),
                  chosen ? IM_COL32(250, 185, 65, 255) : IM_COL32(165, 174, 188, 225), m.name.c_str());
    }

    // Spectrum trace (amber gold)
    if (sp.valid && !sp.empty()) {
      std::vector<ImVec2> pts;
      pts.reserve(sp.db.size());
      for (size_t i = 0; i < sp.db.size(); ++i) {
        const float v = sp.db[i];
        const double f = sp.first_mhz + i * sp.bin_mhz;
        if (f < plan.span_lo || f > plan.span_hi) continue;
        if (std::isnan(v)) {
          if (pts.size() >= 2) dl->AddPolyline(pts.data(), static_cast<int>(pts.size()), IM_COL32(245, 165, 36, 255), 0, 1.8f);
          pts.clear();
          continue;
        }
        pts.push_back(ImVec2(x_of(f), y_of(v)));
      }
      if (pts.size() >= 2) {
        for (size_t i = 0; i + 1 < pts.size(); ++i) {
          dl->AddQuadFilled(pts[i], pts[i + 1], ImVec2(pts[i + 1].x, plot_b), ImVec2(pts[i].x, plot_b),
                            IM_COL32(245, 158, 11, 44));
        }
        dl->AddPolyline(pts.data(), static_cast<int>(pts.size()), IM_COL32(245, 170, 42, 255), 0, 1.8f);
      }
    } else {
      const char *msg = st.open ? "Klicke auf 'Sweep Start', um das 5,8-GHz-Band zu scannen"
                                : "Kein Adapter verbunden – Spektrum verfügbar sobald ein Adapter bereit ist";
      const ImVec2 ts = ImGui::CalcTextSize(msg);
      dl->AddText(ImVec2((plot_l + plot_r - ts.x) * 0.5f, (plot_t + plot_b - ts.y) * 0.5f),
                  IM_COL32(138, 146, 160, 220), msg);
    }

    // Desktop Mouse-Hover Crosshair (MHz + dB readout)
    if (ImGui::IsItemHovered()) {
      const ImVec2 mp = ImGui::GetIO().MousePos;
      if (mp.x >= plot_l && mp.x <= plot_r && mp.y >= plot_t && mp.y <= plot_b) {
        dl->AddLine(ImVec2(mp.x, plot_t), ImVec2(mp.x, plot_b), IM_COL32(220, 225, 235, 90));
        dl->AddLine(ImVec2(plot_l, mp.y), ImVec2(plot_r, mp.y), IM_COL32(220, 225, 235, 90));
        const double hmhz = mhz_of(mp.x);
        const float hdb = db_of(mp.y);
        auto hch = nearest_channel(hmhz, s.band, kSameChannelMhz);
        char tip[64];
        if (hch) std::snprintf(tip, sizeof(tip), "%.1f MHz (%s) · %.1f dB", hmhz, hch->name().c_str(), hdb);
        else std::snprintf(tip, sizeof(tip), "%.1f MHz · %.1f dB", hmhz, hdb);
        const ImVec2 ts = ImGui::CalcTextSize(tip);
        const float tx = std::min(mp.x + 10.0f, plot_r - ts.x - 8.0f);
        const float ty = std::max(mp.y - 22.0f, plot_t + 2.0f);
        dl->AddRectFilled(ImVec2(tx - 4.0f, ty - 2.0f), ImVec2(tx + ts.x + 4.0f, ty + ts.y + 2.0f),
                          IM_COL32(20, 22, 28, 235), 3.0f);
        dl->AddText(ImVec2(tx, ty), IM_COL32(245, 245, 248, 255), tip);
      }
    }

    // Click to tune
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
      const double click_mhz = mhz_of(ImGui::GetIO().MousePos.x);
      const Carrier *near_c = nullptr;
      double best_d = 12.0;
      for (const auto &c : sp.carriers) {
        const double d = std::fabs(c.mhz - click_mhz);
        if (d < best_d) { best_d = d; near_c = &c; }
      }
      if (near_c) {
        Spot spot = plan.spot(near_c->mhz, near_c->width_mhz, s.band);
        spot.kind = near_c->kind;
        if (spot.digital()) app.show_toast("Nur analoges Video kann angezeigt werden (" + spot.name() + ")");
        else app.tune_mhz(spot.channel ? spot.channel->mhz : spot.mhz, spot.channel);
      } else {
        const Marker *near_m = nullptr;
        double md = 20.0;
        for (const auto &m : plan.markers) {
          const double d = std::fabs(m.mhz - click_mhz);
          if (d < md) { md = d; near_m = &m; }
        }
        if (near_m) {
          if (!near_m->channel.has_value())
            app.show_toast("Nur analoges Video kann angezeigt werden (" + near_m->name + ")");
          else app.tune_channel(*near_m->channel);
        }
      }
    }

    // Compact carrier chips strip below graph
    if (sp.valid && !sp.carriers.empty()) {
      int cid = 0;
      for (const auto &c : sp.carriers) {
        if (c.mhz < plan.span_lo || c.mhz > plan.span_hi) continue;
        Spot spot = plan.spot(c.mhz, c.width_mhz, s.band);
        spot.kind = c.kind;
        if (cid > 0) ImGui::SameLine(0.0f, 5.0f);
        char txt[64];
        std::snprintf(txt, sizeof(txt), "%s (%.0f dB)", spot.name().c_str(), c.snr_db);
        ImGui::PushID(400 + cid++);
        ImGui::PushStyleColor(ImGuiCol_Button, spot.digital() ? ImVec4(0.14f, 0.24f, 0.30f, 1.0f)
                                                              : ImVec4(0.15f, 0.28f, 0.20f, 1.0f));
        if (ImGui::SmallButton(txt)) {
          if (spot.digital()) app.show_toast("Nur analoges Video kann angezeigt werden (" + spot.name() + ")");
          else app.tune_mhz(spot.channel ? spot.channel->mhz : spot.mhz, spot.channel);
        }
        ImGui::PopStyleColor();
        ImGui::PopID();
        if (cid >= 8) break;
      }
    } else {
      ImGui::TextColored(kMuted, "%s (%d–%d MHz) · Klicke ins Spektrum zum direkten Tunen.",
                         plan.title.c_str(), plan.span_lo, plan.span_hi);
    }
  }
  ImGui::End();
  ImGui::PopStyleVar();
}

void Ui::draw_channel_matrix(App &app, const CanvasRect &canvas) {
  auto &s = app.settings();
  const auto &st = app.status();
  const auto &found = app.found_pilots();
  const auto &fsp = app.full_spectrum();

  const float max_w = std::max(560.0f, canvas.w - 28.0f);
  const float max_h = std::max(380.0f, canvas.h - 28.0f);
  const float win_w = std::min(920.0f, max_w);
  const float win_h = std::min(510.0f, max_h);
  const float px = canvas.x + std::max(10.0f, (canvas.w - win_w) * 0.5f);
  const float py = canvas.y + std::max(10.0f, (canvas.h - win_h) * 0.5f);

  ImGui::SetNextWindowPos(ImVec2(px, py), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(win_w, win_h), ImGuiCond_Always);
  ImGui::SetNextWindowBgAlpha(0.96f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
  ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.32f, 0.36f, 0.44f, 1.0f));

  ImGuiWindowFlags fl = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
  if (ImGui::Begin("##AllChannelsMatrix", nullptr, fl)) {
    // ---- Top Header ----
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(kAmber, "Alle Bänder & Kanäle");
    ImGui::SameLine(0.0f, 10.0f);
    ImGui::TextColored(kMuted, "(6 Bänder · 48 Kanäle)");

    ImGui::SameLine(0.0f, 16.0f);
    const bool scanning = (st.open && st.mode == RadioMode::Scan);
    if (scanning) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.76f, 0.44f, 0.10f, 1.0f));
      if (ImGui::Button("Scan stoppen (S)", ImVec2(0.0f, 26.0f))) app.stop_radio_activity();
      ImGui::PopStyleColor();
    } else {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.14f, 0.48f, 0.30f, 1.0f));
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.60f, 0.38f, 1.0f));
      if (ImGui::Button("Alle Bänder scannen (S)", ImVec2(0.0f, 26.0f))) app.start_scan();
      ImGui::PopStyleColor(2);
    }

    ImGui::SameLine(0.0f, 14.0f);
    ImGui::Checkbox("Nach Klick schließen", &_matrix_close_on_pick);

    ImGui::SameLine(ImGui::GetWindowWidth() - 40.0f);
    if (ImGui::Button("X", ImVec2(26.0f, 26.0f))) app.channel_matrix_open = false;

    // Scan progress bar when scanning
    if (scanning) {
      const float frac = (st.scan_steps > 0) ? static_cast<float>(st.scan_step) / st.scan_steps : 0.0f;
      char prog[80];
      std::snprintf(prog, sizeof(prog), "Scanne alle 5,8-GHz-Bänder: Schritt %d / %d · %zu analoge Sender gefunden",
                    st.scan_step, std::max(1, st.scan_steps), found.size());
      ImGui::ProgressBar(frac, ImVec2(-1.0f, 18.0f), prog);
    }

    // Legend row
    {
      ImDrawList *dl = ImGui::GetWindowDrawList();
      auto legend_dot = [&](ImU32 col, const char *txt) {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        dl->AddCircleFilled(ImVec2(p.x + 5.0f, p.y + 8.0f), 4.5f, col);
        ImGui::Dummy(ImVec2(14.0f, 16.0f));
        ImGui::SameLine(0.0f, 2.0f);
        ImGui::TextColored(kMuted, "%s", txt);
      };
      legend_dot(IM_COL32(38, 215, 118, 255), "Analoges Video erkannt");
      ImGui::SameLine(0.0f, 16.0f);
      legend_dot(IM_COL32(245, 165, 36, 255), "Aktueller Kanal");
      ImGui::SameLine(0.0f, 16.0f);
      legend_dot(IM_COL32(56, 189, 248, 255), "Digital / HF-Träger (Spektrum)");
      if (!found.empty()) {
        ImGui::SameLine(0.0f, 18.0f);
        ImGui::TextColored(kEmerald, "|  %zu analoge Sender aktiv", found.size());
      }
    }

    ImGui::Separator();
    ImGui::Spacing();

    // ---- 6 x 8 All-Bands Matrix ----
    const auto &bands = all_bands();
    const float label_col_w = 104.0f;
    const float avail_w = ImGui::GetContentRegionAvail().x;
    const float avail_h = ImGui::GetContentRegionAvail().y;
    const float gap_x = 5.0f;
    const float gap_y = 6.0f;
    const float tile_w = std::max(64.0f, (avail_w - label_col_w - gap_x * 8.0f) / 8.0f);
    const float tile_h = std::clamp((avail_h - gap_y * 5.0f) / 6.0f, 52.0f, 68.0f);

    for (size_t bi = 0; bi < bands.size(); ++bi) {
      const auto &band = bands[bi];
      const auto chs = channels_of(band.code);

      // Determine whether any channel in this band has a live/scanned signal
      int band_hits = 0;
      for (const auto &ch : chs) {
        bool hit = false;
        for (const auto &fp : found) {
          if (std::fabs(fp.mhz - ch.mhz) < kSameChannelMhz) { hit = true; break; }
        }
        if (!hit && st.open && st.mode == RadioMode::Watch && st.video.locked &&
            std::fabs(s.channel_mhz - ch.mhz) < 1.5) {
          hit = true;
        }
        if (hit) ++band_hits;
      }

      // Band Row Header on the left
      const ImVec2 row_p0 = ImGui::GetCursorScreenPos();
      ImDrawList *dl = ImGui::GetWindowDrawList();
      ImGui::Dummy(ImVec2(label_col_w, tile_h));
      const ImU32 btitle_col = (band_hits > 0) ? IM_COL32(240, 248, 244, 255) : IM_COL32(190, 198, 212, 230);
      dl->AddText(ImVec2(row_p0.x + 2.0f, row_p0.y + 10.0f), btitle_col, band.label);
      char sub[32];
      if (band_hits > 0) {
        std::snprintf(sub, sizeof(sub), "%c1–%c8 · %d aktiv", band.code, band.code, band_hits);
        dl->AddCircleFilled(ImVec2(row_p0.x + 6.0f, row_p0.y + 37.0f), 4.0f, IM_COL32(38, 215, 118, 255));
        dl->AddText(ImVec2(row_p0.x + 15.0f, row_p0.y + 30.0f), IM_COL32(48, 220, 128, 255), sub);
      } else {
        std::snprintf(sub, sizeof(sub), "%c1–%c8", band.code, band.code);
        dl->AddText(ImVec2(row_p0.x + 2.0f, row_p0.y + 30.0f), IM_COL32(120, 128, 142, 220), sub);
      }

      // 8 Channel Tiles in this Band
      for (int ci = 0; ci < 8; ++ci) {
        ImGui::SameLine(0.0f, gap_x);
        const auto &ch = chs[ci];
        const bool selected = (s.channel_mhz == ch.mhz);
        const bool live_locked = selected && st.open && st.mode == RadioMode::Watch && st.video.locked;

        // Gather signal info from: 1) live watch lock, 2) scan pilots, 3) full spectrum carriers
        bool has_analog_video = live_locked;
        bool has_digital = false;
        bool has_rf = false;
        float snr_db = -1.0f;
        std::string badge;

        if (live_locked) {
          snr_db = st.snr_db.has_value() ? static_cast<float>(*st.snr_db) : 20.0f;
          badge = !st.video.std_name.empty() ? ("LIVE " + st.video.std_name) : "LIVE";
        }
        for (const auto &fp : found) {
          if (std::fabs(fp.mhz - ch.mhz) < kSameChannelMhz) {
            has_analog_video = true;
            if (fp.snr_db > snr_db) {
              snr_db = fp.snr_db;
              if (!live_locked) badge = fp.std_name.empty() ? "VIDEO" : fp.std_name;
            }
          }
        }
        if (fsp.valid) {
          for (const auto &c : fsp.carriers) {
            if (std::fabs(c.mhz - ch.mhz) < kSameChannelMhz) {
              if (c.kind.has_value()) {
                has_digital = true;
                if (snr_db < 0.0f) {
                  snr_db = c.snr_db;
                  badge = signal_kind_label(*c.kind);
                }
              } else {
                has_rf = true;
                if (c.snr_db > snr_db) snr_db = c.snr_db;
                if (badge.empty()) badge = "RF";
              }
            }
          }
        }

        const int bars = (snr_db >= 0.0f) ? bars_for_snr(snr_db) : 0;

        // Tile colors according to signal state
        ImVec4 bg = ImVec4(0.145f, 0.158f, 0.192f, 1.0f);
        ImVec4 bg_hov = ImVec4(0.205f, 0.225f, 0.275f, 1.0f);
        ImU32 border_col = IM_COL32(44, 50, 62, 220);
        float border_thick = 1.0f;

        if (selected) {
          bg = ImVec4(0.76f, 0.49f, 0.11f, 0.96f);
          bg_hov = ImVec4(0.88f, 0.58f, 0.15f, 1.0f);
          border_col = live_locked ? IM_COL32(42, 235, 132, 255) : IM_COL32(255, 200, 90, 255);
          border_thick = 2.0f;
        } else if (has_analog_video) {
          bg = ImVec4(0.09f, 0.27f, 0.17f, 1.0f);
          bg_hov = ImVec4(0.13f, 0.36f, 0.23f, 1.0f);
          border_col = IM_COL32(42, 222, 126, 255);
          border_thick = 1.8f;
        } else if (has_rf) {
          bg = ImVec4(0.11f, 0.21f, 0.17f, 1.0f);
          bg_hov = ImVec4(0.15f, 0.28f, 0.22f, 1.0f);
          border_col = IM_COL32(72, 185, 130, 210);
          border_thick = 1.3f;
        } else if (has_digital) {
          bg = ImVec4(0.11f, 0.19f, 0.26f, 1.0f);
          bg_hov = ImVec4(0.15f, 0.25f, 0.34f, 1.0f);
          border_col = IM_COL32(56, 189, 248, 210);
          border_thick = 1.3f;
        }

        ImGui::PushID(static_cast<int>(bi * 16 + ci));
        ImGui::PushStyleColor(ImGuiCol_Button, bg);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bg_hov);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, bg_hov);
        const ImVec2 tp0 = ImGui::GetCursorScreenPos();
        const ImVec2 tp1 = ImVec2(tp0.x + tile_w, tp0.y + tile_h);
        if (ImGui::Button("##mtile", ImVec2(tile_w, tile_h))) {
          app.tune_channel(ch);
          if (_matrix_close_on_pick) app.channel_matrix_open = false;
        }
        ImGui::PopStyleColor(3);

        // Border highlight for signal / selection
        dl->AddRect(tp0, tp1, border_col, 4.0f, 0, border_thick);

        // Channel Name + Live Status Dot
        const ImU32 text_hi = selected ? IM_COL32(16, 18, 22, 255) : IM_COL32(240, 244, 250, 255);
        const ImU32 text_lo = selected ? IM_COL32(34, 28, 16, 230) : IM_COL32(152, 162, 178, 240);
        dl->AddText(ImVec2(tp0.x + 7.0f, tp0.y + 5.0f), text_hi, ch.name().c_str());

        if (has_analog_video || has_rf || has_digital) {
          const ImU32 dot_c = has_analog_video ? IM_COL32(46, 235, 132, 255)
                              : has_rf         ? IM_COL32(82, 200, 140, 255)
                                               : IM_COL32(56, 189, 248, 255);
          // Draw signal bars top-right
          if (bars > 0) {
            draw_signal_bars(dl, tp1.x - 24.0f, tp0.y + 6.0f, 18.0f, 11.0f, bars,
                             selected ? IM_COL32(18, 24, 20, 240) : dot_c,
                             selected ? IM_COL32(40, 32, 18, 90) : IM_COL32(75, 85, 100, 110));
          } else {
            dl->AddCircleFilled(ImVec2(tp1.x - 9.0f, tp0.y + 10.0f), 3.8f, dot_c);
          }
        }

        // Frequency (middle line)
        char freq_txt[16];
        std::snprintf(freq_txt, sizeof(freq_txt), "%d MHz", ch.mhz);
        dl->AddText(ImVec2(tp0.x + 7.0f, tp0.y + 22.0f), text_lo, freq_txt);

        // Bottom status badge (e.g. "PAL 26 dB", "LIVE PAL", "DJI")
        if (!badge.empty() || snr_db >= 0.0f) {
          char btxt[32];
          if (!badge.empty() && snr_db >= 0.0f) {
            std::snprintf(btxt, sizeof(btxt), "%s %.0fdB", badge.c_str(), snr_db);
          } else if (!badge.empty()) {
            std::snprintf(btxt, sizeof(btxt), "%s", badge.c_str());
          } else {
            std::snprintf(btxt, sizeof(btxt), "%.0f dB", snr_db);
          }
          const ImU32 bcol = selected           ? IM_COL32(20, 22, 26, 255)
                             : has_analog_video ? IM_COL32(62, 236, 140, 255)
                             : has_digital      ? IM_COL32(95, 205, 252, 255)
                                                : IM_COL32(130, 210, 165, 255);
          dl->AddText(ImVec2(tp0.x + 7.0f, tp1.y - 17.0f), bcol, btxt);
        }

        // Rich desktop hover tooltip
        if (ImGui::IsItemHovered()) {
          ImGui::BeginTooltip();
          ImGui::Text("%s (%s) — %d MHz", ch.name().c_str(), band.label, ch.mhz);
          if (has_analog_video) {
            ImGui::TextColored(kEmerald, "Analoges Videosignal erkannt (%s, %.1f dB SNR)",
                               badge.empty() ? "Video" : badge.c_str(), snr_db);
          } else if (has_digital) {
            ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "Digitales Signal im Spektrum (%s, %.1f dB)",
                               badge.c_str(), snr_db);
          } else if (has_rf) {
            ImGui::TextColored(kEmerald, "HF-Träger im Spektrum (%.1f dB)", snr_db);
          } else {
            ImGui::TextColored(kMuted, "Kein Signal gemeldet — klicken zum manuellen Tunen");
          }
          ImGui::EndTooltip();
        }
        ImGui::PopID();
      }
      if (bi + 1 < bands.size()) ImGui::Dummy(ImVec2(0.0f, gap_y - 4.0f));
    }
  }
  ImGui::End();
  ImGui::PopStyleColor();
  ImGui::PopStyleVar(2);
}

void Ui::draw_canvas_overlays(App &app, const CanvasRect &canvas) {
  // Subtle restore pill when all UI panels are hidden (H / theater mode)
  if (!app.ui_visible) {
    const ImVec2 mp = ImGui::GetIO().MousePos;
    if (mp.y < 60.0f && mp.x < 260.0f) {
      ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_Always);
      ImGui::SetNextWindowBgAlpha(0.75f);
      ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
      if (ImGui::Begin("##ShowUiPill", nullptr,
                       ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                           ImGuiWindowFlags_NoSavedSettings)) {
        if (ImGui::SmallButton("UI einblenden (H)")) app.ui_visible = true;
      }
      ImGui::End();
      ImGui::PopStyleVar();
    }
  }

  // CPU overload banner centered at top of video canvas
  if (app.cpu_behind() && canvas.w > 200.0f) {
    ImGui::SetNextWindowPos(ImVec2(canvas.x + canvas.w * 0.5f, canvas.y + 12.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.90f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleColor(ImGuiCol_Border, kAmber);
    if (ImGui::Begin("##CpuBanner", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs)) {
      ImGui::TextColored(kAmber,
                         "CPU überlastet: Comb-Filter / Smooth Lines aus oder Diversity auf Best/Off / 20 MS/s stellen.");
    }
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
  }

  // Toast at bottom-center of video canvas
  const std::string toast = app.current_toast();
  if (!toast.empty() && canvas.w > 200.0f) {
    ImGui::SetNextWindowPos(ImVec2(canvas.x + canvas.w * 0.5f, canvas.y + canvas.h - 14.0f), ImGuiCond_Always,
                            ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.92f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    if (ImGui::Begin("##CanvasToast", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs)) {
      ImGui::TextColored(kAmber, "%s", toast.c_str());
    }
    ImGui::End();
    ImGui::PopStyleVar();
  }
}

}  // namespace fpvwin
