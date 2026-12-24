// Сверка распаковщика C++ с JS (texdec.js): файл MOV или набор пакетов → по строке на кадр: формат и хеш или ERR
#include "../core/mov.hpp"
#include "../core/texdec.hpp"
#include <cstdio>
#include <fstream>
#include <iostream>
static uint64_t fnv(const std::vector<uint8_t>& v, uint64_t h = 1469598103934665603ull) { for (uint8_t c : v) { h ^= c; h *= 1099511628211ull; } return h; }
static void line(size_t i, bool ok, const ms::Tex& t) {
  if (!ok) { printf("%zu ERR\n", i); return; }
  uint64_t h = fnv(t.data); h = fnv(t.chroma, h); h = fnv(t.alpha, h);
  printf("%zu %s %d %d %016llx\n", i, t.fmt.c_str(), t.tw, t.th, (unsigned long long)h);
}
int main(int argc, char** argv) {
  std::string mode = argv[1];
  if (mode == "file") {
    ms::MovIndex ix; std::string err;
    if (!ms::movIndex(argv[2], ix, &err)) { printf("INDEX ERR %s\n", err.c_str()); return 1; }
    size_t mx = argc > 3 ? atoi(argv[3]) : ix.count();
    fprintf(stderr, "%s %dx%d fps %.3f frames %zu\n", ix.fourcc.c_str(), ix.w, ix.h, ix.fps, ix.count());
    printf("INDEX %s %d %d %zu\n", ix.fourcc.c_str(), ix.w, ix.h, ix.count());
    FILE* f = fopen(argv[2], "rb");
    for (size_t i = 0; i < ix.count() && i < mx; i++) {
      std::vector<uint8_t> pk(ix.sizes[i]); fseeko(f, ix.offs[i], SEEK_SET); fread(pk.data(), 1, pk.size(), f);
      ms::Tex t; bool ok = ms::decode(ix.fourcc, pk.data(), pk.size(), ix.w, ix.h, t); line(i, ok, t);
    }
    fclose(f);
  } else {  // pk <file> <fourcc> <w> <h>
    std::ifstream in(argv[2], std::ios::binary); std::string fc = argv[3]; int w = atoi(argv[4]), h = atoi(argv[5]);
    for (size_t i = 0;; i++) {
      uint32_t n; if (!in.read((char*)&n, 4)) break;
      std::vector<uint8_t> pk(n); in.read((char*)pk.data(), n);
      ms::Tex t; bool ok = ms::decode(fc, pk.data(), pk.size(), w, h, t); line(i, ok, t);
    }
  }
}
