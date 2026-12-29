// Медиасервер — видео не DXV/HAP (H.264, HEVC, ProRes, VP9…) для движка C++ (Windows).
//  • распаковывает ffmpeg (он есть в установке): отдельный процесс, кадры по трубе — NV12 (BT.709, ТВ-диапазон),
//    у клипов с альфой — RGBA; частота кадров постоянная (как её знает программа), номер кадра = время × частота;
//  • свой поток читает кадры наперёд (немного), такт движка берёт кадр своего времени;
//  • перемотка, запуск, уход далеко вперёд — ffmpeg перезапускается с нужного кадра (-ss перед -i: с ближайшего ключевого, точно);
//  • по кругу — без шва: ffmpeg с -stream_loop -1, номер кадра идёт по кругу.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <chrono>
#include <vector>

namespace ms {

struct VFrame { std::vector<uint8_t> px; int w = 0, h = 0; bool rgba = false; };

class VDec {
 public:
  std::string err;
  int w = 0, h = 0, count = 1; double fps = 25; bool rgba = false, loop = true; std::string pre;  // pre — ключи до -i (декодер)
  std::atomic<uint64_t> restarts{0}, decoded{0};
  std::atomic<bool> failed{false};
  std::atomic<bool> rev{false};
  bool live = false; std::string liveIn;  // живой вход: ffmpeg с этими параметрами входа (-f dshow -i video=…), отдаём самый свежий кадр  // назад: кадры отрезками (≈1 с) до нужного, отдаём по убыванию  // ffmpeg не отдал ни кадра — движок отказывается от файла (программа покажет его старым путём)
  std::string error() { std::lock_guard<std::mutex> l(em_); return ferr_; }

  ~VDec() { close(); }
  bool open(const std::string& ffmpeg, const std::string& path, int w_, int h_, double fps_, int count_, bool alpha, bool loop_) {
    close();
    live = path.rfind("live:", 0) == 0; liveIn = live ? path.substr(5) : "";
    ff_ = ffmpeg; path_ = path; w = w_; h = h_; fps = fps_ > 1 ? fps_ : 25; count = std::max(1, count_); loop = loop_;
    rgba = alpha || (w & 1) || (h & 1);  // NV12 — только чётные размеры
    if (w <= 0 || h <= 0 || ff_.empty()) { err = "нет размера видео или ffmpeg"; return false; }
    stop_ = false;
    th_ = std::thread([this] { run(); });
    return true;
  }
  void close() {
    { std::lock_guard<std::mutex> l(m_); stop_ = true; }
    cv_.notify_all();
    { std::lock_guard<std::mutex> l(pm_); if (proc_) TerminateProcess(proc_, 0); }  // поток чтения проснётся: труба закрылась
    if (th_.joinable()) {
      // если чтение всё же висит (труба у чужого процесса) — прерываем его, ждём не вечно
      HANDLE th; { std::lock_guard<std::mutex> l(pm_); th = thH_; }
      while (th && WaitForSingleObject(th, 50) == WAIT_TIMEOUT) { CancelSynchronousIo(th); std::lock_guard<std::mutex> l(pm_); if (proc_) TerminateProcess(proc_, 0); }
      th_.join();
      std::lock_guard<std::mutex> l(pm_); if (thH_) { CloseHandle(thH_); thH_ = nullptr; }
    }
    killProc();
    std::lock_guard<std::mutex> l(m_);
    ready_.clear();
  }
  size_t frameBytes() const { return rgba ? size_t(w) * h * 4 : size_t(w) * h * 3 / 2; }

