#pragma once

#include <functional>

#include <QList>
#include <QPair>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QByteArray>
#include <QVector>
#include <QPoint>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDockWidget;
class IdeSideRail;
class QLabel;
class QLineEdit;
class QListWidget;
class QMenu;
class QPlainTextEdit;
class QPushButton;
class QScrollBar;
class QTabBar;
class QTabWidget;
class QTableWidget;
class QSplitter;
class QVBoxLayout;
class QTreeWidget;
class QTreeWidgetItem;

/** 模式 A：调试子集；D54 Soft；D58/59/63 HW；D60/62 Mem。 */
class DebugModePage : public QWidget {
  Q_OBJECT
public:
  explicit DebugModePage(QWidget* parent = nullptr);

  /** 「这一停」Tab：栈 / 线程 / 模块 / 引用 / 其余 */
  static constexpr int kStopTabStack = 0;
  static constexpr int kStopTabThreads = 1;
  static constexpr int kStopTabModules = 2;
  static constexpr int kStopTabXref = 3;
  static constexpr int kStopTabExtra = 4;
  int stopContextTabIndex() const;

  void setAttached(bool attached);
  /** G-NAV-PANEL / G-NAV-TREE：滚到反汇上方常驻跟跳树并聚焦。 */
  void focusNavHistoryPanel();
  void showDisconnectedReadonly(bool on);
  void setEnterDebugEnabled(bool on);
  /**
   * 闸停刷反汇。resetNavHistory=true：切线程等重开跟跳栈。
   * false（默认）：步进/断点停保留栈，并把上一 CIP 记成来处（G-CPU-STEFROM）。
   */
  void setStoppedSnapshot(const QStringList& disasmLines, const QString& regsText,
                          bool resetNavHistory = false, quint64 explicitCip = 0);
  /** FB-CPU：换反汇窗（不复位跟跳栈；跳转/←→ 用）。 */
  /** focusAddr≠0：视图跳转选中并标「◇」这一行（可与 CIP ▶ 并存）。 */
  /** explicitCip≠0：强制用该址标 ▶（regs 解析失败或「回到 CIP」时用）。 */
  void applyDisasmView(const QStringList& disasmLines, const QString& regsText,
                       quint64 focusAddr = 0, quint64 explicitCip = 0);
  /**
   * 选中反汇行的寄存器涉及标记（读/写高亮）；数值仍为闸停快照。
   * err 非空时只清标记并写帮助行。
   */
  void applyInsnRegAccessMarks(quint64 addr, const QString& insn, const QStringList& reads,
                               const QStringList& writes, const QString& err = QString());
  /** G-CPU-FNMARK：地址是否为会话函数起点。反汇刷新时用来标「函」。 */
  void setSessionFunctionStartQuery(std::function<bool(quint64)> query);
  /**
   * G-CPU-FNENDMARK：查会话函数范围；可选 isExclusiveEnd=址是否开区间结尾。
   * 反汇标「函」(起点) / 「尾」(段内最后一条或开区间结尾落点)。
   */
  void setSessionFunctionRangeQuery(
      std::function<bool(quint64 addr, quint64* start, quint64* end)> rangeQuery,
      std::function<bool(quint64 addr)> exclusiveEndQuery = {});
  /** G-CPU-COLS：备注列查/提交（持久化由壳侧落盘）。 */
  void setSessionNoteHooks(std::function<QString(quint64)> query,
                           std::function<void(quint64, const QString&)> commit);
  void refreshSessionFunctionMarks();
  /**
   * G-CPU-VIRT（路线 C）：反汇按模块虚拟滚。base/size=映像；size=0 关闭虚拟滚回滑动袋。
   * 滚条单位 16B RVA；发 disasmVirtPageRequested 抽视口页。
   */
  void setDisasmVirtRange(quint64 moduleBase, quint64 moduleSize);
  void syncDisasmVirtScrollToVa(quint64 va);
  void applyVirtDisasmPage(const QStringList& disasmLines, quint64 pageVa, quint64 highlightCip);
  bool disasmVirtEnabled() const { return disasmVirtEnabled_ && disasmVirtSize_ > 0; }
  void setXrefBusy(const QString& status);
  /** 找引用 / 分析模块 loading（页内闸；与后端 isXrefJobBusy 双闸）。 */
  bool isXrefLoading() const { return xrefBusy_; }
  void setXrefResults(const QString& scopeLabel, const QStringList& incoming,
                     const QStringList& outgoing, const QString& error);
  /** FB-CPU：跟跳请求失败时清 applying，避免栈锁死。 */
  /** 会话条用：CIP / 相位短句，不含「A ·」。 */
  QString chromeHint() const { return chromeHint_; }
  void abortDisasmNavApply();
  /** FB-CPU：滚底/滚顶续解追加/前置行。 */
  void appendDisasmLines(const QStringList& disasmLines);
  void prependDisasmLines(const QStringList& disasmLines);
  /** 续页异步任务世代：满窗重填会递增，过期结果丢弃。 */
  quint64 disasmExtendJobId() const { return disasmExtendJobId_; }
  /** G-CPU-DOCK-PAGE：只往反汇 Dock 续页，不动主列表。 */
  void appendCpuDockLines(const QStringList& disasmLines);
  void prependCpuDockLines(const QStringList& disasmLines);
  /** G-CPU-XMOD-PROC / CANVAS：抽样跨模边表 + 可点画布。mergeIntoBank=false 时不回写边库/上次（BANKRO）。 */
  void showCpuXmodProcEdges(const QStringList& edgeRows, bool mergeIntoBank = true);
  /** G-CPU-XMOD-REOPEN：再打开上次全跨结果（不重扫）。 */
  void reopenCpuXmodProcEdges();
  /** G-CPU-XMOD-BANK：打开持久边库（合并历次全跨）。 */
  void openCpuXmodBank();
  /** G-CPU-XMOD-CLEAR：清空持久边库。 */
  void clearCpuXmodBank();
  /** G-CPU-XMOD-FOCUS：Dock 脱钩焦点 / 钉址（0=无）。 */
  quint64 cpuDockFocusAddr() const { return cpuDockFocusAddr_; }
  quint64 cpuDockPinAddr() const { return cpuDockPinAddr_; }
  QString moduleNameAt(quint64 addr) const { return moduleShortNameAt(addr); }
  /** 解析反汇行址与跟跳目标；供跨模抽样。 */
  bool tryParseDisasmEdge(const QString& line, quint64* from, quint64* to) const;
  /** 只解析反汇行址（无跟跳目标亦可）；供 FALL 落空探测。 */
  bool tryParseDisasmAddr(const QString& line, quint64* out) const;
  void setBreakpointRows(const QStringList& rows);
  /** G-T1-HIT：0 没有可停的断点，1 已选中，2 在表里但被过滤挡住。 */
  int focusStoppedBreakpoint(quint64 cip);
  void setBreakpointUiEnabled(bool on);
  /** 闸停才可写寄存器/补丁/跑到行等；与断点/分析分离（运行中仍可下断）。 */
  void setPauseSensitiveUiEnabled(bool on);
  /** M-META：闸停开写面；继续跑只关写面，不断点/分析。结束调试另调 setBreakpointUiEnabled(false)。 */
  void setPausedShellEnabled(bool on);
  void setTraceFollowTargetEnabled(bool on);
  void setDisasmDumpLineEnabled(bool on);
  /** D67 ★A/★B：闸停刷新模块/线程。 */
  void setModuleRows(const QStringList& rows);
  /** 解析 `0xBASE  +0xSIZE  PATH` 模块行（侧栏索引 / 函数包标题共用）。 */
  static bool parseModuleListRow(const QString& row, quint64* base, quint64* size, QString* path);
  /** G-T4-MOD：0 没有覆盖当前指令的模块，1 已选中，2 在表里但被过滤挡住。 */
  int focusStoppedModule(quint64 cip);
  /** 从寄存器栏解析 CIP；失败返回 false。 */
  static bool parseCipFromRegsText(const QString& regsText, quint64* out);
  void setSymbolTreeFlat(const QStringList& flatRows);
  void setLdrModuleRows(const QStringList& rows);
  void setTracePanelRows(const QStringList& rows);
  void setTebViewRows(const QStringList& rows);
  void setHandleTypeRows(const QStringList& rows);
  /** G-HND-FILEIO：文件读写监控事件行（系统页短列表）。 */
  void setFileIoRows(const QStringList& rows);
  /** G-HND-FILEIO-DOCK：深监控事件（表+缓冲预览）。 */
  struct FileIoEventUi {
    quint32 seq = 0;
    QString api;
    QString path;
    quint64 handle = 0;
    quint32 byteN = 0;
    QByteArray preview;
    QString fromMod;
    quint64 ret = 0;
  };
  void setFileIoEvents(const QVector<FileIoEventUi>& events);
  void openOrRaiseFileIoDock();
  /** 文件列表当前可见行（已按「藏 DLL / 仅路径」过滤）。 */
  QVector<FileIoEventUi> visibleFileIoEvents() const;
  void setSourcePanelText(const QString& text);
  void setStackSlotRows(const QStringList& rows);
  QString pdbSearchPathText() const;
  QString sourcePanelText() const;
  QString tebPanelText() const;
  QString stackSlotPanelText() const;
  QString callStackPanelText() const;
  QString handleTypePanelText() const;
  QString privilegePanelText() const;
  QString tcpPanelText() const;
  void setTcpPanelRows(const QStringList& rows);
  /** R-954：Trace 导出跟可见过滤行。 */
  QString tracePanelText() const;
  QString sehPanelText() const;
  void setSehPanelRows(const QStringList& rows, const QVector<quint64>& addrs = {});
  QString patchPanelText() const;
  void setPatchPanelRows(const QStringList& rows);
  /** G-T2-WALK：选中补丁列表最后一条可见记录。 */
  void focusLastPatchRow();
  QString notesPanelText() const;
  void setNotesPanelRows(const QStringList& rows);
  QString bookmarksPanelText() const;
  void setBookmarksPanelRows(const QStringList& rows);
  QString labelsPanelText() const;
  void setLabelsPanelRows(const QStringList& rows);
  QString stringsPanelText() const;
  void setStringsPanelRows(const QStringList& rows, const QVector<quint64>& addrs = {});
  QString utf16PanelText() const;
  void setUtf16PanelRows(const QStringList& rows, const QVector<quint64>& addrs = {});
  QString recentPanelText() const;
  void setRecentPanelRows(const QStringList& rows);
  QString xrefIncomingPanelText() const;
  QString xrefOutgoingPanelText() const;
  QString memoryMapPanelText() const;
  QString ldrPanelText() const;
  void setCallStackPanelRows(const QStringList& rows, quint32 viewTid = 0);
  /** G-T4-FRAME：0 没有当前帧，1 已选中最上头有地址的帧。 */
  int focusCurrentCallStackFrame();
  /** G-CALL-INF：旁观 upsert（同 TID 刷新；否则新开列，不封顶）。 */
  void upsertPeekCallStackRows(const QStringList& rows, quint32 tid);
  /** 兼容：写入第 1～4 旁列（内部走动态列）。 */
  void setPeekCallStackRows(const QStringList& rows, quint32 tid);
  void setPeek2CallStackRows(const QStringList& rows, quint32 tid);
  void setPeek3CallStackRows(const QStringList& rows, quint32 tid);
  void setPeek4CallStackRows(const QStringList& rows, quint32 tid);
  QVector<quint32> peekThreadIds() const;
  int peekSlotCount() const;
  quint32 peekThreadId() const;
  quint32 peek2ThreadId() const;
  quint32 peek3ThreadId() const;
  quint32 peek4ThreadId() const;
  void clearPeekCallStack();
  /** G-CALL-CLOSE：只收回第 index 旁列；其余旁列保留。 */
  void closePeekSlot(int index);
  /** G-CALL-MOVE：旁列与左/右邻对调（dir=-1 左，+1 右）。 */
  void movePeekSlot(int index, int dir);
  /** G-CALL-DRAG：旁列拖到目标下标（含空位槽）。 */
  void movePeekSlotTo(int from, int to);
  /** G-THR-COPY：全部旁观列正文；没有旁观时为空。 */
  QString peekCallStackText() const;
  void setMemoryMapPanelRows(const QStringList& rows);
  void setPrivilegePanelRows(const QStringList& rows);
  bool traceColModule() const;
  bool traceColRaw() const;
  /** R-821：刷新 Trace 过滤用的当前 CIP 模块短名。 */
  void setTraceCurrentModuleName(const QString& mod);
  void setThreadRows(const QStringList& rows);
  /** G-T4-THR：0 没有这个 TID，1 已选中，2 在表里但被过滤挡住。 */
  int focusStoppedThread(quint32 tid);

