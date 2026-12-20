#pragma once

#include <QMainWindow>
#include <QPointer>
#include <functional>

class QDialog;
class QPlainTextEdit;

class SessionState;
class BottomStatusPanel;
class AttachEmptyPage;
class DebugModePage;
class ScanModePage;
class InspectModePage;
class SettingsModePage;
class InspectHostBridge;
class DebugBackendClient;
class ScanWorkerClient;
class AddressTableClient;
class McpBridge;
class QStackedWidget;
class QTabBar;
class QAction;

class QCloseEvent;

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(QWidget* parent = nullptr);

protected:
  void closeEvent(QCloseEvent* event) override;

private slots:
  void refreshSessionChrome();
  void onAttach();
  void onOpenFileDebug();
  void onOpenFileDebugOptions();
  void onDetachAnchorOrDebug();
  void onStopDebug();
  void onEnterDebug();
  void onContinue();
  void onPause();
  void onStepOver();
  void onStepInto();
  void onStepOut();
  void onModeChanged(int index);
  void onGreyCapability(const QString& ledgerId, const QString& title);
  void onStartScan(const QString& value, int widthIndex, int firstMode);
  void onNextScan(const QString& value, int widthIndex, int nextMode);
  void onBreakpointAddressRequested(quint64 addr);
  void onLogBreakpointAddressRequested(quint64 addr);
  void onLogBreakpointMessageRequested(quint64 addr);
  void onRememberLogBreakpointMessageRequested(quint64 addr);
  void onApplyRememberedLogBreakpointMessageRequested(quint64 addr);
  void onHardwareBreakpointAddressRequested(quint64 addr);
  void onHardwareWriteBreakpointAddressRequested(quint64 addr, quint32 sizeBytes);
  void onHardwareAccessBreakpointAddressRequested(quint64 addr, quint32 sizeBytes);
  void onDebugEventBreakOptionsRequested();
  /** G-BP-SAVE：从 QSettings 灌异常过滤 / 自定义码表。 */
  void loadDebugEventBreakOptionsFromSettings();
  /** G-BP-SAVE：把当前异常过滤 / 自定义码表写入 QSettings。 */
  void saveDebugEventBreakOptionsToSettings() const;
  void onMemoryBreakpointRequested(quint64 base, quint64 sizeBytes, int kind);
  void onDeleteBreakpointRequested(quint64 addr);
  void onBreakpointConditionRequested(quint64 addr, const QString& expression);
  void showCapabilityLedger();
  void openSettingsDialog();
  void onExportLog();
  void onDebugStopped(const QStringList& disasm, const QString& regs, const QString& reason,
                     quint64 cip = 0);

private:
  void buildUi();
  void buildMenus();
  bool isAttached() const;
  bool isDebugging() const;
  /** SEH 小白工作台（菜单 / CapLeaf / 异常停询问共用）。 */
  void openSehWorkspace();
  /** 异常闸停时按设置询问是否打开 SEH。 */
  void maybeOfferSehOnExceptionStop(const QString& reason);
  /** 可更新技巧卡：读 JSON，一键落到程序动作。 */
  void openDebugTipsWorkspace();
  /** 技巧卡动作当前是否可点（不执行）；whyNot 写不可点原因。 */
  bool canRunDebugTipAction(const QString& actionId, QString* whyNot = nullptr) const;
  /** 执行技巧卡 action id（open_seh / open_graph / …）。 */
  bool runDebugTipAction(const QString& actionId, QString* errOut = nullptr);
  void startInitDebugFromFile(bool askOptions);
  /** 有会话/待调试路径时自动灌 W-01 PE（补「有路径则一屏」）。 */
  void tryLoadPeFromSession();
  void refreshStoppedLightPanels();
  void refreshStoppedAuxPanels();
  /**
   * FB-MapDump：分栏 Map|Dump 工作台（左区分区可点 → 右 Dump；非整页糊文本）。
   * @param initialDumpAddr 0=优先 CIP（调试中）否则 Map 首区
   */
  void showMapDumpWorkspace(quint64 initialDumpAddr = 0);
  /** 伪代码工具窗（非模态；可与主窗并行）。 */
  void openPseudocodeWorkspace();
  /** 控制流图工具窗（非模态）。 */
  void openGraphWorkspace();
  /** G-T2-DUMP：工作台开着时跟到当前指令。 */
  void followOpenDumpToCip();
  /** 视图工具批125/185：独立方法避免 MSVC C1061 块嵌套过深。 */
  bool tryToolActionBatch125(const QString& id);
  bool tryToolActionBatch185(const QString& id);
  bool tryToolActionBatch265(const QString& id);
  bool tryToolActionBatch415(const QString& id);
  bool tryToolActionBatch665(const QString& id);
  bool tryToolActionBatch1015(const QString& id);
  bool tryToolActionBatch1515(const QString& id);
  bool tryToolActionBatch2065(const QString& id);
  bool tryToolActionBatch2415(const QString& id);
  void showToolTextDialog(const QString& title, const QString& body);
  /**
   * 迷你汇编两项编辑（独立浮动窗）：十六进制 + 汇编指令；
   * 选「用…写回」后回调 onChosen（取消或空输入不回调）。
   */
  void promptAssembleTwoFields(quint64 addr, int slot, const QString& curInsn,
                               const QString& curHex,
                               const std::function<void(const QString&)>& onChosen);
  quint64 toolTipAddr() const;
  bool toolJumpViewAt(quint64 addr, const QString& tag);

  SessionState* session_ = nullptr;
  DebugBackendClient* debugBackend_ = nullptr;
  QString rememberedLogMessage_;
  ScanWorkerClient* scanWorker_ = nullptr;
  AddressTableClient* addressTable_ = nullptr;
  McpBridge* mcpBridge_ = nullptr;

  QTabBar* modeBar_ = nullptr;
  QStackedWidget* modes_ = nullptr;
  AttachEmptyPage* emptyPage_ = nullptr;
  DebugModePage* debugPage_ = nullptr;
  ScanModePage* scanPage_ = nullptr;
  InspectModePage* inspectPage_ = nullptr;
  SettingsModePage* settingsPage_ = nullptr;
  InspectHostBridge* hostBridge_ = nullptr;
  BottomStatusPanel* bottom_ = nullptr;

  /** G-UX：运行条 = 附加/打开/进入调试 + 继续/暂停/步过。 */
  QAction* actAttach_ = nullptr;
  QAction* actOpenFile_ = nullptr;
  QAction* actContinue_ = nullptr;
  QAction* actPause_ = nullptr;
  QAction* actStep_ = nullptr;
  QAction* actStepInto_ = nullptr;
  QAction* actStepOut_ = nullptr;
  QAction* actEnterDebug_ = nullptr;
  QAction* actToggleBottom_ = nullptr;

  int lastModeIndex_ = 0;
  quint64 stopRefreshGen_ = 0;
  quint64 auxFilledGen_ = 0;
  quint64 lightFilledGen_ = 0;
  /** 反汇续页异步：与 DebugModePage::disasmExtendJobId 对照丢弃过期结果。 */
  void runDisasmExtendAsync(bool backward, bool dock, quint64 edgeAddr);

  QPointer<QDialog> mapDumpDlg_;
  QPointer<QDialog> mapDumpDlg2_;
  QPointer<QDialog> pseudoDlg_;
  QPointer<QPlainTextEdit> pseudoView_;
  QPointer<QDialog> graphDlg_;
  std::function<void(quint64)> mapDumpFill_;
};
