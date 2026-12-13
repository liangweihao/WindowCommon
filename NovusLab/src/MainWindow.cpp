#include "MainWindow.h"

#include "SessionState.h"
#include "backend/AddressTableClient.h"
#include "backend/DebugBackendClient.h"
#include "backend/ScanWorkerClient.h"
#include "inspect/InspectHostBridge.h"
#include "pages/AttachEmptyPage.h"
#include "pages/DebugModePage.h"
#include "pages/InspectModePage.h"
#include "pages/ScanModePage.h"
#include "platform/ProcessAnchor.h"
#include "widgets/BottomStatusPanel.h"
#include "widgets/ProcessPickerDialog.h"

#include <WindowCommon/wc_api.h>
#include <WindowCommon/wc_path.h>

#include <QAction>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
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
  hostBridge_ = new InspectHostBridge(this);
  hostBridge_->bind(debugBackend_, session_);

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
  connect(hostBridge_, &InspectHostBridge::apiEventLogged, bottom_, &BottomStatusPanel::appendLog);
  connect(hostBridge_, &InspectHostBridge::hostReadyChanged, inspectPage_,
          &InspectModePage::setHostReady);

  connect(scanWorker_, &ScanWorkerClient::scanStarted, this, [this]() {
    scanPage_->setScanRunning(true);
    bottom_->setTaskStatus(QStringLiteral("扫描进行中"));
  });
  connect(scanWorker_, &ScanWorkerClient::scanFinished, this, [this](const QStringList& rows) {
    scanPage_->setScanRunning(false);
    scanPage_->setResultsStub(rows);
    scanPage_->setNextScanEnabled(scanWorker_->hasHits());
    bottom_->setTaskStatus(QStringLiteral("无后台任务"));
  });
  connect(scanWorker_, &ScanWorkerClient::scanFailed, this, [this](const QString& reason) {
    scanPage_->setScanRunning(false);
    bottom_->setProblem(reason);
    bottom_->setTaskStatus(QStringLiteral("无后台任务"));
  });
  connect(scanWorker_, &ScanWorkerClient::hitsChanged, this,
          [this](bool has) { scanPage_->setNextScanEnabled(has); });

  connect(addressTable_, &AddressTableClient::log, bottom_, &BottomStatusPanel::appendLog);
  connect(addressTable_, &AddressTableClient::failed, bottom_, &BottomStatusPanel::setProblem);
  connect(addressTable_, &AddressTableClient::rowsChanged, this, [this]() {
    scanPage_->setAddressTableRows(addressTable_->displayRows());
    bool anyFrozen = false;
    for (const auto& r : addressTable_->rows()) {
      if (r.frozen) {
        anyFrozen = true;
        break;
      }
    }
    if (anyFrozen) bottom_->setTaskStatus(QStringLiteral("地址表冻结中"));
  });

  connect(debugBackend_, &DebugBackendClient::debugStarted, this, [this]() {
    session_->markDebugRunning();
    hostBridge_->installPathHost();
    hostBridge_->installApiHost();
  });
  connect(debugBackend_, &DebugBackendClient::debugProcessReady, this,
          [this](quint32 pid, const QString& path) {
            const auto r = ProcessAnchor::query(pid);
            const QString arch = r.ok ? r.info.arch : QStringLiteral("?");
            const QString usePath = !path.isEmpty() ? path : (r.ok ? r.info.path : path);
            session_->completeAnchor(pid, usePath, arch);
            session_->markDebugRunning();
            hostBridge_->installPathHost();
            hostBridge_->installApiHost();
            tryLoadPeFromSession();
          });
  connect(debugBackend_, &DebugBackendClient::debugStopped, this,
          [this](const QStringList& disasm, const QString& regs) {
            session_->markDebugPaused();
            debugPage_->setStoppedSnapshot(disasm, regs);
            debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
            debugPage_->setBreakpointUiEnabled(true);
            debugPage_->setModuleRows(debugBackend_->buildModuleRows());
            debugPage_->setThreadRows(debugBackend_->buildThreadRows());
            modes_->setCurrentWidget(debugPage_);
          });
  connect(debugBackend_, &DebugBackendClient::debugContinued, this, [this]() {
    session_->markDebugRunning();
  });
  connect(debugBackend_, &DebugBackendClient::debugEnded, this, [this](bool targetAlive) {
    hostBridge_->uninstall();
    debugPage_->setBreakpointUiEnabled(false);
    debugPage_->setBreakpointRows({});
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
  connect(debugBackend_, &DebugBackendClient::breakpointsChanged, this,
          [this](const QStringList& rows) { debugPage_->setBreakpointRows(rows); });
  connect(debugBackend_, &DebugBackendClient::breakpointFailed, bottom_,
          &BottomStatusPanel::setProblem);

  refreshSessionChrome();
  bottom_->appendLog(QStringLiteral("NovusLab 壳启动 · Qt+MSVC · Titan 接壳过渡"));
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
  actPause_ = tool->addAction(QStringLiteral("暂停"), this, &MainWindow::onPause);
  actStep_ = tool->addAction(QStringLiteral("步过"), this, &MainWindow::onStepOver);
  actStepInto_ = tool->addAction(QStringLiteral("步入"), this, &MainWindow::onStepInto);
  actEnterDebug_->setEnabled(false);
  actContinue_->setEnabled(false);
  actPause_->setEnabled(false);
  actStep_->setEnabled(false);
  actStepInto_->setEnabled(false);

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
        this, QStringLiteral("打开文件调试（【NovusDbg】Init）"), QString(),
        QStringLiteral("PE (*.exe *.dll);;Executable (*.exe);;DLL (*.dll);;All (*.*)"));
    if (path.isEmpty()) return;
    if (!QFileInfo::exists(path)) {
      session_->markAttachFailed(QStringLiteral("文件不存在：%1").arg(path));
      return;
    }
    const bool dllInit =
        QFileInfo(path).suffix().compare(QStringLiteral("dll"), Qt::CaseInsensitive) == 0;

    QDialog opts(this);
    opts.setWindowTitle(dllInit ? QStringLiteral("DLL Init 参数（【NovusDbg】）")
                                : QStringLiteral("Init 参数（【NovusDbg】）"));
    auto* form = new QFormLayout(&opts);
    auto* pathEdit = new QLineEdit(QFileInfo(path).absoluteFilePath(), &opts);
    pathEdit->setReadOnly(true);
    auto* cmdEdit = new QLineEdit(&opts);
    cmdEdit->setPlaceholderText(dllInit ? QStringLiteral("可选 · 传给 DLL loader 的参数")
                                        : QStringLiteral("可选 · 不含 exe 名的参数"));
    auto* dirEdit = new QLineEdit(QFileInfo(path).absolutePath(), &opts);
    dirEdit->setPlaceholderText(QStringLiteral("可选 · 空则用引擎默认"));
    form->addRow(dllInit ? QStringLiteral("DLL") : QStringLiteral("可执行文件"), pathEdit);
    form->addRow(QStringLiteral("命令行"), cmdEdit);
    form->addRow(QStringLiteral("工作目录"), dirEdit);
    auto* reserveChk = new QCheckBox(QStringLiteral("ReserveModuleBase（保留映像基址）"), &opts);
    reserveChk->setChecked(false);
    reserveChk->setVisible(dllInit);
    if (dllInit) form->addRow(QStringLiteral("选项"), reserveChk);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &opts);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &opts, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &opts, &QDialog::reject);
    if (opts.exec() != QDialog::Accepted) return;

    const QString absPath = pathEdit->text();
    const QString cmd = cmdEdit->text();
    QString dir = dirEdit->text().trimmed();
    if (dir.isEmpty()) dir = QFileInfo(absPath).absolutePath();
    const bool reserve = dllInit && reserveChk->isChecked();

    session_->setPendingDebugPath(absPath);
    bottom_->setProblem(QString());
    scanWorker_->clearHits();
    scanPage_->setResultsStub({});
    scanPage_->setNextScanEnabled(false);
    debugBackend_->enterInitDebug(absPath, cmd, dir, reserve);
  });

  connect(debugBackend_, &DebugBackendClient::anchored, this,
          [this](const ProcessAnchorInfo& info) {
            QString path = info.path;
            if (path.isEmpty()) path = info.name;
            session_->completeAnchor(info.pid, path, info.arch);
            if (!info.pathNote.isEmpty()) {
              bottom_->setProblem(QStringLiteral("锚定成功，但%1").arg(info.pathNote));
            }
            hostBridge_->installPathHost();
            hostBridge_->installApiHost();
            tryLoadPeFromSession();
          });
  connect(debugBackend_, &DebugBackendClient::anchorFailed, this,
          [this](const QString& reason) { session_->markAttachFailed(reason); });

  connect(scanPage_, &ScanModePage::attachRequested, this, &MainWindow::onAttach);
  connect(scanPage_, &ScanModePage::startScanRequested, this, &MainWindow::onStartScan);
  connect(scanPage_, &ScanModePage::nextScanRequested, this, &MainWindow::onNextScan);
  connect(scanPage_, &ScanModePage::cancelScanRequested, this, [this]() { scanWorker_->cancel(); });
  connect(scanPage_, &ScanModePage::pointerScanRequested, this, [this]() {
    if (!isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加进程"));
      return;
    }
    bool ok = false;
    const QString t =
        QInputDialog::getText(this, QStringLiteral("指针扫描"),
                              QStringLiteral("目标地址（0x…）"), QLineEdit::Normal, QString(), &ok);
    if (!ok || t.isEmpty()) return;
    quint64 target = 0;
    QString s = t.trimmed();
    if (s.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) s = s.mid(2);
    target = s.toULongLong(&ok, 16);
    if (!ok || target == 0) {
      bottom_->setProblem(QStringLiteral("无效目标地址"));
      return;
    }
    const int depth =
        QInputDialog::getInt(this, QStringLiteral("指针扫描"), QStringLiteral("深度（1或2）"), 1, 1,
                             2, 1, &ok);
    if (!ok) return;
    const quint32 maxOff = 0x1000;
    const quint32 maxOuter = 0x1000;
    bottom_->setProblem(QString());
    scanWorker_->startPointerScan(session_->pid(), target, maxOff, /*pointer64=*/true, depth,
                                  maxOuter);
  });
  connect(scanPage_, &ScanModePage::aobScanRequested, this, [this]() {
    if (!isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加进程"));
      return;
    }
    bool ok = false;
    const QString pattern = QInputDialog::getText(
        this, QStringLiteral("AOB 扫描"),
        QStringLiteral("模式（空格分隔；?? = 通配）\n例：48 8B ?? C3"), QLineEdit::Normal,
        QStringLiteral("48 8B ??"), &ok);
    if (!ok) return;
    bottom_->setProblem(QString());
    scanWorker_->startAobScan(session_->pid(), pattern);
  });
  connect(scanPage_, &ScanModePage::stringScanRequested, this, [this]() {
    if (!isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加进程"));
      return;
    }
    bool ok = false;
    const QString text = QInputDialog::getText(this, QStringLiteral("字符串扫描"),
                                               QStringLiteral("要找的字符串"), QLineEdit::Normal,
                                               QString(), &ok);
    if (!ok || text.isEmpty()) return;
    const QStringList encs = {QStringLiteral("ASCII"), QStringLiteral("UTF-16LE")};
    bool okEnc = false;
    const QString enc = QInputDialog::getItem(this, QStringLiteral("字符串扫描"),
                                              QStringLiteral("编码"), encs, 0, false, &okEnc);
    if (!okEnc) return;
    const QStringList cases = {QStringLiteral("精确匹配"), QStringLiteral("忽略大小写")};
    bool okCase = false;
    const QString caseMode =
        QInputDialog::getItem(this, QStringLiteral("字符串扫描"), QStringLiteral("匹配（D76）"),
                              cases, 0, false, &okCase);
    if (!okCase) return;
    bottom_->setProblem(QString());
    scanWorker_->startStringScan(session_->pid(), text, encs.indexOf(enc) == 1,
                                 cases.indexOf(caseMode) == 1);
  });
  connect(scanPage_, &ScanModePage::tableSaveRequested, this, [this]() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("保存地址表"), QString(), QStringLiteral("NovusLab table (*.nltable.json)"));
    if (path.isEmpty()) return;
    addressTable_->saveToFile(path);
  });
  connect(scanPage_, &ScanModePage::tableLoadRequested, this, [this]() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("加载地址表"), QString(), QStringLiteral("NovusLab table (*.nltable.json)"));
    if (path.isEmpty()) return;
    addressTable_->loadFromFile(path);
  });
  connect(scanPage_, &ScanModePage::tableGroupRequested, this,
          [this](int index, const QString& group) { addressTable_->setGroupAt(index, group); });
  connect(scanPage_, &ScanModePage::addResultToTableRequested, this,
          [this](quint64 address, quint64 value, int widthIndex) {
            quint8 sz = 4;
            switch (widthIndex) {
              case 0:
                sz = 1;
                break;
              case 1:
                sz = 2;
                break;
              case 3:
                sz = 8;
                break;
              case 4:
              case 2:
              default:
                sz = 4;
                break;
            }
            addressTable_->addRow(address, value, sz);
          });
  connect(scanPage_, &ScanModePage::tableSetValueRequested, this,
          [this](int index, quint64 value) { addressTable_->setValueAt(index, value); });
  connect(scanPage_, &ScanModePage::tableFreezeRequested, this,
          [this](int index, bool frozen) { addressTable_->setFrozenAt(index, frozen); });
  connect(scanPage_, &ScanModePage::tableRemoveRequested, this,
          [this](int index) { addressTable_->removeAt(index); });

  connect(debugPage_, &DebugModePage::enterDebugRequested, this, &MainWindow::onEnterDebug);
  connect(debugPage_, &DebugModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(scanPage_, &ScanModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(inspectPage_, &InspectModePage::greyCapabilityClicked, this, &MainWindow::onGreyCapability);
  connect(debugPage_, &DebugModePage::breakpointAddressRequested, this,
          &MainWindow::onBreakpointAddressRequested);
  connect(debugPage_, &DebugModePage::hardwareBreakpointAddressRequested, this,
          &MainWindow::onHardwareBreakpointAddressRequested);
  connect(debugPage_, &DebugModePage::hardwareWriteBreakpointAddressRequested, this,
          &MainWindow::onHardwareWriteBreakpointAddressRequested);
  connect(debugPage_, &DebugModePage::memoryBreakpointRequested, this,
          &MainWindow::onMemoryBreakpointRequested);
  connect(debugPage_, &DebugModePage::deleteBreakpointRequested, this,
          &MainWindow::onDeleteBreakpointRequested);
  connect(debugPage_, &DebugModePage::breakpointConditionRequested, this,
          &MainWindow::onBreakpointConditionRequested);
  connect(debugPage_, &DebugModePage::conditionHelpRequested, this, [this]() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("条件语法帮助"));
    dlg.resize(560, 420);
    auto* lay = new QVBoxLayout(&dlg);
    auto* text = new QPlainTextEdit(&dlg);
    text->setReadOnly(true);
    text->setPlainText(QStringLiteral(
        "breakCondition（D57/D64）\n\n"
        "字面量：0 / 1 / true / false\n"
        "寄存器：rax rbx rcx … rip rsp\n"
        "内存：[rsp] [rax+8] dword:[addr]\n"
        "比较：== != < > <= >= && ||\n"
        "模块：mod.main() mod.fromname(\"kernel32.dll\")\n"
        "导出：kernel32.GetProcAddress\n\n"
        "条件为假 → 命中不进闸；求值失败 → 强制停。\n"));
    lay->addWidget(text);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });
  connect(debugPage_, &DebugModePage::graphRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试再看 Graph"));
      return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Graph（控制流草图）"));
    dlg.resize(640, 480);
    auto* lay = new QVBoxLayout(&dlg);
    auto* text = new QPlainTextEdit(&dlg);
    text->setReadOnly(true);
    text->setPlainText(debugBackend_->buildControlFlowSketch());
    lay->addWidget(text);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });
  connect(debugPage_, &DebugModePage::sourceRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试再看 Source"));
      return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Source 提示"));
    dlg.resize(640, 360);
    auto* lay = new QVBoxLayout(&dlg);
    auto* text = new QPlainTextEdit(&dlg);
    text->setReadOnly(true);
    text->setPlainText(debugBackend_->buildSourceHint());
    lay->addWidget(text);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });
  connect(debugPage_, &DebugModePage::traceRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试再 Trace"));
      return;
    }
    const bool next = !debugBackend_->isTraceRecording();
    debugBackend_->setTraceRecording(next);
    if (!next) {
      QDialog dlg(this);
      dlg.setWindowTitle(QStringLiteral("Trace 日志（薄）"));
      dlg.resize(520, 400);
      auto* lay = new QVBoxLayout(&dlg);
      auto* text = new QPlainTextEdit(&dlg);
      text->setReadOnly(true);
      text->setPlainText(debugBackend_->traceLogRows().join(QLatin1Char('\n')));
      lay->addWidget(text);
      auto* row = new QHBoxLayout();
      auto* clearBtn = new QPushButton(QStringLiteral("清空"), &dlg);
      connect(clearBtn, &QPushButton::clicked, this, [this, text]() {
        debugBackend_->clearTraceLog();
        text->clear();
      });
      auto* okBtn = new QPushButton(QStringLiteral("关闭"), &dlg);
      connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
      row->addWidget(clearBtn);
      row->addStretch(1);
      row->addWidget(okBtn);
      lay->addLayout(row);
      dlg.exec();
    } else {
      bottom_->appendLog(QStringLiteral("Trace：开始记录 CIP"));
    }
  });
  connect(debugPage_, &DebugModePage::callStackRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("调用栈（薄）"));
    dlg.resize(640, 400);
    auto* lay = new QVBoxLayout(&dlg);
    auto* text = new QPlainTextEdit(&dlg);
    text->setReadOnly(true);
    text->setPlainText(debugBackend_->buildCallStackSketch());
    lay->addWidget(text);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });
  connect(debugPage_, &DebugModePage::memoryMapRequested, this, [this]() {
    if (!isDebugging() && !isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加/调试"));
      return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Memory map"));
    dlg.resize(720, 480);
    auto* lay = new QVBoxLayout(&dlg);
    auto* text = new QPlainTextEdit(&dlg);
    text->setReadOnly(true);
    text->setPlainText(debugBackend_->buildMemoryMapRows().join(QLatin1Char('\n')));
    lay->addWidget(text);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });
  connect(debugPage_, &DebugModePage::memoryDumpRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    bool ok = false;
    const QString t = QInputDialog::getText(
        this, QStringLiteral("Dump"), QStringLiteral("起点（空=CIP；0x…）"), QLineEdit::Normal,
        QString(), &ok);
    if (!ok) return;
    quint64 addr = 0;
    if (!t.trimmed().isEmpty()) {
      QString s = t.trimmed();
      if (s.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) s = s.mid(2);
      addr = s.toULongLong(&ok, 16);
      if (!ok) {
        bottom_->setProblem(QStringLiteral("无效地址"));
        return;
      }
    }
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Memory Dump"));
    dlg.resize(720, 480);
    auto* lay = new QVBoxLayout(&dlg);
    auto* text = new QPlainTextEdit(&dlg);
    text->setReadOnly(true);
    text->setPlainText(debugBackend_->buildMemoryDump(addr, 256));
    lay->addWidget(text);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });
  connect(debugPage_, &DebugModePage::stackDumpRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const quint64 csp = debugBackend_->currentCsp();
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("栈数据（CSP）"));
    dlg.resize(720, 480);
    auto* lay = new QVBoxLayout(&dlg);
    auto* text = new QPlainTextEdit(&dlg);
    text->setReadOnly(true);
    text->setPlainText(debugBackend_->buildMemoryDump(csp, 256));
    lay->addWidget(text);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });
  connect(debugPage_, &DebugModePage::threadSelected, this, [this](quint32 tid) {
    QStringList disasm;
    QString regs;
    QString err;
    if (!debugBackend_->selectViewThread(tid, &disasm, &regs, &err)) {
      bottom_->setProblem(err.isEmpty() ? QStringLiteral("切换线程失败") : err);
      return;
    }
    debugPage_->setStoppedSnapshot(disasm, regs);
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
    bottom_->appendLog(QStringLiteral("已切换视图线程 TID=%1").arg(tid));
  });
  connect(debugPage_, &DebugModePage::threadSuspendRequested, this, [this](quint32 tid) {
    QString err;
    if (!debugBackend_->suspendThreadById(tid, &err)) {
      bottom_->setProblem(err.isEmpty() ? QStringLiteral("挂起失败") : err);
      return;
    }
    bottom_->appendLog(QStringLiteral("D74：已挂起 TID=%1").arg(tid));
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
  });
  connect(debugPage_, &DebugModePage::threadResumeRequested, this, [this](quint32 tid) {
    QString err;
    if (!debugBackend_->resumeThreadById(tid, &err)) {
      bottom_->setProblem(err.isEmpty() ? QStringLiteral("恢复失败") : err);
      return;
    }
    bottom_->appendLog(QStringLiteral("D74：已恢复 TID=%1").arg(tid));
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
  });

  connect(inspectPage_, &InspectModePage::loadPeRequested, this, [this]() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("打开 PE"), QString(), QStringLiteral("PE (*.exe *.dll);;All (*.*)"));
    if (path.isEmpty()) return;
    QString err;
    if (!inspectPage_->loadPeFile(path, &err)) {
      bottom_->setProblem(err.isEmpty() ? QStringLiteral("PE 加载失败") : err);
    }
  });
  connect(inspectPage_, &InspectModePage::pathHostActionRequested, this, [this]() {
    if (!hostBridge_->hostReady()) {
      bottom_->setProblem(QStringLiteral("Host 未就绪"));
      return;
    }
    bottom_->appendLog(QStringLiteral("Path Host：已安装（试走见日志）"));
  });
  connect(inspectPage_, &InspectModePage::apiHostActionRequested, this, [this]() {
    if (!hostBridge_->hostReady()) {
      bottom_->setProblem(QStringLiteral("Host 未就绪"));
      return;
    }
    bottom_->appendLog(QStringLiteral("API Host：已安装（I3 SoftBP 探针）"));
  });
  connect(inspectPage_, &InspectModePage::apiHitStopChanged, this, [this](bool stopOnHit) {
    hostBridge_->setApiHitStopEnabled(stopOnHit);
  });
  hostBridge_->setApiHitStopEnabled(inspectPage_->apiHitStopEnabled());

  modeBar->setCurrentIndex(0);
  modes_->setCurrentWidget(emptyPage_);
  lastModeIndex_ = 0;
}

