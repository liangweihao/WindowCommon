#include "backend/DebugBackendClient.h"

#include "TitanEngine.h"
#include "nl_break_condition.h"
#include "zydis_wrapper.h"

#include <QFileInfo>
#include <QMetaObject>

#include <Windows.h>
#include <DbgHelp.h>
#include <Psapi.h>
#include <TlHelp32.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>

// Exported by NvEngine; not re-exported in the trimmed public TitanEngine.h.
extern "C" {
__declspec(dllimport) bool ThreaderPauseProcess();
__declspec(dllimport) bool ThreaderResumeProcess();
}

namespace {
DebugBackendClient* g_dbgClient = nullptr;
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
  std::lock_guard<std::mutex> lock(userBpMu_);
  QStringList rows;
  rows.reserve(static_cast<int>(userBps_.size() + userHwBps_.size() + userMemBps_.size()));
  for (const UserBp& bp : userBps_) {
    if (bp.condition.isEmpty()) {
      rows << QStringLiteral("Soft · 0x%1").arg(bp.addr, 0, 16);
    } else {
      rows << QStringLiteral("Soft · 0x%1  ·  %2").arg(bp.addr, 0, 16).arg(bp.condition);
    }
  }
  for (const UserHwBp& bp : userHwBps_) {
    QString row;
    if (bp.kind == HwKind::Write) {
      row = QStringLiteral("HW-W · %1 · 0x%2 · sz=%3")
                .arg(drLabel(bp.drIndex))
                .arg(bp.addr, 0, 16)
                .arg(bp.sizeBytes);
    } else {
      row = QStringLiteral("HW · %1 · 0x%2").arg(drLabel(bp.drIndex)).arg(bp.addr, 0, 16);
    }
    if (!bp.condition.isEmpty()) row += QStringLiteral("  ·  %1").arg(bp.condition);
    rows << row;
  }
  for (const UserMemBp& bp : userMemBps_) {
    QString row = QStringLiteral("%1 · 0x%2 · len=%3")
                      .arg(memTag(bp.kind))
                      .arg(bp.base, 0, 16)
                      .arg(bp.size);
    if (!bp.condition.isEmpty()) row += QStringLiteral("  ·  %1").arg(bp.condition);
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
    emit log(QStringLiteral("DebugBackend：SetBPX 失败 @ 0x%1").arg(addr, 0, 16));
    emit breakpointFailed(QStringLiteral("SetBPX 失败 @ 0x%1").arg(addr, 0, 16));
    return;
  }

  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    userBps_.push_back(UserBp{addr, QString()});
  }
  emit log(QStringLiteral("DebugBackend：用户 SoftBP OK @ 0x%1（【NovusDbg】SetBPX）")
               .arg(addr, 0, 16));
  emitBreakpointsChanged();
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
    emit log(QStringLiteral("DebugBackend：SetHardwareBreakPoint 失败 @ 0x%1").arg(addr, 0, 16));
    emit breakpointFailed(
        QStringLiteral("SetHardwareBreakPoint 失败 @ 0x%1").arg(addr, 0, 16));
    return;
  }

  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    userHwBps_.push_back(UserHwBp{addr, static_cast<quint32>(drIndex), HwKind::Execute, 1});
  }
  emit log(QStringLiteral("DebugBackend：用户 HW OK %1 @ 0x%2（【NovusDbg】EXECUTE）")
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
    emit log(QStringLiteral("DebugBackend：SetHardwareBreakPoint(WRITE sz=%1) 失败 @ 0x%2")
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
  emit log(QStringLiteral("DebugBackend：用户 HW-W OK %1 @ 0x%2 sz=%3（【NovusDbg】WRITE）")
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
    emit log(QStringLiteral("DebugBackend：SetMemoryBPXEx(%1) 失败 @ 0x%2 len=%3")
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
  emit log(QStringLiteral("DebugBackend：用户 %1 OK @ 0x%2 len=%3（【NovusDbg】）")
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
          kindTag = bp.kind == HwKind::Write ? QStringLiteral("HW-W") : QStringLiteral("HW");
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
    emit log(QStringLiteral("DebugBackend：已清条件 %1 @ 0x%2（必停）").arg(kindTag).arg(addr, 0, 16));
  } else {
    emit log(QStringLiteral("DebugBackend：breakCondition %1 @ 0x%2 := %3")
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
    emit log(QStringLiteral("DebugBackend：已删用户 SoftBP @ 0x%1").arg(addr, 0, 16));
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
    emit log(QStringLiteral("DebugBackend：已删用户 HW %1 @ 0x%2")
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
  emit log(QStringLiteral("DebugBackend：已删用户 %1 @ 0x%2 len=%3")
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
      DeleteBPX(static_cast<ULONG_PTR>(bp.addr));
    }
    for (const UserHwBp& bp : hwCopy) {
      DeleteHardwareBreakPoint(bp.drIndex);
    }
    for (const UserMemBp& bp : memCopy) {
      RemoveMemoryBPX(static_cast<ULONG_PTR>(bp.base), static_cast<SIZE_T>(bp.size));
    }
  }
  if (!softCopy.empty() || !hwCopy.empty() || !memCopy.empty()) {
    emit log(QStringLiteral("DebugBackend：已清空用户断点 Soft×%1 HW×%2 Mem×%3")
                 .arg(softCopy.size())
                 .arg(hwCopy.size())
                 .arg(memCopy.size()));
  }
  emitBreakpointsChanged();
}

bool DebugBackendClient::shouldStopOnCondition(const QString& cond) const {
  if (cond.isEmpty()) return true;
  const QByteArray utf8 = cond.toUtf8();
  const char v = NlGetConditionValue(utf8.constData());
  if (v == 0) return false;
  return true;  // 1 或 -1（求值失败强制停，同 Novus）
}

bool DebugBackendClient::shouldStopOnUserBp(quint64 addr) const {
  QString cond;
  {
    std::lock_guard<std::mutex> lock(userBpMu_);
    for (const UserBp& bp : userBps_) {
      if (bp.addr == addr) {
        cond = bp.condition;
        break;
      }
    }
  }
  return shouldStopOnCondition(cond);
}

void DebugBackendClient::anchorProcess(quint32 pid) {
  emit log(QStringLiteral(
      "DebugBackend：进程锚定（同进程 WinAPI；对照 Titan AttachDebugger，未调用）pid=%1")
               .arg(pid));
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
    emit log(QStringLiteral("DebugBackend：仍在调试，先脱离/停止"));
    return;
  }
  connected_ = false;
  anchored_ = false;
  anchor_ = {};
  emit log(QStringLiteral("DebugBackend：已清除锚定"));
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
  const quint64 cip =
      hThread ? static_cast<quint64>(GetContextDataEx(hThread, UE_CIP)) : 0;
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hProcess));
  const auto ht = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hThread));
  const QStringList disasm = buildDisasm(hp, cip);
  const QString regs = buildRegs(ht);
  emit log(QStringLiteral("DebugBackend：暂停 CIP=0x%1").arg(cip, 0, 16));
  emit debugStopped(disasm, regs);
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
#ifdef _WIN64
  if (n == QLatin1String("rax"))
    reg = UE_RAX;
  else if (n == QLatin1String("rbx"))
    reg = UE_RBX;
  else if (n == QLatin1String("rcx"))
    reg = UE_RCX;
  else if (n == QLatin1String("rdx"))
    reg = UE_RDX;
  else if (n == QLatin1String("rsi"))
    reg = UE_RSI;
  else if (n == QLatin1String("rdi"))
    reg = UE_RDI;
  else if (n == QLatin1String("rbp"))
    reg = UE_RBP;
  else if (n == QLatin1String("rsp"))
    reg = UE_RSP;
  else if (n == QLatin1String("csp"))
    reg = UE_CSP;
  else if (n == QLatin1String("rip"))
    reg = UE_RIP;
  else if (n == QLatin1String("cip"))
    reg = UE_CIP;
  else if (n == QLatin1String("r8"))
    reg = UE_R8;
  else if (n == QLatin1String("r9"))
    reg = UE_R9;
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
  else
    mapped = false;
#endif
  if (!mapped) return fail(QStringLiteral("不支持的寄存器：%1").arg(name));

  if (!SetContextDataEx(pi->hThread, reg, static_cast<ULONG_PTR>(value))) {
    return fail(QStringLiteral("SetContextDataEx 失败"));
  }
  emit log(QStringLiteral("寄存器：已写 %1=0x%2").arg(n).arg(value, 0, 16));
  emitStoppedSnapshotFromProcess();
  return true;
}

