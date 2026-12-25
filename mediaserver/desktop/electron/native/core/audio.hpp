#pragma once
// Звук движка: клипы звучат по часам своих слоёв (как картинка), сведение в C++, вывод через WASAPI.
// Источник — WAV 16 бит, который программа готовит для каждого клипа со звуком (audioWavFor).
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <mmreg.h>
#include <propsys.h>
#endif

namespace ms {

/** Часы слоя для звука: то же время, по которому движок выбирает кадр. */
struct LayerClock { double pos0 = 0, t0 = 0, rate = 1; bool play = true, armed = true; int loop = 0; double dur = 0; };

struct Wav {
  std::vector<int16_t> s;  // чередование каналов
  int ch = 2, sr = 48000;
  size_t frames() const { return ch > 0 ? s.size() / ch : 0; }
  bool load(const std::string& path, std::string& err) {
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &w[0], n);
    FILE* f = _wfopen(w.c_str(), L"rb");
#else
    FILE* f = fopen(path.c_str(), "rb");
#endif
    if (!f) { err = "нет файла звука"; return false; }
    auto rd = [&](void* p, size_t k) { return fread(p, 1, k, f) == k; };
    char id[4]; uint32_t sz = 0; char wave[4];
    if (!rd(id, 4) || memcmp(id, "RIFF", 4) || !rd(&sz, 4) || !rd(wave, 4) || memcmp(wave, "WAVE", 4)) { fclose(f); err = "не WAV"; return false; }
    int bits = 0, fmt = 0; bool haveFmt = false;
    while (rd(id, 4) && rd(&sz, 4)) {
      if (!memcmp(id, "fmt ", 4)) {
        std::vector<uint8_t> b(sz); if (!rd(b.data(), sz)) break;
        fmt = b[0] | b[1] << 8; ch = b[2] | b[3] << 8; sr = int(b[4] | b[5] << 8 | b[6] << 16 | uint32_t(b[7]) << 24); bits = b[14] | b[15] << 8;
        if (fmt == 0xFFFE && sz >= 26) fmt = b[24] | b[25] << 8;
        haveFmt = true; if (sz & 1) fgetc(f);
      } else if (!memcmp(id, "data", 4)) {
        if (!haveFmt || fmt != 1 || bits != 16 || ch < 1 || ch > 8 || sr < 8000) { fclose(f); err = "WAV не 16 бит PCM"; return false; }
        if (sz == 0xFFFFFFFFu || sz == 0) { long cur = ftell(f); fseek(f, 0, SEEK_END); sz = uint32_t(ftell(f) - cur); fseek(f, cur, SEEK_SET); }
        if (sz > 900u * 1024 * 1024) { fclose(f); err = "звук слишком длинный"; return false; }
        s.resize(sz / 2); const size_t got = fread(s.data(), 2, s.size(), f); s.resize(got - got % ch); fclose(f); return !s.empty();
      } else { if (fseek(f, long(sz + (sz & 1)), SEEK_CUR)) break; }
    }
    fclose(f); err = "в WAV нет звука"; return false;
  }
};

class AudioMix {
 public:
  struct In { int id = 0; std::string path; float vol = 1; int fadeDir = 0; double fadeT0 = 0, fadeDur = 0; };
  std::function<bool(int, LayerClock&)> clockOf;  // часы слоя движка

  void set(const std::vector<In>& list) {
    std::lock_guard<std::mutex> l(m_);
    std::map<int, Track> next;
    for (const auto& x : list) {
      auto it = tr_.find(x.id);
      Track t;
      if (it != tr_.end() && it->second.path == x.path) t = it->second;
      else { t.path = x.path; t.wav = std::make_shared<Slot>(); auto sl = t.wav; std::string p = x.path;
        std::thread([sl, p] { auto w = std::make_shared<Wav>(); std::string e; if (w->load(p, e)) { std::lock_guard<std::mutex> g(sl->m); sl->w = w; } else { std::lock_guard<std::mutex> g(sl->m); sl->err = e; } sl->done = true; }).detach(); }
      t.vol = x.vol; t.fadeDir = x.fadeDir; t.fadeT0 = x.fadeT0; t.fadeDur = x.fadeDur; t.gone = false;
      next[x.id] = t;
    }
    for (auto& kv : tr_) if (!next.count(kv.first) && kv.second.cur > 1e-4f) { Track t = kv.second; t.gone = true; next[kv.first] = t; }  // ушедший — мягко гасим
    tr_.swap(next);
  }

