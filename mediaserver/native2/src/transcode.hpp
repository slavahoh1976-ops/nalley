// Медиасервер 2 — медиа-менеджер: перекодировка файлов в кодеки движка (HAP / HAP Q / HAP Alpha), как в 1.0.18 (и Media Manager у Hippotizer).
// ffmpeg работает в фоне по очереди, файл кладётся в папку «HAP» рядом с исходником; по готовности все клипы с этим файлом
// переходят на новый и дальше играют через свой декодер HAP (DXT прямо в видеокарту).
#pragma once
#include <deque>

namespace tcq {
const char* kFmtN[] = {"Авто (HAP Q, с прозрачностью — HAP Alpha)", "HAP — меньше данных, быстрее", "HAP Q — лучше цвет", "HAP Alpha — с прозрачностью"};
struct Job { int media = 0; std::wstring src, out; int fmt = 0; std::string label, err; double dur = 0;
  std::atomic<float> pct{0}; std::atomic<int> state{0}; /*0 в очереди, 1 идёт, 2 готово, 3 ошибка, 4 отменено*/ std::atomic<double> eta{0}, speed{0}; std::atomic<bool> cancel{false}; HANDLE proc = nullptr; bool applied = false; double t0 = 0; long long size = 0; };
std::mutex mx; std::deque<std::shared_ptr<Job>> q; std::vector<std::shared_ptr<Job>> all; std::atomic<bool> busy{false}; double gLimitS = 0;  // проверки: перекодировать только начало файла (секунд), чтобы не грузить машину

inline std::wstring outPath(const std::wstring& src, const char* suf) { const size_t sl = src.find_last_of(L"\\/"); const std::wstring dir = (sl == std::wstring::npos ? L"." : src.substr(0, sl)) + L"\\HAP";
  CreateDirectoryW(dir.c_str(), nullptr); std::wstring nm = src.substr(sl == std::wstring::npos ? 0 : sl + 1); const size_t dot = nm.find_last_of(L'.'); if (dot != std::wstring::npos) nm.resize(dot); return dir + L"\\" + nm + wd(suf) + L".mov"; }

/** Один процесс ffmpeg: читаем «-progress» построчно — out_time_us, speed — и считаем проценты и сколько осталось. */
void runJob(Job& J) {
  const bool alpha = J.fmt == 3; const char* hf = J.fmt == 1 ? "hap" : alpha ? "hap_alpha" : "hap_q";
  J.label = J.fmt == 1 ? "HAP" : alpha ? "HAP Alpha" : "HAP Q";
  const std::wstring cmd = L"\"" + wd(A.ffmpeg) + L"\" -hide_banner -nostats -y -i \"" + J.src + L"\"" + (gLimitS > 0 ? L" -t " + std::to_wstring(gLimitS) : std::wstring()) + L" -map 0:v:0 -map 0:a? -vf \"scale=trunc(iw/4)*4:trunc(ih/4)*4\" -c:v hap -format " + wd(hf) +
    L" -chunks 4 -c:a pcm_s16le -progress pipe:1 \"" + J.out + L"\"";
  SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE}; HANDLE r = nullptr, w = nullptr; if (!CreatePipe(&r, &w, &sa, 1 << 16)) { J.err = "нет канала"; J.state = 3; return; }
  SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0); HANDLE nul = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
  STARTUPINFOW si = {}; si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = w; si.hStdError = nul; si.hStdInput = nullptr;
  PROCESS_INFORMATION pi = {}; std::vector<wchar_t> b(cmd.begin(), cmd.end()); b.push_back(0);
  if (!CreateProcessW(nullptr, b.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, nullptr, &si, &pi)) { CloseHandle(r); CloseHandle(w); if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul); J.err = "ffmpeg не запустился"; J.state = 3; return; }
  CloseHandle(w); if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul); J.proc = pi.hProcess; J.state = 1; J.t0 = tcx::nowS();
  std::string line, acc; char buf[2048]; DWORD got = 0;
  while (ReadFile(r, buf, sizeof buf, &got, nullptr) && got) { acc.append(buf, got); size_t p;
    while ((p = acc.find('\n')) != std::string::npos) { line = acc.substr(0, p); acc.erase(0, p + 1); if (!line.empty() && line.back() == '\r') line.pop_back();
      if (line.rfind("out_time_us=", 0) == 0 || line.rfind("out_time_ms=", 0) == 0) { const double t = atof(line.c_str() + 12) / 1e6; if (J.dur > 0) J.pct = float(std::min(99.0, t / J.dur * 100));
        const double el = tcx::nowS() - J.t0; if (t > 0.5 && J.dur > 0) J.eta = el / t * (J.dur - t); }
      else if (line.rfind("speed=", 0) == 0) J.speed = atof(line.c_str() + 6); }
    if (J.cancel) { TerminateProcess(pi.hProcess, 1); break; } }
  WaitForSingleObject(pi.hProcess, 10000); DWORD code = 1; GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); CloseHandle(r); J.proc = nullptr;
  if (J.cancel) { DeleteFileW(J.out.c_str()); J.state = 4; return; }
  WIN32_FILE_ATTRIBUTE_DATA fa; if (code == 0 && GetFileAttributesExW(J.out.c_str(), GetFileExInfoStandard, &fa)) { J.size = ((long long)fa.nFileSizeHigh << 32) | fa.nFileSizeLow; J.pct = 100; J.state = 2; }
  else { J.err = code ? "ffmpeg закончил с ошибкой " + std::to_string(code) : "файла нет"; DeleteFileW(J.out.c_str()); J.state = 3; } }
