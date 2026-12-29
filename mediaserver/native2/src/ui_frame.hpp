// Медиасервер 2 — окно как у программы 1.0.x: заголовок, меню, панели (как #dock), сетка клипов, панель транспорта, мониторы, строка состояния.
// Все размеры — из замеров страницы 1.0.x (Chrome, 1600×900). Подключается в main.cpp после всех данных программы.
#pragma once

namespace ui {
inline ImRect xfBtnRc[2]; inline float xfMid = 0;  // кнопки A/B кроссфейдера (для проверок)
using namespace sk;

// ───────── раскладка панелей (как #dock программы: колонки и стопки со вкладками, разделители 6 px) ─────────
struct Layout { float colL = 0.6669f, topL = 0.6303f, topR = 0.5351f, monL = 0.5f; };
void layerMenu(int li); void colMenu(int c); void deckMenu(); void groupMenu(); void cellMenu(int li, int c); void menuItems(int i); uint32_t learnColor(); void createBindHere(); void setLearn(int m); void mHead(const std::string& t); bool mMenu(const char* label, bool enabled = true); bool mItem(const char* t, const char* k = nullptr, bool chk = false, const char* dis = nullptr);

/** Оформление меню как .ctx 1.0.x: тёмная панель, скругление 8, рамка, отступы, шрифт 13. */
struct MenuSt { MenuSt() { ImGui::PushStyleColor(ImGuiCol_PopupBg, V(0x1b1e24)); ImGui::PushStyleColor(ImGuiCol_Border, V(0x2c313a)); ImGui::PushStyleColor(ImGuiCol_HeaderHovered, V(0x2a3140)); ImGui::PushStyleColor(ImGuiCol_Header, V(0x2a3140)); ImGui::PushStyleColor(ImGuiCol_Separator, V(0x2c313a));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8); ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 9)); ImGui::PushFont(F.f13, F.f13->LegacySize); }
  ~MenuSt() { ImGui::PopFont(); ImGui::PopStyleVar(4); ImGui::PopStyleColor(5); } };
inline Layout LY;
bool selValid();
inline std::set<std::pair<int, int>> mSel;  // выделено несколько клипов (Shift+щелчок, Ctrl+A); главный — A.selL/selC
inline int tabLB = 0, tabRT = 0, tabRB = 0; inline int colSel = 0; inline bool colPropOpen = false;  // выбранные вкладки стопок
inline float gridH = -1;                     // высота области сетки (как .top программы; −1 — по месту)

/** Разделитель: тянуть мышью — меняет долю. */
inline void splitter(const char* id, ImVec2 a, ImVec2 sz, bool vert, float& ratio, float total) {
  ImGui::SetCursorScreenPos(a); ImGui::InvisibleButton(id, sz);
  if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(vert ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_ResizeNS);
  if (ImGui::IsItemActive() && total > 1) ratio = std::max(0.15f, std::min(0.85f, ratio + (vert ? ImGui::GetIO().MouseDelta.x : ImGui::GetIO().MouseDelta.y) / total));
}
/** Тело панели — дочернее окно без фона по прямоугольнику. */
inline bool wheelEaten = false; inline float gridSX = 0, gridSY = 0; inline int gridScrollReset = 0;  // колесо уже занято ручкой под мышью (фейдер, длительность) — сетку не прокручивать
inline bool beginBody(const char* id, ImVec2 a, ImVec2 b, ImGuiWindowFlags fl = 0, uint32_t bg = 0xFFFFFFFF) {
  ImGui::SetCursorScreenPos(a);
  if (bg != 0xFFFFFFFF) ImGui::GetWindowDrawList()->AddRectFilled(a, b, C(bg));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
  const bool r = ImGui::BeginChild(id, ImVec2(b.x - a.x, b.y - a.y), ImGuiChildFlags_None, fl | ImGuiWindowFlags_NoBackground);
  ImGui::PopStyleVar(); return r;
}
inline void endBody() { ImGui::EndChild(); }

// ───────── мелкие элементы сетки ─────────
inline BtnStyle bs(ImFont* f, uint32_t bg = PAN2, uint32_t fg = INK) { BtnStyle s; s.f = f; s.bg = bg; s.fg = fg; return s; }
/** Горизонтальный фейдер строки композиции (.hfad 64×24, ярлык 22×20 едет по значению). */
inline void hfader(const char* id, ImVec2 a, float& v, float vmax, const char* lab, uint32_t chip, uint32_t chipFg) {
  const ImVec2 b(a.x + 64, a.y + 24); rect(a, b, FAD, 4);
  ImGui::SetCursorScreenPos(a); ImGui::PushID(id); ImGui::InvisibleButton("##h", ImVec2(64, 24));
  if (ImGui::IsItemActive()) v = std::max(0.f, std::min(vmax, v + ImGui::GetIO().MouseDelta.x / 42.f * vmax));
  if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) wheelEaten = true, v = std::max(0.f, std::min(vmax, v + ImGui::GetIO().MouseWheel * vmax * 0.02f));
  if (ImGui::IsItemHovered() && (ImGui::IsMouseDoubleClicked(0) || ImGui::IsMouseClicked(1))) v = 1.f;  // двойной или правый щелчок — 100 %
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s: %.0f %%", lab[0] == 'M' ? "Мастер композиции" : "Скорость композиции", v * 100);
  ImGui::PopID();
  const float x = a.x + (v / vmax) * 42; const ImVec2 p(x, a.y + 2), q(x + 22, a.y + 22);
  DL()->AddRectFilled(p, q, C(chip), 3); text(p, q, lab, F.f10b, C(chipFg));
}
/** Вертикальный фейдер слоя (.lf 26×88: черта 2×78, ярлык 26×20 сверху по значению; у звука — индикаторы по краям). */
inline bool vfader(const char* id, ImVec2 a, float& v, const char* lab, uint32_t chip, uint32_t chipFg, bool meters = false, float lvL = 0, float lvR = 0, bool dim = false) {
  const ImVec2 b(a.x + 26, a.y + 88); rect(a, b, FAD, 4);
  DL()->AddRectFilled(ImVec2(a.x + 12, a.y + 10), ImVec2(a.x + 14, a.y + 88), C(0x2a3a35), 1);
  if (meters) for (int k = 0; k < 2; k++) { const float x0 = k ? a.x + 22 : a.x; DL()->AddRectFilled(ImVec2(x0, a.y + 2), ImVec2(x0 + 4, a.y + 86), C(0x1a2027), 2);
    const float lv = std::min(1.f, k ? lvR : lvL); if (lv > 0.001f) { const float y0 = a.y + 86 - 84 * lv;
      DL()->AddRectFilledMultiColor(ImVec2(x0, y0), ImVec2(x0 + 4, a.y + 86), lv > 0.84f ? C(0xff3b5c) : C(0x2fd67a), lv > 0.84f ? C(0xff3b5c) : C(0x2fd67a), C(0x2fd67a), C(0x2fd67a)); } }
  ImGui::SetCursorScreenPos(a); ImGui::PushID(id); ImGui::InvisibleButton("##v", ImVec2(26, 88)); bool clicked = false;
  if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 2)) v = std::max(0.f, std::min(1.f, v - ImGui::GetIO().MouseDelta.y / 68.f));
  if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) wheelEaten = true, v = std::max(0.f, std::min(1.f, v + ImGui::GetIO().MouseWheel * 0.02f));
  if (ImGui::IsItemDeactivated() && !ImGui::IsMouseDragPastThreshold(0, 2)) clicked = true;
  if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(1)) v = 1;  // правый щелчок — 100 %
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s: %.0f %%", lab[0] == 'M' ? "Мастер слоя" : lab[0] == 'A' ? "Громкость слоя (щелчок — выкл/вкл звук)" : "Видео: прозрачность (щелчок — выкл/вкл видео)", v * 100);
  ImGui::PopID();
  const float y = a.y + (1 - v) * 68; const ImVec2 p(a.x, y), q(a.x + 26, y + 20);
  DL()->AddRectFilled(p, q, C(dim ? 0x30343c : chip), 3); text(p, q, lab, F.f10b, C(dim ? 0x6b7280 : chipFg));
  return clicked;
}

// ───────── сетка клипов ─────────
constexpr float ROWS = 26;  // слой «в строку»
constexpr float GX = 6, ROWC = 52, ROWL = 88, ROWG = 58, GAP = 4, COL0 = 260, COL1 = 124, CW = 112, CH = 88;
constexpr uint32_t GRPC = 0x8a7dff;  // цвет группы по умолчанию (как --gc 1.0.x)
inline float colX(int c) { return GX + COL0 + GAP + COL1 + GAP + c * (CW + GAP); }
inline void blendMenu(int& v, bool clip) {
  if (ImGui::BeginPopup("blend")) { const int n = clip ? kBlendN + 1 : kBlendN; for (int i = 0; i < n; i++) if (ImGui::MenuItem(clip ? kBlendClip[i] : kBlend[i], nullptr, v == i)) v = i; ImGui::EndPopup(); }
}
inline ImU32 C_(uint32_t c) { return C(c); }
/** Миниатюра клипа в прямоугольнике (видео — кадр, генератор — его цвет и имя, NDI — значок). */
inline void clipThumb(Clip& K, ImVec2 a, ImVec2 b) {
  if (!K.thumbF.empty()) if (auto t = customThumb(K.thumbF)) { DL()->AddImage((ImTextureID)(intptr_t)t, a, b); return; }  // своя миниатюра
  if (K.media >= 0) { if (auto m = A.byId(K.media)) if (auto t = A.thumbTex(*m)) { DL()->AddImage((ImTextureID)(intptr_t)t, a, b); return; } }
  else if (K.gen >= 0 || K.cgen >= 0) { if (auto t = genThumbSrv(K)) { DL()->AddImage((ImTextureID)(intptr_t)t, a, b); return; } DL()->AddRectFilled(a, b, C(SLOTF)); }
  else if (!K.ndi.empty()) { DL()->AddRectFilledMultiColor(a, b, C_(0x3c1846), C_(0x5a1e64), C_(0x281232), C_(0x1e0e26)); text(a, b, "NDI", F.f13b, C(0xe696ff)); }
  else if (!K.cam.empty()) { DL()->AddRectFilledMultiColor(a, b, C_(0x123a2c), C_(0x1a5a40), C_(0x0e2a20), C_(0x0a1e18)); text(a, b, "● КАМЕРА", F.f12b, C(0x6af0c8)); }
  else if (K.rtr >= 0) { DL()->AddRectFilledMultiColor(a, b, C_(0x14304e), C_(0x1d4a78), C_(0x10243a), C_(0x0c1a2c)); text(a, b, "⇄ МАРШРУТ", F.f12b, C(0x8cc4ff)); }
}
inline std::string clipName(const Clip& K) {
  if (K.media >= 0) { if (auto m = A.byId(K.media)) { std::string n = m->name; const size_t d = n.find_last_of('.'); return d == std::string::npos ? n : n.substr(0, d); } }
  if (K.cgen >= 0) return cg::kG[K.cgen].n;
  if (K.gen >= 0) return m2::kGen[K.gen].n;
  if (!K.ndi.empty()) return K.ndi;
  if (!K.cam.empty()) return K.cam;
  if (K.rtr == 2) return "Маршрут: композиция";
  if (K.rtr >= 0 && K.rtL < (int)A.layers.size()) return "Маршрут: " + A.layers[K.rtL].name + (K.rtr == 1 ? " · кол. " + std::to_string(K.rtC + 1) : "");
  if (K.rtr >= 0) return "Видеомаршрутизатор";
  return {};
}
void genDrop(int li, int c, int g, int preset);
void cgenDrop(int li, int c, int k);
inline void cellDrops(Layer& L, int li, int c) {
  Clip& K = L.cell(c);
  { Group* G = L.grp ? grpById(L.grp) : nullptr; if (L.lock || (G && G->lock)) return; }  // слой или группа закрыты — бросать нельзя (как в 1.0.x)
  if (ImGui::BeginDragDropTarget()) {
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("MEDIA")) { K = Clip(); K.media = *(const int*)p->Data; A.selL = li; A.selC = c; }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("FPATH")) { K = Clip(); K.media = A.addFile(wd((const char*)p->Data)); A.selL = li; A.selC = c; }  // файл из папки (блок «Файлы»)
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("CAM")) { K = Clip(); K.cam = (const char*)p->Data; A.selL = li; A.selC = c; }
    if (ImGui::AcceptDragDropPayload("RTR")) { K = Clip(); K.rtr = 0; K.rtL = li > 0 ? li - 1 : std::min(1, (int)A.layers.size() - 1); A.selL = li; A.selC = c; }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("NDI")) { K = Clip(); K.ndi = (const char*)p->Data; A.selL = li; A.selC = c; }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("CGEN")) { cgenDrop(li, c, *(const int*)p->Data); }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("GENP")) { const int* d = (const int*)p->Data; genDrop(li, c, d[0], d[1]); }
    if (!K.empty()) if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("FX")) { const FxDrag* d = (const FxDrag*)p->Data; addFx(K.fx, d->def, d->preset); A.selL = li; A.selC = c; }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("CELL")) { const int* s = (const int*)p->Data; if (s[0] != li || s[1] != c) { Clip t = A.layers[s[0]].cell(s[1]); if (ImGui::GetIO().KeyCtrl) K = t; else { A.layers[s[0]].cell(s[1]) = K; K = t; } A.selL = li; A.selC = c; } }
    ImGui::EndDragDropTarget(); }
}
/** Ячейка (.slot 112×88: картинка 110×66, подпись 20 px; играет — рамка 2 px и подпись красные). */
inline uint32_t mixC(uint32_t a, uint32_t b, float k) { auto ch = [&](int sh) { return uint32_t(((a >> sh) & 255) * k + ((b >> sh) & 255) * (1 - k) + .5f) << sh; }; return ch(16) | ch(8) | ch(0); }
inline void slot(Layer& L, int li, int c, ImVec2 a) {
  if (L.cmpct) {  // «в строку» (.slot.cmp): только подпись 26 px; щелчок — запуск, Ctrl — выбрать, правый — меню
    { const ImVec2 cm = DL()->GetClipRectMin(), cx = DL()->GetClipRectMax(); const ImVec2 ra(std::max(a.x, cm.x), std::max(a.y, cm.y)), rb(std::min(a.x + CW, cx.x), std::min(a.y + ROWS, cx.y)); if (rb.x - ra.x > 8 && rb.y - ra.y > 8) cellRects.push_back({ra, rb, li, c}); }
    Clip& K = L.cell(c); const bool has = !K.empty(), on = L.isLive(c), sel = (A.selL == li && A.selC == c) || mSel.count({li, c}); const ImVec2 b(a.x + CW, a.y + ROWS);
    ImGui::SetCursorScreenPos(a); ImGui::PushID(c); ImGui::InvisibleButton("cc", ImVec2(CW, ROWS));
    if (ImGui::IsItemClicked(0) && learnMode) learnPick(0, li, c);  // ярлык: выбрали цель — и мышь работает как обычно
    if (ImGui::IsItemClicked(0) && ImGui::GetIO().KeyShift && has) { if (mSel.empty() && selValid() && !A.layers[size_t(A.selL)].cell(A.selC).empty()) mSel.insert({A.selL, A.selC}); if (!mSel.erase({li, c})) mSel.insert({li, c}); A.selL = li; A.selC = c; colPropOpen = false; }  // Shift — добавить в выделение / убрать
  else if (ImGui::IsItemClicked(0)) { mSel.clear(); colPropOpen = false; if (!has) { if (!L.lock) A.stopLayer(li); A.selL = li; A.selC = c; } else if (ImGui::GetIO().KeyCtrl) { A.selL = li; A.selC = c; } else if (on && K.trig == 2) A.stopLayer(li); else { A.triggerQ(li, c); if (K.tgtEff() != 1) { A.selL = li; A.selC = c; } } }
    if (has && K.trig == 1 && ImGui::IsItemDeactivated() && L.isLive(c)) A.stopLayer(li);
    if (has && ImGui::BeginDragDropSource()) { int s2[2] = {li, c}; ImGui::SetDragDropPayload("CELL", s2, sizeof s2); ImGui::TextUnformatted(clipName(K).c_str()); ImGui::EndDragDropSource(); }
    cellDrops(L, li, c);
    if (ImGui::IsItemClicked(1)) { A.selL = li; A.selC = c; colPropOpen = false; }
    if (MenuSt ms; ImGui::BeginPopupContextItem("cm")) { cellMenu(li, c); ImGui::EndPopup(); }
    ImGui::PopID();
    DL()->AddRectFilled(a, b, C(on ? LIVE : has ? (K.color ? mixC(K.color, SLOTNM, .55f) : SLOTNM) : SLOT), 5);
    if (has && K.color && !on) DL()->AddRectFilled(a, ImVec2(a.x + 3, b.y), C(K.color));
    if (has) text(a, b, clipName(K).c_str(), F.f11, C(on ? 0xffffff : INK), 0, 6, 6);
    if (sel) DL()->AddRect(a, b, C(SELG), 5, 0, 2.f); else if (on) DL()->AddRect(a, b, C(LIVE), 5, 0, 2.f);
    if (on) { const double ps = A.posOf(L.curId); if (ps >= 0) DL()->AddRectFilled(ImVec2(a.x + 2, b.y - 3), ImVec2(a.x + 2 + float((CW - 4) * ps), b.y - 1), C(0xffffff)); }
    if (A.pending(li, c)) DL()->AddRect(a, b, IM_COL32(255, 176, 46, int(120 + 135 * std::fabs(std::sin(ImGui::GetTime() * 8)))), 5, 0, 2.5f);
    if (learnMode) { const bool lt = learnSel(0, li, c); DL()->AddRect(a, b, C(lt ? learnColor() : (learnColor() >> 1 & 0x7f7f7f)), 5, 0, lt ? 3.f : 1.f); }
    return; }
  { const ImVec2 cm = DL()->GetClipRectMin(), cx = DL()->GetClipRectMax(); const ImVec2 ra(std::max(a.x, cm.x), std::max(a.y, cm.y)), rb(std::min(a.x + CW, cx.x), std::min(a.y + CH, cx.y));
    if (rb.x - ra.x > 8 && rb.y - ra.y > 8) cellRects.push_back({ra, rb, li, c}); }  // только видимая часть ячейки: бросок файла из Проводника не уходит в спрятанную
  Clip& K = L.cell(c); const bool has = !K.empty(), on = L.isLive(c), sel = (A.selL == li && A.selC == c) || mSel.count({li, c});
  const ImVec2 b(a.x + CW, a.y + CH); const float bw = on ? 2.f : 1.f;
  DL()->AddRectFilled(a, b, C(SLOT), 6);
  const ImVec2 ta(a.x + bw, a.y + bw), tb(b.x - bw, a.y + bw + (on ? 64 : 66)), na(a.x + bw, tb.y), nb(b.x - bw, b.y - bw);
  ImGui::SetCursorScreenPos(ta); ImGui::PushID(c);
  ImGui::InvisibleButton("th", ImVec2(tb.x - ta.x, tb.y - ta.y)); const bool hovT = ImGui::IsItemHovered();
  if (ImGui::IsItemClicked(0) && learnMode) learnPick(0, li, c);  // ярлык: выбрали цель — и мышь работает как обычно
  if (ImGui::IsItemClicked(0) && ImGui::GetIO().KeyShift && has) { if (mSel.empty() && selValid() && !A.layers[size_t(A.selL)].cell(A.selC).empty()) mSel.insert({A.selL, A.selC}); if (!mSel.erase({li, c})) mSel.insert({li, c}); A.selL = li; A.selC = c; colPropOpen = false; }  // Shift — добавить в выделение / убрать
  else if (ImGui::IsItemClicked(0)) { mSel.clear(); colPropOpen = false; if (!has) { if (!L.lock) A.stopLayer(li); A.selL = li; A.selC = c; } else if (ImGui::GetIO().KeyCtrl) { A.selL = li; A.selC = c; } else if (on && K.trig == 2) A.stopLayer(li); else { A.triggerQ(li, c); if (K.tgtEff() != 1) { A.selL = li; A.selC = c; } } }  // картинка: запуск и превью этого клипа; пустая — слой гаснет, как в 1.0.x и Resolume
  if (has && K.trig == 1 && ImGui::IsItemDeactivated() && L.isLive(c)) A.stopLayer(li);  // «пианино»: отпустил — слой гаснет
  cellDrops(L, li, c);
  if (ImGui::IsItemClicked(1)) { colPropOpen = false;
    if (has && !learnMode) { A.triggerQ(li, c); if (L.cell(c).tgtEff() != 1) { A.selL = li; A.selC = c; } }  // как Resolume: правый щелчок по картинке клипа — тоже запуск; меню — на подписи
    else { A.selL = li; A.selC = c; ImGui::OpenPopup("cm"); } }  // назначение ярлыков: меню ярлыка (как Resolume)
  if (MenuSt ms; ImGui::BeginPopup("cm")) { cellMenu(li, c); ImGui::EndPopup(); }
  ImGui::SetCursorScreenPos(na); ImGui::InvisibleButton("nm", ImVec2(nb.x - na.x, nb.y - na.y)); const bool hovN = ImGui::IsItemHovered();
  if (ImGui::IsItemClicked(0)) { if (!ImGui::GetIO().KeyShift) mSel.clear(); else if (has) { if (mSel.empty() && selValid()) mSel.insert({A.selL, A.selC}); mSel.insert({li, c}); } A.selL = li; A.selC = c; colPropOpen = false; }  // подпись под клипом: выбрать для превью и панели «Клип»
  if (ImGui::IsItemClicked(1)) { A.selL = li; A.selC = c; colPropOpen = false; }
  if (MenuSt ms; ImGui::BeginPopupContextItem("cmn")) { cellMenu(li, c); ImGui::EndPopup(); }  // правый щелчок по подписи — то же меню клипа
  if (has && ImGui::BeginDragDropSource()) { int s2[2] = {li, c}; ImGui::SetDragDropPayload("CELL", s2, sizeof s2); ImGui::TextUnformatted(clipName(K).c_str()); ImGui::TextDisabled("Ctrl — копия"); ImGui::EndDragDropSource(); }  // тащить — только за подпись (как 1.0.x): картинка запускает
  cellDrops(L, li, c);
  ImGui::PopID();
  DL()->AddRectFilled(ta, tb, C(has ? SLOTF : SLOT));
  if (has) clipThumb(K, ta, tb);
  DL()->AddRectFilled(na, nb, C(on ? LIVE : (has && K.color ? mixC(K.color, SLOTNM, .55f) : SLOTNM)), 0); DL()->AddLine(na, ImVec2(nb.x, na.y), C(LINE));
  if (has && K.color) DL()->AddRectFilled(ImVec2(na.x, na.y), ImVec2(na.x + 3, nb.y), C(K.color));  // цвет клипа
  if (has) text(na, nb, clipName(K).c_str(), F.f11, C(on ? 0xffffff : INK), 0, 6, 6);
  if (!K.fx.empty()) { const ImVec2 p(tb.x - 16, ta.y + 3); text(p, ImVec2(p.x + 13, p.y + 14), "ƒ", F.f12b, C(0xb9a2ff)); }
  if (has && K.tcOn) {  // запуск по таймкоду — жёлтая плашка «⏱ ЧЧ:ММ:СС:КК» на картинке, как в 1.0.x
    const char* tl = K.tcv.c_str(); const float w = textSize(F.mono11, tl).x + 26, cxm = (ta.x + tb.x) / 2; const ImU32 yc = C(0xffe14a);  // по центру по горизонтали, как у колонки
    const ImVec2 p0(std::max(ta.x + 2, cxm - w / 2), ta.y + 3), p1(std::min(tb.x - 2, cxm + w / 2), ta.y + 19); DL()->AddRectFilled(p0, p1, IM_COL32(0, 0, 0, 184), 3);
    text(ImVec2(p0.x + 5, p0.y), ImVec2(p0.x + 18, p1.y), "⏱", F.f10, C(0xd8d8d8), 0); text(ImVec2(p0.x + 20, p0.y), p1, tl, F.mono11, yc, 0);  // как у колонки: ⏱ и жёлтый таймкод
    if (ImGui::IsMouseHoveringRect(p0, p1)) ImGui::SetTooltip("Запуск по таймкоду: %s", K.tcv.c_str()); }
  if (on) { const double ps = A.posOf(L.curId); if (ps >= 0) DL()->AddRectFilled(ImVec2(ta.x, tb.y - 3), ImVec2(ta.x + float((tb.x - ta.x) * ps), tb.y), C(ACC)); }
  { int nc; float fr; if (has && A.apPie(li, nc, fr) && nc == c) {  // круг автопилота (.appie): следующая ячейка и сколько прошло
      const ImVec2 ce((ta.x + tb.x) / 2, (ta.y + tb.y) / 2); const float R = 16;  // по центру картинки, крупнее и ярче (не наезжает на плашку ТС)
      DL()->AddCircleFilled(ce, R + 1, IM_COL32(0, 0, 0, 170)); DL()->AddCircle(ce, R, IM_COL32(0x8c, 0xc4, 0xff, 255), 0, 2.5f);
      if (fr > 0.001f) { DL()->PathLineTo(ce); DL()->PathArcTo(ce, R - 4, -IM_PI / 2, -IM_PI / 2 + fr * 2 * IM_PI, 32); DL()->PathFillConvex(IM_COL32(0x6a, 0xae, 0xff, 255)); }
      if (ImGui::IsMouseHoveringRect(ImVec2(ce.x - R, ce.y - R), ImVec2(ce.x + R, ce.y + R))) ImGui::SetTooltip("Автопилот: этот клип запустится следующим"); } }
  if (A.pending(li, c)) DL()->AddRect(a, b, IM_COL32(255, 176, 46, int(120 + 135 * std::fabs(std::sin(ImGui::GetTime() * 8)))), 6, 0, 2.5f);  // ждёт доли (Beat Snap)
  if (learnMode) { const bool lt = learnSel(0, li, c); DL()->AddRect(a, b, C(lt ? learnColor() : (learnColor() >> 1 & 0x7f7f7f)), 6, 0, lt ? 3.f : 1.f); if (const char* bk = bindLabel(0, li, c)) { const ImVec2 m((a.x + b.x) / 2, (a.y + b.y) / 2); DL()->AddRectFilled(ImVec2(a.x + 6, m.y - 11), ImVec2(b.x - 6, m.y + 11), IM_COL32(0, 0, 0, 120), 3); text(ImVec2(a.x, m.y - 11), ImVec2(b.x, m.y + 11), bk, F.f13, C(0xffffff), 1); } }  // как Resolume: клавиша крупно по центру
  const uint32_t bd = on ? LIVE : sel ? ACC : (hovT || hovN) && has ? HOVB : LINE;
  if (has && !on) for (auto& T : A.layers) if (T.isFrom(li, c)) { DL()->AddRect(ImVec2(a.x + 1, a.y + 1), ImVec2(b.x - 1, b.y - 1), C(0xb8b8b8), 6, 0, 2.f);  // клип играет в другом слое (цель «Выбранный/Свободный слой»), как в Resolume — серая рамка
      if (hovT) ImGui::SetTooltip("Играет в слое «%s»", T.name.c_str()); break; }
  DL()->AddRect(ImVec2(a.x + bw / 2, a.y + bw / 2), ImVec2(b.x - bw / 2, b.y - bw / 2), C(bd), 6, 0, bw);
  if (has && hovT) { if (auto m = K.media >= 0 ? A.byId(K.media) : nullptr) ImGui::SetTooltip("%s\n%s · %dx%d · %.2f к/с · %s", m->name.c_str(), m->codec.c_str(), m->w, m->h, m->fps, fmtTime(m->dur).c_str()); }
}
/** Шапка слоя (.lh2 260×88): ✕ 44×63, B и S 62×34, наложение 126×26, фейдеры M/A/V, имя 173×22. */
/** Слой «в строку» (.lh2.cmp): имя, ✕, B, S, фейдер прозрачности — всё в 26 px. */
/** Приём перетаскиваемого эффекта на прямоугольник (заголовок слоя, «Композиция»): рамка-подсветка, по отпусканию — в цепочку. */
inline void fxDropOn(ImRect r, std::vector<FxInst>& ch, int li) { const ImGuiPayload* dp = ImGui::GetDragDropPayload(); if (!dp || !dp->IsDataType("FX")) return;
  if (ImGui::IsMouseHoveringRect(r.Min, r.Max)) ImGui::GetForegroundDrawList()->AddRect(r.Min, r.Max, IM_COL32(150, 110, 255, 230), 5, 0, 2.5f);
  if (ImGui::BeginDragDropTargetCustom(r, ImGui::GetID(&ch))) { if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("FX", ImGuiDragDropFlags_AcceptNoDrawDefaultRect)) { const FxDrag* d = (const FxDrag*)p->Data; addFx(ch, d->def, d->preset);
      if (li >= 0) { A.selL = li; A.selC = -1; tabRB = 1; } else { A.selL = -1; A.selC = -1; tabRB = 0; } } ImGui::EndDragDropTarget(); } }
