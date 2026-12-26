// Медиасервер 2 — таймкод: внутренний, часы ПК, MTC (MIDI), LTC (звуковой вход), Art-Net (OpTimeCode, UDP 6454).
// Часы внешнего таймкода — как в 1.0.x (xtcSet/xtcNow): свои ровные часы, плавно подтягиваются к входу, назад не идут.
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <mmsystem.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <array>
#include <map>

namespace tcx {

inline double nowS() { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }
inline const double kFps[4] = {24, 25, 29.97, 30};

/** Внешние часы: приход кадров → своё время (как XTC в 1.0.x). */
struct XClock {
  std::mutex m; double t = 0, at = 0, rate = 1, rx = 0, fps = 25; bool hold = false; int jumps = 0; double err = 0, iv = 0;
  void set(double sec, double f, bool hd = false, double now = 0) {
    std::lock_guard<std::mutex> l(m); if (!now) now = nowS(); if (f > 0) fps = f;
    const double was = rx; if (was > 0) { const double d = now - was; if (d > 0 && d < 0.5) iv = iv * 0.9 + d * 0.1; } rx = now;
    if (hd) { t = sec; at = now; rate = 1; hold = true; return; }
    if (hold || !was || now - was > 0.4) { t = sec; at = now; rate = 1; hold = false; return; }
    const double est = t + (now - at) * rate; err = sec - est;
    if (std::fabs(err) > 4 / fps) { t = sec; at = now; rate = 1; jumps++; return; }
    t = est; at = now; rate = std::max(0.9, std::min(1.1, 1 + err * 1.2));
  }
  bool live() { std::lock_guard<std::mutex> l(m); return rx > 0 && nowS() - rx < 0.35; }
  double get() { std::lock_guard<std::mutex> l(m); if (!at) return 0; if (hold) return t; const double now = nowS(), run = std::min(now - at, (rx - at) + 3 / fps); return t + run * rate; }
  void reset() { std::lock_guard<std::mutex> l(m); t = at = rx = 0; rate = 1; hold = false; jumps = 0; err = 0; iv = 0; }
};

/** Сетевые карты: имя, IPv4, широковещательный адрес подсети. */
struct Nic { std::string name, ip, bcast; };
inline std::vector<Nic> nics() {
  std::vector<Nic> r; ULONG sz = 16384; std::vector<unsigned char> buf(sz);
  for (int k = 0; k < 3; k++) { const ULONG rc = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr, (IP_ADAPTER_ADDRESSES*)buf.data(), &sz); if (rc == ERROR_BUFFER_OVERFLOW) { buf.resize(sz); continue; } if (rc != NO_ERROR) return r; break; }
  for (auto* a = (IP_ADAPTER_ADDRESSES*)buf.data(); a; a = a->Next) {
    if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
    char nm[256] = {0}; WideCharToMultiByte(CP_UTF8, 0, a->FriendlyName, -1, nm, sizeof nm, nullptr, nullptr);
    for (auto* u = a->FirstUnicastAddress; u; u = u->Next) { if (u->Address.lpSockaddr->sa_family != AF_INET) continue;
      const sockaddr_in* s = (const sockaddr_in*)u->Address.lpSockaddr; char ip[32]; inet_ntop(AF_INET, &s->sin_addr, ip, sizeof ip);
      const ULONG pl = u->OnLinkPrefixLength; const ULONG mask = pl ? htonl(0xFFFFFFFFu << (32 - pl)) : 0; in_addr b; b.s_addr = s->sin_addr.s_addr | ~mask; char bc[32]; inet_ntop(AF_INET, &b, bc, sizeof bc);
      r.push_back({nm, ip, bc}); }
  }
  return r;
}

