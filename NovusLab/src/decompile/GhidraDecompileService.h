#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

/**
 * Live-memory Ghidra decompiler façade (Apache engine + Lab hooks).
 * Shape inspired by Fathom's Decompiler plugin; implementation is Lab-owned (not GPL copy).
 */
struct GhidraLiveHooks {
  /** Fill buf with process bytes; unread pages must leave zeros (Fathom loadFill). */
  std::function<void(uint64_t addr, uint8_t* buf, size_t size)> loadFill;
  /** Append inclusive [first,last] readonly committed ranges. */
  std::function<void(std::vector<std::pair<uint64_t, uint64_t>>* out)> collectReadonly;
  /** Address → C identifier (empty = unknown). */
  std::function<std::string(uint64_t addr)> nameAt;
  /** Optional: ASCII/UTF-16 string quote for annotation (empty = none). */
  std::function<std::string(uint64_t addr)> stringAt;
  int bits = 64;  // 32 or 64
};

class GhidraDecompileService {
 public:
  /** Spec dir must contain x86.ldefs + x86-64.sla (etc). Call once before decompile. */
  static bool ensureLibrary(const std::string& specDir, std::string* errorOut = nullptr);

  static bool isReady();

  /**
   * Decompile function at entry (already resolved to function start).
   * On success writes C text (Ghidra print-C) and optional function name.
   */
  static bool decompile(uint64_t entry, const GhidraLiveHooks& hooks, std::string* textOut,
                        std::string* nameOut, std::string* errorOut);
};
