// Медиасервер — композиция слоёв на видеокарте через Direct3D 11 (Windows). Повторяет композитор программы на WebGL (GPX):
//   1) кадр клипа (BC1/BC3/BC4/BC5 — как распаковал core/texdec.hpp) грузится на видеокарту сжатым;
//   2) шейдер переводит его в цвет (DXT, HAP Q = YCoCg, HAP Q α, DXV HQ = YCG6/YG10) — в текстуру слоя RGBA8 размером с клип,
//      цвет умножен на альфу, как у WebGL;
//   3) слои по очереди ложатся на композицию: обратная матрица (пиксель композиции → координаты слоя), прямоугольник клипа,
//      прозрачность, режим наложения по W3C (Альфа, Умножить, Экран, Перекрытие, Разница, Добавить);
//   4) выход: затемнение и непрозрачный кадр.
// Формулы и порядок округлений — те же, что в шейдерах WebGL, чтобы картинка совпадала.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "texdec.hpp"

namespace ms {
using Microsoft::WRL::ComPtr;

namespace d3dc {
inline const char* const kHlsl = R"(
SamplerState ss : register(s0);
Texture2D t0 : register(t0);
Texture2D t1 : register(t1);
float4 vs(uint id : SV_VertexID) : SV_Position {
  float2 p = float2(id == 1 ? 3.0 : -1.0, id == 2 ? -3.0 : 1.0);
  return float4(p, 0, 1);
}
// ── кадр клипа → цвет слоя (как FS_TEX в ffplayer.js)
cbuffer Dec : register(b0) { float2 sc; float2 sc2; float2 rt; float mode; float pm; float noA; float3 _d; }
float4 dec(float4 pos : SV_Position) : SV_Target {
  float2 q = pos.xy / rt * sc;
  float4 c = t0.SampleLevel(ss, q, 0);
  if (mode > 2.5) {
    float2 k = t1.SampleLevel(ss, q * sc2, 0).rg - 0.50196078;
    float y = c.r, a = mode > 3.5 ? c.g : 1.0;
    return float4(saturate(float3(y + k.x - k.y, y + k.y, y - k.x - k.y)) * a, a);
  }
  if (mode < 0.5) {
    if (noA > 0.5) c.a = 1.0;  // DXT1 без альфы: в WebGL это RGB-текстура, «прозрачные» точки — чёрные непрозрачные
    return pm > 0.5 ? c : float4(c.rgb * c.a, c.a);
  }
  float4 k = c - float4(0.50196078, 0.50196078, 0, 0);
  float s = k.z * 31.875 + 1.0;
  float co = k.x / s, cg = k.y / s, y = k.w;
  float3 rgb = saturate(float3(y + co - cg, y + cg, y - co - cg));
  float a = mode > 1.5 ? t1.SampleLevel(ss, q, 0).r : 1.0;
  return float4(rgb * a, a);
}
// ── слой на композицию (как FS в GPX): режимы по W3C, co = (1-ab)·cs + (1-as)·cb + as·ab·B(Cb,Cs)
cbuffer Lay : register(b0) { float4 M0; float4 M1; float4 Q; float A; int BM; float2 _l; }
float3 bl(int m, float3 cb, float3 cs) {
  if (m == 1) return cs * cb;
  if (m == 2) return cs + cb - cs * cb;
  if (m == 3) return lerp(2.0 * cs * cb, 1.0 - 2.0 * (1.0 - cs) * (1.0 - cb), step(0.5, cb));
  if (m == 4) return abs(cb - cs);
  if (m == 7) return min(cb, cs);
  if (m == 8) return max(cb, cs);
  if (m == 9) return 1.0 - min(1.0, (1.0 - cb) / max(cs, 1e-4));
  if (m == 10) return min(1.0, cb / max(1.0 - cs, 1e-4));
  if (m == 11) return lerp(2.0 * cs * cb, 1.0 - 2.0 * (1.0 - cs) * (1.0 - cb), step(0.5, cs));
  if (m == 12) { float3 d = lerp(((16.0 * cb - 12.0) * cb + 4.0) * cb, sqrt(cb), step(0.25, cb)); return lerp(cb - (1.0 - 2.0 * cs) * cb * (1.0 - cb), cb + (2.0 * cs - 1.0) * (d - cb), step(0.5, cs)); }
  if (m == 13) return cb + cs - 2.0 * cb * cs;
  if (m == 17) { float l = dot(cs, float3(0.299, 0.587, 0.114)); return float3(l, l, l); }
  return cs;
}
float4 mixm(int m, float4 b, float4 s) {
  if (m == 5) return float4(min(b.rgb + s.rgb, 1.0), min(1.0, b.a + s.a));
  if (m == 6) return float4(max(b.rgb - s.rgb, 0.0), b.a);
  if (m >= 14 && m <= 16) { float3 c = s.a > 0.0 ? s.rgb / s.a : float3(0, 0, 0); float l = dot(c, float3(0.299, 0.587, 0.114)); float k = m == 15 ? 1.0 - l : l; s *= k; m = 0; }
  float3 Cs = s.a > 0.0 ? s.rgb / s.a : float3(0, 0, 0), Cb = b.a > 0.0 ? b.rgb / b.a : float3(0, 0, 0);
  return float4((1.0 - b.a) * s.rgb + (1.0 - s.a) * b.rgb + s.a * b.a * bl(m, Cb, Cs), s.a + b.a * (1.0 - s.a));
}
float4 lay(float4 pos : SV_Position) : SV_Target {
  float4 b = t0.Load(int3(int2(pos.xy), 0));
  float2 p = pos.xy;
  float2 qq = float2(M0.x * p.x + M0.y * p.y + M0.z, M1.x * p.x + M1.y * p.y + M1.z);
  float2 uv = (qq - Q.xy) / Q.zw;
  float4 s = float4(0, 0, 0, 0);
  if (uv.x >= 0.0 && uv.y >= 0.0 && uv.x <= 1.0 && uv.y <= 1.0) s = t1.SampleLevel(ss, uv, 0) * A;
  if (BM >= 100) return lerp(mixm(0, b, s), mixm(BM - 100, b, s), 0.5);  // «50 …» как в Resolume: наполовину режим, наполовину обычное наложение
  return mixm(BM, b, s);
}
// ── кадр видео не DXV/HAP (ffmpeg): NV12 BT.709 ТВ-диапазон или RGBA без умножения на альфу → цвет слоя
cbuffer Vid : register(b0) { float2 VS0; float VRGBA; float _v; }
float4 vid(float4 pos : SV_Position) : SV_Target {
  if (VRGBA > 0.5) { float4 c = t0.Load(int3(int2(pos.xy), 0)); return float4(c.rgb * c.a, c.a); }
  float y = (t0.Load(int3(int2(pos.xy), 0)).r * 255.0 - 16.0) / 219.0;
  float2 uv = t1.SampleLevel(ss, pos.xy / VS0, 0).rg * 255.0 - 128.0;
  uv /= 224.0;
  float3 c = float3(y + 1.5748 * uv.y, y - 0.1873 * uv.x - 0.4681 * uv.y, y + 1.8556 * uv.x);
  return float4(saturate(c), 1.0);
}
// ── маска слоя (как destination-in в программе): текущий кадр × значение маски.
//    1 — по альфе; 2 — по яркости (luminanceToAlpha SVG, цвет без умножения на альфу); 3 — по яркости, инверсия
cbuffer Msk : register(b0) { float MM; float3 _m; }
float4 msk(float4 pos : SV_Position) : SV_Target {
  float4 b = t0.Load(int3(int2(pos.xy), 0));
  float4 m = t1.Load(int3(int2(pos.xy), 0));
  float f = m.a;
  if (MM > 1.5) {
    float3 c = m.a > 0.0 ? m.rgb / m.a : float3(0, 0, 0);
    f = dot(c, float3(0.2125, 0.7154, 0.0721));
    if (MM > 2.5) f = 1.0 - f;
  }
  return b * saturate(f);
}
// ── выход: затемнение, непрозрачный кадр (как FO в GPX)
cbuffer Out : register(b0) { float D; float3 _o; }
float4 outp(float4 pos : SV_Position) : SV_Target {
  float4 b = t0.Load(int3(int2(pos.xy), 0));
  return float4(b.rgb * (1.0 - D), 1.0);
}
// ── уменьшенный кадр для монитора программы: 4×4 выборки на пиксель (без ряби при сильном уменьшении)
cbuffer Prv : register(b0) { float2 PI; float2 PS; }
float4 prev(float4 pos : SV_Position) : SV_Target {
  float2 uv = pos.xy * PI; float3 c = 0;
  [unroll] for (int j = 0; j < 4; j++) [unroll] for (int i = 0; i < 4; i++) c += t0.SampleLevel(ss, uv + (float2(i, j) - 1.5) * PS, 0).rgb;
  return float4(c / 16.0, 1.0);
}
)";
struct CbDec { float sc[2], sc2[2], rt[2], mode, pm, noA, pad[3]; };
struct CbLay { float M0[4], M1[4], Q[4], A; int BM; float pad[2]; };
struct CbOut { float D, pad[3]; };
struct CbMsk { float MM, pad[3]; };
struct CbVid { float VS0[2], VRGBA, pad; };

struct Rt {
  ComPtr<ID3D11Texture2D> t;
  ComPtr<ID3D11RenderTargetView> rtv;
  ComPtr<ID3D11ShaderResourceView> srv;
  int w = 0, h = 0;
};
struct Bc {
  ComPtr<ID3D11Texture2D> t;
  ComPtr<ID3D11ShaderResourceView> srv;
  DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN;
  int w = 0, h = 0;
};
}  // namespace d3dc

