#pragma once

// Process tree helpers for multi-pid memory scan (ForgeLab ProcessAnchor-style Toolhelp).
// Qt-free. Used by NovusDbg Memory Search + LessonSnap MCP.

#include <cstdint>
#include <string>
#include <vector>

namespace novus_scan {

struct ProcInfo {
  std::uint32_t pid = 0;
  std::uint32_t ppid = 0;
  std::string name;  // UTF-8 exe name
};

/** Snapshot all processes (pid!=0). */
std::vector<ProcInfo> listProcesses();

/**
 * Targets for a scan scope.
 * - includeRoot only → {root}
 * - with descendants → root + all children recursively (Toolhelp parent links)
 * Empty if root==0.
 */
std::vector<ProcInfo> scanTargets(std::uint32_t rootPid, bool includeDescendants);

/** Single pid lookup (name may be empty if not in snapshot). */
ProcInfo findProcess(std::uint32_t pid);

}  // namespace novus_scan
