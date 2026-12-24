// Медиасервер — распаковка кадров DXV 3 и HAP до сжатых текстур (BC1/BC3/BC4/BC5) для видеокарты.
// Точный перенос vlp/texdec.js (а тот — открытых декодеров ffmpeg: libavcodec/dxv.c, hapdec.c, LGPL; HAP — открытая спецификация Vidvox).
// Процессор снимает только «внешнее» сжатие, саму текстуру видеокарта читает напрямую.
#pragma once
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace ms {

struct Tex {
  std::string fmt;                 // dxt1 | dxt5 | ycocg | ycocg+a | bc4 | ycg6 | yg10
  std::vector<uint8_t> data, chroma, alpha;
  int tw = 0, th = 0, cw = 0, ch = 0;
  bool premult = false;
};

namespace td {
using u8 = uint8_t; using u32 = uint32_t;
struct Bad : std::runtime_error { using std::runtime_error::runtime_error; };
[[noreturn]] inline void bad(const char* m) { throw Bad(m); }
inline int al(int v, int m) { return (v + m - 1) / m * m; }
inline u32 rd32(const u8* b, size_t o) { return u32(b[o]) | (u32(b[o + 1]) << 8) | (u32(b[o + 2]) << 16) | (u32(b[o + 3]) << 24); }
inline u32 ld32(const u8* t, size_t i) { u32 v; memcpy(&v, t + i * 4, 4); return v; }
inline void st32(u8* t, size_t i, u32 v) { memcpy(t + i * 4, &v, 4); }

// ── DXV: «CHECKPOINT» (dxv.c) — 2-битные коды операций, по 16 в слове
inline void dxvDxt1(const u8* src, size_t n, size_t p, u8* tex, size_t len) {
  size_t N = len / 4, pos = 2, idx = 0; u32 value = 0; int state = 0, op = 0;
  auto need = [&](size_t k) { if (p + k > n) bad("DXV: кадр обрезан"); };
  auto le32 = [&]() { need(4); u32 v = rd32(src, p); p += 4; return v; };
  auto cp = [&](size_t x) {
    if (state == 0) { value = le32(); state = 16; }
    op = value & 3; value >>= 2; state--;
    if (op == 1) idx = x;
    else if (op == 2) { need(1); idx = (size_t(src[p++]) + 2) * x; if (idx > pos) bad("DXV: ссылка назад"); }
    else if (op == 3) { need(2); idx = (size_t(src[p] | (src[p + 1] << 8)) + 0x102) * x; p += 2; if (idx > pos) bad("DXV: ссылка назад"); }
  };
  st32(tex, 0, le32()); st32(tex, 1, le32());
  while (pos + 2 <= N) {
    cp(2);
    if (op) { st32(tex, pos, ld32(tex, pos - idx)); pos++; st32(tex, pos, ld32(tex, pos - idx)); pos++; }
    else {
      cp(2); st32(tex, pos, op ? ld32(tex, pos - idx) : le32()); pos++;
      cp(2); st32(tex, pos, op ? ld32(tex, pos - idx) : le32()); pos++;
    }
  }
}
inline void dxvDxt5(const u8* src, size_t n, size_t p, u8* tex, size_t len) {
  size_t N = len / 4, pos = 4, idx = 0, run = 0; u32 value = 0; int state = 0, op = 0;
  auto need = [&](size_t k) { if (p + k > n) bad("DXV: кадр обрезан"); };
  auto le32 = [&]() { need(4); u32 v = rd32(src, p); p += 4; return v; };
  auto le16 = [&]() { need(2); u32 v = src[p] | (src[p + 1] << 8); p += 2; return v; };
  auto byte = [&]() -> u32 { need(1); return src[p++]; };
  auto T = [&](size_t i) { return ld32(tex, i); };
  auto S = [&](size_t i, u32 v) { st32(tex, i, v); };
  auto cp = [&](size_t x) {
    if (state == 0) { value = le32(); state = 16; }
    op = value & 3; value >>= 2; state--;
    if (op == 1) idx = x;
    else if (op == 2) { idx = (size_t(byte()) + 2) * x; if (idx > pos) bad("DXV: ссылка назад"); }
    else if (op == 3) { idx = (size_t(le16()) + 0x102) * x; if (idx > pos) bad("DXV: ссылка назад"); }
  };
  S(0, le32()); S(1, le32()); S(2, le32()); S(3, le32());
  while (pos + 2 <= N) {
    if (run) { run--; S(pos, T(pos - 4)); pos++; S(pos, T(pos - 4)); pos++; }
    else {
      need(1);
      if (state == 0) { value = le32(); state = 16; }
      op = value & 3; value >>= 2; state--;
      if (op == 0) {
        size_t check = byte() + 1;
        if (check == 256) { u32 pr; do { pr = le16(); check += pr; } while (pr == 0xffff); }
        while (check && pos + 4 <= N) { S(pos, T(pos - 4)); pos++; S(pos, T(pos - 4)); pos++; S(pos, T(pos - 4)); pos++; S(pos, T(pos - 4)); pos++; check--; }
        continue;
      } else if (op == 1) {
        run = byte();
        if (run == 255) { u32 pr; do { pr = le16(); run += pr; } while (pr == 0xffff); }
        S(pos, T(pos - 4)); pos++; S(pos, T(pos - 4)); pos++;
      } else if (op == 2) {
        idx = 8 + 4 * size_t(le16());
        if (idx > pos || pos - idx + 2 > N) bad("DXV: ссылка назад");
        S(pos, T(pos - idx)); pos++; S(pos, T(pos - idx)); pos++;
      } else { S(pos, le32()); pos++; S(pos, le32()); pos++; }
    }
    cp(4);
    if (pos + 2 > N) bad("DXV: лишние данные");
    if (op) { if (idx > pos || pos - idx + 2 > N) bad("DXV: ссылка назад"); S(pos, T(pos - idx)); pos++; S(pos, T(pos - idx)); pos++; }
    else {
      cp(4); if (op && (idx > pos || pos - idx + 2 > N)) bad("DXV: ссылка назад");
      S(pos, op ? T(pos - idx) : le32()); pos++;
      cp(4); S(pos, op ? T(pos - idx) : le32()); pos++;
    }
  }
}
// LZF (старые DXV)
inline void lzf(const u8* src, size_t n, size_t p, u8* out, size_t len) {
  size_t o = 0;
  while (p < n && o < len) {
    u32 c = src[p++];
    if (c < 32) { size_t l = c + 1; if (o + l > len || p + l > n) bad("LZF: кадр обрезан"); memcpy(out + o, src + p, l); p += l; o += l; }
    else {
      size_t l = c >> 5; if (l == 7) { if (p >= n) bad("LZF: кадр обрезан"); l += src[p++]; }
      if (p >= n) bad("LZF: кадр обрезан");
      long long r = (long long)o - ((c & 0x1f) << 8) - src[p++] - 1; l += 2;
      if (r < 0) bad("LZF: ссылка назад");
      while (l-- && o < len) out[o++] = out[r++];
    }
  }
}

// ── DXV High Quality (YCG6 / YG10)
inline u32 hsh16(const u8* t, size_t o) { return (u32(0x9E3779B1u) * u32(t[o] | (t[o + 1] << 8))) >> 24; }
inline u32 hsh24(const u8* t, size_t o) { return (u32(0x9E3779B1u) * u32(t[o] | (t[o + 1] << 8) | (t[o + 2] << 16))) >> 24; }
struct Rd {
  const u8* b; size_t n; long long p;
  long long left() const { return (long long)n - p; }
  u32 u8_() { if (p >= (long long)n) bad("DXV HQ: кадр обрезан"); return b[p++]; }
  u32 u16() { if (p + 2 > (long long)n) bad("DXV HQ: кадр обрезан"); u32 v = b[p] | (b[p + 1] << 8); p += 2; return v; }
  u32 u32_() { if (p + 4 > (long long)n) bad("DXV HQ: кадр обрезан"); u32 v = rd32(b, size_t(p)); p += 4; return v; }
};
inline int clz32(u32 v) { if (!v) return 32; int n = 0; while (!(v & 0x80000000u)) { v <<= 1; n++; } return n; }
inline int fillLtable(Rd& g, u32* table) {
  int half = 512, bits = 1023, counter = 0, rshift = 10, lshift = 30; u32 left = 1024, mask = g.u32_() >> 2;
  while (left) {
    if (counter >= 256) bad("DXV HQ: таблица");
    u32 value = u32(bits) & mask; left = left - value;
    mask >>= rshift; lshift -= rshift; table[counter++] = value;
    if (lshift < 16) { if (g.left() <= 0) bad("DXV HQ: таблица"); mask = mask + (u32(g.u16()) << lshift); lshift += 16; }
    if (left < u32(half)) { half >>= 1; bits >>= 1; rshift--; }
  }
  while (counter > 0 && !table[counter - 1]) counter--;
  if (counter <= 0) bad("DXV HQ: таблица");
  for (int i = counter; i < 256; i++) table[i] = 0;
  if (lshift >= 16) g.p -= 2;
  return counter;
}
inline void fillOptable(const u32* t0, int n, u8* v1, u8* v2, int32_t* nx) {
  u32 t2[256] = {0};
  t2[0] = t0[0];
  for (int i = 0; i < n - 1; i++) t2[i + 1] = t0[i + 1] + t2[i];
  int k = 0, x = 0; u32 j = 2;
  if (!t2[0]) { do { k++; } while (k < 256 && !t2[k]); }
  for (int i = 1024; i > 0; i--) { v1[x] = u8(k); for (; k < 256 && j > t2[k]; k++); x = (x - 383) & 0x3ff; j++; }
  for (int i = 0; i < n; i++) t2[i] = t0[i];
  for (int i = 0; i < 1024; i++) {
    u8 a = v1[i]; u32 b = t2[a]; t2[a]++;
    int z = 31 - clz32(b); if (z > 10) bad("DXV HQ: таблица кодов");
    v2[i] = u8(10 - z); nx[i] = int32_t(u32(b) << v2[i]) - 1024;
  }
}
inline void getOpcodes(Rd& g, const u32* table, int n, u8* dst, size_t size) {
  u8 v1[1024], v2[1024]; int32_t nx[1024];
  fillOptable(table, n, v1, v2, nx);
  long long base = g.p; u32 bits = g.u32_();
  long long end = (long long)((uint64_t(bits) + 7) / 8) - 4;
  if (end <= 0 || g.left() < end) bad("DXV HQ: коды");
  long long off = end; u32 next = rd32(g.b, size_t(base + end));
  int rshift = ((((int(bits & 0xff)) - 1) & 7) + 15), lshift = 32 - rshift; int idx = int((next >> rshift) & 0x3ff);
  for (size_t i = 0; i < size; i++) {
    if (idx < 0 || idx > 1023) bad("DXV HQ: коды");
    dst[i] = v1[idx]; int val = v2[idx], sum = val + lshift;
    u32 x = ((lshift >= 32 ? 0u : (next << lshift)) >> 1) >> (31 - val);
    off -= sum >> 3; lshift = sum & 7; idx = int(x) + nx[idx];
    if (off < 0 || off > end) bad("DXV HQ: коды");
    next = rd32(g.b, size_t(base + off));
  }
  g.p += end;
}
inline long long opcodes(Rd& g, u8* dst, size_t size) {
  long long pos = g.p; if (g.p >= (long long)g.n) bad("DXV HQ: кадр обрезан"); u8 flag = g.b[g.p];
  if ((flag & 3) == 0) { g.p++; if (g.left() < (long long)size) bad("DXV HQ: коды"); memcpy(dst, g.b + g.p, size); g.p += size; }
  else if ((flag & 3) == 1) { g.p++; u8 v = u8(g.u8_()); memset(dst, v, size); }
  else { u32 t[256] = {0}; int n = fillLtable(g, t); getOpcodes(g, t, n, dst, size); }
  return g.p - pos;
}
struct St { size_t d = 0, oi = 0; long long st = 0; };
inline void cgo(Rd& g, u8* T, size_t TN, const u8* ops, size_t opn, St& s, int32_t* tab0, int32_t* tab1, size_t offset) {
  auto w16 = [&](size_t o, u32 v) { T[o] = u8(v); T[o + 1] = u8(v >> 8); };
  auto r16 = [&](size_t o) { return u32(T[o] | (T[o + 1] << 8)); };
  auto cp4 = [&](size_t o, size_t f) { T[o] = T[f]; T[o + 1] = T[f + 1]; T[o + 2] = T[f + 2]; T[o + 3] = T[f + 3]; };
  auto put4 = [&](size_t o, u32 v) { T[o] = u8(v); T[o + 1] = u8(v >> 8); T[o + 2] = u8(v >> 16); T[o + 3] = u8(v >> 24); };
  auto ref = [&](int32_t* t) -> size_t { int32_t r = t[g.u8_()]; if (r < 0) bad("DXV HQ: ссылка"); return size_t(r); };
  size_t d = s.d, back = 8 + offset;
  auto farRef = [&]() -> size_t { size_t v = back * (size_t(g.u16()) + 1); if (v > d) bad("DXV HQ: ссылка назад"); return d - v; };
  if (d + 8 > TN) bad("DXV HQ: лишние данные");
  if (d < back || d < 4 + offset) bad("DXV HQ: ссылка назад");
  if (s.st <= 0) {
    if (s.oi >= opn) bad("DXV HQ: коды кончились");
    u8 op = ops[s.oi++];
    if (op == 0) {
      u32 v = g.u8_();
      if (v == 255) { u32 c; do { c = g.u16(); v += c; } while (c == 0xffff); }
      cp4(d, d - back); cp4(d + 4, d - (4 + offset));
      s.st = (long long)v + 3;
    } else {
      size_t a, c, e; bool h0 = false, h1 = false;
      switch (op) {
        case 1: cp4(d, d - back); cp4(d + 4, d - (4 + offset)); break;
        case 2: a = farRef(); cp4(d, a); cp4(d + 4, a + 4); h0 = h1 = true; break;
        case 3: put4(d, g.u32_()); put4(d + 4, g.u32_()); h0 = h1 = true; break;
        case 4: c = ref(tab1); w16(d, g.u16()); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, g.u16()); T[d + 7] = u8(g.u8_()); h0 = true; break;
        case 5: c = ref(tab1); w16(d, g.u16()); w16(d + 2, g.u16()); T[d + 4] = u8(g.u8_()); w16(d + 5, r16(c)); T[d + 7] = T[c + 2]; h0 = h1 = true; break;
        case 6: a = ref(tab1); c = ref(tab1); w16(d, g.u16()); w16(d + 2, r16(a)); T[d + 4] = T[a + 2]; w16(d + 5, r16(c)); T[d + 7] = T[c + 2]; h0 = true; break;
        case 7: a = farRef(); w16(d, g.u16()); w16(d + 2, r16(a + 2)); cp4(d + 4, a + 4); h0 = h1 = true; break;
        case 8: a = ref(tab0); w16(d, r16(a)); w16(d + 2, g.u16()); put4(d + 4, g.u32_()); h1 = true; break;
        case 9: a = ref(tab0); c = ref(tab1); w16(d, r16(a)); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, g.u16()); T[d + 7] = u8(g.u8_()); h1 = true; break;
        case 10: a = ref(tab0); c = ref(tab1); w16(d, r16(a)); w16(d + 2, g.u16()); T[d + 4] = u8(g.u8_()); w16(d + 5, r16(c)); T[d + 7] = T[c + 2]; h1 = true; break;
        case 11: a = ref(tab0); c = ref(tab1); e = ref(tab1); w16(d, r16(a)); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, r16(e)); T[d + 7] = T[e + 2]; break;
        case 12: a = ref(tab0); c = farRef(); w16(d, r16(a)); w16(d + 2, r16(c + 2)); cp4(d + 4, c + 4); h1 = true; break;
        case 13: w16(d, r16(d - back)); w16(d + 2, g.u16()); put4(d + 4, g.u32_()); h1 = true; break;
        case 14: c = ref(tab1); w16(d, r16(d - back)); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, g.u16()); T[d + 7] = u8(g.u8_()); h1 = true; break;
        case 15: c = ref(tab1); w16(d, r16(d - back)); w16(d + 2, g.u16()); T[d + 4] = u8(g.u8_()); w16(d + 5, r16(c)); T[d + 7] = T[c + 2]; h1 = true; break;
        case 16: c = ref(tab1); e = ref(tab1); w16(d, r16(d - back)); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, r16(e)); T[d + 7] = T[e + 2]; break;
        case 17: { size_t v = back * (size_t(g.u16()) + 1); if (v > d) bad("DXV HQ: ссылка назад"); w16(d, r16(d - back)); w16(d + 2, r16(d - v + 2)); cp4(d + 4, d - v + 4); h1 = true; break; }
        default: break;
      }
      if (h0) tab0[hsh16(T, d)] = int32_t(d);
      if (h1) tab1[hsh24(T, d + 2)] = int32_t(d + 2);
    }
  } else { cp4(d, d - back); cp4(d + 4, d - (4 + offset)); s.st--; }
  s.d = d + 8;
}
inline void newTab(int32_t* t) { for (int i = 0; i < 256; i++) t[i] = -1; }
inline void hqYo(Rd& g, u8* T, size_t TN, std::vector<u8>& ops) {
  u32 opOff = g.u32_(), opSize = g.u32_(); long long start = g.p;
  if (opOff < 8 || (long long)opOff - 8 > g.left() || opSize > ops.size()) bad("DXV HQ: заголовок");
  g.p += opOff - 8; long long skip = opcodes(g, ops.data(), opSize); g.p = start;
  int32_t t0[256], t1[256]; newTab(t0); newTab(t1);
  u32 v = g.u32_(), vv = g.u32_();
  if (TN < 8) bad("DXV HQ: размер");
  T[0] = u8(v); T[1] = u8(v >> 8); T[2] = u8(v >> 16); T[3] = u8(v >> 24); T[4] = u8(vv); T[5] = u8(vv >> 8); T[6] = u8(vv >> 16); T[7] = u8(vv >> 24);
  t0[hsh16(T, 0)] = 0; t1[hsh24(T, 2)] = 2;
  St s; s.d = 8;
  while (s.d < TN) cgo(g, T, TN, ops.data(), opSize, s, t0, t1, 0);
  g.p = start + opOff + skip - 8;
}
inline void hqCocg(Rd& g, u8* T, size_t TN, std::vector<u8>& ops0, std::vector<u8>& ops1) {
  u32 opOff = g.u32_(), n0 = g.u32_(), n1 = g.u32_(); long long start = g.p;
  if (opOff < 12 || (long long)opOff - 12 > g.left() || n0 > ops0.size() || n1 > ops1.size()) bad("DXV HQ: заголовок");
  g.p += opOff - 12; long long k0 = opcodes(g, ops0.data(), n0), k1 = opcodes(g, ops1.data(), n1); g.p = start;
  if (TN < 16) bad("DXV HQ: размер");
  for (int i = 0; i < 16; i++) T[i] = u8(g.u8_());
  int32_t a0[256], a1[256], b0[256], b1[256]; newTab(a0); newTab(a1); newTab(b0); newTab(b1);
  a0[hsh16(T, 0)] = 0; a1[hsh24(T, 2)] = 2; b0[hsh16(T, 8)] = 8; b1[hsh24(T, 10)] = 10;
  St s0, s1; s0.d = 16; s1.d = 0;
  while (s0.d + 10 < TN) {
    cgo(g, T, TN, ops0.data(), n0, s0, a0, a1, 8); s1.d = s0.d;
    cgo(g, T, TN, ops1.data(), n1, s1, b0, b1, 8); s0.d = s1.d;
  }
  g.p = start - 12 + opOff + k0 + k1;
}
inline void dxvHQ(const u8* pkt, size_t n, int w, int h, bool y10, Tex& out) {
  int tw = al(w, 16), th = al(h, 4), cw = tw / 2, cBlocks = ((cw / 4) * th / 2) / 4, ch = (cBlocks + (cw / 4) - 1) / (cw / 4) * 4;
  out.fmt = y10 ? "yg10" : "ycg6"; out.tw = tw; out.th = th; out.cw = cw; out.ch = ch; out.premult = false;
  out.data.assign(y10 ? size_t(tw) * th : size_t(tw) * th / 2, 0);
  out.chroma.assign(size_t(cw / 4) * (ch / 4) * 16, 0);
  if (n < 12) bad("DXV HQ: кадр обрезан");
  if (pkt[6]) { size_t k = std::min(out.data.size(), n - 12); memcpy(out.data.data(), pkt + 12, k); return; }
  size_t nn = size_t(tw) * th;
  static thread_local std::vector<u8> O0, O1, O2, O3; static thread_local size_t on = 0;
  if (on != nn) { O0.assign(nn / 16, 0); O1.assign(nn / 32, 0); O2.assign(nn / 32, 0); O3.assign(nn / 16, 0); on = nn; }
  Rd g{pkt, n, 12};
  if (y10) hqCocg(g, out.data.data(), out.data.size(), O0, O3); else hqYo(g, out.data.data(), out.data.size(), O0);
  std::vector<u8> C0(size_t(cBlocks) * 16, 0);
  hqCocg(g, C0.data(), C0.size(), O1, O2);
  memcpy(out.chroma.data(), C0.data(), std::min(C0.size(), out.chroma.size()));
}

