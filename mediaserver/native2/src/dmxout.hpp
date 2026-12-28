// Медиасервер 2 — вывод DMX-экранов Resolume (Lumiverse) по Art-Net: пиксельные карты светильников из пресета «Расширенного выхода».
// Каждый DmxScreen — свой узел (TargetIP) и начальная вселенная (Net/Subnet/Universe); каналы светильников сквозные, после 512 — следующая вселенная.
// Кадр композиции забираем уменьшенным и с задержкой в пару кадров (кольцо из трёх текстур, как NDI) — вывод не тормозит.
#pragma once

struct DmxFix { std::string name; bool on = true; float in[5] = {0, 0, 1, 1, 0}; int w = 1, h = 1, start = 1, dist = 170; std::string fmt = "rgb"; float gamma = 2.5f; };
struct DmxScr { std::string name; bool on = true; float op = 1; int port = 0; uint32_t ip = 0; bool ipOn = false; double fps = 30; std::vector<DmxFix> fx; int universes = 0; int lum = 0; };
std::vector<DmxScr> DMXO; size_t gDmxSig = 0;  // разобранные DMX-экраны и «подпись» сырых, по которой видно, что пресет сменился
bool gDmxSend = true;  // «Отправлять DMX по Art-Net»
bool gDmxRev = false;  // «Перевернуть порядок пикселей» (если полосы идут не с той стороны)
std::string gDmxInfo; long long gDmxPk = 0;  // для строки в «Расширенном выходе»: что и куда уходит

/** Порядок пикселей Resolume («Distribution»): четыре пары битов — начало по X, по Y, сначала по вертикали, «змейка». 170 = 10·10·10·10 — сверху слева по строкам. */
inline void dmxPixXY(int k, int w, int h, int dist, bool rev, int& x, int& y) {
  const bool right = ((dist >> 6) & 3) == 1, bottom = (((dist >> 4) & 3) == 1) != rev, vert = ((dist >> 2) & 3) == 1, snake = (dist & 3) == 1;
  int a, b; if (vert) { a = k / std::max(1, h); b = k % std::max(1, h); if (snake && (a & 1)) b = h - 1 - b; x = a; y = b; }
  else { a = k / std::max(1, w); b = k % std::max(1, w); if (snake && (a & 1)) b = w - 1 - b; y = a; x = b; }
  if (right) x = w - 1 - x; if (bottom) y = h - 1 - y; }

void dmxParse() {
  size_t sig = gResDmx.size(); for (auto& r : gResDmx) sig = sig * 131 + std::hash<std::string>()(r);
  if (gDmxDirty || sig == gDmxSig) return; gDmxSig = sig; DMXO.clear();
  for (auto& raw : gResDmx) { rx::Node root; std::string cm; if (!rx::parse(raw, root, cm) || root.kids.empty()) continue; const rx::Node& S = root.kids[0]; DmxScr D; D.lum = atoi(S.a("LumiverseId", "0"));
    const rx::Node* pp0 = S.kid("Params", "Params"); D.name = rx::pstr(pp0, "Name", S.a("name", "Lumiverse")); D.on = rx::pval(pp0, "Enabled", 1) != 0; D.op = float(rx::pval(S.kid("Params", "Output"), "Opacity", 1));
    std::function<const rx::Node*(const rx::Node&, const char*)> find = [&](const rx::Node& n, const char* t) -> const rx::Node* { if (n.name == t) return &n; for (auto& k : n.kids) if (const rx::Node* f = find(k, t)) return f; return nullptr; };
    if (const rx::Node* dv = find(S, "OutputDeviceDmx")) { if (const rx::Node* p = dv->kid("Params", "Params")) D.fps = std::max(1.0, std::min(60.0, rx::pval(p, "Framerate", 30))); }
    if (const rx::Node* op = find(S, "DmxOutputParams")) { const std::string tip = rx::pstr(op, "TargetIP", "TT_DISABLED");
      if (tip.rfind("TT_IP", 0) == 0) { const unsigned long v = strtoul(tip.c_str() + 5 + strspn(tip.c_str() + 5, "\r\n\t "), nullptr, 10); D.ip = uint32_t(v); D.ipOn = v != 0; }  // число — байты адреса подряд: 50331650 → 2.0.0.3
      else if (tip.find("BROADCAST") != std::string::npos) { D.ip = 0xFFFFFFFFu; D.ipOn = true; }
      D.port = (int(rx::pval(op, "Net", 0)) & 127) * 256 + (int(rx::pval(op, "Subnet", 0)) & 15) * 16 + (int(rx::pval(op, "Universe", 0)) & 15); }
    if (const rx::Node* ly = S.kid("layers")) for (auto& s : ly->kids) { if (s.name != "DmxSlice") continue; DmxFix F;
      const rx::Node* pc = s.kid("Params", "Common"); const rx::Node* pi = s.kid("Params", "Input"); F.name = rx::pstr(pc, "Name", "Fixture"); F.on = rx::pval(pc, "Enabled", 1) != 0;
      F.start = std::max(1, int(rx::pval(pi, "Start Channel", 1))); rx::rectFrom(rx::verts(s.kid("InputRect")), F.in);
      if (const rx::Node* px = find(s, "ParamFixturePixels")) { F.w = std::max(1, int(rx::pval(px, "Width", 1))); F.h = std::max(1, int(rx::pval(px, "Height", 1))); F.fmt = rx::pstr(px, "Color Format", "rgb"); F.dist = int(rx::pval(px, "Distribution", 170)); F.gamma = float(rx::pval(px, "Gamma", 2.5)); }
      if (F.fmt.empty()) F.fmt = "rgb"; for (auto& c : F.fmt) c = char(tolower((unsigned char)c));
      const int endCh = F.start - 1 + F.w * F.h * int(F.fmt.size()); D.universes = std::max(D.universes, (endCh + 511) / 512); D.fx.push_back(F); }
    DMXO.push_back(D); } }

