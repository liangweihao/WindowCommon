#include "novus_scan/ExactDwordScanner.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace novus_scan {
namespace {

/** D80 默认相对容差；D91 可用 10^(-digits) 覆盖（有意差异：非 CE 有效数字截断）。 */
constexpr double kFloatRoundRel = 1e-4;

double resolveFloatRel(bool floatRounded, int floatDigits) {
  if (!floatRounded) return 0.0;
  if (floatDigits >= 1 && floatDigits <= 12) return std::pow(10.0, -floatDigits);
  return kFloatRoundRel;
}

bool floatNearlyEqual(double a, double b, double rel) {
  if (rel <= 0.0) return a == b;
  const double diff = std::fabs(a - b);
  const double scale = (std::max)({std::fabs(a), std::fabs(b), 1.0});
  return diff <= scale * rel;
}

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

std::uint64_t readLe(const std::uint8_t* p, std::size_t widthBytes) {
  std::uint64_t v = 0;
  std::memcpy(&v, p, widthBytes);
  if (widthBytes <= 1) return v & 0xFFull;
  if (widthBytes == 2) return v & 0xFFFFull;
  if (widthBytes == 4) return v & 0xFFFFFFFFull;
  return v;
}

float bitsToFloat32(std::uint64_t bits) {
  float f = 0.f;
  const std::uint32_t u = static_cast<std::uint32_t>(bits & 0xFFFFFFFFu);
  std::memcpy(&f, &u, sizeof(f));
  return f;
}

double bitsToFloat64(std::uint64_t bits) {
  double d = 0.0;
  std::memcpy(&d, &bits, sizeof(d));
  return d;
}

double bitsToFloatNum(std::uint64_t bits, ScanWidth width) {
  return (width == ScanWidth::F64) ? bitsToFloat64(bits)
                                  : static_cast<double>(bitsToFloat32(bits));
}

bool valueInRange(std::uint64_t cur, std::uint64_t lo, std::uint64_t hi, ScanWidth width,
                  double floatRel) {
  if (isFloatWidth(width)) {
    const double c = bitsToFloatNum(cur, width);
    const double a = bitsToFloatNum(lo, width);
    const double b = bitsToFloatNum(hi, width);
    double loF = (a < b) ? a : b;
    double hiF = (a < b) ? b : a;
    if (floatRel > 0.0) {
      const double padLo = (std::max)(std::fabs(loF), 1.0) * floatRel;
      const double padHi = (std::max)(std::fabs(hiF), 1.0) * floatRel;
      loF -= padLo;
      hiF += padHi;
    }
    return c >= loF && c <= hiF;
  }
  const std::uint64_t mask = maskForWidth(width);
  const std::uint64_t c = cur & mask;
  std::uint64_t a = lo & mask;
  std::uint64_t b = hi & mask;
  if (a > b) {
    const std::uint64_t t = a;
    a = b;
    b = t;
  }
  return c >= a && c <= b;
}

bool valueEqual(std::uint64_t cur, std::uint64_t needle, ScanWidth width, double floatRel) {
  if (isFloatWidth(width)) {
    const double a = bitsToFloatNum(cur, width);
    const double b = bitsToFloatNum(needle, width);
    return floatRel > 0.0 ? floatNearlyEqual(a, b, floatRel) : (a == b);
  }
  const std::uint64_t mask = maskForWidth(width);
  return (cur & mask) == (needle & mask);
}

bool valueLess(std::uint64_t cur, std::uint64_t other, ScanWidth width, double floatRel) {
  if (isFloatWidth(width)) {
    const double a = bitsToFloatNum(cur, width);
    const double b = bitsToFloatNum(other, width);
    if (floatRel > 0.0 && floatNearlyEqual(a, b, floatRel)) return false;
    return a < b;
  }
  const std::uint64_t mask = maskForWidth(width);
  return (cur & mask) < (other & mask);
}

bool valueGreater(std::uint64_t cur, std::uint64_t other, ScanWidth width, double floatRel) {
  if (isFloatWidth(width)) {
    const double a = bitsToFloatNum(cur, width);
    const double b = bitsToFloatNum(other, width);
    if (floatRel > 0.0 && floatNearlyEqual(a, b, floatRel)) return false;
    return a > b;
  }
  const std::uint64_t mask = maskForWidth(width);
  return (cur & mask) > (other & mask);
}

bool validWidth(ScanWidth w) {
  switch (w) {
    case ScanWidth::U8:
    case ScanWidth::U16:
    case ScanWidth::U32:
    case ScanWidth::U64:
    case ScanWidth::F32:
    case ScanWidth::F64:
      return true;
    default:
      return false;
  }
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
  if (!validWidth(req.width)) {
    out.error = "invalid scan width";
    return out;
  }
  const std::size_t width = scanWidthBytes(req.width);
  const bool unknown = (req.firstMode == FirstMode::UnknownInitial);
  const bool between = (req.firstMode == FirstMode::Between);
  const bool bigger = (req.firstMode == FirstMode::BiggerThan);
  const bool smaller = (req.firstMode == FirstMode::SmallerThan);
  const std::uint64_t needle = req.value & maskForWidth(req.width);
  const std::uint64_t needleHi = req.valueHi & maskForWidth(req.width);
  const double floatRel =
      isFloatWidth(req.width) ? resolveFloatRel(req.floatRounded, req.floatDigits) : 0.0;
  // 未知初始：对齐宽步进，避免 byte 步进瞬间爆表；命中达 maxHits 则 truncated。
  const SIZE_T step = unknown ? static_cast<SIZE_T>(width) : 1;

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

  for (auto* p = addr; p < maxAddr;) {
    if (cancel_.load()) {
      out.error = "cancelled";
      close();
      return out;
    }
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, p, &mbi, sizeof(mbi)) == 0) break;
    if (mbi.State == MEM_COMMIT && regionReadable(mbi.Protect) && !(mbi.Protect & PAGE_GUARD)) {
      out.progress.bytesTotal += mbi.RegionSize;
    }
    p = static_cast<std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
  }

  constexpr SIZE_T kChunk = 1024 * 1024;
  std::vector<std::uint8_t> buf(kChunk + 8);

  for (auto* p = addr; p < maxAddr;) {
    if (cancel_.load()) {
      out.error = "cancelled";
      close();
      return out;
    }

    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, p, &mbi, sizeof(mbi)) == 0) break;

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
        if (!ReadProcessMemory(h, regionBase + offset, buf.data(), toRead, &got) || got < width) {
          break;
        }
        out.progress.bytesScanned += got;

        const SIZE_T limit = got - width + 1;
        for (SIZE_T i = 0; i < limit; i += step) {
          const std::uint64_t v = readLe(buf.data() + i, width);
          bool keep = false;
          if (unknown) {
            keep = true;
          } else if (between) {
            keep = valueInRange(v, needle, needleHi, req.width, floatRel);
          } else if (bigger) {
            keep = valueGreater(v, needle, req.width, floatRel);
          } else if (smaller) {
            keep = valueLess(v, needle, req.width, floatRel);
          } else {
            keep = valueEqual(v, needle, req.width, floatRel);
          }
          if (keep) {
            ScanHit hit;
            hit.address = reinterpret_cast<std::uint64_t>(regionBase + offset + i);
            hit.value = v;
            out.hits.push_back(hit);
            out.progress.hitCount = out.hits.size();
            if (out.hits.size() >= req.maxHits) {
              out.ok = true;
              out.truncated = true;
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

ExactDwordScanResult ExactDwordScanner::nextExact(std::uint32_t pid, std::uint32_t value,
                                                  const std::vector<std::uint64_t>& previousAddrs,
                                                  std::size_t maxHits) {
  std::vector<PrevHit> prev;
  prev.reserve(previousAddrs.size());
  for (std::uint64_t a : previousAddrs) {
    prev.emplace_back(a, static_cast<std::uint64_t>(value));
  }
  return nextFilter(pid, value, ScanWidth::U32, NextMode::Exact, prev, maxHits);
}

ExactDwordScanResult ExactDwordScanner::nextFilter(std::uint32_t pid, std::uint64_t exactValue,
                                                   ScanWidth width, NextMode mode,
                                                   const std::vector<PrevHit>& previous,
                                                   std::size_t maxHits, std::uint64_t valueHi,
                                                   bool floatRounded, int floatDigits) {
  cancel_.store(false);
  ExactDwordScanResult out;

  if (pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  if (previous.empty()) {
    out.error = "nextFilter: previous hits empty (refuse silent firstscan)";
    return out;
  }
  if (!validWidth(width)) {
    out.error = "invalid scan width";
    return out;
  }
  const std::size_t w = scanWidthBytes(width);
  const std::uint64_t needle = exactValue & maskForWidth(width);
  const std::uint64_t needleHi = valueHi & maskForWidth(width);
  const double floatRel =
      isFloatWidth(width) ? resolveFloatRel(floatRounded, floatDigits) : 0.0;
  // % 模式默认容差（可被位数窗覆盖）
  const double pctRel = (floatRel > 0.0) ? floatRel : kFloatRoundRel;

  HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
  if (!h) {
    out.error = "OpenProcess failed: " + winErrorMessage(GetLastError());
    return out;
  }

  out.progress.bytesTotal = previous.size() * w;
  for (const auto& ph : previous) {
    if (cancel_.load()) {
      out.error = "cancelled";
      CloseHandle(h);
      return out;
    }
    if (ph.first == 0) continue;

    std::uint8_t raw[8] = {};
    SIZE_T got = 0;
    if (!ReadProcessMemory(h, reinterpret_cast<LPCVOID>(ph.first), raw, w, &got) || got != w) {
      continue;
    }
    out.progress.bytesScanned += got;
    const std::uint64_t cur = readLe(raw, w);
    bool keep = false;
    const std::uint64_t last = ph.second & maskForWidth(width);
    switch (mode) {
      case NextMode::Exact:
        keep = valueEqual(cur, needle, width, floatRel);
        break;
      case NextMode::Changed:
        keep = !valueEqual(cur, last, width, floatRel);
        break;
      case NextMode::Unchanged:
        keep = valueEqual(cur, last, width, floatRel);
        break;
      case NextMode::Increased:
        keep = valueGreater(cur, last, width, floatRel);
        break;
      case NextMode::Decreased:
        keep = valueLess(cur, last, width, floatRel);
        break;
      case NextMode::Between:
        keep = valueInRange(cur, needle, needleHi, width, floatRel);
        break;
      case NextMode::BiggerThan:
        keep = valueGreater(cur, needle, width, floatRel);
        break;
      case NextMode::SmallerThan:
        keep = valueLess(cur, needle, width, floatRel);
        break;
      case NextMode::IncreasedBy:
        if (isFloatWidth(width)) {
          const double expect =
              bitsToFloatNum(last, width) + bitsToFloatNum(needle, width);
          const double c = bitsToFloatNum(cur, width);
          keep = floatRel > 0.0 ? floatNearlyEqual(c, expect, floatRel) : (c == expect);
        } else {
          keep = ((cur & maskForWidth(width)) ==
                  ((last + needle) & maskForWidth(width)));
        }
        break;
      case NextMode::DecreasedBy:
        if (isFloatWidth(width)) {
          const double expect =
              bitsToFloatNum(last, width) - bitsToFloatNum(needle, width);
          const double c = bitsToFloatNum(cur, width);
          keep = floatRel > 0.0 ? floatNearlyEqual(c, expect, floatRel) : (c == expect);
        } else {
          keep = ((cur & maskForWidth(width)) ==
                  ((last - needle) & maskForWidth(width)));
        }
        break;
      case NextMode::IncreasedByPercent:
      case NextMode::DecreasedByPercent: {
        // needle 恒为百分数字面的 float32 位（与扫宽无关）
        const double pct = static_cast<double>(bitsToFloat32(needle));
        const double lastN =
            isFloatWidth(width) ? bitsToFloatNum(last, width)
                                : static_cast<double>(last & maskForWidth(width));
        const double curN =
            isFloatWidth(width) ? bitsToFloatNum(cur, width)
                                : static_cast<double>(cur & maskForWidth(width));
        const double factor = (mode == NextMode::IncreasedByPercent)
                                  ? (1.0 + pct / 100.0)
                                  : (1.0 - pct / 100.0);
        const double expect = lastN * factor;
        // % 模式天生近似：叠位数窗或默认 1e-4
        keep = floatNearlyEqual(curN, expect, pctRel);
        break;
      }
    }
    if (keep) {
      ScanHit hit;
      hit.address = ph.first;
      hit.value = cur;
      out.hits.push_back(hit);
      out.progress.hitCount = out.hits.size();
      if (out.hits.size() >= maxHits) break;
    }
  }

  CloseHandle(h);
  out.ok = true;
  return out;
}

}  // namespace novus_scan
