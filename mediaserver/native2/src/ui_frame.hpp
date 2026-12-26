// Медиасервер 2 — окно как у программы 1.0.x: заголовок, меню, панели (как #dock), сетка клипов, панель транспорта, мониторы, строка состояния.
// Все размеры — из замеров страницы 1.0.x (Chrome, 1600×900). Подключается в main.cpp после всех данных программы.
#pragma once

namespace ui {
using namespace sk;

// ───────── раскладка панелей (как #dock программы: колонки и стопки со вкладками, разделители 6 px) ─────────
struct Layout { float colL = 0.6669f, topL = 0.6303f, topR = 0.5351f, monL = 0.5f; };
inline Layout LY;
inline int tabLB = 0, tabRT = 0, tabRB = 0;  // выбранные вкладки стопок
inline float gridH = -1;                     // высота области сетки (как .top программы; −1 — по месту)

/** Разделитель: тянуть мышью — меняет долю. */
inline void splitter(const char* id, ImVec2 a, ImVec2 sz, bool vert, float& ratio, float total) {
  ImGui::SetCursorScreenPos(a); ImGui::InvisibleButton(id, sz);
  if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(vert ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_ResizeNS);
  if (ImGui::IsItemActive() && total > 1) ratio = std::max(0.15f, std::min(0.85f, ratio + (vert ? ImGui::GetIO().MouseDelta.x : ImGui::GetIO().MouseDelta.y) / total));
}
/** Тело панели — дочернее окно без фона по прямоугольнику. */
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
  if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0) v = std::max(0.f, std::min(vmax, v + ImGui::GetIO().MouseWheel * vmax * 0.02f));
  if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) v = vmax == 1.f ? 1.f : 1.f;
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
  if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0) v = std::max(0.f, std::min(1.f, v + ImGui::GetIO().MouseWheel * 0.02f));
  if (ImGui::IsItemDeactivated() && !ImGui::IsMouseDragPastThreshold(0, 2)) clicked = true;
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s: %.0f %%", lab[0] == 'M' ? "Мастер слоя" : lab[0] == 'A' ? "Громкость слоя (щелчок — выкл/вкл звук)" : "Видео: прозрачность (щелчок — выкл/вкл видео)", v * 100);
  ImGui::PopID();
  const float y = a.y + (1 - v) * 68; const ImVec2 p(a.x, y), q(a.x + 26, y + 20);
  DL()->AddRectFilled(p, q, C(dim ? 0x30343c : chip), 3); text(p, q, lab, F.f10b, C(dim ? 0x6b7280 : chipFg));
  return clicked;
}

