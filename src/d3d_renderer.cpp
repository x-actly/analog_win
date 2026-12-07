// SPDX-License-Identifier: GPL-2.0-only
#include "d3d_renderer.h"

#include <d3dcompiler.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>

#include "log.h"
#include "no_signal.h"
#include "test_card.h"

namespace fpvwin {

namespace {

double steady_now_s() {
  using clk = std::chrono::steady_clock;
  return std::chrono::duration<double>(clk::now().time_since_epoch()).count();
}

struct alignas(16) QuadConstants {
  float rect[4];      // NDC x0, y0, x1, y1 (left, bottom, right, top)
  float tex_size[2];  // width, height
  float gain;         // brightness multiplier
  float bicubic;      // 1.0 = Catmull-Rom bicubic, 0.0 = bilinear
  float contrast;     // 0.5 .. 1.8
  float saturation;   // 0.0 .. 2.0
  float inv_gamma;    // 1.0 / gamma
  float sharpen;      // 0.0 .. 1.0
  float overscan;     // 0.0 .. 0.08
  float alpha;        // 0.0 .. 1.0 (for smooth cross-fade)
  float pad[2];
};

const char *kShaderSrc = R"hlsl(
cbuffer QuadCB : register(b0) {
  float4 u_rect;
  float2 u_size;
  float  u_gain;
  float  u_bicubic;
  float  u_contrast;
  float  u_saturation;
  float  u_inv_gamma;
  float  u_sharpen;
  float  u_overscan;
  float  u_alpha;
  float2 u_pad;
};

struct VSOut {
  float4 pos : SV_Position;
  float2 uv  : TEXCOORD0;
};

VSOut VSMain(uint id : SV_VertexID) {
  float2 p = float2((id == 1 || id == 3) ? 1.0 : 0.0, (id == 2 || id == 3) ? 1.0 : 0.0);
  VSOut o;
  o.pos = float4(lerp(u_rect.x, u_rect.z, p.x), lerp(u_rect.w, u_rect.y, p.y), 0.0, 1.0);
  o.uv = lerp(u_overscan, 1.0 - u_overscan, p);
  return o;
}

Texture2D    g_tex : register(t0);
SamplerState g_smp : register(s0);

float4 cubic_weights(float f) {
  float f2 = f * f;
  float f3 = f2 * f;
  return float4(
    -0.5 * f3 + f2 - 0.5 * f,
     1.5 * f3 - 2.5 * f2 + 1.0,
    -1.5 * f3 + 2.0 * f2 + 0.5 * f,
     0.5 * f3 - 0.5 * f2
  );
}

float4 sample_bicubic(float2 uv) {
  float2 tc = uv * u_size - 0.5;
  float2 f  = frac(tc);
  float2 p0 = (floor(tc) + 0.5) / u_size;
  float2 inv = 1.0 / u_size;
  float4 wx = cubic_weights(f.x);
  float4 wy = cubic_weights(f.y);
  float4 acc = 0.0;
  [unroll]
  for (int j = -1; j <= 2; ++j) {
    float4 row = 0.0;
    [unroll]
    for (int i = -1; i <= 2; ++i) {
      row += g_tex.SampleLevel(g_smp, p0 + float2(i, j) * inv, 0) * wx[i + 1];
    }
    acc += row * wy[j + 1];
  }
  return saturate(acc);
}

float4 PSMain(VSOut i) : SV_Target {
  float3 rgb = ((u_bicubic > 0.5) ? sample_bicubic(i.uv) : g_tex.Sample(g_smp, i.uv)).rgb;

  // Lightweight 5-tap unsharp / CAS-style sharpening
  if (u_sharpen > 0.001) {
    float2 inv = 1.0 / u_size;
    float3 n = g_tex.SampleLevel(g_smp, i.uv + float2(0.0, -inv.y), 0).rgb;
    float3 s = g_tex.SampleLevel(g_smp, i.uv + float2(0.0,  inv.y), 0).rgb;
    float3 w = g_tex.SampleLevel(g_smp, i.uv + float2(-inv.x, 0.0), 0).rgb;
    float3 e = g_tex.SampleLevel(g_smp, i.uv + float2( inv.x, 0.0), 0).rgb;
    float3 blur = 0.25 * (n + s + w + e);
    rgb = saturate(rgb + (rgb - blur) * (u_sharpen * 1.35));
  }

  // Contrast around 0.5 midpoint
  rgb = (rgb - 0.5) * u_contrast + 0.5;
  // Brightness gain
  rgb = saturate(rgb * u_gain);
  // Saturation (Rec.709 luma)
  float luma = dot(rgb, float3(0.2126, 0.7152, 0.0722));
  rgb = saturate(lerp(float3(luma, luma, luma), rgb, u_saturation));
  // Gamma curve
  if (abs(u_inv_gamma - 1.0) > 0.002) {
    rgb = pow(max(rgb, 1e-5), u_inv_gamma);
  }
  return float4(saturate(rgb), u_alpha);
}
)hlsl";

// Thermal / SDR Amber-Magenta-White colormap for waterfall (0..1 -> ABGR uint32)
uint32_t waterfall_color(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  float r = 0.0f, g = 0.0f, b = 0.0f;
  if (t < 0.25f) {
    const float u = t / 0.25f;
    r = 0.05f + 0.08f * u;
    g = 0.06f + 0.08f * u;
    b = 0.09f + 0.26f * u;
  } else if (t < 0.55f) {
    const float u = (t - 0.25f) / 0.30f;
    r = 0.13f + 0.67f * u;
    g = 0.14f + 0.22f * u;
    b = 0.35f + 0.10f * (1.0f - u);
  } else if (t < 0.82f) {
    const float u = (t - 0.55f) / 0.27f;
    r = 0.80f + 0.18f * u;
    g = 0.36f + 0.44f * u;
    b = 0.25f - 0.15f * u;
  } else {
    const float u = (t - 0.82f) / 0.18f;
    r = 0.98f + 0.02f * u;
    g = 0.80f + 0.20f * u;
    b = 0.10f + 0.88f * u;
  }
  const uint32_t R = static_cast<uint32_t>(std::clamp(r, 0.0f, 1.0f) * 255.0f);
  const uint32_t G = static_cast<uint32_t>(std::clamp(g, 0.0f, 1.0f) * 255.0f);
  const uint32_t B = static_cast<uint32_t>(std::clamp(b, 0.0f, 1.0f) * 255.0f);
  return 0xFF000000u | (B << 16) | (G << 8) | R;
}

}  // namespace