// ── HAP: секции «размер + тип», второе сжатие — snappy
inline size_t snappy(const u8* src, size_t p, size_t end, u8* out, size_t olen, size_t o) {
  size_t len = 0; int shift = 0; u32 b;
  do { if (p >= end || shift > 28) bad("snappy: длина"); b = src[p++]; len += size_t(b & 0x7f) << shift; shift += 7; } while (b & 0x80);
  if (o + len > olen) bad("snappy: за границей");
  size_t stop = o + len;
  while (p < end && o < stop) {
    u32 tag = src[p++], t = tag & 3;
    if (t == 0) {
      size_t l = tag >> 2;
      if (l >= 60) { size_t k = l - 59; l = 0; for (size_t i = 0; i < k; i++) { if (p >= end) bad("snappy: обрезан"); l |= size_t(src[p++]) << (8 * i); } }
      l += 1; if (o + l > olen || p + l > end) bad("snappy: за границей"); memcpy(out + o, src + p, l); p += l; o += l;
    } else {
      size_t l, off;
      if (t == 1) { if (p >= end) bad("snappy: обрезан"); l = ((tag >> 2) & 7) + 4; off = ((tag >> 5) << 8) | src[p++]; }
      else if (t == 2) { if (p + 2 > end) bad("snappy: обрезан"); l = (tag >> 2) + 1; off = src[p] | (src[p + 1] << 8); p += 2; }
      else { if (p + 4 > end) bad("snappy: обрезан"); l = (tag >> 2) + 1; off = rd32(src, p); p += 4; }
      if (off > o) bad("snappy: ссылка назад");
      size_t r = o - off;
      if (o + l > olen) bad("snappy: за границей");
      while (l--) out[o++] = out[r++];
    }
  }
  return o;
}
struct Sec { u32 type; size_t start, end; };
inline Sec section(const u8* b, size_t n, size_t p) {
  if (p + 4 > n) bad("HAP: секция обрезана");
  size_t size = b[p] | (b[p + 1] << 8) | (b[p + 2] << 16); u32 type = b[p + 3]; size_t hdr = 4;
  if (size == 0) { if (p + 8 > n) bad("HAP: секция обрезана"); size = rd32(b, p + 4); hdr = 8; }
  if (p + hdr + size > n) bad("HAP: секция обрезана");
  return {type, p + hdr, p + hdr + size};
}
inline const char* hapFmt(u32 t) { switch (t & 0x0f) { case 0x0b: return "dxt1"; case 0x0e: return "dxt5"; case 0x0f: return "ycocg"; case 0x01: return "bc4"; default: return nullptr; } }
inline std::string hapTexture(const u8* b, size_t n, const Sec& sec, int tw, int th, std::vector<u8>& out) {
  const char* fmt = hapFmt(sec.type); u32 comp = sec.type >> 4;
  if (!fmt) bad("HAP: этот вид текстуры не поддерживается");
  bool half = !strcmp(fmt, "dxt1") || !strcmp(fmt, "bc4");
  size_t size = size_t(tw) * th / (half ? 2 : 1); out.assign(size, 0);
  if (comp == 0x0a) memcpy(out.data(), b + sec.start, std::min(sec.end - sec.start, size));
  else if (comp == 0x0b) snappy(b, sec.start, sec.end, out.data(), size, 0);
  else if (comp == 0x0c) {
    Sec di = section(b, n, sec.start);
    const u8* comps = nullptr; size_t ncomps = 0; std::vector<u32> sizes, offs; bool hasOffs = false, hasSizes = false;
    for (size_t p = di.start; p < di.end;) {
      Sec s = section(b, n, p);
      if (s.type == 0x02) { comps = b + s.start; ncomps = s.end - s.start; }
      else if (s.type == 0x03) { hasSizes = true; for (size_t q = s.start; q + 4 <= s.end; q += 4) sizes.push_back(rd32(b, q)); }
      else if (s.type == 0x04) { hasOffs = true; for (size_t q = s.start; q + 4 <= s.end; q += 4) offs.push_back(rd32(b, q)); }
      p = s.end;
    }
    if (!comps || !hasSizes) bad("HAP: нет таблицы кусков");
    size_t src = di.end, o = 0;
    for (size_t i = 0; i < sizes.size(); i++) {
      size_t a = hasOffs && i < offs.size() ? di.end + offs[i] : src, e = a + sizes[i];
      if (e > n || e < a) bad("HAP: кусок за границей");
      if (i < ncomps && comps[i] == 0x0b) o = snappy(b, a, e, out.data(), size, o);
      else { if (o + sizes[i] > size) bad("HAP: кусок за границей"); memcpy(out.data() + o, b + a, sizes[i]); o += sizes[i]; }
      src = e;
    }
  } else bad("HAP: неизвестное сжатие");
  return fmt;
}
}  // namespace td

