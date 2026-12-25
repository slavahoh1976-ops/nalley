// Медиасервер 2 — нативная программа: интерфейс Dear ImGui и движок C++ в одном процессе (Direct3D 11).
// Этап 2: свойства клипа, слоя и композиции (как в Resolume), наплыв движком, миниатюры, сохранение композиции.
// Сборка: MSVC (build.bat). Самопроверка: Mediaserver2.exe --selftest <папка с клипами> <отчёт.json>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"

#include "core/d3dcomp.hpp"
#include "core/engine_core.hpp"

using Microsoft::WRL::ComPtr;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {

// ───────── строки, пути ─────────
std::string u8(const std::wstring& w) { if (w.empty()) return {}; int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr); s.resize(n - 1); return s; }
std::wstring wd(const std::string& s) { if (s.empty()) return {}; int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n); w.resize(n - 1); return w; }
std::wstring exeDir() { wchar_t b[MAX_PATH]; GetModuleFileNameW(nullptr, b, MAX_PATH); std::wstring s(b); return s.substr(0, s.find_last_of(L"\\/") + 1); }
std::wstring dataDir() { wchar_t* p = nullptr; std::wstring r; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p)) && p) { r = std::wstring(p) + L"\\Mediaserver2\\"; CoTaskMemFree(p); CreateDirectoryW(r.c_str(), nullptr); } return r; }
std::string fmtTime(double s) { if (s <= 0) return "—"; char b[32]; snprintf(b, sizeof b, "%d:%02d", int(s) / 60, int(s) % 60); return b; }

// ───────── запуск ffmpeg ─────────
std::string runCapture(const std::wstring& cmd, DWORD timeoutMs) {
  SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE};
  HANDLE r = nullptr, w = nullptr; if (!CreatePipe(&r, &w, &sa, 1 << 16)) return {};
  SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0);
  STARTUPINFOEXW si = {}; si.StartupInfo.cb = sizeof si; si.StartupInfo.dwFlags = STARTF_USESTDHANDLES; si.StartupInfo.hStdOutput = w; si.StartupInfo.hStdError = w;
  HANDLE inh[1] = {w}; SIZE_T asz = 0; InitializeProcThreadAttributeList(nullptr, 1, 0, &asz); std::vector<uint8_t> ab(asz);
  si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(ab.data());
  const bool attr = InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &asz) && UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inh, sizeof(HANDLE), nullptr, nullptr);
  PROCESS_INFORMATION pi = {}; std::vector<wchar_t> b(cmd.begin(), cmd.end()); b.push_back(0);
  const BOOL ok = CreateProcessW(nullptr, b.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | (attr ? EXTENDED_STARTUPINFO_PRESENT : 0), nullptr, nullptr, &si.StartupInfo, &pi);
  if (attr) DeleteProcThreadAttributeList(si.lpAttributeList);
  CloseHandle(w);
  std::string out;
  if (ok) { char buf[4096]; DWORD got = 0; while (ReadFile(r, buf, sizeof buf, &got, nullptr) && got) { if (out.size() < 200000) out.append(buf, got); } WaitForSingleObject(pi.hProcess, timeoutMs); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
  CloseHandle(r);
  return out;
}

// ───────── модель ─────────
constexpr int TW = 160, TH = 90;  // миниатюра
struct Media {
  int id = 0; std::wstring path; std::string name, codec, err;
  int w = 0, h = 0; double fps = 25, dur = 0; bool own = false, audio = false;
  std::string wav; std::vector<uint8_t> thumb; ComPtr<ID3D11ShaderResourceView> tex; std::atomic<bool> ready{false};
};
struct Xf { float tx = 0, ty = 0, ax = 0, ay = 0, rot = 0, sc = 1, scw = 1, sch = 1, rx = 0, ry = 0; };
struct Clip { int media = -1; float op = 1, speed = 1, vol = 1; int dir = 1 /*1 вперёд, −1 назад, 0 пауза*/, loop = 0, fit = 0, blend = 0; bool noA = false, noV = false; Xf xf; };
const char* kBlend[] = {"Обычное", "Сложение", "Экран", "Умножение", "Затемнение", "Осветление"};
const char* kFit[] = {"Вписать", "Заполнить", "Растянуть", "Исходный размер"};
const char* kLoop[] = {"По кругу", "Один раз", "Туда-обратно"};
constexpr int COLS = 8;
struct Layer {
  std::string name; float op = 1, vol = 1; bool mute = false, bypass = false, solo = false; int blend = 0; Xf xf; int trans = 1; float tdur = 0.6f;
  Clip cells[COLS]; int active = -1;
  int curId = 0, prevId = 0; double tStart = -1; bool needPos = false; int prevCol = -1;
};
struct Comp { int W = 1920, H = 1080; float master = 1, vol = 1, speed = 1; Xf xf; };

struct App {
  HWND hwnd = nullptr; ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx; ComPtr<IDXGISwapChain1> sc; ComPtr<ID3D11RenderTargetView> rtv;
  bool warp = false; std::string adapter;
  ms::EngineCore core; ms::Comp comp; std::map<int, ms::CompLayer> cl; ms::AudioMix amix; ms::AudioOut aout;
  double renderMs = 0; std::string ffmpeg;
  std::mutex mm; std::vector<std::shared_ptr<Media>> media; int nextMedia = 1;
  std::vector<Layer> layers; Comp cmp; int nextId = 1;
  int selL = 0, selC = -1;
  std::string lastSig, lastErr, status; std::wstring compPath;
  bool selftest = false; std::wstring stDir, stOut; int stFrame = 0, stPhase = 0;

