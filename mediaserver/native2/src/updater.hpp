#pragma once
// ───────── Обновление как в VLP: кнопка с номером версии справа вверху; программа сама проверяет GitHub,
// подсвечивает кнопку, предлагает «Обновить» — скачивает архив, заменяет файлы и перезапускается ─────────
#include <urlmon.h>
#include <thread>
#include <mutex>
#include <atomic>
namespace upd {
inline const wchar_t* kApi = L"https://api.github.com/repos/slavahoh1976-ops/nalley/releases?per_page=40";
inline std::mutex mx; inline std::string newVer, url, notes, page, err; inline std::atomic<int> state{0};  // 0 — нет данных, 1 — проверяю, 2 — есть новая, 3 — последняя, 4 — ошибка, 5 — качаю, 6 — ставлю
inline std::atomic<long long> got{0}, total{0};  // скачано / всего байт (полоса загрузки)
inline std::atomic<bool> asked{false}; inline double lastCheck = -1e9; inline bool off = false;  // в самопроверке и проверке интерфейса — не проверяем
inline std::vector<int> vnum(const std::string& v) { std::vector<int> r; int x = 0; bool any = false; for (char c : v) { if (c >= '0' && c <= '9') { x = x * 10 + (c - '0'); any = true; } else if (c == '.') { r.push_back(x); x = 0; any = false; } else break; } if (any || !r.empty()) r.push_back(x); while (r.size() < 3) r.push_back(0); return r; }
inline bool newer(const std::string& a, const std::string& b) { const auto x = vnum(a), y = vnum(b); for (int i = 0; i < 3; i++) if (x[size_t(i)] != y[size_t(i)]) return x[size_t(i)] > y[size_t(i)]; return false; }
inline std::wstring tmpDir() { wchar_t t[MAX_PATH]; GetTempPathW(MAX_PATH, t); std::wstring d = std::wstring(t) + L"ms2upd"; CreateDirectoryW(d.c_str(), nullptr); return d; }
inline std::string jstr(const std::string& s, size_t from, const char* key, size_t lim) {  // значение "key":"..." после from (до lim)
  const std::string k = std::string("\"") + key + "\":"; size_t p = s.find(k, from); if (p == std::string::npos || p >= lim) return ""; p += k.size(); while (p < s.size() && s[p] == ' ') p++; if (p >= s.size() || s[p] != '"') return "";
  std::string o; for (size_t i = p + 1; i < s.size(); i++) { char c = s[i]; if (c == '\\' && i + 1 < s.size()) { char n = s[++i]; o += n == 'n' ? '\n' : n == 'r' ? '\r' : n == 't' ? ' ' : n; continue; } if (c == '"') break; o += c; } return o; }
/** Проверить GitHub (в фоне): самый новый выпуск «mediaserver2-v…» с архивом для Windows. */
inline void check(bool user) {
  if (off) return;
  if (state == 1 || state == 5 || state == 6) return; state = 1; lastCheck = ImGui::GetTime();
  std::thread([user] {
    const std::wstring f = tmpDir() + L"\\rel.json"; const std::wstring api = std::wstring(kApi) + L"&t=" + std::to_wstring(GetTickCount64());  // свежий ответ, не из кэша
    if (URLDownloadToFileW(nullptr, api.c_str(), f.c_str(), 0, nullptr) != S_OK) { std::lock_guard<std::mutex> g(mx); err = "нет связи с GitHub"; state = 4; return; }
    std::string s; { FILE* fp = _wfopen(f.c_str(), L"rb"); if (fp) { char b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, fp)) > 0) s.append(b, n); fclose(fp); } }
    std::string bv, bu, bn, bp; size_t p = 0;
    while ((p = s.find("\"tag_name\":", p)) != std::string::npos) {
      const size_t nx = s.find("\"tag_name\":", p + 10), lim = nx == std::string::npos ? s.size() : nx;
      size_t rs = s.rfind("\"url\":", p); if (rs == std::string::npos) rs = 0;  // начало выпуска
      const std::string tag = jstr(s, p, "tag_name", lim); p += 10;
      if (tag.rfind("mediaserver2-v", 0) != 0) continue; const std::string v = tag.substr(14);
      std::string zu; size_t q = rs; while ((q = s.find("\"browser_download_url\":", q)) != std::string::npos && q < lim) { const std::string u = jstr(s, q, "browser_download_url", lim); q += 20; if (u.size() > 12 && u.compare(u.size() - 12, 12, "-Windows.zip") == 0) { zu = u; break; } }
      if (zu.empty()) continue;
      if (bv.empty() || newer(v, bv)) { bv = v; bu = zu; bn = jstr(s, rs, "body", lim); bp = jstr(s, rs, "html_url", lim); }
    }
    std::lock_guard<std::mutex> g(mx);
    if (bv.empty()) { err = "выпусков пока нет"; state = 4; return; }
    if (newer(bv, MS2_VERSION)) { newVer = bv; url = bu; page = bp; notes = bn.size() > 900 ? bn.substr(0, 900) + "…" : bn; state = 2; if (user) asked = false; }
    else state = 3;
  }).detach();
}
/** Ход загрузки для URLDownloadToFileW: сколько скачано — в got/total. */
struct Prog : public IBindStatusCallback {
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r, void** o) override { if (r == IID_IUnknown || r == IID_IBindStatusCallback) { *o = this; return S_OK; } *o = nullptr; return E_NOINTERFACE; }
  ULONG STDMETHODCALLTYPE AddRef() override { return 1; } ULONG STDMETHODCALLTYPE Release() override { return 1; }
  HRESULT STDMETHODCALLTYPE OnStartBinding(DWORD, IBinding*) override { return S_OK; } HRESULT STDMETHODCALLTYPE GetPriority(LONG*) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE OnLowResource(DWORD) override { return S_OK; } HRESULT STDMETHODCALLTYPE OnStopBinding(HRESULT, LPCWSTR) override { return S_OK; }
  HRESULT STDMETHODCALLTYPE GetBindInfo(DWORD*, BINDINFO*) override { return E_NOTIMPL; } HRESULT STDMETHODCALLTYPE OnDataAvailable(DWORD, DWORD, FORMATETC*, STGMEDIUM*) override { return S_OK; }
  HRESULT STDMETHODCALLTYPE OnObjectAvailable(REFIID, IUnknown*) override { return S_OK; }
  HRESULT STDMETHODCALLTYPE OnProgress(ULONG cur, ULONG max, ULONG, LPCWSTR) override { got = (long long)cur; if (max > 0) total = (long long)max; return S_OK; } };
