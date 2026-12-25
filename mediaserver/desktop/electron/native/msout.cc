// Медиасервер — вывод на экраны через свой движок (Windows, Direct3D 11).
// На каждый дисплей — своё полноэкранное окно без рамки и свой поток показа: flip-модель DXGI, vsync,
// показ на каждом обновлении экрана (последний кадр, если новый не пришёл). Кадры приходят из программы
// общей текстурой видеокарты (закадровое окно Electron) — без копирования через процессор.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <napi.h>
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_3.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include "core/rec.hpp"
#include "core/texdec.hpp"
#include "core/d3dcomp.hpp"
#include "core/engine_core.hpp"
#include "core/fxrun.hpp"
#include "core/screen.hpp"
#include <mmsystem.h>
#include <wincodec.h>
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace {

const char* kShader = R"(
Texture2D tx : register(t0);
SamplerState ss : register(s0);
struct V { float4 p : SV_Position; float2 u : TEXCOORD0; };
V vs(uint id : SV_VertexID) {
  V o; float2 p = float2(id == 1 ? 3.0 : -1.0, id == 2 ? -3.0 : 1.0);
  o.p = float4(p, 0, 1); o.u = float2((p.x + 1.0) * 0.5, (1.0 - p.y) * 0.5); return o;
}
float4 ps(V i) : SV_Target { float4 c = tx.Sample(ss, i.u); return float4(c.rgb, 1.0); }
)";

// ── общее устройство: создаётся на той видеокарте, где лежат кадры программы
struct Gpu {
  std::mutex m;
  ComPtr<ID3D11Device> dev;
  ComPtr<ID3D11Device1> dev1;
  ComPtr<ID3D11DeviceContext> ctx;
  ComPtr<ID3D11VertexShader> vs;
  ComPtr<ID3D11PixelShader> ps;
  ComPtr<ID3D11SamplerState> smp;
  std::wstring adapter;
  std::string err;
} G;
std::atomic<unsigned> PREF_VEN{0}, PREF_DEV{0};  // видеокарта, на которой рисует программа (Chromium): движок — на ней же
// Контекст видеокарты один на всех (потоки выходов, кадры программы, движок): последовательность команд — под этой блокировкой.
std::recursive_mutex CTX;

bool makeDevice(IDXGIAdapter* ad, D3D_DRIVER_TYPE type, ComPtr<ID3D11Device>& dev, ComPtr<ID3D11DeviceContext>& ctx) {
  const D3D_FEATURE_LEVEL fl[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
  UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
  HRESULT hr = D3D11CreateDevice(ad, ad ? D3D_DRIVER_TYPE_UNKNOWN : type, nullptr, flags, fl, 4, D3D11_SDK_VERSION, &dev, nullptr, &ctx);
  if (FAILED(hr)) hr = D3D11CreateDevice(ad, ad ? D3D_DRIVER_TYPE_UNKNOWN : type, nullptr, flags, fl + 1, 3, D3D11_SDK_VERSION, &dev, nullptr, &ctx);
  return SUCCEEDED(hr);
}

bool buildPipeline(ID3D11Device* dev, ComPtr<ID3D11VertexShader>& vs, ComPtr<ID3D11PixelShader>& ps, ComPtr<ID3D11SamplerState>& smp, std::string& err) {
  ComPtr<ID3DBlob> bv, bp, be;
  if (FAILED(D3DCompile(kShader, strlen(kShader), "msout", nullptr, nullptr, "vs", "vs_4_0", 0, 0, &bv, &be))) { err = be ? (const char*)be->GetBufferPointer() : "vs"; return false; }
  if (FAILED(D3DCompile(kShader, strlen(kShader), "msout", nullptr, nullptr, "ps", "ps_4_0", 0, 0, &bp, &be))) { err = be ? (const char*)be->GetBufferPointer() : "ps"; return false; }
  if (FAILED(dev->CreateVertexShader(bv->GetBufferPointer(), bv->GetBufferSize(), nullptr, &vs))) { err = "CreateVertexShader"; return false; }
  if (FAILED(dev->CreatePixelShader(bp->GetBufferPointer(), bp->GetBufferSize(), nullptr, &ps))) { err = "CreatePixelShader"; return false; }
  D3D11_SAMPLER_DESC sd = {};
  sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; sd.MaxLOD = D3D11_FLOAT32_MAX;
  if (FAILED(dev->CreateSamplerState(&sd, &smp))) { err = "CreateSamplerState"; return false; }
  return true;
}

void protect(ID3D11DeviceContext* ctx) {
  // контекст один на все потоки показа и на поток программы — включаем встроенную блокировку
  ComPtr<ID3D10Multithread> mt;
  if (SUCCEEDED(ctx->QueryInterface(IID_PPV_ARGS(&mt)))) mt->SetMultithreadProtected(TRUE);
}

// открыть общую текстуру; при первом кадре — найти видеокарту, на которой она живёт
ComPtr<ID3D11Texture2D> openShared(HANDLE h) {
  ComPtr<ID3D11Texture2D> t;
  if (G.dev1 && SUCCEEDED(G.dev1->OpenSharedResource1(h, IID_PPV_ARGS(&t)))) return t;
  if (G.dev && SUCCEEDED(G.dev->OpenSharedResource(h, IID_PPV_ARGS(&t)))) return t;
  if (G.dev) return nullptr;
  ComPtr<IDXGIFactory1> f;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&f)))) { G.err = "DXGI"; return nullptr; }
  ComPtr<IDXGIAdapter1> ad;
  for (UINT i = 0; f->EnumAdapters1(i, &ad) != DXGI_ERROR_NOT_FOUND; i++, ad.Reset()) {
    ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx; ComPtr<ID3D11Device1> d1;
    if (!makeDevice(ad.Get(), D3D_DRIVER_TYPE_UNKNOWN, dev, ctx)) continue;
    dev.As(&d1);
    ComPtr<ID3D11Texture2D> tt;
    bool ok = (d1 && SUCCEEDED(d1->OpenSharedResource1(h, IID_PPV_ARGS(&tt)))) || SUCCEEDED(dev->OpenSharedResource(h, IID_PPV_ARGS(&tt)));
    if (!ok) continue;
    if (!buildPipeline(dev.Get(), G.vs, G.ps, G.smp, G.err)) return nullptr;
    protect(ctx.Get());
    DXGI_ADAPTER_DESC1 ds; ad->GetDesc1(&ds); G.adapter = ds.Description;
    G.dev = dev; G.dev1 = d1; G.ctx = ctx; G.err.clear();
    return tt;
  }
  G.err = "кадр программы не открылся ни на одной видеокарте";
  return nullptr;
}

DXGI_FORMAT typed(DXGI_FORMAT f) {
  switch (f) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS: return DXGI_FORMAT_B8G8R8A8_UNORM;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
    default: return f;
  }
}

// ── один выход = одно окно на дисплее + свой поток показа
struct Out {
  std::string key;
  int x = 0, y = 0, w = 0, h = 0;
  std::thread th;
  std::atomic<bool> run{true};
  std::atomic<HWND> hwnd{nullptr};
  std::mutex m;                       // кадр
  ComPtr<ID3D11Texture2D> tex;        // последний кадр программы (своя копия)
  ComPtr<ID3D11ShaderResourceView> srv;
  std::atomic<uint64_t> frames{0}, presents{0}, missed{0}, repeats{0};
  std::atomic<double> hz{0}, gapMax{0};
  std::atomic<bool> fresh{false};
  std::string err;
};
std::mutex OM;
std::map<std::string, std::shared_ptr<Out>> OUTS;

