#include "backend/DebugBackendClient.h"

#include "TitanEngine.h"
#include "zydis_wrapper.h"

#include <QMetaObject>

#include <cstdio>
#include <thread>

namespace {
DebugBackendClient* g_dbgClient = nullptr;
}

DebugBackendClient::DebugBackendClient(QObject* parent) : QObject(parent) {}

DebugBackendClient::~DebugBackendClient() {
  if (debugging_.load()) {
    requestGate(GateAction::Detach);
  }
  if (g_dbgClient == this) {
    g_dbgClient = nullptr;
  }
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

void DebugBackendClient::continueDebug() {
  if (!debugging_.load()) return;
  emit log(QStringLiteral("DebugBackend：continue"));
  requestGate(GateAction::Continue);
}

void DebugBackendClient::detachDebug() {
  if (!debugging_.load()) return;
  emit log(QStringLiteral("DebugBackend：detach（目标留活 · D39）"));
  // 若卡在首停闸：走 gate；若已 continue 在 DebugLoop：直接 DetachDebuggerEx。
  bool waiting = false;
  {
    std::lock_guard<std::mutex> lock(gateMu_);
    waiting = (gateAction_ == GateAction::None);
  }
  // Always notify gate (no-op if already past wait); also request Titan detach.
  requestGate(GateAction::Detach);
  DetachDebuggerEx(debugPid_);
  (void)waiting;
}

void DebugBackendClient::stopDebug() {
  if (!debugging_.load()) return;
  emit log(QStringLiteral("DebugBackend：stop（可杀目标 · D39）"));
  requestGate(GateAction::Stop);
  StopDebug();
}

void DebugBackendClient::onAttachCallback() {
  if (g_dbgClient) {
    g_dbgClient->handleAttachOnWorker();
  }
}

QStringList DebugBackendClient::buildDisasm(quintptr hProcess, quint64 cip) const {
  QStringList lines;
  if (!hProcess || cip == 0) {
    lines << QStringLiteral("; 无有效 CIP");
    return lines;
  }

  unsigned char mem[256] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(reinterpret_cast<HANDLE>(hProcess), reinterpret_cast<LPVOID>(cip), mem,
                      sizeof(mem), &got) ||
      got < 1) {
    lines << QStringLiteral("; MemoryReadSafe 失败 @ 0x%1").arg(cip, 0, 16);
    return lines;
  }

  Zydis zy;
  quint64 addr = cip;
  size_t offset = 0;
  for (int i = 0; i < 16 && offset + 1 < got; ++i) {
    if (!zy.Disassemble(addr, mem + offset, got - offset)) {
      lines << QStringLiteral("%1  ???").arg(addr, 16, 16, QLatin1Char('0'));
      break;
    }
    lines << QStringLiteral("%1  %2")
                 .arg(addr, 16, 16, QLatin1Char('0'))
                 .arg(QString::fromStdString(zy.InstructionText()));
    const auto sz = zy.Size();
    if (sz == 0) break;
    offset += sz;
    addr += sz;
  }
  return lines;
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

void DebugBackendClient::handleAttachOnWorker() {
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HANDLE hThread = pi ? pi->hThread : nullptr;
  HANDLE hProcess = pi ? pi->hProcess : nullptr;
  const quint64 cip =
      hThread ? static_cast<quint64>(GetContextDataEx(hThread, UE_CIP)) : 0;
  const auto hp = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hProcess));
  const auto ht = static_cast<quintptr>(reinterpret_cast<uintptr_t>(hThread));
  const QStringList disasm = buildDisasm(hp, cip);
  const QString regs = buildRegs(ht);

  QMetaObject::invokeMethod(
      this,
      [this, disasm, regs, cip]() {
        emit log(QStringLiteral("DebugBackend：首停 CIP=0x%1").arg(cip, 0, 16));
        emit debugStopped(disasm, regs);
      },
      Qt::QueuedConnection);

  GateAction action = GateAction::None;
  {
    std::unique_lock<std::mutex> lock(gateMu_);
    gateAction_ = GateAction::None;
    gateCv_.wait(lock, [&]() { return gateAction_ != GateAction::None; });
    action = gateAction_;
    gateAction_ = GateAction::None;
  }

  if (action == GateAction::Continue) {
    QMetaObject::invokeMethod(this, [this]() { emit debugContinued(); }, Qt::QueuedConnection);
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
  debugPid_ = pid;
  g_dbgClient = this;
  {
    std::lock_guard<std::mutex> lock(gateMu_);
    gateAction_ = GateAction::None;
  }

  emit log(QStringLiteral(
               "DebugBackend：工人线程 AttachDebugger(pid=%1, KillOnExit=false) · D39/D40")
               .arg(pid));
  emit debugStarted();

  std::thread([this, pid]() {
    SetEngineVariable(UE_ENGINE_SET_DEBUG_PRIVILEGE, true);
    PROCESS_INFORMATION pi{};
    const bool ok = AttachDebugger(pid, /*KillOnExit=*/false, &pi, onAttachCallback);
    const bool aliveDetach = ok;  // AttachDebugger returns after loop; true if attached path ran

    QMetaObject::invokeMethod(
        this,
        [this, ok, aliveDetach]() {
          debugging_.store(false);
          if (g_dbgClient == this) g_dbgClient = nullptr;
          if (!ok) {
            emit debugFailed(QStringLiteral(
                "AttachDebugger 失败（可能已在被调试 / 权限不足 / 目标已退）"));
            emit debugEnded(true);
            return;
          }
          // Detach 路径目标留活；Stop 可能已杀——诚实标「可能不在」。
          emit log(QStringLiteral("DebugBackend：DebugLoop 结束"));
          emit debugEnded(/*targetAlive=*/aliveDetach);
        },
        Qt::QueuedConnection);
  }).detach();
}
