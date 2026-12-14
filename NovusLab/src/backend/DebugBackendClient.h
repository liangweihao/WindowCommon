#pragma once

#include "platform/ProcessAnchor.h"

#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <vector>

/**
 * D33 锚定 + D41/D50 Titan 调试（同进程工人线程过渡 · D40）。
 * Attach KillOnExit=false（D39）；detach≠stop。
 * I2.1：pauseDebug — 首停闸已停则诚实返回；DebugRunning 走 ThreaderPauseProcess。
 * D54：【NovusDbg】用户 SoftBP（SetBPX/DeleteBPX）+ 列表；命中进闸。
 * D57 ★C：breakCondition（ExpressionParser + Titan 原子）；假则续跑。
 * D58 ★A：执行型硬件断点（EXECUTE+SIZE_1）；最多 4 槽。
 * D59/D63：写硬件断点（WRITE + size 1/2/4/8）；与执行型共槽。
 * D60/D62：内存断（WRITE/READ/EXECUTE · SetMemoryBPXEx）。
 */
class DebugBackendClient : public QObject {
  Q_OBJECT
public:
  explicit DebugBackendClient(QObject* parent = nullptr);
  ~DebugBackendClient() override;

  bool isConnected() const { return connected_; }
  bool hasAnchor() const { return anchored_; }
  bool isDebugging() const { return debugging_.load(); }
  ProcessAnchorInfo anchor() const { return anchor_; }

  /** D54/D58/D60：用户 Soft + HW + Mem 列表。 */
  QStringList userBreakpointRows() const;
  bool hasUserBreakpoint(quint64 addr) const;
  bool hasUserHardwareBreakpoint(quint64 addr) const;
  bool hasUserMemoryBreakpoint(quint64 base) const;

public slots:
  void anchorProcess(quint32 pid);
  void clearAnchor();

  /** 已锚定后进入 Titan 调试（【NovusDbg】AttachDebugger）。 */
  void enterDebug(quint32 pid);
  /**
   * D55/D61：【NovusDbg】InitDebugW(exe) / InitDLLDebugW(dll)+DebugLoop；系统断首停。
   * ★B：cmd/dir 可空（空则传 nullptr，同 Titan 语义）。
   * D61 ★A：.dll → InitDLLDebugW(Reserve=false, EntryCallBack=nullptr)。
   */
  void enterInitDebug(const QString& exePath, const QString& commandLine = QString(),
                      const QString& currentDir = QString(), bool reserveModuleBase = false);
  void continueDebug();
  /** 当前调试目标 pid（Attach/Init 成功后有效）。 */
  quint32 debugPid() const { return debugPid_; }
  bool isInitSession() const { return initSession_.load(); }
  /** I2.1：调试中暂停（工人/Titan 路径；非 UI 空槽）。 */
  void pauseDebug();
  /**
   * D53：闸上 Titan StepOver；软暂停 / 非闸 → 仅日志拒绝（壳侧再打问题态）。
   */
  void stepOver();
  /**
   * D56：闸上 Titan StepInto（【NovusDbg】）；软暂停 / 非闸 → 拒绝。
   */
  void stepInto();
  /** D39：脱离，目标留活。 */
  void detachDebug();
  /** D39：停止调试，可杀目标。 */
  void stopDebug();

