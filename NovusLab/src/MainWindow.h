#pragma once

#include <QMainWindow>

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

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(QWidget* parent = nullptr);

private slots:
  void refreshSessionChrome();
  void onAttach();
  void onDetachAnchorOrDebug();
  void onStopDebug();
  void onEnterDebug();
  void onContinue();
  void onPause();
  void onStepOver();
  void onStepInto();
  void onModeChanged(int index);
  void onGreyCapability(const QString& ledgerId, const QString& title);
  void onStartScan(const QString& value, int widthIndex, int firstMode);
  void onNextScan(const QString& value, int widthIndex, int nextMode);
  void onBreakpointAddressRequested(quint64 addr);
  void onHardwareBreakpointAddressRequested(quint64 addr);
  void onHardwareWriteBreakpointAddressRequested(quint64 addr, quint32 sizeBytes);
  void onMemoryBreakpointRequested(quint64 base, quint64 sizeBytes, int kind);
  void onDeleteBreakpointRequested(quint64 addr);
  void onBreakpointConditionRequested(quint64 addr, const QString& expression);
  void showCapabilityLedger();
  void onExportLog();

private:
  void buildUi();
  void buildMenus();
  bool isAttached() const;
  bool isDebugging() const;
  /** 有会话/待调试路径时自动灌 W-01 PE（补「有路径则一屏」）。 */
  void tryLoadPeFromSession();

  SessionState* session_ = nullptr;
  DebugBackendClient* debugBackend_ = nullptr;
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

  QAction* actContinue_ = nullptr;
  QAction* actPause_ = nullptr;
  QAction* actStep_ = nullptr;
  QAction* actStepInto_ = nullptr;
  QAction* actEnterDebug_ = nullptr;

  int lastModeIndex_ = 0;
};