  /**
   * FB-Chrome（A′.4+P2）：把命令装进顶栏菜单。
   * 页内命令钮墙已隐藏；归档类进 breakpointMenu 下段「更多」。
   */
  void populateTopMenus(QMenu* debugMenu, QMenu* breakpointMenu, QMenu* viewMenu);
  /** 非调试页时隐藏工具窗；回到调试页按用户偏好恢复。 */
  void setDebugToolDocksActive(bool on);
  bool breakpointUiEnabled() const { return bpUiEnabled_; }
  /** 反汇当前行地址；失败返回 false。 */
  bool currentDisasmAddr(quint64* out) const;
  /** 当前行址 + 指令槽字节数（下一条址差；未知则 len=0）。 */
  bool currentDisasmInsnSpan(quint64* addrOut, int* lenOut) const;
  /** 当前反汇行全文（帮助用；可能空）。 */
  QString currentDisasmLineText() const;
  /** CapLeaf / 菜单共用：弹出 SEH 工作台。 */
  void requestSehWorkspace() { emit sehWorkspaceRequested(); }
  void requestGraph() { emit graphRequested(); }
  void requestPseudocode() { emit pseudocodeRequested(); }
  void requestConditionHelp() { emit conditionHelpRequested(); }
  void requestAssembleAt() { emit assembleAtRequested(); }
  void requestDebugTips() { emit debugTipsRequested(); }

signals:
  void chromeHintChanged(const QString& hint);
  /** D100 ★A：模块基址 → 独立「模块函数包」窗（导入/导出）。 */
  void moduleExportsRequested(quint64 moduleBase);
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  void enterDebugRequested();
  void stopContextTabChanged(int index);
  /** 反汇行解析出的绝对地址（D54 SoftBP）。 */
  void breakpointAddressRequested(quint64 addr);
  /** G-BP-LOG：反汇当前行 → 日志断点（命中不闸停）。 */
  void logBreakpointAddressRequested(quint64 addr);
  /** G-BP-MSG：选中的日志断点地址 → 写一句留言。 */
  void logBreakpointMessageRequested(quint64 addr);
  /** G-BP-REUSE：从这条日志断点记下当前留言。 */
  void rememberLogBreakpointMessageRequested(quint64 addr);
  /** G-BP-REUSE：把记下的留言套到这条日志断点。 */
  void applyRememberedLogBreakpointMessageRequested(quint64 addr);
  /** G-BP-ZERO：把选中的日志断点次数清成 0。 */
  void clearLogBreakpointHitsRequested(quint64 addr);
  /** D58 ★A：反汇当前行 → 执行型 HW。 */
  void hardwareBreakpointAddressRequested(quint64 addr);
  /** D59/D63：地址 + size(1/2/4/8) → 写 HW。 */
  void hardwareWriteBreakpointAddressRequested(quint64 addr, quint32 sizeBytes);
  void hardwareAccessBreakpointAddressRequested(quint64 addr, quint32 sizeBytes);
  void debugEventBreakOptionsRequested();
  /**
   * D60/D62：基址+长度+类型 → 内存断。
   * @param kind 0=Write 1=Read 2=Execute
   */
  void memoryBreakpointRequested(quint64 base, quint64 sizeBytes, int kind);
  void deleteBreakpointRequested(quint64 addr);
  /** D105 ★A：清空全部用户断点 Soft/HW/Mem。 */
  void clearAllBreakpointsRequested();
  /** R-524/525：选中 Soft 启停（可多选）。 */
  void setBreakpointsEnabledRequested(const QVector<quint64>& addrs, bool enabled);
  /** D171 ★A：确认后清空 Soft 断点。 */
  void clearSoftBreakpointsRequested();
  /** D172 ★A：确认后清空 HW/HW-W 断点。 */
  void clearHwBreakpointsRequested();
  /** D173 ★A：确认后清空 Mem-* 断点。 */
  void clearMemBreakpointsRequested();
  /** D174 ★A：确认后清除 Soft 行 breakCondition。 */
  void clearSoftBreakpointConditionsRequested();
  /** D175 ★A：确认后清除 HW/HW-W 行 breakCondition。 */
  void clearHwBreakpointConditionsRequested();
  /** D176 ★A：确认后清除 Mem-* 行 breakCondition。 */
  void clearMemBreakpointConditionsRequested();
  /** D177 ★A：复制 Soft 且带条件的行首个 0x 址。 */
  void copySoftConditionalBreakpointAddressesRequested();
  /** D178 ★A：复制 HW/HW-W 且带条件的行首个 0x 址。 */
  void copyHwConditionalBreakpointAddressesRequested();
  /** D179 ★A：复制 Mem-* 且带条件的行首个 0x 址。 */
  void copyMemConditionalBreakpointAddressesRequested();
  /** D180 ★A：复制 Soft 且无条件的行首个 0x 址。 */
  void copySoftUnconditionalBreakpointAddressesRequested();
  /** D181 ★A：复制 HW/HW-W 且无条件的行首个 0x 址。 */
  void copyHwUnconditionalBreakpointAddressesRequested();
  /** D182 ★A：复制 Mem-* 且无条件的行首个 0x 址。 */
  void copyMemUnconditionalBreakpointAddressesRequested();
  /** D183 ★A：导出 Soft 且无条件的行首个 0x 址到 txt。 */
  void exportSoftUnconditionalBreakpointAddressesRequested();
  /** D184 ★A：导出 HW/HW-W 且无条件的行首个 0x 址到 txt。 */
  void exportHwUnconditionalBreakpointAddressesRequested();
  /** D185 ★A：导出 Mem-* 且无条件的行首个 0x 址到 txt。 */
  void exportMemUnconditionalBreakpointAddressesRequested();
  /** D186 ★A：导出 Soft 且带条件的行首个 0x 址到 txt。 */
  void exportSoftConditionalBreakpointAddressesRequested();
  /** D187 ★A：导出 HW/HW-W 且带条件的行首个 0x 址到 txt。 */
  void exportHwConditionalBreakpointAddressesRequested();
  /** D188 ★A：导出 Mem-* 且带条件的行首个 0x 址到 txt。 */
  void exportMemConditionalBreakpointAddressesRequested();
  /** D189 ★A：导出 Soft 且带条件的整行到 txt。 */
  void exportSoftConditionalBreakpointsRequested();
  /** D190 ★A：导出 HW/HW-W 且带条件的整行到 txt。 */
  void exportHwConditionalBreakpointsRequested();
  /** D191 ★A：导出 Mem-* 且带条件的整行到 txt。 */
  void exportMemConditionalBreakpointsRequested();
  /** D192 ★A：导出 Soft 且无条件的整行到 txt。 */
  void exportSoftUnconditionalBreakpointsRequested();
  /** D193 ★A：导出 HW/HW-W 且无条件的整行到 txt。 */
  void exportHwUnconditionalBreakpointsRequested();
  /** D194 ★A：导出 Mem-* 且无条件的整行到 txt。 */
  void exportMemUnconditionalBreakpointsRequested();
  /** D195 ★A：复制 Soft 且无条件的整行到剪贴板。 */
  void copySoftUnconditionalBreakpointsRequested();
  /** D196 ★A：复制 HW/HW-W 且无条件的整行到剪贴板。 */
  void copyHwUnconditionalBreakpointsRequested();
  /** D197 ★A：复制 Mem-* 且无条件的整行到剪贴板。 */
  void copyMemUnconditionalBreakpointsRequested();
  /** D198 ★A：复制 Soft 且带条件的整行到剪贴板。 */
  void copySoftConditionalBreakpointsRequested();
  /** D199 ★A：复制 HW/HW-W 且带条件的整行到剪贴板。 */
  void copyHwConditionalBreakpointsRequested();
  /** D200 ★A：复制 Mem-* 且带条件的整行到剪贴板。 */
  void copyMemConditionalBreakpointsRequested();
  /** D201 ★A：导出 Soft 且带条件的 breakCondition 表达式到 txt。 */
  void exportSoftBreakpointConditionsRequested();
  /** D202 ★A：导出 HW/HW-W 且带条件的 breakCondition 表达式到 txt。 */
  void exportHwBreakpointConditionsRequested();
  /** D203 ★A：导出 Mem-* 且带条件的 breakCondition 表达式到 txt。 */
  void exportMemBreakpointConditionsRequested();
  /** D204 ★A：复制 Soft 且带条件的 breakCondition 表达式到剪贴板。 */
  void copySoftBreakpointConditionsRequested();
  /** D205 ★A：复制 HW/HW-W 且带条件的 breakCondition 表达式到剪贴板。 */
  void copyHwBreakpointConditionsRequested();
  /** D206 ★A：复制 Mem-* 且带条件的 breakCondition 表达式到剪贴板。 */
  void copyMemBreakpointConditionsRequested();
  /** D207 ★A：Soft 有/无条件断点计数（日志）。 */
  void softConditionalBreakpointStatsRequested();
  /** D208 ★A：HW/HW-W 有/无条件断点计数（日志）。 */
  void hwConditionalBreakpointStatsRequested();
  /** D209 ★A：Mem-* 有/无条件断点计数（日志）。 */
  void memConditionalBreakpointStatsRequested();
  /** D210 ★A：导出 Soft 且带条件的「0x址\\t表达式」到 txt。 */
  void exportSoftBreakpointConditionAddressPairsRequested();
  /** D211 ★A：导出 HW/HW-W 且带条件的「0x址\\t表达式」到 txt。 */
  void exportHwBreakpointConditionAddressPairsRequested();
  /** D212 ★A：导出 Mem-* 且带条件的「0x址\\t表达式」到 txt。 */
  void exportMemBreakpointConditionAddressPairsRequested();
  /** D213 ★A：复制 Soft 且带条件的「0x址\\t表达式」到剪贴板。 */
  void copySoftBreakpointConditionAddressPairsRequested();
  /** D214 ★A：复制 HW/HW-W 且带条件的「0x址\\t表达式」到剪贴板。 */
  void copyHwBreakpointConditionAddressPairsRequested();
  /** D215 ★A：复制 Mem-* 且带条件的「0x址\\t表达式」到剪贴板。 */
  void copyMemBreakpointConditionAddressPairsRequested();
  /** D216 ★A：从剪贴板「0x址\\t表达式」批量贴到已有 Soft 断点条件。 */
  void pasteSoftBreakpointConditionAddressPairsRequested();
  /** D217 ★A：从剪贴板「0x址\\t表达式」批量贴到已有 HW/HW-W 断点条件。 */
  void pasteHwBreakpointConditionAddressPairsRequested();
  /** D218 ★A：从剪贴板「0x址\\t表达式」批量贴到已有 Mem-* 断点条件。 */
  void pasteMemBreakpointConditionAddressPairsRequested();
  /** D219 ★A：剪贴板「0x址\\t表达式」→ Soft 条件；无 Soft 则先建。 */
  void pasteCreateSoftBreakpointConditionAddressPairsRequested();
  /** D220 ★A：剪贴板「0x址\\t表达式」→ HW 条件；无 HW 则先建执行断。 */
  void pasteCreateHwBreakpointConditionAddressPairsRequested();
  /** D221 ★A：剪贴板「0x址\\t表达式」→ Mem 条件；无 Mem 则先建写断。 */
  void pasteCreateMemBreakpointConditionAddressPairsRequested();
  /** D222 ★A：按剪贴板址清除对应 Soft 的 breakCondition。 */
  void clearSoftBreakpointConditionAddressPairsRequested();
  /** D223 ★A：按剪贴板址清除对应 HW/HW-W 的 breakCondition。 */
  void clearHwBreakpointConditionAddressPairsRequested();
  /** D224 ★A：按剪贴板址清除对应 Mem-* 的 breakCondition。 */
  void clearMemBreakpointConditionAddressPairsRequested();
  /** D225 ★A：Soft 条件带址统计（带址有条件/无址有条件/合计）→ 日志。 */
  void softBreakpointConditionAddressStatsRequested();
  /** D226 ★A：HW 条件带址统计（带址有条件/无址有条件/合计）→ 日志。 */
  void hwBreakpointConditionAddressStatsRequested();
  /** D227 ★A：Mem 条件带址统计（带址有条件/无址有条件/合计）→ 日志。 */
  void memBreakpointConditionAddressStatsRequested();
  /** D228 ★A：Soft 无条件带址统计（无条件带址/无条件无址/合计）→ 日志。 */
  void softUnconditionalBreakpointAddressStatsRequested();
  /** D229 ★A：HW 无条件带址统计（无条件带址/无条件无址/合计）→ 日志。 */
  void hwUnconditionalBreakpointAddressStatsRequested();
  /** D230 ★A：Mem 无条件带址统计（无条件带址/无条件无址/合计）→ 日志。 */
  void memUnconditionalBreakpointAddressStatsRequested();
  /** D231 ★A：Soft 全量带址统计（有址/无址/合计）→ 日志。 */
  void softBreakpointAddressStatsRequested();
  /** D232 ★A：HW 全量带址统计（有址/无址/合计）→ 日志。 */
  void hwBreakpointAddressStatsRequested();
  /** D233 ★A：Mem 全量带址统计（有址/无址/合计）→ 日志。 */
  void memBreakpointAddressStatsRequested();
  /** D234 ★A：复制 Soft 且可解析 0x 的断点整行。 */
  void copySoftBreakpointRowsWithAddressRequested();
  /** D235 ★A：复制 HW/HW-W 且可解析 0x 的断点整行。 */
  void copyHwBreakpointRowsWithAddressRequested();
  /** D236 ★A：复制 Mem-* 且可解析 0x 的断点整行。 */
  void copyMemBreakpointRowsWithAddressRequested();
  /** D237 ★A：复制 Soft 且不可解析 0x 的断点整行。 */
  void copySoftBreakpointRowsWithoutAddressRequested();
  /** D238 ★A：复制 HW/HW-W 且不可解析 0x 的断点整行。 */
  void copyHwBreakpointRowsWithoutAddressRequested();
  /** D239 ★A：复制 Mem-* 且不可解析 0x 的断点整行。 */
  void copyMemBreakpointRowsWithoutAddressRequested();
  /** D240 ★A：导出 Soft 且可解析 0x 的断点整行到 txt。 */
  void exportSoftBreakpointRowsWithAddressRequested();
  /** D241 ★A：导出 HW/HW-W 且可解析 0x 的断点整行到 txt。 */
  void exportHwBreakpointRowsWithAddressRequested();
  /** D242 ★A：导出 Mem-* 且可解析 0x 的断点整行到 txt。 */
  void exportMemBreakpointRowsWithAddressRequested();
  /** D243 ★A：导出 Soft 且不可解析 0x 的断点整行到 txt。 */
  void exportSoftBreakpointRowsWithoutAddressRequested();
  /** D244 ★A：导出 HW/HW-W 且不可解析 0x 的断点整行到 txt。 */
  void exportHwBreakpointRowsWithoutAddressRequested();
  /** D245 ★A：导出 Mem-* 且不可解析 0x 的断点整行到 txt。 */
  void exportMemBreakpointRowsWithoutAddressRequested();
  /** D246 ★A：剪贴板全部可解析 0x → Soft 断点。 */
  void pasteSoftBreakpointsMultiRequested();
  /** D247 ★A：剪贴板全部可解析 0x → HW 执行断点。 */
  void pasteHwBreakpointsMultiRequested();
  /** D248 ★A：剪贴板全部可解析 0x → Mem 写断点（size=0x1000）。 */
  void pasteMemBreakpointsMultiRequested();
  /** D249 ★A：剪贴板全部可解析 0x → HW 写断点（sz=1）。 */
  void pasteHwWriteBreakpointsMultiRequested();
  /** D250 ★A：剪贴板全部可解析 0x → Mem 读断点（size=0x1000）。 */
  void pasteMemReadBreakpointsMultiRequested();
  /** D251 ★A：剪贴板全部可解析 0x → Mem 执行断点（size=0x1000）。 */
  void pasteMemExecuteBreakpointsMultiRequested();
  /** D252 ★A：剪贴板 0x ∩ Soft → 删除。 */
  void clearSoftBreakpointsMultiRequested();
  /** D253 ★A：剪贴板 0x ∩ HW/HW-W → 删除。 */
  void clearHwBreakpointsMultiRequested();
  /** D254 ★A：剪贴板 0x ∩ Mem-* → 删除。 */
  void clearMemBreakpointsMultiRequested();
  /** D255 ★A：剪贴板 0x ∩ HW-W → 删除。 */
  void clearHwWriteBreakpointsMultiRequested();
  /** D256 ★A：剪贴板 0x ∩ Mem-R → 删除。 */
  void clearMemReadBreakpointsMultiRequested();
  /** D257 ★A：剪贴板 0x ∩ Mem-X → 删除。 */
  void clearMemExecuteBreakpointsMultiRequested();
  /** D258 ★A：剪贴板 0x ∩ Soft → 复制整行。 */
  void copySoftBreakpointsByMultiRequested();
  /** D259 ★A：剪贴板 0x ∩ HW/HW-W → 复制整行。 */
  void copyHwBreakpointsByMultiRequested();
  /** D260 ★A：剪贴板 0x ∩ Mem-* → 复制整行。 */
  void copyMemBreakpointsByMultiRequested();
  /** D261 ★A：剪贴板 0x ∩ Soft → 导出整行 txt。 */
  void exportSoftBreakpointsByMultiRequested();
  /** D262 ★A：剪贴板 0x ∩ HW/HW-W → 导出整行 txt。 */
  void exportHwBreakpointsByMultiRequested();
  /** D263 ★A：剪贴板 0x ∩ Mem-* → 导出整行 txt。 */
  void exportMemBreakpointsByMultiRequested();
  /** D264 ★A：剪贴板 0x ∩ Soft → 仅统计命中。 */
  void countSoftBreakpointsByMultiRequested();
  /** D265 ★A：剪贴板 0x ∩ HW-W → 复制整行。 */
  void copyHwWriteBreakpointsByMultiRequested();
  /** D266 ★A：剪贴板 0x ∩ Mem-R → 复制整行。 */
  void copyMemReadBreakpointsByMultiRequested();
  /** D267 ★A：剪贴板 0x ∩ Mem-X → 复制整行。 */
  void copyMemExecuteBreakpointsByMultiRequested();
  /** D268 ★A：剪贴板 0x ∩ Soft → 复制址。 */
  void copySoftBreakpointAddressesByMultiRequested();
  /** D269 ★A：剪贴板 0x ∩ HW/HW-W → 复制址。 */
  void copyHwBreakpointAddressesByMultiRequested();
  /** D270 ★A：剪贴板 0x ∩ Mem-* → 复制址。 */
  void copyMemBreakpointAddressesByMultiRequested();
  /** D271 ★A：剪贴板 0x ∩ Soft → 导出址 txt。 */
  void exportSoftBreakpointAddressesByMultiRequested();
  /** D272 ★A：剪贴板 0x ∩ HW/HW-W → 导出址 txt。 */
  void exportHwBreakpointAddressesByMultiRequested();
  /** D273 ★A：剪贴板 0x ∩ Mem-* → 导出址 txt。 */
  void exportMemBreakpointAddressesByMultiRequested();
  /** D274 ★A：剪贴板 0x ∩ HW-W → 导出整行 txt。 */
  void exportHwWriteBreakpointsByMultiRequested();
  /** D275 ★A：剪贴板 0x ∩ Mem-R → 导出整行 txt。 */
  void exportMemReadBreakpointsByMultiRequested();
  /** D276 ★A：剪贴板 0x ∩ Mem-X → 导出整行 txt。 */
  void exportMemExecuteBreakpointsByMultiRequested();
  /** D277 ★A：剪贴板 0x ∩ HW-W → 仅统计。 */
  void countHwWriteBreakpointsByMultiRequested();
  /** D278 ★A：剪贴板 0x ∩ Mem-R → 仅统计。 */
  void countMemReadBreakpointsByMultiRequested();
  /** D279 ★A：剪贴板 0x ∩ Mem-X → 仅统计。 */
  void countMemExecuteBreakpointsByMultiRequested();
  /** D280 ★A：剪贴板 0x ∩ HW-W → 复制址。 */
  void copyHwWriteBreakpointAddressesByMultiRequested();
  /** D281 ★A：剪贴板 0x ∩ Mem-R → 复制址。 */
  void copyMemReadBreakpointAddressesByMultiRequested();
  /** D282 ★A：剪贴板 0x ∩ Mem-X → 复制址。 */
  void copyMemExecuteBreakpointAddressesByMultiRequested();
  /** D283 ★A：剪贴板 0x ∩ Soft∧有条件 → 复制整行。 */
  void copySoftConditionalBreakpointsByMultiRequested();
  /** D284 ★A：剪贴板 0x ∩ HW*∧有条件 → 复制整行。 */
  void copyHwConditionalBreakpointsByMultiRequested();
  /** D285 ★A：剪贴板 0x ∩ Mem*∧有条件 → 复制整行。 */
  void copyMemConditionalBreakpointsByMultiRequested();
  /** D286 ★A：剪贴板 0x ∩ Soft∧有条件 → 导出整行 txt。 */
  void exportSoftConditionalBreakpointsByMultiRequested();
  /** D287 ★A：剪贴板 0x ∩ HW∧条件 → txt。 */
  void exportHwConditionalBreakpointsByMultiRequested();
  /** D288 ★A：剪贴板 0x ∩ Mem∧条件 → txt。 */
  void exportMemConditionalBreakpointsByMultiRequested();
  /** D289 ★A：剪贴板 0x ∩ HW-W∧条件 → 行。 */
  void copyHwWriteConditionalBreakpointsByMultiRequested();
  /** D290 ★A：剪贴板 0x ∩ Mem-R∧条件 → 行。 */
  void copyMemReadConditionalBreakpointsByMultiRequested();
  /** D291 ★A：剪贴板 0x ∩ Mem-X∧条件 → 行。 */
  void copyMemExecuteConditionalBreakpointsByMultiRequested();
  /** D292 ★A：剪贴板 0x ∩ Soft∧无条件 → 行。 */
  void copySoftUnconditionalBreakpointsByMultiRequested();
  /** D293 ★A：剪贴板 0x ∩ HW∧无条件 → 行。 */
  void copyHwUnconditionalBreakpointsByMultiRequested();
  /** D294 ★A：剪贴板 0x ∩ Mem∧无条件 → 行。 */
  void copyMemUnconditionalBreakpointsByMultiRequested();
  /** D295 ★A：剪贴板 0x ∩ Soft∧无条件 → txt。 */
  void exportSoftUnconditionalBreakpointsByMultiRequested();
  /** D296 ★A：剪贴板 0x ∩ HW∧无条件 → txt。 */
  void exportHwUnconditionalBreakpointsByMultiRequested();
  /** D297 ★A：剪贴板 0x ∩ Mem∧无条件 → txt。 */
  void exportMemUnconditionalBreakpointsByMultiRequested();
  /** D298 ★A：剪贴板 0x ∩ Soft∧条件 计数。 */
  void countSoftConditionalBreakpointsByMultiRequested();
  /** D299 ★A：剪贴板 0x ∩ HW∧条件 计数。 */
  void countHwConditionalBreakpointsByMultiRequested();
  /** D300 ★A：剪贴板 0x ∩ Mem∧条件 计数。 */
  void countMemConditionalBreakpointsByMultiRequested();
  /** D301 ★A：剪贴板 0x ∩ Soft∧无条件 计数。 */
  void countSoftUnconditionalBreakpointsByMultiRequested();
  /** D302 ★A：剪贴板 0x ∩ HW-W∧条件 → txt。 */
  void exportHwWriteConditionalBreakpointsByMultiRequested();
  /** D303 ★A：剪贴板 0x ∩ Mem-R∧条件 → txt。 */
  void exportMemReadConditionalBreakpointsByMultiRequested();
  /** D304 ★A：剪贴板 0x ∩ Mem-X∧条件 → txt。 */
  void exportMemExecuteConditionalBreakpointsByMultiRequested();
  /** D305 ★A：剪贴板 0x ∩ HW-W∧无条件 → 行。 */
  void copyHwWriteUnconditionalBreakpointsByMultiRequested();
  /** D306 ★A：剪贴板 0x ∩ Mem-R∧无条件 → 行。 */
  void copyMemReadUnconditionalBreakpointsByMultiRequested();
  /** D307 ★A：剪贴板 0x ∩ Mem-X∧无条件 → 行。 */
  void copyMemExecuteUnconditionalBreakpointsByMultiRequested();
  /** D308 ★A：剪贴板 0x ∩ Soft∧条件 → 址。 */
  void copySoftConditionalBreakpointAddressesByMultiRequested();
  /** D309 ★A：剪贴板 0x ∩ HW∧条件 → 址。 */
  void copyHwConditionalBreakpointAddressesByMultiRequested();
  /** D310 ★A：剪贴板 0x ∩ Mem∧条件 → 址。 */
  void copyMemConditionalBreakpointAddressesByMultiRequested();
  /** D311 ★A：剪贴板 0x ∩ Soft∧条件 址→txt。 */
  void exportSoftConditionalBreakpointAddressesByMultiRequested();
  /** D313 ★A：剪贴板 0x ∩ HW∧条件 址→txt。 */
  void exportHwConditionalBreakpointAddressesByMultiRequested();
  /** D314 ★A：剪贴板 0x ∩ Mem∧条件 址→txt。 */
  void exportMemConditionalBreakpointAddressesByMultiRequested();
  /** D315 ★A：剪贴板 0x ∩ Soft∧无条件 → 址。 */
  void copySoftUnconditionalBreakpointAddressesByMultiRequested();
  /** D316 ★A：剪贴板 0x ∩ HW∧无条件 → 址。 */
  void copyHwUnconditionalBreakpointAddressesByMultiRequested();
  /** D317 ★A：剪贴板 0x ∩ Mem∧无条件 → 址。 */
  void copyMemUnconditionalBreakpointAddressesByMultiRequested();
  /** D318 ★A：剪贴板 0x ∩ Soft∧无条件 址→txt。 */
  void exportSoftUnconditionalBreakpointAddressesByMultiRequested();
  /** D319 ★A：剪贴板 0x ∩ HW∧无条件 址→txt。 */
  void exportHwUnconditionalBreakpointAddressesByMultiRequested();
  /** D320 ★A：剪贴板 0x ∩ Mem∧无条件 址→txt。 */
  void exportMemUnconditionalBreakpointAddressesByMultiRequested();
  /** D321 ★A：剪贴板 0x ∩ Soft∧无条件 址计数。 */
  void countSoftUnconditionalBreakpointAddressesByMultiRequested();
  /** D322 ★A：剪贴板 0x ∩ HW∧无条件 址计数。 */
  void countHwUnconditionalBreakpointAddressesByMultiRequested();
  /** D323 ★A：剪贴板 0x ∩ Mem∧无条件 址计数。 */
  void countMemUnconditionalBreakpointAddressesByMultiRequested();
  /** D324 ★A：剪贴板 0x ∩ HW-W∧条件 计数。 */
  void countHwWriteConditionalBreakpointsByMultiRequested();
  /** D325 ★A：剪贴板 0x ∩ Mem-R∧条件 计数。 */
  void countMemReadConditionalBreakpointsByMultiRequested();
  /** D326 ★A：剪贴板 0x ∩ Mem-X∧条件 计数。 */
  void countMemExecuteConditionalBreakpointsByMultiRequested();
  /** D327 ★A：剪贴板 0x ∩ HW-W∧无条件 计数。 */
  void countHwWriteUnconditionalBreakpointsByMultiRequested();
  /** D328 ★A：剪贴板 0x ∩ Mem-R∧无条件 计数。 */
  void countMemReadUnconditionalBreakpointsByMultiRequested();
  /** D329 ★A：剪贴板 0x ∩ Mem-X∧无条件 计数。 */
  void countMemExecuteUnconditionalBreakpointsByMultiRequested();
  /** D330 ★A：剪贴板 0x ∩ Soft∧条件 址计数。 */
  void countSoftConditionalBreakpointAddressesByMultiRequested();
  /** D331 ★A：剪贴板 0x ∩ HW∧条件 址计数。 */
  void countHwConditionalBreakpointAddressesByMultiRequested();
  /** D332 ★A：剪贴板 0x ∩ Mem∧条件 址计数。 */
  void countMemConditionalBreakpointAddressesByMultiRequested();
  /** D333 ★A：剪贴板 0x ∩ HW-W∧条件 → 址。 */
  void copyHwWriteConditionalBreakpointAddressesByMultiRequested();
  /** D334 ★A：剪贴板 0x ∩ Mem-R∧条件 → 址。 */
  void copyMemReadConditionalBreakpointAddressesByMultiRequested();
  /** D335 ★A：剪贴板 0x ∩ Mem-X∧条件 → 址。 */
  void copyMemExecuteConditionalBreakpointAddressesByMultiRequested();
  /** D336 ★A：剪贴板 0x ∩ Soft∧条件 行对→txt。 */
  void exportSoftConditionalBreakpointPairsByMultiRequested();
  /** D337 ★A：剪贴板 0x ∩ HW∧条件 行对→txt。 */
  void exportHwConditionalBreakpointPairsByMultiRequested();
  /** D338 ★A：剪贴板 0x ∩ Mem∧条件 行对→txt。 */
  void exportMemConditionalBreakpointPairsByMultiRequested();
  /** D339 ★A：剪贴板 0x ∩ Soft∧条件 行对复制。 */
  void copySoftConditionalBreakpointPairsByMultiRequested();
  /** D340 ★A：剪贴板 0x ∩ HW∧条件 行对复制。 */
  void copyHwConditionalBreakpointPairsByMultiRequested();
  /** D341 ★A：剪贴板 0x ∩ Mem∧条件 行对复制。 */
  void copyMemConditionalBreakpointPairsByMultiRequested();
  /** D342 ★A：剪贴板 0x ∩ HW-W∧条件 行对复制。 */
  void copyHwWriteConditionalBreakpointPairsByMultiRequested();
  /** D343 ★A：剪贴板 0x ∩ Mem-R∧条件 行对复制。 */
  void copyMemReadConditionalBreakpointPairsByMultiRequested();
  /** D344 ★A：剪贴板 0x ∩ Mem-X∧条件 行对复制。 */
  void copyMemExecuteConditionalBreakpointPairsByMultiRequested();
  /** D345 ★A：剪贴板 0x ∩ HW-W∧条件 行对→txt。 */
  void exportHwWriteConditionalBreakpointPairsByMultiRequested();
  /** D346 ★A：剪贴板 0x ∩ Mem-R∧条件 行对→txt。 */
  void exportMemReadConditionalBreakpointPairsByMultiRequested();
  /** D347 ★A：剪贴板 0x ∩ Mem-X∧条件 行对→txt。 */
  void exportMemExecuteConditionalBreakpointPairsByMultiRequested();
  /** D348 ★A：剪贴板 0x ∩ Soft∧无条件 行对→txt。 */
  void exportSoftUnconditionalBreakpointPairsByMultiRequested();
  /** D349 ★A：剪贴板 0x ∩ HW∧无条件 行对→txt。 */
  void exportHwUnconditionalBreakpointPairsByMultiRequested();
  /** D350 ★A：剪贴板 0x ∩ Mem∧无条件 行对→txt。 */
  void exportMemUnconditionalBreakpointPairsByMultiRequested();
  /** D351 ★A：剪贴板 0x ∩ Soft∧无条件 行对复制。 */
  void copySoftUnconditionalBreakpointPairsByMultiRequested();
  /** D352 ★A：剪贴板 0x ∩ HW∧无条件 行对复制。 */
  void copyHwUnconditionalBreakpointPairsByMultiRequested();
  /** D353 ★A：剪贴板 0x ∩ Mem∧无条件 行对复制。 */
  void copyMemUnconditionalBreakpointPairsByMultiRequested();
  /** D354 ★A：剪贴板 0x ∩ HW-W∧条件 址计数。 */
  void countHwWriteConditionalBreakpointAddressesByMultiRequested();
  /** D355 ★A：剪贴板 0x ∩ Mem-R∧条件 址计数。 */
  void countMemReadConditionalBreakpointAddressesByMultiRequested();
  /** D356 ★A：剪贴板 0x ∩ Mem-X∧条件 址计数。 */
  void countMemExecuteConditionalBreakpointAddressesByMultiRequested();
  /** D360 ★A：剪贴板 0x ∩ HW-W∧无条件 址→txt。 */
  void exportHwWriteUnconditionalBreakpointAddressesByMultiRequested();
  /** D361 ★A：剪贴板 0x ∩ Mem-R∧无条件 址→txt。 */
  void exportMemReadUnconditionalBreakpointAddressesByMultiRequested();
  /** D362 ★A：剪贴板 0x ∩ Mem-X∧无条件 址→txt。 */
  void exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested();
  /** D366 ★A：剪贴板 0x ∩ HW-W∧无条件 → 址。 */
  void copyHwWriteUnconditionalBreakpointAddressesByMultiRequested();
  /** D367 ★A：剪贴板 0x ∩ Mem-R∧无条件 → 址。 */
  void copyMemReadUnconditionalBreakpointAddressesByMultiRequested();
  /** D368 ★A：剪贴板 0x ∩ Mem-X∧无条件 → 址。 */
  void copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested();
  /** D372 ★A：剪贴板 0x ∩ Soft∧条件 行对计数。 */
  void countSoftConditionalBreakpointPairsByMultiRequested();
  /** D373 ★A：剪贴板 0x ∩ HW∧条件 行对计数。 */
  void countHwConditionalBreakpointPairsByMultiRequested();
  /** D374 ★A：剪贴板 0x ∩ Mem∧条件 行对计数。 */
  void countMemConditionalBreakpointPairsByMultiRequested();
  /** D375 ★A：剪贴板 0x ∩ Soft∧无条件 行对计数。 */
  void countSoftUnconditionalBreakpointPairsByMultiRequested();
  /** D376 ★A：剪贴板 0x ∩ HW∧无条件 行对计数。 */
  void countHwUnconditionalBreakpointPairsByMultiRequested();
  /** D377 ★A：剪贴板 0x ∩ Mem∧无条件 行对计数。 */
  void countMemUnconditionalBreakpointPairsByMultiRequested();
  /** D378 ★A：剪贴板 0x ∩ HW-W∧无条件 行对复制。 */
  void copyHwWriteUnconditionalBreakpointPairsByMultiRequested();
  /** D379 ★A：剪贴板 0x ∩ Mem-R∧无条件 行对复制。 */
  void copyMemReadUnconditionalBreakpointPairsByMultiRequested();
  /** D380 ★A：剪贴板 0x ∩ Mem-X∧无条件 行对复制。 */
  void copyMemExecuteUnconditionalBreakpointPairsByMultiRequested();
  /** D381 ★A：剪贴板 0x ∩ HW-W∧无条件 行对→txt。 */
  void exportHwWriteUnconditionalBreakpointPairsByMultiRequested();
  /** D382 ★A：剪贴板 0x ∩ Mem-R∧无条件 行对→txt。 */
  void exportMemReadUnconditionalBreakpointPairsByMultiRequested();
  /** D383 ★A：剪贴板 0x ∩ Mem-X∧无条件 行对→txt。 */
  void exportMemExecuteUnconditionalBreakpointPairsByMultiRequested();
  /** D387 ★A：剪贴板 0x ∩ HW-W∧无条件 址计数。 */
  void countHwWriteUnconditionalBreakpointAddressesByMultiRequested();
  /** D388 ★A：剪贴板 0x ∩ Mem-R∧无条件 址计数。 */
  void countMemReadUnconditionalBreakpointAddressesByMultiRequested();
  /** D389 ★A：剪贴板 0x ∩ Mem-X∧无条件 址计数。 */
  void countMemExecuteUnconditionalBreakpointAddressesByMultiRequested();
  /** D393 ★A：剪贴板 0x ∩ HW-W∧条件 行对计数。 */
  void countHwWriteConditionalBreakpointPairsByMultiRequested();
  /** D394 ★A：剪贴板 0x ∩ Mem-R∧条件 行对计数。 */
  void countMemReadConditionalBreakpointPairsByMultiRequested();
  /** D395 ★A：剪贴板 0x ∩ Mem-X∧条件 行对计数。 */
  void countMemExecuteConditionalBreakpointPairsByMultiRequested();
  /** D408 ★A：剪贴板 0x ∩ HW-W∧无条件 → 行对计数。 */
  void countHwWriteUnconditionalBreakpointPairsByMultiRequested();
  /** D409 ★A：剪贴板 0x ∩ Mem-R∧无条件 → 行对计数。 */
  void countMemReadUnconditionalBreakpointPairsByMultiRequested();
  /** D410 ★A：剪贴板 0x ∩ Mem-X∧无条件 → 行对计数。 */
  void countMemExecuteUnconditionalBreakpointPairsByMultiRequested();

