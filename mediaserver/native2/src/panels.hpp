// Медиасервер 2 — панели «Клип», «Слой», «Композиция» как в программе 1.0.x: те же разделы в том же порядке, те же строки.
#pragma once
#include "props.hpp"

namespace pnl {
using namespace sk;

inline void bodyBg() { const ImVec2 a = ImGui::GetWindowPos(), s = ImGui::GetWindowSize(); ImGui::GetWindowDrawList()->AddRectFilled(a, ImVec2(a.x + s.x, a.y + s.y), C(pp::RBG)); }
inline bool begin(const char* id) {
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
  const bool r = ImGui::BeginChild(id, ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground);
  bodyBg(); return r;
}
inline void end() { ImGui::EndChild(); ImGui::PopStyleVar(2); }
inline void dropHint(const char* t) { ImGui::Dummy(ImVec2(1, 30)); ImVec2 a, b; pp::rowRect(24, a, b); text(a, b, t, F.f12, C(0x666666), 1); }
inline float dB(float v) { return v <= 0.0001f ? -99 : 20 * std::log10(v); }

// ───────── трансформация как в Resolume: Позиция X/Y, Масштаб ▸ (ширина, высота), Поворот ▸ (X, Y), Привязка ▸ (Y); «P» справа — сброс ─────────
/** Одна кнопка на два таймкода клипа (начало клипа, когда ведёт ТС, и запуск по ТС): «одинаковые» — одно значение на оба,
 *  «разные» — каждый свой (старт и привязка могут немного не совпадать). Включая в разделе, берём значение этого раздела. */
inline void tcLinkBtn(Clip& K, ImVec2 p, const char* id, bool fromStart) {
  BtnStyle t; t.f = F.f12; t.r = 4; if (K.tcLink) { t.bg = 0x1d3e7a; t.bd = 0x3a6fd8; t.fg = 0xffffff; } else { t.bg = 0x1f1f1f; t.bd = 0x3a3a3a; t.fg = 0xb8b8b8; }
  if (button(id, p, ImVec2(104, 22), K.tcLink ? "= одинаковые" : "≠ разные", t)) { K.tcLink = !K.tcLink; if (K.tcLink) { if (fromStart) K.tcv = K.tco; else K.tco = K.tcv; } }
  if (ImGui::IsItemHovered()) ImGui::SetTooltip(K.tcLink ? "Начало клипа и запуск по таймкоду — одно значение (%s).\nНажмите — станут разными." : "Начало клипа: %s · запуск: %s — разные.\nНажмите — станут одинаковыми (возьмётся это значение).", K.tcLink ? K.tco.c_str() : K.tco.c_str(), K.tcv.c_str()); }
inline bool expRow(const char* id, const std::function<void()>& row, const char* title = nullptr) {  // группа как в Resolume: свёрнута — стрелка и главный параметр в строке; раскрыта — заголовок со стрелкой, под ним строки
  ImGuiStorage* st = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID(id); bool open = st->GetBool(key, false) || pp::forceOpen;
  const ImVec2 p = ImGui::GetCursorScreenPos(); bool hov = false;
  if (open && title) { ImVec2 a, b; pp::rowRect(pp::RH, a, b); DL()->AddRectFilled(a, b, C(0x1c1c1c)); text(ImVec2(a.x + 20, a.y), ImVec2(b.x, b.y), title, F.f12, C(pp::RLAB), 0);
    ImGui::SetCursorScreenPos(a); ImGui::PushID(id); if (ImGui::InvisibleButton("##hd", ImVec2(b.x - a.x, pp::RH))) { open = false; st->SetBool(key, open); } hov = ImGui::IsItemHovered(); ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); row(); }
  else { pp::noAnIcon = true; row(); pp::noAnIcon = false; const ImVec2 q = ImGui::GetCursorScreenPos();  // свёрнута: значка опций нет, стрелка — свободна
    ImGui::SetCursorScreenPos(p); ImGui::PushID(id); if (ImGui::InvisibleButton("##ex", ImVec2(18, pp::RH))) { open = !open; st->SetBool(key, open); } hov = ImGui::IsItemHovered(); if (hov) ImGui::SetTooltip("Раскрыть"); ImGui::PopID(); ImGui::SetCursorScreenPos(q); }
  const float cx = p.x + 9, cy = p.y + pp::RH / 2; const ImU32 tc = C(hov ? 0xdddddd : pp::RTRI);
  if (open) DL()->AddTriangleFilled(ImVec2(cx - 4, cy - 2), ImVec2(cx + 4, cy - 2), ImVec2(cx, cy + 3), tc); else DL()->AddTriangleFilled(ImVec2(cx - 2, cy - 4), ImVec2(cx - 2, cy + 4), ImVec2(cx + 3, cy), tc);
  return open; }
