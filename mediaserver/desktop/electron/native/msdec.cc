// Медиасервер — распаковка DXV/HAP на C++ для фоновых потоков программы (замена распаковки на JS).
//  • Один кэш клипов на весь процесс: клип, который помещается в бюджет, хранится в памяти один раз —
//    для всех потоков распаковки и всех слоёв с этим клипом. Со второго круга диск не нужен.
//  • Чтение наперёд: у каждого открытого клипа свой фоновый поток, он заранее читает с диска кадры,
//    которые скоро попросят (вперёд или назад — по тому, как идут запросы). Запрос кадра почти никогда не ждёт диск.
//  • Распаковка — core/texdec.hpp (сверена с JS байт в байт), результат — в том же виде, что у JS.
// Работает в Windows, Mac и Linux: здесь нет ничего, кроме файлов и потоков.
#include <napi.h>
#include "core/file.hpp"
#include "core/mov.hpp"
#include "core/texdec.hpp"
#include <atomic>
#include <climits>
#include <cstdlib>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace {

using Pk = std::shared_ptr<const std::vector<uint8_t>>;
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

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
} G;

std::shared_ptr<Clip> clipFor(const std::string& key, size_t total, size_t budget) {
  if (!budget || total > budget) return nullptr;  // длинный клип не кэшируем: он вытеснял бы сам себя
  std::lock_guard<std::mutex> l(G.m);
  for (auto it = G.clips.begin(); it != G.clips.end();) it = it->second.expired() ? G.clips.erase(it) : std::next(it);
  auto& w = G.clips[key];
  if (auto c = w.lock()) return c;
  auto c = std::shared_ptr<Clip>(new Clip, [](Clip* p) { G.used -= p->bytes; delete p; });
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
    if (G.used + p->size() > budget * 3 / 2 + (64u << 20)) return;  // общий потолок памяти на все клипы
    clip->pk.emplace(i, p);
    clip->bytes += p->size();
    G.used += p->size();
  }
  Pk readDisk(const ms::File& file, uint32_t i) {
    auto v = std::make_shared<std::vector<uint8_t>>(ix.sizes[i]);
    if (!file.read(ix.offs[i], v->data(), v->size())) return nullptr;
    return v;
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

void finalize(Napi::Env, Dec* d) { delete d; }

Napi::Value Open(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  if (info.Length() < 1 || !info[0].IsString()) { Napi::TypeError::New(env, "open(path, cacheBytes)").ThrowAsJavaScriptException(); return env.Null(); }
  std::string path = info[0].As<Napi::String>().Utf8Value();
  double budget = info.Length() > 1 && info[1].IsNumber() ? info[1].As<Napi::Number>().DoubleValue() : 0;
  int workers = info.Length() > 2 && info[2].IsNumber() ? info[2].As<Napi::Number>().Int32Value() : 1;
  auto d = std::make_unique<Dec>();
  std::string err;
  if (!ms::movIndex(path, d->ix, &err)) { Napi::Error::New(env, "Медиасервер: " + err).ThrowAsJavaScriptException(); return env.Null(); }
  if (!d->ix.gpu || !d->ix.count()) { Napi::Error::New(env, "Медиасервер: клип не DXV/HAP").ThrowAsJavaScriptException(); return env.Null(); }
  if (!d->f.open(path) || !d->fa.open(path)) { Napi::Error::New(env, "Медиасервер: файл не открывается").ThrowAsJavaScriptException(); return env.Null(); }
  for (auto s : d->ix.sizes) d->total += s;
  d->budget = size_t(budget > 0 ? budget : 0);
  d->workers = std::max(1, std::min(16, workers));
  d->key = path;
  d->clip = clipFor(path, d->total, d->budget);
  Dec* raw = d.release();
  raw->th = std::thread([raw] { raw->loop(); });
  Napi::Object o = Napi::Object::New(env);
  o.Set("h", Napi::External<Dec>::New(env, raw, finalize));
  o.Set("fourcc", raw->ix.fourcc);
  o.Set("w", raw->ix.w);
  o.Set("h0", raw->ix.h);
  o.Set("fps", raw->ix.fps);
  o.Set("count", double(raw->ix.count()));
  o.Set("bytes", double(raw->total));
  o.Set("cache", raw->clip != nullptr);
  return o;
}

Dec* handle(const Napi::CallbackInfo& info) {
  if (info.Length() < 1 || !info[0].IsExternal()) return nullptr;
  return info[0].As<Napi::External<Dec>>().Data();
}

Napi::Uint8Array copyOut(Napi::Env env, const std::vector<uint8_t>& v) {
  auto ab = Napi::ArrayBuffer::New(env, v.size());
  if (!v.empty()) memcpy(ab.Data(), v.data(), v.size());
  return Napi::Uint8Array::New(env, v.size(), ab, 0);
}

// get(h, i0, n, step) → { frames: [{i, fmt, data, chroma?, alpha?, tw, th, cw?, ch?, premult}], st }
Napi::Value Get(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  Dec* d = handle(info);
  if (!d) { Napi::TypeError::New(env, "get(h, i0, n, step)").ThrowAsJavaScriptException(); return env.Null(); }
  if (d->stop) { Napi::Error::New(env, "Медиасервер: клип закрыт").ThrowAsJavaScriptException(); return env.Null(); }
  long long N = (long long)d->ix.count();
  long long i0 = info.Length() > 1 ? (long long)info[1].As<Napi::Number>().DoubleValue() : 0;
  int n = info.Length() > 2 ? info[2].As<Napi::Number>().Int32Value() : 1;
  int st0 = info.Length() > 3 ? info[3].As<Napi::Number>().Int32Value() : 1;
  i0 = std::max(0LL, std::min(N - 1, i0));
  n = std::max(1, std::min(64, n));
  int step = st0 < 0 ? std::min(-1, st0) : std::max(1, st0 ? st0 : 1);
  double rms = 0, dms = 0, rb = 0, hit = 0, ah = 0;
  Napi::Array frames = Napi::Array::New(env);
  uint32_t out = 0;
  for (long long k = 0, i = i0; k < n && i >= 0 && i < N; k++, i += step) {
    uint32_t fi = uint32_t(i);
    Pk p = d->cached(fi);
    if (p) hit++;
    else {
      { std::lock_guard<std::mutex> l(d->m);
        auto it = d->ahead.find(fi);
        if (it != d->ahead.end()) { p = it->second; d->aheadBytes -= p->size(); d->ahead.erase(it); ah++; rb += p->size(); } }
      if (!p) {
        double t = nowMs();
        p = d->readDisk(d->f, fi);
        rms += nowMs() - t;
        if (!p) { Napi::Error::New(env, "Медиасервер: не прочитан кадр " + std::to_string(fi)).ThrowAsJavaScriptException(); return env.Null(); }
        rb += p->size();
        d->keep(fi, p);
      }
    }
    ms::Tex t;
    std::string err;
    double t0 = nowMs();
    bool ok = ms::decode(d->ix.fourcc, p->data(), p->size(), d->ix.w, d->ix.h, t, &err);
    dms += nowMs() - t0;
    if (!ok) { Napi::Error::New(env, err).ThrowAsJavaScriptException(); return env.Null(); }
    Napi::Object o = Napi::Object::New(env);
    o.Set("i", double(fi));
    o.Set("fmt", t.fmt);
    o.Set("data", copyOut(env, t.data));
    if (!t.chroma.empty()) { o.Set("chroma", copyOut(env, t.chroma)); o.Set("cw", t.cw); o.Set("ch", t.ch); }
    if (!t.alpha.empty()) o.Set("alpha", copyOut(env, t.alpha));
    o.Set("tw", t.tw);
    o.Set("th", t.th);
    o.Set("premult", false);
    frames.Set(out++, o);
  }
  d->plan(i0, n, step);
  Napi::Object st = Napi::Object::New(env);
  st.Set("rb", rb); st.Set("rms", rms); st.Set("dms", dms); st.Set("hit", hit); st.Set("ahead", ah); st.Set("native", true);
  Napi::Object r = Napi::Object::New(env);
  r.Set("frames", frames);
  r.Set("st", st);
  size_t cb = 0;
  if (d->clip) { std::lock_guard<std::mutex> l(d->clip->m); cb = d->clip->bytes; }
  r.Set("cached", double(cb));
  return r;
}

// decodePacket(fourcc, bytes, w, h) → кадр, как в get (для проверок и для кадров не из файла)
Napi::Value DecodePacket(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  if (info.Length() < 4 || !info[0].IsString() || !info[1].IsTypedArray()) { Napi::TypeError::New(env, "decodePacket(fourcc, bytes, w, h)").ThrowAsJavaScriptException(); return env.Null(); }
  auto a = info[1].As<Napi::Uint8Array>();
  ms::Tex t;
  std::string err;
  if (!ms::decode(info[0].As<Napi::String>().Utf8Value(), a.Data(), a.ByteLength(), info[2].As<Napi::Number>().Int32Value(), info[3].As<Napi::Number>().Int32Value(), t, &err)) {
    Napi::Error::New(env, err).ThrowAsJavaScriptException();
    return env.Null();
  }
  Napi::Object o = Napi::Object::New(env);
  o.Set("fmt", t.fmt);
  o.Set("data", copyOut(env, t.data));
  if (!t.chroma.empty()) { o.Set("chroma", copyOut(env, t.chroma)); o.Set("cw", t.cw); o.Set("ch", t.ch); }
  if (!t.alpha.empty()) o.Set("alpha", copyOut(env, t.alpha));
  o.Set("tw", t.tw);
  o.Set("th", t.th);
  return o;
}

Napi::Value Close(const Napi::CallbackInfo& info) {
  if (Dec* d = handle(info)) {
    d->shutdown();
    d->f.close();
    d->fa.close();
    std::lock_guard<std::mutex> l(d->m);
    d->ahead.clear();
    d->aheadBytes = 0;
    d->clip.reset();  // память клипа освобождается сразу, когда его больше никто не играет
  }
  return info.Env().Undefined();
}

Napi::Value Stats(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  Napi::Object o = Napi::Object::New(env);
  o.Set("cacheBytes", double(G.used.load()));
  if (Dec* d = handle(info)) {
    o.Set("aheadReads", double(d->aheadReads.load()));
    o.Set("aheadBytesRead", double(d->aheadBytesRead.load()));
    std::lock_guard<std::mutex> l(d->m);
    o.Set("aheadNow", double(d->ahead.size()));
  }
  return o;
}

// Проверка без файлов: известный кадр HAP (несжатый DXT1 4×4) → тот же байт на выходе
Napi::Value SelfTest(const Napi::CallbackInfo& info) {
  Napi::Env env = info.Env();
  uint8_t pk[12] = {8, 0, 0, 0xAB, 1, 2, 3, 4, 5, 6, 7, 8};
  ms::Tex t;
  std::string err;
  bool ok = ms::decode("Hap1", pk, sizeof pk, 4, 4, t, &err) && t.fmt == "dxt1" && t.data.size() == 8 && t.data[0] == 1 && t.data[7] == 8;
  Napi::Object o = Napi::Object::New(env);
  o.Set("ok", ok);
  o.Set("err", err);
  o.Set("threads", double(std::thread::hardware_concurrency()));
  return o;
}

Napi::Object Init(Napi::Env env, Napi::Object exports) {
  exports.Set("open", Napi::Function::New(env, Open));
  exports.Set("get", Napi::Function::New(env, Get));
  exports.Set("close", Napi::Function::New(env, Close));
  exports.Set("decodePacket", Napi::Function::New(env, DecodePacket));
  exports.Set("stats", Napi::Function::New(env, Stats));
  exports.Set("selftest", Napi::Function::New(env, SelfTest));
  exports.Set("version", "1");
  return exports;
}

}  // namespace

NODE_API_MODULE(msdec, Init)
