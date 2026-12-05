// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <d3d11.h>
#include <dxgi1_5.h>
#include <wrl/client.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "settings.h"
#include "video.h"

namespace fpvwin {

struct LatencySnapshot {
  bool valid = false;
  double top_ms = 0.0;
  double bottom_ms = 0.0;
  double refresh_hz = 60.0;
  bool tearing = false;
};

struct CanvasRect {
  float x = 0.0f;
  float y = 0.0f;
  float w = 0.0f;
  float h = 0.0f;
};

class D3DRenderer {
 public:
  D3DRenderer() = default;
  ~D3DRenderer();

  bool init(HWND hwnd, int width, int height);
  void shutdown();
  void resize(int width, int height);

  // Thread-safe: called from kp::Radio decode thread or test card thread.
  void post_frame(const kp::Frame &f);
  void clear();
  void hold_picture(int ms);
  void set_card_label(const std::string &label);
  void set_test_card(bool on);
  bool test_card_on() const { return _card_on.load(); }

  // Called on UI/render thread each frame. video_rect defines the visible canvas area (excluding docked panels).
  void begin_frame(const Settings &settings, const CanvasRect &video_rect);
  void end_frame(bool vsync);

  ID3D11Device *device() const { return _dev.Get(); }
  ID3D11DeviceContext *context() const { return _ctx.Get(); }
  ID3D11ShaderResourceView *preview_srv() const;
  int preview_width() const { return _have_pic ? _tex_w : _card_w; }
  int preview_height() const { return _have_pic ? _tex_h : _card_h; }
  bool has_picture() const { return _have_pic; }

  double display_refresh_hz() const { return _refresh_hz; }
  bool tearing_supported() const { return _tearing; }
  LatencySnapshot latency();

  // Wait briefly on swapchain waitable object for lower input/display latency
  void wait_frame_latency();

 private:
  struct RectF {
    float x, y, w, h;
  };
  static RectF compute_layout(const RectF &win, float aspect, FitMode fit, float scale);

  bool create_swapchain_and_rtv(HWND hwnd, int width, int height);
  bool create_pipeline();
  void ensure_video_texture(int w, int h);
  void ensure_card_texture(float aspect, const std::string &label);
  void upload_pending();
  void draw_quad(ID3D11ShaderResourceView *srv, int tex_w, int tex_h, const RectF &dst,
                 const D3D11_RECT &scissor, float gain, bool bicubic);
  void update_refresh_hz(HWND hwnd);
  void stop_test_card();

  HWND _hwnd = nullptr;
  int _win_w = 1280;
  int _win_h = 720;
  bool _tearing = false;
  double _refresh_hz = 60.0;

  Microsoft::WRL::ComPtr<ID3D11Device> _dev;
  Microsoft::WRL::ComPtr<ID3D11DeviceContext> _ctx;
  Microsoft::WRL::ComPtr<IDXGISwapChain3> _swap;
  Microsoft::WRL::ComPtr<ID3D11RenderTargetView> _rtv;
  HANDLE _waitable = nullptr;

  Microsoft::WRL::ComPtr<ID3D11VertexShader> _vs;
  Microsoft::WRL::ComPtr<ID3D11PixelShader> _ps;
  Microsoft::WRL::ComPtr<ID3D11Buffer> _cb;
  Microsoft::WRL::ComPtr<ID3D11SamplerState> _sampler;
  Microsoft::WRL::ComPtr<ID3D11RasterizerState> _rs;
  Microsoft::WRL::ComPtr<ID3D11BlendState> _bs;

  Microsoft::WRL::ComPtr<ID3D11Texture2D> _vid_tex;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> _vid_srv;
  int _tex_w = 0, _tex_h = 0;

  Microsoft::WRL::ComPtr<ID3D11Texture2D> _card_tex;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> _card_srv;
  int _card_w = 0, _card_h = 0;
  std::string _card_built_label;

  // Thread-safe staging buffer for incoming decoder frames/strips
  std::mutex _fm;
  std::vector<uint8_t> _stage;
  int _stage_w = 0, _stage_h = 0;
  int _dirty_y0 = 0, _dirty_y1 = 0;
  bool _dirty = false;
  bool _cleared = true;
  bool _have_pic = false;
  double _last_frame_s = 0.0;
  double _hold_until_s = 0.0;
  std::string _label;

  // Latency measurement
  double _cur_t0 = 0.0, _cur_t1 = 0.0;
  bool _has_times = false;
  double _last_top_ms = 0.0;
  double _last_bot_ms = 0.0;
  double _lat_updated_s = 0.0;

  // Optional animated test card thread
  std::mutex _card_m;
  std::thread _card_thread;
  std::atomic<bool> _card_on{false};
};

}  // namespace fpvwin