const wchar_t* kCls = L"MediaserverNativeOut";
LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM a, LPARAM b) {
  if (m == WM_SETCURSOR) { SetCursor(nullptr); return TRUE; }
  if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
  if (m == WM_ERASEBKGND) { RECT r; GetClientRect(w, &r); FillRect((HDC)a, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; }
  return DefWindowProcW(w, m, a, b);
}
void regClass() {
  static std::once_flag f;
  std::call_once(f, [] { WNDCLASSEXW c = {sizeof(c)}; c.lpfnWndProc = wndProc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = kCls; c.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassExW(&c); });
}

void outLoop(std::shared_ptr<Out> o) {
  regClass();
  HWND hw = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kCls, L"Медиасервер — выход", WS_POPUP, o->x, o->y, o->w, o->h, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
  o->hwnd = hw;
  if (!hw) { o->err = "окно не создано"; return; }
  ShowWindow(hw, SW_SHOWNOACTIVATE);
  SetWindowPos(hw, HWND_TOPMOST, o->x, o->y, o->w, o->h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
  ComPtr<IDXGISwapChain1> sc;
  ComPtr<IDXGISwapChain2> sc2;
  HANDLE waitable = nullptr;
  LARGE_INTEGER qf, last = {}; QueryPerformanceFrequency(&qf);
  double period = 0;
  MSG msg;
  while (o->run) {
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    if (!G.dev) { Sleep(10); continue; }      // устройство появится с первым кадром программы
    if (!sc) {
      ComPtr<IDXGIDevice> dd; ComPtr<IDXGIAdapter> ad; ComPtr<IDXGIFactory2> f;
      G.dev.As(&dd); dd->GetAdapter(&ad); ad->GetParent(IID_PPV_ARGS(&f));
      DXGI_SWAP_CHAIN_DESC1 d = {};
      d.Width = o->w; d.Height = o->h; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1;
      d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
      d.Flags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
      if (!f || FAILED(f->CreateSwapChainForHwnd(G.dev.Get(), hw, &d, nullptr, nullptr, &sc))) {
        d.Flags = 0; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        if (!f || FAILED(f->CreateSwapChainForHwnd(G.dev.Get(), hw, &d, nullptr, nullptr, &sc))) { o->err = "swapchain"; Sleep(200); continue; }
      }
      f->MakeWindowAssociation(hw, DXGI_MWA_NO_ALT_ENTER);
      if (SUCCEEDED(sc.As(&sc2))) { sc2->SetMaximumFrameLatency(1); waitable = sc2->GetFrameLatencyWaitableObject(); }
      DEVMODEW dm = {}; dm.dmSize = sizeof(dm);
      HMONITOR mon = MonitorFromWindow(hw, MONITOR_DEFAULTTONEAREST); MONITORINFOEXW mi = {}; mi.cbSize = sizeof(mi);
      if (GetMonitorInfoW(mon, &mi) && EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1) o->hz = (double)dm.dmDisplayFrequency;
      period = o->hz > 0 ? 1.0 / o->hz : 1.0 / 60;
    }
    if (waitable) WaitForSingleObjectEx(waitable, 100, TRUE);
    {
      ComPtr<ID3D11Texture2D> bb; ComPtr<ID3D11RenderTargetView> rtv;
      if (FAILED(sc->GetBuffer(0, IID_PPV_ARGS(&bb))) || FAILED(G.dev->CreateRenderTargetView(bb.Get(), nullptr, &rtv))) { Sleep(5); continue; }
      std::lock_guard<std::recursive_mutex> cx(CTX);
      std::lock_guard<std::mutex> lk(o->m);
      ID3D11RenderTargetView* r = rtv.Get();
      G.ctx->OMSetRenderTargets(1, &r, nullptr);
      D3D11_VIEWPORT vp = {0, 0, (float)o->w, (float)o->h, 0, 1}; G.ctx->RSSetViewports(1, &vp);
      if (o->srv) {
        ID3D11ShaderResourceView* s = o->srv.Get(); ID3D11SamplerState* sm = G.smp.Get();
        G.ctx->IASetInputLayout(nullptr); G.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        G.ctx->VSSetShader(G.vs.Get(), nullptr, 0); G.ctx->PSSetShader(G.ps.Get(), nullptr, 0);
        G.ctx->PSSetShaderResources(0, 1, &s); G.ctx->PSSetSamplers(0, 1, &sm);
        G.ctx->Draw(3, 0);
        ID3D11ShaderResourceView* none = nullptr; G.ctx->PSSetShaderResources(0, 1, &none);
      } else { const float k[4] = {0, 0, 0, 1}; G.ctx->ClearRenderTargetView(r, k); }
      if (!o->fresh.exchange(false)) o->repeats++;
    }
    sc->Present(1, 0);
    o->presents++;
    // пропуски: интервал между показами больше полутора периодов экрана
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    if (last.QuadPart) {
      double dt = double(now.QuadPart - last.QuadPart) / qf.QuadPart;
      if (dt > o->gapMax) o->gapMax = dt;
      if (period > 0 && dt > period * 1.5) o->missed += (uint64_t)(dt / period + 0.5) - 1;
    }
    last = now;
  }
  if (waitable) CloseHandle(waitable);
  sc2.Reset(); sc.Reset();
  DestroyWindow(hw);
}

std::shared_ptr<Out> getOut(const std::string& k) { std::lock_guard<std::mutex> lk(OM); auto it = OUTS.find(k); return it == OUTS.end() ? nullptr : it->second; }

// ── JS: open(key, x, y, w, h)
Napi::Value Open(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  if (info.Length() < 5) { Napi::TypeError::New(env, "open(key,x,y,w,h)").ThrowAsJavaScriptException(); return env.Undefined(); }
  std::string k = info[0].As<Napi::String>();
  auto o = std::make_shared<Out>();
  o->key = k; o->x = info[1].As<Napi::Number>(); o->y = info[2].As<Napi::Number>(); o->w = std::max(16, (int)info[3].As<Napi::Number>()); o->h = std::max(16, (int)info[4].As<Napi::Number>());
  std::shared_ptr<Out> old;
  {
    std::lock_guard<std::mutex> lk(OM);
    auto it = OUTS.find(k);
    if (it != OUTS.end()) { old = it->second; OUTS.erase(it); }
  }
  if (old) { old->run = false; if (old->th.joinable()) old->th.join(); }  // ждём вне блокировки списка (движок берёт её под CTX)
  { std::lock_guard<std::mutex> lk(OM); OUTS[k] = o; }
  o->th = std::thread(outLoop, o);
  return Napi::Boolean::New(env, true);
}

// ── JS: present(key, handleBuffer) — кадр программы (общая текстура) → своя копия выхода
Napi::Value Present(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  auto o = info.Length() > 1 ? getOut(info[0].As<Napi::String>()) : nullptr;
  if (!o || !info[1].IsBuffer()) return Napi::Boolean::New(env, false);
  auto b = info[1].As<Napi::Buffer<uint8_t>>();
  if (b.Length() < sizeof(HANDLE)) return Napi::Boolean::New(env, false);
  HANDLE h; memcpy(&h, b.Data(), sizeof(HANDLE));
  std::lock_guard<std::mutex> gl(G.m);
  ComPtr<ID3D11Texture2D> src = openShared(h);
  if (!src) return Napi::Boolean::New(env, false);
  D3D11_TEXTURE2D_DESC d; src->GetDesc(&d);
  ComPtr<IDXGIKeyedMutex> km; bool locked = false;
  if (SUCCEEDED(src.As(&km))) locked = km->AcquireSync(0, 8) == S_OK;
  {
    std::lock_guard<std::recursive_mutex> cx(CTX);  // порядок везде один: CTX, потом выход
    std::lock_guard<std::mutex> lk(o->m);
    D3D11_TEXTURE2D_DESC cd = {};
    if (o->tex) o->tex->GetDesc(&cd);
    if (!o->tex || cd.Width != d.Width || cd.Height != d.Height || cd.Format != d.Format) {
      D3D11_TEXTURE2D_DESC nd = {}; nd.Width = d.Width; nd.Height = d.Height; nd.MipLevels = 1; nd.ArraySize = 1; nd.Format = d.Format;
      nd.SampleDesc.Count = 1; nd.Usage = D3D11_USAGE_DEFAULT; nd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
      o->tex.Reset(); o->srv.Reset();
      if (FAILED(G.dev->CreateTexture2D(&nd, nullptr, &o->tex))) { if (locked) km->ReleaseSync(0); return Napi::Boolean::New(env, false); }
      D3D11_SHADER_RESOURCE_VIEW_DESC sv = {}; sv.Format = typed(d.Format); sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; sv.Texture2D.MipLevels = 1;
      if (FAILED(G.dev->CreateShaderResourceView(o->tex.Get(), &sv, &o->srv))) { o->tex.Reset(); if (locked) km->ReleaseSync(0); return Napi::Boolean::New(env, false); }
    }
    G.ctx->CopyResource(o->tex.Get(), src.Get());
    G.ctx->Flush();
    o->fresh = true;
  }
  if (locked) km->ReleaseSync(0);
  o->frames++;
  return Napi::Boolean::New(env, true);
}

Napi::Value Close(const Napi::CallbackInfo& info) {
  std::shared_ptr<Out> o;
  { std::lock_guard<std::mutex> lk(OM); auto it = OUTS.find(info[0].As<Napi::String>()); if (it != OUTS.end()) { o = it->second; OUTS.erase(it); } }
  if (o) { o->run = false; if (o->th.joinable()) o->th.join(); }
  return info.Env().Undefined();
}

Napi::Value Stats(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  auto o = getOut(info[0].As<Napi::String>());
  if (!o) return env.Null();
  Napi::Object r = Napi::Object::New(env);
  r.Set("frames", (double)o->frames); r.Set("presents", (double)o->presents); r.Set("missed", (double)o->missed);
  r.Set("repeats", (double)o->repeats); r.Set("hz", (double)o->hz); r.Set("gapMaxMs", (double)o->gapMax * 1000.0);
  r.Set("w", o->w); r.Set("h", o->h); r.Set("err", o->err);
  return r;
}

Napi::Value Info(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  Napi::Object r = Napi::Object::New(env);
  r.Set("version", "1.0.0");
  std::string a; for (wchar_t c : G.adapter) a += c < 128 ? (char)c : '?';
  r.Set("adapter", a); r.Set("device", (bool)G.dev); r.Set("err", G.err);
  { std::lock_guard<std::mutex> lk(OM); r.Set("outputs", (double)OUTS.size()); }
  return r;
}

// ── самотест (сборка на GitHub): программный Direct3D (WARP), шейдер вывода, рисуем тестовую текстуру и читаем пиксель
Napi::Value SelfTest(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  Napi::Object r = Napi::Object::New(env);
  ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx;
  if (!makeDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, dev, ctx) && !makeDevice(nullptr, D3D_DRIVER_TYPE_WARP, dev, ctx)) { r.Set("ok", false); r.Set("why", "D3D11"); return r; }
  ComPtr<ID3D11VertexShader> vs; ComPtr<ID3D11PixelShader> ps; ComPtr<ID3D11SamplerState> smp; std::string err;
  if (!buildPipeline(dev.Get(), vs, ps, smp, err)) { r.Set("ok", false); r.Set("why", err); return r; }
  const UINT W = 8, H = 8; std::vector<uint32_t> px(W * H, 0xFF2080F0u); // RGBA (little-endian): R=0xF0 G=0x80 B=0x20
  D3D11_TEXTURE2D_DESC d = {}; d.Width = W; d.Height = H; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  D3D11_SUBRESOURCE_DATA sd = {px.data(), W * 4, 0};
  ComPtr<ID3D11Texture2D> src, rt, rb; ComPtr<ID3D11ShaderResourceView> srv; ComPtr<ID3D11RenderTargetView> rtv;
  dev->CreateTexture2D(&d, &sd, &src); dev->CreateShaderResourceView(src.Get(), nullptr, &srv);
  d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.BindFlags = D3D11_BIND_RENDER_TARGET; dev->CreateTexture2D(&d, nullptr, &rt); dev->CreateRenderTargetView(rt.Get(), nullptr, &rtv);
  d.BindFlags = 0; d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; dev->CreateTexture2D(&d, nullptr, &rb);
  if (!srv || !rtv || !rb) { r.Set("ok", false); r.Set("why", "textures"); return r; }
  ID3D11RenderTargetView* rr = rtv.Get(); ctx->OMSetRenderTargets(1, &rr, nullptr);
  D3D11_VIEWPORT vp = {0, 0, (float)W, (float)H, 0, 1}; ctx->RSSetViewports(1, &vp);
  ID3D11ShaderResourceView* s = srv.Get(); ID3D11SamplerState* sm = smp.Get();
  ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ctx->VSSetShader(vs.Get(), nullptr, 0); ctx->PSSetShader(ps.Get(), nullptr, 0);
  ctx->PSSetShaderResources(0, 1, &s); ctx->PSSetSamplers(0, 1, &sm); ctx->Draw(3, 0);
  ctx->CopyResource(rb.Get(), rt.Get());
  D3D11_MAPPED_SUBRESOURCE mp;
  if (FAILED(ctx->Map(rb.Get(), 0, D3D11_MAP_READ, 0, &mp))) { r.Set("ok", false); r.Set("why", "map"); return r; }
  const uint8_t* p = (const uint8_t*)mp.pData + (H / 2) * mp.RowPitch + (W / 2) * 4; // BGRA
  int B = p[0], Gc = p[1], R = p[2];
  ctx->Unmap(rb.Get(), 0);
  r.Set("ok", R == 0xF0 && Gc == 0x80 && B == 0x20); r.Set("pixel", std::to_string(R) + "," + std::to_string(Gc) + "," + std::to_string(B));
  // окно и swapchain на этом устройстве (как у настоящего выхода)
  regClass();
  HWND hw = CreateWindowExW(WS_EX_TOOLWINDOW, kCls, L"msout-test", WS_POPUP, 0, 0, 64, 64, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
  bool scOk = false;
  if (hw) {
    ComPtr<IDXGIDevice> dd; ComPtr<IDXGIAdapter> ad; ComPtr<IDXGIFactory2> f;
    dev.As(&dd); dd->GetAdapter(&ad); ad->GetParent(IID_PPV_ARGS(&f));
    DXGI_SWAP_CHAIN_DESC1 sdc = {}; sdc.Width = 64; sdc.Height = 64; sdc.Format = DXGI_FORMAT_B8G8R8A8_UNORM; sdc.SampleDesc.Count = 1;
    sdc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sdc.BufferCount = 2; sdc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    ComPtr<IDXGISwapChain1> sc;
    scOk = f && SUCCEEDED(f->CreateSwapChainForHwnd(dev.Get(), hw, &sdc, nullptr, nullptr, &sc)) && SUCCEEDED(sc->Present(0, 0));
    sc.Reset(); DestroyWindow(hw);
  }
  r.Set("swapchain", scOk);
  return r;
}

// ── композиция слоёв на видеокарте (core/d3dcomp.hpp). Пока кадры приходят из программы, дальше — прямо из распаковщика.
struct CompState {
  std::mutex m;
  ComPtr<ID3D11Device> dev;
  ComPtr<ID3D11DeviceContext> ctx;
  std::unique_ptr<ms::Comp> c;
  std::unique_ptr<ms::FxRun> fx;
  std::map<int, ms::CompLayer> layers;
  std::string adapter;
  bool warp = false;
} CS;
std::unique_ptr<ms::ScreenRun> CSCR;  // экраны для проверок (на устройстве CS)

std::string narrow(const std::wstring& w) { std::string a; for (wchar_t c : w) a += c < 128 ? (char)c : '?'; return a; }

Napi::Value CompOpen(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  bool warp = info.Length() > 0 && info[0].IsObject() && info[0].As<Napi::Object>().Get("warp").ToBoolean().Value();
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  CSCR.reset(); CS.fx.reset(); CS.c.reset(); CS.layers.clear(); CS.dev.Reset(); CS.ctx.Reset();
  if (!warp && G.dev) { CS.dev = G.dev; CS.ctx = G.ctx; CS.adapter = narrow(G.adapter); }
  else if (!warp && makeDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, CS.dev, CS.ctx)) { protect(CS.ctx.Get()); CS.adapter = "видеокарта по умолчанию"; }
  else if (makeDevice(nullptr, D3D_DRIVER_TYPE_WARP, CS.dev, CS.ctx)) { protect(CS.ctx.Get()); CS.adapter = "WARP (программный)"; warp = true; }
  Napi::Object r = Napi::Object::New(env);
  if (!CS.dev) { r.Set("ok", false); r.Set("err", "D3D11"); return r; }
  CS.warp = warp;
  CS.c = std::make_unique<ms::Comp>();
  bool ok = CS.c->init(CS.dev.Get(), CS.ctx.Get());
  r.Set("ok", ok); r.Set("err", CS.c->err); r.Set("adapter", CS.adapter); r.Set("warp", warp);
  if (!ok) CS.c.reset();
  return r;
}

/** Цепочка эффектов из программы ([{k,id,P,C0,C1,KC,st,notch,diff,effOnly,tl,gw,on,n,sim}]) → FxItem. */
/** Строка анимации из программы: [набор, ключ, режим, от, до, направление, один раз, T0, длительность, доли, точки огибающей, источник огибающей]. */
bool parseAnim(const Napi::Value& v, double jsOff, ms::ParAnim& p) {
  if (!v.IsArray()) return false; auto r = v.As<Napi::Array>(); if (r.Length() < 10) return false;
  auto d = [&](uint32_t k) { Napi::Value z = r.Get(k); return z.IsNumber() ? z.ToNumber().DoubleValue() : 0.0; };
  p.set = int(d(0)); p.key = int(d(1)); p.mode = int(d(2)); p.lo = d(3); p.hi = d(4); p.dir = int(d(5)); p.once = int(d(6));
  p.T0 = p.mode == 5 ? d(7) : d(7) / 1000.0 + jsOff; p.dur = d(8); p.beats = d(9);
  if (r.Length() > 10 && r.Get(10u).IsArray()) { auto e = r.Get(10u).As<Napi::Array>(); for (uint32_t k = 0; k < e.Length(); k++) p.env.push_back(e.Get(k).ToNumber().FloatValue()); }
  if (r.Length() > 11) p.esrc = int(d(11));
  return true;
}
std::vector<ms::FxItem> fxList(const Napi::Value& v, double jsOff = 0) {
  std::vector<ms::FxItem> out;
  if (!v.IsArray()) return out;
  auto A = v.As<Napi::Array>();
  for (uint32_t i = 0; i < A.Length(); i++) {
    if (!A.Get(i).IsObject()) continue;
    Napi::Object x = A.Get(i).As<Napi::Object>();
    ms::FxItem e;
    auto str = [&](const char* k) { Napi::Value z = x.Get(k); return z.IsString() ? z.ToString().Utf8Value() : std::string(); };
    auto num = [&](const char* k, float d) { Napi::Value z = x.Get(k); return z.IsNumber() ? z.ToNumber().FloatValue() : d; };
    auto bl = [&](const char* k) { return x.Get(k).ToBoolean().Value(); };
    auto arr = [&](const char* k, float* dst, int n) { Napi::Value z = x.Get(k); if (!z.IsArray()) return; auto a = z.As<Napi::Array>(); for (uint32_t j = 0; j < (uint32_t)n && j < a.Length(); j++) dst[j] = a.Get(j).ToNumber().FloatValue(); };
    e.k = str("k"); e.id = str("id"); e.st = str("st");
    arr("P", e.P, 8); arr("C0", e.C0, 4); arr("C1", e.C1, 4);
    e.KC = num("KC", 1); e.tl = num("tl", 0); e.gw = num("gw", 0); e.n = int(num("n", 1));
    e.notch = bl("notch"); e.diff = bl("diff"); e.effOnly = bl("effOnly"); e.on = bl("on"); e.sim = bl("sim");
    if (parseAnim(x.Get("an"), jsOff, e.an) && x.Get("tab").IsArray()) { auto T = x.Get("tab").As<Napi::Array>(); if (T.Length() >= 17 * 16) { e.tab.resize(17 * 16); for (uint32_t j = 0; j < 17 * 16; j++) e.tab[j] = T.Get(j).ToNumber().FloatValue(); e.hasA = true; } }
    out.push_back(e);
  }
  return out;
}

/** Экран из программы (scrDesc в index.html) → ScrDesc. */
ms::ScrDesc scrDesc(const Napi::Object& x) {
  ms::ScrDesc d;
  auto num = [](const Napi::Object& o, const char* k, float def) { Napi::Value z = o.Get(k); return z.IsNumber() ? z.ToNumber().FloatValue() : def; };
  auto arr = [](const Napi::Value& z, float* dst, int n) { if (!z.IsArray()) return false; auto a = z.As<Napi::Array>(); for (uint32_t j = 0; j < (uint32_t)n && j < a.Length(); j++) dst[j] = a.Get(j).ToNumber().FloatValue(); return true; };
  if (x.Get("keys").IsArray()) { auto a = x.Get("keys").As<Napi::Array>(); for (uint32_t j = 0; j < a.Length(); j++) d.keys.push_back(a.Get(j).ToString().Utf8Value()); }
  d.w = int(num(x, "w", 0)); d.h = int(num(x, "h", 0)); d.op = num(x, "op", 1); d.on = !x.Has("on") || x.Get("on").ToBoolean().Value();
  if (x.Get("slices").IsArray()) { auto a = x.Get("slices").As<Napi::Array>(); for (uint32_t j = 0; j < a.Length(); j++) { if (!a.Get(j).IsObject()) continue; Napi::Object l = a.Get(j).As<Napi::Object>(); ms::ScrSlice s;
    arr(l.Get("in"), s.in, 5); arr(l.Get("out"), s.out, 5);
    if (l.Get("pts").IsArray()) { s.pts.resize(8); arr(l.Get("pts"), s.pts.data(), 8); }
    s.flip = int(num(l, "flip", 0)); s.soft = arr(l.Get("soft"), s.sf, 5); s.bbg = l.Get("bbg").ToBoolean().Value(); s.fast = l.Get("fast").ToBoolean().Value(); if (l.Get("src").IsNumber()) s.src = l.Get("src").ToNumber().Int32Value();
    s.br = num(l, "br", 0); s.ct = num(l, "ct", 0); arr(l.Get("rgb"), s.rgb, 3);
    d.slices.push_back(s); } }
  if (x.Get("masks").IsArray()) { auto a = x.Get("masks").As<Napi::Array>(); for (uint32_t j = 0; j < a.Length(); j++) { if (!a.Get(j).IsObject()) continue; Napi::Object m = a.Get(j).As<Napi::Object>(); ms::ScrMask k;
    k.keep = m.Get("keep").ToBoolean().Value(); k.shape = int(num(m, "shape", 0)); arr(m.Get("c"), k.c, 5); d.masks.push_back(k); } }
  return d;
}

bool bytesOf(const Napi::Object& o, const char* k, std::vector<uint8_t>& v) {
  Napi::Value x = o.Get(k);
  if (!x.IsTypedArray()) return false;
  auto a = x.As<Napi::Uint8Array>();
  v.assign(a.Data(), a.Data() + a.ByteLength());
  return true;
}

// frame(id, кадр как у распаковщика {fmt,data,chroma?,alpha?,tw,th,cw?,ch?,premult}, vw, vh)
Napi::Value CompFrame(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c || info.Length() < 4 || !info[1].IsObject()) return Napi::Boolean::New(env, false);
  Napi::Object o = info[1].As<Napi::Object>();
  ms::Tex t;
  t.fmt = o.Get("fmt").ToString().Utf8Value();
  bytesOf(o, "data", t.data); bytesOf(o, "chroma", t.chroma); bytesOf(o, "alpha", t.alpha);
  t.tw = o.Get("tw").ToNumber().Int32Value(); t.th = o.Get("th").ToNumber().Int32Value();
  if (o.Has("cw")) { t.cw = o.Get("cw").ToNumber().Int32Value(); t.ch = o.Get("ch").ToNumber().Int32Value(); }
  t.premult = o.Get("premult").ToBoolean().Value();
  bool ok = CS.c->frame(CS.layers[info[0].ToNumber().Int32Value()], t, info[2].ToNumber().Int32Value(), info[3].ToNumber().Int32Value());
  return Napi::Boolean::New(env, ok);
}

