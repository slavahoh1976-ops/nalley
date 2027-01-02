// Медиасервер 2 — нативная программа: интерфейс Dear ImGui и движок C++ в одном процессе (Direct3D 11).
// Этап 2: свойства клипа, слоя и композиции (как в Resolume), наплыв движком, миниатюры, сохранение композиции.
// Сборка: MSVC (build.bat). Самопроверка: Mediaserver2.exe --selftest <папка с клипами> <отчёт.json>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wincodec.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <deque>
#include <fstream>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include "skin.hpp"
#ifndef MS2_VERSION
#define MS2_VERSION "dev"
#endif

#include "core/d3dcomp.hpp"
#include "core/engine_core.hpp"
#include "core/fxrun.hpp"
#include "core/screen.hpp"
#include "core/rec.hpp"
#include "core/ndi.hpp"
#include "spout.hpp"
#include "calc.hpp"
#include "thumbx.hpp"
#include <functional>
#include "fxmeta.hpp"
#include "cgen.hpp"
#include "tc.hpp"
#include "anim.hpp"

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
std::string runCapture(const std::wstring& cmd, DWORD timeoutMs);
std::atomic<bool> gFfWarm{false}; std::atomic<int> gProbeN{0};  // ffmpeg прогрет; сколько файлов читается сейчас
namespace tcq { void stopAll(); }  // медиа-менеджер (transcode.hpp)
/** Камеры DirectShow (как ms-cams в 1.0.x): ffmpeg -list_devices. */
std::vector<std::string> listCams(const std::wstring& ff) {
  std::vector<std::string> out; if (ff.empty()) return out; const std::string e = runCapture(L"\"" + ff + L"\" -hide_banner -list_devices true -f dshow -i dummy", 6000);
  size_t p = 0; while (p < e.size()) { size_t n = e.find('\n', p); if (n == std::string::npos) n = e.size(); const std::string ln = e.substr(p, n - p); p = n + 1;
    if (ln.find("(video)") == std::string::npos) continue; const size_t a = ln.find('"'), b = a == std::string::npos ? a : ln.find('"', a + 1); if (b != std::string::npos) out.push_back(ln.substr(a + 1, b - a - 1)); }
  return out;
}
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
  int w = 0, h = 0; double fps = 25, dur = 0; bool alpha = false /*в файле есть прозрачность (не DXV/HAP — у тех своё)*/; std::string vdec /*«-c:v libvpx-vp9 » — альфа VP9/VP8 читается только им*/; bool own = false, audio = false, img = false /*картинка (PNG, JPG…): длина — «Цикл, с», как у генератора*/; std::vector<uint8_t> px /*картинка RGBA*/; ComPtr<ID3D11ShaderResourceView> full;
  std::string vinfo, ainfo /*как в Resolume: «DXV 3.0 Normal Quality, No Alpha», «aac, 48,000 кГц, стерео»*/; std::string wav; std::vector<uint8_t> thumb; ComPtr<ID3D11ShaderResourceView> tex; std::atomic<bool> ready{false}; bool lite = false /*только для браузера «Файлы»: миниатюра и сведения, без звука*/;
};
struct Xf { float tx = 0, ty = 0, ax = 0, ay = 0, rot = 0, sc = 1, scw = 1, sch = 1, rx = 0, ry = 0; };

// ───────── эффекты и генераторы (описания — fxmeta.hpp, из программы 1.0.x) ─────────
/** Значения параметров: по 4 числа на параметр (число / номер варианта / флажок — [0]; цвет — rgb). */
using PVals = std::vector<float>;
void hexTo(const char* h, float* c) { unsigned v = 0; if (h && h[0] == '#') sscanf(h + 1, "%x", &v); c[0] = ((v >> 16) & 255) / 255.f; c[1] = ((v >> 8) & 255) / 255.f; c[2] = (v & 255) / 255.f; c[3] = 1; }
std::vector<std::pair<std::string, std::string>> splitOpt(const char* s) {  // «ключ\tимя\n…»
  std::vector<std::pair<std::string, std::string>> r; std::string a(s ? s : ""); size_t p = 0;
  while (p < a.size()) { size_t e = a.find('\n', p); if (e == std::string::npos) e = a.size(); const std::string l = a.substr(p, e - p); const size_t t = l.find('\t'); r.push_back({l.substr(0, t), t == std::string::npos ? l : l.substr(t + 1)}); p = e + 1; }
  return r;
}
PVals defVals(const m2::PDef* par, int np) {
  PVals v(size_t(np) * 4, 0.f);
  for (int i = 0; i < np; i++) { const m2::PDef& q = par[i]; float* x = &v[size_t(i) * 4];
    if (q.t == 'c') hexTo(q.sdef, x);
    else if (q.t == 's') { auto o = splitOpt(q.opt); for (size_t k = 0; k < o.size(); k++) if (o[k].first == q.sdef) x[0] = float(k); }
    else x[0] = q.def; }
  return v;
}
/** Готовый вариант эффекта: «id=знач;…» поверх значений по умолчанию. */
void applyPreset(const m2::FxDef& D, const std::string& s, PVals& v) {
  size_t p = 0;
  while (p < s.size()) { size_t e = s.find(';', p); if (e == std::string::npos) e = s.size(); const std::string kv = s.substr(p, e - p); p = e + 1;
    const size_t q = kv.find('='); if (q == std::string::npos) continue; const std::string id = kv.substr(0, q), val = kv.substr(q + 1);
    for (int i = 0; i < D.np; i++) if (id == D.par[i].id) { float* x = &v[size_t(i) * 4]; const m2::PDef& P = D.par[i];
      if (P.t == 'c') hexTo(val.c_str(), x);
      else if (P.t == 's') { auto o = splitOpt(P.opt); for (size_t k = 0; k < o.size(); k++) if (o[k].first == val) x[0] = float(k); }
      else if (P.t == 'b') x[0] = val == "true" || val == "1" ? 1.f : 0.f;
      else x[0] = float(atof(val.c_str())); } }
}
std::vector<std::pair<std::string, std::string>> presetsOf(const m2::FxDef& D) { return splitOpt(D.pre); }
int fxByKey(const std::string& k) { for (int i = 0; i < m2::kFxN; i++) if (k == m2::kFx[i].k) return i; return -1; }
int genByName(const std::string& n) { for (int i = 0; i < m2::kGenN; i++) if (n == m2::kGen[i].n) return i; return -1; }
int fxSeq = 1;
struct FxInst { int def = 0; std::string id; PVals v; AnMap an; bool on = true; float mix = 1 /*сила эффекта 0..1*/; float sm[4] = {0, 0, 1, 0}; bool smInit = false;
  static FxInst make(int d) { FxInst f; f.def = d; f.id = "n" + std::to_string(fxSeq++); f.v = defVals(m2::kFx[d].par, m2::kFx[d].np); return f; } };
/** Параметры → описание для движка (как GLX.eng программы 1.0.x: числа по порядку, вариант — номер, флажок — 0/1, цвета — C0, C1). */
bool fxItem(FxInst& f, ms::FxItem& e) {
  if (!f.on || f.def < 0 || f.def >= m2::kFxN) return false;
  if (!strcmp(m2::kFx[f.def].st, "audio")) return false;  // звуковой эффект — в звуковой цепочке, не в видео
  const m2::FxDef& D = m2::kFx[f.def]; e = ms::FxItem(); e.k = D.key; e.id = f.id; e.st = D.st; e.notch = D.notch; e.diff = D.diff; e.sim = D.sim; e.KC = 1; e.mix = std::max(0.f, std::min(1.f, f.mix));
  int pi = 0, ci = 0; float val[16] = {0};
  for (int i = 0; i < D.np; i++) { const m2::PDef& q = D.par[i]; const float* x = &f.v[size_t(i) * 4]; const std::string id = q.id;
    if (id == "tl") e.tl = x[0]; else if (id == "gw") e.gw = x[0]; else if (id == "kc") e.KC = std::max(0.f, x[0]) / 100; else if (id == "on") e.on = x[0] > 0.5f; else if (id == "n") e.n = std::max(1, int(x[0]));
    if (id == "m" && q.t == 's') { auto o = splitOpt(q.opt); const int k = int(x[0]); e.effOnly = k >= 0 && k < (int)o.size() && o[k].first == "e"; }
    if (i < 16) val[i] = x[0];
    if (q.eng) continue;
    if (q.t == 'c') { float* C = ci == 0 ? e.C0 : ci == 1 ? e.C1 : nullptr; if (C) { C[0] = x[0]; C[1] = x[1]; C[2] = x[2]; C[3] = 1; } ci++; }
    else if (pi < 8) e.P[pi++] = x[0]; }
  if (e.k == "=addsub" && e.P[0] > 0.5f) for (int k = 0; k < 3; k++) e.C0[k] = 1 - e.C0[k];  // «вычесть» — инверсный цвет, как hexInv
  if (e.k == "smoothtr") {  // плавная трансформация: значения догоняют цель, как pre_ программы (x, y, масштаб, поворот, сглаживание)
    float tgt[4] = {0, 0, 100, 0}, smv = 0; for (int i = 0; i < D.np; i++) { const std::string id = D.par[i].id; const float v = f.v[size_t(i) * 4];
      if (id == "x") tgt[0] = v; else if (id == "y") tgt[1] = v; else if (id == "sc") tgt[2] = v; else if (id == "rt") tgt[3] = v; else if (id == "sm") smv = v; }
    if (!f.smInit) { for (int k = 0; k < 4; k++) f.sm[k] = tgt[k]; f.smInit = true; }
    const float k = 1 - smv / 100; for (int j = 0; j < 4; j++) { f.sm[j] += (tgt[j] - f.sm[j]) * k; e.P[j] = f.sm[j]; } e.P[4] = smv;
  }
  return true;
}
/** Параметры генератора → P, C0, C1 (то же правило). */
void genUni(int g, const PVals& v, float P[8], float C0[4], float C1[4]) {
  const m2::GenDef& G = m2::kGen[g]; int pi = 0, ci = 0; for (int k = 0; k < 8; k++) P[k] = 0; for (int k = 0; k < 4; k++) C0[k] = C1[k] = 0;
  for (int i = 0; i < G.np; i++) { const m2::PDef& q = G.par[i]; const float* x = &v[size_t(i) * 4]; if (q.eng) continue;
    if (q.t == 'c') { float* C = ci == 0 ? C0 : ci == 1 ? C1 : nullptr; if (C) { C[0] = x[0]; C[1] = x[1]; C[2] = x[2]; C[3] = 1; } ci++; } else if (pi < 8) P[pi++] = x[0]; }
}

int gDefTmode = 0, gDefTrig = 0, gDefTgt = 0;
constexpr int EXTC = 99999, EXTP = 99998, EXTB = 99997, EXTF = 99996;  /* EXTF — файл из «Файлов» в превью (двойной щелчок) */  // «чужой» клип в слое (цель «Выбранный слой») и он же в уходящем переходе  // «По умолчанию»: транспорт и стиль запуска новых клипов
struct Clip { int media = -1; int gen = -1; int cgen = -1; /* генератор с текстом (cgen.hpp) */ std::string ndi, cam /* камера DirectShow */; int rtr = -1 /* маршрутизатор: 0 слой, 1 ячейка, 2 композиция */, rtL = 0, rtC = 0; PVals gv; AnMap an; std::vector<std::string> gtx; float op = 1, speed = 1, vol = 1; int dir = 1 /*1 вперёд, −1 назад, 0 пауза*/, loop = 0, fit = -1 /*−1 — авторазмер слоя*/, blend = 0; bool noA = false, noV = false; Xf xf; std::vector<FxInst> fx;
  std::string name, tcv = "00:00:00:00"; bool tcOn = false; uint32_t color = 0; bool igncol = false, pers = false; int trig = gDefTrig /*0 обычный, 1 пианино, 2 переключатель*/; int ap = 0, aploops = 1, apt = -1 /*«Выбрать клип»: колонка*/, trans = 0 /*0 — решает слой, 1 — плавный, 2 — резкий*/, tmode = gDefTmode /*0 таймлайн, 1 BPM-синхро, 2 таймкод*/, beats = 16 /*BPM-синхро: клип растягивается на столько ударов*/, snap = 0 /*Beat Snap: 0 решает композиция, 1 нет, 2 удар, 3 такт*/, tgt = -1 /*цель: −1 как в композиции, 0 свой слой, 1 выбранный слой, 2 свободный*/; bool tcLink = false; /*«одинаковые»: начало клипа (ведёт ТС) и запуск по ТС — одно значение*/ std::string tco = "00:00:00:00" /*таймкод начала клипа (режим «Таймкод»)*/, thumbF /*своя миниатюра (PNG 160×90), «Миниатюра → Из текущего кадра»*/; ms::Trim trim /*обрезка: начало, конец, вырезы — секунды файла*/; float len = 10; bool chm[4] = {true, true, true, true};
  int ctk = -1; float ctd = -1;  // переход клипа (как Resolume): вид (−1 — решает слой) и длительность (−1 — решает слой)
  float pan = 0;  // панорама звука клипа (−1 левый … 1 правый), прибавляется к панораме слоя
  double cue[6] = {-1, -1, -1, -1, -1, -1};  // точки входа (Cue Points, как Resolume): −1 — не задана
  int tcTol = 2; bool tcFree = false;  // плейбек по ТС: допуск пропадания ТС, кадров; ТС пропал — клип идёт дальше
  int tgtEff() const { return tgt >= 0 ? tgt : gDefTgt; }
  bool empty() const { return media < 0 && gen < 0 && cgen < 0 && ndi.empty() && cam.empty() && rtr < 0; } };
// настройки «По умолчанию», «Общие», «Видео» (окно «Настройки»)
int prefZoom = 0 /*масштаб интерфейса, %; 0 — как в Windows*/, evDone = 0; float uiScale = 1;
float uiS();
int prefAuto = 0, prefCso = 0 /*смещение старта клипа, мс*/; bool prefConfirmNew = true, prefVsync = true, prefColSync = true; int defBlend = 0, defTrans = 1; float defTdur = 0.5f; std::string fftDev; double autoT = 0;
constexpr int kBlendN = 26;  // режимы наложения: первые 6 — как в 1.0.x, дальше — как в Resolume
const char* kBlend[] = {"Альфа", "Добавить", "Экран", "Умножить", "Перекрытие", "Разница", "Вычитание (Subtract)", "Темнее (Darken)", "Светлее (Lighten)", "Затемнение основы (Burn)", "Осветление основы (Dodge)", "Жёсткий свет (Hard Light)", "Мягкий свет (Soft Light)", "Исключение (Exclusion)", "Ключ по яркости (Luma Key)", "Ключ по яркости, обратный (Luma Key I)", "Яркость как альфа (Luma Is Alpha)", "Ч/б (B&W)", "50 Добавить", "50 Умножить", "50 Перекрытие", "50 Разница", "50 Вычитание", "50 Светлее", "50 Затемнение основы", "50 Осветление основы"};
const int kBMeng[] = {0, 5, 2, 1, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 105, 101, 103, 104, 106, 108, 109, 110};  // → режим композитора
const char* kTrKind[] = {"Наплыв (Alpha)", "Сдвиг влево (Push Left)", "Сдвиг вправо (Push Right)", "Сдвиг вверх (Push Up)", "Сдвиг вниз (Push Down)", "Наезд (Zoom In)", "Отъезд (Zoom Out)", "Рядом (Side by Side)", "Переворот X (Rotate X)", "Переворот Y (Rotate Y)", "Картинка в картинке (PiP)", "Через чёрное (to Black)", "Эллипс (Wipe Ellipse)", "Растворение (Dissolve)", "Плитки (Tile)", "Куб (Cube)", "Через белое (to White)", "Сдвиг RGB (Shift RGB)", "Дёрганье (Twitch)", "Пиксели (LoRez)", "Помехи (Static)", "Видеозаставка (Video Bumper)"};
constexpr int kTrKindN = 22; constexpr int kTrBumper = 21;  // последний вид — ролик-заставка поверх смены клипа (Video Bumper в Resolume)
const char* kTrCurve[] = {"Мягко", "Linear", "Quadratic In", "Quadratic Out", "Quadratic In/Out", "Sine In", "Sine Out", "Sine In/Out", "Circular In", "Circular Out", "Circular In/Out", "Exponential In", "Exponential Out", "Exponential In/Out", "Elastic In", "Elastic Out", "Elastic In/Out", "Back In", "Back Out", "Back In/Out", "Bounce In", "Bounce Out", "Bounce In/Out"};
constexpr int kTrCurveN = 23;
/** Кривая хода перехода (как Curve в Resolume, формулы Пеннера): x 0..1 → 0..1 (Elastic и Back чуть выходят за края). */
inline float trEase(int cv, float x) { x = std::max(0.f, std::min(1.f, x)); const float P = 3.14159265f;
  auto bOut = [](float t) { if (t < 1 / 2.75f) return 7.5625f * t * t; if (t < 2 / 2.75f) { t -= 1.5f / 2.75f; return 7.5625f * t * t + .75f; } if (t < 2.5f / 2.75f) { t -= 2.25f / 2.75f; return 7.5625f * t * t + .9375f; } t -= 2.625f / 2.75f; return 7.5625f * t * t + .984375f; };
  const int f = cv <= 1 ? 0 : (cv - 2) / 3, m = cv <= 1 ? 0 : (cv - 2) % 3;  // семейство и In/Out/InOut
  if (cv == 0) return x * x * (3 - 2 * x); if (cv == 1) return x;
  auto inF = [&](float t) -> float { switch (f) { case 0: return t * t; case 1: return 1 - std::cos(t * P / 2); case 2: return 1 - std::sqrt(std::max(0.f, 1 - t * t)); case 3: return t <= 0 ? 0 : std::pow(2.f, 10 * t - 10);
      case 4: return t <= 0 ? 0 : t >= 1 ? 1 : -std::pow(2.f, 10 * t - 10) * std::sin((t * 10 - 10.75f) * 2 * P / 3); case 5: return 2.70158f * t * t * t - 1.70158f * t * t; default: return 1 - bOut(1 - t); } };
  if (m == 0) return inF(x); if (m == 1) return 1 - inF(1 - x); return x < .5f ? inF(2 * x) / 2 : 1 - inF(2 - 2 * x) / 2; }
const char* kBlendClip[] = {"Решает слой", "Альфа", "Добавить", "Экран", "Умножить", "Перекрытие", "Разница", "Вычитание (Subtract)", "Темнее (Darken)", "Светлее (Lighten)", "Затемнение основы (Burn)", "Осветление основы (Dodge)", "Жёсткий свет (Hard Light)", "Мягкий свет (Soft Light)", "Исключение (Exclusion)", "Ключ по яркости (Luma Key)", "Ключ по яркости, обратный (Luma Key I)", "Яркость как альфа (Luma Is Alpha)", "Ч/б (B&W)", "50 Добавить", "50 Умножить", "50 Перекрытие", "50 Разница", "50 Вычитание", "50 Светлее", "50 Затемнение основы", "50 Осветление основы"};
const char* kFit[] = {"Вписать", "Заполнить", "Растянуть", "Исходный размер"};
const char* kLoop[] = {"Цикл", "Один раз и убрать", "Пинг-понг", "Один раз и стоп"};
int COLS = 9;                                   // колонок (как в 1.0.x: 9, можно добавлять)
int VDECK = 0;                                  // дека, которую показывает сетка
std::vector<std::string> DECKS = {"Дека 1"};
struct Group { int id = 0; std::string name; float op = 1, mst = 1; int blend = 0; bool byp = false, solo = false, cl = false, igncol = false, lock = false; uint32_t color = 0; };
std::map<int, uint32_t> DECKC;  // цвета дек
bool outOff = false; bool gUpdReq = false;  // меню «Проверить обновления…» — как щелчок по значку версии           // «Выход → Отключён»
std::vector<Group> GROUPS;
struct CellRect { ImVec2 a, b; int li, c; }; std::vector<CellRect> cellRects; struct ColRect { ImVec2 a, b; int c; }; std::vector<ColRect> colRects;  // кнопки колонок этого кадра (проверка мышью)  // ячейки этого кадра (бросок файлов из Проводника, проверка интерфейса)
struct ColM { std::string name; uint32_t color = 0; bool sync = false, keepEmpty = false /*пустая ячейка не трогает слой; по умолчанию — гасит, как Resolume*/; int trans = 0 /*0 решает слой, 1 плавный, 2 резкий*/; float tdur = 0.5f, bpm = 0, autoS = 0; bool tc = false; std::string tcv = "00:00:00:00"; int snap = 0 /*Beat Snap колонки: 0 решает композиция, 1 нет, далее как у клипа*/; };  // колонка: своё имя (пусто — «Колонка N»)
std::vector<ColM> COLM(9);
std::string colName(int c) { return c >= 0 && c < (int)COLM.size() && !COLM[size_t(c)].name.empty() ? COLM[size_t(c)].name : "Колонка " + std::to_string(c + 1); }
/** Окно «Имя …»: заголовок, текущее имя и что сделать с новым (рисуется в кадре — askNameFrame). */
std::string askTitle, askBuf; std::function<void(const std::string&)> askDo; bool askOpen = false;
void askName(const std::string& title, const std::string& cur, std::function<void(const std::string&)> f) { askTitle = title; askBuf = cur; askDo = std::move(f); askOpen = true; }
std::string nextName(const std::string& base, const std::vector<std::string>& used) {
  std::string stem = base; int n = 1; size_t k = base.find_last_not_of("0123456789"); if (k != std::string::npos && k + 1 < base.size()) { stem = base.substr(0, k + 1); n = atoi(base.c_str() + k + 1); }
  for (;; n++) { std::string c = stem + std::to_string(n); if (std::find(used.begin(), used.end(), c) == used.end()) return c; }
}
Group* grpById(int id) { for (auto& g : GROUPS) if (g.id == id) return &g; return nullptr; }
Clip gPvFile; bool gPvFileOn = false;  // превью файла из браузера «Файлы»: двойной щелчок — файл в монитор превью
struct Layer {
  bool tcPlay = false, tcBefore = false, tcStarted = false;  // плейбек по ТС: идёт ли, время ещё не пришло, ТС уже приходил в этом клипе
  bool cmpct = false;  // «Свернуть в строку» (.cmp 1.0.x): строка 26 px
  int tcurve = 0;  // кривая хода перехода (Curve в Resolume): 0 мягко, дальше — kTrCurve
  int tkCur = -1;  // вид перехода, заданный запущенным клипом (−1 — вид слоя)
  int tkEff() const { return tkCur >= 0 ? tkCur : tkind; }
  int tkind = 0;  // вид плавного перехода (как Resolume): 0 наплыв, 1–4 сдвиг, 5–6 зум, 7 рядом, 8–9 переворот, 10 картинка в картинке, 11 через чёрное
  std::string name; float op = 1, vol = 1, mst = 1, pan = 0; bool amute = false; int apDir = 0, apLoops = 1, maskMode = 0, xab = 0 /*0 — нет, 1 — A, 2 — B*/, autosize = 0, beat = 0; bool apLoop = true; bool mute = false, bypass = false, solo = false; int blend = 0; Xf xf; int trans = 1; float tdur = 0.5f;
  std::vector<std::vector<Clip>> dk;  // ячейки: по декам, в деке — по колонкам
  AnMap an; uint32_t color = 0; bool lock = false, first = false, fstart = false; float fsPrev = 1; int active = -1, deck = 0, prevDeck = 0, grp = 0; bool igncol = false; int apLp = 0; double blA = -1, blW = 0, seekPos = -1; std::vector<FxInst> fx;
  Layer() { fit(); }
  void fit() { dk.resize(std::max<size_t>(1, DECKS.size())); for (auto& r : dk) r.resize(size_t(COLS)); }
  int extL = -1, extC = -1;  // откуда запущен клип ext (слой, колонка) — для подсветки исходной ячейки
  Clip bump; int bumpId = 0; double bumpT0 = -1;  // переход «Видеозаставка»: ролик слоя и его плеер на время перехода
  Clip ext, extPrev;  // клип другого слоя, запущенный сюда (цель «Выбранный слой»)
  Clip& at(int d, int c) { if (c == EXTF) return gPvFile; if (c == EXTB) return bump; if (c == EXTC) return ext; if (c == EXTP) return extPrev; if (d < 0 || d >= (int)dk.size() || c < 0 || c >= (int)dk[size_t(d)].size()) fit(); static Clip none; if (d < 0 || d >= (int)dk.size() || c < 0 || c >= COLS) { none = Clip(); return none; } return dk[size_t(d)][size_t(c)]; }
  Clip& cell(int c) { return at(VDECK, c); }            // ячейка видимой деки
  Clip& live() { return at(deck, active); }             // клип в эфире (его дека)
  bool isLive(int c) const { return active == c && deck == VDECK; }
  bool isFrom(int li, int c) const { return active == EXTC && deck == VDECK && extL == li && extC == c; }
  bool syncSeek = false, fadeWait = false; double syncCool = 0, fadeAsk = 0; int curId = 0, prevId = 0; float ftd = 0.5f /*длительность идущего перехода*/; double tStart = -1; bool needPos = false; int prevCol = -1;
};
void anBases(); std::string anSave(const char* who, int code, const AnMap& m); bool anRead(const std::vector<std::string>& v, Anim& a);
std::string dashBindsSave(); void dashBindsLoad(const std::vector<std::string>& lines);  // «Панель (Dashboard)»: привязки ручек в файле композиции
struct Comp { std::string notes, name, desc /*«Настройки композиции»: имя (пусто — по файлу) и описание*/; float fps = 0; int bpc = 8; /*«Частота кадров» (0 — авто) и «Глубина цвета», как в Resolume*/ AnMap an; float dash[8] = {}; std::string dashN[8]; /*«Панель (Dashboard)»: 8 ручек композиции, имена*/ int snap = 0, deftgt = 0, deftrig = 0; int W = 1920, H = 1080; float master = 1, vol = 1, speed = 1, bpm = 120, pan = 0, op = 1, boT = 0.5f, xpos = 0.5f; Xf xf; std::vector<FxInst> fx; int apDir = 0, apDur = 0, apLead = 0, xbeh = 0, xcurve = 0, xbtn = 0; float xfT = 2; bool apLoop = true; };  /* xbtn — что делают кнопки A/B кроссфейдера (Behaviour в Resolume): 0 Cut, 1 Cut & Return, 2 Jump, 3 Fade; xfT — время Fade, с */

double trimSpan(double full, const ms::Trim& t) { const double a = std::max(0.0, std::min(full, t.inS)), b = t.outS > 0 ? std::max(a, std::min(full, t.outS)) : full; double sp = 0, cur = a; auto cs = t.cuts; std::sort(cs.begin(), cs.end()); for (auto& c : cs) { const double x0 = std::max(cur, std::min(b, c.first)), x1 = std::max(x0, std::min(b, c.second)); sp += x0 - cur; cur = std::max(cur, x1); } sp += std::max(0.0, b - cur); return std::max(0.04, sp); }  // как отрезки в trimMap
double tcNow(); bool tcRunning(); double tcFpsV(); bool tcClockSrc() /*источник — часы ПК, всегда идёт*/; extern std::atomic<double> metroOff;
/** Выход OSC (oscOut 1.0.x): что запущено — пульту, чтобы горели кнопки. */
bool oscOutOn = false; std::string oscOutHost = "127.0.0.1"; int oscOutPort = 7001; long long oscOutN = 0;
void oscOut(const std::string& addr, float v) {
  if (!oscOutOn) return; static SOCKET so = INVALID_SOCKET; if (so == INVALID_SOCKET) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); so = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (so == INVALID_SOCKET) return; BOOL bc = TRUE; setsockopt(so, SOL_SOCKET, SO_BROADCAST, (const char*)&bc, sizeof bc); }
  std::string b = addr; b.push_back(0); while (b.size() % 4) b.push_back(0); b += ",f"; b.push_back(0); b.push_back(0);
  uint32_t u; memcpy(&u, &v, 4); for (int k = 3; k >= 0; k--) b.push_back(char((u >> (k * 8)) & 255));
  sockaddr_in to = {}; to.sin_family = AF_INET; to.sin_port = htons(u_short(oscOutPort)); if (inet_pton(AF_INET, oscOutHost.c_str(), &to.sin_addr) != 1) return;
  if (sendto(so, b.data(), (int)b.size(), 0, (sockaddr*)&to, sizeof to) > 0) oscOutN++; }
struct App {
  HWND hwnd = nullptr; ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx; ComPtr<IDXGISwapChain1> sc; ComPtr<ID3D11RenderTargetView> rtv;
  bool warp = false; std::string adapter;
  cg::Renderer cgr; bool cgrOk = false; struct CgSrc { int g; PVals v; std::vector<std::string> t; }; std::map<int, CgSrc> cgMap; std::map<int, int> imgMap;  // слой → картинка
  struct Snap { ComPtr<ID3D11Texture2D> t; ComPtr<ID3D11ShaderResourceView> srv; int w = 0, h = 0; bool has = false; };
  std::map<long long, int> rtRun; std::map<int, int> rtHid;  // маршрутизатор «ячейка»: свой скрытый плеер клипа этой ячейки (без звука) → снимок
  struct RtSrc { int mode, L, C; }; std::map<int, RtSrc> rtMap; std::map<int, int> idLayer; std::set<int> rtNeedL; bool rtNeedComp = false; std::map<int, Snap> snapL; Snap snapComp;
  /** Копия кадра в свою текстуру — снимок для маршрутизатора (слой этого кадра или прошлого, прошлый кадр композиции). */
  bool snapTo(ID3D11ShaderResourceView* v, Snap& S) {
    if (!v) return false; ComPtr<ID3D11Resource> r; v->GetResource(&r); ComPtr<ID3D11Texture2D> t; if (FAILED(r.As(&t))) return false;
    D3D11_TEXTURE2D_DESC d; t->GetDesc(&d);
    if (!S.t || S.w != (int)d.Width || S.h != (int)d.Height) { S = Snap(); D3D11_TEXTURE2D_DESC n = d; n.BindFlags = D3D11_BIND_SHADER_RESOURCE; n.MiscFlags = 0; n.CPUAccessFlags = 0; n.Usage = D3D11_USAGE_DEFAULT; n.MipLevels = 1;
      if (FAILED(dev->CreateTexture2D(&n, nullptr, &S.t)) || FAILED(dev->CreateShaderResourceView(S.t.Get(), nullptr, &S.srv))) { S = Snap(); return false; } S.w = d.Width; S.h = d.Height; }
    if (d.MipLevels != 1) ctx->CopySubresourceRegion(S.t.Get(), 0, 0, 0, 0, t.Get(), 0, nullptr); else ctx->CopyResource(S.t.Get(), t.Get());
    S.has = true; return true;
  }
  float mL = 0, mR = 0, afft[4] = {0, 0, 0, 0}; std::map<int, std::pair<float, float>> lay;  // уровни звука: общий и по клипам
  std::pair<float, float> layLv(const Layer& L) const { auto it = lay.find(L.curId); return it == lay.end() ? std::pair<float, float>(0, 0) : it->second; }
  ms::EngineCore core; ms::Comp comp; ms::FxRun fx; bool fxOk = false; std::vector<ms::FxItem> cfx; std::vector<std::string> fxBad; std::map<int, ms::CompLayer> cl; ms::AudioMix amix; ms::AudioOut aout;
  double renderMs = 0; std::string ffmpeg;
  std::mutex mm; std::vector<std::shared_ptr<Media>> media; int nextMedia = 1;
  std::vector<Layer> layers; Comp cmp; int nextId = 1;
  int selL = 0, selC = -1, curCol = -1; bool blackout = false; float boLevel = 0; double boT = -1;
  /** Кроссфейдер (как в 1.0.x): «в центре оба 100 %» или классический; кривая линейная или равная мощность. */
  float xfadeOf(int ab) const { if (!ab) return 1; const float p = cmp.xpos; float a = cmp.xbeh == 0 ? std::min(1.f, 2 * (1 - p)) : 1 - p, b = cmp.xbeh == 0 ? std::min(1.f, 2 * p) : p;
    if (cmp.xcurve == 1) { a = std::sqrt(std::max(0.f, a)); b = std::sqrt(std::max(0.f, b)); }  // Gentle — равная мощность
    else if (cmp.xcurve == 2) { auto f = [](float x) { x = std::max(0.f, std::min(1.f, (x - 0.25f) * 2)); return x * x * (3 - 2 * x); }; a = f(a); b = f(b); }  // Fast — смена в середине хода
    else if (cmp.xcurve == 3) { a = p < 0.5f ? 1.f : 0.f; b = p >= 0.5f ? 1.f : 0.f; }  // Cut — резко на половине
    return ab == 1 ? a : b; }
  /** Затемнение плавно, за cmp.boT секунд. */
  // ── автопилот и Beat Looper (как в 1.0.x): конец прохода — по часам движка ──
  double capAt = -1; int capCol = -1;
  static bool liveSrc(const Clip& C) { return !C.ndi.empty() || !C.cam.empty() || C.rtr >= 0; }
  /** Длительность прохода клипа, с (по часам клипа, без скорости): видео — длина файла, генератор — «Цикл, с». */
  /** Скорость клипа по режиму транспорта (rateOf 1.0.x): таймлайн — «Скорость»; BPM-синхро — проход клипа ровно за N ударов при BPM композиции; таймкод — 1. */
  double clipRate(const Clip& C) { if (C.tmode == 1) { const double L = clipLen(C); return L > 0 ? L / (std::max(1, C.beats) * 60.0 / std::max(1.f, cmp.bpm)) : C.speed; } if (C.tmode == 2) return 1; return C.speed; }
  /** Режим «Таймкод»: где должен стоять клип — от «Начала клипа» по текущему таймкоду (tcPos 1.0.x). */
  double tcTarget(const Clip& C, double len) { double p = std::max(0.0, tcNow() - std::max(0.0, tcx::parse(C.tco, tcFpsV()))); if (len <= 0) return p; return C.loop == 0 ? std::fmod(p, len) : std::min(p, len - 0.001); }
  bool isImg(const Clip& C) { if (C.media < 0) return false; auto m = byId(C.media); return m && m->img; }
  double clipLen(const Clip& C) { if (liveSrc(C)) return 0; if (C.media >= 0) { auto m = byId(C.media); if (m && m->img) return std::max(0.1f, C.len); return m && m->ready ? (C.trim.on() ? trimSpan(m->dur, C.trim) : m->dur) : 0; } return std::max(0.1f, C.len); }
  /** Действующая скорость прохода (для автопилота и кругов): скорость композиции × скорость клипа по режиму транспорта. */
  double effRate(const Clip& C) { return std::max(1e-4, std::fabs(double(cmp.speed) * clipRate(C))); }
  /** Позиция слоя по часам движка, с (−1 — нет часов). */
  double layerPos(const Layer& L) { ms::LayerClock k; if (!L.curId || !core.clock(L.curId, k)) return -1; return k.play ? k.pos0 + (core.now() - k.t0) * k.rate : k.pos0; }
  int apOf(const Layer& L, const Clip& C) const { const int a = C.ap == 0 ? (L.apDir == 1 ? 2 : L.apDir == -1 ? 3 : L.apDir == 2 ? 4 : 1) : C.ap; return a; }  // 1 нет, 2 след., 3 пред., 4 случ., 5 выбрать
  int apTarget(int li, int ap, bool forPie) {
    Layer& L = layers[size_t(li)]; std::vector<int> idx; for (int c = 0; c < COLS; c++) if (!L.at(L.deck, c).empty()) idx.push_back(c);
    if (idx.size() < 2) return -1; const int p = int(std::find(idx.begin(), idx.end(), L.active) - idx.begin()); if (p >= (int)idx.size()) return -1;
    if (!L.apLoop && ((ap == 2 && p >= (int)idx.size() - 1) || (ap == 3 && p <= 0))) return -1;
    if (ap == 2) return idx[size_t((p + 1) % idx.size())]; if (ap == 3) return idx[size_t((p - 1 + (int)idx.size()) % idx.size())];
    if (ap == 4) { if (forPie) return -1; int n; do n = idx[size_t(rand() % idx.size())]; while (n == L.active); return n; }
    return -1;
  }
  /** Круг автопилота на миниатюре: какая ячейка следующая и доля пройденного. */
  bool apPie(int li, int& col, float& frac) {
    if (li < 0 || li >= (int)layers.size()) return false; Layer& L = layers[size_t(li)]; if (L.active < 0 || L.deck != VDECK) return false; Clip& C = L.live();
    const int ap = apOf(L, C); if (ap < 2 || ap == 4 || C.loop != 0) return false;
    col = ap == 5 ? C.apt : apTarget(li, ap, true); if (col < 0 || col >= COLS) return false;
    const double len = clipLen(C), p = layerPos(L); if (len <= 0 || p < 0) return false;
    const int loops = std::max(1, C.ap == 0 && L.apLoops ? L.apLoops : C.aploops); double fr = C.dir < 0 ? (len - p) / len : p / len; fr -= std::floor(fr);
    frac = float(std::min(1.0, (L.apLp + fr) / loops)); return true;
  }
  /** Автопилот композиции: следующая колонка через длительность (ведущий слой или самый длинный/короткий клип колонки). */
  void capPlan(int c) {
    capAt = -1; capCol = -1; if (cmp.apDir == 0) return;
    std::vector<int> cols; for (int k = 0; k < COLS; k++) for (auto& L : layers) if (!L.cell(k).empty()) { cols.push_back(k); break; } if (cols.empty()) return;
    auto dur = [&](int li) -> double { const Clip& C = layers[size_t(li)].cell(c); if (C.empty()) return -1; const double l = clipLen(C); return l > 0 ? l / effRate(C) : -1; };
    double D = -1; if (cmp.apLead > 0) { const int li = (int)layers.size() - cmp.apLead; if (li >= 0 && li < (int)layers.size()) D = dur(li); }
    if (D < 0) for (int i = 0; i < (int)layers.size(); i++) { const double d = dur(i); if (d < 0) continue; D = D < 0 ? d : cmp.apDur == 1 ? std::min(D, d) : std::max(D, d); }
    if (D <= 0) return; const int ix = int(std::find(cols.begin(), cols.end(), c) - cols.begin()); int t = -1;
    if (cmp.apDir == 2) { std::vector<int> o; for (int k : cols) if (k != c) o.push_back(k); if (o.empty()) return; t = o[size_t(rand() % o.size())]; }
    else if (cmp.apDir == 1) t = ix + 1 < (int)cols.size() ? cols[size_t(ix + 1)] : cmp.apLoop ? cols[0] : -1;
    else t = ix > 0 && ix <= (int)cols.size() ? cols[size_t(ix - 1)] : cmp.apLoop ? cols.back() : -1;
    if (t < 0) return; capAt = core.now() + D; capCol = t;
  }
  void stepAuto() {
    const double now = core.now();
    for (int i = 0; i < (int)layers.size(); i++) { Layer& L = layers[size_t(i)]; if (L.fstart) { if (L.fsPrev <= 0.01f && L.op > 0.01f && L.active < 0) for (int c = 0; c < COLS; c++) if (!L.cell(c).empty()) { const int sl = selL, sc = selC; trigger(i, c); selL = sl; selC = sc; break; }
        if (L.fsPrev > 0.01f && L.op <= 0.01f && L.active >= 0) stopLayer(i); } L.fsPrev = L.op; }  // Fader Start: фейдер вверх — первый клип, вниз — стоп
    if (capAt > 0 && now >= capAt) { const int c = capCol; capAt = -1; triggerColumn(c); }
    static const double kBeats[] = {0, .25, .5, 1, 2, 4, 8};
    for (int li = 0; li < (int)layers.size(); li++) { Layer& L = layers[size_t(li)]; if (L.active < 0) continue; Clip& C = L.live(); if (liveSrc(C)) continue;
      const double len = clipLen(C), p = layerPos(L); if (len <= 0 || p < 0) continue;
      // Beat Looper: окно в долях такта по BPM композиции — у края возвращаемся к началу окна
      const double win = (L.beat > 0 && L.beat < 7) ? kBeats[L.beat] * 60.0 / std::max(1.f, cmp.bpm) : 0;
      if (win > 0) { const double rp = std::fmod(p, len); if (L.blA < 0 || L.blW != win) { L.blA = rp; L.blW = win; } else if ((C.dir >= 0 && rp >= L.blA + win) || (C.dir < 0 && rp <= L.blA - win) || std::fabs(rp - L.blA) > win * 1.5) { L.seekPos = L.blA; L.needPos = true; } continue; } else L.blA = -1;
      if (C.loop == 3) continue;  // «один раз и стоп»: последний кадр стоит, автопилота нет (hold 1.0.x)
      const double fr = C.dir < 0 ? (len - p) / len : p / len; const int lp = (int)std::floor(fr + 1e-6);
      if (lp <= L.apLp) continue; L.apLp = lp;
      if (C.loop == 1) { stopLayer(li); continue; }  // один раз — слой очищается
      const int ap = apOf(L, C), loops = std::max(1, C.ap == 0 && L.apLoops ? L.apLoops : C.aploops); if (ap <= 1 || lp < loops) continue;
      int t = ap == 5 ? C.apt : ap >= 6 ? -1 : apTarget(li, ap, false); if (ap == 6) { for (int c = 0; c < COLS; c++) if (!L.at(L.deck, c).empty()) { t = c; break; } } else if (ap == 7) { for (int c = COLS - 1; c >= 0; c--) if (!L.at(L.deck, c).empty()) { t = c; break; } } if (t < 0 || t >= COLS || L.at(L.deck, t).empty()) continue;
      const int vd = VDECK, sl = selL, sc = selC; VDECK = L.deck; trigger(li, t); VDECK = vd; selL = sl; selC = sc;
    }
  }
  void stepBlackout() { const double t = core.now(); if (boT < 0) boT = t; const float d = float(t - boT); boT = t; const float sp = cmp.boT > 0.01f ? d / cmp.boT : 1.f;
    boLevel = blackout ? std::min(1.f, boLevel + sp) : std::max(0.f, boLevel - sp); }
  std::string lastSig, lastErr, status; std::wstring compPath;
  bool selftest = false, stKeepEmpty = false /*самопроверка: пустые ячейки не гасят (её клипы не во всех ячейках)*/; std::wstring stDir, stOut; int stFrame = 0, stPhase = 0;

  std::shared_ptr<Media> byId(int id) { std::lock_guard<std::mutex> l(mm); for (auto& m : media) if (m->id == id) return m; return nullptr; }
  std::shared_ptr<Media> byPath(const std::wstring& p) { std::lock_guard<std::mutex> l(mm); for (auto& m : media) if (_wcsicmp(m->path.c_str(), p.c_str()) == 0) return m; return nullptr; }
  int addFile(const std::wstring& p) {
    if (auto e = byPath(p)) return e->id;
    auto m = std::make_shared<Media>(); m->path = p; m->name = u8(p.substr(p.find_last_of(L"\\/") + 1));
    { std::lock_guard<std::mutex> l(mm); m->id = nextMedia++; media.push_back(m); }
    std::thread([this, m] { probe(*m); }).detach();
    return m->id;
  }
  /** Миниатюра и сведения для файла в браузере «Файлы» (как в Resolume): файл ещё не в композиции — разбираем по одному в фоне, без звука. */
  std::map<std::wstring, std::shared_ptr<Media>> brMedia; std::deque<std::shared_ptr<Media>> brQ; std::mutex brMx; bool brBusy = false;
  std::shared_ptr<Media> browseMedia(const std::wstring& p) {
    if (auto e = byPath(p)) return e;
    std::lock_guard<std::mutex> g(brMx); auto it = brMedia.find(p); if (it != brMedia.end()) return it->second;
    auto m = std::make_shared<Media>(); m->path = p; m->name = u8(p.substr(p.find_last_of(L"\\/") + 1)); m->lite = true; brMedia[p] = m; brQ.push_back(m);
    if (!brBusy) { brBusy = true; std::thread([this] { for (;;) { std::shared_ptr<Media> x; { std::lock_guard<std::mutex> g2(brMx); if (brQ.empty()) { brBusy = false; return; } x = brQ.back(); brQ.pop_back(); } probe(*x); } }).detach(); }  // сначала — те, что видны сейчас
    return m; }
  /** Медиаменеджер: файл переехал — новый путь; клипы остаются на месте (тот же номер файла). */
  void relink(int id, const std::wstring& p) { std::shared_ptr<Media> m = byId(id); if (!m) return; auto n = std::make_shared<Media>(); n->id = id; n->path = p; n->name = u8(p.substr(p.find_last_of(L"\\/") + 1));
    { std::lock_guard<std::mutex> l(mm); for (auto& x : media) if (x->id == id) x = n; } lastSig.clear(); std::thread([this, n] { probe(*n); }).detach(); }
  /** Картинка через WIC: размер, пиксели RGBA и миниатюра 160×90. */
  static bool isImgPath(const std::wstring& p) { const size_t d = p.find_last_of(L'.'); if (d == std::wstring::npos) return false; std::wstring e = p.substr(d + 1); for (auto& ch : e) ch = towlower(ch);
    for (const wchar_t* x : {L"png", L"jpg", L"jpeg", L"bmp", L"gif", L"tif", L"tiff", L"jxr", L"webp", L"heic"}) if (e == x) return true; return false; }
  void probeImage(Media& m) {
    const HRESULT hc = CoInitializeEx(nullptr, COINIT_MULTITHREADED); ComPtr<IWICImagingFactory> f; ComPtr<IWICBitmapDecoder> dec; ComPtr<IWICBitmapFrameDecode> fr; ComPtr<IWICFormatConverter> cv;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) || FAILED(f->CreateDecoderFromFilename(m.path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) || FAILED(dec->GetFrame(0, &fr))) { m.err = "картинка не читается"; m.ready = true; if (SUCCEEDED(hc)) CoUninitialize(); return; }
    UINT W = 0, H = 0; fr->GetSize(&W, &H); f->CreateFormatConverter(&cv); cv->Initialize(fr.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom);
    m.px.resize(size_t(W) * H * 4); cv->CopyPixels(nullptr, W * 4, UINT(m.px.size()), m.px.data()); m.w = int(W); m.h = int(H); m.img = true; m.own = false; m.dur = 0; m.fps = 60;
    { const size_t d = m.path.find_last_of(L'.'); m.codec = u8(m.path.substr(d + 1)); for (auto& ch : m.codec) ch = char(tolower((unsigned char)ch)); }
    m.thumb.assign(size_t(TW) * TH * 4, 0); const double k = std::min(double(TW) / W, double(TH) / H); const int tw = std::max(1, int(W * k)), th = std::max(1, int(H * k)), ox = (TW - tw) / 2, oy = (TH - th) / 2;
    for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) { const size_t sx = std::min<size_t>(W - 1, size_t(x / k)), sy = std::min<size_t>(H - 1, size_t(y / k)); const uint8_t* q = &m.px[(sy * W + sx) * 4]; uint8_t* o = &m.thumb[(size_t(y + oy) * TW + x + ox) * 4]; o[0] = q[0]; o[1] = q[1]; o[2] = q[2]; o[3] = 255; }
    for (size_t i = 3; i < m.thumb.size(); i += 4) m.thumb[i] = 255;
    m.ready = true; if (SUCCEEDED(hc)) CoUninitialize(); }
  /** Полный кадр картинки — текстура (создаётся в главном потоке при первом показе). */
  ID3D11ShaderResourceView* imgSrv(Media& m) { if (m.full) return m.full.Get(); if (!m.img || m.px.empty() || !dev) return nullptr;
    D3D11_TEXTURE2D_DESC d = {}; d.Width = UINT(m.w); d.Height = UINT(m.h); d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_IMMUTABLE; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd = {m.px.data(), UINT(m.w) * 4, 0}; ComPtr<ID3D11Texture2D> t; if (FAILED(dev->CreateTexture2D(&d, &sd, &t))) return nullptr; dev->CreateShaderResourceView(t.Get(), nullptr, &m.full); return m.full.Get(); }
  /** Чтение файла: сначала один прогрев ffmpeg (первый запуск свежего ffmpeg.exe Windows Defender проверяет долго), не больше 3 одновременно,
      и повтор, если ffmpeg ответил пусто — раньше файл навсегда становился «нет видео, 0x0» до перезапуска программы. */
  void probe(Media& m) {
    const auto t0 = GetTickCount64(); while (!gFfWarm.load() && GetTickCount64() - t0 < 120000) Sleep(50);
    for (;;) { int n = gProbeN.load(); if (n < 3 && gProbeN.compare_exchange_weak(n, n + 1)) break; Sleep(20); }
    probe1(m); gProbeN--; }
  void probe1(Media& m) {
    if (GetFileAttributesW(m.path.c_str()) == INVALID_FILE_ATTRIBUTES) { m.err = "файл не найден"; m.ready = true; return; }
    if (isImgPath(m.path)) { probeImage(m); return; }
    if (ffmpeg.empty()) { m.err = "нет ffmpeg рядом с программой"; m.ready = true; return; }
    const std::wstring ff = L"\"" + wd(ffmpeg) + L"\"";
    std::string o; for (int at = 0; at < 5; at++) { o = runCapture(ff + L" -hide_banner -i \"" + m.path + L"\"", 15000);
      if (o.find("Input #") != std::string::npos || o.find("Invalid data") != std::string::npos || o.find("No such file") != std::string::npos) break; Sleep(DWORD(800 * (at + 1))); }  // ffmpeg не ответил — ещё раз
    size_t v = o.find("Video: ");
    if (v == std::string::npos) { m.err = "нет видео"; m.ready = true; return; }
    const size_t ve = o.find('\n', v); const std::string vl = o.substr(v + 7, ve - v - 7);
    m.codec = vl.substr(0, vl.find_first_of(" ,(")); m.own = m.codec == "dxv" || m.codec == "hap";
    if (!m.own) {  // прозрачность обычного видео: формат точек с альфой (ProRes 4444, PNG, QuickTime Animation…) или VP9/VP8 с alpha_mode=1 (WebM)
      for (const char* k : {"yuva", "rgba", "bgra", "argb", "abgr", "gbrap", "ya8", "ya16"}) if (vl.find(k) != std::string::npos) m.alpha = true;
      if (m.codec == "vp9" || m.codec == "vp8") { std::string lo = o; for (auto& ch : lo) ch = (char)tolower((unsigned char)ch); const size_t am = lo.find("alpha_mode", v); if (am != std::string::npos && lo.find('1', am) < lo.find('\n', am)) { m.alpha = true; m.vdec = m.codec == "vp9" ? "-threads 4 -c:v libvpx-vp9 " : "-threads 4 -c:v libvpx "; } }
      m.vinfo = m.codec + (m.alpha ? ", With Alpha" : ", No Alpha"); }
    for (size_t i = 0; i + 3 < vl.size(); i++) if (isdigit((unsigned char)vl[i])) { int a = 0, b = 0; if (sscanf(vl.c_str() + i, "%dx%d", &a, &b) == 2 && a >= 16 && b >= 16) { m.w = a; m.h = b; break; } while (i < vl.size() && isdigit((unsigned char)vl[i])) i++; }
    for (const char* k : {" fps", " tbr"}) { size_t fp = vl.find(k); if (fp != std::string::npos) { size_t s = vl.rfind(' ', fp - 1); m.fps = atof(vl.c_str() + s + 1); break; } }
    if (m.fps < 1 || m.fps > 300) m.fps = 25;
    size_t d = o.find("Duration: "); if (d != std::string::npos) { int hh = 0, mi = 0; double ss = 0; if (sscanf(o.c_str() + d + 10, "%d:%d:%lf", &hh, &mi, &ss) == 3) m.dur = hh * 3600 + mi * 60 + ss; }
    m.audio = o.find("Audio: ") != std::string::npos;
    if (m.audio) { const size_t aq = o.find("Audio: "); const std::string al = o.substr(aq + 7, o.find('\n', aq) - aq - 7); std::string ac = al.substr(0, al.find_first_of(" ,(")); int hz = 0; std::string chs;  // сведения о звуке
      { const size_t hp = al.find(" Hz"); if (hp != std::string::npos) { size_t s0 = al.rfind(' ', hp - 1); hz = atoi(al.c_str() + (s0 == std::string::npos ? 0 : s0 + 1)); } }
      chs = al.find("stereo") != std::string::npos ? "стерео" : al.find("mono") != std::string::npos ? "моно" : al.find("5.1") != std::string::npos ? "5.1" : "";
      char ab[96]; snprintf(ab, sizeof ab, "%s%s%.3f кГц%s%s", ac.c_str(), hz ? ", " : "", hz / 1000.0, chs.empty() ? "" : ", ", chs.c_str()); if (!hz) snprintf(ab, sizeof ab, "%s%s%s", ac.c_str(), chs.empty() ? "" : ", ", chs.c_str());
      std::string t = ab; for (auto& ch : t) if (ch == '.') ch = ','; m.ainfo = t; }
    if (m.codec == "dxv" || m.codec == "hap") {  // вариант DXV / HAP — по первому кадру, как пишет Resolume
      ms::MovIndex ix; if (ms::movIndex(u8(m.path), ix) && ix.count()) { std::string q; const std::string fc = ix.fourcc;
        if (m.codec == "hap") q = fc == "Hap1" ? "HAP" : fc == "Hap5" ? "HAP Alpha" : fc == "HapY" ? "HAP Q" : fc == "HapM" ? "HAP Q Alpha" : fc == "HapA" ? "HAP Alpha-Only" : "HAP";
        else if (FILE* f = _wfopen(m.path.c_str(), L"rb")) { uint8_t h4[8] = {}; if (_fseeki64(f, (long long)ix.offs[0], SEEK_SET) == 0 && fread(h4, 1, 8, f) == 8) { const char s4[5] = {char(h4[3]), char(h4[2]), char(h4[1]), char(h4[0]), 0};
            q = !strcmp(s4, "DXT1") ? "DXV 3.0 Normal Quality, No Alpha" : !strcmp(s4, "DXT5") ? "DXV 3.0 Normal Quality, With Alpha" : !strcmp(s4, "YCG6") ? "DXV 3.0 High Quality, No Alpha" : !strcmp(s4, "YG10") ? "DXV 3.0 High Quality, With Alpha" : (h4[3] & 0x40) ? "DXV, With Alpha" : "DXV, No Alpha"; } fclose(f); }
        m.vinfo = q; } }
    wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH, tp);
    WIN32_FILE_ATTRIBUTE_DATA fa = {}; GetFileAttributesExW(m.path.c_str(), GetFileExInfoStandard, &fa);
    const unsigned long long hsh = std::hash<std::wstring>()(m.path) ^ (unsigned long long)fa.nFileSizeLow * 1315423911ull ^ fa.ftLastWriteTime.dwLowDateTime;
    wchar_t nm[64]; swprintf(nm, 64, L"ms2-%016llx", hsh); const std::wstring base = std::wstring(tp) + nm;
    {  // миниатюра 160×90 (кадр из середины первой секунды)
      const std::wstring th = base + L".rgba";
      if (GetFileAttributesW(th.c_str()) == INVALID_FILE_ATTRIBUTES) {
        char ss[32]; snprintf(ss, sizeof ss, "%.2f", std::min(1.0, m.dur / 2));
        for (int at = 0; at < 3; at++) { runCapture(ff + L" -hide_banner -loglevel error -y -ss " + wd(ss) + L" " + wd(m.vdec) + L"-i \"" + m.path + L"\" -frames:v 1 -vf \"scale=160:90:force_original_aspect_ratio=decrease,pad=160:90:(ow-iw)/2:(oh-ih)/2\" -f rawvideo -pix_fmt rgba \"" + th + L"\"", 20000);
          if (GetFileAttributesW(th.c_str()) != INVALID_FILE_ATTRIBUTES) break; Sleep(DWORD(700 * (at + 1))); }  // файла нет — ffmpeg не запустился, ещё раз
      }
      FILE* f = _wfopen(th.c_str(), L"rb"); if (f) { m.thumb.resize(TW * TH * 4); if (fread(m.thumb.data(), 1, m.thumb.size(), f) != m.thumb.size()) m.thumb.clear(); fclose(f); }
      bool own = false; if (m.thumb.empty()) { std::vector<uint8_t> t2; if (thumbx::dxvThumb(u8(m.path), std::min(1.0, m.dur / 2), TW, TH, t2)) { m.thumb.swap(t2); own = true; } }  // ffmpeg не прочёл (DXV HQ с прозрачностью) — свой декодер
      auto flat = [](std::vector<uint8_t>& t) {  // видео с прозрачностью: картинка на чёрном, как в Resolume; если прозрачность пустая (так бывает у DXV) — просто картинка
        unsigned long long sa = 0, sc = 0; for (size_t i = 0; i + 3 < t.size(); i += 4) { sa += t[i + 3]; sc += t[i] + t[i + 1] + t[i + 2]; } const bool noA = sa < t.size() / 4 * 6 && sc > t.size() / 4 * 9;
        unsigned long long lum = 0; for (size_t i = 0; i + 3 < t.size(); i += 4) { const unsigned a = noA ? 255 : t[i + 3]; for (int k = 0; k < 3; k++) { t[i + k] = uint8_t(t[i + k] * a / 255); lum += t[i + k]; } t[i + 3] = 255; } return lum / std::max<size_t>(1, t.size() / 4 * 3); };
      if (own) { if (flat(m.thumb) < 4 && m.dur > 1.5) { std::vector<uint8_t> t3; if (thumbx::dxvThumb(u8(m.path), m.dur * 0.5, TW, TH, t3)) { flat(t3); m.thumb.swap(t3); } } }
      else if (!m.thumb.empty() && flat(m.thumb) < 4 && m.dur > 1.5) {  // почти чёрный кадр (ролик проявляется не сразу) — берём середину ролика
        const std::wstring th2 = base + L"-mid.rgba"; if (GetFileAttributesW(th2.c_str()) == INVALID_FILE_ATTRIBUTES) { char ss2[32]; snprintf(ss2, sizeof ss2, "%.2f", m.dur * 0.5);
          runCapture(ff + L" -hide_banner -loglevel error -y -ss " + wd(ss2) + L" -i \"" + m.path + L"\" -frames:v 1 -vf \"scale=160:90:force_original_aspect_ratio=decrease,pad=160:90:(ow-iw)/2:(oh-ih)/2\" -f rawvideo -pix_fmt rgba \"" + th2 + L"\"", 20000); }
        std::vector<uint8_t> t2(TW * TH * 4); if (FILE* f2 = _wfopen(th2.c_str(), L"rb")) { if (fread(t2.data(), 1, t2.size(), f2) == t2.size()) { flat(t2); m.thumb.swap(t2); } fclose(f2); } }
    }
    if (m.audio && !m.lite) {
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
  /** Клип играет в другом слое (цель «Выбранный слой», playOnLayer 1.0.x): копия клипа в слое, ячейки сетки не горят. */
  void playOnLayer(int ti, const Clip& K, int fromL = -1, int fromC = -1) { if (ti < 0 || ti >= (int)layers.size()) return; Layer& T = layers[size_t(ti)]; if (T.lock) return; const double t = core.now();
    const bool fade = K.trans == 1 || (K.trans == 0 && T.trans == 1);
    if (T.active == EXTC) { T.extPrev = T.ext; }
    if (fade && T.tdur > 0.01f && T.active >= 0) { T.ftd = T.tdur; T.prevId = T.curId; T.prevCol = T.active == EXTC ? EXTP : T.active; T.prevDeck = T.deck; T.curId = nextId++; T.tStart = t; }
    else { T.curId = nextId++; T.prevId = 0; T.tStart = -1; }
    T.ext = K; T.ext.tgt = 0; T.extL = fromL; T.extC = fromC; T.active = EXTC; T.deck = VDECK; T.needPos = true; T.apLp = 0; T.blA = -1; }
  int trigN = 0;  // сколько раз запускали клипы — для «Запись: начать по запуску клипа»
  void trigger(int li, int col, bool own = false) { trigN++;
    if (li < 0 || li >= (int)layers.size()) return; Layer& L = layers[li];
    if (col < 0 || L.cell(col).empty()) { stopLayer(li); return; }
    oscOut("/composition/layers/" + std::to_string(li + 1) + "/clips/" + std::to_string(col + 1) + "/connect", 1);
    if (!own && L.cell(col).tgtEff() == 1 && selL >= 0 && selL < (int)layers.size() && selL != li) { playOnLayer(selL, L.cell(col), li, col); return; }  // цель «Выбранный слой»
    if (!own && L.cell(col).tgtEff() == 2 && L.active >= 0) { for (int k = 0; k < (int)layers.size(); k++) { const int j = (li + k) % (int)layers.size(); if (j != li && layers[size_t(j)].active < 0 && !layers[size_t(j)].lock) { playOnLayer(j, L.cell(col), li, col); return; } } }  // «Свободный слой» (Free Layer): свой занят — первый пустой
    const double t = core.now();
    const int ct = ovTrans >= 0 ? ovTrans : L.cell(col).trans; const bool fade = ct == 1 || (ct == 0 && L.trans == 1); const float dur = ovTrans == 1 ? ovTdur : (L.cell(col).ctd >= 0 ? L.cell(col).ctd : L.tdur);
    L.tkCur = ovTrans < 0 && ct == 1 ? L.cell(col).ctk : -1;  // вид перехода клипа (как Resolume) — на время его запуска  // длительность колонки не затирает длительность слоя
    const bool same = L.active == col && L.deck == VDECK && L.curId;
    if (L.active == EXTC) L.extPrev = L.ext;
    if (fade && dur > 0.01f && !same) { L.fadeWait = true; L.fadeAsk = t; L.ftd = dur; if (L.active >= 0) { L.prevId = L.curId; L.prevCol = L.active == EXTC ? EXTP : L.active; L.prevDeck = L.deck; } else L.prevId = 0; L.curId = nextId++; L.tStart = t; }  // плавно: старый гаснет, новый проявляется (и из пустого слоя — из чёрного)
    else { if (!same) L.curId = nextId++; L.prevId = 0; L.tStart = -1; }  // резко: новый клип — новый плеер, тот же — с начала
    if (startOff > 0) L.seekPos = startOff;  // запуск по MIDI/OSC: клип начинается чуть дальше (Настройки → Общие)
    L.active = col; L.deck = VDECK; L.needPos = true; L.apLp = 0; L.blA = -1;  // выбор (превью, панель) не меняется — как в 1.0.x
  }
  void stopLayer(int li) {
    Layer& L = layers[li]; if (L.active < 0) return;
    if (L.active == EXTC) L.extPrev = L.ext;
    if (L.trans == 1 && L.tdur > 0.01f) { L.ftd = L.tdur; L.prevId = L.curId; L.prevCol = L.active == EXTC ? EXTP : L.active; L.prevDeck = L.deck; L.curId = 0; L.tStart = core.now(); }
    L.active = -1;
  }
  /** Beat Snap (snapWait 1.0.x): сколько ждать до ближайшей доли или такта по BPM; 0 — сразу. */
  double snapWait(const Clip* C) { const int m = C && C->snap > 0 ? (C->snap == 1 ? 0 : C->snap - 1) : cmp.snap; if (m <= 0) return 0; static const double kSnapBeats[] = {0, 1, 4, 8, 16, 32, 2}; /* 1 — ¼ такта, 2 — такт, 3 — 2 такта, 4 — 4, 5 — 8, 6 — ½ такта (как Resolume) */ const double b = 60.0 / std::max(1.f, cmp.bpm) * kSnapBeats[std::min(m, 6)];
    double ph = std::fmod(core.now() - metroOff.load(), b); if (ph < 0) ph += b; const double w = b - ph; return (w < 0.025 || w > b - 0.025) ? 0 : w; }
  struct Pend { double at; int li, col; bool column; }; std::vector<Pend> pend;  // запуски, ждущие доли
  void triggerQ(int li, int col) { const Clip* C = li >= 0 && li < (int)layers.size() && col >= 0 ? &layers[size_t(li)].cell(col) : nullptr; const double w = snapWait(C && !C->empty() ? C : nullptr);
    if (w <= 0) { trigger(li, col); return; } pend.erase(std::remove_if(pend.begin(), pend.end(), [&](const Pend& p) { return !p.column && p.li == li; }), pend.end()); pend.push_back({core.now() + w, li, col, false}); }
  void triggerColumnQ(int col) { Clip cs; if (col >= 0 && col < (int)COLM.size()) cs.snap = COLM[size_t(col)].snap; const double w = snapWait(cs.snap ? &cs : nullptr); if (w <= 0) { triggerColumn(col); return; } pend.erase(std::remove_if(pend.begin(), pend.end(), [](const Pend& p) { return p.column; }), pend.end()); pend.push_back({core.now() + w, -1, col, true}); }
  bool pending(int li, int col) const { for (auto& p : pend) if (p.col == col && (p.column ? li < 0 : p.li == li)) return true; return false; }
  void stepPend() { const double t = core.now(); for (size_t i = 0; i < pend.size();) { if (t >= pend[i].at) { const Pend p = pend[i]; pend.erase(pend.begin() + long(i)); if (p.column) triggerColumn(p.col); else trigger(p.li, p.col); } else i++; } }
  double startOff = 0;  // смещение старта для запуска с пульта
  struct ColSync { int col = -1, deck = 0; double t0 = 0; } csync;  // синхронизация клипов колонки по кадрам
  int ovTrans = -1; float ovTdur = 0.5f;  // переход колонки (свойства колонки)
  /** Запуск колонки — как column() в 1.0.x и Resolume: в каждом слое клип этой колонки запускается с начала; пустая ячейка — слой играет дальше
   *  (или гаснет, если в свойствах колонки «Гасить пустые»); слой и ячейка «не участвуют в колонках» и постоянный (Persistent) клип — не трогаем. */
  void triggerColumn(int col) { if (col < 0 || col >= COLS) return; oscOut("/composition/columns/" + std::to_string(col + 1) + "/connect", 1); curCol = col; capPlan(col);
    const ColM M = col < (int)COLM.size() ? COLM[size_t(col)] : ColM(); if (M.bpm > 0) cmp.bpm = M.bpm; ovTrans = M.trans > 0 ? M.trans : -1; ovTdur = M.tdur;
    for (int i = 0; i < (int)layers.size(); i++) { Layer& L = layers[size_t(i)]; const Group* g = grpById(L.grp); const Clip& cl = L.cell(col);
      if (L.igncol || (g && g->igncol) || (!cl.empty() && cl.igncol)) continue;
      if (L.active >= 0 && L.deck == VDECK && L.active != col && L.live().pers) continue;
      if (cl.empty() && (M.keepEmpty || stKeepEmpty)) continue;  // пустая ячейка колонки гасит слой (на выходе и в превью — пусто)
      trigger(i, col, true); }
    ovTrans = -1; csync.col = -1; if (M.sync && prefColSync) { csync.col = col; csync.deck = VDECK; csync.t0 = core.now() - startOff; }
    if (M.autoS > 0 && col + 1 < COLS) { capAt = core.now() + M.autoS; capCol = col + 1; } }
  /** Колонка группы: запуск только в слоях этой группы. */
  void grpColumn(int gid, int col) { { int gi = 0; for (size_t k = 0; k < GROUPS.size(); k++) if (GROUPS[k].id == gid) gi = int(k) + 1; oscOut("/composition/groups/" + std::to_string(gi) + "/columns/" + std::to_string(col + 1) + "/connect", 1); } for (int i = 0; i < (int)layers.size(); i++) { Layer& L = layers[size_t(i)]; if (L.grp != gid) continue; const Clip& cl = L.cell(col);  // как grpColumn 1.0.x
      if (L.igncol || cl.empty() || cl.igncol) continue; if (L.active >= 0 && L.deck == VDECK && L.active != col && L.live().pers) continue; trigger(i, col, true); } }
  // ── деки (как в 1.0.x: у каждой своя сетка; клипы в эфире играют дальше при смене деки) ──
  void fitAll() { for (auto& L : layers) L.fit(); if ((int)COLM.size() != COLS) COLM.resize(size_t(COLS)); }
  void insDeck(int at, const std::string& name = "") { at = std::max(0, std::min((int)DECKS.size(), at)); DECKS.insert(DECKS.begin() + at, name.empty() ? nextName("Дека 1", DECKS) : name);
    for (auto& L : layers) { L.fit(); L.dk.insert(L.dk.begin() + at, std::vector<Clip>(size_t(COLS))); L.dk.pop_back(); if (L.deck >= at) L.deck++; if (L.prevDeck >= at) L.prevDeck++; } VDECK = at; }
  void dupDeck() { const int src = VDECK; insDeck(src + 1, nextName(DECKS[size_t(src)], DECKS)); for (auto& L : layers) L.dk[size_t(src + 1)] = L.dk[size_t(src)]; }
  void rmDeck(int d) { if (DECKS.size() <= 1 || d < 0 || d >= (int)DECKS.size()) return;
    for (int i = 0; i < (int)layers.size(); i++) { Layer& L = layers[i]; if (L.active >= 0 && L.deck == d) { L.active = -1; L.curId = 0; } if (L.prevId && L.prevDeck == d) { L.prevId = 0; L.prevCol = -1; } L.fit(); L.dk.erase(L.dk.begin() + d); if (L.deck > d) L.deck--; if (L.prevDeck > d) L.prevDeck--; }
    DECKS.erase(DECKS.begin() + d); VDECK = std::min(VDECK, (int)DECKS.size() - 1); fitAll(); }
  void clearDeck() { for (int i = 0; i < (int)layers.size(); i++) { if (layers[i].deck == VDECK) stopLayer(i); layers[i].fit(); for (auto& c : layers[i].dk[size_t(VDECK)]) c = Clip(); } }
  // ── колонки ──
  void insCol(int at) { at = std::max(0, std::min(COLS, at)); COLS++; COLM.insert(COLM.begin() + std::min<size_t>(COLM.size(), size_t(at)), ColM());
    for (auto& L : layers) { for (auto& r : L.dk) r.insert(r.begin() + std::min<size_t>(r.size(), size_t(at)), Clip()); L.fit(); if (L.active >= at) L.active++; if (L.prevCol >= at) L.prevCol++; } if (curCol >= at) curCol++; fitAll(); }
  void dupCol(int c) { insCol(c + 1); for (auto& L : layers) for (auto& r : L.dk) r[size_t(c + 1)] = r[size_t(c)]; COLM[size_t(c + 1)].name = COLM[size_t(c)].name.empty() ? "" : nextName(COLM[size_t(c)].name, {}); }
  void rmCol(int c) { if (COLS <= 1 || c < 0 || c >= COLS) return;
    for (int i = 0; i < (int)layers.size(); i++) { Layer& L = layers[i]; if (L.active == c) { L.active = -1; L.curId = 0; } if (L.prevCol == c) { L.prevId = 0; L.prevCol = -1; } for (auto& r : L.dk) if (c < (int)r.size()) r.erase(r.begin() + c); if (L.active > c) L.active--; if (L.prevCol > c) L.prevCol--; }
    COLS--; if (c < (int)COLM.size()) COLM.erase(COLM.begin() + c); if (curCol == c) curCol = -1; else if (curCol > c) curCol--; if (selC >= COLS) selC = COLS - 1; fitAll(); }
  void clearCol(int c) { for (int i = 0; i < (int)layers.size(); i++) { if (layers[i].isLive(c)) stopLayer(i); layers[i].cell(c) = Clip(); } }
  // ── слои ──
  void insLayer(int at) { at = std::max(0, std::min((int)layers.size(), at)); Layer L; std::vector<std::string> nm; for (auto& x : layers) nm.push_back(x.name); L.name = nextName("Слой 1", nm); L.blend = defBlend; L.trans = defTrans; L.tdur = defTdur;
    if (at < (int)layers.size()) L.grp = layers[size_t(at)].grp; else if (at > 0) L.grp = layers[size_t(at - 1)].grp;
    layers.insert(layers.begin() + at, L); selL = at; tidyGroups(); }
  void dupLayer(int li) { if (li < 0 || li >= (int)layers.size()) return; Layer L = layers[size_t(li)]; std::vector<std::string> nm; for (auto& x : layers) nm.push_back(x.name); L.name = nextName(L.name, nm); L.active = -1; L.curId = L.prevId = 0; L.prevCol = -1; L.tStart = -1; layers.insert(layers.begin() + li, L); selL = li; }
  void rmLayer(int li) { if (layers.size() <= 1 || li < 0 || li >= (int)layers.size()) return; layers.erase(layers.begin() + li); selL = std::max(0, std::min(selL, (int)layers.size() - 1)); selC = -1; tidyGroups(); }
  void clearLayerClips(int li) { if (li < 0 || li >= (int)layers.size()) return; stopLayer(li); for (auto& r : layers[size_t(li)].dk) for (auto& c : r) c = Clip(); }
  void moveLayer(int from, int to) { if (from < 0 || from >= (int)layers.size()) return; to = std::max(0, std::min((int)layers.size() - 1, to)); if (from == to) return; Layer L = layers[size_t(from)]; layers.erase(layers.begin() + from); layers.insert(layers.begin() + to, L); selL = to; }
  // ── группы (слои группы идут подряд; строка группы — над верхним) ──
  std::vector<int> grpLayers(int gid) const { std::vector<int> r; for (int i = 0; i < (int)layers.size(); i++) if (layers[i].grp == gid) r.push_back(i); return r; }
  void tidyGroups() { GROUPS.erase(std::remove_if(GROUPS.begin(), GROUPS.end(), [&](const Group& g) { return grpLayers(g.id).empty(); }), GROUPS.end()); }
  int newGroup(const std::string& name = "") { int id = 1; for (auto& g : GROUPS) id = std::max(id, g.id + 1); Group g; g.id = id; std::vector<std::string> nm; for (auto& x : GROUPS) nm.push_back(x.name); g.name = name.empty() ? nextName("Группа 1", nm) : name; GROUPS.push_back(g); return id; }
  void joinGroup(int li, int gid) { if (li < 0 || li >= (int)layers.size()) return; layers[size_t(li)].grp = 0;
    if (gid) { auto idx = grpLayers(gid); if (!idx.empty()) { const int top = idx.front(), bot = idx.back(); int at = li; if (li < top - 1) at = top - 1; else if (li > bot + 1) at = bot + 1; if (at != li) { moveLayer(li, li < top ? at : at); li = selL; } } layers[size_t(li)].grp = gid; }
    tidyGroups(); }
  void grpNew() { if (selL < 0 || selL >= (int)layers.size()) return; const int g = newGroup(); layers[size_t(selL)].grp = g; selG = g; tidyGroups(); }
  int curGrp() const { if (grpById(selG)) return selG; return selL >= 0 && selL < (int)layers.size() ? layers[size_t(selL)].grp : 0; }
  void grpInsert(bool above) { const int g0 = curGrp(); int at; if (g0) { auto idx = grpLayers(g0); at = above ? idx.front() : idx.back() + 1; } else at = above ? selL : selL + 1;
    Layer L; std::vector<std::string> nm; for (auto& x : layers) nm.push_back(x.name); L.name = nextName("Слой 1", nm); layers.insert(layers.begin() + std::max(0, std::min((int)layers.size(), at)), L); selL = at; layers[size_t(at)].grp = newGroup(); selG = layers[size_t(at)].grp; }
  void grpAddLayer() { const int g = curGrp(); if (!g) return; auto idx = grpLayers(g); Layer L; std::vector<std::string> nm; for (auto& x : layers) nm.push_back(x.name); L.name = nextName("Слой 1", nm); L.grp = g; layers.insert(layers.begin() + idx.front(), L); selL = idx.front(); }
  void grpDup() { const int g = curGrp(); Group* G = grpById(g); if (!G) return; auto idx = grpLayers(g); std::vector<std::string> gn; for (auto& x : GROUPS) gn.push_back(x.name); const Group copy = *G; const int ng = newGroup(nextName(copy.name, gn));
    Group* N = grpById(ng); const int nid = N->id; const std::string nn = N->name; *N = copy; N->id = nid; N->name = nn;
    std::vector<Layer> add; for (int i : idx) { Layer L = layers[size_t(i)]; L.grp = ng; L.active = -1; L.curId = L.prevId = 0; L.prevCol = -1; L.tStart = -1; add.push_back(L); }
    layers.insert(layers.begin() + idx.front(), add.begin(), add.end()); selG = ng; }
  void grpUngroup(bool keep) { const int g = curGrp(); if (!g) return; auto idx = grpLayers(g);
    if (keep) for (int i : idx) layers[size_t(i)].grp = 0; else { if (idx.size() >= layers.size()) { status = "Нельзя удалить все слои композиции"; return; } for (int k = (int)idx.size() - 1; k >= 0; k--) layers.erase(layers.begin() + idx[size_t(k)]); selL = 0; }
    tidyGroups(); selG = 0; }
  int selG = 0;
  void addLayer() { Layer L; std::vector<std::string> nm; for (auto& x : layers) nm.push_back(x.name); L.name = nextName("Слой 1", nm); if (!selftest) { L.blend = defBlend; L.trans = defTrans; L.tdur = defTdur; } layers.insert(layers.begin(), L); if (selL >= 0) selL++; }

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
  /** Размер клипа: свой или «Авторазмер» слоя (0 — заполнить, 1 — вписать, 2 — растянуть), как в 1.0.x. */
  /** Режим размера: свой у клипа (0 вписать, 1 заполнить, 2 растянуть, 3 1:1, 4 по ширине, 5 по высоте) или «Авто» — как «Авторазмер» слоя; маска LED-экрана в «Авто» — всегда 1:1. */
  static int fitOf(const Clip& C, const Layer& L) { return C.fit >= 0 ? C.fit : C.cgen == cg::MASK ? 3 : L.autosize == 0 ? 1 : L.autosize == 1 ? 0 : 2; }
  void fitRect(int sw, int sh, int fit, float q[4]) const {
    const float W = float(cmp.W), H = float(cmp.H); float w = float(sw), h = float(sh);
    if (fit == 0) { const float k = std::min(W / sw, H / sh); w = sw * k; h = sh * k; } else if (fit == 1) { const float k = std::max(W / sw, H / sh); w = sw * k; h = sh * k; } else if (fit == 2) { w = W; h = H; }
    else if (fit == 4) { const float k = W / sw; w = sw * k; h = sh * k; } else if (fit == 5) { const float k = H / sh; w = sw * k; h = sh * k; }
    q[0] = -w / 2; q[1] = -h / 2; q[2] = w; q[3] = h;
  }

  /** Сцена для движка: слои снизу вверх; наплыв — два экземпляра, прозрачность ведёт движок. */
  int scrubId = 0;  /* клип, чей ползунок держат мышью: стоит на месте */
  double pvSeek = -1;  /* перемотка превью со шкалы клипа (время клипа) */ int pvId = 0, pvRun = 0, pvLive = 0; long long pvKey = -1; bool pvNeedPos = false, pvHas = false;  // превью: скрытый плеер / живой слой; pvHas — кадр готов (снимок 62)
  void syncEngine() {
    const double now = core.now();
    std::vector<ms::LayerCfg> list; std::vector<ms::AudioMix::In> auds; std::string sig;
    rtMap.clear(); imgMap.clear(); idLayer.clear(); rtNeedL.clear(); rtNeedComp = false;
    const bool anyGSolo = std::any_of(GROUPS.begin(), GROUPS.end(), [](const Group& g) { return g.solo; });
    const bool anySolo = std::any_of(layers.begin(), layers.end(), [](const Layer& L) { return L.solo; });
    std::vector<std::pair<int, int>> rtT; for (auto& L2 : layers) if (L2.active >= 0) { const Clip& C2 = L2.at(L2.deck, L2.active); if (C2.rtr == 1) rtT.push_back({C2.rtL, C2.rtC}); }
    rtHid.clear();
    pvId = 0; pvLive = 0; for (int i = (int)layers.size() - 1; i >= 0; i--) {
      Layer& L = layers[i];
      if (L.prevId && L.tStart >= 0 && now - L.tStart > L.ftd + 0.05) { L.prevId = 0; L.prevCol = -1; }
      const Group* G = grpById(L.grp); const bool hidden = L.bypass || (anySolo && !L.solo) || (G && (G->byp || (anyGSolo && !G->solo)));
      const float compK = G ? 1.f : cmp.master * cmp.op * (1 - boLevel);
      auto add = [&](int id, int dkI, int col, int fadeDir, bool setPos) {
        if (id <= 0 || col < 0) return; Clip& C = L.at(dkI, col); ms::LayerCfg c; c.id = id;
        std::shared_ptr<Media> m;
        idLayer[id] = i;
        if (!C.cam.empty()) {  // камера, карта захвата: живой вход ffmpeg (DirectShow), как в 1.0.x
          c.kind = 6; c.path = "live:-f dshow -rtbufsize 100M -i video=\"" + C.cam + "\""; c.sw = cmp.W; c.sh = cmp.H; c.play = true; c.rate = 1; c.vfps = 30; c.vcount = 30 * 3600 * 24;
          c.q[0] = -cmp.W / 2.f; c.q[1] = -cmp.H / 2.f; c.q[2] = float(cmp.W); c.q[3] = float(cmp.H);
        } else if (C.rtr >= 0) {  // видеомаршрутизатор: снимок слоя или прошлый кадр композиции (движку — «Пусто» ради часов)
          c.kind = 2; c.gen = "Пусто"; c.sw = cmp.W; c.sh = cmp.H; c.vfps = 60; c.vcount = 60 * 3600 * 24; c.play = true; c.rate = 1;
          c.q[0] = -cmp.W / 2.f; c.q[1] = -cmp.H / 2.f; c.q[2] = float(cmp.W); c.q[3] = float(cmp.H);
          rtMap[id] = {C.rtr, C.rtL, C.rtC}; if (C.rtr == 2) rtNeedComp = true; else if (C.rtL != i) rtNeedL.insert(C.rtL);
          sig += "R" + std::to_string(C.rtr) + "," + std::to_string(C.rtL) + "," + std::to_string(C.rtC) + ";";
        } else if (!C.ndi.empty()) {  // приём NDI: самый свежий кадр источника сети, на весь кадр композиции
          c.kind = 7; c.path = C.ndi; c.sw = cmp.W; c.sh = cmp.H; c.play = true; c.rate = 1; c.vfps = 60; c.vcount = 1;
          c.q[0] = -cmp.W / 2.f; c.q[1] = -cmp.H / 2.f; c.q[2] = float(cmp.W); c.q[3] = float(cmp.H);
        } else if (C.cgen >= 0 && C.cgen < cg::N) {  // генератор с текстом: картинку рисует Direct2D (движку — «Пусто»)
          const cg::GDef& G = cg::kG[C.cgen]; if ((int)C.gv.size() != G.np * 4) C.gv = defVals(G.par, G.np); if ((int)C.gtx.size() != G.np) C.gtx = cg::defText(C.cgen);
          c.kind = 2; c.gen = "Пусто"; c.sw = cmp.W; c.sh = cmp.H; c.vfps = 60; c.vcount = 60 * 3600 * 24; c.play = C.dir != 0 || C.tmode == 2; c.rate = std::max(0.0001, double(cmp.speed) * clipRate(C)); if (C.tmode == 2) { c.play = L.tcPlay; c.rate = 1; } if (setPos && C.tmode == 2) { c.setPos = true; c.pos = tcTarget(C, clipLen(C)); }
          if (C.cgen == cg::MASK) { const cg::Dims dd = cg::dims(C.gv.data()); fitRect(dd.W, dd.H, fitOf(C, L), c.q); c.sw = dd.W; c.sh = dd.H; }
          else { c.q[0] = -cmp.W / 2.f; c.q[1] = -cmp.H / 2.f; c.q[2] = float(cmp.W); c.q[3] = float(cmp.H); }
          cgMap[id] = {C.cgen, C.gv, C.gtx};
          for (float x : C.gv) { char b2[24]; snprintf(b2, sizeof b2, "%g,", x); sig += b2; } for (auto& t : C.gtx) sig += t + "\x1f";
        } else if (C.gen >= 0 && C.gen < m2::kGenN) {  // генератор шейдером: кадр размером с композицию
          if ((int)C.gv.size() != m2::kGen[C.gen].np * 4) C.gv = defVals(m2::kGen[C.gen].par, m2::kGen[C.gen].np);
          c.kind = 2; c.gen = m2::kGen[C.gen].n; genUni(C.gen, C.gv, c.gP, c.gC0, c.gC1); c.sw = cmp.W; c.sh = cmp.H; c.vfps = 60; c.vcount = 60 * 3600 * 24;
          c.play = C.dir != 0; c.rate = std::max(0.0, double(cmp.speed) * clipRate(C)); if (c.rate <= 0) { c.play = false; c.rate = 1; } if ((C.loop == 3 || C.loop == 1) && id == L.curId && layerPos(L) >= clipLen(C)) c.play = false;  /* «один раз»: генератор встаёт в конце */
          if (C.tmode == 2) { c.play = L.tcPlay; c.rate = 1; } if (setPos && C.tmode == 2) { c.setPos = true; c.pos = tcTarget(C, clipLen(C)); }
          c.q[0] = -cmp.W / 2.f; c.q[1] = -cmp.H / 2.f; c.q[2] = float(cmp.W); c.q[3] = float(cmp.H);
        } else if (auto mi = byId(C.media); mi && mi->img) {  // картинка: часы как у генератора, кадр — своя текстура (imgMap)
          if (!mi->ready || mi->w <= 0) return; c.kind = 2; c.gen = "Пусто"; c.sw = mi->w; c.sh = mi->h; c.vfps = 60; c.vcount = 60 * 3600 * 24;
          c.play = C.dir != 0; c.rate = std::max(0.0001, double(cmp.speed) * clipRate(C)); if (C.tmode == 2) { c.play = L.tcPlay; c.rate = 1; } if (setPos && C.tmode == 2) { c.setPos = true; c.pos = tcTarget(C, clipLen(C)); }
          fitRect(mi->w, mi->h, fitOf(C, L), c.q); imgMap[id] = C.media; sig += "I" + std::to_string(C.media) + ";";
        } else {
          m = byId(C.media);
          if (!m || !m->ready || !m->err.empty() || m->w <= 0) return;
          c.path = u8(m->path); c.kind = m->own ? 0 : 4; c.valpha = m->alpha; c.vpre = m->vdec; c.sw = m->w; c.sh = m->h; c.vfps = m->fps; c.vcount = std::max(1, int(m->dur * m->fps + 0.5));
          const double rate = C.tmode == 2 ? 1.0 : double(cmp.speed) * clipRate(C) * C.dir; c.play = C.tmode == 2 ? L.tcPlay : std::fabs(rate) > 1e-6; c.rate = c.play ? rate : 1; c.loop = C.loop == 3 ? 1 : C.loop; c.trim = C.trim;  // «один раз и стоп» — движку как «один раз»
          if (id == scrubId) { c.play = false; c.rate = 1; }  // ползунок держат — стоим
          if (setPos) { c.setPos = true; c.pos = id == pvId && pvSeek >= 0 ? pvSeek : C.tmode == 2 ? tcTarget(C, m->dur) : L.syncSeek && csync.col >= 0 ? std::fmod(std::max(0.0, core.now() - csync.t0) * cmp.speed * clipRate(C), m->dur) : L.seekPos >= 0 ? L.seekPos : C.dir < 0 ? std::max(0.0, (C.trim.on() ? trimSpan(m->dur, C.trim) : m->dur) - 0.04) : 0; }
          fitRect(m->w, m->h, fitOf(C, L), c.q);
        }
        c.alpha = C.noV ? 0.f : std::min(1.f, C.op * L.op * L.mst * compK * xfadeOf(L.xab));
        busAl[id] = C.noV ? 0.f : std::min(1.f, C.op * L.op * L.mst * compK); busSide[id] = L.xab;
        if (C.tmode == 2 && id == L.curId && L.tcBefore) c.alpha = 0;  /* плейбек по ТС: время клипа ещё не пришло — его не видно */
        c.bm = C.blend > 0 && C.blend <= kBlendN ? kBMeng[C.blend - 1] : kBMeng[std::max(0, std::min(kBlendN - 1, L.blend))];
        // наплыв внутри слоя: старый клип держится целиком, новый проявляется поверх — яркость ровная, нижние слои не просвечивают (как Resolume);
        // уход в пустоту (слой гасят) — старый гаснет
        { const int vf = fadeDir < 0 && L.active >= 0 && L.curId && L.tkEff() == 0 ? 0 : fadeDir;  /* у переходов-движений уходящему клипу тоже нужен ход перехода */ if (vf) { c.fadeDir = vf; c.fadeT0 = L.tStart; c.fadeDur = L.ftd; c.fadeCurve = 1; } }
        const Xf* xs[3] = {&cmp.xf, &L.xf, &C.xf}; layerInv(xs, c.inv);
        if (fxOk && !(C.chm[0] && C.chm[1] && C.chm[2] && C.chm[3])) { ms::FxItem e; e.k = "_chm"; e.id = "chm_" + std::to_string(id); for (int k = 0; k < 4; k++) e.P[k] = C.chm[k] ? 1.f : 0.f; c.fx.push_back(e); }  // кнопки R G B A клипа — каналы и прозрачность, как в Resolume
        for (auto* ch : {&C.fx, &L.fx}) for (auto& f : *ch) { ms::FxItem e; if (fxItem(f, e)) { e.id = f.id + "_" + std::to_string(id); c.fx.push_back(e); } }
        char b[512]; snprintf(b, sizeof b, "%d|%s|%s|%.4f|%d|%.4f|%d|%d|%d|%.4f,%.4f,%.4f,%.4f,%.2f,%.2f|%.3f|%.1f,%.1f,%.1f,%.1f|", c.id, c.path.c_str(), c.gen.c_str(), c.alpha, c.bm, c.rate, c.play, c.loop, fadeDir, c.inv[0], c.inv[1], c.inv[2], c.inv[3], c.inv[4], c.inv[5], c.fadeT0, c.q[0], c.q[1], c.q[2], c.q[3]); sig += b;  // размер кадра (режим ⤢) — тоже в подписи, иначе у играющего клипа не меняется
        for (int k = 0; k < 8; k++) { snprintf(b, sizeof b, "%g,", c.gP[k]); sig += b; } for (int k = 0; k < 4; k++) { snprintf(b, sizeof b, "%g,%g,", c.gC0[k], c.gC1[k]); sig += b; }
        for (auto& e : c.fx) { sig += e.k + ":"; for (float v : e.P) { snprintf(b, sizeof b, "%g,", v); sig += b; } for (int k = 0; k < 4; k++) { snprintf(b, sizeof b, "%g,%g,", e.C0[k], e.C1[k]); sig += b; } snprintf(b, sizeof b, "%g,%g,%g,%d,%d,%d,%g;", e.KC, e.tl, e.gw, e.on, e.n, e.effOnly, e.mix); sig += b; }
        if (c.trim.on()) { snprintf(b, sizeof b, "T%.3f,%.3f", c.trim.inS, c.trim.outS); sig += b; for (auto& x : c.trim.cuts) { snprintf(b, sizeof b, ",%.3f-%.3f", x.first, x.second); sig += b; } sig += ";"; }  // обрезка и вырезы — в подписи, иначе играющий клип их не видит
        if (setPos) { snprintf(b, sizeof b, "P%.3f;", c.pos); sig += b; }  // место перемотки — в подписи: тянешь ползунок — движок перематывает каждый кадр
        sig += ";";
        list.push_back(c);
        if (m && !m->wav.empty() && id != pvId && !rtHid.count(id)) { ms::AudioMix::In a; a.id = id; a.path = m->wav; a.vol = (L.mute || C.noA) ? 0.f : cmp.vol * L.vol * C.vol * cmp.master * L.mst * (G ? G->mst : 1.f);  /* мастер (M) — и звук, и видео: у слоя, группы и общий */ a.fadeDir = fadeDir; a.fadeT0 = L.tStart; a.fadeDur = L.ftd; a.pan = std::max(-1.f, std::min(1.f, L.pan + C.pan)); { auto addA = [&](std::vector<FxInst>& v) { for (auto& f : v) { if (!f.on || f.def < 0 || f.def >= m2::kFxN || strcmp(m2::kFx[f.def].st, "audio")) continue; const std::string k = m2::kFx[f.def].key;
            ms::AudioMix::AFx x; x.k = k == "a_bitcrush" ? 1 : k == "a_dist" ? 2 : k == "a_eq3" ? 3 : k == "a_flanger" ? 4 : k == "a_hipass" ? 5 : k == "a_lopass" ? 6 : 0; if (!x.k) continue;
            for (int q2 = 0; q2 < std::min(4, m2::kFx[f.def].np); q2++) x.p[q2] = f.v[size_t(q2) * 4]; x.mix = f.mix; a.fx.push_back(x); } };
          addA(C.fx); addA(L.fx); addA(cmp.fx); } auds.push_back(a); }
      };
      if (L.fadeWait) {  // наплыв начинается, когда у нового клипа есть первый кадр (видео через ffmpeg открывается не сразу) — иначе часть наплыва пропадает рывком
        bool ready = now - L.fadeAsk > 1.5 || L.active < 0; if (!ready) { const Clip& NC = L.at(L.deck, L.active); if (NC.media < 0 || isImg(NC)) ready = true; else { auto it = cl.find(L.curId); ms::LayerClock k; ready = it != cl.end() && it->second.has && core.clock(L.curId, k) && k.armed; } }
        if (ready) L.fadeWait = false; L.tStart = now; }
      if (!hidden && L.prevId) add(L.prevId, L.prevDeck, L.prevCol, -1, false);
      if (!hidden && L.active >= 0) add(L.curId, L.deck, L.active, L.prevId || (L.tStart >= 0 && L.curId) ? 1 : 0, L.needPos);
      if (!hidden && L.prevId && L.tkEff() == kTrBumper && L.bump.media >= 0 && L.tStart >= 0 && now - L.tStart < L.ftd) {  // видеозаставка поверх смены клипа: играет один раз за время перехода
        auto bm = byId(L.bump.media); if (bm && bm->ready && bm->err.empty()) { const bool fresh = L.bumpT0 != L.tStart; if (fresh) { L.bumpT0 = L.tStart; L.bumpId = nextId++; }
          L.bump.dir = 1; L.bump.loop = 3; L.bump.fit = 1; L.bump.speed = bm->img || bm->dur <= 0 ? 1.f : float(bm->dur / std::max(0.05, double(L.ftd))); add(L.bumpId, L.deck, EXTB, 0, fresh); } }
      if (i == 0 && gPvFileOn && gPvFile.media >= 0) {  // файл из «Файлов» — в превью своим скрытым плеером (без звука), пока не выбран клип в сетке
        if (selC >= 0) gPvFileOn = false; else { const long long key = -1000 - gPvFile.media; if (key != pvKey || !pvRun) { pvKey = key; pvRun = nextId++; pvNeedPos = true; } pvId = pvRun; add(pvId, VDECK, EXTF, 0, pvNeedPos); pvNeedPos = false; } }
      // превью (как 1.0.x): выбранный клип не в эфире — свой скрытый плеер без звука; в эфире — берём его живой кадр
      if (i == selL && selC >= 0 && selC < COLS && !L.cell(selC).empty()) {
        if (L.isLive(selC) && L.curId && !hidden) { pvLive = L.curId; }
        else { const long long key = ((long long)VDECK * 1000 + i) * 1000 + selC; if (key != pvKey || !pvRun) { pvKey = key; pvRun = nextId++; pvNeedPos = true; } pvId = pvRun; add(pvId, VDECK, selC, 0, pvNeedPos || pvSeek >= 0); pvNeedPos = false; pvSeek = -1; } }
      // маршрутизатор «слой + колонка»: клип этой ячейки не в эфире — играет скрытно (без звука), маршрутизатор берёт его кадр
      for (auto& tg : rtT) { if (tg.first != i || tg.second < 0 || tg.second >= COLS || L.at(L.deck, tg.second).empty() || (L.isLive(tg.second) && L.curId && !hidden)) continue;
        const long long key = ((long long)L.deck * 1000 + i) * 1000 + tg.second; int& rid = rtRun[key]; const bool fresh = !rid; if (fresh) rid = nextId++;
        if (rtHid.count(rid)) continue; rtHid[rid] = 100000 + i * 1000 + tg.second; add(rid, L.deck, tg.second, 0, fresh); }
      L.needPos = false; L.seekPos = -1; L.syncSeek = false;
    }
    { std::vector<ms::FxItem> cf; for (auto& f : cmp.fx) { ms::FxItem e; if (fxItem(f, e)) cf.push_back(e); } cfx.swap(cf); }
    for (auto it = cgMap.begin(); it != cgMap.end();) { bool used = false; for (auto& c : list) if (c.id == it->first) { used = true; break; } if (!used) it = cgMap.erase(it); else ++it; }
    for (auto& L : layers) { sig += "g" + std::to_string(L.grp) + "m" + std::to_string(L.maskMode) + ","; }
    if (sig != lastSig) { lastSig = sig; const std::string e = core.set(list); if (!e.empty()) lastErr = e; core.publishClocks(); }
    amix.set(auds);
  }
  /** Снимок слоя для маршрутизатора: источник на своём месте в кадре композиции (с эффектами), без матрицы и прозрачности слоя. */
  void snapLayer(const ms::EngineCore::Draw& d, int li, double t, double beats) {
    const auto& c = d.L->cfg; ID3D11ShaderResourceView* src = nullptr;
    auto cgi = cgMap.find(c.id); int ow, oh;
    if (cgi != cgMap.end()) { if (!cgrOk || cgi->second.g == cg::TICKER) return; src = cgr.draw(cgi->second.g, cgi->second.v, cgi->second.t, d.L->posAt(t), cmp.W, cmp.H, ow, oh, "lay" + std::to_string(c.id)); }
    else if (imgMap.count(c.id)) { auto m = byId(imgMap[c.id]); src = m ? imgSrv(*m) : nullptr; if (!src) return; }
    else if (c.kind == 2) { if (!fxOk) return; src = fx.gen(c.gen, c.gP, c.gC0, c.gC1, d.L->posAt(t), cmp.W, cmp.H); }
    const float r[4] = {c.q[0] + cmp.W / 2.f, c.q[1] + cmp.H / 2.f, c.q[2], c.q[3]};
    ID3D11ShaderResourceView* in = src ? comp.place(src, r) : comp.place(cl[c.id], r); if (!in) return;
    if (!c.fx.empty() && fxOk) { if (auto res = fx.run(in, cmp.W, cmp.H, c.fx, t, beats, true)) in = res; }
    snapTo(in, snapL[li]);
  }
  bool busWant[2] = {false, false}; std::map<int, float> busAl; std::map<int, int> busSide;  // шины кроссфейдера A и B для мониторов (как Resolume): прозрачность клипа без кроссфейдера и сторона слоя
  std::vector<int> capLayers;  // слои, которые берут срезы экранов (снимок слоя → источник среза)
  void renderEngine() {
    const auto t0 = std::chrono::steady_clock::now(); const double t = core.now();
    std::vector<ms::EngineCore::Draw> draws; core.tick(t, draws); core.publishClocks();
    for (auto& d : draws) if (d.up) comp.frame(cl[d.L->cfg.id], *d.up, d.L->vw, d.L->vh);
    for (auto& d : draws) if (d.vf) comp.frameVideo(cl[d.L->cfg.id], d.vf->px.data(), d.vf->w, d.vf->h, d.vf->rgba);
    const double beats = t * cmp.bpm / 60.0;
    if (comp.begin(cmp.W, cmp.H)) {
      const float qf0[4] = {-cmp.W / 2.f, -cmp.H / 2.f, float(cmp.W), float(cmp.H)};
      // переход-движение (как Resolume): по ходу k уходящий и входящий клипы сдвигаются, растут, переворачиваются; g = {масштаб X, Y, сдвиг X, Y}
      auto trGeom = [&](const ms::LayerCfg& c, float& a, float g[4], float sh[3]) -> bool { g[0] = g[1] = 1; g[2] = g[3] = 0; sh[1] = 0; if (!c.fadeDir || c.fadeDur <= 0) return false;
        auto li = idLayer.find(c.id); if (li == idLayer.end() || li->second < 0 || li->second >= (int)layers.size()) return false; const int tk = layers[size_t(li->second)].tkEff(); if (tk <= 0 && layers[size_t(li->second)].tcurve == 0) return false;
        double k = (t - c.fadeT0) / c.fadeDur; k = k < 0 ? 0 : k > 1 ? 1 : k; const float s = trEase(layers[size_t(li->second)].tcurve, float(k)); const bool in = c.fadeDir > 0; const float W = float(cmp.W), H = float(cmp.H); a = c.alpha;
        switch (tk) {
          case 0: if (in) a = c.alpha * std::max(0.f, std::min(1.f, s)); break;  // наплыв с выбранной кривой
          case 1: g[2] = in ? (1 - s) * W : -s * W; break; case 2: g[2] = in ? -(1 - s) * W : s * W; break;
          case 3: g[3] = in ? (1 - s) * H : -s * H; break; case 4: g[3] = in ? -(1 - s) * H : s * H; break;
          case 5: if (!in) { g[0] = g[1] = 1 + s * 2; a = c.alpha * (1 - s); } else a = c.alpha * s; break;
          case 6: if (!in) { g[0] = g[1] = std::max(0.f, 1 - s); } break;
          case 7: if (in) { g[0] = g[1] = std::max(0.001f, s); g[2] = -(1 - s) * W * 0.5f; } else { g[0] = g[1] = std::max(0.f, 1 - s); g[2] = s * W * 0.5f; } break;
          case 8: if (in) { if (s < 0.5f) a = 0; else g[1] = 2 * s - 1; } else { if (s >= 0.5f) a = 0; else g[1] = 1 - 2 * s; } break;
          case 9: if (in) { if (s < 0.5f) a = 0; else g[0] = 2 * s - 1; } else { if (s >= 0.5f) a = 0; else g[0] = 1 - 2 * s; } break;
          case 10: if (in) { g[0] = g[1] = std::max(0.001f, s); g[2] = (1 - s) * W * 0.35f; g[3] = -(1 - s) * H * 0.35f; } break;
          case 11: a = c.alpha * (in ? std::max(0.f, 2 * s - 1) : std::max(0.f, 1 - 2 * s)); break;
          case kTrBumper: a = (in ? k >= 0.5 : k < 0.5) ? c.alpha : 0.f; break;  // видеозаставка: клипы меняются резко посередине, поверх — ролик-заставка
          default: sh[0] = s; sh[1] = float(tk); sh[2] = in ? 1.f : 0.f; break;  // шейдер _trw
        } return true; };
      int curG = 0, curLi = -1; bool inMask = false;
      auto closeLayer = [&] { if (inMask) { comp.maskEnd(std::max(1, std::min(3, layers[size_t(curLi)].maskMode))); inMask = false; } };
      auto closeGroup = [&] { if (!curG) return; const Group* g = grpById(curG); const float ga = g ? std::min(1.f, g->op * g->mst * cmp.master * cmp.op * (1 - boLevel)) : 1.f; comp.groupEnd(ga, g ? kBMeng[std::max(0, std::min(kBlendN - 1, g->blend))] : 0); curG = 0; };
      // один клип в кадр (основной проход и превью): источник, эффекты, матрица; a — прозрачность, bm — наложение
      auto drawOne = [&](const ms::EngineCore::Draw& d, float a, int bmOv, const float* tg = nullptr, const float* sh = nullptr) {
        const auto& c0 = d.L->cfg; ms::LayerCfg cc = c0; if (bmOv >= 0) cc.bm = bmOv;
        if (sh && sh[1] > 0 && fxOk) { ms::FxItem f; f.k = "_trw"; f.id = "tr" + std::to_string(c0.id); f.P[0] = sh[0]; f.P[1] = sh[1]; f.P[2] = sh[2]; cc.fx.push_back(f); }
        float qf[4] = {qf0[0], qf0[1], qf0[2], qf0[3]}; if (tg) { for (float* q : {cc.q, qf}) { q[0] = q[0] * tg[0] + tg[2]; q[1] = q[1] * tg[1] + tg[3]; q[2] *= tg[0]; q[3] *= tg[1]; } }
        const auto& c = cc;
        ID3D11ShaderResourceView* gsrc = nullptr;
        auto cgi = cgMap.find(c.id);
        if (cgi != cgMap.end() && cgrOk) {
          const CgSrc& S = cgi->second; int ow = 0, oh = 0; const double lt = d.L->posAt(t);
          if (S.g == cg::TICKER) {  // бегущая строка: полоса один раз, движение — по часам слоя
            ID3D11ShaderResourceView* st = cgr.draw(S.g, S.v, S.t, lt, cmp.W, cmp.H, ow, oh, "lay" + std::to_string(c.id)); if (!st) return;
            int per, bh, yy; float tw; cgr.tickerGeom(S.v, S.t, cmp.H, per, bh, yy, tw);
            const double sp = (S.v[3 * 4] > 0.5f ? 1 : -1) * double(S.v[2 * 4]); double sh = std::fmod(lt * sp, double(per)); if (sh < 0) sh += per;
            for (double x = -per + sh; x < cmp.W; x += per) { const float q[4] = {float(x - cmp.W / 2.0), float(yy - cmp.H / 2.0), float(per), float(bh)}; comp.layerSrv(st, c.inv, q, a, c.bm); }
            return;
          }
          gsrc = cgr.draw(S.g, S.v, S.t, lt, cmp.W, cmp.H, ow, oh, "lay" + std::to_string(c.id)); if (!gsrc) return;
          if (S.g == cg::GRID && c.fx.empty()) { comp.layerSrv(gsrc, c.inv, c.q, a, c.bm);  // и бегущий маркер (шейдер _marker, как в 1.0.x)
            if (fxOk) { const float P0[8] = {0}, C1z[4] = {0}; float C0m[4] = {S.v[4], S.v[5], S.v[6], 1}; if (auto mk = fx.gen("_marker", P0, C0m, C1z, lt, cmp.W, cmp.H)) comp.layerSrv(mk, c.inv, c.q, a, c.bm); }
            return; }
        }
        else if (rtMap.count(c.id)) {  // маршрутизатор: готовый снимок (во весь кадр композиции)
          const RtSrc& R = rtMap[c.id]; Snap* S = nullptr;
          if (R.mode == 2) S = &snapComp;
          else if (R.L >= 0 && R.L < (int)layers.size()) { const int key = R.mode == 0 || layers[R.L].isLive(R.C) ? R.L : 100000 + R.L * 1000 + R.C; auto it = snapL.find(key); if (it != snapL.end()) S = &it->second; }  // ячейка не в эфире — кадр её скрытого плеера
          if (!S || !S->has) return; gsrc = S->srv.Get();
        }
        else if (imgMap.count(c.id)) { auto m = byId(imgMap[c.id]); gsrc = m ? imgSrv(*m) : nullptr; if (!gsrc) return; }
        else if (c.kind == 2) { if (!fxOk) return; gsrc = fx.gen(c.gen, c.gP, c.gC0, c.gC1, d.L->posAt(t), cmp.W, cmp.H); if (!gsrc) return; }
        if (c.fx.empty() || !fxOk) { if (gsrc) comp.layerSrv(gsrc, c.inv, c.q, a, c.bm); else comp.layer(cl[c.id], c.inv, c.q, a, c.bm); return; }
        // эффекты: источник — в кадр композиции на своё место, цепочка, результат — с матрицей слоя на весь кадр (как движок 1.0.x)
        const float r[4] = {c.q[0] + cmp.W / 2.f, c.q[1] + cmp.H / 2.f, c.q[2], c.q[3]};
        ID3D11ShaderResourceView* in = gsrc ? comp.place(gsrc, r) : comp.place(cl[c.id], r);
        ID3D11ShaderResourceView* res = in ? fx.run(in, cmp.W, cmp.H, c.fx, t, beats, true) : nullptr;
        if (res) comp.layerSrv(res, c.inv, qf, a, c.bm);
            };
      const ms::EngineCore::Draw* pvDraw = nullptr;
      for (auto& d : draws) {
        const auto& c = d.L->cfg;
        { auto rh = rtHid.find(c.id); if (rh != rtHid.end()) { snapLayer(d, rh->second, t, beats); continue; } }  // скрытый плеер маршрутизатора — только снимок, не в эфир
        if (pvId && c.id == pvId) { pvDraw = &d; continue; }  // скрытый плеер превью — не в эфир
        if (pvLive && c.id == pvLive) pvDraw = &d;
        { auto li = idLayer.find(c.id); const int lix = li == idLayer.end() ? -1 : li->second;
          if (lix != curLi) { closeLayer(); const int g = lix >= 0 && lix < (int)layers.size() ? layers[size_t(lix)].grp : 0;
            if (g != curG) { closeGroup(); if (g && comp.groupBegin()) curG = g; }
            curLi = lix; if (lix >= 0 && lix < (int)layers.size() && layers[size_t(lix)].maskMode > 0 && comp.maskBegin()) inMask = true; } }
        float a = c.alphaAt(t); float tg[4], tsh[3] = {0, 0, 0}; const bool geo = trGeom(c, a, tg, tsh);
        { auto li = idLayer.find(c.id); if (li != idLayer.end() && rtNeedL.count(li->second) && !rtMap.count(c.id)) snapLayer(d, li->second, t, beats); }
        if (a <= 0.001f) continue;
        drawOne(d, a, -1, geo && tsh[1] == 0 ? tg : nullptr, geo && tsh[1] > 0 ? tsh : nullptr);
      }
      closeLayer(); closeGroup();
      pvHas = false; if (pvDraw && ((selL >= 0 && selL < (int)layers.size() && selC >= 0) || gPvFileOn)) { const Clip& PC = gPvFileOn && selC < 0 ? gPvFile : layers[size_t(selL)].cell(selC);  // превью: клип со всеми своими настройками, без прозрачности слоя
        const float pop = PC.noV ? 0.f : std::max(0.f, std::min(1.f, PC.op));
        if (pvLive && pvDraw->L->cfg.id == pvLive && comp.capBegin()) {  // клип в эфире: превью = его слой целиком — с уходящим клипом и плавным переходом, как в композиции (без прозрачности слоя)
          for (auto& d : draws) { const auto& c = d.L->cfg; if ((pvId && c.id == pvId) || rtHid.count(c.id)) continue; auto li = idLayer.find(c.id); if (li == idLayer.end() || li->second != selL) continue;
            float a = c.alphaAt(t); float tg[4], tsh[3] = {0, 0, 0}; const bool geo = trGeom(c, a, tg, tsh); a = c.alpha > 1e-4f ? a / c.alpha : 0.f; if (c.id == pvLive) a *= pop;
            if (a > 0.001f) drawOne(d, std::min(1.f, a), 0, geo && tsh[1] == 0 ? tg : nullptr, geo && tsh[1] > 0 ? tsh : nullptr); }
          comp.capEnd(62); pvHas = true; }
        else if (comp.capBegin()) { drawOne(*pvDraw, pop, 0); comp.capEnd(62); pvHas = true; } }
      for (int lix : capLayers) { if (lix < 0 || lix >= 60 || !comp.capBegin()) continue;  // снимок слоя для среза (как Resolume: источник — слой N)
        for (auto& d : draws) { const auto& c = d.L->cfg; if (pvId && c.id == pvId) continue; auto li = idLayer.find(c.id); if (li == idLayer.end() || li->second != lix) continue; const float a = c.alphaAt(t); if (a > 0.001f) drawOne(d, a, 0); }
        comp.capEnd(lix); }
      for (int bs = 0; bs < 2; bs++) { if (!busWant[bs] || !comp.capBegin()) continue;  // шина A (60) и B (61): слои своей стороны и слои без стороны, без кроссфейдера
        for (auto& d : draws) { const auto& c = d.L->cfg; if (pvId && c.id == pvId) continue; auto sd = busSide.find(c.id); const int side = sd == busSide.end() ? 0 : sd->second; if (side && side != bs + 1) continue;
          auto ba = busAl.find(c.id); float fk = 1; if (c.fadeDir && c.fadeDur > 0) { double k = (t - c.fadeT0) / c.fadeDur; k = k < 0 ? 0 : k > 1 ? 1 : k; if (c.fadeCurve) k = k * k * (3 - 2 * k); fk = float(c.fadeDir > 0 ? k : 1 - k); } const float a = (ba == busAl.end() ? c.alpha : ba->second) * fk; if (a > 0.001f) drawOne(d, a, 0); }
        comp.capEnd(60 + bs); }
      if (!cfx.empty() && fxOk) { ID3D11ShaderResourceView* res = fx.run(comp.base(), cmp.W, cmp.H, cfx, t, beats, true); if (res) comp.replaceBase(res); }
      comp.end(0);
      if (rtNeedComp) snapTo(comp.outSrv(), snapComp);
    }
    if (cgrOk) cgr.endFrame();
    renderMs = renderMs * 0.9 + 0.1 * std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  }
  /** Позиция клипа 0..1 (для полоски в ячейке). */
  /** Синхронизация колонки (как 1.0.x): клипы колонки идут от общего времени запуска; ушёл больше чем на 2 кадра — подтягиваем. */
  /** Клипы в режиме «Таймкод»: кадр идёт за таймкодом — перемотали таймкод, клип перемотался; ушёл больше чем на 2 кадра — подтягиваем. */
  /** Плейбек по ТС: до времени клипа — пусто; ТС идёт — клип идёт ровно (подгонка только при расхождении больше допуска, не чаще раза в секунду);
   *  ТС пропал дольше допуска — клип встаёт на кадре ТС, а в режиме «идёт дальше» продолжает. */
  double tcLastV = -1, tcLastChg = -10;
  void stepTcClips() { const double fps = std::max(1.0, tcFpsV()), now = core.now(), v = tcNow(); if (std::fabs(v - tcLastV) > 1e-6) { tcLastV = v; tcLastChg = now; }
    for (auto& L : layers) { if (L.active < 0 || !L.curId) continue; Clip& C = L.at(L.deck, L.active); if (C.tmode != 2 || C.empty()) continue;
      const int tol = std::max(1, C.tcTol); const bool alive = tcClockSrc() || (now - tcLastChg) <= (tol + 1.0) / fps;
      const double start = std::max(0.0, tcx::parse(C.tco, fps)); const bool before = v < start - 0.5 / fps;
      bool play = before ? false : alive ? true : (C.tcFree && L.tcStarted);
      if (before) L.tcStarted = false; else if (alive) L.tcStarted = true;
      if (L.tcBefore != before) { L.tcBefore = before; if (before) L.needPos = true; }  // ТС ушёл раньше начала клипа — клип ждёт на первом кадре (пустой)
      if (L.tcPlay != play) { L.tcPlay = play; if (!play && !before) { L.needPos = true; L.syncCool = now + 1.0; } else if (play && alive) { L.needPos = true; L.syncCool = now + 1.0; } continue; }  // встал — точно на кадр ТС; пошёл — с кадра ТС
      if (!play || !alive || L.needPos) continue; const double len = clipLen(C), p = posOf(L.curId); if (p < 0 || len <= 0) continue;
      double d = std::fabs(p * len - tcTarget(C, len)); if (C.loop == 0) d = std::min(d, len - d);
      if (d > std::max(2.0, double(tol)) / fps && now > L.syncCool) { L.needPos = true; L.syncCool = now + 1.0; } } }
  void stepColSync() { stepTcClips();
    if (csync.col < 0) return; if (!prefColSync) { csync.col = -1; return; } const double el = (core.now() - csync.t0) * cmp.speed; int n = 0;
    for (auto& L : layers) { if (L.active != csync.col || L.deck != csync.deck || !L.curId || L.prevId) continue; Clip& C = L.at(L.deck, L.active); n++;
      if (C.media < 0 || C.dir <= 0 || C.loop != 0 || C.tmode == 2) continue; auto m = byId(C.media); if (!m || m->dur <= 0) continue;
      const double r = clipRate(C), tgt = std::fmod(el * r, m->dur), p = posOf(L.curId); if (p < 0) continue;
      double d = std::fabs(p * m->dur - tgt); d = std::min(d, m->dur - d); if (d > 2.0 / std::max(1.0, double(m->fps)) && core.now() > L.syncCool) { L.syncSeek = true; L.needPos = true; L.syncCool = core.now() + 0.5; } }  // позиция — в момент применения (render), потом полсекунды не трогаем: без дёрганья
    if (!n) csync.col = -1; }
  /** Доля прохода клипа 0…1. Генератор, текст, маршрутизатор: часы движка идут без длины — делим на «Цикл, с» (как в 1.0.x), иначе шкала прыгает. */
  double posOf(int id) { ms::LayerClock c; if (!id || !core.clock(id, c)) return -1; double dur = c.dur;
    for (auto& L : layers) { const bool cur = id == L.curId && L.active >= 0, prv = id == L.prevId && L.prevCol >= 0; if (!cur && !prv) continue;
      const Clip& C = L.at(cur ? L.deck : L.prevDeck, cur ? L.active : L.prevCol); if (C.media < 0 || isImg(C)) dur = clipLen(C); break; }
    if (dur <= 0) return -1; if (c.trim.on() && c.dur > 0) return ms::trimMap(c.play ? c.pos0 + (core.now() - c.t0) * c.rate : c.pos0, c.dur, c.loop, c.trim) / c.dur;  // обрезка: где сейчас в файле
    double p = (c.play ? c.pos0 + (core.now() - c.t0) * c.rate : c.pos0) / dur;
    if (c.loop == 1) return std::max(0.0, std::min(0.9999, p)); if (c.loop == 2) { double r = std::fmod(p, 2.0); if (r < 0) r += 2; return r < 1 ? r : 2 - r; } return p - std::floor(p); }

  // ── сохранение: простой текст (строка — объект, поля через «|») ──
  static std::string xfStr(const Xf& x) { char b[256]; snprintf(b, sizeof b, "%g %g %g %g %g %g %g %g %g %g", x.tx, x.ty, x.ax, x.ay, x.rot, x.sc, x.scw, x.sch, x.rx, x.ry); return b; }
  static void xfRead(const std::string& s, Xf& x) { sscanf(s.c_str(), "%f %f %f %f %f %f %f %f %f %f", &x.tx, &x.ty, &x.ax, &x.ay, &x.rot, &x.sc, &x.scw, &x.sch, &x.rx, &x.ry); }
  static std::string valStr(const PVals& v) { std::string r; char b[32]; for (float x : v) { snprintf(b, sizeof b, "%g ", x); r += b; } return r; }
  static PVals valRead(const std::string& s) { PVals v; std::istringstream in(s); float x; while (in >> x) v.push_back(x); return v; }
  static void fxSave(std::ostringstream& o, const char* who, int col, const std::vector<FxInst>& ch) {
    for (auto& f : ch) o << "fx|" << who << "|" << col << "|" << m2::kFx[f.def].k << "|" << f.on << "|" << valStr(f.v) << "|" << f.mix << "\n"; }
  std::string serialize() {
    anBases();
    std::ostringstream o; o << "MS2 1\n";
    auto nm = [](std::string x) { for (auto& ch : x) if (ch == '|' || ch == '\n' || ch == '\r' || ch == '\x1e') ch = ' '; return x; };
    { std::string n = cmp.notes; for (auto& ch : n) if (ch == '\n') ch = '\x1e'; else if (ch == '\r' || ch == '|') ch = ' '; if (!n.empty()) o << "notes|" << n << "\n"; }
    o << "cols|" << COLS << "\n"; for (int c = 0; c < (int)COLM.size(); c++) { if (!COLM[size_t(c)].name.empty()) o << "colname|" << c << "|" << nm(COLM[size_t(c)].name) << "\n"; { const ColM& M = COLM[size_t(c)]; if (M.color || M.sync || M.keepEmpty || M.trans || M.bpm > 0 || M.autoS > 0 || M.snap) o << "colp|" << c << "|" << M.color << " " << M.sync << " " << (M.keepEmpty ? 2 : 0) << " " << M.trans << " " << M.tdur << " " << M.bpm << " " << M.autoS << " " << M.snap << "\n"; } if (COLM[size_t(c)].tc) o << "coltc|" << c << "|" << nm(COLM[size_t(c)].tcv) << "\n"; }
    o << "decks|"; for (auto& d : DECKS) o << nm(d) << "\x1e"; o << "\n";
    for (auto& g : GROUPS) o << "group|" << g.id << "|" << nm(g.name) << "|" << g.op << " " << g.mst << " " << g.blend << " " << g.byp << " " << g.solo << " " << g.cl << " " << g.igncol << " " << g.lock << " " << g.color << "\n";
    for (auto& kv : DECKC) if (kv.second) o << "deckc|" << kv.first << "|" << kv.second << "\n";
    o << "comp|" << cmp.W << " " << cmp.H << " " << cmp.master << " " << cmp.vol << " " << cmp.speed << " " << cmp.bpm << " " << cmp.pan << " " << cmp.op << " " << cmp.boT << " " << cmp.xpos << " " << cmp.apDir << " " << cmp.apDur << " " << cmp.apLead << " " << cmp.xbeh << " " << cmp.xcurve << " " << cmp.apLoop << " " << cmp.snap << " " << cmp.deftrig << " " << cmp.deftgt << " " << cmp.xbtn << " " << cmp.xfT << "|" << xfStr(cmp.xf) << "\n";
    if (!cmp.name.empty() || !cmp.desc.empty() || cmp.fps > 0 || cmp.bpc != 8) { auto cl = [](std::string x) { for (auto& ch : x) { if (ch == '|') ch = '/'; if (ch == '\n') ch = '\x1f'; if (ch == '\r') ch = ' '; } return x; }; o << "cinfo|" << cl(cmp.name) << "|" << cl(cmp.desc) << "|" << cmp.fps << "|" << cmp.bpc << "\n"; }
    { bool any = false; for (int k = 0; k < 8; k++) any |= cmp.dash[k] != 0 || !cmp.dashN[k].empty(); if (any) { o << "dash|"; for (int k = 0; k < 8; k++) o << cmp.dash[k] << (k < 7 ? " " : "|"); for (int k = 0; k < 8; k++) { std::string x = cmp.dashN[k]; for (auto& ch : x) if (ch == '|' || ch == '\n' || ch == '\x1e') ch = ' '; o << x << (k < 7 ? "\x1e" : "\n"); } } }
    o << dashBindsSave();  // привязки ручек панели — часть композиции
    fxSave(o, "s", -1, cmp.fx); o << anSave("s", -1, cmp.an); for (size_t i = 0; i < cmp.fx.size(); i++) o << anSave(("sf" + std::to_string(i)).c_str(), -1, cmp.fx[i].an);
    for (auto& L : layers) {
      o << "layer|" << L.name << "|" << L.op << " " << L.vol << " " << L.mute << " " << L.bypass << " " << L.blend << " " << L.trans << " " << L.tdur << " " << L.mst << " " << L.pan << " " << L.apDir << " " << L.apLoops << " " << L.maskMode << " " << L.xab << " " << L.autosize << " " << L.beat << " " << L.apLoop << " " << L.solo << " " << L.grp << " " << L.igncol << " " << L.color << " " << L.lock << " " << L.first << " " << L.fstart << " " << L.cmpct << "|" << xfStr(L.xf) << "\n";
      if (L.tkind || L.tcurve) o << "ltk|" << L.tkind << "|" << L.tcurve << "\n";
      if (L.bump.media >= 0) if (auto bm = byId(L.bump.media)) o << "lbump|" << u8(bm->path) << "\n";
      fxSave(o, "l", -1, L.fx); o << anSave("l", -1, L.an); for (size_t i = 0; i < L.fx.size(); i++) o << anSave(("lf" + std::to_string(i)).c_str(), -1, L.fx[i].an);
      Layer& LL = const_cast<Layer&>(L);
      for (int dI = 0; dI < (int)DECKS.size(); dI++) for (int c0 = 0; c0 < COLS; c0++) { const Clip& C = LL.at(dI, c0); const int c = dI * 1000 + c0; std::string src;
        if (!C.cam.empty()) src = "cam:" + C.cam; else if (C.rtr >= 0) src = "rtr:" + std::to_string(C.rtr) + "," + std::to_string(C.rtL) + "," + std::to_string(C.rtC); else if (C.cgen >= 0) src = std::string("cgen:") + cg::kG[C.cgen].n; else if (!C.ndi.empty()) src = "ndi:" + C.ndi; else if (C.gen >= 0) src = std::string("gen:") + m2::kGen[C.gen].n; else if (auto m = C.media >= 0 ? byId(C.media) : nullptr) src = u8(m->path); else continue;
        o << "clip|" << c << "|" << src << "|" << C.op << " " << C.speed << " " << C.vol << " " << C.dir << " " << C.loop << " " << C.fit << " " << C.blend << " " << C.noA << " " << C.noV << " " << C.tcOn << " " << C.ap << " " << C.aploops << " " << C.trans << " " << C.tmode << " " << C.len << " " << C.chm[0] << " " << C.chm[1] << " " << C.chm[2] << " " << C.chm[3] << " " << C.apt << " " << C.color << " " << C.igncol << " " << C.pers << " " << C.trig << " " << C.beats << " " << C.snap << " " << (C.tgt + 10) << "|" << xfStr(C.xf) << "|" << valStr(C.gv) << "|" << C.name << "|" << C.tcv << "|" << [&] { std::string j; for (auto& t : C.gtx) { std::string x = t; for (auto& ch : x) if (ch == '|' || ch == '\n') ch = ' '; j += x + "\x1e"; } return j; }() << "|" << C.tco << "|" << C.thumbF << "|" << C.trim.inS << " " << C.trim.outS << [&] { std::string j; for (auto& c2 : C.trim.cuts) j += " " + std::to_string(c2.first) + ":" + std::to_string(c2.second); return j; }() << "|" << C.tcTol << " " << C.tcFree << " " << C.tcLink << "|" << C.cue[0] << " " << C.cue[1] << " " << C.cue[2] << " " << C.cue[3] << " " << C.cue[4] << " " << C.cue[5] << " " << C.pan << "\n";
        if (C.ctk >= 0 || C.ctd >= 0) o << "ctr|" << c << "|" << C.ctk << "|" << C.ctd << "\n";
        fxSave(o, "c", c, C.fx); o << anSave("c", c, C.an); for (size_t i = 0; i < C.fx.size(); i++) o << anSave(("cf" + std::to_string(i)).c_str(), c, C.fx[i].an); }
    }
    return o.str();
  }
  bool save(const std::wstring& p) { const std::string s = serialize(); FILE* f = _wfopen(p.c_str(), L"wb"); if (!f) return false; fwrite(s.data(), 1, s.size(), f); fclose(f); return true; }
  bool load(const std::wstring& p) {
    FILE* f = _wfopen(p.c_str(), L"rb"); if (!f) return false; std::string s; char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f);
    if (!deserialize(s, false)) return false; compPath = p; undoReset(); return true;
  }
  /** Из текста (файл или снимок отмены); keep — оставить в эфире то, что играет (отмена/повтор). */
  bool deserialize(const std::string& s, bool keep) {
    if (s.rfind("MS2", 0) != 0) return false;
    const int oCols = COLS; const auto oDecks = DECKS; const auto oGroups = GROUPS;
    const auto oColm = COLM; COLS = 9; COLM.assign(9, ColM()); DECKS = {"Дека 1"}; GROUPS.clear(); DECKC.clear();
    std::vector<std::string> dB;  // привязки ручек панели из файла (строки dbind|…)
    std::vector<Layer> ls; Comp c2; std::istringstream in(s); std::string line;
    auto split = [](const std::string& l) { std::vector<std::string> v; size_t a = 0, k; while ((k = l.find('|', a)) != std::string::npos) { v.push_back(l.substr(a, k - a)); a = k + 1; } v.push_back(l.substr(a)); return v; };
    while (std::getline(in, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      auto v = split(line); if (v.empty()) continue;
      if (v[0] == "notes" && v.size() >= 2) { std::string n = v[1]; for (size_t k = 2; k < v.size(); k++) n += " " + v[k]; for (auto& ch : n) if (ch == '\x1e') ch = '\n'; cmp.notes = n; }
      if (v[0] == "cols" && v.size() >= 2) { COLS = std::max(1, std::min(200, atoi(v[1].c_str()))); COLM.assign(size_t(COLS), ColM()); }
      else if (v[0] == "colp" && v.size() >= 3) { const int c = atoi(v[1].c_str()); if (c >= 0 && c < (int)COLM.size()) { ColM& M = COLM[size_t(c)]; unsigned cc = 0; int sy = 0, ce = 0; sscanf(v[2].c_str(), "%u %d %d %d %f %f %f %d", &cc, &sy, &ce, &M.trans, &M.tdur, &M.bpm, &M.autoS, &M.snap); M.color = cc; M.sync = sy; M.keepEmpty = ce == 2; /* старое «1 — гасит» теперь по умолчанию */ } }
      else if (v[0] == "deckc" && v.size() >= 3) DECKC[atoi(v[1].c_str())] = (uint32_t)strtoul(v[2].c_str(), nullptr, 10);
      else if (v[0] == "coltc" && v.size() >= 3) { const int c = atoi(v[1].c_str()); if (c >= 0 && c < (int)COLM.size()) { COLM[size_t(c)].tc = true; COLM[size_t(c)].tcv = v[2]; } }
      else if (v[0] == "colname" && v.size() >= 3) { const int c = atoi(v[1].c_str()); if (c >= 0 && c < (int)COLM.size()) COLM[size_t(c)].name = v[2]; }
      else if (v[0] == "decks" && v.size() >= 2) { std::vector<std::string> dd; size_t p0 = 0, q0; while ((q0 = v[1].find('\x1e', p0)) != std::string::npos) { dd.push_back(v[1].substr(p0, q0 - p0)); p0 = q0 + 1; } if (!dd.empty()) DECKS = dd; }
      else if (v[0] == "group" && v.size() >= 4) { Group g; g.id = atoi(v[1].c_str()); g.name = v[2]; int by = 0, so = 0, cl = 0, ig = 0, lk = 0; unsigned gc = 0; sscanf(v[3].c_str(), "%f %f %d %d %d %d %d %d %u", &g.op, &g.mst, &g.blend, &by, &so, &cl, &ig, &lk, &gc); g.byp = by; g.solo = so; g.cl = cl; g.igncol = ig; g.lock = lk; g.color = gc; if (g.id > 0) GROUPS.push_back(g); }
      else if (v[0] == "dbind" && v.size() >= 3) dB.push_back(line);
      else if (v[0] == "cinfo" && v.size() >= 2) { c2.name = v[1]; if (v.size() >= 3) { c2.desc = v[2]; for (auto& ch : c2.desc) if (ch == '\x1f') ch = '\n'; }  if (v.size() >= 5) { c2.fps = (float)atof(v[3].c_str()); c2.bpc = atoi(v[4].c_str()) == 16 ? 16 : 8; } }
      else if (v[0] == "dash" && v.size() >= 2) { sscanf(v[1].c_str(), "%f %f %f %f %f %f %f %f", &c2.dash[0], &c2.dash[1], &c2.dash[2], &c2.dash[3], &c2.dash[4], &c2.dash[5], &c2.dash[6], &c2.dash[7]);
        if (v.size() >= 3) { size_t p0 = 0; for (int k = 0; k < 8; k++) { const size_t e = v[2].find('\x1e', p0); c2.dashN[k] = v[2].substr(p0, e == std::string::npos ? std::string::npos : e - p0); if (e == std::string::npos) break; p0 = e + 1; } } }
      else if (v[0] == "comp" && v.size() >= 3) { { int al = 1; sscanf(v[1].c_str(), "%d %d %f %f %f %f %f %f %f %f %d %d %d %d %d %d %d %d %d %d %f", &c2.W, &c2.H, &c2.master, &c2.vol, &c2.speed, &c2.bpm, &c2.pan, &c2.op, &c2.boT, &c2.xpos, &c2.apDir, &c2.apDur, &c2.apLead, &c2.xbeh, &c2.xcurve, &al, &c2.snap, &c2.deftrig, &c2.deftgt, &c2.xbtn, &c2.xfT); c2.xbtn = std::max(0, std::min(3, c2.xbtn)); c2.xfT = std::max(0.f, std::min(60.f, c2.xfT)); c2.deftgt = std::max(0, std::min(2, c2.deftgt)); c2.apLoop = al; c2.snap = std::max(0, std::min(2, c2.snap)); c2.deftrig = std::max(0, std::min(2, c2.deftrig)); } xfRead(v[2], c2.xf); }
      else if (v[0] == "lbump" && v.size() >= 2 && !ls.empty() && !v[1].empty()) { ls.back().bump = Clip(); ls.back().bump.media = addFile(wd(v[1])); }
      else if (v[0] == "ltk" && v.size() >= 2 && !ls.empty()) { ls.back().tkind = std::max(0, std::min(kTrKindN - 1, atoi(v[1].c_str()))); if (v.size() >= 3) ls.back().tcurve = std::max(0, std::min(kTrCurveN - 1, atoi(v[2].c_str()))); }
      else if (v[0] == "layer" && v.size() >= 4) { Layer L; L.name = v[1]; int mu = 0, by = 0; int al = 1, so = 0, ig = 0, lk = 0, fi = 0, fs = 0, cp = 0; unsigned lc = 0; sscanf(v[2].c_str(), "%f %f %d %d %d %d %f %f %f %d %d %d %d %d %d %d %d %d %d %u %d %d %d %d", &L.op, &L.vol, &mu, &by, &L.blend, &L.trans, &L.tdur, &L.mst, &L.pan, &L.apDir, &L.apLoops, &L.maskMode, &L.xab, &L.autosize, &L.beat, &al, &so, &L.grp, &ig, &lc, &lk, &fi, &fs, &cp); L.cmpct = cp; L.igncol = ig; L.color = lc; L.lock = lk; L.first = fi; L.fstart = fs; L.fit(); L.mute = mu; L.bypass = by; L.apLoop = al; L.solo = so; xfRead(v[3], L.xf); ls.push_back(L); }
      else if (v[0] == "clip" && v.size() >= 5 && !ls.empty()) { const int cv = atoi(v[1].c_str()), dI = cv / 1000, col = cv % 1000; if (col < 0 || col >= COLS || dI < 0 || dI >= (int)DECKS.size()) continue; Clip C; int na = 0, nv = 0;
        int tco = 0, ch0 = 1, ch1 = 1, ch2 = 1, ch3 = 1, cig = 0, cpe = 0; unsigned cc = 0; sscanf(v[3].c_str(), "%f %f %f %d %d %d %d %d %d %d %d %d %d %d %f %d %d %d %d %d %u %d %d %d %d %d %d", &C.op, &C.speed, &C.vol, &C.dir, &C.loop, &C.fit, &C.blend, &na, &nv, &tco, &C.ap, &C.aploops, &C.trans, &C.tmode, &C.len, &ch0, &ch1, &ch2, &ch3, &C.apt, &cc, &cig, &cpe, &C.trig, &C.beats, &C.snap, &C.tgt); C.tgt = C.tgt >= 9 && C.tgt <= 12 ? C.tgt - 10 : -1;  /* старые файлы: цель клипа — как в композиции */ C.snap = std::max(0, std::min(3, C.snap)); C.beats = std::max(1, std::min(4096, C.beats)); C.tmode = std::max(0, std::min(2, C.tmode)); C.color = cc; C.igncol = cig; C.pers = cpe;
        C.noA = na; C.noV = nv; C.tcOn = tco; C.chm[0] = ch0; C.chm[1] = ch1; C.chm[2] = ch2; C.chm[3] = ch3; xfRead(v[4], C.xf); if (v.size() >= 7) C.name = v[6]; if (v.size() >= 8 && !v[7].empty()) C.tcv = v[7]; if (v.size() >= 10 && !v[9].empty()) C.tco = v[9]; if (v.size() >= 11) C.thumbF = v[10]; if (v.size() >= 12) { std::istringstream ti(v[11]); ti >> C.trim.inS >> C.trim.outS; std::string cut; while (ti >> cut) { double x0 = 0, x1 = 0; if (sscanf(cut.c_str(), "%lf:%lf", &x0, &x1) == 2 && x1 > x0) C.trim.cuts.push_back({x0, x1}); } } if (v.size() >= 13) { int fr = 0, lk = 0; if (sscanf(v[12].c_str(), "%d %d %d", &C.tcTol, &fr, &lk) >= 1) { C.tcTol = std::max(1, std::min(250, C.tcTol)); C.tcFree = fr; C.tcLink = lk; } } if (v.size() >= 14) { float pn = 0; if (sscanf(v[13].c_str(), "%lf %lf %lf %lf %lf %lf %f", &C.cue[0], &C.cue[1], &C.cue[2], &C.cue[3], &C.cue[4], &C.cue[5], &pn) >= 7) C.pan = std::max(-1.f, std::min(1.f, pn)); }
        if (v[2].rfind("cam:", 0) == 0) C.cam = v[2].substr(4);
        else if (v[2].rfind("rtr:", 0) == 0) { sscanf(v[2].c_str() + 4, "%d,%d,%d", &C.rtr, &C.rtL, &C.rtC); C.rtr = std::max(0, std::min(2, C.rtr)); }
        else if (v[2].rfind("cgen:", 0) == 0) { C.cgen = cg::byName(v[2].substr(5)); if (C.cgen < 0) continue; C.gv = defVals(cg::kG[C.cgen].par, cg::kG[C.cgen].np); C.gtx = cg::defText(C.cgen);
          if (v.size() >= 6) { PVals g = valRead(v[5]); if (g.size() == C.gv.size()) C.gv = g; }
          if (v.size() >= 9) { std::vector<std::string> tt; size_t p0 = 0, q0; while ((q0 = v[8].find('\x1e', p0)) != std::string::npos) { tt.push_back(v[8].substr(p0, q0 - p0)); p0 = q0 + 1; } if (tt.size() == C.gtx.size()) C.gtx = tt; } }
        else if (v[2].rfind("ndi:", 0) == 0) C.ndi = v[2].substr(4);
        else if (v[2].rfind("gen:", 0) == 0) { C.gen = genByName(v[2].substr(4)); if (C.gen < 0) continue; C.gv = defVals(m2::kGen[C.gen].par, m2::kGen[C.gen].np);
          if (v.size() >= 6) { PVals g = valRead(v[5]); if (g.size() == C.gv.size()) C.gv = g; } }
        else C.media = addFile(wd(v[2]));
        ls.back().fit(); ls.back().at(dI, col) = C; }
      else if (v[0] == "an" && v.size() >= 7) { Anim a; if (!anRead(v, a)) continue; const std::string& w = v[1]; const int cv = atoi(v[2].c_str()); const int fi = w.size() > 2 ? atoi(w.c_str() + 2) : -1;
        AnMap* m = nullptr;
        if (w == "s") m = &c2.an; else if (w.rfind("sf", 0) == 0) { if (fi >= 0 && fi < (int)c2.fx.size()) m = &c2.fx[size_t(fi)].an; }
        else if (!ls.empty()) { Layer& L = ls.back(); if (w == "l") m = &L.an; else if (w.rfind("lf", 0) == 0) { if (fi >= 0 && fi < (int)L.fx.size()) m = &L.fx[size_t(fi)].an; }
          else { L.fit(); const int dI = cv / 1000, col = cv % 1000; if (dI >= 0 && dI < (int)DECKS.size() && col >= 0 && col < COLS) { Clip& K = L.at(dI, col); if (w == "c") m = &K.an; else if (w.rfind("cf", 0) == 0 && fi >= 0 && fi < (int)K.fx.size()) m = &K.fx[size_t(fi)].an; } } }
        if (m) (*m)[v[3]] = a; }
      else if (v[0] == "ctr" && v.size() >= 4 && !ls.empty()) { const int cv = atoi(v[1].c_str()), dI = cv / 1000, col = cv % 1000; if (col >= 0 && col < COLS && dI >= 0 && dI < (int)DECKS.size()) { Clip& C = ls.back().at(dI, col); C.ctk = std::max(-1, std::min(kTrKindN - 1, atoi(v[2].c_str()))); C.ctd = std::min(60.f, float(atof(v[3].c_str()))); if (C.ctd < 0) C.ctd = -1; } }
      else if (v[0] == "fx" && v.size() >= 6) { const int d = fxByKey(v[3]); if (d < 0) continue; FxInst fi = FxInst::make(d); fi.on = v[4] == "1"; PVals x = valRead(v[5]); if (x.size() == fi.v.size()) fi.v = x; if (v.size() >= 7 && !v[6].empty()) fi.mix = std::max(0.f, std::min(1.f, float(atof(v[6].c_str()))));
        if (v[1] == "s") c2.fx.push_back(fi); else if (ls.empty()) continue; else if (v[1] == "l") ls.back().fx.push_back(fi); else { const int cv = atoi(v[2].c_str()), dI = cv / 1000, col = cv % 1000; ls.back().fit(); if (col >= 0 && col < COLS && dI < (int)DECKS.size()) ls.back().at(dI, col).fx.push_back(fi); } }
    }
    if (ls.empty()) { COLS = oCols; COLM = oColm; DECKS = oDecks; GROUPS = oGroups; return false; }
    for (auto& L : ls) { L.fit(); if (L.grp && !grpById(L.grp)) L.grp = 0; }
    c2.W = std::max(16, std::min(8192, c2.W)); c2.H = std::max(16, std::min(8192, c2.H));
    if (keep) { for (size_t i = 0; i < ls.size() && i < layers.size(); i++) { Layer& o = layers[i]; Layer& n = ls[i]; n.active = o.active; n.ext = o.ext; n.extPrev = o.extPrev; n.deck = std::min(o.deck, (int)DECKS.size() - 1); n.prevDeck = o.prevDeck; n.curId = o.curId; n.prevId = o.prevId; n.prevCol = o.prevCol; n.tStart = o.tStart; n.apLp = o.apLp; if (n.active >= COLS || n.at(n.deck, std::max(0, n.active)).empty()) { n.active = -1; n.curId = 0; } }
      const int sl = selL, sc = selC; layers = ls; cmp = c2; selL = std::min(sl, (int)layers.size() - 1); selC = std::min(sc, COLS - 1); VDECK = std::min(VDECK, (int)DECKS.size() - 1); return true; }
    layers = ls; cmp = c2; selL = 0; selC = -1; VDECK = 0; curCol = -1; dashBindsLoad(dB);  // ручки панели — из этой композиции
    for (int i = 0; i < (int)layers.size(); i++) if (layers[size_t(i)].first) for (int c = 0; c < COLS; c++) if (!layers[size_t(i)].cell(c).empty()) { trigger(i, c); break; }  // «Запускать первый клип при загрузке»
    selL = 0; selC = -1; return true;
  }
  // ── отмена и повтор: снимки состояния (тот же текст, что в файле); снимок — когда мышь отпущена и что-то поменялось ──
  std::vector<std::string> undoSt; int undoI = -1; int undoTick = 0;
  void undoReset() { undoSt.clear(); undoSt.push_back(serialize()); undoI = 0; }
  void undoWatch() {
    if (++undoTick % 10) return; if (ImGui::IsAnyMouseDown() || ImGui::GetIO().WantTextInput) return;
    std::string s = serialize(); if (undoI >= 0 && undoI < (int)undoSt.size() && undoSt[size_t(undoI)] == s) return;
    undoSt.resize(size_t(undoI + 1)); undoSt.push_back(std::move(s)); if (undoSt.size() > 100) undoSt.erase(undoSt.begin()); undoI = (int)undoSt.size() - 1;
  }
  bool canUndo() const { return undoI > 0; } bool canRedo() const { return undoI + 1 < (int)undoSt.size(); }
  void undo() { undoWatch0(); if (!canUndo()) return; undoI--; deserialize(undoSt[size_t(undoI)], true); status = "Отменено"; }
  void redo() { if (!canRedo()) return; undoI++; deserialize(undoSt[size_t(undoI)], true); status = "Повторено"; }
  void undoWatch0() { std::string s = serialize(); if (undoI >= 0 && undoSt[size_t(undoI)] != s) { undoSt.resize(size_t(undoI + 1)); undoSt.push_back(s); undoI++; } }
  void newComp() { dashBindsLoad({}); COLM.assign(9, ColM()); COLS = 9; DECKS = {"Дека 1"}; GROUPS.clear(); VDECK = 0; curCol = -1; layers.clear(); cmp = Comp(); for (int i = 0; i < 3; i++) addLayer(); selL = 0; selC = -1; compPath.clear(); undoReset(); }
};
App A;
bool mmOpen = false;  // окно «Медиаменеджер»
void snapshot(); void copyImage(ID3D11ShaderResourceView* sv); void saveDiag(); void identifyDisplays(); bool testCard = false, showOutFps = false, showOutInfo = false;  /* «Показать FPS», «Показать информацию о дисплее» на выходах */  // «Показать тестовую таблицу» на выходах
float uiS() { if (prefZoom > 0) return prefZoom / 100.f; return A.hwnd ? std::max(1.f, ImGui_ImplWin32_GetDpiScaleForHwnd(A.hwnd)) : 1.f; }

// ───────── вывод на экраны: окно без рамки на весь монитор, композиция вписана с сохранением пропорций ─────────
struct Mon { RECT r; std::string name; bool primary; };
std::vector<Mon> listMonitors() {
  std::vector<Mon> v;
  EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR hm, HDC, LPRECT, LPARAM lp) -> BOOL {
    MONITORINFOEXW mi = {}; mi.cbSize = sizeof mi; GetMonitorInfoW(hm, &mi);
    auto* out = reinterpret_cast<std::vector<Mon>*>(lp); Mon m; m.r = mi.rcMonitor; m.primary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
    DISPLAY_DEVICEW dd = {}; dd.cb = sizeof dd; std::wstring nm = mi.szDevice; if (EnumDisplayDevicesW(mi.szDevice, 0, &dd, 0) && dd.DeviceString[0]) nm = dd.DeviceString;
    m.name = u8(nm); out->push_back(m); return TRUE; }, reinterpret_cast<LPARAM>(&v));
  std::sort(v.begin(), v.end(), [](const Mon& a, const Mon& b) { return a.r.left != b.r.left ? a.r.left < b.r.left : a.r.top < b.r.top; });
  return v;
}
struct OutWin { HWND h = nullptr; ComPtr<IDXGISwapChain1> sc; ComPtr<ID3D11RenderTargetView> rtv; RECT r = {}; std::string name; int screen = -1; /* −1 — вся композиция */ };
struct Outputs {
  std::vector<OutWin> wins; ComPtr<ID3D11VertexShader> vs; ComPtr<ID3D11PixelShader> ps, psA; ComPtr<ID3D11SamplerState> smp; ComPtr<ID3D11BlendState> blA; bool ok = false; std::string err;
  /** Надпись поверх выхода (FPS, сведения о дисплее): текстура и место; nullptr — нет. */
  std::function<ID3D11ShaderResourceView*(size_t, const OutWin&, D3D11_VIEWPORT&)> overlay;
  bool init() {
    static const char* src = R"(
Texture2D T : register(t0); SamplerState S : register(s0);
struct O { float4 p : SV_Position; float2 uv : TEXCOORD0; };
O vsm(uint id : SV_VertexID) { O o; float2 q = float2(id == 1 ? 2.0 : 0.0, id == 2 ? 2.0 : 0.0); o.uv = q; o.p = float4(q.x * 2 - 1, 1 - q.y * 2, 0, 1); return o; }
float4 psm(O i) : SV_Target { float4 c = T.Sample(S, i.uv); return float4(c.rgb, 1); }
float4 psa(O i) : SV_Target { return T.Sample(S, i.uv); })";
    ComPtr<ID3DBlob> b, e;
    if (FAILED(D3DCompile(src, strlen(src), "out", nullptr, nullptr, "vsm", "vs_5_0", 0, 0, &b, &e)) || FAILED(A.dev->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vs))) { err = "вывод: vs"; return false; }
    b.Reset(); e.Reset();
    if (FAILED(D3DCompile(src, strlen(src), "out", nullptr, nullptr, "psm", "ps_5_0", 0, 0, &b, &e)) || FAILED(A.dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &ps))) { err = "вывод: ps"; return false; }
    b.Reset(); e.Reset(); if (SUCCEEDED(D3DCompile(src, strlen(src), "out", nullptr, nullptr, "psa", "ps_5_0", 0, 0, &b, &e))) A.dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &psA);
    { D3D11_BLEND_DESC bd = {}; auto& t = bd.RenderTarget[0]; t.BlendEnable = TRUE; t.SrcBlend = D3D11_BLEND_ONE; t.DestBlend = D3D11_BLEND_INV_SRC_ALPHA; t.BlendOp = D3D11_BLEND_OP_ADD; t.SrcBlendAlpha = D3D11_BLEND_ONE; t.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; t.BlendOpAlpha = D3D11_BLEND_OP_ADD; t.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL; A.dev->CreateBlendState(&bd, &blA); }
    D3D11_SAMPLER_DESC sd = {}; sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; sd.MaxLOD = D3D11_FLOAT32_MAX;
    A.dev->CreateSamplerState(&sd, &smp); ok = true; return true;
  }
  int find(const RECT& r) const { for (size_t i = 0; i < wins.size(); i++) if (EqualRect(&wins[i].r, &r)) return int(i); return -1; }
  static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l);
  bool open(const Mon& mon, int screen = -1) {
    if (!ok) return false;
    if (const int k = find(mon.r); k >= 0) { wins[k].screen = screen; return true; }
    static bool reg = false; if (!reg) { WNDCLASSEXW wc = {sizeof wc, 0, proc, 0, 0, GetModuleHandleW(nullptr), nullptr, LoadCursorW(nullptr, IDC_ARROW), (HBRUSH)GetStockObject(BLACK_BRUSH), nullptr, L"Mediaserver2Out", nullptr}; RegisterClassExW(&wc); reg = true; }
    OutWin o; o.r = mon.r; o.name = mon.name; o.screen = screen;
    o.h = CreateWindowExW(WS_EX_TOOLWINDOW, L"Mediaserver2Out", L"Медиасервер 2 — выход", WS_POPUP, mon.r.left, mon.r.top, mon.r.right - mon.r.left, mon.r.bottom - mon.r.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!o.h) return false;
    ComPtr<IDXGIDevice> dd; ComPtr<IDXGIAdapter> ad; ComPtr<IDXGIFactory2> f; A.dev.As(&dd); dd->GetAdapter(&ad); ad->GetParent(IID_PPV_ARGS(&f));
    DXGI_SWAP_CHAIN_DESC1 sd = {}; sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.SampleDesc.Count = 1; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount = 2; sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    sd.Width = UINT(mon.r.right - mon.r.left); sd.Height = UINT(mon.r.bottom - mon.r.top);
    if (FAILED(f->CreateSwapChainForHwnd(A.dev.Get(), o.h, &sd, nullptr, nullptr, &o.sc))) { DestroyWindow(o.h); return false; }
    f->MakeWindowAssociation(o.h, DXGI_MWA_NO_ALT_ENTER);
    ComPtr<ID3D11Texture2D> bb; o.sc->GetBuffer(0, IID_PPV_ARGS(&bb)); A.dev->CreateRenderTargetView(bb.Get(), nullptr, &o.rtv);
    ShowWindow(o.h, SW_SHOWNOACTIVATE); SetWindowPos(o.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    wins.push_back(o); return true;
  }
  void close(int i) { if (i < 0 || i >= (int)wins.size()) return; HWND h = wins[i].h; wins[i].rtv.Reset(); wins[i].sc.Reset(); wins.erase(wins.begin() + i); if (h) DestroyWindow(h); }
  void closeHwnd(HWND h) { for (size_t i = 0; i < wins.size(); i++) if (wins[i].h == h) { close(int(i)); return; } }
  void closeAll() { while (!wins.empty()) close(int(wins.size()) - 1); }
  /** Кадр композиции на все выходы; vsync — только в главном окне, здесь Present(0). */
  /** Кадр на все выходы: src(screen, W, H) — композиция или экран; vsync — только в главном окне, здесь Present(0). */
  void draw(const std::function<ID3D11ShaderResourceView*(int, int&, int&)>& srcOf) {
    if (!ok || wins.empty()) return;
    ID3D11DeviceContext* c = A.ctx.Get(); const float blk[4] = {0, 0, 0, 1};
    for (auto& o : wins) {
      int W = 0, H = 0; ID3D11ShaderResourceView* src = srcOf(o.screen, W, H);
      if (!src || W <= 0 || H <= 0) { ID3D11RenderTargetView* rt = o.rtv.Get(); c->ClearRenderTargetView(rt, blk); o.sc->Present(0, 0); continue; }
      const float ow = float(o.r.right - o.r.left), oh = float(o.r.bottom - o.r.top), k = std::min(ow / W, oh / H);
      ID3D11RenderTargetView* rt = o.rtv.Get(); c->OMSetRenderTargets(1, &rt, nullptr); c->ClearRenderTargetView(rt, blk);
      D3D11_VIEWPORT vp = {(ow - W * k) / 2, (oh - H * k) / 2, W * k, H * k, 0, 1}; c->RSSetViewports(1, &vp);
      c->IASetInputLayout(nullptr); c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
      c->VSSetShader(vs.Get(), nullptr, 0); c->PSSetShader(ps.Get(), nullptr, 0); c->PSSetShaderResources(0, 1, &src); ID3D11SamplerState* ss = smp.Get(); c->PSSetSamplers(0, 1, &ss);
      c->OMSetBlendState(nullptr, nullptr, 0xffffffff); c->RSSetState(nullptr); c->Draw(3, 0);
      if (overlay && psA && blA) { D3D11_VIEWPORT v2 = {}; if (ID3D11ShaderResourceView* ov = overlay(size_t(&o - wins.data()), o, v2)) {  // надпись поверх (FPS, сведения о дисплее)
          c->RSSetViewports(1, &v2); c->PSSetShader(psA.Get(), nullptr, 0); c->PSSetShaderResources(0, 1, &ov); c->OMSetBlendState(blA.Get(), nullptr, 0xffffffff); c->Draw(3, 0); c->OMSetBlendState(nullptr, nullptr, 0xffffffff); } }
      ID3D11ShaderResourceView* nul = nullptr; c->PSSetShaderResources(0, 1, &nul);
      o.sc->Present(0, 0);
    }
  }
};
Outputs OUTS;
LRESULT CALLBACK Outputs::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_KEYDOWN && w == VK_ESCAPE) { OUTS.closeHwnd(h); return 0; }
  if (m == WM_CLOSE) { OUTS.closeHwnd(h); return 0; }
  if (m == WM_SETCURSOR && LOWORD(l) == HTCLIENT) { SetCursor(nullptr); return TRUE; }
  return DefWindowProcW(h, m, w, l);
}
/** F — выход на экран: первый не основной монитор (если он один — основной); повторно — закрыть все выходы. */
// ───────── экраны и слайсы (как «Экраны» программы 1.0.x / Advanced Output в Resolume) ─────────
struct Slice { std::string name = "Слайс"; bool on = true; float in[5] = {960, 540, 1920, 1080, 0}, out[5] = {960, 540, 1920, 1080, 0}; int flip = 0; bool soft = false; float sf[5] = {0, 0, 0, 0, 1}; int softMode = 0; float sg[4] = {2, 2, 2, 1}, slum = 0.5f, spow = 2, blc[3] = {0, 0, 0}; float br = 0, ct = 0, rgb[3] = {0, 0, 0}; bool bbg = false, lock = false, solo = false; int src = -1 /*-1 композиция, 0..59 слой, 62 превью, -10-k экран k*/; bool corner = false; float pts[8] = {0}; /*углы выхода: лв, пв, пн, лн*/ int gx = 1, gy = 1; bool bez = false; std::vector<float> wp; /*сетка деформации (Warping, как Resolume): (gx+1)·(gy+1) точек*/ };
struct SMask { bool on = true, keep = true; int shape = 1; float c[5] = {960, 540, 1920, 1080, 0}; };
struct Screen { std::string name = "Экран"; int w = 1920, h = 1080; bool on = true; float op = 1; bool hasMon = false; RECT mon = {}; bool ndi = false; std::string ndiNm; std::vector<Slice> sl; std::vector<SMask> mk; };
int gMonSrc[4] = {-1, -2, -1, -2}; bool gMonChk[4] = {false, true, true, true}; bool gMonOn[4] = {true, true, false, false}; bool gMonTw[4] = {true, true, true, true};  /* рамка трансформации клипа на превью */  /* 3-й и 4-й мониторы — по «Вид → Добавить монитор», как в Resolume */  // фон по умолчанию — шахматка (как Resolume)  // мониторы (как 1.0.18): -1 композиция, -2 превью, 0..59 слой, -10-k выход k
std::vector<Screen> SCR; int selS = 0, selSl = 0; bool scrPanelVis = false; ms::ScreenRun SRUN; bool srunOk = false; bool scrDirty = true;
std::string nextScrName() { for (int n = (int)SCR.size() + 1;; n++) { const std::string v = "Экран " + std::to_string(n); bool used = false; for (auto& t : SCR) used |= t.name == v; if (!used) return v; } }
ms::ScrDesc scrDesc(const Screen& S) {
  ms::ScrDesc d; d.w = S.w; d.h = S.h; d.on = S.on; d.op = S.op;
  bool anySolo = false; for (auto& l : S.sl) anySolo |= l.on && l.solo;
  // «соло» как в Resolume: на выходе только такие слайсы
  for (auto& l : S.sl) { if (!l.on || (anySolo && !l.solo)) continue; ms::ScrSlice x; for (int i = 0; i < 5; i++) { x.in[i] = l.in[i]; x.out[i] = l.out[i]; } x.flip = l.flip; x.soft = l.soft; for (int i = 0; i < 5; i++) x.sf[i] = l.sf[i]; x.softMode = l.softMode; for (int i = 0; i < 4; i++) x.sg[i] = l.sg[i]; x.slum = l.slum; x.spow = l.spow; for (int i = 0; i < 3; i++) x.blc[i] = l.blc[i];
    x.src = l.src == 63 ? (A.selL >= 0 && A.selL < 60 ? A.selL : -1) : l.src; /* 63 — выбранный слой (как Resolume) */ if (l.corner) { if ((l.gx > 1 || l.gy > 1) && l.wp.size() == size_t(2 * (l.gx + 1) * (l.gy + 1))) { x.pts = l.wp; x.gx = l.gx; x.gy = l.gy; x.bez = l.bez; } else x.pts.assign(l.pts, l.pts + 8); } x.bbg = l.bbg; x.br = l.br; x.ct = l.ct; for (int i = 0; i < 3; i++) x.rgb[i] = l.rgb[i]; x.fast = l.in[4] == 0 && !l.flip && !l.soft && !l.corner; d.slices.push_back(x); }
  for (auto& m : S.mk) { if (!m.on) continue; ms::ScrMask x; x.keep = m.keep; x.shape = m.shape; for (int i = 0; i < 5; i++) x.c[i] = m.c[i]; d.masks.push_back(x); }
  return d;
}
/** Имя для нового или дублированного слайса/экрана — следующий свободный номер (как в Resolume, без «копия»). */
std::string nextSlName(const Screen& T) { for (int n = (int)T.sl.size() + 1;; n++) { const std::string v = "Слайс " + std::to_string(n); bool used = false; for (auto& l : T.sl) used |= l.name == v; if (!used) return v; } }
std::string nextScrName(); 
Screen newScreen(int n) { Screen S; S.name = "Экран " + std::to_string(n); S.w = A.cmp.W; S.h = A.cmp.H; Slice l; l.name = "Слайс 1";
  l.in[0] = A.cmp.W / 2.f; l.in[1] = A.cmp.H / 2.f; l.in[2] = float(A.cmp.W); l.in[3] = float(A.cmp.H); for (int i = 0; i < 4; i++) l.out[i] = l.in[i]; S.sl.push_back(l); return S; }
/** Мониторы, назначенные экранам, показывают свои экраны; выходы экранов без монитора закрываются. */
void syncScreenOutputs() {
  if (!scrDirty) return; scrDirty = false; auto ms = listMonitors();
  for (int i = (int)OUTS.wins.size() - 1; i >= 0; i--) { const int s = OUTS.wins[i].screen; if (s < 0) continue;
    if (s >= (int)SCR.size() || !SCR[s].hasMon || !SCR[s].on || !EqualRect(&SCR[s].mon, &OUTS.wins[i].r)) OUTS.close(i); }
  for (int i = 0; i < (int)SCR.size(); i++) { if (!SCR[i].hasMon || !SCR[i].on) continue; for (auto& m : ms) if (EqualRect(&m.r, &SCR[i].mon)) OUTS.open(m, i); }
}
/** NDI-выход экрана: кадр экрана (со слайсами и масками) читается без ожидания — кадр прошлого такта, как у композиции. */
struct ScrNdi { ms::ndi::Send tx; std::string nm; ComPtr<ID3D11Texture2D> st[3]; int w = 0, h = 0, k = 0; bool have[3] = {false, false, false}; double last = 0; };
std::vector<std::unique_ptr<ScrNdi>> SNDI;
std::string scrNdiName(const Screen& S) { return S.ndiNm.empty() ? "Медиасервер 2 — " + S.name : S.ndiNm; }
void syncScreenNdi() {
  if (SNDI.size() < SCR.size()) SNDI.resize(SCR.size());
  for (size_t i = 0; i < SNDI.size(); i++) {
    const bool want = i < SCR.size() && SCR[i].ndi && SCR[i].on && ms::ndi::Lib::get().ok();
    if (!want) { if (SNDI[i]) SNDI[i].reset(); continue; }
    const std::string nm = scrNdiName(SCR[i]);
    if (SNDI[i] && SNDI[i]->nm != nm) SNDI[i].reset();
    if (!SNDI[i]) { SNDI[i] = std::make_unique<ScrNdi>(); SNDI[i]->nm = nm; if (!SNDI[i]->tx.start(nm, 60)) { A.status = "NDI экрана: " + SNDI[i]->tx.err; SCR[i].ndi = false; SNDI[i].reset(); } }
  }
  while (SNDI.size() > SCR.size()) SNDI.pop_back();
}
void sendScreenNdi(size_t i, ID3D11Texture2D* tex) {  // как у композиции: кадр забираем с ожиданием (раньше без ожидания — кадры терялись, в NDI был чёрный)
  if (i >= SNDI.size() || !SNDI[i] || !tex) return; ScrNdi& N = *SNDI[i];
  const double now = tcx::nowS(); if (now - N.last < 1.0 / 60 - 0.002) return; N.last = now;  // 60 к/с, как NDI композиции
  D3D11_TEXTURE2D_DESC d; tex->GetDesc(&d);
  if ((int)d.Width != N.w || (int)d.Height != N.h) { N.w = d.Width; N.h = d.Height; N.k = 0; for (auto& h2 : N.have) h2 = false;
    D3D11_TEXTURE2D_DESC sd = d; sd.BindFlags = 0; sd.Usage = D3D11_USAGE_STAGING; sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ; sd.MiscFlags = 0;
    for (auto& t : N.st) { t.Reset(); if (FAILED(A.dev->CreateTexture2D(&sd, nullptr, &t))) { N.w = 0; return; } } }
  A.ctx->CopyResource(N.st[N.k].Get(), tex); N.have[N.k] = true;
  const int r = (N.k + 1) % 3; N.k = r;  // самый старый из трёх — давно готов, ожидание почти нулевое
  if (!N.have[r]) return;
  D3D11_MAPPED_SUBRESOURCE m; if (FAILED(A.ctx->Map(N.st[r].Get(), 0, D3D11_MAP_READ, 0, &m))) return;
  static std::vector<uint8_t> px; px.resize(size_t(N.w) * N.h * 4);
  for (int y = 0; y < N.h; y++) memcpy(&px[size_t(y) * N.w * 4], (const uint8_t*)m.pData + size_t(y) * m.RowPitch, size_t(N.w) * 4);
  A.ctx->Unmap(N.st[r].Get(), 0); N.tx.video(px.data(), N.w, N.h);
}
bool anyScrNdi() { for (auto& n : SNDI) if (n) return true; return false; }
void scrNdiAudio(const float* a, int n, int sr) { for (auto& x : SNDI) if (x) x->tx.audio(a, n, sr); }
/** Экраны, которые сейчас нужны (на выходе, в NDI или открыт в панели), — из кадра композиции. */
void renderScreens(bool panelOpen) {
  { std::vector<int> need; auto want = [&](int s) { if (s >= 0 && s < 60 && std::find(need.begin(), need.end(), s) == need.end()) need.push_back(s); };
    for (int k = 0; k < 2; k++) A.busWant[k] = false; for (int k = 0; k < 4; k++) if (gMonOn[k] && (gMonSrc[k] == -4 || gMonSrc[k] == -5)) A.busWant[-4 - gMonSrc[k]] = true;
    for (int k = 0; k < 4; k++) if (gMonOn[k]) want(gMonSrc[k] == -3 ? A.selL : gMonSrc[k]); bool selUsed = false; for (auto& S : SCR) for (auto& l : S.sl) if (l.on) { want(l.src == 63 ? A.selL : l.src); selUsed |= l.src == 63; } A.capLayers = need;
    static int lastSel = -9; if (selUsed && lastSel != A.selL) scrDirty = true; lastSel = A.selL; }  // слои для срезов и мониторов
  if (!srunOk || SCR.empty()) return;
  std::vector<ID3D11ShaderResourceView*> caps(64, nullptr); for (int n = 0; n < 64; n++) caps[size_t(n)] = A.comp.capSrv(n); if (!A.pvHas) caps[62] = nullptr;
  for (int i = 0; i < (int)SCR.size(); i++) {
    const bool nd = size_t(i) < SNDI.size() && SNDI[i];
    bool need = (panelOpen && i == selS) || nd || gMonSrc[0] == -10 - i || gMonSrc[1] == -10 - i || (gMonOn[2] && gMonSrc[2] == -10 - i) || (gMonOn[3] && gMonSrc[3] == -10 - i); for (auto& w : OUTS.wins) need |= w.screen == i;
    if (need) { ID3D11Texture2D* t = SRUN.render(scrDesc(SCR[i]), A.comp.outSrv(), A.cmp.W, A.cmp.H, size_t(i), &caps); if (nd) sendScreenNdi(size_t(i), t); }
  }
}
void toggleOutput() {
  if (!OUTS.wins.empty()) { OUTS.closeAll(); for (auto& S : SCR) S.hasMon = false; A.status = "Выход закрыт"; return; }
  auto ms = listMonitors(); if (ms.empty()) return;
  const Mon* pick = &ms[0]; for (auto& m : ms) if (!m.primary) { pick = &m; break; }
  A.status = OUTS.open(*pick) ? "Выход: " + pick->name + (pick->primary ? " (основной — Esc закрывает)" : "") : "Выход не открылся";
}
// ───────── ярлыки (данные; логика — ниже)
struct Bind { int in = 0 /*0 клавиша, 1 нота, 2 контроллер, 3 OSC*/, code = 0, ch = 0; std::string osc; int tg = 0 /*0 клип, 1 колонка, 2 параметр, 3 очистить слой, 4 затемнение, 5 выход, 6 след. колонка, 7 пред. колонка, 8 остановить всё*/, li = 0, col = 0; std::string key; float mn = 0, mx = 1; int last = -1;
  int mode = 0 /*нота: 0 переключатель, 1 пианино, 2 значение; контроллер: 0 абсолютный, 1 кнопка*/; bool inv = false, b16 = false /*DMX 16 бит: канал и следующий*/; float val = 1 /*режим «значение»*/; bool held = false; };
std::vector<Bind> BINDS; int learnMode = 0 /*0 нет, 1 клавиатура, 2 MIDI, 3 OSC, 4 DMX*/; Bind learnT; bool learnHas = false; bool oscOn = true; int oscPort = 7000; tcx::OscRx OSCRX; std::vector<std::string> oscLog;
// ───────── DMX-входы (как в 1.0.x: Art-Net — сеть · подсеть · вселенная, sACN — вселенная; смещение каналов) ─────────
struct DmxIn { int proto = 0 /*0 Art-Net, 1 sACN*/, net = 0, sub = 0, uni = 0, off = 0; bool on = true; int u() const { return proto ? std::max(1, uni) : ((net & 127) << 8) | ((sub & 15) << 4) | (uni & 15); } };
std::vector<DmxIn> DMXI; tcx::SacnRx SACN; std::vector<int> sacnUnis;
// ───────── таймкод: источник, часы, запуск колонок и клипов (как в 1.0.x) ─────────
struct TcSet { int src = 0 /*0 внутр., 1 часы ПК, 2 MTC, 3 LTC, 4 Art-Net*/, fps = 1 /*24/25/30*/; bool run = false; double base = 0, t0 = 0; std::string mtcDev, ltcDev, artIp, artFrom; int artPort = 6454; } TCS;
tcx::XClock XC; tcx::ArtRx ART; ms::LineIn LIN;
/** Все MIDI-входы открываются один раз: MTC — с выбранного (или первого), ноты и контроллеры — в ярлыки. */
std::vector<std::unique_ptr<tcx::MidiIn>> MIDIS; std::string midiErr; double midiScanT = -100;
void midiOpenAll() {
  const auto ds = tcx::MidiIn::devices(); if (MIDIS.size() == ds.size()) return; MIDIS.clear(); midiErr.clear();
  for (int i = 0; i < (int)ds.size(); i++) { auto m = std::make_unique<tcx::MidiIn>(); m->clk = &XC; if (!m->start(i)) midiErr = m->err; MIDIS.push_back(std::move(m)); }
}
void midiMtc(bool on, const std::string& dev) { int first = -1; for (auto& m : MIDIS) if (m->on() && first < 0) first = m->idx;
  for (auto& m : MIDIS) m->mtc = on && m->on() && (dev.empty() ? m->idx == first : m->dev == dev); }
uint64_t midiQf() { uint64_t n = 0; for (auto& m : MIDIS) n += m->qf; return n; } uint64_t linSeq = 0; int tcStarted = -1; std::string tcErr; double tcLast = -1, tcLastWall = 0;
const char* kTcSrc[] = {"Внутр. TC", "Часы ПК", "MTC (MIDI)", "LTC (аудиовход)", "Art-Net"};
double tcFpsV() { return TCS.fps == 0 ? 24 : TCS.fps == 1 ? 25 : 30; }
bool tcExt() { return TCS.src >= 2; }
void tcApply() {
  ART.stop(); midiMtc(false, ""); LIN.stop(); ART.tcOn = TCS.src == 4; LIN.wantFft = false; XC.reset(); tcErr.clear(); tcLast = -1; ART.clk = &XC;
  if (TCS.src == 2) { midiOpenAll(); midiMtc(true, TCS.mtcDev); if (MIDIS.empty()) tcErr = "MTC: нет MIDI-входов"; else { bool any = false; for (auto& m : MIDIS) any |= m->mtc; if (!any) tcErr = "MTC: " + (midiErr.empty() ? std::string("вход не открылся") : midiErr); } }
  if (TCS.src == 3) { LIN.now = tcx::nowS; LIN.wantLtc = true; if (!LIN.start(TCS.ltcDev)) tcErr = "LTC: " + LIN.err; }
  if ((TCS.src == 4 || std::any_of(DMXI.begin(), DMXI.end(), [](const DmxIn& d) { return d.on && d.proto == 0; })) && !ART.start(TCS.artIp, TCS.artPort, TCS.artFrom)) { std::lock_guard<std::mutex> l(ART.m); tcErr = "Art-Net: " + ART.err; }
  tcStarted = TCS.src;
}
double tcNow() {
  if (tcExt()) return XC.get();
  if (TCS.src == 1) { SYSTEMTIME st; GetLocalTime(&st); return st.wHour * 3600.0 + st.wMinute * 60 + st.wSecond + st.wMilliseconds / 1000.0; }
  return TCS.base + (TCS.run ? tcx::nowS() - TCS.t0 : 0);
}
bool tcClockSrc() { return TCS.src == 1; }
bool tcRunning() { return TCS.src == 1 || (tcExt() ? XC.live() && !XC.hold : TCS.run); }
std::string tcStr(double t) { return tcx::fmt(t, tcFpsV()); }
/** Запуск по таймкоду: колонки (и колонки групп) и клипы, чьё время пройдено с прошлого кадра (как tcTick 1.0.x). */
/** Приём DMX: Art-Net — тем же сокетом, что таймкод (включается, если есть вход Art-Net); sACN — свой сокет по вселенным. */
void dmxApply() { tcStarted = -1; std::vector<int> su; for (auto& d : DMXI) if (d.on && d.proto == 1) su.push_back(d.u()); if (su != sacnUnis) { sacnUnis = su; SACN.start(su); } }
int dmxVal(int input, int ch) {  // ch — 1..512 (со смещением входа); −1 — нет данных
  if (input < 0 || input >= (int)DMXI.size() || !DMXI[size_t(input)].on) return -1; const DmxIn& d = DMXI[size_t(input)]; const int k = ch - 1 + d.off; if (k < 0 || k >= 512) return -1;
  if (d.proto == 0) { std::lock_guard<std::mutex> l(ART.dm); auto it = ART.dmx.find(d.u()); return it == ART.dmx.end() ? -1 : it->second[size_t(k)]; }
  std::lock_guard<std::mutex> l(SACN.dm); auto it = SACN.dmx.find(d.u()); return it == SACN.dmx.end() ? -1 : it->second[size_t(k)]; }
void tcTick() {
  if (tcStarted != TCS.src) tcApply();
  if (TCS.src == 3) { std::lock_guard<std::mutex> l(LIN.m); if (LIN.ltcSeq != linSeq) { linSeq = LIN.ltcSeq; XC.set(LIN.ltcV + 1 / std::round(LIN.ltcFps), LIN.ltcFps, false, LIN.ltcT > 0 ? LIN.ltcT : 0); } }
  const double t = tcNow(), wall = tcx::nowS(), dt = wall - tcLastWall; tcLastWall = wall;
  if (tcLast >= 0 && t > tcLast && t - tcLast < std::max(1.0, dt * 1.2 + 0.25)) {
    const double fps = tcFpsV(); auto hit = [&](const std::string& v) { const double x = tcx::parse(v, fps); return x >= 0 && x > tcLast && x <= t; };
    for (int c = 0; c < COLS && c < (int)COLM.size(); c++) if (COLM[size_t(c)].tc && hit(COLM[size_t(c)].tcv)) A.triggerColumn(c);
    for (int li = 0; li < (int)A.layers.size(); li++) for (int c = 0; c < COLS; c++) { Clip& K = A.layers[size_t(li)].cell(c); if (!K.empty() && K.tcOn && hit(K.tcv)) { const int sl = A.selL, sc = A.selC; A.trigger(li, c); A.selL = sl; A.selC = sc; } }
  }
  tcLast = t;
}
// ───────── общий выход звука: панорама композиции и метроном (щелчок на каждую долю по часам движка, как в 1.0.x) ─────────
std::atomic<bool> metroOn{false}; std::atomic<float> metroBpm{120}, masterPan{0}; std::atomic<double> metroOff{0}; double metroPh = -1; float metroAcc = 0; int metroLeft = 0;
void masterAudio(float* o, int n, int sr, double t0) {
  const float p = masterPan; if (std::fabs(p) > 1e-3f) { const float gl = p > 0 ? 1 - p : 1, gr = p < 0 ? 1 + p : 1; for (int i = 0; i < n; i++) { o[2 * i] *= gl; o[2 * i + 1] *= gr; } }
  if (!metroOn) { metroLeft = 0; return; }
  const double bps = std::max(1.f, metroBpm.load()) / 60.0, off = metroOff;
  for (int i = 0; i < n; i++) { const double t = t0 + double(i) / sr, b = (t - off) * bps; const long long bi = (long long)std::floor(b);
    if (metroPh >= 0 && bi != (long long)std::floor(metroPh)) { metroLeft = int(0.06 * sr); metroAcc = (bi % 4 == 0) ? 1500.f : 1000.f; }
    metroPh = b;
    if (metroLeft > 0) { const int k = int(0.06 * sr) - metroLeft; const float env = 0.35f * std::exp(-float(k) / (0.012f * sr)); const float v = env * std::sin(2 * 3.14159265f * metroAcc * k / sr); o[2 * i] += v; o[2 * i + 1] += v; metroLeft--; } }
}
// ───────── режимы параметров (⚙): каждый кадр — значение из формулы движка в поле объекта ─────────
float* xfField(Xf& x, const std::string& l) {
  static const char* n[] = {"Позиция X", "Позиция Y", "Масштаб", "Масштаб Ш", "Масштаб В", "Поворот X", "Поворот Y", "Поворот Z", "Привязка X", "Привязка Y", "Ширина", "Высота", "Поворот", "Привязка"};  // и старые имена, и как строки называются в панели сейчас
  float* f[] = {&x.tx, &x.ty, &x.sc, &x.scw, &x.sch, &x.rx, &x.ry, &x.rot, &x.ax, &x.ay, &x.scw, &x.sch, &x.rot, &x.ax}; for (int i = 0; i < 14; i++) if (l == n[i]) return f[i]; return nullptr; }
float* parField(const m2::PDef* par, int np, PVals& v, const std::string& l) { if ((int)v.size() < np * 4) return nullptr; for (int i = 0; i < np; i++) if (l == par[i].l) return &v[size_t(i) * 4]; return nullptr; }
float* compField(Comp& c, const std::string& l) { if (l == "Мастер") return &c.master; if (l == "Скорость") return &c.speed; if (l == "Прозрачность") return &c.op; if (l == "Положение") return &c.xpos; if (l == "Затемнение") return &c.boT; if (l == "Время перехода") return &c.xfT; if (l == "Громкость") return &c.vol; if (l == "Панорама") return &c.pan; return xfField(c.xf, l); }
float* layerField(Layer& L, const std::string& l) { if (l == "Мастер") return &L.mst; if (l == "Прозрачность") return &L.op; if (l == "Громкость") return &L.vol; if (l == "Панорама") return &L.pan; return xfField(L.xf, l); }
float* clipField(Clip& K, const std::string& l) {
  if (l.rfind("g:", 0) == 0) { const std::string q = l.substr(2); if (K.gen >= 0) return parField(m2::kGen[K.gen].par, m2::kGen[K.gen].np, K.gv, q); if (K.cgen >= 0) return parField(cg::kG[K.cgen].par, cg::kG[K.cgen].np, K.gv, q); return nullptr; }
  if (l == "Прозрачность") return &K.op; if (l == "Скорость") return &K.speed; if (l == "Громкость") return &K.vol; if (l == "Панорама") return &K.pan; return xfField(K.xf, l); }
float* fxField(FxInst& f, const std::string& l) { if (l == "Сила") return &f.mix; return parField(m2::kFx[f.def].par, m2::kFx[f.def].np, f.v, l); }
/** Цель «Выбранный слой» (как Resolume Active Layer): в слое играет тот же клип, что в исходной ячейке — правки, анимации и эффекты ячейки сразу идут в эфир. */
std::map<AnMap*, std::set<std::string>>* gAnSeenP = nullptr; std::vector<int> gGs(7, 0); std::vector<FxInst> gFxBuf; bool gCompSetOpen = false; int gTcM = -1; std::string gTcInfo;  /* эффекты в буфере; окно «Настройки композиции» */  // проверка шестерёнок: что вернуть после  // проверки: нарисованные шестерёнки
Clip* extSrc(Layer& L) { if (L.active != EXTC || L.extL < 0 || L.extL >= (int)A.layers.size() || L.extC < 0 || L.extC >= COLS) return nullptr;
  Clip& K = A.layers[size_t(L.extL)].cell(L.extC); if (K.media != L.ext.media || K.gen != L.ext.gen || K.cgen != L.ext.cgen || K.rtr != L.ext.rtr) return nullptr; return &K; }
void syncExt(Layer& L, const Clip& K) { Clip& E = L.ext;
  E.an = K.an; E.xf = K.xf; E.op = K.op; E.speed = K.speed; E.vol = K.vol; E.pan = K.pan; E.fit = K.fit; E.blend = K.blend; E.gv = K.gv; E.gtx = K.gtx; E.noA = K.noA; E.noV = K.noV;
  bool same = E.fx.size() == K.fx.size(); for (size_t i = 0; same && i < K.fx.size(); i++) same = E.fx[i].id == K.fx[i].id;
  if (same) { for (size_t i = 0; i < K.fx.size(); i++) { E.fx[i].v = K.fx[i].v; E.fx[i].an = K.fx[i].an; E.fx[i].on = K.fx[i].on; E.fx[i].mix = K.fx[i].mix; } } else E.fx = K.fx; }
void stepAnim() {
  const double now = tcx::nowS(), beat = A.core.now() * A.cmp.bpm / 60.0, tc = tcNow(), fps = tcFpsV();
  bool needFft = false; float fft[4] = {0, 0, 0, 0};
  auto run = [&](AnMap& m, double pos, const std::function<float*(const std::string&)>& field) {
    for (auto& kv : m) { Anim& a = kv.second; if (a.mode == 4) needFft = true; float* f = field(kv.first); if (!f) continue;
      const double v = animValue(a, now, beat, tc, tcx::parse(a.t0s, fps), pos, A.cmp.xpos, fft); *f = float(a.lo + (a.hi - a.lo) * v); } };
  { std::lock_guard<std::mutex> l(LIN.m); for (int i = 0; i < 4; i++) fft[i] = LIN.fft[i]; }
  auto chain = [&](std::vector<FxInst>& ch, double pos) { for (auto& f : ch) if (!f.an.empty()) run(f.an, pos, [&](const std::string& l) { return fxField(f, l); }); };
  run(A.cmp.an, -1, [&](const std::string& l) { return compField(A.cmp, l); }); chain(A.cmp.fx, -1);
  for (auto& L : A.layers) { const double pos = L.active >= 0 ? A.posOf(L.curId) : -1;
    run(L.an, pos, [&](const std::string& l) { return layerField(L, l); }); chain(L.fx, pos);
    if (L.active >= 0) { Clip* src = extSrc(L); Clip& K = src ? *src : L.live(); run(K.an, pos, [&](const std::string& l) { return clipField(K, l); }); chain(K.fx, pos); if (src) syncExt(L, K); } }
  if (needFft && !LIN.wantFft) { LIN.wantFft = true; if (!LIN.running()) { LIN.now = tcx::nowS; LIN.start(TCS.src == 3 ? TCS.ltcDev : fftDev); } }
}
/** В анимированные поля — исходное значение (для файла и отмены: анимация не засоряет историю). */
void anBases() {
  auto put = [](AnMap& m, const std::function<float*(const std::string&)>& field) { for (auto& kv : m) if (float* f = field(kv.first)) *f = kv.second.base; };
  auto chain = [&](std::vector<FxInst>& ch) { for (auto& f : ch) put(f.an, [&](const std::string& l) { return fxField(f, l); }); };
  put(A.cmp.an, [](const std::string& l) { return compField(A.cmp, l); }); chain(A.cmp.fx);
  for (auto& L : A.layers) { put(L.an, [&](const std::string& l) { return layerField(L, l); }); chain(L.fx);
    for (auto& r : L.dk) for (auto& K : r) { if (!K.an.empty()) put(K.an, [&](const std::string& l) { return clipField(K, l); }); chain(K.fx); } }
}
/** Сохранение режимов: строка «an|кто|номер|ключ|числа|таймкод|огибающая». */
std::string anSave(const char* who, int code, const AnMap& m) {
  std::ostringstream o; for (auto& kv : m) { const Anim& a = kv.second; o << "an|" << who << "|" << code << "|" << kv.first << "|" << a.mode << " " << a.lo << " " << a.hi << " " << a.base << " " << a.dir << " " << a.once << " " << a.dur << " " << a.beats << " " << a.gain << " " << a.band << " " << a.esrc << " " << a.spd << "|" << a.t0s << "|";
    for (float e : a.env) o << e << " "; o << "\n"; } return o.str(); }
bool anRead(const std::vector<std::string>& v, Anim& a) { if (v.size() < 7) return false; int on = 0; if (sscanf(v[4].c_str(), "%d %f %f %f %d %d %f %f %f %d %d %f", &a.mode, &a.lo, &a.hi, &a.base, &a.dir, &on, &a.dur, &a.beats, &a.gain, &a.band, &a.esrc, &a.spd) < 3) return false;
  a.once = on; if (!(a.spd > 0.001f)) a.spd = 1; a.mode = std::max(1, std::min(7, a.mode)); a.t0s = v[5]; std::istringstream in(v[6]); std::vector<float> e; float x; while (in >> x) e.push_back(x); if (e.size() >= 4) a.env = e; a.T0 = tcx::nowS(); return true; }
// ───────── настройки программы: звуковое устройство, выходы ─────────
volatile bool gUpdExit = false;  // ставится обновление — после сохранения выйти сразу
bool gFilesNoThumbs = false;  // «Файлы»: список строками, без миниатюр
bool gPanelOff[32] = {false, false, false, false, false, false, false, false, false, true, true, true, true, true};  /* по умолчанию убраны (Вид): Композиции, Слайсы, Запись, SMPTE, Заметки */  // панели, убранные через правый щелчок по названию или «Вид» (номер панели как в ui::P_*)
std::string gLayoutName = "Стандартная", gPendingIni;  // раскладка: имя; своя — загрузить перед следующим кадром
struct ViewOpts { bool trans = true, ltr = true, audio = true, spd = true, stats = true, undo = true, bigcol = false, bar = false, fft = false, ap = true, bl = true, dash = false /* «Панель (Dashboard)» — только из «Вид» */; } VW;  // «Вид» (S.V 1.0.x)
bool viewTcl = false;  // «Вид → Таймлайн таймкода»
std::string audioDevId;
std::string gDock;  // расположение панелей (ui::dockSave)
std::vector<std::wstring> FDIRS; std::wstring fCur;  // блок «Файлы»: папки с видео (как Resolume) и открытая сейчас
/** Экраны в текст и обратно — для настроек и пресетов «Расширенного выхода». */
std::string scrText(const std::vector<Screen>& V) { std::ostringstream o;
  auto nm = [](std::string x) { for (auto& ch : x) if (ch == '|' || ch == '\n' || ch == '\r') ch = ' '; return x; };
  for (auto& S : V) { o << "scr|" << nm(S.name) << "|" << S.w << " " << S.h << " " << S.on << " " << S.op << " " << S.hasMon << " " << S.mon.left << " " << S.mon.top << " " << S.mon.right << " " << S.mon.bottom << "\n";
    o << "sn|" << S.ndi << "|" << nm(S.ndiNm) << "\n";
    for (auto& l : S.sl) { o << "sl|" << nm(l.name) << "|" << l.on; for (float v : l.in) o << " " << v; for (float v : l.out) o << " " << v; o << " " << l.flip << " " << l.soft; for (float v : l.sf) o << " " << v; o << " " << l.br << " " << l.ct << " " << l.rgb[0] << " " << l.rgb[1] << " " << l.rgb[2] << " " << l.bbg << " " << l.lock << " " << l.solo << " " << l.src << " " << l.corner; for (float v : l.pts) o << " " << v; o << " " << l.gx << " " << l.gy; for (float v : l.wp) o << " " << v; o << " " << l.bez << " " << l.softMode; for (float v : l.sg) o << " " << v; o << " " << l.slum << " " << l.spow; for (float v : l.blc) o << " " << v; o << "\n"; }
    for (auto& m : S.mk) { o << "mk|" << m.on << " " << m.keep << " " << m.shape; for (float v : m.c) o << " " << v; o << "\n"; } }
  return o.str(); }
bool scrParse(const std::string& line, std::vector<Screen>& V, bool openOuts) {
  if (line.rfind("scr|", 0) == 0) { const size_t a = line.find('|', 4); if (a == std::string::npos) return true; Screen S; S.name = line.substr(4, a - 4); int on = 1, hm = 0;
    sscanf(line.c_str() + a + 1, "%d %d %d %f %d %ld %ld %ld %ld", &S.w, &S.h, &on, &S.op, &hm, &S.mon.left, &S.mon.top, &S.mon.right, &S.mon.bottom); S.on = on; S.hasMon = hm && openOuts;
    S.w = std::max(16, std::min(16384, S.w)); S.h = std::max(16, std::min(16384, S.h)); V.push_back(S); return true; }
  if (line.rfind("sl|", 0) == 0) { if (V.empty()) return true; const size_t a = line.find('|', 3); if (a == std::string::npos) return true; Slice l; l.name = line.substr(3, a - 3); std::istringstream v(line.substr(a + 1)); int on = 1, so = 0, bb = 0, lk = 0, sl = 0;
    v >> on; for (float& x : l.in) v >> x; for (float& x : l.out) v >> x; v >> l.flip >> so; for (float& x : l.sf) v >> x; v >> l.br >> l.ct >> l.rgb[0] >> l.rgb[1] >> l.rgb[2] >> bb; if (!(v >> lk >> sl)) { lk = 0; sl = 0; } int sr = -1, co = 0; if (v >> sr >> co) { l.src = sr; l.corner = co; for (float& x : l.pts) v >> x; int gx = 1, gy = 1; if (v >> gx >> gy && gx >= 1 && gy >= 1 && gx <= 16 && gy <= 16) { l.gx = gx; l.gy = gy; l.wp.assign(size_t(2 * (gx + 1) * (gy + 1)), 0); for (float& x : l.wp) v >> x; int bz = 0; if (v >> bz) { l.bez = bz; int sm = 0; if (v >> sm) { l.softMode = sm; for (float& x : l.sg) v >> x; v >> l.slum >> l.spow; for (float& x : l.blc) v >> x; } } if (gx == 1 && gy == 1) l.wp.clear(); } }
    l.on = on; l.soft = so; l.bbg = bb; l.lock = lk; l.solo = sl; V.back().sl.push_back(l); return true; }
  if (line.rfind("sn|", 0) == 0) { if (V.empty()) return true; const size_t a = line.find('|', 3); if (a == std::string::npos) return true; V.back().ndi = line[3] == '1' && openOuts; V.back().ndiNm = line.substr(a + 1); return true; }
  if (line.rfind("mk|", 0) == 0) { if (V.empty()) return true; SMask m; std::istringstream v(line.substr(3)); int on = 1, kp = 1; v >> on >> kp >> m.shape; for (float& x : m.c) v >> x; m.on = on; m.keep = kp; V.back().mk.push_back(m); return true; }
  return false; }
void saveSettings() {
  std::ostringstream o; o << "audio|" << audioDevId << "\n";
  { auto nm0 = [](std::string x) { for (auto& ch : x) if (ch == '|' || ch == '\n' || ch == '\r') ch = ' '; return x; };
    o << "view|" << VW.trans << VW.ltr << VW.audio << VW.spd << VW.stats << VW.undo << VW.bigcol << viewTcl << VW.bar << VW.fft << VW.ap << VW.bl << VW.dash << "\n" << "dashv|" << VW.dash << "\n";
    { o << "poff|"; for (bool b : gPanelOff) o << (b ? 1 : 0); o << "\nuiv|31\nuiv|32\n"; }
    o << "fthumbs|" << (gFilesNoThumbs ? 0 : 1) << "\n";
    o << "osc|" << oscOn << " " << oscPort << " " << oscOutOn << " " << oscOutPort << "|" << nm0(oscOutHost) << "\n";
    o << "pf|" << prefAuto << " " << prefConfirmNew << " " << prefVsync << " " << defBlend << " " << defTrans << " " << defTdur << " " << prefCso << " " << prefColSync << " " << prefZoom << " " << gDefTmode << "|" << nm0(fftDev) << "\n";
    for (auto& d : DMXI) o << "dmx|" << d.proto << " " << d.net << " " << d.sub << " " << d.uni << " " << d.off << " " << d.on << "\n";
    for (auto& b : BINDS) if (b.in != 5) o << "bind|" << b.in << " " << b.code << " " << b.ch << " " << b.tg << " " << b.li << " " << b.col << " " << b.mn << " " << b.mx << " " << b.mode << " " << b.inv << " " << b.b16 << " " << b.val << "|" << nm0(b.osc) << "|" << nm0(b.key) << "\n";
    o << "mon|"; for (int k = 0; k < 4; k++) o << gMonOn[k] << " " << gMonSrc[k] << " " << gMonChk[k] << " "; o << "\n";
    o << "tc|" << TCS.src << " " << TCS.fps << " " << TCS.artPort << "|" << nm0(TCS.mtcDev) << "|" << nm0(TCS.ltcDev) << "|" << nm0(TCS.artIp) << "|" << nm0(TCS.artFrom) << "\n"; }
  for (auto& w : OUTS.wins) if (w.screen < 0) o << "out|" << w.r.left << " " << w.r.top << " " << w.r.right << " " << w.r.bottom << "\n";
  o << scrText(SCR);
  o << "dock|" << gDock << "\n"; for (auto& d : FDIRS) o << "fdir|" << u8(d) << "\n"; if (!fCur.empty()) o << "fcur|" << u8(fCur) << "\n";
  const std::string s = o.str(); FILE* f = _wfopen((dataDir() + L"settings.txt").c_str(), L"wb"); if (f) { fwrite(s.data(), 1, s.size(), f); fclose(f); }
}
void loadSettings(bool openOuts) {
  FILE* f = _wfopen((dataDir() + L"settings.txt").c_str(), L"rb"); if (!f) return; std::string s; char b[1024]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f);
  const bool uiv31 = s.find("uiv|31") != std::string::npos, uiv32 = s.find("uiv|32") != std::string::npos;  /* uiv32: монитор композиции — чёрный фон (как Resolume), один раз */  /* настройки уже из 2.0.31: панели — как сохранил пользователь */
  std::istringstream in(s); std::string line; auto ms = listMonitors();
  while (std::getline(in, line)) { if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.rfind("audio|", 0) == 0) audioDevId = line.substr(6);
    else if (line.rfind("dmx|", 0) == 0) { DmxIn d; int on = 1; sscanf(line.c_str() + 4, "%d %d %d %d %d %d", &d.proto, &d.net, &d.sub, &d.uni, &d.off, &on); d.on = on; DMXI.push_back(d); dmxApply(); }
    else if (line.rfind("fthumbs|", 0) == 0) gFilesNoThumbs = line.size() > 8 && line[8] == '0';
    else if (line.rfind("poff|", 0) == 0) { const std::string v = line.substr(5); for (size_t k = 0; k < 32 && k < v.size(); k++) gPanelOff[k] = v[k] == '1'; if (!uiv31) for (int k = 9; k <= 13; k++) gPanelOff[k] = true; }
    else if (line.rfind("view|", 0) == 0) { const std::string v = line.substr(5); bool* f[] = {&VW.trans, &VW.ltr, &VW.audio, &VW.spd, &VW.stats, &VW.undo, &VW.bigcol, &viewTcl, &VW.bar, &VW.fft, &VW.ap, &VW.bl, &VW.dash}; for (size_t k = 0; k < 12 && k < v.size(); k++) *f[k] = v[k] == '1'; }
    else if (line.rfind("dashv|", 0) == 0) VW.dash = line.size() > 6 && line[6] == '1';  /* с 2.0.31 — отдельно: старое «включено» не тянем */
    else if (line.rfind("pf|", 0) == 0) { int cn = 1, vs = 1, cs = 1; sscanf(line.c_str() + 3, "%d %d %d %d %d %f %d %d %d %d", &prefAuto, &cn, &vs, &defBlend, &defTrans, &defTdur, &prefCso, &cs, &prefZoom, &gDefTmode); gDefTmode = std::max(0, std::min(2, gDefTmode)); prefZoom = prefZoom == 0 ? 0 : std::max(80, std::min(200, prefZoom)); prefConfirmNew = cn; prefVsync = vs; prefColSync = cs; prefCso = std::max(0, std::min(500, prefCso)); defBlend = std::max(0, std::min(5, defBlend)); defTrans = defTrans ? 1 : 0; const size_t q = line.find('|', 3); if (q != std::string::npos) fftDev = line.substr(q + 1); }
    else if (line.rfind("mon|", 0) == 0) { std::istringstream v(line.substr(4)); for (int k = 0; k < 4; k++) { int on = k < 2, sr = gMonSrc[k], ck = 1; if (!(v >> on >> sr >> ck)) break; gMonOn[k] = k < 2 ? true : on; gMonSrc[k] = sr; gMonChk[k] = (k == 0 && !uiv32) ? false : ck != 0; } }
    else if (line.rfind("osc|", 0) == 0) { int on = 1, oo = 0; sscanf(line.c_str() + 4, "%d %d %d %d", &on, &oscPort, &oo, &oscOutPort); oscOutOn = oo; if (oscOutPort <= 0 || oscOutPort > 65535) oscOutPort = 7001; { const size_t q = line.find('|', 4); if (q != std::string::npos && q + 1 < line.size()) oscOutHost = line.substr(q + 1); } oscOn = on; if (oscPort <= 0 || oscPort > 65535) oscPort = 7000; }
    else if (line.rfind("bind|", 0) == 0) { std::vector<std::string> v; size_t p0 = 5, q0; while ((q0 = line.find('|', p0)) != std::string::npos) { v.push_back(line.substr(p0, q0 - p0)); p0 = q0 + 1; } v.push_back(line.substr(p0));
      if (v.size() >= 3) { Bind b; int iv = 0, b6 = 0; sscanf(v[0].c_str(), "%d %d %d %d %d %d %f %f %d %d %d %f", &b.in, &b.code, &b.ch, &b.tg, &b.li, &b.col, &b.mn, &b.mx, &b.mode, &iv, &b6, &b.val); b.inv = iv; b.b16 = b6; b.osc = v[1]; b.key = v[2]; BINDS.push_back(b); } }
    else if (line.rfind("tc|", 0) == 0) { std::vector<std::string> v; size_t p0 = 3, q0; while ((q0 = line.find('|', p0)) != std::string::npos) { v.push_back(line.substr(p0, q0 - p0)); p0 = q0 + 1; } v.push_back(line.substr(p0));
      if (v.size() >= 5) { sscanf(v[0].c_str(), "%d %d %d", &TCS.src, &TCS.fps, &TCS.artPort); TCS.src = std::max(0, std::min(4, TCS.src)); TCS.fps = std::max(0, std::min(2, TCS.fps)); if (TCS.artPort <= 0 || TCS.artPort > 65535) TCS.artPort = 6454; TCS.mtcDev = v[1]; TCS.ltcDev = v[2]; TCS.artIp = v[3]; TCS.artFrom = v[4]; } }
    else if (scrParse(line, SCR, openOuts)) {}
    else if (line.rfind("dock|", 0) == 0) gDock = line.substr(5);
    else if (line.rfind("fdir|", 0) == 0) { const std::wstring d = wd(line.substr(5)); if (!d.empty() && std::find(FDIRS.begin(), FDIRS.end(), d) == FDIRS.end()) FDIRS.push_back(d); }
    else if (line.rfind("fcur|", 0) == 0) fCur = wd(line.substr(5));
    else if (openOuts && line.rfind("out|", 0) == 0) { RECT r; if (sscanf(line.c_str() + 4, "%ld %ld %ld %ld", &r.left, &r.top, &r.right, &r.bottom) == 4) for (auto& m : ms) if (EqualRect(&m.r, &r) && !m.primary) OUTS.open(m); } }
}

// ───────── запись выхода и NDI-выход: кадр композиции читается без ожидания (прошлый такт), звук — из микшера ─────────
spout::Sender SPOUT;  // «Обмен текстурами (Spout)»: кадр композиции другим программам на этом ПК
ms::Recorder REC; ms::ndi::Send NOUT; std::string ndiName = "Медиасервер 2"; int recCodec = 0; std::string recLast; double recT0 = 0, mixT = -1; int recW = 0, recH = 0;
const char* kRec[] = {"H.264 (MP4)", "ProRes 422 (MOV)", "HAP Q (MOV)"};
std::wstring recDir() { wchar_t* p = nullptr; std::wstring r; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Videos, 0, nullptr, &p)) && p) { r = std::wstring(p) + L"\\Медиасервер 2\\"; CoTaskMemFree(p); } else r = dataDir(); CreateDirectoryW(r.c_str(), nullptr); return r; }
bool recStart(const std::wstring& dirOverride = L"") {
  if (A.ffmpeg.empty()) { A.status = "Запись: нет ffmpeg"; return false; }
  SYSTEMTIME st; GetLocalTime(&st); wchar_t nm[64]; swprintf(nm, 64, L"MS2-%04d%02d%02d-%02d%02d%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
  const std::wstring path = (dirOverride.empty() ? recDir() : dirOverride) + nm + (recCodec == 0 ? L".mp4" : L".mov");
  const char* codec = recCodec == 1 ? "prores" : recCodec == 2 ? "hap" : "h264";
  if (!REC.start(A.ffmpeg, u8(path), codec, A.cmp.W, A.cmp.H, 60)) { A.status = "Запись: " + REC.err; return false; }
  recT0 = A.core.now(); recW = A.cmp.W; recH = A.cmp.H; A.status = "Запись: " + u8(path); return true;
}
int recStartMode = 0, recStopMode = 0, recAfter = 0; float recStartS = 3, recStopS = 5; double recArmAt = -1; int recArmTrig = -1; bool recArmed = false;  // как Resolume: Start / Stop / After Recording
void putRecording(const std::string& p);
void recStop() { if (!REC.on) return; const std::string p = REC.stop(); recLast = p; A.status = p.empty() ? "Запись: " + REC.err : "Записано: " + p; if (!p.empty() && recAfter == 1) putRecording(p); }
/** Кнопка «● Запись»: сразу или взвести (по запуску клипа, со следующего такта, через N с). */
void recPress() { if (REC.on) { recStop(); return; } if (recArmed) { recArmed = false; A.status = "Запись: отменена"; return; }
  if (recStartMode == 0) { recStart(); return; } recArmed = true; recArmTrig = A.trigN; Clip bar; bar.snap = 3; recArmAt = recStartMode == 2 ? A.core.now() + std::max(0.0, A.snapWait(&bar)) : recStartMode == 3 ? A.core.now() + recStartS : -1;
  A.status = recStartMode == 1 ? "Запись ждёт запуска клипа" : "Запись взведена"; }
void recStep() {
  if (recArmed && ((recStartMode == 1 && A.trigN != recArmTrig) || (recStartMode >= 2 && recArmAt >= 0 && A.core.now() >= recArmAt))) { recArmed = false; recStart(); }
  if (!REC.on) return; const double d = A.core.now() - recT0;
  if (recStopMode == 2 && d >= recStopS) recStop();
  else if (recStopMode == 1 && d > 0.5) { bool any = false; for (auto& L : A.layers) any |= L.active >= 0; if (!any) recStop(); } }
void feedOutputs() {
  if (SPOUT.on) SPOUT.send(A.dev.Get(), A.ctx.Get(), A.comp.out());  // Spout: общая текстура, без копирования в память
  const bool sn = anyScrNdi();
  if (!REC.on && !NOUT.on && !sn) { mixT = -1; return; }
  if (REC.on && (A.cmp.W != recW || A.cmp.H != recH)) recStop();
  static std::vector<uint8_t> px; const double t = A.core.now();
  if (A.comp.grab(px)) { if (REC.on) REC.frame(px.data(), A.cmp.W, A.cmp.H, t - 1.0 / 60); if (NOUT.on) NOUT.video(px.data(), A.cmp.W, A.cmp.H); }
  if (!A.aout.running()) {  // нет звуковой карты — звук для записи и NDI сводим сами
    if (mixT < 0) mixT = t; const int n = int((t - mixT) * 48000);
    if (n > 0) { std::vector<float> ab(size_t(n) * 2); A.amix.mix(ab.data(), n, 48000, mixT); masterAudio(ab.data(), n, 48000, mixT); if (REC.on) REC.audio(ab.data(), n, 48000, mixT); if (NOUT.on) NOUT.audio(ab.data(), n, 48000); if (sn) scrNdiAudio(ab.data(), n, 48000); mixT += n / 48000.0; }
  } else mixT = -1;
}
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
    case WM_DROPFILES: { HDROP d = (HDROP)wp; const UINT n = DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0); POINT pt = {}; DragQueryPoint(d, &pt); pt.x = LONG(pt.x / uiScale); pt.y = LONG(pt.y / uiScale);
      int li = -1, col = -1; for (auto& r : cellRects) if (pt.x >= r.a.x && pt.x < r.b.x && pt.y >= r.a.y && pt.y < r.b.y) { li = r.li; col = r.c; break; }
      if (li >= 0 && li < (int)A.layers.size()) { Layer& LL = A.layers[size_t(li)]; Group* G = LL.grp ? grpById(LL.grp) : nullptr; if (LL.lock || (G && G->lock)) li = -1; }  // закрытый слой — только в медиатеку  // файл брошен на ячейку — кладём туда (остальные — в следующие свободные)
      for (UINT i = 0; i < n; i++) { wchar_t p[MAX_PATH * 4]; DragQueryFileW(d, i, p, MAX_PATH * 4); const int id = A.addFile(p);
        if (li >= 0 && li < (int)A.layers.size()) { while (col < COLS && i > 0 && !A.layers[size_t(li)].cell(col).empty()) col++; if (col >= COLS) A.insCol(COLS); Clip& K = A.layers[size_t(li)].cell(col); K = Clip(); K.media = id; A.selL = li; A.selC = col; col++; } }
      DragFinish(d); return 0; }
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU) return 0; break;
    case WM_CLOSE: tcq::stopAll(); if (!A.selftest) { A.save(dataDir() + L"last.ms2"); saveSettings(); } OUTS.closeAll(); recStop(); NOUT.stop(); SNDI.clear(); break;
    case WM_DESTROY: if (gUpdExit) TerminateProcess(GetCurrentProcess(), 0);  /* ставится обновление: всё сохранено — выходим сразу, не ждём фоновых потоков */ PostQuitMessage(0); return 0;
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
  using namespace sk; ImGuiStyle& s = ImGui::GetStyle(); ImGui::StyleColorsDark();
  s.WindowRounding = 0; s.ChildRounding = 0; s.FrameRounding = 0; s.PopupRounding = 6; s.ScrollbarRounding = 6; s.GrabRounding = 0; s.TabRounding = 0;
  s.FramePadding = ImVec2(6, 4); s.ItemSpacing = ImVec2(6, 0); s.ItemInnerSpacing = ImVec2(6, 4); s.WindowPadding = ImVec2(8, 8); s.IndentSpacing = 14;
  s.PopupBorderSize = 1; s.WindowBorderSize = 0; s.ChildBorderSize = 0; s.FrameBorderSize = 0; s.ScrollbarSize = 10; s.SeparatorTextBorderSize = 1;
  ImVec4* c = s.Colors;
  c[ImGuiCol_Text] = V(INK); c[ImGuiCol_TextDisabled] = V(MUTE); c[ImGuiCol_WindowBg] = V(PAN); c[ImGuiCol_ChildBg] = V(PBD, 0); c[ImGuiCol_PopupBg] = V(PAN2);
  c[ImGuiCol_Border] = V(LINE); c[ImGuiCol_FrameBg] = V(PTRK); c[ImGuiCol_FrameBgHovered] = V(0x161616); c[ImGuiCol_FrameBgActive] = V(0x1c1c1c);
  c[ImGuiCol_Button] = V(PAN2); c[ImGuiCol_ButtonHovered] = V(PAN3); c[ImGuiCol_ButtonActive] = V(ACC);
  c[ImGuiCol_Header] = V(PSH); c[ImGuiCol_HeaderHovered] = V(ACC); c[ImGuiCol_HeaderActive] = V(ACC);
  c[ImGuiCol_CheckMark] = V(0xffffff); c[ImGuiCol_SliderGrab] = V(ACC); c[ImGuiCol_SliderGrabActive] = V(0x6aaeff);
  c[ImGuiCol_ScrollbarBg] = V(PAN, 0); c[ImGuiCol_ScrollbarGrab] = V(0x3a404a); c[ImGuiCol_ScrollbarGrabHovered] = V(0x4a5260); c[ImGuiCol_ScrollbarGrabActive] = V(0x5a6270);
  c[ImGuiCol_Separator] = V(LINE); c[ImGuiCol_TableRowBg] = V(PROW, 0); c[ImGuiCol_TableRowBgAlt] = V(0xffffff, 0.02f); c[ImGuiCol_TableHeaderBg] = V(PSH);
  c[ImGuiCol_DragDropTarget] = V(ACC); c[ImGuiCol_ModalWindowDimBg] = V(0, 0.5f);
  // вкладки панелей (стыковка как Resolume): выбранная — светлее с синей чертой, зона стыковки — синяя
  c[ImGuiCol_Tab] = V(PAN); c[ImGuiCol_TabHovered] = V(PAN2); c[ImGuiCol_TabSelected] = V(PAN2); c[ImGuiCol_TabSelectedOverline] = V(ACC); c[ImGuiCol_TabDimmed] = V(PAN); c[ImGuiCol_TabDimmedSelected] = V(PAN2); c[ImGuiCol_TabDimmedSelectedOverline] = V(ACC, 0.6f);
  c[ImGuiCol_DockingPreview] = V(ACC, 0.45f); c[ImGuiCol_DockingEmptyBg] = V(BG); c[ImGuiCol_TitleBg] = V(PAN); c[ImGuiCol_TitleBgActive] = V(PAN2); c[ImGuiCol_TitleBgCollapsed] = V(PAN);
  ImGui::GetStyle().DockingSeparatorSize = 6; ImGui::GetStyle().TabRounding = 4; ImGui::GetStyle().TabBarBorderSize = 1; ImGui::GetStyle().TabBarOverlineSize = 2;
}
void layoutOnce(ImGuiID ds) {
  static bool done = false; if (done) return; done = true;
  if (ImGui::DockBuilderGetNode(ds) && ImGui::DockBuilderGetNode(ds)->IsSplitNode()) return;
  ImGui::DockBuilderRemoveNode(ds); ImGui::DockBuilderAddNode(ds, ImGuiDockNodeFlags_DockSpace); ImGui::DockBuilderSetNodeSize(ds, ImGui::GetMainViewport()->Size);
  ImGuiID top, bottom; ImGui::DockBuilderSplitNode(ds, ImGuiDir_Up, 0.5f, &top, &bottom);
  ImGuiID right, left; ImGui::DockBuilderSplitNode(bottom, ImGuiDir_Right, 0.4f, &right, &left);
  ImGuiID lprop, lfiles; ImGui::DockBuilderSplitNode(left, ImGuiDir_Left, 0.55f, &lprop, &lfiles);
  ImGui::DockBuilderDockWindow("Сетка клипов", top); ImGui::DockBuilderDockWindow("Монитор композиции", right); ImGui::DockBuilderDockWindow("Экраны", top);
  ImGui::DockBuilderDockWindow("Клип", lprop); ImGui::DockBuilderDockWindow("Слой", lprop); ImGui::DockBuilderDockWindow("Композиция", lprop);
  ImGui::DockBuilderDockWindow("Файлы", lfiles); ImGui::DockBuilderDockWindow("Эффекты", lfiles); ImGui::DockBuilderDockWindow("Источники", lfiles); ImGui::DockBuilderDockWindow("Запись и NDI", lfiles);
  ImGui::DockBuilderFinish(ds);
}
/** Число: тянуть мышью, колесо, двойной щелчок/Ctrl+щелчок — ввести. */
bool num(const char* label, float* v, float speed, float mn, float mx, const char* fmt, float wheelStep = 0) {
  bool ch = ImGui::DragFloat(label, v, speed, mn, mx, fmt, ImGuiSliderFlags_AlwaysClamp);
  if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) { const float st = wheelStep > 0 ? wheelStep : speed * 10; *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * st * (ImGui::GetIO().KeyShift ? 0.1f : ImGui::GetIO().KeyAlt ? 10.f : 1.f))); ch = true; }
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
std::string lowerU8(const std::string& s) { std::wstring w = wd(s); if (!w.empty()) CharLowerBuffW(&w[0], DWORD(w.size())); return u8(w); }
struct FxDrag { int def, preset; };
/** Параметры эффекта или генератора. Возвращает true, если что-то изменилось. */
bool paramsUI(const m2::PDef* par, int np, PVals& v) {
  bool ch = false;
  if ((int)v.size() != np * 4) { v = defVals(par, np); ch = true; }
  for (int i = 0; i < np; i++) { const m2::PDef& q = par[i]; float* x = &v[size_t(i) * 4]; ImGui::PushID(i);
    const char* lab = q.l;
    switch (q.t) {
      case 'c': ch |= ImGui::ColorEdit3(lab, x, ImGuiColorEditFlags_NoInputs); break;
      case 'b': { bool b = x[0] > 0.5f; if (ImGui::Checkbox(lab, &b)) { x[0] = b ? 1.f : 0.f; ch = true; } break; }
      case 's': { auto o = splitOpt(q.opt); int k = std::max(0, std::min(int(o.size()) - 1, int(x[0])));
        if (ImGui::BeginCombo(lab, o.empty() ? "" : o[k].second.c_str())) { for (int j = 0; j < (int)o.size(); j++) if (ImGui::Selectable(o[j].second.c_str(), j == k)) { x[0] = float(j); ch = true; } ImGui::EndCombo(); }
        break; }
      default: { const float st = q.step > 0 ? q.step : 1; const float mn = q.mn < q.mx ? q.mn : -1e6f, mx = q.mn < q.mx ? q.mx : 1e6f;
        const char* fmt = q.t == 'p' ? "%.0f %%" : q.t == 'd' ? "%.0f°" : st < 1 ? "%.2f" : "%.0f";
        ch |= num(lab, x, st * 0.25f * std::max(1.f, (mx - mn) / 400), mn, mx, fmt, st); }
    }
    ImGui::PopID(); }
  return ch;
}
void addFx(std::vector<FxInst>& ch, int def, int preset) {
  if (def < 0 || def >= m2::kFxN) return; FxInst f = FxInst::make(def);
  if (preset >= 0) { auto pr = presetsOf(m2::kFx[def]); if (preset < (int)pr.size()) applyPreset(m2::kFx[def], pr[preset].second, f.v); }
  ch.push_back(f);
}
bool acceptFx(std::vector<FxInst>& ch) {
  bool r = false;
  // вся последняя панель (её прямоугольник) принимает эффект и подсвечивается, пока его тащат (как зона «Перетащи сюда эффект» в 1.0.18)
  const ImRect rc(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()); const ImGuiPayload* dp = ImGui::GetDragDropPayload();
  if (dp && dp->IsDataType("FX") && ImGui::IsMouseHoveringRect(rc.Min, rc.Max)) ImGui::GetForegroundDrawList()->AddRect(rc.Min, rc.Max, IM_COL32(150, 110, 255, 230), 6, 0, 2.5f);
  if (ImGui::BeginDragDropTargetCustom(rc, ImGui::GetID(&ch))) { if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("FX", ImGuiDragDropFlags_AcceptNoDrawDefaultRect)) { const FxDrag* d = (const FxDrag*)p->Data; addFx(ch, d->def, d->preset); r = true; } ImGui::EndDragDropTarget(); }
  return r;
}
/** Меню «+ Эффект» с поиском. */
void fxMenu(std::vector<FxInst>& ch) {
  if (ImGui::Button("+ Эффект")) ImGui::OpenPopup("fxadd");
  if (ImGui::BeginPopup("fxadd")) {
    static char q[64] = ""; if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(); ImGui::SetNextItemWidth(240); ImGui::InputTextWithHint("##q", "Поиск эффекта", q, sizeof q);
    const std::string lq = lowerU8(q);
    ImGui::BeginChild("l", ImVec2(300, 360));
    for (int i = 0; i < m2::kFxN; i++) { const m2::FxDef& D = m2::kFx[i];
      if (!lq.empty() && lowerU8(D.n).find(lq) == std::string::npos && lowerU8(D.en).find(lq) == std::string::npos) continue;
      ImGui::PushID(i); if (ImGui::Selectable(D.n)) { addFx(ch, i, -1); ImGui::CloseCurrentPopup(); }
      ImGui::SameLine(); ImGui::TextDisabled("%s%s", D.en, D.notch ? " · Notch" : ""); ImGui::PopID(); }
    ImGui::EndChild(); ImGui::EndPopup();
  }
}
/** Цепочка эффектов клипа, слоя или композиции. */
void fxChainUI(std::vector<FxInst>& ch) {
  int del = -1, up = -1, down = -1;
  for (int i = 0; i < (int)ch.size(); i++) {
    FxInst& f = ch[i]; const m2::FxDef& D = m2::kFx[f.def]; ImGui::PushID(f.id.c_str());
    ImGui::Checkbox("##on", &f.on); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Включить / выключить эффект");
    ImGui::SameLine();
    if (D.notch) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0.62f, 0.35f, 1));
    const bool open = ImGui::TreeNodeEx("##fx", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_AllowOverlap, "%s", D.n);
    if (D.notch) ImGui::PopStyleColor();
    if (ImGui::BeginPopupContextItem("fxm")) { if (ImGui::MenuItem("Сбросить параметры")) f.v = defVals(D.par, D.np);
      auto pr = presetsOf(D); if (!pr.empty() && ImGui::BeginMenu("Вариант")) { for (auto& x : pr) if (ImGui::MenuItem(x.first.c_str())) { f.v = defVals(D.par, D.np); applyPreset(D, x.second, f.v); } ImGui::EndMenu(); }
      if (ImGui::MenuItem("Удалить")) del = i; ImGui::EndPopup(); }
    const float bx = ImGui::GetContentRegionMax().x - 3 * (ImGui::GetFrameHeight() + 2);
    ImGui::SameLine(bx); if (ImGui::SmallButton("▲")) up = i; ImGui::SameLine(); if (ImGui::SmallButton("▼")) down = i; ImGui::SameLine(); if (ImGui::SmallButton("✕")) del = i;
    if (open) { if (!f.on) ImGui::BeginDisabled(); paramsUI(D.par, D.np, f.v); if (!f.on) ImGui::EndDisabled(); ImGui::TreePop(); }
    ImGui::PopID();
  }
  if (del >= 0) ch.erase(ch.begin() + del);
  else if (up > 0) std::swap(ch[up], ch[up - 1]);
  else if (down >= 0 && down + 1 < (int)ch.size()) std::swap(ch[down], ch[down + 1]);
  fxMenu(ch);
  ImGui::SameLine(); ImGui::TextDisabled("или перетащите эффект сюда");
  ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, std::max(24.f, ImGui::GetContentRegionAvail().y))); acceptFx(ch);
}
/** Выбрать один видеофайл (ролик-заставка). */
std::wstring pickVideo() { std::vector<wchar_t> buf(4096, 0); OPENFILENAMEW of = {sizeof of}; of.hwndOwner = A.hwnd; of.lpstrFile = buf.data(); of.nMaxFile = DWORD(buf.size());
  of.lpstrFilter = L"Видео\0*.mov;*.mp4;*.avi;*.mkv;*.webm;*.mxf;*.m4v\0Все файлы\0*.*\0"; of.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR; return GetOpenFileNameW(&of) ? std::wstring(buf.data()) : std::wstring(); }
int fileTo[2] = {-1, -1};  // ячейка для «Добавить файлы…»
void openFiles() {
  std::vector<wchar_t> buf(65536, 0); OPENFILENAMEW of = {sizeof of}; of.hwndOwner = A.hwnd; of.lpstrFile = buf.data(); of.nMaxFile = DWORD(buf.size());
  of.lpstrFilter = L"Видео и картинки\0*.mov;*.mp4;*.avi;*.mkv;*.webm;*.mxf;*.m4v;*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.webp\0Видео\0*.mov;*.mp4;*.avi;*.mkv;*.webm;*.mxf;*.m4v\0Картинки\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.webp\0Все файлы\0*.*\0"; of.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST;
  if (!GetOpenFileNameW(&of)) return;
  std::wstring dir = buf.data(); const wchar_t* p = buf.data() + dir.size() + 1;
  std::vector<int> ids; if (!*p) ids.push_back(A.addFile(dir)); else while (*p) { ids.push_back(A.addFile(dir + L"\\" + p)); p += wcslen(p) + 1; }
  // «Добавить файлы…» из меню ячейки — в эту ячейку и следующие свободные
  if (fileTo[0] >= 0 && fileTo[0] < (int)A.layers.size()) { int col = fileTo[1]; for (size_t i = 0; i < ids.size(); i++) { Layer& L = A.layers[size_t(fileTo[0])]; while (i > 0 && col < COLS && !L.cell(col).empty()) col++; if (col >= COLS) A.insCol(COLS); Clip& K = L.cell(col); K = Clip(); K.media = ids[i]; A.selL = fileTo[0]; A.selC = col; col++; } }
  fileTo[0] = -1;
}
/** Импорт композиции Resolume (.avc — XML), как importAvc 1.0.x: размер, слои с именами, деки, клипы с видео и картинками. Слой 1 Resolume — нижний. */
bool importAvc(const std::wstring& path, std::string& msg) {
  std::string t; { FILE* f = _wfopen(path.c_str(), L"rb"); if (!f) { msg = "файл не открывается"; return false; } char b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) t.append(b, n); fclose(f); }
  if (t.find('<') == std::string::npos) { msg = "файл не похож на композицию Resolume (.avc)"; return false; }
  auto unesc = [](std::string v) { const std::pair<const char*, const char*> e[] = {{"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}}; for (auto& p : e) { size_t q; while ((q = v.find(p.first)) != std::string::npos) v.replace(q, strlen(p.first), p.second); } return v; };
  auto low = [](std::string v) { for (auto& ch : v) ch = char(tolower((unsigned char)ch)); return v; };
  auto isMedia = [&](const std::string& v) { const size_t d = v.find_last_of('.'); if (d == std::string::npos) return false; const std::string e = low(v.substr(d + 1));
    for (const char* x : {"mov", "mp4", "m4v", "webm", "mkv", "avi", "dxv", "hap", "png", "jpg", "jpeg", "gif", "bmp", "tif", "tiff", "webp"}) if (e == x) return true; return false; };
  struct Cl { int li, col; std::string path, nm; }; struct Dk { std::string name; std::vector<Cl> clips; }; std::vector<Dk> decks; std::vector<std::string> lnames; int W = 0, H = 0; std::string compName;
  std::vector<std::string> stack; Cl cur{-1, -1, "", ""}; bool inClip = false; int clipDepth = 0, layerDepth = -1; bool layerNamed = false, clipNamed = false, deckNamed = false; int deckDepth = -1;
  for (size_t i = 0; i < t.size();) { const size_t a = t.find('<', i); if (a == std::string::npos) break; const size_t b = t.find('>', a); if (b == std::string::npos) break; i = b + 1;
    std::string tag = t.substr(a + 1, b - a - 1); if (tag.empty() || tag[0] == '?' || tag[0] == '!') continue;
    if (tag[0] == '/') { const std::string nm = tag.substr(1); if (inClip && (int)stack.size() - 1 == clipDepth && nm == "Clip") { if (cur.li >= 0 && cur.col >= 0 && !cur.path.empty()) { if (decks.empty()) decks.push_back({"Дека 1", {}}); decks.back().clips.push_back(cur); } inClip = false; }
      if ((int)stack.size() - 1 == layerDepth && nm == "Layer") layerDepth = -1; if (!stack.empty()) stack.pop_back(); continue; }
    const bool self = tag.back() == '/'; if (self) tag.pop_back(); const size_t sp = tag.find_first_of(" \t\r\n"); const std::string name = tag.substr(0, sp);
    std::vector<std::pair<std::string, std::string>> at; for (size_t k = sp == std::string::npos ? tag.size() : sp; k < tag.size();) { const size_t eq = tag.find('=', k); if (eq == std::string::npos) break; size_t ks = tag.find_last_of(" \t\r\n", eq); ks = ks == std::string::npos ? k : ks + 1;
      const size_t q1 = tag.find_first_of("\"'", eq); if (q1 == std::string::npos) break; const size_t q2 = tag.find(tag[q1], q1 + 1); if (q2 == std::string::npos) break; std::string key = tag.substr(ks, eq - ks); while (!key.empty() && isspace((unsigned char)key.back())) key.pop_back(); at.push_back({low(key), unesc(tag.substr(q1 + 1, q2 - q1 - 1))}); k = q2 + 1; }
    auto A_ = [&](std::initializer_list<const char*> ks) -> const std::string* { for (auto k : ks) for (auto& p : at) if (p.first == k) return &p.second; return nullptr; };
    if (name == "CompositionInfo" || (name == "Composition" && !W)) { if (auto w = A_({"width"})) W = atoi(w->c_str()); if (auto h = A_({"height"})) H = atoi(h->c_str()); if (auto n = A_({"name"})) if (compName.empty()) compName = *n; }
    if (name == "Deck") { decks.push_back({A_({"name"}) && *A_({"name"}) != "Deck" ? *A_({"name"}) : "Дека " + std::to_string(decks.size() + 1), {}}); deckDepth = (int)stack.size(); deckNamed = false; }
    if (name == "Param" && !inClip && layerDepth < 0 && deckDepth >= 0 && !deckNamed && !decks.empty()) { auto n = A_({"name"}); auto v = A_({"value"}); if (n && v && *n == "Name" && !v->empty()) { decks.back().name = *v; deckNamed = true; } }
    if (name == "Layer" && !inClip) { lnames.push_back(A_({"name"}) && *A_({"name"}) != "Layer" ? *A_({"name"}) : ""); layerNamed = false; if (!self) layerDepth = (int)stack.size(); }  // имя — из <Param name="Name">, атрибут — запасной
    if (name == "Param" && layerDepth >= 0 && !inClip && !layerNamed) { auto n = A_({"name"}); auto v = A_({"value"}); if (n && v && *n == "Name" && !lnames.empty()) { lnames.back() = *v; layerNamed = true; } }
    if (name == "Clip" && !inClip) { clipNamed = false; cur = Cl{A_({"layerindex", "layer"}) ? atoi(A_({"layerindex", "layer"})->c_str()) : -1, A_({"columnindex", "column"}) ? atoi(A_({"columnindex", "column"})->c_str()) : -1, "", A_({"name"}) && *A_({"name"}) != "Clip" ? *A_({"name"}) : ""};
      if (!self) { inClip = true; clipDepth = (int)stack.size(); } }
    if (inClip) { for (auto& p : at) if (cur.path.empty() && isMedia(p.second)) cur.path = p.second; if (name == "Param" && !clipNamed) { auto n = A_({"name"}); auto v = A_({"value"}); if (n && v && *n == "Name" && !v->empty()) { cur.nm = *v; clipNamed = true; } } }
    if (!self) stack.push_back(name); }
  int nL = std::max(1, (int)lnames.size()), nC = 1; size_t nclips = 0; for (auto& d : decks) for (auto& c : d.clips) { nL = std::max(nL, c.li + 1); nC = std::max(nC, c.col + 1); nclips++; }
  if (!nclips) { msg = "в файле не нашлось клипов с видео или картинками"; return false; }
  decks.erase(std::remove_if(decks.begin(), decks.end(), [&](const Dk& d) { return d.clips.empty() && decks.size() > 1; }), decks.end());
  A.newComp(); A.layers.clear(); COLS = std::max(nC, 4); COLM.assign(size_t(COLS), ColM()); DECKS.clear(); for (auto& d : decks) DECKS.push_back(d.name); if (DECKS.empty()) DECKS = {"Дека 1"};
  if (W >= 16 && H >= 16) { A.cmp.W = W; A.cmp.H = H; }
  for (int i = 0; i < nL; i++) { Layer L; const int ri = nL - 1 - i; L.name = ri < (int)lnames.size() && !lnames[size_t(ri)].empty() ? lnames[size_t(ri)] : "Слой " + std::to_string(ri + 1); L.fit(); A.layers.push_back(L); }
  std::set<std::string> files; const std::wstring base = path.substr(0, path.find_last_of(L"\\/") + 1);
  for (size_t d = 0; d < decks.size(); d++) for (auto& c : decks[d].clips) { std::wstring p = wd(c.path); if (p.size() > 1 && p[1] != L':' && p[0] != L'\\' && p[0] != L'/') p = base + p; for (auto& ch : p) if (ch == L'/') ch = L'\\';
    const int id = A.addFile(p); files.insert(c.path); Clip& K = A.layers[size_t(nL - 1 - c.li)].at(int(d), c.col); K = Clip(); K.media = id; K.name = c.nm; }
  A.selL = 0; A.selC = -1; VDECK = 0; A.compPath.clear(); A.undoReset();
  msg = "Импортировано из Resolume: " + std::to_string(nL) + " сл., " + std::to_string(files.size()) + " файл."; mmOpen = true; return true; }  // как в 1.0.x — сразу медиаменеджер
void avcDialog() { wchar_t buf[MAX_PATH * 2] = {0}; OPENFILENAMEW of = {sizeof of}; of.hwndOwner = A.hwnd; of.lpstrFile = buf; of.nMaxFile = MAX_PATH * 2; of.lpstrFilter = L"Композиция Resolume\0*.avc;*.xml\0"; of.Flags = OFN_FILEMUSTEXIST;
  if (GetOpenFileNameW(&of)) { std::string m; if (importAvc(buf, m)) A.status = m; else MessageBoxW(A.hwnd, wd(m).c_str(), L"Импорт из Resolume", MB_OK | MB_ICONWARNING); } }
/** Последняя колонка всегда пустая, про запас: что-то попало в неё (вставка, файл, генератор) — справа появляется новая. На всех деках. */
void spareCol() { if (COLS >= 999) return; for (auto& L : A.layers) for (int d = 0; d < (int)DECKS.size(); d++) if (!L.at(d, COLS - 1).empty()) { A.insCol(COLS); return; } }
void compDialog(bool saveAs);
namespace ui { void resetUi(); }
/** «Композиция → Новая» (Ctrl+N): новое шоу — пустая композиция и весь интерфейс по умолчанию. */
/** Демо-композиция, как у Resolume при первом запуске: 3 слоя лупов из папки demo рядом с программой (фоны — H.264, графика — VP9 с альфой). Ничего не запускаем. */
bool demoComp() {
  const std::wstring d = exeDir() + L"demo\\"; if (GetFileAttributesW((d + L"Неоновая плазма.mp4").c_str()) == INVALID_FILE_ATTRIBUTES) return false;
  struct It { int l, c; const wchar_t* f; }; const It it[] = {
    {0, 0, L"Неоновая плазма.mp4"}, {0, 1, L"Туннель.mp4"}, {0, 2, L"Аврора.mp4"}, {0, 3, L"Ретро-сетка.mp4"},
    {1, 0, L"Кольца.webm"}, {1, 1, L"Частицы.webm"}, {1, 2, L"Геометрия.webm"}, {1, 3, L"Кольца.webm"},
    {2, 0, L"Световые полосы.webm"}, {2, 1, L"Пульс.webm"}, {2, 2, L"Лучи.webm"}, {2, 3, L"Пульс.webm"}};
  A.newComp(); std::map<std::wstring, int> ids;
  for (auto& x : it) { const std::wstring f = d + x.f; if (GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES || x.l >= (int)A.layers.size()) continue; const size_t li = A.layers.size() - 1 - size_t(x.l);  /* x.l — номер снизу (Слой 1 — фоны); в списке слоёв верхний — первый */
    auto q = ids.find(f); const int id = q != ids.end() ? q->second : (ids[f] = A.addFile(f)); Clip& K = A.layers[li].cell(x.c); K = Clip(); K.media = id; }
  A.cmp.name = "Демо"; A.status = "Демо-композиция: 3 слоя лупов — щёлкните колонку или клип"; return true; }
void newShow() { if (prefConfirmNew && MessageBoxW(A.hwnd, L"Создать новое шоу? Несохранённые изменения пропадут, интерфейс вернётся к стандартному виду.", L"Медиасервер 2", MB_OKCANCEL | MB_ICONQUESTION) != IDOK) return;
  A.newComp(); ui::resetUi(); A.status = "Новое шоу: композиция и интерфейс — по умолчанию"; }
void compDialog(bool saveAs) {
  wchar_t buf[MAX_PATH * 2] = {0}; if (!A.compPath.empty()) wcsncpy(buf, A.compPath.c_str(), MAX_PATH * 2 - 1);
  OPENFILENAMEW of = {sizeof of}; of.hwndOwner = A.hwnd; of.lpstrFile = buf; of.nMaxFile = MAX_PATH * 2; of.lpstrFilter = L"Композиция Медиасервера 2\0*.ms2\0"; of.lpstrDefExt = L"ms2";
  if (saveAs) { of.Flags = OFN_OVERWRITEPROMPT; if (GetSaveFileNameW(&of)) { if (A.save(buf)) { A.compPath = buf; A.status = "Сохранено"; } else A.status = "Не удалось сохранить"; } }
  else { of.Flags = OFN_FILEMUSTEXIST; if (GetOpenFileNameW(&of)) A.status = A.load(buf) ? "Открыто" : "Не удалось открыть"; }
}

/** Тело панели во вкладке: поля 8 px, прокрутка. */
bool pbegin(const char* id) { ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8)); const bool r = ImGui::BeginChild(id, ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground); ImGui::PopStyleVar(); return r; }
void pend() { ImGui::EndChild(); }
void uiGrid() {
  ImGui::Begin("Сетка клипов");
  if (ImGui::Button("+ Слой")) A.addLayer();
  ImGui::SameLine(); if (ImGui::Button("■ Стоп всё")) for (int i = 0; i < (int)A.layers.size(); i++) A.stopLayer(i);
  ImGui::SameLine(); ImGui::SetNextItemWidth(130); pct("Мастер", &A.cmp.master);
  ImGui::SameLine(); ImGui::SetNextItemWidth(130); pct("Громкость", &A.cmp.vol);
  const float cw = std::max(90.f, (ImGui::GetContentRegionAvail().x - 200) / COLS - 6), chh = cw * 9 / 16;
  if (ImGui::BeginTable("grid", COLS + 1, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX)) {
    ImGui::TableSetupScrollFreeze(1, 1);  // слои слева и номера колонок сверху стоят при прокрутке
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
        Clip& C = L.cell(c); auto m = C.media >= 0 ? A.byId(C.media) : nullptr; const bool act = L.isLive(c), isSel = A.selL == li && A.selC == c;
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("cell", ImVec2(cw, chh));
        const bool hov = ImGui::IsItemHovered();
        const bool has = !C.empty();
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && has) { if (ImGui::GetIO().KeyCtrl) { A.selL = li; A.selC = c; } else A.trigger(li, c); }
        dl->AddRectFilled(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(24, 26, 30, 255), 3);
        if (m) { if (auto t = A.thumbTex(*m)) dl->AddImage((ImTextureID)(intptr_t)t, p0, ImVec2(p0.x + cw, p0.y + chh));
          dl->AddRectFilled(ImVec2(p0.x, p0.y + chh - 18), ImVec2(p0.x + cw, p0.y + chh), IM_COL32(0, 0, 0, 170));
          dl->PushClipRect(p0, ImVec2(p0.x + cw, p0.y + chh), true);
          dl->AddText(ImVec2(p0.x + 4, p0.y + chh - 17), IM_COL32(235, 238, 242, 255), m->ready ? (m->err.empty() ? m->name.c_str() : m->err.c_str()) : "читаю…");
          dl->PopClipRect();
          if (act) { const double ps = A.posOf(L.curId); if (ps >= 0) dl->AddRectFilled(ImVec2(p0.x, p0.y + chh - 3), ImVec2(p0.x + float(cw * ps), p0.y + chh), IM_COL32(106, 174, 255, 255)); } }
        else if (!C.ndi.empty()) {  // приём NDI
          dl->AddRectFilledMultiColor(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(60, 24, 70, 255), IM_COL32(90, 30, 100, 255), IM_COL32(40, 18, 50, 255), IM_COL32(30, 14, 38, 255));
          dl->PushClipRect(p0, ImVec2(p0.x + cw, p0.y + chh), true);
          dl->AddText(ImVec2(p0.x + 6, p0.y + 6), IM_COL32(230, 150, 255, 255), "● NDI");
          dl->AddText(ImVec2(p0.x + 6, p0.y + chh - 20), IM_COL32(235, 238, 242, 255), C.ndi.c_str());
          dl->PopClipRect(); }
        else if (C.gen >= 0) {  // генератор: свой цвет ячейки и название
          dl->AddRectFilledMultiColor(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(26, 52, 96, 255), IM_COL32(34, 70, 130, 255), IM_COL32(20, 34, 60, 255), IM_COL32(18, 28, 48, 255));
          dl->PushClipRect(p0, ImVec2(p0.x + cw, p0.y + chh), true);
          dl->AddText(ImVec2(p0.x + 6, p0.y + 6), IM_COL32(120, 180, 255, 255), "◆ генератор");
          dl->AddText(ImVec2(p0.x + 6, p0.y + chh - 20), IM_COL32(235, 238, 242, 255), m2::kGen[C.gen].n);
          dl->PopClipRect(); }
        if (!C.fx.empty()) { char b[16]; snprintf(b, sizeof b, "fx %d", (int)C.fx.size()); dl->AddRectFilled(ImVec2(p0.x + cw - 38, p0.y + 3), ImVec2(p0.x + cw - 3, p0.y + 19), IM_COL32(122, 77, 255, 230), 3); dl->AddText(ImVec2(p0.x + cw - 34, p0.y + 3), IM_COL32(255, 255, 255, 255), b); }
        if (act) dl->AddRect(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(64, 140, 255, 255), 3, 0, 2.5f);
        else if (isSel) dl->AddRect(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(200, 200, 210, 200), 3, 0, 1.5f);
        else if (hov) dl->AddRect(p0, ImVec2(p0.x + cw, p0.y + chh), IM_COL32(90, 100, 120, 255), 3);
        if (!m && C.gen >= 0 && hov) ImGui::SetTooltip("Генератор «%s»\nЩелчок — запустить, Ctrl+щелчок — выбрать", m2::kGen[C.gen].n);
        if (m && hov) ImGui::SetTooltip("%s\n%s · %dx%d · %.2f к/с · %s%s\nЩелчок — запустить, Ctrl+щелчок — выбрать", m->name.c_str(), m->codec.c_str(), m->w, m->h, m->fps, fmtTime(m->dur).c_str(), m->audio ? " · звук" : "");
        if (ImGui::BeginDragDropTarget()) {
          if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("MEDIA")) { L.cell(c) = Clip(); L.cell(c).media = *(const int*)p->Data; A.selL = li; A.selC = c; }
          if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("NDI")) { L.cell(c) = Clip(); L.cell(c).ndi = (const char*)p->Data; A.selL = li; A.selC = c; }
          if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("GEN")) { L.cell(c) = Clip(); L.cell(c).gen = *(const int*)p->Data; L.cell(c).gv = defVals(m2::kGen[L.cell(c).gen].par, m2::kGen[L.cell(c).gen].np); A.selL = li; A.selC = c; }
          if (has) if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("FX")) { const FxDrag* d = (const FxDrag*)p->Data; addFx(C.fx, d->def, d->preset); A.selL = li; A.selC = c; ImGui::SetWindowFocus("Клип"); }
          if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("CELL")) { const int* s = (const int*)p->Data; if (s[0] != li || s[1] != c) { Clip t = A.layers[s[0]].cell(s[1]); if (ImGui::GetIO().KeyCtrl) L.cell(c) = t; else { A.layers[s[0]].cell(s[1]) = L.cell(c); L.cell(c) = t; } } }
          ImGui::EndDragDropTarget(); }
        if (has && ImGui::BeginDragDropSource()) { int s[2] = {li, c}; ImGui::SetDragDropPayload("CELL", s, sizeof s); ImGui::TextUnformatted(m ? m->name.c_str() : !C.ndi.empty() ? C.ndi.c_str() : m2::kGen[C.gen].n); ImGui::TextDisabled("Ctrl — копия"); ImGui::EndDragDropSource(); }
        if (has && ImGui::BeginPopupContextItem("cellmenu")) { if (ImGui::MenuItem("Выбрать")) { A.selL = li; A.selC = c; } if (!C.fx.empty() && ImGui::MenuItem("Убрать эффекты")) C.fx.clear(); if (ImGui::MenuItem("Убрать клип")) { if (act) A.stopLayer(li); C = Clip(); } ImGui::EndPopup(); }
        ImGui::PopID();
      }
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
  ImGui::End();
}
void uiClip() {
  pbegin("Клип");
  if (A.selL < 0 || A.selL >= (int)A.layers.size() || A.selC < 0) { ImGui::TextDisabled("Выберите клип в сетке (щелчок или Ctrl+щелчок)"); pend(); return; }
  Layer& L = A.layers[A.selL]; Clip& C = L.cell(A.selC); auto m = C.media >= 0 ? A.byId(C.media) : nullptr;
  if (C.empty()) { ImGui::TextDisabled("В ячейке нет клипа"); pend(); return; }
  const bool isGen = !m && C.gen >= 0, isNdi = !m && !C.ndi.empty();
  if (isNdi) { ImGui::TextUnformatted(C.ndi.c_str()); ImGui::TextDisabled("приём NDI · %s · колонка %d", L.name.c_str(), A.selC + 1); }
  if (isNdi) {} else if (isGen) { ImGui::TextUnformatted(m2::kGen[C.gen].n); ImGui::TextDisabled("генератор · %s · колонка %d", L.name.c_str(), A.selC + 1); }
  else { if (auto t = A.thumbTex(*m)) { ImGui::Image((ImTextureID)(intptr_t)t, ImVec2(96, 54)); ImGui::SameLine(); }
    ImGui::BeginGroup(); ImGui::TextUnformatted(m->name.c_str()); ImGui::TextDisabled("%s · %dx%d · %.2f к/с · %s", m->codec.c_str(), m->w, m->h, m->fps, fmtTime(m->dur).c_str()); ImGui::TextDisabled("%s · колонка %d", L.name.c_str(), A.selC + 1); ImGui::EndGroup(); }
  if (isGen && ImGui::CollapsingHeader("Источник", ImGuiTreeNodeFlags_DefaultOpen)) { const m2::GenDef& G = m2::kGen[C.gen]; if (G.np) paramsUI(G.par, G.np, C.gv); else ImGui::TextDisabled("Без параметров"); pct("Скорость##g", &C.speed, 10); }
  if (!isGen && !isNdi && ImGui::CollapsingHeader("Транспорт", ImGuiTreeNodeFlags_DefaultOpen)) {
    auto db = [&](const char* t, int d) { const bool on = C.dir == d; if (on) ImGui::PushStyleColor(ImGuiCol_Button, kBlue); if (ImGui::Button(t, ImVec2(44, 0))) C.dir = d; if (on) ImGui::PopStyleColor(); };
    db("◀", -1); ImGui::SameLine(); db("❚❚", 0); ImGui::SameLine(); db("▶", 1);
    pct("Скорость", &C.speed, 10);
    ImGui::Combo("Цикл", &C.loop, kLoop, 4);
  }
  if (ImGui::CollapsingHeader("Видео", ImGuiTreeNodeFlags_DefaultOpen)) {
    ImGui::Checkbox("Убрать видео", &C.noV);
    pct("Прозрачность", &C.op);
    ImGui::Combo("Наложение", &C.blend, kBlendClip, kBlendN + 1);
    if (!isGen && !isNdi) ImGui::Combo("Размер", &C.fit, kFit, 4);
    xfUI(C.xf);
  }
  if (m && m->audio && ImGui::CollapsingHeader("Аудио", ImGuiTreeNodeFlags_DefaultOpen)) { ImGui::Checkbox("Убрать звук", &C.noA); pct("Громкость##a", &C.vol, 2); }
  char h[64]; snprintf(h, sizeof h, "Эффекты клипа (%d)###cfx", (int)C.fx.size());
  if (ImGui::CollapsingHeader(h, ImGuiTreeNodeFlags_DefaultOpen)) fxChainUI(C.fx); else acceptFx(C.fx);
  pend();
}
void uiLayer() {
  pbegin("Слой");
  if (A.selL < 0 || A.selL >= (int)A.layers.size()) { ImGui::TextDisabled("Выберите слой"); pend(); return; }
  Layer& L = A.layers[A.selL];
  char nm[128]; snprintf(nm, sizeof nm, "%s", L.name.c_str()); if (ImGui::InputText("Имя", nm, sizeof nm)) L.name = nm;
  if (ImGui::CollapsingHeader("Слой", ImGuiTreeNodeFlags_DefaultOpen)) {
    pct("Прозрачность##l", &L.op); ImGui::Combo("Наложение##l", &L.blend, kBlend, kBlendN);
    ImGui::Checkbox("Обход", &L.bypass); ImGui::SameLine(); ImGui::Checkbox("Соло", &L.solo); ImGui::SameLine(); ImGui::Checkbox("Без звука", &L.mute);
  }
  if (ImGui::CollapsingHeader("Аудио##l", ImGuiTreeNodeFlags_DefaultOpen)) pct("Громкость##l", &L.vol, 2);
  if (ImGui::CollapsingHeader("Переход", ImGuiTreeNodeFlags_DefaultOpen)) { const char* tr[] = {"Резкий", "Наплыв"}; ImGui::Combo("Переход", &L.trans, tr, 2); if (L.trans == 1) { ImGui::Combo("Вид##tk", &L.tkind, kTrKind, kTrKindN); ImGui::Combo("Кривая##tc", &L.tcurve, kTrCurve, kTrCurveN); } if (L.trans == 1) num("Длительность", &L.tdur, 0.01f, 0.05f, 10, "%.2f с", 0.1f); }
  if (ImGui::CollapsingHeader("Видео##l", ImGuiTreeNodeFlags_DefaultOpen)) xfUI(L.xf);
  { char h[64]; snprintf(h, sizeof h, "Эффекты слоя (%d)###lfx", (int)L.fx.size()); if (ImGui::CollapsingHeader(h, ImGuiTreeNodeFlags_DefaultOpen)) { ImGui::PushID("lfx"); fxChainUI(L.fx); ImGui::PopID(); } else acceptFx(L.fx); }
  ImGui::Separator();
  if (ImGui::Button("Слой вверх") && A.selL > 0) { std::swap(A.layers[A.selL], A.layers[A.selL - 1]); A.selL--; }
  ImGui::SameLine(); if (ImGui::Button("Слой вниз") && A.selL + 1 < (int)A.layers.size()) { std::swap(A.layers[A.selL], A.layers[A.selL + 1]); A.selL++; }
  ImGui::SameLine(); if (ImGui::Button("Удалить слой") && A.layers.size() > 1) { A.stopLayer(A.selL); A.layers.erase(A.layers.begin() + A.selL); A.selL = std::min(A.selL, (int)A.layers.size() - 1); A.selC = -1; }
  pend();
}
void uiComp() {
  pbegin("Композиция");
  if (ImGui::CollapsingHeader("Размер", ImGuiTreeNodeFlags_DefaultOpen)) {
    int wh[2] = {A.cmp.W, A.cmp.H}; if (ImGui::InputInt2("Ш × В", wh)) { A.cmp.W = std::max(16, std::min(8192, wh[0])); A.cmp.H = std::max(16, std::min(8192, wh[1])); }
    const int pr[][2] = {{1920, 1080}, {3840, 2160}, {1280, 720}, {1080, 1920}};
    for (auto& p : pr) { ImGui::SameLine(); char b[32]; snprintf(b, sizeof b, "%d×%d", p[0], p[1]); if (ImGui::SmallButton(b)) { A.cmp.W = p[0]; A.cmp.H = p[1]; } }
  }
  if (ImGui::CollapsingHeader("Композиция", ImGuiTreeNodeFlags_DefaultOpen)) { pct("Мастер##c", &A.cmp.master); pct("Скорость##c", &A.cmp.speed, 10); num("Темп, BPM", &A.cmp.bpm, 0.1f, 20, 300, "%.1f", 1); }
  if (ImGui::CollapsingHeader("Аудио##c", ImGuiTreeNodeFlags_DefaultOpen)) pct("Громкость##c", &A.cmp.vol, 2);
  if (ImGui::CollapsingHeader("Видео##c", ImGuiTreeNodeFlags_DefaultOpen)) xfUI(A.cmp.xf);
  { char h[64]; snprintf(h, sizeof h, "Эффекты композиции (%d)###sfx", (int)A.cmp.fx.size()); if (ImGui::CollapsingHeader(h, ImGuiTreeNodeFlags_DefaultOpen)) { ImGui::PushID("sfx"); fxChainUI(A.cmp.fx); ImGui::PopID(); } else acceptFx(A.cmp.fx); }
  pend();
}
void uiMonitor() {
  ImGui::Begin("Монитор композиции");
  const ImVec2 av = ImGui::GetContentRegionAvail(); const float k = std::min(av.x / A.cmp.W, (av.y - 4) / A.cmp.H);
  if (k > 0 && A.comp.outSrv()) { const ImVec2 sz(A.cmp.W * k, A.cmp.H * k); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (av.x - sz.x) / 2); ImGui::Image((ImTextureID)(intptr_t)A.comp.outSrv(), sz); }
  ImGui::End();
}
void uiFiles() {
  pbegin("Файлы");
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
  pend();
}
/** Браузер эффектов: видеоэффекты и Notch-стиль, у каждого — готовые варианты; перетащить на клип, в панель или двойной щелчок. */
void uiEffects() {
  pbegin("Эффекты");
  static char q[64] = ""; ImGui::SetNextItemWidth(-1); ImGui::InputTextWithHint("##fq", "Поиск", q, sizeof q);
  const std::string lq = lowerU8(q);
  auto target = []() -> std::vector<FxInst>* { if (A.selL >= 0 && A.selL < (int)A.layers.size()) { if (A.selC >= 0 && !A.layers[A.selL].cell(A.selC).empty()) return &A.layers[A.selL].cell(A.selC).fx; return &A.layers[A.selL].fx; } return &A.cmp.fx; };
  ImGui::BeginChild("fxl");
  for (int grp = 0; grp < 2; grp++) {
    std::vector<int> ids; for (int i = 0; i < m2::kFxN; i++) if (m2::kFx[i].notch == (grp == 1)) ids.push_back(i);
    std::sort(ids.begin(), ids.end(), [](int a, int b) { return wd(m2::kFx[a].n) < wd(m2::kFx[b].n); });
    char h[64]; snprintf(h, sizeof h, "%s  %d###g%d", grp ? "NOTCH-СТИЛЬ" : "ВИДЕОЭФФЕКТЫ", (int)ids.size(), grp);
    ImGui::PushStyleColor(ImGuiCol_Text, grp ? ImVec4(1, 0.55f, 0.24f, 1) : ImVec4(0.37f, 0.66f, 1, 1));
    const bool open = ImGui::CollapsingHeader(h, grp ? 0 : ImGuiTreeNodeFlags_DefaultOpen); ImGui::PopStyleColor();
    if (!open && lq.empty()) continue;
    for (int i : ids) { const m2::FxDef& D = m2::kFx[i]; auto pr = presetsOf(D);
      const bool me = lq.empty() || lowerU8(D.n).find(lq) != std::string::npos || lowerU8(D.en).find(lq) != std::string::npos;
      std::vector<int> kids; for (int k = 0; k < (int)pr.size(); k++) if (me || lowerU8(pr[k].first).find(lq) != std::string::npos) kids.push_back(k);
      if (!me && kids.empty()) continue;
      ImGui::PushID(i);
      auto item = [&](const char* name, int preset, bool leaf) {
        const bool o = ImGui::TreeNodeEx(name, (leaf ? ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen : 0) | ImGuiTreeNodeFlags_SpanAvailWidth | (lq.empty() ? 0 : ImGuiTreeNodeFlags_DefaultOpen));
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) addFx(*target(), i, preset);
        if (ImGui::IsItemHovered() && preset < 0 && D.en[0]) ImGui::SetTooltip("%s\nДвойной щелчок — добавить к выбранному клипу или слою", D.en);
        if (ImGui::BeginDragDropSource()) { FxDrag d{i, preset}; ImGui::SetDragDropPayload("FX", &d, sizeof d); ImGui::Text("%s", name); ImGui::EndDragDropSource(); }
        return o; };
      if (kids.empty()) item(D.n, -1, true);
      else if (item(D.n, -1, false)) { for (int k : kids) { ImGui::PushID(k); item(pr[k].first.c_str(), k, true); ImGui::PopID(); } ImGui::TreePop(); }
      ImGui::PopID(); }
  }
  ImGui::EndChild();
  pend();
}
/** Браузер источников: генераторы движка; перетащить в ячейку сетки или двойной щелчок — в выбранную ячейку. */
void uiSources() {
  pbegin("Источники");
  static char q[64] = ""; ImGui::SetNextItemWidth(-1); ImGui::InputTextWithHint("##sq", "Поиск", q, sizeof q);
  const std::string lq = lowerU8(q);
  ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.37f, 0.66f, 1, 1)); const bool open = ImGui::CollapsingHeader("ГЕНЕРАТОРЫ", ImGuiTreeNodeFlags_DefaultOpen); ImGui::PopStyleColor();
  if (open) for (int i = 0; i < m2::kGenN; i++) { const m2::GenDef& G = m2::kGen[i];
    if (!lq.empty() && lowerU8(G.n).find(lq) == std::string::npos) continue;
    ImGui::PushID(i); ImGui::Selectable(G.n);
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && A.selL >= 0 && A.selL < (int)A.layers.size()) {
      int col = A.selC; if (col < 0) for (int c = 0; c < COLS; c++) if (A.layers[A.selL].cell(c).empty()) { col = c; break; }
      if (col >= 0) { Clip& C = A.layers[A.selL].cell(col); C = Clip(); C.gen = i; C.gv = defVals(G.par, G.np); A.selC = col; } }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Перетащите в ячейку сетки; двойной щелчок — в выбранную ячейку");
    if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("GEN", &i, sizeof i); ImGui::Text("◆ %s", G.n); ImGui::EndDragDropSource(); }
    ImGui::PopID(); }
  ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.6f, 1, 1)); const bool nOpen = ImGui::CollapsingHeader("NDI В СЕТИ", ImGuiTreeNodeFlags_DefaultOpen); ImGui::PopStyleColor();
  if (nOpen) {
    static std::vector<std::string> list; static double lastT = -10; static std::atomic<bool> busy{false}; static std::mutex lm;
    const double t = ImGui::GetTime();
    if (t - lastT > 3 && !busy) { lastT = t; busy = true; std::thread([] { auto l = ms::ndi::Finder::get().list(500); { std::lock_guard<std::mutex> g(lm); list = l; } busy = false; }).detach(); }
    std::vector<std::string> cp; { std::lock_guard<std::mutex> g(lm); cp = list; }
    if (!ms::ndi::Lib::get().ok()) ImGui::TextDisabled("Библиотека NDI не найдена (Processing.NDI.Lib.x64.dll рядом с программой или NDI Runtime)");
    else if (cp.empty()) ImGui::TextDisabled(busy ? "поиск…" : "источников нет");
    for (auto& n : cp) { ImGui::PushID(n.c_str()); ImGui::Selectable(n.c_str());
      if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && A.selL >= 0 && A.selL < (int)A.layers.size()) {
        int col = A.selC; if (col < 0) for (int c = 0; c < COLS; c++) if (A.layers[A.selL].cell(c).empty()) { col = c; break; }
        if (col >= 0) { Clip& C = A.layers[A.selL].cell(col); C = Clip(); C.ndi = n; A.selC = col; } }
      if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("NDI", n.c_str(), n.size() + 1); ImGui::Text("● NDI %s", n.c_str()); ImGui::EndDragDropSource(); }
      ImGui::PopID(); }
  }
  pend();
}
/** Рамка (центр, размер, поворот) на поле предпросмотра, как в Resolume: тянуть — переместить, любой угол — размер (Shift — целые пиксели),
 *  края прилипают к краям поля и соседним рамкам (Alt — без прилипания). 0 — ничего, 1 — выбрана, 2 — правый щелчок (меню). */
std::vector<float> rectSnapX, rectSnapY;  // линии прилипания (в пикселях холста), их задаёт поле
/** Подпись слайса — только если влезает в его рамку (при мелком масштабе сотни подписей налезали и вылезали за экран), и обрезана по рамке. */
void slLabel(ImDrawList* dl, const ImVec2* q, ImU32 col, const char* label, bool sel) {
  if (!label || !*label) return; float x0 = q[0].x, y0 = q[0].y, x1 = x0, y1 = y0; for (int k = 1; k < 4; k++) { x0 = std::min(x0, q[k].x); y0 = std::min(y0, q[k].y); x1 = std::max(x1, q[k].x); y1 = std::max(y1, q[k].y); }
  const ImVec2 ts = ImGui::CalcTextSize(label); if (!sel && (x1 - x0 < ts.x + 8 || y1 - y0 < ts.y + 4)) return;
  dl->PushClipRect(ImVec2(x0, y0), ImVec2(x1, y1), true); dl->AddText(ImVec2(q[0].x + 4, q[0].y + 2), col, label); dl->PopClipRect(); }
int rectEdit(ImDrawList* dl, ImVec2 p0, float k, float* r, ImU32 col, const char* id, bool sel, const char* label, float maxW, float maxH, bool lock = false) {
  const float a = r[4] * 3.14159265f / 180, cs = std::cos(a), sn = std::sin(a);
  auto P = [&](float x, float y) { return ImVec2(p0.x + (r[0] + cs * x - sn * y) * k, p0.y + (r[1] + sn * x + cs * y) * k); };
  const float w = r[2] / 2, h = r[3] / 2; ImVec2 q[4] = {P(-w, -h), P(w, -h), P(w, h), P(-w, h)};
  dl->AddQuad(q[0], q[1], q[2], q[3], col, sel ? 2.5f : 1.5f);
  slLabel(dl, q, col, label, sel);
  if (lock) { const ImVec2 c(q[1].x - 14, q[1].y + 6); dl->AddRectFilled(ImVec2(c.x, c.y + 5), ImVec2(c.x + 10, c.y + 13), col, 1); dl->PathArcTo(ImVec2(c.x + 5, c.y + 5), 3.5f, 3.14159f, 6.28318f); dl->PathStroke(col, 0, 1.5f); }
  int res = 0; ImGuiIO& io = ImGui::GetIO(); ImGui::PushID(id);
  auto snap = [&]() { if (io.KeyAlt || r[4] != 0 || k <= 0) return; const float tol = 8 / k;  // прилипание: ближайшая линия для левого/правого и верхнего/нижнего края
    auto best = [&](float e0, float e1, const std::vector<float>& L, float& d) { float bd = tol; bool ok = false; for (float x : L) { if (std::fabs(x - e0) < bd) { bd = std::fabs(x - e0); d = x - e0; ok = true; } if (std::fabs(x - e1) < bd) { bd = std::fabs(x - e1); d = x - e1; ok = true; } } return ok; };
    float d; if (best(r[0] - r[2] / 2, r[0] + r[2] / 2, rectSnapX, d)) r[0] += d; if (best(r[1] - r[3] / 2, r[1] + r[3] / 2, rectSnapY, d)) r[1] += d; };
  // ручки размера — четыре угла; тянешь угол — противоположный стоит на месте
  static const float SX[4] = {-1, 1, 1, -1}, SY[4] = {-1, -1, 1, 1}; bool anyRs = false;
  for (int c = 0; c < 4; c++) { ImGui::SetCursorScreenPos(ImVec2(q[c].x - 6, q[c].y - 6)); char hid[4] = {'h', char('0' + c), 0};
    ImGui::InvisibleButton(hid, ImVec2(12, 12)); const bool act = ImGui::IsItemActive() && !lock; anyRs |= act;
    if (!lock && (ImGui::IsItemHovered() || act)) ImGui::SetMouseCursor(SX[c] * SY[c] > 0 ? ImGuiMouseCursor_ResizeNWSE : ImGuiMouseCursor_ResizeNESW);
    if (ImGui::IsItemClicked(0)) res = 1; if (ImGui::IsItemClicked(1)) res = 2;
    if (sel && !lock) dl->AddRectFilled(ImVec2(q[c].x - 4, q[c].y - 4), ImVec2(q[c].x + 4, q[c].y + 4), col);
    if (act && k > 0) { const float dx = io.MouseDelta.x / k, dy = io.MouseDelta.y / k; const float lx = cs * dx + sn * dy, ly = -sn * dx + cs * dy;
      const float nw = std::max(1.f, r[2] + SX[c] * lx), nh = std::max(1.f, r[3] + SY[c] * ly), mx = SX[c] * (nw - r[2]) / 2, my = SY[c] * (nh - r[3]) / 2;
      r[2] = nw; r[3] = nh; r[0] += cs * mx - sn * my; r[1] += sn * mx + cs * my;
      if (!io.KeyAlt && r[4] == 0) { const float tol = 8 / k; const float ex = r[0] + SX[c] * r[2] / 2, ey = r[1] + SY[c] * r[3] / 2;  // прилипает тянутый угол
        for (float x : rectSnapX) if (std::fabs(x - ex) < tol) { const float d = x - ex; r[2] += SX[c] * d; r[0] += d / 2; break; }
        for (float y : rectSnapY) if (std::fabs(y - ey) < tol) { const float d = y - ey; r[3] += SY[c] * d; r[1] += d / 2; break; } }
      if (io.KeyShift) { r[0] = std::round(r[0] * 2) / 2; r[1] = std::round(r[1] * 2) / 2; r[2] = std::round(r[2]); r[3] = std::round(r[3]); } } }
  // тело рамки — переместить
  float x0 = std::min({q[0].x, q[1].x, q[2].x, q[3].x}), x1 = std::max({q[0].x, q[1].x, q[2].x, q[3].x}), y0 = std::min({q[0].y, q[1].y, q[2].y, q[3].y}), y1 = std::max({q[0].y, q[1].y, q[2].y, q[3].y});
  ImGui::SetCursorScreenPos(ImVec2(x0, y0)); ImGui::InvisibleButton("mv", ImVec2(std::max(4.f, x1 - x0), std::max(4.f, y1 - y0)));
  if (ImGui::IsItemClicked(0) && !res) res = 1; if (ImGui::IsItemClicked(1)) res = 2;
  static float acc[2]; if (ImGui::IsItemActivated()) { acc[0] = r[0]; acc[1] = r[1]; }
  if (ImGui::IsItemActive() && k > 0 && !anyRs && !lock) { acc[0] += io.MouseDelta.x / k; acc[1] += io.MouseDelta.y / k; r[0] = std::round(acc[0] * 2) / 2; r[1] = std::round(acc[1] * 2) / 2; snap(); ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll); }
  ImGui::PopID(); (void)maxW; (void)maxH;
  return res;
}
/** Срез по углам (перспектива, как Corner pin в Resolume): каждый угол тянется отдельно, тело — сдвиг всех. 0 — ничего, 1 — выбран, 2 — правый щелчок. */
int cornerEdit(ImDrawList* dl, ImVec2 p0, float k, float* pts, ImU32 col, const char* id, bool sel, const char* label, bool lock) {
  ImVec2 q[4]; for (int i = 0; i < 4; i++) q[i] = ImVec2(p0.x + pts[i * 2] * k, p0.y + pts[i * 2 + 1] * k);
  dl->AddQuad(q[0], q[1], q[2], q[3], col, sel ? 2.5f : 1.5f); slLabel(dl, q, col, label, sel);
  if (sel) for (int i = 0; i < 4; i++) { dl->AddLine(q[i], q[(i + 2) % 4], (col & 0x00ffffff) | 0x50000000, 1); }  // диагонали — видно перекос
  int res = 0; ImGuiIO& io = ImGui::GetIO(); ImGui::PushID(id); bool anyC = false;
  for (int i = 0; i < 4; i++) { ImGui::SetCursorScreenPos(ImVec2(q[i].x - 7, q[i].y - 7)); char hid[4] = {'c', char('0' + i), 0}; ImGui::InvisibleButton(hid, ImVec2(14, 14));
    const bool act = ImGui::IsItemActive() && !lock; anyC |= act; if (ImGui::IsItemClicked(0)) res = 1; if (ImGui::IsItemClicked(1)) res = 2;
    if (!lock && (ImGui::IsItemHovered() || act)) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    if (sel) { dl->AddCircleFilled(q[i], 5, col); dl->AddCircle(q[i], 7, IM_COL32(0, 0, 0, 160), 0, 1.5f); }
    if (act && k > 0) { pts[i * 2] += io.MouseDelta.x / k; pts[i * 2 + 1] += io.MouseDelta.y / k; if (io.KeyShift) { pts[i * 2] = std::round(pts[i * 2]); pts[i * 2 + 1] = std::round(pts[i * 2 + 1]); } } }
  float x0 = q[0].x, x1 = q[0].x, y0 = q[0].y, y1 = q[0].y; for (auto& v : q) { x0 = std::min(x0, v.x); x1 = std::max(x1, v.x); y0 = std::min(y0, v.y); y1 = std::max(y1, v.y); }
  ImGui::SetCursorScreenPos(ImVec2(x0 + 8, y0 + 8)); ImGui::InvisibleButton("mv", ImVec2(std::max(4.f, x1 - x0 - 16), std::max(4.f, y1 - y0 - 16)));
  if (ImGui::IsItemClicked(0) && !res) res = 1; if (ImGui::IsItemClicked(1)) res = 2;
  if (ImGui::IsItemActive() && !anyC && !lock && k > 0) { for (int i = 0; i < 4; i++) { pts[i * 2] += io.MouseDelta.x / k; pts[i * 2 + 1] += io.MouseDelta.y / k; } ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll); }
  ImGui::PopID(); return res; }
/** Сетка деформации из четырёх углов: точки по билинейной раскладке (как «Subdivisions» в Resolume). */
void warpFromCorners(Slice& l) { const int nx = l.gx, ny = l.gy; l.wp.assign(size_t(2 * (nx + 1) * (ny + 1)), 0); const float* P = l.pts;
  for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { const float u = i / float(nx), w = j / float(ny); const float tx = P[0] + (P[2] - P[0]) * u, ty = P[1] + (P[3] - P[1]) * u, bx = P[6] + (P[4] - P[6]) * u, by = P[7] + (P[5] - P[7]) * u;
    l.wp[size_t(2 * (j * (nx + 1) + i))] = tx + (bx - tx) * w; l.wp[size_t(2 * (j * (nx + 1) + i) + 1)] = ty + (by - ty) * w; } }
/** Правка сетки деформации: каждую точку тянем мышью; углы сетки остаются и углами слайса. */
int warpEdit(ImDrawList* dl, ImVec2 p0, float k, Slice& l, ImU32 col, const char* id, bool sel) { const int nx = l.gx, ny = l.gy; auto Q = [&](int i, int j) { const float* P = &l.wp[size_t(2 * (j * (nx + 1) + i))]; return ImVec2(p0.x + P[0] * k, p0.y + P[1] * k); };
  for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { if (i < nx) dl->AddLine(Q(i, j), Q(i + 1, j), col, (j == 0 || j == ny) ? 2.f : 1.f); if (j < ny) dl->AddLine(Q(i, j), Q(i, j + 1), col, (i == 0 || i == nx) ? 2.f : 1.f); }
  dl->AddText(ImVec2(Q(0, 0).x + 4, Q(0, 0).y + 2), col, l.name.c_str()); int res = 0; ImGuiIO& io = ImGui::GetIO(); ImGui::PushID(id);
  for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { const ImVec2 q = Q(i, j); ImGui::SetCursorScreenPos(ImVec2(q.x - 6, q.y - 6)); ImGui::PushID(j * 64 + i); ImGui::InvisibleButton("w", ImVec2(12, 12));
    const bool act = ImGui::IsItemActive() && !l.lock; if (ImGui::IsItemClicked(0)) res = 1; if (ImGui::IsItemClicked(1)) res = 2; if (!l.lock && (ImGui::IsItemHovered() || act)) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    if (sel) { dl->AddCircleFilled(q, 4, col); dl->AddCircle(q, 6, IM_COL32(0, 0, 0, 160), 0, 1.2f); }
    if (act && k > 0) { float* P = &l.wp[size_t(2 * (j * (nx + 1) + i))]; P[0] += io.MouseDelta.x / k; P[1] += io.MouseDelta.y / k; } ImGui::PopID(); }
  const int cI[4][2] = {{0, 0}, {nx, 0}, {nx, ny}, {0, ny}}; for (int c = 0; c < 4; c++) { const float* P = &l.wp[size_t(2 * (cI[c][1] * (nx + 1) + cI[c][0]))]; l.pts[c * 2] = P[0]; l.pts[c * 2 + 1] = P[1]; }
  ImGui::PopID(); return res; }
/** Углы из прямоугольника выхода (центр, размер, поворот). */
void cornersFromRect(const float* r, float* pts) { const float a = r[4] * 3.14159265f / 180, cs = std::cos(a), sn = std::sin(a), w = r[2] / 2, h = r[3] / 2; const float X[4] = {-w, w, w, -w}, Y[4] = {-h, -h, h, h};
  for (int i = 0; i < 4; i++) { pts[i * 2] = r[0] + cs * X[i] - sn * Y[i]; pts[i * 2 + 1] = r[1] + sn * X[i] + cs * Y[i]; } }
/** Имя источника среза. */
std::string srcName(int s) { if (s == -1) return "Композиция"; if (s == 62) return "Превью"; if (s == 63) return "Выбранный слой"; if (s >= 0 && s < (int)A.layers.size()) return "Слой: " + A.layers[size_t(s)].name; if (s <= -10 && -10 - s < (int)SCR.size()) return "Экран: " + SCR[size_t(-10 - s)].name; return "Композиция"; }
/** Что показывает композиция: кадр — или тестовая таблица (Выход → «Показать тестовую таблицу», как в Resolume: и монитор, и вход «Расширенного выхода», и выходы). */
ID3D11ShaderResourceView* compView() { if (testCard && A.cgrOk) { static const int g = cg::byName("Тестовая сетка"); if (g >= 0) { static std::vector<float> v; if (v.empty()) v = defVals(cg::kG[g].par, cg::kG[g].np); int W = 0, H = 0;
      if (auto t = A.cgr.draw(g, v, cg::defText(g), ImGui::GetTime(), A.cmp.W, A.cmp.H, W, H, "testcardC")) return t; } } return A.comp.outSrv(); }
ID3D11ShaderResourceView* srcTex(int s) { if (s == 63) s = A.selL >= 0 && A.selL < 60 ? A.selL : -1; if (s >= 0 && s < 64) { if (s == 62 && !A.pvHas) return nullptr; return A.comp.capSrv(s); } if (s <= -10) return SRUN.srvAt(size_t(-10 - s)); return compView(); }
/** Поле предпросмотра: картинка W×H вписана в область; возвращает левый верхний угол и масштаб. */
void previewBox(const char* title, ImTextureID tex, int W, int H, ImVec2 sz, ImVec2& p0, float& k) {
  ImGui::BeginGroup(); ImGui::TextDisabled("%s — %d×%d", title, W, H);
  const ImVec2 c = ImGui::GetCursorScreenPos(); k = std::min(sz.x / W, (sz.y - ImGui::GetTextLineHeightWithSpacing()) / H); if (k <= 0) k = 0.01f;
  p0 = ImVec2(c.x + (sz.x - W * k) / 2, c.y); ImDrawList* dl = ImGui::GetWindowDrawList();
  dl->AddRectFilled(c, ImVec2(c.x + sz.x, c.y + H * k), IM_COL32(12, 13, 15, 255));
  if (tex) dl->AddImage(tex, p0, ImVec2(p0.x + W * k, p0.y + H * k)); else dl->AddRectFilled(p0, ImVec2(p0.x + W * k, p0.y + H * k), IM_COL32(0, 0, 0, 255));
  dl->AddRect(p0, ImVec2(p0.x + W * k, p0.y + H * k), IM_COL32(70, 80, 95, 255));
  ImGui::Dummy(ImVec2(sz.x, H * k)); ImGui::EndGroup();
}
const char* kShape[] = {"Прямоугольник", "Эллипс", "Треугольник", "Шестиугольник"};
const char* kFlip[] = {"Нет", "По горизонтали", "По вертикали", "Оба"};
bool rect5(const char* lab, float* r) {
  bool ch = false; ImGui::PushID(lab); ImGui::TextDisabled("%s", lab);
  const float w = (ImGui::GetContentRegionAvail().x - 16) / 5; const char* nm[5] = {"X", "Y", "Ш", "В", "°"};
  for (int i = 0; i < 5; i++) { if (i) ImGui::SameLine(0, 4); ImGui::SetNextItemWidth(w); char id[8]; snprintf(id, sizeof id, "##%d", i);
    ch |= num(id, &r[i], i == 4 ? 0.5f : 1.f, i == 2 || i == 3 ? 1.f : -16384.f, 16384.f, i == 4 ? "%.1f°" : (std::string(nm[i]) + " %.0f").c_str(), i == 4 ? 1.f : 1.f);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(i == 0 ? "Центр X" : i == 1 ? "Центр Y" : i == 2 ? "Ширина" : i == 3 ? "Высота" : "Поворот"); }
  ImGui::PopID(); return ch;
}
void uiScreens(bool& vis) {
  vis = pbegin("Экраны");
  if (!vis) { pend(); return; }
  if (!srunOk) { ImGui::TextColored(ImVec4(1, .5f, .4f, 1), "Экраны недоступны: %s", SRUN.err.c_str()); pend(); return; }
  if (ImGui::Button("+ Экран")) { SCR.push_back(newScreen((int)SCR.size() + 1)); selS = (int)SCR.size() - 1; selSl = 0; scrDirty = true; }
  if (SCR.empty()) { ImGui::SameLine(); ImGui::TextDisabled("Экранов нет — F выводит всю композицию. Экран: свой размер, слайсы из композиции, свой монитор."); pend(); return; }
  selS = std::max(0, std::min((int)SCR.size() - 1, selS)); Screen& S = SCR[selS];
  ImGui::SameLine(); ImGui::SetNextItemWidth(220);
  if (ImGui::BeginCombo("##scr", S.name.c_str())) { for (int i = 0; i < (int)SCR.size(); i++) { ImGui::PushID(i); if (ImGui::Selectable(SCR[i].name.c_str(), i == selS)) { selS = i; selSl = 0; } ImGui::PopID(); } ImGui::EndCombo(); }
  ImGui::SameLine(); if (ImGui::Button("Копия")) { Screen c = S; c.name = nextScrName(); c.hasMon = false; c.ndi = false; c.ndiNm.clear(); SCR.push_back(c); selS = (int)SCR.size() - 1; pend(); return; }
  ImGui::SameLine(); if (ImGui::Button("Удалить экран")) { SCR.erase(SCR.begin() + selS); selS = std::max(0, selS - 1); scrDirty = true; pend(); return; }
  // экран: имя, размер, монитор
  char nm[96]; snprintf(nm, sizeof nm, "%s", S.name.c_str()); ImGui::SetNextItemWidth(200); if (ImGui::InputText("Имя##s", nm, sizeof nm)) S.name = nm;
  ImGui::SameLine(); int wh[2] = {S.w, S.h}; ImGui::SetNextItemWidth(150); if (ImGui::InputInt2("Размер", wh)) { S.w = std::max(16, std::min(16384, wh[0])); S.h = std::max(16, std::min(16384, wh[1])); }
  ImGui::SameLine(); auto ms = listMonitors(); std::string cur = "нет"; for (size_t i = 0; i < ms.size(); i++) if (S.hasMon && EqualRect(&ms[i].r, &S.mon)) cur = "Экран " + std::to_string(i + 1) + ": " + ms[i].name;
  ImGui::SetNextItemWidth(260);
  if (ImGui::BeginCombo("Монитор", cur.c_str())) {
    if (ImGui::Selectable("нет", !S.hasMon)) { S.hasMon = false; scrDirty = true; }
    for (size_t i = 0; i < ms.size(); i++) { char b[256]; snprintf(b, sizeof b, "Экран %d: %s — %ldx%ld%s", int(i + 1), ms[i].name.c_str(), ms[i].r.right - ms[i].r.left, ms[i].r.bottom - ms[i].r.top, ms[i].primary ? " (основной)" : "");
      if (ImGui::Selectable(b, S.hasMon && EqualRect(&ms[i].r, &S.mon))) { for (auto& o : SCR) if (&o != &S && o.hasMon && EqualRect(&o.mon, &ms[i].r)) o.hasMon = false; S.hasMon = true; S.mon = ms[i].r; scrDirty = true; } }
    ImGui::EndCombo(); }
  if (S.hasMon) { ImGui::SameLine(); if (ImGui::SmallButton("Размер монитора")) { S.w = S.mon.right - S.mon.left; S.h = S.mon.bottom - S.mon.top; } }
  { // NDI-выход этого экрана
    const bool lib = ms::ndi::Lib::get().ok(); ImGui::BeginDisabled(!lib); ImGui::Checkbox("NDI##sn", &S.ndi); ImGui::EndDisabled();
    if (!lib) { ImGui::SameLine(); ImGui::TextDisabled("нет библиотеки NDI"); }
    else { ImGui::SameLine(); char nn[96]; snprintf(nn, sizeof nn, "%s", S.ndiNm.c_str()); ImGui::SetNextItemWidth(200); if (ImGui::InputTextWithHint("##snn", scrNdiName(S).c_str(), nn, sizeof nn, ImGuiInputTextFlags_EnterReturnsTrue)) S.ndiNm = nn;
      if (selS < (int)SNDI.size() && SNDI[selS]) { ImGui::SameLine(); ImGui::TextColored(ImVec4(0.9f, 0.6f, 1, 1), "● в сети · подключений %d", SNDI[selS]->tx.connections()); } } }
  ImGui::SameLine(); if (ImGui::Checkbox("Вкл", &S.on)) scrDirty = true; ImGui::SameLine(); ImGui::SetNextItemWidth(110); pct("Прозрачность##s", &S.op);
  // два поля: вход (композиция) и выход (экран)
  const ImVec2 av = ImGui::GetContentRegionAvail(); const ImVec2 box((av.x - 12) / 2, std::max(160.f, av.y * 0.55f));
  ImVec2 pi, po; float ki, ko;
  ImGui::BeginGroup(); previewBox("Вход: композиция", (ImTextureID)(intptr_t)compView(), A.cmp.W, A.cmp.H, box, pi, ki); ImGui::EndGroup();
  ImGui::SameLine(0, 12);
  ImGui::BeginGroup(); previewBox("Выход: экран", (ImTextureID)(intptr_t)SRUN.srvAt(size_t(selS)), S.w, S.h, box, po, ko); ImGui::EndGroup();
  const ImVec2 after = ImGui::GetCursorScreenPos();
  ImDrawList* dl = ImGui::GetWindowDrawList();
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < (int)S.sl.size(); i++) { const bool sel = i == selSl; if ((pass == 1) != sel) continue; Slice& l = S.sl[i];  // выбранный — последним, сверху
    const ImU32 col = sel ? IM_COL32(64, 160, 255, 255) : IM_COL32(150, 160, 175, 200); char id[32];
    snprintf(id, sizeof id, "in%d", i); dl->PushClipRect(pi, ImVec2(pi.x + A.cmp.W * ki, pi.y + A.cmp.H * ki), true); if (rectEdit(dl, pi, ki, l.in, col, id, sel, l.name.c_str(), float(A.cmp.W), float(A.cmp.H))) selSl = i; dl->PopClipRect();
    snprintf(id, sizeof id, "out%d", i); dl->PushClipRect(po, ImVec2(po.x + S.w * ko, po.y + S.h * ko), true); if (rectEdit(dl, po, ko, l.out, col, id, sel, l.name.c_str(), float(S.w), float(S.h))) selSl = i; dl->PopClipRect(); }
  for (int i = 0; i < (int)S.mk.size(); i++) { char id[32]; snprintf(id, sizeof id, "mk%d", i); dl->PushClipRect(po, ImVec2(po.x + S.w * ko, po.y + S.h * ko), true); rectEdit(dl, po, ko, S.mk[i].c, IM_COL32(255, 176, 46, 220), id, false, S.mk[i].keep ? "маска: оставить" : "маска: вырезать", float(S.w), float(S.h)); dl->PopClipRect(); }
  ImGui::SetCursorScreenPos(after);
  ImGui::TextDisabled("Рамку тянуть мышью, правый нижний угол — размер (Shift — целые пиксели)");
  // слайсы и маски
  ImGui::BeginChild("slp", ImVec2(0, 0), ImGuiChildFlags_Borders);
  if (ImGui::BeginTable("sll", 2, ImGuiTableFlags_Resizable)) {
    ImGui::TableSetupColumn("список", ImGuiTableColumnFlags_WidthFixed, 200); ImGui::TableSetupColumn("свойства"); ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    if (ImGui::SmallButton("+ Слайс")) { Slice l; l.name = nextSlName(S); l.in[0] = A.cmp.W / 4.f; l.in[1] = A.cmp.H / 4.f; l.in[2] = A.cmp.W / 2.f; l.in[3] = A.cmp.H / 2.f;
      l.out[0] = S.w / 4.f; l.out[1] = S.h / 4.f; l.out[2] = S.w / 2.f; l.out[3] = S.h / 2.f; S.sl.push_back(l); selSl = (int)S.sl.size() - 1; }
    ImGui::SameLine(); if (ImGui::SmallButton("+ Маска")) { SMask m; m.c[0] = S.w / 2.f; m.c[1] = S.h / 2.f; m.c[2] = float(S.w); m.c[3] = float(S.h); S.mk.push_back(m); }
    int del = -1, delM = -1;
    for (int i = 0; i < (int)S.sl.size(); i++) { ImGui::PushID(i); ImGui::Checkbox("##on", &S.sl[i].on); ImGui::SameLine(); if (ImGui::Selectable(S.sl[i].name.c_str(), i == selSl)) selSl = i;
      if (ImGui::BeginPopupContextItem()) { if (ImGui::MenuItem("Копия")) { Slice c = S.sl[i]; c.name = nextSlName(S); S.sl.push_back(c); } if (ImGui::MenuItem("Удалить")) del = i; ImGui::EndPopup(); } ImGui::PopID(); }
    for (int i = 0; i < (int)S.mk.size(); i++) { ImGui::PushID(1000 + i); ImGui::Checkbox("##on", &S.mk[i].on); ImGui::SameLine(); ImGui::TextColored(ImVec4(1, .69f, .18f, 1), "Маска %d", i + 1);
      ImGui::SameLine(); if (ImGui::SmallButton("✕")) delM = i; ImGui::PopID(); }
    if (del >= 0) { S.sl.erase(S.sl.begin() + del); selSl = std::max(0, selSl - 1); }
    if (delM >= 0) S.mk.erase(S.mk.begin() + delM);
    ImGui::TableSetColumnIndex(1);
    if (selSl >= 0 && selSl < (int)S.sl.size()) { Slice& l = S.sl[selSl];
      char sn[96]; snprintf(sn, sizeof sn, "%s", l.name.c_str()); if (ImGui::InputText("Имя##sl", sn, sizeof sn)) l.name = sn;
      rect5("Вход (из композиции)", l.in); rect5("Выход (на экране)", l.out);
      if (ImGui::SmallButton("Вход = вся композиция")) { l.in[0] = A.cmp.W / 2.f; l.in[1] = A.cmp.H / 2.f; l.in[2] = float(A.cmp.W); l.in[3] = float(A.cmp.H); l.in[4] = 0; }
      ImGui::SameLine(); if (ImGui::SmallButton("Выход = весь экран")) { l.out[0] = S.w / 2.f; l.out[1] = S.h / 2.f; l.out[2] = float(S.w); l.out[3] = float(S.h); l.out[4] = 0; }
      ImGui::SameLine(); if (ImGui::SmallButton("Выход = размер входа")) { l.out[2] = l.in[2]; l.out[3] = l.in[3]; }
      ImGui::SetNextItemWidth(160); ImGui::Combo("Отражение", &l.flip, kFlip, 4); ImGui::SameLine(); ImGui::Checkbox("Чёрная подложка", &l.bbg);
      ImGui::Checkbox("Мягкие края", &l.soft);
      if (l.soft) { const char* sl[5] = {"Слева %%", "Справа %%", "Сверху %%", "Снизу %%", "Гамма"}; for (int i = 0; i < 5; i++) { ImGui::SetNextItemWidth(160); num(sl[i], &l.sf[i], i == 4 ? 0.01f : 0.2f, i == 4 ? 0.1f : 0.f, i == 4 ? 4.f : 50.f, i == 4 ? "%.2f" : "%.1f", i == 4 ? 0.05f : 1.f); } }
      ImGui::SetNextItemWidth(160); num("Яркость", &l.br, 0.5f, -100, 100, "%.0f", 1); ImGui::SameLine(); ImGui::SetNextItemWidth(160); num("Контраст", &l.ct, 0.5f, -100, 100, "%.0f", 1);
      const char* rgbN[3] = {"R", "G", "B"}; for (int i = 0; i < 3; i++) { if (i) ImGui::SameLine(); ImGui::SetNextItemWidth(110); num(rgbN[i], &l.rgb[i], 0.5f, -100, 100, "%.0f", 1); }
    }
    for (int i = 0; i < (int)S.mk.size(); i++) { SMask& m = S.mk[i]; ImGui::PushID(2000 + i); ImGui::Separator(); ImGui::TextColored(ImVec4(1, .69f, .18f, 1), "Маска %d", i + 1);
      ImGui::SameLine(); ImGui::SetNextItemWidth(150); ImGui::Combo("##sh", &m.shape, kShape, 4); ImGui::SameLine(); int kp = m.keep ? 0 : 1; const char* kk[2] = {"Оставить внутри", "Вырезать"}; ImGui::SetNextItemWidth(150); if (ImGui::Combo("##kp", &kp, kk, 2)) m.keep = kp == 0;
      rect5("Маска на экране", m.c); ImGui::PopID(); }
    ImGui::EndTable(); }
  ImGui::EndChild();
  pend();
}
void uiRecord();
void uiStatus() {
  ImGuiViewport* vp = ImGui::GetMainViewport(); const float h = ImGui::GetFrameHeight();
  ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y - h)); ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, h));
  ImGui::Begin("##status", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
  ImGui::Text("%.0f к/с · сведение %.2f мс · %dx%d · %s%s · звук: %s", ImGui::GetIO().Framerate, A.renderMs, A.cmp.W, A.cmp.H, A.adapter.c_str(), A.warp ? " (программно)" : "", A.aout.running() ? A.aout.dev.c_str() : "нет");
  if (REC.on) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1, .35f, .4f, 1), " · ● запись"); } if (NOUT.on) { ImGui::SameLine(); ImGui::TextColored(ImVec4(0.9f, 0.6f, 1, 1), " · ● NDI %d", NOUT.connections()); }
  ImGui::SameLine(); if (OUTS.wins.empty()) ImGui::TextDisabled(" · выход: нет"); else ImGui::TextColored(ImVec4(1, 0.36f, 0.42f, 1), " · ● выход: %d", (int)OUTS.wins.size());
  if (!A.status.empty()) { ImGui::SameLine(); ImGui::TextDisabled(" · %s", A.status.c_str()); }
  if (!A.lastErr.empty()) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), " · %s", A.lastErr.c_str()); }
  ImGui::End();
}

// ───────── самопроверка: клипы, колонка, наплыв, свойства, сохранение ─────────
int stMons = 0, scrC[3] = {-1, -1, -1}, scrCorner = -1;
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
    for (size_t i = 0; i < l.size() && i < A.layers.size(); i++) { A.layers[i].cell(0).media = l[i]->id; A.layers[i].cell(1).media = l[(i + 1) % l.size()]->id; A.layers[i].trans = 1; A.layers[i].tdur = 0.5f; }
    A.triggerColumn(0); A.stPhase = 2; A.stFrame = 0; return;
  }
  std::vector<uint8_t> px; const int W = A.cmp.W, H = A.cmp.H;
  if (A.stPhase == 2 && A.stFrame >= 90) {  // кадр есть → сдвиг клипа верхнего слоя на +400 по X
    A.comp.readback(A.comp.out(), px); long lit = 0, tot = 0; for (size_t i = 0; i < px.size(); i += 4 * 97) { tot++; if (px[i] + px[i + 1] + px[i + 2] > 30) lit++; } lit0 = tot ? double(lit) / tot : 0;
    for (auto& L : A.layers) L.cell(0).fit = 3;  // исходный размер — чтобы сдвиг был виден
    A.comp.readback(A.comp.out(), px); x0 = meanX(px, W, H);
    for (auto& L : A.layers) L.cell(0).xf.tx = 400;
    A.stPhase = 3; A.stFrame = 0; return;
  }
  if (A.stPhase == 3 && A.stFrame >= 30) { A.comp.readback(A.comp.out(), px); x1 = meanX(px, W, H); A.triggerColumn(1); A.stPhase = 4; A.stFrame = 0; return; }  // и наплыв на колонку 2
  static bool undoOk = false, panOk = false; static float metroPeak = 0; static int metroClicks = 0;
  static double litAfter = 0; static int red[3] = {0}, inv[3] = {0}, fxFail = -1, chainLit = 0;
  auto center = [&](int* o) { A.comp.readback(A.comp.out(), px); if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + W / 2) * 4]; o[0] = q[0]; o[1] = q[1]; o[2] = q[2]; } };
  if (A.stPhase == 4 && A.stFrame >= 60) {
    const std::wstring p = dataDir() + L"selftest.ms2"; saved = A.save(p); const size_t nl = A.layers.size(); A.newComp(); loaded = A.load(p) && A.layers.size() == nl && A.layers[0].cell(0).xf.tx == 400;
    { std::vector<float> ab(48000 * 2, 0.f); metroOn = true; metroBpm = 120; masterPan = 0; metroPh = -1; masterAudio(ab.data(), 48000, 48000, 10.0); metroOn = false;
      float pk = 0; int clicks = 0; bool was = false; for (int i = 0; i < 48000; i++) { const float a = std::fabs(ab[2 * i]); pk = std::max(pk, a); const bool on = a > 0.05f; if (on && !was) clicks++; was = on || (was && a > 0.001f); }
      std::vector<float> pb(200, 0.5f); masterPan = 1; masterAudio(pb.data(), 100, 48000, 0); masterPan = 0; metroPeak = pk; metroClicks = clicks; panOk = pb[0] == 0 && pb[1] > 0.4f; }
    { const std::string n0 = A.layers[0].name; A.undoReset(); A.layers[0].name = "ПРОВЕРКА"; A.undo(); const bool u1 = A.layers[0].name == n0; A.redo(); undoOk = u1 && A.layers[0].name == "ПРОВЕРКА"; A.layers[0].name = n0; }
    long lit = 0, tot = 0; A.comp.readback(A.comp.out(), px); for (size_t i = 0; i < px.size(); i += 4 * 97) { tot++; if (px[i] + px[i + 1] + px[i + 2] > 30) lit++; } litAfter = tot ? double(lit) / tot : 0;
    // генератор «Сплошной цвет» красным на весь кадр
    A.newComp(); const int g = genByName("Сплошной цвет"); if (g >= 0) { Clip& C = A.layers[0].cell(0); C.gen = g; C.gv = defVals(m2::kGen[g].par, m2::kGen[g].np); for (int i = 0; i < m2::kGen[g].np; i++) if (m2::kGen[g].par[i].t == 'c') { C.gv[i * 4] = 1; C.gv[i * 4 + 1] = 0; C.gv[i * 4 + 2] = 0; } A.layers[0].trans = 0; A.trigger(0, 0); }
    A.stPhase = 5; A.stFrame = 0; return;
  }
  static int mk[3] = {-1, -1, -1}, gr[3] = {-1, -1, -1}; static long long artPolls = 0; static int dmxA = -1, dmxS = -1; static float dmxM = -1; static float anA = -1, anB = -1; static bool anSaved = false, oscCol = false, oscStop = false; static long long oscRx = 0;
  static bool deckKept = false, apOk = false, artCol = false, artLive = false; static long long artPk = 0; static std::string artTcv, artErr; static SOCKET artSock = INVALID_SOCKET; static std::chrono::steady_clock::time_point artT0; static std::chrono::steady_clock::time_point apT0;
  auto solid = [&](Clip& C, float r, float g2, float b) { const int g = genByName("Сплошной цвет"); C = Clip(); if (g < 0) return; C.gen = g; C.gv = defVals(m2::kGen[g].par, m2::kGen[g].np);
    for (int i = 0; i < m2::kGen[g].np; i++) if (m2::kGen[g].par[i].t == 'c') { C.gv[i * 4] = r; C.gv[i * 4 + 1] = g2; C.gv[i * 4 + 2] = b; } };
  if (A.stPhase == 5 && A.stFrame >= 20 && A.stFrame < 1000) { center(red);  // маска: внизу красный, сверху чёрный «по яркости» → чёрное
    for (auto& L : A.layers) L.trans = 0;
    solid(A.layers[1].cell(0), 1, 0, 0); solid(A.layers[0].cell(0), 0, 0, 0); A.layers[0].maskMode = 2; A.trigger(1, 0); A.trigger(0, 0);
    { Anim an; an.mode = 1; an.lo = 0; an.hi = 1; an.dur = 0.7f; an.base = A.cmp.xpos; an.T0 = tcx::nowS(); A.cmp.an["Положение"] = an; }
    A.stPhase = 50; A.stFrame = 0; return; }
  if (A.stPhase == 50 && A.stFrame >= 15) { center(mk); anA = A.cmp.xpos;  // группа (прозрачность 50 %) на новой деке — клип первой деки играет дальше
    A.layers[0].maskMode = 0; A.stopLayer(0); A.layers[0].cell(0) = Clip(); A.selL = 1; A.grpNew(); if (Group* g = grpById(A.layers[1].grp)) g->op = 0.5f; A.insDeck(1);
    A.stPhase = 51; A.stFrame = 0; return; }
  if (A.stPhase == 51 && A.stFrame >= 15) { center(gr); anB = A.cmp.xpos; anSaved = A.serialize().find("an|s|-1|Положение|1 ") != std::string::npos; A.cmp.an.clear(); A.cmp.xpos = 0.5f; deckKept = A.layers[1].active == 0 && A.layers[1].deck == 0 && VDECK == 1;
    A.rmDeck(1); A.selG = 0; A.selL = 1; A.grpUngroup(true); A.stopLayer(1); A.layers[1].cell(0) = Clip(); solid(A.layers[0].cell(0), 1, 0, 0); A.trigger(0, 0);
    solid(A.layers[2].cell(0), 0, 0, 0); solid(A.layers[2].cell(1), 0, 0, 0); A.layers[2].cell(0).len = 0.4f; A.layers[2].cell(1).len = 0.4f; A.layers[2].cell(0).ap = 2; A.layers[2].cell(0).noV = true; A.layers[2].cell(1).noV = true;
    A.trigger(2, 0); apT0 = std::chrono::steady_clock::now(); A.stPhase = 52; A.stFrame = 0; return; }
  if (A.stPhase == 52) { const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - apT0).count();
    if (A.layers[2].active == 1) apOk = true; if (!apOk && el < 6) return;
    A.stopLayer(2); A.layers[2].cell(0) = Clip(); A.layers[2].cell(1) = Clip();
    // Art-Net таймкод: слушаем 127.0.0.1, шлём себе OpTimeCode с 01:00:00:00; колонка 2 — запуск в 01:00:00:10
    solid(A.layers[2].cell(1), 0, 0, 0); A.layers[2].cell(1).noV = true; COLM[1].tc = true; COLM[1].tcv = "01:00:00:10"; A.curCol = -1;
    TCS.src = 4; TCS.fps = 1; TCS.artIp = "127.0.0.1"; TCS.artPort = 6454; TCS.artFrom.clear(); tcApply();
    artSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); artT0 = std::chrono::steady_clock::now(); A.stPhase = 53; A.stFrame = 0; return; }
  if (A.stPhase == 53) { const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - artT0).count();
    if (artSock != INVALID_SOCKET) { const int f = int(el * 25); unsigned char b[19] = {'A', 'r', 't', '-', 'N', 'e', 't', 0, 0x00, 0x97, 0, 14, 0, 0, (unsigned char)(f % 25), (unsigned char)((f / 25) % 60), 0, 1, 1};
      sockaddr_in to = {}; to.sin_family = AF_INET; to.sin_port = htons(6454); inet_pton(AF_INET, "127.0.0.1", &to.sin_addr); sendto(artSock, (const char*)b, 19, 0, (sockaddr*)&to, sizeof to); }
    if (A.stFrame == 3) { const unsigned char pl[14] = {'A', 'r', 't', '-', 'N', 'e', 't', 0, 0x00, 0x20, 0, 14, 0, 0}; sockaddr_in to = {}; to.sin_family = AF_INET; to.sin_port = htons(6454); inet_pton(AF_INET, "127.0.0.1", &to.sin_addr); sendto(artSock, (const char*)pl, 14, 0, (sockaddr*)&to, sizeof to); }
    artPolls = (long long)ART.polls.load();
    if (A.curCol == 1) artCol = true; artPk = (long long)ART.tc.load(); if (XC.live()) artLive = true; artTcv = tcStr(tcNow());
    if (!(artCol && artLive && el > 1.5) && el < 8) return;
    { std::lock_guard<std::mutex> l(ART.m); artErr = ART.err; }
    closesocket(artSock); artSock = INVALID_SOCKET; COLM[1].tc = false; A.stopLayer(2); A.layers[2].cell(1) = Clip(); TCS.src = 0; tcApply();
    // OSC: встроенный адрес колонки и свой ярлык (остановить слой)
    solid(A.layers[2].cell(2), 0, 0, 0); A.layers[2].cell(2).noV = true; A.curCol = -1; { Bind b; b.in = 3; b.osc = "/test/stop"; b.tg = 3; b.li = 2; BINDS.push_back(b); }
    artSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); artT0 = std::chrono::steady_clock::now(); A.stPhase = 54; A.stFrame = 0; return; }
  if (A.stPhase == 54) { const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - artT0).count();
    auto osc = [&](const char* ad) { std::vector<unsigned char> b(ad, ad + strlen(ad) + 1); while (b.size() % 4) b.push_back(0); const unsigned char t[8] = {',', 'i', 0, 0, 0, 0, 0, 1}; b.insert(b.end(), t, t + 8);
      sockaddr_in to = {}; to.sin_family = AF_INET; to.sin_port = htons(u_short(oscPort)); inet_pton(AF_INET, "127.0.0.1", &to.sin_addr); sendto(artSock, (const char*)b.data(), (int)b.size(), 0, (sockaddr*)&to, sizeof to); };
    if (!oscCol) { if (A.stFrame % 5 == 1) osc("/composition/columns/3/connect"); if (A.curCol == 2 && A.layers[2].active == 2) oscCol = true; }
    else if (!oscStop) { if (A.stFrame % 5 == 1) osc("/test/stop"); if (A.layers[2].active < 0) oscStop = true; }
    oscRx = (long long)OSCRX.rx.load(); if (!(oscCol && oscStop) && el < 8) return;
    BINDS.clear(); A.layers[2].cell(2) = Clip();
    // DMX: вход Art-Net 0:0:0 и sACN 7; канал 5 Art-Net → «Мастер» композиции
    DMXI.clear(); { DmxIn a; DMXI.push_back(a); DmxIn b; b.proto = 1; b.uni = 7; DMXI.push_back(b); } TCS.artIp = "127.0.0.1"; dmxApply();
    { Bind b; b.in = 4; b.ch = 0; b.code = 5; b.tg = 2; b.key = "s|Мастер"; b.mn = 0; b.mx = 1; BINDS.push_back(b); }
    artT0 = std::chrono::steady_clock::now(); A.stPhase = 55; A.stFrame = 0; return; }
  if (A.stPhase == 55) { const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - artT0).count();
    if (A.stFrame % 4 == 2) { unsigned char d[18 + 512] = {'A', 'r', 't', '-', 'N', 'e', 't', 0, 0x00, 0x50, 0, 14, 0, 0, 0, 0, 2, 0}; d[18 + 4] = 200;
      sockaddr_in to = {}; to.sin_family = AF_INET; to.sin_port = htons(6454); inet_pton(AF_INET, "127.0.0.1", &to.sin_addr); sendto(artSock, (const char*)d, sizeof d, 0, (sockaddr*)&to, sizeof to);
      unsigned char e[126 + 512] = {0}; e[1] = 0x10; memcpy(e + 4, "ASC-E1.17", 9); e[21] = 4; e[113] = 0; e[114] = 7; e[117] = 2; e[123] = (513 >> 8); e[124] = 513 & 255; e[125] = 0; e[126 + 2] = 77;
      to.sin_port = htons(5568); sendto(artSock, (const char*)e, sizeof e, 0, (sockaddr*)&to, sizeof to); }
    dmxA = dmxVal(0, 5); dmxS = dmxVal(1, 3); dmxM = A.cmp.master;
    if (!(dmxA == 200 && dmxS == 77 && std::fabs(dmxM - 200 / 255.f) < 0.01f) && el < 8) return;
    closesocket(artSock); artSock = INVALID_SOCKET; BINDS.clear(); DMXI.clear(); dmxApply(); A.cmp.master = 1; TCS.artIp.clear(); tcApply(); A.stPhase = 5; A.stFrame = 1000; return; }
  if (A.stPhase == 5 && A.stFrame >= 1010) {
    { Screen S; S.name = "проверка"; S.w = 960; S.h = 540; Slice l; l.in[0] = W / 4.f; l.in[1] = H / 2.f; l.in[2] = W / 2.f; l.in[3] = float(H); l.out[0] = 480; l.out[1] = 270; l.out[2] = 960; l.out[3] = 540; S.sl.push_back(l);
      SMask m; m.shape = 1; m.keep = true; m.c[0] = 480; m.c[1] = 270; m.c[2] = 960; m.c[3] = 540; S.mk.push_back(m); SCR.clear(); SCR.push_back(S); selS = 0; } const int d = fxByKey("inv"); if (d >= 0) addFx(A.cmp.fx, d, -1); A.stPhase = 6; A.stFrame = 0; return; }  // инверсия на композиции → бирюзовый
  if (A.stPhase == 6 && A.stFrame >= 10) {
    center(inv);
    { std::vector<uint8_t> sp; ComPtr<ID3D11Resource> rs; ComPtr<ID3D11Texture2D> tx; if (auto v = SRUN.srvAt(0)) { v->GetResource(&rs); rs.As(&tx); }
      if (tx && A.comp.readback(tx.Get(), sp) && sp.size() >= size_t(960 * 540 * 4)) { const uint8_t* c = &sp[(size_t(270) * 960 + 480) * 4]; scrC[0] = c[0]; scrC[1] = c[1]; scrC[2] = c[2]; scrCorner = sp[(size_t(3) * 960 + 3) * 4] + sp[(size_t(3) * 960 + 3) * 4 + 1] + sp[(size_t(3) * 960 + 3) * 4 + 2]; } }
    A.cmp.fx.clear();
    // цепочка из нескольких эффектов на клипе (Notch-стиль в том числе) — кадр не должен пропасть
    for (const char* k : {"blur", "kal", "hue", "posterize"}) { const int d = fxByKey(k); if (d >= 0) addFx(A.layers[0].cell(0).fx, d, -1); }
    { auto ms = listMonitors(); stMons = (int)ms.size(); if (!ms.empty()) OUTS.open(ms[0]); }  // выход на экран
    A.stPhase = 7; A.stFrame = 0; return;
  }
  static int outN = 0; static std::string bad; static std::unique_ptr<ms::ndi::Recv> rx; static std::chrono::steady_clock::time_point t8; static std::string ndiSrc, recPath;
  static long long ndiFrames = 0, recFrames = 0, recBytes = 0; static int ndiC[3] = {-1, -1, -1}; static bool ndiLib = false; static std::unique_ptr<ms::ndi::Recv> rxs; static std::string sSrc; static long long sFrames = 0; static int sC[3] = {-1, -1, -1};
  if (A.stPhase == 7 && A.stFrame >= 15) {
    A.comp.readback(A.comp.out(), px); for (size_t i = 0; i < px.size(); i += 4 * 97) if (px[i] + px[i + 1] + px[i + 2] > 30) chainLit++;
    outN = (int)OUTS.wins.size(); OUTS.closeAll();
    fxFail = A.fxOk ? A.fx.compileAll() : -1; for (auto& b2 : A.fx.bad) bad += b2 + " ";
    A.layers[0].cell(0).fx.clear(); A.cmp.fx.clear();  // ровный красный — легко узнать на приёме
    recCodec = 0; recStart(dataDir());
    ndiLib = ms::ndi::Lib::get().ok(); if (ndiLib) { NOUT.start("MS2 selftest", 60); if (SCR.empty()) SCR.push_back(newScreen(1)); SCR[0].ndi = true; SCR[0].ndiNm = "MS2 screen test"; }
    t8 = std::chrono::steady_clock::now(); A.stPhase = 8; A.stFrame = 0; return;
  }
  if (A.stPhase == 8) {
    const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t8).count();
    if (ndiLib && !rx && A.stFrame % 20 == 0) for (auto& n : ms::ndi::Finder::get().list(0)) if (n.find("MS2 selftest") != std::string::npos) { ndiSrc = n; rx = std::make_unique<ms::ndi::Recv>(); rx->open(n); break; }
    if (ndiLib && !rxs && A.stFrame % 20 == 10) for (auto& n : ms::ndi::Finder::get().list(0)) if (n.find("MS2 screen test") != std::string::npos) { sSrc = n; rxs = std::make_unique<ms::ndi::Recv>(); rxs->open(n); break; }
    const bool got = !ndiLib || (rx && rx->frames > 60 && rxs && rxs->frames > 60);
    if (!((got && el > 4) || el > 25)) return;
    if (rx) { ndiFrames = (long long)rx->frames; if (auto f = rx->latest()) { const uint8_t* q = &f->px[(size_t(f->h / 2) * f->w + f->w / 2) * 4]; ndiC[0] = q[0]; ndiC[1] = q[1]; ndiC[2] = q[2]; } rx.reset(); }
    if (rxs) { sFrames = (long long)rxs->frames; if (auto f = rxs->latest()) { const uint8_t* q = &f->px[(size_t(f->h / 2) * f->w + f->w / 2) * 4]; sC[0] = q[0]; sC[1] = q[1]; sC[2] = q[2]; } rxs.reset(); }
    if (!SCR.empty()) SCR[0].ndi = false; SNDI.clear();
    NOUT.stop(); recFrames = (long long)REC.frames; recStop(); recPath = recLast;
    { WIN32_FILE_ATTRIBUTE_DATA fa = {}; if (!recPath.empty() && GetFileAttributesExW(wd(recPath).c_str(), GetFileExInfoStandard, &fa)) recBytes = (long long)fa.nFileSizeLow + ((long long)fa.nFileSizeHigh << 32); }
    std::string files; { std::lock_guard<std::mutex> g(A.mm); for (auto& m : A.media) files += "{\"имя\":\"" + m->name + "\",\"кодек\":\"" + m->codec + "\",\"свой\":" + (m->own ? "true" : "false") + ",\"миниатюра\":" + (m->thumb.size() == size_t(TW * TH * 4) ? "true" : "false") + ",\"err\":\"" + m->err + "\"},"; }
    if (!files.empty()) files.pop_back();
    const bool moved = x0 > 0 && x1 > 0 && x1 - x0 > 100;
    const bool genOk = red[0] > 200 && red[1] < 40 && red[2] < 40, invOk = inv[0] < 40 && inv[1] > 200 && inv[2] > 200;
    const bool ok = lit0 > 0.1 && moved && saved && loaded && litAfter > 0.05 && genOk && invOk && chainLit > 0 && fxFail == 0 && (stMons == 0 || outN == 1) && std::abs(scrC[0] - inv[0]) < 30 && std::abs(scrC[1] - inv[1]) < 30 && std::abs(scrC[2] - inv[2]) < 30 && scrCorner >= 0 && scrCorner < 30
      && recFrames > 30 && recBytes > 2000 && mk[0] < 30 && mk[1] < 30 && mk[2] < 30 && gr[0] > 90 && gr[0] < 170 && gr[1] < 30 && deckKept && apOk && undoOk && oscCol && oscStop && artPolls > 0 && dmxA == 200 && dmxS == 77 && std::fabs(dmxM - 200 / 255.f) < 0.01f && panOk && metroPeak > 0.2f && metroClicks >= 1 && anSaved && anA >= 0 && anA <= 1 && anB >= 0 && anB <= 1 && std::fabs(anA - anB) > 0.01f && artCol && artLive && artPk > 10 && (!ndiLib || (ndiFrames > 5 && ndiC[0] > 200 && ndiC[1] < 40 && ndiC[2] < 40 && sFrames > ndiFrames / 3 && sC[0] > 200 && sC[1] < 40 && sC[2] < 40));
    char b[4200]; snprintf(b, sizeof b, "{\"ok\":%s,\"кадров_в_секунду\":%.1f,\"сведение_мс\":%.3f,\"кадр_есть\":%.2f,\"сдвиг_x\":[%.0f,%.0f],\"после_наплыва\":%.2f,\"сохранено\":%s,\"открыто\":%s,"
      "\"генератор_красный\":[%d,%d,%d],\"инверсия\":[%d,%d,%d],\"цепочка_эффектов\":%d,\"экран_центр\":[%d,%d,%d],\"экран_угол\":%d,\"маска\":[%d,%d,%d],\"группа_50\":[%d,%d,%d],\"дека_играет\":%s,\"автопилот\":%s,\"отмена\":%s,\"метроном\":[%.2f,%d],\"панорама\":%s,\"режим_параметра\":[%.3f,%.3f],\"osc_колонка\":%s,\"osc_ярлык\":%s,\"osc_принято\":%lld,\"dmx_artnet\":%d,\"dmx_sacn\":%d,\"dmx_мастер\":%.3f,\"режим_сохранён\":%s,\"artnet_опросов\":%lld,\"artnet_тк_пакетов\":%lld,\"artnet_сигнал\":%s,\"artnet_колонка\":%s,\"artnet_тк\":\"%s\",\"artnet_ошибка\":\"%s\",\"запись_кадров\":%lld,\"запись_байт\":%lld,\"ndi_библиотека\":%s,\"ndi_источник\":\"%s\",\"ndi_кадров\":%lld,\"ndi_центр\":[%d,%d,%d],\"ndi_экран\":\"%s\",\"ndi_экран_кадров\":%lld,\"ndi_экран_центр\":[%d,%d,%d],\"мониторов\":%d,\"выход_открыт\":%d,\"эффектов\":%d,\"генераторов\":%d,\"шейдеров_не_собралось\":%d,\"не_собрались\":\"%s\",\"видеокарта\":\"%s\",\"ошибка\":\"%s\",\"файлы\":[",
      ok ? "true" : "false", ImGui::GetIO().Framerate, A.renderMs, lit0, x0, x1, litAfter, saved ? "true" : "false", loaded ? "true" : "false", red[0], red[1], red[2], inv[0], inv[1], inv[2], chainLit, scrC[0], scrC[1], scrC[2], scrCorner, mk[0], mk[1], mk[2], gr[0], gr[1], gr[2], deckKept ? "true" : "false", apOk ? "true" : "false", undoOk ? "true" : "false", metroPeak, metroClicks, panOk ? "true" : "false", anA, anB, oscCol ? "true" : "false", oscStop ? "true" : "false", oscRx, dmxA, dmxS, dmxM, anSaved ? "true" : "false", artPolls, artPk, artLive ? "true" : "false", artCol ? "true" : "false", artTcv.c_str(), artErr.c_str(), recFrames, recBytes, ndiLib ? "true" : "false", ndiSrc.c_str(), ndiFrames, ndiC[0], ndiC[1], ndiC[2], sSrc.c_str(), sFrames, sC[0], sC[1], sC[2], stMons, outN, m2::kFxN, m2::kGenN, fxFail, bad.c_str(), A.adapter.c_str(), A.lastErr.c_str());
    const std::string rep = std::string(b) + files + "]}";
    FILE* f = _wfopen(A.stOut.c_str(), L"wb"); if (f) { fwrite(rep.data(), 1, rep.size(), f); fclose(f); }
    PostQuitMessage(0); A.stPhase = 9;
  }
}

// ───────── миниатюры генераторов, превью клипа, живой кадр слоя ─────────
struct RtTex { ComPtr<ID3D11Texture2D> t; ComPtr<ID3D11RenderTargetView> rtv; ComPtr<ID3D11ShaderResourceView> srv; int w = 0, h = 0; };
bool makeRt(RtTex& r, int w, int h) {
  if (r.t && r.w == w && r.h == h) return true; r = RtTex();
  D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
  if (FAILED(A.dev->CreateTexture2D(&d, nullptr, &r.t))) return false; A.dev->CreateRenderTargetView(r.t.Get(), nullptr, &r.rtv); A.dev->CreateShaderResourceView(r.t.Get(), nullptr, &r.srv); r.w = w; r.h = h; return true;
}
/** Картинку src — в текстуру r целиком (тем же шейдером, что выход на экран). */
/** Своя миниатюра клипа: PNG → текстура (кэш по пути). */
std::map<std::string, ComPtr<ID3D11ShaderResourceView>> customThumbs;
ID3D11ShaderResourceView* customThumb(const std::string& f) { if (f.empty()) return nullptr; auto it = customThumbs.find(f); if (it != customThumbs.end()) return it->second.Get();
  ComPtr<ID3D11ShaderResourceView> srv; ComPtr<IWICImagingFactory> wf; ComPtr<IWICBitmapDecoder> dec; ComPtr<IWICBitmapFrameDecode> fr; ComPtr<IWICFormatConverter> cv;
  if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wf))) && SUCCEEDED(wf->CreateDecoderFromFilename(wd(f).c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) && SUCCEEDED(dec->GetFrame(0, &fr))) {
    UINT W = 0, H = 0; fr->GetSize(&W, &H); wf->CreateFormatConverter(&cv); cv->Initialize(fr.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom);
    std::vector<uint8_t> px(size_t(W) * H * 4); cv->CopyPixels(nullptr, W * 4, UINT(px.size()), px.data());
    D3D11_TEXTURE2D_DESC d = {}; d.Width = W; d.Height = H; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_IMMUTABLE; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd = {px.data(), W * 4, 0}; ComPtr<ID3D11Texture2D> t; if (W && H && SUCCEEDED(A.dev->CreateTexture2D(&d, &sd, &t))) A.dev->CreateShaderResourceView(t.Get(), nullptr, &srv); }
  customThumbs[f] = srv; return srv.Get(); }
ID3D11ShaderResourceView* previewSrv(int& W, int& H);
void blitTo(ID3D11ShaderResourceView* src, RtTex& r);
bool savePngRGBA(const std::wstring& path, const std::vector<uint8_t>& rgba, int W, int H);
/** «Миниатюра → Из текущего кадра» (snapClip 1.0.x): кадр выбранного клипа 160×90 — его картинка в сетке. */
void thumbFromFrame() { if (A.selL < 0 || A.selL >= (int)A.layers.size() || A.selC < 0) return; Clip& K = A.layers[size_t(A.selL)].cell(A.selC); if (K.empty()) return;
  int W = 0, H = 0; ID3D11ShaderResourceView* src = previewSrv(W, H); if (!src) { A.status = "Миниатюра: кадра нет"; return; }
  static RtTex rt; if (!makeRt(rt, 160, 90)) return; blitTo(src, rt); std::vector<uint8_t> px; if (!A.comp.readback(rt.t.Get(), px)) return;
  const std::wstring dir = dataDir() + L"thumbs\\"; CreateDirectoryW(dir.c_str(), nullptr); wchar_t nm[64]; swprintf(nm, 64, L"%llx.png", (unsigned long long)std::chrono::steady_clock::now().time_since_epoch().count());
  if (savePngRGBA(dir + nm, px, 160, 90)) { K.thumbF = u8(dir + nm); customThumbs.erase(K.thumbF); A.status = "Миниатюра — из текущего кадра"; } }
void blitTo(ID3D11ShaderResourceView* src, RtTex& r) {
  if (!src || !OUTS.ok || !r.rtv) return; ID3D11DeviceContext* c = A.ctx.Get(); ID3D11RenderTargetView* rt = r.rtv.Get(); const float k[4] = {0, 0, 0, 1};
  c->OMSetRenderTargets(1, &rt, nullptr); c->ClearRenderTargetView(rt, k); D3D11_VIEWPORT vp = {0, 0, float(r.w), float(r.h), 0, 1}; c->RSSetViewports(1, &vp);
  c->IASetInputLayout(nullptr); c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); c->VSSetShader(OUTS.vs.Get(), nullptr, 0); c->PSSetShader(OUTS.ps.Get(), nullptr, 0);
  c->PSSetShaderResources(0, 1, &src); ID3D11SamplerState* ss = OUTS.smp.Get(); c->PSSetSamplers(0, 1, &ss); c->OMSetBlendState(nullptr, nullptr, 0xffffffff); c->RSSetState(nullptr); c->Draw(3, 0);
  ID3D11ShaderResourceView* nul = nullptr; c->PSSetShaderResources(0, 1, &nul);
}
std::map<std::string, RtTex> genThumbs; int thumbBudgetFrame = -1, thumbBudget = 0;
ID3D11ShaderResourceView* cgThumbSrv(const Clip& K) {
  if (K.cgen < 0 || !A.cgrOk) return nullptr; const cg::GDef& G = cg::kG[K.cgen];
  PVals gv = K.gv; if ((int)gv.size() != G.np * 4) gv = defVals(G.par, G.np); std::vector<std::string> gt = K.gtx; if ((int)gt.size() != G.np) gt = cg::defText(K.cgen);
  std::string key = "cg" + std::to_string(K.cgen) + "|"; char b[24]; for (float v : gv) { snprintf(b, sizeof b, "%g,", v); key += b; } for (auto& t : gt) key += t + "\x1f";
  if (K.cgen == cg::TIMER) key += std::to_string(int(time(nullptr)));
  auto it = genThumbs.find(key); if (it != genThumbs.end()) return it->second.srv.Get();
  const int fr = ImGui::GetFrameCount(); if (thumbBudgetFrame != fr) { thumbBudgetFrame = fr; thumbBudget = 2; } if (thumbBudget-- <= 0) return nullptr;
  int ow, oh; ID3D11ShaderResourceView* src = A.cgr.draw(K.cgen, gv, gt, 1.0, A.cmp.W, A.cmp.H, ow, oh, "thumb"); if (!src) return nullptr;
  RtTex& r = genThumbs[key]; if (!makeRt(r, 320, 180)) return nullptr; blitTo(src, r); return r.srv.Get();
}
ID3D11ShaderResourceView* genThumbSrv(const Clip& K) {
  if (K.cgen >= 0) return cgThumbSrv(K);
  if (K.gen < 0 || K.gen >= m2::kGenN || !A.fxOk) return nullptr;
  std::string key = std::to_string(K.gen) + "|"; char b[24]; for (float v : K.gv) { snprintf(b, sizeof b, "%g,", v); key += b; }
  auto it = genThumbs.find(key); if (it != genThumbs.end()) return it->second.srv.Get();
  const int fr = ImGui::GetFrameCount(); if (thumbBudgetFrame != fr) { thumbBudgetFrame = fr; thumbBudget = 2; } if (thumbBudget-- <= 0) return nullptr;
  PVals gv = K.gv; if ((int)gv.size() != m2::kGen[K.gen].np * 4) gv = defVals(m2::kGen[K.gen].par, m2::kGen[K.gen].np);
  float P[8], C0[4], C1[4]; genUni(K.gen, gv, P, C0, C1);
  ID3D11ShaderResourceView* src = A.fx.gen(m2::kGen[K.gen].n, P, C0, C1, 1.5, A.cmp.W, A.cmp.H); if (!src) return nullptr;
  RtTex& r = genThumbs[key]; if (!makeRt(r, 320, 180)) return nullptr; blitTo(src, r); return r.srv.Get();
}
RtTex previewRt;
/** Кадр выбранного клипа для монитора превью: играет — живой кадр движка; генератор — рисуется сейчас; иначе — миниатюра. */
ID3D11ShaderResourceView* previewSrv(int& W, int& H) {
  if (A.selL < 0 || A.selL >= (int)A.layers.size() || A.selC < 0) return nullptr;
  if (A.pvHas) if (auto s = A.comp.capSrv(62)) { W = A.cmp.W; H = A.cmp.H; return s; }  // кадр движка: клип со всеми настройками, полное качество
  Layer& L = A.layers[A.selL]; Clip& K = L.cell(A.selC); if (K.empty()) return nullptr;
  if (K.cgen >= 0 && A.cgrOk) { const cg::GDef& G = cg::kG[K.cgen]; PVals gv = K.gv; if ((int)gv.size() != G.np * 4) gv = defVals(G.par, G.np); std::vector<std::string> gt = K.gtx; if ((int)gt.size() != G.np) gt = cg::defText(K.cgen);
    int ow, oh; if (auto s = A.cgr.draw(K.cgen, gv, gt, ImGui::GetTime(), A.cmp.W, A.cmp.H, ow, oh, "preview")) { W = ow; H = oh; return s; } }
  if (K.gen >= 0 && A.fxOk) { PVals gv = K.gv; if ((int)gv.size() != m2::kGen[K.gen].np * 4) gv = defVals(m2::kGen[K.gen].par, m2::kGen[K.gen].np);
    float P[8], C0[4], C1[4]; genUni(K.gen, gv, P, C0, C1); ID3D11ShaderResourceView* src = A.fx.gen(m2::kGen[K.gen].n, P, C0, C1, ImGui::GetTime(), A.cmp.W, A.cmp.H);
    if (src && makeRt(previewRt, std::min(A.cmp.W, 1280), std::max(1, std::min(A.cmp.W, 1280) * A.cmp.H / A.cmp.W))) { blitTo(src, previewRt); W = A.cmp.W; H = A.cmp.H; return previewRt.srv.Get(); } }
  if (L.isLive(A.selC) && L.curId) { auto it = A.cl.find(L.curId); if (it != A.cl.end() && it->second.has) { W = it->second.color.w > 0 ? it->second.color.w : A.cmp.W; H = it->second.color.h > 0 ? it->second.color.h : A.cmp.H; return it->second.color.srv.Get(); } }
  if (K.media >= 0) if (auto m = A.byId(K.media)) if (auto t = A.thumbTex(*m)) { W = TW; H = TH; return t; }
  return nullptr;
}
/** Живой кадр слоя (столбец превью в сетке). */
ID3D11ShaderResourceView* liveSrv(Layer& L) {
  if (L.active < 0) return nullptr; Clip& K = L.live();
  if (K.gen >= 0 || K.cgen >= 0) return genThumbSrv(K);
  if (L.curId) { auto it = A.cl.find(L.curId); if (it != A.cl.end() && it->second.has) return it->second.color.srv.Get(); }
  return nullptr;
}
#include "transcode.hpp"
#include "props.hpp"
// ───────── ярлыки: клавиатура, MIDI, OSC (как в 1.0.x и Resolume) ─────────
void saveSettings();
const char* kBindIn[] = {"Клавиша", "MIDI нота", "MIDI контроллер", "OSC", "DMX"};
std::vector<std::array<int, 512>> dmxLearn0;  // снимок каналов при выборе цели (назначение DMX — какой канал сдвинули)
const char* dashNm(int k);
std::string bindInName(const Bind& b) { if (b.in == 5) return std::string("Панель · ") + dashNm(b.code); if (b.in == 4) return "DMX вход " + std::to_string(b.ch + 1) + " · канал " + std::to_string(b.code); if (b.in == 0) return ImGui::GetKeyName(ImGuiKey(b.code)); if (b.in == 1) return "нота " + std::to_string(b.code) + " · к" + std::to_string(b.ch + 1); if (b.in == 2) return "CC " + std::to_string(b.code) + " · к" + std::to_string(b.ch + 1); return b.osc; }
std::string bindTgName(const Bind& b) {
  switch (b.tg) { case 0: return "клип: " + (b.li < (int)A.layers.size() ? A.layers[size_t(b.li)].name : "?") + " · колонка " + std::to_string(b.col + 1); case 1: return "колонка " + std::to_string(b.col + 1);
    case 2: { const size_t p = b.key.find('|'); return "параметр: " + (p == std::string::npos ? b.key : b.key.substr(p + 1)) + " (" + b.key.substr(0, p) + ")"; }
    case 3: return "очистить слой " + std::to_string(b.li + 1); case 4: return "затемнение"; case 5: return "выход на экран"; case 6: return "следующая колонка"; case 7: return "предыдущая колонка"; default: return "остановить всё"; } }
void dmxSnap() { dmxLearn0.assign(DMXI.size(), {}); for (int i = 0; i < (int)DMXI.size(); i++) for (int c = 0; c < 512; c++) dmxLearn0[size_t(i)][size_t(c)] = dmxVal(i, c + 1); }
int gDupBind = -1;  // «Дублировать ярлык»: копия ждёт, на что ещё её поставить (следующий щелчок)
bool dupTake(int tg, int li, int c, const std::string& key, float mn, float mx) { if (gDupBind < 0 || gDupBind >= (int)BINDS.size()) { gDupBind = -1; return false; }
  Bind& b = BINDS[size_t(gDupBind)]; b.tg = tg; b.li = li; b.col = c; b.key = key; if (tg == 2) { b.mn = mn; b.mx = mx; } gDupBind = -1; saveSettings(); A.status = "Ярлык продублирован: " + bindInName(b) + " → ещё и " + bindTgName(b); return true; }
void ui_learnParam(const std::string& key, float mn, float mx) { if (gDupBind >= 0 && key.rfind("-|", 0) != 0) { dupTake(2, 0, 0, key, mn, mx); return; } if (key.rfind("-|", 0) == 0) { A.status = "Ярлык: у этого параметра нет владельца — выберите клип, слой или композицию"; return; } learnT = Bind(); learnT.tg = 2; learnT.key = key; learnT.mn = mn; learnT.mx = mx; learnHas = true; pp::learnKey = key; dmxSnap();
  A.status = std::string("Назначение: теперь ") + (learnMode == 1 ? "нажми клавишу" : learnMode == 2 ? "двинь фейдер или нажми кнопку на пульте" : "пришли OSC-сообщение"); }
void learnPick(int tg, int li, int c) { if (dupTake(tg, li, c, "", 0, 1)) return; learnT = Bind(); learnT.tg = tg; learnT.li = li; learnT.col = c; learnHas = true; pp::learnKey.clear();
  A.status = std::string("Назначение: теперь ") + (learnMode == 1 ? "нажми клавишу" : learnMode == 2 ? "нажми ноту или двинь фейдер на пульте" : learnMode == 4 ? "сдвинь фейдер на DMX-пульте" : "пришли OSC-сообщение"); dmxSnap(); }
bool learnSel(int tg, int li, int c) { return learnHas && learnT.tg == tg && learnT.li == li && learnT.col == c; }
/** Подпись ярлыка на элементе (как Resolume): только ярлыки текущего режима — клавиши, MIDI, OSC или DMX. */
const char* bindLabel(int tg, int li, int c) { static std::string s; for (auto& b : BINDS) { const bool inOk = !learnMode || (learnMode == 1 && b.in == 0) || (learnMode == 2 && (b.in == 1 || b.in == 2)) || (learnMode == 3 && b.in == 3) || (learnMode == 4 && b.in >= 4);
    if (inOk && b.tg == tg && (tg != 0 && tg != 3 ? true : b.li == li) && (tg == 3 || b.col == c)) { s = b.in == 4 ? "DMX " + std::to_string(b.ch + 1) + "/" + std::to_string(b.code) : bindInName(b); return s.c_str(); } } return nullptr; }
void learnBind(Bind in) { if (!learnHas) return; Bind b = learnT; b.in = in.in; b.code = in.code; b.ch = in.ch; b.osc = in.osc;
  BINDS.erase(std::remove_if(BINDS.begin(), BINDS.end(), [&](const Bind& x) { return x.in == b.in && x.code == b.code && x.ch == b.ch && x.osc == b.osc; }), BINDS.end());
  BINDS.push_back(b); learnHas = false; pp::learnKey.clear(); A.status = "Ярлык: " + bindInName(b) + " → " + bindTgName(b); saveSettings(); }
float* bindParam(const Bind& b) { const size_t p = b.key.find('|'); if (p == std::string::npos) return nullptr; const std::string who = b.key.substr(0, p), l = b.key.substr(p + 1);
  if (who[0] == 'f') { const size_t h = who.find('#'); if (h == std::string::npos) return nullptr; const std::string own = who.substr(1, h - 1), fid = who.substr(h + 1);  // параметр эффекта: чей (s, l3, c3,5) и id эффекта
    std::vector<FxInst>* ch = nullptr; if (own == "s") ch = &A.cmp.fx; else if (own[0] == 'l') { const int li = atoi(own.c_str() + 1); if (li >= 0 && li < (int)A.layers.size()) ch = &A.layers[size_t(li)].fx; }
    else if (own[0] == 'c') { int li = 0, c = 0; sscanf(own.c_str() + 1, "%d,%d", &li, &c); if (li >= 0 && li < (int)A.layers.size() && c >= 0 && c < COLS) ch = &A.layers[size_t(li)].cell(c).fx; }
    if (!ch) return nullptr; for (auto& f : *ch) if (f.id == fid) { if (l == "Сила") return &f.mix; const m2::FxDef& D = m2::kFx[f.def]; if ((int)f.v.size() != D.np * 4) return nullptr; for (int k = 0; k < D.np; k++) if (l == D.par[k].l) return &f.v[size_t(k) * 4]; } return nullptr; }
  if (who == "s") return compField(A.cmp, l); if (who[0] == 'l') { const int li = atoi(who.c_str() + 1); return li >= 0 && li < (int)A.layers.size() ? layerField(A.layers[size_t(li)], l) : nullptr; }
  if (who[0] == 'c') { int li = 0, c = 0; sscanf(who.c_str() + 1, "%d,%d", &li, &c); if (li < 0 || li >= (int)A.layers.size() || c < 0 || c >= COLS) return nullptr; return clipField(A.layers[size_t(li)].cell(c), l); } return nullptr; }
void bindFire(Bind& b, float v, bool press, bool release = false);
// ───────── «Панель (Dashboard)»: ручки композиции — ещё один вход ярлыков (in = 5, code = ручка), значение за ручкой ─────────
const char* dashNm(int k) { static std::string t[8]; t[k] = A.cmp.dashN[k].empty() ? "Ручка " + std::to_string(k + 1) : A.cmp.dashN[k]; return t[k].c_str(); }
int dashLinks(int k) { int n = 0; for (auto& b : BINDS) n += b.in == 5 && b.code == k; return n; }
std::string dashList(int k) { std::string s; for (auto& b : BINDS) if (b.in == 5 && b.code == k) { const size_t p = b.key.find('|'); const std::string who = p == std::string::npos ? "" : b.key.substr(0, p), l = p == std::string::npos ? b.key : b.key.substr(p + 1);
    std::string ow = who == "s" ? "композиция" : who.size() > 1 && who[0] == 'l' ? "слой " + std::to_string(atoi(who.c_str() + 1) + 1) : who.size() > 1 && who[0] == 'c' ? "клип" : who.size() > 1 && who[0] == 'f' ? "эффект" : who;
    s += (s.empty() ? "" : "\n") + l + " — " + ow; } return s; }
void dashUnlink(int k) { BINDS.erase(std::remove_if(BINDS.begin(), BINDS.end(), [&](const Bind& b) { return b.in == 5 && b.code == k; }), BINDS.end()); }
void dashLinkFn(int k, const std::string& key, const char* label, float mn, float mx) {
  for (auto& b : BINDS) if (b.in == 5 && b.code == k && b.key == key) { A.status = std::string("«") + label + "» уже на ручке «" + dashNm(k) + "»"; return; }
  Bind b; b.in = 5; b.code = k; b.tg = 2; b.key = key; b.mn = mn; b.mx = mx;
  if (float* f = bindParam(b)) { if (mx - mn > 4000) { b.mn = std::max(mn, *f - 960); b.mx = std::min(mx, *f + 960); } A.cmp.dash[k] = std::max(0.f, std::min(1.f, (*f - b.mn) / std::max(1e-6f, b.mx - b.mn))); }  // ручка встаёт туда, где сейчас параметр
  b.last = -1; BINDS.push_back(b); A.status = std::string("«") + label + "» привязан к ручке «" + dashNm(k) + "» панели композиции"; }
/** Каждый кадр: ручка сдвинулась — параметры за ней. */
std::string dashBindsSave() { std::ostringstream o; for (auto& b : BINDS) if (b.in == 5) o << "dbind|" << b.code << " " << b.mn << " " << b.mx << "|" << b.key << "\n"; return o.str(); }
void dashBindsLoad(const std::vector<std::string>& lines) { BINDS.erase(std::remove_if(BINDS.begin(), BINDS.end(), [](const Bind& b) { return b.in == 5; }), BINDS.end());
  for (auto& ln : lines) { const size_t p1 = ln.find('|'), p2 = p1 == std::string::npos ? p1 : ln.find('|', p1 + 1); if (p2 == std::string::npos) continue; Bind b; b.in = 5; b.tg = 2;
    sscanf(ln.c_str() + p1 + 1, "%d %f %f", &b.code, &b.mn, &b.mx); b.key = ln.substr(p2 + 1); b.last = -1; if (b.code >= 0 && b.code < 8) BINDS.push_back(b); } }
void dashTick() { for (auto& b : BINDS) if (b.in == 5 && b.code >= 0 && b.code < 8) { const int v = int(A.cmp.dash[b.code] * 100000); if (v == b.last) continue; b.last = v; bindFire(b, A.cmp.dash[b.code], false, false); } }
/** Срабатывание: v — 0..1 (фейдер), press — нажатие (клавиша, нота, кнопка). */
/** Срабатывание (как в Resolume): v — 0..1, press — нажатие, release — отпускание. Инверсия переворачивает вход; режимы — переключатель, пианино, значение, кнопка. */
void bindFire(Bind& b, float v, bool press, bool release) {
  struct Off { Off(bool on) { A.startOff = on ? prefCso / 1000.0 : 0; } ~Off() { A.startOff = 0; } } off(b.in != 0);
  if (b.inv) { v = 1 - v; std::swap(press, release); }
  const bool btn = b.in == 0 || b.in == 1 || (b.in == 2 && b.mode == 1);  // кнопочный вход
  if (b.tg == 2) { float* f = bindParam(b); if (!f) return;
    if (!btn && b.mode != 2) { *f = b.mn + (b.mx - b.mn) * std::max(0.f, std::min(1.f, v)); return; }  // фейдер, OSC, DMX — значение за входом
    if (b.mode == 2) { if (press) *f = b.val; return; }  // значение
    if (b.mode == 1 && b.in == 1) { if (press) *f = b.mx; else if (release) *f = b.mn; return; }  // пианино
    if (press) *f = std::fabs(*f - b.mx) < 1e-4f ? b.mn : b.mx; return; }  // переключатель
  if (b.mode == 1 && b.in == 1 && release && b.tg == 0 && b.li < (int)A.layers.size() && A.layers[size_t(b.li)].isLive(b.col)) { A.stopLayer(b.li); return; }  // пианино: отпустил — слой гаснет
  if (!press) return;
  switch (b.tg) { case 0: if (b.li < (int)A.layers.size()) A.triggerQ(b.li, b.col); break; case 1: A.triggerColumnQ(b.col); break;
    case 3: if (b.li < (int)A.layers.size()) A.stopLayer(b.li); break; case 4: A.blackout = !A.blackout; break; case 5: toggleOutput(); break;
    case 6: A.triggerColumn(A.curCol < 0 ? 0 : (A.curCol + 1) % COLS); break; case 7: A.triggerColumn(A.curCol < 0 ? 0 : (A.curCol + COLS - 1) % COLS); break;
    default: for (int i = 0; i < (int)A.layers.size(); i++) A.stopLayer(i); }
}
/** Встроенные адреса как у Resolume (слои с 1 снизу, колонки и клипы с 1). */
bool oscBuiltin(const tcx::OscMsg& m) {
  struct Off { Off() { A.startOff = prefCso / 1000.0; } ~Off() { A.startOff = 0; } } off;
  const float v = m.f.empty() ? 1.f : m.f[0]; int n = 0, k = 0; const int nl = (int)A.layers.size(); auto L = [&](int N) { return nl - N; };
  if (sscanf(m.addr.c_str(), "/composition/columns/%d/connect", &n) == 1 && m.addr.find("/connect") != std::string::npos) { if (v > 0.5f && n >= 1 && n <= COLS) A.triggerColumn(n - 1); return true; }
  if (sscanf(m.addr.c_str(), "/composition/layers/%d/clips/%d/connect", &n, &k) == 2) { const int li = L(n); if (v > 0.5f && li >= 0 && li < nl && k >= 1 && k <= COLS) { const int sl = A.selL, sc = A.selC; A.trigger(li, k - 1); A.selL = sl; A.selC = sc; } return true; }
  if (sscanf(m.addr.c_str(), "/composition/layers/%d/", &n) == 1) { const int li = L(n); if (li < 0 || li >= nl) return true; Layer& LL = A.layers[size_t(li)];
    if (m.addr.find("/clear") != std::string::npos) { if (v > 0.5f) A.stopLayer(li); } else if (m.addr.find("/video/opacity") != std::string::npos) LL.op = std::max(0.f, std::min(1.f, v)); else if (m.addr.find("/master") != std::string::npos) LL.mst = std::max(0.f, std::min(1.f, v));
    else if (m.addr.find("/audio/volume") != std::string::npos) LL.vol = std::max(0.f, std::min(1.f, v)); else if (m.addr.find("/bypassed") != std::string::npos) LL.bypass = v > 0.5f; else if (m.addr.find("/solo") != std::string::npos) LL.solo = v > 0.5f; else return false; return true; }
  if (m.addr == "/composition/master") { A.cmp.master = std::max(0.f, std::min(1.f, v)); return true; } if (m.addr == "/composition/video/opacity") { A.cmp.op = std::max(0.f, std::min(1.f, v)); return true; }
  if (m.addr == "/composition/crossfader/phase") { A.cmp.xpos = std::max(0.f, std::min(1.f, (v + 1) / 2)); return true; } if (m.addr == "/composition/disconnectall") { for (int i = 0; i < nl; i++) A.stopLayer(i); return true; }
  if (m.addr == "/composition/tempocontroller/tempo") { A.cmp.bpm = v > 2 ? v : 20 + v * 480; return true; } return false;
}
uint32_t learnColorG() { return learnMode == 1 ? 0x2f86d6 : learnMode == 2 ? 0x2fb38f : learnMode == 3 ? 0xb5506c : 0xe8c84a; }  // как Resolume: клавиатура — синий, MIDI — зелёный, OSC — бордовый; DMX — жёлтый
void shortcutsTick() {
  dashTick();
  // OSC: вход по порту; MIDI: все входы (лениво — когда есть MIDI-ярлыки, назначение или MTC)
  if (oscOn && !OSCRX.on() && OSCRX.port != oscPort) { if (!OSCRX.start(oscPort)) { static double t = 0; if (tcx::nowS() - t > 5) { t = tcx::nowS(); A.status = "OSC: " + OSCRX.err; } OSCRX.port = oscPort; } } else if (!oscOn && OSCRX.on()) OSCRX.stop();
  bool needMidi = learnMode == 2 || TCS.src == 2; for (auto& b : BINDS) needMidi |= b.in == 1 || b.in == 2;
  if (needMidi && tcx::nowS() - midiScanT > 3) { midiScanT = tcx::nowS(); midiOpenAll(); midiMtc(TCS.src == 2, TCS.mtcDev); }
  for (auto& m : MIDIS) for (auto& e : m->take()) { const int ty = e.st & 0xF0, ch = e.st & 15; const bool on = ty == 0x90 && e.d2 > 0;
    if (learnMode == 2 && learnHas) { if (on || ty == 0xB0) { Bind b; b.in = ty == 0xB0 ? 2 : 1; b.code = e.d1; b.ch = ch; learnBind(b); } continue; }
    for (auto& b : BINDS) { if (b.ch != ch || b.code != e.d1) continue; if (b.in == 1 && (ty == 0x90 || ty == 0x80)) bindFire(b, on ? 1.f : 0.f, on, !on);
      else if (b.in == 2 && ty == 0xB0) { const bool p = e.d2 >= 64 && b.last < 64, r = e.d2 < 64 && b.last >= 64; bindFire(b, e.d2 / 127.f, p, r); b.last = e.d2; } } }
  for (auto& m : OSCRX.take()) { oscLog.insert(oscLog.begin(), m.addr + (m.f.empty() ? "" : " " + std::to_string(m.f[0]))); if (oscLog.size() > 14) oscLog.pop_back();
    if (learnMode == 3 && learnHas) { Bind b; b.in = 3; b.osc = m.addr; learnBind(b); continue; }
    bool hit = false; for (auto& b : BINDS) if (b.in == 3 && b.osc == m.addr) { const float v = m.f.empty() ? 1.f : m.f[0]; const bool p = v > 0.5f && !b.held, r = v <= 0.5f && b.held; b.held = v > 0.5f; bindFire(b, v, p || (m.f.empty()), r); hit = true; }
    if (!hit) oscBuiltin(m); }
  // DMX: назначение — канал, который сдвинули больше чем на 10 %; ярлыки — ползунок за каналом, кнопка — переход через 50 %
  if (learnMode == 4 && learnHas && dmxLearn0.size() == DMXI.size()) { for (int i = 0; i < (int)DMXI.size() && learnHas; i++) for (int c = 0; c < 512; c++) { const int v = dmxVal(i, c + 1), v0 = dmxLearn0[size_t(i)][size_t(c)];
        if (v >= 0 && std::abs(v - std::max(0, v0)) > 25) { Bind b; b.in = 4; b.ch = i; b.code = c + 1; learnBind(b); break; } } }
  else for (auto& b : BINDS) if (b.in == 4) { int v = dmxVal(b.ch, b.code); if (v < 0) continue; if (b.b16) { const int lo = dmxVal(b.ch, b.code + 1); v = v * 256 + std::max(0, lo); } if (v == b.last) continue; const int half = b.b16 ? 32768 : 128; const float mxv = b.b16 ? 65535.f : 255.f;
    const bool p = v >= half && b.last < half && b.last >= 0, r = v < half && b.last >= half; if (b.last >= 0 || b.tg == 2) bindFire(b, v / mxv, p, r); b.last = v; }  // 16 бит — канал и следующий
  if (!ImGui::GetIO().WantTextInput) {
    if (learnMode == 1 && learnHas) { for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; k++) { if (k >= ImGuiKey_MouseLeft && k <= ImGuiKey_MouseWheelY) continue; if (k == ImGuiKey_Escape || (k >= ImGuiKey_ReservedForModCtrl && k <= ImGuiKey_ReservedForModSuper)) continue;
        if (ImGui::IsKeyPressed(ImGuiKey(k), false)) { Bind b; b.in = 0; b.code = k; learnBind(b); break; } } }
    else if (!learnMode && !ImGui::GetIO().KeyCtrl) for (auto& b : BINDS) if (b.in == 0 && ImGui::IsKeyPressed(ImGuiKey(b.code), false)) bindFire(b, 1, true);
  }
  if (learnMode && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) { learnMode = 0; learnHas = false; pp::learnOn = false; pp::learnKey.clear(); A.status = "Назначение ярлыков выключено"; }
  pp::learnOn = learnMode != 0; pp::learnRClick = learnMode >= 3; pp::learnCol = learnColorG();
}
bool bindKeyUsed(ImGuiKey k) { for (auto& b : BINDS) if (b.in == 0 && b.code == k) return true; return false; }
#include "updater.hpp"
#include "ui_frame.hpp"
namespace ui { std::wstring pickFolder(); }
namespace ui { void compItems(const std::string& nm); }
#include "panels.hpp"

// ───────── «Расширенный выход» — как в 1.0.x: весь экран, слева дерево экранов, в центре поле (вход / выход), справа свойства ─────────
#include "resxml.hpp"
#include "dmxout.hpp"
// ───────── окно «DMX-экран»: светильник, расстановка, адрес — и сразу в пресет (формат Resolume) ─────────
namespace ao { extern int selT; }
int gSelD = 0, gSelF = 0; std::vector<std::string> gUtDmxKeep;  // «Расширенный выход»: выбранный DMX-экран (selT 3) и светильник (selT 4)
DmxGen gDG; int gDGi = -1; bool gDGopen = false;
void dmxDlgOpen(int i) { gDGi = i; if (i >= 0 && i < (int)DMXO.size()) gDG = dmxGenFrom(DMXO[size_t(i)]); else { gDG = DmxGen(); snprintf(gDG.name, sizeof gDG.name, "Lumiverse %d", (int)gResDmx.size() + 1); gDG.area[2] = float(A.cmp.W); gDG.area[3] = float(A.cmp.H); } gDGopen = true; }
void dmxDialog() {
  if (gDGopen) { ImGui::OpenPopup("##dmxdlg"); gDGopen = false; }
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(.5f, .5f));
  if (!sk::dlgBegin("##dmxdlg", gDGi >= 0 ? "Изменить DMX-экран" : "Новый DMX-экран", "Светильники берут цвет из композиции и уходят по Art-Net — как Lumiverse в Resolume", 580)) return;
  DmxGen& g = gDG; const float L = 190; auto row = [&](const char* t) { ImGui::AlignTextToFramePadding(); ImGui::TextDisabled("%s", t); ImGui::SameLine(L); ImGui::SetNextItemWidth(-1); };
  auto hd = [](const char* t) { ImGui::Dummy(ImVec2(0, 2)); ImGui::PushFont(sk::F.f12b, sk::F.f12b->LegacySize); ImGui::TextColored(sk::V(0x6aaeff), "%s", t); ImGui::PopFont(); };
  hd("ЭКРАН И АДРЕС"); row("Название"); ImGui::InputText("##nm", g.name, sizeof g.name);
  row("Узел (IP)"); ImGui::InputTextWithHint("##ip", "2.0.0.3 — пусто: не отправлять", g.ip, sizeof g.ip);
  row("Net · Subnet · Universe"); { int a[3] = {g.net, g.sub, g.uni}; if (ImGui::InputInt3("##adr", a)) { g.net = std::max(0, std::min(127, a[0])); g.sub = std::max(0, std::min(15, a[1])); g.uni = std::max(0, std::min(15, a[2])); } }
  hd("СВЕТИЛЬНИК"); row("Пикселей (ш × в)"); { int a[2] = {g.pw, g.ph}; if (ImGui::InputInt2("##px", a)) { g.pw = std::max(1, std::min(1024, a[0])); g.ph = std::max(1, std::min(1024, a[1])); } }
  row("Цвет"); ImGui::Combo("##fmt", &g.fmt, kDmxFmt, 5);
  row("Первый пиксель"); { const char* sx[] = {"слева сверху", "справа сверху", "слева снизу", "справа снизу"}; int v = g.startX + 2 * g.startY; if (ImGui::Combo("##st", &v, sx, 4)) { g.startX = v & 1; g.startY = v >> 1; } }
  row("Порядок"); { const char* od[] = {"по строкам", "по столбцам", "по строкам, змейкой", "по столбцам, змейкой"}; int v = g.vert + 2 * g.snake; if (ImGui::Combo("##od", &v, od, 4)) { g.vert = v & 1; g.snake = v >> 1; } }
  row("Гамма"); ImGui::SliderFloat("##gm", &g.gamma, 1, 4, "%.1f"); if (ImGui::IsItemClicked(1)) g.gamma = 2.5f;
  hd("РАССТАНОВКА"); row("Светильников"); ImGui::InputInt("##cnt", &g.count); g.count = std::max(1, std::min(4096, g.count));
  row("Как стоят"); { const char* ar[] = {"полосы слева направо", "ряды сверху вниз"}; ImGui::Combo("##ar", &g.arr, ar, 2); }
  row("Область композиции"); { float a[4] = {g.area[0], g.area[1], g.area[2], g.area[3]}; ImGui::SetNextItemWidth(-110); if (ImGui::InputFloat4("##ar4", a, "%.0f")) for (int i = 0; i < 4; i++) g.area[i] = i >= 2 ? std::max(1.f, a[i]) : a[i];
    ImGui::SameLine(); if (sk::dlgButton("вся", false, 100)) { g.area[0] = g.area[1] = 0; g.area[2] = float(A.cmp.W); g.area[3] = float(A.cmp.H); } }
  row("Каналы"); ImGui::Checkbox("светильник не рвётся через границу вселенной", &g.noSplit);
  row("Частота, к/с"); { float f = float(g.fps); if (ImGui::SliderFloat("##fps", &f, 10, 60, "%.0f")) g.fps = f; if (ImGui::IsItemClicked(1)) g.fps = 30; }
  { const auto st = dmxStarts(g); const int cpp = (int)strlen(kDmxFmt[g.fmt]), len = g.pw * g.ph * cpp, last = st.empty() ? 0 : st.back() + len - 1, nu = (last + 511) / 512; const int base = g.net * 256 + g.sub * 16 + g.uni;
    char b[200]; snprintf(b, sizeof b, "%d светильников по %d каналов · вселенных %d (%d…%d) · клетка %.1f × %.1f px", g.count, len, nu, base, base + nu - 1, (g.arr == 0 ? g.area[2] / g.count : g.area[2]) / g.pw, (g.arr == 0 ? g.area[3] : g.area[3] / g.count) / g.ph);
    ImGui::Dummy(ImVec2(0, 2)); ImGui::PushTextWrapPos(0); ImGui::TextColored(sk::V(0xc7cfdc), "%s", b); ImGui::PopTextWrapPos(); }
  sk::dlgRight(110 + 150 + 10); if (sk::dlgButton("Отмена", false, 110) || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup(); ImGui::SameLine();
  if (sk::dlgButton(gDGi >= 0 ? "Сохранить" : "Создать", true, 150)) { const int x = 0;
    (void)x; { DmxScr D = dmxFromGen(g, gDGi >= 0 && gDGi < (int)DMXO.size() ? DMXO[size_t(gDGi)].lum : (int)DMXO.size()); if (gDGi >= 0 && gDGi < (int)DMXO.size()) { D.on = DMXO[size_t(gDGi)].on; DMXO[size_t(gDGi)] = D; } else { DMXO.push_back(D); gSelD = (int)DMXO.size() - 1; ao::selT = 3; } dmxTouch(DMXO.back()); dmxFlush(); } A.status = std::string("DMX-экран «") + g.name + "»: светильников " + std::to_string(g.count) + " — сохраните пресет выхода, чтобы он остался"; ImGui::CloseCurrentPopup(); }
  sk::dlgEnd(); }
namespace ao {
int tab = 0, selT = 0 /*0 экран, 1 слайс, 2 маска, 3 DMX-экран, 4 DMX-светильник*/, selM = -1; float zoom = 0 /*0 — вписать*/; ImVec2 pan(0, 0); bool hand = false, grid = false; std::vector<Screen> undo0; bool opened = false;
using namespace sk;
inline float io_wheel() { return ImGui::GetIO().MouseWheel; }
// контекстные меню (как Resolume): общий id, чтобы открывать из любого места окна
enum Ctx { CX_NONE, CX_SCR, CX_SL, CX_MK, CX_FIELD }; int ctx = CX_NONE, ctxS = 0, ctxI = 0; ImVec2 ctxAt(0, 0) /*точка поля, где щёлкнули (пиксели холста)*/;
int ctxForce = -1;  // снимки: открыть меню этого вида
void openCtx(int t, int si, int i) { ctx = t; ctxS = si; ctxI = i; ImGui::OpenPopupEx(ImHashStr("##aoctx")); }
int renS = -1, renI = -1, renT = 0; char renBuf[96] = {};  // переименование в списке двойным щелчком
std::string preset;  // имя открытого пресета ("" — без пресета)
std::wstring presetDir() { const std::wstring d = dataDir() + L"Пресеты выхода\\"; CreateDirectoryW(d.c_str(), nullptr); return d; }
bool presetRes = false;  // открытый пресет — из папки Resolume (сохраняется туда же)
std::wstring presetPath(const std::string& n, const wchar_t* ext) { return (presetRes ? resPresetDir() : presetDir()) + wd(n) + ext; }
std::vector<std::string> listXml(const std::wstring& dir, bool withTxt) { std::vector<std::string> v; if (dir.empty()) return v;
  for (const wchar_t* ext : {L"*.xml", L"*.txt"}) { if (!withTxt && ext[2] == L't') continue; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dir + ext).c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) { do { std::wstring n = fd.cFileName; n.resize(n.size() - 4); const std::string u = u8(n); if (std::find(v.begin(), v.end(), u) == v.end()) v.push_back(u); } while (FindNextFileW(h, &fd)); FindClose(h); } }
  std::sort(v.begin(), v.end()); return v; }
std::vector<std::string> presetList() { return listXml(presetDir(), true); }
std::vector<std::string> resPresetList() { const std::wstring d = resPresetDir(); if (d.empty() || GetFileAttributesW(d.c_str()) == INVALID_FILE_ATTRIBUTES) return {}; return listXml(d, false); }
std::string readAll(const std::wstring& p) { std::string s; FILE* f = _wfopen(p.c_str(), L"rb"); if (!f) return s; char b[65536]; size_t k; while ((k = fread(b, 1, sizeof b, f)) > 0) s.append(b, k); fclose(f); return s; }
bool writeAll(const std::wstring& p, const std::string& t) { FILE* f = _wfopen(p.c_str(), L"wb"); if (!f) return false; const bool ok = fwrite(t.data(), 1, t.size(), f) == t.size(); fclose(f); return ok; }
/** Пресет пишется в формате Resolume (Advanced Output .xml): тот же файл открывает и Resolume. */
bool presetSave(const std::string& n) { if (presetRes) CreateDirectoryW(resPresetDir().c_str(), nullptr); if (!writeAll(presetPath(n, L".xml"), resExport(SCR, n))) return false; if (!presetRes) DeleteFileW((presetDir() + wd(n) + L".txt").c_str()); preset = n; return true; }
bool loadXml(const std::wstring& path, std::string& info) { std::vector<Screen> V; if (!resImport(readAll(path), V, info)) return false; if (V.empty()) V.push_back(newScreen(1));
  SCR = V; selS = 0; selSl = 0; scrDirty = true; return true; }
bool presetLoad(const std::string& n, bool fromRes = false) { presetRes = fromRes; std::string info;
  if (GetFileAttributesW(presetPath(n, L".xml").c_str()) != INVALID_FILE_ATTRIBUTES) { if (!loadXml(presetPath(n, L".xml"), info)) { A.status = "Пресет «" + n + "» не открылся: " + info; return false; } preset = n; A.status = "Пресет «" + n + "»: " + info; return true; }
  gResDmx.clear(); const std::string s = readAll(presetPath(n, L".txt")); if (s.empty()) return false;  // старый формат (до 2.0.16)
  std::vector<Screen> V; std::istringstream in(s); std::string line; while (std::getline(in, line)) { if (!line.empty() && line.back() == '\r') line.pop_back(); scrParse(line, V, true); }
  if (V.empty()) return false; SCR = V; selS = 0; selSl = 0; scrDirty = true; preset = n; return true; }
void xmlOpenDlg() { wchar_t buf[MAX_PATH] = {}; OPENFILENAMEW of = {}; of.lStructSize = sizeof of; of.hwndOwner = A.hwnd; of.lpstrFile = buf; of.nMaxFile = MAX_PATH; const std::wstring d = resPresetDir(); if (!d.empty()) of.lpstrInitialDir = d.c_str();
  of.lpstrFilter = L"Пресет выхода Resolume (*.xml)\0*.xml\0Все файлы\0*.*\0"; of.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR; if (!GetOpenFileNameW(&of)) return;
  std::string info; if (loadXml(buf, info)) { std::wstring n = buf; const size_t sl = n.find_last_of(L"\\/"); n = n.substr(sl + 1); if (n.size() > 4) n.resize(n.size() - 4); preset = u8(n); presetRes = false; A.status = "Открыт пресет Resolume: " + info + " · «Сохранить» запишет его в свои пресеты"; }
  else MessageBoxW(A.hwnd, wd("Не получилось открыть: " + info).c_str(), L"Пресет выхода Resolume", MB_OK | MB_ICONWARNING); }
void xmlSaveDlg() { wchar_t buf[MAX_PATH] = {}; const std::wstring nm = wd(preset.empty() ? std::string("Медиасервер 2") : preset) + L".xml"; wcsncpy(buf, nm.c_str(), MAX_PATH - 1);
  OPENFILENAMEW of = {}; of.lStructSize = sizeof of; of.hwndOwner = A.hwnd; of.lpstrFile = buf; of.nMaxFile = MAX_PATH; const std::wstring d = resPresetDir(); if (!d.empty()) { CreateDirectoryW((d.substr(0, d.size() - 17)).c_str(), nullptr); CreateDirectoryW(d.c_str(), nullptr); of.lpstrInitialDir = d.c_str(); }
  of.lpstrFilter = L"Пресет выхода Resolume (*.xml)\0*.xml\0"; of.lpstrDefExt = L"xml"; of.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR; if (!GetSaveFileNameW(&of)) return;
  std::wstring n = buf; const size_t sl = n.find_last_of(L"\\/"); n = n.substr(sl + 1); if (n.size() > 4) n.resize(n.size() - 4);
  A.status = writeAll(buf, resExport(SCR, u8(n))) ? "Сохранено для Resolume: " + u8(buf) : "Не удалось записать файл"; }
/** Действия над слайсом (меню, клавиши). */
void slDup(Screen& T, int i) { Slice c = T.sl[size_t(i)]; c.name = nextSlName(T); c.lock = false; T.sl.insert(T.sl.begin() + i + 1, c); selSl = i + 1; scrDirty = true; }
void slDel(Screen& T, int i) { T.sl.erase(T.sl.begin() + i); selSl = std::max(0, std::min(i, (int)T.sl.size() - 1)); scrDirty = true; }
void mkDup(Screen& T, int i) { T.mk.insert(T.mk.begin() + i + 1, T.mk[size_t(i)]); selM = i + 1; scrDirty = true; }
void mkDel(Screen& T, int i) { T.mk.erase(T.mk.begin() + i); selM = std::min(i, (int)T.mk.size() - 1); if (selM < 0) selT = 0; scrDirty = true; }
Slice newSlice(const Screen& T, float cx, float cy) { Slice l; l.name = nextSlName(T); l.in[2] = A.cmp.W / 2.f; l.in[3] = A.cmp.H / 2.f; l.in[0] = cx; l.in[1] = cy; for (int i = 0; i < 4; i++) l.out[i] = l.in[i]; return l; }
/** Как в Resolume: новый экран — сразу со слайсом на всю композицию; новый слайс — весь вход на весь экран, сразу выбран. */
void addScreen() { { Screen t = newScreen(1); t.name = nextScrName(); SCR.push_back(t); } selS = (int)SCR.size() - 1; selSl = 0; selT = 0; scrDirty = true; }  // как в Resolume: выделен новый экран
void addSlice(int si) { if (si < 0 || si >= (int)SCR.size()) return; Screen& T = SCR[size_t(si)]; Slice l; l.name = nextSlName(T);
  l.in[0] = A.cmp.W / 2.f; l.in[1] = A.cmp.H / 2.f; l.in[2] = float(A.cmp.W); l.in[3] = float(A.cmp.H); l.out[0] = T.w / 2.f; l.out[1] = T.h / 2.f; l.out[2] = float(T.w); l.out[3] = float(T.h);
  T.sl.push_back(l); selS = si; selSl = (int)T.sl.size() - 1; selT = 1; scrDirty = true; }
/** «Полигон (точки)» как в 1.0.18: слайс сразу растянут за четыре угла (25–75 % экрана), выход на вкладке «Выход» — тяни точки. */
void addPoly(int si) { addSlice(si); if (si < 0 || si >= (int)SCR.size() || SCR[size_t(si)].sl.empty()) return; Screen& T = SCR[size_t(si)]; Slice& l = T.sl.back();
  l.name = "Полигон " + std::to_string(T.sl.size()); const float x0 = T.w * .25f, x1 = T.w * .75f, y0 = T.h * .25f, y1 = T.h * .75f; const float P[8] = {x0, y0, x1, y0, x1, y1, x0, y1};
  l.out[0] = T.w / 2.f; l.out[1] = T.h / 2.f; l.out[2] = x1 - x0; l.out[3] = y1 - y0; l.corner = true; l.gx = l.gy = 1; for (int i = 0; i < 8; i++) l.pts[i] = P[i]; warpFromCorners(l); tab = 1; scrDirty = true; }
void addMask(int si) { if (si < 0 || si >= (int)SCR.size()) return; Screen& T = SCR[size_t(si)]; SMask m; m.c[0] = T.w / 2.f; m.c[1] = T.h / 2.f; m.c[2] = T.w / 2.f; m.c[3] = T.h / 2.f; T.mk.push_back(m); selS = si; selM = (int)T.mk.size() - 1; selT = 2; tab = 1; scrDirty = true; }
BtnStyle bs0() { BtnStyle b; b.bg = 0x1b1f26; b.bd = 0x2a2f38; b.fg = 0xdddddd; b.f = F.f12; b.r = 4; return b; }
/** Строка свойства: подпись, поле, «−» «+» (как .ao-pr 1.0.x). */
bool num(const char* l, float* v, float step, float mn, float mx, const char* fmt = "%.0f") {
  ImGui::PushID(l); const ImVec2 a = ImGui::GetCursorScreenPos(); const float W = ImGui::GetContentRegionAvail().x; bool ch = false;
  text(a, ImVec2(a.x + 96, a.y + 28), l, F.f13, C(0xe6e6e6), 0);
  ImGui::SetCursorScreenPos(ImVec2(a.x + 98, a.y + 2)); ImGui::SetNextItemWidth(W - 98 - 62);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x1b1f26)); ImGui::PushStyleColor(ImGuiCol_Border, V(0x2a2f38)); ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(7, 4));
  ImGui::PushFont(F.f13, F.f13->LegacySize); if (ImGui::InputFloat("##v", v, 0, 0, fmt, ImGuiInputTextFlags_AutoSelectAll)) { *v = std::max(mn, std::min(mx, *v)); ch = true; }
  if (ImGui::IsItemHovered() && io_wheel() != 0) { *v = std::max(mn, std::min(mx, *v + io_wheel() * step * (ImGui::GetIO().KeyShift ? 10.f : 1.f))); ch = true; if (ImGuiInputTextState* is = ImGui::GetInputTextState(ImGui::GetItemID())) { char t[32]; snprintf(t, sizeof t, fmt, *v); is->ReloadUserBufAndSelectAll(); (void)t; } } ImGui::PopFont(); ImGui::PopStyleVar(3); ImGui::PopStyleColor(2);
  BtnStyle b = bs0(); if (button("m", ImVec2(a.x + W - 58, a.y + 3), ImVec2(26, 22), "−", b)) { *v = std::max(mn, *v - step); ch = true; } if (button("p", ImVec2(a.x + W - 29, a.y + 3), ImVec2(26, 22), "+", b)) { *v = std::min(mx, *v + step); ch = true; }
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 32)); ImGui::Dummy(ImVec2(W, 0)); ImGui::PopID(); return ch; }
void head(const char* t) { const ImVec2 a = ImGui::GetCursorScreenPos(); const float W = ImGui::GetContentRegionAvail().x; DL()->AddRectFilled(a, ImVec2(a.x + W, a.y + 26), C(0x1b2028), 3); text(ImVec2(a.x + 8, a.y), ImVec2(a.x + W, a.y + 26), t, F.f13b, C(0xffffff), 0); ImGui::Dummy(ImVec2(W, 32)); }
bool btns(std::initializer_list<const char*> ls, int* hit) { const ImVec2 a = ImGui::GetCursorScreenPos(); float x = a.x; int k = 0; *hit = -1; for (const char* l : ls) { const float w = textSize(F.f13, l).x + 18; BtnStyle b = bs0(); b.f = F.f13; char id[8]; snprintf(id, sizeof id, "b%d", k); if (button(id, ImVec2(x, a.y), ImVec2(w, 28), l, b)) *hit = k; x += w + 4; k++; } ImGui::Dummy(ImVec2(x - a.x, 34)); return *hit >= 0; }
void close(bool keep) { if (!keep && opened) { SCR = undo0; scrDirty = true; } pnl::advOpen = false; opened = false; saveSettings(); }
}  // namespace ao
bool aoWinUse = false;  // «Расширенный выход» — отдельное окно Windows (как в Resolume); в проверках — внутри главного окна
// ───────── DMX в «Расширенном выходе», как в Resolume: Lumiverse и его светильники в дереве, светильники на поле входа, «DMX-выход» — каналы по вселенным ─────────
namespace ao {
std::vector<char> dmxOpen;  // раскрыт ли Lumiverse в дереве
/** Следующий свободный канал после последнего светильника (светильник не рвётся через вселенную). */
int dmxNextCh(const DmxScr& D, int len) { int ch = 1; for (auto& F : D.fx) ch = std::max(ch, F.start + F.w * F.h * (int)F.fmt.size()); if (len <= 512 && (ch - 1) % 512 + len > 512) ch = ((ch - 1) / 512 + 1) * 512 + 1; return ch; }
void dmxAddLum() { DmxScr D; D.name = "Lumiverse " + std::to_string(DMXO.size() + 1); D.lum = (int)DMXO.size(); DMXO.push_back(D); gSelD = (int)DMXO.size() - 1; selT = 3; dmxTouch(DMXO.back()); }
void dmxAddFix() { if (gSelD < 0 || gSelD >= (int)DMXO.size()) dmxAddLum(); DmxScr& D = DMXO[size_t(gSelD)]; DmxFix F; F.w = 1; F.h = 32; F.fmt = "rgb"; F.dist = 166;
  if (!D.fx.empty()) { const DmxFix& L = D.fx.back(); F.w = L.w; F.h = L.h; F.fmt = L.fmt; F.dist = L.dist; F.gamma = L.gamma; F.in[2] = L.in[2]; F.in[3] = L.in[3]; F.in[0] = L.in[0] + L.in[2]; F.in[1] = L.in[1]; }  // рядом с прошлым, та же фикстура
  else { F.in[2] = 32; F.in[3] = std::min(1024.f, float(A.cmp.H)); F.in[0] = A.cmp.W / 2.f; F.in[1] = A.cmp.H / 2.f; }
  F.start = dmxNextCh(D, F.w * F.h * 3); char nm[64]; snprintf(nm, sizeof nm, "%d - %d LED %d", F.start, F.start + F.w * F.h * (int)F.fmt.size() - 1, F.h); F.name = nm; D.fx.push_back(F); gSelF = (int)D.fx.size() - 1; selT = 4; dmxTouch(D); }
/** Дерево: Lumiverse (оранжевый, как DMX у Resolume) и его светильники. */
void dmxTree(float W) { ImDrawList* dl = ImGui::GetWindowDrawList(); if (dmxOpen.size() < DMXO.size()) dmxOpen.resize(DMXO.size(), 1);
  for (int di = 0; di < (int)DMXO.size(); di++) { DmxScr& D = DMXO[size_t(di)]; ImGui::PushID(5000 + di); const ImVec2 r = ImGui::GetCursorScreenPos(); const bool sel = selT == 3 && gSelD == di;
    if (sel) dl->AddRectFilled(r, ImVec2(r.x + W, r.y + 38), C(0xffb02e), 5);
    if (checkbox("on", ImVec2(r.x + 8, r.y + 4), &D.on, 18)) dmxTouch(D);
    char sub[96]; snprintf(sub, sizeof sub, "%s · вселенная %d–%d · %d св.", dmxIpStr(D).c_str(), D.port, D.port + std::max(0, D.universes - 1), (int)D.fx.size());
    text(ImVec2(r.x + 34, r.y + 1), ImVec2(r.x + W - 30, r.y + 20), D.name.c_str(), F.f13b, C(sel ? 0x1a1000 : 0xffb02e), 0); text(ImVec2(r.x + 34, r.y + 19), ImVec2(r.x + W - 30, r.y + 36), sub, F.f11, C(sel ? 0x3a2600 : 0xaeb4bd), 0);
    ImGui::SetCursorScreenPos(ImVec2(r.x + 30, r.y)); if (ImGui::InvisibleButton("d", ImVec2(W - 66, 38))) { gSelD = di; selT = 3; } if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) dmxOpen[size_t(di)] = !dmxOpen[size_t(di)];
    { BtnStyle pb = bs0(); pb.f = F.f13; if (button("addf", ImVec2(r.x + W - 30, r.y + 6), ImVec2(26, 26), "+", pb)) { gSelD = di; dmxAddFix(); } if (ImGui::IsItemHovered()) ImGui::SetTooltip("Добавить светильник в «%s»", D.name.c_str()); }
    { BtnStyle ob = bs0(); ob.f = F.f11; ob.bg = 0xFFFFFFFF; ob.bd = 0xFFFFFFFF; if (button("opn", ImVec2(r.x + W - 54, r.y + 9), ImVec2(20, 20), dmxOpen[size_t(di)] ? "▾" : "▸", ob)) dmxOpen[size_t(di)] = !dmxOpen[size_t(di)]; }
    ImGui::SetCursorScreenPos(ImVec2(r.x, r.y + 40));
    if (dmxOpen[size_t(di)]) { ImGuiListClipper clip; clip.Begin((int)D.fx.size(), 32); while (clip.Step()) for (int i = clip.DisplayStart; i < clip.DisplayEnd; i++) { DmxFix& Fx = D.fx[size_t(i)]; ImGui::PushID(i); const ImVec2 q = ImGui::GetCursorScreenPos(); const bool ss = selT == 4 && gSelD == di && gSelF == i;
        if (ss) dl->AddRectFilled(q, ImVec2(q.x + W, q.y + 30), C(0xffb02e), 4);
        if (checkbox("on", ImVec2(q.x + 28, q.y + 6), &Fx.on, 18)) dmxTouch(D); text(ImVec2(q.x + 54, q.y), ImVec2(q.x + W, q.y + 30), Fx.name.c_str(), F.f13, C(ss ? 0x1a1000 : 0xe6e6e6), 0);
        ImGui::SetCursorScreenPos(ImVec2(q.x + 50, q.y)); if (ImGui::InvisibleButton("f", ImVec2(W - 50, 30))) { gSelD = di; gSelF = i; selT = 4; }
        ImGui::SetCursorScreenPos(ImVec2(q.x, q.y + 32)); ImGui::PopID(); } }
    ImGui::Dummy(ImVec2(W, 4)); ImGui::PopID(); } }
/** «DMX-выход» (как в Resolume): каждая вселенная — полоса из 512 каналов, светильники — блоки; наложение каналов — красным. Щелчок по блоку — выбрать светильник. */
void dmxGrid(ImDrawList* dl, DmxScr& D, ImVec2 f0, ImVec2 f1) {
  const int nu = std::max(1, D.universes); const float x0 = f0.x + 16, x1 = f1.x - 16, top = f0.y + 12; const float rh = std::max(12.f, std::min(34.f, (f1.y - f0.y - 24) / nu)); const float cwid = (x1 - x0) / 512;
  std::vector<int> use(size_t(nu) * 512, 0); for (auto& Q : D.fx) { if (!Q.on) continue; const int len = Q.w * Q.h * (int)Q.fmt.size(); for (int c = 0; c < len; c++) { const int a = Q.start - 1 + c; if (a >= 0 && a < nu * 512) use[size_t(a)]++; } }
  for (int u = 0; u < nu; u++) { const float y = top + u * rh; dl->AddRectFilled(ImVec2(x0, y), ImVec2(x1, y + rh - 3), C(0x1d2128), 2);
    const int port = D.port + u; char t[64]; snprintf(t, sizeof t, "Net %d · Subnet %d · Universe %d", port >> 8, (port >> 4) & 15, port & 15); if (rh >= 16) text(ImVec2(x0 + 4, y), ImVec2(x1, y + rh - 3), t, F.f11, C(0x6e7682), 0);
    for (int c = 0; c < 512; c++) if (use[size_t(u * 512 + c)] > 1) dl->AddRectFilled(ImVec2(x0 + c * cwid, y), ImVec2(x0 + (c + 1) * cwid, y + rh - 3), C(0xe0464a)); }
  for (int i = 0; i < (int)D.fx.size(); i++) { DmxFix& Q = D.fx[size_t(i)]; const int len = Q.w * Q.h * (int)Q.fmt.size(); const bool sel = selT == 4 && gSelF == i; int a = Q.start - 1, left = len;
    while (left > 0 && a < nu * 512) { const int u = a / 512, c0 = a % 512, n = std::min(left, 512 - c0); const float y = top + u * rh; const ImVec2 qa(x0 + c0 * cwid, y + 1), qb(x0 + (c0 + n) * cwid, y + rh - 4);
      dl->AddRectFilled(qa, qb, C(!Q.on ? 0x3a3f48 : sel ? 0xffb02e : 0x3ad29f), 2); dl->AddRect(qa, qb, C(0x101317), 2);
      if (qb.x - qa.x > 40 && rh >= 16) { char t[48]; snprintf(t, sizeof t, "%d", Q.start); text(ImVec2(qa.x + 3, qa.y), qb, t, F.f11, C(sel ? 0x1a1000 : 0x05140e), 0); }
      if (ImGui::IsMouseHoveringRect(qa, qb)) { ImGui::SetTooltip("%s\nканалы %d–%d", Q.name.c_str(), Q.start, Q.start + len - 1); if (ImGui::IsMouseClicked(0)) { gSelF = i; selT = 4; } }
      a += n; left -= n; } }
  const float yb = top + nu * rh + 6; if (yb < f1.y - 20) text(ImVec2(x0, yb), ImVec2(x1, yb + 20), "Красным — каналы, занятые двумя светильниками. Стартовый канал — в свойствах справа.", F.f11, C(0x8a919c), 0); }
/** Поле входа: светильники выбранного Lumiverse поверх кадра — тянуть, менять размер; у выбранного — сетка пикселей и первый пиксель. */
void dmxField(ImDrawList* dl, ImVec2 p0, float k, float cw, float chh, ImVec2 f0, ImVec2 f1) {
  if (gSelD < 0 || gSelD >= (int)DMXO.size()) return; DmxScr& D = DMXO[size_t(gSelD)]; if (tab == 1) { dmxGrid(dl, D, f0, f1); return; }
  rectSnapX = {0, cw / 2, cw}; rectSnapY = {0, chh / 2, chh}; for (int i = 0; i < (int)D.fx.size(); i++) { const DmxFix& F = D.fx[size_t(i)]; if (i == gSelF || F.in[4] != 0) continue; rectSnapX.push_back(F.in[0] - F.in[2] / 2); rectSnapX.push_back(F.in[0] + F.in[2] / 2); rectSnapY.push_back(F.in[1] - F.in[3] / 2); rectSnapY.push_back(F.in[1] + F.in[3] / 2); }
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < (int)D.fx.size(); i++) { DmxFix& F = D.fx[size_t(i)]; const bool sel = selT == 4 && i == gSelF; if ((pass == 1) != sel) continue;
      char id[24]; snprintf(id, sizeof id, "fx%d", i); const ImU32 col = !F.on ? IM_COL32(120, 125, 135, 150) : sel ? C(0xffb02e) : IM_COL32(255, 176, 46, 170);
      if (rectEdit(dl, p0, k, F.in, col, id, sel, sel ? F.name.c_str() : "", cw, chh)) { gSelF = i; selT = 4; }
      if (sel && ImGui::IsAnyItemActive()) dmxTouch(D);
      if (sel) { const float a = F.in[4] * 3.14159265f / 180, cs = std::cos(a), sn = std::sin(a); auto P = [&](float x, float y) { return ImVec2(p0.x + (F.in[0] + cs * x - sn * y) * k, p0.y + (F.in[1] + sn * x + cs * y) * k); };
        const float hw = F.in[2] / 2, hh = F.in[3] / 2, cx = F.in[2] / F.w, cy = F.in[3] / F.h;
        if (cx * k >= 4) for (int x = 1; x < F.w; x++) dl->AddLine(P(-hw + cx * x, -hh), P(-hw + cx * x, hh), IM_COL32(255, 176, 46, 90));
        if (cy * k >= 4) for (int y = 1; y < F.h; y++) dl->AddLine(P(-hw, -hh + cy * y), P(hw, -hh + cy * y), IM_COL32(255, 176, 46, 90));
        int px, py; dmxPixXY(0, F.w, F.h, F.dist, gDmxRev, px, py); dl->AddCircleFilled(P(-hw + cx * (px + .5f), -hh + cy * (py + .5f)), std::max(3.f, std::min(cx, cy) * k * .35f), C(0xffffff)); } } }
/** Свойства справа: Lumiverse или светильник. */
void dmxProps() { if (gSelD < 0 || gSelD >= (int)DMXO.size()) return; DmxScr& D = DMXO[size_t(gSelD)]; int hit = -1;
  auto txt = [&](const char* l, std::string& v, const char* hint) { const ImVec2 a = ImGui::GetCursorScreenPos(); const float W = ImGui::GetContentRegionAvail().x; text(a, ImVec2(a.x + 96, a.y + 28), l, F.f13, C(0xe6e6e6), 0);
    char b[96]; snprintf(b, sizeof b, "%s", v.c_str()); ImGui::SetCursorScreenPos(ImVec2(a.x + 98, a.y + 2)); ImGui::SetNextItemWidth(W - 98); ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x1b1f26));
    const bool ch = ImGui::InputTextWithHint((std::string("##") + l).c_str(), hint, b, sizeof b); ImGui::PopStyleColor(); if (ch) v = b; ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 32)); ImGui::Dummy(ImVec2(W, 0)); return ch; };
  auto chk = [&](const char* l, bool* v, const char* t) { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), l, F.f13, C(0xe6e6e6), 0); const bool c = checkbox(l, ImVec2(a.x + 100, a.y + 5), v, 18); text(ImVec2(a.x + 124, a.y), ImVec2(a.x + 400, a.y + 28), t, F.f13, C(0xcfd5de), 0); ImGui::Dummy(ImVec2(10, 32)); return c; };
  auto inum = [&](const char* l, int* v, int mn, int mx) { float f = float(*v); if (num(l, &f, 1, float(mn), float(mx))) { *v = std::max(mn, std::min(mx, int(f + .5f))); return true; } return false; };
  if (selT == 3) { head(D.name.c_str()); if (txt("Имя", D.name, "Lumiverse")) dmxTouch(D); if (chk("Включён", &D.on, "отправлять этот DMX-экран")) dmxTouch(D);
    { std::string ip = D.ipOn && D.ip != 0xFFFFFFFFu ? dmxIpStr(D) : std::string(); if (txt("Узел (IP)", ip, "2.0.0.3 — пусто: не отправлять")) { D.ip = dmxIpParse(ip.c_str()); D.ipOn = D.ip != 0; dmxTouch(D); } }
    head("Начальная вселенная"); { int net = D.port >> 8, sub = (D.port >> 4) & 15, uni = D.port & 15; bool c = inum("Net", &net, 0, 127); c |= inum("Subnet", &sub, 0, 15); c |= inum("Universe", &uni, 0, 15); if (c) { D.port = net * 256 + sub * 16 + uni; dmxTouch(D); } }
    head("Вывод"); { float f = float(D.fps); if (num("Частота, к/с", &f, 1, 1, 60)) { D.fps = f; dmxTouch(D); } float op = D.op * 100; if (num("Прозрачность", &op, 1, 0, 100, "%.0f%%")) { D.op = op / 100; dmxTouch(D); } }
    chk("Art-Net", &gDmxSend, "отправлять все DMX-экраны"); chk("Порядок", &gDmxRev, "перевернуть порядок пикселей");
    { char b[96]; snprintf(b, sizeof b, "%d светильников · вселенных %d (%d…%d)", (int)D.fx.size(), D.universes, D.port, D.port + std::max(0, D.universes - 1)); ImGui::TextColored(V(0x8a919c), "%s", b); }
    if (btns({"+ Светильник", "Много светильников…", "Удалить"}, &hit)) { if (hit == 0) dmxAddFix(); else if (hit == 1) dmxDlgOpen(gSelD); else { DMXO.erase(DMXO.begin() + gSelD); gDmxDirty = true; gSelD = std::max(0, gSelD - 1); selT = DMXO.empty() ? 0 : 3; } }
    return; }
  if (gSelF < 0 || gSelF >= (int)D.fx.size()) { selT = 3; return; } DmxFix& Fx = D.fx[size_t(gSelF)]; bool c = false; float* r = Fx.in;
  head(Fx.name.c_str()); c |= txt("Имя", Fx.name, "светильник"); c |= chk("Включён", &Fx.on, "светится");
  head("Где берёт цвет (композиция)"); c |= num("X (центр)", &r[0], 1, -16384, 16384); c |= num("Y (центр)", &r[1], 1, -16384, 16384);
  { float lft = r[0] - r[2] / 2, tp = r[1] - r[3] / 2; if (num("Слева", &lft, 1, -16384, 16384)) { r[0] = lft + r[2] / 2; c = true; } if (num("Сверху", &tp, 1, -16384, 16384)) { r[1] = tp + r[3] / 2; c = true; } }
  c |= num("Ширина", &r[2], 1, 1, 16384); c |= num("Высота", &r[3], 1, 1, 16384); c |= num("Поворот", &r[4], 1, -360, 360);
  head("Светильник (фикстура)"); c |= inum("Старт. канал", &Fx.start, 1, 32768);
  c |= inum("Пикселей ш", &Fx.w, 1, 1024); c |= inum("Пикселей в", &Fx.h, 1, 1024);
  { int fi = 0; for (int i = 0; i < 5; i++) if (Fx.fmt == kDmxFmt[i]) fi = i; const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Цвет", F.f13, C(0xe6e6e6), 0); ImGui::SetCursorScreenPos(ImVec2(a.x + 98, a.y + 2)); ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    if (ImGui::Combo("##fmt", &fi, kDmxFmt, 5)) { Fx.fmt = kDmxFmt[fi]; c = true; } ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 32)); ImGui::Dummy(ImVec2(10, 0)); }
  { int sx = ((Fx.dist >> 6) & 3) == 1, sy = ((Fx.dist >> 4) & 3) == 1, vt = ((Fx.dist >> 2) & 3) == 1, sk2 = (Fx.dist & 3) == 1; int v1 = sx + 2 * sy, v2 = vt + 2 * sk2;
    static const char* st[] = {"слева сверху", "справа сверху", "слева снизу", "справа снизу"}; static const char* od[] = {"по строкам", "по столбцам", "по строкам, змейкой", "по столбцам, змейкой"};
    const ImVec2 a = ImGui::GetCursorScreenPos(); const float wv = ImGui::GetContentRegionAvail().x - 98; text(a, ImVec2(a.x + 96, a.y + 28), "Первый пиксель", F.f13, C(0xe6e6e6), 0); ImGui::SetCursorScreenPos(ImVec2(a.x + 98, a.y + 2)); ImGui::SetNextItemWidth(wv);
    bool cc = ImGui::Combo("##st", &v1, st, 4); ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 32)); text(ImGui::GetCursorScreenPos(), ImVec2(a.x + 96, a.y + 60), "Порядок", F.f13, C(0xe6e6e6), 0); ImGui::SetCursorScreenPos(ImVec2(a.x + 98, a.y + 34)); ImGui::SetNextItemWidth(wv);
    cc |= ImGui::Combo("##od", &v2, od, 4); ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 64)); ImGui::Dummy(ImVec2(10, 0));
    if (cc) { DmxGen g; g.startX = v1 & 1; g.startY = v1 >> 1; g.vert = v2 & 1; g.snake = v2 >> 1; Fx.dist = dmxDist(g); c = true; } }
  c |= num("Гамма", &Fx.gamma, 0.1f, 1, 4, "%.1f");
  { const int len = Fx.w * Fx.h * (int)Fx.fmt.size(), u0 = (Fx.start - 1) / 512, u1 = (Fx.start - 1 + len - 1) / 512; char b[160]; snprintf(b, sizeof b, "каналы %d–%d (%d шт.) · вселенная %d%s", Fx.start, Fx.start + len - 1, len, D.port + u0, u1 != u0 ? " и дальше" : ""); ImGui::TextColored(V(0x8a919c), "%s", b); }
  { const int n = Fx.w * Fx.h; if (n <= 1024) { const ImVec2 a = ImGui::GetCursorScreenPos(); const float W = ImGui::GetContentRegionAvail().x, cs = std::max(4.f, std::min(18.f, std::min((W - 8) / Fx.w, 260.f / Fx.h)));  // схема порядка пикселей (как «Pixels» в редакторе фикстур Resolume)
      ImDrawList* d = ImGui::GetWindowDrawList(); for (int q = 0; q < n; q++) { int x, y; dmxPixXY(q, Fx.w, Fx.h, Fx.dist, gDmxRev, x, y); const ImVec2 qa(a.x + 4 + x * cs, a.y + 4 + y * cs); d->AddRectFilled(qa, ImVec2(qa.x + cs - 1, qa.y + cs - 1), C(q == 0 ? 0xffb02e : 0x2a5f4c), 2);
        if (cs >= 16 && (q < 9 || q == n - 1)) { char t[8]; snprintf(t, sizeof t, "%d", q + 1); text(qa, ImVec2(qa.x + cs - 1, qa.y + cs - 1), t, F.f11, C(0xffffff), 1); } }
      ImGui::Dummy(ImVec2(W, Fx.h * cs + 10)); } }
  if (btns({"Дублировать", "Удалить"}, &hit)) { if (hit == 0) { DmxFix n2 = Fx; n2.in[0] += n2.in[2]; n2.start = dmxNextCh(D, n2.w * n2.h * (int)n2.fmt.size()); char nm[64]; snprintf(nm, sizeof nm, "%d - %d LED %d", n2.start, n2.start + n2.w * n2.h * (int)n2.fmt.size() - 1, n2.h); n2.name = nm; D.fx.insert(D.fx.begin() + gSelF + 1, n2); gSelF++; }
    else { D.fx.erase(D.fx.begin() + gSelF); gSelF = std::min(gSelF, (int)D.fx.size() - 1); if (gSelF < 0) selT = 3; } c = true; }
  if (c) dmxTouch(D); }
}  // namespace ao
void uiAdvOut() {
  using namespace sk; namespace o = ao;
  if (!pnl::advOpen) { o::opened = false; return; }
  if (!o::opened) { o::opened = true; o::undo0 = SCR; o::zoom = 0; o::pan = ImVec2(0, 0); }
  if (SCR.empty()) { SCR.push_back(newScreen(1)); selS = 0; selSl = 0; o::selT = 0; scrDirty = true; }  // как в Resolume: «Экран 1» с одним слайсом, выделен экран
  selS = std::max(0, std::min((int)SCR.size() - 1, selS)); Screen& S = SCR[size_t(selS)];
  ImGuiViewport* vp = ImGui::GetMainViewport(); ImGui::SetNextWindowPos(vp->Pos); ImGui::SetNextWindowSize(vp->Size);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0); ImGui::PushStyleColor(ImGuiCol_WindowBg, V(0x0b0c0f));
  ImGui::Begin("##ao", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus * 0);
  ImGui::PopStyleColor(); ImGui::PopStyleVar(2);
  const ImVec2 P = vp->Pos, Z = vp->Size; ImDrawList* dl = ImGui::GetWindowDrawList();
  if (!aoWinUse) text(P, ImVec2(P.x + Z.x, P.y + 29), "Расширенный выход", F.f12, C(0xcfd5de), 1);  // в отдельном окне заголовок — у самого окна Windows
  const float top = P.y + (aoWinUse ? 8 : 36), bot = P.y + Z.y - 56, lw = 268, rw = 330;
  const ImVec2 L0(P.x + 6, top), L1(P.x + 6 + lw, bot), C0(L1.x + 8, top), C1(P.x + Z.x - rw - 14, bot), R0(C1.x + 8, top), R1(P.x + Z.x - 6, bot);
  for (auto pr : {std::make_pair(L0, L1), std::make_pair(C0, C1), std::make_pair(R0, R1)}) { dl->AddRectFilled(pr.first, pr.second, C(0x111317), 6); dl->AddRect(pr.first, pr.second, C(0x2a2f38), 6); }
  // ── слева: пресет, «+», дерево экранов ──
  ImGui::SetCursorScreenPos(ImVec2(L0.x + 7, L0.y + 7)); ImGui::BeginChild("aol", ImVec2(lw - 14, bot - top - 14), 0, ImGuiWindowFlags_NoBackground);
  { const ImVec2 a = ImGui::GetCursorScreenPos(); const float W = ImGui::GetContentRegionAvail().x;
    dl = ImGui::GetWindowDrawList(); dl->AddRectFilled(a, ImVec2(a.x + W, a.y + 30), C(0x2b4b3e), 4); text(ImVec2(a.x + 10, a.y), ImVec2(a.x + W - 20, a.y + 30), o::preset.empty() ? "Без пресета" : o::preset.c_str(), F.f13, C(0xffffff), 0); text(ImVec2(a.x + W - 18, a.y), ImVec2(a.x + W - 6, a.y + 30), "▾", F.f11, C(0xffffff), 1);
    ImGui::SetCursorScreenPos(a); if (ImGui::InvisibleButton("pre", ImVec2(W, 30))) ImGui::OpenPopup("aopr");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Пресеты выхода: новый, открыть, сохранить");
    if (ui::MenuSt ms; ImGui::BeginPopup("aopr")) {
      if (ui::mItem("Новый пресет…")) askName("Имя нового пресета", "Пресет " + std::to_string(o::presetList().size() + 1), [](const std::string& n) { if (n.empty()) return; ao::presetRes = false; gResDmx.clear(); SCR.clear(); SCR.push_back(newScreen(1)); selS = 0; selSl = 0; ao::selT = 0; scrDirty = true; ao::presetSave(n); });
      if (ui::mItem("Новый на основе текущего…")) askName("Имя нового пресета", (o::preset.empty() ? std::string("Пресет") : o::preset) + " копия", [](const std::string& n) { if (!n.empty()) ao::presetSave(n); });
      ImGui::Separator(); ui::mHead("Пресеты выхода"); const auto pl = o::presetList();
      if (pl.empty()) ImGui::TextDisabled("        пока нет сохранённых"); for (auto& n : pl) if (ui::mItem(n.c_str(), nullptr, n == o::preset)) { if (!o::presetLoad(n)) A.status = "Пресет не открылся"; }
      { const auto rl = o::resPresetList(); if (!rl.empty()) { ImGui::Separator(); ui::mHead("Пресеты Resolume Arena"); for (auto& n : rl) if (ui::mItem((n + "##res").c_str(), nullptr, o::presetRes && n == o::preset)) { if (!o::presetLoad(n, true)) A.status = "Пресет Resolume не открылся"; } } }
      ImGui::Separator();
      if (ui::mItem("Открыть пресет Resolume (.xml)…")) o::xmlOpenDlg();
      if (ui::mItem("Сохранить для Resolume (.xml)…")) o::xmlSaveDlg();
      ImGui::Separator();
      if (ui::mItem("Сохранить", "Ctrl+S", false, o::preset.empty() ? "сначала «Сохранить как…»" : nullptr)) o::presetSave(o::preset);
      if (ui::mItem("Сохранить как…")) askName("Имя пресета выхода", o::preset.empty() ? "Пресет 1" : o::preset, [](const std::string& n) { if (!n.empty()) ao::presetSave(n); });
      if (ui::mItem("Переименовать…", nullptr, false, o::preset.empty() ? "пресет не выбран" : nullptr)) askName("Новое имя пресета", o::preset, [](const std::string& n) { if (n.empty()) return; for (const wchar_t* x : {L".xml", L".txt"}) MoveFileW(ao::presetPath(ao::preset, x).c_str(), ao::presetPath(n, x).c_str()); ao::preset = n; });
      if (ui::mItem("Удалить пресет", nullptr, false, o::preset.empty() ? "пресет не выбран" : nullptr)) { for (const wchar_t* x : {L".xml", L".txt"}) DeleteFileW(o::presetPath(o::preset, x).c_str()); o::preset.clear(); o::presetRes = false; }
      if (ui::mItem("Без пресета")) { o::preset.clear(); o::presetRes = false; gResDmx.clear(); }
      ImGui::Separator(); if (ui::mItem("Открыть папку пресетов")) ShellExecuteW(nullptr, L"open", o::presetDir().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
      ImGui::EndPopup(); }
    ImGui::Dummy(ImVec2(W, 36)); const ImVec2 b = ImGui::GetCursorScreenPos(); BtnStyle pl = o::bs0(); pl.f = F.f15; if (button("add", b, ImVec2(W, 28), "+  Добавить  ▾", pl)) ImGui::OpenPopup("aoadd"); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Экран (выход), слайс или маска");
    if (ui::MenuSt ms; ImGui::BeginPopup("aoadd")) { ui::mHead("Добавить");
      if (ui::mItem("Экран (выход)")) o::addScreen();
      if (ui::mItem("Слайс", nullptr, false, SCR.empty() ? "сначала экран" : nullptr)) o::addSlice(selS);
      if (ui::mItem("Полигон (точки)", nullptr, false, SCR.empty() ? "сначала экран" : nullptr)) o::addPoly(selS);
      ImGui::Separator(); if (ui::mItem("DMX Lumiverse")) o::dmxAddLum(); if (ui::mItem("DMX-светильник")) o::dmxAddFix(); if (ui::mItem("DMX: много светильников…")) dmxDlgOpen(-1);
      if (ui::mItem("Маска", nullptr, false, SCR.empty() ? "сначала экран" : nullptr)) o::addMask(selS);
      ImGui::EndPopup(); }
    dmxDialog();
    ImGui::Dummy(ImVec2(W, 34));
    auto mons = listMonitors();
    for (int si = 0; si < (int)SCR.size(); si++) { Screen& T = SCR[size_t(si)]; ImGui::PushID(si); const ImVec2 r = ImGui::GetCursorScreenPos(); const bool sel = si == selS && o::selT == 0;
      if (sel) dl->AddRectFilled(r, ImVec2(r.x + W, r.y + 38), C(0x3ad29f), 5);
      if (checkbox("on", ImVec2(r.x + 8, r.y + 4), &T.on, 18)) scrDirty = true;
      std::string sub = "без дисплея"; for (size_t m = 0; m < mons.size(); m++) if (T.hasMon && EqualRect(&mons[m].r, &T.mon)) sub = "Дисплей " + std::to_string(m + 1) + " (" + std::to_string(mons[m].r.right - mons[m].r.left) + "×" + std::to_string(mons[m].r.bottom - mons[m].r.top) + ")"; if (T.ndi) sub += " · NDI";
      text(ImVec2(r.x + 34, r.y + 1), ImVec2(r.x + W, r.y + 20), T.name.c_str(), F.f13b, C(sel ? 0x05140e : 0xffffff), 0); text(ImVec2(r.x + 34, r.y + 19), ImVec2(r.x + W, r.y + 36), sub.c_str(), F.f11, C(sel ? 0x0b2a1e : 0xaeb4bd), 0);
      ImGui::SetCursorScreenPos(ImVec2(r.x + 30, r.y)); if (ImGui::InvisibleButton("s", ImVec2(W - 66, 38)))  /* до «+» справа: строка не должна перехватывать его щелчок */ { selS = si; o::selT = 0; } if (ImGui::IsItemClicked(1)) { selS = si; o::selT = 0; o::openCtx(o::CX_SCR, si, 0); }
      { BtnStyle pb = o::bs0(); pb.f = F.f13; if (button("adds", ImVec2(r.x + W - 30, r.y + 6), ImVec2(26, 26), "+", pb)) o::addSlice(si); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Добавить слайс в «%s»", T.name.c_str()); }
      ImGui::SetCursorScreenPos(ImVec2(r.x, r.y + 40));
      for (int i = 0; i < (int)T.sl.size(); i++) { ImGui::PushID(i); const ImVec2 q = ImGui::GetCursorScreenPos(); const bool ss = si == selS && o::selT == 1 && i == selSl;
        if (ss) dl->AddRectFilled(q, ImVec2(q.x + W, q.y + 30), C(0x3ad29f), 4);
        if (checkbox("on", ImVec2(q.x + 28, q.y + 6), &T.sl[size_t(i)].on, 18)) scrDirty = true; Slice& L1s = T.sl[size_t(i)];
        if (o::renT == 1 && o::renS == si && o::renI == i) { ImGui::SetCursorScreenPos(ImVec2(q.x + 52, q.y + 3)); ImGui::SetNextItemWidth(W - 56); ImGui::SetKeyboardFocusHere();
          if (ImGui::InputText("##ren", o::renBuf, sizeof o::renBuf, ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll) || ImGui::IsItemDeactivated()) { if (o::renBuf[0] && !ImGui::IsKeyPressed(ImGuiKey_Escape)) L1s.name = o::renBuf; o::renT = 0; } }
        else { std::string nm = L1s.name; if (L1s.solo) nm += "   · соло"; if (L1s.lock) nm += "   · замок"; text(ImVec2(q.x + 54, q.y), ImVec2(q.x + W, q.y + 30), nm.c_str(), F.f13, C(ss ? 0x05140e : 0xe6e6e6), 0);
          ImGui::SetCursorScreenPos(ImVec2(q.x + 50, q.y)); if (ImGui::InvisibleButton("l", ImVec2(W - 50, 30))) { selS = si; selSl = i; o::selT = 1; }
          if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) { o::renT = 1; o::renS = si; o::renI = i; snprintf(o::renBuf, sizeof o::renBuf, "%s", L1s.name.c_str()); }  // двойной щелчок — переименовать
          if (ImGui::IsItemClicked(1)) { selS = si; selSl = i; o::selT = 1; o::openCtx(o::CX_SL, si, i); } }
        ImGui::SetCursorScreenPos(ImVec2(q.x, q.y + 32)); ImGui::PopID(); }
      for (int i = 0; i < (int)T.mk.size(); i++) { ImGui::PushID(1000 + i); const ImVec2 q = ImGui::GetCursorScreenPos(); const bool ss = si == selS && o::selT == 2 && i == o::selM;
        if (ss) dl->AddRectFilled(q, ImVec2(q.x + W, q.y + 30), C(0xffb02e), 4);
        checkbox("on", ImVec2(q.x + 28, q.y + 6), &T.mk[size_t(i)].on, 18); text(ImVec2(q.x + 54, q.y), ImVec2(q.x + W, q.y + 30), ("Маска " + std::to_string(i + 1)).c_str(), F.f13, C(ss ? 0x1a1000 : 0xffb02e), 0);
        ImGui::SetCursorScreenPos(ImVec2(q.x + 50, q.y)); if (ImGui::InvisibleButton("m", ImVec2(W - 50, 30))) { selS = si; o::selM = i; o::selT = 2; o::tab = 1; } if (ImGui::IsItemClicked(1)) { selS = si; o::selM = i; o::selT = 2; o::openCtx(o::CX_MK, si, i); }
        ImGui::SetCursorScreenPos(ImVec2(q.x, q.y + 32)); ImGui::PopID(); }
      ImGui::Dummy(ImVec2(W, 4)); ImGui::PopID(); }
    o::dmxTree(W);
  }
  ImGui::EndChild();
  // пояснение внизу списка убрано: лежало поверх слайсов
  // ── в центре: вкладки, инструменты, поле ──
  { const float tx = C0.x + 2; const char* tn[2] = {"Выбор входа", o::selT >= 3 ? "DMX-выход" : "Трансформация выхода"}; float x = tx;
    for (int i = 0; i < 2; i++) { const float w = textSize(F.f13, tn[i]).x + 44; const ImVec2 a(x, C0.y + 1), b(x + w, C0.y + 36); if (i == o::tab) { DL()->AddRectFilled(a, b, C(0x1b1f26)); DL()->AddRectFilled(ImVec2(a.x, b.y - 2), b, C(0x3ad29f)); }
      text(a, b, tn[i], F.f13, C(i == o::tab ? 0xffffff : 0xaeb4bd), 1); ImGui::SetCursorScreenPos(a); char id[8]; snprintf(id, sizeof id, "t%d", i); if (ImGui::InvisibleButton(id, ImVec2(w, 35))) { o::tab = i; o::zoom = 0; o::pan = ImVec2(0, 0); } x += w; }
    char inf[64]; if (o::tab == 0) snprintf(inf, sizeof inf, "Композиция %d×%d", A.cmp.W, A.cmp.H); else snprintf(inf, sizeof inf, "%s %d×%d", S.name.c_str(), S.w, S.h);
    text(ImVec2(C1.x - 300, C0.y), ImVec2(C1.x - 12, C0.y + 36), inf, F.f12, C(0xaeb4bd), 2);
    DL()->AddLine(ImVec2(C0.x, C0.y + 36), ImVec2(C1.x, C0.y + 36), C(0x2a2f38));
    const float ty = C0.y + 44; BtnStyle b = o::bs0(); b.f = F.f13;
    static const char* zn[] = {"Вписать", "25%", "50%", "75%", "100%", "150%", "200%"}; static const float zv[] = {0, .25f, .5f, .75f, 1, 1.5f, 2}; int zk = 0; for (int i = 0; i < 7; i++) if (std::fabs(zv[i] - o::zoom) < 1e-3f) zk = i;
    if (selectBox("zm", ImVec2(C0.x + 8, ty), ImVec2(84, 28), zn[zk], F.f13, 0x1b1f26, 0x2a2f38)) ImGui::OpenPopup("zmp");
    if (ImGui::BeginPopup("zmp")) { for (int i = 0; i < 7; i++) if (ImGui::MenuItem(zn[i], nullptr, zk == i)) { o::zoom = zv[i]; o::pan = ImVec2(0, 0); } ImGui::EndPopup(); }
    if (button("un", ImVec2(C0.x + 98, ty), ImVec2(28, 28), "↶", b)) { SCR = o::undo0; scrDirty = true; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Вернуть как было при открытии");
    BtnStyle hb = b; hb.onBg = 0x3ad29f; hb.onFg = 0x05140e; if (button("hd", ImVec2(C0.x + 132, ty), ImVec2(28, 28), "✋", hb, o::hand)) o::hand = !o::hand;
    if (button("gr", ImVec2(C0.x + 164, ty), ImVec2(28, 28), "▦", hb, o::grid)) o::grid = !o::grid;
    // поле
    const ImVec2 f0(C0.x + 1, ty + 36), f1(C1.x - 1, C1.y - 1); DL()->AddRectFilled(f0, f1, C(0x2b2f36));
    const float cw = o::tab == 0 ? float(A.cmp.W) : float(S.w), chh = o::tab == 0 ? float(A.cmp.H) : float(S.h);
    const float fit = std::min((f1.x - f0.x - 60) / cw, (f1.y - f0.y - 50) / chh), k = o::zoom > 0 ? o::zoom : fit;
    const ImVec2 p0((f0.x + f1.x) / 2 - cw * k / 2 + o::pan.x, (f0.y + f1.y) / 2 - chh * k / 2 + o::pan.y);
    dl = ImGui::GetWindowDrawList(); dl->PushClipRect(f0, f1, true);
    ID3D11ShaderResourceView* tex = o::tab == 0 ? (o::selT == 1 && selSl >= 0 && selSl < (int)S.sl.size() ? srcTex(S.sl[size_t(selSl)].src) : compView()) : SRUN.srvAt(size_t(selS));  // вход показывает источник выбранного слайса
    dl->AddRectFilled(p0, ImVec2(p0.x + cw * k, p0.y + chh * k), C(0x000000)); if (tex) dl->AddImage((ImTextureID)(intptr_t)tex, p0, ImVec2(p0.x + cw * k, p0.y + chh * k));
    if (o::grid) for (int g = 1; g < 10; g++) { dl->AddLine(ImVec2(p0.x + cw * k * g / 10, p0.y), ImVec2(p0.x + cw * k * g / 10, p0.y + chh * k), IM_COL32(255, 255, 255, 40)); dl->AddLine(ImVec2(p0.x, p0.y + chh * k * g / 10), ImVec2(p0.x + cw * k, p0.y + chh * k * g / 10), IM_COL32(255, 255, 255, 40)); }
    dl->AddRect(p0, ImVec2(p0.x + cw * k, p0.y + chh * k), C(0x4a5060));
    if (o::hand || ImGui::IsMouseDown(2)) { ImGui::SetCursorScreenPos(f0); ImGui::InvisibleButton("panb", ImVec2(f1.x - f0.x, f1.y - f0.y), ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonMiddle);
      if (ImGui::IsItemActive()) { o::pan.x += ImGui::GetIO().MouseDelta.x; o::pan.y += ImGui::GetIO().MouseDelta.y; } }
    else if (o::selT >= 3) o::dmxField(dl, p0, k, cw, chh, f0, f1);
    else { // линии прилипания: края поля, его середина и края других рамок
      rectSnapX = {0, cw / 2, cw}; rectSnapY = {0, chh / 2, chh}; auto addSn = [&](const float* q, int skip, int i) { if (i == skip || q[4] != 0) return; rectSnapX.push_back(q[0] - q[2] / 2); rectSnapX.push_back(q[0] + q[2] / 2); rectSnapY.push_back(q[1] - q[3] / 2); rectSnapY.push_back(q[1] + q[3] / 2); };
      for (int i = 0; i < (int)S.sl.size(); i++) if (S.sl[size_t(i)].on) addSn(o::tab == 0 ? S.sl[size_t(i)].in : S.sl[size_t(i)].out, o::selT == 1 ? selSl : -1, i);
      bool hitAny = false; const int shownSrc = o::selT == 1 && selSl >= 0 && selSl < (int)S.sl.size() ? S.sl[size_t(selSl)].src : -1;
      for (int pass = 0; pass < 2; pass++) for (int i = 0; i < (int)S.sl.size(); i++) { const bool sel = o::selT == 1 && i == selSl; if ((pass == 1) != sel) continue; Slice& l = S.sl[size_t(i)]; if (!l.on) continue;
          const ImU32 col = sel ? C(0x3ad29f) : IM_COL32(150, 160, 175, 200); char id[24]; snprintf(id, sizeof id, "r%d_%d", o::tab, i);
          if (o::tab == 0 && l.src != shownSrc) continue;  // на входе — только слайсы того же источника
          const int rr = (o::tab == 1 && l.corner && (l.gx > 1 || l.gy > 1) && l.wp.size() == size_t(2 * (l.gx + 1) * (l.gy + 1))) ? warpEdit(dl, p0, k, l, col, id, sel) : (o::tab == 1 && l.corner) ? cornerEdit(dl, p0, k, l.pts, col, id, sel, l.name.c_str(), l.lock) : rectEdit(dl, p0, k, o::tab == 0 ? l.in : l.out, col, id, sel, l.name.c_str(), cw, chh, l.lock); if (rr) { selSl = i; o::selT = 1; hitAny = true; scrDirty = true; } if (rr == 2) o::openCtx(o::CX_SL, selS, i);
          if (sel && ImGui::IsAnyItemActive()) scrDirty = true; }
      if (o::tab == 1) for (int i = 0; i < (int)S.mk.size(); i++) { if (!S.mk[size_t(i)].on) continue; char id[24]; snprintf(id, sizeof id, "m%d", i);
        const int rr = rectEdit(dl, p0, k, S.mk[size_t(i)].c, IM_COL32(255, 176, 46, 220), id, o::selT == 2 && i == o::selM, ("Маска " + std::to_string(i + 1)).c_str(), cw, chh); if (rr) { o::selM = i; o::selT = 2; hitAny = true; } if (rr == 2) o::openCtx(o::CX_MK, selS, i); }
      if (!hitAny && ImGui::IsMouseHoveringRect(f0, f1) && ImGui::IsMouseClicked(1) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) { const ImVec2 m = ImGui::GetIO().MousePos; o::ctxAt = ImVec2((m.x - p0.x) / k, (m.y - p0.y) / k); o::openCtx(o::CX_FIELD, selS, 0); } }
    // колесо над полем — масштаб вокруг курсора (как Resolume): точка под мышью остаётся на месте
    if (ImGui::IsMouseHoveringRect(f0, f1) && ImGui::GetIO().MouseWheel != 0 && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) {
      const float k0 = o::zoom > 0 ? o::zoom : fit, k1 = std::max(0.05f, std::min(8.f, k0 * std::pow(1.15f, ImGui::GetIO().MouseWheel))); const ImVec2 mp = ImGui::GetIO().MousePos;
      const float ux = (mp.x - p0.x) / k0, uy = (mp.y - p0.y) / k0;  // точка холста под мышью
      const ImVec2 c0((f0.x + f1.x) / 2 - cw * k1 / 2, (f0.y + f1.y) / 2 - chh * k1 / 2); o::pan = ImVec2(mp.x - ux * k1 - c0.x, mp.y - uy * k1 - c0.y); o::zoom = k1; }
    dl->PopClipRect(); char zt[16]; snprintf(zt, sizeof zt, "%.0f%%", k * 100); text(ImVec2(f0.x + 8, f1.y - 22), ImVec2(f0.x + 80, f1.y - 4), zt, F.f11, C(0x8a919c), 0); }
  // ── справа: свойства выбранного ──
  ImGui::SetCursorScreenPos(ImVec2(R0.x + 8, R0.y + 8)); ImGui::BeginChild("aor", ImVec2(rw - 16, bot - top - 16), 0, ImGuiWindowFlags_NoBackground);
  { int hit; auto nameRow = [&](std::string& n) { const ImVec2 a = ImGui::GetCursorScreenPos(); const float W = ImGui::GetContentRegionAvail().x; text(a, ImVec2(a.x + 96, a.y + 28), "Имя", F.f13, C(0xe6e6e6), 0);
      char b[96]; snprintf(b, sizeof b, "%s", n.c_str()); ImGui::SetCursorScreenPos(ImVec2(a.x + 98, a.y + 2)); ImGui::SetNextItemWidth(W - 98); ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x1b1f26)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(7, 4)); ImGui::PushFont(F.f13, F.f13->LegacySize);
      if (ImGui::InputText("##nm", b, sizeof b)) n = b; ImGui::PopFont(); ImGui::PopStyleVar(2); ImGui::PopStyleColor(); ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 32)); ImGui::Dummy(ImVec2(W, 0)); };
    if (o::selT >= 3) o::dmxProps();
    else if (o::selT == 1 && selSl >= 0 && selSl < (int)S.sl.size()) { Slice& l = S.sl[size_t(selSl)]; float* r = o::tab == 0 ? l.in : l.out; const float W = o::tab == 0 ? float(A.cmp.W) : float(S.w), H = o::tab == 0 ? float(A.cmp.H) : float(S.h);
      o::head(l.name.c_str()); nameRow(l.name);
      { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Режим", F.f13, C(0xe6e6e6), 0);
        if (checkbox("solo", ImVec2(a.x + 100, a.y + 5), &l.solo, 18)) scrDirty = true; text(ImVec2(a.x + 124, a.y), ImVec2(a.x + 180, a.y + 28), "Соло", F.f13, C(0xcfd5de), 0);
        checkbox("lock", ImVec2(a.x + 186, a.y + 5), &l.lock, 18); text(ImVec2(a.x + 210, a.y), ImVec2(a.x + 320, a.y + 28), "Заблокирован", F.f13, C(0xcfd5de), 0); ImGui::Dummy(ImVec2(10, 32)); }
      if (o::tab == 0) { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Источник", F.f13, C(0xe6e6e6), 0);
        if (selectBox("srcb", ImVec2(a.x + 98, a.y + 2), ImVec2(ImGui::GetContentRegionAvail().x - 98, 26), srcName(l.src).c_str(), F.f13, 0x1b1f26, 0x2a2f38)) ImGui::OpenPopup("srcp");
        if (ui::MenuSt ms; ImGui::BeginPopup("srcp")) { if (ui::mItem("Композиция", nullptr, l.src == -1)) l.src = -1; ImGui::Separator(); ui::mHead("Слои"); if (ui::mItem("Выбранный слой", nullptr, l.src == 63)) l.src = 63;
          for (int li = 0; li < (int)A.layers.size() && li < 60; li++) if (ui::mItem(A.layers[size_t(li)].name.c_str(), nullptr, l.src == li)) l.src = li;
          ImGui::Separator(); if (ui::mItem("Превью", nullptr, l.src == 62)) l.src = 62;
          if (SCR.size() > 1) { ImGui::Separator(); ui::mHead("Экраны"); for (int k2 = 0; k2 < (int)SCR.size(); k2++) if (k2 != selS && ui::mItem(SCR[size_t(k2)].name.c_str(), nullptr, l.src == -10 - k2)) l.src = -10 - k2; }
          scrDirty = true; ImGui::EndPopup(); } ImGui::Dummy(ImVec2(10, 32)); }
      if (o::tab == 1) { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "По углам", F.f13, C(0xe6e6e6), 0); bool co = l.corner;
        if (checkbox("corner", ImVec2(a.x + 100, a.y + 5), &co, 18)) { if (co) cornersFromRect(l.out, l.pts); l.corner = co; scrDirty = true; } text(ImVec2(a.x + 124, a.y), ImVec2(a.x + 330, a.y + 28), "перспектива: тяни каждый угол", F.f12, C(0x8a919c), 0); ImGui::Dummy(ImVec2(10, 32));
        if (l.corner) { o::head("Углы на экране"); static const char* cn[4] = {"Левый верх", "Правый верх", "Правый низ", "Левый низ"};
          for (int c = 0; c < 4; c++) { char lx[40], ly[40]; snprintf(lx, sizeof lx, "%s, X", cn[c]); snprintf(ly, sizeof ly, "%s, Y", cn[c]); if (o::num(lx, &l.pts[c * 2], 1, -16384, 16384)) scrDirty = true; if (o::num(ly, &l.pts[c * 2 + 1], 1, -16384, 16384)) scrDirty = true; }
          if (o::btns({"Как прямоугольник"}, &hit)) { cornersFromRect(l.out, l.pts); l.gx = l.gy = 1; l.wp.clear(); scrDirty = true; }
          o::head("Деформация (Warping)"); int gx = l.gx, gy = l.gy; float fx = float(gx - 1), fy = float(gy - 1);  // как Resolume: подразделения, 0 — только углы
          { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Точки", F.f13, C(0xe6e6e6), 0); int pm = l.bez; static const char* pn[] = {"Прямые (Linear)", "Плавные (Bezier)"};
            ImGui::SetCursorScreenPos(ImVec2(a.x + 98, a.y + 2)); ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x); if (ImGui::Combo("##pm", &pm, pn, 2)) { l.bez = pm; scrDirty = true; } ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 32)); ImGui::Dummy(ImVec2(1, 0)); }
          if (o::num("Подразд. X", &fx, 1, 0, 15)) gx = std::clamp(int(fx + .5f), 0, 15) + 1; if (o::num("Подразд. Y", &fy, 1, 0, 15)) gy = std::clamp(int(fy + .5f), 0, 15) + 1;
          if (gx != l.gx || gy != l.gy) { l.gx = gx; l.gy = gy; if (gx > 1 || gy > 1) warpFromCorners(l); else l.wp.clear(); scrDirty = true; }
          if ((l.gx > 1 || l.gy > 1) && o::btns({"Сбросить сетку"}, &hit)) { warpFromCorners(l); scrDirty = true; }
          ImGui::PushStyleColor(ImGuiCol_Text, V(0x8a919c)); ImGui::TextWrapped("Подразделения больше 0 — на слайсе появляется сетка: тяни любую точку, чтобы обогнуть колонну, угол или купол. «Плавные» — сетка гнётся кривой."); ImGui::PopStyleColor(); } }
      if (!(o::tab == 1 && l.corner)) {
      o::head(o::tab == 0 ? "Область входа" : "Область выхода");
      o::num("X (центр)", &r[0], 1, -16384, 16384); o::num("Y (центр)", &r[1], 1, -16384, 16384);
      { float lft = r[0] - r[2] / 2, tp = r[1] - r[3] / 2; if (o::num("Слева", &lft, 1, -16384, 16384)) r[0] = lft + r[2] / 2; if (o::num("Сверху", &tp, 1, -16384, 16384)) r[1] = tp + r[3] / 2; }
      o::num("Ширина", &r[2], 1, 1, 16384); o::num("Высота", &r[3], 1, 1, 16384); o::num("Поворот", &r[4], 1, -360, 360);
      if (o::btns({o::tab == 0 ? "На всю композицию" : "На весь экран", o::tab == 0 ? "Как на выходе" : "Как на входе"}, &hit)) { if (hit == 0) { r[0] = W / 2; r[1] = H / 2; r[2] = W; r[3] = H; r[4] = 0; } else { float* q = o::tab == 0 ? l.out : l.in; r[2] = q[2]; r[3] = q[3]; } } }  // прямоугольник (не по углам)
      if (o::tab == 1) { o::head("Отражение и цвет"); { static const char* fl[] = {"Нет", "По горизонтали", "По вертикали", "Оба"}; const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Отражение", F.f13, C(0xe6e6e6), 0); if (selectBox("fl", ImVec2(a.x + 98, a.y + 2), ImVec2(ImGui::GetContentRegionAvail().x - 98, 26), fl[std::max(0, std::min(3, l.flip))], F.f13, 0x1b1f26, 0x2a2f38)) ImGui::OpenPopup("flp");
          if (ImGui::BeginPopup("flp")) { for (int i = 0; i < 4; i++) if (ImGui::MenuItem(fl[i], nullptr, l.flip == i)) l.flip = i; ImGui::EndPopup(); } ImGui::Dummy(ImVec2(10, 32)); }
        o::num("Яркость", &l.br, 1, -100, 100); o::num("Контраст", &l.ct, 1, -100, 100); o::num("Красный", &l.rgb[0], 1, -100, 100); o::num("Зелёный", &l.rgb[1], 1, -100, 100); o::num("Синий", &l.rgb[2], 1, -100, 100);
        { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Подложка", F.f13, C(0xe6e6e6), 0); checkbox("bbg", ImVec2(a.x + 100, a.y + 5), &l.bbg, 18); text(ImVec2(a.x + 124, a.y), ImVec2(a.x + 300, a.y + 28), "чёрная", F.f12, C(0xaeb4bd), 0); ImGui::Dummy(ImVec2(10, 32)); } }
      o::head("Мягкий край"); { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Включить", F.f13, C(0xe6e6e6), 0); checkbox("soft", ImVec2(a.x + 100, a.y + 5), &l.soft, 18); ImGui::Dummy(ImVec2(10, 32)); }
      if (l.soft) { const char* sn[5] = {"Слева, %", "Справа, %", "Сверху, %", "Снизу, %", "Гамма"}; for (int i = 0; i < (l.softMode ? 4 : 5); i++) o::num(sn[i], &l.sf[i], i == 4 ? 0.05f : 1, 0, i == 4 ? 4 : 50, i == 4 ? "%.2f" : "%.1f");
        { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Как Resolume", F.f13, C(0xe6e6e6), 0); bool m = l.softMode; if (checkbox("softm", ImVec2(a.x + 100, a.y + 5), &m, 18)) { l.softMode = m; scrDirty = true; } ImGui::Dummy(ImVec2(1, 30)); }
        if (l.softMode) { o::num("Гамма R", &l.sg[0], 0.05f, 0.1f, 4, "%.2f"); o::num("Гамма G", &l.sg[1], 0.05f, 0.1f, 4, "%.2f"); o::num("Гамма B", &l.sg[2], 0.05f, 0.1f, 4, "%.2f"); o::num("Гамма", &l.sg[3], 0.05f, 0.1f, 4, "%.2f");
          o::num("Яркость", &l.slum, 0.01f, 0, 1, "%.2f"); o::num("Сила", &l.spow, 0.05f, 0.1f, 8, "%.2f"); o::head("Компенсация уровня чёрного"); o::num("Красный", &l.blc[0], 0.005f, 0, 0.5f, "%.3f"); o::num("Зелёный", &l.blc[1], 0.005f, 0, 0.5f, "%.3f"); o::num("Синий", &l.blc[2], 0.005f, 0, 0.5f, "%.3f"); } }
      if (o::btns({"Дублировать", "Удалить"}, &hit)) { if (hit == 0) { Slice c = l; c.name = nextSlName(S); S.sl.push_back(c); selSl = (int)S.sl.size() - 1; } else { S.sl.erase(S.sl.begin() + selSl); selSl = std::max(0, selSl - 1); if (S.sl.empty()) o::selT = 0; } } }
    else if (o::selT == 2 && o::selM >= 0 && o::selM < (int)S.mk.size()) { SMask& m = S.mk[size_t(o::selM)]; o::head(("Маска " + std::to_string(o::selM + 1)).c_str());
      { static const char* sh[] = {"Прямоугольник", "Эллипс", "Треугольник", "Шестиугольник"}; const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Форма", F.f13, C(0xe6e6e6), 0); if (selectBox("sh", ImVec2(a.x + 98, a.y + 2), ImVec2(ImGui::GetContentRegionAvail().x - 98, 26), sh[std::max(0, std::min(3, m.shape))], F.f13, 0x1b1f26, 0x2a2f38)) ImGui::OpenPopup("shp");
        if (ImGui::BeginPopup("shp")) { for (int i = 0; i < 4; i++) if (ImGui::MenuItem(sh[i], nullptr, m.shape == i)) m.shape = i; ImGui::EndPopup(); } ImGui::Dummy(ImVec2(10, 32)); }
      { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Режим", F.f13, C(0xe6e6e6), 0); const char* kp = m.keep ? "Оставить внутри" : "Вырезать"; if (selectBox("kp", ImVec2(a.x + 98, a.y + 2), ImVec2(ImGui::GetContentRegionAvail().x - 98, 26), kp, F.f13, 0x1b1f26, 0x2a2f38)) m.keep = !m.keep; ImGui::Dummy(ImVec2(10, 32)); }
      o::head("Область на экране"); o::num("X (центр)", &m.c[0], 1, -16384, 16384); o::num("Y (центр)", &m.c[1], 1, -16384, 16384); o::num("Ширина", &m.c[2], 1, 1, 16384); o::num("Высота", &m.c[3], 1, 1, 16384); o::num("Поворот", &m.c[4], 1, -360, 360);
      if (o::btns({"На весь экран", "Удалить"}, &hit)) { if (hit == 0) { m.c[0] = S.w / 2.f; m.c[1] = S.h / 2.f; m.c[2] = float(S.w); m.c[3] = float(S.h); m.c[4] = 0; } else { S.mk.erase(S.mk.begin() + o::selM); o::selM = -1; o::selT = 0; } } }
    else { o::head(S.name.c_str()); nameRow(S.name);
      float w = float(S.w), h = float(S.h); if (o::num("Ширина", &w, 1, 16, 16384)) S.w = int(w); if (o::num("Высота", &h, 1, 16, 16384)) S.h = int(h);
      { auto ms = listMonitors(); std::string cur = "нет"; for (size_t i = 0; i < ms.size(); i++) if (S.hasMon && EqualRect(&ms[i].r, &S.mon)) cur = "Дисплей " + std::to_string(i + 1);
        const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "Устройство", F.f13, C(0xe6e6e6), 0); if (selectBox("dv", ImVec2(a.x + 98, a.y + 2), ImVec2(ImGui::GetContentRegionAvail().x - 98, 26), cur.c_str(), F.f13, 0x1b1f26, 0x2a2f38)) ImGui::OpenPopup("dvp");
        if (ImGui::BeginPopup("dvp")) { if (ImGui::MenuItem("Нет (виртуальный выход)", nullptr, !S.hasMon)) { S.hasMon = false; scrDirty = true; }
          for (size_t i = 0; i < ms.size(); i++) { char b[200]; snprintf(b, sizeof b, "Дисплей %d: %s — %ld×%ld%s", int(i + 1), ms[i].name.c_str(), ms[i].r.right - ms[i].r.left, ms[i].r.bottom - ms[i].r.top, ms[i].primary ? " (основной)" : "");
            if (ImGui::MenuItem(b, nullptr, S.hasMon && EqualRect(&ms[i].r, &S.mon))) { for (auto& x : SCR) if (&x != &S && x.hasMon && EqualRect(&x.mon, &ms[i].r)) x.hasMon = false; S.hasMon = true; S.mon = ms[i].r; S.w = ms[i].r.right - ms[i].r.left; S.h = ms[i].r.bottom - ms[i].r.top; scrDirty = true; } }
          ImGui::EndPopup(); } ImGui::Dummy(ImVec2(10, 32)); }
      { float op = S.op * 100; if (o::num("Прозрачность", &op, 1, 0, 100)) S.op = op / 100; }
      { const ImVec2 a = ImGui::GetCursorScreenPos(); text(a, ImVec2(a.x + 96, a.y + 28), "NDI-выход", F.f13, C(0xe6e6e6), 0); const bool lib = ms::ndi::Lib::get().ok(); if (lib) checkbox("ndi", ImVec2(a.x + 100, a.y + 5), &S.ndi, 18);
        text(ImVec2(a.x + 124, a.y), ImVec2(a.x + 330, a.y + 28), !lib ? "нет библиотеки NDI" : (selS < (int)SNDI.size() && SNDI[size_t(selS)]) ? ("● " + scrNdiName(S)).c_str() : scrNdiName(S).c_str(), F.f12, C(0xaeb4bd), 0); ImGui::Dummy(ImVec2(10, 32)); }
      if (o::btns({"Дублировать", "Удалить"}, &hit)) { if (hit == 0) { Screen c = S; c.name = nextScrName(); c.hasMon = false; c.ndi = false; SCR.push_back(c); selS = (int)SCR.size() - 1; } else if (SCR.size() > 1) { SCR.erase(SCR.begin() + selS); selS = 0; scrDirty = true; } } }
  }
  ImGui::EndChild();
  // ── контекстные меню (как Resolume) ──
  if (o::ctxForce >= 0) { o::ctxAt = ImVec2(A.cmp.W / 2.f, A.cmp.H / 2.f); o::openCtx(o::ctxForce, selS, std::max(0, selSl)); o::ctxForce = -1; }
  if (ui::MenuSt ms; ImGui::BeginPopupEx(ImHashStr("##aoctx"), ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings)) {
    if (o::ctxS >= 0 && o::ctxS < (int)SCR.size()) { Screen& T = SCR[size_t(o::ctxS)]; const bool inTab = o::tab == 0;
      if (o::ctx == o::CX_SL && o::ctxI < (int)T.sl.size()) { Slice& l = T.sl[size_t(o::ctxI)]; float* r = inTab ? l.in : l.out; const float W = inTab ? float(A.cmp.W) : float(T.w), H = inTab ? float(A.cmp.H) : float(T.h);
        ui::mHead(l.name);
        if (ui::mItem("Переименовать", "F2")) { o::renT = 1; o::renS = o::ctxS; o::renI = o::ctxI; snprintf(o::renBuf, sizeof o::renBuf, "%s", l.name.c_str()); }
        if (ui::mItem("Дублировать", "Ctrl+D")) o::slDup(T, o::ctxI);
        { static Slice slBuf; static bool slHas = false; if (ui::mItem("Копировать", "Ctrl+C")) { slBuf = l; slHas = true; } if (ui::mItem("Вырезать", "Ctrl+X")) { slBuf = l; slHas = true; o::slDel(T, o::ctxI); ImGui::EndPopup(); goto ctxDone; }
          if (ui::mItem("Вставить", "Ctrl+V", false, slHas ? nullptr : "буфер пуст")) { Slice c = slBuf; c.lock = false; T.sl.insert(T.sl.begin() + o::ctxI + 1, c); selSl = o::ctxI + 1; scrDirty = true; ImGui::EndPopup(); goto ctxDone; } }
        if (ui::mItem("Удалить", "Delete")) { o::slDel(T, o::ctxI); ImGui::EndPopup(); goto ctxDone; }
        ImGui::Separator();
        if (ui::mItem("Выход как вход")) { for (int i = 0; i < 5; i++) l.out[i] = l.in[i]; scrDirty = true; }
        if (ui::mItem("Вход как выход")) { for (int i = 0; i < 5; i++) l.in[i] = l.out[i]; scrDirty = true; }
        if (ui::mItem(inTab ? "На всю композицию" : "На весь экран", nullptr, false, l.lock ? "заблокирован" : nullptr)) { r[0] = W / 2; r[1] = H / 2; r[2] = W; r[3] = H; r[4] = 0; scrDirty = true; }
        if (ui::mMenu("Положение", !l.lock)) {  // как Resolume: Center X/Y, Mirror X/Y, половины, вся площадь
          if (ui::mItem("По центру X")) { r[0] = W / 2; scrDirty = true; } if (ui::mItem("По центру Y")) { r[1] = H / 2; scrDirty = true; }
          if (ui::mItem("Зеркально по X")) { r[0] = W - r[0]; scrDirty = true; } if (ui::mItem("Зеркально по Y")) { r[1] = H - r[1]; scrDirty = true; }
          ImGui::Separator(); const float hv[4][4] = {{W / 4, H / 2, W / 2, H}, {W / 2, H / 4, W, H / 2}, {W * 3 / 4, H / 2, W / 2, H}, {W / 2, H * 3 / 4, W, H / 2}}; const char* hn[4] = {"Левая половина", "Верхняя половина", "Правая половина", "Нижняя половина"};
          for (int k = 0; k < 4; k++) if (ui::mItem(hn[k])) { for (int q = 0; q < 4; q++) r[q] = hv[k][q]; r[4] = 0; scrDirty = true; }
          if (ui::mItem("Вся площадь")) { r[0] = W / 2; r[1] = H / 2; r[2] = W; r[3] = H; r[4] = 0; scrDirty = true; } ImGui::EndMenu(); }
        if (ui::mMenu("Повернуть", !l.lock)) { for (int d : {90, -90, 180}) { char b[24]; snprintf(b, sizeof b, d > 0 ? "на %d°" : "на %d° (против)", std::abs(d)); if (ui::mItem(b)) { r[4] = std::fmod(r[4] + d + 360.f, 360.f); if (r[4] > 180) r[4] -= 360; if (std::abs(d) == 90) std::swap(r[2], r[3]); scrDirty = true; } }
          if (ui::mItem("Сбросить поворот")) { r[4] = 0; scrDirty = true; } ImGui::EndMenu(); }
        if (!inTab && ui::mItem("По углам (перспектива)", nullptr, l.corner)) { if (!l.corner) cornersFromRect(l.out, l.pts); l.corner = !l.corner; scrDirty = true; }
        if (ui::mMenu("Источник")) { if (ui::mItem("Композиция", nullptr, l.src == -1)) l.src = -1; for (int li = 0; li < (int)A.layers.size() && li < 60; li++) if (ui::mItem(A.layers[size_t(li)].name.c_str(), nullptr, l.src == li)) l.src = li; if (ui::mItem("Превью", nullptr, l.src == 62)) l.src = 62; scrDirty = true; ImGui::EndMenu(); }
        if (ui::mMenu("Отразить")) { static const char* fl[] = {"Нет", "По горизонтали", "По вертикали", "Оба"}; for (int i = 0; i < 4; i++) if (ui::mItem(fl[i], nullptr, l.flip == i)) { l.flip = i; scrDirty = true; } ImGui::EndMenu(); }
        ImGui::Separator();
        if (ui::mItem("Включён", nullptr, l.on)) { l.on = !l.on; scrDirty = true; }
        if (ui::mItem("Соло", nullptr, l.solo)) { l.solo = !l.solo; scrDirty = true; }
        if (ui::mItem("Заблокировать", nullptr, l.lock)) l.lock = !l.lock;
        if (ui::mItem("Подложка (чёрный фон)", nullptr, l.bbg)) { l.bbg = !l.bbg; scrDirty = true; }
        ImGui::Separator();
        if (ui::mItem("Выше", nullptr, false, o::ctxI == 0 ? "уже первый" : nullptr)) { std::swap(T.sl[size_t(o::ctxI)], T.sl[size_t(o::ctxI - 1)]); selSl = o::ctxI - 1; scrDirty = true; }
        if (ui::mItem("Ниже", nullptr, false, o::ctxI + 1 >= (int)T.sl.size() ? "уже последний" : nullptr)) { std::swap(T.sl[size_t(o::ctxI)], T.sl[size_t(o::ctxI + 1)]); selSl = o::ctxI + 1; scrDirty = true; }
        if (ui::mMenu("Перенести на экран", SCR.size() > 1)) { for (int s2 = 0; s2 < (int)SCR.size(); s2++) if (s2 != o::ctxS && ui::mItem(SCR[size_t(s2)].name.c_str())) { SCR[size_t(s2)].sl.push_back(l); T.sl.erase(T.sl.begin() + o::ctxI); selS = s2; selSl = (int)SCR[size_t(s2)].sl.size() - 1; scrDirty = true; ImGui::EndMenu(); ImGui::EndPopup(); goto ctxDone; } ImGui::EndMenu(); } }
      else if (o::ctx == o::CX_MK && o::ctxI < (int)T.mk.size()) { SMask& m = T.mk[size_t(o::ctxI)]; ui::mHead("Маска " + std::to_string(o::ctxI + 1));
        if (ui::mMenu("Форма")) { static const char* sh[] = {"Прямоугольник", "Эллипс", "Треугольник", "Шестиугольник"}; for (int i = 0; i < 4; i++) if (ui::mItem(sh[i], nullptr, m.shape == i)) { m.shape = i; scrDirty = true; } ImGui::EndMenu(); }
        if (ui::mItem("Оставить внутри", nullptr, m.keep)) { m.keep = true; scrDirty = true; } if (ui::mItem("Вырезать", nullptr, !m.keep)) { m.keep = false; scrDirty = true; }
        if (ui::mItem("На весь экран")) { m.c[0] = T.w / 2.f; m.c[1] = T.h / 2.f; m.c[2] = float(T.w); m.c[3] = float(T.h); m.c[4] = 0; scrDirty = true; }
        ImGui::Separator(); if (ui::mItem("Включена", nullptr, m.on)) { m.on = !m.on; scrDirty = true; }
        if (ui::mItem("Дублировать", "Ctrl+D")) o::mkDup(T, o::ctxI); if (ui::mItem("Удалить", "Delete")) o::mkDel(T, o::ctxI); }
      else if (o::ctx == o::CX_SCR) { ui::mHead(T.name);
        if (ui::mItem("Добавить слайс")) o::addSlice(o::ctxS);
        if (ui::mItem("Добавить полигон")) o::addPoly(o::ctxS);
        if (ui::mItem("Добавить маску")) { SMask m; m.c[0] = T.w / 2.f; m.c[1] = T.h / 2.f; m.c[2] = T.w / 2.f; m.c[3] = T.h / 2.f; T.mk.push_back(m); selS = o::ctxS; o::selM = (int)T.mk.size() - 1; o::selT = 2; o::tab = 1; scrDirty = true; }
        ImGui::Separator();
        if (ui::mItem("Переименовать")) { const int si = o::ctxS; askName("Имя экрана", T.name, [si](const std::string& n) { if (si < (int)SCR.size() && !n.empty()) SCR[size_t(si)].name = n; }); }
        if (ui::mItem("Включён", nullptr, T.on)) { T.on = !T.on; scrDirty = true; }
        if (ui::mItem("Дублировать")) { Screen c = T; c.name = nextScrName(); c.hasMon = false; c.ndi = false; SCR.push_back(c); selS = (int)SCR.size() - 1; scrDirty = true; }
        if (ui::mItem("Удалить", nullptr, false, SCR.size() <= 1 ? "единственный экран" : nullptr)) { SCR.erase(SCR.begin() + o::ctxS); selS = 0; selSl = 0; scrDirty = true; ImGui::EndPopup(); goto ctxDone; }
        ImGui::Separator(); if (ui::mItem("Определить дисплеи")) identifyDisplays(); }
      else if (o::ctx == o::CX_FIELD) { ui::mHead(inTab ? "Выбор входа" : "Трансформация выхода");
        if (ui::mItem("Добавить слайс здесь")) { Slice l = o::newSlice(T, o::ctxAt.x, o::ctxAt.y); if (!inTab) { l.out[0] = o::ctxAt.x; l.out[1] = o::ctxAt.y; } T.sl.push_back(l); selSl = (int)T.sl.size() - 1; o::selT = 1; scrDirty = true; }
        if (!inTab && ui::mItem("Добавить маску здесь")) { SMask m; m.c[0] = o::ctxAt.x; m.c[1] = o::ctxAt.y; m.c[2] = T.w / 4.f; m.c[3] = T.h / 4.f; T.mk.push_back(m); o::selM = (int)T.mk.size() - 1; o::selT = 2; scrDirty = true; }
        ImGui::Separator(); if (ui::mItem("Вписать")) { o::zoom = 0; o::pan = ImVec2(0, 0); } if (ui::mItem("100%")) { o::zoom = 1; o::pan = ImVec2(0, 0); }
        if (ui::mItem("Сетка", nullptr, o::grid)) o::grid = !o::grid;
        if (ui::mItem("Включить все слайсы")) { for (auto& l : T.sl) l.on = true; scrDirty = true; } if (ui::mItem("Снять соло")) { for (auto& l : T.sl) l.solo = false; scrDirty = true; } } }
    ImGui::EndPopup(); }
  ctxDone:;
  // ── клавиши (как Resolume): Delete — удалить, Ctrl+D — дублировать, стрелки — сдвиг (Shift — на 10), F2 — переименовать, Ctrl+S — сохранить пресет ──
  if (!ImGui::GetIO().WantTextInput && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId) && !SCR.empty()) { Screen& T = SCR[size_t(selS)]; ImGuiIO& io = ImGui::GetIO();
    const bool slOk = o::selT == 1 && selSl >= 0 && selSl < (int)T.sl.size(), mkOk = o::selT == 2 && o::selM >= 0 && o::selM < (int)T.mk.size();
    if (ImGui::IsKeyPressed(ImGuiKey_Delete, false)) { if (slOk) o::slDel(T, selSl); else if (mkOk) o::mkDel(T, o::selM); }
    else if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_D, false)) { if (slOk) o::slDup(T, selSl); else if (mkOk) o::mkDup(T, o::selM); }
    else if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) { if (!o::preset.empty()) { o::presetSave(o::preset); A.status = "Пресет «" + o::preset + "» сохранён"; } else askName("Имя пресета выхода", "Пресет 1", [](const std::string& n) { if (!n.empty()) ao::presetSave(n); }); }
    else if (ImGui::IsKeyPressed(ImGuiKey_F2, false) && slOk) { o::renT = 1; o::renS = selS; o::renI = selSl; snprintf(o::renBuf, sizeof o::renBuf, "%s", T.sl[size_t(selSl)].name.c_str()); }
    else { const float st = io.KeyShift ? 10.f : 1.f; float dx = 0, dy = 0; if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) dx = -st; if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) dx = st; if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) dy = -st; if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) dy = st;
      if ((dx != 0 || dy != 0) && slOk && o::tab == 1 && T.sl[size_t(selSl)].corner && !T.sl[size_t(selSl)].lock) { for (int c = 0; c < 4; c++) { T.sl[size_t(selSl)].pts[c * 2] += dx; T.sl[size_t(selSl)].pts[c * 2 + 1] += dy; } scrDirty = true; }
      else if (dx != 0 || dy != 0) { float* r = slOk && !T.sl[size_t(selSl)].lock ? (o::tab == 0 ? T.sl[size_t(selSl)].in : T.sl[size_t(selSl)].out) : mkOk ? T.mk[size_t(o::selM)].c : nullptr; if (r) { r[0] += dx; r[1] += dy; scrDirty = true; } } } }
  // ── низ: «Отменить правки», «Готово» ──
  { BtnStyle c = o::bs0(); c.f = F.f13; c.bg = 0x1b1f26; BtnStyle d = c; d.bg = 0x3ad29f; d.bd = 0x3ad29f; d.fg = 0x05140e; d.f = F.f13b;
    if (button("cancel", ImVec2(P.x + Z.x - 314, P.y + Z.y - 44), ImVec2(150, 36), "Отменить правки", c)) o::close(false);
    if (button("done", ImVec2(P.x + Z.x - 156, P.y + Z.y - 44), ImVec2(150, 36), "Готово", d) || (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && !ImGui::GetIO().WantTextInput && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId) && o::renT == 0)) o::close(true); }
  ImGui::End();
}
/** Вкладка «Запись» — как .rc 1.0.x: большая кнопка, таймер, формат, строка состояния; ниже — NDI-выход. */
void putRecording(const std::string& p) { const int li = A.selL >= 0 && A.selL < (int)A.layers.size() ? A.selL : 0; const int c = pnl::freeCell(li); if (c >= 0) pnl::putFileCell(li, c, wd(p)); }
void uiRecord() {
  using namespace sk; pnl::begin("Запись");
  { ImVec2 a, b; pp::rowRect(56, a, b); DL()->AddRectFilled(a, b, C(0x111111));
    BtnStyle rb; rb.f = F.f14b; rb.r = 4; rb.bg = REC.on ? 0xc62828 : 0x1e1e1e; rb.bd = REC.on ? 0xc62828 : 0x444444; rb.fg = REC.on ? 0xffffff : 0xff5a5a;
    if (recArmed) { rb.fg = 0xffffff; rb.bg = 0x7a2a2a; } if (button("rec", ImVec2(a.x + 10, a.y + 8), ImVec2(130, 40), REC.on ? "■ Стоп" : recArmed ? "◌ Ждёт…" : "● Запись", rb)) recPress();
    if (REC.on) { const int d = int(A.core.now() - recT0); char t[16]; snprintf(t, sizeof t, "%02d:%02d", d / 60, d % 60); text(ImVec2(a.x + 152, a.y), ImVec2(a.x + 240, b.y), t, F.mono15, C(0xffffff), 0); } }
  if (REC.on) ImGui::BeginDisabled(); pp::select("Формат", &recCodec, kRec, 3);
  { static const char* st[] = {"Сразу", "По запуску клипа", "Со следующего такта", "Через N секунд"}; pp::select("Начало", &recStartMode, st, 4); if (recStartMode == 3) pp::number("Через, с", &recStartS, 0.1f, 0, 3600, "%.1f"); }
  if (REC.on) ImGui::EndDisabled();
  { static const char* sp[] = {"Вручную", "Когда все клипы кончились", "Через N секунд"}; pp::select("Конец", &recStopMode, sp, 3); if (recStopMode == 2) pp::number("Длина, с", &recStopS, 0.5f, 0.5f, 36000, "%.1f"); }
  { static const char* af[] = {"Ничего", "Положить в сетку (свободная ячейка слоя)"}; pp::select("После записи", &recAfter, af, 2); }
  { std::string inf = REC.on ? "Кадров: " + std::to_string((long long)REC.frames) : !REC.err.empty() && recLast.empty() ? "Ошибка: " + REC.err : !recLast.empty() ? "Сохранено: " + recLast : "Пишется то, что идёт на выход: композиция с эффектами и звук. Файл — в «Видео → Медиасервер 2».";
    ImVec2 a, b; pp::rowRect(44, a, b); DL()->AddRectFilled(a, b, C(0x111111)); ImGui::PushClipRect(a, b, true);
    ImGui::SetCursorScreenPos(ImVec2(a.x + 10, a.y + 6)); ImGui::PushTextWrapPos(b.x - 10); ImGui::PushFont(F.f12, F.f12->LegacySize); ImGui::TextColored(ImVec4(0.6f, 0.67f, 0.67f, 1), "%s", inf.c_str()); ImGui::PopFont(); ImGui::PopTextWrapPos(); ImGui::PopClipRect();
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  if (!recLast.empty() && !REC.on && pp::buttons("show", {"Показать файл", "Открыть папку"}) >= 0) ShellExecuteW(nullptr, L"open", L"explorer.exe", (L"/select,\"" + wd(recLast) + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
  if (pp::section("ndi", "NDI-выход")) {
    if (!ms::ndi::Lib::get().ok()) pp::note("Библиотека NDI не найдена (Processing.NDI.Lib.x64.dll)");
    else { static std::string nm; if (nm.empty()) nm = ndiName; if (pp::textField("Имя в сети", nm)) { ndiName = nm; if (NOUT.on) { NOUT.stop(); NOUT.start(ndiName, 60); } }
      bool on = NOUT.on; if (pp::check("Композиция со звуком", &on)) { ndiName = nm; if (on) { if (!NOUT.start(ndiName, 60)) A.status = "NDI: " + NOUT.err; } else NOUT.stop(); }
      if (NOUT.on) { char t[160]; snprintf(t, sizeof t, "● «%s» · подключений %d · кадров %llu", NOUT.name.c_str(), NOUT.connections(), (unsigned long long)NOUT.frames.load()); pp::note(t); }
      pp::note("Экраны — свой NDI-выход в «Расширенном выходе»; приём — «Источники → NDI»."); } }
  if (pp::section("spo", "Spout-выход")) {  // как «Обмен текстурами» в Resolume: другие программы на этом ПК берут кадр композиции
    static std::string sn; if (sn.empty()) sn = SPOUT.name; if (pp::textField("Имя отправителя", sn)) { SPOUT.name = sn; if (SPOUT.on) SPOUT.start(sn); }
    bool on = SPOUT.on; if (pp::check("Отправлять композицию", &on)) { if (on) { if (!SPOUT.start(sn)) A.status = "Spout: " + SPOUT.err; } else SPOUT.stop(); }
    if (SPOUT.on) { char t[200]; snprintf(t, sizeof t, "● «%s» · %d×%d · кадров %llu%s", SPOUT.name.c_str(), A.cmp.W, A.cmp.H, SPOUT.frames, SPOUT.err.empty() ? "" : (" · " + SPOUT.err).c_str()); pp::note(t); }
    pp::note("В Resolume: Источники → Spout → это имя. Имя — латиницей."); }
  pnl::end();
}
namespace ui { void genDrop(int li, int c, int g, int preset) { pnl::putGenCell(li, c, g, preset); } void cgenDrop(int li, int c, int k) { pnl::putCgenCell(li, c, k); } }
namespace ui {
// ───────── меню «Дека», «Группа», «Слой», «Колонка», «Клип» (как в 1.0.x) ─────────
Clip clipBuf; bool clipBufHas = false;
const char* kMaskN[] = {"Нет", "По альфе", "По яркости", "По яркости, инверсия"};
// ── меню как в 1.0.x: серый заголовок, пункты с клавишами, подменю, строка цветов; что пока не сделано — недоступно с подсказкой ──
const uint32_t kColors[] = {0, 0xd05a3c, 0x8ab83a, 0x1fb38a, 0x2f7dff, 0xc63aa8};
/** Меню как в 1.0.x: подписи с отступом 26 px, у отмеченного — синяя точка слева, сокращение — справа серым, недоступное — серым; заголовок раздела — серый. */
constexpr float kMIndent = 26;
void mHead(const std::string& t) { ImGui::SetCursorPosX(ImGui::GetCursorPosX() + kMIndent); ImGui::PushFont(sk::F.f12, sk::F.f12->LegacySize); ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.48f, 0.53f, 1)); ImGui::TextUnformatted(t.c_str()); ImGui::PopStyleColor(); ImGui::PopFont(); }
bool mMenu(const char* label, bool enabled) { const std::string l = std::string(7, ' ') + label; return ImGui::BeginMenu(l.c_str(), enabled); }  // подменю — с тем же отступом
bool mItem(const char* t, const char* k, bool chk, const char* dis) {
  const bool en = dis == nullptr; ImGui::PushID(t); const ImVec2 p = ImGui::GetCursorScreenPos(); const float fh = ImGui::GetFontSize();
  const float lw = ImGui::CalcTextSize(t).x, kw = k ? ImGui::CalcTextSize(k).x : 0; const float need = kMIndent + lw + (k ? kw + 34 : 12);
  const bool r = ImGui::Selectable("##mi", false, en ? ImGuiSelectableFlags_None : ImGuiSelectableFlags_Disabled, ImVec2(std::max(need, ImGui::GetContentRegionAvail().x), fh));
  const bool hov = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled); const float w = std::max(need, ImGui::GetItemRectSize().x); ImDrawList* dl = ImGui::GetWindowDrawList();
  if (chk) dl->AddCircleFilled(ImVec2(p.x + 10, p.y + fh * .5f), 3.5f, en ? IM_COL32(0x2f, 0x7d, 0xff, 255) : IM_COL32(0x2f, 0x7d, 0xff, 110));
  dl->AddText(ImVec2(p.x + kMIndent, p.y), en ? IM_COL32(0xe6, 0xe9, 0xee, 255) : IM_COL32(0x5f, 0x65, 0x6e, 255), t);
  if (k) dl->AddText(ImVec2(p.x + w - kw - 4, p.y), IM_COL32(0x80, 0x86, 0x8f, 255), k);
  if (dis && hov) ImGui::SetTooltip("%s", dis); ImGui::PopID(); return r; }
const char* NS = "в нативной версии — следующий шаг";
/** Строка цветов (как .ctx .cols): первый — без цвета. */
void colorRow(uint32_t& c) { ImGui::Separator(); for (int i = 0; i < 6; i++) { if (i) ImGui::SameLine(0, 6); ImGui::PushID(i); const ImVec2 p = ImGui::GetCursorScreenPos(); ImDrawList* dl = ImGui::GetWindowDrawList();
    if (ImGui::InvisibleButton("c", ImVec2(22, 22))) { c = kColors[i]; ImGui::CloseCurrentPopup(); }
    const uint32_t v = kColors[i]; dl->AddRectFilled(p, ImVec2(p.x + 22, p.y + 22), v ? sk::C(v) : IM_COL32(60, 64, 72, 255), 4); if (c == v) dl->AddRect(ImVec2(p.x - 1, p.y - 1), ImVec2(p.x + 23, p.y + 23), IM_COL32(255, 255, 255, 220), 5, 0, 1.5f);
    if (!v) dl->AddText(ImVec2(p.x + 6, p.y + 3), IM_COL32(220, 220, 220, 255), "✓"); ImGui::PopID(); } }
void deckMenu() {
  mHead(DECKS[size_t(VDECK)]);
  if (mItem("Новая", "Ctrl+K")) A.insDeck((int)DECKS.size());
  if (mItem("Вставить перед")) A.insDeck(VDECK);
  if (mItem("Вставить после")) A.insDeck(VDECK + 1);
  if (mItem("Дублировать")) A.dupDeck();
  if (mItem("Закрыть", nullptr, false, DECKS.size() <= 1 ? "единственная дека" : nullptr)) A.rmDeck(VDECK);
  if (mItem("Переименовать")) { const int d = VDECK; askName("Имя деки", DECKS[size_t(d)], [d](const std::string& n) { if (d < (int)DECKS.size()) DECKS[size_t(d)] = n; }); }
  ImGui::Separator();
  if (mItem("Очистить клипы")) A.clearDeck();
  if (mItem("Удалить", nullptr, false, DECKS.size() <= 1 ? "единственная дека" : nullptr)) A.rmDeck(VDECK);
  colorRow(DECKC[VDECK]);
}
void groupMenu() {
  Group* g = grpById(A.curGrp()); const char* need = g ? nullptr : "выбери слой в группе"; mHead(g ? g->name : "Группа");
  if (mItem("Новая из выбранного слоя", "Ctrl+G")) A.grpNew();
  if (mItem("Вставить выше")) A.grpInsert(true);
  if (mItem("Вставить ниже")) A.grpInsert(false);
  if (mItem("Дублировать", nullptr, false, need)) A.grpDup();
  if (mItem("Переименовать", nullptr, false, need)) { const int id = g->id; askName("Имя группы", g->name, [id](const std::string& n) { if (Group* G = grpById(id)) G->name = n; }); }
  ImGui::Separator();
  if (mItem("Очистить клипы", nullptr, false, need)) for (int i : A.grpLayers(g->id)) A.clearLayerClips(i);
  ImGui::Separator();
  if (mItem("Убрать группу, оставить слои", nullptr, false, need)) A.grpUngroup(true);
  if (mItem("Убрать группу и слои", nullptr, false, need)) A.grpUngroup(false);
  if (mItem("Добавить слой", nullptr, false, need)) A.grpAddLayer();
  ImGui::Separator();
  if (mItem("Игнорировать запуск колонкой", nullptr, g && g->igncol, need)) g->igncol = !g->igncol;
  ImGui::Separator();
  if (mItem("Заблокировать содержимое", nullptr, g && g->lock, need)) { g->lock = !g->lock; for (int i : A.grpLayers(g->id)) A.layers[size_t(i)].lock = g->lock; }
  if (g) colorRow(g->color);
}
void shortcutItems(int tg, int li, int c, const std::string& key, float mn = 0, float mx = 1);
void layerMenu(int li) {
  if (learnMode) { shortcutItems(3, li, 0, ""); return; }
  if (li < 0 || li >= (int)A.layers.size()) return; Layer& L = A.layers[size_t(li)]; mHead(L.name);
  if (mItem("Новый", "Ctrl+L")) A.insLayer(0);
  if (mItem("Вставить выше")) A.insLayer(li);
  if (mItem("Вставить ниже")) A.insLayer(li + 1);
  if (mItem("Дублировать")) A.dupLayer(li);
  if (mItem("Переименовать")) askName("Имя слоя", L.name, [li](const std::string& n) { if (li < (int)A.layers.size()) A.layers[size_t(li)].name = n; });
  ImGui::Separator();
  if (mMenu("Кроссфейдер")) { const char* n[] = {"Нет", "Сторона A", "Сторона B"}; for (int k = 0; k < 3; k++) if (mItem(n[k], nullptr, L.xab == k)) L.xab = k; ImGui::EndMenu(); }
  if (mItem("Свернуть в строку", nullptr, li >= 0 && li < (int)A.layers.size() && A.layers[size_t(li)].cmpct) && li >= 0 && li < (int)A.layers.size()) A.layers[size_t(li)].cmpct = !A.layers[size_t(li)].cmpct;
  if (mItem("Свернуть все слои")) for (auto& x : A.layers) x.cmpct = true; if (mItem("Развернуть все слои")) for (auto& x : A.layers) x.cmpct = false;
  ImGui::Separator();
  if (mItem("Копировать эффекты", nullptr, false, L.fx.empty() ? "у слоя нет эффектов" : nullptr)) { clipBuf = Clip(); clipBuf.fx = L.fx; clipBufHas = true; }
  if (mItem("Вставить эффекты", nullptr, false, !clipBufHas || clipBuf.fx.empty() ? "буфер пуст" : nullptr)) L.fx = clipBuf.fx;
  ImGui::Separator();
  if (mItem("Очистить клипы", nullptr, false, L.lock ? "слой заблокирован" : nullptr)) A.clearLayerClips(li);
  if (mItem("Удалить", nullptr, false, A.layers.size() <= 1 ? "единственный слой" : nullptr)) { A.stopLayer(li); A.rmLayer(li); return; }
  ImGui::Separator();
  if (mMenu("Группа")) {
    if (mItem("Без группы", nullptr, !L.grp)) A.joinGroup(li, 0);
    for (auto& g : GROUPS) { std::string t = "В «" + g.name + "»"; if (mItem(t.c_str(), nullptr, L.grp == g.id)) A.joinGroup(li, g.id); }
    ImGui::Separator(); if (mItem("Новая группа из этого слоя")) { A.selL = li; A.grpNew(); }
    ImGui::EndMenu(); }
  ImGui::Separator();
  if (mItem("Игнорировать запуск колонкой", nullptr, L.igncol)) L.igncol = !L.igncol;
  if (mItem("Запускать первый клип при загрузке", nullptr, L.first)) L.first = !L.first;
  if (mItem("Fader Start — запуск фейдером", nullptr, L.fstart)) L.fstart = !L.fstart;
  ImGui::Separator();
  if (mMenu("Режим маски")) { for (int k = 0; k < 4; k++) if (mItem(kMaskN[k], nullptr, L.maskMode == k)) L.maskMode = k; ImGui::EndMenu(); }
  ImGui::Separator();
  if (mItem("Заблокировать содержимое", nullptr, L.lock)) L.lock = !L.lock;
  ImGui::Separator();
  if (mMenu("Режим наложения")) { for (int k = 0; k < kBlendN; k++) { if (k == 6 || k == 18) ImGui::Separator(); if (mItem(kBlend[k], nullptr, L.blend == k)) L.blend = k; } ImGui::EndMenu(); }
  colorRow(L.color);
}
void colMenu(int c) {
  if (learnMode) { shortcutItems(1, 0, c, ""); return; }
  if (c < 0 || c >= COLS) c = std::max(0, A.curCol); mHead(colName(c));
  if (mItem("Свойства колонки…")) { colSel = c; colPropOpen = true; }
  if (c < (int)COLM.size() && mMenu("Запуск по таймкоду")) { ColM& M = COLM[size_t(c)];
    if (mItem(M.tc ? ("Выключить (" + M.tcv + ")").c_str() : "Включить", nullptr, M.tc)) M.tc = !M.tc;
    if (mItem(("Поставить на текущий " + tcStr(tcNow())).c_str())) { M.tc = true; M.tcv = tcStr(tcNow()); }
    if (mItem("Задать таймкод…")) askName("Таймкод колонки (ЧЧ:ММ:СС:КК)", M.tcv, [c](const std::string& v) { if (c < (int)COLM.size() && tcx::parse(v, tcFpsV()) >= 0) { COLM[size_t(c)].tc = true; COLM[size_t(c)].tcv = v; } });
    ImGui::EndMenu(); }
  ImGui::Separator();
  if (c < (int)COLM.size() && mMenu("Beat Snap")) { ColM& M = COLM[size_t(c)]; const char* n[] = {"Решает композиция", "Нет", "8 тактов", "4 такта", "2 такта", "1 такт", "½ такта", "¼ такта"}; const int v[] = {0, 1, 6, 5, 4, 3, 7, 2};
    for (int k = 0; k < 8; k++) { if (k == 2) ImGui::Separator(); if (mItem(n[k], nullptr, M.snap == v[k])) M.snap = v[k]; } ImGui::EndMenu(); }
  ImGui::Separator();
  if (mItem("Новая", "Ctrl+T")) A.insCol(COLS);
  if (mItem("Вставить перед")) A.insCol(c);
  if (mItem("Вставить после")) A.insCol(c + 1);
  if (mItem("Дублировать")) A.dupCol(c);
  if (mItem("Переименовать")) askName("Имя колонки", colName(c), [c](const std::string& n) { if (c < (int)COLM.size()) COLM[size_t(c)].name = n; });
  ImGui::Separator();
  if (mItem("Очистить клипы")) A.clearCol(c);
  if (mItem("Удалить", nullptr, false, COLS <= 1 ? "единственная колонка" : nullptr)) A.rmCol(c);
  if (mItem("Удалить все до", nullptr, false, c == 0 ? "это первая колонка" : nullptr)) for (int k = 0; k < c; k++) A.rmCol(0);
  if (mItem("Удалить все после", nullptr, false, c >= COLS - 1 ? "это последняя колонка" : nullptr)) while (COLS > c + 1) A.rmCol(COLS - 1);
  if (c < (int)COLM.size()) colorRow(COLM[size_t(c)].color);
}
bool selValid() { return A.selL >= 0 && A.selL < (int)A.layers.size() && A.selC >= 0 && A.selC < COLS; }
struct ClipBufIt { int dl, dc; Clip k; }; std::vector<ClipBufIt> clipBufM;  // несколько клипов: место относительно левого верхнего
/** Выделить все клипы текущей деки (Ctrl+A, как в Resolume). */
void selectAll() { mSel.clear(); for (int li = 0; li < (int)A.layers.size(); li++) for (int c = 0; c < COLS; c++) if (!A.layers[size_t(li)].cell(c).empty()) mSel.insert({li, c});
  if (!mSel.empty() && (!selValid() || !mSel.count({A.selL, A.selC}))) { A.selL = mSel.begin()->first; A.selC = mSel.begin()->second; } A.status = "Выделено клипов: " + std::to_string(mSel.size()); }
/** Удалить выделенные (Delete): играющие — стоп; закрытые слои не трогаем. */
void delSelected() { for (auto [li, c] : mSel) { if (li < 0 || li >= (int)A.layers.size() || c >= COLS) continue; Layer& L = A.layers[size_t(li)]; if (L.lock) continue; if (L.isLive(c)) A.stopLayer(li); L.cell(c) = Clip(); } mSel.clear(); }
void clipCopy(bool cut) {
  if (mSel.size() > 1) { int l0 = 1 << 30, c0 = 1 << 30; for (auto [li, c] : mSel) { l0 = std::min(l0, li); c0 = std::min(c0, c); } clipBufM.clear();
    for (auto [li, c] : mSel) if (li < (int)A.layers.size() && c < COLS && !A.layers[size_t(li)].cell(c).empty()) clipBufM.push_back({li - l0, c - c0, A.layers[size_t(li)].cell(c)});
    clipBufHas = !clipBufM.empty(); A.status = std::string(cut ? "Вырезано" : "Скопировано") + " клипов: " + std::to_string(clipBufM.size()); if (cut) delSelected(); return; }
  if (!selValid() || A.layers[size_t(A.selL)].cell(A.selC).empty()) return; clipBufM.clear(); clipBuf = A.layers[size_t(A.selL)].cell(A.selC); clipBufHas = true; if (cut) { if (A.layers[size_t(A.selL)].isLive(A.selC)) A.stopLayer(A.selL); A.layers[size_t(A.selL)].cell(A.selC) = Clip(); } }
void clipPaste() { if (!selValid() || !clipBufHas) return;
  if (!clipBufM.empty()) { { int need = 0; for (auto& it : clipBufM) need = std::max(need, A.selC + it.dc + 1); const int add = std::max(0, need - COLS); for (int k = 0; k < add; k++) A.insCol(COLS); if (add) A.status = "Добавлено колонок: " + std::to_string(add); }  // не хватает колонок — появляются сами
    mSel.clear(); int n = 0; for (auto& it : clipBufM) { const int li = A.selL + it.dl, c = A.selC + it.dc; if (li >= (int)A.layers.size() || c >= COLS || A.layers[size_t(li)].lock) continue; A.layers[size_t(li)].cell(c) = it.k; mSel.insert({li, c}); n++; }
    A.status = "Вставлено клипов: " + std::to_string(n) + (n < (int)clipBufM.size() ? " (не влезли: " + std::to_string(clipBufM.size() - n) + ")" : ""); return; }
  A.layers[size_t(A.selL)].cell(A.selC) = clipBuf; }
void clipMenu() {
  const bool has = selValid() && !A.layers[size_t(A.selL)].cell(A.selC).empty(); Clip* K = has ? &A.layers[size_t(A.selL)].cell(A.selC) : nullptr; const char* need = has ? nullptr : "сначала выбери клип";
  mHead(K ? (K->name.empty() ? ui::clipName(*K) : K->name) : "Клип не выбран");
  if (mMenu("Beat Snap", has)) { const char* n[] = {"Решает композиция", "Нет", "8 тактов", "4 такта", "2 такта", "1 такт", "½ такта", "¼ такта"}; const int v[] = {0, 1, 6, 5, 4, 3, 7, 2};  // как Resolume
    for (int i = 0; i < 8; i++) { if (i == 2) ImGui::Separator(); if (mItem(n[i], nullptr, K->snap == v[i])) K->snap = v[i]; } ImGui::EndMenu(); }
  if (mMenu("Транспорт", has && K->ndi.empty() && K->cam.empty())) { const char* n[] = {"Таймлайн", "BPM-синхро", "Таймкод (SMPTE)"}; for (int i = 0; i < 3; i++) if (mItem(n[i], nullptr, K->tmode == i)) K->tmode = i; ImGui::EndMenu(); }
  if (mMenu("Цель", has)) { if (mItem("Как в композиции", nullptr, K->tgt < 0)) K->tgt = -1; ImGui::Separator(); if (mItem("Выбранный слой", nullptr, K->tgt == 1)) K->tgt = 1; if (mItem("Свой слой", nullptr, K->tgt == 0)) K->tgt = 0; if (mItem("Свободный слой", nullptr, K->tgt == 2)) K->tgt = 2; ImGui::EndMenu(); }  // Active / Own / Free Layer
  if (mMenu("Стиль запуска", has)) { const char* n[] = {"Обычный", "Пианино", "Переключатель"}; for (int i = 0; i < 3; i++) if (mItem(n[i], nullptr, K->trig == i)) K->trig = i; ImGui::EndMenu(); }
  mItem("Fader Start", nullptr, false, "включается у слоя");
  if (mMenu("Игнорировать запуск колонкой", has)) { if (mItem("Решает слой", nullptr, !K->igncol)) K->igncol = false; if (mItem("Вкл", nullptr, K->igncol)) K->igncol = true; ImGui::EndMenu(); }
  ImGui::Separator();
  if (mMenu("Размер", has)) { const char* n[] = {"Заполнить (Fill)", "Вписать (Fit)", "Растянуть (Stretch)", "Исходный (Original)"}; const int v[] = {1, 0, 2, 3};  // как Resolume
    for (int k = 0; k < 4; k++) if (mItem(n[k], nullptr, K->fit == v[k])) { K->fit = v[k]; K->xf.scw = K->xf.sch = 1; }
    ImGui::Separator(); if (mItem("По ширине", nullptr, K->fit == 4)) { K->fit = 4; K->xf.scw = K->xf.sch = 1; } if (mItem("По высоте", nullptr, K->fit == 5)) { K->fit = 5; K->xf.scw = K->xf.sch = 1; } if (mItem("Решает слой", nullptr, K->fit < 0)) K->fit = -1; ImGui::EndMenu(); }
  if (has && K->media >= 0) { if (auto J = tcq::jobOf(K->media)) { char b[64]; snprintf(b, sizeof b, "Отменить перекодировку (%d %%)", int(J->pct)); if (mItem(b)) tcq::cancel(K->media); }
    else if (mMenu("Перекодировать для движка", !A.ffmpeg.empty())) { for (int i = 0; i < 4; i++) if (mItem(tcq::kFmtN[i])) tcq::start(K->media, i); ImGui::EndMenu(); } }
  if (mMenu("Миниатюра", has)) { if (mItem("Обновить (текущий кадр)", "Ctrl+Shift+T")) thumbFromFrame(); if (mItem("Загрузить из файла…")) { wchar_t fn[MAX_PATH] = L""; OPENFILENAMEW of = {}; of.lStructSize = sizeof of; of.hwndOwner = A.hwnd; of.lpstrFilter = L"Картинки\0*.png;*.jpg;*.jpeg;*.bmp;*.webp\0"; of.lpstrFile = fn; of.nMaxFile = MAX_PATH; of.Flags = OFN_FILEMUSTEXIST; if (GetOpenFileNameW(&of)) K->thumbF = u8(fn); } if (mItem("Сбросить", nullptr, false, K && !K->thumbF.empty() ? nullptr : "своей миниатюры нет")) K->thumbF.clear(); ImGui::EndMenu(); }
  ImGui::Separator();
  if (mItem("Постоянный (Persistent)", nullptr, K && K->pers, need)) K->pers = !K->pers;
  ImGui::Separator();
  if (mItem("Выделить все", "Ctrl+A")) selectAll();
  if (!mSel.empty() && mItem(("Снять выделение (" + std::to_string(mSel.size()) + ")").c_str(), "Esc")) mSel.clear();
  if (mItem("Вырезать", "Ctrl+X", false, need)) clipCopy(true);
  if (mItem("Копировать", "Ctrl+C", false, need)) clipCopy(false);
  if (mItem("Вставить", "Ctrl+V", false, !clipBufHas ? "буфер пуст" : !selValid() ? "выбери ячейку" : nullptr)) clipPaste();
  if (mItem("Копировать эффекты", nullptr, false, need)) { clipBuf = *K; clipBufHas = true; }
  if (mItem("Вставить эффекты", nullptr, false, !clipBufHas ? "буфер пуст" : need)) K->fx = clipBuf.fx;
  if (mItem("Переименовать", nullptr, false, need)) { const int l = A.selL, c = A.selC; askName("Имя клипа", K->name.empty() ? ui::clipName(*K) : K->name, [l, c](const std::string& n) { if (l < (int)A.layers.size()) A.layers[size_t(l)].cell(c).name = n; }); }
  ImGui::Separator();
  if (mItem("Очистить", "Del", false, need)) { if (A.layers[size_t(A.selL)].isLive(A.selC)) A.stopLayer(A.selL); *K = Clip(); return; }
  ImGui::Separator();
  { auto m = K && K->media >= 0 ? A.byId(K->media) : nullptr;
    if (mItem("Показать в Проводнике", nullptr, false, !m ? "это не файл" : nullptr)) ShellExecuteW(nullptr, L"open", L"explorer.exe", (L"/select,\"" + m->path + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
    if (mItem("Показать в браузере файлов", nullptr, false, need)) { if (m) { const size_t sl = m->path.find_last_of(L"\\/"); if (sl != std::wstring::npos) fCur = m->path.substr(0, sl); } ui::tabRB = K->media >= 0 ? 2 : 4; } }
  if (mItem("Убрать видео", nullptr, K && K->noV, need)) K->noV = !K->noV;
  if (mItem("Убрать звук", nullptr, K && K->noA, need)) K->noA = !K->noA;
  ImGui::Separator();
  if (mItem("Снимок")) snapshot(); if (mItem("Рендер в файл…")) tabRB = 7;  /* запись выхода в файл — вкладка «Запись» */
  ImGui::Separator();
  if (mItem("Новый источник")) ui::tabRB = 4;
  if (mItem("Новый эффект")) ui::tabRB = 3;
  if (K) colorRow(K->color);
}
/** Контекстное меню ячейки как в 1.0.x: у клипа — запуск, таймкод, стоп слоя, маршрутизатор и меню «Клип»; у пустой — вставить, источник, файл, добавить файлы. */
/** Режим назначения (клавиатура / MIDI), правый щелчок по цели — как в Resolume: только «Убрать ярлык» и «Дублировать ярлык». */
bool scMatch(const Bind& b, int tg, int li, int c, const std::string& key) { const bool mode = (learnMode == 1 && b.in == 0) || (learnMode == 2 && (b.in == 1 || b.in == 2)) || (learnMode == 3 && b.in == 3) || (learnMode == 4 && b.in == 4);
  if (!mode || b.tg != tg) return false; if (tg == 2) return b.key == key; if (tg == 1) return b.col == c; if (tg == 3) return b.li == li; return b.li == li && b.col == c; }
std::string oscAddrFor(const Bind& b); void ui_learnParam(const std::string& key, float mn, float mx);
void shortcutItems(int tg, int li, int c, const std::string& key, float mn, float mx) { int n = 0, first = -1; for (int i = 0; i < (int)BINDS.size(); i++) if (scMatch(BINDS[size_t(i)], tg, li, c, key)) { if (first < 0) first = i; n++; }
  mHead(n ? ("Ярлык: " + bindInName(BINDS[size_t(first)]) + (n > 1 ? " и ещё " + std::to_string(n - 1) : "")).c_str() : "Ярлыка нет");
  auto pick = [&] { if (tg == 2) ::ui_learnParam(key, mn, mx); else learnPick(tg, li, c); };
  if (learnMode >= 3) {  // OSC и DMX — как Resolume: ярлык создаётся из меню (OSC — адрес этого элемента, DMX — следующий свободный канал)
    if (mItem(learnMode == 3 ? "Создать ярлык (адрес OSC)" : "Создать ярлык (следующий канал DMX)")) { pick(); createBindHere(); }
    if (learnMode == 3 && mItem("Копировать адрес OSC")) { Bind t; t.tg = tg; t.li = li; t.col = c; t.key = key; const std::string ad = oscAddrFor(t); ImGui::SetClipboardText(ad.c_str()); A.status = "Скопировано: " + ad; }
    ImGui::Separator(); }
  if (mItem("Убрать ярлык", nullptr, false, n ? nullptr : learnMode >= 3 ? "сначала создай ярлык" : "щёлкни цель и нажми клавишу")) { BINDS.erase(std::remove_if(BINDS.begin(), BINDS.end(), [&](const Bind& b) { return scMatch(b, tg, li, c, key); }), BINDS.end()); saveSettings(); A.status = "Ярлык убран"; }
  if (mItem("Дублировать ярлык", nullptr, false, n ? nullptr : "сначала назначь ярлык")) { BINDS.push_back(BINDS[size_t(first)]); gDupBind = (int)BINDS.size() - 1; learnHas = false; A.status = "Дублирование: щёлкни, чем ещё будет управлять «" + bindInName(BINDS.back()) + "»"; } }
std::string gLrnKey; float gLrnMn = 0, gLrnMx = 1; bool gLrnOpen = false;
void learnCtxParam(const std::string& key, float mn, float mx) { gLrnKey = key; gLrnMn = mn; gLrnMx = mx; gLrnOpen = true; }
void learnCtxFrame() { if (gLrnOpen) { ImGui::OpenPopup("##lrnctx"); gLrnOpen = false; } if (MenuSt ms; ImGui::BeginPopup("##lrnctx")) { shortcutItems(2, 0, 0, gLrnKey, gLrnMn, gLrnMx); ImGui::EndPopup(); } }
void cellMenu(int li, int c) {
  if (learnMode) { shortcutItems(0, li, c, ""); return; }
  if (li < 0 || li >= (int)A.layers.size()) return; Layer& L = A.layers[size_t(li)]; Clip& K = L.cell(c); const char* lk = L.lock ? "слой заблокирован" : nullptr;
  if (!K.empty()) {
    if (mItem("Запустить")) A.trigger(li, c);
    if (mMenu("Запуск по таймкоду")) { if (mItem(K.tcOn ? ("Выключить (" + K.tcv + ")").c_str() : "Включить", nullptr, K.tcOn)) K.tcOn = !K.tcOn;
      if (mItem(("Поставить на текущий " + tcStr(tcNow())).c_str())) { K.tcOn = true; K.tcv = tcStr(tcNow()); }
      if (mItem("Задать таймкод…")) askName("Таймкод клипа (ЧЧ:ММ:СС:КК)", K.tcv, [li, c](const std::string& v) { if (li < (int)A.layers.size() && tcx::parse(v, tcFpsV()) >= 0) { Clip& X = A.layers[size_t(li)].cell(c); X.tcOn = true; X.tcv = v; } });
      ImGui::EndMenu(); }
    if (mItem("Остановить слой", nullptr, false, L.active < 0 ? "слой пуст" : nullptr)) A.stopLayer(li);
    if (mMenu("Повторить эту ячейку маршрутизатором")) { for (int l2 = 0; l2 < (int)A.layers.size(); l2++) { if (l2 == li) continue; std::string t = "в " + A.layers[size_t(l2)].name + ", та же колонка";
        if (mItem(t.c_str(), nullptr, false, A.layers[size_t(l2)].lock ? "слой заблокирован" : nullptr)) { Clip& R = A.layers[size_t(l2)].cell(c); R = Clip(); R.rtr = 1; R.rtL = li; R.rtC = c; R.name = "→ " + ui::clipName(K); A.selL = l2; A.selC = c; } }
      ImGui::EndMenu(); }
    ImGui::Separator(); clipMenu(); return; }
  mHead(L.name + " · " + colName(c));
  if (mItem("Вставить", "Ctrl+V", false, lk ? lk : !clipBufHas ? "буфер пуст" : nullptr)) { A.selL = li; A.selC = c; clipPaste(); }
  ImGui::Separator();
  if (mMenu("Поставить источник", !L.lock)) {
    for (int g = 0; g < m2::kGenN; g++) { if (mItem(m2::kGen[g].n)) pnl::putGenCell(li, c, g, -1); auto pr = splitOpt(m2::kGen[g].pre); for (int k = 0; k < (int)pr.size(); k++) { std::string t = std::string(m2::kGen[g].n) + " › " + pr[size_t(k)].first; if (mItem(t.c_str())) pnl::putGenCell(li, c, g, k); } }
    for (int k = 0; k < cg::N; k++) if (mItem(cg::kG[k].n)) pnl::putCgenCell(li, c, k);
    ImGui::Separator(); if (mItem("Видеомаршрутизатор")) { K = Clip(); K.rtr = 0; K.rtL = li > 0 ? li - 1 : std::min(1, (int)A.layers.size() - 1); A.selL = li; A.selC = c; }
    ImGui::EndMenu(); }
  { std::vector<std::shared_ptr<Media>> ml; { std::lock_guard<std::mutex> g(A.mm); ml = A.media; }
    if (mMenu("Поставить файл из медиатеки", !L.lock && !ml.empty())) { for (auto& m : ml) if (mItem(m->name.c_str())) { K = Clip(); K.media = m->id; A.selL = li; A.selC = c; } ImGui::EndMenu(); }
    if (ml.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("медиатека пуста"); }
  if (mItem("Добавить файлы…", nullptr, false, lk)) { fileTo[0] = li; fileTo[1] = c; openFiles(); }
}
/** Окно ввода имени (askName): Enter — принять, Esc — отмена. */
void askNameFrame() {
  if (askOpen) { ImGui::OpenPopup("##askname"); askOpen = false; }
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(.5f, .5f));
  if (sk::dlgBegin("##askname", askTitle.c_str(), "Enter — сохранить, Esc — отмена", 420)) {
    char b[160]; snprintf(b, sizeof b, "%s", askBuf.c_str()); ImGui::SetNextItemWidth(-1); if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::PushStyleColor(ImGuiCol_Border, sk::V(0x2b5fd0)); ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1);
    const bool enter = ImGui::InputText("##n", b, sizeof b, ImGuiInputTextFlags_EnterReturnsTrue); askBuf = b; ImGui::PopStyleVar(); ImGui::PopStyleColor();
    sk::dlgRight(100 + 120 + 10); const bool no = sk::dlgButton("Отмена", false, 100) || ImGui::IsKeyPressed(ImGuiKey_Escape); ImGui::SameLine(); const bool ok = sk::dlgButton("OK", true, 120) || enter;
    if (ok && !askBuf.empty() && askDo) { askDo(askBuf); askDo = nullptr; ImGui::CloseCurrentPopup(); } else if (no) { askDo = nullptr; ImGui::CloseCurrentPopup(); }
    sk::dlgEnd(); }
}
inline bool bindsOpen = false;
// ───────── окно «Настройки»: таймкод (LTC, MTC, Art-Net с выбором карты, порта, фильтра и индикатором) ─────────
std::atomic<int> fwState{-1};  // −1 не проверяли, 0 правила нет, 1 есть, 2 проверка
void fwCheck() { fwState = 2; std::thread([] { const std::string o = runCapture(L"netsh advfirewall firewall show rule name=\"Mediaserver2 Art-Net\"", 5000); fwState = o.find("6454") != std::string::npos || o.find(std::to_string(TCS.artPort)) != std::string::npos ? 1 : 0; }).detach(); }
void fwAllow() {
  wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
  const std::wstring args = L"advfirewall firewall add rule name=\"Mediaserver2 Art-Net\" dir=in action=allow protocol=UDP localport=" + std::to_wstring(TCS.artPort) + L" profile=any";
  SHELLEXECUTEINFOW se = {}; se.cbSize = sizeof se; se.fMask = SEE_MASK_NOCLOSEPROCESS; se.hwnd = A.hwnd; se.lpVerb = L"runas"; se.lpFile = L"netsh.exe"; se.lpParameters = args.c_str(); se.nShow = SW_HIDE;
  if (ShellExecuteExW(&se) && se.hProcess) { WaitForSingleObject(se.hProcess, 10000); CloseHandle(se.hProcess); A.status = "Брандмауэр: приём UDP " + std::to_string(TCS.artPort) + " разрешён"; } else A.status = "Брандмауэр: разрешение не дано";
  fwCheck();
}
void prefsRow(const char* l) { ImGui::AlignTextToFramePadding(); ImGui::TextColored(ImVec4(0.75f, 0.78f, 0.82f, 1), "%s", l); ImGui::SameLine(190); ImGui::SetNextItemWidth(300); }
// ───────── «Настройки» как в 1.0.18: слева разделы, справа синяя полоса с названием и строки ─────────
void prefsHd(const char* h) { ImGui::Dummy(ImVec2(0, 4)); ImGui::PushFont(sk::F.f13b, sk::F.f13b->LegacySize); ImGui::TextColored(ImVec4(.9f, .91f, .93f, 1), "%s", h); ImGui::PopFont(); }
void prefsHint(const char* h) { ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(.5f, .53f, .56f, 1)); ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 460); ImGui::TextUnformatted(h); ImGui::PopTextWrapPos(); ImGui::PopStyleColor(); }
bool prefsCombo(const char* id, std::string& cur, const std::vector<std::pair<std::string, std::string>>& ds, const char* def) {
  std::string nm = def; for (auto& d : ds) if (d.first == cur) nm = d.second; bool ch = false; ImGui::SetNextItemWidth(380);
  if (ImGui::BeginCombo(id, nm.c_str())) { if (ImGui::Selectable(def, cur.empty())) { cur.clear(); ch = true; } for (auto& d : ds) if (ImGui::Selectable(d.second.c_str(), d.first == cur)) { cur = d.first; ch = true; } ImGui::EndCombo(); }
  return ch; }
void prefsGeneral() {
  prefsHd("Масштаб интерфейса"); { const int v[] = {0, 80, 90, 100, 110, 125, 150, 175, 200}; char cur[48]; snprintf(cur, sizeof cur, "Как в Windows (%d %%)", int(std::max(1.f, A.hwnd ? ImGui_ImplWin32_GetDpiScaleForHwnd(A.hwnd) : 1.f) * 100 + .5f));
    auto nm = [&](int z) { static char b[48]; if (!z) return (const char*)cur; snprintf(b, sizeof b, "%d %%", z); return (const char*)b; }; ImGui::SetNextItemWidth(260);
    if (ImGui::BeginCombo("##zoom", nm(prefZoom))) { for (int z : v) if (ImGui::Selectable(nm(z), z == prefZoom)) { prefZoom = z; saveSettings(); } ImGui::EndCombo(); } }
  prefsHint("Весь интерфейс крупнее или мельче: текст остаётся чётким, ничего не наезжает.");
  prefsHd("Автосохранение"); { const int v[] = {0, 1, 5, 15}; const char* n[] = {"Выключено", "Каждую минуту", "Каждые 5 минут", "Каждые 15 минут"}; int k = 0; for (int i = 0; i < 4; i++) if (v[i] == prefAuto) k = i; ImGui::SetNextItemWidth(260); if (ImGui::Combo("##auto", &k, n, 4)) { prefAuto = v[k]; saveSettings(); } }
  prefsHint("Пишет в последнюю сохранённую композицию (Ctrl+S).");
  prefsHd("Смещение старта клипа"); { ImGui::SetNextItemWidth(300); ImGui::SliderInt("##cso", &prefCso, 0, 500, "%d мс"); if (ImGui::IsItemDeactivatedAfterEdit()) saveSettings(); }
  prefsHint("Когда клипы запускаются по MIDI или OSC, бывает задержка. Со смещением клип начнётся чуть дальше и попадёт в такт.");
  prefsHd("Синхронизация"); if (ImGui::Checkbox("Синхронизировать клипы в колонке", &prefColSync)) { if (!prefColSync) A.csync.col = -1; saveSettings(); }
  prefsHint("Выключи — и общий старт колонки не работает нигде, даже где он включён в свойствах колонки.");
  prefsHd("Новая композиция"); if (ImGui::Checkbox("Спрашивать перед «Новая композиция»", &prefConfirmNew)) saveSettings();
}
void prefsVideo() {
  prefsHd("Обработка кадра"); { static std::string gpu; if (gpu.empty()) { ComPtr<IDXGIDevice> dd; ComPtr<IDXGIAdapter> ad; DXGI_ADAPTER_DESC ds = {}; if (SUCCEEDED(A.dev.As(&dd)) && SUCCEEDED(dd->GetAdapter(&ad))) ad->GetDesc(&ds); gpu = u8(ds.Description); if (gpu.empty()) gpu = "—"; }
    ImGui::Text("Видеокарта (Direct3D 11): %s", gpu.c_str()); }
  prefsHint("Весь кадр собирает видеокарта: клипы, эффекты, маски, экраны и слайсы — в одном конвейере C++.");
  prefsHd("Синхронизация с экраном"); if (ImGui::Checkbox("Менять кадры строго по обновлениям экрана (vsync)", &prefVsync)) saveSettings();
  prefsHint("Когда частоты кратны (60/60, 50/25, 60/30) — без дрожания. Выключите только для проверки производительности.");
  prefsHd("Композиция"); ImGui::Text("%d × %d", A.cmp.W, A.cmp.H); prefsHint("Размер меняется в свойствах композиции.");
}
void prefsAudio() {
  static std::vector<std::pair<std::string, std::string>> outs, ins; static double t = -10; if (ImGui::GetTime() - t > 3) { outs = ms::AudioOut::devices(); ins = ms::LineIn::devices(); t = ImGui::GetTime(); }
  prefsHd("Вывод звука"); if (prefsCombo("##aout", audioDevId, outs, "Устройство по умолчанию")) { A.aout.stop(); if (!A.aout.start(audioDevId)) A.status = "Звук: " + A.aout.err; saveSettings(); }
  prefsHint(A.aout.running() ? "Звук клипов играет движок C++ (WASAPI, точно по кадру)." : "Звуковая карта не открыта.");
  prefsHd("NDI®"); { const bool lib = ms::ndi::Lib::get().ok(); bool on = NOUT.on; ImGui::BeginDisabled(!lib); if (ImGui::Checkbox("Выход NDI: композиция со звуком", &on)) { if (on) { if (!NOUT.start(ndiName, 60)) A.status = "NDI: " + NOUT.err; } else NOUT.stop(); } ImGui::EndDisabled();
    char b[64]; snprintf(b, sizeof b, "%s", ndiName.c_str()); ImGui::SetNextItemWidth(260); if (ImGui::InputText("##ndn", b, sizeof b, ImGuiInputTextFlags_EnterReturnsTrue) && *b) { ndiName = b; if (NOUT.on) { NOUT.stop(); NOUT.start(ndiName, 60); } }
    prefsHint(lib ? "Приём — источник «NDI» в «Источниках». NDI® — товарный знак Vizrt NDI AB." : "Библиотека NDI не найдена — поставьте NDI Runtime."); }
  prefsHd("Вход таймкода LTC"); if (prefsCombo("##ltc2", TCS.ltcDev, ins, "Вход по умолчанию")) { tcStarted = -1; saveSettings(); }
  prefsHd("Вход FFT (звук для эффектов)"); if (prefsCombo("##fft", fftDev, ins, "Вход по умолчанию")) { if (LIN.wantFft && TCS.src != 3) { LIN.stop(); LIN.wantFft = false; } saveSettings(); }
  prefsHd("Частота кадров SMPTE"); { static const char* fp[] = {"24", "25", "30"}; ImGui::SetNextItemWidth(120); if (ImGui::Combo("##fps2", &TCS.fps, fp, 3)) saveSettings(); }
  prefsHd("Усиление FFT"); { float g = LIN.gain * 100; ImGui::SetNextItemWidth(300); if (ImGui::SliderFloat("##fg", &g, 0, 400, "%.0f %%")) LIN.gain = g / 100; }
}
void prefsMidi() {
  prefsHd("MIDI-устройства"); ImGui::SameLine(); if (ImGui::SmallButton("Обновить")) { midiScanT = -100; MIDIS.clear(); }
  { const auto ds = tcx::MidiIn::devices(); ImGui::BeginChild("md", ImVec2(460, 0), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_FrameStyle);
    if (ds.empty()) ImGui::TextDisabled("%s", midiErr.empty() ? "Устройств нет" : midiErr.c_str()); for (auto& d : ds) { ImGui::TextUnformatted(d.c_str()); ImGui::SameLine(380); ImGui::TextDisabled("вход"); } ImGui::EndChild(); }
  prefsHd("Ярлыки"); if (ImGui::Button("Назначить MIDI")) { ui::setLearn(2); } ImGui::SameLine(); if (ImGui::Button("Назначить клавиши")) { ui::setLearn(1); } ImGui::SameLine(); if (ImGui::Button("Все ярлыки…")) ui::setLearn(learnMode ? learnMode : 1);
  prefsHint("Назначение: нажми на элемент интерфейса, затем на клавишу пульта или клавиатуры.");
}
void prefsOsc() {
  { static std::vector<tcx::Nic> ns; static double t = -10; if (ImGui::GetTime() - t > 3) { ns = tcx::nics(); t = ImGui::GetTime(); } std::string ips; for (auto& n : ns) ips += (ips.empty() ? "" : ", ") + n.ip; ImGui::Text("IP-адрес: %s", ips.empty() ? "—" : ips.c_str()); }
  prefsHd("Вход OSC"); if (ImGui::Checkbox("Принимать OSC", &oscOn)) { OSCRX.stop(); saveSettings(); }
  prefsHd("Порт входа"); { int pt = oscPort; ImGui::SetNextItemWidth(120); if (ImGui::InputInt("##op", &pt, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue) && pt > 0 && pt < 65536) { oscPort = pt; OSCRX.stop(); saveSettings(); } }
  if (!OSCRX.err.empty()) ImGui::TextColored(ImVec4(1, .55f, .55f, 1), "%s", OSCRX.err.c_str());
  prefsHd("Выход OSC"); if (ImGui::Checkbox("Выход OSC", &oscOutOn)) saveSettings(); prefsHint("Программа сообщает, какой клип и колонка запущены, — кнопки на пульте горят.");
  prefsHd("Адрес выхода"); { char b[64]; snprintf(b, sizeof b, "%s", oscOutHost.c_str()); ImGui::SetNextItemWidth(200); if (ImGui::InputText("##oh", b, sizeof b, ImGuiInputTextFlags_EnterReturnsTrue)) { oscOutHost = *b ? b : "127.0.0.1"; saveSettings(); } }
  prefsHd("Порт выхода"); { int pt = oscOutPort; ImGui::SetNextItemWidth(120); if (ImGui::InputInt("##oop", &pt, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue) && pt > 0 && pt < 65536) { oscOutPort = pt; saveSettings(); } }
  if (oscOutOn) ImGui::TextDisabled("Отправлено сообщений: %lld", oscOutN);
  prefsHd("Ярлыки OSC"); if (ImGui::Button("Назначить OSC")) { ui::setLearn(3); } ImGui::SameLine(); if (ImGui::Button("Все ярлыки…")) ui::setLearn(learnMode ? learnMode : 1);
  prefsHint("Без назначений работают адреса как у Resolume: /composition/columns/N/connect, /composition/layers/N/clips/M/connect, /composition/layers/N/video/opacity, /composition/layers/N/clear, /composition/master, /composition/crossfader/phase, /composition/disconnectall, /composition/connectnextcolumn.");
  prefsHd("Монитор"); ImGui::BeginChild("om", ImVec2(0, 200), ImGuiChildFlags_FrameStyle); if (oscLog.empty()) ImGui::TextDisabled("Сообщений пока нет"); for (auto& l : oscLog) ImGui::TextUnformatted(l.c_str()); ImGui::EndChild();
}
void prefsTc() {

        prefsRow("Источник"); if (ImGui::Combo("##src", &TCS.src, kTcSrc, 5)) saveSettings();
        prefsRow("Частота кадров"); { static const char* fp[] = {"24", "25", "30"}; ImGui::SetNextItemWidth(90); ImGui::Combo("##fps", &TCS.fps, fp, 3); }
        prefsRow("Сейчас"); { const bool ext = tcExt(), live = ext && XC.live(); ImGui::PushFont(sk::F.mono15, sk::F.mono15->LegacySize); ImGui::TextColored(ImVec4(1, .82f, .54f, 1), "%s", tcStr(tcNow()).c_str()); ImGui::PopFont();
          ImGui::SameLine(); if (ext) ImGui::TextColored(live ? ImVec4(.2f, .85f, .5f, 1) : ImVec4(1, .4f, .4f, 1), live ? "● сигнал есть" : "● сигнала нет"); }
        if (!tcErr.empty()) { prefsRow(""); ImGui::TextColored(ImVec4(1, .45f, .4f, 1), "%s", tcErr.c_str()); }
        ImGui::Dummy(ImVec2(0, 4));
        if (TCS.src == 3) { ImGui::SeparatorText("LTC — звуковой вход");
          auto ds = ms::LineIn::devices(); std::string cur = "Вход по умолчанию"; for (auto& d : ds) if (d.first == TCS.ltcDev) cur = d.second;
          prefsRow("Вход"); if (ImGui::BeginCombo("##ltc", cur.c_str())) { if (ImGui::Selectable("Вход по умолчанию", TCS.ltcDev.empty())) { TCS.ltcDev.clear(); tcStarted = -1; saveSettings(); }
              for (auto& d : ds) if (ImGui::Selectable(d.second.c_str(), d.first == TCS.ltcDev)) { TCS.ltcDev = d.first; tcStarted = -1; saveSettings(); } ImGui::EndCombo(); }
          { std::lock_guard<std::mutex> l(LIN.m); prefsRow("Состояние"); ImGui::Text("%s · кадров %llu · битых %d", LIN.running() ? LIN.dev.c_str() : "вход не открыт", (unsigned long long)LIN.ltcSeq, LIN.ltcBad); } }
        if (TCS.src == 2) { ImGui::SeparatorText("MTC — MIDI-вход");
          auto ds = tcx::MidiIn::devices(); prefsRow("Вход"); if (ImGui::BeginCombo("##mtc", TCS.mtcDev.empty() ? "Первый MIDI-вход" : TCS.mtcDev.c_str())) {
            if (ImGui::Selectable("Первый MIDI-вход", TCS.mtcDev.empty())) { TCS.mtcDev.clear(); tcStarted = -1; saveSettings(); }
            for (auto& d : ds) if (ImGui::Selectable(d.c_str(), d == TCS.mtcDev)) { TCS.mtcDev = d; tcStarted = -1; saveSettings(); } ImGui::EndCombo(); }
          prefsRow("Состояние"); { std::string d = "вход не открыт"; for (auto& m : MIDIS) if (m->mtc) d = m->dev; ImGui::Text("%s · четвертькадров %llu", d.c_str(), (unsigned long long)midiQf()); } }
        if (true) { ImGui::SeparatorText("Art-Net Timecode (OpTimeCode)");
          static std::vector<tcx::Nic> ns; static double nsT = -10; if (ImGui::GetTime() - nsT > 3) { ns = tcx::nics(); nsT = ImGui::GetTime(); }
          std::string cur = TCS.artIp.empty() ? std::string("Все сетевые карты") : TCS.artIp; for (auto& n : ns) if (n.ip == TCS.artIp) cur = n.ip + " — " + n.name;
          prefsRow("Сетевая карта"); if (ImGui::BeginCombo("##aip", cur.c_str())) { if (ImGui::Selectable("Все сетевые карты", TCS.artIp.empty())) { TCS.artIp.clear(); tcStarted = -1; saveSettings(); }
              if (ImGui::Selectable("127.0.0.1 — этот компьютер (локально)", TCS.artIp == "127.0.0.1")) { TCS.artIp = "127.0.0.1"; tcStarted = -1; saveSettings(); }
              for (auto& n : ns) { const std::string t = n.ip + " — " + n.name; if (ImGui::Selectable(t.c_str(), n.ip == TCS.artIp)) { TCS.artIp = n.ip; tcStarted = -1; saveSettings(); } } ImGui::EndCombo(); }
          prefsRow("Порт UDP"); { int pt = TCS.artPort; ImGui::SetNextItemWidth(120); if (ImGui::InputInt("##apt", &pt, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue) && pt > 0 && pt < 65536) { TCS.artPort = pt; tcStarted = -1; saveSettings(); } ImGui::SameLine(); ImGui::TextDisabled("стандарт Art-Net — 6454"); }
          prefsRow("Принимать от"); { char b[64]; snprintf(b, sizeof b, "%s", TCS.artFrom.c_str()); if (ImGui::InputTextWithHint("##afr", "любой адрес", b, sizeof b, ImGuiInputTextFlags_EnterReturnsTrue)) { TCS.artFrom = b; tcStarted = -1; saveSettings(); } }
          if (TCS.src == 4) {
            std::string bd, err, lf, lt; double lT; int ty; { std::lock_guard<std::mutex> l(ART.m); bd = ART.bound; err = ART.err; lf = ART.lastFrom; lt = ART.lastTc; lT = ART.lastT; ty = ART.lastType; }
            prefsRow("Приём"); if (!err.empty()) ImGui::TextColored(ImVec4(1, .45f, .4f, 1), "%s", err.c_str()); else ImGui::TextColored(ImVec4(.2f, .85f, .5f, 1), "слушаю %s", bd.c_str());
            prefsRow("Опросов ArtPoll"); ImGui::Text("%llu — отвечаю «VL Mediaserver 2» (видно пультам и «Генератору таймкода»)", (unsigned long long)ART.polls.load());
            prefsRow("Пакетов"); ImGui::Text("UDP %llu · Art-Net %llu · таймкод %llu%s", (unsigned long long)ART.pk.load(), (unsigned long long)ART.art.load(), (unsigned long long)ART.tc.load(), ART.skipped ? (" · отброшено фильтром " + std::to_string(ART.skipped.load())).c_str() : "");
            prefsRow("Последний"); if (lt.empty()) ImGui::TextDisabled("таймкода ещё не было"); else { static const char* tn[] = {"24", "25", "29.97 df", "30"}; ImGui::Text("%s · %s fps · от %s · %.1f с назад", lt.c_str(), tn[std::max(0, std::min(3, ty))], lf.c_str(), tcx::nowS() - lT); }
            if (ART.pk == 0 && err.empty()) { ImGui::Dummy(ImVec2(0, 2)); ImGui::TextWrapped("Пакетов нет совсем. Проверьте: адрес, куда шлёт генератор (ниже — адреса этого компьютера), брандмауэр Windows и что генератор включён на Art-Net."); }
            else if (ART.art > 0 && ART.tc == 0) ImGui::TextWrapped("Art-Net приходит, но без таймкода (только DMX или опрос). Включите в генераторе/пульте отправку Art-Net Timecode.");
            else if (ART.skipped > 0 && ART.tc == 0) ImGui::TextWrapped("Таймкод приходит от другого адреса — очистите «Принимать от» или укажите адрес отправителя.");
          }
          ImGui::Dummy(ImVec2(0, 4)); ImGui::TextColored(ImVec4(0.75f, 0.78f, 0.82f, 1), "Куда слать таймкод на этот компьютер:");
          for (auto& n : ns) ImGui::BulletText("%s — на адрес %s или широковещательно %s", n.name.c_str(), n.ip.c_str(), n.bcast.c_str());
          ImGui::BulletText("С этого же компьютера — 127.0.0.1");
          ImGui::TextDisabled("2.255.255.255 доходит, только если у этого компьютера есть адрес 2.x.x.x.");
          ImGui::Dummy(ImVec2(0, 4));
          if (fwState < 0) fwCheck();
          prefsRow("Брандмауэр Windows"); if (fwState == 1) ImGui::TextColored(ImVec4(.2f, .85f, .5f, 1), "приём UDP %d разрешён", TCS.artPort); else if (fwState == 2) ImGui::TextDisabled("проверяю…"); else ImGui::TextColored(ImVec4(1, .75f, .3f, 1), "правила нет — с других компьютеров пакеты могут не доходить");
          if (fwState != 1) { prefsRow(""); if (ImGui::Button("Разрешить приём в брандмауэре…")) std::thread(fwAllow).detach(); ImGui::SameLine(); ImGui::TextDisabled("Windows спросит разрешение администратора"); }
        }
        
}
void prefsDmx() {

        ImGui::TextDisabled("Входы DMX — как у Resolume: свой протокол, вселенная (Art-Net: сеть · подсеть · вселенная), смещение каналов.");
        int del = -1; bool ch = false;
        for (int i = 0; i < (int)DMXI.size(); i++) { DmxIn& d = DMXI[size_t(i)]; ImGui::PushID(i); ImGui::SeparatorText(("Вход " + std::to_string(i + 1)).c_str());
          ch |= ImGui::Checkbox("Включён", &d.on); ImGui::SameLine(); static const char* pr[] = {"Art-Net", "sACN (E1.31)"}; ImGui::SetNextItemWidth(140); ch |= ImGui::Combo("##p", &d.proto, pr, 2);
          if (d.proto == 0) { ImGui::SameLine(); ImGui::SetNextItemWidth(70); ch |= ImGui::InputInt("сеть", &d.net, 0); ImGui::SameLine(); ImGui::SetNextItemWidth(60); ch |= ImGui::InputInt("подсеть", &d.sub, 0); ImGui::SameLine(); ImGui::SetNextItemWidth(60); ch |= ImGui::InputInt("вселенная", &d.uni, 0); d.net = std::max(0, std::min(127, d.net)); d.sub = std::max(0, std::min(15, d.sub)); d.uni = std::max(0, std::min(15, d.uni)); }
          else { ImGui::SameLine(); ImGui::SetNextItemWidth(90); ch |= ImGui::InputInt("вселенная", &d.uni, 0); d.uni = std::max(1, std::min(63999, d.uni)); }
          ImGui::SameLine(); ImGui::SetNextItemWidth(70); ch |= ImGui::InputInt("смещение", &d.off, 0); d.off = std::max(0, std::min(511, d.off)); ImGui::SameLine(); if (ImGui::SmallButton("Удалить")) del = i;
          // монитор: первые 32 канала
          const ImVec2 p0 = ImGui::GetCursorScreenPos(); ImDrawList* dl = ImGui::GetWindowDrawList(); bool any = false;
          for (int c = 0; c < 32; c++) { const int v = dmxVal(i, c + 1); any |= v >= 0; const ImVec2 a(p0.x + c * 20, p0.y), b(a.x + 17, a.y + 26); dl->AddRectFilled(a, b, IM_COL32(12, 12, 12, 255), 2);
            if (v > 0) dl->AddRectFilled(ImVec2(a.x, b.y - 26 * v / 255.f), b, IM_COL32(74, 144, 232, 255), 2); }
          ImGui::Dummy(ImVec2(32 * 20, 28)); if (!any) ImGui::TextDisabled("DMX пока не приходил");
          ImGui::PopID(); }
        if (del >= 0) { DMXI.erase(DMXI.begin() + del); ch = true; }
        if (ImGui::Button("Новый вход")) { DMXI.push_back(DmxIn()); ch = true; }
        ImGui::SameLine(); if (ImGui::Button("Назначить DMX")) { ui::setLearn(4); }
        ImGui::SameLine(); ImGui::TextDisabled("Art-Net DMX: пакетов %llu · sACN: %llu%s", (unsigned long long)ART.dmxN.load(), (unsigned long long)SACN.n.load(), SACN.err.empty() ? "" : (" · " + SACN.err).c_str());
        ImGui::TextWrapped("Кликни ползунок или клип, потом сдвинь фейдер на пульте. Ползунок идёт за каналом (0–255), клип и кнопка срабатывают, когда канал переходит 50%.");
        if (ch) { dmxApply(); saveSettings(); }
        
}
void prefsMedia() {
  prefsHd("ffmpeg"); ImGui::TextUnformatted(A.ffmpeg.empty() ? "не найден — видео не DXV/HAP, камеры и запись не работают" : A.ffmpeg.c_str());
  prefsHint("Нужен для H.264/ProRes, камер и записи. DXV и HAP играет движок сам.");
  prefsHd("Папка записи"); ImGui::TextUnformatted(u8(recDir()).c_str()); ImGui::SameLine(); if (ImGui::SmallButton("Открыть")) ShellExecuteW(nullptr, L"open", recDir().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
  prefsHd("Медиатека"); ImGui::Text("Файлов: %d", (int)A.media.size());
}
void prefsDefaults() {
  prefsHd("Транспорт новых клипов"); { const char* n[] = {"Таймлайн", "BPM-синхро", "Таймкод (SMPTE)"}; ImGui::SetNextItemWidth(260); if (ImGui::Combo("##dtm", &gDefTmode, n, 3)) saveSettings(); }
  prefsHd("Стиль запуска новых клипов"); { const char* n[] = {"Обычный", "Пианино", "Переключатель"}; ImGui::SetNextItemWidth(260); ImGui::Combo("##dt", &A.cmp.deftrig, n, 3); }
  prefsHd("Цель клипа (для всех клипов)"); { const char* n[] = {"Свой слой", "Выбранный слой", "Свободный слой"}; ImGui::SetNextItemWidth(260); ImGui::Combo("##dg", &A.cmp.deftgt, n, 3); }
  prefsHd("Наложение новых слоёв"); { ImGui::SetNextItemWidth(260); if (ImGui::Combo("##db", &defBlend, kBlend, kBlendN)) saveSettings(); }
  prefsHd("Переход новых слоёв"); { const char* n[] = {"Резкий", "Плавный"}; ImGui::SetNextItemWidth(160); if (ImGui::Combo("##dtr", &defTrans, n, 2)) saveSettings(); ImGui::SameLine(); float ms = defTdur * 1000; ImGui::SetNextItemWidth(220); if (ImGui::SliderFloat("##dtd", &ms, 0, 5000, "%.0f мс")) defTdur = ms / 1000; if (ImGui::IsItemDeactivatedAfterEdit()) saveSettings(); }
}
void prefsReg() {
  const float w = ImGui::GetContentRegionAvail().x; ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 p = ImGui::GetCursorScreenPos(); const ImVec2 a(p.x + w / 2 - 60, p.y + 18);
  dl->AddRectFilled(a, ImVec2(a.x + 120, a.y + 120), IM_COL32(0x2f, 0x7d, 0xff, 255), 28); ImGui::PushFont(sk::F.f18b, 52); const ImVec2 ts = ImGui::CalcTextSize("VL"); dl->AddText(ImVec2(a.x + 60 - ts.x / 2, a.y + 60 - ts.y / 2), IM_COL32_WHITE, "VL"); ImGui::PopFont();
  ImGui::Dummy(ImVec2(w, 156)); ImGui::PushFont(sk::F.f18, 20); const char* t = "Медиасервер 2 · v" MS2_VERSION; ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (w - ImGui::CalcTextSize(t).x) / 2); ImGui::TextColored(ImVec4(.62f, .76f, 1, 1), "%s", t); ImGui::PopFont();
  const char* b = "Проверить обновления"; ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (w - ImGui::CalcTextSize(b).x - 16) / 2); if (ImGui::Button(b)) { gUpdReq = true; ui::prefsOpen = false; }  /* проверка в программе, как «Медиасервер → Проверить обновления…» (раньше открывалась страница выпусков, где первыми — выпуски VLP) */
  ImGui::Dummy(ImVec2(0, 10)); const char* m = "Обновления приходят с GitHub. Для LED-экранов VIDEO LAND."; ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (w - ImGui::CalcTextSize(m).x) / 2); ImGui::TextDisabled("%s", m);
}
void uiPrefs() {
  if (!ui::prefsOpen) return;
  static const char* nav[] = {"Общие", "Видео", "Аудио", "MIDI", "OSC", "Таймкод", "DMX", "Медиа", "По умолчанию", "Регистрация"};
  static void (*body[])() = {prefsGeneral, prefsVideo, prefsAudio, prefsMidi, prefsOsc, prefsTc, prefsDmx, prefsMedia, prefsDefaults, prefsReg};
  int& sec = ui::prefsTab; sec = std::max(0, std::min(9, sec));
  ImGui::SetNextWindowSize(ImVec2(940, 660), ImGuiCond_FirstUseEver); ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(.5f, .5f));
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0x1c / 255.f, 0x1e / 255.f, 0x22 / 255.f, 1)); ImGui::PushStyleColor(ImGuiCol_TitleBg, ImVec4(0xe9 / 255.f, 0xed / 255.f, 0xf2 / 255.f, 1)); ImGui::PushStyleColor(ImGuiCol_TitleBgActive, ImVec4(0xe9 / 255.f, 0xed / 255.f, 0xf2 / 255.f, 1));
  ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0x26 / 255.f, 0x29 / 255.f, 0x2e / 255.f, 1)); ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0)); ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0x33 / 255.f, 0x37 / 255.f, 0x3e / 255.f, 1)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0x40 / 255.f, 0x45 / 255.f, 0x4d / 255.f, 1)); ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0x2e / 255.f, 0x32 / 255.f, 0x38 / 255.f, 1));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 6)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 5)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4);
  ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(.07f, .07f, .07f, 1)); const bool open = ImGui::Begin("Настройки", &ui::prefsOpen, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking); ImGui::PopStyleColor();
  if (open) { ImGui::PushFont(sk::F.f13, sk::F.f13->LegacySize);
    const ImVec2 o = ImGui::GetCursorScreenPos(); const ImVec2 av = ImGui::GetContentRegionAvail(); ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(o, ImVec2(o.x + 170, o.y + av.y), IM_COL32(0x25, 0x28, 0x2d, 255));
    ImGui::BeginChild("pn", ImVec2(170, av.y)); ImGui::Dummy(ImVec2(0, 58));
    for (int i = 0; i < 10; i++) { const ImVec2 p = ImGui::GetCursorScreenPos(); ImGui::PushID(i); if (ImGui::InvisibleButton("n", ImVec2(170, 30))) sec = i; const bool hv = ImGui::IsItemHovered(); ImGui::PopID();
      if (sec == i) ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + 170, p.y + 30), IM_COL32(0x2f, 0x7d, 0xff, 255)); else if (hv) ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + 170, p.y + 30), IM_COL32(0x33, 0x37, 0x3e, 255));
      ImGui::GetWindowDrawList()->AddText(ImVec2(p.x + 18, p.y + 7), sec == i ? IM_COL32_WHITE : IM_COL32(0xc9, 0xcd, 0xd3, 255), nav[i]); }
    ImGui::EndChild(); ImGui::SameLine(0, 0);
    ImGui::BeginGroup(); { const ImVec2 b = ImGui::GetCursorScreenPos(); const float bw = av.x - 170; dl->AddRectFilled(b, ImVec2(b.x + bw, b.y + 58), IM_COL32(0x2f, 0x7d, 0xff, 255));
      ImGui::PushFont(sk::F.f18b, 22); dl->AddText(ImVec2(b.x + 26, b.y + 16), IM_COL32_WHITE, nav[sec]); ImGui::PopFont(); ImGui::Dummy(ImVec2(bw, 58));
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(26, 16)); ImGui::BeginChild("pb", ImVec2(bw, av.y - 58), ImGuiChildFlags_AlwaysUseWindowPadding); body[sec](); ImGui::Dummy(ImVec2(0, 12)); ImGui::EndChild(); ImGui::PopStyleVar(); }
    ImGui::EndGroup(); ImGui::PopFont(); }
  ImGui::End(); ImGui::PopStyleVar(4); ImGui::PopStyleColor(8);
}
/** Окно «Ярлыки»: назначение (клавиатура, MIDI, OSC), список, удаление, OSC-вход. */
/** Окно «Медиаменеджер» (openMediaMgr 1.0.x): все файлы композиции, ненайденные — красным; найти один или искать все в папке. */
std::wstring pickFolder() { std::wstring r; ComPtr<IFileOpenDialog> d; if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return r; DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_PICKFOLDERS); d->SetTitle(L"Где искать файлы");
  if (SUCCEEDED(d->Show(A.hwnd))) { ComPtr<IShellItem> it; if (SUCCEEDED(d->GetResult(&it))) { PWSTR p = nullptr; if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) { r = p; CoTaskMemFree(p); } } } return r; }
void findIn(const std::wstring& dir, std::map<std::wstring, std::wstring>& want, int depth) { if (want.empty() || depth > 5) return; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return;
  do { const std::wstring n = fd.cFileName; if (n == L"." || n == L"..") continue; if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) findIn(dir + L"\\" + n, want, depth + 1);
    else { std::wstring k = n; for (auto& ch : k) ch = towlower(ch); auto it = want.find(k); if (it != want.end() && it->second.empty()) it->second = dir + L"\\" + n; } } while (FindNextFileW(h, &fd)); FindClose(h); }
int mmSearch(const std::wstring& dir) { std::vector<std::shared_ptr<Media>> l; { std::lock_guard<std::mutex> g(A.mm); l = A.media; } std::map<std::wstring, std::wstring> want;
  for (auto& m : l) if (m->ready && m->err == "файл не найден") { std::wstring k = m->path.substr(m->path.find_last_of(L"\\/") + 1); for (auto& ch : k) ch = towlower(ch); want[k] = L""; }
  findIn(dir, want, 0); int n = 0; for (auto& m : l) if (m->ready && m->err == "файл не найден") { std::wstring k = m->path.substr(m->path.find_last_of(L"\\/") + 1); for (auto& ch : k) ch = towlower(ch); auto it = want.find(k); if (it != want.end() && !it->second.empty()) { A.relink(m->id, it->second); n++; } } return n; }
bool helpOpen = false;  // окно «Справка»
/** Справка: как работать и клавиши (вместо «Руководство — следующий шаг»). */
void uiHelp() {
  if (!helpOpen) return; ImGui::SetNextWindowSize(ImVec2(640, 560), ImGuiCond_FirstUseEver); ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(.5f, .5f));
  if (ImGui::Begin("Справка — Медиасервер 2", &helpOpen, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking)) { ImGui::PushFont(sk::F.f13, sk::F.f13->LegacySize);
    auto H = [](const char* t) { ImGui::Spacing(); ImGui::PushFont(sk::F.f14b, sk::F.f14b->LegacySize); ImGui::TextColored(ImVec4(0.42f, 0.66f, 1, 1), "%s", t); ImGui::PopFont(); ImGui::Separator(); };
    auto P = [](const char* t) { ImGui::Bullet(); ImGui::SameLine(); ImGui::PushTextWrapPos(0); ImGui::TextUnformatted(t); ImGui::PopTextWrapPos(); };
    H("Клипы");
    P("Видео — из вкладки «Файлы» или из Проводника перетащите в ячейку сетки. Эффекты и источники — так же, в ячейку или в панель свойств.");
    P("Щелчок по ячейке — запуск клипа, по кнопке колонки — вся колонка. Ctrl + щелчок — выбрать клип, не запуская.");
    P("Правый щелчок по ячейке, слою, колонке — меню. Правый щелчок по любому числу или ползунку — исходное значение.");
    P("«−» и «+» у чисел: щелчок — шаг; нажать и вести мышь — плавно (Shift — быстрее, Ctrl — точнее).");
    H("Шкала клипа");
    P("Щелчок — перемотка. Держишь ползунок — клип стоит на этом кадре, отпустил — играет дальше.");
    P("Треугольники под шкалой — начало и конец клипа. A и B — метки куска, ✂ — вырезать его. Клавиши над панелью «Клип»: I, O — начало и конец, A, B — метки, X — вырезать.");
    H("Выход");
    P("«Выход на экран (F)» или меню «Выход → дисплей». Экраны, срезы и маски — «Выход → Расширенный…».");
    P("Затемнение — B. NDI и Spout — меню «Выход» или вкладка «Запись». Тестовая таблица — Shift+Ctrl+L.");
    H("Ярлыки (пульт, клавиши)");
    P("Shift+Ctrl+K — клавиши, M — MIDI, O — OSC, X — DMX. Щёлкните кнопку, клип или параметр (и параметр эффекта), затем нажмите клавишу или двиньте фейдер. Esc — закончить.");
    H("Клавиши");
    static const char* kk[][2] = {{"Ctrl+N", "Новая композиция"}, {"Ctrl+O", "Открыть"}, {"Ctrl+S", "Сохранить"}, {"Ctrl+Shift+S", "Сохранить как"}, {"Ctrl+Z / Ctrl+Shift+Z", "Отменить / повторить"},
      {"Ctrl+C, Ctrl+X, Ctrl+V", "Копировать, вырезать, вставить клип"}, {"Ctrl+D", "Дублировать"}, {"Del", "Очистить ячейку"}, {"F2", "Переименовать"}, {"F", "Выход на экран"}, {"B", "Затемнение"},
      {"Shift+Ctrl+A", "Расширенный выход"}, {"Shift+Ctrl+P", "Снимок кадра"}, {"Ctrl+,", "Настройки"}};
    if (ImGui::BeginTable("kk", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) { for (auto& k : kk) { ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::TextColored(ImVec4(1, 0.88f, 0.3f, 1), "%s", k[0]); ImGui::TableNextColumn(); ImGui::TextUnformatted(k[1]); } ImGui::EndTable(); }
    H("Обновления");
    P("Кнопка с номером версии справа вверху. Когда есть новая версия, она светится; «Обновить» скачивает, ставит и перезапускает программу (композиция сохраняется).");
    ImGui::PopFont(); }
  ImGui::End(); }
void uiMediaMgr() {
  if (!mmOpen) return; ImGui::SetNextWindowSize(ImVec2(760, 460), ImGuiCond_FirstUseEver); ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(.5f, .5f));
  ImGui::PushStyleColor(ImGuiCol_WindowBg, sk::V(sk::PAN)); ImGui::PushStyleColor(ImGuiCol_TitleBg, sk::V(sk::TITLE)); ImGui::PushStyleColor(ImGuiCol_TitleBgActive, sk::V(sk::TITLE)); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 12));
  if (ImGui::Begin("Медиаменеджер", &mmOpen, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking)) { ImGui::PushFont(sk::F.f13, sk::F.f13->LegacySize);
    std::vector<std::shared_ptr<Media>> l; { std::lock_guard<std::mutex> g(A.mm); l = A.media; } int miss = 0; for (auto& m : l) if (m->ready && m->err == "файл не найден") miss++;
    ImGui::Text("Файлов: %d", (int)l.size()); ImGui::SameLine(); if (miss) ImGui::TextColored(ImVec4(1, .45f, .45f, 1), "· не найдено: %d", miss); else ImGui::TextColored(ImVec4(.2f, .85f, .5f, 1), "· все на месте");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 150 + ImGui::GetCursorPosX()); ImGui::BeginDisabled(!miss); if (ImGui::Button("Искать в папке…", ImVec2(150, 0))) { const std::wstring d = pickFolder(); if (!d.empty()) { const int n = mmSearch(d); A.status = "Медиаменеджер: найдено " + std::to_string(n) + " из " + std::to_string(miss); } } ImGui::EndDisabled();
    ImGui::Separator();
    if (ImGui::BeginTable("mm", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Resizable, ImVec2(0, 0))) {
      ImGui::TableSetupColumn("Файл", ImGuiTableColumnFlags_WidthStretch, 1.2f); ImGui::TableSetupColumn("Где лежит", ImGuiTableColumnFlags_WidthStretch, 2.f); ImGui::TableSetupColumn("Что", ImGuiTableColumnFlags_WidthFixed, 150); ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 70); ImGui::TableHeadersRow();
      for (auto& m : l) { ImGui::TableNextRow(); ImGui::PushID(m->id); const bool bad = m->ready && !m->err.empty();
        ImGui::TableSetColumnIndex(0); if (bad) ImGui::TextColored(ImVec4(1, .45f, .45f, 1), "%s", m->name.c_str()); else ImGui::TextUnformatted(m->name.c_str());
        ImGui::TableSetColumnIndex(1); ImGui::TextDisabled("%s", u8(m->path.substr(0, m->path.find_last_of(L"\\/"))).c_str());
        ImGui::TableSetColumnIndex(2); if (!m->ready) ImGui::TextDisabled("читаю…"); else if (bad) ImGui::TextColored(ImVec4(1, .45f, .45f, 1), "%s", m->err.c_str()); else ImGui::Text("%s%s %d×%d", m->img ? "картинка " : "", m->codec.c_str(), m->w, m->h);
        ImGui::TableSetColumnIndex(3); if (ImGui::SmallButton("Найти…")) { wchar_t buf[MAX_PATH * 2] = {0}; OPENFILENAMEW of = {sizeof of}; of.hwndOwner = A.hwnd; of.lpstrFile = buf; of.nMaxFile = MAX_PATH * 2; of.lpstrFilter = L"Все файлы\0*.*\0"; of.Flags = OFN_FILEMUSTEXIST;
          const std::wstring t = m->path.substr(m->path.find_last_of(L"\\/") + 1); wcsncpy(buf, t.c_str(), MAX_PATH * 2 - 1); if (GetOpenFileNameW(&of)) A.relink(m->id, buf); }
        ImGui::PopID(); }
      ImGui::EndTable(); }
    ImGui::PopFont(); }
  ImGui::End(); ImGui::PopStyleVar(); ImGui::PopStyleColor(3);
}
/** Вкладка «Ярлыки» (Shortcuts panel Resolume): видна в режиме назначения; список ярлыков этого вида, повторы — красным; снизу — свойства выбранного. */
int selBind = -1;
uint32_t learnColor() { return learnColorG(); }  // как Resolume: клавиши — синий, MIDI — розовый, OSC — зелёный, DMX — жёлтый
bool bindOfMode(const Bind& b) { return learnMode == 1 ? b.in == 0 : learnMode == 2 ? (b.in == 1 || b.in == 2) : learnMode == 3 ? b.in == 3 : learnMode == 4 ? b.in == 4 : false; }
std::string bindInKey(const Bind& b) { return std::to_string(b.in) + ":" + std::to_string(b.ch) + ":" + std::to_string(b.code) + ":" + b.osc; }
void setLearn(int m) { learnMode = m; learnHas = false; pp::learnKey.clear(); selBind = -1; if (m == 2) midiScanT = -100; if (m) { tabRB = 10; } else if (tabRB == 10) tabRB = 0; }
/** Правый щелчок по элементу в режиме DMX/OSC — ярлык сразу (Create DMX/OSC Shortcut): DMX — следующий свободный канал, OSC — адрес как у Resolume. */
std::string oscTranslit(const std::string& u) { static const char* t[] = {"a","b","v","g","d","e","zh","z","i","y","k","l","m","n","o","p","r","s","t","u","f","h","c","ch","sh","sch","","y","","e","yu","ya"}; std::string o;
  for (size_t i = 0; i < u.size();) { unsigned char c = (unsigned char)u[i]; if (c < 128) { o += (isalnum(c) ? char(tolower(c)) : '_'); i++; continue; }
    if (i + 1 < u.size()) { const int cp = ((c & 0x1f) << 6) | ((unsigned char)u[i + 1] & 0x3f); int k = cp >= 0x430 && cp <= 0x44f ? cp - 0x430 : cp >= 0x410 && cp <= 0x42f ? cp - 0x410 : cp == 0x451 || cp == 0x401 ? 5 : -1; if (k >= 0) o += t[k]; i += 2; } else i++; }
  std::string r; for (char c : o) if (!(c == '_' && (r.empty() || r.back() == '_'))) r += c; while (!r.empty() && r.back() == '_') r.pop_back(); return r; }
std::string oscAddrFor(const Bind& b) { const int nl = (int)A.layers.size();
  switch (b.tg) { case 0: return "/composition/layers/" + std::to_string(nl - b.li) + "/clips/" + std::to_string(b.col + 1) + "/connect"; case 1: return "/composition/columns/" + std::to_string(b.col + 1) + "/connect";
    case 2: { const size_t p = b.key.find('|'); const std::string who = b.key.substr(0, p), l = p == std::string::npos ? b.key : b.key.substr(p + 1);
      if (!who.empty() && who[0] == 'f') { const size_t h = who.find('#'); const std::string own = who.substr(1, h == std::string::npos ? std::string::npos : h - 1); std::string w = own == "s" ? "composition" : own[0] == 'l' ? "layers/" + std::to_string(nl - atoi(own.c_str() + 1)) : "clip/" + own.substr(1); for (auto& ch : w) if (ch == ',') ch = '/';
        return "/" + w + "/effects/" + (h == std::string::npos ? std::string("fx") : oscTranslit(who.substr(h + 1))) + "/" + oscTranslit(l); }  // параметр эффекта
      std::string w = who == "s" ? "composition" : who[0] == 'l' ? "layers/" + std::to_string(nl - atoi(who.c_str() + 1)) : "clip/" + who.substr(1); for (auto& ch : w) if (ch == ',') ch = '/'; return "/" + w + "/" + oscTranslit(l); }
    case 3: return "/composition/layers/" + std::to_string(nl - b.li) + "/clear"; case 4: return "/composition/blackout"; case 5: return "/ms2/output"; case 6: return "/composition/connectnextcolumn"; case 7: return "/composition/connectprevcolumn"; default: return "/composition/disconnectall"; } }
void createBindHere() { if (!learnHas || (learnMode != 3 && learnMode != 4)) return; Bind b = learnT;
  if (learnMode == 4) { int ch = 0; for (auto& x : BINDS) if (x.in == 4 && x.ch == 0) ch = std::max(ch, x.code + (x.b16 ? 1 : 0)); b.in = 4; b.ch = 0; b.code = std::min(512, ch + 1); }
  else { b.in = 3; b.osc = oscAddrFor(b); }
  BINDS.push_back(b); selBind = (int)BINDS.size() - 1; learnHas = false; pp::learnKey.clear(); A.status = "Ярлык: " + bindInName(b) + " → " + bindTgName(b); saveSettings(); }
void shortcutsPanel() {
  if (!learnMode) { pnl::begin("sc0"); pp::note("Ярлыки: меню «Ярлыки» → клавиатура, MIDI, OSC или DMX (Shift+Ctrl+K / M / O / X)."); pnl::end(); return; }
  pnl::begin("scp"); const uint32_t lc = learnColor(); static const char* mn[] = {"", "Клавиатура", "MIDI", "OSC", "DMX"};
  { ImVec2 a, b; pp::rowRect(34, a, b); DL()->AddRectFilled(a, b, C(mixC(lc, 0x15181d, .35f)), 4); float x = a.x + 6;
    for (int m = 1; m <= 4; m++) { BtnStyle bt = bs(F.f12b); bt.onBg = lc; bt.onFg = 0x101010; char id[8]; snprintf(id, sizeof id, "sm%d", m); const float w = textSize(F.f12b, mn[m]).x + 20; if (button(id, ImVec2(x, a.y + 4), ImVec2(w, 26), mn[m], bt, learnMode == m)) setLearn(m); x += w + 4; }
    BtnStyle dn = bs(F.f12); if (button("scdone", ImVec2(b.x - 112, a.y + 4), ImVec2(106, 26), "Готово (Esc)", dn)) setLearn(0); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  pp::note(learnHas ? ("Цель: " + bindTgName(learnT) + (learnMode == 1 ? " — нажми клавишу" : learnMode == 2 ? " — нажми ноту или двинь фейдер" : learnMode == 3 ? " — пришли OSC (или правый щелчок — адрес сам)" : " — сдвинь фейдер на пульте (или правый щелчок — следующий канал)")).c_str()
    : (learnMode >= 3 ? "Щёлкни элемент и пошли сигнал — или правый щелчок по элементу: ярлык сразу" : "Щёлкни подсвеченный элемент, потом нажми кнопку на пульте"));
  if (learnMode == 3 && learnHas) { const std::string ad = oscAddrFor(learnT); pp::note(("Адрес OSC: " + ad).c_str()); if (learnT.tg == 1) pp::note(("Тоже: /composition/selectedcolumn/connect")); pp::note(learnT.tg == 2 ? "Тип OSC: Float 0…1" : "Тип OSC: Int 0 или 1");
    if (pp::buttons("oscadd", {"Назначить этот адрес"}) == 0) createBindHere(); }
  { ImVec2 a, b; pp::rowRect(30, a, b); pnl::rowBgT(a, b); float x = a.x + 6; const char* qn[] = {"Затемнение", "Выход", "След. колонка", "Пред. колонка", "Погасить всё"}; const int qt[] = {4, 5, 6, 7, 8};
    for (int i = 0; i < 5; i++) { const float w = textSize(F.f11, qn[i]).x + 14; char id[8]; snprintf(id, sizeof id, "q%d", i); if (button(id, ImVec2(x, a.y + 4), ImVec2(w, 22), qn[i], bs(F.f11), learnHas && learnT.tg == qt[i])) { learnPick(qt[i], 0, 0); if (ImGui::GetIO().KeyShift || learnMode >= 3) {} } x += w + 4; }
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  // список
  std::map<std::string, int> cnt; for (auto& b : BINDS) if (bindOfMode(b)) cnt[bindInKey(b)]++;
  const float listH = std::max(80.f, ImGui::GetContentRegionAvail().y * .45f); ImGui::BeginChild("scl", ImVec2(0, listH), ImGuiChildFlags_None);
  int del = -1, dup = -1; int nShown = 0;
  for (int i = 0; i < (int)BINDS.size(); i++) { const Bind& b = BINDS[size_t(i)]; if (!bindOfMode(b)) continue; nShown++; ImGui::PushID(i); const ImVec2 p = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
    if (ImGui::Selectable("##b", selBind == i, 0, ImVec2(w, 22))) selBind = i; if (ImGui::IsItemClicked(1)) { selBind = i; ImGui::OpenPopup("bctx"); }
    const bool twice = cnt[bindInKey(b)] > 1; text(ImVec2(p.x + 6, p.y), ImVec2(p.x + w * .58f, p.y + 22), bindTgName(b).c_str(), F.f12, C(INK), 0);
    text(ImVec2(p.x + w * .6f, p.y), ImVec2(p.x + w - 4, p.y + 22), bindInName(b).c_str(), F.f12, C(twice ? 0xff5a5a : 0x9fb0c2), 0);
    if (MenuSt ms; ImGui::BeginPopup("bctx")) { if (mItem("Дублировать")) dup = i; if (mItem("Удалить", "Delete")) del = i; ImGui::EndPopup(); }
    ImGui::PopID(); }
  if (!nShown) ImGui::TextDisabled("  Ярлыков пока нет");
  if (ImGui::IsWindowFocused() && selBind >= 0 && (ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_Backspace))) del = selBind;
  ImGui::EndChild();
  if (dup >= 0) { BINDS.push_back(BINDS[size_t(dup)]); selBind = (int)BINDS.size() - 1; saveSettings(); }
  if (del >= 0) { BINDS.erase(BINDS.begin() + del); selBind = -1; saveSettings(); }
  // свойства выбранного
  if (selBind >= 0 && selBind < (int)BINDS.size() && bindOfMode(BINDS[size_t(selBind)])) { Bind& b = BINDS[size_t(selBind)]; bool ch = false;
    if (pp::section("bprop", "Ярлык")) { pp::note(("Цель: " + bindTgName(b)).c_str());
      if (b.in == 0) pp::note(("Клавиша: " + bindInName(b)).c_str());
      if (b.in == 1 || b.in == 2) { static const char* tn[] = {"Нота", "Контроллер (CC)"}; int t = b.in - 1; if (pp::select("Тип", &t, tn, 2)) { b.in = t + 1; b.mode = 0; ch = true; }
        float c = float(b.ch + 1); if (pp::number("Канал", &c, 1, 1, 16)) { b.ch = int(c) - 1; ch = true; } float n = float(b.code); if (pp::number(b.in == 1 ? "Нота" : "Контроллер", &n, 1, 0, 127)) { b.code = int(n); ch = true; }
        static const char* mN[] = {"Переключатель", "Пианино", "Значение"}; static const char* mC[] = {"Абсолютный", "Кнопка"}; if (b.in == 1) ch |= pp::select("Режим", &b.mode, mN, 3); else ch |= pp::select("Режим", &b.mode, mC, 2); }
      if (b.in == 3) { ch |= pp::textField("Адрес OSC", b.osc); }
      if (b.in == 4) { std::vector<std::string> nm; for (size_t k = 0; k < DMXI.size(); k++) { const DmxIn& d = DMXI[k]; nm.push_back("Вход " + std::to_string(k + 1) + (d.proto ? " · sACN " + std::to_string(d.uni) : " · Art-Net " + std::to_string(d.net) + "." + std::to_string(d.sub) + "." + std::to_string(d.uni))); }
        if (nm.empty()) nm.push_back("Вход 1 (добавь в Настройки → DMX)"); std::vector<const char*> np; for (auto& x : nm) np.push_back(x.c_str()); ch |= pp::select("Вход", &b.ch, np.data(), (int)np.size());
        float c = float(b.code); if (pp::number("Канал", &c, 1, 1, 512)) { b.code = int(c); ch = true; } ch |= pp::check("16 бит", &b.b16); }
      if (b.in != 0) ch |= pp::check("Инверсия", &b.inv); else ch |= pp::check("Инверсия", &b.inv);
      if (b.tg == 2) { pp::nextDef = 0; ch |= pp::number("Диапазон: от", &b.mn, .01f, -100000, 100000, "%.2f"); pp::nextDef = 1; ch |= pp::number("до", &b.mx, .01f, -100000, 100000, "%.2f"); if (b.mode == 2) ch |= pp::number("Значение", &b.val, .01f, -100000, 100000, "%.2f"); }
      { ImVec2 a, bb; pp::rowRect(32, a, bb); pnl::rowBgT(a, bb); if (button("bdup", ImVec2(a.x + pp::LW, a.y + 4), ImVec2(110, 24), "Дублировать", bs(F.f12))) { BINDS.push_back(b); selBind = (int)BINDS.size() - 1; ch = true; }
        if (button("bdel", ImVec2(a.x + pp::LW + 116, a.y + 4), ImVec2(90, 24), "Удалить", bs(F.f12))) { BINDS.erase(BINDS.begin() + selBind); selBind = -1; saveSettings(); pnl::end(); return; } ImGui::SetCursorScreenPos(ImVec2(a.x, bb.y)); } }
    if (ch) saveSettings(); }
  pnl::end();
}
void uiBinds() {
  if (!bindsOpen) return;
  ImGui::SetNextWindowSize(ImVec2(720, 520), ImGuiCond_FirstUseEver); ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(.5f, .5f));
  ImGui::PushStyleColor(ImGuiCol_WindowBg, sk::V(sk::PAN)); ImGui::PushStyleColor(ImGuiCol_TitleBg, sk::V(sk::TITLE)); ImGui::PushStyleColor(ImGuiCol_TitleBgActive, sk::V(sk::TITLE)); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 10));
  if (ImGui::Begin("Ярлыки", &bindsOpen, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking)) { ImGui::PushFont(sk::F.f13, sk::F.f13->LegacySize);
    ImGui::TextDisabled("Назначение:"); ImGui::SameLine(); const char* lm[] = {"Выкл", "Клавиатура", "MIDI", "OSC", "DMX"};
    for (int i = 0; i < 5; i++) { if (i) ImGui::SameLine(); if (ImGui::RadioButton(lm[i], learnMode == i)) { learnMode = i; learnHas = false; pp::learnKey.clear(); if (i == 2) midiScanT = -100; } }
    if (learnMode) ImGui::TextColored(ImVec4(1, .65f, .3f, 1), "%s", learnHas ? ("Цель: " + bindTgName(learnT) + " — теперь " + (learnMode == 1 ? "нажми клавишу" : learnMode == 2 ? "нота или фейдер на пульте" : learnMode == 4 ? "сдвинь канал на DMX-пульте" : "пришли OSC")).c_str() : "Щёлкни клип, колонку или ползунок (Esc — выход)");
    ImGui::Separator();
    ImGui::TextDisabled("Быстрые цели:"); ImGui::SameLine(); const char* qn[] = {"Затемнение", "Выход", "След. колонка", "Пред. колонка", "Погасить всё"}; const int qt[] = {4, 5, 6, 7, 8};
    for (int i = 0; i < 5; i++) { ImGui::SameLine(); if (ImGui::SmallButton(qn[i])) { if (!learnMode) learnMode = 1; learnPick(qt[i], 0, 0); } }
    if (A.selL >= 0) { ImGui::SameLine(); if (ImGui::SmallButton("Очистить выбранный слой")) { if (!learnMode) learnMode = 1; learnPick(3, A.selL, 0); } }
    ImGui::Separator();
    if (ImGui::BeginTable("bt", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerH, ImVec2(0, 260))) {
      ImGui::TableSetupColumn("Вход", ImGuiTableColumnFlags_WidthFixed, 200); ImGui::TableSetupColumn("Что делает"); ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 30); ImGui::TableHeadersRow();
      int del = -1; for (int i = 0; i < (int)BINDS.size(); i++) { ImGui::TableNextRow(); ImGui::PushID(i); ImGui::TableNextColumn(); ImGui::Text("%s", bindInName(BINDS[size_t(i)]).c_str());
        ImGui::TableNextColumn(); ImGui::TextUnformatted(bindTgName(BINDS[size_t(i)]).c_str()); ImGui::TableNextColumn(); if (ImGui::SmallButton("×")) del = i; ImGui::PopID(); }
      ImGui::EndTable(); if (del >= 0) { BINDS.erase(BINDS.begin() + del); saveSettings(); } }
    if (BINDS.empty()) ImGui::TextDisabled("Ярлыков пока нет. Включи назначение, щёлкни цель и нажми клавишу (ноту, фейдер, OSC).");
    else if (ImGui::Button("Удалить все")) { BINDS.clear(); saveSettings(); }
    ImGui::Separator();
    ImGui::Checkbox("Вход OSC", &oscOn); ImGui::SameLine(); ImGui::SetNextItemWidth(100); int pt = oscPort; if (ImGui::InputInt("порт", &pt, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue) && pt > 0 && pt < 65536) { oscPort = pt; OSCRX.stop(); saveSettings(); }
    ImGui::SameLine(); if (OSCRX.on()) ImGui::TextColored(ImVec4(.2f, .85f, .5f, 1), "● слушаю %d · сообщений %llu", OSCRX.port, (unsigned long long)OSCRX.rx.load()); else if (!OSCRX.err.empty()) ImGui::TextColored(ImVec4(1, .45f, .4f, 1), "%s", OSCRX.err.c_str());
    ImGui::TextDisabled("Без назначений работают адреса как у Resolume: /composition/columns/N/connect, /composition/layers/N/clips/M/connect, /composition/layers/N/video/opacity, /composition/layers/N/clear, /composition/master");
    { int nm = 0; for (auto& m : MIDIS) nm += m->on(); ImGui::Text("MIDI-входов открыто: %d%s", nm, midiErr.empty() ? "" : (" · " + midiErr).c_str()); }
    if (!oscLog.empty()) { ImGui::TextDisabled("Последние OSC:"); for (auto& l : oscLog) ImGui::BulletText("%s", l.c_str()); }
    ImGui::PopFont(); }
  ImGui::End(); ImGui::PopStyleVar(); ImGui::PopStyleColor(3);
}
/** Меню композиции — и в строке меню, и по ⚙ панели «Композиция» (как в Resolume). */
void compItems(const std::string& nm) {
      if (mItem("Новая", "Ctrl+N")) newShow();
      if (mItem("Демо-композиция", nullptr, false, GetFileAttributesW((exeDir() + L"demo").c_str()) == INVALID_FILE_ATTRIBUTES ? "нет папки demo" : nullptr)) { if (!prefConfirmNew || MessageBoxW(A.hwnd, L"Открыть демо-композицию? Несохранённые изменения пропадут.", L"Медиасервер 2", MB_OKCANCEL | MB_ICONQUESTION) == IDOK) { ui::resetUi(); demoComp(); } }
      if (mItem("Открыть…", "Ctrl+O")) compDialog(false);
      if (mMenu("Открыть недавние")) { const std::wstring dir = dataDir(); WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dir + L"*.ms2").c_str(), &fd); int n = 0;
        if (h != INVALID_HANDLE_VALUE) { do { std::wstring p = dir + fd.cFileName; std::string fn = u8(fd.cFileName); if (fn == "selftest.ms2" || fn == "last.ms2") continue; if (mItem(fn.c_str(), nullptr, p == A.compPath)) A.status = A.load(p) ? "Открыто" : "Не удалось открыть"; n++; } while (FindNextFileW(h, &fd) && n < 10); FindClose(h); }
        if (!n) mItem("нет сохранённых", nullptr, false, "сохрани композицию"); ImGui::EndMenu(); }
      if (mItem(A.compPath.empty() ? "Сохранить" : ("Сохранить «" + nm + "»").c_str(), "Ctrl+S")) { if (A.compPath.empty()) compDialog(true); else A.status = A.save(A.compPath) ? "Сохранено" : "Не сохранилось"; }
      if (mItem("Сохранить как…", "Ctrl+Shift+S")) compDialog(true);
      ImGui::Separator(); if (mItem("Сохранить в файл…")) compDialog(true); if (mItem("Открыть из файла…")) compDialog(false);
      ImGui::Separator(); if (mItem("Медиаменеджер…")) mmOpen = true;
      ImGui::Separator(); if (mItem("Копировать эффекты", nullptr, false, A.cmp.fx.empty() ? "у композиции нет эффектов" : nullptr)) { gFxBuf = A.cmp.fx; A.status = "Скопировано эффектов: " + std::to_string(gFxBuf.size()); }
      if (mItem("Вставить эффекты", nullptr, false, gFxBuf.empty() ? "сначала скопируйте эффекты" : nullptr)) { for (auto f : gFxBuf) { f.id = "n" + std::to_string(fxSeq++); f.smInit = false; A.cmp.fx.push_back(f); } A.status = "Вставлено эффектов: " + std::to_string(gFxBuf.size()); }
      ImGui::Separator();
      if (mMenu("Beat Snap")) { const char* n[] = {"Нет", "8 тактов", "4 такта", "2 такта", "1 такт", "½ такта", "¼ такта"}; const int v[] = {0, 5, 4, 3, 2, 6, 1}; for (int k = 0; k < 7; k++) { if (k == 1) ImGui::Separator(); if (mItem(n[k], nullptr, A.cmp.snap == v[k])) A.cmp.snap = v[k]; } ImGui::EndMenu(); }
      if (mMenu("Цель клипа")) { if (mItem("Свой слой", nullptr, A.cmp.deftgt == 0)) A.cmp.deftgt = 0; if (mItem("Выбранный слой", nullptr, A.cmp.deftgt == 1)) A.cmp.deftgt = 1; if (mItem("Свободный слой", nullptr, A.cmp.deftgt == 2)) A.cmp.deftgt = 2; ImGui::EndMenu(); }
      if (mMenu("Стиль запуска клипов")) { const char* n[] = {"Обычный", "Пианино", "Переключатель"}; for (int k = 0; k < 3; k++) if (mItem(n[k], nullptr, A.cmp.deftrig == k)) A.cmp.deftrig = k; ImGui::EndMenu(); }
      ImGui::Separator(); if (mItem("Настройки…", "Ctrl+Shift+C")) gCompSetOpen = true; }
/** «Настройки композиции» (Ctrl+Shift+C), как Composition Settings в Resolume: имя, описание, размер со списком разрешений. */
/** «Настройки композиции» — точно как Composition Settings в Resolume: Имя, Описание, Размер ш × в ▾, Частота кадров, Глубина цвета; «Отмена» / «Применить». Пока не нажато «Применить» — ничего не меняется. */
void compSettingsDlg() {
  static char nb[128], db[1024]; static int w = 1920, h = 1080, bpc = 8; static float fps = 0; static bool focus = false;
  if (gCompSetOpen) { ImGui::OpenPopup("##compset"); gCompSetOpen = false; std::string nm = A.cmp.name;
    if (nm.empty()) { nm = A.compPath.empty() ? "Без названия" : u8(A.compPath.substr(A.compPath.find_last_of(L"\\/") + 1)); const size_t d = nm.rfind(".ms2"); if (d != std::string::npos) nm.resize(d); }
    snprintf(nb, sizeof nb, "%s", nm.c_str()); snprintf(db, sizeof db, "%s", A.cmp.desc.c_str()); w = A.cmp.W; h = A.cmp.H; fps = A.cmp.fps; bpc = A.cmp.bpc; focus = true; }
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(.5f, .5f));
  if (!sk::dlgBegin("##compset", "Настройки композиции", nullptr, 480)) return;
  { const ImVec2 p = ImGui::GetWindowPos(); const float W = ImGui::GetWindowWidth(); const ImVec2 cp = ImGui::GetCursorScreenPos();  // крестик, как в окне Resolume
    ImGui::SetCursorScreenPos(ImVec2(p.x + W - 46, p.y + 22)); BtnStyle x; x.bg = 0xFFFFFFFF; x.bd = 0xFFFFFFFF; x.fg = 0xc9d0dc; x.f = F.f15;
    if (button("csx", ImVec2(p.x + W - 46, p.y + 22), ImVec2(28, 28), "✕", x)) { ImGui::CloseCurrentPopup(); sk::dlgEnd(); return; } ImGui::SetCursorScreenPos(cp); }
  const float L = 118; auto row = [&](const char* t, float hh = 0) { const ImVec2 c = ImGui::GetCursorScreenPos(); const float th = hh > 0 ? hh : ImGui::GetFrameHeight();
    text(ImVec2(c.x, c.y), ImVec2(c.x + L - 12, c.y + th), t, F.f13, C(0xc9d0dc), 2); ImGui::SetCursorScreenPos(ImVec2(c.x + L, c.y)); };
  row("Имя"); ImGui::SetNextItemWidth(-1); if (focus) { ImGui::SetKeyboardFocusHere(); focus = false; } ImGui::InputText("##cn", nb, sizeof nb, ImGuiInputTextFlags_AutoSelectAll);
  { const ImVec2 c = ImGui::GetCursorScreenPos(); text(ImVec2(c.x, c.y + 4), ImVec2(c.x + L - 12, c.y + 28), "Описание", F.f13, C(0xc9d0dc), 2); ImGui::SetCursorScreenPos(ImVec2(c.x + L, c.y)); }
  ImGui::InputTextMultiline("##cd", db, sizeof db, ImVec2(-1, 68));
  static const struct { int w, h; const char* n; } P[] = {{640, 480, "VGA"}, {640, 360, "nHD"}, {800, 600, "SVGA"}, {960, 540, "qHD"}, {1024, 768, "XGA"}, {1280, 720, "720p, HD"}, {1280, 800, "WXGA"}, {1280, 1024, "SXGA"},
    {1366, 768, "FWXGA"}, {1600, 900, "HD+"}, {1600, 1200, "UXGA"}, {1920, 1080, "1080p, Full HD"}, {1920, 1200, "WUXGA"}, {2560, 1440, "1440p, Quad HD"}, {3840, 1080, "2× Full HD"}, {3840, 2160, "4K Ultra HD"},
    {5120, 2880, "5K Ultra HD"}, {5760, 1080, "3× Full HD"}, {7680, 4320, "8K Ultra HD"}, {1080, 1920, "вертикальный Full HD"}, {1536, 768, "2:1"}};
  row("Размер"); ImGui::SetNextItemWidth(84); ImGui::InputInt("##cw", &w, 0); w = std::max(16, std::min(16384, w)); ImGui::SameLine(0, 6); ImGui::AlignTextToFramePadding(); ImGui::TextDisabled("x"); ImGui::SameLine(0, 6);
  ImGui::SetNextItemWidth(84); ImGui::InputInt("##ch", &h, 0); h = std::max(16, std::min(16384, h)); ImGui::SameLine(0, 6);
  if (ImGui::ArrowButton("##cp", ImGuiDir_Down)) ImGui::OpenPopup("cszp");
  if (ImGui::BeginPopup("cszp")) { for (auto& q : P) { char t[64]; snprintf(t, sizeof t, "%d x %d  (%s)", q.w, q.h, q.n); if (ImGui::Selectable(t, q.w == w && q.h == h)) { w = q.w; h = q.h; } }
    const auto ms = listMonitors(); if (!ms.empty()) ImGui::Separator(); for (size_t k = 0; k < ms.size(); k++) { const int w2 = ms[k].r.right - ms[k].r.left, h2 = ms[k].r.bottom - ms[k].r.top; char t[96]; snprintf(t, sizeof t, "%d x %d  (дисплей %d)", w2, h2, int(k + 1)); if (ImGui::Selectable(t, w2 == w && h2 == h)) { w = w2; h = h2; } }
    ImGui::EndPopup(); }
  static const float FR[] = {0, 23.976f, 24, 25, 29.97f, 30, 48, 50, 59.94f, 60}; static const char* FN[] = {"Авто", "23.976", "24", "25", "29.97", "30", "48", "50", "59.94", "60"};
  row("Частота кадров"); { int fi = 0; for (int i = 0; i < 10; i++) if (std::fabs(FR[i] - fps) < .001f) fi = i; ImGui::SetNextItemWidth(84); if (ImGui::BeginCombo("##cfr", FN[fi])) { for (int i = 0; i < 10; i++) if (ImGui::Selectable(FN[i], i == fi)) fps = FR[i]; ImGui::EndCombo(); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Авто — по частоте экрана выхода"); }
  row("Глубина цвета"); { ImGui::SetNextItemWidth(84); if (ImGui::BeginCombo("##cbp", bpc == 16 ? "16bpc" : "8bpc")) { if (ImGui::Selectable("8bpc", bpc == 8)) bpc = 8; ImGui::BeginDisabled(); ImGui::Selectable("16bpc"); ImGui::EndDisabled();
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Пока нет: движок считает кадр в 8 бит на канал"); ImGui::EndCombo(); } }
  ImGui::Dummy(ImVec2(0, 10)); sk::dlgRight(250);
  if (sk::dlgButton("Отмена", false, 120) || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup(); ImGui::SameLine();
  if (sk::dlgButton("Применить", true, 120) || (ImGui::IsKeyPressed(ImGuiKey_Enter) && !ImGui::IsItemActive())) {
    A.cmp.name = nb; A.cmp.desc = db; A.cmp.fps = fps; A.cmp.bpc = bpc; if (w != A.cmp.W || h != A.cmp.H) { A.cmp.W = w; A.cmp.H = h; }
    A.core.tickSec = fps > 0 ? 1.0 / fps : 1.0 / 60; A.status = "Настройки композиции применены"; ImGui::CloseCurrentPopup(); }
  sk::dlgEnd(); }
void menuItems(int i) {
  switch (i) {
    case 0:  // Медиасервер
      if (mItem("Настройки…", "Ctrl+,")) prefsOpen = true;
      mItem("Редактор фикстур…", nullptr, false, NS);
      ImGui::Separator();
      if (mItem("О программе")) A.status = "Медиасервер 2 · v" MS2_VERSION " — для LED-экранов VIDEO LAND";
      if (mItem("Сохранить диагностику")) saveDiag(); if (mItem("Проверить обновления…")) gUpdReq = true; if (mItem("Руководство")) helpOpen = true; if (mItem("Импорт из Resolume…")) avcDialog();
      ImGui::Separator(); if (mItem("Скрыть", "Ctrl+H")) ShowWindow(A.hwnd, SW_MINIMIZE);
      if (mItem("Выйти", "Alt+F4")) SendMessageW(A.hwnd, WM_CLOSE, 0, 0);
      break;
    case 1: {  // Композиция
      std::string nm = A.compPath.empty() ? "Без названия" : u8(A.compPath.substr(A.compPath.find_last_of(L"\\/") + 1)); mHead(nm);
      if (mItem("Отменить", "Ctrl+Z", false, A.canUndo() ? nullptr : "нечего отменять")) A.undo();
      if (mItem("Повторить", "Ctrl+Shift+Z", false, A.canRedo() ? nullptr : "нечего повторять")) A.redo();
      ImGui::Separator();
      compItems(nm);
      break; }
    case 2: deckMenu(); break;
    case 3: groupMenu(); break;
    case 4: layerMenu(A.selL); break;
    case 5: colMenu(A.selC >= 0 ? A.selC : A.curCol); break;
    case 6: clipMenu(); break;
    case 7: {  // Выход
      if (mItem("Отключён", "Shift+Ctrl+D", outOff)) outOff = !outOff;
      ImGui::Separator(); mHead("Дисплеи");
      auto ms = listMonitors();
      for (size_t k = 0; k < ms.size(); k++) { const Mon& m = ms[k]; char b[256]; snprintf(b, sizeof b, "%d. %s — %ld×%ld%s", int(k + 1), m.name.c_str(), m.r.right - m.r.left, m.r.bottom - m.r.top, m.primary ? " · здесь программа" : "");
        const int w = OUTS.find(m.r); if (mItem(b, nullptr, w >= 0)) { if (w >= 0) OUTS.close(w); else OUTS.open(m); saveSettings(); } }
      if (mItem("Погасить все выходы", nullptr, false, OUTS.wins.empty() ? "выходы не открыты" : nullptr)) { OUTS.closeAll(); saveSettings(); }  // как в 1.0.18
      ImGui::Separator(); if (mItem("Расширенный…", "Shift+Ctrl+A")) pnl::advOpen = true;
      ImGui::Separator(); mHead("Передача выхода композиции");
      if (mItem("Обмен текстурами (Spout)", nullptr, SPOUT.on)) { if (SPOUT.on) SPOUT.stop(); else if (!SPOUT.start(SPOUT.name)) A.status = "Spout: " + SPOUT.err; else A.status = "Spout: отправитель «" + SPOUT.name + "»"; }
      { const bool lib = ms::ndi::Lib::get().ok(); if (mItem("Сетевая трансляция (NDI)", nullptr, NOUT.on.load(), lib ? nullptr : "нет библиотеки NDI")) { if (NOUT.on) NOUT.stop(); else if (!NOUT.start(ndiName, 60)) A.status = "NDI: " + NOUT.err; } }
      ImGui::Separator(); if (mItem("Определить дисплеи")) identifyDisplays(); if (mItem("Системные настройки дисплеев")) ShellExecuteW(nullptr, L"open", L"ms-settings:display", nullptr, nullptr, SW_SHOWNORMAL);
      ImGui::Separator(); if (mItem("Показать FPS", nullptr, showOutFps)) showOutFps = !showOutFps; if (mItem("Показать тестовую таблицу", "Shift+Ctrl+L", testCard)) testCard = !testCard; if (mItem("Показать информацию о дисплее", nullptr, showOutInfo)) showOutInfo = !showOutInfo;
      ImGui::Separator(); if (mItem("Снимок", "Shift+Ctrl+P")) snapshot();
      break; }
    case 8: {  // Ярлыки
      if (mItem("Назначить клавиши", "Shift+Ctrl+K", learnMode == 1)) setLearn(learnMode == 1 ? 0 : 1);
      if (mItem("Назначить MIDI", "Shift+Ctrl+M", learnMode == 2)) setLearn(learnMode == 2 ? 0 : 2);
      if (mItem("Назначить OSC", "Shift+Ctrl+O", learnMode == 3)) setLearn(learnMode == 3 ? 0 : 3);
      if (mItem("Назначить DMX", "Shift+Ctrl+X", learnMode == 4)) setLearn(learnMode == 4 ? 0 : 4);
      if (mItem("Закончить назначение", "Esc", false, learnMode ? nullptr : "режим назначения выключен")) setLearn(0);
      break; }
    case 9: {  // Вид
      if (mItem("Панель (Dashboard)", nullptr, VW.dash)) { VW.dash = !VW.dash; saveSettings(); }
      for (const char* t : {"Ableton Link", "Метки", "Denon StageLinQ", "Pioneer TCNet"}) mItem(t, nullptr, false, NS);
      if (mItem("Автопилот", nullptr, VW.ap)) { VW.ap = !VW.ap; saveSettings(); } if (mItem("Beat Looper", nullptr, VW.bl)) { VW.bl = !VW.bl; saveSettings(); }  /* разделы в панелях клипа, слоя и композиции */
      if (mItem("Усиление FFT", nullptr, VW.fft)) { VW.fft = !VW.fft; saveSettings(); }
      if (mItem("Справка (панель)", nullptr, helpOpen) || mItem("Руководство…")) helpOpen = true;
      { struct T { const char* n; bool* v; }; const T ts[] = {{"Регуляторы звука", &VW.audio}, {"Крупные кнопки колонок", &VW.bigcol}, {"Ползунок скорости", &VW.spd}, {"FPS и статистика", &VW.stats}, {"Переходы слоя", &VW.trans}, {"Транспорт слоя", &VW.ltr}, {"Отмена и повтор", &VW.undo}, {"Кроссфейдер (A/B)", &VW.bar}};
        for (auto& t : ts) if (mItem(t.n, nullptr, *t.v)) { *t.v = !*t.v; saveSettings(); } }
      if (mItem("Таймлайн таймкода", nullptr, ui::tclShown())) viewTcl = !viewTcl;
      ImGui::Separator(); mHead("Панели свойств");  // как в Resolume: точка — панель на экране; щелчок — показать или убрать
      auto pt = [&](const char* nm, int pn) { const bool on = !gPanelOff[pn]; if (mItem(nm, nullptr, on)) { gPanelOff[pn] = on; if (!on) { ui::focusP = pn; if (pn >= ui::P_RB0 && pn < ui::P_RB0 + 10) tabRB = pn - ui::P_RB0; } saveSettings(); } };
      pt("Сетка клипов", ui::P_GRID); pt("Клип", ui::P_CLIP); pt("Композиция", ui::P_RB0 + 0);
      if (mItem("Группа", nullptr, false, GROUPS.empty() ? "групп нет" : nullptr)) { if (!grpById(A.curGrp())) { for (size_t i = 0; i < A.layers.size(); i++) if (A.layers[i].grp) { A.selL = int(i); break; } } else for (int i : A.grpLayers(A.curGrp())) { A.selL = i; break; } A.selC = -1; tabRB = 1; gPanelOff[ui::P_RB0 + 1] = false; }
      pt("Слой", ui::P_RB0 + 1); pt("Заметки", ui::P_RB0 + 9); pt("SMPTE (таймкод)", ui::P_RB0 + 8); pt("Монитор композиции", ui::P_MONC); pt("Монитор превью", ui::P_MONP);
      ImGui::Separator(); mHead("Панели браузера");
      pt("Композиции", ui::P_RB0 + 5); pt("Эффекты", ui::P_RB0 + 3); pt("Файлы", ui::P_RB0 + 2); pt("Запись (рендер в файл)", ui::P_RB0 + 7); pt("Слайсы", ui::P_RB0 + 6); pt("Источники", ui::P_RB0 + 4);
      ImGui::Separator(); if (mItem("Добавить монитор", nullptr, false, gMonOn[2] && gMonOn[3] ? "уже 4 монитора" : nullptr)) { const int k = gMonOn[2] ? 3 : 2; gMonOn[k] = true; gMonSrc[k] = -1; ui::monAdd = k == 2 ? ui::P_MON3 : ui::P_MON4; saveSettings(); }  // как Resolume: ещё монитор рядом с превью
      if (mItem("Раскладка: 4 монитора (как Resolume)")) { gMonOn[2] = gMonOn[3] = true; const int n = (int)A.layers.size(); gMonSrc[2] = n >= 1 ? n - 1 : -1; gMonSrc[3] = n >= 2 ? n - 2 : -1; ui::LY = ui::Layout(); ui::LY.colL = 0.75f; ui::LY.topL = 0.5f; ui::dockReset = true; ui::lastTabRB = -1; saveSettings(); A.status = "Раскладка: сетка сверху, 4 монитора в ряд, клип и браузеры справа"; }
      if (mItem("Сбросить расположение панелей")) { ui::dockReset = true; ui::LY = ui::Layout(); ui::lastTabRB = -1; A.status = "Панели — как по умолчанию"; }
      ImGui::Separator(); if (mMenu("Язык")) { mItem("Русский", nullptr, true); mItem("English", nullptr, false, NS); ImGui::EndMenu(); }
      ImGui::Separator(); if (mMenu("Раскладка")) { ui::layoutMenu(); ImGui::EndMenu(); }
      break; }
  }
}
void bodyRT(int, ImVec2 a, ImVec2 b) { ImGui::SetCursorScreenPos(a); ImGui::BeginChild("rt", ImVec2(b.x - a.x, b.y - a.y), 0, ImGuiWindowFlags_NoBackground); if (colPropOpen) pnl::column(colSel); else pnl::clip(); ImGui::EndChild(); }
void bodyLB(int, ImVec2, ImVec2) {}
void compsList() {
  pbegin("Композиции");
  const std::wstring dir = dataDir(); WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dir + L"*.ms2").c_str(), &fd); int n = 0;
  if (h != INVALID_HANDLE_VALUE) { do { std::wstring p = dir + fd.cFileName; std::string nm = u8(fd.cFileName); if (nm == "selftest.ms2") continue;
      if (ImGui::Selectable(nm.c_str(), p == A.compPath, ImGuiSelectableFlags_AllowDoubleClick) && ImGui::IsMouseDoubleClicked(0)) A.status = A.load(p) ? "Открыто" : "Не удалось открыть"; n++; } while (FindNextFileW(h, &fd)); FindClose(h); }
  if (!n) ImGui::TextDisabled("Сохранённых композиций нет — «Композиция → Сохранить как…»");
  pend();
}
/** Вкладка «SMPTE» (как renderSmpte 1.0.x): крупный таймкод, сигнал, источник, сколько клипов и колонок завязано на TC. */
void smptePanel() {
  ImGui::Dummy(ImVec2(0, 6)); const float w = ImGui::GetContentRegionAvail().x - 20; ImGui::SetCursorPosX(10);
  { const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + w, p.y + 58); DL()->AddRectFilled(p, q, C(0x000000), 6); ImGui::PushFont(sk::F.mono15, 34); const std::string t = tcStr(tcNow()); const ImVec2 ts = ImGui::CalcTextSize(t.c_str());
    DL()->AddText(ImVec2(p.x + (w - ts.x) / 2, p.y + (58 - ts.y) / 2), C(0xe8f3ff), t.c_str()); ImGui::PopFont(); ImGui::Dummy(ImVec2(w, 58)); }
  { const bool x = tcExt(), on = x ? XC.live() : tcRunning(); std::string tx; char b[96];
    if (x) { if (on) { snprintf(b, sizeof b, "Сигнал есть · %.0f к/с%s", XC.fps, XC.hold ? " · стоп (позиция)" : ""); tx = b; } else tx = tcErr.empty() ? "Нет сигнала" : tcErr; }
    else { snprintf(b, sizeof b, "%s · %.0f к/с", on ? "Идёт" : "Стоит", tcFpsV()); tx = b; }
    const float tw = textSize(sk::F.f12, tx.c_str()).x + 14; const ImVec2 p = ImGui::GetCursorScreenPos(); const float x0 = p.x + 10 + (w - tw) / 2;
    DL()->AddCircleFilled(ImVec2(x0 + 4, p.y + 15), 4, C(on ? 0x2fd67a : x && !tcErr.empty() ? 0xff4d5e : 0x444444)); text(ImVec2(x0 + 14, p.y + 6), ImVec2(x0 + tw + 4, p.y + 24), tx.c_str(), sk::F.f12, C(0x8a9099), 0); ImGui::Dummy(ImVec2(w, 32)); }
  { static const char* nm[] = {"Внутренний", "Часы ПК", "MTC (MIDI)", "LTC (аудиовход)", "Art-Net TC"}; int k = TCS.src; if (pp::select("Источник", &k, nm, 5) && k != TCS.src) { TCS.src = k; saveSettings(); } }
  int nc = 0, nk = 0, ncol = 0; for (auto& L : A.layers) for (auto& d : L.dk) for (auto& K : d) { if (K.empty()) continue; if (K.tmode == 2) nc++; if (K.tcOn) nk++; } for (int c = 0; c < COLS && c < (int)COLM.size(); c++) if (COLM[size_t(c)].tc) ncol++;
  ImGui::Dummy(ImVec2(0, 4)); ImGui::SetCursorPosX(10); ImGui::TextColored(ImVec4(.55f, .58f, .62f, 1), "Клипов ведёт таймкод: %d · клипов запускается по TC: %d · колонок по TC: %d", nc, nk, ncol);
  ImGui::SetCursorPosX(10); ImGui::TextColored(ImVec4(.55f, .58f, .62f, 1), "Режим «Таймкод (SMPTE)» включается в свойствах клипа → Транспорт.");
}
/** Вкладка «Заметки»: текст к композиции, сохраняется вместе с ней. */
void notesPanel() {
  const ImVec2 av = ImGui::GetContentRegionAvail(); ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 10));
  static std::vector<char> buf; static const std::string* src = nullptr; static std::string last;
  if (last != A.cmp.notes || buf.empty()) { buf.assign(A.cmp.notes.begin(), A.cmp.notes.end()); buf.resize(buf.size() + 8192, 0); last = A.cmp.notes; } (void)src;
  const ImVec2 p = ImGui::GetCursorScreenPos();
  if (ImGui::InputTextMultiline("##notes", buf.data(), buf.size(), av)) { A.cmp.notes = buf.data(); last = A.cmp.notes; if (strlen(buf.data()) + 1024 > buf.size()) buf.resize(buf.size() + 8192, 0); }
  if (!buf[0] && !ImGui::IsItemActive()) DL()->AddText(ImVec2(p.x + 10, p.y + 10), C(0x5a606a), "Заметки к композиции: порядок номеров, кто на пульте, особенности площадки…");
  ImGui::PopStyleVar(); ImGui::PopStyleColor();
}
void bodyRB(int tab, ImVec2 a, ImVec2 b) {
  ImGui::SetCursorScreenPos(a); ImGui::BeginChild("rb", ImVec2(b.x - a.x, b.y - a.y), 0, ImGuiWindowFlags_NoBackground);
  switch (tab) { case 0: pnl::comp(); break; case 1: pnl::layer(); break; case 2: pnl::files(); break; case 3: pnl::effects(); break; case 4: pnl::sources(); break;
    case 5: pnl::comps(); break; case 6: pnl::slices(); break; case 7: uiRecord(); break; case 8: smptePanel(); break; case 9: notesPanel(); break; case 10: shortcutsPanel(); break; }
  ImGui::EndChild();
}
}  // namespace ui

// ───────── снимки окна (для показа): --shot <папка с клипами> <папка для снимков> ─────────
bool shotMode = false; std::wstring shotDir; int shotStep = 0, shotFrame = 0; std::wstring shotPending;
bool saveBackbufferPng(const std::wstring& path) {
  ComPtr<ID3D11Texture2D> bb; if (FAILED(A.sc->GetBuffer(0, IID_PPV_ARGS(&bb)))) return false;
  D3D11_TEXTURE2D_DESC d; bb->GetDesc(&d); d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0;
  ComPtr<ID3D11Texture2D> st; if (FAILED(A.dev->CreateTexture2D(&d, nullptr, &st))) return false;
  A.ctx->CopyResource(st.Get(), bb.Get()); D3D11_MAPPED_SUBRESOURCE m; if (FAILED(A.ctx->Map(st.Get(), 0, D3D11_MAP_READ, 0, &m))) return false;
  std::vector<uint8_t> px(size_t(d.Width) * d.Height * 4);
  for (UINT y = 0; y < d.Height; y++) { const uint8_t* src = (const uint8_t*)m.pData + size_t(y) * m.RowPitch; uint8_t* dst = &px[size_t(y) * d.Width * 4];
    for (UINT x = 0; x < d.Width; x++) { dst[x * 4] = src[x * 4 + 2]; dst[x * 4 + 1] = src[x * 4 + 1]; dst[x * 4 + 2] = src[x * 4]; dst[x * 4 + 3] = 255; } }  // RGBA → BGRA для WIC
  A.ctx->Unmap(st.Get(), 0);
  ComPtr<IWICImagingFactory> f; if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
  ComPtr<IWICStream> ws; f->CreateStream(&ws); if (FAILED(ws->InitializeFromFilename(path.c_str(), GENERIC_WRITE))) return false;
  ComPtr<IWICBitmapEncoder> enc; f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc); enc->Initialize(ws.Get(), WICBitmapEncoderNoCache);
  ComPtr<IWICBitmapFrameEncode> fr; enc->CreateNewFrame(&fr, nullptr); fr->Initialize(nullptr); fr->SetSize(d.Width, d.Height);
  WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA; fr->SetPixelFormat(&pf);
  fr->WritePixels(d.Height, d.Width * 4, UINT(px.size()), px.data()); fr->Commit(); enc->Commit(); return true;
}
/** PNG из кадра RGBA (WIC). */
bool savePngRGBA(const std::wstring& path, const std::vector<uint8_t>& rgba, int W, int H) {
  if (W <= 0 || H <= 0 || rgba.size() < size_t(W) * H * 4) return false; std::vector<uint8_t> px(size_t(W) * H * 4);
  for (size_t i = 0; i < size_t(W) * H; i++) { px[i * 4] = rgba[i * 4 + 2]; px[i * 4 + 1] = rgba[i * 4 + 1]; px[i * 4 + 2] = rgba[i * 4]; px[i * 4 + 3] = 255; }
  ComPtr<IWICImagingFactory> f; if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
  ComPtr<IWICStream> ws; f->CreateStream(&ws); if (FAILED(ws->InitializeFromFilename(path.c_str(), GENERIC_WRITE))) return false;
  ComPtr<IWICBitmapEncoder> enc; f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc); enc->Initialize(ws.Get(), WICBitmapEncoderNoCache);
  ComPtr<IWICBitmapFrameEncode> fr; enc->CreateNewFrame(&fr, nullptr); fr->Initialize(nullptr); fr->SetSize(UINT(W), UINT(H));
  WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA; fr->SetPixelFormat(&pf); fr->WritePixels(UINT(H), UINT(W) * 4, UINT(px.size()), px.data()); fr->Commit(); enc->Commit(); return true; }
/** «Снимок»: кадр композиции (что идёт на выход) — PNG в «Изображения\Медиасервер 2». */
/** «Копировать картинку» монитора (как Resolume): кадр — в буфер обмена Windows (DIB). */
void copyImage(ID3D11ShaderResourceView* sv) { if (!sv) { A.status = "Нечего копировать"; return; } ComPtr<ID3D11Resource> r; sv->GetResource(&r); ComPtr<ID3D11Texture2D> t; r.As(&t); if (!t) return;
  D3D11_TEXTURE2D_DESC d; t->GetDesc(&d); std::vector<uint8_t> px; if (!A.comp.readback(t.Get(), px) || px.size() < size_t(d.Width) * d.Height * 4) { A.status = "Не удалось прочитать кадр"; return; }
  const int W = int(d.Width), H = int(d.Height); const size_t sz = sizeof(BITMAPINFOHEADER) + size_t(W) * H * 4; HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sz); if (!g) return;
  uint8_t* p = (uint8_t*)GlobalLock(g); BITMAPINFOHEADER* bh = (BITMAPINFOHEADER*)p; *bh = {}; bh->biSize = sizeof *bh; bh->biWidth = W; bh->biHeight = H; bh->biPlanes = 1; bh->biBitCount = 32; bh->biCompression = BI_RGB;
  uint8_t* o = p + sizeof *bh; for (int y = 0; y < H; y++) { const uint8_t* src = &px[size_t(H - 1 - y) * W * 4]; uint8_t* dst = o + size_t(y) * W * 4; for (int x = 0; x < W; x++) { dst[x * 4] = src[x * 4 + 2]; dst[x * 4 + 1] = src[x * 4 + 1]; dst[x * 4 + 2] = src[x * 4]; dst[x * 4 + 3] = 255; } }
  GlobalUnlock(g); if (OpenClipboard(A.hwnd)) { EmptyClipboard(); if (SetClipboardData(CF_DIB, g)) g = nullptr; CloseClipboard(); } if (g) GlobalFree(g); A.status = "Кадр скопирован в буфер обмена"; }
void snapshot() { std::vector<uint8_t> px; if (!A.comp.readback(A.comp.out(), px)) { A.status = "Снимок: кадра нет"; return; }
  wchar_t* p = nullptr; std::wstring dir; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Pictures, 0, nullptr, &p)) && p) { dir = std::wstring(p) + L"\\Медиасервер 2\\"; CoTaskMemFree(p); } else dir = dataDir(); CreateDirectoryW(dir.c_str(), nullptr);
  SYSTEMTIME st; GetLocalTime(&st); wchar_t nm[64]; swprintf(nm, 64, L"Снимок-%04d%02d%02d-%02d%02d%02d.png", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
  if (savePngRGBA(dir + nm, px, A.cmp.W, A.cmp.H)) { A.addFile(dir + nm); A.status = "Снимок в медиатеке: " + u8(dir + nm); } else A.status = "Снимок: не удалось записать"; }  // как в 1.0.x: снимок — сразу клип в «Файлах»
/** «Определить дисплеи»: на каждом мониторе на 3 с — крупный номер, имя и разрешение. */
LRESULT CALLBACK idProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_PAINT) { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r); HBRUSH br = CreateSolidBrush(RGB(47, 125, 255)); FillRect(dc, &r, br); DeleteObject(br);
    wchar_t t[256]; GetWindowTextW(h, t, 256); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
    HFONT f1 = CreateFontW(150, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"), f2 = CreateFontW(26, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    std::wstring s(t); const size_t k = s.find(L'\n'); RECT r1 = r; r1.bottom -= 50; HGDIOBJ o = SelectObject(dc, f1); DrawTextW(dc, s.substr(0, k).c_str(), -1, &r1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    RECT r2 = r; r2.top = r.bottom - 70; SelectObject(dc, f2); if (k != std::wstring::npos) DrawTextW(dc, s.substr(k + 1).c_str(), -1, &r2, DT_CENTER | DT_SINGLELINE); SelectObject(dc, o); DeleteObject(f1); DeleteObject(f2); EndPaint(h, &ps); return 0; }
  if (m == WM_TIMER) { DestroyWindow(h); return 0; }
  return DefWindowProcW(h, m, w, l); }
void identifyDisplays() { static bool reg = false; if (!reg) { WNDCLASSW wc = {}; wc.lpfnWndProc = idProc; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"MS2Ident"; wc.hCursor = LoadCursor(nullptr, IDC_ARROW); RegisterClassW(&wc); reg = true; }
  int i = 0; for (auto& m : listMonitors()) { i++; const int w = 360, h = 300, x = (m.r.left + m.r.right - w) / 2, y = (m.r.top + m.r.bottom - h) / 2;
    wchar_t t[256]; swprintf(t, 256, L"%d\n%ls · %ld×%ld%ls", i, wd(m.name).c_str(), m.r.right - m.r.left, m.r.bottom - m.r.top, m.primary ? L" · основной" : L"");
    HWND h2 = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"MS2Ident", t, WS_POPUP | WS_VISIBLE, x, y, w, h, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); SetTimer(h2, 1, 3000, nullptr); } }
/** «Сохранить диагностику»: текстовый отчёт рядом с настройками и открыть его. */
void saveDiag() { std::ostringstream o; o << "Медиасервер 2 · v" << MS2_VERSION << "\r\n";
  { ComPtr<IDXGIDevice> dd; ComPtr<IDXGIAdapter> ad; DXGI_ADAPTER_DESC ds = {}; if (SUCCEEDED(A.dev.As(&dd)) && SUCCEEDED(dd->GetAdapter(&ad))) ad->GetDesc(&ds); o << "Видеокарта: " << u8(ds.Description) << (A.warp ? " (программно)" : "") << "\r\n"; }
  o << "Композиция: " << A.cmp.W << "×" << A.cmp.H << ", слоёв " << A.layers.size() << ", колонок " << COLS << ", дек " << DECKS.size() << "\r\n";
  o << "Кадр: " << A.renderMs << " мс, выдача " << ImGui::GetIO().Framerate << " к/с, масштаб интерфейса " << uiScale << "\r\n";
  o << "Звук: " << (A.aout.running() ? A.aout.dev : std::string("—")) << (A.aout.err.empty() ? "" : " · " + A.aout.err) << "\r\n";
  o << "Таймкод: " << kTcSrc[TCS.src] << ", " << tcStr(tcNow()) << (tcErr.empty() ? "" : " · " + tcErr) << ", скачков " << XC.jumps << "\r\n";
  o << "Выходов: " << OUTS.wins.size() << ", экранов: " << SCR.size() << "\r\n"; int i = 0; for (auto& m : listMonitors()) o << "  монитор " << ++i << ": " << m.name << " " << (m.r.right - m.r.left) << "×" << (m.r.bottom - m.r.top) << (m.primary ? " основной" : "") << "\r\n";
  o << "ffmpeg: " << (A.ffmpeg.empty() ? std::string("нет") : A.ffmpeg) << "\r\nNDI: " << (ms::ndi::Lib::get().ok() ? "есть" : "нет") << "\r\n";
  o << "Ошибки движка: " << (A.lastErr.empty() ? std::string("нет") : A.lastErr) << "\r\nСостояние: " << A.status << "\r\n";
  { std::lock_guard<std::mutex> g(A.mm); o << "Файлов: " << A.media.size() << "\r\n"; for (auto& m : A.media) o << "  " << m->name << " · " << m->codec << " " << m->w << "×" << m->h << " " << m->fps << " к/с" << (m->err.empty() ? "" : " · " + m->err) << "\r\n"; }
  const std::wstring p = dataDir() + L"диагностика.txt"; const std::string s = "\xEF\xBB\xBF" + o.str(); FILE* f = _wfopen(p.c_str(), L"wb"); if (f) { fwrite(s.data(), 1, s.size(), f); fclose(f); ShellExecuteW(nullptr, L"open", p.c_str(), nullptr, nullptr, SW_SHOWNORMAL); A.status = "Диагностика: " + u8(p); } }
void putGen(int li, int col, const char* name) { const int g = genByName(name); if (g < 0 || li >= (int)A.layers.size()) return; Clip& C = A.layers[li].cell(col); C = Clip(); C.gen = g; C.gv = defVals(m2::kGen[g].par, m2::kGen[g].np); }
// ───────── проверка интерфейса мышью (--uitest <клипы> <отчёт.json>): настоящий курсор и кнопки Windows, как у пользователя ─────────
bool uiTest = false; int gIdConfN = 0, gIdConfAt = -1; std::wstring utOut; int utI = 0, utWait = 0; double utT0 = 0; std::ostringstream utRep; std::vector<std::string> utFails;
struct UtAct { int k; std::function<ImVec2()> at; int n; std::function<void()> fn; };  // k: 0 навести, 1 нажать, 2 отпустить, 3 ждать кадров, 4 сделать, 5 тянуть к at за n кадров
std::vector<UtAct> UT; ImVec2 utCur(0, 0), utFrom(0, 0); int utStepN = 0;
void utMouse(ImVec2 p) { POINT q = {LONG(p.x * uiScale), LONG(p.y * uiScale)}; ClientToScreen(A.hwnd, &q); SetCursorPos(q.x, q.y); utCur = p; }
void utWheel(int d) { INPUT in = {}; in.type = INPUT_MOUSE; in.mi.dwFlags = MOUSEEVENTF_WHEEL; in.mi.mouseData = DWORD(d); SendInput(1, &in, sizeof in); }
void utBtn(bool down) { INPUT in = {}; in.type = INPUT_MOUSE; in.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP; SendInput(1, &in, sizeof in); }
ImVec2 utCell(int li, int c) { for (auto& r : cellRects) if (r.li == li && r.c == c) return ImVec2((r.a.x + r.b.x) / 2, std::min(r.a.y + 30, (r.a.y + r.b.y) / 2)); return ImVec2(-1, -1); }
ImVec2 utItem(const std::string& part) { for (auto& kv : brw::rects) if (kv.first.find(part) != std::string::npos && brw::rectsF[kv.first] >= ImGui::GetFrameCount() - 3) return ImVec2(kv.second.first.x + 40, (kv.second.first.y + kv.second.second.y) / 2); return ImVec2(-1, -1); }
void utCheck(const std::string& name, bool ok, const std::string& info = "") { utRep << (utRep.tellp() > 1 ? "," : "") << "\"" << name << "\":{\"ok\":" << (ok ? "true" : "false") << ",\"info\":\"" << info << "\"}"; if (!ok) utFails.push_back(name);
  FILE* f = _wfopen(utOut.c_str(), L"wb"); if (f) { const std::string r = "{\"ok\":false,\"partial\":true,\"step\":" + std::to_string(utI) + "," + utRep.str() + "}"; fwrite(r.data(), 1, r.size(), f); fclose(f); } }  // отчёт пишется после каждой проверки — видно, где застряло
void utDrag(std::function<ImVec2()> from, std::function<ImVec2()> to) { UT.push_back({0, from, 0, nullptr}); UT.push_back({3, nullptr, 3, nullptr}); UT.push_back({1, nullptr, 0, nullptr}); UT.push_back({3, nullptr, 3, nullptr}); UT.push_back({5, to, 24, nullptr}); UT.push_back({3, nullptr, 4, nullptr}); UT.push_back({2, nullptr, 0, nullptr}); UT.push_back({3, nullptr, 6, nullptr}); }
void utClick(std::function<ImVec2()> at) { UT.push_back({0, at, 0, nullptr}); UT.push_back({3, nullptr, 3, nullptr}); UT.push_back({1, nullptr, 0, nullptr}); UT.push_back({3, nullptr, 2, nullptr}); UT.push_back({2, nullptr, 0, nullptr}); UT.push_back({3, nullptr, 4, nullptr}); }
void utDo(std::function<void()> f, int wait = 2) { UT.push_back({4, nullptr, 0, f}); UT.push_back({3, nullptr, wait, nullptr}); }
void utRBtn(bool down) { INPUT in = {}; in.type = INPUT_MOUSE; in.mi.dwFlags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP; SendInput(1, &in, sizeof in); }
void utRClick(std::function<ImVec2()> at, int wait = 4) { UT.push_back({0, at, 0, nullptr}); UT.push_back({3, nullptr, 3, nullptr}); utDo([] { utRBtn(true); }, 2); utDo([] { utRBtn(false); }, wait); }
std::vector<std::array<int, 4>> utTr;  // переход: мс, R, G, B в центре кадра
void utBuild() {
  auto solid = [](Clip& C, float r, float g2, float b) { const int g = genByName("Сплошной цвет"); C = Clip(); C.gen = g; C.gv = defVals(m2::kGen[g].par, m2::kGen[g].np); for (int i = 0; i < m2::kGen[g].np; i++) if (m2::kGen[g].par[i].t == 'c') { C.gv[i * 4] = r; C.gv[i * 4 + 1] = g2; C.gv[i * 4 + 2] = b; } };
  utDo([] { A.newComp(); for (const wchar_t* pat : {L"\\*.mov", L"\\*.mp4"}) { WIN32_FIND_DATAW fd; HANDLE f = FindFirstFileW((A.stDir + pat).c_str(), &fd); if (f != INVALID_HANDLE_VALUE) { do A.addFile(A.stDir + L"\\" + fd.cFileName); while (FindNextFileW(f, &fd)); FindClose(f); } } ui::tabRB = 4; }, 60);
  // 1) генератор из «Источников» в ячейку
  // медиа-менеджер: перекодировка идёт фоном всё время проверок, результат смотрим в самом конце
  utDo([] { gTcM = -1; std::vector<std::shared_ptr<Media>> l; { std::lock_guard<std::mutex> g(A.mm); l = A.media; }
    for (auto& m : l) { const std::string pl = lowerU8(u8(m->path)); if (pl.size() > 4 && pl.compare(pl.size() - 4, 4, ".mp4") == 0) { gTcM = m->id; gTcInfo = m->name; break; } }  // H.264 из набора проверки (сведения о файле ещё могут читаться)
    tcq::gLimitS = 1.5; if (gTcM >= 0) gTcInfo += tcq::start(gTcM, 2) ? " → в очереди HAP Q" : " → не встало: " + A.status; else gTcInfo = std::to_string(l.size()) + " файлов, ffmpeg " + (A.ffmpeg.empty() ? "нет" : "есть"); }, 2);
  utDo([] { brw::scrollTo = "Плазма"; }, 8);
  utDrag([] { return utItem("Плазма"); }, [] { return utCell(0, 3); });
  utDo([] { const Clip& K = A.layers[0].cell(3); utCheck("источник_генератор_в_ячейку", K.gen >= 0 && std::string(m2::kGen[K.gen].n) == "Плазма", K.gen >= 0 ? m2::kGen[K.gen].n : "пусто"); });
  // 2) маска LED-экрана (генератор с текстом)
  utDo([] { brw::scrollTo = "Маска LED"; }, 8);
  utDrag([] { return utItem("Маска LED"); }, [] { return utCell(1, 3); });
  utDo([] { utCheck("источник_маска_в_ячейку", A.layers[1].cell(3).cgen == cg::MASK); FDIRS = {A.stDir}; fCur = A.stDir; ui::tabRB = 2; }, 20);
  // 3) файл из «Файлов» (папка с видео, как Resolume) в ячейку
  utDo([] { ImGuiWindow* w = ImGui::FindWindowByName(ui::panelWin(ui::P_RB0 + 2).c_str()); std::string ks; for (auto& kv : brw::rectsF) if (kv.second >= ImGui::GetFrameCount() - 3) { ks += kv.first.substr(0, 16); ks += ";"; }
    const auto ents = pnl::listDir(fCur); utCheck("файлы_видны", utItem("a_hap").x >= 0, "папка " + u8(fCur) + " · файлов " + std::to_string(ents.size()) + " · окно " + (w ? (w->Active ? "видно" : "скрыто") : "нет") + " · пункты " + ks.substr(0, 200)); }, 2);
  utDo([] { std::vector<uint8_t> t; const bool ok = thumbx::dxvThumb(u8(A.stDir + L"\\a_hap.mov"), 0.5, 160, 90, t); unsigned long long lum = 0; for (size_t i = 0; i + 3 < t.size(); i += 4) lum += t[i] + t[i + 1] + t[i + 2];  // свой декодер миниатюр (для DXV, который ffmpeg не читает)
    char b[96]; snprintf(b, sizeof b, "свой декодер %d, яркость %llu", ok, t.empty() ? 0ull : lum / (t.size() / 4 * 3)); utCheck("миниатюра_своим_декодером", ok && lum / std::max<size_t>(1, t.size() / 4 * 3) > 10, b); }, 1);
  utDo([] { gPvFile = Clip(); gPvFile.media = A.addFile(A.stDir + L"\\a_hap.mov"); gPvFileOn = true; A.selC = -1; }, 50);  // двойной щелчок в «Файлах» — файл в превью
  utDo([] { char b[64]; snprintf(b, sizeof b, "кадр превью %d, файл %d", int(A.pvHas), int(gPvFileOn)); utCheck("файл_в_превью", A.pvHas && gPvFileOn, b); gPvFileOn = false; }, 2);
  utDo([] { std::string miss; Clip K; Layer& L = A.layers[0];  // шестерёнка везде: каждое имя параметра из панелей находится анимацией
    for (const char* n : {"Прозрачность", "Скорость", "Громкость", "Панорама", "Позиция X", "Позиция Y", "Масштаб", "Ширина", "Высота", "Поворот", "Поворот X", "Поворот Y", "Привязка", "Привязка Y"}) if (!clipField(K, n)) miss += std::string(" клип:") + n;
    for (const char* n : {"Мастер", "Прозрачность", "Громкость", "Панорама", "Позиция X", "Масштаб", "Ширина", "Поворот", "Привязка"}) if (!layerField(L, n)) miss += std::string(" слой:") + n;
    for (const char* n : {"Мастер", "Скорость", "Прозрачность", "Положение", "Затемнение", "Время перехода", "Громкость", "Панорама"}) if (!compField(A.cmp, n)) miss += std::string(" комп:") + n;
    utCheck("шестерёнка_везде_работает", miss.empty(), miss.empty() ? "все параметры находятся" : miss); }, 1);
  // шестерёнки по-настоящему: раскрыть всё, собрать каждую нарисованную ⚙ клипа/слоя/композиции и проверить, что её анимация находит поле
  utDo([] { static std::map<AnMap*, std::set<std::string>>* seen = new std::map<AnMap*, std::set<std::string>>(); gAnSeenP = seen; seen->clear();
    pp::anSeen = [](AnMap* m, const std::string& k) { if (gAnSeenP) (*gAnSeenP)[m].insert(k); }; pp::forceOpen = true;
    gGs = {A.selL, A.selC, ui::tabRB, -1, 0, 0, 0};
    for (int li = 0; li < (int)A.layers.size(); li++) for (int c = 0; c < COLS; c++) if (A.layers[size_t(li)].cell(c).media >= 0) { A.selL = li; A.selC = c; if (A.layers[size_t(li)].active < 0) { A.trigger(li, c); gGs[3] = li; } goto found; }
    found: if (A.selL >= 0 && A.selC >= 0) { Clip& K = A.layers[size_t(A.selL)].cell(A.selC); Layer& L = A.layers[size_t(A.selL)]; gGs[4] = K.fx.empty(); gGs[5] = A.cmp.fx.empty(); gGs[6] = L.fx.empty();
      if (K.fx.empty()) addFx(K.fx, 0, -1); if (A.cmp.fx.empty()) addFx(A.cmp.fx, 0, -1); if (L.fx.empty()) addFx(L.fx, 0, -1); }
    ui::tabRB = 1; }, 8);
  utDo([] { ui::tabRB = 0; }, 8);
  utDo([] { pp::forceOpen = false; pp::anSeen = nullptr; std::string miss; int n = 0, unk = 0;
    for (auto& kv : *gAnSeenP) { AnMap* m = kv.first; std::function<float*(const std::string&)> f;
      if (m == &A.cmp.an) f = [](const std::string& k) { return compField(A.cmp, k); };
      for (auto& x : A.cmp.fx) if (m == &x.an) f = [&x](const std::string& k) { return fxField(x, k); };
      for (auto& L : A.layers) { if (m == &L.an) f = [&L](const std::string& k) { return layerField(L, k); }; for (auto& x : L.fx) if (m == &x.an) f = [&x](const std::string& k) { return fxField(x, k); };
        for (auto& row : L.dk) for (auto& K : row) { if (m == &K.an) f = [&K](const std::string& k) { return clipField(K, k); }; for (auto& x : K.fx) if (m == &x.an) f = [&x](const std::string& k) { return fxField(x, k); }; } }
      if (!f) { unk += (int)kv.second.size(); continue; }
      for (auto& k : kv.second) { n++; if (!f(k)) miss += " «" + k + "»"; } }
    char b[96]; snprintf(b, sizeof b, "шестерёнок %d, чужих карт %d", n, unk);
    utCheck("каждая_шестерёнка_анимирует", miss.empty() && n >= 20, std::string(b) + (miss.empty() ? "" : " · не находятся:" + miss)); gAnSeenP = nullptr;
    if (A.selL >= 0 && A.selC >= 0) { Clip& K = A.layers[size_t(A.selL)].cell(A.selC); Layer& L = A.layers[size_t(A.selL)]; if (gGs[4]) K.fx.clear(); if (gGs[5]) A.cmp.fx.clear(); if (gGs[6]) L.fx.clear(); }  // вернуть как было — дальше идут свои проверки
    if (gGs[3] >= 0) A.stopLayer(gGs[3]); A.selL = gGs[0]; A.selC = gGs[1]; ui::tabRB = gGs[2]; }, 10);
  // пресет выхода = формат Resolume: свой XML туда-обратно, чужой (без нашего комментария) по геометрии, настоящий срез из Resolume с поворотом, DMX-экран сохраняется
  utDo([] { std::string info; bool ok = true; const auto keep = SCR; const auto keepD = gResDmx;
    Screen S = newScreen(1); S.name = "Стена"; S.w = 3584; S.h = 1536; Slice a = S.sl[0]; a.name = "Поворот"; a.in[0] = 1280; a.in[1] = 256; a.in[2] = 1536; a.in[3] = 512; a.out[0] = 2816; a.out[1] = 768; a.out[2] = 1536; a.out[3] = 512; a.out[4] = -90; a.br = 25; a.rgb[2] = -40; a.flip = 1; a.src = 2;
    Slice g = S.sl[0]; g.name = "Сетка"; g.corner = true; g.gx = 2; g.gy = 2; const float P[8] = {10, 20, 1900, 5, 1910, 1070, 0, 1060}; for (int i = 0; i < 8; i++) g.pts[i] = P[i]; warpFromCorners(g); g.wp[8] += 37; g.wp[9] -= 21; g.bez = true;
    S.sl = {a, g}; SMask m; S.mk.push_back(m); gResDmx = {"<DmxScreen name=\"Lumiverse 1\" uniqueId=\"1\" LumiverseId=\"0\"><layers><DmxSlice uniqueId=\"2\"/></layers></DmxScreen>"};
    const std::string x = resExport({S}, "проверка");
    std::vector<Screen> V; std::string inf; ok &= resImport(x, V, inf) && V.size() == 1 && V[0].sl.size() == 2 && V[0].mk.size() == 1 && gResDmx.size() == 1; info += "свой: " + inf;
    // как из Resolume: без нашего комментария
    std::string y = x; const size_t c0 = y.find("<!-- ms2:"); if (c0 != std::string::npos) y.erase(c0, y.find("-->", c0) + 3 - c0);
    std::vector<Screen> W; ok &= resImport(y, W, inf) && W.size() == 1 && W[0].sl.size() == 2 && W[0].w == 3584; info += " · чужой: " + inf;
    if (W.size() == 1 && W[0].sl.size() == 2) { const Slice& r = W[0].sl[0]; const Slice& q = W[0].sl[1]; char b[200];
      const bool geo = std::fabs(r.out[0] - 2816) < 1 && std::fabs(r.out[1] - 768) < 1 && std::fabs(r.out[2] - 1536) < 1 && std::fabs(r.out[3] - 512) < 1 && std::fabs(r.out[4] + 90) < .1f && std::fabs(r.br - 25) < .5f && std::fabs(r.rgb[2] + 40) < .5f && r.flip == 1 && r.src == 2;
      const bool grd = q.corner && q.gx == 2 && q.gy == 2 && q.wp.size() == 18 && std::fabs(q.wp[8] - g.wp[8]) < .5f && q.bez;
      snprintf(b, sizeof b, " · поворот %.0f°, центр %.0f,%.0f, %s, сетка %s", r.out[4], r.out[0], r.out[1], geo ? "цвет/flip/слой ок" : "НЕ ТО", grd ? "ок" : "НЕ ТА"); info += b; ok &= geo && grd; }
    // настоящий срез из Resolume 7.18 (nora out, Slice 2 — повёрнут на −90°)
    const std::string real = "<?xml version=\"1.0\" encoding=\"utf-8\"?><XmlState name=\"nora out\"><ScreenSetup name=\"ScreenSetup\"><screens><Screen name=\"Screen 1\"><Params name=\"Params\"><Param name=\"Name\" T=\"STRING\" default=\"\" value=\"Screen 1\"/></Params><layers>"
      "<Slice uniqueId=\"1\"><Params name=\"Common\"><Param name=\"Name\" T=\"STRING\" default=\"Layer\" value=\"Slice 2\"/></Params><Params name=\"Input\"><ParamChoice name=\"Input Source\" default=\"0:1\" value=\"0:1\" storeChoices=\"0\"/></Params>"
      "<InputRect orientation=\"0\"><v x=\"512\" y=\"0\"/><v x=\"2048\" y=\"0\"/><v x=\"2048\" y=\"512\"/><v x=\"512\" y=\"512\"/></InputRect>"
      "<OutputRect orientation=\"-1.5707700252532958984\"><v x=\"2559.95947265625\" y=\"1535.986572265625\"/><v x=\"2560\" y=\"-0.013447064906358718872\"/><v x=\"3072.00048828125\" y=\"1.933053135871887207e-05\"/><v x=\"3071.9599609375\" y=\"1536\"/></OutputRect>"
      "</Slice></layers><OutputDevice><OutputDeviceVirtual name=\"Screen 1\" deviceId=\"VirtualScreen 1\" width=\"3584\" height=\"1536\"/></OutputDevice></Screen></screens></ScreenSetup></XmlState>";
    std::vector<Screen> R; ok &= resImport(real, R, inf) && R.size() == 1 && R[0].sl.size() == 1 && R[0].w == 3584;
    if (R.size() == 1 && R[0].sl.size() == 1) { const Slice& r = R[0].sl[0]; char b[160]; const bool rr = std::fabs(r.out[4] + 90) < .1f && std::fabs(r.out[0] - 2816) < 1 && std::fabs(r.out[2] - 1536) < 1 && std::fabs(r.out[3] - 512) < 1 && std::fabs(r.in[0] - 1280) < 1 && !r.corner;
      snprintf(b, sizeof b, " · Resolume: «%s» %.1f° %.0f×%.0f в %.0f,%.0f%s", r.name.c_str(), r.out[4], r.out[2], r.out[3], r.out[0], r.out[1], rr ? "" : " НЕ ТО"); info += b; ok &= rr; }
    SCR = keep; gResDmx = keepD; scrDirty = true;
    utCheck("пресет_выхода_как_resolume", ok, info); }, 1);
  utDrag([] { return utItem("a_hap"); }, [] { return utCell(2, 4); });
  utDo([] { utCheck("файл_из_браузера_в_ячейку", A.layers[2].cell(4).media >= 0); ui::tabRB = 3; }, 20);
  // 4) эффект на клип
  utDo([] { const int d = fxByKey("invrgb"); brw::scrollTo = d >= 0 ? m2::kFx[d].n : "Инверсия"; }, 8);
  utDrag([] { const int d = fxByKey("invrgb"); return utItem(d >= 0 ? m2::kFx[d].n : "Инверсия"); }, [] { return utCell(0, 3); });
  utDo([] { utCheck("эффект_на_клип", !A.layers[0].cell(3).fx.empty(), std::to_string(A.layers[0].cell(3).fx.size())); });
  // 5) файл из Проводника на ячейку (WM_DROPFILES с точкой броска)
  utDo([] { ImVec2 p = utCell(1, 2); std::wstring f; { WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((A.stDir + L"\\*.mp4").c_str(), &fd); if (h != INVALID_HANDLE_VALUE) { f = A.stDir + L"\\" + fd.cFileName; FindClose(h); } }
    const size_t sz = sizeof(DROPFILES) + (f.size() + 2) * sizeof(wchar_t); HGLOBAL g = GlobalAlloc(GHND, sz); DROPFILES* df = (DROPFILES*)GlobalLock(g); df->pFiles = sizeof(DROPFILES); df->pt.x = LONG(p.x); df->pt.y = LONG(p.y); df->fNC = FALSE; df->fWide = TRUE;
    memcpy((char*)df + sizeof(DROPFILES), f.c_str(), f.size() * sizeof(wchar_t)); GlobalUnlock(g); SendMessageW(A.hwnd, WM_DROPFILES, (WPARAM)g, 0); }, 10);
  utDo([] { utCheck("файл_из_проводника_в_ячейку", A.layers[1].cell(2).media >= 0); });
  // 6) перенос клипа из ячейки в ячейку
  utDrag([] { for (auto& r : cellRects) if (r.li == 0 && r.c == 3) return ImVec2((r.a.x + r.b.x) / 2, r.b.y - 8); return ImVec2(-1, -1); }, [] { return utCell(0, 1); });
  utDo([] { utCheck("перенос_клипа", A.layers[0].cell(1).gen >= 0 && A.layers[0].cell(3).empty(), "кадров/с " + std::to_string(int(ImGui::GetIO().Framerate)) + " · в 3: " + std::to_string(A.layers[0].cell(3).gen) + " · в 1: " + std::to_string(A.layers[0].cell(1).gen)); });
  // 7) щелчок по клипу — запуск
  utClick([] { return utCell(2, 4); });
  utDo([] { utCheck("щелчок_запуск", A.layers[2].active == 4, std::to_string(A.layers[2].active)); }, 10);
  // 8) плавный переход красный → синий (слой 0, 0,5 с): цвет центра каждый кадр
  utDo([=] { for (int i = 0; i < 3; i++) A.stopLayer(i); Layer& L = A.layers[0]; L.trans = 1; L.tdur = 0.5f; solid(L.cell(7), 1, 0, 0); solid(L.cell(8), 0, 0, 1); A.trigger(0, 7); }, 40);
  utDo([] { A.trigger(0, 8); utT0 = tcx::nowS(); utTr.clear(); }, 0);
  for (int i = 0; i < 70; i++) utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + W / 2) * 4]; utTr.push_back({int((tcx::nowS() - utT0) * 1000), q[0], q[1], q[2]}); } }, 0);
  utDo([] { bool mono = true, dark = false; int pr = 999; for (auto& t : utTr) { if (t[1] > pr + 25) mono = false; pr = t[1]; if (t[1] + t[3] < 225) dark = true; }  // наплыв без провала: красный + синий ≈ 255 на каждом кадре
    const bool end = !utTr.empty() && utTr.back()[3] > 200 && utTr.back()[1] < 40; std::string s; for (auto& t : utTr) { if (t[0] > 1500) break; s += std::to_string(t[0]) + ":" + std::to_string(t[1]) + "/" + std::to_string(t[3]) + " "; }
    utCheck("переход_плавный", mono && !dark && end, s); });
  // повторный щелчок по играющему клипу: перезапуск без провала в чёрное (генератор и видео через ffmpeg)
  utDo([=] { for (int i = 0; i < 3; i++) A.stopLayer(i); Layer& L = A.layers[0]; L.trans = 1; L.tdur = 0.5f; solid(L.cell(3), 1, 0, 0); A.trigger(0, 3); }, 40);
  utDo([] { utTr.clear(); }, 0); utClick([] { return utCell(0, 3); });
  for (int i = 0; i < 25; i++) utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + W / 2) * 4]; utTr.push_back({0, q[0], q[1], q[2]}); } }, 0);
  utDo([] { int mn = 999; for (auto& t : utTr) mn = std::min(mn, t[1]); utCheck("повторный_щелчок_генератор", !utTr.empty() && mn > 200 && A.layers[0].active == 3, "мин. красный " + std::to_string(mn) + " · кадров " + std::to_string(utTr.size())); A.stopLayer(0); });
  utDo([] { Layer& L = A.layers[1]; L.trans = 1; L.tdur = 0.5f; A.trigger(1, 2); }, 70);
  utDo([] { utTr.clear(); }, 0); utClick([] { return utCell(1, 2); });
  for (int i = 0; i < 25; i++) utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; if (px.size() >= size_t(W) * H * 4) { long long sm = 0; int n = 0; for (int y = H / 8; y < H; y += H / 8) for (int x = W / 8; x < W; x += W / 8) { const uint8_t* q = &px[(size_t(y) * W + x) * 4]; sm += q[0] + q[1] + q[2]; n++; } utTr.push_back({0, int(sm / std::max(1, n)), 0, 0}); } }, 0);
  utDo([] { int mn = 9999, mxv = 0; for (auto& t : utTr) { mn = std::min(mn, t[1]); mxv = std::max(mxv, t[1]); } utCheck("повторный_щелчок_видео", !utTr.empty() && mxv > 20 && mn > mxv / 3, "яркость мин " + std::to_string(mn) + " макс " + std::to_string(mxv)); A.stopLayer(1); });
  // щелчок по пустой ячейке гасит слой; щелчок по картинке клипа — запуск и этот клип в превью
  utDo([] { A.selL = 2; A.selC = 4; A.trigger(0, 1); }, 20); utClick([] { return utCell(0, 3 + 0 * 0); });
  utDo([] { A.layers[0].cell(3) = Clip(); }, 2); utClick([] { return utCell(0, 3); });
  utDo([] { utCheck("пустая_ячейка_гасит_слой", A.layers[0].active < 0, std::to_string(A.layers[0].active)); A.selL = 2; A.selC = 4; A.trigger(1, 2); }, 20);
  utClick([] { return utCell(1, 2); });
  utDo([] { utCheck("щелчок_по_клипу_запуск_и_превью", A.selL == 1 && A.selC == 2 && A.layers[1].active == 2, std::to_string(A.selL) + "," + std::to_string(A.selC) + " играет " + std::to_string(A.layers[1].active)); A.stopLayer(1); });
  // BPM-синхро: клип на 4 удара при 120 BPM = 2 с на проход, т. е. скорость ×2 для клипа 4 с
  static double bp0 = 0, bt0 = 0;
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); Layer& L = A.layers[2]; L.trans = 0; Clip& K = L.cell(4); K.tmode = 1; K.beats = 4; K.speed = 1; A.cmp.bpm = 120; A.trigger(2, 4); }, 15);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); bp0 = m ? A.posOf(A.layers[2].curId) * m->dur : 0; bt0 = A.core.now(); }, 8);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); const double d = m ? m->dur : 0; double p1 = A.posOf(A.layers[2].curId) * d, dp = p1 - bp0; if (dp < 0) dp += d; const double r = dp / std::max(1e-3, A.core.now() - bt0);
    char b[80]; snprintf(b, sizeof b, "скорость %.2f (нужно 2.00 при длине %.2f с)", r, d); utCheck("транспорт_bpm", d > 0 && std::fabs(r - 2) < 0.25, b); A.layers[2].cell(4).tmode = 0; A.stopLayer(2); });
  // Таймкод: начало клипа 00:00:09:00, таймкод 00:00:10:00 и идёт — клип на ~1 с; таймкод встал — кадр стоит
  utDo([] { TCS.src = 0; tcApply(); TCS.fps = 1; TCS.base = 10; TCS.t0 = tcx::nowS(); TCS.run = true; Clip& K = A.layers[2].cell(4); K.tmode = 2; K.tco = "00:00:09:00"; K.loop = 0; A.trigger(2, 4); }, 15);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); const double d = m ? m->dur : 0, p = A.posOf(A.layers[2].curId) * d, want = std::fmod(tcNow() - 9, d);
    char b[96]; snprintf(b, sizeof b, "клип %.3f с, таймкод велит %.3f с", p, want); utCheck("транспорт_таймкод_идёт", d > 0 && std::fabs(p - want) < 0.15, b);
    TCS.base = tcNow(); TCS.run = false; bp0 = -1; }, 10);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); bp0 = m ? A.posOf(A.layers[2].curId) * m->dur : 0; }, 10);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); const double p = m ? A.posOf(A.layers[2].curId) * m->dur : 0; char b[64]; snprintf(b, sizeof b, "было %.3f, стало %.3f", bp0, p);
    utCheck("транспорт_таймкод_стоит", std::fabs(p - bp0) < 0.02, b); });
  utDo([] { TCS.base = 2; TCS.t0 = tcx::nowS(); }, 12);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); const double d = m ? m->dur : 0, p = A.posOf(A.layers[2].curId) * d, want = std::fmod(std::max(0.0, tcNow() - 9), d);
    char b[96]; snprintf(b, sizeof b, "перемотали TC назад: клип %.3f, нужно %.3f", p, want); utCheck("транспорт_таймкод_перемотка", std::fabs(p - want) < 0.1, b);
    A.layers[2].cell(4).tmode = 0; A.stopLayer(2); TCS.base = 0; TCS.run = false; });
  // плейбек по ТС: время ещё не пришло — клипа не видно; ТС пропал в режиме «идёт дальше» — клип играет
  static double fr0 = -1; static int befLum = -1;
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); TCS.base = 10; TCS.t0 = tcx::nowS(); TCS.run = true; Clip& K = A.layers[2].cell(4); K.tmode = 2; K.tco = "00:00:30:00"; K.loop = 0; K.tcFree = true; A.layers[2].trans = 0; A.trigger(2, 4); }, 20);
  utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; befLum = 0; if (px.size() >= size_t(W) * H * 4) for (int k = 0; k < 9; k++) { const uint8_t* q = &px[(size_t(H * (k / 3 + 1) / 4) * W + W * (k % 3 + 1) / 4) * 4]; befLum = std::max(befLum, int(q[0]) + q[1] + q[2]); }
    TCS.base = 31; TCS.t0 = tcx::nowS(); }, 20);
  utDo([] { TCS.base = tcNow(); TCS.run = false; }, 20);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); fr0 = m ? A.posOf(A.layers[2].curId) * m->dur : -1; }, 15);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); const double p = m ? A.posOf(A.layers[2].curId) * m->dur : -1; char b[96]; snprintf(b, sizeof b, "до начала яркость %d; ТС пропал: было %.3f, стало %.3f", befLum, fr0, p);
    const double du = m ? m->dur : 1, adv = std::fmod(p - fr0 + du, du); /* клип по кругу — мог перейти через конец */ utCheck("тс_до_начала_пусто_и_идёт_дальше", befLum < 20 && fr0 >= 0 && adv > 0.05 && adv < 3.0, b); Clip& K = A.layers[2].cell(4); K.tmode = 0; K.tcFree = false; A.stopLayer(2); TCS.base = 0; TCS.run = false; }, 2);
  // режимы цикла: «один раз и убрать» — слой гаснет, «один раз и стоп» — стоит на последнем кадре
  utDo([] { Layer& L = A.layers[2]; L.trans = 0; Clip& K = L.cell(4); K.tmode = 0; K.speed = 4; K.loop = 1; A.trigger(2, 4); }, 70);
  utDo([] { utCheck("цикл_один_раз_и_убрать", A.layers[2].active < 0, std::to_string(A.layers[2].active)); Clip& K = A.layers[2].cell(4); K.loop = 3; A.trigger(2, 4); }, 70);
  utDo([] { const double p = A.posOf(A.layers[2].curId); char b[48]; snprintf(b, sizeof b, "слой %d, позиция %.3f", A.layers[2].active, p); utCheck("цикл_один_раз_и_стоп", A.layers[2].active == 4 && p > 0.98, b);
    Clip& K = A.layers[2].cell(4); K.loop = 0; K.speed = 1; A.stopLayer(2); }, 2);
  // стиль запуска мышью: «Пианино» — отпустил, слой гаснет; «Переключатель» — второй щелчок гасит
  utDo([] { A.layers[2].cell(4).trig = 1; }, 2); utClick([] { return utCell(2, 4); });
  utDo([] { utCheck("запуск_пианино", A.layers[2].active < 0, std::to_string(A.layers[2].active)); A.layers[2].cell(4).trig = 2; }, 4);
  utClick([] { return utCell(2, 4); }); utDo([] { utCheck("запуск_переключатель_вкл", A.layers[2].active == 4, std::to_string(A.layers[2].active)); }, 4);
  utClick([] { return utCell(2, 4); }); utDo([] { utCheck("запуск_переключатель_выкл", A.layers[2].active < 0, std::to_string(A.layers[2].active)); A.layers[2].cell(4).trig = 0; }, 4);
  // слой «в строку»: щелчок по подписи запускает клип
  utDo([] { A.stopLayer(2); A.layers[2].cmpct = true; }, 6); utClick([] { return utCell(2, 4); });
  utDo([] { utCheck("слой_в_строку_запуск", A.layers[2].active == 4, std::to_string(A.layers[2].active)); A.layers[2].cmpct = false; A.stopLayer(2); }, 4);
  // картинка как клип (PNG): в ячейку, запуск — на выходе её цвет; снимок выхода ложится в медиатеку
  static int imgId = -1;
  utDo([] { std::vector<uint8_t> px(64 * 36 * 4); for (size_t i = 0; i < px.size(); i += 4) { px[i] = 230; px[i + 1] = 20; px[i + 2] = 200; px[i + 3] = 255; } wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH, tp);
    const std::wstring f = std::wstring(tp) + L"ms2-uitest.png"; savePngRGBA(f, px, 64, 36); imgId = A.addFile(f); }, 30);
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); Clip& K = A.layers[0].cell(2); K = Clip(); K.media = imgId; A.layers[0].trans = 0; A.trigger(0, 2); }, 20);
  utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; int r = -1, g = -1, b = -1; if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + W / 2) * 4]; r = q[0]; g = q[1]; b = q[2]; }
    auto m = A.byId(imgId); char t[96]; snprintf(t, sizeof t, "центр %d,%d,%d · картинка %d×%d", r, g, b, m ? m->w : 0, m ? m->h : 0); utCheck("картинка_png_на_выходе", r > 200 && g < 60 && b > 170, t);
    const size_t n0 = A.media.size(); snapshot(); utCheck("снимок_в_медиатеку", A.media.size() == n0 + 1, A.status); A.stopLayer(0); }, 2);
  // режим размера (⤢) меняется у играющего клипа: 1:1 — угол кадра пустой, «Растянуть» — картинка до краёв
  static int fitA = -1, fitB = -1; auto cornerR = [] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W; return px.size() >= size_t(W) * A.cmp.H * 4 ? int(px[(size_t(10) * W + 10) * 4]) : -1; };
  utDo([] { Clip& K = A.layers[0].cell(2); K.fit = 3; A.layers[0].trans = 0; A.trigger(0, 2); }, 20);
  utDo([=] { fitA = cornerR(); A.layers[0].cell(2).fit = 2; }, 12);
  utDo([=] { fitB = cornerR(); char t[64]; snprintf(t, sizeof t, "угол: 1:1 — %d, растянуть — %d", fitA, fitB); utCheck("размер_клипа_на_ходу", fitA >= 0 && fitA < 30 && fitB > 200, t); A.stopLayer(0); }, 2);
  // цель «Выбранный слой»: клип слоя 3 играет в выбранном слое 1, его ячейка не горит
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); Clip& K = A.layers[2].cell(4); K.tgt = 1; A.selL = 0; A.selC = -1; }, 2); utClick([] { return utCell(2, 4); });
  utDo([] { char b[64]; snprintf(b, sizeof b, "слой1 %d, слой3 %d", A.layers[0].active, A.layers[2].active); utCheck("цель_выбранный_слой", A.layers[0].active == EXTC && A.layers[0].live().media == A.layers[2].cell(4).media && A.layers[2].active < 0, b);
    A.layers[2].cell(4).tgt = -1; A.stopLayer(0); }, 4);
  // «Композиция → Цель клипа → Выбранный слой» действует на все клипы (как Active Layer в Resolume); выбранный слой не меняется
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); A.cmp.deftgt = 1; gDefTgt = 1; A.layers[2].cell(4).tgt = -1; A.selL = 0; A.selC = -1; }, 2); utClick([] { return utCell(2, 4); });
  utDo([] { char b[64]; snprintf(b, sizeof b, "слой1 %d, слой3 %d, выбран %d", A.layers[0].active, A.layers[2].active, A.selL); utCheck("цель_композиции_выбранный_слой", A.layers[0].active == EXTC && A.layers[2].active < 0 && A.selL == 0 && A.layers[0].isFrom(2, 4), b);
    A.cmp.deftgt = 0; gDefTgt = 0; A.stopLayer(0); }, 4);
  // Beat Snap «1 удар» при 60 BPM: щелчок ждёт следующей доли (не позже 1 с), запуск — на доле
  static double bsT = 0;
  utDo([] { A.cmp.bpm = 60; A.cmp.snap = 1; metroOff = A.core.now() - 0.3; A.stopLayer(2); bsT = A.core.now(); A.triggerQ(2, 4); utCheck("beat_snap_ждёт", A.layers[2].active < 0 && A.pending(2, 4), std::to_string(A.pend.size())); }, 0);
  for (int i = 0; i < 30; i++) utDo([] { if (A.layers[2].active == 4 && bsT > 0) { const double w = A.core.now() - bsT; char b[64]; snprintf(b, sizeof b, "запуск через %.3f с (доля через 0.700)", w); utCheck("beat_snap_на_доле", w > 0.6 && w < 0.9, b); bsT = 0; } }, 0);
  utDo([] { if (bsT > 0) utCheck("beat_snap_на_доле", false, "не запустился"); A.cmp.snap = 0; A.cmp.bpm = 120; A.stopLayer(2); }, 2);
  // миниатюра из текущего кадра: своя картинка клипа (PNG 160×90), «Сбросить» — обратно
  utDo([] { A.selL = 0; A.selC = 2; thumbFromFrame(); const bool ok = !A.layers[0].cell(2).thumbF.empty() && GetFileAttributesW(wd(A.layers[0].cell(2).thumbF).c_str()) != INVALID_FILE_ATTRIBUTES && customThumb(A.layers[0].cell(2).thumbF);
    utCheck("миниатюра_из_кадра", ok, A.layers[0].cell(2).thumbF); A.layers[0].cell(2).thumbF.clear(); }, 2);
  // обрезка: начало 1 с, конец 2.4 с, вырез 1.4–1.8 — позиция всегда внутри и мимо выреза
  static double trMin = 1e9, trMax = -1; static int trIn = 0;
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); Clip& K = A.layers[2].cell(4); K.tmode = 0; K.speed = 1; K.loop = 0; K.trim.inS = 1; K.trim.outS = 2.4; K.trim.cuts = {{1.4, 1.8}}; A.layers[2].trans = 0; A.trigger(2, 4); trMin = 1e9; trMax = -1; trIn = 0; }, 10);
  for (int i = 0; i < 40; i++) utDo([] { auto m = A.byId(A.layers[2].cell(4).media); if (!m) return; const double t = A.posOf(A.layers[2].curId) * m->dur; trMin = std::min(trMin, t); trMax = std::max(trMax, t); if (t > 1.45 && t < 1.75) trIn++; }, 0);
  utDo([] { char b[96]; snprintf(b, sizeof b, "мин %.2f, макс %.2f, в вырезе %d", trMin, trMax, trIn); utCheck("обрезка_и_вырез", trMin >= 0.98 && trMax <= 2.42 && trIn == 0, b); A.layers[2].cell(4).trim = ms::Trim(); A.stopLayer(2); }, 2);
  // превью: выбранный, но не запущенный клип виден в превью (со своими настройками), в эфир не попадает
  utDo([=] { for (int i = 0; i < 3; i++) A.stopLayer(i); solid(A.layers[1].cell(6), 0, 1, 0); A.layers[1].cell(6).op = 1; A.selL = 1; A.selC = 6; }, 12);
  utDo([] { int g = -1; std::vector<uint8_t> px; if (A.pvHas) if (auto sv = A.comp.capSrv(62)) { ComPtr<ID3D11Resource> r; sv->GetResource(&r); ComPtr<ID3D11Texture2D> t; r.As(&t); if (t && A.comp.readback(t.Get(), px) && px.size() >= size_t(A.cmp.W) * A.cmp.H * 4) g = px[(size_t(A.cmp.H / 2) * A.cmp.W + A.cmp.W / 2) * 4 + 1]; }
    std::vector<uint8_t> o; A.comp.readback(A.comp.out(), o); int og = o.size() >= size_t(A.cmp.W) * A.cmp.H * 4 ? o[(size_t(A.cmp.H / 2) * A.cmp.W + A.cmp.W / 2) * 4 + 1] : -1;
    char b[64]; snprintf(b, sizeof b, "превью зелёный %d, эфир зелёный %d", g, og); utCheck("превью_не_запущенного_клипа", g > 200 && og < 40, b); }, 2);
  // выход OSC: запуск колонки — пульту уходит /composition/columns/N/connect
  static SOCKET oscT = INVALID_SOCKET;
  utDo([] { oscT = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(7099); inet_pton(AF_INET, "127.0.0.1", &a.sin_addr); bind(oscT, (sockaddr*)&a, sizeof a); u_long nb = 1; ioctlsocket(oscT, FIONBIO, &nb);
    oscOutOn = true; oscOutHost = "127.0.0.1"; oscOutPort = 7099; A.triggerColumn(2); }, 6);
  utDo([] { char b[512]; std::string got; int n; while ((n = recv(oscT, b, sizeof b, 0)) > 0) got += std::string(b, strnlen(b, size_t(n))) + " "; closesocket(oscT); oscOutOn = false;
    utCheck("osc_выход_колонка", got.find("/composition/columns/3/connect") != std::string::npos, got); for (int i = 0; i < 3; i++) A.stopLayer(i); }, 2);
  // панели перетаскиваются за вкладку (как Resolume): «Слой» — во вкладки монитора превью
  utDo([] { ui::dockReset = true; ui::tabRB = 1; }, 8);
  utDrag([] { return ui::tabRc[ui::P_RB0 + 1].GetCenter(); }, [] { return ui::slotRc[2].GetCenter(); });
  utDo([] { ImGuiWindow* a = ImGui::FindWindowByName(ui::panelWin(ui::P_RB0 + 1).c_str()), *b = ImGui::FindWindowByName(ui::panelWin(ui::P_MONP).c_str());
    const bool ok = a && b && a->DockId && a->DockId == b->DockId; char t[96]; snprintf(t, sizeof t, "слой в области %08x, превью %08x", a ? a->DockId : 0, b ? b->DockId : 0);
    utCheck("панель_перетаскивается", ok, t); ui::dockReset = true; ui::lastTabRB = -1; }, 6);
  // на границу между панелями — новая полоса (как Resolume): «Слой» между сеткой и мониторами
  utDo([] { ui::tabRB = 1; }, 8);
  utDrag([] { return ui::tabRc[ui::P_RB0 + 1].GetCenter(); }, [] { return ImVec2(ui::slotRc[1].GetCenter().x, (ui::slotRc[0].Max.y + ui::slotRc[1].Min.y) * 0.5f); });
  utDo([] { ImGuiWindow* a = ImGui::FindWindowByName(ui::panelWin(ui::P_RB0 + 1).c_str()); bool alone = a && a->DockIsActive && a->DockNode && a->DockNode->Windows.Size == 1; float y = a ? a->Pos.y : -1;
    const bool between = a && y >= ui::slotRc[0].Min.y && a->Pos.y + a->Size.y <= ui::slotRc[1].Max.y + 4; char t[96]; snprintf(t, sizeof t, "отдельно %d, y %.0f, высота %.0f", (int)alone, y, a ? a->Size.y : -1.f);
    utCheck("панель_на_границу_новая_полоса", alone && between, t); ui::dockReset = true; ui::lastTabRB = -1; }, 6);
  // к краю панели (как Resolume): «Слой» к правому краю монитора превью — встаёт рядом справа, а не вкладкой
  utDo([] { ui::tabRB = 1; }, 8);
  utDrag([] { return ui::tabRc[ui::P_RB0 + 1].GetCenter(); }, [] { return ImVec2(ui::slotRc[2].Max.x - 12, ui::slotRc[2].GetCenter().y); });
  utDo([] { ImGuiWindow* a = ImGui::FindWindowByName(ui::panelWin(ui::P_RB0 + 1).c_str()), *b = ImGui::FindWindowByName(ui::panelWin(ui::P_MONP).c_str());
    const bool ok = a && b && a->DockIsActive && a->DockNode && a->DockNode->Windows.Size == 1 && a->DockId != b->DockId && a->Pos.x > b->Pos.x + 10 && std::fabs(a->Pos.y - b->Pos.y) < 40;
    char t[128]; snprintf(t, sizeof t, "слой x %.0f y %.0f, превью x %.0f y %.0f", a ? a->Pos.x : -1.f, a ? a->Pos.y : -1.f, b ? b->Pos.x : -1.f, b ? b->Pos.y : -1.f); utCheck("панель_к_краю_рядом", ok, t); ui::dockReset = true; ui::lastTabRB = -1; }, 6);
  // третий монитор (как Resolume): встаёт рядом с монитором превью, источник — выход экрана
  utDo([] { gMonOn[2] = true; gMonSrc[2] = -1; }, 10);
  utDo([] { ImGuiWindow* a = ImGui::FindWindowByName(ui::panelWin(ui::P_MON3).c_str()), *b = ImGui::FindWindowByName(ui::panelWin(ui::P_MONP).c_str());
    const bool ok = a && b && a->DockIsActive && a->Pos.x > b->Pos.x + 10; char t[96]; snprintf(t, sizeof t, "монитор 3 x %.0f, в раскладке %d", a ? a->Pos.x : -1.f, a ? (int)a->DockIsActive : -1);
    utCheck("третий_монитор", ok, t); gMonOn[2] = false; ui::dockReset = true; }, 6);
  // шкала клипа: щелчок по 80 % — видео в эфире перематывается туда (раньше движок перематывал один раз и не слушал дальше)
  static int skL = -1, skC = -1; static Clip skKeep;
  utDo([] { for (int li = 0; li < (int)A.layers.size() && skL < 0; li++) for (int c = 0; c < COLS && skL < 0; c++) { const Clip& K = A.layers[size_t(li)].cell(c); auto m = K.media >= 0 ? A.byId(K.media) : nullptr; if (m && !m->img && m->dur >= 2) { skL = li; skC = c; } }
    if (skL >= 0) { skKeep = A.layers[size_t(skL)].cell(skC); A.layers[size_t(skL)].cell(skC).trim = ms::Trim(); A.selL = skL; A.selC = skC; A.layers[size_t(skL)].cell(skC).dir = 0; A.trigger(skL, skC); } }, 20);
  utClick([] { const ImRect r = pnl::gTrBar; return ImVec2(r.Min.x + (r.Max.x - r.Min.x) * 0.8f, (r.Min.y + r.Max.y) / 2); });
  utDo([] {}, 15);
  // держишь ползунок — клип стоит (как в Resolume): за секунду место не меняется
  static double scP = -1; utDo([] { if (skL >= 0) A.scrubId = A.layers[size_t(skL)].curId; }, 6); utDo([] { if (skL >= 0) scP = A.posOf(A.layers[size_t(skL)].curId); }, 60);
  utDo([] { double p = -1; if (skL >= 0) p = A.posOf(A.layers[size_t(skL)].curId); char t[96]; snprintf(t, sizeof t, "было %.3f, через секунду %.3f", scP, p); utCheck("ползунок_держишь_стоит", skL >= 0 && scP >= 0 && std::fabs(p - scP) < 0.01, t); A.scrubId = 0; }, 3);
  // Spout: отправитель в списке «SpoutSenderNames», описание текстуры — размер композиции, кадры уходят
  utDo([] { SPOUT.start("MS2 test"); }, 20);
  utDo([] { bool inList = false; uint32_t w = 0, h = 0, hd = 0; { spout::Shm n; if (n.open("SpoutSenderNames", size_t(spout::kMaxSenders) * spout::kNameLen)) for (int i = 0; i < spout::kMaxSenders; i++) { const char* x = (const char*)n.p + i * spout::kNameLen; if (!x[0]) break; if (SPOUT.name == x) inList = true; } }
    { spout::Shm f; if (f.open(SPOUT.name, sizeof(spout::SharedTextureInfo))) { auto* I = (spout::SharedTextureInfo*)f.p; w = I->width; h = I->height; hd = I->shareHandle; } }
    char t[160]; snprintf(t, sizeof t, "имя «%s» в списке %d, текстура %ux%u, дескриптор %s, кадров %llu %s", SPOUT.name.c_str(), inList, w, h, hd ? "есть" : "нет", SPOUT.frames, SPOUT.err.c_str());
    utCheck("spout_отправитель", inList && w == (uint32_t)A.cmp.W && h == (uint32_t)A.cmp.H && hd && SPOUT.frames > 5, t); SPOUT.stop(); SPOUT.name = "Mediaserver 2"; }, 3);
  // кнопка ⤢ у источника клипа: щелчок — следующий режим размера
  static int fitWas = -9; utDo([] { if (skL >= 0) { A.selL = skL; A.selC = skC; Clip& K = A.layers[size_t(skL)].cell(skC); K.xf.scw = K.xf.sch = 1; K.fit = -1; fitWas = K.fit; } pnl::gFitScroll = true; pnl::gFitDbg.clear(); }, 10);
  utClick([] { const ImRect r = pnl::gFitBtn; return ImVec2((r.Min.x + r.Max.x) / 2, (r.Min.y + r.Max.y) / 2); });
  utDo([] { int f = -9; if (skL >= 0) f = A.layers[size_t(skL)].cell(skC).fit; char t[400]; snprintf(t, sizeof t, "режим был %d, стал %d; кнопка %.0f,%.0f; %s", fitWas, f, pnl::gFitBtn.Min.x, pnl::gFitBtn.Min.y, pnl::gFitDbg.c_str()); utCheck("кнопка_размера_клипа", f != fitWas, t); if (skL >= 0) A.layers[size_t(skL)].cell(skC).fit = -1; }, 3);
  utDo([] { double p = -1; if (skL >= 0) p = A.posOf(A.layers[size_t(skL)].curId); char t[96]; snprintf(t, sizeof t, "клип %d:%d, место %.2f (нужно около 0.80)", skL, skC, p);
    utCheck("шкала_клипа_перематывает", skL >= 0 && p > 0.7 && p < 0.9, t); if (skL >= 0) { A.stopLayer(skL); A.layers[size_t(skL)].cell(skC) = skKeep; } }, 3);
  // кнопки A/B кроссфейдера (Behaviour как в Resolume): Cut — прыжок; Cut & Return — повтор возвращает; Fade — плавно
  utDo([] { VW.bar = true; A.cmp.xbtn = 1; A.cmp.xpos = 0.5f; }, 4);
  utClick([] { return ui::xfBtnRc[0].GetCenter(); });
  utDo([] { utT0 = A.cmp.xpos; }, 1);
  utClick([] { return ui::xfBtnRc[0].GetCenter(); });
  utDo([] { char t[96]; snprintf(t, sizeof t, "после A %.2f, после второго A %.2f", utT0, A.cmp.xpos); utCheck("кроссфейдер_cut_and_return", utT0 < 0.01 && std::fabs(A.cmp.xpos - 0.5f) < 0.01f, t);
    A.cmp.xbtn = 3; A.cmp.xfT = 2; A.cmp.xpos = 0; }, 3);
  utClick([] { return ui::xfBtnRc[1].GetCenter(); });
  utDo([] { ui::xfMid = A.cmp.xpos; }, 30); utDo([] {}, 150);  // Fade 2 с: ждём с запасом (машина проверки медленная)
  utDo([] { char t[128]; snprintf(t, sizeof t, "сразу после щелчка %.2f, потом %.2f", ui::xfMid, A.cmp.xpos);
    utCheck("кроссфейдер_fade", ui::xfMid > 0.01f && ui::xfMid < 0.8f && A.cmp.xpos > 0.99f, t); A.cmp.xbtn = 0; A.cmp.xpos = 0.5f; VW.bar = false; }, 3);
  // «Расширенный выход»: соло, блокировка и пресеты сохраняются; дублирование и удаление слайса
  utDo([] { const auto keep = SCR; const std::string keepP = ao::preset; std::string info; bool ok = true;
    Screen S = newScreen(1); S.sl.push_back(S.sl[0]); S.sl[1].name = "Второй"; S.sl[1].solo = true; S.sl[0].lock = true; ok &= scrDesc(S).slices.size() == 1; info += "соло " + std::to_string(scrDesc(S).slices.size());
    std::vector<Screen> V; std::istringstream in(scrText({S})); std::string line; while (std::getline(in, line)) scrParse(line, V, false);
    ok &= V.size() == 1 && V[0].sl.size() == 2 && V[0].sl[1].solo && V[0].sl[0].lock; info += V.size() == 1 && V[0].sl.size() == 2 ? ", запись ок" : ", запись не та";
    SCR = {S}; ao::slDup(SCR[0], 1); ok &= SCR[0].sl.size() == 3 && SCR[0].sl[2].name == "Слайс 3"; ao::slDel(SCR[0], 2); ok &= SCR[0].sl.size() == 2;
    ok &= ao::presetSave("проверка-uitest"); SCR[0].name = "Другой"; ok &= ao::presetLoad("проверка-uitest") && SCR[0].name == S.name && SCR[0].sl.size() == 2; info += ", пресет " + std::string(SCR[0].name == S.name ? "ок" : "не открылся");
    DeleteFileW((ao::presetDir() + L"проверка-uitest.xml").c_str()); SCR = keep; ao::preset = keepP; scrDirty = true;
    utCheck("выход_соло_замок_пресет", ok, info); }, 2);
  utDo([] { const std::string f = u8(A.cgr.ledFont()); utCheck("шрифт_масок_как_в_тз", !A.cgrOk || f == "HohSans", f); }, 0);
  utDo([] { const auto keep = SCR; const int s0 = selS; SCR = {newScreen(1)}; ao::addScreen(); const bool scrOk = SCR.size() == 2 && SCR[1].sl.size() == 1 && selS == 1;
    ao::addSlice(1); const Slice& l = SCR[1].sl.back(); const bool slOk = SCR[1].sl.size() == 2 && selSl == 1 && l.in[2] == float(A.cmp.W) && l.out[2] == float(SCR[1].w) && l.name == "Слайс 2";
    char b[96]; snprintf(b, sizeof b, "экранов %d, слайсов %d, имя «%s»", (int)SCR.size(), (int)SCR[1].sl.size(), l.name.c_str()); SCR = keep; selS = s0; selSl = 0; scrDirty = true;
    utCheck("выход_добавить_экран_и_слайс", scrOk && slOk, b); }, 1);
  // режим наложения слоя реально работает: красный снизу + зелёный сверху «Добавить» = жёлтый
  utDo([=] { for (int i = 0; i < 3; i++) A.stopLayer(i); solid(A.layers[2].cell(6), 1, 0, 0); solid(A.layers[0].cell(6), 0, 1, 0); A.layers[0].blend = 1; A.layers[0].trans = 0; A.layers[2].trans = 0; A.trigger(2, 6); A.trigger(0, 6); }, 30);
  utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; int r = -1, g = -1, b = -1; if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + W / 2) * 4]; r = q[0]; g = q[1]; b = q[2]; }
    char t[64]; snprintf(t, sizeof t, "%d,%d,%d", r, g, b); utCheck("наложение_слоя_добавить", r > 200 && g > 200 && b < 60, t); A.layers[0].blend = 7; }, 10);
  utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; int r = -1, g = -1, b = -1; if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + W / 2) * 4]; r = q[0]; g = q[1]; b = q[2]; }
    char t[64]; snprintf(t, sizeof t, "%d,%d,%d", r, g, b); utCheck("наложение_новые_режимы_resolume", r < 60 && g < 60 && b < 60, t); A.layers[0].blend = 0; for (int i = 0; i < 3; i++) A.stopLayer(i); A.layers[0].cell(6) = Clip(); A.layers[2].cell(6) = Clip(); }, 2);
  // переход-движение «Сдвиг влево»: посередине перехода левая половина кадра — старый клип (красный), правая — новый (зелёный)
  static Clip trK6, trK7; static float trTd = 0.5f; utDo([=] { for (int i = 0; i < 3; i++) A.stopLayer(i); trK6 = A.layers[0].cell(6); trK7 = A.layers[0].cell(7); trTd = A.layers[0].tdur; solid(A.layers[0].cell(6), 1, 0, 0); solid(A.layers[0].cell(7), 0, 1, 0); A.layers[0].trans = 1; A.layers[0].tdur = 6; A.layers[0].tkind = 1; A.layers[0].blend = 0; A.trigger(0, 6); }, 40);
  static double trT0 = 0; utDo([] { A.trigger(0, 7); trT0 = A.core.now(); }, 4);
  utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; int l[3] = {-1, -1, -1}, r[3] = {-1, -1, -1};
    double k = (A.core.now() - A.layers[0].tStart) / 6.0; k = std::max(0.1, std::min(0.9, k)); const double sm = k * k * (3 - 2 * k); const int xb = int((1 - sm) * W);  // граница старого и нового
    if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + std::max(2, xb - W / 10)) * 4]; const uint8_t* w = &px[(size_t(H / 2) * W + std::min(W - 3, xb + W / 10)) * 4]; for (int c = 0; c < 3; c++) { l[c] = q[c]; r[c] = w[c]; } }
    char t[128]; snprintf(t, sizeof t, "слева %d,%d,%d справа %d,%d,%d, ход %.2f", l[0], l[1], l[2], r[0], r[1], r[2], k); utCheck("переход_сдвиг_влево", l[0] > 200 && l[1] < 60 && r[1] > 200 && r[0] < 60, t);
    A.layers[0].trans = 0; A.layers[0].tkind = 0; A.layers[0].tdur = trTd; for (int i = 0; i < 3; i++) A.stopLayer(i); A.layers[0].cell(6) = trK6; A.layers[0].cell(7) = trK7; }, 2);
  // переход-шейдер «Эллипс»: посередине — в центре уже новый (зелёный), в углу ещё старый (красный)
  utDo([=] { for (int i = 0; i < 3; i++) A.stopLayer(i); trK6 = A.layers[0].cell(6); trK7 = A.layers[0].cell(7); solid(A.layers[0].cell(6), 1, 0, 0); solid(A.layers[0].cell(7), 0, 1, 0); A.layers[0].trans = 1; A.layers[0].tdur = 6; A.layers[0].tkind = 12; A.layers[0].blend = 0; A.trigger(0, 6); }, 40);
  utDo([] { A.trigger(0, 7); trT0 = A.core.now(); }, 4);
  utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; int c0[3] = {-1, -1, -1}, c1[3] = {-1, -1, -1}; const double k = (A.core.now() - A.layers[0].tStart) / 6.0;
    if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + W / 2) * 4]; const uint8_t* w = &px[(size_t(4) * W + 4) * 4]; for (int c = 0; c < 3; c++) { c0[c] = q[c]; c1[c] = w[c]; } }
    char t[96]; snprintf(t, sizeof t, "центр %d,%d,%d угол %d,%d,%d, ход %.2f", c0[0], c0[1], c0[2], c1[0], c1[1], c1[2], k); utCheck("переход_эллипс_шейдер", (k > 0.9 || k < 0.1) || (c0[1] > 200 && c1[0] > 200 && c1[1] < 60), t);
    A.layers[0].trans = 0; A.layers[0].tkind = 0; A.layers[0].tdur = trTd; for (int i = 0; i < 3; i++) A.stopLayer(i); A.layers[0].cell(6) = trK6; A.layers[0].cell(7) = trK7; }, 2);
  // деформация сеткой (Warping): 3×2 деления, точка сдвигается, сохраняется и уходит в движок
  utDo([] { Screen S = newScreen(1); Slice& l = S.sl[0]; l.corner = true; cornersFromRect(l.out, l.pts); l.gx = 3; l.gy = 2; warpFromCorners(l); l.wp[2 * 5] += 40;
    std::vector<Screen> V; std::istringstream in(scrText({S})); std::string line; while (std::getline(in, line)) scrParse(line, V, false);
    const bool rt = V.size() == 1 && V[0].sl[0].gx == 3 && V[0].sl[0].gy == 2 && V[0].sl[0].wp.size() == 24 && std::abs(V[0].sl[0].wp[10] - l.wp[10]) < .01f;
    const auto d = scrDesc(S); const bool en = !d.slices.empty() && d.slices[0].gx == 3 && d.slices[0].pts.size() == 24;
    char b[96]; snprintf(b, sizeof b, "запись %s, движок %s, точек %d", rt ? "ок" : "нет", en ? "ок" : "нет", (int)l.wp.size() / 2); utCheck("выход_деформация_сеткой", rt && en, b); }, 0);
  // правый щелчок по картинке клипа — запуск (как Resolume)
  utDo([=] { A.stopLayer(0); solid(A.layers[0].cell(3), 0, 1, 0); }, 4);
  utRClick([] { return utCell(0, 3); }, 4);
  utDo([] { utCheck("правый_щелчок_запускает_клип", A.layers[0].active == 3, "активна " + std::to_string(A.layers[0].active)); A.stopLayer(0); }, 2);
  // щелчок по пустой колонке: на выходе пусто, превью тоже (как Resolume)
  static int emptyCol = -1;
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); emptyCol = -1; for (int c = 0; c < COLS && emptyCol < 0; c++) { bool e = true; for (auto& L : A.layers) e &= L.cell(c).empty(); if (e) emptyCol = c; }
    A.layers[1].trans = 0; A.trigger(1, 2); A.selL = 1; A.selC = 2; }, 20);
  utClick([] { for (auto& r : colRects) if (r.c == emptyCol) return ImVec2((r.a.x + r.b.x) / 2, (r.a.y + r.b.y) / 2); return ImVec2(-1, -1); });
  utDo([] { bool any = false; for (auto& L : A.layers) any |= L.active >= 0; char t[64]; snprintf(t, sizeof t, "колонка %d, слоёв в эфире %d, превью %d", emptyCol + 1, int(any), int(A.pvHas));
    utCheck("пустая_колонка_гасит_и_превью", emptyCol >= 0 && !any && !A.pvHas, t); }, 2);
  // сила эффекта: инверсия красного — 0 % красный, 50 % серый, 100 % бирюзовый
  static int mixPx[3][3];
  auto ctrPx = [](int k) { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; if (px.size() >= size_t(W) * H * 4) for (int c = 0; c < 3; c++) mixPx[k][c] = px[(size_t(H / 2) * W + W / 2) * 4 + c]; };
  utDo([=] { for (int i = 0; i < 3; i++) A.stopLayer(i); solid(A.layers[0].cell(2), 1, 0, 0); A.layers[0].trans = 0; A.trigger(0, 2); const int d = fxByKey("inv"); A.cmp.fx.clear(); if (d >= 0) addFx(A.cmp.fx, d, -1); if (!A.cmp.fx.empty()) A.cmp.fx[0].mix = 0; }, 15);
  utDo([=] { ctrPx(0); if (!A.cmp.fx.empty()) A.cmp.fx[0].mix = 0.5f; }, 10);
  utDo([=] { ctrPx(1); if (!A.cmp.fx.empty()) A.cmp.fx[0].mix = 1; }, 10);
  utDo([=] { ctrPx(2); char t[128]; snprintf(t, sizeof t, "0%%: %d,%d,%d · 50%%: %d,%d,%d · 100%%: %d,%d,%d", mixPx[0][0], mixPx[0][1], mixPx[0][2], mixPx[1][0], mixPx[1][1], mixPx[1][2], mixPx[2][0], mixPx[2][1], mixPx[2][2]);
    const bool ok = mixPx[0][0] > 200 && mixPx[0][1] < 40 && std::abs(mixPx[1][0] - 128) < 30 && std::abs(mixPx[1][1] - 128) < 30 && mixPx[2][0] < 40 && mixPx[2][1] > 200;
    utCheck("сила_эффекта", ok, t); A.cmp.fx.clear(); A.stopLayer(0); }, 2);
  // обрезка у играющего клипа H.264 (через ffmpeg): задали на ходу — играет только 1.0…2.0 с
  static double tr2Min = 1e9, tr2Max = -1; static int h264Id = -1;
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); h264Id = -1; { std::lock_guard<std::mutex> g(A.mm); for (auto& m : A.media) if (m->name.find("b_h264") != std::string::npos) h264Id = m->id; }
    if (h264Id < 0) h264Id = A.addFile(A.stDir + L"\\b_h264.mp4"); Clip& K = A.layers[2].cell(5); K = Clip(); K.media = h264Id; K.loop = 0; A.layers[2].trans = 0; A.trigger(2, 5); }, 40);
  utDo([] { Clip& K = A.layers[2].cell(5); K.trim.inS = 1.0; K.trim.outS = 2.0; tr2Min = 1e9; tr2Max = -1; }, 25);
  for (int i = 0; i < 40; i++) utDo([] { auto m = A.byId(h264Id); if (!m || A.layers[2].active != 5) return; const double t = A.posOf(A.layers[2].curId) * m->dur; tr2Min = std::min(tr2Min, t); tr2Max = std::max(tr2Max, t); }, 0);
  utDo([] { char b[96]; snprintf(b, sizeof b, "мин %.2f, макс %.2f", tr2Min, tr2Max); utCheck("обрезка_на_ходу_h264", tr2Min >= 0.95 && tr2Max <= 2.05 && tr2Max > tr2Min, b); A.layers[2].cell(5) = Clip(); A.stopLayer(2); }, 2);
  // маршрутизатор «ячейка: слой и колонка»: клип ячейки не запущен — всё равно виден через маршрутизатор
  utDo([=] { for (int i = 0; i < 3; i++) A.stopLayer(i); solid(A.layers[0].cell(6), 0, 1, 0); Clip& K = A.layers[1].cell(6); K = Clip(); K.rtr = 1; K.rtL = 0; K.rtC = 6; A.layers[1].trans = 0; A.trigger(1, 6); }, 25);
  utDo([] { std::vector<uint8_t> px; A.comp.readback(A.comp.out(), px); const int W = A.cmp.W, H = A.cmp.H; int g = -1, r = -1; if (px.size() >= size_t(W) * H * 4) { const uint8_t* q = &px[(size_t(H / 2) * W + W / 2) * 4]; r = q[0]; g = q[1]; }
    char t[96]; snprintf(t, sizeof t, "центр R%d G%d, слой 1 в эфире: %d", r, g, A.layers[0].active); utCheck("маршрутизатор_ячейка", g > 200 && r < 40 && A.layers[0].active < 0, t);
    A.stopLayer(1); A.layers[1].cell(6) = Clip(); A.layers[0].cell(6) = Clip(); }, 2);
  // колесо над сеткой клипов прокручивает её (слои не влезают — вверх/вниз, иначе — по колонкам), как таймлайн
  static float wh0 = 0;
  utDo([] { ui::gridScrollReset = 1; utMouse(utCell(0, 2)); }, 4);
  utDo([] { wh0 = ui::gridSX + ui::gridSY; utWheel(-120); }, 6);
  utDo([] { char b[64]; snprintf(b, sizeof b, "было %.0f, стало %.0f", wh0, ui::gridSX + ui::gridSY); utCheck("колесо_прокручивает_сетку", ui::gridSX + ui::gridSY > wh0 + 10, b); ui::gridScrollReset = 1; }, 3);
  // ярлыки как в Resolume: режим DMX — правый щелчок по клипу = ярлык на следующем свободном канале; режим OSC — адрес /composition/columns/N/connect
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); const size_t n0 = BINDS.size(); ui::setLearn(4); const bool tab = ui::tabRB == 10; learnPick(0, 2, 4); ui::createBindHere();
    const bool okD = BINDS.size() == n0 + 1 && BINDS.back().in == 4 && BINDS.back().code >= 1 && BINDS.back().tg == 0; Bind d = okD ? BINDS.back() : Bind();
    ui::setLearn(3); learnPick(1, 0, 2); ui::createBindHere(); const bool okO = BINDS.size() == n0 + 2 && BINDS.back().osc == "/composition/columns/3/connect";
    ui::setLearn(0); A.layers[2].trans = 0; if (okD) bindFire(d, 1, true); char b[160]; snprintf(b, sizeof b, "вкладка %d, dmx канал %d, osc «%s»", tab, d.code, okO ? BINDS.back().osc.c_str() : "-");
    BINDS.resize(n0); utCheck("ярлыки_создание_правой", tab && okD && okO, b); }, 4);
  utDo([] { utCheck("ярлык_dmx_запускает", A.layers[2].isLive(4), A.layers[2].isLive(4) ? "клип запущен" : "не запущен"); A.stopLayer(2); }, 1);
  // переход «Видеозаставка» (Video Bumper): при смене клипа поверх играет ролик-заставка
  static Clip bmKeep; utDo([] { Layer& L = A.layers[2]; bmKeep = L.cell(6); L.cell(6) = L.cell(4); L.cell(6).ctk = -1; L.bump = Clip(); L.bump.media = L.cell(4).media; L.trans = 1; L.tkind = kTrBumper; L.tdur = 5; L.cell(4).trans = 0; L.cell(6).trans = 0; A.trigger(2, 4); }, 40);
  utDo([] { A.trigger(2, 6); }, 6);  // замер сразу: на медленной машине переход мог успеть кончиться
  utDo([] { Layer& L = A.layers[2]; ms::LayerClock k; const bool on = L.bumpId > 0 && A.core.clock(L.bumpId, k); char b[96]; snprintf(b, sizeof b, "заставка %d, в движке %d, уходит %d", L.bumpId, on, L.prevId);
    utCheck("переход_видеозаставка", on && L.prevId > 0, b); A.stopLayer(2); L.tkind = 0; L.bump = Clip(); L.cell(6) = bmKeep; }, 4);
  // синхронизация колонки: один клип «убежал» — его подтягивают к общему времени
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); const int md = A.layers[2].cell(4).media; for (int i = 0; i < 2; i++) { Clip& K = A.layers[size_t(i)].cell(5); K = Clip(); K.media = md; A.layers[size_t(i)].trans = 0; } prefColSync = true; COLM[5].sync = true; A.triggerColumn(5); }, 40);
  utDo([] { Layer& L = A.layers[0]; auto m = A.byId(L.cell(5).media); L.seekPos = m ? m->dur * 0.5 : 1; L.needPos = true; }, 30);
  utDo([] { auto m = A.byId(A.layers[0].cell(5).media); const double d = m ? m->dur : 0, p0 = A.posOf(A.layers[0].curId), p1 = A.posOf(A.layers[1].curId); double dd = std::fabs(p0 - p1) * d; dd = std::min(dd, d - dd);
    char b[96]; snprintf(b, sizeof b, "расхождение %.3f с, длина %.2f с, работает %d", dd, d, A.csync.col); utCheck("синхронизация_колонки", d > 0 && dd < 0.15, b); COLM[5].sync = false; A.csync.col = -1; });
  // смещение старта клипа при запуске с пульта (MIDI): клип начинается на 300 мс дальше
  utDo([] { for (int i = 0; i < 3; i++) A.stopLayer(i); prefCso = 300; Bind b; b.in = 1; b.tg = 0; b.li = 2; b.col = 4; A.layers[2].trans = 0; A.layers[2].cell(4).speed = 0.0001f; bindFire(b, 1, true); prefCso = 0; }, 20);
  utDo([] { auto m = A.byId(A.layers[2].cell(4).media); const double s = m ? A.posOf(A.layers[2].curId) * m->dur : -1; char b[64]; snprintf(b, sizeof b, "позиция %.3f с", s); utCheck("смещение_старта", s > 0.25 && s < 0.4, b); A.layers[2].cell(4).speed = 1; A.stopLayer(2); });
  // медиаменеджер: файл не найден → «искать в папке» находит его по имени и перепривязывает
  static int mmId = -1;
  utDo([] { wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH, tp); const std::wstring d = std::wstring(tp) + L"ms2mm"; CreateDirectoryW(d.c_str(), nullptr); CreateDirectoryW((d + L"\\sub").c_str(), nullptr);
    std::vector<uint8_t> px(32 * 18 * 4, 200); savePngRGBA(d + L"\\sub\\ms2-mm.png", px, 32, 18); mmId = A.addFile(L"Z:\\нет-такой-папки\\ms2-mm.png"); }, 20);
  utDo([] { auto m = A.byId(mmId); const bool miss = m && m->ready && m->err == "файл не найден"; wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH, tp); const int n = ui::mmSearch(std::wstring(tp) + L"ms2mm");
    utCheck("медиаменеджер_не_найден", miss, m ? m->err : "нет"); utCheck("медиаменеджер_нашёл", n == 1, std::to_string(n)); }, 20);
  utDo([] { auto m = A.byId(mmId); utCheck("медиаменеджер_перепривязан", m && m->ready && m->err.empty() && m->img, m ? u8(m->path) + " · " + m->err : "нет"); }, 2);
  // импорт из Resolume (.avc): слои с именами из Param Name, деки, клипы с файлами; слой 1 Resolume — нижний
  utDo([] { wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH, tp); const std::string hap = u8(A.stDir + L"\\a_hap.mov"), png = u8(std::wstring(tp) + L"ms2-uitest.png");
    const std::string x = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<Composition name=\"Composition\"><CompositionInfo name=\"Шоу\" width=\"1280\" height=\"720\"/>"
      "<Layer name=\"Layer\"><Params name=\"Params\"><Param name=\"Name\" T=\"STRING\" value=\"Фон\"/></Params></Layer><Layer name=\"Layer\"><Params><Param name=\"Name\" value=\"Логотип\"/></Params></Layer>"
      "<Deck name=\"Deck\"><Params><Param name=\"Name\" value=\"Начало\"/></Params><Clip name=\"Clip\" layerIndex=\"0\" columnIndex=\"1\"><Params><Param name=\"Name\" value=\"Заставка\"/></Params><PrimarySource><VideoSource><VideoFormatReaderSource fileName=\"" + hap + "\"/></VideoSource></PrimarySource></Clip>"
      "<Clip name=\"Clip\" layerIndex=\"1\" columnIndex=\"0\"><PrimarySource><VideoSource><VideoFormatReaderSource fileName=\"" + png + "\"/></VideoSource></PrimarySource></Clip></Deck>"
      "<Deck name=\"Deck\"><Params><Param name=\"Name\" value=\"Финал\"/></Params><Clip name=\"Clip\" layerIndex=\"0\" columnIndex=\"5\"><VideoFormatReaderSource fileName=\"" + hap + "\"/></Clip></Deck></Composition>";
    const std::wstring f = std::wstring(tp) + L"ms2-uitest.avc"; FILE* o = _wfopen(f.c_str(), L"wb"); if (o) { fwrite(x.data(), 1, x.size(), o); fclose(o); }
    std::string m; const bool ok = importAvc(f, m); char b[256];
    snprintf(b, sizeof b, "%s · слои %s/%s · деки %s/%s · %dx%d · колонок %d · клип «%s»", m.c_str(), A.layers.size() > 0 ? A.layers[0].name.c_str() : "-", A.layers.size() > 1 ? A.layers[1].name.c_str() : "-", DECKS.size() > 0 ? DECKS[0].c_str() : "-", DECKS.size() > 1 ? DECKS[1].c_str() : "-", A.cmp.W, A.cmp.H, COLS, A.layers.size() > 1 ? A.layers[1].at(0, 1).name.c_str() : "-");
    const bool good = ok && A.layers.size() == 2 && A.layers[1].name == "Фон" && A.layers[0].name == "Логотип" && DECKS.size() == 2 && DECKS[0] == "Начало" && DECKS[1] == "Финал" && A.cmp.W == 1280 && A.cmp.H == 720
      && A.layers[1].at(0, 1).media >= 0 && A.layers[1].at(0, 1).name == "Заставка" && A.layers[0].at(0, 0).media >= 0 && A.layers[1].at(1, 5).media >= 0;
    utCheck("импорт_resolume_avc", good, b); }, 30);
  // два таймкода клипа: «разные» — каждый свой, «одинаковые» — правка одного меняет оба; флажок сохраняется
  utDo([] { Clip K; bool ok = !K.tcLink; K.tco = "00:00:10:00"; K.tcv = "00:00:12:05"; ok &= K.tco != K.tcv; K.tcLink = true; K.tcv = K.tco; ok &= K.tcv == "00:00:10:00";
    int md = -1; { std::lock_guard<std::mutex> g(A.mm); for (auto& x : A.media) if (!x->path.empty()) { md = x->id; break; } }  /* в конце проверок ячейки уже пусты — файл берём из медиатеки */ VDECK = 0; while (COLS < 3) A.insCol(COLS); A.layers[0].cell(1).media = md; A.layers[0].cell(2).media = md;  /* пустые ячейки не сохраняются — берём ячейки с видео */
    Clip& C = A.layers[0].cell(1); C.tcLink = true; C.tco = "00:01:00:00"; C.tcv = "00:01:00:00"; Clip& D = A.layers[0].cell(2); D.tcLink = false; D.tco = "00:02:00:00"; D.tcv = "00:02:03:10";
    const std::wstring f = A.stDir + L"\\tclink.ms2c"; const bool sv = A.save(f); std::string info = std::string(sv ? "сохранено" : "не сохранилось") + ", колонок " + std::to_string(COLS);
    C.tcLink = false; D.tcv = "x"; if (sv && A.load(f)) { ok &= A.layers[0].cell(1).tcLink && !A.layers[0].cell(2).tcLink && A.layers[0].cell(2).tcv == "00:02:03:10" && A.layers[0].cell(2).tco == "00:02:00:00"; info += ", открыто: одинаковые " + std::to_string(A.layers[0].cell(1).tcLink) + ", разные " + A.layers[0].cell(2).tco + " / " + A.layers[0].cell(2).tcv; } else ok = false;
    utCheck("таймкоды_клипа_одинаковые_или_разные", ok, info); }, 2);
  // новое шоу: интерфейс — по умолчанию (вид, панели, вкладки, мониторы, миниатюры, раскладка)
  utDo([] { VW.fft = true; VW.ap = false; viewTcl = true; gPanelOff[3] = true; ui::tabRB = 4; gFilesNoThumbs = true; gMonSrc[0] = 5; gMonOn[2] = true; gLayoutName = "Большая сетка"; ui::resetUi(); }, 4);
  utDo([] { bool p = false; for (int k = 0; k < 32; k++) p |= gPanelOff[k] != (k >= 9 && k <= 13); /* убраны только Композиции, Слайсы, Запись, SMPTE, Заметки */ const bool ok = !VW.fft && VW.ap && !viewTcl && !p && ui::tabRB == 0 && !gFilesNoThumbs && gMonSrc[0] == -1 && !gMonOn[2] && gLayoutName == "Стандартная";
    char b[160]; snprintf(b, sizeof b, "FFT %d, панель убрана %d, вкладка %d, миниатюры %d, монитор %d, 3-й монитор %d, раскладка %s", VW.fft, p, ui::tabRB, !gFilesNoThumbs, gMonSrc[0], gMonOn[2], gLayoutName.c_str());
    utCheck("новое_шоу_интерфейс_по_умолчанию", ok, b); for (bool& q : gPanelOff) q = false; /* дальше проверкам нужны все панели */ }, 2);
  // DMX-экран Resolume: адрес узла, вселенные, порядок пикселей, каналы через границу вселенной, гамма
  utDo([] { const auto keep = gResDmx; const std::string raw = "<DmxScreen name=\"Lumiverse 1\" LumiverseId=\"0\"><Params name=\"Params\"><Param name=\"Name\" T=\"STRING\" default=\"\" value=\"Тест\"/></Params><layers>"
      "<DmxSlice><Params name=\"Common\"><Param name=\"Name\" T=\"STRING\" value=\"полоса\"/></Params><Params name=\"Input\"><ParamRange name=\"Start Channel\" T=\"DOUBLE\" default=\"1\" value=\"511\"/></Params>"
      "<InputRect orientation=\"0\"><v x=\"0\" y=\"0\"/><v x=\"100\" y=\"0\"/><v x=\"100\" y=\"400\"/><v x=\"0\" y=\"400\"/></InputRect>"
      "<FixtureInstance><Fixture><Params name=\"Params\"><ParamFixturePixels name=\"Pixels\"><ParamRange name=\"Width\" T=\"DOUBLE\" default=\"1\" value=\"1\"/><ParamRange name=\"Height\" T=\"DOUBLE\" default=\"1\" value=\"4\"/>"
      "<ParamChoice name=\"Color Format\" T=\"STRING\" default=\"rgb\" value=\"rgb\"/><ParamChoice name=\"Distribution\" T=\"INT32\" default=\"170\" value=\"166\"/><ParamRange name=\"Gamma\" T=\"DOUBLE\" default=\"2.5\" value=\"1\"/></ParamFixturePixels></Params></Fixture></FixtureInstance></DmxSlice></layers>"
      "<OutputDevice><OutputDeviceDmx name=\"Lumiverse\"><Params name=\"Params\"><ParamRange name=\"Framerate\" T=\"DOUBLE\" default=\"30\" value=\"30\"/></Params><DmxOutputParams name=\"Params\"><Param name=\"TargetIP\" default=\"TT_DISABLED\" value=\"TT_IP&#10;16777343\"/>"
      "<ParamRange name=\"Subnet\" T=\"DOUBLE\" default=\"0\" value=\"1\"/><ParamRange name=\"Universe\" T=\"DOUBLE\" default=\"0\" value=\"3\"/></DmxOutputParams></OutputDeviceDmx></OutputDevice></DmxScreen>";
    gResDmx = {raw}; dmxParse(); bool ok = DMXO.size() == 1 && DMXO[0].fx.size() == 1; std::string info;
    if (ok) { const DmxScr& D = DMXO[0]; info = "узел " + dmxIpStr(D) + ", порт " + std::to_string(D.port) + ", вселенных " + std::to_string(D.universes); ok &= dmxIpStr(D) == "127.0.0.1" && D.port == 19 && D.universes == 2;
      // картинка: верхняя четверть красная, остальное синее — пиксель 0 полосы (сверху) красный
      const auto keepPx = DGR.px; const int kw = DGR.w, kh = DGR.h; const bool kok = DGR.ok; DGR.w = A.cmp.W / 8; DGR.h = A.cmp.H / 8; DGR.px.assign(size_t(DGR.w) * DGR.h * 4, 0);
      for (int y = 0; y < DGR.h; y++) for (int x = 0; x < DGR.w; x++) { uint8_t* q = &DGR.px[(size_t(y) * DGR.w + x) * 4]; const bool top = y * 8 < 100; q[0] = top ? 255 : 0; q[2] = top ? 0 : 255; q[3] = 255; } DGR.ok = true;
      std::vector<std::array<uint8_t, 512>> U; dmxBuild(D, U); char b[160];
      snprintf(b, sizeof b, " · кан.511-513: %d %d %d, след. вселенная 1-3: %d %d %d", U[0][510], U[0][511], U.size() > 1 ? U[1][0] : -1, U.size() > 1 ? U[1][1] : -1, U.size() > 1 ? U[1][2] : -1, U.size() > 1 ? U[1][3] : -1); info += b;
      ok &= U.size() == 2 && U[0][510] == 255 && U[0][511] == 0 && U[1][0] == 0 && U[1][1] == 0 && U[1][3] == 255;  // пиксель 0 — красный (511,512,513), пиксель 1 — синий (514..516 → 1,2,3)
      gDmxRev = true; dmxBuild(D, U); ok &= U[0][510] == 0 && U[1][0] == 255; info += gDmxRev && U[0][510] == 0 ? " · переворот ок" : " · переворот НЕ ТО"; gDmxRev = false;
      DGR.px = keepPx; DGR.w = kw; DGR.h = kh; DGR.ok = kok; }
    gResDmx = keep; dmxParse(); utCheck("dmx_экран_artnet", ok, info); }, 2);
  utDo([] { const auto keep = SCR; if (SCR.empty()) SCR.push_back(newScreen(1)); const size_t n = SCR[0].sl.size(); ao::addPoly(0); const Slice& l = SCR[0].sl.back();
    const bool ok = SCR[0].sl.size() == n + 1 && l.corner && std::fabs(l.pts[0] - SCR[0].w * .25f) < 1 && std::fabs(l.pts[5] - SCR[0].h * .75f) < 1 && l.name.rfind("Полигон", 0) == 0;
    utCheck("полигон_точки_как_в_1018", ok, l.name + (l.corner ? ", углы" : ", без углов")); SCR = keep; scrDirty = true; }, 1);
  utDo([] { if (gTcM < 0) { utCheck("перекодировка_для_движка", false, "нет видео не в HAP или нет ffmpeg: " + gTcInfo); return; }
    std::string st; bool done = false; long long sz = 0; std::wstring out; { std::lock_guard<std::mutex> g(tcq::mx); for (auto& J : tcq::all) if (J->media == gTcM) { done = J->state == 2; sz = J->size; out = J->out; st = "состояние " + std::to_string(J->state.load()) + (J->err.empty() ? "" : " " + J->err); } }
    std::string cod; if (done) { const std::string o = runCapture(L"\"" + wd(A.ffmpeg) + L"\" -hide_banner -i \"" + out + L"\"", 15000); cod = o.find("Video: hap") != std::string::npos ? "hap" : "?"; }  // что внутри нового файла
    char b[64]; snprintf(b, sizeof b, " · %.1f МБ", sz / 1048576.0);
    utCheck("перекодировка_для_движка", done && sz > 0 && cod == "hap", gTcInfo + " · " + st + b + " · кодек " + cod); }, 2);
  // несколько клипов: выделить, скопировать, вставить с тем же расположением, удалить разом; Ctrl+A — все
  utDo([] { int md = -1; { std::lock_guard<std::mutex> g(A.mm); for (auto& x : A.media) if (!x->path.empty()) { md = x->id; break; } } bool ok = md >= 0 && A.layers.size() >= 2 && COLS >= 6; std::string info;
    if (ok) { for (auto& L : A.layers) { L.lock = false; for (int c = 0; c < COLS; c++) { if (L.isLive(c)) {} L.cell(c) = Clip(); } } for (int i = 0; i < (int)A.layers.size(); i++) A.stopLayer(i);
      A.layers[0].cell(1).media = md; A.layers[1].cell(2).media = md; ui::mSel = {{0, 1}, {1, 2}}; A.selL = 0; A.selC = 1; ui::clipCopy(false); A.selL = 0; A.selC = 3; ui::clipPaste();
      const bool pasted = A.layers[0].cell(3).media == md && A.layers[1].cell(4).media == md && ui::mSel.size() == 2; ui::delSelected(); const bool deleted = A.layers[0].cell(3).empty() && A.layers[1].cell(4).empty() && !A.layers[0].cell(1).empty();
      ui::selectAll(); const size_t all = ui::mSel.size(); ok = pasted && deleted && all == 2; ui::mSel.clear(); A.layers[0].cell(1) = Clip(); A.layers[1].cell(2) = Clip();
      info = std::string("вставка ") + (pasted ? "ок" : "НЕТ") + ", удаление " + (deleted ? "ок" : "НЕТ") + ", «Выделить все»: " + std::to_string(all); } else info = "нет файла";
    utCheck("несколько_клипов_выделить_копировать", ok, info); }, 2);
  // «Панель (Dashboard)»: ручка → «Мастер» композиции; привязка и положение — в файле композиции
  utDo([] { dashBindsLoad({}); A.cmp.master = 1; dashLinkFn(0, "s|Мастер", "Мастер", 0, 1); A.cmp.dash[0] = 0.25f; dashTick(); const float m1 = A.cmp.master;
    const std::wstring f = A.stDir + L"\\dash.ms2c"; const bool sv = A.save(f); A.cmp.dash[0] = 0; dashBindsLoad({}); const bool ld = sv && A.load(f); const int nl = dashLinks(0); const float d0 = A.cmp.dash[0];
    A.cmp.dash[0] = 0.75f; dashTick(); const float m2 = A.cmp.master; char b[160]; snprintf(b, sizeof b, "ручка 25%% → мастер %.2f; после открытия: привязок %d, ручка %.2f; ручка 75%% → мастер %.2f", m1, nl, d0, m2);
    utCheck("панель_dashboard_ручка", std::fabs(m1 - .25f) < .01f && ld && nl == 1 && std::fabs(d0 - .25f) < .01f && std::fabs(m2 - .75f) < .01f, b); dashBindsLoad({}); A.cmp.master = 1; A.cmp.dash[0] = 0; }, 2);
  // «Редактор фикстур»: DMX-экран как 64x64_volumetrik (64 полосы 1×64 rgb, по столбцам, 2.0.0.3) — каналы 1, 193, 513, 705…, вселенных 32, порядок 166
  utDo([] { const auto keep = gResDmx; DmxGen g; g.count = 64; g.pw = 1; g.ph = 64; g.fmt = 0; g.vert = 1; snprintf(g.ip, sizeof g.ip, "2.0.0.3"); g.area[2] = 1920; g.area[3] = 1080;
    gResDmx = {dmxScreenXml(g, 0)}; dmxParse(); bool ok = DMXO.size() == 1 && DMXO[0].fx.size() == 64; std::string info;
    if (ok) { const DmxScr& D = DMXO[0]; const int s0 = D.fx[0].start, s1 = D.fx[1].start, s2 = D.fx[2].start, s3 = D.fx[3].start; char b[200];
      snprintf(b, sizeof b, "каналы %d %d %d %d, вселенных %d, узел %s, порядок %d, полоса 1: x %.0f ш %.0f", s0, s1, s2, s3, D.universes, dmxIpStr(D).c_str(), D.fx[0].dist, D.fx[0].in[0], D.fx[0].in[2]); info = b;
      ok = s0 == 1 && s1 == 193 && s2 == 513 && s3 == 705 && D.universes == 32 && dmxIpStr(D) == "2.0.0.3" && D.fx[0].dist == 166 && std::fabs(D.fx[0].in[2] - 30) < .01f;
      const DmxGen r = dmxGenFrom(D); ok &= r.count == 64 && r.ph == 64 && r.vert == 1 && std::string(r.ip) == "2.0.0.3"; info += ok ? " · «Изменить» читает обратно" : "";
      std::vector<Screen> V; std::string inf; ok &= resImport(resExport(SCR, "dmx"), V, inf) && gResDmx.size() == 1; }
    gResDmx = keep; dmxParse(); utCheck("dmx_экран_свой_редактор", ok, info); }, 2);
  // ⚙ композиции как в Resolume: «Настройки…» — окно; имя и описание — в файле; копировать/вставить эффекты
  utDo([] { gCompSetOpen = true; }, 4);
  utDo([] { const bool open = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId); ImGui::ClosePopupsOverWindow(nullptr, false);
    A.cmp.name = "Шоу «Тест»"; A.cmp.desc = "строка 1\nстрока 2"; A.cmp.fps = 25; A.cmp.fx.clear(); addFx(A.cmp.fx, 0, -1); gFxBuf = A.cmp.fx; for (auto f : gFxBuf) { f.id = "n" + std::to_string(fxSeq++); A.cmp.fx.push_back(f); }
    const bool fxOk = A.cmp.fx.size() == 2 && A.cmp.fx[0].id != A.cmp.fx[1].id;
    const std::wstring f = A.stDir + L"\\cinfo.ms2c"; const bool sv = A.save(f); A.cmp.name.clear(); A.cmp.desc.clear(); A.cmp.fps = 0; const bool ld = sv && A.load(f);
    const bool ok = open && fxOk && ld && A.cmp.name == "Шоу «Тест»" && A.cmp.desc == "строка 1\nстрока 2" && std::fabs(A.cmp.fps - 25) < .01f && A.cmp.bpc == 8;
    utCheck("настройки_композиции_как_resolume", ok, std::string("окно ") + (open ? "открылось" : "НЕТ") + ", эффекты " + (fxOk ? "ок" : "НЕТ") + ", имя «" + A.cmp.name + "», описание строк " + std::to_string(std::count(A.cmp.desc.begin(), A.cmp.desc.end(), '\n') + 1));
    A.cmp.name.clear(); A.cmp.desc.clear(); A.cmp.fps = 0; A.cmp.fx.clear(); }, 2);
  // колонки сами: вставка шире сетки добавляет колонки; последняя колонка всегда пустая
  utDo([] { int md = -1; { std::lock_guard<std::mutex> g(A.mm); for (auto& x : A.media) if (!x->path.empty()) { md = x->id; break; } } gGs[0] = COLS;
    if (md >= 0) { for (auto& L : A.layers) for (int c = 0; c < COLS; c++) L.cell(c) = Clip(); A.layers[0].cell(0).media = md; A.layers[0].cell(1).media = md; A.layers[0].cell(2).media = md;
      ui::mSel = {{0, 0}, {0, 1}, {0, 2}}; A.selL = 0; A.selC = 0; ui::clipCopy(false); A.selL = 0; A.selC = COLS - 1; ui::clipPaste(); } }, 3);
  utDo([] { bool lastEmpty = true; for (auto& L : A.layers) lastEmpty &= L.cell(COLS - 1).empty(); const int c0 = gGs[0];
    const bool ok = COLS == c0 + 3 && lastEmpty && !A.layers[0].cell(c0 + 1).empty();  // 3 клипа с последней колонки: +2 под них и +1 запасная
    utCheck("колонки_сами_и_запасная", ok, "было колонок " + std::to_string(c0) + ", стало " + std::to_string(COLS) + (lastEmpty ? ", последняя пустая" : ", последняя ЗАНЯТА"));
    ui::mSel.clear(); for (auto& L : A.layers) for (int c = 0; c < COLS; c++) L.cell(c) = Clip(); }, 2);
  // DMX как в Resolume: Lumiverse и светильники в дереве, светильник на поле, «DMX-выход»; правки → XML Resolume → обратно то же
  utDo([] { gGs[1] = (int)gResDmx.size(); gUtDmxKeep = gResDmx; DMXO.clear(); gResDmx.clear(); gDmxDirty = false; gDmxSig = 0; ao::dmxAddLum(); ao::dmxAddFix(); ao::dmxAddFix(); DMXO[0].fx[1].in[0] += 100; dmxTouch(DMXO[0]);
    pnl::advOpen = true; ao::tab = 0; ao::selT = 4; gSelD = 0; gSelF = 1; }, 6);
  utDo([] { ao::tab = 1; }, 6);
  utDo([] { pnl::advOpen = false; ao::tab = 0; dmxFlush(); const float x1 = DMXO[0].fx[1].in[0]; const int s0 = DMXO[0].fx[0].start, s1 = DMXO[0].fx[1].start; const size_t nraw = gResDmx.size();
    gDmxSig = 0; dmxParse(); const bool back = DMXO.size() == 1 && DMXO[0].fx.size() == 2 && std::fabs(DMXO[0].fx[1].in[0] - x1) < .5f && DMXO[0].fx[1].start == s1;
    char b[160]; snprintf(b, sizeof b, "каналы %d и %d, XML экранов %zu, после разбора: светильников %zu, сдвиг %s", s0, s1, nraw, DMXO.empty() ? 0 : DMXO[0].fx.size(), back ? "сохранился" : "ПОТЕРЯН");
    utCheck("dmx_дерево_поле_как_resolume", s0 == 1 && s1 == 97 && nraw == 1 && back, b); gResDmx = gUtDmxKeep; gDmxDirty = false; gDmxSig = 0; dmxParse(); ao::selT = 0; }, 2);
  // ярлыки как в Resolume: правый щелчок — «Убрать» / «Дублировать»; дубль — та же клавиша ещё на одну цель
  utDo([] { const auto keep = BINDS; ui::setLearn(1); learnPick(0, 0, 1); Bind k; k.in = 0; k.code = ImGuiKey_J; learnBind(k);
    BINDS.push_back(BINDS.back()); gDupBind = (int)BINDS.size() - 1; learnPick(0, 1, 3);  // «Дублировать», щелчок по другому клипу
    int onJ = 0; bool both = false, first = false; for (auto& b : BINDS) if (b.in == 0 && b.code == ImGuiKey_J) { onJ++; both |= b.li == 1 && b.col == 3; first |= b.li == 0 && b.col == 1; }
    BINDS.erase(std::remove_if(BINDS.begin(), BINDS.end(), [](const Bind& b) { return ui::scMatch(b, 0, 0, 1, ""); }), BINDS.end());  // «Убрать ярлык» у первого
    int left = 0; for (auto& b : BINDS) left += b.in == 0 && b.code == ImGuiKey_J;
    char t[128]; snprintf(t, sizeof t, "клавиша J на %d целях (дубль %s), после «Убрать» у первого осталось %d", onJ, both && first ? "ок" : "НЕТ", left);
    utCheck("ярлык_убрать_дублировать", onJ == 2 && both && first && left == 1, t); BINDS = keep; ui::setLearn(0); }, 2);
  // новые эффекты (Notch по контрасту и 3D, tools/fx6.py): все 16 в таблице и компилируются видеокартой
  utDo([] { int n = 0, bad = 0; std::string bn; for (int i = 0; i < m2::kFxN; i++) if (!strncmp(m2::kFx[i].key, "y6_", 3)) { n++; if (!A.fx.has(m2::kFx[i].key)) { bad++; bn += std::string(m2::kFx[i].key) + " "; } }
    if (A.fxOk) { A.fx.compileAll(); for (auto& b2 : A.fx.bad) if (b2.rfind("y6_", 0) == 0) { bad++; bn += b2 + " "; } }
    utCheck("новые_эффекты_3d_и_notch", n == 16 && bad == 0, "в таблице " + std::to_string(n) + (bad ? ", не собрались: " + bn : ", все собрались")); }, 2);
  utDo([] { utCheck("нет_совпадающих_имён_в_интерфейсе", gIdConfN == 0, gIdConfN ? "кадров с совпадением " + std::to_string(gIdConfN) + ", первое на шаге " + std::to_string(gIdConfAt) : "нет"); }, 1);
  utDo([] { utCheck("ffmpeg_прогрет_до_чтения_файлов", gFfWarm.load() && gProbeN.load() >= 0 && gProbeN.load() <= 3, std::string(gFfWarm.load() ? "прогрет" : "нет") + ", читается сейчас " + std::to_string(gProbeN.load())); }, 1);
  // демо-композиция первого запуска (папка demo рядом с программой): 3 слоя, 12 клипов; у WebM (VP9) — альфа через libvpx, у фонов (H.264) — нет
  utDo([] { if (GetFileAttributesW((exeDir() + L"demo").c_str()) != INVALID_FILE_ATTRIBUTES) demoComp(); }, 400);
  utDo([] { int n = 0, al = 0, op = 0, bad = 0; std::string e; if (GetFileAttributesW((exeDir() + L"demo").c_str()) == INVALID_FILE_ATTRIBUTES) { utCheck("демо_композиция_первого_запуска", false, "нет папки demo"); return; }
    for (int l = 0; l < (int)A.layers.size(); l++) for (int c = 0; c < COLS; c++) { const Clip& K = A.layers[size_t(l)].cell(c); if (K.media < 0) continue; n++; auto m = A.byId(K.media); if (!m || !m->ready || !m->err.empty() || m->w != 1920) { bad++; if (m) e += m->name + " "; continue; }
      if (m->path.find(L".webm") != std::wstring::npos) { if (m->alpha && !m->vdec.empty()) al++; else { bad++; e += m->name + "(без альфы) "; } } else { if (!m->alpha) op++; } }
    bool low = true; { Layer& B = A.layers.back(); for (int c = 0; c < 4; c++) { auto m = A.byId(B.cell(c).media); if (!m || m->path.find(L".mp4") == std::wstring::npos) low = false; } } if (!low) e += "фоны не в Слое 1 ";
    utCheck("демо_композиция_первого_запуска", n == 12 && bad == 0 && al == 8 && op == 4 && low, "клипов " + std::to_string(n) + ", с альфой " + std::to_string(al) + ", фонов " + std::to_string(op) + (bad ? ", не так: " + e : "")); }, 2);
  utDo([] { FILE* f = _wfopen(utOut.c_str(), L"wb"); if (f) { const std::string r = std::string("{\"ok\":") + (utFails.empty() ? "true" : "false") + "," + utRep.str() + "}"; fwrite(r.data(), 1, r.size(), f); fclose(f); } PostQuitMessage(0); });
}
void uiTestStep() {
  if (!uiTest) return; if (UT.empty()) { utBuild(); utT0 = tcx::nowS(); } if (utI >= (int)UT.size()) return;
  { static double t0 = tcx::nowS(); if (tcx::nowS() - t0 > 480) { utCheck("время_шаг_" + std::to_string(utI) + "_вид_" + std::to_string(UT[size_t(utI)].k), false); PostQuitMessage(0); utI = (int)UT.size(); return; } }
  if (utWait > 0) { utWait--; return; }
  UtAct& a = UT[size_t(utI)];
  switch (a.k) { case 0: { const ImVec2 p = a.at(); if (p.x < 0) { utCheck("нет_цели_" + std::to_string(utI), false); utI++; return; } utMouse(p); break; }
    case 1: utBtn(true); break; case 2: utBtn(false); break; case 3: utWait = a.n; break; case 4: a.fn(); break;
    case 5: { const ImVec2 to = a.at(); if (to.x < 0) { utI++; return; } if (utStepN == 0) utFrom = utCur; utStepN++; const float k = float(utStepN) / a.n; utMouse(ImVec2(utFrom.x + (to.x - utFrom.x) * k, utFrom.y + (to.y - utFrom.y) * k)); if (utStepN < a.n) return; utStepN = 0; break; } }
  utI++;
}
void shotStepFn() {
  if (!shotMode) return; shotFrame++;
  auto shot = [&](const wchar_t* nm) { shotPending = shotDir + L"\\" + nm; };
  switch (shotStep) {
    case 0: { int n = 0; for (const wchar_t* pat : {L"\\*.mov", L"\\*.mp4"}) { WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((A.stDir + pat).c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) { do { A.addFile(A.stDir + L"\\" + fd.cFileName); n++; } while (FindNextFileW(h, &fd)); FindClose(h); } }
      shotStep = 1; shotFrame = 0; return; }
    case 1: { std::vector<std::shared_ptr<Media>> l; { std::lock_guard<std::mutex> g(A.mm); l = A.media; } bool all = !l.empty(); for (auto& m : l) all = all && m->ready; if (!all && shotFrame < 300) return;
      A.newComp();  // как образец 1.0.x: три слоя, те же генераторы в тех же ячейках
      putGen(0, 0, "Точки"); putGen(0, 1, "Круги"); putGen(0, 2, "Волны"); putGen(0, 4, "Бегущая линия");
      putGen(1, 0, "Плазма"); putGen(1, 1, "Градиент"); putGen(1, 2, "Полосы"); putGen(1, 3, "Шашки");
      putGen(2, 0, "Сплошной цвет"); putGen(2, 1, "Шум"); putGen(2, 2, "Градиент"); putGen(2, 3, "Цветные полосы");
      for (size_t i = 0; i < l.size() && i < 2; i++) A.layers[2].cell(5 + i).media = l[i]->id;
      A.layers[1].blend = 2;
      A.triggerColumn(0); A.trigger(2, 2); A.selL = 1; A.selC = 0;
      shotStep = 2; shotFrame = 0; return; }
    case 2: { if (shotFrame == 2) { ui::tabRB = 2; } static double t2 = 0; if (shotFrame == 3) t2 = ImGui::GetTime(); if (shotFrame > 3 && !shotPending.size() && ImGui::GetTime() - t2 > 3 && shotFrame < 100000) { shot(L"1-setka-i-klip.png"); shotFrame = 100000; } if (shotFrame > 100002) { shotStep = 3; shotFrame = 0; } return; }
    case 3: if (shotFrame == 2) { ui::tabRB = 3; A.selL = 0; A.selC = -1; } if (shotFrame == 4) shot(L"2-effekty-i-sloy.png"); if (shotFrame > 5) { shotStep = 4; shotFrame = 0; } return;
    case 4: if (shotFrame == 2) { ui::tabRB = 4; } if (shotFrame == 4) shot(L"3-istochniki-i-kompoziciya.png"); if (shotFrame > 5) { shotStep = 5; shotFrame = 0; } return;
    case 5: if (shotFrame == 2) {
        Screen S; S.name = "LED-экран сцены"; S.w = 1920; S.h = 1080; S.sl.clear();
        Slice a; a.name = "Левая часть"; a.in[0] = 480; a.in[1] = 540; a.in[2] = 960; a.in[3] = 1080; a.out[0] = 500; a.out[1] = 540; a.out[2] = 900; a.out[3] = 1000; a.out[4] = -6;
        Slice b; b.name = "Правая часть"; b.in[0] = 1440; b.in[1] = 540; b.in[2] = 960; b.in[3] = 1080; b.out[0] = 1440; b.out[1] = 420; b.out[2] = 760; b.out[3] = 700; b.soft = true; b.sf[0] = 12;
        S.sl.push_back(a); S.sl.push_back(b); SMask m; m.shape = 1; m.keep = true; m.c[0] = 960; m.c[1] = 540; m.c[2] = 1900; m.c[3] = 1060; S.mk.push_back(m);
        SCR.clear(); SCR.push_back(S); selS = 0; selSl = 1; ao::selT = 1; ui::tabRB = 6; pnl::advOpen = true; }
      if (shotFrame == 6) shot(L"4-ekrany-i-slaysy.png"); if (shotFrame > 7) { shotStep = 6; shotFrame = 0; } return;
    case 6: if (shotFrame == 2) { ui::tabRB = 1; pnl::advOpen = false; A.selL = 1; A.selC = 0; } if (shotFrame == 5) shot(L"5-sloy.png"); if (shotFrame > 6) { shotStep = 7; shotFrame = 0; } return;
    case 7: if (shotFrame == 2) {  // генераторы с текстом и маршрутизатор: сетка внизу, бегущая строка, сверху — уменьшенный маршрут слоя с сеткой
        for (int i = 0; i < 3; i++) A.stopLayer(i);
        pnl::putCgenCell(2, 7, cg::GRID); pnl::putCgenCell(1, 7, cg::TICKER); pnl::putCgenCell(0, 6, cg::MASK);
        { Clip& R = A.layers[0].cell(7); R = Clip(); R.rtr = 0; R.rtL = 2; R.xf.sc = 0.35f; R.xf.tx = 560; R.xf.ty = -300; }
        A.trigger(2, 7); A.trigger(1, 7); A.trigger(0, 7);
        A.selL = 1; A.grpNew(); A.joinGroup(2, A.layers[1].grp); A.insDeck(1); VDECK = 0; A.selG = 0; A.selL = 0; A.selC = 6; ui::tabRB = 4; }
      if (shotFrame == 40) shot(L"6-generatory-i-marshrut.png"); if (shotFrame > 41) { shotStep = 8; shotFrame = 0; } return;
    case 8: if (shotFrame == 2) { ui::tabRB = 7; } if (shotFrame == 6) shot(L"8-zapis.png");
      if (shotFrame == 8) { TCS.src = 4; TCS.artIp.clear(); tcApply(); ui::prefsOpen = true; ui::prefsTab = 5; }
      if (shotFrame == 36) shot(L"7-nastroyki-taymkoda.png");
      if (shotFrame == 38) { ui::prefsOpen = false; if (COLM.size() > 1) { COLM[1].tc = true; COLM[1].tcv = "00:00:10:00"; } ui::TL.fit = true; prefZoom = 125; }
      if (shotFrame == 52) shot(L"9-masshtab-125.png"); if (shotFrame == 54) prefZoom = 0;
      if (shotFrame == 58) ui::forceMenu = 4; if (shotFrame == 63) shot(L"10-menu-sloy.png");
      if (shotFrame == 66) ui::forceMenu = 9; if (shotFrame == 71) shot(L"11-menu-vid.png");
      if (shotFrame == 74) ui::forceMenu = 7; if (shotFrame == 79) shot(L"12-menu-vyhod.png");
      if (shotFrame == 82) { ui::forceMenu = -1; Bind b; b.in = 4; b.ch = 0; b.code = 1; b.tg = 1; b.col = 0; BINDS.push_back(b); b.code = 2; b.tg = 0; b.li = 0; b.col = 1; BINDS.push_back(b); b.code = 2; b.li = 1; BINDS.push_back(b); ui::setLearn(4); ui::selBind = (int)BINDS.size() - 1; }
      if (shotFrame == 88) shot(L"13-yarlyki-dmx.png");
      if (shotFrame == 90) { ui::setLearn(0); pnl::advOpen = true; ao::tab = 0; ao::selT = 1; selSl = 0; ao::ctxForce = ao::CX_SL; }
      if (shotFrame == 97) shot(L"14-vyhod-menu-sreza.png");
      if (shotFrame == 99) ao::ctxForce = ao::CX_FIELD;
      if (shotFrame == 105) shot(L"15-vyhod-menu-polya.png");
      if (shotFrame == 107) { ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true); }
      if (shotFrame == 108) { ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, false); pnl::advOpen = false;
        auto mv = [](int p, int to, ImGuiDir d) { ImGuiWindow* t = ImGui::FindWindowByName(ui::panelWin(to).c_str()); if (!t || !t->DockId) return; ImGuiID id = t->DockId;
          if (d != ImGuiDir_None) { ImGuiID other; id = ImGui::DockBuilderSplitNode(t->DockId, d, 0.4f, nullptr, &other); }
          ImGui::DockBuilderDockWindow(ui::panelWin(p).c_str(), id); };
        mv(ui::P_RB0 + 8, ui::P_CLIP, ImGuiDir_None); mv(ui::P_RB0 + 9, ui::P_MONP, ImGuiDir_Right); ui::focusP = ui::P_RB0 + 8; }
      if (shotFrame == 114) shot(L"16-paneli-peretaskivanie.png");
      if (shotFrame == 115) { ui::dockReset = true; ui::lastTabRB = -1; }
      if (shotFrame == 116 && !SCR.empty() && !SCR[0].sl.empty()) { Slice& l = SCR[0].sl[0]; l.corner = true; const float W = float(SCR[0].w), H = float(SCR[0].h); const float P[8] = {W * .08f, H * .12f, W * .47f, H * .02f, W * .5f, H * .95f, W * .03f, H * .8f}; for (int k = 0; k < 8; k++) l.pts[k] = P[k]; l.src = 1;
        scrDirty = true; pnl::advOpen = true; ao::tab = 1; ao::selT = 1; selS = 0; selSl = 0; }
      if (shotFrame == 124) shot(L"17-vyhod-po-uglam.png");
      if (shotFrame == 126 && !SCR.empty() && !SCR[0].sl.empty()) { Slice& l = SCR[0].sl[0]; l.gx = 4; l.gy = 3; warpFromCorners(l); const int nx = 4; for (int j = 1; j < 3; j++) for (int i = 1; i < 4; i++) { l.wp[size_t(2 * (j * (nx + 1) + i))] += (j == 1 ? 60.f : -40.f); l.wp[size_t(2 * (j * (nx + 1) + i) + 1)] += (i == 2 ? 70.f : 0.f); } scrDirty = true; }
      if (shotFrame == 134) shot(L"18-vyhod-setka-deformacii.png");
      if (shotFrame == 135) { pnl::advOpen = false; ui::tabRB = 7; }
      if (shotFrame == 143) shot(L"19-zapis.png");
      if (shotFrame == 145) { pnl::advOpen = false; gMonOn[2] = gMonOn[3] = true; const int n = (int)A.layers.size(); gMonSrc[2] = n >= 1 ? n - 1 : -1; gMonSrc[3] = n >= 2 ? n - 2 : -1; ui::LY = ui::Layout(); ui::LY.colL = 0.75f; ui::LY.topL = 0.5f; ui::dockReset = true; }
      if (shotFrame == 154) shot(L"20-chetyre-monitora.png");
      if (shotFrame == 157) { gMonOn[2] = gMonOn[3] = false; ui::LY = ui::Layout(); ui::dockReset = true;  // обрезка клипа (как VLP/Resolume) и плашка ТС на клипе
        bool done = false; for (int li = 0; li < (int)A.layers.size() && !done; li++) for (int c = 0; c < COLS && !done; c++) { Clip& K = A.layers[size_t(li)].cell(c); auto m = K.media >= 0 ? A.byId(K.media) : nullptr;
          if (!m || m->img || m->dur < 2) continue; K.trim.inS = m->dur * 0.12; K.trim.outS = m->dur * 0.86; K.trim.cuts = {{m->dur * 0.30, m->dur * 0.40}}; pnl::clipMarkA(K) = m->dur * 0.55; pnl::clipMarkB(K) = m->dur * 0.66;
          K.tcOn = true; K.tcv = "00:00:10:00"; A.selL = li; A.selC = c; A.trigger(li, c); done = true; } }
      if (shotFrame == 166) shot(L"21-obrezka-i-tc.png");
      if (shotFrame == 168) { ui::LY.topR = 0.97f; ui::LY.colL = 0.6f; ui::dockReset = true; }  // панель «Клип» во всю высоту: переход, источник, трансформация
      if (shotFrame == 177) shot(L"22-panel-klipa.png");
      if (shotFrame > 179) { PostQuitMessage(0); shotStep = 9; } return;
  }
}

}  // namespace

// ───────── «Расширенный выход» в своём окне Windows (как Advanced Output в Resolume): свой контекст ImGui, общие шрифты и видеокарта ─────────
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandlerEx(HWND, UINT, WPARAM, LPARAM, ImGuiIO&);
HWND aoHwnd = nullptr; ImGuiContext* aoCtx = nullptr; ComPtr<IDXGISwapChain1> aoSc; ComPtr<ID3D11RenderTargetView> aoRtv; int aoEv = 0;
void aoMkRtv() { ComPtr<ID3D11Texture2D> bb; if (aoSc && SUCCEEDED(aoSc->GetBuffer(0, IID_PPV_ARGS(&bb)))) A.dev->CreateRenderTargetView(bb.Get(), nullptr, &aoRtv); }
LRESULT WINAPI aoProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (aoCtx && ImGui_ImplWin32_WndProcHandlerEx(h, m, w, l, aoCtx->IO)) return 1;
  switch (m) {
    case WM_SIZE: if (aoSc && w != SIZE_MINIMIZED) { aoRtv.Reset(); aoSc->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0); aoMkRtv(); } return 0;
    case WM_CLOSE: ao::close(true); ShowWindow(h, SW_HIDE); return 0;  /* крестик — закрыть с правками (как «Готово») */
    case WM_GETMINMAXINFO: { auto* mm = (MINMAXINFO*)l; mm->ptMinTrackSize.x = 900; mm->ptMinTrackSize.y = 560; return 0; }
    case WM_SYSCOMMAND: if ((w & 0xfff0) == SC_KEYMENU) return 0; break;
  }
  return DefWindowProcW(h, m, w, l);
}
bool aoEnsure() {
  if (aoHwnd) return true;
  HINSTANCE hi = GetModuleHandleW(nullptr);
  WNDCLASSEXW wc = {sizeof wc, CS_CLASSDC, aoProc, 0, 0, hi, LoadIconW(hi, L"IDI_APP"), LoadCursorW(nullptr, IDC_ARROW), nullptr, nullptr, L"MS2AdvOut", nullptr}; RegisterClassExW(&wc);
  const float s = uiS(); const int W = int(1400 * s), H = int(860 * s);
  HMONITOR mon = MonitorFromWindow(A.hwnd, MONITOR_DEFAULTTONEAREST); MONITORINFO mi = {sizeof mi}; GetMonitorInfoW(mon, &mi); const RECT wa = mi.rcWork;
  const int w = std::min(W, int(wa.right - wa.left)), hh = std::min(H, int(wa.bottom - wa.top));
  aoHwnd = CreateWindowExW(0, L"MS2AdvOut", L"Расширенный выход", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - hh) / 2, w, hh, A.hwnd, nullptr, hi, nullptr);
  if (!aoHwnd) return false;
  ComPtr<IDXGIDevice> dd; ComPtr<IDXGIAdapter> ad; ComPtr<IDXGIFactory2> f; A.dev.As(&dd); dd->GetAdapter(&ad); ad->GetParent(IID_PPV_ARGS(&f));
  DXGI_SWAP_CHAIN_DESC1 sd = {}; sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.SampleDesc.Count = 1; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount = 2; sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  if (FAILED(f->CreateSwapChainForHwnd(A.dev.Get(), aoHwnd, &sd, nullptr, nullptr, &aoSc))) { DestroyWindow(aoHwnd); aoHwnd = nullptr; return false; }
  f->MakeWindowAssociation(aoHwnd, DXGI_MWA_NO_ALT_ENTER); aoMkRtv();
  ImGuiContext* prev = ImGui::GetCurrentContext(); ImFontAtlas* atlas = ImGui::GetIO().Fonts;
  aoCtx = ImGui::CreateContext(atlas); ImGui::SetCurrentContext(aoCtx); ImGuiIO& io = ImGui::GetIO(); io.ConfigDebugHighlightIdConflicts = false; io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; io.IniFilename = nullptr; io.FontDefault = sk::F.f12;
  style(); ImGui_ImplWin32_Init(aoHwnd); ImGui_ImplDX11_Init(A.dev.Get(), A.ctx.Get());
  ImGui::SetCurrentContext(prev); return true;
}
void aoFrame() {
  if (!pnl::advOpen) { if (aoHwnd && IsWindowVisible(aoHwnd)) ShowWindow(aoHwnd, SW_HIDE); return; }
  if (!aoEnsure()) { aoWinUse = false; return; }  /* не вышло — по-старому, внутри главного окна */
  if (!IsWindowVisible(aoHwnd)) { ShowWindow(aoHwnd, SW_SHOWNORMAL); SetForegroundWindow(aoHwnd); }
  if (IsIconic(aoHwnd) || !aoRtv) return;
  ImGuiContext* prev = ImGui::GetCurrentContext(); ImGui::SetCurrentContext(aoCtx);
  ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame();
  { ImGuiIO& io = ImGui::GetIO(); const float s = uiScale;
    if (s != 1) { ImGuiContext& g = *GImGui; for (int i = std::min(aoEv, g.InputEventsQueue.Size); i < g.InputEventsQueue.Size; i++) { ImGuiInputEvent& e = g.InputEventsQueue[i]; if (e.Type == ImGuiInputEventType_MousePos && e.MousePos.PosX > -FLT_MAX / 2) { e.MousePos.PosX /= s; e.MousePos.PosY /= s; } }
      io.DisplaySize.x /= s; io.DisplaySize.y /= s; io.DisplayFramebufferScale = ImVec2(s, s); } else io.DisplayFramebufferScale = ImVec2(1, 1); }
  ImGui::NewFrame(); aoEv = GImGui->InputEventsQueue.Size;
  uiAdvOut(); ui::askNameFrame(); sk::wheelFrameEnd();
  ImGui::Render();
  const float clr[4] = {0.043f, 0.047f, 0.059f, 1}; ID3D11RenderTargetView* rt = aoRtv.Get(); A.ctx->OMSetRenderTargets(1, &rt, nullptr); A.ctx->ClearRenderTargetView(rt, clr);
  RECT r; GetClientRect(aoHwnd, &r); D3D11_VIEWPORT vp = {0, 0, float(r.right), float(r.bottom), 0, 1}; A.ctx->RSSetViewports(1, &vp);
  ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData()); aoSc->Present(0, 0);
  ImGui::SetCurrentContext(prev);
  if (!pnl::advOpen) ShowWindow(aoHwnd, SW_HIDE);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  int argc = 0; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  if (argc >= 4 && std::wstring(argv[1]) == L"--selftest") { A.selftest = true; A.stKeepEmpty = true; A.stDir = argv[2]; A.stOut = argv[3]; }
  if (argc >= 4 && std::wstring(argv[1]) == L"--uitest") { A.selftest = true; uiTest = true; A.stDir = argv[2]; utOut = argv[3]; }
  if (argc >= 4 && std::wstring(argv[1]) == L"--shot") { A.selftest = true; shotMode = true; A.stDir = argv[2]; shotDir = argv[3]; CreateDirectoryW(shotDir.c_str(), nullptr); }
  ImGui_ImplWin32_EnableDpiAwareness();
  WNDCLASSEXW wc = {sizeof wc, CS_CLASSDC, WndProc, 0, 0, hi, LoadIconW(hi, L"IDI_APP"), LoadCursorW(nullptr, IDC_ARROW), nullptr, nullptr, L"Mediaserver2", nullptr};
  RegisterClassExW(&wc);
  RECT wr = {0, 0, 1600, 900}; AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);
  A.hwnd = CreateWindowW(L"Mediaserver2", L"Медиасервер 2", WS_OVERLAPPEDWINDOW, shotMode ? 0 : 100, shotMode ? 0 : 100, wr.right - wr.left, wr.bottom - wr.top, nullptr, nullptr, hi, nullptr);
  if (!createDevice()) { MessageBoxW(A.hwnd, L"Не удалось запустить Direct3D 11", L"Медиасервер 2", MB_ICONERROR); return 1; }
  ShowWindow(A.hwnd, A.selftest ? SW_SHOWNORMAL : SW_SHOWMAXIMIZED); UpdateWindow(A.hwnd); DragAcceptFiles(A.hwnd, TRUE);

  IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard; io.ConfigDebugHighlightIdConflicts = uiTest;  /* служебные красные подсказки ImGui пользователю не показываем; в проверке — ищем совпадающие имена */
  static std::string ini = u8(dataDir()) + "layout5.ini"; /* 5 — панели стыкуемые (вкладки как Resolume); проверки — без файла раскладки */ io.IniFilename = (A.selftest || uiTest) ? nullptr : ini.c_str();
  { sk::loadFonts(1); io.FontDefault = sk::F.f12; }  // раскладка — в логических точках; масштаб Windows — целиком через uiS() (шрифт растеризуется в полном разрешении)
  style();
  ImGui_ImplWin32_Init(A.hwnd); ImGui_ImplDX11_Init(A.dev.Get(), A.ctx.Get());

  { const std::wstring ff = exeDir() + L"ffmpeg\\ffmpeg.exe"; if (GetFileAttributesW(ff.c_str()) != INVALID_FILE_ATTRIBUTES) A.ffmpeg = u8(ff); }
  if (A.ffmpeg.empty()) gFfWarm = true;  // прогрев ffmpeg: один запуск до чтения файлов (первый раз Windows проверяет 80-МБ файл)
  else std::thread([ff = A.ffmpeg] { for (int at = 0; at < 4; at++) { if (runCapture(L"\"" + wd(ff) + L"\" -hide_banner -version", 60000).find("ffmpeg version") != std::string::npos) break; Sleep(1000); } gFfWarm = true; }).detach();
  if (A.ffmpeg.empty() && !A.selftest) { std::wstring d = exeDir(); for (auto& ch : d) ch = (wchar_t)towlower(ch); const bool zip = d.find(L"\\temp\\") != std::wstring::npos || d.find(L".zip") != std::wstring::npos;
    MessageBoxW(nullptr, zip ? L"Похоже, программа запущена прямо из архива.\n\nРаспакуйте архив целиком (правый щелчок → «Извлечь всё») и запускайте Mediaserver2.exe из распакованной папки — рядом с ним должна быть папка ffmpeg.\n\nБез неё видео не открывается: нет миниатюр, размер 0x0, композиция чёрная."
                                : L"Рядом с Mediaserver2.exe нет папки ffmpeg\\ffmpeg.exe.\n\nБез неё видео не открывается: нет миниатюр, размер 0x0, композиция чёрная. Распакуйте архив заново целиком.", L"Медиасервер 2 — не найден ffmpeg", MB_ICONWARNING); }
  A.core.ffmpeg = A.ffmpeg; A.core.tickSec = 1.0 / 60; A.core.cacheBytes = size_t(512) << 20;
  if (!A.comp.init(A.dev.Get(), A.ctx.Get())) { MessageBoxW(A.hwnd, wd("Композитор не запустился: " + A.comp.err).c_str(), L"Медиасервер 2", MB_ICONERROR); return 1; }
  pp::animNow = tcx::nowS; pp::learnParam = ui_learnParam; pp::learnCreate = ui::createBindHere; pp::dashLink = dashLinkFn; pp::learnCtx = ui::learnCtxParam; pp::dashName = dashNm;
  A.cgrOk = A.cgr.init(A.dev.Get()); if (!A.cgrOk) A.lastErr = "рисование текста: " + A.cgr.err;
  A.fxOk = A.fx.init(A.dev.Get(), A.ctx.Get()); if (!A.fxOk) A.lastErr = "эффекты: " + A.fx.err;
  A.amix.clockOf = [](int id, ms::LayerClock& c) { return A.core.clock(id, c); };
  A.aout.fill = [](float* o, int n, int sr, double t0) { A.amix.mix(o, n, sr, t0); masterAudio(o, n, sr, t0); if (REC.on) REC.audio(o, n, sr, t0); if (NOUT.on) NOUT.audio(o, n, sr); scrNdiAudio(o, n, sr); };
  A.aout.now = [] { return A.core.now(); };
  OUTS.init(); srunOk = SRUN.init(A.dev.Get(), A.ctx.Get());
  if (!A.selftest) loadSettings(true); else for (bool& q : gPanelOff) q = false;  /* проверкам нужны все панели */
  if (SCR.empty() && !A.selftest) SCR.push_back(newScreen(1));  // как в 1.0.x: «Экран 1» со «Срезом 1» (вся композиция)
  if (!A.aout.start(audioDevId) && !audioDevId.empty()) { audioDevId.clear(); A.aout.start(""); }
  if (A.selftest || !A.load(dataDir() + L"last.ms2")) { if (A.selftest || !demoComp()) A.newComp(); }  // первый запуск — демо, как в Resolume
  aoWinUse = !A.selftest && !uiTest; upd::off = A.selftest || uiTest;

  bool run = true;
  while (run) {
    MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); if (msg.message == WM_QUIT) run = false; }
    if (!run) break;
    tcTick(); stepAnim(); A.amix.levels(A.mL, A.mR, A.lay, A.afft); metroBpm = A.cmp.bpm; A.core.tickSec = A.cmp.fps > 0 ? 1.0 / A.cmp.fps : 1.0 / 60; metroOn = ui::metro; pp::dashVis = VW.dash;
    { static bool warmSeen = false; if (!gFfWarm.load()) A.status = "Подготовка ffmpeg (первый запуск — Windows проверяет файл)…"; else if (!warmSeen) { warmSeen = true; if (A.status.rfind("Подготовка ffmpeg", 0) == 0) A.status = "ffmpeg готов"; } } masterPan = A.cmp.pan; gDefTrig = A.cmp.deftrig; gDefTgt = A.cmp.deftgt; if (A.selftest) gDefTmode = 0; A.stepBlackout(); A.stepPend(); recStep(); A.stepAuto(); A.stepColSync(); A.syncEngine(); A.renderEngine(); syncScreenOutputs(); syncScreenNdi(); renderScreens(scrPanelVis || A.selftest); feedOutputs(); dmxOutStep(); tcq::step(); spareCol();
    ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame();
    { static ImVec2 lastDs(0, 0); ImGuiIO& io2 = ImGui::GetIO();  // свёрнуто: окно 0×0 — раскладку считаем по прежнему размеру, иначе панели сжимаются и так запоминаются
      if (IsIconic(A.hwnd) || io2.DisplaySize.x < 64 || io2.DisplaySize.y < 64) { if (lastDs.x > 0) io2.DisplaySize = lastDs; } else lastDs = io2.DisplaySize; }
    { ImGuiIO& io = ImGui::GetIO(); const float s = uiS(); uiScale = s;  // масштаб интерфейса: всё окно — в логических точках, мышь делим, кадр рисуется в полном разрешении
      if (s != 1) { ImGuiContext& g = *GImGui; for (int i = std::min(evDone, g.InputEventsQueue.Size); i < g.InputEventsQueue.Size; i++) { ImGuiInputEvent& e = g.InputEventsQueue[i]; if (e.Type == ImGuiInputEventType_MousePos && e.MousePos.PosX > -FLT_MAX / 2) { e.MousePos.PosX /= s; e.MousePos.PosY /= s; } }
        io.DisplaySize.x /= s; io.DisplaySize.y /= s; io.DisplayFramebufferScale = ImVec2(s, s); } else io.DisplayFramebufferScale = ImVec2(1, 1); }
    if (!gPendingIni.empty()) { ImGui::LoadIniSettingsFromMemory(gPendingIni.c_str(), gPendingIni.size()); gPendingIni.clear(); }  // своя раскладка: стыковка окон из сохранённого
    ImGui::NewFrame(); evDone = GImGui->InputEventsQueue.Size;
    if (!ImGui::GetIO().WantTextInput && !ImGui::GetIO().KeyCtrl && !learnMode) {
      if (ImGui::IsKeyPressed(ImGuiKey_F, false) && !bindKeyUsed(ImGuiKey_F)) toggleOutput();
      if (ImGui::IsKeyPressed(ImGuiKey_B, false) && !bindKeyUsed(ImGuiKey_B) && !pnl::gClipHover) A.blackout = !A.blackout;  // над панелью «Клип» B — метка обрезки
      for (int c = 0; c < 9 && c < COLS; c++) if (ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_1 + c), false) && !bindKeyUsed(ImGuiKey(ImGuiKey_1 + c))) A.triggerColumnQ(c);
      if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) && ui::mSel.size() > 1) ui::delSelected();
      else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && !ui::mSel.empty()) ui::mSel.clear();
      else if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) && ui::selValid()) { if (A.layers[size_t(A.selL)].isLive(A.selC)) A.stopLayer(A.selL); A.layers[size_t(A.selL)].cell(A.selC) = Clip(); }
    }
    if (!ImGui::GetIO().WantTextInput) {
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Comma)) ui::prefsOpen = true;
      { const int lk[] = {ImGuiKey_K, ImGuiKey_M, ImGuiKey_O, ImGuiKey_X}; for (int m = 0; m < 4; m++) if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey(lk[m]))) ui::setLearn(learnMode == m + 1 ? 0 : m + 1); }  // как Resolume
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_L)) testCard = !testCard; if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_P)) snapshot(); if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_H)) ShowWindow(A.hwnd, SW_MINIMIZE);
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z)) A.undo();
      if (!pnl::advOpen && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_A)) ui::selectAll();
      if (!pnl::advOpen) {  // Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+Shift+S — как написано в меню «Композиция» (в «Расширенном выходе» Ctrl+S — пресет выхода)
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_N)) newShow();
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_O)) compDialog(false);
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_S)) { if (A.compPath.empty()) compDialog(true); else A.status = A.save(A.compPath) ? "Сохранено" : "Не сохранилось"; }
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S)) compDialog(true);
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_C)) gCompSetOpen = true; }
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z) || ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y)) A.redo();
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_K)) A.insDeck((int)DECKS.size());
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_L)) A.insLayer(0);
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_T)) A.insCol(COLS);
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_G)) A.grpNew();
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_C)) ui::clipCopy(false);
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_X)) ui::clipCopy(true);
      if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_V)) ui::clipPaste();
    }
    shortcutsTick();
    ui::frame(); if (!(aoWinUse && pnl::advOpen)) ui::askNameFrame(); ui::compSettingsDlg(); ui::learnCtxFrame(); ui::uiPrefs(); ui::uiBinds(); ui::uiMediaMgr(); ui::uiHelp(); if (!A.selftest) A.undoWatch();
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_A)) pnl::advOpen = true;
    scrPanelVis = pnl::advOpen;
    if (!aoWinUse || !pnl::advOpen) uiAdvOut();
    if (false) { ImGui::SetNextWindowSize(ImVec2(1100, 720), ImGuiCond_FirstUseEver); ImGui::SetNextWindowPos(ImVec2(120, 90), ImGuiCond_FirstUseEver);
      ImGui::PushStyleColor(ImGuiCol_WindowBg, sk::V(sk::PAN)); ImGui::PushStyleColor(ImGuiCol_TitleBg, sk::V(sk::TITLE)); ImGui::PushStyleColor(ImGuiCol_TitleBgActive, sk::V(sk::TITLE)); ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 4));
      if (ImGui::Begin("Расширенный выход", &pnl::advOpen, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking)) { bool v = true; uiScreens(v); }
      ImGui::End(); ImGui::PopStyleVar(2); ImGui::PopStyleColor(3); }
    if (uiTest) uiTestStep(); else if (shotMode) shotStepFn(); else selftestStep();
    if (uiTest && GImGui->DebugDrawIdConflictsId) { if (!gIdConfN++) gIdConfAt = utI; }
    sk::wheelFrameEnd(); ImGui::Render();
    const float clr[4] = {0.05f, 0.05f, 0.06f, 1};
    ID3D11RenderTargetView* rt = A.rtv.Get(); A.ctx->OMSetRenderTargets(1, &rt, nullptr); A.ctx->ClearRenderTargetView(rt, clr);
    RECT r; GetClientRect(A.hwnd, &r); D3D11_VIEWPORT vp = {0, 0, float(r.right), float(r.bottom), 0, 1}; A.ctx->RSSetViewports(1, &vp);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    if (!shotPending.empty()) { saveBackbufferPng(shotPending); shotPending.clear(); }
    A.sc->Present(prefVsync ? 1 : 0, 0);
    if (aoWinUse) aoFrame();
    if (prefAuto > 0 && !A.compPath.empty() && !A.selftest) { const double t = ImGui::GetTime(); if (autoT <= 0) autoT = t; else if (t - autoT > prefAuto * 60.0) { autoT = t; if (A.save(A.compPath)) A.status = "Автосохранение: " + u8(A.compPath); } }
    OUTS.overlay = [](size_t k, const OutWin& o, D3D11_VIEWPORT& v) -> ID3D11ShaderResourceView* {
      if ((!showOutFps && !showOutInfo) || !A.cgrOk) return nullptr; static const int g = cg::byName("Текст"); if (g < 0) return nullptr;
      const float ow = float(o.r.right - o.r.left), oh = float(o.r.bottom - o.r.top); std::string txt; int tw, th; float sz;
      if (showOutInfo) { char b[320]; snprintf(b, sizeof b, "%d. %s · %.0f×%.0f · %s%s", int(k + 1), o.name.c_str(), ow, oh, o.screen >= 0 && o.screen < (int)SCR.size() ? SCR[size_t(o.screen)].name.c_str() : "Композиция", showOutFps ? (" · " + std::to_string(int(ImGui::GetIO().Framerate + .5f)) + " к/с").c_str() : "");
        txt = b; tw = int(std::min(ow, 1600.f)); th = 90; sz = 44; v = {(ow - tw) / 2, (oh - th) / 2, float(tw), float(th), 0, 1}; }
      else { txt = std::to_string(int(ImGui::GetIO().Framerate + .5f)) + " к/с"; tw = 220; th = 64; sz = 40; v = {16, 16, float(tw), float(th), 0, 1}; }
      static std::vector<float> pv; if (pv.empty()) pv = defVals(cg::kG[g].par, cg::kG[g].np); pv[4] = sz; pv[16] = 0;  // размер; чёрная плашка — читается на любой картинке
      int W2 = 0, H2 = 0; std::vector<std::string> tx = cg::defText(g); tx[0] = txt; return A.cgr.draw(g, pv, tx, ImGui::GetTime(), tw, th, W2, H2, "outov" + std::to_string(k)); };
    OUTS.draw([](int sc, int& W, int& H) -> ID3D11ShaderResourceView* {
      if (testCard) { static const int g = cg::byName("Тестовая сетка"); if (g >= 0 && A.cgrOk) { static std::vector<float> v; if (v.empty()) v = defVals(cg::kG[g].par, cg::kG[g].np);  // тестовая таблица на все выходы
          const int tw = sc >= 0 && sc < (int)SCR.size() ? SCR[sc].w : A.cmp.W, th = sc >= 0 && sc < (int)SCR.size() ? SCR[sc].h : A.cmp.H; if (auto t = A.cgr.draw(g, v, cg::defText(g), ImGui::GetTime(), tw, th, W, H, "testcard" + std::to_string(sc))) return t; } }
      if (sc >= 0 && sc < (int)SCR.size()) { W = SCR[sc].w; H = SCR[sc].h; return SRUN.srvAt(size_t(sc)); }
      W = A.cmp.W; H = A.cmp.H; return compView(); });
  }
  A.aout.stop();
  ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
  return 0;
}