  std::shared_ptr<Media> byId(int id) { std::lock_guard<std::mutex> l(mm); for (auto& m : media) if (m->id == id) return m; return nullptr; }
  std::shared_ptr<Media> byPath(const std::wstring& p) { std::lock_guard<std::mutex> l(mm); for (auto& m : media) if (_wcsicmp(m->path.c_str(), p.c_str()) == 0) return m; return nullptr; }
  int addFile(const std::wstring& p) {
    if (auto e = byPath(p)) return e->id;
    auto m = std::make_shared<Media>(); m->path = p; m->name = u8(p.substr(p.find_last_of(L"\\/") + 1));
    { std::lock_guard<std::mutex> l(mm); m->id = nextMedia++; media.push_back(m); }
    std::thread([this, m] { probe(*m); }).detach();
    return m->id;
  }
  void probe(Media& m) {
    if (ffmpeg.empty()) { m.err = "нет ffmpeg рядом с программой"; m.ready = true; return; }
    const std::wstring ff = L"\"" + wd(ffmpeg) + L"\"";
    const std::string o = runCapture(ff + L" -hide_banner -i \"" + m.path + L"\"", 15000);
    size_t v = o.find("Video: ");
    if (v == std::string::npos) { m.err = "нет видео"; m.ready = true; return; }
    const size_t ve = o.find('\n', v); const std::string vl = o.substr(v + 7, ve - v - 7);
    m.codec = vl.substr(0, vl.find_first_of(" ,(")); m.own = m.codec == "dxv" || m.codec == "hap";
    for (size_t i = 0; i + 3 < vl.size(); i++) if (isdigit((unsigned char)vl[i])) { int a = 0, b = 0; if (sscanf(vl.c_str() + i, "%dx%d", &a, &b) == 2 && a >= 16 && b >= 16) { m.w = a; m.h = b; break; } while (i < vl.size() && isdigit((unsigned char)vl[i])) i++; }
    for (const char* k : {" fps", " tbr"}) { size_t fp = vl.find(k); if (fp != std::string::npos) { size_t s = vl.rfind(' ', fp - 1); m.fps = atof(vl.c_str() + s + 1); break; } }
    if (m.fps < 1 || m.fps > 300) m.fps = 25;
    size_t d = o.find("Duration: "); if (d != std::string::npos) { int hh = 0, mi = 0; double ss = 0; if (sscanf(o.c_str() + d + 10, "%d:%d:%lf", &hh, &mi, &ss) == 3) m.dur = hh * 3600 + mi * 60 + ss; }
    m.audio = o.find("Audio: ") != std::string::npos;
    wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH, tp);
    WIN32_FILE_ATTRIBUTE_DATA fa = {}; GetFileAttributesExW(m.path.c_str(), GetFileExInfoStandard, &fa);
    const unsigned long long hsh = std::hash<std::wstring>()(m.path) ^ (unsigned long long)fa.nFileSizeLow * 1315423911ull ^ fa.ftLastWriteTime.dwLowDateTime;
    wchar_t nm[64]; swprintf(nm, 64, L"ms2-%016llx", hsh); const std::wstring base = std::wstring(tp) + nm;
    {  // миниатюра 160×90 (кадр из середины первой секунды)
      const std::wstring th = base + L".rgba";
      if (GetFileAttributesW(th.c_str()) == INVALID_FILE_ATTRIBUTES) {
        char ss[32]; snprintf(ss, sizeof ss, "%.2f", std::min(1.0, m.dur / 2));
        runCapture(ff + L" -hide_banner -loglevel error -y -ss " + wd(ss) + L" -i \"" + m.path + L"\" -frames:v 1 -vf \"scale=160:90:force_original_aspect_ratio=decrease,pad=160:90:(ow-iw)/2:(oh-ih)/2\" -f rawvideo -pix_fmt rgba \"" + th + L"\"", 20000);
      }
      FILE* f = _wfopen(th.c_str(), L"rb"); if (f) { m.thumb.resize(TW * TH * 4); if (fread(m.thumb.data(), 1, m.thumb.size(), f) != m.thumb.size()) m.thumb.clear(); fclose(f); }
    }
    if (m.audio) {
      const std::wstring wav = base + L".wav";
      if (GetFileAttributesW(wav.c_str()) == INVALID_FILE_ATTRIBUTES) {
        const std::wstring part = wav + L".part.wav";
        runCapture(ff + L" -hide_banner -loglevel error -y -i \"" + m.path + L"\" -vn -map 0:a:0 -c:a pcm_s16le -ar 48000 -ac 2 \"" + part + L"\"", 600000);
        MoveFileExW(part.c_str(), wav.c_str(), MOVEFILE_REPLACE_EXISTING);
      }
      if (GetFileAttributesW(wav.c_str()) != INVALID_FILE_ATTRIBUTES) m.wav = u8(wav);
    }
    m.ready = true;
  }
  ID3D11ShaderResourceView* thumbTex(Media& m) {
    if (m.tex) return m.tex.Get();
    if (!m.ready || m.thumb.size() != size_t(TW * TH * 4)) return nullptr;
    D3D11_TEXTURE2D_DESC d = {}; d.Width = TW; d.Height = TH; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_IMMUTABLE; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd = {m.thumb.data(), TW * 4, 0}; ComPtr<ID3D11Texture2D> t;
    if (SUCCEEDED(dev->CreateTexture2D(&d, &sd, &t))) dev->CreateShaderResourceView(t.Get(), nullptr, &m.tex);
    return m.tex.Get();
  }

  // ── запуск ──
  void trigger(int li, int col) {
    if (li < 0 || li >= (int)layers.size()) return; Layer& L = layers[li];
    if (col < 0 || L.cells[col].media < 0) { stopLayer(li); return; }
    const double t = core.now();
    if (L.trans == 1 && L.tdur > 0.01f && L.active >= 0) { L.prevId = L.curId; L.prevCol = L.active; L.curId = nextId++; L.tStart = t; }
    else { if (!L.curId || L.active < 0) L.curId = nextId++; L.prevId = 0; L.tStart = -1; }
    L.active = col; L.needPos = true; selL = li; selC = col;
  }
  void stopLayer(int li) {
    Layer& L = layers[li]; if (L.active < 0) return;
    if (L.trans == 1 && L.tdur > 0.01f) { L.prevId = L.curId; L.prevCol = L.active; L.curId = 0; L.tStart = core.now(); }
    L.active = -1;
  }
  void triggerColumn(int col) { for (int i = 0; i < (int)layers.size(); i++) if (layers[i].cells[col].media >= 0) trigger(i, col); }
  void addLayer() { Layer L; L.name = "Слой " + std::to_string(layers.size() + 1); layers.insert(layers.begin(), L); if (selL >= 0) selL++; }

  // ── матрица слоя (как layerMat программы 1.0.x): центр кадра, затем композиция, слой, клип ──
  void layerInv(const Xf* xs[3], float inv[6]) const {
    double m[6] = {1, 0, 0, 1, cmp.W / 2.0, cmp.H / 2.0}; const double D = 3.14159265358979 / 180;
    auto mul = [&](double a, double b, double c, double d, double e, double f) { const double n0 = m[0] * a + m[2] * b, n1 = m[1] * a + m[3] * b, n2 = m[0] * c + m[2] * d, n3 = m[1] * c + m[3] * d, n4 = m[0] * e + m[2] * f + m[4], n5 = m[1] * e + m[3] * f + m[5]; m[0] = n0; m[1] = n1; m[2] = n2; m[3] = n3; m[4] = n4; m[5] = n5; };
    for (int g = 0; g < 3; g++) { const Xf& o = *xs[g];
      mul(1, 0, 0, 1, o.tx + o.ax, o.ty + o.ay); const double r = o.rot * D; mul(std::cos(r), std::sin(r), -std::sin(r), std::cos(r), 0, 0);
      mul(double(o.sc) * o.scw * std::cos(o.ry * D), 0, 0, double(o.sc) * o.sch * std::cos(o.rx * D), 0, 0); mul(1, 0, 0, 1, -o.ax, -o.ay); }
    const double det = m[0] * m[3] - m[1] * m[2];
    if (std::fabs(det) < 1e-12) { inv[0] = inv[3] = 0; inv[1] = inv[2] = 0; inv[4] = inv[5] = 1e9f; return; }
    inv[0] = float(m[3] / det); inv[1] = float(-m[1] / det); inv[2] = float(-m[2] / det); inv[3] = float(m[0] / det); inv[4] = float((m[2] * m[5] - m[3] * m[4]) / det); inv[5] = float((m[1] * m[4] - m[0] * m[5]) / det);
  }
  void fitRect(int sw, int sh, int fit, float q[4]) const {
    const float W = float(cmp.W), H = float(cmp.H); float w = float(sw), h = float(sh);
    if (fit == 0) { const float k = std::min(W / sw, H / sh); w = sw * k; h = sh * k; } else if (fit == 1) { const float k = std::max(W / sw, H / sh); w = sw * k; h = sh * k; } else if (fit == 2) { w = W; h = H; }
    q[0] = -w / 2; q[1] = -h / 2; q[2] = w; q[3] = h;
  }

  /** Сцена для движка: слои снизу вверх; наплыв — два экземпляра, прозрачность ведёт движок. */
  void syncEngine() {
    const double now = core.now();
    std::vector<ms::LayerCfg> list; std::vector<ms::AudioMix::In> auds; std::string sig;
    const bool anySolo = std::any_of(layers.begin(), layers.end(), [](const Layer& L) { return L.solo; });
    for (int i = (int)layers.size() - 1; i >= 0; i--) {
      Layer& L = layers[i];
      if (L.prevId && L.tStart >= 0 && now - L.tStart > L.tdur + 0.05) { L.prevId = 0; L.prevCol = -1; }
      if (L.bypass || (anySolo && !L.solo)) continue;
      auto add = [&](int id, int col, int fadeDir, bool setPos) {
        if (id <= 0 || col < 0) return; const Clip& C = L.cells[col]; auto m = byId(C.media);
        if (!m || !m->ready || !m->err.empty() || m->w <= 0) return;
        ms::LayerCfg c; c.id = id; c.path = u8(m->path); c.kind = m->own ? 0 : 4; c.sw = m->w; c.sh = m->h; c.vfps = m->fps; c.vcount = std::max(1, int(m->dur * m->fps + 0.5));
        const double rate = double(cmp.speed) * C.speed * C.dir; c.play = std::fabs(rate) > 1e-6; c.rate = c.play ? rate : 1; c.loop = C.loop;
        c.alpha = C.noV ? 0.f : std::min(1.f, C.op * L.op * cmp.master); c.bm = C.blend ? C.blend : L.blend;
        if (setPos) { c.setPos = true; c.pos = C.dir < 0 ? std::max(0.0, m->dur - 0.04) : 0; }
        if (fadeDir) { c.fadeDir = fadeDir; c.fadeT0 = L.tStart; c.fadeDur = L.tdur; }
        fitRect(m->w, m->h, C.fit, c.q); const Xf* xs[3] = {&cmp.xf, &L.xf, &C.xf}; layerInv(xs, c.inv);
        char b[512]; snprintf(b, sizeof b, "%d|%s|%.4f|%d|%.4f|%d|%d|%d|%.4f,%.4f,%.4f,%.4f,%.2f,%.2f|%.3f;", c.id, c.path.c_str(), c.alpha, c.bm, c.rate, c.play, c.loop, fadeDir, c.inv[0], c.inv[1], c.inv[2], c.inv[3], c.inv[4], c.inv[5], c.fadeT0); sig += b;
        if (setPos) sig += "P";
        list.push_back(c);
        if (!m->wav.empty()) { ms::AudioMix::In a; a.id = id; a.path = m->wav; a.vol = (L.mute || C.noA) ? 0.f : cmp.vol * L.vol * C.vol; a.fadeDir = fadeDir; a.fadeT0 = L.tStart; a.fadeDur = L.tdur; auds.push_back(a); }
      };
      if (L.prevId) add(L.prevId, L.prevCol, -1, false);
      if (L.active >= 0) add(L.curId, L.active, L.prevId || (L.tStart >= 0 && L.curId) ? 1 : 0, L.needPos);
      L.needPos = false;
    }
    if (sig != lastSig) { lastSig = sig; const std::string e = core.set(list); if (!e.empty()) lastErr = e; core.publishClocks(); }
    amix.set(auds);
  }
  void renderEngine() {
    const auto t0 = std::chrono::steady_clock::now(); const double t = core.now();
    std::vector<ms::EngineCore::Draw> draws; core.tick(t, draws); core.publishClocks();
    for (auto& d : draws) if (d.up) comp.frame(cl[d.L->cfg.id], *d.up, d.L->vw, d.L->vh);
    for (auto& d : draws) if (d.vf) comp.frameVideo(cl[d.L->cfg.id], d.vf->px.data(), d.vf->w, d.vf->h, d.vf->rgba);
    if (comp.begin(cmp.W, cmp.H)) { for (auto& d : draws) { const auto& c = d.L->cfg; const float a = c.alphaAt(t); if (a > 0.001f) comp.layer(cl[c.id], c.inv, c.q, a, c.bm); } comp.end(0); }
    renderMs = renderMs * 0.9 + 0.1 * std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  }
  /** Позиция клипа 0..1 (для полоски в ячейке). */
  double posOf(int id) { ms::LayerClock c; if (!id || !core.clock(id, c) || c.dur <= 0) return -1; double p = (c.play ? c.pos0 + (core.now() - c.t0) * c.rate : c.pos0) / c.dur; return p - std::floor(p); }

  // ── сохранение: простой текст (строка — объект, поля через «|») ──
  static std::string xfStr(const Xf& x) { char b[256]; snprintf(b, sizeof b, "%g %g %g %g %g %g %g %g %g %g", x.tx, x.ty, x.ax, x.ay, x.rot, x.sc, x.scw, x.sch, x.rx, x.ry); return b; }
  static void xfRead(const std::string& s, Xf& x) { sscanf(s.c_str(), "%f %f %f %f %f %f %f %f %f %f", &x.tx, &x.ty, &x.ax, &x.ay, &x.rot, &x.sc, &x.scw, &x.sch, &x.rx, &x.ry); }
  bool save(const std::wstring& p) {
    std::ostringstream o; o << "MS2 1\n";
    o << "comp|" << cmp.W << " " << cmp.H << " " << cmp.master << " " << cmp.vol << " " << cmp.speed << "|" << xfStr(cmp.xf) << "\n";
    for (auto& L : layers) {
      o << "layer|" << L.name << "|" << L.op << " " << L.vol << " " << L.mute << " " << L.bypass << " " << L.blend << " " << L.trans << " " << L.tdur << "|" << xfStr(L.xf) << "\n";
      for (int c = 0; c < COLS; c++) { const Clip& C = L.cells[c]; auto m = C.media >= 0 ? byId(C.media) : nullptr; if (!m) continue;
        o << "clip|" << c << "|" << u8(m->path) << "|" << C.op << " " << C.speed << " " << C.vol << " " << C.dir << " " << C.loop << " " << C.fit << " " << C.blend << " " << C.noA << " " << C.noV << "|" << xfStr(C.xf) << "\n"; }
    }
    const std::string s = o.str(); FILE* f = _wfopen(p.c_str(), L"wb"); if (!f) return false; fwrite(s.data(), 1, s.size(), f); fclose(f); return true;
  }
  bool load(const std::wstring& p) {
    FILE* f = _wfopen(p.c_str(), L"rb"); if (!f) return false; std::string s; char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f);
    if (s.rfind("MS2", 0) != 0) return false;
    std::vector<Layer> ls; Comp c2; std::istringstream in(s); std::string line;
    auto split = [](const std::string& l) { std::vector<std::string> v; size_t a = 0, k; while ((k = l.find('|', a)) != std::string::npos) { v.push_back(l.substr(a, k - a)); a = k + 1; } v.push_back(l.substr(a)); return v; };
    while (std::getline(in, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      auto v = split(line); if (v.empty()) continue;
      if (v[0] == "comp" && v.size() >= 3) { sscanf(v[1].c_str(), "%d %d %f %f %f", &c2.W, &c2.H, &c2.master, &c2.vol, &c2.speed); xfRead(v[2], c2.xf); }
      else if (v[0] == "layer" && v.size() >= 4) { Layer L; L.name = v[1]; int mu = 0, by = 0; sscanf(v[2].c_str(), "%f %f %d %d %d %d %f", &L.op, &L.vol, &mu, &by, &L.blend, &L.trans, &L.tdur); L.mute = mu; L.bypass = by; xfRead(v[3], L.xf); ls.push_back(L); }
      else if (v[0] == "clip" && v.size() >= 5 && !ls.empty()) { const int col = atoi(v[1].c_str()); if (col < 0 || col >= COLS) continue; Clip C; int na = 0, nv = 0;
        sscanf(v[3].c_str(), "%f %f %f %d %d %d %d %d %d", &C.op, &C.speed, &C.vol, &C.dir, &C.loop, &C.fit, &C.blend, &na, &nv); C.noA = na; C.noV = nv; xfRead(v[4], C.xf);
        C.media = addFile(wd(v[2])); ls.back().cells[col] = C; }
    }
    if (ls.empty()) return false;
    c2.W = std::max(16, std::min(8192, c2.W)); c2.H = std::max(16, std::min(8192, c2.H));
    layers = ls; cmp = c2; selL = 0; selC = -1; compPath = p; return true;
  }
  void newComp() { layers.clear(); cmp = Comp(); for (int i = 0; i < 3; i++) addLayer(); selL = 0; selC = -1; compPath.clear(); }
};
App A;

