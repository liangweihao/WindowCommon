#include "novus_scan/ExactDwordScanner.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstring>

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
  // Trim trailing CR/LF.
  std::string s(buf);
  while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) {
    s.pop_back();
  }
  return s;
}

}  // namespace

void ExactDwordScanner::requestCancel() { cancel_.store(true); }

ExactDwordScanResult ExactDwordScanner::scan(const ExactDwordScanRequest& req) {
  cancel_.store(false);
  ExactDwordScanResult out;

  if (req.pid == 0) {
    out.error = "pid is 0";
    return out;
  }

  HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, req.pid);
  if (!h) {
    out.error = "OpenProcess failed: " + winErrorMessage(GetLastError());
    return out;
  }

  const auto close = [&]() {
    if (h) {
      CloseHandle(h);
      h = nullptr;
    }
  };

  SYSTEM_INFO si{};
  GetSystemInfo(&si);
  auto* addr = reinterpret_cast<std::uint8_t*>(si.lpMinimumApplicationAddress);
  auto* const maxAddr = reinterpret_cast<std::uint8_t*>(si.lpMaximumApplicationAddress);

  // First pass: estimate readable size (optional progress total).
  for (auto* p = addr; p < maxAddr;) {
    if (cancel_.load()) {
      out.error = "cancelled";
      close();
      return out;
    }
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, p, &mbi, sizeof(mbi)) == 0) {
      break;
    }
    if (mbi.State == MEM_COMMIT && regionReadable(mbi.Protect) && !(mbi.Protect & PAGE_GUARD)) {
      out.progress.bytesTotal += mbi.RegionSize;
    }
    p = static_cast<std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
  }

  const std::uint32_t needle = req.value;
  constexpr SIZE_T kChunk = 1024 * 1024;
  std::vector<std::uint8_t> buf(kChunk + sizeof(std::uint32_t));

  for (auto* p = addr; p < maxAddr;) {
    if (cancel_.load()) {
      out.error = "cancelled";
      close();
      return out;
    }

    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, p, &mbi, sizeof(mbi)) == 0) {
      break;
    }

    auto* next = static_cast<std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
    const bool scanIt =
        mbi.State == MEM_COMMIT && regionReadable(mbi.Protect) && !(mbi.Protect & PAGE_GUARD);

    if (scanIt) {
      auto* regionBase = static_cast<std::uint8_t*>(mbi.BaseAddress);
      SIZE_T offset = 0;
      while (offset < mbi.RegionSize) {
        if (cancel_.load()) {
          out.error = "cancelled";
          close();
          return out;
        }
        const SIZE_T toRead = (std::min)(kChunk, mbi.RegionSize - offset);
        SIZE_T got = 0;
        if (!ReadProcessMemory(h, regionBase + offset, buf.data(), toRead, &got) || got < sizeof(std::uint32_t)) {
          break;
        }
        out.progress.bytesScanned += got;

        const SIZE_T limit = got - sizeof(std::uint32_t) + 1;
        for (SIZE_T i = 0; i < limit; i += 1) {
          std::uint32_t v = 0;
          std::memcpy(&v, buf.data() + i, sizeof(v));
          if (v == needle) {
            ScanHit hit;
            hit.address = reinterpret_cast<std::uint64_t>(regionBase + offset + i);
            out.hits.push_back(hit);
            out.progress.hitCount = out.hits.size();
            if (out.hits.size() >= req.maxHits) {
              out.ok = true;
              close();
              return out;
            }
          }
        }
        offset += got;
      }
    }

    p = next;
  }

  out.ok = true;
  close();
  return out;
}

}  // namespace novus_scan
