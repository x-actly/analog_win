// SPDX-License-Identifier: GPL-2.0-only
#include "dvr_recorder.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <chrono>
#include <cstring>

#include "log.h"

namespace fpvwin {

namespace {

int64_t steady_ms_now() {
  using clk = std::chrono::steady_clock;
  return std::chrono::duration_cast<std::chrono::milliseconds>(clk::now().time_since_epoch()).count();
}

std::wstring utf8_to_wide(const std::string &s) {
  if (s.empty()) return {};
  const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
  if (n <= 1) return {};
  std::wstring out(static_cast<size_t>(n - 1), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, out.data(), n);
  return out;
}

}  // namespace

DvrRecorder::DvrRecorder() = default;

DvrRecorder::~DvrRecorder() { stop(); }

bool DvrRecorder::start(const std::string &mp4_path, int width, int height, int fps) {
  stop();
  // H.264 requires even dimensions
  const int w = std::max(16, width & ~1);
  const int h = std::max(16, height & ~1);
  const int rate = std::clamp(fps, 15, 60);

  {
    std::lock_guard<std::mutex> lk(_m);
    _q.clear();
    _path = mp4_path;
    _last_err.clear();
  }
  _frames_written = 0;
  _start_ms = steady_ms_now();
  _stop_req = false;
  _recording = true;
  _worker = std::thread(&DvrRecorder::writer_loop, this, mp4_path, w, h, rate);
  KP_LOGI("dvr: recording started %dx%d @ %d fps -> %s", w, h, rate, mp4_path.c_str());
  return true;
}

void DvrRecorder::stop() {
  _stop_req = true;
  _cv.notify_all();
  if (_worker.joinable()) _worker.join();
  _recording = false;
}

void DvrRecorder::push_frame(const uint8_t *rgbx, int width, int height) {
  if (!_recording.load() || !rgbx || width <= 0 || height <= 0) return;
  const int64_t ts_hns = std::max<int64_t>(0, (steady_ms_now() - _start_ms)) * 10000LL;
  std::lock_guard<std::mutex> lk(_m);
  if (_q.size() >= 8) _q.pop_front();  // never block live video
  QueuedFrame qf;
  qf.width = width;
  qf.height = height;
  qf.timestamp_hns = ts_hns;
  qf.rgbx.assign(rgbx, rgbx + static_cast<size_t>(width) * height * 4);
  _q.push_back(std::move(qf));
  _cv.notify_one();
}

double DvrRecorder::elapsed_seconds() const {
  if (!_recording.load()) return 0.0;
  return std::max(0.0, (steady_ms_now() - _start_ms) * 1e-3);
}

std::string DvrRecorder::current_path() const {
  std::lock_guard<std::mutex> lk(_m);
  return _path;
}

std::string DvrRecorder::last_error() const {
  std::lock_guard<std::mutex> lk(_m);
  return _last_err;
}

void DvrRecorder::writer_loop(std::string path, int width, int height, int fps) {
  auto set_err = [&](const std::string &e) {
    KP_LOGE("dvr: %s", e.c_str());
    std::lock_guard<std::mutex> lk(_m);
    _last_err = e;
  };

  HRESULT hr_co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  const bool co_owned = SUCCEEDED(hr_co);
  HRESULT hr_mf = MFStartup(MF_VERSION);
  if (FAILED(hr_mf)) {
    set_err("MFStartup fehlgeschlagen");
    _recording = false;
    if (co_owned) CoUninitialize();
    return;
  }

  Microsoft::WRL::ComPtr<IMFAttributes> attrs;
  MFCreateAttributes(&attrs, 2);
  if (attrs) {
    attrs->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
    attrs->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE);
  }

  Microsoft::WRL::ComPtr<IMFSinkWriter> writer;
  const std::wstring wpath = utf8_to_wide(path);
  HRESULT hr = MFCreateSinkWriterFromURL(wpath.c_str(), nullptr, attrs.Get(), &writer);
  if (FAILED(hr)) {
    set_err("Konnte MP4-Ausgabedatei nicht anlegen");
    MFShutdown();
    _recording = false;
    if (co_owned) CoUninitialize();
    return;
  }

