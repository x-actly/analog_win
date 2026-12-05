# Third-Party Open-Source Notices

**FPV for Windows** is licensed under the **GNU General Public License v2.0** (see [LICENSE](LICENSE)) and incorporates the following open-source components in `third_party/`:

| Component | License | Upstream Project | Role |
|---|---|---|---|
| **fpvDROID native C++ core** (derived from **kepyur** & **Play RX**) | GPL-2.0 | https://github.com/Auburn/fpvDROID<br>https://github.com/gilankpam/kepyur<br>https://github.com/scerstt/PlayRX | Analog PAL/NTSC FM video demodulation, colour/comb decoding, 2-antenna MRC diversity, channel scanner, and 5.8 GHz spectrum & signal classifiers (`native/dsp`, `native/radio`, `native/render`) |
| **wifi-sdr (`wsdr`)** | GPL-2.0-only | https://github.com/gilankpam/wifi-sdr<br>https://github.com/snokvist/wifi-sdr | Realtek RTL8822B/RTL8822C logic-analyzer raw-IQ USB streaming and MIPS16e2 on-chip streamer firmware (`stream8822b.S`, `stream8822c.S`) |
| **devourer** | GPL-2.0 | https://github.com/snokvist/devourer | Userspace libusb driver, PHY/RF initialization, and firmware tables for Realtek Jaguar2 (`RTL8822B`) and Jaguar3 (`RTL8822C`/`RTL8822E`) adapters |
| **libusb** | LGPL-2.1 | https://github.com/libusb/libusb | Cross-platform USB access library (built statically with Windows WinUSB & UsbDk backends) |
| **Dear ImGui** | MIT | https://github.com/ocornut/imgui | Immediate-mode graphical user interface (Win32 & Direct3D 11 backends) |

All original copyright notices and license headers in the upstream source files are preserved verbatim.
