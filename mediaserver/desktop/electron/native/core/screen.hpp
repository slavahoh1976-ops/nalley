// Медиасервер — экраны в движке C++ (Direct3D 11): то же, что renderScreen в программе.
//  • чёрный кадр экрана; слайсы по очереди: вход — прямоугольник композиции (центр, размер, поворот, отражение, мягкие края),
//    выход — прямоугольник с поворотом или трапеция по 4 точкам (сетка 8×8 = 128 треугольников, как warp() в программе);
//  • цвет слайса и экрана: яркость, контраст, RGB (как CSS-фильтры), прозрачность экрана; чёрная подложка под слайсом;
//  • маски экрана (прямоугольник, эллипс, треугольник, шестиугольник; оставить или вырезать) со сглаженным краем.
#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace ms {

struct ScrSlice {
  float in[5] = {0};     // cx, cy, w, h, поворот°
  float out[5] = {0};    // cx, cy, w, h, поворот°
  std::vector<float> pts;  // 8 чисел: четыре угла (лв, пв, пн, лн) — трапеция; или сетка деформации: 2·(gx+1)·(gy+1) чисел, по строкам сверху вниз
  int gx = 1, gy = 1;     // деления сетки деформации (Subdivisions X, Y, как Resolume)
  bool bez = false;       // точки сетки — плавная кривая (Bezier в Resolume), иначе прямые (Linear)
  int flip = 0;          // 1 — по горизонтали, 2 — по вертикали, 3 — оба
  bool soft = false; float sf[5] = {0, 0, 0, 0, 1};  // мягкие края: слева, справа, сверху, снизу (%), гамма
  int softMode = 0;  // 1 — как Resolume: кривая Бурка (яркость, сила), гамма по каналам, компенсация уровня чёрного
  float sg[4] = {2, 2, 2, 1}, slum = 0.5f, spow = 2, blc[3] = {0, 0, 0};
  bool bbg = false, fast = true;
  int src = -1;          // откуда берёт картинку: -1 — композиция, n — снимок слоя/группы № n (движок)
  float br = 0, ct = 0, rgb[3] = {0, 0, 0};
};
struct ScrMask { bool keep = false; int shape = 0; float c[5] = {0}; };
struct ScrDesc {
  std::vector<std::string> keys;  // окна выхода (дисплеи), которые показывают этот экран
  int w = 0, h = 0; bool on = true; float op = 1;
  std::vector<ScrSlice> slices;
  std::vector<ScrMask> masks;
};

