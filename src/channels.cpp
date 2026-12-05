// SPDX-License-Identifier: GPL-2.0-only
#include "channels.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace fpvwin {

const char *signal_kind_label(SignalKind k) {
  switch (k) {
    case SignalKind::Dji: return "DJI";
    case SignalKind::HdZero: return "HDZero";
    case SignalKind::HdZeroNarrow: return "HDZero narrow";
    case SignalKind::Digital: return "Digital";
    case SignalKind::Wifi: return "Wi-Fi";
  }
  return "Digital";
}

std::optional<SignalKind> signal_kind_from_code(const std::string &code) {
  if (code == "dji") return SignalKind::Dji;
  if (code == "hdzero") return SignalKind::HdZero;
  if (code == "hdzero_narrow") return SignalKind::HdZeroNarrow;
  if (code == "digital") return SignalKind::Digital;
  if (code == "wifi") return SignalKind::Wifi;
  return std::nullopt;
}

const char *channel_system_label(ChannelSystem s) {
  switch (s) {
    case ChannelSystem::Analog: return "Analog";
    case ChannelSystem::Dji: return "DJI";
    case ChannelSystem::HdZero: return "HDZero";
  }
  return "Analog";
}

std::string Spot::name() const {
  std::string base;
  if (marker.has_value()) base = marker->name;
  else if (channel.has_value()) base = channel->name();
  else base = std::to_string(static_cast<int>(std::llround(mhz)));
  if (kind.has_value()) return std::string(signal_kind_label(*kind)) + " " + base;
  return base;
}

const std::vector<BandInfo> &all_bands() {
  static const std::vector<BandInfo> kBands = {
      {'R', "Raceband"}, {'F', "Fatshark"}, {'A', "Boscam A"},
      {'B', "Boscam B"}, {'E', "Boscam E"}, {'L', "Lowband"},
  };
  return kBands;
}

std::vector<Channel> channels_of(char band) {
  static constexpr std::array<int, 8> kA = {5865, 5845, 5825, 5805, 5785, 5765, 5745, 5725};
  static constexpr std::array<int, 8> kB = {5733, 5752, 5771, 5790, 5809, 5828, 5847, 5866};
  static constexpr std::array<int, 8> kE = {5705, 5685, 5665, 5645, 5885, 5905, 5925, 5945};
  static constexpr std::array<int, 8> kF = {5740, 5760, 5780, 5800, 5820, 5840, 5860, 5880};
  static constexpr std::array<int, 8> kR = {5658, 5695, 5732, 5769, 5806, 5843, 5880, 5917};
  static constexpr std::array<int, 8> kL = {5362, 5399, 5436, 5473, 5510, 5547, 5584, 5621};

  const std::array<int, 8> *freqs = &kR;
  switch (band) {
    case 'A': freqs = &kA; break;
    case 'B': freqs = &kB; break;
    case 'E': freqs = &kE; break;
    case 'F': freqs = &kF; break;
    case 'L': freqs = &kL; break;
    case 'R':
    default: band = 'R'; freqs = &kR; break;
  }
  std::vector<Channel> out;
  out.reserve(8);
  for (int i = 0; i < 8; ++i) out.push_back(Channel{band, i + 1, (*freqs)[i]});
  return out;
}

int band_index(char band) {
  const auto &b = all_bands();
  for (size_t i = 0; i < b.size(); ++i)
    if (b[i].code == band) return static_cast<int>(i);
  return 0;
}

std::optional<Channel> nearest_channel(double mhz, char prefer_band, double max_off) {
  std::vector<char> order;
  if (prefer_band != 0) order.push_back(prefer_band);
  for (const auto &b : all_bands()) {
    if (std::find(order.begin(), order.end(), b.code) == order.end()) order.push_back(b.code);
  }
  std::optional<Channel> best;
  double best_off = max_off;
  for (char b : order) {
    for (const auto &c : channels_of(b)) {
      const double off = std::fabs(c.mhz - mhz);
      if (off < best_off - 0.01) {
        best_off = off;
        best = c;
      }
    }
  }
  return best;
}

bool Plan::has_wide() const {
  for (const auto &m : markers)
    if (m.wide) return true;
  return false;
}

std::optional<Marker> Plan::near_marker(double mhz, double width_mhz) const {
  const bool hw = has_wide();
  std::optional<Marker> best;
  double best_off = kSameChannelMhz;
  for (const auto &m : markers) {
    const double off = std::fabs(m.mhz - mhz);
    if (off < kSameChannelMhz && (!hw || m.wide == (width_mhz >= kWideMhz))) {
      if (!best.has_value() || off < best_off) {
        best_off = off;
        best = m;
      }
    }
  }
  return best;
}