D3DRenderer::~D3DRenderer() { shutdown(); }

bool D3DRenderer::init(HWND hwnd, int width, int height) {
  _hwnd = hwnd;
  _win_w = std::max(1, width);
  _win_h = std::max(1, height);
  update_refresh_hz(hwnd);

  if (!create_swapchain_and_rtv(hwnd, _win_w, _win_h)) return false;
  if (!create_pipeline()) return false;
  ensure_waterfall_texture(kWfW, kWfH);
  return true;
}

void D3DRenderer::shutdown() {
  stop_test_card();
  if (_waitable) {
    CloseHandle(_waitable);
    _waitable = nullptr;
  }
  _wf_srv.Reset();
  _wf_tex.Reset();
  _card_srv.Reset();
  _card_tex.Reset();
  _vid_srv.Reset();
  _vid_tex.Reset();
  _bs.Reset();
  _rs.Reset();
  _sampler.Reset();
  _cb.Reset();
  _ps.Reset();
  _vs.Reset();
  _rtv.Reset();
  _swap.Reset();
  _ctx.Reset();
  _dev.Reset();
}

void D3DRenderer::set_full_frame_callback(FullFrameCallback cb) {
  std::lock_guard<std::mutex> lk(_cb_m);
  _full_frame_cb = std::move(cb);
}

bool D3DRenderer::copy_snapshot(std::vector<uint8_t> &out_rgbx, int &out_w, int &out_h) {
  std::lock_guard<std::mutex> lk(_fm);
  if (!_cleared && _stage_w > 0 && _stage_h > 0 && !_stage.empty()) {
    out_rgbx = _stage;
    out_w = _stage_w;
    out_h = _stage_h;
    return true;
  }
  if (_card_w > 0 && _card_h > 0 && !_card_px.empty()) {
    out_rgbx = _card_px;
    out_w = _card_w;
    out_h = _card_h;
    return true;
  }
  return false;
}