inline void layerHeadC(Layer& L, int li, ImVec2 a) {
  ImGui::PushID(li); const bool sel = A.selL == li; const ImVec2 b(a.x + COL0, a.y + ROWS);
  DL()->AddRectFilled(a, b, C(PAN)); const float nx1 = b.x - 64 - 3 * 27 - 6; const ImVec2 n0(a.x, a.y), n1(nx1, b.y);
  ImGui::SetCursorScreenPos(n0); ImGui::SetNextItemAllowOverlap(); ImGui::InvisibleButton("ln", ImVec2(n1.x - n0.x, ROWS));  // поверх — кнопка «+» (развернуть): ей отдаём щелчок
  if (ImGui::IsItemClicked(0)) { A.selL = li; A.selC = -1; A.selG = 0; tabRB = 1; }
  if (ImGui::IsItemClicked(1)) { A.selL = li; ImGui::OpenPopup("lctx"); }
  if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) askName("Имя слоя", L.name, [li](const std::string& n) { if (li < (int)A.layers.size()) A.layers[size_t(li)].name = n; });
  if (MenuSt ms; ImGui::BeginPopup("lctx")) { layerMenu(li); ImGui::EndPopup(); }
  DL()->AddRectFilled(n0, n1, C(sel ? SELG : (L.color ? mixC(L.color, PAN2, .35f) : PAN2)), 4); if (L.color) DL()->AddRectFilled(n0, ImVec2(n0.x + 4, n1.y), C(L.color), 2);
  text(n0, n1, L.name.c_str(), F.f12b, C(sel ? 0x04130c : INK), 0, 8, 24);
  { BtnStyle pb; pb.f = F.f14b; pb.bg = 0xFFFFFFFF; pb.bd = 0xFFFFFFFF; pb.fg = INK; pb.r = 3; if (button("lexp", ImVec2(n1.x - 22, n0.y + 4), ImVec2(20, 18), "+", pb)) L.cmpct = false; if (ImGui::IsItemHovered()) ImGui::SetTooltip("Развернуть слой"); }
  BtnStyle b11 = bs(F.f11b); float x = nx1 + 3;
  if (button("lx", ImVec2(x, a.y), ImVec2(26, 26), "✕", bs(F.f13))) A.stopLayer(li); x += 27;
  if (button("byp", ImVec2(x, a.y), ImVec2(26, 26), "B", b11, L.bypass)) L.bypass = !L.bypass; x += 27;
  if (button("solo", ImVec2(x, a.y), ImVec2(26, 26), "S", b11, L.solo)) L.solo = !L.solo; x += 27;
  { const ImVec2 f0(x + 3, a.y + 1); const ImVec2 f1(f0.x + 64, f0.y + 24); rect(f0, f1, FAD, 4); ImGui::SetCursorScreenPos(f0); ImGui::InvisibleButton("op", ImVec2(64, 24)); if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(1)) L.op = 1;
    if (ImGui::IsItemActive()) L.op = std::max(0.f, std::min(1.f, L.op + ImGui::GetIO().MouseDelta.x / 42.f)); if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) wheelEaten = true, L.op = std::max(0.f, std::min(1.f, L.op + ImGui::GetIO().MouseWheel * 0.02f));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Прозрачность слоя: %.0f %%", L.op * 100);
    const float kx = f0.x + L.op * 42; DL()->AddRectFilled(ImVec2(kx, f0.y + 2), ImVec2(kx + 22, f1.y - 2), C(CHIPV), 3); text(ImVec2(kx, f0.y + 2), ImVec2(kx + 22, f1.y - 2), "V", F.f10b, C(0xffffff)); }
  ImGui::PopID();
}
inline void layerHead(Layer& L, int li, ImVec2 a) {
  if (L.cmpct) { layerHeadC(L, li, a); return; }
  fxDropOn(ImRect(a, ImVec2(a.x + COL0, a.y + ROWL)), L.fx, li);  // эффект на заголовок слоя — на весь слой (как Resolume)
  ImGui::PushID(li); const bool sel = A.selL == li;
  DL()->AddRectFilled(a, ImVec2(a.x + COL0, a.y + ROWL), C(PAN));
  if (button("lx", a, ImVec2(44, 63), "✕", bs(F.f18))) A.stopLayer(li);
  BtnStyle b13 = bs(F.f13b);
  if (button("byp", ImVec2(a.x + 47, a.y), ImVec2(62, 34), "B", b13, L.bypass)) L.bypass = !L.bypass;
  if (button("solo", ImVec2(a.x + 112, a.y), ImVec2(62, 34), "S", b13, L.solo)) L.solo = !L.solo;
  if (selectBox("bl", ImVec2(a.x + 47, a.y + 37), ImVec2(126, 26), kBlend[std::max(0, std::min(kBlendN - 1, L.blend))], F.f12)) ImGui::OpenPopup("blend");
  blendMenu(L.blend, false);
  vfader("m", ImVec2(a.x + 176, a.y), L.mst, "M", CHIPM, 0xcfd5de);
  const auto lv = A.layLv(L);
  if (VW.audio && vfader("a", ImVec2(a.x + 205, a.y), L.vol, "A", CHIPA, 0xffffff, true, lv.first, lv.second, L.mute)) L.mute = !L.mute;
  if (vfader("v", ImVec2(a.x + 234, a.y), L.op, "V", CHIPV, 0xffffff, false, 0, 0, L.bypass)) L.bypass = !L.bypass;
  const ImVec2 n0(a.x, a.y + 66), n1(a.x + 173, a.y + 88);
  ImGui::SetCursorScreenPos(n0); ImGui::InvisibleButton("ln", ImVec2(173 - 24, 22));
  if (ImGui::IsItemClicked(0)) { A.selL = li; A.selC = -1; A.selG = 0; tabRB = 1; }
  if (ImGui::IsItemClicked(1)) { A.selL = li; ImGui::OpenPopup("lctx"); }
  if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) askName("Имя слоя", L.name, [li](const std::string& n) { if (li < (int)A.layers.size()) A.layers[size_t(li)].name = n; });
  if (MenuSt ms; ImGui::BeginPopup("lctx")) { layerMenu(li); ImGui::EndPopup(); }
  DL()->AddRectFilled(n0, n1, C(sel ? SELG : (L.color ? mixC(L.color, PAN2, .35f) : PAN2)), 4);
  if (L.color) DL()->AddRectFilled(n0, ImVec2(n0.x + 4, n1.y), C(L.color), 2);  // цвет слоя
  if (L.lock) { const ImVec2 q(n1.x - 40, n0.y + 6); DL()->AddRectFilled(ImVec2(q.x, q.y + 5), ImVec2(q.x + 10, q.y + 12), C(MUTE), 1); DL()->AddRect(ImVec2(q.x + 2, q.y), ImVec2(q.x + 8, q.y + 7), C(MUTE), 3, 0, 1.5f); }  // замок
  text(n0, n1, ((L.maskMode ? "◐ " : "") + L.name).c_str(), F.f12b, C(sel ? 0x04130c : INK), 0, 8, 26);
  if (button("lcmp", ImVec2(a.x + 151, a.y + 68), ImVec2(20, 18), "−", [] { BtnStyle s; s.f = F.f14b; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = INK; s.r = 3; return s; }())) L.cmpct = true;  // «−» — свернуть слой в строку (как в 1.0.x)
  DL()->AddRectFilled(ImVec2(a.x + 151, a.y + 68), ImVec2(a.x + 171, a.y + 86), IM_COL32(0, 0, 0, 64), 3);
  ImGui::PopID();
}
/** Столбец превью и транспорта слоя (.lv 124×88): сейчас в эфире, переход, кнопки, позиция. */
inline void layerLive(Layer& L, int li, ImVec2 a) {
  if (L.cmpct) {  // «в строку»: только транспорт (.lv.cmp)
    ImGui::PushID(1000 + li); const ImVec2 b(a.x + COL1, a.y + ROWS); DL()->AddRectFilled(a, b, C(PAN), 6); DL()->AddRect(ImVec2(a.x + .5f, a.y + .5f), ImVec2(b.x - .5f, b.y - .5f), C(LINE), 6);
    BtnStyle t10 = bs(F.f10); const char* lab[5] = {"⏮", "◀", "❚❚", "▶", "⏭"}; Clip* cur = L.active >= 0 ? &L.live() : nullptr;
    for (int k = 0; k < 5; k++) { const bool on = cur && ((k == 1 && cur->dir < 0) || (k == 2 && cur->dir == 0) || (k == 3 && cur->dir > 0)); char id[8]; snprintf(id, sizeof id, "t%d", k);
      if (button(id, ImVec2(a.x + 3 + k * 24, a.y + 4), ImVec2(22, 18), lab[k], t10, on) && cur) { if (k == 0) L.needPos = true; else if (k == 1) cur->dir = -1; else if (k == 2) cur->dir = 0; else if (k == 3) cur->dir = 1;
        else { for (int c = L.active + 1; c < COLS; c++) if (!L.cell(c).empty()) { A.trigger(li, c); break; } } } }
    if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(1) && !ImGui::IsAnyItemHovered() && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) { A.selL = li; ImGui::OpenPopup("lctx2"); }
    if (MenuSt ms; ImGui::BeginPopup("lctx2")) { layerMenu(li); ImGui::EndPopup(); }
    ImGui::PopID(); return; }
  ImGui::PushID(1000 + li);
  const ImVec2 b(a.x + COL1, a.y + ROWL);
  if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(1) && !ImGui::IsAnyItemHovered() && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) { A.selL = li; ImGui::OpenPopup("lctx2"); }  // правый клик по колонке «в эфире» — меню «Слой», как в 1.0.x
  if (MenuSt ms; ImGui::BeginPopup("lctx2")) { layerMenu(li); ImGui::EndPopup(); } DL()->AddRectFilled(a, b, C(PAN), 6); DL()->AddRect(ImVec2(a.x + .5f, a.y + .5f), ImVec2(b.x - .5f, b.y - .5f), C(LINE), 6);
  if (L.active >= 0) {  // картинка клипа в эфире — на весь блок, как в ячейке сетки (без видео); кнопки и поля — поверх неё
    const ImVec2 ia(a.x + 1, a.y + 1), ib(b.x - 1, b.y - 1); DL()->PushClipRect(ia, ib, true); clipThumb(L.live(), ia, ib);
    DL()->AddRectFilledMultiColor(ImVec2(ia.x, a.y + 40), ib, IM_COL32(0, 0, 0, 40), IM_COL32(0, 0, 0, 40), IM_COL32(0, 0, 0, 170), IM_COL32(0, 0, 0, 170));  // затемнение под кнопками
    DL()->PopClipRect(); DL()->AddRect(ImVec2(a.x + .5f, a.y + .5f), ImVec2(b.x - .5f, b.y - .5f), C(LINE), 6); }
  BtnStyle tq; tq.f = F.f95b; tq.r = 5; tq.onBg = FX;
  const float ix0 = a.x + 3, ix1 = b.x - 3, iw = ix1 - ix0, half = (iw - 4) / 2;  // кнопки — во всю ширину блока
  if (VW.trans && button("tr", ImVec2(ix0, a.y + 44), ImVec2(half, 17), L.trans == 1 ? "Плавно" : "Резко", tq, L.trans == 1)) L.trans = L.trans == 1 ? 0 : 1;
  if (VW.trans) { const ImVec2 p(ix0 + half + 4, a.y + 44), q(ix1, p.y + 17); DL()->AddRectFilled(p, q, C(PAN2), 5); DL()->AddRect(p, q, C(LINE), 5);
    ImGui::SetCursorScreenPos(p); ImGui::InvisibleButton("td", ImVec2(q.x - p.x, 17));
    if (ImGui::IsItemActive()) L.tdur = std::max(0.f, std::min(10.f, L.tdur + ImGui::GetIO().MouseDelta.x * 0.01f));
    if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) wheelEaten = true, L.tdur = std::max(0.f, std::min(10.f, L.tdur + ImGui::GetIO().MouseWheel * 0.1f));
    if (ImGui::IsItemDeactivated() && !ImGui::IsMouseDragPastThreshold(0, 3)) ImGui::OpenPopup("tdin");  // щелчок — ввести цифрами
    if (ImGui::BeginPopup("tdin")) { ImGui::SetNextItemWidth(90); if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(); float v = L.tdur; if (ImGui::InputFloat("с##tdv", &v, 0, 0, "%.2f", ImGuiInputTextFlags_EnterReturnsTrue)) { L.tdur = std::max(0.f, std::min(10.f, v)); ImGui::CloseCurrentPopup(); } ImGui::EndPopup(); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Длительность перехода, с: щелчок — ввести цифрами, тянуть или колесо");
    char t[16]; snprintf(t, sizeof t, "%.1f", L.tdur); text(p, ImVec2(q.x - 14, q.y), t, F.mono11, C(MUTE), 2, 0, 3);
    text(ImVec2(q.x - 14, p.y), q, "с", F.f11, C(MUTE), 0, 2); }
  BtnStyle t10 = bs(F.f10); const char* lab[5] = {"⏮", "◀", "❚❚", "▶", "⏭"};
  Clip* cur = L.active >= 0 ? &L.live() : nullptr;
  for (int k = 0; k < (VW.ltr ? 5 : 0); k++) { const bool on = cur && ((k == 1 && cur->dir < 0) || (k == 2 && cur->dir == 0) || (k == 3 && cur->dir > 0));
    char id[8]; snprintf(id, sizeof id, "t%d", k);
    const float bw5 = (iw - 4 * 2) / 5; if (button(id, ImVec2(ix0 + k * (bw5 + 2), a.y + 63), ImVec2(bw5, 16), lab[k], t10, on) && cur) {
      if (k == 0) L.needPos = true; else if (k == 1) cur->dir = -1; else if (k == 2) cur->dir = 0; else if (k == 3) cur->dir = 1;
      else { for (int c = L.active + 1; c < COLS; c++) if (!L.cell(c).empty()) { A.trigger(li, c); break; } } } }
  const ImVec2 pa(a.x + 1, b.y - 5), pb(b.x - 1, b.y - 1); DL()->AddRectFilled(pa, pb, C(0x0d0f12), 3, ImDrawFlags_RoundCornersBottom);  // полоска хода — во всю ширину блока
  if (L.active >= 0) { const double ps = A.posOf(L.curId); if (ps >= 0) DL()->AddRectFilled(pa, ImVec2(pa.x + float((pb.x - pa.x) * std::max(0.0, std::min(1.0, ps))), pb.y), C(ACC), 3, ImDrawFlags_RoundCornersBottomLeft); }
  ImGui::PopID();
}
void toolBar(ImVec2 a, ImVec2 b);
inline uint32_t gcOf(const Group& g) { return g.color ? g.color : GRPC; }
/** Строка группы (.gh2): ▾, ✕, B, S, имя, под ними фейдер прозрачности; во втором столбце — наложение группы. */
inline void groupHead(Group& g, ImVec2 a) {
  ImGui::PushID(g.id + 900000); const bool sel = A.selG == g.id;
  const ImVec2 b(a.x + COL0, a.y + ROWG); DL()->AddRectFilled(a, b, C(mixC(gcOf(g), PAN2, .22f)), 5); DL()->AddRectFilled(a, ImVec2(a.x + 4, b.y), C(gcOf(g)), 2);
  if (sel) DL()->AddRect(a, b, C(gcOf(g)), 5);
  BtnStyle s = bs(F.f12b, 0xFFFFFFFF, INK); s.bd = 0xFFFFFFFF; BtnStyle on = s;
  float x = a.x + 9; const float y = a.y + 4;
  if (button("fold", ImVec2(x, y), ImVec2(22, 24), g.cl ? "▸" : "▾", s)) g.cl = !g.cl; x += 24;
  if (button("clr", ImVec2(x, y), ImVec2(22, 24), "✕", s)) for (int i : A.grpLayers(g.id)) A.stopLayer(i); x += 24;
  BtnStyle bb = bs(F.f12b); bb.onBg = ACC; bb.onFg = 0xffffff;
  if (button("byp", ImVec2(x, y), ImVec2(24, 24), "B", bb, g.byp)) g.byp = !g.byp; x += 27;
  if (button("solo", ImVec2(x, y), ImVec2(24, 24), "S", bb, g.solo)) g.solo = !g.solo; x += 29;
  ImGui::SetCursorScreenPos(ImVec2(x, y)); ImGui::InvisibleButton("gn", ImVec2(b.x - 6 - x, 24));
  if (ImGui::IsItemClicked(0)) { A.selG = g.id; for (int i : A.grpLayers(g.id)) { A.selL = i; A.selC = -1; break; } tabRB = 1; }  // свойства группы — в панели «Слой», раздел «Группа»
  if (ImGui::IsItemClicked(1)) { A.selG = g.id; ImGui::OpenPopup("gmenu"); }
  if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) { const int id = g.id; askName("Имя группы", g.name, [id](const std::string& n) { if (Group* G = grpById(id)) G->name = n; }); }
  if (MenuSt ms; ImGui::BeginPopup("gmenu")) { groupMenu(); ImGui::EndPopup(); }
  text(ImVec2(x, y), ImVec2(b.x - 30, y + 24), ("▦ " + g.name).c_str(), F.f12b, C(INK), 0);
  { const size_t n = A.grpLayers(g.id).size(); char t[8]; snprintf(t, sizeof t, "%d", int(n)); text(ImVec2(b.x - 28, y), ImVec2(b.x - 6, y + 24), t, F.f11, C(MUTE), 2); }
  // фейдер прозрачности группы (во всю ширину, 20 px)
  const ImVec2 f0(a.x + 9, a.y + 32), f1(b.x - 6, a.y + 52); DL()->AddRectFilled(f0, f1, C(FAD), 4);
  ImGui::SetCursorScreenPos(f0); ImGui::InvisibleButton("gop", ImVec2(f1.x - f0.x, f1.y - f0.y)); if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(1)) g.op = 1;
  const float tw = f1.x - f0.x - 22;
  if (ImGui::IsItemActive()) g.op = std::max(0.f, std::min(1.f, (ImGui::GetIO().MousePos.x - f0.x - 11) / tw));
  if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) wheelEaten = true, g.op = std::max(0.f, std::min(1.f, g.op + ImGui::GetIO().MouseWheel * 0.02f));
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("Прозрачность группы: %.0f %%", g.op * 100);
  const float kx = f0.x + g.op * tw; DL()->AddRectFilled(ImVec2(kx, f0.y + 1), ImVec2(kx + 22, f1.y - 1), C(CHIPV), 3); text(ImVec2(kx, f0.y), ImVec2(kx + 22, f1.y), "V", F.f10b, C(0xffffff));
  ImGui::PopID();
}
inline void groupBlend(Group& g, ImVec2 a) {
  ImGui::PushID(g.id + 910000);
  DL()->AddRectFilled(a, ImVec2(a.x + COL1, a.y + ROWG), C(mixC(gcOf(g), PAN2, .12f)), 5);
  if (selectBox("gbl", ImVec2(a.x + 4, a.y + 4), ImVec2(COL1 - 8, 26), kBlend[std::max(0, std::min(kBlendN - 1, g.blend))], F.f12)) ImGui::OpenPopup("blend");
  blendMenu(g.blend, false); ImGui::PopID();
}
/** Колонки группы (.gcol): запуск колонки только в слоях группы; «⚙ свойства» под ней. */
inline void groupCol(Group& g, int c, ImVec2 p) {
  int has = 0, on = 0; for (int i : A.grpLayers(g.id)) { if (!A.layers[size_t(i)].cell(c).empty()) has++; if (A.layers[size_t(i)].isLive(c)) on++; }
  BtnStyle st = bs(F.f11, mixC(gcOf(g), PAN2, has && on == has ? .45f : .14f), has ? INK : MUTE); st.bd = mixC(gcOf(g), PAN2, .45f); st.r = 5;
  char id[24]; snprintf(id, sizeof id, "gc%d_%d", g.id, c);
  const std::string nm = colName(c) + (has ? "" : " ·");
  if (button(id, p, ImVec2(CW, ROWG - 24), nm.c_str(), st, false)) A.grpColumn(g.id, c);
  if (on && on < has) DL()->AddRect(p, ImVec2(p.x + CW, p.y + ROWG - 24), C(gcOf(g)), 5, 0, 1.5f);
  snprintf(id, sizeof id, "gcp%d_%d", g.id, c); button(id, ImVec2(p.x, p.y + ROWG - 22), ImVec2(CW, 20), "⚙ свойства", bs(F.f10, PAN, MUTE));
}
// ───────── таймлайн таймкода под сеткой (#tcl 1.0.x): метки колонок и клипов с запуском по TC, курсор, прокрутка, масштаб ─────────
struct TlMark { int k /*0 колонка, 1 клип*/, c, li; double t; std::string name, sub; uint32_t col; int key() const { return k * 10000000 + (li + 1) * 10000 + c; } };
inline std::vector<TlMark> tlMarks() { std::vector<TlMark> o; const double fps = tcFpsV();
  for (int c = 0; c < COLS && c < (int)COLM.size(); c++) if (COLM[size_t(c)].tc) { const double v = tcx::parse(COLM[size_t(c)].tcv, fps); if (v >= 0) o.push_back({0, c, -1, v, colName(c), "", COLM[size_t(c)].color ? COLM[size_t(c)].color : 0xffe14a}); }
  for (int li = 0; li < (int)A.layers.size(); li++) for (int c = 0; c < COLS; c++) { const Clip& K = A.layers[size_t(li)].cell(c); if (!K.empty() && K.tcOn) { const double v = tcx::parse(K.tcv, fps); if (v >= 0) o.push_back({1, c, li, v, clipName(K), A.layers[size_t(li)].name, K.color ? K.color : A.layers[size_t(li)].color ? A.layers[size_t(li)].color : 0x3ad29f}); } }
  std::sort(o.begin(), o.end(), [](const TlMark& x, const TlMark& y) { return x.t < y.t; }); return o; }
