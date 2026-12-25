// Медиасервер 2 — нативная программа: интерфейс Dear ImGui и движок C++ в одном процессе (Direct3D 11).
// Этап 1: окно, сетка клипов (слои × колонки), запуск клипа и колонки, монитор композиции прямо из текстуры движка,
// файлы (добавить, перетащить из проводника и в сетку), звук клипов движком (WASAPI).
// Сборка: MSVC (см. build.bat). Самопроверка: Mediaserver2.exe --selftest <папка с клипами> <отчёт.json>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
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

// ───────── строки ─────────
std::string u8(const std::wstring& w) { if (w.empty()) return {}; int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr); s.resize(n - 1); return s; }
std::wstring wd(const std::string& s) { if (s.empty()) return {}; int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n); w.resize(n - 1); return w; }
std::wstring exeDir() { wchar_t b[MAX_PATH]; GetModuleFileNameW(nullptr, b, MAX_PATH); std::wstring s(b); return s.substr(0, s.find_last_of(L"\\/") + 1); }
std::string fmtTime(double s) { if (s <= 0) return "—"; char b[32]; snprintf(b, sizeof b, "%d:%02d", int(s) / 60, int(s) % 60); return b; }

// ───────── запуск ffmpeg и чтение вывода ─────────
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
  if (ok) {
    char buf[4096]; DWORD got = 0;
    while (ReadFile(r, buf, sizeof buf, &got, nullptr) && got) { if (out.size() < 200000) out.append(buf, got); }
    WaitForSingleObject(pi.hProcess, timeoutMs); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
  }
  CloseHandle(r);
  return out;
}

// ───────── медиатека ─────────
struct Media {
  int id = 0; std::wstring path; std::string name, codec, err;
  int w = 0, h = 0; double fps = 25, dur = 0; bool own = false /*DXV/HAP — свой декодер*/, audio = false;
  std::string wav; std::atomic<bool> ready{false};
};

struct App {
  // окно и видеокарта
  HWND hwnd = nullptr; ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx; ComPtr<IDXGISwapChain1> sc; ComPtr<ID3D11RenderTargetView> rtv;
  bool warp = false; std::string adapter;
  // движок
  ms::EngineCore core; ms::Comp comp; std::map<int, ms::CompLayer> cl; ms::AudioMix amix; ms::AudioOut aout;
  int W = 1920, H = 1080; double renderMs = 0; std::string ffmpeg;
  // модель
  std::mutex mm; std::vector<std::shared_ptr<Media>> media; int nextMedia = 1;
  static constexpr int COLS = 8;
  struct Layer { std::string name; float op = 1, vol = 1; bool mute = false, bypass = false; int cells[COLS]; int active = -1, id = 0; bool needPos = false; Layer() { for (int& c : cells) c = -1; } };
  std::vector<Layer> layers; int nextLayerId = 1; float master = 1, vol = 1;
  std::string lastSig, lastErr;
  // самопроверка
  bool selftest = false; std::wstring stDir, stOut; int stFrame = 0, stPhase = 0;

  std::shared_ptr<Media> byId(int id) { std::lock_guard<std::mutex> l(mm); for (auto& m : media) if (m->id == id) return m; return nullptr; }

