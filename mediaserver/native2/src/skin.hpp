// Медиасервер 2 — внешний вид как у программы 1.0.x: цвета и размеры взяты из её CSS (замеры страницы в Chrome),
// шрифты — её же (Onest, JetBrains Mono), значки — Segoe UI Symbol (как у браузера на Windows).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "imgui.h"
#include "imgui_internal.h"
#include "fonts.hpp"

namespace sk {

// ───────── цвета (:root программы 1.0.x) ─────────
inline ImU32 C(uint32_t rgb, float a = 1.f) { return IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, int(a * 255 + 0.5f)); }
inline ImVec4 V(uint32_t rgb, float a = 1.f) { return ImVec4(((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, a); }
constexpr uint32_t BG = 0x0b0d10, PAN = 0x14171c, PAN2 = 0x1b1f26, PAN3 = 0x232832, LINE = 0x2a2f38, INK = 0xe8ecf1, INK2 = 0xd2d8e0, MUTE = 0xa7b0bd,
                   ACC = 0x2f7dff, LIVE = 0xff3b5c, OKC = 0xffb02e, FX = 0x7a4dff, SELG = 0x3ad29f, HOVB = 0x4a5260, TITLE = 0x08090b,
                   FAD = 0x15181d, CHIPM = 0x3a414c, CHIPA = 0x9a4d72, CHIPV = 0x3e8f6b, SLOT = 0x15181d, SLOTF = 0x232832, SLOTNM = 0x1e232b,
                   PBD = 0x111111, PSH = 0x2a2a2a, PROW = 0x1a1a1a, PLAB = 0xdddddd, PVAL = 0xeeeeee, PTRK = 0x0c0c0c, SRCB = 0x1d3e6e, DECK = 0x6af0c8;

// ───────── шрифты ─────────
struct Fonts { ImFont *f13 = nullptr, *f13m = nullptr, *f13b = nullptr, *f12 = nullptr, *f12m = nullptr, *f12b = nullptr, *f11 = nullptr, *f11b = nullptr,
                       *f10 = nullptr, *f10b = nullptr, *f95b = nullptr, *f14b = nullptr, *f15 = nullptr, *f18 = nullptr, *f18b = nullptr, *f16 = nullptr, *f125 = nullptr, *mono15 = nullptr, *mono11 = nullptr; };
inline Fonts F;
inline ImFont* addOnest(float px, int w, float k) {
  ImGuiIO& io = ImGui::GetIO(); ImFontConfig c; c.FontDataOwnedByAtlas = false; c.OversampleH = 2; c.OversampleV = 1; c.PixelSnapH = true;
  const unsigned char* lat = w >= 700 ? fontdata::onest700lat : w >= 500 ? fontdata::onest500lat : fontdata::onest400lat;
  const unsigned char* cyr = w >= 700 ? fontdata::onest700cyr : w >= 500 ? fontdata::onest500cyr : fontdata::onest400cyr;
  const int nl = w >= 700 ? sizeof(fontdata::onest700lat) : w >= 500 ? sizeof(fontdata::onest500lat) : sizeof(fontdata::onest400lat);
  const int nc = w >= 700 ? sizeof(fontdata::onest700cyr) : w >= 500 ? sizeof(fontdata::onest500cyr) : sizeof(fontdata::onest400cyr);
  static const ImWchar latR[] = {0x0020, 0x024F, 0x2000, 0x206F, 0x20A0, 0x20CF, 0x2100, 0x214F, 0x2190, 0x21FF, 0x2212, 0x2212, 0};
  static const ImWchar cyrR[] = {0x0400, 0x052F, 0x2116, 0x2116, 0};
  static const ImWchar symR[] = {0x2190, 0x21FF, 0x2300, 0x23FF, 0x25A0, 0x25FF, 0x2600, 0x27BF, 0x2900, 0x297F, 0x2B00, 0x2BFF, 0x00D7, 0x00D7, 0};
  px *= 1.275f;  // размер как в CSS (кегль), а не по высоте строки: у Onest (ascent − descent) / em = 1.275
  ImFont* f = io.Fonts->AddFontFromMemoryTTF((void*)lat, nl, px * k, &c, latR);
  c.MergeMode = true; io.Fonts->AddFontFromMemoryTTF((void*)cyr, nc, px * k, &c, cyrR);
  ImFontConfig s; s.MergeMode = true; s.OversampleH = 2; s.GlyphMinAdvanceX = 0;
  io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\seguisym.ttf", px * k, &s, symR);
  return f;
}
inline ImFont* addMono(float px, bool bold, float k) {
  ImFontConfig c; c.FontDataOwnedByAtlas = false; c.OversampleH = 2; px *= 1.32f;  // у JetBrains Mono (ascent − descent) / em = 1.32
  static const ImWchar r[] = {0x0020, 0x00FF, 0};
  return ImGui::GetIO().Fonts->AddFontFromMemoryTTF((void*)(bold ? fontdata::mono700 : fontdata::mono400), bold ? sizeof(fontdata::mono700) : sizeof(fontdata::mono400), px * k, &c, r);
}
inline void loadFonts(float k) {
  F.f13 = addOnest(13, 400, k); F.f13m = addOnest(13, 500, k); F.f13b = addOnest(13, 700, k);
  F.f12 = addOnest(12, 400, k); F.f12m = addOnest(12, 500, k); F.f12b = addOnest(12, 700, k);
  F.f11 = addOnest(11, 400, k); F.f11b = addOnest(11, 600, k); F.f10 = addOnest(10, 400, k); F.f10b = addOnest(10, 700, k); F.f95b = addOnest(9.5f, 700, k);
  F.f14b = addOnest(14, 700, k); F.f15 = addOnest(15, 400, k); F.f18 = addOnest(18, 400, k); F.f18b = addOnest(18, 700, k); F.f16 = addOnest(16, 400, k); F.f125 = addOnest(12.5f, 400, k);
  F.mono15 = addMono(15, true, k); F.mono11 = addMono(11, true, k);
}

// ───────── рисование ─────────
inline ImDrawList* DL() { return ImGui::GetWindowDrawList(); }
inline void rect(ImVec2 a, ImVec2 b, uint32_t bg, float r = 0, uint32_t bd = 0xFFFFFFFF, float bw = 1, float ba = 1) {
  if (bg != 0xFFFFFFFF) DL()->AddRectFilled(a, b, C(bg), r);
  if (bd != 0xFFFFFFFF && bw > 0) DL()->AddRect(ImVec2(a.x + bw / 2, a.y + bw / 2), ImVec2(b.x - bw / 2, b.y - bw / 2), C(bd, ba), r, 0, bw);
}
inline ImVec2 textSize(ImFont* f, const char* s) { return f->CalcTextSizeA(f->LegacySize, 1e9f, 0, s); }
/** Текст в прямоугольнике: align 0 — слева, 1 — по центру, 2 — справа; обрезка с «…». */
inline void text(ImVec2 a, ImVec2 b, const char* s, ImFont* f, ImU32 col, int align = 1, float padL = 0, float padR = 0) {
  if (!s || !*s) return;
  const float w = b.x - a.x - padL - padR; std::string t = s; ImVec2 ts = textSize(f, t.c_str());
  if (ts.x > w && w > 8) { const char* ell = "…"; while (!t.empty() && textSize(f, (t + ell).c_str()).x > w) { size_t n = t.size() - 1; while (n > 0 && (t[n] & 0xC0) == 0x80) n--; t.resize(n); } t += ell; ts = textSize(f, t.c_str()); }
  float x = align == 0 ? a.x + padL : align == 2 ? b.x - padR - ts.x : a.x + padL + (w - ts.x) / 2;
  const float y = a.y + (b.y - a.y - f->LegacySize) / 2;
  DL()->PushClipRect(a, b, true); DL()->AddText(f, f->LegacySize, ImVec2(std::floor(x), std::floor(y)), col, t.c_str()); DL()->PopClipRect();
}

// ───────── элементы (как CSS программы) ─────────
struct BtnStyle { uint32_t bg = PAN2, bd = LINE, fg = INK; float r = 5; ImFont* f = nullptr; uint32_t onBg = ACC, onFg = 0xffffff; float bw = 1; };
/** Кнопка по месту (абсолютные координаты окна): button{background:var(--pan2);border:1px solid var(--line);border-radius:5px}, :hover — рамка #4a5260, .on — синяя. */
inline bool button(const char* id, ImVec2 a, ImVec2 sz, const char* label, const BtnStyle& st = BtnStyle(), bool on = false, bool* hovOut = nullptr) {
  ImGui::SetCursorScreenPos(a); ImGui::PushID(id); const bool clicked = ImGui::InvisibleButton("##b", ImVec2(std::max(1.f, sz.x), std::max(1.f, sz.y)));
  const bool hov = ImGui::IsItemHovered(), act = ImGui::IsItemActive(); ImGui::PopID();
  const ImVec2 b(a.x + sz.x, a.y + sz.y);
  const uint32_t bg = on ? st.onBg : st.bg, bd = on ? st.onBg : (hov ? HOVB : st.bd);
  if (bg != 0xFFFFFFFF) DL()->AddRectFilled(a, b, C(bg), st.r);
  if (act && !on) DL()->AddRectFilled(a, b, IM_COL32(255, 255, 255, 18), st.r);
  if (bd != 0xFFFFFFFF && st.bw > 0) DL()->AddRect(ImVec2(a.x + .5f, a.y + .5f), ImVec2(b.x - .5f, b.y - .5f), C(bd), st.r, 0, st.bw);
  text(a, b, label, st.f ? st.f : F.f13, C(on ? st.onFg : st.fg), 1);
  if (hovOut) *hovOut = hov;
  return clicked;
}
/** select программы: фон pan2, рамка line, текст и «⌄» справа. Возвращает true по щелчку (открыть список). */
inline bool selectBox(const char* id, ImVec2 a, ImVec2 sz, const char* value, ImFont* f = nullptr, uint32_t bg = PAN2, uint32_t bd = LINE, uint32_t fg = INK, float padL = 6) {
  ImGui::SetCursorScreenPos(a); ImGui::PushID(id); const bool c = ImGui::InvisibleButton("##s", sz); const bool hov = ImGui::IsItemHovered(); ImGui::PopID();
  const ImVec2 b(a.x + sz.x, a.y + sz.y);
  if (bg != 0xFFFFFFFF) DL()->AddRectFilled(a, b, C(bg), 5);
  if (bd != 0xFFFFFFFF) DL()->AddRect(ImVec2(a.x + .5f, a.y + .5f), ImVec2(b.x - .5f, b.y - .5f), C(hov ? HOVB : bd), 5.f, 0, 1.f);
  text(a, ImVec2(b.x - 18, b.y), value, f ? f : F.f12, C(fg), 0, padL);
  const float cx = b.x - 11, cy = a.y + sz.y / 2; DL()->AddLine(ImVec2(cx - 4, cy - 2), ImVec2(cx, cy + 2), C(fg), 1.6f); DL()->AddLine(ImVec2(cx, cy + 2), ImVec2(cx + 4, cy - 2), C(fg), 1.6f);
  return c;
}
/** Галочка: input[type=checkbox]{18px; accent-color:var(--acc)}. */
inline bool checkbox(const char* id, ImVec2 a, bool* v, float s = 18) {
  ImGui::SetCursorScreenPos(a); ImGui::PushID(id); const bool c = ImGui::InvisibleButton("##c", ImVec2(s, s)); ImGui::PopID(); if (c) *v = !*v;
  const ImVec2 b(a.x + s, a.y + s);
  if (*v) { DL()->AddRectFilled(a, b, C(ACC), 3); DL()->AddPolyline(std::array<ImVec2, 3>{ImVec2(a.x + 4, a.y + 9.5f), ImVec2(a.x + 7.5f, a.y + 13), ImVec2(a.x + 14, a.y + 5.5f)}.data(), 3, C(0xffffff), 0, 2.2f); }
  else { DL()->AddRectFilled(a, b, C(0x3b3b3b), 3); DL()->AddRect(a, b, C(0x858585), 3.f, 0, 1.f); }
  return c;
}
/** Вкладки панели: .dk-tab{padding:0 10px; font:500 12px}, .on — фон pan2, снизу синяя черта 2px. Возвращает индекс выбранной. */
inline int tabs(const char* id, ImVec2 a, float w, const char* const* names, int n, int cur) {
  float x = a.x; int r = cur;
  for (int i = 0; i < n; i++) {
    const float tw = textSize(F.f12m, names[i]).x + 20; const ImVec2 p(x, a.y), q(x + tw, a.y + 26);
    if (q.x > a.x + w + 1) break;
    ImGui::SetCursorScreenPos(p); ImGui::PushID(id); ImGui::PushID(i);
    if (ImGui::InvisibleButton("##t", ImVec2(tw, 26))) r = i;
    const bool hov = ImGui::IsItemHovered(); ImGui::PopID(); ImGui::PopID();
    if (i == cur) { DL()->AddRectFilled(p, q, C(PAN2)); DL()->AddRectFilled(ImVec2(p.x, q.y - 2), q, C(ACC)); }
    text(p, ImVec2(q.x, q.y - 1), names[i], F.f12m, C(i == cur || hov ? INK : MUTE), 1);
    x = q.x;
  }
  return r;
}
/** Панель (.dk-st): фон pan, скругление 8, рамка line; шапка 27 px со вкладками. Возвращает прямоугольник тела. */
inline void panelFrame(ImVec2 a, ImVec2 b) { DL()->AddRectFilled(a, b, C(PAN), 8); DL()->AddRect(ImVec2(a.x + .5f, a.y + .5f), ImVec2(b.x - .5f, b.y - .5f), C(LINE), 8.f, 0, 1.f); }

/** Колесо мыши меняет число, только если на это поле сначала нажали (поле обводится синей рамкой).
    Щелчок в другое место снимает выбор — колесо снова прокручивает окно. Вызывать сразу после элемента поля. */
inline ImGuiID wheelArmed = 0; inline int wheelArmF = -1;
inline bool wheelEdit = false;  // колесом числа пока не меняем (просьба): колесо только прокручивает окно
inline bool wheelOk() {
  if (!wheelEdit) return false;
  const ImGuiID id = ImGui::GetItemID(); if (!id) return false;
  if (ImGui::IsItemActivated() || ImGui::IsItemClicked(0)) { wheelArmed = id; wheelArmF = ImGui::GetFrameCount(); }
  if (wheelArmed != id) return false;
  ImGui::GetWindowDrawList()->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), IM_COL32(0x4a, 0x90, 0xe8, 220), 2, 0, 1.5f);
  if (!ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)) return false;
  ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY); return ImGui::GetIO().MouseWheel != 0; }
