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
#include <algorithm>
#ifdef _WIN32
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <mmreg.h>
#include <propsys.h>
#endif

namespace ms {

/** Часы слоя для звука: то же время, по которому движок выбирает кадр. */
/** Обрезка клипа: начало и конец (с) и вырезанные куски в середине. Пусто (inS ≤ 0, outS ≤ 0, без вырезов) — клип целиком, как раньше. */
struct Trim { double inS = 0, outS = 0; std::vector<std::pair<double, double>> cuts; bool on() const { return inS > 0 || outS > 0 || !cuts.empty(); } };
/** Время клипа p (с, по часам слоя) → время в файле с учётом обрезки, вырезов и режима цикла (0 круг, 1 один раз, 2 туда-обратно). mute — за краем «один раз». */
inline double trimMap(double p, double full, int loop, const Trim& tr, bool* mute = nullptr) {
  const double a = std::max(0.0, std::min(full, tr.inS)), b = tr.outS > 0 ? std::max(a, std::min(full, tr.outS)) : full;
  std::vector<std::pair<double, double>> seg; double cur = a;
  { auto cs = tr.cuts; std::sort(cs.begin(), cs.end()); for (auto& c : cs) { const double x0 = std::max(cur, std::min(b, c.first)), x1 = std::max(x0, std::min(b, c.second)); if (x0 > cur) seg.push_back({cur, x0}); cur = std::max(cur, x1); } if (b > cur) seg.push_back({cur, b}); }
  double span = 0; for (auto& s : seg) span += s.second - s.first; if (span <= 1e-6) return a;
  if (loop == 0) { p = std::fmod(p, span); if (p < 0) p += span; }
  else if (loop == 2) { const double per = 2 * span; double r = std::fmod(p, per); if (r < 0) r += per; p = r < span ? r : per - r; }
  else { if (mute && (p < 0 || p >= span)) *mute = true; p = std::max(0.0, std::min(span - 1e-4, p)); }
  for (auto& s : seg) { const double l = s.second - s.first; if (p < l) return s.first + p; p -= l; } return seg.back().second - 1e-4; }
struct LayerClock { double pos0 = 0, t0 = 0, rate = 1; bool play = true, armed = true; int loop = 0; double dur = 0; Trim trim; };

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
  /** Звуковой эффект (как Audio Effects в Resolume): 1 Bitcrusher, 2 Distortion, 3 EQ-3, 4 Flanger, 5 HighPass, 6 LowPass; p — параметры, mix — сила. */
  struct AFx { int k = 0; float p[4] = {0, 0, 0, 0}; float mix = 1; };
  struct In { int id = 0; std::string path; float vol = 1; int fadeDir = 0; double fadeT0 = 0, fadeDur = 0; float pan = 0; std::vector<AFx> fx; };  // pan: −1 левый … 1 правый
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
      t.vol = x.vol; t.pan = x.pan; t.fadeDir = x.fadeDir; t.fadeT0 = x.fadeT0; t.fadeDur = x.fadeDur; t.gone = false;
      bool same = t.fx.size() == x.fx.size(); for (size_t i = 0; same && i < x.fx.size(); i++) same = t.fx[i].k == x.fx[i].k; t.fx = x.fx; if (!same) t.st.assign(x.fx.size(), FxSt());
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
      float tl = 0, trr = 0; const float pgL = T.pan > 0 ? 1 - T.pan : 1, pgR = T.pan < 0 ? 1 + T.pan : 1;
      if (hc && c.play && c.armed && (v0 > 1e-5f || v1 > 1e-5f)) {
        const double dur = c.dur > 0 ? c.dur : w->frames() / double(w->sr);
        const int ch = w->ch; const size_t nf = w->frames(); const int16_t* S = w->s.data();
        const double dp = c.rate / sr;
        double p = c.pos0 + (t0 - c.t0) * c.rate;
        for (int i = 0; i < n; i++, p += dp) {
          double q = p; bool mute = false;
          if (dur > 0 && c.trim.on()) q = trimMap(q, dur, c.loop, c.trim, &mute);  // обрезка и вырезы — как у картинки
          else if (dur > 0) {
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
          if (!T.fx.empty()) fxApply(T, L, R, sr);
          L *= g * pgL; R *= g * pgR; out[2 * i] += L; out[2 * i + 1] += R;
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
  struct FxSt { float z[2][4] = {{0}}; std::vector<float> buf; int wi = 0; double ph = 0; float hold[2] = {0, 0}; int hc = 0; float lp[2][2] = {{0}}; };
  struct Track { std::string path; std::shared_ptr<Slot> wav; float vol = 1, cur = 0, pan = 0; int fadeDir = 0; double fadeT0 = 0, fadeDur = 0; bool gone = false; std::vector<AFx> fx; std::vector<FxSt> st; };
  /** Цепочка звуковых эффектов одной дорожки на один кадр звука (L, R). */
  static void fxApply(Track& T, float& L, float& R, int sr) {
    if (T.st.size() != T.fx.size()) T.st.assign(T.fx.size(), FxSt());
    for (size_t e = 0; e < T.fx.size(); e++) { const AFx& f = T.fx[e]; FxSt& S = T.st[e]; float x[2] = {L, R}, y[2] = {L, R};
      switch (f.k) {
        case 1: { const float bits = std::max(1.f, std::min(16.f, f.p[0])); const int ds = std::max(1, int(f.p[1] + .5f)); if (S.hc++ % ds == 0) { const float q = std::pow(2.f, bits - 1); for (int c = 0; c < 2; c++) S.hold[c] = std::round(x[c] * q) / q; } y[0] = S.hold[0]; y[1] = S.hold[1]; break; }
        case 2: { const float d = 1 + f.p[0] / 5.f; const float n = std::tanh(d); for (int c = 0; c < 2; c++) y[c] = std::tanh(x[c] * d) / n * (f.p[1] / 100.f); break; }
        case 3: { const float aL = 1 - std::exp(-2 * 3.14159265f * 250.f / sr), aH = 1 - std::exp(-2 * 3.14159265f * 4000.f / sr); const float gL = std::pow(10.f, f.p[0] / 20), gM = std::pow(10.f, f.p[1] / 20), gH = std::pow(10.f, f.p[2] / 20);
          for (int c = 0; c < 2; c++) { S.lp[c][0] += aL * (x[c] - S.lp[c][0]); S.lp[c][1] += aH * (x[c] - S.lp[c][1]); const float lo = S.lp[c][0], hi = x[c] - S.lp[c][1], mid = x[c] - lo - hi; y[c] = lo * gL + mid * gM + hi * gH; } break; }
        case 4: { const int N = 4096; if ((int)S.buf.size() != 2 * N) S.buf.assign(2 * N, 0.f); S.ph += f.p[0] / sr; if (S.ph > 1) S.ph -= 1; const float dl = (0.5f + f.p[1] * 0.5f * float(1 + std::sin(S.ph * 6.2831853))) * sr / 1000.f;
          for (int c = 0; c < 2; c++) { float rp = float(S.wi) - dl; while (rp < 0) rp += N; const int i0 = int(rp) % N, i1 = (i0 + 1) % N; const float fr = rp - std::floor(rp); const float dv = S.buf[size_t(2 * i0 + c)] * (1 - fr) + S.buf[size_t(2 * i1 + c)] * fr;
            S.buf[size_t(2 * S.wi + c)] = x[c] + dv * (f.p[2] / 100.f); y[c] = 0.5f * (x[c] + dv); } S.wi = (S.wi + 1) % N; break; }
        case 5: case 6: { const float fc = std::max(20.f, std::min(sr * 0.45f, f.p[0])), Q = std::max(0.3f, f.p[1]); const float w0 = 2 * 3.14159265f * fc / sr, al = std::sin(w0) / (2 * Q), cw = std::cos(w0);
          float b0, b1, b2; if (f.k == 6) { b0 = (1 - cw) / 2; b1 = 1 - cw; b2 = b0; } else { b0 = (1 + cw) / 2; b1 = -(1 + cw); b2 = b0; } const float a0 = 1 + al, a1 = -2 * cw, a2 = 1 - al;
          for (int c = 0; c < 2; c++) { float* z = S.z[c]; const float o = (b0 * x[c] + b1 * z[0] + b2 * z[1] - a1 * z[2] - a2 * z[3]) / a0; z[1] = z[0]; z[0] = x[c]; z[3] = z[2]; z[2] = o; y[c] = o; } break; }
        default: break; }
      const float m = std::max(0.f, std::min(1.f, f.mix)); L = x[0] + (y[0] - x[0]) * m; R = x[1] + (y[1] - x[1]) * m; } }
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

 public:
  static std::wstring idOfs(IMMDevice* d) { return idOf(d); }
  static std::wstring nameOfs(IMMDevice* d) { return nameOf(d); }
  static std::string u8s(const std::wstring& w) { return u8(w); }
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

/** Декодер LTC — тот же алгоритм, что у программы (ltcDecoder): переходы через порог, длинный интервал — 0, два коротких — 1, синхрослово, BCD. */
class LtcDec {
 public:
  explicit LtcDec(double sr) : sr_(sr), T_(sr / 2000) {}
  std::function<void(double v, double fps, double t)> onFrame;  // v — время ПОСЛЕ кадра (как xtcSet программы), t — момент (часы движка)
  int bad = 0;
  void feed(const float* x, int n, double t0) {
    for (int i = 0; i < n; i++) {
      const float v = x[i], a = std::fabs(v); pk_ = std::max(pk_ * 0.99995f, a); const float th = pk_ * 0.25f; cnt_++;
      const int nl = v > th ? 1 : v < -th ? -1 : lvl_;
      if (nl != lvl_ && nl != 0) {
        const double iv = double(cnt_ - last_); last_ = cnt_; lvl_ = nl; tNow_ = t0 + i / sr_;
        if (iv > T_ * 1.6 || iv < T_ * 0.25) { half_ = false; continue; }
        if (iv > T_ * 0.75) { T_ = T_ * 0.9 + iv * 0.1; half_ = false; bit(0); } else if (half_) { half_ = false; bit(1); } else half_ = true;
      }
    }
  }
 private:
  double sr_, T_, tNow_ = 0; float pk_ = 0.05f; int lvl_ = 0; bool half_ = false; long long cnt_ = 0, last_ = 0;
  std::vector<int> B_; double lastV_ = -1, candV_ = -1;
  int bcd(int i, int k) const { int v = 0; for (int j = 0; j < k; j++) v |= B_[i + j] << j; return v; }
  void bit(int b) {
    static const int SY[16] = {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1};
    B_.push_back(b); if (B_.size() > 80) B_.erase(B_.begin()); if (B_.size() < 80) return;
    for (int i = 0; i < 16; i++) if (B_[64 + i] != SY[i]) return;
    const int f = bcd(0, 4) + 10 * bcd(8, 2), s = bcd(16, 4) + 10 * bcd(24, 3), m = bcd(32, 4) + 10 * bcd(40, 3), h = bcd(48, 4) + 10 * bcd(56, 2), df = B_[10];
    const double est = sr_ / (T_ * 80); const double fps = est < 24.5 ? 24 : est < 27.5 ? 25 : df ? 29.97 : 30; const int rf = int(std::lround(fps));
    if (!(f < rf && s < 60 && m < 60 && h < 24)) { bad++; return; }
    const double v = h * 3600.0 + m * 60 + s + double(f) / rf, fl = 1.0 / rf;
    const bool ok = lastV_ >= 0 && std::fabs(v - (lastV_ + fl)) < fl * 0.5, conf = candV_ >= 0 && std::fabs(v - (candV_ + fl)) < fl * 0.5;
    if (ok || conf) { lastV_ = v; candV_ = -1; if (onFrame) onFrame(v + fl, fps, tNow_); }
    else { if (lastV_ >= 0) bad++; candV_ = v; }
  }
};

#ifdef _WIN32
/** Звуковой вход (WASAPI): LTC и/или полосы FFT (бас, середина, верх, всё) — для таймкода и FFT-анимации. */
class LineIn {
 public:
  std::function<double()> now;
  std::string err, dev;
  bool wantLtc = false, wantFft = false;
  float gain = 1;
  std::mutex m; double ltcV = 0, ltcFps = 25, ltcT = 0; uint64_t ltcSeq = 0; int ltcBad = 0; float fft[4] = {0, 0, 0, 0};
  ~LineIn() { stop(); }
  static std::vector<std::pair<std::string, std::string>> devices() {
    std::vector<std::pair<std::string, std::string>> r; HRESULT hc = CoInitializeEx(nullptr, COINIT_MULTITHREADED); IMMDeviceEnumerator* en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) && en) {
      IMMDeviceCollection* col = nullptr;
      if (SUCCEEDED(en->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &col)) && col) { UINT n = 0; col->GetCount(&n); for (UINT i = 0; i < n; i++) { IMMDevice* d = nullptr; if (FAILED(col->Item(i, &d)) || !d) continue; r.push_back({AudioOut::u8s(AudioOut::idOfs(d)), AudioOut::u8s(AudioOut::nameOfs(d))}); d->Release(); } col->Release(); }
      en->Release(); }
    if (SUCCEEDED(hc)) CoUninitialize(); return r;
  }
  bool start(const std::string& devId) { stop(); err.clear(); run_ = true; ok_ = false; ready_ = false; th_ = std::thread([this, devId] { loop(devId); }); for (int i = 0; i < 300 && !ready_; i++) Sleep(10); return ok_; }
  void stop() { run_ = false; if (th_.joinable()) th_.join(); }
  bool running() const { return ok_ && run_; }
 private:
  std::thread th_; std::atomic<bool> run_{false}, ok_{false}, ready_{false};
  void loop(const std::string& devId) {
    const HRESULT hc = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* en = nullptr; IMMDevice* d = nullptr; IAudioClient* ac = nullptr; IAudioCaptureClient* cc = nullptr; WAVEFORMATEX* mf = nullptr; HANDLE ev = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    auto done = [&] { if (cc) cc->Release(); if (ac) { ac->Stop(); ac->Release(); } if (mf) CoTaskMemFree(mf); if (d) d->Release(); if (en) en->Release(); CloseHandle(ev); if (SUCCEEDED(hc)) CoUninitialize(); ok_ = false; ready_ = true; };
    auto fail = [&](const char* e) { err = e; done(); };
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) || !en) return fail("нет службы звука Windows");
    if (!devId.empty()) { int n = MultiByteToWideChar(CP_UTF8, 0, devId.c_str(), -1, nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, devId.c_str(), -1, &w[0], n); en->GetDevice(w.c_str(), &d); }
    if (!d && FAILED(en->GetDefaultAudioEndpoint(eCapture, eConsole, &d))) return fail("нет звукового входа");
    dev = AudioOut::u8s(AudioOut::nameOfs(d));
    if (FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&ac)) || !ac || FAILED(ac->GetMixFormat(&mf)) || !mf) return fail("вход не открылся");
    const bool isF = mf->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || (mf->wFormatTag == WAVE_FORMAT_EXTENSIBLE && IsEqualGUID(((WAVEFORMATEXTENSIBLE*)mf)->SubFormat, audk::kFloat));
    const int chs = mf->nChannels, sr = int(mf->nSamplesPerSec), bits = mf->wBitsPerSample;
    if (!isF && bits != 16) return fail("формат входа не поддержан");
    if (FAILED(ac->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 200000, 0, mf, nullptr))) return fail("вход занят");
    ac->SetEventHandle(ev);
    if (FAILED(ac->GetService(__uuidof(IAudioCaptureClient), (void**)&cc)) || !cc) return fail("вход: нет захвата");
    LtcDec dec(sr);
    dec.onFrame = [&](double v, double fps, double t) { std::lock_guard<std::mutex> l(m); ltcV = v; ltcFps = fps; ltcT = t; ltcSeq++; ltcBad = dec.bad; };
    LARGE_INTEGER qf; QueryPerformanceFrequency(&qf);
    const float aL = 1 - std::exp(-2 * 3.14159265f * 250.f / sr), aH = 1 - std::exp(-2 * 3.14159265f * 4000.f / sr); float lp1 = 0, lp2 = 0;
    std::vector<float> mono;
    ac->Start(); ok_ = true; ready_ = true;
    while (run_) {
      WaitForSingleObject(ev, 100);
      UINT32 pk = 0;
      while (run_ && SUCCEEDED(cc->GetNextPacketSize(&pk)) && pk) {
        BYTE* p = nullptr; UINT32 n = 0; DWORD fl = 0; UINT64 qpc = 0;
        if (FAILED(cc->GetBuffer(&p, &n, &fl, nullptr, &qpc))) break;
        mono.resize(n);
        for (UINT32 i = 0; i < n; i++) mono[i] = (fl & AUDCLNT_BUFFERFLAGS_SILENT) ? 0.f : isF ? ((const float*)p)[i * chs] : ((const int16_t*)p)[i * chs] / 32768.f;
        cc->ReleaseBuffer(n);
        // время первого сэмпла по часам движка: qpc пакета (100 нс) → сколько назад от «сейчас»
        LARGE_INTEGER c; QueryPerformanceCounter(&c); const double ago = double(c.QuadPart) / qf.QuadPart - double(qpc) / 1e7;
        const double t0 = (now ? now() : 0) - (ago > 0 && ago < 1 ? ago : 0);
        if (wantLtc) dec.feed(mono.data(), int(n), t0);
        if (wantFft && n) {
          double e0 = 0, e1 = 0, e2 = 0, e3 = 0;
          for (UINT32 i = 0; i < n; i++) { const float x = mono[i] * gain; lp1 += aL * (x - lp1); lp2 += aH * (x - lp2); e0 += lp1 * lp1; e1 += (lp2 - lp1) * (lp2 - lp1); e2 += (x - lp2) * (x - lp2); e3 += x * x; }
          const double k = 1.0 / n; auto sm = [](float o, float v) { return v > o ? v : o * 0.8f + v * 0.2f; };
          std::lock_guard<std::mutex> l(m);
          fft[0] = sm(fft[0], std::min(1.f, float(std::sqrt(e0 * k)) * 3)); fft[1] = sm(fft[1], std::min(1.f, float(std::sqrt(e1 * k)) * 4)); fft[2] = sm(fft[2], std::min(1.f, float(std::sqrt(e2 * k)) * 6)); fft[3] = sm(fft[3], std::min(1.f, float(std::sqrt(e3 * k)) * 3));
        }
      }
    }
    done();
  }
};
#endif
}  // namespace ms