void DebugBackendClient::continueDebug() {
  if (!debugging_.load()) return;
  if (softPaused_.load()) {
    emit log(QStringLiteral("DebugBackend：continue（软暂停 Resume）"));
    clearSoftPauseIfNeeded();
    emit debugContinued();
    return;
  }
  emit log(QStringLiteral("DebugBackend：continue"));
  requestGate(GateAction::Continue);
}

void DebugBackendClient::stepOver() {
  if (!debugging_.load()) {
    emit log(QStringLiteral("DebugBackend：stepOver 失败 · 未在调试"));
    return;
  }
  if (softPaused_.load()) {
    emit log(QStringLiteral(
        "DebugBackend：stepOver 拒绝 · 软暂停下无调试事件语境（D53）；请先继续或等首停/命中"));
    return;
  }
  if (!atGate_.load()) {
    emit log(QStringLiteral("DebugBackend：stepOver 拒绝 · 仅闸上（Paused 事件停住）可步过"));
    return;
  }
  emit log(QStringLiteral("DebugBackend：stepOver（【NovusDbg】Titan StepOver）"));
  requestGate(GateAction::StepOver);
}

void DebugBackendClient::stepInto() {
  if (!debugging_.load()) {
    emit log(QStringLiteral("DebugBackend：stepInto 失败 · 未在调试"));
    return;
  }
  if (softPaused_.load()) {
    emit log(QStringLiteral(
        "DebugBackend：stepInto 拒绝 · 软暂停下无调试事件语境（D56）；请先继续或等首停/命中"));
    return;
  }
  if (!atGate_.load()) {
    emit log(QStringLiteral("DebugBackend：stepInto 拒绝 · 仅闸上（Paused 事件停住）可步入"));
    return;
  }
  emit log(QStringLiteral("DebugBackend：stepInto（【NovusDbg】Titan StepInto）"));
  requestGate(GateAction::StepInto);
}

void DebugBackendClient::pauseDebug() {
  if (!debugging_.load()) {
    emit log(QStringLiteral("DebugBackend：pause 失败 · 未在调试"));
    return;
  }
  if (atGate_.load()) {
    emit log(QStringLiteral("DebugBackend：pause · 已在闸上停住（Paused）"));
    return;
  }
  if (softPaused_.load()) {
    emit log(QStringLiteral("DebugBackend：pause · 已软暂停"));
    return;
  }

  emit log(QStringLiteral("DebugBackend：pause · ThreaderPauseProcess"));
  if (!ThreaderPauseProcess()) {
    emit log(QStringLiteral("DebugBackend：pause 失败 · ThreaderPauseProcess 返回 false"));
    return;
  }
  softPaused_.store(true);
  emitStoppedSnapshotFromProcess();
}

