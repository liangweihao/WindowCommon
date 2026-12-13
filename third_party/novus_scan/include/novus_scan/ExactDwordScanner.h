#pragma once

// D48/D51/D65/D70/D75: exact / unknown / between firstscan + NextScan filters (FL 子集).
// D65 ★A: width + Changed/Unchanged.
// D70 ★A/B: UnknownInitial firstscan; Increased/Decreased next.
// D75 ★A/B: ValueBetween (lo..hi); Float32 exact/between（有意差异：无 CE 舍入窗）.
// D76 ★B: BiggerThan / SmallerThan（相对录入值）.
// D78 ★A: Float64（Double）精确/区间/比较（有意差异：无 CE 舍入窗）.
// D79 ★B: IncreasedBy / DecreasedBy（cur == last ± delta）.
// D80 ★A: floatRounded — Float/Double 相对容差（≈1e-4），有意差异非 CE 位数窗.
// D81 ★B: IncreasedByPercent / DecreasedByPercent（exactValue=百分数字面 float 位）.
// Opens its own process handle from pid (H1). No Qt / ScanMode wiring.

#include <atomic>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace novus_scan {

enum class ScanWidth : std::uint8_t {
  U8 = 1,
  U16 = 2,
  U32 = 4,
  U64 = 8,
  F32 = 5,  // D75：IEEE754 float；物理宽 4
  F64 = 6   // D78：IEEE754 double；物理宽 8
};

enum class FirstMode : std::uint8_t {
  Exact = 0,
  UnknownInitial = 1,
  Between = 2,      // D75：value..valueHi
  BiggerThan = 3,   // D76：cur > value
  SmallerThan = 4   // D76：cur < value
};

enum class NextMode : std::uint8_t {
  Exact = 0,
  Changed = 1,
  Unchanged = 2,
  Increased = 3,    // D70：cur > last（无符号 / float 数值）
  Decreased = 4,    // D70：cur < last
  Between = 5,      // D75：lo..hi
  BiggerThan = 6,   // D76：cur > value
  SmallerThan = 7,  // D76：cur < value
  IncreasedBy = 8,         // D79：cur == last + delta（float 按数值）
  DecreasedBy = 9,         // D79：cur == last - delta
  IncreasedByPercent = 10, // D81：cur ≈ last * (1 + pct/100)；pct 为 float 位
  DecreasedByPercent = 11  // D81：cur ≈ last * (1 - pct/100)
};

struct ScanHit {
  std::uint64_t address = 0;
  std::uint64_t value = 0;  // raw bits（F32 亦为 float 位型）
};

struct ScanProgress {
  std::uint64_t bytesTotal = 0;
  std::uint64_t bytesScanned = 0;
  std::size_t hitCount = 0;
};

struct ExactDwordScanRequest {
  std::uint32_t pid = 0;
  std::uint64_t value = 0;    // Exact / Between lo
  std::uint64_t valueHi = 0;  // Between hi（含）
  ScanWidth width = ScanWidth::U32;
  FirstMode firstMode = FirstMode::Exact;
  bool floatRounded = false;  // D80：仅 F32/F64
  /** D91 ★A：1–12 → 相对容差 10^(-n)；0=沿用默认 1e-4（勾舍入时）。 */
  int floatDigits = 0;
  std::size_t maxHits = 4096;
};

struct ExactDwordScanResult {
  bool ok = false;
  std::string error;
  std::vector<ScanHit> hits;
  ScanProgress progress;
  bool truncated = false;  // hit maxHits while more可能存在
};

/** previous hit: address + last observed value */
using PrevHit = std::pair<std::uint64_t, std::uint64_t>;

class ExactDwordScanner {
public:
  ExactDwordScanResult scan(const ExactDwordScanRequest& req);

  /** D51 compat：dword nextExact。 */
  ExactDwordScanResult nextExact(std::uint32_t pid, std::uint32_t value,
                                 const std::vector<std::uint64_t>& previousAddrs,
                                 std::size_t maxHits = 4096);

  /**
   * NextScan 过滤。
   * Exact → == exactValue；
   * Between → lo..hi（exactValue..valueHi）；
   * Changed / Unchanged → vs lastValue；
   * Increased / Decreased → cur > / < lastValue。
   */
  ExactDwordScanResult nextFilter(std::uint32_t pid, std::uint64_t exactValue, ScanWidth width,
                                  NextMode mode, const std::vector<PrevHit>& previous,
                                  std::size_t maxHits = 4096, std::uint64_t valueHi = 0,
                                  bool floatRounded = false, int floatDigits = 0);

  void requestCancel();
  bool cancelRequested() const { return cancel_.load(); }

private:
  std::atomic<bool> cancel_{false};
};

inline std::size_t scanWidthBytes(ScanWidth w) {
  if (w == ScanWidth::F32) return 4u;
  if (w == ScanWidth::F64) return 8u;
  return static_cast<std::size_t>(w);
}

inline std::uint64_t maskForWidth(ScanWidth w) {
  switch (w) {
    case ScanWidth::U8:
      return 0xFFull;
    case ScanWidth::U16:
      return 0xFFFFull;
    case ScanWidth::U32:
    case ScanWidth::F32:
      return 0xFFFFFFFFull;
    case ScanWidth::U64:
    case ScanWidth::F64:
    default:
      return ~0ull;
  }
}

inline bool isFloatWidth(ScanWidth w) { return w == ScanWidth::F32 || w == ScanWidth::F64; }

}  // namespace novus_scan
