#include "MainWindow.h"

#include "SessionState.h"
#include "backend/DebugBackendClient.h"
#include "backend/ScanWorkerClient.h"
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

  refreshSessionChrome();
  bottom_->appendLog(QStringLiteral("NovusLab 壳启动 · Qt+MSVC · 引擎外进程（桩）"));
}

void MainWindow::buildMenus() {
  auto* fileMenu = menuBar()->addMenu(QStringLiteral("文件"));
  fileMenu->addAction(QStringLiteral("附加进程…"), this, &MainWindow::onAttach);
  fileMenu->addAction(QStringLiteral("脱离"), this, &MainWindow::onDetach);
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
  tool->addAction(QStringLiteral("脱离"), this, &MainWindow::onDetach);
  tool->addSeparator();
  auto* cont = tool->addAction(QStringLiteral("继续"));
  auto* pause = tool->addAction(QStringLiteral("暂停"));
  auto* step = tool->addAction(QStringLiteral("步过"));
  cont->setEnabled(false);
  pause->setEnabled(false);
  step->setEnabled(false);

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

  // 索引：0 空态（仅未附加时默认中区），1 A，2 B，3 W —— 与 Tab 映射在 onModeChanged。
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
    // 36A：对照 Novus InitDebugW；本刀只记路径，不进 Running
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
  connect(debugPage_, &DebugModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(scanPage_, &ScanModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(inspectPage_, &InspectModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(inspectPage_, &InspectModePage::loadPeRequested, this, [this]() {
    inspectPage_->setPeStubText(
        QStringLiteral("PE 概览（桩）\n下一步：链接 WindowCommon wc_pe_parse_file / memory\n"
                       "Machine: —\nSections: —\nImports(count only): —\n"));
    bottom_->appendLog(QStringLiteral("W-01 PE 桩刷新（未链 wc_pe）"));
  });

  // 启动：附加优先空态，但 Tab 仍显示 A（D14）；中区先空态。
  modeBar->setCurrentIndex(0);
  modes_->setCurrentWidget(emptyPage_);
  lastModeIndex_ = 0;
}

bool MainWindow::isAttached() const {
  const auto p = session_->phase();
  return p == SessionPhase::Running || p == SessionPhase::Paused ||
         p == SessionPhase::Attaching;
}

void MainWindow::refreshSessionChrome() {
  sessionBar_->setText(session_->summaryLine());
  const bool attached = isAttached();
  const bool disconnected = session_->phase() == SessionPhase::Disconnected;

  debugPage_->setAttached(attached || disconnected);
  scanPage_->setAttached(attached || disconnected);
  debugPage_->showDisconnectedReadonly(disconnected);

  if (!attached && !disconnected) {
    // 未附加：若当前停在 A 且用户没显式切走，保持空态中区。
    if (modes_->currentWidget() == debugPage_ || modes_->currentWidget() == emptyPage_) {
      modes_->setCurrentWidget(emptyPage_);
    }
  } else if (modes_->currentWidget() == emptyPage_) {
    modes_->setCurrentWidget(debugPage_);
  }
}

void MainWindow::onAttach() {
  session_->beginAnchoring();
  ProcessPickerDialog dlg(this);
  if (dlg.exec() != QDialog::Accepted || !dlg.hasSelection()) {
    session_->resetToEmpty();
    bottom_->appendLog(QStringLiteral("附加已取消"));
    return;
  }
  debugBackend_->anchorProcess(dlg.selected().pid);
}

void MainWindow::onDetach() {
  debugBackend_->clearAnchor();
  if (isAttached()) {
    session_->markDetachedPreserveFrame();
  } else {
    session_->resetToEmpty();
  }
}

void MainWindow::onModeChanged(int index) {
  lastModeIndex_ = index;
  // Tab 0=A 1=B 2=W
  if (index == 0) {
    if (!isAttached() && session_->phase() != SessionPhase::Disconnected) {
      modes_->setCurrentWidget(emptyPage_);
    } else {
      modes_->setCurrentWidget(debugPage_);
    }
  } else if (index == 1) {
    modes_->setCurrentWidget(scanPage_);  // 未附加也进 B 空布局 + 横幅（D18）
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
      "线框：../docs/product-shell-wireframe.md\n"
      "M0：../docs/milestone-M0.md\n\n"
      "灰锚示例：N-30 Graph · N-10 Source · N-35 Trace · F-07 指针扫描 · W-02 Path · W-03 API\n"));
  layout->addWidget(text);
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, dlg);
  connect(buttons, &QDialogButtonBox::accepted, dlg, &QDialog::accept);
  layout->addWidget(buttons);
  dlg->exec();
  dlg->deleteLater();
}
