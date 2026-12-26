// Медиасервер — описание эффекта в цепочке слоя (его считает программа; исполняет core/fxrun.hpp).
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <string>

namespace ms {

/** Один эффект в цепочке — всё уже посчитано программой (как uni() в GLX). */
/** Анимация параметра по часам движка (режимы ⚙ программы): таймлайн, BPM, позиция клипа. */
inline double animShape(double ph, int dir) {
  auto fr = [](double x) { return x - std::floor(x); };
  if (dir == 1) return 1 - fr(ph);
  if (dir == 2) { double q = std::fmod(ph, 2.0); if (q < 0) q += 2; return q < 1 ? q : 2 - q; }
  if (dir == 3) { const double i = std::floor(ph), f = ph - i; auto h = [&](double n) { const double x = std::sin(n * 127.1 + 31.7) * 43758.5453; return x - std::floor(x); };
    const double sm = f * f * (3 - 2 * f); return h(i) + (h(i + 1) - h(i)) * sm; }
  return fr(ph);
}
struct ParAnim { int set = 0, key = 0, mode = 0; double lo = 0, hi = 0; int dir = 0, once = 0; double T0 = 0, dur = 1, beats = 4; std::vector<float> env; int esrc = 0; };  // режимы: 1 таймлайн, 2 BPM, 3 позиция клипа, 5 таймкод, 6 огибающая
/** Значение анимации 0..1 в момент t (часы движка), beat — удары, tc — таймкод, с; pos — позиция клипа 0..1 (<0 — нет). */
inline double animEval(const ParAnim& p, double t, double beat, double tc, double pos, const float* fft = nullptr) {
  double pv = 0;
  if (p.mode == 4) { const int b = int(p.beats); pv = fft && b >= 0 && b < 4 ? std::min(1.0, double(fft[b]) * p.dur) : 0; }  // FFT звукового входа: полоса × усиление
  if (p.mode == 1) { const double ph = (t - p.T0) / std::max(0.05, p.dur); pv = p.once && ph >= (p.dir == 2 ? 2 : 1) ? (p.dir == 2 || p.dir == 1 ? 0 : 1) : 0; if (!(p.once && ph >= (p.dir == 2 ? 2 : 1))) pv = animShape(ph, p.dir); }
  else if (p.mode == 2) pv = animShape(std::max(0.0, beat) / std::max(0.01, p.beats), p.dir);
  else if (p.mode == 3) pv = pos < 0 ? 0 : pos;
  else if (p.mode == 5) { const double d = tc - p.T0; pv = d < 0 ? 0 : (p.once && d >= p.dur) ? (p.dir == 1 ? 0 : 1) : animShape(d / std::max(0.05, p.dur), p.dir); }
  else if (p.mode == 6) {
    double x = p.esrc == 1 ? (t - p.T0) / std::max(0.05, p.dur) : (pos < 0 ? 0 : pos); if (p.esrc == 1) x -= std::floor(x);
    const auto& E = p.env; const size_t n = E.size() / 2;
    if (!n) pv = x; else if (x <= E[0]) pv = E[1]; else { pv = E[2 * n - 1]; for (size_t i = 1; i < n; i++) if (x <= E[2 * i]) { const double a0 = E[2 * i - 2], b0 = E[2 * i - 1], a1 = E[2 * i], b1 = E[2 * i + 1]; pv = b0 + (b1 - b0) * ((x - a0) / std::max(1e-6, a1 - a0)); break; } }
  }
  return pv < 0 ? 0 : pv > 1 ? 1 : pv;
}
struct FxItem {
  bool hasA = false; ParAnim an; std::vector<float> tab;  // анимация параметра: значение 0..1 → строка таблицы (17 × P8 C0 C1)
  std::string k;        // ключ эффекта (как в EFX; «=…» — CSS- и canvas-эффекты, шейдеры движка)
  std::string id;       // экземпляр (для памяти кадров)
  float P[8] = {0};
  float C0[4] = {0}, C1[4] = {0};
  float KC = 1;
  std::string st;       // fb | freeze | stop | ring | 2p | bloom | ''
  bool notch = false, diff = false, effOnly = false;  // effOnly — наложение «только эффект»
  float tl = 0, gw = 0; // шлейф и свечение Notch, %
  bool on = false;      // заморозка: включена
  int n = 1;            // стоп-кадр: каждые n кадров
  bool sim = false;
  float mix = 1;        // сила эффекта 0..1: результат смешивается с картинкой до эффекта (как Opacity эффекта в Resolume)
};

}  // namespace ms