inline bool tclShown() { return viewTcl || !tlMarks().empty(); }
struct TlState { double s = 0, span = 120, user = -100; bool fit = true; int dragMk = -1; float grab = 0; bool panning = false, moved = false; float x0 = 0; double s0 = 0; } TL;
inline void tlFit() { auto ms = tlMarks(); const double now = tcNow(); if (ms.empty()) { TL.s = std::max(0.0, now - 20); TL.span = 120; return; }
  const double a = std::min(now, ms.front().t), b = std::max(now, ms.back().t), sp = std::max(30.0, (b - a) * 1.25); TL.s = std::max(0.0, a - sp * .1); TL.span = sp; }
inline std::string tlLab(double t, double st) { t = std::max(0.0, t); const int h = int(t / 3600), m = int(t / 60) % 60, sc = int(std::fmod(t, 60)); char b[24];
  if (st < 1) return tcStr(t).substr(3); if (h || TL.s + TL.span > 3600) snprintf(b, sizeof b, "%02d:%02d:%02d", h, m, sc); else snprintf(b, sizeof b, "%02d:%02d", m, sc); return b; }
inline void tlSeek(double t) { if (tcExt()) { A.status = "Таймкод внешний: перемотка идёт от источника"; return; } if (TCS.src == 1) { A.status = "Источник — часы компьютера: перемотка не работает"; return; }
  TCS.base = std::max(0.0, t); TCS.t0 = tcx::nowS(); tcLast = TCS.base; }