// ───────── сетка клипов ─────────
constexpr float GX = 6, ROWC = 52, ROWL = 88, GAP = 4, COL0 = 260, COL1 = 124, CW = 112, CH = 88;
inline float colX(int c) { return GX + COL0 + GAP + COL1 + GAP + c * (CW + GAP); }
inline void blendMenu(int& v, bool clip) {
  if (ImGui::BeginPopup("blend")) { const int n = clip ? 7 : 6; for (int i = 0; i < n; i++) if (ImGui::MenuItem(clip ? kBlendClip[i] : kBlend[i], nullptr, v == i)) v = i; ImGui::EndPopup(); }
}
inline ImU32 C_(uint32_t c) { return C(c); }
/** Миниатюра клипа в прямоугольнике (видео — кадр, генератор — его цвет и имя, NDI — значок). */
inline void clipThumb(Clip& K, ImVec2 a, ImVec2 b) {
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
  Clip& K = L.cells[c];
  if (ImGui::BeginDragDropTarget()) {
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("MEDIA")) { K = Clip(); K.media = *(const int*)p->Data; A.selL = li; A.selC = c; }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("CAM")) { K = Clip(); K.cam = (const char*)p->Data; A.selL = li; A.selC = c; }
    if (ImGui::AcceptDragDropPayload("RTR")) { K = Clip(); K.rtr = 0; K.rtL = li > 0 ? li - 1 : std::min(1, (int)A.layers.size() - 1); A.selL = li; A.selC = c; }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("NDI")) { K = Clip(); K.ndi = (const char*)p->Data; A.selL = li; A.selC = c; }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("CGEN")) { cgenDrop(li, c, *(const int*)p->Data); }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("GENP")) { const int* d = (const int*)p->Data; genDrop(li, c, d[0], d[1]); }
    if (!K.empty()) if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("FX")) { const FxDrag* d = (const FxDrag*)p->Data; addFx(K.fx, d->def, d->preset); A.selL = li; A.selC = c; }
    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("CELL")) { const int* s = (const int*)p->Data; if (s[0] != li || s[1] != c) { Clip t = A.layers[s[0]].cells[s[1]]; if (ImGui::GetIO().KeyCtrl) K = t; else { A.layers[s[0]].cells[s[1]] = K; K = t; } A.selL = li; A.selC = c; } }
    ImGui::EndDragDropTarget(); }
}
/** Ячейка (.slot 112×88: картинка 110×66, подпись 20 px; играет — рамка 2 px и подпись красные). */
inline void slot(Layer& L, int li, int c, ImVec2 a) {
  Clip& K = L.cells[c]; const bool has = !K.empty(), on = L.active == c, sel = A.selL == li && A.selC == c;
  const ImVec2 b(a.x + CW, a.y + CH); const float bw = on ? 2.f : 1.f;
  DL()->AddRectFilled(a, b, C(SLOT), 6);
  const ImVec2 ta(a.x + bw, a.y + bw), tb(b.x - bw, a.y + bw + (on ? 64 : 66)), na(a.x + bw, tb.y), nb(b.x - bw, b.y - bw);
  ImGui::SetCursorScreenPos(ta); ImGui::PushID(c);
  ImGui::InvisibleButton("th", ImVec2(tb.x - ta.x, tb.y - ta.y)); const bool hovT = ImGui::IsItemHovered();
  if (ImGui::IsItemClicked(0) && has) { if (ImGui::GetIO().KeyCtrl) { A.selL = li; A.selC = c; } else A.trigger(li, c); }
  if (has && ImGui::BeginDragDropSource()) { int s2[2] = {li, c}; ImGui::SetDragDropPayload("CELL", s2, sizeof s2); ImGui::TextUnformatted(clipName(K).c_str()); ImGui::TextDisabled("Ctrl — копия"); ImGui::EndDragDropSource(); }
  cellDrops(L, li, c);
  if (has && ImGui::BeginPopupContextItem("cm")) { if (ImGui::MenuItem("Выбрать")) { A.selL = li; A.selC = c; } if (!K.fx.empty() && ImGui::MenuItem("Убрать эффекты")) K.fx.clear(); if (ImGui::MenuItem("Удалить клип")) { if (on) A.stopLayer(li); K = Clip(); } ImGui::EndPopup(); }
  ImGui::SetCursorScreenPos(na); ImGui::InvisibleButton("nm", ImVec2(nb.x - na.x, nb.y - na.y)); const bool hovN = ImGui::IsItemHovered();
  if (ImGui::IsItemClicked(0) && has) { A.selL = li; A.selC = c; }
  cellDrops(L, li, c);
  ImGui::PopID();
  DL()->AddRectFilled(ta, tb, C(has ? SLOTF : SLOT));
  if (has) clipThumb(K, ta, tb);
  DL()->AddRectFilled(na, nb, C(on ? LIVE : SLOTNM), 0); DL()->AddLine(na, ImVec2(nb.x, na.y), C(LINE));
  if (has) text(na, nb, clipName(K).c_str(), F.f11, C(on ? 0xffffff : INK), 0, 6, 6);
  if (!K.fx.empty()) { const ImVec2 p(tb.x - 16, ta.y + 3); text(p, ImVec2(p.x + 13, p.y + 14), "ƒ", F.f12b, C(0xb9a2ff)); }
  if (on) { const double ps = A.posOf(L.curId); if (ps >= 0) DL()->AddRectFilled(ImVec2(ta.x, tb.y - 3), ImVec2(ta.x + float((tb.x - ta.x) * ps), tb.y), C(ACC)); }
  const uint32_t bd = on ? LIVE : sel ? ACC : (hovT || hovN) && has ? HOVB : LINE;
  DL()->AddRect(ImVec2(a.x + bw / 2, a.y + bw / 2), ImVec2(b.x - bw / 2, b.y - bw / 2), C(bd), 6, 0, bw);
  if (has && hovT) { if (auto m = K.media >= 0 ? A.byId(K.media) : nullptr) ImGui::SetTooltip("%s\n%s · %dx%d · %.2f к/с · %s", m->name.c_str(), m->codec.c_str(), m->w, m->h, m->fps, fmtTime(m->dur).c_str()); }
}
/** Шапка слоя (.lh2 260×88): ✕ 44×63, B и S 62×34, наложение 126×26, фейдеры M/A/V, имя 173×22. */
inline void layerHead(Layer& L, int li, ImVec2 a) {
  ImGui::PushID(li); const bool sel = A.selL == li;
  DL()->AddRectFilled(a, ImVec2(a.x + COL0, a.y + ROWL), C(PAN));
  if (button("lx", a, ImVec2(44, 63), "✕", bs(F.f18))) A.stopLayer(li);
  BtnStyle b13 = bs(F.f13b);
  if (button("byp", ImVec2(a.x + 47, a.y), ImVec2(62, 34), "B", b13, L.bypass)) L.bypass = !L.bypass;
  if (button("solo", ImVec2(a.x + 112, a.y), ImVec2(62, 34), "S", b13, L.solo)) L.solo = !L.solo;
  if (selectBox("bl", ImVec2(a.x + 47, a.y + 37), ImVec2(126, 26), kBlend[std::max(0, std::min(5, L.blend))], F.f12)) ImGui::OpenPopup("blend");
  blendMenu(L.blend, false);
  vfader("m", ImVec2(a.x + 176, a.y), L.mst, "M", CHIPM, 0xcfd5de);
  float lv = 0; { float lvs[64] = {0}; (void)lvs; }
  if (vfader("a", ImVec2(a.x + 205, a.y), L.vol, "A", CHIPA, 0xffffff, true, lv, lv, L.mute)) L.mute = !L.mute;
  if (vfader("v", ImVec2(a.x + 234, a.y), L.op, "V", CHIPV, 0xffffff, false, 0, 0, L.bypass)) L.bypass = !L.bypass;
  const ImVec2 n0(a.x, a.y + 66), n1(a.x + 173, a.y + 88);
  ImGui::SetCursorScreenPos(n0); ImGui::InvisibleButton("ln", ImVec2(173 - 24, 22));
  if (ImGui::IsItemClicked(0)) { A.selL = li; A.selC = -1; tabRB = 1; }
  DL()->AddRectFilled(n0, n1, C(sel ? SELG : PAN2), 4);
  text(n0, n1, L.name.c_str(), F.f12b, C(sel ? 0x04130c : INK), 0, 8, 26);
  button("lcmp", ImVec2(a.x + 151, a.y + 68), ImVec2(20, 18), "−", [] { BtnStyle s; s.f = F.f14b; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = INK; s.r = 3; return s; }());
  DL()->AddRectFilled(ImVec2(a.x + 151, a.y + 68), ImVec2(a.x + 171, a.y + 86), IM_COL32(0, 0, 0, 64), 3);
  ImGui::PopID();
}
/** Столбец превью и транспорта слоя (.lv 124×88): сейчас в эфире, переход, кнопки, позиция. */
inline void layerLive(Layer& L, int li, ImVec2 a) {
  ImGui::PushID(1000 + li);
  const ImVec2 b(a.x + COL1, a.y + ROWL); DL()->AddRectFilled(a, b, C(PAN), 6); DL()->AddRect(ImVec2(a.x + .5f, a.y + .5f), ImVec2(b.x - .5f, b.y - .5f), C(LINE), 6);
  const ImVec2 la(a.x + 3, a.y + 3), lb(a.x + 121, a.y + 42); DL()->AddRectFilled(la, lb, C(0x000000), 4);
  if (L.active >= 0) { DL()->PushClipRect(la, lb, true); if (auto t = liveSrv(L)) DL()->AddImage((ImTextureID)(intptr_t)t, la, lb); else clipThumb(L.cells[L.active], la, lb); DL()->PopClipRect(); }
  DL()->AddRect(la, lb, C(LINE), 4);
  BtnStyle tq; tq.f = F.f95b; tq.r = 5; tq.onBg = FX;
  if (button("tr", ImVec2(a.x + 3, a.y + 44), ImVec2(47, 17), L.trans == 1 ? "Плавно" : "Резко", tq, L.trans == 1)) L.trans = L.trans == 1 ? 0 : 1;
  { const ImVec2 p(a.x + 54, a.y + 44), q(p.x + 44, p.y + 17); DL()->AddRectFilled(p, q, C(PAN2), 5); DL()->AddRect(p, q, C(LINE), 5);
    ImGui::SetCursorScreenPos(p); ImGui::InvisibleButton("td", ImVec2(44, 17));
    if (ImGui::IsItemActive()) L.tdur = std::max(0.f, std::min(10.f, L.tdur + ImGui::GetIO().MouseDelta.x * 0.01f));
    if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0) L.tdur = std::max(0.f, std::min(10.f, L.tdur + ImGui::GetIO().MouseWheel * 0.1f));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Длительность перехода, с (тянуть или колесо)");
    char t[16]; snprintf(t, sizeof t, "%.1f", L.tdur); text(p, q, t, F.mono11, C(MUTE), 2, 0, 5);
    text(ImVec2(q.x, p.y), ImVec2(q.x + 23, q.y), "с", F.f11, C(MUTE), 0, 4); }
  BtnStyle t10 = bs(F.f10); const char* lab[5] = {"⏮", "◀", "❚❚", "▶", "⏭"};
  Clip* cur = L.active >= 0 ? &L.cells[L.active] : nullptr;
  for (int k = 0; k < 5; k++) { const bool on = cur && ((k == 1 && cur->dir < 0) || (k == 2 && cur->dir == 0) || (k == 3 && cur->dir > 0));
    char id[8]; snprintf(id, sizeof id, "t%d", k);
    if (button(id, ImVec2(a.x + 3 + k * 24, a.y + 63), ImVec2(22, 16), lab[k], t10, on) && cur) {
      if (k == 0) L.needPos = true; else if (k == 1) cur->dir = -1; else if (k == 2) cur->dir = 0; else if (k == 3) cur->dir = 1;
      else { for (int c = L.active + 1; c < COLS; c++) if (!L.cells[c].empty()) { A.trigger(li, c); break; } } } }
  const ImVec2 pa(a.x + 3, a.y + 81), pb(a.x + 121, a.y + 85); DL()->AddRectFilled(pa, pb, C(0x0d0f12), 3);
  if (L.active >= 0) { const double ps = A.posOf(L.curId); if (ps >= 0) DL()->AddRectFilled(pa, ImVec2(pa.x + float(118 * ps), pb.y), C(ACC), 3); }
  ImGui::PopID();
}
void toolBar(ImVec2 a, ImVec2 b);
inline void gridPanel(ImVec2 a, ImVec2 b) {
  const float toolH = 44, splitH = 8;
  const float areaH = (gridH > 0 ? std::min(gridH, b.y - a.y - toolH - splitH) : b.y - a.y - toolH - splitH);
  const ImVec2 ga(a.x, a.y), gb(b.x, a.y + areaH);
  const int nl = (int)A.layers.size();
  const float contentW = colX(COLS) + 28 + GX, contentH = GX + ROWC + GAP + nl * (ROWL + GAP) + 18 + GX;
  ImGui::SetCursorScreenPos(ga); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10);
  ImGui::BeginChild("grid", ImVec2(gb.x - ga.x, gb.y - ga.y), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoBackground);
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
    if (button("clrall", ImVec2(c0.x + 64, y + 12), ImVec2(26, 28), "✕", bs(F.f13))) for (int i = 0; i < nl; i++) A.stopLayer(i);
    if (button("bo", ImVec2(c0.x + 95, y + 12), ImVec2(24, 28), "B", bs(F.f13), A.blackout)) A.blackout = !A.blackout;
    hfader("cm", ImVec2(c0.x + 123, y + 14), A.cmp.master, 1.f, "M", CHIPM, 0xcfd5de);
    hfader("cs", ImVec2(c0.x + 191, y + 14), A.cmp.speed, 4.f, "S", CHIPV, 0xffffff);
    const ImVec2 c1(fx + GX + COL0 + GAP, y); DL()->AddRectFilled(c1, ImVec2(c1.x + COL1, y + ROWC), C(PAN2), 5);
    BtnStyle b11 = bs(F.f11);
    if (button("prev", ImVec2(c1.x + 12, y + 3), ImVec2(24, 22), "⏮", b11)) { int c = A.curCol < 0 ? 0 : (A.curCol + COLS - 1) % COLS; A.triggerColumn(c); }
    if (button("next", ImVec2(c1.x + 38, y + 3), ImVec2(24, 22), "⏭", b11)) { int c = A.curCol < 0 ? 0 : (A.curCol + 1) % COLS; A.triggerColumn(c); }
    if (button("addl", ImVec2(c1.x + 64, y + 3), ImVec2(48, 22), "+ слой", b11)) A.addLayer();
    auto alld = [&](int d) { for (auto& L : A.layers) if (L.active >= 0) L.cells[L.active].dir = d; };
    if (button("cb", ImVec2(c1.x + 20, y + 27), ImVec2(24, 22), "◀", b11)) alld(-1);
    if (button("cp", ImVec2(c1.x + 46, y + 27), ImVec2(32, 22), "❚❚", b11)) alld(0);
    if (button("cf", ImVec2(c1.x + 80, y + 27), ImVec2(24, 22), "▶", b11)) alld(1);
    for (int li = 0; li < nl; li++) { const float ry = y + ROWC + GAP + li * (ROWL + GAP);
      layerHead(A.layers[li], li, ImVec2(fx + GX, ry)); layerLive(A.layers[li], li, ImVec2(fx + GX + COL0 + GAP, ry)); }
  }
  // 2) колонки и ячейки (под липкими столбцами)
  dl->ChannelsSetCurrent(0);
  { const float y = o.y + GX; const float clipL = fx + GX + COL0 + GAP + COL1 + GAP;
    DL()->PushClipRect(ImVec2(clipL, ga.y), ImVec2(gb.x, gb.y), true);
    for (int c = 0; c < COLS; c++) { const ImVec2 p(o.x + colX(c), y);
      BtnStyle ch = bs(F.f13m, PAN2, MUTE); ch.onBg = LIVE; char nm[32], id[16]; snprintf(nm, sizeof nm, "Колонка %d", c + 1); snprintf(id, sizeof id, "col%d", c);
      if (p.x + CW > clipL) { if (button(id, p, ImVec2(CW, 30), nm, ch, A.curCol == c)) A.triggerColumn(c);
        BtnStyle cp = bs(F.f10, PAN, MUTE); snprintf(id, sizeof id, "colp%d", c); button(id, ImVec2(p.x, p.y + 32), ImVec2(CW, 20), "⚙ свойства", cp); } }
    if (button("addc", ImVec2(o.x + colX(COLS), y), ImVec2(28, ROWC), "+", bs(F.f18, PAN2, MUTE))) {}
    for (int li = 0; li < nl; li++) { const float ry = y + ROWC + GAP + li * (ROWL + GAP);
      for (int c = 0; c < COLS; c++) { const float x = o.x + colX(c); if (x + CW < clipL || x > gb.x) continue; ImGui::PushID(li * 100 + c + 50000); slot(A.layers[li], li, c, ImVec2(x, ry)); ImGui::PopID(); } }
    // деки (.decks: «Дека 1» и «+»)
    const float dy = y + ROWC + GAP + nl * (ROWL + GAP); const float dx = std::max(o.x + colX(0), clipL);
    BtnStyle dk; dk.f = F.f11b; dk.r = 3; dk.onBg = DECK; dk.onFg = 0x0b1a14; button("deck1", ImVec2(dx, dy), ImVec2(88, 18), "Дека 1", dk, true);
    BtnStyle da; da.f = F.f11; da.bg = SLOTF; da.bd = 0xFFFFFFFF; da.fg = MUTE; da.r = 3; button("deckadd", ImVec2(dx + 91, dy), ImVec2(20, 18), "+", da);
    DL()->PopClipRect();
  }
  dl->ChannelsMerge();
  ImGui::SetCursorScreenPos(org); ImGui::Dummy(ImVec2(contentW, contentH));
  (void)sy;
  ImGui::EndChild(); ImGui::PopStyleVar(2);
  // ручка высоты сетки (.vsplit) и панель транспорта (.tool 44 px)
  { const ImVec2 s0(a.x, gb.y), s1(b.x, gb.y + splitH); ImGui::SetCursorScreenPos(s0); ImGui::InvisibleButton("vsplit", ImVec2(s1.x - s0.x, splitH));
    if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
    if (ImGui::IsItemActive()) gridH = std::max(120.f, areaH + ImGui::GetIO().MouseDelta.y);
    const float cx = (a.x + b.x) / 2; DL()->AddRectFilled(ImVec2(cx - 42, s0.y + 2), ImVec2(cx + 42, s0.y + 5), C(0x3a404a), 2); }
  toolBar(ImVec2(a.x, b.y - toolH), ImVec2(b.x, b.y));
}

