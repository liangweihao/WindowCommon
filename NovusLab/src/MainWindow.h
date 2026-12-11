#pragma once

#include <QMainWindow>

class SessionState;
class BottomStatusPanel;
class AttachEmptyPage;
class DebugModePage;
class ScanModePage;
class InspectModePage;
class DebugBackendClient;
class ScanWorkerClient;
class QLabel;
class QStackedWidget;

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(QWidget* parent = nullptr);

private slots:
  void refreshSessionChrome();
  void onAttach();
  void onDetach();
  void onModeChanged(int index);
  void onGreyCapability(const QString& ledgerId, const QString& title);
  void onStartScan(const QString& value);
  void showCapabilityLedger();

private:
  void buildUi();
  void buildMenus();
  bool isAttached() const;

  SessionState* session_ = nullptr;
  DebugBackendClient* debugBackend_ = nullptr;
  ScanWorkerClient* scanWorker_ = nullptr;

  QLabel* sessionBar_ = nullptr;
  QStackedWidget* modes_ = nullptr;
  AttachEmptyPage* emptyPage_ = nullptr;
  DebugModePage* debugPage_ = nullptr;
  ScanModePage* scanPage_ = nullptr;
  InspectModePage* inspectPage_ = nullptr;
  BottomStatusPanel* bottom_ = nullptr;

  int lastModeIndex_ = 0;
};
