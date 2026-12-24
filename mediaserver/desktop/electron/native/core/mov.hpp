// Медиасервер — разбор MOV/MP4: дорожка видео, fourcc, размер, частота, таблица кадров (смещение + размер).
// Порт movIndex из vlp/engine/dxvpost.js. Читает только «шапку» файла (moov), кадры не трогает.
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace ms {

struct MovIndex {
  std::string fourcc;
  bool gpu = false;              // DXV / HAP — распаковывает наш движок
  int w = 0, h = 0;
  double fps = 0;
  std::vector<uint32_t> sizes;
  std::vector<uint64_t> offs;
  size_t count() const { return sizes.size(); }
};

namespace detail {
inline uint32_t be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
inline uint16_t be16(const uint8_t* p) { return uint16_t((p[0] << 8) | p[1]); }
inline uint64_t be64(const uint8_t* p) { return (uint64_t(be32(p)) << 32) | be32(p + 4); }
struct Atom { std::string type; size_t start, hdr, end; };
inline std::vector<Atom> readAtoms(const std::vector<uint8_t>& b, size_t start, size_t end) {
  std::vector<Atom> out; size_t p = start;
  while (p + 8 <= end) {
    uint64_t size = be32(&b[p]); size_t hdr = 8;
    std::string type((const char*)&b[p + 4], 4);
    if (size == 1) { if (p + 16 > end) break; size = be64(&b[p + 8]); hdr = 16; } else if (size == 0) size = end - p;
    if (size < hdr || p + size > end) break;
    out.push_back({type, p, hdr, size_t(p + size)});
    p += size_t(size);
  }
  return out;
}
inline bool isCont(const std::string& t) { return t == "moov" || t == "trak" || t == "mdia" || t == "minf" || t == "stbl" || t == "edts" || t == "dinf" || t == "udta"; }
inline const Atom* find(const std::vector<Atom>& a, const char* t) { for (auto& x : a) if (x.type == t) return &x; return nullptr; }
}  // namespace detail

inline bool movIndex(const std::string& file, MovIndex& ix, std::string* err = nullptr) {
  using namespace detail;
  FILE* f = nullptr;
#ifdef _WIN32
  { int n = MultiByteToWideChar(CP_UTF8, 0, file.c_str(), -1, nullptr, 0); std::wstring w(n > 0 ? n : 1, L'\0'); if (n > 0) MultiByteToWideChar(CP_UTF8, 0, file.c_str(), -1, &w[0], n); f = _wfopen(w.c_str(), L"rb"); }
#else
  f = fopen(file.c_str(), "rb");
#endif
  if (!f) { if (err) *err = "файл не открылся"; return false; }
  struct Closer { FILE* f; ~Closer() { fclose(f); } } closer{f};
#ifdef _WIN32
  _fseeki64(f, 0, SEEK_END); uint64_t fsz = (uint64_t)_ftelli64(f);
#else
  fseeko(f, 0, SEEK_END); uint64_t fsz = (uint64_t)ftello(f);
#endif
  auto seek = [&](uint64_t p) {
#ifdef _WIN32
    _fseeki64(f, (long long)p, SEEK_SET);
#else
    fseeko(f, (off_t)p, SEEK_SET);
#endif
  };
  // верхние атомы — по файлу (mdat может быть огромным)
  uint64_t p = 0, mStart = 0, mEnd = 0; size_t mHdr = 0;
  while (p + 8 <= fsz) {
    uint8_t h[16] = {0}; seek(p); size_t got = fread(h, 1, 16, f); if (got < 8) break;
    uint64_t size = be32(h); size_t hdr = 8; std::string type((const char*)h + 4, 4);
    if (size == 1) { size = be64(h + 8); hdr = 16; } else if (size == 0) size = fsz - p;
    if (size < hdr) break;
    if (type == "moov") { mStart = p; mEnd = p + size; mHdr = hdr; break; }
    p += size;
  }
  if (!mEnd || mEnd > fsz || mEnd - mStart > (1ull << 31)) { if (err) *err = "нет moov"; return false; }
  std::vector<uint8_t> buf(size_t(mEnd - mStart));
  seek(mStart); if (fread(buf.data(), 1, buf.size(), f) != buf.size()) { if (err) *err = "moov обрезан"; return false; }
  for (auto& t : readAtoms(buf, mHdr, buf.size())) {
    if (t.type != "trak") continue;
    Atom stblA{}, stsdA{}, mdhdA{}; const Atom *stbl = nullptr, *stsd = nullptr, *mdhd = nullptr; bool video = false;
    std::vector<Atom> stack = {t};
    while (!stack.empty()) {
      Atom a = stack.back(); stack.pop_back();
      for (auto& k : readAtoms(buf, a.start + a.hdr, a.end)) {
        if (k.type == "stbl") { stblA = k; stbl = &stblA; }
        if (k.type == "stsd") { stsdA = k; stsd = &stsdA; }
        if (k.type == "mdhd") { mdhdA = k; mdhd = &mdhdA; }
        if (k.type == "hdlr" && k.start + k.hdr + 12 <= buf.size() && std::string((const char*)&buf[k.start + k.hdr + 8], 4) == "vide") video = true;
        if (isCont(k.type)) stack.push_back(k);
      }
    }
    if (!video || !stbl || !stsd) continue;
    size_t e = stsd->start + stsd->hdr + 8;
    if (e + 8 + 28 > buf.size()) { if (err) *err = "stsd"; return false; }
    ix.fourcc.assign((const char*)&buf[e + 4], 4);
    const std::string& fc = ix.fourcc;
    ix.gpu = fc == "DXD3" || fc == "DXDI" || fc == "Hap1" || fc == "Hap5" || fc == "HapY" || fc == "HapM" || fc == "HapA";
    if (!ix.gpu) return true;
    ix.w = be16(&buf[e + 8 + 24]); ix.h = be16(&buf[e + 8 + 26]);
    auto kids = readAtoms(buf, stbl->start + stbl->hdr, stbl->end);
    const Atom* stts = find(kids, "stts");
    if (mdhd && stts) {
      uint8_t v = buf[mdhd->start + mdhd->hdr];
      uint32_t ts = be32(&buf[mdhd->start + mdhd->hdr + (v == 1 ? 20 : 12)]), d0 = be32(&buf[stts->start + stts->hdr + 12]);
      if (ts && d0) ix.fps = double(ts) / d0;
    }
    const Atom *stsz = find(kids, "stsz"), *stsc = find(kids, "stsc"), *stco = find(kids, "stco");
    if (!stco) stco = find(kids, "co64");
    if (!stsz || !stsc || !stco) { if (err) *err = "нет таблицы кадров"; return false; }
    size_t q = stsz->start + stsz->hdr + 4;
    uint32_t fixed = be32(&buf[q]), count = be32(&buf[q + 4]); q += 8;
    if (q + (fixed ? 0 : size_t(count) * 4) > buf.size()) { if (err) *err = "stsz"; return false; }
    ix.sizes.resize(count);
    for (uint32_t i = 0; i < count; i++) ix.sizes[i] = fixed ? fixed : be32(&buf[q + size_t(i) * 4]);
    q = stsc->start + stsc->hdr + 4;
    uint32_t nsc = be32(&buf[q]); q += 4;
    std::vector<std::pair<uint32_t, uint32_t>> sc(nsc);
    for (uint32_t i = 0; i < nsc; i++) sc[i] = {be32(&buf[q + size_t(i) * 12]), be32(&buf[q + size_t(i) * 12 + 4])};
    q = stco->start + stco->hdr + 4;
    uint32_t nco = be32(&buf[q]); q += 4;
    bool c64 = stco->type == "co64";
    ix.offs.clear(); ix.offs.reserve(count);
    size_t s = 0;
    for (uint32_t c = 0; c < nco && !sc.empty(); c++) {
      uint32_t per = sc[0].second;
      for (auto& fn : sc) if (c + 1 >= fn.first) per = fn.second;
      uint64_t o = c64 ? be64(&buf[q + size_t(c) * 8]) : be32(&buf[q + size_t(c) * 4]);
      for (uint32_t k = 0; k < per && s < ix.sizes.size(); k++, s++) { ix.offs.push_back(o); o += ix.sizes[s]; }
    }
    ix.sizes.resize(ix.offs.size());
    return true;
  }
  if (err) *err = "нет видеодорожки";
  return false;
}

}  // namespace ms