Napi::Value CompBegin(const Napi::CallbackInfo& info) {
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  bool ok = CS.c && info.Length() >= 2 && CS.c->begin(info[0].ToNumber().Int32Value(), info[1].ToNumber().Int32Value());
  return Napi::Boolean::New(info.Env(), ok);
}

// layer(id, inv[a,b,c,d,e,f], q[x,y,w,h], прозрачность, режим 0..5)
Napi::Value CompLayerDraw(const Napi::CallbackInfo& info) {
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c || info.Length() < 5 || !info[1].IsArray() || !info[2].IsArray()) return info.Env().Undefined();
  auto it = CS.layers.find(info[0].ToNumber().Int32Value());
  if (it == CS.layers.end()) return info.Env().Undefined();
  float inv[6], q[4];
  auto A = info[1].As<Napi::Array>(), Q = info[2].As<Napi::Array>();
  for (uint32_t i = 0; i < 6; i++) inv[i] = A.Get(i).ToNumber().FloatValue();
  for (uint32_t i = 0; i < 4; i++) q[i] = Q.Get(i).ToNumber().FloatValue();
  CS.c->layer(it->second, inv, q, info[3].ToNumber().FloatValue(), info[4].ToNumber().Int32Value());
  return info.Env().Undefined();
}

// fx.run(RGBA8 сверху вниз, w, h, цепочка, t, удары) → RGBA8 — для проверок эффектов против WebGL программы
Napi::Value FxRunJs(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c || info.Length() < 6 || !info[0].IsTypedArray()) return env.Null();
  if (!CS.fx) { CS.fx = std::make_unique<ms::FxRun>(); if (!CS.fx->init(CS.dev.Get(), CS.ctx.Get())) { std::string e = CS.fx->err; CS.fx.reset(); return Napi::String::New(env, e); } }
  auto a = info[0].As<Napi::Uint8Array>();
  const int w = info[1].ToNumber().Int32Value(), h = info[2].ToNumber().Int32Value();
  if ((int64_t)a.ByteLength() < (int64_t)w * h * 4) return env.Null();
  D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  D3D11_SUBRESOURCE_DATA sd = {a.Data(), UINT(w * 4), 0};
  ComPtr<ID3D11Texture2D> t; ComPtr<ID3D11ShaderResourceView> srv;
  if (FAILED(CS.dev->CreateTexture2D(&d, &sd, &t)) || FAILED(CS.dev->CreateShaderResourceView(t.Get(), nullptr, &srv))) return env.Null();
  ID3D11ShaderResourceView* r = CS.fx->run(srv.Get(), w, h, fxList(info[3]), info[4].ToNumber().DoubleValue(), info[5].ToNumber().DoubleValue(), info.Length() > 6 && info[6].ToBoolean().Value());
  if (!r) return env.Null();
  ComPtr<ID3D11Resource> res; r->GetResource(&res);
  ComPtr<ID3D11Texture2D> rt; res.As(&rt);
  std::vector<uint8_t> px;
  if (!CS.c->readback(rt.Get(), px)) return env.Null();
  auto ab = Napi::ArrayBuffer::New(env, px.size());
  memcpy(ab.Data(), px.data(), px.size());
  return Napi::Uint8Array::New(env, px.size(), ab, 0);
}
// fx.gen(имя, P[8], C0[4], C1[4], t, w, h) → RGBA8 (цвет умножен на альфу) — проверка генераторов против canvas программы
Napi::Value FxGenJs(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c || info.Length() < 7) return env.Null();
  if (!CS.fx) { CS.fx = std::make_unique<ms::FxRun>(); if (!CS.fx->init(CS.dev.Get(), CS.ctx.Get())) { CS.fx.reset(); return env.Null(); } }
  float P[8] = {0}, C0[4] = {0}, C1[4] = {0};
  auto arr = [&](int i, float* d, int n) { if (!info[i].IsArray()) return; auto a = info[i].As<Napi::Array>(); for (uint32_t j = 0; j < (uint32_t)n && j < a.Length(); j++) d[j] = a.Get(j).ToNumber().FloatValue(); };
  arr(1, P, 8); arr(2, C0, 4); arr(3, C1, 4);
  ID3D11ShaderResourceView* r = CS.fx->gen(info[0].ToString().Utf8Value(), P, C0, C1, info[4].ToNumber().DoubleValue(), info[5].ToNumber().Int32Value(), info[6].ToNumber().Int32Value());
  if (!r) return env.Null();
  ComPtr<ID3D11Resource> res; r->GetResource(&res); ComPtr<ID3D11Texture2D> rt; res.As(&rt);
  std::vector<uint8_t> px;
  if (!CS.c->readback(rt.Get(), px)) return env.Null();
  auto ab = Napi::ArrayBuffer::New(env, px.size()); memcpy(ab.Data(), px.data(), px.size());
  return Napi::Uint8Array::New(env, px.size(), ab, 0);
}
// scr.render(кадр RGBA8 (цвет умножен на альфу), W, H, экран) → RGBA8 экрана — проверка против renderScreen программы
Napi::Value ScrRenderJs(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c || info.Length() < 4 || !info[0].IsTypedArray() || !info[3].IsObject()) return env.Null();
  if (!CSCR) { CSCR = std::make_unique<ms::ScreenRun>(); if (!CSCR->init(CS.dev.Get(), CS.ctx.Get())) { std::string e = CSCR->err; CSCR.reset(); return Napi::String::New(env, e); } }
  auto a = info[0].As<Napi::Uint8Array>();
  const int w = info[1].ToNumber().Int32Value(), h = info[2].ToNumber().Int32Value();
  D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  D3D11_SUBRESOURCE_DATA sd = {a.Data(), UINT(w * 4), 0};
  ComPtr<ID3D11Texture2D> t; ComPtr<ID3D11ShaderResourceView> srv;
  if (FAILED(CS.dev->CreateTexture2D(&d, &sd, &t)) || FAILED(CS.dev->CreateShaderResourceView(t.Get(), nullptr, &srv))) return env.Null();
  ID3D11Texture2D* r = CSCR->render(scrDesc(info[3].As<Napi::Object>()), srv.Get(), w, h, 0);
  std::vector<uint8_t> px;
  if (!r || !CS.c->readback(r, px)) return env.Null();
  auto ab = Napi::ArrayBuffer::New(env, px.size()); memcpy(ab.Data(), px.data(), px.size());
  return Napi::Uint8Array::New(env, px.size(), ab, 0);
}
// fx.compileAll() → {failed, bad[]}: все шейдеры эффектов компилятором Direct3D
Napi::Value FxCompileAll(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  Napi::Object r = Napi::Object::New(env);
  if (!CS.c) return r;
  if (!CS.fx) { CS.fx = std::make_unique<ms::FxRun>(); if (!CS.fx->init(CS.dev.Get(), CS.ctx.Get())) { r.Set("err", CS.fx->err); CS.fx.reset(); return r; } }
  r.Set("failed", CS.fx->compileAll());
  Napi::Array b = Napi::Array::New(env); for (size_t i = 0; i < CS.fx->bad.size(); i++) b.Set(uint32_t(i), CS.fx->bad[i]);
  r.Set("bad", b);
  return r;
}

