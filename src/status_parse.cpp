// SPDX-License-Identifier: GPL-2.0-only
#include "status_parse.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>
#include <variant>

#include "log.h"

namespace fpvwin {

namespace {

struct JVal;
using JObj = std::map<std::string, JVal>;
using JArr = std::vector<JVal>;

struct JVal {
  std::variant<std::nullptr_t, bool, double, std::string, JArr, JObj> v{nullptr};

  bool is_null() const { return std::holds_alternative<std::nullptr_t>(v); }
  bool is_obj() const { return std::holds_alternative<JObj>(v); }
  bool is_arr() const { return std::holds_alternative<JArr>(v); }

  bool as_bool(bool def = false) const {
    if (auto *b = std::get_if<bool>(&v)) return *b;
    return def;
  }
  double as_num(double def = 0.0) const {
    if (auto *d = std::get_if<double>(&v)) return std::isfinite(*d) ? *d : def;
    return def;
  }
  int64_t as_i64(int64_t def = 0) const {
    if (auto *d = std::get_if<double>(&v)) return std::isfinite(*d) ? static_cast<int64_t>(*d) : def;
    return def;
  }
  std::string as_str(const std::string &def = "") const {
    if (auto *s = std::get_if<std::string>(&v)) return *s;
    return def;
  }
  const JVal *get(const std::string &key) const {
    auto *o = std::get_if<JObj>(&v);
    if (!o) return nullptr;
    auto it = o->find(key);
    return it == o->end() ? nullptr : &it->second;
  }
};

struct Parser {
  const char *p;
  const char *end;