namespace scrc {
inline const char* const kHlsl = R"(
SamplerState ss : register(s0);
Texture2D C : register(t0);
cbuffer S : register(b0) { float2 SC; float2 CS; float4 INP; float ROT; float FL; float SOFT; float GM; float4 SFE; float BR; float CT; float OP; float BBG; float4 RGBk; float4 IWH; float4 SGM; float4 SLP; float4 BLC; }
struct VI { float2 p : POSITION; float2 uv : TEXCOORD0; };
struct VO { float2 uv : TEXCOORD0; float4 p : SV_Position; };
VO vs(VI i) { VO o; o.uv = i.uv; o.p = float4(i.p.x / SC.x * 2 - 1, 1 - i.p.y / SC.y * 2, 0, 1); return o; }
float ramp(float t) {  // градиент мягкого края: 9 точек pow(k/8, гамма), между ними — линейно (как canvas)
  t = saturate(t) * 8.0; float k = floor(min(t, 7.0)); float a = pow(k / 8.0, GM), b = pow((k + 1.0) / 8.0, GM);
  return lerp(a, b, t - k);
}
float4 slice(VO i) : SV_Target {
  if (BBG > 0.5) return float4(0, 0, 0, OP);
  float2 ib = i.uv * IWH.xy;                         // точка входа слайса (его холст iw×ih)
  float2 d = ib - IWH.xy * 0.5;
  if (FL == 1.0 || FL == 3.0) d.x = -d.x;
  if (FL == 2.0 || FL == 3.0) d.y = -d.y;
  float a = radians(ROT), cs = cos(a), sn = sin(a);
  float2 q = float2(cs * d.x - sn * d.y, sn * d.x + cs * d.y) + INP.xy;  // точка композиции
  float2 u = q / CS;
  float4 c = (u.x < 0 || u.y < 0 || u.x > 1 || u.y > 1) ? float4(0, 0, 0, 0) : C.SampleLevel(ss, u, 0);
  float blz = 1;  // 1 — вне зон перекрытия (для компенсации чёрного)
  if (SOFT > 0.5 && SLP.z > 0.5) {  // как Resolume: f(x) = x<½ ? L·(2x)^P : 1−(1−L)·(2−2x)^P, затем гамма по каналам
    float3 m3 = float3(1, 1, 1); float4 tt = float4(SFE.x > 0 ? ib.x / (IWH.x * SFE.x / 100) : 2, SFE.y > 0 ? (IWH.x - ib.x) / (IWH.x * SFE.y / 100) : 2, SFE.z > 0 ? ib.y / (IWH.y * SFE.z / 100) : 2, SFE.w > 0 ? (IWH.y - ib.y) / (IWH.y * SFE.w / 100) : 2);
    for (int e = 0; e < 4; e++) { float x = tt[e]; if (x >= 1.0) continue; blz = 0; x = saturate(x); float f = x < 0.5 ? SLP.x * pow(2 * x, SLP.y) : 1 - (1 - SLP.x) * pow(2 - 2 * x, SLP.y);
      m3 *= pow(max(f, 0.0).xxx, 1.0 / max(0.05, SGM.xyz * SGM.w)); }
    c.rgb *= m3; c.a *= max(m3.r, max(m3.g, m3.b));
  } else if (SOFT > 0.5) {
    float m = 1;
    if (SFE.x > 0) m *= ramp(ib.x / (IWH.x * SFE.x / 100));
    if (SFE.y > 0) m *= ramp((IWH.x - ib.x) / (IWH.x * SFE.y / 100));
    if (SFE.z > 0) m *= ramp(ib.y / (IWH.y * SFE.z / 100));
    if (SFE.w > 0) m *= ramp((IWH.y - ib.y) / (IWH.y * SFE.w / 100));
    c *= m;
  }
  float3 x = c.a > 0 ? c.rgb / c.a : float3(0, 0, 0);  // фильтры — на цвете без умножения на альфу, после каждого — обрезка
  if (BR != 0) x = saturate(x * (1 + BR / 100));
  if (CT != 0) x = saturate((x - 0.5) * (1 + CT / 100) + 0.5);
  x = saturate(x * RGBk.xyz);
  if (SLP.z > 0.5 && blz > 0.5 && c.a > 0) x = saturate(x + BLC.xyz);  // компенсация уровня чёрного вне зон перекрытия
  float al = c.a * OP;
  return float4(x * al, al);
}
// маска экрана: на выходе — альфа, на неё умножается кадр (смешивание: кадр × альфа источника)
cbuffer M : register(b0) { float2 SC2; float2 _m0; float4 MC; float MROT; float SHAPE; float KEEP; float _m1; }
struct FO { float2 uv : TEXCOORD0; float4 p : SV_Position; };
float cov(float sd) { return saturate(0.5 - sd); }  // знаковое расстояние (точки, внутри < 0) → покрытие
float sdPoly(float2 p, float2 a, float2 b, float2 c, float2 d, float2 e, float2 f, int n) {
  float2 v[6] = {a, b, c, d, e, f}; float s = -1e9;
  for (int i = 0; i < 6; i++) { if (i >= n) break; float2 A = v[i], B = v[(i + 1) % n]; float2 e1 = B - A; float2 nn = normalize(float2(e1.y, -e1.x)); s = max(s, dot(p - A, nn)); }
  return s;
}
float4 mask(float4 pos : SV_Position) : SV_Target {
  float2 p = pos.xy - MC.xy;
  float a = -radians(MROT), cs = cos(a), sn = sin(a);
  p = float2(cs * p.x - sn * p.y, sn * p.x + cs * p.y);
  float w = MC.z * 0.5, h = MC.w * 0.5, sd;
  if (SHAPE == 1) { float2 k = abs(float2(w, h)); float2 q = p / max(k, 0.001); float l = length(q); sd = (l - 1) * min(k.x, k.y); }
  else if (SHAPE == 2) {  // вершины (0,-h), (w,h), (-w,h); обход — по часовой при h>0
    float o = sign(w * h); sd = sdPoly(p * float2(o, 1), float2(0, -h), float2(abs(w), h), float2(-abs(w), h), 0, 0, 0, 3);
  } else if (SHAPE == 3) {
    float2 v[6]; for (int k = 0; k < 6; k++) { float an = 1.0471976 * k; v[k] = float2(cos(an) * abs(w), sin(an) * abs(h)); }
    sd = sdPoly(p, v[0], v[1], v[2], v[3], v[4], v[5], 6);
  } else { float2 d = abs(p) - abs(float2(w, h)); sd = max(d.x, d.y); }
  float c = cov(sd);
  return float4(0, 0, 0, KEEP > 0.5 ? c : 1 - c);
}
float4 fsv(uint id : SV_VertexID) : SV_Position { float2 p = float2(id == 1 ? 3.0 : -1.0, id == 2 ? -3.0 : 1.0); return float4(p, 0, 1); }
)";
struct CbS { float SC[2], CS[2]; float INP[4]; float ROT, FL, SOFT, GM; float SFE[4]; float BR, CT, OP, BBG; float RGBk[4]; float IWH[4]; float SGM[4], SLP[4], BLC[4]; };
struct CbM { float SC[2], pad0[2]; float MC[4]; float MROT, SHAPE, KEEP, pad1; };
struct V { float x, y, u, v; };
}  // namespace scrc