// ───────── панель транспорта (.tool) ─────────
inline bool metro = false; inline int tcSrc = 0, tcFps = 1; inline bool tcRun = false; inline double tcBase = 0, tcT0 = 0;
void toolBar(ImVec2 a, ImVec2 b) {
  DL()->AddRectFilled(a, b, C(PAN)); const float y = a.y + 8; float x = a.x + 6;
  { bool h = false; BtnStyle s = bs(F.f12); if (button("metro", ImVec2(x, y), ImVec2(98, 28), "", s, metro, &h)) metro = !metro;
    DL()->AddTriangleFilled(ImVec2(x + 17, y + 6), ImVec2(x + 12, y + 21), ImVec2(x + 22, y + 21), 0); DL()->AddTriangle(ImVec2(x + 17.5f, y + 6.5f), ImVec2(x + 12.5f, y + 21), ImVec2(x + 22.5f, y + 21), C(metro ? 0xffffff : INK), 1.4f);
    DL()->AddLine(ImVec2(x + 17.5f, y + 18), ImVec2(x + 22, y + 9), C(metro ? 0xffffff : INK), 1.4f);
    text(ImVec2(x + 30, y), ImVec2(x + 98, y + 28), "Метроном", F.f12, C(metro ? 0xffffff : INK), 0); }
  x += 102; BtnStyle s13 = bs(F.f13);
  if (button("play", ImVec2(x, y), ImVec2(32, 28), "▶", s13)) for (auto& L : A.layers) if (L.active >= 0) L.cells[L.active].dir = 1;
  x += 36; if (button("pause", ImVec2(x, y), ImVec2(36, 28), "❚❚", s13)) for (auto& L : A.layers) if (L.active >= 0) L.cells[L.active].dir = 0;
  x += 40; if (button("stop", ImVec2(x, y), ImVec2(32, 28), "■", s13)) for (int i = 0; i < (int)A.layers.size(); i++) A.stopLayer(i);
  x += 36; BtnStyle u = bs(F.f15, PAN2, 0x5d6470); button("undo", ImVec2(x, y - 2), ImVec2(31, 31), "↶", u); button("redo", ImVec2(x + 33, y - 2), ImVec2(31, 31), "↷", u);
  x += 77;
  { static const char* src[] = {"Внутр. TC", "LTC (звук)", "MIDI (MTC)"}; if (selectBox("tcs", ImVec2(x, y), ImVec2(120, 28), src[tcSrc], F.f13)) ImGui::OpenPopup("tcsrc");
    if (ImGui::BeginPopup("tcsrc")) { for (int i = 0; i < 3; i++) if (ImGui::MenuItem(src[i], nullptr, tcSrc == i)) tcSrc = i; ImGui::EndPopup(); } }
  DL()->AddCircleFilled(ImVec2(x + 132, y + 14), 4, C(tcRun ? 0x2fd67a : 0x444444));
  { static const char* fp[] = {"24", "25", "30"}; if (selectBox("tcf", ImVec2(x + 144, y), ImVec2(51, 28), fp[tcFps], F.f13)) ImGui::OpenPopup("tcfps");
    if (ImGui::BeginPopup("tcfps")) { for (int i = 0; i < 3; i++) if (ImGui::MenuItem(fp[i], nullptr, tcFps == i)) tcFps = i; ImGui::EndPopup(); } }
  { const ImVec2 p(x + 199, y), q(p.x + 120, p.y + 27); DL()->AddRectFilled(p, q, C(0x000000), 5);
    const double fps = tcFps == 0 ? 24 : tcFps == 1 ? 25 : 30; double t = tcBase + (tcRun ? ImGui::GetTime() - tcT0 : 0); if (t < 0) t = 0;
    const int fr = int(std::fmod(t, 1.0) * fps), ss = int(t) % 60, mm = int(t / 60) % 60, hh = int(t / 3600);
    char tc[32]; snprintf(tc, sizeof tc, "%02d:%02d:%02d:%02d", hh, mm, ss, fr); text(p, q, tc, F.mono15, C(0xffd28a), 1); }
  if (button("tcp", ImVec2(x + 324, y), ImVec2(30, 28), "▶", s13, tcRun)) { if (!tcRun) { tcRun = true; tcT0 = ImGui::GetTime(); } }
  if (button("tcpa", ImVec2(x + 358, y), ImVec2(40, 28), "❚❚", s13)) { if (tcRun) { tcBase += ImGui::GetTime() - tcT0; tcRun = false; } }
  if (button("tcz", ImVec2(x + 401, y), ImVec2(29, 28), "⟲", s13)) { tcBase = 0; tcT0 = ImGui::GetTime(); }
  const float bx = b.x - 6 - 140; BtnStyle ob = bs(F.f13b, ACC, 0xffffff); ob.bd = ACC; ob.onBg = LIVE;
  if (button("out", ImVec2(bx, y), ImVec2(140, 28), "Выход на экран (F)", ob, !OUTS.wins.empty())) toggleOutput();
  if (button("bo2", ImVec2(bx - 117, y), ImVec2(113, 28), "Затемнение (B)", s13, A.blackout)) A.blackout = !A.blackout;
}

