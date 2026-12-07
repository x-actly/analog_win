# SPDX-License-Identifier: GPL-2.0-only
# Windows/MSVC build of the SDR & analog-FPV DSP stack:
#   libusb_win -> devourer (Jaguar2 8822B + Jaguar3 8822C/8822E) -> wsdrcore -> fpvwin_dsp -> fpvwin_radio

set(FPVDROID_ROOT "${CMAKE_SOURCE_DIR}/third_party/fpvdroid")
set(LIBUSB_ROOT   "${FPVDROID_ROOT}/third_party/libusb")
set(WSDR_ROOT     "${FPVDROID_ROOT}/third_party/wifi-sdr")
set(DEVOURER_ROOT "${WSDR_ROOT}/external/devourer")
set(WSDR_FW_DIR   "${CMAKE_SOURCE_DIR}/third_party/wsdr_fw")

# Ensure Play RX patches are applied to wifi-sdr and devourer (idempotent)
include("${FPVDROID_ROOT}/native/cmake/patches.cmake")

# ---------------------------------------------------------------------------
# 1. libusb-1.0 (static, Windows WinUSB + UsbDk backend)
# ---------------------------------------------------------------------------
add_library(libusb_win STATIC
  "${LIBUSB_ROOT}/libusb/core.c"
  "${LIBUSB_ROOT}/libusb/descriptor.c"
  "${LIBUSB_ROOT}/libusb/hotplug.c"
  "${LIBUSB_ROOT}/libusb/io.c"
  "${LIBUSB_ROOT}/libusb/strerror.c"
  "${LIBUSB_ROOT}/libusb/sync.c"
  "${LIBUSB_ROOT}/libusb/os/events_windows.c"
  "${LIBUSB_ROOT}/libusb/os/threads_windows.c"
  "${LIBUSB_ROOT}/libusb/os/windows_common.c"
  "${LIBUSB_ROOT}/libusb/os/windows_usbdk.c"
  "${LIBUSB_ROOT}/libusb/os/windows_winusb.c"
)
# Create a <libusb-1.0/libusb.h> forwarding include tree for callers using that path
set(LIBUSB_SHIM_INC "${CMAKE_BINARY_DIR}/libusb_shim_inc")
file(MAKE_DIRECTORY "${LIBUSB_SHIM_INC}/libusb-1.0")
file(WRITE "${LIBUSB_SHIM_INC}/libusb-1.0/libusb.h" "#pragma once\n#include \"${LIBUSB_ROOT}/libusb/libusb.h\"\n")

target_include_directories(libusb_win
  PRIVATE
    "${LIBUSB_ROOT}/msvc"
    "${LIBUSB_ROOT}/libusb/os"
  PUBLIC
    "${LIBUSB_ROOT}/libusb"
    "${LIBUSB_SHIM_INC}"
)
target_compile_definitions(libusb_win PRIVATE _CRT_SECURE_NO_WARNINGS)
if(MSVC)
  target_compile_options(libusb_win PRIVATE /W0)
endif()

