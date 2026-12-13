#include "novus_scan/AobScan.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cctype>
#include <vector>

namespace novus_scan {
namespace {

bool regionReadable(DWORD protect) {
  const DWORD p = protect & 0xFF;
  switch (p) {
    case PAGE_READONLY:
    case PAGE_READWRITE:
    case PAGE_WRITECOPY:
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
      return true;
    default:
      return false;
  }
}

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

struct PatByte {
  bool wild = false;
  std::uint8_t v = 0;
};

bool parsePattern(const std::string& pattern, std::vector<PatByte>* out, std::string* error) {
  out->clear();
  std::size_t i = 0;
  const auto skipWs = [&]() {
    while (i < pattern.size() &&
           (pattern[i] == ' ' || pattern[i] == '\t' || pattern[i] == '\r' || pattern[i] == '\n'))
      ++i;
  };
  skipWs();
  if (i >= pattern.size()) {
    *error = "empty AOB pattern";
    return false;
  }
  while (i < pattern.size()) {
    skipWs();
    if (i >= pattern.size()) break;
    if (pattern[i] == '?') {
      ++i;
      if (i < pattern.size() && pattern[i] == '?') ++i;
      out->push_back(PatByte{true, 0});
      continue;
    }
    auto hex = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    if (i + 1 >= pattern.size()) {
      *error = "truncated hex byte in AOB";
      return false;
    }
    const int hi = hex(pattern[i]);
    const int lo = hex(pattern[i + 1]);
    if (hi < 0 || lo < 0) {
      *error = "invalid hex in AOB near: " + pattern.substr(i, 4);
      return false;
    }
    out->push_back(PatByte{false, static_cast<std::uint8_t>((hi << 4) | lo)});
    i += 2;
  }
  if (out->empty()) {
    *error = "empty AOB pattern";
    return false;
  }
  return true;
}

bool matchAt(const std::uint8_t* data, std::size_t n, const std::vector<PatByte>& pat) {
  if (n < pat.size()) return false;
  for (std::size_t i = 0; i < pat.size(); ++i) {
    if (pat[i].wild) continue;
    if (data[i] != pat[i].v) return false;
  }
  return true;
}

}  // namespace

void AobScanner::requestCancel() { cancel_.store(true); }

ExactDwordScanResult AobScanner::scan(const AobScanRequest& req) {
  cancel_.store(false);
  ExactDwordScanResult out;
  if (req.pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  std::vector<PatByte> pat;
  std::string perr;
  if (!parsePattern(req.pattern, &pat, &perr)) {
    out.error = perr;
    return out;
  }

  HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, req.pid);
  if (!h) {
    out.error = "OpenProcess failed: " + winErrorMessage(GetLastError());
    return out;
  }

  SYSTEM_INFO si{};
  GetSystemInfo(&si);
  auto* addr = reinterpret_cast<std::uint8_t*>(si.lpMinimumApplicationAddress);
  auto* maxAddr = reinterpret_cast<std::uint8_t*>(si.lpMaximumApplicationAddress);
  const std::size_t patLen = pat.size();

  while (addr < maxAddr && !cancel_.load()) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, addr, &mbi, sizeof(mbi)) == 0) break;
    auto* base = reinterpret_cast<std::uint8_t*>(mbi.BaseAddress);
    const SIZE_T regionSize = mbi.RegionSize;
    auto* next = base + regionSize;
    if (mbi.State == MEM_COMMIT && regionReadable(mbi.Protect) && regionSize >= patLen) {
      std::vector<std::uint8_t> buf(regionSize);
      SIZE_T got = 0;
      if (ReadProcessMemory(h, base, buf.data(), regionSize, &got) && got >= patLen) {
        out.progress.bytesTotal += got;
        for (SIZE_T off = 0; off + patLen <= got && !cancel_.load(); ++off) {
          if (matchAt(buf.data() + off, got - off, pat)) {
            ScanHit hit;
            hit.address = reinterpret_cast<std::uint64_t>(base + off);
            hit.value = buf[off];
            out.hits.push_back(hit);
            if (out.hits.size() >= req.maxHits) {
              out.ok = true;
              CloseHandle(h);
              out.progress.hitCount = out.hits.size();
              return out;
            }
          }
          if ((off & 0xFFF) == 0) out.progress.bytesScanned = out.progress.bytesTotal + off;
        }
        out.progress.bytesScanned = out.progress.bytesTotal;
      }
    }
    if (next <= addr) break;
    addr = next;
  }

  CloseHandle(h);
  if (cancel_.load()) {
    out.error = "cancelled";
    return out;
  }
  out.ok = true;
  out.progress.hitCount = out.hits.size();
  return out;
}

}  // namespace novus_scan