inline void tlSetMark(const TlMark& m, double t) { const std::string v = tcStr(std::max(0.0, std::round(t * tcFpsV()) / tcFpsV())); if (m.k == 0) COLM[size_t(m.c)].tcv = v; else A.layers[size_t(m.li)].cell(m.c).tcv = v; }
inline void tcLine(ImVec2 a, ImVec2 b) {
  ImGui::PushID("tcl"); if (TL.fit) { tlFit(); TL.fit = false; }
  const double now = tcNow(); auto ms = tlMarks();
  // заголовок: «TC», вписать всё, к текущему
  text(ImVec2(a.x + 6, a.y + 2), ImVec2(a.x + 36, a.y + 18), "TC", F.mono11, C(0xffe14a), 1);
  BtnStyle hb = bs(F.f12); hb.r = 4;
  if (button("fit", ImVec2(a.x + 7, a.y + 20), ImVec2(28, 20), "⤢", hb)) { TL.fit = true; TL.user = -100; } if (ImGui::IsItemHovered()) ImGui::SetTooltip("Вписать все метки");
  if (button("now", ImVec2(a.x + 7, a.y + 42), ImVec2(28, 20), "◉", hb)) { TL.s = std::max(0.0, now - TL.span * .3); TL.user = -100; } if (ImGui::IsItemHovered()) ImGui::SetTooltip("К текущему таймкоду");
  const ImVec2 ba(a.x + 42, a.y), bb(b.x - 6, a.y + 58); const float W = bb.x - ba.x, H = bb.y - ba.y;
  // идёт таймкод: курсор держится на 75 %, шкала едет; назад — вид встаёт к курсору
  if (TL.dragMk < 0 && !TL.panning && ImGui::GetTime() - TL.user > 3 && tcRunning()) { const double x = (now - TL.s) / TL.span; if (x > .75) TL.s = now - TL.span * .75; else if (x < 0) TL.s = std::max(0.0, now - TL.span * .1); }
  auto X = [&](double t) { return ba.x + float((t - TL.s) / TL.span * W); };
  auto T = [&](float x) { return TL.s + (x - ba.x) / W * TL.span; };
  DL()->AddRectFilled(ba, bb, C(0x0d0f12), 6); DL()->PushClipRect(ImVec2(ba.x + 1, ba.y + 1), ImVec2(bb.x - 1, bb.y - 1), true);
  { static const double steps[] = {1 / 25.0, .2, .5, 1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 900, 1800, 3600, 7200}; const double per = TL.span / std::max(1.f, W) * 80; double st = 10800; for (double x : steps) if (x >= per) { st = x; break; }
    for (double t = std::ceil(TL.s / st) * st; t <= TL.s + TL.span; t += st) { const float x = std::round(X(t)) + .5f; const bool big = (long long)std::llround(t / st) % 5 == 0;
      DL()->AddLine(ImVec2(x, big ? ba.y : bb.y - 8), ImVec2(x, bb.y), C(big ? 0x3a414c : 0x262b33)); if (big) text(ImVec2(x + 3, ba.y + 1), ImVec2(x + 90, ba.y + 13), tlLab(t, st).c_str(), F.mono11, C(0x7d8593), 0); } }
  // фон под мышь: щелчок — перемотка, тянуть — прокрутка, колесо — прокрутка, Ctrl+колесо — масштаб, правый клик — меню
  ImGui::SetCursorScreenPos(ba); ImGui::SetNextItemAllowOverlap(); ImGui::InvisibleButton("box", ImVec2(W, H), ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
  const bool boxHov = ImGui::IsItemHovered(); const float mx = ImGui::GetIO().MousePos.x;
  if (ImGui::IsItemActivated() && ImGui::IsMouseDown(0)) { TL.panning = true; TL.moved = false; TL.x0 = mx; TL.s0 = TL.s; }
  if (TL.panning && ImGui::IsItemActive()) { if (std::fabs(mx - TL.x0) > 3) TL.moved = true; if (TL.moved) { TL.s = std::max(0.0, TL.s0 - (mx - TL.x0) / W * TL.span); TL.user = ImGui::GetTime(); } }
  if (TL.panning && ImGui::IsItemDeactivated()) { if (!TL.moved) tlSeek(T(mx)); TL.panning = false; }
  static double menuT = 0; static int menuMk = -1;
  if (boxHov && ImGui::IsMouseClicked(1)) { menuT = T(mx); menuMk = -1; ImGui::OpenPopup("tlm"); }
  if (boxHov && ImGui::GetIO().MouseWheel != 0) { TL.user = ImGui::GetTime(); const float wv = ImGui::GetIO().MouseWheel;
    if (ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeyAlt) { const double t = T(mx), k = std::exp(-wv * .15); TL.span = std::min(86400.0, std::max(2.0, TL.span * k)); TL.s = std::max(0.0, t - (t - TL.s) * k); }
    else TL.s = std::max(0.0, TL.s - wv * .1 * TL.span); }
  if (boxHov && ImGui::GetIO().MouseWheelH != 0) { TL.user = ImGui::GetTime(); TL.s = std::max(0.0, TL.s - ImGui::GetIO().MouseWheelH * .1 * TL.span); }
  // метки: линия с треугольником и ярлык (колонки — выше, клипы — ниже); тянуть — сдвинуть время, щелчок — свойства, правый клик — меню
  for (int i = 0; i < (int)ms.size(); i++) { const TlMark& m = ms[size_t(i)]; const float x = X(m.t); if (x < ba.x - 300 || x > bb.x + 20) continue;
    DL()->AddRectFilled(ImVec2(x - 1, ba.y), ImVec2(x + 1, bb.y), (C(m.col) & 0x00FFFFFF) | (m.k ? 0xB3000000 : 0xE6000000)); DL()->AddTriangleFilled(ImVec2(x - 5, ba.y), ImVec2(x + 5, ba.y), ImVec2(x, ba.y + 5), C(m.col));
    const std::string tv = tcStr(m.t).substr(0, 2) == "00" ? tcStr(m.t).substr(3) : tcStr(m.t);
    const float nw = std::min(200.f, textSize(F.f11, m.name.c_str()).x), tw = textSize(F.mono11, tv.c_str()).x, lw = 2 + 5 + nw + 6 + tw + 6; const float ly = ba.y + (m.k ? 36 : 16);
    const ImVec2 la(x, ly), lb(x + lw, ly + 18); DL()->AddRectFilled(la, lb, C(mixC(m.col, 0x111111, .28f)), 4, ImDrawFlags_RoundCornersRight); DL()->AddRectFilled(la, ImVec2(x + 2, lb.y), C(m.col));
    text(ImVec2(x + 7, ly), ImVec2(x + 7 + nw, lb.y), m.name.c_str(), F.f11, C(0xffffff), 0); text(ImVec2(x + 13 + nw, ly), ImVec2(lb.x, lb.y), tv.c_str(), F.mono11, C(0xffe14a), 0);
    ImGui::SetCursorScreenPos(la); ImGui::PushID(m.key()); ImGui::InvisibleButton("mk", ImVec2(lw, 18), ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    if (ImGui::IsItemHovered()) { ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW); ImGui::SetTooltip("%s%s — %s", m.k ? "Клип · " : "Колонка · ", (m.k ? m.sub + " · " + m.name : m.name).c_str(), tcStr(m.t).c_str()); }
    if (ImGui::IsItemActivated() && ImGui::IsMouseDown(0)) { TL.dragMk = m.key(); TL.moved = false; TL.x0 = mx; TL.grab = mx - x; }
    if (TL.dragMk == m.key() && ImGui::IsItemActive()) { if (std::fabs(mx - TL.x0) > 3) TL.moved = true; if (TL.moved) tlSetMark(m, T(mx - TL.grab)); }  // за саму метку (по ключу), не за номер в списке — не перескакивает на соседнюю
    if (TL.dragMk == m.key() && ImGui::IsItemDeactivated()) { if (!TL.moved) { if (m.k == 0) { colSel = m.c; colPropOpen = true; } else { A.selL = m.li; A.selC = m.c; colPropOpen = false; } } TL.dragMk = -1; }
    if (ImGui::IsItemClicked(1)) { menuMk = m.key(); menuT = m.t; ImGui::OpenPopup("tlm"); }
    ImGui::PopID(); }
  // курсор текущего таймкода
  { const float x = X(now); if (x >= ba.x && x <= bb.x) { DL()->AddRectFilled(ImVec2(x - 3, ba.y), ImVec2(x + 3, bb.y), IM_COL32(255, 59, 59, 50)); DL()->AddRectFilled(ImVec2(x - 1, ba.y), ImVec2(x + 1, bb.y), C(0xff3b3b)); } }
  DL()->PopClipRect(); DL()->AddRect(ba, bb, C(LINE), 6);
  // полоса прокрутки
  { double tot = std::max({TL.s + TL.span * 2, (ms.empty() ? 0 : ms.back().t) + TL.span * .5, now + TL.span * .5, 60.0}); const ImVec2 sa(ba.x, bb.y + 3), sb(bb.x, bb.y + 11);
    DL()->AddRectFilled(sa, sb, C(0x0d0f12), 4); const float w = sb.x - sa.x, tx = sa.x + float(TL.s / tot * w), tw = std::max(16.f, float(TL.span / tot * w));
    ImGui::SetCursorScreenPos(sa); ImGui::InvisibleButton("sb", ImVec2(w, 8)); const bool sh = ImGui::IsItemHovered() || ImGui::IsItemActive();
    if (ImGui::IsItemActive()) { TL.s = std::max(0.0, (ImGui::GetIO().MousePos.x - sa.x) / w * tot - TL.span / 2); TL.user = ImGui::GetTime(); }
    DL()->AddRectFilled(ImVec2(tx, sa.y), ImVec2(std::min(sb.x, tx + tw), sb.y), C(sh ? 0x56606e : 0x3a414c), 4); }
  if (MenuSt mst; ImGui::BeginPopup("tlm")) {
    const TlMark* mm = nullptr; for (auto& x : ms) if (x.key() == menuMk) mm = &x;
    if (menuMk >= 0 && mm) { const TlMark m = *mm; mHead(tcStr(m.t).c_str());
      if (mItem("Перемотать сюда")) tlSeek(m.t);
      if (mItem("Запустить сейчас")) { if (m.k == 0) A.triggerColumn(m.c); else A.trigger(m.li, m.c); }
      if (mItem("Задать таймкод…")) { if (m.k == 0) { const int c = m.c; askName("Таймкод колонки (ЧЧ:ММ:СС:КК)", COLM[size_t(c)].tcv, [c](const std::string& v) { if (c < (int)COLM.size() && tcx::parse(v, tcFpsV()) >= 0) COLM[size_t(c)].tcv = v; }); }
        else { const int li = m.li, c = m.c; askName("Таймкод клипа (ЧЧ:ММ:СС:КК)", A.layers[size_t(li)].cell(c).tcv, [li, c](const std::string& v) { if (li < (int)A.layers.size() && tcx::parse(v, tcFpsV()) >= 0) A.layers[size_t(li)].cell(c).tcv = v; }); } }
      ImGui::Separator(); if (mItem("Убрать с таймлайна")) { if (m.k == 0) COLM[size_t(m.c)].tc = false; else A.layers[size_t(m.li)].cell(m.c).tcOn = false; } }
    else { const double t = std::max(0.0, std::round(menuT * tcFpsV()) / tcFpsV()); mHead(("В " + tcStr(t)).c_str());
      if (mItem("Перемотать сюда")) tlSeek(t); ImGui::Separator();
      if (mMenu("Поставить колонку")) { for (int c = 0; c < COLS && c < (int)COLM.size(); c++) { const std::string n = colName(c) + (COLM[size_t(c)].tc ? " · " + COLM[size_t(c)].tcv : ""); if (mItem(n.c_str())) { COLM[size_t(c)].tc = true; COLM[size_t(c)].tcv = tcStr(t); } } ImGui::EndMenu(); }
      const bool hc = A.selL >= 0 && A.selL < (int)A.layers.size() && A.selC >= 0 && !A.layers[size_t(A.selL)].cell(A.selC).empty();
      if (mItem("Поставить выбранный клип", nullptr, false, hc ? nullptr : "выбери клип")) { Clip& K = A.layers[size_t(A.selL)].cell(A.selC); K.tcOn = true; K.tcv = tcStr(t); }
      ImGui::Separator(); if (mItem("Вписать всё")) TL.fit = true; if (mItem("Скрыть таймлайн")) viewTcl = false; }
    ImGui::EndPopup(); }
  ImGui::PopID();
}
inline void gridPanel(ImVec2 a, ImVec2 b) {
  const float tlH = tclShown() ? 76.f : 0.f, barH = VW.bar ? 34.f : 0.f, toolH = 44 + tlH + barH, splitH = 8;  // таймлайн TC — над панелью транспорта, как в 1.0.x
  const float areaH = (gridH > 0 ? std::min(gridH, b.y - a.y - toolH - splitH) : b.y - a.y - toolH - splitH);
  const ImVec2 ga(a.x, a.y), gb(b.x, a.y + areaH);
  cellRects.clear(); colRects.clear();
  const int nl = (int)A.layers.size();
  struct Row { int kind, idx; float y, h; }; std::vector<Row> rows;  // 0 — слой, 1 — группа
  { float y = 0; for (int li = 0; li < nl; li++) { const int g = A.layers[size_t(li)].grp; Group* G = grpById(g);
      if (G && (li == 0 || A.layers[size_t(li - 1)].grp != g)) { rows.push_back({1, g, y, ROWG}); y += ROWG + GAP; }
      if (G && G->cl) continue; const float h = A.layers[size_t(li)].cmpct ? ROWS : ROWL; rows.push_back({0, li, y, h}); y += h + GAP; } }
  const float rowsH = rows.empty() ? 0 : rows.back().y + rows.back().h + GAP;
  const float contentW = colX(COLS) + 28 + GX, contentH = GX + ROWC + GAP + rowsH + 18 + GX;
  ImGui::SetCursorScreenPos(ga); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10);
  wheelEaten = false; ImGui::BeginChild("grid", ImVec2(gb.x - ga.x, gb.y - ga.y), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse);
  const ImVec2 org = ImGui::GetCursorScreenPos(); const float sx = ImGui::GetScrollX(), sy = ImGui::GetScrollY();
  const ImVec2 o(org.x, org.y);  // уже со сдвигом прокрутки
  const float fx = org.x + sx;   // левый край видимой области (липкие столбцы)
  ImDrawList* dl = ImGui::GetWindowDrawList(); dl->ChannelsSplit(2);
  // 1) липкие столбцы (сначала — им достаётся мышь), рисуются поверх
  dl->ChannelsSetCurrent(1);
  { const float y = o.y + GX;
    DL()->AddRectFilled(ImVec2(fx, o.y), ImVec2(fx + GX + COL0 + GAP + COL1 + GAP, o.y + contentH), C(PAN));
    // строка композиции (.ch2 260×52) и управление колонками (.ctr 124×52)
    const ImVec2 c0(fx + GX, y); DL()->AddRectFilled(c0, ImVec2(c0.x + COL0, y + ROWC), C(PAN2), 5);
    text(ImVec2(c0.x + 5, y), ImVec2(c0.x + 60, y + ROWC), "Композиция", F.f12b, C(INK), 0);
    fxDropOn(ImRect(c0, ImVec2(c0.x + COL0, y + ROWC)), A.cmp.fx, -1);  // эффект на «Композицию» — на всю композицию
    ImGui::SetCursorScreenPos(c0); ImGui::InvisibleButton("cmpn", ImVec2(60, ROWC)); if (ImGui::IsItemClicked(0)) { A.selL = -1; A.selC = -1; tabRB = 0; } if (ImGui::IsItemClicked(1)) ImGui::OpenPopup("cmpctx");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Свойства композиции · правый клик — меню «Композиция»");
    if (MenuSt ms; ImGui::BeginPopup("cmpctx")) { menuItems(1); ImGui::EndPopup(); }
    if (button("clrall", ImVec2(c0.x + 64, y + 12), ImVec2(26, 28), "✕", bs(F.f13))) for (int i = 0; i < nl; i++) A.stopLayer(i);
    if (button("bo", ImVec2(c0.x + 95, y + 12), ImVec2(24, 28), "B", bs(F.f13), A.blackout)) A.blackout = !A.blackout;
    hfader("cm", ImVec2(c0.x + 123, y + 14), A.cmp.master, 1.f, "M", CHIPM, 0xcfd5de);
    if (VW.spd) hfader("cs", ImVec2(c0.x + 191, y + 14), A.cmp.speed, 4.f, "S", CHIPV, 0xffffff);
    const ImVec2 c1(fx + GX + COL0 + GAP, y); DL()->AddRectFilled(c1, ImVec2(c1.x + COL1, y + ROWC), C(PAN2), 5);
    BtnStyle b11 = bs(F.f11);
    if (button("prev", ImVec2(c1.x + 12, y + 3), ImVec2(24, 22), "⏮", b11)) { int c = A.curCol < 0 ? 0 : (A.curCol + COLS - 1) % COLS; A.triggerColumn(c); if (A.selL >= 0) A.selC = c; }
    if (button("next", ImVec2(c1.x + 38, y + 3), ImVec2(24, 22), "⏭", b11)) { int c = A.curCol < 0 ? 0 : (A.curCol + 1) % COLS; A.triggerColumn(c); if (A.selL >= 0) A.selC = c; }
    if (button("addl", ImVec2(c1.x + 64, y + 3), ImVec2(48, 22), "+ слой", b11)) A.addLayer();
    auto alld = [&](int d) { for (auto& L : A.layers) if (L.active >= 0) L.live().dir = d; };
    if (button("cb", ImVec2(c1.x + 20, y + 27), ImVec2(24, 22), "◀", b11)) alld(-1);
    if (button("cp", ImVec2(c1.x + 46, y + 27), ImVec2(32, 22), "❚❚", b11)) alld(0);
    if (button("cf", ImVec2(c1.x + 80, y + 27), ImVec2(24, 22), "▶", b11)) alld(1);
    for (auto& r : rows) { const float ry = y + ROWC + GAP + r.y;
      if (r.kind == 1) { if (Group* G = grpById(r.idx)) { groupHead(*G, ImVec2(fx + GX, ry)); groupBlend(*G, ImVec2(fx + GX + COL0 + GAP, ry)); } continue; }
      if (A.layers[size_t(r.idx)].grp) { Group* G = grpById(A.layers[size_t(r.idx)].grp); DL()->AddRectFilled(ImVec2(fx + GX - 4, ry), ImVec2(fx + GX - 1, ry + r.h), C(G ? gcOf(*G) : GRPC), 1); }
      layerHead(A.layers[size_t(r.idx)], r.idx, ImVec2(fx + GX, ry)); layerLive(A.layers[size_t(r.idx)], r.idx, ImVec2(fx + GX + COL0 + GAP, ry)); }
  }
  // 2) колонки и ячейки (под липкими столбцами)
  dl->ChannelsSetCurrent(0);
  { const float y = o.y + GX; const float clipL = fx + GX + COL0 + GAP + COL1 + GAP;
    DL()->PushClipRect(ImVec2(clipL, ga.y), ImVec2(gb.x, gb.y), true);
    for (int c = 0; c < COLS; c++) { const ImVec2 p(o.x + colX(c), y);
      BtnStyle ch = bs(VW.bigcol ? F.f16 : F.f13m, PAN2, MUTE); ch.onBg = LIVE; char id[16]; const std::string nm = colName(c); snprintf(id, sizeof id, "col%d", c);
      if (p.x + CW > clipL) colRects.push_back({p, ImVec2(p.x + CW, p.y + 30), c});
      if (p.x + CW > clipL) { if (button(id, p, ImVec2(CW, 30), nm.c_str(), ch, A.curCol == c)) { if (learnMode) learnPick(1, 0, c); A.triggerColumnQ(c); if (A.selL >= 0) A.selC = c; }  // превью идёт за колонкой: пустая ячейка — пустое превью
        if (learnMode) if (const char* bk = bindLabel(1, 0, c)) { DL()->AddRectFilled(ImVec2(p.x + 4, p.y + 4), ImVec2(p.x + CW - 4, p.y + 26), IM_COL32(0, 0, 0, 150), 3); text(ImVec2(p.x, p.y + 4), ImVec2(p.x + CW, p.y + 26), bk, F.f13, C(0xffffff), 1); }  // ярлык колонки — на заголовке
        if (ImGui::IsItemClicked(1)) { colSel = c; ImGui::OpenPopup("colctx"); }
        if (A.pending(-1, c)) DL()->AddRect(p, ImVec2(p.x + CW, p.y + 30), IM_COL32(255, 176, 46, int(120 + 135 * std::fabs(std::sin(ImGui::GetTime() * 8)))), 5, 0, 2.5f);
        if (c < (int)COLM.size() && COLM[size_t(c)].color) DL()->AddRectFilled(ImVec2(p.x + 2, p.y + 27), ImVec2(p.x + CW - 2, p.y + 30), C(COLM[size_t(c)].color), 2);
        BtnStyle cp = bs(F.f10, PAN, MUTE); cp.onBg = 0x1d2a44; cp.onFg = 0xffffff; snprintf(id, sizeof id, "colp%d", c); const bool ctc = c < (int)COLM.size() && COLM[size_t(c)].tc;
        if (button(id, ImVec2(p.x, p.y + 32), ImVec2(CW, 20), ctc ? "" : "⚙ свойства", cp, colPropOpen && colSel == c)) { colSel = c; colPropOpen = true; }
        if (ctc) { const std::string& tv = COLM[size_t(c)].tcv; const float w = textSize(F.mono11, tv.c_str()).x + 15, x0 = p.x + (CW - w) / 2;
          text(ImVec2(x0, p.y + 32), ImVec2(x0 + 13, p.y + 52), "⏱", F.f10, C(0xffe14a), 0); text(ImVec2(x0 + 15, p.y + 32), ImVec2(x0 + w + 2, p.y + 52), tv.c_str(), F.mono11, C(0xffe14a), 0); }  // таймкод колонки — жёлтый, как .ctc 1.0.x
        if (ImGui::IsItemClicked(1)) { colSel = c; ImGui::OpenPopup("colctx"); } } }
    if (MenuSt ms; ImGui::BeginPopup("colctx")) { colMenu(colSel); ImGui::EndPopup(); }
    if (button("addc", ImVec2(o.x + colX(COLS), y), ImVec2(28, ROWC), "+", bs(F.f18, PAN2, MUTE))) A.insCol(COLS);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Новая колонка");
    for (auto& r : rows) { const float ry = y + ROWC + GAP + r.y;
      for (int c = 0; c < COLS; c++) { const float x = o.x + colX(c); if (x + CW < clipL || x > gb.x) continue;
        if (r.kind == 1) { if (Group* G = grpById(r.idx)) groupCol(*G, c, ImVec2(x, ry)); continue; }
        ImGui::PushID(r.idx * 1000 + c + 50000); slot(A.layers[size_t(r.idx)], r.idx, c, ImVec2(x, ry)); ImGui::PopID(); } }
    // деки (.decks: «Дека 1» и «+»)
    const float dy = y + ROWC + GAP + rowsH; float dx = std::max(o.x + colX(0), clipL);
    for (int d = 0; d < (int)DECKS.size(); d++) { BtnStyle dk; dk.f = F.f11b; dk.r = 3; dk.onBg = DECK; dk.onFg = 0x0b1a14; dk.bg = SLOTF; dk.fg = INK; dk.bd = 0xFFFFFFFF;
      ImGui::PushFont(F.f11b, F.f11b->LegacySize); const float w = std::max(88.f, ImGui::CalcTextSize(DECKS[size_t(d)].c_str()).x + 20); ImGui::PopFont();
      char id[16]; snprintf(id, sizeof id, "deck%d", d); if (button(id, ImVec2(dx, dy), ImVec2(w, 18), DECKS[size_t(d)].c_str(), dk, d == VDECK)) VDECK = d;
      if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) askName("Имя деки", DECKS[size_t(d)], [d](const std::string& n) { if (d < (int)DECKS.size()) DECKS[size_t(d)] = n; });
      if (ImGui::IsItemClicked(1)) { VDECK = d; ImGui::OpenPopup("deckctx"); }
      dx += w + 3; }
    if (MenuSt ms; ImGui::BeginPopup("deckctx")) { deckMenu(); ImGui::EndPopup(); }
    BtnStyle da; da.f = F.f11; da.bg = SLOTF; da.bd = 0xFFFFFFFF; da.fg = MUTE; da.r = 3; if (button("deckadd", ImVec2(dx, dy), ImVec2(20, 18), "+", da)) A.insDeck((int)DECKS.size());
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Новая дека");
    DL()->PopClipRect();
  }
  dl->ChannelsMerge();
  ImGui::SetCursorScreenPos(org); ImGui::Dummy(ImVec2(contentW, contentH));
  // колесо над сеткой: вверх/вниз — слои, Shift или наклон колеса — колонки (если слои влезают целиком — колонки); над ручками колесо крутит ручку
  if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && !wheelEaten && !ImGui::IsAnyItemActive()) { const ImGuiIO& io = ImGui::GetIO(); const float step = (ROWS + GAP) * 2.5f;
    const bool hz = io.KeyShift || ImGui::GetScrollMaxY() <= 0; float wy = io.MouseWheel, wx = io.MouseWheelH;
    if (hz && wy != 0) { wx += wy; wy = 0; }
    if (wy != 0) ImGui::SetScrollY(std::max(0.f, std::min(ImGui::GetScrollMaxY(), ImGui::GetScrollY() - wy * step)));
    if (wx != 0) ImGui::SetScrollX(std::max(0.f, std::min(ImGui::GetScrollMaxX(), ImGui::GetScrollX() - wx * step))); }
  if (gridScrollReset) { ImGui::SetScrollX(0); ImGui::SetScrollY(0); gridScrollReset = 0; }
  gridSX = ImGui::GetScrollX(); gridSY = ImGui::GetScrollY(); (void)sy;
  ImGui::EndChild(); ImGui::PopStyleVar(2);
  // ручка высоты сетки (.vsplit) и панель транспорта (.tool 44 px)
  { const ImVec2 s0(a.x, gb.y), s1(b.x, gb.y + splitH); ImGui::SetCursorScreenPos(s0); ImGui::InvisibleButton("vsplit", ImVec2(s1.x - s0.x, splitH));
    if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
    if (ImGui::IsItemActive()) gridH = std::max(120.f, areaH + ImGui::GetIO().MouseDelta.y);
    const float cx = (a.x + b.x) / 2; DL()->AddRectFilled(ImVec2(cx - 42, s0.y + 2), ImVec2(cx + 42, s0.y + 5), C(0x3a404a), 2); }
  if (barH > 0) {  // кроссфейдер A/B (.bar .cf 1.0.x): A — слева, B — справа; слои со стороной A/B гаснут по нему
    const float y = b.y - toolH + 4, x = a.x + 10;
    static float xPrev = .5f; static int xSide = -1; static double fT0 = -1; static float fFrom = 0, fTo = 0;
    auto xBtn = [&](int s, ImVec2 p0) {  // кнопка A/B на конце фейдера — как Behaviour в Resolume
      const ImVec2 p1(p0.x + 16, p0.y + 22); xfBtnRc[s] = ImRect(p0, p1); ImGui::SetCursorScreenPos(p0); ImGui::PushID(s); ImGui::InvisibleButton("xs", ImVec2(16, 22)); ImGui::PopID();
      const bool hov = ImGui::IsItemHovered(), act = ImGui::IsItemActive(); const float t = s ? 1.f : 0.f;
      if (ImGui::IsItemActivated()) { fT0 = -1;
        if (A.cmp.xbtn == 0) A.cmp.xpos = t;
        else if (A.cmp.xbtn == 1) { if (xSide == s && std::fabs(A.cmp.xpos - t) < 1e-3f) { A.cmp.xpos = xPrev; xSide = -1; } else { xPrev = A.cmp.xpos; A.cmp.xpos = t; xSide = s; } }
        else if (A.cmp.xbtn == 2) { xPrev = A.cmp.xpos; A.cmp.xpos = t; }
        else { fFrom = A.cmp.xpos; fTo = t; fT0 = ImGui::GetTime(); } }
      if (A.cmp.xbtn == 2 && ImGui::IsItemDeactivated()) A.cmp.xpos = xPrev;
      const bool on = act || std::fabs(A.cmp.xpos - t) < 1e-3f;
      DL()->AddRectFilled(p0, p1, C(on ? ACC : hov ? 0x3a404a : 0x262a31), 2); text(p0, p1, s ? "B" : "A", F.f13b, C(on ? 0x0d0f12 : INK), 0);
      if (hov) ImGui::SetTooltip("%s", A.cmp.xbtn == 0 ? "Сразу к этой стороне" : A.cmp.xbtn == 1 ? "К этой стороне · ещё раз — обратно" : A.cmp.xbtn == 2 ? "Пока держишь — эта сторона" : "Плавно к этой стороне"); };
    if (fT0 >= 0) { const double k = A.cmp.xfT > 0 ? (ImGui::GetTime() - fT0) / A.cmp.xfT : 1; A.cmp.xpos = float(fFrom + (fTo - fFrom) * std::min(1.0, k)); if (k >= 1) fT0 = -1; }
    xBtn(0, ImVec2(x - 2, y + 2));
    const ImVec2 t0(x + 20, y + 11), t1(x + 300, y + 15); DL()->AddRectFilled(t0, t1, C(0x0d0f12), 2); ImGui::SetCursorScreenPos(ImVec2(t0.x - 8, y)); ImGui::InvisibleButton("xf", ImVec2(t1.x - t0.x + 16, 26));
    if (ImGui::IsItemActive()) { fT0 = -1; A.cmp.xpos = std::max(0.f, std::min(1.f, (ImGui::GetIO().MousePos.x - t0.x) / (t1.x - t0.x))); } if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(1)) { fT0 = -1; A.cmp.xpos = .5f; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Кроссфейдер: %.0f %% · правый щелчок — середина", A.cmp.xpos * 100);
    const float kx = t0.x + A.cmp.xpos * (t1.x - t0.x); DL()->AddRectFilled(ImVec2(kx - 7, y + 3), ImVec2(kx + 7, y + 23), C(ACC), 3);
    xBtn(1, ImVec2(t1.x + 8, y + 2)); }
  if (tlH > 0) tcLine(ImVec2(a.x, b.y - toolH + barH + 2), ImVec2(b.x, b.y - 44));
  toolBar(ImVec2(a.x, b.y - 44), ImVec2(b.x, b.y));
}

