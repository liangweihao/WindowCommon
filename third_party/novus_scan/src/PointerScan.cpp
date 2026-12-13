#include "novus_scan/PointerScan.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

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

struct RangeHit {
  std::uint64_t addr = 0;
  std::uint64_t pointsTo = 0;
  std::int64_t offset = 0;
};

bool scanPointersToRange(HANDLE h, std::uint64_t lo, std::uint64_t hi, bool pointer64,
                         std::size_t maxHits, std::atomic<bool>* cancel,
                         std::vector<RangeHit>* out) {
  const std::size_t ptrSize = pointer64 ? 8u : 4u;
  SYSTEM_INFO si{};
  GetSystemInfo(&si);
  auto* addr = reinterpret_cast<std::uint8_t*>(si.lpMinimumApplicationAddress);
  auto* const maxAddr = reinterpret_cast<std::uint8_t*>(si.lpMaximumApplicationAddress);

  constexpr SIZE_T kChunk = 1024 * 1024;
  std::vector<std::uint8_t> buf(kChunk + 8);

  for (auto* p = addr; p < maxAddr;) {
    if (cancel && cancel->load()) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, p, &mbi, sizeof(mbi)) == 0) break;
    auto* next = static_cast<std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
    const bool scanIt =
        mbi.State == MEM_COMMIT && regionReadable(mbi.Protect) && !(mbi.Protect & PAGE_GUARD);
    if (scanIt) {
      auto* regionBase = static_cast<std::uint8_t*>(mbi.BaseAddress);
      SIZE_T offset = 0;
      while (offset < mbi.RegionSize) {
        if (cancel && cancel->load()) return false;
        const SIZE_T toRead = (std::min)(kChunk, mbi.RegionSize - offset);
        SIZE_T got = 0;
        if (!ReadProcessMemory(h, regionBase + offset, buf.data(), toRead, &got) || got < ptrSize) {
          break;
        }
        const SIZE_T limit = got - ptrSize + 1;
        for (SIZE_T i = 0; i < limit; i += ptrSize) {
          std::uint64_t v = 0;
          std::memcpy(&v, buf.data() + i, ptrSize);
          if (pointer64) {
            if (v < 0x10000ull) continue;
          } else {
            if (v < 0x10000u) continue;
            v &= 0xFFFFFFFFull;
          }
          if (v >= lo && v <= hi) {
            RangeHit hit;
            hit.addr = reinterpret_cast<std::uint64_t>(regionBase + offset + i);
            hit.pointsTo = v;
            hit.offset = static_cast<std::int64_t>(hi - v);
            out->push_back(hit);
            if (out->size() >= maxHits) return true;
          }
        }
        offset += got;
      }
    }
    p = next;
  }
  return true;
}

}  // namespace

void PointerScanner::requestCancel() { cancel_.store(true); }

