#pragma once
// Запись выхода движка: кадры композиции (RGBA) → ffmpeg по трубе (свой поток, очередь — движок не ждёт),
// звук из микшера → WAV рядом; при остановке — звук в файл с поправкой на точное время начала.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace ms {

class Recorder {
 public:
  std::atomic<bool> on{false};
  std::atomic<uint64_t> frames{0}, dropped{0};
  std::string path, err;

  ~Recorder() { stop(); }
  /** codec: h264 | prores | hap. Файл path (расширение задаёт программа: .mp4 / .mov). */
  bool start(const std::string& ff, const std::string& out, const std::string& codec, int W, int H, double fps) {
    stop(); err.clear(); path = out; ff_ = ff; W_ = W; H_ = H; fps_ = fps > 1 ? fps : 60; frames = 0; dropped = 0; tV0_ = -1; tA0_ = -1; aN_ = 0; codec_ = codec;
    tmpV_ = out + ".part" + ext(out); tmpA_ = out + ".part.wav";
    char sz[32], rr[32]; snprintf(sz, sizeof sz, "%dx%d", W, H); snprintf(rr, sizeof rr, "%.6f", fps_);
    std::wstring a = L"\"" + w(ff) + L"\" -hide_banner -loglevel error -y -f rawvideo -pix_fmt rgba -s " + w(sz) + L" -r " + w(rr) + L" -i pipe:0 ";
    if (codec == "prores") a += L"-c:v prores_ks -profile:v 2 -pix_fmt yuv422p10le ";
    else if (codec == "hap") a += L"-c:v hap -format hap_q ";
    else a += L"-c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p ";
    a += L"\"" + w(tmpV_) + L"\"";
    if (!spawn(a, true)) { err = "ffmpeg записи не запустился"; return false; }
    run_ = true; th_ = std::thread([this] { writer(); });
    on = true; return true;
  }
  /** Кадр движка (RGBA W×H) в момент t (часы движка). Очередь полна — кадр пропускаем (движок не ждёт диск). */
  void frame(const uint8_t* px, int W, int H, double t) {
    if (!on || W != W_ || H != H_) return;
    std::lock_guard<std::mutex> l(m_);
    if (q_.size() >= 12) { dropped++; return; }
    if (tV0_ < 0) tV0_ = t;
    q_.emplace_back(px, px + size_t(W) * H * 4); frames++;
    cv_.notify_one();
  }
  /** Звук микшера (стерео float) — первый сэмпл звучит в t0. */
  void audio(const float* s, int n, int sr, double t0) {
    if (!on) return;
    std::lock_guard<std::mutex> l(am_);
    if (!wav_) { wav_ = _wfopen(w(tmpA_).c_str(), L"wb"); if (!wav_) return; sr_ = sr; uint8_t hdr[44] = {0}; fwrite(hdr, 1, 44, wav_); tA0_ = t0; }
    std::vector<int16_t> b(size_t(n) * 2); for (int i = 0; i < n * 2; i++) { float v = s[i] < -1 ? -1 : s[i] > 1 ? 1 : s[i]; b[i] = int16_t(v * 32767); }
    fwrite(b.data(), 2, b.size(), wav_); aN_ += n;
  }
  /** Остановить: дописать, свести звук. Возвращает путь файла (или пусто и err). */
  std::string stop() {
    if (!on && !th_.joinable()) return {};
    on = false;
    { std::lock_guard<std::mutex> l(m_); run_ = false; } cv_.notify_all();
    if (th_.joinable()) th_.join();
    if (wr_) { CloseHandle(wr_); wr_ = nullptr; }
    if (proc_) { WaitForSingleObject(proc_, 30000); CloseHandle(proc_); proc_ = nullptr; }
    double tA0; uint64_t aN; int sr;
    { std::lock_guard<std::mutex> l(am_); tA0 = tA0_; aN = aN_; sr = sr_; if (wav_) { finishWav(); fclose(wav_); wav_ = nullptr; } }
    if (frames == 0) { DeleteFileW(w(tmpV_).c_str()); DeleteFileW(w(tmpA_).c_str()); err = "нет кадров"; return {}; }
    if (aN > 0 && tV0_ >= 0) {  // звук в файл: сдвиг = начало звука − начало картинки
      char off[32]; snprintf(off, sizeof off, "%.4f", tA0 - tV0_);
      const bool mov = codec_ != "h264";
      std::wstring a = L"\"" + w(ff_) + L"\" -hide_banner -loglevel error -y -i \"" + w(tmpV_) + L"\" -itsoffset " + w(off) + L" -i \"" + w(tmpA_) + L"\" -map 0:v -map 1:a -c:v copy " + (mov ? L"-c:a pcm_s16le " : L"-c:a aac -b:a 320k ") + L"-shortest \"" + w(path) + L"\"";
      if (spawn(a, false)) { WaitForSingleObject(proc_, 600000); DWORD code = 1; GetExitCodeProcess(proc_, &code); CloseHandle(proc_); proc_ = nullptr; if (code == 0) { DeleteFileW(w(tmpV_).c_str()); DeleteFileW(w(tmpA_).c_str()); return path; } }
      err = "звук не свёлся — файл без звука";
    }
    DeleteFileW(w(path).c_str());
    if (!MoveFileW(w(tmpV_).c_str(), w(path).c_str())) { err = "не удалось сохранить файл"; return {}; }
    DeleteFileW(w(tmpA_).c_str());
    return path;
  }

