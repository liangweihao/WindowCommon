#pragma once

// D69 ★B：薄 AOB（ForgeLab F-28 复刻子集）。
// 模式：空格分隔十六进制字节；`??` / `?` = 通配。不做模块范围/对齐 UI。

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

#include "novus_scan/ExactDwordScanner.h"  // ScanHit / ExactDwordScanResult reuse

namespace novus_scan {

struct AobScanRequest {
  std::uint32_t pid = 0;
  std::string pattern;  // e.g. "48 8B ?? C3"
  /** D89 ★A：非空则只扫该模块映像（基址+SizeOfImage）；空=全进程。 */
  std::string moduleName;
  std::size_t maxHits = 4096;
};

class AobScanner {
public:
  ExactDwordScanResult scan(const AobScanRequest& req);
  void requestCancel();
  bool cancelRequested() const { return cancel_.load(); }

private:
  std::atomic<bool> cancel_{false};
};

}  // namespace novus_scan