/** Приём Art-Net: свой поток, один сокет; таймкод — OpTimeCode 0x9700 (кадры, секунды, минуты, часы, тип). */
class ArtRx {
 public:
  XClock* clk = nullptr; std::atomic<bool> tcOn{true};
  std::mutex dm; std::map<int, std::array<uint8_t, 512>> dmx; std::atomic<uint64_t> dmxN{0};  // DMX по вселенным (Net·SubUni)
  std::mutex m; std::string err, lastFrom, lastTc, bound; std::atomic<uint64_t> pk{0}, art{0}, tc{0}, skipped{0}; double lastT = 0; int lastType = -1;
  ~ArtRx() { stop(); }
  /** ip — адрес сетевой карты ("" — все), port — 6454, from — принимать только от этого адреса ("" — от любого). */
  bool start(const std::string& ip, int port, const std::string& from) {
    stop(); { std::lock_guard<std::mutex> l(m); err.clear(); bound.clear(); }
    WSADATA wd; if (WSAStartup(MAKEWORD(2, 2), &wd) != 0) { setErr("сеть Windows не запустилась"); return false; } wsa_ = true;
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (s == INVALID_SOCKET) { setErr("сокет не создан"); return false; }
    BOOL on = TRUE; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&on, sizeof on); setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char*)&on, sizeof on);
    DWORD to = 200; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&to, sizeof to);
    int rb = 1 << 20; setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char*)&rb, sizeof rb);
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(u_short(port)); a.sin_addr.s_addr = INADDR_ANY;
    if (!ip.empty() && inet_pton(AF_INET, ip.c_str(), &a.sin_addr) != 1) { closesocket(s); setErr("неверный адрес карты: " + ip); return false; }
    if (bind(s, (sockaddr*)&a, sizeof a) != 0) { const int e = WSAGetLastError(); closesocket(s);
      setErr(e == WSAEADDRINUSE || e == WSAEACCES ? "порт " + std::to_string(port) + " занят другой программой (закройте её или выберите карту)" : e == WSAEADDRNOTAVAIL ? "адреса " + ip + " нет на этом компьютере" : "порт не открылся (ошибка " + std::to_string(e) + ")"); return false; }
    from_ = from; port_ = port; sock_ = s; run_ = true; { std::lock_guard<std::mutex> l(m); bound = (ip.empty() ? std::string("все карты") : ip) + ":" + std::to_string(port); }
    th_ = std::thread([this] { loop(); }); return true;
  }
  void stop() { run_ = false; if (th_.joinable()) th_.join(); if (sock_ != INVALID_SOCKET) { closesocket(sock_); sock_ = INVALID_SOCKET; } if (wsa_) { WSACleanup(); wsa_ = false; } }
  bool on() const { return run_; }
 private:
  SOCKET sock_ = INVALID_SOCKET; std::thread th_; std::atomic<bool> run_{false}; bool wsa_ = false; std::string from_; int port_ = 6454;
  void setErr(const std::string& e) { std::lock_guard<std::mutex> l(m); err = e; }
 public:
  std::atomic<uint64_t> polls{0};
 private:
  /** ArtPollReply (как в 1.0.19): тип «медиасервер», имя компьютера; ответ спросившему и широковещательно в его подсеть. */
  void pollReply(const std::string& from) {
    const auto L = nics(); const bool loop = from.rfind("127.", 0) == 0; auto pre3 = [](const std::string& x) { const size_t k = x.rfind('.'); return k == std::string::npos ? x : x.substr(0, k); };
    const Nic* own = nullptr; const Nic* same = nullptr; for (auto& c : L) { if (c.ip == from) own = &c; if (pre3(c.ip) == pre3(from)) same = &c; }
    const std::string me = loop ? "127.0.0.1" : own ? own->ip : same ? same->ip : !L.empty() ? L[0].ip : "127.0.0.1";
    unsigned char r[239] = {0}; memcpy(r, "Art-Net", 8); r[8] = 0x00; r[9] = 0x21; in_addr ia; inet_pton(AF_INET, me.c_str(), &ia); memcpy(r + 10, &ia, 4); memcpy(r + 207, &ia, 4);
    r[14] = 6454 & 255; r[15] = 6454 >> 8; r[16] = 2; r[17] = 0;
    char host[64] = {0}; DWORD hl = sizeof host; GetComputerNameA(host, &hl); std::string ln = std::string("VIDEO LAND Mediaserver 2") + (host[0] ? std::string(" - ") + host : "");
    memcpy(r + 26, "VL Mediaserver 2", 16); memcpy(r + 44, ln.c_str(), std::min<size_t>(63, ln.size())); memcpy(r + 108, "#0001 [0000] OK", 15);
    r[173] = 1; r[174] = 0x80; r[182] = 0x80; r[200] = 0x02; r[211] = 1;
    auto send = [&](const std::string& to) { sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(6454); if (inet_pton(AF_INET, to.c_str(), &a.sin_addr) == 1) sendto(sock_, (const char*)r, sizeof r, 0, (sockaddr*)&a, sizeof a); };
    send(from); if (!loop) { const Nic* n = own ? own : same; if (n && !n->bcast.empty()) send(n->bcast); } polls++;
  }
  void loop() {
    unsigned char b[1500];
    while (run_) {
      sockaddr_in f = {}; int fl = sizeof f; const int n = recvfrom(sock_, (char*)b, sizeof b, 0, (sockaddr*)&f, &fl);
      if (n <= 0) continue; pk++;
      char ip[32]; inet_ntop(AF_INET, &f.sin_addr, ip, sizeof ip);
      if (n < 12 || memcmp(b, "Art-Net", 7) != 0) continue; art++;
      if (!from_.empty() && from_ != ip) { skipped++; continue; }
      const int op = b[8] | (b[9] << 8);
      if (op == 0x2000) { pollReply(ip); continue; }
      if (op == 0x5000 && n >= 18) { const int u = b[14] | (b[15] << 8), len = std::min(512, std::min((b[16] << 8) | b[17], n - 18)); std::lock_guard<std::mutex> l(dm); auto& d = dmx[u]; memcpy(d.data(), b + 18, size_t(std::max(0, len))); dmxN++; continue; }  // ArtPoll — отвечаем, чтобы нас находили пульты и «Генератор таймкода»
      if (op != 0x9700 || n < 19) continue;
      const int fr = b[14], s = b[15], mi = b[16], h = b[17], ty = b[18] & 3; const double fps = kFps[ty];
      if (fr >= int(std::lround(fps)) || s > 59 || mi > 59 || h > 23) continue;
      tc++; if (clk && tcOn) clk->set(h * 3600.0 + mi * 60 + s + (fr + 1) / std::round(fps), fps);
      char t[32]; snprintf(t, sizeof t, "%02d:%02d:%02d:%02d", h, mi, s, fr);
      std::lock_guard<std::mutex> l(m); lastFrom = ip; lastTc = t; lastType = ty; lastT = nowS();
    }
  }
};

