// D48: plant a known dword in this process, scan self, expect a hit.
// No ScanMode / NovusLab UI wiring.

#include "novus_scan/ExactDwordScanner.h"

#include <cstdint>
#include <cstdio>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int main() {
  // Unique marker unlikely to appear densely elsewhere in a tiny smoke binary.
  volatile std::uint32_t planted = 0xA11CE001u;
  const auto plantedAddr = reinterpret_cast<std::uint64_t>(&planted);

  novus_scan::ExactDwordScanner scanner;
  novus_scan::ExactDwordScanRequest req;
  req.pid = GetCurrentProcessId();
  req.value = 0xA11CE001u;
  req.maxHits = 256;

  const auto result = scanner.scan(req);
  if (!result.ok) {
    std::printf("nl_scan_smoke FAIL: %s\n", result.error.c_str());
    return 2;
  }

  bool found = false;
  for (const auto& h : result.hits) {
    if (h.address == plantedAddr) {
      found = true;
      break;
    }
  }

  std::printf("nl_scan_smoke: hits=%zu planted=0x%llX found=%d scanned=%llu/%llu\n",
              result.hits.size(), static_cast<unsigned long long>(plantedAddr), found ? 1 : 0,
              static_cast<unsigned long long>(result.progress.bytesScanned),
              static_cast<unsigned long long>(result.progress.bytesTotal));

  if (!found) {
    std::printf("nl_scan_smoke FAIL: planted address not in hits\n");
    return 3;
  }

  std::printf("nl_scan_smoke OK\n");
  return 0;
}
