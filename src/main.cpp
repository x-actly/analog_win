// SPDX-License-Identifier: GPL-2.0-only
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dbt.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <timeapi.h>

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <algorithm>
#include <cstring>
#include <string>

#include "app.h"
#include "ui.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {

fpvwin::App *g_app = nullptr;
fpvwin::Ui *g_ui = nullptr;
HWND g_hwnd = nullptr;
WINDOWPLACEMENT g_prev_wp{sizeof(WINDOWPLACEMENT)};
bool g_fullscreen = false;
int g_win_w = 1280;
int g_win_h = 760;
float g_dpi_scale = 1.0f;
bool g_dpi_dirty = false;

void set_fullscreen(bool on) {
  if (!g_hwnd || on == g_fullscreen) return;
  const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(g_hwnd, GWL_STYLE));
  if (on) {
    MONITORINFO mi{sizeof(MONITORINFO)};
    if (GetWindowPlacement(g_hwnd, &g_prev_wp) &&
        GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi)) {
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

void rebuild_ui_font(float dpi_scale) {
  ImGuiIO &io = ImGui::GetIO();
  io.Fonts->Clear();
  const char *candidates[] = {
      "C:\\Windows\\Fonts\\segoeui.ttf",
      "C:\\Windows\\Fonts\\arial.ttf",
  };
  static const ImWchar ranges[] = {0x0020, 0x00FF, 0x2013, 0x2022, 0x2190, 0x2193, 0x25CF, 0x25CF, 0};
  const float px = std::round(16.0f * dpi_scale);
  bool loaded = false;
  for (const char *path : candidates) {
    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
      io.Fonts->AddFontFromFileTTF(path, px, nullptr, ranges);
      loaded = true;
      break;
    }
  }
  if (!loaded) io.Fonts->AddFontDefault();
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

    case WM_DPICHANGED: {
      const UINT dpi = HIWORD(wp);
      g_dpi_scale = std::clamp(static_cast<float>(dpi) / 96.0f, 0.75f, 3.0f);
      g_dpi_dirty = true;
      if (auto *rc = reinterpret_cast<const RECT *>(lp)) {
        SetWindowPos(hwnd, nullptr, rc->left, rc->top, rc->right - rc->left, rc->bottom - rc->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
      }
      return 0;
    }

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
          g_app->save_settings();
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
          g_app->save_settings();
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
        if (wp == 'R') {
          g_app->toggle_dvr();
          return 0;
        }
        if (wp == VK_F12) {
          g_app->take_screenshot();
          return 0;
        }
        if (wp >= '1' && wp <= '8') {
          g_app->tune_band_slot(static_cast<int>(wp - '0'));
          return 0;
        }
        if (wp == VK_OEM_4 || wp == VK_LEFT) {
          g_app->step_channel(-1);
          return 0;
        }
        if (wp == VK_OEM_6 || wp == VK_RIGHT) {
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
      } else if (g_app && wp == VK_F12) {
        g_app->take_screenshot();
        return 0;
      }
      break;

    case WM_SYSKEYDOWN:
      if (wp == VK_RETURN && (lp & (1 << 29))) {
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

}  // namespace

int WINAPI wWinMain(HINSTANCE hinst, HINSTANCE, PWSTR cmdline, int show_cmd) {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  timeBeginPeriod(1);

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

  // Pre-load window placement settings before creating the window
  fpvwin::Settings pre;
  pre.load();
  g_win_w = std::clamp(pre.win_w, 800, 4096);
  g_win_h = std::clamp(pre.win_h, 520, 2160);

  HICON app_icon = LoadIconW(hinst, L"IDI_APP_ICON");
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.style = CS_CLASSDC | CS_DBLCLKS;
  wc.lpfnWndProc = wnd_proc;
  wc.hInstance = hinst;
  wc.hIcon = app_icon;
  wc.hIconSm = app_icon;
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.lpszClassName = L"FpvForWindowsClass";
  RegisterClassExW(&wc);

  RECT r{0, 0, g_win_w, g_win_h};
  AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
  int wx = CW_USEDEFAULT, wy = CW_USEDEFAULT;
  if (pre.win_x != -1 && pre.win_y != -1) {
    const int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (pre.win_x >= vx - 100 && pre.win_x < vx + vw - 100 && pre.win_y >= vy - 50 && pre.win_y < vy + vh - 100) {
      wx = pre.win_x;
      wy = pre.win_y;
    }
  }

  g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"FPV for Windows — 5.8 GHz Analog FPV SDR",
                           WS_OVERLAPPEDWINDOW, wx, wy, r.right - r.left, r.bottom - r.top,
                           nullptr, nullptr, hinst, nullptr);
  if (!g_hwnd) {
    timeEndPeriod(1);
    return 1;
  }

  BOOL dark = TRUE;
  DwmSetWindowAttribute(g_hwnd, 20, &dark, sizeof(dark));

  g_dpi_scale = std::clamp(static_cast<float>(GetDpiForWindow(g_hwnd)) / 96.0f, 0.75f, 3.0f);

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
    timeEndPeriod(1);
    return 1;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  rebuild_ui_font(g_dpi_scale);

  fpvwin::Ui ui;
  g_ui = &ui;
  ui.apply_theme(g_dpi_scale);

  ImGui_ImplWin32_Init(g_hwnd);
  ImGui_ImplDX11_Init(app.renderer().device(), app.renderer().context());

  if (arg_testcard) app.set_test_card(true);
  ShowWindow(g_hwnd, (!arg_smoke && pre.win_maximized) ? SW_SHOWMAXIMIZED : show_cmd);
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

    if (g_dpi_dirty) {
      g_dpi_dirty = false;
      rebuild_ui_font(g_dpi_scale);
      ui.apply_theme(g_dpi_scale);
      ImGui_ImplDX11_InvalidateDeviceObjects();
      ImGui_ImplDX11_CreateDeviceObjects();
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

    ui.draw(app, g_hwnd, g_win_w, g_win_h);

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    app.present();
    ++frames_drawn;
    if (arg_smoke && frames_drawn >= 5) break;
  }

  // Save window placement & size on clean exit (unless smoke test)
  if (!arg_smoke && !g_fullscreen) {
    WINDOWPLACEMENT wp{sizeof(WINDOWPLACEMENT)};
    if (GetWindowPlacement(g_hwnd, &wp)) {
      app.settings().win_maximized = (wp.showCmd == SW_SHOWMAXIMIZED);
      app.settings().win_x = wp.rcNormalPosition.left;
      app.settings().win_y = wp.rcNormalPosition.top;
      RECT rc{};
      if (GetClientRect(g_hwnd, &rc) && wp.showCmd != SW_SHOWMAXIMIZED) {
        app.settings().win_w = std::max(800, static_cast<int>(rc.right - rc.left));
        app.settings().win_h = std::max(520, static_cast<int>(rc.bottom - rc.top));
      }
    }
  }

  ImGui_ImplDX11_Shutdown();
  ImGui_ImplWin32_Shutdown();
  ImGui::DestroyContext();

  if (hdevnotify) UnregisterDeviceNotification(hdevnotify);
  app.shutdown();
  g_ui = nullptr;
  g_app = nullptr;
  DestroyWindow(g_hwnd);
  UnregisterClassW(wc.lpszClassName, hinst);
  timeEndPeriod(1);
  return 0;
}