void D3DRenderer::update_refresh_hz(HWND hwnd) {
  HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
  MONITORINFOEXW mi{};
  mi.cbSize = sizeof(mi);
  if (GetMonitorInfoW(mon, &mi)) {
    DEVMODEW dm{};
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1) {
      _refresh_hz = static_cast<double>(dm.dmDisplayFrequency);
      return;
    }
  }
  _refresh_hz = 60.0;
}

bool D3DRenderer::create_swapchain_and_rtv(HWND hwnd, int width, int height) {
  Microsoft::WRL::ComPtr<IDXGIFactory5> factory;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return false;

  BOOL allow_tearing = FALSE;
  if (SUCCEEDED(factory->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allow_tearing,
                                             sizeof(allow_tearing)))) {
    _tearing = (allow_tearing == TRUE);
  }

  UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
  const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
  D3D_FEATURE_LEVEL got{};
  HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels, 2, D3D11_SDK_VERSION,
                                 &_dev, &got, &_ctx);
  if (FAILED(hr)) {
    hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, levels, 2, D3D11_SDK_VERSION, &_dev, &got,
                           &_ctx);
    if (FAILED(hr)) return false;
  }

  DXGI_SWAP_CHAIN_DESC1 sd{};
  sd.Width = static_cast<UINT>(width);
  sd.Height = static_cast<UINT>(height);
  sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.SampleDesc.Count = 1;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.BufferCount = 2;
  sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  sd.Scaling = DXGI_SCALING_STRETCH;
  sd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
  sd.Flags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT |
             (_tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0);

  Microsoft::WRL::ComPtr<IDXGISwapChain1> sc1;
  hr = factory->CreateSwapChainForHwnd(_dev.Get(), hwnd, &sd, nullptr, nullptr, &sc1);
  if (FAILED(hr)) {
    _tearing = false;
    sd.Flags = 0;
    hr = factory->CreateSwapChainForHwnd(_dev.Get(), hwnd, &sd, nullptr, nullptr, &sc1);
    if (FAILED(hr)) return false;
  }
  factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);

  if (FAILED(sc1.As(&_swap))) return false;
  if (sd.Flags & DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT) {
    _swap->SetMaximumFrameLatency(1);
    _waitable = _swap->GetFrameLatencyWaitableObject();
  }

  Microsoft::WRL::ComPtr<ID3D11Texture2D> back;
  if (FAILED(_swap->GetBuffer(0, IID_PPV_ARGS(&back)))) return false;
  if (FAILED(_dev->CreateRenderTargetView(back.Get(), nullptr, &_rtv))) return false;

  KP_LOGI("d3d11: swapchain %dx%d, %.0f Hz, allow_tearing=%s", width, height, _refresh_hz,
          _tearing ? "yes" : "no");
  return true;
}

bool D3DRenderer::create_pipeline() {
  Microsoft::WRL::ComPtr<ID3DBlob> vsb, psb, err;
  if (FAILED(D3DCompile(kShaderSrc, std::strlen(kShaderSrc), "video.hlsl", nullptr, nullptr, "VSMain", "vs_5_0", 0, 0,
                        &vsb, &err))) {
    if (err) KP_LOGE("d3d11 VS error: %s", static_cast<const char *>(err->GetBufferPointer()));
    return false;
  }
  if (FAILED(D3DCompile(kShaderSrc, std::strlen(kShaderSrc), "video.hlsl", nullptr, nullptr, "PSMain", "ps_5_0", 0, 0,
                        &psb, &err))) {
    if (err) KP_LOGE("d3d11 PS error: %s", static_cast<const char *>(err->GetBufferPointer()));
    return false;
  }
  if (FAILED(_dev->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &_vs))) return false;
  if (FAILED(_dev->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &_ps))) return false;

  D3D11_BUFFER_DESC cbd{};
  cbd.ByteWidth = sizeof(QuadConstants);
  cbd.Usage = D3D11_USAGE_DYNAMIC;
  cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
  cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
  if (FAILED(_dev->CreateBuffer(&cbd, nullptr, &_cb))) return false;

  D3D11_SAMPLER_DESC smd{};
  smd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
  smd.AddressU = smd.AddressV = smd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
  if (FAILED(_dev->CreateSamplerState(&smd, &_sampler))) return false;

  D3D11_RASTERIZER_DESC rsd{};
  rsd.FillMode = D3D11_FILL_SOLID;
  rsd.CullMode = D3D11_CULL_NONE;
  rsd.ScissorEnable = TRUE;
  rsd.DepthClipEnable = FALSE;
  if (FAILED(_dev->CreateRasterizerState(&rsd, &_rs))) return false;

  D3D11_BLEND_DESC bsd{};
  bsd.RenderTarget[0].BlendEnable = TRUE;
  bsd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
  bsd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
  bsd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
  bsd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
  bsd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
  bsd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
  bsd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
  if (FAILED(_dev->CreateBlendState(&bsd, &_bs))) return false;

  return true;
}