inline void xform(const char* id, Xf& x, float natW, float natH, int* fit = nullptr) {
  ImGui::PushID(id);
  const bool open = pp::section("trf", "Трансформация", true, pp::RGR, [&](ImVec2 a, ImVec2 b) {
    BtnStyle t; t.bg = 0x16304f; t.bd = 0x2b4d78; t.fg = 0xd3e3fa; t.f = F.f11b; t.r = 2; if (button("trfP", ImVec2(b.x - 26, a.y + 3), ImVec2(22, b.y - a.y - 6), "P", t)) ImGui::OpenPopup("trfPm");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Сбросить трансформацию"); });
  if (ui::MenuSt ms; ImGui::BeginPopup("trfPm")) { ui::mHead("Трансформация");
    if (ui::mItem("Сбросить всё")) { x = Xf(); if (fit) *fit = -1; }
    ImGui::Separator(); if (ui::mItem("Сбросить позицию")) { x.tx = x.ty = 0; } if (ui::mItem("Сбросить масштаб")) { x.sc = x.scw = x.sch = 1; }
    if (ui::mItem("Сбросить поворот")) { x.rot = x.rx = x.ry = 0; } if (ui::mItem("Сбросить привязку")) { x.ax = x.ay = 0; } ImGui::EndPopup(); }
  if (open) {
    pp::number("Позиция X", &x.tx, 1, -16384, 16384, "%.0f", true); pp::number("Позиция Y", &x.ty, 1, -16384, 16384, "%.0f", true);
    if (expRow("sc", [&] { pp::slider("Масштаб", &x.sc, 0, 4); }, "Масштаб")) { pp::slider("Ширина", &x.scw, 0, 4); pp::slider("Высота", &x.sch, 0, 4); }
    if (expRow("rot", [&] { pp::slider("Поворот", &x.rot, -180, 180, "%.0f°", 1); }, "Поворот")) { pp::slider("Поворот X", &x.rx, -180, 180, "%.0f°", 1); pp::slider("Поворот Y", &x.ry, -180, 180, "%.0f°", 1); }
    if (expRow("anc", [&] { pp::slider("Привязка", &x.ax, -4096, 4096, "%.0f", 1); }, "Привязка")) { pp::slider("Привязка Y", &x.ay, -4096, 4096, "%.0f", 1); }
  }
  (void)natW; (void)natH; ImGui::PopID();
}
// ───────── параметры эффекта или генератора ─────────
inline bool params(const m2::PDef* par, int np, PVals& v, std::vector<std::string>* tx = nullptr) {
  bool ch = false; if ((int)v.size() != np * 4) { v = defVals(par, np); ch = true; }
  if (tx && (int)tx->size() != np) tx->resize(size_t(np));
  for (int i = 0; i < np; i++) { const m2::PDef& q = par[i]; float* x = &v[size_t(i) * 4]; ImGui::PushID(i);
    pp::nextDef = q.def;  // правый щелчок по любому полю эффекта/генератора — значение по умолчанию
    if (q.t == 'c') { unsigned cc = 0; if (q.sdef && sscanf(q.sdef[0] == '#' ? q.sdef + 1 : q.sdef, "%x", &cc) == 1) { pp::nextDefC[0] = ((cc >> 16) & 255) / 255.f; pp::nextDefC[1] = ((cc >> 8) & 255) / 255.f; pp::nextDefC[2] = (cc & 255) / 255.f; } pp::nextDef = NAN; }
    switch (q.t) {
      case 'c': ch |= pp::color(q.l, x); break;
      case 't': pp::nextDef = NAN; if (tx) ch |= pp::textField(q.l, (*tx)[size_t(i)]); break;
      case 'b': { bool b = x[0] > 0.5f; if (pp::check(q.l, &b)) { x[0] = b ? 1.f : 0.f; ch = true; } break; }
      case 's': { auto o = splitOpt(q.opt); std::vector<const char*> nm; for (auto& e : o) nm.push_back(e.second.c_str()); int k = int(x[0]); if (!nm.empty() && pp::select(q.l, &k, nm.data(), (int)nm.size())) { x[0] = float(k); ch = true; } break; }
      default: { const float mn = q.mn < q.mx ? q.mn : -1e6f, mx = q.mn < q.mx ? q.mx : 1e6f;
        if (q.t == 'p') ch |= pp::slider(q.l, x, mn, mx, "%.0f%%", 1);
        else if (q.t == 'd') ch |= pp::slider(q.l, x, mn, mx, "%.0f°", 1);
        else if (q.mn < q.mx && q.mx - q.mn <= 2000) ch |= pp::slider(q.l, x, mn, mx, q.step < 1 ? "%.2f" : "%.0f", 1);
        else ch |= pp::number(q.l, x, q.step > 0 ? q.step : 1, mn, mx, q.step < 1 ? "%.2f" : "%.0f"); }
    }
    ImGui::PopID(); }
  return ch;
}
// ───────── цепочка эффектов: каждый — раздел (имя, вкл, вверх/вниз, удалить) ─────────
inline void fxChain(const char* id, std::vector<FxInst>& ch) {
  ImGui::PushID(id); int del = -1, up = -1;
  for (int i = 0; i < (int)ch.size(); i++) { FxInst& f = ch[i]; const m2::FxDef& D = m2::kFx[f.def]; ImGui::PushID(f.id.c_str());
    const ImVec2 hp = ImGui::GetCursorScreenPos(); if (ImGui::IsMouseHoveringRect(hp, ImVec2(hp.x + pp::W(), hp.y + pp::RH)) && ImGui::IsMouseClicked(1)) ImGui::OpenPopup("fxctx");
    if (ui::MenuSt ms; ImGui::BeginPopup("fxctx")) { ImGui::TextDisabled("%s", D.n); if (ImGui::MenuItem("Включить / выключить")) f.on = !f.on; if (ImGui::MenuItem("Выше в цепочке", nullptr, false, i > 0)) up = i; ImGui::Separator(); if (ImGui::MenuItem("Удалить эффект")) del = i; ImGui::EndPopup(); }
    const bool open = pp::section("fx", D.n, true, 0x241d3a, [&](ImVec2 a, ImVec2 b) {  // шапка эффекта — фиолетовая, как .fxs>.sh в 1.0.18
      float x = b.x - 6 - 22; BtnStyle s; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = 0xdddddd; s.f = F.f13;
      if (button("x", ImVec2(x, a.y + 1), ImVec2(22, 22), "✕", s)) del = i; x -= 22;
      if (button("u", ImVec2(x, a.y + 1), ImVec2(22, 22), "▲", s)) up = i; x -= 26;
      checkbox("on", ImVec2(x, a.y + 3), &f.on, 18);
      if (D.notch) text(ImVec2(x - 60, a.y), ImVec2(x - 6, b.y), "Notch", F.f11, C(0xff8a3d), 2); });
    if (open) { if (!f.on) ImGui::BeginDisabled(); pp::nextDef = 1; { pp::AnScope sa(&f.an, "", pp::curPath.empty() || pp::curPath[0] == '-' ? std::string("-") : "f" + pp::curPath + "#" + f.id); pp::slider("Сила", &f.mix, 0, 1, "%.0f%%", 100, true); }  /* сила эффекта — тоже с шестерёнкой */  // 0 — без эффекта, 100 — полностью (как Opacity эффекта в Resolume)
      { pp::AnScope as(&f.an, "", pp::curPath.empty() || pp::curPath[0] == '-' ? std::string("-") : "f" + pp::curPath + "#" + f.id); params(D.par, D.np, f.v); }  /* ярлык на параметр эффекта: «f<чей>#<эффект>|<параметр>» */ if (!f.on) ImGui::EndDisabled(); }
    ImGui::PopID(); }
  if (del >= 0) ch.erase(ch.begin() + del); else if (up > 0) std::swap(ch[up], ch[up - 1]);
  ImGui::PopID();
}
inline void fxAdd(std::vector<FxInst>& ch) {
  if (pp::buttons("fxadd", {"+ Эффект"}) == 0) ImGui::OpenPopup("fxaddp");
  if (ImGui::BeginPopup("fxaddp")) {
    static char q[64] = ""; if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(); ImGui::SetNextItemWidth(260); ImGui::InputTextWithHint("##q", "Поиск эффекта", q, sizeof q);
    const std::string lq = lowerU8(q); ImGui::BeginChild("l", ImVec2(320, 380));
    for (int i = 0; i < m2::kFxN; i++) { const m2::FxDef& D = m2::kFx[i]; if (!lq.empty() && lowerU8(D.n).find(lq) == std::string::npos && lowerU8(D.en).find(lq) == std::string::npos) continue;
      ImGui::PushID(i); if (ImGui::Selectable(D.n)) { addFx(ch, i, -1); ImGui::CloseCurrentPopup(); } ImGui::SameLine(200); ImGui::TextDisabled("%s", D.en); ImGui::PopID(); }
    ImGui::EndChild(); ImGui::EndPopup(); }
}

inline void rowBgT(ImVec2 a, ImVec2 b) { DL()->AddRectFilled(a, b, C(pp::RROW)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(pp::RLN)); }
/** Маска LED-экрана — строки как в 1.0.x: тип кабинета, свой кабинет, кабинеты и размер (со стрелками), строки надписи с «показ». */
inline bool pair2(const char* l, float* a, float* b, float step, float mn, float mx, const char* unit, const char* fmt = "%g") {
  ImVec2 ra, rb; pp::rowRect(pp::RH + 4, ra, rb); rowBgT(ra, rb); pp::label(ra, rb, l); ImGui::PushID(l); bool ch = false;
  const float w = (rb.x - ra.x - pp::LW - 54) / 2; float* v[2] = {a, b};
  for (int k = 0; k < 2; k++) { const ImVec2 p(ra.x + pp::LW + 6 + k * (w + 22), ra.y + 3), q(p.x + w, rb.y - 3); DL()->AddRectFilled(p, q, C(PAN2), 5); DL()->AddRect(p, q, C(LINE), 5);
    char t[32]; snprintf(t, sizeof t, fmt, *v[k]); for (char* c = t; *c; c++) if (*c == ',') *c = '.'; text(p, ImVec2(q.x - 24, q.y), t, F.f13, C(INK), 2, 0, 6);
    ImGui::PushID(k); ImGui::SetCursorScreenPos(p); ImGui::InvisibleButton("##v", ImVec2(w - 22, q.y - p.y)); if (sk::wheelOk() /* колесо — только если на поле нажали, как просили */) { *v[k] = std::max(mn, std::min(mx, *v[k] + ImGui::GetIO().MouseWheel * step)); ch = true; }
    for (int d = 0; d < 2; d++) { const ImVec2 bp(q.x - 22, d ? (p.y + q.y) / 2 : p.y), bq(q.x, d ? q.y : (p.y + q.y) / 2); ImGui::PushID(d); ImGui::SetCursorScreenPos(bp); ImGui::InvisibleButton("##sp", ImVec2(22, bq.y - bp.y));
      if (ImGui::IsItemClicked() || (ImGui::IsItemActive() && ImGui::GetIO().MouseDownDuration[0] > 0.4f && ImGui::GetFrameCount() % 4 == 0)) { *v[k] = std::max(mn, std::min(mx, *v[k] + (d ? -step : step))); ch = true; }
      DL()->AddLine(ImVec2(bp.x, bp.y), ImVec2(bp.x, bq.y), C(LINE)); text(bp, bq, d ? "▼" : "▲", F.f10, C(ImGui::IsItemHovered() ? 0xffffff : INK2)); ImGui::PopID(); }
    ImGui::PopID(); if (!k) text(ImVec2(q.x, ra.y), ImVec2(q.x + 22, rb.y), "×", F.f12, C(MUTE)); }
  text(ImVec2(rb.x - 26, ra.y), ImVec2(rb.x - 2, rb.y), unit, F.f12, C(MUTE), 0);
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(ra.x, rb.y)); return ch;
}
inline void showRow(const char* l, const char* val, bool* show, std::string* edit = nullptr) {
  ImVec2 a, b; pp::rowRect(pp::RH + 4, a, b); rowBgT(a, b); pp::label(a, b, l); ImGui::PushID(l);
  const float vw = b.x - a.x - pp::LW - 80;
  if (edit) { char buf[128]; snprintf(buf, sizeof buf, "%s", edit->c_str()); ImGui::SetCursorScreenPos(ImVec2(a.x + pp::LW + 6, a.y + 3)); ImGui::SetNextItemWidth(vw);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, V(PAN2)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 4)); ImGui::PushFont(F.f13, F.f13->LegacySize); if (ImGui::InputText("##e", buf, sizeof buf)) *edit = buf; ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor(); }
  else text(ImVec2(a.x + pp::LW + 6, a.y), ImVec2(a.x + pp::LW + 6 + vw, b.y), val, F.mono11, C(pp::RVAL), 0, 8);
  checkbox("##sh", ImVec2(b.x - 70, a.y + 5), show); text(ImVec2(b.x - 48, a.y), b, "показ", F.f12, C(INK2), 0);
  ImGui::PopID(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
}
inline void maskRows(Clip& K) {
  const cg::GDef& G = cg::kG[cg::MASK]; if ((int)K.gv.size() != G.np * 4) K.gv = defVals(G.par, G.np); if ((int)K.gtx.size() != G.np) K.gtx = cg::defText(cg::MASK);
  auto P = [&](int i) -> float& { return K.gv[size_t(i) * 4]; };
  { std::vector<const char*> nm; for (int i = 0; i < cg::kCabN; i++) nm.push_back(cg::kCab[i].n); nm.push_back("Свой кабинет"); int k = int(P(0)); if (k < 0 || k > cg::kCabN) k = cg::kCabDef;
    if (pp::select("Тип кабинета", &k, nm.data(), (int)nm.size())) P(0) = float(k); }
  const bool own = int(P(0)) >= cg::kCabN;
  if (own) { pair2("Пиксели кабинета", &P(1), &P(2), 1, 8, 2048, "px"); pair2("Кабинет", &P(3), &P(4), 1, 10, 2000, "мм"); }
  pair2("Кабинеты", &P(5), &P(6), 1, 1, 256, "шт.");
  { const cg::Dims d = cg::dims(K.gv.data()); float mw = d.nx * d.mmw / 1000.f, mh = d.ny * d.mmh / 1000.f;
    if (pair2("Размер", &mw, &mh, d.mmw / 1000.f, 0, 1000, "м")) { P(5) = float(std::max(1, std::min(256, int(std::lround(mw * 1000 / d.mmw))))); P(6) = float(std::max(1, std::min(256, int(std::lround(mh * 1000 / d.mmh))))); } }
  const cg::Dims d = cg::dims(K.gv.data()); char res[32]; snprintf(res, sizeof res, "%d×%d", d.W, d.H);
  bool s1 = P(7) > .5f, s2 = P(8) > .5f, s3 = P(9) > .5f;
  showRow("Разрешение (1-я строка)", res, &s1); showRow("Название (2-я строка)", nullptr, &s2, &K.gtx[10]); showRow("Размеры (3-я строка)", d.m.c_str(), &s3);
  P(7) = s1; P(8) = s2; P(9) = s3;
}
/** Камеры DirectShow: список ищется в фоне (ffmpeg -list_devices), раз в 10 с, пока нужен. */
inline std::vector<std::string> camList(bool* busyOut = nullptr) {
  static std::vector<std::string> list; static double lastT = -100; static std::atomic<bool> busy{false}; static std::mutex lm;
  const double t = ImGui::GetTime(); if (t - lastT > 10 && !busy) { lastT = t; busy = true; std::wstring ff = wd(A.ffmpeg); std::thread([ff] { auto l = listCams(ff); { std::lock_guard<std::mutex> g(lm); list = l; } busy = false; }).detach(); }
  if (busyOut) *busyOut = busy; std::lock_guard<std::mutex> g(lm); return list;
}
inline void camRows(Clip& K) {
  auto l = camList(); if (std::find(l.begin(), l.end(), K.cam) == l.end()) l.insert(l.begin(), K.cam);
  std::vector<const char*> o; for (auto& x : l) o.push_back(x.c_str()); int k = 0; for (int i = 0; i < (int)l.size(); i++) if (l[i] == K.cam) k = i;
  if (pp::select("Устройство", &k, o.data(), (int)o.size())) K.cam = l[size_t(k)];
  if (A.ffmpeg.empty()) pp::note("нет ffmpeg — камера недоступна");
}
inline void routerRows(Clip& K) {
  static const char* kSrc[] = {"Слой (что в нём играет)", "Ячейка: слой и колонка", "Композиция (прошлый кадр)"};
  pp::select("Источник", &K.rtr, kSrc, 3);
  if (K.rtr != 2) { std::vector<const char*> o; for (auto& L : A.layers) o.push_back(L.name.c_str()); if (!o.empty()) { K.rtL = std::max(0, std::min((int)o.size() - 1, K.rtL)); pp::select("Слой", &K.rtL, o.data(), (int)o.size()); } }
  if (K.rtr == 1) { float c = float(K.rtC + 1); if (pp::number("Колонка №", &c, 1, 1, float(COLS), "%g")) K.rtC = std::max(0, std::min(COLS - 1, int(c) - 1));
    if (K.rtL < (int)A.layers.size()) pp::note(A.layers[K.rtL].cell(K.rtC).empty() ? "в этой ячейке нет клипа" : A.layers[K.rtL].isLive(K.rtC) ? "клип ячейки в эфире — берётся его кадр" : "клип ячейки играет скрытно (без звука) — его кадр здесь"); }
}
/** Размер клипа: подогнанный по режиму (без своего масштаба) и исходный. */
inline void fitBox(const Clip& K, const Layer& L, Media* m, float& bw, float& bh, float& nw, float& nh) {
  nw = m ? float(m->w) : float(A.cmp.W); nh = m ? float(m->h) : float(A.cmp.H);
  if (K.cgen == cg::MASK && (int)K.gv.size() == cg::kG[cg::MASK].np * 4) { const cg::Dims dd = cg::dims(K.gv.data()); nw = float(dd.W); nh = float(dd.H); }
  nw = std::max(1.f, nw); nh = std::max(1.f, nh); float q[4]; A.fitRect(int(nw), int(nh), A.fitOf(K, L), q); bw = std::max(1.f, q[2]); bh = std::max(1.f, q[3]);
}
inline bool fitManual(const Clip& K) { return std::fabs(K.xf.scw - 1) > 1e-4f || std::fabs(K.xf.sch - 1) > 1e-4f; }
inline const char* fitName(int f) { static const char* n[] = {"вписать", "заполнить", "растянуть", "1:1", "по ширине", "по высоте"}; return f >= 0 && f <= 5 ? n[f] : ""; }
inline std::string fitLabel(const Clip& K, const Layer& L) { if (fitManual(K)) return "вручную"; if (K.fit < 0) return K.cgen == cg::MASK ? "авто · 1:1" : std::string("авто · решает слой (") + fitName(A.fitOf(K, L)) + ")"; return fitName(K.fit); }
/** Меню у кнопки ⤢: режимы размера, галочка у текущего, сверху — размер сейчас. */
inline void fitMenu(Clip& K, Layer& L, Media* m) {
  ImGui::PushStyleColor(ImGuiCol_PopupBg, V(PAN)); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 6));
  if (ImGui::BeginPopup("fitm")) { ImGui::PushFont(F.f13, F.f13->LegacySize);
    float bw, bh, nw, nh; fitBox(K, L, m, bw, bh, nw, nh); const bool man = fitManual(K);
    ImGui::TextDisabled("Размер клипа · сейчас %.0f × %.0f", std::round(bw * K.xf.scw), std::round(bh * K.xf.sch)); ImGui::Separator();
    struct E { int v; const char* t; } es[] = {{-1, K.cgen == cg::MASK ? "Авто — 1:1 (маска пиксель в пиксель)" : "Авто — решает слой"}, {3, "1:1 — пиксель в пиксель"}, {4, "По ширине"}, {5, "По высоте"}, {0, "Вписать"}, {1, "Заполнить"}, {2, "Растянуть"}};
    for (auto& e : es) if (ImGui::MenuItem(e.t, nullptr, !man && K.fit == e.v)) { K.fit = e.v; K.xf.scw = K.xf.sch = 1; }
    ImGui::Separator();
    if (ImGui::MenuItem(man ? "Вручную (Ширина и Высота)" : "Вручную (Ширина и Высота)", nullptr, man) && !man) K.xf.scw = K.xf.sch = 1.0001f;
    ImGui::PopFont(); ImGui::EndPopup(); }
  ImGui::PopStyleVar(2); ImGui::PopStyleColor();
}
/** Свойства колонки (как renderCol 1.0.x): имя и цвет, запуск, клипы колонки, таймкод, синхронизация, переход, запуск. */
inline void column(int c) {
  begin("Колонка"); if (c < 0 || c >= COLS || c >= (int)COLM.size()) { end(); return; } ColM& M = COLM[size_t(c)];
  { ImVec2 a, b; pp::rowRect(34, a, b); DL()->AddRectFilled(a, b, C(M.color ? M.color : 0x1f2a3d));
    std::string nm = M.name; ImGui::SetCursorScreenPos(ImVec2(a.x + 6, a.y + 5)); ImGui::SetNextItemWidth(b.x - a.x - 110); char buf[96]; snprintf(buf, sizeof buf, "%s", nm.c_str());
    ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0, 0)); ImGui::PushFont(F.f13b, F.f13b->LegacySize); if (ImGui::InputTextWithHint("##cn", ("Колонка " + std::to_string(c + 1)).c_str(), buf, sizeof buf)) M.name = buf; ImGui::PopFont(); ImGui::PopStyleColor();
    const bool live = A.curCol == c; text(ImVec2(b.x - 100, a.y), ImVec2(b.x - 8, b.y), live ? "в эфире" : ("колонка " + std::to_string(c + 1)).c_str(), F.f11b, C(live ? 0xff3b5c : 0xc8d0dc), 2); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  { const int h = pp::buttons("go", {"▶ Запустить сейчас", "■ Остановить слои колонки"}); if (h == 0) A.triggerColumn(c); else if (h == 1) for (int i = 0; i < (int)A.layers.size(); i++) if (A.layers[size_t(i)].isLive(c)) A.stopLayer(i); }
  if (pp::section("kmain", "Клипы колонки")) for (int i = (int)A.layers.size() - 1; i >= 0; i--) { const Clip& K = A.layers[size_t(i)].cell(c); std::string t = A.layers[size_t(i)].name + ":  " + (K.empty() ? std::string("— пусто") : ui::clipName(K)); pp::note(t.c_str()); }
  if (pp::section("ktc", "Запуск по таймкоду")) { pp::check("Включить", &M.tc); pp::textField("Таймкод", M.tcv); if (pp::buttons("tcn", {"текущий"}) == 0) M.tcv = tcStr(tcNow());
    std::string n = std::string("Формат ЧЧ:ММ:СС:КК. Источник — ") + kTcSrc[TCS.src] + ", " + std::to_string(int(tcFpsV())) + " к/с."; pp::note(n.c_str()); }
  if (pp::section("ksync", "Синхронизация по кадрам")) { if (!prefColSync) pp::note("Выключена для всех колонок в Настройках."); pp::check("Синхронно", &M.sync); pp::note("Все клипы колонки на разных слоях идут от общего времени запуска. Если клип уходит больше чем на 2 кадра, его подтягивают обратно."); if (A.csync.col == c) pp::note("● Синхронизация сейчас работает"); }
  if (pp::section("ktr", "Переход колонки")) { static const char* tn[] = {"Решает слой", "Плавный", "Резкий"}; pp::select("Тип", &M.trans, tn, 3); if (M.trans == 1) pp::number("Время, с", &M.tdur, 0.1f, 0, 10, "%g"); }
  if (pp::section("kmore", "Запуск")) { pp::check("Пустые ячейки не трогают слой", &M.keepEmpty); pp::note("Выключено — пустая ячейка гасит слой (как Resolume)."); pp::number("BPM колонки", &M.bpm, 1, 0, 300, "%g"); pp::note("0 — темп не менять."); pp::number("Дальше через, с", &M.autoS, 1, 0, 3600, "%g"); pp::note("Через столько секунд запустится следующая колонка. 0 — выключено."); }
  end();
}
// ───────── Клип ─────────
inline const char* kLoopN[] = {"⟲ Цикл", "→| Один раз и убрать", "⇄ Пинг-понг", "→ Один раз и стоп"};  // по значению loop; в списке — как в 1.0.x
inline const int kLoopOrd[] = {0, 2, 1, 3};
inline const char* kTrigN[] = {"⊢ Обычный", "⊢ Пианино", "⊢ Переключатель"};
inline const char* kApN[] = {"Решает слой", "Нет", "Следующий клип", "Предыдущий клип", "Случайный клип", "Выбрать клип", "Первый клип", "Последний клип"};
inline const char* kTrN[] = {"Решает слой", "Плавный", "Резкий"};
inline const char* kTmN[] = {"Таймлайн", "BPM-синхро", "Таймкод (SMPTE)"};
inline void headerSelect(ImVec2 a, ImVec2 b, const char* id, int* v, const char* const* opts, int n) {
  const float w = 127; if (selectBox(id, ImVec2(b.x - 6 - w, a.y), ImVec2(w, b.y - a.y), opts[std::max(0, std::min(n - 1, *v))], F.f12, 0xFFFFFFFF, 0xFFFFFFFF, 0xe8e8e8)) ImGui::OpenPopup(id);
  if (ImGui::BeginPopup(id)) { for (int i = 0; i < n; i++) if (ImGui::MenuItem(opts[i], nullptr, *v == i)) *v = i; ImGui::EndPopup(); }
}
inline void apDirRow(int& dir) {
  ImVec2 a, b; pp::rowRect(30, a, b); rowBgT(a, b); pp::label(a, b, "Направление");
  BtnStyle s; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = 0xdddddd; s.f = F.f12; s.r = 2; s.onBg = pp::RAC; s.onFg = 0x0b0b0b; const float x = a.x + pp::LW + 8;
  if (button("apb", ImVec2(x, a.y + 3), ImVec2(36, 24), "◀◀", s, dir == -1)) dir = -1;
  BtnStyle o = s; o.f = F.f11b; if (button("apo", ImVec2(x + 40, a.y + 3), ImVec2(48, 24), "ВЫКЛ", o, dir == 0)) dir = 0;
  if (button("apf", ImVec2(x + 92, a.y + 3), ImVec2(36, 24), "▶▶", s, dir == 1)) dir = 1;
  DL()->AddLine(ImVec2(x + 134, a.y + 4), ImVec2(x + 134, b.y - 4), C(pp::RLN));
  if (button("apr", ImVec2(x + 140, a.y + 3), ImVec2(30, 24), "⤨", s, dir == 2)) dir = 2;
  ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
}
/** Волна звука клипа для шкалы (как Resolume): пики из WAV рядом с файлом, считаются в фоне один раз. */
struct WavInfo { std::vector<float> pk; int sr = 0, ch = 0; double dur = 0; std::atomic<bool> done{false}; };
inline std::shared_ptr<WavInfo> wavInfo(const Media& m) { static std::map<int, std::shared_ptr<WavInfo>> M; auto& p = M[m.id]; if (p) return p; p = std::make_shared<WavInfo>(); auto q = p; const std::wstring path = wd(m.wav);
  std::thread([q, path] { FILE* f = _wfopen(path.c_str(), L"rb"); if (!f) { q->done = true; return; } char id[4]; uint32_t sz = 0; fread(id, 1, 4, f); fread(&sz, 4, 1, f); fread(id, 1, 4, f);
    int fmt = 1, ch = 2, bits = 16, sr = 48000, ba = 4; long dataPos = -1; uint32_t dataSz = 0;
    while (fread(id, 1, 4, f) == 4 && fread(&sz, 4, 1, f) == 1) { if (!memcmp(id, "fmt ", 4)) { uint16_t a16; uint32_t a32; fread(&a16, 2, 1, f); fmt = a16; fread(&a16, 2, 1, f); ch = a16; fread(&a32, 4, 1, f); sr = int(a32); fread(&a32, 4, 1, f); fread(&a16, 2, 1, f); ba = a16; fread(&a16, 2, 1, f); bits = a16; fseek(f, long(sz) - 16, SEEK_CUR); }
      else if (!memcmp(id, "data", 4)) { dataPos = ftell(f); dataSz = sz; break; } else fseek(f, long(sz + (sz & 1)), SEEK_CUR); }
    if (dataPos < 0 || ba <= 0 || (bits != 16 && bits != 32)) { fclose(f); q->done = true; return; }
    if (fmt == 0xFFFE) fmt = bits == 32 ? 3 : 1; const uint64_t frames = dataSz / uint32_t(ba); const int N = 1600; std::vector<float> pk(N, 0.f); std::vector<uint8_t> buf(size_t(ba) * 4096); uint64_t fi = 0;
    while (fi < frames) { const size_t want = size_t(std::min<uint64_t>(4096, frames - fi)); const size_t got = fread(buf.data(), size_t(ba), want, f); if (!got) break;
      for (size_t k = 0; k < got; k++) { float v = 0; const uint8_t* s0 = &buf[k * size_t(ba)]; for (int c = 0; c < std::min(ch, 2); c++) { float x = bits == 16 ? *(const int16_t*)(s0 + c * 2) / 32768.f : (fmt == 3 ? *(const float*)(s0 + c * 4) : *(const int32_t*)(s0 + c * 4) / 2147483648.f); v = std::max(v, std::fabs(x)); }
        const int bi = int((fi + k) * N / std::max<uint64_t>(1, frames)); if (bi < N) pk[size_t(bi)] = std::max(pk[size_t(bi)], v); } fi += got; }
    fclose(f); q->sr = sr; q->ch = ch; q->dur = double(frames) / std::max(1, sr); q->pk = std::move(pk); q->done = true; }).detach();
  return p; }

