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
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QTextStream>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QVector>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QMenu>
#include <QSet>
#include <QSplitter>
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
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    scanPage_->setAddressTableRows(texts, indices);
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
  // FB-Chrome A′.4+P2：分模块顶栏；核心置顶；冷门进「更多」
  auto* fileMenu = menuBar()->addMenu(QStringLiteral("文件"));
  fileMenu->addAction(QStringLiteral("附加进程…"), this, &MainWindow::onAttach);
  fileMenu->addAction(QStringLiteral("脱离"), this, &MainWindow::onDetachAnchorOrDebug);
  fileMenu->addAction(QStringLiteral("停止调试"), this, &MainWindow::onStopDebug);
  fileMenu->addSeparator();
  fileMenu->addAction(QStringLiteral("导出日志…"), this, &MainWindow::onExportLog);
  fileMenu->addSeparator();
  fileMenu->addAction(QStringLiteral("退出"), this, &QWidget::close);

  auto* debugMenu = menuBar()->addMenu(QStringLiteral("调试"));
  actEnterDebug_ = debugMenu->addAction(QStringLiteral("进入调试"), this, &MainWindow::onEnterDebug);
  actEnterDebug_->setEnabled(false);
  debugMenu->addSeparator();
  // 运行控制也在菜单（与 P2 运行条重复暴露，主归属：条=显眼，菜单=完整）
  actContinue_ = debugMenu->addAction(QStringLiteral("继续"), this, &MainWindow::onContinue);
  actPause_ = debugMenu->addAction(QStringLiteral("暂停"), this, &MainWindow::onPause);
  actStep_ = debugMenu->addAction(QStringLiteral("步过"), this, &MainWindow::onStepOver);
  actStepInto_ = debugMenu->addAction(QStringLiteral("步入"), this, &MainWindow::onStepInto);
  actContinue_->setEnabled(false);
  actPause_->setEnabled(false);
  actStep_->setEnabled(false);
  actStepInto_->setEnabled(false);

  auto* bpMenu = menuBar()->addMenu(QStringLiteral("断点"));
  menuBar()->addMenu(QStringLiteral("扫描"));
  menuBar()->addMenu(QStringLiteral("地址表"));

  auto* viewMenu = menuBar()->addMenu(QStringLiteral("视图"));
  actToggleBottom_ = viewMenu->addAction(QStringLiteral("显示底栏日志"));
  actToggleBottom_->setCheckable(true);
  actToggleBottom_->setChecked(true);
  connect(actToggleBottom_, &QAction::toggled, this, [this](bool on) {
    if (bottom_) bottom_->setVisible(on);
  });

  menuBar()->addMenu(QStringLiteral("检视"));

  auto* helpMenu = menuBar()->addMenu(QStringLiteral("帮助"));
  helpMenu->addAction(QStringLiteral("能力账本 / 未接通…"), this, &MainWindow::showCapabilityLedger);
  // debugPage_ 在 buildUi 末尾 populateTopMenus 灌入断点/调试扩展项
}