PointerScanResult PointerScanner::scan(const PointerScanRequest& req) {
  cancel_.store(false);
  PointerScanResult out;

  if (req.pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  if (req.target == 0) {
    out.error = "target is 0";
    return out;
  }
  int depth = req.depth;
  if (depth < 1) depth = 1;
  if (depth > 4) depth = 4;

  HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, req.pid);
  if (!h) {
    out.error = "OpenProcess failed: " + winErrorMessage(GetLastError());
    return out;
  }

  const std::uint64_t lo1 =
      (req.target > req.maxOffset) ? (req.target - req.maxOffset) : 0;
  const std::uint64_t hi1 = req.target;

  std::vector<RangeHit> level1;
  const std::size_t l1Cap = (depth >= 2)
                                ? (std::min)(req.maxLevel1ForDepth2, req.maxHits)
                                : req.maxHits;
  if (!scanPointersToRange(h, lo1, hi1, req.pointer64, l1Cap, &cancel_, &level1)) {
    out.error = "cancelled";
    CloseHandle(h);
    return out;
  }
  for (auto& h1 : level1) {
    h1.offset = static_cast<std::int64_t>(req.target - h1.pointsTo);
  }

  if (depth == 1) {
    for (const auto& h1 : level1) {
      PointerHit hit;
      hit.pointerAddress = h1.addr;
      hit.pointsTo = h1.pointsTo;
      hit.offset = h1.offset;
      hit.depth = 1;
      out.hits.push_back(hit);
    }
    CloseHandle(h);
    out.ok = true;
    return out;
  }

  // depth≥2：收集二层
  struct L2 {
    RangeHit inner;  // level1
    RangeHit mid;    // points to level1.addr
  };
  std::vector<L2> level2pairs;
  for (const auto& h1 : level1) {
    if (cancel_.load()) {
      out.error = "cancelled";
      CloseHandle(h);
      return out;
    }
    if (h1.addr == 0) continue;
    const std::uint64_t lo2 =
        (h1.addr > req.maxOffsetOuter) ? (h1.addr - req.maxOffsetOuter) : 0;
    const std::uint64_t hi2 = h1.addr;
    std::vector<RangeHit> level2;
    const std::size_t cap2 = (depth >= 3) ? req.maxLevel2ForDepth3 : req.maxHits;
    if (!scanPointersToRange(h, lo2, hi2, req.pointer64, cap2, &cancel_, &level2)) {
      out.error = "cancelled";
      CloseHandle(h);
      return out;
    }
    for (auto& h2 : level2) {
      h2.offset = static_cast<std::int64_t>(h1.addr - h2.pointsTo);
      if (depth == 2) {
        PointerHit hit;
        hit.pointerAddress = h1.addr;
        hit.pointsTo = h1.pointsTo;
        hit.offset = h1.offset;
        hit.depth = 2;
        hit.outerAddress = h2.addr;
        hit.outerPointsTo = h2.pointsTo;
        hit.outerOffset = h2.offset;
        out.hits.push_back(hit);
        if (out.hits.size() >= req.maxHits) {
          CloseHandle(h);
          out.ok = true;
          return out;
        }
      } else {
        L2 p;
        p.inner = h1;
        p.mid = h2;
        level2pairs.push_back(p);
        if (level2pairs.size() >= req.maxLevel2ForDepth3) break;
      }
    }
    if (depth >= 3 && level2pairs.size() >= req.maxLevel2ForDepth3) break;
  }

  if (depth == 2) {
    CloseHandle(h);
    out.ok = true;
    return out;
  }

  // depth≥3：对每个二层址再扫
  struct L3 {
    RangeHit inner;
    RangeHit mid;
    RangeHit outer2;
  };
  std::vector<L3> level3pairs;
  for (const auto& p : level2pairs) {
    if (cancel_.load()) {
      out.error = "cancelled";
      CloseHandle(h);
      return out;
    }
    if (p.mid.addr == 0) continue;
    const std::uint64_t lo3 =
        (p.mid.addr > req.maxOffsetOuter2) ? (p.mid.addr - req.maxOffsetOuter2) : 0;
    const std::uint64_t hi3 = p.mid.addr;
    std::vector<RangeHit> level3;
    const std::size_t cap3 = (depth >= 4) ? req.maxLevel3ForDepth4 : req.maxHits;
    const std::size_t remain =
        (out.hits.size() >= req.maxHits) ? 0 : (req.maxHits - out.hits.size());
    if (depth == 3 && remain == 0) break;
    const std::size_t want = (depth >= 4) ? cap3 : remain;
    if (want == 0) break;
    if (!scanPointersToRange(h, lo3, hi3, req.pointer64, want, &cancel_, &level3)) {
      out.error = "cancelled";
      CloseHandle(h);
      return out;
    }
    for (auto& h3 : level3) {
      h3.offset = static_cast<std::int64_t>(p.mid.addr - h3.pointsTo);
      if (depth == 3) {
        PointerHit hit;
        hit.pointerAddress = p.inner.addr;
        hit.pointsTo = p.inner.pointsTo;
        hit.offset = p.inner.offset;
        hit.depth = 3;
        hit.outerAddress = p.mid.addr;
        hit.outerPointsTo = p.mid.pointsTo;
        hit.outerOffset = p.mid.offset;
        hit.outer2Address = h3.addr;
        hit.outer2PointsTo = h3.pointsTo;
        hit.outer2Offset = h3.offset;
        out.hits.push_back(hit);
        if (out.hits.size() >= req.maxHits) {
          CloseHandle(h);
          out.ok = true;
          return out;
        }
      } else {
        L3 q;
        q.inner = p.inner;
        q.mid = p.mid;
        q.outer2 = h3;
        level3pairs.push_back(q);
        if (level3pairs.size() >= req.maxLevel3ForDepth4) break;
      }
    }
    if (depth >= 4 && level3pairs.size() >= req.maxLevel3ForDepth4) break;
  }

  if (depth == 3) {
    CloseHandle(h);
    out.ok = true;
    return out;
  }

  // depth=4：再扫更外层
  for (const auto& q : level3pairs) {
    if (cancel_.load()) {
      out.error = "cancelled";
      CloseHandle(h);
      return out;
    }
    if (q.outer2.addr == 0) continue;
    const std::uint64_t lo4 =
        (q.outer2.addr > req.maxOffsetOuter3) ? (q.outer2.addr - req.maxOffsetOuter3) : 0;
    const std::uint64_t hi4 = q.outer2.addr;
    std::vector<RangeHit> level4;
    const std::size_t remain =
        (out.hits.size() >= req.maxHits) ? 0 : (req.maxHits - out.hits.size());
    if (remain == 0) break;
    if (!scanPointersToRange(h, lo4, hi4, req.pointer64, remain, &cancel_, &level4)) {
      out.error = "cancelled";
      CloseHandle(h);
      return out;
    }
    for (auto& h4 : level4) {
      h4.offset = static_cast<std::int64_t>(q.outer2.addr - h4.pointsTo);
      PointerHit hit;
      hit.pointerAddress = q.inner.addr;
      hit.pointsTo = q.inner.pointsTo;
      hit.offset = q.inner.offset;
      hit.depth = 4;
      hit.outerAddress = q.mid.addr;
      hit.outerPointsTo = q.mid.pointsTo;
      hit.outerOffset = q.mid.offset;
      hit.outer2Address = q.outer2.addr;
      hit.outer2PointsTo = q.outer2.pointsTo;
      hit.outer2Offset = q.outer2.offset;
      hit.outer3Address = h4.addr;
      hit.outer3PointsTo = h4.pointsTo;
      hit.outer3Offset = h4.offset;
      out.hits.push_back(hit);
      if (out.hits.size() >= req.maxHits) {
        CloseHandle(h);
        out.ok = true;
        return out;
      }
    }
  }

  CloseHandle(h);
  out.ok = true;
  return out;
}

}  // namespace novus_scan
