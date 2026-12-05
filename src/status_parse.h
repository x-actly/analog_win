// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "channels.h"
#include "radio.h"

namespace fpvwin {

enum class RadioMode { Unknown, Idle, Scan, Watch, Test, Sweep };

struct VideoInfo {
  bool present = false;
  bool locked = false;
  std::string std_name;  // "NTSC" / "PAL"
  bool colour = false;
  double fps = 0.0;
};

struct AntennasInfo {
  bool present = false;
  kp::Diversity diversity = kp::Diversity::Off;
  int active = 0;  // 0 = A, 1 = B
  double snr_a = 0.0;
  double snr_b = 0.0;
  double snr_c = 0.0;
};

struct StreamTestInfo {
  bool present = false;
  bool done = false;
  double rate_msps = 0.0;
  double seconds = 0.0;
  int64_t banks = 0;
  int64_t expected = 0;
  int64_t seq_gaps = 0;
  int64_t restarts = 0;
};

struct PilotInfo {
  double mhz = 0.0;
  std::string name;
  float snr_db = 0.0f;
  std::string std_name;
  int64_t age_s = 0;
};

struct RadioStatusData {
  RadioMode mode = RadioMode::Unknown;
  bool open = false;
  bool usb3 = false;
  bool dead = false;
  bool wedged = false;
  std::string rx_state;
  std::string rx_error;
  std::string last_fault;
  int64_t banks = -1;
  int64_t restarts = 0;

  int64_t stream_dropped = 0;
  int64_t queue_dropped = 0;
  int64_t decode_dropped = 0;
  int64_t late_busy = 0;
  double dsp_load = 0.0;
  double decode_load = 0.0;
  double load() const { return dsp_load > decode_load ? dsp_load : decode_load; }

  double watch_hz = 0.0;
  double watch_msps = 0.0;
  bool fallback = false;
  bool gain_auto = true;
  double gain_db = 0.0;
  std::optional<double> snr_db;
  VideoInfo video;
  AntennasInfo antennas;

  int scan_step = 0;
  int scan_steps = 0;
  std::vector<PilotInfo> pilots;

  StreamTestInfo test;
};

struct Carrier {
  double mhz = 0.0;
  double width_mhz = 0.0;
  float snr_db = 0.0f;
  std::optional<SignalKind> kind;
};

struct AirSignal {
  double lo_mhz = 0.0;
  double hi_mhz = 0.0;
  SignalKind kind = SignalKind::Digital;
  std::string label;
  bool active = true;
};

struct SpectrumData {
  bool valid = false;
  double first_mhz = 0.0;
  double bin_mhz = 0.0;
  std::vector<float> db;  // NaN where unseen
  std::vector<Carrier> carriers;
  double at_mhz = 0.0;
  double at_width_mhz = 33.0;
  int sweeps = 0;
  std::vector<AirSignal> signals;

  bool empty() const;
};

struct KeepingUp {
  static constexpr int kLateBlocks = 3;
  static constexpr double kFullLoad = 0.95;
  static constexpr int64_t kHoldMs = 5000;

  int64_t queued_seen = 0;
  int64_t held_until = 0;
  bool behind = false;

  void radio_up() { queued_seen = 0; held_until = 0; behind = false; }
  bool update(const RadioStatusData &st, bool watching, int64_t now_ms);
};

RadioStatusData parse_radio_status(const std::string &json);
SpectrumData parse_spectrum(const std::string &json);

}  // namespace fpvwin