// groupBegin() / groupEnd(прозрачность, режим) / maskBegin() / maskEnd(вид 1..3) — для проверок, как в движке
Napi::Value CompGB(const Napi::CallbackInfo& info) { std::lock_guard<std::recursive_mutex> cx(CTX); std::lock_guard<std::mutex> l(CS.m); if (CS.c) CS.c->groupBegin(); return info.Env().Undefined(); }
Napi::Value CompGE(const Napi::CallbackInfo& info) { std::lock_guard<std::recursive_mutex> cx(CTX); std::lock_guard<std::mutex> l(CS.m); if (CS.c) CS.c->groupEnd(info.Length() > 0 ? info[0].ToNumber().FloatValue() : 1.f, info.Length() > 1 ? info[1].ToNumber().Int32Value() : 0); return info.Env().Undefined(); }
Napi::Value CompMB(const Napi::CallbackInfo& info) { std::lock_guard<std::recursive_mutex> cx(CTX); std::lock_guard<std::mutex> l(CS.m); if (CS.c) CS.c->maskBegin(); return info.Env().Undefined(); }
Napi::Value CompME(const Napi::CallbackInfo& info) { std::lock_guard<std::recursive_mutex> cx(CTX); std::lock_guard<std::mutex> l(CS.m); if (CS.c) CS.c->maskEnd(info.Length() > 0 ? info[0].ToNumber().Int32Value() : 1); return info.Env().Undefined(); }

Napi::Value pixels(Napi::Env env, ID3D11Texture2D* t) {
  std::vector<uint8_t> px;
  if (!t || !CS.c->readback(t, px)) return env.Null();
  auto ab = Napi::ArrayBuffer::New(env, px.size());
  memcpy(ab.Data(), px.data(), px.size());
  return Napi::Uint8Array::New(env, px.size(), ab, 0);
}

// end(затемнение, нужны_точки) → точки RGBA8 сверху вниз (для проверок и снимков) или true
Napi::Value CompEnd(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c) return env.Null();
  CS.c->end(info.Length() > 0 ? info[0].ToNumber().FloatValue() : 0.f);
  if (info.Length() > 1 && info[1].ToBoolean().Value()) return pixels(env, CS.c->out());
  CS.ctx->Flush();
  return Napi::Boolean::New(env, true);
}

Napi::Value CompLayerPixels(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  std::lock_guard<std::recursive_mutex> cx(CTX);
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c) return env.Null();
  auto it = CS.layers.find(info[0].ToNumber().Int32Value());
  return it == CS.layers.end() ? env.Null() : pixels(env, it->second.color.t.Get());
}

Napi::Value CompClose(const Napi::CallbackInfo& info) {
  std::lock_guard<std::mutex> l(CS.m);
  if (info.Length() > 0 && info[0].IsNumber()) CS.layers.erase(info[0].ToNumber().Int32Value());
  else { CS.layers.clear(); CSCR.reset(); CS.fx.reset(); CS.c.reset(); CS.ctx.Reset(); CS.dev.Reset(); }
  return info.Env().Undefined();
}

// ── движок: часы, слои, распаковка (core/engine_core.hpp) → композиция на видеокарте → сразу на выходы. Без JS на пути кадра.
/** Порядок рисования сцены: слои и метки групп и масок (как composeLayers в программе). */
struct EngOp { int k = 0; int id = 0; float a = 1; int bm = 0; int m = 0; };  // k: 0 слой, 1 группа+, 2 группа−, 3 маска+, 4 маска−
/** Готовые точки для слоя: картинка с диска (загружена в своём потоке) или генератор с текстом (прислала программа). */
struct EngPend { std::vector<uint8_t> px; int w = 0, h = 0; uint64_t ver = 0; };
struct EngineState {
  ms::ndi::Send ndiOut;  // выход NDI (композиция + звук)
  ms::LineIn ltcIn, fftIn;  // звуковые входы: таймкод LTC, FFT
  ms::Recorder rec; double recAT = -1;  // запись выхода; recAT — до какого момента свели звук сами (нет звуковой карты)
  std::atomic<double> tc0{0}, tcT{0}, tcRun{0};  // таймкод программы: tc0 в момент tcT (часы движка), идёт ли
  ms::AudioMix amix; ms::AudioOut aout; std::mutex ckm;  // звук движка; ckm — доступ к core из звукового потока
  std::string audDev; bool audWant = false;
  std::atomic<int> prvCap{-1};
  std::atomic<int> p2W{0}, p2H{0}, p2Cap{-1}; std::vector<uint8_t> p2Px; int p2OutW = 0, p2OutH = 0; uint64_t p2Seq = 0;  // второй канал превью (монитор слоя, группы, экрана)  // проверки: превью показывает снимок слоя № n вместо композиции
  std::vector<ms::FxItem> cfx;  // эффекты на всю композицию (под om)
  bool ov = false;              // надписи поверх: точки — в pend[-1] (под om)
  std::mutex vm; std::vector<uint8_t> prvPx; std::atomic<int> prvW{0}, prvH{0}, prvEvery{2}; int prvOutW = 0, prvOutH = 0; uint64_t prvSeq = 0;  // уменьшенный кадр для монитора программы
  std::atomic<bool> feed{true};  // экраны ведёт движок; false — кадры даёт программа (старый путь), движок выход не трогает
  ms::ScreenRun scr;
  bool scrOk = false;
  std::vector<ms::ScrDesc> screens;   // под om
  std::mutex pm;
  std::map<int, EngPend> pend;          // ждут загрузки на видеокарту
  std::map<int, uint64_t> shownVer;     // что уже на видеокарте
  std::map<int, std::string> imgPath;   // картинки: какой файл грузится/загружен
  std::atomic<uint64_t> pver{0};
  std::mutex om;
  ms::FxRun fx;
  bool fxOk = false;
  std::atomic<double> bpm{120}, beat0{0}, beatT{0};  // удары: beat0 в момент beatT (часы движка)
  std::vector<EngOp> ops;
  std::mutex m;  // запуск/остановка
  std::unique_ptr<ms::EngineCore> core;
  ms::Comp comp;
  std::map<int, ms::CompLayer> cl;
  std::thread th;
  std::atomic<bool> run{false};
  std::atomic<int> W{1920}, H{1080};
  std::atomic<float> dark{0};
  std::atomic<uint64_t> ticks{0}, overrun{0}, fed{0};
  std::atomic<double> renderMs{0}, tickMs{0};
  std::string adapter;
  // снимок кадра (окно программы, проверки)
  std::mutex sm;
  std::condition_variable scv;
  bool wantSnap = false, haveSnap = false;
  std::vector<uint8_t> snap;
  std::vector<std::pair<int, int>> snapShown;
} ES;

// устройство: если выходы ещё не открыли его кадром программы — создаём сами (по умолчанию видеокарта; warp — программный, для проверок)
bool ensureDevice(bool warp, std::string& err) {
  std::lock_guard<std::mutex> gl(G.m);
  if (G.dev) return true;
  ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx;
  bool ok = false;
  if (!warp && PREF_VEN) {  // ноутбук с двумя видеокартами: та же, что у программы, — иначе её кадры не открыть
    ComPtr<IDXGIFactory1> f;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&f)))) {
      ComPtr<IDXGIAdapter1> ad;
      for (UINT i = 0; !ok && f->EnumAdapters1(i, &ad) != DXGI_ERROR_NOT_FOUND; i++, ad.Reset()) {
        DXGI_ADAPTER_DESC1 ds; ad->GetDesc1(&ds);
        if (ds.VendorId == PREF_VEN && (!PREF_DEV || ds.DeviceId == PREF_DEV)) ok = makeDevice(ad.Get(), D3D_DRIVER_TYPE_UNKNOWN, dev, ctx);
      }
    }
  }
  ok = ok || (!warp && makeDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, dev, ctx)) || makeDevice(nullptr, D3D_DRIVER_TYPE_WARP, dev, ctx);
  if (!ok) { err = "Direct3D 11 не запустился"; return false; }
  if (!buildPipeline(dev.Get(), G.vs, G.ps, G.smp, err)) return false;
  protect(ctx.Get());
  ComPtr<IDXGIDevice> dd; ComPtr<IDXGIAdapter> ad;
  if (SUCCEEDED(dev.As(&dd)) && SUCCEEDED(dd->GetAdapter(&ad))) { DXGI_ADAPTER_DESC ds; ad->GetDesc(&ds); G.adapter = ds.Description; }
  dev.As(&G.dev1); G.dev = dev; G.ctx = ctx;
  return true;
}

/** byKey — окна, у которых свой экран (слайсы, маски); остальные показывают композицию src. */
void feedOutputs(ID3D11Texture2D* compTex, const std::map<std::string, ID3D11Texture2D*>& byKey = {}) {
  std::vector<std::shared_ptr<Out>> outs;
  { std::lock_guard<std::mutex> lk(OM); for (auto& kv : OUTS) outs.push_back(kv.second); }
  for (auto& o : outs) {
    auto bk = byKey.find(o->key);
    ID3D11Texture2D* src = bk != byKey.end() && bk->second ? bk->second : compTex;
    D3D11_TEXTURE2D_DESC d; src->GetDesc(&d);
    std::lock_guard<std::mutex> lk(o->m);
    D3D11_TEXTURE2D_DESC cd = {};
    if (o->tex) o->tex->GetDesc(&cd);
    if (!o->tex || cd.Width != d.Width || cd.Height != d.Height || cd.Format != d.Format) {
      D3D11_TEXTURE2D_DESC nd = {}; nd.Width = d.Width; nd.Height = d.Height; nd.MipLevels = 1; nd.ArraySize = 1; nd.Format = d.Format;
      nd.SampleDesc.Count = 1; nd.Usage = D3D11_USAGE_DEFAULT; nd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
      o->tex.Reset(); o->srv.Reset();
      if (FAILED(G.dev->CreateTexture2D(&nd, nullptr, &o->tex)) || FAILED(G.dev->CreateShaderResourceView(o->tex.Get(), nullptr, &o->srv))) { o->tex.Reset(); o->srv.Reset(); continue; }
    }
    G.ctx->CopyResource(o->tex.Get(), src);
    o->fresh = true;
    o->frames++;
  }
  ES.fed++;
}