// ── обрезка как в VLP: время «мм:сс.сс», место просмотра и метки A/B у каждого клипа (на время работы программы) ──
inline std::string trFmt(double t) { t = std::max(0.0, t); const int mm = int(t / 60); const double ss = t - mm * 60; char b[24]; snprintf(b, sizeof b, "%02d:%05.2f", mm, ss); return b; }
inline double parseTime(const char* s) { int mm = 0; double ss = 0; std::string v(s); for (auto& ch : v) if (ch == ',') ch = '.'; if (sscanf(v.c_str(), "%d:%lf", &mm, &ss) == 2) return mm * 60 + ss; if (sscanf(v.c_str(), "%lf", &ss) == 1) return ss; return -1; }
struct ClipTrimUi { double cur = 0, a = -1, b = -1; };
inline ClipTrimUi& clipTrimUi(const Clip& K) { static std::map<const Clip*, ClipTrimUi> M; return M[&K]; }
inline double& clipCur(const Clip& K) { return clipTrimUi(K).cur; }
inline double& clipMarkA(const Clip& K) { return clipTrimUi(K).a; }
inline double& clipMarkB(const Clip& K) { return clipTrimUi(K).b; }
inline double trimKept(const Clip& K, double full) { const double i0 = std::max(0.0, K.trim.inS), o0 = K.trim.outS > 0 ? std::min(full, K.trim.outS) : full; double c = 0; for (auto& c2 : K.trim.cuts) c += std::max(0.0, std::min(o0, c2.second) - std::max(i0, c2.first)); return std::max(0.0, o0 - i0 - c); }
inline void clipCutAB(Clip& K) { double& a = clipMarkA(K); double& b = clipMarkB(K);
  if (a < 0 || b < 0) { A.status = "Поставь метки: A — где начинается лишний кусок, B — где кончается. Потом «✂ Вырезать»."; return; }
  const double s0 = std::min(a, b), e0 = std::max(a, b); if (e0 - s0 < 0.02) return; K.trim.cuts.push_back({s0, e0}); std::sort(K.trim.cuts.begin(), K.trim.cuts.end()); a = b = -1; A.status = "Вырезано " + trFmt(s0) + " – " + trFmt(e0); }
inline bool gClipHover = false;
inline ImRect gTrBar, gFitBtn; inline std::string gFitDbg; inline bool gFitScroll = false;  // где шкала клипа (для проверок)  // мышь над панелью «Клип» — клавиши I, O, A, B, X работают для обрезки

inline void volRow(float* v) { char f[32]; const float d = dB(*v); snprintf(f, sizeof f, d <= -98 ? "−∞ дБ" : "%+.1f дБ", d); std::string fm = f; for (auto& ch : fm) if (ch == '.') ch = ',';
  pp::slider("Громкость", v, 0, 1, fm.c_str(), 1); }
inline void panRow(float* v) { char f[32]; if (std::fabs(*v) < 0.005f) snprintf(f, sizeof f, "центр"); else snprintf(f, sizeof f, "%s %.0f%%%%", *v < 0 ? "Л" : "П", std::fabs(*v) * 100); pp::slider("Панорама", v, -1, 1, f, 1); }
/** Кнопка «Сбросить всё» внизу панели: параметры — в исходные (Ctrl+Z возвращает). */
inline bool resetBtn(const char* id, const char* tip) { ImGui::Dummy(ImVec2(1, 6)); ImVec2 a, b; pp::rowRect(34, a, b);
  BtnStyle s; s.bg = 0x262626; s.bd = 0x3a3a3a; s.fg = 0xdddddd; s.f = F.f12; bool hov = false;
  const bool hit = button(id, ImVec2(a.x + 8, a.y + 4), ImVec2(b.x - a.x - 16, 26), "⟲  Сбросить всё", s, false, &hov);
  if (hov) { DL()->AddRect(ImVec2(a.x + 8, a.y + 4), ImVec2(b.x - 8, a.y + 30), C(0x4a90e8), 3); ImGui::SetTooltip("%s\nВернуть — Ctrl+Z", tip); }
  ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); ImGui::Dummy(ImVec2(1, 6)); return hit; }
inline void resetClip(Clip& K) { const Clip d; K.op = d.op; K.speed = d.speed; K.vol = d.vol; K.pan = d.pan; K.dir = d.dir; K.loop = d.loop; K.fit = d.fit; K.blend = d.blend; K.xf = d.xf; K.fx.clear(); K.an.clear();
  K.ctk = d.ctk; K.ctd = d.ctd; K.trans = d.trans; for (int i = 0; i < 4; i++) K.chm[i] = true; }
inline void resetLayer(Layer& L) { const Layer d; L.op = d.op; L.vol = d.vol; L.mst = d.mst; L.pan = d.pan; L.apDir = d.apDir; L.apLoops = d.apLoops; L.apLoop = d.apLoop; L.maskMode = d.maskMode; L.xab = d.xab; L.autosize = d.autosize; L.beat = d.beat;
  L.blend = defBlend; L.trans = defTrans; L.tdur = defTdur; L.tkind = d.tkind; L.tcurve = d.tcurve; L.xf = d.xf; L.fx.clear(); L.an.clear(); }
inline void resetComp(Comp& c) { const Comp d; c.master = d.master; c.vol = d.vol; c.speed = d.speed; c.pan = d.pan; c.op = d.op; c.boT = d.boT; c.xpos = d.xpos; c.xf = d.xf; c.fx.clear(); c.an.clear();
  c.apDir = d.apDir; c.apDur = d.apDur; c.apLead = d.apLead; c.apLoop = d.apLoop; c.xbeh = d.xbeh; c.xcurve = d.xcurve; c.xbtn = d.xbtn; c.xfT = d.xfT; }