// ───────── мониторы ─────────
inline void monitor(ImVec2 a, ImVec2 b, bool comp) {
  const ImVec2 ca(a.x + 6, a.y + 6), cb(b.x - 6, b.y - 6 - 26);
  DL()->AddRectFilled(ca, cb, C(0x000000), 4);
  ID3D11ShaderResourceView* src = nullptr; int W = A.cmp.W, H = A.cmp.H;
  Clip* sc = A.selL >= 0 && A.selL < (int)A.layers.size() && A.selC >= 0 ? &A.layers[A.selL].cells[A.selC] : nullptr;
  if (comp) src = A.comp.outSrv();
  else src = previewSrv(W, H);
  if (src) { const float k = std::min((cb.x - ca.x - 2) / W, (cb.y - ca.y - 2) / H); const ImVec2 sz(W * k, H * k), p((ca.x + cb.x - sz.x) / 2, (ca.y + cb.y - sz.y) / 2);
    DL()->AddImage((ImTextureID)(intptr_t)src, p, ImVec2(p.x + sz.x, p.y + sz.y)); }
  else if (!comp && sc && !sc->empty()) { DL()->PushClipRect(ca, cb, true); clipThumb(*sc, ca, cb); DL()->PopClipRect(); }
  DL()->AddRect(ca, cb, C(LINE), 4);
  const ImVec2 pa(a.x + 6, cb.y + 4), pb(b.x - 6, cb.y + 26);
  char cap[160];
  if (comp) { snprintf(cap, sizeof cap, "Композиция · %d×%d", A.cmp.W, A.cmp.H); text(pa, pb, cap, F.f12, C(MUTE), 0);
    const bool live = std::any_of(A.layers.begin(), A.layers.end(), [](const Layer& L) { return L.active >= 0; });
    if (live) text(ImVec2(pb.x - 81, pa.y), ImVec2(pb.x - 30, pb.y), "● эфир", F.f12, C(LIVE), 2); }
  else { if (sc && !sc->empty()) snprintf(cap, sizeof cap, "%s · %s, колонка %d", clipName(*sc).c_str(), A.layers[A.selL].name.c_str(), A.selC + 1); else snprintf(cap, sizeof cap, "Нет клипа");
    text(pa, ImVec2(pb.x - 80, pb.y), cap, F.f12, C(MUTE), 0); text(ImVec2(pb.x - 80, pa.y), ImVec2(pb.x - 30, pb.y), "превью", F.f12, C(MUTE), 2); }
  BtnStyle g; g.f = F.f13; g.bg = 0xFFFFFFFF; g.bd = 0xFFFFFFFF; g.fg = MUTE; button(comp ? "mgc" : "mgp", ImVec2(pb.x - 26, pa.y), ImVec2(26, 22), "⚙", g);
}