/** Эффекты с анимацией параметра: значение по часам движка → строка таблицы (плавно между соседними). */
std::vector<ms::FxItem> fxAt(const std::vector<ms::FxItem>& in, double t, double beat, double tc, double pos) {
  float fftB[4]; { std::lock_guard<std::mutex> fl(ES.fftIn.m); for (int k = 0; k < 4; k++) fftB[k] = ES.fftIn.running() ? ES.fftIn.fft[k] : 0; }
  bool any = false; for (auto& e : in) if (e.hasA) { any = true; break; }
  if (!any) return in;
  std::vector<ms::FxItem> out = in;
  for (auto& e : out) if (e.hasA && e.tab.size() >= 17 * 16) {
    const double pv = ms::animEval(e.an, t, beat, tc, pos, fftB) * 16; const int i0 = std::min(15, std::max(0, int(pv))); const float fr = float(std::min(1.0, pv - i0));
    const float* A = &e.tab[size_t(i0) * 16]; const float* B = A + 16;
    for (int k = 0; k < 8; k++) e.P[k] = A[k] + (B[k] - A[k]) * fr;
    for (int k = 0; k < 4; k++) { e.C0[k] = A[8 + k] + (B[8 + k] - A[8 + k]) * fr; e.C1[k] = A[12 + k] + (B[12 + k] - A[12 + k]) * fr; }
  }
  return out;
}
void engineLoop() {
  timeBeginPeriod(1);
  std::vector<ms::EngineCore::Draw> draws;
  using clk = std::chrono::steady_clock;
  auto next = clk::now();
  while (ES.run) {
    auto t0 = clk::now();
    const double t = ES.core->now();
    ES.core->tick(t, draws);
    ES.core->publishClocks();
    {
      std::lock_guard<std::recursive_mutex> cx(CTX);
      for (auto& d : draws) if (d.up) ES.comp.frame(ES.cl[d.L->cfg.id], *d.up, d.L->vw, d.L->vh);
      for (auto& d : draws) if (d.vf) ES.comp.frameVideo(ES.cl[d.L->cfg.id], d.vf->px.data(), d.vf->w, d.vf->h, d.vf->rgba);
      {  // картинки и генераторы с текстом: новые точки — на видеокарту (без ожидания: что пришло к такту, то и показываем)
        std::lock_guard<std::mutex> pl(ES.pm);
        for (auto& d : draws) {
          const int id = d.L->cfg.id;
          auto it = ES.pend.find(id);
          if (it == ES.pend.end() || ES.shownVer[id] == it->second.ver) continue;
          if (ES.comp.setPixels(ES.cl[id], it->second.w, it->second.h, it->second.px.data())) ES.shownVer[id] = it->second.ver;
          ES.pend.erase(it);
        }
      }
      if (ES.comp.begin(ES.W, ES.H)) {
        std::vector<EngOp> ops;
        { std::lock_guard<std::mutex> ol(ES.om); ops = ES.ops; }
        int capUsed = 0;
        std::map<int, const ms::EngineCore::Draw*> byId;
        for (auto& d : draws) byId[d.L->cfg.id] = &d;
        for (const auto& o : ops) {
          if (o.k == 0) {
            auto it = byId.find(o.id);
            if (it == byId.end()) continue;
            const auto& c = it->second->L->cfg;
            float fa = c.alphaAt(t);  // прозрачность с наплывом — по часам движка
            float invA[6]; const float* inv = c.inv;
            if (c.hasTf || !c.an.empty()) {  // анимация параметров по часам движка (⚙): значения → матрица слоя и прозрачность
              float v[4][10]; for (int g = 0; g < 3; g++) for (int j = 0; j < 10; j++) v[g][j] = c.tf[g][j]; v[3][0] = v[3][1] = 1;
              const double beat = ES.beat0 + (t - ES.beatT) * ES.bpm / 60.0;
              const ms::ELayer& EL = *it->second->L; const double durS = EL.fps > 0 ? EL.count / EL.fps : 0;
              const double tcN = ES.tc0 + (t - ES.tcT) * ES.tcRun;
              float fftB[4]; { std::lock_guard<std::mutex> fl(ES.fftIn.m); for (int k = 0; k < 4; k++) fftB[k] = ES.fftIn.running() ? ES.fftIn.fft[k] : 0; }
              for (const auto& p : c.an) {
                double q = -1; if (durS > 0 && (EL.cfg.kind == 0 || EL.cfg.kind == 4)) { q = EL.posAt(t) / durS; q -= std::floor(q); }
                const double pv = ms::animEval(p, t, beat, tcN, q, fftB);
                if (p.set >= 0 && p.set < 4 && p.key >= 0 && p.key < 10) v[p.set][p.key] = float(p.lo + (p.hi - p.lo) * pv);
              }
              fa *= std::max(0.f, v[3][0]) * std::max(0.f, v[3][1]);
              if (c.hasTf) {  // как layerMat программы: центр кадра, затем композиция, слой, клип; T: сдвиг+привязка, поворот, масштаб, −привязка
                double m[6] = {1, 0, 0, 1, ES.W / 2.0, ES.H / 2.0};
                auto mul = [&](double a, double b, double cc, double d, double e, double f) { const double n0 = m[0] * a + m[2] * b, n1 = m[1] * a + m[3] * b, n2 = m[0] * cc + m[2] * d, n3 = m[1] * cc + m[3] * d, n4 = m[0] * e + m[2] * f + m[4], n5 = m[1] * e + m[3] * f + m[5]; m[0] = n0; m[1] = n1; m[2] = n2; m[3] = n3; m[4] = n4; m[5] = n5; };
                const double D = 3.14159265358979 / 180;
                for (int g = c.tfComp ? 0 : 1; g < 3; g++) { const float* o2 = v[g];
                  mul(1, 0, 0, 1, o2[0] + o2[2], o2[1] + o2[3]);
                  const double r = o2[4] * D; mul(std::cos(r), std::sin(r), -std::sin(r), std::cos(r), 0, 0);
                  mul(double(o2[5]) * o2[6] * std::cos(o2[9] * D), 0, 0, double(o2[5]) * o2[7] * std::cos(o2[8] * D), 0, 0);
                  mul(1, 0, 0, 1, -o2[2], -o2[3]); }
                const double det = m[0] * m[3] - m[1] * m[2];
                if (std::fabs(det) > 1e-12) { invA[0] = float(m[3] / det); invA[1] = float(-m[1] / det); invA[2] = float(-m[2] / det); invA[3] = float(m[0] / det);
                  invA[4] = float((m[2] * m[5] - m[3] * m[4]) / det); invA[5] = float((m[1] * m[4] - m[0] * m[5]) / det); inv = invA; }
                else fa = 0;
              }
            }
            ID3D11ShaderResourceView* gsrc = nullptr;  // генератор шейдером — свой кадр размером с композицию
            if (c.kind == 5) { gsrc = c.cap == -2 ? ES.comp.prevSrv() : ES.comp.capSrv(c.cap); if (!gsrc) continue; }  // маршрутизатор: снимок слоя/ячейки или прошлый кадр
            if (c.kind == 2) {
              if (!ES.fxOk) continue;
              gsrc = ES.fx.gen(c.gen, c.gP, c.gC0, c.gC1, it->second->L->posAt(t), ES.W, ES.H);
              if (!gsrc) continue;
            }
            if (c.fx.empty() || !ES.fxOk) {
              if (c.kind == 3 && c.scrPer > 1) {  // бегущая строка: полоса повторяется по ширине и едет по часам движка
                const double per = c.scrPer, sh = std::fmod(it->second->L->posAt(t) * c.scrSp, per);
                float q[4] = {c.q[0], c.q[1], c.q[2], c.q[3]};
                double x = c.q[0] - per + (sh < 0 ? sh + per : sh);  // c.q[0] — левый край кадра
                for (int k = 0; k < 64 && x < ES.W / 2.0 + per; k++, x += per) { q[0] = float(x); ES.comp.layer(ES.cl[o.id], inv, q, fa, c.bm); }
                continue;
              }
              if (gsrc) ES.comp.layerSrv(gsrc, inv, c.q, fa, c.bm); else ES.comp.layer(ES.cl[o.id], inv, c.q, fa, c.bm);
              continue;
            }
            // эффекты: источник — в кадр композиции на своё место, цепочка, результат — с матрицей слоя на весь кадр
            const float r[4] = {c.q[0] + ES.W / 2.f, c.q[1] + ES.H / 2.f, c.q[2], c.q[3]};
            ID3D11ShaderResourceView* in = gsrc ? ES.comp.place(gsrc, r) : ES.comp.place(ES.cl[o.id], r);
            const double beats = ES.beat0 + (t - ES.beatT) * ES.bpm / 60.0;
            double qf0 = -1; { const ms::ELayer& EL2 = *it->second->L; const double dS = EL2.fps > 0 ? EL2.count / EL2.fps : 0; if (dS > 0 && (c.kind == 0 || c.kind == 4)) { qf0 = EL2.posAt(t) / dS; qf0 -= std::floor(qf0); } }
            ID3D11ShaderResourceView* res = in ? ES.fx.run(in, ES.W, ES.H, fxAt(c.fx, t, beats, ES.tc0 + (t - ES.tcT) * ES.tcRun, qf0), t, beats, true) : nullptr;
            const float qf[4] = {-ES.W / 2.f, -ES.H / 2.f, float(ES.W), float(ES.H)};
            if (res) ES.comp.layerSrv(res, inv, qf, fa, c.bm);
          }
          else if (o.k == 1) ES.comp.groupBegin();
          else if (o.k == 2) ES.comp.groupEnd(o.a, o.bm);
          else if (o.k == 3) ES.comp.maskBegin();
          else if (o.k == 4) ES.comp.maskEnd(o.m);
          else if (o.k == 5) ES.comp.capBegin();
          else if (o.k == 6) { ES.comp.capEnd(o.m); if (o.m >= 0 && o.m < 64) capUsed = std::max(capUsed, o.m + 1); }
        }
        {  // эффекты на всю композицию: после всех слоёв, до затемнения
          std::vector<ms::FxItem> cfx; bool ov;
          { std::lock_guard<std::mutex> ol(ES.om); cfx = ES.cfx; ov = ES.ov; }
          if (!cfx.empty() && ES.fxOk) {
            const double beats = ES.beat0 + (t - ES.beatT) * ES.bpm / 60.0;
            ID3D11ShaderResourceView* res = ES.fx.run(ES.comp.base(), ES.W, ES.H, fxAt(cfx, t, beats, ES.tc0 + (t - ES.tcT) * ES.tcRun, -1), t, beats, true);
            if (res) ES.comp.replaceBase(res);
          }
          ID3D11ShaderResourceView* ovs = nullptr;
          if (ov) {
            { std::lock_guard<std::mutex> pl(ES.pm);
              auto it = ES.pend.find(-1);
              if (it != ES.pend.end()) { if (ES.comp.setPixels(ES.cl[-1], it->second.w, it->second.h, it->second.px.data())) ES.shownVer[-1] = it->second.ver; ES.pend.erase(it); } }
            auto c = ES.cl.find(-1);
            if (c != ES.cl.end() && c->second.has) ovs = c->second.color.srv.Get();
          }
          ES.comp.end(ES.dark, ovs);
        }
        std::vector<ID3D11ShaderResourceView*> caps(capUsed, nullptr);
        for (int k = 0; k < capUsed; k++) caps[k] = ES.comp.capSrv(k);
        std::map<std::string, ID3D11Texture2D*> byKey;
        if (ES.scrOk) {
          std::vector<ms::ScrDesc> scs;
          { std::lock_guard<std::mutex> ol(ES.om); scs = ES.screens; }
          for (size_t i = 0; i < scs.size(); i++) {
            ID3D11Texture2D* tx = ES.scr.render(scs[i], ES.comp.outSrv(), ES.W, ES.H, i, &caps);
            for (auto& k : scs[i].keys) byKey[k] = tx;
          }
        }
        if (ES.feed) feedOutputs(ES.comp.out(), byKey);
        if (ES.rec.on || ES.ndiOut.on) {  // запись и NDI: один кадр прошлого такта на обоих (чтение без ожидания); звук — если звуковой карты нет, сводим сами
          std::vector<uint8_t> px;
          if (ES.comp.grab(px)) { if (ES.rec.on) ES.rec.frame(px.data(), ES.W, ES.H, t - ES.core->tickSec); if (ES.ndiOut.on) ES.ndiOut.video(px.data(), ES.W, ES.H); }
          if (!ES.aout.running()) { if (ES.recAT < 0) ES.recAT = t; const int n = int((t - ES.recAT) * 48000); if (n > 0) { std::vector<float> ab(size_t(n) * 2); ES.amix.mix(ab.data(), n, 48000, ES.recAT); if (ES.rec.on) ES.rec.audio(ab.data(), n, 48000, ES.recAT); if (ES.ndiOut.on) ES.ndiOut.audio(ab.data(), n, 48000); ES.recAT += n / 48000.0; } }
        } else ES.recAT = -1;
        if (ES.p2W > 0 && ES.ticks % std::max(1, ES.prvEvery.load()) == 0) {  // второй канал: снимок слоя/группы или экран
          const int c2 = ES.p2Cap; ID3D11ShaderResourceView* s2 = c2 >= 0 ? ES.comp.capSrv(c2) : c2 <= -10 ? ES.scr.srvAt(size_t(-10 - c2)) : nullptr;
          std::vector<uint8_t> tmp2; const int pw2 = ES.p2W, ph2 = ES.p2H;
          if (s2 && ES.comp.preview(pw2, ph2, tmp2, s2, 1)) { std::lock_guard<std::mutex> vl(ES.vm); ES.p2Px.swap(tmp2); ES.p2OutW = pw2; ES.p2OutH = ph2; ES.p2Seq++; }
        }
        if (ES.prvW > 0 && ES.ticks % std::max(1, ES.prvEvery.load()) == 0) {  // монитор программы — уменьшенный кадр движка
          static std::vector<uint8_t> tmp;
          const int pw = ES.prvW, ph = ES.prvH;
          if (ES.comp.preview(pw, ph, tmp, ES.prvCap >= 0 ? ES.comp.capSrv(ES.prvCap) : ES.prvCap <= -10 ? ES.scr.srvAt(size_t(-10 - ES.prvCap)) : nullptr)) { std::lock_guard<std::mutex> vl(ES.vm); ES.prvPx.swap(tmp); ES.prvOutW = pw; ES.prvOutH = ph; ES.prvSeq++; }
        }
        std::unique_lock<std::mutex> sl(ES.sm);
        if (ES.wantSnap) {
          ES.comp.readback(ES.comp.out(), ES.snap);
          ES.snapShown.clear();
          for (auto& d : draws) ES.snapShown.push_back({d.L->cfg.id, d.L->shown});
          ES.wantSnap = false; ES.haveSnap = true;
          ES.scv.notify_all();
        }
      }
      G.ctx->Flush();
    }
    // текстуры удалённых слоёв — долой
    if (ES.cl.size() > draws.size()) {
      std::set<int> live = {-1}; for (auto& d : draws) live.insert(d.L->cfg.id);  // -1 — надписи поверх
      ES.core->each([&](ms::ELayer& L) { live.insert(L.cfg.id); });
      std::lock_guard<std::recursive_mutex> cx(CTX);
      for (auto it = ES.cl.begin(); it != ES.cl.end();) it = live.count(it->first) ? std::next(it) : ES.cl.erase(it);
    }
    const double ms = std::chrono::duration<double, std::milli>(clk::now() - t0).count();
    ES.renderMs = ES.renderMs * 0.95 + ms * 0.05;
    ES.ticks++;
    next += std::chrono::duration_cast<clk::duration>(std::chrono::duration<double>(ES.core->tickSec));
    auto nw = clk::now();
    if (next < nw) { ES.overrun++; next = nw; }  // не успели такт — не догоняем пачкой, идём дальше от «сейчас»
    else std::this_thread::sleep_until(next);
  }
  timeEndPeriod(1);
}