  /**
   * D54：【NovusDbg】SetBPX SoftBP；成功进表。失败发 breakpointFailed。
   * 调用方须先做 ★X（拒抢 I3 探针址）。
   */
  void setUserBreakpoint(quint64 addr);
  /**
   * D58 ★A：【NovusDbg】执行型 HW（UE_HARDWARE_EXECUTE + SIZE_1）。
   * 无空槽 → breakpointFailed「硬件断点槽已满（最多4）」。
   */
  void setUserHardwareBreakpoint(quint64 addr);
  /**
   * D59/D63：【NovusDbg】写 HW（UE_HARDWARE_WRITE + size 1/2/4/8）；与执行型共 4 槽。
   * @param sizeBytes 仅允许 1/2/4/8。
   */
  void setUserHardwareWriteBreakpoint(quint64 addr, quint32 sizeBytes = 1);

public:
  enum class MemKind { Write, Read, Execute };

public slots:
  /**
   * D60/D62：【NovusDbg】内存断（WRITE/READ/EXECUTE）；RestoreOnHit=true。
   * @param sizeBytes 长度，至少 1。
   */
  void setUserMemoryBreakpoint(quint64 base, quint64 sizeBytes, MemKind kind);
  /** D60 兼容：等价 setUserMemoryBreakpoint(..., Write)。 */
  void setUserMemoryWriteBreakpoint(quint64 base, quint64 sizeBytes);
  /**
   * D57/D64：【NovusDbg】breakCondition（空=无条件必停）。
   * Soft / HW / Mem 均可；假则命中不进闸。
   */
  void setUserBreakpointCondition(quint64 addr, const QString& expression);
  /** D64 ★F：从 CIP 起 Zydis 控制流草图（分支目标）。 */
  QString buildControlFlowSketch() const;
  /** D64 ★F：dbghelp 行号/源文件（无 PDB 则诚实说明）。 */
  QString buildSourceHint() const;
  /** D67 ★A：【NovusDbg】N-09 模块列表子集（EnumProcessModules）。 */
  QStringList buildModuleRows() const;
  /**
   * D100 ★A：远程 PE 导出表（名 + 址）；moduleBase=映像基。
   * 上限截断；无导出/非 PE 诚实说明行。
   */
  QStringList buildModuleExportRows(quint64 moduleBase) const;
  /** D67 ★B：【NovusDbg】N-11 线程 TID 子集；当前线程带 *。 */
  QStringList buildThreadRows() const;
  /** D67 ★C：【NovusDbg】N-13 调用栈子集（StackWalk64 薄列表）。 */
  QString buildCallStackSketch() const;
  /** D68 ★A：【NovusDbg】N-08 Memory map 子集（VirtualQueryEx）。 */
  QStringList buildMemoryMapRows() const;
  /**
   * D68 ★B：【NovusDbg】N-16 Dump 子集（MemoryReadSafe 十六进制）。
   * @param addr 起点；0 则用当前 CIP。
   * @param byteCount 读取字节数（默认 256）。
   */
  QString buildMemoryDump(quint64 addr = 0, quint32 byteCount = 256) const;
  /**
   * D96 ★A：Dump 写回（MemoryWriteSafe）。
   * @param data 原始字节；上限 4096。
   */
  bool writeMemoryBytes(quint64 addr, const QByteArray& data, QString* errorOut = nullptr);
  /** 当前 CIP（未调试则 0；可随 D72 视图线程）。 */
  quint64 currentCip() const;
  /** D72：当前视图线程 CSP（栈顶）；0=失败。 */
  quint64 currentCsp() const;
  /** D72 ★A：切换视图线程；成功则填 disasm/regs。 */
  bool selectViewThread(quint32 tid, QStringList* disasmOut, QString* regsOut, QString* errorOut);
  quint32 viewThreadId() const { return viewThreadId_.load(); }
  /** D74 ★A：挂起/恢复目标线程（非调试引擎线程时更安全）。 */
  bool suspendThreadById(quint32 tid, QString* errorOut);
  bool resumeThreadById(quint32 tid, QString* errorOut);
  /** 引擎当前调试线程 TID（0=无）。 */
  quint32 engineThreadId() const;
  /** D66 ★C：薄 Trace — 每次闸停记录 CIP（非完整引擎）。 */
  void setTraceRecording(bool on);
  bool isTraceRecording() const { return traceOn_.load(); }
  void clearTraceLog();
  QStringList traceLogRows() const;
  /** D95 ★B：Path ticnd 剩余自动步过次数（闸上消费；上限由调用方钳制）。 */
  void setPathAutoSteps(int n);
  int pathAutoSteps() const { return pathAutoSteps_.load(); }
  void clearPathAutoSteps() { pathAutoSteps_.store(0); }
  void deleteUserBreakpoint(quint64 addr);
  void clearUserBreakpoints();
  /** UI 线程：条件为假穿过时记日志。 */
  void logConditionMiss(quint64 addr);

  /**
   * I3：在 Titan SoftBP 回调（工人/DebugLoop 线程）内调用——
   * 投递停住快照到 UI，并阻塞至 continue/detach/stop/step 闸。
   */
  void blockAtHitUntilGate();

