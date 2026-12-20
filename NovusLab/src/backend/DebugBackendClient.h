#pragma once

#include "platform/ProcessAnchor.h"

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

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
  /**
   * G-CPU-RUN：闸上跑到 addr。该址已有 Soft/HW 则沿用、不删。
   * 否则临时 SetBPX，不进断点列表；下次停住时卸掉。失败不继续。
   */
  bool armRunTo(quint64 addr, QString* errorOut, int landingKind = 1);
  /** G-CPU-OUT：闸上步出到当前帧返回地址。失败不继续。 */
  bool armStepOut(QString* errorOut);
  /** 本次停住落点文案。空=不是这次跑到/步出。读一次即清。 */
  QString takeRunToLandingLine();
  /** 当前调试目标 pid（Attach/Init 成功后有效）。 */
  quint32 debugPid() const { return debugPid_; }
  bool isInitSession() const { return initSession_.load(); }
  /** I2.1：调试中暂停。已闸停或已软暂停则刷新当前指令画面。失败返回 false。 */
  bool pauseDebug();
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
  /** G-BP-LOG：同址 Soft 引擎断，命中只记次数并写底栏，不进停闸。 */
  void setUserLogBreakpoint(quint64 addr);
  bool isEnabledLogBreakpoint(quint64 addr) const;
  /** G-BP-MSG：该址是日志断点（含已禁用）。Soft 返回 false。 */
  bool isLogBreakpoint(quint64 addr) const;
  /** 空串表示命中时仍用默认底栏行。非日志断点返回空。 */
  QString userLogBreakpointMessage(quint64 addr) const;
  /** 只写日志断点。空句清空留言。非日志断点发 breakpointFailed。 */
  void setUserLogBreakpointMessage(quint64 addr, const QString& message);
  quint32 userBreakpointHitCount(quint64 addr) const;
  /** G-BP-ZERO：只把这一条日志断点的次数清成 0。不是日志断点则失败。 */
  bool clearLogBreakpointHitCount(quint64 addr, QString* errorOut = nullptr);
  /** R-521/522：Soft 启停（禁用卸 Titan 留表；启用重挂）。 */
  void setUserBreakpointEnabled(quint64 addr, bool enabled);
  bool userBreakpointEnabled(quint64 addr) const;
  /** R-601～604：HW 启停（卸 DR 留表 / 重挂）。 */
  void setUserHardwareBreakpointEnabled(quint64 addr, bool enabled);
  /** R-603～604：Mem 启停（卸内存断留表 / 重挂）。 */
  void setUserMemoryBreakpointEnabled(quint64 base, bool enabled);
  /** Soft→HW→Mem：对址启停；找不到则 breakpointFailed。 */
  void setAnyUserBreakpointEnabled(quint64 addr, bool enabled);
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
  /**
   * 【NovusDbg】对齐：读/访问 HW（UE_HARDWARE_READWRITE + size 1/2/4/8）；与执行/写共 4 槽。
   * 须在 public（勿进 slots）：嵌套 struct 会让 moc 报 Not a signal or slot。
   */
  void setUserHardwareAccessBreakpoint(quint64 addr, quint32 sizeBytes = 1);

  /**
   * G-BP-CHANCE：异常一次/二次机会。
   * 只勾一次 → 仅 dwFirstChance≠0 停；只勾二次 → 仅二次停；都勾 → 两边停。
   */
  struct ExceptionBreakMode {
    bool firstChance = false;
    bool secondChance = false;
    bool any() const { return firstChance || secondChance; }
  };

  /**
   * 【NovusDbg】调试事件 / 入口·TLS / 异常过滤子集。
   * 系统首停始终开；入口·TLS 在首停时下单次 Soft（仅本会话 Init 有意义）。
   */
  struct DebugEventBreakOptions {
    bool dllLoad = false;
    bool dllUnload = false;
    bool threadCreate = false;
    bool threadExit = false;
    bool outputDebugString = false;
    bool entryPoint = false;
    bool tlsCallbacks = false;
    ExceptionBreakMode accessViolation;
    ExceptionBreakMode illegalInstruction;
    ExceptionBreakMode intDivideByZero;
    ExceptionBreakMode privilegedInstruction;
    ExceptionBreakMode pageGuard;
    ExceptionBreakMode unhandledException;
    ExceptionBreakMode everythingElse;
    /**
     * G-BP-EXCEPT / G-BP-XCEPT-TABLE / G-BP-XCEPT-NOTE：自定义异常码表（最多 8）。
     * customException 总开关；entries 非空优先；单码字段与表首项同步（兼容旧切片）。
     * customChance：表命中后按一次/二次过滤；note 可选短备注（命中底栏带上）。
     */
    struct CustomExceptionEntry {
      quint32 code = 0;
      QString note;
    };
    bool customException = false;
    ExceptionBreakMode customChance;  // 开表时默认建议都勾
    quint32 customExceptionCode = 0;
    QVector<quint32> customExceptionCodes;  // 与 entries 同步（兼容）
    QVector<CustomExceptionEntry> customExceptionEntries;
  };
  void setDebugEventBreakOptions(const DebugEventBreakOptions& opt);
  DebugEventBreakOptions debugEventBreakOptions() const;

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
  /**
   * FB-Graph L1：函数窗基本块表（Fn3/.pdata/符号边界）。
   * blockLines 与 blockEntries 对齐；双击跟 entry。
   */
  bool buildFunctionCfgBlocks(quint64 addrHint, QStringList* blockLines,
                              QVector<quint64>* blockEntries, QString* headerOut,
                              QString* errorOut = nullptr) const;
  /**
   * 伪代码窗：优先 Ghidra 活内存反编译（NOVUSLAB_HAS_GHIDRA_DECOMP）；
   * 失败则 CFG→C++ 草稿回落（cmp+jcc→if；call 形参提示；PDB 原型抬头）。
   */
  bool buildFunctionPseudocode(quint64 addrHint, QString* textOut,
                               QString* errorOut = nullptr) const;
  /** D64 ★F：dbghelp 行号/源文件（无 PDB 则诚实说明）。 */
  QString buildSourceHint() const;
  /** FB-Source L1：源提示 + 可跟跳 CIP（无 PDB 仍给 CIP）。 */
  bool buildSourceFollow(QString* textOut, quint64* cipOut, QString* errorOut = nullptr) const;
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
  /**
   * FB-CallStack L1 + G-CALL-ARGS / G-CALL-NAMED：帧行 + PC 对齐（双击跟跳）；
   * 行尾「参 …」最多 4 字；有 PDB 形参名时写成 名=值。
   */
  bool buildCallStackFrames(QStringList* frameLines, QVector<quint64>* pcs,
                            QString* errorOut = nullptr, quint64* firstReturn = nullptr,
                            quint32 walkTid = 0) const;
  /** D68 ★A：【NovusDbg】N-08 Memory map 子集（VirtualQueryEx）。 */
  QStringList buildMemoryMapRows() const;
  /**
   * D68 ★B：【NovusDbg】N-16 Dump 子集（MemoryReadSafe 十六进制）。
   * @param addr 起点；0 则用当前 CIP。
   * @param byteCount 读取字节数（默认 256）。
   */
  /**
   * N-16 Dump。
   * @param withAsciiRuns R-531：附加 `; ascii: "…"` 串旁注。
   * @param withUtf16Runs R-841：附加 `; u16: "…"` 串旁注。
   */
  QString buildMemoryDump(quint64 addr = 0, quint32 byteCount = 256,
                          bool withAsciiRuns = true, bool withUtf16Runs = false) const;
  /** G-MEM-PTR：调试中 32 位进程为 4，其余为 8。未调试按 8。 */
  int pointerBytes() const;
  /** R-851：清选中 Soft/HW/Mem 的 hitCount；返回清了几条。 */
  int clearHitCountsForAddresses(const QVector<quint64>& addrs);
  /**
   * D96 ★A：Dump 写回（MemoryWriteSafe）。
   * @param data 原始字节；上限 4096。
   */
  bool writeMemoryBytes(quint64 addr, const QByteArray& data, QString* errorOut = nullptr);
  /** 读目标进程字节（上限 4096）。 */
  bool readMemoryBytes(quint64 addr, int nbytes, QByteArray* out, QString* errorOut = nullptr) const;
  /**
   * Ghidra LoadImage 钩：按页读；失败页保持 0。无 4KiB 上限。
   * @return 至少读到 1 字节为 true；全失败仍写零缓冲并返回 false。
   */
  bool readMemoryFill(quint64 addr, int nbytes, QByteArray* out, QString* errorOut = nullptr) const;
  /** 只读/RX/X 已提交区，inclusive [first,last]；供 Ghidra getReadonly。 */
  int enumerateReadonlyRanges(QVector<QPair<quint64, quint64>>* out) const;
  /** 会话标签优先，否则 PDB/符号 → 适合当 C 标识符的名字（可空）。 */
  QString cIdentifierAt(quint64 addr) const;
  /**
   * R-501：写回并记可回滚补丁（先读原字节）。
   * @param note 日志短注（如 asm/nop/hex）
   */
  bool writePatchedBytes(quint64 addr, const QByteArray& data, const QString& note,
                         QString* errorOut = nullptr);
  /** 当前 CIP（未调试则 0；可随 D72 视图线程）。 */
  quint64 currentCip() const;
  /** D72：当前视图线程 CSP（栈顶）；0=失败。 */
  quint64 currentCsp() const;
  /** R-911：当前视图线程 RAX（x86=EAX）；0=失败。 */
  quint64 currentRax() const;
  /** R-971：当前视图线程 RBX（x86=EBX）；0=失败。 */
  quint64 currentRbx() const;
  /** R-1051：当前视图线程 RCX（x86=ECX）；0=失败。 */
  quint64 currentRcx() const;
  /** R-1131：当前视图线程 RDX（x86=EDX）；0=失败。 */
  quint64 currentRdx() const;
  /** R-1211：当前视图线程 RSI（x86=ESI）；0=失败。 */
  quint64 currentRsi() const;
  /** R-1221：当前视图线程 RDI（x86=EDI）；0=失败。 */
  quint64 currentRdi() const;
  /** R-1291：当前视图线程 RBP（x86=EBP）；0=失败。 */
  quint64 currentRbp() const;
  /** R-1301：当前视图线程 R8（仅 x64；x86=0）。 */
  quint64 currentR8() const;
  /** R-1371：当前视图线程 R9（仅 x64；x86=0）。 */
  quint64 currentR9() const;
  /** R-1381：当前视图线程 R10（仅 x64；x86=0）。 */
  quint64 currentR10() const;
  /** R-1451：当前视图线程 R11（仅 x64；x86=0）。 */
  quint64 currentR11() const;
  /** R-1461：当前视图线程 R12（仅 x64；x86=0）。 */
  quint64 currentR12() const;
  /** R-1521：当前视图线程 R13（仅 x64；x86=0）。 */
  quint64 currentR13() const;
  /** R-1531：当前视图线程 R14（仅 x64；x86=0）。 */
  quint64 currentR14() const;
  /** R-1541：当前视图线程 R15（仅 x64；x86=0）。 */
  quint64 currentR15() const;
  /** D72 ★A：切换视图线程；成功则填 disasm/regs。 */
  bool selectViewThread(quint32 tid, QStringList* disasmOut, QString* regsOut, QString* errorOut);
  quint32 viewThreadId() const { return viewThreadId_.load(); }
  /** D74 ★A：挂起/恢复目标线程（非调试引擎线程时更安全）。 */
  bool suspendThreadById(quint32 tid, QString* errorOut);
  bool resumeThreadById(quint32 tid, QString* errorOut);
  /** R-701：挂起/恢复本 pid 全部非引擎线程；返回成功数，skippedEngine/fail 可空。 */
  int suspendAllNonEngineThreads(int* skippedEngineOut, int* failOut, QString* lastErrorOut);
  int resumeAllNonEngineThreads(int* skippedEngineOut, int* failOut, QString* lastErrorOut);
  /** R-641：改目标线程优先级（THREAD_PRIORITY_*）。 */
  bool setThreadPriorityById(quint32 tid, int priority, QString* errorOut);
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
   * name：rax/eax · rip/eip · rflags（大小写不敏感）；成功后刷新停住快照。
   */
  bool setRegisterValue(const QString& name, quint64 value, QString* errorOut = nullptr);
  /**
   * R-651：闸上切换 FLAGS 位（CF/PF/AF/ZF/SF/DF/OF；可选 TF/IF）。
   * on=true 置位，false 清位。
   */
  bool setFlagBit(const QString& bitName, bool on, QString* errorOut = nullptr);
  /** R-661：改选中映射区保护（VirtualProtectEx）；prot 为 PAGE_*。 */
  bool changeMemoryProtect(quint64 base, quint64 size, quint32 prot, QString* errorOut = nullptr);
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
   * scopeKind: 0=模块 1=可执行段 2=自选 3=当前页 4=用户模块 5=系统模块 6=当前函数。
   * incomingLines: "0xFROM\\t助记符"；间接出边行可带 \\tindirect。
   */
  /** matchMode: 0=代码入边 1=数据引用 2=字符串(strref) 3=裸指针(对齐指针宽字节==target)。 */
  bool findXrefsTo(quint64 target, int scopeKind, quint64 customStart, quint64 customSize,
                   QStringList* incomingLines, QStringList* outgoingLines, QString* scopeLabel,
                   QString* errorOut = nullptr, int matchMode = 0) const;
  /**
   * 找引用异步：工人线程跑 findXrefsTo，完成发 xrefFindFinished。
   * 已有 xref 任务在跑 → false（不发信号）。UI 用 isXrefJobBusy / 页内 xrefBusy_ 作 loading。
   */
  bool startFindXrefsTo(quint64 target, int scopeKind, quint64 customStart, quint64 customSize,
                        int matchMode = 0);
  /**
   * L1+X1：分析当前模块 — .pdata→会话函数表 + 模块内代码入边→会话 xref 缓存。
   * addrInModule: 选中行定位映像；PE32 无 .pdata 时函数表失败（xref 仍可试扫可执行映像）。
   */
  bool analyzeModuleFunctions(quint64 addrInModule, int* addedOut, int* tableSizeOut,
                              QString* moduleLabelOut, QString* errorOut = nullptr,
                              int* xrefEdgesOut = nullptr);
  /** 分析模块异步：工人线程跑 analyzeModuleFunctions，完成发 analyzeModuleFinished。 */
  bool startAnalyzeModuleFunctions(quint64 addrInModule);
  /** 找引用 / 分析模块工人是否在跑（loading）。 */
  bool isXrefJobBusy() const { return xrefJobBusy_.load(); }
  int sessionFunctionCount() const;
  bool sessionFunctionGet(quint64 addr, quint64* start, quint64* end) const;
  void sessionFunctionAdd(quint64 start, quint64 end) const;
  /** 址是否正好等于某会话函数的开区间结尾（跟到结尾落点）。 */
  bool sessionFunctionIsExclusiveEnd(quint64 addr) const;
  /**
   * 分析当前函数：按选中址解析边界（会话表 / .pdata / 符号）→ 写入会话函数表。
   * 成功时 startOut/endOut 为 [start, end)。
   */
  bool analyzeFunctionAt(quint64 addr, quint64* startOut = nullptr, quint64* endOut = nullptr,
                         QString* howOut = nullptr, QString* errorOut = nullptr);
  int sessionXrefEdgeCount() const;
  /** FB-Graph：CFG 文本（导出/复制用；失败回退 CIP 草图）。 */
  QString buildFunctionCfgText(quint64 addrHint = 0) const;
  /** FB-Stack L1：CSP 起指针槽（行+址）。base 非 0 时从该栈址起读，不改当前 CSP。 */
  bool buildStackSlotRows(QStringList* rows, QVector<quint64>* addrs,
                          QString* errorOut = nullptr, quint64 base = 0) const;
  /** 会话笔记 / 书签 / 标签 / 最近跟跳。笔记可按目标映像落盘（G-CPU-COLS）。 */
  void sessionNoteSet(quint64 addr, const QString& text);
  QString sessionNoteGet(quint64 addr) const;
  QStringList sessionNoteRows() const;
  /** 按当前调试目标路径加载/保存备注 JSON（无目标则 no-op）。 */
  void loadPersistedNotesForTarget(const QString& targetPath);
  void savePersistedNotesForTarget(const QString& targetPath) const;
  void sessionBookmarkToggle(quint64 addr);
  /** G-BM-DROP：从书签表去掉这一址。没有这条就返回 false。 */
  bool sessionBookmarkDrop(quint64 addr);
  QStringList sessionBookmarkRows() const;
  bool sessionBookmarkHas(quint64 addr) const;
  void sessionLabelSet(quint64 addr, const QString& label);
  QStringList sessionLabelRows() const;
  void recentGotoPush(quint64 addr);
  /** G-RECENT-DROP：从最近跟跳里去掉这一址。没有这条就返回 false。 */
  bool recentGotoDrop(quint64 addr);
  QStringList recentGotoRows() const;
  void clearSessionAnnotations();
  /** 会话监视址。 */
  void sessionWatchAdd(quint64 addr);
  void sessionWatchRemove(quint64 addr);
  QStringList sessionWatchRows() const;
  /** 注解 JSON 导导入（不落盘引擎；文件由 UI 选）。 */
  QString sessionAnnotationsToJson() const;
  bool sessionAnnotationsFromJson(const QString& json, QString* errorOut = nullptr);
  /** 工具批：返回行；addrs 可空（无跟跳）。moduleBase=0→CIP 所在模块。 */
  bool toolModuleBaseForTip(quint64 tip, quint64* baseOut, quint64* sizeOut,
                            QString* errorOut = nullptr) const;
  bool buildSehRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                    QString* errorOut = nullptr) const;