/** Кадр композиции в памяти (уменьшенный) — для выборки пикселей светильников. */
struct DmxGrab { RtTex rt; ComPtr<ID3D11Texture2D> st[3]; bool have[3] = {}; int k = 0, w = 0, h = 0; std::vector<uint8_t> px; bool ok = false; } DGR;
bool dmxGrab() { ID3D11ShaderResourceView* src = A.comp.outSrv(); if (!src || A.cmp.W <= 0) return false;
  const float sc = std::min(1.f, 1024.f / float(std::max(A.cmp.W, A.cmp.H))); const int w = std::max(16, int(A.cmp.W * sc)), h = std::max(16, int(A.cmp.H * sc));
  if (w != DGR.w || h != DGR.h) { DGR.w = w; DGR.h = h; DGR.k = 0; for (auto& b : DGR.have) b = false; DGR.ok = false; if (!makeRt(DGR.rt, w, h)) { DGR.w = 0; return false; }
    D3D11_TEXTURE2D_DESC d; DGR.rt.t->GetDesc(&d); d.BindFlags = 0; d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0;
    for (auto& t : DGR.st) { t.Reset(); if (FAILED(A.dev->CreateTexture2D(&d, nullptr, &t))) { DGR.w = 0; return false; } } }
  blitTo(src, DGR.rt); A.ctx->CopyResource(DGR.st[DGR.k].Get(), DGR.rt.t.Get()); DGR.have[DGR.k] = true; const int r = (DGR.k + 1) % 3; DGR.k = r; if (!DGR.have[r]) return DGR.ok;
  D3D11_MAPPED_SUBRESOURCE m; if (FAILED(A.ctx->Map(DGR.st[r].Get(), 0, D3D11_MAP_READ, 0, &m))) return DGR.ok;
  DGR.px.resize(size_t(w) * h * 4); for (int y = 0; y < h; y++) memcpy(&DGR.px[size_t(y) * w * 4], (const uint8_t*)m.pData + size_t(y) * m.RowPitch, size_t(w) * 4);
  A.ctx->Unmap(DGR.st[r].Get(), 0); DGR.ok = true; return true; }

/** Средний цвет клетки светильника: точки внутри неё (с учётом поворота входа), в координатах композиции. */
inline void dmxSample(const DmxFix& F, int x, int y, float out[3]) {
  out[0] = out[1] = out[2] = 0; if (!DGR.ok) return; const float sx = float(DGR.w) / A.cmp.W, sy = float(DGR.h) / A.cmp.H;
  const float a = F.in[4] * 3.14159265f / 180, cs = std::cos(a), sn = std::sin(a); const float cw = F.in[2] / F.w, chh = F.in[3] / F.h;
  const int N = 3; int n = 0; float acc[3] = {0, 0, 0};
  for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { const float lx = -F.in[2] / 2 + cw * (x + (i + .5f) / N), ly = -F.in[3] / 2 + chh * (y + (j + .5f) / N);
      const float X = (F.in[0] + cs * lx - sn * ly) * sx, Y = (F.in[1] + sn * lx + cs * ly) * sy; const int px = int(X), py = int(Y);
      if (px < 0 || py < 0 || px >= DGR.w || py >= DGR.h) continue; const uint8_t* q = &DGR.px[(size_t(py) * DGR.w + px) * 4]; acc[0] += q[0]; acc[1] += q[1]; acc[2] += q[2]; n++; }
  if (n) for (int c = 0; c < 3; c++) out[c] = acc[c] / n; }