  void addFile(const std::wstring& p) {
    auto m = std::make_shared<Media>(); m->path = p; m->name = u8(p.substr(p.find_last_of(L"\\/") + 1));
    { std::lock_guard<std::mutex> l(mm); m->id = nextMedia++; media.push_back(m); }
    std::thread([this, m] { probe(*m); }).detach();
  }
  /** Что за файл: ffmpeg -i (кодек, размер, частота, длительность, звук); звук — в WAV для микшера движка. */
  void probe(Media& m) {
    if (ffmpeg.empty()) { m.err = "нет ffmpeg рядом с программой"; m.ready = true; return; }
    const std::string o = runCapture(L"\"" + wd(ffmpeg) + L"\" -hide_banner -i \"" + m.path + L"\"", 15000);
    auto num = [](const std::string& s, size_t p) { return atof(s.c_str() + p); };
    size_t v = o.find("Video: ");
    if (v == std::string::npos) { m.err = "нет видео"; m.ready = true; return; }
    const size_t ve = o.find('\n', v); const std::string vl = o.substr(v + 7, ve - v - 7);
    m.codec = vl.substr(0, vl.find_first_of(" ,("));
    m.own = m.codec == "dxv" || m.codec == "hap";
    for (size_t i = 0; i + 3 < vl.size(); i++) if (isdigit((unsigned char)vl[i])) { int a = 0, b = 0; if (sscanf(vl.c_str() + i, "%dx%d", &a, &b) == 2 && a >= 16 && b >= 16) { m.w = a; m.h = b; break; } while (i < vl.size() && isdigit((unsigned char)vl[i])) i++; }
    size_t fp = vl.find(" fps"); if (fp != std::string::npos) { size_t s = vl.rfind(' ', fp - 1); m.fps = num(vl, s + 1); }
    else { fp = vl.find(" tbr"); if (fp != std::string::npos) { size_t s = vl.rfind(' ', fp - 1); m.fps = num(vl, s + 1); } }
    if (m.fps < 1 || m.fps > 300) m.fps = 25;
    size_t d = o.find("Duration: "); if (d != std::string::npos) { int hh = 0, mi = 0; double ss = 0; if (sscanf(o.c_str() + d + 10, "%d:%d:%lf", &hh, &mi, &ss) == 3) m.dur = hh * 3600 + mi * 60 + ss; }
    m.audio = o.find("Audio: ") != std::string::npos;
    if (m.audio) {  // звук — один раз во временную папку (по имени и размеру файла)
      wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH, tp);
      WIN32_FILE_ATTRIBUTE_DATA fa = {}; GetFileAttributesExW(m.path.c_str(), GetFileExInfoStandard, &fa);
      const size_t hsh = std::hash<std::wstring>()(m.path) ^ (size_t(fa.nFileSizeLow) * 1315423911u) ^ fa.ftLastWriteTime.dwLowDateTime;
      wchar_t nm[64]; swprintf(nm, 64, L"ms2-%016llx.wav", (unsigned long long)hsh);
      const std::wstring wav = std::wstring(tp) + nm;
      if (GetFileAttributesW(wav.c_str()) == INVALID_FILE_ATTRIBUTES) {
        const std::wstring part = wav + L".part.wav";
        runCapture(L"\"" + wd(ffmpeg) + L"\" -hide_banner -loglevel error -y -i \"" + m.path + L"\" -vn -map 0:a:0 -c:a pcm_s16le -ar 48000 -ac 2 \"" + part + L"\"", 600000);
        MoveFileExW(part.c_str(), wav.c_str(), MOVEFILE_REPLACE_EXISTING);
      }
      if (GetFileAttributesW(wav.c_str()) != INVALID_FILE_ATTRIBUTES) m.wav = u8(wav);
    }
    m.ready = true;
  }

  void trigger(int li, int col) {
    if (li < 0 || li >= (int)layers.size()) return; Layer& L = layers[li];
    if (col < 0 || L.cells[col] < 0) { L.active = -1; return; }
    L.active = col; L.needPos = true;
  }
  void triggerColumn(int col) { for (int i = 0; i < (int)layers.size(); i++) if (layers[i].cells[col] >= 0) trigger(i, col); }

  /** Сцена для движка: слои снизу вверх (в сетке верхний слой — сверху). */
  void syncEngine() {
    std::vector<ms::LayerCfg> list; std::vector<ms::AudioMix::In> auds; std::string sig;
    for (int i = (int)layers.size() - 1; i >= 0; i--) {
      Layer& L = layers[i]; if (L.active < 0 || L.bypass) continue;
      auto m = byId(L.cells[L.active]); if (!m || !m->ready || !m->err.empty() || m->w <= 0) continue;
      ms::LayerCfg c; c.id = L.id; c.path = u8(m->path); c.kind = m->own ? 0 : 4; c.sw = m->w; c.sh = m->h; c.vfps = m->fps; c.vcount = std::max(1, int(m->dur * m->fps + 0.5));
      c.loop = 0; c.play = true; c.rate = 1; c.alpha = std::min(1.f, L.op * master); c.bm = 0;
      if (L.needPos) { c.setPos = true; c.pos = 0; }
      // вписать в композицию по центру (как «Вписать» программы)
      const float k = std::min(float(W) / m->w, float(H) / m->h), rw = m->w * k, rh = m->h * k;
      c.q[0] = -rw / 2; c.q[1] = -rh / 2; c.q[2] = rw; c.q[3] = rh;
      c.inv[0] = 1; c.inv[1] = 0; c.inv[2] = 0; c.inv[3] = 1; c.inv[4] = -W / 2.f; c.inv[5] = -H / 2.f;
      char b[256]; snprintf(b, sizeof b, "%d|%s|%.3f|%d;", c.id, c.path.c_str(), c.alpha, c.setPos ? 1 : 0); sig += b;
      list.push_back(c);
      if (!m->wav.empty()) { ms::AudioMix::In a; a.id = L.id; a.path = m->wav; a.vol = L.mute ? 0.f : L.vol * vol; auds.push_back(a); }
      L.needPos = false;
    }
    if (sig != lastSig) { lastSig = sig; const std::string e = core.set(list); if (!e.empty()) lastErr = e; core.publishClocks(); }
    amix.set(auds);
  }

  /** Кадр движка: распаковка по часам, загрузка на видеокарту, сведение слоёв → текстура композиции. */
  void renderEngine() {
    const auto t0 = std::chrono::steady_clock::now();
    const double t = core.now();
    std::vector<ms::EngineCore::Draw> draws; core.tick(t, draws); core.publishClocks();
    for (auto& d : draws) if (d.up) comp.frame(cl[d.L->cfg.id], *d.up, d.L->vw, d.L->vh);
    for (auto& d : draws) if (d.vf) comp.frameVideo(cl[d.L->cfg.id], d.vf->px.data(), d.vf->w, d.vf->h, d.vf->rgba);
    if (comp.begin(W, H)) {
      for (auto& d : draws) { const auto& c = d.L->cfg; comp.layer(cl[c.id], c.inv, c.q, c.alphaAt(t), c.bm); }
      comp.end(0);
    }
    renderMs = renderMs * 0.9 + 0.1 * std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  }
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
void style() {
  ImGuiStyle& s = ImGui::GetStyle(); ImGui::StyleColorsDark();
  s.WindowRounding = 2; s.FrameRounding = 2; s.TabRounding = 2; s.FramePadding = ImVec2(6, 3); s.ItemSpacing = ImVec2(6, 4); s.WindowPadding = ImVec2(6, 6);
  ImVec4* c = s.Colors; const ImVec4 bg(0.07f, 0.075f, 0.085f, 1), panel(0.10f, 0.105f, 0.12f, 1), blue(0.16f, 0.42f, 0.85f, 1), blueH(0.24f, 0.52f, 0.95f, 1);
  c[ImGuiCol_WindowBg] = panel; c[ImGuiCol_ChildBg] = bg; c[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.09f, 0.1f, 0.98f); c[ImGuiCol_MenuBarBg] = bg;
  c[ImGuiCol_TitleBg] = bg; c[ImGuiCol_TitleBgActive] = ImVec4(0.11f, 0.2f, 0.35f, 1); c[ImGuiCol_Tab] = bg; c[ImGuiCol_TabSelected] = ImVec4(0.11f, 0.24f, 0.43f, 1); c[ImGuiCol_TabHovered] = blueH;
  c[ImGuiCol_Button] = ImVec4(0.17f, 0.18f, 0.2f, 1); c[ImGuiCol_ButtonHovered] = ImVec4(0.22f, 0.3f, 0.45f, 1); c[ImGuiCol_ButtonActive] = blue;
  c[ImGuiCol_FrameBg] = ImVec4(0.14f, 0.15f, 0.17f, 1); c[ImGuiCol_SliderGrab] = blue; c[ImGuiCol_SliderGrabActive] = blueH; c[ImGuiCol_CheckMark] = blueH;
  c[ImGuiCol_Header] = ImVec4(0.11f, 0.24f, 0.43f, 1); c[ImGuiCol_HeaderHovered] = ImVec4(0.16f, 0.32f, 0.55f, 1); c[ImGuiCol_DockingPreview] = blue;
}
void layoutOnce(ImGuiID ds) {
  static bool done = false; if (done) return; done = true;
  if (ImGui::DockBuilderGetNode(ds) && ImGui::DockBuilderGetNode(ds)->IsSplitNode()) return;  // уже сохранённая раскладка
  ImGui::DockBuilderRemoveNode(ds); ImGui::DockBuilderAddNode(ds, ImGuiDockNodeFlags_DockSpace); ImGui::DockBuilderSetNodeSize(ds, ImGui::GetMainViewport()->Size);
  ImGuiID top, bottom; ImGui::DockBuilderSplitNode(ds, ImGuiDir_Up, 0.55f, &top, &bottom);
  ImGuiID right, left; ImGui::DockBuilderSplitNode(bottom, ImGuiDir_Right, 0.42f, &right, &left);
  ImGui::DockBuilderDockWindow("Сетка клипов", top); ImGui::DockBuilderDockWindow("Монитор композиции", right); ImGui::DockBuilderDockWindow("Файлы", left);
  ImGui::DockBuilderFinish(ds);
}
void openFiles() {
  std::vector<wchar_t> buf(65536, 0); OPENFILENAMEW of = {sizeof of}; of.hwndOwner = A.hwnd; of.lpstrFile = buf.data(); of.nMaxFile = DWORD(buf.size());
  of.lpstrFilter = L"Видео\0*.mov;*.mp4;*.avi;*.mkv;*.webm;*.mxf;*.m4v\0Все файлы\0*.*\0"; of.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST;
  if (!GetOpenFileNameW(&of)) return;
  std::wstring dir = buf.data(); const wchar_t* p = buf.data() + dir.size() + 1;
  if (!*p) { A.addFile(dir); return; }
  while (*p) { A.addFile(dir + L"\\" + p); p += wcslen(p) + 1; }
}
void uiGrid() {
  ImGui::Begin("Сетка клипов");
  if (ImGui::Button("+ Слой")) { App::Layer L; L.id = A.nextLayerId++; L.name = "Слой " + std::to_string(A.layers.size() + 1); A.layers.insert(A.layers.begin(), L); }
  ImGui::SameLine(); if (ImGui::Button("■ Стоп всё")) for (auto& L : A.layers) L.active = -1;
  ImGui::SameLine(); ImGui::SetNextItemWidth(140); ImGui::SliderFloat("Мастер", &A.master, 0, 1, "%.2f");
  ImGui::SameLine(); ImGui::SetNextItemWidth(120); ImGui::SliderFloat("Громкость", &A.vol, 0, 1, "%.2f");
  const float cw = std::max(70.f, (ImGui::GetContentRegionAvail().x - 190) / App::COLS - 4);
  if (ImGui::BeginTable("grid", App::COLS + 1, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_ScrollY)) {
    ImGui::TableSetupColumn("слой", ImGuiTableColumnFlags_WidthFixed, 180);
    for (int c = 0; c < App::COLS; c++) ImGui::TableSetupColumn(("##c" + std::to_string(c)).c_str(), ImGuiTableColumnFlags_WidthFixed, cw);
    ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0); ImGui::TextDisabled("Колонки");
    for (int c = 0; c < App::COLS; c++) { ImGui::TableSetColumnIndex(c + 1); ImGui::PushID(1000 + c); if (ImGui::Button(("▶ " + std::to_string(c + 1)).c_str(), ImVec2(cw, 0))) A.triggerColumn(c); ImGui::PopID(); }
    for (int li = 0; li < (int)A.layers.size(); li++) {
      App::Layer& L = A.layers[li]; ImGui::PushID(L.id);
      ImGui::TableNextRow(0, 64); ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(L.name.c_str()); ImGui::SameLine(); if (ImGui::SmallButton("✕")) L.active = -1;
      ImGui::SetNextItemWidth(170); ImGui::SliderFloat("##op", &L.op, 0, 1, "прозр. %.2f");
      ImGui::Checkbox("Звук", &L.mute); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Галочка — звук слоя выключен");
      ImGui::SameLine(); ImGui::Checkbox("Обход", &L.bypass);
      for (int c = 0; c < App::COLS; c++) {
        ImGui::TableSetColumnIndex(c + 1); ImGui::PushID(c);
        auto m = L.cells[c] >= 0 ? A.byId(L.cells[c]) : nullptr; const bool act = L.active == c;
        if (act) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.42f, 0.85f, 1));
        std::string lab = m ? m->name : std::string(""); if (m && !m->ready) lab += "\n(читаю…)"; else if (m && !m->err.empty()) lab += "\n" + m->err;
        if (ImGui::Button((lab + "##cell").c_str(), ImVec2(cw, 58)) && m) A.trigger(li, c);
        if (act) ImGui::PopStyleColor();
        if (m && ImGui::IsItemHovered()) ImGui::SetTooltip("%s\n%s · %dx%d · %.2f к/с · %s%s", m->name.c_str(), m->codec.c_str(), m->w, m->h, m->fps, fmtTime(m->dur).c_str(), m->audio ? " · звук" : "");
        if (ImGui::BeginDragDropTarget()) { if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("MEDIA")) L.cells[c] = *(const int*)p->Data; ImGui::EndDragDropTarget(); }
        if (m && ImGui::BeginPopupContextItem("cellmenu")) { if (ImGui::MenuItem("Убрать клип")) { L.cells[c] = -1; if (act) L.active = -1; } ImGui::EndPopup(); }
        ImGui::PopID();
      }
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
  ImGui::End();
}
void uiMonitor() {
  ImGui::Begin("Монитор композиции");
  const ImVec2 av = ImGui::GetContentRegionAvail(); const float k = std::min(av.x / A.W, (av.y - 4) / A.H);
  if (k > 0 && A.comp.outSrv()) {
    const ImVec2 sz(A.W * k, A.H * k); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (av.x - sz.x) / 2);
    ImGui::Image((ImTextureID)(intptr_t)A.comp.outSrv(), sz);
  }
  ImGui::End();
}
void uiFiles() {
  ImGui::Begin("Файлы");
  if (ImGui::Button("Добавить файлы…")) openFiles();
  ImGui::SameLine(); ImGui::TextDisabled("или перетащите файлы в окно; клип — мышью в ячейку сетки");
  std::vector<std::shared_ptr<Media>> list; { std::lock_guard<std::mutex> l(A.mm); list = A.media; }
  if (ImGui::BeginTable("files", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable)) {
    ImGui::TableSetupColumn("Имя"); ImGui::TableSetupColumn("Кодек"); ImGui::TableSetupColumn("Размер"); ImGui::TableSetupColumn("Длит."); ImGui::TableHeadersRow();
    for (auto& m : list) {
      ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0); ImGui::PushID(m->id);
      ImGui::Selectable(m->name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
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
  ImGui::Text("%.0f к/с · сведение %.2f мс · композиция %dx%d · %s%s · звук: %s", ImGui::GetIO().Framerate, A.renderMs, A.W, A.H, A.adapter.c_str(), A.warp ? " (программно)" : "", A.aout.running() ? A.aout.dev.c_str() : "нет");
  if (!A.lastErr.empty()) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), " · %s", A.lastErr.c_str()); }
  ImGui::End();
}