bool MainWindow::isAttached() const { return session_->isAnchoredOrDebugging(); }

bool MainWindow::isDebugging() const { return session_->isDebugging(); }

void MainWindow::tryLoadPeFromSession() {
  QString path = session_->path();
  if (path.isEmpty()) path = session_->pendingDebugPath();
  if (path.isEmpty() || !QFileInfo::exists(path)) return;
  QString err;
  if (inspectPage_->loadPeFile(path, &err)) {
    bottom_->appendLog(QStringLiteral("W-01：已灌 PE %1").arg(path));
  }
}

void MainWindow::refreshSessionChrome() {
  sessionBar_->setText(session_->summaryLine());
  const bool attached = isAttached();
  const bool disconnected = session_->phase() == SessionPhase::Disconnected;
  const bool anchoredOnly = session_->phase() == SessionPhase::Running;
  const bool paused = session_->phase() == SessionPhase::Paused;
  const bool debugging = isDebugging();

  if (attached) {
    addressTable_->setPid(session_->pid());
  } else {
    addressTable_->clear();
    scanWorker_->clearHits();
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
  if (actStepInto_) actStepInto_->setEnabled(paused);
  if (actPause_) actPause_->setEnabled(debugging && !paused);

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
  hostBridge_->uninstall();
  debugBackend_->clearAnchor();
  scanWorker_->clearHits();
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
  scanWorker_->clearHits();
  scanPage_->setResultsStub({});
  scanPage_->setNextScanEnabled(false);
  debugBackend_->enterDebug(session_->pid());
}

void MainWindow::onContinue() {
  if (session_->phase() != SessionPhase::Paused) {
    bottom_->setProblem(QStringLiteral("仅在调试暂停时可继续"));
    return;
  }
  debugBackend_->continueDebug();
}

void MainWindow::onPause() {
  if (!isDebugging()) {
    bottom_->setProblem(QStringLiteral("当前不在调试会话"));
    return;
  }
  debugBackend_->pauseDebug();
}

void MainWindow::onStepOver() {
  if (session_->phase() != SessionPhase::Paused) {
    bottom_->setProblem(QStringLiteral("仅在调试暂停时可步过"));
    return;
  }
  debugBackend_->stepOver();
}

void MainWindow::onStepInto() {
  if (session_->phase() != SessionPhase::Paused) {
    bottom_->setProblem(QStringLiteral("仅在调试暂停时可步入"));
    return;
  }
  debugBackend_->stepInto();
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

void MainWindow::onStartScan(const QString& value, int widthIndex, int firstMode) {
  if (!isAttached()) {
    bottom_->setProblem(QStringLiteral("请先附加进程"));
    return;
  }
  bottom_->setProblem(QString());
  scanWorker_->startExactScan(session_->pid(), value, widthIndex, firstMode);
}

void MainWindow::onNextScan(const QString& value, int widthIndex, int nextMode) {
  if (!isAttached()) {
    bottom_->setProblem(QStringLiteral("请先附加进程"));
    return;
  }
  bottom_->setProblem(QString());
  scanWorker_->startNextScan(session_->pid(), value, widthIndex, nextMode);
}

void MainWindow::onBreakpointAddressRequested(quint64 addr) {
  if (!isDebugging()) {
    bottom_->setProblem(QStringLiteral("请先进入调试"));
    return;
  }
  if (hostBridge_->isApiProbeArmed(addr)) {
    bottom_->setProblem(QStringLiteral("拒绝：该址已被 I3 API 探针占用（★X）"));
    return;
  }
  debugBackend_->setUserBreakpoint(addr);
}

void MainWindow::onHardwareBreakpointAddressRequested(quint64 addr) {
  if (!isDebugging()) {
    bottom_->setProblem(QStringLiteral("请先进入调试"));
    return;
  }
  debugBackend_->setUserHardwareBreakpoint(addr);
}

void MainWindow::onHardwareWriteBreakpointAddressRequested(quint64 addr, quint32 sizeBytes) {
  if (!isDebugging()) {
    bottom_->setProblem(QStringLiteral("请先进入调试"));
    return;
  }
  debugBackend_->setUserHardwareWriteBreakpoint(addr, sizeBytes);
}

void MainWindow::onMemoryBreakpointRequested(quint64 base, quint64 sizeBytes, int kind) {
  if (!isDebugging()) {
    bottom_->setProblem(QStringLiteral("请先进入调试"));
    return;
  }
  auto mk = DebugBackendClient::MemKind::Write;
  if (kind == 1) mk = DebugBackendClient::MemKind::Read;
  else if (kind == 2) mk = DebugBackendClient::MemKind::Execute;
  debugBackend_->setUserMemoryBreakpoint(base, sizeBytes, mk);
}

void MainWindow::onDeleteBreakpointRequested(quint64 addr) {
  debugBackend_->deleteUserBreakpoint(addr);
}

void MainWindow::onBreakpointConditionRequested(quint64 addr, const QString& expression) {
  debugBackend_->setUserBreakpointCondition(addr, expression);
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
      "文档规则：../docs/doc-writing-rules.md\n"
      "M0：../docs/milestone-M0.md\n"));
  layout->addWidget(text);
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, dlg);
  connect(buttons, &QDialogButtonBox::accepted, dlg, &QDialog::accept);
  layout->addWidget(buttons);
  dlg->exec();
  dlg->deleteLater();
}