void D3DRenderer::resize(int width, int height) {
  if (!_swap || width <= 0 || height <= 0) return;
  if (width == _win_w && height == _win_h) return;
  _win_w = width;
  _win_h = height;
  update_refresh_hz(_hwnd);

  _ctx->OMSetRenderTargets(0, nullptr, nullptr);
  _rtv.Reset();
  UINT flags = (_waitable ? DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT : 0) |
               (_tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0);
  if (SUCCEEDED(_swap->ResizeBuffers(0, static_cast<UINT>(width), static_cast<UINT>(height), DXGI_FORMAT_UNKNOWN,
                                     flags))) {
    Microsoft::WRL::ComPtr<ID3D11Texture2D> back;
    if (SUCCEEDED(_swap->GetBuffer(0, IID_PPV_ARGS(&back)))) {
      _dev->CreateRenderTargetView(back.Get(), nullptr, &_rtv);
    }
  }
}

void D3DRenderer::wait_frame_latency() {
  if (_waitable) WaitForSingleObjectEx(_waitable, 16, TRUE);
}

void D3DRenderer::post_frame(const kp::Frame &f) {
  if (!f.data || f.width <= 0 || f.height <= 0) return;
  bool fire_full = false;
  std::vector<uint8_t> dvr_copy;
  int fw = f.width, fh = f.height;
  {
    std::lock_guard<std::mutex> lk(_fm);
    const size_t total = static_cast<size_t>(f.width) * f.height * 4;
    const bool size_changed = (f.width != _stage_w || f.height != _stage_h);
    if (size_changed) {
      _stage.assign(total, 0);
      _stage_w = f.width;
      _stage_h = f.height;
      _dirty_y0 = 0;
      _dirty_y1 = f.height;
    }
    const int y0 = std::clamp(f.y0, 0, f.height);
    const int y1 = std::clamp(f.y1 > 0 ? f.y1 : f.height, y0, f.height);
    if (y1 > y0) {
      const size_t row_bytes = static_cast<size_t>(f.width) * 4;
      std::memcpy(_stage.data() + static_cast<size_t>(y0) * row_bytes,
                  f.data + static_cast<size_t>(y0) * row_bytes,
                  static_cast<size_t>(y1 - y0) * row_bytes);
      if (!_dirty) {
        _dirty_y0 = y0;
        _dirty_y1 = y1;
      } else {
        _dirty_y0 = std::min(_dirty_y0, y0);
        _dirty_y1 = std::max(_dirty_y1, y1);
      }
      _dirty = true;
    }
    _cleared = false;
    _last_frame_s = steady_now_s();
    if (f.times.t_first > 0.0 && f.times.t_last > 0.0) {
      _cur_t0 = f.times.t_first;
      _cur_t1 = f.times.t_last;
      _has_times = true;
    }
    if (f.finished()) {
      std::lock_guard<std::mutex> clk(_cb_m);
      if (_full_frame_cb) {
        fire_full = true;
        dvr_copy = _stage;
      }
    }
  }
  if (fire_full) {
    FullFrameCallback cb;
    {
      std::lock_guard<std::mutex> clk(_cb_m);
      cb = _full_frame_cb;
    }
    if (cb) cb(dvr_copy.data(), fw, fh);
  }
}