/** Приём sACN (E1.31): UDP 5568, группы 239.255.hi.lo по вселенным на всех картах. */
class SacnRx {
 public:
  std::mutex dm; std::map<int, std::array<uint8_t, 512>> dmx; std::atomic<uint64_t> n{0}; std::string err; std::vector<int> unis;
  ~SacnRx() { stop(); }
  bool start(const std::vector<int>& u) { stop(); err.clear(); unis = u; if (u.empty()) return true; WSADATA wd; if (WSAStartup(MAKEWORD(2, 2), &wd) != 0) return false; wsa_ = true;
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); BOOL on = TRUE; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&on, sizeof on); DWORD to = 200; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&to, sizeof to);
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(5568); a.sin_addr.s_addr = INADDR_ANY; if (bind(s, (sockaddr*)&a, sizeof a) != 0) { closesocket(s); err = "порт sACN 5568 занят"; return false; }
    for (int x : u) { char g[32]; snprintf(g, sizeof g, "239.255.%d.%d", (x >> 8) & 255, x & 255); for (auto& c : nics()) { ip_mreq mr = {}; inet_pton(AF_INET, g, &mr.imr_multiaddr); inet_pton(AF_INET, c.ip.c_str(), &mr.imr_interface); setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char*)&mr, sizeof mr); }
      ip_mreq mr = {}; inet_pton(AF_INET, g, &mr.imr_multiaddr); mr.imr_interface.s_addr = INADDR_ANY; setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char*)&mr, sizeof mr); }
    sock_ = s; run_ = true; th_ = std::thread([this] { loop(); }); return true; }
  void stop() { run_ = false; if (th_.joinable()) th_.join(); if (sock_ != INVALID_SOCKET) { closesocket(sock_); sock_ = INVALID_SOCKET; } if (wsa_) { WSACleanup(); wsa_ = false; } }
 private:
  SOCKET sock_ = INVALID_SOCKET; std::thread th_; std::atomic<bool> run_{false}; bool wsa_ = false;
  void loop() { unsigned char b[700]; while (run_) { const int k = recv(sock_, (char*)b, sizeof b, 0); if (k < 126) continue;
      if (b[0] != 0 || b[1] != 0x10 || memcmp(b + 4, "ASC-E1.17", 9) != 0) continue; if (b[18] != 0 || b[19] != 0 || b[20] != 0 || b[21] != 4 || b[117] != 2 || b[125] != 0) continue;
      const int u = (b[113] << 8) | b[114], len = std::min(512, std::min(((b[123] << 8) | b[124]) - 1, k - 126)); std::lock_guard<std::mutex> l(dm); auto& d = dmx[u]; memcpy(d.data(), b + 126, size_t(std::max(0, len))); n++; } }
};

