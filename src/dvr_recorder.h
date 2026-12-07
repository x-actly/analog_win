// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace fpvwin {

// Hardware/software H.264 MP4 DVR recorder using Windows Media Foundation (zero external DLLs)
// plus WIC-based PNG screenshot saver.
class DvrRecorder {
 public:
  DvrRecorder();
  ~DvrRecorder();

  bool start(const std::string &mp4_path, int width, int height, int fps = 30);
  void stop();
  bool is_recording() const { return _recording.load(); }

  // Non-blocking: pushes a full RGBX frame (R,G,B,X top-down) onto the encoder queue.
  void push_frame(const uint8_t *rgbx, int width, int height);

  double elapsed_seconds() const;
  uint64_t frames_written() const { return _frames_written.load(); }
  std::string current_path() const;
  std::string last_error() const;

  // Save an RGBX top-down buffer as a PNG file using Windows Imaging Component (WIC).
  static bool save_png(const std::string &png_path, const uint8_t *rgbx, int width, int height,
                       std::string *err_out = nullptr);

 private:
  struct QueuedFrame {
    std::vector<uint8_t> rgbx;
    int width = 0;
    int height = 0;
    int64_t timestamp_hns = 0;  // 100-ns units
  };

  void writer_loop(std::string path, int width, int height, int fps);

  std::atomic<bool> _recording{false};
  std::atomic<bool> _stop_req{false};
  std::atomic<uint64_t> _frames_written{0};
  int64_t _start_ms = 0;

  mutable std::mutex _m;
  std::condition_variable _cv;
  std::deque<QueuedFrame> _q;
  std::string _path;
  std::string _last_err;
  std::thread _worker;
};

}  // namespace fpvwin