/** Скачать архив и поставить: распаковка рядом, после выхода программы файлы заменяются, программа запускается снова. */
inline void install() {
  std::string u; { std::lock_guard<std::mutex> g(mx); u = url; } if (u.empty() || state == 5 || state == 6) return; state = 5;
  std::thread([u] {
    const std::wstring d = tmpDir(), zip = d + L"\\ms2.zip", x = d + L"\\x"; const std::wstring wu = wd(u);
    DeleteFileW(zip.c_str()); got = 0; total = 0; Prog pr;
    if (URLDownloadToFileW(nullptr, wu.c_str(), zip.c_str(), 0, &pr) != S_OK) { std::lock_guard<std::mutex> g(mx); err = "не удалось скачать"; state = 4; return; }
    state = 6;
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH); std::wstring app(exe); const std::wstring dir = app.substr(0, app.find_last_of(L"\\/"));
    const std::wstring cmd = d + L"\\update.cmd"; const DWORD pid = GetCurrentProcessId();
    const std::wstring lg = d + L"\\update.log";  // журнал шагов установки (если что-то пойдёт не так — видно, где)
    std::wstring sc = L"@echo off\r\nchcp 65001 >nul\r\nset P=" + std::to_wstring(pid) + L"\r\n"
      L"echo %date% %time% start > \"" + lg + L"\"\r\n"
      L"powershell -NoProfile -WindowStyle Hidden -Command \"Wait-Process -Id %P% -Timeout 20 -ErrorAction SilentlyContinue; Stop-Process -Id %P% -Force -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 800\"\r\n"  // программа не закрылась за 20 с — закрываем сами
      L"echo %time% closed >> \"" + lg + L"\"\r\n"
      L"rmdir /s /q \"" + x + L"\" 2>nul\r\npowershell -NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -Command \"Expand-Archive -LiteralPath '" + zip + L"' -DestinationPath '" + x + L"' -Force\" >> \"" + lg + L"\" 2>&1\r\n"
      L"echo %time% unzipped >> \"" + lg + L"\"\r\n"
      L"robocopy \"" + x + L"\" \"" + dir + L"\" /E /R:15 /W:1 /NFL /NDL /NJH /NJS >> \"" + lg + L"\"\r\necho %time% robocopy %ERRORLEVEL% >> \"" + lg + L"\"\r\n"
      L"start \"\" \"" + app + L"\"\r\necho %time% restarted >> \"" + lg + L"\"\r\n";
    { FILE* fp = _wfopen(cmd.c_str(), L"wb"); if (fp) { const std::string sc8 = u8(sc); fwrite(sc8.data(), 1, sc8.size(), fp); fclose(fp); } }
    STARTUPINFOW si = {sizeof si}; si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE; PROCESS_INFORMATION pi = {};
    std::wstring cl = L"cmd.exe /c \"" + cmd + L"\"";
    if (CreateProcessW(nullptr, cl.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); Sleep(1500); gUpdExit = true; PostMessageW(A.hwnd, WM_CLOSE, 0, 0); }  // полторы секунды — видно «100 %, ставлю»
    else { std::lock_guard<std::mutex> g(mx); err = "не удалось запустить установку"; state = 4; }
  }).detach();
}
}  // namespace upd