void D3DRenderer::clear() {
  std::lock_guard<std::mutex> lk(_fm);
  _cleared = true;
  _dirty = false;
  _has_times = false;
  _hold_until_s = 0.0;
}

void D3DRenderer::hold_picture(int ms) {
  std::lock_guard<std::mutex> lk(_fm);
  _hold_until_s = steady_now_s() + ms * 1e-3;
}

void D3DRenderer::set_card_label(const std::string &label) {
  std::lock_guard<std::mutex> lk(_fm);
  _label = label;
}

void D3DRenderer::stop_test_card() {
  std::lock_guard<std::mutex> lk(_card_m);
  _card_on = false;
  if (_card_thread.joinable()) _card_thread.join();
}

void D3DRenderer::set_test_card(bool on) {
  stop_test_card();
  if (!on) {
    clear();
    return;
  }
  std::lock_guard<std::mutex> lk(_card_m);
  _card_on = true;
  _card_thread = std::thread([this] {
    std::vector<uint8_t> px;
    const int w = kp::DecoderOpts{}.width;
    const int h = kp::kNtsc.window.frame_lines();
    for (int tick = 1; _card_on.load(); ++tick) {
      kp::test_card(px, w, h, tick);
      kp::Frame f{px.data(), w, h, 0, h};
      const double now = steady_now_s();
      f.times.t_first = now - 0.008;
      f.times.t_last = now;
      post_frame(f);
      std::this_thread::sleep_for(std::chrono::milliseconds(33));
    }
  });
}

void D3DRenderer::ensure_video_texture(int w, int h) {
  if (_vid_tex && _tex_w == w && _tex_h == h) return;
  _vid_srv.Reset();
  _vid_tex.Reset();
  D3D11_TEXTURE2D_DESC td{};
  td.Width = static_cast<UINT>(w);
  td.Height = static_cast<UINT>(h);
  td.MipLevels = 1;
  td.ArraySize = 1;
  td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  td.SampleDesc.Count = 1;
  td.Usage = D3D11_USAGE_DEFAULT;
  td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  if (SUCCEEDED(_dev->CreateTexture2D(&td, nullptr, &_vid_tex))) {
    _dev->CreateShaderResourceView(_vid_tex.Get(), nullptr, &_vid_srv);
    _tex_w = w;
    _tex_h = h;
  }
}

void D3DRenderer::ensure_card_texture(float aspect, const std::string &label) {
  const int cw = 640;
  const int ch = std::max(240, static_cast<int>(std::lround(cw / std::max(aspect, 0.5f))));
  if (_card_tex && _card_w == cw && _card_h == ch && _card_built_label == label) return;

  std::vector<uint8_t> px;
  kp::no_signal_card(px, cw, ch, label);

  _card_srv.Reset();
  _card_tex.Reset();
  D3D11_TEXTURE2D_DESC td{};
  td.Width = static_cast<UINT>(cw);
  td.Height = static_cast<UINT>(ch);
  td.MipLevels = 1;
  td.ArraySize = 1;
  td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  td.SampleDesc.Count = 1;
  td.Usage = D3D11_USAGE_IMMUTABLE;
  td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  D3D11_SUBRESOURCE_DATA init{};
  init.pSysMem = px.data();
  init.SysMemPitch = static_cast<UINT>(cw * 4);
  if (SUCCEEDED(_dev->CreateTexture2D(&td, &init, &_card_tex))) {
    _dev->CreateShaderResourceView(_card_tex.Get(), nullptr, &_card_srv);
    _card_w = cw;
    _card_h = ch;
    _card_built_label = label;
    std::lock_guard<std::mutex> lk(_fm);
    _card_px = std::move(px);
  }
}

