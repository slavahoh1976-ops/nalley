#pragma once
// NDI® для движка: приём (источник слоя) и отправка (выход композиции со звуком).
// Библиотека NDI (Processing.NDI.Lib.x64.dll) грузится при первом обращении: рядом с движком или из NDI Runtime.
// Объявления — по открытому C-интерфейсу NDI SDK (v5/v6). NDI® — товарный знак Vizrt NDI AB.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>
#include "vdec.hpp"

namespace ms {
namespace ndi {
struct Source { const char* p_ndi_name; const char* p_url_address; };
struct FindCreate { bool show_local_sources; const char* p_groups; const char* p_extra_ips; };
struct RecvCreateV3 { Source source_to_connect_to; int color_format; int bandwidth; bool allow_video_fields; const char* p_ndi_recv_name; };
struct VideoFrameV2 { int xres, yres; uint32_t FourCC; int frame_rate_N, frame_rate_D; float picture_aspect_ratio; int frame_format_type; int64_t timecode; uint8_t* p_data; int line_stride_in_bytes; const char* p_metadata; int64_t timestamp; };
struct AudioFrameV2 { int sample_rate, no_channels, no_samples; int64_t timecode; float* p_data; int channel_stride_in_bytes; const char* p_metadata; int64_t timestamp; };
struct SendCreate { const char* p_ndi_name; const char* p_groups; bool clock_video, clock_audio; };
constexpr uint32_t fourcc(char a, char b, char c, char d) { return uint32_t(uint8_t(a)) | uint32_t(uint8_t(b)) << 8 | uint32_t(uint8_t(c)) << 16 | uint32_t(uint8_t(d)) << 24; }
constexpr int64_t kSynth = INT64_MAX;  // NDIlib_send_timecode_synthesize

/** Функции библиотеки NDI (берутся по имени). */
struct Lib {
  HMODULE h = nullptr; std::string err;
  bool (*initialize)() = nullptr;
  void* (*find_create_v2)(const FindCreate*) = nullptr;
  void (*find_destroy)(void*) = nullptr;
  const Source* (*find_get_current_sources)(void*, uint32_t*) = nullptr;
  bool (*find_wait_for_sources)(void*, uint32_t) = nullptr;
  void* (*recv_create_v3)(const RecvCreateV3*) = nullptr;
  void (*recv_destroy)(void*) = nullptr;
  int (*recv_capture_v2)(void*, VideoFrameV2*, AudioFrameV2*, void*, uint32_t) = nullptr;
  void (*recv_free_video_v2)(void*, const VideoFrameV2*) = nullptr;
  void* (*send_create)(const SendCreate*) = nullptr;
  void (*send_destroy)(void*) = nullptr;
  void (*send_send_video_v2)(void*, const VideoFrameV2*) = nullptr;
  void (*send_send_audio_v2)(void*, const AudioFrameV2*) = nullptr;
  int (*send_get_no_connections)(void*, uint32_t) = nullptr;
  bool ok() const { return h && initialize && find_create_v2 && recv_create_v3 && recv_capture_v2 && send_create && send_send_video_v2; }
  static Lib& get() { static Lib L; static std::once_flag f; std::call_once(f, [] { L.load(); }); return L; }
 private:
  void load() {
    wchar_t self[MAX_PATH] = {0}; HMODULE me = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&Lib::get, &me);
    GetModuleFileNameW(me, self, MAX_PATH);
    std::wstring dir(self); const size_t sl = dir.find_last_of(L"\\/"); if (sl != std::wstring::npos) dir.resize(sl + 1);
    std::vector<std::wstring> c = {dir + L"Processing.NDI.Lib.x64.dll"};
    for (const wchar_t* ev : {L"NDI_RUNTIME_DIR_V6", L"NDI_RUNTIME_DIR_V5"}) { wchar_t b[MAX_PATH]; const DWORD n = GetEnvironmentVariableW(ev, b, MAX_PATH); if (n && n < MAX_PATH) c.push_back(std::wstring(b) + L"\\Processing.NDI.Lib.x64.dll"); }
    c.push_back(L"Processing.NDI.Lib.x64.dll");
    for (auto& p : c) if ((h = LoadLibraryW(p.c_str()))) break;
    if (!h) { err = "нет библиотеки NDI (установите NDI Runtime с ndi.video)"; return; }
    auto f = [&](auto& fp, const char* nm) { fp = reinterpret_cast<std::remove_reference_t<decltype(fp)>>(GetProcAddress(h, nm)); };
    f(initialize, "NDIlib_initialize"); f(find_create_v2, "NDIlib_find_create_v2"); f(find_destroy, "NDIlib_find_destroy");
    f(find_get_current_sources, "NDIlib_find_get_current_sources"); f(find_wait_for_sources, "NDIlib_find_wait_for_sources");
    f(recv_create_v3, "NDIlib_recv_create_v3"); f(recv_destroy, "NDIlib_recv_destroy"); f(recv_capture_v2, "NDIlib_recv_capture_v2"); f(recv_free_video_v2, "NDIlib_recv_free_video_v2");
    f(send_create, "NDIlib_send_create"); f(send_destroy, "NDIlib_send_destroy"); f(send_send_video_v2, "NDIlib_send_send_video_v2"); f(send_send_audio_v2, "NDIlib_send_send_audio_v2");
    f(send_get_no_connections, "NDIlib_send_get_no_connections");
    if (!ok()) { err = "библиотека NDI не та (нужна NDI 5/6)"; return; }
    if (!initialize()) { err = "NDI не запустился (процессор без SSE4.2?)"; h = nullptr; }
  }
};

/** Поиск источников (один на программу). */
class Finder {
 public:
  std::vector<std::string> list(uint32_t waitMs = 0) {
    Lib& L = Lib::get(); if (!L.ok()) return {};
    std::lock_guard<std::mutex> l(m_);
    if (!f_) { FindCreate c = {true, nullptr, nullptr}; f_ = L.find_create_v2(&c); if (!f_) return {}; }
    if (waitMs && L.find_wait_for_sources) L.find_wait_for_sources(f_, waitMs);
    uint32_t n = 0; const Source* s = L.find_get_current_sources(f_, &n);
    std::vector<std::string> r; for (uint32_t i = 0; i < n; i++) if (s[i].p_ndi_name) { r.push_back(s[i].p_ndi_name); url_[s[i].p_ndi_name] = s[i].p_url_address ? s[i].p_url_address : ""; }
    return r;
  }
  /** Адрес источника по имени (из последнего поиска; ждёт до waitMs). */
  std::string url(const std::string& name, uint32_t waitMs) {
    for (uint32_t t = 0;; t += 250) { list(t ? 250 : 0); { std::lock_guard<std::mutex> l(m_); auto it = url_.find(name); if (it != url_.end()) return it->second; } if (t >= waitMs) return {}; }
  }
  static Finder& get() { static Finder F; return F; }
 private:
  std::mutex m_; void* f_ = nullptr; std::map<std::string, std::string> url_;
};

/** Приём: свой поток, самый свежий кадр (RGBA) — как живой вход. */
class Recv {
 public:
  std::atomic<bool> failed{false}; std::atomic<uint64_t> frames{0}; std::atomic<int> w{0}, h{0}, state{0}, lastType{-1}; std::string url;  // state: 1 — подключение создано
  std::string err, name;
  ~Recv() { close(); }
  bool open(const std::string& src) {
    close(); name = src; Lib& L = Lib::get(); if (!L.ok()) { err = L.err; failed = true; return false; }
    run_ = true; th_ = std::thread([this] { loop(); }); return true;
  }
  void close() { run_ = false; if (th_.joinable()) th_.join(); }
  std::shared_ptr<const VFrame> latest() { std::lock_guard<std::mutex> l(m_); return last_; }
 private:
  std::atomic<bool> run_{false}; std::thread th_; std::mutex m_; std::shared_ptr<const VFrame> last_;
  void loop() {
    Lib& L = Lib::get();
    void* rx = nullptr;
    while (run_) {
      if (!rx) {
        const std::string u = Finder::get().url(name, 3000);  // имя + адрес из поиска — так приём подключается надёжно
        RecvCreateV3 c = {}; c.source_to_connect_to.p_ndi_name = name.c_str(); c.source_to_connect_to.p_url_address = u.empty() ? nullptr : u.c_str(); c.color_format = 2 /*RGBX_RGBA*/; c.bandwidth = 100 /*highest*/; c.allow_video_fields = false; c.p_ndi_recv_name = "Медиасервер";
        rx = L.recv_create_v3(&c); url = u;
        if (!rx) { Sleep(500); continue; }
        state = 1;
      }
      VideoFrameV2 v = {};
      const int t = L.recv_capture_v2(rx, &v, nullptr, nullptr, 100); if (t) lastType = t;
      if (t == 1 && v.p_data && v.xres > 0 && v.yres > 0) {
        auto f = std::make_shared<VFrame>(); f->w = v.xres; f->h = v.yres; f->rgba = true; f->px.resize(size_t(v.xres) * v.yres * 4);
        const int st = v.line_stride_in_bytes > 0 ? v.line_stride_in_bytes : v.xres * 4;
        for (int y = 0; y < v.yres; y++) memcpy(f->px.data() + size_t(y) * v.xres * 4, v.p_data + size_t(y) * st, size_t(v.xres) * 4);
        if (v.FourCC == fourcc('R', 'G', 'B', 'X') || v.FourCC == fourcc('B', 'G', 'R', 'X')) for (size_t i = 3; i < f->px.size(); i += 4) f->px[i] = 255;
        if (v.FourCC == fourcc('B', 'G', 'R', 'A') || v.FourCC == fourcc('B', 'G', 'R', 'X')) for (size_t i = 0; i < f->px.size(); i += 4) std::swap(f->px[i], f->px[i + 2]);
        L.recv_free_video_v2(rx, &v);
        w = f->w; h = f->h; frames++;
        std::lock_guard<std::mutex> l(m_); last_ = f;
      } else if (t == 4) { L.recv_destroy(rx); rx = nullptr; }  // ошибка — переподключиться
    }
    if (rx) L.recv_destroy(rx);
  }
};

/** Отправка выхода: очередь (движок не ждёт), видео RGBA + звук микшера (float, по каналам). */
class Send {
 public:
  std::atomic<bool> on{false}; std::atomic<uint64_t> frames{0}, dropped{0};
  std::string err, name;
  ~Send() { stop(); }
  bool start(const std::string& nm, double fps) {
    stop(); Lib& L = Lib::get(); if (!L.ok()) { err = L.err; return false; }
    name = nm.empty() ? "Медиасервер" : nm; fpsN_ = int(fps * 1000 + 0.5); fpsD_ = 1000;
    SendCreate c = {name.c_str(), nullptr, false, false}; tx_ = L.send_create(&c);
    if (!tx_) { err = "NDI: отправка не создалась"; return false; }
    run_ = true; th_ = std::thread([this] { loop(); }); on = true; return true;
  }
  void stop() {
    on = false; { std::lock_guard<std::mutex> l(m_); run_ = false; } cv_.notify_all();
    if (th_.joinable()) th_.join();
    if (tx_) { Lib::get().send_destroy(tx_); tx_ = nullptr; }
  }
  int connections() { Lib& L = Lib::get(); return tx_ && L.send_get_no_connections ? L.send_get_no_connections(tx_, 0) : 0; }
  void video(const uint8_t* px, int W, int H) {
    if (!on) return; std::lock_guard<std::mutex> l(m_);
    if (vq_.size() >= 3) { dropped++; return; }
    Item it; it.w = W; it.h = H; it.px.assign(px, px + size_t(W) * H * 4); vq_.push_back(std::move(it)); cv_.notify_one();
  }
  void audio(const float* s, int n, int sr) {
    if (!on || n <= 0) return; std::lock_guard<std::mutex> l(m_);
    if (aq_.size() >= 32) return;
    Aud a; a.sr = sr; a.n = n; a.pl.resize(size_t(n) * 2); for (int i = 0; i < n; i++) { a.pl[i] = s[2 * i]; a.pl[n + i] = s[2 * i + 1]; } aq_.push_back(std::move(a)); cv_.notify_one();
  }
 private:
  struct Item { int w = 0, h = 0; std::vector<uint8_t> px; };
  struct Aud { int sr = 48000, n = 0; std::vector<float> pl; };
  void* tx_ = nullptr; int fpsN_ = 60000, fpsD_ = 1000;
  std::thread th_; bool run_ = false; std::mutex m_; std::condition_variable cv_; std::deque<Item> vq_; std::deque<Aud> aq_;
  void loop() {
    Lib& L = Lib::get();
    for (;;) {
      Item it; Aud a; bool hv = false, ha = false;
      { std::unique_lock<std::mutex> l(m_); cv_.wait(l, [&] { return !run_ || !vq_.empty() || !aq_.empty(); }); if (!run_) return;
        if (!aq_.empty()) { a = std::move(aq_.front()); aq_.pop_front(); ha = true; }
        if (!vq_.empty()) { it = std::move(vq_.front()); vq_.pop_front(); hv = true; } }
      if (ha && L.send_send_audio_v2) { AudioFrameV2 af = {}; af.sample_rate = a.sr; af.no_channels = 2; af.no_samples = a.n; af.timecode = kSynth; af.p_data = a.pl.data(); af.channel_stride_in_bytes = a.n * 4; L.send_send_audio_v2(tx_, &af); }
      if (hv) { VideoFrameV2 v = {}; v.xres = it.w; v.yres = it.h; v.FourCC = fourcc('R', 'G', 'B', 'A'); v.frame_rate_N = fpsN_; v.frame_rate_D = fpsD_; v.picture_aspect_ratio = float(it.w) / it.h; v.frame_format_type = 1; v.timecode = kSynth; v.p_data = it.px.data(); v.line_stride_in_bytes = it.w * 4; L.send_send_video_v2(tx_, &v); frames++; }
    }
  }
};
}  // namespace ndi
}  // namespace ms