// ───────── заголовок, меню, строка состояния ─────────
inline void titleBar(ImVec2 a, float w) {
  const ImVec2 b(a.x + w, a.y + 29); DL()->AddRectFilled(a, b, C(TITLE));
  DL()->AddCircleFilled(ImVec2(a.x + 14.5f, a.y + 14.5f), 7, C(LIVE, .25f)); DL()->AddCircleFilled(ImVec2(a.x + 14.5f, a.y + 14.5f), 4.5f, C(LIVE));
  std::string nm = A.compPath.empty() ? "Без названия" : u8(A.compPath.substr(A.compPath.find_last_of(L"\\/") + 1));
  { const size_t d = nm.rfind(".ms2"); if (d != std::string::npos) nm.resize(d); }
  char t[256]; snprintf(t, sizeof t, "Медиасервер — %s (%d×%d)", nm.c_str(), A.cmp.W, A.cmp.H); text(a, b, t, F.f12, C(MUTE), 1);
  static std::string ver = std::string("v") + MS2_VERSION;
  const float vw = textSize(F.f11b, ver.c_str()).x + 18; const ImVec2 p(b.x - 8 - vw, a.y + 5), q(b.x - 8, a.y + 24);
  DL()->AddRectFilled(p, q, C(0x131b2b), 6); DL()->AddRect(p, q, C(0x283548), 6); text(p, q, ver.c_str(), F.f11b, C(0x94a3b8), 1);
}
inline const char* kMenus[] = {"Медиасервер", "Композиция", "Дека", "Группа", "Слой", "Колонка", "Клип", "Выход", "Ярлыки", "Вид"};
void menuItems(int i);  // содержимое меню — в main.cpp
inline void menuBar(ImVec2 a, float w) {
  const ImVec2 b(a.x + w, a.y + 33); DL()->AddRectFilled(a, b, C(PAN)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(LINE));
  static int open = -1; float x = a.x + 6;
  for (int i = 0; i < 10; i++) { const float tw = textSize(F.f13, kMenus[i]).x + 20; const ImVec2 p(x, a.y + 2), q(x + tw, a.y + 30);
    ImGui::SetCursorScreenPos(p); ImGui::PushID(i); const bool c = ImGui::InvisibleButton("##m", ImVec2(tw, 28)); const bool hov = ImGui::IsItemHovered(); ImGui::PopID();
    char pid[16]; snprintf(pid, sizeof pid, "menu%d", i);
    if (c) { ImGui::OpenPopup(pid); open = i; }
    if (hov && open >= 0 && open != i && !ImGui::IsPopupOpen(pid)) { ImGui::OpenPopup(pid); open = i; }
    const bool isOpen = ImGui::IsPopupOpen(pid);
    if (isOpen || hov) DL()->AddRectFilled(p, q, C(PAN3), 4);
    text(p, q, kMenus[i], F.f13, C(INK), 1);
    ImGui::SetNextWindowPos(ImVec2(p.x, q.y + 1)); ImGui::SetNextWindowSizeConstraints(ImVec2(280, 0), ImVec2(600, 900));
    if (ImGui::BeginPopup(pid)) { menuItems(i); ImGui::EndPopup(); } else if (open == i && !isOpen) open = -1;
    x += tw + 2; }
}
inline void footer(ImVec2 a, float w) {
  const ImVec2 b(a.x + w, a.y + 28); DL()->AddRectFilled(a, b, C(BG)); DL()->AddLine(a, ImVec2(b.x, a.y), IM_COL32(255, 255, 255, 15));
  float x = a.x + 10; const float y0 = a.y + 4, y1 = a.y + 22;
  auto seg = [&](const char* pre, const char* val, const char* post) {
    if (pre && *pre) { text(ImVec2(x, y0), ImVec2(x + 400, y1), pre, F.f12, C(MUTE), 0); x += textSize(F.f12, pre).x + 4; }
    if (val && *val) { text(ImVec2(x, y0), ImVec2(x + 400, y1), val, F.f12m, C(INK), 0); x += textSize(F.f12m, val).x + (post && *post ? 4 : 0); }
    if (post && *post) { text(ImVec2(x, y0), ImVec2(x + 400, y1), post, F.f12, C(MUTE), 0); x += textSize(F.f12, post).x; }
    x += 18; };
  static std::string ver = std::string("Медиасервер · v") + MS2_VERSION;
  seg(ver.c_str(), nullptr, nullptr);
  SYSTEMTIME st; GetLocalTime(&st); char clk[16]; snprintf(clk, sizeof clk, "%02d:%02d", st.wHour, st.wMinute); seg(clk, nullptr, nullptr);
  char res[32]; snprintf(res, sizeof res, "%d×%d", A.cmp.W, A.cmp.H); seg("Композиция", res, nullptr);
  int live = 0; for (auto& L : A.layers) live += L.active >= 0; char lv[8]; snprintf(lv, sizeof lv, "%d", live); seg("В эфире", lv, nullptr);
  char ms[16]; snprintf(ms, sizeof ms, "%.1f", A.renderMs);
  { text(ImVec2(x, y0), ImVec2(x + 200, y1), "кадр:", F.f12, C(MUTE), 0); x += textSize(F.f12, "кадр:").x + 4;
    const char* eng = A.warp ? "программно" : "видеокарта"; text(ImVec2(x, y0), ImVec2(x + 200, y1), eng, F.f12m, C(INK), 0); x += textSize(F.f12m, eng).x + 4;
    text(ImVec2(x, y0), ImVec2(x + 200, y1), "·", F.f12, C(MUTE), 0); x += 10; seg(nullptr, ms, "мс"); }
  char fps[16]; snprintf(fps, sizeof fps, "%.0f", ImGui::GetIO().Framerate); seg("выдача", fps, "к/с");
  seg("звук", A.aout.running() ? A.aout.dev.c_str() : "—", nullptr);
  char on[16]; snprintf(on, sizeof on, "%d", (int)OUTS.wins.size()); seg("выход", OUTS.wins.empty() ? "—" : on, nullptr);
  if (REC.on) seg(nullptr, "● запись", nullptr);
  if (NOUT.on) { char n[16]; snprintf(n, sizeof n, "%d", NOUT.connections()); seg("NDI", n, nullptr); }
  if (!A.lastErr.empty()) text(ImVec2(x, y0), ImVec2(b.x - 10, y1), A.lastErr.c_str(), F.f12, C(0xff8a70), 0);
  else if (!A.status.empty()) text(ImVec2(x, y0), ImVec2(b.x - 10, y1), A.status.c_str(), F.f12, C(MUTE), 0);
}

