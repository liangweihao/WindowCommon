#include "backend/DebugBackendClient.h"

#include "TitanEngine.h"
#include "nl_break_condition.h"
#include "zydis_wrapper.h"
#include <QVector>
#include <QHash>
#include <QSet>
#include <QStringList>

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QRegularExpression>
#include <QStandardPaths>

#include <Windows.h>
#include <DbgHelp.h>
#include <Psapi.h>
#include <TlHelp32.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <thread>
#include <vector>

#if defined(NOVUSLAB_HAS_GHIDRA_DECOMP)
#include "decompile/GhidraDecompileService.h"
#endif

namespace {
/** 32 / 64；IsWow64Process 失败为 0，调用方不得当成 64 位。 */
int processCodeBits(HANDLE process) {
  if (!process) return 0;
#if !defined(_WIN64)
  (void)process;
  return 32;
#else
  BOOL wow = FALSE;
  if (!IsWow64Process(process, &wow)) return 0;
  return wow ? 32 : 64;
#endif
}

bool debuggerSeesWow32(HANDLE process) {
#if defined(_WIN64)
  return processCodeBits(process) == 32;
#else
  (void)process;
  return false;
#endif
}

bool readWow64Full(HANDLE thread, WOW64_CONTEXT* ctx) {
  if (!thread || !ctx) return false;
  ctx->ContextFlags = WOW64_CONTEXT_FULL;
  if (Wow64GetThreadContext(thread, ctx)) return true;
  const DWORD prev = SuspendThread(thread);
  const BOOL ok = Wow64GetThreadContext(thread, ctx);
  if (prev != static_cast<DWORD>(-1)) ResumeThread(thread);
  return ok == TRUE;
}

int stopCodeBits() {
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return 0;
  return processCodeBits(pi->hProcess);
}

bool readStopWow64(quint32 viewTid, WOW64_CONTEXT* w) {
#if !defined(_WIN64)
  (void)viewTid;
  (void)w;
  return false;
#else
  if (!w || stopCodeBits() != 32) return false;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HANDLE th = nullptr;
  bool closeIt = false;
  if (viewTid != 0) {
    th = OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME, FALSE,
                    viewTid);
    closeIt = th != nullptr;
  }
  if (!th && pi) th = pi->hThread;
  const bool ok = th && readWow64Full(th, w);
  if (closeIt) CloseHandle(th);
  return ok;
#endif
}

bool takeWowGpr(quint32 viewTid, int slot, quint64* out) {
#if !defined(_WIN64)
  (void)viewTid;
  (void)slot;
  (void)out;
  return false;
#else
  const int bits = stopCodeBits();
  if (bits == 64) return false;
  if (!out) return true;
  if (bits != 32) {
    *out = 0;
    return true;
  }
  WOW64_CONTEXT w{};
  if (!readStopWow64(viewTid, &w)) {
    *out = 0;
    return true;
  }
  switch (slot) {
    case 0: *out = w.Eax; break;
    case 1: *out = w.Ebx; break;
    case 2: *out = w.Ecx; break;
    case 3: *out = w.Edx; break;
    case 4: *out = w.Esi; break;
    case 5: *out = w.Edi; break;
    case 6: *out = w.Ebp; break;
    default: *out = 0; break;
  }
  return true;
#endif
}
}  // namespace

// Exported by NvEngine; not re-exported in the trimmed public TitanEngine.h.
extern "C" {
__declspec(dllimport) bool ThreaderPauseProcess();
__declspec(dllimport) bool ThreaderResumeProcess();
}

namespace {
DebugBackendClient* g_dbgClient = nullptr;

QString fmtHex(quint64 v, int width = 0) {
  if (width > 0)
    return QStringLiteral("%1").arg(v, width, 16, QLatin1Char('0')).toUpper();
  return QString::number(v, 16).toUpper();
}
}

DebugBackendClient::DebugBackendClient(QObject* parent) : QObject(parent) {
  NlExprInit();  // D57 ★C：ExpressionParser / vars
}

DebugBackendClient::~DebugBackendClient() {
  if (debugging_.load()) {
    clearSoftPauseIfNeeded();
    requestGate(GateAction::Detach);
  }
  clearUserBreakpoints();
  if (g_dbgClient == this) {
    g_dbgClient = nullptr;
  }
}

namespace {
QString drLabel(quint32 drIndex) {
  switch (drIndex) {
    case UE_DR0:
      return QStringLiteral("DR0");
    case UE_DR1:
      return QStringLiteral("DR1");
    case UE_DR2:
      return QStringLiteral("DR2");
    case UE_DR3:
      return QStringLiteral("DR3");
    default:
      return QStringLiteral("DR?");
  }
}

QString memTag(DebugBackendClient::MemKind kind) {
  switch (kind) {
    case DebugBackendClient::MemKind::Read:
      return QStringLiteral("Mem-R");
    case DebugBackendClient::MemKind::Execute:
      return QStringLiteral("Mem-X");
    case DebugBackendClient::MemKind::Write:
    default:
      return QStringLiteral("Mem-W");
  }
}

TitanMemoryBreakpointType memUeType(DebugBackendClient::MemKind kind) {
  switch (kind) {
    case DebugBackendClient::MemKind::Read:
      return UE_MEMORY_READ;
    case DebugBackendClient::MemKind::Execute:
      return UE_MEMORY_EXECUTE;
    case DebugBackendClient::MemKind::Write:
    default:
      return UE_MEMORY_WRITE;
  }
}

bool mapHwWriteSize(quint32 sizeBytes, TitanHardwareBreakpointSize* out) {
  if (!out) return false;
  switch (sizeBytes) {
    case 1:
      *out = UE_HARDWARE_SIZE_1;
      return true;
    case 2:
      *out = UE_HARDWARE_SIZE_2;
      return true;
    case 4:
      *out = UE_HARDWARE_SIZE_4;
      return true;
    case 8:
      *out = UE_HARDWARE_SIZE_8;
      return true;
    default:
      return false;
  }
}
}  // namespace

QStringList DebugBackendClient::userBreakpointRows() const {
  struct RowDraft {
    QString base;
    QString condition;
  };
  QVector<RowDraft> drafts;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    drafts.reserve(static_cast<int>(userBps_.size() + userHwBps_.size() + userMemBps_.size()));
    auto appendHits = [](QString* row, quint32 hits) {
      if (!row) return;
      if (hits > 0) *row += QStringLiteral(" hits=%1").arg(hits);
    };
    for (const UserBp& bp : userBps_) {
      QString row = bp.logOnly ? QStringLiteral("Log · 0x%1 [日志]").arg(fmtHex(bp.addr))
                               : QStringLiteral("Soft · 0x%1").arg(fmtHex(bp.addr));
      if (bp.logOnly && !bp.logMessage.isEmpty()) {
        QString preview = bp.logMessage.left(24);
        if (bp.logMessage.size() > 24) preview += QStringLiteral("…");
        row += QStringLiteral(" 「%1」").arg(preview);
      }
      if (!bp.enabled) row += QStringLiteral(" [禁用]");
      appendHits(&row, bp.hitCount);
      drafts.push_back({row, bp.condition});
    }
    for (const UserHwBp& bp : userHwBps_) {
      QString row;
      if (bp.kind == HwKind::Write) {
        row = QStringLiteral("HW-W · %1 · 0x%2 · sz=%3")
                  .arg(drLabel(bp.drIndex))
                  .arg(fmtHex(bp.addr))
                  .arg(bp.sizeBytes);
      } else if (bp.kind == HwKind::Access) {
        row = QStringLiteral("HW-RW · %1 · 0x%2 · sz=%3")
                  .arg(drLabel(bp.drIndex))
                  .arg(fmtHex(bp.addr))
                  .arg(bp.sizeBytes);
      } else {
        row = QStringLiteral("HW · %1 · 0x%2").arg(drLabel(bp.drIndex)).arg(fmtHex(bp.addr));
      }
      if (!bp.enabled) row += QStringLiteral(" [禁用]");
      appendHits(&row, bp.hitCount);
      drafts.push_back({row, bp.condition});
    }
    for (const UserMemBp& bp : userMemBps_) {
      QString row = QStringLiteral("%1 · 0x%2 · len=%3")
                        .arg(memTag(bp.kind))
                        .arg(fmtHex(bp.base))
                        .arg(bp.size);
      if (!bp.enabled) row += QStringLiteral(" [禁用]");
      appendHits(&row, bp.hitCount);
      drafts.push_back({row, bp.condition});
    }
  }
  // R-681～686：锁外校验条件，避免与求值路径死锁
  QStringList rows;
  rows.reserve(drafts.size());
  for (const RowDraft& d : drafts) {
    QString row = d.base;
    if (!d.condition.isEmpty()) {
      const int ev = evalConditionExpr(d.condition);
      if (ev < 0)
        row += QStringLiteral(" [条件错]");
      else
        row += QStringLiteral(" [条件]");
      row += QStringLiteral("  ·  %1").arg(d.condition);
    }
    rows << row;
  }
  return rows;
}

bool DebugBackendClient::hasUserBreakpoint(quint64 addr) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  return std::any_of(userBps_.begin(), userBps_.end(),
                     [addr](const UserBp& bp) { return bp.addr == addr; });
}

bool DebugBackendClient::hasUserHardwareBreakpoint(quint64 addr) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  return std::any_of(userHwBps_.begin(), userHwBps_.end(),
                     [addr](const UserHwBp& bp) { return bp.addr == addr; });
}

bool DebugBackendClient::hasUserMemoryBreakpoint(quint64 base) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  return std::any_of(userMemBps_.begin(), userMemBps_.end(),
                     [base](const UserMemBp& bp) { return bp.base == base; });
}

void DebugBackendClient::emitBreakpointsChanged() {
  emit breakpointsChanged(userBreakpointRows());
}

void DebugBackendClient::setUserBreakpoint(quint64 addr) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中，不能下断"));
    return;
  }
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  if (hasUserBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有 SoftBP 0x%1").arg(addr, 0, 16));
    return;
  }
  if (hasUserHardwareBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有硬件断点 0x%1").arg(addr, 0, 16));
    return;
  }

  // 【NovusDbg】Titan SoftBP；回调进自有闸（非 I3 API 路径）
  if (!SetBPX(static_cast<ULONG_PTR>(addr), UE_BREAKPOINT, &DebugBackendClient::onUserBpCallback)) {
    emit log(QStringLiteral("下软件断点失败 @ 0x%1").arg(addr, 0, 16));
    emit breakpointFailed(QStringLiteral("SetBPX 失败 @ 0x%1").arg(addr, 0, 16));
    return;
  }

  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    userBps_.push_back(UserBp{addr, QString(), 0, true});
  }
  emit log(QStringLiteral("已下软件断点 @ 0x%1")
               .arg(addr, 0, 16));
  emitBreakpointsChanged();
}

void DebugBackendClient::setUserLogBreakpoint(quint64 addr) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中，不能下日志断点"));
    return;
  }
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  if (hasUserBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有断点 0x%1").arg(addr, 0, 16));
    return;
  }
  if (hasUserHardwareBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有硬件断点 0x%1").arg(addr, 0, 16));
    return;
  }
  if (!SetBPX(static_cast<ULONG_PTR>(addr), UE_BREAKPOINT, &DebugBackendClient::onUserBpCallback)) {
    emit log(QStringLiteral("下日志断点失败 @ 0x%1").arg(addr, 0, 16));
    emit breakpointFailed(QStringLiteral("SetBPX 失败 @ 0x%1").arg(addr, 0, 16));
    return;
  }
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    UserBp bp;
    bp.addr = addr;
    bp.enabled = true;
    bp.logOnly = true;
    userBps_.push_back(bp);
  }
  emit log(QStringLiteral("已下日志断点 @ 0x%1（命中只记日志）").arg(addr, 0, 16));
  emitBreakpointsChanged();
}

void DebugBackendClient::setUserLogBreakpointMessage(quint64 addr, const QString& message) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中，不能写日志留言"));
    return;
  }
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  QString cleaned = message;
  cleaned.replace(QStringLiteral("「"), QString());
  cleaned.replace(QStringLiteral("」"), QString());
  cleaned.replace(QStringLiteral("  ·  "), QStringLiteral(" · "));
  cleaned.replace(QLatin1Char('\r'), QLatin1Char(' '));
  cleaned.replace(QLatin1Char('\n'), QLatin1Char(' '));
  cleaned = cleaned.simplified();
  if (cleaned.size() > 200) cleaned = cleaned.left(200);

  bool foundLog = false;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserBp& bp : userBps_) {
      if (bp.addr != addr) continue;
      if (!bp.logOnly) break;
      bp.logMessage = cleaned;
      foundLog = true;
      break;
    }
  }
  if (!foundLog) {
    emit breakpointFailed(QStringLiteral("选中的不是日志断点"));
    return;
  }
  if (cleaned.isEmpty())
    emit log(QStringLiteral("日志留言已清空 @ 0x%1（命中仍用默认行）").arg(addr, 0, 16));
  else
    emit log(QStringLiteral("日志留言已写入 @ 0x%1").arg(addr, 0, 16));
  emitBreakpointsChanged();
}

bool DebugBackendClient::isLogBreakpoint(quint64 addr) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  for (const UserBp& bp : userBps_) {
    if (bp.addr == addr) return bp.logOnly;
  }
  return false;
}

QString DebugBackendClient::userLogBreakpointMessage(quint64 addr) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  for (const UserBp& bp : userBps_) {
    if (bp.addr == addr && bp.logOnly) return bp.logMessage;
  }
  return {};
}

bool DebugBackendClient::isEnabledLogBreakpoint(quint64 addr) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  for (const UserBp& bp : userBps_) {
    if (bp.addr == addr) return bp.logOnly && bp.enabled;
  }
  return false;
}

quint32 DebugBackendClient::userBreakpointHitCount(quint64 addr) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  for (const UserBp& bp : userBps_) {
    if (bp.addr == addr) return bp.hitCount;
  }
  return 0;
}

bool DebugBackendClient::clearLogBreakpointHitCount(quint64 addr, QString* errorOut) {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (addr == 0) return fail(QStringLiteral("选中的不是日志断点"));
  bool found = false;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserBp& bp : userBps_) {
      if (bp.addr != addr) continue;
      if (!bp.logOnly) break;
      bp.hitCount = 0;
      found = true;
      break;
    }
  }
  if (!found) return fail(QStringLiteral("选中的不是日志断点"));
  emitBreakpointsChanged();
  return true;
}

bool DebugBackendClient::userBreakpointEnabled(quint64 addr) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  for (const UserBp& bp : userBps_) {
    if (bp.addr == addr) return bp.enabled;
  }
  return false;
}

void DebugBackendClient::setUserBreakpointEnabled(quint64 addr, bool enabled) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中"));
    return;
  }
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  bool found = false;
  bool wasEnabled = false;
  bool logOnly = false;
  QString cond;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserBp& bp : userBps_) {
      if (bp.addr != addr) continue;
      found = true;
      wasEnabled = bp.enabled;
      cond = bp.condition;
      logOnly = bp.logOnly;
      if (bp.enabled == enabled) {
        emit log(enabled ? QStringLiteral("断点已是启用 @ 0x%1").arg(addr, 0, 16)
                         : QStringLiteral("断点已是禁用 @ 0x%1").arg(addr, 0, 16));
        return;
      }
      break;
    }
  }
  if (!found) {
    emit breakpointFailed(QStringLiteral("无 SoftBP @ 0x%1").arg(addr, 0, 16));
    return;
  }
  if (!enabled) {
    DeleteBPX(static_cast<ULONG_PTR>(addr));
    {
      std::lock_guard<std::mutex> lock(userBpMu_);
      for (UserBp& bp : userBps_) {
        if (bp.addr == addr) {
          bp.enabled = false;
          break;
        }
      }
    }
    emit log(QStringLiteral("已禁用 %1 @ 0x%2（留表）")
                 .arg(logOnly ? QStringLiteral("日志") : QStringLiteral("Soft"))
                 .arg(addr, 0, 16));
    emitBreakpointsChanged();
    return;
  }
  if (!SetBPX(static_cast<ULONG_PTR>(addr), UE_BREAKPOINT, &DebugBackendClient::onUserBpCallback)) {
    emit breakpointFailed(QStringLiteral("启用失败 SetBPX @ 0x%1").arg(addr, 0, 16));
    return;
  }
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserBp& bp : userBps_) {
      if (bp.addr == addr) {
        bp.enabled = true;
        break;
      }
    }
  }
  Q_UNUSED(wasEnabled);
  Q_UNUSED(cond);
  emit log(QStringLiteral("已启用 %1 @ 0x%2")
               .arg(logOnly ? QStringLiteral("日志") : QStringLiteral("Soft"))
               .arg(addr, 0, 16));
  emitBreakpointsChanged();
}

void DebugBackendClient::setUserHardwareBreakpointEnabled(quint64 addr, bool enabled) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中"));
    return;
  }
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  UserHwBp snap{};
  bool found = false;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserHwBp& bp : userHwBps_) {
      if (bp.addr != addr) continue;
      found = true;
      snap = bp;
      if (bp.enabled == enabled) {
        emit log(enabled ? QStringLiteral("HW 已是启用 @ 0x%1").arg(addr, 0, 16)
                         : QStringLiteral("HW 已是禁用 @ 0x%1").arg(addr, 0, 16));
        return;
      }
      break;
    }
  }
  if (!found) {
    emit breakpointFailed(QStringLiteral("无 HW @ 0x%1").arg(addr, 0, 16));
    return;
  }
  if (!enabled) {
    DeleteHardwareBreakPoint(snap.drIndex);
    {
      std::lock_guard<std::mutex> lock(userBpMu_);
      for (UserHwBp& bp : userHwBps_) {
        if (bp.addr == addr) {
          bp.enabled = false;
          break;
        }
      }
    }
    emit log(QStringLiteral("已禁用 HW @ 0x%1（留表）").arg(addr, 0, 16));
    emitBreakpointsChanged();
    return;
  }
  DWORD drIndex = 0;
  if (!GetUnusedHardwareBreakPointRegister(&drIndex)) {
    emit breakpointFailed(QStringLiteral("硬件断点槽已满（最多4），无法启用"));
    return;
  }
  bool ok = false;
  if (snap.kind == HwKind::Write || snap.kind == HwKind::Access) {
    TitanHardwareBreakpointSize hwSize = UE_HARDWARE_SIZE_1;
    if (!mapHwWriteSize(snap.sizeBytes, &hwSize)) {
      emit breakpointFailed(QStringLiteral("启用失败：HW size 非法 %1").arg(snap.sizeBytes));
      return;
    }
    const TitanHardwareBreakpointType ty =
        snap.kind == HwKind::Access ? UE_HARDWARE_READWRITE : UE_HARDWARE_WRITE;
    ok = SetHardwareBreakPoint(static_cast<ULONG_PTR>(addr), drIndex, ty, hwSize,
                               &DebugBackendClient::onUserHwBpCallback);
  } else {
    ok = SetHardwareBreakPoint(static_cast<ULONG_PTR>(addr), drIndex, UE_HARDWARE_EXECUTE,
                               UE_HARDWARE_SIZE_1, &DebugBackendClient::onUserHwBpCallback);
  }
  if (!ok) {
    emit breakpointFailed(QStringLiteral("启用失败 SetHardwareBreakPoint @ 0x%1").arg(addr, 0, 16));
    return;
  }
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserHwBp& bp : userHwBps_) {
      if (bp.addr == addr) {
        bp.enabled = true;
        bp.drIndex = static_cast<quint32>(drIndex);
        break;
      }
    }
  }
  emit log(QStringLiteral("已启用 HW %1 @ 0x%2")
               .arg(drLabel(drIndex))
               .arg(addr, 0, 16));
  emitBreakpointsChanged();
}

void DebugBackendClient::setUserMemoryBreakpointEnabled(quint64 base, bool enabled) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中"));
    return;
  }
  if (base == 0) {
    emit breakpointFailed(QStringLiteral("无效内存断基址"));
    return;
  }
  UserMemBp snap{};
  bool found = false;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserMemBp& bp : userMemBps_) {
      if (bp.base != base) continue;
      found = true;
      snap = bp;
      if (bp.enabled == enabled) {
        emit log(enabled ? QStringLiteral("Mem 已是启用 @ 0x%1").arg(base, 0, 16)
                         : QStringLiteral("Mem 已是禁用 @ 0x%1").arg(base, 0, 16));
        return;
      }
      break;
    }
  }
  if (!found) {
    emit breakpointFailed(QStringLiteral("无 MemBP @ 0x%1").arg(base, 0, 16));
    return;
  }
  if (!enabled) {
    RemoveMemoryBPX(static_cast<ULONG_PTR>(snap.base), static_cast<SIZE_T>(snap.size));
    {
      std::lock_guard<std::mutex> lock(userBpMu_);
      for (UserMemBp& bp : userMemBps_) {
        if (bp.base == base) {
          bp.enabled = false;
          break;
        }
      }
    }
    emit log(QStringLiteral("已禁用 %1 @ 0x%2（留表）")
                 .arg(memTag(snap.kind))
                 .arg(base, 0, 16));
    emitBreakpointsChanged();
    return;
  }
  const TitanMemoryBreakpointType ueType = memUeType(snap.kind);
  if (!SetMemoryBPXEx(static_cast<ULONG_PTR>(snap.base), static_cast<SIZE_T>(snap.size), ueType,
                      true, &DebugBackendClient::onUserMemBpCallback)) {
    emit breakpointFailed(QStringLiteral("启用失败 SetMemoryBPXEx @ 0x%1").arg(base, 0, 16));
    return;
  }
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserMemBp& bp : userMemBps_) {
      if (bp.base == base) {
        bp.enabled = true;
        break;
      }
    }
  }
  emit log(QStringLiteral("已启用 %1 @ 0x%2").arg(memTag(snap.kind)).arg(base, 0, 16));
  emitBreakpointsChanged();
}

void DebugBackendClient::setAnyUserBreakpointEnabled(quint64 addr, bool enabled) {
  if (hasUserBreakpoint(addr)) {
    setUserBreakpointEnabled(addr, enabled);
    return;
  }
  if (hasUserHardwareBreakpoint(addr)) {
    setUserHardwareBreakpointEnabled(addr, enabled);
    return;
  }
  if (hasUserMemoryBreakpoint(addr)) {
    setUserMemoryBreakpointEnabled(addr, enabled);
    return;
  }
  emit breakpointFailed(QStringLiteral("列表中无断点 0x%1").arg(addr, 0, 16));
}

void DebugBackendClient::setUserHardwareBreakpoint(quint64 addr) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中，不能下硬件断"));
    return;
  }
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  if (hasUserHardwareBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有硬件断点 0x%1").arg(addr, 0, 16));
    return;
  }
  if (hasUserBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有 SoftBP 0x%1").arg(addr, 0, 16));
    return;
  }

  DWORD drIndex = 0;
  if (!GetUnusedHardwareBreakPointRegister(&drIndex)) {
    emit breakpointFailed(QStringLiteral("硬件断点槽已满（最多4）"));
    return;
  }

  // D58 ★A：执行型 · SIZE_1
  if (!SetHardwareBreakPoint(static_cast<ULONG_PTR>(addr), drIndex, UE_HARDWARE_EXECUTE,
                            UE_HARDWARE_SIZE_1, &DebugBackendClient::onUserHwBpCallback)) {
    emit log(QStringLiteral("下硬件执行断失败 @ 0x%1").arg(addr, 0, 16));
    emit breakpointFailed(
        QStringLiteral("SetHardwareBreakPoint 失败 @ 0x%1").arg(addr, 0, 16));
    return;
  }

  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    userHwBps_.push_back(UserHwBp{addr, static_cast<quint32>(drIndex), HwKind::Execute, 1});
  }
  emit log(QStringLiteral("已下硬件执行断 %1 @ 0x%2")
               .arg(drLabel(drIndex))
               .arg(addr, 0, 16));
  emitBreakpointsChanged();
}

void DebugBackendClient::setUserHardwareWriteBreakpoint(quint64 addr, quint32 sizeBytes) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中，不能下写断"));
    return;
  }
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  TitanHardwareBreakpointSize hwSize = UE_HARDWARE_SIZE_1;
  if (!mapHwWriteSize(sizeBytes, &hwSize)) {
    emit breakpointFailed(QStringLiteral("写断 size 仅支持 1/2/4/8（当前 %1）").arg(sizeBytes));
    return;
  }
  if (hasUserHardwareBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有硬件断点 0x%1").arg(addr, 0, 16));
    return;
  }
  if (hasUserBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有 SoftBP 0x%1").arg(addr, 0, 16));
    return;
  }

  DWORD drIndex = 0;
  if (!GetUnusedHardwareBreakPointRegister(&drIndex)) {
    emit breakpointFailed(QStringLiteral("硬件断点槽已满（最多4）"));
    return;
  }

  // D59/D63：写断 · size 1/2/4/8
  if (!SetHardwareBreakPoint(static_cast<ULONG_PTR>(addr), drIndex, UE_HARDWARE_WRITE, hwSize,
                            &DebugBackendClient::onUserHwBpCallback)) {
    emit log(QStringLiteral("下硬件写断失败 宽=%1 @ 0x%2")
                 .arg(sizeBytes)
                 .arg(addr, 0, 16));
    emit breakpointFailed(
        QStringLiteral("SetHardwareBreakPoint(WRITE) 失败 @ 0x%1（对齐/权限？）")
            .arg(addr, 0, 16));
    return;
  }

  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    userHwBps_.push_back(
        UserHwBp{addr, static_cast<quint32>(drIndex), HwKind::Write, sizeBytes});
  }
  emit log(QStringLiteral("已下硬件写断 %1 @ 0x%2 宽=%3")
               .arg(drLabel(drIndex))
               .arg(addr, 0, 16)
               .arg(sizeBytes));
  emitBreakpointsChanged();
}

void DebugBackendClient::setUserHardwareAccessBreakpoint(quint64 addr, quint32 sizeBytes) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中，不能下访问断"));
    return;
  }
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  TitanHardwareBreakpointSize hwSize = UE_HARDWARE_SIZE_1;
  if (!mapHwWriteSize(sizeBytes, &hwSize)) {
    emit breakpointFailed(QStringLiteral("访问断 size 仅支持 1/2/4/8（当前 %1）").arg(sizeBytes));
    return;
  }
  if (hasUserHardwareBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有硬件断点 0x%1").arg(addr, 0, 16));
    return;
  }
  if (hasUserBreakpoint(addr)) {
    emit breakpointFailed(QStringLiteral("该地址已有 SoftBP 0x%1").arg(addr, 0, 16));
    return;
  }

  DWORD drIndex = 0;
  if (!GetUnusedHardwareBreakPointRegister(&drIndex)) {
    emit breakpointFailed(QStringLiteral("硬件断点槽已满（最多4）"));
    return;
  }

  if (!SetHardwareBreakPoint(static_cast<ULONG_PTR>(addr), drIndex, UE_HARDWARE_READWRITE, hwSize,
                            &DebugBackendClient::onUserHwBpCallback)) {
    emit log(QStringLiteral("下硬件访问断失败 宽=%1 @ 0x%2")
                 .arg(sizeBytes)
                 .arg(addr, 0, 16));
    emit breakpointFailed(
        QStringLiteral("SetHardwareBreakPoint(READWRITE) 失败 @ 0x%1（对齐/权限？）")
            .arg(addr, 0, 16));
    return;
  }

  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    userHwBps_.push_back(
        UserHwBp{addr, static_cast<quint32>(drIndex), HwKind::Access, sizeBytes});
  }
  emit log(QStringLiteral("已下硬件访问断 %1 @ 0x%2 宽=%3")
               .arg(drLabel(drIndex))
               .arg(addr, 0, 16)
               .arg(sizeBytes));
  emitBreakpointsChanged();
}

void DebugBackendClient::setUserMemoryWriteBreakpoint(quint64 base, quint64 sizeBytes) {
  setUserMemoryBreakpoint(base, sizeBytes, MemKind::Write);
}

void DebugBackendClient::setUserMemoryBreakpoint(quint64 base, quint64 sizeBytes, MemKind kind) {
  if (!debugging_.load()) {
    emit breakpointFailed(QStringLiteral("未在调试会话中，不能下内存断"));
    return;
  }
  if (base == 0) {
    emit breakpointFailed(QStringLiteral("无效内存断基址"));
    return;
  }
  if (sizeBytes == 0) {
    emit breakpointFailed(QStringLiteral("内存断长度须 ≥1"));
    return;
  }
  // 防误填：单条上限 16 MiB
  constexpr quint64 kMaxMemBp = 16ull * 1024ull * 1024ull;
  if (sizeBytes > kMaxMemBp) {
    emit breakpointFailed(QStringLiteral("内存断长度过大（上限 16MiB）"));
    return;
  }
  if (hasUserMemoryBreakpoint(base)) {
    emit breakpointFailed(QStringLiteral("该基址已有内存断 0x%1").arg(base, 0, 16));
    return;
  }

  const TitanMemoryBreakpointType ueType = memUeType(kind);
  if (!SetMemoryBPXEx(static_cast<ULONG_PTR>(base), static_cast<SIZE_T>(sizeBytes), ueType, true,
                      &DebugBackendClient::onUserMemBpCallback)) {
    emit log(QStringLiteral("下内存断失败 %1 @ 0x%2 长=%3")
                 .arg(memTag(kind))
                 .arg(base, 0, 16)
                 .arg(sizeBytes));
    emit breakpointFailed(
        QStringLiteral("SetMemoryBPXEx 失败 @ 0x%1").arg(base, 0, 16));
    return;
  }

  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    userMemBps_.push_back(UserMemBp{base, sizeBytes, kind});
  }
  emit log(QStringLiteral("已下内存断 %1 @ 0x%2 长=%3")
               .arg(memTag(kind))
               .arg(base, 0, 16)
               .arg(sizeBytes));
  emitBreakpointsChanged();
}

void DebugBackendClient::setUserBreakpointCondition(quint64 addr, const QString& expression) {
  if (addr == 0) {
    emit breakpointFailed(QStringLiteral("无效断点地址"));
    return;
  }
  const QString expr = expression.trimmed();
  bool found = false;
  QString kindTag = QStringLiteral("Soft");
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (UserBp& bp : userBps_) {
      if (bp.addr == addr) {
        bp.condition = expr;
        found = true;
        kindTag = QStringLiteral("Soft");
        break;
      }
    }
    if (!found) {
      for (UserHwBp& bp : userHwBps_) {
        if (bp.addr == addr) {
          bp.condition = expr;
          found = true;
          if (bp.kind == HwKind::Write)
            kindTag = QStringLiteral("HW-W");
          else if (bp.kind == HwKind::Access)
            kindTag = QStringLiteral("HW-RW");
          else
            kindTag = QStringLiteral("HW");
          break;
        }
      }
    }
    if (!found) {
      for (UserMemBp& bp : userMemBps_) {
        if (bp.base == addr) {
          bp.condition = expr;
          found = true;
          kindTag = memTag(bp.kind);
          break;
        }
      }
    }
  }
  if (!found) {
    emit breakpointFailed(QStringLiteral("列表中无断点 0x%1，无法设条件").arg(addr, 0, 16));
    return;
  }
  if (expr.isEmpty()) {
    emit log(QStringLiteral("已清条件 %1 @ 0x%2（每次都停）").arg(kindTag).arg(addr, 0, 16));
  } else {
    emit log(QStringLiteral("条件 %1 @ 0x%2 := %3")
                 .arg(kindTag)
                 .arg(addr, 0, 16)
                 .arg(expr));
  }
  emitBreakpointsChanged();
}

void DebugBackendClient::deleteUserBreakpoint(quint64 addr) {
  if (addr == 0) return;

  bool hadSoft = false;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    const auto it = std::find_if(userBps_.begin(), userBps_.end(),
                                 [addr](const UserBp& bp) { return bp.addr == addr; });
    if (it != userBps_.end()) {
      userBps_.erase(it);
      hadSoft = true;
    }
  }
  if (hadSoft) {
    if (debugging_.load()) {
      DeleteBPX(static_cast<ULONG_PTR>(addr));
    }
    emit log(QStringLiteral("已删软件断点 @ 0x%1").arg(addr, 0, 16));
    emitBreakpointsChanged();
    return;
  }

  quint32 drIndex = 0;
  bool hadHw = false;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    const auto it = std::find_if(userHwBps_.begin(), userHwBps_.end(),
                                 [addr](const UserHwBp& bp) { return bp.addr == addr; });
    if (it != userHwBps_.end()) {
      drIndex = it->drIndex;
      userHwBps_.erase(it);
      hadHw = true;
    }
  }
  if (hadHw) {
    if (debugging_.load()) {
      DeleteHardwareBreakPoint(drIndex);
    }
    emit log(QStringLiteral("已删硬件断 %1 @ 0x%2")
                 .arg(drLabel(drIndex))
                 .arg(addr, 0, 16));
    emitBreakpointsChanged();
    return;
  }

  quint64 memSize = 0;
  MemKind memKind = MemKind::Write;
  bool hadMem = false;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    const auto it = std::find_if(userMemBps_.begin(), userMemBps_.end(),
                                 [addr](const UserMemBp& bp) { return bp.base == addr; });
    if (it != userMemBps_.end()) {
      memSize = it->size;
      memKind = it->kind;
      userMemBps_.erase(it);
      hadMem = true;
    }
  }
  if (!hadMem) {
    emit breakpointFailed(QStringLiteral("列表中无断点 0x%1").arg(addr, 0, 16));
    return;
  }
  if (debugging_.load()) {
    RemoveMemoryBPX(static_cast<ULONG_PTR>(addr), static_cast<SIZE_T>(memSize));
  }
  emit log(QStringLiteral("已删内存断 %1 @ 0x%2 长=%3")
               .arg(memTag(memKind))
               .arg(addr, 0, 16)
               .arg(memSize));
  emitBreakpointsChanged();
}

void DebugBackendClient::clearUserBreakpoints() {
  std::vector<UserBp> softCopy;
  std::vector<UserHwBp> hwCopy;
  std::vector<UserMemBp> memCopy;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    softCopy.swap(userBps_);
    hwCopy.swap(userHwBps_);
    memCopy.swap(userMemBps_);
  }
  if (debugging_.load()) {
    for (const UserBp& bp : softCopy) {
      if (bp.enabled) DeleteBPX(static_cast<ULONG_PTR>(bp.addr));
    }
    for (const UserHwBp& bp : hwCopy) {
      if (bp.enabled) DeleteHardwareBreakPoint(bp.drIndex);
    }
    for (const UserMemBp& bp : memCopy) {
      if (bp.enabled)
        RemoveMemoryBPX(static_cast<ULONG_PTR>(bp.base), static_cast<SIZE_T>(bp.size));
    }
  }
  if (!softCopy.empty() || !hwCopy.empty() || !memCopy.empty()) {
    emit log(QStringLiteral("已清空 Soft×%1 HW×%2 Mem×%3")
                 .arg(softCopy.size())
                 .arg(hwCopy.size())
                 .arg(memCopy.size()));
  }
  emitBreakpointsChanged();
}

bool DebugBackendClient::shouldStopOnCondition(const QString& cond) const {
  if (cond.isEmpty()) return true;
  const char v = static_cast<char>(evalConditionExpr(cond));
  if (v == 0) return false;
  return true;  // 1 或 -1（求值失败强制停，同 Novus）
}

int DebugBackendClient::evalConditionExpr(const QString& expr) const {
  if (expr.trimmed().isEmpty()) return 1;
  const QByteArray utf8 = expr.toUtf8();
  return static_cast<int>(NlGetConditionValue(utf8.constData()));
}

bool DebugBackendClient::shouldStopOnUserBp(quint64 addr) const {
  QString cond;
  bool enabled = false;
  bool found = false;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (const UserBp& bp : userBps_) {
      if (bp.addr == addr) {
        found = true;
        enabled = bp.enabled;
        cond = bp.condition;
        break;
      }
    }
  }
  if (!found || !enabled) return false;
  return shouldStopOnCondition(cond);
}

void DebugBackendClient::anchorProcess(quint32 pid) {
  emit log(QStringLiteral("附加进程 pid=%1").arg(pid));
  const auto r = ProcessAnchor::query(pid);
  if (!r.ok) {
    connected_ = false;
    anchored_ = false;
    anchor_ = {};
    emit connectedChanged(false);
    emit anchorFailed(r.error);
    return;
  }
  connected_ = true;
  anchored_ = true;
  anchor_ = r.info;
  emit connectedChanged(true);
  emit anchored(r.info);
}

void DebugBackendClient::clearAnchor() {
  if (debugging_.load()) {
    emit log(QStringLiteral("还在调试中，请先脱离或停止"));
    return;
  }
  connected_ = false;
  anchored_ = false;
  anchor_ = {};
  emit log(QStringLiteral("已取消附加"));
  emit connectedChanged(false);
}

void DebugBackendClient::requestGate(GateAction action) {
  {
    std::lock_guard<std::mutex> lock(gateMu_);
    gateAction_ = action;
  }
  gateCv_.notify_all();
}

void DebugBackendClient::clearSoftPauseIfNeeded() {
  if (!softPaused_.load()) return;
  ThreaderResumeProcess();
  softPaused_.store(false);
}

void DebugBackendClient::emitStoppedSnapshotFromProcess() {
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HANDLE hThread = pi ? pi->hThread : nullptr;
  HANDLE hProcess = pi ? pi->hProcess : nullptr;
  const int bits = hProcess ? processCodeBits(hProcess) : 0;
  if (bits == 0) {
    emit log(QStringLiteral("看不出是 32 位还是 64 位"));
    emit debugStopped(QStringList(), QStringLiteral("看不出是 32 位还是 64 位"), QString(), 0);
    return;
  }
  const quint64 cip = bits == 32
                          ? currentCip()
                          : (hThread ? static_cast<quint64>(GetContextDataEx(hThread, UE_CIP)) : 0);
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hProcess));
  const auto ht = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hThread));
  const QStringList disasm = buildDisasm(hp, cip);
  const QString regs = buildRegs(ht);
  emit log(QStringLiteral("已停住 CIP=0x%1").arg(cip, 0, 16));
  consumeRunToLanding(cip);
  emit debugStopped(disasm, regs, QString(), cip);
}

void DebugBackendClient::discardRunTo() {
  const quint64 addr = runToAddr_.exchange(0);
  const bool temp = runToTemp_.exchange(false);
  runToLanded_.store(false);
  runToKind_.store(0);
  if (temp && addr != 0) DeleteBPX(static_cast<ULONG_PTR>(addr));
}

void DebugBackendClient::consumeRunToLanding(quint64 cip) {
  const quint64 want = runToAddr_.exchange(0);
  const bool temp = runToTemp_.exchange(false);
  if (temp && want != 0) DeleteBPX(static_cast<ULONG_PTR>(want));
  const bool landed = want != 0 && cip != 0 && cip == want;
  runToLanded_.store(landed);
  if (!landed) runToKind_.store(0);
}

QString DebugBackendClient::takeRunToLandingLine() {
  if (!runToLanded_.exchange(false)) return {};
  const int kind = runToKind_.exchange(0);
  if (kind == 2) return QStringLiteral("已步出");
  return QStringLiteral("已停在这一行");
}

bool DebugBackendClient::armRunTo(quint64 addr, QString* errorOut, int landingKind) {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  const bool stepOut = landingKind == 2;
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (!atGate_.load() && !softPaused_.load())
    return fail(stepOut ? QStringLiteral("仅闸停时可步出") : QStringLiteral("仅闸停时可跑到这里"));
  if (addr == 0)
    return fail(stepOut ? QStringLiteral("这一帧没有返回地址") : QStringLiteral("这一行没有地址"));

  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HANDLE th = pi ? pi->hThread : nullptr;
  const quint64 cip = th ? static_cast<quint64>(GetContextDataEx(th, UE_CIP)) : 0;
  if (cip != 0 && addr == cip)
    return fail(stepOut ? QStringLiteral("这一帧没有返回地址") : QStringLiteral("已经在这一行"));

  discardRunTo();
  const bool haveUser = hasUserBreakpoint(addr) || hasUserHardwareBreakpoint(addr);
  if (!haveUser) {
    if (!SetBPX(static_cast<ULONG_PTR>(addr), UE_BREAKPOINT,
                &DebugBackendClient::onUserBpCallback)) {
      return fail(QStringLiteral("SetBPX 失败 @ 0x%1").arg(addr, 0, 16));
    }
    runToTemp_.store(true);
  }
  runToAddr_.store(addr);
  runToKind_.store(stepOut ? 2 : 1);
  const QString verb = stepOut ? QStringLiteral("步出") : QStringLiteral("跑到这里");
  emit log(haveUser ? QStringLiteral("%1：沿用已有断点 0x%2").arg(verb).arg(addr, 0, 16)
                    : QStringLiteral("%1：临时断点 0x%2").arg(verb).arg(addr, 0, 16));
  return true;
}

bool DebugBackendClient::armStepOut(QString* errorOut) {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (!atGate_.load() && !softPaused_.load()) return fail(QStringLiteral("仅闸停时可步出"));
  QStringList lines;
  QVector<quint64> pcs;
  quint64 ret = 0;
  QString walkErr;
  if (!buildCallStackFrames(&lines, &pcs, &walkErr, &ret) || ret == 0) {
    if (!walkErr.isEmpty())
      emit log(QStringLiteral("步出：%1").arg(walkErr));
    return fail(QStringLiteral("这一帧没有返回地址"));
  }
  return armRunTo(ret, errorOut, 2);
}

bool DebugBackendClient::setRegisterValue(const QString& name, quint64 value, QString* errorOut) {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (!atGate_.load()) return fail(QStringLiteral("仅闸上可改寄存器"));

  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return fail(QStringLiteral("无线程句柄"));

  const QString n = name.trimmed().toLower();
  TitanRegister reg = UE_RAX;
  bool mapped = true;
  // x64 壳：指令里常见 eax/rax 两套；Wow64 面板是 EAX，也要能改。
  // e* → Titan UE_E*（写低 32）；r* → UE_R*。
#ifdef _WIN64
  if (n == QLatin1String("rax") || n == QLatin1String("eax"))
    reg = (n == QLatin1String("eax")) ? UE_EAX : UE_RAX;
  else if (n == QLatin1String("rbx") || n == QLatin1String("ebx"))
    reg = (n == QLatin1String("ebx")) ? UE_EBX : UE_RBX;
  else if (n == QLatin1String("rcx") || n == QLatin1String("ecx"))
    reg = (n == QLatin1String("ecx")) ? UE_ECX : UE_RCX;
  else if (n == QLatin1String("rdx") || n == QLatin1String("edx"))
    reg = (n == QLatin1String("edx")) ? UE_EDX : UE_RDX;
  else if (n == QLatin1String("rsi") || n == QLatin1String("esi"))
    reg = (n == QLatin1String("esi")) ? UE_ESI : UE_RSI;
  else if (n == QLatin1String("rdi") || n == QLatin1String("edi"))
    reg = (n == QLatin1String("edi")) ? UE_EDI : UE_RDI;
  else if (n == QLatin1String("rbp") || n == QLatin1String("ebp"))
    reg = (n == QLatin1String("ebp")) ? UE_EBP : UE_RBP;
  else if (n == QLatin1String("rsp") || n == QLatin1String("esp") || n == QLatin1String("csp"))
    reg = (n == QLatin1String("esp")) ? UE_ESP : UE_RSP;
  else if (n == QLatin1String("rip") || n == QLatin1String("eip") || n == QLatin1String("cip"))
    reg = (n == QLatin1String("eip")) ? UE_EIP : UE_RIP;
  else if (n == QLatin1String("r8"))
    reg = UE_R8;
  else if (n == QLatin1String("r9"))
    reg = UE_R9;
  else if (n == QLatin1String("r10"))
    reg = UE_R10;
  else if (n == QLatin1String("r11"))
    reg = UE_R11;
  else if (n == QLatin1String("r12"))
    reg = UE_R12;
  else if (n == QLatin1String("r13"))
    reg = UE_R13;
  else if (n == QLatin1String("r14"))
    reg = UE_R14;
  else if (n == QLatin1String("r15"))
    reg = UE_R15;
  else if (n == QLatin1String("rflags") || n == QLatin1String("eflags") || n == QLatin1String("flags"))
    reg = UE_RFLAGS;
  else if (n == QLatin1String("cs"))
    reg = UE_SEG_CS;
  else if (n == QLatin1String("ds"))
    reg = UE_SEG_DS;
  else if (n == QLatin1String("es"))
    reg = UE_SEG_ES;
  else if (n == QLatin1String("fs"))
    reg = UE_SEG_FS;
  else if (n == QLatin1String("gs"))
    reg = UE_SEG_GS;
  else if (n == QLatin1String("ss"))
    reg = UE_SEG_SS;
  else
    mapped = false;
#else
  if (n == QLatin1String("eax") || n == QLatin1String("rax"))
    reg = UE_EAX;
  else if (n == QLatin1String("ebx") || n == QLatin1String("rbx"))
    reg = UE_EBX;
  else if (n == QLatin1String("ecx") || n == QLatin1String("rcx"))
    reg = UE_ECX;
  else if (n == QLatin1String("edx") || n == QLatin1String("rdx"))
    reg = UE_EDX;
  else if (n == QLatin1String("esi") || n == QLatin1String("rsi"))
    reg = UE_ESI;
  else if (n == QLatin1String("edi") || n == QLatin1String("rdi"))
    reg = UE_EDI;
  else if (n == QLatin1String("ebp") || n == QLatin1String("rbp"))
    reg = UE_EBP;
  else if (n == QLatin1String("esp") || n == QLatin1String("rsp") || n == QLatin1String("csp"))
    reg = UE_ESP;
  else if (n == QLatin1String("eip") || n == QLatin1String("rip") || n == QLatin1String("cip"))
    reg = UE_EIP;
  else if (n == QLatin1String("rflags") || n == QLatin1String("eflags") || n == QLatin1String("flags"))
    reg = UE_EFLAGS;
  else if (n == QLatin1String("cs"))
    reg = UE_SEG_CS;
  else if (n == QLatin1String("ds"))
    reg = UE_SEG_DS;
  else if (n == QLatin1String("es"))
    reg = UE_SEG_ES;
  else if (n == QLatin1String("fs"))
    reg = UE_SEG_FS;
  else if (n == QLatin1String("gs"))
    reg = UE_SEG_GS;
  else if (n == QLatin1String("ss"))
    reg = UE_SEG_SS;
  else
    mapped = false;
#endif
  if (!mapped) return fail(QStringLiteral("不支持的寄存器：%1").arg(name));
  if ((n == QLatin1String("cs") || n == QLatin1String("ds") || n == QLatin1String("es") ||
       n == QLatin1String("fs") || n == QLatin1String("gs") || n == QLatin1String("ss")) &&
      value > 0xffffu) {
    return fail(QStringLiteral("段选择子须为 16 位（0～0xFFFF）：0x%1").arg(value, 0, 16));
  }

  if (!SetContextDataEx(pi->hThread, reg, static_cast<ULONG_PTR>(value))) {
    return fail(QStringLiteral("SetContextDataEx 失败"));
  }
  emit log(QStringLiteral("寄存器：已写 %1=0x%2").arg(n).arg(value, 0, 16));
  return true;
}

bool DebugBackendClient::setFlagBit(const QString& bitName, bool on, QString* errorOut) {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (!atGate_.load()) return fail(QStringLiteral("仅闸上可改 FLAGS"));

  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return fail(QStringLiteral("无线程句柄"));

  const QString n = bitName.trimmed().toUpper();
  int bit = -1;
  if (n == QLatin1String("CF"))
    bit = 0;
  else if (n == QLatin1String("PF"))
    bit = 2;
  else if (n == QLatin1String("AF"))
    bit = 4;
  else if (n == QLatin1String("ZF"))
    bit = 6;
  else if (n == QLatin1String("SF"))
    bit = 7;
  else if (n == QLatin1String("TF"))
    bit = 8;
  else if (n == QLatin1String("IF"))
    bit = 9;
  else if (n == QLatin1String("DF"))
    bit = 10;
  else if (n == QLatin1String("OF"))
    bit = 11;
  else
    return fail(QStringLiteral("不支持的 FLAGS 位：%1").arg(bitName));

#ifdef _WIN64
  const TitanRegister flagsReg = UE_RFLAGS;
#else
  const TitanRegister flagsReg = UE_EFLAGS;
#endif
  const ULONG_PTR cur = GetContextDataEx(pi->hThread, flagsReg);
  ULONG_PTR next = cur;
  if (on)
    next |= (static_cast<ULONG_PTR>(1) << bit);
  else
    next &= ~(static_cast<ULONG_PTR>(1) << bit);
  if (next == cur) {
    emit log(QStringLiteral("FLAGS：%1 已是 %2").arg(n).arg(on ? 1 : 0));
    return true;
  }
  if (!SetContextDataEx(pi->hThread, flagsReg, next)) {
    return fail(QStringLiteral("SetContextDataEx(FLAGS) 失败"));
  }
  emit log(QStringLiteral("FLAGS：已写 %1=%2（0x%3 → 0x%4）")
               .arg(n)
               .arg(on ? 1 : 0)
               .arg(static_cast<quint64>(cur), 0, 16)
               .arg(static_cast<quint64>(next), 0, 16));
  emitStoppedSnapshotFromProcess();
  return true;
}

bool DebugBackendClient::changeMemoryProtect(quint64 base, quint64 size, quint32 prot,
                                             QString* errorOut) {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (base == 0 || size == 0) return fail(QStringLiteral("基址/大小无效"));
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return fail(QStringLiteral("无进程句柄"));

  DWORD oldProt = 0;
  if (!VirtualProtectEx(pi->hProcess, reinterpret_cast<LPVOID>(base),
                        static_cast<SIZE_T>(size), static_cast<DWORD>(prot), &oldProt)) {
    const DWORD err = GetLastError();
    if (err == ERROR_ACCESS_DENIED || err == ERROR_NOACCESS)
      return fail(QStringLiteral("ACCESS_DENIED（VirtualProtectEx err=%1）").arg(err));
    return fail(QStringLiteral("VirtualProtectEx 失败 err=%1").arg(err));
  }
  emit log(QStringLiteral("内存保护：0x%1 size=0x%2 → 0x%3（旧 0x%4）")
               .arg(base, 0, 16)
               .arg(size, 0, 16)
               .arg(prot, 0, 16)
               .arg(oldProt, 0, 16));
  return true;
}

void DebugBackendClient::continueDebug() {
  if (!debugging_.load()) return;
  if (softPaused_.load()) {
    emit log(QStringLiteral("继续"));
    clearSoftPauseIfNeeded();
    emit debugContinued();
    return;
  }
  emit log(QStringLiteral("继续"));
  requestGate(GateAction::Continue);
}

void DebugBackendClient::stepOver() {
  if (!debugging_.load()) {
    emit log(QStringLiteral("步过：请先进入调试"));
    return;
  }
  if (softPaused_.load()) {
    emit log(QStringLiteral("步过：请先继续或等停住后再步过"));
    return;
  }
  if (!atGate_.load()) {
    emit log(QStringLiteral("步过：须停住后才能步过"));
    return;
  }
  emit log(QStringLiteral("步过"));
  requestGate(GateAction::StepOver);
}

void DebugBackendClient::stepInto() {
  if (!debugging_.load()) {
    emit log(QStringLiteral("步进：请先进入调试"));
    return;
  }
  if (softPaused_.load()) {
    emit log(QStringLiteral("步进：请先继续或等停住后再步进"));
    return;
  }
  if (!atGate_.load()) {
    emit log(QStringLiteral("步进：须停住后才能步进"));
    return;
  }
  emit log(QStringLiteral("步进"));
  requestGate(GateAction::StepInto);
}

bool DebugBackendClient::pauseDebug() {
  if (!debugging_.load()) {
    emit log(QStringLiteral("暂停：请先进入调试"));
    return false;
  }
  if (atGate_.load() || softPaused_.load()) {
    emit log(QStringLiteral("暂停：已经停住，刷新当前指令"));
    emitStoppedSnapshotFromProcess();
    return true;
  }

  emit log(QStringLiteral("正在暂停…"));
  if (!ThreaderPauseProcess()) {
    emit log(QStringLiteral("暂停失败"));
    return false;
  }
  softPaused_.store(true);
  emitStoppedSnapshotFromProcess();
  return true;
}

void DebugBackendClient::setPathAutoSteps(int n) {
  if (n < 0) n = 0;
  if (n > 32) n = 32;
  pathAutoSteps_.store(n);
}

void DebugBackendClient::setTraceRecording(bool on) {
  traceOn_.store(on);
  emit log(on ? QStringLiteral("Trace：开始记录（闸停时记下 CIP 和寄存器）")
              : QStringLiteral("Trace：停止记录"));
}

void DebugBackendClient::clearTraceLog() {
  std::lock_guard<std::mutex> lock(traceMu_);
  traceLog_.clear();
  emit log(QStringLiteral("Trace：已清空"));
}

QStringList DebugBackendClient::traceLogRows() const {
  std::lock_guard<std::mutex> lock(traceMu_);
  return traceLog_;
}

void DebugBackendClient::enterStopGate(const QString& reasonTag) {
  if (!debugging_.load()) return;

  // 上次步进临时挂起的线程先解开，避免长期冻住
  thawStepFrozenThreads();

  // Snapshot + UI pause must be queued; gate wait stays on this worker thread.
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HANDLE hProcess = pi ? pi->hProcess : nullptr;
  // 停在「事件线程」上取 CIP/寄存器，不要死盯 CreateProcess 主线程句柄
  DWORD eventTid = 0;
  if (const DEBUG_EVENT* ev = GetDebugData()) {
    eventTid = ev->dwThreadId;
  }
  if (eventTid == 0 && pi && pi->hThread) eventTid = GetThreadId(pi->hThread);

  HANDLE hEventThread = eventTid ? OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION |
                                                  THREAD_SUSPEND_RESUME,
                                              FALSE, eventTid)
                                 : nullptr;
  if (!hEventThread && pi) hEventThread = pi->hThread;  // 不 Close 这条借用

  const quint64 cip =
      hEventThread ? static_cast<quint64>(GetContextDataEx(hEventThread, UE_CIP)) : 0;
  consumeRunToLanding(cip);
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hProcess));
  const auto ht = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hEventThread));
  const QStringList disasm = buildDisasm(hp, cip);
  const QString regs = buildRegs(ht);

  if (traceOn_.load() && cip != 0) {
    QString instr = QStringLiteral("?");
    if (!disasm.isEmpty()) {
      const QString line = disasm.first();
      const int sp = line.indexOf(QLatin1Char(' '));
      instr = sp >= 0 ? line.mid(sp).trimmed() : line;
    }
    // D82/D85：附带关键寄存器摘要（非完整采集面板）
    QString regBrief;
    if (hEventThread) {
#if defined(_WIN64)
      const auto rax = static_cast<quint64>(GetContextDataEx(hEventThread, UE_RAX));
      const auto rbx = static_cast<quint64>(GetContextDataEx(hEventThread, UE_RBX));
      const auto rcx = static_cast<quint64>(GetContextDataEx(hEventThread, UE_RCX));
      const auto rsp = static_cast<quint64>(GetContextDataEx(hEventThread, UE_RSP));
      regBrief = QStringLiteral("  rax=0x%1 rbx=0x%2 rcx=0x%3 rsp=0x%4")
                     .arg(fmtHex(rax))
                     .arg(fmtHex(rbx))
                     .arg(fmtHex(rcx))
                     .arg(fmtHex(rsp));
#else
      const auto eax = static_cast<quint64>(GetContextDataEx(hEventThread, UE_EAX));
      const auto ebx = static_cast<quint64>(GetContextDataEx(hEventThread, UE_EBX));
      const auto ecx = static_cast<quint64>(GetContextDataEx(hEventThread, UE_ECX));
      const auto esp = static_cast<quint64>(GetContextDataEx(hEventThread, UE_ESP));
      regBrief = QStringLiteral("  eax=0x%1 ebx=0x%2 ecx=0x%3 esp=0x%4")
                     .arg(fmtHex(eax))
                     .arg(fmtHex(ebx))
                     .arg(fmtHex(ecx))
                     .arg(fmtHex(esp));
#endif
    }
    const QString row = QStringLiteral("%1  0x%2  %3%4")
                            .arg(reasonTag)
                            .arg(fmtHex(cip))
                            .arg(instr)
                            .arg(regBrief);
    std::lock_guard<std::mutex> lock(traceMu_);
    traceLog_.append(row);
    while (traceLog_.size() > kMaxTraceRows) traceLog_.removeFirst();
  }

  // D72 / G-THR-STEP：视图线程跟「这一停」的事件 TID（可再双击改）
  if (eventTid) viewThreadId_.store(eventTid);

  if (hEventThread && !(pi && hEventThread == pi->hThread)) CloseHandle(hEventThread);

  QMetaObject::invokeMethod(
      this,
      [this, disasm, regs, cip, reasonTag, eventTid]() {
        emit log(QStringLiteral("%1 · TID=%2 · CIP=0x%3（当前指令；x64=RIP / x86=EIP）")
                     .arg(reasonTag)
                     .arg(eventTid)
                     .arg(fmtHex(cip)));
        if (reasonTag.contains(QStringLiteral("异常"))) {
          emit log(QStringLiteral(
              "提示：异常停 → 视图「SEH / 函数范围」可定位当前函数或跟 handler"));
        }
        emit debugStopped(disasm, regs, reasonTag, cip);
      },
      Qt::QueuedConnection);

  GateAction action = GateAction::None;
  atGate_.store(true);
  {
    std::unique_lock<std::mutex> lock(gateMu_);
    gateAction_ = GateAction::None;
    // D95 ★B：Path ticnd 剩余自动步过——进闸即消费一次，免等 UI
    const int pending = pathAutoSteps_.load();
    if (pending > 0) {
      pathAutoSteps_.store(pending - 1);
      gateAction_ = GateAction::StepOver;
      QMetaObject::invokeMethod(
          this,
          [this, left = pending - 1]() {
            emit log(QStringLiteral("Path/Lab：自动步过（剩余 %1）").arg(left));
          },
          Qt::QueuedConnection);
    } else {
      gateCv_.wait(lock, [&]() { return gateAction_ != GateAction::None; });
    }
    action = gateAction_;
    gateAction_ = GateAction::None;
  }
  atGate_.store(false);

  dispatchGateAction(action);
}

void DebugBackendClient::dispatchGateAction(GateAction action) {
  if (action == GateAction::Continue) {
    thawStepFrozenThreads();
    QMetaObject::invokeMethod(this, [this]() { emit debugContinued(); }, Qt::QueuedConnection);
    return;
  }
  if (action == GateAction::StepOver) {
    prepareStepOnViewThread();
    QMetaObject::invokeMethod(this, [this]() { emit debugContinued(); }, Qt::QueuedConnection);
    StepOver(&DebugBackendClient::onStepOverCallback);
    return;
  }
  if (action == GateAction::StepInto) {
    prepareStepOnViewThread();
    QMetaObject::invokeMethod(this, [this]() { emit debugContinued(); }, Qt::QueuedConnection);
    StepInto(&DebugBackendClient::onStepIntoCallback);
    return;
  }
  if (action == GateAction::Detach) {
    DetachDebuggerEx(debugPid_);
    return;
  }
  if (action == GateAction::Stop) {
    StopDebug();
    return;
  }
}

void DebugBackendClient::blockAtHitUntilGate() {
  enterStopGate(QStringLiteral("命中停住"));
}

void DebugBackendClient::detachDebug() {
  if (!debugging_.load()) return;
  emit log(QStringLiteral("脱离调试（目标留活）"));
  preferAliveOnEnd_.store(true);
  // 禁 UI 线程调 DetachDebuggerEx / DeleteBPX：会跟 DebugLoop 工人抢 Titan → 壳假 ANR
  const bool gated = atGate_.load();
  requestGate(GateAction::Detach);
  std::thread([this, gated]() {
    if (gated) {
      // 工人 dispatchGateAction(Detach) 会 Detach；最多等 ~1.5s 再兜底
      for (int i = 0; i < 150 && debugging_.load(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    if (debugging_.load()) DetachDebuggerEx(debugPid_);
    clearSoftPauseIfNeeded();
  }).detach();
}

void DebugBackendClient::stopDebug() {
  if (!debugging_.load()) return;
  emit log(QStringLiteral("停止调试（可结束目标）"));
  preferAliveOnEnd_.store(false);
  // 禁 UI 线程同步 StopDebug / DeleteBPX：停调试壳假死多半在这
  const bool gated = atGate_.load();
  requestGate(GateAction::Stop);
  std::thread([this, gated]() {
    if (gated) {
      // 工人 dispatchGateAction(Stop) 会 StopDebug；最多等 ~1.5s 再兜底
      for (int i = 0; i < 150 && debugging_.load(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    // 闸外（运行中）或工人未收尾：本线程打断 DebugLoop，UI 不堵
    if (debugging_.load()) StopDebug();
    clearSoftPauseIfNeeded();
  }).detach();
}

void DebugBackendClient::onAttachCallback() {
  if (g_dbgClient) {
    g_dbgClient->handleAttachOnWorker();
  }
}

void DebugBackendClient::onStepOverCallback() {
  if (g_dbgClient) {
    g_dbgClient->enterStopGate(QStringLiteral("步过停住"));
  }
}

void DebugBackendClient::onStepIntoCallback() {
  if (g_dbgClient) {
    g_dbgClient->enterStopGate(QStringLiteral("步入停住"));
  }
}

void DebugBackendClient::onUserBpCallback() {
  if (!g_dbgClient) return;
  // CIP at SoftBP hit — Titan UE_CIP
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HANDLE th = pi ? pi->hThread : nullptr;
  const quint64 cip =
      th ? static_cast<quint64>(GetContextDataEx(th, UE_CIP)) : 0;
  if (g_dbgClient->runToTemp_.load() && cip != 0 && cip == g_dbgClient->runToAddr_.load()) {
    g_dbgClient->enterStopGate(QStringLiteral("跑到这里"));
    return;
  }
  if (g_dbgClient->isEnabledLogBreakpoint(cip)) {
    g_dbgClient->noteUserBreakpointHit(cip);
    const quint32 hits = g_dbgClient->userBreakpointHitCount(cip);
    const QString msg = g_dbgClient->userLogBreakpointMessage(cip);
    QMetaObject::invokeMethod(
        g_dbgClient,
        [cip, hits, msg]() {
          if (!g_dbgClient) return;
          if (msg.isEmpty()) {
            emit g_dbgClient->log(QStringLiteral("日志断点命中 @ 0x%1 · 命中 %2 次（不闸停）")
                                     .arg(cip, 0, 16)
                                     .arg(hits));
          } else {
            emit g_dbgClient->log(
                QStringLiteral("日志断点命中 @ 0x%1 · %2 · 命中 %3 次（不闸停）")
                    .arg(cip, 0, 16)
                    .arg(msg)
                    .arg(hits));
          }
        },
        Qt::QueuedConnection);
    return;
  }
  if (!g_dbgClient->shouldStopOnUserBp(cip)) {
    // Condition false → resume without gate (avoid HUD flash)
    QMetaObject::invokeMethod(
        g_dbgClient, [cip]() {
          if (g_dbgClient) g_dbgClient->logConditionMiss(cip);
        },
        Qt::QueuedConnection);
    return;
  }
  const QString cond = g_dbgClient->conditionAtAddress(cip);
  g_dbgClient->noteUserBreakpointHit(cip);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [cip, cond]() {
        if (!g_dbgClient) return;
        if (cond.isEmpty())
          emit g_dbgClient->log(
              QStringLiteral("结论：断点命中 @ 0x%1").arg(cip, 0, 16));
        else
          emit g_dbgClient->log(QStringLiteral("结论：断点命中 @ 0x%1 · 条件 %2")
                                   .arg(cip, 0, 16)
                                   .arg(cond));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("断点停住"));
}

void DebugBackendClient::onUserHwBpCallback(const void* exceptionAddress) {
  if (!g_dbgClient) return;
  const quint64 hit =
      exceptionAddress ? static_cast<quint64>(reinterpret_cast<uintptr_t>(exceptionAddress)) : 0;
  HwKind kind = HwKind::Execute;
  QString cond;
  bool enabled = true;
  if (hit != 0) {
    std::lock_guard<std::mutex> lock(g_dbgClient->userBpMu_);
    for (const UserHwBp& bp : g_dbgClient->userHwBps_) {
      if (bp.addr == hit) {
        kind = bp.kind;
        cond = bp.condition;
        enabled = bp.enabled;
        break;
      }
    }
  }
  if (!enabled) return;
  if (!g_dbgClient->shouldStopOnCondition(cond)) {
    QMetaObject::invokeMethod(
        g_dbgClient, [hit]() {
          if (g_dbgClient) g_dbgClient->logConditionMiss(hit);
        },
        Qt::QueuedConnection);
    return;
  }
  g_dbgClient->noteUserBreakpointHit(hit);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [hit, cond, kind]() {
        if (!g_dbgClient) return;
        QString kindName = QStringLiteral("硬件断");
        if (kind == HwKind::Write) kindName = QStringLiteral("写断");
        else if (kind == HwKind::Access) kindName = QStringLiteral("访问断");
        if (cond.isEmpty())
          emit g_dbgClient->log(
              QStringLiteral("结论：%1命中 @ 0x%2").arg(kindName).arg(hit, 0, 16));
        else
          emit g_dbgClient->log(QStringLiteral("结论：%1命中 @ 0x%2 · 条件 %3")
                                   .arg(kindName)
                                   .arg(hit, 0, 16)
                                   .arg(cond));
      },
      Qt::QueuedConnection);
  QString gate = QStringLiteral("硬件断停住");
  if (kind == HwKind::Write) gate = QStringLiteral("写断停住");
  else if (kind == HwKind::Access) gate = QStringLiteral("访问断停住");
  g_dbgClient->enterStopGate(gate);
}

void DebugBackendClient::onUserMemBpCallback(const void* accessAddress) {
  if (!g_dbgClient) return;
  MemKind kind = MemKind::Write;
  QString cond;
  quint64 hit = 0;
  bool enabled = true;
  if (accessAddress) {
    hit = static_cast<quint64>(reinterpret_cast<uintptr_t>(accessAddress));
    std::lock_guard<std::mutex> lock(g_dbgClient->userBpMu_);
    for (const UserMemBp& bp : g_dbgClient->userMemBps_) {
      if (hit >= bp.base && hit < bp.base + bp.size) {
        kind = bp.kind;
        cond = bp.condition;
        enabled = bp.enabled;
        break;
      }
    }
  }
  if (!enabled) return;
  if (!g_dbgClient->shouldStopOnCondition(cond)) {
    QMetaObject::invokeMethod(
        g_dbgClient, [hit]() {
          if (g_dbgClient) g_dbgClient->logConditionMiss(hit);
        },
        Qt::QueuedConnection);
    return;
  }
  g_dbgClient->noteUserBreakpointHit(hit);
  QString kindTag = QStringLiteral("内存写断");
  if (kind == MemKind::Read) kindTag = QStringLiteral("内存读断");
  else if (kind == MemKind::Execute) kindTag = QStringLiteral("内存执行断");
  QMetaObject::invokeMethod(
      g_dbgClient,
      [hit, cond, kindTag]() {
        if (!g_dbgClient) return;
        if (cond.isEmpty())
          emit g_dbgClient->log(
              QStringLiteral("结论：%1命中 @ 0x%2").arg(kindTag).arg(hit, 0, 16));
        else
          emit g_dbgClient->log(QStringLiteral("结论：%1命中 @ 0x%2 · 条件 %3")
                                   .arg(kindTag)
                                   .arg(hit, 0, 16)
                                   .arg(cond));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(kindTag + QStringLiteral("停住"));
}

void DebugBackendClient::logConditionMiss(quint64 addr) {
  emit log(QStringLiteral("条件为假，穿过 @ 0x%1").arg(addr, 0, 16));
}

void DebugBackendClient::onSystemBreakpoint(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  g_dbgClient->installEntryTlsBreaksIfNeeded();
  g_dbgClient->enterStopGate(QStringLiteral("首停"));
}

void DebugBackendClient::onEntryBreakpoint() {
  if (!g_dbgClient) return;
  QMetaObject::invokeMethod(
      g_dbgClient, []() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：入口停住"));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("入口停住"));
}

void DebugBackendClient::onTlsBreakpoint() {
  if (!g_dbgClient) return;
  QMetaObject::invokeMethod(
      g_dbgClient, []() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：TLS 回调停住"));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("TLS回调停住"));
}

void DebugBackendClient::onAnyDebugEvent(const void* debugEvent) {
  if (!g_dbgClient || !debugEvent) return;
  const auto* ev = static_cast<const DEBUG_EVENT*>(debugEvent);
  if (ev->dwDebugEventCode != EXCEPTION_DEBUG_EVENT) return;
  const EXCEPTION_DEBUG_INFO& ex = ev->u.Exception;
  g_dbgClient->lastExceptionFirstChance_.store(ex.dwFirstChance != 0, std::memory_order_relaxed);
  g_dbgClient->lastExceptionCode_.store(ex.ExceptionRecord.ExceptionCode, std::memory_order_relaxed);
  g_dbgClient->lastExceptionAddress_.store(
      static_cast<quint64>(reinterpret_cast<uintptr_t>(ex.ExceptionRecord.ExceptionAddress)),
      std::memory_order_relaxed);
}

namespace {
bool eventChanceAllows(const DebugBackendClient::ExceptionBreakMode& mode, bool firstChance) {
  return firstChance ? mode.firstChance : mode.secondChance;
}

QString chanceTag(bool firstChance) {
  return firstChance ? QStringLiteral("一次") : QStringLiteral("二次");
}

QString eventOptCustomNote(const DebugBackendClient::DebugEventBreakOptions& opt,
                           quint32 exceptionCode) {
  for (const auto& e : opt.customExceptionEntries) {
    if (e.code != 0 && e.code == exceptionCode) return e.note.trimmed();
  }
  return {};
}

bool eventOptMatchesCustomCode(const DebugBackendClient::DebugEventBreakOptions& opt,
                               quint32 exceptionCode) {
  if (!opt.customException) return false;
  if (!opt.customExceptionEntries.isEmpty()) {
    for (const auto& e : opt.customExceptionEntries) {
      if (e.code != 0 && e.code == exceptionCode) return true;
    }
    return false;
  }
  if (!opt.customExceptionCodes.isEmpty()) {
    for (quint32 c : opt.customExceptionCodes) {
      if (c != 0 && c == exceptionCode) return true;
    }
    return false;
  }
  return opt.customExceptionCode != 0 && opt.customExceptionCode == exceptionCode;
}

bool eventOptHasCustomCodes(const DebugBackendClient::DebugEventBreakOptions& opt) {
  if (!opt.customException || !opt.customChance.any()) return false;
  if (!opt.customExceptionEntries.isEmpty()) {
    for (const auto& e : opt.customExceptionEntries) {
      if (e.code != 0) return true;
    }
    return false;
  }
  if (!opt.customExceptionCodes.isEmpty()) {
    for (quint32 c : opt.customExceptionCodes) {
      if (c != 0) return true;
    }
    return false;
  }
  return opt.customExceptionCode != 0;
}

QString chanceLabel(const DebugBackendClient::ExceptionBreakMode& m) {
  if (m.firstChance && m.secondChance) return QStringLiteral("都");
  if (m.firstChance) return QStringLiteral("一次");
  if (m.secondChance) return QStringLiteral("二次");
  return QStringLiteral("关");
}
}  // namespace

void DebugBackendClient::onExceptionAccessViolation(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  const bool first = g_dbgClient->lastExceptionFirstChance_.load(std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!eventChanceAllows(g_dbgClient->eventBreak_.accessViolation, first)) return;
  }
  const QString tag = chanceTag(first);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [tag]() {
        if (g_dbgClient)
          emit g_dbgClient->log(QStringLiteral("结论：访问冲突停住（%1）").arg(tag));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("访问冲突停住"));
}
void DebugBackendClient::onExceptionIllegalInstruction(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  const bool first = g_dbgClient->lastExceptionFirstChance_.load(std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!eventChanceAllows(g_dbgClient->eventBreak_.illegalInstruction, first)) return;
  }
  const QString tag = chanceTag(first);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [tag]() {
        if (g_dbgClient)
          emit g_dbgClient->log(QStringLiteral("结论：非法指令停住（%1）").arg(tag));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("非法指令停住"));
}
void DebugBackendClient::onExceptionIntDivideByZero(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  const bool first = g_dbgClient->lastExceptionFirstChance_.load(std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!eventChanceAllows(g_dbgClient->eventBreak_.intDivideByZero, first)) return;
  }
  const QString tag = chanceTag(first);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [tag]() {
        if (g_dbgClient)
          emit g_dbgClient->log(QStringLiteral("结论：整数除零停住（%1）").arg(tag));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("整数除零停住"));
}
void DebugBackendClient::onExceptionPrivilegedInstruction(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  const bool first = g_dbgClient->lastExceptionFirstChance_.load(std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!eventChanceAllows(g_dbgClient->eventBreak_.privilegedInstruction, first)) return;
  }
  const QString tag = chanceTag(first);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [tag]() {
        if (g_dbgClient)
          emit g_dbgClient->log(QStringLiteral("结论：特权指令停住（%1）").arg(tag));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("特权指令停住"));
}
void DebugBackendClient::onExceptionPageGuard(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  const bool first = g_dbgClient->lastExceptionFirstChance_.load(std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!eventChanceAllows(g_dbgClient->eventBreak_.pageGuard, first)) return;
  }
  const QString tag = chanceTag(first);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [tag]() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：页守卫停住（%1）").arg(tag));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("页守卫停住"));
}
void DebugBackendClient::onExceptionUnhandled(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  const bool first = g_dbgClient->lastExceptionFirstChance_.load(std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!eventChanceAllows(g_dbgClient->eventBreak_.unhandledException, first)) return;
  }
  const QString tag = chanceTag(first);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [tag]() {
        if (g_dbgClient)
          emit g_dbgClient->log(QStringLiteral("结论：未处理异常停住（%1）").arg(tag));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("未处理异常停住"));
}

void DebugBackendClient::onExceptionEverythingElse(const void* exceptionData) {
  if (!g_dbgClient) return;
  const bool first = g_dbgClient->lastExceptionFirstChance_.load(std::memory_order_relaxed);
  // 自定义码表优先：匹配则闸停；未开「其它异常」则不再当杂项停。
  if (exceptionData) {
    const auto* er = static_cast<const EXCEPTION_RECORD*>(exceptionData);
    DebugEventBreakOptions snap;
    {
      std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
      snap = g_dbgClient->eventBreak_;
    }
    if (eventOptMatchesCustomCode(snap, er->ExceptionCode)) {
      onExceptionCustomCode(exceptionData);
      return;
    }
  }
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!eventChanceAllows(g_dbgClient->eventBreak_.everythingElse, first)) return;
  }
  const QString tag = chanceTag(first);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [tag]() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：其它异常停住（%1）").arg(tag));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("其它异常停住"));
}

void DebugBackendClient::onExceptionCustomCode(const void* exceptionData) {
  if (!g_dbgClient) return;
  const bool first = g_dbgClient->lastExceptionFirstChance_.load(std::memory_order_relaxed);
  DebugEventBreakOptions snap;
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    snap = g_dbgClient->eventBreak_;
  }
  if (!eventOptHasCustomCodes(snap)) return;
  if (!eventChanceAllows(snap.customChance, first)) return;
  quint32 hit = 0;
  if (exceptionData) {
    const auto* er = static_cast<const EXCEPTION_RECORD*>(exceptionData);
    if (!eventOptMatchesCustomCode(snap, er->ExceptionCode)) return;
    hit = er->ExceptionCode;
  } else if (!snap.customExceptionEntries.isEmpty()) {
    hit = snap.customExceptionEntries.first().code;
  } else if (!snap.customExceptionCodes.isEmpty()) {
    hit = snap.customExceptionCodes.first();
  } else {
    hit = snap.customExceptionCode;
  }
  const QString tag = chanceTag(first);
  const QString note = eventOptCustomNote(snap, hit);
  QMetaObject::invokeMethod(
      g_dbgClient,
      [hit, tag, note]() {
        if (!g_dbgClient) return;
        QString line = QStringLiteral("结论：自定义异常停住 0x%1（%2）")
                           .arg(QStringLiteral("%1").arg(hit, 8, 16, QChar(u'0')).toUpper())
                           .arg(tag);
        if (!note.isEmpty()) line += QStringLiteral(" · %1").arg(note);
        emit g_dbgClient->log(line);
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("自定义异常停住"));
}

void DebugBackendClient::installEntryTlsBreaksIfNeeded() {
  DebugEventBreakOptions opt;
  {
    std::lock_guard<std::mutex> lock(eventBreakMu_);
    opt = eventBreak_;
  }
  if (!opt.entryPoint && !opt.tlsCallbacks) return;

  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return;

  HMODULE mainMod = nullptr;
  DWORD needed = 0;
  if (!EnumProcessModules(pi->hProcess, &mainMod, sizeof(mainMod), &needed) || !mainMod) return;
  const quint64 mainBase = reinterpret_cast<quintptr>(mainMod);

  if (opt.entryPoint) {
    quint64 entry = 0;
    QString label;
    QString err;
    if (buildEntryAddr(mainBase, &entry, &label, &err) && entry != 0) {
      SetBPX(static_cast<ULONG_PTR>(entry), UE_SINGLESHOOT, &DebugBackendClient::onEntryBreakpoint);
      QMetaObject::invokeMethod(
          this,
          [entry]() {
            if (g_dbgClient)
              emit g_dbgClient->log(
                  QStringLiteral("已下入口单次断 @ 0x%1").arg(entry, 0, 16).toUpper());
          },
          Qt::QueuedConnection);
    }
  }
  if (opt.tlsCallbacks) {
    QStringList rows;
    QVector<quint64> addrs;
    QString err;
    if (buildTlsCallbackRows(mainBase, &rows, &addrs, &err) && !addrs.isEmpty()) {
      for (quint64 a : addrs) {
        if (a == 0) continue;
        SetBPX(static_cast<ULONG_PTR>(a), UE_SINGLESHOOT, &DebugBackendClient::onTlsBreakpoint);
      }
      const int n = addrs.size();
      QMetaObject::invokeMethod(
          this,
          [n]() {
            if (g_dbgClient)
              emit g_dbgClient->log(QStringLiteral("已下 TLS 回调单次断 ×%1").arg(n));
          },
          Qt::QueuedConnection);
    }
  }
}

void DebugBackendClient::onDebugEventLoadDll(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!g_dbgClient->eventBreak_.dllLoad) return;
  }
  QMetaObject::invokeMethod(
      g_dbgClient, []() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：DLL 装载停住"));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("DLL装载停住"));
}

void DebugBackendClient::onDebugEventUnloadDll(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!g_dbgClient->eventBreak_.dllUnload) return;
  }
  QMetaObject::invokeMethod(
      g_dbgClient, []() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：DLL 卸载停住"));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("DLL卸载停住"));
}

void DebugBackendClient::onDebugEventCreateThread(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!g_dbgClient->eventBreak_.threadCreate) return;
  }
  QMetaObject::invokeMethod(
      g_dbgClient, []() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：线程创建停住"));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("线程创建停住"));
}

void DebugBackendClient::onDebugEventExitThread(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!g_dbgClient->eventBreak_.threadExit) return;
  }
  QMetaObject::invokeMethod(
      g_dbgClient, []() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：线程退出停住"));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("线程退出停住"));
}

void DebugBackendClient::onDebugEventOutputDebugString(const void* /*exceptionData*/) {
  if (!g_dbgClient) return;
  {
    std::lock_guard<std::mutex> lock(g_dbgClient->eventBreakMu_);
    if (!g_dbgClient->eventBreak_.outputDebugString) return;
  }
  QMetaObject::invokeMethod(
      g_dbgClient, []() {
        if (g_dbgClient) emit g_dbgClient->log(QStringLiteral("结论：调试字符串停住"));
      },
      Qt::QueuedConnection);
  g_dbgClient->enterStopGate(QStringLiteral("调试字符串停住"));
}

void DebugBackendClient::applyDebugEventHandlers() {
  DebugEventBreakOptions opt;
  {
    std::lock_guard<std::mutex> lock(eventBreakMu_);
    opt = eventBreak_;
  }
  // G-BP-CHANCE：先记 dwFirstChance，再派各异常 CH
  SetCustomHandler(UE_CH_DEBUGEVENT, &DebugBackendClient::onAnyDebugEvent);
  SetCustomHandler(UE_CH_LOADDLL, opt.dllLoad ? &DebugBackendClient::onDebugEventLoadDll : nullptr);
  SetCustomHandler(UE_CH_UNLOADDLL,
                   opt.dllUnload ? &DebugBackendClient::onDebugEventUnloadDll : nullptr);
  SetCustomHandler(UE_CH_CREATETHREAD,
                   opt.threadCreate ? &DebugBackendClient::onDebugEventCreateThread : nullptr);
  SetCustomHandler(UE_CH_EXITTHREAD,
                   opt.threadExit ? &DebugBackendClient::onDebugEventExitThread : nullptr);
  SetCustomHandler(UE_CH_OUTPUTDEBUGSTRING,
                   opt.outputDebugString ? &DebugBackendClient::onDebugEventOutputDebugString
                                         : nullptr);
  SetCustomHandler(UE_CH_ACCESSVIOLATION,
                   opt.accessViolation.any() ? &DebugBackendClient::onExceptionAccessViolation
                                             : nullptr);
  SetCustomHandler(UE_CH_ILLEGALINSTRUCTION,
                   opt.illegalInstruction.any() ? &DebugBackendClient::onExceptionIllegalInstruction
                                                : nullptr);
  SetCustomHandler(UE_CH_INTEGERDEVIDEBYZERO,
                   opt.intDivideByZero.any() ? &DebugBackendClient::onExceptionIntDivideByZero
                                             : nullptr);
  SetCustomHandler(
      UE_CH_PRIVILEGEDINSTRUCTION,
      opt.privilegedInstruction.any() ? &DebugBackendClient::onExceptionPrivilegedInstruction
                                      : nullptr);
  SetCustomHandler(UE_CH_PAGEGUARD,
                   opt.pageGuard.any() ? &DebugBackendClient::onExceptionPageGuard : nullptr);
  SetCustomHandler(UE_CH_UNHANDLEDEXCEPTION,
                   opt.unhandledException.any() ? &DebugBackendClient::onExceptionUnhandled
                                                : nullptr);
  // 自定义码表也挂 EVERYTHINGELSE；处理函数内再分「自定义 / 其它」。
  const bool needElse = opt.everythingElse.any() || eventOptHasCustomCodes(opt);
  SetCustomHandler(UE_CH_EVERYTHINGELSE,
                   needElse ? &DebugBackendClient::onExceptionEverythingElse : nullptr);
}

void DebugBackendClient::clearDebugEventHandlers() {
  SetCustomHandler(UE_CH_DEBUGEVENT, nullptr);
  SetCustomHandler(UE_CH_LOADDLL, nullptr);
  SetCustomHandler(UE_CH_UNLOADDLL, nullptr);
  SetCustomHandler(UE_CH_CREATETHREAD, nullptr);
  SetCustomHandler(UE_CH_EXITTHREAD, nullptr);
  SetCustomHandler(UE_CH_OUTPUTDEBUGSTRING, nullptr);
  SetCustomHandler(UE_CH_ACCESSVIOLATION, nullptr);
  SetCustomHandler(UE_CH_ILLEGALINSTRUCTION, nullptr);
  SetCustomHandler(UE_CH_INTEGERDEVIDEBYZERO, nullptr);
  SetCustomHandler(UE_CH_PRIVILEGEDINSTRUCTION, nullptr);
  SetCustomHandler(UE_CH_PAGEGUARD, nullptr);
  SetCustomHandler(UE_CH_UNHANDLEDEXCEPTION, nullptr);
  SetCustomHandler(UE_CH_EVERYTHINGELSE, nullptr);
}

void DebugBackendClient::setDebugEventBreakOptions(const DebugEventBreakOptions& opt) {
  {
    std::lock_guard<std::mutex> lock(eventBreakMu_);
    eventBreak_ = opt;
  }
  if (debugging_.load()) applyDebugEventHandlers();
  const auto onOff = [](bool v) { return v ? QStringLiteral("开") : QStringLiteral("关"); };
  emit log(QStringLiteral("调试事件：DLL装=%1 卸=%2 线程建=%3 退=%4 ODS=%5 入口=%6 TLS=%7")
               .arg(onOff(opt.dllLoad), onOff(opt.dllUnload), onOff(opt.threadCreate),
                    onOff(opt.threadExit), onOff(opt.outputDebugString), onOff(opt.entryPoint),
                    onOff(opt.tlsCallbacks)));
  QString customDesc = QStringLiteral("关");
  if (opt.customException && opt.customChance.any()) {
    QStringList parts;
    if (!opt.customExceptionEntries.isEmpty()) {
      for (const auto& e : opt.customExceptionEntries) {
        if (e.code == 0) continue;
        QString one = QStringLiteral("0x%1").arg(e.code, 8, 16, QChar(u'0')).toUpper();
        if (!e.note.trimmed().isEmpty()) one += QLatin1Char('=') + e.note.trimmed();
        parts << one;
      }
    } else if (!opt.customExceptionCodes.isEmpty()) {
      for (quint32 c : opt.customExceptionCodes) {
        if (c == 0) continue;
        parts << QStringLiteral("0x%1").arg(c, 8, 16, QChar(u'0')).toUpper();
      }
    } else if (opt.customExceptionCode != 0) {
      parts << QStringLiteral("0x%1")
                   .arg(opt.customExceptionCode, 8, 16, QChar(u'0'))
                   .toUpper();
    }
    customDesc = parts.isEmpty() ? chanceLabel(opt.customChance)
                                 : (parts.join(QLatin1Char(',')) + QLatin1Char('/') +
                                    chanceLabel(opt.customChance));
  }
  emit log(QStringLiteral("异常过滤：AV=%1 非法=%2 除零=%3 特权=%4 守卫=%5 未处理=%6 其它=%7 自定义=%8")
               .arg(chanceLabel(opt.accessViolation), chanceLabel(opt.illegalInstruction),
                    chanceLabel(opt.intDivideByZero), chanceLabel(opt.privilegedInstruction),
                    chanceLabel(opt.pageGuard), chanceLabel(opt.unhandledException),
                    chanceLabel(opt.everythingElse), customDesc));
}

DebugBackendClient::DebugEventBreakOptions DebugBackendClient::debugEventBreakOptions() const {
  std::lock_guard<std::mutex> lock(eventBreakMu_);
  return eventBreak_;
}

void DebugBackendClient::finishDebugWorker(bool ok, bool targetAliveHint) {
  QMetaObject::invokeMethod(
      this,
      [this, ok, targetAliveHint]() {
        debugging_.store(false);
        atGate_.store(false);
        softPaused_.store(false);
        pathAutoSteps_.store(0);
        runToAddr_.store(0);
        runToTemp_.store(false);
        runToLanded_.store(false);
        runToKind_.store(0);
        const bool wasInit = initSession_.load();
        initSession_.store(false);
        clearUserBreakpoints();
        clearSessionFunctions();
        clearDebugEventHandlers();
        SetCustomHandler(UE_CH_SYSTEMBREAKPOINT, nullptr);
        if (g_dbgClient == this) g_dbgClient = nullptr;
        if (!ok) {
          emit debugFailed(wasInit ? QStringLiteral(
                               "InitDebugW/DebugLoop 失败（路径无效 / 权限 / 目标立即退出）")
                                   : QStringLiteral(
                                         "AttachDebugger 失败（可能已在被调试 / 权限不足 / "
                                         "目标已退）"));
          emit debugEnded(true);
          return;
        }
        emit log(QStringLiteral("调试循环结束（%1）")
                     .arg(wasInit ? QStringLiteral("Init") : QStringLiteral("Attach")));
        const bool alive = preferAliveOnEnd_.load() || targetAliveHint;
        emit debugEnded(/*targetAlive=*/alive);
      },
      Qt::QueuedConnection);
}

namespace {
// 窗首对齐：若 start 落在某条指令中间，回退到该指令头（最多看前 15 字节）
quint64 alignDisasmStartHp(HANDLE hProcess, quint64 start, int bits, QString* noteOut) {
  if (!hProcess || start == 0 || bits == 0) return start;
  const quint64 back = (start > 15) ? 15 : (start - 0);
  if (back == 0) return start;
  unsigned char probe[48] = {};
  SIZE_T got = 0;
  const quint64 base = start - back;
  if (!MemoryReadSafe(hProcess, reinterpret_cast<LPVOID>(base), probe, sizeof(probe), &got) ||
      got <= back)
    return start;
  Zydis zy(bits == 64);
  // 已是指令头则不动
  if (zy.Disassemble(start, probe + back, got - back) && zy.Size() > 0) return start;
  // 找「包含 start」的指令头
  for (quint64 c = base; c < start; ++c) {
    const size_t off = static_cast<size_t>(c - base);
    if (off >= got) break;
    if (!zy.Disassemble(c, probe + off, got - off) || zy.Size() == 0) continue;
    const quint64 end = c + zy.Size();
    if (c < start && start < end) {
      if (noteOut)
        *noteOut = QStringLiteral("; 落点在指令中，已对齐到 0x%1（原 0x%2）")
                       .arg(fmtHex(c))
                       .arg(fmtHex(start));
      return c;
    }
  }
  // 找能线性解到 start 边界的更早起点（流对齐）
  for (quint64 c = base; c < start; ++c) {
    size_t o = static_cast<size_t>(c - base);
    quint64 a = c;
    for (int n = 0; n < 16 && o < got; ++n) {
      if (!zy.Disassemble(a, probe + o, got - o) || zy.Size() == 0) break;
      if (a == start) {
        if (noteOut)
          *noteOut = QStringLiteral("; 已按指令流对齐到 0x%1").arg(fmtHex(start));
        return start;
      }
      if (a > start) break;
      o += zy.Size();
      a += zy.Size();
    }
  }
  return start;
}

bool disassembleWindowHp(quintptr hProcess, quint64 start, int maxInstr, QStringList* out) {
  if (!out) return false;
  out->clear();
  if (!hProcess || start == 0 || maxInstr < 1) {
    out->append(QStringLiteral("; 无有效反汇窗口"));
    return false;
  }
  const int bits = processCodeBits(reinterpret_cast<HANDLE>(hProcess));
  if (bits == 0) {
    out->append(QStringLiteral("看不出是 32 位还是 64 位"));
    return false;
  }
  QString alignNote;
  const quint64 aligned =
      alignDisasmStartHp(reinterpret_cast<HANDLE>(hProcess), start, bits, &alignNote);
  if (!alignNote.isEmpty()) out->append(alignNote);

  // 页越大读越多；x86 单条 ≤15B，给余量
  const size_t kReadBytes = static_cast<size_t>(maxInstr) * 16u + 64u;
  std::vector<unsigned char> mem(kReadBytes, 0);
  SIZE_T got = 0;
  if (!MemoryReadSafe(reinterpret_cast<HANDLE>(hProcess), reinterpret_cast<LPVOID>(aligned),
                      mem.data(), mem.size(), &got) ||
      got < 1) {
    out->append(QStringLiteral("; MemoryReadSafe 失败 @ 0x%1").arg(fmtHex(aligned)));
    return false;
  }
  Zydis zy(bits == 64);
  quint64 addr = aligned;
  size_t offset = 0;
  auto hexByte = [](unsigned char b) {
    return QStringLiteral("%1").arg(b, 2, 16, QLatin1Char('0')).toUpper();
  };
  while (static_cast<int>(out->size()) < maxInstr && offset < got) {
    // 非法/截断：db 合并一行 + 向前最多 15B 再对齐，勿整窗停死
    if (!zy.Disassemble(addr, mem.data() + offset, got - offset) || zy.Size() == 0) {
      size_t synced = 0;
      constexpr size_t kMaxSkip = 15;
      for (size_t skip = 1; skip <= kMaxSkip && offset + skip < got; ++skip) {
        if (zy.Disassemble(addr + skip, mem.data() + offset + skip, got - offset - skip) &&
            zy.Size() > 0) {
          synced = skip;
          break;
        }
      }
      const size_t dumpN = synced > 0 ? synced : 1;
      QString bytes;
      for (size_t s = 0; s < dumpN && offset + s < got; ++s) {
        if (s) bytes += QLatin1Char(' ');
        bytes += hexByte(mem[offset + s]);
      }
      out->append(QStringLiteral("%1  db %2  ; 解不出指令（已跳过 %3 字节）")
                      .arg(fmtHex(addr, 16))
                      .arg(bytes)
                      .arg(dumpN));
      offset += dumpN;
      addr += dumpN;
      continue;
    }
    QString edge;
    if (zy.IsJump() || zy.IsCall() || zy.IsLoop()) {
      const quint64 dest = zy.BranchDestination();
      if (dest)
        edge = QStringLiteral("  → 0x%1").arg(fmtHex(dest));
      else
        edge = QStringLiteral("  → ?");
    }
    out->append(QStringLiteral("%1  %2%3")
                    .arg(fmtHex(addr, 16))
                    .arg(QString::fromStdString(zy.InstructionText()))
                    .arg(edge));
    const auto sz = zy.Size();
    if (sz == 0) {
      offset += 1;
      addr += 1;
      continue;
    }
    offset += sz;
    addr += sz;
  }
  return !out->isEmpty();
}

bool instrSizeAt(quintptr hProcess, quint64 addr, unsigned* sizeOut) {
  if (!hProcess || addr == 0 || !sizeOut) return false;
  unsigned char buf[32] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(reinterpret_cast<HANDLE>(hProcess), reinterpret_cast<LPVOID>(addr), buf,
                      sizeof(buf), &got) ||
      got < 1)
    return false;
  const int bits = processCodeBits(reinterpret_cast<HANDLE>(hProcess));
  if (bits == 0) return false;
  Zydis zy(bits == 64);
  if (!zy.Disassemble(addr, buf, got) || zy.Size() == 0) return false;
  *sizeOut = static_cast<unsigned>(zy.Size());
  return true;
}
}  // namespace

QStringList DebugBackendClient::buildDisasm(quintptr hProcess, quint64 cip) const {
  // 首窗/跟跳：上 512 + 自目标起 1024（有意加厚；仍非 NovusDbg 整模块虚拟表）
  // 滚近边再各续 512（见 MainWindow extend）。任意跳转先预载上下，避免无上文。
  constexpr int kBefore = 512;
  constexpr int kAt = 1024;
  QStringList lines;
  QStringList before;
  QString beforeErr;
  disassembleBefore(cip, kBefore, &before, &beforeErr);
  QStringList atCip;
  if (!disassembleWindowHp(hProcess, cip, kAt, &atCip)) {
    if (atCip.isEmpty()) atCip << QStringLiteral("; 无有效 CIP");
  }
  lines = before;
  lines.append(atCip);
  if (!lines.isEmpty() && !lines.first().startsWith(QLatin1Char(';')))
    annotateDisasmLines(&lines, cip);
  return lines;
}



void DebugBackendClient::setPdbSearchPath(const QString& path) {
  pdbSearchPath_ = path.trimmed();
}

namespace {
bool nlEnsureSym(HANDLE hProcess, const QString& searchPath) {
  if (!hProcess) return false;
  // 行号 / 导出名 / 延迟加载；invade 拉已载模块
  SymSetOptions(SymGetOptions() | SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS |
                SYMOPT_INCLUDE_32BIT_MODULES | SYMOPT_AUTO_PUBLICS);
  // Idempotent-ish: SymInitialize is safe to call; ignore already-init failures.
  SymInitialize(hProcess, nullptr, TRUE);
  if (!searchPath.isEmpty()) {
    const std::wstring w = searchPath.toStdWString();
    SymSetSearchPathW(hProcess, w.c_str());
  }
  return true;
}

/** Source 失败面：模块茎 / 全路径 / 基址 / RVA（无 PDB 也能定位）。 */
bool moduleLocateAt(HANDLE hProcess, quint64 addr, QString* shortName, QString* fullPath,
                    quint64* baseOut, quint64* rvaOut) {
  if (shortName) shortName->clear();
  if (fullPath) fullPath->clear();
  if (baseOut) *baseOut = 0;
  if (rvaOut) *rvaOut = 0;
  if (!hProcess || addr == 0) return false;
  auto scan = [&](HMODULE* mods, unsigned count) -> bool {
    for (unsigned i = 0; i < count; ++i) {
      MODULEINFO mi{};
      if (!GetModuleInformation(hProcess, mods[i], &mi, sizeof(mi))) continue;
      const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
      const quint64 s = static_cast<quint64>(mi.SizeOfImage);
      if (addr < b || addr >= b + s) continue;
      wchar_t path[MAX_PATH] = {};
      if (!GetModuleFileNameExW(hProcess, mods[i], path, MAX_PATH)) continue;
      const QString full = QString::fromWCharArray(path);
      if (fullPath) *fullPath = full;
      const int slashBs = full.lastIndexOf(QLatin1Char(0x5c));
      const int slashFw = full.lastIndexOf(QLatin1Char('/'));
      const int slash = (slashBs > slashFw) ? slashBs : slashFw;
      if (shortName) *shortName = slash >= 0 ? full.mid(slash + 1) : full;
      if (baseOut) *baseOut = b;
      if (rvaOut) *rvaOut = addr - b;
      return true;
    }
    return false;
  };
  HMODULE mods[1024] = {};
  DWORD needed = 0;
  if (EnumProcessModules(hProcess, mods, sizeof(mods), &needed)) {
    unsigned count = needed / sizeof(HMODULE);
    if (count > 1024) count = 1024;
    if (scan(mods, count)) return true;
  }
#if defined(_WIN64)
  HMODULE wowMods[1024] = {};
  DWORD wowNeeded = 0;
  if (EnumProcessModulesEx(hProcess, wowMods, sizeof(wowMods), &wowNeeded, LIST_MODULES_32BIT)) {
    unsigned count = wowNeeded / sizeof(HMODULE);
    if (count > 1024) count = 1024;
    if (scan(wowMods, count)) return true;
  }
#endif
  return false;
}
}  // namespace

QString DebugBackendClient::symbolNameFromAddress(quint64 addr) const {
  if (!debugging_.load() || addr == 0) return {};
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return {};
  nlEnsureSym(pi->hProcess, pdbSearchPath_);
  char buf[sizeof(SYMBOL_INFO) + 512] = {};
  auto* sym = reinterpret_cast<PSYMBOL_INFO>(buf);
  sym->SizeOfStruct = sizeof(SYMBOL_INFO);
  sym->MaxNameLen = 512;
  DWORD64 disp = 0;
  if (!SymFromAddr(pi->hProcess, addr, &disp, sym)) return {};
  QString name = QString::fromLocal8Bit(sym->Name);
  if (disp) name += QStringLiteral("+0x%1").arg(disp, 0, 16);
  return name;
}

QString DebugBackendClient::functionPrototypeAt(quint64 addr) const {
  if (!debugging_.load() || addr == 0) return {};
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return {};
  nlEnsureSym(pi->hProcess, pdbSearchPath_);
  char buf[sizeof(SYMBOL_INFO) + 512] = {};
  auto* sym = reinterpret_cast<PSYMBOL_INFO>(buf);
  sym->SizeOfStruct = sizeof(SYMBOL_INFO);
  sym->MaxNameLen = 512;
  DWORD64 disp = 0;
  if (!SymFromAddr(pi->hProcess, addr, &disp, sym)) return {};
  // 偏移太大不像函数入口，原型意义弱
  if (disp > 0x40) return {};
  const QString fname = QString::fromLocal8Bit(sym->Name).trimmed();
  if (fname.isEmpty()) return {};

  constexpr DWORD kSymTagPointerType = 14;
  constexpr DWORD kSymTagArrayType = 15;
  constexpr DWORD kSymTagData = 7;
  constexpr DWORD kDataIsParam = 1;

  auto sanitize = [](QString s, int maxLen) {
    s = s.trimmed();
    if (s.size() > maxLen) s = s.left(maxLen - 1) + QChar(0x2026);
    return s;
  };
  auto baseTypeLabel = [](DWORD bt, ULONG64 len) -> QString {
    switch (bt) {
      case 1:
        return QStringLiteral("void");
      case 2:
        return QStringLiteral("char");
      case 3:
        return QStringLiteral("wchar");
      case 6:
        return (len == 1)   ? QStringLiteral("i8")
               : (len == 2) ? QStringLiteral("i16")
               : (len == 8) ? QStringLiteral("i64")
                            : QStringLiteral("int");
      case 7:
        return (len == 1)   ? QStringLiteral("u8")
               : (len == 2) ? QStringLiteral("u16")
               : (len == 8) ? QStringLiteral("u64")
                            : QStringLiteral("uint");
      case 8:
        return (len == 4) ? QStringLiteral("float") : QStringLiteral("double");
      case 10:
        return QStringLiteral("bool");
      default:
        return {};
    }
  };
  std::function<QString(DWORD64, DWORD, int)> typeNameOf;
  typeNameOf = [&](DWORD64 modBase, DWORD typeIndex, int depth) -> QString {
    if (!typeIndex || modBase == 0 || depth > 3) return {};
    WCHAR* wname = nullptr;
    if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_SYMNAME, &wname) && wname) {
      QString n = sanitize(QString::fromWCharArray(wname), 20);
      LocalFree(wname);
      if (!n.isEmpty()) return n;
    }
    DWORD tag = 0;
    if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_SYMTAG, &tag)) {
      if (tag == kSymTagPointerType) {
        DWORD pointee = 0;
        if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_TYPE, &pointee) && pointee) {
          const QString inner = typeNameOf(modBase, pointee, depth + 1);
          return inner.isEmpty() ? QStringLiteral("ptr") : (inner + QLatin1Char('*'));
        }
        return QStringLiteral("ptr");
      }
      if (tag == kSymTagArrayType) {
        DWORD count = 0;
        SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_COUNT, &count);
        DWORD elem = 0;
        SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_TYPE, &elem);
        const QString inner = elem ? typeNameOf(modBase, elem, depth + 1) : QString();
        const QString base = inner.isEmpty() ? QStringLiteral("T") : inner;
        return count > 0 ? QStringLiteral("%1[%2]").arg(base).arg(count)
                         : (base + QStringLiteral("[]"));
      }
    }
    DWORD bt = 0;
    ULONG64 len = 0;
    if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_BASETYPE, &bt)) {
      SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_LENGTH, &len);
      return baseTypeLabel(bt, len);
    }
    return {};
  };

  auto collectParams = [&](DWORD64 modBase, DWORD typeOrIndex, QStringList* parts) {
    if (!parts || modBase == 0 || typeOrIndex == 0) return;
    DWORD count = 0;
    if (!SymGetTypeInfo(pi->hProcess, modBase, typeOrIndex, TI_GET_CHILDRENCOUNT, &count) ||
        count == 0)
      return;
    if (count > 32) count = 32;
    const size_t bytes =
        sizeof(TI_FINDCHILDREN_PARAMS) + static_cast<size_t>(count) * sizeof(ULONG);
    std::vector<char> raw(bytes, 0);
    auto* find = reinterpret_cast<TI_FINDCHILDREN_PARAMS*>(raw.data());
    find->Count = count;
    if (!SymGetTypeInfo(pi->hProcess, modBase, typeOrIndex, TI_FINDCHILDREN, find)) return;
    for (DWORD ci = 0; ci < find->Count && parts->size() < 6; ++ci) {
      const DWORD child = find->ChildId[ci];
      DWORD tag = 0;
      if (!SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_SYMTAG, &tag)) continue;
      if (tag != kSymTagData) continue;
      DWORD kind = 0;
      if (!SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_DATAKIND, &kind)) continue;
      if (kind != kDataIsParam) continue;
      QString n;
      WCHAR* wname = nullptr;
      if (SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_SYMNAME, &wname) && wname) {
        n = sanitize(QString::fromWCharArray(wname), 16);
        LocalFree(wname);
      }
      QString ty;
      DWORD tyIdx = 0;
      if (SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_TYPE, &tyIdx) && tyIdx)
        ty = typeNameOf(modBase, tyIdx, 0);
      if (n.isEmpty() && parts->isEmpty() && !ty.isEmpty() &&
          (ty.endsWith(QLatin1Char('*')) || ty == QStringLiteral("ptr")))
        n = QStringLiteral("this");
      if (ty.isEmpty() && n.isEmpty()) continue;
      if (!ty.isEmpty() && !n.isEmpty())
        parts->append(QStringLiteral("%1 %2").arg(ty, n));
      else if (!ty.isEmpty())
        parts->append(ty);
      else
        parts->append(n);
    }
  };

  QStringList params;
  if (sym->TypeIndex != 0) collectParams(sym->ModBase, sym->TypeIndex, &params);
  if (params.isEmpty() && sym->Index != 0) collectParams(sym->ModBase, sym->Index, &params);
  if (params.isEmpty()) {
    // 无类型信息：不硬编假原型，交给符号旁注
    return {};
  }
  QString proto = QStringLiteral("%1(%2)").arg(sanitize(fname, 40), params.join(QStringLiteral(", ")));
  if (proto.size() > 96) proto = proto.left(95) + QChar(0x2026);
  return proto;
}

QString DebugBackendClient::moduleShortNameFromAddress(quint64 addr) const {
  if (!debugging_.load() || addr == 0) return {};
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return {};
  auto nameIn = [](HANDLE h, HMODULE* mods, unsigned count, quint64 want) -> QString {
    for (unsigned i = 0; i < count; ++i) {
      MODULEINFO mi{};
      if (!GetModuleInformation(h, mods[i], &mi, sizeof(mi))) continue;
      const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
      const quint64 s = static_cast<quint64>(mi.SizeOfImage);
      if (want < b || want >= b + s) continue;
      wchar_t path[MAX_PATH] = {};
      if (!GetModuleFileNameExW(h, mods[i], path, MAX_PATH)) return {};
      QString full = QString::fromWCharArray(path);
      const int slashBs = full.lastIndexOf(QLatin1Char(0x5c));
      const int slashFw = full.lastIndexOf(QLatin1Char('/'));
      const int slash = (slashBs > slashFw) ? slashBs : slashFw;
      return slash >= 0 ? full.mid(slash + 1) : full;
    }
    return {};
  };

  HMODULE mods[1024] = {};
  DWORD needed = 0;
  if (EnumProcessModules(pi->hProcess, mods, sizeof(mods), &needed)) {
    unsigned count = needed / sizeof(HMODULE);
    if (count > 1024) count = 1024;
    const QString hit = nameIn(pi->hProcess, mods, count, addr);
    if (!hit.isEmpty()) return hit;
  }
#if defined(_WIN64)
  if (debuggerSeesWow32(pi->hProcess)) {
    HMODULE wowMods[1024] = {};
    DWORD wowNeeded = 0;
    if (EnumProcessModulesEx(pi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                             LIST_MODULES_32BIT)) {
      unsigned count = wowNeeded / sizeof(HMODULE);
      if (count > 1024) count = 1024;
      return nameIn(pi->hProcess, wowMods, count, addr);
    }
  }
#endif
  return {};
}
void DebugBackendClient::annotateDisasmLines(QStringList* rows, quint64 preferCip) const {
  if (!rows || rows->isEmpty() || !debugging_.load()) return;
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  // 性能上限：每窗最多旁注行数 / SymFromAddr 次数（避免大窗卡顿）
  constexpr int kMaxAnnotateRows = 96;
  constexpr int kMaxSymLookups = 48;
  constexpr int kMaxProtoLookups = 16;
  int annotated = 0;
  int symLookups = 0;
  int protoLookups = 0;

  auto looksBranch = [](const QString& line) {
    const QString l = line.toLower();
    return l.contains(QStringLiteral("call")) || l.contains(QStringLiteral("jmp")) ||
           l.contains(QStringLiteral("je ")) || l.contains(QStringLiteral("jne")) ||
           l.contains(QStringLiteral("jz ")) || l.contains(QStringLiteral("jnz")) ||
           l.contains(QStringLiteral("ja ")) || l.contains(QStringLiteral("jb ")) ||
           l.contains(QStringLiteral("jg ")) || l.contains(QStringLiteral("jl ")) ||
           l.contains(QStringLiteral("jae")) || l.contains(QStringLiteral("jbe")) ||
           l.contains(QStringLiteral("jge")) || l.contains(QStringLiteral("jle")) ||
           l.contains(QStringLiteral("jo ")) || l.contains(QStringLiteral("js ")) ||
           l.contains(QStringLiteral("jno")) || l.contains(QStringLiteral("jns"));
  };
  auto looksCall = [](const QString& line) {
    return line.toLower().contains(QStringLiteral("call"));
  };

  auto resolveSym = [&](quint64 a) -> QString {
    if (a == 0 || symLookups >= kMaxSymLookups) return {};
    ++symLookups;
    return symbolNameFromAddress(a);
  };
  auto resolveProto = [&](quint64 a) -> QString {
    if (a == 0 || protoLookups >= kMaxProtoLookups) return {};
    ++protoLookups;
    return functionPrototypeAt(a);
  };

  // 先旁注 CIP 行（对齐 CIP），再扫其余
  QVector<int> order;
  order.reserve(rows->size());
  int cipRow = -1;
  if (preferCip != 0) {
    for (int i = 0; i < rows->size(); ++i) {
      const QString& line = rows->at(i);
      if (line.startsWith(QLatin1Char(';'))) continue;
      const auto m = hx.match(line);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr == preferCip) {
        cipRow = i;
        break;
      }
    }
  }
  if (cipRow >= 0) order.push_back(cipRow);
  for (int i = 0; i < rows->size(); ++i) {
    if (i == cipRow) continue;
    order.push_back(i);
  }

  for (int i : order) {
    if (annotated >= kMaxAnnotateRows) break;
    QString line = rows->at(i);
    if (line.trimmed().isEmpty()) continue;
    if (line.startsWith(QLatin1Char(';'))) continue;
    // 去重：已有中文/分号旁注则跳过（避免叠 ; ;）
    if (line.contains(QStringLiteral("  ; "))) continue;

    const auto m = hx.match(line);
    if (!m.hasMatch()) continue;
    bool ok = false;
    const quint64 addr = m.captured(1).toULongLong(&ok, 16);
    if (!ok || !addr) continue;

    QString note;
    const QString mod = moduleShortLabel(addr);
    if (!mod.isEmpty() && mod != QStringLiteral("?")) note += mod;

    const bool preferSym = (preferCip != 0 && addr == preferCip) || looksBranch(line);
    if (preferSym || annotated < 24) {
      const QString sn = resolveSym(addr);
      if (!sn.isEmpty()) {
        if (!note.isEmpty()) note += QLatin1Char(' ');
        note += sn;
      }
    }

    if (looksBranch(line)) {
      auto it = hx.globalMatch(line);
      QStringList hexs;
      while (it.hasNext()) hexs << it.next().captured(1);
      if (hexs.size() >= 2) {
        bool ok2 = false;
        const quint64 tgt = hexs.at(1).toULongLong(&ok2, 16);
        if (ok2 && tgt) {
          const QString tmod = moduleShortLabel(tgt);
          const QString tsn = resolveSym(tgt);
          QString arrow;
          if (!tmod.isEmpty() && tmod != QStringLiteral("?")) arrow += tmod;
          if (!tsn.isEmpty()) {
            if (!arrow.isEmpty()) arrow += QLatin1Char(' ');
            arrow += tsn;
          }
          if (!arrow.isEmpty()) {
            if (!note.isEmpty()) note += QLatin1Char(' ');
            note += QStringLiteral("->%1").arg(arrow);
          }
          // call 目标：有 PDB 类型时叠函数原型（代码原型备注）
          if (looksCall(line)) {
            const QString proto = resolveProto(tgt);
            if (!proto.isEmpty()) {
              if (!note.isEmpty()) note += QLatin1Char(' ');
              note += proto;
            }
          }
        }
      }
    }

    // CIP 所在行：若是函数入口附近，旁注本函数原型
    if (preferCip != 0 && addr == preferCip) {
      const QString selfProto = resolveProto(addr);
      if (!selfProto.isEmpty() && !note.contains(selfProto)) {
        if (!note.isEmpty()) note += QLatin1Char(' ');
        note += selfProto;
      }
    }

    // 用户笔记（会话）
    {
      QString userNote;
      {
        std::lock_guard<std::mutex> lock(sessionAnnoMu_);
        userNote = sessionNotes_.value(addr);
      }
      if (!userNote.isEmpty()) {
        if (!note.isEmpty()) note += QLatin1Char(' ');
        note += QStringLiteral("// %1").arg(userNote);
      }
    }

    if (note.isEmpty()) continue;
    if (line.contains(note)) continue;
    line += QStringLiteral("  ; %1").arg(note);
    (*rows)[i] = line;
    ++annotated;
  }
}
bool DebugBackendClient::disassembleWindow(quint64 addr, int maxInstr, QStringList* out,
                                           QString* errorOut) const {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (!out) return fail(QStringLiteral("out=null"));
  if (addr == 0) return fail(QStringLiteral("地址为 0"));
  if (maxInstr < 1) maxInstr = 64;
  if (maxInstr > 512) maxInstr = 512;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return fail(QStringLiteral("无进程句柄"));
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(pi->hProcess));
  if (!disassembleWindowHp(hp, addr, maxInstr, out)) {
    return fail(out->isEmpty() ? QStringLiteral("反汇失败") : out->first());
  }
  annotateDisasmLines(out);
  if (errorOut) errorOut->clear();
  return true;
}

bool DebugBackendClient::disassembleAfter(quint64 knownInstrAddr, int maxInstr, QStringList* out,
                                          QString* errorOut) const {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return fail(QStringLiteral("无进程句柄"));
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(pi->hProcess));
  unsigned sz = 0;
  if (!instrSizeAt(hp, knownInstrAddr, &sz)) return fail(QStringLiteral("无法解析当前行长度"));
  return disassembleWindow(knownInstrAddr + sz, maxInstr, out, errorOut);
}

bool DebugBackendClient::disassembleBefore(quint64 firstVisibleAddr, int maxInstr, QStringList* out,
                                           QString* errorOut) const {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (!out) return fail(QStringLiteral("out=null"));
  if (firstVisibleAddr == 0) return fail(QStringLiteral("地址为 0"));
  if (maxInstr < 1) maxInstr = 64;
  if (maxInstr > 512) maxInstr = 512;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return fail(QStringLiteral("无进程句柄"));
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(pi->hProcess));

  auto parseLineAddr = [](const QString& line, quint64* aOut) -> bool {
    if (!aOut) return false;
    *aOut = 0;
    const QString token = line.trimmed().section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
    QString t = token;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
    bool ok = false;
    *aOut = t.toULongLong(&ok, 16);
    return ok && *aOut != 0;
  };

  // x86 向前：多档探测，优先保留「下一条正好接到 firstVisible」的链，避免向上一页不衔接。
  const quint64 probes[] = {256, 512, 1024, 2048, 4096};
  QStringList bestKept;
  bool bestAbuts = false;
  for (quint64 kProbe : probes) {
    const quint64 probe =
        (firstVisibleAddr > kProbe) ? (firstVisibleAddr - kProbe) : 0;
    if (probe == 0 && firstVisibleAddr == 0) continue;
    QStringList all;
    if (!disassembleWindowHp(hp, probe == 0 ? firstVisibleAddr : probe, 768, &all)) continue;
    QStringList kept;
    quint64 last = 0;
    unsigned lastSz = 0;
    for (const QString& line : all) {
      quint64 a = 0;
      if (!parseLineAddr(line, &a)) continue;
      if (a >= firstVisibleAddr) break;
      kept.append(line);
      last = a;
      lastSz = 0;
      instrSizeAt(hp, a, &lastSz);
    }
    if (kept.isEmpty()) continue;
    const bool abuts = last != 0 && lastSz != 0 && (last + lastSz) == firstVisibleAddr;
    if (abuts) {
      bestKept = kept;
      bestAbuts = true;
      break;
    }
    if (!bestAbuts && kept.size() > bestKept.size()) bestKept = kept;
  }
  if (bestKept.isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("无可向前指令");
    return false;
  }
  if (bestKept.size() > maxInstr) bestKept = bestKept.mid(bestKept.size() - maxInstr);
  *out = bestKept;
  if (errorOut) errorOut->clear();
  return true;
}

void DebugBackendClient::clearSessionFunctions() {
  std::lock_guard<std::mutex> lock(sessionFuncMu_);
  sessionFuncs_.clear();
  sessionXrefModBase_ = 0;
  sessionXrefModSize_ = 0;
  sessionXrefIncoming_.clear();
  sessionXrefEdges_ = 0;
  clearSessionAnnotations();
}

void DebugBackendClient::clearSessionAnnotations() {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  sessionNotes_.clear();
  sessionLabels_.clear();
  sessionBookmarks_.clear();
  recentGotos_.clear();
  sessionWatches_.clear();
  sessionPatches_.clear();
}

void DebugBackendClient::sessionPatchLogAppend(const QString& line) {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  SessionPatchRec rec;
  rec.line = line;
  sessionPatches_.append(rec);
  while (sessionPatches_.size() > 500) sessionPatches_.removeFirst();
}

QStringList DebugBackendClient::sessionPatchLogRows() const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  QStringList rows;
  rows.reserve(sessionPatches_.size());
  for (const auto& r : sessionPatches_) {
    QString line = r.line;
    if (r.rolled) line += QStringLiteral("  [已回滚]");
    rows.append(line);
  }
  return rows;
}

bool DebugBackendClient::sessionPatchCanRollbackAt(int index) const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  if (index < 0 || index >= sessionPatches_.size()) return false;
  const auto& r = sessionPatches_.at(index);
  return !r.rolled && r.addr != 0 && !r.before.isEmpty();
}

int DebugBackendClient::sessionPatchLatestRollbackIndexAt(quint64 addr) const {
  if (addr == 0) return -1;
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  for (int i = sessionPatches_.size() - 1; i >= 0; --i) {
    const auto& r = sessionPatches_.at(i);
    if (r.rolled || r.addr != addr || r.before.isEmpty()) continue;
    return i;
  }
  return -1;
}

bool DebugBackendClient::peekStackReturnAddress(quint64* out, QString* errorOut) const {
  if (out) *out = 0;
  if (errorOut) errorOut->clear();
  if (!out) {
    if (errorOut) *errorOut = QStringLiteral("内部：输出空");
    return false;
  }
  QStringList rows;
  QVector<quint64> addrs;
  QString err;
  if (!buildStackSlotRows(&rows, &addrs, &err) || addrs.isEmpty()) {
    if (errorOut) *errorOut = err.isEmpty() ? QStringLiteral("读不到栈顶返回址") : err;
    return false;
  }
  const quint64 ret = addrs.first();
  if (ret == 0) {
    if (errorOut) *errorOut = QStringLiteral("栈顶返回址为 0");
    return false;
  }
  *out = ret;
  return true;
}

bool DebugBackendClient::sessionPatchRollbackAt(int index, QString* errorOut) {
  SessionPatchRec rec;
  {
    std::lock_guard<std::mutex> lock(sessionAnnoMu_);
    if (index < 0 || index >= sessionPatches_.size()) {
      if (errorOut) *errorOut = QStringLiteral("无此补丁行");
      return false;
    }
    rec = sessionPatches_.at(index);
  }
  if (rec.rolled) {
    if (errorOut) *errorOut = QStringLiteral("已回滚过");
    return false;
  }
  if (rec.addr == 0 || rec.before.isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("无原字节可回滚");
    return false;
  }
  QString err;
  if (!writeMemoryBytes(rec.addr, rec.before, &err)) {
    if (errorOut) *errorOut = err.isEmpty() ? QStringLiteral("回滚写失败") : err;
    return false;
  }
  {
    std::lock_guard<std::mutex> lock(sessionAnnoMu_);
    if (index >= 0 && index < sessionPatches_.size()) {
      sessionPatches_[index].rolled = true;
    }
  }
  if (errorOut) errorOut->clear();
  emit log(QStringLiteral("补丁：已回滚 %1 字节 @ 0x%2").arg(rec.before.size()).arg(rec.addr, 0, 16));
  return true;
}

void DebugBackendClient::sessionWatchAdd(quint64 addr) {
  if (addr == 0) return;
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  if (!sessionWatches_.contains(addr)) sessionWatches_.append(addr);
}

void DebugBackendClient::sessionWatchRemove(quint64 addr) {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  sessionWatches_.removeAll(addr);
}

QStringList DebugBackendClient::sessionWatchRows() const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  QStringList rows;
  for (quint64 a : sessionWatches_) rows << QStringLiteral("0x%1").arg(a, 0, 16);
  return rows;
}

QString DebugBackendClient::sessionAnnotationsToJson() const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  QString out = QStringLiteral("{\n  \"notes\": {\n");
  {
    QStringList parts;
    for (auto it = sessionNotes_.constBegin(); it != sessionNotes_.constEnd(); ++it) {
      QString v = it.value();
      v.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
      v.replace(QLatin1Char('"'), QStringLiteral("\\\""));
      parts << QStringLiteral("    \"0x%1\": \"%2\"").arg(it.key(), 0, 16).arg(v);
    }
    out += parts.join(QStringLiteral(",\n"));
  }
  out += QStringLiteral("\n  },\n  \"labels\": {\n");
  {
    QStringList parts;
    for (auto it = sessionLabels_.constBegin(); it != sessionLabels_.constEnd(); ++it) {
      QString v = it.value();
      v.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
      v.replace(QLatin1Char('"'), QStringLiteral("\\\""));
      parts << QStringLiteral("    \"0x%1\": \"%2\"").arg(it.key(), 0, 16).arg(v);
    }
    out += parts.join(QStringLiteral(",\n"));
  }
  out += QStringLiteral("\n  },\n  \"bookmarks\": [");
  {
    QStringList parts;
    for (quint64 a : sessionBookmarks_) parts << QStringLiteral("\"0x%1\"").arg(a, 0, 16);
    out += parts.join(QStringLiteral(", "));
  }
  out += QStringLiteral("],\n  \"watches\": [");
  {
    QStringList parts;
    for (quint64 a : sessionWatches_) parts << QStringLiteral("\"0x%1\"").arg(a, 0, 16);
    out += parts.join(QStringLiteral(", "));
  }
  out += QStringLiteral("]\n}\n");
  return out;
}

bool DebugBackendClient::sessionAnnotationsFromJson(const QString& json, QString* errorOut) {
  if (errorOut) errorOut->clear();
  // R-584：分拣 notes / labels 段；数组 bookmarks / watches
  const QRegularExpression kvRe(
      QStringLiteral("\"(0x[0-9A-Fa-f]+)\"\\s*:\\s*\"([^\"]*)\""),
      QRegularExpression::DotMatchesEverythingOption);
  auto sectionBody = [&json](const QString& key) -> QString {
    const QRegularExpression re(QStringLiteral("\"%1\"\\s*:\\s*\\{").arg(key));
    const auto m = re.match(json);
    if (!m.hasMatch()) return QString();
    int i = m.capturedEnd();
    int depth = 1;
    const int n = json.size();
    while (i < n && depth > 0) {
      const QChar c = json.at(i);
      if (c == QLatin1Char('{'))
        ++depth;
      else if (c == QLatin1Char('}'))
        --depth;
      ++i;
    }
    if (depth != 0) return QString();
    return json.mid(m.capturedEnd(), i - m.capturedEnd() - 1);
  };
  auto ingestKv = [&kvRe](const QString& body, QHash<quint64, QString>* dest, int* count) {
    if (!dest || body.isEmpty()) return;
    auto it = kvRe.globalMatch(body);
    while (it.hasNext()) {
      const auto m = it.next();
      QString hex = m.captured(1);
      if (hex.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) hex = hex.mid(2);
      bool ok = false;
      const quint64 a = hex.toULongLong(&ok, 16);
      if (!ok || a == 0) continue;
      const QString val = m.captured(2);
      if (val.isEmpty()) continue;
      dest->insert(a, val);
      if (count) ++(*count);
    }
  };
  int notes = 0;
  int labels = 0;
  int arrays = 0;
  {
    const QString notesBody = sectionBody(QStringLiteral("notes"));
    const QString labelsBody = sectionBody(QStringLiteral("labels"));
    std::lock_guard<std::mutex> lock(sessionAnnoMu_);
    ingestKv(notesBody, &sessionNotes_, &notes);
    ingestKv(labelsBody, &sessionLabels_, &labels);
    // 无分段时：全文件键值并入 notes（旧薄导入兼容）
    if (notesBody.isEmpty() && labelsBody.isEmpty()) {
      ingestKv(json, &sessionNotes_, &notes);
    }
  }
  const QRegularExpression arrRe(QStringLiteral("\"(bookmarks|watches)\"\\s*:\\s*\\[([^\\]]*)\\]"));
  auto itArr = arrRe.globalMatch(json);
  while (itArr.hasNext()) {
    const auto m = itArr.next();
    const QString kind = m.captured(1);
    const QString body = m.captured(2);
    const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
    auto hit = hx.globalMatch(body);
    std::lock_guard<std::mutex> lock(sessionAnnoMu_);
    while (hit.hasNext()) {
      const auto hm = hit.next();
      bool ok = false;
      const quint64 a = hm.captured(1).toULongLong(&ok, 16);
      if (!ok || a == 0) continue;
      ++arrays;
      if (kind == QStringLiteral("bookmarks")) {
        if (!sessionBookmarks_.contains(a)) sessionBookmarks_.append(a);
      } else {
        if (!sessionWatches_.contains(a)) sessionWatches_.append(a);
      }
    }
  }
  if (notes == 0 && labels == 0 && arrays == 0 && !json.contains(QStringLiteral("0x"))) {
    if (errorOut) *errorOut = QStringLiteral("JSON 未识别到地址项");
    return false;
  }
  return true;
}

void DebugBackendClient::sessionNoteSet(quint64 addr, const QString& text) {
  if (addr == 0) return;
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  const QString t = text.trimmed();
  if (t.isEmpty())
    sessionNotes_.remove(addr);
  else
    sessionNotes_.insert(addr, t);
}

QString DebugBackendClient::sessionNoteGet(quint64 addr) const {
  if (addr == 0) return {};
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  return sessionNotes_.value(addr);
}

QStringList DebugBackendClient::sessionNoteRows() const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  QStringList rows;
  for (auto it = sessionNotes_.constBegin(); it != sessionNotes_.constEnd(); ++it)
    rows << QStringLiteral("0x%1  %2").arg(it.key(), 0, 16).arg(it.value());
  rows.sort();
  return rows;
}

static QString notesPersistPathForTarget(const QString& targetPath) {
  if (targetPath.trimmed().isEmpty()) return {};
  const QByteArray key =
      QCryptographicHash::hash(targetPath.toUtf8().toLower(), QCryptographicHash::Sha1).toHex();
  const QString dir =
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/notes");
  QDir().mkpath(dir);
  return dir + QLatin1Char('/') + QString::fromLatin1(key) + QStringLiteral(".json");
}

void DebugBackendClient::loadPersistedNotesForTarget(const QString& targetPath) {
  const QString path = notesPersistPathForTarget(targetPath);
  if (path.isEmpty()) return;
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
  QString err;
  sessionAnnotationsFromJson(QString::fromUtf8(f.readAll()), &err);
}

void DebugBackendClient::savePersistedNotesForTarget(const QString& targetPath) const {
  const QString path = notesPersistPathForTarget(targetPath);
  if (path.isEmpty()) return;
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) return;
  f.write(sessionAnnotationsToJson().toUtf8());
}

void DebugBackendClient::sessionBookmarkToggle(quint64 addr) {
  if (addr == 0) return;
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  const int idx = sessionBookmarks_.indexOf(addr);
  if (idx >= 0)
    sessionBookmarks_.removeAt(idx);
  else
    sessionBookmarks_.append(addr);
}

bool DebugBackendClient::sessionBookmarkDrop(quint64 addr) {
  if (addr == 0) return false;
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  const int idx = sessionBookmarks_.indexOf(addr);
  if (idx < 0) return false;
  sessionBookmarks_.removeAt(idx);
  return true;
}

bool DebugBackendClient::sessionBookmarkHas(quint64 addr) const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  return sessionBookmarks_.contains(addr);
}

QStringList DebugBackendClient::sessionBookmarkRows() const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  QStringList rows;
  for (quint64 a : sessionBookmarks_) {
    QString lab;
    if (sessionLabels_.contains(a)) lab = QStringLiteral("  [%1]").arg(sessionLabels_.value(a));
    if (sessionNotes_.contains(a)) lab += QStringLiteral("  // %1").arg(sessionNotes_.value(a));
    rows << QStringLiteral("0x%1%2").arg(a, 0, 16).arg(lab);
  }
  return rows;
}

void DebugBackendClient::sessionLabelSet(quint64 addr, const QString& label) {
  if (addr == 0) return;
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  const QString t = label.trimmed();
  if (t.isEmpty())
    sessionLabels_.remove(addr);
  else
    sessionLabels_.insert(addr, t);
}

QStringList DebugBackendClient::sessionLabelRows() const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  QStringList rows;
  for (auto it = sessionLabels_.constBegin(); it != sessionLabels_.constEnd(); ++it)
    rows << QStringLiteral("0x%1  %2").arg(it.key(), 0, 16).arg(it.value());
  rows.sort();
  return rows;
}

void DebugBackendClient::recentGotoPush(quint64 addr) {
  if (addr == 0) return;
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  recentGotos_.removeAll(addr);
  recentGotos_.prepend(addr);
  while (recentGotos_.size() > 32) recentGotos_.removeLast();
}

bool DebugBackendClient::recentGotoDrop(quint64 addr) {
  if (addr == 0) return false;
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  return recentGotos_.removeAll(addr) > 0;
}

QStringList DebugBackendClient::recentGotoRows() const {
  std::lock_guard<std::mutex> lock(sessionAnnoMu_);
  QStringList rows;
  for (quint64 a : recentGotos_) {
    QString lab;
    if (sessionLabels_.contains(a)) lab = QStringLiteral("  [%1]").arg(sessionLabels_.value(a));
    rows << QStringLiteral("0x%1%2").arg(a, 0, 16).arg(lab);
  }
  return rows;
}

int DebugBackendClient::sessionXrefEdgeCount() const {
  std::lock_guard<std::mutex> lock(sessionFuncMu_);
  return sessionXrefEdges_;
}

int DebugBackendClient::fillSessionCodeXrefs(quintptr hProcess, quint64 moduleBase,
                                              quint64 moduleSize) {
  const HANDLE h = reinterpret_cast<HANDLE>(hProcess);
  if (!h || moduleBase == 0 || moduleSize == 0) return 0;
  constexpr quint64 kMaxScan = 8ull * 1024 * 1024;
  constexpr int kMaxEdges = 65536;
  quint64 scanSize = moduleSize > kMaxScan ? kMaxScan : moduleSize;
  QHash<quint64, QStringList> map;
  int edges = 0;
  const int bits = processCodeBits(h);
  if (bits == 0) return 0;
  Zydis zy(bits == 64);
  quint64 addr = moduleBase;
  const quint64 end = moduleBase + scanSize;
  while (addr < end && edges < kMaxEdges) {
    unsigned char buf[MAX_DISASM_BUFFER] = {};
    SIZE_T got = 0;
    if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(addr), buf, sizeof(buf), &got) || got < 1) {
      ++addr;
      continue;
    }
    if (!zy.Disassemble(addr, buf, got) || zy.Size() == 0) {
      ++addr;
      continue;
    }
    if (zy.IsJump() || zy.IsCall() || zy.IsLoop()) {
      const quint64 dest = zy.BranchDestination();
      if (dest != 0) {
        map[dest].append(QStringLiteral("0x%1\t%2")
                             .arg(fmtHex(addr))
                             .arg(QString::fromStdString(zy.InstructionText())));
        ++edges;
      }
    }
    addr += zy.Size();
  }
  {
    std::lock_guard<std::mutex> lock(sessionFuncMu_);
    sessionXrefModBase_ = moduleBase;
    sessionXrefModSize_ = moduleSize;
    sessionXrefIncoming_ = std::move(map);
    sessionXrefEdges_ = edges;
  }
  return edges;
}

bool DebugBackendClient::sessionFunctionGet(quint64 addr, quint64* start, quint64* end) const {
  if (!start || !end || addr == 0) return false;
  std::lock_guard<std::mutex> lock(sessionFuncMu_);
  for (const SessionFunc& f : sessionFuncs_) {
    if (addr >= f.start && addr < f.end) {
      *start = f.start;
      *end = f.end;
      return true;
    }
  }
  return false;
}

void DebugBackendClient::sessionFunctionAdd(quint64 start, quint64 end) const {
  if (start == 0 || end <= start) return;
  constexpr quint64 kMaxFunc = 2ull * 1024 * 1024;
  if (end - start > kMaxFunc) end = start + kMaxFunc;
  std::lock_guard<std::mutex> lock(sessionFuncMu_);
  for (SessionFunc& f : sessionFuncs_) {
    if (start >= f.start && start < f.end) {
      // 已有覆盖：取并集扩窗
      if (end > f.end) f.end = end;
      if (start < f.start) f.start = start;
      return;
    }
  }
  sessionFuncs_.push_back({start, end});
}

bool DebugBackendClient::sessionFunctionIsExclusiveEnd(quint64 addr) const {
  if (addr == 0) return false;
  std::lock_guard<std::mutex> lock(sessionFuncMu_);
  for (const SessionFunc& f : sessionFuncs_) {
    if (f.end == addr && f.end > f.start) return true;
  }
  return false;
}

bool DebugBackendClient::analyzeFunctionAt(quint64 addr, quint64* startOut, quint64* endOut,
                                           QString* howOut, QString* errorOut) {
  if (startOut) *startOut = 0;
  if (endOut) *endOut = 0;
  if (howOut) howOut->clear();
  if (errorOut) errorOut->clear();
  if (addr == 0) {
    if (errorOut) *errorOut = QStringLiteral("这一行没有地址");
    return false;
  }
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("请先进入调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  quint64 start = 0;
  quint64 end = 0;
  QString how;
  if (!resolveFunctionBoundsRemote(reinterpret_cast<quintptr>(pi->hProcess), addr, &start, &end,
                                   &how) ||
      start == 0 || end <= start) {
    if (errorOut)
      *errorOut = how.isEmpty()
                      ? QStringLiteral(
                            "无法解析函数边界（可先「分析当前模块」，或手选多行「记成函数」）")
                      : how;
    return false;
  }
  sessionFunctionAdd(start, end);
  if (startOut) *startOut = start;
  if (endOut) *endOut = end;
  if (howOut) *howOut = how.isEmpty() ? QStringLiteral("已解析") : how;
  return true;
}

bool DebugBackendClient::resolveFunctionBoundsRemote(quintptr hProcess, quint64 addr, quint64* start,
                                                     quint64* end, QString* howOut) const {
  if (!hProcess || !start || !end || addr == 0) return false;
  *start = 0;
  *end = 0;
  if (howOut) howOut->clear();

  if (sessionFunctionGet(addr, start, end)) {
    if (howOut) *howOut = QStringLiteral("会话函数表");
    return true;
  }

  const HANDLE h = reinterpret_cast<HANDLE>(hProcess);

  // 1) 远程 PE .pdata（x64 RUNTIME_FUNCTION）
  HMODULE mods[1024] = {};
  DWORD needed = 0;
  if (EnumProcessModules(h, mods, sizeof(mods), &needed)) {
    const unsigned count = needed / sizeof(HMODULE);
    for (unsigned i = 0; i < count; ++i) {
      MODULEINFO mi{};
      if (!GetModuleInformation(h, mods[i], &mi, sizeof(mi))) continue;
      const quint64 base = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
      const quint64 imgSize = static_cast<quint64>(mi.SizeOfImage);
      if (addr < base || addr >= base + imgSize) continue;

      IMAGE_DOS_HEADER dos{};
      SIZE_T got = 0;
      if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
          got != sizeof(dos) || dos.e_magic != IMAGE_DOS_SIGNATURE)
        break;
      IMAGE_NT_HEADERS64 nth{};
      if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nth, sizeof(nth),
                          &got) ||
          got < sizeof(DWORD) + sizeof(IMAGE_FILE_HEADER) + 2)
        break;
      if (nth.Signature != IMAGE_NT_SIGNATURE) break;
      if (nth.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        // PE32：无同构 .pdata 路径，交给符号
        break;
      }
      const IMAGE_DATA_DIRECTORY& exc =
          nth.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
      if (exc.VirtualAddress == 0 || exc.Size < sizeof(RUNTIME_FUNCTION)) break;
      const quint64 pdata = base + exc.VirtualAddress;
      const DWORD nEnt = exc.Size / sizeof(RUNTIME_FUNCTION);
      const DWORD nMax = nEnt > 65536 ? 65536 : nEnt;
      const quint64 rva = addr - base;
      for (DWORD ei = 0; ei < nMax; ++ei) {
        RUNTIME_FUNCTION rf{};
        if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(pdata + ei * sizeof(RUNTIME_FUNCTION)), &rf,
                            sizeof(rf), &got) ||
            got != sizeof(rf))
          break;
        if (rva >= rf.BeginAddress && rva < rf.EndAddress) {
          *start = base + rf.BeginAddress;
          *end = base + rf.EndAddress;
          sessionFunctionAdd(*start, *end);
          if (howOut) *howOut = QStringLiteral(".pdata");
          return true;
        }
      }
      break;
    }
  }

  // 2) dbghelp 符号 Size
  if (SymInitialize(h, nullptr, TRUE)) {
    char nameBuf[sizeof(SYMBOL_INFO) + 256] = {};
    auto* sym = reinterpret_cast<SYMBOL_INFO*>(nameBuf);
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen = 256;
    DWORD64 disp = 0;
    if (SymFromAddr(h, addr, &disp, sym) && sym->Size > 0 && sym->Address != 0) {
      *start = static_cast<quint64>(sym->Address);
      *end = *start + static_cast<quint64>(sym->Size);
      sessionFunctionAdd(*start, *end);
      if (howOut) *howOut = QStringLiteral("符号Size");
      return true;
    }
  }

  if (howOut)
    *howOut = QStringLiteral("无法解析函数边界（无.pdata/符号Size；完整 N-26 分析库仍后置）");
  return false;
}

int DebugBackendClient::sessionFunctionCount() const {
  std::lock_guard<std::mutex> lock(sessionFuncMu_);
  return static_cast<int>(sessionFuncs_.size());
}

bool DebugBackendClient::analyzeModuleFunctions(quint64 addrInModule, int* addedOut,
                                                int* tableSizeOut, QString* moduleLabelOut,
                                                QString* errorOut, int* xrefEdgesOut) {
  if (addedOut) *addedOut = 0;
  if (tableSizeOut) *tableSizeOut = sessionFunctionCount();
  if (moduleLabelOut) moduleLabelOut->clear();
  if (xrefEdgesOut) *xrefEdgesOut = 0;
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  if (addrInModule == 0) {
    if (errorOut) *errorOut = QStringLiteral("请先选中反汇行（用于定位模块）");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程句柄");
    return false;
  }
  HANDLE h = pi->hProcess;

  HMODULE mods[1024] = {};
  DWORD needed = 0;
  if (!EnumProcessModules(h, mods, sizeof(mods), &needed)) {
    if (errorOut) *errorOut = QStringLiteral("EnumProcessModules 失败");
    return false;
  }
  const unsigned count = needed / sizeof(HMODULE);
  quint64 base = 0;
  quint64 imgSize = 0;
  QString modName;
  bool found = false;
  for (unsigned i = 0; i < count; ++i) {
    MODULEINFO mi{};
    if (!GetModuleInformation(h, mods[i], &mi, sizeof(mi))) continue;
    const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
    const quint64 s = static_cast<quint64>(mi.SizeOfImage);
    if (addrInModule < b || addrInModule >= b + s) continue;
    base = b;
    imgSize = s;
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameExW(h, mods[i], path, MAX_PATH);
    modName = QString::fromWCharArray(path);
    const int slashBs = modName.lastIndexOf(QLatin1Char(0x5c));
    const int slashFw = modName.lastIndexOf(QLatin1Char('/'));
    const int slash = (slashBs > slashFw) ? slashBs : slashFw;
    if (slash >= 0) modName = modName.mid(slash + 1);
    found = true;
    break;
  }
  if (!found) {
    if (errorOut) *errorOut = QStringLiteral("地址不在任一模块映像内");
    return false;
  }
  if (moduleLabelOut)
    *moduleLabelOut = QStringLiteral("%1  0x%2 +0x%3").arg(modName).arg(base, 0, 16).arg(imgSize, 0, 16);

  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      got != sizeof(dos) || dos.e_magic != IMAGE_DOS_SIGNATURE) {
    if (errorOut) *errorOut = QStringLiteral("读 DOS 头失败");
    return false;
  }
  IMAGE_NT_HEADERS64 nth{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nth, sizeof(nth), &got) ||
      got < sizeof(DWORD) + sizeof(IMAGE_FILE_HEADER) + 2 || nth.Signature != IMAGE_NT_SIGNATURE) {
    if (errorOut) *errorOut = QStringLiteral("读 NT 头失败");
    return false;
  }
  if (nth.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
    if (errorOut) *errorOut = QStringLiteral("非 PE32+：无 .pdata 批量分析（可用当前函数单址解析）");
    return false;
  }
  const IMAGE_DATA_DIRECTORY& exc =
      nth.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
  if (exc.VirtualAddress == 0 || exc.Size < sizeof(RUNTIME_FUNCTION)) {
    if (errorOut) *errorOut = QStringLiteral("模块无 Exception Directory / .pdata");
    return false;
  }

  const int before = sessionFunctionCount();
  const quint64 pdata = base + exc.VirtualAddress;
  const DWORD nEnt = exc.Size / sizeof(RUNTIME_FUNCTION);
  constexpr DWORD kMaxEnt = 20000;
  const DWORD nMax = nEnt > kMaxEnt ? kMaxEnt : nEnt;
  int added = 0;
  for (DWORD ei = 0; ei < nMax; ++ei) {
    RUNTIME_FUNCTION rf{};
    if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(pdata + ei * sizeof(RUNTIME_FUNCTION)), &rf,
                        sizeof(rf), &got) ||
        got != sizeof(rf))
      break;
    if (rf.EndAddress <= rf.BeginAddress) continue;
    if (rf.EndAddress > imgSize) continue;
    const quint64 fs = base + rf.BeginAddress;
    const quint64 fe = base + rf.EndAddress;
    sessionFunctionAdd(fs, fe);
    ++added;
  }
  const int after = sessionFunctionCount();
  if (addedOut) *addedOut = after - before;  // 净增（去重后）
  if (tableSizeOut) *tableSizeOut = after;
  if (added == 0 && after == before) {
    if (errorOut) *errorOut = QStringLiteral("未读到有效 RUNTIME_FUNCTION");
    return false;
  }
  // X1：预扫模块内代码入边 → 会话 xref 缓存
  const int edges = fillSessionCodeXrefs(reinterpret_cast<quintptr>(h), base, imgSize);
  if (xrefEdgesOut) *xrefEdgesOut = edges;
  if (errorOut) errorOut->clear();
  return true;
}

bool DebugBackendClient::startAnalyzeModuleFunctions(quint64 addrInModule) {
  bool expected = false;
  if (!xrefJobBusy_.compare_exchange_strong(expected, true)) return false;
  if (!debugging_.load()) {
    xrefJobBusy_.store(false);
    return false;
  }
  std::thread([this, addrInModule]() {
    int added = 0;
    int table = 0;
    int edges = 0;
    QString modLabel;
    QString err;
    const bool ok =
        analyzeModuleFunctions(addrInModule, &added, &table, &modLabel, &err, &edges);
    QMetaObject::invokeMethod(
        this,
        [this, ok, added, table, edges, modLabel, err]() {
          xrefJobBusy_.store(false);
          emit analyzeModuleFinished(ok, added, table, edges, modLabel, err);
        },
        Qt::QueuedConnection);
  }).detach();
  return true;
}

namespace {

bool nlIsPrintableAsciiByte(unsigned char c) {
  return c == '\t' || c == '\n' || c == '\r' || (c >= 0x20 && c < 0x7f);
}

bool nlTryReadAsciiString(HANDLE h, quint64 addr, QString* preview) {
  if (!h || addr < 0x10000 || !preview) return false;
  unsigned char buf[96] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(addr), buf, sizeof(buf), &got) || got < 5)
    return false;
  int len = 0;
  for (; len < static_cast<int>(got) && buf[len] != 0; ++len) {
    if (!nlIsPrintableAsciiByte(buf[len])) return false;
  }
  if (len < 4) return false;  // 门槛：降乱码误判
  if (len >= static_cast<int>(got)) return false;  // 缓冲内无 '\0'
  *preview = QString::fromLatin1(reinterpret_cast<const char*>(buf), len);
  if (preview->size() > 48) *preview = preview->left(48) + QStringLiteral("…");
  return true;
}

bool nlTryReadUtf16LeString(HANDLE h, quint64 addr, QString* preview) {
  if (!h || addr < 0x10000 || !preview) return false;
  unsigned char buf[192] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(addr), buf, sizeof(buf), &got) || got < 10)
    return false;
  const int maxChars = static_cast<int>(got / 2);
  int len = 0;
  for (; len < maxChars; ++len) {
    const quint16 w = static_cast<quint16>(buf[len * 2]) |
                      (static_cast<quint16>(buf[len * 2 + 1]) << 8);
    if (w == 0) break;
    if (w == '\t' || w == '\n' || w == '\r') continue;
    if (w < 0x20 || (w >= 0x7f && w < 0xa0)) return false;
  }
  if (len < 4) return false;
  if (len >= maxChars) return false;
  QString s;
  s.reserve(len);
  for (int i = 0; i < len; ++i) {
    const quint16 w = static_cast<quint16>(buf[i * 2]) |
                      (static_cast<quint16>(buf[i * 2 + 1]) << 8);
    s.append(QChar(w));
  }
  if (s.size() > 48) s = s.left(48) + QStringLiteral("…");
  *preview = s;
  return true;
}

/** 对齐 DbgGetStringAt 子集：址上可读串，或一层指针再读。 */
bool nlTryGetStringAt(HANDLE h, quint64 addr, QString* preview, quint64* strAddrOut) {
  if (!preview || !strAddrOut) return false;
  QString p;
  if (nlTryReadAsciiString(h, addr, &p)) {
    *preview = QStringLiteral("\"%1\"").arg(p);
    *strAddrOut = addr;
    return true;
  }
  if (nlTryReadUtf16LeString(h, addr, &p)) {
    *preview = QStringLiteral("L\"%1\"").arg(p);
    *strAddrOut = addr;
    return true;
  }
  quint64 ptr = 0;
  SIZE_T got = 0;
  if (MemoryReadSafe(h, reinterpret_cast<LPVOID>(addr), &ptr, sizeof(ptr), &got) &&
      got == sizeof(ptr) && ptr >= 0x10000) {
    if (nlTryReadAsciiString(h, ptr, &p)) {
      *preview = QStringLiteral("&\"%1\"").arg(p);
      *strAddrOut = ptr;
      return true;
    }
    if (nlTryReadUtf16LeString(h, ptr, &p)) {
      *preview = QStringLiteral("&L\"%1\"").arg(p);
      *strAddrOut = ptr;
      return true;
    }
  }
  return false;
}

}  // namespace

bool DebugBackendClient::findXrefsTo(quint64 target, int scopeKind, quint64 customStart,
                                     quint64 customSize, QStringList* incomingLines,
                                     QStringList* outgoingLines, QString* scopeLabel,
                                     QString* errorOut, int matchMode) const {
  if (incomingLines) incomingLines->clear();
  if (outgoingLines) outgoingLines->clear();
  if (scopeLabel) scopeLabel->clear();
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  if (target == 0) {
    if (errorOut) *errorOut = QStringLiteral("目标址为 0");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程句柄");
    return false;
  }
  HANDLE h = pi->hProcess;

  struct Range {
    quint64 base = 0;
    quint64 size = 0;
  };
  QVector<Range> ranges;

  auto addRange = [&](quint64 b, quint64 s) {
    if (b == 0 || s == 0) return;
    constexpr quint64 kMaxOne = 8ull * 1024 * 1024;  // 单段上限
    if (s > kMaxOne) s = kMaxOne;
    ranges.push_back({b, s});
  };

  auto moduleLeaf = [](QString path) -> QString {
    const int slashBs = path.lastIndexOf(QLatin1Char(0x5c));
    const int slashFw = path.lastIndexOf(QLatin1Char('/'));
    const int slash = (slashBs > slashFw) ? slashBs : slashFw;
    if (slash >= 0) path = path.mid(slash + 1);
    return path;
  };
  auto isLikelySystemModulePath = [](const QString& path) -> bool {
    const QString p = path.toLower();
    return p.contains(QStringLiteral("\\windows\\system32\\")) ||
           p.contains(QStringLiteral("\\windows\\syswow64\\")) ||
           p.contains(QStringLiteral("\\windows\\winsxs\\")) ||
           p.contains(QStringLiteral("\\windows\\system\\"));
  };

  if (scopeKind == 2) {
    if (customStart == 0 || customSize == 0) {
      if (errorOut) *errorOut = QStringLiteral("自选区 start/size 无效");
      return false;
    }
    addRange(customStart, customSize);
    if (scopeLabel)
      *scopeLabel = QStringLiteral("自选区 0x%1 +0x%2").arg(customStart, 0, 16).arg(customSize, 0, 16);
  } else if (scopeKind == 6) {
    // Fn3：当前函数 — 会话函数表 / 远程 .pdata / 符号 Size（D10 子集，非完整 anal）
    quint64 fs = 0, fe = 0;
    QString how;
    if (!resolveFunctionBoundsRemote(reinterpret_cast<quintptr>(h), target, &fs, &fe, &how) ||
        fe <= fs) {
      if (errorOut)
        *errorOut = how.isEmpty() ? QStringLiteral("无法解析函数边界") : how;
      return false;
    }
    addRange(fs, fe - fs);
    if (scopeLabel)
      *scopeLabel =
          QStringLiteral("当前函数 0x%1..0x%2 · %3").arg(fs, 0, 16).arg(fe, 0, 16).arg(how);
  } else if (scopeKind == 3) {
    // D11 G1：当前页 Region（VirtualQueryEx 含 T 的 COMMIT 区）
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, reinterpret_cast<LPCVOID>(target), &mbi, sizeof(mbi)) == 0 ||
        mbi.State != MEM_COMMIT) {
      if (errorOut) *errorOut = QStringLiteral("当前页 VirtualQuery 失败或非 COMMIT");
      return false;
    }
    const quint64 b = reinterpret_cast<quintptr>(mbi.BaseAddress);
    const quint64 s = static_cast<quint64>(mbi.RegionSize);
    addRange(b, s);
    if (scopeLabel)
      *scopeLabel = QStringLiteral("当前页 0x%1 +0x%2").arg(b, 0, 16).arg(s, 0, 16);
  } else if (scopeKind == 1) {
    MEMORY_BASIC_INFORMATION mbi{};
    quint64 addr = 0;
    int n = 0;
    quint64 total = 0;
    constexpr quint64 kBudget = 16ull * 1024 * 1024;
    while (n < 4096 && total < kBudget) {
      SIZE_T got = VirtualQueryEx(h, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi));
      if (got == 0) break;
      const DWORD p = mbi.Protect & 0xff;
      const bool exec = mbi.State == MEM_COMMIT &&
                       (p == PAGE_EXECUTE || p == PAGE_EXECUTE_READ || p == PAGE_EXECUTE_READWRITE ||
                        p == PAGE_EXECUTE_WRITECOPY);
      if (exec) {
        quint64 sz = static_cast<quint64>(mbi.RegionSize);
        if (total + sz > kBudget) sz = kBudget - total;
        addRange(reinterpret_cast<quintptr>(mbi.BaseAddress), sz);
        total += sz;
        ++n;
      }
      const quint64 next =
          static_cast<quint64>(reinterpret_cast<quintptr>(mbi.BaseAddress)) + mbi.RegionSize;
      if (next <= addr) break;
      addr = next;
    }
    if (scopeLabel) {
      *scopeLabel = QStringLiteral("全部可执行段 · %1 区 · 预算≤16MiB").arg(ranges.size());
      if (matchMode == 3)
        *scopeLabel += QStringLiteral(" · 提示：裸指针更常在数据页（模块/自选区）");
    }
    if (ranges.isEmpty()) {
      if (errorOut) *errorOut = QStringLiteral("无可用可执行段");
      return false;
    }
  } else if (scopeKind == 4 || scopeKind == 5) {
    // D11：4=用户模块（排除系统路径）5=系统模块（F1，仅系统路径）；预算≤16MiB
    const bool wantSystem = (scopeKind == 5);
    HMODULE mods[1024] = {};
    DWORD needed = 0;
    if (!EnumProcessModules(h, mods, sizeof(mods), &needed)) {
      if (errorOut) *errorOut = QStringLiteral("EnumProcessModules 失败");
      return false;
    }
    const unsigned count = needed / sizeof(HMODULE);
    quint64 total = 0;
    constexpr quint64 kBudget = 16ull * 1024 * 1024;
    int kept = 0;
    for (unsigned i = 0; i < count && total < kBudget; ++i) {
      wchar_t pathBuf[MAX_PATH] = {};
      if (!GetModuleFileNameExW(h, mods[i], pathBuf, MAX_PATH)) continue;
      const QString path = QString::fromWCharArray(pathBuf);
      const bool isSys = isLikelySystemModulePath(path);
      if (wantSystem ? !isSys : isSys) continue;
      MODULEINFO mi{};
      if (!GetModuleInformation(h, mods[i], &mi, sizeof(mi))) continue;
      quint64 sz = static_cast<quint64>(mi.SizeOfImage);
      if (total + sz > kBudget) sz = kBudget - total;
      if (sz == 0) break;
      addRange(reinterpret_cast<quintptr>(mi.lpBaseOfDll), sz);
      total += sz;
      ++kept;
    }
    if (scopeLabel)
      *scopeLabel = wantSystem ? QStringLiteral("系统模块 · %1 个 · 预算≤16MiB").arg(kept)
                               : QStringLiteral("用户模块 · %1 个 · 预算≤16MiB").arg(kept);
    if (ranges.isEmpty()) {
      if (errorOut)
        *errorOut = wantSystem ? QStringLiteral("无系统模块可扫") : QStringLiteral("无用户模块可扫");
      return false;
    }
  } else {
    // 当前模块
    HMODULE mods[1024] = {};
    DWORD needed = 0;
    if (!EnumProcessModules(h, mods, sizeof(mods), &needed)) {
      if (errorOut) *errorOut = QStringLiteral("EnumProcessModules 失败");
      return false;
    }
    const unsigned count = needed / sizeof(HMODULE);
    bool found = false;
    for (unsigned i = 0; i < count; ++i) {
      MODULEINFO mi{};
      if (!GetModuleInformation(h, mods[i], &mi, sizeof(mi))) continue;
      const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
      const quint64 s = static_cast<quint64>(mi.SizeOfImage);
      if (target >= b && target < b + s) {
        addRange(b, s);
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameExW(h, mods[i], path, MAX_PATH);
        const QString name = moduleLeaf(QString::fromWCharArray(path));
        if (scopeLabel)
          *scopeLabel = QStringLiteral("当前模块 %1  0x%2 +0x%3")
                            .arg(name)
                            .arg(fmtHex(b))
                            .arg(fmtHex(s));
        found = true;
        break;
      }
    }
    if (!found) {
      if (errorOut) *errorOut = QStringLiteral("目标不在任一模块映像内");
      return false;
    }
  }

  // 出边：解 T 本身
  {
    unsigned char buf[MAX_DISASM_BUFFER] = {};
    SIZE_T got = 0;
    if (MemoryReadSafe(h, reinterpret_cast<LPVOID>(target), buf, sizeof(buf), &got) && got > 0) {
      const int bits = processCodeBits(h);
      if (bits == 0) return false;
      Zydis zy(bits == 64);
      if (zy.Disassemble(target, buf, got)) {
        if (zy.IsJump() || zy.IsCall() || zy.IsLoop()) {
          const quint64 dest = zy.BranchDestination();
          QString line = QStringLiteral("0x%1\t%2")
                             .arg(fmtHex(target))
                             .arg(QString::fromStdString(zy.InstructionText()));
          if (dest == 0)
            line += QStringLiteral("\tindirect");
          else
            line += QStringLiteral("\t→0x%1").arg(fmtHex(dest));
          if (outgoingLines) outgoingLines->append(line);
        } else if (outgoingLines) {
          outgoingLines->append(QStringLiteral("（无出边）"));
        }
      } else if (outgoingLines) {
        outgoingLines->append(QStringLiteral("（出边：反汇失败）"));
      }
    } else if (outgoingLines) {
      outgoingLines->append(QStringLiteral("（出边：读失败）"));
    }
  }

  // X1：代码入边 + 当前模块 → 优先会话 xref 缓存（分析当前模块预扫）
  if (matchMode == 0 && scopeKind == 0) {
    QStringList cached;
    bool useCache = false;
    {
      std::lock_guard<std::mutex> lock(sessionFuncMu_);
      if (sessionXrefModSize_ != 0 && target >= sessionXrefModBase_ &&
          target < sessionXrefModBase_ + sessionXrefModSize_) {
        cached = sessionXrefIncoming_.value(target);
        useCache = true;
      }
    }
    if (useCache) {
      constexpr int kMaxHitsCached = 256;
      if (incomingLines) {
        if (cached.isEmpty()) {
          incomingLines->append(QStringLiteral("（无入边 · 会话缓存）"));
        } else {
          for (int i = 0; i < cached.size() && i < kMaxHitsCached; ++i)
            incomingLines->append(cached.at(i));
        }
      }
      if (scopeLabel) {
        if (!scopeLabel->isEmpty())
          *scopeLabel += QStringLiteral(" · 会话xref缓存");
        else
          *scopeLabel = QStringLiteral("会话xref缓存");
      }
      return true;
    }
  }

  constexpr int kMaxHits = 256;
  int hits = 0;

  // D9c / P1：对齐指针宽字节扫（非反汇）
  if (matchMode == 3) {
    const quint64 ptrSz = static_cast<quint64>(sizeof(void*));
    unsigned char chunk[4096];
    for (const Range& r : ranges) {
      if (hits >= kMaxHits) break;
      const quint64 end = r.base + r.size;
      if (end < r.base + ptrSz) continue;
      quint64 cur = (r.base + ptrSz - 1) & ~(ptrSz - 1);
      while (cur + ptrSz <= end && hits < kMaxHits) {
        const quint64 remain = end - cur;
        const SIZE_T want = static_cast<SIZE_T>(remain > sizeof(chunk) ? sizeof(chunk) : remain);
        SIZE_T got = 0;
        if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(cur), chunk, want, &got) || got < ptrSz) {
          // 读失败：跳过一页对齐步，避免死拧
          const quint64 step = 0x1000ull;
          const quint64 next = (cur + step) & ~(step - 1);
          if (next <= cur) break;
          cur = next;
          continue;
        }
        const quint64 usable = (static_cast<quint64>(got) / ptrSz) * ptrSz;
        for (quint64 off = 0; off + ptrSz <= usable && hits < kMaxHits; off += ptrSz) {
          quint64 v = 0;
          memcpy(&v, chunk + off, static_cast<size_t>(ptrSz));
          if (v != target) continue;
          const quint64 store = cur + off;
          if (store == target) continue;  // 跳过「址上就是自己」
          if (incomingLines) {
            incomingLines->append(
                QStringLiteral("0x%1\t→0x%2").arg(fmtHex(store)).arg(fmtHex(target)));
          }
          ++hits;
        }
        cur += usable;
        if (usable == 0) cur += ptrSz;
      }
    }
    if (incomingLines && incomingLines->isEmpty())
      incomingLines->append(QStringLiteral("（无裸指针 · 本范围内）"));
    return true;
  }

  const int bits = processCodeBits(h);
  if (bits == 0) return false;
  Zydis zy(bits == 64);
  for (const Range& r : ranges) {
    if (hits >= kMaxHits) break;
    quint64 addr = r.base;
    const quint64 end = r.base + r.size;
    while (addr < end && hits < kMaxHits) {
      unsigned char buf[MAX_DISASM_BUFFER] = {};
      SIZE_T got = 0;
      if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(addr), buf, sizeof(buf), &got) || got < 1) {
        ++addr;
        continue;
      }
      if (!zy.Disassemble(addr, buf, got) || zy.Size() == 0) {
        ++addr;
        continue;
      }
      if (matchMode == 2) {
        // D9b / strref：跳过分支；操作数址上可读串 → 命中
        if (zy.IsJump() || zy.IsCall() || zy.IsLoop()) {
          addr += zy.Size();
          continue;
        }
        auto zeroReg = [](ZydisRegister) -> uint64_t { return 0; };
        const uint8_t nops = zy.OpCount();
        bool any = false;
        for (uint8_t oi = 0; oi < nops && hits < kMaxHits; ++oi) {
          const quint64 v = static_cast<quint64>(zy.ResolveOpValue(oi, zeroReg));
          if (v == 0 || v < 0x10000) continue;
          QString preview;
          quint64 strAddr = 0;
          if (!nlTryGetStringAt(h, v, &preview, &strAddr)) continue;
          if (incomingLines) {
            incomingLines->append(
                QStringLiteral("0x%1\t%2\t%3")
                    .arg(fmtHex(addr))
                    .arg(QString::fromStdString(zy.InstructionText()))
                    .arg(preview));
          }
          ++hits;
          any = true;
        }
        (void)any;
        addr += zy.Size();
        continue;
      }

      bool hit = false;
      if (matchMode == 1) {
        auto zeroReg = [](ZydisRegister) -> uint64_t { return 0; };
        const uint8_t nops = zy.OpCount();
        for (uint8_t oi = 0; oi < nops; ++oi) {
          const quint64 v = static_cast<quint64>(zy.ResolveOpValue(oi, zeroReg));
          if (v == target) {
            hit = true;
            break;
          }
        }
      } else {
        if (zy.IsJump() || zy.IsCall() || zy.IsLoop()) {
          const quint64 dest = zy.BranchDestination();
          if (dest != 0 && dest == target) hit = true;
        }
      }
      if (hit) {
        if (incomingLines) {
          incomingLines->append(QStringLiteral("0x%1\t%2")
                                    .arg(fmtHex(addr))
                                    .arg(QString::fromStdString(zy.InstructionText())));
        }
        ++hits;
      }
      addr += zy.Size();
    }
  }
  if (incomingLines && incomingLines->isEmpty()) {
    if (matchMode == 2)
      incomingLines->append(QStringLiteral("（无字符串引用 · 本范围内）"));
    else if (matchMode == 1)
      incomingLines->append(QStringLiteral("（无数据引用 · 本范围内）"));
    else
      incomingLines->append(QStringLiteral("（无入边 · 本范围内）"));
  }
  return true;
}

bool DebugBackendClient::startFindXrefsTo(quint64 target, int scopeKind, quint64 customStart,
                                         quint64 customSize, int matchMode) {
  bool expected = false;
  if (!xrefJobBusy_.compare_exchange_strong(expected, true)) return false;
  if (!debugging_.load()) {
    xrefJobBusy_.store(false);
    return false;
  }
  std::thread([this, target, scopeKind, customStart, customSize, matchMode]() {
    QStringList incoming;
    QStringList outgoing;
    QString scope;
    QString err;
    const bool ok = findXrefsTo(target, scopeKind, customStart, customSize, &incoming, &outgoing,
                                &scope, &err, matchMode);
    QMetaObject::invokeMethod(
        this,
        [this, ok, target, matchMode, incoming, outgoing, scope, err]() {
          xrefJobBusy_.store(false);
          emit xrefFindFinished(ok, target, matchMode, incoming, outgoing, scope, err);
        },
        Qt::QueuedConnection);
  }).detach();
  return true;
}

namespace {
quint64 threadTebBase(HANDLE th) {
  if (!th) return 0;
  using NtQueryInformationThread_t = LONG(NTAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
  const auto nt = reinterpret_cast<NtQueryInformationThread_t>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread"));
  if (!nt) return 0;
  struct Info {
    LONG exitStatus;
    PVOID teb;
    PVOID uniqueProcess;
    PVOID uniqueThread;
    ULONG_PTR affinity;
    LONG priority;
    LONG basePriority;
  } info{};
  if (nt(th, 0, &info, sizeof(info), nullptr) < 0 || !info.teb) return 0;
  return reinterpret_cast<quint64>(info.teb);
}

QString segTypeName(const LDT_ENTRY& entry) {
  const DWORD type = entry.HighWord.Bits.Type;
  if ((type & 0x10) == 0) {
    switch (type & 0x0F) {
      case 0x2:
        return QStringLiteral("LDT");
      case 0x9:
      case 0xB:
        return QStringLiteral("TSS");
      case 0xC:
        return QStringLiteral("调用门");
      case 0xE:
        return QStringLiteral("中断门");
      case 0xF:
        return QStringLiteral("陷阱门");
      default:
        return QStringLiteral("系统");
    }
  }
  if ((type & 0x08) != 0) {
    if (entry.HighWord.Bits.Reserved_0) return QStringLiteral("代码64");
    return QStringLiteral("代码");
  }
  return QStringLiteral("数据");
}

quint64 segBaseOf(const LDT_ENTRY& entry) {
  return static_cast<quint64>(entry.BaseLow) |
         (static_cast<quint64>(entry.HighWord.Bytes.BaseMid) << 16) |
         (static_cast<quint64>(entry.HighWord.Bytes.BaseHi) << 24);
}

quint64 segLimitOf(const LDT_ENTRY& entry) {
  quint64 limit = entry.LimitLow |
                  (static_cast<quint64>(entry.HighWord.Bits.LimitHi) << 16);
  if (entry.HighWord.Bits.Granularity) limit = (limit << 12) | 0xFFF;
  return limit;
}

QString formatSegFields(const QString& name, DWORD sel, quint64 base, quint64 limit,
                        const QString& type, int dpl) {
  return QStringLiteral("%1 %2  base %3  limit %4  %5  DPL %6")
      .arg(name)
      .arg(fmtHex(sel & 0xFFFF))
      .arg(fmtHex(base, 16))
      .arg(fmtHex(limit))
      .arg(type)
      .arg(dpl);
}

QString formatSegLine(HANDLE th, const QString& name, DWORD sel) {
  sel &= 0xFFFF;
  if (sel == 0) return QStringLiteral("%1 0  空选择子").arg(name);

  LDT_ENTRY entry{};
  bool got = th && GetThreadSelectorEntry(th, sel, &entry);
  if (!got && th) {
    using Wow64Get_t = BOOL(WINAPI*)(HANDLE, DWORD, PWOW64_LDT_ENTRY);
    const auto wow = reinterpret_cast<Wow64Get_t>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "Wow64GetThreadSelectorEntry"));
    if (wow) {
      WOW64_LDT_ENTRY wowEntry{};
      if (wow(th, sel, &wowEntry) && sizeof(wowEntry) == sizeof(entry)) {
        std::memcpy(&entry, &wowEntry, sizeof(entry));
        got = true;
      }
    }
  }
  if (got) {
    if (!entry.HighWord.Bits.Pres)
      return QStringLiteral("%1 %2  不可读").arg(name).arg(fmtHex(sel));
    quint64 base = segBaseOf(entry);
    if (name == QLatin1String("GS") && base == 0) {
      const quint64 teb = threadTebBase(th);
      if (teb != 0) base = teb;
    }
    return formatSegFields(name, sel, base, segLimitOf(entry), segTypeName(entry),
                           static_cast<int>(entry.HighWord.Bits.Dpl));
  }

#ifdef _WIN64
  QString type;
  if (sel == 0x33)
    type = QStringLiteral("代码64");
  else if (sel == 0x23)
    type = QStringLiteral("代码");
  else if (sel == 0x2B)
    type = QStringLiteral("数据");
  else
    return QStringLiteral("%1 %2  不可读").arg(name).arg(fmtHex(sel));
  quint64 base = 0;
  if (name == QLatin1String("GS")) base = threadTebBase(th);
  return formatSegFields(name, sel, base, 0xFFFFFFFFULL, type, static_cast<int>(sel & 3));
#else
  return QStringLiteral("%1 %2  不可读").arg(name).arg(fmtHex(sel));
#endif
}

QString formatFlagsBitsLine(quint64 flags);

QString formatWow64Regs(const WOW64_CONTEXT& w, HANDLE th) {
  // 逐行拼接：避免 QString %10 与 %1 互相吞（Qt 已知坑），且十六进制一律大写
  QStringList lines;
  lines << QStringLiteral("EIP %1").arg(fmtHex(w.Eip, 8));
  lines << QStringLiteral("ESP %1").arg(fmtHex(w.Esp, 8));
  lines << QStringLiteral("EAX %1").arg(fmtHex(w.Eax, 8));
  lines << QStringLiteral("EBX %1").arg(fmtHex(w.Ebx, 8));
  lines << QStringLiteral("ECX %1").arg(fmtHex(w.Ecx, 8));
  lines << QStringLiteral("EDX %1").arg(fmtHex(w.Edx, 8));
  lines << QStringLiteral("ESI %1").arg(fmtHex(w.Esi, 8));
  lines << QStringLiteral("EDI %1").arg(fmtHex(w.Edi, 8));
  lines << QStringLiteral("EBP %1").arg(fmtHex(w.Ebp, 8));
  lines << QStringLiteral("EFLAGS %1").arg(fmtHex(w.EFlags, 8));
  lines << formatFlagsBitsLine(w.EFlags);
  lines << formatSegLine(th, QStringLiteral("CS"), w.SegCs);
  lines << formatSegLine(th, QStringLiteral("DS"), w.SegDs);
  lines << formatSegLine(th, QStringLiteral("ES"), w.SegEs);
  lines << formatSegLine(th, QStringLiteral("FS"), w.SegFs);
  lines << formatSegLine(th, QStringLiteral("GS"), w.SegGs);
  lines << formatSegLine(th, QStringLiteral("SS"), w.SegSs);
  lines << QStringLiteral("（32 位目标的寄存器）");
  return lines.join(QLatin1Char('\n'));
}

QString formatFlagsBitsLine(quint64 flags) {
  auto bit = [&](int n) -> int { return (flags >> n) & 1ULL; };
  return QStringLiteral("  CF=%1 PF=%2 AF=%3 ZF=%4 SF=%5 TF=%6 IF=%7 DF=%8 OF=%9")
      .arg(bit(0))
      .arg(bit(2))
      .arg(bit(4))
      .arg(bit(6))
      .arg(bit(7))
      .arg(bit(8))
      .arg(bit(9))
      .arg(bit(10))
      .arg(bit(11));
}
}  // namespace

QString DebugBackendClient::buildRegs(quintptr hThread) const {
  if (!hThread) {
    return QStringLiteral("寄存器：无线程句柄");
  }
  const HANDLE th = reinterpret_cast<HANDLE>(hThread);
  const int bits = stopCodeBits();
  if (bits == 0) return QStringLiteral("看不出是 32 位还是 64 位");
#if defined(_WIN64)
  if (bits == 32) {
    WOW64_CONTEXT w{};
    if (!readWow64Full(th, &w)) return QStringLiteral("看不出是 32 位还是 64 位");
    return formatWow64Regs(w, th);
  }
#endif
  const auto cip = GetContextDataEx(th, UE_CIP);
  const auto csp = GetContextDataEx(th, UE_CSP);
#ifdef _WIN64
  const auto rax = GetContextDataEx(th, UE_RAX);
  const auto rbx = GetContextDataEx(th, UE_RBX);
  const auto rcx = GetContextDataEx(th, UE_RCX);
  const auto rdx = GetContextDataEx(th, UE_RDX);
  const auto rsi = GetContextDataEx(th, UE_RSI);
  const auto rdi = GetContextDataEx(th, UE_RDI);
  const auto rbp = GetContextDataEx(th, UE_RBP);
  const auto r8 = GetContextDataEx(th, UE_R8);
  const auto r9 = GetContextDataEx(th, UE_R9);
  const auto r10 = GetContextDataEx(th, UE_R10);
  const auto r11 = GetContextDataEx(th, UE_R11);
  const auto r12 = GetContextDataEx(th, UE_R12);
  const auto r13 = GetContextDataEx(th, UE_R13);
  const auto r14 = GetContextDataEx(th, UE_R14);
  const auto r15 = GetContextDataEx(th, UE_R15);
  const auto flags = GetContextDataEx(th, UE_RFLAGS);
  const auto cs = GetContextDataEx(th, UE_SEG_CS);
  const auto ds = GetContextDataEx(th, UE_SEG_DS);
  const auto es = GetContextDataEx(th, UE_SEG_ES);
  const auto fs = GetContextDataEx(th, UE_SEG_FS);
  const auto gs = GetContextDataEx(th, UE_SEG_GS);
  const auto ss = GetContextDataEx(th, UE_SEG_SS);
  // 逐行拼接：避免 %10+ 与 %1 冲突导致 R8～R15 / EFLAGS 错位或小写残留
  QStringList lines;
  lines << QStringLiteral("RIP %1").arg(fmtHex(cip, 16));
  lines << QStringLiteral("RSP %1").arg(fmtHex(csp, 16));
  lines << QStringLiteral("RAX %1").arg(fmtHex(rax, 16));
  lines << QStringLiteral("RBX %1").arg(fmtHex(rbx, 16));
  lines << QStringLiteral("RCX %1").arg(fmtHex(rcx, 16));
  lines << QStringLiteral("RDX %1").arg(fmtHex(rdx, 16));
  lines << QStringLiteral("RSI %1").arg(fmtHex(rsi, 16));
  lines << QStringLiteral("RDI %1").arg(fmtHex(rdi, 16));
  lines << QStringLiteral("RBP %1").arg(fmtHex(rbp, 16));
  lines << QStringLiteral("R8 %1").arg(fmtHex(r8, 16));
  lines << QStringLiteral("R9 %1").arg(fmtHex(r9, 16));
  lines << QStringLiteral("R10 %1").arg(fmtHex(r10, 16));
  lines << QStringLiteral("R11 %1").arg(fmtHex(r11, 16));
  lines << QStringLiteral("R12 %1").arg(fmtHex(r12, 16));
  lines << QStringLiteral("R13 %1").arg(fmtHex(r13, 16));
  lines << QStringLiteral("R14 %1").arg(fmtHex(r14, 16));
  lines << QStringLiteral("R15 %1").arg(fmtHex(r15, 16));
  lines << QStringLiteral("RFLAGS %1").arg(fmtHex(flags, 16));
  lines << formatFlagsBitsLine(flags);
  lines << formatSegLine(th, QStringLiteral("CS"), static_cast<DWORD>(cs));
  lines << formatSegLine(th, QStringLiteral("DS"), static_cast<DWORD>(ds));
  lines << formatSegLine(th, QStringLiteral("ES"), static_cast<DWORD>(es));
  lines << formatSegLine(th, QStringLiteral("FS"), static_cast<DWORD>(fs));
  lines << formatSegLine(th, QStringLiteral("GS"), static_cast<DWORD>(gs));
  lines << formatSegLine(th, QStringLiteral("SS"), static_cast<DWORD>(ss));
  return lines.join(QLatin1Char('\n'));
#else
  const auto rax = GetContextDataEx(th, UE_EAX);
  const auto rbx = GetContextDataEx(th, UE_EBX);
  const auto rcx = GetContextDataEx(th, UE_ECX);
  const auto rdx = GetContextDataEx(th, UE_EDX);
  const auto rsi = GetContextDataEx(th, UE_ESI);
  const auto rdi = GetContextDataEx(th, UE_EDI);
  const auto rbp = GetContextDataEx(th, UE_EBP);
  const auto flags = GetContextDataEx(th, UE_EFLAGS);
  const auto cs = GetContextDataEx(th, UE_SEG_CS);
  const auto ds = GetContextDataEx(th, UE_SEG_DS);
  const auto es = GetContextDataEx(th, UE_SEG_ES);
  const auto fs = GetContextDataEx(th, UE_SEG_FS);
  const auto gs = GetContextDataEx(th, UE_SEG_GS);
  const auto ss = GetContextDataEx(th, UE_SEG_SS);
  QStringList lines;
  lines << QStringLiteral("EIP %1").arg(fmtHex(cip, 8));
  lines << QStringLiteral("ESP %1").arg(fmtHex(csp, 8));
  lines << QStringLiteral("EAX %1").arg(fmtHex(rax, 8));
  lines << QStringLiteral("EBX %1").arg(fmtHex(rbx, 8));
  lines << QStringLiteral("ECX %1").arg(fmtHex(rcx, 8));
  lines << QStringLiteral("EDX %1").arg(fmtHex(rdx, 8));
  lines << QStringLiteral("ESI %1").arg(fmtHex(rsi, 8));
  lines << QStringLiteral("EDI %1").arg(fmtHex(rdi, 8));
  lines << QStringLiteral("EBP %1").arg(fmtHex(rbp, 8));
  lines << QStringLiteral("EFLAGS %1").arg(fmtHex(flags, 8));
  lines << formatFlagsBitsLine(flags);
  lines << formatSegLine(th, QStringLiteral("CS"), static_cast<DWORD>(cs));
  lines << formatSegLine(th, QStringLiteral("DS"), static_cast<DWORD>(ds));
  lines << formatSegLine(th, QStringLiteral("ES"), static_cast<DWORD>(es));
  lines << formatSegLine(th, QStringLiteral("FS"), static_cast<DWORD>(fs));
  lines << formatSegLine(th, QStringLiteral("GS"), static_cast<DWORD>(gs));
  lines << formatSegLine(th, QStringLiteral("SS"), static_cast<DWORD>(ss));
  return lines.join(QLatin1Char('\n'));
#endif
}

QString DebugBackendClient::buildControlFlowSketch() const {
  if (!debugging_.load()) return QStringLiteral("（未在调试）");
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess || !pi->hThread) return QStringLiteral("（无进程）");
  const int bits = processCodeBits(pi->hProcess);
  if (bits == 0) return QStringLiteral("看不出是 32 位还是 64 位");
  const quint64 cip = bits == 32 ? currentCip()
                                 : static_cast<quint64>(GetContextDataEx(pi->hThread, UE_CIP));
  if (cip == 0) return QStringLiteral("（CIP=0）");

  unsigned char mem[512] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(cip), mem, sizeof(mem), &got) ||
      got < 1) {
    return QStringLiteral("; MemoryReadSafe 失败 @ 0x%1").arg(fmtHex(cip));
  }

  QString out;
  out += QStringLiteral("; Graph 草图 · 自当前指令起线性+分支目标\n");
  out += QStringLiteral("; CIP=0x%1\n\n").arg(fmtHex(cip));

  Zydis zy(bits == 64);
  quint64 addr = cip;
  size_t offset = 0;
  for (int i = 0; i < 32 && offset < got; ++i) {
    if (!zy.Disassemble(addr, mem + offset, got - offset) || zy.Size() == 0) {
      const unsigned char b = mem[offset];
      out += QStringLiteral("%1  db %2  ; 解不出指令（按字节跳过）\n")
                 .arg(fmtHex(addr, 16))
                 .arg(QStringLiteral("%1").arg(b, 2, 16, QLatin1Char('0')).toUpper());
      offset += 1;
      addr += 1;
      continue;
    }
    QString edge;
    if (zy.IsJump() || zy.IsCall() || zy.IsLoop()) {
      const quint64 dest = zy.BranchDestination();
      if (dest)
        edge = QStringLiteral("  → 0x%1").arg(fmtHex(dest));
      else
        edge = QStringLiteral("  → ?");
    } else if (zy.IsRet()) {
      edge = QStringLiteral("  → ret");
    }
    out += QStringLiteral("%1  %2%3\n")
               .arg(fmtHex(addr, 16))
               .arg(QString::fromStdString(zy.InstructionText()))
               .arg(edge);
    const auto sz = zy.Size();
    if (sz == 0) break;
    if (zy.IsRet() || zy.IsJump()) break;  // 基本块尾
    offset += sz;
    addr += sz;
  }
  return out;
}

bool DebugBackendClient::buildFunctionCfgBlocks(quint64 addrHint, QStringList* blockLines,
                                                QVector<quint64>* blockEntries, QString* headerOut,
                                                QString* errorOut) const {
  if (blockLines) blockLines->clear();
  if (blockEntries) blockEntries->clear();
  if (headerOut) headerOut->clear();
  if (errorOut) errorOut->clear();
  if (!blockLines || !blockEntries) {
    if (errorOut) *errorOut = QStringLiteral("内部：输出指针空");
    return false;
  }
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess || !pi->hThread) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  const int bits = processCodeBits(pi->hProcess);
  if (bits == 0) {
    if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
    return false;
  }
  quint64 tip = addrHint;
  if (tip == 0)
    tip = bits == 32 ? currentCip()
                     : static_cast<quint64>(GetContextDataEx(pi->hThread, UE_CIP));
  if (tip == 0) {
    if (errorOut) *errorOut = QStringLiteral("CIP=0 且无选中址");
    return false;
  }

  quint64 fnStart = 0;
  quint64 fnEnd = 0;
  QString how;
  if (!resolveFunctionBoundsRemote(reinterpret_cast<quintptr>(pi->hProcess), tip, &fnStart, &fnEnd,
                                   &how) ||
      fnStart == 0 || fnEnd <= fnStart) {
    if (errorOut)
      *errorOut = how.isEmpty()
                      ? QStringLiteral("无法解析函数边界（先「分析当前模块」或需 .pdata/符号）")
                      : how;
    return false;
  }

  constexpr quint64 kMaxFnBytes = 32ull * 1024;
  quint64 span = fnEnd - fnStart;
  if (span > kMaxFnBytes) {
    fnEnd = fnStart + kMaxFnBytes;
    span = kMaxFnBytes;
  }

  std::vector<unsigned char> mem(static_cast<size_t>(span));
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(fnStart), mem.data(),
                      static_cast<SIZE_T>(span), &got) ||
      got < 1) {
      if (errorOut)
      *errorOut = QStringLiteral("MemoryReadSafe 失败 @ 0x%1").arg(fmtHex(fnStart));
    return false;
  }
  mem.resize(got);
  fnEnd = fnStart + got;

  // Pass 1: insn map + leaders
  std::vector<quint64> leaders;
  leaders.push_back(fnStart);
  struct Insn {
    quint64 addr = 0;
    quint64 next = 0;
    quint64 dest = 0;
    bool hasDest = false;
    bool endsBlock = false;
    bool fallThrough = true;
    bool isRet = false;
    QString text;
  };
  std::vector<Insn> insns;
  insns.reserve(512);

  Zydis zy(bits == 64);
  quint64 addr = fnStart;
  size_t offset = 0;
  constexpr int kMaxInsn = 4096;
  for (int n = 0; n < kMaxInsn && offset < mem.size(); ++n) {
    if (!zy.Disassemble(addr, mem.data() + offset, mem.size() - offset)) break;
    const auto sz = zy.Size();
    if (sz == 0) break;
    Insn in;
    in.addr = addr;
    in.next = addr + sz;
    in.text = QString::fromStdString(zy.InstructionText());
    const bool condJmp = zy.IsBranchType(Zydis::BTCondJmp | Zydis::BTLoop);
    const bool uncondJmp = zy.IsBranchType(Zydis::BTUncondJmpSem);
    const bool isCall = zy.IsCall();
    in.isRet = zy.IsRet();
    if (zy.IsJump() || zy.IsLoop() || isCall) {
      const quint64 dest = zy.BranchDestination();
      if (dest != 0) {
        in.hasDest = true;
        in.dest = dest;
        if (dest >= fnStart && dest < fnEnd) leaders.push_back(dest);
      } else {
        in.hasDest = false;
        in.endsBlock = true;  // 间接
      }
    }
    if (in.isRet || uncondJmp) {
      in.endsBlock = true;
      in.fallThrough = false;
    } else if (condJmp) {
      in.endsBlock = true;
      in.fallThrough = true;
      if (in.next < fnEnd) leaders.push_back(in.next);
    } else if (!in.hasDest && (zy.IsJump() || zy.IsLoop())) {
      in.endsBlock = true;
      in.fallThrough = false;
    }
    if (in.hasDest && (uncondJmp || condJmp || zy.IsLoop())) in.endsBlock = true;

    insns.push_back(in);
    offset += sz;
    addr += sz;
    if (addr >= fnEnd) break;
  }

  std::sort(leaders.begin(), leaders.end());
  leaders.erase(std::unique(leaders.begin(), leaders.end()), leaders.end());

  auto findInsn = [&](quint64 a) -> int {
    for (int i = 0; i < static_cast<int>(insns.size()); ++i)
      if (insns[static_cast<size_t>(i)].addr == a) return i;
    return -1;
  };

  constexpr int kMaxBlocks = 512;
  int bb = 0;
  for (quint64 leader : leaders) {
    if (bb >= kMaxBlocks) break;
    if (leader < fnStart || leader >= fnEnd) continue;
    const int startIdx = findInsn(leader);
    if (startIdx < 0) continue;

    quint64 blockEnd = fnEnd;
    QStringList edgeBits;
    for (int i = startIdx; i < static_cast<int>(insns.size()); ++i) {
      const Insn& in = insns[static_cast<size_t>(i)];
      if (i > startIdx) {
        bool hitLeader = false;
        for (quint64 L : leaders) {
          if (L == in.addr) {
            hitLeader = true;
            break;
          }
        }
        if (hitLeader) {
          blockEnd = in.addr;
          edgeBits << QStringLiteral("↘0x%1").arg(fmtHex(in.addr));
          break;
        }
      }
      if (in.endsBlock || i + 1 >= static_cast<int>(insns.size())) {
        blockEnd = in.next;
        if (in.isRet) {
          edgeBits << QStringLiteral("→ret");
        } else if (in.hasDest) {
          if (in.dest >= fnStart && in.dest < fnEnd)
            edgeBits << QStringLiteral("→BB@0x%1").arg(fmtHex(in.dest));
          else
            edgeBits << QStringLiteral("→外0x%1").arg(fmtHex(in.dest));
        } else if (!in.fallThrough) {
          edgeBits << QStringLiteral("→?");
        }
        if (in.fallThrough && in.next < fnEnd) {
          const QString ft = QStringLiteral("↘0x%1").arg(fmtHex(in.next));
          if (!edgeBits.contains(ft) && !(in.hasDest && in.dest == in.next)) edgeBits << ft;
        }
        break;
      }
    }

    const Insn& first = insns[static_cast<size_t>(startIdx)];
    QString edge = edgeBits.isEmpty() ? QStringLiteral("（线性）") : edgeBits.join(QStringLiteral(" "));
    const QString line =
        QStringLiteral("BB%1  0x%2 .. 0x%3  %4  │ %5")
            .arg(bb)
            .arg(fmtHex(leader))
            .arg(fmtHex(blockEnd))
            .arg(edge)
            .arg(first.text);
    blockLines->append(line);
    blockEntries->append(leader);
    ++bb;
  }

  if (blockLines->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("函数窗内未切出基本块");
    return false;
  }

  if (headerOut) {
    *headerOut = QStringLiteral("函数 0x%1..0x%2 · %3 · %4 块 · tip=0x%5")
                     .arg(fmtHex(fnStart))
                     .arg(fmtHex(fnEnd))
                     .arg(how)
                     .arg(blockLines->size())
                     .arg(fmtHex(tip));
  }
  return true;
}

QString DebugBackendClient::buildFunctionCfgText(quint64 addrHint) const {
  QStringList blocks;
  QVector<quint64> entries;
  QString header;
  QString err;
  if (!buildFunctionCfgBlocks(addrHint, &blocks, &entries, &header, &err)) {
    return QStringLiteral("; CFG 失败：%1\n\n%2").arg(err).arg(buildControlFlowSketch());
  }
  return header + QLatin1Char('\n') + blocks.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

bool DebugBackendClient::buildFunctionPseudocode(quint64 addrHint, QString* textOut,
                                                 QString* errorOut) const {
  if (textOut) textOut->clear();
  if (errorOut) errorOut->clear();
  if (!textOut) {
    if (errorOut) *errorOut = QStringLiteral("内部：输出空");
    return false;
  }
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess || !pi->hThread) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  const int bits = processCodeBits(pi->hProcess);
  if (bits == 0) {
    if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
    return false;
  }
  quint64 tip = addrHint;
  if (tip == 0) {
    tip = bits == 32 ? currentCip()
                     : static_cast<quint64>(GetContextDataEx(pi->hThread, UE_CIP));
  }
  if (tip == 0) {
    if (errorOut) *errorOut = QStringLiteral("CIP=0 且无选中址");
    return false;
  }

  quint64 fnStart = 0;
  quint64 fnEnd = 0;
  QString how;
  if (!resolveFunctionBoundsRemote(reinterpret_cast<quintptr>(pi->hProcess), tip, &fnStart, &fnEnd,
                                   &how) ||
      fnStart == 0 || fnEnd <= fnStart) {
    if (errorOut)
      *errorOut = how.isEmpty()
                      ? QStringLiteral("无法解析函数边界（先「分析当前模块」或需 .pdata/符号）")
                      : how;
    return false;
  }

#if defined(NOVUSLAB_HAS_GHIDRA_DECOMP)
  {
    const QString specDir =
        QCoreApplication::applicationDirPath() + QStringLiteral("/decompiler");
    std::string libErr;
    if (!GhidraDecompileService::isReady())
      GhidraDecompileService::ensureLibrary(specDir.toStdString(), &libErr);

    if (GhidraDecompileService::isReady()) {
      GhidraLiveHooks hooks;
      hooks.bits = bits;
      hooks.loadFill = [this](uint64_t a, uint8_t* buf, size_t n) {
        if (!buf || n == 0 || n > static_cast<size_t>(16 * 1024 * 1024)) return;
        QByteArray tmp;
        if (readMemoryFill(static_cast<quint64>(a), static_cast<int>(n), &tmp) &&
            tmp.size() == static_cast<int>(n)) {
          std::memcpy(buf, tmp.constData(), n);
        } else if (tmp.size() > 0) {
          std::memcpy(buf, tmp.constData(),
                      qMin(n, static_cast<size_t>(tmp.size())));
        }
      };
      hooks.collectReadonly = [this](std::vector<std::pair<uint64_t, uint64_t>>* o) {
        if (!o) return;
        QVector<QPair<quint64, quint64>> ranges;
        enumerateReadonlyRanges(&ranges);
        o->reserve(static_cast<size_t>(ranges.size()));
        for (const auto& p : ranges) o->emplace_back(p.first, p.second);
      };
      hooks.nameAt = [this](uint64_t a) { return cIdentifierAt(static_cast<quint64>(a)).toStdString(); };
      hooks.stringAt = [this](uint64_t a) -> std::string {
        QByteArray data;
        if (!readMemoryBytes(static_cast<quint64>(a), 160, &data) || data.size() < 2) return {};
        auto printable = [](unsigned c) {
          return (c >= 0x20 && c < 0x7F) || c == '\n' || c == '\r' || c == '\t';
        };
        auto escape = [](unsigned c) -> std::string {
          if (c == '\n') return "\\n";
          if (c == '\r') return "\\r";
          if (c == '\t') return "\\t";
          if (c == '"' || c == '\\') return std::string("\\") + static_cast<char>(c);
          return std::string(1, static_cast<char>(c));
        };
        size_t n = 0;
        while (n < static_cast<size_t>(data.size()) && printable(static_cast<unsigned char>(data[static_cast<int>(n)])))
          ++n;
        if (n >= 2 && n < static_cast<size_t>(data.size()) && data[static_cast<int>(n)] == 0) {
          std::string text = "\"";
          for (size_t i = 0; i < n && i < 80; ++i) text += escape(static_cast<unsigned char>(data[static_cast<int>(i)]));
          text += n > 80 ? "...\"" : "\"";
          return text;
        }
        size_t w = 0;
        while (w * 2 + 1 < static_cast<size_t>(data.size()) && data[static_cast<int>(w * 2 + 1)] == 0 &&
               printable(static_cast<unsigned char>(data[static_cast<int>(w * 2)])))
          ++w;
        if (w >= 2 && w * 2 + 1 < static_cast<size_t>(data.size()) &&
            data[static_cast<int>(w * 2)] == 0 && data[static_cast<int>(w * 2 + 1)] == 0) {
          std::string text = "L\"";
          for (size_t i = 0; i < w && i < 80; ++i)
            text += escape(static_cast<unsigned char>(data[static_cast<int>(i * 2)]));
          text += w > 80 ? "...\"" : "\"";
          return text;
        }
        return {};
      };

      std::string text;
      std::string name;
      std::string err;
      if (GhidraDecompileService::decompile(fnStart, hooks, &text, &name, &err) && !text.empty()) {
        QString header =
            QStringLiteral("// decompiler: ghidra (live memory) · %1 @ 0x%2 · bounds=%3\n")
                .arg(QString::fromStdString(name))
                .arg(fnStart, 0, 16)
                .arg(how);
        *textOut = header + QString::fromStdString(text);
        return true;
      }
    }
  }
#endif

  constexpr quint64 kMaxFnBytes = 24ull * 1024;
  quint64 span = fnEnd - fnStart;
  if (span > kMaxFnBytes) {
    fnEnd = fnStart + kMaxFnBytes;
    span = kMaxFnBytes;
  }

  std::vector<unsigned char> mem(static_cast<size_t>(span));
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(fnStart), mem.data(),
                      static_cast<SIZE_T>(span), &got) ||
      got < 1) {
    if (errorOut)
      *errorOut = QStringLiteral("读函数字节失败 @ 0x%1").arg(fnStart, 0, 16);
    return false;
  }
  mem.resize(got);
  fnEnd = fnStart + got;

  struct Insn {
    quint64 addr = 0;
    quint64 next = 0;
    quint64 dest = 0;
    bool hasDest = false;
    bool endsBlock = false;
    bool fallThrough = true;
    bool isRet = false;
    bool isCall = false;
    bool condJmp = false;
    bool uncondJmp = false;
    QString mnem;
    QString text;
    QString op0;
    QString op1;
  };
  std::vector<Insn> insns;
  std::vector<quint64> leaders;
  leaders.push_back(fnStart);

  Zydis zy(bits == 64);
  quint64 addr = fnStart;
  size_t offset = 0;
  constexpr int kMaxInsn = 3072;
  for (int n = 0; n < kMaxInsn && offset < mem.size(); ++n) {
    if (!zy.Disassemble(addr, mem.data() + offset, mem.size() - offset)) break;
    const auto sz = zy.Size();
    if (sz == 0) break;
    Insn in;
    in.addr = addr;
    in.next = addr + sz;
    in.mnem = QString::fromStdString(zy.Mnemonic()).toLower();
    in.text = QString::fromStdString(zy.InstructionText());
    if (zy.OpCount() > 0) in.op0 = QString::fromStdString(zy.OperandText(0));
    if (zy.OpCount() > 1) in.op1 = QString::fromStdString(zy.OperandText(1));
    in.condJmp = zy.IsBranchType(Zydis::BTCondJmp | Zydis::BTLoop);
    in.uncondJmp = zy.IsBranchType(Zydis::BTUncondJmpSem);
    in.isCall = zy.IsCall();
    in.isRet = zy.IsRet();
    if (zy.IsJump() || zy.IsLoop() || in.isCall) {
      const quint64 dest = zy.BranchDestination();
      if (dest != 0) {
        in.hasDest = true;
        in.dest = dest;
        if (dest >= fnStart && dest < fnEnd) leaders.push_back(dest);
      } else if (zy.IsJump() || zy.IsLoop()) {
        in.endsBlock = true;
        in.fallThrough = false;
      }
    }
    if (in.isRet || in.uncondJmp) {
      in.endsBlock = true;
      in.fallThrough = false;
    } else if (in.condJmp) {
      in.endsBlock = true;
      in.fallThrough = true;
      if (in.next < fnEnd) leaders.push_back(in.next);
    }
    if (in.hasDest && (in.uncondJmp || in.condJmp || zy.IsLoop())) in.endsBlock = true;
    if (zy.IsNop() || in.mnem == QStringLiteral("int3")) {
      // keep as filler marker later
    }
    insns.push_back(in);
    offset += sz;
    addr += sz;
    if (addr >= fnEnd) break;
  }

  if (insns.empty()) {
    if (errorOut) *errorOut = QStringLiteral("函数窗内解不出指令");
    return false;
  }

  std::sort(leaders.begin(), leaders.end());
  leaders.erase(std::unique(leaders.begin(), leaders.end()), leaders.end());

  auto isLeader = [&](quint64 a) {
    return std::binary_search(leaders.begin(), leaders.end(), a);
  };
  auto locName = [](quint64 a) {
    return QStringLiteral("loc_%1").arg(a, 0, 16);
  };
  auto relOf = [](const QString& m) -> QString {
    if (m == QStringLiteral("je") || m == QStringLiteral("jz")) return QStringLiteral("==");
    if (m == QStringLiteral("jne") || m == QStringLiteral("jnz")) return QStringLiteral("!=");
    if (m == QStringLiteral("ja") || m == QStringLiteral("jnbe")) return QStringLiteral(">");
    if (m == QStringLiteral("jae") || m == QStringLiteral("jnb") || m == QStringLiteral("jnc"))
      return QStringLiteral(">=");
    if (m == QStringLiteral("jb") || m == QStringLiteral("jnae") || m == QStringLiteral("jc"))
      return QStringLiteral("<");
    if (m == QStringLiteral("jbe") || m == QStringLiteral("jna")) return QStringLiteral("<=");
    if (m == QStringLiteral("jg") || m == QStringLiteral("jnle")) return QStringLiteral(">");
    if (m == QStringLiteral("jge") || m == QStringLiteral("jnl")) return QStringLiteral(">=");
    if (m == QStringLiteral("jl") || m == QStringLiteral("jnge")) return QStringLiteral("<");
    if (m == QStringLiteral("jle") || m == QStringLiteral("jng")) return QStringLiteral("<=");
    if (m == QStringLiteral("js")) return QStringLiteral("< 0 /*SF*/");
    if (m == QStringLiteral("jns")) return QStringLiteral(">= 0 /*SF*/");
    return QString();
  };
  auto signedJcc = [](const QString& m) {
    return m == QStringLiteral("jg") || m == QStringLiteral("jnle") || m == QStringLiteral("jge") ||
           m == QStringLiteral("jnl") || m == QStringLiteral("jl") || m == QStringLiteral("jnge") ||
           m == QStringLiteral("jle") || m == QStringLiteral("jng");
  };

  auto cppExpr = [](QString op) -> QString {
    op = op.trimmed();
    if (op.isEmpty()) return QStringLiteral("/*?*/");
    QRegularExpression mem(
        QStringLiteral(R"((?:byte|word|dword|qword|xmmword)\s+ptr\s*\[(.+)\])"),
        QRegularExpression::CaseInsensitiveOption);
    const auto mm = mem.match(op);
    if (mm.hasMatch()) {
      QString inner = mm.captured(1).trimmed();
      QString ty = QStringLiteral("uint64_t");
      const QString low = op.toLower();
      if (low.startsWith(QStringLiteral("byte"))) ty = QStringLiteral("uint8_t");
      else if (low.startsWith(QStringLiteral("word"))) ty = QStringLiteral("uint16_t");
      else if (low.startsWith(QStringLiteral("dword"))) ty = QStringLiteral("uint32_t");
      else if (low.startsWith(QStringLiteral("qword"))) ty = QStringLiteral("uint64_t");
      // rip-relative keep readable
      return QStringLiteral("*reinterpret_cast<%1*>(%2)").arg(ty, inner);
    }
    // strip ptr decorators without []
    op.replace(QRegularExpression(QStringLiteral(R"((?i)\b(byte|word|dword|qword)\s+ptr\s*)")),
               QString());
    return op;
  };

  auto sameReg = [](QString a, QString b) {
    a = a.trimmed().toLower();
    b = b.trimmed().toLower();
    if (a == b) return true;
    // eax/rax family rough
    if (a.size() >= 2 && b.size() >= 2 && a.right(2) == b.right(2) &&
        (a.startsWith(QLatin1Char('r')) || a.startsWith(QLatin1Char('e'))) &&
        (b.startsWith(QLatin1Char('r')) || b.startsWith(QLatin1Char('e'))))
      return true;
    return false;
  };

  auto lift = [&](const Insn& in, const Insn* nextOpt) -> QString {
    if (in.mnem == QStringLiteral("nop") || in.mnem == QStringLiteral("int3")) return {};
    if (in.isRet) {
      return bits == 64 ? QStringLiteral("return reinterpret_cast</*ret*/ uintptr_t>(rax);")
                        : QStringLiteral("return reinterpret_cast</*ret*/ uintptr_t>(eax);");
    }
    // cmp/test + jcc → C++ if
    if (nextOpt && nextOpt->condJmp &&
        (in.mnem == QStringLiteral("cmp") || in.mnem == QStringLiteral("test")) &&
        !in.op0.isEmpty() && !in.op1.isEmpty()) {
      const QString rel = relOf(nextOpt->mnem);
      QString cond;
      if (in.mnem == QStringLiteral("test") && sameReg(in.op0, in.op1)) {
        cond = QStringLiteral("(%1 != 0)").arg(cppExpr(in.op0));
        if (nextOpt->mnem == QStringLiteral("je") || nextOpt->mnem == QStringLiteral("jz"))
          cond = QStringLiteral("(%1 == 0)").arg(cppExpr(in.op0));
        else if (nextOpt->mnem == QStringLiteral("jne") || nextOpt->mnem == QStringLiteral("jnz"))
          cond = QStringLiteral("(%1 != 0)").arg(cppExpr(in.op0));
        else if (!rel.isEmpty() && rel.contains(QStringLiteral("0")))
          cond = QStringLiteral("(%1 %2)").arg(cppExpr(in.op0), rel);
      } else if (!rel.isEmpty() && !rel.contains(QStringLiteral("0"))) {
        const QString cast = signedJcc(nextOpt->mnem) ? QStringLiteral("int64_t")
                                                      : QStringLiteral("uint64_t");
        cond = QStringLiteral("(static_cast<%1>(%2) %3 static_cast<%1>(%4))")
                   .arg(cast, cppExpr(in.op0), rel, cppExpr(in.op1));
      } else {
        cond = QStringLiteral("/*%1 %2,%3*/").arg(nextOpt->mnem, in.op0, in.op1);
      }
      QString dest;
      if (nextOpt->hasDest && nextOpt->dest >= fnStart && nextOpt->dest < fnEnd)
        dest = locName(nextOpt->dest);
      else if (nextOpt->hasDest)
        dest = QStringLiteral("0x%1").arg(nextOpt->dest, 0, 16);
      else
        dest = QStringLiteral("/*indirect*/");
      return QStringLiteral("if (%1) goto %2;").arg(cond, dest);
    }
    if (in.isCall) {
      if (in.hasDest) {
        QString callees = functionPrototypeAt(in.dest);
        if (callees.isEmpty()) {
          const QString sn = symbolNameFromAddress(in.dest);
          callees = sn.isEmpty() ? QStringLiteral("sub_%1").arg(in.dest, 0, 16) : sn;
          const int plus = callees.indexOf(QLatin1Char('+'));
          if (plus > 0) callees = callees.left(plus);
        }
        // strip existing (...)
        const int paren = callees.indexOf(QLatin1Char('('));
        if (paren > 0) callees = callees.left(paren);
        if (bits == 64)
          return QStringLiteral("%1(rcx, rdx, r8, r9); // x64 fastcall-ish")
              .arg(callees);
        return QStringLiteral("%1(/*stack args*/);").arg(callees);
      }
      return QStringLiteral("((void(*)())(%1))();")
          .arg(cppExpr(in.op0.isEmpty() ? in.text : in.op0));
    }
    if (in.uncondJmp) {
      if (in.hasDest && in.dest >= fnStart && in.dest < fnEnd)
        return QStringLiteral("goto %1;").arg(locName(in.dest));
      if (in.hasDest)
        return QStringLiteral("goto *reinterpret_cast<void*>(0x%1); // outside fn")
            .arg(in.dest, 0, 16);
      return QStringLiteral("goto *%1; // indirect")
          .arg(cppExpr(in.op0.isEmpty() ? QStringLiteral("?") : in.op0));
    }
    if (in.condJmp) {
      // orphan jcc (cmp already consumed or flags from earlier)
      const QString rel = relOf(in.mnem);
      QString dest = in.hasDest && in.dest >= fnStart && in.dest < fnEnd
                         ? locName(in.dest)
                         : (in.hasDest ? QStringLiteral("0x%1").arg(in.dest, 0, 16)
                                       : QStringLiteral("?"));
      if (!rel.isEmpty())
        return QStringLiteral("if (/*flags*/ %1) goto %2; // %3").arg(rel, dest, in.mnem);
      return QStringLiteral("if (/*%1*/) goto %2;").arg(in.mnem, dest);
    }
    if (in.mnem == QStringLiteral("xor") && !in.op0.isEmpty() && sameReg(in.op0, in.op1))
      return QStringLiteral("%1 = 0;").arg(cppExpr(in.op0));
    if (in.mnem == QStringLiteral("sub") && !in.op0.isEmpty() && sameReg(in.op0, in.op1))
      return QStringLiteral("%1 = 0;").arg(cppExpr(in.op0));
    if (in.mnem == QStringLiteral("mov") || in.mnem == QStringLiteral("movzx") ||
        in.mnem == QStringLiteral("movsx") || in.mnem == QStringLiteral("movsxd") ||
        in.mnem == QStringLiteral("movaps") || in.mnem == QStringLiteral("movdqa") ||
        in.mnem == QStringLiteral("movd") || in.mnem == QStringLiteral("movq")) {
      if (!in.op0.isEmpty() && !in.op1.isEmpty())
        return QStringLiteral("%1 = %2;").arg(cppExpr(in.op0), cppExpr(in.op1));
    }
    if (in.mnem == QStringLiteral("lea") && !in.op0.isEmpty() && !in.op1.isEmpty()) {
      QString rhs = in.op1.trimmed();
      if (rhs.startsWith(QLatin1Char('[')) && rhs.endsWith(QLatin1Char(']')))
        rhs = rhs.mid(1, rhs.size() - 2);
      return QStringLiteral("%1 = reinterpret_cast<uintptr_t>(%2);")
          .arg(cppExpr(in.op0), rhs);
    }
    if ((in.mnem == QStringLiteral("add") || in.mnem == QStringLiteral("sub") ||
         in.mnem == QStringLiteral("xor") || in.mnem == QStringLiteral("and") ||
         in.mnem == QStringLiteral("or") || in.mnem == QStringLiteral("shl") ||
         in.mnem == QStringLiteral("shr") || in.mnem == QStringLiteral("sal") ||
         in.mnem == QStringLiteral("sar") || in.mnem == QStringLiteral("imul")) &&
        !in.op0.isEmpty() && !in.op1.isEmpty()) {
      QString op = in.mnem;
      if (op == QStringLiteral("shl") || op == QStringLiteral("sal")) op = QStringLiteral("<<");
      else if (op == QStringLiteral("shr") || op == QStringLiteral("sar")) op = QStringLiteral(">>");
      else if (op == QStringLiteral("imul")) op = QStringLiteral("*");
      else if (op == QStringLiteral("add")) op = QStringLiteral("+");
      else if (op == QStringLiteral("sub")) op = QStringLiteral("-");
      else if (op == QStringLiteral("xor")) op = QStringLiteral("^");
      else if (op == QStringLiteral("and")) op = QStringLiteral("&");
      else if (op == QStringLiteral("or")) op = QStringLiteral("|");
      return QStringLiteral("%1 %2= %3;").arg(cppExpr(in.op0), op, cppExpr(in.op1));
    }
    if (in.mnem == QStringLiteral("inc") && !in.op0.isEmpty())
      return QStringLiteral("++%1;").arg(cppExpr(in.op0));
    if (in.mnem == QStringLiteral("dec") && !in.op0.isEmpty())
      return QStringLiteral("--%1;").arg(cppExpr(in.op0));
    if (in.mnem == QStringLiteral("neg") && !in.op0.isEmpty())
      return QStringLiteral("%1 = -%1;").arg(cppExpr(in.op0));
    if (in.mnem == QStringLiteral("not") && !in.op0.isEmpty())
      return QStringLiteral("%1 = ~%1;").arg(cppExpr(in.op0));
    if (in.mnem == QStringLiteral("cmp") || in.mnem == QStringLiteral("test"))
      return {};  // usually folded into following jcc
    if (in.mnem == QStringLiteral("push") && !in.op0.isEmpty())
      return QStringLiteral("// stack: push %1").arg(cppExpr(in.op0));
    if (in.mnem == QStringLiteral("pop") && !in.op0.isEmpty())
      return QStringLiteral("%1 = /*pop*/;");
    if ((in.mnem == QStringLiteral("push") || in.mnem == QStringLiteral("pop")) &&
        (in.op0.contains(QStringLiteral("rbp"), Qt::CaseInsensitive) ||
         in.op0.contains(QStringLiteral("ebp"), Qt::CaseInsensitive)))
      return QStringLiteral("// prologue/epilogue");
    return QStringLiteral("// %1").arg(in.text);
  };

  QStringList out;
  const QString proto = functionPrototypeAt(fnStart);
  const QString sym = symbolNameFromAddress(fnStart);
  QString title = proto;
  if (title.isEmpty()) {
    if (!sym.isEmpty()) {
      title = sym;
      const int plus = title.indexOf(QLatin1Char('+'));
      if (plus > 0) title = title.left(plus);
      title += bits == 64 ? QStringLiteral("(/*rcx,rdx,r8,r9*/)")
                          : QStringLiteral("(/*stdcall args*/)");
    } else {
      title = QStringLiteral("sub_%1(%2)")
                  .arg(fnStart, 0, 16)
                  .arg(bits == 64 ? QStringLiteral("/*x64*/") : QStringLiteral("/*x86*/"));
    }
  }
  out << QStringLiteral("// decompiler: cfg-lift (fallback) · %1").arg(how);
  out << QStringLiteral("// range 0x%1 .. 0x%2 · tip=0x%3 · %4-bit")
             .arg(fnStart, 0, 16)
             .arg(fnEnd, 0, 16)
             .arg(tip, 0, 16)
             .arg(bits);
  out << QStringLiteral("#include <cstdint>");
  out << QStringLiteral("// machine regs kept as identifiers (rax/rcx/…)");
  if (!title.contains(QLatin1Char('('))) title += QStringLiteral("()");
  out << title + QStringLiteral(" {");
  out << QString();

  constexpr int kMaxBlocks = 400;
  int bb = 0;
  for (quint64 leader : leaders) {
    if (bb >= kMaxBlocks) {
      out << QStringLiteral("  // …块数截断");
      break;
    }
    if (leader < fnStart || leader >= fnEnd) continue;
    int startIdx = -1;
    for (int i = 0; i < static_cast<int>(insns.size()); ++i) {
      if (insns[static_cast<size_t>(i)].addr == leader) {
        startIdx = i;
        break;
      }
    }
    if (startIdx < 0) continue;

    if (leader != fnStart || bb > 0) {
      out << QStringLiteral("%1:").arg(locName(leader));
    }
    out << QStringLiteral("  // basic block %1 @ 0x%2").arg(bb).arg(leader, 0, 16);

    for (int i = startIdx; i < static_cast<int>(insns.size()); ++i) {
      const Insn& in = insns[static_cast<size_t>(i)];
      if (i > startIdx && isLeader(in.addr)) break;
      const Insn* nextPtr = nullptr;
      if (i + 1 < static_cast<int>(insns.size())) {
        const Insn& nxt = insns[static_cast<size_t>(i + 1)];
        if (!(i + 1 > startIdx && isLeader(nxt.addr))) nextPtr = &nxt;
      }
      const QString stmt = lift(in, nextPtr);
      // cmp/test folded with following jcc → skip the jcc
      if (!stmt.isEmpty() && nextPtr && nextPtr->condJmp &&
          (in.mnem == QStringLiteral("cmp") || in.mnem == QStringLiteral("test")) &&
          stmt.startsWith(QStringLiteral("if ("))) {
        out << QStringLiteral("  ") + stmt;
        ++i;  // consume jcc
        const Insn& jc = *nextPtr;
        if (jc.endsBlock || i + 1 >= static_cast<int>(insns.size())) {
          break;
        }
        continue;
      }
      if (!stmt.isEmpty()) out << QStringLiteral("  ") + stmt;
      if (in.endsBlock || i + 1 >= static_cast<int>(insns.size())) {
        if (in.fallThrough && in.next < fnEnd && isLeader(in.next) && !in.condJmp &&
            !in.uncondJmp && !in.isRet) {
          out << QStringLiteral("  goto %1;").arg(locName(in.next));
        }
        break;
      }
    }
    out << QString();
    ++bb;
  }

  out << QStringLiteral("}");
  out << QString();
  out << QStringLiteral("// Notes: memory ops → reinterpret_cast; cmp+jcc → if; call uses fastcall hint.");
  out << QStringLiteral("// Follow 0x / loc_ from the tool window without blocking the main UI.");

  *textOut = out.join(QLatin1Char('\n'));
  return true;
}

namespace {
bool nlReadNt64(HANDLE h, quint64 base, IMAGE_NT_HEADERS64* nt) {
  if (!h || !nt || base == 0) return false;
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE)
    return false;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), nt, sizeof(*nt), &got))
    return false;
  return nt->Signature == IMAGE_NT_SIGNATURE &&
         nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC;
}

bool moduleExportDir(HANDLE h, quint64 base, DWORD* rva, DWORD* size) {
  if (rva) *rva = 0;
  if (size) *size = 0;
  if (!h || base == 0 || !rva || !size) return false;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(h, base, &nt64)) {
    if (nt64.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_EXPORT) return true;
    const auto& dir = nt64.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    *rva = dir.VirtualAddress;
    *size = dir.Size;
    return true;
  }
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE)
    return false;
  IMAGE_NT_HEADERS32 nt32{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32, sizeof(nt32), &got) ||
      nt32.Signature != IMAGE_NT_SIGNATURE ||
      nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
    return false;
  if (nt32.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_EXPORT) return true;
  const auto& dir = nt32.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
  *rva = dir.VirtualAddress;
  *size = dir.Size;
  return true;
}

bool moduleImportDir(HANDLE h, quint64 base, DWORD* rva, bool* pe32) {
  if (rva) *rva = 0;
  if (pe32) *pe32 = false;
  if (!h || base == 0 || !rva || !pe32) return false;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(h, base, &nt64)) {
    if (nt64.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_IMPORT) return true;
    *rva = nt64.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    return true;
  }
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE)
    return false;
  IMAGE_NT_HEADERS32 nt32{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32, sizeof(nt32), &got) ||
      nt32.Signature != IMAGE_NT_SIGNATURE ||
      nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
    return false;
  *pe32 = true;
  if (nt32.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_IMPORT) return true;
  *rva = nt32.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
  return true;
}

bool moduleTlsDir(HANDLE h, quint64 base, DWORD* rva, bool* pe32) {
  if (rva) *rva = 0;
  if (pe32) *pe32 = false;
  if (!h || base == 0 || !rva || !pe32) return false;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(h, base, &nt64)) {
    if (nt64.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_TLS) return true;
    *rva = nt64.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress;
    return true;
  }
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE)
    return false;
  IMAGE_NT_HEADERS32 nt32{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32, sizeof(nt32), &got) ||
      nt32.Signature != IMAGE_NT_SIGNATURE ||
      nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
    return false;
  *pe32 = true;
  if (nt32.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_TLS) return true;
  *rva = nt32.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress;
  return true;
}

bool moduleRelocDir(HANDLE h, quint64 base, DWORD* rva, DWORD* size) {
  if (rva) *rva = 0;
  if (size) *size = 0;
  if (!h || base == 0 || !rva || !size) return false;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(h, base, &nt64)) {
    if (nt64.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_BASERELOC) return true;
    const auto& dir = nt64.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    *rva = dir.VirtualAddress;
    *size = dir.Size;
    return true;
  }
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE)
    return false;
  IMAGE_NT_HEADERS32 nt32{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32, sizeof(nt32), &got) ||
      nt32.Signature != IMAGE_NT_SIGNATURE ||
      nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
    return false;
  if (nt32.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_BASERELOC) return true;
  const auto& dir = nt32.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
  *rva = dir.VirtualAddress;
  *size = dir.Size;
  return true;
}

bool moduleDebugDir(HANDLE h, quint64 base, DWORD* rva, DWORD* size) {
  if (rva) *rva = 0;
  if (size) *size = 0;
  if (!h || base == 0 || !rva || !size) return false;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(h, base, &nt64)) {
    if (nt64.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_DEBUG) return true;
    const auto& dir = nt64.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG];
    *rva = dir.VirtualAddress;
    *size = dir.Size;
    return true;
  }
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE)
    return false;
  IMAGE_NT_HEADERS32 nt32{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32, sizeof(nt32), &got) ||
      nt32.Signature != IMAGE_NT_SIGNATURE ||
      nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
    return false;
  if (nt32.OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_DEBUG) return true;
  const auto& dir = nt32.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG];
  *rva = dir.VirtualAddress;
  *size = dir.Size;
  return true;
}
}  // namespace

bool DebugBackendClient::toolModuleBaseForTip(quint64 tip, quint64* baseOut, quint64* sizeOut,
                                              QString* errorOut) const {
  if (baseOut) *baseOut = 0;
  if (sizeOut) *sizeOut = 0;
  if (errorOut) errorOut->clear();
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  if (tip == 0) tip = currentCip();
  if (tip == 0) {
    if (errorOut) *errorOut = QStringLiteral("无 tip/CIP");
    return false;
  }
  HMODULE mods[1024] = {};
  DWORD needed = 0;
  if (!EnumProcessModules(pi->hProcess, mods, sizeof(mods), &needed)) {
    if (errorOut) *errorOut = QStringLiteral("EnumProcessModules 失败");
    return false;
  }
  const unsigned count = needed / sizeof(HMODULE);
  for (unsigned i = 0; i < count; ++i) {
    MODULEINFO mi{};
    if (!GetModuleInformation(pi->hProcess, mods[i], &mi, sizeof(mi))) continue;
    const quint64 base = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
    const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
    if (tip >= base && tip < base + sz) {
      if (baseOut) *baseOut = base;
      if (sizeOut) *sizeOut = sz;
      return true;
    }
  }
  if (errorOut) *errorOut = QStringLiteral("tip 不在已知模块");
  return false;
}

QString DebugBackendClient::lastExceptionBrief() const {
  const quint32 code = lastExceptionCode_.load();
  const quint64 addr = lastExceptionAddress_.load();
  if (code == 0 && addr == 0) return QStringLiteral("（本会话还没有异常事件）");
  const bool first = lastExceptionFirstChance_.load();
  return QStringLiteral("%1异常  code=0x%2  @0x%3")
      .arg(first ? QStringLiteral("一次") : QStringLiteral("二次"))
      .arg(fmtHex(code, 8))
      .arg(fmtHex(addr));
}

bool DebugBackendClient::resolveSehCovering(quint64 tip, SehCoveringInfo* out,
                                            QString* errorOut) const {
  if (out) *out = {};
  if (errorOut) errorOut->clear();
  if (!out) {
    if (errorOut) *errorOut = QStringLiteral("内部：输出指针空");
    return false;
  }
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  if (tip == 0) tip = currentCip();
  if (tip == 0) {
    if (errorOut) *errorOut = QStringLiteral("无 tip/CIP");
    return false;
  }
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) return false;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  IMAGE_NT_HEADERS64 nt{};
  const bool pe64 = nlReadNt64(pi->hProcess, base, &nt);
  if (pe64) {
    const auto& exc = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if (exc.VirtualAddress != 0 && exc.Size >= sizeof(RUNTIME_FUNCTION)) {
      const DWORD nEnt = exc.Size / sizeof(RUNTIME_FUNCTION);
      const DWORD nMax = nEnt > 8000 ? 8000 : nEnt;
      const quint64 tipRva = tip - base;
      RUNTIME_FUNCTION hit{};
      bool found = false;
      SIZE_T got = 0;
      for (DWORD i = 0; i < nMax; ++i) {
        RUNTIME_FUNCTION rf{};
        if (!MemoryReadSafe(pi->hProcess,
                            reinterpret_cast<LPVOID>(base + exc.VirtualAddress +
                                                     i * sizeof(RUNTIME_FUNCTION)),
                            &rf, sizeof(rf), &got) ||
            got != sizeof(rf))
          break;
        if (tipRva < rf.BeginAddress || tipRva >= rf.EndAddress) continue;
        hit = rf;
        found = true;
        break;
      }
      if (found) {
        out->found = true;
        out->begin = base + hit.BeginAddress;
        out->end = base + hit.EndAddress;
        out->unwindInfo = hit.UnwindData ? (base + hit.UnwindData) : 0;

        // 解 UNWIND_INFO → ExceptionHandler；遇 CHAININFO 沿链跟（常见于 MSVC）
        quint64 unwindVa = out->unwindInfo;
        for (int depth = 0; depth < 16 && unwindVa != 0; ++depth) {
          unsigned char hdr[4] = {};
          SIZE_T hg = 0;
          if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(unwindVa), hdr, sizeof(hdr),
                              &hg) ||
              hg != sizeof(hdr))
            break;
          const unsigned flags = static_cast<unsigned>(hdr[0] >> 3);
          const unsigned countCodes = hdr[2];
          constexpr unsigned kEhandler = 0x1;
          constexpr unsigned kUhandler = 0x2;
          constexpr unsigned kChain = 0x4;
          const unsigned codeBytes = ((countCodes + 1u) & ~1u) * 2u;
          const quint64 afterCodes = unwindVa + 4ull + codeBytes;
          if ((flags & kChain) != 0) {
            RUNTIME_FUNCTION chained{};
            SIZE_T cg = 0;
            if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(afterCodes), &chained,
                                sizeof(chained), &cg) ||
                cg != sizeof(chained) || chained.UnwindData == 0)
              break;
            unwindVa = base + chained.UnwindData;
            continue;
          }
          if ((flags & (kEhandler | kUhandler)) != 0) {
            DWORD handlerRva = 0;
            SIZE_T rg = 0;
            if (MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(afterCodes), &handlerRva,
                               sizeof(handlerRva), &rg) &&
                rg == sizeof(handlerRva) && handlerRva != 0) {
              out->handler = base + handlerRva;
            }
          }
          break;
        }

        const QString mod = moduleShortNameFromAddress(out->begin);
        const QString sym = symbolNameFromAddress(out->begin);
        QStringList parts;
        parts << QStringLiteral("函数 0x%1 .. 0x%2")
                     .arg(fmtHex(out->begin))
                     .arg(fmtHex(out->end));
        if (tip >= out->begin && tip < out->end) {
          parts << QStringLiteral("tip=+0x%1/%2")
                       .arg(fmtHex(tip - out->begin))
                       .arg(fmtHex(out->end - out->begin));
        }
        if (!mod.isEmpty()) parts << mod;
        if (!sym.isEmpty()) parts << sym;
        if (out->handler != 0)
          parts << QStringLiteral("handler=0x%1").arg(fmtHex(out->handler));
        else
          parts << QStringLiteral("无异常 handler 标志");
        out->summary = parts.join(QStringLiteral(" · "));
        return true;
      }
    }
  }

  // x86 / Wow64：TEB ExceptionList 链头 + 首 handler（与列表 ★当前 对读）
  const bool code32 =
#if defined(_WIN64)
      debuggerSeesWow32(pi->hProcess);
#else
      true;
#endif
  if (!code32) {
    if (errorOut)
      *errorOut = pe64 ? QStringLiteral("tip 不在任何 RUNTIME_FUNCTION 里")
                       : QStringLiteral("读 PE 头失败且非 32 位目标");
    return false;
  }
  if (!pi->hThread) {
    if (errorOut) *errorOut = QStringLiteral("无当前线程");
    return false;
  }
  DWORD head = 0;
  SIZE_T gotHead = 0;
#if defined(_WIN64)
  WOW64_CONTEXT wctx{};
  if (!readWow64Full(pi->hThread, &wctx) || wctx.SegFs == 0) {
    if (errorOut) *errorOut = QStringLiteral("读不出 Wow64 FS/ExceptionList");
    return false;
  }
  WOW64_LDT_ENTRY sel{};
  if (!Wow64GetThreadSelectorEntry(pi->hThread, wctx.SegFs, &sel)) {
    if (errorOut) *errorOut = QStringLiteral("读不出 Wow64 选择子");
    return false;
  }
  const DWORD fsBase = static_cast<DWORD>(sel.BaseLow) |
                       (static_cast<DWORD>(sel.HighWord.Bytes.BaseMid) << 16) |
                       (static_cast<DWORD>(sel.HighWord.Bytes.BaseHi) << 24);
  if (fsBase == 0 ||
      !MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(static_cast<uintptr_t>(fsBase)), &head,
                      sizeof(head), &gotHead)) {
    if (errorOut) *errorOut = QStringLiteral("读不出 ExceptionList");
    return false;
  }
#else
  using NtQit = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
  auto ntQit = reinterpret_cast<NtQit>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread"));
  struct Tbi {
    LONG ExitStatus;
    PVOID TebBaseAddress;
    PVOID UniqueProcess;
    PVOID UniqueThread;
    ULONG_PTR AffinityMask;
    LONG Priority;
    LONG BasePriority;
  } tbi{};
  ULONG ret = 0;
  if (!ntQit || ntQit(pi->hThread, 0, &tbi, sizeof(tbi), &ret) < 0 || !tbi.TebBaseAddress ||
      !MemoryReadSafe(pi->hProcess, tbi.TebBaseAddress, &head, sizeof(head), &gotHead)) {
    if (errorOut) *errorOut = QStringLiteral("读不出 ExceptionList");
    return false;
  }
#endif
  if (head == 0 || head == 0xFFFFFFFFu) {
    if (errorOut) *errorOut = QStringLiteral("这一线程没有 SEH 链");
    return false;
  }
  DWORD next = 0;
  DWORD handler = 0;
  SIZE_T gotRec = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(static_cast<uintptr_t>(head)), &next,
                      sizeof(next), &gotRec) ||
      !MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(static_cast<uintptr_t>(head + 4)),
                      &handler, sizeof(handler), &gotRec)) {
    if (errorOut) *errorOut = QStringLiteral("读不出链头记录");
    return false;
  }
  out->found = true;
  out->begin = head;  // 链头 EXCEPTION_REGISTRATION_RECORD*
  out->end = 0;
  out->handler = handler;
  out->unwindInfo = 0;
  const QString mod = moduleShortNameFromAddress(handler);
  out->summary = QStringLiteral("ExceptionList=0x%1 · 首 handler=0x%2%3")
                     .arg(fmtHex(head))
                     .arg(fmtHex(handler))
                     .arg(mod.isEmpty() ? QString() : QStringLiteral(" · ") + mod);
  return true;
}

bool DebugBackendClient::buildSehRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                                      QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  quint64 base = 0, size = 0;
  const bool haveMod = toolModuleBaseForTip(tip, &base, &size, errorOut);
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  IMAGE_NT_HEADERS64 ntProbe{};
  if (haveMod && pi && pi->hProcess && nlReadNt64(pi->hProcess, base, &ntProbe)) {
    const auto& exc = ntProbe.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if (exc.VirtualAddress == 0 || exc.Size < sizeof(RUNTIME_FUNCTION)) {
      if (errorOut) *errorOut = QStringLiteral("无 .pdata");
      return false;
    }
    const DWORD nEnt = exc.Size / sizeof(RUNTIME_FUNCTION);
    const DWORD nMax = nEnt > 2000 ? 2000 : nEnt;
    SIZE_T got = 0;
    const QString pdataMod = moduleShortNameFromAddress(base);
    const QString pdataTail =
        pdataMod.isEmpty() ? QStringLiteral("（不在模块里）") : pdataMod;
    SehCoveringInfo coverInfo;
    resolveSehCovering(tip, &coverInfo, nullptr);
    QString coverRow;
    quint64 coverBegin = 0;
    for (DWORD i = 0; i < nMax; ++i) {
      RUNTIME_FUNCTION rf{};
      if (!MemoryReadSafe(pi->hProcess,
                          reinterpret_cast<LPVOID>(base + exc.VirtualAddress +
                                                   i * sizeof(RUNTIME_FUNCTION)),
                          &rf, sizeof(rf), &got) ||
          got != sizeof(rf))
        break;
      const quint64 begin = base + rf.BeginAddress;
      const quint64 end = base + rf.EndAddress;
      const quint64 span = (end > begin) ? (end - begin) : 0;
      QString row = QStringLiteral("#%1  0x%2 .. 0x%3  sz=0x%4  %5")
                        .arg(i)
                        .arg(fmtHex(begin))
                        .arg(fmtHex(end))
                        .arg(fmtHex(span))
                        .arg(pdataTail);
      const bool covers = tip != 0 && tip >= begin && tip < end;
      if (covers) {
        row += QStringLiteral("  tip=+0x%1").arg(fmtHex(tip - begin));
        if (coverInfo.handler != 0 && coverInfo.begin == begin)
          row += QStringLiteral("  handler=0x%1").arg(fmtHex(coverInfo.handler));
        row = QStringLiteral("★当前 ") + row;
        if (coverBegin == 0) {
          coverRow = row;
          coverBegin = begin;
        }
      }
      rows->append(row);
      addrs->append(begin);
    }
    if (rows->isEmpty()) {
      if (errorOut) *errorOut = QStringLiteral("0 条 RUNTIME_FUNCTION");
      return false;
    }
    // 表头 + 当前命中置顶：小白一眼看到「我该跟哪条」
    if (coverBegin != 0) {
      for (int i = 0; i < rows->size(); ++i) {
        if (rows->at(i) == coverRow) {
          rows->removeAt(i);
          addrs->removeAt(i);
          break;
        }
      }
      rows->prepend(coverRow);
      addrs->prepend(coverBegin);
      rows->prepend(QStringLiteral(
          "（小白）当前指令落在下面 ★当前 那条函数范围 · 双击跟函数头 · 共约 %1 条")
                        .arg(nEnt));
    } else {
      rows->prepend(QStringLiteral(
          "（小白）.pdata 函数范围表 · 双击跟函数头 · 显示 %1 / 共约 %2 · tip 未命中条目")
                        .arg(rows->size())
                        .arg(nEnt));
    }
    addrs->prepend(0);
    return true;
  }
  const bool code32 =
#if defined(_WIN64)
      pi && pi->hProcess && debuggerSeesWow32(pi->hProcess);
#else
      true;
#endif
  if (!code32) {
    if (!haveMod) return false;
    if (errorOut) *errorOut = QStringLiteral("非 PE64 / 读头失败");
    return false;
  }
  if (!pi || !pi->hProcess || !pi->hThread) {
    if (errorOut) *errorOut = QStringLiteral("读不出 32 位异常链");
    return false;
  }
  if (errorOut) errorOut->clear();
  const DWORD curTid = GetThreadId(pi->hThread);
  QVector<DWORD> tids;
  if (curTid != 0) tids.push_back(curTid);
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  if (snap != INVALID_HANDLE_VALUE) {
    THREADENTRY32 te{};
    te.dwSize = sizeof(te);
    if (Thread32First(snap, &te)) {
      do {
        if (te.th32OwnerProcessID != debugPid_) continue;
        if (te.th32ThreadID == curTid) continue;
        if (tids.size() >= 32) break;
        tids.push_back(te.th32ThreadID);
      } while (Thread32Next(snap, &te));
    }
    CloseHandle(snap);
  }
  if (tids.isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("读不出 32 位异常链");
    return false;
  }
#if !defined(_WIN64)
  using NtQit = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
  auto ntQit = reinterpret_cast<NtQit>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread"));
#endif
  auto readHead = [&](HANDLE th, DWORD* headOut) -> bool {
    if (!th || !headOut) return false;
    *headOut = 0;
#if defined(_WIN64)
    WOW64_CONTEXT wctx{};
    if (!readWow64Full(th, &wctx) || wctx.SegFs == 0) return false;
    WOW64_LDT_ENTRY sel{};
    if (!Wow64GetThreadSelectorEntry(th, wctx.SegFs, &sel)) return false;
    const DWORD fsBase = static_cast<DWORD>(sel.BaseLow) |
                         (static_cast<DWORD>(sel.HighWord.Bytes.BaseMid) << 16) |
                         (static_cast<DWORD>(sel.HighWord.Bytes.BaseHi) << 24);
    SIZE_T got = 0;
    return fsBase != 0 &&
           MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(static_cast<uintptr_t>(fsBase)),
                          headOut, sizeof(DWORD), &got);
#else
    struct Tbi {
      LONG ExitStatus;
      PVOID TebBaseAddress;
      PVOID UniqueProcess;
      PVOID UniqueThread;
      ULONG_PTR AffinityMask;
      LONG Priority;
      LONG BasePriority;
    } tbi{};
    ULONG ret = 0;
    SIZE_T got = 0;
    return ntQit && ntQit(th, 0, &tbi, sizeof(tbi), &ret) >= 0 && tbi.TebBaseAddress &&
           MemoryReadSafe(pi->hProcess, tbi.TebBaseAddress, headOut, sizeof(DWORD), &got);
#endif
  };
  const bool onlyCurrent = tids.size() == 1;
  QString curHeadLine;
  quint64 curFirstHandler = 0;
  for (DWORD tid : tids) {
    const bool current = tid == curTid;
    HANDLE th = current ? pi->hThread
                        : OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, tid);
    DWORD head = 0;
    const bool got = th && readHead(th, &head);
    if (!current && th) CloseHandle(th);
    if (onlyCurrent && current && !got) {
      if (errorOut) *errorOut = QStringLiteral("读不出 32 位异常链");
      return false;
    }
    if (onlyCurrent && current && (head == 0 || head == 0xFFFFFFFFu)) {
      if (errorOut) *errorOut = QStringLiteral("这一线程没有 SEH 链");
      return false;
    }
    rows->append(current ? QStringLiteral("TID=%1  当前 · ExceptionList=0x%2")
                               .arg(tid)
                               .arg(fmtHex(head))
                         : QStringLiteral("TID=%1").arg(tid));
    addrs->append(0);
    if (!got) {
      rows->append(QStringLiteral("读不出 32 位异常链"));
      addrs->append(0);
      continue;
    }
    if (head == 0 || head == 0xFFFFFFFFu) {
      rows->append(QStringLiteral("这一线程没有 SEH 链"));
      addrs->append(0);
      continue;
    }
    DWORD rec = head;
    int shown = 0;
    for (int i = 0; i < 64; ++i) {
      if (rec == 0 || rec == 0xFFFFFFFFu) break;
      DWORD next = 0;
      DWORD handler = 0;
      SIZE_T gotRec = 0;
      if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(static_cast<uintptr_t>(rec)),
                          &next, sizeof(next), &gotRec) ||
          !MemoryReadSafe(pi->hProcess,
                          reinterpret_cast<LPVOID>(static_cast<uintptr_t>(rec + 4)), &handler,
                          sizeof(handler), &gotRec))
        break;
      const QString mod = moduleShortNameFromAddress(handler);
      QString row = QStringLiteral("seh#%1  handler=0x%2  next=0x%3  %4")
                        .arg(i)
                        .arg(fmtHex(handler))
                        .arg(fmtHex(next))
                        .arg(mod.isEmpty() ? QStringLiteral("（不在模块里）") : mod);
      if (current && i == 0) {
        row = QStringLiteral("★当前 ") + row;
        curHeadLine = row;
        curFirstHandler = handler;
      }
      rows->append(row);
      addrs->append(handler);
      ++shown;
      if (next == 0 || next == 0xFFFFFFFFu || next == rec) break;
      rec = next;
    }
    if (shown == 0) {
      rows->append(QStringLiteral("这一线程没有 SEH 链"));
      addrs->append(0);
    }
  }
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("读不出 32 位异常链");
    return false;
  }
  if (curFirstHandler != 0 && !curHeadLine.isEmpty()) {
    for (int i = 0; i < rows->size(); ++i) {
      if (rows->at(i) == curHeadLine) {
        rows->removeAt(i);
        addrs->removeAt(i);
        break;
      }
    }
    rows->prepend(curHeadLine);
    addrs->prepend(curFirstHandler);
    rows->prepend(
        QStringLiteral("（小白）x86 SEH 链 · ★当前=当前线程链头 handler · 与 TEB ExceptionList 同头 · "
                       "双击跟 handler"));
    addrs->prepend(0);
  } else {
    rows->prepend(QStringLiteral("（小白）x86 SEH 链 · 双击 handler 跟跳"));
    addrs->prepend(0);
  }
  return true;
}

bool DebugBackendClient::buildSectionRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                                          QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE) {
    if (errorOut) *errorOut = QStringLiteral("读 DOS 失败");
    return false;
  }
  WORD nSec = 0;
  WORD optSize = 0;
  quint64 optOff = offsetof(IMAGE_NT_HEADERS64, OptionalHeader);
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(pi->hProcess, base, &nt64)) {
    nSec = nt64.FileHeader.NumberOfSections;
    optSize = nt64.FileHeader.SizeOfOptionalHeader;
  } else {
    IMAGE_NT_HEADERS32 nt32{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32,
                        sizeof(nt32), &got) ||
        nt32.Signature != IMAGE_NT_SIGNATURE ||
        nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
      if (errorOut) *errorOut = QStringLiteral("读 NT 失败（需 PE64）");
      return false;
    }
    nSec = nt32.FileHeader.NumberOfSections;
    optSize = nt32.FileHeader.SizeOfOptionalHeader;
    optOff = offsetof(IMAGE_NT_HEADERS32, OptionalHeader);
  }
  const quint64 secOff = base + dos.e_lfanew + optOff + optSize;
  for (WORD i = 0; i < nSec && i < 96; ++i) {
    IMAGE_SECTION_HEADER sh{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(secOff + i * sizeof(sh)), &sh,
                        sizeof(sh), &got))
      break;
    char name[9] = {};
    memcpy(name, sh.Name, 8);
    const quint64 va = base + sh.VirtualAddress;
    rows->append(QStringLiteral("%1  VA=0x%2  VSz=0x%3  char=0x%4")
                     .arg(QString::fromLatin1(name))
                     .arg(va, 0, 16)
                     .arg(sh.Misc.VirtualSize, 0, 16)
                     .arg(sh.Characteristics, 0, 16));
    addrs->append(va);
  }
  return !rows->isEmpty();
}

bool DebugBackendClient::buildEntryAddr(quint64 tip, quint64* entryOut, QString* labelOut,
                                        QString* errorOut) const {
  if (entryOut) *entryOut = 0;
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  DWORD entryRva = 0;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(pi->hProcess, base, &nt64)) {
    entryRva = nt64.OptionalHeader.AddressOfEntryPoint;
  } else {
    IMAGE_DOS_HEADER dos{};
    SIZE_T got = 0;
    IMAGE_NT_HEADERS32 nt32{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE ||
        !MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32,
                        sizeof(nt32), &got) ||
        nt32.Signature != IMAGE_NT_SIGNATURE ||
        nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
      if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
      return false;
    }
    entryRva = nt32.OptionalHeader.AddressOfEntryPoint;
  }
  const quint64 entry = base + entryRva;
  if (entryOut) *entryOut = entry;
  if (labelOut)
    *labelOut = QStringLiteral("Entry 0x%1 (RVA 0x%2)").arg(entry, 0, 16).arg(entryRva, 0, 16);
  return entry != 0;
}

bool DebugBackendClient::moduleEntryVa(quint64 moduleBase, quint64* entryOut,
                                       QString* errorOut) const {
  if (entryOut) *entryOut = 0;
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("请先进入调试");
    return false;
  }
  if (moduleBase == 0) {
    if (errorOut) *errorOut = QStringLiteral("请先选中模块");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("读不到入口");
    return false;
  }
  HANDLE h = pi->hProcess;
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase), &dos, sizeof(dos), &got) ||
      got != sizeof(dos) || dos.e_magic != IMAGE_DOS_SIGNATURE) {
    if (errorOut) *errorOut = QStringLiteral("这一模块没有入口");
    return false;
  }
  quint32 rva = 0;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(h, moduleBase, &nt64)) {
    rva = nt64.OptionalHeader.AddressOfEntryPoint;
  } else {
    IMAGE_NT_HEADERS32 nt32{};
    if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + dos.e_lfanew), &nt32, sizeof(nt32),
                        &got) ||
        nt32.Signature != IMAGE_NT_SIGNATURE ||
        nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
      if (errorOut) *errorOut = QStringLiteral("这一模块没有入口");
      return false;
    }
    rva = nt32.OptionalHeader.AddressOfEntryPoint;
  }
  if (rva == 0) {
    if (errorOut) *errorOut = QStringLiteral("这一模块没有入口");
    return false;
  }
  const quint64 entry = moduleBase + rva;
  if (entry == 0 || entry == moduleBase) {
    if (errorOut) *errorOut = QStringLiteral("这一模块没有入口");
    return false;
  }
  if (entryOut) *entryOut = entry;
  return true;
}

bool DebugBackendClient::buildImportRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                                         QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  DWORD importRva = 0;
  bool pe32 = false;
  if (!moduleImportDir(pi->hProcess, base, &importRva, &pe32)) {
    if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
    return false;
  }
  if (importRva == 0) {
    if (errorOut) *errorOut = QStringLiteral("无导入目录");
    return false;
  }
  const int stride = pe32 ? 4 : static_cast<int>(sizeof(ULONGLONG));
  const quint64 ordFlag = pe32 ? (1ull << 31) : (1ull << 63);
  SIZE_T got = 0;
  int shown = 0;
  for (DWORD di = 0; di < 256 && shown < 800; ++di) {
    IMAGE_IMPORT_DESCRIPTOR desc{};
    if (!MemoryReadSafe(pi->hProcess,
                        reinterpret_cast<LPVOID>(base + importRva + di * sizeof(desc)), &desc,
                        sizeof(desc), &got) ||
        desc.Name == 0)
      break;
    char dll[128] = {};
    MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + desc.Name), dll, sizeof(dll) - 1,
                   &got);
    const QString dllName = QString::fromLatin1(dll);
    quint64 thunk = base + (desc.FirstThunk ? desc.FirstThunk : desc.OriginalFirstThunk);
    for (int ti = 0; ti < 256 && shown < 800; ++ti) {
      quint64 entry = 0;
      if (pe32) {
        DWORD e32 = 0;
        if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(thunk + ti * stride), &e32,
                            sizeof(e32), &got) ||
            e32 == 0)
          break;
        entry = e32;
      } else {
        ULONGLONG e64 = 0;
        if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(thunk + ti * stride), &e64,
                            sizeof(e64), &got) ||
            e64 == 0)
          break;
        entry = e64;
      }
      QString fn = QStringLiteral("ord?");
      if ((entry & ordFlag) == 0) {
        char name[128] = {};
        // IMAGE_IMPORT_BY_NAME at base+entry, skip Hint
        MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + static_cast<DWORD>(entry) + 2),
                       name, sizeof(name) - 1, &got);
        fn = QString::fromLatin1(name);
      } else {
        fn = QStringLiteral("ord#%1").arg(entry & 0xffff);
      }
      const quint64 iat = base + desc.FirstThunk + static_cast<quint64>(ti) * static_cast<quint64>(stride);
      rows->append(QStringLiteral("%1!%2  IAT=0x%3").arg(dllName).arg(fn).arg(iat, 0, 16));
      addrs->append(iat);
      ++shown;
    }
  }
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("0 导入");
    return false;
  }
  return true;
}

bool DebugBackendClient::buildStringRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                                         QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return false;
  }
  if (size > 8ull * 1024 * 1024) size = 8ull * 1024 * 1024;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  std::vector<unsigned char> mem(static_cast<size_t>(size));
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), mem.data(),
                      static_cast<SIZE_T>(size), &got) ||
      got < 8) {
    if (errorOut) *errorOut = QStringLiteral("读模块失败");
    return false;
  }
  constexpr int kMax = 400;
  int found = 0;
  size_t i = 0;
  while (i + 4 < got && found < kMax) {
    if (mem[i] >= 32 && mem[i] < 127) {
      size_t j = i;
      while (j < got && mem[j] >= 32 && mem[j] < 127) ++j;
      if (j - i >= 5 && j - i < 200) {
        const QString s = QString::fromLatin1(reinterpret_cast<const char*>(mem.data() + i),
                                              static_cast<int>(j - i));
        rows->append(QStringLiteral("0x%1  \"%2\"").arg(base + i, 0, 16).arg(s));
        addrs->append(base + i);
        ++found;
      }
      i = j + 1;
    } else {
      ++i;
    }
  }
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("未找到 ASCII 串");
    return false;
  }
  return true;
}

bool DebugBackendClient::buildTlsCallbackRows(quint64 tip, QStringList* rows,
                                              QVector<quint64>* addrs, QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  DWORD tlsRva = 0;
  bool pe32 = false;
  if (!moduleTlsDir(pi->hProcess, base, &tlsRva, &pe32)) {
    if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
    return false;
  }
  if (tlsRva == 0) {
    if (errorOut) *errorOut = QStringLiteral("无 TLS 目录");
    return false;
  }
  quint64 callbacks = 0;
  SIZE_T got = 0;
  if (pe32) {
    IMAGE_TLS_DIRECTORY32 tls{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + tlsRva), &tls, sizeof(tls),
                        &got)) {
      if (errorOut) *errorOut = QStringLiteral("读 TLS 失败");
      return false;
    }
    callbacks = tls.AddressOfCallBacks;
  } else {
    IMAGE_TLS_DIRECTORY64 tls{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + tlsRva), &tls, sizeof(tls),
                        &got)) {
      if (errorOut) *errorOut = QStringLiteral("读 TLS 失败");
      return false;
    }
    callbacks = tls.AddressOfCallBacks;
  }
  if (callbacks == 0) {
    if (errorOut) *errorOut = QStringLiteral("无 TLS 回调表");
    return false;
  }
  const int stride = pe32 ? 4 : static_cast<int>(sizeof(ULONGLONG));
  for (int i = 0; i < 64; ++i) {
    quint64 cb = 0;
    if (pe32) {
      DWORD c32 = 0;
      if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(callbacks + i * stride), &c32,
                          sizeof(c32), &got) ||
          c32 == 0)
        break;
      cb = c32;
    } else {
      ULONGLONG c64 = 0;
      if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(callbacks + i * stride), &c64,
                          sizeof(c64), &got) ||
          c64 == 0)
        break;
      cb = c64;
    }
    rows->append(QStringLiteral("TLS cb#%1  0x%2").arg(i).arg(cb, 0, 16));
    addrs->append(cb);
  }
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("0 回调");
    return false;
  }
  return true;
}

bool DebugBackendClient::buildRelocHeadRows(quint64 tip, QStringList* rows,
                                            QVector<quint64>* addrs, QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  DWORD relocRva = 0;
  DWORD relocSize = 0;
  if (!moduleRelocDir(pi->hProcess, base, &relocRva, &relocSize)) {
    if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
    return false;
  }
  if (relocRva == 0 || relocSize == 0) {
    if (errorOut) *errorOut = QStringLiteral("无重定位目录");
    return false;
  }
  SIZE_T got = 0;
  DWORD off = 0;
  int n = 0;
  while (off + sizeof(IMAGE_BASE_RELOCATION) <= relocSize && n < 200) {
    IMAGE_BASE_RELOCATION blk{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + relocRva + off), &blk,
                        sizeof(blk), &got) ||
        blk.SizeOfBlock < sizeof(IMAGE_BASE_RELOCATION))
      break;
    const quint64 page = base + blk.VirtualAddress;
    const DWORD count = (blk.SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
    rows->append(QStringLiteral("page 0x%1  entries≈%2  block=0x%3")
                     .arg(page, 0, 16)
                     .arg(count)
                     .arg(blk.SizeOfBlock, 0, 16));
    addrs->append(page);
    off += blk.SizeOfBlock;
    ++n;
  }
  return !rows->isEmpty();
}

bool DebugBackendClient::buildDebugDirRows(quint64 tip, QStringList* rows,
                                           QString* errorOut) const {
  if (rows) rows->clear();
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  DWORD debugRva = 0;
  DWORD debugSize = 0;
  if (!moduleDebugDir(pi->hProcess, base, &debugRva, &debugSize)) {
    if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
    return false;
  }
  if (debugRva == 0 || debugSize < sizeof(IMAGE_DEBUG_DIRECTORY)) {
    if (errorOut) *errorOut = QStringLiteral("无调试目录");
    return false;
  }
  const DWORD n = debugSize / sizeof(IMAGE_DEBUG_DIRECTORY);
  SIZE_T got = 0;
  for (DWORD i = 0; i < n && i < 32; ++i) {
    IMAGE_DEBUG_DIRECTORY dd{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + debugRva + i * sizeof(dd)),
                        &dd, sizeof(dd), &got))
      break;
    rows->append(QStringLiteral("#%1 type=%2 addr=0x%3 size=0x%4")
                     .arg(i)
                     .arg(dd.Type)
                     .arg(base + dd.AddressOfRawData, 0, 16)
                     .arg(dd.SizeOfData, 0, 16));
  }
  return !rows->isEmpty();
}

QString DebugBackendClient::buildPeSummary(quint64 tip, QString* errorOut) const {
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return {};
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return {};
  }
  DWORD sizeOfImage = 0;
  DWORD entryRva = 0;
  WORD sections = 0;
  WORD subsystem = 0;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(pi->hProcess, base, &nt64)) {
    sizeOfImage = nt64.OptionalHeader.SizeOfImage;
    entryRva = nt64.OptionalHeader.AddressOfEntryPoint;
    sections = nt64.FileHeader.NumberOfSections;
    subsystem = nt64.OptionalHeader.Subsystem;
  } else {
    IMAGE_DOS_HEADER dos{};
    SIZE_T got = 0;
    IMAGE_NT_HEADERS32 nt32{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE ||
        !MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32,
                        sizeof(nt32), &got) ||
        nt32.Signature != IMAGE_NT_SIGNATURE ||
        nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
      if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
      return {};
    }
    sizeOfImage = nt32.OptionalHeader.SizeOfImage;
    entryRva = nt32.OptionalHeader.AddressOfEntryPoint;
    sections = nt32.FileHeader.NumberOfSections;
    subsystem = nt32.OptionalHeader.Subsystem;
  }
  wchar_t path[MAX_PATH] = {};
  QString pathStr = QStringLiteral("?");
  HMODULE mods[1024] = {};
  DWORD needed = 0;
  if (EnumProcessModules(pi->hProcess, mods, sizeof(mods), &needed)) {
    for (unsigned i = 0; i < needed / sizeof(HMODULE); ++i) {
      if (reinterpret_cast<quintptr>(mods[i]) == base) {
        if (GetModuleFileNameExW(pi->hProcess, mods[i], path, MAX_PATH))
          pathStr = QString::fromWCharArray(path);
        break;
      }
    }
  }
#if defined(_WIN64)
  if (pathStr == QStringLiteral("?") && debuggerSeesWow32(pi->hProcess)) {
    HMODULE wowMods[1024] = {};
    DWORD wowNeeded = 0;
    if (EnumProcessModulesEx(pi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                             LIST_MODULES_32BIT)) {
      unsigned n32 = wowNeeded / sizeof(HMODULE);
      if (n32 > 1024) n32 = 1024;
      for (unsigned i = 0; i < n32; ++i) {
        if (reinterpret_cast<quintptr>(wowMods[i]) != base) continue;
        if (GetModuleFileNameExW(pi->hProcess, wowMods[i], path, MAX_PATH))
          pathStr = QString::fromWCharArray(path);
        break;
      }
    }
  }
#endif
  return QStringLiteral(
             "PE 摘要（L1）\n路径：%1\n基址：0x%2\n映像大小：0x%3\n入口 RVA：0x%4\n节数：%5\n"
             "子系统：%6\n")
      .arg(pathStr)
      .arg(base, 0, 16)
      .arg(sizeOfImage, 0, 16)
      .arg(entryRva, 0, 16)
      .arg(sections)
      .arg(subsystem);
}

bool DebugBackendClient::buildThreadCipRows(QStringList* rows, QVector<quint64>* addrs,
                                            QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  const quint32 pid = debugPid_;
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  if (snap == INVALID_HANDLE_VALUE) {
    if (errorOut) *errorOut = QStringLiteral("Thread32 失败");
    return false;
  }
  THREADENTRY32 te{};
  te.dwSize = sizeof(te);
  if (Thread32First(snap, &te)) {
    do {
      if (te.th32OwnerProcessID != pid) continue;
      HANDLE th = OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME,
                             FALSE, te.th32ThreadID);
      if (!th) continue;
      CONTEXT ctx{};
      ctx.ContextFlags = CONTEXT_CONTROL;
      const DWORD sus = SuspendThread(th);
      bool okCtx = GetThreadContext(th, &ctx);
      if (sus != static_cast<DWORD>(-1)) ResumeThread(th);
      CloseHandle(th);
      if (!okCtx) continue;
#if defined(_WIN64)
      const quint64 cip = ctx.Rip;
      rows->append(QStringLiteral("TID=%1  RIP=0x%2").arg(te.th32ThreadID).arg(fmtHex(cip)));
#else
      const quint64 cip = ctx.Eip;
      rows->append(QStringLiteral("TID=%1  EIP=0x%2").arg(te.th32ThreadID).arg(fmtHex(cip)));
#endif
      addrs->append(cip);
    } while (Thread32Next(snap, &te));
  }
  CloseHandle(snap);
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("0 线程 CIP");
    return false;
  }
  return true;
}

QString DebugBackendClient::buildAntiDebugHint(QString* errorOut) const {
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return {};
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return {};
  }
  using NtQip = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
  static NtQip pNtQip = reinterpret_cast<NtQip>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationProcess"));
  if (!pNtQip) {
    if (errorOut) *errorOut = QStringLiteral("无 NtQueryInformationProcess");
    return {};
  }
  struct PBI {
    PVOID Reserved1;
    PVOID PebBaseAddress;
    PVOID Reserved2[2];
    ULONG_PTR UniqueProcessId;
    PVOID Reserved3;
  } pbi{};
  ULONG ret = 0;
  if (pNtQip(pi->hProcess, 0 /*ProcessBasicInformation*/, &pbi, sizeof(pbi), &ret) < 0 ||
      !pbi.PebBaseAddress) {
    if (errorOut) *errorOut = QStringLiteral("查 PEB 失败");
    return {};
  }
  // PEB: BeingDebugged at +0x02; NtGlobalFlag at +0xBC (x64)
  BYTE being = 0;
  DWORD ntGlobal = 0;
  SIZE_T got = 0;
  MemoryReadSafe(pi->hProcess, reinterpret_cast<BYTE*>(pbi.PebBaseAddress) + 2, &being, 1, &got);
#if defined(_WIN64)
  MemoryReadSafe(pi->hProcess, reinterpret_cast<BYTE*>(pbi.PebBaseAddress) + 0xBC, &ntGlobal, 4,
                 &got);
#else
  MemoryReadSafe(pi->hProcess, reinterpret_cast<BYTE*>(pbi.PebBaseAddress) + 0x68, &ntGlobal, 4,
                 &got);
#endif
  return QStringLiteral(
             "反调试只读提示（L1）\nPEB=%1\nBeingDebugged=%2\nNtGlobalFlag=0x%3\n"
             "（完整反反调试仍后置）\n")
      .arg(reinterpret_cast<quintptr>(pbi.PebBaseAddress), 0, 16)
      .arg(being)
      .arg(ntGlobal, 0, 16);
}

bool DebugBackendClient::searchHexInModule(quint64 tip, const QByteArray& needle, QStringList* rows,
                                           QVector<quint64>* addrs, QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  if (needle.isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("模式空");
    return false;
  }
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) return false;
  if (size > 8ull * 1024 * 1024) size = 8ull * 1024 * 1024;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  std::vector<unsigned char> mem(static_cast<size_t>(size));
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), mem.data(),
                      static_cast<SIZE_T>(size), &got)) {
    if (errorOut) *errorOut = QStringLiteral("读模块失败");
    return false;
  }
  const auto* hay = mem.data();
  const auto* nd = reinterpret_cast<const unsigned char*>(needle.constData());
  const size_t nlen = static_cast<size_t>(needle.size());
  int hits = 0;
  for (size_t i = 0; i + nlen <= got && hits < 200; ++i) {
    if (memcmp(hay + i, nd, nlen) == 0) {
      rows->append(QStringLiteral("hit 0x%1").arg(base + i, 0, 16));
      addrs->append(base + i);
      ++hits;
    }
  }
  if (hits == 0) {
    if (errorOut) *errorOut = QStringLiteral("无命中");
    return false;
  }
  return true;
}

bool DebugBackendClient::readInsnBytesHex(quint64 addr, QString* hexOut, QString* errorOut) const {
  if (hexOut) hexOut->clear();
  if (!debugging_.load() || addr == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试或址空");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  unsigned char buf[16] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), buf, sizeof(buf), &got) ||
      got < 1) {
    if (errorOut) *errorOut = QStringLiteral("读失败");
    return false;
  }
  const int bits = processCodeBits(pi->hProcess);
  if (bits == 0) {
    if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
    return false;
  }
  Zydis zy(bits == 64);
  if (!zy.Disassemble(addr, buf, got) || zy.Size() == 0) {
    if (errorOut) *errorOut = QStringLiteral("反汇失败");
    return false;
  }
  QStringList parts;
  for (uint8_t i = 0; i < zy.Size(); ++i)
    parts << QStringLiteral("%1").arg(buf[i], 2, 16, QLatin1Char('0')).toUpper();
  if (hexOut) *hexOut = parts.join(QLatin1Char(' '));
  return true;
}

bool DebugBackendClient::fillMemoryByte(quint64 addr, quint8 value, int count, QString* errorOut) {
  if (count < 1) count = 1;
  if (count > 4096) count = 4096;
  QByteArray data(count, static_cast<char>(value));
  return writeMemoryBytes(addr, data, errorOut);
}

QString DebugBackendClient::modulePathForTip(quint64 tip, QString* errorOut) const {
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) return {};
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HMODULE mods[1024] = {};
  DWORD needed = 0;
  if (!EnumProcessModules(pi->hProcess, mods, sizeof(mods), &needed)) {
    if (errorOut) *errorOut = QStringLiteral("EnumProcessModules 失败");
    return {};
  }
  for (unsigned i = 0; i < needed / sizeof(HMODULE); ++i) {
    if (reinterpret_cast<quintptr>(mods[i]) != base) continue;
    wchar_t path[MAX_PATH] = {};
    if (GetModuleFileNameExW(pi->hProcess, mods[i], path, MAX_PATH))
      return QString::fromWCharArray(path);
  }
  if (errorOut) *errorOut = QStringLiteral("无路径");
  return {};
}

bool DebugBackendClient::assembleMini(const QString& text, QByteArray* out,
                                      QString* errorOut) const {
  if (out) out->clear();
  if (errorOut) errorOut->clear();
  QString t = text.trimmed().toLower();
  if (t.isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("空");
    return false;
  }
  // 迷你表（非完整汇编器）
  if (t == QStringLiteral("nop")) {
    if (out) *out = QByteArray(1, '\x90');
    return true;
  }
  if (t == QStringLiteral("ret") || t == QStringLiteral("retn")) {
    if (out) *out = QByteArray(1, '\xc3');
    return true;
  }
  if (t == QStringLiteral("int3") || t == QStringLiteral("int 3")) {
    if (out) *out = QByteArray(1, '\xcc');
    return true;
  }
  if (t == QStringLiteral("cli")) {
    if (out) *out = QByteArray(1, '\xfa');
    return true;
  }
  if (t == QStringLiteral("sti")) {
    if (out) *out = QByteArray(1, '\xfb');
    return true;
  }
  if (t == QStringLiteral("hlt")) {
    if (out) *out = QByteArray(1, '\xf4');
    return true;
  }
  if (t.startsWith(QStringLiteral("jmp $")) || t == QStringLiteral("eb fe")) {
    if (out) {
      *out = QByteArray(1, '\xeb');
      out->append('\xfe');
    }
    return true;
  }
  // hex 回退：90 90 / c3
  QByteArray data;
  const QStringList parts =
      text.trimmed().split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
  for (QString p : parts) {
    if (p.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) p = p.mid(2);
    bool ok = false;
    const uint v = p.toUInt(&ok, 16);
    if (!ok || v > 0xff) {
      if (errorOut)
        *errorOut = QStringLiteral("未识别助记符，且 hex 无效（完整汇编器仍后置）：%1").arg(p);
      return false;
    }
    data.append(static_cast<char>(v));
  }
  if (data.isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("无字节");
    return false;
  }
  if (out) *out = data;
  return true;
}

bool DebugBackendClient::analyzeInsnRegAccess(quint64 addr, QString* insnOut, QStringList* readsOut,
                                              QStringList* writesOut, QString* errorOut) const {
  if (insnOut) insnOut->clear();
  if (readsOut) readsOut->clear();
  if (writesOut) writesOut->clear();
  if (errorOut) errorOut->clear();
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  if (addr == 0) {
    if (errorOut) *errorOut = QStringLiteral("地址无效");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  const int bits = processCodeBits(pi->hProcess);
  if (bits == 0) {
    if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
    return false;
  }

  unsigned char buf[MAX_DISASM_BUFFER] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), buf, sizeof(buf), &got) ||
      got < 1) {
    if (errorOut) *errorOut = QStringLiteral("MemoryReadSafe 失败 @ 0x%1").arg(addr, 0, 16);
    return false;
  }

  Zydis zy(bits == 64);
  if (!zy.Disassemble(addr, buf, got) || !zy.Success()) {
    if (errorOut) *errorOut = QStringLiteral("解不出指令");
    return false;
  }
  if (insnOut) *insnOut = QString::fromStdString(zy.InstructionText());

  QSet<QString> panelKeys;
  if (bits == 64) {
    for (const char* k :
         {"RIP", "RSP", "RAX", "RBX", "RCX", "RDX", "RSI", "RDI", "RBP", "R8", "R9", "R10", "R11",
          "R12", "R13", "R14", "R15", "RFLAGS", "CS", "DS", "ES", "FS", "GS", "SS"}) {
      panelKeys.insert(QString::fromLatin1(k));
    }
  } else {
    for (const char* k : {"EIP", "ESP", "EAX", "EBX", "ECX", "EDX", "ESI", "EDI", "EBP", "EFLAGS",
                          "CS", "DS", "ES", "FS", "GS", "SS"}) {
      panelKeys.insert(QString::fromLatin1(k));
    }
  }

  const ZydisMachineMode mode =
      bits == 64 ? ZYDIS_MACHINE_MODE_LONG_64 : ZYDIS_MACHINE_MODE_LONG_COMPAT_32;
  // 指令操作数常是 eax/ax/al；面板只亮 RAX/EAX 整行 → 子寄存器别名归并到面板键
  auto aliasToPanel = [&](QString name) -> QString {
    name = name.toUpper();
    if (name.isEmpty()) return {};
    if (panelKeys.contains(name)) return name;
    static const QHash<QString, QString> k64 = {
        {QStringLiteral("EAX"), QStringLiteral("RAX")}, {QStringLiteral("AX"), QStringLiteral("RAX")},
        {QStringLiteral("AL"), QStringLiteral("RAX")},  {QStringLiteral("AH"), QStringLiteral("RAX")},
        {QStringLiteral("EBX"), QStringLiteral("RBX")}, {QStringLiteral("BX"), QStringLiteral("RBX")},
        {QStringLiteral("BL"), QStringLiteral("RBX")},  {QStringLiteral("BH"), QStringLiteral("RBX")},
        {QStringLiteral("ECX"), QStringLiteral("RCX")}, {QStringLiteral("CX"), QStringLiteral("RCX")},
        {QStringLiteral("CL"), QStringLiteral("RCX")},  {QStringLiteral("CH"), QStringLiteral("RCX")},
        {QStringLiteral("EDX"), QStringLiteral("RDX")}, {QStringLiteral("DX"), QStringLiteral("RDX")},
        {QStringLiteral("DL"), QStringLiteral("RDX")},  {QStringLiteral("DH"), QStringLiteral("RDX")},
        {QStringLiteral("ESI"), QStringLiteral("RSI")}, {QStringLiteral("SI"), QStringLiteral("RSI")},
        {QStringLiteral("SIL"), QStringLiteral("RSI")}, {QStringLiteral("EDI"), QStringLiteral("RDI")},
        {QStringLiteral("DI"), QStringLiteral("RDI")},  {QStringLiteral("DIL"), QStringLiteral("RDI")},
        {QStringLiteral("EBP"), QStringLiteral("RBP")}, {QStringLiteral("BP"), QStringLiteral("RBP")},
        {QStringLiteral("BPL"), QStringLiteral("RBP")}, {QStringLiteral("ESP"), QStringLiteral("RSP")},
        {QStringLiteral("SP"), QStringLiteral("RSP")},  {QStringLiteral("SPL"), QStringLiteral("RSP")},
        {QStringLiteral("EIP"), QStringLiteral("RIP")}, {QStringLiteral("IP"), QStringLiteral("RIP")},
        {QStringLiteral("EFLAGS"), QStringLiteral("RFLAGS")},
        {QStringLiteral("R8D"), QStringLiteral("R8")},  {QStringLiteral("R8W"), QStringLiteral("R8")},
        {QStringLiteral("R8B"), QStringLiteral("R8")},  {QStringLiteral("R9D"), QStringLiteral("R9")},
        {QStringLiteral("R9W"), QStringLiteral("R9")},  {QStringLiteral("R9B"), QStringLiteral("R9")},
        {QStringLiteral("R10D"), QStringLiteral("R10")},{QStringLiteral("R10W"), QStringLiteral("R10")},
        {QStringLiteral("R10B"), QStringLiteral("R10")},{QStringLiteral("R11D"), QStringLiteral("R11")},
        {QStringLiteral("R11W"), QStringLiteral("R11")},{QStringLiteral("R11B"), QStringLiteral("R11")},
        {QStringLiteral("R12D"), QStringLiteral("R12")},{QStringLiteral("R12W"), QStringLiteral("R12")},
        {QStringLiteral("R12B"), QStringLiteral("R12")},{QStringLiteral("R13D"), QStringLiteral("R13")},
        {QStringLiteral("R13W"), QStringLiteral("R13")},{QStringLiteral("R13B"), QStringLiteral("R13")},
        {QStringLiteral("R14D"), QStringLiteral("R14")},{QStringLiteral("R14W"), QStringLiteral("R14")},
        {QStringLiteral("R14B"), QStringLiteral("R14")},{QStringLiteral("R15D"), QStringLiteral("R15")},
        {QStringLiteral("R15W"), QStringLiteral("R15")},{QStringLiteral("R15B"), QStringLiteral("R15")},
    };
    static const QHash<QString, QString> k32 = {
        {QStringLiteral("RAX"), QStringLiteral("EAX")}, {QStringLiteral("AX"), QStringLiteral("EAX")},
        {QStringLiteral("AL"), QStringLiteral("EAX")},  {QStringLiteral("AH"), QStringLiteral("EAX")},
        {QStringLiteral("RBX"), QStringLiteral("EBX")}, {QStringLiteral("BX"), QStringLiteral("EBX")},
        {QStringLiteral("BL"), QStringLiteral("EBX")},  {QStringLiteral("BH"), QStringLiteral("EBX")},
        {QStringLiteral("RCX"), QStringLiteral("ECX")}, {QStringLiteral("CX"), QStringLiteral("ECX")},
        {QStringLiteral("CL"), QStringLiteral("ECX")},  {QStringLiteral("CH"), QStringLiteral("ECX")},
        {QStringLiteral("RDX"), QStringLiteral("EDX")}, {QStringLiteral("DX"), QStringLiteral("EDX")},
        {QStringLiteral("DL"), QStringLiteral("EDX")},  {QStringLiteral("DH"), QStringLiteral("EDX")},
        {QStringLiteral("RSI"), QStringLiteral("ESI")}, {QStringLiteral("SI"), QStringLiteral("ESI")},
        {QStringLiteral("RDI"), QStringLiteral("EDI")}, {QStringLiteral("DI"), QStringLiteral("EDI")},
        {QStringLiteral("RBP"), QStringLiteral("EBP")}, {QStringLiteral("BP"), QStringLiteral("EBP")},
        {QStringLiteral("RSP"), QStringLiteral("ESP")}, {QStringLiteral("SP"), QStringLiteral("ESP")},
        {QStringLiteral("RIP"), QStringLiteral("EIP")}, {QStringLiteral("IP"), QStringLiteral("EIP")},
        {QStringLiteral("RFLAGS"), QStringLiteral("EFLAGS")},
    };
    const QString mapped =
        bits == 64 ? k64.value(name) : k32.value(name);
    if (!mapped.isEmpty() && panelKeys.contains(mapped)) return mapped;
    return {};
  };
  auto panelName = [&](ZydisRegister reg) -> QString {
    if (reg == ZYDIS_REGISTER_NONE) return {};
    ZydisRegister enc = ZydisRegisterGetLargestEnclosing(mode, reg);
    if (enc == ZYDIS_REGISTER_NONE) enc = reg;
    const char* n = ZydisRegisterGetString(enc);
    if (!n) n = ZydisRegisterGetString(reg);
    if (!n) return {};
    return aliasToPanel(QString::fromLatin1(n));
  };

  uint8_t info[ZYDIS_REGISTER_MAX_VALUE + 1] = {};
  zy.RegInfo(info);

  QSet<QString> readSet;
  QSet<QString> writeSet;
  for (int r = 0; r <= static_cast<int>(ZYDIS_REGISTER_MAX_VALUE); ++r) {
    const uint8_t a = info[r];
    if ((a & (Zydis::RAIRead | Zydis::RAIWrite)) == 0) continue;
    const QString name = panelName(static_cast<ZydisRegister>(r));
    if (name.isEmpty()) continue;
    if (a & Zydis::RAIRead) readSet.insert(name);
    if (a & Zydis::RAIWrite) writeSet.insert(name);
  }

  uint8_t flagInfo[32] = {};
  zy.FlagInfo(flagInfo);
  bool flagRead = false;
  bool flagWrite = false;
  for (int i = 0; i < 32; ++i) {
    const uint8_t a = flagInfo[i];
    if ((a & (Zydis::RAIRead | Zydis::RAIWrite)) == 0) continue;
    const char* nm = zy.FlagName(1u << i);
    if (!nm) continue;
    const QString flagName = QString::fromLatin1(nm).toUpper();
    if (a & Zydis::RAIRead) {
      flagRead = true;
      readSet.insert(flagName);
    }
    if (a & Zydis::RAIWrite) {
      flagWrite = true;
      writeSet.insert(flagName);
    }
  }
  const QString flagsKey = bits == 64 ? QStringLiteral("RFLAGS") : QStringLiteral("EFLAGS");
  if (flagRead) readSet.insert(flagsKey);
  if (flagWrite) writeSet.insert(flagsKey);

  auto sorted = [](const QSet<QString>& set) {
    QStringList list = set.values();
    list.sort(Qt::CaseInsensitive);
    return list;
  };
  if (readsOut) *readsOut = sorted(readSet);
  if (writesOut) *writesOut = sorted(writeSet);
  return true;
}

QString DebugBackendClient::mnemonicHelpForDisasmLine(const QString& disasmLine) {
  QString line = disasmLine.trimmed();
  while (line.startsWith(QStringLiteral("函")) || line.startsWith(QStringLiteral("尾")) ||
         line.startsWith(QStringLiteral("▶")) || line.startsWith(QStringLiteral("→")) ||
         line.startsWith(QStringLiteral("◇"))) {
    line = line.mid(1).trimmed();
  }
  if (line.startsWith(QLatin1Char(';'))) return QStringLiteral("注释行");
  const QRegularExpression lead(QStringLiteral("^(?:0x)?[0-9A-Fa-f]{4,}\\s+"));
  line.remove(lead);
  const QRegularExpression bytes(QStringLiteral("^(?:[0-9A-Fa-f]{2}\\s+)+"));
  line.remove(bytes);
  line = line.trimmed().toLower();
  if (line.isEmpty()) return QStringLiteral("（空行）");
  QString mnem = line.section(QRegularExpression(QStringLiteral("[\\s,]")), 0, 0);
  if (mnem.endsWith(QLatin1Char(':'))) return QStringLiteral("标签/地址标号");
  static const QHash<QString, QString> kMap = {
      {QStringLiteral("mov"), QStringLiteral("传送：dst ← src")},
      {QStringLiteral("movzx"), QStringLiteral("零扩展传送")},
      {QStringLiteral("movsx"), QStringLiteral("符号扩展传送")},
      {QStringLiteral("movsxd"), QStringLiteral("符号扩展传送（32→64）")},
      {QStringLiteral("lea"), QStringLiteral("有效地址：dst ← &expr（不读内存）")},
      {QStringLiteral("call"), QStringLiteral("调用：压返回址并跳转")},
      {QStringLiteral("ret"), QStringLiteral("返回：弹返回址并跳回")},
      {QStringLiteral("retn"), QStringLiteral("返回（同 ret）")},
      {QStringLiteral("jmp"), QStringLiteral("无条件跳转")},
      {QStringLiteral("je"), QStringLiteral("相等/零则跳（ZF=1）")},
      {QStringLiteral("jz"), QStringLiteral("零则跳（同 je）")},
      {QStringLiteral("jne"), QStringLiteral("不等则跳（ZF=0）")},
      {QStringLiteral("jnz"), QStringLiteral("非零则跳（同 jne）")},
      {QStringLiteral("ja"), QStringLiteral("无符号大于则跳")},
      {QStringLiteral("jb"), QStringLiteral("无符号小于则跳")},
      {QStringLiteral("jg"), QStringLiteral("有符号大于则跳")},
      {QStringLiteral("jl"), QStringLiteral("有符号小于则跳")},
      {QStringLiteral("jge"), QStringLiteral("有符号≥则跳")},
      {QStringLiteral("jle"), QStringLiteral("有符号≤则跳")},
      {QStringLiteral("jae"), QStringLiteral("无符号≥则跳")},
      {QStringLiteral("jbe"), QStringLiteral("无符号≤则跳")},
      {QStringLiteral("js"), QStringLiteral("符号位则跳（SF=1）")},
      {QStringLiteral("jns"), QStringLiteral("符号清则跳（SF=0）")},
      {QStringLiteral("jo"), QStringLiteral("溢出则跳（OF=1）")},
      {QStringLiteral("jno"), QStringLiteral("无溢出则跳（OF=0）")},
      {QStringLiteral("jp"), QStringLiteral("奇偶则跳（PF=1）")},
      {QStringLiteral("jnp"), QStringLiteral("非奇偶则跳（PF=0）")},
      {QStringLiteral("push"), QStringLiteral("压栈")},
      {QStringLiteral("pop"), QStringLiteral("弹栈")},
      {QStringLiteral("cmp"), QStringLiteral("比较：更新标志，不写结果")},
      {QStringLiteral("test"), QStringLiteral("位与测：更新标志")},
      {QStringLiteral("add"), QStringLiteral("加")},
      {QStringLiteral("sub"), QStringLiteral("减")},
      {QStringLiteral("inc"), QStringLiteral("加一")},
      {QStringLiteral("dec"), QStringLiteral("减一")},
      {QStringLiteral("imul"), QStringLiteral("有符号乘")},
      {QStringLiteral("mul"), QStringLiteral("无符号乘")},
      {QStringLiteral("idiv"), QStringLiteral("有符号除")},
      {QStringLiteral("div"), QStringLiteral("无符号除")},
      {QStringLiteral("xor"), QStringLiteral("异或（常用于清零）")},
      {QStringLiteral("and"), QStringLiteral("与")},
      {QStringLiteral("or"), QStringLiteral("或")},
      {QStringLiteral("not"), QStringLiteral("按位取反")},
      {QStringLiteral("neg"), QStringLiteral("取负")},
      {QStringLiteral("shl"), QStringLiteral("逻辑左移")},
      {QStringLiteral("shr"), QStringLiteral("逻辑右移")},
      {QStringLiteral("sal"), QStringLiteral("算术左移（同 shl）")},
      {QStringLiteral("sar"), QStringLiteral("算术右移")},
      {QStringLiteral("rol"), QStringLiteral("循环左移")},
      {QStringLiteral("ror"), QStringLiteral("循环右移")},
      {QStringLiteral("nop"), QStringLiteral("空操作")},
      {QStringLiteral("int3"), QStringLiteral("软件断点陷阱")},
      {QStringLiteral("int"), QStringLiteral("中断")},
      {QStringLiteral("cli"), QStringLiteral("关中断")},
      {QStringLiteral("sti"), QStringLiteral("开中断")},
      {QStringLiteral("hlt"), QStringLiteral("停机")},
      {QStringLiteral("cdqe"), QStringLiteral("EAX 符号扩展到 RAX（仅 x64）")},
      {QStringLiteral("cdq"), QStringLiteral("EAX 符号扩展到 EDX:EAX（x64 仍写 E*）")},
      {QStringLiteral("cqo"), QStringLiteral("RAX 符号扩展到 RDX:RAX")},
      {QStringLiteral("cbw"), QStringLiteral("AL 符号扩展到 AX")},
      {QStringLiteral("cwde"), QStringLiteral("AX 符号扩展到 EAX")},
      {QStringLiteral("leave"),
       QStringLiteral("拆栈帧：x64 RSP←RBP 弹 RBP；x86 ESP←EBP 弹 EBP")},
      {QStringLiteral("enter"), QStringLiteral("建栈帧（x64 RBP/RSP；x86 EBP/ESP）")},
      {QStringLiteral("xchg"), QStringLiteral("交换两操作数")},
      {QStringLiteral("xadd"), QStringLiteral("交换并相加（常用于锁前缀）")},
      {QStringLiteral("cmpxchg"), QStringLiteral("比较交换：与 EAX/RAX 比，相等才写")},
      {QStringLiteral("movsb"), QStringLiteral("串传送字节 RSI/ESI→RDI/EDI")},
      {QStringLiteral("movsw"), QStringLiteral("串传送字")},
      {QStringLiteral("movsd"), QStringLiteral("串传送双字（或标量 SSE，看操作数）")},
      {QStringLiteral("movsq"), QStringLiteral("串传送四字（x64）")},
      {QStringLiteral("stosb"), QStringLiteral("存 AL 到 [RDI/EDI]，再进指针")},
      {QStringLiteral("lodsb"), QStringLiteral("从 [RSI/ESI] 取到 AL")},
      {QStringLiteral("scasb"), QStringLiteral("比较 AL 与 [RDI/EDI]")},
      {QStringLiteral("syscall"), QStringLiteral("系统调用（x64）")},
      {QStringLiteral("sysret"), QStringLiteral("从系统调用返回（x64）")},
      {QStringLiteral("sysenter"), QStringLiteral("快速系统调用入口（x86）")},
      {QStringLiteral("sysexit"), QStringLiteral("快速系统调用返回（x86）")},
      {QStringLiteral("rdtsc"), QStringLiteral("读时间戳计数器 → EDX:EAX / RDX:RAX")},
      {QStringLiteral("cpuid"), QStringLiteral("CPUID：叶在 EAX，结果 EAX/EBX/ECX/EDX")},
      {QStringLiteral("bswap"), QStringLiteral("字节序对调（32/64）")},
      {QStringLiteral("bt"), QStringLiteral("测位（写 CF）")},
      {QStringLiteral("bts"), QStringLiteral("测位并置 1")},
      {QStringLiteral("btr"), QStringLiteral("测位并清 0")},
      {QStringLiteral("btc"), QStringLiteral("测位并翻转")},
      {QStringLiteral("cmovz"), QStringLiteral("ZF=1 则条件传送")},
      {QStringLiteral("cmovnz"), QStringLiteral("ZF=0 则条件传送")},
      {QStringLiteral("cmove"), QStringLiteral("相等则条件传送（同 cmovz）")},
      {QStringLiteral("cmovne"), QStringLiteral("不等则条件传送（同 cmovnz）")},
      // SETcc：按条件把字节写成 0/1（常跟 cmp/test）
      {QStringLiteral("setz"), QStringLiteral("ZF=1 则字节←1，否则←0（零/相等）")},
      {QStringLiteral("setnz"), QStringLiteral("ZF=0 则字节←1，否则←0（非零/不等）")},
      {QStringLiteral("sete"), QStringLiteral("相等则字节←1（同 setz）")},
      {QStringLiteral("setne"), QStringLiteral("不等则字节←1（同 setnz）")},
      {QStringLiteral("seta"), QStringLiteral("无符号大于则字节←1")},
      {QStringLiteral("setae"), QStringLiteral("无符号≥则字节←1")},
      {QStringLiteral("setb"), QStringLiteral("无符号小于则字节←1")},
      {QStringLiteral("setbe"), QStringLiteral("无符号≤则字节←1")},
      {QStringLiteral("setg"), QStringLiteral("有符号大于则字节←1")},
      {QStringLiteral("setge"), QStringLiteral("有符号≥则字节←1")},
      {QStringLiteral("setl"), QStringLiteral("有符号小于则字节←1")},
      {QStringLiteral("setle"), QStringLiteral("有符号≤则字节←1")},
      {QStringLiteral("sets"), QStringLiteral("SF=1 则字节←1")},
      {QStringLiteral("setns"), QStringLiteral("SF=0 则字节←1")},
      {QStringLiteral("seto"), QStringLiteral("OF=1 则字节←1")},
      {QStringLiteral("setno"), QStringLiteral("OF=0 则字节←1")},
      {QStringLiteral("setp"), QStringLiteral("PF=1 则字节←1")},
      {QStringLiteral("setnp"), QStringLiteral("PF=0 则字节←1")},
  };
  if (kMap.contains(mnem))
    return QStringLiteral("%1 — %2").arg(mnem, kMap.value(mnem));
  if (mnem.startsWith(QLatin1Char('j')) && mnem.size() <= 4)
    return QStringLiteral("%1 — 条件跳转（标志相关）").arg(mnem);
  if (mnem.startsWith(QStringLiteral("set")) && mnem.size() <= 6)
    return QStringLiteral("%1 — 条件置字节 0/1（SETcc，读标志写目的）").arg(mnem);
  if (mnem.startsWith(QStringLiteral("cmov")))
    return QStringLiteral("%1 — 条件传送（CMOVcc，标志满足才写）").arg(mnem);
  return QStringLiteral("%1 — 未收录（完整手册仍后置）").arg(mnem);
}

QString DebugBackendClient::registerHelpBrief() {
  return QStringLiteral(
      "x64：RAX 返回/累加；RCX/RDX/R8/R9 前四参数；RSP 栈；RBP 帧；RIP 指令指针\n"
      "x86 / Wow64：对应 EAX/ECX/EDX/…、ESP/EBP、EIP（指令里写 eax 也会亮面板 EAX/RAX）\n"
      "子寄存器：al/ax/eax ↔ rax；改寄存器名 eax 与 rax 都收\n"
      "标志：ZF/SF/CF/OF 影响 jcc\n"
      "（完整手册仍后置）");
}

bool DebugBackendClient::prepareAssemblePatch(const QString& text, int slotLen, QByteArray* out,
                                              QString* previewHex, QString* errorOut) const {
  if (out) out->clear();
  if (previewHex) previewHex->clear();
  QByteArray raw;
  if (!assembleMini(text, &raw, errorOut)) return false;
  if (slotLen > 0) {
    if (raw.size() > slotLen) {
      if (errorOut)
        *errorOut = QStringLiteral("编码 %1 字节超过原指令槽 %2 字节（拒绝覆盖后继）")
                        .arg(raw.size())
                        .arg(slotLen);
      return false;
    }
    while (raw.size() < slotLen) raw.append(static_cast<char>(0x90));
  }
  if (out) *out = raw;
  if (previewHex) {
    QStringList hx;
    hx.reserve(raw.size());
    for (unsigned char b : raw)
      hx << QStringLiteral("%1").arg(b, 2, 16, QLatin1Char('0'));
    *previewHex = hx.join(QLatin1Char(' '));
  }
  return true;
}

bool DebugBackendClient::buildUtf16StringRows(quint64 tip, QStringList* rows,
                                              QVector<quint64>* addrs, QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) return false;
  if (size > 4ull * 1024 * 1024) size = 4ull * 1024 * 1024;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  std::vector<unsigned char> mem(static_cast<size_t>(size));
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), mem.data(),
                      static_cast<SIZE_T>(size), &got) ||
      got < 4) {
    if (errorOut) *errorOut = QStringLiteral("读模块失败");
    return false;
  }
  int found = 0;
  for (size_t i = 0; i + 4 < got && found < 300; i += 2) {
    if (mem[i] >= 32 && mem[i] < 127 && mem[i + 1] == 0) {
      size_t j = i;
      QString s;
      while (j + 1 < got && mem[j + 1] == 0 && mem[j] >= 32 && mem[j] < 127 && s.size() < 120) {
        s.append(QChar(mem[j]));
        j += 2;
      }
      if (s.size() >= 4) {
        rows->append(QStringLiteral("0x%1  L\"%2\"").arg(base + i, 0, 16).arg(s));
        addrs->append(base + i);
        ++found;
        i = j;
      }
    }
  }
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("未找到 UTF-16LE 串");
    return false;
  }
  return true;
}

bool DebugBackendClient::vaRvaConvert(quint64 tip, quint64 input, bool inputIsVa, quint64* out,
                                      QString* errorOut) const {
  if (out) *out = 0;
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) return false;
  if (inputIsVa) {
    if (input < base) {
      if (errorOut) *errorOut = QStringLiteral("VA 低于模块基");
      return false;
    }
    if (out) *out = input - base;
  } else {
    if (out) *out = base + input;
  }
  return true;
}

QString DebugBackendClient::queryProtectAt(quint64 addr, QString* errorOut) const {
  if (!debugging_.load() || addr == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试或址空");
    return {};
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  MEMORY_BASIC_INFORMATION mbi{};
  if (VirtualQueryEx(pi->hProcess, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == 0) {
    if (errorOut) *errorOut = QStringLiteral("VirtualQueryEx 失败");
    return {};
  }
  return QStringLiteral("Base=0x%1 Size=0x%2 Protect=0x%3 State=0x%4 Type=0x%5")
      .arg(reinterpret_cast<quintptr>(mbi.BaseAddress), 0, 16)
      .arg(static_cast<quint64>(mbi.RegionSize), 0, 16)
      .arg(mbi.Protect, 0, 16)
      .arg(mbi.State, 0, 16)
      .arg(mbi.Type, 0, 16);
}

bool DebugBackendClient::compareMemory(quint64 a, quint64 b, int nbytes, QString* reportOut,
                                       QString* errorOut) const {
  if (reportOut) reportOut->clear();
  if (nbytes < 1) nbytes = 1;
  if (nbytes > 4096) nbytes = 4096;
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  QByteArray ba(nbytes, 0), bb(nbytes, 0);
  SIZE_T ga = 0, gb = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(a), ba.data(), nbytes, &ga) ||
      !MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(b), bb.data(), nbytes, &gb)) {
    if (errorOut) *errorOut = QStringLiteral("读失败");
    return false;
  }
  int diff = 0;
  QStringList lines;
  const int n = static_cast<int>(qMin(ga, gb));
  for (int i = 0; i < n; ++i) {
    if (static_cast<unsigned char>(ba[i]) != static_cast<unsigned char>(bb[i])) {
      ++diff;
      if (lines.size() < 32)
        lines << QStringLiteral("+%1  %2 ≠ %3")
                     .arg(i, 4, 16, QLatin1Char('0'))
                     .arg(static_cast<unsigned char>(ba[i]), 2, 16, QLatin1Char('0'))
                     .arg(static_cast<unsigned char>(bb[i]), 2, 16, QLatin1Char('0'));
    }
  }
  if (reportOut) {
    *reportOut = QStringLiteral("比较 0x%1 vs 0x%2 · %3 字节 · 差异 %4\n")
                     .arg(a, 0, 16)
                     .arg(b, 0, 16)
                     .arg(n)
                     .arg(diff);
    *reportOut += lines.join(QLatin1Char('\n'));
  }
  return true;
}

bool DebugBackendClient::saveMemoryRegion(quint64 addr, int nbytes, const QString& path,
                                          QString* errorOut) const {
  if (nbytes < 1) nbytes = 1;
  if (nbytes > 8 * 1024 * 1024) nbytes = 8 * 1024 * 1024;
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  QByteArray buf(nbytes, 0);
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), buf.data(), nbytes, &got) ||
      got < 1) {
    if (errorOut) *errorOut = QStringLiteral("读失败");
    return false;
  }
  buf.resize(static_cast<int>(got));
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly)) {
    if (errorOut) *errorOut = QStringLiteral("无法写文件");
    return false;
  }
  f.write(buf);
  return true;
}

bool DebugBackendClient::loadMemoryRegion(quint64 addr, const QString& path, QString* errorOut) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    if (errorOut) *errorOut = QStringLiteral("无法读文件");
    return false;
  }
  QByteArray data = f.read(4096);
  if (data.isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("文件空");
    return false;
  }
  if (!writeMemoryBytes(addr, data, errorOut)) return false;
  sessionPatchLogAppend(QStringLiteral("load %1 bytes @ 0x%2 from %3")
                            .arg(data.size())
                            .arg(addr, 0, 16)
                            .arg(path));
  return true;
}

bool DebugBackendClient::readUtf16At(quint64 addr, QString* textOut, QString* errorOut) const {
  if (textOut) textOut->clear();
  if (!debugging_.load() || addr == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试或址空");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  wchar_t buf[128] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), buf, sizeof(buf) - 2, &got)) {
    if (errorOut) *errorOut = QStringLiteral("读失败");
    return false;
  }
  if (textOut) *textOut = QString::fromWCharArray(buf);
  return true;
}

bool DebugBackendClient::resolveSymbolName(const QString& name, quint64* addrOut,
                                           QString* errorOut) const {
  if (addrOut) *addrOut = 0;
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!SymInitialize(pi->hProcess, nullptr, TRUE)) {
    if (errorOut) *errorOut = QStringLiteral("SymInitialize 失败");
    return false;
  }
  char nameBuf[sizeof(SYMBOL_INFO) + 512] = {};
  auto* sym = reinterpret_cast<SYMBOL_INFO*>(nameBuf);
  sym->SizeOfStruct = sizeof(SYMBOL_INFO);
  sym->MaxNameLen = 512;
  const QByteArray utf8 = name.toUtf8();
  if (!SymFromName(pi->hProcess, utf8.constData(), sym) || sym->Address == 0) {
    SymCleanup(pi->hProcess);
    if (errorOut) *errorOut = QStringLiteral("符号未找到");
    return false;
  }
  if (addrOut) *addrOut = static_cast<quint64>(sym->Address);
  SymCleanup(pi->hProcess);
  return true;
}

QString DebugBackendClient::peTimeDateStamp(quint64 tip, QString* errorOut) const {
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return {};
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return {};
  }
  DWORD stamp = 0;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(pi->hProcess, base, &nt64)) {
    stamp = nt64.FileHeader.TimeDateStamp;
  } else {
    IMAGE_DOS_HEADER dos{};
    SIZE_T got = 0;
    IMAGE_NT_HEADERS32 nt32{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE ||
        !MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32,
                        sizeof(nt32), &got) ||
        nt32.Signature != IMAGE_NT_SIGNATURE ||
        nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
      if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
      return {};
    }
    stamp = nt32.FileHeader.TimeDateStamp;
  }
  const QDateTime dt = QDateTime::fromSecsSinceEpoch(stamp, Qt::UTC);
  return QStringLiteral("TimeDateStamp=0x%1 (%2 UTC)")
      .arg(stamp, 0, 16)
      .arg(dt.toString(Qt::ISODate));
}

QString DebugBackendClient::peChecksumField(quint64 tip, QString* errorOut) const {
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return {};
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return {};
  }
  DWORD checksum = 0;
  IMAGE_NT_HEADERS64 nt64{};
  if (nlReadNt64(pi->hProcess, base, &nt64)) {
    checksum = nt64.OptionalHeader.CheckSum;
  } else {
    IMAGE_DOS_HEADER dos{};
    SIZE_T got = 0;
    IMAGE_NT_HEADERS32 nt32{};
    if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE ||
        !MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32,
                        sizeof(nt32), &got) ||
        nt32.Signature != IMAGE_NT_SIGNATURE ||
        nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
      if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
      return {};
    }
    checksum = nt32.OptionalHeader.CheckSum;
  }
  return QStringLiteral("OptionalHeader.CheckSum=0x%1（未重算，只读字段）").arg(checksum, 0, 16);
}

bool DebugBackendClient::processHandleCount(quint32* countOut, QString* errorOut) const {
  if (countOut) *countOut = 0;
  if (!debugging_.load() || debugPid_ == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  HANDLE h = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, debugPid_);
  if (!h) {
    if (errorOut) *errorOut = QStringLiteral("OpenProcess 失败");
    return false;
  }
  DWORD cnt = 0;
  const BOOL ok = GetProcessHandleCount(h, &cnt);
  CloseHandle(h);
  if (!ok) {
    if (errorOut) *errorOut = QStringLiteral("GetProcessHandleCount 失败");
    return false;
  }
  if (countOut) *countOut = cnt;
  return true;
}

bool DebugBackendClient::buildLdrModuleRows(QStringList* rows, QString* errorOut) const {
  if (rows) rows->clear();
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  QString pebErr;
  const quint64 peb = pebAddress(&pebErr);
  if (!peb) {
    if (errorOut) *errorOut = pebErr.isEmpty() ? QStringLiteral("无 PEB") : pebErr;
    return false;
  }
#if defined(_WIN64)
  const quint64 kLdrOff = 0x18;
  const quint64 kInLoadOrder = 0x10;  // PEB_LDR_DATA.InLoadOrderModuleList
  const quint64 kDllBase = 0x30;
  const quint64 kSizeOfImage = 0x40;
  const quint64 kFullDllName = 0x48;  // UNICODE_STRING
  const quint64 kUsBuffer = 0x08;
#else
  const quint64 kLdrOff = 0x0C;
  const quint64 kInLoadOrder = 0x0C;
  const quint64 kDllBase = 0x18;
  const quint64 kSizeOfImage = 0x20;
  const quint64 kFullDllName = 0x24;
  const quint64 kUsBuffer = 0x04;
#endif
  quint64 ldr = 0;
  QString err;
  if (!readPointerAt(peb + kLdrOff, &ldr, &err) || !ldr) {
    if (errorOut) *errorOut = err.isEmpty() ? QStringLiteral("读 Ldr 失败") : err;
    return false;
  }
  quint64 listHead = ldr + kInLoadOrder;
  quint64 flink = 0;
  if (!readPointerAt(listHead, &flink, &err) || !flink) {
    if (errorOut) *errorOut = err.isEmpty() ? QStringLiteral("读 InLoadOrder 失败") : err;
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程句柄");
    return false;
  }
  int guard = 0;
  quint64 entry = flink;
  QHash<quint64, QString> ldrByBase;
  while (entry && entry != listHead && guard++ < 2048) {
    quint64 dllBase = 0;
    if (!readPointerAt(entry + kDllBase, &dllBase, nullptr)) break;
    ULONG sizeImg = 0;
    SIZE_T got = 0;
    MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(entry + kSizeOfImage), &sizeImg,
                   sizeof(sizeImg), &got);
    // UNICODE_STRING.Buffer
    quint64 nameBuf = 0;
    readPointerAt(entry + kFullDllName + kUsBuffer, &nameBuf, nullptr);
    QString name;
    if (nameBuf) readUtf16At(nameBuf, &name, nullptr);
    if (name.isEmpty()) name = QStringLiteral("?");
    if (rows && dllBase) {
      const QString line = QStringLiteral("0x%1  sz=0x%2  %3")
                               .arg(dllBase, 0, 16)
                               .arg(static_cast<quint64>(sizeImg), 0, 16)
                               .arg(name);
      rows->append(line);
      ldrByBase.insert(dllBase, name);
    }
    quint64 next = 0;
    if (!readPointerAt(entry, &next, nullptr) || !next || next == entry) break;
    entry = next;
  }
  if (rows && rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("LDR 空或读取中断");
    return false;
  }
  if (rows) {
    BOOL wow = FALSE;
    const bool wowOk = IsWow64Process(pi->hProcess, &wow);
    rows->prepend(QStringLiteral("PEB=0x%1  LDR=%2  Wow64=%3")
                      .arg(peb, 0, 16)
                      .arg(ldrByBase.size())
                      .arg(wowOk ? (wow ? QStringLiteral("yes") : QStringLiteral("no"))
                                 : QStringLiteral("?")));

    // R-162 / R-169：对照 EnumProcessModules，标缺失
    HMODULE mods[1024] = {};
    DWORD needed = 0;
    QHash<quint64, QString> enumByBase;
    if (EnumProcessModules(pi->hProcess, mods, sizeof(mods), &needed)) {
      const unsigned count = needed / sizeof(HMODULE);
      for (unsigned i = 0; i < count; ++i) {
        const quint64 base = reinterpret_cast<quintptr>(mods[i]);
        wchar_t path[MAX_PATH] = {};
        QString nm = QStringLiteral("?");
        if (GetModuleFileNameExW(pi->hProcess, mods[i], path, MAX_PATH))
          nm = QString::fromWCharArray(path);
        enumByBase.insert(base, nm);
      }
    }
    rows->append(QStringLiteral("--- 对照 EnumProcessModules ---"));
    rows->append(QStringLiteral("LDR=%1  Enum=%2").arg(ldrByBase.size()).arg(enumByBase.size()));
    int missLdr = 0;
    int missEnum = 0;
    for (auto it = enumByBase.constBegin(); it != enumByBase.constEnd(); ++it) {
      if (!ldrByBase.contains(it.key())) {
        rows->append(QStringLiteral("⚠ Enum有LDR无  0x%1  %2").arg(it.key(), 0, 16).arg(it.value()));
        ++missLdr;
      }
    }
    for (auto it = ldrByBase.constBegin(); it != ldrByBase.constEnd(); ++it) {
      if (!enumByBase.contains(it.key())) {
        rows->append(QStringLiteral("⚠ LDR有Enum无  0x%1  %2").arg(it.key(), 0, 16).arg(it.value()));
        ++missEnum;
      }
    }
    if (missLdr == 0 && missEnum == 0)
      rows->append(QStringLiteral("（基址集合一致）"));
  }
  return true;
}

bool DebugBackendClient::buildTebViewRows(quint32 tid, QStringList* rows, QString* errorOut) const {
  if (rows) rows->clear();
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  if (tid == 0) {
    tid = viewThreadId_.load();
    if (tid == 0) tid = engineThreadId();
  }
  if (tid == 0) {
    if (errorOut) *errorOut = QStringLiteral("无 TID");
    return false;
  }
  using NtQit = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
  static NtQit pNtQit = reinterpret_cast<NtQit>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread"));
  if (!pNtQit) {
    if (errorOut) *errorOut = QStringLiteral("无 NtQueryInformationThread");
    return false;
  }
  HANDLE th = OpenThread(THREAD_QUERY_INFORMATION, FALSE, tid);
  if (!th) {
    if (errorOut) *errorOut = QStringLiteral("OpenThread 失败 tid=%1").arg(tid);
    return false;
  }
  struct TBI_POD {
    LONG ExitStatus;
    PVOID TebBaseAddress;
    PVOID UniqueProcess;
    PVOID UniqueThread;
    ULONG_PTR AffinityMask;
    LONG Priority;
    LONG BasePriority;
  } tbi{};
  ULONG retLen = 0;
  const LONG st = pNtQit(th, 0 /* ThreadBasicInformation */, &tbi, sizeof(tbi), &retLen);
  CloseHandle(th);
  if (st < 0 || !tbi.TebBaseAddress) {
    if (errorOut) *errorOut = QStringLiteral("ThreadBasicInformation 失败 st=0x%1").arg(static_cast<quint32>(st), 0, 16);
    return false;
  }
  const quint64 teb = reinterpret_cast<quint64>(tbi.TebBaseAddress);
#if defined(_WIN64)
  const quint64 offExceptionList = 0x0;
  const quint64 offStackBase = 0x8;
  const quint64 offStackLimit = 0x10;
  const quint64 offSelf = 0x30;
  const quint64 offClientId = 0x40;
  const quint64 offPeb = 0x60;
#else
  const quint64 offExceptionList = 0x0;
  const quint64 offStackBase = 0x4;
  const quint64 offStackLimit = 0x8;
  const quint64 offSelf = 0x18;
  const quint64 offClientId = 0x20;
  const quint64 offPeb = 0x30;
#endif
  auto rd = [&](quint64 off, quint64* out) -> bool {
    return readPointerAt(teb + off, out, nullptr);
  };
  quint64 v = 0;
  if (rows) {
    rows->append(QStringLiteral("TID=%1").arg(tid));
    rows->append(QStringLiteral("TEB=0x%1").arg(fmtHex(teb)));
    if (rd(offExceptionList, &v))
      rows->append(QStringLiteral("ExceptionList=0x%1").arg(fmtHex(v)));
    if (rd(offStackBase, &v)) rows->append(QStringLiteral("StackBase=0x%1").arg(fmtHex(v)));
    if (rd(offStackLimit, &v)) rows->append(QStringLiteral("StackLimit=0x%1").arg(fmtHex(v)));
    if (rd(offSelf, &v)) rows->append(QStringLiteral("Self=0x%1").arg(fmtHex(v)));
    if (rd(offClientId, &v))
      rows->append(QStringLiteral("ClientId.Process=0x%1").arg(fmtHex(v)));
    if (rd(offClientId + sizeof(void*), &v))
      rows->append(QStringLiteral("ClientId.Thread=0x%1").arg(fmtHex(v)));
    if (rd(offPeb, &v)) rows->append(QStringLiteral("PEB*=0x%1").arg(fmtHex(v)));
#if defined(_WIN64)
    const quint64 offEnv = 0x20;           // EnvironmentPointer historically varies; also try LastError
    const quint64 offLastError = 0x68;     // LastErrorValue
    const quint64 offTlsSlots = 0x1480;    // ThreadLocalStoragePointer region (Win10 x64 approx)
    quint64 env = 0, lastErrPtr = 0;
    if (rd(offEnv, &env)) rows->append(QStringLiteral("EnvPtr?=0x%1").arg(fmtHex(env)));
    // LastErrorValue is ULONG at TEB+0x68
    {
      PROCESS_INFORMATION* pi2 = TitanGetProcessInformation();
      if (pi2 && pi2->hProcess) {
        ULONG lastErr = 0;
        SIZE_T got2 = 0;
        if (MemoryReadSafe(pi2->hProcess, reinterpret_cast<LPVOID>(teb + offLastError), &lastErr,
                           sizeof(lastErr), &got2) &&
            got2 == sizeof(lastErr)) {
          rows->append(QStringLiteral("LastErrorValue=%1").arg(lastErr));
        }
        quint64 tls = 0;
        if (readPointerAt(teb + 0x58, &tls, nullptr))  // ThreadLocalStoragePointer
          rows->append(QStringLiteral("TlsPtr=0x%1").arg(fmtHex(tls)));
      }
    }
    Q_UNUSED(offTlsSlots);
    Q_UNUSED(lastErrPtr);
#else
    {
      PROCESS_INFORMATION* pi2 = TitanGetProcessInformation();
      if (pi2 && pi2->hProcess) {
        ULONG lastErr = 0;
        SIZE_T got2 = 0;
        if (MemoryReadSafe(pi2->hProcess, reinterpret_cast<LPVOID>(teb + 0x34), &lastErr, sizeof(lastErr),
                           &got2) &&
            got2 == sizeof(lastErr)) {
          rows->append(QStringLiteral("LastErrorValue=%1").arg(lastErr));
        }
      }
    }
#endif
  }
  return true;
}



QString DebugBackendClient::resolveHandleTypeNameLive(quint32 handleValue) const {
  if (!debugging_.load() || debugPid_ == 0 || handleValue == 0) return {};
  using NtQo = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
  static NtQo pNtQo = reinterpret_cast<NtQo>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryObject"));
  if (!pNtQo) return {};
  HANDLE hProc = OpenProcess(PROCESS_DUP_HANDLE, FALSE, debugPid_);
  if (!hProc) return {};
  HANDLE local = nullptr;
  if (!DuplicateHandle(hProc, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(handleValue)),
                       GetCurrentProcess(), &local, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
    CloseHandle(hProc);
    return {};
  }
  CloseHandle(hProc);
  std::vector<char> buf(1024, 0);
  ULONG ret = 0;
  LONG st = pNtQo(local, 2 /* ObjectTypeInformation */, buf.data(), static_cast<ULONG>(buf.size()), &ret);
  if (st < 0 && ret > buf.size()) {
    buf.assign(ret + 16, 0);
    st = pNtQo(local, 2, buf.data(), static_cast<ULONG>(buf.size()), &ret);
  }
  CloseHandle(local);
  if (st < 0) return {};
  // OBJECT_TYPE_INFORMATION starts with UNICODE_STRING TypeName
  struct US {
    USHORT Length;
    USHORT MaximumLength;
#if defined(_WIN64)
    ULONG Pad;
#endif
    PWSTR Buffer;
  };
  const auto* us = reinterpret_cast<const US*>(buf.data());
  if (!us->Buffer || us->Length == 0) return {};
  return QString::fromWCharArray(us->Buffer, us->Length / sizeof(wchar_t));
}
QString DebugBackendClient::handleTypeBriefExplain(const QString& typeLabel) {
  const QString t = typeLabel.trimmed();
  if (t.isEmpty()) return QStringLiteral("（空类型）");
  auto lower = t.toLower();
  if (lower.startsWith(QStringLiteral("type#")))
    return QStringLiteral("%1：未知/未映射对象类型索引（宿主索引因系统版本漂移）").arg(t);
  if (lower.contains(QStringLiteral("file")))
    return QStringLiteral("File：文件/目录/设备对象句柄");
  if (lower.contains(QStringLiteral("key")))
    return QStringLiteral("Key：注册表键句柄");
  if (lower.contains(QStringLiteral("process")))
    return QStringLiteral("Process：进程对象句柄");
  if (lower.contains(QStringLiteral("thread")))
    return QStringLiteral("Thread：线程对象句柄");
  if (lower.contains(QStringLiteral("event")))
    return QStringLiteral("Event：同步事件对象");
  if (lower.contains(QStringLiteral("mutant")) || lower.contains(QStringLiteral("mutex")))
    return QStringLiteral("Mutant：互斥体（Mutex）");
  if (lower.contains(QStringLiteral("semaphore")))
    return QStringLiteral("Semaphore：信号量");
  if (lower.contains(QStringLiteral("section")))
    return QStringLiteral("Section：节对象（文件映射/共享内存）");
  if (lower.contains(QStringLiteral("token")))
    return QStringLiteral("Token：访问令牌");
  if (lower.contains(QStringLiteral("desktop")))
    return QStringLiteral("Desktop：桌面对象");
  if (lower.contains(QStringLiteral("windowstation")))
    return QStringLiteral("WindowStation：窗口站");
  if (lower.contains(QStringLiteral("alpc")))
    return QStringLiteral("ALPC Port：本地过程调用端口");
  if (lower.contains(QStringLiteral("timer")))
    return QStringLiteral("Timer：定时器对象");
  if (lower.contains(QStringLiteral("job")))
    return QStringLiteral("Job：作业对象");
  if (lower.contains(QStringLiteral("iocompletion")))
    return QStringLiteral("IoCompletion：I/O 完成端口");
  if (lower.contains(QStringLiteral("directory")))
    return QStringLiteral("Directory：对象管理器目录");
  if (lower.contains(QStringLiteral("symbolic")))
    return QStringLiteral("SymbolicLink：对象管理器符号链接");
  return QStringLiteral("%1：无内置短说明（见类型名；完整浏览器仍后）").arg(t);
}

QString DebugBackendClient::handleObjectTypeName(int typeIndex) {
  // Common Win10+ user-mode ObjectTypeIndex mapping (approximate; unknown → type#N).
  static const char* kNames[] = {
      "Type",          // 0
      "Directory",     // 1? varies — keep generic below
  };
  Q_UNUSED(kNames);
  switch (typeIndex) {
    case 2: return QStringLiteral("Type");
    case 3: return QStringLiteral("Directory");
    case 4: return QStringLiteral("SymbolicLink");
    case 5: return QStringLiteral("Token");
    case 6: return QStringLiteral("Job");
    case 7: return QStringLiteral("Process");
    case 8: return QStringLiteral("Thread");
    case 10: return QStringLiteral("IoCompletion");
    case 12: return QStringLiteral("Event");
    case 13: return QStringLiteral("Mutant");
    case 14: return QStringLiteral("Callback");
    case 15: return QStringLiteral("Semaphore");
    case 16: return QStringLiteral("Timer");
    case 17: return QStringLiteral("IRTimer");
    case 19: return QStringLiteral("WindowStation");
    case 20: return QStringLiteral("Desktop");
    case 21: return QStringLiteral("Composition");
    case 24: return QStringLiteral("TpWorkerFactory");
    case 28: return QStringLiteral("IoCompletionReserve");
    case 30: return QStringLiteral("File");
    case 31: return QStringLiteral("Section");
    case 36: return QStringLiteral("Key");
    case 37: return QStringLiteral("ALPC Port");
    case 42: return QStringLiteral("WmiGuid");
    case 47: return QStringLiteral("WaitCompletionPacket");
    default: break;
  }
  return QStringLiteral("type#%1").arg(typeIndex);
}
bool DebugBackendClient::buildHandleTypeSummaryRows(QStringList* rows, QString* errorOut) const {
  if (rows) rows->clear();
  if (!debugging_.load() || debugPid_ == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  using NtQsi = LONG(WINAPI*)(ULONG, PVOID, ULONG, PULONG);
  static NtQsi pNtQsi = reinterpret_cast<NtQsi>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation"));
  if (!pNtQsi) {
    if (errorOut) *errorOut = QStringLiteral("无 NtQuerySystemInformation");
    return false;
  }
  // SystemHandleInformation = 16
  ULONG bufSize = 1 << 20;
  std::vector<char> buf;
  LONG st = 0;
  for (int attempt = 0; attempt < 8; ++attempt) {
    buf.assign(bufSize, 0);
    ULONG ret = 0;
    st = pNtQsi(16, buf.data(), bufSize, &ret);
    if (st >= 0) break;
    if (ret > bufSize) bufSize = ret + (1 << 16);
    else bufSize *= 2;
  }
  if (st < 0) {
    const quint32 code = static_cast<quint32>(st);
    if (errorOut) {
      if (code == 0xC0000022u)
        *errorOut = QStringLiteral("句柄枚举权限不足（STATUS_ACCESS_DENIED · 需管理员/SeDebugPrivilege）");
      else
        *errorOut = QStringLiteral("SystemHandleInformation 失败 0x%1").arg(code, 0, 16);
    }
    return false;
  }
#pragma pack(push, 1)
  struct SHI {
    ULONG NumberOfHandles;
    // followed by SYSTEM_HANDLE_TABLE_ENTRY_INFO
  };
  struct SHE {
    USHORT UniqueProcessId;
    USHORT CreatorBackTraceIndex;
    UCHAR ObjectTypeIndex;
    UCHAR HandleAttributes;
    USHORT HandleValue;
    PVOID Object;
    ULONG GrantedAccess;
  };
#pragma pack(pop)
#if defined(_WIN64)
  // On x64 the official SYSTEM_HANDLE_TABLE_ENTRY_INFO uses ULONG ProcessId — use extended shape if needed.
  struct SHE64 {
    USHORT UniqueProcessId;
    USHORT CreatorBackTraceIndex;
    UCHAR ObjectTypeIndex;
    UCHAR HandleAttributes;
    USHORT HandleValue;
    ULONG Padding;
    PVOID Object;
    ULONG GrantedAccess;
  };
#endif
  const auto* hdr = reinterpret_cast<const SHI*>(buf.data());
  const ULONG n = hdr->NumberOfHandles;
  const char* p = buf.data() + sizeof(ULONG);
QHash<int, quint32> sampleHandle;
#if defined(_WIN64)
  // Many Win10 builds use SYSTEM_HANDLE_INFORMATION with ULONG ProcessId (not USHORT). Prefer that layout.
  struct SHE_WIN {
    ULONG ProcessId;
    UCHAR ObjectTypeNumber;
    UCHAR Flags;
    USHORT Handle;
    PVOID Object;
    ACCESS_MASK GrantedAccess;
  };
  QHash<int, int> counts;
  int matched = 0;
  const ULONG stride = static_cast<ULONG>(sizeof(SHE_WIN));
  for (ULONG i = 0; i < n; ++i) {
    if (p + stride > buf.data() + buf.size()) break;
    const auto* e = reinterpret_cast<const SHE_WIN*>(p);
    p += stride;
    if (e->ProcessId != debugPid_) continue;
    const int ti = static_cast<int>(e->ObjectTypeNumber);
    counts[ti] += 1;
    if (!sampleHandle.contains(ti)) sampleHandle.insert(ti, static_cast<quint32>(e->Handle));
    ++matched;
  }
#else
  QHash<int, int> counts;
  int matched = 0;
  const ULONG stride = static_cast<ULONG>(sizeof(SHE));
  for (ULONG i = 0; i < n; ++i) {
    if (p + stride > buf.data() + buf.size()) break;
    const auto* e = reinterpret_cast<const SHE*>(p);
    p += stride;
    if (e->UniqueProcessId != static_cast<USHORT>(debugPid_ & 0xFFFF)) continue;
    const int ti = static_cast<int>(e->ObjectTypeIndex);
    counts[ti] += 1;
    if (!sampleHandle.contains(ti)) sampleHandle.insert(ti, static_cast<quint32>(e->HandleValue));
    ++matched;
  }
#endif
  if (rows) {
    rows->append(QStringLiteral("pid=%1 matched=%2 types=%3 totalHandles=%2")
                     .arg(debugPid_)
                     .arg(matched)
                     .arg(counts.size()));
    QList<int> keys = counts.keys();
    std::sort(keys.begin(), keys.end(), [&](int a, int b) { return counts[a] > counts[b]; });
    for (int k : keys) {
      QString name = handleObjectTypeName(k);
      if (sampleHandle.contains(k)) {
        const QString live = resolveHandleTypeNameLive(sampleHandle.value(k));
        if (!live.isEmpty()) name = live;
      }
      const int c = counts[k];
      QString line = QStringLiteral("typeIndex=%1  %2  count=%3").arg(k).arg(name).arg(c);
      if (c >= 100) line += QStringLiteral("  HIGH");
      rows->append(line);
    }
    if (matched == 0) {
      rows->append(QStringLiteral("（本 PID 0 句柄 · 或枚举布局不匹配）"));
    }
  }
  return matched > 0 || counts.isEmpty();
}

QStringList DebugBackendClient::traceRowsFormatted(bool withModule, bool withRaw) const {
  if (withModule && withRaw) {
    QStringList out;
    const QStringList enriched = traceRowsWithModule();
    const QStringList raw = traceLogRows();
    const int n = enriched.size() < raw.size() ? enriched.size() : raw.size();
    out.reserve(n);
    for (int i = 0; i < n; ++i) {
      out << QStringLiteral("%1  |  %2").arg(enriched[i], raw[i]);
    }
    if (enriched.size() > n) {
      for (int i = n; i < enriched.size(); ++i) out << enriched[i];
    }
    return out;
  }
  if (withModule) return traceRowsWithModule();
  return traceLogRows();
}

bool DebugBackendClient::buildPrivilegeRows(QStringList* rows, QString* errorOut) const {
  if (rows) rows->clear();
  if (!debugging_.load() || debugPid_ == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  HANDLE hProc = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, debugPid_);
  if (!hProc) {
    if (errorOut)
      *errorOut = QStringLiteral("OpenProcess 失败（权限不足？err=%1）").arg(GetLastError());
    return false;
  }
  HANDLE hTok = nullptr;
  if (!OpenProcessToken(hProc, TOKEN_QUERY, &hTok)) {
    CloseHandle(hProc);
    if (errorOut)
      *errorOut = QStringLiteral("OpenProcessToken 失败（权限不足？err=%1）").arg(GetLastError());
    return false;
  }
  DWORD need = 0;
  GetTokenInformation(hTok, TokenPrivileges, nullptr, 0, &need);
  std::vector<char> buf(need ? need : 16);
  if (!GetTokenInformation(hTok, TokenPrivileges, buf.data(), static_cast<DWORD>(buf.size()),
                           &need)) {
    CloseHandle(hTok);
    CloseHandle(hProc);
    if (errorOut) *errorOut = QStringLiteral("GetTokenInformation 失败");
    return false;
  }
  auto* tp = reinterpret_cast<TOKEN_PRIVILEGES*>(buf.data());
  for (DWORD i = 0; i < tp->PrivilegeCount && i < 128; ++i) {
    wchar_t name[256] = {};
    DWORD nlen = 256;
    if (!LookupPrivilegeNameW(nullptr, &tp->Privileges[i].Luid, name, &nlen))
      continue;
    const DWORD attr = tp->Privileges[i].Attributes;
    const QString en = (attr & SE_PRIVILEGE_ENABLED) ? QStringLiteral("ON") : QStringLiteral("off");
    rows->append(QStringLiteral("%1  %2").arg(QString::fromWCharArray(name), en));
  }
  CloseHandle(hTok);
  CloseHandle(hProc);
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("0 特权");
    return false;
  }
  return true;
}

QString DebugBackendClient::peHeaderField(quint64 tip, const QString& which,
                                          QString* errorOut) const {
  quint64 base = 0, size = 0;
  if (!toolModuleBaseForTip(tip, &base, &size, errorOut)) {
    if (which != QStringLiteral("imagebase") && which != QStringLiteral("machine") &&
        which != QStringLiteral("chars") && which != QStringLiteral("dllchars"))
      return {};
    bool found32 = false;
#if defined(_WIN64)
    PROCESS_INFORMATION* wowPi = TitanGetProcessInformation();
    const quint64 look = tip == 0 ? currentCip() : tip;
    if (wowPi && wowPi->hProcess && debuggerSeesWow32(wowPi->hProcess) && look != 0 &&
        errorOut && *errorOut == QStringLiteral("tip 不在已知模块")) {
      HMODULE wowMods[1024] = {};
      DWORD wowNeeded = 0;
      if (EnumProcessModulesEx(wowPi->hProcess, wowMods, sizeof(wowMods), &wowNeeded,
                               LIST_MODULES_32BIT)) {
        unsigned n32 = wowNeeded / sizeof(HMODULE);
        if (n32 > 1024) n32 = 1024;
        for (unsigned i = 0; i < n32; ++i) {
          MODULEINFO mi{};
          if (!GetModuleInformation(wowPi->hProcess, wowMods[i], &mi, sizeof(mi))) continue;
          const quint64 b = reinterpret_cast<quintptr>(mi.lpBaseOfDll);
          const quint64 sz = static_cast<quint64>(mi.SizeOfImage);
          if (look < b || look >= b + sz) continue;
          base = b;
          size = sz;
          found32 = true;
          errorOut->clear();
          break;
        }
      }
    }
#else
    (void)size;
#endif
    if (!found32) return {};
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return {};
  }
  IMAGE_NT_HEADERS64 nt{};
  if (nlReadNt64(pi->hProcess, base, &nt)) {
    if (which == QStringLiteral("machine"))
      return QStringLiteral("Machine=0x%1").arg(nt.FileHeader.Machine, 0, 16);
    if (which == QStringLiteral("chars"))
      return QStringLiteral("Characteristics=0x%1").arg(nt.FileHeader.Characteristics, 0, 16);
    if (which == QStringLiteral("dllchars"))
      return QStringLiteral("DllCharacteristics=0x%1")
          .arg(nt.OptionalHeader.DllCharacteristics, 0, 16);
    if (which == QStringLiteral("imagebase"))
      return QStringLiteral("ImageBase=0x%1").arg(nt.OptionalHeader.ImageBase, 0, 16);
    if (errorOut) *errorOut = QStringLiteral("未知字段");
    return {};
  }
  if (which != QStringLiteral("imagebase") && which != QStringLiteral("machine") &&
      which != QStringLiteral("chars") && which != QStringLiteral("dllchars")) {
    if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
    return {};
  }
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  IMAGE_NT_HEADERS32 nt32{};
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE ||
      !MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt32,
                      sizeof(nt32), &got) ||
      nt32.Signature != IMAGE_NT_SIGNATURE ||
      nt32.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
    if (errorOut) *errorOut = QStringLiteral("读 NT 失败");
    return {};
  }
  if (which == QStringLiteral("machine"))
    return QStringLiteral("Machine=0x%1").arg(nt32.FileHeader.Machine, 0, 16);
  if (which == QStringLiteral("chars"))
    return QStringLiteral("Characteristics=0x%1").arg(nt32.FileHeader.Characteristics, 0, 16);
  if (which == QStringLiteral("dllchars"))
    return QStringLiteral("DllCharacteristics=0x%1")
        .arg(nt32.OptionalHeader.DllCharacteristics, 0, 16);
  return QStringLiteral("ImageBase=0x%1").arg(nt32.OptionalHeader.ImageBase, 0, 16);
}

bool DebugBackendClient::findBranchInFunction(quint64 tip, bool calls, QStringList* rows,
                                              QVector<quint64>* addrs, QString* errorOut) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  quint64 fs = 0, fe = 0;
  QString how;
  const quint64 t = tip ? tip : currentCip();
  if (!resolveFunctionBoundsRemote(reinterpret_cast<quintptr>(pi->hProcess), t, &fs, &fe, &how) ||
      fe <= fs) {
    if (errorOut) *errorOut = how.isEmpty() ? QStringLiteral("无函数窗") : how;
    return false;
  }
  quint64 span = fe - fs;
  if (span > 64ull * 1024) span = 64ull * 1024;
  std::vector<unsigned char> mem(static_cast<size_t>(span));
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(fs), mem.data(),
                      static_cast<SIZE_T>(span), &got)) {
    if (errorOut) *errorOut = QStringLiteral("读失败");
    return false;
  }
  const int bits = processCodeBits(pi->hProcess);
  if (bits == 0) {
    if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
    return false;
  }
  Zydis zy(bits == 64);
  quint64 addr = fs;
  size_t off = 0;
  int n = 0;
  while (off < got && n < 500) {
    if (!zy.Disassemble(addr, mem.data() + off, got - off)) break;
    const auto sz = zy.Size();
    if (sz == 0) break;
    const bool hit = calls ? zy.IsCall() : zy.IsRet();
    if (hit) {
      rows->append(QStringLiteral("0x%1  %2")
                       .arg(addr, 0, 16)
                       .arg(QString::fromStdString(zy.InstructionText())));
      addrs->append(addr);
      ++n;
    }
    off += sz;
    addr += sz;
  }
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = calls ? QStringLiteral("无 call") : QStringLiteral("无 ret");
    return false;
  }
  return true;
}

bool DebugBackendClient::readPointerAt(quint64 addr, quint64* valueOut, QString* errorOut) const {
  if (valueOut) *valueOut = 0;
  if (!debugging_.load() || addr == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试或址空");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
#if defined(_WIN64)
  ULONGLONG v = 0;
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), &v, sizeof(v), &got) ||
      got != sizeof(v)) {
    if (errorOut) *errorOut = QStringLiteral("读指针失败");
    return false;
  }
  if (valueOut) *valueOut = static_cast<quint64>(v);
#else
  DWORD v = 0;
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), &v, sizeof(v), &got) ||
      got != sizeof(v)) {
    if (errorOut) *errorOut = QStringLiteral("读指针失败");
    return false;
  }
  if (valueOut) *valueOut = v;
#endif
  return true;
}

quint64 DebugBackendClient::pebAddress(QString* errorOut) const {
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return 0;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  using NtQip = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
  static NtQip pNtQip = reinterpret_cast<NtQip>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationProcess"));
  if (!pNtQip) {
    if (errorOut) *errorOut = QStringLiteral("无 NtQueryInformationProcess");
    return 0;
  }
  struct PBI {
    PVOID Reserved1;
    PVOID PebBaseAddress;
    PVOID Reserved2[2];
    ULONG_PTR UniqueProcessId;
    PVOID Reserved3;
  } pbi{};
  ULONG ret = 0;
  if (pNtQip(pi->hProcess, 0, &pbi, sizeof(pbi), &ret) < 0 || !pbi.PebBaseAddress) {
    if (errorOut) *errorOut = QStringLiteral("查 PEB 失败");
    return 0;
  }
  return reinterpret_cast<quintptr>(pbi.PebBaseAddress);
}

QStringList DebugBackendClient::breakpointRowsWithCondition() const {
  QStringList out;
  for (const QString& row : userBreakpointRows()) {
    if (row.contains(QStringLiteral("  ·  "))) out << row;
  }
  return out;
}

QString DebugBackendClient::conditionAtAddress(quint64 addr) const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  for (const UserBp& bp : userBps_) {
    if (bp.addr == addr) return bp.condition;
  }
  for (const UserHwBp& bp : userHwBps_) {
    if (bp.addr == addr) return bp.condition;
  }
  for (const UserMemBp& bp : userMemBps_) {
    if (bp.base == addr) return bp.condition;
  }
  return {};
}

QStringList DebugBackendClient::hardwareBreakpointRows() const {
  std::lock_guard<std::mutex> lock(userBpMu_);
  QStringList rows;
  for (const UserHwBp& bp : userHwBps_) {
    QString row;
    if (bp.kind == HwKind::Write) {
      row = QStringLiteral("HW-W · %1 · 0x%2 · sz=%3")
                .arg(drLabel(bp.drIndex))
                .arg(bp.addr, 0, 16)
                .arg(bp.sizeBytes);
    } else if (bp.kind == HwKind::Access) {
      row = QStringLiteral("HW-RW · %1 · 0x%2 · sz=%3")
                .arg(drLabel(bp.drIndex))
                .arg(bp.addr, 0, 16)
                .arg(bp.sizeBytes);
    } else {
      row = QStringLiteral("HW · %1 · 0x%2").arg(drLabel(bp.drIndex)).arg(bp.addr, 0, 16);
    }
    if (!bp.condition.isEmpty()) row += QStringLiteral("  ·  %1").arg(bp.condition);
    rows << row;
  }
  return rows;
}

QString DebugBackendClient::moduleShortLabel(quint64 addr) const {
  quint64 base = 0, sz = 0;
  QString err;
  if (!toolModuleBaseForTip(addr, &base, &sz, &err) || base == 0) return QStringLiteral("?");
  const QString path = modulePathForTip(addr, &err);
  if (path.isEmpty()) return QStringLiteral("0x%1").arg(base, 0, 16);
  const int slashBs = path.lastIndexOf(QLatin1Char('\\'));
  const int slashFs = path.lastIndexOf(QLatin1Char('/'));
  const int slash = (slashBs > slashFs) ? slashBs : slashFs;
  return slash >= 0 ? path.mid(slash + 1) : path;
}

QStringList DebugBackendClient::traceRowsWithModule() const {
  QStringList enriched;
  const QStringList rows = traceLogRows();
  enriched.reserve(rows.size());
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  for (const QString& row : rows) {
    const auto m = hx.match(row);
    if (!m.hasMatch()) {
      enriched << row;
      continue;
    }
    bool ok = false;
    const quint64 cip = m.captured(1).toULongLong(&ok, 16);
    const QString mod = (ok && cip) ? moduleShortLabel(cip) : QStringLiteral("?");
    enriched << QStringLiteral("[%1] %2").arg(mod, row);
  }
  return enriched;
}

QStringList DebugBackendClient::softBreakpointRows() const {
  QStringList out;
  for (const QString& row : userBreakpointRows()) {
    if (row.startsWith(QStringLiteral("Soft"))) out << row;
  }
  return out;
}

QStringList DebugBackendClient::memoryBreakpointRows() const {
  QStringList out;
  for (const QString& row : userBreakpointRows()) {
    if (row.startsWith(QStringLiteral("Mem-"))) out << row;
  }
  return out;
}

QStringList DebugBackendClient::validateBreakpointConditions() const {
  QStringList bad;
  for (const QString& row : breakpointRowsWithCondition()) {
    const int sep = row.lastIndexOf(QStringLiteral("  ·  "));
    if (sep < 0) continue;
    const QString expr = row.mid(sep + 4).trimmed();
    if (expr.isEmpty()) continue;
    if (evalConditionExpr(expr) < 0) bad << row;
  }
  return bad;
}

int DebugBackendClient::clearAllBreakpointConditions() {
  std::lock_guard<std::mutex> lock(userBpMu_);
  int n = 0;
  for (UserBp& bp : userBps_) {
    if (!bp.condition.isEmpty()) {
      bp.condition.clear();
      ++n;
    }
  }
  for (UserHwBp& bp : userHwBps_) {
    if (!bp.condition.isEmpty()) {
      bp.condition.clear();
      ++n;
    }
  }
  for (UserMemBp& bp : userMemBps_) {
    if (!bp.condition.isEmpty()) {
      bp.condition.clear();
      ++n;
    }
  }
  return n;
}

int DebugBackendClient::applyConditionToAllSoft(const QString& expression) {
  const QString expr = expression.trimmed();
  std::lock_guard<std::mutex> lock(userBpMu_);
  int n = 0;
  for (UserBp& bp : userBps_) {
    bp.condition = expr;
    ++n;
  }
  return n;
}

int DebugBackendClient::applyConditionToAddresses(const QVector<quint64>& addrs,
                                                  const QString& expression) {
  const QString expr = expression.trimmed();
  int n = 0;
  for (quint64 addr : addrs) {
    if (addr == 0) continue;
    setUserBreakpointCondition(addr, expr);
    ++n;
  }
  return n;
}

int DebugBackendClient::importBreakpointConditionsFromText(const QString& text) {
  int n = 0;
  const QStringList lines =
      text.split(QRegularExpression(QStringLiteral("[\r\n]+")), Qt::SkipEmptyParts);
  for (QString line : lines) {
    line = line.trimmed();
    if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) continue;
    quint64 addr = 0;
    QString expr;
    if (line.contains(QLatin1Char('|'))) {
      const QString left = line.section(QLatin1Char('|'), 0, 0).trimmed();
      expr = line.section(QLatin1Char('|'), 1).trimmed();
      QString tok = left;
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      addr = tok.toULongLong(&ok, 16);
      if (!ok) continue;
    } else {
      const int idx = line.indexOf(QStringLiteral("0x"), 0, Qt::CaseInsensitive);
      if (idx < 0) continue;
      int end = idx + 2;
      while (end < line.size()) {
        const QChar c = line.at(end);
        if (!((c >= QLatin1Char('0') && c <= QLatin1Char('9')) ||
              (c >= QLatin1Char('a') && c <= QLatin1Char('f')) ||
              (c >= QLatin1Char('A') && c <= QLatin1Char('F'))))
          break;
        ++end;
      }
      QString tok = line.mid(idx, end - idx);
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      addr = tok.toULongLong(&ok, 16);
      if (!ok || addr == 0) continue;
      const int sep = line.lastIndexOf(QStringLiteral("  ·  "));
      if (sep >= 0) expr = line.mid(sep + 4).trimmed();
    }
    if (addr == 0) continue;
    if (!hasUserBreakpoint(addr) && !hasUserHardwareBreakpoint(addr) &&
        !hasUserMemoryBreakpoint(addr)) {
      setUserBreakpoint(addr);
    }
    setUserBreakpointCondition(addr, expr);
    ++n;
  }
  return n;
}

void DebugBackendClient::noteUserBreakpointHit(quint64 addr) {
  if (addr == 0) return;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    bool found = false;
    for (UserBp& bp : userBps_) {
      if (bp.addr == addr) {
        ++bp.hitCount;
        found = true;
        break;
      }
    }
    if (!found) {
      for (UserHwBp& bp : userHwBps_) {
        if (bp.addr == addr) {
          ++bp.hitCount;
          found = true;
          break;
        }
      }
    }
    if (!found) {
      for (UserMemBp& bp : userMemBps_) {
        if (bp.base == addr || (addr >= bp.base && addr < bp.base + bp.size)) {
          ++bp.hitCount;
          found = true;
          break;
        }
      }
    }
    if (!found) return;
  }
  QMetaObject::invokeMethod(
      this, [this]() { emitBreakpointsChanged(); }, Qt::QueuedConnection);
}

QStringList DebugBackendClient::symbolTreeText(int exportsPerMod) const {
  if (exportsPerMod < 1) exportsPerMod = 1;
  if (exportsPerMod > 64) exportsPerMod = 64;
  QStringList out;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (debugging_.load() && pi && pi->hProcess) nlEnsureSym(pi->hProcess, pdbSearchPath_);

  // G-SYM-PDB：Function / PublicSymbol / Thunk
  constexpr DWORD kSymTagFunction = 5;
  constexpr DWORD kSymTagPublicSymbol = 10;
  constexpr DWORD kSymTagThunk = 27;
  struct PdbEnumCtx {
    QStringList rows;
    int maxN = 0;
  };
  auto enumPdb = [](PSYMBOL_INFO pSym, ULONG /*Size*/, PVOID user) -> BOOL {
    auto* ctx = static_cast<PdbEnumCtx*>(user);
    if (!pSym || !ctx) return FALSE;
    if (static_cast<int>(ctx->rows.size()) >= ctx->maxN) return FALSE;
    if (pSym->Address == 0 || !pSym->Name || pSym->Name[0] == '\0') return TRUE;
    const DWORD tag = pSym->Tag;
    if (tag != kSymTagFunction && tag != kSymTagPublicSymbol && tag != kSymTagThunk) return TRUE;
    QString name = QString::fromLocal8Bit(pSym->Name);
    if (name.size() > 96) name = name.left(96);
    ctx->rows << QStringLiteral("0x%1  %2").arg(fmtHex(pSym->Address)).arg(name);
    return TRUE;
  };

  const QStringList mods = buildModuleRows();
  int shown = 0;
  for (const QString& modRow : mods) {
    if (shown >= 40) {
      out << QStringLiteral("…（模块截断）");
      break;
    }
    out << modRow;
    const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
    const auto m = hx.match(modRow);
    if (!m.hasMatch()) {
      ++shown;
      continue;
    }
    bool ok = false;
    const quint64 base = m.captured(1).toULongLong(&ok, 16);
    if (!ok || !base) {
      ++shown;
      continue;
    }

    QStringList kids;
    bool fromPdb = false;
    if (pi && pi->hProcess) {
      PdbEnumCtx ctx;
      ctx.maxN = exportsPerMod;
      SymEnumSymbols(pi->hProcess, static_cast<ULONG64>(base), "*", enumPdb, &ctx);
      if (!ctx.rows.isEmpty()) {
        kids = ctx.rows;
        fromPdb = true;
      }
    }
    int exportAddrTotal = 0;
    if (kids.isEmpty()) {
      const QStringList ex = buildModuleExportRows(base);
      for (const QString& line : ex) {
        // 跳过「（导出 n 项）」等抬头，只收带址行
        if (!line.contains(QStringLiteral("0x"), Qt::CaseInsensitive)) continue;
        ++exportAddrTotal;
        if (kids.size() < exportsPerMod) kids << line;
      }
    }
    if (fromPdb && !kids.isEmpty())
      out << QStringLiteral("  └ （PDB %1）").arg(kids.size());
    for (const QString& k : kids) out << QStringLiteral("  └ %1").arg(k);
    if (!fromPdb && exportAddrTotal > kids.size())
      out << QStringLiteral("  └ … +%1").arg(exportAddrTotal - kids.size());
    ++shown;
  }
  return out;
}

bool DebugBackendClient::buildStackSlotRows(QStringList* rows, QVector<quint64>* addrs,
                                            QString* errorOut, quint64 base) const {
  if (rows) rows->clear();
  if (addrs) addrs->clear();
  if (errorOut) errorOut->clear();
  if (!rows || !addrs) {
    if (errorOut) *errorOut = QStringLiteral("内部：输出指针空");
    return false;
  }
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }
  const int codeBits = stopCodeBits();
  if (codeBits == 0) {
    if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
    return false;
  }
  const quint64 csp = base != 0 ? base : currentCsp();
  if (csp == 0) {
    if (errorOut) *errorOut = QStringLiteral("CSP=0");
    return false;
  }
  const int kPtr = codeBits == 32 ? 4 : 8;
  constexpr int kSlots = 48;
  unsigned char buf[kSlots * 8] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(csp), buf, kSlots * kPtr, &got) ||
      got < static_cast<SIZE_T>(kPtr)) {
    if (errorOut) *errorOut = QStringLiteral("读栈失败 @ 0x%1").arg(fmtHex(csp));
    return false;
  }
  const int n = static_cast<int>(got / kPtr);
  constexpr int kMaxSym = 24;
  int symUsed = 0;
  for (int i = 0; i < n; ++i) {
    quint64 val = 0;
    memcpy(&val, buf + i * kPtr, kPtr);
    const quint64 slot = csp + static_cast<quint64>(i * kPtr);
    QString row = QStringLiteral("[sp+%1]  @0x%2  = 0x%3")
                      .arg(i * kPtr, 3, 10, QLatin1Char(' '))
                      .arg(fmtHex(slot))
                      .arg(fmtHex(val));
    if (val != 0 && symUsed < kMaxSym) {
      QString note;
      const QString mod = moduleShortNameFromAddress(val);
      if (!mod.isEmpty()) note = mod;
      const QString sym = symbolNameFromAddress(val);
      if (!sym.isEmpty()) {
        if (!note.isEmpty()) note += QLatin1Char('!');
        note += sym;
      }
      if (!note.isEmpty()) {
        row += QStringLiteral("  ; %1").arg(note);
        ++symUsed;
      }
    }
    rows->append(row);
    addrs->append(val != 0 ? val : slot);
  }
  return !rows->isEmpty();
}

QString DebugBackendClient::buildSourceHint() const {
  if (!debugging_.load()) return QStringLiteral("（未在调试）");
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess || !pi->hThread) return QStringLiteral("（无进程）");
  if (stopCodeBits() == 0) return QStringLiteral("看不出是 32 位还是 64 位");
  const quint64 cip = currentCip();
  if (cip == 0) return QStringLiteral("（CIP=0）");

  QString modShort;
  QString modPath;
  quint64 modBase = 0;
  quint64 rva = 0;
  const bool haveMod = moduleLocateAt(pi->hProcess, cip, &modShort, &modPath, &modBase, &rva);

  // D64 ★F：dbghelp 行号；无 PDB 诚实说明 + 模块定位（非假 Source 视图）
  if (!nlEnsureSym(pi->hProcess, pdbSearchPath_)) {
    return QStringLiteral("Source：SymInitialize 失败（err=%1）").arg(GetLastError());
  }
  IMAGEHLP_LINE64 line{};
  line.SizeOfStruct = sizeof(line);
  DWORD disp = 0;
  QString result;
  if (SymGetLineFromAddr64(pi->hProcess, cip, &disp, &line) && line.FileName) {
    result = QStringLiteral("Source\n文件：%1\n行号：%2\nCIP：0x%3\n位移：%4")
                 .arg(QString::fromLocal8Bit(line.FileName))
                 .arg(line.LineNumber)
                 .arg(QString::number(cip, 16).toUpper())
                 .arg(disp);
    if (haveMod)
      result += QStringLiteral("\n模块：%1  基址 0x%2  RVA 0x%3")
                    .arg(modShort)
                    .arg(QString::number(modBase, 16).toUpper())
                    .arg(QString::number(rva, 16).toUpper());
  } else {
    char nameBuf[sizeof(SYMBOL_INFO) + 256] = {};
    auto* sym = reinterpret_cast<SYMBOL_INFO*>(nameBuf);
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen = 255;
    DWORD64 disp64 = 0;
    const bool haveSym = SymFromAddr(pi->hProcess, cip, &disp64, sym) && sym->Name[0];
    QStringList lines;
    lines << QStringLiteral("Source：无源码行号（缺 PDB 或未编进行号）");
    lines << QStringLiteral("CIP：0x%1").arg(QString::number(cip, 16).toUpper());
    if (haveMod) {
      lines << QStringLiteral("模块：%1").arg(modShort);
      lines << QStringLiteral("基址：0x%1  RVA：0x%2")
                   .arg(QString::number(modBase, 16).toUpper())
                   .arg(QString::number(rva, 16).toUpper());
      if (!modPath.isEmpty()) lines << QStringLiteral("路径：%1").arg(modPath);
    } else {
      lines << QStringLiteral("模块：读不到（地址不在已枚举映像里）");
    }
    if (haveSym) {
      lines << QStringLiteral("符号：%1 +0x%2")
                   .arg(QString::fromLocal8Bit(sym->Name))
                   .arg(QString::number(static_cast<quint64>(disp64), 16).toUpper());
    } else {
      lines << QStringLiteral("符号：无（导出表/PDB 都没对上）");
    }
    if (!pdbSearchPath_.isEmpty())
      lines << QStringLiteral("PDB 搜索路径：%1").arg(pdbSearchPath_);
    else
      lines << QStringLiteral("PDB 搜索路径：（系统默认）");
    lines << QStringLiteral("怎么弄：把同名 .pdb 放到模块同目录，或在「其余 → 符号」填 PDB 搜索路径后刷新 Source。");
    lines << QStringLiteral("（不做假源码浏览；有 PDB 才会出文件/行号）");
    result = lines.join(QLatin1Char('\n'));
  }
  SymCleanup(pi->hProcess);
  return result;
}

bool DebugBackendClient::buildSourceFollow(QString* textOut, quint64* cipOut,
                                           QString* errorOut) const {
  if (textOut) textOut->clear();
  if (cipOut) *cipOut = 0;
  if (errorOut) errorOut->clear();
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  const quint64 cip = currentCip();
  if (cip == 0) {
    if (errorOut) *errorOut = QStringLiteral("CIP=0");
    return false;
  }
  if (cipOut) *cipOut = cip;
  if (textOut) *textOut = buildSourceHint();
  return true;
}

QStringList DebugBackendClient::buildModuleRows() const {
  QStringList rows;
  if (!debugging_.load()) {
    rows << QStringLiteral("（未在调试）");
    return rows;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    rows << QStringLiteral("（无进程句柄）");
    return rows;
  }
  HANDLE h = pi->hProcess;

  struct ModEnt {
    quint64 base = 0;
    quint64 size = 0;
    QString path;
    bool fromLdrOnly = false;
  };
  QHash<quint64, ModEnt> byBase;

  // 1) PSAPI：动态扩容；LIST_MODULES_ALL 对齐宿主「尽量全」（WebView 等常超旧 1024 帽）
  auto enumInto = [&](DWORD filter, QHash<quint64, ModEnt>* dest) {
    if (!dest) return false;
    std::vector<HMODULE> mods(256);
    DWORD needed = 0;
    for (int grow = 0; grow < 8; ++grow) {
      needed = 0;
      const BOOL ok = EnumProcessModulesEx(
          h, mods.data(), static_cast<DWORD>(mods.size() * sizeof(HMODULE)), &needed, filter);
      if (ok && needed <= mods.size() * sizeof(HMODULE)) break;
      if (needed < sizeof(HMODULE)) return false;
      const size_t want = needed / sizeof(HMODULE) + 64;
      if (want <= mods.size()) return false;
      mods.resize(want);
    }
    const unsigned count = needed / sizeof(HMODULE);
    for (unsigned i = 0; i < count && i < mods.size(); ++i) {
      if (!mods[i]) continue;
      const quint64 base = reinterpret_cast<quintptr>(mods[i]);
      ModEnt& e = (*dest)[base];
      e.base = base;
      e.fromLdrOnly = false;
      MODULEINFO mi{};
      if (GetModuleInformation(h, mods[i], &mi, sizeof(mi)))
        e.size = static_cast<quint64>(mi.SizeOfImage);
      wchar_t path[MAX_PATH * 4] = {};
      if (GetModuleFileNameExW(h, mods[i], path, static_cast<DWORD>(sizeof(path) / sizeof(path[0]))) &&
          path[0])
        e.path = QString::fromWCharArray(path);
      else if (e.path.isEmpty())
        e.path = QStringLiteral("（无名）");
    }
    return count > 0;
  };

  const bool enumOk =
      enumInto(LIST_MODULES_ALL, &byBase) || enumInto(LIST_MODULES_DEFAULT, &byBase);

  // 2) PEB LDR InLoadOrder：【NovusDbg】同路；补上 Enum 漏的（WebView 等动态载入常见）
  {
    QString pebErr;
    const quint64 peb = pebAddress(&pebErr);
#if defined(_WIN64)
    const quint64 kLdrOff = 0x18;
    const quint64 kInLoadOrder = 0x10;
    const quint64 kDllBase = 0x30;
    const quint64 kSizeOfImage = 0x40;
    const quint64 kFullDllName = 0x48;
    const quint64 kUsBuffer = 0x08;
#else
    const quint64 kLdrOff = 0x0C;
    const quint64 kInLoadOrder = 0x0C;
    const quint64 kDllBase = 0x18;
    const quint64 kSizeOfImage = 0x20;
    const quint64 kFullDllName = 0x24;
    const quint64 kUsBuffer = 0x04;
#endif
    quint64 ldr = 0;
    if (peb && readPointerAt(peb + kLdrOff, &ldr, nullptr) && ldr) {
      const quint64 listHead = ldr + kInLoadOrder;
      quint64 flink = 0;
      if (readPointerAt(listHead, &flink, nullptr) && flink) {
        int guard = 0;
        quint64 entry = flink;
        while (entry && entry != listHead && guard++ < 2048) {
          quint64 dllBase = 0;
          if (!readPointerAt(entry + kDllBase, &dllBase, nullptr) || dllBase == 0) break;
          ULONG sizeImg = 0;
          SIZE_T got = 0;
          MemoryReadSafe(h, reinterpret_cast<LPVOID>(entry + kSizeOfImage), &sizeImg, sizeof(sizeImg),
                         &got);
          quint64 nameBuf = 0;
          readPointerAt(entry + kFullDllName + kUsBuffer, &nameBuf, nullptr);
          QString name;
          if (nameBuf) readUtf16At(nameBuf, &name, nullptr);
          auto it = byBase.find(dllBase);
          if (it == byBase.end()) {
            ModEnt e;
            e.base = dllBase;
            e.size = static_cast<quint64>(sizeImg);
            e.path = name.isEmpty() ? QStringLiteral("（LDR 无名）") : name;
            e.fromLdrOnly = true;
            byBase.insert(dllBase, e);
          } else {
            if (it->size == 0 && sizeImg != 0) it->size = static_cast<quint64>(sizeImg);
            if ((it->path.isEmpty() || it->path.startsWith(QStringLiteral("（"))) && !name.isEmpty())
              it->path = name;
          }
          quint64 next = 0;
          if (!readPointerAt(entry, &next, nullptr) || !next || next == entry) break;
          entry = next;
        }
      }
    }
  }

  if (byBase.isEmpty()) {
    if (!enumOk)
      rows << QStringLiteral("（EnumProcessModules 失败 err=%1）").arg(GetLastError());
    else
      rows << QStringLiteral("（0 模块）");
    return rows;
  }

  auto flushSorted = [&](const QHash<quint64, ModEnt>& map, int* ldrOnlyOut) {
    QList<quint64> bases = map.keys();
    std::sort(bases.begin(), bases.end());
    int ldrOnly = 0;
    for (quint64 b : bases) {
      const ModEnt& e = map.value(b);
      if (e.fromLdrOnly) ++ldrOnly;
      rows << QStringLiteral("0x%1  +0x%2  %3")
                  .arg(fmtHex(e.base))
                  .arg(fmtHex(e.size))
                  .arg(e.path);
    }
    if (ldrOnlyOut) *ldrOnlyOut = ldrOnly;
    return bases.size();
  };

  int ldrOnly = 0;
  const int nMain = flushSorted(byBase, &ldrOnly);
#if defined(_WIN64)
  if (debuggerSeesWow32(h)) {
    QHash<quint64, ModEnt> wowMap;
    if (!enumInto(LIST_MODULES_32BIT, &wowMap) || wowMap.isEmpty()) {
      rows << QStringLiteral("这一侧没有 32 位模块");
    } else {
      rows << QStringLiteral("（32 位）");
      int wowLdr = 0;
      flushSorted(wowMap, &wowLdr);
      Q_UNUSED(wowLdr);
    }
  }
#endif
  if (ldrOnly > 0) {
    rows << QStringLiteral("（Enum∪LDR · 共 %1 · 仅LDR补 %2）").arg(nMain).arg(ldrOnly);
  }
  return rows;
}

QStringList DebugBackendClient::buildModuleExportRows(quint64 moduleBase) const {
  QStringList rows;
  if (!debugging_.load()) {
    rows << QStringLiteral("（未在调试）");
    return rows;
  }
  if (moduleBase == 0) {
    rows << QStringLiteral("（模块基址为 0）");
    return rows;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    rows << QStringLiteral("（无进程句柄）");
    return rows;
  }
  HANDLE h = pi->hProcess;
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE) {
    rows << QStringLiteral("（非 PE / 读 DOS 失败）");
    return rows;
  }
  DWORD exportRva = 0;
  DWORD exportSize = 0;
  if (!moduleExportDir(h, moduleBase, &exportRva, &exportSize)) {
    rows << QStringLiteral("（读 NT 头失败）");
    return rows;
  }
  if (exportRva == 0 || exportSize == 0) {
    // 多数 exe 本来就没有导出目录；写清基址，避免误以为选错模块
    rows << QStringLiteral("（这一模块没有导出目录 · 多数 exe 本来就没有）");
    rows << QStringLiteral("基址 0x%1").arg(fmtHex(moduleBase));
    wchar_t path[MAX_PATH] = {};
    if (GetModuleFileNameExW(h, reinterpret_cast<HMODULE>(static_cast<uintptr_t>(moduleBase)), path,
                             MAX_PATH) &&
        path[0]) {
      rows << QStringLiteral("路径 %1").arg(QString::fromWCharArray(path));
    }
    return rows;
  }
  IMAGE_EXPORT_DIRECTORY expDir{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + exportRva), &expDir, sizeof(expDir),
                      &got)) {
    rows << QStringLiteral("（读导出目录失败）");
    return rows;
  }
  if (expDir.NumberOfFunctions == 0) {
    rows << QStringLiteral("（导出目录空 · 0 函数）");
    rows << QStringLiteral("基址 0x%1").arg(fmtHex(moduleBase));
    return rows;
  }
  std::vector<DWORD> funcs(expDir.NumberOfFunctions);
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + expDir.AddressOfFunctions),
                      funcs.data(), funcs.size() * sizeof(DWORD), &got)) {
    rows << QStringLiteral("（读导出表失败）");
    return rows;
  }
  constexpr unsigned kMaxShow = 2000;
  unsigned shown = 0;
  if (expDir.NumberOfNames == 0) {
    // 仅序号导出（部分 dll/自写 pe）
    for (DWORD i = 0; i < expDir.NumberOfFunctions && shown < kMaxShow; ++i) {
      const DWORD rva = funcs[i];
      if (rva == 0) continue;
      const quint64 addr = moduleBase + rva;
      const DWORD ord = expDir.Base + i;
      rows << QStringLiteral("0x%1  #%2").arg(fmtHex(addr)).arg(ord);
      ++shown;
    }
    if (rows.isEmpty()) {
      rows << QStringLiteral("（0 命名导出 · 序号表也空）");
      rows << QStringLiteral("基址 0x%1").arg(fmtHex(moduleBase));
    }
    return rows;
  }
  std::vector<DWORD> names(expDir.NumberOfNames);
  std::vector<WORD> ords(expDir.NumberOfNames);
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + expDir.AddressOfNames), names.data(),
                      names.size() * sizeof(DWORD), &got) ||
      !MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + expDir.AddressOfNameOrdinals),
                      ords.data(), ords.size() * sizeof(WORD), &got)) {
    rows << QStringLiteral("（读导出表失败）");
    return rows;
  }
  for (DWORD i = 0; i < expDir.NumberOfNames && shown < kMaxShow; ++i) {
    char ename[256] = {};
    if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + names[i]), ename, sizeof(ename) - 1,
                        &got)) {
      continue;
    }
    const WORD ord = ords[i];
    if (ord >= funcs.size()) continue;
    const DWORD rva = funcs[ord];
    if (rva == 0) continue;
    const quint64 addr = moduleBase + rva;
    rows << QStringLiteral("0x%1  %2").arg(fmtHex(addr)).arg(QString::fromLatin1(ename));
    ++shown;
  }
  if (rows.isEmpty()) {
    rows << QStringLiteral("（未能解析导出名）");
  } else if (expDir.NumberOfNames > kMaxShow) {
    rows.prepend(QStringLiteral("（显示前 %1 / 共 %2 命名导出）")
                     .arg(kMaxShow)
                     .arg(expDir.NumberOfNames));
  } else {
    rows.prepend(QStringLiteral("（导出 %1 项）").arg(shown));
  }
  return rows;
}

QStringList DebugBackendClient::buildThreadRows() const {
  auto prioLabel = [](int prio) -> QString {
    if (prio == THREAD_PRIORITY_ERROR_RETURN) return QStringLiteral("—");
    switch (prio) {
      case THREAD_PRIORITY_IDLE:
        return QStringLiteral("Idle");
      case THREAD_PRIORITY_LOWEST:
        return QStringLiteral("Lowest");
      case THREAD_PRIORITY_BELOW_NORMAL:
        return QStringLiteral("BelowNormal");
      case THREAD_PRIORITY_NORMAL:
        return QStringLiteral("Normal");
      case THREAD_PRIORITY_ABOVE_NORMAL:
        return QStringLiteral("AboveNormal");
      case THREAD_PRIORITY_HIGHEST:
        return QStringLiteral("Highest");
      case THREAD_PRIORITY_TIME_CRITICAL:
        return QStringLiteral("TimeCritical");
      default:
        return QStringLiteral("—");
    }
  };
  QStringList rows;
  if (!debugging_.load()) {
    rows << QStringLiteral("（未在调试）");
    return rows;
  }
  const quint32 pid = debugPid_;
  if (pid == 0) {
    rows << QStringLiteral("（无 debugPid）");
    return rows;
  }

  DWORD engineTid = 0;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (pi && pi->hThread) engineTid = GetThreadId(pi->hThread);
  const quint32 viewTid = viewThreadId_.load();
  const DWORD starTid = viewTid != 0 ? viewTid : engineTid;

  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  if (snap == INVALID_HANDLE_VALUE) {
    rows << QStringLiteral("（Thread32 快照失败 err=%1）").arg(GetLastError());
    return rows;
  }
  THREADENTRY32 te{};
  te.dwSize = sizeof(te);
  if (Thread32First(snap, &te)) {
    do {
      if (te.th32OwnerProcessID != pid) continue;
      const bool star = (starTid != 0 && te.th32ThreadID == starTid);
      const bool eng = (engineTid != 0 && te.th32ThreadID == engineTid);
      QString mark = QStringLiteral("  ");
      if (star) mark = QStringLiteral("* ");
      QString ipStr = QStringLiteral("?");
      QString ipName = QStringLiteral("RIP");
      QString prioStr = QStringLiteral("—");
      QString susMark;  // R-721：空 / [挂起] / —
      HANDLE th = OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME,
                             FALSE, te.th32ThreadID);
      if (th) {
        const int bits = stopCodeBits();
        quint64 ip = 0;
        bool okIp = false;
#if defined(_WIN64)
        if (bits == 32) {
          WOW64_CONTEXT wow{};
          if (readWow64Full(th, &wow)) {
            ip = wow.Eip;
            okIp = true;
          }
          ipName = QStringLiteral("EIP");
        } else {
          CONTEXT ctx{};
          ctx.ContextFlags = CONTEXT_CONTROL;
          bool okCtx = GetThreadContext(th, &ctx);
          if (!okCtx) {
            const DWORD prev = SuspendThread(th);
            okCtx = GetThreadContext(th, &ctx);
            if (prev != static_cast<DWORD>(-1)) ResumeThread(th);
          }
          if (okCtx) {
            ip = ctx.Rip;
            okIp = true;
          }
          ipName = QStringLiteral("RIP");
        }
#else
        CONTEXT ctx{};
        ctx.ContextFlags = CONTEXT_CONTROL;
        bool okCtx = GetThreadContext(th, &ctx);
        if (!okCtx) {
          const DWORD prev = SuspendThread(th);
          okCtx = GetThreadContext(th, &ctx);
          if (prev != static_cast<DWORD>(-1)) ResumeThread(th);
        }
        if (okCtx) {
          ip = ctx.Eip;
          okIp = true;
        }
        ipName = QStringLiteral("EIP");
#endif
        if (okIp) ipStr = QStringLiteral("0x") + fmtHex(ip);
        prioStr = prioLabel(GetThreadPriority(th));
        // R-721：ThreadSuspendCount（易取则标 [挂起]；取不到「—」）
        {
          using NtQit = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
          static NtQit pNtQit = reinterpret_cast<NtQit>(
              GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread"));
          ULONG sc = 0;
          ULONG retLen = 0;
          if (pNtQit &&
              pNtQit(th, 35 /* ThreadSuspendCount */, &sc, sizeof(sc), &retLen) >= 0) {
            if (sc > 0) susMark = QStringLiteral("  [挂起]");
          } else {
            susMark = QStringLiteral("  —");
          }
        }
        CloseHandle(th);
      } else {
        susMark = QStringLiteral("  —");
      }
      // Titan 调试主线程（pi->hThread）标 [主线程]；* = 视图线程（步进跟这条）
      rows << QStringLiteral("%1TID=%2  %3=%4  pri=%5%6%7")
                  .arg(mark)
                  .arg(te.th32ThreadID)
                  .arg(ipName)
                  .arg(ipStr)
                  .arg(prioStr)
                  .arg(eng ? QStringLiteral("  [主线程]") : QString())
                  .arg(susMark);
    } while (Thread32Next(snap, &te));
  }
  CloseHandle(snap);
  if (rows.isEmpty()) {
    rows << QStringLiteral("（pid=%1 下无线程）").arg(pid);
  } else {
    rows.prepend(QStringLiteral(
        "（* = 视图线程·步进跟它 · [主线程]=入口线程 · RIP/EIP=当前指令 · 双击切换）"));
  }
  return rows;
}

quint32 DebugBackendClient::engineThreadId() const {
  if (!debugging_.load()) return 0;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint32>(GetThreadId(pi->hThread));
}

bool DebugBackendClient::suspendThreadById(quint32 tid, QString* errorOut) {
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  if (tid == 0) {
    if (errorOut) *errorOut = QStringLiteral("无效 TID");
    return false;
  }
  const quint32 eng = engineThreadId();
  if (eng != 0 && tid == eng) {
    if (errorOut)
      *errorOut = QStringLiteral("拒绝挂起主线程 TID=%1（易卡死闸）").arg(tid);
    return false;
  }
  HANDLE th = OpenThread(THREAD_SUSPEND_RESUME | THREAD_QUERY_INFORMATION, FALSE, tid);
  if (!th) {
    if (errorOut)
      *errorOut = QStringLiteral("OpenThread 失败 tid=%1 err=%2").arg(tid).arg(GetLastError());
    return false;
  }
  const DWORD prev = SuspendThread(th);
  CloseHandle(th);
  if (prev == static_cast<DWORD>(-1)) {
    if (errorOut)
      *errorOut = QStringLiteral("SuspendThread 失败 tid=%1 err=%2").arg(tid).arg(GetLastError());
    return false;
  }
  return true;
}

bool DebugBackendClient::resumeThreadById(quint32 tid, QString* errorOut) {
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  if (tid == 0) {
    if (errorOut) *errorOut = QStringLiteral("无效 TID");
    return false;
  }
  HANDLE th = OpenThread(THREAD_SUSPEND_RESUME | THREAD_QUERY_INFORMATION, FALSE, tid);
  if (!th) {
    if (errorOut)
      *errorOut = QStringLiteral("OpenThread 失败 tid=%1 err=%2").arg(tid).arg(GetLastError());
    return false;
  }
  const DWORD prev = ResumeThread(th);
  CloseHandle(th);
  if (prev == static_cast<DWORD>(-1)) {
    if (errorOut)
      *errorOut = QStringLiteral("ResumeThread 失败 tid=%1 err=%2").arg(tid).arg(GetLastError());
    return false;
  }
  return true;
}

namespace {
QVector<quint32> collectDebugPidTids(quint32 pid) {
  QVector<quint32> tids;
  if (pid == 0) return tids;
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  if (snap == INVALID_HANDLE_VALUE) return tids;
  THREADENTRY32 te{};
  te.dwSize = sizeof(te);
  if (Thread32First(snap, &te)) {
    do {
      if (te.th32OwnerProcessID != pid) continue;
      tids.append(static_cast<quint32>(te.th32ThreadID));
    } while (Thread32Next(snap, &te));
  }
  CloseHandle(snap);
  return tids;
}
}  // namespace

void DebugBackendClient::thawStepFrozenThreads() {
  QVector<quint32> tids;
  {
    std::lock_guard<std::mutex> lock(stepFreezeMu_);
    tids = stepFreezeTids_;
    stepFreezeTids_.clear();
  }
  for (quint32 tid : tids) {
    HANDLE th = OpenThread(THREAD_SUSPEND_RESUME, FALSE, tid);
    if (!th) continue;
    ResumeThread(th);  // 只解我们多挂的那一层
    CloseHandle(th);
  }
}

void DebugBackendClient::prepareStepOnViewThread() {
  thawStepFrozenThreads();  // 上次残留先清
  const quint32 view = viewThreadId_.load();
  if (view == 0) return;

  // Titan StepInto/Over 认 DBGEvent.dwThreadId；切到视图线程再下 TF
  auto* ev = const_cast<DEBUG_EVENT*>(GetDebugData());
  if (ev && ev->dwThreadId != view) {
    ev->dwThreadId = view;
  }

  // 临时挂起其它线程，避免多线程下单步「飞」到别的 TID
  QVector<quint32> frozen;
  for (quint32 tid : collectDebugPidTids(debugPid_)) {
    if (tid == 0 || tid == view) continue;
    HANDLE th = OpenThread(THREAD_SUSPEND_RESUME, FALSE, tid);
    if (!th) continue;
    if (SuspendThread(th) != static_cast<DWORD>(-1)) frozen.append(tid);
    CloseHandle(th);
  }
  {
    std::lock_guard<std::mutex> lock(stepFreezeMu_);
    stepFreezeTids_ = frozen;
  }
  if (!frozen.isEmpty()) {
    QMetaObject::invokeMethod(
        this,
        [this, view, n = frozen.size()]() {
          emit log(QStringLiteral("步进跟视图线程 TID=%1 · 临时挂起其它 %2 条")
                       .arg(view)
                       .arg(n));
        },
        Qt::QueuedConnection);
  }
}

int DebugBackendClient::suspendAllNonEngineThreads(int* skippedEngineOut, int* failOut,
                                                   QString* lastErrorOut) {
  if (skippedEngineOut) *skippedEngineOut = 0;
  if (failOut) *failOut = 0;
  if (lastErrorOut) lastErrorOut->clear();
  if (!debugging_.load()) {
    if (lastErrorOut) *lastErrorOut = QStringLiteral("未在调试");
    return 0;
  }
  const quint32 eng = engineThreadId();
  int ok = 0;
  for (quint32 tid : collectDebugPidTids(debugPid_)) {
    if (eng != 0 && tid == eng) {
      if (skippedEngineOut) ++(*skippedEngineOut);
      continue;
    }
    QString err;
    if (suspendThreadById(tid, &err))
      ++ok;
    else {
      if (failOut) ++(*failOut);
      if (lastErrorOut) *lastErrorOut = err;
    }
  }
  return ok;
}

int DebugBackendClient::resumeAllNonEngineThreads(int* skippedEngineOut, int* failOut,
                                                  QString* lastErrorOut) {
  if (skippedEngineOut) *skippedEngineOut = 0;
  if (failOut) *failOut = 0;
  if (lastErrorOut) lastErrorOut->clear();
  if (!debugging_.load()) {
    if (lastErrorOut) *lastErrorOut = QStringLiteral("未在调试");
    return 0;
  }
  const quint32 eng = engineThreadId();
  int ok = 0;
  for (quint32 tid : collectDebugPidTids(debugPid_)) {
    if (eng != 0 && tid == eng) {
      if (skippedEngineOut) ++(*skippedEngineOut);
      continue;
    }
    QString err;
    if (resumeThreadById(tid, &err))
      ++ok;
    else {
      if (failOut) ++(*failOut);
      if (lastErrorOut) *lastErrorOut = err;
    }
  }
  return ok;
}

bool DebugBackendClient::setThreadPriorityById(quint32 tid, int priority, QString* errorOut) {
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  if (tid == 0) {
    if (errorOut) *errorOut = QStringLiteral("无效 TID");
    return false;
  }
  HANDLE th = OpenThread(THREAD_SET_INFORMATION | THREAD_QUERY_INFORMATION, FALSE, tid);
  if (!th) {
    if (errorOut)
      *errorOut = QStringLiteral("OpenThread 失败 tid=%1 err=%2").arg(tid).arg(GetLastError());
    return false;
  }
  const BOOL ok = SetThreadPriority(th, priority);
  const DWORD err = GetLastError();
  CloseHandle(th);
  if (!ok) {
    if (errorOut)
      *errorOut = QStringLiteral("SetThreadPriority 失败 tid=%1 err=%2").arg(tid).arg(err);
    return false;
  }
  return true;
}

bool DebugBackendClient::buildCallStackFrames(QStringList* frameLines, QVector<quint64>* pcs,
                                              QString* errorOut, quint64* firstReturn,
                                              quint32 walkTid) const {
  if (frameLines) frameLines->clear();
  if (pcs) pcs->clear();
  if (errorOut) errorOut->clear();
  if (firstReturn) *firstReturn = 0;
  if (!frameLines || !pcs) {
    if (errorOut) *errorOut = QStringLiteral("内部：输出指针空");
    return false;
  }
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程");
    return false;
  }

  HANDLE walkTh = nullptr;
  CONTEXT ctx{};
  bool closeWalkTh = false;
  const bool peekOther = walkTid != 0;
  const quint32 viewTid = peekOther ? walkTid : viewThreadId_.load();
  if (viewTid != 0) {
    walkTh = OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME,
                        FALSE, viewTid);
    if (walkTh) {
      ctx.ContextFlags = CONTEXT_FULL;
      if (!GetThreadContext(walkTh, &ctx)) {
        const DWORD prev = SuspendThread(walkTh);
        const bool ok = GetThreadContext(walkTh, &ctx);
        if (prev != static_cast<DWORD>(-1)) ResumeThread(walkTh);
        if (!ok && !debuggerSeesWow32(pi->hProcess)) {
          CloseHandle(walkTh);
          walkTh = nullptr;
        }
      }
      if (walkTh) closeWalkTh = true;
    }
  }
  if (!walkTh) {
    if (peekOther) {
      if (errorOut) *errorOut = QStringLiteral("这条线程的栈读不到");
      return false;
    }
    if (!pi->hThread) {
      if (errorOut) *errorOut = QStringLiteral("无线程");
      return false;
    }
    walkTh = pi->hThread;
    ctx.ContextFlags = CONTEXT_FULL;
    if (!GetThreadContext(walkTh, &ctx) && !debuggerSeesWow32(pi->hProcess)) {
      if (errorOut)
        *errorOut = QStringLiteral("GetThreadContext 失败（err=%1）").arg(GetLastError());
      return false;
    }
  }

  const int codeBits = processCodeBits(pi->hProcess);
  if (codeBits == 0) {
    if (closeWalkTh && walkTh) CloseHandle(walkTh);
    if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
    return false;
  }
  WOW64_CONTEXT wctx{};
  if (debuggerSeesWow32(pi->hProcess)) {
    if (!walkTh || !readWow64Full(walkTh, &wctx)) {
      if (closeWalkTh && walkTh) CloseHandle(walkTh);
      if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
      return false;
    }
  }

  if (!nlEnsureSym(pi->hProcess, pdbSearchPath_)) {
    if (closeWalkTh) CloseHandle(walkTh);
    if (errorOut) *errorOut = QStringLiteral("符号引擎未就绪");
    return false;
  }

  // G-CALL-NAMED / G-CALL-TYPE / G-CALL-STRUCT：形参名 + 类型；指针 UDT 一层字段
  constexpr DWORD kSymTagData = 7;
  constexpr DWORD kSymTagUDT = 11;
  constexpr DWORD kSymTagPointerType = 14;
  constexpr DWORD kSymTagArrayType = 15;
  constexpr DWORD kDataIsParam = 3;
  constexpr DWORD kDataIsMember = 7;
  auto sanitizeIdent = [](QString n, int maxLen) {
    n = n.trimmed();
    n.replace(QLatin1Char(' '), QLatin1Char('_'));
    if (n.size() > maxLen) n = n.left(maxLen);
    return n;
  };
  auto baseTypeLabel = [](DWORD bt, ULONG64 len) -> QString {
    switch (bt) {
      case 1:
        return QStringLiteral("void");
      case 2:
        return QStringLiteral("char");
      case 3:
        return QStringLiteral("wchar");
      case 6:
        return (len == 1)   ? QStringLiteral("i8")
               : (len == 2) ? QStringLiteral("i16")
               : (len == 8) ? QStringLiteral("i64")
                            : QStringLiteral("int");
      case 7:
        return (len == 1)   ? QStringLiteral("u8")
               : (len == 2) ? QStringLiteral("u16")
               : (len == 8) ? QStringLiteral("u64")
                            : QStringLiteral("uint");
      case 8:
        return (len == 4) ? QStringLiteral("float") : QStringLiteral("double");
      case 10:
        return QStringLiteral("bool");
      case 13:
        return QStringLiteral("long");
      case 14:
        return QStringLiteral("ulong");
      default:
        return {};
    }
  };
  std::function<QString(DWORD64, DWORD, int)> typeNameOf;
  typeNameOf = [&](DWORD64 modBase, DWORD typeIndex, int depth) -> QString {
    if (!typeIndex || modBase == 0 || depth > 4) return {};
    WCHAR* wname = nullptr;
    if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_SYMNAME, &wname) && wname) {
      QString n = sanitizeIdent(QString::fromWCharArray(wname), 16);
      LocalFree(wname);
      if (!n.isEmpty()) return n;
    }
    DWORD tag = 0;
    if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_SYMTAG, &tag)) {
      if (tag == kSymTagPointerType) {
        DWORD pointee = 0;
        if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_TYPE, &pointee) && pointee) {
          const QString inner = typeNameOf(modBase, pointee, depth + 1);
          return inner.isEmpty() ? QStringLiteral("ptr") : (inner + QLatin1Char('*'));
        }
        return QStringLiteral("ptr");
      }
      // G-CALL-ARRAY：类型旁注 T[N]
      if (tag == kSymTagArrayType) {
        DWORD count = 0;
        SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_COUNT, &count);
        DWORD elem = 0;
        SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_TYPE, &elem);
        const QString inner = elem ? typeNameOf(modBase, elem, depth + 1) : QString();
        const QString base = inner.isEmpty() ? QStringLiteral("T") : inner;
        return count > 0 ? QStringLiteral("%1[%2]").arg(base).arg(count)
                         : (base + QStringLiteral("[]"));
      }
    }
    DWORD bt = 0;
    ULONG64 len = 0;
    if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_BASETYPE, &bt)) {
      SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_LENGTH, &len);
      return baseTypeLabel(bt, len);
    }
    return {};
  };
  auto collectFormals = [&](DWORD64 modBase, DWORD typeOrIndex, QStringList* names,
                            QStringList* types, QVector<DWORD>* typeIdxs) {
    if (!names || !types || modBase == 0 || typeOrIndex == 0) return;
    DWORD count = 0;
    if (!SymGetTypeInfo(pi->hProcess, modBase, typeOrIndex, TI_GET_CHILDRENCOUNT, &count) ||
        count == 0) {
      return;
    }
    if (count > 64) count = 64;
    const size_t bytes =
        sizeof(TI_FINDCHILDREN_PARAMS) + static_cast<size_t>(count) * sizeof(ULONG);
    std::vector<char> raw(bytes, 0);
    auto* find = reinterpret_cast<TI_FINDCHILDREN_PARAMS*>(raw.data());
    find->Count = count;
    if (!SymGetTypeInfo(pi->hProcess, modBase, typeOrIndex, TI_FINDCHILDREN, find)) return;
    for (DWORD ci = 0; ci < find->Count && names->size() < 16; ++ci) {
      const DWORD child = find->ChildId[ci];
      DWORD tag = 0;
      if (!SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_SYMTAG, &tag)) continue;
      if (tag != kSymTagData) continue;
      DWORD kind = 0;
      if (!SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_DATAKIND, &kind)) continue;
      if (kind != kDataIsParam) continue;
      QString n;
      WCHAR* wname = nullptr;
      if (SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_SYMNAME, &wname) && wname) {
        n = sanitizeIdent(QString::fromWCharArray(wname), 24);
        LocalFree(wname);
      }
      QString ty;
      DWORD tyIdx = 0;
      if (SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_TYPE, &tyIdx) && tyIdx)
        ty = typeNameOf(modBase, tyIdx, 0);
      if (n.isEmpty() && ty.isEmpty()) continue;
      // G-CALL-THIS：首个无名指针形参标成 this（C++ 成员常见）
      if (n.isEmpty() && names->isEmpty() && !ty.isEmpty() &&
          (ty.endsWith(QLatin1Char('*')) || ty == QStringLiteral("ptr"))) {
        n = QStringLiteral("this");
      }
      names->append(n);
      types->append(ty);
      if (typeIdxs) typeIdxs->append(tyIdx);
    }
  };
  // G-CALL-ARRAY：数组类型读前最多 8 个元素（仅进「看参」）
  auto expandArrayAt = [&](DWORD64 modBase, DWORD arrTy, quint64 base, QStringList* out,
                           const QString& indent) {
    if (!out || modBase == 0 || arrTy == 0 || base == 0) return;
    DWORD count = 0;
    if (!SymGetTypeInfo(pi->hProcess, modBase, arrTy, TI_GET_COUNT, &count) || count == 0)
      count = 8;
    if (count > 8) count = 8;
    DWORD elemTy = 0;
    SymGetTypeInfo(pi->hProcess, modBase, arrTy, TI_GET_TYPE, &elemTy);
    ULONG64 elemLen = 0;
    if (elemTy)
      SymGetTypeInfo(pi->hProcess, modBase, elemTy, TI_GET_LENGTH, &elemLen);
    const int stride = (codeBits == 32) ? 4 : 8;
    if (elemLen == 0) elemLen = static_cast<ULONG64>(stride);
    if (elemLen > 8) elemLen = 8;
    for (DWORD i = 0; i < count; ++i) {
      const quint64 at = base + static_cast<quint64>(i) * elemLen;
      SIZE_T got = 0;
      quint64 v = 0;
      if (elemLen <= 4) {
        DWORD d = 0;
        if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(at), &d, sizeof(d), &got) ||
            got != sizeof(d))
          break;
        v = d;
      } else {
        ULONGLONG q = 0;
        if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(at), &q, sizeof(q), &got) ||
            got != sizeof(q))
          break;
        v = static_cast<quint64>(q);
      }
      out->append(QStringLiteral("%1[%2]=0x%3")
                      .arg(indent)
                      .arg(i)
                      .arg(QString::number(v, 16).toUpper()));
    }
  };
  // G-CALL-STRUCT / G-CALL-NEST / G-CALL-ARRAY：指针→UDT；嵌套≤2；数组成员展开
  std::function<void(DWORD64, DWORD, quint64, QStringList*, int, const QString&)> expandPtrFields;
  expandPtrFields = [&](DWORD64 modBase, DWORD typeIndex, quint64 addr, QStringList* out,
                        int depth, const QString& indent) {
    if (!out || modBase == 0 || typeIndex == 0 || addr == 0 || depth > 2) return;
    DWORD tag = 0;
    DWORD udt = typeIndex;
    if (SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_SYMTAG, &tag) &&
        tag == kSymTagPointerType) {
      DWORD pointee = 0;
      if (!SymGetTypeInfo(pi->hProcess, modBase, typeIndex, TI_GET_TYPE, &pointee) || !pointee)
        return;
      // 指针指向数组：按数组展开
      DWORD ptag = 0;
      if (SymGetTypeInfo(pi->hProcess, modBase, pointee, TI_GET_SYMTAG, &ptag) &&
          ptag == kSymTagArrayType) {
        expandArrayAt(modBase, pointee, addr, out, indent);
        return;
      }
      udt = pointee;
    } else if (tag == kSymTagArrayType) {
      expandArrayAt(modBase, typeIndex, addr, out, indent);
      return;
    }
    DWORD utag = 0;
    if (!SymGetTypeInfo(pi->hProcess, modBase, udt, TI_GET_SYMTAG, &utag) || utag != kSymTagUDT)
      return;
    DWORD count = 0;
    if (!SymGetTypeInfo(pi->hProcess, modBase, udt, TI_GET_CHILDRENCOUNT, &count) || count == 0)
      return;
    if (count > 64) count = 64;
    const size_t bytes =
        sizeof(TI_FINDCHILDREN_PARAMS) + static_cast<size_t>(count) * sizeof(ULONG);
    std::vector<char> raw(bytes, 0);
    auto* find = reinterpret_cast<TI_FINDCHILDREN_PARAMS*>(raw.data());
    find->Count = count;
    if (!SymGetTypeInfo(pi->hProcess, modBase, udt, TI_FINDCHILDREN, find)) return;
    const int stride = (codeBits == 32) ? 4 : 8;
    int added = 0;
    for (DWORD ci = 0; ci < find->Count && added < 6; ++ci) {
      const DWORD child = find->ChildId[ci];
      DWORD ctag = 0;
      if (!SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_SYMTAG, &ctag)) continue;
      if (ctag != kSymTagData) continue;
      DWORD kind = 0;
      if (!SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_DATAKIND, &kind)) continue;
      if (kind != kDataIsMember) continue;
      DWORD off = 0;
      if (!SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_OFFSET, &off)) continue;
      QString fn;
      WCHAR* wname = nullptr;
      if (SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_SYMNAME, &wname) && wname) {
        fn = sanitizeIdent(QString::fromWCharArray(wname), 20);
        LocalFree(wname);
      }
      if (fn.isEmpty()) fn = QStringLiteral("m%1").arg(added);
      ULONG64 mlen = static_cast<ULONG64>(stride);
      DWORD mty = 0;
      if (SymGetTypeInfo(pi->hProcess, modBase, child, TI_GET_TYPE, &mty) && mty)
        SymGetTypeInfo(pi->hProcess, modBase, mty, TI_GET_LENGTH, &mlen);
      if (mlen == 0) mlen = static_cast<ULONG64>(stride);
      if (mlen > 8) mlen = 8;
      const quint64 at = addr + static_cast<quint64>(off);
      DWORD mtag = 0;
      if (mty)
        SymGetTypeInfo(pi->hProcess, modBase, mty, TI_GET_SYMTAG, &mtag);
      // G-CALL-ARRAY：内嵌数组成员
      if (mtag == kSymTagArrayType) {
        out->append(QStringLiteral("%1.%2=@0x%3")
                        .arg(indent, fn, QString::number(at, 16).toUpper()));
        expandArrayAt(modBase, mty, at, out, indent + QStringLiteral("  "));
        ++added;
        continue;
      }
      SIZE_T got = 0;
      quint64 v = 0;
      if (mlen <= 4) {
        DWORD d = 0;
        if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(at), &d, sizeof(d), &got) ||
            got != sizeof(d))
          continue;
        v = d;
      } else {
        ULONGLONG q = 0;
        if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(at), &q, sizeof(q), &got) ||
            got != sizeof(q))
          continue;
        v = static_cast<quint64>(q);
      }
      out->append(QStringLiteral("%1.%2=0x%3")
                      .arg(indent, fn, QString::number(v, 16).toUpper()));
      ++added;
      // G-CALL-NEST：成员若是指针且还能再下一层，跟缩进展开
      if (depth < 2 && v != 0 && mty != 0 && mtag == kSymTagPointerType) {
        expandPtrFields(modBase, mty, v, out, depth + 1, indent + QStringLiteral("  "));
      }
    }
  };

  STACKFRAME64 frame{};
  DWORD machine = IMAGE_FILE_MACHINE_I386;
  CONTEXT* walkCtx = &ctx;
  // G-CALL-ARGS：顶帧优先用寄存器参数（x64 RCX/RDX/R8/R9；x86 栈上跳过返回址）
  quint64 topRegArgs[4] = {};
  quint64 topXmmArgs[6] = {};     // G-CALL-FLOAT / VECTORCALL：XMM0–5 低 64
  quint64 topXmmHiArgs[6] = {};   // XMM 高 64（拼 YMM 低 128）
  quint64 topYmmHiLo[6] = {};     // G-CALL-YMM：YMM 高 128 的 Low
  quint64 topYmmHiHi[6] = {};     // YMM 高 128 的 High
  quint64 topZmmExtra[6][4] = {}; // G-CALL-M512：ZMM 高 256（4×64）
  quint64 topZmm16[6][8] = {};    // G-CALL-ZMM16：ZMM16–21 整颗 512（8×64）
  quint64 topKmask[8] = {};       // G-CALL-KMASK：k0–k7
  bool haveTopRegArgs = false;
  bool haveTopXmmArgs = false;
  bool haveTopYmmArgs = false;
  bool haveTopZmmArgs = false;
  bool haveTopZmm16Args = false;
  bool haveTopKmaskArgs = false;
#if defined(_M_X64) || defined(__x86_64__)
  if (codeBits == 32) {
    machine = IMAGE_FILE_MACHINE_I386;
    frame.AddrPC.Offset = wctx.Eip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = wctx.Ebp;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Offset = wctx.Esp;
    frame.AddrStack.Mode = AddrModeFlat;
    walkCtx = reinterpret_cast<CONTEXT*>(&wctx);
  } else {
    machine = IMAGE_FILE_MACHINE_AMD64;
    frame.AddrPC.Offset = ctx.Rip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = ctx.Rbp;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Offset = ctx.Rsp;
    frame.AddrStack.Mode = AddrModeFlat;
    topRegArgs[0] = static_cast<quint64>(ctx.Rcx);
    topRegArgs[1] = static_cast<quint64>(ctx.Rdx);
    topRegArgs[2] = static_cast<quint64>(ctx.R8);
    topRegArgs[3] = static_cast<quint64>(ctx.R9);
    haveTopRegArgs = true;
    topXmmArgs[0] = ctx.Xmm0.Low;
    topXmmArgs[1] = ctx.Xmm1.Low;
    topXmmArgs[2] = ctx.Xmm2.Low;
    topXmmArgs[3] = ctx.Xmm3.Low;
    topXmmArgs[4] = ctx.Xmm4.Low;
    topXmmArgs[5] = ctx.Xmm5.Low;
    topXmmHiArgs[0] = static_cast<quint64>(ctx.Xmm0.High);
    topXmmHiArgs[1] = static_cast<quint64>(ctx.Xmm1.High);
    topXmmHiArgs[2] = static_cast<quint64>(ctx.Xmm2.High);
    topXmmHiArgs[3] = static_cast<quint64>(ctx.Xmm3.High);
    topXmmHiArgs[4] = static_cast<quint64>(ctx.Xmm4.High);
    topXmmHiArgs[5] = static_cast<quint64>(ctx.Xmm5.High);
    haveTopXmmArgs = true;
    // G-CALL-YMM / M512：AVX / AVX-512 XSTATE
    {
      const DWORD64 feat = GetEnabledXStateFeatures();
      DWORD64 wantMask = 0;
      if ((feat & XSTATE_MASK_AVX) != 0) wantMask |= XSTATE_MASK_AVX;
#ifdef XSTATE_MASK_AVX512
      if ((feat & XSTATE_MASK_AVX512) != 0) wantMask |= XSTATE_MASK_AVX512;
#endif
      if (wantMask != 0) {
        DWORD ctxSize = 0;
        InitializeContext(nullptr, CONTEXT_FULL | CONTEXT_XSTATE, nullptr, &ctxSize);
        if (ctxSize > 0) {
          std::vector<char> raw(static_cast<size_t>(ctxSize) + 64, 0);
          PCONTEXT xctx = nullptr;
          DWORD sz = ctxSize;
          if (InitializeContext(raw.data(), CONTEXT_FULL | CONTEXT_XSTATE, &xctx, &sz) &&
              xctx && SetXStateFeaturesMask(xctx, wantMask) &&
              GetThreadContext(walkTh, xctx)) {
            if ((wantMask & XSTATE_MASK_AVX) != 0) {
              DWORD len = 0;
              auto* ymm = reinterpret_cast<PM128A>(
                  LocateXStateFeature(xctx, XSTATE_AVX, &len));
              if (ymm && len >= 6 * sizeof(M128A)) {
                for (int yi = 0; yi < 6; ++yi) {
                  topYmmHiLo[yi] = ymm[yi].Low;
                  topYmmHiHi[yi] = static_cast<quint64>(ymm[yi].High);
                }
                haveTopYmmArgs = true;
              }
            }
#if defined(XSTATE_AVX512_ZMM_H)
            if ((wantMask & XSTATE_MASK_AVX512) != 0) {
              // ZMM0–15 高 256：每寄存器 2×M128A（接在 YMM 低 256 之后）
              DWORD zlen = 0;
              auto* zmm = reinterpret_cast<PM128A>(
                  LocateXStateFeature(xctx, XSTATE_AVX512_ZMM_H, &zlen));
              if (zmm && zlen >= 12 * sizeof(M128A)) {
                for (int zi = 0; zi < 6; ++zi) {
                  topZmmExtra[zi][0] = zmm[zi * 2].Low;
                  topZmmExtra[zi][1] = static_cast<quint64>(zmm[zi * 2].High);
                  topZmmExtra[zi][2] = zmm[zi * 2 + 1].Low;
                  topZmmExtra[zi][3] =
                      static_cast<quint64>(zmm[zi * 2 + 1].High);
                }
                haveTopZmmArgs = true;
              }
            }
#endif
#if !defined(XSTATE_AVX512_ZMM)
#define XSTATE_AVX512_ZMM (7)
#endif
#if defined(XSTATE_MASK_AVX512)
            if ((wantMask & XSTATE_MASK_AVX512) != 0) {
              // G-CALL-ZMM16：ZMM16–31 整颗；看参先吃 ZMM16–21
              DWORD z16len = 0;
              auto* z16 = reinterpret_cast<const quint64*>(
                  LocateXStateFeature(xctx, XSTATE_AVX512_ZMM, &z16len));
              if (z16 && z16len >= 6 * 64) {
                for (int zi = 0; zi < 6; ++zi) {
                  for (int w = 0; w < 8; ++w)
                    topZmm16[zi][w] = z16[static_cast<size_t>(zi) * 8 + w];
                }
                haveTopZmm16Args = true;
              }
#if !defined(XSTATE_AVX512_KMASK)
#define XSTATE_AVX512_KMASK (5)
#endif
              // G-CALL-KMASK：opmask k0–k7
              DWORD klen = 0;
              auto* kregs = reinterpret_cast<const ULONGLONG*>(
                  LocateXStateFeature(xctx, XSTATE_AVX512_KMASK, &klen));
              if (kregs && klen >= 8 * sizeof(ULONGLONG)) {
                for (int ki = 0; ki < 8; ++ki)
                  topKmask[ki] = static_cast<quint64>(kregs[ki]);
                haveTopKmaskArgs = true;
              }
            }
#endif
          }
        }
      }
    }
  }
#else
  frame.AddrPC.Offset = ctx.Eip;
  frame.AddrPC.Mode = AddrModeFlat;
  frame.AddrFrame.Offset = ctx.Ebp;
  frame.AddrFrame.Mode = AddrModeFlat;
  frame.AddrStack.Offset = ctx.Esp;
  frame.AddrStack.Mode = AddrModeFlat;
#endif

  auto hexU = [](quint64 v) {
    return QStringLiteral("0x%1").arg(QString::number(v, 16).toUpper());
  };
  // G-CALL-PARAM / G-CALL-VALUDT：最多 16 字；可选带回槽址（值传 UDT 展开用）
  // 参数勿名 slots：Qt 宏 slots 会把 if(slots) 吃成 if()
  auto peekStackWords = [&](quint64 base, int skipWords, QStringList* out, int maxWords,
                            QVector<quint64>* slotAddrs = nullptr) {
    if (!out || base == 0 || maxWords <= 0) return;
    const int stride = (codeBits == 32) ? 4 : 8;
    const int n = qMin(maxWords, 16);
    for (int k = 0; k < n; ++k) {
      const quint64 at = base + static_cast<quint64>((skipWords + k) * stride);
      if (slotAddrs) slotAddrs->append(at);
      SIZE_T got = 0;
      if (codeBits == 32) {
        DWORD d = 0;
        if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(at), &d, sizeof(d), &got) ||
            got != sizeof(d)) {
          out->append(QStringLiteral("—"));
          continue;
        }
        out->append(hexU(d));
      } else {
        ULONGLONG q = 0;
        if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(at), &q, sizeof(q), &got) ||
            got != sizeof(q)) {
          out->append(QStringLiteral("—"));
          continue;
        }
        out->append(hexU(static_cast<quint64>(q)));
      }
    }
  };

  for (int i = 0; i < 32; ++i) {
    if (!StackWalk64(machine, pi->hProcess, walkTh, &frame, walkCtx, nullptr,
                     SymFunctionTableAccess64, SymGetModuleBase64, nullptr)) {
      break;
    }
    if (frame.AddrPC.Offset == 0) break;
    if (i == 0 && firstReturn)
      *firstReturn = static_cast<quint64>(frame.AddrReturn.Offset);

    QString symName = QStringLiteral("无符号");
    QStringList formalNames;
    QStringList formalTypes;
    QVector<DWORD> formalTypeIdxs;
    DWORD64 formalModBase = 0;
    bool vectorCall = false;  // G-CALL-VECTORCALL
    char nameBuf[sizeof(SYMBOL_INFO) + 256] = {};
    auto* sym = reinterpret_cast<SYMBOL_INFO*>(nameBuf);
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen = 255;
    DWORD64 disp = 0;
    if (SymFromAddr(pi->hProcess, frame.AddrPC.Offset, &disp, sym) && sym->Name[0]) {
      // 单字母假名（B/R…）当无符号；位移仍保留便于定位
      const QString raw = QString::fromLocal8Bit(sym->Name).trimmed();
      if (raw.size() <= 1) {
        symName = QStringLiteral("无符号");
        if (disp != 0) symName += QStringLiteral("+%1").arg(hexU(disp));
      } else {
        symName = raw;
        if (disp != 0) symName += QStringLiteral("+%1").arg(hexU(disp));
      }
      formalModBase = sym->ModBase;
      // G-CALL-NAMED / G-CALL-TYPE / G-CALL-STRUCT：先符号 Index，再 TypeIndex
      collectFormals(sym->ModBase, sym->Index, &formalNames, &formalTypes, &formalTypeIdxs);
      if (formalNames.isEmpty() && formalTypes.isEmpty() && sym->TypeIndex != 0)
        collectFormals(sym->ModBase, sym->TypeIndex, &formalNames, &formalTypes,
                       &formalTypeIdxs);
      // G-CALL-VECTORCALL：CV_CALL_NEAR_VECTOR = 0x1f
      if (sym->TypeIndex != 0) {
        DWORD cc = 0;
        if (SymGetTypeInfo(pi->hProcess, sym->ModBase, sym->TypeIndex,
                           TI_GET_CALLING_CONVENTION, &cc) &&
            cc == 0x1fu)
          vectorCall = true;
      }
    }

    const quint64 pc = static_cast<quint64>(frame.AddrPC.Offset);
    const quint64 ret = static_cast<quint64>(frame.AddrReturn.Offset);
    // R-811：优先 Enum 映像短名（Sym 基址当 HMODULE 常失败）
    QString modName = moduleShortNameFromAddress(pc);
    if (modName.isEmpty()) modName = moduleShortLabel(pc);
    if (modName.isEmpty()) modName = QStringLiteral("?");
    const QString retText = ret == 0 ? QStringLiteral("返回 —")
                                     : QStringLiteral("返回 %1").arg(hexU(ret));
    const quint64 sp = static_cast<quint64>(frame.AddrStack.Offset);
    const QString spText = sp == 0 ? QStringLiteral("栈 —")
                                   : QStringLiteral("栈 %1").arg(hexU(sp));

    // G-CALL-ARGS / G-CALL-PARAM / G-CALL-VALUDT / G-CALL-VARARG：取字 + 栈槽址
    const int namedN = qMax(formalNames.size(), formalTypes.size());
    int wantArgs = qBound(4, namedN, 16);
    // G-CALL-VARARG：具名≥4 时多窥 2 字，供看参「…」
    if (namedN >= 4) wantArgs = qMin(qMax(wantArgs, namedN + 2), 16);
    QStringList argParts;
    QVector<quint64> argSlots;  // 0=寄存器参无槽址；非 0=值传 UDT 展开基址
    if (i == 0 && haveTopRegArgs) {
      if (vectorCall) {
        // G-CALL-VECTORCALL / HVA：整型/浮点分计；HVA float|double[2-4] 连占 XMM
        int gprIdx = 0;
        int xmmIdx = 0;
        int zmm16Idx = 0;  // G-CALL-ZMM16
        int kmaskIdx = 1;  // G-CALL-KMASK：形参常用 k1 起（k0 常保留）
        int stackNeed = 0;
        const QRegularExpression hvaRe(
            QStringLiteral("^(float|double)\\[([2-4])\\]$"));
        for (int k = 0; k < wantArgs; ++k) {
          const QString tyL =
              (k < formalTypes.size()) ? formalTypes.at(k).toLower() : QString();
          // G-CALL-KMASK：__mmask* / opmask / mmask
          const bool isKmaskTy =
              tyL.contains(QStringLiteral("mmask")) || tyL.contains(QStringLiteral("opmask")) ||
              tyL.contains(QStringLiteral("mask8")) || tyL.contains(QStringLiteral("mask16")) ||
              tyL.contains(QStringLiteral("mask32")) || tyL.contains(QStringLiteral("mask64"));
          if (isKmaskTy) {
            if (haveTopKmaskArgs && kmaskIdx < 8) {
              argParts << hexU(topKmask[kmaskIdx]);
              ++kmaskIdx;
            } else {
              argParts << QStringLiteral("k?");
            }
            argSlots << 0;
            continue;
          }
          // G-CALL-M512：__m512 → XMM+YMM + ZMM 高 256（共 8 段）
          if ((tyL.contains(QStringLiteral("m512")) || tyL == QStringLiteral("float[16]")) &&
              haveTopXmmArgs && xmmIdx < 6) {
            QStringList parts;
            parts << hexU(topXmmArgs[xmmIdx]) << hexU(topXmmHiArgs[xmmIdx]);
            if (haveTopYmmArgs)
              parts << hexU(topYmmHiLo[xmmIdx]) << hexU(topYmmHiHi[xmmIdx]);
            else
              parts << QStringLiteral("YMM?") << QStringLiteral("YMM?");
            if (haveTopZmmArgs) {
              for (int z = 0; z < 4; ++z) parts << hexU(topZmmExtra[xmmIdx][z]);
            } else {
              parts << QStringLiteral("ZMM?");
            }
            argParts << parts.join(QLatin1Char(' '));
            ++xmmIdx;
            argSlots << 0;
            continue;
          }
          // G-CALL-ZMM16：ZMM0–5 用尽后的 m512 从 ZMM16–21 整颗读
          if ((tyL.contains(QStringLiteral("m512")) || tyL == QStringLiteral("float[16]")) &&
              haveTopZmm16Args && zmm16Idx < 6) {
            QStringList parts;
            for (int w = 0; w < 8; ++w) parts << hexU(topZmm16[zmm16Idx][w]);
            argParts << parts.join(QLatin1Char(' '));
            ++zmm16Idx;
            argSlots << 0;
            continue;
          }
          // G-CALL-YMM：__m256 / float[8] → XMM 低128 + YMM 高128
          if ((tyL.contains(QStringLiteral("m256")) || tyL == QStringLiteral("float[8]")) &&
              haveTopXmmArgs && xmmIdx < 6) {
            QStringList parts;
            parts << hexU(topXmmArgs[xmmIdx]) << hexU(topXmmHiArgs[xmmIdx]);
            if (haveTopYmmArgs)
              parts << hexU(topYmmHiLo[xmmIdx]) << hexU(topYmmHiHi[xmmIdx]);
            else
              parts << QStringLiteral("YMM?");
            argParts << parts.join(QLatin1Char(' '));
            ++xmmIdx;
            argSlots << 0;
            continue;
          }
          const auto hvaM = hvaRe.match(tyL);
          if (hvaM.hasMatch() && haveTopXmmArgs) {
            // G-CALL-HVA
            const bool isF = hvaM.captured(1) == QStringLiteral("float");
            const int cnt = hvaM.captured(2).toInt();
            if (cnt > 0 && xmmIdx + cnt <= 6) {
              QStringList parts;
              for (int h = 0; h < cnt; ++h) {
                if (isF)
                  parts << hexU(topXmmArgs[xmmIdx + h] & 0xffffffffull);
                else
                  parts << hexU(topXmmArgs[xmmIdx + h]);
              }
              argParts << parts.join(QLatin1Char(' '));
              xmmIdx += cnt;
              argSlots << 0;
              continue;
            }
            ++stackNeed;
            continue;
          }
          const bool isFp =
              (tyL == QStringLiteral("float") || tyL == QStringLiteral("double"));
          if (isFp && haveTopXmmArgs && xmmIdx < 6) {
            if (tyL == QStringLiteral("float"))
              argParts << hexU(topXmmArgs[xmmIdx] & 0xffffffffull);
            else
              argParts << hexU(topXmmArgs[xmmIdx]);
            ++xmmIdx;
            argSlots << 0;
          } else if (!isFp && gprIdx < 4) {
            argParts << hexU(topRegArgs[gprIdx]);
            ++gprIdx;
            argSlots << 0;
          } else {
            ++stackNeed;
          }
        }
        if (stackNeed > 0 && sp != 0) {
          QStringList more;
          QVector<quint64> moreSlots;
          // 家用空间仍按 4 槽；多出来的从 shadow 后读
          peekStackWords(sp, /*skipWords=*/4, &more, stackNeed, &moreSlots);
          argParts += more;
          argSlots += moreSlots;
        }
      } else {
        int kmaskIdxNc = 1;  // G-CALL-KMASK：非 vectorcall 顶帧也认 mmask
        for (int k = 0; k < 4 && k < wantArgs; ++k) {
          // G-CALL-FLOAT：形参恰为 float/double 时吃 XMM（按槽位）
          const QString tyL =
              (k < formalTypes.size()) ? formalTypes.at(k).toLower() : QString();
          const bool isKmaskTy =
              tyL.contains(QStringLiteral("mmask")) || tyL.contains(QStringLiteral("opmask")) ||
              tyL.contains(QStringLiteral("mask8")) || tyL.contains(QStringLiteral("mask16")) ||
              tyL.contains(QStringLiteral("mask32")) || tyL.contains(QStringLiteral("mask64"));
          if (isKmaskTy) {
            if (haveTopKmaskArgs && kmaskIdxNc < 8) {
              argParts << hexU(topKmask[kmaskIdxNc]);
              ++kmaskIdxNc;
            } else {
              argParts << QStringLiteral("k?");
            }
          } else if (haveTopXmmArgs && tyL == QStringLiteral("float")) {
            argParts << hexU(topXmmArgs[k] & 0xffffffffull);
          } else if (haveTopXmmArgs && tyL == QStringLiteral("double")) {
            argParts << hexU(topXmmArgs[k]);
          } else {
            argParts << hexU(topRegArgs[k]);
          }
          argSlots << 0;
        }
        if (wantArgs > 4 && sp != 0) {
          QStringList more;
          QVector<quint64> moreSlots;
          peekStackWords(sp, /*skipWords=*/4, &more, wantArgs - 4, &moreSlots);
          argParts += more;
          argSlots += moreSlots;
        }
      }
    } else if (i == 0 && codeBits == 32 && sp != 0) {
      peekStackWords(sp, /*skipWords=*/1, &argParts, wantArgs, &argSlots);  // 跳过返回址
    } else if (sp != 0) {
      peekStackWords(sp, /*skipWords=*/0, &argParts, wantArgs, &argSlots);
    }
    QString argsText = QStringLiteral("参 —");
    if (!argParts.isEmpty()) {
      const bool allDash = std::all_of(argParts.begin(), argParts.end(),
                                       [](const QString& s) { return s == QStringLiteral("—"); });
      if (!allDash) {
        // G-CALL-NAMED/TYPE/STRUCT/ARRAY/VALUDT：|详 内字段 / 数组 / 值传结构
        QStringList shown;
        QStringList shownFull;
        const int n = argParts.size();
        for (int ai = 0; ai < n; ++ai) {
          // G-CALL-VARARG：具名≥4 且多窥到字时，在额外字前插入 …（避免把 RCX 家当当变参）
          if (ai == namedN && namedN >= 4 && n > namedN)
            shownFull << QStringLiteral("...");
          const QString& val = argParts.at(ai);
          const QString nm =
              (ai < formalNames.size()) ? formalNames.at(ai) : QString();
          const QString ty =
              (ai < formalTypes.size()) ? formalTypes.at(ai) : QString();
          QString line;
          if (!nm.isEmpty() && !ty.isEmpty())
            line = QStringLiteral("%1:%2=%3").arg(nm, ty, val);
          else if (!nm.isEmpty())
            line = QStringLiteral("%1=%2").arg(nm, val);
          else if (!ty.isEmpty())
            line = QStringLiteral("%1=%2").arg(ty, val);
          else
            line = val;
          // G-CALL-FLOAT：float/double 旁注十进制（槽位字重解释）
          {
            bool fOk = false;
            const quint64 bits =
                val.startsWith(QStringLiteral("0x")) ? val.mid(2).toULongLong(&fOk, 16) : 0;
            const QString tyL = ty.toLower();
            if (fOk && tyL == QStringLiteral("float")) {
              float f = 0.f;
              const quint32 lo = static_cast<quint32>(bits & 0xffffffffu);
              memcpy(&f, &lo, sizeof(f));
              line += QStringLiteral(" (%1)").arg(QString::number(static_cast<double>(f), 'g', 7));
            } else if (fOk && tyL == QStringLiteral("double")) {
              double d = 0.0;
              memcpy(&d, &bits, sizeof(d));
              line += QStringLiteral(" (%1)").arg(QString::number(d, 'g', 12));
            }
          }
          shown << line;
          shownFull << line;
          if (formalModBase == 0 || ai >= formalTypeIdxs.size() || formalTypeIdxs.at(ai) == 0)
            continue;
          const DWORD tyIdx = formalTypeIdxs.at(ai);
          DWORD ftag = 0;
          SymGetTypeInfo(pi->hProcess, formalModBase, tyIdx, TI_GET_SYMTAG, &ftag);
          bool ok = false;
          const quint64 av =
              val.startsWith(QStringLiteral("0x")) ? val.mid(2).toULongLong(&ok, 16) : 0;
          QStringList fields;
          if (ftag == kSymTagUDT) {
            // G-CALL-VALUDT：值传按栈槽展开
            // G-CALL-REGUDT：无槽且 UDT≤8 字节 → 按寄存器位展开；否则试值当址
            if (ai < argSlots.size() && argSlots.at(ai) != 0) {
              expandPtrFields(formalModBase, tyIdx, argSlots.at(ai), &fields, 1,
                              QStringLiteral("  "));
            } else if (ok) {
              ULONG64 udtLen = 0;
              SymGetTypeInfo(pi->hProcess, formalModBase, tyIdx, TI_GET_LENGTH, &udtLen);
              if (udtLen > 0 && udtLen <= 8) {
                DWORD count = 0;
                if (SymGetTypeInfo(pi->hProcess, formalModBase, tyIdx, TI_GET_CHILDRENCOUNT,
                                   &count) &&
                    count > 0) {
                  if (count > 64) count = 64;
                  const size_t bytes = sizeof(TI_FINDCHILDREN_PARAMS) +
                                       static_cast<size_t>(count) * sizeof(ULONG);
                  std::vector<char> raw(bytes, 0);
                  auto* find = reinterpret_cast<TI_FINDCHILDREN_PARAMS*>(raw.data());
                  find->Count = count;
                  if (SymGetTypeInfo(pi->hProcess, formalModBase, tyIdx, TI_FINDCHILDREN, find)) {
                    int added = 0;
                    for (DWORD ci = 0; ci < find->Count && added < 6; ++ci) {
                      const DWORD child = find->ChildId[ci];
                      DWORD ctag = 0, kind = 0, off = 0;
                      if (!SymGetTypeInfo(pi->hProcess, formalModBase, child, TI_GET_SYMTAG,
                                          &ctag) ||
                          ctag != kSymTagData)
                        continue;
                      if (!SymGetTypeInfo(pi->hProcess, formalModBase, child, TI_GET_DATAKIND,
                                          &kind) ||
                          kind != kDataIsMember)
                        continue;
                      if (!SymGetTypeInfo(pi->hProcess, formalModBase, child, TI_GET_OFFSET,
                                          &off))
                        continue;
                      if (off >= udtLen) continue;
                      QString fn;
                      WCHAR* wname = nullptr;
                      if (SymGetTypeInfo(pi->hProcess, formalModBase, child, TI_GET_SYMNAME,
                                         &wname) &&
                          wname) {
                        fn = sanitizeIdent(QString::fromWCharArray(wname), 20);
                        LocalFree(wname);
                      }
                      if (fn.isEmpty()) fn = QStringLiteral("m%1").arg(added);
                      ULONG64 mlen = 1;
                      DWORD mty = 0;
                      if (SymGetTypeInfo(pi->hProcess, formalModBase, child, TI_GET_TYPE, &mty) &&
                          mty)
                        SymGetTypeInfo(pi->hProcess, formalModBase, mty, TI_GET_LENGTH, &mlen);
                      if (mlen == 0) mlen = 1;
                      if (mlen > 8) mlen = 8;
                      if (off + mlen > udtLen) mlen = udtLen - off;
                      quint64 mask = (mlen >= 8) ? ~0ULL : ((1ULL << (mlen * 8)) - 1ULL);
                      const quint64 fv = (av >> (static_cast<quint64>(off) * 8ULL)) & mask;
                      fields << QStringLiteral("  .%1=0x%2")
                                    .arg(fn, QString::number(fv, 16).toUpper());
                      ++added;
                    }
                  }
                }
              } else if (av != 0) {
                expandPtrFields(formalModBase, tyIdx, av, &fields, 1, QStringLiteral("  "));
              }
            }
          } else if (ok && av != 0 && val != QStringLiteral("0x0")) {
            expandPtrFields(formalModBase, tyIdx, av, &fields, 1, QStringLiteral("  "));
          }
          shownFull += fields;
        }
        // 行尾旁注仍最多 4；全量（含 .字段）跟在「|详」后给「看参」（ASCII，避免 ‖ 豆腐块）
        QStringList head = shown.mid(0, qMin(4, shown.size()));
        argsText = QStringLiteral("参 %1").arg(head.join(QLatin1Char(' ')));
        argsText += QStringLiteral(" |详%1").arg(shownFull.join(QChar(0x1e)));
      }
    }

    frameLines->append(QStringLiteral("#%1  %2  %3!%4  %5  %6  %7")
                           .arg(i, 2, 10, QLatin1Char(' '))
                           .arg(hexU(pc))
                           .arg(modName)
                           .arg(symName)
                           .arg(retText)
                           .arg(spText)
                           .arg(argsText));
    pcs->append(pc);
  }

  SymCleanup(pi->hProcess);
  if (closeWalkTh) CloseHandle(walkTh);
  if (frameLines->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("0 帧 · StackWalk 未走出");
    return false;
  }
  return true;
}

QString DebugBackendClient::buildCallStackSketch() const {
  QStringList frames;
  QVector<quint64> pcs;
  QString err;
  if (!buildCallStackFrames(&frames, &pcs, &err)) {
    return err.isEmpty() ? QStringLiteral("（读不到调用栈）") : err;
  }
  QString out;
  out += QStringLiteral("; 调用栈\n");
  out += QStringLiteral("; 双击帧可跟跳\n\n");
  out += frames.join(QLatin1Char('\n'));
  out += QLatin1Char('\n');
  return out;
}

namespace {
QString formatFlagsBitsLineLocal(quint64 flags) {
  auto bit = [&](int n) -> int { return (flags >> n) & 1ULL; };
  return QStringLiteral("  CF=%1 PF=%2 AF=%3 ZF=%4 SF=%5 TF=%6 IF=%7 DF=%8 OF=%9")
      .arg(bit(0))
      .arg(bit(2))
      .arg(bit(4))
      .arg(bit(6))
      .arg(bit(7))
      .arg(bit(8))
      .arg(bit(9))
      .arg(bit(10))
      .arg(bit(11));
}

QString formatRegsFromContext(const CONTEXT& ctx, HANDLE th) {
  // 与 buildRegs 一致：大写十六进制；逐行拼，避免 %10+ 吃掉 %1
#ifdef _WIN64
  QStringList lines;
  lines << QStringLiteral("RIP %1").arg(fmtHex(ctx.Rip, 16));
  lines << QStringLiteral("RSP %1").arg(fmtHex(ctx.Rsp, 16));
  lines << QStringLiteral("RAX %1").arg(fmtHex(ctx.Rax, 16));
  lines << QStringLiteral("RBX %1").arg(fmtHex(ctx.Rbx, 16));
  lines << QStringLiteral("RCX %1").arg(fmtHex(ctx.Rcx, 16));
  lines << QStringLiteral("RDX %1").arg(fmtHex(ctx.Rdx, 16));
  lines << QStringLiteral("RSI %1").arg(fmtHex(ctx.Rsi, 16));
  lines << QStringLiteral("RDI %1").arg(fmtHex(ctx.Rdi, 16));
  lines << QStringLiteral("RBP %1").arg(fmtHex(ctx.Rbp, 16));
  lines << QStringLiteral("R8 %1").arg(fmtHex(ctx.R8, 16));
  lines << QStringLiteral("R9 %1").arg(fmtHex(ctx.R9, 16));
  lines << QStringLiteral("R10 %1").arg(fmtHex(ctx.R10, 16));
  lines << QStringLiteral("R11 %1").arg(fmtHex(ctx.R11, 16));
  lines << QStringLiteral("R12 %1").arg(fmtHex(ctx.R12, 16));
  lines << QStringLiteral("R13 %1").arg(fmtHex(ctx.R13, 16));
  lines << QStringLiteral("R14 %1").arg(fmtHex(ctx.R14, 16));
  lines << QStringLiteral("R15 %1").arg(fmtHex(ctx.R15, 16));
  lines << QStringLiteral("RFLAGS %1").arg(fmtHex(ctx.EFlags, 16));
  lines << formatFlagsBitsLineLocal(ctx.EFlags);
  lines << formatSegLine(th, QStringLiteral("CS"), ctx.SegCs);
  lines << formatSegLine(th, QStringLiteral("DS"), ctx.SegDs);
  lines << formatSegLine(th, QStringLiteral("ES"), ctx.SegEs);
  lines << formatSegLine(th, QStringLiteral("FS"), ctx.SegFs);
  lines << formatSegLine(th, QStringLiteral("GS"), ctx.SegGs);
  lines << formatSegLine(th, QStringLiteral("SS"), ctx.SegSs);
  lines << QStringLiteral("（当前视图线程的寄存器）");
  return lines.join(QLatin1Char('\n'));
#else
  QStringList lines;
  lines << QStringLiteral("EIP %1").arg(fmtHex(ctx.Eip, 8));
  lines << QStringLiteral("ESP %1").arg(fmtHex(ctx.Esp, 8));
  lines << QStringLiteral("EAX %1").arg(fmtHex(ctx.Eax, 8));
  lines << QStringLiteral("EBX %1").arg(fmtHex(ctx.Ebx, 8));
  lines << QStringLiteral("ECX %1").arg(fmtHex(ctx.Ecx, 8));
  lines << QStringLiteral("EDX %1").arg(fmtHex(ctx.Edx, 8));
  lines << QStringLiteral("ESI %1").arg(fmtHex(ctx.Esi, 8));
  lines << QStringLiteral("EDI %1").arg(fmtHex(ctx.Edi, 8));
  lines << QStringLiteral("EBP %1").arg(fmtHex(ctx.Ebp, 8));
  lines << QStringLiteral("EFLAGS %1").arg(fmtHex(ctx.EFlags, 8));
  lines << formatFlagsBitsLineLocal(ctx.EFlags);
  lines << formatSegLine(th, QStringLiteral("CS"), ctx.SegCs);
  lines << formatSegLine(th, QStringLiteral("DS"), ctx.SegDs);
  lines << formatSegLine(th, QStringLiteral("ES"), ctx.SegEs);
  lines << formatSegLine(th, QStringLiteral("FS"), ctx.SegFs);
  lines << formatSegLine(th, QStringLiteral("GS"), ctx.SegGs);
  lines << formatSegLine(th, QStringLiteral("SS"), ctx.SegSs);
  lines << QStringLiteral("（当前视图线程的寄存器）");
  return lines.join(QLatin1Char('\n'));
#endif
}

bool openThreadContext(quint32 tid, HANDLE* outThread, CONTEXT* outCtx, QString* errorOut) {
  if (!outThread || !outCtx) return false;
  HANDLE th = OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME,
                         FALSE, tid);
  if (!th) {
    if (errorOut)
      *errorOut = QStringLiteral("OpenThread 失败 tid=%1 err=%2").arg(tid).arg(GetLastError());
    return false;
  }
  outCtx->ContextFlags = CONTEXT_FULL;
  if (!GetThreadContext(th, outCtx)) {
    // 未挂起时偶发失败：试一次 Suspend
    const DWORD prev = SuspendThread(th);
    const bool ok = GetThreadContext(th, outCtx);
    if (prev != static_cast<DWORD>(-1)) ResumeThread(th);
    if (!ok) {
      if (errorOut)
        *errorOut =
            QStringLiteral("GetThreadContext 失败 tid=%1 err=%2").arg(tid).arg(GetLastError());
      CloseHandle(th);
      return false;
    }
  }
  *outThread = th;
  return true;
}
}  // namespace

bool DebugBackendClient::viewDisasmAt(quint64 addr, QStringList* disasmOut, QString* regsOut,
                                     QString* errorOut) {
  auto fail = [&](const QString& m) {
    if (errorOut) *errorOut = m;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (addr == 0) return fail(QStringLiteral("地址为 0"));
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return fail(QStringLiteral("无进程句柄"));
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(pi->hProcess));
  QStringList lines = buildDisasm(hp, addr);
  lines.prepend(QStringLiteral("; 视图跳转 @ 0x%1（未改正在执行的那一行）").arg(fmtHex(addr)));
  if (disasmOut) *disasmOut = lines;
  if (regsOut) *regsOut = currentRegsText();
  if (errorOut) errorOut->clear();
  return true;
}

QString DebugBackendClient::currentRegsText() const {
  if (!debugging_.load()) return {};
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return QStringLiteral("寄存器：无线程句柄");
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const auto ht = static_cast<quintptr>(reinterpret_cast<uintptr_t>(th));
      const QString text = buildRegs(ht);
      CloseHandle(th);
      return text;
    }
  }
  return buildRegs(static_cast<quintptr>(reinterpret_cast<uintptr_t>(pi->hThread)));
}

quint64 DebugBackendClient::currentCip() const {
  if (!debugging_.load()) return 0;
#if defined(_WIN64)
  WOW64_CONTEXT wow{};
  if (readStopWow64(viewThreadId_.load(), &wow)) return wow.Eip;
  if (stopCodeBits() != 64) return 0;
#endif
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 cip = ctx.Rip;
#else
      const quint64 cip = ctx.Eip;
#endif
      CloseHandle(th);
      return cip;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_CIP));
}

quint64 DebugBackendClient::currentCsp() const {
  if (!debugging_.load()) return 0;
#if defined(_WIN64)
  WOW64_CONTEXT wow{};
  if (readStopWow64(viewThreadId_.load(), &wow)) return wow.Esp;
  if (stopCodeBits() != 64) return 0;
#endif
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 csp = ctx.Rsp;
#else
      const quint64 csp = ctx.Esp;
#endif
      CloseHandle(th);
      return csp;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_CSP));
}

quint64 DebugBackendClient::currentRax() const {
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), 0, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 rax = ctx.Rax;
#else
      const quint64 rax = ctx.Eax;
#endif
      CloseHandle(th);
      return rax;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_RAX));
}

quint64 DebugBackendClient::currentRbx() const {
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), 1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 rbx = ctx.Rbx;
#else
      const quint64 rbx = ctx.Ebx;
#endif
      CloseHandle(th);
      return rbx;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_RBX));
}

quint64 DebugBackendClient::currentRcx() const {
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), 2, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 rcx = ctx.Rcx;
#else
      const quint64 rcx = ctx.Ecx;
#endif
      CloseHandle(th);
      return rcx;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_RCX));
}

quint64 DebugBackendClient::currentRdx() const {
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), 3, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 rdx = ctx.Rdx;
#else
      const quint64 rdx = ctx.Edx;
#endif
      CloseHandle(th);
      return rdx;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_RDX));
}

quint64 DebugBackendClient::currentRsi() const {
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), 4, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 rsi = ctx.Rsi;
#else
      const quint64 rsi = ctx.Esi;
#endif
      CloseHandle(th);
      return rsi;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_RSI));
}

quint64 DebugBackendClient::currentRdi() const {
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), 5, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 rdi = ctx.Rdi;
#else
      const quint64 rdi = ctx.Edi;
#endif
      CloseHandle(th);
      return rdi;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_RDI));
}

quint64 DebugBackendClient::currentRbp() const {
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), 6, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
#ifdef _WIN64
      const quint64 rbp = ctx.Rbp;
#else
      const quint64 rbp = ctx.Ebp;
#endif
      CloseHandle(th);
      return rbp;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_RBP));
}

quint64 DebugBackendClient::currentR8() const {
#ifndef _WIN64
  Q_UNUSED(this);
  return 0;
#else
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), -1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const quint64 r8 = ctx.R8;
      CloseHandle(th);
      return r8;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_R8));
#endif
}

quint64 DebugBackendClient::currentR9() const {
#ifndef _WIN64
  Q_UNUSED(this);
  return 0;
#else
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), -1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const quint64 r9 = ctx.R9;
      CloseHandle(th);
      return r9;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_R9));
#endif
}

quint64 DebugBackendClient::currentR10() const {
#ifndef _WIN64
  Q_UNUSED(this);
  return 0;
#else
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), -1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const quint64 r10 = ctx.R10;
      CloseHandle(th);
      return r10;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_R10));
#endif
}

quint64 DebugBackendClient::currentR11() const {
#ifndef _WIN64
  Q_UNUSED(this);
  return 0;
#else
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), -1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const quint64 r11 = ctx.R11;
      CloseHandle(th);
      return r11;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_R11));
#endif
}

quint64 DebugBackendClient::currentR12() const {
#ifndef _WIN64
  Q_UNUSED(this);
  return 0;
#else
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), -1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const quint64 r12 = ctx.R12;
      CloseHandle(th);
      return r12;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_R12));
#endif
}

quint64 DebugBackendClient::currentR13() const {
#ifndef _WIN64
  Q_UNUSED(this);
  return 0;
#else
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), -1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const quint64 r13 = ctx.R13;
      CloseHandle(th);
      return r13;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_R13));
#endif
}

quint64 DebugBackendClient::currentR14() const {
#ifndef _WIN64
  Q_UNUSED(this);
  return 0;
#else
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), -1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const quint64 r14 = ctx.R14;
      CloseHandle(th);
      return r14;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_R14));
#endif
}

quint64 DebugBackendClient::currentR15() const {
#ifndef _WIN64
  Q_UNUSED(this);
  return 0;
#else
  if (!debugging_.load()) return 0;
  quint64 wowv = 0;
  if (takeWowGpr(viewThreadId_.load(), -1, &wowv)) return wowv;
  const quint32 viewTid = viewThreadId_.load();
  if (viewTid != 0) {
    HANDLE th = nullptr;
    CONTEXT ctx{};
    QString err;
    if (openThreadContext(viewTid, &th, &ctx, &err)) {
      const quint64 r15 = ctx.R15;
      CloseHandle(th);
      return r15;
    }
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hThread) return 0;
  return static_cast<quint64>(GetContextDataEx(pi->hThread, UE_R15));
#endif
}

bool DebugBackendClient::selectViewThread(quint32 tid, QStringList* disasmOut, QString* regsOut,
                                          QString* errorOut) {
  if (!debugging_.load()) {
    if (errorOut) *errorOut = QStringLiteral("未在调试");
    return false;
  }
  if (tid == 0) {
    if (errorOut) *errorOut = QStringLiteral("无效 TID");
    return false;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    if (errorOut) *errorOut = QStringLiteral("无进程句柄");
    return false;
  }

  HANDLE th = nullptr;
  CONTEXT ctx{};
  QString err;
  if (!openThreadContext(tid, &th, &ctx, &err)) {
    if (errorOut) *errorOut = err;
    return false;
  }
  const int bits = stopCodeBits();
  if (bits == 0) {
    CloseHandle(th);
    if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
    return false;
  }
#if defined(_WIN64)
  WOW64_CONTEXT wow{};
  if (bits == 32) {
    if (!readWow64Full(th, &wow)) {
      CloseHandle(th);
      if (errorOut) *errorOut = QStringLiteral("看不出是 32 位还是 64 位");
      return false;
    }
  }
  const quint64 cip = bits == 32 ? wow.Eip : ctx.Rip;
#else
  const quint64 cip = ctx.Eip;
#endif
  viewThreadId_.store(tid);
  if (disasmOut) {
    *disasmOut = buildDisasm(static_cast<quintptr>(reinterpret_cast<uintptr_t>(pi->hProcess)), cip);
    if (!disasmOut->isEmpty()) {
      disasmOut->prepend(
          QStringLiteral("; 视图线程 TID=%1 CIP=0x%2").arg(tid).arg(fmtHex(cip)));
    }
  }
  if (regsOut) {
    // 与闸停路径一致：走 buildRegs / Wow64，保证大写
#if defined(_WIN64)
    *regsOut = bits == 32
                   ? formatWow64Regs(wow, th)
                   : buildRegs(static_cast<quintptr>(reinterpret_cast<uintptr_t>(th)));
#else
    *regsOut = buildRegs(static_cast<quintptr>(reinterpret_cast<uintptr_t>(th)));
#endif
  }
  CloseHandle(th);
  return true;
}

namespace {
QString protectLabel(DWORD prot) {
  const DWORD p = prot & 0xFF;
  switch (p) {
    case PAGE_NOACCESS:
      return QStringLiteral("---");
    case PAGE_READONLY:
      return QStringLiteral("R--");
    case PAGE_READWRITE:
      return QStringLiteral("RW-");
    case PAGE_WRITECOPY:
      return QStringLiteral("RWC");
    case PAGE_EXECUTE:
      return QStringLiteral("--X");
    case PAGE_EXECUTE_READ:
      return QStringLiteral("R-X");
    case PAGE_EXECUTE_READWRITE:
      return QStringLiteral("RWX");
    case PAGE_EXECUTE_WRITECOPY:
      return QStringLiteral("RWX(C)");
    default:
      return QStringLiteral("0x%1").arg(p, 0, 16);
  }
}

QString stateLabel(DWORD state) {
  if (state == MEM_COMMIT) return QStringLiteral("COMMIT");
  if (state == MEM_RESERVE) return QStringLiteral("RESERVE");
  if (state == MEM_FREE) return QStringLiteral("FREE");
  return QStringLiteral("0x%1").arg(state, 0, 16);
}

QString typeLabel(DWORD type) {
  if (type == MEM_IMAGE) return QStringLiteral("IMG");
  if (type == MEM_MAPPED) return QStringLiteral("MAP");
  if (type == MEM_PRIVATE) return QStringLiteral("PRV");
  if (type == 0) return QStringLiteral("-");
  return QStringLiteral("0x%1").arg(type, 0, 16);
}

struct SecSpan {
  quint64 start = 0;
  quint64 end = 0;
  QString name;
};

bool rpmExact(HANDLE h, quint64 addr, void* buf, SIZE_T n) {
  SIZE_T got = 0;
  return ReadProcessMemory(h, reinterpret_cast<LPCVOID>(addr), buf, n, &got) && got == n;
}

void appendModuleSections(HANDLE h, quint64 base, QVector<SecSpan>* out) {
  if (!h || !out || base == 0) return;
  IMAGE_DOS_HEADER dos{};
  if (!rpmExact(h, base, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE) return;
  IMAGE_NT_HEADERS64 nt64{};
  if (!rpmExact(h, base + dos.e_lfanew, &nt64, sizeof(nt64)) ||
      nt64.Signature != IMAGE_NT_SIGNATURE)
    return;
  WORD nSec = 0;
  quint64 secOff = 0;
  if (nt64.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
    nSec = nt64.FileHeader.NumberOfSections;
    secOff = base + dos.e_lfanew + offsetof(IMAGE_NT_HEADERS64, OptionalHeader) +
             nt64.FileHeader.SizeOfOptionalHeader;
  } else if (nt64.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
    IMAGE_NT_HEADERS32 nt32{};
    if (!rpmExact(h, base + dos.e_lfanew, &nt32, sizeof(nt32))) return;
    nSec = nt32.FileHeader.NumberOfSections;
    secOff = base + dos.e_lfanew + offsetof(IMAGE_NT_HEADERS32, OptionalHeader) +
             nt32.FileHeader.SizeOfOptionalHeader;
  } else {
    return;
  }
  for (WORD i = 0; i < nSec && i < 96; ++i) {
    IMAGE_SECTION_HEADER sh{};
    if (!rpmExact(h, secOff + i * sizeof(sh), &sh, sizeof(sh))) break;
    char name[9] = {};
    memcpy(name, sh.Name, 8);
    const quint64 va = base + sh.VirtualAddress;
    quint64 vsz = sh.Misc.VirtualSize;
    if (vsz == 0) vsz = sh.SizeOfRawData;
    if (vsz == 0) continue;
    out->push_back(SecSpan{va, va + vsz, QString::fromLatin1(name).trimmed()});
  }
}

QVector<SecSpan> collectSectionSpans(HANDLE h) {
  QVector<SecSpan> spans;
  if (!h) return spans;
  HMODULE mods[512] = {};
  DWORD needed = 0;
  if (!EnumProcessModules(h, mods, sizeof(mods), &needed)) return spans;
  const int n = static_cast<int>(needed / sizeof(HMODULE));
  for (int i = 0; i < n && i < 512; ++i) {
    appendModuleSections(h, reinterpret_cast<quintptr>(mods[i]), &spans);
  }
  return spans;
}

QString sectionNameAt(const QVector<SecSpan>& spans, quint64 addr) {
  for (const SecSpan& s : spans) {
    if (addr >= s.start && addr < s.end && !s.name.isEmpty()) return s.name;
  }
  return QStringLiteral("—");
}

}  // namespace

QStringList DebugBackendClient::buildMemoryMapRows() const {
  QStringList rows;
  if (!debugging_.load()) {
    rows << QStringLiteral("（未在调试）");
    return rows;
  }
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) {
    rows << QStringLiteral("（无进程句柄）");
    return rows;
  }

  const QVector<SecSpan> spans = collectSectionSpans(pi->hProcess);
  rows << QStringLiteral("基址              大小        状态     类型  保护   节名");
  MEMORY_BASIC_INFORMATION mbi{};
  quint64 addr = 0;
  int count = 0;
  constexpr int kMaxRegions = 4096;
  while (count < kMaxRegions) {
    SIZE_T got = VirtualQueryEx(pi->hProcess, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi));
    if (got == 0) break;
    if (mbi.State != MEM_FREE) {
      const quint64 base = reinterpret_cast<quintptr>(mbi.BaseAddress);
      rows << QStringLiteral("0x%1  0x%2  %3  %4  %5  %6")
                  .arg(base, 16, 16, QLatin1Char('0'))
                  .arg(static_cast<quint64>(mbi.RegionSize), 8, 16, QLatin1Char('0'))
                  .arg(stateLabel(mbi.State), -8)
                  .arg(typeLabel(mbi.Type), -4)
                  .arg(protectLabel(mbi.Protect), -6)
                  .arg(sectionNameAt(spans, base));
      ++count;
    }
    const quint64 next =
        static_cast<quint64>(reinterpret_cast<quintptr>(mbi.BaseAddress)) + mbi.RegionSize;
    if (next <= addr) break;  // overflow / stuck
    addr = next;
  }
  if (count == 0) rows << QStringLiteral("（0 区划 / VirtualQueryEx 无结果）");
  rows.prepend(QStringLiteral("（%1 个区划）").arg(count));
  return rows;
}

namespace {
void appendAsciiRunNotes(QString* out, const unsigned char* data, size_t n, quint64 base,
                         int maxRuns) {
  if (!out || !data || n == 0 || maxRuns <= 0) return;
  int runs = 0;
  size_t i = 0;
  while (i < n && runs < maxRuns) {
    while (i < n && !(data[i] >= 32 && data[i] < 127)) ++i;
    if (i >= n) break;
    const size_t start = i;
    while (i < n && data[i] >= 32 && data[i] < 127) ++i;
    const size_t len = i - start;
    if (len < 4) continue;
    QString s;
    s.reserve(static_cast<int>(len));
    for (size_t k = start; k < start + len; ++k) s += QChar(static_cast<char>(data[k]));
    s.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    s.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    *out += QStringLiteral("; ascii @+0x%1: \"%2\"\n").arg(start, 0, 16).arg(s);
    Q_UNUSED(base);
    ++runs;
  }
}

void appendUtf16RunNotes(QString* out, const unsigned char* data, size_t n, quint64 base,
                         int maxRuns) {
  if (!out || !data || n < 8 || maxRuns <= 0) return;
  int runs = 0;
  size_t i = 0;
  auto isPrintU16 = [](quint16 c) -> bool {
    return c >= 32 && c < 127;  // 薄刀：BMP 可打印 ASCII 区
  };
  while (i + 1 < n && runs < maxRuns) {
    while (i + 1 < n) {
      quint16 c = 0;
      memcpy(&c, data + i, 2);
      if (isPrintU16(c)) break;
      i += 2;
    }
    if (i + 1 >= n) break;
    const size_t start = i;
    QString s;
    while (i + 1 < n) {
      quint16 c = 0;
      memcpy(&c, data + i, 2);
      if (!isPrintU16(c)) break;
      s += QChar(c);
      i += 2;
    }
    if (s.size() < 4) continue;
    s.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    s.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    *out += QStringLiteral("; u16 @+0x%1: \"%2\"\n").arg(start, 0, 16).arg(s);
    Q_UNUSED(base);
    ++runs;
  }
}
}  // namespace

int DebugBackendClient::pointerBytes() const {
  if (!debugging_.load()) return 8;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return 8;
  BOOL wow = FALSE;
  if (IsWow64Process(pi->hProcess, &wow) && wow) return 4;
  return 8;
}

QString DebugBackendClient::buildMemoryDump(quint64 addr, quint32 byteCount,
                                            bool withAsciiRuns, bool withUtf16Runs) const {
  if (!debugging_.load()) return QStringLiteral("（未在调试）");
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return QStringLiteral("（无进程句柄）");

  quint64 base = addr;
  if (base == 0) {
    base = currentCip();
    if (base == 0) return QStringLiteral("Dump：地址为空且 CIP=0");
  }
  if (byteCount == 0) byteCount = 256;
  if (byteCount > 4096) byteCount = 4096;

  std::vector<unsigned char> buf(byteCount, 0);
  SIZE_T got = 0;
  const bool ok = MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(base), buf.data(),
                                 byteCount, &got);
  QString out;
  out += QStringLiteral("; Dump（hex + dword/float）\n");
  out += QStringLiteral("; 址=0x%1  请求=%2  读到=%3  %4\n\n")
             .arg(base, 0, 16)
             .arg(byteCount)
             .arg(static_cast<qulonglong>(got))
             .arg(ok ? QStringLiteral("OK") : QStringLiteral("MemoryReadSafe 部分/失败"));
  if (got == 0) {
    out += QStringLiteral("（0 字节 · 不可读或页无效）\n");
    return out;
  }

  const size_t n = static_cast<size_t>(got);
  for (size_t off = 0; off < n; off += 16) {
    out += QStringLiteral("%1  ").arg(base + off, 16, 16, QLatin1Char('0'));
    QString ascii;
    for (size_t i = 0; i < 16; ++i) {
      if (off + i < n) {
        const unsigned char b = buf[off + i];
        out += QStringLiteral("%1 ").arg(b, 2, 16, QLatin1Char('0'));
        ascii += (b >= 32 && b < 127) ? QChar(static_cast<char>(b)) : QLatin1Char('.');
      } else {
        out += QStringLiteral("   ");
        ascii += QLatin1Char(' ');
      }
    }
    out += QStringLiteral(" |") + ascii + QStringLiteral("|\n");
    // D89 ★B：同窗叠 dword / float（小端；不足 4 字节跳过该项）
    QString ddLine = QStringLiteral("           dd ");
    QString fLine = QStringLiteral("           f32 ");
    bool anyDd = false;
    bool anyF = false;
    for (size_t i = 0; i + 4 <= 16 && off + i + 4 <= n; i += 4) {
      std::uint32_t u = 0;
      std::memcpy(&u, buf.data() + off + i, 4);
      float f = 0.f;
      std::memcpy(&f, &u, 4);
      if (anyDd) ddLine += QLatin1Char(' ');
      ddLine += QStringLiteral("0x%1").arg(u, 8, 16, QLatin1Char('0'));
      anyDd = true;
      if (anyF) fLine += QLatin1Char(' ');
      if (std::isfinite(f)) {
        fLine += QString::number(static_cast<double>(f), 'g', 7);
      } else {
        fLine += QStringLiteral("nan");
      }
      anyF = true;
    }
    if (anyDd) out += ddLine + QLatin1Char('\n');
    if (anyF) out += fLine + QLatin1Char('\n');
  }
  if (withAsciiRuns) {
    out += QStringLiteral("\n; --- ASCII 串旁注（≥4 可打印 · 上限 24）---\n");
    const int before = out.size();
    appendAsciiRunNotes(&out, buf.data(), n, base, 24);
    if (out.size() == before)
      out += QStringLiteral("; （无 ≥4 可打印串）\n");
  }
  if (withUtf16Runs) {
    out += QStringLiteral("\n; --- UTF-16LE 串旁注（≥4 可打印 · 上限 24）---\n");
    const int before = out.size();
    appendUtf16RunNotes(&out, buf.data(), n, base, 24);
    if (out.size() == before)
      out += QStringLiteral("; （无 ≥4 UTF-16 可打印串）\n");
  }
  return out;
}

int DebugBackendClient::clearHitCountsForAddresses(const QVector<quint64>& addrs) {
  if (addrs.isEmpty()) return 0;
  std::lock_guard<std::mutex> lock(userBpMu_);
  int n = 0;
  auto match = [&](quint64 a) {
    for (quint64 x : addrs) {
      if (x == a) return true;
    }
    return false;
  };
  for (UserBp& bp : userBps_) {
    if (match(bp.addr) && bp.hitCount != 0) {
      bp.hitCount = 0;
      ++n;
    }
  }
  for (UserHwBp& bp : userHwBps_) {
    if (match(bp.addr) && bp.hitCount != 0) {
      bp.hitCount = 0;
      ++n;
    }
  }
  for (UserMemBp& bp : userMemBps_) {
    bool hit = false;
    for (quint64 x : addrs) {
      if (x == bp.base || (x >= bp.base && x < bp.base + bp.size)) {
        hit = true;
        break;
      }
    }
    if (hit && bp.hitCount != 0) {
      bp.hitCount = 0;
      ++n;
    }
  }
  if (n > 0) {
    QMetaObject::invokeMethod(
        this, [this]() { emitBreakpointsChanged(); }, Qt::QueuedConnection);
  }
  return n;
}

bool DebugBackendClient::readMemoryBytes(quint64 addr, int nbytes, QByteArray* out,
                                         QString* errorOut) const {
  auto fail = [&](const QString& msg) {
    if (errorOut) *errorOut = msg;
    return false;
  };
  if (!out) return fail(QStringLiteral("内部：输出空"));
  out->clear();
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (addr == 0) return fail(QStringLiteral("地址为空"));
  if (nbytes <= 0) return fail(QStringLiteral("字节数无效"));
  if (nbytes > 4096) return fail(QStringLiteral("一次最多读 4096 字节"));
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return fail(QStringLiteral("无进程句柄"));
  QByteArray buf(nbytes, Qt::Uninitialized);
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), buf.data(),
                      static_cast<SIZE_T>(nbytes), &got) ||
      got == 0) {
    return fail(QStringLiteral("MemoryReadSafe 失败 @ 0x%1").arg(addr, 0, 16));
  }
  buf.resize(static_cast<int>(got));
  *out = buf;
  if (errorOut) errorOut->clear();
  return true;
}

bool DebugBackendClient::readMemoryFill(quint64 addr, int nbytes, QByteArray* out,
                                        QString* errorOut) const {
  auto fail = [&](const QString& msg) {
    if (errorOut) *errorOut = msg;
    return false;
  };
  if (!out) return fail(QStringLiteral("内部：输出空"));
  out->clear();
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (addr == 0) return fail(QStringLiteral("地址为空"));
  if (nbytes <= 0) return fail(QStringLiteral("字节数无效"));
  if (nbytes > 16 * 1024 * 1024) return fail(QStringLiteral("一次最多填 16MiB"));
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return fail(QStringLiteral("无进程句柄"));

  QByteArray buf(nbytes, '\0');
  int gotAny = 0;
  quint64 cur = addr;
  int left = nbytes;
  int off = 0;
  while (left > 0) {
    const quint64 pageEnd = (cur + 0x1000) & ~quint64{0xFFF};
    const int chunk = static_cast<int>(
        qMin(static_cast<quint64>(left), pageEnd > cur ? pageEnd - cur : quint64{0x1000}));
    SIZE_T got = 0;
    if (MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(cur), buf.data() + off,
                       static_cast<SIZE_T>(chunk), &got) &&
        got > 0) {
      gotAny += static_cast<int>(got);
    }
    off += chunk;
    cur += static_cast<quint64>(chunk);
    left -= chunk;
  }
  *out = buf;
  if (errorOut) errorOut->clear();
  return gotAny > 0;
}

int DebugBackendClient::enumerateReadonlyRanges(QVector<QPair<quint64, quint64>>* out) const {
  if (!out) return 0;
  out->clear();
  if (!debugging_.load()) return 0;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return 0;

  quint64 cursor = 0;
  for (;;) {
    MEMORY_BASIC_INFORMATION mbi{};
    const SIZE_T q =
        VirtualQueryEx(pi->hProcess, reinterpret_cast<LPCVOID>(cursor), &mbi, sizeof(mbi));
    if (q != sizeof(mbi) || mbi.RegionSize == 0) break;
    const quint64 base = reinterpret_cast<quint64>(mbi.BaseAddress);
    const quint64 last = base + static_cast<quint64>(mbi.RegionSize) - 1;
    if (mbi.State == MEM_COMMIT && !(mbi.Protect & PAGE_GUARD)) {
      const DWORD protect = mbi.Protect & 0xFF;
      const bool readOnly = protect == PAGE_READONLY || protect == PAGE_EXECUTE_READ ||
                            protect == PAGE_EXECUTE;
      if (readOnly) out->append(qMakePair(base, last));
    }
    const quint64 next = base + static_cast<quint64>(mbi.RegionSize);
    if (next <= cursor) break;
    cursor = next;
    if (cursor == 0) break;
  }
  return out->size();
}

QString DebugBackendClient::cIdentifierAt(quint64 addr) const {
  if (addr == 0) return {};
  {
    std::lock_guard<std::mutex> lock(sessionAnnoMu_);
    const auto it = sessionLabels_.constFind(addr);
    if (it != sessionLabels_.constEnd() && !it.value().isEmpty()) {
      // 会话标签也过短则带址，避免 Ghidra 抬头变成单独的 L / N
      if (it.value().size() >= 3) return it.value();
      return QStringLiteral("%1_%2").arg(it.value()).arg(addr, 0, 16);
    }
  }
  QString sym = symbolNameFromAddress(addr);
  if (sym.isEmpty()) {
    // 无 PDB 时用模块茎 + 址，总比 void L(void) 可读
    QString mod = moduleShortLabel(addr);
    if (mod.endsWith(QLatin1String(".dll"), Qt::CaseInsensitive) ||
        mod.endsWith(QLatin1String(".exe"), Qt::CaseInsensitive))
      mod.chop(4);
    QString stem;
    for (QChar c : mod) {
      if (c.isLetterOrNumber() || c == QLatin1Char('_'))
        stem += c;
      else if (!stem.isEmpty() && !stem.endsWith(QLatin1Char('_')))
        stem += QLatin1Char('_');
    }
    if (stem.isEmpty() || stem == QLatin1Char('?'))
      return QStringLiteral("sub_%1").arg(addr, 0, 16);
    return QStringLiteral("%1_%2").arg(stem).arg(addr, 0, 16);
  }
  const int plus = sym.indexOf(QLatin1Char('+'));
  if (plus > 0) sym = sym.left(plus);
  const int bang = sym.lastIndexOf(QLatin1Char('!'));
  if (bang >= 0 && bang + 1 < sym.size()) sym = sym.mid(bang + 1);

  // MSVC 修饰名 → 可读短名
  if (sym.startsWith(QLatin1Char('?'))) {
    char und[512] = {};
    if (UnDecorateSymbolName(sym.toLocal8Bit().constData(), und, sizeof(und),
                             UNDNAME_NAME_ONLY) != 0 &&
        und[0]) {
      sym = QString::fromLocal8Bit(und);
    }
  }

  QString clean;
  for (QChar c : sym) {
    if (c.isLetterOrNumber() || c == QLatin1Char('_'))
      clean += c;
    else if (!clean.isEmpty() && !clean.endsWith(QLatin1Char('_')))
      clean += QLatin1Char('_');
  }
  while (clean.endsWith(QLatin1Char('_'))) clean.chop(1);
  if (!clean.isEmpty() && clean[0].isDigit()) clean.prepend(QLatin1Char('_'));

  // 实战：SymFromAddr 偶发单字母（L/N），Ghidra 抬头会废；短名强制带模块或址
  if (clean.size() < 3) {
    QString mod = moduleShortLabel(addr);
    if (mod.endsWith(QLatin1String(".dll"), Qt::CaseInsensitive) ||
        mod.endsWith(QLatin1String(".exe"), Qt::CaseInsensitive))
      mod.chop(4);
    QString stem;
    for (QChar c : mod) {
      if (c.isLetterOrNumber() || c == QLatin1Char('_'))
        stem += c;
      else if (!stem.isEmpty() && !stem.endsWith(QLatin1Char('_')))
        stem += QLatin1Char('_');
    }
    if (!stem.isEmpty() && stem != QLatin1Char('?')) {
      if (clean.isEmpty()) return QStringLiteral("%1_%2").arg(stem).arg(addr, 0, 16);
      return QStringLiteral("%1_%2_%3").arg(stem, clean).arg(addr, 0, 16);
    }
    if (clean.isEmpty()) return QStringLiteral("sub_%1").arg(addr, 0, 16);
    return QStringLiteral("%1_%2").arg(clean).arg(addr, 0, 16);
  }
  return clean;
}

bool DebugBackendClient::writeMemoryBytes(quint64 addr, const QByteArray& data, QString* errorOut) {
  auto fail = [&](const QString& msg) {
    if (errorOut) *errorOut = msg;
    return false;
  };
  if (!debugging_.load()) return fail(QStringLiteral("未在调试"));
  if (addr == 0) return fail(QStringLiteral("地址为空"));
  if (data.isEmpty()) return fail(QStringLiteral("字节为空"));
  if (data.size() > 4096) return fail(QStringLiteral("一次最多写 4096 字节"));

  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return fail(QStringLiteral("无进程句柄"));

  SIZE_T written = 0;
  const bool ok = MemoryWriteSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), data.constData(),
                                  static_cast<SIZE_T>(data.size()), &written);
  if (!ok || written != static_cast<SIZE_T>(data.size())) {
    const DWORD gle = GetLastError();
    if (gle == ERROR_ACCESS_DENIED || gle == ERROR_NOACCESS)
      return fail(QStringLiteral("写入失败：页不可写/权限不足（err=%1）").arg(gle));
    return fail(QStringLiteral("MemoryWriteSafe 失败（写到 %1/%2 · err=%3）")
                    .arg(static_cast<qulonglong>(written))
                    .arg(data.size())
                    .arg(gle));
  }
  emit log(QStringLiteral("Dump：已写 %1 字节 → 0x%2").arg(data.size()).arg(addr, 0, 16));
  return true;
}

static QString hexBytesSpaced(const QByteArray& data) {
  QStringList parts;
  parts.reserve(data.size());
  for (unsigned char c : data) parts.append(QStringLiteral("%1").arg(c, 2, 16, QLatin1Char('0')));
  return parts.join(QLatin1Char(' '));
}

bool DebugBackendClient::writePatchedBytes(quint64 addr, const QByteArray& data, const QString& note,
                                           QString* errorOut) {
  QByteArray before;
  QString err;
  if (!readMemoryBytes(addr, data.size(), &before, &err)) {
    // 读失败仍尝试写，但不记可回滚
    if (!writeMemoryBytes(addr, data, errorOut)) return false;
    sessionPatchLogAppend(
        QStringLiteral("%1 @ 0x%2（无原字节）").arg(note).arg(addr, 0, 16));
    return true;
  }
  if (!writeMemoryBytes(addr, data, errorOut)) return false;
  const QString line = QStringLiteral("%1 → %2 @ 0x%3 · was: %4")
                           .arg(note)
                           .arg(hexBytesSpaced(data))
                           .arg(addr, 0, 16)
                           .arg(hexBytesSpaced(before));
  {
    std::lock_guard<std::mutex> lock(sessionAnnoMu_);
    SessionPatchRec rec;
    rec.line = line;
    rec.addr = addr;
    rec.before = before;
    rec.after = data;
    sessionPatches_.append(rec);
    while (sessionPatches_.size() > 500) sessionPatches_.removeFirst();
  }
  return true;
}

void DebugBackendClient::handleAttachOnWorker() {
  enterStopGate(QStringLiteral("首停"));
}

void DebugBackendClient::enterDebug(quint32 pid) {
  if (debugging_.load()) {
    emit debugFailed(QStringLiteral("已在调试会话中"));
    return;
  }
  if (pid == 0) {
    emit debugFailed(QStringLiteral("无效 pid"));
    return;
  }

  debugging_.store(true);
  atGate_.store(false);
  softPaused_.store(false);
  initSession_.store(false);
  initPath_.clear();
  preferAliveOnEnd_.store(true);
  clearUserBreakpoints();
  debugPid_ = pid;
  g_dbgClient = this;
  {
    std::lock_guard<std::mutex> lock(gateMu_);
    gateAction_ = GateAction::None;
  }

  emit log(QStringLiteral("进入调试 · 附加 pid=%1").arg(pid));
  emit debugStarted();

  std::thread([this, pid]() {
    SetEngineVariable(UE_ENGINE_SET_DEBUG_PRIVILEGE, true);
    applyDebugEventHandlers();
    PROCESS_INFORMATION pi{};
    const bool ok = AttachDebugger(pid, /*KillOnExit=*/false, &pi, onAttachCallback);
    clearDebugEventHandlers();
    finishDebugWorker(ok, /*targetAliveHint=*/preferAliveOnEnd_.load());
  }).detach();
}

void DebugBackendClient::enterInitDebug(const QString& exePath, const QString& commandLine,
                                        const QString& currentDir, bool reserveModuleBase) {
  if (debugging_.load()) {
    emit debugFailed(QStringLiteral("已在调试会话中"));
    return;
  }
  const QFileInfo fi(exePath);
  if (!fi.exists() || !fi.isFile()) {
    emit debugFailed(QStringLiteral("打开失败：文件不存在 %1").arg(exePath));
    return;
  }
  const QString suffix = fi.suffix().toLower();
  const bool dllInit = (suffix == QStringLiteral("dll"));

  QString dir = currentDir.trimmed();
  if (!dir.isEmpty()) {
    const QFileInfo di(dir);
    if (!di.exists() || !di.isDir()) {
      emit debugFailed(QStringLiteral("打开失败：工作目录无效 %1").arg(dir));
      return;
    }
    dir = di.absoluteFilePath();
  }

  debugging_.store(true);
  atGate_.store(false);
  softPaused_.store(false);
  initSession_.store(true);
  initPath_ = fi.absoluteFilePath();
  preferAliveOnEnd_.store(false);  // Init 默认 Stop/杀；detach 时再改 true
  clearUserBreakpoints();
  debugPid_ = 0;
  g_dbgClient = this;
  {
    std::lock_guard<std::mutex> lock(gateMu_);
    gateAction_ = GateAction::None;
  }

  const QString cmd = commandLine.trimmed();
  emit log(QStringLiteral("打开文件进入调试 · %1 · %2")
               .arg(dllInit ? QStringLiteral("DLL") : QStringLiteral("exe"), initPath_));
  emit debugStarted();

  const QString pathCopy = initPath_;
  const bool reserve = dllInit && reserveModuleBase;
  std::thread([this, pathCopy, cmd, dir, dllInit, reserve]() {
    SetEngineVariable(UE_ENGINE_SET_DEBUG_PRIVILEGE, true);

    // InitDLLDebugW 要非 const wchar_t*（内部会改写备份缓冲）
    std::wstring wpath = pathCopy.toStdWString();
    std::wstring wcmd = cmd.toStdWString();
    std::wstring wdir = dir.toStdWString();
    wchar_t* pCmd = cmd.isEmpty() ? nullptr : wcmd.data();
    wchar_t* pDir = dir.isEmpty() ? nullptr : wdir.data();

    PROCESS_INFORMATION* pi = nullptr;
    if (dllInit) {
      // D61/D64：ReserveModuleBase 可勾；EntryCallBack=nullptr（首停靠系统断闸）
      pi = InitDLLDebugW(wpath.data(), reserve, pCmd, pDir, nullptr);
    } else {
      pi = InitDebugW(wpath.c_str(), pCmd, pDir);
    }
    if (!pi || pi->dwProcessId == 0) {
      finishDebugWorker(false, true);
      return;
    }

    debugPid_ = pi->dwProcessId;
    // D39：Init 打开的进程主结束用 Stop；默认 kill-on-exit=true。
    DebugSetProcessKillOnExit(TRUE);

    QMetaObject::invokeMethod(
        this,
        [this, pathCopy, dllInit]() {
          emit debugProcessReady(debugPid_, pathCopy);
          emit log(QStringLiteral("%1 已就绪 pid=%2")
                       .arg(dllInit ? QStringLiteral("DLL") : QStringLiteral("进程"),
                            QString::number(debugPid_)));
        },
        Qt::QueuedConnection);

    SetCustomHandler(UE_CH_SYSTEMBREAKPOINT, &DebugBackendClient::onSystemBreakpoint);
    applyDebugEventHandlers();
    DebugLoop();
    clearDebugEventHandlers();
    SetCustomHandler(UE_CH_SYSTEMBREAKPOINT, nullptr);

    finishDebugWorker(true, /*targetAliveHint=*/preferAliveOnEnd_.load());
  }).detach();
}