inline void clip() {
  begin("Клип");
  if (A.selL < 0 || A.selL >= (int)A.layers.size() || A.selC < 0 || A.layers[A.selL].cell(A.selC).empty()) { dropHint("Выберите клип в сетке — щелчок по подписи ячейки"); end(); return; }
  Layer& L = A.layers[A.selL]; Clip& K = L.cell(A.selC); auto m = K.media >= 0 ? A.byId(K.media) : nullptr; pp::AnScope as0(&K.an, "", "c" + std::to_string(A.selL) + "," + std::to_string(A.selC));
  const bool live = L.isLive(A.selC), isGen = K.gen >= 0 || K.cgen >= 0 || K.rtr >= 0, isNdi = !K.ndi.empty() || !K.cam.empty();
  // шапка (.chead 34 px): картинка клипа фоном, имя, «в эфире»
  { ImVec2 a, b; pp::rowRect(34, a, b); DL()->AddRectFilled(a, b, C(0x000000));
    ID3D11ShaderResourceView* t = isGen ? genThumbSrv(K) : (m ? A.thumbTex(*m) : nullptr);
    if (t) DL()->AddImage((ImTextureID)(intptr_t)t, a, b, ImVec2(0, 0.3f), ImVec2(1, 0.7f), IM_COL32(255, 255, 255, 200));
    const ImVec2 ia(a.x + 8, a.y + 5), ib(std::min(b.x - 80, a.x + 304), a.y + 29); DL()->AddRectFilled(ia, ib, C(0x0c0c0c), 3);
    std::string nm = K.name.empty() ? ui::clipName(K) : K.name; char buf[128]; snprintf(buf, sizeof buf, "%s", nm.c_str());
    ImGui::SetCursorScreenPos(ia); ImGui::SetNextItemWidth(ib.x - ia.x); ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 4)); ImGui::PushFont(F.f13, F.f13->LegacySize);
    if (ImGui::InputText("##cname", buf, sizeof buf)) K.name = buf;
    ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor();
    const char* st = live ? "в эфире" : "не в эфире"; const float sw = textSize(F.f11, st).x + 12; const ImVec2 sa(ib.x + 6, a.y + 7), sb(sa.x + sw, a.y + 26);
    DL()->AddRectFilled(sa, sb, C(live ? LIVE : 0x333333), 4); text(sa, sb, st, F.f11, C(0xffffff)); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  // Транспорт
  if (!isNdi && pp::section("tr", "Транспорт", true, pp::RSH, [&](ImVec2 a, ImVec2 b) { headerSelect(a, b, "tmode", &K.tmode, kTmN, 3); })) {
    { // ── шкала клипа: компактно, как в Resolume (зелёный ползунок места, зелёные треугольники начала и конца); есть звук — волна в шкале, как в VLP ──
      const bool canTrim = m && !m->img && m->dur > 0; const double full = canTrim ? m->dur : K.len;
      const bool wave = canTrim && m->audio && !m->wav.empty(); ImVec2 a, b; pp::rowRect(wave ? 62.f : 44.f, a, b); DL()->AddRectFilled(a, b, C(pp::RROW));
      const ImU32 GRN = IM_COL32(0x4a, 0x90, 0xe8, 255), GRNH = IM_COL32(0x8c, 0xc0, 0xff, 255);  // у нас синий (у Resolume — зелёный)
      const float ty0 = wave ? a.y + 22 : a.y + 27, ty1 = wave ? b.y - 12 : a.y + 32; const ImVec2 ta(a.x + 14, ty0), tb(b.x - 14, ty1); const float W = tb.x - ta.x;
      auto X = [&](double t) { return ta.x + float(W * std::max(0.0, std::min(1.0, t / std::max(1e-6, full)))); };
      auto TT = [&](float x) { return std::max(0.0, std::min(full, double(x - ta.x) / W * full)); };
      const double inS = canTrim ? std::max(0.0, std::min(full, K.trim.inS)) : 0, outS = canTrim && K.trim.outS > 0 ? std::max(inS, std::min(full, K.trim.outS)) : full;
      // место просмотра (время файла): клип в эфире — его кадр, не в эфире — кадр скрытого плеера превью
      static int drag = 0; const int pid = live ? L.curId : A.pvId; const double ps = pid ? A.posOf(pid) : -1; if (ps >= 0 && drag != 3) clipCur(K) = ps * full;  // пока тянешь ползунок — он идёт за мышью
      auto toClip = [&](double ft) { double ct = 0; if (canTrim && K.trim.on()) { double acc = 0, c0 = inS; auto cs = K.trim.cuts; std::sort(cs.begin(), cs.end()); bool done = false;
          for (auto& c2 : cs) { const double x0 = std::max(c0, std::min(outS, c2.first)), x1 = std::max(x0, std::min(outS, c2.second)); if (ft < x0) { ct = acc + std::max(0.0, ft - c0); done = true; break; } acc += x0 - c0; c0 = std::max(c0, x1); if (ft < c0) { ct = acc; done = true; break; } }
          if (!done) ct = acc + std::max(0.0, std::min(outS, ft) - c0); } else ct = ft; return ct; };
      auto seekTo = [&](double ft) { clipCur(K) = ft; if (live) { L.seekPos = toClip(ft); L.needPos = true; } else A.pvSeek = toClip(ft); };
      gTrBar = ImRect(ta, tb);  // для проверок
      // шкала
      DL()->AddRectFilled(ta, tb, IM_COL32(0x0d, 0x0d, 0x0d, 255), 2);
      if (canTrim) { DL()->AddRectFilled(ImVec2(X(inS), ta.y), ImVec2(X(outS), tb.y), wave ? IM_COL32(0x1f, 0x26, 0x30, 255) : IM_COL32(0x2c, 0x2c, 0x2c, 255));
        if (wave) { auto wi = wavInfo(*m); if (wi->done && !wi->pk.empty()) { const int n = (int)wi->pk.size(); const float cy = (ta.y + tb.y) / 2, hh = (tb.y - ta.y) * 0.46f;
            for (int x = 0; x < int(W); x++) { const int k0 = int(x / W * n), k1 = std::max(k0 + 1, int((x + 1) / W * n)); float v = 0; for (int k = k0; k < k1 && k < n; k++) v = std::max(v, wi->pk[size_t(k)]);
              const double tt = x / W * full; const bool ins = tt >= inS && tt <= outS; const float h = std::max(0.5f, std::sqrt(v) * hh);
              DL()->AddLine(ImVec2(ta.x + x + .5f, cy - h), ImVec2(ta.x + x + .5f, cy + h), ins ? IM_COL32(205, 222, 245, 170) : IM_COL32(120, 130, 128, 90)); } } }
        for (auto& c2 : K.trim.cuts) { const float x0 = X(c2.first), x1 = X(c2.second); DL()->AddRectFilled(ImVec2(x0, ta.y), ImVec2(x1, tb.y), IM_COL32(255, 79, 94, 80));
          DL()->PushClipRect(ImVec2(x0, ta.y), ImVec2(x1, tb.y), true); for (float hx = x0 - (tb.y - ta.y); hx < x1; hx += 7) DL()->AddLine(ImVec2(hx, tb.y), ImVec2(hx + (tb.y - ta.y), ta.y), IM_COL32(255, 79, 94, 200), 2); DL()->PopClipRect(); } }
      // метки A–B — красная пунктирная рамка
      double& mA = clipMarkA(K); double& mB = clipMarkB(K);
      if (canTrim && mA >= 0) { const double s0 = mB >= 0 ? std::min(mA, mB) : mA, e0 = mB >= 0 ? std::max(mA, mB) : mA; const float x0 = X(s0), x1 = std::max(x0 + 2, X(e0)); const float y0 = ta.y - 3, y1 = tb.y + 3;
        DL()->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), IM_COL32(255, 79, 94, 36)); const ImU32 rc = IM_COL32(255, 79, 94, 255);
        for (float dx = x0; dx < x1; dx += 6) { DL()->AddLine(ImVec2(dx, y0), ImVec2(std::min(x1, dx + 3), y0), rc); DL()->AddLine(ImVec2(dx, y1), ImVec2(std::min(x1, dx + 3), y1), rc); }
        for (float dy = y0; dy < y1; dy += 5) { DL()->AddLine(ImVec2(x0, dy), ImVec2(x0, std::min(y1, dy + 3)), rc); DL()->AddLine(ImVec2(x1, dy), ImVec2(x1, std::min(y1, dy + 3)), rc); }
        text(ImVec2(x0 - 6, y1 + 1), ImVec2(x0 + 6, y1 + 12), "A", F.f11b, rc, 1); if (mB >= 0) text(ImVec2(x1 - 6, y1 + 1), ImVec2(x1 + 6, y1 + 12), "B", F.f11b, rc, 1); }
      // мышь: у треугольников — начало/конец, остальное — перемотка (и в эфире, и в превью)
      const float mx = ImGui::GetIO().MousePos.x, my = ImGui::GetIO().MousePos.y;
      auto setIn = [&](double v) { K.trim.inS = std::max(0.0, std::min(outS - 0.04, v)); if (K.trim.inS <= 1e-4) K.trim.inS = 0; };
      auto setOut = [&](double v) { v = std::max(inS + 0.04, std::min(full, v)); K.trim.outS = v >= full - 1e-4 ? 0 : v; };
      ImGui::SetCursorScreenPos(ImVec2(ta.x - 8, a.y + 2)); ImGui::SetNextItemAllowOverlap(); ImGui::InvisibleButton("trbar", ImVec2(W + 16, b.y - a.y - 4), ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
      const bool barHov = ImGui::IsItemHovered(); static double menuT = 0; if (ImGui::IsItemClicked(1)) { menuT = TT(mx); ImGui::OpenPopup("trm"); }
      auto nearH = [&](int e) { const float x = X(e ? outS : inS); return canTrim && std::fabs(mx - x) <= 8 && my >= tb.y - 4; };
      if (ImGui::IsItemActivated()) { drag = 3; if (nearH(0) && (!nearH(1) || std::fabs(mx - X(inS)) <= std::fabs(mx - X(outS)))) drag = 1; else if (nearH(1)) drag = 2; }
      if (ImGui::IsItemActive() && ImGui::IsMouseDown(0)) { const double v = TT(mx); if (drag == 1) { setIn(v); seekTo(K.trim.inS); } else if (drag == 2) { setOut(v); seekTo(K.trim.outS > 0 ? K.trim.outS : full); } else if (drag == 3) seekTo(v); }
      if (ImGui::IsItemDeactivated()) drag = 0;
      A.scrubId = ImGui::IsItemActive() && drag ? pid : (A.scrubId == pid ? 0 : A.scrubId);  // держишь ползунок — клип стоит на этом кадре (и звук молчит), отпустил — играет дальше, как в Resolume
      const int hotH = drag == 1 || drag == 2 ? drag - 1 : (barHov && nearH(0)) ? 0 : (barHov && nearH(1)) ? 1 : -1;
      if (hotH >= 0) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
      if (barHov && !drag) ImGui::SetTooltip("%s · %s", trFmt(TT(mx)).c_str(), canTrim ? "щелчок — перемотка; треугольники снизу — начало и конец; правый — меню" : "щелчок — перемотка");
      // зелёные треугольники начала и конца (как в Resolume) — под шкалой, остриём вверх
      if (canTrim) for (int e = 0; e < 2; e++) { const float x = X(e ? outS : inS); const ImU32 hc = hotH == e ? GRNH : GRN;
        DL()->AddTriangleFilled(ImVec2(x, tb.y), ImVec2(x - 7, tb.y + 9), ImVec2(x + 7, tb.y + 9), hc); DL()->AddLine(ImVec2(x, ta.y), ImVec2(x, tb.y), hc, 1.5f); }
      // зелёный ползунок места сверху (как в Resolume)
      { const float px = X(clipCur(K)); const float py = ta.y - 4; DL()->AddRectFilled(ImVec2(px - 7, py - 16), ImVec2(px + 7, py - 6), drag == 3 ? GRNH : GRN, 2);
        DL()->AddTriangleFilled(ImVec2(px - 7, py - 6), ImVec2(px + 7, py - 6), ImVec2(px, py), drag == 3 ? GRNH : GRN); DL()->AddLine(ImVec2(px, py), ImVec2(px, tb.y), IM_COL32(255, 255, 255, 150)); }
      text(ImVec2(b.x - 140, a.y + 1), ImVec2(b.x - 14, a.y + 13), trFmt(clipCur(K)).c_str(), F.f11, C(0x8a8a8a), 2);
      if (ui::MenuSt ms; ImGui::BeginPopup("trm")) { char h[48]; snprintf(h, sizeof h, "Время %s", trFmt(menuT).c_str()); ui::mHead(h);
        if (ui::mItem("Начало здесь", "I", false, canTrim ? nullptr : "только у видео")) setIn(menuT);
        if (ui::mItem("Конец здесь", "O", false, canTrim ? nullptr : "только у видео")) setOut(menuT);
        ImGui::Separator(); if (ui::mItem("Метка A здесь", "A", false, canTrim ? nullptr : "только у видео")) { mA = menuT; if (mB >= 0 && std::fabs(mB - mA) < 1e-3) mB = -1; }
        if (ui::mItem("Метка B здесь", "B", false, canTrim ? nullptr : "только у видео")) { mB = menuT; if (mA < 0) mA = 0; }
        if (ui::mItem("Вырезать A–B", "X", false, canTrim && mA >= 0 && mB >= 0 ? nullptr : "сначала метки A и B")) clipCutAB(K);
        ImGui::Separator(); if (ui::mItem("Убрать вырезы", nullptr, false, K.trim.cuts.empty() ? "вырезов нет" : nullptr)) K.trim.cuts.clear();
        if (ui::mItem("Сбросить обрезку", nullptr, false, K.trim.on() || mA >= 0 ? nullptr : "обрезки нет")) { K.trim = ms::Trim(); mA = mB = -1; } ImGui::EndPopup(); }
      // строка под шкалой: ◀ ❚❚ ▶ · ⇤ ⇥ · A B ✂ · петля и стиль запуска (как в Resolume, обрезка — сразу под шкалой)
      { ImVec2 a2, b2; pp::rowRect(32, a2, b2); rowBgT(a2, b2);
        BtnStyle s; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = 0xdddddd; s.f = F.f12; s.r = 2; s.onBg = pp::RAC; s.onFg = 0x0b0b0b;
        if (button("rv", ImVec2(a2.x + 10, a2.y + 3), ImVec2(28, 25), "◀", s, K.dir < 0)) K.dir = -1;
        if (button("pa", ImVec2(a2.x + 41, a2.y + 3), ImVec2(36, 25), "❚❚", s, K.dir == 0)) K.dir = 0;
        if (button("fw", ImVec2(a2.x + 80, a2.y + 3), ImVec2(28, 25), "▶", s, K.dir > 0)) K.dir = 1;
        const float w2 = std::min(118.f, (b2.x - a2.x) * 0.2f); float x = a2.x + 120; const float xMax = b2.x - 10 - w2 * 2 - 8;
        if (canTrim) { BtnStyle t; t.bg = 0x1b1f26; t.bd = 0x2a2f38; t.fg = 0xd0d6dd; t.f = F.f12; t.r = 3;
          auto bt = [&](const char* id, const char* lb, float w, const BtnStyle& st, const char* tip) { if (x + w > xMax) return false; const bool r = button(id, ImVec2(x, a2.y + 4), ImVec2(w, 24), lb, st); if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip); x += w + 3; return r; };
          if (bt("tIn", "⇤", 26, t, "Начало клипа = текущее место (I)")) setIn(clipCur(K));
          if (bt("tOut", "⇥", 26, t, "Конец клипа = текущее место (O)")) setOut(clipCur(K));
          x += 6; BtnStyle ra = t; if (mA >= 0) { ra.bd = 0xff4f5e; ra.fg = 0xff4f5e; } BtnStyle rb = t; if (mB >= 0) { rb.bd = 0xff4f5e; rb.fg = 0xff4f5e; }
          if (bt("tA", "A", 24, ra, "Метка A — начало лишнего куска (A)")) { mA = clipCur(K); if (mB >= 0 && std::fabs(mB - mA) < 1e-3) mB = -1; }
          if (bt("tB", "B", 24, rb, "Метка B — конец лишнего куска (B)")) { mB = clipCur(K); if (mA < 0) mA = 0; }
          BtnStyle rc = t; rc.bd = 0x6b2730; rc.fg = 0xffb3ba; if (bt("tCut", "✂", 28, rc, "Вырезать кусок A–B из середины (X)")) clipCutAB(K);
          if (K.trim.on() || mA >= 0) { if (bt("tRs", "⟲", 24, t, "Сбросить обрезку и метки")) { K.trim = ms::Trim(); mA = mB = -1; } } }
        if (selectBox("loop", ImVec2(b2.x - 10 - w2 * 2 - 4, a2.y + 2), ImVec2(w2, 28), kLoopN[std::max(0, std::min(3, K.loop))], F.f12, 0xFFFFFFFF, 0xFFFFFFFF, 0xdddddd)) ImGui::OpenPopup("loopp");
        if (ImGui::BeginPopup("loopp")) { for (int j = 0; j < 4; j++) { const int i = kLoopOrd[j]; if (ImGui::MenuItem(kLoopN[i], nullptr, K.loop == i)) K.loop = i; } ImGui::EndPopup(); }
        if (ImGui::BeginPopup("trigp")) { for (int i = 0; i < 3; i++) if (ImGui::MenuItem(kTrigN[i], nullptr, K.trig == i)) K.trig = i; ImGui::EndPopup(); }  // стиль запуска (как в 1.0.x)
        if (selectBox("mode", ImVec2(b2.x - 10 - w2, a2.y + 2), ImVec2(w2, 28), kTrigN[std::max(0, std::min(2, K.trig))], F.f12, 0xFFFFFFFF, 0xFFFFFFFF, 0xdddddd)) ImGui::OpenPopup("trigp");
        ImGui::SetCursorScreenPos(ImVec2(a2.x, b2.y)); }
      // числа — только когда клип обрезан или стоят метки: «Начало … Конец … → длина», вырезы «✂ 1 с–по ▶ ✕»
      if (canTrim && (K.trim.on() || mA >= 0)) {
        const float maxX0 = a.x + (b.x - a.x); float cx0 = a.x + 10; int rows = 1; { float cx = cx0 + 300 + 10; for (size_t k = 0; k < K.trim.cuts.size(); k++) { if (cx + 250 > maxX0 - 8) { cx = cx0; rows++; } cx += 260; } }
        ImVec2 a3, b3; pp::rowRect(6 + 26 * float(rows), a3, b3); DL()->AddRectFilled(a3, b3, C(pp::RROW));
        float cx = a3.x + 10, cy = a3.y + 3; const float maxX = b3.x - 8;
        auto timeBox = [&](const char* id, double v, std::function<void(double)> set) { char bf[24]; snprintf(bf, sizeof bf, "%s", trFmt(v).c_str()); ImGui::SetCursorScreenPos(ImVec2(cx, cy + 1)); ImGui::SetNextItemWidth(66);
          ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(3, 2)); ImGui::PushFont(F.mono11, F.mono11->LegacySize);
          if (ImGui::InputText(id, bf, sizeof bf, ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll)) { const double t2 = parseTime(bf); if (t2 >= 0) set(std::min(full, t2)); }
          ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor(); cx += 70; };
        auto lbl = [&](const char* s2, uint32_t col) { const float w = textSize(F.f12, s2).x; text(ImVec2(cx, cy), ImVec2(cx + w + 2, cy + 20), s2, F.f12, C(col), 0); cx += w + 6; };
        { char kl[32]; snprintf(kl, sizeof kl, "→ %s", trFmt(trimKept(K, full)).c_str()); const float w = 300;
          DL()->AddRectFilled(ImVec2(cx - 4, cy - 1), ImVec2(cx + w, cy + 21), IM_COL32(0x12, 0x1d, 0x2e, 255), 11); DL()->AddRect(ImVec2(cx - 4, cy - 1), ImVec2(cx + w, cy + 21), IM_COL32(0x2b, 0x5f, 0xd0, 255), 11);
          const float c0 = cx; lbl("Начало", 0xc6dcf5); timeBox("##tin", inS, [&](double v) { setIn(v); }); lbl("Конец", 0xc6dcf5); timeBox("##tout", outS, [&](double v) { setOut(v); }); lbl(kl, 0x8a94a4); cx = c0 + w + 10; }
        int del = -1; for (size_t k = 0; k < K.trim.cuts.size(); k++) { auto& c2 = K.trim.cuts[k]; const float w = 250; if (cx + w > maxX) { cx = a3.x + 10; cy += 26; }
          ImGui::PushID(int(k) + 9300); DL()->AddRectFilled(ImVec2(cx - 4, cy - 1), ImVec2(cx + w, cy + 21), IM_COL32(0x2a, 0x14, 0x18, 255), 11); DL()->AddRect(ImVec2(cx - 4, cy - 1), ImVec2(cx + w, cy + 21), IM_COL32(0x6b, 0x27, 0x30, 255), 11);
          const float c0 = cx; char nm[16]; snprintf(nm, sizeof nm, "✂ %d", int(k) + 1); lbl(nm, 0xffc4ca);
          timeBox("##cs", c2.first, [&](double v) { c2.first = std::min(v, c2.second - 0.04); }); lbl("–", 0xffc4ca); timeBox("##ce", c2.second, [&](double v) { c2.second = std::max(v, c2.first + 0.04); });
          BtnStyle cb; cb.bg = 0xFFFFFFFF; cb.bd = 0xFFFFFFFF; cb.fg = 0xffc4ca; cb.f = F.f12;
          if (button("go", ImVec2(cx, cy), ImVec2(20, 20), "▶", cb)) seekTo(std::max(0.0, c2.first - 1)); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Перейти к вырезу");
          if (button("rm", ImVec2(cx + 22, cy), ImVec2(20, 20), "✕", cb)) del = int(k); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Вернуть этот кусок");
          ImGui::PopID(); cx = c0 + w + 10; }
        if (del >= 0) K.trim.cuts.erase(K.trim.cuts.begin() + del);
        ImGui::SetCursorScreenPos(ImVec2(a3.x, b3.y)); }
      // клавиши, когда мышь над панелью «Клип»: I, O, A, B, X
      gClipHover = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
      if (canTrim && gClipHover && !ImGui::GetIO().WantTextInput && !ImGui::GetIO().KeyCtrl) {
        if (ImGui::IsKeyPressed(ImGuiKey_I, false)) setIn(clipCur(K)); if (ImGui::IsKeyPressed(ImGuiKey_O, false)) setOut(clipCur(K));
        if (ImGui::IsKeyPressed(ImGuiKey_A, false)) { mA = clipCur(K); if (mB >= 0 && std::fabs(mB - mA) < 1e-3) mB = -1; }
        if (ImGui::IsKeyPressed(ImGuiKey_B, false)) { mB = clipCur(K); if (mA < 0) mA = 0; }
        if (ImGui::IsKeyPressed(ImGuiKey_X, false)) clipCutAB(K); } }
    // строку «Точки 1–6» убрали по просьбе (данные в файле остаются, ничего не ломается)
    if (K.tmode == 0) {  // таймлайн: скорость и длительность прохода
      pp::slider("Скорость", &K.speed, 0, 4);
      { double dur = m && !m->img ? m->dur : K.len; if (m && !m->img && m->dur > 0 && K.trim.on()) { const double i0 = std::max(0.0, K.trim.inS), o0 = K.trim.outS > 0 ? std::min(m->dur, K.trim.outS) : m->dur; double cutL = 0; for (auto& c2 : K.trim.cuts) cutL += std::max(0.0, std::min(o0, c2.second) - std::max(i0, c2.first)); dur = std::max(0.04, o0 - i0 - cutL); }  // как Resolume: длина участка A–Б
        float d = float(dur / std::max(0.01f, K.speed)); int ex = -1;
        if (pp::number("Длительность", &d, 0.1f, 0.05f, 36000, "%.2f с", false, {"/2", "×2"}, &ex)) K.speed = float(dur / std::max(0.05f, d));
        if (ex == 0) K.speed *= 2; else if (ex == 1) K.speed /= 2; } }
    else if (K.tmode == 1) {  // BPM-синхро: клип растягивается на N ударов
      float bt = float(K.beats); int ex = -1; if (pp::number("Удары", &bt, 1, 1, 4096, "%.0f", false, {"/2", "×2"}, &ex)) K.beats = std::max(1, int(bt + .5f));
      if (ex == 0) K.beats = std::max(1, (K.beats + 1) / 2); else if (ex == 1) K.beats = std::min(4096, K.beats * 2);
      char nt[96]; snprintf(nt, sizeof nt, "Клип растягивается на %d ударов при %.0f BPM.", K.beats, A.cmp.bpm); pp::note(nt); }
    if (isGen || (m && m->img)) pp::number("Цикл, с", &K.len, 1, 0.1f, 3600, "%g");
    // обрезка: начало, конец и вырезы — строкой чисел под шкалой (как в VLP)
  }
  if (K.tmode == 2 && !isNdi && pp::section("tco", "Ведёт таймкод")) {  // кадр клипа идёт за таймкодом
    ImVec2 a, b; pp::rowRect(pp::RH, a, b); rowBgT(a, b); pp::label(a, b, "Начало клипа");
    char buf[32]; snprintf(buf, sizeof buf, "%s", K.tco.c_str()); ImGui::SetCursorScreenPos(ImVec2(a.x + pp::LW, a.y + 1)); ImGui::SetNextItemWidth(104);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 3)); ImGui::PushFont(F.mono11, F.mono11->LegacySize);
    if (ImGui::InputText("##tco", buf, sizeof buf)) { K.tco = buf; if (K.tcLink) K.tcv = K.tco; } ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor();  // «одинаковые» — меняются вместе, «разные» — каждое своё
    BtnStyle t; t.bg = 0xFFFFFFFF; t.bd = 0xFFFFFFFF; t.fg = pp::RLAB; t.f = F.f13;
    if (button("curo", ImVec2(a.x + pp::LW + 108, a.y + 1), ImVec2(66, 22), "текущий", t)) { K.tco = tcStr(tcNow()); if (K.tcLink) K.tcv = K.tco; }
    tcLinkBtn(K, ImVec2(a.x + pp::LW + 178, a.y + 1), "lko", true);
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
    { float tl = float(K.tcTol); pp::nextDef = 2; if (pp::number("Допуск, кадров", &tl, 1, 1, 250, "%.0f")) K.tcTol = std::max(1, int(tl + .5f)); }
    { static const char* fm[] = {"Клип стоит", "Клип идёт дальше"}; int f = K.tcFree ? 1 : 0; if (pp::select("ТС пропал", &f, fm, 2)) K.tcFree = f == 1; }
    pp::note("До времени начала клипа не видно. ТС идёт — клип идёт, стоит — клип стоит на его кадре.");
    pp::note("Допуск — сколько кадров ТС может пропасть, а клип не встанет. «Идёт дальше» — ТС начался и пропал, клип играет сам."); }
  if (pp::section("tcs", "Запуск по таймкоду")) {
    pp::check("Включить", &K.tcOn);
    ImVec2 a, b; pp::rowRect(pp::RH, a, b); rowBgT(a, b); pp::label(a, b, "Таймкод");
    char buf[32]; snprintf(buf, sizeof buf, "%s", K.tcv.c_str()); ImGui::SetCursorScreenPos(ImVec2(a.x + pp::LW, a.y + 1)); ImGui::SetNextItemWidth(104);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 3)); ImGui::PushFont(F.mono11, F.mono11->LegacySize);
    if (ImGui::InputText("##tc", buf, sizeof buf)) { K.tcv = buf; if (K.tcLink) K.tco = K.tcv; } ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor();
    BtnStyle t; t.bg = 0xFFFFFFFF; t.bd = 0xFFFFFFFF; t.fg = pp::RLAB; t.f = F.f13;
    if (button("cur", ImVec2(a.x + pp::LW + 108, a.y + 1), ImVec2(66, 22), "текущий", t)) { K.tcv = tcStr(tcNow()); if (K.tcLink) K.tco = K.tcv; }
    if (K.tmode == 2) tcLinkBtn(K, ImVec2(a.x + pp::LW + 178, a.y + 1), "lkv", false);
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  if (VW.ap && pp::section("aps", "Автопилот")) { pp::select("Действие", &K.ap, kApN, 8); float n = float(K.aploops); if (pp::number("Повторов", &n, 1, 1, 999)) K.aploops = int(n);
    if (K.ap == 5) { std::vector<std::string> nm{"— выбери —"}; std::vector<int> ci{-1}; for (int c = 0; c < COLS; c++) { const Clip& o = L.cell(c); if (o.empty() || c == A.selC) continue; nm.push_back(std::to_string(c + 1) + ". " + ui::clipName(o)); ci.push_back(c); }
      std::vector<const char*> op; for (auto& x : nm) op.push_back(x.c_str()); int k = int(std::find(ci.begin(), ci.end(), K.apt) - ci.begin()); if (k >= (int)ci.size()) k = 0;
      if (pp::select("Клип", &k, op.data(), (int)op.size())) K.apt = ci[size_t(k)]; } }
  if (pp::section("trs", "Переход")) {  // как в Resolume: вид перехода и длительность; «Решает слой» — берутся из слоя
    std::vector<const char*> op = {"Решает слой", "Резкий"}; for (int k = 0; k < kTrKindN; k++) op.push_back(kTrKind[k]);
    int sel = K.trans == 0 ? 0 : K.trans == 2 ? 1 : 2 + std::max(0, K.ctk);
    if (pp::select("Вид", &sel, op.data(), (int)op.size())) { if (sel == 0) { K.trans = 0; K.ctk = -1; } else if (sel == 1) { K.trans = 2; K.ctk = -1; } else { K.trans = 1; K.ctk = sel - 2; } }
    const bool ld = K.ctd < 0; float d = ld ? L.tdur : K.ctd; int ex = -1; const ImVec2 r0 = ImGui::GetCursorScreenPos();
    if (pp::number("Длительность", &d, 0.1f, 0, 60, "%.2f с", false, {"/2", "×2"}, &ex) && !ld) K.ctd = std::max(0.f, d);
    if (ex >= 0) { K.ctd = std::max(0.f, ex == 0 ? d / 2 : d * 2); }
    { const ImVec2 cb(r0.x + pp::W() - 126, r0.y + (pp::RH - 18) / 2 - 1); ImGui::SetCursorScreenPos(cb); ImGui::PushID("ctdl"); if (ImGui::InvisibleButton("##ld", ImVec2(122, pp::RH - 10))) K.ctd = ld ? L.tdur : -1; const bool hv = ImGui::IsItemHovered(); ImGui::PopID();
      const ImVec2 b0(cb.x, cb.y + 2), b1(cb.x + 13, cb.y + 15); DL()->AddRectFilled(b0, b1, C(ld ? 0x4a90e8 : 0x1b1f26), 2); DL()->AddRect(b0, b1, C(hv ? 0x6aaeff : 0x3a4250), 2);
      if (ld) { DL()->AddLine(ImVec2(b0.x + 3, b0.y + 7), ImVec2(b0.x + 6, b0.y + 10), C(0xffffff), 2); DL()->AddLine(ImVec2(b0.x + 6, b0.y + 10), ImVec2(b0.x + 11, b0.y + 3), C(0xffffff), 2); }
      text(ImVec2(b1.x + 6, cb.y), ImVec2(cb.x + 122, cb.y + 18), "Решает слой", F.f12, C(ld ? 0xdddddd : 0x999999), 0); }
    ImGui::SetCursorScreenPos(ImVec2(r0.x, r0.y + pp::RH)); }
  if (m && m->audio && !K.noA) {  // звук — сверху, как в Resolume (блок того же вида, что видео); ✕ — убрать звук, пока клип не положат из папки заново
    ImVec2 a, b; pp::rowRect(58, a, b); DL()->AddRectFilled(a, b, C(0x3a1f2b)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(0x000000));
    ImGuiStorage* stg = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID("audb"); bool open = stg->GetBool(key, true);
    ImGui::SetCursorScreenPos(a); if (ImGui::InvisibleButton("##audb", ImVec2(std::max(40.f, std::min((b.x - a.x) * 0.7f, b.x - a.x - 100)), 58))) { open = !open; stg->SetBool(key, open); }
    const float cx = a.x + 13, cy = (a.y + b.y) / 2; if (open) DL()->AddTriangleFilled(ImVec2(cx - 5, cy - 3), ImVec2(cx + 5, cy - 3), ImVec2(cx, cy + 3), C(0xf3d3e3)); else DL()->AddTriangleFilled(ImVec2(cx - 2, cy - 5), ImVec2(cx - 2, cy + 5), ImVec2(cx + 4, cy), C(0xf3d3e3));
    const ImVec2 th(a.x + 26, a.y + 9), th2(th.x + 72, th.y + 40); DL()->AddRectFilled(th, th2, C(0x1a0c12)); DL()->AddRect(th, th2, C(0x5a3344)); auto wi = m->wav.empty() ? nullptr : wavInfo(*m);
    if (wi && wi->done && !wi->pk.empty()) { const int n = (int)wi->pk.size(); for (int x = 0; x < 72; x++) { const float v = wi->pk[size_t(x * n / 72)]; DL()->AddLine(ImVec2(th.x + x, (th.y + th2.y) / 2 - v * 18), ImVec2(th.x + x, (th.y + th2.y) / 2 + v * 18 + 1), IM_COL32(230, 130, 175, 255)); } }
    const std::string fnm = u8(m->path.substr(m->path.find_last_of(L"\\/") + 1)); text(ImVec2(th2.x + 9, a.y + 5), ImVec2(b.x - 40, a.y + 21), fnm.c_str(), F.f12, C(0xf0e4ea), 0);
    std::string inf = m->ainfo; if (inf.empty() && wi && wi->done && wi->sr > 0) { char t[64]; snprintf(t, sizeof t, "%.3f кГц, %s", wi->sr / 1000.0, wi->ch == 1 ? "моно" : wi->ch == 2 ? "стерео" : "многоканальный"); inf = t; for (auto& ch : inf) if (ch == '.') ch = ','; } if (inf.empty()) inf = "звук";
    text(ImVec2(th2.x + 9, a.y + 21), ImVec2(b.x - 40, a.y + 37), inf.c_str(), F.f11, C(0xe4b8cc), 0);
    { char fb[64]; const double d = m->dur; snprintf(fb, sizeof fb, "%02d:%02d:%02d.%03d, %.2f BPM", int(d / 3600), int(d / 60) % 60, int(d) % 60, int((d - std::floor(d)) * 1000), A.cmp.bpm); text(ImVec2(th2.x + 9, a.y + 37), ImVec2(b.x - 40, a.y + 53), fb, F.mono11, C(0xe4b8cc), 0); }
    BtnStyle x; x.bg = 0xFFFFFFFF; x.bd = 0xFFFFFFFF; x.fg = 0xffffff; x.f = F.f15; if (button("audx", ImVec2(b.x - 32, a.y + 4), ImVec2(26, 20), "✕", x)) K.noA = true;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Убрать звук из этого клипа (вернуть — положить файл из папки заново)");
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); if (open && !K.noA) { volRow(&K.vol); panRow(&K.pan); } }
  // источник (.srcb): синий заголовок с картинкой, имя, тип; ⤢ ✕ и RGBA
  if (gFitScroll) { ImGui::SetScrollHereY(0.2f); gFitScroll = false; }  // проверка: прокрутить панель к блоку источника
  { ImVec2 a, b; pp::rowRect(58, a, b); DL()->AddRectFilled(a, b, C(pp::RGR)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(0x000000));
    ImGuiStorage* stg = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID("srcb"); bool open = stg->GetBool(key, true);
    ImGui::SetCursorScreenPos(a); if (ImGui::InvisibleButton("##srcb", ImVec2(std::max(40.f, std::min((b.x - a.x) * 0.7f, b.x - a.x - 100)), 58))) { open = !open; stg->SetBool(key, open); }
    const float cx = a.x + 13, cy = (a.y + b.y) / 2; if (open) DL()->AddTriangleFilled(ImVec2(cx - 5, cy - 3), ImVec2(cx + 5, cy - 3), ImVec2(cx, cy + 3), C(0xd3e3fa)); else DL()->AddTriangleFilled(ImVec2(cx - 2, cy - 5), ImVec2(cx - 2, cy + 5), ImVec2(cx + 4, cy), C(0xd3e3fa));
    // картинка — как в ячейке сетки, без искажения пропорций (поля — чёрные)
    const ImVec2 th(a.x + 26, a.y + 9), th2(th.x + 72, th.y + 40); DL()->AddRectFilled(th, th2, C(0x000000));
    { ID3D11ShaderResourceView* t = isGen ? genThumbSrv(K) : (m ? A.thumbTex(*m) : nullptr); const float sw = m && m->w > 0 ? float(m->w) : float(A.cmp.W), sh = m && m->h > 0 ? float(m->h) : float(A.cmp.H);
      const float bw = th2.x - th.x, bh = th2.y - th.y, k = std::min(bw / sw, bh / sh), w = sw * k, h = sh * k; const ImVec2 q0(th.x + (bw - w) / 2, th.y + (bh - h) / 2);
      if (t) DL()->AddImage((ImTextureID)(intptr_t)t, q0, ImVec2(q0.x + w, q0.y + h)); }
    const std::string nm = K.gen >= 0 ? std::string(m2::kGen[K.gen].n) : K.cgen >= 0 ? std::string(cg::kG[K.cgen].n) : m ? m->name : ui::clipName(K);
    text(ImVec2(th2.x + 9, a.y + 5), ImVec2(b.x - 100, a.y + 21), nm.c_str(), F.f12, C(0xe9e9e9), 0);
    std::string info; char fb[64];
    if (isGen) info = "генератор"; else if (isNdi) info = "приём NDI"; else if (m) { snprintf(fb, sizeof fb, "%dx%d", m->w, m->h); info = (m->img ? "картинка " : "") + (m->vinfo.empty() ? m->codec : m->vinfo) + ", " + fb; if (!m->img) { snprintf(fb, sizeof fb, ", %.2f Fps", m->fps); for (char* c = fb; *c; c++) if (*c == '.') *c = ','; info += fb; } }
    text(ImVec2(th2.x + 9, a.y + 21), ImVec2(b.x - 100, a.y + 37), info.c_str(), F.f11, C(0xb8c9e4), 0);
    if (m && !m->img && m->dur > 0) { const double d = m->dur; snprintf(fb, sizeof fb, "%02d:%02d:%02d.%03d", int(d / 3600), int(d / 60) % 60, int(d) % 60, int((d - std::floor(d)) * 1000)); text(ImVec2(th2.x + 9, a.y + 37), ImVec2(b.x - 100, a.y + 53), fb, F.mono11, C(0xb8c9e4), 0); }
    BtnStyle x; x.bg = 0xFFFFFFFF; x.bd = 0xFFFFFFFF; x.fg = 0xffffff; x.f = F.f15;
    gFitBtn = ImRect(ImVec2(b.x - 66, a.y + 4), ImVec2(b.x - 40, a.y + 24));  // для проверок
    button("fit", ImVec2(b.x - 66, a.y + 4), ImVec2(26, 20), "⤢", x);
    const bool fitHov = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseHoveringRect(gFitBtn.Min, gFitBtn.Max);  // щелчок ловим по прямоугольнику: кнопку перекрывал заголовок блока
    if (ImGui::IsMouseHoveringRect(gFitBtn.Min, gFitBtn.Max, false)) { char d[160]; snprintf(d, sizeof d, "кадр %d: окно %d, в рамке %d, нажата %d, наведён %s", ImGui::GetFrameCount(), ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem), ImGui::IsMouseHoveringRect(gFitBtn.Min, gFitBtn.Max), ImGui::IsMouseClicked(0), GImGui->HoveredWindow ? GImGui->HoveredWindow->Name : "-"); if (ImGui::IsMouseDown(0) || gFitDbg.empty()) gFitDbg = d; }  // для проверки
    if (fitHov && ImGui::IsMouseClicked(0)) {  // как раньше: щелчок — следующий режим по кругу; правый — окно режимов
      static const int cyc[] = {4, 5, 2, 3}; static const char* cn[] = {"Вписать по горизонтали", "Вписать по вертикали", "Растянуть", "Реальный размер"}; int i = -1; for (int k = 0; k < 4; k++) if (!fitManual(K) && K.fit == cyc[k]) i = k;
      i = (i + 1) % 4; K.fit = cyc[i]; K.xf.scw = K.xf.sch = 1; float bw, bh, nw, nh; fitBox(K, L, m.get(), bw, bh, nw, nh); char t[96]; snprintf(t, sizeof t, "Размер клипа: %s — %.0f×%.0f", cn[i], bw, bh); A.status = t; }
    if (fitHov && ImGui::IsMouseClicked(1)) ImGui::OpenPopup("fitm");
    if (fitHov) ImGui::SetTooltip("Размер клипа: %s\nЩелчок — следующий режим, правый — все режимы", fitLabel(K, L).c_str());
    fitMenu(K, L, m.get());
    if (button("del", ImVec2(b.x - 32, a.y + 4), ImVec2(26, 20), "✕", x)) { if (live) A.stopLayer(A.selL); K = Clip(); end(); return; }
    const char* ch[4] = {"R", "G", "B", "A"}; static const char* chT[4] = {"Красный канал", "Зелёный канал", "Синий канал", "Прозрачность (альфа) клипа"};
    for (int i = 0; i < 4; i++) { BtnStyle r; r.f = F.f12b; r.r = 2; r.bg = K.chm[i] ? 0x4a90e8 : 0x22262e; r.bd = K.chm[i] ? 0x4a90e8 : 0x3a4250; r.fg = K.chm[i] ? 0xffffff : 0x8a93a0; char bid[8]; snprintf(bid, sizeof bid, "ch%d", i);
      if (button(bid, ImVec2(b.x - 92 + i * 22, a.y + 32), ImVec2(20, 20), ch[i], r)) K.chm[i] = !K.chm[i];  // каналы R G B и прозрачность — как в Resolume
      if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s: %s\nЩелчок — %s", chT[i], K.chm[i] ? "включён" : "выключен", K.chm[i] ? "выключить" : "включить"); }
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
    if (open) {
      pp::slider("Прозрачность", &K.op, 0, 1);
      { float bw, bh, nw, nh; fitBox(K, L, m.get(), bw, bh, nw, nh); float w = std::round(bw * K.xf.scw), h = std::round(bh * K.xf.sch);
        pp::nextDef = std::round(bw); if (pp::number("Ширина", &w, 1, 1, 16384)) K.xf.scw = w / bw;
        pp::nextDef = std::round(bh); if (pp::number("Высота", &h, 1, 1, 16384)) K.xf.sch = h / bh; }
      pp::select("Наложение", &K.blend, kBlendClip, kBlendN + 1);
      if (K.gen >= 0) { pp::AnScope ag(&K.an, "g:"); params(m2::kGen[K.gen].par, m2::kGen[K.gen].np, K.gv); }
      if (K.rtr >= 0) routerRows(K);
      if (!K.cam.empty()) camRows(K);
      if (K.cgen == cg::MASK) maskRows(K); else if (K.cgen >= 0) { pp::AnScope ag(&K.an, "g:"); params(cg::kG[K.cgen].par, cg::kG[K.cgen].np, K.gv, &K.gtx); }
    }
  }
  xform("cltrf", K.xf, 0, 0, &K.fit);
  fxChain("cfx", K.fx);
  dropHint("Перетащи сюда эффект, видео или источник");
  if (resetBtn("clrst", "Все параметры клипа — в исходные: прозрачность, скорость, звук, размер, наложение, переход, трансформация, эффекты.\nФайл, обрезка и таймкод остаются.")) resetClip(K);
  end();
  acceptFx(K.fx);
}