void MainWindow::buildUi() {
  auto* central = new QWidget(this);
  auto* root = new QVBoxLayout(central);
  root->setContentsMargins(6, 6, 6, 6);

  // P2：极薄运行条 — 仅继续/暂停/步过/步入（附加/进入调试在菜单）
  auto* tool = new QToolBar(QStringLiteral("运行"), this);
  tool->setMovable(false);
  addToolBar(tool);
  if (actContinue_) tool->addAction(actContinue_);
  if (actPause_) tool->addAction(actPause_);
  if (actStep_) tool->addAction(actStep_);
  if (actStepInto_) tool->addAction(actStepInto_);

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
  bottom_->setMinimumHeight(72);
  bottom_->setMaximumHeight(180);
  root->addWidget(bottom_);
  connect(bottom_, &BottomStatusPanel::exportLogRequested, this, &MainWindow::onExportLog);

  setCentralWidget(central);

  // FB-Chrome：调试/断点/视图命令从页内墙迁入顶栏（不 clear 已有运行控制）
  QMenu* debugMenu = nullptr;
  QMenu* bpMenu = nullptr;
  QMenu* viewMenu = nullptr;
  QMenu* scanMenu = nullptr;
  QMenu* tableMenu = nullptr;
  QMenu* inspectMenu = nullptr;
  for (QAction* top : menuBar()->actions()) {
    if (!top || !top->menu()) continue;
    const QString t = top->text().replace(QLatin1Char('&'), QString());
    if (t == QStringLiteral("调试")) debugMenu = top->menu();
    else if (t == QStringLiteral("断点")) bpMenu = top->menu();
    else if (t == QStringLiteral("视图")) viewMenu = top->menu();
    else if (t == QStringLiteral("扫描")) scanMenu = top->menu();
    else if (t == QStringLiteral("地址表")) tableMenu = top->menu();
    else if (t == QStringLiteral("检视")) inspectMenu = top->menu();
  }
  if (debugPage_) debugPage_->populateTopMenus(debugMenu, bpMenu, viewMenu);
  if (scanPage_) scanPage_->populateTopMenus(scanMenu, tableMenu);
  if (inspectPage_) inspectPage_->populateTopMenus(inspectMenu);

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
        QInputDialog::getInt(this, QStringLiteral("指针扫描"), QStringLiteral("深度（1–4）"), 1, 1,
                             4, 1, &ok);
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
    const QString module = QInputDialog::getText(
        this, QStringLiteral("AOB 限模块（D89）"),
        QStringLiteral("模块名（空=全进程）\n例：kernel32.dll 或 notepad.exe"), QLineEdit::Normal,
        QString(), &ok);
    if (!ok) return;
    bottom_->setProblem(QString());
    scanWorker_->startAobScan(session_->pid(), pattern, module);
  });
  connect(scanPage_, &ScanModePage::thinAaRequested, this, [this]() {
    if (!isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加进程"));
      return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("薄 AA（D84 · F-10 子集）"));
    dlg.resize(560, 420);
    auto* lay = new QVBoxLayout(&dlg);
    lay->addWidget(new QLabel(
        QStringLiteral("alloc/aobscan/aobreplace[/模块]/fill/org/db…/nop|ret|int3 · 无真汇编码/{$}"),
        &dlg));
    auto* edit = new QPlainTextEdit(&dlg);
    edit->setPlainText(QStringLiteral(
        "# thin AA sample (D84–D97)\n"
        "# aobreplace(kernel32.dll, C3, 90)\n"
        "aobscan(hit, C3)\n"
        "org hit\n"
        "nop\n"));
    lay->addWidget(edit, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("执行"));
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addWidget(buttons);
    if (dlg.exec() != QDialog::Accepted) return;
    bottom_->setProblem(QString());
    scanWorker_->runThinAa(session_->pid(), edit->toPlainText());
  });
  connect(scanPage_, &ScanModePage::stringScanRequested, this, [this]() {
    if (!isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加进程"));
      return;
    }
    bool ok = false;
    const QString text = QInputDialog::getText(
        this, QStringLiteral("字符串扫描"),
        QStringLiteral("字符串（通配 ?/*；或选正则 ASCII）"), QLineEdit::Normal, QString(), &ok);
    if (!ok || text.isEmpty()) return;
    const QStringList modes = {QStringLiteral("精确匹配"), QStringLiteral("忽略大小写"),
                               QStringLiteral("正则"), QStringLiteral("正则 忽略大小写")};
    bool okMode = false;
    const QString mode =
        QInputDialog::getItem(this, QStringLiteral("字符串扫描"), QStringLiteral("匹配（D76/D83/D84）"),
                              modes, 0, false, &okMode);
    if (!okMode) return;
    const int mi = modes.indexOf(mode);
    const bool regex = (mi >= 2);
    const bool caseInsensitive = (mi == 1 || mi == 3);
    const QStringList encs = {QStringLiteral("ASCII"), QStringLiteral("UTF-16LE")};
    bool okEnc = false;
    const QString enc = QInputDialog::getItem(this, QStringLiteral("字符串扫描"),
                                              QStringLiteral("编码"), encs, 0, false, &okEnc);
    if (!okEnc) return;
    bottom_->setProblem(QString());
    scanWorker_->startStringScan(session_->pid(), text, encs.indexOf(enc) == 1, caseInsensitive,
                                 regex);
  });
  connect(scanPage_, &ScanModePage::tableSaveRequested, this, [this]() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("保存地址表"), QString(),
        QStringLiteral("Cheat Engine table (*.CT);;NovusLab table (*.nltable.json)"));
    if (path.isEmpty()) return;
    if (path.endsWith(QStringLiteral(".CT"), Qt::CaseInsensitive) ||
        path.endsWith(QStringLiteral(".ct"), Qt::CaseInsensitive)) {
      addressTable_->saveToCtFile(path);
    } else {
      addressTable_->saveToFile(path);
    }
  });
  connect(scanPage_, &ScanModePage::tableLoadRequested, this, [this]() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("加载地址表"), QString(),
        QStringLiteral("Cheat Engine table (*.CT);;NovusLab table (*.nltable.json);;All (*.*)"));
    if (path.isEmpty()) return;
    if (path.endsWith(QStringLiteral(".CT"), Qt::CaseInsensitive) ||
        path.endsWith(QStringLiteral(".ct"), Qt::CaseInsensitive)) {
      addressTable_->loadFromCtFile(path);
    } else {
      addressTable_->loadFromFile(path);
    }
  });
  connect(scanPage_, &ScanModePage::tableGroupRequested, this,
          [this](int index, const QString& group) { addressTable_->setGroupAt(index, group); });
  connect(scanPage_, &ScanModePage::tableDescriptionRequested, this,
          [this](int index, const QString& description) {
            addressTable_->setDescriptionAt(index, description);
          });
  connect(scanPage_, &ScanModePage::tableChildRequested, this,
          [this](int parentIndex, qint64 offset) {
            addressTable_->addChildRow(parentIndex, offset, /*value=*/0, /*sizeBytes=*/4);
          });
  connect(scanPage_, &ScanModePage::tablePointerBaseRequested, this,
          [this](int index, bool) { addressTable_->togglePointerBaseAt(index); });
  connect(scanPage_, &ScanModePage::tablePointerFollowRequested, this,
          [this](int parentIndex) { addressTable_->refreshPointerFollow(parentIndex); });
  connect(scanPage_, &ScanModePage::tableToggleGroupRequested, this,
          [this](const QString& group) { addressTable_->toggleGroupCollapsed(group); });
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
              case 5:  // D78 Double
                sz = 8;
                break;
              case 4:  // Float
              case 2:
              default:
                sz = 4;
                break;
            }
            addressTable_->addRow(address, value, sz);
          });
  connect(scanPage_, &ScanModePage::addPointerChainRequested, this,
          [this](quint64 base, qint64 offset, quint64 targetValue) {
            addressTable_->addPointerChain(base, offset, targetValue, /*ptrSize=*/8);
          });
  connect(scanPage_, &ScanModePage::addPointerChainDeepRequested, this,
          [this](const QVector<quint64>& bases, const QVector<qint64>& offsets, quint64 targetValue) {
            addressTable_->addPointerChainDeep(bases, offsets, targetValue, /*ptrSize=*/8);
          });
  connect(debugPage_, &DebugModePage::setRegisterRequested, this,
          [this](const QString& name, quint64 value) {
            QString err;
            if (!debugBackend_->setRegisterValue(name, value, &err)) {
              bottom_->setProblem(err);
              return;
            }
            bottom_->setProblem(QString());
          });
  connect(scanPage_, &ScanModePage::tableSetValueRequested, this,
          [this](int index, quint64 value) { addressTable_->setValueAt(index, value); });
  connect(scanPage_, &ScanModePage::tableFreezeRequested, this,
          [this](int index, bool frozen) { addressTable_->setFrozenAt(index, frozen); });
  connect(scanPage_, &ScanModePage::tableFreezeAllRequested, this,
          [this](bool frozen) { addressTable_->setAllFrozen(frozen); });
  connect(scanPage_, &ScanModePage::tableClearRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无需清空"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清空地址表"),
                              QStringLiteral("清空全部地址表行（含冻结）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    addressTable_->clear();
    bottom_->appendLog(QStringLiteral("AddressTable：已清空（D105 ★B）"));
  });
  connect(scanPage_, &ScanModePage::tableRemoveFrozenRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无冻行"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("删冻行"),
                              QStringLiteral("删除全部冻结行（未冻保留）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const int n = addressTable_->removeAllFrozen();
    bottom_->appendLog(QStringLiteral("AddressTable：删冻行 %1（D111 ★B）").arg(n));
  });
  connect(scanPage_, &ScanModePage::tableRemoveUnfrozenRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无未冻行"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("删未冻行"),
                              QStringLiteral("删除全部未冻结行（冻行保留）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const int n = addressTable_->removeAllUnfrozen();
    bottom_->appendLog(QStringLiteral("AddressTable：删未冻行 %1（D116 ★B）").arg(n));
  });
  connect(scanPage_, &ScanModePage::tableDuplicateRequested, this, [this](int index) {
    if (addressTable_->duplicateAt(index) < 0) {
      bottom_->setProblem(QStringLiteral("再加入失败（请选根行）"));
      return;
    }
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::clearResultsRequested, this, [this]() {
    scanWorker_->clearHits();
    scanPage_->setResultsStub({});
    bottom_->appendLog(QStringLiteral("扫描：已清空结果（D112 ★B）"));
  });
  connect(scanPage_, &ScanModePage::tableRemoveRequested, this,
          [this](int index) { addressTable_->removeAt(index); });
  connect(scanPage_, &ScanModePage::tableRefreshRequested, this,
          [this]() { addressTable_->refreshValuesFromProcess(); });
  connect(scanPage_, &ScanModePage::copyAddressRequested, this, [this](quint64 address) {
    if (address == 0) {
      bottom_->setProblem(QStringLiteral("地址为 0"));
      return;
    }
    const QString s = QStringLiteral("0x%1").arg(address, 0, 16);
    QApplication::clipboard()->setText(s);
    bottom_->appendLog(QStringLiteral("已复制址 %1").arg(s));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyAllResultAddressesRequested, this,
          [this](const QStringList& hexLines) {
            if (hexLines.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无结果址可复制"));
              return;
            }
            QApplication::clipboard()->setText(hexLines.join(QLatin1Char('\n')));
            bottom_->appendLog(QStringLiteral("已批量复制址 %1 行（D108 ★B）").arg(hexLines.size()));
            bottom_->setProblem(QString());
          });
  connect(scanPage_, &ScanModePage::exportTableTextRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    if (texts.isEmpty()) {
      bottom_->setProblem(QStringLiteral("地址表为空，无法导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出地址表文本（D107 · F-26 旁路）"),
        QStringLiteral("novuslab-table.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入表文本"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : texts) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出文本 %1 行 → %2").arg(texts.size()).arg(path));
  });
  connect(scanPage_, &ScanModePage::tableDumpRequested, this, [this](int index) {
    if (!isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加进程"));
      return;
    }
    const quint64 addr = addressTable_->effectiveAddress(index);
    if (addr == 0) {
      bottom_->setProblem(QStringLiteral("有效址为 0"));
      return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Dump 此址（D100 · F-08/N-16 子集）"));
    dlg.resize(720, 480);
    auto* lay = new QVBoxLayout(&dlg);
    auto* text = new QPlainTextEdit(&dlg);
    text->setReadOnly(true);
    text->setPlainText(addressTable_->buildAttachedHexDump(addr, 256));
    lay->addWidget(text);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });
  connect(debugPage_, &DebugModePage::moduleExportsRequested, this, [this](quint64 moduleBase) {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试并停住"));
      return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("模块导出表（D100/D102 · N-09 子集）"));
    dlg.resize(640, 480);
    auto* lay = new QVBoxLayout(&dlg);
    lay->addWidget(new QLabel(QStringLiteral("双击导出行 → SoftBP（D102 ★A）"), &dlg));
    auto* list = new QListWidget(&dlg);
    list->addItems(debugBackend_->buildModuleExportRows(moduleBase));
    connect(list, &QListWidget::itemDoubleClicked, this, [this, &dlg](QListWidgetItem* item) {
      if (!item) return;
      QString t = item->text().trimmed().section(QLatin1Char(' '), 0, 0);
      if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
      bool ok = false;
      const quint64 addr = t.toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
      onBreakpointAddressRequested(addr);
      bottom_->appendLog(QStringLiteral("导出→SoftBP：0x%1").arg(addr, 0, 16));
      dlg.accept();
    });
    lay->addWidget(list);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(buttons);
    dlg.exec();
  });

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
  connect(debugPage_, &DebugModePage::clearAllBreakpointsRequested, this, [this]() {
    if (QMessageBox::question(this, QStringLiteral("清空全部断点"),
                              QStringLiteral("删除全部 Soft / HW / Mem 用户断点？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    debugBackend_->clearUserBreakpoints();
    bottom_->appendLog(QStringLiteral("断点：已清空全部用户断点（D105 ★A）"));
  });
  connect(debugPage_, &DebugModePage::exportBreakpointsRequested, this, [this]() {
    const QStringList rows = debugBackend_->userBreakpointRows();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无断点可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出断点（D107 · N-27 子集）"), QStringLiteral("novuslab-bps.txt"),
        QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入断点文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : rows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 %1 行 → %2").arg(rows.size()).arg(path));
  });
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
        "breakCondition（D57/D64/D82）\n\n"
        "字面量：0 / 1 / true / false\n"
        "寄存器：rax rbx rcx … rip rsp\n"
        "内存：[rsp] [rax+8] dword:[addr]\n"
        "比较：== != < > <= >= && ||\n"
        "模块：mod.main() mod.fromname(\"kernel32.dll\")\n"
        "导出：kernel32.GetProcAddress\n"
        "函数：bswap hibyte/lobyte hiword/loword mem.valid\n"
        "      mem.byte/word/dword/qword(addr)\n"
        "      mem.readstring(addr[,max])  mem.utf16(addr[,max])\n"
        "      mem.writestring(addr,\"x\")  mem.writeutf16(addr,\"x\")\n"
        "      mem.writebyte/word/dword/qword(addr,v)\n"
        "      sym.name(addr)  sym.fromname(\"Name\")\n"
        "      dis.len/iscall/isbranch/isret/isjmp/branchdest(addr)\n"
        "      dis.isnop/isint3/opcount(addr)  dis.mnemonic(addr)\n"
        "      dis.operand(addr, i)\n\n"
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
      dlg.setWindowTitle(QStringLiteral("Trace 日志（D66/D82/D85）"));
      dlg.resize(640, 420);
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
      auto* exportBtn = new QPushButton(QStringLiteral("导出"), &dlg);
      connect(exportBtn, &QPushButton::clicked, this, [this, text]() {
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("导出 Trace"), QStringLiteral("novuslab-trace.txt"),
            QStringLiteral("Text (*.txt)"));
        if (path.isEmpty()) return;
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
          bottom_->setProblem(QStringLiteral("无法写入 Trace 文件"));
          return;
        }
        QTextStream out(&f);
        out << text->toPlainText();
        bottom_->appendLog(QStringLiteral("Trace：已导出 %1").arg(path));
      });
      auto* okBtn = new QPushButton(QStringLiteral("关闭"), &dlg);
      connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
      row->addWidget(clearBtn);
      row->addWidget(exportBtn);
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
  connect(debugPage_, &DebugModePage::pasteSoftBreakpointRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    // 取首个像地址的 token
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    quint64 addr = 0;
    bool ok = false;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) break;
      ok = false;
      addr = 0;
    }
    if (!ok || addr == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    debugBackend_->setUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：粘贴 SoftBP 0x%1（D113 ★A）").arg(addr, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportThreadsRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QStringList rows = debugBackend_->buildThreadRows();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无线程可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出线程（D114 · N-11 子集）"), QStringLiteral("novuslab-threads.txt"),
        QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入线程文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : rows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("线程：已导出 %1 行 → %2").arg(rows.size()).arg(path));
  });
  connect(scanPage_, &ScanModePage::exportResultsRequested, this, [this](const QStringList& rows) {
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无结果可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出扫描结果（D113 · F-04 子集）"),
        QStringLiteral("novuslab-results.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入结果文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : rows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("扫描：已导出结果 %1 行 → %2").arg(rows.size()).arg(path));
  });
  connect(scanPage_, &ScanModePage::copyTableRowRequested, this, [this](const QString& line) {
    if (line.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("无表行可复制"));
      return;
    }
    QApplication::clipboard()->setText(line);
    bottom_->appendLog(QStringLiteral("已复制表行（D114 ★B）"));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportModulesRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QStringList rows = debugBackend_->buildModuleRows();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无模块可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出模块（D111 · N-09 子集）"), QStringLiteral("novuslab-modules.txt"),
        QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入模块文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : rows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("模块：已导出 %1 行 → %2").arg(rows.size()).arg(path));
  });
  connect(debugPage_, &DebugModePage::exportMemoryMapRequested, this, [this]() {
    if (!isDebugging() && !isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加/调试"));
      return;
    }
    const QStringList rows = isDebugging() ? debugBackend_->buildMemoryMapRows()
                                           : addressTable_->buildMemoryMapRows();
    if (rows.isEmpty() || (rows.size() == 1 && rows.first().startsWith(QStringLiteral("（")))) {
      bottom_->setProblem(QStringLiteral("Memory map 为空"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Memory map（D112 · N-08 子集）"),
        QStringLiteral("novuslab-memmap.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Map 文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : rows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("Memory map：已导出 %1 行 → %2").arg(rows.size()).arg(path));
  });
  connect(debugPage_, &DebugModePage::exportCallStackRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString sketch = debugBackend_->buildCallStackSketch();
    if (sketch.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("调用栈为空"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出调用栈（D110 · N-13 子集）"),
        QStringLiteral("novuslab-callstack.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入调用栈文件"));
      return;
    }
    QTextStream out(&f);
    out << sketch;
    if (!sketch.endsWith(QLatin1Char('\n'))) out << '\n';
    bottom_->appendLog(QStringLiteral("调用栈：已导出 → %1").arg(path));
  });
  connect(debugPage_, &DebugModePage::copyCipRequested, this, [this](quint64 addr) {
    if (addr == 0) {
      bottom_->setProblem(QStringLiteral("无有效 CIP"));
      return;
    }
    const QString s = QStringLiteral("0x%1").arg(addr, 0, 16);
    QApplication::clipboard()->setText(s);
    bottom_->appendLog(QStringLiteral("已复制 CIP %1（D109 ★A）").arg(s));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::xrefFindRequested, this,
          [this](quint64 target, int scopeKind, quint64 customStart, quint64 customSize,
                 int matchMode) {
            if (!isDebugging()) {
              debugPage_->setXrefResults({}, {}, {}, QStringLiteral("请先进入调试"));
              return;
            }
            QStringList incoming;
            QStringList outgoing;
            QString scope;
            QString err;
            if (!debugBackend_->findXrefsTo(target, scopeKind, customStart, customSize, &incoming,
                                           &outgoing, &scope, &err, matchMode)) {
              debugPage_->setXrefResults(scope, incoming, outgoing,
                                         err.isEmpty() ? QStringLiteral("找引用失败") : err);
              return;
            }
            QString modeTag = QStringLiteral("代码入边");
            if (matchMode == 1)
              modeTag = QStringLiteral("数据引用");
            else if (matchMode == 2)
              modeTag = QStringLiteral("字符串");
            else if (matchMode == 3)
              modeTag = QStringLiteral("裸指针");
            if (!scope.isEmpty()) scope = modeTag + QStringLiteral(" · ") + scope;
            debugPage_->setXrefResults(scope, incoming, outgoing, {});
            bottom_->appendLog(QStringLiteral("引用：%1 · 目标 0x%2 · %3 · 命中 %4")
                                   .arg(modeTag)
                                   .arg(target, 0, 16)
                                   .arg(scope)
                                   .arg(incoming.size()));
          });
  connect(debugPage_, &DebugModePage::gotoDisasmRequested, this, [this](quint64 addr) {
    QStringList disasm;
    QString regs;
    QString err;
    if (!debugBackend_->viewDisasmAt(addr, &disasm, &regs, &err)) {
      bottom_->setProblem(err.isEmpty() ? QStringLiteral("反汇跳转失败") : err);
      debugPage_->abortDisasmNavApply();
      return;
    }
    debugPage_->applyDisasmView(disasm, regs);
    bottom_->appendLog(QStringLiteral("反汇：视图跳转 0x%1（D115 ★A · 未改 CIP）").arg(addr, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::disasmExtendForwardRequested, this, [this](quint64 lastAddr) {
    QStringList lines;
    QString err;
    if (!debugBackend_->disassembleAfter(lastAddr, 96, &lines, &err)) {
      debugPage_->appendDisasmLines({});
      if (!err.isEmpty()) bottom_->appendLog(QStringLiteral("反汇续解：%1").arg(err));
      return;
    }
    debugPage_->appendDisasmLines(lines);
  });
  connect(debugPage_, &DebugModePage::disasmExtendBackwardRequested, this, [this](quint64 firstAddr) {
    QStringList lines;
    QString err;
    if (!debugBackend_->disassembleBefore(firstAddr, 96, &lines, &err)) {
      debugPage_->prependDisasmLines({});
      if (!err.isEmpty()) bottom_->appendLog(QStringLiteral("反汇向前：%1").arg(err));
      return;
    }
    debugPage_->prependDisasmLines(lines);
  });
  connect(debugPage_, &DebugModePage::exportRegistersRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString text = debugBackend_->currentRegsText();
    if (text.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("寄存器为空"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出寄存器（D116 · N-12 子集）"),
        QStringLiteral("novuslab-regs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入寄存器文件"));
      return;
    }
    QTextStream out(&f);
    out << text;
    if (!text.endsWith(QLatin1Char('\n'))) out << '\n';
    bottom_->appendLog(QStringLiteral("寄存器：已导出 → %1").arg(path));
  });
  connect(debugPage_, &DebugModePage::returnToCipRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const quint64 cip = debugBackend_->currentCip();
    if (cip == 0) {
      bottom_->setProblem(QStringLiteral("CIP 无效"));
      return;
    }
    QStringList disasm;
    QString regs;
    QString err;
    if (!debugBackend_->viewDisasmAt(cip, &disasm, &regs, &err)) {
      bottom_->setProblem(err.isEmpty() ? QStringLiteral("回到 CIP 失败") : err);
      debugPage_->abortDisasmNavApply();
      return;
    }
    debugPage_->applyDisasmView(disasm, regs);
    bottom_->appendLog(QStringLiteral("反汇：回到 CIP 0x%1（D117 ★A）").arg(cip, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportDumpRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString dump = debugBackend_->buildMemoryDump(0, 256);
    if (dump.trimmed().isEmpty() || dump.startsWith(QStringLiteral("（"))) {
      bottom_->setProblem(QStringLiteral("Dump 为空"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Dump（D118 · N-16 子集）"), QStringLiteral("novuslab-dump.txt"),
        QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Dump 文件"));
      return;
    }
    QTextStream out(&f);
    out << dump;
    if (!dump.endsWith(QLatin1Char('\n'))) out << '\n';
    bottom_->appendLog(QStringLiteral("Dump：已导出 → %1").arg(path));
  });
  connect(scanPage_, &ScanModePage::exportFrozenRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList frozen;
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0) continue;
      if (!texts[i].contains(QStringLiteral(" [冻]"))) continue;
      frozen.append(texts[i]);
    }
    if (frozen.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻结行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出冻行（D117 · F-06 子集）"), QStringLiteral("novuslab-frozen.txt"),
        QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入冻行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : frozen) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出冻行 %1 → %2").arg(frozen.size()).arg(path));
  });
  connect(scanPage_, &ScanModePage::pasteDescriptionRequested, this, [this](int index) {
    const QString clip = QApplication::clipboard()->text();
    if (clip.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    // 单行备注：去掉换行
    QString d = clip.trimmed();
    d.replace(QLatin1Char('\r'), QLatin1Char(' '));
    d.replace(QLatin1Char('\n'), QLatin1Char(' '));
    addressTable_->setDescriptionAt(index, d);
    bottom_->appendLog(QStringLiteral("AddressTable：已粘贴备注（D118 ★B）"));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::softBpAtCipRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const quint64 cip = debugBackend_->currentCip();
    if (cip == 0) {
      bottom_->setProblem(QStringLiteral("CIP 无效"));
      return;
    }
    debugBackend_->setUserBreakpoint(cip);
    bottom_->appendLog(QStringLiteral("断点：CIP SoftBP 0x%1（D119 ★A）").arg(cip, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻址 %1 行（D119 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportStackDumpRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const quint64 csp = debugBackend_->currentCsp();
    if (csp == 0) {
      bottom_->setProblem(QStringLiteral("CSP 无效"));
      return;
    }
    const QString dump = debugBackend_->buildMemoryDump(csp, 256);
    if (dump.trimmed().isEmpty() || dump.startsWith(QStringLiteral("（"))) {
      bottom_->setProblem(QStringLiteral("栈 Dump 为空"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出栈 Dump（D120 · N-17 子集）"),
        QStringLiteral("novuslab-stack.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入栈文件"));
      return;
    }
    QTextStream out(&f);
    out << QStringLiteral("; CSP=0x%1\n").arg(csp, 0, 16);
    out << dump;
    if (!dump.endsWith(QLatin1Char('\n'))) out << '\n';
    bottom_->appendLog(QStringLiteral("栈：已导出 CSP Dump → %1").arg(path));
  });
  connect(scanPage_, &ScanModePage::tableFoldAllRequested, this, [this](bool collapsed) {
    addressTable_->setAllGroupsCollapsed(collapsed);
  });
  connect(debugPage_, &DebugModePage::exportGraphRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString sketch = debugBackend_->buildControlFlowSketch();
    if (sketch.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("Graph 为空"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Graph（D121 · N-30 子集）"), QStringLiteral("novuslab-graph.txt"),
        QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Graph 文件"));
      return;
    }
    QTextStream out(&f);
    out << sketch;
    if (!sketch.endsWith(QLatin1Char('\n'))) out << '\n';
    bottom_->appendLog(QStringLiteral("Graph：已导出 → %1").arg(path));
  });
  connect(scanPage_, &ScanModePage::tableClearGroupsRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无分组"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清全部分组"),
                              QStringLiteral("清除全部行的分组标签（不删行）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const int n = addressTable_->clearAllGroups();
    bottom_->appendLog(QStringLiteral("AddressTable：清分组 %1 行（D121 ★B）").arg(n));
  });
  connect(debugPage_, &DebugModePage::copyBreakpointAddressesRequested, this, [this]() {
    const QStringList rows = debugBackend_->userBreakpointRows();
    QStringList addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : rows) {
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无断点址可复制"));
      return;
    }
    QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制断点址 %1 行（D122 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::tableStatsRequested, this, [this]() {
    int total = 0;
    int frozen = 0;
    addressTable_->countRows(&total, &frozen);
    bottom_->appendLog(
        QStringLiteral("AddressTable：统计 行=%1 冻=%2（D122 ★B）").arg(total).arg(frozen));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSourceRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString hint = debugBackend_->buildSourceHint();
    if (hint.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("Source 提示为空"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Source（D123 · N-10 子集）"),
        QStringLiteral("novuslab-source.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Source 文件"));
      return;
    }
    QTextStream out(&f);
    out << hint;
    if (!hint.endsWith(QLatin1Char('\n'))) out << '\n';
    bottom_->appendLog(QStringLiteral("Source：已导出 → %1").arg(path));
  });
  connect(scanPage_, &ScanModePage::tableClearDescriptionsRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无备注"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清全部备注"),
                              QStringLiteral("清除全部行的设备注（不删行）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const int n = addressTable_->clearAllDescriptions();
    bottom_->appendLog(QStringLiteral("AddressTable：清备注 %1 行（D123 ★B）").arg(n));
  });
  connect(debugPage_, &DebugModePage::copyGraphRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString sketch = debugBackend_->buildControlFlowSketch();
    if (sketch.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("Graph 为空"));
      return;
    }
    QApplication::clipboard()->setText(sketch);
    bottom_->appendLog(QStringLiteral("Graph：已复制到剪贴板（D124 ★A）"));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUnfrozenRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList unfrozen;
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0) continue;
      if (texts[i].contains(QStringLiteral(" [冻]"))) continue;
      unfrozen.append(texts[i]);
    }
    if (unfrozen.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出未冻行（D124 · F-06 子集）"),
        QStringLiteral("novuslab-unfrozen.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入未冻行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : unfrozen) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("AddressTable：已导出未冻行 %1 → %2").arg(unfrozen.size()).arg(path));
  });
  connect(debugPage_, &DebugModePage::copyCallStackRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString sketch = debugBackend_->buildCallStackSketch();
    if (sketch.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("调用栈为空"));
      return;
    }
    QApplication::clipboard()->setText(sketch);
    bottom_->appendLog(QStringLiteral("调用栈：已复制到剪贴板（D125 ★A）"));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻址 %1 行（D125 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyRegistersRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString text = debugBackend_->currentRegsText();
    if (text.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("寄存器为空"));
      return;
    }
    QApplication::clipboard()->setText(text);
    bottom_->appendLog(QStringLiteral("寄存器：已复制到剪贴板（D126 ★A）"));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyAllTableAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无表址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制全部表址 %1 行（D126 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemoryMapRequested, this, [this]() {
    if (!isDebugging() && !isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加/调试"));
      return;
    }
    const QStringList rows = isDebugging() ? debugBackend_->buildMemoryMapRows()
                                           : addressTable_->buildMemoryMapRows();
    if (rows.isEmpty() || (rows.size() == 1 && rows.first().startsWith(QStringLiteral("（")))) {
      bottom_->setProblem(QStringLiteral("Memory map 为空"));
      return;
    }
    QApplication::clipboard()->setText(rows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("Memory map：已复制 %1 行（D127 ★A）").arg(rows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::pasteGroupRequested, this, [this](int index) {
    const QString clip = QApplication::clipboard()->text();
    if (clip.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QString g = clip.trimmed();
    g.replace(QLatin1Char('\r'), QLatin1Char(' '));
    g.replace(QLatin1Char('\n'), QLatin1Char(' '));
    addressTable_->setGroupAt(index, g);
    bottom_->appendLog(QStringLiteral("AddressTable：已粘贴分组（D127 ★B）"));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyModulesRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QStringList rows = debugBackend_->buildModuleRows();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无模块可复制"));
      return;
    }
    QApplication::clipboard()->setText(rows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("模块：已复制 %1 行（D128 ★A）").arg(rows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList described;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      described.append(texts[i]);
    }
    if (described.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有备注行（D128 · F-05 子集）"),
        QStringLiteral("novuslab-described.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : described) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("AddressTable：已导出有备注行 %1 → %2").arg(described.size()).arg(path));
  });
  connect(debugPage_, &DebugModePage::copyThreadsRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QStringList rows = debugBackend_->buildThreadRows();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无线程可复制"));
      return;
    }
    QApplication::clipboard()->setText(rows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("线程：已复制 %1 行（D129 ★A）").arg(rows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportGroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList grouped;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      grouped.append(texts[i]);
    }
    if (grouped.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有分组行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有分组行（D129 · F-05 子集）"),
        QStringLiteral("novuslab-grouped.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有分组行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : grouped) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("AddressTable：已导出有分组行 %1 → %2").arg(grouped.size()).arg(path));
  });
  connect(debugPage_, &DebugModePage::copyDumpRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString dump = debugBackend_->buildMemoryDump(0, 256);
    if (dump.trimmed().isEmpty() || dump.startsWith(QStringLiteral("（"))) {
      bottom_->setProblem(QStringLiteral("Dump 为空"));
      return;
    }
    QApplication::clipboard()->setText(dump);
    bottom_->appendLog(QStringLiteral("Dump：已复制到剪贴板（D130 ★A）"));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupNamesRequested, this, [this]() {
    QStringList names;
    QSet<QString> seen;
    const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      const QString g = r.group.trimmed();
      if (g.isEmpty() || seen.contains(g)) continue;
      seen.insert(g);
      names.append(g);
    }
    if (names.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无分组名可复制"));
      return;
    }
    QApplication::clipboard()->setText(names.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制分组名 %1 个（D130 ★B）").arg(names.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyStackDumpRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const quint64 csp = debugBackend_->currentCsp();
    if (csp == 0) {
      bottom_->setProblem(QStringLiteral("CSP 无效"));
      return;
    }
    const QString dump = debugBackend_->buildMemoryDump(csp, 256);
    if (dump.trimmed().isEmpty() || dump.startsWith(QStringLiteral("（"))) {
      bottom_->setProblem(QStringLiteral("栈 Dump 为空"));
      return;
    }
    QString text = QStringLiteral("; CSP=0x%1\n").arg(csp, 0, 16);
    text += dump;
    QApplication::clipboard()->setText(text);
    bottom_->appendLog(QStringLiteral("栈：已复制 CSP Dump（D131 ★A）"));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUngroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList ungrouped;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      ungrouped.append(texts[i]);
    }
    if (ungrouped.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无分组行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无分组行（D131 · F-05 子集）"),
        QStringLiteral("novuslab-ungrouped.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无分组行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : ungrouped) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("AddressTable：已导出无分组行 %1 → %2").arg(ungrouped.size()).arg(path));
  });
  connect(debugPage_, &DebugModePage::copySourceRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString hint = debugBackend_->buildSourceHint();
    if (hint.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("Source 提示为空"));
      return;
    }
    QApplication::clipboard()->setText(hint);
    bottom_->appendLog(QStringLiteral("Source：已复制到剪贴板（D132 ★A）"));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyDescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有备注址 %1 行（D132 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyDisasmRequested, this, [this](const QString& text) {
    if (text.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("反汇为空"));
      return;
    }
    QApplication::clipboard()->setText(text);
    bottom_->appendLog(QStringLiteral("反汇：已复制到剪贴板（D133 ★A）"));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有分组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有分组址 %1 行（D133 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyTraceRequested, this, [this]() {
    const QStringList rows = debugBackend_->traceLogRows();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("Trace 为空（先 Trace 记录）"));
      return;
    }
    QApplication::clipboard()->setText(rows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("Trace：已复制 %1 行（D134 ★A）").arg(rows.size()));
    bottom_->setProblem(QString());
  });
  connect(bottom_, &BottomStatusPanel::copyLogRequested, this, [this]() {
    const QString text = bottom_->logPlainText();
    if (text.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("日志为空"));
      return;
    }
    QApplication::clipboard()->setText(text);
    bottom_->appendLog(QStringLiteral("日志：已复制到剪贴板（D134 ★B）"));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyBreakpointListRequested, this, [this]() {
    const QStringList rows = debugBackend_->userBreakpointRows();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无断点可复制"));
      return;
    }
    QApplication::clipboard()->setText(rows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制列表 %1 行（D135 ★A）").arg(rows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::tableRemoveUndescribedRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无行可删"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("删无备注行"),
                              QStringLiteral("删除全部无备注的行（有备注保留）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const int n = addressTable_->removeAllUndescribed();
    bottom_->appendLog(QStringLiteral("AddressTable：删无备注行 %1（D135 ★B）").arg(n));
  });
  connect(debugPage_, &DebugModePage::copyModuleExportsRequested, this, [this](quint64 moduleBase) {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    if (moduleBase == 0) {
      bottom_->setProblem(QStringLiteral("请先选中模块"));
      return;
    }
    const QStringList rows = debugBackend_->buildModuleExportRows(moduleBase);
    if (rows.isEmpty() || (rows.size() == 1 && rows.first().startsWith(QStringLiteral("（")))) {
      bottom_->setProblem(QStringLiteral("导出表为空"));
      return;
    }
    QApplication::clipboard()->setText(rows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("导出表：已复制 %1 行（D136 ★A）").arg(rows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::resultStatsRequested, this, [this](int count) {
    if (count <= 0) {
      bottom_->setProblem(QStringLiteral("无扫描结果"));
      return;
    }
    bottom_->appendLog(QStringLiteral("扫描：结果统计 行=%1（D136 ★B）").arg(count));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList soft;
    for (const QString& row : all) {
      if (row.startsWith(QStringLiteral("Soft"))) soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点可复制"));
      return;
    }
    QApplication::clipboard()->setText(soft.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Soft %1 行（D137 ★A）").arg(soft.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::descriptionStatsRequested, this, [this]() {
    int described = 0;
    int undescribed = 0;
    addressTable_->countDescriptions(&described, &undescribed);
    bottom_->appendLog(QStringLiteral("AddressTable：备注统计 有=%1 无=%2（D137 ★B）")
                           .arg(described)
                           .arg(undescribed));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hw;
    for (const QString& row : all) {
      if (row.startsWith(QStringLiteral("HW"))) hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点可复制"));
      return;
    }
    QApplication::clipboard()->setText(hw.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 HW %1 行（D138 ★A）").arg(hw.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::tableInvertFreezeRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->setProblem(QStringLiteral("地址表为空"));
      return;
    }
    const int n = addressTable_->invertAllFrozen();
    bottom_->appendLog(QStringLiteral("AddressTable：反转冻结 %1 行（D138 ★B）").arg(n));
  });
  connect(debugPage_, &DebugModePage::copyMemBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList mem;
    for (const QString& row : all) {
      if (row.startsWith(QStringLiteral("Mem"))) mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点可复制"));
      return;
    }
    QApplication::clipboard()->setText(mem.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Mem %1 行（D139 ★A）").arg(mem.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::tableRemoveUngroupedRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无行可删"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("删无分组行"),
                              QStringLiteral("删除全部无分组的行（有分组保留）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const int n = addressTable_->removeAllUngrouped();
    bottom_->appendLog(QStringLiteral("AddressTable：删无分组行 %1（D139 ★B）").arg(n));
  });
  connect(debugPage_, &DebugModePage::breakpointStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    int soft = 0;
    int hw = 0;
    int mem = 0;
    for (const QString& row : all) {
      if (row.startsWith(QStringLiteral("Soft")))
        ++soft;
      else if (row.startsWith(QStringLiteral("HW")))
        ++hw;
      else if (row.startsWith(QStringLiteral("Mem")))
        ++mem;
    }
    bottom_->appendLog(QStringLiteral("断点：统计 Soft=%1 HW=%2 Mem=%3 合计=%4（D140 ★A）")
                           .arg(soft)
                           .arg(hw)
                           .arg(mem)
                           .arg(all.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::groupStatsRequested, this, [this]() {
    int grouped = 0;
    int ungrouped = 0;
    int unique = 0;
    addressTable_->countGroups(&grouped, &ungrouped, &unique);
    bottom_->appendLog(QStringLiteral("AddressTable：分组统计 有组行=%1 无组行=%2 组数=%3（D140 ★B）")
                           .arg(grouped)
                           .arg(ungrouped)
                           .arg(unique));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyConditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList cond;
    for (const QString& row : all) {
      // Soft/HW/Mem 带条件时含「  ·  」（双空格·双空格）尾段
      if (row.contains(QStringLiteral("  ·  "))) cond.append(row);
    }
    if (cond.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有条件断点可复制"));
      return;
    }
    QApplication::clipboard()->setText(cond.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制有条件 %1 行（D141 ★A）").arg(cond.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUngroupedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无分组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无分组址 %1 行（D141 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::conditionalBreakpointStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    int withCond = 0;
    int without = 0;
    for (const QString& row : all) {
      if (row.contains(QStringLiteral("  ·  ")))
        ++withCond;
      else
        ++without;
    }
    bottom_->appendLog(QStringLiteral("断点：条件统计 有=%1 无=%2 合计=%3（D142 ★A）")
                           .arg(withCond)
                           .arg(without)
                           .arg(all.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedDescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].group.trimmed().isEmpty()) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组有备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有组有备注址 %1 行（D142 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyUnconditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList uncond;
    for (const QString& row : all) {
      if (!row.contains(QStringLiteral("  ·  "))) uncond.append(row);
    }
    if (uncond.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无条件断点可复制"));
      return;
    }
    QApplication::clipboard()->setText(uncond.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制无条件 %1 行（D143 ★A）").arg(uncond.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUndescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无备注址 %1 行（D143 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList soft;
    for (const QString& row : all) {
      if (row.startsWith(QStringLiteral("Soft"))) soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 断点（D145 · N-27 子集）"),
        QStringLiteral("novuslab-soft-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Soft 断点文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : soft) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 Soft %1 行 → %2（D145 ★A）").arg(soft.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList undescribed;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      undescribed.append(texts[i]);
    }
    if (undescribed.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无备注行（D145 · F-05 子集）"),
        QStringLiteral("novuslab-undescribed.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : undescribed) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出无备注行 %1 → %2（D145 ★B）")
                           .arg(undescribed.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportHwBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hw;
    for (const QString& row : all) {
      if (row.startsWith(QStringLiteral("HW"))) hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 断点（D147 · N-27 子集）"),
        QStringLiteral("novuslab-hw-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 HW 断点文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hw) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 HW %1 行 → %2（D147 ★A）").arg(hw.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportGroupedDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组有备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有组有备注行（D147 · F-05 子集）"),
        QStringLiteral("novuslab-grouped-described.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有组有备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出有组有备注行 %1 → %2（D147 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList mem;
    for (const QString& row : all) {
      if (row.startsWith(QStringLiteral("Mem"))) mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 断点（D149 · N-27 子集）"),
        QStringLiteral("novuslab-mem-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Mem 断点文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : mem) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 Mem %1 行 → %2（D149 ★A）").arg(mem.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportGroupedUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组无备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有组无备注行（D150 · F-05 子集）"),
        QStringLiteral("novuslab-grouped-undescribed.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有组无备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : outRows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出有组无备注行 %1 → %2（D150 ★B）")
                           .arg(outRows.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearAllBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    int withCond = 0;
    for (const QString& row : all) {
      if (row.contains(QStringLiteral("  ·  "))) ++withCond;
    }
    if (withCond == 0) {
      bottom_->setProblem(QStringLiteral("无条件可清除"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清除全部条件"),
                              QStringLiteral("清除 %1 条 breakCondition（断点保留，变必停）？")
                                  .arg(withCond),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    int cleared = 0;
    for (const QString& row : all) {
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) continue;
      debugBackend_->setUserBreakpointCondition(addr, QString());
      ++cleared;
    }
    bottom_->appendLog(QStringLiteral("断点：已清条件 %1 条（D151 ★A）").arg(cleared));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportUnconditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList uncond;
    for (const QString& row : all) {
      if (!row.contains(QStringLiteral("  ·  "))) uncond.append(row);
    }
    if (uncond.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无条件断点可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无条件断点（D152 · N-27 子集）"),
        QStringLiteral("novuslab-uncond-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无条件断点文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : uncond) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出无条件 %1 行 → %2（D152 ★A）").arg(uncond.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUngroupedDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组有备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无组有备注行（D152 · F-05 子集）"),
        QStringLiteral("novuslab-ungrouped-described.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无组有备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : outRows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出无组有备注行 %1 → %2（D152 ★B）")
                           .arg(outRows.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportConditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList cond;
    for (const QString& row : all) {
      if (row.contains(QStringLiteral("  ·  "))) cond.append(row);
    }
    if (cond.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有条件断点可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有条件断点（D153 · N-27 子集）"),
        QStringLiteral("novuslab-cond-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有条件断点文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : cond) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出有条件 %1 行 → %2（D153 ★A）").arg(cond.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUngroupedUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组无备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无组无备注行（D153 · F-05 子集）"),
        QStringLiteral("novuslab-ungrouped-undescribed.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无组无备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : outRows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出无组无备注行 %1 → %2（D153 ★B）")
                           .arg(outRows.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedUndescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].group.trimmed().isEmpty()) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组无备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有组无备注址 %1 行（D154 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftBreakpointAddressesRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点址可复制"));
      return;
    }
    QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Soft 址 %1 行（D155 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwBreakpointAddressesRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点址可复制"));
      return;
    }
    QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 HW 址 %1 行（D156 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUngroupedDescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].group.trimmed().isEmpty()) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组有备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无组有备注址 %1 行（D155 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUngroupedUndescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].group.trimmed().isEmpty()) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组无备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无组无备注址 %1 行（D156 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemBreakpointAddressesRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点址可复制"));
      return;
    }
    QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Mem 址 %1 行（D157 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenGroupedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有组址 %1 行（D157 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteBreakpointConditionRequested, this, [this](quint64 addr) {
    if (addr == 0) {
      bottom_->setProblem(QStringLiteral("请先选中断点"));
      return;
    }
    const QString clip = QApplication::clipboard()->text().trimmed();
    if (clip.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空，无法粘贴条件"));
      return;
    }
    debugBackend_->setUserBreakpointCondition(addr, clip);
    bottom_->appendLog(QStringLiteral("断点：已粘贴条件 @ 0x%1（D158 ★A）").arg(addr, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySelectedBreakpointConditionRequested, this,
          [this](const QString& condition) {
            if (condition.trimmed().isEmpty()) {
              bottom_->setProblem(QStringLiteral("选中断点无条件可复制"));
              return;
            }
            QApplication::clipboard()->setText(condition.trimmed());
            bottom_->appendLog(QStringLiteral("断点：已复制选中条件（D159 ★A）"));
            bottom_->setProblem(QString());
          });
  connect(scanPage_, &ScanModePage::copyFrozenDescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有备注址 %1 行（D159 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearSelectedBreakpointConditionRequested, this,
          [this](quint64 addr) {
            if (addr == 0) {
              bottom_->setProblem(QStringLiteral("请先选中断点"));
              return;
            }
            debugBackend_->setUserBreakpointCondition(addr, QString());
            bottom_->appendLog(
                QStringLiteral("断点：已清除选中条件 @ 0x%1（D161 ★A）").arg(addr, 0, 16));
            bottom_->setProblem(QString());
          });
  connect(scanPage_, &ScanModePage::copyUnfrozenGroupedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且有组址 %1 行（D161 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftBreakpointAddressesRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 断点址（D162 · N-27 子集）"),
        QStringLiteral("novuslab-soft-bp-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Soft 断点址文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& a : addrs) out << a << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 Soft 址 %1 行 → %2（D162 ★A）").arg(addrs.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportHwBreakpointAddressesRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 断点址（D163 · N-27 子集）"),
        QStringLiteral("novuslab-hw-bp-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 HW 断点址文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& a : addrs) out << a << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 HW 址 %1 行 → %2（D163 ★A）").arg(addrs.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenDescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且有备注址 %1 行（D163 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemBreakpointAddressesRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 断点址（D164 · N-27 子集）"),
        QStringLiteral("novuslab-mem-bp-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Mem 断点址文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& a : addrs) out << a << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 Mem 址 %1 行 → %2（D164 ★A）").arg(addrs.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySelectedBreakpointAddressRequested, this,
          [this](quint64 addr) {
            if (addr == 0) {
              bottom_->setProblem(QStringLiteral("请先选中有效断点"));
              return;
            }
            QApplication::clipboard()->setText(QStringLiteral("0x%1").arg(addr, 0, 16));
            bottom_->appendLog(
                QStringLiteral("断点：已复制选中址 0x%1（D165 ★A）").arg(addr, 0, 16));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::pasteHwBreakpointRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    quint64 addr = 0;
    bool ok = false;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) break;
      ok = false;
      addr = 0;
    }
    if (!ok || addr == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    debugBackend_->setUserHardwareBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：粘贴 HW 执行断 0x%1（D166 ★A）").arg(addr, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有指针址 %1 行（D166 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteHwWriteBreakpointRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    quint64 addr = 0;
    bool ok = false;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) break;
      ok = false;
      addr = 0;
    }
    if (!ok || addr == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    debugBackend_->setUserHardwareWriteBreakpoint(addr, 1);
    bottom_->appendLog(QStringLiteral("断点：粘贴 HW 写断 0x%1 sz1（D167 ★A）").arg(addr, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteMemWriteBreakpointRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    quint64 addr = 0;
    bool ok = false;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) break;
      ok = false;
      addr = 0;
    }
    if (!ok || addr == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    debugBackend_->setUserMemoryBreakpoint(addr, 0x1000, DebugBackendClient::MemKind::Write);
    bottom_->appendLog(
        QStringLiteral("断点：粘贴 Mem 写断 0x%1 len=0x1000（D168 ★A）").arg(addr, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且有指针址 %1 行（D168 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteMemReadBreakpointRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    quint64 addr = 0;
    bool ok = false;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) break;
      ok = false;
      addr = 0;
    }
    if (!ok || addr == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    debugBackend_->setUserMemoryBreakpoint(addr, 0x1000, DebugBackendClient::MemKind::Read);
    bottom_->appendLog(
        QStringLiteral("断点：粘贴 Mem 读断 0x%1 len=0x1000（D169 ★A）").arg(addr, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteMemExecuteBreakpointRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    quint64 addr = 0;
    bool ok = false;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) break;
      ok = false;
      addr = 0;
    }
    if (!ok || addr == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    debugBackend_->setUserMemoryBreakpoint(addr, 0x1000, DebugBackendClient::MemKind::Execute);
    bottom_->appendLog(
        QStringLiteral("断点：粘贴 Mem 执行断 0x%1 len=0x1000（D170 ★A）").arg(addr, 0, 16));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].group.trimmed().isEmpty()) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组且有指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有组且有指针址 %1 行（D170 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearSoftBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) addrs.append(addr);
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点可清空"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清空 Soft 断点"),
                              QStringLiteral("删除全部 Soft 断点（%1）？HW/Mem 保留")
                                  .arg(addrs.size()),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    for (quint64 addr : addrs) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：已清空 Soft %1 条（D171 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearHwBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) addrs.append(addr);
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点可清空"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清空 HW 断点"),
                              QStringLiteral("删除全部 HW/HW-W 断点（%1）？Soft/Mem 保留")
                                  .arg(addrs.size()),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    for (quint64 addr : addrs) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：已清空 HW %1 条（D172 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyDescribedPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].description.trimmed().isEmpty()) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无备注且有指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制备注且有指针址 %1 行（D172 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearMemBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) addrs.append(addr);
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点可清空"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清空 Mem 断点"),
                              QStringLiteral("删除全部 Mem-* 断点（%1）？Soft/HW 保留")
                                  .arg(addrs.size()),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    for (quint64 addr : addrs) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：已清空 Mem %1 条（D173 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearSoftBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) addrs.append(addr);
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 条件可清除"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清除 Soft 条件"),
                              QStringLiteral("清除 %1 条 Soft breakCondition（断点保留，HW/Mem 条件不动）？")
                                  .arg(addrs.size()),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    for (quint64 addr : addrs) debugBackend_->setUserBreakpointCondition(addr, QString());
    bottom_->appendLog(QStringLiteral("断点：已清 Soft 条件 %1 条（D174 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUngroupedPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].group.trimmed().isEmpty()) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组且有指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无组且有指针址 %1 行（D174 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearHwBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) addrs.append(addr);
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 条件可清除"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清除 HW 条件"),
                              QStringLiteral("清除 %1 条 HW breakCondition（断点保留，Soft/Mem 条件不动）？")
                                  .arg(addrs.size()),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    for (quint64 addr : addrs) debugBackend_->setUserBreakpointCondition(addr, QString());
    bottom_->appendLog(QStringLiteral("断点：已清 HW 条件 %1 条（D175 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearMemBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> addrs;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) addrs.append(addr);
    }
    if (addrs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 条件可清除"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("清除 Mem 条件"),
                              QStringLiteral("清除 %1 条 Mem breakCondition（断点保留，Soft/HW 条件不动）？")
                                  .arg(addrs.size()),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    for (quint64 addr : addrs) debugBackend_->setUserBreakpointCondition(addr, QString());
    bottom_->appendLog(QStringLiteral("断点：已清 Mem 条件 %1 条（D176 ★A）").arg(addrs.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportGroupedPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组且有指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有组且有指针行（D176 · F-05∩F-07 子集）"),
        QStringLiteral("novuslab-grouped-pointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有组且有指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出有组且有指针行 %1 → %2（D176 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftConditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              if (!row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Soft 有条件断点址可复制"));
              return;
            }
            QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 Soft 有条件址 %1 行（D177 ★A）").arg(addrs.size()));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::copyHwConditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              if (!row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 HW 有条件断点址可复制"));
              return;
            }
            QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 HW 有条件址 %1 行（D178 ★A）").arg(addrs.size()));
            bottom_->setProblem(QString());
          });
  connect(scanPage_, &ScanModePage::exportUngroupedPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组且有指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无组且有指针行（D177 · F-05∩F-07 子集）"),
        QStringLiteral("novuslab-ungrouped-pointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无组且有指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出无组且有指针行 %1 → %2（D177 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportDescribedPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有备注且有指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有备注且有指针行（D178 · F-05∩F-07 子集）"),
        QStringLiteral("novuslab-described-pointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有备注且有指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出有备注且有指针行 %1 → %2（D178 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemConditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              if (!row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Mem 有条件断点址可复制"));
              return;
            }
            QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 Mem 有条件址 %1 行（D179 ★A）").arg(addrs.size()));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::copySoftUnconditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              if (row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Soft 无条件断点址可复制"));
              return;
            }
            QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 Soft 无条件址 %1 行（D180 ★A）").arg(addrs.size()));
            bottom_->setProblem(QString());
          });
  connect(scanPage_, &ScanModePage::exportFrozenPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出冻且有指针行（D179 · F-06∩F-07 子集）"),
        QStringLiteral("novuslab-frozen-pointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入冻且有指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出冻且有指针行 %1 → %2（D179 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUnfrozenPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出未冻且有指针行（D180 · F-06∩F-07 子集）"),
        QStringLiteral("novuslab-unfrozen-pointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入未冻且有指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出未冻且有指针行 %1 → %2（D180 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwUnconditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              if (row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 HW 无条件断点址可复制"));
              return;
            }
            QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 HW 无条件址 %1 行（D181 ★A）").arg(addrs.size()));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::copyMemUnconditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              if (row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Mem 无条件断点址可复制"));
              return;
            }
            QApplication::clipboard()->setText(addrs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 Mem 无条件址 %1 行（D182 ★A）").arg(addrs.size()));
            bottom_->setProblem(QString());
          });
  connect(scanPage_, &ScanModePage::exportFrozenGroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有组行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出冻且有组行（D181 · F-06∩F-05 子集）"),
        QStringLiteral("novuslab-frozen-grouped.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入冻且有组行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出冻且有组行 %1 → %2（D181 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportFrozenDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出冻且有备注行（D182 · F-06∩F-05 子集）"),
        QStringLiteral("novuslab-frozen-described.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入冻且有备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出冻且有备注行 %1 → %2（D182 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftUnconditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              if (row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Soft 无条件断点址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 Soft 无条件断点址（D183 · N-27 子集）"),
                QStringLiteral("novuslab-soft-uncond-addrs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 Soft 无条件断点址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& a : addrs) out << a << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 Soft 无条件址 %1 行 → %2（D183 ★A）")
                                   .arg(addrs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::exportHwUnconditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              if (row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 HW 无条件断点址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 HW 无条件断点址（D184 · N-27 子集）"),
                QStringLiteral("novuslab-hw-uncond-addrs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 HW 无条件断点址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& a : addrs) out << a << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 HW 无条件址 %1 行 → %2（D184 ★A）")
                                   .arg(addrs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(scanPage_, &ScanModePage::exportUnfrozenGroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有组行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出未冻且有组行（D183 · F-06∩F-05 子集）"),
        QStringLiteral("novuslab-unfrozen-grouped.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入未冻且有组行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出未冻且有组行 %1 → %2（D183 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUnfrozenDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出未冻且有备注行（D184 · F-06∩F-05 子集）"),
        QStringLiteral("novuslab-unfrozen-described.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入未冻且有备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出未冻且有备注行 %1 → %2（D184 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemUnconditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              if (row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Mem 无条件断点址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 Mem 无条件断点址（D185 · N-27 子集）"),
                QStringLiteral("novuslab-mem-uncond-addrs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 Mem 无条件断点址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& a : addrs) out << a << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 Mem 无条件址 %1 行 → %2（D185 ★A）")
                                   .arg(addrs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::exportSoftConditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              if (!row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Soft 有条件断点址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 Soft 有条件断点址（D186 · N-27 子集）"),
                QStringLiteral("novuslab-soft-cond-addrs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 Soft 有条件断点址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& a : addrs) out << a << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 Soft 有条件址 %1 行 → %2（D186 ★A）")
                                   .arg(addrs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::exportHwConditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              if (!row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 HW 有条件断点址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 HW 有条件断点址（D187 · N-27 子集）"),
                QStringLiteral("novuslab-hw-cond-addrs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 HW 有条件断点址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& a : addrs) out << a << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 HW 有条件址 %1 行 → %2（D187 ★A）")
                                   .arg(addrs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::exportMemConditionalBreakpointAddressesRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList addrs;
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              if (!row.contains(QStringLiteral("  ·  "))) continue;
              const auto m = re.match(row);
              if (!m.hasMatch()) continue;
              addrs.append(QStringLiteral("0x%1").arg(m.captured(1)));
            }
            if (addrs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Mem 有条件断点址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 Mem 有条件断点址（D188 · N-27 子集）"),
                QStringLiteral("novuslab-mem-cond-addrs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 Mem 有条件断点址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& a : addrs) out << a << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 Mem 有条件址 %1 行 → %2（D188 ★A）")
                                   .arg(addrs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::exportSoftConditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList soft;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 有条件断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 有条件断点行（D189 · N-27 子集）"),
        QStringLiteral("novuslab-soft-cond-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Soft 有条件断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : soft) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 Soft 有条件行 %1 → %2（D189 ★A）")
                           .arg(soft.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportHwConditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hw;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 有条件断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 有条件断点行（D190 · N-27 子集）"),
        QStringLiteral("novuslab-hw-cond-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 HW 有条件断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hw) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 HW 有条件行 %1 → %2（D190 ★A）").arg(hw.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemConditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList mem;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 有条件断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 有条件断点行（D191 · N-27 子集）"),
        QStringLiteral("novuslab-mem-cond-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Mem 有条件断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : mem) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 Mem 有条件行 %1 → %2（D191 ★A）").arg(mem.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftUnconditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList soft;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 无条件断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 无条件断点行（D192 · N-27 子集）"),
        QStringLiteral("novuslab-soft-uncond-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Soft 无条件断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : soft) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 Soft 无条件行 %1 → %2（D192 ★A）")
                           .arg(soft.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportHwUnconditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hw;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 无条件断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 无条件断点行（D193 · N-27 子集）"),
        QStringLiteral("novuslab-hw-uncond-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 HW 无条件断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hw) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 HW 无条件行 %1 → %2（D193 ★A）").arg(hw.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemUnconditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList mem;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 无条件断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 无条件断点行（D194 · N-27 子集）"),
        QStringLiteral("novuslab-mem-uncond-bps.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Mem 无条件断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : mem) out << row << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 Mem 无条件行 %1 → %2（D194 ★A）").arg(mem.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftUnconditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList soft;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 无条件断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(soft.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Soft 无条件行 %1（D195 ★A）").arg(soft.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwUnconditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hw;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 无条件断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(hw.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 HW 无条件行 %1（D196 ★A）").arg(hw.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemUnconditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList mem;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 无条件断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(mem.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Mem 无条件行 %1（D197 ★A）").arg(mem.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftConditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList soft;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 有条件断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(soft.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Soft 有条件行 %1（D198 ★A）").arg(soft.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwConditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hw;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 有条件断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(hw.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 HW 有条件行 %1（D199 ★A）").arg(hw.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemConditionalBreakpointsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList mem;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 有条件断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(mem.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Mem 有条件行 %1（D200 ★A）").arg(mem.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList exprs;
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      exprs.append(expr);
    }
    if (exprs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点条件可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 断点条件（D201 · N-27 子集）"),
        QStringLiteral("novuslab-soft-conditions.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Soft 断点条件文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& e : exprs) out << e << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 Soft 条件 %1 条 → %2（D201 ★A）")
                           .arg(exprs.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportHwBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList exprs;
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      exprs.append(expr);
    }
    if (exprs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点条件可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 断点条件（D202 · N-27 子集）"),
        QStringLiteral("novuslab-hw-conditions.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 HW 断点条件文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& e : exprs) out << e << '\n';
    bottom_->appendLog(
        QStringLiteral("断点：已导出 HW 条件 %1 条 → %2（D202 ★A）").arg(exprs.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList exprs;
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      exprs.append(expr);
    }
    if (exprs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点条件可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 断点条件（D203 · N-27 子集）"),
        QStringLiteral("novuslab-mem-conditions.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Mem 断点条件文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& e : exprs) out << e << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 Mem 条件 %1 条 → %2（D203 ★A）")
                           .arg(exprs.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList exprs;
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      exprs.append(expr);
    }
    if (exprs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点条件可复制"));
      return;
    }
    QApplication::clipboard()->setText(exprs.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Soft 条件 %1 条（D204 ★A）").arg(exprs.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList exprs;
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      exprs.append(expr);
    }
    if (exprs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点条件可复制"));
      return;
    }
    QApplication::clipboard()->setText(exprs.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 HW 条件 %1 条（D205 ★A）").arg(exprs.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemBreakpointConditionsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList exprs;
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      exprs.append(expr);
    }
    if (exprs.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点条件可复制"));
      return;
    }
    QApplication::clipboard()->setText(exprs.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Mem 条件 %1 条（D206 ★A）").arg(exprs.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::softConditionalBreakpointStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    int withCond = 0;
    int without = 0;
    int softN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      ++softN;
      if (row.contains(QStringLiteral("  ·  ")))
        ++withCond;
      else
        ++without;
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 条件统计 有=%1 无=%2 合计=%3（D207 ★A）")
                           .arg(withCond)
                           .arg(without)
                           .arg(softN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::hwConditionalBreakpointStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    int withCond = 0;
    int without = 0;
    int hwN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      ++hwN;
      if (row.contains(QStringLiteral("  ·  ")))
        ++withCond;
      else
        ++without;
    }
    bottom_->appendLog(QStringLiteral("断点：HW 条件统计 有=%1 无=%2 合计=%3（D208 ★A）")
                           .arg(withCond)
                           .arg(without)
                           .arg(hwN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::memConditionalBreakpointStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    int withCond = 0;
    int without = 0;
    int memN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      ++memN;
      if (row.contains(QStringLiteral("  ·  ")))
        ++withCond;
      else
        ++without;
    }
    bottom_->appendLog(QStringLiteral("断点：Mem 条件统计 有=%1 无=%2 合计=%3（D209 ★A）")
                           .arg(withCond)
                           .arg(without)
                           .arg(memN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList pairs;
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              const int at = row.indexOf(sep);
              if (at < 0) continue;
              const QString expr = row.mid(at + sep.size()).trimmed();
              if (expr.isEmpty()) continue;
              const auto m = re.match(row.left(at));
              if (!m.hasMatch()) continue;
              pairs.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
            }
            if (pairs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Soft 条件带址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 Soft 条件带址（D210 · N-27 子集）"),
                QStringLiteral("novuslab-soft-cond-addr-pairs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 Soft 条件带址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& p : pairs) out << p << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 Soft 条件带址 %1 行 → %2（D210 ★A）")
                                   .arg(pairs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::exportHwBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList pairs;
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              const int at = row.indexOf(sep);
              if (at < 0) continue;
              const QString expr = row.mid(at + sep.size()).trimmed();
              if (expr.isEmpty()) continue;
              const auto m = re.match(row.left(at));
              if (!m.hasMatch()) continue;
              pairs.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
            }
            if (pairs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 HW 条件带址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 HW 条件带址（D211 · N-27 子集）"),
                QStringLiteral("novuslab-hw-cond-addr-pairs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 HW 条件带址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& p : pairs) out << p << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 HW 条件带址 %1 行 → %2（D211 ★A）")
                                   .arg(pairs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::exportMemBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList pairs;
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              const int at = row.indexOf(sep);
              if (at < 0) continue;
              const QString expr = row.mid(at + sep.size()).trimmed();
              if (expr.isEmpty()) continue;
              const auto m = re.match(row.left(at));
              if (!m.hasMatch()) continue;
              pairs.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
            }
            if (pairs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Mem 条件带址可导出"));
              return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 Mem 条件带址（D212 · N-27 子集）"),
                QStringLiteral("novuslab-mem-cond-addr-pairs.txt"), QStringLiteral("Text (*.txt)"));
            if (path.isEmpty()) return;
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
              bottom_->setProblem(QStringLiteral("无法写入 Mem 条件带址文件"));
              return;
            }
            QTextStream out(&f);
            for (const QString& p : pairs) out << p << '\n';
            bottom_->appendLog(QStringLiteral("断点：已导出 Mem 条件带址 %1 行 → %2（D212 ★A）")
                                   .arg(pairs.size())
                                   .arg(path));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::copySoftBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList pairs;
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              const int at = row.indexOf(sep);
              if (at < 0) continue;
              const QString expr = row.mid(at + sep.size()).trimmed();
              if (expr.isEmpty()) continue;
              const auto m = re.match(row.left(at));
              if (!m.hasMatch()) continue;
              pairs.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
            }
            if (pairs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Soft 条件带址可复制"));
              return;
            }
            QApplication::clipboard()->setText(pairs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 Soft 条件带址 %1 行（D213 ★A）").arg(pairs.size()));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::copyHwBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList pairs;
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              const int at = row.indexOf(sep);
              if (at < 0) continue;
              const QString expr = row.mid(at + sep.size()).trimmed();
              if (expr.isEmpty()) continue;
              const auto m = re.match(row.left(at));
              if (!m.hasMatch()) continue;
              pairs.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
            }
            if (pairs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 HW 条件带址可复制"));
              return;
            }
            QApplication::clipboard()->setText(pairs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 HW 条件带址 %1 行（D214 ★A）").arg(pairs.size()));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::copyMemBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            QStringList pairs;
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              const int at = row.indexOf(sep);
              if (at < 0) continue;
              const QString expr = row.mid(at + sep.size()).trimmed();
              if (expr.isEmpty()) continue;
              const auto m = re.match(row.left(at));
              if (!m.hasMatch()) continue;
              pairs.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
            }
            if (pairs.isEmpty()) {
              bottom_->setProblem(QStringLiteral("无 Mem 条件带址可复制"));
              return;
            }
            QApplication::clipboard()->setText(pairs.join(QLatin1Char('\n')));
            bottom_->appendLog(
                QStringLiteral("断点：已复制 Mem 条件带址 %1 行（D215 ★A）").arg(pairs.size()));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::pasteSoftBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法粘贴 Soft 条件带址"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            QSet<quint64> softAddrs;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              softAddrs.insert(m.captured(1).toULongLong(nullptr, 16));
            }
            int applied = 0;
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              if (tab < 0) continue;
              const auto m = reAddr.match(line.left(tab).trimmed());
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              const QString expr = line.mid(tab + 1).trimmed();
              if (expr.isEmpty()) continue;
              if (!softAddrs.contains(addr)) continue;
              debugBackend_->setUserBreakpointCondition(addr, expr);
              ++applied;
            }
            if (applied == 0) {
              bottom_->setProblem(QStringLiteral("无匹配的 Soft 条件带址可粘贴"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已粘贴 Soft 条件带址 %1 行（D216 ★A）").arg(applied));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::pasteHwBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法粘贴 HW 条件带址"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            QSet<quint64> hwAddrs;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              hwAddrs.insert(m.captured(1).toULongLong(nullptr, 16));
            }
            int applied = 0;
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              if (tab < 0) continue;
              const auto m = reAddr.match(line.left(tab).trimmed());
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              const QString expr = line.mid(tab + 1).trimmed();
              if (expr.isEmpty()) continue;
              if (!hwAddrs.contains(addr)) continue;
              debugBackend_->setUserBreakpointCondition(addr, expr);
              ++applied;
            }
            if (applied == 0) {
              bottom_->setProblem(QStringLiteral("无匹配的 HW 条件带址可粘贴"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已粘贴 HW 条件带址 %1 行（D217 ★A）").arg(applied));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::pasteMemBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法粘贴 Mem 条件带址"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            QSet<quint64> memAddrs;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              memAddrs.insert(m.captured(1).toULongLong(nullptr, 16));
            }
            int applied = 0;
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              if (tab < 0) continue;
              const auto m = reAddr.match(line.left(tab).trimmed());
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              const QString expr = line.mid(tab + 1).trimmed();
              if (expr.isEmpty()) continue;
              if (!memAddrs.contains(addr)) continue;
              debugBackend_->setUserBreakpointCondition(addr, expr);
              ++applied;
            }
            if (applied == 0) {
              bottom_->setProblem(QStringLiteral("无匹配的 Mem 条件带址可粘贴"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已粘贴 Mem 条件带址 %1 行（D218 ★A）").arg(applied));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::pasteCreateSoftBreakpointConditionAddressPairsRequested, this,
          [this]() {
            if (!isDebugging()) {
              bottom_->setProblem(QStringLiteral("请先进入调试"));
              return;
            }
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法粘贴并建 Soft 条件带址"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            QSet<quint64> softAddrs;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              softAddrs.insert(m.captured(1).toULongLong(nullptr, 16));
            }
            int applied = 0;
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              if (tab < 0) continue;
              const auto m = reAddr.match(line.left(tab).trimmed());
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              const QString expr = line.mid(tab + 1).trimmed();
              if (expr.isEmpty() || addr == 0) continue;
              if (!softAddrs.contains(addr)) {
                debugBackend_->setUserBreakpoint(addr);
                softAddrs.insert(addr);
              }
              debugBackend_->setUserBreakpointCondition(addr, expr);
              ++applied;
            }
            if (applied == 0) {
              bottom_->setProblem(QStringLiteral("无合法 Soft 条件带址可粘贴并建"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已粘贴并建 Soft 条件带址 %1 行（D219 ★A）").arg(applied));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::pasteCreateHwBreakpointConditionAddressPairsRequested, this,
          [this]() {
            if (!isDebugging()) {
              bottom_->setProblem(QStringLiteral("请先进入调试"));
              return;
            }
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法粘贴并建 HW 条件带址"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            QSet<quint64> hwAddrs;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              hwAddrs.insert(m.captured(1).toULongLong(nullptr, 16));
            }
            int applied = 0;
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              if (tab < 0) continue;
              const auto m = reAddr.match(line.left(tab).trimmed());
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              const QString expr = line.mid(tab + 1).trimmed();
              if (expr.isEmpty() || addr == 0) continue;
              if (!hwAddrs.contains(addr)) {
                debugBackend_->setUserHardwareBreakpoint(addr);
                hwAddrs.insert(addr);
              }
              debugBackend_->setUserBreakpointCondition(addr, expr);
              ++applied;
            }
            if (applied == 0) {
              bottom_->setProblem(QStringLiteral("无合法 HW 条件带址可粘贴并建"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已粘贴并建 HW 条件带址 %1 行（D220 ★A）").arg(applied));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::pasteCreateMemBreakpointConditionAddressPairsRequested, this,
          [this]() {
            if (!isDebugging()) {
              bottom_->setProblem(QStringLiteral("请先进入调试"));
              return;
            }
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法粘贴并建 Mem 条件带址"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            QSet<quint64> memAddrs;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              memAddrs.insert(m.captured(1).toULongLong(nullptr, 16));
            }
            int applied = 0;
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              if (tab < 0) continue;
              const auto m = reAddr.match(line.left(tab).trimmed());
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              const QString expr = line.mid(tab + 1).trimmed();
              if (expr.isEmpty() || addr == 0) continue;
              if (!memAddrs.contains(addr)) {
                debugBackend_->setUserMemoryBreakpoint(addr, 0x1000, DebugBackendClient::MemKind::Write);
                memAddrs.insert(addr);
              }
              debugBackend_->setUserBreakpointCondition(addr, expr);
              ++applied;
            }
            if (applied == 0) {
              bottom_->setProblem(QStringLiteral("无合法 Mem 条件带址可粘贴并建"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已粘贴并建 Mem 条件带址 %1 行（D221 ★A）").arg(applied));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::clearSoftBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法清除 Soft 条件带址"));
              return;
            }
            QSet<quint64> want;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              const QString left = (tab >= 0) ? line.left(tab).trimmed() : line;
              const auto m = reAddr.match(left);
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              if (addr != 0) want.insert(addr);
            }
            if (want.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板无有效址可清除 Soft 条件"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            const QString sep = QStringLiteral("  ·  ");
            int cleared = 0;
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              if (!row.contains(sep)) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              if (!want.contains(addr)) continue;
              debugBackend_->setUserBreakpointCondition(addr, QString());
              ++cleared;
            }
            if (cleared == 0) {
              bottom_->setProblem(QStringLiteral("无匹配的 Soft 条件带址可清除"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已清 Soft 条件带址 %1 条（D222 ★A）").arg(cleared));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::clearHwBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法清除 HW 条件带址"));
              return;
            }
            QSet<quint64> want;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              const QString left = (tab >= 0) ? line.left(tab).trimmed() : line;
              const auto m = reAddr.match(left);
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              if (addr != 0) want.insert(addr);
            }
            if (want.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板无有效址可清除 HW 条件"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            const QString sep = QStringLiteral("  ·  ");
            int cleared = 0;
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              if (!row.contains(sep)) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              if (!want.contains(addr)) continue;
              debugBackend_->setUserBreakpointCondition(addr, QString());
              ++cleared;
            }
            if (cleared == 0) {
              bottom_->setProblem(QStringLiteral("无匹配的 HW 条件带址可清除"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已清 HW 条件带址 %1 条（D223 ★A）").arg(cleared));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::clearMemBreakpointConditionAddressPairsRequested, this,
          [this]() {
            const QString clip = QApplication::clipboard()->text().trimmed();
            if (clip.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板为空，无法清除 Mem 条件带址"));
              return;
            }
            QSet<quint64> want;
            const QRegularExpression reAddr(QStringLiteral("0x([0-9a-fA-F]+)"));
            const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                                Qt::SkipEmptyParts);
            for (QString line : lines) {
              line = line.trimmed();
              const int tab = line.indexOf(QLatin1Char('\t'));
              const QString left = (tab >= 0) ? line.left(tab).trimmed() : line;
              const auto m = reAddr.match(left);
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              if (addr != 0) want.insert(addr);
            }
            if (want.isEmpty()) {
              bottom_->setProblem(QStringLiteral("剪贴板无有效址可清除 Mem 条件"));
              return;
            }
            const QStringList all = debugBackend_->userBreakpointRows();
            const QString sep = QStringLiteral("  ·  ");
            int cleared = 0;
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              if (!row.contains(sep)) continue;
              const auto m = reAddr.match(row);
              if (!m.hasMatch()) continue;
              const quint64 addr = m.captured(1).toULongLong(nullptr, 16);
              if (!want.contains(addr)) continue;
              debugBackend_->setUserBreakpointCondition(addr, QString());
              ++cleared;
            }
            if (cleared == 0) {
              bottom_->setProblem(QStringLiteral("无匹配的 Mem 条件带址可清除"));
              return;
            }
            bottom_->appendLog(
                QStringLiteral("断点：已清 Mem 条件带址 %1 条（D224 ★A）").arg(cleared));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::softBreakpointConditionAddressStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QString sep = QStringLiteral("  ·  ");
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    int withAddr = 0;
    int condNoAddr = 0;
    int softN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      ++softN;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      if (re.match(row.left(at)).hasMatch())
        ++withAddr;
      else
        ++condNoAddr;
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 条件带址统计 带址有条件=%1 无址有条件=%2 合计=%3（D225 ★A）")
                           .arg(withAddr)
                           .arg(condNoAddr)
                           .arg(softN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::hwBreakpointConditionAddressStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QString sep = QStringLiteral("  ·  ");
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    int withAddr = 0;
    int condNoAddr = 0;
    int hwN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      ++hwN;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      if (re.match(row.left(at)).hasMatch())
        ++withAddr;
      else
        ++condNoAddr;
    }
    bottom_->appendLog(QStringLiteral("断点：HW 条件带址统计 带址有条件=%1 无址有条件=%2 合计=%3（D226 ★A）")
                           .arg(withAddr)
                           .arg(condNoAddr)
                           .arg(hwN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::memBreakpointConditionAddressStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QString sep = QStringLiteral("  ·  ");
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    int withAddr = 0;
    int condNoAddr = 0;
    int memN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      ++memN;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      if (re.match(row.left(at)).hasMatch())
        ++withAddr;
      else
        ++condNoAddr;
    }
    bottom_->appendLog(QStringLiteral("断点：Mem 条件带址统计 带址有条件=%1 无址有条件=%2 合计=%3（D227 ★A）")
                           .arg(withAddr)
                           .arg(condNoAddr)
                           .arg(memN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::softUnconditionalBreakpointAddressStatsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            int uncondWithAddr = 0;
            int uncondNoAddr = 0;
            int softN = 0;
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Soft"))) continue;
              ++softN;
              if (row.contains(sep)) continue;
              if (re.match(row).hasMatch())
                ++uncondWithAddr;
              else
                ++uncondNoAddr;
            }
            bottom_->appendLog(
                QStringLiteral("断点：Soft 无条件带址统计 无条件带址=%1 无条件无址=%2 合计=%3（D228 ★A）")
                    .arg(uncondWithAddr)
                    .arg(uncondNoAddr)
                    .arg(softN));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::hwUnconditionalBreakpointAddressStatsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            int uncondWithAddr = 0;
            int uncondNoAddr = 0;
            int hwN = 0;
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("HW"))) continue;
              ++hwN;
              if (row.contains(sep)) continue;
              if (re.match(row).hasMatch())
                ++uncondWithAddr;
              else
                ++uncondNoAddr;
            }
            bottom_->appendLog(
                QStringLiteral("断点：HW 无条件带址统计 无条件带址=%1 无条件无址=%2 合计=%3（D229 ★A）")
                    .arg(uncondWithAddr)
                    .arg(uncondNoAddr)
                    .arg(hwN));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::memUnconditionalBreakpointAddressStatsRequested, this,
          [this]() {
            const QStringList all = debugBackend_->userBreakpointRows();
            const QString sep = QStringLiteral("  ·  ");
            const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
            int uncondWithAddr = 0;
            int uncondNoAddr = 0;
            int memN = 0;
            for (const QString& row : all) {
              if (!row.startsWith(QStringLiteral("Mem"))) continue;
              ++memN;
              if (row.contains(sep)) continue;
              if (re.match(row).hasMatch())
                ++uncondWithAddr;
              else
                ++uncondNoAddr;
            }
            bottom_->appendLog(
                QStringLiteral("断点：Mem 无条件带址统计 无条件带址=%1 无条件无址=%2 合计=%3（D230 ★A）")
                    .arg(uncondWithAddr)
                    .arg(uncondNoAddr)
                    .arg(memN));
            bottom_->setProblem(QString());
          });
  connect(debugPage_, &DebugModePage::softBreakpointAddressStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    int withAddr = 0;
    int noAddr = 0;
    int softN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      ++softN;
      if (re.match(row).hasMatch())
        ++withAddr;
      else
        ++noAddr;
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 带址统计 有址=%1 无址=%2 合计=%3（D231 ★A）")
                           .arg(withAddr)
                           .arg(noAddr)
                           .arg(softN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::hwBreakpointAddressStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    int withAddr = 0;
    int noAddr = 0;
    int hwN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      ++hwN;
      if (re.match(row).hasMatch())
        ++withAddr;
      else
        ++noAddr;
    }
    bottom_->appendLog(QStringLiteral("断点：HW 带址统计 有址=%1 无址=%2 合计=%3（D232 ★A）")
                           .arg(withAddr)
                           .arg(noAddr)
                           .arg(hwN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::memBreakpointAddressStatsRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    int withAddr = 0;
    int noAddr = 0;
    int memN = 0;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      ++memN;
      if (re.match(row).hasMatch())
        ++withAddr;
      else
        ++noAddr;
    }
    bottom_->appendLog(QStringLiteral("断点：Mem 带址统计 有址=%1 无址=%2 合计=%3（D233 ★A）")
                           .arg(withAddr)
                           .arg(noAddr)
                           .arg(memN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftBreakpointRowsWithAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList soft;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!re.match(row).hasMatch()) continue;
      soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 有址断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(soft.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Soft 有址行 %1（D234 ★A）").arg(soft.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwBreakpointRowsWithAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList hw;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!re.match(row).hasMatch()) continue;
      hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 有址断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(hw.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 HW 有址行 %1（D235 ★A）").arg(hw.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemBreakpointRowsWithAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList mem;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!re.match(row).hasMatch()) continue;
      mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 有址断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(mem.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Mem 有址行 %1（D236 ★A）").arg(mem.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftBreakpointRowsWithoutAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList soft;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (re.match(row).hasMatch()) continue;
      soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 无址断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(soft.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Soft 无址行 %1（D237 ★A）").arg(soft.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwBreakpointRowsWithoutAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList hw;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (re.match(row).hasMatch()) continue;
      hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 无址断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(hw.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 HW 无址行 %1（D238 ★A）").arg(hw.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemBreakpointRowsWithoutAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList mem;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (re.match(row).hasMatch()) continue;
      mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 无址断点行可复制"));
      return;
    }
    QApplication::clipboard()->setText(mem.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：已复制 Mem 无址行 %1（D239 ★A）").arg(mem.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftBreakpointRowsWithAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList soft;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!re.match(row).hasMatch()) continue;
      soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 有址断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 有址断点行（D240 · N-27 子集）"),
        QStringLiteral("novuslab-soft-with-addr.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Soft 有址断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : soft) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 Soft 有址行 %1 → %2（D240 ★A）")
                           .arg(soft.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportHwBreakpointRowsWithAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList hw;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!re.match(row).hasMatch()) continue;
      hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 有址断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 有址断点行（D241 · N-27 子集）"),
        QStringLiteral("novuslab-hw-with-addr.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 HW 有址断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hw) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 HW 有址行 %1 → %2（D241 ★A）")
                           .arg(hw.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemBreakpointRowsWithAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList mem;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!re.match(row).hasMatch()) continue;
      mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 有址断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 有址断点行（D242 · N-27 子集）"),
        QStringLiteral("novuslab-mem-with-addr.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Mem 有址断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : mem) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 Mem 有址行 %1 → %2（D242 ★A）")
                           .arg(mem.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftBreakpointRowsWithoutAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList soft;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (re.match(row).hasMatch()) continue;
      soft.append(row);
    }
    if (soft.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 无址断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 无址断点行（D243 · N-27 子集）"),
        QStringLiteral("novuslab-soft-no-addr.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Soft 无址断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : soft) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 Soft 无址行 %1 → %2（D243 ★A）")
                           .arg(soft.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportHwBreakpointRowsWithoutAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList hw;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (re.match(row).hasMatch()) continue;
      hw.append(row);
    }
    if (hw.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 无址断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 无址断点行（D244 · N-27 子集）"),
        QStringLiteral("novuslab-hw-no-addr.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 HW 无址断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hw) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 HW 无址行 %1 → %2（D244 ★A）")
                           .arg(hw.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemBreakpointRowsWithoutAddressRequested, this, [this]() {
    const QStringList all = debugBackend_->userBreakpointRows();
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    QStringList mem;
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (re.match(row).hasMatch()) continue;
      mem.append(row);
    }
    if (mem.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 无址断点行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 无址断点行（D245 · N-27 子集）"),
        QStringLiteral("novuslab-mem-no-addr.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Mem 无址断点行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : mem) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：已导出 Mem 无址行 %1 → %2（D245 ★A）")
                           .arg(mem.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteSoftBreakpointsMultiRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    int n = 0;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (!ok || addr == 0) continue;
      debugBackend_->setUserBreakpoint(addr);
      ++n;
    }
    if (n == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    bottom_->appendLog(QStringLiteral("断点：粘贴 Soft 多址 %1 条（D246 ★A）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteHwBreakpointsMultiRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    int n = 0;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (!ok || addr == 0) continue;
      debugBackend_->setUserHardwareBreakpoint(addr);
      ++n;
    }
    if (n == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    bottom_->appendLog(QStringLiteral("断点：粘贴 HW 多址 %1 条（D247 ★A）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteMemBreakpointsMultiRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    int n = 0;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (!ok || addr == 0) continue;
      debugBackend_->setUserMemoryBreakpoint(addr, 0x1000, DebugBackendClient::MemKind::Write);
      ++n;
    }
    if (n == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    bottom_->appendLog(QStringLiteral("断点：粘贴 Mem 多址 %1 条（D248 ★A）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteHwWriteBreakpointsMultiRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    int n = 0;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (!ok || addr == 0) continue;
      debugBackend_->setUserHardwareWriteBreakpoint(addr, 1);
      ++n;
    }
    if (n == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    bottom_->appendLog(QStringLiteral("断点：粘贴 HW-W 多址 %1 条（D249 ★A）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteMemReadBreakpointsMultiRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    int n = 0;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (!ok || addr == 0) continue;
      debugBackend_->setUserMemoryBreakpoint(addr, 0x1000, DebugBackendClient::MemKind::Read);
      ++n;
    }
    if (n == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    bottom_->appendLog(QStringLiteral("断点：粘贴 Mem-R 多址 %1 条（D250 ★A）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::pasteMemExecuteBreakpointsMultiRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    int n = 0;
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (!ok || addr == 0) continue;
      debugBackend_->setUserMemoryBreakpoint(addr, 0x1000, DebugBackendClient::MemKind::Execute);
      ++n;
    }
    if (n == 0) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    bottom_->appendLog(QStringLiteral("断点：粘贴 Mem-X 多址 %1 条（D251 ★A）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearSoftBreakpointsMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(addr);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点命中剪贴板址"));
      return;
    }
    for (quint64 addr : hit) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：Soft 清除多址 %1 条（D252 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearHwBreakpointsMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(addr);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点命中剪贴板址"));
      return;
    }
    for (quint64 addr : hit) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：HW 清除多址 %1 条（D253 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearMemBreakpointsMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(addr);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点命中剪贴板址"));
      return;
    }
    for (quint64 addr : hit) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：Mem 清除多址 %1 条（D254 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearHwWriteBreakpointsMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(addr);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW-W 断点命中剪贴板址"));
      return;
    }
    for (quint64 addr : hit) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：HW-W 清除多址 %1 条（D255 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearMemReadBreakpointsMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(addr);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-R 断点命中剪贴板址"));
      return;
    }
    for (quint64 addr : hit) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：Mem-R 清除多址 %1 条（D256 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::clearMemExecuteBreakpointsMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QList<quint64> hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(addr);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-X 断点命中剪贴板址"));
      return;
    }
    for (quint64 addr : hit) debugBackend_->deleteUserBreakpoint(addr);
    bottom_->appendLog(QStringLiteral("断点：Mem-X 清除多址 %1 条（D257 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copySoftBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Soft 按址复制行 %1（D258 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW 按址复制行 %1（D259 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem 按址复制行 %1（D260 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportSoftBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 按址行（D261 · N-27 子集）"),
        QStringLiteral("novuslab-soft-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Soft 按址行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Soft 按址导出行 %1 → %2（D261 ★A）")
                           .arg(hit.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportHwBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 按址行（D262 · N-27 子集）"),
        QStringLiteral("novuslab-hw-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 HW 按址行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW 按址导出行 %1 → %2（D262 ★A）")
                           .arg(hit.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::exportMemBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 按址行（D263 · N-27 子集）"),
        QStringLiteral("novuslab-mem-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入 Mem 按址行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem 按址导出行 %1 → %2（D263 ★A）")
                           .arg(hit.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::countSoftBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    int n = 0;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) ++n;
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 按址统计 命中=%1（D264 ★A）").arg(n));
    if (n == 0) bottom_->setProblem(QStringLiteral("无 Soft 断点命中剪贴板址"));
    else bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyHwWriteBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW-W 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW-W 按址复制行 %1（D265 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemReadBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-R 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-R 按址复制行 %1（D266 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::copyMemExecuteBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-X 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-X 按址复制%1 %2（D267 ★A）")
                           .arg(QStringLiteral("行"))
                           .arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copySoftBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Soft 按址复制址 %1（D268 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW 按址复制址 %1（D269 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem 按址复制址 %1（D270 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportSoftBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 按址址（D271）"),
        QStringLiteral("novuslab-soft-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Soft 按址导出址 %1 → %2（D271 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 按址址（D272）"),
        QStringLiteral("novuslab-hw-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW 按址导出址 %1 → %2（D272 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 按址址（D273）"),
        QStringLiteral("novuslab-mem-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem 按址导出址 %1 → %2（D273 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwWriteBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW-W 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW-W 按址行（D274）"),
        QStringLiteral("novuslab-hww-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW-W 按址导出行 %1 → %2（D274 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemReadBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-R 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem-R 按址行（D275）"),
        QStringLiteral("novuslab-memr-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-R 按址导出行 %1 → %2（D275 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemExecuteBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-X 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem-X 按址行（D276）"),
        QStringLiteral("novuslab-memx-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-X 按址导出行 %1 → %2（D276 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwWriteBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    int n = 0;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) ++n;
    }
    bottom_->appendLog(QStringLiteral("断点：HW-W 按址统计 命中=%1（D277 ★A）").arg(n));
    if (n == 0) bottom_->setProblem(QStringLiteral("无 HW-W 断点命中剪贴板址"));
    else bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemReadBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    int n = 0;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) ++n;
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-R 按址统计 命中=%1（D278 ★A）").arg(n));
    if (n == 0) bottom_->setProblem(QStringLiteral("无 Mem-R 断点命中剪贴板址"));
    else bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemExecuteBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    int n = 0;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) ++n;
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-X 按址统计 命中=%1（D279 ★A）").arg(n));
    if (n == 0) bottom_->setProblem(QStringLiteral("无 Mem-X 断点命中剪贴板址"));
    else bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwWriteBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW-W 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW-W 按址复制址 %1（D280 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemReadBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-R 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-R 按址复制址 %1（D281 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemExecuteBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-X 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-X 按址复制址 %1（D282 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copySoftConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Soft 按址复制%1 %2（D283 ★A）")
                           .arg(QStringLiteral("有条件行"))
                           .arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW 按址复制%1 %2（D284 ★A）")
                           .arg(QStringLiteral("有条件行"))
                           .arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem 按址复制%1 %2（D285 ★A）")
                           .arg(QStringLiteral("有条件行"))
                           .arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportSoftConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 按址行（D286）"),
        QStringLiteral("novuslab-soft-cond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Soft 按址导出行 %1 → %2（D286 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 有条件 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 有条件（D287）"),
        QStringLiteral("novuslab-hw-cond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW 有条件 按址导出 %1 → %2（D287 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 有条件 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 有条件（D288）"),
        QStringLiteral("novuslab-mem-cond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem 有条件 按址导出 %1 → %2（D288 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwWriteConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW-W 有条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW-W 有条件 按址复制 %1（D289 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemReadConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-R 有条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-R 有条件 按址复制 %1（D290 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemExecuteConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-X 有条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-X 有条件 按址复制 %1（D291 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copySoftUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 无条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件 按址复制 %1（D292 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 无条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW 无条件 按址复制 %1（D293 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 无条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem 无条件 按址复制 %1（D294 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportSoftUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 无条件 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 无条件（D295）"),
        QStringLiteral("novuslab-soft-uncond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件 按址导出 %1 → %2（D295 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 无条件 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW 无条件（D296）"),
        QStringLiteral("novuslab-hw-uncond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW 无条件 按址导出 %1 → %2（D296 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 无条件 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem 无条件（D297）"),
        QStringLiteral("novuslab-mem-uncond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem 无条件 按址导出 %1 → %2（D297 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countSoftConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 有条件 按址命中 %1（D298 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：HW 有条件 按址命中 %1（D299 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：Mem 有条件 按址命中 %1（D300 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countSoftUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件 按址命中 %1（D301 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwWriteConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW-W 有条件 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 HW-W 有条件（D302）"),
        QStringLiteral("novuslab-hww-cond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW-W 有条件 按址导出 %1 → %2（D302 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemReadConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-R 有条件 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem-R 有条件（D303）"),
        QStringLiteral("novuslab-memr-cond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-R 有条件 按址导出 %1 → %2（D303 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemExecuteConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-X 有条件 断点命中剪贴板址"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Mem-X 有条件（D304）"),
        QStringLiteral("novuslab-memx-cond-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-X 有条件 按址导出 %1 → %2（D304 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwWriteUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW-W 无条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW-W 无条件 按址复制 %1（D305 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemReadUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-R 无条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-R 无条件 按址复制 %1（D306 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemExecuteUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem-X 无条件 断点命中剪贴板址"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-X 无条件 按址复制 %1（D307 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copySoftConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 有条件址 断点址命中剪贴板"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Soft 有条件址 按址复制 %1（D308 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 HW 有条件址 断点址命中剪贴板"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW 有条件址 按址复制 %1（D309 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Mem 有条件址 断点址命中剪贴板"));
      return;
    }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem 有条件址 按址复制 %1（D310 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportSoftConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    QSet<quint64> want;
    const QStringList toks =
        t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false;
      const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址"));
      return;
    }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无 Soft 有条件址 断点址命中剪贴板"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Soft 有条件址（D311）"),
        QStringLiteral("novuslab-soft-cond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Soft 有条件址 按址导出 %1 → %2（D311 ★A）")
                           .arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW 有条件址 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 HW 有条件址（D313）"), QStringLiteral("novuslab-hw-cond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW 有条件址 按址导出 %1 → %2（D313 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem 有条件址 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem 有条件址（D314）"), QStringLiteral("novuslab-mem-cond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem 有条件址 按址导出 %1 → %2（D314 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copySoftUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Soft 无条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件址 按址复制 %1（D315 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW 无条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW 无条件址 按址复制 %1（D316 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem 无条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem 无条件址 按址复制 %1（D317 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportSoftUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Soft 无条件址 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Soft 无条件址（D318）"), QStringLiteral("novuslab-soft-uncond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件址 按址导出 %1 → %2（D318 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW 无条件址 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 HW 无条件址（D319）"), QStringLiteral("novuslab-hw-uncond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW 无条件址 按址导出 %1 → %2（D319 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem 无条件址 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem 无条件址（D320）"), QStringLiteral("novuslab-mem-uncond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem 无条件址 按址导出 %1 → %2（D320 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countSoftUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件址 按址命中 %1（D321 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：HW 无条件址 按址命中 %1（D322 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem 无条件址 按址命中 %1（D323 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwWriteConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：HW-W 有条件 按址命中 %1（D324 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemReadConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-R 有条件 按址命中 %1（D325 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemExecuteConditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-X 有条件 按址命中 %1（D326 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwWriteUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：HW-W 无条件 按址命中 %1（D327 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemReadUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-R 无条件 按址命中 %1（D328 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemExecuteUnconditionalBreakpointsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(row);
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-X 无条件 按址命中 %1（D329 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countSoftConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 有条件址 按址命中 %1（D330 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：HW 有条件址 按址命中 %1（D331 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem 有条件址 按址命中 %1（D332 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwWriteConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW-W 有条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW-W 有条件址 按址复制 %1（D333 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemReadConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-R 有条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-R 有条件址 按址复制 %1（D334 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemExecuteConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-X 有条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-X 有条件址 按址复制 %1（D335 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportSoftConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Soft 有条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Soft 有条件行对（D336）"), QStringLiteral("novuslab-soft-cond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Soft 有条件行对 按址导出 %1 → %2（D336 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW 有条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 HW 有条件行对（D337）"), QStringLiteral("novuslab-hw-cond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW 有条件行对 按址导出 %1 → %2（D337 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem 有条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem 有条件行对（D338）"), QStringLiteral("novuslab-mem-cond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem 有条件行对 按址导出 %1 → %2（D338 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copySoftConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Soft 有条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Soft 有条件行对 按址复制 %1（D339 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW 有条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW 有条件行对 按址复制 %1（D340 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem 有条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem 有条件行对 按址复制 %1（D341 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwWriteConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW-W 有条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW-W 有条件行对 按址复制 %1（D342 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemReadConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-R 有条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-R 有条件行对 按址复制 %1（D343 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemExecuteConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-X 有条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-X 有条件行对 按址复制 %1（D344 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwWriteConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW-W 有条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 HW-W 有条件行对（D345）"), QStringLiteral("novuslab-hww-cond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW-W 有条件行对 按址导出 %1 → %2（D345 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemReadConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-R 有条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem-R 有条件行对（D346）"), QStringLiteral("novuslab-memr-cond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-R 有条件行对 按址导出 %1 → %2（D346 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemExecuteConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      const int at = row.indexOf(sep);
      if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed();
      if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at));
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-X 有条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem-X 有条件行对（D347）"), QStringLiteral("novuslab-memx-cond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-X 有条件行对 按址导出 %1 → %2（D347 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportSoftUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Soft 无条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Soft 无条件行对（D348）"), QStringLiteral("novuslab-soft-uncond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件行对 按址导出 %1 → %2（D348 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW 无条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 HW 无条件行对（D349）"), QStringLiteral("novuslab-hw-uncond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW 无条件行对 按址导出 %1 → %2（D349 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem 无条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem 无条件行对（D350）"), QStringLiteral("novuslab-mem-uncond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem 无条件行对 按址导出 %1 → %2（D350 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copySoftUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Soft 无条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件行对 按址复制 %1（D351 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW 无条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW 无条件行对 按址复制 %1（D352 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem 无条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem 无条件行对 按址复制 %1（D353 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwWriteConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：HW-W 有条件址 按址命中 %1（D354 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemReadConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-R 有条件址 按址命中 %1（D355 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemExecuteConditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (!row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-X 有条件址 按址命中 %1（D356 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwWriteUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW-W 无条件址 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 HW-W 无条件址（D360）"), QStringLiteral("novuslab-hww-uncond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW-W 无条件址 按址导出 %1 → %2（D360 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemReadUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-R 无条件址 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem-R 无条件址（D361）"), QStringLiteral("novuslab-memr-uncond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-R 无条件址 按址导出 %1 → %2（D361 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-X 无条件址 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem-X 无条件址（D362）"), QStringLiteral("novuslab-memx-uncond-addrs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-X 无条件址 按址导出 %1 → %2（D362 ★A）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwWriteUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW-W 无条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW-W 无条件址 按址复制 %1（D366 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemReadUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-R 无条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-R 无条件址 按址复制 %1（D367 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) {
      if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
      bool ok = false; const quint64 addr = tok.toULongLong(&ok, 16);
      if (ok && addr != 0) want.insert(addr);
    }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows();
    QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row);
      if (!m.hasMatch()) continue;
      bool ok = false; const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-X 无条件址 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-X 无条件址 按址复制 %1（D368 ★A）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countSoftConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      const int at = row.indexOf(sep); if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed(); if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at)); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 有条件行对 按址命中 %1（D372 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      const int at = row.indexOf(sep); if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed(); if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at)); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    bottom_->appendLog(QStringLiteral("断点：HW 有条件行对 按址命中 %1（D373 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      const int at = row.indexOf(sep); if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed(); if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at)); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem 有条件行对 按址命中 %1（D374 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countSoftUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Soft"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    bottom_->appendLog(QStringLiteral("断点：Soft 无条件行对 按址命中 %1（D375 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    bottom_->appendLog(QStringLiteral("断点：HW 无条件行对 按址命中 %1（D376 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem 无条件行对 按址命中 %1（D377 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyHwWriteUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW-W 无条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：HW-W 无条件行对 按址复制 %1（D378 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemReadUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-R 无条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-R 无条件行对 按址复制 %1（D379 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::copyMemExecuteUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-X 无条件行对 命中剪贴板址")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("断点：Mem-X 无条件行对 按址复制 %1（D380 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportHwWriteUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 HW-W 无条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 HW-W 无条件行对（D381）"), QStringLiteral("novuslab-hww-uncond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：HW-W 无条件行对 按址导出 %1 → %2（D381 ★A）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemReadUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-R 无条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem-R 无条件行对（D382）"), QStringLiteral("novuslab-memr-uncond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-R 无条件行对 按址导出 %1 → %2（D382 ★A）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::exportMemExecuteUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无 Mem-X 无条件行对 命中剪贴板址")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Mem-X 无条件行对（D383）"), QStringLiteral("novuslab-memx-uncond-pairs-by-multi.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& row : hit) out << row << '\n';
    bottom_->appendLog(QStringLiteral("断点：Mem-X 无条件行对 按址导出 %1 → %2（D383 ★A）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwWriteUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr,0,16));
    }
    bottom_->appendLog(QStringLiteral("断点：HW-W 无条件址 按址命中 %1（D387 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemReadUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr,0,16));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-R 无条件址 按址命中 %1（D388 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemExecuteUnconditionalBreakpointAddressesByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1").arg(addr,0,16));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-X 无条件址 按址命中 %1（D389 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countHwWriteConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      const int at = row.indexOf(sep); if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed(); if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at)); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    bottom_->appendLog(QStringLiteral("断点：HW-W 有条件行对 按址命中 %1（D393 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemReadConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      const int at = row.indexOf(sep); if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed(); if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at)); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-R 有条件行对 按址命中 %1（D394 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemExecuteConditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    const QString sep = QStringLiteral("  ·  ");
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      const int at = row.indexOf(sep); if (at < 0) continue;
      const QString expr = row.mid(at + sep.size()).trimmed(); if (expr.isEmpty()) continue;
      const auto m = re.match(row.left(at)); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t%2").arg(m.captured(1), expr));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-X 有条件行对 按址命中 %1（D395 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::countHwWriteUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("HW-W"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    bottom_->appendLog(QStringLiteral("断点：HW-W 无条件行对 按址命中 %1（D408 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemReadUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-R"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-R 无条件行对 按址命中 %1（D409 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(debugPage_, &DebugModePage::countMemExecuteUnconditionalBreakpointPairsByMultiRequested, this, [this]() {
    const QString t = QApplication::clipboard()->text().trimmed();
    if (t.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板为空")); return; }
    QSet<quint64> want;
    const QStringList toks = t.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")), Qt::SkipEmptyParts);
    for (QString tok : toks) { if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2); bool ok=false; const quint64 addr=tok.toULongLong(&ok,16); if (ok && addr!=0) want.insert(addr); }
    if (want.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板无有效 0x 址")); return; }
    const QStringList all = debugBackend_->userBreakpointRows(); QStringList hit;
    const QRegularExpression re(QStringLiteral("0x([0-9a-fA-F]+)"));
    for (const QString& row : all) {
      if (!row.startsWith(QStringLiteral("Mem-X"))) continue;
      if (row.contains(QStringLiteral("  ·  "))) continue;
      const auto m = re.match(row); if (!m.hasMatch()) continue;
      bool ok=false; const quint64 addr=m.captured(1).toULongLong(&ok,16);
      if (ok && want.contains(addr)) hit.append(QStringLiteral("0x%1\t-").arg(m.captured(1)));
    }
    bottom_->appendLog(QStringLiteral("断点：Mem-X 无条件行对 按址命中 %1（D410 ★A）").arg(hit.size())); bottom_->setProblem(QString());
  });











  
  connect(scanPage_, &ScanModePage::removeFrozenDescribedRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D402 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeUnfrozenUndescribedRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D403 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeFrozenGroupedRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D404 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeUnfrozenUngroupedRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D405 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removePointerDescribedRequested, this, [this]() { const int n = addressTable_->removeByPointerDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除有指针有备注 %1（D406 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeNonPointerUndescribedRequested, this, [this]() { const int n = addressTable_->removeByPointerDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除无指针无备注 %1（D407 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setFrozenDescriptionFdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("fdesc")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D408 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUnfrozenDescriptionUfdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("ufdesc")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D409 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setFrozenGroupFgrpRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fgrp")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D410 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUnfrozenGroupUfgrpRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufgrp")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D411 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearFrozenDescriptionsRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空冻行备注 %1（D412 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearUnfrozenGroupsRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空未冻分组 %1（D413 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removePointerGroupedRequested, this, [this]() { const int n = addressTable_->removeByPointerGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除有指针有组 %1（D414 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeNonPointerUngroupedRequested, this, [this]() { const int n = addressTable_->removeByPointerGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除无指针无组 %1（D415 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::exportFrozenDescribedRowsOnly2Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue; if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且有备注行（D416）"), QStringLiteral("novuslab-frozen-desc-rows2.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且有备注行 %1 → %2（D416 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUndescribedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue; if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制未冻无备注行 %1 行（D417 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportFrozenGroupedAddressesOnly2Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) { if (!r.frozen) continue; if (r.group.trimmed().isEmpty()) continue; if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16)); }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且有组址（D418）"), QStringLiteral("novuslab-frozen-group-addrs2.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且有组址 %1 → %2（D418 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUngroupedAddressesOnly2Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) { if (r.frozen) continue; if (!r.group.trimmed().isEmpty()) continue; if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16)); }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制未冻无组址 %1 行（D419 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::setNonPointerDescriptionNpdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointer(false, QStringLiteral("npdesc")); bottom_->appendLog(QStringLiteral("AddressTable：无指针统一备注 %1（D420 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setPointerGroupPg2Requested, this, [this]() { const int n = addressTable_->setGroupByPointer(true, QStringLiteral("pg2")); bottom_->appendLog(QStringLiteral("AddressTable：有指针统一分组 %1（D421 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::freezeAllGroupedDescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组有备注 %1（D422 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::unfreezeAllUngroupedUndescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组无备注 %1（D423 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setFrozenGroupedDescriptionFgdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozenGrouped(true, true, QStringLiteral("fgdesc")); bottom_->appendLog(QStringLiteral("AddressTable：冻且有组统一备注 %1（D432 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUnfrozenUngroupedDescriptionUfugdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozenGrouped(false, false, QStringLiteral("ufugdesc")); bottom_->appendLog(QStringLiteral("AddressTable：未冻无组统一备注 %1（D433 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setFrozenDescribedGroupFddgrpRequested, this, [this]() { const int n = addressTable_->setGroupByFrozenDescribed(true, true, QStringLiteral("fddgrp")); bottom_->appendLog(QStringLiteral("AddressTable：冻且有备注统一分组 %1（D434 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUnfrozenUndescribedGroupUfndgrpRequested, this, [this]() { const int n = addressTable_->setGroupByFrozenDescribed(false, false, QStringLiteral("ufndgrp")); bottom_->appendLog(QStringLiteral("AddressTable：未冻无备注统一分组 %1（D435 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearPointerDescriptionsOnly2Requested, this, [this]() { const int n = addressTable_->setDescriptionByPointer(true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空有指针备注 %1（D436 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearNonPointerDescriptionsOnly2Requested, this, [this]() { const int n = addressTable_->setDescriptionByPointer(false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空无指针备注 %1（D437 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearPointerGroupsOnly2Requested, this, [this]() { const int n = addressTable_->setGroupByPointer(true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空有指针分组 %1（D438 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearNonPointerGroupsOnly2Requested, this, [this]() { const int n = addressTable_->setGroupByPointer(false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空无指针分组 %1（D439 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setPointerGroupedDescriptionPgdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointerGrouped(true, true, QStringLiteral("pgdesc")); bottom_->appendLog(QStringLiteral("AddressTable：有指针有组统一备注 %1（D440 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setNonPointerUngroupedDescriptionNpugdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointerGrouped(false, false, QStringLiteral("npugdesc")); bottom_->appendLog(QStringLiteral("AddressTable：无指针无组统一备注 %1（D441 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setPointerDescribedGroupPddgrpRequested, this, [this]() { const int n = addressTable_->setGroupByPointerDescribed(true, true, QStringLiteral("pddgrp")); bottom_->appendLog(QStringLiteral("AddressTable：有指针有备注统一分组 %1（D442 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setNonPointerUndescribedGroupNpndgrpRequested, this, [this]() { const int n = addressTable_->setGroupByPointerDescribed(false, false, QStringLiteral("npndgrp")); bottom_->appendLog(QStringLiteral("AddressTable：无指针无备注统一分组 %1（D443 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::exportFrozenUngroupedRowsOnly2Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue; if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D444）"), QStringLiteral("novuslab-d444.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D444 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenDescribedRowsOnly2Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue; if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D445 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportFrozenUndescribedAddressesOnly2Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) { if (!r.frozen) continue; if (!r.description.trimmed().isEmpty()) continue; if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16)); }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且无备注址（D446）"), QStringLiteral("novuslab-frozen-nodesc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且无备注址 %1 → %2（D446 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenGroupedAddressesOnly3Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) { if (r.frozen) continue; if (r.group.trimmed().isEmpty()) continue; if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16)); }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制未冻有组址 %1 行（D447 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::freezeAllPointerDescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针有备注 %1（D448 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::unfreezeAllNonPointerUndescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针无备注 %1（D449 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeFrozenUndescribedRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且无备注 %1（D450 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeUnfrozenDescribedRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻有备注 %1（D451 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeFrozenUngroupedRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且无组 %1（D452 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeUnfrozenGroupedRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻有组 %1（D453 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::exportFrozenPointerRowsOnly2Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue; if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D454）"), QStringLiteral("novuslab-d454.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D454 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenNonPointerRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue; if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D455 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  // D462–D491 ★B connects
  connect(scanPage_, &ScanModePage::setFrozenUngroupedDescriptionFugdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozenGrouped(true, false, QStringLiteral("fugdesc")); bottom_->appendLog(QStringLiteral("AddressTable：冻且无组统一备注 %1（D462 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUnfrozenGroupedDescriptionUfgdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozenGrouped(false, true, QStringLiteral("ufgdesc")); bottom_->appendLog(QStringLiteral("AddressTable：未冻有组统一备注 %1（D463 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setFrozenUndescribedGroupFndgrpRequested, this, [this]() { const int n = addressTable_->setGroupByFrozenDescribed(true, false, QStringLiteral("fndgrp")); bottom_->appendLog(QStringLiteral("AddressTable：冻且无备注统一分组 %1（D464 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUnfrozenDescribedGroupUfddgrpRequested, this, [this]() { const int n = addressTable_->setGroupByFrozenDescribed(false, true, QStringLiteral("ufddgrp")); bottom_->appendLog(QStringLiteral("AddressTable：未冻有备注统一分组 %1（D465 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setPointerUngroupedDescriptionPugdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointerGrouped(true, false, QStringLiteral("pugdesc")); bottom_->appendLog(QStringLiteral("AddressTable：有指针无组统一备注 %1（D466 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setNonPointerGroupedDescriptionNpgdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointerGrouped(false, true, QStringLiteral("npgdesc")); bottom_->appendLog(QStringLiteral("AddressTable：无指针有组统一备注 %1（D467 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setPointerUndescribedGroupPndgrpRequested, this, [this]() { const int n = addressTable_->setGroupByPointerDescribed(true, false, QStringLiteral("pndgrp")); bottom_->appendLog(QStringLiteral("AddressTable：有指针无备注统一分组 %1（D468 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setNonPointerDescribedGroupNpddgrpRequested, this, [this]() { const int n = addressTable_->setGroupByPointerDescribed(false, true, QStringLiteral("npddgrp")); bottom_->appendLog(QStringLiteral("AddressTable：无指针有备注统一分组 %1（D469 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearFrozenGroupedDescriptionsRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozenGrouped(true, true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空冻且有组备注 %1（D470 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearUnfrozenUngroupedDescriptionsRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozenGrouped(false, false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空未冻无组备注 %1（D471 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearFrozenDescribedGroupsRequested, this, [this]() { const int n = addressTable_->setGroupByFrozenDescribed(true, true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空冻且有备注分组 %1（D472 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearUnfrozenUndescribedGroupsRequested, this, [this]() { const int n = addressTable_->setGroupByFrozenDescribed(false, false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空未冻无备注分组 %1（D473 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearPointerGroupedDescriptionsRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointerGrouped(true, true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空有指针有组备注 %1（D474 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearNonPointerUngroupedDescriptionsRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointerGrouped(false, false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空无指针无组备注 %1（D475 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearPointerDescribedGroupsRequested, this, [this]() { const int n = addressTable_->setGroupByPointerDescribed(true, true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空有指针有备注分组 %1（D476 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearNonPointerUndescribedGroupsRequested, this, [this]() { const int n = addressTable_->setGroupByPointerDescribed(false, false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空无指针无备注分组 %1（D477 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removePointerUndescribedRequested, this, [this]() { const int n = addressTable_->removeByPointerDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：删除有指针无备注 %1（D478 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeNonPointerDescribedRequested, this, [this]() { const int n = addressTable_->removeByPointerDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：删除无指针有备注 %1（D479 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removePointerUngroupedRequested, this, [this]() { const int n = addressTable_->removeByPointerGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：删除有指针无组 %1（D480 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeNonPointerGroupedRequested, this, [this]() { const int n = addressTable_->removeByPointerGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：删除无指针有组 %1（D481 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::exportFrozenGroupedRowsOnly2Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D482）"), QStringLiteral("novuslab-d482.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D482 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUngroupedRowsOnly2Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D483 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportFrozenDescribedAddressesOnly2Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D484）"), QStringLiteral("novuslab-d484-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D484 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenPointerRowsOnly2Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D485 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::freezeAllUngroupedUndescribedOnly2Requested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组无备注 %1（D486 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::unfreezeAllGroupedDescribedOnly2Requested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组有备注 %1（D487 ★B）").arg(n)); bottom_->setProblem(QString()); });

  // D492–D541 ★B connects
  connect(scanPage_, &ScanModePage::freezeAllGroupedUndescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组无备注 %1（D492 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::unfreezeAllUngroupedDescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组有备注 %1（D493 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::freezeAllPointerUngroupedRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针无组 %1（D494 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::unfreezeAllNonPointerGroupedRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针有组 %1（D495 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::freezeAllPointerUndescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针无备注 %1（D496 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::unfreezeAllNonPointerDescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针有备注 %1（D497 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeFrozenPointerOnly2Requested, this, [this]() { const int n = addressTable_->removeByFrozenPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有指针 %1（D498 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeUnfrozenNonPointerOnly2Requested, this, [this]() { const int n = addressTable_->removeByFrozenPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无指针 %1（D499 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeFrozenNonPointerRequested, this, [this]() { const int n = addressTable_->removeByFrozenPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且无指针 %1（D500 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeUnfrozenPointerRequested, this, [this]() { const int n = addressTable_->removeByFrozenPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻有指针 %1（D501 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setGroupedDescriptionGdesc2Requested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("gdesc")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D502 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUngroupedDescriptionUgdesc2Requested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ugdesc")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D503 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setDescribedGroupDdgrpRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("ddgrp")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D504 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUndescribedGroupNdgrp2Requested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("ndgrp")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D505 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setFrozenDescriptionFdesc2Requested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("fdesc2")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D506 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUnfrozenDescriptionUfdesc2Requested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("ufdesc2")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D507 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setFrozenGroupFgrp2Requested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fgrp2")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D508 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::setUnfrozenGroupUfgrp2Requested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufgrp2")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D509 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearGroupedDescriptionsRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空有组备注 %1（D510 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearUngroupedDescriptionsRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空无组备注 %1（D511 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearDescribedGroupsRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空有备注分组 %1（D512 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::clearUndescribedGroupsRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QString()); bottom_->appendLog(QStringLiteral("AddressTable：清空无备注分组 %1（D513 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeGroupedDescribedOnly2Requested, this, [this]() { const int n = addressTable_->removeByGroupedDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除有组有备注 %1（D514 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeUngroupedUndescribedOnly2Requested, this, [this]() { const int n = addressTable_->removeByGroupedDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除无组无备注 %1（D515 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeGroupedUndescribedRequested, this, [this]() { const int n = addressTable_->removeByGroupedDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：删除有组无备注 %1（D516 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::removeUngroupedDescribedRequested, this, [this]() { const int n = addressTable_->removeByGroupedDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：删除无组有备注 %1（D517 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::exportFrozenGroupedAddressesOnly3Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.group.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D518）"), QStringLiteral("novuslab-d518-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有组址 %1 → %2（D518 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUngroupedAddressesOnly3Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无组址 %1（D519 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportFrozenDescribedRowsOnly3Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D520）"), QStringLiteral("novuslab-d520.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D520 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUndescribedRowsOnly3Requested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D521 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportPointerGroupedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D522）"), QStringLiteral("novuslab-d522.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D522 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyNonPointerUngroupedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D523 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportPointerDescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.description.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D524）"), QStringLiteral("novuslab-d524-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有备注址 %1 → %2（D524 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyNonPointerUndescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无备注址 %1（D525 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });


  // D542–D621 ★B connects
  connect(scanPage_, &ScanModePage::nlD542BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D542 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD543BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D543 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD544BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D544 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD545BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D545 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD546BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D546 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD547BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D547 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD548BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D548 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD549BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D549 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD550BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D550 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD551BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D551 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD552BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D552 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD553BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D553 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD554BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D554 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD555BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D555 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD556BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D556 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD557BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D557 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD558BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D558 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD559BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D559 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD560BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D560 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD561BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D561 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD562BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("allnote")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D562 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD563BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("allgrp")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D563 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD564BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D564 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD565BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D565 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD566BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D566 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD567BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组有备注 %1（D567 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD568BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组有备注 %1（D568 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD569BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组无备注 %1（D569 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD570BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组无备注 %1（D570 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD571BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针有备注 %1（D571 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD572BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针有备注 %1（D572 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD573BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针无备注 %1（D573 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD574BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针无备注 %1（D574 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD575BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针有组 %1（D575 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD576BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针有组 %1（D576 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD577BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针无组 %1（D577 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD578BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针无组 %1（D578 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD579BRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointer(true, QStringLiteral("pnote")); bottom_->appendLog(QStringLiteral("AddressTable：有指针统一备注 %1（D579 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD580BRequested, this, [this]() { const int n = addressTable_->setDescriptionByPointer(false, QStringLiteral("npnote")); bottom_->appendLog(QStringLiteral("AddressTable：无指针统一备注 %1（D580 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD581BRequested, this, [this]() { const int n = addressTable_->setGroupByPointer(true, QStringLiteral("pgrp")); bottom_->appendLog(QStringLiteral("AddressTable：有指针统一分组 %1（D581 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD582BRequested, this, [this]() { const int n = addressTable_->setGroupByPointer(false, QStringLiteral("npgrp")); bottom_->appendLog(QStringLiteral("AddressTable：无指针统一分组 %1（D582 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD583BRequested, this, [this]() { const int n = addressTable_->clearDescriptionsByPointer(true); bottom_->appendLog(QStringLiteral("AddressTable：清空有指针备注 %1（D583 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD584BRequested, this, [this]() { const int n = addressTable_->clearDescriptionsByPointer(false); bottom_->appendLog(QStringLiteral("AddressTable：清空无指针备注 %1（D584 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD585BRequested, this, [this]() { const int n = addressTable_->clearGroupsByPointer(true); bottom_->appendLog(QStringLiteral("AddressTable：清空有指针分组 %1（D585 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD586BRequested, this, [this]() { const int n = addressTable_->clearGroupsByPointer(false); bottom_->appendLog(QStringLiteral("AddressTable：清空无指针分组 %1（D586 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD587BRequested, this, [this]() { const int n = addressTable_->removeByFrozenPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有指针 %1（D587 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD588BRequested, this, [this]() { const int n = addressTable_->removeByFrozenPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无指针 %1（D588 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD589BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D589）"), QStringLiteral("novuslab-d589.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D589 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD590BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D590 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD591BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D591）"), QStringLiteral("novuslab-d591.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D591 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD592BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D592 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD593BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D593）"), QStringLiteral("novuslab-d593.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D593 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD594BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D594 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD595BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D595）"), QStringLiteral("novuslab-d595.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D595 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD596BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D596 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD597BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D597）"), QStringLiteral("novuslab-d597.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D597 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD598BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D598 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD599BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D599）"), QStringLiteral("novuslab-d599-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D599 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD600BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D600 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD601BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D601）"), QStringLiteral("novuslab-d601-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D601 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD602BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D602 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });

  // D622–D701 ★B connects
  connect(scanPage_, &ScanModePage::nlD622BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D622 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD623BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D623 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD624BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D624 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD625BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D625 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD626BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D626 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD627BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D627 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD628BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D628 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD629BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D629 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD630BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D630 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD631BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D631 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD632BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D632 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD633BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D633 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD634BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D634 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD635BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D635 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD636BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D636 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD637BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D637 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD638BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D638 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD639BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D639 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD640BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D640 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD641BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D641 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD642BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("note5")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D642 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD643BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("grp5")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D643 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD644BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D644 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD645BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D645 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD646BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D646 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD647BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D647 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD648BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D648 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD649BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D649 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD650BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D650 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD651BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无组 %1（D651 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD652BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无组 %1（D652 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD653BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有组 %1（D653 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD654BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有组 %1（D654 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD655BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无备注 %1（D655 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD656BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无备注 %1（D656 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD657BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有备注 %1（D657 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD658BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有备注 %1（D658 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD659BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("f5")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D659 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD660BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("uf5")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D660 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD661BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fg5")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D661 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD662BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufg5")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D662 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD663BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("g5")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D663 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD664BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ug5")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D664 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD665BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("d5")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D665 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD666BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("nd5")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D666 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD667BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D667 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD668BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D668 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD669BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D669 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD670BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D670 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD671BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D671）"), QStringLiteral("novuslab-d671.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D671 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD672BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D672 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD673BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D673）"), QStringLiteral("novuslab-d673.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D673 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD674BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D674 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD675BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D675）"), QStringLiteral("novuslab-d675.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D675 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD676BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D676 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD677BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D677）"), QStringLiteral("novuslab-d677.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D677 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD678BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D678 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD679BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D679）"), QStringLiteral("novuslab-d679.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D679 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD680BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D680 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD681BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D681）"), QStringLiteral("novuslab-d681-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D681 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD682BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D682 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD683BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D683）"), QStringLiteral("novuslab-d683-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D683 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD684BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D684 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD685BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D685）"), QStringLiteral("novuslab-d685.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D685 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD686BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D686 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  // D702–D781 ★B connects
  connect(scanPage_, &ScanModePage::nlD702BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D702 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD703BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D703 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD704BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D704 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD705BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D705 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD706BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D706 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD707BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D707 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD708BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D708 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD709BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D709 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD710BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D710 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD711BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D711 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD712BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D712 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD713BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D713 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD714BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D714 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD715BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D715 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD716BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D716 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD717BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D717 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD718BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D718 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD719BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D719 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD720BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D720 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD721BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D721 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD722BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("note6")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D722 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD723BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("grp6")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D723 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD724BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D724 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD725BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D725 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD726BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D726 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD727BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D727 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD728BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D728 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD729BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D729 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD730BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D730 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD731BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无组 %1（D731 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD732BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无组 %1（D732 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD733BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有组 %1（D733 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD734BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有组 %1（D734 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD735BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无备注 %1（D735 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD736BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无备注 %1（D736 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD737BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有备注 %1（D737 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD738BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有备注 %1（D738 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD739BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("f6")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D739 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD740BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("uf6")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D740 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD741BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fg6")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D741 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD742BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufg6")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D742 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD743BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("g6")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D743 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD744BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ug6")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D744 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD745BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("d6")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D745 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD746BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("nd6")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D746 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD747BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D747 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD748BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D748 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD749BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D749 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD750BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D750 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD751BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D751）"), QStringLiteral("novuslab-d751.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D751 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD752BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D752 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD753BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D753）"), QStringLiteral("novuslab-d753.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D753 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD754BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D754 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD755BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D755）"), QStringLiteral("novuslab-d755.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D755 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD756BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D756 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD757BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D757）"), QStringLiteral("novuslab-d757.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D757 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD758BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D758 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD759BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D759）"), QStringLiteral("novuslab-d759.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D759 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD760BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D760 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD761BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D761）"), QStringLiteral("novuslab-d761-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D761 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD762BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D762 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD763BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D763）"), QStringLiteral("novuslab-d763-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D763 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD764BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D764 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD765BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D765）"), QStringLiteral("novuslab-d765.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D765 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD766BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D766 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  // D782–D861 ★B connects
  connect(scanPage_, &ScanModePage::nlD782BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D782 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD783BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D783 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD784BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D784 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD785BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D785 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD786BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D786 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD787BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D787 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD788BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D788 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD789BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D789 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD790BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D790 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD791BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D791 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD792BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D792 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD793BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D793 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD794BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D794 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD795BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D795 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD796BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D796 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD797BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D797 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD798BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D798 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD799BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D799 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD800BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D800 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD801BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D801 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD802BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("note7")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D802 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD803BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("grp7")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D803 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD804BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D804 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD805BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D805 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD806BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D806 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD807BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D807 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD808BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D808 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD809BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D809 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD810BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D810 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD811BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无组 %1（D811 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD812BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无组 %1（D812 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD813BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有组 %1（D813 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD814BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有组 %1（D814 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD815BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无备注 %1（D815 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD816BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无备注 %1（D816 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD817BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有备注 %1（D817 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD818BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有备注 %1（D818 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD819BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("f7")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D819 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD820BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("uf7")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D820 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD821BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fg7")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D821 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD822BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufg7")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D822 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD823BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("g7")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D823 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD824BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ug7")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D824 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD825BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("d7")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D825 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD826BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("nd7")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D826 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD827BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D827 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD828BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D828 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD829BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D829 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD830BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D830 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD831BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D831）"), QStringLiteral("novuslab-d831.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D831 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD832BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D832 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD833BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D833）"), QStringLiteral("novuslab-d833.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D833 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD834BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D834 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD835BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D835）"), QStringLiteral("novuslab-d835.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D835 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD836BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D836 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD837BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D837）"), QStringLiteral("novuslab-d837.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D837 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD838BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D838 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD839BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D839）"), QStringLiteral("novuslab-d839.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D839 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD840BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D840 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD841BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D841）"), QStringLiteral("novuslab-d841-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D841 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD842BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D842 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD843BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D843）"), QStringLiteral("novuslab-d843-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D843 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD844BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D844 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD845BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D845）"), QStringLiteral("novuslab-d845.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D845 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD846BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D846 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  // D862–D961 ★B connects
  connect(scanPage_, &ScanModePage::nlD862BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D862 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD863BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D863 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD864BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D864 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD865BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D865 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD866BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D866 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD867BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D867 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD868BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D868 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD869BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D869 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD870BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D870 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD871BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D871 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD872BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D872 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD873BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D873 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD874BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D874 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD875BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D875 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD876BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D876 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD877BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D877 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD878BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D878 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD879BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D879 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD880BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D880 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD881BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D881 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD882BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("note8")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D882 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD883BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("grp8")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D883 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD884BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D884 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD885BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D885 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD886BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D886 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD887BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D887 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD888BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D888 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD889BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D889 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD890BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D890 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD891BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无组 %1（D891 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD892BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无组 %1（D892 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD893BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有组 %1（D893 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD894BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有组 %1（D894 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD895BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无备注 %1（D895 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD896BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无备注 %1（D896 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD897BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有备注 %1（D897 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD898BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有备注 %1（D898 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD899BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("f8")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D899 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD900BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("uf8")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D900 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD901BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fg8")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D901 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD902BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufg8")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D902 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD903BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("g8")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D903 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD904BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ug8")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D904 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD905BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("d8")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D905 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD906BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("nd8")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D906 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD907BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D907 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD908BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D908 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD909BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D909 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD910BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D910 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD911BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D911）"), QStringLiteral("novuslab-d911.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D911 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD912BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D912 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD913BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D913）"), QStringLiteral("novuslab-d913.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D913 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD914BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D914 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD915BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D915）"), QStringLiteral("novuslab-d915.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D915 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD916BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D916 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD917BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D917）"), QStringLiteral("novuslab-d917.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D917 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD918BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D918 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD919BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D919）"), QStringLiteral("novuslab-d919.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D919 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD920BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D920 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD921BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D921）"), QStringLiteral("novuslab-d921-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D921 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD922BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D922 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD923BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D923）"), QStringLiteral("novuslab-d923-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D923 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD924BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D924 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD925BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D925）"), QStringLiteral("novuslab-d925.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D925 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD926BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D926 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  // D962–D1161 ★B connects
  connect(scanPage_, &ScanModePage::nlD962BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D962 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD963BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D963 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD964BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D964 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD965BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D965 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD966BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D966 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD967BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D967 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD968BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D968 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD969BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D969 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD970BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D970 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD971BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D971 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD972BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D972 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD973BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D973 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD974BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D974 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD975BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D975 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD976BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D976 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD977BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D977 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD978BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D978 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD979BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D979 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD980BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D980 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD981BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D981 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD982BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("note9")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D982 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD983BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("grp9")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D983 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD984BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D984 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD985BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D985 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD986BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D986 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD987BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D987 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD988BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D988 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD989BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D989 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD990BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D990 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD991BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无组 %1（D991 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD992BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无组 %1（D992 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD993BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有组 %1（D993 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD994BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有组 %1（D994 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD995BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无备注 %1（D995 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD996BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无备注 %1（D996 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD997BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有备注 %1（D997 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD998BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有备注 %1（D998 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD999BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("f9")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D999 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1000BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("uf9")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D1000 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1001BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fg9")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D1001 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1002BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufg9")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D1002 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1003BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("g9")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D1003 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1004BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ug9")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D1004 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1005BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("d9")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D1005 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1006BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("nd9")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D1006 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1007BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D1007 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1008BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D1008 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1009BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D1009 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1010BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D1010 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1011BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1011）"), QStringLiteral("novuslab-d1011.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1011 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1012BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1012 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1013BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1013）"), QStringLiteral("novuslab-d1013.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1013 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1014BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1014 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1015BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1015）"), QStringLiteral("novuslab-d1015.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1015 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1016BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1016 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1017BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1017）"), QStringLiteral("novuslab-d1017.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1017 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1018BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1018 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1019BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1019）"), QStringLiteral("novuslab-d1019.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1019 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1020BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1020 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1021BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1021）"), QStringLiteral("novuslab-d1021-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D1021 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1022BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D1022 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1023BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1023）"), QStringLiteral("novuslab-d1023-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D1023 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1024BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D1024 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1025BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1025）"), QStringLiteral("novuslab-d1025.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1025 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1026BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1026 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  // D1162–D1361 ★B connects
  connect(scanPage_, &ScanModePage::nlD1162BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D1162 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1163BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D1163 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1164BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D1164 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1165BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D1165 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1166BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D1166 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1167BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D1167 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1168BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D1168 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1169BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D1169 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1170BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D1170 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1171BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D1171 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1172BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D1172 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1173BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D1173 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1174BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D1174 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1175BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D1175 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1176BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D1176 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1177BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D1177 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1178BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D1178 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1179BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D1179 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1180BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D1180 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1181BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D1181 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1182BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("note10")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D1182 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1183BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("grp10")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D1183 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1184BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D1184 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1185BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D1185 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1186BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D1186 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1187BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D1187 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1188BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D1188 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1189BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D1189 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1190BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D1190 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1191BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无组 %1（D1191 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1192BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无组 %1（D1192 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1193BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有组 %1（D1193 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1194BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有组 %1（D1194 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1195BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无备注 %1（D1195 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1196BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无备注 %1（D1196 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1197BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有备注 %1（D1197 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1198BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有备注 %1（D1198 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1199BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("f10")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D1199 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1200BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("uf10")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D1200 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1201BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fg10")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D1201 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1202BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufg10")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D1202 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1203BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("g10")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D1203 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1204BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ug10")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D1204 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1205BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("d10")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D1205 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1206BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("nd10")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D1206 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1207BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D1207 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1208BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D1208 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1209BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D1209 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1210BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D1210 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1211BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1211）"), QStringLiteral("novuslab-d1211.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1211 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1212BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1212 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1213BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1213）"), QStringLiteral("novuslab-d1213.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1213 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1214BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1214 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1215BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1215）"), QStringLiteral("novuslab-d1215.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1215 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1216BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1216 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1217BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1217）"), QStringLiteral("novuslab-d1217.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1217 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1218BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1218 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1219BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1219）"), QStringLiteral("novuslab-d1219.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1219 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1220BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1220 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1221BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1221）"), QStringLiteral("novuslab-d1221-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D1221 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1222BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D1222 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1223BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1223）"), QStringLiteral("novuslab-d1223-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D1223 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1224BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D1224 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1225BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1225）"), QStringLiteral("novuslab-d1225.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1225 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1226BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1226 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  // D1362–D1661 ★B connects
  connect(scanPage_, &ScanModePage::nlD1362BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D1362 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1363BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D1363 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1364BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D1364 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1365BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D1365 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1366BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D1366 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1367BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D1367 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1368BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D1368 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1369BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D1369 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1370BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D1370 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1371BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D1371 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1372BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D1372 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1373BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D1373 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1374BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D1374 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1375BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D1375 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1376BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D1376 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1377BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D1377 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1378BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D1378 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1379BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D1379 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1380BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D1380 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1381BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D1381 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1382BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("note11")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D1382 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1383BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("grp11")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D1383 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1384BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D1384 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1385BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D1385 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1386BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D1386 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1387BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D1387 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1388BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D1388 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1389BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D1389 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1390BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D1390 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1391BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无组 %1（D1391 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1392BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无组 %1（D1392 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1393BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有组 %1（D1393 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1394BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有组 %1（D1394 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1395BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无备注 %1（D1395 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1396BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无备注 %1（D1396 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1397BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有备注 %1（D1397 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1398BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有备注 %1（D1398 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1399BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("f11")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D1399 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1400BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("uf11")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D1400 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1401BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fg11")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D1401 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1402BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufg11")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D1402 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1403BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("g11")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D1403 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1404BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ug11")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D1404 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1405BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("d11")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D1405 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1406BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("nd11")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D1406 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1407BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D1407 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1408BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D1408 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1409BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D1409 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1410BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D1410 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1411BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1411）"), QStringLiteral("novuslab-d1411.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1411 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1412BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1412 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1413BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1413）"), QStringLiteral("novuslab-d1413.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1413 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1414BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1414 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1415BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1415）"), QStringLiteral("novuslab-d1415.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1415 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1416BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1416 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1417BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1417）"), QStringLiteral("novuslab-d1417.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1417 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1418BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1418 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1419BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1419）"), QStringLiteral("novuslab-d1419.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1419 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1420BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1420 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1421BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1421）"), QStringLiteral("novuslab-d1421-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D1421 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1422BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D1422 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1423BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1423）"), QStringLiteral("novuslab-d1423-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D1423 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1424BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D1424 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1425BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1425）"), QStringLiteral("novuslab-d1425.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1425 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1426BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1426 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  // D1662–D2161 ★B connects
  connect(scanPage_, &ScanModePage::nlD1662BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D1662 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1663BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D1663 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1664BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D1664 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1665BRequested, this, [this]() { const int n = addressTable_->setFrozenByGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D1665 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1666BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D1666 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1667BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D1667 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1668BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D1668 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1669BRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D1669 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1670BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D1670 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1671BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D1671 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1672BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D1672 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1673BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D1673 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1674BRequested, this, [this]() { const int n = addressTable_->clearAllDescriptions(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D1674 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1675BRequested, this, [this]() { const int n = addressTable_->clearAllGroups(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D1675 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1676BRequested, this, [this]() { const int n = addressTable_->removeAllFrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部冻结 %1（D1676 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1677BRequested, this, [this]() { const int n = addressTable_->removeAllUnfrozen(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部未冻 %1（D1677 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1678BRequested, this, [this]() { const int n = addressTable_->removeAllUndescribed(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无备注 %1（D1678 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1679BRequested, this, [this]() { const int n = addressTable_->removeAllUngrouped(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部无组 %1（D1679 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1680BRequested, this, [this]() { const int n = addressTable_->removeAllPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部指针 %1（D1680 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1681BRequested, this, [this]() { const int n = addressTable_->removeAllNonPointer(); bottom_->appendLog(QStringLiteral("AddressTable：删除全部非指针 %1（D1681 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1682BRequested, this, [this]() { const int n = addressTable_->setAllDescriptions(QStringLiteral("note12")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一备注 %1（D1682 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1683BRequested, this, [this]() { const int n = addressTable_->setAllGroups(QStringLiteral("grp12")); bottom_->appendLog(QStringLiteral("AddressTable：全表统一分组 %1（D1683 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1684BRequested, this, [this]() { const int n = addressTable_->clearAllPointerBases(); bottom_->appendLog(QStringLiteral("AddressTable：清空全部指针基 %1（D1684 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1685BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(true); bottom_->appendLog(QStringLiteral("AddressTable：全部标指针基 %1（D1685 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1686BRequested, this, [this]() { const int n = addressTable_->setAllPointerBases(false); bottom_->appendLog(QStringLiteral("AddressTable：全部清指针基 %1（D1686 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1687BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D1687 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1688BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D1688 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1689BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D1689 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1690BRequested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D1690 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1691BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无组 %1（D1691 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1692BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无组 %1（D1692 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1693BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有组 %1（D1693 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1694BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerGrouped(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有组 %1（D1694 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1695BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻有指针无备注 %1（D1695 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1696BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(true, false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻有指针无备注 %1（D1696 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1697BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, true); bottom_->appendLog(QStringLiteral("AddressTable：冻无指针有备注 %1（D1697 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1698BRequested, this, [this]() { const int n = addressTable_->setFrozenByPointerDescribed(false, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻无指针有备注 %1（D1698 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1699BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(true, QStringLiteral("f12")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一备注 %1（D1699 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1700BRequested, this, [this]() { const int n = addressTable_->setDescriptionByFrozen(false, QStringLiteral("uf12")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一备注 %1（D1700 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1701BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(true, QStringLiteral("fg12")); bottom_->appendLog(QStringLiteral("AddressTable：冻行统一分组 %1（D1701 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1702BRequested, this, [this]() { const int n = addressTable_->setGroupByFrozen(false, QStringLiteral("ufg12")); bottom_->appendLog(QStringLiteral("AddressTable：未冻统一分组 %1（D1702 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1703BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("g12")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D1703 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1704BRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ug12")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D1704 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1705BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("d12")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D1705 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1706BRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("nd12")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D1706 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1707BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有备注 %1（D1707 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1708BRequested, this, [this]() { const int n = addressTable_->removeByFrozenDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无备注 %1（D1708 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1709BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有组 %1（D1709 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1710BRequested, this, [this]() { const int n = addressTable_->removeByFrozenGrouped(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无组 %1（D1710 ★B）").arg(n)); bottom_->setProblem(QString()); });
  connect(scanPage_, &ScanModePage::nlD1711BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1711）"), QStringLiteral("novuslab-d1711.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1711 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1712BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1712 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1713BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1713）"), QStringLiteral("novuslab-d1713.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1713 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1714BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1714 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1715BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1715）"), QStringLiteral("novuslab-d1715.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1715 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1716BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1716 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1717BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1717）"), QStringLiteral("novuslab-d1717.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1717 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1718BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1718 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1719BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1719）"), QStringLiteral("novuslab-d1719.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1719 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1720BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1720 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1721BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.frozen) continue;
      if (r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1721）"), QStringLiteral("novuslab-d1721-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 冻且有备注址 %1 → %2（D1721 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1722BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.frozen) continue;
      if (!r.description.trimmed().isEmpty()) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 未冻无备注址 %1（D1722 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1723BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (r.group.trimmed().isEmpty()) continue;
      if (!r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1723）"), QStringLiteral("novuslab-d1723-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 有指针有组址 %1 → %2（D1723 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1724BRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (const auto& r : rows) {
      if (!r.group.trimmed().isEmpty()) continue;
      if (r.pointerBase) continue;
      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));
    }
    QApplication::clipboard()->setText(lines.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 无指针无组址 %1（D1724 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1725BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D1725）"), QStringLiteral("novuslab-d1725.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }
    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D1725 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nlD1726BRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      hit.append(texts[i]);
    }
    QApplication::clipboard()->setText(hit.join(QStringLiteral("\n")));
    bottom_->appendLog(QStringLiteral("已复制 %1 行（D1726 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });
connect(scanPage_, &ScanModePage::copyUngroupedUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注且无组行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无备注且无组行 %1（D222 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUngroupedDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有备注且无组行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有备注且无组行 %1（D223 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注且有组行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无备注且有组行 %1（D224 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有备注且有组行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有备注且有组行 %1（D225 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无备注行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无备注行 %1（D226 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无备注行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且无备注行 %1（D227 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有备注行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有备注行 %1（D228 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenDescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有备注行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且有备注行 %1（D229 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenGroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有组行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有组行 %1（D230 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenGroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有组行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且有组行 %1（D231 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenUngroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无组行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无组行 %1（D232 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUngroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无组行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且无组行 %1（D233 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且有指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有指针行 %1（D234 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且有指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且有指针行 %1（D235 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组且有指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有组且有指针行 %1（D236 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUngroupedPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组且有指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无组且有指针行 %1（D237 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyDescribedPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有备注且有指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有备注且有指针行 %1（D238 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUndescribedPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注且有指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无备注且有指针行 %1（D239 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无指针行 %1（D240 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且无指针行 %1（D241 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组且无指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有组且无指针行 %1（D242 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUngroupedNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组且无指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无组且无指针行 %1（D243 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyDescribedNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有备注且无指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有备注且无指针行 %1（D244 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUndescribedNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注且无指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无备注且无指针行 %1（D245 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无指针行 %1（D246 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针行可复制"));
      return;
    }
    QApplication::clipboard()->setText(outRows.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有指针行 %1（D247 ★B）").arg(outRows.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无指针行（D248 · F-07 子集）"),
        QStringLiteral("novuslab-nonpointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : outRows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("已导出无指针行 %1 → %2（D248 ★B）")
                           .arg(outRows.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList outRows;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].pointerBase) continue;
      outRows.append(texts[i]);
    }
    if (outRows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有指针行（D249 · F-07 子集）"),
        QStringLiteral("novuslab-pointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : outRows) out << row << '\n';
    bottom_->appendLog(QStringLiteral("已导出有指针行 %1 → %2（D249 ★B）")
                           .arg(outRows.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有指针址（D250 · F-07 子集）"),
        QStringLiteral("novuslab-pointer-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有指针址文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出有指针址 %1 → %2（D250 ★B）")
                           .arg(lines.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有指针址 %1（D251 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无指针址（D252 · F-07 子集）"),
        QStringLiteral("novuslab-nonpointer-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无指针址文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出无指针址 %1 → %2（D252 ★B）")
                           .arg(lines.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无指针址 %1（D253 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::tableRemovePointerRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无行可删"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("删有指针行"),
                              QStringLiteral("删除全部有指针行（无指针保留）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const int n = addressTable_->removeAllPointer();
    bottom_->appendLog(QStringLiteral("AddressTable：删有指针行 %1（D255 ★B）").arg(n));
  });
  connect(scanPage_, &ScanModePage::tableRemoveNonPointerRequested, this, [this]() {
    if (addressTable_->isEmpty()) {
      bottom_->appendLog(QStringLiteral("AddressTable：已空，无行可删"));
      return;
    }
    if (QMessageBox::question(this, QStringLiteral("删无指针行"),
                              QStringLiteral("删除全部无指针行（有指针保留）？"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      return;
    }
    const int n = addressTable_->removeAllNonPointer();
    bottom_->appendLog(QStringLiteral("AddressTable：删无指针行 %1（D256 ★B）").arg(n));
  });
  connect(scanPage_, &ScanModePage::clearAllPointerMarksRequested, this, [this]() {
    const int n = addressTable_->clearAllPointerBases();
    bottom_->appendLog(QStringLiteral("AddressTable：清除指针标记 %1（D257 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::setAllPointerMarksRequested, this, [this]() {
    const int n = addressTable_->setAllPointerBases(true);
    bottom_->appendLog(QStringLiteral("AddressTable：全部标指针 %1（D258 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::clearAllPointerMarksOffRequested, this, [this]() {
    const int n = addressTable_->setAllPointerBases(false);
    bottom_->appendLog(QStringLiteral("AddressTable：全部取消指针 %1（D259 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::pointerStatsRequested, this, [this]() {
    int p = 0;
    int np = 0;
    addressTable_->countPointers(&p, &np);
    bottom_->appendLog(QStringLiteral("AddressTable：指针统计 ptr=%1 noptr=%2（D260 ★B）").arg(p).arg(np));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportAllTableAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有效址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出全部有效址（D261 · F-07 子集）"),
        QStringLiteral("novuslab-all-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入全部有效址文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出全部有效址 %1 → %2（D261 ★B）")
                           .arg(lines.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::freezeAllPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointer(true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻全部有指针 %1（D262 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::unfreezeAllPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointer(true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有指针 %1（D263 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::freezeAllNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointer(false, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻全部无指针 %1（D264 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::unfreezeAllNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointer(false, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无指针 %1（D265 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::invertAllPointerMarksRequested, this, [this]() {
    const int n = addressTable_->invertAllPointerBases();
    bottom_->appendLog(QStringLiteral("AddressTable：指针标记取反 %1（D266 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::clearPointerDescriptionsRequested, this, [this]() {
    const int n = addressTable_->clearDescriptionsByPointer(true);
    bottom_->appendLog(QStringLiteral("AddressTable：清除有指针备注 %1（D267 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::clearNonPointerDescriptionsRequested, this, [this]() {
    const int n = addressTable_->clearDescriptionsByPointer(false);
    bottom_->appendLog(QStringLiteral("AddressTable：清除无指针备注 %1（D268 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::clearPointerGroupsRequested, this, [this]() {
    const int n = addressTable_->clearGroupsByPointer(true);
    bottom_->appendLog(QStringLiteral("AddressTable：清除有指针分组 %1（D269 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::clearNonPointerGroupsRequested, this, [this]() {
    const int n = addressTable_->clearGroupsByPointer(false);
    bottom_->appendLog(QStringLiteral("AddressTable：清除无指针分组 %1（D270 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::pointerDescriptionStatsRequested, this, [this]() {
    int d = 0, u = 0;
    addressTable_->countDescriptionsByPointer(true, &d, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：有指针备注 有=%1 无=%2（D271 ★B）").arg(d).arg(u));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nonPointerDescriptionStatsRequested, this, [this]() {
    int d = 0, u = 0;
    addressTable_->countDescriptionsByPointer(false, &d, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：无指针备注 有=%1 无=%2（D272 ★B）").arg(d).arg(u));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::pointerGroupStatsRequested, this, [this]() {
    int g = 0, u = 0;
    addressTable_->countGroupsByPointer(true, &g, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：有指针分组 有=%1 无=%2（D273 ★B）").arg(g).arg(u));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::nonPointerGroupStatsRequested, this, [this]() {
    int g = 0, u = 0;
    addressTable_->countGroupsByPointer(false, &g, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：无指针分组 有=%1 无=%2（D274 ★B）").arg(g).arg(u));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::freezeDescribedPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerDescribed(true, true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻有备注有指针 %1（D275 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::unfreezeDescribedPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerDescribed(true, true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻有备注有指针 %1（D276 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::freezeUndescribedNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerDescribed(false, false, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻无备注无指针 %1（D277 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::unfreezeUndescribedNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerDescribed(false, false, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻无备注无指针 %1（D278 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::freezeGroupedPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerGrouped(true, true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻有组有指针 %1（D279 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::unfreezeGroupedPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerGrouped(true, true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻有组有指针 %1（D280 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::freezeUngroupedNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerGrouped(false, false, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻无组无指针 %1（D281 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::unfreezeUngroupedNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerGrouped(false, false, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻无组无指针 %1（D282 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::setAllPointerDescriptionPtrRequested, this, [this]() {
    const int n = addressTable_->setDescriptionByPointer(true, QStringLiteral("ptr"));
    bottom_->appendLog(QStringLiteral("AddressTable：有指针统一备注 %1（D283 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::clearAllNonPointerDescriptionsRequested, this, [this]() {
    const int n = addressTable_->clearDescriptionsByPointer(false);
    bottom_->appendLog(QStringLiteral("AddressTable：无指针清空备注 %1（D284 ★B）").arg(n));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportDescribedPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].pointerBase) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针有备注址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有指针有备注址（D285）"),
        QStringLiteral("novuslab-ptr-desc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出有指针有备注址 %1 → %2（D285 ★B）")
                           .arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUndescribedNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针无备注址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无指针无备注址（D286）"),
        QStringLiteral("novuslab-noptr-nodesc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出无指针无备注址 %1 → %2（D286 ★B）")
                           .arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUndescribedPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].pointerBase) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针无备注址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有指针无备注址（D287）"),
        QStringLiteral("novuslab-ptr-nodesc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出有指针无备注址 %1 → %2（D287 ★B）")
                           .arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportDescribedNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针有备注址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无指针有备注址（D288）"),
        QStringLiteral("novuslab-noptr-desc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出无指针有备注址 %1 → %2（D288 ★B）")
                           .arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportGroupedPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].pointerBase) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针有组址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有指针有组址（D289）"),
        QStringLiteral("novuslab-ptr-group-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出有指针有组址 %1 → %2（D289 ★B）")
                           .arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUngroupedPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].pointerBase) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针无组址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有指针无组址（D290）"),
        QStringLiteral("novuslab-ptr-ungroup-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出有指针无组址 %1 → %2（D290 ★B）")
                           .arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportGroupedNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针有组址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无指针有组址（D291）"),
        QStringLiteral("novuslab-noptr-group-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出无指针有组址 %1 → %2（D291 ★B）")
                           .arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUngroupedNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针无组址可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无指针无组址（D292）"),
        QStringLiteral("novuslab-noptr-ungroup-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出无指针无组址 %1 → %2（D292 ★B）")
                           .arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::setAllPointerGroupGRequested, this, [this]() {
    const int n = addressTable_->setGroupByPointer(true, QStringLiteral("g"));
    bottom_->appendLog(QStringLiteral("AddressTable：有指针统一分组 %1（D293 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::setAllNonPointerGroupNgRequested, this, [this]() {
    const int n = addressTable_->setGroupByPointer(false, QStringLiteral("ng"));
    bottom_->appendLog(QStringLiteral("AddressTable：无指针统一分组 %1（D294 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeDescribedNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerDescribed(false, true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻有备注无指针 %1（D295 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeDescribedNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerDescribed(false, true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻有备注无指针 %1（D296 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeUndescribedPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerDescribed(true, false, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻无备注有指针 %1（D297 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeUndescribedPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerDescribed(true, false, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻无备注有指针 %1（D298 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeUngroupedPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerGrouped(true, false, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻无组有指针 %1（D299 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeUngroupedPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerGrouped(true, false, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有指针 %1（D300 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeGroupedNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerGrouped(false, true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻有组无指针 %1（D301 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeGroupedNonPointerRequested, this, [this]() {
    const int n = addressTable_->setFrozenByPointerGrouped(false, true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无指针 %1（D302 ★B）").arg(n));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyDescribedNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针有备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无指针有备注址 %1 行（D304 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyGroupedPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].pointerBase) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针有组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有指针有组址 %1 行（D305 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUngroupedNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针无组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无指针无组址 %1 行（D306 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUngroupedPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].pointerBase) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有指针无组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有指针无组址 %1 行（D307 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyGroupedNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].pointerBase) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无指针有组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无指针有组址 %1 行（D308 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::undescribedPointerStatsRequested, this, [this]() {
    int d = 0, u = 0;
    addressTable_->countDescriptionsByPointer(true, &d, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：有指针无备注 %1（有备注 %2）（D309 ★B）").arg(u).arg(d));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::describedNonPointerStatsRequested, this, [this]() {
    int d = 0, u = 0;
    addressTable_->countDescriptionsByPointer(false, &d, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：无指针有备注 %1（无备注 %2）（D310 ★B）").arg(d).arg(u));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::ungroupedPointerStatsRequested, this, [this]() {
    int g = 0, u = 0;
    addressTable_->countGroupsByPointer(true, &g, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：有指针无组 %1（有组 %2）（D311 ★B）").arg(u).arg(g));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::nonPointerGroupedStatsAliasRequested, this, [this]() {
    int g = 0, u = 0; addressTable_->countGroupsByPointer(false, &g, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：无指针有组 %1（无组 %2）（D313 ★B）").arg(g).arg(u));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::ungroupedNonPointerStatsRequested, this, [this]() {
    int g = 0, u = 0; addressTable_->countGroupsByPointer(false, &g, &u);
    bottom_->appendLog(QStringLiteral("AddressTable：无指针无组 %1（有组 %2）（D314 ★B）").arg(u).arg(g));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportGroupedDescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].group.trimmed().isEmpty()) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无有组有备注址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出有组有备注址（D315）"), QStringLiteral("novuslab-group-desc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出有组有备注址 %1 → %2（D315 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUngroupedUndescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].group.trimmed().isEmpty()) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无无组无备注址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出无组无备注址（D316）"), QStringLiteral("novuslab-ungroup-nodesc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出无组无备注址 %1 → %2（D316 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyGroupedUndescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].group.trimmed().isEmpty()) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无有组无备注址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有组无备注址 %1 行（D317 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUngroupedDescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].group.trimmed().isEmpty()) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无无组有备注址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无组有备注址 %1 行（D318 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeGroupedDescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGroupedDescribed(true, true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻有组有备注 %1（D319 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeGroupedDescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGroupedDescribed(true, true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻有组有备注 %1（D320 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeUngroupedUndescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGroupedDescribed(false, false, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻无组无备注 %1（D321 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeUngroupedUndescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGroupedDescribed(false, false, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻无组无备注 %1（D322 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeUngroupedDescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGroupedDescribed(false, true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻无组有备注 %1（D323 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeUngroupedDescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGroupedDescribed(false, true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻无组有备注 %1（D324 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeGroupedUndescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGroupedDescribed(true, false, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻有组无备注 %1（D325 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeGroupedUndescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGroupedDescribed(true, false, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻有组无备注 %1（D326 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportFrozenGroupedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有组址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且有组址（D327）"), QStringLiteral("novuslab-frozen-group-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且有组址 %1 → %2（D327 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportFrozenUndescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且无备注址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且无备注址（D328）"), QStringLiteral("novuslab-frozen-nodesc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且无备注址 %1 → %2（D328 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenDescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻有备注址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻有备注址（D329）"), QStringLiteral("novuslab-unfrozen-desc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻有备注址 %1 → %2（D329 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenGroupedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有组址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有组址 %1 行（D330 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenUndescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且无备注址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无备注址 %1 行（D331 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenDescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻有备注址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻有备注址 %1 行（D332 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenUngroupedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无组址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻无组址（D333）"), QStringLiteral("novuslab-unfrozen-ungroup-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻无组址 %1 → %2（D333 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportFrozenUngroupedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且无组址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且无组址（D334）"), QStringLiteral("novuslab-frozen-ungroup-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且无组址 %1 → %2（D334 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenUngroupedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无组址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻无组址 %1 行（D335 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenGroupedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].frozen) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有组行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有组行 %1 行（D336 ★B）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenUndescribedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].frozen) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且无备注行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无备注行 %1 行（D337 ★B）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenDescribedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].frozen) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻有备注行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻有备注行 %1 行（D338 ★B）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenUngroupedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无组行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻无组行（D339）"), QStringLiteral("novuslab-unfrozen-ungroup-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻无组行 %1 → %2（D339 ★B）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportFrozenPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有指针址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且有指针址（D342）"), QStringLiteral("novuslab-frozen-ptr-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且有指针址 %1 → %2（D342 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻有指针址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻有指针址（D343）"), QStringLiteral("novuslab-unfrozen-ptr-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻有指针址 %1 → %2（D343 ★B）").arg(lines.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且无指针址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无指针址 %1 行（D344 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无指针址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻无指针址 %1 行（D345 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeAllGroupedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGrouped(true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻全部有组 %1（D346 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeAllGroupedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGrouped(true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组 %1（D347 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeAllDescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByDescribed(true, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻全部有备注 %1（D348 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeAllDescribedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByDescribed(true, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有备注 %1（D349 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeAllUngroupedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGrouped(false, true);
    bottom_->appendLog(QStringLiteral("AddressTable：冻全部无组 %1（D350 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::unfreezeAllUngroupedRequested, this, [this]() {
    const int n = addressTable_->setFrozenByGrouped(false, false);
    bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无组 %1（D351 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportFrozenPointerRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有指针行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且有指针行（D352）"), QStringLiteral("novuslab-frozen-ptr-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且有指针行 %1 → %2（D352 ★B）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenPointerRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻有指针行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻有指针行（D353）"), QStringLiteral("novuslab-unfrozen-ptr-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻有指针行 %1 → %2（D353 ★B）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenPointerRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有指针行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有指针行 %1 行（D354 ★B）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenPointerRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻有指针行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻有指针行 %1 行（D355 ★B）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportFrozenNonPointerRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].frozen) continue;
      if (rows[i].pointerBase) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且无指针行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且无指针行（D356）"), QStringLiteral("novuslab-frozen-noptr-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且无指针行 %1 → %2（D356 ★B）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenNonPointerRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].frozen) continue;
      if (rows[i].pointerBase) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无指针行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻无指针行（D357）"), QStringLiteral("novuslab-unfrozen-noptr-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻无指针行 %1 → %2（D357 ★B）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::setAllDescriptionsNoteRequested, this, [this]() {
    const int n = addressTable_->setAllDescriptions(QStringLiteral("note"));
    bottom_->appendLog(QStringLiteral("AddressTable：全部统一备注 %1（D358 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::clearAllDescriptionsAliasRequested, this, [this]() {
    const int n = addressTable_->clearAllDescriptions();
    bottom_->appendLog(QStringLiteral("AddressTable：清空全部备注 %1（D359 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::setAllGroupsG2Requested, this, [this]() {
    const int n = addressTable_->setAllGroups(QStringLiteral("g2"));
    bottom_->appendLog(QStringLiteral("AddressTable：全部统一分组 %1（D360 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::clearAllGroupsAliasRequested, this, [this]() {
    const int n = addressTable_->clearAllGroups();
    bottom_->appendLog(QStringLiteral("AddressTable：清空全部分组 %1（D361 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::invertAllFreezeAliasRequested, this, [this]() {
    const int n = addressTable_->invertAllFrozen();
    bottom_->appendLog(QStringLiteral("AddressTable：反转全部冻结 %1（D362 ★B）").arg(n)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportGroupedDescribedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无有组有备注行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出有组有备注行（D363）"), QStringLiteral("novuslab-group-desc-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出有组有备注行 %1 → %2（D363 ★B）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUngroupedUndescribedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无无组无备注行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出无组无备注行（D364）"), QStringLiteral("novuslab-ungroup-nodesc-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出无组无备注行 %1 → %2（D364 ★B）").arg(hit.size()).arg(path));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyGroupedUndescribedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无有组无备注行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有组无备注行 %1 行（D365 ★B）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUngroupedDescribedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) {
      const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      hit.append(texts[k]);
    }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无无组有备注行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无组有备注行 %1 行（D366 ★B）").arg(hit.size()));
    bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportFrozenDescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有备注址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且有备注址（D372）"), QStringLiteral("novuslab-frozen-desc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且有备注址 %1 → %2（D372 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenUndescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无备注址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻无备注址（D373）"), QStringLiteral("novuslab-unfrozen-nodesc-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻无备注址 %1 → %2（D373 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenDescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有备注址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且有备注址 %1 行（D374 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenUndescribedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无备注址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻无备注址 %1 行（D375 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::freezeAllUndescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, true); bottom_->appendLog(QStringLiteral("AddressTable：冻全部无备注 %1（D376 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::unfreezeAllUndescribedRequested, this, [this]() { const int n = addressTable_->setFrozenByDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部无备注 %1（D377 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::exportFrozenGroupedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) { const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].frozen) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      hit.append(texts[k]); }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有组行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且有组行（D378）"), QStringLiteral("novuslab-frozen-group-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且有组行 %1 → %2（D378 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenGroupedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) { const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].frozen) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      hit.append(texts[k]); }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻有组行可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻有组行（D379）"), QStringLiteral("novuslab-unfrozen-group-rows.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : hit) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻有组行 %1 → %2（D379 ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenUngroupedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) { const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (!rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      hit.append(texts[k]); }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且无组行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无组行 %1 行（D380 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenUngroupedRowsOnlyRequested, this, [this]() {
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    QStringList hit; const auto rows = addressTable_->rows();
    for (int k = 0; k < indices.size(); ++k) { const int i = indices[k]; if (i < 0 || i >= rows.size()) continue;
      if (rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      hit.append(texts[k]); }
    if (hit.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无组行可复制")); return; }
    QApplication::clipboard()->setText(hit.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻无组行 %1 行（D381 ★B）").arg(hit.size())); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::removeFrozenPointerRequested, this, [this]() { const int n = addressTable_->removeByFrozenPointer(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除冻且有指针 %1（D382 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::removeUnfrozenNonPointerRequested, this, [this]() { const int n = addressTable_->removeByFrozenPointer(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除未冻无指针 %1（D383 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::removeGroupedDescribedRequested, this, [this]() { const int n = addressTable_->removeByGroupedDescribed(true, true); bottom_->appendLog(QStringLiteral("AddressTable：删除有组有备注 %1（D384 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::removeUngroupedUndescribedRequested, this, [this]() { const int n = addressTable_->removeByGroupedDescribed(false, false); bottom_->appendLog(QStringLiteral("AddressTable：删除无组无备注 %1（D385 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::setGroupedDescriptionGdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(true, QStringLiteral("gdesc")); bottom_->appendLog(QStringLiteral("AddressTable：有组统一备注 %1（D386 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::setUngroupedDescriptionUgdescRequested, this, [this]() { const int n = addressTable_->setDescriptionByGrouped(false, QStringLiteral("ugdesc")); bottom_->appendLog(QStringLiteral("AddressTable：无组统一备注 %1（D387 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::setDescribedGroupDgrpRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(true, QStringLiteral("dgrp")); bottom_->appendLog(QStringLiteral("AddressTable：有备注统一分组 %1（D388 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::setUndescribedGroupNdgrpRequested, this, [this]() { const int n = addressTable_->setGroupByDescribed(false, QStringLiteral("ndgrp")); bottom_->appendLog(QStringLiteral("AddressTable：无备注统一分组 %1（D389 ★B）").arg(n)); bottom_->setProblem(QString()); });

  connect(scanPage_, &ScanModePage::exportFrozenPointerAddressesOnly2Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且有指针址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出冻且有指针址（D390）"), QStringLiteral("novuslab-frozen-ptr-addrs2.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出冻且有指针址 %1 → %2（D390 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::exportUnfrozenNonPointerAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻无指针址可导出")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出未冻无指针址（D391）"), QStringLiteral("novuslab-unfrozen-noptr-addrs.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return; QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入文件")); return; }
    QTextStream out(&f); for (const QString& line : lines) out << line << '\n';
    bottom_->appendLog(QStringLiteral("已导出未冻无指针址 %1 → %2（D391 ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyFrozenUngroupedAddressesOnly2Requested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无冻且无组址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无组址 %1 行（D392 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });

  connect(scanPage_, &ScanModePage::copyUnfrozenGroupedAddressesOnlyRequested, this, [this]() {
    QStringList lines; const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i); if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) { bottom_->setProblem(QStringLiteral("无未冻有组址可复制")); return; }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻有组址 %1 行（D393 ★B）").arg(lines.size())); bottom_->setProblem(QString());
  });










  connect(scanPage_, &ScanModePage::exportUnfrozenUngroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无组行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出未冻且无组行（D185 · F-06∩F-05 子集）"),
        QStringLiteral("novuslab-unfrozen-ungrouped.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入未冻且无组行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出未冻且无组行 %1 → %2（D185 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportFrozenUngroupedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无组行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出冻且无组行（D186 · F-06∩F-05 子集）"),
        QStringLiteral("novuslab-frozen-ungrouped.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入冻且无组行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出冻且无组行 %1 → %2（D186 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUnfrozenUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出未冻且无备注行（D187 · F-06∩F-05 子集）"),
        QStringLiteral("novuslab-unfrozen-undescribed.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入未冻且无备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出未冻且无备注行 %1 → %2（D187 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportFrozenUndescribedRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无备注行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出冻且无备注行（D188 · F-06∩F-05 子集）"),
        QStringLiteral("novuslab-frozen-undescribed.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入冻且无备注行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出冻且无备注行 %1 → %2（D188 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUndescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且无备注址 %1 行（D189 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenUndescribedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].description.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无备注址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无备注址 %1 行（D190 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenUngroupedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且无组址 %1 行（D191 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenUngroupedAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (!rows[i].group.trimmed().isEmpty()) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无组址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无组址 %1 行（D192 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUnfrozenNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出未冻且无指针行（D193 · F-06∩F-07 子集）"),
        QStringLiteral("novuslab-unfrozen-nonpointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入未冻且无指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出未冻且无指针行 %1 → %2（D193 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportFrozenNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].frozen) continue;
      if (rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出冻且无指针行（D194 · F-06∩F-07 子集）"),
        QStringLiteral("novuslab-frozen-nonpointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入冻且无指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出冻且无指针行 %1 → %2（D194 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportDescribedNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].description.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有备注且无指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有备注且无指针行（D203 · F-05∩F-07 子集）"),
        QStringLiteral("novuslab-described-nonpointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有备注且无指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出有备注且无指针行 %1 → %2（D203 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUndescribedNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注且无指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无备注且无指针行（D204 · F-05∩F-07 子集）"),
        QStringLiteral("novuslab-undescribed-nonpointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无备注且无指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出无备注且无指针行 %1 → %2（D204 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyDescribedNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].description.trimmed().isEmpty()) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无备注且无指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制备注且无指针址 %1 行（D205 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUndescribedNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].description.trimmed().isEmpty()) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注且无指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无备注且无指针址 %1 行（D206 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUngroupedNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组且无指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无组且无指针行（D207 · F-05∩F-07 子集）"),
        QStringLiteral("novuslab-ungrouped-nonpointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无组且无指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出无组且无指针行 %1 → %2（D207 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportGroupedNonPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (rows[idx].group.trimmed().isEmpty()) continue;
      if (rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组且无指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出有组且无指针行（D208 · F-05∩F-07 子集）"),
        QStringLiteral("novuslab-grouped-nonpointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入有组且无指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出有组且无指针行 %1 → %2（D208 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUngroupedNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].group.trimmed().isEmpty()) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无组且无指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无组且无指针址 %1 行（D209 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyGroupedNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].group.trimmed().isEmpty()) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无有组且无指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制有组且无指针址 %1 行（D210 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUndescribedPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].description.trimmed().isEmpty()) continue;
      if (!rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注且有指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制无备注且有指针址 %1 行（D212 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::exportUndescribedPointerRowsRequested, this, [this]() {
    QStringList texts;
    QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    QStringList both;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < texts.size(); ++i) {
      const int idx = (i < indices.size()) ? indices[i] : -1;
      if (idx < 0 || idx >= rows.size()) continue;
      if (!rows[idx].description.trimmed().isEmpty()) continue;
      if (!rows[idx].pointerBase) continue;
      both.append(texts[i]);
    }
    if (both.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无无备注且有指针行可导出"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出无备注且有指针行（D213 · F-05∩F-07 子集）"),
        QStringLiteral("novuslab-undescribed-pointer.txt"), QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写入无备注且有指针行文件"));
      return;
    }
    QTextStream out(&f);
    for (const QString& row : both) out << row << '\n';
    bottom_->appendLog(QStringLiteral("AddressTable：已导出无备注且有指针行 %1 → %2（D213 ★B）")
                           .arg(both.size())
                           .arg(path));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyUnfrozenNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (rows[i].frozen) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无未冻且无指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制未冻且无指针址 %1 行（D195 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::copyFrozenNonPointerAddressesRequested, this, [this]() {
    QStringList lines;
    const auto rows = addressTable_->rows();
    for (int i = 0; i < rows.size(); ++i) {
      if (!rows[i].frozen) continue;
      if (rows[i].pointerBase) continue;
      const quint64 addr = addressTable_->effectiveAddress(i);
      if (addr == 0) continue;
      lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
    }
    if (lines.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无冻且无指针址可复制"));
      return;
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制冻且无指针址 %1 行（D196 ★B）").arg(lines.size()));
    bottom_->setProblem(QString());
  });
  connect(scanPage_, &ScanModePage::pasteAddressesRequested, this, [this]() {
    const QString clip = QApplication::clipboard()->text();
    if (clip.trimmed().isEmpty()) {
      bottom_->setProblem(QStringLiteral("剪贴板为空"));
      return;
    }
    int okN = 0;
    int failN = 0;
    const QStringList lines = clip.split(QRegularExpression(QStringLiteral("[\\r\\n,;\\s]+")),
                                         Qt::SkipEmptyParts);
    for (QString t : lines) {
      t = t.trimmed();
      if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
      bool ok = false;
      const quint64 addr = t.toULongLong(&ok, 16);
      if (!ok || addr == 0) {
        ++failN;
        continue;
      }
      addressTable_->addRow(addr, 0, /*sizeBytes=*/4);
      ++okN;
    }
    if (okN == 0) {
      bottom_->setProblem(QStringLiteral("未解析到有效 0x 址"));
      return;
    }
    bottom_->appendLog(
        QStringLiteral("AddressTable：粘贴入表 成功 %1 / 跳过 %2（D110 ★B）").arg(okN).arg(failN));
    bottom_->setProblem(QString());
  });
  connect(debugPage_, &DebugModePage::memoryMapRequested, this, [this]() {
    showMapDumpWorkspace(0);
  });
  connect(debugPage_, &DebugModePage::memoryDumpRequested, this, [this]() {
    if (!isDebugging() && !isAttached()) {
      bottom_->setProblem(QStringLiteral("请先附加/调试"));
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
      if (!ok || addr == 0) {
        bottom_->setProblem(QStringLiteral("无效地址"));
        return;
      }
    }
    showMapDumpWorkspace(addr);
  });
  connect(debugPage_, &DebugModePage::stackDumpRequested, this, [this]() {
    if (!isDebugging()) {
      bottom_->setProblem(QStringLiteral("请先进入调试"));
      return;
    }
    showMapDumpWorkspace(debugBackend_->currentCsp());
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
    // D87 ★B：打开 W-02 Path 面板；开录映射 Lab Trace（有意差异）
    const int shown = wc_path_ui_show(reinterpret_cast<void*>(winId()));
    if (!shown) {
      bottom_->setProblem(QStringLiteral("Path 面板未能显示"));
      return;
    }
    bottom_->appendLog(
        QStringLiteral("Path：面板已开 · 开录→Lab Trace 文本（非 .trace64）；灌步请手步/继续"));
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

void MainWindow::showMapDumpWorkspace(quint64 initialDumpAddr) {
  if (!isDebugging() && !isAttached()) {
    bottom_->setProblem(QStringLiteral("请先附加/调试"));
    return;
  }

  const QStringList allRows = isDebugging() ? debugBackend_->buildMemoryMapRows()
                                            : addressTable_->buildMemoryMapRows();

  auto parseRowBase = [](const QString& row, quint64* out) -> bool {
    if (!out) return false;
    QString t = row.trimmed().section(QLatin1Char(' '), 0, 0);
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
    bool ok = false;
    const quint64 addr = t.toULongLong(&ok, 16);
    if (!ok || addr == 0) return false;
    *out = addr;
    return true;
  };

  QDialog dlg(this);
  dlg.setWindowTitle(QStringLiteral("Memory Map + Dump（FB-MapDump · N-08/N-16）"));
  dlg.resize(1100, 640);
  auto* root = new QVBoxLayout(&dlg);
  root->addWidget(new QLabel(
      QStringLiteral("左：分区列表（单击/双击 → 右 Dump）。非整页糊文本。"), &dlg));

  auto* split = new QSplitter(Qt::Horizontal, &dlg);

  auto* left = new QWidget(split);
  auto* leftLay = new QVBoxLayout(left);
  leftLay->setContentsMargins(0, 0, 0, 0);
  auto* filter = new QLineEdit(left);
  filter->setPlaceholderText(QStringLiteral("过滤分区（子串）"));
  filter->setClearButtonEnabled(true);
  leftLay->addWidget(filter);
  auto* mapList = new QListWidget(left);
  leftLay->addWidget(mapList, 1);

  auto* right = new QWidget(split);
  auto* rightLay = new QVBoxLayout(right);
  rightLay->setContentsMargins(0, 0, 0, 0);
  auto* addrRow = new QHBoxLayout();
  auto* addrEdit = new QLineEdit(right);
  addrEdit->setPlaceholderText(QStringLiteral("Dump 基址 0x…"));
  auto* goBtn = new QPushButton(QStringLiteral("跳转"), right);
  auto* cipBtn = new QPushButton(QStringLiteral("CIP"), right);
  cipBtn->setEnabled(isDebugging());
  cipBtn->setToolTip(QStringLiteral("调试中回到当前 CIP"));
  addrRow->addWidget(addrEdit, 1);
  addrRow->addWidget(goBtn);
  addrRow->addWidget(cipBtn);
  rightLay->addLayout(addrRow);
  auto* dumpText = new QPlainTextEdit(right);
  dumpText->setReadOnly(true);
  dumpText->setFont(QFont(QStringLiteral("Consolas"), 10));
  rightLay->addWidget(dumpText, 1);
  auto* dumpBtns = new QHBoxLayout();
  auto* refreshBtn = new QPushButton(QStringLiteral("刷新"), right);
  auto* writeBtn = new QPushButton(QStringLiteral("写字节…"), right);
  writeBtn->setEnabled(isDebugging());
  writeBtn->setToolTip(QStringLiteral("D96：仅调试中可写 · MemoryWriteSafe"));
  auto* copyDumpBtn = new QPushButton(QStringLiteral("复制 Dump"), right);
  dumpBtns->addWidget(refreshBtn);
  dumpBtns->addWidget(writeBtn);
  dumpBtns->addWidget(copyDumpBtn);
  dumpBtns->addStretch(1);
  rightLay->addLayout(dumpBtns);

  split->addWidget(left);
  split->addWidget(right);
  split->setStretchFactor(0, 2);
  split->setStretchFactor(1, 3);
  root->addWidget(split, 1);

  auto* closeBox = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
  connect(closeBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  connect(closeBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  closeBox->button(QDialogButtonBox::Close)->setText(QStringLiteral("关闭"));
  // Close button emits rejected in some styles; also wire clicked
  connect(closeBox->button(QDialogButtonBox::Close), &QPushButton::clicked, &dlg, &QDialog::accept);
  root->addWidget(closeBox);

  auto refillMap = [mapList, allRows](const QString& needle) {
    mapList->clear();
    const QString n = needle.trimmed();
    for (const QString& row : allRows) {
      if (n.isEmpty() || row.contains(n, Qt::CaseInsensitive)) mapList->addItem(row);
    }
    if (mapList->count() == 0)
      mapList->addItem(QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allRows.size()));
  };
  refillMap(QString());
  connect(filter, &QLineEdit::textChanged, &dlg, [refillMap](const QString& t) { refillMap(t); });

  // dumpBase 用堆上共享，便于写字节刷新
  auto* dumpBase = new quint64(0);
  auto fillDump = [this, dumpText, addrEdit, dumpBase](quint64 addr) {
    if (addr == 0) {
      dumpText->setPlainText(QStringLiteral("（无有效地址）"));
      return;
    }
    *dumpBase = addr;
    addrEdit->setText(QStringLiteral("0x%1").arg(addr, 0, 16));
    if (isDebugging())
      dumpText->setPlainText(debugBackend_->buildMemoryDump(addr, 256));
    else
      dumpText->setPlainText(addressTable_->buildAttachedHexDump(addr, 256));
  };

  auto dumpFromItem = [parseRowBase, fillDump](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = 0;
    if (!parseRowBase(item->text(), &addr)) return;
    fillDump(addr);
  };

  connect(mapList, &QListWidget::currentItemChanged, &dlg,
          [dumpFromItem](QListWidgetItem* cur, QListWidgetItem*) { dumpFromItem(cur); });
  connect(mapList, &QListWidget::itemDoubleClicked, &dlg, [dumpFromItem](QListWidgetItem* item) {
    dumpFromItem(item);
  });

  mapList->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(mapList, &QWidget::customContextMenuRequested, &dlg,
          [this, mapList, parseRowBase, fillDump](const QPoint& pos) {
            auto* item = mapList->itemAt(pos);
            if (!item) return;
            quint64 addr = 0;
            if (!parseRowBase(item->text(), &addr)) return;
            QMenu menu(mapList);
            auto* dumpHere = menu.addAction(QStringLiteral("在此 Dump"));
            auto* copyBase = menu.addAction(QStringLiteral("复制基址"));
            QAction* chosen = menu.exec(mapList->viewport()->mapToGlobal(pos));
            if (!chosen) return;
            if (chosen == dumpHere)
              fillDump(addr);
            else if (chosen == copyBase)
              QApplication::clipboard()->setText(QStringLiteral("0x%1").arg(addr, 0, 16));
          });

  connect(goBtn, &QPushButton::clicked, &dlg, [this, addrEdit, fillDump]() {
    QString s = addrEdit->text().trimmed();
    if (s.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) s = s.mid(2);
    bool ok = false;
    const quint64 addr = s.toULongLong(&ok, 16);
    if (!ok || addr == 0) {
      bottom_->setProblem(QStringLiteral("无效 Dump 地址"));
      return;
    }
    bottom_->setProblem(QString());
    fillDump(addr);
  });
  connect(cipBtn, &QPushButton::clicked, &dlg, [this, fillDump]() {
    if (!isDebugging()) return;
    const quint64 cip = debugBackend_->currentCip();
    if (cip == 0) {
      bottom_->setProblem(QStringLiteral("无 CIP"));
      return;
    }
    fillDump(cip);
  });
  connect(refreshBtn, &QPushButton::clicked, &dlg, [fillDump, dumpBase]() { fillDump(*dumpBase); });
  connect(copyDumpBtn, &QPushButton::clicked, &dlg, [dumpText]() {
    QApplication::clipboard()->setText(dumpText->toPlainText());
  });
  connect(writeBtn, &QPushButton::clicked, this, [this, dumpText, dumpBase, fillDump]() {
    if (!isDebugging() || *dumpBase == 0) return;
    bool ok = false;
    const QString hexText = QInputDialog::getText(
        this, QStringLiteral("Dump 写字节"),
        QStringLiteral("写入 0x%1 · hex 字节（空格可选）").arg(*dumpBase, 0, 16),
        QLineEdit::Normal, QStringLiteral("90"), &ok);
    if (!ok) return;
    QString s = hexText.trimmed();
    s.remove(QLatin1Char(' '));
    s.remove(QLatin1Char(','));
    s.remove(QStringLiteral("0x"), Qt::CaseInsensitive);
    if (s.isEmpty() || (s.size() % 2) != 0) {
      bottom_->setProblem(QStringLiteral("hex 须为偶数位（如 90 或 9090C3）"));
      return;
    }
    QByteArray data;
    data.reserve(s.size() / 2);
    for (int i = 0; i + 1 < s.size(); i += 2) {
      bool bOk = false;
      const int v = s.mid(i, 2).toInt(&bOk, 16);
      if (!bOk) {
        bottom_->setProblem(QStringLiteral("无效 hex：%1").arg(s.mid(i, 2)));
        return;
      }
      data.append(static_cast<char>(v & 0xFF));
    }
    QString err;
    if (!debugBackend_->writeMemoryBytes(*dumpBase, data, &err)) {
      bottom_->setProblem(err);
      return;
    }
    bottom_->setProblem(QString());
    fillDump(*dumpBase);
    Q_UNUSED(dumpText);
  });

  // 初始 Dump
  quint64 start = initialDumpAddr;
  if (start == 0 && isDebugging()) start = debugBackend_->currentCip();
  if (start == 0 && mapList->count() > 0) {
    quint64 first = 0;
    if (parseRowBase(mapList->item(0)->text(), &first)) start = first;
  }
  if (start != 0) fillDump(start);

  dlg.exec();
  delete dumpBase;
}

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
  scanWorker_->startExactScan(session_->pid(), value, widthIndex, firstMode,
                              scanPage_->floatRounded(), scanPage_->floatDigits());
}

void MainWindow::onNextScan(const QString& value, int widthIndex, int nextMode) {
  if (!isAttached()) {
    bottom_->setProblem(QStringLiteral("请先附加进程"));
    return;
  }
  bottom_->setProblem(QString());
  scanWorker_->startNextScan(session_->pid(), value, widthIndex, nextMode,
                             scanPage_->floatRounded(), scanPage_->floatDigits());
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

void MainWindow::onExportLog() {
  const QString path = QFileDialog::getSaveFileName(
      this, QStringLiteral("导出日志（D95 · N-06 子集）"), QStringLiteral("novuslab-log.txt"),
      QStringLiteral("Text (*.txt)"));
  if (path.isEmpty()) return;
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
    bottom_->setProblem(QStringLiteral("无法写入日志文件"));
    return;
  }
  QTextStream out(&f);
  out << bottom_->logPlainText();
  bottom_->appendLog(QStringLiteral("日志：已导出 %1").arg(path));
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
