// Медиасервер — ядро движка воспроизведения (без видеокарты): часы, слои, выбор кадра, распаковка наперёд.
//  • Одни часы на все слои: позиция слоя = позиция в момент запуска + (сейчас − момент запуска) × скорость.
//    Слои, запущенные одной командой, получают один и тот же момент запуска — идут кадр в кадр.
//  • Смена скорости не сбивает клип: позиция пересчитывается от текущей (как в программе).
//  • У каждого слоя свой поток распаковки: он заранее готовит кадры, которые понадобятся в ближайшие такты
//    (с учётом скорости и направления), читая их через чтение наперёд и общий кэш клипов (player.hpp).
//  • Такт движка берёт для каждого слоя кадр своего времени. Не готов — остаётся прошлый кадр, это считается опозданием.
#pragma once
#include <atomic>
#include "player.hpp"
#include "fxitem.hpp"
#include "audio.hpp"
#ifdef _WIN32
#include "vdec.hpp"
#include "ndi.hpp"
#endif
#include <cmath>
#include <functional>
#include <set>

namespace ms {

struct LayerCfg {
  int cap = -1;  // kind 5: источник — снимок № cap (−2 — прошлый кадр композиции)
  bool hasTf = false, tfComp = false; float tf[3][10] = {};  // положение слоя числами (композиция, слой, клип): tx ty ax ay rot sc scw sch rx ry — движок строит матрицу сам
  std::vector<ParAnim> an;
  int fadeDir = 0, fadeCurve = 0 /*0 — линейно (1.0.x), 1 — мягко (медленно в начале и в конце)*/; double fadeT0 = 0, fadeDur = 0;  // наплыв по часам движка: +1 — появление, −1 — уход; начало и длительность, с
  float alphaAt(double t) const { if (!fadeDir || fadeDur <= 0) return alpha; double k = (t - fadeT0) / fadeDur; k = k < 0 ? 0 : k > 1 ? 1 : k; if (fadeCurve) k = k * k * (3 - 2 * k); return float(alpha * (fadeDir > 0 ? k : 1 - k)); }
  int id = 0;
  std::string path;
  bool play = true;
  bool setPos = false;   // true — поставить позицию pos (запуск, перемотка); false — продолжать по часам
  double pos = 0;        // секунды
  double rate = 1;       // скорость, < 0 — назад
  int loop = 0;          // 0 — по кругу, 1 — один раз (стоп на краю), 2 — туда-обратно
  Trim trim;             // обрезка клипа: начало, конец, вырезы (секунды файла)
  float inv[6] = {1, 0, 0, 1, 0, 0};  // обратная матрица слоя (как DOMMatrix)
  float q[4] = {0, 0, 1, 1};          // прямоугольник клипа в координатах слоя
  float alpha = 1;
  int bm = 0;            // режим наложения 0..5
  std::vector<FxItem> fx;  // эффекты: клип кладётся в кадр композиции, цепочка, потом — с матрицей слоя на весь кадр
  int kind = 0;          // 0 — клип DXV/HAP; 1 — картинка (path); 2 — генератор шейдером (gen); 3 — генератор картинкой (присылает программа)
  std::string gen;
  float gP[8] = {0}, gC0[4] = {0}, gC1[4] = {0};
  int sw = 0, sh = 0;    // размер источника (картинка, генератор, видео)
  double vfps = 0; int vcount = 0; bool valpha = false; std::string vpre;  // видео (вид 4): частота, число кадров, альфа; vpre — ключи декодера до -i (альфа VP9: «-c:v libvpx-vp9 »)
  float scrSp = 0, scrPer = 0;  // бегущая строка (вид 3): скорость, px/с (знак — направление), и период полосы, px; движок крутит её сам
};

struct ELayer {
  LayerCfg cfg;
  Dec dec;
  double fps = 25;
  int count = 0, vw = 0, vh = 0;
  // часы
  double pos0 = 0, t0 = 0, rate = 1;
  std::atomic<bool> armed{true};  // видео ffmpeg: false — ждём первый кадр, часы стоят (старт без рывка)
  bool play = true;
  // распаковка
  std::thread th;
  std::mutex m;
  std::condition_variable cv, rdy;  // cv — работа потоку распаковки; rdy — кадр готов (такт может его коротко подождать)
  bool stop = false;
  std::vector<int> want;
  std::map<int, std::shared_ptr<const Tex>> ready;
  std::string err;
  // показ
  int shown = -1;
  std::atomic<uint64_t> late{0}, changes{0}, decN{0};
  std::atomic<double> decMs{0};
  struct Hist { double t; int want, shown; };
  std::deque<Hist> hist;  // последние такты (для проверок)
#ifdef _WIN32
  std::unique_ptr<VDec> vd;  // видео не DXV/HAP (вид 4)
  std::unique_ptr<ndi::Recv> nr;  // приём NDI (вид 7)
  std::shared_ptr<const VFrame> vlast;
#endif

