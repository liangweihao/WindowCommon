#pragma once

// D66 ★D / D71 ★B / D79 ★A / D85 ★A：指针扫（ForgeLab pointerscan 复刻子集）。
// depth=1..4；不做 5+、CUDA、偏移表文件。

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace novus_scan {

struct PointerHit {
  std::uint64_t pointerAddress = 0;  // 一层：最靠近目标
  std::uint64_t pointsTo = 0;
  std::int64_t offset = 0;
  int depth = 1;
  // depth≥2
  std::uint64_t outerAddress = 0;
  std::uint64_t outerPointsTo = 0;
  std::int64_t outerOffset = 0;
  // depth≥3
  std::uint64_t outer2Address = 0;
  std::uint64_t outer2PointsTo = 0;
  std::int64_t outer2Offset = 0;
  // depth≥4
  std::uint64_t outer3Address = 0;
  std::uint64_t outer3PointsTo = 0;
  std::int64_t outer3Offset = 0;
};

struct PointerScanRequest {
  std::uint32_t pid = 0;
  std::uint64_t target = 0;
  std::uint32_t maxOffset = 0x1000;
  std::uint32_t maxOffsetOuter = 0x1000;
  std::uint32_t maxOffsetOuter2 = 0x1000;
  std::uint32_t maxOffsetOuter3 = 0x1000;  // D85
  int depth = 1;                            // 1..4
  bool pointer64 = true;
  std::size_t maxHits = 4096;
  std::size_t maxLevel1ForDepth2 = 128;
  std::size_t maxLevel2ForDepth3 = 64;
  std::size_t maxLevel3ForDepth4 = 32;  // D85
};

struct PointerScanResult {
  bool ok = false;
  std::string error;
  std::vector<PointerHit> hits;
};

class PointerScanner {
public:
  PointerScanResult scan(const PointerScanRequest& req);
  void requestCancel();
  bool cancelRequested() const { return cancel_.load(); }

private:
  std::atomic<bool> cancel_{false};
};

}  // namespace novus_scan