/** Кадр DXV → Tex (dxt1 | dxt5 | ycg6 | yg10). Бросает td::Bad при битом кадре. */
inline void dxv(const uint8_t* pkt, size_t n, int w, int h, Tex& out) {
  using namespace td;
  int tw = al(w, 16), th = al(h, 4);
  if (n < 8) bad("DXV: кадр обрезан");
  u32 tag = rd32(pkt, 0); size_t p = 4; std::string fmt; bool raw = false, lz = false;
  char s[5] = {char(pkt[3]), char(pkt[2]), char(pkt[1]), char(pkt[0]), 0};
  if (!strcmp(s, "DXT1")) fmt = "dxt1"; else if (!strcmp(s, "DXT5")) fmt = "dxt5";
  else if (!strcmp(s, "YCG6") || !strcmp(s, "YG10")) { dxvHQ(pkt, n, w, h, !strcmp(s, "YG10"), out); return; }
  else {
    u32 old = tag >> 24; int vmaj = int(old & 0x0f) - 1;
    if (old & 0x80) raw = true; else lz = true;
    if (old & 0x40) fmt = "dxt5"; else if ((old & 0x20) || vmaj == 1) fmt = "dxt1"; else bad("DXV: неизвестный вариант");
  }
  if (!lz && !raw) { raw = !!pkt[6]; p = 12; }
  out.fmt = fmt; out.tw = tw; out.th = th; out.premult = false; out.chroma.clear(); out.alpha.clear();
  out.data.assign(size_t(tw) * th / (fmt == "dxt1" ? 2 : 1), 0);
  if (raw) { if (p < n) memcpy(out.data.data(), pkt + p, std::min(out.data.size(), n - p)); }
  else if (lz) lzf(pkt, n, p, out.data.data(), out.data.size());
  else if (fmt == "dxt1") dxvDxt1(pkt, n, p, out.data.data(), out.data.size());
  else dxvDxt5(pkt, n, p, out.data.data(), out.data.size());
}

