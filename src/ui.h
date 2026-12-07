// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "app.h"

struct ImDrawList;

namespace fpvwin {

class Ui {
 public:
  void apply_theme(float dpi_scale = 1.0f);

  // Compute the free video canvas area inside the window (excluding docked PC toolbars/panels).
  CanvasRect compute_video_rect(const App &app, int win_w, int win_h) const;

  void draw(App &app, HWND hwnd, int win_w, int win_h);

 private:
  void draw_top_toolbar(App &app, int win_w);
  void draw_bottom_statusbar(App &app, int win_w, int win_h);
  void draw_right_inspector(App &app, HWND hwnd, int win_w, int win_h);
  void draw_bottom_spectrum_dock(App &app, int win_w, int win_h);
  void draw_dock_splitters(App &app, int win_w, int win_h);
  void draw_channel_matrix(App &app, const CanvasRect &canvas);
  void draw_canvas_overlays(App &app, const CanvasRect &canvas);

  void draw_inspector_receiver(App &app);
  void draw_inspector_picture_view(App &app);
  void draw_inspector_usb_tools(App &app, HWND hwnd);
  void draw_inspector_shortcuts();

  float top_bar_h() const { return 42.0f * _dpi; }
  float status_bar_h() const { return 28.0f * _dpi; }

  static int bars_for_snr(float snr_db);
  static void draw_signal_bars(ImDrawList *dl, float x, float y, float w, float h, int bars, unsigned col_on,
                               unsigned col_off);

  float _dpi = 1.0f;
  int _select_inspector_tab = -1;
  bool _matrix_close_on_pick = false;
  int _manual_mhz = 5800;
  std::string _edit_pilot_ch;
  char _edit_pilot_buf[64]{};
};

}  // namespace fpvwin