void engineStop() {
  if (ES.rec.on) ES.rec.stop();
  if (ES.ndiOut.on) ES.ndiOut.stop();
  ES.run = false;
  if (ES.th.joinable()) ES.th.join();
  { std::lock_guard<std::mutex> l(ES.pm); ES.pend.clear(); ES.shownVer.clear(); ES.imgPath.clear(); }
  std::lock_guard<std::recursive_mutex> cx(CTX);
  ES.cl.clear();
  { std::lock_guard<std::mutex> k(ES.ckm); ES.core.reset(); }
}

// start({w, h, fps, warp, cacheMB}) → {ok, err, adapter}
Napi::Value EngStart(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  Napi::Object o = info.Length() > 0 && info[0].IsObject() ? info[0].As<Napi::Object>() : Napi::Object::New(env);
  auto num = [&](const char* k, double d) { Napi::Value v = o.Get(k); return v.IsNumber() ? v.As<Napi::Number>().DoubleValue() : d; };
  std::lock_guard<std::mutex> l(ES.m);
  engineStop();
  Napi::Object r = Napi::Object::New(env);
  std::string err;
  if (!ensureDevice(o.Get("warp").ToBoolean().Value(), err)) { r.Set("ok", false); r.Set("err", err); return r; }
  {
    std::lock_guard<std::recursive_mutex> cx(CTX);
    if (!ES.comp.device() && !ES.comp.init(G.dev.Get(), G.ctx.Get())) { r.Set("ok", false); r.Set("err", ES.comp.err); return r; }
    if (!ES.fxOk) ES.fxOk = ES.fx.init(G.dev.Get(), G.ctx.Get());
    if (!ES.scrOk) ES.scrOk = ES.scr.init(G.dev.Get(), G.ctx.Get());
  }
  { std::lock_guard<std::mutex> k(ES.ckm); ES.core = std::make_unique<ms::EngineCore>(); }
  ES.core->tickSec = 1.0 / std::max(10.0, std::min(240.0, num("fps", 60)));
  if (o.Get("ffmpeg").IsString()) ES.core->ffmpeg = o.Get("ffmpeg").ToString().Utf8Value();
  ES.core->cacheBytes = size_t(std::max(0.0, num("cacheMB", 512))) << 20;
  ES.W = std::max(16, int(num("w", 1920))); ES.H = std::max(16, int(num("h", 1080)));
  ES.ticks = 0; ES.overrun = 0; ES.fed = 0;
  ES.run = true;
  ES.th = std::thread(engineLoop);
  std::string a; for (wchar_t c : G.adapter) a += c < 128 ? (char)c : '?';
  r.Set("ok", true); r.Set("adapter", a);
  return r;
}

// set({w, h, dark, layers: [{id, path, play, pos?, rate, loop, inv[6], q[4], a, bm}]}) — слои снизу вверх; pos задан — перемотка/запуск
/** Картинка с диска: читается в своём потоке (WIC), цвет сразу умножен на альфу; такт движка её не ждёт. */
void engLoadImage(int id, const std::string& path) {
  { std::lock_guard<std::mutex> l(ES.pm); auto it = ES.imgPath.find(id); if (it != ES.imgPath.end() && it->second == path) return; ES.imgPath[id] = path; }
  std::thread([id, path] {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::wstring wp(MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &wp[0], int(wp.size()));
    ComPtr<IWICImagingFactory> f; ComPtr<IWICBitmapDecoder> dec; ComPtr<IWICBitmapFrameDecode> fr; ComPtr<IWICFormatConverter> cv;
    UINT w = 0, h = 0;
    EngPend p;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) &&
        SUCCEEDED(f->CreateDecoderFromFilename(wp.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) &&
        SUCCEEDED(dec->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&cv)) &&
        SUCCEEDED(cv->Initialize(fr.Get(), GUID_WICPixelFormat32bppPRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(cv->GetSize(&w, &h)) && w > 0 && h > 0 && w <= 16384 && h <= 16384) {
      p.px.resize(size_t(w) * h * 4);
      if (SUCCEEDED(cv->CopyPixels(nullptr, w * 4, UINT(p.px.size()), p.px.data()))) {
        p.w = int(w); p.h = int(h); p.ver = ++ES.pver;
        std::lock_guard<std::mutex> l(ES.pm);
        if (ES.imgPath[id] == path) ES.pend[id] = std::move(p);
      }
    }
    CoUninitialize();
  }).detach();
}

// pix(id, w, h, RGBA без умножения на альфу) — картинка генератора с текстом
Napi::Value EngPix(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  if (info.Length() < 4 || !info[3].IsTypedArray()) return env.Undefined();
  auto a = info[3].As<Napi::TypedArray>();
  const int w = info[1].ToNumber().Int32Value(), h = info[2].ToNumber().Int32Value();
  if (w <= 0 || h <= 0 || (int64_t)a.ByteLength() < (int64_t)w * h * 4) return env.Undefined();
  const uint8_t* src = (const uint8_t*)a.ArrayBuffer().Data() + a.ByteOffset();
  EngPend p; p.w = w; p.h = h; p.px.resize(size_t(w) * h * 4);
  for (size_t i = 0; i < p.px.size(); i += 4) { const unsigned al = src[i + 3]; p.px[i] = uint8_t((src[i] * al + 127) / 255); p.px[i + 1] = uint8_t((src[i + 1] * al + 127) / 255); p.px[i + 2] = uint8_t((src[i + 2] * al + 127) / 255); p.px[i + 3] = uint8_t(al); }
  p.ver = ++ES.pver;
  std::lock_guard<std::mutex> l(ES.pm);
  ES.pend[info[0].ToNumber().Int32Value()] = std::move(p);
  return env.Undefined();
}