void worker() { for (;;) { std::shared_ptr<Job> J; { std::lock_guard<std::mutex> g(mx); if (q.empty()) { busy = false; return; } J = q.front(); q.pop_front(); } if (!J->cancel) runJob(*J); else J->state = 4; } }

std::shared_ptr<Job> jobOf(int media) { std::lock_guard<std::mutex> g(mx); for (auto it = all.rbegin(); it != all.rend(); ++it) if ((*it)->media == media && (*it)->state <= 1) return *it; return nullptr; }
/** Поставить файл медиатеки в очередь. fmt: 0 авто, 1 HAP, 2 HAP Q, 3 HAP Alpha. */
bool start(int media, int fmt) {
  if (A.ffmpeg.empty()) { A.status = "Перекодировка недоступна: нет ffmpeg рядом с программой"; return false; }
  std::shared_ptr<Media> m; { std::lock_guard<std::mutex> g(A.mm); for (auto& x : A.media) if (x->id == media) m = x; }
  if (!m || m->path.empty() || m->img) { A.status = "Перекодировать можно видеофайл с диска"; return false; }
  if (jobOf(media)) { A.status = "Уже перекодируется: " + m->name; return false; }
  if (fmt == 0) fmt = (m->vinfo.find("Alpha") != std::string::npos && m->vinfo.find("No Alpha") == std::string::npos) || m->vinfo.find("rgba") != std::string::npos || m->vinfo.find("yuva") != std::string::npos ? 3 : 2;
  auto J = std::make_shared<Job>(); J->media = media; J->src = m->path; J->fmt = fmt; J->dur = gLimitS > 0 ? gLimitS : m->dur; J->out = outPath(m->path, fmt == 1 ? "_hap" : fmt == 3 ? "_hapalpha" : "_hapq");
  J->label = fmt == 1 ? "HAP" : fmt == 3 ? "HAP Alpha" : "HAP Q";
  { std::lock_guard<std::mutex> g(mx); q.push_back(J); all.push_back(J); }
  if (!busy.exchange(true)) std::thread(worker).detach();  // свой поток на очередь; закончится сам
  A.status = "В очереди на перекодировку: " + m->name + " → " + J->label; return true; }
void cancel(int media) { if (auto J = jobOf(media)) { J->cancel = true; if (J->state == 0) J->state = 4; } }
/** Что показать у файла: «HAP Q: 42 % · осталось 0:31 · ×2,4». Пусто — не перекодируется. */
std::string state(int media) { auto J = jobOf(media); if (!J) return {}; if (J->state == 0) return "в очереди на перекодировку…";
  char b[96]; snprintf(b, sizeof b, "%s: %d %%", J->label.c_str(), int(J->pct)); std::string s = b; if (J->eta > 1) s += " · осталось " + fmtTime(J->eta); if (J->speed > 0) { snprintf(b, sizeof b, " · ×%.1f", double(J->speed)); s += b; } return s; }
/** Каждый кадр: готовые — в медиатеку, и все клипы со старым файлом переходят на новый. */
void step() {
  std::vector<std::shared_ptr<Job>> fin; { std::lock_guard<std::mutex> g(mx); for (auto& J : all) if (!J->applied && J->state >= 2) { J->applied = true; fin.push_back(J); } }
  for (auto& J : fin) { std::string nm; { std::lock_guard<std::mutex> g(A.mm); for (auto& x : A.media) if (x->id == J->media) nm = x->name; }
    if (J->state == 3) { A.status = "Перекодировка «" + nm + "» не удалась: " + J->err; continue; } if (J->state == 4) { A.status = "Перекодировка «" + nm + "» отменена"; continue; }
    const int nid = A.addFile(J->out); if (nid < 0) { A.status = "Перекодировано, но файл не открылся: " + u8(J->out); continue; } int n = 0;
    for (auto& L : A.layers) { for (auto& row : L.dk) for (auto& C : row) if (C.media == J->media) { C.media = nid; n++; } for (Clip* C : {&L.ext, &L.bump, &L.extPrev}) if (C->media == J->media) { C->media = nid; n++; } }
    char b[64]; snprintf(b, sizeof b, " (%.0f МБ за %s)", J->size / 1048576.0, fmtTime(tcx::nowS() - J->t0).c_str());
    A.status = "Готово: «" + nm + "» → " + J->label + b + ", клипов переведено: " + std::to_string(n) + " — теперь играет через движок"; } }
/** Пункты меню для файла: подменю форматов или «Отменить (N %)». */
void menu(int media) {
  if (jobOf(media)) { char b[64]; snprintf(b, sizeof b, "Отменить перекодировку (%d %%)", int(jobOf(media)->pct)); if (ImGui::MenuItem(b)) cancel(media); return; }
  if (ImGui::BeginMenu("Перекодировать для движка", !A.ffmpeg.empty())) { for (int i = 0; i < 4; i++) if (ImGui::MenuItem(kFmtN[i])) start(media, i); ImGui::EndMenu(); } }
void stopAll() { std::lock_guard<std::mutex> g(mx); for (auto& J : all) { J->cancel = true; if (J->proc) TerminateProcess(J->proc, 1); } q.clear(); }  // выход: ffmpeg не остаётся висеть
}  // namespace tcq
