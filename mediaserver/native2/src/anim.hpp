// Медиасервер 2 — режимы параметров (⚙ как в 1.0.x и Resolume): таймлайн, таймкод, BPM, позиция клипа, FFT, кроссфейдер, огибающая.
// Анимация хранится в объекте (композиция, слой, клип, эффект) по имени параметра; значение считает формула движка (ms::animEval).
#pragma once
#include <map>
#include <string>
#include <vector>
#include "core/fxitem.hpp"

/** Режим параметра. mode: 1 таймлайн, 2 BPM, 3 позиция клипа, 4 FFT, 5 таймкод, 6 огибающая, 7 кроссфейдер. */
struct Anim {
  int mode = 1; float lo = 0, hi = 1, base = 0; int dir = 0 /*0 вперёд, 1 назад, 2 туда-обратно, 3 случайно*/; bool once = false;
  float dur = 4, beats = 4, gain = 1; int band = 0 /*0 всё, 1 бас, 2 середина, 3 верх*/, esrc = 0 /*огибающая: 0 позиция клипа, 1 свой таймлайн*/;
  float spd = 1; bool pause = false; float pk = 0;  /* скорость (как Speed в Resolume); пауза — стоим на значении pk 0..1 */
  double T0 = 0; std::string t0s = "00:00:00:00"; std::vector<float> env{0, 0, .5f, 1, 1, 0};
};
using AnMap = std::map<std::string, Anim>;
inline const char* kAnName[] = {"", "Таймлайн", "BPM-синхро", "Позиция клипа", "FFT звука", "Таймкод (ТС)", "Огибающая", "Фаза кроссфейдера"};
inline const char* kAnIcon[] = {"⚙", "◷", "♩", "▸", "≋", "⏱", "∿", "⇄"};
/** Значение 0..1. t — часы, beat — удары, tc — таймкод (с), pos — позиция клипа 0..1 (<0 — нет), xf — кроссфейдер 0..1, fft — 4 полосы (всё, бас, середина, верх). */
inline double animValue(const Anim& a, double t, double beat, double tc, double tcT0, double pos, double xf, const float* fft) {
  if (a.mode == 7) return xf;
  if (a.mode == 1 && a.pause) return a.pk;
  ms::ParAnim p; p.mode = a.mode == 4 ? 4 : a.mode; p.dir = a.dir; p.once = a.once; p.T0 = a.mode == 5 ? tcT0 : a.T0; p.dur = a.mode == 4 ? a.gain : a.dur / std::max(0.01f, a.spd); p.beats = a.mode == 4 ? (a.band == 0 ? 3 : a.band - 1) : a.beats; /* полосы входа: 0 бас, 1 середина, 2 верх, 3 всё */ p.esrc = a.esrc; p.env = a.env;
  return ms::animEval(p, t, beat, tc, pos, fft);
}
