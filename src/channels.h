// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace fpvwin {

struct Channel {
  char band = 'R';
  int number = 1;
  int mhz = 5658;
  std::string name() const { return std::string(1, band) + std::to_string(number); }
};

struct BandInfo {
  char code;
  const char *label;
};

enum class SignalKind { Dji, HdZero, HdZeroNarrow, Digital, Wifi };

const char *signal_kind_label(SignalKind k);
std::optional<SignalKind> signal_kind_from_code(const std::string &code);

enum class ChannelSystem { Analog = 0, Dji = 1, HdZero = 2 };
const char *channel_system_label(ChannelSystem s);

struct Marker {
  std::string name;
  double mhz = 0.0;
  bool wide = false;
  std::optional<Channel> channel;
};

struct Spot {
  double mhz = 0.0;
  std::optional<Marker> marker;
  std::optional<Channel> channel;
  std::optional<SignalKind> kind;

  std::string name() const;
  bool digital() const { return kind.has_value() || (marker.has_value() && !channel.has_value()); }
};

struct Plan {
  std::string title;
  std::vector<Marker> markers;
  bool analog = true;
  int span_lo = 5635;
  int span_hi = 5955;

  bool has_wide() const;
  std::optional<Marker> near_marker(double mhz, double width_mhz) const;
  Spot spot(double mhz, double width_mhz, char prefer_band) const;
  Spot spot(const Marker &m) const;
};

constexpr double kSameChannelMhz = 4.0;
constexpr double kWideMhz = 30.0;
constexpr int kLowSpanLo = 5340, kLowSpanHi = 5640;
constexpr int kMainSpanLo = 5635, kMainSpanHi = 5955;

const std::vector<BandInfo> &all_bands();
std::vector<Channel> channels_of(char band);
int band_index(char band);
std::optional<Channel> nearest_channel(double mhz, char prefer_band = 0, double max_off = 6.0);

Plan analog_plan(char band);
const std::vector<std::string> &dji_models();
const Plan &dji_plan(int model_index);
const Plan &hdzero_plan();
Plan plan_for(ChannelSystem sys, char band, int dji_model);

}  // namespace fpvwin