  /** Свести n кадров стерео (float, чередование) с частотой sr; первый кадр звучит в момент t0 по часам движка. */
  void mix(float* out, int n, int sr, double t0) {
    memset(out, 0, sizeof(float) * 2 * n);
    std::lock_guard<std::mutex> l(m_);
    float pkL = 0, pkR = 0;
    std::map<int, std::pair<float, float>> lv;
    for (auto it = tr_.begin(); it != tr_.end();) {
      Track& T = it->second;
      std::shared_ptr<Wav> w; { std::lock_guard<std::mutex> g(T.wav->m); w = T.wav->w; }
      float target = T.gone ? 0.f : T.vol * fadeK(T, t0 + n / double(sr));
      if (!w) { T.cur = target; ++it; continue; }
      LayerClock c;
      const bool hc = clockOf && clockOf(it->first, c);
      const float v0 = T.cur, v1 = target; T.cur = target;
      float tl = 0, trr = 0;
      if (hc && c.play && c.armed && (v0 > 1e-5f || v1 > 1e-5f)) {
        const double dur = c.dur > 0 ? c.dur : w->frames() / double(w->sr);
        const int ch = w->ch; const size_t nf = w->frames(); const int16_t* S = w->s.data();
        const double dp = c.rate / sr;
        double p = c.pos0 + (t0 - c.t0) * c.rate;
        for (int i = 0; i < n; i++, p += dp) {
          double q = p; bool mute = false;
          if (dur > 0) {
            if (c.loop == 0) { q = std::fmod(q, dur); if (q < 0) q += dur; }
            else if (c.loop == 2) { const double per = 2 * dur; double r = std::fmod(q, per); if (r < 0) r += per; q = r < dur ? r : per - r; }
            else if (q < 0 || q >= dur) mute = true;
          }
          if (mute) continue;
          const double fi = q * w->sr; if (fi < 0) continue;
          const size_t i0 = size_t(fi); if (i0 + 1 >= nf) continue;
          const float fr = float(fi - double(i0));
          const int16_t* a = S + i0 * ch; const int16_t* b = a + ch;
          float L = (a[0] + (b[0] - a[0]) * fr) / 32768.f, R = ch > 1 ? (a[1] + (b[1] - a[1]) * fr) / 32768.f : L;
          const float g = v0 + (v1 - v0) * (float(i) / n);
          L *= g; R *= g; out[2 * i] += L; out[2 * i + 1] += R;
          tl = std::max(tl, std::fabs(L)); trr = std::max(trr, std::fabs(R));
        }
      }
      lv[it->first] = {tl, trr};
      if (T.gone && T.cur <= 1e-4f) it = tr_.erase(it); else ++it;
    }
    // полосы для FFT-анимации: бас < 250 Гц, середина 250–4000, верх > 4000 (простые фильтры на сумме)
    const float aL = 1 - std::exp(-2 * 3.14159265f * 250.f / sr), aH = 1 - std::exp(-2 * 3.14159265f * 4000.f / sr);
    double eLo = 0, eMid = 0, eHi = 0, eAll = 0;
    for (int i = 0; i < n; i++) {
      float& L = out[2 * i]; float& R = out[2 * i + 1];
      L = std::max(-1.f, std::min(1.f, L)); R = std::max(-1.f, std::min(1.f, R));
      pkL = std::max(pkL, std::fabs(L)); pkR = std::max(pkR, std::fabs(R));
      const float x = 0.5f * (L + R);
      lp1_ += aL * (x - lp1_); lp2_ += aH * (x - lp2_);
      eLo += lp1_ * lp1_; eMid += (lp2_ - lp1_) * (lp2_ - lp1_); eHi += (x - lp2_) * (x - lp2_); eAll += x * x;
    }
    std::lock_guard<std::mutex> g(lm_);
    auto sm = [](float o, float v) { return v > o ? v : o * 0.86f + v * 0.14f; };
    mL_ = sm(mL_, pkL); mR_ = sm(mR_, pkR);
    for (auto& kv : lv) { auto& d = lay_[kv.first]; d.first = sm(d.first, kv.second.first); d.second = sm(d.second, kv.second.second); }
    for (auto it = lay_.begin(); it != lay_.end();) it = lv.count(it->first) ? std::next(it) : lay_.erase(it);
    const double k = n > 0 ? 1.0 / n : 0;
    auto band = [&](float o, double e, float gain) { const float v = std::min(1.f, float(std::sqrt(e * k)) * gain); return sm(o, v); };
    fLo_ = band(fLo_, eLo, 3.f); fMid_ = band(fMid_, eMid, 4.f); fHi_ = band(fHi_, eHi, 6.f); fAll_ = band(fAll_, eAll, 3.f);
  }
  void levels(float& l, float& r, std::map<int, std::pair<float, float>>& lay, float f[4]) {
    std::lock_guard<std::mutex> g(lm_); l = mL_; r = mR_; lay = lay_; f[0] = fLo_; f[1] = fMid_; f[2] = fHi_; f[3] = fAll_;
  }
  bool has() { std::lock_guard<std::mutex> l(m_); return !tr_.empty(); }
  std::string errors() { std::lock_guard<std::mutex> l(m_); std::string e; for (auto& kv : tr_) { std::lock_guard<std::mutex> g(kv.second.wav->m); if (!kv.second.wav->err.empty()) e += kv.second.wav->err + "; "; } return e; }