// ───────── окно ─────────
void resizeRT() {
  A.rtv.Reset(); RECT r; GetClientRect(A.hwnd, &r);
  A.sc->ResizeBuffers(0, std::max(1L, r.right - r.left), std::max(1L, r.bottom - r.top), DXGI_FORMAT_UNKNOWN, 0);
  ComPtr<ID3D11Texture2D> bb; A.sc->GetBuffer(0, IID_PPV_ARGS(&bb)); A.dev->CreateRenderTargetView(bb.Get(), nullptr, &A.rtv);
}
LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  if (ImGui_ImplWin32_WndProcHandler(h, msg, wp, lp)) return 1;
  switch (msg) {
    case WM_SIZE: if (A.sc && wp != SIZE_MINIMIZED) resizeRT(); return 0;
    case WM_DROPFILES: { HDROP d = (HDROP)wp; const UINT n = DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0); for (UINT i = 0; i < n; i++) { wchar_t p[MAX_PATH * 4]; DragQueryFileW(d, i, p, MAX_PATH * 4); A.addFile(p); } DragFinish(d); return 0; }
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU) return 0; break;
    case WM_CLOSE: if (!A.selftest) A.save(dataDir() + L"last.ms2"); break;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}
bool createDevice() {
  DXGI_SWAP_CHAIN_DESC1 sd = {}; sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.SampleDesc.Count = 1; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount = 2; sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  const D3D_FEATURE_LEVEL fl[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
  for (int pass = 0; pass < 2; pass++) {
    const D3D_DRIVER_TYPE dt = pass == 0 ? D3D_DRIVER_TYPE_HARDWARE : D3D_DRIVER_TYPE_WARP;
    if (FAILED(D3D11CreateDevice(nullptr, dt, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, fl, 2, D3D11_SDK_VERSION, &A.dev, nullptr, &A.ctx))) continue;
    ComPtr<IDXGIDevice> dd; ComPtr<IDXGIAdapter> ad; ComPtr<IDXGIFactory2> f;
    A.dev.As(&dd); dd->GetAdapter(&ad); ad->GetParent(IID_PPV_ARGS(&f));
    DXGI_ADAPTER_DESC desc; ad->GetDesc(&desc); A.adapter = u8(desc.Description); A.warp = pass == 1;
    if (SUCCEEDED(f->CreateSwapChainForHwnd(A.dev.Get(), A.hwnd, &sd, nullptr, nullptr, &A.sc))) { f->MakeWindowAssociation(A.hwnd, DXGI_MWA_NO_ALT_ENTER); resizeRT(); return true; }
    A.dev.Reset(); A.ctx.Reset();
  }
  return false;
}

// ───────── вид ─────────
const ImVec4 kBlue(0.16f, 0.42f, 0.85f, 1), kBlueH(0.24f, 0.52f, 0.95f, 1);
void style() {
  ImGuiStyle& s = ImGui::GetStyle(); ImGui::StyleColorsDark();
  s.WindowRounding = 2; s.FrameRounding = 2; s.TabRounding = 2; s.FramePadding = ImVec2(6, 3); s.ItemSpacing = ImVec2(6, 4); s.WindowPadding = ImVec2(6, 6); s.IndentSpacing = 14;
  ImVec4* c = s.Colors; const ImVec4 bg(0.07f, 0.075f, 0.085f, 1), panel(0.10f, 0.105f, 0.12f, 1);
  c[ImGuiCol_WindowBg] = panel; c[ImGuiCol_ChildBg] = bg; c[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.09f, 0.1f, 0.98f); c[ImGuiCol_MenuBarBg] = bg;
  c[ImGuiCol_TitleBg] = bg; c[ImGuiCol_TitleBgActive] = ImVec4(0.11f, 0.2f, 0.35f, 1); c[ImGuiCol_Tab] = bg; c[ImGuiCol_TabSelected] = ImVec4(0.11f, 0.24f, 0.43f, 1); c[ImGuiCol_TabHovered] = kBlueH;
  c[ImGuiCol_Button] = ImVec4(0.17f, 0.18f, 0.2f, 1); c[ImGuiCol_ButtonHovered] = ImVec4(0.22f, 0.3f, 0.45f, 1); c[ImGuiCol_ButtonActive] = kBlue;
  c[ImGuiCol_FrameBg] = ImVec4(0.14f, 0.15f, 0.17f, 1); c[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.22f, 0.3f, 1); c[ImGuiCol_SliderGrab] = kBlue; c[ImGuiCol_SliderGrabActive] = kBlueH; c[ImGuiCol_CheckMark] = kBlueH;
  c[ImGuiCol_Header] = ImVec4(0.11f, 0.24f, 0.43f, 1); c[ImGuiCol_HeaderHovered] = ImVec4(0.16f, 0.32f, 0.55f, 1); c[ImGuiCol_HeaderActive] = kBlue; c[ImGuiCol_DockingPreview] = kBlue;
}
void layoutOnce(ImGuiID ds) {
  static bool done = false; if (done) return; done = true;
  if (ImGui::DockBuilderGetNode(ds) && ImGui::DockBuilderGetNode(ds)->IsSplitNode()) return;
  ImGui::DockBuilderRemoveNode(ds); ImGui::DockBuilderAddNode(ds, ImGuiDockNodeFlags_DockSpace); ImGui::DockBuilderSetNodeSize(ds, ImGui::GetMainViewport()->Size);
  ImGuiID top, bottom; ImGui::DockBuilderSplitNode(ds, ImGuiDir_Up, 0.5f, &top, &bottom);
  ImGuiID right, left; ImGui::DockBuilderSplitNode(bottom, ImGuiDir_Right, 0.4f, &right, &left);
  ImGuiID lprop, lfiles; ImGui::DockBuilderSplitNode(left, ImGuiDir_Left, 0.55f, &lprop, &lfiles);
  ImGui::DockBuilderDockWindow("Сетка клипов", top); ImGui::DockBuilderDockWindow("Монитор композиции", right);
  ImGui::DockBuilderDockWindow("Клип", lprop); ImGui::DockBuilderDockWindow("Слой", lprop); ImGui::DockBuilderDockWindow("Композиция", lprop);
  ImGui::DockBuilderDockWindow("Файлы", lfiles);
  ImGui::DockBuilderFinish(ds);
}
/** Число: тянуть мышью, колесо, двойной щелчок/Ctrl+щелчок — ввести. */
bool num(const char* label, float* v, float speed, float mn, float mx, const char* fmt, float wheelStep = 0) {
  bool ch = ImGui::DragFloat(label, v, speed, mn, mx, fmt, ImGuiSliderFlags_AlwaysClamp);
  if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0) { const float st = wheelStep > 0 ? wheelStep : speed * 10; *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * st * (ImGui::GetIO().KeyShift ? 0.1f : ImGui::GetIO().KeyAlt ? 10.f : 1.f))); ch = true; }
  return ch;
}
bool pct(const char* label, float* v, float mx = 1) { float p = *v * 100; if (num(label, &p, 0.5f, 0, mx * 100, "%.0f %%", 1)) { *v = p / 100; return true; } return false; }
void xfUI(Xf& x) {
  ImGui::PushID(&x);
  if (ImGui::TreeNodeEx("Трансформация", ImGuiTreeNodeFlags_DefaultOpen)) {
    num("Позиция X", &x.tx, 1, -8000, 8000, "%.0f"); num("Позиция Y", &x.ty, 1, -8000, 8000, "%.0f");
    pct("Масштаб", &x.sc, 10);
    if (ImGui::TreeNode("Масштаб Ш / В")) { pct("Ширина", &x.scw, 10); pct("Высота", &x.sch, 10); ImGui::TreePop(); }
    num("Поворот Z", &x.rot, 0.5f, -3600, 3600, "%.1f°");
    if (ImGui::TreeNode("Поворот X / Y")) { num("Поворот X", &x.rx, 0.5f, -180, 180, "%.1f°"); num("Поворот Y", &x.ry, 0.5f, -180, 180, "%.1f°"); ImGui::TreePop(); }
    if (ImGui::TreeNode("Привязка")) { num("Привязка X", &x.ax, 1, -8000, 8000, "%.0f"); num("Привязка Y", &x.ay, 1, -8000, 8000, "%.0f"); ImGui::TreePop(); }
    if (ImGui::SmallButton("Сбросить")) x = Xf();
    ImGui::TreePop();
  }
  ImGui::PopID();
}
void openFiles() {
  std::vector<wchar_t> buf(65536, 0); OPENFILENAMEW of = {sizeof of}; of.hwndOwner = A.hwnd; of.lpstrFile = buf.data(); of.nMaxFile = DWORD(buf.size());
  of.lpstrFilter = L"Видео\0*.mov;*.mp4;*.avi;*.mkv;*.webm;*.mxf;*.m4v\0Все файлы\0*.*\0"; of.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST;
  if (!GetOpenFileNameW(&of)) return;
  std::wstring dir = buf.data(); const wchar_t* p = buf.data() + dir.size() + 1;
  if (!*p) { A.addFile(dir); return; }
  while (*p) { A.addFile(dir + L"\\" + p); p += wcslen(p) + 1; }
}
void compDialog(bool saveAs) {
  wchar_t buf[MAX_PATH * 2] = {0}; if (!A.compPath.empty()) wcsncpy(buf, A.compPath.c_str(), MAX_PATH * 2 - 1);
  OPENFILENAMEW of = {sizeof of}; of.hwndOwner = A.hwnd; of.lpstrFile = buf; of.nMaxFile = MAX_PATH * 2; of.lpstrFilter = L"Композиция Медиасервера 2\0*.ms2\0"; of.lpstrDefExt = L"ms2";
  if (saveAs) { of.Flags = OFN_OVERWRITEPROMPT; if (GetSaveFileNameW(&of)) { if (A.save(buf)) { A.compPath = buf; A.status = "Сохранено"; } else A.status = "Не удалось сохранить"; } }
  else { of.Flags = OFN_FILEMUSTEXIST; if (GetOpenFileNameW(&of)) A.status = A.load(buf) ? "Открыто" : "Не удалось открыть"; }
}