  void ws() {
    while (p < end && std::isspace(static_cast<unsigned char>(*p))) ++p;
  }
  bool parse(JVal &out) {
    ws();
    if (p >= end) return false;
    switch (*p) {
      case '{': return parse_obj(out);
      case '[': return parse_arr(out);
      case '"': return parse_str_val(out);
      case 't':
        if (end - p >= 4 && std::memcmp(p, "true", 4) == 0) { p += 4; out.v = true; return true; }
        return false;
      case 'f':
        if (end - p >= 5 && std::memcmp(p, "false", 5) == 0) { p += 5; out.v = false; return true; }
        return false;
      case 'n':
        if (end - p >= 4 && std::memcmp(p, "null", 4) == 0) { p += 4; out.v = nullptr; return true; }
        if (end - p >= 3 && (std::memcmp(p, "nan", 3) == 0 || std::memcmp(p, "NaN", 3) == 0)) {
          p += 3; out.v = std::numeric_limits<double>::quiet_NaN(); return true;
        }
        return false;
      case 'N':
        if (end - p >= 3 && std::memcmp(p, "NaN", 3) == 0) {
          p += 3; out.v = std::numeric_limits<double>::quiet_NaN(); return true;
        }
        return false;
      case 'i':
      case 'I':
        if (end - p >= 3 && (std::memcmp(p, "inf", 3) == 0 || std::memcmp(p, "Inf", 3) == 0)) {
          p += 3;
          if (end - p >= 5 && std::memcmp(p, "inity", 5) == 0) p += 5;
          out.v = std::numeric_limits<double>::infinity();
          return true;
        }
        return false;
      default: return parse_num(out);
    }
  }
  bool parse_str(std::string &s) {
    ws();
    if (p >= end || *p != '"') return false;
    ++p;
    s.clear();
    while (p < end) {
      char c = *p++;
      if (c == '"') return true;
      if (c == '\\' && p < end) {
        char e = *p++;
        switch (e) {
          case '"': s.push_back('"'); break;
          case '\\': s.push_back('\\'); break;
          case '/': s.push_back('/'); break;
          case 'b': s.push_back('\b'); break;
          case 'f': s.push_back('\f'); break;
          case 'n': s.push_back('\n'); break;
          case 'r': s.push_back('\r'); break;
          case 't': s.push_back('\t'); break;
          case 'u':
            if (end - p >= 4) {
              char hex[5] = {p[0], p[1], p[2], p[3], 0};
              unsigned code = static_cast<unsigned>(std::strtoul(hex, nullptr, 16));
              p += 4;
              if (code < 0x80) s.push_back(static_cast<char>(code));
              else if (code < 0x800) {
                s.push_back(static_cast<char>(0xC0 | (code >> 6)));
                s.push_back(static_cast<char>(0x80 | (code & 0x3F)));
              } else {
                s.push_back(static_cast<char>(0xE0 | (code >> 12)));
                s.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                s.push_back(static_cast<char>(0x80 | (code & 0x3F)));
              }
            }
            break;
          default: s.push_back(e); break;
        }
      } else {
        s.push_back(c);
      }
    }
    return false;
  }
  bool parse_str_val(JVal &out) {
    std::string s;
    if (!parse_str(s)) return false;
    out.v = std::move(s);
    return true;
  }
  bool parse_num(JVal &out) {
    // Handle -inf / -nan emitted by snprintf
    if (p < end && *p == '-' && end - p >= 4 &&
        (std::memcmp(p + 1, "inf", 3) == 0 || std::memcmp(p + 1, "nan", 3) == 0)) {
      p += 4;
      out.v = std::numeric_limits<double>::quiet_NaN();
      return true;
    }
    char *q = nullptr;
    double d = std::strtod(p, &q);
    if (q == p) return false;
    p = q;
    out.v = d;
    return true;
  }
  bool parse_arr(JVal &out) {
    ++p;  // '['
    JArr arr;
    ws();
    if (p < end && *p == ']') { ++p; out.v = std::move(arr); return true; }
    while (p < end) {
      JVal item;
      if (!parse(item)) return false;
      arr.push_back(std::move(item));
      ws();
      if (p < end && *p == ',') { ++p; continue; }
      if (p < end && *p == ']') { ++p; out.v = std::move(arr); return true; }
      return false;
    }
    return false;
  }
  bool parse_obj(JVal &out) {
    ++p;  // '{'
    JObj obj;
    ws();
    if (p < end && *p == '}') { ++p; out.v = std::move(obj); return true; }
    while (p < end) {
      std::string k;
      if (!parse_str(k)) return false;
      ws();
      if (p >= end || *p != ':') return false;
      ++p;
      JVal val;
      if (!parse(val)) return false;
      obj[std::move(k)] = std::move(val);
      ws();
      if (p < end && *p == ',') { ++p; continue; }
      if (p < end && *p == '}') { ++p; out.v = std::move(obj); return true; }
      return false;
    }
    return false;
  }
};

}  // namespace

bool SpectrumData::empty() const {
  if (!valid) return true;
  for (float v : db)
    if (!std::isnan(v)) return false;
  return true;
}

bool KeepingUp::update(const RadioStatusData &st, bool watching, int64_t now_ms) {
  const int64_t queued = st.queue_dropped + st.decode_dropped;
  if (watching && (queued > queued_seen || st.load() > kFullLoad)) held_until = now_ms + kHoldMs;
  queued_seen = queued;
  const bool b = watching && (now_ms < held_until || st.late_busy >= kLateBlocks);
  if (b != behind) {
    behind = b;
    KP_LOGI("app: can't keep up: advice %s (busier thread %.0f%%, lost in queues %lld, stream late busy %lld)",
            b ? "up" : "down", st.load() * 100.0, static_cast<long long>(queued),
            static_cast<long long>(st.late_busy));
  }
  return b;
}

RadioStatusData parse_radio_status(const std::string &json) {
  RadioStatusData d;
  JVal root;
  Parser ps{json.data(), json.data() + json.size()};
  if (!ps.parse(root) || !root.is_obj()) return d;

  if (auto *v = root.get("mode")) {
    const std::string m = v->as_str();
    if (m == "idle") d.mode = RadioMode::Idle;
    else if (m == "scan") d.mode = RadioMode::Scan;
    else if (m == "watch") d.mode = RadioMode::Watch;
    else if (m == "test") d.mode = RadioMode::Test;
    else if (m == "sweep") d.mode = RadioMode::Sweep;
  }
  if (auto *v = root.get("open")) d.open = v->as_bool(false);
  else d.open = true;
  if (auto *v = root.get("usb3")) d.usb3 = v->as_bool();
  if (auto *v = root.get("dead")) d.dead = v->as_bool();
  if (auto *v = root.get("wedged")) d.wedged = v->as_bool();
  if (auto *v = root.get("rx_state")) d.rx_state = v->as_str();
  if (auto *v = root.get("rx_error")) d.rx_error = v->as_str();
  if (auto *v = root.get("last_fault")) d.last_fault = v->as_str();
  if (auto *v = root.get("banks")) d.banks = v->as_i64(-1);
  if (auto *v = root.get("restarts")) d.restarts = v->as_i64();

  if (auto *v = root.get("stream_dropped")) d.stream_dropped = v->as_i64();
  if (auto *v = root.get("dropped")) d.queue_dropped = v->as_i64();
  if (auto *v = root.get("decode_dropped")) d.decode_dropped = v->as_i64();
  if (auto *v = root.get("late_busy")) d.late_busy = v->as_i64();
  if (auto *v = root.get("dsp_load")) d.dsp_load = v->as_num();
  if (auto *v = root.get("decode_load")) d.decode_load = v->as_num();

  if (auto *v = root.get("watch_hz")) d.watch_hz = v->as_num();
  if (auto *v = root.get("watch_msps")) d.watch_msps = v->as_num();
  if (auto *v = root.get("fallback")) d.fallback = v->as_bool();
  if (auto *v = root.get("gain_auto")) d.gain_auto = v->as_bool(true);
  if (auto *v = root.get("gain_db")) d.gain_db = v->as_num();
  if (auto *v = root.get("snr_db"); v && !v->is_null()) d.snr_db = v->as_num();

  if (auto *vo = root.get("video"); vo && vo->is_obj()) {
    d.video.present = true;
    if (auto *v = vo->get("locked")) d.video.locked = v->as_bool();
    if (auto *v = vo->get("std")) d.video.std_name = v->as_str();
    if (auto *v = vo->get("colour")) d.video.colour = v->as_bool();
    if (auto *v = vo->get("fps")) d.video.fps = v->as_num();
  }
  if (auto *ao = root.get("antennas"); ao && ao->is_obj()) {
    d.antennas.present = true;
    if (auto *v = ao->get("diversity")) {
      const std::string s = v->as_str();
      if (s == "combine") d.antennas.diversity = kp::Diversity::Combine;
      else if (s == "best") d.antennas.diversity = kp::Diversity::Best;
      else d.antennas.diversity = kp::Diversity::Off;
    }
    if (auto *v = ao->get("active")) d.antennas.active = static_cast<int>(v->as_i64());
    if (auto *v = ao->get("snr_a")) d.antennas.snr_a = v->as_num();
    if (auto *v = ao->get("snr_b")) d.antennas.snr_b = v->as_num();
    if (auto *v = ao->get("snr_c")) d.antennas.snr_c = v->as_num();
  }
  if (auto *v = root.get("scan_step")) d.scan_step = static_cast<int>(v->as_i64());
  if (auto *v = root.get("scan_steps")) d.scan_steps = static_cast<int>(v->as_i64());
  if (auto *pa = root.get("pilots"); pa && pa->is_arr()) {
    for (const auto &item : std::get<JArr>(pa->v)) {
      if (!item.is_obj()) continue;
      PilotInfo pi;
      if (auto *v = item.get("mhz")) pi.mhz = v->as_num();
      if (auto *v = item.get("name")) pi.name = v->as_str();
      if (auto *v = item.get("snr")) pi.snr_db = static_cast<float>(v->as_num());
      if (auto *v = item.get("std")) pi.std_name = v->as_str();
      if (auto *v = item.get("age_s")) pi.age_s = v->as_i64();
      d.pilots.push_back(std::move(pi));
    }
  }
  if (auto *to = root.get("test"); to && to->is_obj()) {
    d.test.present = true;
    if (auto *v = to->get("done")) d.test.done = v->as_bool();
    if (auto *v = to->get("rate_msps")) d.test.rate_msps = v->as_num();
    if (auto *v = to->get("seconds")) d.test.seconds = v->as_num();
    if (auto *v = to->get("banks")) d.test.banks = v->as_i64();
    if (auto *v = to->get("expected")) d.test.expected = v->as_i64();
    if (auto *v = to->get("seq_gaps")) d.test.seq_gaps = v->as_i64();
    if (auto *v = to->get("restarts")) d.test.restarts = v->as_i64();
  }
  return d;
}

SpectrumData parse_spectrum(const std::string &json) {
  SpectrumData sp;
  JVal root;
  Parser ps{json.data(), json.data() + json.size()};
  if (!ps.parse(root) || !root.is_obj()) return sp;

  auto *arr = root.get("db");
  auto *bin = root.get("bin_mhz");
  if (!arr || !arr->is_arr() || !bin || !(bin->as_num() > 0.0)) return sp;

  sp.valid = true;
  if (auto *v = root.get("first_mhz")) sp.first_mhz = v->as_num();
  sp.bin_mhz = bin->as_num();
  if (auto *v = root.get("at_mhz")) sp.at_mhz = v->as_num();
  if (auto *v = root.get("at_width_mhz")) sp.at_width_mhz = v->as_num(33.0);
  if (auto *v = root.get("sweeps")) sp.sweeps = static_cast<int>(v->as_i64());

  const auto &db_arr = std::get<JArr>(arr->v);
  sp.db.reserve(db_arr.size());
  for (const auto &el : db_arr) {
    if (el.is_null()) sp.db.push_back(std::numeric_limits<float>::quiet_NaN());
    else sp.db.push_back(static_cast<float>(el.as_num(std::numeric_limits<double>::quiet_NaN())));
  }

  if (auto *ca = root.get("carriers"); ca && ca->is_arr()) {
    for (const auto &el : std::get<JArr>(ca->v)) {
      if (!el.is_obj()) continue;
      double mhz = el.get("mhz") ? el.get("mhz")->as_num(0.0) : 0.0;
      if (!(mhz > 0.0)) continue;
      Carrier c;
      c.mhz = mhz;
      if (auto *v = el.get("width")) c.width_mhz = v->as_num();
      if (auto *v = el.get("snr")) c.snr_db = static_cast<float>(v->as_num());
      if (auto *v = el.get("kind")) c.kind = signal_kind_from_code(v->as_str());
      sp.carriers.push_back(c);
    }
  }

  if (auto *sa = root.get("signals"); sa && sa->is_arr()) {
    for (const auto &el : std::get<JArr>(sa->v)) {
      if (!el.is_obj()) continue;
      auto kind_opt = el.get("kind") ? signal_kind_from_code(el.get("kind")->as_str()) : std::nullopt;
      if (!kind_opt.has_value()) continue;
      double lo = el.get("lo_mhz") ? el.get("lo_mhz")->as_num(0.0) : 0.0;
      double hi = el.get("hi_mhz") ? el.get("hi_mhz")->as_num(0.0) : 0.0;
      if (!(hi > lo)) continue;
      AirSignal s;
      s.lo_mhz = lo;
      s.hi_mhz = hi;
      s.kind = *kind_opt;
      s.label = el.get("label") ? el.get("label")->as_str(signal_kind_label(*kind_opt)) : signal_kind_label(*kind_opt);
      s.active = el.get("active") ? el.get("active")->as_bool(true) : true;
      sp.signals.push_back(std::move(s));
    }
  }
  return sp;
}

}  // namespace fpvwin