SOCKET gDmxSock = INVALID_SOCKET;
void dmxSendUni(uint32_t ip, int port, const uint8_t* d512, uint8_t seq) {
  if (gDmxSock == INVALID_SOCKET) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); gDmxSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (gDmxSock == INVALID_SOCKET) return; BOOL b = TRUE; setsockopt(gDmxSock, SOL_SOCKET, SO_BROADCAST, (const char*)&b, sizeof b); }
  uint8_t p[18 + 512] = {'A', 'r', 't', '-', 'N', 'e', 't', 0, 0x00, 0x50, 0, 14, seq, 0, uint8_t(port & 255), uint8_t((port >> 8) & 127), 0x02, 0x00};  // ArtDmx, 512 каналов
  memcpy(p + 18, d512, 512); sockaddr_in to = {}; to.sin_family = AF_INET; to.sin_port = htons(6454); to.sin_addr.s_addr = ip;  // байты адреса уже в порядке сети (2.0.0.3)
  sendto(gDmxSock, (const char*)p, sizeof p, 0, (sockaddr*)&to, sizeof to); gDmxPk++; }

/** Собрать вселенные одного DMX-экрана из кадра (общая часть и для отправки, и для проверки). */
void dmxBuild(const DmxScr& D, std::vector<std::array<uint8_t, 512>>& U) {
  U.assign(size_t(std::max(1, D.universes)), {}); for (auto& u : U) u.fill(0); if (!D.on) return;
  for (auto& F : D.fx) { if (!F.on) continue; const int cpp = (int)F.fmt.size(); float lut[256]; for (int v = 0; v < 256; v++) lut[v] = 255.f * std::pow(v / 255.f, F.gamma);
    for (int k = 0; k < F.w * F.h; k++) { int x, y; dmxPixXY(k, F.w, F.h, F.dist, gDmxRev, x, y); float c[3]; dmxSample(F, x, y, c);
      for (int q = 0; q < 3; q++) c[q] = lut[std::max(0, std::min(255, int(c[q] * D.op + .5f)))];
      const float wv = std::min(c[0], std::min(c[1], c[2]));
      for (int ch = 0; ch < cpp; ch++) { const int abs = F.start - 1 + k * cpp + ch; const size_t u = size_t(abs / 512); if (u >= U.size()) continue;
        const char f = F.fmt[size_t(ch)]; const float v = f == 'r' ? c[0] - (F.fmt.find('w') != std::string::npos ? wv : 0) : f == 'g' ? c[1] - (F.fmt.find('w') != std::string::npos ? wv : 0) : f == 'b' ? c[2] - (F.fmt.find('w') != std::string::npos ? wv : 0) : f == 'w' ? wv : f == 'l' || f == 'i' ? (c[0] + c[1] + c[2]) / 3 : 0;
        U[u][size_t(abs % 512)] = uint8_t(std::max(0.f, std::min(255.f, v + .5f))); } } } }

/** Каждый кадр: если в пресете есть DMX-экраны с адресом — забрать кадр и отправить по Art-Net с их частотой. */
void dmxOutStep() {
  if (gDmxDirty && !ImGui::IsMouseDown(0)) dmxFlush(); dmxParse(); if (DMXO.empty()) { gDmxInfo.clear(); return; }
  int fix = 0, uni = 0, live = 0; for (auto& D : DMXO) { fix += (int)D.fx.size(); uni += D.universes; live += D.on && D.ipOn; }
  char b[160]; snprintf(b, sizeof b, "светильников %d, вселенных %d, на узлы: %d из %zu%s", fix, uni, live, DMXO.size(), gDmxSend && live ? "" : " — не отправляется"); gDmxInfo = b;
  if (!gDmxSend || !live || A.selftest) return;
  static double last = 0; double fps = 30; for (auto& D : DMXO) fps = std::max(fps, D.fps); const double now = tcx::nowS(); if (now - last < 1.0 / fps - 0.001) { dmxGrab(); return; } last = now;
  if (!dmxGrab() && !DGR.ok) return; static uint8_t seq = 0; seq = uint8_t(seq % 255 + 1);
  std::vector<std::array<uint8_t, 512>> U; for (auto& D : DMXO) { if (!D.on || !D.ipOn) continue; dmxBuild(D, U); for (size_t u = 0; u < U.size(); u++) dmxSendUni(D.ip, D.port + int(u), U[u].data(), seq); } }
