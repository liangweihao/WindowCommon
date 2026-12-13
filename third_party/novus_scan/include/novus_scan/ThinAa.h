#pragma once

// D84 ★A / D86 ★A / D97 ★B：薄 Auto Assembler（【ForgeLab】F-10 复刻子集）。
// 支持：alloc/dealloc/label/org/fill/db|dw|dd|dq（db 可 "ascii"）/ nop|ret|int3
// 不做：真汇编码、{$}、模板、重汇编。

#include <cstdint>
#include <string>
#include <vector>

namespace novus_scan {

struct ThinAaRequest {
  std::uint32_t pid = 0;
  std::string script;  // UTF-8
};

struct ThinAaAlloc {
  std::string name;
  std::uint64_t address = 0;
  std::uint32_t size = 0;
};

struct ThinAaResult {
  bool ok = false;
  std::string error;
  std::string log;
  std::vector<ThinAaAlloc> allocs;
};

class ThinAaRunner {
public:
  ThinAaResult run(const ThinAaRequest& req);
};

}  // namespace novus_scan
