// Медиасервер 2 — строки свойств как в панелях «Клип», «Слой», «Композиция» программы 1.0.x (компактный вид):
// раздел — заголовок 24 px (#2a2a2a, треугольник #9a9a9a); строка — 24 px (#1a1a1a, черта #262626), подпись 96 px справа,
// значение 62 px, ползунок (полоса #0c0c0c, заполнено #2c2c2c, отметка 4 px #4a90e8), кнопки «−» «+» 22 px.
#pragma once
#include <functional>
#include "skin.hpp"

namespace pp {
using namespace sk;
constexpr uint32_t RBG = 0x111111, RROW = 0x1a1a1a, RLN = 0x262626, RSH = 0x2a2a2a, RGR = 0x1d3e6e, RAC = 0x6aaeff, RLAB = 0xdddddd, RVAL = 0xeeeeee, RTRI = 0x9a9a9a;
constexpr float LW = 96, VW = 62, RH = 24;

inline float W() { return ImGui::GetContentRegionAvail().x; }
/** Новая строка: прямоугольник высотой h на всю ширину; курсор — ниже. */
inline void rowRect(float h, ImVec2& a, ImVec2& b) { a = ImGui::GetCursorScreenPos(); b = ImVec2(a.x + W(), a.y + h); ImGui::Dummy(ImVec2(W(), h)); }
inline void rowBg(ImVec2 a, ImVec2 b, uint32_t bg = RROW) { DL()->AddRectFilled(a, b, C(bg)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(RLN)); }
inline void label(ImVec2 a, ImVec2 b, const char* l, bool anim = false) {
  const ImVec2 q(a.x + LW, b.y);
  if (textSize(F.f12, l).x > LW - 11) {  // длинная подпись — в две строки, как в 1.0.x
    std::string t = l; size_t sp = t.rfind(' '); const std::string l1 = sp == std::string::npos ? t : t.substr(0, sp), l2 = sp == std::string::npos ? "" : t.substr(sp + 1);
    const float h = F.f12->LegacySize * 0.86f, y0 = a.y + (b.y - a.y) / 2 - h;
    text(ImVec2(a.x, y0), ImVec2(q.x, y0 + h), l1.c_str(), F.f12, C(RLAB), 2, 4, 7); text(ImVec2(a.x, y0 + h), ImVec2(q.x, y0 + 2 * h), l2.c_str(), F.f12, C(RLAB), 2, 4, 7);
  } else text(a, ImVec2(q.x, q.y - 1), l, F.f12, C(RLAB), 2, 4, 7);
  DL()->AddLine(ImVec2(q.x - .5f, a.y), ImVec2(q.x - .5f, b.y - 1), C(RLN));
  if (anim) text(ImVec2(a.x + 4, a.y), ImVec2(a.x + 16, b.y), "⚙", F.f11, C(0x666666), 0);
}
/** Раздел: возвращает true, если открыт. Справа можно нарисовать своё (right). */
inline bool section(const char* id, const char* title, bool defOpen = true, uint32_t bg = RSH, const std::function<void(ImVec2, ImVec2)>& right = nullptr) {
  ImVec2 a, b; rowRect(RH, a, b); ImGuiStorage* st = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID(id);
  bool open = st->GetBool(key, defOpen);
  DL()->AddRectFilled(a, b, C(bg)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(0x000000));
  ImGui::SetCursorScreenPos(a); ImGui::PushID(id); if (ImGui::InvisibleButton("##sec", ImVec2(right ? W() * 0.7f : W(), RH))) { open = !open; st->SetBool(key, open); } ImGui::PopID();
  const float cx = a.x + 13, cy = a.y + RH / 2; const ImU32 tc = C(bg == RGR ? 0xd3e3fa : RTRI);
  if (open) DL()->AddTriangleFilled(ImVec2(cx - 5, cy - 3), ImVec2(cx + 5, cy - 3), ImVec2(cx, cy + 3), tc); else DL()->AddTriangleFilled(ImVec2(cx - 2, cy - 5), ImVec2(cx - 2, cy + 5), ImVec2(cx + 4, cy), tc);
  text(ImVec2(a.x + 26, a.y), b, title, F.f12, C(bg == RGR ? 0xffffff : 0xe8e8e8), 0);
  if (right) { right(a, b); }
  ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
  return open;
}
/** Подгруппа (.tsub) — как раздел, но строкой цвета ряда и с отступом. */
inline bool sub(const char* id, const char* title, bool defOpen = false) {
  ImVec2 a, b; rowRect(RH, a, b); ImGuiStorage* st = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID(id); bool open = st->GetBool(key, defOpen);
  rowBg(a, b); ImGui::SetCursorScreenPos(a); ImGui::PushID(id); if (ImGui::InvisibleButton("##sub", ImVec2(W(), RH))) { open = !open; st->SetBool(key, open); } ImGui::PopID();
  const float cx = a.x + 28, cy = a.y + RH / 2;
  if (open) DL()->AddTriangleFilled(ImVec2(cx - 5, cy - 3), ImVec2(cx + 5, cy - 3), ImVec2(cx, cy + 3), C(RTRI)); else DL()->AddTriangleFilled(ImVec2(cx - 2, cy - 5), ImVec2(cx - 2, cy + 5), ImVec2(cx + 4, cy), C(RTRI));
  text(ImVec2(a.x + 40, a.y), b, title, F.f12, C(0xe8e8e8), 0); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return open;
}
/** Ввод числа по двойному щелчку (поле поверх значения). */
inline bool editNumber(const char* id, ImVec2 a, ImVec2 b, float* v, float scale, float mn, float mx) {
  ImGuiStorage* st = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID(id);
  if (!st->GetBool(key, false)) return false;
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 1)); ImGui::SetNextItemWidth(b.x - a.x); ImGui::SetKeyboardFocusHere();
  static char buf[32]; static ImGuiID bufFor = 0; if (bufFor != key) { snprintf(buf, sizeof buf, "%g", *v * scale); bufFor = key; }
  ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x0c0c0c)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 3));
  bool done = ImGui::InputText(id, buf, sizeof buf, ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_CharsScientific);
  ImGui::PopStyleVar(); ImGui::PopStyleColor();
  if (done) { std::string t = buf; for (auto& ch : t) if (ch == ',') ch = '.'; *v = std::max(mn, std::min(mx, float(atof(t.c_str())) / scale)); }
  if (done || ImGui::IsItemDeactivated()) { st->SetBool(key, false); bufFor = 0; }
  return done;
}
/** Ползунок (.pr с input[type=range]): значение слева 62 px, полоса справа. disp — как показать значение. */
inline bool slider(const char* l, float* v, float mn, float mx, const char* fmt = "%.0f%%", float dispScale = 100, bool anim = true) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); label(a, b, l, anim); ImGui::PushID(l); bool ch = false;
  const ImVec2 va(a.x + LW, a.y), vb(a.x + LW + VW, b.y - 1);
  char t[48]; snprintf(t, sizeof t, fmt, *v * dispScale); for (char* p = t; *p; p++) if (*p == '.') *p = ',';
  ImGuiStorage* st = ImGui::GetStateStorage();
  if (!editNumber("##ed", va, vb, v, dispScale, mn, mx)) {
    text(va, vb, t, F.f12, C(RVAL), 0, 8);
    ImGui::SetCursorScreenPos(va); ImGui::InvisibleButton("##val", ImVec2(VW, RH - 1));
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) st->SetBool(ImGui::GetID("##ed"), true);
    if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * (mx - mn) / 100)); ch = true; }
  }
  const ImVec2 ta(vb.x + 4, a.y + (RH - 16) / 2), tb(b.x - 6, ta.y + 16);
  DL()->AddRectFilled(ta, tb, C(0x0c0c0c)); const float k = mx > mn ? (*v - mn) / (mx - mn) : 0, x = ta.x + (tb.x - ta.x - 4) * std::max(0.f, std::min(1.f, k));
  DL()->AddRectFilled(ta, ImVec2(x, tb.y), C(0x2c2c2c)); DL()->AddRectFilled(ImVec2(x, ta.y), ImVec2(x + 4, tb.y), C(0x4a90e8));
  ImGui::SetCursorScreenPos(ta); ImGui::InvisibleButton("##trk", ImVec2(std::max(4.f, tb.x - ta.x), 16));
  if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
  if (ImGui::IsItemActive()) { const float kk = (ImGui::GetIO().MousePos.x - ta.x - 2) / std::max(1.f, tb.x - ta.x - 4); *v = mn + (mx - mn) * std::max(0.f, std::min(1.f, kk)); ch = true; }
  if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * (mx - mn) / 100)); ch = true; }
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return ch;
}
/** Кнопки «−» «+» (.pm): щелчок — шаг; удержание с движением мыши — плавно; колесо над строкой. */
inline bool pmButtons(ImVec2 p, float* v, float step, float mn, float mx, std::initializer_list<const char*> extra = {}, int* extraHit = nullptr) {
  bool ch = false; const char* lab[2] = {"−", "+"}; float x = p.x + 4;
  for (int i = 0; i < 2; i++) { ImGui::SetCursorScreenPos(ImVec2(x, p.y)); ImGui::PushID(i); ImGui::InvisibleButton("##pm", ImVec2(22, 22)); const bool hov = ImGui::IsItemHovered();
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 3)) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseDelta.x * step * 0.25f - ImGui::GetIO().MouseDelta.y * step * 0.25f)); ch = true; ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW); }
    else if (ImGui::IsItemDeactivated() && !ImGui::IsMouseDragPastThreshold(0, 3)) { *v = std::max(mn, std::min(mx, *v + (i ? step : -step))); ch = true; }
    if (hov && ImGui::GetIO().MouseWheel != 0) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * step)); ch = true; }
    text(ImVec2(x, p.y), ImVec2(x + 22, p.y + 22), lab[i], F.f13, C(hov ? RAC : RLAB)); ImGui::PopID(); x += 22; }
  int k = 0; for (const char* e : extra) { ImGui::SetCursorScreenPos(ImVec2(x, p.y)); ImGui::PushID(10 + k); if (ImGui::InvisibleButton("##ex", ImVec2(22, 22)) && extraHit) *extraHit = k; const bool hov = ImGui::IsItemHovered();
    text(ImVec2(x, p.y), ImVec2(x + 22, p.y + 22), e, F.f13, C(hov ? RAC : RLAB)); ImGui::PopID(); x += 22; k++; }
  return ch;
}
/** Число (.pr.n): значение 62 px (двойной щелчок — ввести), кнопки «−» «+». */
inline bool number(const char* l, float* v, float step, float mn, float mx, const char* fmt = "%.0f", bool anim = false, std::initializer_list<const char*> extra = {}, int* extraHit = nullptr, float vw = VW) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); label(a, b, l, anim); ImGui::PushID(l); bool ch = false;
  const ImVec2 va(a.x + LW, a.y), vb(a.x + LW + vw, b.y - 1);
  if (!editNumber("##ed", va, vb, v, 1, mn, mx)) {
    char t[48]; snprintf(t, sizeof t, fmt, *v); for (char* p = t; *p; p++) if (*p == '.') *p = ',';
    text(va, vb, t, F.f12, C(RVAL), 0, 6);
    ImGui::SetCursorScreenPos(va); ImGui::InvisibleButton("##val", ImVec2(vw, RH - 1));
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) ImGui::GetStateStorage()->SetBool(ImGui::GetID("##ed"), true);
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 3)) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseDelta.x * step * 0.25f)); ch = true; }
    if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * step)); ch = true; }
  }
  ch |= pmButtons(ImVec2(vb.x, a.y + 1), v, step, mn, mx, extra, extraHit);
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return ch;
}
/** Выбор (.pr.w + select): на всю ширину справа от подписи. */
inline bool select(const char* l, int* v, const char* const* opts, int n) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); label(a, b, l); ImGui::PushID(l); bool ch = false;
  const int k = std::max(0, std::min(n - 1, *v));
  if (selectBox("##s", ImVec2(a.x + LW, a.y + 1), ImVec2(b.x - a.x - LW, RH - 2), opts[k], F.f12, 0xFFFFFFFF, 0xFFFFFFFF, RVAL)) ImGui::OpenPopup("##p");
  if (ImGui::BeginPopup("##p")) { for (int i = 0; i < n; i++) if (ImGui::MenuItem(opts[i], nullptr, i == k)) { *v = i; ch = true; } ImGui::EndPopup(); }
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return ch;
}
inline bool check(const char* l, bool* v) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); label(a, b, l); ImGui::PushID(l);
  const bool c = checkbox("##c", ImVec2(a.x + LW + 6, a.y + 3), v); ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return c;
}
inline bool textField(const char* l, std::string& s) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); label(a, b, l); ImGui::PushID(l);
  char buf[256]; snprintf(buf, sizeof buf, "%s", s.c_str()); ImGui::SetCursorScreenPos(ImVec2(a.x + LW, a.y + 1)); ImGui::SetNextItemWidth(b.x - a.x - LW);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 3));
  const bool c = ImGui::InputText("##t", buf, sizeof buf); ImGui::PopStyleVar(); ImGui::PopStyleColor(); if (c) s = buf;
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return c;
}
inline bool color(const char* l, float* rgb) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); label(a, b, l); ImGui::PushID(l);
  ImGui::SetCursorScreenPos(ImVec2(a.x + LW + 6, a.y + 3)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
  const bool c = ImGui::ColorEdit3("##c", rgb, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel); ImGui::PopStyleVar();
  char hex[16]; snprintf(hex, sizeof hex, "#%02x%02x%02x", int(rgb[0] * 255 + .5f), int(rgb[1] * 255 + .5f), int(rgb[2] * 255 + .5f)); text(ImVec2(a.x + LW + 34, a.y), b, hex, F.f12, C(RVAL), 0);
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return c;
}
/** Строка кнопок (.btns): кнопки #262626 с рамкой #333. Возвращает индекс нажатой или −1. */
inline int buttons(const char* id, std::initializer_list<const char*> labs) {
  ImVec2 a, b; rowRect(28, a, b); rowBg(a, b); int r = -1, k = 0; float x = a.x + 6; ImGui::PushID(id);
  BtnStyle s; s.bg = 0x262626; s.bd = 0x333333; s.fg = RLAB; s.f = F.f12; s.r = 5;
  for (const char* l : labs) { const float w = textSize(F.f12, l).x + 18; char bid[8]; snprintf(bid, sizeof bid, "b%d", k); if (button(bid, ImVec2(x, a.y + 3), ImVec2(w, 22), l, s)) r = k; x += w + 4; k++; }
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return r;
}
/** Строка с текстом (подсказка, пояснение). */
inline void note(const char* t) { ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); text(a, b, t, F.f12, C(0x999999), 0, 10); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }

}  // namespace pp
