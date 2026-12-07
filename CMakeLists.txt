# SPDX-License-Identifier: GPL-2.0-only
cmake_minimum_required(VERSION 3.22)
project(fpv_for_windows C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(FPVWIN_BUILD_TESTS "Build DSP/radio/spectrum/screen unit tests" ON)

include(cmake/core_win.cmake)

# ---------------------------------------------------------------------------
# Dear ImGui (Win32 + Direct3D 11)
# ---------------------------------------------------------------------------
set(IMGUI_ROOT "${CMAKE_SOURCE_DIR}/third_party/imgui")
add_library(imgui_dx11 STATIC
  "${IMGUI_ROOT}/imgui.cpp"
  "${IMGUI_ROOT}/imgui_draw.cpp"
  "${IMGUI_ROOT}/imgui_tables.cpp"
  "${IMGUI_ROOT}/imgui_widgets.cpp"
  "${IMGUI_ROOT}/backends/imgui_impl_win32.cpp"
  "${IMGUI_ROOT}/backends/imgui_impl_dx11.cpp"
)
target_include_directories(imgui_dx11 PUBLIC
  "${IMGUI_ROOT}"
  "${IMGUI_ROOT}/backends"
)
target_link_libraries(imgui_dx11 PUBLIC d3d11 dxgi d3dcompiler dwmapi)
if(MSVC)
  target_compile_options(imgui_dx11 PRIVATE /O2 /W2 /utf-8)
endif()

# ---------------------------------------------------------------------------
# FPV for Windows Application
# ---------------------------------------------------------------------------
add_executable(fpv_for_windows WIN32
  src/main.cpp
  src/app.cpp
  src/channels.cpp
  src/settings.cpp
  src/status_parse.cpp
  src/usb_monitor.cpp
  src/d3d_renderer.cpp
  src/dvr_recorder.cpp
  src/iq_replay.cpp
  src/ui.cpp
  assets/app.rc
)
target_include_directories(fpv_for_windows PRIVATE src)
target_link_libraries(fpv_for_windows PRIVATE
  fpvwin_radio
  fpvwin_render_common
  imgui_dx11
  shell32
  user32
  gdi32
  winmm
  avrt
  comdlg32
  mfplat
  mfreadwrite
  mfuuid
  windowscodecs
  ole32
)
target_compile_definitions(fpv_for_windows PRIVATE
  NOMINMAX
  _CRT_SECURE_NO_WARNINGS
  UNICODE
  _UNICODE
  _SILENCE_NONFLOATING_COMPLEX_DEPRECATION_WARNING
)
if(MSVC)
  target_compile_options(fpv_for_windows PRIVATE /O2 /W3 /utf-8)
endif()

# ---------------------------------------------------------------------------
# Upstream unit tests (verify MSVC SIMD / DSP / spectrum / radio port)
# ---------------------------------------------------------------------------
if(FPVWIN_BUILD_TESTS)
  enable_testing()
  set(N "${FPVDROID_ROOT}/native")
  add_executable(kp_radio_tests
    "${N}/tests/radio_tests.cpp"
    "${N}/radio/blind_spot_repair.cpp" "${N}/radio/combine.cpp"
    "${N}/radio/decode_queue.cpp" "${N}/radio/fallback_policy.cpp"
    "${N}/radio/frame_gate.cpp" "${N}/radio/gain_control.cpp"
    "${N}/radio/recording.cpp" "${N}/radio/steps.cpp"
  )
  target_include_directories(kp_radio_tests PRIVATE "${N}/radio" "${N}/tests")
  target_link_libraries(kp_radio_tests PRIVATE fpvwin_dsp)
  add_test(NAME radio COMMAND kp_radio_tests)

  add_executable(kp_scan_tests "${N}/tests/scan_tests.cpp" "${N}/radio/pilots.cpp" "${N}/radio/scan.cpp" "${N}/radio/steps.cpp")
  target_include_directories(kp_scan_tests PRIVATE "${N}/radio")
  target_link_libraries(kp_scan_tests PRIVATE fpvwin_dsp)
  add_test(NAME scan COMMAND kp_scan_tests)

  add_executable(kp_decoder_tests "${N}/tests/decoder_tests.cpp")
  target_link_libraries(kp_decoder_tests PRIVATE fpvwin_dsp)
  add_test(NAME decoder COMMAND kp_decoder_tests)

  add_executable(kp_weak_signal_tests "${N}/tests/weak_signal_tests.cpp")
  target_link_libraries(kp_weak_signal_tests PRIVATE fpvwin_dsp)
  add_test(NAME weak_signal COMMAND kp_weak_signal_tests)

  add_executable(kp_dc_tests "${N}/tests/dc_restore_tests.cpp")
  target_link_libraries(kp_dc_tests PRIVATE fpvwin_dsp)
  add_test(NAME dc COMMAND kp_dc_tests)

  add_executable(kp_spectrum_tests "${N}/tests/spectrum_tests.cpp" "${N}/radio/sweep.cpp")
  target_include_directories(kp_spectrum_tests PRIVATE "${N}/radio")
  target_link_libraries(kp_spectrum_tests PRIVATE fpvwin_dsp)
  add_test(NAME spectrum COMMAND kp_spectrum_tests)

  add_executable(kp_digital_tests "${N}/tests/digital_tests.cpp" "${N}/radio/sweep.cpp")
  target_include_directories(kp_digital_tests PRIVATE "${N}/radio" "${N}/tools")
  target_link_libraries(kp_digital_tests PRIVATE fpvwin_dsp)
  add_test(NAME digital COMMAND kp_digital_tests)

  add_executable(kp_wifi_tests "${N}/tests/wifi_tests.cpp" "${N}/radio/sweep.cpp")
  target_include_directories(kp_wifi_tests PRIVATE "${N}/radio" "${N}/tools")
  target_link_libraries(kp_wifi_tests PRIVATE fpvwin_dsp)
  add_test(NAME wifi COMMAND kp_wifi_tests)

  add_executable(kp_screen_tests "${N}/tests/screen_tests.cpp")
  target_link_libraries(kp_screen_tests PRIVATE fpvwin_render_common)
  add_test(NAME screen COMMAND kp_screen_tests)

  foreach(t kp_radio_tests kp_scan_tests kp_decoder_tests kp_weak_signal_tests kp_dc_tests kp_spectrum_tests kp_digital_tests kp_wifi_tests kp_screen_tests)
    if(MSVC)
      target_compile_options(${t} PRIVATE /O2 /W2 /utf-8)
    endif()
  endforeach()
endif()