void D3DRenderer::ensure_waterfall_texture(int w, int h) {
  if (_wf_tex) return;
  _wf_rgba.assign(static_cast<size_t>(w) * h, 0xFF14100Eu);
  D3D11_TEXTURE2D_DESC td{};
  td.Width = static_cast<UINT>(w);
  td.Height = static_cast<UINT>(h);
  td.MipLevels = 1;
  td.ArraySize = 1;
  td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  td.SampleDesc.Count = 1;
  td.Usage = D3D11_USAGE_DEFAULT;
  td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  D3D11_SUBRESOURCE_DATA init{};
  init.pSysMem = _wf_rgba.data();
  init.SysMemPitch = static_cast<UINT>(w * 4);
  if (SUCCEEDED(_dev->CreateTexture2D(&td, &init, &_wf_tex))) {
    _dev->CreateShaderResourceView(_wf_tex.Get(), nullptr, &_wf_srv);
  }
}

void D3DRenderer::push_waterfall_row(const float *db_bins, int bin_count, float max_db) {
  if (!_wf_tex || !db_bins || bin_count <= 0) return;
  // Scroll existing rows down by 1 (newest at top)
  std::memmove(_wf_rgba.data() + kWfW, _wf_rgba.data(), static_cast<size_t>(kWfW) * (kWfH - 1) * sizeof(uint32_t));
  const float inv_max = 1.0f / std::max(10.0f, max_db);
  for (int x = 0; x < kWfW; ++x) {
    const int bi = std::clamp((x * bin_count) / kWfW, 0, bin_count - 1);
    const float v = db_bins[bi];
    _wf_rgba[x] = std::isnan(v) ? 0xFF161311u : waterfall_color(v * inv_max);
  }
  _ctx->UpdateSubresource(_wf_tex.Get(), 0, nullptr, _wf_rgba.data(), static_cast<UINT>(kWfW * 4), 0);
}

void D3DRenderer::clear_waterfall() {
  if (!_wf_tex) return;
  std::fill(_wf_rgba.begin(), _wf_rgba.end(), 0xFF161311u);
  _ctx->UpdateSubresource(_wf_tex.Get(), 0, nullptr, _wf_rgba.data(), static_cast<UINT>(kWfW * 4), 0);
}

void D3DRenderer::upload_pending(double hold_timeout_s) {
  std::lock_guard<std::mutex> lk(_fm);
  const double now = steady_now_s();
  if (_cleared) {
    _have_pic = false;
    return;
  }
  if (_have_pic && (now - _last_frame_s > hold_timeout_s + 0.5) && (now > _hold_until_s)) {
    _have_pic = false;
  }
  if (!_dirty || _stage_w <= 0 || _stage_h <= 0) return;

  ensure_video_texture(_stage_w, _stage_h);
  if (_vid_tex) {
    const int y0 = std::clamp(_dirty_y0, 0, _stage_h);
    const int y1 = std::clamp(_dirty_y1, y0, _stage_h);
    if (y1 > y0) {
      D3D11_BOX box{};
      box.left = 0;
      box.right = static_cast<UINT>(_stage_w);
      box.top = static_cast<UINT>(y0);
      box.bottom = static_cast<UINT>(y1);
      box.front = 0;
      box.back = 1;
      const UINT pitch = static_cast<UINT>(_stage_w * 4);
      _ctx->UpdateSubresource(_vid_tex.Get(), 0, &box, _stage.data() + static_cast<size_t>(y0) * pitch, pitch, 0);
      _have_pic = true;
    }
  }
  _dirty = false;
}

D3DRenderer::RectF D3DRenderer::compute_layout(const RectF &win, float aspect, FitMode fit, float scale) {
  float w = win.w;
  float h = win.h;
  const float win_ar = (h > 0.0f) ? (w / h) : aspect;
  if (fit == FitMode::Fit) {
    if (win_ar > aspect) w = h * aspect;
    else h = w / aspect;
  } else if (fit == FitMode::Crop) {
    if (win_ar > aspect) h = w / aspect;
    else w = h * aspect;
  }
  w *= scale;
  h *= scale;
  return RectF{win.x + (win.w - w) * 0.5f, win.y + (win.h - h) * 0.5f, w, h};
}

