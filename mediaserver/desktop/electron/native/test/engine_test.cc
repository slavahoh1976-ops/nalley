// Проверка ядра движка в реальном времени (Linux): такты 60 Гц, несколько слоёв, разные скорости и направления.
// Для каждого такта сравнивается кадр, который должен быть по часам, с показанным. Опоздание — показан не тот кадр.
#include "../core/engine_core.hpp"
#include <cstdio>
using namespace ms;
struct Res { uint64_t ticks = 0, wrong = 0, late = 0; double decMs = 0; };
static void run(const char* name, std::vector<LayerCfg> L, double sec, double hz, int midChange = 0, double slow = 0) {
  EngineCore E; E.tickSec = 1.0 / hz;
  std::string e = E.set(L);
  if (!e.empty()) { printf("%s: ошибка %s\n", name, e.c_str()); return; }
  std::vector<EngineCore::Draw> d;
  const double t0 = E.now(); double next = t0; uint64_t ticks = 0, overrun = 0;
  bool changed = false;
  while (E.now() - t0 < sec) {
    double t = E.now();
    if (midChange && !changed && t - t0 > sec / 2) { for (auto& c : L) { c.rate = -c.rate * 1.5; c.setPos = false; } if (midChange == 2) for (auto& c : L) { c.setPos = true; c.pos = 0.4; } E.set(L); changed = true; }
    E.tick(t, d);
    ticks++;
    if (slow > 0) std::this_thread::sleep_for(std::chrono::duration<double>(slow * (0.5 + (rand() % 1000) / 1000.0)));  // перегрузка: такт дольше и неровный  // перегрузка: такт дольше планового
    next += E.tickSec;
    double sl = next - E.now();
    if (sl > 0) std::this_thread::sleep_for(std::chrono::duration<double>(sl)); else overrun++;
  }
  printf("%-34s такты %4llu", name, (unsigned long long)ticks);
  E.each([&](ELayer& x) {
    uint64_t n = 0, bad = 0; std::lock_guard<std::mutex> l(x.m);
    for (auto& h : x.hist) if (h.t - t0 > 0.4) { n++; if (h.want != h.shown) bad++; }
    printf(" | слой %d: не тот кадр %llu из %llu, распаковка %.2f мс", x.cfg.id, (unsigned long long)bad, (unsigned long long)n, x.decMs.load());
  });
  printf("\n");
}
int main() {
  auto lay = [](int id, const char* p, double rate, int loop) { LayerCfg c; c.id = id; c.path = p; c.rate = rate; c.loop = loop; c.setPos = true; return c; };
  const char *H1 = "native/test/data/th1.mov", *HQ = "native/test/data/thq.mov", *HA = "native/test/data/thA.mov", *BIG = "/tmp/tcin/HAP/a.mov";
  run("три слоя: 1×, назад 1.5×, туда-обратно 2×", {lay(1, H1, 1, 0), lay(2, HQ, -1.5, 0), lay(3, HA, 2, 2)}, 3, 60);
  run("смена скорости посередине", {lay(1, H1, 1, 0), lay(2, HQ, 0.7, 0)}, 3, 60, 1);
  run("перемотка посередине", {lay(1, H1, 1, 0), lay(2, HQ, -1, 0)}, 3, 60, 2);
  run("HAP Q 1080p, 1 слой", {lay(1, BIG, 1, 0)}, 4, 60);
  run("перегрузка: такт 60–180 мс неровно", {lay(1, HQ, 1, 0), lay(2, H1, -1, 0)}, 5, 64, 0, 0.12);
  run("перегрузка + смена скорости", {lay(1, HQ, 1, 0), lay(2, HA, 2, 2)}, 5, 64, 1, 0.12);
  run("быстро 8× вперёд и назад", {lay(1, HQ, 8, 0), lay(2, H1, -8, 0)}, 3, 60);
  run("перемотка на HAP Q 1080p", {lay(1, BIG, 1, 0), lay(2, BIG, -1, 0)}, 4, 60, 2);
  run("HAP Q 1080p, 3 слоя (2 ядра)", {lay(1, BIG, 1, 0), lay(2, BIG, -1, 0), lay(3, BIG, 1.3, 0)}, 4, 60);
}