// ───────── панель транспорта (.tool) ─────────
inline bool metro = false; inline bool prefsOpen = false; inline int prefsTab = 0;
void toolBar(ImVec2 a, ImVec2 b) {
  DL()->AddRectFilled(a, b, C(PAN)); const float y = a.y + 8; float x = a.x + 6;
  { bool h = false; BtnStyle s = bs(F.f12); if (button("metro", ImVec2(x, y), ImVec2(98, 28), "", s, metro, &h)) metro = !metro;
    DL()->AddTriangleFilled(ImVec2(x + 17, y + 6), ImVec2(x + 12, y + 21), ImVec2(x + 22, y + 21), 0); DL()->AddTriangle(ImVec2(x + 17.5f, y + 6.5f), ImVec2(x + 12.5f, y + 21), ImVec2(x + 22.5f, y + 21), C(metro ? 0xffffff : INK), 1.4f);
    DL()->AddLine(ImVec2(x + 17.5f, y + 18), ImVec2(x + 22, y + 9), C(metro ? 0xffffff : INK), 1.4f);
    text(ImVec2(x + 30, y), ImVec2(x + 98, y + 28), "Метроном", F.f12, C(metro ? 0xffffff : INK), 0);
    { const double b = (A.core.now() - metroOff) * A.cmp.bpm / 60.0, fr = b - std::floor(b); if (fr < 0.15) DL()->AddCircleFilled(ImVec2(x + 91, y + 6), 3, C((long long)std::floor(b) % 4 == 0 ? 0xffe14a : 0x3ad29f)); }
    if (h && ImGui::IsMouseClicked(1)) ImGui::OpenPopup("metm");
    if (ImGui::BeginPopup("metm")) { ImGui::SetNextItemWidth(90); ImGui::InputFloat("BPM", &A.cmp.bpm, 0, 0, "%.1f"); A.cmp.bpm = std::max(20.f, std::min(300.f, A.cmp.bpm));
      if (ImGui::Button("TAP")) { static double tp[8]; static int tn = 0; const double now = A.core.now(); if (tn && now - tp[(tn - 1) % 8] > 2) tn = 0; tp[tn % 8] = now; tn++; if (tn >= 2) { const int k = std::min(tn, 8); double d = (tp[(tn - 1) % 8] - tp[(tn - k) % 8]) / (k - 1); if (d > 0.2) A.cmp.bpm = float(std::round(600 / d) / 10); } }
      ImGui::SameLine(); if (ImGui::Button("RESYNC")) metroOff = A.core.now(); ImGui::SameLine(); if (ImGui::Button("/2")) A.cmp.bpm = std::max(20.f, A.cmp.bpm / 2); ImGui::SameLine(); if (ImGui::Button("×2")) A.cmp.bpm = std::min(300.f, A.cmp.bpm * 2);
      ImGui::EndPopup(); }
    if (h) ImGui::SetTooltip("Метроном — щелчок на каждую долю · %.1f BPM · правый клик — BPM, TAP, RESYNC", A.cmp.bpm); }
  x += 102; BtnStyle s13 = bs(F.f13);
  if (button("play", ImVec2(x, y), ImVec2(32, 28), "▶", s13)) for (auto& L : A.layers) if (L.active >= 0) L.live().dir = 1;
  x += 36; if (button("pause", ImVec2(x, y), ImVec2(36, 28), "❚❚", s13)) for (auto& L : A.layers) if (L.active >= 0) L.live().dir = 0;
  x += 40; if (button("stop", ImVec2(x, y), ImVec2(32, 28), "■", s13)) for (int i = 0; i < (int)A.layers.size(); i++) A.stopLayer(i);
  x += 36; BtnStyle u = bs(F.f15, PAN2, 0x5d6470); BtnStyle ua = bs(F.f15, PAN2, INK); if (VW.undo) { if (button("undo", ImVec2(x, y - 2), ImVec2(31, 31), "↶", A.canUndo() ? ua : u)) A.undo(); if (button("redo", ImVec2(x + 33, y - 2), ImVec2(31, 31), "↷", A.canRedo() ? ua : u)) A.redo(); }
  x += 77;
  // таймкод: здесь только показ; какой и откуда (источник, частота кадров) — в «Настройки → Таймкод» (щелчок открывает их)
  { BtnStyle tb = bs(F.f13, PAN2, INK); if (button("tcs", ImVec2(x, y), ImVec2(120, 28), (std::string("ТС · ") + kTcSrc[TCS.src]).c_str(), tb)) { prefsOpen = true; prefsTab = 5; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", !tcErr.empty() ? tcErr.c_str() : "Источник и частота таймкода — в «Настройки → Таймкод». Щелчок — открыть."); }
  { const bool ext = tcExt(), live = ext ? XC.live() : tcRunning(); const uint32_t col = ext ? (live ? 0x2fd67a : !tcErr.empty() ? 0xff4d5e : 0x6a5a20) : (live ? 0x2fd67a : 0x444444);
    DL()->AddCircleFilled(ImVec2(x + 132, y + 14), 4, C(col));
    if (ImGui::IsMouseHoveringRect(ImVec2(x + 126, y + 6), ImVec2(x + 138, y + 22))) ImGui::SetTooltip("%s", !tcErr.empty() ? tcErr.c_str() : ext ? (live ? "сигнал таймкода есть" : "сигнала таймкода нет — «Настройки таймкода…»") : (live ? "идёт" : "стоит")); }
  { static const char* fp[] = {"24", "25", "30"}; text(ImVec2(x + 144, y), ImVec2(x + 195, y + 28), (std::string(fp[std::max(0, std::min(2, TCS.fps))]) + " к/с").c_str(), F.f12, C(MUTE), 1); }
  { const ImVec2 p(x + 199, y), q(p.x + 120, p.y + 27); DL()->AddRectFilled(p, q, C(0x000000), 5); text(p, q, tcStr(tcNow()).c_str(), F.mono15, C(0xffd28a), 1); }
  const bool ext = tcExt();
  if (button("tcp", ImVec2(x + 324, y), ImVec2(30, 28), "▶", s13, tcRunning())) { if (ext) A.status = "Таймкод внешний — пуск и стоп идут от источника"; else if (!TCS.run) { TCS.run = true; TCS.t0 = tcx::nowS(); } }
  if (button("tcpa", ImVec2(x + 358, y), ImVec2(40, 28), "❚❚", s13)) { if (!ext && TCS.run) { TCS.base += tcx::nowS() - TCS.t0; TCS.run = false; } }
  if (button("tcz", ImVec2(x + 401, y), ImVec2(29, 28), "⟲", s13)) { if (!ext) { TCS.base = 0; TCS.t0 = tcx::nowS(); tcLast = -1; } }
  // справа: «Затемнение» и «Выход на экран»; узкое окно — короткие подписи, чтобы ничего не наезжало на таймкод
  if (VW.fft) {  // «Вид → Усиление FFT» (как в 1.0.18): усиление звука для FFT-анимации и уровень прямо в нижней панели
    const float fx0 = x + 440; text(ImVec2(fx0, y), ImVec2(fx0 + 32, y + 28), "FFT", F.f12b, C(INK), 0);
    ImGui::SetCursorScreenPos(ImVec2(fx0 + 32, y + 4)); ImGui::SetNextItemWidth(92); float g = LIN.gain * 100; ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 3)); if (ImGui::SliderFloat("##fftbar", &g, 0, 400, "%.0f%%")) LIN.gain = g / 100; ImGui::PopStyleVar();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Усиление FFT — звук, по которому идут FFT-анимации параметров (вход — в «Настройки → Звук»). Правый щелчок — 100%%"); if (ImGui::IsItemClicked(1)) LIN.gain = 1;
    const float lv = std::min(1.f, std::max(A.afft[0], std::max(A.afft[1], A.afft[2]))); DL()->AddRectFilled(ImVec2(fx0 + 128, y + 6), ImVec2(fx0 + 134, y + 22), C(0x222222)); DL()->AddRectFilled(ImVec2(fx0 + 128, y + 22 - 16 * lv), ImVec2(fx0 + 134, y + 22), C(0x4a90e8)); x += 140; }
  const float leftEnd = x + 436, room = b.x - 6 - leftEnd; const bool narrow = room < 262; const float ow = narrow ? 104 : 140, bw = narrow ? 40 : 113;
  const float bx = b.x - 6 - ow; BtnStyle ob = bs(F.f13b, ACC, 0xffffff); ob.bd = ACC; ob.onBg = LIVE;
  if (button("out", ImVec2(bx, y), ImVec2(ow, 28), narrow ? "Выход (F)" : "Выход на экран (F)", ob, !OUTS.wins.empty())) toggleOutput();
  if (narrow && ImGui::IsItemHovered()) ImGui::SetTooltip("Выход на экран (F)");
  if (button("bo2", ImVec2(bx - bw - 4, y), ImVec2(bw, 28), narrow ? "B" : "Затемнение (B)", s13, A.blackout)) A.blackout = !A.blackout;
  if (narrow && ImGui::IsItemHovered()) ImGui::SetTooltip("Затемнение (B)");
}

// ───────── мониторы ─────────
inline void monitor(ImVec2 a, ImVec2 b, int mi) { const bool comp = mi == 0;
  const ImVec2 ca(a.x + 6, a.y + 6), cb(b.x - 6, b.y - 6 - 26);
  DL()->AddRectFilled(ca, cb, C(0x000000), 4);
  ID3D11ShaderResourceView* src = nullptr; int W = A.cmp.W, H = A.cmp.H;
  Clip* sc = A.selL >= 0 && A.selL < (int)A.layers.size() && A.selC >= 0 ? &A.layers[A.selL].cell(A.selC) : nullptr;
  const int ms = gMonSrc[mi];
  if (ms == -1) src = compView(); else if (ms == -2) src = previewSrv(W, H);
  else if (ms >= 0) src = ms < (int)A.layers.size() ? A.comp.capSrv(ms) : nullptr;
  else if (ms == -4 || ms == -5) src = A.comp.capSrv(-4 - ms + 60);  // шина кроссфейдера A / B
  else if (ms == -3) src = A.selL >= 0 && A.selL < (int)A.layers.size() ? A.comp.capSrv(A.selL) : nullptr;  // выбранный слой
  else if (ms <= -10 && -10 - ms < (int)SCR.size()) { src = SRUN.srvAt(size_t(-10 - ms)); W = SCR[size_t(-10 - ms)].w; H = SCR[size_t(-10 - ms)].h; }
  if (!gMonChk[mi]) DL()->AddRectFilled(ca, cb, C(0x1b1b1b));  // «Фон: чёрный» (как монитор композиции Resolume): вокруг — серое поле, кадр — чёрный
  if (gMonChk[mi]) { DL()->PushClipRect(ca, cb, true); for (float yy = ca.y; yy < cb.y; yy += 10) for (float xx = ca.x; xx < cb.x; xx += 10) if ((int((xx - ca.x) / 10) + int((yy - ca.y) / 10)) % 2) DL()->AddRectFilled(ImVec2(xx, yy), ImVec2(xx + 10, yy + 10), C(0x2a2a2a)); DL()->PopClipRect(); }
  // масштаб и сдвиг (как Resolume: «Fit ▾», ✋): 0 — вписать; колесо над картинкой — масштаб, рука или средняя кнопка — тянуть
  static float zoom[4] = {0, 0, 0, 0}; static ImVec2 pan[4]; static bool hand[4] = {false, false, false, false};
  const float kFit = std::min((cb.x - ca.x - 2) / std::max(1, W), (cb.y - ca.y - 2) / std::max(1, H)); const float kz = zoom[mi] > 0 ? zoom[mi] : kFit;
  if (ImGui::IsMouseHoveringRect(ca, cb) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) /* поверх — список или окно: колесо их, не монитора */ && ImGui::GetIO().MouseWheel != 0 && !wheelEaten) { wheelEaten = true; const float nk = std::max(0.02f, std::min(8.f, kz * (ImGui::GetIO().MouseWheel > 0 ? 1.15f : 1 / 1.15f)));
    const ImVec2 mc = ImGui::GetMousePos(), cc((ca.x + cb.x) / 2 + pan[mi].x, (ca.y + cb.y) / 2 + pan[mi].y); pan[mi].x += (mc.x - cc.x) * (1 - nk / kz); pan[mi].y += (mc.y - cc.y) * (1 - nk / kz); zoom[mi] = nk; }
  if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseHoveringRect(ca, cb) && ((hand[mi] && ImGui::IsMouseDown(0)) || ImGui::IsMouseDown(2))) { pan[mi].x += ImGui::GetIO().MouseDelta.x; pan[mi].y += ImGui::GetIO().MouseDelta.y; if (zoom[mi] <= 0) zoom[mi] = kFit; }
  if (zoom[mi] <= 0) pan[mi] = ImVec2(0, 0);
  if (src) { const float k = zoom[mi] > 0 ? zoom[mi] : kFit; const ImVec2 sz(W * k, H * k), p((ca.x + cb.x - sz.x) / 2 + pan[mi].x, (ca.y + cb.y - sz.y) / 2 + pan[mi].y);
    DL()->PushClipRect(ca, cb, true); if (!gMonChk[mi]) DL()->AddRectFilled(p, ImVec2(p.x + sz.x, p.y + sz.y), C(0x000000));  /* чёрная зона кадра — с масштабом и сдвигом */
    DL()->AddImage((ImTextureID)(intptr_t)src, p, ImVec2(p.x + sz.x, p.y + sz.y)); DL()->AddRect(ImVec2(p.x - 1, p.y - 1), ImVec2(p.x + sz.x + 1, p.y + sz.y + 1), C(0x3a4250)); DL()->PopClipRect(); }  // рамка кадра: масштаб и сдвиг видны и на чёрном
  // рамка трансформации клипа на превью (Transform Widget, как Resolume): внутри — двигать, квадратики на сторонах — растягивать, кружки в углах — поворачивать
  if (ms == -2 && gMonTw[mi] && sc && !sc->empty() && A.selL >= 0 && A.selL < (int)A.layers.size()) {
    Layer& L = A.layers[size_t(A.selL)]; Clip& K = *sc; auto md = K.media >= 0 ? A.byId(K.media) : nullptr; int nw = md ? md->w : A.cmp.W, nh = md ? md->h : A.cmp.H; if (nw <= 0) nw = A.cmp.W; if (nh <= 0) nh = A.cmp.H;
    float q[4]; A.fitRect(nw, nh, A.fitOf(K, L), q); const float k = zoom[mi] > 0 ? zoom[mi] : kFit; const ImVec2 o((ca.x + cb.x - A.cmp.W * k) / 2 + pan[mi].x, (ca.y + cb.y - A.cmp.H * k) / 2 + pan[mi].y);
    const double D = 3.14159265358979 / 180; auto fwd = [&](int upto, double m[6]) { m[0] = 1; m[1] = 0; m[2] = 0; m[3] = 1; m[4] = A.cmp.W / 2.0; m[5] = A.cmp.H / 2.0; const Xf* xs[3] = {&A.cmp.xf, &L.xf, &K.xf};
      auto mul = [&](double a2, double b2, double c2, double d2, double e2, double f2) { const double n0 = m[0] * a2 + m[2] * b2, n1 = m[1] * a2 + m[3] * b2, n2 = m[0] * c2 + m[2] * d2, n3 = m[1] * c2 + m[3] * d2, n4 = m[0] * e2 + m[2] * f2 + m[4], n5 = m[1] * e2 + m[3] * f2 + m[5]; m[0] = n0; m[1] = n1; m[2] = n2; m[3] = n3; m[4] = n4; m[5] = n5; };
      for (int g = 0; g < upto; g++) { const Xf& x = *xs[g]; mul(1, 0, 0, 1, x.tx + x.ax, x.ty + x.ay); const double r = x.rot * D; mul(std::cos(r), std::sin(r), -std::sin(r), std::cos(r), 0, 0); mul(double(x.sc) * x.scw * std::cos(x.ry * D), 0, 0, double(x.sc) * x.sch * std::cos(x.rx * D), 0, 0); mul(1, 0, 0, 1, -x.ax, -x.ay); } };
    double M[6]; fwd(3, M); auto toS = [&](double x, double y) { return ImVec2(o.x + float(M[0] * x + M[2] * y + M[4]) * k, o.y + float(M[1] * x + M[3] * y + M[5]) * k); };
    const ImVec2 c4[4] = {toS(q[0], q[1]), toS(q[0] + q[2], q[1]), toS(q[0] + q[2], q[1] + q[3]), toS(q[0], q[1] + q[3])}; const ImU32 GR = C(0x36c9a0);
    DL()->PushClipRect(ca, cb, true); for (int i = 0; i < 4; i++) DL()->AddLine(c4[i], c4[(i + 1) % 4], GR, 1.5f);
    const ImVec2 mid[4] = {ImVec2((c4[0].x + c4[1].x) / 2, (c4[0].y + c4[1].y) / 2), ImVec2((c4[1].x + c4[2].x) / 2, (c4[1].y + c4[2].y) / 2), ImVec2((c4[2].x + c4[3].x) / 2, (c4[2].y + c4[3].y) / 2), ImVec2((c4[3].x + c4[0].x) / 2, (c4[3].y + c4[0].y) / 2)};
    for (auto& p : mid) { DL()->AddRectFilled(ImVec2(p.x - 5, p.y - 5), ImVec2(p.x + 5, p.y + 5), C(0x1c3a32)); DL()->AddRect(ImVec2(p.x - 5, p.y - 5), ImVec2(p.x + 5, p.y + 5), GR, 0, 0, 1.5f); }
    for (auto& p : c4) DL()->AddCircle(p, 7, GR, 0, 1.5f); DL()->PopClipRect();
    // перевод точки экрана в систему клипа до его собственного масштаба: u = R⁻¹·(P⁻¹·точка − (t + a))
    double P[6]; fwd(2, P); auto toU = [&](ImVec2 sp) { const double X = (sp.x - o.x) / k, Y = (sp.y - o.y) / k; const double det = P[0] * P[3] - P[1] * P[2]; if (std::fabs(det) < 1e-12) return ImVec2(0, 0);
      const double px = X - P[4], py = Y - P[5]; double lx = (P[3] * px - P[2] * py) / det, ly = (-P[1] * px + P[0] * py) / det; lx -= K.xf.tx + K.xf.ax; ly -= K.xf.ty + K.xf.ay; const double r = -K.xf.rot * D;
      return ImVec2(float(lx * std::cos(r) - ly * std::sin(r)), float(lx * std::sin(r) + ly * std::cos(r))); };
    static int twDrag = 0; static ImVec2 twLast; static double twA0 = 0, twR0 = 0; const ImVec2 mp = ImGui::GetMousePos(); int hov = 0;
    for (int i = 0; i < 4; i++) { if (std::hypot(mp.x - mid[i].x, mp.y - mid[i].y) < 8) hov = 10 + i; } for (int i = 0; i < 4 && !hov; i++) if (std::hypot(mp.x - c4[i].x, mp.y - c4[i].y) < 10) hov = 20 + i;
    auto inside = [&](ImVec2 p) { bool in = false; for (int i = 0, j = 3; i < 4; j = i++) if (((c4[i].y > p.y) != (c4[j].y > p.y)) && (p.x < (c4[j].x - c4[i].x) * (p.y - c4[i].y) / (c4[j].y - c4[i].y) + c4[i].x)) in = !in; return in; };
    if (!hov && inside(mp)) hov = 1; const bool canGrab = !hand[mi] && ImGui::IsMouseHoveringRect(ca, cb) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
    if (canGrab && hov) ImGui::SetMouseCursor(hov >= 20 ? ImGuiMouseCursor_Hand : hov >= 10 ? ((hov - 10) % 2 ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_ResizeNS) : ImGuiMouseCursor_ResizeAll);
    if (canGrab && hov && ImGui::IsMouseClicked(0)) { twDrag = hov + 100 * (mi + 1); twLast = mp; const ImVec2 ctr((c4[0].x + c4[2].x) / 2, (c4[0].y + c4[2].y) / 2); twA0 = std::atan2(mp.y - ctr.y, mp.x - ctr.x); twR0 = K.xf.rot; }
    if (twDrag / 100 == mi + 1) { const int h = twDrag % 100; if (!ImGui::IsMouseDown(0)) twDrag = 0; else {
        if (h == 1) { const double det = P[0] * P[3] - P[1] * P[2]; if (std::fabs(det) > 1e-12) { const double dx = (mp.x - twLast.x) / k, dy = (mp.y - twLast.y) / k; K.xf.tx += float((P[3] * dx - P[2] * dy) / det); K.xf.ty += float((-P[1] * dx + P[0] * dy) / det); } twLast = mp; }
        else if (h >= 10 && h < 20) { const ImVec2 u = toU(mp); const int e = h - 10; const float sc = std::max(1e-3f, K.xf.sc);
          if (e == 1 || e == 3) { const double ex = (e == 1 ? q[0] + q[2] : q[0]) - K.xf.ax; if (std::fabs(ex) > 1) K.xf.scw = std::max(0.01f, float(u.x / (ex * sc))); }
          else { const double ey = (e == 2 ? q[1] + q[3] : q[1]) - K.xf.ay; if (std::fabs(ey) > 1) K.xf.sch = std::max(0.01f, float(u.y / (ey * sc))); } }
        else if (h >= 20) { const ImVec2 ctr((c4[0].x + c4[2].x) / 2, (c4[0].y + c4[2].y) / 2); const double a1 = std::atan2(mp.y - ctr.y, mp.x - ctr.x); K.xf.rot = float(twR0 + (a1 - twA0) / D); } } } }
  else if (ms == -2 && sc && !sc->empty()) { DL()->PushClipRect(ca, cb, true); clipThumb(*sc, ca, cb); DL()->PopClipRect(); }
  DL()->AddRect(ca, cb, C(LINE), 4);
  const ImVec2 pa(a.x + 6, cb.y + 4), pb(b.x - 6, cb.y + 26);
  char cap[160];
  const float capR = (pb.x - pa.x > 260) ? pb.x - 152 : pb.x - 30;  // подпись не заходит под масштаб
  if (ms != -1 && ms != -2) { if (ms >= 0) snprintf(cap, sizeof cap, "%s · %d×%d", ms < (int)A.layers.size() ? A.layers[size_t(ms)].name.c_str() : "—", A.cmp.W, A.cmp.H); else if (ms == -3) snprintf(cap, sizeof cap, "Выбранный слой · %s", A.selL >= 0 && A.selL < (int)A.layers.size() ? A.layers[size_t(A.selL)].name.c_str() : "—"); else if (-10 - ms < (int)SCR.size()) snprintf(cap, sizeof cap, "Выход · %s · %d×%d", SCR[size_t(-10 - ms)].name.c_str(), W, H); else snprintf(cap, sizeof cap, "—"); text(pa, ImVec2(capR, pb.y), cap, F.f12, C(MUTE), 0); }
  else if (ms == -1) { snprintf(cap, sizeof cap, "Композиция · %d×%d", A.cmp.W, A.cmp.H); text(pa, pb, cap, F.f12, C(MUTE), 0);
    const bool live = std::any_of(A.layers.begin(), A.layers.end(), [](const Layer& L) { return L.active >= 0; });
    if (live) text(ImVec2(capR - 70, pa.y), ImVec2(capR - 6, pb.y), "● эфир", F.f12, C(LIVE), 2); }
  else if (gPvFileOn && A.selC < 0) { auto fm = A.byId(gPvFile.media); snprintf(cap, sizeof cap, "Превью · файл %s", fm ? fm->name.c_str() : ""); }
  else { if (sc && !sc->empty()) snprintf(cap, sizeof cap, "Превью · %s · %s, колонка %d", clipName(*sc).c_str(), A.layers[A.selL].name.c_str(), A.selC + 1); else snprintf(cap, sizeof cap, "Превью · нет клипа");
    text(pa, ImVec2(capR, pb.y), cap, F.f12, C(MUTE), 0); }
  BtnStyle g; g.f = F.f13; g.bg = 0xFFFFFFFF; g.bd = 0xFFFFFFFF; g.fg = MUTE; char pid[8]; snprintf(pid, sizeof pid, "monm%d", mi); char gid[8]; snprintf(gid, sizeof gid, "mg%d", mi);
  if (pb.x - pa.x > 260) {  // масштаб ▾ и рука — справа внизу, как Resolume (у всех мониторов, и у композиции)
    char zl[16]; if (zoom[mi] <= 0) snprintf(zl, sizeof zl, "Вписать"); else snprintf(zl, sizeof zl, "%.0f%%", zoom[mi] * 100); char zid[8], zp[8], hid[8]; snprintf(zid, sizeof zid, "mz%d", mi); snprintf(zp, sizeof zp, "mzp%d", mi); snprintf(hid, sizeof hid, "mh%d", mi);
    DL()->AddRectFilled(ImVec2(pb.x - 148, pa.y), ImVec2(pb.x, pb.y), C(0x161616));
    if (selectBox(zid, ImVec2(pb.x - 146, pa.y + 1), ImVec2(86, 20), zl, F.f12, 0xFFFFFFFF, 0xFFFFFFFF, 0xc8c8c8)) ImGui::OpenPopup(zp);
    if (MenuSt zs; ImGui::BeginPopup(zp)) { if (mItem("Вписать", nullptr, zoom[mi] <= 0)) zoom[mi] = 0; const float zz[] = {0.1f, 0.25f, 0.5f, 1, 2, 4}; for (float z : zz) { char t[16]; snprintf(t, sizeof t, "%.0f%%", z * 100); if (mItem(t, nullptr, std::fabs(zoom[mi] - z) < 1e-3f)) { zoom[mi] = z; pan[mi] = ImVec2(0, 0); } } ImGui::EndPopup(); }
    BtnStyle hs = g; hs.onBg = 0x3a3a3a; hs.onFg = 0xffffff; if (button(hid, ImVec2(pb.x - 56, pa.y), ImVec2(26, 22), "✋", hs, hand[mi])) hand[mi] = !hand[mi];
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Сдвиг картинки мышью (средняя кнопка — всегда). Колесо — масштаб."); }
  if (button(gid, ImVec2(pb.x - 26, pa.y), ImVec2(26, 22), "⚙", g)) ImGui::OpenPopup(pid);
  if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseHoveringRect(ca, cb) && ImGui::IsMouseClicked(1)) ImGui::OpenPopup(pid);  // правый щелчок по картинке — то же меню
  if (MenuSt mst; ImGui::BeginPopup(pid)) { int& v = gMonSrc[mi]; mHead("Монитор");
    if (mItem("Композиция", nullptr, v == -1)) v = -1; if (mItem("Превью (выбранный клип)", nullptr, v == -2)) v = -2;
    for (int k = 0; k < (int)SCR.size(); k++) if (mItem(("Выход · " + SCR[size_t(k)].name).c_str(), nullptr, v == -10 - k)) v = -10 - k;
    ImGui::Separator(); mHead("Слои"); if (mItem("Выбранный слой", nullptr, v == -3)) v = -3; for (int k = (int)A.layers.size() - 1; k >= 0; k--) if (k < 60 && mItem(A.layers[size_t(k)].name.c_str(), nullptr, v == k)) v = k;
    ImGui::Separator(); mHead("Кроссфейдер"); if (mItem("Результат", nullptr, false)) v = -1; if (mItem("Шина A", nullptr, v == -4)) v = -4; if (mItem("Шина B", nullptr, v == -5)) v = -5;
    ImGui::Separator(); if (mItem("Снимок", "Ctrl+Alt+P")) snapshot(); if (mItem("Копировать картинку")) copyImage(src);
    if (mItem("Рамка трансформации", nullptr, gMonTw[mi])) gMonTw[mi] = !gMonTw[mi];
    ImGui::Separator(); if (mItem("Фон: шахматка", nullptr, gMonChk[mi])) gMonChk[mi] = true; if (mItem("Фон: чёрный", nullptr, !gMonChk[mi])) gMonChk[mi] = false;
    if (mi >= 2) { ImGui::Separator(); if (mItem("Закрыть монитор")) gMonOn[mi] = false; }
    ImGui::EndPopup(); }
}