class ScreenRun {
 public:
  std::string err;
  bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx) {
    dev_ = dev; ctx_ = ctx;
    using namespace scrc;
    ComPtr<ID3DBlob> b, e;
    auto comp = [&](const char* entry, const char* prof) -> bool {
      b.Reset(); e.Reset();
      if (FAILED(D3DCompile(kHlsl, strlen(kHlsl), "screen", nullptr, nullptr, entry, prof, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b, &e))) { err = e ? std::string((const char*)e->GetBufferPointer(), e->GetBufferSize()).substr(0, 400) : entry; return false; }
      return true;
    };
    if (!comp("vs", "vs_5_0") || FAILED(dev_->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vs_))) return err.empty() ? (err = "vs", false) : false;
    D3D11_INPUT_ELEMENT_DESC il[2] = {{"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0}, {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0}};
    if (FAILED(dev_->CreateInputLayout(il, 2, b->GetBufferPointer(), b->GetBufferSize(), &il_))) { err = "input layout"; return false; }
    if (!comp("slice", "ps_5_0") || FAILED(dev_->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &psSl_))) return err.empty() ? (err = "slice", false) : false;
    if (!comp("mask", "ps_5_0") || FAILED(dev_->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &psMk_))) return err.empty() ? (err = "mask", false) : false;
    if (!comp("fsv", "vs_5_0") || FAILED(dev_->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vsF_))) return err.empty() ? (err = "fsv", false) : false;
    D3D11_SAMPLER_DESC sd = {}; sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; sd.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(dev_->CreateSamplerState(&sd, &smp_))) { err = "sampler"; return false; }
    D3D11_BUFFER_DESC bd = {}; bd.Usage = D3D11_USAGE_DEFAULT; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.ByteWidth = (sizeof(CbS) + 15) / 16 * 16; if (FAILED(dev_->CreateBuffer(&bd, nullptr, &cbS_))) { err = "cb"; return false; }
    bd.ByteWidth = (sizeof(CbM) + 15) / 16 * 16; if (FAILED(dev_->CreateBuffer(&bd, nullptr, &cbM_))) { err = "cb"; return false; }
    D3D11_BUFFER_DESC vb = {}; vb.ByteWidth = sizeof(V) * 6 * 64; vb.Usage = D3D11_USAGE_DYNAMIC; vb.BindFlags = D3D11_BIND_VERTEX_BUFFER; vb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(dev_->CreateBuffer(&vb, nullptr, &vb_))) { err = "vb"; return false; }
    D3D11_RASTERIZER_DESC rd = {}; rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.DepthClipEnable = TRUE;
    dev_->CreateRasterizerState(&rd, &rs_);
    D3D11_BLEND_DESC bl = {}; auto& r = bl.RenderTarget[0];
    r.BlendEnable = TRUE; r.SrcBlend = D3D11_BLEND_ONE; r.DestBlend = D3D11_BLEND_INV_SRC_ALPHA; r.BlendOp = D3D11_BLEND_OP_ADD;
    r.SrcBlendAlpha = D3D11_BLEND_ONE; r.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; r.BlendOpAlpha = D3D11_BLEND_OP_ADD; r.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    dev_->CreateBlendState(&bl, &bsOver_);  // поверх (цвет умножен на альфу)
    r.SrcBlend = D3D11_BLEND_ZERO; r.DestBlend = D3D11_BLEND_SRC_ALPHA; r.SrcBlendAlpha = D3D11_BLEND_ZERO; r.DestBlendAlpha = D3D11_BLEND_SRC_ALPHA;
    dev_->CreateBlendState(&bl, &bsMul_);   // маска: кадр × альфа
    return true;
  }

  /** Экран из кадра композиции comp (W×H, цвет умножен на альфу) → своя текстура sc.w×sc.h. */
  ID3D11Texture2D* render(const ScrDesc& sc, ID3D11ShaderResourceView* comp0, int W, int H, size_t slot, const std::vector<ID3D11ShaderResourceView*>* caps = nullptr) {
    using namespace scrc;
    if (sc.w <= 0 || sc.h <= 0) return nullptr;
    if (rt_.size() <= slot) rt_.resize(slot + 1);
    Rt& r = rt_[slot];
    if (!target(r, sc.w, sc.h)) return nullptr;
    const float k[4] = {0, 0, 0, 1};
    ctx_->ClearRenderTargetView(r.rtv.Get(), k);
    if (!sc.on) return r.t.Get();
    setup(r);
    for (const auto& sl : sc.slices) {
      ID3D11ShaderResourceView* comp = (sl.src >= 0 && caps && size_t(sl.src) < caps->size() && (*caps)[sl.src]) ? (*caps)[sl.src] : comp0;
      if (sl.src <= -10) { const size_t k = size_t(-10 - sl.src); comp = (k != slot && k < rt_.size() && rt_[k].srv) ? rt_[k].srv.Get() : nullptr; if (!comp) continue; }  // другой экран (готовый в этом кадре или прошлом)
      std::vector<V> v;
      if (sl.bez && (sl.gx > 1 || sl.gy > 1) && sl.pts.size() >= size_t(2 * (sl.gx + 1) * (sl.gy + 1))) {  // плавная сетка: кривая Кэтмелла — Рома через все точки
        const int nx = sl.gx, ny = sl.gy; auto G = [&](int i, int j, int c) { i = std::max(0, std::min(nx, i)); j = std::max(0, std::min(ny, j)); return sl.pts[size_t(2 * (j * (nx + 1) + i) + c)]; };
        auto cr = [](float p0, float p1, float p2, float p3, float t) { return 0.5f * (2 * p1 + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t * t * t); };
        auto P = [&](float gu, float gw) { int i = std::min(nx - 1, int(gu)), j = std::min(ny - 1, int(gw)); const float tu = gu - i, tw = gw - j; float r[2];
          for (int c = 0; c < 2; c++) { float col[4]; for (int k = 0; k < 4; k++) col[k] = cr(G(i - 1, j - 1 + k, c), G(i, j - 1 + k, c), G(i + 1, j - 1 + k, c), G(i + 2, j - 1 + k, c), tu); r[c] = cr(col[0], col[1], col[2], col[3], tw); }
          return std::pair<float, float>(r[0], r[1]); };
        const int S = 6; for (int j = 0; j < ny * S; j++) for (int i = 0; i < nx * S; i++) { const float u0 = i / float(S), u1 = (i + 1) / float(S), w0 = j / float(S), w1 = (j + 1) / float(S);
          auto a0 = P(u0, w0), a1 = P(u1, w0), a2 = P(u1, w1), a3 = P(u0, w1); V A{a0.first, a0.second, u0 / nx, w0 / ny}, B{a1.first, a1.second, u1 / nx, w0 / ny}, Cc{a2.first, a2.second, u1 / nx, w1 / ny}, D{a3.first, a3.second, u0 / nx, w1 / ny}; v.insert(v.end(), {A, B, Cc, A, Cc, D}); }
      } else
      if ((sl.gx > 1 || sl.gy > 1) && sl.pts.size() >= size_t(2 * (sl.gx + 1) * (sl.gy + 1))) {  // сетка деформации: каждая клетка — своя трапеция, внутри 4×4 (Linear)
        const int nx = sl.gx, ny = sl.gy; auto G = [&](int i, int j) { const float* P = &sl.pts[size_t(2 * (j * (nx + 1) + i))]; return std::pair<float, float>(P[0], P[1]); };
        for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { auto a0 = G(i, j), a1 = G(i + 1, j), a2 = G(i + 1, j + 1), a3 = G(i, j + 1);
          auto bl = [&](float u, float w) { const float tx = a0.first + (a1.first - a0.first) * u, ty = a0.second + (a1.second - a0.second) * u, bx = a3.first + (a2.first - a3.first) * u, by = a3.second + (a2.second - a3.second) * u;
            return V{tx + (bx - tx) * w, ty + (by - ty) * w, (i + u) / float(nx), (j + w) / float(ny)}; };
          for (int q = 0; q < 4; q++) for (int r = 0; r < 4; r++) { const float u0 = q / 4.f, u1 = (q + 1) / 4.f, w0 = r / 4.f, w1 = (r + 1) / 4.f; V A = bl(u0, w0), B = bl(u1, w0), Cc = bl(u1, w1), D = bl(u0, w1); v.insert(v.end(), {A, B, Cc, A, Cc, D}); } }
      } else
      if (sl.pts.size() >= 8) {  // трапеция: сетка 8×8, в каждой клетке два треугольника (как warp)
        auto bl = [&](float u, float w) { const float* P = sl.pts.data();
          float tx = P[0] + (P[2] - P[0]) * u, ty = P[1] + (P[3] - P[1]) * u, bx = P[6] + (P[4] - P[6]) * u, by = P[7] + (P[5] - P[7]) * u;
          return V{tx + (bx - tx) * w, ty + (by - ty) * w, u, w}; };
        for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) {
          const float u0 = i / 8.f, u1 = (i + 1) / 8.f, w0 = j / 8.f, w1 = (j + 1) / 8.f;
          V a = bl(u0, w0), b = bl(u1, w0), c = bl(u1, w1), d = bl(u0, w1);
          v.insert(v.end(), {a, b, c, a, c, d});
        }
      } else {
        const float cx = sl.out[0], cy = sl.out[1], w = sl.out[2] / 2, h = sl.out[3] / 2, a = sl.out[4] * 3.14159265f / 180, cs = std::cos(a), sn = std::sin(a);
        auto P = [&](float x, float y, float u, float w2) { return V{cx + cs * x - sn * y, cy + sn * x + cs * y, u, w2}; };
        V a0 = P(-w, -h, 0, 0), a1 = P(w, -h, 1, 0), a2 = P(w, h, 1, 1), a3 = P(-w, h, 0, 1);
        v = {a0, a1, a2, a0, a2, a3};
      }
      CbS c = {};
      c.SC[0] = float(sc.w); c.SC[1] = float(sc.h); c.CS[0] = float(W); c.CS[1] = float(H);
      c.INP[0] = sl.in[0]; c.INP[1] = sl.in[1]; c.ROT = sl.fast ? 0 : sl.in[4]; c.FL = sl.fast ? 0 : float(sl.flip);
      // вход: быстрый путь программы берёт прямоугольник композиции как есть, иначе — холст округлённого размера
      c.IWH[0] = sl.fast ? sl.in[2] : std::max(1.f, std::round(sl.in[2])); c.IWH[1] = sl.fast ? sl.in[3] : std::max(1.f, std::round(sl.in[3]));
      c.SOFT = sl.soft ? 1.f : 0.f; for (int i = 0; i < 4; i++) c.SFE[i] = sl.sf[i]; c.GM = sl.sf[4] > 0 ? sl.sf[4] : 1;
      for (int i = 0; i < 4; i++) c.SGM[i] = sl.sg[i]; c.SLP[0] = sl.slum; c.SLP[1] = sl.spow; c.SLP[2] = sl.softMode ? 1.f : 0.f; for (int i = 0; i < 3; i++) c.BLC[i] = sl.blc[i];
      c.BR = sl.br; c.CT = sl.ct; for (int i = 0; i < 3; i++) c.RGBk[i] = std::max(0.f, 1 + sl.rgb[i] / 100); c.OP = sc.op;
      if (sl.bbg) { c.BBG = 1; drawMesh(v, c, comp); }
      c.BBG = 0; drawMesh(v, c, comp);
    }
    for (const auto& m : sc.masks) {
      CbM c = {}; c.SC[0] = float(sc.w); c.SC[1] = float(sc.h);
      for (int i = 0; i < 4; i++) c.MC[i] = m.c[i]; c.MROT = m.c[4]; c.SHAPE = float(m.shape); c.KEEP = m.keep ? 1.f : 0.f;
      ctx_->UpdateSubresource(cbM_.Get(), 0, nullptr, &c, 0, 0);
      ctx_->OMSetBlendState(bsMul_.Get(), nullptr, 0xffffffff);
      ctx_->IASetInputLayout(nullptr);
      ctx_->VSSetShader(vsF_.Get(), nullptr, 0); ctx_->PSSetShader(psMk_.Get(), nullptr, 0);
      ID3D11Buffer* cb = cbM_.Get(); ctx_->PSSetConstantBuffers(0, 1, &cb);
      ctx_->Draw(3, 0);
    }
    ID3D11ShaderResourceView* none = nullptr; ctx_->PSSetShaderResources(0, 1, &none);
    ctx_->OMSetRenderTargets(0, nullptr, nullptr);
    ctx_->OMSetBlendState(nullptr, nullptr, 0xffffffff);
    return r.t.Get();
  }

 private:
  template <class T> using ComPtr = Microsoft::WRL::ComPtr<T>;
  struct Rt { ComPtr<ID3D11Texture2D> t; ComPtr<ID3D11RenderTargetView> rtv; ComPtr<ID3D11ShaderResourceView> srv; int w = 0, h = 0; };
  ComPtr<ID3D11Device> dev_; ComPtr<ID3D11DeviceContext> ctx_;
  ComPtr<ID3D11VertexShader> vs_, vsF_; ComPtr<ID3D11PixelShader> psSl_, psMk_; ComPtr<ID3D11InputLayout> il_;
  ComPtr<ID3D11SamplerState> smp_; ComPtr<ID3D11Buffer> cbS_, cbM_, vb_; ComPtr<ID3D11RasterizerState> rs_; ComPtr<ID3D11BlendState> bsOver_, bsMul_;
  std::vector<Rt> rt_;
 public:
  ID3D11ShaderResourceView* srvAt(size_t k) { return k < rt_.size() ? rt_[k].srv.Get() : nullptr; }
 private:
  bool target(Rt& r, int w, int h) {
    if (r.t && r.w == w && r.h == h) return true;
    r = Rt();
    D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(dev_->CreateTexture2D(&d, nullptr, &r.t)) || FAILED(dev_->CreateRenderTargetView(r.t.Get(), nullptr, &r.rtv)) || FAILED(dev_->CreateShaderResourceView(r.t.Get(), nullptr, &r.srv))) { err = "цель экрана"; r = Rt(); return false; }
    r.w = w; r.h = h;
    return true;
  }
  void setup(Rt& r) {
    ID3D11RenderTargetView* rtv = r.rtv.Get();
    ctx_->OMSetRenderTargets(1, &rtv, nullptr);
    D3D11_VIEWPORT vp = {0, 0, float(r.w), float(r.h), 0, 1};
    ctx_->RSSetViewports(1, &vp);
    ctx_->RSSetState(rs_.Get());
    ID3D11SamplerState* s = smp_.Get(); ctx_->PSSetSamplers(0, 1, &s);
  }
  void drawMesh(const std::vector<scrc::V>& v, const scrc::CbS& c, ID3D11ShaderResourceView* comp) {
    using namespace scrc;
    ctx_->UpdateSubresource(cbS_.Get(), 0, nullptr, &c, 0, 0);
    D3D11_MAPPED_SUBRESOURCE m;
    const UINT n = UINT(std::min<size_t>(v.size(), 6 * 64));
    if (FAILED(ctx_->Map(vb_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) return;
    memcpy(m.pData, v.data(), n * sizeof(V));
    ctx_->Unmap(vb_.Get(), 0);
    UINT stride = sizeof(V), off = 0; ID3D11Buffer* vb = vb_.Get();
    ctx_->IASetVertexBuffers(0, 1, &vb, &stride, &off);
    ctx_->IASetInputLayout(il_.Get());
    ctx_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx_->OMSetBlendState(bsOver_.Get(), nullptr, 0xffffffff);
    ctx_->VSSetShader(vs_.Get(), nullptr, 0); ctx_->PSSetShader(psSl_.Get(), nullptr, 0);
    ID3D11Buffer* cb = cbS_.Get(); ctx_->VSSetConstantBuffers(0, 1, &cb); ctx_->PSSetConstantBuffers(0, 1, &cb);
    ctx_->PSSetShaderResources(0, 1, &comp);
    ctx_->Draw(n, 0);
  }
};

}  // namespace ms