public:
  /** tip 落在的 .pdata 函数范围 + 可选异常 handler（用起来主目标）。
   * 须在 public（勿进 slots）：嵌套 struct 会让 moc 报 Not a signal or slot。 */
  struct SehCoveringInfo {
    bool found = false;
    quint64 begin = 0;
    quint64 end = 0;
    quint64 handler = 0;     // 0=无 EHANDLER/UHANDLER
    quint64 unwindInfo = 0;  // VA；0=未知
    QString summary;
  };
  bool resolveSehCovering(quint64 tip, SehCoveringInfo* out, QString* errorOut = nullptr) const;
  /** 最近一次 EXCEPTION_DEBUG_EVENT（闸停排障用）。 */
  quint64 lastExceptionAddress() const { return lastExceptionAddress_.load(); }
  quint32 lastExceptionCode() const { return lastExceptionCode_.load(); }
  bool lastExceptionFirstChance() const { return lastExceptionFirstChance_.load(); }
  QString lastExceptionBrief() const;
  bool buildSectionRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                        QString* errorOut = nullptr) const;
  bool buildEntryAddr(quint64 tip, quint64* entryOut, QString* labelOut,
                      QString* errorOut = nullptr) const;
  /** G-MOD-ENTRY：选中模块基址 → PE64 AddressOfEntryPoint 的 VA。RVA 为 0 或读不到则失败。 */
  bool moduleEntryVa(quint64 moduleBase, quint64* entryOut, QString* errorOut = nullptr) const;
  bool buildImportRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                       QString* errorOut = nullptr) const;
  bool buildStringRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                       QString* errorOut = nullptr) const;
  bool buildTlsCallbackRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                            QString* errorOut = nullptr) const;
  bool buildRelocHeadRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                          QString* errorOut = nullptr) const;
  bool buildDebugDirRows(quint64 tip, QStringList* rows, QString* errorOut = nullptr) const;
  QString buildPeSummary(quint64 tip, QString* errorOut = nullptr) const;
  bool buildThreadCipRows(QStringList* rows, QVector<quint64>* addrs,
                          QString* errorOut = nullptr) const;
  QString buildAntiDebugHint(QString* errorOut = nullptr) const;
  bool searchHexInModule(quint64 tip, const QByteArray& needle, QStringList* rows,
                         QVector<quint64>* addrs, QString* errorOut = nullptr) const;
  bool readInsnBytesHex(quint64 addr, QString* hexOut, QString* errorOut = nullptr) const;
  bool fillMemoryByte(quint64 addr, quint8 value, int count, QString* errorOut = nullptr);
  QString modulePathForTip(quint64 tip, QString* errorOut = nullptr) const;
  /** 批50：迷你汇编 / U16 串 / VA-RVA / 保护 / 比内存 / 符号 / 补丁日志。 */
  bool assembleMini(const QString& text, QByteArray* out, QString* errorOut = nullptr) const;
  /** R-352～R-355：迷你汇编/hex → 字节；slotLen>0 时短填 NOP、超长拒绝。 */
  bool prepareAssemblePatch(const QString& text, int slotLen, QByteArray* out, QString* previewHex,
                            QString* errorOut = nullptr) const;
  /** R-441～R-448：从反汇行抽助记符 → 迷你释义；未知诚实未收录。 */
  static QString mnemonicHelpForDisasmLine(const QString& disasmLine);
  /** R-446：寄存器帮助短文。 */
  static QString registerHelpBrief();
  /**
   * 选中反汇址 → Zydis RegInfo/FlagInfo：面板读/写寄存器名（含 CF/ZF 等位，不只整颗 RFLAGS）。
   * 数值仍是闸停快照；本接口只给涉及标记，不伪造历史值。
   */
  bool analyzeInsnRegAccess(quint64 addr, QString* insnOut, QStringList* readsOut,
                            QStringList* writesOut, QString* errorOut = nullptr) const;
  bool buildUtf16StringRows(quint64 tip, QStringList* rows, QVector<quint64>* addrs,
                            QString* errorOut = nullptr) const;
  bool vaRvaConvert(quint64 tip, quint64 input, bool inputIsVa, quint64* out,
                    QString* errorOut = nullptr) const;
  QString queryProtectAt(quint64 addr, QString* errorOut = nullptr) const;
  bool compareMemory(quint64 a, quint64 b, int nbytes, QString* reportOut,
                     QString* errorOut = nullptr) const;
  bool saveMemoryRegion(quint64 addr, int nbytes, const QString& path,
                        QString* errorOut = nullptr) const;
  bool loadMemoryRegion(quint64 addr, const QString& path, QString* errorOut = nullptr);
  bool readUtf16At(quint64 addr, QString* textOut, QString* errorOut = nullptr) const;
  bool resolveSymbolName(const QString& name, quint64* addrOut, QString* errorOut = nullptr) const;
  QString peTimeDateStamp(quint64 tip, QString* errorOut = nullptr) const;
  QString peChecksumField(quint64 tip, QString* errorOut = nullptr) const;
  void sessionPatchLogAppend(const QString& line);
  QStringList sessionPatchLogRows() const;
  /** R-503：按日志行下标回滚（写回 was 字节）。 */
  bool sessionPatchRollbackAt(int index, QString* errorOut = nullptr);
  bool sessionPatchCanRollbackAt(int index) const;
  /** 最近一条可回滚补丁下标（同址取最新）；无则 -1。 */
  int sessionPatchLatestRollbackIndexAt(quint64 addr) const;
  /** 读栈顶返回址（ret 跟调用方）；codeBits 跟闸停。 */
  bool peekStackReturnAddress(quint64* out, QString* errorOut = nullptr) const;
  /** 批75：句柄计数 / TCP / 特权 / PE 字段 / 函数内 call·ret / PEB。 */
  bool processHandleCount(quint32* countOut, QString* errorOut = nullptr) const;
  /** 真读 PEB→Ldr→InLoadOrderModuleList（x64/x86 偏移分支）。 */
  bool buildLdrModuleRows(QStringList* rows, QString* errorOut = nullptr) const;
  /** 真读指定 TID 的 TEB 关键字段。tid=0 → 当前查看/引擎线程。 */
  bool buildTebViewRows(quint32 tid, QStringList* rows, QString* errorOut = nullptr) const;
  /** 当前调试进程句柄按 ObjectTypeIndex 汇总。 */
  bool buildHandleTypeSummaryRows(QStringList* rows, QString* errorOut = nullptr) const;
  /** Trace 行格式化：withModule / withRaw。 */
  QStringList traceRowsFormatted(bool withModule, bool withRaw) const;
  /** 给反汇编行追加模块/符号旁注（就地改 rows）。 */
  void annotateDisasmLines(QStringList* rows, quint64 preferCip = 0) const;
  /** ObjectTypeIndex → 常见类型名（未知则 type#N）。 */
  static QString handleObjectTypeName(int typeIndex);
  /** DuplicateHandle + NtQueryObject(ObjectTypeInformation) 解析类型名。 */
  QString resolveHandleTypeNameLive(quint32 handleValue) const;
  /** 本 PID TCP + UDP（v4/v6）；行标 [v4]/[v6]/[udp-v4]/[udp-v6]。 */
  bool buildTcpRowsForDebugPid(QStringList* rows, QString* errorOut = nullptr) const;
  bool buildPrivilegeRows(QStringList* rows, QString* errorOut = nullptr) const;
  QString peHeaderField(quint64 tip, const QString& which, QString* errorOut = nullptr) const;
  bool findBranchInFunction(quint64 tip, bool calls, QStringList* rows, QVector<quint64>* addrs,
                            QString* errorOut = nullptr) const;
  bool readPointerAt(quint64 addr, quint64* valueOut, QString* errorOut = nullptr) const;
  quint64 pebAddress(QString* errorOut = nullptr) const;
  /** 断点条件同款求值：1 真 / 0 假 / -1 失败。 */
  int evalConditionExpr(const QString& expr) const;
  /** D116 ★A：当前寄存器快照文本（未调试则空）。 */
  QString currentRegsText() const;
  /** 批100：条件断点 / Trace+模块 / 符号短标。 */
  QStringList breakpointRowsWithCondition() const;
  QString conditionAtAddress(quint64 addr) const;
  QStringList hardwareBreakpointRows() const;
  QString moduleShortLabel(quint64 addr) const;
  QStringList traceRowsWithModule() const;
  /** 批125：条件校验 / Soft·Mem 分列 / 批量写条件。 */
  QStringList softBreakpointRows() const;
  QStringList memoryBreakpointRows() const;
  QStringList validateBreakpointConditions() const;
  int clearAllBreakpointConditions();
  int applyConditionToAllSoft(const QString& expression);
  /** 对给定地址批量写 breakCondition（Soft/HW/Mem）。 */
  int applyConditionToAddresses(const QVector<quint64>& addrs, const QString& expression);
  /** 从文本导入条件：每行 0xADDR|expr 或导出行格式。返回成功条数。 */
  int importBreakpointConditionsFromText(const QString& text);
  /** Soft/HW/Mem 命中进闸时 +1，并排队刷新列表。 */
  void noteUserBreakpointHit(quint64 addr);
  /**
   * G-SYM-PDB：符号树扁平行。优先 PDB（SymEnumSymbols），无则回落 PE 导出。
   * @param exportsPerMod 每模块最多子项（PDB 与导出共用上限）。
   */
  QStringList symbolTreeText(int exportsPerMod = 8) const;
  /** PDB/符号搜索路径（SymSetSearchPath；空=系统默认）。 */
  void setPdbSearchPath(const QString& path);
  QString pdbSearchPath() const { return pdbSearchPath_; }
  /** CIP/任意地址 → 符号名（需 dbghelp；失败空串）。 */
  QString symbolNameFromAddress(quint64 addr) const;
  /**
   * 地址 → 简短函数原型旁注（需 PDB 类型；失败空串）。
   * 例：CreateFileW(LPCWSTR, DWORD, …) ；无类型则退回空（仍可用符号名旁注）。
   */
  QString functionPrototypeAt(quint64 addr) const;
  /** 地址落在映像内时返回模块短名（如 ntdll.dll）；失败空串。R-751。 */
  QString moduleShortNameFromAddress(quint64 addr) const;
  /** 句柄类型名 → 短说明（未知则 type#N / 原文）。R-801。 */
  static QString handleTypeBriefExplain(const QString& typeLabel);