/** Адрес узла словами: 2.0.0.3 (или «выключен»). */
inline std::string dmxIpStr(const DmxScr& D) { if (!D.ipOn) return "выключен"; if (D.ip == 0xFFFFFFFFu) return "всем (broadcast)"; char b[32]; snprintf(b, sizeof b, "%u.%u.%u.%u", D.ip & 255, (D.ip >> 8) & 255, (D.ip >> 16) & 255, D.ip >> 24); return b; }

// ───────── «Редактор фикстур»: новый DMX-экран (Lumiverse) прямо у нас — в формате Resolume ─────────
struct DmxGen { char name[64] = "Lumiverse"; char ip[32] = "2.0.0.3"; int net = 0, sub = 0, uni = 0; int pw = 1, ph = 64 /*пикселей в светильнике*/; int fmt = 0 /*rgb, rgbw, grb, brg, w*/;
  int startX = 0 /*0 слева, 1 справа*/, startY = 0 /*0 сверху, 1 снизу*/, vert = 1 /*сначала по вертикали*/, snake = 0; float gamma = 2.5f; int count = 64, arr = 0 /*0 полосы слева направо, 1 ряды сверху вниз*/;
  float area[4] = {0, 0, 1920, 1080}; bool noSplit = true /*светильник не рвётся через границу вселенной*/; double fps = 30; };
inline const char* kDmxFmt[] = {"rgb", "rgbw", "grb", "brg", "w"};
inline int dmxDist(const DmxGen& g) { return ((g.startX ? 1 : 2) << 6) | ((g.startY ? 1 : 2) << 4) | ((g.vert ? 1 : 2) << 2) | (g.snake ? 1 : 2); }
/** Каналы светильников: подряд; если светильник не влезает в остаток вселенной — с начала следующей (как в твоих пресетах: 1, 193, 513…). */
inline std::vector<int> dmxStarts(const DmxGen& g) { const int cpp = (int)strlen(kDmxFmt[std::max(0, std::min(4, g.fmt))]), len = g.pw * g.ph * cpp; std::vector<int> st; int ch = 1;
  for (int i = 0; i < g.count; i++) { if (g.noSplit && len <= 512 && (ch - 1) % 512 + len > 512) ch = ((ch - 1) / 512 + 1) * 512 + 1; st.push_back(ch); ch += len; } return st; }
inline uint32_t dmxIpParse(const char* s) { unsigned a = 0, b = 0, c = 0, d = 0; if (sscanf(s, "%u.%u.%u.%u", &a, &b, &c, &d) != 4) return 0; return (a & 255) | ((b & 255) << 8) | ((c & 255) << 16) | ((d & 255) << 24); }
/** Расстановка из окна «Много светильников» → наши данные (светильники по порядку, каналы без разрыва). */
DmxScr dmxFromGen(const DmxGen& g, int lumId) { DmxScr D; D.name = g.name; D.lum = lumId; D.fps = g.fps; D.port = g.net * 256 + g.sub * 16 + g.uni; D.ip = dmxIpParse(g.ip); D.ipOn = D.ip != 0;
  const std::string fmt = kDmxFmt[std::max(0, std::min(4, g.fmt))]; const auto st = dmxStarts(g);
  for (int i = 0; i < g.count; i++) { DmxFix F; float x0, y0, w, h; if (g.arr == 0) { w = g.area[2] / g.count; h = g.area[3]; x0 = g.area[0] + w * i; y0 = g.area[1]; } else { w = g.area[2]; h = g.area[3] / g.count; x0 = g.area[0]; y0 = g.area[1] + h * i; }
    F.in[0] = x0 + w / 2; F.in[1] = y0 + h / 2; F.in[2] = w; F.in[3] = h; F.in[4] = 0; F.w = g.pw; F.h = g.ph; F.fmt = fmt; F.dist = dmxDist(g); F.gamma = g.gamma; F.start = st[size_t(i)];
    char nm[64]; snprintf(nm, sizeof nm, "%d - %d %s", F.start, F.start + g.pw * g.ph * (int)fmt.size() - 1, i == 0 ? "LED" : "LED"); F.name = nm; D.fx.push_back(F); }
  return D; }