void uiGrid() {
  ImGui::Begin("Сетка клипов");
  if (ImGui::Button("+ Слой")) A.addLayer();
  ImGui::SameLine(); if (ImGui::Button("■ Стоп всё")) for (int i = 0; i < (int)A.layers.size(); i++) A.stopLayer(i);
  ImGui::SameLine(); ImGui::SetNextItemWidth(130); pct("Мастер", &A.cmp.master);
  ImGui::SameLine(); ImGui::SetNextItemWidth(130); pct("Громкость", &A.cmp.vol);
  const float cw = std::max(90.f, (ImGui::GetContentRegionAvail().x - 200) / COLS - 6), chh = cw * 9 / 16;
  if (ImGui::BeginTable("grid", COLS + 1, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_ScrollY)) {
    ImGui::TableSetupColumn("слой", ImGuiTableColumnFlags_WidthFixed, 190);
    for (int c = 0; c < COLS; c++) ImGui::TableSetupColumn(("##c" + std::to_string(c)).c_str(), ImGuiTableColumnFlags_WidthFixed, cw);
    ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0); ImGui::TextDisabled("Колонки");
    for (int c = 0; c < COLS; c++) { ImGui::TableSetColumnIndex(c + 1); ImGui::PushID(1000 + c); if (ImGui::Button(("▶ " + std::to_string(c + 1)).c_str(), ImVec2(cw, 0))) A.triggerColumn(c); ImGui::PopID(); }
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (int li = 0; li < (int)A.layers.size(); li++) {
      Layer& L = A.layers[li]; ImGui::PushID(li);
      ImGui::TableNextRow(0, chh + 8); ImGui::TableSetColumnIndex(0);
      const bool sel = A.selL == li && A.selC < 0;
      if (ImGui::Selectable((L.name + "##ln").c_str(), sel || A.selL == li, 0, ImVec2(120, 0))) { A.selL = li; A.selC = -1; ImGui::SetWindowFocus("Слой"); }
      ImGui::SameLine(); if (ImGui::SmallButton("✕")) A.stopLayer(li);
      ImGui::SetNextItemWidth(180); pct("##op", &L.op);
      ImGui::Checkbox("B", &L.bypass); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Обход: слой не выводится");
      ImGui::SameLine(); ImGui::Checkbox("S", &L.solo); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Соло: выводятся только такие слои");
      ImGui::SameLine(); ImGui::Checkbox("M", &L.mute); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Без звука");
      for (int c = 0; c < COLS; c++) {
        ImGui::TableSetColumnIndex(c + 1); ImGui::PushID(c);
        Clip& C = L.cells[c]; auto m = C.media >= 0 ? A.byId(C.media) : nullptr; const bool act = L.active == c, isSel = A.selL == li && A.selC == c;
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("cell", ImVec2(cw, chh));
        const bool hov = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && m) { if (ImGui::GetIO().KeyCtrl) { A.selL = li; A.selC = c; } else A.trigger(li, c); }
        dl->AddRectFilled(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(24, 26, 30, 255), 3);
        if (m) { if (auto t = A.thumbTex(*m)) dl->AddImage((ImTextureID)(intptr_t)t, p0, ImVec2(p0.x + cw, p0.y + chh));
          dl->AddRectFilled(ImVec2(p0.x, p0.y + chh - 18), ImVec2(p0.x + cw, p0.y + chh), IM_COL32(0, 0, 0, 170));
          dl->PushClipRect(p0, ImVec2(p0.x + cw, p0.y + chh), true);
          dl->AddText(ImVec2(p0.x + 4, p0.y + chh - 17), IM_COL32(235, 238, 242, 255), m->ready ? (m->err.empty() ? m->name.c_str() : m->err.c_str()) : "читаю…");
          dl->PopClipRect();
          if (act) { const double ps = A.posOf(L.curId); if (ps >= 0) dl->AddRectFilled(ImVec2(p0.x, p0.y + chh - 3), ImVec2(p0.x + float(cw * ps), p0.y + chh), IM_COL32(106, 174, 255, 255)); } }
        if (act) dl->AddRect(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(64, 140, 255, 255), 3, 0, 2.5f);
        else if (isSel) dl->AddRect(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(200, 200, 210, 200), 3, 0, 1.5f);
        else if (hov) dl->AddRect(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(90, 100, 120, 255), 3);
        if (m && hov) ImGui::SetTooltip("%s\n%s · %dx%d · %.2f к/с · %s%s\nЩелчок — запустить, Ctrl+щелчок — выбрать", m->name.c_str(), m->codec.c_str(), m->w, m->h, m->fps, fmtTime(m->dur).c_str(), m->audio ? " · звук" : "");
        if (ImGui::BeginDragDropTarget()) {
          if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("MEDIA")) { L.cells[c] = Clip(); L.cells[c].media = *(const int*)p->Data; A.selL = li; A.selC = c; }
          if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("CELL")) { const int* s = (const int*)p->Data; if (s[0] != li || s[1] != c) { Clip t = A.layers[s[0]].cells[s[1]]; if (ImGui::GetIO().KeyCtrl) L.cells[c] = t; else { A.layers[s[0]].cells[s[1]] = L.cells[c]; L.cells[c] = t; } } }
          ImGui::EndDragDropTarget(); }
        if (m && ImGui::BeginDragDropSource()) { int s[2] = {li, c}; ImGui::SetDragDropPayload("CELL", s, sizeof s); ImGui::TextUnformatted(m->name.c_str()); ImGui::TextDisabled("Ctrl — копия"); ImGui::EndDragDropSource(); }
        if (m && ImGui::BeginPopupContextItem("cellmenu")) { if (ImGui::MenuItem("Убрать клип")) { if (act) A.stopLayer(li); C = Clip(); } ImGui::EndPopup(); }
        ImGui::PopID();
      }
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
  ImGui::End();
}
void uiClip() {
  ImGui::Begin("Клип");
  if (A.selL < 0 || A.selL >= (int)A.layers.size() || A.selC < 0) { ImGui::TextDisabled("Выберите клип в сетке (щелчок или Ctrl+щелчок)"); ImGui::End(); return; }
  Layer& L = A.layers[A.selL]; Clip& C = L.cells[A.selC]; auto m = C.media >= 0 ? A.byId(C.media) : nullptr;
  if (!m) { ImGui::TextDisabled("В ячейке нет клипа"); ImGui::End(); return; }
  if (auto t = A.thumbTex(*m)) { ImGui::Image((ImTextureID)(intptr_t)t, ImVec2(96, 54)); ImGui::SameLine(); }
  ImGui::BeginGroup(); ImGui::TextUnformatted(m->name.c_str()); ImGui::TextDisabled("%s · %dx%d · %.2f к/с · %s", m->codec.c_str(), m->w, m->h, m->fps, fmtTime(m->dur).c_str()); ImGui::TextDisabled("%s · колонка %d", L.name.c_str(), A.selC + 1); ImGui::EndGroup();
  if (ImGui::CollapsingHeader("Транспорт", ImGuiTreeNodeFlags_DefaultOpen)) {
    auto db = [&](const char* t, int d) { const bool on = C.dir == d; if (on) ImGui::PushStyleColor(ImGuiCol_Button, kBlue); if (ImGui::Button(t, ImVec2(44, 0))) C.dir = d; if (on) ImGui::PopStyleColor(); };
    db("◀", -1); ImGui::SameLine(); db("❚❚", 0); ImGui::SameLine(); db("▶", 1);
    pct("Скорость", &C.speed, 10);
    ImGui::Combo("Цикл", &C.loop, kLoop, 3);
  }
  if (ImGui::CollapsingHeader("Видео", ImGuiTreeNodeFlags_DefaultOpen)) {
    ImGui::Checkbox("Убрать видео", &C.noV);
    pct("Прозрачность", &C.op);
    ImGui::Combo("Наложение", &C.blend, kBlend, 6);
    ImGui::Combo("Размер", &C.fit, kFit, 4);
    xfUI(C.xf);
  }
  if (m->audio && ImGui::CollapsingHeader("Аудио", ImGuiTreeNodeFlags_DefaultOpen)) { ImGui::Checkbox("Убрать звук", &C.noA); pct("Громкость##a", &C.vol, 2); }
  ImGui::End();
}
void uiLayer() {
  ImGui::Begin("Слой");
  if (A.selL < 0 || A.selL >= (int)A.layers.size()) { ImGui::TextDisabled("Выберите слой"); ImGui::End(); return; }
  Layer& L = A.layers[A.selL];
  char nm[128]; snprintf(nm, sizeof nm, "%s", L.name.c_str()); if (ImGui::InputText("Имя", nm, sizeof nm)) L.name = nm;
  if (ImGui::CollapsingHeader("Слой", ImGuiTreeNodeFlags_DefaultOpen)) {
    pct("Прозрачность##l", &L.op); ImGui::Combo("Наложение##l", &L.blend, kBlend, 6);
    ImGui::Checkbox("Обход", &L.bypass); ImGui::SameLine(); ImGui::Checkbox("Соло", &L.solo); ImGui::SameLine(); ImGui::Checkbox("Без звука", &L.mute);
  }
  if (ImGui::CollapsingHeader("Аудио##l", ImGuiTreeNodeFlags_DefaultOpen)) pct("Громкость##l", &L.vol, 2);
  if (ImGui::CollapsingHeader("Переход", ImGuiTreeNodeFlags_DefaultOpen)) { const char* tr[] = {"Резкий", "Наплыв"}; ImGui::Combo("Переход", &L.trans, tr, 2); if (L.trans == 1) num("Длительность", &L.tdur, 0.01f, 0.05f, 10, "%.2f с", 0.1f); }
  if (ImGui::CollapsingHeader("Видео##l", ImGuiTreeNodeFlags_DefaultOpen)) xfUI(L.xf);
  ImGui::Separator();
  if (ImGui::Button("Слой вверх") && A.selL > 0) { std::swap(A.layers[A.selL], A.layers[A.selL - 1]); A.selL--; }
  ImGui::SameLine(); if (ImGui::Button("Слой вниз") && A.selL + 1 < (int)A.layers.size()) { std::swap(A.layers[A.selL], A.layers[A.selL + 1]); A.selL++; }
  ImGui::SameLine(); if (ImGui::Button("Удалить слой") && A.layers.size() > 1) { A.stopLayer(A.selL); A.layers.erase(A.layers.begin() + A.selL); A.selL = std::min(A.selL, (int)A.layers.size() - 1); A.selC = -1; }
  ImGui::End();
}
void uiComp() {
  ImGui::Begin("Композиция");
  if (ImGui::CollapsingHeader("Размер", ImGuiTreeNodeFlags_DefaultOpen)) {
    int wh[2] = {A.cmp.W, A.cmp.H}; if (ImGui::InputInt2("Ш × В", wh)) { A.cmp.W = std::max(16, std::min(8192, wh[0])); A.cmp.H = std::max(16, std::min(8192, wh[1])); }
    const int pr[][2] = {{1920, 1080}, {3840, 2160}, {1280, 720}, {1080, 1920}};
    for (auto& p : pr) { ImGui::SameLine(); char b[32]; snprintf(b, sizeof b, "%d×%d", p[0], p[1]); if (ImGui::SmallButton(b)) { A.cmp.W = p[0]; A.cmp.H = p[1]; } }
  }
  if (ImGui::CollapsingHeader("Композиция", ImGuiTreeNodeFlags_DefaultOpen)) { pct("Мастер##c", &A.cmp.master); pct("Скорость##c", &A.cmp.speed, 10); }
  if (ImGui::CollapsingHeader("Аудио##c", ImGuiTreeNodeFlags_DefaultOpen)) pct("Громкость##c", &A.cmp.vol, 2);
  if (ImGui::CollapsingHeader("Видео##c", ImGuiTreeNodeFlags_DefaultOpen)) xfUI(A.cmp.xf);
  ImGui::End();
}
void uiMonitor() {
  ImGui::Begin("Монитор композиции");
  const ImVec2 av = ImGui::GetContentRegionAvail(); const float k = std::min(av.x / A.cmp.W, (av.y - 4) / A.cmp.H);
  if (k > 0 && A.comp.outSrv()) { const ImVec2 sz(A.cmp.W * k, A.cmp.H * k); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (av.x - sz.x) / 2); ImGui::Image((ImTextureID)(intptr_t)A.comp.outSrv(), sz); }
  ImGui::End();
}
void uiFiles() {
  ImGui::Begin("Файлы");
  if (ImGui::Button("Добавить файлы…")) openFiles();
  ImGui::SameLine(); ImGui::TextDisabled("перетащите файлы в окно, клип — мышью в ячейку");
  std::vector<std::shared_ptr<Media>> list; { std::lock_guard<std::mutex> l(A.mm); list = A.media; }
  if (ImGui::BeginTable("files", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable)) {
    ImGui::TableSetupColumn("Клип", ImGuiTableColumnFlags_WidthStretch); ImGui::TableSetupColumn("Кодек"); ImGui::TableSetupColumn("Размер"); ImGui::TableSetupColumn("Длит."); ImGui::TableHeadersRow();
    for (auto& m : list) {
      ImGui::TableNextRow(0, 38); ImGui::TableSetColumnIndex(0); ImGui::PushID(m->id);
      if (auto t = A.thumbTex(*m)) { ImGui::Image((ImTextureID)(intptr_t)t, ImVec2(60, 34)); ImGui::SameLine(); }
      ImGui::Selectable(m->name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns, ImVec2(0, 34));
      if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("MEDIA", &m->id, sizeof(int)); ImGui::TextUnformatted(m->name.c_str()); ImGui::EndDragDropSource(); }
      ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(!m->ready ? "…" : !m->err.empty() ? m->err.c_str() : m->codec.c_str());
      ImGui::TableSetColumnIndex(2); if (m->w) ImGui::Text("%dx%d", m->w, m->h);
      ImGui::TableSetColumnIndex(3); ImGui::TextUnformatted(fmtTime(m->dur).c_str());
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
  ImGui::End();
}
void uiStatus() {
  ImGuiViewport* vp = ImGui::GetMainViewport(); const float h = ImGui::GetFrameHeight();
  ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y - h)); ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, h));
  ImGui::Begin("##status", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
  ImGui::Text("%.0f к/с · сведение %.2f мс · %dx%d · %s%s · звук: %s", ImGui::GetIO().Framerate, A.renderMs, A.cmp.W, A.cmp.H, A.adapter.c_str(), A.warp ? " (программно)" : "", A.aout.running() ? A.aout.dev.c_str() : "нет");
  if (!A.status.empty()) { ImGui::SameLine(); ImGui::TextDisabled(" · %s", A.status.c_str()); }
  if (!A.lastErr.empty()) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), " · %s", A.lastErr.c_str()); }
  ImGui::End();
}