signals:
  void connectedChanged(bool on);
  void anchored(const ProcessAnchorInfo& info);
  void anchorFailed(const QString& reason);
  void debugStarted();
  /** D55：InitDebugW 已成功，进程已创建（DebugLoop 前）。 */
  void debugProcessReady(quint32 pid, const QString& path);
  /** cip：这一停的指令指针（UI 直接标 ▶，不单靠 regs 文本解析）。 */
  void debugStopped(const QStringList& disasmLines, const QString& regsText, const QString& reason,
                    quint64 cip = 0);
  void debugContinued();
  void debugEnded(bool targetAlive);
  void debugFailed(const QString& reason);
  void log(const QString& line);
  void breakpointsChanged(const QStringList& rows);
  void breakpointFailed(const QString& reason);
  /** 找引用异步完成（ok=false 时 error 有说明；列表可能仍带部分行）。 */
  void xrefFindFinished(bool ok, quint64 target, int matchMode, const QStringList& incoming,
                        const QStringList& outgoing, const QString& scope, const QString& error);
  /** 分析模块异步完成。 */
  void analyzeModuleFinished(bool ok, int added, int tableSize, int xrefEdges,
                             const QString& moduleLabel, const QString& error);

private:
  enum class GateAction { None, Continue, StepOver, StepInto, Detach, Stop };

  static void onAttachCallback();
  static void onStepOverCallback();
  static void onStepIntoCallback();
  static void onUserBpCallback();
  static void onUserHwBpCallback(const void* exceptionAddress);
  static void onUserMemBpCallback(const void* accessAddress);
  static void onSystemBreakpoint(const void* exceptionData);
  static void onAnyDebugEvent(const void* debugEvent);  // G-BP-CHANCE：记 dwFirstChance
  static void onDebugEventLoadDll(const void* exceptionData);
  static void onDebugEventUnloadDll(const void* exceptionData);
  static void onDebugEventCreateThread(const void* exceptionData);
  static void onDebugEventExitThread(const void* exceptionData);
  static void onDebugEventOutputDebugString(const void* exceptionData);
  static void onEntryBreakpoint();
  static void onTlsBreakpoint();
  static void onExceptionAccessViolation(const void* exceptionData);
  static void onExceptionIllegalInstruction(const void* exceptionData);
  static void onExceptionIntDivideByZero(const void* exceptionData);
  static void onExceptionPrivilegedInstruction(const void* exceptionData);
  static void onExceptionPageGuard(const void* exceptionData);
  static void onExceptionUnhandled(const void* exceptionData);
  static void onExceptionEverythingElse(const void* exceptionData);
  static void onExceptionCustomCode(const void* exceptionData);
  void applyDebugEventHandlers();
  void clearDebugEventHandlers();
  /** 首停时：按选项给主模块入口 / TLS 回调下单次 Soft。 */
  void installEntryTlsBreaksIfNeeded();
  void handleAttachOnWorker();
  /** 工人线程：快照 + 等闸 + 派发（Continue / StepOver / StepInto / Detach / Stop）。 */
  void enterStopGate(const QString& reasonTag);
  void dispatchGateAction(GateAction action);
  void requestGate(GateAction action);
  void clearSoftPauseIfNeeded();
  void emitStoppedSnapshotFromProcess();
  void consumeRunToLanding(quint64 cip);
  void discardRunTo();
  void emitBreakpointsChanged();
  void finishDebugWorker(bool ok, bool targetAliveHint);
  /** G-THR-STEP：步进/步过前把 Titan 当前事件线程切到视图 TID，并临时挂起其它线程。 */
  void prepareStepOnViewThread();
  /** 解开 prepareStep 挂起的线程（Continue / 下次闸停前）。 */
  void thawStepFrozenThreads();
  QStringList buildDisasm(quintptr hProcess, quint64 cip) const;
  QString buildRegs(quintptr hThread) const;
  /** 工人线程：求值 breakCondition；true=应进闸。 */
  bool shouldStopOnUserBp(quint64 addr) const;
  bool shouldStopOnCondition(const QString& cond) const;

  struct UserBp {
    quint64 addr = 0;
    QString condition;  // empty = always break
    quint32 hitCount = 0;
    bool enabled = true;  // R-521：false=表在、Titan 已卸
    bool logOnly = false;  // G-BP-LOG：命中不闸停
    QString logMessage;    // G-BP-MSG：空=默认命中行
  };
  enum class HwKind { Execute, Write, Access };
  struct UserHwBp {
    quint64 addr = 0;
    quint32 drIndex = 0;  // Titan UE_DR0..UE_DR3
    HwKind kind = HwKind::Execute;
    quint32 sizeBytes = 1;  // 写/访问 1/2/4/8；执行型固定 1
    QString condition;
    quint32 hitCount = 0;
    bool enabled = true;  // R-601：false=表在、DR 已卸
  };
  struct UserMemBp {
    quint64 base = 0;
    quint64 size = 0;
    MemKind kind = MemKind::Write;
    QString condition;
    quint32 hitCount = 0;
    bool enabled = true;  // R-603：false=表在、MemBP 已卸
  };

  bool connected_ = false;
  bool anchored_ = false;
  ProcessAnchorInfo anchor_;

  std::atomic<bool> debugging_{false};
  /** 正阻塞在首停/命中闸（已是 Paused）。 */
  std::atomic<bool> atGate_{false};
  /** DebugRunning 下 ThreaderPauseProcess 软暂停。 */
  std::atomic<bool> softPaused_{false};
  std::atomic<quint64> runToAddr_{0};
  std::atomic<bool> runToTemp_{false};
  std::atomic<bool> runToLanded_{false};
  std::atomic<int> runToKind_{0};  // 1=已停在这一行  2=已步出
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

  mutable std::mutex eventBreakMu_;
  DebugEventBreakOptions eventBreak_{};
  /** G-BP-CHANCE：最近一次 EXCEPTION_DEBUG_EVENT 的 dwFirstChance（chDebugEvent 写入）。 */
  std::atomic<bool> lastExceptionFirstChance_{true};
  std::atomic<quint64> lastExceptionAddress_{0};
  std::atomic<quint32> lastExceptionCode_{0};

  /** PDB/符号搜索路径（SymSetSearchPath；空=系统默认）。 */
  QString pdbSearchPath_;

  std::atomic<bool> traceOn_{false};
  mutable std::mutex traceMu_;
  QStringList traceLog_;
  static constexpr int kMaxTraceRows = 2000;

  /** D95 ★B：Path ticnd 自动 StepOver 剩余次数。 */
  std::atomic<int> pathAutoSteps_{0};

  /** D72：视图线程（0=跟随 Titan 当前调试线程）。 */
  mutable std::atomic<quint32> viewThreadId_{0};
  /** G-THR-STEP：为「步进跟视图线程」临时挂起的 TID（不含视图本身）。 */
  std::mutex stepFreezeMu_;
  QVector<quint32> stepFreezeTids_;

  /** Fn3 / D10 子集：会话函数表（非完整 N-26 落盘分析库）。 */
  struct SessionFunc {
    quint64 start = 0;
    quint64 end = 0;
  };
  mutable std::mutex sessionFuncMu_;
  mutable std::vector<SessionFunc> sessionFuncs_;
  /** X1：会话 xref（代码入边）；仅覆盖最近一次「分析当前模块」的映像。 */
  mutable quint64 sessionXrefModBase_{0};
  mutable quint64 sessionXrefModSize_{0};
  mutable QHash<quint64, QStringList> sessionXrefIncoming_;
  mutable int sessionXrefEdges_{0};
  /** 找引用 / 分析模块工人互斥（与页内 xrefBusy_ 双闸）。 */
  std::atomic<bool> xrefJobBusy_{false};
  mutable std::mutex sessionAnnoMu_;
  mutable QHash<quint64, QString> sessionNotes_;
  mutable QHash<quint64, QString> sessionLabels_;
  mutable QVector<quint64> sessionBookmarks_;
  mutable QVector<quint64> recentGotos_;
  mutable QVector<quint64> sessionWatches_;
  struct SessionPatchRec {
    QString line;
    quint64 addr = 0;
    QByteArray before;
    QByteArray after;
    bool rolled = false;
  };
  mutable QVector<SessionPatchRec> sessionPatches_;
  void clearSessionFunctions();
  bool resolveFunctionBoundsRemote(quintptr hProcess, quint64 addr, quint64* start, quint64* end,
                                   QString* howOut) const;
  int fillSessionCodeXrefs(quintptr hProcess, quint64 moduleBase, quint64 moduleSize);
};
