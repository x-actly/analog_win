// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "app.h"

struct ImDrawList;

namespace fpvwin {

class Ui {
 public:
  void apply_theme();

  // Compute the free video canvas area inside the window (excluding docked PC toolbars/panels).
  CanvasRect compute_video_rect(const App &app, int win_w, int win_h) const;

  void draw(App &app, int win_w, int win_h);

 private:
  void draw_top_toolbar(App &app, int win_w);
  void draw_bottom_statusbar(App &app, int win_w, int win_h);
  void draw_right_inspector(App &app, int win_w, int win_h);
  void draw_bottom_spectrum_dock(App &app, int win_w, int win_h);
  void draw_channel_matrix(App &app, const CanvasRect &canvas);
  void draw_canvas_overlays(App &app, const CanvasRect &canvas);

  void draw_inspector_receiver(App &app);
  void draw_inspector_picture_view(App &app);
  void draw_inspector_usb_tools(App &app);
  void draw_inspector_shortcuts();

  static int bars_for_snr(float snr_db);
  static void draw_signal_bars(ImDrawList *dl, float x, float y, float w, float h, int bars, unsigned col_on,
                               unsigned col_off);

  int _select_inspector_tab = -1;  // one-shot programmatic tab focus
  bool _matrix_close_on_pick = false;
  static constexpr float kTopBarH = 42.0f;
  static constexpr float kStatusBarH = 28.0f;
  static constexpr float kSidebarW = 368.0f;
  static constexpr float kSpectrumH = 236.0f;
};

}  // namespace fpvwin