Spot Plan::spot(double mhz, double width_mhz, char prefer_band) const {
  auto m = near_marker(mhz, width_mhz);
  auto ch = m.has_value() ? m->channel : nearest_channel(mhz, prefer_band, kSameChannelMhz);
  return Spot{mhz, m, ch, std::nullopt};
}

Spot Plan::spot(const Marker &m) const { return Spot{m.mhz, m, m.channel, std::nullopt}; }

Plan analog_plan(char band) {
  const auto &b = all_bands();
  std::string title = "Raceband";
  for (const auto &bi : b)
    if (bi.code == band) title = bi.label;
  Plan p;
  p.title = title;
  p.analog = true;
  p.span_lo = (band == 'L') ? kLowSpanLo : kMainSpanLo;
  p.span_hi = (band == 'L') ? kLowSpanHi : kMainSpanHi;
  for (const auto &c : channels_of(band)) {
    p.markers.push_back(Marker{c.name(), static_cast<double>(c.mhz), false, c});
  }
  return p;
}

const std::vector<std::string> &dji_models() {
  static const std::vector<std::string> kModels = {"V1/V2", "O3", "O4"};
  return kModels;
}

const Plan &dji_plan(int model_index) {
  static const std::vector<Plan> kPlans = [] {
    std::vector<Plan> out;
    // DJI V1/V2 (also Walksnail Avatar)
    {
      Plan p{"DJI V1/V2", {}, false, kMainSpanLo, kMainSpanHi};
      const int f25[8] = {5660, 5695, 5735, 5770, 5805, 5878, 5914, 5839};
      for (int i = 0; i < 8; ++i)
        p.markers.push_back(Marker{"CH" + std::to_string(i + 1), static_cast<double>(f25[i]), false, std::nullopt});
      p.markers.push_back(Marker{"CH1 50M", 5695.0, true, std::nullopt});
      p.markers.push_back(Marker{"CH2 50M", 5770.0, true, std::nullopt});
      p.markers.push_back(Marker{"CH3 50M", 5878.0, true, std::nullopt});
      p.markers.push_back(Marker{"CH8 50M", 5839.0, true, std::nullopt});
      out.push_back(std::move(p));
    }
    // DJI O3
    {
      Plan p{"DJI O3",
             {
                 {"CH1", 5768.5, false, std::nullopt},
                 {"CH2", 5804.5, false, std::nullopt},
                 {"CH3", 5839.5, false, std::nullopt},
                 {"40M", 5794.5, true, std::nullopt},
             },
             false, kMainSpanLo, kMainSpanHi};
      out.push_back(std::move(p));
    }
    // DJI O4
    {
      Plan p{"DJI O4",
             {
                 {"CH1", 5768.5, false, std::nullopt},
                 {"CH2", 5789.5, false, std::nullopt},
                 {"CH3", 5814.5, false, std::nullopt},
                 {"40/60M", 5794.5, true, std::nullopt},
             },
             false, kMainSpanLo, kMainSpanHi};
      out.push_back(std::move(p));
    }
    return out;
  }();
  const int idx = std::clamp(model_index, 0, static_cast<int>(kPlans.size()) - 1);
  return kPlans[idx];
}

const Plan &hdzero_plan() {
  static const Plan kPlan = [] {
    Plan p{"HDZero", {}, false, kMainSpanLo, kMainSpanHi};
    auto r = channels_of('R');
    auto e = channels_of('E');
    auto f = channels_of('F');
    std::vector<Channel> all = r;
    all.push_back(e[0]);
    all.push_back(f[0]);
    all.push_back(f[1]);
    all.push_back(f[3]);
    std::sort(all.begin(), all.end(), [](const Channel &a, const Channel &b) { return a.mhz < b.mhz; });
    for (const auto &c : all) p.markers.push_back(Marker{c.name(), static_cast<double>(c.mhz), false, std::nullopt});
    return p;
  }();
  return kPlan;
}

Plan plan_for(ChannelSystem sys, char band, int dji_model) {
  switch (sys) {
    case ChannelSystem::Analog: return analog_plan(band);
    case ChannelSystem::Dji: return dji_plan(dji_model);
    case ChannelSystem::HdZero: return hdzero_plan();
  }
  return analog_plan(band);
}

}  // namespace fpvwin
