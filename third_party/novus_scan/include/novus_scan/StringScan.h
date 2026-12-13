#pragma once

// D73 ★A：字符串精确扫（ForgeLab vtString / vtUnicodeString 复刻子集）。
// D76 ★A：可选大小写不敏感（无通配）。
// D78 ★B：`*` / `?` 通配（`?`=单码元，`*`=任意序列；非正则）。
// D83 ★A：ECMAScript 正则（ASCII；与通配互斥）。
// D84 ★B：UTF-16LE 正则（可打印宽串 run）。

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

#include "novus_scan/ExactDwordScanner.h"

namespace novus_scan {

enum class StringEncoding : std::uint8_t { Ascii = 0, Utf16Le = 1 };

struct StringScanRequest {
  std::uint32_t pid = 0;
  std::string text;  // UTF-8 from UI；可含 * / ? 或正则
  StringEncoding encoding = StringEncoding::Ascii;
  bool caseInsensitive = false;  // D76
  bool wildcard = false;         // D78：显式或由 * / ? 自动启用
  bool regex = false;            // D83/D84：ECMAScript；优先于 wildcard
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
