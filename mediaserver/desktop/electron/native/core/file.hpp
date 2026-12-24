// Медиасервер — чтение файла с указанного места (без общего «курсора»: два потока могут читать один файл одновременно).
#pragma once
#include <cstdint>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace ms {

class File {
 public:
  File() = default;
  File(const File&) = delete;
  File& operator=(const File&) = delete;
  ~File() { close(); }
  bool open(const std::string& path) {
    close();
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (n <= 0) return false;
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &w[0], n);
    // последовательное чтение: система сама читает наперёд; общий доступ — файл можно открыть ещё раз
    h_ = CreateFileW(w.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                     FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    return h_ != INVALID_HANDLE_VALUE;
#else
    fd_ = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
    return fd_ >= 0;
#endif
  }
  void close() {
#ifdef _WIN32
    if (h_ != INVALID_HANDLE_VALUE) CloseHandle(h_);
    h_ = INVALID_HANDLE_VALUE;
#else
    if (fd_ >= 0) ::close(fd_);
    fd_ = -1;
#endif
  }
  /** Прочитать ровно n байт с места off. false — ошибка или файл короче. */
  bool read(uint64_t off, void* dst, size_t n) const {
    uint8_t* p = static_cast<uint8_t*>(dst);
    while (n) {
#ifdef _WIN32
      OVERLAPPED ov = {};
      ov.Offset = DWORD(off & 0xffffffffu);
      ov.OffsetHigh = DWORD(off >> 32);
      DWORD chunk = n > 0x40000000u ? 0x40000000u : DWORD(n), got = 0;
      if (!ReadFile(h_, p, chunk, &got, &ov) || got == 0) return false;
#else
      ssize_t got = ::pread(fd_, p, n, off_t(off));
      if (got <= 0) return false;
#endif
      p += got; off += uint64_t(got); n -= size_t(got);
    }
    return true;
  }

 private:
#ifdef _WIN32
  HANDLE h_ = INVALID_HANDLE_VALUE;
#else
  int fd_ = -1;
#endif
};

}  // namespace ms
