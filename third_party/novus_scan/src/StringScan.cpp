#include "novus_scan/StringScan.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cctype>
#include <cstring>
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
  FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, code, 0, buf,
                 static_cast<DWORD>(sizeof(buf)), nullptr);
  std::string s(buf);
  while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
  if (s.empty()) s = "Win32 error " + std::to_string(code);
  return s;
}

std::vector<std::uint8_t> encodeNeedle(const std::string& text, StringEncoding enc,
                                       std::string* error) {
  std::vector<std::uint8_t> needle;
  if (text.empty()) {
    *error = "empty string";
    return needle;
  }
  if (enc == StringEncoding::Ascii) {
    needle.assign(text.begin(), text.end());
    return needle;
  }
  int wlen = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0);
  if (wlen <= 0) {
    *error = "MultiByteToWideChar failed";
    return needle;
  }
  std::vector<wchar_t> wide(static_cast<size_t>(wlen));
  MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), wide.data(), wlen);
  needle.resize(static_cast<size_t>(wlen) * 2);
  std::memcpy(needle.data(), wide.data(), needle.size());
  return needle;
}

bool matchAt(const std::uint8_t* hay, const std::uint8_t* needle, std::size_t nlen,
             StringEncoding enc, bool caseInsensitive) {
  if (!caseInsensitive) {
    return std::memcmp(hay, needle, nlen) == 0;
  }
  if (enc == StringEncoding::Ascii) {
    for (std::size_t i = 0; i < nlen; ++i) {
      const unsigned char a = hay[i];
      const unsigned char b = needle[i];
      if (std::tolower(a) != std::tolower(b)) return false;
    }
    return true;
  }
  // UTF-16LE：按 wchar 比较
  if (nlen % 2 != 0) return false;
  const auto* ha = reinterpret_cast<const wchar_t*>(hay);
  const auto* ne = reinterpret_cast<const wchar_t*>(needle);
  const std::size_t nchars = nlen / 2;
  for (std::size_t i = 0; i < nchars; ++i) {
    if (towlower(ha[i]) != towlower(ne[i])) return false;
  }
  return true;
}

}  // namespace

void StringScanner::requestCancel() { cancel_.store(true); }

ExactDwordScanResult StringScanner::scan(const StringScanRequest& req) {
  cancel_.store(false);
  ExactDwordScanResult out;
  if (req.pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  std::string encErr;
  const auto needle = encodeNeedle(req.text, req.encoding, &encErr);
  if (needle.empty()) {
    out.error = encErr.empty() ? "empty needle" : encErr;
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
  const std::size_t nlen = needle.size();

  constexpr SIZE_T kChunk = 1024 * 1024;
  std::vector<std::uint8_t> buf(kChunk + nlen);

  for (auto* p = addr; p < maxAddr && !cancel_.load();) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, p, &mbi, sizeof(mbi)) == 0) break;
    auto* next = static_cast<std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
    const bool scanIt =
        mbi.State == MEM_COMMIT && regionReadable(mbi.Protect) && !(mbi.Protect & PAGE_GUARD) &&
        mbi.RegionSize >= nlen;
    if (scanIt) {
      auto* regionBase = static_cast<std::uint8_t*>(mbi.BaseAddress);
      SIZE_T offset = 0;
      std::vector<std::uint8_t> carry;
      while (offset < mbi.RegionSize && !cancel_.load()) {
        const SIZE_T toRead = (std::min)(kChunk, mbi.RegionSize - offset);
        SIZE_T got = 0;
        if (!ReadProcessMemory(h, regionBase + offset, buf.data(), toRead, &got) || got == 0) {
          break;
        }
        out.progress.bytesScanned += got;
        std::vector<std::uint8_t> window;
        window.reserve(carry.size() + got);
        window.insert(window.end(), carry.begin(), carry.end());
        window.insert(window.end(), buf.begin(), buf.begin() + static_cast<std::ptrdiff_t>(got));

        if (window.size() >= nlen) {
          const SIZE_T limit = window.size() - nlen + 1;
          const SIZE_T carrySize = carry.size();
          for (SIZE_T i = 0; i < limit; ++i) {
            if (matchAt(window.data() + i, needle.data(), nlen, req.encoding,
                        req.caseInsensitive)) {
              ScanHit hit;
              const std::int64_t rel =
                  static_cast<std::int64_t>(offset) - static_cast<std::int64_t>(carrySize) +
                  static_cast<std::int64_t>(i);
              if (rel >= 0) {
                hit.address = reinterpret_cast<std::uint64_t>(regionBase + rel);
                hit.value = needle[0];
                out.hits.push_back(hit);
                if (out.hits.size() >= req.maxHits) {
                  out.ok = true;
                  out.truncated = true;
                  out.progress.hitCount = out.hits.size();
                  CloseHandle(h);
                  return out;
                }
              }
            }
          }
          carry.assign(window.end() - static_cast<std::ptrdiff_t>(nlen - 1), window.end());
        } else {
          carry = std::move(window);
        }
        offset += got;
      }
      out.progress.bytesTotal += mbi.RegionSize;
    }
    if (next <= p) break;
    p = next;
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
