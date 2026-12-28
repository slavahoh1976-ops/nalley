#pragma once
// ───────── Миниатюра DXV / HAP своим декодером (когда ffmpeg не читает файл, например DXV High Quality с прозрачностью) ─────────
// Кадр распаковывает движок (texdec) в сжатую текстуру; здесь — блоки BC1/BC3/BC4/BC5 на процессоре и YCoCg → RGB, как в шейдере движка.
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
namespace thumbx {
using u8 = uint8_t;
/** BC4: 8 байт → 16 значений. */
inline void bc4(const u8* b, u8 o[16]) {
  const int a0 = b[0], a1 = b[1]; int v[8]; v[0] = a0; v[1] = a1;
  if (a0 > a1) for (int i = 1; i < 7; i++) v[i + 1] = ((7 - i) * a0 + i * a1) / 7; else { for (int i = 1; i < 5; i++) v[i + 1] = ((5 - i) * a0 + i * a1) / 5; v[6] = 0; v[7] = 255; }
  uint64_t bits = 0; for (int i = 0; i < 6; i++) bits |= uint64_t(b[2 + i]) << (8 * i);
  for (int i = 0; i < 16; i++) o[i] = u8(v[(bits >> (3 * i)) & 7]); }
/** BC1: 8 байт → 16 RGBA (four — всегда 4 цвета, как цветовой блок BC3). */
inline void bc1(const u8* b, u8 o[16][4], bool four) {
  const unsigned c0 = b[0] | (b[1] << 8), c1 = b[2] | (b[3] << 8); int c[4][4];
  auto ex = [](unsigned v, int* d) { d[0] = int((v >> 11 & 31) * 255 / 31); d[1] = int((v >> 5 & 63) * 255 / 63); d[2] = int((v & 31) * 255 / 31); d[3] = 255; };
  ex(c0, c[0]); ex(c1, c[1]);
  if (four || c0 > c1) for (int k = 0; k < 3; k++) { c[2][k] = (2 * c[0][k] + c[1][k]) / 3; c[3][k] = (c[0][k] + 2 * c[1][k]) / 3; }
  else for (int k = 0; k < 3; k++) { c[2][k] = (c[0][k] + c[1][k]) / 2; c[3][k] = 0; }
  c[2][3] = 255; c[3][3] = (four || c0 > c1) ? 255 : 0;
  for (int i = 0; i < 16; i++) { const int ix = (b[4 + i / 4] >> (2 * (i % 4))) & 3; for (int k = 0; k < 4; k++) o[i][k] = u8(c[ix][k]); } }
/** Один тексель из блочной текстуры: bpb — байт на блок, off — смещение подблока. */
struct Tx { const std::vector<u8>* d; int w = 0, h = 0, bpb = 8; };
inline const u8* blk(const Tx& t, int x, int y) { const int bw = std::max(1, t.w / 4); x = std::max(0, std::min(t.w - 1, x)); y = std::max(0, std::min(t.h - 1, y)); const size_t o = (size_t(y / 4) * bw + size_t(x / 4)) * t.bpb; return o + t.bpb <= t.d->size() ? t.d->data() + o : nullptr; }
inline int bc4at(const Tx& t, int x, int y, int sub) { const u8* b = blk(t, x, y); if (!b) return 0; u8 o[16]; bc4(b + sub, o); return o[(y & 3) * 4 + (x & 3)]; }
inline void bc1at(const Tx& t, int x, int y, int sub, bool four, u8 out[4]) { const u8* b = blk(t, x, y); if (!b) { memset(out, 0, 4); return; } u8 o[16][4]; bc1(b + sub, o, four); memcpy(out, o[(y & 3) * 4 + (x & 3)], 4); }
inline u8 sat(float v) { return u8(std::max(0.f, std::min(255.f, v * 255.f + 0.5f))); }

/** Миниатюра TW×TH (вписать, поля чёрные) из кадра около tSec. rgba — прямая альфа. */
inline bool dxvThumb(const std::string& pathU8, double tSec, int TW, int TH, std::vector<u8>& rgba) {
  ms::MovIndex ix; if (!ms::movIndex(pathU8, ix) || !ix.gpu || !ix.count() || ix.w <= 0 || ix.h <= 0) return false;
  const size_t fi = std::min(ix.count() - 1, size_t(std::max(0.0, tSec * (ix.fps > 0 ? ix.fps : 25))));
  std::vector<u8> pk(ix.sizes[fi]);
  { int n = MultiByteToWideChar(CP_UTF8, 0, pathU8.c_str(), -1, nullptr, 0); std::wstring w(n > 0 ? n : 1, L'\0'); if (n > 0) MultiByteToWideChar(CP_UTF8, 0, pathU8.c_str(), -1, &w[0], n);
    FILE* f = _wfopen(w.c_str(), L"rb"); if (!f) return false; const bool ok = _fseeki64(f, (long long)ix.offs[fi], SEEK_SET) == 0 && fread(pk.data(), 1, pk.size(), f) == pk.size(); fclose(f); if (!ok) return false; }
  ms::Tex t; std::string err; try { if (!ms::decode(ix.fourcc, pk.data(), pk.size(), ix.w, ix.h, t, &err)) return false; } catch (...) { return false; }
  const std::string& F = t.fmt; rgba.assign(size_t(TW) * TH * 4, 0);
  const float s = std::min(float(TW) / ix.w, float(TH) / ix.h); const float dw = ix.w * s, dh = ix.h * s, ox = (TW - dw) / 2, oy = (TH - dh) / 2;
  const Tx T0{&t.data, t.tw, t.th, F == "dxt1" || F == "bc4" || F == "ycg6" ? 8 : 16}, TC{&t.chroma, t.cw, t.ch, 16}, TA{&t.alpha, t.tw, t.th, 8};
  for (int py = 0; py < TH; py++) for (int px = 0; px < TW; px++) {
    u8* o = &rgba[(size_t(py) * TW + px) * 4]; if (px < ox || px >= ox + dw || py < oy || py >= oy + dh) { o[3] = 255; continue; }
    const int x = std::min(ix.w - 1, int((px - ox + 0.5f) / s)), y = std::min(ix.h - 1, int((py - oy + 0.5f) / s));
    if (F == "ycg6" || F == "yg10") {  // DXV High Quality: яркость (и альфа) + цвет вдвое меньше
      const float Y = bc4at(T0, x, y, 0) / 255.f, A = F == "yg10" ? bc4at(T0, x, y, 8) / 255.f : 1.f;
      const float co = bc4at(TC, x / 2, y / 2, 0) / 255.f - 0.50196078f, cg = bc4at(TC, x / 2, y / 2, 8) / 255.f - 0.50196078f;
      o[0] = sat(Y + co - cg); o[1] = sat(Y + cg); o[2] = sat(Y - co - cg); o[3] = sat(A); continue; }
    if (F == "bc4") { o[0] = o[1] = o[2] = u8(bc4at(T0, x, y, 0)); o[3] = 255; continue; }
    u8 c[4]; if (F == "dxt1") bc1at(T0, x, y, 0, false, c); else { bc1at(T0, x, y, 8, true, c); c[3] = u8(bc4at(T0, x, y, 0)); }
    if (F == "ycocg" || F == "ycocg+a") {  // HAP Q: YCoCg с масштабом
      const float r = c[0] / 255.f - 0.50196078f, g = c[1] / 255.f - 0.50196078f, sc = c[2] / 255.f * 31.875f + 1.f, Y = c[3] / 255.f, co = r / sc, cg = g / sc;
      o[0] = sat(Y + co - cg); o[1] = sat(Y + cg); o[2] = sat(Y - co - cg); o[3] = F == "ycocg+a" ? u8(bc4at(TA, x, y, 0)) : 255; continue; }
    memcpy(o, c, 4); }
  return true; }
}  // namespace thumbx