inline void dmxRecalc(DmxScr& D) { D.universes = 0; for (auto& F : D.fx) { const int endCh = F.start - 1 + F.w * F.h * int(F.fmt.size()); D.universes = std::max(D.universes, (endCh + 511) / 512); } }
/** Наши данные → XML Resolume (DmxScreen): каждый светильник со своим местом, поворотом, каналом и фикстурой. */
std::string dmxXml(const DmxScr& D) {
  std::ostringstream o; o.precision(9);
  auto PR = [&](const char* nm, double def, double v, double mn, double mx) { o << "<ParamRange name=\"" << nm << "\" T=\"DOUBLE\" default=\"" << def << "\" value=\"" << v << "\"><PhaseSourceStatic name=\"PhaseSourceStatic\"/><BehaviourDouble name=\"BehaviourDouble\"/>"
      << "<ValueRange name=\"defaultRange\" min=\"" << mn << "\" max=\"" << mx << "\"/><ValueRange name=\"minMax\" min=\"" << mn << "\" max=\"" << mx << "\"/><ValueRange name=\"startStop\" min=\"" << mn << "\" max=\"" << mx << "\"/></ParamRange>"; };
  unsigned long long uid = 1798500000000ULL + (unsigned long long)(GetTickCount64() % 100000000ULL) * 10;
  o << "<DmxScreen name=\"" << rx::esc(D.name) << "\" uniqueId=\"" << uid++ << "\" LumiverseId=\"" << D.lum << "\"><Params name=\"Params\"><Param name=\"Name\" T=\"STRING\" default=\"\" value=\"" << rx::esc(D.name) << "\"/>"
    << "<Param name=\"Enabled\" T=\"BOOL\" default=\"1\" value=\"" << (D.on ? 1 : 0) << "\"/><Param name=\"Hidden\" T=\"BOOL\" default=\"0\" value=\"0\"/><Param name=\"Auto Span\" T=\"BOOL\" default=\"1\" value=\"1\"/><Param name=\"Align Output\" T=\"BOOL\" default=\"1\" value=\"1\"/></Params>";
  o << "<Params name=\"Output\">"; PR("Opacity", 1, D.op, 0, 1); for (const char* n : {"Brightness", "Contrast", "Red", "Green", "Blue"}) PR(n, 0, 0, -1, 1); o << "</Params><layers>";
  for (auto& F : D.fx) { const int len = F.w * F.h * (int)F.fmt.size(); float c[8]; rx::rectCorners(F.in, c);
    o << "<DmxSlice uniqueId=\"" << uid++ << "\"><Params name=\"Common\"><Param name=\"Name\" T=\"STRING\" default=\"Layer\" value=\"" << rx::esc(F.name) << "\"/><Param name=\"Enabled\" T=\"BOOL\" default=\"1\" value=\"" << (F.on ? 1 : 0) << "\"/></Params>"
      << "<Params name=\"Input\"><ParamChoice name=\"Input Source\" default=\"0:1\" value=\"0:1\" storeChoices=\"0\"/><Param name=\"Input Opacity\" T=\"BOOL\" default=\"1\" value=\"1\"/><Param name=\"Input Bypass/Solo\" T=\"BOOL\" default=\"1\" value=\"1\"/>"
      << "<ParamChoice name=\"Fixture\" T=\"STRING\" default=\"\" value=\"ms2fixture\" storeChoices=\"0\"/>"; PR("Start Channel", 1, F.start, 1, 32768); o << "<ParamChoice name=\"Filter Mode\" T=\"INT32\" default=\"0\" value=\"0\" storeChoices=\"0\"/></Params>";
    o << "<Params name=\"Output\"><Param name=\"Flip\" T=\"UINT8\" default=\"0\" value=\"0\"/>"; for (const char* n : {"Brightness", "Contrast", "Red", "Green", "Blue"}) PR(n, 0, 0, -1, 1); o << "</Params>";
    o << "<InputRect orientation=\"" << F.in[4] * 3.14159265 / 180 << "\">"; for (int k = 0; k < 4; k++) o << "<v x=\"" << c[2 * k] << "\" y=\"" << c[2 * k + 1] << "\"/>"; o << "</InputRect>"
      << "<OutputRect orientation=\"0\"><v x=\"-0.5\" y=\"-0.5\"/><v x=\"0.5\" y=\"-0.5\"/><v x=\"0.5\" y=\"0.5\"/><v x=\"-0.5\" y=\"0.5\"/></OutputRect>";
    o << "<FixtureInstance name=\"FixtureInstance\"><Fixture name=\"Fixture\" uuid=\"ms2fixture\" fixtureName=\"\"><Params name=\"Params\"><ParamFixturePixels storage=\"0\" name=\"Pixels\">"; PR("Width", 1, F.w, 1, 1024); PR("Height", 1, F.h, 1, 1024);
    o << "<ParamChoice name=\"Color Format\" T=\"STRING\" default=\"rgb\" value=\"" << F.fmt << "\" storeChoices=\"0\"/><ParamChoice name=\"Distribution\" T=\"INT32\" default=\"170\" value=\"" << F.dist << "\" storeChoices=\"0\"/>"; PR("Gamma", 2.5, F.gamma, 1, 4);
    o << "</ParamFixturePixels></Params></Fixture></FixtureInstance></DmxSlice>"; (void)len; }
  o << "</layers><OutputDevice><OutputDeviceDmx name=\"Lumiverse\" deviceId=\"Lumiverse\" idHash=\"0\"><Params name=\"Params\">"; PR("Framerate", 30, D.fps, 1, 60); PR("Delay", 40, 40, 0, 1000);
  o << "<ParamChoice name=\"Dmx Interface\" T=\"INT32\" default=\"0\" value=\"0\" storeChoices=\"0\"/></Params><DmxOutputParams name=\"Params\"><Param name=\"TargetIP\" default=\"TT_DISABLED\" value=\"" << (D.ipOn && D.ip ? "TT_IP&#10;" + std::to_string(D.ip) : std::string("TT_DISABLED")) << "\"/>";
  PR("Net", 0, D.port >> 8, 0, 127); PR("Subnet", 0, (D.port >> 4) & 15, 0, 15); PR("Universe", 0, D.port & 15, 0, 15); o << "</DmxOutputParams></OutputDeviceDmx></OutputDevice></DmxScreen>";
  return o.str(); }