/** Кадр HAP → Tex (dxt1 | dxt5 | ycocg | bc4 | ycocg+a) */
inline void hap(const uint8_t* pkt, size_t n, int w, int h, Tex& out) {
  using namespace td;
  int tw = al(w, 4), th = al(h, 4);
  Sec top = section(pkt, n, 0);
  out.tw = tw; out.th = th; out.premult = false; out.chroma.clear(); out.alpha.clear();
  if ((top.type & 0x0f) == 0x0d) {
    Sec a = section(pkt, n, top.start), b2 = section(pkt, n, a.end);
    std::string f = hapTexture(pkt, n, a, tw, th, out.data);
    hapTexture(pkt, n, b2, tw, th, out.alpha);
    out.fmt = f == "ycocg" ? "ycocg+a" : f;
    return;
  }
  out.fmt = hapTexture(pkt, n, top, tw, th, out.data);
}

inline bool decode(const std::string& fourcc, const uint8_t* pkt, size_t n, int w, int h, Tex& out, std::string* err = nullptr) {
  try {
    if (fourcc == "DXD3" || fourcc == "DXDI") dxv(pkt, n, w, h, out);
    else if (fourcc.size() == 4 && fourcc.compare(0, 3, "Hap") == 0) hap(pkt, n, w, h, out);
    else { if (err) *err = "кодек не DXV/HAP"; return false; }
    return true;
  } catch (const std::exception& e) { if (err) *err = e.what(); return false; }
}

}  // namespace ms
