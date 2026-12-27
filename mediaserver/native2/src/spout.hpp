#pragma once
// ───────── Spout (как «Обмен текстурами» в Resolume): кадр композиции — общей текстурой DirectX 11 другим программам на этом ПК ─────────
// Протокол Spout 2: общая текстура (D3D11_RESOURCE_MISC_SHARED), её описание — в общей памяти с именем отправителя
// (SharedTextureInfo, 280 байт), имя — в списке «SpoutSenderNames» (по 256 байт на имя), доступ к текстуре — мьютекс «<имя>_SpoutAccessMutex».
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <string>
#include <cstring>
namespace spout {
using Microsoft::WRL::ComPtr;
#pragma pack(push, 4)
struct SharedTextureInfo { uint32_t shareHandle, width, height, format, usage; wchar_t description[128]; uint32_t partnerId; };
#pragma pack(pop)
static_assert(sizeof(SharedTextureInfo) == 280, "SharedTextureInfo — 280 байт, как в Spout");
constexpr int kMaxSenders = 64, kNameLen = 256;

/** Общая память с мьютексом «<имя>_mutex» (как SpoutSharedMemory). */
struct Shm {
  HANDLE map = nullptr, mx = nullptr; uint8_t* p = nullptr; size_t sz = 0;
  bool open(const std::string& name, size_t size) {
    close(); sz = size;
    map = CreateFileMappingA(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, DWORD(size), name.c_str()); if (!map) return false;
    p = (uint8_t*)MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, size); if (!p) { close(); return false; }
    mx = CreateMutexA(nullptr, FALSE, (name + "_mutex").c_str()); return true; }
  bool lock() { return !mx || WaitForSingleObject(mx, 67) != WAIT_TIMEOUT; } void unlock() { if (mx) ReleaseMutex(mx); }
  void close() { if (p) UnmapViewOfFile(p); if (map) CloseHandle(map); if (mx) CloseHandle(mx); p = nullptr; map = mx = nullptr; }
  ~Shm() { close(); }
};

class Sender {
 public:
  std::string name = "Mediaserver 2", err; bool on = false; unsigned long long frames = 0;
  /** Включить: имя отправителя (уникальное — к занятому добавляется номер). */
  bool start(const std::string& want) {
    stop(); err.clear();
    if (!names_.open("SpoutSenderNames", size_t(kMaxSenders) * kNameLen)) { err = "нет общей памяти Spout"; return false; }
    std::string nm = want; for (int k = 2; taken(nm) && k < 99; k++) nm = want + " " + std::to_string(k);
    nm_ = nm; name = nm;
    if (!add(nm_)) { err = "список отправителей Spout полон"; names_.close(); return false; }
    { Shm act; if (act.open("ActiveSenderName", kNameLen) && act.lock()) { if (!act.p[0]) strncpy((char*)act.p, nm_.c_str(), kNameLen - 1); act.unlock(); } }
    if (!info_.open(nm_, sizeof(SharedTextureInfo))) { err = "нет общей памяти отправителя"; remove(); return false; }
    am_ = CreateMutexA(nullptr, FALSE, (nm_ + "_SpoutAccessMutex").c_str());
    on = true; frames = 0; return true; }
  void stop() {
    if (!on && nm_.empty()) return;
    remove(); { Shm act; if (act.open("ActiveSenderName", kNameLen) && act.lock()) { if (!strncmp((char*)act.p, nm_.c_str(), kNameLen)) memset(act.p, 0, kNameLen); act.unlock(); } }
    info_.close(); names_.close(); if (am_) CloseHandle(am_); am_ = nullptr; tex_.Reset(); w_ = h_ = 0; nm_.clear(); on = false; }
  /** Отправить кадр: src — текстура композиции (RGBA 8 бит). */
  void send(ID3D11Device* dev, ID3D11DeviceContext* ctx, ID3D11Texture2D* src) {
    if (!on || !src) return; D3D11_TEXTURE2D_DESC sd; src->GetDesc(&sd);
    if (!tex_ || sd.Width != w_ || sd.Height != h_ || sd.Format != fmt_) {
      tex_.Reset(); D3D11_TEXTURE2D_DESC d = {}; d.Width = sd.Width; d.Height = sd.Height; d.MipLevels = 1; d.ArraySize = 1; d.Format = sd.Format; d.SampleDesc.Count = 1;
      d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET; d.MiscFlags = D3D11_RESOURCE_MISC_SHARED;
      if (FAILED(dev->CreateTexture2D(&d, nullptr, &tex_))) { err = "не создать общую текстуру"; return; }
      ComPtr<IDXGIResource> r; HANDLE h = nullptr; if (FAILED(tex_.As(&r)) || FAILED(r->GetSharedHandle(&h))) { err = "нет общего дескриптора"; tex_.Reset(); return; }
      w_ = sd.Width; h_ = sd.Height; fmt_ = sd.Format;
      if (info_.lock()) { SharedTextureInfo* I = (SharedTextureInfo*)info_.p; memset(I, 0, sizeof *I); I->shareHandle = uint32_t(uintptr_t(h)); I->width = w_; I->height = h_; I->format = uint32_t(fmt_); I->usage = 0;
        wchar_t exe[128] = {}; GetModuleFileNameW(nullptr, exe, 127); wcsncpy(I->description, exe, 127); info_.unlock(); } }
    const bool got = !am_ || WaitForSingleObject(am_, 4) != WAIT_TIMEOUT;  // приёмник читает — кадр пропускаем, не ждём
    if (!got) return;
    ctx->CopyResource(tex_.Get(), src); ctx->Flush(); frames++;
    if (am_) ReleaseMutex(am_); }
  ~Sender() { stop(); }
 private:
  Shm names_, info_; HANDLE am_ = nullptr; std::string nm_; ComPtr<ID3D11Texture2D> tex_; UINT w_ = 0, h_ = 0; DXGI_FORMAT fmt_ = DXGI_FORMAT_UNKNOWN;
  bool taken(const std::string& n) { bool t = false; if (names_.lock()) { for (int i = 0; i < kMaxSenders; i++) { const char* s = (const char*)names_.p + i * kNameLen; if (!s[0]) break; if (n == s) { t = true; break; } } names_.unlock(); } return t; }
  bool add(const std::string& n) { bool ok = false; if (names_.lock()) { for (int i = 0; i < kMaxSenders; i++) { char* s = (char*)names_.p + i * kNameLen; if (!s[0]) { strncpy(s, n.c_str(), kNameLen - 1); ok = true; break; } if (n == s) { ok = true; break; } } names_.unlock(); } return ok; }
  void remove() { if (nm_.empty() || !names_.p) return; if (names_.lock()) { int i = 0; for (; i < kMaxSenders; i++) { const char* s = (const char*)names_.p + i * kNameLen; if (!s[0]) return names_.unlock(); if (nm_ == s) break; }
      if (i < kMaxSenders) { memmove(names_.p + i * kNameLen, names_.p + (i + 1) * kNameLen, size_t(kMaxSenders - i - 1) * kNameLen); memset(names_.p + (kMaxSenders - 1) * kNameLen, 0, kNameLen); } names_.unlock(); } }
};
}  // namespace spout
