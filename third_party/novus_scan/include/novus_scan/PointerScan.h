#pragma once

// D66 ★D / D71 ★B：指针扫（ForgeLab pointerscan 复刻子集）。
// depth=1：找指向 [target-maxOffset, target] 的指针。
// depth=2：再找指向「一层指针所在址 ± maxOffsetOuter」的外层指针。
// 不做三层+、CUDA、偏移表文件。

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace novus_scan {

struct PointerHit {
  std::uint64_t pointerAddress = 0;  // 一层：最靠近目标的指针所在址
  std::uint64_t pointsTo = 0;
  std::int64_t offset = 0;           // target - pointsTo（≥0）
  // D71 depth=2
  int depth = 1;
  std::uint64_t outerAddress = 0;    // 外层指针所在址；depth1 时为 0
  std::uint64_t outerPointsTo = 0;
  std::int64_t outerOffset = 0;      // pointerAddress - outerPointsTo（≥0）
};

struct PointerScanRequest {
  std::uint32_t pid = 0;
  std::uint64_t target = 0;
  std::uint32_t maxOffset = 0x1000;       // 一层相对 target
  std::uint32_t maxOffsetOuter = 0x1000;  // 二层相对一层址
  int depth = 1;                          // 1 or 2
  bool pointer64 = true;
  std::size_t maxHits = 4096;
  std::size_t maxLevel1ForDepth2 = 128;  // 二层前截断一层候选，防组合爆炸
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