/** В конце кадра: щелчок не по выбранному полю — выбор колеса снимается. */
inline void wheelFrameEnd() { if ((ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1)) && wheelArmF != ImGui::GetFrameCount()) wheelArmed = 0; }


// ───────── единый стиль окон-диалогов (обновление, ход загрузки, имя…): карточка, синяя полоса, значок «S» ─────────
inline int dlgPushC = 0, dlgPushV = 0;
inline void dlgStyle() {
  ImGui::PushStyleColor(ImGuiCol_PopupBg, V(0x14171d)); ImGui::PushStyleColor(ImGuiCol_Border, V(0x2a3a58)); ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.02f, 0.03f, 0.06f, 0.55f));
  ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x0d1017)); ImGui::PushStyleColor(ImGuiCol_Text, V(0xe8ecf3)); ImGui::PushStyleColor(ImGuiCol_TextDisabled, V(0x8792a6));
  dlgPushC = 6;
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22, 20)); ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1);
  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 8)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 8));
  dlgPushV = 6; }
inline void dlgUnstyle() { ImGui::PopStyleVar(dlgPushV); ImGui::PopStyleColor(dlgPushC); }
/** Открыть диалог: заголовок, подзаголовок, значок. Ширина фиксированная, высота по содержимому. */
inline bool dlgBegin(const char* id, const char* title, const char* sub = nullptr, float w = 480) {
  dlgStyle(); ImGui::SetNextWindowSizeConstraints(ImVec2(w, 0), ImVec2(w, 4000));
  if (!ImGui::BeginPopupModal(id, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) { dlgUnstyle(); return false; }
  ImDrawList* d = ImGui::GetWindowDrawList(); const ImVec2 p = ImGui::GetWindowPos(); const float W = ImGui::GetWindowWidth();
  d->AddRectFilledMultiColor(ImVec2(p.x + 12, p.y + 1), ImVec2(p.x + W - 12, p.y + 4), C(0x2b5fd0), C(0x6aaeff), C(0x6aaeff), C(0x2b5fd0));  // синяя полоса сверху
  const ImVec2 c = ImGui::GetCursorScreenPos(); const float S = 38;
  d->AddRectFilled(c, ImVec2(c.x + S, c.y + S), C(0x1d3e7a), 9); d->AddRect(c, ImVec2(c.x + S, c.y + S), C(0x3a6fd8), 9, 0, 1.f);
  text(c, ImVec2(c.x + S, c.y + S), "S", F.f18b ? F.f18b : F.f14b, C(0xffffff), 1);
  const float tx = c.x + S + 14; const float tw = W - 44 - S - 14;
  if (sub && *sub) { text(ImVec2(tx, c.y - 1), ImVec2(tx + tw, c.y + 21), title, F.f16 ? F.f16 : F.f14b, C(0xffffff), 0); text(ImVec2(tx, c.y + 20), ImVec2(tx + tw, c.y + S), sub, F.f12, C(0x8792a6), 0); }
  else text(ImVec2(tx, c.y), ImVec2(tx + tw, c.y + S), title, F.f16 ? F.f16 : F.f14b, C(0xffffff), 0);
  ImGui::Dummy(ImVec2(W - 44, S + 6));
  const ImVec2 l = ImGui::GetCursorScreenPos(); d->AddLine(ImVec2(p.x + 1, l.y), ImVec2(p.x + W - 1, l.y), C(0x232a37)); ImGui::Dummy(ImVec2(0, 8));
  return true; }
inline void dlgEnd() { ImGui::EndPopup(); dlgUnstyle(); }
/** Кнопка диалога: основная — синяя, обычная — тёмная. */
inline bool dlgButton(const char* l, bool primary, float w = 0) {
  ImGui::PushStyleColor(ImGuiCol_Button, V(primary ? 0x2b5fd0 : 0x232a37)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, V(primary ? 0x3a73ea : 0x2e3748)); ImGui::PushStyleColor(ImGuiCol_ButtonActive, V(primary ? 0x2251b8 : 0x1b212c));
  ImGui::PushStyleColor(ImGuiCol_Text, V(primary ? 0xffffff : 0xd5dbe6)); const bool r = ImGui::Button(l, ImVec2(w, 0)); ImGui::PopStyleColor(4); return r; }
/** Кнопки справа внизу: курсор в позицию, чтобы ряд шириной total встал вправо. */
inline void dlgRight(float total) { ImGui::Dummy(ImVec2(0, 4)); const float avail = ImGui::GetContentRegionAvail().x; ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.f, avail - total)); }
/** Полоса хода: скруглённая, с бликом; fr<0 — бегущая (размер ещё неизвестен). Подписи слева и справа под полосой. */
inline void dlgProgress(float fr, const char* left, const char* right) {
  ImDrawList* d = ImGui::GetWindowDrawList(); const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x, h = 10;
  d->AddRectFilled(a, ImVec2(a.x + w, a.y + h), C(0x0b0e14), h / 2); d->AddRect(a, ImVec2(a.x + w, a.y + h), C(0x222a38), h / 2);
  if (fr >= 0) { const float x = a.x + w * std::max(0.f, std::min(1.f, fr)); if (x > a.x + 2) {
      d->AddRectFilled(a, ImVec2(std::max(x, a.x + h), a.y + h), C(0x2b5fd0), h / 2);
      d->AddRectFilled(ImVec2(a.x + 3, a.y + 2), ImVec2(std::max(x - 3, a.x + 4), a.y + 4), IM_COL32(255, 255, 255, 46), 2);
      const float t = float(ImGui::GetTime()); const float sx = a.x + std::fmod(t * 160.f, std::max(1.f, x - a.x + 60)) - 30;  // бегущий блик по заполненной части
      d->PushClipRect(a, ImVec2(x, a.y + h), true); d->AddRectFilledMultiColor(ImVec2(sx, a.y), ImVec2(sx + 30, a.y + h), IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 60), IM_COL32(255, 255, 255, 60), IM_COL32(255, 255, 255, 0)); d->PopClipRect(); } }
  else { const float t = float(ImGui::GetTime()); const float bw = w * 0.28f, sx = a.x + std::fmod(t * 0.6f, 1.f) * (w + bw) - bw; d->PushClipRect(a, ImVec2(a.x + w, a.y + h), true); d->AddRectFilled(ImVec2(sx, a.y), ImVec2(sx + bw, a.y + h), C(0x2b5fd0), h / 2); d->PopClipRect(); }
  ImGui::Dummy(ImVec2(w, h + 6)); const ImVec2 b = ImGui::GetCursorScreenPos();
  if (left) text(b, ImVec2(b.x + w, b.y + 18), left, F.f12, C(0xc7cfdc), 0);
  if (right) text(b, ImVec2(b.x + w, b.y + 18), right, F.f12b ? F.f12b : F.f12, C(0x6aaeff), 2);
  ImGui::Dummy(ImVec2(w, 20)); }
}  // namespace sk
