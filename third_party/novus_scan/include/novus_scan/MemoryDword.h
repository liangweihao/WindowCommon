#pragma once

// D52 / 75A∪75B: dword write + freeze loop (FL SetValue / ApplyFreeze semantics).
// Opens its own process handle from pid (H1 + VM_WRITE). No Qt.

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace novus_scan {

struct WriteDwordResult {
  bool ok = false;
  std::string error;
};

/** One-shot WriteProcessMemory of a 4-byte little-endian dword. */
WriteDwordResult writeDword(std::uint32_t pid, std::uint64_t address, std::uint32_t value);

struct FreezeEntry {
  std::uint64_t address = 0;
  std::uint32_t value = 0;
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