# ---------------------------------------------------------------------------
# 2. devourer (Jaguar2 8822B + Jaguar3 8822C/8822E only, matching wifi-sdr)
# ---------------------------------------------------------------------------
add_library(devourer STATIC
  # generation-agnostic core
  "${DEVOURER_ROOT}/src/HalmacCfgParam.cpp"
  "${DEVOURER_ROOT}/src/ParsedRadioPacket.cpp"
  "${DEVOURER_ROOT}/src/Radiotap.c"
  "${DEVOURER_ROOT}/src/RadiotapBuilder.cpp"
  "${DEVOURER_ROOT}/src/RtlAdapter.cpp"
  "${DEVOURER_ROOT}/src/UsbTransport.cpp"
  "${DEVOURER_ROOT}/src/UsbDeviceLock.cpp"
  "${DEVOURER_ROOT}/src/UsbOpen.cpp"
  "${DEVOURER_ROOT}/src/TxMode.cpp"
  "${DEVOURER_ROOT}/src/TxPower.cpp"
  "${DEVOURER_ROOT}/src/LinkHealth.cpp"
  "${DEVOURER_ROOT}/src/chanmig/ChannelScore.cpp"
  "${DEVOURER_ROOT}/src/chanmig/MigGate.cpp"
  "${DEVOURER_ROOT}/src/sensing/SenseWindow.cpp"
  "${DEVOURER_ROOT}/src/SignalStop.cpp"
  "${DEVOURER_ROOT}/src/WiFiDriver.cpp"
  "${DEVOURER_ROOT}/src/LaCapture.cpp"
  "${DEVOURER_ROOT}/src/PhyTableLoader.cpp"
  # Jaguar2 (RTL8822BU / RTL8812BU)
  "${DEVOURER_ROOT}/src/jaguar2/RtlJaguar2Device.cpp"
  "${DEVOURER_ROOT}/src/jaguar2/HalJaguar2.cpp"
  "${DEVOURER_ROOT}/src/jaguar2/HalmacJaguar2Fw.cpp"
  "${DEVOURER_ROOT}/src/jaguar2/HalmacJaguar2MacInit.cpp"
  "${DEVOURER_ROOT}/src/jaguar2/Phy8822bTables.cpp"
  "${DEVOURER_ROOT}/src/jaguar2/Halrf8822b.cpp"
  "${DEVOURER_ROOT}/hal/hal8822b_fw.c"
  "${DEVOURER_ROOT}/hal/phydm/rtl8822b/Hal8822b_PhyTables.c"
  # Jaguar3 (RTL8822CU / RTL8812CU / RTL8822EU)
  "${DEVOURER_ROOT}/src/jaguar3/RtlJaguar3Device.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/HalJaguar3.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/HalmacJaguar3Fw.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/HalmacJaguar3MacInit.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/RadioManagementJaguar3.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/PhydmRuntimeJaguar3.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/PhyTableLoaderJaguar3.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/Phy8822cTables.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/Halrf8822c.cpp"
  "${DEVOURER_ROOT}/hal/hal8822c_fw.c"
  "${DEVOURER_ROOT}/hal/phydm/rtl8822c/Hal8822c_PhyTables.c"
  "${DEVOURER_ROOT}/hal/phydm/rtl8822c/Hal8822c_IqkNctl.c"
  "${DEVOURER_ROOT}/hal/hal8822e_fw.c"
  "${DEVOURER_ROOT}/hal/phydm/rtl8822e/Hal8822e_PhyTables.c"
  "${DEVOURER_ROOT}/src/jaguar3/Phy8822eTables.cpp"
  "${DEVOURER_ROOT}/src/jaguar3/Halrf8822e.cpp"
)
target_compile_features(devourer PUBLIC cxx_std_20)
target_compile_definitions(devourer
  PUBLIC
    DEVOURER_HAVE_JAGUAR2=1
    DEVOURER_HAVE_JAGUAR2_8822B=1
    DEVOURER_HAVE_JAGUAR3=1
    DEVOURER_HAVE_JAGUAR3_8822C=1
    DEVOURER_HAVE_JAGUAR3_8822E=1
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
)
target_include_directories(devourer PUBLIC
  "${DEVOURER_ROOT}/hal"
  "${DEVOURER_ROOT}/hal/phydm/rtl8814a"
  "${DEVOURER_ROOT}/hal/phydm/rtl8822c"
  "${DEVOURER_ROOT}/hal/phydm/rtl8822e"
  "${DEVOURER_ROOT}/hal/phydm/rtl8822b"
  "${DEVOURER_ROOT}/hal/phydm/rtl8821c"
  "${DEVOURER_ROOT}/src"
)
target_link_libraries(devourer PUBLIC libusb_win)
if(MSVC)
  target_compile_options(devourer PRIVATE /W0 /utf-8)
endif()

# ---------------------------------------------------------------------------
# 3. wsdrcore (wifi-sdr receive engine + pre-assembled stream8822b/c.h)
# ---------------------------------------------------------------------------
add_library(wsdrcore STATIC
  "${WSDR_ROOT}/src/rtlreg.cpp"
  "${WSDR_ROOT}/src/session.cpp"
  "${WSDR_ROOT}/src/la88xx.cpp"
  "${WSDR_ROOT}/src/cpu88xx.cpp"
  "${WSDR_ROOT}/src/c2h88xx.cpp"
  "${WSDR_ROOT}/src/stream88xx.cpp"
  "${WSDR_ROOT}/src/cpu8822c.cpp"
  "${WSDR_ROOT}/src/stream_cu.cpp"
  "${WSDR_ROOT}/src/receiver.cpp"
  "${WSDR_ROOT}/src/usbmode.cpp"
)
target_compile_features(wsdrcore PUBLIC cxx_std_20)
target_include_directories(wsdrcore PUBLIC
  "${WSDR_ROOT}/src"
  "${DEVOURER_ROOT}/examples/common"
  "${WSDR_FW_DIR}"
)
target_link_libraries(wsdrcore PUBLIC devourer)
if(MSVC)
  target_compile_options(wsdrcore PRIVATE /W2 /utf-8)
endif()