/** MIDI-вход: MTC (если clk задан) и события нот/контроллеров в очередь (ярлыки). Один вход Windows открывается один раз. */
struct MidiEv { int dev, st, d1, d2; };
class MidiIn {
 public:
  XClock* clk = nullptr; bool mtc = false; std::string err, dev; int idx = 0; std::atomic<uint64_t> qf{0}, ev{0};
  std::mutex qm; std::vector<MidiEv> q;
  ~MidiIn() { stop(); }
  static std::vector<std::string> devices() { std::vector<std::string> r; const UINT n = midiInGetNumDevs(); for (UINT i = 0; i < n; i++) { MIDIINCAPSW c = {}; if (midiInGetDevCapsW(i, &c, sizeof c) == MMSYSERR_NOERROR) { char nm[128]; WideCharToMultiByte(CP_UTF8, 0, c.szPname, -1, nm, sizeof nm, nullptr, nullptr); r.push_back(nm); } } return r; }
  bool start(int id) {
    stop(); err.clear(); auto ds = devices(); if (id < 0 || id >= (int)ds.size()) { err = "нет MIDI-входа"; return false; } idx = id; dev = ds[size_t(id)];
    if (midiInOpen(&h_, UINT(id), (DWORD_PTR)&MidiIn::cb, (DWORD_PTR)this, CALLBACK_FUNCTION) != MMSYSERR_NOERROR) { h_ = nullptr; err = "MIDI-вход «" + dev + "» занят другой программой"; return false; }
    sx_.resize(256); hdr_ = {}; hdr_.lpData = sx_.data(); hdr_.dwBufferLength = (DWORD)sx_.size(); midiInPrepareHeader(h_, &hdr_, sizeof hdr_); midiInAddBuffer(h_, &hdr_, sizeof hdr_);
    midiInStart(h_); return true;
  }
  void stop() { if (!h_) return; closing_ = true; midiInStop(h_); midiInReset(h_); midiInUnprepareHeader(h_, &hdr_, sizeof hdr_); midiInClose(h_); h_ = nullptr; closing_ = false; }
  bool on() const { return h_ != nullptr; }
  std::vector<MidiEv> take() { std::lock_guard<std::mutex> l(qm); std::vector<MidiEv> r; r.swap(q); return r; }
 private:
  HMIDIIN h_ = nullptr; MIDIHDR hdr_ = {}; std::vector<char> sx_; int q_[8] = {0}; int fr_ = 0; std::atomic<bool> closing_{false};
  static void CALLBACK cb(HMIDIIN h, UINT msg, DWORD_PTR inst, DWORD_PTR p1, DWORD_PTR) {
    MidiIn* s = (MidiIn*)inst; if (!s || s->closing_) return;
    if (msg == MIM_DATA) { const int st = int(p1 & 0xFF), d1 = int((p1 >> 8) & 0x7F), d2 = int((p1 >> 16) & 0x7F);
      if (st == 0xF1) { if (!s->mtc || !s->clk) return; const int n = d1 >> 4, v = d1 & 15; s->q_[n] = v; s->fr_++; s->qf++;
        if (n == 7 && s->fr_ >= 8) { s->fr_ = 0; const int* Q = s->q_; const int rt = (Q[7] >> 1) & 3; const double fps = kFps[rt];
          s->clk->set((Q[6] | (Q[7] & 1) << 4) * 3600.0 + (Q[4] | Q[5] << 4) * 60 + (Q[2] | Q[3] << 4) + ((Q[0] | Q[1] << 4) + 1.75) / std::round(fps), fps); } return; }
      const int ty = st & 0xF0; if (ty == 0x80 || ty == 0x90 || ty == 0xB0) { s->ev++; std::lock_guard<std::mutex> l(s->qm); if (s->q.size() < 512) s->q.push_back({s->idx, st, d1, d2}); } }
    else if (msg == MIM_LONGDATA) { MIDIHDR* H = (MIDIHDR*)p1; const unsigned char* d = (const unsigned char*)H->lpData;
      if (s->mtc && s->clk && H->dwBytesRecorded >= 10 && d[0] == 0xF0 && d[1] == 0x7F && d[3] == 1 && d[4] == 1) { const int hb = d[5]; const double fps = kFps[(hb >> 5) & 3]; s->fr_ = 0; s->clk->set((hb & 31) * 3600.0 + d[6] * 60 + d[7] + d[8] / std::round(fps), fps, true); }
      if (!s->closing_) midiInAddBuffer(h, H, sizeof *H); }
  }
};