  /** Такт: нужен кадр i (идём вперёд). Возвращает кадр i или ближайший готовый перед ним (тогда late = true). */
  std::shared_ptr<const VFrame> get(int i, bool& late) {
    std::unique_lock<std::mutex> l(m_);
    want_ = i;
    late = false;
    if (live) { if (!failed && decoded == 0 && spawnT_.time_since_epoch().count() && std::chrono::steady_clock::now() - spawnT_ > std::chrono::seconds(8)) { l.unlock(); fail("живой вход не отдал кадров"); return nullptr; } return latest_; }
    if (rev) {  // назад: нужный кадр или ближайший уже показанный после него; прошедшее — долой; отрезки готовит поток
      if (!failed && revSpawned_ && decoded == dec0_ && std::chrono::steady_clock::now() - spawnT_ > std::chrono::seconds(6)) { l.unlock(); fail("ffmpeg не отдал ни одного кадра"); return nullptr; }
      if (failed) return nullptr;
      std::shared_ptr<const VFrame> r;
      auto it = ready_.find(i);
      if (it != ready_.end()) r = it->second;
      else { late = true; int best = -1, bd = 1 << 30; for (auto& kv : ready_) { const int d = dist(i, kv.first); if (d >= 0 && d < bd) { bd = d; best = kv.first; } } if (best >= 0) r = ready_[best]; }
      const int CH = chunk();
      for (auto x = ready_.begin(); x != ready_.end();) { const int d = dist(i, x->first); x = (d > 2 || d < -3 * CH) ? ready_.erase(x) : std::next(x); }
      cv_.notify_all();
      return r;
    }
    if (!failed && start_ >= 0 && decoded == dec0_ && std::chrono::steady_clock::now() - spawnT_ > std::chrono::seconds(6)) { l.unlock(); fail("ffmpeg не отдал ни одного кадра"); return nullptr; }
    if (failed) return nullptr;
    // кадр далеко от того, что распаковывается (перемотка, начало) — перезапуск с него
    const int ahead = dist(pos_, i);
    // распаковка идёт наперёд (до 6 кадров) — это не перемотка; перезапуск — если нужный кадр уже позади и его нет, или далеко впереди
    if (start_ < 0 || (ahead < -8 && !ready_.count(i)) || ahead > int(fps * 2)) {
      if (restartAt_ < 0 || restartAt_ != i) restartAt_ = i;
      cv_.notify_all();
    }
    {  // настоящие перезапуски ffmpeg за 8 с: распаковка всё время отстаёт — лучше отдать клип старому пути, чем дёргать
      const uint64_t rc = restarts; const auto now = std::chrono::steady_clock::now();
      if (rc != rsSeen_) { rsSeen_ = rc; rs_.push_back(now); }
      while (!rs_.empty() && now - rs_.front() > std::chrono::seconds(8)) rs_.erase(rs_.begin());
      if (rs_.size() > 8) { l.unlock(); char b[96]; snprintf(b, sizeof b, "ffmpeg не успевает распаковывать %dx%d %.0f к/с", w, h, fps); fail(b); return nullptr; }
    }
    auto it = ready_.find(i);
    std::shared_ptr<const VFrame> r;
    if (it != ready_.end()) r = it->second;
    else {
      late = true;
      // последний готовый кадр не позже i (по кругу)
      int best = -1, bd = 1 << 30;
      for (auto& kv : ready_) { const int d = dist(kv.first, i); if (d >= 0 && d < bd) { bd = d; best = kv.first; } }
      if (best >= 0) r = ready_[best];
    }
    // старые кадры — долой (кроме показанного)
    for (auto x = ready_.begin(); x != ready_.end();) { const int d = dist(x->first, i); x = (d > 0 || d < -32) ? ready_.erase(x) : std::next(x); }
    cv_.notify_all();
    return r;
  }

 private:
  std::string ff_, path_;
  std::thread th_;
  HANDLE thH_ = nullptr;  // ручка потока чтения — прервать зависшее чтение
  std::mutex m_;
  std::condition_variable cv_;
  bool stop_ = false;
  int want_ = 0, start_ = -1, pos_ = 0, restartAt_ = -1;  // pos_ — номер следующего кадра из трубы
  std::map<int, std::shared_ptr<const VFrame>> ready_;
  HANDLE proc_ = nullptr, rd_ = nullptr;
  std::mutex pm_, em_;
  std::string ferr_, log_;
  std::vector<std::chrono::steady_clock::time_point> rs_;
  uint64_t rsSeen_ = 0;
  std::chrono::steady_clock::time_point spawnT_;
  uint64_t dec0_ = 0;
  void fail(const std::string& why) {
    std::string tail;
    if (!log_.empty()) {  // что написал ffmpeg
      FILE* f = _wfopen(wide(log_).c_str(), L"rb");
      if (f) { char b[2048]; size_t n = fread(b, 1, sizeof b - 1, f); fclose(f); tail.assign(b, n); }
    }
    while (!tail.empty() && (tail.back() == '\n' || tail.back() == '\r')) tail.pop_back();
    { std::lock_guard<std::mutex> l(em_); ferr_ = why + (tail.empty() ? "" : ": " + tail.substr(tail.size() > 300 ? tail.size() - 300 : 0)); }
    failed = true;
  }

