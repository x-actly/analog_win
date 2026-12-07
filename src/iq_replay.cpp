// SPDX-License-Identifier: GPL-2.0-only
#include "iq_replay.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

#include "log.h"

namespace fpvwin {

namespace {

// Read optional companion .json next to PREFIX.cs16 for sample_rate & shift_hz
void read_companion_meta(const std::string &cs16_path, double &fs, double &shift_hz) {
  std::filesystem::path jp = cs16_path;
  jp.replace_extension(".json");
  std::ifstream f(jp);
  if (!f) return;
  std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  auto find_num = [&](const char *key, double &dst) {
    const auto pos = txt.find(key);
    if (pos == std::string::npos) return;
    const auto col = txt.find(':', pos);
    if (col == std::string::npos) return;
    const double v = std::strtod(txt.c_str() + col + 1, nullptr);
    if (v != 0.0) dst = v;
  };
  find_num("\"sample_rate\"", fs);
  find_num("\"shift_hz\"", shift_hz);
}

}  // namespace

IqReplay::~IqReplay() { stop(); }

bool IqReplay::start(const std::string &cs16_path, kp::FrameSink sink, kp::PictureOpts initial_opts) {
  stop();
  std::error_code ec;
  if (!std::filesystem::exists(cs16_path, ec)) return false;

  double fs = 40e6;
  double shift_hz = 0.0;
  read_companion_meta(cs16_path, fs, shift_hz);

  _picture.store(initial_opts, std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lk(_m);
    _file = std::filesystem::path(cs16_path).filename().string();
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s (%.0f MS/s)", _file.c_str(), fs * 1e-6);
    _summary = buf;
  }
  _progress = 0.0f;
  _stop_req = false;
  _playing = true;
  _worker = std::thread(&IqReplay::run_loop, this, cs16_path, fs, shift_hz, std::move(sink));
  KP_LOGI("replay: started %s (fs=%.0f MS/s, shift=%.1f MHz)", cs16_path.c_str(), fs * 1e-6, shift_hz * 1e-6);
  return true;
}

void IqReplay::stop() {
  _stop_req = true;
  if (_worker.joinable()) _worker.join();
  _playing = false;
}

std::string IqReplay::current_file() const {
  std::lock_guard<std::mutex> lk(_m);
  return _file;
}

std::string IqReplay::status_summary() const {
  std::lock_guard<std::mutex> lk(_m);
  return _summary;
}

void IqReplay::run_loop(std::string path, double fs, double shift_hz, kp::FrameSink sink) {
  FILE *f = std::fopen(path.c_str(), "rb");
  if (!f) {
    _playing = false;
    return;
  }
  std::fseek(f, 0, SEEK_END);
  const int64_t total_bytes = std::ftell(f);
  std::fseek(f, 0, SEEK_SET);
  const int64_t total_samples = std::max<int64_t>(1, total_bytes / 4);

  kp::FrontEnd fe(fs, shift_hz, std::move(sink));
  constexpr size_t kChunk = 8192;  // ~205 us at 40 MS/s
  std::vector<int16_t> raw(kChunk * 2);
  std::vector<kp::cf> iq(kChunk);
  std::vector<float> fm;

  using clk = std::chrono::steady_clock;
  auto t_start = clk::now();
  int64_t samples_played = 0;
  int64_t file_pos_samples = 0;

  while (!_stop_req.load()) {
    const size_t got = std::fread(raw.data(), 4, kChunk, f);
    if (got == 0) {
      if (_loop.load()) {
        std::fseek(f, 0, SEEK_SET);
        file_pos_samples = 0;
        continue;
      }
      break;
    }
    for (size_t i = 0; i < got; ++i) {
      iq[i] = kp::cf(static_cast<float>(raw[2 * i]) * (1.0f / 16.0f),
                     static_cast<float>(raw[2 * i + 1]) * (1.0f / 16.0f));
    }

    fe.set_picture(_picture.load(std::memory_order_relaxed));
    fe.demod(iq.data(), got, fm);
    const double t_now = std::chrono::duration<double>(clk::now().time_since_epoch()).count();
    fe.decode(fm, t_now);

    file_pos_samples += static_cast<int64_t>(got);
    samples_played += static_cast<int64_t>(got);
    _progress.store(static_cast<float>(file_pos_samples) / static_cast<float>(total_samples),
                    std::memory_order_relaxed);

    // Pace to real time
    const double target_s = static_cast<double>(samples_played) / fs;
    const double elapsed_s = std::chrono::duration<double>(clk::now() - t_start).count();
    if (target_s > elapsed_s + 0.002) {
      const auto sleep_us = static_cast<int64_t>((target_s - elapsed_s) * 1e6);
      if (sleep_us > 0 && sleep_us < 100000) {
        std::this_thread::sleep_for(std::chrono::microseconds(sleep_us));
      }
    }
  }

  std::fclose(f);
  _playing = false;
  KP_LOGI("replay: stopped %s", path.c_str());
}

}  // namespace fpvwin