  // Output stream: H.264
  Microsoft::WRL::ComPtr<IMFMediaType> out_type;
  MFCreateMediaType(&out_type);
  out_type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
  out_type->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
  out_type->SetUINT32(MF_MT_AVG_BITRATE, 8000000);
  out_type->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
  MFSetAttributeSize(out_type.Get(), MF_MT_FRAME_SIZE, static_cast<UINT32>(width), static_cast<UINT32>(height));
  MFSetAttributeRatio(out_type.Get(), MF_MT_FRAME_RATE, static_cast<UINT32>(fps), 1);
  MFSetAttributeRatio(out_type.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);

  DWORD stream_idx = 0;
  hr = writer->AddStream(out_type.Get(), &stream_idx);
  if (FAILED(hr)) {
    set_err("H.264 Stream konnte nicht erstellt werden");
    MFShutdown();
    _recording = false;
    if (co_owned) CoUninitialize();
    return;
  }

  // Input stream: RGB32 (BGRA32 top-down with positive stride)
  Microsoft::WRL::ComPtr<IMFMediaType> in_type;
  MFCreateMediaType(&in_type);
  in_type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
  in_type->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
  in_type->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
  in_type->SetUINT32(MF_MT_DEFAULT_STRIDE, static_cast<UINT32>(width * 4));
  MFSetAttributeSize(in_type.Get(), MF_MT_FRAME_SIZE, static_cast<UINT32>(width), static_cast<UINT32>(height));
  MFSetAttributeRatio(in_type.Get(), MF_MT_FRAME_RATE, static_cast<UINT32>(fps), 1);
  MFSetAttributeRatio(in_type.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);

  hr = writer->SetInputMediaType(stream_idx, in_type.Get(), nullptr);
  if (FAILED(hr)) {
    set_err("RGB32 Eingabeformat wurde vom Encoder abgelehnt");
    MFShutdown();
    _recording = false;
    if (co_owned) CoUninitialize();
    return;
  }

  hr = writer->BeginWriting();
  if (FAILED(hr)) {
    set_err("BeginWriting fehlgeschlagen");
    MFShutdown();
    _recording = false;
    if (co_owned) CoUninitialize();
    return;
  }

  const int64_t frame_dur = 10000000LL / fps;
  int64_t last_ts = -1;
  const DWORD buf_bytes = static_cast<DWORD>(width) * static_cast<DWORD>(height) * 4;

  for (;;) {
    QueuedFrame qf;
    {
      std::unique_lock<std::mutex> lk(_m);
      _cv.wait(lk, [&] { return _stop_req.load() || !_q.empty(); });
      if (_q.empty()) {
        if (_stop_req.load()) break;
        continue;
      }
      qf = std::move(_q.front());
      _q.pop_front();
    }

    Microsoft::WRL::ComPtr<IMFMediaBuffer> mbuf;
    if (FAILED(MFCreateMemoryBuffer(buf_bytes, &mbuf))) continue;
    BYTE *dst = nullptr;
    if (SUCCEEDED(mbuf->Lock(&dst, nullptr, nullptr))) {
      // Nearest-row/col blit + RGBX -> BGRX (top-down)
      for (int y = 0; y < height; ++y) {
        const int sy = (qf.height == height) ? y : (y * qf.height) / height;
        const uint8_t *srow = qf.rgbx.data() + static_cast<size_t>(sy) * qf.width * 4;
        uint8_t *drow = dst + static_cast<size_t>(y) * width * 4;
        if (qf.width == width) {
          for (int x = 0; x < width; ++x) {
            drow[4 * x + 0] = srow[4 * x + 2];  // B
            drow[4 * x + 1] = srow[4 * x + 1];  // G
            drow[4 * x + 2] = srow[4 * x + 0];  // R
            drow[4 * x + 3] = 255;
          }
        } else {
          for (int x = 0; x < width; ++x) {
            const int sx = (x * qf.width) / width;
            drow[4 * x + 0] = srow[4 * sx + 2];
            drow[4 * x + 1] = srow[4 * sx + 1];
            drow[4 * x + 2] = srow[4 * sx + 0];
            drow[4 * x + 3] = 255;
          }
        }
      }
      mbuf->Unlock();
      mbuf->SetCurrentLength(buf_bytes);

      Microsoft::WRL::ComPtr<IMFSample> sample;
      if (SUCCEEDED(MFCreateSample(&sample))) {
        sample->AddBuffer(mbuf.Get());
        int64_t ts = qf.timestamp_hns;
        if (last_ts >= 0 && ts <= last_ts) ts = last_ts + frame_dur / 4;
        last_ts = ts;
        sample->SetSampleTime(ts);
        sample->SetSampleDuration(frame_dur);
        if (SUCCEEDED(writer->WriteSample(stream_idx, sample.Get()))) {
          ++_frames_written;
        }
      }
    }
  }

