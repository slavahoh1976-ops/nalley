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
#include "core/texdec.hpp"
#include "core/d3dcomp.hpp"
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
  {
    std::lock_guard<std::mutex> lk(OM);
    auto it = OUTS.find(k);
    if (it != OUTS.end()) { it->second->run = false; if (it->second->th.joinable()) it->second->th.join(); OUTS.erase(it); }
    OUTS[k] = o;
  }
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
  std::map<int, ms::CompLayer> layers;
  std::string adapter;
  bool warp = false;
} CS;

std::string narrow(const std::wstring& w) { std::string a; for (wchar_t c : w) a += c < 128 ? (char)c : '?'; return a; }

Napi::Value CompOpen(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  bool warp = info.Length() > 0 && info[0].IsObject() && info[0].As<Napi::Object>().Get("warp").ToBoolean().Value();
  std::lock_guard<std::mutex> l(CS.m);
  CS.c.reset(); CS.layers.clear(); CS.dev.Reset(); CS.ctx.Reset();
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
  std::lock_guard<std::mutex> l(CS.m);
  bool ok = CS.c && info.Length() >= 2 && CS.c->begin(info[0].ToNumber().Int32Value(), info[1].ToNumber().Int32Value());
  return Napi::Boolean::New(info.Env(), ok);
}

// layer(id, inv[a,b,c,d,e,f], q[x,y,w,h], прозрачность, режим 0..5)
Napi::Value CompLayerDraw(const Napi::CallbackInfo& info) {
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
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c) return env.Null();
  CS.c->end(info.Length() > 0 ? info[0].ToNumber().FloatValue() : 0.f);
  if (info.Length() > 1 && info[1].ToBoolean().Value()) return pixels(env, CS.c->out());
  CS.ctx->Flush();
  return Napi::Boolean::New(env, true);
}

Napi::Value CompLayerPixels(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  std::lock_guard<std::mutex> l(CS.m);
  if (!CS.c) return env.Null();
  auto it = CS.layers.find(info[0].ToNumber().Int32Value());
  return it == CS.layers.end() ? env.Null() : pixels(env, it->second.color.t.Get());
}

Napi::Value CompClose(const Napi::CallbackInfo& info) {
  std::lock_guard<std::mutex> l(CS.m);
  if (info.Length() > 0 && info[0].IsNumber()) CS.layers.erase(info[0].ToNumber().Int32Value());
  else { CS.layers.clear(); CS.c.reset(); CS.ctx.Reset(); CS.dev.Reset(); }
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
  comp.Set("layerPixels", Napi::Function::New(env, CompLayerPixels));
  comp.Set("close", Napi::Function::New(env, CompClose));
  exports.Set("comp", comp);
  return exports;
}

}  // namespace

NODE_API_MODULE(msout, Init)