// ───────── самопроверка ─────────
void selftestStep() {
  if (!A.selftest) return;
  A.stFrame++;
  if (A.stPhase == 0) {  // файлы из папки
    int n = 0;
    for (const wchar_t* pat : {L"\\*.mov", L"\\*.mp4"}) { WIN32_FIND_DATAW fd; HANDLE f = FindFirstFileW((A.stDir + pat).c_str(), &fd);
      if (f != INVALID_HANDLE_VALUE) { do { if (n < 3) { A.addFile(A.stDir + L"\\" + fd.cFileName); n++; } } while (FindNextFileW(f, &fd)); FindClose(f); } }
    A.stPhase = 1; return;
  }
  if (A.stPhase == 1) {  // все прочитаны → в первую колонку, запуск
    std::vector<std::shared_ptr<Media>> l; { std::lock_guard<std::mutex> g(A.mm); l = A.media; }
    bool all = !l.empty(); for (auto& m : l) all = all && m->ready;
    if (!all && A.stFrame < 600) return;
    for (size_t i = 0; i < l.size() && i < A.layers.size(); i++) A.layers[i].cells[0] = l[i]->id;
    A.triggerColumn(0); A.stPhase = 2; A.stFrame = 0; return;
  }
  if (A.stPhase == 2 && A.stFrame >= 150) {  // 150 кадров → картинка, отчёт
    std::vector<uint8_t> px; long lit = 0, tot = 0;
    if (A.comp.readback(A.comp.out(), px)) for (size_t i = 0; i < px.size(); i += 4 * 97) { tot++; if (px[i] + px[i + 1] + px[i + 2] > 30) lit++; }
    std::string files; { std::lock_guard<std::mutex> g(A.mm); for (auto& m : A.media) files += "{\"имя\":\"" + m->name + "\",\"кодек\":\"" + m->codec + "\",\"свой\":" + (m->own ? "true" : "false") + ",\"err\":\"" + m->err + "\"},"; }
    if (!files.empty()) files.pop_back();
    char b[1024]; snprintf(b, sizeof b, "{\"ok\":%s,\"кадров_в_секунду\":%.1f,\"сведение_мс\":%.3f,\"светлых\":%ld,\"из\":%ld,\"видеокарта\":\"%s\",\"программно\":%s,\"ошибка\":\"%s\",\"файлы\":[",
      (tot && lit > tot / 10) ? "true" : "false", ImGui::GetIO().Framerate, A.renderMs, lit, tot, A.adapter.c_str(), A.warp ? "true" : "false", A.lastErr.c_str());
    std::string rep = std::string(b) + files + "]}";
    FILE* f = _wfopen(A.stOut.c_str(), L"wb"); if (f) { fwrite(rep.data(), 1, rep.size(), f); fclose(f); }
    PostQuitMessage(0); A.stPhase = 3;
  }
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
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
  static std::string ini = u8(exeDir()) + "mediaserver2.ini"; io.IniFilename = A.selftest ? nullptr : ini.c_str();
  { const float dpi = ImGui_ImplWin32_GetDpiScaleForHwnd(A.hwnd); ImFont* f = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.f * dpi);
    if (f) io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\seguisym.ttf", 16.f * dpi, [] { static ImFontConfig c; c.MergeMode = true; return &c; }());
    ImGui::GetStyle().ScaleAllSizes(dpi); }
  style();
  ImGui_ImplWin32_Init(A.hwnd); ImGui_ImplDX11_Init(A.dev.Get(), A.ctx.Get());

  // движок на той же видеокарте
  { const std::wstring ff = exeDir() + L"ffmpeg\\ffmpeg.exe"; if (GetFileAttributesW(ff.c_str()) != INVALID_FILE_ATTRIBUTES) A.ffmpeg = u8(ff); }
  A.core.ffmpeg = A.ffmpeg; A.core.tickSec = 1.0 / 60; A.core.cacheBytes = size_t(512) << 20;
  if (!A.comp.init(A.dev.Get(), A.ctx.Get())) { MessageBoxW(A.hwnd, wd("Композитор не запустился: " + A.comp.err).c_str(), L"Медиасервер 2", MB_ICONERROR); return 1; }
  A.amix.clockOf = [](int id, ms::LayerClock& c) { return A.core.clock(id, c); };
  A.aout.fill = [](float* o, int n, int sr, double t0) { A.amix.mix(o, n, sr, t0); };
  A.aout.now = [] { return A.core.now(); };
  A.aout.start("");
  for (int i = 0; i < 3; i++) { App::Layer L; L.id = A.nextLayerId++; L.name = "Слой " + std::to_string(3 - i); A.layers.push_back(L); }

  bool run = true;
  while (run) {
    MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); if (msg.message == WM_QUIT) run = false; }
    if (!run) break;
    A.syncEngine();
    A.renderEngine();
    ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
    if (ImGui::BeginMainMenuBar()) {
      if (ImGui::BeginMenu("Файл")) { if (ImGui::MenuItem("Добавить файлы…")) openFiles(); ImGui::Separator(); if (ImGui::MenuItem("Выход")) PostQuitMessage(0); ImGui::EndMenu(); }
      if (ImGui::BeginMenu("Композиция")) { if (ImGui::MenuItem("Добавить слой")) { App::Layer L; L.id = A.nextLayerId++; L.name = "Слой " + std::to_string(A.layers.size() + 1); A.layers.insert(A.layers.begin(), L); } if (ImGui::MenuItem("Остановить все слои")) for (auto& L : A.layers) L.active = -1; ImGui::EndMenu(); }
      ImGui::EndMainMenuBar();
    }
    const ImGuiID ds = ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport()); layoutOnce(ds);
    uiGrid(); uiMonitor(); uiFiles(); uiStatus();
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
