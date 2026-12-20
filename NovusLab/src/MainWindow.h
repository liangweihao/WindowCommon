#pragma once

#include <QMainWindow>
#include <QPointer>
#include <functional>

class QDialog;

class SessionState;
class BottomStatusPanel;
class AttachEmptyPage;
class DebugModePage;
class ScanModePage;
class InspectModePage;
class InspectHostBridge;
class DebugBackendClient;
class ScanWorkerClient;
class AddressTableClient;
class QLabel;
class QStackedWidget;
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
  void onExportLog();
  void onDebugStopped(const QStringList& disasm, const QString& regs, const QString& reason);

private:
  void buildUi();
  void buildMenus();
  bool isAttached() const;
  bool isDebugging() const;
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
  quint64 toolTipAddr() const;
  bool toolJumpViewAt(quint64 addr, const QString& tag);

  SessionState* session_ = nullptr;
  DebugBackendClient* debugBackend_ = nullptr;
  QString rememberedLogMessage_;
  ScanWorkerClient* scanWorker_ = nullptr;
  AddressTableClient* addressTable_ = nullptr;

  QLabel* sessionBar_ = nullptr;
  QStackedWidget* modes_ = nullptr;
  AttachEmptyPage* emptyPage_ = nullptr;
  DebugModePage* debugPage_ = nullptr;
  ScanModePage* scanPage_ = nullptr;
  InspectModePage* inspectPage_ = nullptr;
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

  QPointer<QDialog> mapDumpDlg_;
  QPointer<QDialog> mapDumpDlg2_;
  std::function<void(quint64)> mapDumpFill_;
};
