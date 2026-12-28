// Медиасервер 2 — пресеты «Расширенного выхода» в формате Resolume Arena (Advanced Output .xml).
// Тот же файл открывается и у нас, и в Resolume: экраны (Screen), слайсы (Slice: InputRect/OutputRect с поворотом,
// цвет, Flip, Black BG, деформация — Homography и BezierWarper), устройство выхода (виртуальное / дисплей), общий Soft Edge.
// DMX-экраны Lumiverse (DmxScreen) наш движок пока не выводит — храним их как есть и пишем обратно, чтобы не потерять.
// Всё, чего нет в формате Resolume (маски, NDI, источники «превью»/«экран», соло, замок…), — в комментарии <!-- ms2:… -->,
// который Resolume пропускает: свой файл открывается у нас без потерь.
#pragma once

namespace rx {
struct Node { std::string name; std::vector<std::pair<std::string, std::string>> at; std::vector<Node> kids; size_t b = 0, e = 0;
  const char* a(const char* k, const char* def = "") const { for (auto& p : at) if (p.first == k) return p.second.c_str(); return def; }
  double num(const char* k, double def = 0) const { for (auto& p : at) if (p.first == k) return atof(p.second.c_str()); return def; }
  const Node* kid(const char* n, const char* nameAttr = nullptr) const { for (auto& k : kids) if (k.name == n && (!nameAttr || strcmp(k.a("name"), nameAttr) == 0)) return &k; return nullptr; }
};
inline std::string unesc(const std::string& s) { std::string o; o.reserve(s.size());
  for (size_t i = 0; i < s.size(); i++) { if (s[i] != '&') { o += s[i]; continue; } const size_t j = s.find(';', i); if (j == std::string::npos) { o += s[i]; continue; }
    const std::string e = s.substr(i + 1, j - i - 1); if (e == "amp") o += '&'; else if (e == "lt") o += '<'; else if (e == "gt") o += '>'; else if (e == "quot") o += '"'; else if (e == "apos") o += '\'';
    else if (!e.empty() && e[0] == '#') { unsigned long c = e.size() > 1 && (e[1] == 'x' || e[1] == 'X') ? strtoul(e.c_str() + 2, nullptr, 16) : strtoul(e.c_str() + 1, nullptr, 10);
      if (c < 0x80) o += char(c); else if (c < 0x800) { o += char(0xC0 | (c >> 6)); o += char(0x80 | (c & 63)); } else { o += char(0xE0 | (c >> 12)); o += char(0x80 | ((c >> 6) & 63)); o += char(0x80 | (c & 63)); } }
    else { o += s.substr(i, j - i + 1); } i = j; } return o; }
inline std::string esc(const std::string& s) { std::string o; for (char c : s) { if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;"; else o += c; } return o; }
/** Разбор XML (только то, что пишет Resolume: элементы, атрибуты, комментарии). Возвращает корень-обёртку. */
inline bool parse(const std::string& s, Node& root, std::string& comment) {
  root = Node(); std::vector<Node*> st{&root}; size_t i = 0; const size_t n = s.size();
  while (i < n) { const size_t lt = s.find('<', i); if (lt == std::string::npos) break; i = lt;
    if (s.compare(i, 4, "<!--") == 0) { const size_t e = s.find("-->", i + 4); if (e == std::string::npos) return false; if (comment.empty()) { const std::string c = s.substr(i + 4, e - i - 4); if (c.rfind(" ms2:", 0) == 0) comment = c.substr(5); } i = e + 3; continue; }
    if (s.compare(i, 2, "<?") == 0 || s.compare(i, 2, "<!") == 0) { const size_t e = s.find('>', i); if (e == std::string::npos) return false; i = e + 1; continue; }
    if (s.compare(i, 2, "</") == 0) { const size_t e = s.find('>', i); if (e == std::string::npos) return false; if (st.size() > 1) { st.back()->e = e + 1; st.pop_back(); } i = e + 1; continue; }
    Node nd; nd.b = i; size_t j = i + 1; while (j < n && !isspace((unsigned char)s[j]) && s[j] != '>' && s[j] != '/') j++; nd.name = s.substr(i + 1, j - i - 1);
    bool selfc = false;
    while (j < n) { while (j < n && isspace((unsigned char)s[j])) j++; if (j >= n) return false; if (s[j] == '/') { selfc = true; j++; continue; } if (s[j] == '>') { j++; break; }
      size_t k = j; while (k < n && s[k] != '=' && !isspace((unsigned char)s[k]) && s[k] != '>') k++; const std::string key = s.substr(j, k - j); while (k < n && s[k] != '"' && s[k] != '\'' && s[k] != '>') k++;
      if (k >= n || s[k] == '>') { j = k; continue; } const char q = s[k]; const size_t ve = s.find(q, k + 1); if (ve == std::string::npos) return false; nd.at.push_back({key, unesc(s.substr(k + 1, ve - k - 1))}); j = ve + 1; }
    st.back()->kids.push_back(std::move(nd)); Node* me = &st.back()->kids.back(); if (selfc) me->e = j; else st.push_back(me); i = j; }
  return !root.kids.empty(); }

// ─── значения параметров ───
inline const Node* param(const Node* ps, const char* nm) { if (!ps) return nullptr; for (auto& k : ps->kids) if (strcmp(k.a("name"), nm) == 0) return &k; return nullptr; }
inline double pval(const Node* ps, const char* nm, double def) { const Node* p = param(ps, nm); return p ? p->num("value", def) : def; }
inline std::string pstr(const Node* ps, const char* nm, const char* def = "") { const Node* p = param(ps, nm); return p ? p->a("value", def) : def; }
inline std::vector<std::pair<float, float>> verts(const Node* n) { std::vector<std::pair<float, float>> v; if (n) for (auto& k : n->kids) if (k.name == "v") v.push_back({float(k.num("x")), float(k.num("y"))}); return v; }
/** 4 угла (лв, пв, пн, лн) → центр, ширина, высота, поворот (как наш in/out[5]). */
inline void rectFrom(const std::vector<std::pair<float, float>>& v, float r[5]) { if (v.size() < 4) return;
  r[0] = (v[0].first + v[1].first + v[2].first + v[3].first) / 4; r[1] = (v[0].second + v[1].second + v[2].second + v[3].second) / 4;
  r[2] = std::hypot(v[1].first - v[0].first, v[1].second - v[0].second); r[3] = std::hypot(v[3].first - v[0].first, v[3].second - v[0].second);
  r[4] = std::atan2(v[1].second - v[0].second, v[1].first - v[0].first) * 180.f / 3.14159265f; if (std::fabs(r[4]) < 1e-3f) r[4] = 0; }
inline void rectCorners(const float r[5], float c[8]) { const float a = r[4] * 3.14159265f / 180, cs = std::cos(a), sn = std::sin(a), w = r[2] / 2, h = r[3] / 2;
  const float px[4] = {-w, w, w, -w}, py[4] = {-h, -h, h, h}; for (int i = 0; i < 4; i++) { c[2 * i] = r[0] + cs * px[i] - sn * py[i]; c[2 * i + 1] = r[1] + sn * px[i] + cs * py[i]; } }
/** Точка сетки (u,v ∈ 0..1) внутри четырёхугольника c (лв, пв, пн, лн). */
inline void bil(const float c[8], float u, float v, float& x, float& y) {
  const float tx = c[0] + (c[2] - c[0]) * u, ty = c[1] + (c[3] - c[1]) * u, bx = c[6] + (c[4] - c[6]) * u, by = c[7] + (c[5] - c[7]) * u; x = tx + (bx - tx) * v; y = ty + (by - ty) * v; }

// ─── свои поля в комментарии: base64 текста scrText ───
inline std::string b64(const std::string& s) { static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string o; int val = 0, bits = -6;
  for (unsigned char c : s) { val = (val << 8) + c; bits += 8; while (bits >= 0) { o += T[(val >> bits) & 63]; bits -= 6; } } if (bits > -6) o += T[((val << 8) >> (bits + 8)) & 63]; while (o.size() % 4) o += '='; return o; }
inline std::string unb64(const std::string& s) { std::string o; int val = 0, bits = -8; for (char c : s) { int d; if (c >= 'A' && c <= 'Z') d = c - 'A'; else if (c >= 'a' && c <= 'z') d = c - 'a' + 26; else if (c >= '0' && c <= '9') d = c - '0' + 52; else if (c == '+') d = 62; else if (c == '/') d = 63; else continue;
    val = (val << 6) + d; bits += 6; if (bits >= 0) { o += char((val >> bits) & 255); bits -= 8; } } return o; }
}  // namespace rx

bool gDmxDirty = false;  // DMX-экраны поправлены в окне — XML пересобрать (когда отпустили мышь / при сохранении)
std::vector<std::string> gResDmx;  // DMX-экраны (Lumiverse) из пресета Resolume — как есть, пишутся обратно
std::string gResInfo;  // что было при последнем открытии XML (для строки состояния)

/** Открыть XML пресета Resolume (или наш, записанный в том же формате). */
bool resImport(const std::string& xml, std::vector<Screen>& out, std::string& info) {
  rx::Node root; std::string cm; if (!rx::parse(xml, root, cm)) { info = "файл не похож на XML"; return false; }
  const rx::Node* xs = root.kid("XmlState"); const rx::Node* ss = xs ? xs->kid("ScreenSetup") : nullptr; const rx::Node* scs = ss ? ss->kid("screens") : nullptr;
  if (!scs) { info = "в файле нет раздела ScreenSetup/screens (это не пресет «Advanced Output»)"; return false; }
  gResDmx.clear(); gDmxDirty = false; int nScr = 0, nSl = 0, nDmx = 0, nFix = 0;
  for (auto& sc : scs->kids) if (sc.name == "DmxScreen") { gResDmx.push_back(xml.substr(sc.b, sc.e - sc.b)); nDmx++; std::function<void(const rx::Node&)> cnt = [&](const rx::Node& n) { if (n.name == "DmxSlice") nFix++; for (auto& k : n.kids) cnt(k); }; cnt(sc); }
  if (!cm.empty()) {  // наш файл: всё целиком из комментария (маски, NDI, соло…)
    const std::string t = rx::unb64(cm); std::vector<Screen> V; std::istringstream in(t); std::string line; while (std::getline(in, line)) { if (!line.empty() && line.back() == '\r') line.pop_back(); scrParse(line, V, true); }
    if (!V.empty()) { out = V; info = "экранов " + std::to_string(V.size()) + (nDmx ? ", DMX-экранов " + std::to_string(nDmx) + " (сохранены как есть)" : ""); return true; } }
  // общий Soft Edge (в Resolume он один на все слайсы)
  float sg[4] = {2, 2, 2, 1}, slum = 0.5f, spow = 2;
  if (const rx::Node* se = ss->kid("SoftEdging")) if (const rx::Node* p = se->kid("Params")) { sg[0] = float(rx::pval(p, "Gamma Red", 2)); sg[1] = float(rx::pval(p, "Gamma Green", 2)); sg[2] = float(rx::pval(p, "Gamma Blue", 2)); sg[3] = float(rx::pval(p, "Gamma", 1)); slum = float(rx::pval(p, "Luminance", .5)); spow = float(rx::pval(p, "Power", 2)); }
  const auto mons = listMonitors(); std::vector<Screen> V;
  for (auto& sc : scs->kids) { if (sc.name != "Screen") continue; Screen S; S.sl.clear();
    const rx::Node* pp0 = sc.kid("Params", "Params"); S.name = rx::pstr(pp0, "Name", sc.a("name")); if (S.name.empty()) S.name = sc.a("name", "Экран"); S.on = rx::pval(pp0, "Enabled", 1) != 0;
    S.op = float(rx::pval(sc.kid("Params", "Output"), "Opacity", 1));
    if (const rx::Node* od = sc.kid("OutputDevice")) for (auto& d : od->kids) {
      S.w = std::max(16, std::min(16384, int(d.num("width", 1920)))); S.h = std::max(16, std::min(16384, int(d.num("height", 1080))));
      if (const rx::Node* dp = d.kid("Params", "Params")) { if (rx::param(dp, "Width")) S.w = std::max(16, std::min(16384, int(rx::pval(dp, "Width", S.w)))); if (rx::param(dp, "Height")) S.h = std::max(16, std::min(16384, int(rx::pval(dp, "Height", S.h)))); }
      if (d.name == "OutputDeviceDisplay") {  // «Display N»: N-й монитор Windows, лучше — того же размера
        int want = -1; const char* nm = d.a("name"); const char* dg = nm; while (*dg && !isdigit((unsigned char)*dg)) dg++; if (*dg) want = atoi(dg) - 1;
        int pick = -1; for (int i = 0; i < (int)mons.size(); i++) { const int w = mons[size_t(i)].r.right - mons[size_t(i)].r.left, h = mons[size_t(i)].r.bottom - mons[size_t(i)].r.top; if (w == S.w && h == S.h && (pick < 0 || i == want)) pick = i; }
        if (pick < 0 && want >= 0 && want < (int)mons.size()) pick = want;
        if (pick >= 0) { S.hasMon = true; S.mon = mons[size_t(pick)].r; } }
      break; }
    if (const rx::Node* ly = sc.kid("layers")) for (auto& s : ly->kids) { if (s.name != "Slice") continue; Slice l;
      const rx::Node* pc = s.kid("Params", "Common"); const rx::Node* pi = s.kid("Params", "Input"); const rx::Node* po = s.kid("Params", "Output");
      l.name = rx::pstr(pc, "Name", "Слайс"); l.on = rx::pval(pc, "Enabled", 1) != 0;
      { const std::string src = rx::pstr(pi, "Input Source", "0:1"); const int t = atoi(src.c_str()); const size_t c = src.find(':'); const int k = c == std::string::npos ? 1 : atoi(src.c_str() + c + 1);
        l.src = (t == 3 && k >= 1 && k <= 60) ? k - 1 : -1; }  // 0:1 — композиция, 3:N — слой N
      l.soft = rx::pval(pi, "SoftEdgeEnable", 0) != 0;
      l.flip = int(rx::pval(po, "Flip", 0)); l.br = float(rx::pval(po, "Brightness", 0) * 100); l.ct = float(rx::pval(po, "Contrast", 0) * 100);
      l.rgb[0] = float(rx::pval(po, "Red", 0) * 100); l.rgb[1] = float(rx::pval(po, "Green", 0) * 100); l.rgb[2] = float(rx::pval(po, "Blue", 0) * 100);
      l.bbg = rx::pval(po, "Black BG", 0) != 0; l.blc[0] = float(rx::pval(po, "BRed", 0)); l.blc[1] = float(rx::pval(po, "BGreen", 0)); l.blc[2] = float(rx::pval(po, "BBlue", 0));
      for (int i = 0; i < 4; i++) l.sg[i] = sg[i]; l.slum = slum; l.spow = spow;
      const auto vin = rx::verts(s.kid("InputRect")), vout = rx::verts(s.kid("OutputRect")); rx::rectFrom(vin, l.in); rx::rectFrom(vout, l.out);
      if (const rx::Node* wr = s.kid("Warper")) {
        float oc[8]; rx::rectCorners(l.out, oc);
        if (const rx::Node* h = wr->kid("Homography")) { const auto src = rx::verts(h->kid("src")), dst = rx::verts(h->kid("dst"));
          if (dst.size() == 4 && src.size() == 4) { float d = 0; for (int i = 0; i < 4; i++) d = std::max(d, std::fabs(dst[size_t(i)].first - src[size_t(i)].first) + std::fabs(dst[size_t(i)].second - src[size_t(i)].second));
            if (d > 0.5f) { l.corner = true; for (int i = 0; i < 4; i++) { l.pts[2 * i] = dst[size_t(i)].first; l.pts[2 * i + 1] = dst[size_t(i)].second; } l.gx = l.gy = 1; } } }
        if (const rx::Node* bz = wr->kid("BezierWarper")) { const int cw = int(bz->num("controlWidth", 4)), ch = int(bz->num("controlHeight", 4)); const auto g = rx::verts(bz->kid("vertices"));
          if (cw >= 2 && ch >= 2 && cw <= 17 && ch <= 17 && g.size() == size_t(cw * ch)) { float d = 0;
            for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) { float ex, ey; rx::bil(l.corner ? l.pts : oc, float(x) / (cw - 1), float(y) / (ch - 1), ex, ey); const auto& p = g[size_t(y * cw + x)]; d = std::max(d, std::fabs(p.first - ex) + std::fabs(p.second - ey)); }
            if (d > 0.5f) { l.corner = true; l.gx = cw - 1; l.gy = ch - 1; l.wp.resize(size_t(2 * cw * ch)); for (size_t i = 0; i < g.size(); i++) { l.wp[2 * i] = g[i].first; l.wp[2 * i + 1] = g[i].second; }
              const int cI[4][2] = {{0, 0}, {cw - 1, 0}, {cw - 1, ch - 1}, {0, ch - 1}}; for (int c = 0; c < 4; c++) { const auto& p = g[size_t(cI[c][1] * cw + cI[c][0])]; l.pts[2 * c] = p.first; l.pts[2 * c + 1] = p.second; }
              const rx::Node* wp = wr->kid("Params", "Warper"); l.bez = rx::pstr(wp, "Point Mode", "PM_LINEAR") != "PM_LINEAR"; } } } }
      S.sl.push_back(l); nSl++; }
    V.push_back(S); nScr++; }
  if (V.empty() && !nDmx) { info = "в пресете нет экранов"; return false; }
  out = V; info = "экранов " + std::to_string(nScr) + ", слайсов " + std::to_string(nSl) + (nDmx ? ", DMX-экранов " + std::to_string(nDmx) + " (светильников " + std::to_string(nFix) + ") — сохранены как есть" : "");
  return true; }

void dmxFlush();  // dmxout.hpp: свои правки DMX-экранов — в XML перед записью
/** Записать экраны в XML Resolume Advanced Output (+ наш комментарий с полными данными). */
std::string resExport(const std::vector<Screen>& V, const std::string& name) {
  dmxFlush();
  std::ostringstream o; o.precision(9); unsigned long long uid = 1798000000000ULL + (unsigned long long)(GetTickCount64() % 100000000ULL) * 10;
  auto T = [&](int n) { for (int i = 0; i < n; i++) o << '\t'; };
  auto PR = [&](int d, const char* nm, double def, double val, double mn, double mx, const char* alt = nullptr) { T(d); o << "<ParamRange name=\"" << nm << "\""; if (alt) o << " altName=\"" << alt << "\""; o << " T=\"DOUBLE\" default=\"" << def << "\" value=\"" << val << "\">\n";
    T(d + 1); o << "<PhaseSourceStatic name=\"PhaseSourceStatic\"/>\n"; T(d + 1); o << "<BehaviourDouble name=\"BehaviourDouble\"/>\n";
    for (const char* r : {"defaultRange", "minMax", "startStop"}) { T(d + 1); o << "<ValueRange name=\"" << r << "\" min=\"" << mn << "\" max=\"" << mx << "\"/>\n"; } T(d); o << "</ParamRange>\n"; };
  auto P = [&](int d, const char* nm, const char* t, const std::string& def, const std::string& val) { T(d); o << "<Param name=\"" << nm << "\" T=\"" << t << "\" default=\"" << rx::esc(def) << "\" value=\"" << rx::esc(val) << "\"/>\n"; };
  auto VS = [&](int d, const char* tag, const float* c, int n, const char* extra = "") { T(d); o << "<" << tag << extra << ">\n"; for (int i = 0; i < n; i++) { T(d + 1); o << "<v x=\"" << c[2 * i] << "\" y=\"" << c[2 * i + 1] << "\"/>\n"; } T(d); o << "</" << tag << ">\n"; };
  const auto mons = listMonitors();
  o << "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<XmlState name=\"" << rx::esc(name) << "\">\n";
  o << "\t<versionInfo name=\"Resolume Arena\" majorVersion=\"7\" minorVersion=\"18\" microVersion=\"0\" revision=\"29174\"/>\n";
  o << "\t<!-- ms2:" << rx::b64(scrText(V)) << " -->\n";
  o << "\t<ScreenSetup name=\"ScreenSetup\">\n\t\t<Params name=\"ScreenSetupParams\"/>\n\t\t<CurrentCompositionTextureSize width=\"" << A.cmp.W << "\" height=\"" << A.cmp.H << "\"/>\n\t\t<screens>\n";
  int vn = 0;
  for (auto& S : V) { o << "\t\t\t<Screen name=\"" << rx::esc(S.name) << "\" uniqueId=\"" << uid++ << "\">\n";
    o << "\t\t\t\t<Params name=\"Params\">\n"; P(5, "Name", "STRING", "", S.name); P(5, "Enabled", "BOOL", "1", S.on ? "1" : "0"); P(5, "Hidden", "BOOL", "0", "0"); o << "\t\t\t\t</Params>\n";
    o << "\t\t\t\t<Params name=\"Output\">\n"; PR(5, "Opacity", 1, S.op, 0, 1); for (const char* n : {"Brightness", "Contrast", "Red", "Green", "Blue"}) PR(5, n, 0, 0, -1, 1); o << "\t\t\t\t</Params>\n";
    o << "\t\t\t\t<guides>\n"; for (int g = 0; g < 2; g++) { o << "\t\t\t\t\t<ScreenGuide name=\"ScreenGuide\" type=\"" << g << "\">\n\t\t\t\t\t\t<Params name=\"Params\">\n\t\t\t\t\t\t\t<ParamPixels name=\"Image\"/>\n"; PR(7, "Opacity", .25, .25, 0, 1); o << "\t\t\t\t\t\t</Params>\n\t\t\t\t\t</ScreenGuide>\n"; } o << "\t\t\t\t</guides>\n";
    o << "\t\t\t\t<layers>\n";
    for (auto& l : S.sl) { o << "\t\t\t\t\t<Slice uniqueId=\"" << uid++ << "\">\n";
      o << "\t\t\t\t\t\t<Params name=\"Common\">\n"; P(7, "Name", "STRING", "Layer", l.name); P(7, "Enabled", "BOOL", "1", l.on ? "1" : "0"); o << "\t\t\t\t\t\t</Params>\n";
      o << "\t\t\t\t\t\t<Params name=\"Input\">\n"; { const std::string src = l.src >= 0 && l.src < 60 ? "3:" + std::to_string(l.src + 1) : "0:1"; T(7); o << "<ParamChoice name=\"Input Source\" default=\"0:1\" value=\"" << src << "\" storeChoices=\"0\"/>\n"; }
      P(7, "Input Opacity", "BOOL", "1", "1"); P(7, "Input Bypass/Solo", "BOOL", "1", "1"); P(7, "SoftEdgeEnable", "BOOL", "0", l.soft ? "1" : "0"); o << "\t\t\t\t\t\t</Params>\n";
      o << "\t\t\t\t\t\t<Params name=\"Output\">\n"; T(7); o << "<Param name=\"Flip\" T=\"UINT8\" default=\"0\" value=\"" << l.flip << "\"/>\n";
      PR(7, "Brightness", 0, l.br / 100, -1, 1); PR(7, "Contrast", 0, l.ct / 100, -1, 1); PR(7, "Red", 0, l.rgb[0] / 100, -1, 1); PR(7, "Green", 0, l.rgb[1] / 100, -1, 1); PR(7, "Blue", 0, l.rgb[2] / 100, -1, 1);
      P(7, "Is Key", "BOOL", "0", "0"); P(7, "Black BG", "BOOL", "0", l.bbg ? "1" : "0");
      PR(7, "BRed", 0, l.blc[0], 0, 0.4, "Red"); PR(7, "BGreen", 0, l.blc[1], 0, 0.4, "Green"); PR(7, "BBlue", 0, l.blc[2], 0, 0.4, "Blue"); o << "\t\t\t\t\t\t</Params>\n";
      float ic[8], oc[8]; rx::rectCorners(l.in, ic); rx::rectCorners(l.out, oc);
      char ori[48]; snprintf(ori, sizeof ori, " orientation=\"%.9g\"", l.in[4] * 3.14159265 / 180); VS(6, "InputRect", ic, 4, ori); snprintf(ori, sizeof ori, " orientation=\"%.9g\"", l.out[4] * 3.14159265 / 180); VS(6, "OutputRect", oc, 4, ori);
      const bool grid = l.corner && (l.gx > 1 || l.gy > 1) && l.wp.size() == size_t(2 * (l.gx + 1) * (l.gy + 1));
      const int cw = grid ? l.gx + 1 : 4, ch = grid ? l.gy + 1 : 4; std::vector<float> g(size_t(2 * cw * ch));
      if (grid) g = l.wp; else for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) rx::bil(l.corner ? l.pts : oc, float(x) / (cw - 1), float(y) / (ch - 1), g[size_t(2 * (y * cw + x))], g[size_t(2 * (y * cw + x) + 1)]);
      o << "\t\t\t\t\t\t<Warper>\n\t\t\t\t\t\t\t<Params name=\"Warper\">\n"; T(8); o << "<ParamChoice name=\"Point Mode\" default=\"PM_LINEAR\" value=\"" << (grid && l.bez ? "PM_BEZIER" : "PM_LINEAR") << "\" storeChoices=\"0\"/>\n";
      T(8); o << "<Param name=\"Flip\" T=\"UINT8\" default=\"0\" value=\"0\"/>\n\t\t\t\t\t\t\t</Params>\n";
      T(7); o << "<BezierWarper controlWidth=\"" << cw << "\" controlHeight=\"" << ch << "\">\n"; VS(8, "vertices", g.data(), cw * ch); T(7); o << "</BezierWarper>\n";
      T(7); o << "<Homography>\n"; VS(8, "src", oc, 4); VS(8, "dst", l.corner && !grid ? l.pts : oc, 4); T(7); o << "</Homography>\n\t\t\t\t\t\t</Warper>\n";
      o << "\t\t\t\t\t</Slice>\n"; }
    o << "\t\t\t\t</layers>\n\t\t\t\t<OutputDevice>\n";
    int mi = -1; if (S.hasMon) for (int i = 0; i < (int)mons.size(); i++) if (EqualRect(&mons[size_t(i)].r, &S.mon)) mi = i;
    if (mi >= 0) { o << "\t\t\t\t\t<OutputDeviceDisplay name=\"Display " << mi + 1 << "\" deviceId=\"\\\\.\\DISPLAY" << mi + 1 << "\" idHash=\"0\" fullscreen=\"1\" width=\"" << S.w << "\" height=\"" << S.h << "\">\n\t\t\t\t\t\t<Params name=\"Params\">\n";
      PR(7, "Delay", 0, 0, 0, 0.1); o << "\t\t\t\t\t\t</Params>\n\t\t\t\t\t</OutputDeviceDisplay>\n"; }
    else { vn++; o << "\t\t\t\t\t<OutputDeviceVirtual name=\"" << rx::esc(S.name) << "\" deviceId=\"VirtualScreen " << vn << "\" idHash=\"" << 10094742552620344503ULL + (unsigned long long)vn << "\" width=\"" << S.w << "\" height=\"" << S.h << "\">\n\t\t\t\t\t\t<Params name=\"Params\">\n";
      PR(7, "Width", 1920, S.w, 1, 32768); PR(7, "Height", 1080, S.h, 1, 32768); o << "\t\t\t\t\t\t</Params>\n\t\t\t\t\t</OutputDeviceVirtual>\n"; }
    o << "\t\t\t\t</OutputDevice>\n\t\t\t</Screen>\n"; }
  for (auto& d : gResDmx) o << "\t\t\t" << d << "\n";  // DMX-экраны Resolume — как были
  const Slice* f = nullptr; for (auto& S : V) if (!S.sl.empty()) { f = &S.sl[0]; break; } Slice def; if (!f) f = &def;
  o << "\t\t</screens>\n\t\t<SoftEdging>\n\t\t\t<Params name=\"Soft Edge\">\n";
  PR(4, "Gamma Red", 2, f->sg[0], 1, 3); PR(4, "Gamma Green", 2, f->sg[1], 1, 3); PR(4, "Gamma Blue", 2, f->sg[2], 1, 3); PR(4, "Gamma", 1, f->sg[3], 0, 1); PR(4, "Luminance", .5, f->slum, 0, 1); PR(4, "Power", 2, f->spow, 0.1, 7);
  o << "\t\t\t</Params>\n\t\t</SoftEdging>\n\t</ScreenSetup>\n</XmlState>\n";
  return o.str(); }
/** Папка пресетов Resolume Arena: «Документы\Resolume Arena\Presets\Advanced Output\». */
std::wstring resPresetDir() { PWSTR p = nullptr; std::wstring d; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &p)) && p) { d = std::wstring(p) + L"\\Resolume Arena\\Presets\\Advanced Output\\"; CoTaskMemFree(p); } return d; }
