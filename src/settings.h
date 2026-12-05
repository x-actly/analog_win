// SPDX-License-Identifier: GPL-2.0-only
#pragma once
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

  static constexpr float kScaleMin = 0.5f;
  static constexpr float kScaleMax = 1.5f;
  static constexpr float kEyeShiftMax = 0.08f;
  static constexpr float kEyeOffsetXMax = 0.10f;
  static constexpr float kEyeOffsetYMax = 0.20f;
  static constexpr float kGainMax = 45.0f;

  float aspect() const { return wide ? (16.0f / 9.0f) : (4.0f / 3.0f); }
  float brightness_gain() const;

  void choose(const std::optional<Channel> &ch, double mhz);

  static std::string config_dir();
  static std::string config_path();
  void load();
  void save() const;
};

}  // namespace fpvwin
