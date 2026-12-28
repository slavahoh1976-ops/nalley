// Медиасервер 2 — браузеры как в программе 1.0.x: строка поиска (.sbar), дерево (.tcat/.tnode), списки файлов и композиций (.li), слайсы.
#pragma once
#include <map>
#include <string>
#include "skin.hpp"

namespace brw {
using namespace sk;
constexpr uint32_t BRBG = 0x0b0b0b, SBAR = 0x141414, SIN = 0x1c1c1c, CATC = 0x5ea8ff, TIC = 0xe6e6e6;

inline void fill(ImVec2 a, ImVec2 b, uint32_t c) { DL()->AddRectFilled(a, b, C(c)); }
/** Строка поиска (.sbar 47 px): поле #1c1c1c с ⌕, «×», затем «+» и (у файлов) ▤. Возвращает: 1 — «+», 2 — ▤. */
inline int searchBar(const char* id, char* q, size_t qn, ImVec2 a, float w, bool viewBtn = false, bool viewOn = false) {
  ImGui::PushID(id); fill(a, ImVec2(a.x + w, a.y + 47), SBAR); int r = 0;
  const float rw = viewBtn ? 69 : 38; const ImVec2 fa(a.x + 6, a.y + 6), fb(a.x + w - rw, a.y + 40);
  DL()->AddRectFilled(fa, fb, C(SIN), 2);
  { const ImVec2 c(fa.x + 16, fa.y + 18); DL()->AddCircle(ImVec2(c.x + 1.5f, c.y - 1.5f), 4.2f, C(SELG), 16, 2.2f); DL()->AddLine(ImVec2(c.x - 1.5f, c.y + 1.5f), ImVec2(c.x - 5, c.y + 5), C(SELG), 2.4f); }  // ⌕
  ImGui::SetCursorScreenPos(ImVec2(fa.x + 19, fa.y + 4)); ImGui::SetNextItemWidth(fb.x - fa.x - 19 - 30);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 6)); ImGui::PushFont(F.f13, F.f13->LegacySize);
  ImGui::InputTextWithHint("##q", "Поиск", q, qn); ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor();
  BtnStyle s; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = INK; s.f = F.f18;
  if (button("qx", ImVec2(fb.x - 29, fa.y + 2), ImVec2(25, 30), "×", s)) q[0] = 0;
  if (button("qadd", ImVec2(fb.x + 6, fa.y + 2), ImVec2(26, 30), "+", s)) r = 1;
  if (viewBtn) { BtnStyle v = s; v.f = F.f16; v.fg = CATC; if (button("fview", ImVec2(fb.x + 38, fa.y + 2), ImVec2(31, 30), viewOn ? "▦" : "▤", v)) r = 2; }
  ImGui::PopID(); return r;
}
/** Заголовок раздела дерева (.tr0 32 px): ▼ ВИДЕОЭФФЕКТЫ 131 — синим. */
inline bool category(const char* id, const char* title, int count, uint32_t col = CATC, bool defOpen = true) {
  const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x; ImGuiStorage* st = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID(id);
  bool open = st->GetBool(key, defOpen); if (ImGui::InvisibleButton(id, ImVec2(w, 32))) { open = !open; st->SetBool(key, open); }
  const float cx = a.x + 9, cy = a.y + 16;
  if (open) DL()->AddTriangleFilled(ImVec2(cx - 5, cy - 3), ImVec2(cx + 5, cy - 3), ImVec2(cx, cy + 4), C(col)); else DL()->AddTriangleFilled(ImVec2(cx - 3, cy - 5), ImVec2(cx - 3, cy + 5), ImVec2(cx + 4, cy), C(col));
  text(ImVec2(a.x + 20, a.y), ImVec2(a.x + w, a.y + 32), title, F.f14b, C(col), 0);
  if (count >= 0) { char n[16]; snprintf(n, sizeof n, "%d", count); const float tw = textSize(F.f14b, title).x; text(ImVec2(a.x + 26 + tw, a.y + 2), ImVec2(a.x + w, a.y + 32), n, F.f12m, C(MUTE), 0); }
  return open;
}
/** Пункт дерева (.tnode 28 px): стрелка (если есть дети), имя 12.5 px, подпись мелко серым. Возвращает 1 — щелчок, 2 — двойной. */
inline std::map<std::string, std::pair<ImVec2, ImVec2>> rects; inline std::map<std::string, int> rectsF; /* кадр, когда пункт был виден */ inline std::string scrollTo;  // проверка: прокрутить список к пункту  // где на экране пункт (для проверки интерфейса)
inline int node(const char* id, const char* name, const char* sub, int depth, bool hasKids, bool* open, bool sel = false) {
  const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x; const float x0 = a.x + 18 * depth; int r = 0;
  ImGui::PushID(id);
  if (hasKids) { ImGui::SetCursorScreenPos(ImVec2(x0, a.y)); if (ImGui::InvisibleButton("##ar", ImVec2(18, 28))) *open = !*open;
    const float cx = x0 + 10, cy = a.y + 14; if (*open) DL()->AddTriangleFilled(ImVec2(cx - 4.5f, cy - 2.5f), ImVec2(cx + 4.5f, cy - 2.5f), ImVec2(cx, cy + 3.5f), C(0xb4bcc8)); else DL()->AddTriangleFilled(ImVec2(cx - 2.5f, cy - 4.5f), ImVec2(cx - 2.5f, cy + 4.5f), ImVec2(cx + 3.5f, cy), C(0xb4bcc8)); }
  ImGui::SetCursorScreenPos(ImVec2(x0 + 18, a.y + 1)); const bool c = ImGui::InvisibleButton("##ti", ImVec2(std::max(10.f, a.x + w - x0 - 18), 27)); const bool hov = ImGui::IsItemHovered();
  if (c) r = 1; if (hov && ImGui::IsMouseDoubleClicked(0)) r = 2;
  const ImVec2 p(x0 + 18, a.y + 1), q(a.x + w, a.y + 28); rects[name] = {p, q}; rectsF[name] = ImGui::GetFrameCount(); if (!scrollTo.empty() && std::string(name).find(scrollTo) != std::string::npos) { ImGui::SetScrollHereY(0.5f); scrollTo.clear(); }
  if (sel) { DL()->AddRectFilled(p, q, C(0x1d2a44), 5); DL()->AddRect(p, q, C(ACC), 5); } else if (hov) DL()->AddRectFilled(p, q, C(PAN2), 5);
  text(ImVec2(p.x + 8, p.y), q, name, F.f125, C(TIC), 0);
  if (sub && *sub) { const float tw = textSize(F.f125, name).x; text(ImVec2(p.x + 14 + tw, p.y + 1), q, sub, F.f11, C(0x8a93a0), 0); }
  { const ImGuiLastItemData keep = ImGui::GetCurrentContext()->LastItemData;  // перетаскивание — с самого пункта, а не с разделителя
    ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 28)); ImGui::Dummy(ImVec2(w, 0)); ImGui::GetCurrentContext()->LastItemData = keep; }
  ImGui::PopID(); return r;
}
/** Строка списка (.li 44 px): картинка 56×32, имя 13/500, подпись 11. */
// gFilesNoThumbs — «Файлы» без миниатюр: глобальный gFilesNoThumbs (запоминается в настройках)
inline int listItem(const char* id, ID3D11ShaderResourceView* thumb, const char* icon, const char* name, const char* info, bool sel) {
  const float RHh = gFilesNoThumbs ? 24.f : 44.f;
  const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x; int r = 0;
  ImGui::PushID(id); if (ImGui::InvisibleButton("##li", ImVec2(w, RHh))) r = 1; const bool hov = ImGui::IsItemHovered(); if (hov && ImGui::IsMouseDoubleClicked(0)) r = 2; ImGui::PopID();
  const ImVec2 b(a.x + w, a.y + RHh); rects[name] = {a, b}; rectsF[name] = ImGui::GetFrameCount(); if (!scrollTo.empty() && std::string(name).find(scrollTo) != std::string::npos) { ImGui::SetScrollHereY(0.5f); scrollTo.clear(); }
  if (sel) { DL()->AddRectFilled(a, b, C(SLOTF), 5); DL()->AddRect(ImVec2(a.x + .5f, a.y + .5f), ImVec2(b.x - .5f, b.y - .5f), C(ACC), 5); } else if (hov) DL()->AddRectFilled(a, b, C(PAN2), 5);
  if (gFilesNoThumbs) { text(ImVec2(a.x + 10, a.y), ImVec2(b.x - 170, b.y), name, F.f13m, C(INK), 0); text(ImVec2(b.x - 168, a.y), ImVec2(b.x - 8, b.y), info, F.f11, C(MUTE), 2); return r; }  // строкой: имя слева, сведения справа
  const ImVec2 ta(a.x + 5, a.y + 6), tb(ta.x + 56, ta.y + 32);
  if (thumb) DL()->AddImage((ImTextureID)(intptr_t)thumb, ta, tb); else { DL()->AddRectFilled(ta, tb, C(0x241d3a), 3); if (icon) text(ta, tb, icon, F.f13b, C(0xb9a2ff)); }
  text(ImVec2(tb.x + 8, a.y + 4), ImVec2(b.x - 6, a.y + 22), name, F.f13m, C(INK), 0);
  text(ImVec2(tb.x + 8, a.y + 24), ImVec2(b.x - 6, a.y + 38), info, F.f11, C(MUTE), 0);
  return r;
}
inline void empty(const char* t) {
  const float w = ImGui::GetContentRegionAvail().x; ImGui::Dummy(ImVec2(w, 20));
  ImGui::PushStyleColor(ImGuiCol_Text, V(MUTE)); ImGui::PushFont(F.f13, F.f13->LegacySize);
  const float tw = std::min(w - 8, textSize(F.f13, t).x); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(4.f, (w - tw) / 2)); ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + w - 8);
  ImGui::TextWrapped("%s", t); ImGui::PopTextWrapPos(); ImGui::PopFont(); ImGui::PopStyleColor();
}
/** Тело браузера: фон #0b0b0b, поиск сверху, ниже прокручиваемый список с полями 8 px. */
inline bool beginList(const char* id) {
  const ImVec2 a = ImGui::GetCursorScreenPos(); const ImVec2 av = ImGui::GetContentRegionAvail();
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
  const bool r = ImGui::BeginChild(id, av, ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground); (void)a; return r;
}
inline void endList() { ImGui::EndChild(); ImGui::PopStyleVar(2); }

}  // namespace brw