  /** D107 ★A：导出断点列表为 txt。 */
  void exportBreakpointsRequested();
  /** 条件导入：选 txt，按行写 breakCondition（可顺带下 Soft）。 */
  void importBreakpointConditionsRequested();
  /** 对多选断点批量写同一条件。 */
  void batchBreakpointConditionRequested(const QVector<quint64>& addrs,
                                       const QString& expression);
  /** D57/D64：对选中断点设 breakCondition（Soft/HW/Mem；空=清条件）。 */
  void breakpointConditionRequested(quint64 addr, const QString& expression);
  /** D64 ★C：条件语法帮助。 */
  void conditionHelpRequested();
  /** D64 ★F：Graph / Source / 伪代码。 */
  void graphRequested();
  void pseudocodeRequested();
  void sourceRequested();
  /** D66 ★C：薄 Trace。 */
  void traceRequested();
  /** D67 ★C：调用栈薄列表。 */
  void callStackRequested();
  /** D68 ★A/★B：Memory map / Dump。 */
  void memoryMapRequested();
  void memoryDumpRequested();
  /** D72 ★A：双击线程 TID。 */
  void threadSelected(quint32 tid);
  /** D72 ★B：栈数据窗。 */
  void stackDumpRequested();
  /** FB-Notes / Bookmarks / Labels / Recent / Patch / ModuleGoto / StackSlots。 */
  void notesRequested();
  void bookmarksRequested();
  void labelsRequested();
  void recentGotosRequested();
  void patchHexRequested();
  void patchNopRequested();
  /** 回滚当前反汇行最近一次可恢复补丁（含误 NOP）。 */
  void patchRestoreHereRequested();
  /** R-351：当前反汇行/CIP 迷你汇编写回。 */
  void assembleAtRequested();
  /** 双击 ret：按栈顶返回址跟到调用方。 */
  void followStackReturnRequested();
  void mnemonicHelpRequested();
  void registerHelpRequested();
  void moduleGotoBaseRequested(quint64 moduleBase);
  /** G-MOD-ENTRY：反汇跟到选中模块的 PE64 入口。 */
  void moduleGotoEntryRequested(quint64 moduleBase);
  /** R-871/874：模块/LDR 行 → MapDump 工作台跟基址。 */
  void moduleDumpBaseRequested(quint64 moduleBase);
  /** R-851：清选中断点 hits。 */
  void clearBreakpointHitsRequested(const QVector<quint64>& addrs);
  /** G-BP-GOTO：反汇跟到选中断点地址。 */
  void followBreakpointRequested(quint64 addr);
  /** G-BP-HITS：只复制选中断点行的命中次数。 */
  void copyBreakpointHitsRequested(int hits);
  /** R-821：勾选变化时请刷新当前模块名。 */
  void traceCurrentModuleFilterToggled();
  void stackSlotsRequested();
  /** 二十五刀工具批：id 见 fb-batch-25。 */
  void toolActionRequested(const QString& toolId);
  /** Trace 列开关变化 → 壳重刷 Trace 面板。 */
  void traceColumnsChanged();
  void tracePanelCopyRequested();
  /** G-TR-LINE：只复制选中的那一笔 Trace。 */
  void copyTraceLineRequested(const QString& line);
  /** G-TR-CIP：只复制选中 Trace 行的停点。 */
  void copyTraceCipRequested(quint64 cip);
  void tracePanelExportRequested();
  /** 常驻 Trace 面板清空。 */
  void tracePanelClearRequested();
  void ldrRefreshRequested();
  void ldrPanelCopyRequested();
  void ldrPanelExportRequested();
  void tebRefreshRequested();
  void tebPanelCopyRequested();
  void tebPanelExportRequested();
  /** G-TEB-DUMP：Dump 跟到选中 TEB 行上的地址。 */
  void tebLineDumpRequested(quint64 addr);
  void handleTypesRefreshRequested();
  void handleTypesPanelCopyRequested();
  void handleTypesPanelExportRequested();
  /** R-801：句柄类型汇总行双击 → 短说明。 */
  void handleTypeExplainRequested(const QString& typeLabel);
  /** G-HND-FILEIO：开/停/清文件读写监控。 */
  void fileIoMonitorStartRequested();
  void fileIoMonitorStopRequested();
  void fileIoMonitorClearRequested();
  void privilegePanelCopyRequested();
  /** G-PRIV-NAME：只复制选中特权的名字，不带 ON/off。 */
  void copyPrivilegeNameRequested(const QString& name);
  void privilegePanelExportRequested();
  void tcpPanelRefreshRequested();
  void tcpPanelCopyRequested();
  /** G-TCP-PEER：只复制选中 TCP 行箭头后的对端。 */
  void copyTcpPeerRequested(const QString& peer);
  /** G-TCP-LOCAL：只复制选中连接的本端地址和端口。 */
  void copyTcpLocalRequested(const QString& local);
  void tcpPanelExportRequested();
  /** SEH 进菜单工作台（小白：做什么 / 怎么用 / 定位当前函数）。 */
  void sehWorkspaceRequested();
  /** 可更新调试技巧卡工作台。 */
  void debugTipsRequested();
  void sehPanelRefreshRequested();
  void sehPanelCopyRequested();
  void sehPanelExportRequested();
  void sehBeginGotoRequested(quint64 addr);
  /** G-SEH-END：选中 .pdata 行的结束地址。 */
  void sehEndGotoRequested(quint64 addr);
  /** G-SEH-BEG：只复制选中行的开始地址。 */
  void copySehBeginRequested(quint64 addr);
  /** G-SEH-ENDCOPY：只复制选中行的结束地址。 */
  void copySehEndRequested(quint64 addr);
  void patchPanelRefreshRequested();
  void patchPanelCopyRequested();
  void patchPanelExportRequested();
  void patchPanelRollbackRequested(int index);
  /** G-PATCH-WAS：只复制选中补丁 was: 后面的原字节，不写内存。 */
  void copyPatchOriginalRequested(const QString& bytes);
  void patchLogGotoRequested(quint64 addr);
  void notesPanelRefreshRequested();
  void notesPanelCopyRequested();
  /** G-NOTE-TXT：只复制选中笔记的正文，不带地址。 */
  void copyNoteTextRequested(const QString& text);
  void notesPanelExportRequested();
  void notesPanelAddEditRequested();
  void notesPanelDeleteRequested(quint64 addr);
  void notesGotoRequested(quint64 addr);
  void bookmarksPanelRefreshRequested();
  void bookmarksPanelCopyRequested();
  void bookmarksPanelExportRequested();
  void bookmarksPanelToggleRequested();
  void bookmarksGotoRequested(quint64 addr);
  /** G-BM-DROP：去掉选中书签，不移动反汇。 */
  void bookmarksDropRequested(quint64 addr);
  /** G-BM-ADDR：只复制选中书签的地址，不带标签和笔记。 */
  void copyBookmarkAddressRequested(quint64 addr);
  /** G-BM-NOTE：只复制选中书签 // 后面的笔记。 */
  void copyBookmarkNoteRequested(const QString& note);
  void labelsPanelRefreshRequested();
  void labelsPanelCopyRequested();
  /** G-LBL-NAME：只复制选中标签的名字。 */
  void copyLabelNameRequested(const QString& name);
  void labelsPanelExportRequested();
  void labelsPanelSetRequested();
  void labelsPanelDeleteRequested(quint64 addr);
  void labelsGotoRequested(quint64 addr);
  void stringsPanelRefreshRequested();
  void stringsPanelCopyRequested();
  void stringsPanelExportRequested();
  void stringsGotoRequested(quint64 addr);
  void utf16PanelRefreshRequested();
  void utf16PanelCopyRequested();
  void utf16PanelExportRequested();
  void utf16GotoRequested(quint64 addr);
  void recentPanelRefreshRequested();
  void recentPanelCopyRequested();
  void recentPanelExportRequested();
  void recentGotoRequested(quint64 addr);
  /** G-RECENT-DROP：去掉选中的最近跟跳，不移动反汇。 */
  void recentGotoDropRequested(quint64 addr);
  void xrefIncomingCopyRequested();
  /** G-XREF-ONE：只复制选中的一条入边。 */
  void copyXrefIncomingLineRequested(const QString& line);
  void xrefIncomingExportRequested();
  void xrefOutgoingCopyRequested();
  void xrefOutgoingExportRequested();
  /** G-XREF-OUT：反汇跟到选中出边。 */
  void xrefOutgoingGotoRequested(quint64 addr);
  void sourcePanelRefreshRequested();
  void sourcePanelCopyRequested();
  /** G-SRC-PATH：只复制提示里「文件：」后面的路径。 */
  void copySourcePathRequested(const QString& path);
  /** G-SRC-LINE：只复制 Source 提示里的行号。 */
  void copySourceLineRequested(const QString& lineNo);
  /** G-SRC-CIP：反汇跟到 Source 提示里的 CIP。 */
  void sourceHintGotoRequested(quint64 addr);
  void sourcePanelExportRequested();
  void symbolTreeCopyRequested();
  void stackSlotsPanelRefreshRequested();
  void stackSlotsPanelCopyRequested();
  void stackSlotsPanelExportRequested();
  void pdbSearchPathEdited(const QString& path);
  void stackSlotGotoRequested(quint64 addr);
  /** G-STK-VAL：反汇跟到选中栈槽 = 后面的值，不跟 @ 地址。 */
  void stackSlotValueGotoRequested(quint64 addr);
  /** G-STK-AT：Dump 跟到选中栈槽的 @ 地址，不跟槽值。 */
  void stackSlotAddrDumpRequested(quint64 addr);
  void callStackPanelRefreshRequested();
  void callStackPanelCopyRequested();
  /** G-THR-FRAME：只复制选中的那一帧。 */
  void copyCallStackFrameRequested(const QString& line);
  /** G-THR-RETCOPY：只复制选中帧的返回地址。 */
  void copyCallStackReturnRequested(quint64 ret);
  /** G-THR-SPCOPY：只复制选中帧的栈地址。 */
  void copyCallStackSpRequested(quint64 sp);
  /** G-THR-SYM：只复制选中帧的模块!符号。 */
  void copyCallStackSymbolRequested(const QString& symbol);
  void callStackPanelExportRequested();
  void memoryMapPanelRefreshRequested();
  void memoryMapPanelCopyRequested();
  void memoryMapPanelExportRequested();
  void memoryMapDumpAtRequested(quint64 addr);
  /** G-MEM-END：Dump 跟到选中区划的开区间结尾。 */
  void memoryMapRegionEndRequested(quint64 addr);
  /** G-MEM-BASE：只复制选中区划的基址。 */
  void copyMemoryMapBaseRequested(quint64 base);
  /** G-MEM-PROT：只复制选中区划的保护标记。 */
  void copyMemoryMapProtectRequested(const QString& protect);
  /** G-MEM-SIZE：只复制选中区划的大小。 */
  void copyMemoryMapSizeRequested(quint64 size);
  void privilegePanelRefreshRequested();
  void callStackFrameGotoRequested(quint64 addr);
  void callStackFrameSlotsRequested(quint64 sp);
  void callStackPeekThreadRequested(quint32 tid);
  /** D74 ★A：挂起/恢复选中线程。 */
  void threadSuspendRequested(quint32 tid);
  void threadResumeRequested(quint32 tid);
  /** R-562/R-563：批量挂起/恢复选中 TID。 */
  void threadSuspendSelectedRequested(const QVector<quint32>& tids);
  void threadResumeSelectedRequested(const QVector<quint32>& tids);
  void threadSuspendSelectionEmpty();
  void threadResumeSelectionEmpty();
  /** G-THR-CIP：反汇跟到选中线程行上的 CIP，不切视图线程。 */
  void threadCipGotoRequested(quint64 cip);
  /** G-THR-TIDCOPY：只复制选中线程的 TID。 */
  void copyThreadIdRequested(quint32 tid);
  /** R-641：改选中线程优先级（THREAD_PRIORITY_*）。 */
  void threadSetPriorityRequested(const QVector<quint32>& tids, int priority);
  void threadSetPrioritySelectionEmpty();
  /** R-701/R-704：挂起/恢复全部非引擎线程。 */
  void threadSuspendAllNonEngineRequested();
  void threadResumeAllNonEngineRequested();
  /** R-651：闸上切换 FLAGS 位。 */
  void flagBitSetRequested(const QString& bitName, bool on);
  /** R-661：改选中内存图区保护（PAGE_*）。 */
  void memoryProtectChangeRequested(quint64 base, quint64 size, quint32 prot);
  void memoryProtectSelectionEmpty();
  /** R-672：跟跳当前行分支目标。 */
  void followDisasmTargetRequested(quint64 target);
  /** G-CPU-RUN：跑到选中反汇行。 */
  void runToDisasmLineRequested(quint64 addr);
  /** G-CPU-FN：把反汇里连续选中的一段记进会话函数表。end 为开区间。 */
  void markSessionFunctionRequested(quint64 start, quint64 end);
  /** G-CPU-FNGO：当前行所在会话函数的起点。页侧已写好来处。 */
  void followSessionFunctionStartRequested(quint64 fromAddr);
  /** G-CPU-FNEND：当前行所在会话函数的结尾（开区间）。页侧已写好来处。 */
  void followSessionFunctionEndRequested(quint64 fromAddr);
  /** R-581/R-582：会话注解 JSON 导出/导入。 */
  void annotationsJsonExportRequested();
  void annotationsJsonImportRequested();
  /** D101 ★A：闸上改寄存器。 */
  void setRegisterRequested(const QString& name, quint64 value);
  /** 页内拒绝或完成时写底栏。problem 空=清问题。 */
  void bottomNoticeRequested(const QString& problem, const QString& logLine);
  /** D109 ★A：复制反汇当前行址到剪贴板。 */
  void copyCipRequested(quint64 addr);
  /** D110 ★A：导出调用栈草图为 txt。 */
  void exportCallStackRequested();
  /** D111 ★A：导出模块列表为 txt。 */
  void exportModulesRequested();
  /** D112 ★A：导出 Memory map 为 txt。 */
  void exportMemoryMapRequested();
  /** D113 ★A：从剪贴板粘贴 SoftBP。 */
  void pasteSoftBreakpointRequested();
  /** D166 ★A：从剪贴板粘贴执行型 HW。 */
  void pasteHwBreakpointRequested();
  /** D167 ★A：从剪贴板粘贴写型 HW（SIZE_1）。 */
  void pasteHwWriteBreakpointRequested();
  /** D168 ★A：从剪贴板粘贴 Mem-W（默认长 0x1000）。 */
  void pasteMemWriteBreakpointRequested();
  /** D169 ★A：从剪贴板粘贴 Mem-R（默认长 0x1000）。 */
  void pasteMemReadBreakpointRequested();
  /** D170 ★A：从剪贴板粘贴 Mem-X（默认长 0x1000）。 */
  void pasteMemExecuteBreakpointRequested();
  /** D165 ★A：复制选中断点行首个 0x 址。 */
  void copySelectedBreakpointAddressRequested(quint64 address);
  /** D114 ★A：导出线程列表为 txt。 */
  void exportThreadsRequested();
  /** D115 ★A：反汇视图跳转（不改 CIP）。 */
  void gotoDisasmRequested(quint64 addr);
  /** G-TR-NXTGO：跟到下一条已记下的停点 CIP。 */
  void traceFollowNextStopRequested(quint64 cip);
  /** G-TR-PREV：跟到上一条已记下的停点 CIP。 */
  void traceFollowPrevStopRequested(quint64 cip);
  /** FB-Xref：找入边；scopeKind 0模块/1可执行段/2自选。 */
  void xrefFindRequested(quint64 target, int scopeKind, quint64 customStart, quint64 customSize,
                        int matchMode);
  /** L1：分析当前模块 → 会话函数表（addrHint 定位映像）。 */
  void analyzeModuleRequested(quint64 addrHint);
  /** G-CPU-FNANALYZE：按选中行分析当前函数 → 会话表 + 标函/尾。 */
  void analyzeFunctionRequested(quint64 addr);
  /** D116 ★A：导出寄存器快照。 */
  void exportRegistersRequested();
  /** D117 ★A：视图回到真 CIP。 */
  void returnToCipRequested();
  /** D118 ★A：导出 Memory Dump 为 txt。 */
  void exportDumpRequested();
  /** D119 ★A：在真 CIP 下 SoftBP。 */
  void softBpAtCipRequested();
  /** D120 ★A：导出 CSP 栈 Dump。 */
  void exportStackDumpRequested();
  /** D121 ★A：导出控制流草图。 */
  void exportGraphRequested();
  /** D122 ★A：复制全部断点址。 */
  void copyBreakpointAddressesRequested();
  /** D123 ★A：导出 Source 提示。 */
  void exportSourceRequested();
  /** D124 ★A：复制 Graph 草图到剪贴板。 */
  void copyGraphRequested();
  /** D125 ★A：复制调用栈草图到剪贴板。 */
  void copyCallStackRequested();
  /** G-THR-COPY：复制旁观列（含再钉），不带视图栈。 */
  void copyPeekCallStackRequested();
  /** G-THR-XOUT：导出旁观列（含再钉），不带视图栈。 */
  void exportPeekCallStackRequested();
  /** D126 ★A：复制寄存器快照到剪贴板。 */
  void copyRegistersRequested();
  /** G-T5-WALK / G-REG-VAL：只复制光标所在寄存器这一格（闸停校验在壳）。 */
  void copyRegisterValueRequested(const QString& hexText);
  /** G-T3-SCAN / G-T3-WIDTH：用光标所在通用寄存器值做一次精确扫；widthIndex 2=Dword 3=Qword。 */
  void scanRegisterValueRequested(const QString& hexText, int widthIndex);
  /** D127 ★A：复制 Memory map 到剪贴板。 */
  void copyMemoryMapRequested();
  /** D128 ★A：复制模块列表到剪贴板。 */
  void copyModulesRequested();
  /** G-MOD-PATH：只复制选中模块的文件路径。 */
  void copyModulePathRequested(const QString& path);
  /** D129 ★A：复制线程列表到剪贴板。 */
  void copyThreadsRequested();
  /** D130 ★A：复制 CIP Dump 到剪贴板。 */
  void copyDumpRequested();
  /** D131 ★A：复制 CSP 栈 Dump 到剪贴板。 */
  void copyStackDumpRequested();
  /** D132 ★A：复制 Source 提示到剪贴板。 */
  void copySourceRequested();
  /** D133 ★A：复制反汇面板文本到剪贴板。 */
  void copyDisasmRequested(const QString& text);
  /** G-CPU-BYTES：复制当前反汇行的指令字节。 */
  void copyInsnBytesRequested(quint64 addr);
  /** FB-CPU：列表近底 → 续解 known 行之后；近顶 → 向前补。 */
  void disasmExtendForwardRequested(quint64 lastInstrAddr);
  void disasmExtendBackwardRequested(quint64 firstInstrAddr);
  /** G-CPU-VIRT：虚拟滚请求以 pageVa 为锚的一页反汇（壳侧 disassembleBefore+Window）。 */
  void disasmVirtPageRequested(quint64 pageVa);
  /** 选中反汇行 → 分析该指令涉及的寄存器（读/写标记）。 */
  void disasmSelectionAnalyzeRequested(quint64 addr);
  void cpuDockExtendForwardRequested(quint64 lastInstrAddr);
  void cpuDockExtendBackwardRequested(quint64 firstInstrAddr);
  /** G-CPU-XMOD-PROC：按模块表抽样反汇扫跨模边。 */
  void cpuXmodProcScanRequested();
  /** D134 ★A：复制 Trace 记录到剪贴板。 */
  void copyTraceRequested();
  /** D135 ★A：复制断点列表全文到剪贴板。 */
  void copyBreakpointListRequested();
  /** D136 ★A：复制当前选中模块导出表。 */
  void copyModuleExportsRequested(quint64 moduleBase);
  /** D137 ★A：复制 Soft 断点行。 */
  void copySoftBreakpointsRequested();
  /** D138 ★A：复制 HW/HW-W 断点行。 */
  void copyHwBreakpointsRequested();
  /** D139 ★A：复制 Mem-* 断点行。 */
  void copyMemBreakpointsRequested();
  /** D140 ★A：Soft/HW/Mem 断点分类计数。 */
  void breakpointStatsRequested();
  /** D141 ★A：复制带 breakCondition 的断点行。 */
  void copyConditionalBreakpointsRequested();
  /** D142 ★A：有条件/无条件断点计数。 */
  void conditionalBreakpointStatsRequested();
  /** D143 ★A：复制无 breakCondition 的断点行。 */
  void copyUnconditionalBreakpointsRequested();
  /** D145 ★A：导出 Soft 断点行到 txt。 */
  void exportSoftBreakpointsRequested();
  /** D147 ★A：导出 HW/HW-W 断点行到 txt。 */
  void exportHwBreakpointsRequested();
  /** D149 ★A：导出 Mem-* 断点行到 txt。 */
  void exportMemBreakpointsRequested();
  /** D151 ★A：确认后清除全部 breakCondition。 */
  void clearAllBreakpointConditionsRequested();
  /** D152 ★A：导出无 breakCondition 的断点行。 */
  void exportUnconditionalBreakpointsRequested();
  /** D153 ★A：导出带 breakCondition 的断点行。 */
  void exportConditionalBreakpointsRequested();
  /** D155 ★A：复制 Soft 行首个 0x 址。 */
  void copySoftBreakpointAddressesRequested();
  /** D156 ★A：复制 HW/HW-W 行首个 0x 址。 */
  void copyHwBreakpointAddressesRequested();
  /** D157 ★A：复制 Mem-* 行首个 0x 址。 */
  void copyMemBreakpointAddressesRequested();
  /** D158 ★A：剪贴板 → 指定址 breakCondition（页已解析选中行）。 */
  void pasteBreakpointConditionRequested(quint64 address);
  /** D159 ★A：复制选中断点的 breakCondition 文本（可空=无条件）。 */
  void copySelectedBreakpointConditionRequested(const QString& condition);
  /** D161 ★A：清除选中断点 breakCondition。 */
  void clearSelectedBreakpointConditionRequested(quint64 address);
  /** D162 ★A：导出 Soft 行首个 0x 址到 txt。 */
  void exportSoftBreakpointAddressesRequested();
  /** D163 ★A：导出 HW/HW-W 行首个 0x 址到 txt。 */
  void exportHwBreakpointAddressesRequested();
  /** D164 ★A：导出 Mem-* 行首个 0x 址到 txt。 */
  void exportMemBreakpointAddressesRequested();

protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  static bool parseHexAddr(const QString& token, quint64* out);
  bool parseAddrFromDisasmLine(const QString& line, quint64* out) const;
  /** R-671：解析行内 `→ 0xDEST` 跟跳目标。 */
  bool parseFollowTargetFromDisasmLine(const QString& line, quint64* out) const;
  /** 行助记符是否为 ret/retn/retf。 */
  bool isRetDisasmLine(const QString& line) const;
  /** Ctrl+滚轮：反汇字号（8–28），持久化。 */
  void applyDisasmFontSize(int pointSize);
  bool parseAddrFromBpRow(const QString& row, quint64* out) const;
  /** highlightCip=0 → 不高亮；否则匹配该址行为 CIP 行。 */
  void fillDisasmList(const QStringList& disasmLines, quint64 highlightCip = 0,
                      quint64 focusAddr = 0, bool forcePinCip = false);
  /** G-CPU-STEPSTABLE：CIP 已在当前窗内则只挪 ▶，不 clear 整表（步过防闪）。
   *  控制流落地（行距>1）时仍把 ▶ 滚到视口上约 1/3（G-CPU-CIPTHIRD）。 */
  bool tryMoveCipHighlightInPlace(quint64 newCip);
  /** R-484：就地滚到 CIP 高亮行；找不到则 emit scrollToCipHighlightRequested。 */
  void scrollToCipHighlight();
  int currentPatchPanelIndex() const;
  void onDisasmScroll(int value);
  void requestDisasmExtendTop();
  void requestDisasmExtendBottom();
  void maybeKickDisasmExtend();
  void maybeKickCpuDockExtend();
  quint64 disasmViewportTopAddr() const;
  void keepDisasmViewAtAddr(quint64 visAddr);
  /** FB-CPU 加厚：跟跳栈后退/前进（侧栏箭头）。 */
  void updateDisasmNavButtons();
  void navigateDisasmHistory(int delta);
  /** D104 ★A：按 bpFilterEdit_ 重刷断点列表。 */
  void applyBreakpointFilter();
  void refreshLogBpHitSummary();
  void refreshLogBpHitBar();
  bool selectedLogBreakpointAddr(quint64* out);
  /** D106 ★A：按 moduleFilterEdit_ 重刷模块索引。 */
  void applyModuleFilter();
  QTreeWidgetItem* moduleItemFromSelection() const;
  QTreeWidgetItem* findModuleItem(quint64 base) const;
  quint64 moduleBaseFromItem(const QTreeWidgetItem* item) const;
  /** D108 ★A：按 threadFilterEdit_ 重刷线程列表。 */
  void applyThreadFilter();
  void setupTracePanel(QVBoxLayout* left);
  void applyTraceFilter();
  void setupSymbolSourcePanel(QVBoxLayout* left);
  void applySymbolTreeFilter();
  void setupThrPanels(QVBoxLayout* left, QVBoxLayout* sessionLay);
  void setupHndPanels(QVBoxLayout* left);
  void applyHandleTypeFilter();
  void applyTcpFilter();
  void applySehFilter();
  void applyPatchFilter();
  void applyNotesFilter();
  void applyBookmarksFilter();
  void applyLabelsFilter();
  void applyStringsFilter();
  void applyUtf16Filter();
  void applyRecentFilter();
  void showXrefStatus(const QString& text);
  void applyXrefIncomingFilter();
  void applyXrefOutgoingFilter();
  void setupMemPanel(QVBoxLayout* left);
  void applyMemoryMapFilter();
  void setupLdrPanel(QVBoxLayout* left);
  void applyLdrFilter();
  QString listWidgetPlainText(QListWidget* w) const;
  void hidePageCommandChrome();
  void showStopContextTab(QWidget* page);
  void setupObjectContextMenus();
  /** G-REG-CTX：解析 `RIP DEADBEEF` / 通用寄存器行。 */
  bool parseRegLine(const QString& line, QString* nameOut, quint64* valueOut) const;
  void applyRegsChromeTheme();
  void followCurrentRegToDisasm();
  void editCurrentRegValue();
  static void addMenuActionForButton(QMenu* menu, QPushButton* btn);

