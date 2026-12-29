// Медиасервер 2 — строки свойств как в панелях «Клип», «Слой», «Композиция» программы 1.0.x (компактный вид):
// раздел — заголовок 24 px (#2a2a2a, треугольник #9a9a9a); строка — 24 px (#1a1a1a, черта #262626), подпись 96 px справа,
// значение 62 px, ползунок (полоса #0c0c0c, заполнено #2c2c2c, отметка 4 px #4a90e8), кнопки «−» «+» 22 px.
#pragma once
#include <functional>
#include "skin.hpp"
#include "anim.hpp"

namespace pp {
inline float nextDef = NAN; inline float nextDefC[3] = {NAN, NAN, NAN};  // значение по умолчанию следующего поля / цвета (эффекты, генераторы)
/** По умолчанию для числа по подписи (resetParam 1.0.x); NAN — не сбрасывать. */
inline float numDef(const char* l, float mn, float mx) { const std::string s = l; struct D { const char* k; float v; } ds[] = {{"Цикл, с", 10}, {"Повторов", 1}, {"Повторов клипа", 1}, {"Удары", 16}, {"Начало, с", 0}, {"Позиция X", 0}, {"Позиция Y", 0}, {"Длительность, с", 0.5f}, {"Время, с", 0.5f}, {"Дальше через, с", 0}, {"BPM колонки", 0}, {"Колонка №", 1}};
  for (auto& d : ds) if (s == d.k) return std::max(mn, std::min(mx, d.v)); if (s == "Конец, с") return mx; return NAN; }  // значение по умолчанию следующего ползунка (параметры эффектов и генераторов)
/** По умолчанию для ползунка без явного значения — как resetParam 1.0.x: прозрачность, мастер, громкость, скорость, масштаб — 1 (100 %), остальное — 0. */
inline float defFor(const char* l, float mn, float mx) { const std::string s = l; for (const char* k : {"Прозрачность", "Мастер", "Громкость", "Скорость", "Масштаб", "Гамма"}) if (s.rfind(k, 0) == 0) return std::max(mn, std::min(mx, 1.f)); return std::max(mn, std::min(mx, 0.f)); }
inline AnMap* curAn = nullptr; inline const char* anPre = "";  // приставка ключа (параметры генератора — «g:»)   // анимации объекта, чьи строки сейчас рисуются (nullptr — ⚙ нет)
inline double (*animNow)() = nullptr; inline double (*tcNowF)() = nullptr;
/** Анимации объекта на время рисования его строк. */
inline std::string curPath;          // чей параметр (для ярлыков): «s», «l3», «c3,5»
inline bool learnOn = false; inline uint32_t learnCol = 0xff9a3d; inline bool learnRClick = false /*DMX/OSC: правый щелчок создаёт ярлык*/; inline void (*learnCreate)() = nullptr; inline void (*learnParam)(const std::string& key, float mn, float mx) = nullptr; inline std::string learnKey;  // назначение ярлыка: щелчок по ползунку
struct AnScope { AnMap* o; const char* p; std::string pa; explicit AnScope(AnMap* m, const char* pre = "", const std::string& path = "") : o(curAn), p(anPre), pa(curPath) { curAn = m; anPre = pre; if (!path.empty()) curPath = path; } ~AnScope() { curAn = o; anPre = p; curPath = pa; } };
using namespace sk;
constexpr uint32_t RBG = 0x111111, RROW = 0x1a1a1a, RLN = 0x262626, RSH = 0x2a2a2a, RGR = 0x1d3e6e, RAC = 0x6aaeff, RLAB = 0xdddddd, RVAL = 0xeeeeee, RTRI = 0x9a9a9a;
constexpr float LW = 96, VW = 62, RH = 24;

inline float W() { return ImGui::GetContentRegionAvail().x; }
/** Новая строка: прямоугольник высотой h на всю ширину; курсор — ниже. */
inline void rowRect(float h, ImVec2& a, ImVec2& b) { a = ImGui::GetCursorScreenPos(); b = ImVec2(a.x + W(), a.y + h); ImGui::Dummy(ImVec2(W(), h)); }
inline void rowBg(ImVec2 a, ImVec2 b, uint32_t bg = RROW) { DL()->AddRectFilled(a, b, C(bg)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(RLN)); }
inline bool noAnIcon = false;
inline bool forceOpen = false;
inline void (*learnCtx)(const std::string& key, float mn, float mx) = nullptr;  // назначение (клавиатура/MIDI): правый щелчок — «Убрать / Дублировать ярлык»
inline bool dashVis = false;  // «Панель (Dashboard)» видна (Вид) — тогда и пункт привязки в ⚙
inline void (*dashLink)(int knob, const std::string& key, const char* label, float mn, float mx) = nullptr;  // «Панель (Dashboard)»: привязать параметр к ручке
inline const char* (*dashName)(int knob) = nullptr;  // проверки: все группы и разделы раскрыты
inline void (*anSeen)(AnMap*, const std::string&) = nullptr;  // проверки: какие шестерёнки нарисованы  // строка внутри свёрнутой группы: слева стрелка, шестерёнки нет
/** Шестерёнка доп. опций (как в Resolume) — рисуем линиями, шрифт её не знает. */
inline void gearIcon(ImVec2 c, float r, ImU32 col) { for (int k = 0; k < 8; k++) { const float t = k * 0.785398f; DL()->AddLine(ImVec2(c.x + std::cos(t) * r * 0.55f, c.y + std::sin(t) * r * 0.55f), ImVec2(c.x + std::cos(t) * r, c.y + std::sin(t) * r), col, 2.2f); }
  DL()->AddCircle(c, r * 0.62f, col, 14, 1.8f); DL()->AddCircleFilled(c, r * 0.22f, col, 8); }
inline void label(ImVec2 a, ImVec2 b, const char* l, bool anim = false) {
  const ImVec2 q(a.x + LW, b.y);
  if (textSize(F.f12, l).x > LW - 11) {  // длинная подпись — в две строки, как в 1.0.x
    std::string t = l; size_t sp = t.rfind(' '); const std::string l1 = sp == std::string::npos ? t : t.substr(0, sp), l2 = sp == std::string::npos ? "" : t.substr(sp + 1);
    const float h = F.f12->LegacySize * 0.86f, y0 = a.y + (b.y - a.y) / 2 - h;
    text(ImVec2(a.x, y0), ImVec2(q.x, y0 + h), l1.c_str(), F.f12, C(RLAB), 2, 4, 7); text(ImVec2(a.x, y0 + h), ImVec2(q.x, y0 + 2 * h), l2.c_str(), F.f12, C(RLAB), 2, 4, 7);
  } else text(a, ImVec2(q.x, q.y - 1), l, F.f12, C(RLAB), 2, 4, 7);
  DL()->AddLine(ImVec2(q.x - .5f, a.y), ImVec2(q.x - .5f, b.y - 1), C(RLN));
  if (anim && !noAnIcon && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseHoveringRect(a, b)) {  // шестерёнка — при наведении на строку, как в Resolume
    const bool on = ImGui::IsMouseHoveringRect(a, ImVec2(a.x + 18, b.y)); gearIcon(ImVec2(a.x + 9, (a.y + b.y) / 2), 5.5f, C(on ? 0xdddddd : 0x7a7a7a)); }
}
/** Раздел: возвращает true, если открыт. Справа можно нарисовать своё (right). */
inline bool section(const char* id, const char* title, bool defOpen = true, uint32_t bg = RSH, const std::function<void(ImVec2, ImVec2)>& right = nullptr) {
  ImVec2 a, b; rowRect(RH, a, b); ImGuiStorage* st = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID(id);
  bool open = st->GetBool(key, defOpen) || forceOpen;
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
inline bool editNumber(const char* id, ImVec2 a, ImVec2 b, float* v, float scale, float mn, float mx, float wstep = 0) {
  ImGuiStorage* st = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID(id);
  if (!st->GetBool(key, false)) return false;
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 1)); ImGui::SetNextItemWidth(b.x - a.x); ImGui::SetKeyboardFocusHere();
  static char buf[32]; static ImGuiID bufFor = 0; if (bufFor != key) { snprintf(buf, sizeof buf, "%g", *v * scale); bufFor = key; }
  ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x0c0c0c)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 3));
  bool done = ImGui::InputText(id, buf, sizeof buf, ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);  // цифры, точка или запятая
  ImGui::PopStyleVar(); ImGui::PopStyleColor();
  // колесо мыши в поле ввода: число выделено, крутишь — меняется сразу (Shift — ×10), как в 1.0.x
  if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) { const float stp = (wstep > 0 ? wstep : (mx - mn) / 100 * scale) * (ImGui::GetIO().KeyShift ? 10.f : 1.f);
    const float nv = std::max(mn, std::min(mx, (float(calcNum(buf)) + ImGui::GetIO().MouseWheel * stp) / scale));
    *v = nv; snprintf(buf, sizeof buf, "%g", double(std::round(nv * scale * 1e4f) / 1e4f)); if (ImGuiInputTextState* is = ImGui::GetInputTextState(ImGui::GetItemID())) is->ReloadUserBufAndSelectAll(); return true; }
  if (!done && ImGui::IsItemDeactivatedAfterEdit() && !ImGui::IsKeyPressed(ImGuiKey_Escape)) done = true;  // ушёл щелчком — значение принимается
  if (done) *v = std::max(mn, std::min(mx, float(calcNum(buf)) / scale));  // калькулятор: «128*8», «1920/2»
  if (done || ImGui::IsItemDeactivated()) { st->SetBool(key, false); bufFor = 0; }
  return done;
}
/** Ползунок (.pr с input[type=range]): значение слева 62 px, полоса справа. disp — как показать значение. */
void animRow(const char* l, Anim& an, float mn, float mx, const char* fmt, float dispScale, float cur = NAN);
inline bool number(const char* l, float* v, float step, float mn, float mx, const char* fmt, bool anim, std::initializer_list<const char*> extra, int* extraHit, float vw);
/** Значок слева (шестерёнка / режим анимации) и его меню — у ползунков и чисел. */
inline void animCtl(ImVec2 a, ImVec2 b, const char* l, float* v, float mn, float mx, AnMap* am, Anim*& an, const std::string& key, bool& ch) {
  if (am && anSeen) anSeen(am, key);
  if (an) text(ImVec2(a.x + 3, a.y), ImVec2(a.x + 17, b.y), kAnIcon[std::max(1, std::min(7, an->mode))], F.f12b, C(0x4a90e8), 0);
  if (am && !noAnIcon) { ImGui::SetCursorScreenPos(ImVec2(a.x + 1, a.y)); ImGui::InvisibleButton("##ag", ImVec2(17, RH - 1));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Режим параметра: таймлайн, BPM, позиция клипа, FFT, кроссфейдер, огибающая");
    if (ImGui::IsItemClicked(0)) ImGui::OpenPopup("##anm");  // режим параметра — левым щелчком по значку (правый — сброс)
    ImGui::PushStyleColor(ImGuiCol_PopupBg, V(0x1a1a1a)); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
    if (ImGui::BeginPopup("##anm")) { ImGui::PushFont(F.f13, F.f13->LegacySize); ImGui::TextDisabled("%s", l); ImGui::Separator();
      if (ImGui::MenuItem("Обычный (Basic)", nullptr, !an) && an) { *v = an->base; am->erase(key); an = nullptr; }
      ImGui::Separator();
      static const int order[] = {1, 5, 2, 3, 4, 7, 6};
      for (int m : order) { std::string t = std::string(kAnIcon[m]) + "  " + kAnName[m];
        if (ImGui::MenuItem(t.c_str(), nullptr, an && an->mode == m)) { if (!an) { Anim n; n.base = *v; n.lo = mn; n.hi = mx; if (mx - mn > 4000) { n.lo = std::max(mn, *v - 960); n.hi = std::min(mx, *v + 960); }  /* позиция и т. п.: не весь ±16384, а разумный размах */ n.T0 = animNow ? animNow() : 0; an = &((*am)[key] = n); } an->mode = m; an->T0 = animNow ? animNow() : 0; } }
      if (dashLink && dashVis && !curPath.empty()) { ImGui::Separator(); if (ImGui::BeginMenu("Панель (Dashboard)")) { for (int k = 0; k < 8; k++) if (ImGui::MenuItem(dashName ? dashName(k) : "Ручка")) dashLink(k, curPath + "|" + key, l, mn, mx); ImGui::EndMenu(); } }
      ImGui::Separator(); if (ImGui::MenuItem("Сбросить по умолчанию")) { if (an) { am->erase(key); an = nullptr; } *v = std::isnan(nextDef) ? defFor(l, mn, mx) : nextDef; ch = true; }
      ImGui::PopFont(); ImGui::EndPopup(); }
    ImGui::PopStyleVar(); ImGui::PopStyleColor(); }
}
inline bool slider(const char* l, float* v, float mn, float mx, const char* fmt = "%.0f%%", float dispScale = 100, bool anim = true) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); AnMap* am = anim ? curAn : nullptr; Anim* an = nullptr; const std::string key = std::string(anPre) + l; if (am) { auto it = am->find(key); if (it != am->end()) an = &it->second; }
  label(a, b, l, am && !an); ImGui::PushID(l); bool ch = false;
  if (learnOn && !curPath.empty()) { const std::string lk = curPath + "|" + anPre + l; const bool sel = lk == learnKey; DL()->AddRect(ImVec2(a.x + 1, a.y + 1), ImVec2(b.x - 1, b.y - 1), C(sel ? learnCol : (learnCol >> 1 & 0x7f7f7f)), 3, 0, sel ? 2.f : 1.f);
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0) && learnParam) learnParam(lk, mn, mx);
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && learnCtx && ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(1)) learnCtx(lk, mn, mx); }  // правый щелчок — меню ярлыка (как Resolume, во всех режимах)  // правый щелчок — ярлык сразу (DMX: следующий канал, OSC: адрес)
  animCtl(a, b, l, v, mn, mx, am, an, key, ch);
  const ImVec2 va(a.x + LW, a.y), vb(a.x + LW + VW, b.y - 1);
  char t[48]; snprintf(t, sizeof t, fmt, *v * dispScale); for (char* p = t; *p; p++) if (*p == '.') *p = ',';
  ImGuiStorage* st = ImGui::GetStateStorage();
  if (!editNumber("##ed", va, vb, v, dispScale, mn, mx)) {
    text(va, vb, t, F.f12, C(RVAL), 0, 8);
    ImGui::SetCursorScreenPos(va); ImGui::InvisibleButton("##val", ImVec2(VW, RH - 1));
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) st->SetBool(ImGui::GetID("##ed"), true);
    if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * (mx - mn) / 100)); ch = true; }
  } else ch = true;
  const ImVec2 ta(vb.x + 4, a.y + (RH - 16) / 2), tb(b.x - 6, ta.y + 16);
  DL()->AddRectFilled(ta, tb, C(0x0c0c0c)); const float k = mx > mn ? (*v - mn) / (mx - mn) : 0, x = ta.x + (tb.x - ta.x - 4) * std::max(0.f, std::min(1.f, k));
  DL()->AddRectFilled(ta, ImVec2(x, tb.y), C(0x2c2c2c)); DL()->AddRectFilled(ImVec2(x, ta.y), ImVec2(x + 4, tb.y), C(0x4a90e8));
  const float defV = std::isnan(nextDef) ? defFor(l, mn, mx) : nextDef; nextDef = NAN;
  ImGui::SetCursorScreenPos(ta); ImGui::InvisibleButton("##trk", ImVec2(std::max(4.f, tb.x - ta.x), 16));

  if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Правый щелчок — исходное значение · нажми и крути колесо — точно");
  if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
  if (ImGui::IsItemActive()) { const float kk = (ImGui::GetIO().MousePos.x - ta.x - 2) / std::max(1.f, tb.x - ta.x - 4); *v = mn + (mx - mn) * std::max(0.f, std::min(1.f, kk)); ch = true; }
  if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * (mx - mn) / 100)); ch = true; }
  if (!(learnOn && !curPath.empty()) && ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(1) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) { *v = defV; if (an) an->base = defV; ch = true; }  // правый щелчок по строке — исходное значение
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
  if (an) animRow(l, *an, mn, mx, fmt, dispScale, *v);
  return ch;
}
/** Настройки режима под параметром (.anr): направление, длительность, доли, полоса, «от — до». */
inline void animRow(const char* l, Anim& an, float mn, float mx, const char* fmt, float dispScale, float cur) {
  ImGui::PushID(l); ImGui::PushID("anr");
  // шкала «от — до», как в Resolume: снизу треугольники «от» и «до» (тянутся мышью), сверху — бегущая метка значения
  { ImVec2 c, d; rowRect(26, c, d); DL()->AddRectFilled(c, d, C(0x14202e)); text(ImVec2(c.x, c.y), ImVec2(c.x + LW, d.y), "от — до", F.f11, C(RLAB), 2, 4, 7);
    const float x0 = c.x + LW + 12, x1 = d.x - 12, ty = c.y + 13; auto px = [&](float v) { return x0 + (x1 - x0) * std::max(0.f, std::min(1.f, mx > mn ? (v - mn) / (mx - mn) : 0.f)); };
    DL()->AddRectFilled(ImVec2(x0, ty - 2), ImVec2(x1, ty + 2), C(0x0a0a0a), 2); const float pl = px(an.lo), ph = px(an.hi); DL()->AddRectFilled(ImVec2(std::min(pl, ph), ty - 2), ImVec2(std::max(pl, ph), ty + 2), C(0x2b5fd0), 2);
    for (int i = 0; i < 2; i++) { float* vv = i ? &an.hi : &an.lo; const float xx = px(*vv); ImGui::SetCursorScreenPos(ImVec2(xx - 7, ty)); char id[8]; snprintf(id, sizeof id, "r%d", i); ImGui::InvisibleButton(id, ImVec2(14, 12)); const bool hv = ImGui::IsItemHovered() || ImGui::IsItemActive();
      DL()->AddTriangleFilled(ImVec2(xx, ty + 2), ImVec2(xx - 6, ty + 11), ImVec2(xx + 6, ty + 11), C(hv ? 0x8cc0ff : 0x4a90e8));
      if (ImGui::IsItemActive()) *vv = mn + (mx - mn) * std::max(0.f, std::min(1.f, (ImGui::GetIO().MousePos.x - x0) / std::max(1.f, x1 - x0)));
      if (hv) { char t[48]; snprintf(t, sizeof t, fmt, *vv * dispScale); ImGui::SetTooltip("%s: %s", i ? "до" : "от", t); } }
    if (!std::isnan(cur)) { const float xc = px(cur); DL()->AddTriangleFilled(ImVec2(xc - 6, ty - 11), ImVec2(xc + 6, ty - 11), ImVec2(xc, ty - 2), C(0xdddddd)); }
    ImGui::SetCursorScreenPos(ImVec2(c.x, d.y)); }
  ImVec2 a, b; rowRect(28, a, b); DL()->AddRectFilled(a, b, C(0x14202e)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(RLN));
  float x = a.x + LW + 8; const float y = a.y + 3;
  BtnStyle s; s.bg = 0x262626; s.bd = 0x333333; s.fg = 0xdddddd; s.f = F.f12; s.r = 4; s.onBg = 0x4a90e8; s.onFg = 0xffffff;
  auto dirs = [&] { const char* d[] = {"▶", "◀", "⇄", "?"}; static const char* dt[] = {"Вперёд", "Назад", "Туда-обратно", "Случайно"}; const int m[] = {0, 1, 2, 3}; for (int i = 0; i < 4; i++) { char id[8]; snprintf(id, sizeof id, "d%d", i); if (button(id, ImVec2(x, y), ImVec2(24, 22), d[i], s, an.dir == m[i])) an.dir = m[i]; if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", dt[i]); x += 26; } x += 6; };
  auto num = [&](const char* id, float* v, float mn2, float mx2, const char* suf, float w = 54) { ImGui::SetCursorScreenPos(ImVec2(x, y)); ImGui::SetNextItemWidth(w); ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x0c0c0c)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(5, 3)); ImGui::PushFont(F.f12, F.f12->LegacySize);
    if (ImGui::DragFloat(id, v, 0.05f, mn2, mx2, "%.2f")) *v = std::max(mn2, std::min(mx2, *v)); ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor(); x += w + 2; text(ImVec2(x, a.y), ImVec2(x + 14, b.y), suf, F.f11, C(0x999999), 0); x += 16; };
  auto once = [&] { if (button("once", ImVec2(x, y), ImVec2(34, 22), an.once ? "→|" : "↻", s, an.once)) an.once = !an.once; if (ImGui::IsItemHovered()) ImGui::SetTooltip(an.once ? "Один раз" : "По кругу"); x += 38; };
  auto pick = [&](const char* id, int* v, const char* const* o, int n, float w) { if (selectBox(id, ImVec2(x, y), ImVec2(w, 22), o[std::max(0, std::min(n - 1, *v))], F.f12)) ImGui::OpenPopup(id);
    if (ImGui::BeginPopup(id)) { for (int i = 0; i < n; i++) if (ImGui::MenuItem(o[i], nullptr, *v == i)) *v = i; ImGui::EndPopup(); } x += w + 4; };
  if (an.mode == 1) {  // как в Resolume: ◀ ❚❚ ▶, режим цикла, секунды − + /2 ×2; ниже — скорость
    const double now = animNow ? animNow() : 0; const float span = an.hi - an.lo;
    auto setPause = [&](bool p) { if (p == an.pause) return; if (p) { an.pk = std::isnan(cur) || std::fabs(span) < 1e-6f ? 0.f : std::max(0.f, std::min(1.f, (cur - an.lo) / span)); an.pause = true; }
      else { const double de = an.dur / std::max(0.01f, an.spd); an.T0 = now - (an.dir == 1 ? 1 - an.pk : an.pk) * de; an.pause = false; } };  // продолжаем с того же места
    if (button("tb", ImVec2(x, y), ImVec2(24, 22), "◀", s, !an.pause && an.dir == 1)) { setPause(false); an.dir = 1; } if (ImGui::IsItemHovered()) ImGui::SetTooltip("Назад"); x += 26;
    if (button("tp", ImVec2(x, y), ImVec2(24, 22), "❚❚", s, an.pause)) setPause(!an.pause); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Пауза"); x += 26;
    if (button("tf", ImVec2(x, y), ImVec2(24, 22), "▶", s, !an.pause && an.dir != 1)) { setPause(false); if (an.dir == 1) an.dir = 0; } if (ImGui::IsItemHovered()) ImGui::SetTooltip("Вперёд"); x += 34;
    static const char* lm[] = {"↻ По кругу", "⇄ Туда-обратно", "→| Один раз", "? Случайно"}; int k = an.dir == 2 ? 1 : an.dir == 3 ? 3 : an.once ? 2 : 0; const int k0 = k;
    pick("##lm", &k, lm, 4, 128); if (k != k0) { an.once = k == 2; an.dir = k == 1 ? 2 : k == 3 ? 3 : (an.dir == 1 ? 1 : 0); }
    { const float rx = b.x - 196; if (x < rx) x = rx; text(ImVec2(x, a.y), ImVec2(x + 56, b.y), "Секунды", F.f11, C(0x999999), 0); x += 58; num("##dur", &an.dur, 0.05f, 36000, "с", 50);
      BtnStyle t2 = s; t2.bg = 0xFFFFFFFF; t2.bd = 0xFFFFFFFF; t2.fg = 0xbbbbbb; if (button("d2", ImVec2(x, y), ImVec2(22, 22), "/2", t2)) an.dur = std::max(0.05f, an.dur / 2); x += 22; if (button("x2", ImVec2(x, y), ImVec2(22, 22), "×2", t2)) an.dur = std::min(36000.f, an.dur * 2); }
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); { AnMap* sv = curAn; curAn = nullptr; nextDef = 1; number("Скорость", &an.spd, 0.05f, 0.01f, 100, "%.2f", false, {}, nullptr, VW); curAn = sv; }
    ImGui::PopID(); ImGui::PopID(); return; }
  { std::string t = std::string(kAnIcon[an.mode]) + " " + kAnName[an.mode]; text(ImVec2(a.x + 6, a.y), ImVec2(a.x + LW + 40, b.y), t.c_str(), F.f12b, C(0x9cc6ff), 0); } x = a.x + LW + 46;
  if (an.mode == 5) { char bf[24]; snprintf(bf, sizeof bf, "%s", an.t0s.c_str()); ImGui::SetCursorScreenPos(ImVec2(x, y)); ImGui::SetNextItemWidth(92); ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x0c0c0c)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(5, 3)); ImGui::PushFont(F.mono11, F.mono11->LegacySize);
      if (ImGui::InputText("##t0", bf, sizeof bf)) an.t0s = bf; ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor(); x += 96; num("##dur", &an.dur, 0.05f, 36000, "с"); dirs(); once(); }
  else if (an.mode == 2) { static const char* bn[] = {"1/4", "1/2", "1 доля", "2 доли", "1 такт", "2 такта", "4 такта", "8 тактов", "16 тактов"}; static const float bv[] = {.25f, .5f, 1, 2, 4, 8, 16, 32, 64};
      int k = 4; for (int i = 0; i < 9; i++) if (std::fabs(bv[i] - an.beats) < 1e-4f) k = i; pick("##bt", &k, bn, 9, 84); an.beats = bv[k]; dirs(); }
  else if (an.mode == 4) { static const char* bn[] = {"Всё", "Бас", "Середина", "Верх"}; pick("##bd", &an.band, bn, 4, 84); num("##g", &an.gain, 0.1f, 20, "×"); }
  else if (an.mode == 6) { static const char* sn[] = {"Позиция клипа", "Свой таймлайн"}; pick("##es", &an.esrc, sn, 2, 118); if (an.esrc == 1) num("##dur", &an.dur, 0.05f, 36000, "с"); }
  else text(ImVec2(x, a.y), b, an.mode == 3 ? "за плейхедом клипа" : "за кроссфейдером", F.f12, C(0x999999), 0);
  ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
  ImGui::PopID(); ImGui::PopID();
}
/** Кнопки «−» «+» (.pm): щелчок — шаг; нажал и ведёшь мышь — плавно (Shift быстрее, Ctrl точнее); правый щелчок по строке — исходное значение. */
inline bool pmButtons(ImVec2 p, float* v, float step, float mn, float mx, std::initializer_list<const char*> extra = {}, int* extraHit = nullptr) {
  bool ch = false; const char* lab[2] = {"−", "+"}; float x = p.x + 4;
  for (int i = 0; i < 2; i++) { ImGui::SetCursorScreenPos(ImVec2(x, p.y)); ImGui::PushID(i); ImGui::InvisibleButton("##pm", ImVec2(22, 22)); const bool hov = ImGui::IsItemHovered();
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 3)) { const ImGuiIO& io = ImGui::GetIO(); const float k = step * 0.5f * (io.KeyShift ? 10.f : io.KeyCtrl ? 0.1f : 1.f);  // нажал «−»/«+» и ведёшь мышь — плавно (Shift — быстрее, Ctrl — точнее)
      *v = std::max(mn, std::min(mx, *v + (io.MouseDelta.x - io.MouseDelta.y) * k)); ch = true; ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW); }
    else if (ImGui::IsItemDeactivated() && !ImGui::IsMouseDragPastThreshold(0, 3)) { *v = std::max(mn, std::min(mx, *v + (i ? step : -step))); ch = true; }
    if (sk::wheelOk()) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * step)); ch = true; }
    text(ImVec2(x, p.y), ImVec2(x + 22, p.y + 22), lab[i], F.f13, C(hov ? RAC : RLAB)); ImGui::PopID(); x += 22; }
  int k = 0; for (const char* e : extra) { ImGui::SetCursorScreenPos(ImVec2(x, p.y)); ImGui::PushID(10 + k); if (ImGui::InvisibleButton("##ex", ImVec2(22, 22)) && extraHit) *extraHit = k; const bool hov = ImGui::IsItemHovered();
    text(ImVec2(x, p.y), ImVec2(x + 22, p.y + 22), e, F.f13, C(hov ? RAC : RLAB)); ImGui::PopID(); x += 22; k++; }
  return ch;
}
/** Число (.pr.n): значение 62 px (двойной щелчок — ввести), кнопки «−» «+». */
inline bool number(const char* l, float* v, float step, float mn, float mx, const char* fmt = "%.0f", bool anim = false, std::initializer_list<const char*> extra = {}, int* extraHit = nullptr, float vw = VW) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); AnMap* am = anim ? curAn : nullptr; Anim* an = nullptr; const std::string key = std::string(anPre) + l; if (am) { auto it = am->find(key); if (it != am->end()) an = &it->second; }
  label(a, b, l, am && !an); ImGui::PushID(l); bool ch = false; animCtl(a, b, l, v, mn, mx, am, an, key, ch);
  const ImVec2 va(a.x + LW, a.y), vb(a.x + LW + vw, b.y - 1);
  if (!editNumber("##ed", va, vb, v, 1, mn, mx, step)) {
    char t[48]; snprintf(t, sizeof t, fmt, *v); for (char* p = t; *p; p++) if (*p == '.') *p = ',';
    text(va, vb, t, F.f12, C(RVAL), 0, 6);
    ImGui::SetCursorScreenPos(va); ImGui::InvisibleButton("##val", ImVec2(vw, RH - 1));
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
    if (ImGui::IsItemDeactivated() && !ImGui::IsMouseDragPastThreshold(0, 3)) ImGui::GetStateStorage()->SetBool(ImGui::GetID("##ed"), true);  // щелчок — ввод цифрами (тянуть — менять мышью)
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 3)) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseDelta.x * step * 0.25f)); ch = true; }
    if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) { *v = std::max(mn, std::min(mx, *v + ImGui::GetIO().MouseWheel * step)); ch = true; }
  } else ch = true;
  ch |= pmButtons(ImVec2(vb.x, a.y + 1), v, step, mn, mx, extra, extraHit);
  { float dv = std::isnan(nextDef) ? numDef(l, mn, mx) : nextDef; nextDef = NAN; if (std::isnan(dv) && mn <= 0 && mx >= 0) dv = 0;  // правый щелчок по строке — по умолчанию
    if (!std::isnan(dv) && ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(1) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) { *v = dv; ch = true; } }
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
  if (an) animRow(l, *an, mn, mx, fmt, 1, *v);  // включённая анимация — её настройки под строкой, как у ползунков
  return ch;
}
/** Выбор (.pr.w + select): на всю ширину справа от подписи. */
inline bool select(const char* l, int* v, const char* const* opts, int n) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); label(a, b, l); ImGui::PushID(l); bool ch = false;
  const int k = std::max(0, std::min(n - 1, *v));
  if (selectBox("##s", ImVec2(a.x + LW, a.y + 1), ImVec2(b.x - a.x - LW, RH - 2), opts[k], F.f12, 0xFFFFFFFF, 0xFFFFFFFF, RVAL)) ImGui::OpenPopup("##p");
  if (ImGui::BeginPopup("##p")) { for (int i = 0; i < n; i++) if (ImGui::MenuItem(opts[i], nullptr, i == k)) { *v = i; ch = true; } ImGui::EndPopup(); }
  { const int dv = std::isnan(nextDef) ? 0 : int(nextDef); nextDef = NAN; if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(1) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) { *v = std::max(0, std::min(n - 1, dv)); ch = true; } }  // правый щелчок — первый вариант (или по умолчанию)
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return ch;
}
inline bool check(const char* l, bool* v) {
  ImVec2 a, b; rowRect(RH, a, b); rowBg(a, b); label(a, b, l); ImGui::PushID(l);
  bool c = checkbox("##c", ImVec2(a.x + LW + 6, a.y + 3), v);
  if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && !std::isnan(nextDef) && ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(1)) { *v = nextDef > 0.5f; c = true; } nextDef = NAN;
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); return c;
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
  bool c = ImGui::ColorEdit3("##c", rgb, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel); ImGui::PopStyleVar();
  if (!std::isnan(nextDefC[0]) && ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(1) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) { for (int i = 0; i < 3; i++) rgb[i] = nextDefC[i]; c = true; } nextDefC[0] = NAN;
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
