#pragma once
// ───────── Калькулятор в полях ввода чисел (как в Resolume): «128*8» → 1024, «1920/2+10», «(3+4)*2», «2,5*4» ─────────
#include <cstdlib>
#include <cstring>
#include <string>
namespace calc {
struct P { const char* s; bool ok = true;
  void sp() { while (*s == ' ' || *s == '\t') s++; }
  bool mul() { sp(); if (*s == '*' || *s == 'x' || *s == 'X') { s++; return true; } if (!strncmp(s, "\xC3\x97", 2) || !strncmp(s, "\xD1\x85", 2) || !strncmp(s, "\xD0\xA5", 2)) { s += 2; return true; } return false; }  // * x × х Х
  double num() { sp(); std::string t; while ((*s >= '0' && *s <= '9') || *s == '.' || *s == ',' || ((*s == 'e' || *s == 'E') && !t.empty() && (s[1] == '-' || s[1] == '+' || (s[1] >= '0' && s[1] <= '9')))) {
      if (*s == 'e' || *s == 'E') { t += *s++; if (*s == '-' || *s == '+') t += *s++; continue; } t += *s == ',' ? '.' : *s; s++; }
    if (t.empty()) { ok = false; return 0; } return strtod(t.c_str(), nullptr); }
  double fac() { sp(); if (*s == '-') { s++; return -fac(); } if (*s == '+') { s++; return fac(); } if (*s == '(') { s++; double v = add(); sp(); if (*s == ')') s++; else ok = false; return v; } return num(); }
  double mulx() { double v = fac(); for (;;) { const char* k = s; if (mul()) v *= fac(); else { s = k; sp(); if (*s == '/') { s++; const double d = fac(); if (d == 0) ok = false; else v /= d; } else return v; } } }
  double add() { double v = mulx(); for (;;) { sp(); if (*s == '+') { s++; v += mulx(); } else if (*s == '-') { s++; v -= mulx(); } else return v; } }
};
/** Посчитать выражение. true — если это выражение и оно правильное. */
inline bool eval(const char* t, double* out) { if (!t) return false; P p{t}; const double v = p.add(); p.sp(); if (!p.ok || *p.s) return false; *out = v; return true; }
}  // namespace calc
/** Для ImGui (правка в imgui_widgets.cpp при сборке): каждое числовое поле считает выражения. */
bool ImCalcEval(const char* t, double* out) { return calc::eval(t, out); }
/** Число из поля: выражение — считаем, иначе как обычное число (запятая — точка). */
inline double calcNum(const char* b) { double v; if (calc::eval(b, &v)) return v; std::string t = b ? b : ""; for (auto& c : t) if (c == ',') c = '.'; return atof(t.c_str()); }