void D3DRenderer::draw_quad(ID3D11ShaderResourceView *srv, int tex_w, int tex_h, const RectF &dst,
                            const D3D11_RECT &scissor, const GradeParams &gp) {
  if (!srv || tex_w <= 0 || tex_h <= 0) return;
  D3D11_MAPPED_SUBRESOURCE mapped{};
  if (SUCCEEDED(_ctx->Map(_cb.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
    auto *c = static_cast<QuadConstants *>(mapped.pData);
    const float vw = static_cast<float>(_win_w);
    const float vh = static_cast<float>(_win_h);
    c->rect[0] = (dst.x / vw) * 2.0f - 1.0f;
    c->rect[2] = ((dst.x + dst.w) / vw) * 2.0f - 1.0f;
    c->rect[3] = 1.0f - (dst.y / vh) * 2.0f;
    c->rect[1] = 1.0f - ((dst.y + dst.h) / vh) * 2.0f;
    c->tex_size[0] = static_cast<float>(tex_w);
    c->tex_size[1] = static_cast<float>(tex_h);
    c->gain = gp.gain;
    c->bicubic = gp.bicubic ? 1.0f : 0.0f;
    c->contrast = gp.contrast;
    c->saturation = gp.saturation;
    c->inv_gamma = 1.0f / std::max(0.2f, gp.gamma);
    c->sharpen = gp.sharpen;
    c->overscan = gp.overscan;
    c->alpha = gp.alpha;
    c->pad[0] = c->pad[1] = 0.0f;
    _ctx->Unmap(_cb.Get(), 0);
  }
  _ctx->RSSetScissorRects(1, &scissor);
  _ctx->PSSetShaderResources(0, 1, &srv);
  _ctx->Draw(4, 0);
  ID3D11ShaderResourceView *null_srv = nullptr;
  _ctx->PSSetShaderResources(0, 1, &null_srv);
}

void D3DRenderer::begin_frame(const Settings &settings, const CanvasRect &video_rect) {
  if (!_rtv) return;
  upload_pending(settings.hold_timeout_s);

  std::string label;
  double stale_age = 0.0;
  bool has_t = false;
  double t0 = 0.0, t1 = 0.0;
  {
    std::lock_guard<std::mutex> lk(_fm);
    label = _label;
    stale_age = steady_now_s() - _last_frame_s;
    has_t = _has_times;
    t0 = _cur_t0;
    t1 = _cur_t1;
  }

  ensure_card_texture(settings.aspect(), label);

  const float clear_col[4] = {0.065f, 0.070f, 0.082f, 1.0f};
  ID3D11RenderTargetView *rtv = _rtv.Get();
  _ctx->OMSetRenderTargets(1, &rtv, nullptr);
  _ctx->ClearRenderTargetView(rtv, clear_col);

  const float cx = std::clamp(video_rect.x, 0.0f, static_cast<float>(_win_w));
  const float cy = std::clamp(video_rect.y, 0.0f, static_cast<float>(_win_h));
  const float cw = std::clamp(video_rect.w, 0.0f, static_cast<float>(_win_w) - cx);
  const float ch = std::clamp(video_rect.h, 0.0f, static_cast<float>(_win_h) - cy);
  if (cw < 4.0f || ch < 4.0f) return;

  D3D11_VIEWPORT vp{};
  vp.Width = static_cast<float>(_win_w);
  vp.Height = static_cast<float>(_win_h);
  vp.MaxDepth = 1.0f;
  _ctx->RSSetViewports(1, &vp);
  _ctx->RSSetState(_rs.Get());
  _ctx->OMSetBlendState(_bs.Get(), nullptr, 0xFFFFFFFF);
  _ctx->IASetInputLayout(nullptr);
  _ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
  _ctx->VSSetShader(_vs.Get(), nullptr, 0);
  _ctx->PSSetShader(_ps.Get(), nullptr, 0);
  ID3D11Buffer *cbs[1] = {_cb.Get()};
  _ctx->VSSetConstantBuffers(0, 1, cbs);
  _ctx->PSSetConstantBuffers(0, 1, cbs);
  ID3D11SamplerState *smps[1] = {_sampler.Get()};
  _ctx->PSSetSamplers(0, 1, smps);

  // Smooth fade-out transition when signal stops (between hold_timeout_s and hold_timeout_s + 0.5 s)
  float pic_alpha = 0.0f;
  if (_have_pic) {
    if (stale_age <= settings.hold_timeout_s) pic_alpha = 1.0f;
    else pic_alpha = static_cast<float>(std::clamp(1.0 - (stale_age - settings.hold_timeout_s) / 0.5, 0.0, 1.0));
  }

  GradeParams card_gp;
  card_gp.gain = settings.brightness_gain();
  card_gp.bicubic = false;
  card_gp.alpha = 1.0f;

  GradeParams vid_gp;
  vid_gp.gain = settings.brightness_gain() * ((stale_age > 0.45) ? 0.65f : 1.0f);
  vid_gp.contrast = settings.contrast;
  vid_gp.saturation = settings.saturation;
  vid_gp.gamma = settings.gamma;
  vid_gp.sharpen = settings.sharpen;
  vid_gp.overscan = settings.overscan;
  vid_gp.alpha = pic_alpha;
  vid_gp.bicubic = true;

  auto draw_eye = [&](const RectF &win, const D3D11_RECT &sc) {
    const RectF dst = compute_layout(win, settings.aspect(), settings.fit,
                                     settings.goggles ? settings.goggles_scale : settings.scale);
    if (pic_alpha < 0.999f) {
      draw_quad(_card_srv.Get(), _card_w, _card_h, dst, sc, card_gp);
    }
    if (pic_alpha > 0.001f && _vid_srv) {
      draw_quad(_vid_srv.Get(), _tex_w, _tex_h, dst, sc, vid_gp);
    }
  };

  const LONG sc_l = static_cast<LONG>(cx);
  const LONG sc_t = static_cast<LONG>(cy);
  const LONG sc_r = static_cast<LONG>(cx + cw);
  const LONG sc_b = static_cast<LONG>(cy + ch);

  if (!settings.goggles) {
    draw_eye(RectF{cx, cy, cw, ch}, D3D11_RECT{sc_l, sc_t, sc_r, sc_b});
  } else {
    const float half_w = cw * 0.5f;
    const float shift_px = settings.eye_spacing * Settings::kEyeShiftMax * cw;
    const float ox_px = settings.eye_offset_x * Settings::kEyeOffsetXMax * cw;
    const float oy_px = -settings.eye_offset_y * Settings::kEyeOffsetYMax * ch;
    const LONG mid_x = static_cast<LONG>(cx + half_w);

    draw_eye(RectF{cx + ox_px + shift_px, cy + oy_px, half_w, ch}, D3D11_RECT{sc_l, sc_t, mid_x, sc_b});
    draw_eye(RectF{cx + half_w + ox_px - shift_px, cy + oy_px, half_w, ch}, D3D11_RECT{mid_x, sc_t, sc_r, sc_b});
  }

  if (_have_pic && has_t) {
    const double now = steady_now_s();
    const double half_refresh = 0.5 / std::max(_refresh_hz, 30.0);
    const double top = (now - t0 + half_refresh) * 1000.0;
    const double bot = (now - t1 + half_refresh) * 1000.0;
    if (top > 0.0 && top < 500.0 && bot > 0.0 && bot < 500.0) {
      const double alpha = 0.12;
      if (_last_top_ms <= 0.0) {
        _last_top_ms = top;
        _last_bot_ms = bot;
      } else {
        _last_top_ms += (top - _last_top_ms) * alpha;
        _last_bot_ms += (bot - _last_bot_ms) * alpha;
      }
      _lat_updated_s = now;
    }
  }
}

void D3DRenderer::end_frame(bool vsync) {
  if (!_swap) return;
  if (vsync) {
    _swap->Present(1, 0);
  } else {
    _swap->Present(0, _tearing ? DXGI_PRESENT_ALLOW_TEARING : 0);
  }
}

ID3D11ShaderResourceView *D3DRenderer::preview_srv() const {
  return _have_pic ? _vid_srv.Get() : _card_srv.Get();
}

LatencySnapshot D3DRenderer::latency() {
  LatencySnapshot out;
  out.refresh_hz = _refresh_hz;
  out.tearing = _tearing;
  if (_have_pic && (steady_now_s() - _lat_updated_s < 2.0) && _last_top_ms > 0.0) {
    out.valid = true;
    out.top_ms = _last_top_ms;
    out.bottom_ms = _last_bot_ms;
  }
  return out;
}

}  // namespace fpvwin
