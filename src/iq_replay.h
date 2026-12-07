// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

#include "video.h"

namespace fpvwin {

// Offline real-time playback of recorded .cs16 IQ files through kp::FrontEnd
// (automatically reads companion .json metadata for sample_rate and shift_hz).
class IqReplay {
 public:
  IqReplay() = default;
  ~IqReplay();

  bool start(const std::string &cs16_path, kp::FrameSink sink, kp::PictureOpts initial_opts);
  void stop();

  bool is_playing() const { return _playing.load(); }
  void set_picture(const kp::PictureOpts &opts) { _picture.store(opts, std::memory_order_relaxed); }
  void set_loop(bool on) { _loop.store(on, std::memory_order_relaxed); }
  bool loop() const { return _loop.load(std::memory_order_relaxed); }

  float progress() const { return _progress.load(std::memory_order_relaxed); }
  std::string current_file() const;
  std::string status_summary() const;

 private:
  void run_loop(std::string path, double fs, double shift_hz, kp::FrameSink sink);

  std::atomic<bool> _playing{false};
  std::atomic<bool> _stop_req{false};
  std::atomic<bool> _loop{true};
  std::atomic<float> _progress{0.0f};
  std::atomic<kp::PictureOpts> _picture{kp::PictureOpts{}};

  mutable std::mutex _m;
  std::string _file;
  std::string _summary;
  std::thread _worker;
};

}  // namespace fpvwin
