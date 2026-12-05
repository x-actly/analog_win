// SPDX-License-Identifier: GPL-2.0-only
#include "usb_monitor.h"

#include <libusb.h>

#include <cstdio>
#include <memory>

#include "receiver.h"
#include "usbmode.h"

namespace fpvwin {

namespace {

std::string make_port_path(libusb_device *d) {
  uint8_t ports[8]{};
  const int n = libusb_get_port_numbers(d, ports, sizeof(ports));
  std::string out;
  for (int i = 0; i < n; ++i) {
    if (i) out += '.';
    out += std::to_string(ports[i]);
  }
  return out;
}

std::string adapter_friendly_name(uint16_t vid, uint16_t pid, uint16_t rpid) {
  if (vid == 0x2357 && pid == 0x0115) return "TP-Link Archer T4U v3 (RTL8812BU)";
  if (vid == 0x2357 && pid == 0x012D) return "TP-Link Archer T3U Plus (RTL8812BU)";
  if (vid == 0x2357 && pid == 0x0138) return "TP-Link Archer T4U Plus (RTL8812BU)";
  if (vid == 0x0BDA && pid == 0xB812) return "Realtek RTL8812BU / RTL8822BU";
  if (vid == 0x0BDA && pid == 0xB82C) return "Realtek RTL8812BU (B82C)";
  if (vid == 0x0BDA && pid == 0xC812) return "Realtek RTL8812CU / RTL8822CU";
  if (rpid == wsdr::kPid8812bu) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "RTL8812BU/8822B (%04X:%04X)", vid, pid);
    return buf;
  }
  char buf[64];
  std::snprintf(buf, sizeof(buf), "RTL8812CU/8822C (%04X:%04X)", vid, pid);
  return buf;
}

}  // namespace

std::vector<UsbAdapterInfo> UsbMonitor::scan_adapters() {
  std::vector<UsbAdapterInfo> out;
  libusb_context *ctx = nullptr;
  if (libusb_init(&ctx) != 0) return out;
  std::unique_ptr<libusb_context, void (*)(libusb_context *)> ctx_guard(ctx, libusb_exit);

  libusb_device **list = nullptr;
  const ssize_t n = libusb_get_device_list(ctx, &list);
  if (n < 0 || !list) return out;

  for (ssize_t i = 0; i < n; ++i) {
    libusb_device_descriptor dd{};
    if (libusb_get_device_descriptor(list[i], &dd) != 0) continue;
    const uint16_t rpid = wsdr::realtek_pid(dd.idVendor, dd.idProduct);
    if (rpid == 0) continue;

    UsbAdapterInfo info;
    info.vid = dd.idVendor;
    info.pid = dd.idProduct;
    info.realtek_pid = rpid;
    info.bus = libusb_get_bus_number(list[i]);
    info.port_path = make_port_path(list[i]);
    info.superspeed = (libusb_get_device_speed(list[i]) >= LIBUSB_SPEED_SUPER);
    info.label = adapter_friendly_name(dd.idVendor, dd.idProduct, rpid);

    libusb_device_handle *h = nullptr;
    const int rc = libusb_open(list[i], &h);
    if (rc == 0 && h) {
      info.winusb_ok = true;
      libusb_close(h);
    } else {
      info.winusb_ok = false;
      info.open_error = libusb_error_name(rc);
    }
    out.push_back(std::move(info));
  }
  libusb_free_device_list(list, 1);
  return out;
}

bool UsbMonitor::request_usb3(const UsbAdapterInfo &dev, std::string &status_out, bool force) {
  std::string detail;
  const auto r = wsdr::request_usb3(dev.realtek_pid, dev.bus, dev.port_path, &detail, force);
  status_out = wsdr::usb3_switch_name(r);
  if (!detail.empty()) status_out += ": " + detail;
  return r == wsdr::Usb3Switch::Requested;
}

}  // namespace fpvwin