  ~ELayer() { shutdown(); }
  void shutdown() {
    { std::lock_guard<std::mutex> l(m); stop = true; }
    cv.notify_all();
    if (th.joinable()) th.join();
    dec.close();
  }
  double posAt(double now) const { return play ? pos0 + (now - t0) * rate : pos0; }
  /** Кадры ближайших тактов по порядку времени: каждый кадр подряд (сколько дёшево), а дальше — кадры будущих тактов. */
  std::vector<int> upcoming(double t, double per) const {
    std::vector<int> w;
    const double speed = std::abs(rate) * fps, step = speed > 0 ? std::min(per, 1.0 / speed) : per, horizon = std::max(per * 2.5, step);
    for (double dt = 0; dt <= horizon + 1e-9 && w.size() < 12; dt += step) { int j = indexAt(posAt(t + dt)); if (std::find(w.begin(), w.end(), j) == w.end()) w.push_back(j); }
    for (int k = 3; k < 8 && w.size() < 14; k++) { int j = indexAt(posAt(t + k * per)); if (std::find(w.begin(), w.end(), j) == w.end()) w.push_back(j); }
    if (!play && w.empty()) w.push_back(indexAt(pos0));
    return w;
  }
  int indexAt(double p) const {
    if (count <= 0) return 0;
    if (cfg.trim.on() && fps > 0) { const double full = count / fps; const double q = trimMap(p, full, cfg.loop, cfg.trim); return int(std::max(0LL, std::min((long long)count - 1, (long long)std::floor(q * fps + 1e-6)))); }
    long long i = (long long)std::floor(p * fps + 1e-6);
    if (cfg.loop == 1) return int(std::max(0LL, std::min((long long)count - 1, i)));
    if (cfg.loop == 2 && count > 1) {
      long long per = 2LL * (count - 1), j = ((i % per) + per) % per;
      return int(j < count ? j : per - j);
    }
    return int(((i % count) + count) % count);
  }
  void decodeLoop() {
    int last = -1, dir = 1;
    for (;;) {
      int i = -1;
      {
        std::unique_lock<std::mutex> l(m);
        cv.wait(l, [&] {
          if (stop) return true;
          for (int w : want) if (!ready.count(w)) return true;
          return false;
        });
        if (stop) return;
        for (int w : want) if (!ready.count(w)) { i = w; break; }
      }
      if (i < 0) continue;
      Dec::PkStat st;
      double t0m = nowMs();
      Pk p = dec.packet(uint32_t(i), st);
      auto t = std::make_shared<Tex>();
      std::string e;
      bool ok = p && decode(dec.ix.fourcc, p->data(), p->size(), dec.ix.w, dec.ix.h, *t, &e);
      double ms = nowMs() - t0m;
      decN++;
      decMs = decMs * 0.95 + ms * 0.05;
      if (last >= 0 && i != last) dir = i > last ? 1 : -1;
      last = i;
      dec.plan(i, 4, dir);  // чтение наперёд: следующие кадры в сторону воспроизведения
      std::lock_guard<std::mutex> l(m);
      if (!ok) { err = e.empty() ? "кадр не прочитан" : e; ready[i] = nullptr; rdy.notify_all(); continue; }  // битый кадр не просим снова
      ready[i] = t;
      rdy.notify_all();
    }
  }
};

class EngineCore {
  std::mutex cm_; std::map<int, LayerClock> clk_;
 public:
  double tickSec = 1.0 / 60;
  size_t cacheBytes = size_t(512) << 20;