std::string dmxScreenXml(const DmxGen& g, int lumId) { return dmxXml(dmxFromGen(g, lumId)); }
/** Окно поправило светильники: отметить (XML пересоберётся потом), сразу пересчитать вселенные. */
inline void dmxTouch(DmxScr& D) { dmxRecalc(D); gDmxDirty = true; }
/** Наши данные → сырые XML (по одному на экран), подпись — чтобы разбор не перезаписал данные. */
void dmxFlush() { if (!gDmxDirty) return; gResDmx.clear(); for (auto& D : DMXO) gResDmx.push_back(dmxXml(D)); size_t sig = gResDmx.size(); for (auto& r : gResDmx) sig = sig * 131 + std::hash<std::string>()(r); gDmxSig = sig; gDmxDirty = false; }
/** Параметры уже существующего экрана — чтобы «Изменить…» открывал то, что есть (по первому светильнику). */
DmxGen dmxGenFrom(const DmxScr& D) { DmxGen g; snprintf(g.name, sizeof g.name, "%s", D.name.c_str()); const std::string ip = dmxIpStr(D); snprintf(g.ip, sizeof g.ip, "%s", D.ipOn && D.ip != 0xFFFFFFFFu ? ip.c_str() : "");
  g.net = D.port >> 8; g.sub = (D.port >> 4) & 15; g.uni = D.port & 15; g.fps = D.fps; g.count = std::max(1, (int)D.fx.size());
  if (!D.fx.empty()) { const DmxFix& F = D.fx[0]; g.pw = F.w; g.ph = F.h; g.gamma = F.gamma; for (int i = 0; i < 5; i++) if (F.fmt == kDmxFmt[i]) g.fmt = i;
    g.startX = ((F.dist >> 6) & 3) == 1; g.startY = ((F.dist >> 4) & 3) == 1; g.vert = ((F.dist >> 2) & 3) == 1; g.snake = (F.dist & 3) == 1;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (auto& f : D.fx) { x0 = std::min(x0, f.in[0] - f.in[2] / 2); y0 = std::min(y0, f.in[1] - f.in[3] / 2); x1 = std::max(x1, f.in[0] + f.in[2] / 2); y1 = std::max(y1, f.in[1] + f.in[3] / 2); }
    g.area[0] = x0; g.area[1] = y0; g.area[2] = x1 - x0; g.area[3] = y1 - y0; g.arr = D.fx.size() > 1 && std::fabs(D.fx[1].in[1] - D.fx[0].in[1]) > std::fabs(D.fx[1].in[0] - D.fx[0].in[0]) ? 1 : 0; }
  return g; }
