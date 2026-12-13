#pragma once

// D73 ★A：字符串精确扫（ForgeLab vtString / vtUnicodeString 复刻子集）。
// D76 ★A：可选大小写不敏感（无通配）。

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

#include "novus_scan/ExactDwordScanner.h"

namespace novus_scan {

enum class StringEncoding : std::uint8_t { Ascii = 0, Utf16Le = 1 };

struct StringScanRequest {
  std::uint32_t pid = 0;
  std::string text;  // UTF-8 from UI；Ascii 按字节、Utf16 按码元
  StringEncoding encoding = StringEncoding::Ascii;
  bool caseInsensitive = false;  // D76
  std::size_t maxHits = 4096;
};

class StringScanner {
public:
  ExactDwordScanResult scan(const StringScanRequest& req);
  void requestCancel();
  bool cancelRequested() const { return cancel_.load(); }

private:
  std::atomic<bool> cancel_{false};
};

}  // namespace novus_scan