// ───────── всё окно ─────────
void bodyLB(int tab, ImVec2 a, ImVec2 b);   // монитор композиции / превью
void bodyRT(int tab, ImVec2 a, ImVec2 b);   // клип
void bodyRB(int tab, ImVec2 a, ImVec2 b);   // композиция, слой, файлы, эффекты, источники, …
inline const char* kTabsRB[] = {"Композиция", "Слой", "Файлы", "Эффекты", "Источники", "Композиции", "Слайсы", "Запись"};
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
  // сетка клипов
  { const ImVec2 a(x0, y0), b(lx1, y0 + lth); panelFrame(a, b); static int t = 0; const char* nm[] = {"Сетка клипов"}; t = tabs("tg", ImVec2(a.x + 1, a.y + 1), b.x - a.x - 2, nm, 1, t);
    gridPanel(ImVec2(a.x + 1, a.y + 28), ImVec2(b.x - 1, b.y - 1)); }
  // мониторы
  { const float mw = std::floor((lw - 6) * LY.monL), my0 = y0 + lth + 6;
    static int tc = 0, tp = 0; const char* nc[] = {"Монитор композиции"}; const char* np[] = {"Монитор превью"};
    ImVec2 a(x0, my0), b(x0 + mw, y1); panelFrame(a, b); tc = tabs("tmc", ImVec2(a.x + 1, a.y + 1), b.x - a.x - 2, nc, 1, tc); monitor(ImVec2(a.x + 1, a.y + 28), ImVec2(b.x - 1, b.y - 1), true);
    a = ImVec2(x0 + mw + 6, my0); b = ImVec2(lx1, y1); panelFrame(a, b); tp = tabs("tmp", ImVec2(a.x + 1, a.y + 1), b.x - a.x - 2, np, 1, tp); monitor(ImVec2(a.x + 1, a.y + 28), ImVec2(b.x - 1, b.y - 1), false);
    splitter("spm", ImVec2(x0 + mw, my0), ImVec2(6, y1 - my0), true, LY.monL, lw - 6); }
  // правая колонка: клип и вкладки
  { static int t = 0; const char* nm[] = {"Клип"}; stack("rt", ImVec2(rx0, y0), ImVec2(x1, y0 + rth), nm, 1, t, bodyRT);
    stack("rb", ImVec2(rx0, y0 + rth + 6), ImVec2(x1, y1), kTabsRB, 8, tabRB, bodyRB); }
  splitter("spc", ImVec2(lx1, y0), ImVec2(6, y1 - y0), true, LY.colL, x1 - x0 - 6);
  splitter("spl", ImVec2(x0, y0 + lth), ImVec2(lw, 6), false, LY.topL, y1 - y0 - 6);
  splitter("spr", ImVec2(rx0, y0 + rth), ImVec2(x1 - rx0, 6), false, LY.topR, y1 - y0 - 6);
  footer(ImVec2(o.x, bot), W);
  menuBar(ImVec2(o.x, o.y + 29), W);  // последним — выпадающие меню поверх всего
  ImGui::End();
}

}  // namespace ui
