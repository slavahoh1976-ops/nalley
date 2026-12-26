// Медиасервер 2 — генераторы, которые в программе 1.0.x рисует canvas: Тестовая сетка, Маска LED-экрана, Текст, Бегущая строка, Таймер.
// Рисуются Direct2D прямо в текстуру видеокарты (шрифты программы — DirectWrite из памяти), перерисовка — только когда меняется картинка.
#pragma once
#include <d2d1_1.h>
#include <dwrite_3.h>
#include <ctime>
#include <map>
#include <string>
#include <vector>
#include "fonts.hpp"
#include "font_hoh.hpp"

namespace cg {
using Microsoft::WRL::ComPtr;

// ───────── каталог кабинетов (LEDCAB программы 1.0.x): имя, px Ш×В, мм Ш×В, цвет ─────────
struct Cab { const char* n; int pw, ph, mw, mh; unsigned char r, g, b; };
inline const Cab kCab[] = {
  {"ROE MC-7H - (80x80)", 80, 80, 600, 600, 15, 38, 18}, {"ROE MC-12 - (48x48)", 48, 48, 600, 600, 92, 63, 0}, {"ROE Carbon CB-3 - (136x136)", 136, 136, 600, 600, 37, 51, 0},
  {"ABSEN D2V - (168x168)", 168, 168, 500, 500, 55, 6, 11}, {"ABSEN D3V/A3 Pro - (128x128)", 128, 128, 500, 500, 135, 28, 26}, {"ABSEN A5 - (96x96)", 96, 96, 500, 500, 38, 34, 89},
  {"Diamond 20mm - (32x32)", 32, 32, 640, 640, 48, 55, 59}, {"Dicolor UC-260 - (192x192)", 192, 192, 500, 500, 0, 20, 70}, {"Dicolor 3.9 - (128x128)", 128, 128, 500, 500, 116, 49, 14},
  {"Dicolor 4.8 - (104x104)", 104, 104, 500, 500, 87, 16, 111}, {"Dicolor UT-390 - (128х128) сетка", 128, 128, 500, 500, 142, 0, 16}, {"Esdlumen PH8 - (64x64)", 64, 64, 640, 640, 83, 65, 33},
  {"Infiled ARmk-2 (5.95mm) - (84x84)", 84, 84, 500, 500, 10, 78, 59}, {"Uniview Beon пол (6.25mm) - (80x80)", 80, 80, 500, 500, 19, 78, 26}, {"StarColor 1.8 - (172x86)", 172, 86, 320, 160, 59, 66, 20},
  {"NIC 2.6 - (96x48)", 96, 48, 250, 125, 47, 9, 93}, {"Unilumin 1.9 - (256x256)", 256, 256, 500, 500, 9, 76, 93}, {"Yestech MT P3.9x7.8 - (128х128) сетка", 128, 128, 500, 500, 110, 19, 26},
  {"(120x120)", 120, 120, 500, 500, 136, 0, 87}, {"(144x144)", 144, 144, 500, 500, 0, 81, 0}, {"(160x160)", 160, 160, 500, 500, 67, 67, 96}, {"(200x200)", 200, 200, 500, 500, 106, 53, 45},
  {"(240x240)", 240, 240, 500, 500, 98, 56, 77}, {"(320x320)", 320, 320, 500, 500, 130, 10, 50}};
constexpr int kCabN = int(sizeof(kCab) / sizeof(kCab[0])), kCabDef = 7;  // Dicolor UC-260

// ───────── генераторы и их параметры (как GEN программы) ─────────
enum { GRID = 0, MASK, TEXT, TICKER, TIMER, N };
inline const m2::PDef pGrid[] = {{"cab", "Кабинет, px", 16, 512, 8, 128, 'n', "", "", false}, {"bc", "Рамка", 0, 0, 0, 0, 'c', "#ff3b5c", "", false}};
// маска: cb — номер кабинета (kCabN — свой), свой кабинет px и мм, количество, строки надписи
inline const m2::PDef pMask[] = {{"cb", "Тип кабинета", 0, 0, 0, kCabDef, 'n', "", "", false}, {"ocw", "Пиксели кабинета: ширина", 8, 2048, 1, 192, 'n', "", "", false},
  {"och", "Пиксели кабинета: высота", 8, 2048, 1, 192, 'n', "", "", false}, {"omw", "Кабинет: ширина, мм", 10, 2000, 1, 500, 'n', "", "", false},
  {"omh", "Кабинет: высота, мм", 10, 2000, 1, 500, 'n', "", "", false}, {"nx", "Кабинеты по ширине", 1, 256, 1, 16, 'n', "", "", false},
  {"ny", "Кабинеты по высоте", 1, 256, 1, 9, 'n', "", "", false}, {"s1", "Разрешение — показ", 0, 0, 0, 1, 'b', "", "", false},
  {"s2", "Название — показ", 0, 0, 0, 1, 'b', "", "", false}, {"mt", "Размеры — показ", 0, 0, 0, 0, 'b', "", "", false}, {"txt", "Название (2-я строка)", 0, 0, 0, 0, 't', "screen 1", "", false}};
inline const m2::PDef pText[] = {{"txt", "Текст", 0, 0, 0, 0, 't', "VIDEO LAND", "", false}, {"sz", "Размер, px", 8, 1000, 1, 160, 'n', "", "", false},
  {"col", "Цвет", 0, 0, 0, 0, 'c', "#ffffff", "", false}, {"bg", "Фон", 0, 0, 0, 0, 'c', "#000000", "", false}, {"tr", "Прозрачный фон (альфа)", 0, 0, 0, 1, 'b', "", "", false}};
inline const m2::PDef pTicker[] = {{"txt", "Текст", 0, 0, 0, 0, 't', "VIDEO LAND · ПРОКАТ LED-ЭКРАНОВ", "", false}, {"sz", "Размер, px", 8, 600, 1, 120, 'n', "", "", false},
  {"sp", "Скорость, px/с", 0, 3000, 10, 300, 'n', "", "", false}, {"dir", "Направление", 0, 0, 0, 0, 's', "l", "l\tВлево\nr\tВправо", false},
  {"y", "Положение по высоте, %", 0, 100, 1, 50, 'n', "", "", false}, {"gap", "Промежуток, px", 0, 4000, 10, 240, 'n', "", "", false},
  {"col", "Цвет", 0, 0, 0, 0, 'c', "#ffffff", "", false}, {"band", "Полоса под текстом", 0, 0, 0, 1, 'b', "", "", false}, {"bcol", "Цвет полосы", 0, 0, 0, 0, 'c', "#000000", "", false}};
inline const m2::PDef pTimer[] = {{"mode", "Режим", 0, 0, 0, 0, 's', "down", "down\tОбратный отсчёт\nup\tПрямой отсчёт\nto\tОтсчёт до времени\nclock\tЧасы", false},
  {"min", "Минут", 0, 600, 1, 5, 'n', "", "", false}, {"sec", "Секунд", 0, 59, 1, 0, 'n', "", "", false}, {"to", "Время, ЧЧ:ММ", 0, 0, 0, 0, 't', "20:00", "", false},
  {"title", "Заголовок", 0, 0, 0, 0, 't', "ОБРАТНЫЙ ОТСЧЁТ", "", false}, {"end", "Надпись в конце", 0, 0, 0, 0, 't', "ВРЕМЯ ВЫШЛО", "", false},
  {"fmt", "Формат", 0, 0, 0, 0, 's', "ms", "ms\tММ:СС\nhms\tЧЧ:ММ:СС", false}, {"warn", "Жёлтый за, с", 0, 600, 1, 60, 'n', "", "", false}, {"crit", "Красный за, с", 0, 600, 1, 10, 'n', "", "", false},
  {"bar", "Полоса прогресса", 0, 0, 0, 1, 'b', "", "", false}, {"over", "Считать после нуля", 0, 0, 0, 1, 'b', "", "", false},
  {"col", "Цифры", 0, 0, 0, 0, 'c', "#ffffff", "", false}, {"bg", "Фон", 0, 0, 0, 0, 'c', "#0b101b", "", false}, {"tr", "Прозрачный фон (альфа)", 0, 0, 0, 1, 'b', "", "", false}};
struct GDef { const char* n; const m2::PDef* par; int np; };
inline const GDef kG[N] = {{"Тестовая сетка", pGrid, 2}, {"Маска LED-экрана", pMask, 11}, {"Текст", pText, 5}, {"Бегущая строка", pTicker, 9}, {"Таймер", pTimer, 14}};
inline int byName(const std::string& n) { for (int i = 0; i < N; i++) if (n == kG[i].n) return i; return -1; }
inline std::vector<std::string> defText(int g) { std::vector<std::string> t(size_t(kG[g].np)); for (int i = 0; i < kG[g].np; i++) if (kG[g].par[i].t == 't') t[i] = kG[g].par[i].sdef; return t; }

// ───────── маска: размеры (ledDims программы) ─────────
struct Dims { int cw, ch, mmw, mmh, nx, ny, W, H; bool half; std::string m; };
inline Dims dims(const float* v) {  // v — PVals маски (по 4 числа на параметр)
  auto P = [&](int i) { return v[size_t(i) * 4]; }; Dims d; const int cb = int(P(0)); const bool own = cb < 0 || cb >= kCabN; const Cab& K = kCab[own ? kCabDef : cb];
  const bool net = !own && std::string(K.n).find("сетка") != std::string::npos;
  d.cw = std::max(8, int(std::lround(own ? P(1) : K.pw))); d.ch = std::max(8, int(std::lround(own ? P(2) : K.ph))); d.mmw = own ? int(P(3)) : K.mw; d.mmh = own ? int(P(4)) : K.mh;
  d.half = net; if (d.half) d.ch = std::max(4, int(std::lround(d.ch / 2.0)));
  d.nx = std::max(1, std::min(256, int(std::lround(P(5))))); d.ny = std::max(1, std::min(256, int(std::lround(P(6)))));
  d.W = std::min(16384, d.cw * d.nx); d.H = std::min(16384, d.ch * d.ny);
  auto f = [](double x) { char b[32]; snprintf(b, sizeof b, "%.3f", x); std::string s = b; while (!s.empty() && s.back() == '0') s.pop_back(); if (!s.empty() && s.back() == '.') s.pop_back(); return s; };
  d.m = f(d.nx * d.mmw / 1000.0) + "×" + f(d.ny * d.mmh / 1000.0) + " м"; return d;
}

// ───────── Direct2D ─────────
inline std::wstring W(const std::string& s) { if (s.empty()) return {}; int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n); w.resize(n - 1); return w; }
struct Tex { ComPtr<ID3D11Texture2D> t; ComPtr<ID3D11ShaderResourceView> srv; ComPtr<ID2D1Bitmap1> bmp; int w = 0, h = 0; std::string key; int used = 0; };
class Renderer {
 public:
  std::string err;
  bool init(ID3D11Device* dev) {
    dev_ = dev;
    D2D1_FACTORY_OPTIONS fo = {}; if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &fo, (void**)fac_.GetAddressOf()))) { err = "D2D"; return false; }
    ComPtr<IDXGIDevice> dx; dev->QueryInterface(IID_PPV_ARGS(&dx)); if (FAILED(fac_->CreateDevice(dx.Get(), &d2dev_)) || FAILED(d2dev_->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc_))) { err = "D2D device"; return false; }
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory5), (IUnknown**)dw_.GetAddressOf()))) { err = "DirectWrite"; return false; }
    // шрифты программы из памяти: Onest (жирный) и JetBrains Mono
    ComPtr<IDWriteInMemoryFontFileLoader> ld; if (SUCCEEDED(dw_->CreateInMemoryFontFileLoader(&ld)) && SUCCEEDED(dw_->RegisterFontFileLoader(ld.Get()))) {
      ComPtr<IDWriteFontSetBuilder1> sb; dw_->CreateFontSetBuilder(&sb);
      auto add = [&](const void* p, size_t n) { ComPtr<IDWriteFontFile> f; if (SUCCEEDED(ld->CreateInMemoryFontFileReference(dw_.Get(), p, UINT32(n), nullptr, &f))) sb->AddFontFile(f.Get()); };
      add(fontdata::onest700lat, sizeof(fontdata::onest700lat)); add(fontdata::onest700cyr, sizeof(fontdata::onest700cyr)); add(fontdata::onest500lat, sizeof(fontdata::onest500lat)); add(fontdata::onest500cyr, sizeof(fontdata::onest500cyr));
      add(fontdata::mono700, sizeof(fontdata::mono700)); add(fontdata::mono400, sizeof(fontdata::mono400)); add(fontdata::hohsans, sizeof(fontdata::hohsans));
      ComPtr<IDWriteFontSet> set; if (SUCCEEDED(sb->CreateFontSet(&set))) dw_->CreateFontCollectionFromFontSet(set.Get(), &own_);
      loader_ = ld; }
    // шрифт маски — как LED_FONT программы: Gill Sans, Gill Sans MT, PT Sans, Onest, Calibri
    ComPtr<IDWriteFontCollection> sys; static_cast<IDWriteFactory*>(dw_.Get())->GetSystemFontCollection(sys.GetAddressOf(), FALSE);
    ledFont_ = L"HohSans";  // подписи маски — Gill Sans; есть в системе (Gill Sans, Gill Sans MT — ставится с Office) — он, иначе встроенный HohSans в стиле Gill Sans (сам Gill Sans встроить нельзя — лицензия)
    // как «СРОЧНОЕ ТЗ» (FONT = "LMG Mask HS" — это HohSans Regular): всегда встроенный HohSans, обычное начертание; Gill Sans — только если HohSans не загрузился
    { UINT32 i; BOOL ex = FALSE; if (!own_ || FAILED(own_->FindFamilyName(L"HohSans", &i, &ex)) || !ex) for (const wchar_t* f : {L"Gill Sans", L"Gill Sans MT"}) { ex = FALSE; if (sys && SUCCEEDED(sys->FindFamilyName(f, &i, &ex)) && ex) { ledFont_ = f; break; } } }
    return true;
  }
  /** Нарисовать генератор g с параметрами (v, txt) в момент t (с) размером W×H; возвращает SRV (готовая картинка не перерисовывается). */
  ID3D11ShaderResourceView* draw(int g, const std::vector<float>& v, const std::vector<std::string>& txt, double t, int W, int H, int& outW, int& outH, const std::string& id) {
    if (!dc_) return nullptr; outW = W; outH = H;
    if (g == MASK) { const Dims d = dims(v.data()); outW = d.W; outH = d.H; }
    if (g == TICKER) { tickerStrip(v, txt, H, outW, outH); }
    std::string key = std::to_string(g) + "|" + std::to_string(outW) + "x" + std::to_string(outH) + "|"; char b[24]; for (float x : v) { snprintf(b, sizeof b, "%g,", x); key += b; } for (auto& s : txt) key += s + "\x1f";
    if (g == TIMER) { key += "|" + std::to_string(int(t * 4)) + "|" + std::to_string(int(time(nullptr))); }
    if (g == GRID) key += "|nomk";
    Tex& T = cache_[id]; T.used = frame_;
    if (T.key == key && T.srv) return T.srv.Get();
    if (!target(T, outW, outH)) return nullptr;
    dc_->SetTarget(T.bmp.Get()); dc_->BeginDraw(); dc_->Clear(D2D1::ColorF(0, 0, 0, 0)); dc_->SetTransform(D2D1::Matrix3x2F::Identity());
    switch (g) { case GRID: grid(v, outW, outH); break; case MASK: mask(v, txt); break; case TEXT: textGen(v, txt, outW, outH); break; case TICKER: tickerDraw(v, txt); break; case TIMER: timer(v, txt, t, outW, outH); break; }
    if (FAILED(dc_->EndDraw())) { T.key.clear(); return nullptr; }
    dc_->SetTarget(nullptr); T.key = key; return T.srv.Get();
  }
  /** Бегущая строка: период полосы и её высота/положение (strip программы). */
  void tickerGeom(const std::vector<float>& v, const std::vector<std::string>& txt, int H, int& per, int& bh, int& y, float& tw) {
    auto P = [&](int i) { return v[size_t(i) * 4]; }; const float sz = P(1); tw = measure(txt.empty() ? " " : txt[0], L"Onest", DWRITE_FONT_WEIGHT_EXTRA_BOLD, sz);
    per = std::max(64, int(std::ceil(tw)) + int(std::lround(P(5)))); bh = std::max(8, int(std::lround(sz * 1.5f))); y = int(std::lround(H * P(4) / 100 - bh / 2.0));
  }
  void endFrame() { frame_++; for (auto it = cache_.begin(); it != cache_.end();) { if (frame_ - it->second.used > 600) it = cache_.erase(it); else ++it; } }

 private:
 public:
  const std::wstring& ledFont() const { return ledFont_; }
 private:
  ID3D11Device* dev_ = nullptr; ComPtr<ID2D1Factory1> fac_; ComPtr<ID2D1Device> d2dev_; ComPtr<ID2D1DeviceContext> dc_; ComPtr<IDWriteFactory5> dw_; ComPtr<IDWriteFontCollection1> own_;
  ComPtr<IDWriteInMemoryFontFileLoader> loader_; std::wstring ledFont_; std::map<std::string, Tex> cache_; int frame_ = 0;
  bool target(Tex& T, int w, int h) {
    if (T.t && T.w == w && T.h == h) return true; T = Tex();
    D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(dev_->CreateTexture2D(&d, nullptr, &T.t))) return false; dev_->CreateShaderResourceView(T.t.Get(), nullptr, &T.srv);
    ComPtr<IDXGISurface> s; T.t.As(&s); D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    if (FAILED(dc_->CreateBitmapFromDxgiSurface(s.Get(), &bp, &T.bmp))) return false; T.w = w; T.h = h; return true;
  }
  ComPtr<ID2D1SolidColorBrush> brush(float r, float g, float b, float a = 1) { ComPtr<ID2D1SolidColorBrush> br; dc_->CreateSolidColorBrush(D2D1::ColorF(r, g, b, a), &br); return br; }
  ComPtr<ID2D1SolidColorBrush> brushHex(uint32_t rgb, float a = 1) { return brush(((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, a); }
  ComPtr<ID2D1SolidColorBrush> brushV(const float* c, float a = 1) { return brush(c[0], c[1], c[2], a); }
  ComPtr<IDWriteTextFormat> fmt(const wchar_t* fam, DWRITE_FONT_WEIGHT w, float px, DWRITE_TEXT_ALIGNMENT al = DWRITE_TEXT_ALIGNMENT_CENTER) {
    ComPtr<IDWriteTextFormat> f; IDWriteFontCollection* col = (wcscmp(fam, L"Onest") == 0 || wcscmp(fam, L"JetBrains Mono") == 0 || wcscmp(fam, L"HohSans") == 0) ? own_.Get() : nullptr;  // встроенные шрифты — из своей коллекции
    dw_->CreateTextFormat(fam, col, w, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, std::max(1.f, px), L"ru-ru", &f);
    if (f) { f->SetTextAlignment(al); f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); } return f;
  }
  float measure(const std::string& s, const wchar_t* fam, DWRITE_FONT_WEIGHT w, float px) {
    auto f = fmt(fam, w, px, DWRITE_TEXT_ALIGNMENT_LEADING); if (!f) return 0; const std::wstring ws = W(s); ComPtr<IDWriteTextLayout> l;
    if (FAILED(dw_->CreateTextLayout(ws.c_str(), UINT32(ws.size()), f.Get(), 1e6f, 1e6f, &l))) return 0; DWRITE_TEXT_METRICS m; l->GetMetrics(&m); return m.widthIncludingTrailingWhitespace;
  }
  /** Текст по центру точки (cx, cy) — как fillText с textAlign center, textBaseline middle. */
  void textAt(const std::string& s, float cx, float cy, const wchar_t* fam, DWRITE_FONT_WEIGHT w, float px, ID2D1Brush* br, float spacing = 0) {
    auto f = fmt(fam, w, px); if (!f) return; const std::wstring ws = W(s); ComPtr<IDWriteTextLayout> l;
    if (FAILED(dw_->CreateTextLayout(ws.c_str(), UINT32(ws.size()), f.Get(), 100000, px * 2, &l))) return;
    if (spacing > 0) { ComPtr<IDWriteTextLayout1> l1; if (SUCCEEDED(l.As(&l1))) l1->SetCharacterSpacing(spacing / 2, spacing / 2, 0, DWRITE_TEXT_RANGE{0, UINT32(ws.size())}); }
    dc_->DrawTextLayout(D2D1::Point2F(cx - 50000, cy - px), l.Get(), br, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
  }
  void grid(const std::vector<float>& v, int w, int h) {
    auto P = [&](int i) { return v[size_t(i) * 4]; }; const int s = std::max(16, int(P(0)));
    auto a = brushHex(0x1b2430), b = brushHex(0x121b24);
    for (int x = 0; x < w; x += s) for (int y = 0; y < h; y += s) dc_->FillRectangle(D2D1::RectF(float(x), float(y), float(x + s), float(y + s)), ((x / s + y / s) % 2) ? a.Get() : b.Get());
    auto ln = brush(1, 1, 1, .55f); for (int x = 0; x <= w; x += s) dc_->DrawLine(D2D1::Point2F(x + .5f, 0), D2D1::Point2F(x + .5f, float(h)), ln.Get(), 1); for (int y = 0; y <= h; y += s) dc_->DrawLine(D2D1::Point2F(0, y + .5f), D2D1::Point2F(float(w), y + .5f), ln.Get(), 1);
    auto bc = brushV(&v[4]); dc_->DrawRectangle(D2D1::RectF(1, 1, float(w - 1), float(h - 1)), bc.Get(), 2);
    auto bl = brush(47 / 255.f, 125 / 255.f, 1, .7f); dc_->DrawLine(D2D1::Point2F(0, 0), D2D1::Point2F(float(w), float(h)), bl.Get(), 2); dc_->DrawLine(D2D1::Point2F(float(w), 0), D2D1::Point2F(0, float(h)), bl.Get(), 2);
    const float m = float(std::min(w, h)); auto wh = brush(1, 1, 1); dc_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(w / 2.f, h / 2.f), m * .42f, m * .42f), wh.Get(), 3);
    char t1[64]; snprintf(t1, sizeof t1, "%d×%d", w, h); textAt(t1, w / 2.f, h / 2.f - m * .04f, ledFont_.c_str(), DWRITE_FONT_WEIGHT_NORMAL, std::round(m * .09f), wh.Get());  // шрифт масок ТЗ
    char t2[96]; snprintf(t2, sizeof t2, "кабинеты %d×%d · %d×%d", s, s, (w + s - 1) / s, (h + s - 1) / s); auto gr = brushHex(0x9fb0c2); textAt(t2, w / 2.f, h / 2.f + m * .06f, ledFont_.c_str(), DWRITE_FONT_WEIGHT_NORMAL, std::round(m * .035f), gr.Get());
  }
  void mask(const std::vector<float>& v, const std::vector<std::string>& txt) {
    const Dims d = dims(v.data()); auto P = [&](int i) { return v[size_t(i) * 4]; }; const int cb = int(P(0)); const bool own = cb < 0 || cb >= kCabN;
    const Cab& K = kCab[own ? kCabDef : cb]; const float W = float(d.W), H = float(d.H); const int cols = d.nx, rows = d.ny, cw = d.cw, ch = d.ch;
    auto fill = own ? brushHex(0x002046) : brush(K.r / 255.f, K.g / 255.f, K.b / 255.f); dc_->FillRectangle(D2D1::RectF(0, 0, W, H), fill.Get());
    auto seam = brush(64 / 255.f, 64 / 255.f, 64 / 255.f); for (int i = 1; i < cols; i++) dc_->FillRectangle(D2D1::RectF(i * cw - 1.f, 0, i * cw + 1.f, H), seam.Get()); for (int j = 1; j < rows; j++) dc_->FillRectangle(D2D1::RectF(0, H - j * ch - 1.f, W, H - j * ch + 1.f), seam.Get());
    auto wh = brush(1, 1, 1); dc_->FillRectangle(D2D1::RectF(0, 0, W, 1), wh.Get()); dc_->FillRectangle(D2D1::RectF(0, H - 1, W, H), wh.Get()); dc_->FillRectangle(D2D1::RectF(0, 0, 1, H), wh.Get()); dc_->FillRectangle(D2D1::RectF(W - 1, 0, W, H), wh.Get());
    { auto gd = brush(1, 1, 1, .5f); dc_->DrawLine(D2D1::Point2F(0, 0), D2D1::Point2F(W, H), gd.Get(), 2); dc_->DrawLine(D2D1::Point2F(0, H), D2D1::Point2F(W, 0), gd.Get(), 2); const float dd = std::min(W, H) / 2; dc_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(W / 2, H / 2), dd, dd), gd.Get(), 2); }
    const wchar_t* lf = ledFont_.empty() ? L"Onest" : ledFont_.c_str(); const DWRITE_FONT_WEIGHT lw = ledFont_.empty() ? DWRITE_FONT_WEIGHT_NORMAL : DWRITE_FONT_WEIGHT_NORMAL;
    { const float ns = std::max(6.f, std::round(std::min(cw, ch) * 50.f / 192)); auto gr = brush(.5f, .5f, .5f);  // номера «столбец,ряд» от левого нижнего
      for (int r = 0; r < rows; r++) for (int q = 0; q < cols; q++) { const float x0 = float(q * cw), x1 = std::min(W, x0 + cw), y1 = H - r * ch, y0 = std::max(0.f, y1 - ch), bw = x1 - x0, bh = y1 - y0;
        char lb[16]; snprintf(lb, sizeof lb, "%d,%d", q + 1, r + 1); const float tw = measure(lb, lf, lw, ns); const float f = std::min({1.f, bw * .86f / std::max(1.f, tw), bh * .86f / ns}); if (f < .35f) continue;
        textAt(lb, x0 + bw / 2, y0 + bh / 2, lf, lw, ns * f, gr.Get()); } }
    const bool show1 = P(7) > .5f, show2 = P(8) > .5f, showM = P(9) > .5f; char l1b[32]; snprintf(l1b, sizeof l1b, "%d×%d", d.W, d.H);
    const std::string l1 = show1 ? l1b : "", l2 = show2 && txt.size() > 10 ? txt[10] : "", mtx = showM ? d.m : "";
    float sz = 30; const std::string r1 = l1.empty() ? std::string(l1b) : l1;
    for (int z = 10; z <= 400; z += 10) { const float a = measure(r1, lf, lw, float(z)), b = l2.empty() ? 0 : measure(l2, lf, lw, z * .55f); if (a <= W * .68f && b <= W * .78f && z * 1.18f + z * .064f + (l2.empty() ? 0 : z * .55f * 1.18f) <= H * .24f) sz = float(z); else break; }
    std::vector<std::pair<std::string, float>> L; if (!l1.empty()) L.push_back({l1, sz}); if (!l2.empty()) L.push_back({l2, sz * .55f}); if (!mtx.empty()) L.push_back({mtx, std::max(8.f, sz * .55f * (l1.empty() && l2.empty() ? 1 : .5f))});
    float th = 0; for (auto& x : L) th += x.second * 1.18f; th += 5 * std::max(0, int(L.size()) - 1); float y = H / 2 - th / 2;
    for (auto& x : L) { textAt(x.first, W / 2, y + x.second * .59f, lf, lw, x.second, wh.Get()); y += x.second * 1.18f + 5; }
  }
  void textGen(const std::vector<float>& v, const std::vector<std::string>& txt, int w, int h) {
    auto P = [&](int i) { return v[size_t(i) * 4]; }; if (P(4) < .5f) { auto bg = brushV(&v[12]); dc_->FillRectangle(D2D1::RectF(0, 0, float(w), float(h)), bg.Get()); }
    auto col = brushV(&v[8]); const float sz = P(1); std::vector<std::string> L; { std::string s = txt.empty() ? "" : txt[0]; size_t p = 0, q; while ((q = s.find('|', p)) != std::string::npos) { L.push_back(s.substr(p, q - p)); p = q + 1; } L.push_back(s.substr(p)); }
    for (size_t i = 0; i < L.size(); i++) textAt(L[i], w / 2.f, h / 2.f + (float(i) - (L.size() - 1) / 2.f) * sz * 1.1f, L"Onest", DWRITE_FONT_WEIGHT_EXTRA_BOLD, sz, col.Get());
  }
  void tickerStrip(const std::vector<float>& v, const std::vector<std::string>& txt, int H, int& per, int& bh) { int y; float tw; tickerGeom(v, txt, H, per, bh, y, tw); }
  void tickerDraw(const std::vector<float>& v, const std::vector<std::string>& txt) {
    int per, bh, y; float tw; tickerGeom(v, txt, 1080, per, bh, y, tw); auto P = [&](int i) { return v[size_t(i) * 4]; };
    if (P(7) > .5f) { auto b = brushV(&v[32]); dc_->FillRectangle(D2D1::RectF(0, 0, float(per), float(bh)), b.Get()); }
    auto col = brushV(&v[24]); textAt(txt.empty() ? " " : txt[0], std::round((per - tw) / 2) + tw / 2, bh / 2.f, L"Onest", DWRITE_FONT_WEIGHT_EXTRA_BOLD, P(1), col.Get());
  }
  void timer(const std::vector<float>& v, const std::vector<std::string>& txt, double el, int w, int h) {
    auto P = [&](int i) { return v[size_t(i) * 4]; }; const int mode = int(P(0)); const double total = P(1) * 60 + P(2);
    time_t now = time(nullptr); tm lt; localtime_s(&lt, &now); std::string label = txt.size() > 4 ? txt[4] : ""; double vv = 0; bool hasRem = false; double rem = 0; double frac = -1;
    if (mode == 0) { rem = total - el; hasRem = true; vv = rem; frac = total > 0 ? std::max(0.0, rem) / total : 0; }
    else if (mode == 1) { vv = el; if (total > 0) frac = std::min(1.0, el / total); }
    else if (mode == 2) { int hh = 0, mm = 0; sscanf(txt.size() > 3 ? txt[3].c_str() : "20:00", "%d:%d", &hh, &mm); tm tg = lt; tg.tm_hour = hh; tg.tm_min = mm; tg.tm_sec = 0; time_t tt = mktime(&tg);
      if (tt < now && now - tt > 12 * 3600) tt += 86400; rem = double(tt - now); hasRem = true; vv = rem; if (label == "ОБРАТНЫЙ ОТСЧЁТ") label = "ДО " + (txt.size() > 3 ? txt[3] : std::string()); }
    else { vv = lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec; if (label == "ОБРАТНЫЙ ОТСЧЁТ") label = "ВРЕМЯ"; }
    const bool out = hasRem && rem <= 0, over = P(10) > .5f, neg = out && over;
    const long long a = std::llabs(neg ? (long long)std::ceil(-rem) : (hasRem ? (long long)std::ceil(std::max(0.0, vv)) : (long long)std::floor(vv)));
    const int H_ = int(a / 3600), M = int(a / 60 % 60), S = int(a % 60); const bool hms = int(P(6)) == 1 || mode == 3 || H_ > 0;
    char tx[48]; if (hms) snprintf(tx, sizeof tx, "%s%02d:%02d:%02d", neg ? "+" : "", H_, M, S); else snprintf(tx, sizeof tx, "%s%02lld:%02d", neg ? "+" : "", a / 60, S);
    uint32_t col = 0; bool useV = true; if (hasRem) { if (rem <= P(8)) { col = 0xd0171d; useV = false; } else if (rem <= P(7)) { col = 0xffe14a; useV = false; } }
    const bool flash = out && int(el / 0.5) % 2 == 0;
    if (P(13) < .5f) { auto bg = brushV(&v[48]); dc_->FillRectangle(D2D1::RectF(0, 0, float(w), float(h)), bg.Get()); if (out && flash) { auto f = brush(208 / 255.f, 23 / 255.f, 29 / 255.f, .22f); dc_->FillRectangle(D2D1::RectF(0, 0, float(w), float(h)), f.Get()); } }
    const float m = float(std::min(w, h)); auto lc = brushHex(out ? 0xff4a4f : 0x39cfe2);
    const std::string lab = out ? (txt.size() > 5 ? txt[5] : "") : label; if (!lab.empty()) textAt(lab, w / 2.f, h * .2f, L"JetBrains Mono", DWRITE_FONT_WEIGHT_BOLD, std::round(m * .07f), lc.Get(), std::round(m * .012f));
    auto dc = out && over ? brushHex(0xff4a4f) : (useV ? brushV(&v[44]) : brushHex(col));
    const float fs = std::round(std::min(h * .42f, w / (std::strlen(tx) * .62f))); textAt(tx, w / 2.f, h * .53f, L"JetBrains Mono", DWRITE_FONT_WEIGHT_EXTRA_BOLD, fs, dc.Get());
    if (P(9) > .5f && frac >= 0) { const float bw = w * .8f, bh = std::max(6.f, h * .035f), bx = (w - bw) / 2, by = h * .82f; auto t1 = brushHex(0x1a2438); dc_->FillRectangle(D2D1::RectF(bx, by, bx + bw, by + bh), t1.Get());
      auto t2 = brushHex(hasRem ? (rem <= P(8) ? 0xd0171d : rem <= P(7) ? 0xffe14a : 0x34d399) : 0x39cfe2); dc_->FillRectangle(D2D1::RectF(bx, by, bx + bw * float(frac), by + bh), t2.Get()); }
  }
};

}  // namespace cg