  writer->Finalize();
  writer.Reset();
  MFShutdown();
  _recording = false;
  KP_LOGI("dvr: finished (%llu frames) -> %s", static_cast<unsigned long long>(_frames_written.load()), path.c_str());
  if (co_owned) CoUninitialize();
}

bool DvrRecorder::save_png(const std::string &png_path, const uint8_t *rgbx, int width, int height,
                           std::string *err_out) {
  if (!rgbx || width <= 0 || height <= 0) {
    if (err_out) *err_out = "Kein Bild zum Speichern vorhanden";
    return false;
  }
  HRESULT hr_co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  const bool co_owned = SUCCEEDED(hr_co);
  bool ok = false;
  {
    Microsoft::WRL::ComPtr<IWICImagingFactory> fac;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&fac));
    if (SUCCEEDED(hr)) {
      Microsoft::WRL::ComPtr<IWICStream> stream;
      const std::wstring wpath = utf8_to_wide(png_path);
      if (SUCCEEDED(fac->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(wpath.c_str(), GENERIC_WRITE))) {
        Microsoft::WRL::ComPtr<IWICBitmapEncoder> enc;
        Microsoft::WRL::ComPtr<IWICBitmapFrameEncode> frame;
        if (SUCCEEDED(fac->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) &&
            SUCCEEDED(enc->Initialize(stream.Get(), WICBitmapEncoderNoCache)) &&
            SUCCEEDED(enc->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
            SUCCEEDED(frame->SetSize(static_cast<UINT>(width), static_cast<UINT>(height)))) {
          WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppRGBA;
          frame->SetPixelFormat(&fmt);
          // Convert RGBX -> RGBA with alpha=255
          std::vector<uint8_t> buf(static_cast<size_t>(width) * height * 4);
          const bool want_bgra = (fmt == GUID_WICPixelFormat32bppBGRA || fmt == GUID_WICPixelFormat32bppBGR);
          for (size_t i = 0; i < static_cast<size_t>(width) * height; ++i) {
            if (want_bgra) {
              buf[4 * i + 0] = rgbx[4 * i + 2];
              buf[4 * i + 1] = rgbx[4 * i + 1];
              buf[4 * i + 2] = rgbx[4 * i + 0];
            } else {
              buf[4 * i + 0] = rgbx[4 * i + 0];
              buf[4 * i + 1] = rgbx[4 * i + 1];
              buf[4 * i + 2] = rgbx[4 * i + 2];
            }
            buf[4 * i + 3] = 255;
          }
          if (SUCCEEDED(frame->WritePixels(static_cast<UINT>(height), static_cast<UINT>(width * 4),
                                           static_cast<UINT>(buf.size()), buf.data())) &&
              SUCCEEDED(frame->Commit()) && SUCCEEDED(enc->Commit())) {
            ok = true;
          }
        }
      }
    }
  }
  if (co_owned) CoUninitialize();
  if (!ok && err_out) *err_out = "PNG konnte nicht geschrieben werden";
  return ok;
}

}  // namespace fpvwin
