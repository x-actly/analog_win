// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <map>
#include <string>

#include "channels.h"
#include "radio.h"

namespace fpvwin {

enum class FitMode { Fit = 0, Stretch = 1, Crop = 2 };

struct Settings {
  // Channel
  int channel_mhz = 0;  // 0 = none picked yet
  char band = 'R';

  // View
  bool wide = false;  // false = 4:3, true = 16:9
  FitMode fit = FitMode::Fit;
  float scale = 1.0f;  // 0.5 .. 1.5
  bool goggles = false;
  float goggles_scale = 1.0f;  // 0.5 .. 1.5
  float eye_spacing = 0.0f;    // -1 .. 1 -> +-0.08 of width
  float eye_offset_x = 0.0f;   // -1 .. 1 -> +-0.10 of width
  float eye_offset_y = 0.0f;   // -1 .. 1 -> +-0.20 of height
  bool brightness_set = false;
  float brightness = 1.0f;  // 0 .. 1 (HLG curve)

  // GPU Image Post-Processing
  float contrast = 1.0f;    // 0.5 .. 1.8
  float saturation = 1.0f;  // 0.0 .. 2.0
  float gamma = 1.0f;       // 0.5 .. 1.8
  float sharpen = 0.0f;     // 0.0 .. 1.0 (unsharp / CAS)
  float overscan = 0.0f;    // 0.0 .. 0.08 (0% .. 8% edge crop)
  float hold_timeout_s = 1.8f;  // 0.5 .. 5.0 s before fading to NO SIGNAL

  // Picture
  bool comb = true;
  bool smooth_lines = true;
  bool max_screen_hz = true;
  bool vsync = false;  // false = low latency / immediate / tearing where supported

  // Signal
  bool rate40 = true;
  kp::Diversity diversity = kp::Diversity::Combine;
  bool offset_tune = true;
  bool blind_spot_repair = true;
  bool gain_auto = true;
  float gain_db = 30.0f;  // 0 .. 45

  // Spectrum
  ChannelSystem spectrum_system = ChannelSystem::Analog;
  int dji_model = 0;
  bool spectrum_waterfall = true;

  // Desktop Window & Dock Persistence
  int win_x = -1;
  int win_y = -1;
  int win_w = 1280;
  int win_h = 760;
  bool win_maximized = false;
  bool sidebar_open = true;
  float sidebar_width = 368.0f;
  bool spectrum_dock_open = false;
  float spectrum_height = 280.0f;
  bool hud_overlay = true;  // compact HUD over video in theater/fullscreen mode

  // Custom pilot / channel labels (e.g. "R4" -> "Max")
  std::map<std::string, std::string> pilot_labels;

  static constexpr float kScaleMin = 0.5f;
  static constexpr float kScaleMax = 1.5f;
  static constexpr float kEyeShiftMax = 0.08f;
  static constexpr float kEyeOffsetXMax = 0.10f;
  static constexpr float kEyeOffsetYMax = 0.20f;
  static constexpr float kGainMax = 45.0f;

  float aspect() const { return wide ? (16.0f / 9.0f) : (4.0f / 3.0f); }
  float brightness_gain() const;
  std::string pilot_label(const std::string &ch_name) const;
  void set_pilot_label(const std::string &ch_name, const std::string &label);

  void choose(const std::optional<Channel> &ch, double mhz);

  static std::string config_dir();
  static std::string config_path();
  void load();
  void save() const;
};

}  // namespace fpvwin