void DebugBackendClient::setPathAutoSteps(int n) {
  if (n < 0) n = 0;
  if (n > 32) n = 32;
  pathAutoSteps_.store(n);
}

void DebugBackendClient::setTraceRecording(bool on) {
  traceOn_.store(on);
  emit log(on ? QStringLiteral("Trace：开始记录闸停 CIP+regs（D66/D82 薄 Trace）")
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

  // Snapshot + UI pause must be queued; gate wait stays on this worker thread.
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HANDLE hThread = pi ? pi->hThread : nullptr;
  HANDLE hProcess = pi ? pi->hProcess : nullptr;
  const quint64 cip =
      hThread ? static_cast<quint64>(GetContextDataEx(hThread, UE_CIP)) : 0;
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hProcess));
  const auto ht = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hThread));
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
    if (hThread) {
#if defined(_WIN64)
      const auto rax = static_cast<quint64>(GetContextDataEx(hThread, UE_RAX));
      const auto rbx = static_cast<quint64>(GetContextDataEx(hThread, UE_RBX));
      const auto rcx = static_cast<quint64>(GetContextDataEx(hThread, UE_RCX));
      const auto rsp = static_cast<quint64>(GetContextDataEx(hThread, UE_RSP));
      regBrief = QStringLiteral("  rax=0x%1 rbx=0x%2 rcx=0x%3 rsp=0x%4")
                     .arg(rax, 0, 16)
                     .arg(rbx, 0, 16)
                     .arg(rcx, 0, 16)
                     .arg(rsp, 0, 16);
#else
      const auto eax = static_cast<quint64>(GetContextDataEx(hThread, UE_EAX));
      const auto ebx = static_cast<quint64>(GetContextDataEx(hThread, UE_EBX));
      const auto ecx = static_cast<quint64>(GetContextDataEx(hThread, UE_ECX));
      const auto esp = static_cast<quint64>(GetContextDataEx(hThread, UE_ESP));
      regBrief = QStringLiteral("  eax=0x%1 ebx=0x%2 ecx=0x%3 esp=0x%4")
                     .arg(eax, 0, 16)
                     .arg(ebx, 0, 16)
                     .arg(ecx, 0, 16)
                     .arg(esp, 0, 16);
#endif
    }
    const QString row = QStringLiteral("%1  0x%2  %3%4")
                            .arg(reasonTag)
                            .arg(cip, 0, 16)
                            .arg(instr)
                            .arg(regBrief);
    std::lock_guard<std::mutex> lock(traceMu_);
    traceLog_.append(row);
    while (traceLog_.size() > kMaxTraceRows) traceLog_.removeFirst();
  }

  // D72：闸停时视图线程回到引擎当前线程
  const DWORD engineTid = hThread ? GetThreadId(hThread) : 0;
  if (engineTid) viewThreadId_.store(engineTid);

  QMetaObject::invokeMethod(
      this,
      [this, disasm, regs, cip, reasonTag]() {
        emit log(QStringLiteral("DebugBackend：%1 CIP=0x%2").arg(reasonTag).arg(cip, 0, 16));
        emit debugStopped(disasm, regs);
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
    QMetaObject::invokeMethod(this, [this]() { emit debugContinued(); }, Qt::QueuedConnection);
    return;
  }
  if (action == GateAction::StepOver) {
    QMetaObject::invokeMethod(this, [this]() { emit debugContinued(); }, Qt::QueuedConnection);
    StepOver(&DebugBackendClient::onStepOverCallback);
    return;
  }
  if (action == GateAction::StepInto) {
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
  emit log(QStringLiteral("DebugBackend：detach（目标留活 · D39）"));
  preferAliveOnEnd_.store(true);
  clearSoftPauseIfNeeded();
  clearUserBreakpoints();
  // 若卡在首停闸：走 gate；若已 continue 在 DebugLoop：直接 DetachDebuggerEx。
  requestGate(GateAction::Detach);
  DetachDebuggerEx(debugPid_);
}

void DebugBackendClient::stopDebug() {
  if (!debugging_.load()) return;
  emit log(QStringLiteral("DebugBackend：stop（可杀目标 · D39）"));
  preferAliveOnEnd_.store(false);
  clearSoftPauseIfNeeded();
  clearUserBreakpoints();
  requestGate(GateAction::Stop);
  StopDebug();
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
  if (!g_dbgClient->shouldStopOnUserBp(cip)) {
    // Condition false → resume without gate (avoid HUD flash)
    QMetaObject::invokeMethod(
        g_dbgClient, [cip]() {
          if (g_dbgClient) g_dbgClient->logConditionMiss(cip);
        },
        Qt::QueuedConnection);
    return;
  }
  g_dbgClient->enterStopGate(QStringLiteral("断点停住"));
}

void DebugBackendClient::onUserHwBpCallback(const void* exceptionAddress) {
  if (!g_dbgClient) return;
  const quint64 hit =
      exceptionAddress ? static_cast<quint64>(reinterpret_cast<uintptr_t>(exceptionAddress)) : 0;
  bool isWrite = false;
  QString cond;
  if (hit != 0) {
    std::lock_guard<std::mutex> lock(g_dbgClient->userBpMu_);
    for (const UserHwBp& bp : g_dbgClient->userHwBps_) {
      if (bp.addr == hit) {
        isWrite = (bp.kind == HwKind::Write);
        cond = bp.condition;
        break;
      }
    }
  }
  if (!g_dbgClient->shouldStopOnCondition(cond)) {
    QMetaObject::invokeMethod(
        g_dbgClient, [hit]() {
          if (g_dbgClient) g_dbgClient->logConditionMiss(hit);
        },
        Qt::QueuedConnection);
    return;
  }
  g_dbgClient->enterStopGate(isWrite ? QStringLiteral("写断停住")
                                     : QStringLiteral("硬件断停住"));
}

void DebugBackendClient::onUserMemBpCallback(const void* accessAddress) {
  if (!g_dbgClient) return;
  MemKind kind = MemKind::Write;
  QString cond;
  quint64 hit = 0;
  if (accessAddress) {
    hit = static_cast<quint64>(reinterpret_cast<uintptr_t>(accessAddress));
    std::lock_guard<std::mutex> lock(g_dbgClient->userBpMu_);
    for (const UserMemBp& bp : g_dbgClient->userMemBps_) {
      if (hit >= bp.base && hit < bp.base + bp.size) {
        kind = bp.kind;
        cond = bp.condition;
        break;
      }
    }
  }
  if (!g_dbgClient->shouldStopOnCondition(cond)) {
    QMetaObject::invokeMethod(
        g_dbgClient, [hit]() {
          if (g_dbgClient) g_dbgClient->logConditionMiss(hit);
        },
        Qt::QueuedConnection);
    return;
  }
  QString tag = QStringLiteral("内存写断停住");
  if (kind == MemKind::Read) tag = QStringLiteral("内存读断停住");
  else if (kind == MemKind::Execute) tag = QStringLiteral("内存执行断停住");
  g_dbgClient->enterStopGate(tag);
}

void DebugBackendClient::logConditionMiss(quint64 addr) {
  emit log(QStringLiteral("DebugBackend：条件为假，穿过 @ 0x%1").arg(addr, 0, 16));
}

void DebugBackendClient::onSystemBreakpoint(const void* /*exceptionData*/) {
  if (g_dbgClient) {
    g_dbgClient->enterStopGate(QStringLiteral("Init 首停"));
  }
}

void DebugBackendClient::finishDebugWorker(bool ok, bool targetAliveHint) {
  QMetaObject::invokeMethod(
      this,
      [this, ok, targetAliveHint]() {
        debugging_.store(false);
        atGate_.store(false);
        softPaused_.store(false);
        pathAutoSteps_.store(0);
        const bool wasInit = initSession_.load();
        initSession_.store(false);
        clearUserBreakpoints();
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
        emit log(QStringLiteral("DebugBackend：DebugLoop 结束（%1）")
                     .arg(wasInit ? QStringLiteral("Init") : QStringLiteral("Attach")));
        const bool alive = preferAliveOnEnd_.load() || targetAliveHint;
        emit debugEnded(/*targetAlive=*/alive);
      },
      Qt::QueuedConnection);
}

namespace {
bool disassembleWindowHp(quintptr hProcess, quint64 start, int maxInstr, QStringList* out) {
  if (!out) return false;
  out->clear();
  if (!hProcess || start == 0 || maxInstr < 1) {
    out->append(QStringLiteral("; 无有效反汇窗口"));
    return false;
  }
  // 页越大读越多；x86 单条 ≤15B，给余量
  const size_t kReadBytes = static_cast<size_t>(maxInstr) * 16u + 64u;
  std::vector<unsigned char> mem(kReadBytes, 0);
  SIZE_T got = 0;
  if (!MemoryReadSafe(reinterpret_cast<HANDLE>(hProcess), reinterpret_cast<LPVOID>(start), mem.data(),
                      mem.size(), &got) ||
      got < 1) {
    out->append(QStringLiteral("; MemoryReadSafe 失败 @ 0x%1").arg(start, 0, 16));
    return false;
  }
  Zydis zy;
  quint64 addr = start;
  size_t offset = 0;
  for (int i = 0; i < maxInstr && offset + 1 < got; ++i) {
    if (!zy.Disassemble(addr, mem.data() + offset, got - offset)) {
      out->append(QStringLiteral("%1  ???").arg(addr, 16, 16, QLatin1Char('0')));
      break;
    }
    out->append(QStringLiteral("%1  %2")
                    .arg(addr, 16, 16, QLatin1Char('0'))
                    .arg(QString::fromStdString(zy.InstructionText())));
    const auto sz = zy.Size();
    if (sz == 0) break;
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
  Zydis zy;
  if (!zy.Disassemble(addr, buf, got) || zy.Size() == 0) return false;
  *sizeOut = static_cast<unsigned>(zy.Size());
  return true;
}
}  // namespace

QStringList DebugBackendClient::buildDisasm(quintptr hProcess, quint64 cip) const {
  QStringList lines;
  if (!disassembleWindowHp(hProcess, cip, 128, &lines)) {
    if (lines.isEmpty()) lines << QStringLiteral("; 无有效 CIP");
  }
  return lines;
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
  // x86 向前：从更低探测点线性解到 firstVisible，取末尾 maxInstr 条
  constexpr quint64 kProbe = 1024;
  const quint64 probe =
      (firstVisibleAddr > kProbe) ? (firstVisibleAddr - kProbe) : 0;
  QStringList all;
  if (!disassembleWindowHp(hp, probe == 0 ? firstVisibleAddr : probe, 512, &all)) {
    return fail(QStringLiteral("向前反汇失败"));
  }
  QStringList kept;
  for (const QString& line : all) {
    quint64 a = 0;
    const QString token = line.trimmed().section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
    QString t = token;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
    bool ok = false;
    a = t.toULongLong(&ok, 16);
    if (!ok) continue;
    if (a >= firstVisibleAddr) break;
    kept.append(line);
  }
  if (kept.isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("无可向前指令");
    return false;
  }
  if (kept.size() > maxInstr) kept = kept.mid(kept.size() - maxInstr);
  *out = kept;
  if (errorOut) errorOut->clear();
  return true;
}

QString DebugBackendClient::buildRegs(quintptr hThread) const {
  if (!hThread) {
    return QStringLiteral("寄存器：无线程句柄");
  }
  const HANDLE th = reinterpret_cast<HANDLE>(hThread);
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
  return QStringLiteral(
             "RIP %1\nRSP %2\nRAX %3\nRBX %4\nRCX %5\nRDX %6\nRSI %7\nRDI %8\nRBP %9\n"
             "R8  %10\nR9  %11")
      .arg(cip, 0, 16)
      .arg(csp, 0, 16)
      .arg(rax, 0, 16)
      .arg(rbx, 0, 16)
      .arg(rcx, 0, 16)
      .arg(rdx, 0, 16)
      .arg(rsi, 0, 16)
      .arg(rdi, 0, 16)
      .arg(rbp, 0, 16)
      .arg(r8, 0, 16)
      .arg(r9, 0, 16);
#else
  const auto rax = GetContextDataEx(th, UE_EAX);
  const auto rbx = GetContextDataEx(th, UE_EBX);
  const auto rcx = GetContextDataEx(th, UE_ECX);
  const auto rdx = GetContextDataEx(th, UE_EDX);
  const auto rsi = GetContextDataEx(th, UE_ESI);
  const auto rdi = GetContextDataEx(th, UE_EDI);
  const auto rbp = GetContextDataEx(th, UE_EBP);
  return QStringLiteral("EIP %1\nESP %2\nEAX %3\nEBX %4\nECX %5\nEDX %6\nESI %7\nEDI %8\nEBP %9")
      .arg(cip, 0, 16)
      .arg(csp, 0, 16)
      .arg(rax, 0, 16)
      .arg(rbx, 0, 16)
      .arg(rcx, 0, 16)
      .arg(rdx, 0, 16)
      .arg(rsi, 0, 16)
      .arg(rdi, 0, 16)
      .arg(rbp, 0, 16);
#endif
}

QString DebugBackendClient::buildControlFlowSketch() const {
  if (!debugging_.load()) return QStringLiteral("（未在调试）");
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess || !pi->hThread) return QStringLiteral("（无进程）");
  const quint64 cip = static_cast<quint64>(GetContextDataEx(pi->hThread, UE_CIP));
  if (cip == 0) return QStringLiteral("（CIP=0）");

  unsigned char mem[512] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(cip), mem, sizeof(mem), &got) ||
      got < 1) {
    return QStringLiteral("; MemoryReadSafe 失败 @ 0x%1").arg(cip, 0, 16);
  }

  QString out;
  out += QStringLiteral("; Graph 草图（D64 ★F）· 自 CIP 起线性+分支目标\n");
  out += QStringLiteral("; CIP=0x%1\n\n").arg(cip, 0, 16);

  Zydis zy;
  quint64 addr = cip;
  size_t offset = 0;
  for (int i = 0; i < 32 && offset + 1 < got; ++i) {
    if (!zy.Disassemble(addr, mem + offset, got - offset)) {
      out += QStringLiteral("%1  ???\n").arg(addr, 16, 16, QLatin1Char('0'));
      break;
    }
    QString edge;
    if (zy.IsJump() || zy.IsCall() || zy.IsLoop()) {
      const quint64 dest = zy.BranchDestination();
      if (dest)
        edge = QStringLiteral("  → 0x%1").arg(dest, 0, 16);
      else
        edge = QStringLiteral("  → ?");
    } else if (zy.IsRet()) {
      edge = QStringLiteral("  → ret");
    }
    out += QStringLiteral("%1  %2%3\n")
               .arg(addr, 16, 16, QLatin1Char('0'))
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

QString DebugBackendClient::buildSourceHint() const {
  if (!debugging_.load()) return QStringLiteral("（未在调试）");
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess || !pi->hThread) return QStringLiteral("（无进程）");
  const quint64 cip = static_cast<quint64>(GetContextDataEx(pi->hThread, UE_CIP));
  if (cip == 0) return QStringLiteral("（CIP=0）");

  // D64 ★F：dbghelp 行号；无 PDB 诚实说明（非假 Source 视图）
  if (!SymInitialize(pi->hProcess, nullptr, TRUE)) {
    return QStringLiteral("Source：SymInitialize 失败（err=%1）").arg(GetLastError());
  }
  IMAGEHLP_LINE64 line{};
  line.SizeOfStruct = sizeof(line);
  DWORD disp = 0;
  QString result;
  if (SymGetLineFromAddr64(pi->hProcess, cip, &disp, &line) && line.FileName) {
    result = QStringLiteral("Source（D64 ★F）\n文件：%1\n行号：%2\nCIP：0x%3\n位移：%4")
                 .arg(QString::fromLocal8Bit(line.FileName))
                 .arg(line.LineNumber)
                 .arg(cip, 0, 16)
                 .arg(disp);
  } else {
    char nameBuf[sizeof(SYMBOL_INFO) + 256] = {};
    auto* sym = reinterpret_cast<SYMBOL_INFO*>(nameBuf);
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen = 255;
    DWORD64 disp64 = 0;
    if (SymFromAddr(pi->hProcess, cip, &disp64, sym)) {
      result = QStringLiteral(
                   "Source：无行号/PDB 映射\n符号：%1\nCIP：0x%2 +0x%3\n"
                   "（请加载带 PDB 的模块后再试）")
                   .arg(QString::fromLocal8Bit(sym->Name))
                   .arg(cip, 0, 16)
                   .arg(disp64, 0, 16);
    } else {
      result = QStringLiteral(
                   "Source：当前 CIP=0x%1 无行号、无符号。\n"
                   "需要目标模块 PDB（SymGetLineFromAddr64 失败）。")
                   .arg(cip, 0, 16);
    }
  }
  SymCleanup(pi->hProcess);
  return result;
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

  HMODULE mods[1024] = {};
  DWORD needed = 0;
  if (!EnumProcessModules(pi->hProcess, mods, sizeof(mods), &needed)) {
    rows << QStringLiteral("（EnumProcessModules 失败 err=%1）").arg(GetLastError());
    return rows;
  }
  const unsigned count = needed / sizeof(HMODULE);
  for (unsigned i = 0; i < count; ++i) {
    wchar_t path[MAX_PATH] = {};
    if (!GetModuleFileNameExW(pi->hProcess, mods[i], path, MAX_PATH)) {
      rows << QStringLiteral("0x%1  （无名）")
                  .arg(reinterpret_cast<quintptr>(mods[i]), 0, 16);
      continue;
    }
    MODULEINFO mi{};
    quint64 size = 0;
    if (GetModuleInformation(pi->hProcess, mods[i], &mi, sizeof(mi))) {
      size = static_cast<quint64>(mi.SizeOfImage);
    }
    rows << QStringLiteral("0x%1  +0x%2  %3")
                .arg(reinterpret_cast<quintptr>(mods[i]), 0, 16)
                .arg(size, 0, 16)
                .arg(QString::fromWCharArray(path));
  }
  if (rows.isEmpty()) rows << QStringLiteral("（0 模块）");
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
  IMAGE_NT_HEADERS64 nt{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + dos.e_lfanew), &nt, sizeof(nt),
                      &got) ||
      nt.Signature != IMAGE_NT_SIGNATURE) {
    rows << QStringLiteral("（读 NT 头失败）");
    return rows;
  }
  const auto& dir = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
  if (dir.VirtualAddress == 0 || dir.Size == 0) {
    rows << QStringLiteral("（无导出目录）");
    return rows;
  }
  IMAGE_EXPORT_DIRECTORY expDir{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + dir.VirtualAddress), &expDir,
                      sizeof(expDir), &got)) {
    rows << QStringLiteral("（读导出目录失败）");
    return rows;
  }
  if (expDir.NumberOfNames == 0) {
    rows << QStringLiteral("（0 命名导出）");
    return rows;
  }
  std::vector<DWORD> names(expDir.NumberOfNames);
  std::vector<WORD> ords(expDir.NumberOfNames);
  std::vector<DWORD> funcs(expDir.NumberOfFunctions);
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + expDir.AddressOfNames), names.data(),
                      names.size() * sizeof(DWORD), &got) ||
      !MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + expDir.AddressOfNameOrdinals),
                      ords.data(), ords.size() * sizeof(WORD), &got) ||
      !MemoryReadSafe(h, reinterpret_cast<LPVOID>(moduleBase + expDir.AddressOfFunctions),
                      funcs.data(), funcs.size() * sizeof(DWORD), &got)) {
    rows << QStringLiteral("（读导出表失败）");
    return rows;
  }
  constexpr unsigned kMaxShow = 2000;
  unsigned shown = 0;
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
    rows << QStringLiteral("0x%1  %2").arg(addr, 0, 16).arg(QString::fromLatin1(ename));
    ++shown;
  }
  if (rows.isEmpty()) {
    rows << QStringLiteral("（未能解析导出名）");
  } else if (expDir.NumberOfNames > kMaxShow) {
    rows.prepend(QStringLiteral("（D100 ★A · 显示前 %1 / 共 %2 命名导出）")
                     .arg(kMaxShow)
                     .arg(expDir.NumberOfNames));
  } else {
    rows.prepend(QStringLiteral("（D100 ★A · 【NovusDbg】N-09 导出子集 · %1 项）").arg(shown));
  }
  return rows;
}