Napi::Value EngSet(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  if (!ES.core || info.Length() < 1 || !info[0].IsObject()) return env.Null();
  Napi::Object o = info[0].As<Napi::Object>();
  if (o.Get("w").IsNumber()) ES.W = std::max(16, o.Get("w").ToNumber().Int32Value());
  if (o.Get("h").IsNumber()) ES.H = std::max(16, o.Get("h").ToNumber().Int32Value());
  if (o.Get("dark").IsNumber()) ES.dark = o.Get("dark").ToNumber().FloatValue();
  // часы программы (performance.now, мс) → часы движка: сдвиг на момент этого сообщения
  const double jsOff = o.Get("jsT").IsNumber() ? ES.core->now() - o.Get("jsT").ToNumber().DoubleValue() / 1000.0 : 0;
  if (o.Get("tc").IsArray()) { auto T = o.Get("tc").As<Napi::Array>(); if (T.Length() >= 3) { ES.tc0 = T.Get(0u).ToNumber().DoubleValue(); ES.tcT = T.Get(1u).ToNumber().DoubleValue() / 1000.0 + jsOff; ES.tcRun = T.Get(2u).ToNumber().DoubleValue(); } }
  if (o.Get("bpm").IsNumber() && o.Get("beat").IsNumber()) { ES.bpm = o.Get("bpm").ToNumber().DoubleValue(); ES.beat0 = o.Get("beat").ToNumber().DoubleValue(); ES.beatT = ES.core->now(); }
  std::vector<ms::LayerCfg> list;
  std::vector<EngOp> ops;
  std::vector<ms::AudioMix::In> auds;
  bool keepPrev = false;
  if (o.Get("layers").IsArray()) {
    auto A = o.Get("layers").As<Napi::Array>();
    for (uint32_t i = 0; i < A.Length(); i++) {
      if (!A.Get(i).IsObject()) continue;
      Napi::Object x = A.Get(i).As<Napi::Object>();
      if (x.Get("op").IsString()) {  // метка группы или маски
        const std::string k = x.Get("op").ToString().Utf8Value();
        EngOp e;
        e.k = k == "gb" ? 1 : k == "ge" ? 2 : k == "mb" ? 3 : k == "me" ? 4 : k == "cb" ? 5 : k == "ce" ? 6 : k == "d" ? 0 : -1;  // cb/ce — снимок слоя для слайса, d — слой ещё раз (в снимок)
        if (e.k < 0) continue;
        if (e.k == 0) { e.id = x.Get("id").ToNumber().Int32Value(); ops.push_back(e); continue; }
        if (e.k == 6) e.m = x.Get("cap").ToNumber().Int32Value();
        if (x.Get("a").IsNumber()) e.a = x.Get("a").ToNumber().FloatValue();
        if (x.Get("bm").IsNumber()) e.bm = x.Get("bm").ToNumber().Int32Value();
        if (x.Get("m").IsNumber()) e.m = x.Get("m").ToNumber().Int32Value();
        ops.push_back(e);
        continue;
      }
      ms::LayerCfg c;
      c.id = x.Get("id").ToNumber().Int32Value();
      c.path = x.Get("path").ToString().Utf8Value();
      c.play = !x.Has("play") || x.Get("play").ToBoolean().Value();
      if (x.Get("pos").IsNumber()) { c.setPos = true; c.pos = x.Get("pos").ToNumber().DoubleValue(); }
      if (x.Get("rate").IsNumber()) c.rate = x.Get("rate").ToNumber().DoubleValue();
      if (x.Get("loop").IsNumber()) c.loop = x.Get("loop").ToNumber().Int32Value();
      if (x.Get("inv").IsArray()) { auto v = x.Get("inv").As<Napi::Array>(); for (uint32_t k = 0; k < 6 && k < v.Length(); k++) c.inv[k] = v.Get(k).ToNumber().FloatValue(); }
      if (x.Get("q").IsArray()) { auto v = x.Get("q").As<Napi::Array>(); for (uint32_t k = 0; k < 4 && k < v.Length(); k++) c.q[k] = v.Get(k).ToNumber().FloatValue(); }
      if (x.Get("a").IsNumber()) c.alpha = x.Get("a").ToNumber().FloatValue();
      if (x.Get("bm").IsNumber()) c.bm = x.Get("bm").ToNumber().Int32Value();
      c.fx = fxList(x.Get("fx"), jsOff);
      if (x.Get("au").IsArray()) { auto A3 = x.Get("au").As<Napi::Array>(); if (A3.Length() >= 2 && A3.Get(0u).IsString()) { ms::AudioMix::In ai; ai.id = c.id; ai.path = A3.Get(0u).ToString().Utf8Value(); ai.vol = A3.Get(1u).ToNumber().FloatValue(); auds.push_back(ai); } }
      if (x.Get("tf").IsArray()) { auto T = x.Get("tf").As<Napi::Array>(); c.hasTf = T.Length() >= 3;
        for (uint32_t g = 0; g < 3 && g < T.Length(); g++) { Napi::Value z = T.Get(g); if (!z.IsArray()) { if (g == 0) c.tfComp = false; continue; } if (g == 0) c.tfComp = true; auto a = z.As<Napi::Array>(); for (uint32_t j = 0; j < 10 && j < a.Length(); j++) c.tf[g][j] = a.Get(j).ToNumber().FloatValue(); } }
      if (x.Get("an").IsArray()) { auto A2 = x.Get("an").As<Napi::Array>(); for (uint32_t j = 0; j < A2.Length(); j++) { ms::ParAnim p; if (parseAnim(A2.Get(j), jsOff, p)) c.an.push_back(p); } }
      if (x.Get("fade").IsArray()) { auto f = x.Get("fade").As<Napi::Array>(); if (f.Length() >= 3) { c.fadeDir = f.Get(0u).ToNumber().Int32Value(); c.fadeT0 = f.Get(1u).ToNumber().DoubleValue() / 1000.0 + jsOff; c.fadeDur = f.Get(2u).ToNumber().DoubleValue() / 1000.0; } }
      if (x.Get("kind").IsNumber()) c.kind = x.Get("kind").ToNumber().Int32Value();
      if (x.Get("cap").IsNumber()) { c.cap = x.Get("cap").ToNumber().Int32Value(); if (c.cap == -2) keepPrev = true; }
      if (x.Get("gen").IsString()) c.gen = x.Get("gen").ToString().Utf8Value();
      if (x.Get("sw").IsNumber()) c.sw = x.Get("sw").ToNumber().Int32Value();
      if (x.Get("sh").IsNumber()) c.sh = x.Get("sh").ToNumber().Int32Value();
      if (x.Get("vfps").IsNumber()) c.vfps = x.Get("vfps").ToNumber().DoubleValue();
      if (x.Get("vcount").IsNumber()) c.vcount = x.Get("vcount").ToNumber().Int32Value();
      c.valpha = x.Get("valpha").ToBoolean().Value();
      auto farr = [&](const char* k, float* d, int n) { Napi::Value z = x.Get(k); if (!z.IsArray()) return; auto a = z.As<Napi::Array>(); for (uint32_t j = 0; j < (uint32_t)n && j < a.Length(); j++) d[j] = a.Get(j).ToNumber().FloatValue(); };
      farr("gP", c.gP, 8); farr("gC0", c.gC0, 4); farr("gC1", c.gC1, 4);
      if (x.Has("scroll") && x.Get("scroll").IsArray()) { auto a = x.Get("scroll").As<Napi::Array>(); if (a.Length() >= 2) { c.scrSp = a.Get(0u).ToNumber().FloatValue(); c.scrPer = a.Get(1u).ToNumber().FloatValue(); } }
      if (c.kind == 1) engLoadImage(c.id, c.path);
      if (!auds.empty() && auds.back().id == c.id) { auds.back().fadeDir = c.fadeDir; auds.back().fadeT0 = c.fadeT0; auds.back().fadeDur = c.fadeDur; }  // звук уходит/приходит вместе с наплывом
      list.push_back(c);
      EngOp e; e.id = c.id; ops.push_back(e);
    }
  }
  {  // эффекты композиции и надписи поверх
    std::vector<ms::FxItem> cfx = fxList(o.Get("cfx"), jsOff);
    const bool ov = o.Get("ov").ToBoolean().Value();
    std::lock_guard<std::mutex> ol(ES.om); ES.cfx = std::move(cfx); ES.ov = ov;
  }
  if (o.Get("screens").IsArray()) {
    std::vector<ms::ScrDesc> scs;
    auto A = o.Get("screens").As<Napi::Array>();
    for (uint32_t i = 0; i < A.Length(); i++) {
      if (!A.Get(i).IsObject()) continue;
      scs.push_back(scrDesc(A.Get(i).As<Napi::Object>()));
    }
    std::lock_guard<std::mutex> ol(ES.om); ES.screens = std::move(scs);
  }
  ES.comp.keepPrev = keepPrev;
  std::string r = ES.core->set(list);
  ES.core->publishClocks();
  ES.amix.set(auds);
  { std::lock_guard<std::mutex> ol(ES.om); ES.ops = std::move(ops); }
  return Napi::String::New(env, r);
}

Napi::Value EngStats(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  Napi::Object r = Napi::Object::New(env);
  r.Set("run", ES.run.load());
  r.Set("ticks", double(ES.ticks)); r.Set("overrun", double(ES.overrun)); r.Set("fed", double(ES.fed));
  r.Set("renderMs", ES.renderMs.load());
  if (!ES.core) return r;
  r.Set("now", ES.core->now());
  r.Set("fps", 1.0 / ES.core->tickSec);
  double warm = info.Length() > 0 && info[0].IsNumber() ? info[0].ToNumber().DoubleValue() : 0.4;
  Napi::Array L = Napi::Array::New(env);
  uint32_t n = 0;
  const double t = ES.core->now();
  ES.core->each([&](ms::ELayer& x) {
    Napi::Object o = Napi::Object::New(env);
    o.Set("id", x.cfg.id); o.Set("pos", x.posAt(t)); o.Set("idx", x.indexAt(x.posAt(t))); o.Set("count", x.count); o.Set("fps", x.fps);
    o.Set("late", double(x.late)); o.Set("changes", double(x.changes)); o.Set("decMs", x.decMs.load());
    uint64_t tot = 0, bad = 0;
    { std::lock_guard<std::mutex> l(x.m); o.Set("shown", x.shown); o.Set("err", x.err);
      double first = x.hist.empty() ? 0 : x.hist.front().t;
      for (auto& h : x.hist) if (h.t - first > warm) { tot++; if (h.want != h.shown) bad++; } }
    o.Set("ticks", double(tot)); o.Set("wrong", double(bad));
    if (x.vd) { o.Set("vrestarts", double(x.vd->restarts)); o.Set("vdecoded", double(x.vd->decoded)); }
    if (x.nr) { o.Set("ndiState", x.nr->state.load()); o.Set("ndiType", x.nr->lastType.load()); o.Set("ndiUrl", x.nr->url); o.Set("ndiW", x.nr->w.load()); o.Set("ndiH", x.nr->h.load()); o.Set("ndiFrames", double(x.nr->frames.load())); }
    L.Set(n++, o);
  });
  r.Set("layers", L);
  return r;
}

// snapshot() → {px: RGBA8 сверху вниз, w, h, shown: {id: кадр}} — следующий кадр движка
Napi::Value EngSnapshot(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  if (!ES.run) return env.Null();
  std::unique_lock<std::mutex> sl(ES.sm);
  ES.haveSnap = false; ES.wantSnap = true;
  if (!ES.scv.wait_for(sl, std::chrono::milliseconds(1500), [] { return ES.haveSnap; })) return env.Null();
  Napi::Object r = Napi::Object::New(env);
  auto ab = Napi::ArrayBuffer::New(env, ES.snap.size());
  memcpy(ab.Data(), ES.snap.data(), ES.snap.size());
  r.Set("px", Napi::Uint8Array::New(env, ES.snap.size(), ab, 0));
  r.Set("w", ES.W.load()); r.Set("h", ES.H.load());
  Napi::Object sh = Napi::Object::New(env);
  for (auto& p : ES.snapShown) sh.Set(std::to_string(p.first), p.second);
  r.Set("shown", sh);
  return r;
}

Napi::Value EngStop(const Napi::CallbackInfo& info) {
  std::lock_guard<std::mutex> l(ES.m);
  engineStop();
  return info.Env().Undefined();
}

