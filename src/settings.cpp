// SPDX-License-Identifier: GPL-2.0-only
#include "settings.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fpvwin {

float Settings::brightness_gain() const {
  if (!brightness_set) return 1.0f;
  const float v = std::clamp(brightness, 0.0f, 1.0f);
  constexpr float kR = 0.5f, kA = 0.17883277f, kB = 0.28466892f, kC = 0.55991073f;
  const float hlg = (v <= kR) ? (v / kR) * (v / kR) : std::exp((v - kC) / kA) + kB;
  const float linear = std::clamp(hlg / 12.0f, 0.0f, 1.0f);
  return 0.15f + linear * 1.15f;
}

std::string Settings::pilot_label(const std::string &ch_name) const {
  auto it = pilot_labels.find(ch_name);
  return (it != pilot_labels.end()) ? it->second : std::string{};
}

void Settings::set_pilot_label(const std::string &ch_name, const std::string &label) {
  if (label.empty()) pilot_labels.erase(ch_name);
  else pilot_labels[ch_name] = label;
}

void Settings::choose(const std::optional<Channel> &ch, double mhz) {
  channel_mhz = ch.has_value() ? ch->mhz : static_cast<int>(std::llround(mhz));
  if (ch.has_value()) band = ch->band;
}

std::string Settings::config_dir() {
  const char *appdata = std::getenv("APPDATA");
  std::filesystem::path p = (appdata && *appdata) ? std::filesystem::path(appdata) / "FPV-for-Windows"
                                                  : std::filesystem::current_path() / "config";
  std::error_code ec;
  std::filesystem::create_directories(p, ec);
  return p.string();
}

std::string Settings::config_path() {
  return (std::filesystem::path(config_dir()) / "settings.ini").string();
}