  QTabWidget* stopContextTabs_ = nullptr;
  QWidget* stopTabModules_ = nullptr;
  QWidget* stopTabThreads_ = nullptr;
  QWidget* stopTabStack_ = nullptr;
  QWidget* banner_ = nullptr;
  QPushButton* enterDebugBtn_ = nullptr;
  QWidget* bpSuiteBar_ = nullptr;  // FB-BP：命令汇（已隐藏，供菜单/右键触发）
  QWidget* bpFilterHost_ = nullptr;  // G-UX：细筛勾选，默认折叠
  QWidget* hiddenChromeHost_ = nullptr;
  QTabWidget* extraTabs_ = nullptr;
  QVector<QPair<QString, QList<QPushButton*>>> extraPanelBtns_;
  QMenu* bpArchiveMenu_ = nullptr;
  QMenu* viewToolsMenu_ = nullptr;
  QWidget* moduleCmdRow_ = nullptr;
  QWidget* threadCmdRow_ = nullptr;
  QWidget* tebCmdRow_ = nullptr;
  QWidget* stackSlotCmdRow_ = nullptr;
  QWidget* callStackCmdRow_ = nullptr;
  QWidget* sehCmdRow_ = nullptr;
  QWidget* xrefIncomingCmdRow_ = nullptr;
  QWidget* xrefOutgoingCmdRow_ = nullptr;
  QWidget* memCmdRow_ = nullptr;
  QWidget* cipCmdRow_ = nullptr;
  QWidget* viewCmdRow_ = nullptr;
  QWidget* disasmFatNavHost_ = nullptr;  // G-UX：跟跳/复制条，菜单与右键触发
  QWidget* bpArchiveRow_ = nullptr;
  QPushButton* setRegBtn_ = nullptr;
  QPushButton* setGprBtn_ = nullptr;          // G-CPU-REG
  QPushButton* segBaseDumpBtn_ = nullptr;     // G-CPU-BASE：跟这段
  QPushButton* regValDumpBtn_ = nullptr;      // G-MEM-VAL：跟这个值
  QPushButton* regValCopyBtn_ = nullptr;      // G-T5-WALK：复制这个值
  QPushButton* regValScanBtn_ = nullptr;      // G-T3-SCAN：扫这个值
  QPushButton* disasmNavCopyBtn_ = nullptr;   // G-CPU-NAV
  QPushButton* disasmNavExportBtn_ = nullptr; // G-CPU-NAV
  QPushButton* deleteBpBtn_ = nullptr;
  QPushButton* clearAllBpBtn_ = nullptr;
  QPushButton* condBpBtn_ = nullptr;
  QPushButton* pasteCondBtn_ = nullptr;  // D158 ★A
  QPushButton* hwBpBtn_ = nullptr;
  QPushButton* hwWriteBpBtn_ = nullptr;
  QPushButton* memBpBtn_ = nullptr;
  QLineEdit* moduleFilterEdit_ = nullptr;
  QTreeWidget* modules_ = nullptr;  // G-MOD-TREE：DLL 名优先 + 导入/导出子树
  QLineEdit* symbolFilterEdit_ = nullptr;
  QTreeWidget* symbolTree_ = nullptr;
  QStringList allSymbolFlatRows_;
  QLineEdit* ldrFilterEdit_ = nullptr;
  QListWidget* ldrModules_ = nullptr;
  QStringList allLdrRows_;
  QCheckBox* traceColModuleBox_ = nullptr;
  QCheckBox* traceColRawBox_ = nullptr;
  QCheckBox* traceFollowBox_ = nullptr;
  QCheckBox* traceOnlyModuleBox_ = nullptr;
  QCheckBox* traceCallJmpBox_ = nullptr;      // G-TR-CF  // R-821
  QPushButton* traceFollowTargetBtn_ = nullptr;  // G-TR-TGT
  QPushButton* traceBranchNextBtn_ = nullptr;   // G-TR-NEXT：下一笔在目标吗
  QPushButton* traceFollowNextBtn_ = nullptr;   // G-TR-NXTGO：跟下一笔
  QPushButton* traceFollowPrevBtn_ = nullptr;   // G-TR-PREV：跟上一笔
  QLineEdit* traceFilterEdit_ = nullptr;
  QLabel* traceCapacityLabel_ = nullptr;
  QListWidget* traceList_ = nullptr;
  QStringList allTraceRows_;
  QString traceCurrentModuleName_;  // R-821
  QListWidget* tebList_ = nullptr;
  QLineEdit* handleTypeFilterEdit_ = nullptr;
  QListWidget* handleTypeList_ = nullptr;
  QListWidget* fileIoList_ = nullptr;
  QWidget* fileIoCmdRow_ = nullptr;  // 开/停监控行；禁 park
  QPushButton* fileIoStartBtn_ = nullptr;
  QPushButton* fileIoStopBtn_ = nullptr;
  QCheckBox* fileIoHideModulesBox_ = nullptr;  // 默认藏 DLL/EXE 装载
  QCheckBox* fileIoPathOnlyBox_ = nullptr;     // 默认只看带路径（藏纯 h=）
  /** G-HND-FILEIO-DOCK */
  QDockWidget* fileIoDock_ = nullptr;
  QTableWidget* fileIoDockTable_ = nullptr;
  QPlainTextEdit* fileIoDockPreview_ = nullptr;
  QLabel* fileIoDockTitle_ = nullptr;
  QVector<FileIoEventUi> fileIoEvents_;  // 原始环快照
  QVector<FileIoEventUi> fileIoVisible_;
  QStringList allHandleTypeRows_;
  QLineEdit* pdbPathEdit_ = nullptr;
  QPlainTextEdit* sourcePanel_ = nullptr;
  QStringList sourceBack_;                 // G-SRC-BACK：上一份提示
  bool sourceApplyingBack_ = false;
  QListWidget* stackSlotList_ = nullptr;
  QTableWidget* callStackTable_ = nullptr;  // G-CALL-GUI：多列调用栈
  QSplitter* callStackCols_ = nullptr;       // G-CALL-COLS：按线程横排
  /** G-CALL-INF / CLOSE / MOVE：动态旁观列（不封顶；× / ←→）。 */
  struct CallStackPeekSlot {
    QWidget* col = nullptr;
    QWidget* head = nullptr;
    QLabel* caption = nullptr;
    QPushButton* leftBtn = nullptr;
    QPushButton* rightBtn = nullptr;
    QPushButton* popBtn = nullptr;  // G-CALL-POP / G-CALL-DOCK：停靠窗
    QPushButton* closeBtn = nullptr;
    QListWidget* list = nullptr;
    quint32 tid = 0;
  };
  /** G-CALL-DOCK：旁观停靠窗（同 TID 闸停同步刷）。 */
  struct PeekDockSlot {
    quint32 tid = 0;
    QDockWidget* dock = nullptr;
    QListWidget* list = nullptr;
    QLabel* titleLab = nullptr;  // G-CALL-DOCK-BTN：自定义标题
  };
  void refreshPeekSlotChrome(int index);
  QVector<CallStackPeekSlot> callStackPeeks_;
  QVector<PeekDockSlot> peekDocks_;
  int peekDragFrom_ = -1;
  QPoint peekDragStart_;
  void ensurePeekSlot(int index);
  void setPeekSlotRows(int index, const QStringList& rows, quint32 tid);
  QString peekSlotTitle(int index, quint32 tid) const;
  int peekIndexForHead(QObject* obj) const;
  void openOrRaisePeekDock(int peekIndex);
  void syncPeekDock(quint32 tid, QListWidget* srcList);
  void copyPeekListTo(QListWidget* dst, QListWidget* src);
  void savePeekDockGeometry(quint32 tid, QDockWidget* dock) const;
  void restorePeekDockGeometry(quint32 tid, QDockWidget* dock) const;
  Qt::DockWidgetArea peekDockArea(quint32 tid) const;
  QListWidget* callStackActionList_ = nullptr;     // 跟返回/跟栈/看槽用最近点过的那一列
  QLabel* callStackCaption_ = nullptr;             // G-THR-TID：这叠帧属于哪条线程
  QPushButton* callStackFollowRetBtn_ = nullptr;  // G-THR-RET：跟返回
  QPushButton* callStackFollowSpBtn_ = nullptr;   // G-THR-SP：跟栈
  QPushButton* callStackFollowArgBtn_ = nullptr;  // G-CALL-FOLLOWARG：跟参（=参1）
  QPushButton* callStackFollowArgNBtn_[4] = {};   // G-CALL-ARGN：参1～参4
  QPushButton* callStackArgsBtn_ = nullptr;       // G-CALL-PARAM：看参弹窗
  QPushButton* callStackFrameSlotsBtn_ = nullptr; // G-THR-SLOT：看这一帧的槽
  QPushButton* callStackPeekBtn_ = nullptr;       // G-THR-PEEK：看这条线程的栈
  QPushButton* callStackPeekClearBtn_ = nullptr;  // G-THR-PAIR：收回旁观
  QPushButton* callStackPeekCopyBtn_ = nullptr;   // G-THR-COPY：复制旁观
  QPushButton* callStackPeekExportBtn_ = nullptr; // G-THR-XOUT：导出旁观
  QLineEdit* memoryMapFilterEdit_ = nullptr;
  QCheckBox* mapProtExecBox_ = nullptr;   // R-541
  QCheckBox* mapProtWriteBox_ = nullptr;  // R-542
  QCheckBox* mapProtReadBox_ = nullptr;   // R-543
  QListWidget* memoryMapList_ = nullptr;
  QStringList allMemoryMapRows_;
  QListWidget* privilegeList_ = nullptr;
  QLineEdit* tcpFilterEdit_ = nullptr;
  QListWidget* tcpList_ = nullptr;
  QStringList allTcpRows_;
  QLineEdit* sehFilterEdit_ = nullptr;
  QListWidget* sehList_ = nullptr;
  QStringList allSehRows_;
  QVector<quint64> allSehAddrs_;
  QLineEdit* patchFilterEdit_ = nullptr;
  QListWidget* patchList_ = nullptr;
  QStringList allPatchRows_;
  QLineEdit* notesFilterEdit_ = nullptr;
  QListWidget* notesList_ = nullptr;
  QStringList allNotesRows_;
  QLineEdit* bookmarksFilterEdit_ = nullptr;
  QListWidget* bookmarksList_ = nullptr;
  QStringList allBookmarksRows_;
  QLineEdit* labelsFilterEdit_ = nullptr;
  QListWidget* labelsList_ = nullptr;
  QStringList allLabelsRows_;
  QLineEdit* stringsFilterEdit_ = nullptr;
  QListWidget* stringsList_ = nullptr;
  QStringList allStringsRows_;
  QVector<quint64> allStringsAddrs_;
  QLineEdit* utf16FilterEdit_ = nullptr;
  QListWidget* utf16List_ = nullptr;
  QStringList allUtf16Rows_;
  QVector<quint64> allUtf16Addrs_;
  QLineEdit* recentFilterEdit_ = nullptr;
  QListWidget* recentList_ = nullptr;
  QStringList allRecentRows_;
  QStringList allModuleRows_;  // D106：过滤源
  QLineEdit* threadFilterEdit_ = nullptr;
  QListWidget* threads_ = nullptr;
  QStringList allThreadRows_;  // D108：过滤源
  QLineEdit* bpFilterEdit_ = nullptr;
  QCheckBox* bpCondOnlyBox_ = nullptr;    // D144 ★A
  QCheckBox* bpUncondOnlyBox_ = nullptr;  // D154 ★A
  QCheckBox* bpHitsOnlyBox_ = nullptr;    // R-921
  QCheckBox* bpDisabledOnlyBox_ = nullptr;  // R-981
  QCheckBox* bpEnabledOnlyBox_ = nullptr;   // R-1061
  QCheckBox* bpCondErrOnlyBox_ = nullptr;   // R-1191
  QCheckBox* bpSoftOnlyBox_ = nullptr;    // D146 ★A
  QCheckBox* bpHwOnlyBox_ = nullptr;      // D148 ★A
  QCheckBox* bpMemOnlyBox_ = nullptr;     // D150 ★A
  QCheckBox* bpLogOnlyBox_ = nullptr;     // G-BP-LOG
  QTabBar* bpKindTabs_ = nullptr;         // Soft/HW/Mem/日志 分栏
  QListWidget* breakpoints_ = nullptr;
  QLabel* bpHitSummary_ = nullptr;
  QListWidget* bpHitBar_ = nullptr;
  /** 断点等内容宿主（进左右竖条侧栏，不进主舞台）。 */
  QWidget* bpPane_ = nullptr;
  QWidget* regsHost_ = nullptr;
  QWidget* navHost_ = nullptr;
  QWidget* disasmHost_ = nullptr;
  /** JetBrains/AS 式左右竖条侧栏（二级面）。 */
  IdeSideRail* leftRail_ = nullptr;
  IdeSideRail* rightRail_ = nullptr;
  QSplitter* debugBodySplit_ = nullptr;  // G-UX-SPLIT-DISASM：左 | 反汇 | 右
  /** 旧 Dock 槽位保留指针（旁观/反汇 Dock 仍用 QDockWidget；主二级面改竖条）。 */
  QDockWidget* bpDock_ = nullptr;
  QDockWidget* regsDock_ = nullptr;
  QDockWidget* ctxDock_ = nullptr;
  QDockWidget* navDock_ = nullptr;
  bool debugDocksActive_ = false;
  bool bpDockWanted_ = true;
  bool regsDockWanted_ = true;
  bool ctxDockWanted_ = false;
  bool navDockWanted_ = false;
  void ensureDebugToolDocks();
  void ensureDebugSideRails();
  /** G-UX-SPLIT-DISASM：按左右栏展开态同步 Splitter 宽。 */
  void syncDebugBodySplit();
  void wireDebugDockToggle(QDockWidget* dock, const QString& settingsKey, bool* wantedOut);
  bool bpRowsUpdating_ = false;
  QStringList allBreakpointRows_;  // D104：过滤源
  /** 反汇状态列断点标记：址集合（禁用另记 ○）。 */
  QSet<quint64> disasmBpAddrs_;
  QSet<quint64> disasmBpDisabledAddrs_;
  void rebuildDisasmBpAddrSets();
  /** G-CPU-COLS：状态 | 地址 | 反汇 | 备注（备注持久化）。 */
  QTableWidget* disasm_ = nullptr;
  enum DisasmCol { kDisasmColStatus = 0, kDisasmColAddr = 1, kDisasmColInsn = 2, kDisasmColNote = 3 };
  QString disasmCombinedLine(int row) const;
  quint64 disasmAddrAtRow(int row) const;
  int disasmFindRowByAddr(quint64 addr) const;
  void disasmSetRowStatus(int row, const QString& status);
  void disasmStyleCipRow(int row, bool on);
  void disasmStyleFocusRow(int row, bool on);
  std::function<QString(quint64)> sessionNoteQuery_;
  std::function<void(quint64, const QString&)> sessionNoteCommit_;
  /** G-CPU-DOCK：反汇独立停靠窗（闸停同步主列表）。 */
  QDockWidget* cpuDisasmDock_ = nullptr;
  QListWidget* cpuDisasmDockList_ = nullptr;
  QLabel* cpuDisasmDockTitle_ = nullptr;
  QLabel* cpuDisasmDockXmod_ = nullptr;  // G-CPU-XMOD：跨模块跟跳提示
  QListWidget* cpuDisasmDockXmodList_ = nullptr;  // G-CPU-XMOD-LIST：跨模边表
  bool cpuDockExtendPending_ = false;    // G-CPU-DOCK-CACHE：Dock 发起的续解
  bool cpuDockDetached_ = false;         // G-CPU-DOCK-PAGE：与主列表脱钩
  quint64 cpuDockPinAddr_ = 0;           // 续解后钉住的址
  quint64 cpuDockFocusAddr_ = 0;         // G-CPU-DOCK-FOCUS：脱钩独立 ◇
  QVector<QPair<QString, quint64>> cpuDockXmodEdges_;  // G-CPU-XMOD-GO / LIST
  QStringList cpuXmodLastEdges_;  // G-CPU-XMOD-REOPEN
  void openOrRaiseCpuDisasmDock();
  void syncCpuDisasmDock();
  void refreshFileIoDockTable();
  void onFileIoDockSelectionChanged();
  void applyFileIoFilter();
  static bool fileIoPathLooksLikeModule(const QString& path);
  static QString formatFileIoHexPreview(const QByteArray& bytes);
  void refreshCpuDockXmodFromList();
  void refreshCpuDockCipHighlight();  // G-CPU-DOCK-CIP / FOCUS
  void scrollCpuDockToCip();          // G-CPU-DOCK-CIP
  void onCpuDisasmDockScroll(int value);
  void onCpuDisasmDockCurrentChanged();  // G-CPU-DOCK-FOCUS
  void requestCpuDockExtendTop();
  void requestCpuDockExtendBottom();
  QString moduleShortNameAt(quint64 addr) const;
  std::function<bool(quint64)> sessionFnStartQuery_;  // G-CPU-FNMARK
  std::function<bool(quint64, quint64*, quint64*)> sessionFnRangeQuery_;  // G-CPU-FNENDMARK
  std::function<bool(quint64)> sessionFnExclusiveEndQuery_;
  QPushButton* disasmNavBackBtn_ = nullptr;  // FB-CPU 加厚：←
  QPushButton* disasmNavFwdBtn_ = nullptr;   // FB-CPU 加厚：→
  QPushButton* disasmFollowBtn_ = nullptr;   // R-672：跟跳目标
  QPushButton* disasmNavFromBtn_ = nullptr;  // G-CPU-FROM：跟来处
  QPushButton* disasmRunToBtn_ = nullptr;    // G-CPU-RUN：跑到这里
  QPushButton* disasmDumpLineBtn_ = nullptr; // G-MEM-LINE：Dump 这一行
  QPushButton* disasmMarkFnBtn_ = nullptr;   // G-CPU-FN：记成函数
  QPushButton* disasmFnStartBtn_ = nullptr;  // G-CPU-FNGO：跟到起点
  QPushButton* disasmFnEndBtn_ = nullptr;    // G-CPU-FNEND：跟到结尾
  QTreeWidget* disasmNavHistoryTree_ = nullptr;  // G-NAV-TREE：来处嵌套三列跟跳树
  QLineEdit* disasmGotoEdit_ = nullptr;          // R-861：转到地址
  QPushButton* disasmReturnCipBtn_ = nullptr;    // 薄条：回到 CIP
  QLabel* insnHelpLabel_ = nullptr;          // R-443：当前行助记符帮助
  QLabel* cipBannerLabel_ = nullptr;         // R-483：CIP 行号（进底栏，不占中槽）
  quint64 lastHighlightCip_ = 0;
  /** 主列表跟跳焦点（◇）；refreshSessionFunctionMarks 用，勿仅靠 Dock 脱钩址。 */
  quint64 lastDisasmFocusAddr_ = 0;
  /** G-CPU-VIRT：模块虚拟滚（对标 NovusDbg tableOffset）。 */
  bool disasmVirtEnabled_ = true;
  quint64 disasmVirtBase_ = 0;
  quint64 disasmVirtSize_ = 0;
  bool disasmVirtScrollGuard_ = false;
  quint64 disasmVirtLastPageVa_ = 0;
  QScrollBar* disasmVirtBar_ = nullptr;  // 模块 RVA 条（与表内行滚分离）
  static constexpr quint64 kDisasmVirtUnit = 16;  // 滚条一格 = 16 字节 RVA
  void configureDisasmVirtScrollBar(quint64 firstVa);
  int disasmFontPt_ = 12;
  QVector<quint64> disasmNavHistory_;
  QVector<QString> disasmNavInsn_;
  QVector<quint64> disasmNavFrom_;  // G-CPU-FROM：0 = 这一跳没有来处
  QVector<quint64> disasmNavTo_;    // G-CPU-TO：0 = 这一窗首条没有直接目标
  QPushButton* disasmNavToBtn_ = nullptr;
  quint64 disasmNavPendingFrom_ = 0;
  int disasmNavIndex_ = -1;
  bool disasmNavApplying_ = false;
  int disasmNavIndexBeforeApply_ = -1;
  void refreshDisasmNavHistoryList();
  int selectedNavHistoryRow() const;
  QString disasmNavHistoryLine(int index) const;
  QString currentWindowFirstInsn() const;
  QPlainTextEdit* regs_ = nullptr;
  QString lastRegsText_;  // R-571：变化高亮基线
  QSet<QString> regsChangedKeys_;
  QSet<QString> selectedRegReads_;
  QSet<QString> selectedRegWrites_;
  void applyRegsTextWithChangeHighlight(const QString& regsText);
  void refreshRegsExtraSelections(bool scrollToCip = false);
  QComboBox* xrefMatchModeCombo_ = nullptr;  // 代码入边 / 数据引用 / 字符串 / 裸指针
  QComboBox* xrefScopeCombo_ = nullptr;
  QPushButton* xrefFindBtn_ = nullptr;
  QPushButton* xrefAnalyzeBtn_ = nullptr;
  QLabel* xrefStatus_ = nullptr;
  QListWidget* xrefIncoming_ = nullptr;
  QListWidget* xrefOutgoing_ = nullptr;
  QLineEdit* xrefIncomingFilterEdit_ = nullptr;
  QLineEdit* xrefOutgoingFilterEdit_ = nullptr;
  QStringList allXrefIncomingRows_;
  QStringList allXrefOutgoingRows_;
  bool xrefBusy_ = false;
  QLabel* status_ = nullptr;
  QString chromeHint_;
  void setChromeHint(const QString& hint);
  /** 已进「断开·最后一帧只读」；防 setPausedShellEnabled 与标题刷新互刷死循环 */
  bool disconnectedReadonly_ = false;
  bool bpUiEnabled_ = false;
  bool pauseUiEnabled_ = false;
  bool disasmLoading_ = false;
  bool disasmBottomLatch_ = false;
  bool disasmTopLatch_ = false;
  /** G-CPU-STEPCENTER：用户滚过反汇后，下次 CIP 刷新居中（不钉旧高度）。 */
  bool disasmUserScrolled_ = false;
  quint64 disasmExtendJobId_ = 0;
};