Napi::Object Init(Napi::Env env, Napi::Object exports) {
  exports.Set("open", Napi::Function::New(env, Open));
  exports.Set("present", Napi::Function::New(env, Present));
  exports.Set("close", Napi::Function::New(env, Close));
  exports.Set("stats", Napi::Function::New(env, Stats));
  exports.Set("info", Napi::Function::New(env, Info));
  exports.Set("selftest", Napi::Function::New(env, SelfTest));
  Napi::Object comp = Napi::Object::New(env);
  comp.Set("open", Napi::Function::New(env, CompOpen));
  comp.Set("frame", Napi::Function::New(env, CompFrame));
  comp.Set("begin", Napi::Function::New(env, CompBegin));
  comp.Set("layer", Napi::Function::New(env, CompLayerDraw));
  comp.Set("end", Napi::Function::New(env, CompEnd));
  comp.Set("groupBegin", Napi::Function::New(env, CompGB));
  comp.Set("groupEnd", Napi::Function::New(env, CompGE));
  comp.Set("maskBegin", Napi::Function::New(env, CompMB));
  comp.Set("maskEnd", Napi::Function::New(env, CompME));
  comp.Set("layerPixels", Napi::Function::New(env, CompLayerPixels));
  comp.Set("close", Napi::Function::New(env, CompClose));
  exports.Set("comp", comp);
  Napi::Object fx = Napi::Object::New(env);
  fx.Set("run", Napi::Function::New(env, FxRunJs));
  fx.Set("compileAll", Napi::Function::New(env, FxCompileAll));
  fx.Set("gen", Napi::Function::New(env, FxGenJs));
  fx.Set("intHash", Napi::Function::New(env, [](const Napi::CallbackInfo& info) {
    std::lock_guard<std::recursive_mutex> cx(CTX); std::lock_guard<std::mutex> l(CS.m);
    if (CS.c && !CS.fx) { CS.fx = std::make_unique<ms::FxRun>(); if (!CS.fx->init(CS.dev.Get(), CS.ctx.Get())) CS.fx.reset(); }
    if (CS.fx) { CS.fx->intHash = info.Length() > 0 && info[0].ToBoolean().Value(); CS.fx->reset(); }
    return info.Env().Undefined(); }));
  exports.Set("fx", fx);
  Napi::Object scr = Napi::Object::New(env);
  scr.Set("render", Napi::Function::New(env, ScrRenderJs));
  exports.Set("scr", scr);
  Napi::Object eng = Napi::Object::New(env);
  eng.Set("start", Napi::Function::New(env, EngStart));
  eng.Set("set", Napi::Function::New(env, EngSet));
  eng.Set("pix", Napi::Function::New(env, EngPix));
  eng.Set("stats", Napi::Function::New(env, EngStats));
  eng.Set("snapshot", Napi::Function::New(env, EngSnapshot));
  eng.Set("stop", Napi::Function::New(env, EngStop));
  // монитор: preview({w,h,every}) включает и отдаёт последний уменьшенный кадр (или null), preview(0) — выключить
  eng.Set("preview", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env();
    if (info.Length() > 0 && info[0].IsObject() && info[0].As<Napi::Object>().Get("slot").IsNumber() && info[0].As<Napi::Object>().Get("slot").ToNumber().Int32Value() == 1) {
      auto o = info[0].As<Napi::Object>();
      const int w = o.Get("w").ToNumber().Int32Value(), h = o.Get("h").ToNumber().Int32Value();
      ES.p2W = std::max(0, std::min(1920, w)) & ~1; ES.p2H = std::max(0, std::min(1080, h)) & ~1; ES.p2Cap = o.Has("cap") ? o.Get("cap").ToNumber().Int32Value() : -1;
      const uint64_t since = o.Has("since") ? (uint64_t)o.Get("since").ToNumber().Int64Value() : 0;
      std::lock_guard<std::mutex> vl(ES.vm);
      if (!ES.run || ES.p2Px.empty() || ES.p2Seq == since || ES.p2W == 0) return env.Null();
      auto ab = Napi::ArrayBuffer::New(env, ES.p2Px.size()); memcpy(ab.Data(), ES.p2Px.data(), ES.p2Px.size());
      Napi::Object r = Napi::Object::New(env); r.Set("px", Napi::Uint8Array::New(env, ES.p2Px.size(), ab, 0)); r.Set("w", ES.p2OutW); r.Set("h", ES.p2OutH); r.Set("seq", (double)ES.p2Seq);
      return r;
    }
    if (info.Length() > 0 && info[0].IsObject()) {
      auto o = info[0].As<Napi::Object>();
      const int w = o.Get("w").ToNumber().Int32Value(), h = o.Get("h").ToNumber().Int32Value();
      ES.prvW = std::max(0, std::min(1920, w)) & ~1; ES.prvH = std::max(0, std::min(1080, h)) & ~1;
      ES.prvCap = o.Has("cap") ? o.Get("cap").ToNumber().Int32Value() : -1;
      if (o.Has("every")) ES.prvEvery = std::max(1, o.Get("every").ToNumber().Int32Value());
      const uint64_t since = o.Has("since") ? (uint64_t)o.Get("since").ToNumber().Int64Value() : 0;
      Napi::Object au = Napi::Object::New(env);  // звук движка: уровни L/R общий и по слоям, полосы FFT
      { float l = 0, rr = 0, f[4]; std::map<int, std::pair<float, float>> lay; ES.amix.levels(l, rr, lay, f);
        au.Set("on", ES.aout.running()); au.Set("l", l); au.Set("r", rr);
        Napi::Object L = Napi::Object::New(env); for (auto& kv : lay) { Napi::Array a = Napi::Array::New(env, 2); a.Set(0u, kv.second.first); a.Set(1u, kv.second.second); L.Set(std::to_string(kv.first), a); } au.Set("L", L);
        Napi::Array fa = Napi::Array::New(env, 4); for (uint32_t k = 0; k < 4; k++) fa.Set(k, f[k]); au.Set("f", fa); }
      Napi::Array wait = Napi::Array::New(env);  // слои-видео, ждущие первый кадр: программа держит их звук
      if (ES.core) { uint32_t n = 0; ES.core->each([&](ms::ELayer& x) { if (x.vd && !x.armed) wait.Set(n++, x.cfg.id); }); }
      std::lock_guard<std::mutex> vl(ES.vm);
      if (!ES.run || ES.prvPx.empty() || ES.prvSeq == since) { Napi::Object r = Napi::Object::New(env); r.Set("wait", wait); r.Set("au", au); return r; }
      auto ab = Napi::ArrayBuffer::New(env, ES.prvPx.size()); memcpy(ab.Data(), ES.prvPx.data(), ES.prvPx.size());
      Napi::Object r = Napi::Object::New(env);
      r.Set("px", Napi::Uint8Array::New(env, ES.prvPx.size(), ab, 0)); r.Set("w", ES.prvOutW); r.Set("h", ES.prvOutH); r.Set("seq", (double)ES.prvSeq); r.Set("wait", wait); r.Set("au", au);
      return r;
    }
    ES.prvW = 0; ES.prvH = 0; return env.Null();
  }));
  // audio({on, dev}) — вывод звука движка (WASAPI); → {ok, err, dev, rate, lat}
  eng.Set("audio", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); Napi::Object r = Napi::Object::New(env);
    if (info.Length() > 0 && info[0].IsObject()) { auto o = info[0].As<Napi::Object>(); const bool on = o.Get("on").ToBoolean().Value(); const std::string dev = o.Get("dev").IsString() ? o.Get("dev").ToString().Utf8Value() : "";
      if (!on) { ES.audWant = false; ES.aout.stop(); }
      else if (!ES.aout.running() || dev != ES.audDev) { ES.audWant = true; ES.audDev = dev; ES.aout.start(dev); } }
    r.Set("ok", ES.aout.running()); r.Set("err", ES.aout.err + (ES.aout.running() ? "" : "") ); r.Set("dev", ES.aout.dev); r.Set("rate", ES.aout.rate.load()); r.Set("lat", ES.aout.latMs.load()); r.Set("files", ES.amix.errors());
    return r; }));
  // record({on, path, codec, ffmpeg}) — запись выхода движка → {ok, path, err, frames, dropped}
  eng.Set("record", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); Napi::Object r = Napi::Object::New(env);
    if (info.Length() > 0 && info[0].IsObject()) { auto o = info[0].As<Napi::Object>();
      if (o.Get("on").ToBoolean().Value()) { const std::string ff = o.Get("ffmpeg").IsString() ? o.Get("ffmpeg").ToString().Utf8Value() : (ES.core ? ES.core->ffmpeg : "");
        const double fps = ES.core ? 1.0 / ES.core->tickSec : 60;
        const bool ok = ES.run && ES.rec.start(ff, o.Get("path").ToString().Utf8Value(), o.Get("codec").IsString() ? o.Get("codec").ToString().Utf8Value() : "h264", ES.W, ES.H, fps);
        r.Set("ok", ok); if (!ok) r.Set("err", ES.run ? ES.rec.err : std::string("движок не запущен")); }
      else if (o.Has("on")) { const std::string p = ES.rec.stop(); r.Set("ok", !p.empty()); r.Set("path", p); r.Set("err", ES.rec.err); } }
    r.Set("rec", ES.rec.on.load()); r.Set("frames", double(ES.rec.frames.load())); r.Set("dropped", double(ES.rec.dropped.load())); if (!r.Has("path")) r.Set("path", ES.rec.path);
    return r; }));
  // lineIn({kind:'ltc'|'fft', on, dev}) — звуковой вход движка; lineState() — последний кадр LTC и полосы FFT
  eng.Set("lineIn", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); Napi::Object r = Napi::Object::New(env); if (info.Length() < 1 || !info[0].IsObject()) return r;
    auto o = info[0].As<Napi::Object>(); const bool ltc = o.Get("kind").ToString().Utf8Value() == "ltc"; ms::LineIn& L = ltc ? ES.ltcIn : ES.fftIn;
    if (o.Get("on").ToBoolean().Value()) { L.wantLtc = ltc; L.wantFft = !ltc; L.start(o.Get("dev").IsString() ? o.Get("dev").ToString().Utf8Value() : ""); } else L.stop();
    r.Set("ok", L.running()); r.Set("err", L.err); r.Set("dev", L.dev); return r; }));
  eng.Set("lineState", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); Napi::Object r = Napi::Object::New(env);
    { std::lock_guard<std::mutex> k(ES.ckm); r.Set("now", ES.core ? ES.core->now() : 0.0); }
    { std::lock_guard<std::mutex> l(ES.ltcIn.m); Napi::Object t = Napi::Object::New(env); t.Set("on", ES.ltcIn.running()); t.Set("v", ES.ltcIn.ltcV); t.Set("fps", ES.ltcIn.ltcFps); t.Set("t", ES.ltcIn.ltcT); t.Set("seq", double(ES.ltcIn.ltcSeq)); t.Set("bad", ES.ltcIn.ltcBad); r.Set("ltc", t); }
    { std::lock_guard<std::mutex> l(ES.fftIn.m); Napi::Array f = Napi::Array::New(env, 4); for (uint32_t k = 0; k < 4; k++) f.Set(k, ES.fftIn.fft[k]); r.Set("fft", f); r.Set("fftOn", ES.fftIn.running()); }
    return r; }));
  eng.Set("inDevices", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); auto d = ms::LineIn::devices(); Napi::Array a = Napi::Array::New(env, d.size());
    for (size_t i = 0; i < d.size(); i++) { Napi::Object o = Napi::Object::New(env); o.Set("id", d[i].first); o.Set("name", d[i].second); a.Set(uint32_t(i), o); } return a; }));
  // ltcTest(samples Float32Array, sr) — проверки: прогнать звук через декодер LTC движка → кадры [v, fps]
  eng.Set("ltcTest", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); auto a = info[0].As<Napi::Float32Array>(); ms::LtcDec d(info[1].ToNumber().DoubleValue()); Napi::Array out = Napi::Array::New(env); uint32_t n = 0;
    d.onFrame = [&](double v, double fps, double) { Napi::Array e = Napi::Array::New(env, 2); e.Set(0u, v); e.Set(1u, fps); out.Set(n++, e); };
    d.feed(a.Data(), int(a.ElementLength()), 0); return out; }));
  // NDI: ndiSources(ждать мс) → имена в сети; ndiOut({on, name}) — выход композиции со звуком → {ok, err, name, frames, conn}
  eng.Set("ndiSources", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); auto& L = ms::ndi::Lib::get(); Napi::Object r = Napi::Object::New(env); r.Set("ok", L.ok()); r.Set("err", L.err);
    auto v = ms::ndi::Finder::get().list(info.Length() > 0 ? info[0].ToNumber().Uint32Value() : 0); Napi::Array a = Napi::Array::New(env, v.size()); for (size_t i = 0; i < v.size(); i++) a.Set(uint32_t(i), v[i]); r.Set("list", a); return r; }));
  eng.Set("ndiOut", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); Napi::Object r = Napi::Object::New(env);
    if (info.Length() > 0 && info[0].IsObject()) { auto o = info[0].As<Napi::Object>(); if (o.Has("on")) {
      if (o.Get("on").ToBoolean().Value()) { const std::string nm = o.Get("name").IsString() ? o.Get("name").ToString().Utf8Value() : "Медиасервер"; if (!ES.ndiOut.on || nm != ES.ndiOut.name) ES.ndiOut.start(nm, ES.core ? 1.0 / ES.core->tickSec : 60); }
      else ES.ndiOut.stop(); } }
    r.Set("ok", ES.ndiOut.on.load()); r.Set("err", ES.ndiOut.err); r.Set("name", ES.ndiOut.name); r.Set("frames", double(ES.ndiOut.frames.load())); r.Set("dropped", double(ES.ndiOut.dropped.load())); r.Set("conn", ES.ndiOut.on ? ES.ndiOut.connections() : 0); return r; }));
  eng.Set("audioDevices", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); auto d = ms::AudioOut::devices(); Napi::Array a = Napi::Array::New(env, d.size());
    for (size_t i = 0; i < d.size(); i++) { Napi::Object o = Napi::Object::New(env); o.Set("id", d[i].first); o.Set("name", d[i].second); a.Set(uint32_t(i), o); } return a; }));
  // audioMix(t0, n, sr) — проверки: свести n кадров к моменту t0 (часы движка) без устройства → Float32Array стерео
  eng.Set("audioMix", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
    Napi::Env env = info.Env(); const double t0 = info[0].ToNumber().DoubleValue(); const int n = std::max(1, std::min(480000, info[1].ToNumber().Int32Value())), sr = info.Length() > 2 ? info[2].ToNumber().Int32Value() : 48000;
    auto f = Napi::Float32Array::New(env, size_t(n) * 2); ES.amix.mix(f.Data(), n, sr, t0); return f; }));
  eng.Set("now", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value { std::lock_guard<std::mutex> k(ES.ckm); return Napi::Number::New(info.Env(), ES.core ? ES.core->now() : 0); }));
  eng.Set("feed", Napi::Function::New(env, [](const Napi::CallbackInfo& info) { if (info.Length() > 0) ES.feed = info[0].ToBoolean().Value(); return Napi::Boolean::New(info.Env(), ES.feed); }));
  ES.amix.clockOf = [](int id, ms::LayerClock& c) { std::lock_guard<std::mutex> k(ES.ckm); return ES.core && ES.core->clock(id, c); };
  ES.aout.fill = [](float* o, int n, int sr, double t0) { ES.amix.mix(o, n, sr, t0); if (ES.rec.on) ES.rec.audio(o, n, sr, t0); if (ES.ndiOut.on) ES.ndiOut.audio(o, n, sr); };
  ES.aout.now = [] { std::lock_guard<std::mutex> k(ES.ckm); return ES.core ? ES.core->now() : 0.0; };
  ES.ltcIn.now = ES.aout.now; ES.fftIn.now = ES.aout.now;
  exports.Set("engine", eng);
  exports.Set("prefer", Napi::Function::New(env, [](const Napi::CallbackInfo& info) {
    PREF_VEN = info.Length() > 0 ? info[0].ToNumber().Uint32Value() : 0; PREF_DEV = info.Length() > 1 ? info[1].ToNumber().Uint32Value() : 0;
    return info.Env().Undefined(); }));
  return exports;
}

}  // namespace

NODE_API_MODULE(msout, Init)