void Settings::load() {
  std::ifstream f(config_path());
  if (!f) return;
  std::string line;
  while (std::getline(f, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const auto eq = line.find('=');
    if (eq == std::string::npos) continue;
    const std::string k = line.substr(0, eq);
    const std::string v = line.substr(eq + 1);
    try {
      if (k == "channel_mhz") channel_mhz = std::stoi(v);
      else if (k == "band" && !v.empty()) band = v[0];
      else if (k == "wide") wide = (v == "1" || v == "true");
      else if (k == "fit") fit = static_cast<FitMode>(std::clamp(std::stoi(v), 0, 2));
      else if (k == "scale") scale = std::clamp(std::stof(v), kScaleMin, kScaleMax);
      else if (k == "goggles") goggles = (v == "1" || v == "true");
      else if (k == "goggles_scale") goggles_scale = std::clamp(std::stof(v), kScaleMin, kScaleMax);
      else if (k == "eye_spacing") eye_spacing = std::clamp(std::stof(v), -1.0f, 1.0f);
      else if (k == "eye_offset_x") eye_offset_x = std::clamp(std::stof(v), -1.0f, 1.0f);
      else if (k == "eye_offset_y") eye_offset_y = std::clamp(std::stof(v), -1.0f, 1.0f);
      else if (k == "brightness_set") brightness_set = (v == "1" || v == "true");
      else if (k == "brightness") brightness = std::clamp(std::stof(v), 0.0f, 1.0f);
      else if (k == "contrast") contrast = std::clamp(std::stof(v), 0.5f, 1.8f);
      else if (k == "saturation") saturation = std::clamp(std::stof(v), 0.0f, 2.0f);
      else if (k == "gamma") gamma = std::clamp(std::stof(v), 0.5f, 1.8f);
      else if (k == "sharpen") sharpen = std::clamp(std::stof(v), 0.0f, 1.0f);
      else if (k == "overscan") overscan = std::clamp(std::stof(v), 0.0f, 0.08f);
      else if (k == "hold_timeout_s") hold_timeout_s = std::clamp(std::stof(v), 0.5f, 5.0f);
      else if (k == "luma_comb") comb = (v == "1" || v == "true");
      else if (k == "smooth_lines") smooth_lines = (v == "1" || v == "true");
      else if (k == "max_screen_hz") max_screen_hz = (v == "1" || v == "true");
      else if (k == "vsync") vsync = (v == "1" || v == "true");
      else if (k == "rate40") rate40 = (v == "1" || v == "true");
      else if (k == "diversity_mode") {
        if (v == "OFF") diversity = kp::Diversity::Off;
        else if (v == "BEST") diversity = kp::Diversity::Best;
        else diversity = kp::Diversity::Combine;
      } else if (k == "offset_tune") offset_tune = (v == "1" || v == "true");
      else if (k == "blind_spot_repair") blind_spot_repair = (v == "1" || v == "true");
      else if (k == "gain_auto") gain_auto = (v == "1" || v == "true");
      else if (k == "gain_db") gain_db = std::clamp(std::stof(v), 0.0f, kGainMax);
      else if (k == "spectrum_marks") {
        if (v == "DJI") spectrum_system = ChannelSystem::Dji;
        else if (v == "HDZERO") spectrum_system = ChannelSystem::HdZero;
        else spectrum_system = ChannelSystem::Analog;
      } else if (k == "dji_model") dji_model = std::clamp(std::stoi(v), 0, 2);
      else if (k == "spectrum_waterfall") spectrum_waterfall = (v == "1" || v == "true");
      else if (k == "win_x") win_x = std::stoi(v);
      else if (k == "win_y") win_y = std::stoi(v);
      else if (k == "win_w") win_w = std::clamp(std::stoi(v), 640, 7680);
      else if (k == "win_h") win_h = std::clamp(std::stoi(v), 480, 4320);
      else if (k == "win_maximized") win_maximized = (v == "1" || v == "true");
      else if (k == "sidebar_open") sidebar_open = (v == "1" || v == "true");
      else if (k == "sidebar_width") sidebar_width = std::clamp(std::stof(v), 280.0f, 640.0f);
      else if (k == "spectrum_dock_open") spectrum_dock_open = (v == "1" || v == "true");
      else if (k == "spectrum_height") spectrum_height = std::clamp(std::stof(v), 170.0f, 520.0f);
      else if (k == "hud_overlay") hud_overlay = (v == "1" || v == "true");
      else if (k.rfind("pilot_", 0) == 0 && k.size() > 6 && !v.empty()) {
        pilot_labels[k.substr(6)] = v;
      }
    } catch (...) {
    }
  }
}

void Settings::save() const {
  std::ofstream f(config_path(), std::ios::trunc);
  if (!f) return;
  const char *div_name = diversity == kp::Diversity::Off    ? "OFF"
                         : diversity == kp::Diversity::Best ? "BEST"
                                                            : "COMBINE";
  const char *sys_name = spectrum_system == ChannelSystem::Dji      ? "DJI"
                         : spectrum_system == ChannelSystem::HdZero ? "HDZERO"
                                                                    : "ANALOG";
  f << "channel_mhz=" << channel_mhz << "\n"
    << "band=" << band << "\n"
    << "wide=" << (wide ? 1 : 0) << "\n"
    << "fit=" << static_cast<int>(fit) << "\n"
    << "scale=" << scale << "\n"
    << "goggles=" << (goggles ? 1 : 0) << "\n"
    << "goggles_scale=" << goggles_scale << "\n"
    << "eye_spacing=" << eye_spacing << "\n"
    << "eye_offset_x=" << eye_offset_x << "\n"
    << "eye_offset_y=" << eye_offset_y << "\n"
    << "brightness_set=" << (brightness_set ? 1 : 0) << "\n"
    << "brightness=" << brightness << "\n"
    << "contrast=" << contrast << "\n"
    << "saturation=" << saturation << "\n"
    << "gamma=" << gamma << "\n"
    << "sharpen=" << sharpen << "\n"
    << "overscan=" << overscan << "\n"
    << "hold_timeout_s=" << hold_timeout_s << "\n"
    << "luma_comb=" << (comb ? 1 : 0) << "\n"
    << "smooth_lines=" << (smooth_lines ? 1 : 0) << "\n"
    << "max_screen_hz=" << (max_screen_hz ? 1 : 0) << "\n"
    << "vsync=" << (vsync ? 1 : 0) << "\n"
    << "rate40=" << (rate40 ? 1 : 0) << "\n"
    << "diversity_mode=" << div_name << "\n"
    << "offset_tune=" << (offset_tune ? 1 : 0) << "\n"
    << "blind_spot_repair=" << (blind_spot_repair ? 1 : 0) << "\n"
    << "gain_auto=" << (gain_auto ? 1 : 0) << "\n"
    << "gain_db=" << gain_db << "\n"
    << "spectrum_marks=" << sys_name << "\n"
    << "dji_model=" << dji_model << "\n"
    << "spectrum_waterfall=" << (spectrum_waterfall ? 1 : 0) << "\n"
    << "win_x=" << win_x << "\n"
    << "win_y=" << win_y << "\n"
    << "win_w=" << win_w << "\n"
    << "win_h=" << win_h << "\n"
    << "win_maximized=" << (win_maximized ? 1 : 0) << "\n"
    << "sidebar_open=" << (sidebar_open ? 1 : 0) << "\n"
    << "sidebar_width=" << sidebar_width << "\n"
    << "spectrum_dock_open=" << (spectrum_dock_open ? 1 : 0) << "\n"
    << "spectrum_height=" << spectrum_height << "\n"
    << "hud_overlay=" << (hud_overlay ? 1 : 0) << "\n";
  for (const auto &[ch, lbl] : pilot_labels) {
    if (!lbl.empty()) f << "pilot_" << ch << "=" << lbl << "\n";
  }
}

}  // namespace fpvwin
