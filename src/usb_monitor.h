// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace fpvwin {

struct UsbAdapterInfo {
  uint16_t vid = 0;
  uint16_t pid = 0;
  uint16_t realtek_pid = 0;  // canonical PID from wsdr::realtek_pid()
  int bus = 0;
  std::string port_path;
  bool superspeed = false;
  bool winusb_ok = false;
  std::string open_error;
  std::string label;
};

class UsbMonitor {
 public:
  // Enumerate all connected Realtek 8822B/8822C adapters visible to libusb.
  static std::vector<UsbAdapterInfo> scan_adapters();

  // Attempt USB 2 -> USB 3 mode switch on an RTL8812BU adapter.
  // Returns true if switch was requested (device will re-enumerate in 1-3 s).
  static bool request_usb3(const UsbAdapterInfo &dev, std::string &status_out, bool force = false);
};

}  // namespace fpvwin
