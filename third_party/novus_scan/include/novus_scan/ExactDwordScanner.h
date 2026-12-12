#pragma once

// D48 / D46: C++ exact-value dword scan aligned to FL firstscan(soExactValue, vtDword).
// Opens its own process handle from pid (H1). No Qt / ScanMode wiring.

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace novus_scan {

struct ScanHit {
  std::uint64_t address = 0;
};

struct ScanProgress {
  std::uint64_t bytesTotal = 0;
  std::uint64_t bytesScanned = 0;
  std::size_t hitCount = 0;
};

struct ExactDwordScanRequest {
  std::uint32_t pid = 0;
  std::uint32_t value = 0;
  std::size_t maxHits = 4096;
};

struct ExactDwordScanResult {
  bool ok = false;
  std::string error;
  std::vector<ScanHit> hits;
  ScanProgress progress;
};

class ExactDwordScanner {
public:
  ExactDwordScanResult scan(const ExactDwordScanRequest& req);
  void requestCancel();
  bool cancelRequested() const { return cancel_.load(); }

private:
  std::atomic<bool> cancel_{false};
};

}  // namespace novus_scan
