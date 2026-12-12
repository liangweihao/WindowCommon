#include "MainWindow.h"

#include "SessionState.h"
#include "backend/DebugBackendClient.h"
#include "backend/ScanWorkerClient.h"
#include "backend/AddressTableClient.h"
#include "pages/AttachEmptyPage.h"
#include "pages/DebugModePage.h"
#include "pages/InspectModePage.h"
#include "pages/ScanModePage.h"
#include "widgets/BottomStatusPanel.h"
#include "widgets/ProcessPickerDialog.h"

#include <QFileInfo>

#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  session_ = new SessionState(this);
  debugBackend_ = new DebugBackendClient(this);
  scanWorker_ = new ScanWorkerClient(this);
  addressTable_ = new AddressTableClient(this);

  setWindowTitle(QStringLiteral("NovusLab"));
  resize(1280, 800);
  buildMenus();
  buildUi();

  connect(session_, &SessionState::changed, this, &MainWindow::refreshSessionChrome);
  connect(session_, &SessionState::logLine, bottom_, &BottomStatusPanel::appendLog);
  connect(session_, &SessionState::problem, bottom_, &BottomStatusPanel::setProblem);
  connect(session_, &SessionState::taskStatus, bottom_, &BottomStatusPanel::setTaskStatus);
  connect(debugBackend_, &DebugBackendClient::log, bottom_, &BottomStatusPanel::appendLog);
  connect(scanWorker_, &ScanWorkerClient::log, bottom_, &BottomStatusPanel::appendLog);
  connect(scanWorker_, &ScanWorkerClient::scanStarted, this, [this]() {
    scanPage_->setScanRunning(true);
    bottom_->setTaskStatus(QStringLiteral("扫描进行中"));
  });
  connect(scanWorker_, &ScanWorkerClient::scanFinished, this, [this](const QStringList& rows) {
    scanPage_->setScanRunning(false);
    scanPage_->setResultsStub(rows);
    bottom_->setTaskStatus(QStringLiteral("无后台任务"));
  });
  connect(scanWorker_, &ScanWorkerClient::scanFailed, this, [this](const QString& reason) {
    scanPage_->setScanRunning(false);
    bottom_->setProblem(reason);
    bottom_->setTaskStatus(QStringLiteral("无后台任务"));
  });
  connect(addressTable_, &AddressTableClient::log, bottom_, &BottomStatusPanel::appendLog);
  connect(addressTable_, &AddressTableClient::failed, bottom_, &BottomStatusPanel::setProblem);
  connect(addressTable_, &AddressTableClient::rowsChanged, this, [this]() {
    scanPage_->setAddressTableRows(addressTable_->displayRows());
    const bool anyFrozen = [&]() {
      for (const auto& r : addressTable_->rows()) {
        if (r.frozen) return true;
      }
      return false;
    }();
    if (anyFrozen) {
      bottom_->setTaskStatus(QStringLiteral("地址表冻结中"));
    }
  });

  connect(debugBackend_, &DebugBackendClient::debugStarted, this, [this]() {
    session_->markDebugRunning();
  });
  connect(debugBackend_, &DebugBackendClient::debugStopped, this,
          [this](const QStringList& disasm, const QString& regs) {
            session_->markDebugPaused();
            debugPage_->setStoppedSnapshot(disasm, regs);
            modes_->setCurrentWidget(debugPage_);
          });
  connect(debugBackend_, &DebugBackendClient::debugContinued, this, [this]() {
    session_->markDebugRunning();
  });
  connect(debugBackend_, &DebugBackendClient::debugEnded, this, [this](bool targetAlive) {
    if (targetAlive) {
      session_->markDebugEndedKeepAnchor();
    } else {
      session_->markDebugEndedDisconnected();
    }
  });
  connect(debugBackend_, &DebugBackendClient::debugFailed, this, [this](const QString& reason) {
    bottom_->setProblem(reason);
    if (session_->isDebugging()) {
      session_->markDebugEndedKeepAnchor();
    }
  });

  refreshSessionChrome();
  bottom_->appendLog(QStringLiteral("NovusLab 壳启动 · Qt+MSVC · D41 Titan 接壳过渡"));
}

