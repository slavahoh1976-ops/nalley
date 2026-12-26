// Медиасервер — эффекты на видеокарте в движке C++ (Direct3D 11). Повторяет движок шейдеров программы (GLX в index.html):
//  • шейдеры — те же самые, переведены компилятором из GLSL программы (fx/gen.py → fxgen.hpp);
//  • цепочка проходов, память кадров (шлейф/обратная связь, заморозка, стоп-кадр, кольцо из 16 кадров), симуляции огня и дыма;
//  • после эффектов в стиле Notch — шлейф и свечение (яркие места → размытие ¼ и 1/16 → сложение с мягким коленом).
// Система координат как в WebGL: uv (0,0) — левый НИЖНИЙ угол, строка 0 текстуры — низ кадра. Вход и выход — сверху вниз,
// поэтому в начале и в конце — переворот.
#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "fxgen.hpp"
#include "fxitem.hpp"

namespace ms {




class FxRun {
 public:
  std::string err;
  std::vector<std::string> bad;  // эффекты, которые не собрались
  bool intHash = false;          // проверка: целочисленный шум, как программа с ?inthash (одинаков на любом устройстве)

  bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx) {
    dev_ = dev; ctx_ = ctx;
    static const char* vs = R"(
struct O { float2 uv : TEXCOORD0; float4 p : SV_Position; };  // uv первым: шейдеры эффектов читают его из регистра 0
O main(uint id : SV_VertexID) { O o; float2 p = float2(id == 1 ? 3.0 : -1.0, id == 2 ? 3.0 : -1.0);
  o.uv = p * 0.5 + 0.5; o.p = float4(p.x, -p.y, 0, 1); return o; })";
    // переворот; на входе цепочки — цвет без умножения на альфу (как WebGL получает кадр из canvas), на выходе — снова с умножением
    static const char* flip = R"(
Texture2D<float4> T : register(t0); SamplerState S : register(s0);
cbuffer F : register(b0) { float2 R_; float t_, B_; float Bi_, ri_, KC_, _p; float4 P[8]; }
float4 main(float2 uv : TEXCOORD0) : SV_Target { float4 c = T.SampleLevel(S, float2(uv.x, 1.0 - uv.y), 0);
  if (P[0].x > 0.5) c.rgb = c.a > 0.0 ? c.rgb / c.a : float3(0, 0, 0);
  if (P[1].x > 0.5) { c = saturate(c); c.rgb *= c.a; }  // как кадр WebGL: сначала 8 бит (обрезка до 1), потом умножение на альфу
  return c; })";
    ComPtr<ID3DBlob> b, e;
    if (FAILED(D3DCompile(vs, strlen(vs), "fxvs", nullptr, nullptr, "main", "vs_5_0", 0, 0, &b, &e)) ||
        FAILED(dev_->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vs_))) { err = "fx vs"; return false; }
    b.Reset(); e.Reset();
    if (FAILED(D3DCompile(flip, strlen(flip), "fxflip", nullptr, nullptr, "main", "ps_5_0", 0, 0, &b, &e)) ||
        FAILED(dev_->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &flip_))) { err = "fx flip"; return false; }
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(dev_->CreateSamplerState(&sd, &smp_))) { err = "fx sampler"; return false; }
    D3D11_BUFFER_DESC bd = {}; bd.ByteWidth = sizeof(UB); bd.Usage = D3D11_USAGE_DEFAULT; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    if (FAILED(dev_->CreateBuffer(&bd, nullptr, &cb_))) { err = "fx cbuffer"; return false; }
    D3D11_RASTERIZER_DESC rd = {}; rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.DepthClipEnable = TRUE;
    dev_->CreateRasterizerState(&rd, &rs_);
    D3D11_BLEND_DESC bl = {}; bl.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    dev_->CreateBlendState(&bl, &bs_);
    // пустой массив для HA (как dummy в GLX)
    D3D11_TEXTURE2D_DESC td = {}; td.Width = td.Height = 1; td.MipLevels = 1; td.ArraySize = 1; td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const uint32_t z = 0; D3D11_SUBRESOURCE_DATA sdz = {&z, 4, 4};
    ComPtr<ID3D11Texture2D> t;
    D3D11_SHADER_RESOURCE_VIEW_DESC sv = {}; sv.Format = td.Format; sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY; sv.Texture2DArray.MipLevels = 1; sv.Texture2DArray.ArraySize = 1;
    if (FAILED(dev_->CreateTexture2D(&td, &sdz, &t)) || FAILED(dev_->CreateShaderResourceView(t.Get(), &sv, &dummy_))) { err = "fx dummy"; return false; }
    { D3D11_TEXTURE2D_DESC d2 = td; ComPtr<ID3D11Texture2D> t2;
      if (FAILED(dev_->CreateTexture2D(&d2, &sdz, &t2)) || FAILED(dev_->CreateShaderResourceView(t2.Get(), nullptr, &dummy2_))) { err = "fx dummy2"; return false; } }
    for (const auto& s : fxgen::kSrc) src_[s.key] = &s;
    return true;
  }
  bool has(const std::string& k) const { return src_.count(k) > 0; }
  /** Сброс скомпилированных шейдеров и памяти кадров (смена режима шума в проверке). */
  void reset() { ps_.clear(); st_.clear(); bad.clear(); }

  /** Скомпилировать все шейдеры сразу (проверка); возвращает число неудачных. */
  int compileAll() { int n = 0; for (auto& kv : src_) if (!ps(kv.first)) n++; return n; }

  /** Цепочка эффектов: вход — кадр слоя размером W×H (сверху вниз), выход — свой кадр того же размера (сверху вниз). */
  /** Генератор: шейдер без входа (время t — генератора, с) → кадр W×H сверху вниз, цвет умножен на альфу. */
  ID3D11ShaderResourceView* gen(const std::string& key, const float P[8], const float C0[4], const float C1[4], double t, int W, int H) {
    if (!size(W, H)) return nullptr;
    ID3D11PixelShader* p = ps("g:" + key);
    if (!p) return nullptr;
    if (!target(gres_, W, H, DXGI_FORMAT_R8G8B8A8_UNORM)) return nullptr;
    UB u = {};
    for (int i = 0; i < 8; i++) u.P[i][0] = P[i];
    memcpy(u.C0, C0, 16); memcpy(u.C1, C1, 16);
    const double t0 = t_; t_ = t;
    passRtv(p, dummy2_.Get(), nullptr, fb_[0].rtv.Get(), W, H, u, nullptr);
    t_ = t0;
    passRtv(flip_.Get(), fb_[0].srv.Get(), nullptr, gres_.rtv.Get(), W, H, pf(0, 1.f), nullptr);
    return gres_.srv.Get();
  }

  /** pm — вход и выход с цветом, умноженным на альфу (кадры движка); без pm — как есть (проверка против WebGL). */
  ID3D11ShaderResourceView* run(ID3D11ShaderResourceView* in, int W, int H, const std::vector<FxItem>& list, double t, double beats, bool pm = false) {
    if (!size(W, H)) return nullptr;
    t_ = t; beats_ = beats;
    passRtv(flip_.Get(), in, nullptr, fb_[0].rtv.Get(), W, H, pf(pm ? 1.f : 0.f, 0), nullptr);  // вход → как в WebGL (низ — строка 0)
    Rt* cur = &fb_[0];
    int k = 1;  // свободный кадр: fb_[k]; fb_[2] — для свечения
    for (const auto& e : list) {
      ID3D11PixelShader* pr = ps(e.k);
      if (!pr) continue;
      St& s = state(e.id);
      s.used = frame_;
      UB u = uni(e);
      Rt* out = &fb_[k];
      if (e.st == "fb") { tgt(s.h); draw(pr, cur->srv.Get(), s.h.srv.Get(), *out, u); copy(out->srv.Get(), s.h); }
      else if (e.st == "freeze") { tgt(s.h); if (e.on && !s.has) { copy(cur->srv.Get(), s.h); s.has = true; } if (!e.on) s.has = false; draw(pr, cur->srv.Get(), s.h.srv.Get(), *out, u); }
      else if (e.st == "stop") { tgt(s.h); s.n++; if (!s.has || s.n >= e.n) { copy(cur->srv.Get(), s.h); s.has = true; s.n = 0; } draw(pr, cur->srv.Get(), s.h.srv.Get(), *out, u); }
      else if (e.st == "ring") {
        if (!ring(s)) continue;
        const bool fill = s.ri < 0;
        s.ri = (s.ri + 1) % 16;
        for (int L = fill ? 0 : s.ri; L < (fill ? 16 : s.ri + 1); L++) passRtv(pcopy(), cur->srv.Get(), nullptr, s.rtv[L].Get(), W, H, UB(), nullptr);
        if (fill) s.ri = 0;
        u.ri = float(s.ri);
        draw(pr, cur->srv.Get(), nullptr, *out, u, s.arr.Get());
      } else if (e.sim) {
        tgt(s.a); tgt(s.b);
        ID3D11PixelShader* sp = ps(e.k + "#sim");
        if (sp) { draw(sp, cur->srv.Get(), s.a.srv.Get(), s.b, u); std::swap(s.a, s.b); }
        draw(pr, cur->srv.Get(), s.a.srv.Get(), *out, u);
      } else if (e.st == "2p") {  // размытие CSS: по X, потом по Y (P[7] — направление)
        u.P[7][0] = 0; draw(pr, cur->srv.Get(), nullptr, fb_[2], u);
        u.P[7][0] = 1; draw(pr, fb_[2].srv.Get(), nullptr, *out, u);
      } else if (e.st == "bloom") {  // свечение canvas: размытие (σ = радиус) в память, сложение с силой
        ID3D11PixelShader* bl = ps("=blur");
        tgt(s.h);
        UB ub = pf(e.P[0]); ub.P[7][0] = 0; draw(bl, cur->srv.Get(), nullptr, fb_[2], ub);
        ub.P[7][0] = 1; draw(bl, fb_[2].srv.Get(), nullptr, s.h, ub);
        draw(pr, cur->srv.Get(), s.h.srv.Get(), *out, u);
      } else draw(pr, cur->srv.Get(), nullptr, *out, u);
      if (e.notch) { Rt* dst = &fb_[2]; post(e, *out, *dst, s, cur->srv.Get()); std::swap(fb_[2], *out); }
      if (e.mix < 0.999f) { if (ID3D11PixelShader* mx = ps("_mx")) { draw(mx, out->srv.Get(), cur->srv.Get(), fb_[2], pf(std::max(0.f, e.mix))); std::swap(fb_[2], *out); } }  // сила эффекта
      cur = out;
      k = (cur == &fb_[0]) ? 1 : 0;
    }
    passRtv(flip_.Get(), cur->srv.Get(), nullptr, res_.rtv.Get(), W, H, pf(0, pm ? 1.f : 0.f), nullptr);  // обратно сверху вниз
    // память кадров эффектов, которых больше нет
    if (++frame_ % 120 == 0) for (auto it = st_.begin(); it != st_.end();) it = frame_ - it->second.used > 240 ? st_.erase(it) : std::next(it);
    return res_.srv.Get();
  }

 private:
  using Ptr = Microsoft::WRL::ComPtr<ID3D11Device>;
  template <class T> using ComPtr = Microsoft::WRL::ComPtr<T>;
  struct Rt { ComPtr<ID3D11Texture2D> t; ComPtr<ID3D11RenderTargetView> rtv; ComPtr<ID3D11ShaderResourceView> srv; int w = 0, h = 0; };
  struct UB { float R[2], t, B; float Bi, ri, KC, pad0; float P[8][4]; float C0[4], C1[4]; };
  struct St {
    Rt h, tr, a, b;
    ComPtr<ID3D11Texture2D> arrT; ComPtr<ID3D11ShaderResourceView> arr; ComPtr<ID3D11RenderTargetView> rtv[16];
    int ri = -1, n = 0; bool has = false; uint64_t used = 0;
  };
  ComPtr<ID3D11Device> dev_;
  ComPtr<ID3D11DeviceContext> ctx_;
  ComPtr<ID3D11VertexShader> vs_;
  ComPtr<ID3D11PixelShader> flip_;
  ComPtr<ID3D11SamplerState> smp_;
  ComPtr<ID3D11Buffer> cb_;
  ComPtr<ID3D11RasterizerState> rs_;
  ComPtr<ID3D11BlendState> bs_;
  ComPtr<ID3D11ShaderResourceView> dummy_;
  std::map<std::string, const fxgen::Src*> src_;
  std::map<std::string, ComPtr<ID3D11PixelShader>> ps_;
  std::map<std::string, St> st_;
  Rt fb_[3], res_, bq_[4], gres_;
  ComPtr<ID3D11ShaderResourceView> dummy2_;
  int W_ = 0, H_ = 0;
  double t_ = 0, beats_ = 0;
  uint64_t frame_ = 0;

  ID3D11PixelShader* ps(const std::string& k) {
    auto it = ps_.find(k);
    if (it != ps_.end()) return it->second.Get();
    auto s = src_.find(k);
    ComPtr<ID3D11PixelShader> p;
    if (s != src_.end()) {
      ComPtr<ID3DBlob> b, e;
      std::string code = s->second->hlsl;
      if (intHash) {
        const std::string a = "float h1(float2 p)\n{\n", z = "\n}\n";
        size_t i = code.find(a);
        if (i != std::string::npos) { size_t j = code.find(z, i + a.size()); if (j != std::string::npos)
          code.replace(i, j + z.size() - i, "float h1(float2 p)\n{\n uint2 v = asuint(p) * 1664525u + 1013904223u; v.x += v.y * 1664525u; v.y += v.x * 1664525u; v ^= v >> 16u;"
                                            " v.x += v.y * 1664525u; v.y += v.x * 1664525u; v ^= v >> 16u; return float(v.x >> 8u) / 16777216.0;\n}\n"); }
      }
      if (SUCCEEDED(D3DCompile(code.c_str(), code.size(), k.c_str(), nullptr, nullptr, "main", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b, &e)))
        dev_->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &p);
      else bad.push_back(k + ": " + (e ? std::string((const char*)e->GetBufferPointer(), e->GetBufferSize()).substr(0, 300) : "?"));
    }
    ps_[k] = p;  // неудачный тоже запоминаем — второй раз не компилируем
    return p.Get();
  }
  ID3D11PixelShader* pcopy() { return ps("_copy"); }

  bool target(Rt& r, int w, int h, DXGI_FORMAT f = DXGI_FORMAT_R16G16B16A16_FLOAT) {
    if (r.t && r.w == w && r.h == h) return true;
    r = Rt();
    D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = f; d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(dev_->CreateTexture2D(&d, nullptr, &r.t)) || FAILED(dev_->CreateRenderTargetView(r.t.Get(), nullptr, &r.rtv)) ||
        FAILED(dev_->CreateShaderResourceView(r.t.Get(), nullptr, &r.srv))) { err = "fx цель"; r = Rt(); return false; }
    r.w = w; r.h = h;
    return true;
  }
  bool tgt(Rt& r) { return target(r, W_, H_); }
  bool size(int w, int h) {
    if (w == W_ && h == H_ && res_.t) return true;
    W_ = w; H_ = h; st_.clear();
    for (auto& f : fb_) if (!target(f, w, h)) return false;
    if (!target(res_, w, h, DXGI_FORMAT_R8G8B8A8_UNORM)) return false;
    const int w1 = std::max(2, (w + 3) / 4), h1 = std::max(2, (h + 3) / 4), w2 = std::max(2, (w + 15) / 16), h2 = std::max(2, (h + 15) / 16);
    return target(bq_[0], w1, h1) && target(bq_[1], w1, h1) && target(bq_[2], w2, h2) && target(bq_[3], w2, h2);
  }
  St& state(const std::string& id) { return st_[id]; }
  bool ring(St& s) {
    if (s.arrT) return true;
    D3D11_TEXTURE2D_DESC d = {}; d.Width = W_; d.Height = H_; d.MipLevels = 1; d.ArraySize = 16; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(dev_->CreateTexture2D(&d, nullptr, &s.arrT)) || FAILED(dev_->CreateShaderResourceView(s.arrT.Get(), nullptr, &s.arr))) return false;
    for (int i = 0; i < 16; i++) {
      D3D11_RENDER_TARGET_VIEW_DESC r = {}; r.Format = d.Format; r.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
      r.Texture2DArray.FirstArraySlice = i; r.Texture2DArray.ArraySize = 1;
      if (FAILED(dev_->CreateRenderTargetView(s.arrT.Get(), &r, &s.rtv[i]))) return false;
    }
    s.ri = -1;
    return true;
  }
  UB uni(const FxItem& e) {
    UB u = {};
    for (int i = 0; i < 8; i++) u.P[i][0] = e.P[i];
    memcpy(u.C0, e.C0, 16); memcpy(u.C1, e.C1, 16);
    u.KC = e.KC;
    return u;
  }
  UB pf(float a = 0, float b = 0, float c = 0, float d = 0) { UB u = {}; u.P[0][0] = a; u.P[1][0] = b; u.P[2][0] = c; u.P[3][0] = d; return u; }
  void draw(ID3D11PixelShader* p, ID3D11ShaderResourceView* src, ID3D11ShaderResourceView* hist, Rt& out, UB u, ID3D11ShaderResourceView* arr = nullptr) {
    passRtv(p, src, hist, out.rtv.Get(), out.w, out.h, u, arr);
  }
  void copy(ID3D11ShaderResourceView* src, Rt& out) { passRtv(pcopy(), src, nullptr, out.rtv.Get(), out.w, out.h, UB(), nullptr); }
  void pass(ID3D11PixelShader* p, ID3D11ShaderResourceView* src, ID3D11ShaderResourceView* hist, Rt& out, ID3D11ShaderResourceView* arr) {
    passRtv(p, src, hist, out.rtv.Get(), out.w, out.h, UB(), arr);
  }
  /** Один проход (как draw в GLX): R — всегда размер кадра эффектов, t/B/Bi — часы движка. */
  void passRtv(ID3D11PixelShader* p, ID3D11ShaderResourceView* src, ID3D11ShaderResourceView* hist, ID3D11RenderTargetView* rtv, int w, int h, UB u, ID3D11ShaderResourceView* arr) {
    if (!p) return;
    u.R[0] = float(W_); u.R[1] = float(H_); u.t = float(t_);
    u.B = float(beats_ - std::floor(beats_)); u.Bi = float(std::floor(beats_));
    ctx_->UpdateSubresource(cb_.Get(), 0, nullptr, &u, 0, 0);
    ID3D11ShaderResourceView* none[3] = {nullptr, nullptr, nullptr};
    ctx_->PSSetShaderResources(0, 3, none);
    ctx_->OMSetRenderTargets(1, &rtv, nullptr);
    ctx_->OMSetBlendState(bs_.Get(), nullptr, 0xffffffff);
    D3D11_VIEWPORT vp = {0, 0, float(w), float(h), 0, 1};
    ctx_->RSSetViewports(1, &vp);
    ctx_->RSSetState(rs_.Get());
    ctx_->IASetInputLayout(nullptr);
    ctx_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx_->VSSetShader(vs_.Get(), nullptr, 0);
    ctx_->PSSetShader(p, nullptr, 0);
    ID3D11Buffer* cb = cb_.Get();
    ctx_->PSSetConstantBuffers(0, 1, &cb);
    ID3D11SamplerState* ss[3] = {smp_.Get(), smp_.Get(), smp_.Get()};
    ctx_->PSSetSamplers(0, 3, ss);
    ID3D11ShaderResourceView* sr[3] = {src, hist ? hist : src, arr ? arr : dummy_.Get()};
    ctx_->PSSetShaderResources(0, 3, sr);
    ctx_->Draw(3, 0);
    ctx_->PSSetShaderResources(0, 3, none);
    ctx_->OMSetRenderTargets(0, nullptr, nullptr);
  }
  /** После Notch-эффекта: шлейф → яркие места → размытие ¼ и 1/16 → сложение и мягкое колено (как post в GLX). */
  void post(const FxItem& e, Rt& res, Rt& dst, St& s, ID3D11ShaderResourceView* inp) {
    Rt* src = &res;
    if (e.tl > 0) {
      tgt(s.tr);
      draw(ps("_tr"), res.srv.Get(), s.tr.srv.Get(), dst, pf(std::min(0.985f, e.tl / 100.f)));
      copy(dst.srv.Get(), s.tr);
      src = &s.tr;
    }
    if (e.gw > 0) {
      Rt &A = bq_[0], &Bq = bq_[1], &C = bq_[2], &D = bq_[3];
      draw(ps("_br"), src->srv.Get(), inp, A, pf(.5f, 1.f / W_, 1.f / H_, (!e.effOnly || e.diff) ? 1.f : 0.f));
      draw(ps("_bl"), A.srv.Get(), nullptr, Bq, pf(1.5f / A.w, 0));
      draw(ps("_bl"), Bq.srv.Get(), nullptr, A, pf(0, 1.5f / A.h));
      draw(ps("_dn"), A.srv.Get(), nullptr, C, pf(1.f / A.w, 1.f / A.h));
      for (int i = 0; i < 2; i++) {
        draw(ps("_bl"), C.srv.Get(), nullptr, D, pf((1.5f + i) / C.w, 0));
        draw(ps("_bl"), D.srv.Get(), nullptr, C, pf(0, (1.5f + i) / C.h));
      }
      draw(ps("_up"), A.srv.Get(), C.srv.Get(), Bq, UB());
      draw(ps("_cb"), src->srv.Get(), Bq.srv.Get(), dst, pf(e.gw / 100.f));
    } else draw(ps("_cb"), src->srv.Get(), src->srv.Get(), dst, pf(0));
  }
};

}  // namespace ms