QStringList DebugBackendClient::buildThreadRows() const {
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
      QString cipStr = QStringLiteral("?");
      HANDLE th = OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME,
                             FALSE, te.th32ThreadID);
      if (th) {
        CONTEXT ctx{};
        ctx.ContextFlags = CONTEXT_FULL;
        bool okCtx = GetThreadContext(th, &ctx);
        if (!okCtx) {
          const DWORD prev = SuspendThread(th);
          okCtx = GetThreadContext(th, &ctx);
          if (prev != static_cast<DWORD>(-1)) ResumeThread(th);
        }
        if (okCtx) {
#ifdef _WIN64
          cipStr = QStringLiteral("0x%1").arg(ctx.Rip, 0, 16);
#else
          cipStr = QStringLiteral("0x%1").arg(ctx.Eip, 0, 16);
#endif
        }
        CloseHandle(th);
      }
      rows << QStringLiteral("%1TID=%2  CIP=%3%4")
                  .arg(mark)
                  .arg(te.th32ThreadID)
                  .arg(cipStr)
                  .arg(eng ? QStringLiteral("  [engine]") : QString());
    } while (Thread32Next(snap, &te));
  }
  CloseHandle(snap);
  if (rows.isEmpty()) {
    rows << QStringLiteral("（pid=%1 下无线程）").arg(pid);
  } else {
    rows.prepend(QStringLiteral("（* = 视图线程 · 双击切换 · D72/D74 CIP）"));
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
      *errorOut = QStringLiteral("拒绝挂起引擎当前调试线程 TID=%1（易卡死闸）").arg(tid);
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

QString DebugBackendClient::buildCallStackSketch() const {
  if (!debugging_.load()) return QStringLiteral("（未在调试）");
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess || !pi->hThread) return QStringLiteral("（无进程）");

  CONTEXT ctx{};
  ctx.ContextFlags = CONTEXT_FULL;
  if (!GetThreadContext(pi->hThread, &ctx)) {
    return QStringLiteral("Call Stack：GetThreadContext 失败（err=%1）").arg(GetLastError());
  }

  if (!SymInitialize(pi->hProcess, nullptr, TRUE)) {
    return QStringLiteral("Call Stack：SymInitialize 失败（err=%1）").arg(GetLastError());
  }

  STACKFRAME64 frame{};
#if defined(_M_X64) || defined(__x86_64__)
  const DWORD machine = IMAGE_FILE_MACHINE_AMD64;
  frame.AddrPC.Offset = ctx.Rip;
  frame.AddrPC.Mode = AddrModeFlat;
  frame.AddrFrame.Offset = ctx.Rbp;
  frame.AddrFrame.Mode = AddrModeFlat;
  frame.AddrStack.Offset = ctx.Rsp;
  frame.AddrStack.Mode = AddrModeFlat;
#else
  const DWORD machine = IMAGE_FILE_MACHINE_I386;
  frame.AddrPC.Offset = ctx.Eip;
  frame.AddrPC.Mode = AddrModeFlat;
  frame.AddrFrame.Offset = ctx.Ebp;
  frame.AddrFrame.Mode = AddrModeFlat;
  frame.AddrStack.Offset = ctx.Esp;
  frame.AddrStack.Mode = AddrModeFlat;
#endif

  QString out;
  out += QStringLiteral("; Call Stack（D67 ★C · StackWalk64 子集）\n");
  out += QStringLiteral("; 对照【NovusDbg】N-13 / stackinfo；非完整 CallStack 视图\n\n");

  for (int i = 0; i < 32; ++i) {
    if (!StackWalk64(machine, pi->hProcess, pi->hThread, &frame, &ctx, nullptr,
                     SymFunctionTableAccess64, SymGetModuleBase64, nullptr)) {
      break;
    }
    if (frame.AddrPC.Offset == 0) break;

    QString symName = QStringLiteral("?");
    char nameBuf[sizeof(SYMBOL_INFO) + 256] = {};
    auto* sym = reinterpret_cast<SYMBOL_INFO*>(nameBuf);
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen = 255;
    DWORD64 disp = 0;
    if (SymFromAddr(pi->hProcess, frame.AddrPC.Offset, &disp, sym)) {
      symName = QString::fromLocal8Bit(sym->Name);
      if (disp != 0) symName += QStringLiteral("+0x%1").arg(disp, 0, 16);
    }

    HMODULE mod = reinterpret_cast<HMODULE>(
        SymGetModuleBase64(pi->hProcess, frame.AddrPC.Offset));
    QString modName = QStringLiteral("?");
    if (mod) {
      wchar_t path[MAX_PATH] = {};
      if (GetModuleFileNameExW(pi->hProcess, mod, path, MAX_PATH)) {
        const QString full = QString::fromWCharArray(path);
        const int slashBs = full.lastIndexOf(QLatin1Char('\\'));
        const int slashFw = full.lastIndexOf(QLatin1Char('/'));
        const int slash = slashBs > slashFw ? slashBs : slashFw;
        modName = slash >= 0 ? full.mid(slash + 1) : full;
      }
    }

    out += QStringLiteral("#%1  0x%2  %3!%4\n")
               .arg(i, 2, 10, QLatin1Char(' '))
               .arg(frame.AddrPC.Offset, 0, 16)
               .arg(modName)
               .arg(symName);
  }

  SymCleanup(pi->hProcess);
  if (!out.contains(QLatin1Char('#'))) {
    out += QStringLiteral("（0 帧 · StackWalk 未走出）\n");
  }
  return out;
}