void MainWindow::buildMenus() {
  auto* fileMenu = menuBar()->addMenu(QStringLiteral("文件"));
  fileMenu->addAction(QStringLiteral("附加进程…"), this, &MainWindow::onAttach);
  fileMenu->addAction(QStringLiteral("脱离"), this, &MainWindow::onDetachAnchorOrDebug);
  fileMenu->addAction(QStringLiteral("停止调试"), this, &MainWindow::onStopDebug);
  fileMenu->addSeparator();
  fileMenu->addAction(QStringLiteral("退出"), this, &QWidget::close);

  auto* helpMenu = menuBar()->addMenu(QStringLiteral("帮助"));
  helpMenu->addAction(QStringLiteral("能力账本 / 未接通…"), this, &MainWindow::showCapabilityLedger);
}

void MainWindow::buildUi() {
  auto* central = new QWidget(this);
  auto* root = new QVBoxLayout(central);
  root->setContentsMargins(6, 6, 6, 6);

  auto* tool = new QToolBar(QStringLiteral("主工具"), this);
  addToolBar(tool);
  tool->addAction(QStringLiteral("附加"), this, &MainWindow::onAttach);
  tool->addAction(QStringLiteral("脱离"), this, &MainWindow::onDetachAnchorOrDebug);
  tool->addAction(QStringLiteral("停止调试"), this, &MainWindow::onStopDebug);
  tool->addSeparator();
  actEnterDebug_ = tool->addAction(QStringLiteral("进入调试"), this, &MainWindow::onEnterDebug);
  actContinue_ = tool->addAction(QStringLiteral("继续"), this, &MainWindow::onContinue);
  actPause_ = tool->addAction(QStringLiteral("暂停"));
  actStep_ = tool->addAction(QStringLiteral("步过"), this, &MainWindow::onStepOver);
  actEnterDebug_->setEnabled(false);
  actContinue_->setEnabled(false);
  actPause_->setEnabled(false);
  actStep_->setEnabled(false);

  sessionBar_ = new QLabel(this);
  sessionBar_->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  sessionBar_->setMargin(6);
  root->addWidget(sessionBar_);

  auto* modeBar = new QTabBar(this);
  modeBar->addTab(QStringLiteral("调试 A"));
  modeBar->addTab(QStringLiteral("扫描 B"));
  modeBar->addTab(QStringLiteral("检视 W"));
  modeBar->setExpanding(false);
  root->addWidget(modeBar);

  modes_ = new QStackedWidget(this);
  emptyPage_ = new AttachEmptyPage(this);
  debugPage_ = new DebugModePage(this);
  scanPage_ = new ScanModePage(this);
  inspectPage_ = new InspectModePage(this);

  modes_->addWidget(emptyPage_);
  modes_->addWidget(debugPage_);
  modes_->addWidget(scanPage_);
  modes_->addWidget(inspectPage_);
  root->addWidget(modes_, 1);

  bottom_ = new BottomStatusPanel(this);
  bottom_->setMinimumHeight(140);
  root->addWidget(bottom_);

  setCentralWidget(central);

  connect(modeBar, &QTabBar::currentChanged, this, &MainWindow::onModeChanged);
  connect(emptyPage_, &AttachEmptyPage::attachRequested, this, &MainWindow::onAttach);
  connect(emptyPage_, &AttachEmptyPage::openFileRequested, this, [this]() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("打开文件调试（仅记录路径）"), QString(),
        QStringLiteral("Executable (*.exe *.dll);;All (*.*)"));
    if (path.isEmpty()) return;
    if (!QFileInfo::exists(path)) {
      session_->markAttachFailed(QStringLiteral("文件不存在：%1").arg(path));
      return;
    }
    session_->setPendingDebugPath(path);
  });
  connect(debugBackend_, &DebugBackendClient::anchored, this,
          [this](const ProcessAnchorInfo& info) {
            QString path = info.path;
            if (path.isEmpty()) path = info.name;
            session_->completeAnchor(info.pid, path, info.arch);
            if (!info.pathNote.isEmpty()) {
              bottom_->setProblem(QStringLiteral("锚定成功，但%1").arg(info.pathNote));
            }
          });
  connect(debugBackend_, &DebugBackendClient::anchorFailed, this,
          [this](const QString& reason) { session_->markAttachFailed(reason); });
  connect(scanPage_, &ScanModePage::attachRequested, this, &MainWindow::onAttach);
  connect(scanPage_, &ScanModePage::startScanRequested, this, &MainWindow::onStartScan);
  connect(scanPage_, &ScanModePage::cancelScanRequested, this, [this]() {
    scanWorker_->cancel();
  });
  connect(scanPage_, &ScanModePage::addResultToTableRequested, this,
          [this](quint64 address, quint32 value) { addressTable_->addRow(address, value); });
  connect(scanPage_, &ScanModePage::tableSetValueRequested, this,
          [this](int index, quint32 value) { addressTable_->setValueAt(index, value); });
  connect(scanPage_, &ScanModePage::tableFreezeRequested, this,
          [this](int index, bool frozen) { addressTable_->setFrozenAt(index, frozen); });
  connect(scanPage_, &ScanModePage::tableRemoveRequested, this,
          [this](int index) { addressTable_->removeAt(index); });
  connect(debugPage_, &DebugModePage::enterDebugRequested, this, &MainWindow::onEnterDebug);
  connect(debugPage_, &DebugModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(scanPage_, &ScanModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(inspectPage_, &InspectModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(inspectPage_, &InspectModePage::loadPeRequested, this, [this]() {
    inspectPage_->setPeStubText(
        QStringLiteral("PE 概览（桩）\n下一步：链接 WindowCommon wc_pe_parse_file / memory\n"
                       "Machine: —\nSections: —\nImports(count only): —\n"));
    bottom_->appendLog(QStringLiteral("W-01 PE 桩刷新（未链 wc_pe）"));
  });

  modeBar->setCurrentIndex(0);
  modes_->setCurrentWidget(emptyPage_);
  lastModeIndex_ = 0;
}

bool MainWindow::isAttached() const { return session_->isAnchoredOrDebugging(); }

bool MainWindow::isDebugging() const { return session_->isDebugging(); }

void MainWindow::refreshSessionChrome() {
  sessionBar_->setText(session_->summaryLine());
  const bool attached = isAttached();
  const bool disconnected = session_->phase() == SessionPhase::Disconnected;
  const bool anchoredOnly = session_->phase() == SessionPhase::Running;
  const bool paused = session_->phase() == SessionPhase::Paused;

  if (attached) {
    addressTable_->setPid(session_->pid());
  } else {
    addressTable_->clear();
  }

  debugPage_->setAttached(attached || disconnected);
  scanPage_->setAttached(attached || disconnected);
  if (disconnected) {
    debugPage_->showDisconnectedReadonly(true);
  }

  debugPage_->setEnterDebugEnabled(anchoredOnly);
  if (actEnterDebug_) actEnterDebug_->setEnabled(anchoredOnly);
  if (actContinue_) actContinue_->setEnabled(paused);
  if (actStep_) actStep_->setEnabled(paused);
  if (actPause_) actPause_->setEnabled(false);  // 本刀骨架

  if (!attached && !disconnected) {
    if (modes_->currentWidget() == debugPage_ || modes_->currentWidget() == emptyPage_) {
      modes_->setCurrentWidget(emptyPage_);
    }
  } else if (modes_->currentWidget() == emptyPage_) {
    modes_->setCurrentWidget(debugPage_);
  }
}

void MainWindow::onAttach() {
  if (isDebugging()) {
    bottom_->setProblem(QStringLiteral("请先脱离或停止调试"));
    return;
  }
  session_->beginAnchoring();
  ProcessPickerDialog dlg(this);
  if (dlg.exec() != QDialog::Accepted || !dlg.hasSelection()) {
    session_->resetToEmpty();
    bottom_->appendLog(QStringLiteral("附加已取消"));
    return;
  }
  debugBackend_->anchorProcess(dlg.selected().pid);
}

void MainWindow::onDetachAnchorOrDebug() {
  if (isDebugging()) {
    debugBackend_->detachDebug();
    return;
  }
  debugBackend_->clearAnchor();
  if (isAttached()) {
    session_->markDetachedPreserveFrame();
  } else {
    session_->resetToEmpty();
  }
}

void MainWindow::onStopDebug() {
  if (!isDebugging()) {
    bottom_->setProblem(QStringLiteral("当前不在调试会话"));
    return;
  }
  debugBackend_->stopDebug();
}

void MainWindow::onEnterDebug() {
  if (session_->phase() != SessionPhase::Running) {
    bottom_->setProblem(QStringLiteral("请先锚定进程，再进入调试"));
    return;
  }
  debugBackend_->enterDebug(session_->pid());
}

void MainWindow::onContinue() {
  if (session_->phase() != SessionPhase::Paused) {
    bottom_->setProblem(QStringLiteral("仅在调试暂停时可继续"));
    return;
  }
  debugBackend_->continueDebug();
}

void MainWindow::onStepOver() {
  bottom_->appendLog(QStringLiteral("步过：本刀骨架（D43）；未接 Titan StepOver"));
}

void MainWindow::onModeChanged(int index) {
  lastModeIndex_ = index;
  if (index == 0) {
    if (!isAttached() && session_->phase() != SessionPhase::Disconnected) {
      modes_->setCurrentWidget(emptyPage_);
    } else {
      modes_->setCurrentWidget(debugPage_);
    }
  } else if (index == 1) {
    modes_->setCurrentWidget(scanPage_);
  } else {
    modes_->setCurrentWidget(inspectPage_);
  }
}

void MainWindow::onGreyCapability(const QString& ledgerId, const QString& title) {
  QMessageBox::information(
      this, QStringLiteral("未接通"),
      QStringLiteral("「%1」尚未接通。\n账本 ID：%2\n\n见 docs/capability-ledger-*.md（D15）")
          .arg(title, ledgerId));
  bottom_->appendLog(QStringLiteral("灰锚：%1 [%2]").arg(title, ledgerId));
}

void MainWindow::onStartScan(const QString& value) {
  if (!isAttached()) {
    bottom_->setProblem(QStringLiteral("请先附加进程"));
    return;
  }
  scanWorker_->startExactScan(session_->pid(), value);
}

void MainWindow::showCapabilityLedger() {
  auto* dlg = new QDialog(this);
  dlg->setWindowTitle(QStringLiteral("能力账本 · 未接通（只读）"));
  dlg->resize(640, 480);
  auto* layout = new QVBoxLayout(dlg);
  auto* text = new QPlainTextEdit(dlg);
  text->setReadOnly(true);
  text->setPlainText(QStringLiteral(
      "A 链：../docs/capability-ledger-A-novus.md\n"
      "B 链：../docs/capability-ledger-B-forgelab.md\n"
      "决策：../docs/product-decision-ledger.md\n"
      "接壳：../docs/debug-shell-wire.md\n"
      "M0：../docs/milestone-M0.md\n"));
  layout->addWidget(text);
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, dlg);
  connect(buttons, &QDialogButtonBox::accepted, dlg, &QDialog::accept);
  layout->addWidget(buttons);
  dlg->exec();
  dlg->deleteLater();
}