/** Приём OSC (UDP): адрес и числа; сообщения и бандлы. */
struct OscMsg { std::string addr; std::vector<float> f; std::string from; };
class OscRx {
 public:
  std::mutex m; std::vector<OscMsg> q; std::string err; std::atomic<uint64_t> rx{0}; int port = 0;
  ~OscRx() { stop(); }
  bool start(int p) { stop(); err.clear(); WSADATA wd; if (WSAStartup(MAKEWORD(2, 2), &wd) != 0) { err = "сеть"; return false; } wsa_ = true;
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); BOOL on = TRUE; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&on, sizeof on); DWORD to = 200; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&to, sizeof to);
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(u_short(p)); a.sin_addr.s_addr = INADDR_ANY;
    if (bind(s, (sockaddr*)&a, sizeof a) != 0) { closesocket(s); err = "порт " + std::to_string(p) + " занят"; return false; }
    sock_ = s; port = p; run_ = true; th_ = std::thread([this] { loop(); }); return true; }
  void stop() { run_ = false; if (th_.joinable()) th_.join(); if (sock_ != INVALID_SOCKET) { closesocket(sock_); sock_ = INVALID_SOCKET; } if (wsa_) { WSACleanup(); wsa_ = false; } port = 0; }
  bool on() const { return run_; }
  std::vector<OscMsg> take() { std::lock_guard<std::mutex> l(m); std::vector<OscMsg> r; r.swap(q); return r; }
 private:
  SOCKET sock_ = INVALID_SOCKET; std::thread th_; std::atomic<bool> run_{false}; bool wsa_ = false;
  static size_t pad(size_t n) { return (n + 4) & ~size_t(3); }
  void parse(const unsigned char* b, size_t n, const std::string& from, int depth) {
    if (n >= 16 && !memcmp(b, "#bundle", 8) && depth < 4) { size_t p = 16; while (p + 4 <= n) { const uint32_t sz = (b[p] << 24) | (b[p + 1] << 16) | (b[p + 2] << 8) | b[p + 3]; p += 4; if (p + sz > n) break; parse(b + p, sz, from, depth + 1); p += sz; } return; }
    size_t al = strnlen((const char*)b, n); if (al == 0 || al >= n || b[0] != '/') return; OscMsg m; m.addr.assign((const char*)b, al); m.from = from; size_t p = pad(al);
    if (p < n && b[p] == ',') { size_t tl = strnlen((const char*)b + p, n - p); std::string tt((const char*)b + p + 1, tl ? tl - 1 : 0); p += pad(tl);
      for (char t : tt) { if (t == 'f' || t == 'i') { if (p + 4 > n) break; uint32_t u = (b[p] << 24) | (b[p + 1] << 16) | (b[p + 2] << 8) | b[p + 3]; p += 4; float v; if (t == 'f') memcpy(&v, &u, 4); else v = float(int32_t(u)); m.f.push_back(v); }
        else if (t == 'T') m.f.push_back(1); else if (t == 'F') m.f.push_back(0); else if (t == 's') { size_t sl = strnlen((const char*)b + p, n - p); p += pad(sl); } else break; } }
    rx++; std::lock_guard<std::mutex> l(m_); (void)0; std::lock_guard<std::mutex> l2(this->m); if (q.size() < 512) q.push_back(std::move(m)); }
  std::mutex m_;
  void loop() { unsigned char b[4096]; while (run_) { sockaddr_in f = {}; int fl = sizeof f; const int n = recvfrom(sock_, (char*)b, sizeof b, 0, (sockaddr*)&f, &fl); if (n <= 0) continue; char ip[32]; inet_ntop(AF_INET, &f.sin_addr, ip, sizeof ip); parse(b, size_t(n), ip, 0); } }
};

inline std::string fmt(double t, double fps) { if (t < 0) t = 0; const int f = int(std::fmod(t, 1.0) * std::round(fps) + 1e-6), ss = int(t) % 60, mm = int(t / 60) % 60, hh = int(t / 3600) % 24; char b[32]; snprintf(b, sizeof b, "%02d:%02d:%02d:%02d", hh, mm, ss, f); return b; }
inline double parse(const std::string& s, double fps) { int h = 0, m = 0, sc = 0, f = 0; if (sscanf(s.c_str(), "%d:%d:%d:%d", &h, &m, &sc, &f) < 3) return -1; return h * 3600.0 + m * 60 + sc + f / std::round(fps); }

}  // namespace tcx