// ───────── самопроверка: клипы, колонка, наплыв, свойства, сохранение ─────────
void selftestStep() {
  if (!A.selftest) return;
  A.stFrame++;
  auto meanX = [](const std::vector<uint8_t>& px, int W, int H) { double sx = 0, n = 0; for (int y = H / 4; y < H * 3 / 4; y += 8) for (int x = 0; x < W; x += 4) { const uint8_t* p = &px[(size_t(y) * W + x) * 4]; if (p[0] + p[1] + p[2] > 60) { sx += x; n++; } } return n ? sx / n : -1.0; };
  static double lit0 = 0, x0 = -1, x1 = -1; static bool saved = false, loaded = false;
  if (A.stPhase == 0) {
    int n = 0;
    for (const wchar_t* pat : {L"\\*.mov", L"\\*.mp4"}) { WIN32_FIND_DATAW fd; HANDLE f = FindFirstFileW((A.stDir + pat).c_str(), &fd);
      if (f != INVALID_HANDLE_VALUE) { do { if (n < 3) { A.addFile(A.stDir + L"\\" + fd.cFileName); n++; } } while (FindNextFileW(f, &fd)); FindClose(f); } }
    A.stPhase = 1; return;
  }
  if (A.stPhase == 1) {
    std::vector<std::shared_ptr<Media>> l; { std::lock_guard<std::mutex> g(A.mm); l = A.media; }
    bool all = !l.empty(); for (auto& m : l) all = all && m->ready; if (!all && A.stFrame < 900) return;
    for (size_t i = 0; i < l.size() && i < A.layers.size(); i++) { A.layers[i].cells[0].media = l[i]->id; A.layers[i].cells[1].media = l[(i + 1) % l.size()]->id; A.layers[i].trans = 1; A.layers[i].tdur = 0.5f; }
    A.triggerColumn(0); A.stPhase = 2; A.stFrame = 0; return;
  }
  std::vector<uint8_t> px; const int W = A.cmp.W, H = A.cmp.H;
  if (A.stPhase == 2 && A.stFrame >= 90) {  // кадр есть → сдвиг клипа верхнего слоя на +400 по X
    A.comp.readback(A.comp.out(), px); long lit = 0, tot = 0; for (size_t i = 0; i < px.size(); i += 4 * 97) { tot++; if (px[i] + px[i + 1] + px[i + 2] > 30) lit++; } lit0 = tot ? double(lit) / tot : 0;
    for (auto& L : A.layers) L.cells[0].fit = 3;  // исходный размер — чтобы сдвиг был виден
    A.comp.readback(A.comp.out(), px); x0 = meanX(px, W, H);
    for (auto& L : A.layers) L.cells[0].xf.tx = 400;
    A.stPhase = 3; A.stFrame = 0; return;
  }
  if (A.stPhase == 3 && A.stFrame >= 30) { A.comp.readback(A.comp.out(), px); x1 = meanX(px, W, H); A.triggerColumn(1); A.stPhase = 4; A.stFrame = 0; return; }  // и наплыв на колонку 2
  if (A.stPhase == 4 && A.stFrame >= 60) {
    const std::wstring p = dataDir() + L"selftest.ms2"; saved = A.save(p); const size_t nl = A.layers.size(); A.newComp(); loaded = A.load(p) && A.layers.size() == nl && A.layers[0].cells[0].xf.tx == 400;
    long lit = 0, tot = 0; A.comp.readback(A.comp.out(), px); for (size_t i = 0; i < px.size(); i += 4 * 97) { tot++; if (px[i] + px[i + 1] + px[i + 2] > 30) lit++; }
    std::string files; { std::lock_guard<std::mutex> g(A.mm); for (auto& m : A.media) files += "{\"имя\":\"" + m->name + "\",\"кодек\":\"" + m->codec + "\",\"свой\":" + (m->own ? "true" : "false") + ",\"миниатюра\":" + (m->thumb.size() == size_t(TW * TH * 4) ? "true" : "false") + ",\"err\":\"" + m->err + "\"},"; }
    if (!files.empty()) files.pop_back();
    const bool moved = x0 > 0 && x1 > 0 && x1 - x0 > 100;
    const bool ok = lit0 > 0.1 && moved && saved && loaded && tot && lit > tot / 20;
    char b[1024]; snprintf(b, sizeof b, "{\"ok\":%s,\"кадров_в_секунду\":%.1f,\"сведение_мс\":%.3f,\"кадр_есть\":%.2f,\"сдвиг_x\":[%.0f,%.0f],\"после_наплыва\":%.2f,\"сохранено\":%s,\"открыто\":%s,\"видеокарта\":\"%s\",\"ошибка\":\"%s\",\"файлы\":[",
      ok ? "true" : "false", ImGui::GetIO().Framerate, A.renderMs, lit0, x0, x1, tot ? double(lit) / tot : 0, saved ? "true" : "false", loaded ? "true" : "false", A.adapter.c_str(), A.lastErr.c_str());
    const std::string rep = std::string(b) + files + "]}";
    FILE* f = _wfopen(A.stOut.c_str(), L"wb"); if (f) { fwrite(rep.data(), 1, rep.size(), f); fclose(f); }
    PostQuitMessage(0); A.stPhase = 9;
  }
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  int argc = 0; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  if (argc >= 4 && std::wstring(argv[1]) == L"--selftest") { A.selftest = true; A.stDir = argv[2]; A.stOut = argv[3]; }
  ImGui_ImplWin32_EnableDpiAwareness();
  WNDCLASSEXW wc = {sizeof wc, CS_CLASSDC, WndProc, 0, 0, hi, LoadIconW(hi, L"IDI_APP"), LoadCursorW(nullptr, IDC_ARROW), nullptr, nullptr, L"Mediaserver2", nullptr};
  RegisterClassExW(&wc);
  A.hwnd = CreateWindowW(L"Mediaserver2", L"Медиасервер 2", WS_OVERLAPPEDWINDOW, 100, 100, 1600, 900, nullptr, nullptr, hi, nullptr);
  if (!createDevice()) { MessageBoxW(A.hwnd, L"Не удалось запустить Direct3D 11", L"Медиасервер 2", MB_ICONERROR); return 1; }
  ShowWindow(A.hwnd, A.selftest ? SW_SHOWNORMAL : SW_SHOWMAXIMIZED); UpdateWindow(A.hwnd); DragAcceptFiles(A.hwnd, TRUE);

  IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard;
  static std::string ini = u8(dataDir()) + "layout.ini"; io.IniFilename = A.selftest ? nullptr : ini.c_str();
  { const float dpi = ImGui_ImplWin32_GetDpiScaleForHwnd(A.hwnd); ImFont* f = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.f * dpi);
    if (f) { static ImFontConfig c; c.MergeMode = true; io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\seguisym.ttf", 16.f * dpi, &c); }
    ImGui::GetStyle().ScaleAllSizes(dpi); }
  style();
  ImGui_ImplWin32_Init(A.hwnd); ImGui_ImplDX11_Init(A.dev.Get(), A.ctx.Get());

  { const std::wstring ff = exeDir() + L"ffmpeg\\ffmpeg.exe"; if (GetFileAttributesW(ff.c_str()) != INVALID_FILE_ATTRIBUTES) A.ffmpeg = u8(ff); }
  A.core.ffmpeg = A.ffmpeg; A.core.tickSec = 1.0 / 60; A.core.cacheBytes = size_t(512) << 20;
  if (!A.comp.init(A.dev.Get(), A.ctx.Get())) { MessageBoxW(A.hwnd, wd("Композитор не запустился: " + A.comp.err).c_str(), L"Медиасервер 2", MB_ICONERROR); return 1; }
  A.amix.clockOf = [](int id, ms::LayerClock& c) { return A.core.clock(id, c); };
  A.aout.fill = [](float* o, int n, int sr, double t0) { A.amix.mix(o, n, sr, t0); };
  A.aout.now = [] { return A.core.now(); };
  A.aout.start("");
  if (A.selftest || !A.load(dataDir() + L"last.ms2")) A.newComp();

  bool run = true;
  while (run) {
    MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); if (msg.message == WM_QUIT) run = false; }
    if (!run) break;
    A.syncEngine(); A.renderEngine();
    ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
    if (ImGui::BeginMainMenuBar()) {
      if (ImGui::BeginMenu("Файл")) {
        if (ImGui::MenuItem("Новая композиция")) A.newComp();
        if (ImGui::MenuItem("Открыть композицию…")) compDialog(false);
        if (ImGui::MenuItem("Сохранить композицию как…")) compDialog(true);
        ImGui::Separator(); if (ImGui::MenuItem("Добавить файлы…")) openFiles();
        ImGui::Separator(); if (ImGui::MenuItem("Выход")) SendMessageW(A.hwnd, WM_CLOSE, 0, 0);
        ImGui::EndMenu(); }
      if (ImGui::BeginMenu("Композиция")) { if (ImGui::MenuItem("Добавить слой")) A.addLayer(); if (ImGui::MenuItem("Остановить все слои")) for (int i = 0; i < (int)A.layers.size(); i++) A.stopLayer(i); ImGui::EndMenu(); }
      ImGui::EndMainMenuBar();
    }
    const ImGuiID ds = ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport()); layoutOnce(ds);
    uiGrid(); uiClip(); uiLayer(); uiComp(); uiMonitor(); uiFiles(); uiStatus();
    selftestStep();
    ImGui::Render();
    const float clr[4] = {0.05f, 0.05f, 0.06f, 1};
    ID3D11RenderTargetView* rt = A.rtv.Get(); A.ctx->OMSetRenderTargets(1, &rt, nullptr); A.ctx->ClearRenderTargetView(rt, clr);
    RECT r; GetClientRect(A.hwnd, &r); D3D11_VIEWPORT vp = {0, 0, float(r.right), float(r.bottom), 0, 1}; A.ctx->RSSetViewports(1, &vp);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    A.sc->Present(1, 0);
  }
  A.aout.stop();
  ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
  return 0;
}
