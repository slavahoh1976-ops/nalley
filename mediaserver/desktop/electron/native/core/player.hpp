// Медиасервер — открытый клип DXV/HAP: индекс кадров, чтение наперёд в своём потоке, общий кэш клипов на процесс.
// Общий для распаковщика программы (msdec.node) и движка (msout.node).
#pragma once
#include "file.hpp"
#include "mov.hpp"
#include "texdec.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace ms {

using Pk = std::shared_ptr<const std::vector<uint8_t>>;
inline double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// ── общий кэш клипов
struct Clip {
  std::mutex m;
  std::unordered_map<uint32_t, Pk> pk;
  size_t bytes = 0, total = 0;
};
struct Cache {
  std::mutex m;
  std::map<std::string, std::weak_ptr<Clip>> clips;
  std::atomic<size_t> used{0};
};
inline Cache& CC() { static Cache c; return c; }

inline std::shared_ptr<Clip> clipFor(const std::string& key, size_t total, size_t budget) {
  if (!budget || total > budget) return nullptr;  // длинный клип не кэшируем: он вытеснял бы сам себя
  std::lock_guard<std::mutex> l(CC().m);
  for (auto it = CC().clips.begin(); it != CC().clips.end();) it = it->second.expired() ? CC().clips.erase(it) : std::next(it);
  auto& w = CC().clips[key];
  if (auto c = w.lock()) return c;
  auto c = std::shared_ptr<Clip>(new Clip, [](Clip* p) { CC().used -= p->bytes; delete p; });
  c->total = total;
  w = c;
  return c;
}

// ── открытый клип
struct Dec {
  ms::MovIndex ix;
  std::string key;
  ms::File f, fa;  // свой дескриптор у запросов и у чтения наперёд
  std::shared_ptr<Clip> clip;
  size_t budget = 0, total = 0;
  // чтение наперёд
  std::thread th;
  std::mutex m;
  std::condition_variable cv;
  bool stop = false;
  std::deque<uint32_t> want;
  std::unordered_map<uint32_t, Pk> ahead;
  size_t aheadBytes = 0;
  static constexpr size_t kAheadMax = 192u << 20;
  int workers = 1;  // столько потоков распаковки берут пачки по очереди: следующая пачка этого потока — через workers пачек
  // статистика для подвала программы
  std::atomic<uint64_t> aheadReads{0}, aheadBytesRead{0};

  ~Dec() { shutdown(); }
  void shutdown() {
    { std::lock_guard<std::mutex> l(m); stop = true; }
    cv.notify_all();
    if (th.joinable()) th.join();
  }
  Pk cached(uint32_t i) {
    if (!clip) return nullptr;
    std::lock_guard<std::mutex> l(clip->m);
    auto it = clip->pk.find(i);
    return it == clip->pk.end() ? nullptr : it->second;
  }
  void keep(uint32_t i, const Pk& p) {
    if (!clip) return;
    std::lock_guard<std::mutex> l(clip->m);
    if (clip->pk.count(i)) return;
    if (CC().used + p->size() > budget * 3 / 2 + (64u << 20)) return;  // общий потолок памяти на все клипы
    clip->pk.emplace(i, p);
    clip->bytes += p->size();
    CC().used += p->size();
  }
  Pk readDisk(const ms::File& file, uint32_t i) {
    auto v = std::make_shared<std::vector<uint8_t>>(ix.sizes[i]);
    if (!file.read(ix.offs[i], v->data(), v->size())) return nullptr;
    return v;
  }
  struct PkStat { double rb = 0, rms = 0, hit = 0, ahead = 0; };
  /** Сжатый кадр i: из памяти клипа, из прочитанного наперёд или с диска (nullptr — не прочитан). */
  Pk packet(uint32_t i, PkStat& st) {
    if (Pk p = cached(i)) { st.hit++; return p; }
    {
      std::lock_guard<std::mutex> l(m);
      auto it = ahead.find(i);
      if (it != ahead.end()) { Pk p = it->second; aheadBytes -= p->size(); ahead.erase(it); st.ahead++; st.rb += p->size(); return p; }
    }
    double t = nowMs();
    Pk p = readDisk(f, i);
    st.rms += nowMs() - t;
    if (p) { st.rb += p->size(); keep(i, p); }
    return p;
  }
  /** Открыть клип: false — не DXV/HAP или файл не читается (причина — в err). */
  bool open(const std::string& path, size_t cacheBytes, int nWorkers, std::string& err) {
    if (!movIndex(path, ix, &err)) return false;
    if (!ix.gpu || !ix.count()) { err = "клип не DXV/HAP"; return false; }
    if (!f.open(path) || !fa.open(path)) { err = "файл не открывается"; return false; }
    for (auto s : ix.sizes) total += s;
    budget = cacheBytes;
    workers = std::max(1, std::min(16, nWorkers));
    key = path;
    clip = clipFor(path, total, budget);
    th = std::thread([this] { loop(); });
    return true;
  }
  void close() {
    shutdown();
    f.close();
    fa.close();
    std::lock_guard<std::mutex> l(m);
    ahead.clear();
    aheadBytes = 0;
    clip.reset();
  }
  void loop() {
    for (;;) {
      uint32_t i;
      {
        std::unique_lock<std::mutex> l(m);
        cv.wait(l, [&] { return stop || !want.empty(); });
        if (stop) return;
        i = want.front();
        want.pop_front();
        if (ahead.count(i) || aheadBytes + ix.sizes[i] > kAheadMax) continue;
      }
      if (cached(i)) continue;
      Pk p = readDisk(fa, i);
      if (!p) continue;
      aheadReads++;
      aheadBytesRead += p->size();
      keep(i, p);
      std::lock_guard<std::mutex> l(m);
      if (!ahead.count(i)) { ahead.emplace(i, p); aheadBytes += p->size(); }
    }
  }
  // следующий запрос — по шагу между прошлыми запросами (у каждого потока распаковки свой шаг)
  void plan(long long i0, int n, int step) {
    long long stride = (long long)n * step * workers;
    std::unordered_set<uint32_t> keepSet;
    std::deque<uint32_t> w;
    for (int b = 1; b <= 3; b++)
      for (int k = 0; k < n; k++) {
        long long i = i0 + stride * b + (long long)k * step;
        if (i < 0 || i >= (long long)ix.count()) continue;
        keepSet.insert(uint32_t(i));
        w.push_back(uint32_t(i));
      }
    std::lock_guard<std::mutex> l(m);
    for (auto it = ahead.begin(); it != ahead.end();)  // прочитанное наперёд, но уже не нужное (перемотка) — долой
      if (!keepSet.count(it->first)) { aheadBytes -= it->second->size(); it = ahead.erase(it); } else ++it;
    want.swap(w);
    cv.notify_one();
  }
};

}  // namespace ms