 private:
  struct Slot { std::mutex m; std::shared_ptr<Wav> w; std::string err; std::atomic<bool> done{false}; };
  struct Track { std::string path; std::shared_ptr<Slot> wav; float vol = 1, cur = 0; int fadeDir = 0; double fadeT0 = 0, fadeDur = 0; bool gone = false; };
  static float fadeK(const Track& t, double tt) { if (!t.fadeDir || t.fadeDur <= 0) return 1; double k = (tt - t.fadeT0) / t.fadeDur; k = k < 0 ? 0 : k > 1 ? 1 : k; return float(t.fadeDir > 0 ? k : 1 - k); }
  std::mutex m_, lm_;
  std::map<int, Track> tr_;
  float mL_ = 0, mR_ = 0, fLo_ = 0, fMid_ = 0, fHi_ = 0, fAll_ = 0, lp1_ = 0, lp2_ = 0;
  std::map<int, std::pair<float, float>> lay_;
};

#ifdef _WIN32
namespace audk {  // свои копии системных идентификаторов — без лишних библиотек при сборке
static const GUID kFloat = {0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
static const PROPERTYKEY kName = {{0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14};
}
/** Вывод WASAPI (общий режим, по событию): тянет кадры из микшера; время звучания = сейчас + заполнение буфера + задержка устройства. */
class AudioOut {
 public:
  std::function<void(float*, int, int, double)> fill;  // (кадры, n, частота, время звучания первого)
  std::function<double()> now;
  std::string err, dev; std::atomic<int> rate{0}; std::atomic<double> latMs{0};
  ~AudioOut() { stop(); }
  static std::vector<std::pair<std::string, std::string>> devices() {
    std::vector<std::pair<std::string, std::string>> r;
    HRESULT hc = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) && en) {
      IMMDeviceCollection* col = nullptr;
      if (SUCCEEDED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &col)) && col) {
        UINT n = 0; col->GetCount(&n);
        for (UINT i = 0; i < n; i++) { IMMDevice* d = nullptr; if (FAILED(col->Item(i, &d)) || !d) continue; r.push_back({u8(idOf(d)), u8(nameOf(d))}); d->Release(); }
        col->Release();
      }
      en->Release();
    }
    if (SUCCEEDED(hc)) CoUninitialize();
    return r;
  }
  bool start(const std::string& devId) {
    stop(); err.clear(); dev.clear(); run_ = true; ok_ = false; ready_ = false;
    th_ = std::thread([this, devId] { loop(devId); });
    for (int i = 0; i < 300 && !ready_; i++) Sleep(10);
    return ok_;
  }
  void stop() { run_ = false; if (ev_) SetEvent(ev_); if (th_.joinable()) th_.join(); }
  bool running() const { return ok_ && run_; }

 private:
  static std::wstring idOf(IMMDevice* d) { LPWSTR s = nullptr; std::wstring r; if (SUCCEEDED(d->GetId(&s)) && s) { r = s; CoTaskMemFree(s); } return r; }
  static std::wstring nameOf(IMMDevice* d) {
    std::wstring r; IPropertyStore* ps = nullptr;
    if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &ps)) && ps) { PROPVARIANT v; PropVariantInit(&v); if (SUCCEEDED(ps->GetValue(audk::kName, &v)) && v.vt == VT_LPWSTR) r = v.pwszVal; PropVariantClear(&v); ps->Release(); }
    return r;
  }
  static std::string u8(const std::wstring& w) { if (w.empty()) return {}; int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr); s.resize(n - 1); return s; }
  void fail(const char* e) { err = e; ok_ = false; ready_ = true; }
  void loop(const std::string& devId) {
    const HRESULT hc = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* en = nullptr; IMMDevice* d = nullptr; IAudioClient* ac = nullptr; IAudioRenderClient* rc = nullptr; WAVEFORMATEX* mf = nullptr;
    auto done = [&] { if (rc) rc->Release(); if (ac) { ac->Stop(); ac->Release(); } if (mf) CoTaskMemFree(mf); if (d) d->Release(); if (en) en->Release(); if (ev_) { CloseHandle(ev_); ev_ = nullptr; } if (SUCCEEDED(hc)) CoUninitialize(); };
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) || !en) { fail("нет службы звука Windows"); done(); return; }
    if (!devId.empty()) { int n = MultiByteToWideChar(CP_UTF8, 0, devId.c_str(), -1, nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, devId.c_str(), -1, &w[0], n); en->GetDevice(w.c_str(), &d); }
    if (!d && FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &d))) { fail("нет устройства вывода звука"); done(); return; }
    dev = u8(nameOf(d));
    if (FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&ac)) || !ac) { fail("устройство звука не открылось"); done(); return; }
    if (FAILED(ac->GetMixFormat(&mf)) || !mf) { fail("нет формата звука"); done(); return; }
    // формат устройства: float, если нет — 16 бит; каналов сколько есть (пишем в первые два)
    bool isF = mf->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || (mf->wFormatTag == WAVE_FORMAT_EXTENSIBLE && IsEqualGUID(((WAVEFORMATEXTENSIBLE*)mf)->SubFormat, audk::kFloat));
    const int chs = mf->nChannels, sr = int(mf->nSamplesPerSec), bits = mf->wBitsPerSample;
    if (!isF && bits != 16) { fail("формат устройства звука не поддержан"); done(); return; }
    ev_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    const REFERENCE_TIME bufT = 200000;  // 20 мс
    if (FAILED(ac->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, bufT, 0, mf, nullptr))) { fail("звук: устройство занято или не поддерживает режим"); done(); return; }
    ac->SetEventHandle(ev_);
    UINT32 bufN = 0; ac->GetBufferSize(&bufN);
    REFERENCE_TIME lat = 0; ac->GetStreamLatency(&lat); latMs = lat / 10000.0;
    if (FAILED(ac->GetService(__uuidof(IAudioRenderClient), (void**)&rc)) || !rc) { fail("звук: нет вывода"); done(); return; }
    rate = sr; std::vector<float> tmp;
    { BYTE* p = nullptr; if (SUCCEEDED(rc->GetBuffer(bufN, &p))) rc->ReleaseBuffer(bufN, AUDCLNT_BUFFERFLAGS_SILENT); }
    ac->Start(); ok_ = true; ready_ = true;
    while (run_) {
      WaitForSingleObject(ev_, 100);
      if (!run_) break;
      UINT32 pad = 0; if (FAILED(ac->GetCurrentPadding(&pad))) { err = "звук: устройство пропало"; break; }
      const UINT32 n = bufN - pad; if (!n) continue;
      BYTE* p = nullptr; if (FAILED(rc->GetBuffer(n, &p)) || !p) continue;
      tmp.resize(size_t(n) * 2);
      const double t0 = (now ? now() : 0) + pad / double(sr) + latMs / 1000.0;
      if (fill) fill(tmp.data(), int(n), sr, t0); else std::fill(tmp.begin(), tmp.end(), 0.f);
      if (isF) { float* o = (float*)p; for (UINT32 i = 0; i < n; i++) { for (int c = 0; c < chs; c++) o[i * chs + c] = c < 2 ? tmp[i * 2 + c] : 0.f; if (chs == 1) o[i] = 0.5f * (tmp[i * 2] + tmp[i * 2 + 1]); } }
      else { int16_t* o = (int16_t*)p; for (UINT32 i = 0; i < n; i++) for (int c = 0; c < chs; c++) { const float v = chs == 1 ? 0.5f * (tmp[i * 2] + tmp[i * 2 + 1]) : c < 2 ? tmp[i * 2 + c] : 0.f; o[i * chs + c] = int16_t(std::max(-1.f, std::min(1.f, v)) * 32767); } }
      rc->ReleaseBuffer(n, 0);
    }
    ok_ = false; done();
  }
  std::thread th_; std::atomic<bool> run_{false}, ok_{false}, ready_{false}; HANDLE ev_ = nullptr;
};
#endif
}  // namespace ms
