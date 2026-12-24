// Медиасервер — описание эффекта в цепочке слоя (его считает программа; исполняет core/fxrun.hpp).
#pragma once
#include <string>

namespace ms {

/** Один эффект в цепочке — всё уже посчитано программой (как uni() в GLX). */
struct FxItem {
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
};

}  // namespace ms
