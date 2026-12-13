// D48 + D52: plant dword → scan self → write → freeze rewrite → expect value held.
// No ScanMode / NovusLab UI wiring.

#include "novus_scan/ExactDwordScanner.h"
#include "novus_scan/MemoryDword.h"

#include <cstdint>
#include <cstdio>
#include <thread>
#include <chrono>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int main() {
  volatile std::uint32_t planted = 0xA11CE001u;
  const auto plantedAddr = reinterpret_cast<std::uint64_t>(const_cast<std::uint32_t*>(&planted));
  const std::uint32_t pid = GetCurrentProcessId();

  novus_scan::ExactDwordScanner scanner;
  novus_scan::ExactDwordScanRequest req;
  req.pid = pid;
  req.value = 0xA11CE001u;
  req.maxHits = 256;

  const auto result = scanner.scan(req);
  if (!result.ok) {
    std::printf("nl_scan_smoke FAIL scan: %s\n", result.error.c_str());
    return 2;
  }

  bool found = false;
  for (const auto& h : result.hits) {
    if (h.address == plantedAddr) {
      found = true;
      break;
    }
  }
  if (!found) {
    std::printf("nl_scan_smoke FAIL: planted address not in hits\n");
    return 3;
  }

  // D51: nextExact — keep planted, then change value and expect drop.
  {
    std::vector<std::uint64_t> prev;
    prev.reserve(result.hits.size());
    for (const auto& h : result.hits) prev.push_back(h.address);

    novus_scan::ExactDwordScanner nextScanner;
    const auto nextKeep = nextScanner.nextExact(pid, 0xA11CE001u, prev);
    if (!nextKeep.ok) {
      std::printf("nl_scan_smoke FAIL nextExact keep: %s\n", nextKeep.error.c_str());
      return 7;
    }
    bool still = false;
    for (const auto& h : nextKeep.hits) {
      if (h.address == plantedAddr) {
        still = true;
        break;
      }
    }
    if (!still) {
      std::printf("nl_scan_smoke FAIL nextExact keep: planted dropped\n");
      return 8;
    }

    planted = 0xDEADBEEFu;
    const auto nextDrop = nextScanner.nextExact(pid, 0xA11CE001u, prev);
    if (!nextDrop.ok) {
      std::printf("nl_scan_smoke FAIL nextExact drop: %s\n", nextDrop.error.c_str());
      return 9;
    }
    for (const auto& h : nextDrop.hits) {
      if (h.address == plantedAddr) {
        std::printf("nl_scan_smoke FAIL nextExact drop: planted still present\n");
        return 10;
      }
    }

    const auto nextEmpty = nextScanner.nextExact(pid, 0xA11CE001u, {});
    if (nextEmpty.ok || nextEmpty.error.find("empty") == std::string::npos) {
      std::printf("nl_scan_smoke FAIL nextExact empty-guard: ok=%d err=%s\n",
                  nextEmpty.ok ? 1 : 0, nextEmpty.error.c_str());
      return 11;
    }

    planted = 0xA11CE001u;  // restore for write/freeze section
  }

  const auto wr = novus_scan::writeDword(pid, plantedAddr, 0xBEEF42u);
  if (!wr.ok) {
    std::printf("nl_scan_smoke FAIL write: %s\n", wr.error.c_str());
    return 4;
  }
  if (planted != 0xBEEF42u) {
    std::printf("nl_scan_smoke FAIL: write did not stick (got 0x%X)\n", planted);
    return 5;
  }

  novus_scan::DwordFreezeService freeze;
  novus_scan::FreezeEntry fe;
  fe.address = plantedAddr;
  fe.value = 0xF100Du;
  freeze.replaceEntries(pid, {fe});

  planted = 0x11111111u;  // simulate external overwrite
  std::this_thread::sleep_for(std::chrono::milliseconds(250));
  freeze.stop();

  if (planted != 0xF100Du) {
    std::printf("nl_scan_smoke FAIL freeze: expected 0xF100D got 0x%X\n", planted);
    return 6;
  }

  std::printf("nl_scan_smoke OK (scan+nextExact+write+freeze) planted=0x%llX\n",
              static_cast<unsigned long long>(plantedAddr));
  return 0;
}
