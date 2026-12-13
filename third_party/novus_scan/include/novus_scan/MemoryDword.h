#pragma once

// D52 / D69: typed write + freeze (FL SetValue / ApplyFreeze semantics).
// Opens its own process handle from pid (H1 + VM_WRITE). No Qt.
// D69 ★A: size 1/2/4/8（复刻子集；非完整 addresslist 类型族）.

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace novus_scan {

struct WriteValueResult {
  bool ok = false;
  std::string error;
};

/** @deprecated alias — prefer WriteValueResult */
using WriteDwordResult = WriteValueResult;

/**
 * Write little-endian value of sizeBytes (1/2/4/8) at address.
 * value is truncated to sizeBytes.
 */
WriteValueResult writeValue(std::uint32_t pid, std::uint64_t address, std::uint64_t value,
                            std::uint8_t sizeBytes);

/** One-shot WriteProcessMemory of a 4-byte little-endian dword. */
inline WriteDwordResult writeDword(std::uint32_t pid, std::uint64_t address, std::uint32_t value) {
  return writeValue(pid, address, value, 4);
}

struct FreezeEntry {
  std::uint64_t address = 0;
  std::uint64_t value = 0;
  std::uint8_t sizeBytes = 4;  // 1/2/4/8
};

/**
 * Non-UI freeze loop: periodically rewrite frozen entries (ApplyFreeze-like).
 * replaceEntries starts/keeps the worker; empty list or clear/stop ends it.
 */
class DwordFreezeService {
public:
  DwordFreezeService();
  ~DwordFreezeService();

  DwordFreezeService(const DwordFreezeService&) = delete;
  DwordFreezeService& operator=(const DwordFreezeService&) = delete;

  void replaceEntries(std::uint32_t pid, std::vector<FreezeEntry> entries);
  void clear();
  void stop();
  bool running() const { return running_.load(); }

private:
  void ensureThread();
  void threadMain();

  mutable std::mutex mu_;
  std::uint32_t pid_ = 0;
  std::vector<FreezeEntry> entries_;
  std::atomic<bool> running_{false};
  std::atomic<bool> stop_{false};
  std::thread thread_;
};

}  // namespace novus_scan
