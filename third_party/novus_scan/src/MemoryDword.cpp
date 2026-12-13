#include "novus_scan/MemoryDword.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <chrono>
#include <cstring>

namespace novus_scan {
namespace {

std::string winErrorMessage(DWORD code) {
  char buf[256] = {};
  const DWORD n = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                                 nullptr, code, 0, buf, static_cast<DWORD>(sizeof(buf)), nullptr);
  if (n == 0) {
    return "Win32 error " + std::to_string(code);
  }
  std::string s(buf);
  while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) {
    s.pop_back();
  }
  return s;
}

HANDLE openRw(std::uint32_t pid, std::string* error) {
  HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION |
                             PROCESS_QUERY_INFORMATION,
                         FALSE, pid);
  if (!h && error) {
    *error = "OpenProcess failed: " + winErrorMessage(GetLastError());
  }
  return h;
}

bool validSize(std::uint8_t sizeBytes) {
  return sizeBytes == 1 || sizeBytes == 2 || sizeBytes == 4 || sizeBytes == 8;
}

}  // namespace

WriteValueResult writeValue(std::uint32_t pid, std::uint64_t address, std::uint64_t value,
                            std::uint8_t sizeBytes) {
  WriteValueResult out;
  if (pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  if (address == 0) {
    out.error = "address is 0";
    return out;
  }
  if (!validSize(sizeBytes)) {
    out.error = "sizeBytes must be 1/2/4/8";
    return out;
  }

  std::string err;
  HANDLE h = openRw(pid, &err);
  if (!h) {
    out.error = err;
    return out;
  }

  std::uint8_t buf[8] = {};
  std::memcpy(buf, &value, sizeBytes);

  SIZE_T written = 0;
  const BOOL ok =
      WriteProcessMemory(h, reinterpret_cast<LPVOID>(address), buf, sizeBytes, &written);
  const DWORD last = GetLastError();
  CloseHandle(h);

  if (!ok || written != sizeBytes) {
    out.error = "WriteProcessMemory failed: " + winErrorMessage(last);
    return out;
  }
  out.ok = true;
  return out;
}

ReadValueResult readValue(std::uint32_t pid, std::uint64_t address, std::uint8_t sizeBytes) {
  ReadValueResult out;
  if (pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  if (address == 0) {
    out.error = "address is 0";
    return out;
  }
  if (!validSize(sizeBytes)) {
    out.error = "sizeBytes must be 1/2/4/8";
    return out;
  }

  std::string err;
  HANDLE h = openRw(pid, &err);
  if (!h) {
    out.error = err;
    return out;
  }

  std::uint8_t buf[8] = {};
  SIZE_T got = 0;
  const BOOL ok =
      ReadProcessMemory(h, reinterpret_cast<LPCVOID>(address), buf, sizeBytes, &got);
  const DWORD last = GetLastError();
  CloseHandle(h);

  if (!ok || got != sizeBytes) {
    out.error = "ReadProcessMemory failed: " + winErrorMessage(last);
    return out;
  }
  std::uint64_t v = 0;
  std::memcpy(&v, buf, sizeBytes);
  out.value = v;
  out.ok = true;
  return out;
}

ReadBytesResult readBytes(std::uint32_t pid, std::uint64_t address, std::uint32_t byteCount) {
  ReadBytesResult out;
  if (pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  if (address == 0) {
    out.error = "address is 0";
    return out;
  }
  if (byteCount == 0) byteCount = 256;
  if (byteCount > 4096) byteCount = 4096;

  std::string err;
  HANDLE h = openRw(pid, &err);
  if (!h) {
    out.error = err;
    return out;
  }

  out.data.assign(byteCount, 0);
  SIZE_T got = 0;
  const BOOL ok = ReadProcessMemory(h, reinterpret_cast<LPCVOID>(address), out.data.data(),
                                    byteCount, &got);
  const DWORD last = GetLastError();
  CloseHandle(h);

  if (!ok && got == 0) {
    out.error = "ReadProcessMemory failed: " + winErrorMessage(last);
    out.data.clear();
    return out;
  }
  out.data.resize(got);
  out.ok = true;
  return out;
}

DwordFreezeService::DwordFreezeService() = default;

DwordFreezeService::~DwordFreezeService() { stop(); }

void DwordFreezeService::replaceEntries(std::uint32_t pid, std::vector<FreezeEntry> entries) {
  {
    std::lock_guard<std::mutex> lock(mu_);
    pid_ = pid;
    entries_ = std::move(entries);
  }
  if (pid == 0) {
    stop();
    return;
  }
  bool empty = false;
  {
    std::lock_guard<std::mutex> lock(mu_);
    empty = entries_.empty();
  }
  if (empty) {
    stop();
    return;
  }
  ensureThread();
}

void DwordFreezeService::clear() {
  {
    std::lock_guard<std::mutex> lock(mu_);
    entries_.clear();
    pid_ = 0;
  }
  stop();
}

void DwordFreezeService::stop() {
  stop_.store(true);
  if (thread_.joinable()) {
    thread_.join();
  }
  running_.store(false);
  stop_.store(false);
}

void DwordFreezeService::ensureThread() {
  if (running_.load()) {
    return;
  }
  if (thread_.joinable()) {
    thread_.join();
  }
  stop_.store(false);
  running_.store(true);
  thread_ = std::thread([this]() { threadMain(); });
}

void DwordFreezeService::threadMain() {
  while (!stop_.load()) {
    std::uint32_t pid = 0;
    std::vector<FreezeEntry> snapshot;
    {
      std::lock_guard<std::mutex> lock(mu_);
      pid = pid_;
      snapshot = entries_;
    }
    if (pid == 0 || snapshot.empty()) {
      break;
    }
    for (const auto& e : snapshot) {
      if (stop_.load()) {
        break;
      }
      const std::uint8_t sz = e.sizeBytes ? e.sizeBytes : 4;
      (void)writeValue(pid, e.address, e.value, sz);
    }
    for (int i = 0; i < 15 && !stop_.load(); ++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }
  running_.store(false);
}

}  // namespace novus_scan