/** Слой: сжатые текстуры последнего кадра и его цвет (RGBA8 размером с клип). */
struct CompLayer {
  d3dc::Bc t0, t1;
  d3dc::Rt color;
  bool has = false;
};

class Comp {
 public:
  std::string err;
  ID3D11Device* device() const { return dev_.Get(); }
  ID3D11DeviceContext* context() const { return ctx_.Get(); }

  bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx) {
    dev_ = dev; ctx_ = ctx;
    ComPtr<ID3DBlob> b, e;
    auto ps = [&](const char* entry, ComPtr<ID3D11PixelShader>& out) {
      b.Reset(); e.Reset();
      if (FAILED(D3DCompile(d3dc::kHlsl, strlen(d3dc::kHlsl), "comp", nullptr, nullptr, entry, "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b, &e))) { err = e ? (const char*)e->GetBufferPointer() : entry; return false; }
      return SUCCEEDED(dev_->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &out)) || (err = entry, false);
    };
    if (FAILED(D3DCompile(d3dc::kHlsl, strlen(d3dc::kHlsl), "comp", nullptr, nullptr, "vs", "vs_4_0", 0, 0, &b, &e))) { err = e ? (const char*)e->GetBufferPointer() : "vs"; return false; }
    if (FAILED(dev_->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vs_))) { err = "vs"; return false; }
    if (!ps("dec", psDec_) || !ps("lay", psLay_) || !ps("outp", psOut_) || !ps("msk", psMsk_) || !ps("vid", psVid_) || !ps("prev", psPrv_)) return false;
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(dev_->CreateSamplerState(&sd, &smp_))) { err = "sampler"; return false; }
    auto cb = [&](UINT size, ComPtr<ID3D11Buffer>& out) {
      D3D11_BUFFER_DESC bd = {}; bd.ByteWidth = (size + 15) / 16 * 16; bd.Usage = D3D11_USAGE_DEFAULT; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
      return SUCCEEDED(dev_->CreateBuffer(&bd, nullptr, &out));
    };
    if (!cb(sizeof(d3dc::CbDec), cbDec_) || !cb(sizeof(d3dc::CbLay), cbLay_) || !cb(sizeof(d3dc::CbOut), cbOut_) || !cb(sizeof(d3dc::CbMsk), cbMsk_) || !cb(sizeof(d3dc::CbVid), cbVid_) || !cb(16, cbPrv_)) { err = "cbuffer"; return false; }
    D3D11_RASTERIZER_DESC rd = {}; rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.DepthClipEnable = TRUE;
    dev_->CreateRasterizerState(&rd, &rs_);
    D3D11_BLEND_DESC bd = {}; bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    dev_->CreateBlendState(&bd, &bs_);
    return true;
  }

  /** Новый кадр слоя: грузим сжатые текстуры и сразу переводим в цвет слоя размером vw×vh. */
  bool frame(CompLayer& L, const Tex& t, int vw, int vh) {
    using namespace d3dc;
    const bool hq = t.fmt == "ycg6" || t.fmt == "yg10";
    DXGI_FORMAT f0 = t.fmt == "dxt1" ? DXGI_FORMAT_BC1_UNORM : t.fmt == "bc4" || t.fmt == "ycg6" ? DXGI_FORMAT_BC4_UNORM : t.fmt == "yg10" ? DXGI_FORMAT_BC5_UNORM : DXGI_FORMAT_BC3_UNORM;
    if (!upload(L.t0, f0, t.tw, t.th, t.data)) return false;
    if (hq && !upload(L.t1, DXGI_FORMAT_BC5_UNORM, t.cw, t.ch, t.chroma)) return false;
    if (t.fmt == "ycocg+a" && !upload(L.t1, DXGI_FORMAT_BC4_UNORM, t.tw, t.th, t.alpha)) return false;
    if (!target(L.color, vw, vh)) return false;
    CbDec c = {};
    c.sc[0] = float(vw) / t.tw; c.sc[1] = float(vh) / t.th;
    if (hq) { c.sc2[0] = float(t.tw) / 2 / t.cw; c.sc2[1] = float(t.th) / 2 / t.ch; }
    c.rt[0] = float(vw); c.rt[1] = float(vh);
    c.mode = t.fmt == "ycocg" ? 1.f : t.fmt == "ycocg+a" ? 2.f : t.fmt == "ycg6" ? 3.f : t.fmt == "yg10" ? 4.f : 0.f;
    c.pm = t.premult ? 1.f : 0.f;
    c.noA = t.fmt == "dxt1" ? 1.f : 0.f;
    ctx_->UpdateSubresource(cbDec_.Get(), 0, nullptr, &c, 0, 0);
    ID3D11ShaderResourceView* srv[2] = {L.t0.srv.Get(), L.t1.srv.Get()};
    draw(L.color, psDec_.Get(), cbDec_.Get(), srv, 2);
    L.has = true;
    return true;
  }

  /** Кадр видео (ffmpeg): NV12 (w×h яркость, потом w/2×h/2 цветность) или RGBA → цвет слоя w×h. */
  bool frameVideo(CompLayer& L, const uint8_t* px, int w, int h, bool rgba) {
    using namespace d3dc;
    if (rgba) { if (!plain(L.t0, DXGI_FORMAT_R8G8B8A8_UNORM, w, h, px, UINT(w * 4))) return false; }
    else {
      if (!plain(L.t0, DXGI_FORMAT_R8_UNORM, w, h, px, UINT(w))) return false;
      if (!plain(L.t1, DXGI_FORMAT_R8G8_UNORM, w / 2, h / 2, px + size_t(w) * h, UINT(w))) return false;
    }
    if (!target(L.color, w, h)) return false;
    CbVid c = {}; c.VS0[0] = float(w); c.VS0[1] = float(h); c.VRGBA = rgba ? 1.f : 0.f;
    ctx_->UpdateSubresource(cbVid_.Get(), 0, nullptr, &c, 0, 0);
    ID3D11ShaderResourceView* srv[2] = {L.t0.srv.Get(), rgba ? L.t0.srv.Get() : L.t1.srv.Get()};
    draw(L.color, psVid_.Get(), cbVid_.Get(), srv, 2);
    L.has = true;
    return true;
  }

  /** Начало кадра композиции: чёрный непрозрачный фон (как GPX.begin). */
  bool begin(int w, int h) {
    W_ = w; H_ = h; depth_ = 0;
    if (!push(true)) return false;
    if (!target(out_, w, h)) return false;
    return true;
  }
  /** Группа слоёв: дальше слои ложатся на её прозрачный кадр; groupEnd кладёт его на кадр ниже с прозрачностью и наложением группы. */
  bool groupBegin() { depth_++; return push(false); }
  void groupEnd(float alpha, int bm) {
    if (depth_ == 0) return;
    d3dc::Rt& g = stk_[depth_].a;
    depth_--;
    const float id[6] = {1, 0, 0, 1, 0, 0}, q[4] = {0, 0, float(W_), float(H_)};
    layerSrv(g.srv.Get(), id, q, alpha, bm);
  }
  /** Снимок слоя/группы для источника слайса: то же, что группа, но кадр не ложится в композицию, а сохраняется как текстура № n. */
  bool capBegin() { depth_++; return push(false); }
  void capEnd(int n) {
    if (depth_ == 0 || n < 0 || n > 63) return;
    d3dc::Rt& g = stk_[depth_].a;
    depth_--;
    d3dc::Rt& c = caps_[n];
    if (!target(c, W_, H_)) return;
    ctx_->CopyResource(c.t.Get(), g.t.Get());
  }
  ID3D11ShaderResourceView* capSrv(int n) { auto it = caps_.find(n); return it == caps_.end() ? nullptr : it->second.srv.Get(); }
  /** Маска: слои между maskBegin и maskEnd рисуются в отдельный кадр; он вырезает кадр ниже (1 альфа, 2 яркость, 3 яркость инверсия). */
  bool maskBegin() { depth_++; return push(false); }
  void maskEnd(int mode) {
    if (depth_ == 0) return;
    d3dc::Rt& m = stk_[depth_].a;
    depth_--;
    d3dc::CbMsk c = {}; c.MM = float(mode);
    ctx_->UpdateSubresource(cbMsk_.Get(), 0, nullptr, &c, 0, 0);
    Surf& s = stk_[depth_];
    ID3D11ShaderResourceView* srv[2] = {s.a.srv.Get(), m.srv.Get()};
    draw(s.b, psMsk_.Get(), cbMsk_.Get(), srv, 2);
    std::swap(s.a, s.b);
  }
  int depth() const { return int(depth_); }
  /** Клип — в прозрачный кадр композиции (вход для эффектов, как буфер в программе): r — прямоугольник в точках, сверху слева. */
  ID3D11ShaderResourceView* place(const CompLayer& L, const float r[4]) { return L.has ? place(L.color.srv.Get(), r) : nullptr; }
  ID3D11ShaderResourceView* place(ID3D11ShaderResourceView* src, const float r[4]) {
    if (!src || !target(fxin_, W_, H_)) return nullptr;
    if (!target(z_, W_, H_)) return nullptr;
    if (!zClear_) { const float k0[4] = {0, 0, 0, 0}; ctx_->ClearRenderTargetView(z_.rtv.Get(), k0); zClear_ = true; }
    d3dc::CbLay c = {};
    c.M0[0] = 1; c.M1[1] = 1;
    c.Q[0] = r[0]; c.Q[1] = r[1]; c.Q[2] = r[2] ? r[2] : 1.f; c.Q[3] = r[3] ? r[3] : 1.f;
    c.A = 1; c.BM = 0;
    ctx_->UpdateSubresource(cbLay_.Get(), 0, nullptr, &c, 0, 0);
    ID3D11ShaderResourceView* srv[2] = {z_.srv.Get(), src};
    draw(fxin_, psLay_.Get(), cbLay_.Get(), srv, 2);
    return fxin_.srv.Get();
  }
  /** Готовые точки (RGBA8, цвет умножен на альфу, сверху вниз) — как цвет слоя: картинка, генератор с текстом. */
  bool setPixels(CompLayer& L, int w, int h, const uint8_t* px) {
    if (!target(L.color, w, h)) return false;
    ctx_->UpdateSubresource(L.color.t.Get(), 0, nullptr, px, UINT(w * 4), 0);
    L.has = true;
    return true;
  }
  /** inv — обратная матрица слоя (a b c d e f, как DOMMatrix), q — прямоугольник клипа в координатах слоя. */
  void layer(const CompLayer& L, const float inv[6], const float q[4], float alpha, int bm) {
    if (!L.has) return;
    layerSrv(L.color.srv.Get(), inv, q, alpha, bm);
  }
  void layerSrv(ID3D11ShaderResourceView* src, const float inv[6], const float q[4], float alpha, int bm) {
    using namespace d3dc;
    if (alpha <= 0.001f) return;
    CbLay c = {};
    c.M0[0] = inv[0]; c.M0[1] = inv[2]; c.M0[2] = inv[4];
    c.M1[0] = inv[1]; c.M1[1] = inv[3]; c.M1[2] = inv[5];
    c.Q[0] = q[0]; c.Q[1] = q[1]; c.Q[2] = q[2] ? q[2] : 1.f; c.Q[3] = q[3] ? q[3] : 1.f;
    c.A = alpha > 1 ? 1.f : alpha;
    c.BM = bm;
    ctx_->UpdateSubresource(cbLay_.Get(), 0, nullptr, &c, 0, 0);
    Surf& s = stk_[depth_];
    ID3D11ShaderResourceView* srv[2] = {s.a.srv.Get(), src};
    draw(s.b, psLay_.Get(), cbLay_.Get(), srv, 2);
    std::swap(s.a, s.b);
  }
  /** Кадр композиции после всех слоёв (группы и маски закрываются) — вход для эффектов на всю композицию. */
  ID3D11ShaderResourceView* base() { while (depth_ > 0) groupEnd(1.f, 0); return stk_[0].a.srv.Get(); }
  /** Заменить кадр композиции готовым (результат эффектов композиции): на чёрный непрозрачный фон, как в программе. */
  void replaceBase(ID3D11ShaderResourceView* src) {
    if (!src) return;
    while (depth_ > 0) groupEnd(1.f, 0);
    const float k[4] = {0, 0, 0, 1};
    ctx_->ClearRenderTargetView(stk_[0].a.rtv.Get(), k);
    const float id[6] = {1, 0, 0, 1, 0, 0}, q[4] = {0, 0, float(W_), float(H_)};
    layerSrv(src, id, q, 1.f, 0);
  }
  /** Конец кадра: затемнение; ov — надписи поверх (тест, FPS…) кладутся уже ПОСЛЕ затемнения; результат — текстура out(). */
  void end(float dark, ID3D11ShaderResourceView* ov = nullptr) {
    while (depth_ > 0) groupEnd(1.f, 0);  // незакрытые группы/маски — как есть
    if (ov) {
      d3dc::CbOut c0 = {}; c0.D = dark;
      ctx_->UpdateSubresource(cbOut_.Get(), 0, nullptr, &c0, 0, 0);
      ID3D11ShaderResourceView* s0[1] = {stk_[0].a.srv.Get()};
      draw(stk_[0].b, psOut_.Get(), cbOut_.Get(), s0, 1);
      std::swap(stk_[0].a, stk_[0].b);
      const float id[6] = {1, 0, 0, 1, 0, 0}, q[4] = {0, 0, float(W_), float(H_)};
      layerSrv(ov, id, q, 1.f, 0);
      dark = 0;
    }
    d3dc::CbOut c = {}; c.D = dark;
    ctx_->UpdateSubresource(cbOut_.Get(), 0, nullptr, &c, 0, 0);
    ID3D11ShaderResourceView* srv[1] = {stk_[0].a.srv.Get()};
    draw(out_, psOut_.Get(), cbOut_.Get(), srv, 1);
    if (keepPrev && target(prev_, W_, H_)) ctx_->CopyResource(prev_.t.Get(), out_.t.Get());  // прошлый кадр — источник маршрутизатора
  }
  bool keepPrev = false;
  /** Кадр out() целиком для записи: копия в очередь чтения, отдаёт кадр прошлого вызова (видеокарта не ждёт). */
  bool grab(std::vector<uint8_t>& px) {
    if (!out_.t) return false;
    if (grW_ != W_ || grH_ != H_) { gr_[0].Reset(); gr_[1].Reset(); grHave_[0] = grHave_[1] = false; grW_ = W_; grH_ = H_; }
    for (auto& st : gr_) if (!st) { D3D11_TEXTURE2D_DESC d = {}; d.Width = W_; d.Height = H_; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; if (FAILED(dev_->CreateTexture2D(&d, nullptr, &st))) return false; }
    const int cur = grI_, old = grI_ ^ 1; grI_ = old;
    ctx_->CopyResource(gr_[cur].Get(), out_.t.Get()); grHave_[cur] = true;
    if (!grHave_[old]) return false;
    D3D11_MAPPED_SUBRESOURCE m; if (FAILED(ctx_->Map(gr_[old].Get(), 0, D3D11_MAP_READ, 0, &m))) return false;
    px.resize(size_t(W_) * H_ * 4);
    for (int y = 0; y < H_; y++) memcpy(px.data() + size_t(y) * W_ * 4, (const uint8_t*)m.pData + size_t(y) * m.RowPitch, size_t(W_) * 4);
    ctx_->Unmap(gr_[old].Get(), 0); return true;
  }
  ID3D11ShaderResourceView* prevSrv() { return prev_.t ? prev_.srv.Get() : nullptr; }
  ID3D11Texture2D* out() const { return out_.t.Get(); }
  ID3D11ShaderResourceView* outSrv() const { return out_.srv.Get(); }
  int width() const { return W_; }
  int height() const { return H_; }

  /** Уменьшенный кадр out() для монитора программы: w×h RGBA8. Отдаёт кадр прошлого вызова — видеокарта не ждёт чтения. */
  bool preview(int w, int h, std::vector<uint8_t>& px, ID3D11ShaderResourceView* src = nullptr, int slot = 0) {
    PrvSlot& P = pv_[slot & 1];
    if (w < 16 || h < 16 || !out_.t) return false;
    if (!target(P.prv, w, h)) return false;
    if (P.w != w || P.h != h) { P.st[0].Reset(); P.st[1].Reset(); P.have[0] = P.have[1] = false; P.w = w; P.h = h; }
    for (auto& st : P.st) if (!st) {
      D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1;
      d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
      if (FAILED(dev_->CreateTexture2D(&d, nullptr, &st))) return false;
    }
    const float cb[4] = {1.f / w, 1.f / h, float(W_) / w / 4.f / W_, float(H_) / h / 4.f / H_};
    ctx_->UpdateSubresource(cbPrv_.Get(), 0, nullptr, cb, 0, 0);
    ID3D11ShaderResourceView* srv[1] = {src ? src : out_.srv.Get()};
    draw(P.prv, psPrv_.Get(), cbPrv_.Get(), srv, 1);
    const int cur = P.i, old = P.i ^ 1; P.i = old;
    ctx_->CopyResource(P.st[cur].Get(), P.prv.t.Get()); P.have[cur] = true;
    if (!P.have[old]) return false;
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ctx_->Map(P.st[old].Get(), 0, D3D11_MAP_READ, 0, &m))) return false;
    px.resize(size_t(w) * h * 4);
    for (int y = 0; y < h; y++) memcpy(px.data() + size_t(y) * w * 4, (const uint8_t*)m.pData + size_t(y) * m.RowPitch, size_t(w) * 4);
    ctx_->Unmap(P.st[old].Get(), 0);
    return true;
  }

  /** Прочитать кадр (проверки, снимок экрана): RGBA8 построчно сверху вниз. */
  bool readback(ID3D11Texture2D* src, std::vector<uint8_t>& px) {
    D3D11_TEXTURE2D_DESC d; src->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0;
    ComPtr<ID3D11Texture2D> st;
    if (FAILED(dev_->CreateTexture2D(&d, nullptr, &st))) return false;
    ctx_->CopyResource(st.Get(), src);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ctx_->Map(st.Get(), 0, D3D11_MAP_READ, 0, &m))) return false;
    px.resize(size_t(d.Width) * d.Height * 4);
    for (UINT y = 0; y < d.Height; y++) memcpy(px.data() + size_t(y) * d.Width * 4, (const uint8_t*)m.pData + size_t(y) * m.RowPitch, size_t(d.Width) * 4);
    ctx_->Unmap(st.Get(), 0);
    return true;
  }

 private:
  ComPtr<ID3D11Device> dev_;
  ComPtr<ID3D11DeviceContext> ctx_;
  ComPtr<ID3D11VertexShader> vs_;
  ComPtr<ID3D11PixelShader> psDec_, psLay_, psOut_, psMsk_, psVid_, psPrv_;
  ComPtr<ID3D11Buffer> cbPrv_;
  struct PrvSlot { d3dc::Rt prv; ComPtr<ID3D11Texture2D> st[2]; int i = 0, w = 0, h = 0; bool have[2] = {false, false}; } pv_[2];  // превью: 0 — композиция, 1 — монитор слоя/экрана
  ComPtr<ID3D11SamplerState> smp_;
  ComPtr<ID3D11Buffer> cbDec_, cbLay_, cbOut_, cbMsk_, cbVid_;
  ComPtr<ID3D11RasterizerState> rs_;
  ComPtr<ID3D11BlendState> bs_;
  struct Surf { d3dc::Rt a, b; };
  std::vector<Surf> stk_;  // [0] — композиция, выше — группы и маски
  std::map<int, d3dc::Rt> caps_;
  d3dc::Rt prev_;
  ComPtr<ID3D11Texture2D> gr_[2]; int grI_ = 0, grW_ = 0, grH_ = 0; bool grHave_[2] = {false, false};  // снимки слоёв/групп (источники слайсов)
  size_t depth_ = 0;
  d3dc::Rt out_, fxin_, z_;
  bool zClear_ = false;
  int W_ = 0, H_ = 0;
  bool push(bool root) {
    if (depth_ > 16) { err = "слишком глубокая вложенность"; return false; }
    if (stk_.size() <= depth_) stk_.resize(depth_ + 1);
    Surf& s = stk_[depth_];
    if (!target(s.a, W_, H_) || !target(s.b, W_, H_)) return false;
    const float k0[4] = {0, 0, 0, 0}, k1[4] = {0, 0, 0, 1};
    ctx_->ClearRenderTargetView(s.a.rtv.Get(), root ? k1 : k0);
    return true;
  }

  /** Несжатая текстура (кадр видео). */
  bool plain(d3dc::Bc& b, DXGI_FORMAT f, int w, int h, const uint8_t* data, UINT pitch) {
    if (w <= 0 || h <= 0) return false;
    if (!b.t || b.f != f || b.w != w || b.h != h) {
      b.t.Reset(); b.srv.Reset();
      D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = f; d.SampleDesc.Count = 1;
      d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
      if (FAILED(dev_->CreateTexture2D(&d, nullptr, &b.t)) || FAILED(dev_->CreateShaderResourceView(b.t.Get(), nullptr, &b.srv))) { err = "текстура видео"; return false; }
      b.f = f; b.w = w; b.h = h;
    }
    ctx_->UpdateSubresource(b.t.Get(), 0, nullptr, data, pitch, 0);
    return true;
  }
  bool upload(d3dc::Bc& b, DXGI_FORMAT f, int w, int h, const std::vector<uint8_t>& data) {
    const UINT blk = (f == DXGI_FORMAT_BC1_UNORM || f == DXGI_FORMAT_BC4_UNORM) ? 8 : 16, pitch = UINT(w / 4) * blk;
    if (w <= 0 || h <= 0 || (w & 3) || (h & 3) || data.size() < size_t(pitch) * (h / 4)) { err = "размер текстуры"; return false; }
    if (!b.t || b.f != f || b.w != w || b.h != h) {
      b.t.Reset(); b.srv.Reset();
      D3D11_TEXTURE2D_DESC d = {};
      d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = f; d.SampleDesc.Count = 1;
      d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
      if (FAILED(dev_->CreateTexture2D(&d, nullptr, &b.t)) || FAILED(dev_->CreateShaderResourceView(b.t.Get(), nullptr, &b.srv))) { err = "текстура BC"; return false; }
      b.f = f; b.w = w; b.h = h;
    }
    ctx_->UpdateSubresource(b.t.Get(), 0, nullptr, data.data(), pitch, 0);
    return true;
  }
  bool target(d3dc::Rt& r, int w, int h) {
    if (r.t && r.w == w && r.h == h) return true;
    if (&r == &z_) zClear_ = false;
    r = d3dc::Rt();
    D3D11_TEXTURE2D_DESC d = {};
    d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(dev_->CreateTexture2D(&d, nullptr, &r.t)) || FAILED(dev_->CreateRenderTargetView(r.t.Get(), nullptr, &r.rtv)) ||
        FAILED(dev_->CreateShaderResourceView(r.t.Get(), nullptr, &r.srv))) { err = "цель отрисовки"; r = d3dc::Rt(); return false; }
    r.w = w; r.h = h;
    return true;
  }
  void draw(const d3dc::Rt& dst, ID3D11PixelShader* ps, ID3D11Buffer* cb, ID3D11ShaderResourceView* const* srv, UINT n) {
    ID3D11ShaderResourceView* none[2] = {nullptr, nullptr};
    ctx_->PSSetShaderResources(0, 2, none);  // текстура не может быть сразу источником и целью
    ID3D11RenderTargetView* rtv = dst.rtv.Get();
    ctx_->OMSetRenderTargets(1, &rtv, nullptr);
    ctx_->OMSetBlendState(bs_.Get(), nullptr, 0xffffffff);
    D3D11_VIEWPORT vp = {0, 0, float(dst.w), float(dst.h), 0, 1};
    ctx_->RSSetViewports(1, &vp);
    ctx_->RSSetState(rs_.Get());
    ctx_->IASetInputLayout(nullptr);
    ctx_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx_->VSSetShader(vs_.Get(), nullptr, 0);
    ctx_->PSSetShader(ps, nullptr, 0);
    ctx_->PSSetConstantBuffers(0, 1, &cb);
    ID3D11SamplerState* s = smp_.Get();
    ctx_->PSSetSamplers(0, 1, &s);
    ctx_->PSSetShaderResources(0, n, srv);
    ctx_->Draw(3, 0);
    ctx_->PSSetShaderResources(0, 2, none);
    ctx_->OMSetRenderTargets(0, nullptr, nullptr);
  }
};

}  // namespace ms