// ───────── заголовок, меню, строка состояния ─────────
inline void titleBar(ImVec2 a, float w) {
  const ImVec2 b(a.x + w, a.y + 29); DL()->AddRectFilled(a, b, C(TITLE));
  { const bool air = !OUTS.wins.empty() && !outOff; const ImVec2 c(a.x + 14.5f, a.y + 14.5f); const float g = air ? 0.55f + 0.45f * std::sin(float(ImGui::GetTime()) * 4) : 0;  // точка — «в эфире»: красная и дышит, когда выход открыт
    DL()->AddCircleFilled(c, 7, air ? C(LIVE, .25f * g) : C(0x2a2f38)); DL()->AddCircleFilled(c, 4.5f, air ? C(LIVE) : C(0x5a6270));
    if (ImGui::IsMouseHoveringRect(ImVec2(c.x - 9, c.y - 9), ImVec2(c.x + 9, c.y + 9))) ImGui::SetTooltip(air ? "В эфире: выход открыт на %d дисплее(ях)" : "Выход не открыт (Выход на экран — F)", (int)OUTS.wins.size()); }
  std::string nm = A.compPath.empty() ? "Без названия" : u8(A.compPath.substr(A.compPath.find_last_of(L"\\/") + 1));
  { const size_t d = nm.rfind(".ms2"); if (d != std::string::npos) nm.resize(d); }
  char t[256]; snprintf(t, sizeof t, "Медиасервер — %s (%d×%d)", nm.c_str(), A.cmp.W, A.cmp.H); text(a, b, t, F.f12, C(MUTE), 1);
  // кнопка версии — как в VLP: есть новая версия — светится «↑ x.y.z», щелчок — «Обновить»; нет — щелчок проверяет
  const int us = upd::state; std::string nv; { std::lock_guard<std::mutex> g(upd::mx); nv = upd::newVer; }
  std::string ver = us == 2 ? "↑ " + nv : us == 5 ? (upd::total > 0 ? "скачиваю " + std::to_string(int(100 * upd::got / std::max(1LL, (long long)upd::total))) + "%" : std::string("скачиваю…")) : us == 6 ? "ставлю…" : us == 1 ? std::string("v") + MS2_VERSION + " …" : std::string("v") + MS2_VERSION;
  const float vw = textSize(F.f11b, ver.c_str()).x + 18; const ImVec2 p(b.x - 8 - vw, a.y + 5), q(b.x - 8, a.y + 24);
  ImGui::SetCursorScreenPos(p); const bool clk = ImGui::InvisibleButton("##ver", ImVec2(vw, q.y - p.y)); const bool hv = ImGui::IsItemHovered();
  if (us == 2) { const float g = 0.5f + 0.5f * std::sin(float(ImGui::GetTime()) * 3); DL()->AddRectFilled(ImVec2(p.x - 2, p.y - 2), ImVec2(q.x + 2, q.y + 2), IM_COL32(0x4a, 0x90, 0xe8, int(60 + 80 * g)), 8);
    DL()->AddRectFilled(p, q, C(0x2b5fd0), 6); text(p, q, ver.c_str(), F.f11b, C(0xffffff), 1); }
  else if (us == 5 || us == 6) { const float fr = us == 6 ? 1.f : upd::total > 0 ? float(upd::got) / float(upd::total) : 0.f;  // полоса загрузки прямо в кнопке
    DL()->AddRectFilled(p, q, C(0x131b2b), 6); DL()->AddRectFilled(p, ImVec2(p.x + (q.x - p.x) * std::min(1.f, fr), q.y), C(0x2b5fd0), 6); DL()->AddRect(p, q, C(0x4a90e8), 6); text(p, q, ver.c_str(), F.f11b, C(0xffffff), 1); }
  else { DL()->AddRectFilled(p, q, C(hv ? 0x1b2740 : 0x131b2b), 6); DL()->AddRect(p, q, C(0x283548), 6); text(p, q, ver.c_str(), F.f11b, C(0x94a3b8), 1); }
  if (hv) ImGui::SetTooltip("%s", us == 2 ? ("Доступна версия " + nv + " — нажмите, чтобы обновить").c_str() : (std::string("Медиасервер 2 · ") + MS2_VERSION + " — нажмите, чтобы проверить обновления").c_str());
  static bool userAsk = false;
  static bool updProg = false;
  const bool clk2 = clk || gUpdReq; gUpdReq = false;
  if (clk2) { if (us == 2) ImGui::OpenPopup("##updask"); else if (us != 5 && us != 6) { upd::check(true); userAsk = true; A.status = "Проверяю обновления…"; } }
  if (userAsk && (us == 3 || us == 4 || us == 2)) { userAsk = false; if (us == 3) A.status = std::string("Установлена последняя версия — ") + MS2_VERSION; else if (us == 4) { std::lock_guard<std::mutex> g(upd::mx); A.status = "Не удалось проверить обновления: " + upd::err; } else ImGui::OpenPopup("##updask"); }
  if (us == 2 && !upd::asked) { upd::asked = true; ImGui::OpenPopup("##updask"); }  // сразу предлагаем, как только нашлась (раз на версию)
  if (ImGui::GetTime() - upd::lastCheck > 3 * 3600 && us != 1 && us != 5 && us != 6) upd::check(false);  // при запуске и раз в 3 часа
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  { const std::string ttl = "Доступна версия " + nv, sub = std::string("Сейчас установлена ") + MS2_VERSION;
    if (dlgBegin("##updask", ttl.c_str(), sub.c_str(), 500)) {
      std::string nt; { std::lock_guard<std::mutex> g(upd::mx); nt = upd::notes; }
      if (!nt.empty()) { ImGui::PushFont(F.f12b, F.f12b->LegacySize); ImGui::TextColored(V(0x6aaeff), "ЧТО НОВОГО"); ImGui::PopFont();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, V(0x0f1218)); ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 10));
        const float th = std::min(220.f, ImGui::CalcTextSize(nt.c_str(), nullptr, false, 430).y + 22);
        ImGui::BeginChild("##notes", ImVec2(-1, th), ImGuiChildFlags_AlwaysUseWindowPadding); ImGui::PushTextWrapPos(0); ImGui::TextUnformatted(nt.c_str()); ImGui::PopTextWrapPos(); ImGui::EndChild();
        ImGui::PopStyleVar(2); ImGui::PopStyleColor(); ImGui::Dummy(ImVec2(0, 2)); }
      ImGui::TextDisabled("Программа скачает версию, поставит её и откроется снова — композиция сохранится.");
      dlgRight(110 + 140 + 10);
      if (dlgButton("Позже", false, 110)) ImGui::CloseCurrentPopup(); ImGui::SameLine();
      if (dlgButton("Обновить", true, 140)) { upd::install(); A.status = "Скачиваю обновление " + nv + "…"; ImGui::CloseCurrentPopup(); updProg = true; }
      dlgEnd(); } }
  if (updProg) { ImGui::OpenPopup("##updprog"); updProg = false; }
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  { const std::string ttl = std::string(us == 6 ? "Ставлю версию " : us == 4 ? "Обновление не удалось" : "Скачиваю версию ") + (us == 4 ? std::string() : nv);
    const char* sub = us == 6 ? "Программа закроется и откроется снова" : us == 4 ? "Можно скачать вручную со страницы релиза" : "После загрузки программа перезапустится сама";
    if (dlgBegin("##updprog", ttl.c_str(), sub, 480)) {  // ход обновления: сколько скачано, скорость, сколько осталось
      const long long g2 = upd::got, t2 = upd::total; const float fr = us == 6 ? 1.f : t2 > 0 ? float(g2) / float(t2) : -1.f;
      static double t0 = 0, lt = 0; static long long lg = 0; static float spd = 0; const double now = ImGui::GetTime();
      if (g2 < lg || t0 == 0) { t0 = now; lt = now; lg = g2; spd = 0; }
      if (now - lt > 0.5) { const float s1 = float(g2 - lg) / float(now - lt); spd = spd <= 0 ? s1 : spd * 0.7f + s1 * 0.3f; lg = g2; lt = now; }
      char l[64], r[96]; if (t2 > 0) snprintf(l, sizeof l, "%.1f из %.1f МБ", g2 / 1048576.0, t2 / 1048576.0); else snprintf(l, sizeof l, "%.1f МБ", g2 / 1048576.0);
      if (us == 6) snprintf(r, sizeof r, "готово · ставлю"); else if (t2 > 0 && spd > 1000) { const int left = int((t2 - g2) / spd); snprintf(r, sizeof r, "%d %% · %.1f МБ/с · ~%d с", int(fr * 100 + .5f), spd / 1048576.0, std::max(0, left)); }
      else if (t2 > 0) snprintf(r, sizeof r, "%d %%", int(fr * 100 + .5f)); else snprintf(r, sizeof r, "соединяюсь…");
      dlgProgress(us == 4 ? 0.f : fr, l, us == 4 ? nullptr : r);
      if (us == 4) { std::string e; { std::lock_guard<std::mutex> g(upd::mx); e = upd::err; } ImGui::PushStyleColor(ImGuiCol_Text, V(0xff7b7b)); ImGui::PushTextWrapPos(0); ImGui::TextUnformatted(e.c_str()); ImGui::PopTextWrapPos(); ImGui::PopStyleColor();
        dlgRight(110); if (dlgButton("Закрыть", false, 110)) ImGui::CloseCurrentPopup(); }
      dlgEnd(); } }
}
inline const char* kMenus[] = {"Медиасервер", "Композиция", "Дека", "Группа", "Слой", "Колонка", "Клип", "Выход", "Ярлыки", "Вид"};
void menuItems(int i);  // содержимое меню — в main.cpp
inline int forceMenu = -1;  // снимки: открыть меню
inline void menuBar(ImVec2 a, float w) {
  const ImVec2 b(a.x + w, a.y + 33); DL()->AddRectFilled(a, b, C(PAN)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(LINE));
  static int open = -1; float x = a.x + 6;
  for (int i = 0; i < 10; i++) { const float tw = textSize(F.f13, kMenus[i]).x + 20; const ImVec2 p(x, a.y + 2), q(x + tw, a.y + 30);
    ImGui::SetCursorScreenPos(p); ImGui::PushID(i); const bool c = ImGui::InvisibleButton("##m", ImVec2(tw, 28)); const bool hov = ImGui::IsItemHovered(); ImGui::PopID();
    char pid[16]; snprintf(pid, sizeof pid, "menu%d", i);
    if (c || forceMenu == i) { ImGui::OpenPopup(pid); open = i; if (forceMenu == i) forceMenu = -1; }
    if (hov && open >= 0 && open != i && !ImGui::IsPopupOpen(pid)) { ImGui::OpenPopup(pid); open = i; }
    const bool isOpen = ImGui::IsPopupOpen(pid);
    if (isOpen || hov) DL()->AddRectFilled(p, q, C(PAN3), 4);
    text(p, q, kMenus[i], F.f13, C(INK), 1);
    ImGui::SetNextWindowPos(ImVec2(p.x, q.y + 1)); ImGui::SetNextWindowSizeConstraints(ImVec2(280, 0), ImVec2(600, 900));
    { MenuSt ms; if (ImGui::BeginPopup(pid)) { menuItems(i); ImGui::EndPopup(); } else if (open == i && !isOpen) open = -1; }
    x += tw + 2; }
}
inline void footer(ImVec2 a, float w) {
  const ImVec2 b(a.x + w, a.y + 28); DL()->AddRectFilled(a, b, C(BG)); DL()->AddLine(a, ImVec2(b.x, a.y), IM_COL32(255, 255, 255, 15));
  float x = a.x + 10; const float y0 = a.y + 4, y1 = a.y + 22;
  auto seg = [&](const char* pre, const char* val, const char* post, int nd = 0) {  // nd — постоянная ширина числа (цифр): строка не дёргается, когда меняются числа
    if (pre && *pre) { text(ImVec2(x, y0), ImVec2(x + 400, y1), pre, F.f12, C(MUTE), 0); x += textSize(F.f12, pre).x + 4; }
    if (val && *val) { const float vw = textSize(F.f12m, val).x, rw = nd > 0 ? std::max(vw, textSize(F.f12m, "0").x * nd) : vw;
      text(ImVec2(x + rw - vw, y0), ImVec2(x + rw + 2, y1), val, F.f12m, C(INK), 0); x += rw + (post && *post ? 4 : 0); }
    if (post && *post) { text(ImVec2(x, y0), ImVec2(x + 400, y1), post, F.f12, C(MUTE), 0); x += textSize(F.f12, post).x; }
    x += 18; };
  static std::string ver = std::string("Медиасервер · v") + MS2_VERSION;
  seg(ver.c_str(), nullptr, nullptr);
  SYSTEMTIME st; GetLocalTime(&st); char clk[16]; snprintf(clk, sizeof clk, "%02d:%02d", st.wHour, st.wMinute); seg(clk, nullptr, nullptr);
  char res[32]; snprintf(res, sizeof res, "%d×%d", A.cmp.W, A.cmp.H); seg("Композиция", res, nullptr);
  int live = 0; for (auto& L : A.layers) live += L.active >= 0; char lv[8]; snprintf(lv, sizeof lv, "%d", live); seg("В эфире", lv, nullptr, 2);
  char ms[16]; snprintf(ms, sizeof ms, "%.1f", A.renderMs);
  { text(ImVec2(x, y0), ImVec2(x + 200, y1), "кадр:", F.f12, C(MUTE), 0); x += textSize(F.f12, "кадр:").x + 4;
    const char* eng = A.warp ? "программно" : "видеокарта"; text(ImVec2(x, y0), ImVec2(x + 200, y1), eng, F.f12m, C(INK), 0); x += textSize(F.f12m, eng).x + 4;
    text(ImVec2(x, y0), ImVec2(x + 200, y1), "·", F.f12, C(MUTE), 0); x += 10; seg(nullptr, ms, "мс", 5); }
  char fps[16]; snprintf(fps, sizeof fps, "%.0f", ImGui::GetIO().Framerate); seg("выдача", fps, "к/с", 4);
  // как в 1.0.x: частота экрана, самый длинный кадр за 2 с («рывок»), пропуски кадров и скачки таймкода с запуска
  if (VW.stats) { static int hz = 0; static double hzT = -10; if (ImGui::GetTime() - hzT > 5) { DEVMODEW dm = {}; dm.dmSize = sizeof dm; if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &dm)) hz = int(dm.dmDisplayFrequency); hzT = ImGui::GetTime(); }
    static double win[2] = {0, 0}, winT = 0; static long long skips = 0; const double dt = ImGui::GetIO().DeltaTime; if (ImGui::GetTime() - winT > 2) { win[0] = win[1]; win[1] = 0; winT = ImGui::GetTime(); } win[1] = std::max(win[1], dt);
    if (hz > 0 && ImGui::GetFrameCount() > 120 && dt > 1.5 / hz) skips += std::max(1LL, (long long)std::floor(dt * hz - 0.5));
    char t[16]; if (hz > 0) { snprintf(t, sizeof t, "%d", hz); seg("экран", t, "Гц", 3); }
    snprintf(t, sizeof t, "%.0f", std::max(win[0], win[1]) * 1000); seg("рывок", t, "мс", 4);
    snprintf(t, sizeof t, "%lld", skips); seg("видео пропуск", t, nullptr, 6);
    snprintf(t, sizeof t, "%d", XC.jumps); seg("ТС пропуск", t, nullptr, 4); }
  seg("звук", A.aout.running() ? A.aout.dev.c_str() : "—", nullptr);
  char on[16]; snprintf(on, sizeof on, "%d", (int)OUTS.wins.size()); seg("выход", OUTS.wins.empty() ? "—" : on, nullptr);
  if (REC.on) seg(nullptr, "● запись", nullptr);
  if (NOUT.on) { char n[16]; snprintf(n, sizeof n, "%d", NOUT.connections()); seg("NDI", n, nullptr, 2); }
  if (!A.lastErr.empty()) text(ImVec2(x, y0), ImVec2(b.x - 10, y1), A.lastErr.c_str(), F.f12, C(0xff8a70), 0);
  else if (!A.status.empty()) text(ImVec2(x, y0), ImVec2(b.x - 10, y1), A.status.c_str(), F.f12, C(MUTE), 0);
}