namespace {
QString formatRegsFromContext(const CONTEXT& ctx) {
#ifdef _WIN64
  return QStringLiteral(
             "RIP %1\nRSP %2\nRAX %3\nRBX %4\nRCX %5\nRDX %6\nRSI %7\nRDI %8\nRBP %9\n"
             "R8  %10\nR9  %11\n（D72 视图线程 · GetThreadContext）")
      .arg(ctx.Rip, 0, 16)
      .arg(ctx.Rsp, 0, 16)
      .arg(ctx.Rax, 0, 16)
      .arg(ctx.Rbx, 0, 16)
      .arg(ctx.Rcx, 0, 16)
      .arg(ctx.Rdx, 0, 16)
      .arg(ctx.Rsi, 0, 16)
      .arg(ctx.Rdi, 0, 16)
      .arg(ctx.Rbp, 0, 16)
      .arg(ctx.R8, 0, 16)
      .arg(ctx.R9, 0, 16);
#else
  return QStringLiteral(
             "EIP %1\nESP %2\nEAX %3\nEBX %4\nECX %5\nEDX %6\nESI %7\nEDI %8\nEBP %9\n"
             "（D72 视图线程 · GetThreadContext）")
      .arg(ctx.Eip, 0, 16)
      .arg(ctx.Esp, 0, 16)
      .arg(ctx.Eax, 0, 16)
      .arg(ctx.Ebx, 0, 16)
      .arg(ctx.Ecx, 0, 16)
      .arg(ctx.Edx, 0, 16)
      .arg(ctx.Esi, 0, 16)
      .arg(ctx.Edi, 0, 16)
      .arg(ctx.Ebp, 0, 16);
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
  lines.prepend(QStringLiteral("; D115 视图跳转 @ 0x%1（未改 CIP）").arg(addr, 0, 16));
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
#ifdef _WIN64
  const quint64 cip = ctx.Rip;
#else
  const quint64 cip = ctx.Eip;
#endif
  CloseHandle(th);

  viewThreadId_.store(tid);
  if (disasmOut) {
    *disasmOut = buildDisasm(static_cast<quintptr>(reinterpret_cast<uintptr_t>(pi->hProcess)), cip);
    if (!disasmOut->isEmpty()) {
      disasmOut->prepend(QStringLiteral("; D72 视图线程 TID=%1 CIP=0x%2").arg(tid).arg(cip, 0, 16));
    }
  }
  if (regsOut) *regsOut = formatRegsFromContext(ctx);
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

  rows << QStringLiteral("基址              大小        状态     类型  保护");
  MEMORY_BASIC_INFORMATION mbi{};
  quint64 addr = 0;
  int count = 0;
  constexpr int kMaxRegions = 4096;
  while (count < kMaxRegions) {
    SIZE_T got = VirtualQueryEx(pi->hProcess, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi));
    if (got == 0) break;
    if (mbi.State != MEM_FREE) {
      rows << QStringLiteral("0x%1  0x%2  %3  %4  %5")
                  .arg(reinterpret_cast<quintptr>(mbi.BaseAddress), 16, 16, QLatin1Char('0'))
                  .arg(static_cast<quint64>(mbi.RegionSize), 8, 16, QLatin1Char('0'))
                  .arg(stateLabel(mbi.State), -8)
                  .arg(typeLabel(mbi.Type), -4)
                  .arg(protectLabel(mbi.Protect));
      ++count;
    }
    const quint64 next =
        static_cast<quint64>(reinterpret_cast<quintptr>(mbi.BaseAddress)) + mbi.RegionSize;
    if (next <= addr) break;  // overflow / stuck
    addr = next;
  }
  if (count == 0) rows << QStringLiteral("（0 区划 / VirtualQueryEx 无结果）");
  rows.prepend(QStringLiteral("（D68 ★A · 【NovusDbg】N-08 子集 · %1 区）").arg(count));
  return rows;
}

