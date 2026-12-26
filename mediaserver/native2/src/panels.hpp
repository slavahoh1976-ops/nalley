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

// ───────── трансформация (как trf программы: позиция, масштаб, поворот, привязка) ─────────
inline void xform(const char* id, Xf& x, float natW, float natH) {
  ImGui::PushID(id);
  if (pp::section("trf", "Трансформация", true, pp::RGR)) {
    pp::number("Позиция X", &x.tx, 1, -16384, 16384, "%.0f", true); pp::number("Позиция Y", &x.ty, 1, -16384, 16384, "%.0f", true);
    if (pp::sub("sc", "Масштаб", true)) { pp::slider("Масштаб", &x.sc, 0, 4); pp::slider("Масштаб Ш", &x.scw, 0, 4); pp::slider("Масштаб В", &x.sch, 0, 4); }
    if (pp::sub("rot", "Поворот")) { pp::slider("Поворот X", &x.rx, -180, 180, "%.0f°", 1); pp::slider("Поворот Y", &x.ry, -180, 180, "%.0f°", 1); pp::slider("Поворот Z", &x.rot, -360, 360, "%.0f°", 1); }
    if (pp::sub("anc", "Привязка")) { pp::number("Привязка X", &x.ax, 1, -16384, 16384, "%.0f", true); pp::number("Привязка Y", &x.ay, 1, -16384, 16384, "%.0f", true); }
    if (pp::buttons("rst", {"Сбросить"}) == 0) x = Xf();
  }
  (void)natW; (void)natH; ImGui::PopID();
}
// ───────── параметры эффекта или генератора ─────────
inline bool params(const m2::PDef* par, int np, PVals& v) {
  bool ch = false; if ((int)v.size() != np * 4) { v = defVals(par, np); ch = true; }
  for (int i = 0; i < np; i++) { const m2::PDef& q = par[i]; float* x = &v[size_t(i) * 4]; ImGui::PushID(i);
    switch (q.t) {
      case 'c': ch |= pp::color(q.l, x); break;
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
    const bool open = pp::section("fx", D.n, true, pp::RSH, [&](ImVec2 a, ImVec2 b) {
      float x = b.x - 6 - 22; BtnStyle s; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = 0xdddddd; s.f = F.f13;
      if (button("x", ImVec2(x, a.y + 1), ImVec2(22, 22), "✕", s)) del = i; x -= 22;
      if (button("u", ImVec2(x, a.y + 1), ImVec2(22, 22), "▲", s)) up = i; x -= 26;
      checkbox("on", ImVec2(x, a.y + 3), &f.on, 18);
      if (D.notch) text(ImVec2(x - 60, a.y), ImVec2(x - 6, b.y), "Notch", F.f11, C(0xff8a3d), 2); });
    if (open) { if (!f.on) ImGui::BeginDisabled(); params(D.par, D.np, f.v); if (!f.on) ImGui::EndDisabled(); }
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
// ───────── Клип ─────────
inline const char* kLoopN[] = {"⟲ Цикл", "→ Один раз", "⇄ Туда-обратно"};
inline const char* kApN[] = {"Решает слой", "Ничего", "Следующий клип", "Предыдущий клип", "Случайный клип", "Первый клип"};
inline const char* kTrN[] = {"Решает слой", "Резко", "Плавно"};
inline void clip() {
  begin("Клип");
  if (A.selL < 0 || A.selL >= (int)A.layers.size() || A.selC < 0 || A.layers[A.selL].cells[A.selC].empty()) { dropHint("Выберите клип в сетке — щелчок по подписи ячейки"); end(); return; }
  Layer& L = A.layers[A.selL]; Clip& K = L.cells[A.selC]; auto m = K.media >= 0 ? A.byId(K.media) : nullptr;
  const bool live = L.active == A.selC, isGen = K.gen >= 0, isNdi = !K.ndi.empty();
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
  if (!isNdi && pp::section("tr", "Транспорт", true, pp::RSH, [](ImVec2 a, ImVec2 b) { text(ImVec2(b.x - 133, a.y), ImVec2(b.x - 24, b.y), "Таймлайн", F.f12, C(0xe8e8e8), 0);
        const float cx = b.x - 14, cy = (a.y + b.y) / 2; DL()->AddLine(ImVec2(cx - 4, cy - 2), ImVec2(cx, cy + 2), C(0xe8e8e8), 1.6f); DL()->AddLine(ImVec2(cx, cy + 2), ImVec2(cx + 4, cy - 2), C(0xe8e8e8), 1.6f); })) {
    { ImVec2 a, b; pp::rowRect(31, a, b); DL()->AddRectFilled(a, b, C(pp::RROW));
      const ImVec2 ta(a.x + 12, a.y + 16), tb(b.x - 12, a.y + 26); DL()->AddRectFilled(ta, tb, C(0x3a3a3a)); DL()->AddRectFilled(ta, tb, C(0x4a4a4a));
      DL()->AddTriangleFilled(ImVec2(ta.x - 5, tb.y + 4), ImVec2(ta.x + 5, tb.y + 4), ImVec2(ta.x, ta.y + 1), C(0x4a90e8)); DL()->AddTriangleFilled(ImVec2(tb.x - 5, tb.y + 4), ImVec2(tb.x + 5, tb.y + 4), ImVec2(tb.x, ta.y + 1), C(0x4a90e8));
      const double ps = live ? A.posOf(L.curId) : 0; const double dur = m ? m->dur : 10; const float px = ta.x + float((tb.x - ta.x) * std::max(0.0, ps));
      DL()->AddRectFilled(ImVec2(px - 7, a.y), ImVec2(px + 7, a.y + 10), C(pp::RGR), 2); DL()->AddTriangleFilled(ImVec2(px - 7, a.y + 10), ImVec2(px + 7, a.y + 10), ImVec2(px, a.y + 16), C(pp::RGR));
      const double t = std::max(0.0, ps) * dur; char tl[16]; snprintf(tl, sizeof tl, "%02d.%02d", int(t), int((t - int(t)) * 100)); text(ImVec2(b.x - 60, a.y), ImVec2(b.x - 10, a.y + 15), tl, F.f11, C(0xaaaaaa), 2); }
    { ImVec2 a, b; pp::rowRect(32, a, b); rowBgT(a, b);
      BtnStyle s; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = 0xdddddd; s.f = F.f12; s.r = 2; s.onBg = pp::RAC; s.onFg = 0x0b0b0b;
      if (button("rv", ImVec2(a.x + 10, a.y + 3), ImVec2(28, 25), "◀", s, K.dir < 0)) K.dir = -1;
      if (button("pa", ImVec2(a.x + 41, a.y + 3), ImVec2(36, 25), "❚❚", s, K.dir == 0)) K.dir = 0;
      if (button("fw", ImVec2(a.x + 80, a.y + 3), ImVec2(28, 25), "▶", s, K.dir > 0)) K.dir = 1;
      const float w2 = (b.x - a.x) * 0.3f;
      if (selectBox("loop", ImVec2(b.x - 10 - w2 * 2 - 4, a.y + 2), ImVec2(w2, 28), kLoopN[std::max(0, std::min(2, K.loop))], F.f12, 0xFFFFFFFF, 0xFFFFFFFF, 0xdddddd)) ImGui::OpenPopup("loopp");
      if (ImGui::BeginPopup("loopp")) { for (int i = 0; i < 3; i++) if (ImGui::MenuItem(kLoopN[i], nullptr, K.loop == i)) K.loop = i; ImGui::EndPopup(); }
      selectBox("mode", ImVec2(b.x - 10 - w2, a.y + 2), ImVec2(w2, 28), "⊢ Обычный", F.f12, 0xFFFFFFFF, 0xFFFFFFFF, 0xdddddd);
      ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
    pp::slider("Скорость", &K.speed, 0, 4);
    { const double dur = m ? m->dur : 10; float d = float(dur / std::max(0.01f, K.speed)); int ex = -1;
      if (pp::number("Длительность", &d, 0.1f, 0.05f, 36000, "%.2f с", false, {"/2", "×2"}, &ex)) K.speed = float(dur / std::max(0.05f, d));
      if (ex == 0) K.speed *= 2; else if (ex == 1) K.speed /= 2; }
  }
  if (pp::section("tcs", "Запуск по таймкоду")) { pp::check("Включить", &K.tcOn); pp::textField("Таймкод", K.tcv); }
  if (pp::section("aps", "Автопилот")) { pp::select("Действие", &K.ap, kApN, 6); float n = float(K.aploops); if (pp::number("Повторов", &n, 1, 1, 999)) K.aploops = int(n); }
  if (pp::section("trs", "Переход")) pp::select("Тип", &K.trans, kTrN, 3);
  // источник (.srcb): синий заголовок с картинкой, имя, тип; ⤢ ✕ и RGBA
  { ImVec2 a, b; pp::rowRect(46, a, b); DL()->AddRectFilled(a, b, C(pp::RGR)); DL()->AddLine(ImVec2(a.x, b.y - .5f), ImVec2(b.x, b.y - .5f), C(0x000000));
    ImGuiStorage* stg = ImGui::GetStateStorage(); const ImGuiID key = ImGui::GetID("srcb"); bool open = stg->GetBool(key, true);
    ImGui::SetCursorScreenPos(a); if (ImGui::InvisibleButton("##srcb", ImVec2((b.x - a.x) * 0.7f, 46))) { open = !open; stg->SetBool(key, open); }
    const float cx = a.x + 19, cy = (a.y + b.y) / 2; if (open) DL()->AddTriangleFilled(ImVec2(cx - 5, cy - 3), ImVec2(cx + 5, cy - 3), ImVec2(cx, cy + 3), C(0xd3e3fa)); else DL()->AddTriangleFilled(ImVec2(cx - 2, cy - 5), ImVec2(cx - 2, cy + 5), ImVec2(cx + 4, cy), C(0xd3e3fa));
    const ImVec2 th(a.x + 32, a.y + 8), th2(th.x + 52, th.y + 29); DL()->AddRectFilled(th, th2, C(0x000000));
    ID3D11ShaderResourceView* t = isGen ? genThumbSrv(K) : (m ? A.thumbTex(*m) : nullptr); if (t) DL()->AddImage((ImTextureID)(intptr_t)t, th, th2);
    text(ImVec2(th2.x + 8, a.y + 6), ImVec2(b.x - 110, a.y + 24), ui::clipName(K).c_str(), F.f12, C(0xe9e9e9), 0);
    const char* kind = isGen ? "генератор" : isNdi ? "приём NDI" : m ? (m->codec + " · " + std::to_string(m->w) + "×" + std::to_string(m->h)).c_str() : "";
    std::string kindS = isGen ? "генератор" : isNdi ? "приём NDI" : m ? m->codec + " · " + std::to_string(m->w) + "×" + std::to_string(m->h) : ""; (void)kind;
    text(ImVec2(th2.x + 8, a.y + 23), ImVec2(b.x - 110, a.y + 40), kindS.c_str(), F.f11, C(0xb8c9e4), 0);
    BtnStyle x; x.bg = 0xFFFFFFFF; x.bd = 0xFFFFFFFF; x.fg = 0xffffff; x.f = F.f15;
    button("fit", ImVec2(b.x - 66, a.y + 3), ImVec2(26, 20), "⤢", x);
    if (button("del", ImVec2(b.x - 32, a.y + 3), ImVec2(26, 20), "✕", x)) { if (live) A.stopLayer(A.selL); K = Clip(); end(); return; }
    const char* ch[4] = {"R", "G", "B", "A"};
    for (int i = 0; i < 4; i++) { BtnStyle r; r.f = F.f12b; r.r = 0; r.bg = K.chm[i] ? 0x9cc6ff : 0x4b4b4b; r.bd = pp::RGR; r.fg = K.chm[i] ? 0x0b0b0b : 0x999999; char bid[8]; snprintf(bid, sizeof bid, "ch%d", i);
      if (button(bid, ImVec2(b.x - 88 + i * 21, a.y + 23), ImVec2(20, 20), ch[i], r)) K.chm[i] = !K.chm[i]; }
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
    if (open) {
      pp::slider("Прозрачность", &K.op, 0, 1);
      const float nw = m ? float(m->w) : float(A.cmp.W), nh = m ? float(m->h) : float(A.cmp.H);
      float w = nw * K.xf.scw, h = nh * K.xf.sch;
      if (pp::number("Ширина", &w, 1, 1, 16384)) K.xf.scw = w / std::max(1.f, nw);
      if (pp::number("Высота", &h, 1, 1, 16384)) K.xf.sch = h / std::max(1.f, nh);
      pp::select("Наложение", &K.blend, kBlendClip, 7);
      if (!isGen && !isNdi) { static const char* fitN[] = {"Вписать", "Заполнить", "Растянуть", "Исходный размер"}; pp::select("Размер", &K.fit, fitN, 4); }
      if (isGen) params(m2::kGen[K.gen].par, m2::kGen[K.gen].np, K.gv);
      if (m && m->audio) { float db = dB(K.vol); char f[32]; (void)f; if (pp::slider("Громкость", &K.vol, 0, 2, "%.0f%%", 100)) {} (void)db; pp::check("Убрать звук", &K.noA); }
      pp::check("Убрать видео", &K.noV);
    }
  }
  xform("cltrf", K.xf, 0, 0);
  fxChain("cfx", K.fx); fxAdd(K.fx);
  dropHint("Перетащи сюда эффект, видео или источник");
  end();
  acceptFx(K.fx);
}

// ───────── Слой ─────────
inline void layer() {
  begin("Слой");
  if (A.selL < 0 || A.selL >= (int)A.layers.size()) { dropHint("Выберите слой"); end(); return; }
  Layer& L = A.layers[A.selL];
  { ImVec2 a, b; pp::rowRect(34, a, b); DL()->AddRectFilled(a, b, C(0x000000)); char buf[128]; snprintf(buf, sizeof buf, "%s", L.name.c_str());
    ImGui::SetCursorScreenPos(ImVec2(a.x + 8, a.y + 5)); ImGui::SetNextItemWidth((b.x - a.x) * 0.6f); ImGui::PushStyleColor(ImGuiCol_FrameBg, V(0x0c0c0c)); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 4)); ImGui::PushFont(F.f13, F.f13->LegacySize);
    if (ImGui::InputText("##lname", buf, sizeof buf)) L.name = buf; ImGui::PopFont(); ImGui::PopStyleVar(); ImGui::PopStyleColor(); ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  if (pp::section("ls", "Слой")) {
    pp::slider("Мастер", &L.mst, 0, 1); pp::slider("Прозрачность", &L.op, 0, 1); pp::select("Наложение", &L.blend, kBlend, 6);
    pp::check("Обход (B)", &L.bypass); pp::check("Соло (S)", &L.solo); }
  if (pp::section("ltr", "Переход")) { static const char* tr[] = {"Резко", "Плавно"}; pp::select("Тип", &L.trans, tr, 2); pp::number("Длительность", &L.tdur, 0.1f, 0, 10, "%.2f с"); }
  if (pp::section("lau", "Аудио")) { pp::slider("Громкость", &L.vol, 0, 2); pp::check("Без звука", &L.mute); }
  xform("ltrf", L.xf, 0, 0);
  fxChain("lfx", L.fx); fxAdd(L.fx);
  { const int r = pp::buttons("lops", {"Слой вверх", "Слой вниз", "Удалить слой"});
    if (r == 0 && A.selL > 0) { std::swap(A.layers[A.selL], A.layers[A.selL - 1]); A.selL--; }
    if (r == 1 && A.selL + 1 < (int)A.layers.size()) { std::swap(A.layers[A.selL], A.layers[A.selL + 1]); A.selL++; }
    if (r == 2 && A.layers.size() > 1) { A.stopLayer(A.selL); A.layers.erase(A.layers.begin() + A.selL); A.selL = std::min(A.selL, (int)A.layers.size() - 1); A.selC = -1; end(); return; } }
  dropHint("Перетащи сюда эффект — на весь слой");
  end();
  acceptFx(L.fx);
}

// ───────── Композиция ─────────
inline void comp() {
  begin("Композиция");
  { ImVec2 a, b; pp::rowRect(40, a, b); std::string nm = A.compPath.empty() ? "Без названия" : u8(A.compPath.substr(A.compPath.find_last_of(L"\\/") + 1)); { const size_t d = nm.rfind(".ms2"); if (d != std::string::npos) nm.resize(d); }
    char t[200]; snprintf(t, sizeof t, "%s (%d×%d)", nm.c_str(), A.cmp.W, A.cmp.H); text(ImVec2(a.x + 8, a.y), b, t, F.f13b, C(0xffffff), 0);
    BtnStyle g; g.bg = 0xFFFFFFFF; g.bd = 0xFFFFFFFF; g.fg = 0xdddddd; g.f = F.f15; if (button("cset", ImVec2(b.x - 34, a.y + 8), ImVec2(26, 24), "⚙", g)) ImGui::OpenPopup("csize");
    if (ImGui::BeginPopup("csize")) { const int pr[][2] = {{1920, 1080}, {3840, 2160}, {1280, 720}, {2560, 1440}, {1536, 768}, {1080, 1920}};
      for (auto& p : pr) { char s[32]; snprintf(s, sizeof s, "%d × %d", p[0], p[1]); if (ImGui::MenuItem(s, nullptr, A.cmp.W == p[0] && A.cmp.H == p[1])) { A.cmp.W = p[0]; A.cmp.H = p[1]; } } ImGui::EndPopup(); }
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
  if (pp::section("cap", "Автопилот")) {
    { ImVec2 a, b; pp::rowRect(30, a, b); rowBgT(a, b); pp::label(a, b, "Направление");
      BtnStyle s; s.bg = 0xFFFFFFFF; s.bd = 0xFFFFFFFF; s.fg = 0xdddddd; s.f = F.f12; s.r = 2; s.onBg = pp::RAC; s.onFg = 0x0b0b0b; const float x = a.x + pp::LW + 8;
      if (button("apb", ImVec2(x, a.y + 3), ImVec2(36, 24), "◀◀", s, A.cmp.apDir == -1)) A.cmp.apDir = -1;
      BtnStyle o = s; o.f = F.f11b; if (button("apo", ImVec2(x + 40, a.y + 3), ImVec2(48, 24), "ВЫКЛ", o, A.cmp.apDir == 0)) A.cmp.apDir = 0;
      if (button("apf", ImVec2(x + 92, a.y + 3), ImVec2(36, 24), "▶▶", s, A.cmp.apDir == 1)) A.cmp.apDir = 1;
      if (button("apr", ImVec2(x + 140, a.y + 3), ImVec2(30, 24), "⤨", s, A.cmp.apDir == 2)) A.cmp.apDir = 2;
      ImGui::SetCursorScreenPos(ImVec2(a.x, b.y)); }
    static const char* durN[] = {"Самый длинный клип", "Первый слой", "4 удара", "8 ударов", "16 ударов"}; pp::select("Длительность", &A.cmp.apDur, durN, 5);
    pp::check("Цикл", &A.cmp.apLoop);
    std::vector<std::string> ln{"Нет"}; for (auto& L : A.layers) ln.push_back(L.name); std::vector<const char*> lp; for (auto& s : ln) lp.push_back(s.c_str());
    pp::select("Ведущий слой", &A.cmp.apLead, lp.data(), (int)lp.size());
  }
  if (pp::section("ccp", "Композиция")) { pp::slider("Мастер", &A.cmp.master, 0, 1); pp::slider("Скорость", &A.cmp.speed, 0, 4); pp::number("Темп, BPM", &A.cmp.bpm, 1, 20, 300, "%.1f"); }
  if (pp::section("cau", "Аудио")) {
    char f[32]; const float d = dB(A.cmp.vol); snprintf(f, sizeof f, d <= -98 ? "−∞ дБ" : "%+.1f дБ", d); std::string fm = f; for (auto& ch : fm) if (ch == '.') ch = ',';
    pp::slider("Громкость", &A.cmp.vol, 0, 2, fm.c_str(), 1);
    pp::slider("Панорама", &A.cmp.pan, -1, 1, A.cmp.pan == 0 ? "центр" : "%.0f", 100);
  }
  if (pp::section("cvi", "Видео")) {
    float w = float(A.cmp.W), h = float(A.cmp.H);
    if (pp::number("Ширина", &w, 1, 16, 16384)) A.cmp.W = int(w); if (pp::number("Высота", &h, 1, 16, 16384)) A.cmp.H = int(h);
  }
  xform("ctrf", A.cmp.xf, 0, 0);
  fxChain("sfx", A.cmp.fx); fxAdd(A.cmp.fx);
  dropHint("Перетащи сюда эффект — на всю композицию");
  end();
  acceptFx(A.cmp.fx);
}

}  // namespace pnl

// ───────── браузеры (вкладки справа внизу) ─────────
#include "browsers.hpp"
namespace pnl {
struct GenDrag { int gen, preset; };
inline void applyGenPreset(int g, int preset, PVals& v) {
  const m2::GenDef& G = m2::kGen[g]; v = defVals(G.par, G.np); if (preset < 0) return;
  auto pr = splitOpt(G.pre); if (preset >= (int)pr.size()) return; const std::string& s = pr[preset].second; size_t p = 0;
  while (p < s.size()) { size_t e = s.find(';', p); if (e == std::string::npos) e = s.size(); const std::string kv = s.substr(p, e - p); p = e + 1;
    const size_t q = kv.find('='); if (q == std::string::npos) continue; const std::string id = kv.substr(0, q), val = kv.substr(q + 1);
    for (int i = 0; i < G.np; i++) if (id == G.par[i].id) { float* x = &v[size_t(i) * 4]; const m2::PDef& P = G.par[i];
      if (P.t == 'c') hexTo(val.c_str(), x); else if (P.t == 's') { auto o = splitOpt(P.opt); for (size_t k = 0; k < o.size(); k++) if (o[k].first == val) x[0] = float(k); }
      else if (P.t == 'b') x[0] = val == "true" ? 1.f : 0.f; else x[0] = float(atof(val.c_str())); } }
}
inline void putGenCell(int li, int col, int g, int preset) { if (li < 0 || li >= (int)A.layers.size() || col < 0) return; Clip& K = A.layers[li].cells[col]; K = Clip(); K.gen = g; applyGenPreset(g, preset, K.gv);
  if (preset >= 0) { auto pr = splitOpt(m2::kGen[g].pre); if (preset < (int)pr.size()) K.name = pr[preset].first; } A.selL = li; A.selC = col; }
inline int freeCell(int li) { if (li < 0 || li >= (int)A.layers.size()) return -1; if (A.selC >= 0 && A.layers[li].cells[A.selC].empty()) return A.selC; for (int c = 0; c < COLS; c++) if (A.layers[li].cells[c].empty()) return c; return -1; }
inline void brBg() { const ImVec2 a = ImGui::GetWindowPos(), s = ImGui::GetWindowSize(); ImGui::GetWindowDrawList()->AddRectFilled(a, ImVec2(a.x + s.x, a.y + s.y), C(brw::BRBG)); }

inline void files() {
  static char q[96] = ""; static bool grid = false; brBg();
  const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
  const int r = brw::searchBar("fs", q, sizeof q, a, w, true, grid); if (r == 1) openFiles(); if (r == 2) grid = !grid;
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 47)); brw::beginList("fl");
  const std::string lq = lowerU8(q); std::vector<std::shared_ptr<Media>> l; { std::lock_guard<std::mutex> g(A.mm); l = A.media; }
  static int selM = -1; int shown = 0; const float cw = (ImGui::GetContentRegionAvail().x - 18) / 4;
  for (size_t i = 0; i < l.size(); i++) { auto& m = l[i]; if (!lq.empty() && lowerU8(m->name).find(lq) == std::string::npos) continue;
    std::string info = !m->ready ? "читаю…" : !m->err.empty() ? m->err : m->codec + " · " + std::to_string(m->w) + "×" + std::to_string(m->h) + " · " + fmtTime(m->dur);
    std::string nm = m->name; { const size_t d = nm.find_last_of('.'); if (d != std::string::npos) nm.resize(d); }
    int hit = 0; ImGui::PushID(m->id);
    if (grid) { if (shown % 4) ImGui::SameLine(0, 6); const ImVec2 p = ImGui::GetCursorScreenPos(); if (ImGui::InvisibleButton("##g", ImVec2(cw, cw * 9 / 16 + 20))) hit = 1; if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) hit = 2;
      DL()->AddRectFilled(p, ImVec2(p.x + cw, p.y + cw * 9 / 16), C(SLOTF)); if (auto t = A.thumbTex(*m)) DL()->AddImage((ImTextureID)(intptr_t)t, p, ImVec2(p.x + cw, p.y + cw * 9 / 16));
      if (selM == m->id) DL()->AddRect(p, ImVec2(p.x + cw, p.y + cw * 9 / 16 + 20), C(ACC), 3); text(ImVec2(p.x, p.y + cw * 9 / 16), ImVec2(p.x + cw, p.y + cw * 9 / 16 + 20), nm.c_str(), F.f11, C(INK), 0, 2); }
    else hit = brw::listItem("li", A.thumbTex(*m), nullptr, nm.c_str(), info.c_str(), selM == m->id);
    if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("MEDIA", &m->id, sizeof(int)); ImGui::TextUnformatted(m->name.c_str()); ImGui::EndDragDropSource(); }
    if (hit) selM = m->id;
    if (hit == 2) { const int c = freeCell(A.selL); if (c >= 0) { Clip& K = A.layers[A.selL].cells[c]; K = Clip(); K.media = m->id; A.selC = c; } }
    ImGui::PopID(); shown++; }
  if (!shown) brw::empty(lq.empty() ? "Перетащи сюда видео (HAP, DXV, ProRes, H.264…) и картинки или нажми +." : "Ничего не найдено");
  brw::endList();
}
inline void effects() {
  static char q[96] = ""; brBg(); const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x;
  if (brw::searchBar("es", q, sizeof q, a, w) == 1) ImGui::OpenPopup("fxadd2");
  ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + 47)); brw::beginList("el");
  const std::string lq = lowerU8(q);
  auto target = []() -> std::vector<FxInst>* { if (A.selL >= 0 && A.selL < (int)A.layers.size()) { if (A.selC >= 0 && !A.layers[A.selL].cells[A.selC].empty()) return &A.layers[A.selL].cells[A.selC].fx; return &A.layers[A.selL].fx; } return &A.cmp.fx; };
  for (int grp = 0; grp < 2; grp++) {
    std::vector<int> ids; for (int i = 0; i < m2::kFxN; i++) if (m2::kFx[i].notch == (grp == 1)) ids.push_back(i);
    std::sort(ids.begin(), ids.end(), [](int x, int y) { return wd(m2::kFx[x].n) < wd(m2::kFx[y].n); });
    if (!brw::category(grp ? "nfx" : "vfx", grp ? "NOTCH-СТИЛЬ" : "ВИДЕОЭФФЕКТЫ", (int)ids.size(), grp ? 0xff8a3d : brw::CATC, true) && lq.empty()) continue;
    for (int i : ids) { const m2::FxDef& D = m2::kFx[i]; auto pr = presetsOf(D);
      const bool me = lq.empty() || lowerU8(D.n).find(lq) != std::string::npos || lowerU8(D.en).find(lq) != std::string::npos;
      std::vector<int> kids; for (int k = 0; k < (int)pr.size(); k++) if (me || lowerU8(pr[k].first).find(lq) != std::string::npos) kids.push_back(k);
      if (!me && kids.empty()) continue;
      ImGui::PushID(i); ImGuiStorage* st = ImGui::GetStateStorage(); bool open = st->GetBool(ImGui::GetID("open"), !lq.empty());
      const int h = brw::node("n", D.n, D.en, 1, !kids.empty(), &open);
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
    std::vector<int> ids; for (int i = 0; i < m2::kGenN; i++) if (std::string(m2::kGen[i].n) != "Пусто") ids.push_back(i);
    ids.push_back(genByName("Пусто")); std::sort(ids.begin(), ids.end(), [](int x, int y) { return x >= 0 && y >= 0 && wd(m2::kGen[x].n) < wd(m2::kGen[y].n); });
    for (int g : ids) { if (g < 0) continue; const m2::GenDef& G = m2::kGen[g]; auto pr = splitOpt(G.pre);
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
    bool dummy = false;
    if (!ms::ndi::Lib::get().ok()) brw::node("nondi", "NDI (приём)", "нет библиотеки NDI", 1, false, &dummy);
    else if (cp.empty()) brw::node("nondi", "NDI (приём)", busy ? "поиск…" : "источников в сети нет", 1, false, &dummy);
    for (auto& n : cp) { ImGui::PushID(n.c_str()); const int h = brw::node("n", n.c_str(), "NDI", 1, false, &dummy);
      if (ImGui::BeginDragDropSource()) { ImGui::SetDragDropPayload("NDI", n.c_str(), n.size() + 1); ImGui::Text("● NDI %s", n.c_str()); ImGui::EndDragDropSource(); }
      if (h == 2) { const int c = freeCell(A.selL); if (c >= 0) { Clip& K = A.layers[A.selL].cells[c]; K = Clip(); K.ndi = n; A.selC = c; } }
      ImGui::PopID(); }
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
