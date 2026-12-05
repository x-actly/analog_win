// SPDX-License-Identifier: GPL-2.0-only
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dbt.h>
#include <dwmapi.h>
#include <shellapi.h>

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <cstring>
#include <string>

#include "app.h"
#include "ui.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {

fpvwin::App *g_app = nullptr;
HWND g_hwnd = nullptr;
WINDOWPLACEMENT g_prev_wp{sizeof(WINDOWPLACEMENT)};
bool g_fullscreen = false;
int g_win_w = 1280;
int g_win_h = 720;

void set_fullscreen(bool on) {
  if (!g_hwnd || on == g_fullscreen) return;
  const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(g_hwnd, GWL_STYLE));
  if (on) {
    MONITORINFO mi{sizeof(MONITORINFO)};
    if (GetWindowPlacement(g_hwnd, &g_prev_wp) &&
        GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
      SetWindowLongPtrW(g_hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
      SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                   mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                   SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
      g_fullscreen = true;
    }
  } else {
    SetWindowLongPtrW(g_hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(g_hwnd, &g_prev_wp);
    SetWindowPos(g_hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    g_fullscreen = false;
  }
  if (g_app) g_app->fullscreen = g_fullscreen;
}

LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return 1;

  switch (msg) {
    case WM_SIZE:
      if (wp != SIZE_MINIMIZED) {
        g_win_w = LOWORD(lp);
        g_win_h = HIWORD(lp);
        if (g_app && g_win_w > 0 && g_win_h > 0) g_app->on_resize(g_win_w, g_win_h);
      }
      return 0;

    case WM_DEVICECHANGE:
      if (g_app && (wp == DBT_DEVICEARRIVAL || wp == DBT_DEVICEREMOVECOMPLETE || wp == DBT_DEVNODES_CHANGED)) {
        g_app->on_usb_device_change();
      }
      return 0;

    case WM_KEYDOWN:
      if (g_app && !ImGui::GetIO().WantCaptureKeyboard) {
        if (wp == 'M' || wp == VK_TAB) {
          g_app->ui_visible = true;
          g_app->sidebar_open = !g_app->sidebar_open;
          return 0;
        }
        if (wp == 'H') {
          g_app->ui_visible = !g_app->ui_visible;
          return 0;
        }
        if (wp == VK_ESCAPE) {
          if (g_app->channel_matrix_open) g_app->channel_matrix_open = false;
          else g_app->ui_visible = !g_app->ui_visible;
          return 0;
        }
        if (wp == 'C') {
          g_app->ui_visible = true;
          g_app->channel_matrix_open = !g_app->channel_matrix_open;
          return 0;
        }
        if (wp == 'G') {
          g_app->ui_visible = true;
          g_app->spectrum_dock_open = !g_app->spectrum_dock_open;
          if (!g_app->spectrum_dock_open && g_app->status().open && g_app->status().mode == fpvwin::RadioMode::Sweep) {
            g_app->toggle_sweep(false);
          }
          return 0;
        }
        if (wp == 'S') {
          if (g_app->status().open && g_app->status().mode == fpvwin::RadioMode::Scan) g_app->stop_radio_activity();
          else g_app->start_scan();
          return 0;
        }
        if (wp >= '1' && wp <= '8') {
          g_app->tune_band_slot(static_cast<int>(wp - '0'));
          return 0;
        }
        if (wp == VK_OEM_4 || wp == VK_LEFT) {  // '[' or Left
          g_app->step_channel(-1);
          return 0;
        }
        if (wp == VK_OEM_6 || wp == VK_RIGHT) {  // ']' or Right
          g_app->step_channel(+1);
          return 0;
        }
        if (wp == VK_F11) {
          set_fullscreen(!g_fullscreen);
          return 0;
        }
      } else if (g_app && wp == VK_F11) {
        set_fullscreen(!g_fullscreen);
        return 0;
      }
      break;

    case WM_SYSKEYDOWN:
      if (wp == VK_RETURN && (lp & (1 << 29))) {  // Alt+Enter
        set_fullscreen(!g_fullscreen);
        return 0;
      }
      break;

    case WM_LBUTTONDBLCLK:
      if (!ImGui::GetIO().WantCaptureMouse) {
        set_fullscreen(!g_fullscreen);
        return 0;
      }
      break;

    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

void load_windows_ui_font() {
  ImGuiIO &io = ImGui::GetIO();
  const char *candidates[] = {
      "C:\\Windows\\Fonts\\segoeui.ttf",
      "C:\\Windows\\Fonts\\arial.ttf",
  };
  static const ImWchar ranges[] = {0x0020, 0x00FF, 0x2013, 0x2022, 0};  // Latin-1 + German Umlauts + en-dash/bullet
  for (const char *path : candidates) {
    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
      io.Fonts->AddFontFromFileTTF(path, 16.5f, nullptr, ranges);
      return;
    }
  }
  io.Fonts->AddFontDefault();
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hinst, HINSTANCE, PWSTR cmdline, int show_cmd) {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

  // Parse optional CLI flags (--testcard, --fullscreen, --smoke-exit)
  bool arg_testcard = false;
  bool arg_fullscreen = false;
  bool arg_smoke = false;
  if (cmdline && *cmdline) {
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(cmdline, &argc);
    for (int i = 0; i < argc; ++i) {
      if (wcscmp(argv[i], L"--testcard") == 0) arg_testcard = true;
      else if (wcscmp(argv[i], L"--fullscreen") == 0) arg_fullscreen = true;
      else if (wcscmp(argv[i], L"--smoke-exit") == 0) arg_smoke = true;
    }
    if (argv) LocalFree(argv);
  }

  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.style = CS_CLASSDC | CS_DBLCLKS;
  wc.lpfnWndProc = wnd_proc;
  wc.hInstance = hinst;
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.lpszClassName = L"FpvForWindowsClass";
  RegisterClassExW(&wc);

  RECT r{0, 0, g_win_w, g_win_h};
  AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
  g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"FPV for Windows — 5.8 GHz Analog FPV SDR",
                           WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                           nullptr, nullptr, hinst, nullptr);
  if (!g_hwnd) return 1;

  // Enable Windows 10/11 dark title bar
  BOOL dark = TRUE;
  DwmSetWindowAttribute(g_hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));

  // Register for USB device interface hotplug notifications
  static const GUID kGuidDevInterfaceUsbDevice = {
      0xA5DCBF10, 0x6530, 0x11D2, {0x90, 0x1F, 0x00, 0xC0, 0x4F, 0xB9, 0x51, 0xED}};
  DEV_BROADCAST_DEVICEINTERFACE_W dbi{};
  dbi.dbcc_size = sizeof(dbi);
  dbi.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
  dbi.dbcc_classguid = kGuidDevInterfaceUsbDevice;
  HDEVNOTIFY hdevnotify = RegisterDeviceNotificationW(g_hwnd, &dbi, DEVICE_NOTIFY_WINDOW_HANDLE);

  fpvwin::App app;
  g_app = &app;
  app.on_fullscreen_toggle = [](bool on) { set_fullscreen(on); };

  if (!app.init(g_hwnd, g_win_w, g_win_h)) {
    MessageBoxW(g_hwnd, L"Direct3D 11 konnte nicht initialisiert werden.", L"FPV for Windows", MB_ICONERROR);
    return 1;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;  // managed by our own settings.ini
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  load_windows_ui_font();

  fpvwin::Ui ui;
  ui.apply_theme();

  ImGui_ImplWin32_Init(g_hwnd);
  ImGui_ImplDX11_Init(app.renderer().device(), app.renderer().context());

  if (arg_testcard) app.set_test_card(true);
  ShowWindow(g_hwnd, show_cmd);
  UpdateWindow(g_hwnd);
  if (arg_fullscreen) set_fullscreen(true);

  int frames_drawn = 0;
  bool running = true;
  while (running) {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
      if (msg.message == WM_QUIT) running = false;
    }
    if (!running) break;

    if (IsIconic(g_hwnd)) {
      Sleep(16);
      continue;
    }

    if (!app.settings().vsync) {
      app.renderer().wait_frame_latency();
    }

    app.tick();
    const fpvwin::CanvasRect video_rect = ui.compute_video_rect(app, g_win_w, g_win_h);
    app.render_video(video_rect);

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ui.draw(app, g_win_w, g_win_h);

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    app.present();
    ++frames_drawn;
    if (arg_smoke && frames_drawn >= 5) break;
  }

  ImGui_ImplDX11_Shutdown();
  ImGui_ImplWin32_Shutdown();
  ImGui::DestroyContext();

  if (hdevnotify) UnregisterDeviceNotification(hdevnotify);
  app.shutdown();
  g_app = nullptr;
  DestroyWindow(g_hwnd);
  UnregisterClassW(wc.lpszClassName, hinst);
  return 0;
}