// ───────── всё окно ─────────
void bodyLB(int tab, ImVec2 a, ImVec2 b);   // монитор композиции / превью
void bodyRT(int tab, ImVec2 a, ImVec2 b);   // клип
void bodyRB(int tab, ImVec2 a, ImVec2 b);   // композиция, слой, файлы, эффекты, источники, …
inline const char* kTabsRB[] = {"Композиция", "Слой", "Файлы", "Эффекты", "Источники", "Композиции", "Слайсы", "SMPTE", "Заметки", "Запись", "Ярлыки"};  // порядок как в 1.0.x; «Ярлыки» — только в режиме назначения (как Resolume)
inline const int kOrdRB[] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 7, 10};  // вкладка на экране → номер панели (7 — «Запись»)
inline void bodyRBd(int d, ImVec2 a, ImVec2 b) { bodyRB(kOrdRB[d], a, b); }
// ───────── перетаскиваемые панели (как Resolume): вкладку тянут в любую из пяти областей или меняют порядок ─────────
enum { P_GRID, P_MONC, P_MONP, P_CLIP, P_RB0 }; constexpr int P_MON3 = P_RB0 + 11, P_MON4 = P_RB0 + 12;  // ещё мониторы  // P_RB0 + i — панель i правого нижнего блока (kTabsRB)
inline const char* panelName(int p) { static const char* n[] = {"Сетка клипов", "Монитор композиции", "Монитор превью", "Клип"}; const int mi = p == P_MONC ? 0 : p == P_MONP ? 1 : p == P_MON3 ? 2 : p == P_MON4 ? 3 : -1;
  if (mi >= 0) { const int ms = gMonSrc[mi]; return ms == -1 ? "Монитор композиции" : ms == -2 ? "Монитор превью" : ms == -4 ? "Шина A" : ms == -5 ? "Шина B" : ms <= -10 ? "Монитор экрана" : "Монитор слоя"; }  // как Resolume: имя по источнику
  if (p < P_RB0) return n[p]; for (int d = 0; d < 11; d++) if (kOrdRB[d] == p - P_RB0) return kTabsRB[d]; return "?"; }  // kTabsRB — по порядку показа, панель — по номеру
inline bool panelVisible(int p) { if (p >= 0 && p < 32 && gPanelOff[p]) return false; if (p == P_MON3) return gMonOn[2]; if (p == P_MON4) return gMonOn[3]; return p != P_RB0 + 10 || learnMode; }  // «Ярлыки» — только в режиме назначения
struct Dock { std::vector<int> p; int cur = 0; };
inline Dock DK[5];  // 0 — слева сверху, 1 и 2 — слева снизу, 3 — справа сверху, 4 — справа снизу
inline void dockDefault() { DK[0] = {{P_GRID}, 0}; DK[1] = {{P_MONC}, 0}; DK[2] = {{P_MONP}, 0}; DK[3] = {{P_CLIP}, 0}; DK[4] = {{}, 0}; for (int i : kOrdRB) DK[4].p.push_back(P_RB0 + i); }
inline bool dockOk() { int seen[P_RB0 + 13] = {}; for (auto& d : DK) for (int p : d.p) { if (p < 0 || p >= P_RB0 + 13 || seen[p]) return false; seen[p] = 1; } for (int k : seen) if (!k) return false; return true; }
inline std::string dockSave() { std::string s; for (int i = 0; i < 5; i++) { if (i) s += ';'; for (size_t k = 0; k < DK[i].p.size(); k++) { if (k) s += ','; s += std::to_string(DK[i].p[k]); } } return s; }
inline void dockLoad(const std::string& s) { size_t a = 0; for (int i = 0; i < 5; i++) { const size_t e = s.find(';', a); const std::string part = s.substr(a, e == std::string::npos ? std::string::npos : e - a); DK[i] = {};
    size_t q = 0; while (q < part.size()) { const size_t c = part.find(',', q); const std::string t = part.substr(q, c == std::string::npos ? std::string::npos : c - q); if (!t.empty()) DK[i].p.push_back(atoi(t.c_str())); if (c == std::string::npos) break; q = c + 1; }
    if (e == std::string::npos) { for (int j = i + 1; j < 5; j++) DK[j] = {}; break; } a = e + 1; }
  if (!dockOk()) dockDefault(); }
inline void showPanel(int p) { for (auto& d : DK) for (size_t k = 0; k < d.p.size(); k++) if (d.p[k] == p) d.cur = int(k); }
/** «Вид → Раскладка»: готовые раскладки (как в Resolume) и свои, сохранённые. */
void applyLayout(const char* name, Layout ly, std::initializer_list<int> off, int mons = 2);
inline std::wstring layoutDir() { const std::wstring d = dataDir() + L"layouts\\"; CreateDirectoryW(d.c_str(), nullptr); return d; }
void layoutMenu();
inline int monAdd = -1;  // новый монитор: встать справа от монитора превью
inline int focusP = -1; inline bool dockReset = false, panelWasVis[P_RB0 + 13] = {};
inline std::string panelWin(int p) { return std::string(panelName(p)) + "###p" + std::to_string(p); }  // окно панели: подпись + постоянный id
inline int lastTabRB = -1; inline bool dockDirty = false; inline ImRect tabRc[P_RB0 + 13], slotRc[5];  // где вкладки и области (для проверок)
void drawPanel(int p, ImVec2 a, ImVec2 b);
inline void dockSlot(int s, ImVec2 a, ImVec2 b) {
  panelFrame(a, b); Dock& D = DK[s]; ImGui::PushID(s + 7100); slotRc[s] = ImRect(a, b);
  std::vector<int> vis; for (size_t k = 0; k < D.p.size(); k++) if (panelVisible(D.p[k])) vis.push_back(int(k));
  if (!vis.empty() && (D.cur < 0 || D.cur >= (int)D.p.size() || !panelVisible(D.p[size_t(D.cur)]))) D.cur = vis[0];
  // вкладки: не влезли — кнопка «»» со списком; выбранная видна всегда
  const float W = b.x - a.x - 2, more = 26; std::vector<float> tw; float tot = 0; for (int k : vis) { tw.push_back(textSize(F.f12m, panelName(D.p[size_t(k)])).x + 20); tot += tw.back(); }
  std::vector<int> shown; std::vector<int> hidden; { float x = 0; const float lim = tot > W ? W - more : W; for (size_t i = 0; i < vis.size(); i++) { if (x + tw[i] <= lim) { shown.push_back(int(i)); x += tw[i]; } else hidden.push_back(int(i)); }
    int ci = -1; for (size_t i = 0; i < vis.size(); i++) if (vis[i] == D.cur) ci = int(i);
    if (ci >= 0 && std::find(shown.begin(), shown.end(), ci) == shown.end()) { while (!shown.empty() && x + tw[size_t(ci)] > lim) { x -= tw[size_t(shown.back())]; hidden.insert(hidden.begin(), shown.back()); shown.pop_back(); } shown.push_back(ci); hidden.erase(std::find(hidden.begin(), hidden.end(), ci)); } }
  std::vector<std::pair<float, float>> tabX;  // где лежат вкладки (для вставки при перетаскивании)
  float x = a.x + 1; const float ty = a.y + 1;
  for (int i : shown) { const int k = vis[size_t(i)], p = D.p[size_t(k)]; const ImVec2 tp(x, ty), tq(x + tw[size_t(i)], ty + 26); tabX.push_back({tp.x, tq.x}); tabRc[p] = ImRect(tp, tq);
    ImGui::SetCursorScreenPos(tp); ImGui::PushID(p); if (ImGui::InvisibleButton("##t", ImVec2(tq.x - tp.x, 26))) { D.cur = k; if (p >= P_RB0) { tabRB = p - P_RB0; lastTabRB = tabRB; } else lastTabRB = -1; }
    const bool hov = ImGui::IsItemHovered();
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoHoldToOpenOthers)) { ImGui::SetDragDropPayload("MS2PANEL", &p, sizeof p); ImGui::TextUnformatted(panelName(p)); ImGui::EndDragDropSource(); }
    ImGui::PopID();
    if (k == D.cur) { DL()->AddRectFilled(tp, tq, C(PAN2)); DL()->AddRectFilled(ImVec2(tp.x, tq.y - 2), tq, C(ACC)); }
    text(tp, ImVec2(tq.x, tq.y - 1), panelName(p), F.f12m, C(k == D.cur || hov ? INK : MUTE), 1); x = tq.x; }
  if (!hidden.empty()) { const ImVec2 mp(a.x + 1 + W - more, ty); if (button("more", mp, ImVec2(more, 26), "»", bs(F.f13))) ImGui::OpenPopup("dkmore");
    if (MenuSt ms; ImGui::BeginPopup("dkmore")) { for (int i : hidden) { const int k = vis[size_t(i)], p = D.p[size_t(k)]; if (mItem(panelName(p))) { D.cur = k; if (p >= P_RB0) { tabRB = p - P_RB0; lastTabRB = tabRB; } } } ImGui::EndPopup(); } }
  // приём перетаскиваемой вкладки: на полосу вкладок — в это место, на тело — в конец
  if (const ImGuiPayload* pl = ImGui::GetDragDropPayload(); pl && pl->IsDataType("MS2PANEL") && ImGui::IsMouseHoveringRect(a, b, false)) {
    // бросить панель вкладкой в этот блок — куда угодно: на полосу вкладок (на место) или на середину (в конец), как в Resolume.
    // Тело панели — отдельное окно поверх, поэтому ловим сами, по прямоугольнику блока, и рисуем поверх всего.
    ImDrawList* fg = ImGui::GetForegroundDrawList(); const float mx = ImGui::GetIO().MousePos.x; const bool onStrip = ImGui::GetIO().MousePos.y < a.y + 28;
    int at = (int)D.p.size(); if (onStrip) { for (size_t i = 0; i < tabX.size(); i++) if (mx < (tabX[i].first + tabX[i].second) / 2) { at = vis[size_t(shown[i])]; break; } }
    fg->AddRectFilled(ImVec2(a.x + 1, a.y + 1), ImVec2(b.x - 1, b.y - 1), IM_COL32(74, 144, 232, 46)); fg->AddRect(ImVec2(a.x + 1, a.y + 1), ImVec2(b.x - 1, b.y - 1), C(ACC), 4, 0, 2.f);
    if (onStrip) { float lx = tabX.empty() ? a.x + 2 : tabX.back().second; for (size_t i = 0; i < tabX.size(); i++) if (vis[size_t(shown[i])] == at) { lx = tabX[i].first; break; } fg->AddRectFilled(ImVec2(lx - 1, a.y + 2), ImVec2(lx + 2, a.y + 26), C(ACC)); }
    { const char* t = "Отпустите — вкладкой в этот блок"; const ImVec2 ts = ImGui::CalcTextSize(t); const ImVec2 c((a.x + b.x) / 2, (a.y + b.y) / 2); fg->AddRectFilled(ImVec2(c.x - ts.x / 2 - 12, c.y - 16), ImVec2(c.x + ts.x / 2 + 12, c.y + 16), IM_COL32(20, 28, 40, 230), 6); fg->AddText(ImVec2(c.x - ts.x / 2, c.y - ts.y / 2), IM_COL32(255, 255, 255, 255), t); }
    if (ImGui::IsMouseReleased(0)) { const int p = *(const int*)pl->Data;
      for (int s2 = 0; s2 < 5; s2++) { auto& v = DK[s2].p; for (size_t k = 0; k < v.size(); k++) if (v[k] == p) { if (s2 == s && int(k) < at) at--; v.erase(v.begin() + long(k)); if (DK[s2].cur >= (int)v.size()) DK[s2].cur = std::max(0, (int)v.size() - 1); break; } }
      at = std::max(0, std::min(at, (int)D.p.size())); D.p.insert(D.p.begin() + at, p); D.cur = at; if (p >= P_RB0) { tabRB = p - P_RB0; lastTabRB = tabRB; } dockDirty = true; ImGui::ClearDragDrop(); } }
  ImGui::PopID();
  const ImVec2 ba(a.x + 1, a.y + 28), bb(b.x - 1, b.y - 1);
  if (vis.empty()) { text(ba, bb, "Перетащи сюда вкладку панели", F.f12, C(MUTE), 1); return; }
  ImGui::PushID(D.p[size_t(D.cur)] + 7200); drawPanel(D.p[size_t(D.cur)], ba, bb); ImGui::PopID();
}
void drawPanel(int p, ImVec2 a, ImVec2 b) { if (p == P_GRID) gridPanel(a, b); else if (p == P_MONC) monitor(a, b, 0); else if (p == P_MONP) monitor(a, b, 1); else if (p == P_MON3) monitor(a, b, 2); else if (p == P_MON4) monitor(a, b, 3); else if (p == P_CLIP) bodyRT(0, a, b); else bodyRB(p - P_RB0, a, b); }
inline void stack(const char* id, ImVec2 a, ImVec2 b, const char* const* names, int n, int& cur, void (*body)(int, ImVec2, ImVec2)) {
  panelFrame(a, b); ImGui::PushID(id); cur = tabs("tabs", ImVec2(a.x + 1, a.y + 1), b.x - a.x - 2, names, n, cur); ImGui::PopID();
  body(cur, ImVec2(a.x + 1, a.y + 28), ImVec2(b.x - 1, b.y - 1));
}
inline void frame() {
  ImGuiViewport* vp = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(vp->Pos); ImGui::SetNextWindowSize(vp->Size);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
  ImGui::Begin("##root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground);
  ImGui::PopStyleVar(2);
  const ImVec2 o = vp->Pos; const float W = vp->Size.x, H = vp->Size.y;
  DL()->AddRectFilled(o, ImVec2(o.x + W, o.y + H), C(BG));
  titleBar(o, W);
  const float top = o.y + 29 + 33, bot = o.y + H - 28;
  // панели (#dock: поля 0 6 6, разделители 6)
  const float x0 = o.x + 6, x1 = o.x + W - 6, y0 = top, y1 = bot - 6;
  const float lw = std::floor((x1 - x0 - 6) * LY.colL), lx1 = x0 + lw, rx0 = lx1 + 6;
  const float lth = std::floor((y1 - y0 - 6) * LY.topL), rth = std::floor((y1 - y0 - 6) * LY.topR);
  // панели — стыкуемые окна (как Resolume): вкладку тянут во вкладки другой области или к её краю — область делится; можно и отдельным окном
  if (!learnMode && tabRB == 10) tabRB = 0;
  if (tabRB != lastTabRB) { focusP = P_RB0 + tabRB; lastTabRB = tabRB; }  // кто-то сменил вкладку (щёлкнул слой, «Показать в браузере» …)
  ImGui::SetCursorScreenPos(ImVec2(x0, y0)); const ImGuiID ds = ImGui::GetID("ms2dock");
  if (dockReset || !ImGui::DockBuilderGetNode(ds) || ImGui::DockBuilderGetNode(ds)->IsLeafNode() && !ImGui::DockBuilderGetNode(ds)->Windows.Size) {  // раскладка по умолчанию — как была
    dockReset = false; ImGui::DockBuilderRemoveNode(ds); ImGui::DockBuilderAddNode(ds, ImGuiDockNodeFlags_DockSpace); ImGui::DockBuilderSetNodeSize(ds, ImVec2(x1 - x0, y1 - y0));
    ImGuiID L, R, LT, LB, LBl, LBr, RT, RB; ImGui::DockBuilderSplitNode(ds, ImGuiDir_Left, LY.colL, &L, &R);
    ImGui::DockBuilderSplitNode(L, ImGuiDir_Up, LY.topL, &LT, &LB); const int nMon = 2 + (gMonOn[2] ? 1 : 0) + (gMonOn[3] ? 1 : 0); ImGuiID MN[4] = {0, 0, 0, 0};
    if (nMon > 2) { ImGuiID rest = LB; for (int k = 0; k < nMon - 1; k++) { ImGuiID l2, r2; ImGui::DockBuilderSplitNode(rest, ImGuiDir_Left, 1.f / float(nMon - k), &l2, &r2); MN[k] = l2; rest = r2; } MN[nMon - 1] = rest; }
    ImGui::DockBuilderSplitNode(LB, ImGuiDir_Left, LY.monL, &LBl, &LBr); ImGui::DockBuilderSplitNode(R, ImGuiDir_Up, LY.topR, &RT, &RB);
    { const float TW = x1 - x0, TH = y1 - y0, lw2 = std::floor(TW * LY.colL), lt2 = std::floor(TH * LY.topL), rt2 = std::floor(TH * LY.topR), mw2 = std::floor(lw2 * LY.monL);  // размеры областей — явно, как было
      ImGui::DockBuilderSetNodeSize(L, ImVec2(lw2, TH)); ImGui::DockBuilderSetNodeSize(R, ImVec2(TW - lw2, TH)); ImGui::DockBuilderSetNodeSize(LT, ImVec2(lw2, lt2)); ImGui::DockBuilderSetNodeSize(LB, ImVec2(lw2, TH - lt2));
      ImGui::DockBuilderSetNodeSize(LBl, ImVec2(mw2, TH - lt2)); ImGui::DockBuilderSetNodeSize(LBr, ImVec2(lw2 - mw2, TH - lt2)); ImGui::DockBuilderSetNodeSize(RT, ImVec2(TW - lw2, rt2)); ImGui::DockBuilderSetNodeSize(RB, ImVec2(TW - lw2, TH - rt2)); }
    ImGui::DockBuilderDockWindow(panelWin(P_GRID).c_str(), LT);
    if (nMon > 2) { const int pm[4] = {P_MONC, P_MONP, gMonOn[2] ? P_MON3 : P_MON4, P_MON4}; for (int k = 0; k < nMon; k++) ImGui::DockBuilderDockWindow(panelWin(pm[k]).c_str(), MN[k]); }
    else { ImGui::DockBuilderDockWindow(panelWin(P_MONC).c_str(), LBl); ImGui::DockBuilderDockWindow(panelWin(P_MONP).c_str(), LBr); } ImGui::DockBuilderDockWindow(panelWin(P_CLIP).c_str(), RT);
    for (int k : kOrdRB) ImGui::DockBuilderDockWindow(panelWin(P_RB0 + k).c_str(), RB); ImGui::DockBuilderFinish(ds); focusP = P_RB0 + tabRB; }
  if (x1 - x0 >= 300 && y1 - y0 >= 200) { static ImVec2 last(0, 0); const ImVec2 now(x1 - x0, y1 - y0);  // крошечное окно (свернули) не считаем — иначе области сжимаются в ноль  // окно поменяло размер — все области тянутся пропорционально (как Resolume), а не только последняя
    if (ImGuiDockNode* root = ImGui::DockBuilderGetNode(ds)) { if (last.x <= 0 && root->Size.x > 0 && root->Size.y > 0) last = root->Size;  /* раскладка из файла сохранена при другом размере окна — тоже растягиваем */ if (last.x > 0 && last.y > 0 && (std::fabs(now.x - last.x) > 0.5f || std::fabs(now.y - last.y) > 0.5f)) {
        const float kx = now.x / last.x, ky = now.y / last.y; std::function<void(ImGuiDockNode*)> sc = [&](ImGuiDockNode* n) { if (!n) return; n->Size.x *= kx; n->Size.y *= ky; n->SizeRef.x *= kx; n->SizeRef.y *= ky; sc(n->ChildNodes[0]); sc(n->ChildNodes[1]); };
        sc(root->ChildNodes[0]); sc(root->ChildNodes[1]); } }
    last = now;
    if (ImGuiDockNode* root = ImGui::DockBuilderGetNode(ds)) { bool bad = false; std::function<void(ImGuiDockNode*)> chk = [&](ImGuiDockNode* n) { if (!n) return; if (n->IsLeafNode() && n->Windows.Size && (n->Size.x < 30 || n->Size.y < 30)) bad = true; chk(n->ChildNodes[0]); chk(n->ChildNodes[1]); };
      chk(root); static int fixes = 0; if (bad && fixes < 3) { fixes++; dockReset = true; A.status = "Раскладка была сжата — вернул стандартную"; } } }
  ImGui::DockSpace(ds, ImVec2(x1 - x0, y1 - y0), ImGuiDockNodeFlags_NoWindowMenuButton);
  static const int order[] = {P_GRID, P_MONC, P_MONP, P_CLIP, P_RB0 + 0, P_RB0 + 1, P_RB0 + 2, P_RB0 + 3, P_RB0 + 4, P_RB0 + 5, P_RB0 + 6, P_RB0 + 8, P_RB0 + 9, P_RB0 + 7, P_RB0 + 10, P_MON3, P_MON4};
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); ImGui::PushStyleColor(ImGuiCol_WindowBg, V(PAN));
  // перетаскивание панелей как в Resolume: за курсором — полупрозрачный заголовок, на середине панели — зелёные уголки (станет вкладкой),
  // на границе между панелями — зелёная линия (новый столбец или строка). Своё окно ImGui (крест с мишенями) не показываем: ConfigDockingWithShift.
  static ImGuiID lastDock[48] = {0}; static int dragP = -1; ImGuiContext& gx = *ImGui::GetCurrentContext(); ImGui::GetIO().ConfigDockingWithShift = true;
  for (int p : order) { if (!panelVisible(p)) continue;
    ImGui::SetNextWindowSize(ImVec2(480, 360), ImGuiCond_FirstUseEver);  // место — из раскладки (DockBuilder), не перебиваем
    ImGuiWindowFlags wf = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoFocusOnAppearing;
    if (dragP == p) { wf |= ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoTitleBar; ImGui::SetNextWindowBgAlpha(0); }  // пока тянем — само окно невидимо, виден «призрак»
    const bool vis0 = ImGui::Begin(panelWin(p).c_str(), nullptr, wf);
    ImGuiWindow* w = ImGui::GetCurrentWindow(); if (w->DockIsActive && w->DockId) lastDock[p] = w->DockId;
    const bool floatMove = !w->DockIsActive && gx.MovingWindow && gx.MovingWindow->RootWindowDockTree == w && ImGui::IsMouseDown(0); if (floatMove) dragP = p;
    const bool vis = vis0 && dragP != p; tabRc[p] = w->DockIsActive ? w->DC.DockTabItemRect : ImRect(w->Pos, ImVec2(w->Pos.x + w->Size.x, w->Pos.y + 26)); slotRc[p < 5 ? p : 4] = w->Rect();
    if (focusP == p) { if (w->DockNode && w->DockNode->TabBar) w->DockNode->TabBar->NextSelectedTabId = w->TabId; ImGui::FocusWindow(w); focusP = -1; }  /* и фокус: иначе вкладку назад перещёлкивает окно, в котором был фокус */
    if (vis) { if (p >= P_RB0 && !panelWasVis[p]) { tabRB = p - P_RB0; lastTabRB = tabRB; } const ImVec2 a = ImGui::GetCursorScreenPos(), av = ImGui::GetContentRegionAvail();
      ImGui::PushStyleColor(ImGuiCol_WindowBg, V(0, 0)); drawPanel(p, a, ImVec2(a.x + av.x, a.y + av.y)); ImGui::PopStyleColor(); }
    panelWasVis[p] = vis; ImGui::End(); }
  ImGui::PopStyleColor(); ImGui::PopStyleVar();
  {  // правый щелчок по названию панели (как в Resolume): куда поставить и «Убрать»; вернуть — «Вид»
    static int ctxP = -1; const ImVec2 m = ImGui::GetMousePos();
    if (ImGui::IsMouseClicked(1) && dragP < 0) for (int p : order) if (panelVisible(p) && tabRc[p].GetWidth() > 0 && tabRc[p].Contains(m)) { ctxP = p; ImGui::OpenPopup("##pnlctx"); break; }
    if (MenuSt ms; ctxP >= 0 && ImGui::BeginPopup("##pnlctx")) { mHead(panelName(ctxP)); ImGuiWindow* pw = ImGui::FindWindowByName(panelWin(ctxP).c_str()); ImGuiDockNode* root = ImGui::DockBuilderGetNode(ds);
      if (mMenu("Вкладкой в блок", pw != nullptr)) {  // блоки — по их вкладкам
        std::vector<ImGuiDockNode*> seen; for (int q : order) { if (q == ctxP || !panelVisible(q)) continue; ImGuiWindow* qw = ImGui::FindWindowByName(panelWin(q).c_str()); if (!qw || !qw->DockNode || (pw && qw->DockNode == pw->DockNode)) continue;
          ImGuiDockNode* nd = qw->DockNode; if (std::find(seen.begin(), seen.end(), nd) != seen.end()) continue; seen.push_back(nd);
          std::string lb; for (ImGuiWindow* w2 : nd->Windows) { if (!lb.empty()) lb += " · "; std::string n2 = w2->Name; lb += n2.substr(0, n2.find("###")); } if (lb.size() > 60) lb = lb.substr(0, 57) + "…";
          ImGui::PushID(nd); if (mItem(lb.c_str())) ImGui::DockContextQueueDock(&gx, nullptr, nd, pw, ImGuiDir_None, 0.5f, false); ImGui::PopID(); }
        if (seen.empty()) mItem("других блоков нет", nullptr, false, ""); ImGui::EndMenu(); }
      if (mMenu("К краю окна", pw && root != nullptr)) { const char* nn[] = {"Слева", "Справа", "Сверху", "Снизу"}; const ImGuiDir dd[] = {ImGuiDir_Left, ImGuiDir_Right, ImGuiDir_Up, ImGuiDir_Down};
        for (int k = 0; k < 4; k++) if (mItem(nn[k])) ImGui::DockContextQueueDock(&gx, nullptr, root, pw, dd[k], 0.25f, true); ImGui::EndMenu(); }
      ImGui::Separator(); if (mItem("Убрать")) { gPanelOff[ctxP] = true; saveSettings(); A.status = std::string("Панель «") + panelName(ctxP) + "» убрана — вернуть: «Вид»"; }
      ImGui::EndPopup(); } }
  // подсказку ImGui «Hold SHIFT to enable Docking window» при перетаскивании не показываем: стыкуем сами, как Resolume
  if (dragP >= 0) for (int t = 0; t < 4; t++) { char tn[24]; snprintf(tn, sizeof tn, "##Tooltip_%02d", t); if (ImGuiWindow* tw = ImGui::FindWindowByName(tn)) if (tw->Active) ImGui::SetWindowHiddenAndSkipItemsForCurrentFrame(tw); }
  if (dragP >= 0) { ImGuiWindow* pw = ImGui::FindWindowByName(panelWin(dragP).c_str()); ImGuiDockNode* root = ImGui::DockBuilderGetNode(ds); const ImVec2 m = ImGui::GetMousePos(); ImDrawList* fg = ImGui::GetForegroundDrawList();
    const ImU32 GR = IM_COL32(56, 214, 160, 255); ImGuiDockNode* tNode = nullptr; ImGuiDir tDir = ImGuiDir_None; ImGuiDockNode* bestLeaf = nullptr;
    // граница между двумя половинами разделённого узла — новая полоса перед второй половиной во всю её длину
    std::function<void(ImGuiDockNode*)> walk = [&](ImGuiDockNode* n) { if (!n) return; if (n->IsSplitNode()) { ImGuiDockNode* a = n->ChildNodes[0]; ImGuiDockNode* b = n->ChildNodes[1];
        if (a && b && !tNode) { if (n->SplitAxis == ImGuiAxis_X) { const float bx = (a->Pos.x + a->Size.x + b->Pos.x) * 0.5f; if (std::fabs(m.x - bx) < 8 && m.y >= n->Pos.y && m.y <= n->Pos.y + n->Size.y) { tNode = b; tDir = ImGuiDir_Left; fg->AddRectFilled(ImVec2(bx - 2, b->Pos.y), ImVec2(bx + 2, b->Pos.y + b->Size.y), GR); } }
          else { const float by = (a->Pos.y + a->Size.y + b->Pos.y) * 0.5f; if (std::fabs(m.y - by) < 8 && m.x >= n->Pos.x && m.x <= n->Pos.x + n->Size.x) { tNode = b; tDir = ImGuiDir_Up; fg->AddRectFilled(ImVec2(b->Pos.x, by - 2), ImVec2(b->Pos.x + b->Size.x, by + 2), GR); } } }
        walk(a); walk(b); } else if (!bestLeaf && m.x >= n->Pos.x && m.y >= n->Pos.y && m.x < n->Pos.x + n->Size.x && m.y < n->Pos.y + n->Size.y) bestLeaf = n; };
    walk(root);
    // у края панели (четверть ширины или высоты) — новая полоса рядом с ней, как в Resolume; в середине — вкладка
    if (!tNode && bestLeaf) { const ImVec2 p0 = bestLeaf->Pos, sz = bestLeaf->Size; const float fx = (m.x - p0.x) / std::max(1.f, sz.x), fy = (m.y - p0.y) / std::max(1.f, sz.y);
      const float dl = fx, dr = 1 - fx, du = fy, dd = 1 - fy; const float mn = std::min(std::min(dl, dr), std::min(du, dd));
      if (mn < 0.22f) { tNode = bestLeaf; const ImVec2 q1(p0.x + sz.x, p0.y + sz.y);
        if (mn == dl) { tDir = ImGuiDir_Left; fg->AddRectFilled(ImVec2(p0.x, p0.y), ImVec2(p0.x + 4, q1.y), GR); fg->AddRectFilled(p0, ImVec2(p0.x + sz.x * 0.35f, q1.y), IM_COL32(56, 214, 160, 40)); }
        else if (mn == dr) { tDir = ImGuiDir_Right; fg->AddRectFilled(ImVec2(q1.x - 4, p0.y), q1, GR); fg->AddRectFilled(ImVec2(q1.x - sz.x * 0.35f, p0.y), q1, IM_COL32(56, 214, 160, 40)); }
        else if (mn == du) { tDir = ImGuiDir_Up; fg->AddRectFilled(p0, ImVec2(q1.x, p0.y + 4), GR); fg->AddRectFilled(p0, ImVec2(q1.x, p0.y + sz.y * 0.35f), IM_COL32(56, 214, 160, 40)); }
        else { tDir = ImGuiDir_Down; fg->AddRectFilled(ImVec2(p0.x, q1.y - 4), q1, GR); fg->AddRectFilled(ImVec2(p0.x, q1.y - sz.y * 0.35f), q1, IM_COL32(56, 214, 160, 40)); } } }
    if (!tNode && bestLeaf) { tNode = bestLeaf; const ImVec2 a = bestLeaf->Pos, b(a.x + bestLeaf->Size.x, a.y + bestLeaf->Size.y); const float L = 14;  // зелёные уголки целевой панели
      fg->AddLine(a, ImVec2(a.x + L, a.y), GR, 2); fg->AddLine(a, ImVec2(a.x, a.y + L), GR, 2); fg->AddLine(ImVec2(b.x, a.y), ImVec2(b.x - L, a.y), GR, 2); fg->AddLine(ImVec2(b.x, a.y), ImVec2(b.x, a.y + L), GR, 2);
      fg->AddLine(ImVec2(a.x, b.y), ImVec2(a.x + L, b.y), GR, 2); fg->AddLine(ImVec2(a.x, b.y), ImVec2(a.x, b.y - L), GR, 2); fg->AddLine(b, ImVec2(b.x - L, b.y), GR, 2); fg->AddLine(b, ImVec2(b.x, b.y - L), GR, 2); }
    { const std::string nm = panelName(dragP); const ImVec2 g0(m.x - 110, m.y - 11), g1(m.x + 110, m.y + 11); fg->AddRectFilled(g0, g1, IM_COL32(60, 64, 72, 150), 2);  // «призрак» заголовка
      const ImVec2 ts = ImGui::CalcTextSize(nm.c_str()); fg->AddText(ImVec2(m.x - ts.x / 2, m.y - ts.y / 2), IM_COL32(220, 224, 230, 200), nm.c_str()); }
    if (!ImGui::IsMouseDown(0)) { if (pw) { if (!tNode) tNode = lastDock[dragP] ? ImGui::DockBuilderGetNode(lastDock[dragP]) : nullptr; if (!tNode) { std::function<ImGuiDockNode*(ImGuiDockNode*)> fl = [&](ImGuiDockNode* n) -> ImGuiDockNode* { return !n ? nullptr : n->IsSplitNode() ? fl(n->ChildNodes[0]) : n; }; tNode = fl(root); }
        if (tNode) ImGui::DockContextQueueDock(&gx, nullptr, tNode, pw, tDir, tNode->IsLeafNode() ? 0.5f : 0.35f, tDir != ImGuiDir_None); } dragP = -1; } }
  for (int p : {P_MON3, P_MON4}) { if (!panelVisible(p) || dragP == p) continue;  // открытый монитор, не вставший в раскладку (новый или после сброса), — справа от монитора превью
    ImGuiWindow* nw = ImGui::FindWindowByName(panelWin(p).c_str()); if (!nw || nw->DockIsActive || nw->DockId || (gx.MovingWindow && gx.MovingWindow->RootWindowDockTree == nw)) continue;
    ImGuiWindow* pv = ImGui::FindWindowByName(panelWin(P_MONP).c_str()); if (!pv || !pv->DockNode) pv = ImGui::FindWindowByName(panelWin(P_MONC).c_str());
    if (pv && pv->DockNode) ImGui::DockContextQueueDock(&gx, nullptr, pv->DockNode, nw, ImGuiDir_Right, 0.5f, false); }
  monAdd = -1;
  // режим ярлыков (как Resolume): весь интерфейс затянут цветом режима, кроме панели «Ярлыки»
  if (learnMode) { const uint32_t lc = learnColor(); const ImU32 tint = (ImU32(lc >> 16 & 255)) | (ImU32(lc >> 8 & 255) << 8) | (ImU32(lc & 255) << 16) | (ImU32(70) << 24); ImDrawList* fg = ImGui::GetForegroundDrawList();
    ImRect sp(0, 0, 0, 0); if (ImGuiWindow* w = ImGui::FindWindowByName(panelWin(P_RB0 + 10).c_str())) if (w->Active || w->WasActive) sp = w->Rect();
    const ImVec2 A0(o.x, top), A1(o.x + W, bot); if (sp.GetWidth() <= 0) fg->AddRectFilled(A0, A1, tint);
    else { fg->AddRectFilled(A0, ImVec2(A1.x, sp.Min.y), tint); fg->AddRectFilled(ImVec2(A0.x, sp.Max.y), A1, tint); fg->AddRectFilled(ImVec2(A0.x, sp.Min.y), ImVec2(sp.Min.x, sp.Max.y), tint); fg->AddRectFilled(ImVec2(sp.Max.x, sp.Min.y), ImVec2(A1.x, sp.Max.y), tint); } }
  footer(ImVec2(o.x, bot), W);
  menuBar(ImVec2(o.x, o.y + 29), W);  // последним — выпадающие меню поверх всего
  ImGui::End();
}

}  // namespace ui