  EngineCore() : start_(std::chrono::steady_clock::now()) {}
  ~EngineCore() { std::lock_guard<std::mutex> l(m_); layers_.clear(); }
  double now() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start_).count(); }
  /** Часы слоёв для звука: снимок после каждого такта/команды (звуковой поток не ждёт такт). */
  void publishClocks() {
    std::map<int, LayerClock> c;
    { std::lock_guard<std::mutex> l(m_);
      for (auto& kv : layers_) { const ELayer& L = *kv.second; LayerClock k; k.pos0 = L.pos0; k.t0 = L.t0; k.rate = L.rate; k.play = L.play; k.armed = L.armed; k.loop = L.cfg.loop; k.trim = L.cfg.trim; k.dur = L.fps > 0 ? L.count / L.fps : 0; c[kv.first] = k; } }
    std::lock_guard<std::mutex> l(cm_); clk_.swap(c);
  }
  bool clock(int id, LayerClock& c) { std::lock_guard<std::mutex> l(cm_); auto it = clk_.find(id); if (it == clk_.end()) return false; c = it->second; return true; }

  /** Полный список слоёв снизу вверх. Новые открываются, пропавшие закрываются. Всё, что пришло одной командой, — в один момент. */
  std::string set(const std::vector<LayerCfg>& list) {
    std::lock_guard<std::mutex> l(m_);
    const double t = now();
    std::string errs;
    std::set<int> keep;
    order_.clear();
    for (const auto& c : list) {
      keep.insert(c.id);
      auto& L = layers_[c.id];
      if (!L || L->cfg.kind != c.kind || L->cfg.path != c.path || L->cfg.gen != c.gen) {
        auto n = std::make_shared<ELayer>();
        n->cfg = c;
#ifdef _WIN32
        if (c.kind == 7) {  // приём NDI: свой поток, самый свежий кадр
          n->fps = 60; n->count = 1; n->vw = c.sw; n->vh = c.sh; n->pos0 = 0; n->t0 = t; n->rate = 1; n->play = true;
          n->nr = std::make_unique<ndi::Recv>();
          if (!n->nr->open(c.path)) { errs += "слой " + std::to_string(c.id) + ": " + n->nr->err + "\n"; layers_.erase(c.id); continue; }
          L = std::move(n); order_.push_back(c.id); continue;
        }
        if (c.kind == 4 || c.kind == 6) {  // видео через ffmpeg (6 — живой вход: камера, карта захвата): свои часы, распаковка — в VDec
          n->fps = c.vfps > 1 ? c.vfps : 25; n->count = std::max(1, c.vcount); n->vw = c.sw; n->vh = c.sh;
          n->pos0 = c.pos; n->t0 = t; n->rate = c.rate; n->play = c.play;
          n->vd = std::make_unique<VDec>(); n->armed = c.kind == 6;
          n->vd->pre = c.vpre; if (!n->vd->open(ffmpeg, c.path, c.sw, c.sh, n->fps, n->count, c.valpha, c.loop == 0)) { errs += "слой " + std::to_string(c.id) + ": " + n->vd->err + "\n"; layers_.erase(c.id); continue; }
          L = std::move(n);
          order_.push_back(c.id);
          continue;
        }
#endif
        if (c.kind != 0) {  // не клип: распаковки нет, только часы (время генератора)
          n->fps = 60; n->count = 1; n->vw = c.sw; n->vh = c.sh;
          n->pos0 = c.pos; n->t0 = t; n->rate = c.rate; n->play = c.play;
          L = std::move(n);
          order_.push_back(c.id);
          continue;
        }
        std::string e;
        if (!n->dec.open(c.path, cacheBytes, 1, e)) { errs += "слой " + std::to_string(c.id) + ": " + e + "\n"; layers_.erase(c.id); continue; }
        n->fps = n->dec.ix.fps > 0 ? n->dec.ix.fps : 25;
        n->count = int(n->dec.ix.count());
        n->vw = n->dec.ix.w; n->vh = n->dec.ix.h;
        n->pos0 = c.pos; n->t0 = t; n->rate = c.rate; n->play = c.play;
        ELayer* raw = n.get();
        n->th = std::thread([raw] { raw->decodeLoop(); });
        L = std::move(n);
      } else if (c.kind != 0) {
        ELayer& x = *L;
        if (c.setPos) { x.pos0 = c.pos; x.t0 = t; if (x.vd) x.armed = false; }  // перемотка видео: ждём кадр нового места
        else if (c.rate != x.rate || c.play != x.play) { x.pos0 = x.posAt(t); x.t0 = t; }
        x.rate = c.rate; x.play = c.play; x.cfg = c; x.vw = c.sw; x.vh = c.sh;
        order_.push_back(c.id);
        continue;
      } else {
        ELayer& x = *L;
        if (c.setPos) { x.pos0 = c.pos; x.t0 = t; }
        else if (c.rate != x.rate || c.play != x.play) { x.pos0 = x.posAt(t); x.t0 = t; }  // скорость/пауза — от текущей позиции
        x.rate = c.rate; x.play = c.play;
        x.cfg = c;
      }
      order_.push_back(c.id);
      ELayer& x = *layers_[c.id];
      { std::lock_guard<std::mutex> lk(x.m); x.want = x.upcoming(t, std::max(tickSec, avgDt_)); }
      x.cv.notify_one();
    }
    for (auto it = layers_.begin(); it != layers_.end();) it = keep.count(it->first) ? std::next(it) : layers_.erase(it);
    return errs;
  }