// ───────── Слой ─────────
inline void layer() {
  begin("Слой"); pp::AnScope as0(&A.layers[size_t(std::max(0, std::min((int)A.layers.size() - 1, A.selL)))].an, "", "l" + std::to_string(std::max(0, A.selL)));
  if (A.selL < 0 || A.selL >= (int)A.layers.size()) { dropHint("Выберите слой"); end(); return; }
  Layer& L = A.layers[A.selL];
  { ImVec2 a, b; pp::rowRect(42, a, b); char buf[128]; snprintf(buf, sizeof buf, "%s", L.name.c_str());
    ImGui::SetCursorScreenPos(ImVec2(a.x + 8, a.y + 8)); ImGui::SetNextItemWidth((b.x - a.x) * 0.6f); ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x0c0c0c)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 5)); ImGui::PushFont(F.f13b, F.f13b->LegacySize);
    if (ImGui::InputText("##lname", buf, sizeof buf)) L.name = buf; ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  if (Group* G = grpById(L.grp)) { pp::AnScope ag(nullptr, "", "-"); if (pp::section("lgrp", ("Группа «" + G->name + "»").c_str())) {  // свойства группы слоя (как панель Group в Resolume)
      if (pp::textField("Имя группы", G->name) && G->name.empty()) G->name = "Группа";
      pp::slider("Мастер", &G->mst, 0, 1); pp::slider("Прозрачность", &G->op, 0, 1); pp::select("Наложение", &G->blend, kBlend, kBlendN);
      pp::check("Скрыть (Bypass)", &G->byp); pp::check("Соло", &G->solo); pp::check("Игнорировать запуск колонкой", &G->igncol); pp::check("Заблокировать", &G->lock);
      char t[96]; snprintf(t, sizeof t, "Слоёв в группе: %d", (int)A.grpLayers(G->id).size()); pp::note(t); } }
  if (VW.ap && pp::section("lap", "Автопилот")) {
    apDirRow(L.apDir);
    { ImVec2 a, b; pp::rowRect(pp::RH, a, b); rowBgT(a, b); pp::label(a, b, "Длительность"); text(ImVec2(a.x + pp::LW, a.y), b, "Транспорт клипа", F.f12, C(pp::RVAL), 0, 6); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
    float n = float(L.apLoops); if (pp::number("Повторов клипа", &n, 1, 1, 999)) L.apLoops = int(n);
    pp::check("Цикл", &L.apLoop);
  }
  if (pp::section("ls", "Слой")) {
    pp::slider("Мастер", &L.mst, 0, 1);
    static const char* mk[] = {"Нет", "По альфе", "По яркости", "По яркости, инверсия"}; pp::select("Режим маски", &L.maskMode, mk, 4);
    static const char* xf[] = {"Нет", "A", "B"}; pp::select("Кроссфейдер", &L.xab, xf, 3);
  }
  if (pp::section("lau", "Аудио")) { volRow(&L.vol); panRow(&L.pan); }
  if (pp::section("lvi", "Видео")) {
    pp::select("Наложение", &L.blend, kBlend, kBlendN); pp::slider("Прозрачность", &L.op, 0, 1);
    static const char* as[] = {"Заполнить", "Вписать", "Растянуть"}; pp::select("Авторазмер", &L.autosize, as, 3);
  }
  if (pp::section("ltr", "Переход")) { static const char* tr[] = {"Плавный", "Резкий"}; int k = L.trans == 1 ? 0 : 1; if (pp::select("Тип", &k, tr, 2)) L.trans = k == 0 ? 1 : 0; if (L.trans == 1) { pp::select("Вид", &L.tkind, kTrKind, kTrKindN); pp::select("Кривая", &L.tcurve, kTrCurve, kTrCurveN);
      if (L.tkind == kTrBumper) { ImVec2 a, b; pp::rowRect(pp::RH, a, b); rowBgT(a, b); pp::label(a, b, "Заставка"); auto bm = L.bump.media >= 0 ? A.byId(L.bump.media) : nullptr;  // ролик поверх смены клипа (Video Bumper)
        text(ImVec2(a.x + pp::LW, a.y), ImVec2(b.x - 96, b.y), bm ? bm->name.c_str() : "не выбран", F.f12, C(bm ? pp::RVAL : 0x888888), 0, 6);
        BtnStyle bs; bs.bg = 0x262626; bs.bd = 0x3a3a3a; bs.fg = 0xdddddd; bs.f = F.f12; if (button("bmp", ImVec2(b.x - 90, a.y + 2), ImVec2(84, b.y - a.y - 4), "Выбрать…", bs)) { const std::wstring f = pickVideo(); if (!f.empty()) { L.bump = Clip(); L.bump.media = A.addFile(f); } }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Ролик-заставка: играет поверх, пока клипы меняются (смена — посередине). Длина ролика подгоняется под «Время, с». Лучше ролик с прозрачностью (DXV, HAP Alpha).");
        ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); } } pp::number("Время, с", &L.tdur, 0.1f, 0, 10, "%g"); }
  if (VW.bl && pp::section("lbl", "Beat Looper")) {
    ImVec2 a, b; pp::rowRect(28, a, b); rowBgT(a, b); const char* bl[] = {"Выкл", "¼", "½", "1", "2", "4", "8"}; float x = a.x + 6;
    for (int i = 0; i < 7; i++) { BtnStyle s; s.bg = 0x262626; s.bd = 0x333333; s.fg = pp::RLAB; s.f = F.f12; s.onBg = pp::RAC; s.onFg = 0x0b0b0b; const float w = i ? 30 : 44; char id[8]; snprintf(id, sizeof id, "bl%d", i);
      if (button(id, ImVec2(x, a.y + 3), ImVec2(w, 22), bl[i], s, L.beat == i)) L.beat = i; x += w + 4; }
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  xform("ltrf", L.xf, 0, 0);
  fxChain("lfx", L.fx);
  dropHint("Перетащи сюда эффект — на весь слой");
  if (resetBtn("lrst", "Все параметры слоя — в исходные: мастер, звук, наложение, переход, автопилот, трансформация, эффекты.\nИмя и клипы остаются.")) resetLayer(L);
  end();
  acceptFx(L.fx);
}