# ---------------------------------------------------------------------------
# 4. fpvwin_dsp (analog PAL/NTSC demodulator, decoder, spectrum, digital/Wi-Fi classifiers)
# ---------------------------------------------------------------------------
add_library(fpvwin_dsp STATIC
  "${FPVDROID_ROOT}/native/dsp/video.cpp"
  "${FPVDROID_ROOT}/native/dsp/acquire.cpp"
  "${FPVDROID_ROOT}/native/dsp/burst_lock.cpp"
  "${FPVDROID_ROOT}/native/dsp/channel_filter.cpp"
  "${FPVDROID_ROOT}/native/dsp/dc_restore.cpp"
  "${FPVDROID_ROOT}/native/dsp/deinterlace.cpp"
  "${FPVDROID_ROOT}/native/dsp/demod.cpp"
  "${FPVDROID_ROOT}/native/dsp/field_rhythm.cpp"
  "${FPVDROID_ROOT}/native/dsp/filter_colour.cpp"
  "${FPVDROID_ROOT}/native/dsp/fold.cpp"
  "${FPVDROID_ROOT}/native/dsp/line_draw.cpp"
  "${FPVDROID_ROOT}/native/dsp/line_hold.cpp"
  "${FPVDROID_ROOT}/native/dsp/line_separator.cpp"
  "${FPVDROID_ROOT}/native/dsp/picture_filters.cpp"
  "${FPVDROID_ROOT}/native/dsp/spectrum.cpp"
  "${FPVDROID_ROOT}/native/dsp/step_grid.cpp"
  "${FPVDROID_ROOT}/native/dsp/digital.cpp"
  "${FPVDROID_ROOT}/native/dsp/wifi.cpp"
  "${FPVDROID_ROOT}/native/dsp/sync_levels.cpp"
  "${FPVDROID_ROOT}/native/dsp/vert_sync.cpp"
  "${FPVDROID_ROOT}/native/dsp/log.cpp"
)
target_compile_features(fpvwin_dsp PUBLIC cxx_std_20)
target_include_directories(fpvwin_dsp PUBLIC "${FPVDROID_ROOT}/native/dsp")
target_compile_definitions(fpvwin_dsp PUBLIC _USE_MATH_DEFINES NOMINMAX _CRT_SECURE_NO_WARNINGS)
if(MSVC)
  target_compile_options(fpvwin_dsp PRIVATE /O2 /fp:fast /W2 /utf-8)
endif()

# ---------------------------------------------------------------------------
# 5. fpvwin_radio (Radio controller, diversity combiner, scanner, sweep, recording)
# ---------------------------------------------------------------------------
add_library(fpvwin_radio STATIC
  "${FPVDROID_ROOT}/native/radio/radio.cpp"
  "${FPVDROID_ROOT}/native/radio/blind_spot_repair.cpp"
  "${FPVDROID_ROOT}/native/radio/combine.cpp"
  "${FPVDROID_ROOT}/native/radio/decode_queue.cpp"
  "${FPVDROID_ROOT}/native/radio/fallback_policy.cpp"
  "${FPVDROID_ROOT}/native/radio/frame_gate.cpp"
  "${FPVDROID_ROOT}/native/radio/gain_control.cpp"
  "${FPVDROID_ROOT}/native/radio/pilots.cpp"
  "${FPVDROID_ROOT}/native/radio/recording.cpp"
  "${FPVDROID_ROOT}/native/radio/scan.cpp"
  "${FPVDROID_ROOT}/native/radio/steps.cpp"
  "${FPVDROID_ROOT}/native/radio/sweep.cpp"
  "${FPVDROID_ROOT}/native/radio/thread_placement.cpp"
)
target_compile_features(fpvwin_radio PUBLIC cxx_std_20)
target_include_directories(fpvwin_radio PUBLIC "${FPVDROID_ROOT}/native/radio")
target_link_libraries(fpvwin_radio PUBLIC fpvwin_dsp wsdrcore avrt)
if(MSVC)
  target_compile_options(fpvwin_radio PRIVATE /O2 /W2 /utf-8)
endif()

# Shared platform-independent render helpers (no_signal_card + latency tracker)
add_library(fpvwin_render_common STATIC
  "${FPVDROID_ROOT}/native/render/no_signal.cpp"
  "${FPVDROID_ROOT}/native/render/latency.cpp"
)
target_compile_features(fpvwin_render_common PUBLIC cxx_std_20)
target_include_directories(fpvwin_render_common PUBLIC "${FPVDROID_ROOT}/native/render")
target_link_libraries(fpvwin_render_common PUBLIC fpvwin_dsp)
if(MSVC)
  target_compile_options(fpvwin_render_common PRIVATE /O2 /W2 /utf-8)
endif()