  int wrap(int i) const { return loop ? ((i % count) + count) % count : std::max(0, std::min(count - 1, i)); }
  /** На сколько кадров a раньше b (по кругу — кратчайшее вперёд/назад). */
  int dist(int a, int b) const {
    int d = b - a;
    if (loop && count > 1) { d %= count; if (d > count / 2) d -= count; if (d < -count / 2) d += count; }
    return d;
  }
  void killProc() {
    std::lock_guard<std::mutex> l(pm_);
    if (proc_) { TerminateProcess(proc_, 0); WaitForSingleObject(proc_, 2000); CloseHandle(proc_); proc_ = nullptr; }
    if (rd_) { CloseHandle(rd_); rd_ = nullptr; }
  }
  static std::wstring wide(const std::string& s) {
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], int(w.size()));
    if (!w.empty() && w.back() == L'\0') w.pop_back();
    return w;
  }
  bool spawn(int from, int nFrames = 0) {
    killProc();
    char ss[64]; snprintf(ss, sizeof ss, "%.6f", from / fps);
    char rr[32]; snprintf(rr, sizeof rr, "%.6f", fps);
    std::wstring cmd = L"\"" + wide(ff_) + L"\" -hide_banner -loglevel error -nostdin -hwaccel auto ";
    if (live) cmd += wide(liveIn) + L" -an -sn -dn ";
    else {
    if (loop && !nFrames) cmd += L"-stream_loop -1 ";
    cmd += L"-ss " + wide(ss) + L" " + wide(pre) + L"-i \"" + wide(path_) + L"\" -an -sn -dn -map 0:V:0? -fps_mode cfr -r " + wide(rr) + L" ";
    }
    // размер — ровно тот, что ждёт движок (видео с неквадратным пикселем, поворот с телефона и т.п. не сдвинут кадр)
    // живой вход — вписать с обрезкой (как камера в программе); файл — ровно в размер
    char sc[96], cr[48] = ""; snprintf(sc, sizeof sc, live ? "scale=%d:%d:force_original_aspect_ratio=increase" : "scale=%d:%d", w, h); if (live) snprintf(cr, sizeof cr, ",crop=%d:%d", w, h);
    cmd += rgba ? L"-vf " + wide(sc) + wide(cr) + L",format=rgba -pix_fmt rgba " : L"-vf " + wide(sc) + L":out_color_matrix=bt709:out_range=tv" + wide(cr) + L",format=nv12 -pix_fmt nv12 ";
    if (nFrames > 0) cmd += L"-frames:v " + std::to_wstring(nFrames) + L" ";
    cmd += L"-f rawvideo pipe:1";
    SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE};
    HANDLE r = nullptr, w = nullptr;
    if (!CreatePipe(&r, &w, &sa, 1 << 22)) { err = "труба"; return false; }
    SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0);
    // вывод ffmpeg об ошибках — во временный файл (если кадров не будет — причину покажем)
    if (log_.empty()) { wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH, tp); char nm[64]; snprintf(nm, sizeof nm, "ms-vdec-%lu-%p.log", GetCurrentProcessId(), (void*)this);
      std::wstring w2 = std::wstring(tp) + wide(nm); int n2 = WideCharToMultiByte(CP_UTF8, 0, w2.c_str(), -1, nullptr, 0, nullptr, nullptr); log_.resize(n2); WideCharToMultiByte(CP_UTF8, 0, w2.c_str(), -1, &log_[0], n2, nullptr, nullptr); if (!log_.empty() && log_.back() == '\0') log_.pop_back(); }
    HANDLE nul = CreateFileW(wide(log_).c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, nullptr);
    // ffmpeg получает ТОЛЬКО свои ручки: иначе он унаследует трубы соседних ffmpeg, и их чтение никогда не увидит конца (программа зависает)
    STARTUPINFOEXW si = {}; si.StartupInfo.cb = sizeof si; si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdOutput = w; si.StartupInfo.hStdError = nul != INVALID_HANDLE_VALUE ? nul : nullptr; si.StartupInfo.hStdInput = nullptr;
    HANDLE inh[2] = {w, si.StartupInfo.hStdError}; const int nInh = si.StartupInfo.hStdError ? 2 : 1;
    SIZE_T asz = 0; InitializeProcThreadAttributeList(nullptr, 1, 0, &asz);
    std::vector<uint8_t> ab(asz); si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(ab.data());
    bool attr = InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &asz) && UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inh, nInh * sizeof(HANDLE), nullptr, nullptr);
    PROCESS_INFORMATION pi = {};
    std::vector<wchar_t> buf(cmd.begin(), cmd.end()); buf.push_back(0);
    BOOL ok;
    { static std::mutex spawnM; std::lock_guard<std::mutex> sl(spawnM);  // на всякий случай: трубы и запуск — по одному
      ok = CreateProcessW(nullptr, buf.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | (attr ? EXTENDED_STARTUPINFO_PRESENT : 0), nullptr, nullptr, attr ? &si.StartupInfo : &si.StartupInfo, &pi); }
    if (attr) DeleteProcThreadAttributeList(si.lpAttributeList);
    CloseHandle(w); if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    if (!ok) { CloseHandle(r); err = "ffmpeg не запустился"; fail("ffmpeg не запустился (" + ff_ + ")"); return false; }
    { std::lock_guard<std::mutex> l(m_); spawnT_ = std::chrono::steady_clock::now(); }
    CloseHandle(pi.hThread);
    std::lock_guard<std::mutex> l(pm_);
    proc_ = pi.hProcess; rd_ = r;
    restarts++;
    return true;
  }
  bool readAll(uint8_t* p, size_t n) {
    HANDLE r; { std::lock_guard<std::mutex> l(pm_); r = rd_; }
    while (n) { DWORD got = 0; if (!r || !ReadFile(r, p, DWORD(std::min<size_t>(n, 1 << 20)), &got, nullptr) || !got) return false; p += got; n -= got; }
    return true;
  }
  int chunk() const { return std::max(8, int(fps * 1.0 + 0.5)); }
  bool revSpawned_ = false;
  /** Назад: какой отрезок нужен (кончается на кадре end) — или −1, если наперёд всё есть. */
  int revNeed() {
    const int CH = chunk(); int j = want_, n = 0;
    while (n < 3 * CH && ready_.count(wrap(j))) { j--; n++; if (!loop && j < 0) return -1; }
    if (n >= CH * 3 / 2) return -1;
    if (!loop && j < 0) return -1;
    return wrap(j);
  }
  /** Один отрезок назад: ffmpeg с (end−CH+1) на CH кадров → в кэш. false — стоп. */
  bool revStep() {
    int end, from, n;
    { std::unique_lock<std::mutex> l(m_);
      cv_.wait_for(l, std::chrono::milliseconds(200), [&] { return stop_ || !rev || revNeed() >= 0; });
      if (stop_) return false;
      if (!rev) { restartAt_ = want_; return true; }  // снова вперёд — прямой ход с нужного кадра
      end = revNeed(); if (end < 0) return true;
      const int CH = chunk(); from = end - CH + 1; if (from < 0) from = loop ? 0 : 0; n = end - from + 1;
      if (loop && end - CH + 1 < 0) { from = 0; n = end + 1; }
      start_ = from; pos_ = from; spawnT_ = std::chrono::steady_clock::now(); dec0_ = decoded; revSpawned_ = true; }
    if (!spawn(from, n)) return true;
    for (int k = 0; k < n; k++) {
      { std::lock_guard<std::mutex> l(m_); if (stop_ || !rev) break; }
      auto f = std::make_shared<VFrame>(); f->w = w; f->h = h; f->rgba = rgba; f->px.resize(frameBytes());
      if (!readAll(f->px.data(), f->px.size())) break;
      decoded++;
      std::lock_guard<std::mutex> l(m_); ready_[wrap(from + k)] = f;
    }
    killProc();
    // по кругу через начало: следующий отрезок — с конца файла
    return true;
  }
  std::shared_ptr<const VFrame> latest_;
  void runLive() {
    int bad = 0;
    for (;;) {
      { std::lock_guard<std::mutex> l(m_); if (stop_) return; spawnT_ = std::chrono::steady_clock::now(); }
      if (!spawn(0)) { std::unique_lock<std::mutex> l(m_); cv_.wait_for(l, std::chrono::seconds(2), [&] { return stop_; }); if (stop_) return; continue; }
      for (;;) {
        { std::lock_guard<std::mutex> l(m_); if (stop_) break; }
        auto f = std::make_shared<VFrame>(); f->w = w; f->h = h; f->rgba = rgba; f->px.resize(frameBytes());
        if (!readAll(f->px.data(), f->px.size())) break;
        decoded++; std::lock_guard<std::mutex> l(m_); latest_ = f;
      }
      killProc();
      if (decoded == 0 && ++bad >= 3) { fail("живой вход не открылся"); return; }
      std::unique_lock<std::mutex> l(m_); if (stop_) return; cv_.wait_for(l, std::chrono::seconds(1), [&] { return stop_; }); if (stop_) return;  // вход пропал — пробуем снова
    }
  }
  void run() {
    { HANDLE h = nullptr; DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &h, SYNCHRONIZE | THREAD_TERMINATE | 0x0001 /*THREAD_TERMINATE для CancelSynchronousIo*/, FALSE, 0); std::lock_guard<std::mutex> l(pm_); thH_ = h; }
    if (live) { runLive(); return; }
    for (;;) {
      if (rev) { if (!revStep()) return; continue; }
      int from;
      {
        std::unique_lock<std::mutex> l(m_);
        cv_.wait(l, [&] { return stop_ || restartAt_ >= 0 || rev; });
        if (stop_) return;
        if (rev) continue;
        from = wrap(restartAt_); restartAt_ = -1;
        start_ = from; pos_ = from;
        spawnT_ = std::chrono::steady_clock::now(); dec0_ = decoded;  // отсчёт «3 с без кадров» — с этого запуска
        ready_.clear();
      }
      if (!spawn(from)) { std::lock_guard<std::mutex> l(m_); start_ = -1; continue; }
      for (;;) {
        {  // не уходим вперёд дальше нужного (немного наперёд) и слушаем перезапуск
          std::unique_lock<std::mutex> l(m_);
          cv_.wait(l, [&] { return stop_ || restartAt_ >= 0 || rev || dist(want_, pos_) < 6; });
          if (stop_ || restartAt_ >= 0 || rev) break;
        }
        auto f = std::make_shared<VFrame>();
        f->w = w; f->h = h; f->rgba = rgba; f->px.resize(frameBytes());
        if (!readAll(f->px.data(), f->px.size())) {  // конец файла (без круга) или ffmpeg закрылся
          if (decoded == dec0_) { bool st; { std::lock_guard<std::mutex> l(m_); st = stop_ || restartAt_ >= 0; } if (!st) { fail("ffmpeg закрылся, не отдав кадров"); break; } }
          std::unique_lock<std::mutex> l(m_);
          if (!loop) cv_.wait(l, [&] { return stop_ || restartAt_ >= 0; });  // последний кадр остаётся
          else restartAt_ = pos_;
          break;
        }
        decoded++;
        std::lock_guard<std::mutex> l(m_);
        ready_[pos_] = f;
        pos_ = wrap(pos_ + 1);
      }
      killProc();
    }
  }
};

}  // namespace ms