namespace ui {
void applyLayout(const char* name, Layout ly, std::initializer_list<int> off, int mons) {
  for (bool& b : gPanelOff) b = false; for (int p : off) gPanelOff[p] = true; gMonOn[2] = mons > 2; gMonOn[3] = mons > 3;
  if (mons > 2) { const int n = (int)A.layers.size(); gMonSrc[2] = n >= 1 ? n - 1 : -1; gMonSrc[3] = n >= 2 ? n - 2 : -1; }
  LY = ly; dockReset = true; lastTabRB = -1; gLayoutName = name; saveSettings(); A.status = std::string("Раскладка: ") + name; }
/** Новое шоу: весь интерфейс — как при первом запуске (раскладка «Стандартная», все панели, «Вид», мониторы, вкладки,
 *  свёрнутые разделы, прокрутка, миниатюры «Файлов», превью файла). Настройки программы, звук, OSC/MIDI/DMX, таймкод и выход не трогаем. */
void resetUi() {
  VW = ViewOpts(); viewTcl = false; gFilesNoThumbs = false;
  { const int ms[4] = {-1, -2, -1, -2}; for (int k = 0; k < 4; k++) { gMonSrc[k] = ms[k]; gMonChk[k] = k != 0; gMonTw[k] = true; } }  // монитор композиции — чёрный кадр на сером, остальные — шахматка
  mSel.clear(); tabLB = tabRT = tabRB = 0; colSel = 0; colPropOpen = false; gridH = -1; gridSX = gridSY = 0; gridScrollReset = 1;
  metro = false; prefsOpen = false; prefsTab = 0; focusP = -1; monAdd = -1; gPvFileOn = false; gPvFile = Clip();
  for (ImGuiWindow* w : GImGui->Windows) { w->StateStorage.Clear(); w->Scroll = ImVec2(0, 0); w->ScrollTarget = ImVec2(FLT_MAX, FLT_MAX); }  // разделы свёрнуты/раскрыты как по умолчанию, прокрутка в начало
  applyLayout("Стандартная", Layout(), {P_RB0 + 5, P_RB0 + 6, P_RB0 + 7, P_RB0 + 8, P_RB0 + 9}, 2); }
void layoutMenu() {
  mHead("Готовые");
  auto it = [](const char* n, Layout ly, std::initializer_list<int> off, int mons) { if (mItem(n, nullptr, gLayoutName == n)) applyLayout(n, ly, off, mons); };
  it("Стандартная", Layout(), {P_RB0 + 5, P_RB0 + 6, P_RB0 + 7, P_RB0 + 8, P_RB0 + 9}, 2);  // Композиции, Слайсы, Запись, SMPTE, Заметки — по умолчанию убраны, достаются из «Вид»
  it("Большие мониторы", Layout{0.62f, 0.42f, 0.5351f, 0.5f}, {P_RB0 + 5, P_RB0 + 6, P_RB0 + 7, P_RB0 + 8, P_RB0 + 9}, 2);
  it("Большая сетка", Layout{0.74f, 0.74f, 0.55f, 0.5f}, {P_RB0 + 5, P_RB0 + 6, P_RB0 + 7, P_RB0 + 8, P_RB0 + 9}, 2);
  it("4 монитора", Layout{0.75f, 0.5f, 0.5351f, 0.5f}, {P_RB0 + 5, P_RB0 + 6, P_RB0 + 7, P_RB0 + 8, P_RB0 + 9}, 4);
  it("Минимальная", Layout{0.68f, 0.66f, 0.5f, 1.f}, {P_MONP, P_RB0 + 4, P_RB0 + 5, P_RB0 + 6, P_RB0 + 7, P_RB0 + 8, P_RB0 + 9}, 2);
  it("Сетка и свойства", Layout{0.7f, 1.f, 0.6f, 0.5f}, {P_MONC, P_MONP, P_RB0 + 5, P_RB0 + 6, P_RB0 + 7, P_RB0 + 8, P_RB0 + 9}, 2);
  ImGui::Separator(); mHead("Свои");
  { WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((layoutDir() + L"*.ini").c_str(), &fd); int n = 0;
    if (h != INVALID_HANDLE_VALUE) { do { std::wstring fn = fd.cFileName; const std::string nm = u8(fn.substr(0, fn.size() - 4)); n++;
        if (mItem(nm.c_str(), nullptr, gLayoutName == nm)) { std::string all; if (FILE* f = _wfopen((layoutDir() + fn).c_str(), L"rb")) { char bf[4096]; size_t k; while ((k = fread(bf, 1, sizeof bf, f)) > 0) all.append(bf, k); fclose(f); }
          const size_t e = all.find('\n'); if (all.rfind(";ms2|", 0) == 0 && e != std::string::npos) { float v[4]; char off[40] = {};  // первая строка: размеры областей и убранные панели
            if (sscanf(all.c_str() + 5, "%f %f %f %f %39s", &v[0], &v[1], &v[2], &v[3], off) >= 4) { LY = Layout{v[0], v[1], v[2], v[3]}; for (int k = 0; k < 32; k++) gPanelOff[k] = off[k] == '1'; } }
          gPendingIni = all; gLayoutName = nm; saveSettings(); A.status = "Раскладка: " + nm; } } while (FindNextFileW(h, &fd)); FindClose(h); }
    if (!n) mItem("пока нет — «Сохранить текущую…»", nullptr, false, ""); }
  ImGui::Separator(); static char nb[64] = "";
  if (mMenu("Сохранить текущую…")) { ImGui::SetNextItemWidth(200); if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(); const bool ent = ImGui::InputTextWithHint("##lyn", "имя раскладки", nb, sizeof nb, ImGuiInputTextFlags_EnterReturnsTrue);
    if ((ent || ImGui::Button("Сохранить")) && nb[0]) { std::string nm = nb; for (char& c : nm) if (strchr("\\/:*?\"<>|", c)) c = '_';
      size_t sz = 0; const char* ini = ImGui::SaveIniSettingsToMemory(&sz); char hd[160]; std::string off; for (bool b : gPanelOff) off += b ? '1' : '0';
      snprintf(hd, sizeof hd, ";ms2|%.4f %.4f %.4f %.4f %s\n", LY.colL, LY.topL, LY.topR, LY.monL, off.c_str());
      if (FILE* f = _wfopen((layoutDir() + wd(nm) + L".ini").c_str(), L"wb")) { fputs(hd, f); fwrite(ini, 1, sz, f); fclose(f); } gLayoutName = nm; nb[0] = 0; A.status = "Раскладка сохранена: " + nm; ImGui::CloseCurrentPopup(); }
    ImGui::EndMenu(); }
}
}  // namespace ui