 private:
  std::string ff_, tmpV_, tmpA_, codec_; int W_ = 0, H_ = 0, sr_ = 48000; double fps_ = 60, tV0_ = -1, tA0_ = -1; uint64_t aN_ = 0;
  HANDLE proc_ = nullptr, wr_ = nullptr; std::thread th_; bool run_ = false;
  std::mutex m_, am_; std::condition_variable cv_; std::deque<std::vector<uint8_t>> q_; FILE* wav_ = nullptr;
  static std::string ext(const std::string& p) { const size_t d = p.find_last_of('.'); return d == std::string::npos ? "" : p.substr(d); }
  static std::wstring w(const std::string& s) { std::wstring r(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0), L'\0'); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &r[0], int(r.size())); if (!r.empty() && r.back() == 0) r.pop_back(); return r; }
  void finishWav() {
    const uint32_t data = uint32_t(aN_ * 4); uint8_t h[44];
    memcpy(h, "RIFF", 4); uint32_t v = 36 + data; memcpy(h + 4, &v, 4); memcpy(h + 8, "WAVEfmt ", 8); v = 16; memcpy(h + 16, &v, 4);
    uint16_t s = 1; memcpy(h + 20, &s, 2); s = 2; memcpy(h + 22, &s, 2); v = uint32_t(sr_); memcpy(h + 24, &v, 4); v = uint32_t(sr_) * 4; memcpy(h + 28, &v, 4); s = 4; memcpy(h + 32, &s, 2); s = 16; memcpy(h + 34, &s, 2);
    memcpy(h + 36, "data", 4); memcpy(h + 40, &data, 4); fseek(wav_, 0, SEEK_SET); fwrite(h, 1, 44, wav_);
  }
  bool spawn(const std::wstring& cmd, bool pipeIn) {
    SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE};
    HANDLE rd = nullptr, wr = nullptr;
    if (pipeIn) { if (!CreatePipe(&rd, &wr, &sa, 1 << 23)) return false; SetHandleInformation(wr, HANDLE_FLAG_INHERIT, 0); }
    STARTUPINFOEXW si = {}; si.StartupInfo.cb = sizeof si; si.StartupInfo.dwFlags = STARTF_USESTDHANDLES; si.StartupInfo.hStdInput = rd;
    HANDLE inh[1] = {rd}; SIZE_T asz = 0; InitializeProcThreadAttributeList(nullptr, 1, 0, &asz); std::vector<uint8_t> ab(asz);
    si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(ab.data());
    const bool attr = InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &asz) && (!rd || UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inh, sizeof(HANDLE), nullptr, nullptr));
    PROCESS_INFORMATION pi = {}; std::vector<wchar_t> b(cmd.begin(), cmd.end()); b.push_back(0);
    const BOOL ok = CreateProcessW(nullptr, b.data(), nullptr, nullptr, rd ? TRUE : FALSE, CREATE_NO_WINDOW | (attr && rd ? EXTENDED_STARTUPINFO_PRESENT : 0), nullptr, nullptr, &si.StartupInfo, &pi);
    if (attr) DeleteProcThreadAttributeList(si.lpAttributeList);
    if (rd) CloseHandle(rd);
    if (!ok) { if (wr) CloseHandle(wr); return false; }
    CloseHandle(pi.hThread); proc_ = pi.hProcess; if (pipeIn) wr_ = wr;
    return true;
  }
  void writer() {
    for (;;) {
      std::vector<uint8_t> f;
      { std::unique_lock<std::mutex> l(m_); cv_.wait(l, [&] { return !run_ || !q_.empty(); }); if (q_.empty()) { if (!run_) return; continue; } f.swap(q_.front()); q_.pop_front(); }
      const uint8_t* p = f.data(); size_t n = f.size();
      while (n) { DWORD put = 0; if (!WriteFile(wr_, p, DWORD(std::min<size_t>(n, 1 << 22)), &put, nullptr) || !put) { err = "ffmpeg записи закрылся"; std::lock_guard<std::mutex> l(m_); run_ = false; return; } p += put; n -= put; }
    }
  }
};

}  // namespace ms