QString DebugBackendClient::buildMemoryDump(quint64 addr, quint32 byteCount) const {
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
  out += QStringLiteral("; Dump（D68/D89 · 【NovusDbg】N-16 子集 · hex+dword/float 叠）\n");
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
  return out;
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
    return fail(QStringLiteral("MemoryWriteSafe 失败（写到 %1/%2）")
                    .arg(static_cast<qulonglong>(written))
                    .arg(data.size()));
  }
  emit log(QStringLiteral("Dump：已写 %1 字节 → 0x%2").arg(data.size()).arg(addr, 0, 16));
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

  emit log(QStringLiteral(
               "DebugBackend：工人线程 AttachDebugger(pid=%1, KillOnExit=false) · 【NovusDbg】D39/D40")
               .arg(pid));
  emit debugStarted();

  std::thread([this, pid]() {
    SetEngineVariable(UE_ENGINE_SET_DEBUG_PRIVILEGE, true);
    PROCESS_INFORMATION pi{};
    const bool ok = AttachDebugger(pid, /*KillOnExit=*/false, &pi, onAttachCallback);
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
    emit debugFailed(QStringLiteral("Init 失败：文件不存在 %1").arg(exePath));
    return;
  }
  const QString suffix = fi.suffix().toLower();
  const bool dllInit = (suffix == QStringLiteral("dll"));

  QString dir = currentDir.trimmed();
  if (!dir.isEmpty()) {
    const QFileInfo di(dir);
    if (!di.exists() || !di.isDir()) {
      emit debugFailed(QStringLiteral("Init 失败：工作目录无效 %1").arg(dir));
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
  emit log(QStringLiteral("DebugBackend：工人线程 %1（【NovusDbg】）path=%2 cmd=%3 dir=%4 reserve=%5")
               .arg(dllInit ? QStringLiteral("InitDLLDebugW") : QStringLiteral("InitDebugW"),
                    initPath_,
                    cmd.isEmpty() ? QStringLiteral("(空)") : cmd,
                    dir.isEmpty() ? QStringLiteral("(空)") : dir,
                    (dllInit && reserveModuleBase) ? QStringLiteral("1") : QStringLiteral("0")));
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
          emit log(QStringLiteral("DebugBackend：%1 进程就绪 pid=%2")
                       .arg(dllInit ? QStringLiteral("DLL Init") : QStringLiteral("Init"),
                            QString::number(debugPid_)));
        },
        Qt::BlockingQueuedConnection);

    SetCustomHandler(UE_CH_SYSTEMBREAKPOINT, &DebugBackendClient::onSystemBreakpoint);
    DebugLoop();
    SetCustomHandler(UE_CH_SYSTEMBREAKPOINT, nullptr);

    finishDebugWorker(true, /*targetAliveHint=*/preferAliveOnEnd_.load());
  }).detach();
}