  bool isAtEventGate() const { return atGate_.load(); }
  bool isSoftPaused() const { return softPaused_.load(); }
  /**
   * D101 ★A：闸上改寄存器（【NovusDbg】N-12 子集）。
   * name：rax/rbx/…/rip/rsp（大小写不敏感）；成功后刷新停住快照。
   */
  bool setRegisterValue(const QString& name, quint64 value, QString* errorOut = nullptr);
  /**
   * D115 ★A：视图反汇跳转（不改 CIP）；填 disasm + 当前寄存器文本。
   */
  bool viewDisasmAt(quint64 addr, QStringList* disasmOut, QString* regsOut, QString* errorOut = nullptr);
  /**
   * FB-CPU：自 addr 起线性解 maxInstr 条（虚拟列表一页）。
   * 成功写入 *out（可含失败行 ???）；未调试/读失败返回 false。
   */
  bool disassembleWindow(quint64 addr, int maxInstr, QStringList* out, QString* errorOut = nullptr) const;
  /** FB-CPU：已知一行指令址 → 解其后一页（滚底续解）。 */
  bool disassembleAfter(quint64 knownInstrAddr, int maxInstr, QStringList* out,
                        QString* errorOut = nullptr) const;
  /** FB-CPU：在 firstVisibleAddr 之前补一页（滚顶向前）。 */
  bool disassembleBefore(quint64 firstVisibleAddr, int maxInstr, QStringList* out,
                         QString* errorOut = nullptr) const;
  /**
   * FB-Xref：入边扫描 + 出边摘要。
   * scopeKind: 0=模块 1=可执行段 2=自选 3=当前页 4=用户模块 5=系统模块。
   * incomingLines: "0xFROM\\t助记符"；间接出边行可带 \\tindirect。
   */
  /** matchMode: 0=代码入边 1=数据引用 2=字符串(strref) 3=裸指针(对齐指针宽字节==target)。 */
  bool findXrefsTo(quint64 target, int scopeKind, quint64 customStart, quint64 customSize,
                   QStringList* incomingLines, QStringList* outgoingLines, QString* scopeLabel,
                   QString* errorOut = nullptr, int matchMode = 0) const;
  /** D116 ★A：当前寄存器快照文本（未调试则空）。 */
  QString currentRegsText() const;

signals:
  void connectedChanged(bool on);
  void anchored(const ProcessAnchorInfo& info);
  void anchorFailed(const QString& reason);
  void debugStarted();
  /** D55：InitDebugW 已成功，进程已创建（DebugLoop 前）。 */
  void debugProcessReady(quint32 pid, const QString& path);
  void debugStopped(const QStringList& disasmLines, const QString& regsText);
  void debugContinued();
  void debugEnded(bool targetAlive);
  void debugFailed(const QString& reason);
  void log(const QString& line);
  void breakpointsChanged(const QStringList& rows);
  void breakpointFailed(const QString& reason);

private:
  enum class GateAction { None, Continue, StepOver, StepInto, Detach, Stop };

  static void onAttachCallback();
  static void onStepOverCallback();
  static void onStepIntoCallback();
  static void onUserBpCallback();
  static void onUserHwBpCallback(const void* exceptionAddress);
  static void onUserMemBpCallback(const void* accessAddress);
  static void onSystemBreakpoint(const void* exceptionData);
  void handleAttachOnWorker();
  /** 工人线程：快照 + 等闸 + 派发（Continue / StepOver / StepInto / Detach / Stop）。 */
  void enterStopGate(const QString& reasonTag);
  void dispatchGateAction(GateAction action);
  void requestGate(GateAction action);
  void clearSoftPauseIfNeeded();
  void emitStoppedSnapshotFromProcess();
  void emitBreakpointsChanged();
  void finishDebugWorker(bool ok, bool targetAliveHint);
  QStringList buildDisasm(quintptr hProcess, quint64 cip) const;
  QString buildRegs(quintptr hThread) const;
  /** 工人线程：求值 breakCondition；true=应进闸。 */
  bool shouldStopOnUserBp(quint64 addr) const;
  bool shouldStopOnCondition(const QString& cond) const;

  struct UserBp {
    quint64 addr = 0;
    QString condition;  // empty = always break
  };
  enum class HwKind { Execute, Write };
  struct UserHwBp {
    quint64 addr = 0;
    quint32 drIndex = 0;  // Titan UE_DR0..UE_DR3
    HwKind kind = HwKind::Execute;
    quint32 sizeBytes = 1;  // D63：写断 1/2/4/8；执行型固定 1
    QString condition;
  };
  struct UserMemBp {
    quint64 base = 0;
    quint64 size = 0;
    MemKind kind = MemKind::Write;
    QString condition;
  };

  bool connected_ = false;
  bool anchored_ = false;
  ProcessAnchorInfo anchor_;

  std::atomic<bool> debugging_{false};
  /** 正阻塞在首停/命中闸（已是 Paused）。 */
  std::atomic<bool> atGate_{false};
  /** DebugRunning 下 ThreaderPauseProcess 软暂停。 */
  std::atomic<bool> softPaused_{false};
  /** D55：本会话由 InitDebugW 创建（非 Attach）。 */
  std::atomic<bool> initSession_{false};
  /** 结束时是否倾向目标仍活（detach=true / stop=false）。 */
  std::atomic<bool> preferAliveOnEnd_{true};
  std::mutex gateMu_;
  std::condition_variable gateCv_;
  GateAction gateAction_ = GateAction::None;
  quint32 debugPid_ = 0;
  QString initPath_;

  mutable std::mutex userBpMu_;
  std::vector<UserBp> userBps_;
  std::vector<UserHwBp> userHwBps_;
  std::vector<UserMemBp> userMemBps_;

  std::atomic<bool> traceOn_{false};
  mutable std::mutex traceMu_;
  QStringList traceLog_;
  static constexpr int kMaxTraceRows = 2000;

  /** D95 ★B：Path ticnd 自动 StepOver 剩余次数。 */
  std::atomic<int> pathAutoSteps_{0};

  /** D72：视图线程（0=跟随 Titan 当前调试线程）。 */
  mutable std::atomic<quint32> viewThreadId_{0};
};