#ifdef _WIN32
  struct Draw { std::shared_ptr<ELayer> L; std::shared_ptr<const Tex> up; std::shared_ptr<const VFrame> vf; };
#else
  struct Draw { std::shared_ptr<ELayer> L; std::shared_ptr<const Tex> up; };
#endif
  std::string ffmpeg;  // путь к ffmpeg (видео не DXV/HAP)
  /** Такт: для каждого слоя — кадр своего времени (up — если кадр сменился и его надо загрузить). Слои — снизу вверх. */
  void tick(double t, std::vector<Draw>& out) {
    out.clear();
    std::lock_guard<std::mutex> l(m_);
    // настоящий шаг тактов: под перегрузкой такты реже плановых — кадры наперёд выбираем по нему
    if (lastTick_ > 0 && t > lastTick_) { const double dt = std::min(0.5, t - lastTick_); avgDt_ = avgDt_ > 0 ? avgDt_ * 0.8 + dt * 0.2 : dt; }
    lastTick_ = t;
    const double per = std::max(tickSec, avgDt_);
    double budget = std::min(0.004, tickSec * 0.3);  // на все слои за такт
    for (int id : order_) {
      auto it = layers_.find(id);
      if (it == layers_.end()) continue;
      auto Lp = it->second;
      ELayer& L = *Lp;
#ifdef _WIN32
      if (L.cfg.kind == 7 && L.nr) {  // NDI — самый свежий кадр
        auto f = L.nr->latest(); Draw d{Lp, nullptr, nullptr}; if (f && f != L.vlast) { d.vf = f; L.vlast = f; L.changes++; }
        if (L.vlast) out.push_back(d);
        continue;
      }
      if (L.cfg.kind == 6 && L.vd) {  // живой вход — самый свежий кадр
        bool lt = false; auto f = L.vd->get(0, lt);
        if (L.vd->failed) { std::lock_guard<std::mutex> lk(L.m); if (L.err.empty()) L.err = L.vd->error(); continue; }
        Draw d{Lp, nullptr, nullptr}; if (f && f != L.vlast) { d.vf = f; L.vlast = f; L.changes++; }
        if (L.vlast) out.push_back(d);
        continue;
      }
      if (L.cfg.kind == 4 && L.vd) L.vd->rev = L.play && L.rate < 0;  // назад — декодер отрезками
      if (L.cfg.kind == 4 && L.vd && !L.armed) {  // старт/перемотка: стоим на кадре pos0, пока распаковка его не отдала, — потом часы идут с него
        const int i0 = L.indexAt(L.pos0);
        bool lt = false;
        auto f0 = L.vd->get(i0, lt);
        if (L.vd->failed) { std::lock_guard<std::mutex> lk(L.m); if (L.err.empty()) L.err = L.vd->error(); continue; }
        L.t0 = t;
        Draw d{Lp, nullptr, nullptr};
        if (f0 && !lt) { L.armed = true; if (f0 != L.vlast) { d.vf = f0; L.vlast = f0; L.changes++; } L.shown = i0; }
        if (L.vlast) out.push_back(d);
        continue;
      }
      if (L.cfg.kind == 4 && L.vd) {  // видео: кадр своего времени из распаковки наперёд
        const int idx = L.indexAt(L.posAt(t));
        bool late = false;
        auto f = L.vd->get(idx, late);
        if (L.vd->failed) { std::lock_guard<std::mutex> lk(L.m); if (L.err.empty()) L.err = L.vd->error(); continue; }
        if (late && idx != L.shown) L.late++;
        Draw d{Lp, nullptr, nullptr};
        if (f && f != L.vlast) { d.vf = f; L.vlast = f; L.changes++; }
        if (!late) L.shown = idx;
        L.hist.push_back({t, idx, L.shown}); if (L.hist.size() > 2000) L.hist.pop_front();
        if (L.vlast) out.push_back(d);
        continue;
      }
#endif
      if (L.cfg.kind != 0) { out.push_back({Lp, nullptr}); continue; }  // картинка, генератор — без распаковки
      const int idx = L.indexAt(L.posAt(t));
      std::vector<int> w = L.upcoming(t, per);  // кадры ближайших тактов
      std::shared_ptr<const Tex> up;
      {
        std::unique_lock<std::mutex> lk(L.m);
        L.want = w;
        auto r = L.ready.find(idx);
        if (r == L.ready.end() && idx != L.shown && budget > 0) {
          // кадр этого такта ещё распаковывается (перемотка, смена направления) — коротко ждём его, а не показываем старый
          L.cv.notify_one();
          const auto w0 = std::chrono::steady_clock::now();
          L.rdy.wait_for(lk, std::chrono::duration<double>(budget), [&] { return L.ready.count(idx) > 0 || L.stop; });
          budget -= std::chrono::duration<double>(std::chrono::steady_clock::now() - w0).count();
          r = L.ready.find(idx);
        }
        if (r != L.ready.end() && r->second) { if (idx != L.shown) { up = r->second; L.shown = idx; L.changes++; } }
        else if (idx != L.shown) L.late++;
        for (auto x = L.ready.begin(); x != L.ready.end();) {  // готовые, но уже не нужные кадры — долой
          bool need = x->first == L.shown || std::find(w.begin(), w.end(), x->first) != w.end();
          x = need ? std::next(x) : L.ready.erase(x);
        }
        L.hist.push_back({t, idx, L.shown});
        if (L.hist.size() > 2000) L.hist.pop_front();
      }
      L.cv.notify_one();
      if (L.shown >= 0) out.push_back({Lp, up});
    }
  }
  double tickInterval() const { return avgDt_; }
  template <class F> void each(F f) { std::lock_guard<std::mutex> l(m_); for (int id : order_) { auto it = layers_.find(id); if (it != layers_.end()) f(*it->second); } }
  size_t size() { std::lock_guard<std::mutex> l(m_); return layers_.size(); }

 private:
  std::chrono::steady_clock::time_point start_;
  std::mutex m_;
  std::map<int, std::shared_ptr<ELayer>> layers_;
  std::vector<int> order_;
  double lastTick_ = 0, avgDt_ = 0;
};

}  // namespace ms