// ───────── Композиция ─────────
/** «Панель (Dashboard)» композиции, как в Resolume: 8 ручек; к ручке привязывают любой параметр (⚙ у параметра → «Панель»).
 *  Ручка — тянуть вверх/вниз (Shift — точнее), правый щелчок — 0; подсказка — что привязано. */
inline void dashboard() {
  ImVec2 a, b; pp::rowRect(78, a, b); pp::rowBg(a, b); const float w = (b.x - a.x - 8) / 8;
  for (int k = 0; k < 8; k++) { const ImVec2 c(a.x + 4 + w * k + w / 2, a.y + 28); const float R = std::min(18.f, w / 2 - 4); float& v = A.cmp.dash[k];
    ImGui::SetCursorScreenPos(ImVec2(c.x - R - 2, c.y - R - 2)); ImGui::PushID(k); ImGui::InvisibleButton("kn", ImVec2(2 * R + 4, 2 * R + 4));
    if (ImGui::IsItemActive()) { const float dy = -ImGui::GetIO().MouseDelta.y; v = std::max(0.f, std::min(1.f, v + dy * (ImGui::GetIO().KeyShift ? 0.0015f : 0.006f))); }
    if (ImGui::IsItemClicked(1)) v = 0;  // правый щелчок — по умолчанию
    const int nl = dashLinks(k); if (ImGui::IsItemHovered()) { std::string t = std::string(dashNm(k)) + " · " + std::to_string(int(v * 100 + .5f)) + " %"; t += nl ? "\n" + dashList(k) : "\nНичего не привязано: ⚙ у параметра → «Панель (Dashboard)»"; ImGui::SetTooltip("%s", t.c_str()); }
    ImDrawList* d = DL(); const float a0 = 3.14159f * 0.75f, a1 = 3.14159f * 2.25f; d->PathArcTo(c, R, a0, a1, 32); d->PathStroke(C(0x2a2f38), 0, 4.f);
    if (v > 0.002f) { d->PathArcTo(c, R, a0, a0 + (a1 - a0) * v, 32); d->PathStroke(C(nl ? 0x4a90e8 : 0x5a6270), 0, 4.f); }
    d->AddCircleFilled(c, R - 6, C(ImGui::IsItemActive() ? 0x2b3442 : 0x1e232b), 24); const float an = a0 + (a1 - a0) * v; d->AddLine(ImVec2(c.x + std::cos(an) * (R - 12), c.y + std::sin(an) * (R - 12)), ImVec2(c.x + std::cos(an) * (R - 6), c.y + std::sin(an) * (R - 6)), C(0xffffff), 2.f);
    char pv[16]; snprintf(pv, sizeof pv, "%d", int(v * 100 + .5f)); text(ImVec2(c.x - R, c.y - 8), ImVec2(c.x + R, c.y + 8), pv, F.f11, C(0xcfd5de), 1);
    text(ImVec2(c.x - w / 2 + 2, c.y + R + 4), ImVec2(c.x + w / 2 - 2, c.y + R + 22), dashNm(k), F.f11, C(nl ? 0xe8ecf3 : 0x8792a6), 1); ImGui::PopID(); }
  ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
  if (ui::MenuSt ms; ImGui::BeginPopup("dashm")) { ui::mHead("Панель (Dashboard)"); ImGui::PushFont(F.f13, F.f13->LegacySize);
    for (int k = 0; k < 8; k++) { ImGui::PushID(k); char nb[64]; snprintf(nb, sizeof nb, "%s", A.cmp.dashN[k].c_str()); ImGui::SetNextItemWidth(150); char hint[16]; snprintf(hint, sizeof hint, "Ручка %d", k + 1);
      if (ImGui::InputTextWithHint("##n", hint, nb, sizeof nb)) A.cmp.dashN[k] = nb; ImGui::SameLine(); const int nl = dashLinks(k); ImGui::TextDisabled(nl ? "привязано: %d" : "—", nl);
      if (nl) { ImGui::SameLine(); if (ImGui::SmallButton("снять")) dashUnlink(k); if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", dashList(k).c_str()); } ImGui::PopID(); }
    ImGui::Separator(); ImGui::TextDisabled("Привязать: ⚙ у любого параметра → «Панель (Dashboard)» → ручка"); ImGui::PopFont(); ImGui::EndPopup(); } }
inline void comp() {
  begin("Композиция"); pp::AnScope as0(&A.cmp.an, "", "s");
  { ImVec2 a, b; pp::rowRect(40, a, b); std::string nm = A.compPath.empty() ? "Без названия" : u8(A.compPath.substr(A.compPath.find_last_of(L"\\/") + 1)); { const size_t d = nm.rfind(".ms2"); if (d != std::string::npos) nm.resize(d); }
    char t[200]; snprintf(t, sizeof t, "%s (%d×%d)", nm.c_str(), A.cmp.W, A.cmp.H); text(ImVec2(a.x + 8, a.y), b, t, F.f13b, C(0xffffff), 0);
    BtnStyle g; g.bg = 0xFFFFFFFF; g.bd = 0xFFFFFFFF; g.fg = 0xdddddd; g.f = F.f15; if (button("cset", ImVec2(b.x - 34, a.y + 8), ImVec2(26, 24), "⚙", g)) ImGui::OpenPopup("csize");
    if (ImGui::BeginPopup("csize")) { ImGui::TextDisabled("Размер композиции"); const int pr[][2] = {{1920, 1080}, {3840, 2160}, {1280, 720}, {2560, 1440}, {1536, 768}, {1080, 1920}};
      for (auto& p : pr) { char s2[32]; snprintf(s2, sizeof s2, "%d × %d", p[0], p[1]); if (ImGui::MenuItem(s2, nullptr, A.cmp.W == p[0] && A.cmp.H == p[1])) { A.cmp.W = p[0]; A.cmp.H = p[1]; } }
      ImGui::Separator(); int wh[2] = {A.cmp.W, A.cmp.H}; ImGui::SetNextItemWidth(160); if (ImGui::InputInt2("##wh", wh)) { A.cmp.W = std::max(16, std::min(16384, wh[0])); A.cmp.H = std::max(16, std::min(16384, wh[1])); }
      ImGui::SameLine(); ImGui::SetNextItemWidth(90); ImGui::InputFloat("BPM", &A.cmp.bpm, 0, 0, "%.1f"); ImGui::EndPopup(); }
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  if (VW.dash && pp::section("cdash", "Панель (Dashboard)", true, pp::RSH, [](ImVec2 a, ImVec2 b) { BtnStyle g; g.bg = 0xFFFFFFFF; g.bd = 0xFFFFFFFF; g.fg = 0xcfcfcf; g.f = F.f13; if (button("dashg", ImVec2(b.x - 28, a.y + 2), ImVec2(24, b.y - a.y - 4), "⚙", g)) ImGui::OpenPopup("dashm"); })) dashboard();
  if (VW.ap && pp::section("cap", "Автопилот")) {
    apDirRow(A.cmp.apDir);
    static const char* durN[] = {"Самый длинный клип", "Самый короткий клип"}; pp::select("Длительность", &A.cmp.apDur, durN, 2);
    pp::check("Цикл", &A.cmp.apLoop);
    std::vector<std::string> ln{"Нет"}; for (int i = (int)A.layers.size() - 1; i >= 0; i--) ln.push_back(A.layers[i].name); std::vector<const char*> lp; for (auto& s2 : ln) lp.push_back(s2.c_str());
    pp::select("Ведущий слой", &A.cmp.apLead, lp.data(), (int)lp.size());
  }
  if (pp::section("ccp", "Композиция")) { pp::slider("Мастер", &A.cmp.master, 0, 1); pp::slider("Скорость", &A.cmp.speed, 0, 4); }
  if (pp::section("cau", "Аудио")) { volRow(&A.cmp.vol); panRow(&A.cmp.pan); }
  if (pp::section("cvi", "Видео")) { pp::slider("Прозрачность", &A.cmp.op, 0, 1); pp::slider("Затемнение", &A.cmp.boT, 0, 5, "%.2f с", 1); }
  if (pp::section("cxf", "Кроссфейдер")) {
    pp::slider("Положение", &A.cmp.xpos, 0, 1);
    static const char* bb[] = {"Cut (сразу к стороне)", "Cut & Return (повтор — обратно)", "Jump (пока держишь)", "Fade (плавно)"}; pp::select("Поведение", &A.cmp.xbtn, bb, 4);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Что делают кнопки A и B на концах кроссфейдера");
    if (A.cmp.xbtn == 3) pp::slider("Время перехода", &A.cmp.xfT, 0, 10, "%.1f с");
    static const char* bh[] = {"Оба 100% (как Resolume)", "Классический"}; pp::select("Микс в центре", &A.cmp.xbeh, bh, 2);
    static const char* cv[] = {"Linear (линейная)", "Gentle (мягкая, равная мощность)", "Fast (быстрая в середине)", "Cut (резко на половине)"}; pp::select("Кривая", &A.cmp.xcurve, cv, 4);
  }
  xform("ctrf", A.cmp.xf, 0, 0);
  fxChain("sfx", A.cmp.fx);
  dropHint("Перетащи сюда эффект — на всю композицию");
  if (resetBtn("crst", "Все параметры композиции — в исходные: мастер, звук, скорость, затемнение, кроссфейдер, автопилот, трансформация, эффекты.\nРазмер, BPM, слои и клипы остаются.")) resetComp(A.cmp);
  end();
  acceptFx(A.cmp.fx);
}

}  // namespace pnl

// ───────── браузеры (вкладки справа внизу) ─────────
#include "browsers.hpp"
namespace pnl {
struct GenDrag { int gen, preset; };
/** Сортировка как localeCompare(…, 'ru') в 1.0.x: сначала кириллица, потом латиница, без учёта регистра. */
inline bool ruLess(const char* x, const char* y) { std::wstring a = wd(x), b = wd(y); CharLowerBuffW(&a[0], DWORD(a.size())); CharLowerBuffW(&b[0], DWORD(b.size()));
  auto lat = [](const std::wstring& s) { return !s.empty() && s[0] < 0x0400; }; if (lat(a) != lat(b)) return !lat(a); return CompareStringW(LOCALE_USER_DEFAULT, 0, a.c_str(), -1, b.c_str(), -1) == CSTR_LESS_THAN; }
inline void applyGenPreset(int g, int preset, PVals& v) {
  const m2::GenDef& G = m2::kGen[g]; v = defVals(G.par, G.np); if (preset < 0) return;
  auto pr = splitOpt(G.pre); if (preset >= (int)pr.size()) return; const std::string& s = pr[preset].second; size_t p = 0;
  while (p < s.size()) { size_t e = s.find(';', p); if (e == std::string::npos) e = s.size(); const std::string kv = s.substr(p, e - p); p = e + 1;
    const size_t q = kv.find('='); if (q == std::string::npos) continue; const std::string id = kv.substr(0, q), val = kv.substr(q + 1);
    for (int i = 0; i < G.np; i++) if (id == G.par[i].id) { float* x = &v[size_t(i) * 4]; const m2::PDef& P = G.par[i];
      if (P.t == 'c') hexTo(val.c_str(), x); else if (P.t == 's') { auto o = splitOpt(P.opt); for (size_t k = 0; k < o.size(); k++) if (o[k].first == val) x[0] = float(k); }
      else if (P.t == 'b') x[0] = val == "true" ? 1.f : 0.f; else x[0] = float(atof(val.c_str())); } }
}
inline void putGenCell(int li, int col, int g, int preset) { if (li < 0 || li >= (int)A.layers.size() || col < 0) return; Clip& K = A.layers[li].cell(col); K = Clip(); K.gen = g; applyGenPreset(g, preset, K.gv);
  if (preset >= 0) { auto pr = splitOpt(m2::kGen[g].pre); if (preset < (int)pr.size()) K.name = pr[preset].first; } A.selL = li; A.selC = col; }
inline void putCgenCell(int li, int col, int k) { if (li < 0 || li >= (int)A.layers.size() || col < 0) return; Clip& K = A.layers[li].cell(col); K = Clip(); K.cgen = k; K.gv = defVals(cg::kG[k].par, cg::kG[k].np); K.gtx = cg::defText(k); A.selL = li; A.selC = col; }
inline int freeCell(int li) { if (li < 0 || li >= (int)A.layers.size()) return -1; if (A.selC >= 0 && A.layers[li].cell(A.selC).empty()) return A.selC; for (int c = 0; c < COLS; c++) if (A.layers[li].cell(c).empty()) return c; return -1; }
inline void brBg() { const ImVec2 a = ImGui::GetWindowPos(), s = ImGui::GetWindowSize(); ImGui::GetWindowDrawList()->AddRectFilled(a, ImVec2(a.x + s.x, a.y + s.y), C(brw::BRBG)); }

/** «Файлы» как в Resolume: указываешь папку с видео — видно её содержимое (подпапки, видео, картинки); файл тянешь на ячейку или двойной щелчок. */
inline bool mediaExt(const std::wstring& n) { const size_t d = n.find_last_of(L'.'); if (d == std::wstring::npos) return false; std::wstring e = n.substr(d + 1); CharLowerBuffW(&e[0], DWORD(e.size()));
  for (const wchar_t* x : {L"mov", L"mp4", L"avi", L"mkv", L"webm", L"mxf", L"m4v", L"png", L"jpg", L"jpeg", L"bmp", L"gif", L"tif", L"tiff", L"webp"}) if (e == x) return true; return false; }
struct FEnt { std::wstring name; bool dir; long long size; };
inline std::vector<FEnt> listDir(const std::wstring& d) { std::vector<FEnt> v; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return v;
  do { const std::wstring n = fd.cFileName; if (n == L"." || n == L".." || (fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))) continue; const bool dir = fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY;
    if (dir || mediaExt(n)) v.push_back({n, dir, (long long)fd.nFileSizeLow + ((long long)fd.nFileSizeHigh << 32)}); } while (FindNextFileW(h, &fd)); FindClose(h);
  std::sort(v.begin(), v.end(), [](const FEnt& a, const FEnt& b) { if (a.dir != b.dir) return a.dir; return ruLess(u8(a.name).c_str(), u8(b.name).c_str()); }); return v; }
inline void putFileCell(int li, int c, const std::wstring& path) { if (li < 0 || li >= (int)A.layers.size() || c < 0) return; Clip& K = A.layers[size_t(li)].cell(c); K = Clip(); K.media = A.addFile(path); A.selL = li; A.selC = c; }
inline void files() {
  static int mode = 0;  // 0 — папки, 1 — уже в композиции
  if (mode == 0) { brBg(); const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
    BtnStyle sb = ui::bs(F.f12, PAN2, INK); BtnStyle sbo = sb; sbo.bg = ACC; sbo.fg = 0xffffff;
    if (button("fm0", ImVec2(a.x + 8, a.y + 8), ImVec2(80, 26), "Папки", sbo)) mode = 0; if (button("fm1", ImVec2(a.x + 92, a.y + 8), ImVec2(130, 26), "В композиции", sb)) mode = 1;
    { BtnStyle tb = gFilesNoThumbs ? sb : sbo; if (button("fthm", ImVec2(a.x + w - 36, a.y + 8), ImVec2(30, 26), "▦", tb)) { gFilesNoThumbs = !gFilesNoThumbs; saveSettings(); }  // миниатюры показывать / нет — как в Resolume
      if (ImGui::IsItemHovered()) ImGui::SetTooltip(gFilesNoThumbs ? "Показать миниатюры" : "Скрыть миниатюры — список строками"); }
    if (fCur.empty() && !FDIRS.empty()) fCur = FDIRS[0];
    // строка папки: выбор из своих папок, «+ папка», убрать, вверх
    std::string cur = fCur.empty() ? "Папка не выбрана" : u8(fCur); { const size_t s2 = cur.find_last_of("\\/"); if (s2 != std::string::npos && s2 + 1 < cur.size()) cur = cur.substr(s2 + 1); }
    if (selectBox("fdir", ImVec2(a.x + 8, a.y + 40), ImVec2(w - 120, 28), cur.c_str(), F.f13)) ImGui::OpenPopup("fdirp");
    if (ImGui::IsItemHovered() && !fCur.empty()) ImGui::SetTooltip("%s", u8(fCur).c_str());
    if (ui::MenuSt ms; ImGui::BeginPopup("fdirp")) { ui::mHead("Мои папки"); for (auto& d : FDIRS) if (ui::mItem(u8(d).c_str(), nullptr, fCur.rfind(d, 0) == 0)) fCur = d;
      if (FDIRS.empty()) ImGui::TextDisabled("        пока нет — «+ Папка»"); ImGui::Separator();
      if (ui::mItem("Добавить папку…")) { const std::wstring d = ui::pickFolder(); if (!d.empty()) { if (std::find(FDIRS.begin(), FDIRS.end(), d) == FDIRS.end()) FDIRS.push_back(d); fCur = d; saveSettings(); } }
      std::wstring root; for (auto& d : FDIRS) if (fCur.rfind(d, 0) == 0) root = d;
      if (ui::mItem("Убрать папку из списка", nullptr, false, root.empty() ? "папка не выбрана" : nullptr)) { FDIRS.erase(std::remove(FDIRS.begin(), FDIRS.end(), root), FDIRS.end()); fCur = FDIRS.empty() ? L"" : FDIRS[0]; saveSettings(); }
      if (ui::mItem("Открыть в Проводнике", nullptr, false, fCur.empty() ? "папка не выбрана" : nullptr)) ShellExecuteW(nullptr, L"open", fCur.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
      ImGui::EndPopup(); }
    BtnStyle pb = ui::bs(F.f12, PAN2, INK); if (button("fadd", ImVec2(a.x + w - 108, a.y + 40), ImVec2(70, 28), "+ Папка", pb)) { const std::wstring d = ui::pickFolder(); if (!d.empty()) { if (std::find(FDIRS.begin(), FDIRS.end(), d) == FDIRS.end()) FDIRS.push_back(d); fCur = d; saveSettings(); } }
    bool atRoot = fCur.empty(); for (auto& d : FDIRS) if (fCur == d) atRoot = true;
    if (button("fup", ImVec2(a.x + w - 34, a.y + 40), ImVec2(28, 28), "↑", pb) && !atRoot) { const size_t s2 = fCur.find_last_of(L"\\/"); if (s2 != std::wstring::npos) fCur = fCur.substr(0, s2); saveSettings(); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Папка выше");
    ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 76)); brw::beginList("fdl");
    static std::wstring lastDir; static std::vector<FEnt> ents; static double lastT = -10; if (lastDir != fCur || ImGui::GetTime() - lastT > 3) { ents = fCur.empty() ? std::vector<FEnt>() : listDir(fCur); lastDir = fCur; lastT = ImGui::GetTime(); }  // раз в 3 с — свежие файлы
    static std::wstring selF; int shown = 0; std::wstring goDir;
    // вложенные папки раскрываются деревом прямо в списке (как Resolume); файлы из них тоже тянутся на ячейки
    static std::set<std::wstring> openD; static std::map<std::wstring, std::pair<double, std::vector<FEnt>>> sub;
    std::function<void(const std::wstring&, int)> tree = [&](const std::wstring& d, int depth) { auto& c = sub[d]; if (ImGui::GetTime() - c.first > 3) { c.second = listDir(d); c.first = ImGui::GetTime(); }
      for (auto& e : c.second) { const std::wstring full = d + L"\\" + e.name; ImGui::PushID(u8(full).c_str()); bool op = openD.count(full) > 0; std::string info;
        if (!e.dir) { std::shared_ptr<Media> m = A.byPath(full); if (m && m->ready && m->err.empty()) info = m->codec + " · " + std::to_string(m->w) + "×" + std::to_string(m->h); else { char b[32]; snprintf(b, sizeof b, "%.1f МБ", e.size / 1048576.0); info = b; } }
        const int hit = brw::node("tn", u8(e.name).c_str(), info.c_str(), depth, e.dir, &op, selF == full); if (e.dir) { if (op) openD.insert(full); else openD.erase(full); }
        if (hit) { selF = full; if (e.dir && hit == 1) { if (openD.count(full)) openD.erase(full); else openD.insert(full); } } if (hit == 2 && !e.dir) { gPvFile = Clip(); gPvFile.media = A.addFile(full); gPvFileOn = true; A.selC = -1; }  /* двойной щелчок — в превью */
        if (!e.dir) { if (ImGui::IsItemClicked(1)) { selF = full; ImGui::OpenPopup("fectx"); }  // правый щелчок по файлу папки: перекодировать для движка (как в 1.0.18)
        if (ui::MenuSt ms; ImGui::BeginPopup("fectx")) { ImGui::TextDisabled("%s", u8(e.name).c_str()); const int id = A.addFile(full); if (id >= 0) tcq::menu(id); ImGui::EndPopup(); } }
      if (!e.dir && ImGui::BeginDragDropSource()) { const std::string s8 = u8(full); ImGui::SetDragDropPayload("FPATH", s8.c_str(), s8.size() + 1); ImGui::TextUnformatted(u8(e.name).c_str()); ImGui::EndDragDropSource(); }
        ImGui::PopID(); shown++; if (e.dir && openD.count(full) && depth < 8) tree(full, depth + 1); } };
    for (auto& e : ents) if (e.dir) { const std::wstring full = fCur + L"\\" + e.name; ImGui::PushID(u8(full).c_str()); bool op = openD.count(full) > 0;
      const int hit = brw::node("td", u8(e.name).c_str(), "папка", 0, true, &op, selF == full); if (op) openD.insert(full); else openD.erase(full);
      if (hit == 1) { selF = full; if (openD.count(full)) openD.erase(full); else openD.insert(full); } if (hit == 2) goDir = full; ImGui::PopID(); shown++; if (openD.count(full)) tree(full, 1); }
    for (auto& e : ents) if (!e.dir) { const std::wstring full = fCur + L"\\" + e.name; ImGui::PushID(u8(full).c_str());
      std::shared_ptr<Media> m = e.dir ? nullptr : A.browseMedia(full); std::string info; if (e.dir) info = "папка"; else if (m && m->ready && m->err.empty()) info = m->codec + " · " + std::to_string(m->w) + "×" + std::to_string(m->h) + (m->img ? std::string() : " · " + fmtTime(m->dur)); else { char b[32]; snprintf(b, sizeof b, "%.1f МБ", e.size / 1048576.0); info = b; }
      if (m) { if (auto by = A.byPath(full)) { const std::string t = tcq::state(by->id); if (!t.empty()) info = t; } }
      const int hit = brw::listItem("fe", m ? A.thumbTex(*m) : nullptr, e.dir ? "▸" : nullptr, u8(e.name).c_str(), info.c_str(), selF == full);
      if (hit) selF = full; if (hit == 2) { if (e.dir) goDir = full; else { gPvFile = Clip(); gPvFile.media = A.addFile(full); gPvFileOn = true; A.selC = -1; A.status = "Превью: " + u8(e.name) + " — в сетку перетащите на ячейку"; } }  // двойной щелчок — в превью (как Resolume)
      if (!e.dir) { if (ImGui::IsItemClicked(1)) { selF = full; ImGui::OpenPopup("fectx"); }  // правый щелчок по файлу: перекодировать для движка (как в 1.0.18)
        if (ui::MenuSt ms; ImGui::BeginPopup("fectx")) { ImGui::TextDisabled("%s", u8(e.name).c_str()); const int id = A.addFile(full); if (id >= 0) tcq::menu(id); ImGui::EndPopup(); } }
      if (!e.dir && ImGui::BeginDragDropSource()) { const std::string s8 = u8(full); ImGui::SetDragDropPayload("FPATH", s8.c_str(), s8.size() + 1); ImGui::TextUnformatted(u8(e.name).c_str()); ImGui::EndDragDropSource(); }
      ImGui::PopID(); shown++; }
    if (!goDir.empty()) { fCur = goDir; saveSettings(); }
    if (!shown) brw::empty(fCur.empty() ? "Укажи папку с видео: «+ Папка». Файлы из неё тяни на ячейки." : "В папке нет видео и картинок");
    brw::endList(); return; }
  { const ImVec2 a0 = ImGui::GetCursorScreenPos(); BtnStyle sb = ui::bs(F.f12, PAN2, INK); BtnStyle sbo = sb; sbo.bg = ACC; sbo.fg = 0xffffff; brBg();
    if (button("fm0b", ImVec2(a0.x + 8, a0.y + 8), ImVec2(80, 26), "Папки", sb)) mode = 0; if (button("fm1b", ImVec2(a0.x + 92, a0.y + 8), ImVec2(130, 26), "В композиции", sbo)) mode = 1; ImGui::SetCursorScreenPos(ImVec2(a0.x, a0.y + 40)); }
  static char q[96] = ""; static bool grid = false;
  const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
  const int r = brw::searchBar("fs", q, sizeof q, a, w, true, grid); if (r == 1) openFiles(); if (r == 2) grid = !grid;
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 47)); brw::beginList("fl");
  const std::string lq = lowerU8(q); std::vector<std::shared_ptr<Media>> l; { std::lock_guard<std::mutex> g(A.mm); l = A.media; }
  static int selM = -1; int shown = 0; const float cw = (ImGui::GetContentRegionAvail().x - 18) / 4;
  for (size_t i = 0; i < l.size(); i++) { auto& m = l[i]; if (!lq.empty() && lowerU8(m->name).find(lq) == std::string::npos) continue;
    std::string info = !m->ready ? "читаю…" : !m->err.empty() ? m->err : m->codec + " · " + std::to_string(m->w) + "×" + std::to_string(m->h) + " · " + fmtTime(m->dur);
    { const std::string t = tcq::state(m->id); if (!t.empty()) info = t; }
    std::string nm = m->name; { const size_t d = nm.find_last_of('.'); if (d != std::string::npos) nm.resize(d); }
    int hit = 0; ImGui::PushID(m->id);
    if (grid) { if (shown % 4) ImGui::SameLine(0, 6); const ImVec2 p = ImGui::GetCursorScreenPos(); if (ImGui::InvisibleButton("##g", ImVec2(cw, cw * 9 / 16 + 20))) hit = 1; if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) hit = 2;
      DL()->AddRectFilled(p, ImVec2(p.x + cw, p.y + cw * 9 / 16), C(SLOTF)); if (auto t = A.thumbTex(*m)) DL()->AddImage((ImTextureID)(intptr_t)t, p, ImVec2(p.x + cw, p.y + cw * 9 / 16));
      if (selM == m->id) DL()->AddRect(p, ImVec2(p.x + cw, p.y + cw * 9 / 16 + 20), C(ACC), 3); text(ImVec2(p.x, p.y + cw * 9 / 16), ImVec2(p.x + cw, p.y + cw * 9 / 16 + 20), nm.c_str(), F.f11, C(INK), 0, 2); }
    else hit = brw::listItem("li", A.thumbTex(*m), nullptr, nm.c_str(), info.c_str(), selM == m->id);
    if (ImGui::IsItemClicked(1)) { selM = m->id; ImGui::OpenPopup("fctx"); }
    if (ui::MenuSt ms; ImGui::BeginPopup("fctx")) { ImGui::TextDisabled("%s", m->name.c_str());
      const bool cell = A.selL >= 0 && A.selL < (int)A.layers.size() && A.selC >= 0; Clip* sc = cell ? &A.layers[size_t(A.selL)].cell(A.selC) : nullptr;
      if (ImGui::MenuItem("Поставить в выбранную ячейку", nullptr, false, cell && !A.layers[size_t(A.selL)].lock)) { *sc = Clip(); sc->media = m->id; }
      if (ImGui::MenuItem("Заменить источник выбранного клипа", nullptr, false, sc && !sc->empty())) { Clip k = *sc; k.media = m->id; k.gen = k.cgen = k.rtr = -1; k.ndi.clear(); k.cam.clear(); *sc = k; }
      ImGui::Separator(); tcq::menu(m->id);
      ImGui::Separator(); if (ImGui::MenuItem("Убрать из медиатеки")) { std::lock_guard<std::mutex> g(A.mm); A.media.erase(std::remove_if(A.media.begin(), A.media.end(), [&](const std::shared_ptr<Media>& x) { return x->id == m->id; }), A.media.end()); }
      ImGui::EndPopup(); }
    if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("MEDIA", &m->id, sizeof(int)); ImGui::TextUnformatted(m->name.c_str()); ImGui::EndDragDropSource(); }
    if (hit) selM = m->id;
    if (hit == 2) { const int c = freeCell(A.selL); if (c >= 0) { Clip& K = A.layers[A.selL].cell(c); K = Clip(); K.media = m->id; A.selC = c; } }
    ImGui::PopID(); shown++; }
  if (!shown) brw::empty(lq.empty() ? "Перетащи сюда видео (HAP, DXV, ProRes, H.264…) и картинки или нажми +." : "Ничего не найдено");
  brw::endList();
}
inline void effects() {
  static char q[96] = ""; brBg(); const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
  if (brw::searchBar("es", q, sizeof q, a, w) == 1) ImGui::OpenPopup("fxadd2");
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 47)); brw::beginList("el");
  const std::string lq = lowerU8(q);
  auto target = []() -> std::vector<FxInst>* { if (A.selL >= 0 && A.selL < (int)A.layers.size()) { if (A.selC >= 0 && !A.layers[A.selL].cell(A.selC).empty()) return &A.layers[A.selL].cell(A.selC).fx; return &A.layers[A.selL].fx; } return &A.cmp.fx; };
  for (int grp = 0; grp < 3; grp++) {  // видео, Notch-стиль, звук (розовым, как Audio Effects в Resolume)
    std::vector<int> ids; for (int i = 0; i < m2::kFxN; i++) { const bool au = !strcmp(m2::kFx[i].st, "audio"); if (grp == 2 ? au : (!au && m2::kFx[i].notch == (grp == 1))) ids.push_back(i); }
    std::sort(ids.begin(), ids.end(), [](int x, int y) { return ruLess(m2::kFx[x].n, m2::kFx[y].n); });
    if (!brw::category(grp == 2 ? "afx" : grp ? "nfx" : "vfx", grp == 2 ? "ЗВУКОВЫЕ ЭФФЕКТЫ" : grp ? "NOTCH-СТИЛЬ" : "ВИДЕОЭФФЕКТЫ", (int)ids.size(), grp == 2 ? 0xd06a96 : grp ? 0xff8a3d : brw::CATC, grp != 1) && lq.empty()) continue;
    for (int i : ids) { const m2::FxDef& D = m2::kFx[i]; auto pr = presetsOf(D);
      const bool me = lq.empty() || lowerU8(D.n).find(lq) != std::string::npos || lowerU8(D.en).find(lq) != std::string::npos;
      std::vector<int> kids; for (int k = 0; k < (int)pr.size(); k++) if (me || lowerU8(pr[k].first).find(lq) != std::string::npos) kids.push_back(k);
      if (!me && kids.empty()) continue;
      ImGui::PushID(i); ImGuiStorage* st = ImGui::GetStateStorage(); bool open = st->GetBool(ImGui::GetID("open"), !lq.empty());
      const int h = brw::node("n", D.n, D.en, 1, !kids.empty(), &open);
      if (ImGui::IsItemClicked(1)) ImGui::OpenPopup("ectx");
      if (ui::MenuSt ms; ImGui::BeginPopup("ectx")) { ImGui::TextDisabled("%s", D.n); const bool hc = A.selL >= 0 && A.selL < (int)A.layers.size() && A.selC >= 0 && !A.layers[size_t(A.selL)].cell(A.selC).empty();
        if (ImGui::MenuItem("Добавить к выбранному клипу", nullptr, false, hc)) addFx(A.layers[size_t(A.selL)].cell(A.selC).fx, i, -1);
        if (ImGui::MenuItem("Добавить к выбранному слою", nullptr, false, A.selL >= 0 && A.selL < (int)A.layers.size())) addFx(A.layers[size_t(A.selL)].fx, i, -1);
        if (ImGui::MenuItem("Добавить к композиции")) addFx(A.cmp.fx, i, -1); ImGui::EndPopup(); }
      if (ImGui::BeginDragDropSource()) { FxDrag d{i, -1}; ImGui::SetDragDropPayload("FX", &d, sizeof d); ImGui::Text("%s", D.n); ImGui::EndDragDropSource(); }
      if (h == 2) addFx(*target(), i, -1);
      st->SetBool(ImGui::GetID("open"), open);
      if (open) for (int k : kids) { ImGui::PushID(k); const int hk = brw::node("p", pr[k].first.c_str(), nullptr, 2, false, &open);
        if (ImGui::BeginDragDropSource()) { FxDrag d{i, k}; ImGui::SetDragDropPayload("FX", &d, sizeof d); ImGui::Text("%s", pr[k].first.c_str()); ImGui::EndDragDropSource(); }
        if (hk == 2) addFx(*target(), i, k); ImGui::PopID(); }
      ImGui::PopID(); }
  }
  brw::endList();
}
inline void sources() {
  static char q[96] = ""; brBg(); const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
  brw::searchBar("ss", q, sizeof q, a, w);
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 47)); brw::beginList("sl"); const std::string lq = lowerU8(q);
  if (brw::category("gens", "ГЕНЕРАТОРЫ", -1)) {
    std::vector<int> ids; for (int i = 0; i < m2::kGenN; i++) ids.push_back(i); for (int i = 0; i < cg::N; i++) ids.push_back(1000 + i);
    auto nameOf = [](int g) { return g >= 1000 ? cg::kG[g - 1000].n : m2::kGen[g].n; };
    std::sort(ids.begin(), ids.end(), [&](int x, int y) { return ruLess(nameOf(x), nameOf(y)); });
    for (int g : ids) {
      if (g >= 1000) { const int k = g - 1000; if (!lq.empty() && lowerU8(cg::kG[k].n).find(lq) == std::string::npos) continue; ImGui::PushID(g); bool o = false;
        const int h = brw::node("n", cg::kG[k].n, nullptr, 1, false, &o);
        if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("CGEN", &k, sizeof k); ImGui::Text("◆ %s", cg::kG[k].n); ImGui::EndDragDropSource(); }
        if (h == 2) putCgenCell(A.selL, freeCell(A.selL), k); ImGui::PopID(); continue; }
      const m2::GenDef& G = m2::kGen[g]; auto pr = splitOpt(G.pre);
      const bool me = lq.empty() || lowerU8(G.n).find(lq) != std::string::npos; std::vector<int> kids; for (int k = 0; k < (int)pr.size(); k++) if (me || lowerU8(pr[k].first).find(lq) != std::string::npos) kids.push_back(k);
      if (!me && kids.empty()) continue;
      ImGui::PushID(g); ImGuiStorage* st = ImGui::GetStateStorage(); bool open = st->GetBool(ImGui::GetID("open"), true);
      const int h = brw::node("n", G.n, nullptr, 1, !kids.empty(), &open); st->SetBool(ImGui::GetID("open"), open);
      if (ImGui::BeginDragDropSource()) { GenDrag d{g, -1}; ImGui::SetDragDropPayload("GENP", &d, sizeof d); ImGui::Text("◆ %s", G.n); ImGui::EndDragDropSource(); }
      if (h == 2) putGenCell(A.selL, freeCell(A.selL), g, -1);
      if (open) for (int k : kids) { ImGui::PushID(k); const int hk = brw::node("p", pr[k].first.c_str(), nullptr, 2, false, &open);
        if (ImGui::BeginDragDropSource()) { GenDrag d{g, k}; ImGui::SetDragDropPayload("GENP", &d, sizeof d); ImGui::Text("◆ %s", pr[k].first.c_str()); ImGui::EndDragDropSource(); }
        if (hk == 2) putGenCell(A.selL, freeCell(A.selL), g, k); ImGui::PopID(); }
      ImGui::PopID(); }
  }
  if (brw::category("cap", "УСТРОЙСТВА ЗАХВАТА", -1)) {
    static std::vector<std::string> list; static double lastT = -10; static std::atomic<bool> busy{false}; static std::mutex lm;
    const double t = ImGui::GetTime(); if (t - lastT > 3 && !busy) { lastT = t; busy = true; std::thread([] { auto l = ms::ndi::Finder::get().list(500); { std::lock_guard<std::mutex> g(lm); list = l; } busy = false; }).detach(); }
    std::vector<std::string> cp; { std::lock_guard<std::mutex> g(lm); cp = list; }
    bool dummy = false; ImGuiStorage* st = ImGui::GetStateStorage(); bool nopen = st->GetBool(ImGui::GetID("ndiopen"), true);
    brw::node("ndiroot", "NDI (приём)", !ms::ndi::Lib::get().ok() ? "нет библиотеки NDI" : cp.empty() ? (busy ? "поиск…" : "источников в сети нет") : "перетащи источник в ячейку", 1, !cp.empty(), &nopen);
    st->SetBool(ImGui::GetID("ndiopen"), nopen); if (!nopen) cp.clear();
    for (auto& n : cp) { ImGui::PushID(n.c_str()); const int h = brw::node("n", n.c_str(), nullptr, 2, false, &dummy);
      if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("NDI", n.c_str(), n.size() + 1); ImGui::Text("● NDI %s", n.c_str()); ImGui::EndDragDropSource(); }
      if (h == 2) { const int c = freeCell(A.selL); if (c >= 0) { Clip& K = A.layers[A.selL].cell(c); K = Clip(); K.ndi = n; A.selC = c; } }
      ImGui::PopID(); }
    { bool cb = false; auto cams = camList(&cb); bool copen = st->GetBool(ImGui::GetID("camopen"), true);
      brw::node("camroot", "Камера (захват)", A.ffmpeg.empty() ? "нет ffmpeg" : cams.empty() ? (cb ? "поиск…" : "камер нет") : "перетащи камеру в ячейку", 1, !cams.empty(), &copen);
      st->SetBool(ImGui::GetID("camopen"), copen);
      if (copen) for (auto& n : cams) { ImGui::PushID(("cam" + n).c_str()); bool dd = false; const int h = brw::node("n", n.c_str(), nullptr, 2, false, &dd);
        if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("CAM", n.c_str(), n.size() + 1); ImGui::Text("● %s", n.c_str()); ImGui::EndDragDropSource(); }
        if (h == 2) { const int c = freeCell(A.selL); if (c >= 0) { Clip& K = A.layers[A.selL].cell(c); K = Clip(); K.cam = n; A.selC = c; } }
        ImGui::PopID(); } }
  }
  if (lq.empty() || lowerU8("Видеомаршрутизатор").find(lq) != std::string::npos) if (brw::category("route", "МАРШРУТИЗАЦИЯ", -1)) {
    bool dd = false; const int h = brw::node("rtr", "Видеомаршрутизатор", nullptr, 1, false, &dd);
    if (ImGui::BeginDragDropSource()) { int z = 0; ImGui::SetDragDropPayload("RTR", &z, sizeof z); ImGui::Text("⇄ Видеомаршрутизатор"); ImGui::EndDragDropSource(); }
    if (h == 2) { const int c = freeCell(A.selL); if (c >= 0) { Clip& K = A.layers[A.selL].cell(c); K = Clip(); K.rtr = 0; K.rtL = A.selL > 0 ? A.selL - 1 : std::min(1, (int)A.layers.size() - 1); A.selC = c; } }
  }
  brw::endList();
}
inline void comps() {
  static char q[96] = ""; brBg(); const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
  if (brw::searchBar("cs", q, sizeof q, a, w) == 1) compDialog(true);
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 47)); brw::beginList("cl"); const std::string lq = lowerU8(q);
  if (A.compPath.empty()) { char inf[96]; snprintf(inf, sizeof inf, "%d×%d · открыта, не сохранена — Ctrl+S", A.cmp.W, A.cmp.H); brw::listItem("cur", nullptr, "▦", "Без названия", inf, true); }
  const std::wstring dir = dataDir(); WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dir + L"*.ms2").c_str(), &fd); int n = 0;
  if (h != INVALID_HANDLE_VALUE) { do { std::wstring p = dir + fd.cFileName; std::string nm = u8(fd.cFileName); if (nm == "selftest.ms2" || nm == "last.ms2") continue; if (!lq.empty() && lowerU8(nm).find(lq) == std::string::npos) continue;
      const bool cur = _wcsicmp(p.c_str(), A.compPath.c_str()) == 0; std::string show = nm.substr(0, nm.size() - 4); ImGui::PushID(n);
      if (brw::listItem("c", nullptr, "▦", (show + (cur ? " · открыта" : "")).c_str(), "двойной щелчок — открыть", cur) == 2) A.status = A.load(p) ? "Открыто" : "Не удалось открыть"; ImGui::PopID(); n++; } while (FindNextFileW(h, &fd)); FindClose(h); }
  if (!n) brw::empty("Сохранённых композиций пока нет — «Композиция → Сохранить как…»");
  brw::endList();
}
inline bool advOpen = false;
inline void slices() {
  const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
  if (button("adv", ImVec2(a.x + 6, a.y + 6), ImVec2(194, 28), "Расширенный выход… ⇧Ctrl+A", BtnStyle())) advOpen = true;
  float y = a.y + 42;
  auto ms = listMonitors();
  for (int i = 0; i < (int)SCR.size(); i++) { Screen& S = SCR[i]; const float h = 12 + 22 * (1 + (float)S.sl.size());
    DL()->AddRectFilled(ImVec2(a.x + 6, y), ImVec2(a.x + w - 6, y + h), C(PAN2), 6); ImGui::PushID(i);
    if (checkbox("on", ImVec2(a.x + 14, y + 8), &S.on)) scrDirty = true;
    text(ImVec2(a.x + 38, y + 6), ImVec2(a.x + w, y + 26), S.name.c_str(), F.f13b, C(INK), 0);
    std::string mon = "без дисплея"; for (size_t k = 0; k < ms.size(); k++) if (S.hasMon && EqualRect(&ms[k].r, &S.mon)) mon = "Дисплей " + std::to_string(k + 1);
    char inf[96]; snprintf(inf, sizeof inf, "%d×%d · %s", S.w, S.h, mon.c_str()); text(ImVec2(a.x + 44 + textSize(F.f13b, S.name.c_str()).x, y + 7), ImVec2(a.x + w, y + 26), inf, F.f12, C(MUTE), 0);
    for (int k = 0; k < (int)S.sl.size(); k++) { const float yy = y + 6 + 22 * (k + 1); ImGui::PushID(k); checkbox("sl", ImVec2(a.x + 32, yy + 2), &S.sl[k].on);
      text(ImVec2(a.x + 56, yy), ImVec2(a.x + w, yy + 22), S.sl[k].name.c_str(), F.f13, C(INK), 0);
      text(ImVec2(a.x + 62 + textSize(F.f13, S.sl[k].name.c_str()).x, yy + 1), ImVec2(a.x + w, yy + 22), "композиция", F.f12, C(MUTE), 0); ImGui::PopID(); }
    ImGui::PopID(); y += h + 6; }
  ImGui::SetCursorScreenPos(ImVec2(a.x, y)); ImGui::Dummy(ImVec2(w, 1));
}
}  // namespace pnl
