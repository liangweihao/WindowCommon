#include "pages/DebugModePage.h"

#include "backend/DebugBackendClient.h"

#include <QAbstractItemView>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QColor>
#include <QEvent>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QTabBar>
#include <QSignalBlocker>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QColor>
#include <QBrush>
#include <QListWidgetItem>
#include <QMenu>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QStringList>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QToolButton>
#include <QVariant>
#include <QSettings>
#include <QFile>
#include <QFileDialog>
#include <QTextStream>
#include <QApplication>
#include <QClipboard>
#include <QVBoxLayout>
#include <QHash>
#include <QVector>

DebugModePage::DebugModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);

  banner_ = new QWidget(this);
  auto* bannerLayout = new QHBoxLayout(banner_);
  bannerLayout->addWidget(
      new QLabel(QStringLiteral("先附加进程后再使用调试面（D18 同类提示）。"), banner_));
  root->addWidget(banner_);

  auto* body = new QHBoxLayout();

  auto* left = new QVBoxLayout();
  enterDebugBtn_ = new QPushButton(QStringLiteral("进入调试"), this);
  enterDebugBtn_->setEnabled(false);
  connect(enterDebugBtn_, &QPushButton::clicked, this, &DebugModePage::enterDebugRequested);
  // FB-Chrome：进入调试进顶栏「调试」菜单，不占左栏高度

  left->addWidget(new QLabel(QStringLiteral("模块（D67/D100/D106 · 【NovusDbg】N-09 子集）"), this));
  moduleFilterEdit_ = new QLineEdit(this);
  moduleFilterEdit_->setPlaceholderText(QStringLiteral("过滤模块（D106 · N-09 子集 · 子串）"));
  moduleFilterEdit_->setClearButtonEnabled(true);
  connect(moduleFilterEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
    applyModuleFilter();
  });
  left->addWidget(moduleFilterEdit_);
  modules_ = new QListWidget(this);
  modules_->addItem(QStringLiteral("（进入调试并停住后列出）"));
  modules_->setToolTip(QStringLiteral("D100 ★A：双击模块 → 导出表（PE Export）"));
  connect(modules_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 base = 0;
    if (!parseHexAddr(item->text().section(QLatin1Char(' '), 0, 0), &base) || base == 0) return;
    emit moduleExportsRequested(base);
  });
  left->addWidget(modules_, 1);
  auto* expRow = new QHBoxLayout();
  auto* expBtn = new QPushButton(QStringLiteral("导出表"), this);
  expBtn->setToolTip(QStringLiteral("D100 ★A：当前选中模块的命名导出"));
  connect(expBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = modules_->currentItem();
    if (!item) return;
    quint64 base = 0;
    if (!parseHexAddr(item->text().section(QLatin1Char(' '), 0, 0), &base) || base == 0) return;
    emit moduleExportsRequested(base);
  });
  auto* exportModsBtn = new QPushButton(QStringLiteral("导出模块"), this);
  exportModsBtn->setToolTip(QStringLiteral("D111 ★A：【NovusDbg】N-09 子集 · 模块列表 → txt"));
  connect(exportModsBtn, &QPushButton::clicked, this, [this]() { emit exportModulesRequested(); });
  auto* copyModsBtn = new QPushButton(QStringLiteral("复制模块"), this);
  copyModsBtn->setToolTip(QStringLiteral("D128 ★A：【NovusDbg】N-09 子集 · 模块列表 → 剪贴板"));
  connect(copyModsBtn, &QPushButton::clicked, this, [this]() { emit copyModulesRequested(); });
  auto* copyExportsBtn = new QPushButton(QStringLiteral("复制导出表"), this);
  copyExportsBtn->setToolTip(QStringLiteral("D136 ★A：【NovusDbg】N-09 子集 · 选中模块 PE 导出 → 剪贴板"));
  connect(copyExportsBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = modules_->currentItem();
    if (!item) return;
    quint64 base = 0;
    if (!parseHexAddr(item->text().section(QLatin1Char(' '), 0, 0), &base) || base == 0) return;
    emit copyModuleExportsRequested(base);
  });
  auto* gotoBaseBtn = new QPushButton(QStringLiteral("跟到基址"), this);
  gotoBaseBtn->setToolTip(QStringLiteral("FB-Module-Goto：反汇跳到模块基址"));
  connect(gotoBaseBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = modules_->currentItem();
    if (!item) return;
    quint64 base = 0;
    if (!parseHexAddr(item->text().section(QLatin1Char(' '), 0, 0), &base) || base == 0) return;
    emit moduleGotoBaseRequested(base);
  });
  auto* dumpBaseBtn = new QPushButton(QStringLiteral("Dump基址"), this);
  dumpBaseBtn->setToolTip(QStringLiteral("R-871：MapDump 工作台跟模块基址"));
  connect(dumpBaseBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = modules_->currentItem();
    if (!item) {
      emit moduleDumpBaseRequested(0);
      return;
    }
    quint64 base = 0;
    if (!parseHexAddr(item->text().section(QLatin1Char(' '), 0, 0), &base) || base == 0) {
      emit moduleDumpBaseRequested(0);
      return;
    }
    emit moduleDumpBaseRequested(base);
  });
  expRow->addWidget(expBtn);
  expRow->addWidget(gotoBaseBtn);
  expRow->addWidget(dumpBaseBtn);
  expRow->addWidget(exportModsBtn);
  expRow->addWidget(copyModsBtn);
  expRow->addWidget(copyExportsBtn);
  moduleCmdRow_ = new QWidget(this);
  moduleCmdRow_->setLayout(expRow);
  left->addWidget(moduleCmdRow_);
  setupSymbolSourcePanel(left);
  setupLdrPanel(left);
  setupTracePanel(left);
  setupThrPanels(left);
  setupHndPanels(left);
  setupMemPanel(left);

  left->addWidget(new QLabel(QStringLiteral("线程（D67/D72/D108 · 双击切换）"), this));
  threadFilterEdit_ = new QLineEdit(this);
  threadFilterEdit_->setPlaceholderText(QStringLiteral("过滤线程（D108 · N-11 子集 · 子串）"));
  threadFilterEdit_->setClearButtonEnabled(true);
  connect(threadFilterEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
    applyThreadFilter();
  });
  left->addWidget(threadFilterEdit_);
  threads_ = new QListWidget(this);
  threads_->addItem(QStringLiteral("（进入调试并停住后列出）"));
  threads_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  threads_->setToolTip(
      QStringLiteral("D72/R-561：双击 TID 切视图；多选后挂起/恢复（N-11）"));
  auto parseTid = [](const QListWidgetItem* item, quint32* out) -> bool {
    if (!item || !out) return false;
    const quint32 fromRole = item->data(Qt::UserRole).toUInt();
    if (fromRole != 0) {
      *out = fromRole;
      return true;
    }
    const QString t = item->text();
    const int idx = t.indexOf(QStringLiteral("TID="));
    if (idx < 0) return false;
    bool ok = false;
    const quint32 tid = t.mid(idx + 4).section(QLatin1Char(' '), 0, 0).toUInt(&ok);
    if (!ok || tid == 0) return false;
    *out = tid;
    return true;
  };
  auto collectSelectedTids = [this, parseTid]() -> QVector<quint32> {
    QVector<quint32> tids;
    if (!threads_) return tids;
    const auto items = threads_->selectedItems();
    for (const QListWidgetItem* item : items) {
      quint32 tid = 0;
      if (!parseTid(item, &tid)) continue;
      if (!tids.contains(tid)) tids.append(tid);
    }
    if (tids.isEmpty()) {
      const auto* cur = threads_->currentItem();
      quint32 tid = 0;
      if (cur && parseTid(cur, &tid)) tids.append(tid);
    }
    return tids;
  };
  connect(threads_, &QListWidget::itemDoubleClicked, this, [this, parseTid](QListWidgetItem* item) {
    if (!item) return;
    quint32 tid = 0;
    if (!parseTid(item, &tid)) return;
    emit threadSelected(tid);
  });
  left->addWidget(threads_, 1);
  auto* thrRow = new QHBoxLayout();
  auto* susBtn = new QPushButton(QStringLiteral("挂起线程"), this);
  susBtn->setToolTip(
      QStringLiteral("R-562：对选中 TID 批量 SuspendThread（拒绝挂起 engine）"));
  connect(susBtn, &QPushButton::clicked, this, [this, collectSelectedTids]() {
    const QVector<quint32> tids = collectSelectedTids();
    if (tids.isEmpty()) {
      emit threadSuspendSelectionEmpty();
      return;
    }
    emit threadSuspendSelectedRequested(tids);
  });
  auto* resBtn = new QPushButton(QStringLiteral("恢复线程"), this);
  resBtn->setToolTip(QStringLiteral("R-563：对选中 TID 批量 ResumeThread"));
  connect(resBtn, &QPushButton::clicked, this, [this, collectSelectedTids]() {
    const QVector<quint32> tids = collectSelectedTids();
    if (tids.isEmpty()) {
      emit threadResumeSelectionEmpty();
      return;
    }
    emit threadResumeSelectedRequested(tids);
  });
  thrRow->addWidget(susBtn);
  thrRow->addWidget(resBtn);
  auto* susAllBtn = new QPushButton(QStringLiteral("挂起全部非引擎"), this);
  susAllBtn->setToolTip(QStringLiteral("R-701：本 pid 全部线程 Suspend，跳过 engine"));
  connect(susAllBtn, &QPushButton::clicked, this,
          [this]() { emit threadSuspendAllNonEngineRequested(); });
  auto* resAllBtn = new QPushButton(QStringLiteral("恢复全部非引擎"), this);
  resAllBtn->setToolTip(QStringLiteral("R-704：本 pid 全部非引擎 Resume"));
  connect(resAllBtn, &QPushButton::clicked, this,
          [this]() { emit threadResumeAllNonEngineRequested(); });
  thrRow->addWidget(susAllBtn);
  thrRow->addWidget(resAllBtn);
  auto* prioBtn = new QPushButton(QStringLiteral("设优先级"), this);
  prioBtn->setToolTip(QStringLiteral("R-641：对选中 TID SetThreadPriority（闸停可写）"));
  {
    auto* menu = new QMenu(prioBtn);
    struct PrioItem {
      const char* label;
      int value;
    };
    // THREAD_PRIORITY_* 数值（避免 UI 直接依赖 windows.h）
    const PrioItem items[] = {
        {"Idle", -15},
        {"Lowest", -2},
        {"BelowNormal", -1},
        {"Normal", 0},
        {"AboveNormal", 1},
        {"Highest", 2},
        {"TimeCritical", 15},
    };
    for (const auto& it : items) {
      QAction* act = menu->addAction(QString::fromUtf8(it.label));
      const int prio = it.value;
      connect(act, &QAction::triggered, this, [this, collectSelectedTids, prio]() {
        const QVector<quint32> tids = collectSelectedTids();
        if (tids.isEmpty()) {
          emit threadSetPrioritySelectionEmpty();
          return;
        }
        emit threadSetPriorityRequested(tids, prio);
      });
    }
    prioBtn->setMenu(menu);
  }
  thrRow->addWidget(prioBtn);
  auto* exportThrBtn = new QPushButton(QStringLiteral("导出线程"), this);
  exportThrBtn->setToolTip(QStringLiteral("D114 ★A：【NovusDbg】N-11 子集 · 线程列表 → txt"));
  connect(exportThrBtn, &QPushButton::clicked, this, [this]() { emit exportThreadsRequested(); });
  thrRow->addWidget(exportThrBtn);
  auto* copyThrBtn = new QPushButton(QStringLiteral("复制线程"), this);
  copyThrBtn->setToolTip(QStringLiteral("D129 ★A：【NovusDbg】N-11 子集 · 线程列表 → 剪贴板"));
  connect(copyThrBtn, &QPushButton::clicked, this, [this]() { emit copyThreadsRequested(); });
  thrRow->addWidget(copyThrBtn);
  threadCmdRow_ = new QWidget(this);
  threadCmdRow_->setLayout(thrRow);
  left->addWidget(threadCmdRow_);

  left->addWidget(new QLabel(QStringLiteral("断点（【NovusDbg】Soft / HW / 条件）"), this));
  bpFilterEdit_ = new QLineEdit(this);
  bpFilterEdit_->setPlaceholderText(QStringLiteral("过滤断点（D104 · N-27 子集 · 子串）"));
  bpFilterEdit_->setClearButtonEnabled(true);
  connect(bpFilterEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
    applyBreakpointFilter();
  });
  left->addWidget(bpFilterEdit_);
  auto* bpFilterGrid = new QGridLayout();
  bpFilterGrid->setContentsMargins(0, 0, 0, 0);
  bpFilterGrid->setHorizontalSpacing(6);
  bpFilterGrid->setVerticalSpacing(2);
  bpCondOnlyBox_ = new QCheckBox(QStringLiteral("仅有条件"), this);
  bpCondOnlyBox_->setToolTip(QStringLiteral("D144 ★A：【NovusDbg】N-27 子集 · 只显示带 breakCondition 行"));
  connect(bpCondOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpUncondOnlyBox_ = new QCheckBox(QStringLiteral("仅无条件"), this);
  bpUncondOnlyBox_->setToolTip(QStringLiteral("D154 ★A：【NovusDbg】N-27 子集 · 只显示无 breakCondition 行"));
  connect(bpUncondOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpHitsOnlyBox_ = new QCheckBox(QStringLiteral("仅有 hits"), this);
  bpHitsOnlyBox_->setChecked(false);
  bpHitsOnlyBox_->setToolTip(QStringLiteral("R-921：只显示 hits=N（>0）行；与其它勾选 AND"));
  connect(bpHitsOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpDisabledOnlyBox_ = new QCheckBox(QStringLiteral("仅禁用"), this);
  bpDisabledOnlyBox_->setChecked(false);
  bpDisabledOnlyBox_->setToolTip(QStringLiteral("R-981：只显示 [禁用] 行；与其它勾选 AND"));
  connect(bpDisabledOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpEnabledOnlyBox_ = new QCheckBox(QStringLiteral("仅启用"), this);
  bpEnabledOnlyBox_->setChecked(false);
  bpEnabledOnlyBox_->setToolTip(QStringLiteral("R-1061：只显示非 [禁用] 行；与其它勾选 AND"));
  connect(bpEnabledOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpCondErrOnlyBox_ = new QCheckBox(QStringLiteral("仅条件错"), this);
  bpCondErrOnlyBox_->setChecked(false);
  bpCondErrOnlyBox_->setToolTip(QStringLiteral("R-1191：只显示 [条件错] 行；与其它勾选 AND"));
  connect(bpCondErrOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpSoftOnlyBox_ = new QCheckBox(QStringLiteral("仅 Soft"), this);
  bpSoftOnlyBox_->setToolTip(QStringLiteral("D146 ★A：【NovusDbg】N-27 子集 · 只显示 Soft 前缀行"));
  connect(bpSoftOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpHwOnlyBox_ = new QCheckBox(QStringLiteral("仅 HW"), this);
  bpHwOnlyBox_->setToolTip(QStringLiteral("D148 ★A：【NovusDbg】N-27 子集 · 只显示 HW/HW-W 前缀行"));
  connect(bpHwOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpMemOnlyBox_ = new QCheckBox(QStringLiteral("仅 Mem"), this);
  bpMemOnlyBox_->setToolTip(QStringLiteral("D150 ★A：【NovusDbg】N-27 子集 · 只显示 Mem-* 前缀行"));
  connect(bpMemOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyBreakpointFilter(); });
  bpFilterGrid->addWidget(bpCondOnlyBox_, 0, 0);
  bpFilterGrid->addWidget(bpUncondOnlyBox_, 0, 1);
  bpFilterGrid->addWidget(bpHitsOnlyBox_, 0, 2);
  bpFilterGrid->addWidget(bpDisabledOnlyBox_, 0, 3);
  bpFilterGrid->addWidget(bpEnabledOnlyBox_, 0, 4);
  bpFilterGrid->addWidget(bpCondErrOnlyBox_, 1, 0);
  bpFilterGrid->addWidget(bpSoftOnlyBox_, 1, 1);
  bpFilterGrid->addWidget(bpHwOnlyBox_, 1, 2);
  bpFilterGrid->addWidget(bpMemOnlyBox_, 1, 3);
  left->addLayout(bpFilterGrid);
  bpSoftOnlyBox_->setVisible(false);
  bpHwOnlyBox_->setVisible(false);
  bpMemOnlyBox_->setVisible(false);
  bpKindTabs_ = new QTabBar(this);
  bpKindTabs_->addTab(QStringLiteral("全部"));
  bpKindTabs_->addTab(QStringLiteral("Soft"));
  bpKindTabs_->addTab(QStringLiteral("HW"));
  bpKindTabs_->addTab(QStringLiteral("Mem"));
  bpKindTabs_->addTab(QStringLiteral("日志"));
  bpKindTabs_->setExpanding(false);
  bpKindTabs_->setToolTip(QStringLiteral("Soft / HW / Mem / 日志 分栏"));
  bpLogOnlyBox_ = new QCheckBox(QStringLiteral("仅日志"), this);
  bpLogOnlyBox_->setVisible(false);
  connect(bpKindTabs_, &QTabBar::currentChanged, this, [this](int i) {
    if (!bpSoftOnlyBox_ || !bpHwOnlyBox_ || !bpMemOnlyBox_ || !bpLogOnlyBox_) return;
    const QSignalBlocker b1(bpSoftOnlyBox_);
    const QSignalBlocker b2(bpHwOnlyBox_);
    const QSignalBlocker b3(bpMemOnlyBox_);
    const QSignalBlocker b4(bpLogOnlyBox_);
    bpSoftOnlyBox_->setChecked(i == 1);
    bpHwOnlyBox_->setChecked(i == 2);
    bpMemOnlyBox_->setChecked(i == 3);
    bpLogOnlyBox_->setChecked(i == 4);
    applyBreakpointFilter();
  });
  left->addWidget(bpKindTabs_);
  breakpoints_ = new QListWidget(this);
  breakpoints_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  breakpoints_->setEditTriggers(QAbstractItemView::EditKeyPressed |
                                QAbstractItemView::SelectedClicked);
  connect(breakpoints_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item || !bpUiEnabled_) return;
    breakpoints_->editItem(item);
  });
  connect(breakpoints_, &QListWidget::itemChanged, this, [this](QListWidgetItem* item) {
    if (bpRowsUpdating_ || !item || !bpUiEnabled_) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (addr == 0 && !parseAddrFromBpRow(item->text(), &addr)) return;
    QString expr;
    const QString row = item->text();
    const int sep = row.lastIndexOf(QStringLiteral("  ·  "));
    if (sep >= 0) {
      expr = row.mid(sep + 4).trimmed();
      if (expr.startsWith(QStringLiteral("hits="))) expr.clear();
    }
    emit breakpointConditionRequested(addr, expr);
  });
  breakpoints_->addItem(QStringLiteral("（进入调试后：双击就地编辑条件；或「设条件…」）"));
  left->addWidget(breakpoints_, 1);
  bpHitSummary_ = new QLabel(QStringLiteral("选中带 [日志] 的行后，这里显示命中次数"), this);
  bpHitSummary_->setWordWrap(true);
  left->addWidget(bpHitSummary_);
  bpHitBar_ = new QListWidget(this);
  bpHitBar_->setMaximumHeight(72);
  bpHitBar_->setSelectionMode(QAbstractItemView::SingleSelection);
  bpHitBar_->setToolTip(QStringLiteral("G-BP-BAR：每条日志断点的命中格子；点一行，上面的列表选中同一条"));
  bpHitBar_->addItem(QStringLiteral("没有日志断点"));
  left->addWidget(bpHitBar_);
  connect(bpHitBar_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
    if (!item || !breakpoints_ || bpRowsUpdating_) return;
    const quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (addr == 0) return;
    for (int i = 0; i < breakpoints_->count(); ++i) {
      auto* row = breakpoints_->item(i);
      if (!row) continue;
      if (row->data(Qt::UserRole).toULongLong() == addr) {
        breakpoints_->setCurrentItem(row);
        break;
      }
    }
  });
  connect(breakpoints_, &QListWidget::itemSelectionChanged, this, [this]() { refreshLogBpHitSummary(); });
  // FB-BP-Suite：主路径可见按钮；旧螺旋/复制导出进「归档工具」
  bpSuiteBar_ = new QWidget(this);
  auto* bpSuiteRow = new QHBoxLayout(bpSuiteBar_);
  bpSuiteRow->setContentsMargins(0, 0, 0, 0);
  bpSuiteRow->setSpacing(4);
  auto addBpSuiteBtn = [&](QPushButton* btn) {
    if (!btn) return;
    btn->setMaximumHeight(28);
    btn->setEnabled(false);
    bpSuiteRow->addWidget(btn);
  };

  auto* bpMenuRow = new QHBoxLayout();
  bpMenuRow->setContentsMargins(0, 0, 0, 0);
  bpMenuRow->setSpacing(4);
  auto makeBpMenu = [&](const QString& title) -> QMenu* {
    auto* tb = new QToolButton(this);
    tb->setText(title);
    tb->setPopupMode(QToolButton::InstantPopup);
    tb->setToolButtonStyle(Qt::ToolButtonTextOnly);
    tb->setMaximumHeight(26);
    QFont f = tb->font();
    if (f.pointSize() > 0) f.setPointSize(qMax(8, f.pointSize() - 1));
    tb->setFont(f);
    auto* menu = new QMenu(tb);
    tb->setMenu(menu);
    bpMenuRow->addWidget(tb);
    return menu;
  };
  QMenu* mBpArchive = makeBpMenu(QStringLiteral("归档工具 ▾"));
  bpArchiveMenu_ = mBpArchive;
  bpMenuRow->addStretch(1);
  auto addBpBtn = [&](QWidget* w) {
    auto* btn = qobject_cast<QPushButton*>(w);
    if (!btn) return;
    btn->hide();
    QAction* act = mBpArchive->addAction(btn->text());
    act->setToolTip(btn->toolTip());
    QObject::connect(act, &QAction::triggered, btn, &QPushButton::click);
  };

  auto* softHereBtn = new QPushButton(QStringLiteral("Soft@行"), this);
  softHereBtn->setToolTip(QStringLiteral("FB-BP：反汇当前行 → SoftBP（【NovusDbg】N-27）"));
  connect(softHereBtn, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!currentDisasmAddr(&addr) || addr == 0) return;
    emit breakpointAddressRequested(addr);
  });
  addBpSuiteBtn(softHereBtn);

  auto* logHereBtn = new QPushButton(QStringLiteral("日志@行"), this);
  logHereBtn->setToolTip(QStringLiteral("G-BP-LOG：反汇当前行 → 日志断点（命中写底栏，不闸停）"));
  connect(logHereBtn, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!currentDisasmAddr(&addr) || addr == 0) return;
    emit logBreakpointAddressRequested(addr);
  });
  addBpSuiteBtn(logHereBtn);

  auto* logMsgBtn = new QPushButton(QStringLiteral("写留言…"), this);
  logMsgBtn->setToolTip(QStringLiteral("G-BP-MSG：给选中的日志断点写一句话；留空则命中仍用默认行"));
  connect(logMsgBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_ ? breakpoints_->currentItem() : nullptr;
    if (!item || !item->text().contains(QStringLiteral("[日志]"))) {
      emit bottomNoticeRequested(QStringLiteral("请选中带 [日志] 的行"), QString());
      return;
    }
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) {
      emit bottomNoticeRequested(QStringLiteral("选中的不是日志断点"), QString());
      return;
    }
    emit logBreakpointMessageRequested(addr);
  });
  addBpSuiteBtn(logMsgBtn);

  auto* rememberMsgBtn = new QPushButton(QStringLiteral("记下这句话"), this);
  rememberMsgBtn->setToolTip(QStringLiteral("G-BP-REUSE：记下选中日志断点的留言，供另一条套用"));
  connect(rememberMsgBtn, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!selectedLogBreakpointAddr(&addr)) return;
    emit rememberLogBreakpointMessageRequested(addr);
  });
  addBpSuiteBtn(rememberMsgBtn);

  auto* applyMsgBtn = new QPushButton(QStringLiteral("套用记下的话"), this);
  applyMsgBtn->setToolTip(QStringLiteral("G-BP-REUSE：把记下的留言写到选中的日志断点"));
  connect(applyMsgBtn, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!selectedLogBreakpointAddr(&addr)) return;
    emit applyRememberedLogBreakpointMessageRequested(addr);
  });
  addBpSuiteBtn(applyMsgBtn);

  auto* clearLogHitsBtn = new QPushButton(QStringLiteral("清零次数"), this);
  clearLogHitsBtn->setToolTip(QStringLiteral("G-BP-ZERO：把选中日志断点的次数清成 0；留言还在"));
  connect(clearLogHitsBtn, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!selectedLogBreakpointAddr(&addr)) return;
    emit clearLogBreakpointHitsRequested(addr);
  });
  addBpSuiteBtn(clearLogHitsBtn);

  auto* softCipBtn = new QPushButton(QStringLiteral("Soft@CIP"), this);
  softCipBtn->setToolTip(QStringLiteral("FB-BP / D119：真 CIP → Soft"));
  connect(softCipBtn, &QPushButton::clicked, this, [this]() { emit softBpAtCipRequested(); });
  addBpSuiteBtn(softCipBtn);

  deleteBpBtn_ = new QPushButton(QStringLiteral("删选中"), this);
  deleteBpBtn_->setToolTip(QStringLiteral("FB-BP：删除选中断点"));
  connect(deleteBpBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr)) return;
    emit deleteBreakpointRequested(addr);
  });
  addBpSuiteBtn(deleteBpBtn_);

  auto* disableBpBtn = new QPushButton(QStringLiteral("禁用选中"), this);
  disableBpBtn->setToolTip(QStringLiteral("R-524/606：Soft/HW/Mem 卸引擎断留表 [禁用]"));
  connect(disableBpBtn, &QPushButton::clicked, this, [this]() {
    if (!breakpoints_) return;
    QVector<quint64> addrs;
    for (QListWidgetItem* item : breakpoints_->selectedItems()) {
      if (!item) continue;
      quint64 addr = 0;
      if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) continue;
      addrs.append(addr);
    }
    if (addrs.isEmpty()) return;
    emit setBreakpointsEnabledRequested(addrs, false);
  });
  addBpSuiteBtn(disableBpBtn);

  auto* enableBpBtn = new QPushButton(QStringLiteral("启用选中"), this);
  enableBpBtn->setToolTip(QStringLiteral("R-525/606：Soft/HW/Mem 重新挂断"));
  connect(enableBpBtn, &QPushButton::clicked, this, [this]() {
    if (!breakpoints_) return;
    QVector<quint64> addrs;
    for (QListWidgetItem* item : breakpoints_->selectedItems()) {
      if (!item) continue;
      quint64 addr = 0;
      if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) continue;
      addrs.append(addr);
    }
    if (addrs.isEmpty()) return;
    emit setBreakpointsEnabledRequested(addrs, true);
  });
  addBpSuiteBtn(enableBpBtn);

  auto* clearHitsBtn = new QPushButton(QStringLiteral("清 hits"), this);
  clearHitsBtn->setToolTip(QStringLiteral("R-851：清选中 Soft/HW/Mem 命中计数"));
  connect(clearHitsBtn, &QPushButton::clicked, this, [this]() {
    if (!breakpoints_) return;
    QVector<quint64> addrs;
    for (QListWidgetItem* item : breakpoints_->selectedItems()) {
      if (!item) continue;
      quint64 addr = 0;
      if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) continue;
      addrs.append(addr);
    }
    emit clearBreakpointHitsRequested(addrs);
  });
  addBpSuiteBtn(clearHitsBtn);

  clearAllBpBtn_ = new QPushButton(QStringLiteral("清空断点"), this);
  clearAllBpBtn_->setToolTip(QStringLiteral("FB-BP / D105：Soft/HW/Mem 全清"));
  connect(clearAllBpBtn_, &QPushButton::clicked, this, [this]() { emit clearAllBreakpointsRequested(); });
  addBpSuiteBtn(clearAllBpBtn_);
  auto* exportBpBtn = new QPushButton(QStringLiteral("导出断点"), this);
  exportBpBtn->setToolTip(QStringLiteral("D107 ★A：【NovusDbg】N-27 子集 · 列表 → txt"));
  connect(exportBpBtn, &QPushButton::clicked, this, [this]() { emit exportBreakpointsRequested(); });
  addBpBtn(exportBpBtn);
  auto* copyBpAddrBtn = new QPushButton(QStringLiteral("复制断点址"), this);
  copyBpAddrBtn->setToolTip(QStringLiteral("D122 ★A：【NovusDbg】N-27 子集 · Soft/HW/Mem 址 → 剪贴板"));
  connect(copyBpAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyBreakpointAddressesRequested(); });
  addBpBtn(copyBpAddrBtn);
  auto* copyBpListBtn = new QPushButton(QStringLiteral("复制断点列表"), this);
  copyBpListBtn->setToolTip(QStringLiteral("D135 ★A：【NovusDbg】N-27 子集 · 断点全文 → 剪贴板"));
  connect(copyBpListBtn, &QPushButton::clicked, this,
          [this]() { emit copyBreakpointListRequested(); });
  addBpBtn(copyBpListBtn);
  auto* copySoftBpBtn = new QPushButton(QStringLiteral("复制 Soft 断点"), this);
  copySoftBpBtn->setToolTip(QStringLiteral("D137 ★A：【NovusDbg】N-27 子集 · Soft · 行 → 剪贴板"));
  connect(copySoftBpBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftBreakpointsRequested(); });
  addBpBtn(copySoftBpBtn);
  auto* copyHwBpBtn = new QPushButton(QStringLiteral("复制 HW 断点"), this);
  copyHwBpBtn->setToolTip(QStringLiteral("D138 ★A：【NovusDbg】N-27 子集 · HW/HW-W 行 → 剪贴板"));
  connect(copyHwBpBtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsRequested(); });
  addBpBtn(copyHwBpBtn);
  auto* copyMemBpBtn = new QPushButton(QStringLiteral("复制 Mem 断点"), this);
  copyMemBpBtn->setToolTip(QStringLiteral("D139 ★A：【NovusDbg】N-27 子集 · Mem-* 行 → 剪贴板"));
  connect(copyMemBpBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemBreakpointsRequested(); });
  addBpBtn(copyMemBpBtn);
  auto* bpStatsBtn = new QPushButton(QStringLiteral("断点统计"), this);
  bpStatsBtn->setToolTip(QStringLiteral("D140 ★A：【NovusDbg】N-27 子集 · Soft/HW/Mem 计数"));
  connect(bpStatsBtn, &QPushButton::clicked, this, [this]() { emit breakpointStatsRequested(); });
  addBpBtn(bpStatsBtn);
  auto* copyCondBpBtn = new QPushButton(QStringLiteral("复制有条件断点"), this);
  copyCondBpBtn->setToolTip(QStringLiteral("D141 ★A：【NovusDbg】N-27 子集 · 带 breakCondition 行 → 剪贴板"));
  connect(copyCondBpBtn, &QPushButton::clicked, this,
          [this]() { emit copyConditionalBreakpointsRequested(); });
  addBpBtn(copyCondBpBtn);
  auto* condBpStatsBtn = new QPushButton(QStringLiteral("条件断点统计"), this);
  condBpStatsBtn->setToolTip(QStringLiteral("D142 ★A：【NovusDbg】N-27 子集 · 有/无条件计数"));
  connect(condBpStatsBtn, &QPushButton::clicked, this,
          [this]() { emit conditionalBreakpointStatsRequested(); });
  addBpBtn(condBpStatsBtn);
  auto* copyUncondBpBtn = new QPushButton(QStringLiteral("复制无条件断点"), this);
  copyUncondBpBtn->setToolTip(QStringLiteral("D143 ★A：【NovusDbg】N-27 子集 · 无 breakCondition 行 → 剪贴板"));
  connect(copyUncondBpBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnconditionalBreakpointsRequested(); });
  addBpBtn(copyUncondBpBtn);
  auto* exportSoftBpBtn = new QPushButton(QStringLiteral("导出 Soft 断点"), this);
  exportSoftBpBtn->setToolTip(QStringLiteral("D145 ★A：【NovusDbg】N-27 子集 · Soft 行 → txt"));
  connect(exportSoftBpBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftBreakpointsRequested(); });
  addBpBtn(exportSoftBpBtn);
  auto* exportHwBpBtn = new QPushButton(QStringLiteral("导出 HW 断点"), this);
  exportHwBpBtn->setToolTip(QStringLiteral("D147 ★A：【NovusDbg】N-27 子集 · HW/HW-W 行 → txt"));
  connect(exportHwBpBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwBreakpointsRequested(); });
  addBpBtn(exportHwBpBtn);
  auto* exportMemBpBtn = new QPushButton(QStringLiteral("导出 Mem 断点"), this);
  exportMemBpBtn->setToolTip(QStringLiteral("D149 ★A：【NovusDbg】N-27 子集 · Mem-* 行 → txt"));
  connect(exportMemBpBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemBreakpointsRequested(); });
  addBpBtn(exportMemBpBtn);
  auto* clearCondBtn = new QPushButton(QStringLiteral("清除全部条件"), this);
  clearCondBtn->setToolTip(QStringLiteral("D151 ★A：【NovusDbg】N-27 子集 · 确认后清全部 breakCondition"));
  connect(clearCondBtn, &QPushButton::clicked, this,
          [this]() { emit clearAllBreakpointConditionsRequested(); });
  addBpBtn(clearCondBtn);
  auto* exportUncondBpBtn = new QPushButton(QStringLiteral("导出无条件断点"), this);
  exportUncondBpBtn->setToolTip(QStringLiteral("D152 ★A：【NovusDbg】N-27 子集 · 无 breakCondition 行 → txt"));
  connect(exportUncondBpBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnconditionalBreakpointsRequested(); });
  addBpBtn(exportUncondBpBtn);
  auto* exportCondBpBtn = new QPushButton(QStringLiteral("导出有条件断点"), this);
  exportCondBpBtn->setToolTip(QStringLiteral("D153 ★A：【NovusDbg】N-27 子集 · 带 breakCondition 行 → txt"));
  connect(exportCondBpBtn, &QPushButton::clicked, this,
          [this]() { emit exportConditionalBreakpointsRequested(); });
  addBpBtn(exportCondBpBtn);
  auto* copySoftAddrBtn = new QPushButton(QStringLiteral("复制 Soft 断点址"), this);
  copySoftAddrBtn->setToolTip(QStringLiteral("D155 ★A：【NovusDbg】N-27 子集 · Soft 行首个 0x → 剪贴板"));
  connect(copySoftAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftBreakpointAddressesRequested(); });
  addBpBtn(copySoftAddrBtn);
  auto* copyHwAddrBtn = new QPushButton(QStringLiteral("复制 HW 断点址"), this);
  copyHwAddrBtn->setToolTip(QStringLiteral("D156 ★A：【NovusDbg】N-27 子集 · HW/HW-W 行首个 0x → 剪贴板"));
  connect(copyHwAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwBreakpointAddressesRequested(); });
  addBpBtn(copyHwAddrBtn);
  auto* copyMemAddrBtn = new QPushButton(QStringLiteral("复制 Mem 断点址"), this);
  copyMemAddrBtn->setToolTip(QStringLiteral("D157 ★A：【NovusDbg】N-27 子集 · Mem-* 行首个 0x → 剪贴板"));
  connect(copyMemAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemBreakpointAddressesRequested(); });
  addBpBtn(copyMemAddrBtn);
  auto* pasteSoftBtn = new QPushButton(QStringLiteral("粘贴 SoftBP"), this);
  pasteSoftBtn->setToolTip(QStringLiteral("D113 ★A：【NovusDbg】N-27 子集 · 剪贴板首个 0x → Soft"));
  connect(pasteSoftBtn, &QPushButton::clicked, this, [this]() { emit pasteSoftBreakpointRequested(); });
  addBpBtn(pasteSoftBtn);
  hwBpBtn_ = new QPushButton(QStringLiteral("HW执行"), this);
  hwBpBtn_->setToolTip(QStringLiteral("FB-BP / D58：反汇当前行 → EXECUTE HW（最多 4 槽）"));
  connect(hwBpBtn_, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!currentDisasmAddr(&addr)) return;
    emit hardwareBreakpointAddressRequested(addr);
  });
  addBpSuiteBtn(hwBpBtn_);
  hwWriteBpBtn_ = new QPushButton(QStringLiteral("HW写…"), this);
  hwWriteBpBtn_->setToolTip(QStringLiteral("FB-BP / D59/D63：WRITE + size 1/2/4/8"));
  connect(hwWriteBpBtn_, &QPushButton::clicked, this, [this]() {
    QString pref;
    quint64 cur = 0;
    if (currentDisasmAddr(&cur)) pref = QStringLiteral("0x%1").arg(cur, 0, 16);
    bool ok = false;
    const QString text = QInputDialog::getText(
        this, QStringLiteral("写硬件断点"),
        QStringLiteral("监视写入地址（hex，可带 0x）\n与执行型共 4 个 DR 槽"),
        QLineEdit::Normal, pref, &ok);
    if (!ok) return;
    quint64 addr = 0;
    if (!parseHexAddr(text.trimmed(), &addr) || addr == 0) return;
    const QStringList sizes = {QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("4"),
                               QStringLiteral("8")};
    bool okSz = false;
    const QString szText = QInputDialog::getItem(
        this, QStringLiteral("写硬件断点"), QStringLiteral("监视宽度（字节）"), sizes, 0, false,
        &okSz);
    if (!okSz) return;
    const quint32 sizeBytes = static_cast<quint32>(szText.toUInt());
    emit hardwareWriteBreakpointAddressRequested(addr, sizeBytes);
  });
  addBpSuiteBtn(hwWriteBpBtn_);
  memBpBtn_ = new QPushButton(QStringLiteral("Mem…"), this);
  memBpBtn_->setToolTip(QStringLiteral("FB-BP / D60/D62：Mem-W / Mem-R / Mem-X"));
  connect(memBpBtn_, &QPushButton::clicked, this, [this]() {
    const QStringList kinds = {QStringLiteral("写（Mem-W）"), QStringLiteral("读（Mem-R）"),
                               QStringLiteral("执行（Mem-X）")};
    bool okKind = false;
    const QString kindText = QInputDialog::getItem(
        this, QStringLiteral("内存断点"), QStringLiteral("类型"), kinds, 0, false, &okKind);
    if (!okKind) return;
    const int kind = kinds.indexOf(kindText);  // 0=W 1=R 2=X
    if (kind < 0) return;

    QString pref;
    quint64 cur = 0;
    if (currentDisasmAddr(&cur)) pref = QStringLiteral("0x%1").arg(cur, 0, 16);
    bool okAddr = false;
    const QString baseText = QInputDialog::getText(
        this, QStringLiteral("内存断点"), QStringLiteral("基址（hex）"), QLineEdit::Normal, pref,
        &okAddr);
    if (!okAddr) return;
    quint64 base = 0;
    if (!parseHexAddr(baseText.trimmed(), &base) || base == 0) return;
    bool okLen = false;
    const int len = QInputDialog::getInt(this, QStringLiteral("内存断点"),
                                         QStringLiteral("长度（字节）"), 0x1000, 1,
                                         16 * 1024 * 1024, 1, &okLen);
    if (!okLen) return;
    emit memoryBreakpointRequested(base, static_cast<quint64>(len), kind);
  });
  addBpSuiteBtn(memBpBtn_);
  condBpBtn_ = new QPushButton(QStringLiteral("设条件…"), this);
  condBpBtn_->setToolTip(QStringLiteral(
      "FB-BP：breakCondition（rax==0 / mem.dword(rsp)…）；空=清条件"));
  connect(condBpBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr)) return;
    QString current;
    const QString row = item->text();
    const int sep = row.lastIndexOf(QStringLiteral("·"));
    if (sep >= 0) {
      const QString after = row.mid(sep + 1).trimmed();
      if (!after.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("DR"), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("len="), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("sz="), Qt::CaseInsensitive))
        current = after;
    }
    bool ok = false;
    const QString expr = QInputDialog::getText(
        this, QStringLiteral("断点条件"),
        QStringLiteral("breakCondition @ 0x%1\n（空=无条件必停；Soft/HW/Mem）").arg(addr, 0, 16),
        QLineEdit::Normal, current, &ok);
    if (!ok) return;
    emit breakpointConditionRequested(addr, expr);
  });
  addBpSuiteBtn(condBpBtn_);
  pasteCondBtn_ = new QPushButton(QStringLiteral("粘贴条件"), this);
  pasteCondBtn_->setEnabled(false);
  pasteCondBtn_->setToolTip(QStringLiteral("D158 ★A：【NovusDbg】N-27 子集 · 剪贴板 → 选中断 breakCondition"));
  connect(pasteCondBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr)) return;
    emit pasteBreakpointConditionRequested(addr);
  });
  addBpBtn(pasteCondBtn_);
  auto* batchCondBtn = new QPushButton(QStringLiteral("批量应用条件…"), this);
  batchCondBtn->setToolTip(QStringLiteral("R-044：对多选断点写同一 breakCondition（空=清）"));
  connect(batchCondBtn, &QPushButton::clicked, this, [this]() {
    QVector<quint64> addrs;
    const auto items = breakpoints_ ? breakpoints_->selectedItems() : QList<QListWidgetItem*>();
    for (QListWidgetItem* it : items) {
      if (!it) continue;
      quint64 addr = it->data(Qt::UserRole).toULongLong();
      if (addr == 0) parseAddrFromBpRow(it->text(), &addr);
      if (addr != 0) addrs.push_back(addr);
    }
    if (addrs.isEmpty()) {
      const auto* cur = breakpoints_ ? breakpoints_->currentItem() : nullptr;
      if (cur) {
        quint64 addr = cur->data(Qt::UserRole).toULongLong();
        if (addr == 0) parseAddrFromBpRow(cur->text(), &addr);
        if (addr != 0) addrs.push_back(addr);
      }
    }
    if (addrs.isEmpty()) return;
    bool ok = false;
    const QString expr = QInputDialog::getText(
        this, QStringLiteral("批量应用条件"),
        QStringLiteral("写到选中 %1 个断点（空=清条件）").arg(addrs.size()),
        QLineEdit::Normal, QString(), &ok);
    if (!ok) return;
    emit batchBreakpointConditionRequested(addrs, expr);
  });
  addBpSuiteBtn(batchCondBtn);
  auto* importCondBtn = new QPushButton(QStringLiteral("导入条件…"), this);
  importCondBtn->setToolTip(
      QStringLiteral("R-048：txt 每行 0xADDR|expr 或导出行；无断点则先下 Soft"));
  connect(importCondBtn, &QPushButton::clicked, this,
          [this]() { emit importBreakpointConditionsRequested(); });
  addBpSuiteBtn(importCondBtn);
  auto* copySelCondBtn = new QPushButton(QStringLiteral("复制选中条件"), this);
  copySelCondBtn->setToolTip(QStringLiteral("D159 ★A：【NovusDbg】N-27 子集 · 选中断 breakCondition → 剪贴板"));
  connect(copySelCondBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) {
      emit copySelectedBreakpointConditionRequested(QString());
      return;
    }
    const QString row = item->text();
    if (!row.contains(QStringLiteral("  ·  "))) {
      emit copySelectedBreakpointConditionRequested(QString());
      return;
    }
    QString condition;
    const int sep = row.lastIndexOf(QStringLiteral("·"));
    if (sep >= 0) {
      const QString after = row.mid(sep + 1).trimmed();
      if (!after.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("DR"), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("len="), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("sz="), Qt::CaseInsensitive))
        condition = after;
    }
    emit copySelectedBreakpointConditionRequested(condition);
  });
  addBpBtn(copySelCondBtn);
  auto* clearSelCondBtn = new QPushButton(QStringLiteral("清除选中条件"), this);
  clearSelCondBtn->setToolTip(QStringLiteral("D161 ★A：【NovusDbg】N-27 子集 · 清选中断 breakCondition（断点保留）"));
  connect(clearSelCondBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) {
      emit clearSelectedBreakpointConditionRequested(0);
      return;
    }
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) {
      emit clearSelectedBreakpointConditionRequested(0);
      return;
    }
    emit clearSelectedBreakpointConditionRequested(addr);
  });
  addBpBtn(clearSelCondBtn);
  auto* gotoSelBpBtn = new QPushButton(QStringLiteral("跳转选中"), this);
  gotoSelBpBtn->setToolTip(QStringLiteral("FB-BP / D160：选中断 → 反汇视图（不改 CIP）"));
  connect(gotoSelBpBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) return;
    emit gotoDisasmRequested(addr);
  });
  addBpSuiteBtn(gotoSelBpBtn);
  bpSuiteRow->addStretch(1);
  auto* exportSoftAddrBtn = new QPushButton(QStringLiteral("导出 Soft 断点址"), this);
  exportSoftAddrBtn->setToolTip(QStringLiteral("D162 ★A：【NovusDbg】N-27 子集 · Soft 行首个 0x → txt"));
  connect(exportSoftAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftBreakpointAddressesRequested(); });
  addBpBtn(exportSoftAddrBtn);
  auto* exportHwAddrBtn = new QPushButton(QStringLiteral("导出 HW 断点址"), this);
  exportHwAddrBtn->setToolTip(QStringLiteral("D163 ★A：【NovusDbg】N-27 子集 · HW/HW-W 行首个 0x → txt"));
  connect(exportHwAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwBreakpointAddressesRequested(); });
  addBpBtn(exportHwAddrBtn);
  auto* exportMemAddrBtn = new QPushButton(QStringLiteral("导出 Mem 断点址"), this);
  exportMemAddrBtn->setToolTip(QStringLiteral("D164 ★A：【NovusDbg】N-27 子集 · Mem-* 行首个 0x → txt"));
  connect(exportMemAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemBreakpointAddressesRequested(); });
  addBpBtn(exportMemAddrBtn);
  auto* copySelBpAddrBtn = new QPushButton(QStringLiteral("复制选中断点址"), this);
  copySelBpAddrBtn->setToolTip(QStringLiteral("D165 ★A：【NovusDbg】N-27 子集 · 选中断行首个 0x → 剪贴板"));
  connect(copySelBpAddrBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) {
      emit copySelectedBreakpointAddressRequested(0);
      return;
    }
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) {
      emit copySelectedBreakpointAddressRequested(0);
      return;
    }
    emit copySelectedBreakpointAddressRequested(addr);
  });
  addBpBtn(copySelBpAddrBtn);
  auto* pasteHwBtn = new QPushButton(QStringLiteral("粘贴 HW 执行断"), this);
  pasteHwBtn->setToolTip(QStringLiteral("D166 ★A：【NovusDbg】N-27 子集 · 剪贴板首个 0x → EXECUTE HW"));
  connect(pasteHwBtn, &QPushButton::clicked, this, [this]() { emit pasteHwBreakpointRequested(); });
  addBpBtn(pasteHwBtn);
  auto* pasteHwWriteBtn = new QPushButton(QStringLiteral("粘贴 HW 写断"), this);
  pasteHwWriteBtn->setToolTip(QStringLiteral("D167 ★A：【NovusDbg】N-27 子集 · 剪贴板首个 0x → HW-W sz1"));
  connect(pasteHwWriteBtn, &QPushButton::clicked, this,
          [this]() { emit pasteHwWriteBreakpointRequested(); });
  addBpBtn(pasteHwWriteBtn);
  auto* pasteMemWriteBtn = new QPushButton(QStringLiteral("粘贴 Mem 写断"), this);
  pasteMemWriteBtn->setToolTip(
      QStringLiteral("D168 ★A：【NovusDbg】N-27 子集 · 剪贴板首个 0x → Mem-W len=0x1000"));
  connect(pasteMemWriteBtn, &QPushButton::clicked, this,
          [this]() { emit pasteMemWriteBreakpointRequested(); });
  addBpBtn(pasteMemWriteBtn);
  auto* pasteMemReadBtn = new QPushButton(QStringLiteral("粘贴 Mem 读断"), this);
  pasteMemReadBtn->setToolTip(
      QStringLiteral("D169 ★A：【NovusDbg】N-27 子集 · 剪贴板首个 0x → Mem-R len=0x1000"));
  connect(pasteMemReadBtn, &QPushButton::clicked, this,
          [this]() { emit pasteMemReadBreakpointRequested(); });
  addBpBtn(pasteMemReadBtn);
  auto* pasteMemExecBtn = new QPushButton(QStringLiteral("粘贴 Mem 执行断"), this);
  pasteMemExecBtn->setToolTip(
      QStringLiteral("D170 ★A：【NovusDbg】N-27 子集 · 剪贴板首个 0x → Mem-X len=0x1000"));
  connect(pasteMemExecBtn, &QPushButton::clicked, this,
          [this]() { emit pasteMemExecuteBreakpointRequested(); });
  addBpBtn(pasteMemExecBtn);
  auto* clearSoftBpBtn = new QPushButton(QStringLiteral("清空 Soft 断点"), this);
  clearSoftBpBtn->setToolTip(QStringLiteral("D171 ★A：【NovusDbg】N-27 子集 · 确认后只删 Soft"));
  connect(clearSoftBpBtn, &QPushButton::clicked, this,
          [this]() { emit clearSoftBreakpointsRequested(); });
  addBpBtn(clearSoftBpBtn);
  auto* clearHwBpBtn = new QPushButton(QStringLiteral("清空 HW 断点"), this);
  clearHwBpBtn->setToolTip(QStringLiteral("D172 ★A：【NovusDbg】N-27 子集 · 确认后只删 HW/HW-W"));
  connect(clearHwBpBtn, &QPushButton::clicked, this, [this]() { emit clearHwBreakpointsRequested(); });
  addBpBtn(clearHwBpBtn);
  auto* clearMemBpBtn = new QPushButton(QStringLiteral("清空 Mem 断点"), this);
  clearMemBpBtn->setToolTip(QStringLiteral("D173 ★A：【NovusDbg】N-27 子集 · 确认后只删 Mem-*"));
  connect(clearMemBpBtn, &QPushButton::clicked, this,
          [this]() { emit clearMemBreakpointsRequested(); });
  addBpBtn(clearMemBpBtn);
  auto* clearSoftCondBtn = new QPushButton(QStringLiteral("清除 Soft 条件"), this);
  clearSoftCondBtn->setToolTip(
      QStringLiteral("D174 ★A：【NovusDbg】N-27 子集 · 确认后只清 Soft 的 breakCondition"));
  connect(clearSoftCondBtn, &QPushButton::clicked, this,
          [this]() { emit clearSoftBreakpointConditionsRequested(); });
  addBpBtn(clearSoftCondBtn);
  auto* clearHwCondBtn = new QPushButton(QStringLiteral("清除 HW 条件"), this);
  clearHwCondBtn->setToolTip(
      QStringLiteral("D175 ★A：【NovusDbg】N-27 子集 · 确认后只清 HW/HW-W 的 breakCondition"));
  connect(clearHwCondBtn, &QPushButton::clicked, this,
          [this]() { emit clearHwBreakpointConditionsRequested(); });
  addBpBtn(clearHwCondBtn);
  auto* clearMemCondBtn = new QPushButton(QStringLiteral("清除 Mem 条件"), this);
  clearMemCondBtn->setToolTip(
      QStringLiteral("D176 ★A：【NovusDbg】N-27 子集 · 确认后只清 Mem-* 的 breakCondition"));
  connect(clearMemCondBtn, &QPushButton::clicked, this,
          [this]() { emit clearMemBreakpointConditionsRequested(); });
  addBpBtn(clearMemCondBtn);
  auto* copySoftCondAddrBtn = new QPushButton(QStringLiteral("复制 Soft 有条件断点址"), this);
  copySoftCondAddrBtn->setToolTip(
      QStringLiteral("D177 ★A：【NovusDbg】N-27 子集 · Soft∩条件 行首个 0x → 剪贴板"));
  connect(copySoftCondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftConditionalBreakpointAddressesRequested(); });
  addBpBtn(copySoftCondAddrBtn);
  auto* copyHwCondAddrBtn = new QPushButton(QStringLiteral("复制 HW 有条件断点址"), this);
  copyHwCondAddrBtn->setToolTip(
      QStringLiteral("D178 ★A：【NovusDbg】N-27 子集 · HW∩条件 行首个 0x → 剪贴板"));
  connect(copyHwCondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwConditionalBreakpointAddressesRequested(); });
  addBpBtn(copyHwCondAddrBtn);
  auto* copyMemCondAddrBtn = new QPushButton(QStringLiteral("复制 Mem 有条件断点址"), this);
  copyMemCondAddrBtn->setToolTip(
      QStringLiteral("D179 ★A：【NovusDbg】N-27 子集 · Mem∩条件 行首个 0x → 剪贴板"));
  connect(copyMemCondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemConditionalBreakpointAddressesRequested(); });
  addBpBtn(copyMemCondAddrBtn);
  auto* copySoftUncondAddrBtn = new QPushButton(QStringLiteral("复制 Soft 无条件断点址"), this);
  copySoftUncondAddrBtn->setToolTip(
      QStringLiteral("D180 ★A：【NovusDbg】N-27 子集 · Soft∩无条件 行首个 0x → 剪贴板"));
  connect(copySoftUncondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftUnconditionalBreakpointAddressesRequested(); });
  addBpBtn(copySoftUncondAddrBtn);
  auto* copyHwUncondAddrBtn = new QPushButton(QStringLiteral("复制 HW 无条件断点址"), this);
  copyHwUncondAddrBtn->setToolTip(
      QStringLiteral("D181 ★A：【NovusDbg】N-27 子集 · HW∩无条件 行首个 0x → 剪贴板"));
  connect(copyHwUncondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwUnconditionalBreakpointAddressesRequested(); });
  addBpBtn(copyHwUncondAddrBtn);
  auto* copyMemUncondAddrBtn = new QPushButton(QStringLiteral("复制 Mem 无条件断点址"), this);
  copyMemUncondAddrBtn->setToolTip(
      QStringLiteral("D182 ★A：【NovusDbg】N-27 子集 · Mem∩无条件 行首个 0x → 剪贴板"));
  connect(copyMemUncondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemUnconditionalBreakpointAddressesRequested(); });
  addBpBtn(copyMemUncondAddrBtn);
  auto* exportSoftUncondAddrBtn = new QPushButton(QStringLiteral("导出 Soft 无条件断点址"), this);
  exportSoftUncondAddrBtn->setToolTip(
      QStringLiteral("D183 ★A：【NovusDbg】N-27 子集 · Soft∩无条件 行首个 0x → txt"));
  connect(exportSoftUncondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftUnconditionalBreakpointAddressesRequested(); });
  addBpBtn(exportSoftUncondAddrBtn);
  auto* exportHwUncondAddrBtn = new QPushButton(QStringLiteral("导出 HW 无条件断点址"), this);
  exportHwUncondAddrBtn->setToolTip(
      QStringLiteral("D184 ★A：【NovusDbg】N-27 子集 · HW∩无条件 行首个 0x → txt"));
  connect(exportHwUncondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwUnconditionalBreakpointAddressesRequested(); });
  addBpBtn(exportHwUncondAddrBtn);
  auto* exportMemUncondAddrBtn = new QPushButton(QStringLiteral("导出 Mem 无条件断点址"), this);
  exportMemUncondAddrBtn->setToolTip(
      QStringLiteral("D185 ★A：【NovusDbg】N-27 子集 · Mem∩无条件 行首个 0x → txt"));
  connect(exportMemUncondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemUnconditionalBreakpointAddressesRequested(); });
  addBpBtn(exportMemUncondAddrBtn);
  auto* exportSoftCondAddrBtn = new QPushButton(QStringLiteral("导出 Soft 有条件断点址"), this);
  exportSoftCondAddrBtn->setToolTip(
      QStringLiteral("D186 ★A：【NovusDbg】N-27 子集 · Soft∩条件 行首个 0x → txt"));
  connect(exportSoftCondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftConditionalBreakpointAddressesRequested(); });
  addBpBtn(exportSoftCondAddrBtn);
  auto* exportHwCondAddrBtn = new QPushButton(QStringLiteral("导出 HW 有条件断点址"), this);
  exportHwCondAddrBtn->setToolTip(
      QStringLiteral("D187 ★A：【NovusDbg】N-27 子集 · HW∩条件 行首个 0x → txt"));
  connect(exportHwCondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwConditionalBreakpointAddressesRequested(); });
  addBpBtn(exportHwCondAddrBtn);
  auto* exportMemCondAddrBtn = new QPushButton(QStringLiteral("导出 Mem 有条件断点址"), this);
  exportMemCondAddrBtn->setToolTip(
      QStringLiteral("D188 ★A：【NovusDbg】N-27 子集 · Mem∩条件 行首个 0x → txt"));
  connect(exportMemCondAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemConditionalBreakpointAddressesRequested(); });
  addBpBtn(exportMemCondAddrBtn);
  auto* exportSoftCondRowsBtn = new QPushButton(QStringLiteral("导出 Soft 有条件断点行"), this);
  exportSoftCondRowsBtn->setToolTip(
      QStringLiteral("D189 ★A：【NovusDbg】N-27 子集 · Soft∩条件 整行 → txt"));
  connect(exportSoftCondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftConditionalBreakpointsRequested(); });
  addBpBtn(exportSoftCondRowsBtn);
  auto* exportHwCondRowsBtn = new QPushButton(QStringLiteral("导出 HW 有条件断点行"), this);
  exportHwCondRowsBtn->setToolTip(
      QStringLiteral("D190 ★A：【NovusDbg】N-27 子集 · HW∩条件 整行 → txt"));
  connect(exportHwCondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwConditionalBreakpointsRequested(); });
  addBpBtn(exportHwCondRowsBtn);
  auto* exportMemCondRowsBtn = new QPushButton(QStringLiteral("导出 Mem 有条件断点行"), this);
  exportMemCondRowsBtn->setToolTip(
      QStringLiteral("D191 ★A：【NovusDbg】N-27 子集 · Mem∩条件 整行 → txt"));
  connect(exportMemCondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemConditionalBreakpointsRequested(); });
  addBpBtn(exportMemCondRowsBtn);
  auto* exportSoftUncondRowsBtn = new QPushButton(QStringLiteral("导出 Soft 无条件断点行"), this);
  exportSoftUncondRowsBtn->setToolTip(
      QStringLiteral("D192 ★A：【NovusDbg】N-27 子集 · Soft∩无条件 整行 → txt"));
  connect(exportSoftUncondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftUnconditionalBreakpointsRequested(); });
  addBpBtn(exportSoftUncondRowsBtn);
  auto* exportHwUncondRowsBtn = new QPushButton(QStringLiteral("导出 HW 无条件断点行"), this);
  exportHwUncondRowsBtn->setToolTip(
      QStringLiteral("D193 ★A：【NovusDbg】N-27 子集 · HW∩无条件 整行 → txt"));
  connect(exportHwUncondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwUnconditionalBreakpointsRequested(); });
  addBpBtn(exportHwUncondRowsBtn);
  auto* exportMemUncondRowsBtn = new QPushButton(QStringLiteral("导出 Mem 无条件断点行"), this);
  exportMemUncondRowsBtn->setToolTip(
      QStringLiteral("D194 ★A：【NovusDbg】N-27 子集 · Mem∩无条件 整行 → txt"));
  connect(exportMemUncondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemUnconditionalBreakpointsRequested(); });
  addBpBtn(exportMemUncondRowsBtn);
  auto* copySoftUncondRowsBtn = new QPushButton(QStringLiteral("复制 Soft 无条件断点行"), this);
  copySoftUncondRowsBtn->setToolTip(
      QStringLiteral("D195 ★A：【NovusDbg】N-27 子集 · Soft∩无条件 整行 → 剪贴板"));
  connect(copySoftUncondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftUnconditionalBreakpointsRequested(); });
  addBpBtn(copySoftUncondRowsBtn);
  auto* copyHwUncondRowsBtn = new QPushButton(QStringLiteral("复制 HW 无条件断点行"), this);
  copyHwUncondRowsBtn->setToolTip(
      QStringLiteral("D196 ★A：【NovusDbg】N-27 子集 · HW∩无条件 整行 → 剪贴板"));
  connect(copyHwUncondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwUnconditionalBreakpointsRequested(); });
  addBpBtn(copyHwUncondRowsBtn);
  auto* copyMemUncondRowsBtn = new QPushButton(QStringLiteral("复制 Mem 无条件断点行"), this);
  copyMemUncondRowsBtn->setToolTip(
      QStringLiteral("D197 ★A：【NovusDbg】N-27 子集 · Mem∩无条件 整行 → 剪贴板"));
  connect(copyMemUncondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemUnconditionalBreakpointsRequested(); });
  addBpBtn(copyMemUncondRowsBtn);
  auto* copySoftCondRowsBtn = new QPushButton(QStringLiteral("复制 Soft 有条件断点行"), this);
  copySoftCondRowsBtn->setToolTip(
      QStringLiteral("D198 ★A：【NovusDbg】N-27 子集 · Soft∩条件 整行 → 剪贴板"));
  connect(copySoftCondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftConditionalBreakpointsRequested(); });
  addBpBtn(copySoftCondRowsBtn);
  auto* copyHwCondRowsBtn = new QPushButton(QStringLiteral("复制 HW 有条件断点行"), this);
  copyHwCondRowsBtn->setToolTip(
      QStringLiteral("D199 ★A：【NovusDbg】N-27 子集 · HW∩条件 整行 → 剪贴板"));
  connect(copyHwCondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwConditionalBreakpointsRequested(); });
  addBpBtn(copyHwCondRowsBtn);
  auto* copyMemCondRowsBtn = new QPushButton(QStringLiteral("复制 Mem 有条件断点行"), this);
  copyMemCondRowsBtn->setToolTip(
      QStringLiteral("D200 ★A：【NovusDbg】N-27 子集 · Mem∩条件 整行 → 剪贴板"));
  connect(copyMemCondRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemConditionalBreakpointsRequested(); });
  addBpBtn(copyMemCondRowsBtn);
  auto* exportSoftCondExprBtn = new QPushButton(QStringLiteral("导出 Soft 断点条件"), this);
  exportSoftCondExprBtn->setToolTip(
      QStringLiteral("D201 ★A：【NovusDbg】N-27 子集 · Soft∩条件 的 breakCondition 表达式 → txt"));
  connect(exportSoftCondExprBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftBreakpointConditionsRequested(); });
  addBpBtn(exportSoftCondExprBtn);
  auto* exportHwCondExprBtn = new QPushButton(QStringLiteral("导出 HW 断点条件"), this);
  exportHwCondExprBtn->setToolTip(
      QStringLiteral("D202 ★A：【NovusDbg】N-27 子集 · HW∩条件 的 breakCondition 表达式 → txt"));
  connect(exportHwCondExprBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwBreakpointConditionsRequested(); });
  addBpBtn(exportHwCondExprBtn);
  auto* exportMemCondExprBtn = new QPushButton(QStringLiteral("导出 Mem 断点条件"), this);
  exportMemCondExprBtn->setToolTip(
      QStringLiteral("D203 ★A：【NovusDbg】N-27 子集 · Mem∩条件 的 breakCondition 表达式 → txt"));
  connect(exportMemCondExprBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemBreakpointConditionsRequested(); });
  addBpBtn(exportMemCondExprBtn);
  auto* copySoftCondExprBtn = new QPushButton(QStringLiteral("复制 Soft 断点条件"), this);
  copySoftCondExprBtn->setToolTip(
      QStringLiteral("D204 ★A：【NovusDbg】N-27 子集 · Soft∩条件 的 breakCondition 表达式 → 剪贴板"));
  connect(copySoftCondExprBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftBreakpointConditionsRequested(); });
  addBpBtn(copySoftCondExprBtn);
  auto* copyHwCondExprBtn = new QPushButton(QStringLiteral("复制 HW 断点条件"), this);
  copyHwCondExprBtn->setToolTip(
      QStringLiteral("D205 ★A：【NovusDbg】N-27 子集 · HW∩条件 的 breakCondition 表达式 → 剪贴板"));
  connect(copyHwCondExprBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwBreakpointConditionsRequested(); });
  addBpBtn(copyHwCondExprBtn);
  auto* copyMemCondExprBtn = new QPushButton(QStringLiteral("复制 Mem 断点条件"), this);
  copyMemCondExprBtn->setToolTip(
      QStringLiteral("D206 ★A：【NovusDbg】N-27 子集 · Mem∩条件 的 breakCondition 表达式 → 剪贴板"));
  connect(copyMemCondExprBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemBreakpointConditionsRequested(); });
  addBpBtn(copyMemCondExprBtn);
  auto* softCondStatsBtn = new QPushButton(QStringLiteral("Soft 条件统计"), this);
  softCondStatsBtn->setToolTip(
      QStringLiteral("D207 ★A：【NovusDbg】N-27 子集 · Soft 有/无条件计数 → 日志"));
  connect(softCondStatsBtn, &QPushButton::clicked, this,
          [this]() { emit softConditionalBreakpointStatsRequested(); });
  addBpBtn(softCondStatsBtn);
  auto* hwCondStatsBtn = new QPushButton(QStringLiteral("HW 条件统计"), this);
  hwCondStatsBtn->setToolTip(
      QStringLiteral("D208 ★A：【NovusDbg】N-27 子集 · HW/HW-W 有/无条件计数 → 日志"));
  connect(hwCondStatsBtn, &QPushButton::clicked, this,
          [this]() { emit hwConditionalBreakpointStatsRequested(); });
  addBpBtn(hwCondStatsBtn);
  auto* memCondStatsBtn = new QPushButton(QStringLiteral("Mem 条件统计"), this);
  memCondStatsBtn->setToolTip(
      QStringLiteral("D209 ★A：【NovusDbg】N-27 子集 · Mem 有/无条件计数 → 日志"));
  connect(memCondStatsBtn, &QPushButton::clicked, this,
          [this]() { emit memConditionalBreakpointStatsRequested(); });
  addBpBtn(memCondStatsBtn);
  auto* exportSoftCondAddrPairBtn = new QPushButton(QStringLiteral("导出 Soft 条件带址"), this);
  exportSoftCondAddrPairBtn->setToolTip(
      QStringLiteral("D210 ★A：【NovusDbg】N-27 子集 · Soft∩条件 的 0x址\\t表达式 → txt"));
  connect(exportSoftCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftBreakpointConditionAddressPairsRequested(); });
  addBpBtn(exportSoftCondAddrPairBtn);
  auto* exportHwCondAddrPairBtn = new QPushButton(QStringLiteral("导出 HW 条件带址"), this);
  exportHwCondAddrPairBtn->setToolTip(
      QStringLiteral("D211 ★A：【NovusDbg】N-27 子集 · HW∩条件 的 0x址\\t表达式 → txt"));
  connect(exportHwCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwBreakpointConditionAddressPairsRequested(); });
  addBpBtn(exportHwCondAddrPairBtn);
  auto* exportMemCondAddrPairBtn = new QPushButton(QStringLiteral("导出 Mem 条件带址"), this);
  exportMemCondAddrPairBtn->setToolTip(
      QStringLiteral("D212 ★A：【NovusDbg】N-27 子集 · Mem∩条件 的 0x址\\t表达式 → txt"));
  connect(exportMemCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemBreakpointConditionAddressPairsRequested(); });
  addBpBtn(exportMemCondAddrPairBtn);
  auto* copySoftCondAddrPairBtn = new QPushButton(QStringLiteral("复制 Soft 条件带址"), this);
  copySoftCondAddrPairBtn->setToolTip(
      QStringLiteral("D213 ★A：【NovusDbg】N-27 子集 · Soft∩条件 的 0x址\\t表达式 → 剪贴板"));
  connect(copySoftCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftBreakpointConditionAddressPairsRequested(); });
  addBpBtn(copySoftCondAddrPairBtn);
  auto* copyHwCondAddrPairBtn = new QPushButton(QStringLiteral("复制 HW 条件带址"), this);
  copyHwCondAddrPairBtn->setToolTip(
      QStringLiteral("D214 ★A：【NovusDbg】N-27 子集 · HW∩条件 的 0x址\\t表达式 → 剪贴板"));
  connect(copyHwCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwBreakpointConditionAddressPairsRequested(); });
  addBpBtn(copyHwCondAddrPairBtn);
  auto* copyMemCondAddrPairBtn = new QPushButton(QStringLiteral("复制 Mem 条件带址"), this);
  copyMemCondAddrPairBtn->setToolTip(
      QStringLiteral("D215 ★A：【NovusDbg】N-27 子集 · Mem∩条件 的 0x址\\t表达式 → 剪贴板"));
  connect(copyMemCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemBreakpointConditionAddressPairsRequested(); });
  addBpBtn(copyMemCondAddrPairBtn);
  auto* pasteSoftCondAddrPairBtn = new QPushButton(QStringLiteral("粘贴 Soft 条件带址"), this);
  pasteSoftCondAddrPairBtn->setToolTip(
      QStringLiteral("D216 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x址\\t表达式 → 已有 Soft 条件"));
  connect(pasteSoftCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit pasteSoftBreakpointConditionAddressPairsRequested(); });
  addBpBtn(pasteSoftCondAddrPairBtn);
  auto* pasteHwCondAddrPairBtn = new QPushButton(QStringLiteral("粘贴 HW 条件带址"), this);
  pasteHwCondAddrPairBtn->setToolTip(
      QStringLiteral("D217 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x址\\t表达式 → 已有 HW 条件"));
  connect(pasteHwCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit pasteHwBreakpointConditionAddressPairsRequested(); });
  addBpBtn(pasteHwCondAddrPairBtn);
  auto* pasteMemCondAddrPairBtn = new QPushButton(QStringLiteral("粘贴 Mem 条件带址"), this);
  pasteMemCondAddrPairBtn->setToolTip(
      QStringLiteral("D218 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x址\\t表达式 → 已有 Mem 条件"));
  connect(pasteMemCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit pasteMemBreakpointConditionAddressPairsRequested(); });
  addBpBtn(pasteMemCondAddrPairBtn);
  auto* pasteCreateSoftCondAddrPairBtn = new QPushButton(QStringLiteral("粘贴并建 Soft 条件带址"), this);
  pasteCreateSoftCondAddrPairBtn->setToolTip(
      QStringLiteral("D219 ★A：【NovusDbg】N-27 子集 · 0x址\\t表达式 → Soft（无则建）"));
  connect(pasteCreateSoftCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit pasteCreateSoftBreakpointConditionAddressPairsRequested(); });
  addBpBtn(pasteCreateSoftCondAddrPairBtn);
  auto* pasteCreateHwCondAddrPairBtn = new QPushButton(QStringLiteral("粘贴并建 HW 条件带址"), this);
  pasteCreateHwCondAddrPairBtn->setToolTip(
      QStringLiteral("D220 ★A：【NovusDbg】N-27 子集 · 0x址\\t表达式 → HW 执行（无则建）"));
  connect(pasteCreateHwCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit pasteCreateHwBreakpointConditionAddressPairsRequested(); });
  addBpBtn(pasteCreateHwCondAddrPairBtn);
  auto* pasteCreateMemCondAddrPairBtn = new QPushButton(QStringLiteral("粘贴并建 Mem 条件带址"), this);
  pasteCreateMemCondAddrPairBtn->setToolTip(
      QStringLiteral("D221 ★A：【NovusDbg】N-27 子集 · 0x址\\t表达式 → Mem 写（无则建 len=0x1000）"));
  connect(pasteCreateMemCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit pasteCreateMemBreakpointConditionAddressPairsRequested(); });
  addBpBtn(pasteCreateMemCondAddrPairBtn);
  auto* clearSoftCondAddrPairBtn = new QPushButton(QStringLiteral("清除 Soft 条件带址"), this);
  clearSoftCondAddrPairBtn->setToolTip(
      QStringLiteral("D222 ★A：【NovusDbg】N-27 子集 · 剪贴板址 → 清 Soft breakCondition"));
  connect(clearSoftCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit clearSoftBreakpointConditionAddressPairsRequested(); });
  addBpBtn(clearSoftCondAddrPairBtn);
  auto* clearHwCondAddrPairBtn = new QPushButton(QStringLiteral("清除 HW 条件带址"), this);
  clearHwCondAddrPairBtn->setToolTip(
      QStringLiteral("D223 ★A：【NovusDbg】N-27 子集 · 剪贴板址 → 清 HW breakCondition"));
  connect(clearHwCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit clearHwBreakpointConditionAddressPairsRequested(); });
  addBpBtn(clearHwCondAddrPairBtn);
  auto* clearMemCondAddrPairBtn = new QPushButton(QStringLiteral("清除 Mem 条件带址"), this);
  clearMemCondAddrPairBtn->setToolTip(
      QStringLiteral("D224 ★A：【NovusDbg】N-27 子集 · 剪贴板址 → 清 Mem breakCondition"));
  connect(clearMemCondAddrPairBtn, &QPushButton::clicked, this,
          [this]() { emit clearMemBreakpointConditionAddressPairsRequested(); });
  addBpBtn(clearMemCondAddrPairBtn);
  auto* softCondAddrStatsBtn = new QPushButton(QStringLiteral("Soft 条件带址统计"), this);
  softCondAddrStatsBtn->setToolTip(
      QStringLiteral("D225 ★A：【NovusDbg】N-27 子集 · Soft 带址有条件/无址有条件/合计 → 日志"));
  connect(softCondAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit softBreakpointConditionAddressStatsRequested(); });
  addBpBtn(softCondAddrStatsBtn);
  auto* hwCondAddrStatsBtn = new QPushButton(QStringLiteral("HW 条件带址统计"), this);
  hwCondAddrStatsBtn->setToolTip(
      QStringLiteral("D226 ★A：【NovusDbg】N-27 子集 · HW 带址有条件/无址有条件/合计 → 日志"));
  connect(hwCondAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit hwBreakpointConditionAddressStatsRequested(); });
  addBpBtn(hwCondAddrStatsBtn);
  auto* memCondAddrStatsBtn = new QPushButton(QStringLiteral("Mem 条件带址统计"), this);
  memCondAddrStatsBtn->setToolTip(
      QStringLiteral("D227 ★A：【NovusDbg】N-27 子集 · Mem 带址有条件/无址有条件/合计 → 日志"));
  connect(memCondAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit memBreakpointConditionAddressStatsRequested(); });
  addBpBtn(memCondAddrStatsBtn);
  auto* softUncondAddrStatsBtn = new QPushButton(QStringLiteral("Soft 无条件带址统计"), this);
  softUncondAddrStatsBtn->setToolTip(
      QStringLiteral("D228 ★A：【NovusDbg】N-27 子集 · Soft 无条件带址/无条件无址/合计 → 日志"));
  connect(softUncondAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit softUnconditionalBreakpointAddressStatsRequested(); });
  addBpBtn(softUncondAddrStatsBtn);
  auto* hwUncondAddrStatsBtn = new QPushButton(QStringLiteral("HW 无条件带址统计"), this);
  hwUncondAddrStatsBtn->setToolTip(
      QStringLiteral("D229 ★A：【NovusDbg】N-27 子集 · HW 无条件带址/无条件无址/合计 → 日志"));
  connect(hwUncondAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit hwUnconditionalBreakpointAddressStatsRequested(); });
  addBpBtn(hwUncondAddrStatsBtn);
  auto* memUncondAddrStatsBtn = new QPushButton(QStringLiteral("Mem 无条件带址统计"), this);
  memUncondAddrStatsBtn->setToolTip(
      QStringLiteral("D230 ★A：【NovusDbg】N-27 子集 · Mem 无条件带址/无条件无址/合计 → 日志"));
  connect(memUncondAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit memUnconditionalBreakpointAddressStatsRequested(); });
  addBpBtn(memUncondAddrStatsBtn);
  auto* softAddrStatsBtn = new QPushButton(QStringLiteral("Soft 带址统计"), this);
  softAddrStatsBtn->setToolTip(
      QStringLiteral("D231 ★A：【NovusDbg】N-27 子集 · Soft 有址/无址/合计 → 日志"));
  connect(softAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit softBreakpointAddressStatsRequested(); });
  addBpBtn(softAddrStatsBtn);
  auto* hwAddrStatsBtn = new QPushButton(QStringLiteral("HW 带址统计"), this);
  hwAddrStatsBtn->setToolTip(
      QStringLiteral("D232 ★A：【NovusDbg】N-27 子集 · HW 有址/无址/合计 → 日志"));
  connect(hwAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit hwBreakpointAddressStatsRequested(); });
  addBpBtn(hwAddrStatsBtn);
  auto* memAddrStatsBtn = new QPushButton(QStringLiteral("Mem 带址统计"), this);
  memAddrStatsBtn->setToolTip(
      QStringLiteral("D233 ★A：【NovusDbg】N-27 子集 · Mem 有址/无址/合计 → 日志"));
  connect(memAddrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit memBreakpointAddressStatsRequested(); });
  addBpBtn(memAddrStatsBtn);
  auto* softWithAddrRowsBtn = new QPushButton(QStringLiteral("Soft 复制有址行"), this);
  softWithAddrRowsBtn->setToolTip(
      QStringLiteral("D234 ★A：【NovusDbg】N-27 子集 · Soft∧可解析 0x 整行 → 剪贴板"));
  connect(softWithAddrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftBreakpointRowsWithAddressRequested(); });
  addBpBtn(softWithAddrRowsBtn);
  auto* hwWithAddrRowsBtn = new QPushButton(QStringLiteral("HW 复制有址行"), this);
  hwWithAddrRowsBtn->setToolTip(
      QStringLiteral("D235 ★A：【NovusDbg】N-27 子集 · HW∧可解析 0x 整行 → 剪贴板"));
  connect(hwWithAddrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwBreakpointRowsWithAddressRequested(); });
  addBpBtn(hwWithAddrRowsBtn);
  auto* memWithAddrRowsBtn = new QPushButton(QStringLiteral("Mem 复制有址行"), this);
  memWithAddrRowsBtn->setToolTip(
      QStringLiteral("D236 ★A：【NovusDbg】N-27 子集 · Mem∧可解析 0x 整行 → 剪贴板"));
  connect(memWithAddrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemBreakpointRowsWithAddressRequested(); });
  addBpBtn(memWithAddrRowsBtn);
  auto* softNoAddrRowsBtn = new QPushButton(QStringLiteral("Soft 复制无址行"), this);
  softNoAddrRowsBtn->setToolTip(
      QStringLiteral("D237 ★A：【NovusDbg】N-27 子集 · Soft∧不可解析 0x 整行 → 剪贴板"));
  connect(softNoAddrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftBreakpointRowsWithoutAddressRequested(); });
  addBpBtn(softNoAddrRowsBtn);
  auto* hwNoAddrRowsBtn = new QPushButton(QStringLiteral("HW 复制无址行"), this);
  hwNoAddrRowsBtn->setToolTip(
      QStringLiteral("D238 ★A：【NovusDbg】N-27 子集 · HW∧不可解析 0x 整行 → 剪贴板"));
  connect(hwNoAddrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwBreakpointRowsWithoutAddressRequested(); });
  addBpBtn(hwNoAddrRowsBtn);
  auto* memNoAddrRowsBtn = new QPushButton(QStringLiteral("Mem 复制无址行"), this);
  memNoAddrRowsBtn->setToolTip(
      QStringLiteral("D239 ★A：【NovusDbg】N-27 子集 · Mem∧不可解析 0x 整行 → 剪贴板"));
  connect(memNoAddrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemBreakpointRowsWithoutAddressRequested(); });
  addBpBtn(memNoAddrRowsBtn);
  auto* softExportWithAddrBtn = new QPushButton(QStringLiteral("Soft 导出有址行"), this);
  softExportWithAddrBtn->setToolTip(
      QStringLiteral("D240 ★A：【NovusDbg】N-27 子集 · Soft∧可解析 0x 整行 → txt"));
  connect(softExportWithAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftBreakpointRowsWithAddressRequested(); });
  addBpBtn(softExportWithAddrBtn);
  auto* hwExportWithAddrBtn = new QPushButton(QStringLiteral("HW 导出有址行"), this);
  hwExportWithAddrBtn->setToolTip(
      QStringLiteral("D241 ★A：【NovusDbg】N-27 子集 · HW∧可解析 0x 整行 → txt"));
  connect(hwExportWithAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwBreakpointRowsWithAddressRequested(); });
  addBpBtn(hwExportWithAddrBtn);
  auto* memExportWithAddrBtn = new QPushButton(QStringLiteral("Mem 导出有址行"), this);
  memExportWithAddrBtn->setToolTip(
      QStringLiteral("D242 ★A：【NovusDbg】N-27 子集 · Mem∧可解析 0x 整行 → txt"));
  connect(memExportWithAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemBreakpointRowsWithAddressRequested(); });
  addBpBtn(memExportWithAddrBtn);
  auto* softExportNoAddrBtn = new QPushButton(QStringLiteral("Soft 导出无址行"), this);
  softExportNoAddrBtn->setToolTip(
      QStringLiteral("D243 ★A：【NovusDbg】N-27 子集 · Soft∧不可解析 0x 整行 → txt"));
  connect(softExportNoAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftBreakpointRowsWithoutAddressRequested(); });
  addBpBtn(softExportNoAddrBtn);
  auto* hwExportNoAddrBtn = new QPushButton(QStringLiteral("HW 导出无址行"), this);
  hwExportNoAddrBtn->setToolTip(
      QStringLiteral("D244 ★A：【NovusDbg】N-27 子集 · HW∧不可解析 0x 整行 → txt"));
  connect(hwExportNoAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwBreakpointRowsWithoutAddressRequested(); });
  addBpBtn(hwExportNoAddrBtn);
  auto* memExportNoAddrBtn = new QPushButton(QStringLiteral("Mem 导出无址行"), this);
  memExportNoAddrBtn->setToolTip(
      QStringLiteral("D245 ★A：【NovusDbg】N-27 子集 · Mem∧不可解析 0x 整行 → txt"));
  connect(memExportNoAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemBreakpointRowsWithoutAddressRequested(); });
  addBpBtn(memExportNoAddrBtn);
  auto* softPasteMultiBtn = new QPushButton(QStringLiteral("Soft 粘贴多址"), this);
  softPasteMultiBtn->setToolTip(
      QStringLiteral("D246 ★A：【NovusDbg】N-27 子集 · 剪贴板全部 0x → SoftBP"));
  connect(softPasteMultiBtn, &QPushButton::clicked, this,
          [this]() { emit pasteSoftBreakpointsMultiRequested(); });
  addBpBtn(softPasteMultiBtn);
  auto* hwPasteMultiBtn = new QPushButton(QStringLiteral("HW 粘贴多址"), this);
  hwPasteMultiBtn->setToolTip(
      QStringLiteral("D247 ★A：【NovusDbg】N-27 子集 · 剪贴板全部 0x → HW 执行断"));
  connect(hwPasteMultiBtn, &QPushButton::clicked, this,
          [this]() { emit pasteHwBreakpointsMultiRequested(); });
  addBpBtn(hwPasteMultiBtn);
  auto* memPasteMultiBtn = new QPushButton(QStringLiteral("Mem 粘贴多址"), this);
  memPasteMultiBtn->setToolTip(
      QStringLiteral("D248 ★A：【NovusDbg】N-27 子集 · 剪贴板全部 0x → Mem 写断 sz=0x1000"));
  connect(memPasteMultiBtn, &QPushButton::clicked, this,
          [this]() { emit pasteMemBreakpointsMultiRequested(); });
  addBpBtn(memPasteMultiBtn);
  auto* hwWritePasteMultiBtn = new QPushButton(QStringLiteral("HW-W 粘贴多址"), this);
  hwWritePasteMultiBtn->setToolTip(
      QStringLiteral("D249 ★A：【NovusDbg】N-27 子集 · 剪贴板全部 0x → HW 写断 sz1"));
  connect(hwWritePasteMultiBtn, &QPushButton::clicked, this,
          [this]() { emit pasteHwWriteBreakpointsMultiRequested(); });
  addBpBtn(hwWritePasteMultiBtn);
  auto* memReadPasteMultiBtn = new QPushButton(QStringLiteral("Mem-R 粘贴多址"), this);
  memReadPasteMultiBtn->setToolTip(
      QStringLiteral("D250 ★A：【NovusDbg】N-27 子集 · 剪贴板全部 0x → Mem 读断 sz=0x1000"));
  connect(memReadPasteMultiBtn, &QPushButton::clicked, this,
          [this]() { emit pasteMemReadBreakpointsMultiRequested(); });
  addBpBtn(memReadPasteMultiBtn);
  auto* memExecPasteMultiBtn = new QPushButton(QStringLiteral("Mem-X 粘贴多址"), this);
  memExecPasteMultiBtn->setToolTip(
      QStringLiteral("D251 ★A：【NovusDbg】N-27 子集 · 剪贴板全部 0x → Mem 执行断 sz=0x1000"));
  connect(memExecPasteMultiBtn, &QPushButton::clicked, this,
          [this]() { emit pasteMemExecuteBreakpointsMultiRequested(); });
  addBpBtn(memExecPasteMultiBtn);
  auto* softClearMultiBtn = new QPushButton(QStringLiteral("Soft 清除多址"), this);
  softClearMultiBtn->setToolTip(
      QStringLiteral("D252 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Soft → 删"));
  connect(softClearMultiBtn, &QPushButton::clicked, this,
          [this]() { emit clearSoftBreakpointsMultiRequested(); });
  addBpBtn(softClearMultiBtn);
  auto* hwClearMultiBtn = new QPushButton(QStringLiteral("HW 清除多址"), this);
  hwClearMultiBtn->setToolTip(
      QStringLiteral("D253 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ HW/HW-W → 删"));
  connect(hwClearMultiBtn, &QPushButton::clicked, this,
          [this]() { emit clearHwBreakpointsMultiRequested(); });
  addBpBtn(hwClearMultiBtn);
  auto* memClearMultiBtn = new QPushButton(QStringLiteral("Mem 清除多址"), this);
  memClearMultiBtn->setToolTip(
      QStringLiteral("D254 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Mem-* → 删"));
  connect(memClearMultiBtn, &QPushButton::clicked, this,
          [this]() { emit clearMemBreakpointsMultiRequested(); });
  addBpBtn(memClearMultiBtn);
  auto* hwWriteClearMultiBtn = new QPushButton(QStringLiteral("HW-W 清除多址"), this);
  hwWriteClearMultiBtn->setToolTip(
      QStringLiteral("D255 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ HW-W → 删"));
  connect(hwWriteClearMultiBtn, &QPushButton::clicked, this,
          [this]() { emit clearHwWriteBreakpointsMultiRequested(); });
  addBpBtn(hwWriteClearMultiBtn);
  auto* memReadClearMultiBtn = new QPushButton(QStringLiteral("Mem-R 清除多址"), this);
  memReadClearMultiBtn->setToolTip(
      QStringLiteral("D256 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Mem-R → 删"));
  connect(memReadClearMultiBtn, &QPushButton::clicked, this,
          [this]() { emit clearMemReadBreakpointsMultiRequested(); });
  addBpBtn(memReadClearMultiBtn);
  auto* memExecClearMultiBtn = new QPushButton(QStringLiteral("Mem-X 清除多址"), this);
  memExecClearMultiBtn->setToolTip(
      QStringLiteral("D257 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Mem-X → 删"));
  connect(memExecClearMultiBtn, &QPushButton::clicked, this,
          [this]() { emit clearMemExecuteBreakpointsMultiRequested(); });
  addBpBtn(memExecClearMultiBtn);
  auto* softCopyByMultiBtn = new QPushButton(QStringLiteral("Soft 按址复制行"), this);
  softCopyByMultiBtn->setToolTip(
      QStringLiteral("D258 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Soft → 剪贴板行"));
  connect(softCopyByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(softCopyByMultiBtn);
  auto* hwCopyByMultiBtn = new QPushButton(QStringLiteral("HW 按址复制行"), this);
  hwCopyByMultiBtn->setToolTip(
      QStringLiteral("D259 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ HW/HW-W → 剪贴板行"));
  connect(hwCopyByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(hwCopyByMultiBtn);
  auto* memCopyByMultiBtn = new QPushButton(QStringLiteral("Mem 按址复制行"), this);
  memCopyByMultiBtn->setToolTip(
      QStringLiteral("D260 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Mem-* → 剪贴板行"));
  connect(memCopyByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(memCopyByMultiBtn);
  auto* softExportByMultiBtn = new QPushButton(QStringLiteral("Soft 按址导出行"), this);
  softExportByMultiBtn->setToolTip(
      QStringLiteral("D261 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Soft → txt"));
  connect(softExportByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(softExportByMultiBtn);
  auto* hwExportByMultiBtn = new QPushButton(QStringLiteral("HW 按址导出行"), this);
  hwExportByMultiBtn->setToolTip(
      QStringLiteral("D262 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ HW/HW-W → txt"));
  connect(hwExportByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(hwExportByMultiBtn);
  auto* memExportByMultiBtn = new QPushButton(QStringLiteral("Mem 按址导出行"), this);
  memExportByMultiBtn->setToolTip(
      QStringLiteral("D263 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Mem-* → txt"));
  connect(memExportByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(memExportByMultiBtn);
  auto* softStatByMultiBtn = new QPushButton(QStringLiteral("Soft 按址统计"), this);
  softStatByMultiBtn->setToolTip(
      QStringLiteral("D264 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Soft → 日志计数"));
  connect(softStatByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(softStatByMultiBtn);
  auto* hwWriteCopyByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址复制行"), this);
  hwWriteCopyByMultiBtn->setToolTip(
      QStringLiteral("D265 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ HW-W → 剪贴板行"));
  connect(hwWriteCopyByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(hwWriteCopyByMultiBtn);
  auto* memReadCopyByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址复制行"), this);
  memReadCopyByMultiBtn->setToolTip(
      QStringLiteral("D266 ★A：【NovusDbg】N-27 子集 · 剪贴板 0x ∩ Mem-R → 剪贴板行"));
  connect(memReadCopyByMultiBtn, &QPushButton::clicked, this,
          [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(memReadCopyByMultiBtn);


  auto* memExecCopyByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址复制行"), this);
  memExecCopyByMultiBtn->setToolTip(QStringLiteral("D267 ★A：剪贴板 0x ∩ Mem-X → 行"));
  connect(memExecCopyByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(memExecCopyByMultiBtn);
  auto* softCopyAddrByMultiBtn = new QPushButton(QStringLiteral("Soft 按址复制址"), this);
  softCopyAddrByMultiBtn->setToolTip(QStringLiteral("D268 ★A：剪贴板 0x ∩ Soft → 址"));
  connect(softCopyAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(softCopyAddrByMultiBtn);
  auto* hwCopyAddrByMultiBtn = new QPushButton(QStringLiteral("HW 按址复制址"), this);
  hwCopyAddrByMultiBtn->setToolTip(QStringLiteral("D269 ★A：剪贴板 0x ∩ HW → 址"));
  connect(hwCopyAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwCopyAddrByMultiBtn);
  auto* memCopyAddrByMultiBtn = new QPushButton(QStringLiteral("Mem 按址复制址"), this);
  memCopyAddrByMultiBtn->setToolTip(QStringLiteral("D270 ★A：剪贴板 0x ∩ Mem → 址"));
  connect(memCopyAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(memCopyAddrByMultiBtn);
  auto* softExportAddrByMultiBtn = new QPushButton(QStringLiteral("Soft 按址导出址"), this);
  softExportAddrByMultiBtn->setToolTip(QStringLiteral("D271 ★A：剪贴板 0x ∩ Soft → 址 txt"));
  connect(softExportAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(softExportAddrByMultiBtn);
  auto* hwExportAddrByMultiBtn = new QPushButton(QStringLiteral("HW 按址导出址"), this);
  hwExportAddrByMultiBtn->setToolTip(QStringLiteral("D272 ★A：剪贴板 0x ∩ HW → 址 txt"));
  connect(hwExportAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwExportAddrByMultiBtn);
  auto* memExportAddrByMultiBtn = new QPushButton(QStringLiteral("Mem 按址导出址"), this);
  memExportAddrByMultiBtn->setToolTip(QStringLiteral("D273 ★A：剪贴板 0x ∩ Mem → 址 txt"));
  connect(memExportAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(memExportAddrByMultiBtn);
  auto* hwWriteExportByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址导出行"), this);
  hwWriteExportByMultiBtn->setToolTip(QStringLiteral("D274 ★A：剪贴板 0x ∩ HW-W → txt"));
  connect(hwWriteExportByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(hwWriteExportByMultiBtn);
  auto* memReadExportByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址导出行"), this);
  memReadExportByMultiBtn->setToolTip(QStringLiteral("D275 ★A：剪贴板 0x ∩ Mem-R → txt"));
  connect(memReadExportByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(memReadExportByMultiBtn);
  auto* memExecExportByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址导出行"), this);
  memExecExportByMultiBtn->setToolTip(QStringLiteral("D276 ★A：剪贴板 0x ∩ Mem-X → txt"));
  connect(memExecExportByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(memExecExportByMultiBtn);
  auto* hwWriteStatByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址统计"), this);
  hwWriteStatByMultiBtn->setToolTip(QStringLiteral("D277 ★A：剪贴板 0x ∩ HW-W → 计数"));
  connect(hwWriteStatByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(hwWriteStatByMultiBtn);
  auto* memReadStatByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址统计"), this);
  memReadStatByMultiBtn->setToolTip(QStringLiteral("D278 ★A：剪贴板 0x ∩ Mem-R → 计数"));
  connect(memReadStatByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(memReadStatByMultiBtn);
  auto* memExecStatByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址统计"), this);
  memExecStatByMultiBtn->setToolTip(QStringLiteral("D279 ★A：剪贴板 0x ∩ Mem-X → 计数"));
  connect(memExecStatByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(memExecStatByMultiBtn);
  auto* hwWriteCopyAddrByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址复制址"), this);
  hwWriteCopyAddrByMultiBtn->setToolTip(QStringLiteral("D280 ★A：剪贴板 0x ∩ HW-W → 址"));
  connect(hwWriteCopyAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwWriteCopyAddrByMultiBtn);
  auto* memReadCopyAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址复制址"), this);
  memReadCopyAddrByMultiBtn->setToolTip(QStringLiteral("D281 ★A：剪贴板 0x ∩ Mem-R → 址"));
  connect(memReadCopyAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(memReadCopyAddrByMultiBtn);
  auto* memExecCopyAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址复制址"), this);
  memExecCopyAddrByMultiBtn->setToolTip(QStringLiteral("D282 ★A：剪贴板 0x ∩ Mem-X → 址"));
  connect(memExecCopyAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(memExecCopyAddrByMultiBtn);
  auto* softCopyCondByMultiBtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行"), this);
  softCopyCondByMultiBtn->setToolTip(QStringLiteral("D283 ★A：剪贴板 0x ∩ Soft∧条件 → 行"));
  connect(softCopyCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(softCopyCondByMultiBtn);
  auto* hwCopyCondByMultiBtn = new QPushButton(QStringLiteral("HW 按址复制有条件行"), this);
  hwCopyCondByMultiBtn->setToolTip(QStringLiteral("D284 ★A：剪贴板 0x ∩ HW∧条件 → 行"));
  connect(hwCopyCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwCopyCondByMultiBtn);
  auto* memCopyCondByMultiBtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行"), this);
  memCopyCondByMultiBtn->setToolTip(QStringLiteral("D285 ★A：剪贴板 0x ∩ Mem∧条件 → 行"));
  connect(memCopyCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memCopyCondByMultiBtn);
  auto* softExportCondByMultiBtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行"), this);
  softExportCondByMultiBtn->setToolTip(QStringLiteral("D286 ★A：剪贴板 0x ∩ Soft∧条件 → txt"));
  connect(softExportCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(softExportCondByMultiBtn);

  auto* hwExportCondByMultiBtn = new QPushButton(QStringLiteral("HW 按址导出有条件行"), this);
  hwExportCondByMultiBtn->setToolTip(QStringLiteral("D287 ★A：剪贴板 0x ∩ HW∧条件 → txt"));
  connect(hwExportCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwExportCondByMultiBtn);
  auto* memExportCondByMultiBtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行"), this);
  memExportCondByMultiBtn->setToolTip(QStringLiteral("D288 ★A：剪贴板 0x ∩ Mem∧条件 → txt"));
  connect(memExportCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memExportCondByMultiBtn);
  auto* hwwCopyCondByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行"), this);
  hwwCopyCondByMultiBtn->setToolTip(QStringLiteral("D289 ★A：剪贴板 0x ∩ HW-W∧条件 → 行"));
  connect(hwwCopyCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwwCopyCondByMultiBtn);
  auto* memrCopyCondByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行"), this);
  memrCopyCondByMultiBtn->setToolTip(QStringLiteral("D290 ★A：剪贴板 0x ∩ Mem-R∧条件 → 行"));
  connect(memrCopyCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memrCopyCondByMultiBtn);
  auto* memxCopyCondByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行"), this);
  memxCopyCondByMultiBtn->setToolTip(QStringLiteral("D291 ★A：剪贴板 0x ∩ Mem-X∧条件 → 行"));
  connect(memxCopyCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memxCopyCondByMultiBtn);
  auto* softCopyUncondByMultiBtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行"), this);
  softCopyUncondByMultiBtn->setToolTip(QStringLiteral("D292 ★A：剪贴板 0x ∩ Soft∧无条件 → 行"));
  connect(softCopyUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(softCopyUncondByMultiBtn);
  auto* hwCopyUncondByMultiBtn = new QPushButton(QStringLiteral("HW 按址复制无条件行"), this);
  hwCopyUncondByMultiBtn->setToolTip(QStringLiteral("D293 ★A：剪贴板 0x ∩ HW∧无条件 → 行"));
  connect(hwCopyUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwCopyUncondByMultiBtn);
  auto* memCopyUncondByMultiBtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行"), this);
  memCopyUncondByMultiBtn->setToolTip(QStringLiteral("D294 ★A：剪贴板 0x ∩ Mem∧无条件 → 行"));
  connect(memCopyUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(memCopyUncondByMultiBtn);
  auto* softExportUncondByMultiBtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行"), this);
  softExportUncondByMultiBtn->setToolTip(QStringLiteral("D295 ★A：剪贴板 0x ∩ Soft∧无条件 → txt"));
  connect(softExportUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(softExportUncondByMultiBtn);
  auto* hwExportUncondByMultiBtn = new QPushButton(QStringLiteral("HW 按址导出无条件行"), this);
  hwExportUncondByMultiBtn->setToolTip(QStringLiteral("D296 ★A：剪贴板 0x ∩ HW∧无条件 → txt"));
  connect(hwExportUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwExportUncondByMultiBtn);
  auto* memExportUncondByMultiBtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行"), this);
  memExportUncondByMultiBtn->setToolTip(QStringLiteral("D297 ★A：剪贴板 0x ∩ Mem∧无条件 → txt"));
  connect(memExportUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(memExportUncondByMultiBtn);
  auto* softStatCondByMultiBtn = new QPushButton(QStringLiteral("Soft 按址统计有条件"), this);
  softStatCondByMultiBtn->setToolTip(QStringLiteral("D298 ★A：剪贴板 0x ∩ Soft∧条件 计数"));
  connect(softStatCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(softStatCondByMultiBtn);
  auto* hwStatCondByMultiBtn = new QPushButton(QStringLiteral("HW 按址统计有条件"), this);
  hwStatCondByMultiBtn->setToolTip(QStringLiteral("D299 ★A：剪贴板 0x ∩ HW∧条件 计数"));
  connect(hwStatCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwStatCondByMultiBtn);
  auto* memStatCondByMultiBtn = new QPushButton(QStringLiteral("Mem 按址统计有条件"), this);
  memStatCondByMultiBtn->setToolTip(QStringLiteral("D300 ★A：剪贴板 0x ∩ Mem∧条件 计数"));
  connect(memStatCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memStatCondByMultiBtn);
  auto* softStatUncondByMultiBtn = new QPushButton(QStringLiteral("Soft 按址统计无条件"), this);
  softStatUncondByMultiBtn->setToolTip(QStringLiteral("D301 ★A：剪贴板 0x ∩ Soft∧无条件 计数"));
  connect(softStatUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(softStatUncondByMultiBtn);
  auto* hwwExportCondByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行"), this);
  hwwExportCondByMultiBtn->setToolTip(QStringLiteral("D302 ★A：剪贴板 0x ∩ HW-W∧条件 → txt"));
  connect(hwwExportCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwwExportCondByMultiBtn);
  auto* memrExportCondByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行"), this);
  memrExportCondByMultiBtn->setToolTip(QStringLiteral("D303 ★A：剪贴板 0x ∩ Mem-R∧条件 → txt"));
  connect(memrExportCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memrExportCondByMultiBtn);
  auto* memxExportCondByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行"), this);
  memxExportCondByMultiBtn->setToolTip(QStringLiteral("D304 ★A：剪贴板 0x ∩ Mem-X∧条件 → txt"));
  connect(memxExportCondByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memxExportCondByMultiBtn);
  auto* hwwCopyUncondByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行"), this);
  hwwCopyUncondByMultiBtn->setToolTip(QStringLiteral("D305 ★A：剪贴板 0x ∩ HW-W∧无条件 → 行"));
  connect(hwwCopyUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwwCopyUncondByMultiBtn);
  auto* memrCopyUncondByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行"), this);
  memrCopyUncondByMultiBtn->setToolTip(QStringLiteral("D306 ★A：剪贴板 0x ∩ Mem-R∧无条件 → 行"));
  connect(memrCopyUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(memrCopyUncondByMultiBtn);
  auto* memxCopyUncondByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行"), this);
  memxCopyUncondByMultiBtn->setToolTip(QStringLiteral("D307 ★A：剪贴板 0x ∩ Mem-X∧无条件 → 行"));
  connect(memxCopyUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(memxCopyUncondByMultiBtn);
  auto* softCopyCondAddrByMultiBtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址"), this);
  softCopyCondAddrByMultiBtn->setToolTip(QStringLiteral("D308 ★A：剪贴板 0x ∩ Soft∧条件 → 址"));
  connect(softCopyCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softCopyCondAddrByMultiBtn);
  auto* hwCopyCondAddrByMultiBtn = new QPushButton(QStringLiteral("HW 按址复制有条件址"), this);
  hwCopyCondAddrByMultiBtn->setToolTip(QStringLiteral("D309 ★A：剪贴板 0x ∩ HW∧条件 → 址"));
  connect(hwCopyCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwCopyCondAddrByMultiBtn);
  auto* memCopyCondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址"), this);
  memCopyCondAddrByMultiBtn->setToolTip(QStringLiteral("D310 ★A：剪贴板 0x ∩ Mem∧条件 → 址"));
  connect(memCopyCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memCopyCondAddrByMultiBtn);
  auto* softExportCondAddrByMultiBtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址"), this);
  softExportCondAddrByMultiBtn->setToolTip(QStringLiteral("D311 ★A：剪贴板 0x ∩ Soft∧条件 址→txt"));
  connect(softExportCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softExportCondAddrByMultiBtn);
  auto* hwExportCondAddrByMultiBtn = new QPushButton(QStringLiteral("HW 按址导出有条件址"), this);
  hwExportCondAddrByMultiBtn->setToolTip(QStringLiteral("D313 ★A：剪贴板 0x ∩"));
  connect(hwExportCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwExportCondAddrByMultiBtn);
  auto* memExportCondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址"), this);
  memExportCondAddrByMultiBtn->setToolTip(QStringLiteral("D314 ★A：剪贴板 0x ∩"));
  connect(memExportCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memExportCondAddrByMultiBtn);
  auto* softCopyUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址"), this);
  softCopyUncondAddrByMultiBtn->setToolTip(QStringLiteral("D315 ★A：剪贴板 0x ∩"));
  connect(softCopyUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softCopyUncondAddrByMultiBtn);
  auto* hwCopyUncondAddrByMultiBtn = new QPushButton(QStringLiteral("HW 按址复制无条件址"), this);
  hwCopyUncondAddrByMultiBtn->setToolTip(QStringLiteral("D316 ★A：剪贴板 0x ∩"));
  connect(hwCopyUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwCopyUncondAddrByMultiBtn);
  auto* memCopyUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址"), this);
  memCopyUncondAddrByMultiBtn->setToolTip(QStringLiteral("D317 ★A：剪贴板 0x ∩"));
  connect(memCopyUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memCopyUncondAddrByMultiBtn);
  auto* softExportUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址"), this);
  softExportUncondAddrByMultiBtn->setToolTip(QStringLiteral("D318 ★A：剪贴板 0x ∩"));
  connect(softExportUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softExportUncondAddrByMultiBtn);
  auto* hwExportUncondAddrByMultiBtn = new QPushButton(QStringLiteral("HW 按址导出无条件址"), this);
  hwExportUncondAddrByMultiBtn->setToolTip(QStringLiteral("D319 ★A：剪贴板 0x ∩"));
  connect(hwExportUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwExportUncondAddrByMultiBtn);
  auto* memExportUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址"), this);
  memExportUncondAddrByMultiBtn->setToolTip(QStringLiteral("D320 ★A：剪贴板 0x ∩"));
  connect(memExportUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memExportUncondAddrByMultiBtn);
  auto* softStatUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址"), this);
  softStatUncondAddrByMultiBtn->setToolTip(QStringLiteral("D321 ★A：剪贴板 0x ∩"));
  connect(softStatUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softStatUncondAddrByMultiBtn);
  auto* hwStatUncondAddrByMultiBtn = new QPushButton(QStringLiteral("HW 按址统计无条件址"), this);
  hwStatUncondAddrByMultiBtn->setToolTip(QStringLiteral("D322 ★A：剪贴板 0x ∩"));
  connect(hwStatUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwStatUncondAddrByMultiBtn);
  auto* memStatUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址"), this);
  memStatUncondAddrByMultiBtn->setToolTip(QStringLiteral("D323 ★A：剪贴板 0x ∩"));
  connect(memStatUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memStatUncondAddrByMultiBtn);
  auto* hwwStatCondByMultiBtn2 = new QPushButton(QStringLiteral("HW-W 按址统计有条件"), this);
  hwwStatCondByMultiBtn2->setToolTip(QStringLiteral("D324 ★A：剪贴板 0x ∩"));
  connect(hwwStatCondByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwwStatCondByMultiBtn2);
  auto* memrStatCondByMultiBtn2 = new QPushButton(QStringLiteral("Mem-R 按址统计有条件"), this);
  memrStatCondByMultiBtn2->setToolTip(QStringLiteral("D325 ★A：剪贴板 0x ∩"));
  connect(memrStatCondByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memrStatCondByMultiBtn2);
  auto* memxStatCondByMultiBtn2 = new QPushButton(QStringLiteral("Mem-X 按址统计有条件"), this);
  memxStatCondByMultiBtn2->setToolTip(QStringLiteral("D326 ★A：剪贴板 0x ∩"));
  connect(memxStatCondByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(memxStatCondByMultiBtn2);
  auto* hwwStatUncondByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件"), this);
  hwwStatUncondByMultiBtn->setToolTip(QStringLiteral("D327 ★A：剪贴板 0x ∩"));
  connect(hwwStatUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(hwwStatUncondByMultiBtn);
  auto* memrStatUncondByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件"), this);
  memrStatUncondByMultiBtn->setToolTip(QStringLiteral("D328 ★A：剪贴板 0x ∩"));
  connect(memrStatUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(memrStatUncondByMultiBtn);
  auto* memxStatUncondByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件"), this);
  memxStatUncondByMultiBtn->setToolTip(QStringLiteral("D329 ★A：剪贴板 0x ∩"));
  connect(memxStatUncondByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(memxStatUncondByMultiBtn);
  auto* softStatCondAddrByMultiBtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址"), this);
  softStatCondAddrByMultiBtn->setToolTip(QStringLiteral("D330 ★A：剪贴板 0x ∩"));
  connect(softStatCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softStatCondAddrByMultiBtn);
  auto* hwStatCondAddrByMultiBtn = new QPushButton(QStringLiteral("HW 按址统计有条件址"), this);
  hwStatCondAddrByMultiBtn->setToolTip(QStringLiteral("D331 ★A：剪贴板 0x ∩"));
  connect(hwStatCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwStatCondAddrByMultiBtn);
  auto* memStatCondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址"), this);
  memStatCondAddrByMultiBtn->setToolTip(QStringLiteral("D332 ★A：剪贴板 0x ∩"));
  connect(memStatCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memStatCondAddrByMultiBtn);
  auto* hwwCopyCondAddrByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址"), this);
  hwwCopyCondAddrByMultiBtn->setToolTip(QStringLiteral("D333 ★A：剪贴板 0x ∩"));
  connect(hwwCopyCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwwCopyCondAddrByMultiBtn);
  auto* memrCopyCondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址"), this);
  memrCopyCondAddrByMultiBtn->setToolTip(QStringLiteral("D334 ★A：剪贴板 0x ∩"));
  connect(memrCopyCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memrCopyCondAddrByMultiBtn);
  auto* memxCopyCondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址"), this);
  memxCopyCondAddrByMultiBtn->setToolTip(QStringLiteral("D335 ★A：剪贴板 0x ∩"));
  connect(memxCopyCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memxCopyCondAddrByMultiBtn);
  auto* softExportCondPairByMultiBtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对"), this);
  softExportCondPairByMultiBtn->setToolTip(QStringLiteral("D336 ★A：剪贴板 0x ∩"));
  connect(softExportCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softExportCondPairByMultiBtn);
  auto* hwExportCondPairByMultiBtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对"), this);
  hwExportCondPairByMultiBtn->setToolTip(QStringLiteral("D337 ★A：剪贴板 0x ∩"));
  connect(hwExportCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwExportCondPairByMultiBtn);
  auto* memExportCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对"), this);
  memExportCondPairByMultiBtn->setToolTip(QStringLiteral("D338 ★A：剪贴板 0x ∩"));
  connect(memExportCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memExportCondPairByMultiBtn);
  auto* softCopyCondPairByMultiBtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对"), this);
  softCopyCondPairByMultiBtn->setToolTip(QStringLiteral("D339 ★A：剪贴板 0x ∩"));
  connect(softCopyCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softCopyCondPairByMultiBtn);
  auto* hwCopyCondPairByMultiBtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对"), this);
  hwCopyCondPairByMultiBtn->setToolTip(QStringLiteral("D340 ★A：剪贴板 0x ∩"));
  connect(hwCopyCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwCopyCondPairByMultiBtn);
  auto* memCopyCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对"), this);
  memCopyCondPairByMultiBtn->setToolTip(QStringLiteral("D341 ★A：剪贴板 0x ∩"));
  connect(memCopyCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memCopyCondPairByMultiBtn);
  auto* hwwCopyCondPairByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对"), this);
  hwwCopyCondPairByMultiBtn->setToolTip(QStringLiteral("D342 ★A：剪贴板 0x ∩"));
  connect(hwwCopyCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwCopyCondPairByMultiBtn);
  auto* memrCopyCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对"), this);
  memrCopyCondPairByMultiBtn->setToolTip(QStringLiteral("D343 ★A：剪贴板 0x ∩"));
  connect(memrCopyCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrCopyCondPairByMultiBtn);
  auto* memxCopyCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对"), this);
  memxCopyCondPairByMultiBtn->setToolTip(QStringLiteral("D344 ★A：剪贴板 0x ∩"));
  connect(memxCopyCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxCopyCondPairByMultiBtn);
  auto* hwwExportCondPairByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对"), this);
  hwwExportCondPairByMultiBtn->setToolTip(QStringLiteral("D345 ★A：剪贴板 0x ∩"));
  connect(hwwExportCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwExportCondPairByMultiBtn);
  auto* memrExportCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对"), this);
  memrExportCondPairByMultiBtn->setToolTip(QStringLiteral("D346 ★A：剪贴板 0x ∩"));
  connect(memrExportCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrExportCondPairByMultiBtn);
  auto* memxExportCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对"), this);
  memxExportCondPairByMultiBtn->setToolTip(QStringLiteral("D347 ★A：剪贴板 0x ∩"));
  connect(memxExportCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxExportCondPairByMultiBtn);
  auto* softExportUncondPairByMultiBtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对"), this);
  softExportUncondPairByMultiBtn->setToolTip(QStringLiteral("D348 ★A：剪贴板 0x ∩"));
  connect(softExportUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softExportUncondPairByMultiBtn);
  auto* hwExportUncondPairByMultiBtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对"), this);
  hwExportUncondPairByMultiBtn->setToolTip(QStringLiteral("D349 ★A：剪贴板 0x ∩"));
  connect(hwExportUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwExportUncondPairByMultiBtn);
  auto* memExportUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对"), this);
  memExportUncondPairByMultiBtn->setToolTip(QStringLiteral("D350 ★A：剪贴板 0x ∩"));
  connect(memExportUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memExportUncondPairByMultiBtn);
  auto* softCopyUncondPairByMultiBtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对"), this);
  softCopyUncondPairByMultiBtn->setToolTip(QStringLiteral("D351 ★A：剪贴板 0x ∩"));
  connect(softCopyUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softCopyUncondPairByMultiBtn);
  auto* hwCopyUncondPairByMultiBtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对"), this);
  hwCopyUncondPairByMultiBtn->setToolTip(QStringLiteral("D352 ★A：剪贴板 0x ∩"));
  connect(hwCopyUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwCopyUncondPairByMultiBtn);
  auto* memCopyUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对"), this);
  memCopyUncondPairByMultiBtn->setToolTip(QStringLiteral("D353 ★A：剪贴板 0x ∩"));
  connect(memCopyUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memCopyUncondPairByMultiBtn);
  auto* hwwStatCondAddrByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址"), this);
  hwwStatCondAddrByMultiBtn->setToolTip(QStringLiteral("D354 ★A：剪贴板 0x ∩"));
  connect(hwwStatCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwwStatCondAddrByMultiBtn);
  auto* memrStatCondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址"), this);
  memrStatCondAddrByMultiBtn->setToolTip(QStringLiteral("D355 ★A：剪贴板 0x ∩"));
  connect(memrStatCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memrStatCondAddrByMultiBtn);
  auto* memxStatCondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址"), this);
  memxStatCondAddrByMultiBtn->setToolTip(QStringLiteral("D356 ★A：剪贴板 0x ∩"));
  connect(memxStatCondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memxStatCondAddrByMultiBtn);
  auto* softStatCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址统计有条件址"), this);
  softStatCondAddrByMultiBtn2->setToolTip(QStringLiteral("D357 ★A：剪贴板 0x ∩"));
  connect(softStatCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softStatCondAddrByMultiBtn2);
  auto* hwStatCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址统计有条件址"), this);
  hwStatCondAddrByMultiBtn2->setToolTip(QStringLiteral("D358 ★A：剪贴板 0x ∩"));
  connect(hwStatCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwStatCondAddrByMultiBtn2);
  auto* memStatCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址统计有条件址"), this);
  memStatCondAddrByMultiBtn2->setToolTip(QStringLiteral("D359 ★A：剪贴板 0x ∩"));
  connect(memStatCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memStatCondAddrByMultiBtn2);
  auto* hwwExportUncondAddrByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址"), this);
  hwwExportUncondAddrByMultiBtn->setToolTip(QStringLiteral("D360 ★A：剪贴板 0x ∩"));
  connect(hwwExportUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwwExportUncondAddrByMultiBtn);
  auto* memrExportUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址"), this);
  memrExportUncondAddrByMultiBtn->setToolTip(QStringLiteral("D361 ★A：剪贴板 0x ∩"));
  connect(memrExportUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memrExportUncondAddrByMultiBtn);
  auto* memxExportUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址"), this);
  memxExportUncondAddrByMultiBtn->setToolTip(QStringLiteral("D362 ★A：剪贴板 0x ∩"));
  connect(memxExportUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memxExportUncondAddrByMultiBtn);
  auto* softCopyUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址复制无条件址"), this);
  softCopyUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D363 ★A：剪贴板 0x ∩"));
  connect(softCopyUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softCopyUncondAddrByMultiBtn2);
  auto* hwCopyUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址复制无条件址"), this);
  hwCopyUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D364 ★A：剪贴板 0x ∩"));
  connect(hwCopyUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwCopyUncondAddrByMultiBtn2);
  auto* memCopyUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址复制无条件址"), this);
  memCopyUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D365 ★A：剪贴板 0x ∩"));
  connect(memCopyUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memCopyUncondAddrByMultiBtn2);
  auto* hwwCopyUncondAddrByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址"), this);
  hwwCopyUncondAddrByMultiBtn->setToolTip(QStringLiteral("D366 ★A：剪贴板 0x ∩"));
  connect(hwwCopyUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwwCopyUncondAddrByMultiBtn);
  auto* memrCopyUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址"), this);
  memrCopyUncondAddrByMultiBtn->setToolTip(QStringLiteral("D367 ★A：剪贴板 0x ∩"));
  connect(memrCopyUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memrCopyUncondAddrByMultiBtn);
  auto* memxCopyUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址"), this);
  memxCopyUncondAddrByMultiBtn->setToolTip(QStringLiteral("D368 ★A：剪贴板 0x ∩"));
  connect(memxCopyUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memxCopyUncondAddrByMultiBtn);
  auto* softExportCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址导出有条件行对"), this);
  softExportCondPairByMultiBtn2->setToolTip(QStringLiteral("D369 ★A：剪贴板 0x ∩"));
  connect(softExportCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softExportCondPairByMultiBtn2);
  auto* hwExportCondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址导出有条件行对"), this);
  hwExportCondPairByMultiBtn2->setToolTip(QStringLiteral("D370 ★A：剪贴板 0x ∩"));
  connect(hwExportCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwExportCondPairByMultiBtn2);
  auto* memExportCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址导出有条件行对"), this);
  memExportCondPairByMultiBtn2->setToolTip(QStringLiteral("D371 ★A：剪贴板 0x ∩"));
  connect(memExportCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memExportCondPairByMultiBtn2);
  auto* softStatCondPairByMultiBtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对"), this);
  softStatCondPairByMultiBtn->setToolTip(QStringLiteral("D372 ★A：剪贴板 0x ∩"));
  connect(softStatCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softStatCondPairByMultiBtn);
  auto* hwStatCondPairByMultiBtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对"), this);
  hwStatCondPairByMultiBtn->setToolTip(QStringLiteral("D373 ★A：剪贴板 0x ∩"));
  connect(hwStatCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwStatCondPairByMultiBtn);
  auto* memStatCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对"), this);
  memStatCondPairByMultiBtn->setToolTip(QStringLiteral("D374 ★A：剪贴板 0x ∩"));
  connect(memStatCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memStatCondPairByMultiBtn);
  auto* softStatUncondPairByMultiBtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对"), this);
  softStatUncondPairByMultiBtn->setToolTip(QStringLiteral("D375 ★A：剪贴板 0x ∩"));
  connect(softStatUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softStatUncondPairByMultiBtn);
  auto* hwStatUncondPairByMultiBtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对"), this);
  hwStatUncondPairByMultiBtn->setToolTip(QStringLiteral("D376 ★A：剪贴板 0x ∩"));
  connect(hwStatUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwStatUncondPairByMultiBtn);
  auto* memStatUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对"), this);
  memStatUncondPairByMultiBtn->setToolTip(QStringLiteral("D377 ★A：剪贴板 0x ∩"));
  connect(memStatUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memStatUncondPairByMultiBtn);
  auto* hwwCopyUncondPairByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对"), this);
  hwwCopyUncondPairByMultiBtn->setToolTip(QStringLiteral("D378 ★A：剪贴板 0x ∩"));
  connect(hwwCopyUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwCopyUncondPairByMultiBtn);
  auto* memrCopyUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对"), this);
  memrCopyUncondPairByMultiBtn->setToolTip(QStringLiteral("D379 ★A：剪贴板 0x ∩"));
  connect(memrCopyUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrCopyUncondPairByMultiBtn);
  auto* memxCopyUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对"), this);
  memxCopyUncondPairByMultiBtn->setToolTip(QStringLiteral("D380 ★A：剪贴板 0x ∩"));
  connect(memxCopyUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxCopyUncondPairByMultiBtn);
  auto* hwwExportUncondPairByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对"), this);
  hwwExportUncondPairByMultiBtn->setToolTip(QStringLiteral("D381 ★A：剪贴板 0x ∩"));
  connect(hwwExportUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwExportUncondPairByMultiBtn);
  auto* memrExportUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对"), this);
  memrExportUncondPairByMultiBtn->setToolTip(QStringLiteral("D382 ★A：剪贴板 0x ∩"));
  connect(memrExportUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrExportUncondPairByMultiBtn);
  auto* memxExportUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对"), this);
  memxExportUncondPairByMultiBtn->setToolTip(QStringLiteral("D383 ★A：剪贴板 0x ∩"));
  connect(memxExportUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxExportUncondPairByMultiBtn);
  auto* softStatCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址计数有条件行对"), this);
  softStatCondPairByMultiBtn2->setToolTip(QStringLiteral("D384 ★A：剪贴板 0x ∩"));
  connect(softStatCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softStatCondPairByMultiBtn2);
  auto* hwStatCondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址计数有条件行对"), this);
  hwStatCondPairByMultiBtn2->setToolTip(QStringLiteral("D385 ★A：剪贴板 0x ∩"));
  connect(hwStatCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwStatCondPairByMultiBtn2);
  auto* memStatCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址计数有条件行对"), this);
  memStatCondPairByMultiBtn2->setToolTip(QStringLiteral("D386 ★A：剪贴板 0x ∩"));
  connect(memStatCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memStatCondPairByMultiBtn2);
  auto* hwwStatUncondAddrByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址"), this);
  hwwStatUncondAddrByMultiBtn->setToolTip(QStringLiteral("D387 ★A：剪贴板 0x ∩"));
  connect(hwwStatUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwwStatUncondAddrByMultiBtn);
  auto* memrStatUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址"), this);
  memrStatUncondAddrByMultiBtn->setToolTip(QStringLiteral("D388 ★A：剪贴板 0x ∩"));
  connect(memrStatUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memrStatUncondAddrByMultiBtn);
  auto* memxStatUncondAddrByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址"), this);
  memxStatUncondAddrByMultiBtn->setToolTip(QStringLiteral("D389 ★A：剪贴板 0x ∩"));
  connect(memxStatUncondAddrByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memxStatUncondAddrByMultiBtn);
  auto* softCopyCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址复制有条件行对"), this);
  softCopyCondPairByMultiBtn2->setToolTip(QStringLiteral("D390 ★A：剪贴板 0x ∩"));
  connect(softCopyCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softCopyCondPairByMultiBtn2);
  auto* hwCopyCondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址复制有条件行对"), this);
  hwCopyCondPairByMultiBtn2->setToolTip(QStringLiteral("D391 ★A：剪贴板 0x ∩"));
  connect(hwCopyCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwCopyCondPairByMultiBtn2);
  auto* memCopyCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址复制有条件行对"), this);
  memCopyCondPairByMultiBtn2->setToolTip(QStringLiteral("D392 ★A：剪贴板 0x ∩"));
  connect(memCopyCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memCopyCondPairByMultiBtn2);
  auto* hwwStatCondPairByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对"), this);
  hwwStatCondPairByMultiBtn->setToolTip(QStringLiteral("D393 ★A：剪贴板 0x ∩"));
  connect(hwwStatCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwStatCondPairByMultiBtn);
  auto* memrStatCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对"), this);
  memrStatCondPairByMultiBtn->setToolTip(QStringLiteral("D394 ★A：剪贴板 0x ∩"));
  connect(memrStatCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrStatCondPairByMultiBtn);
  auto* memxStatCondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对"), this);
  memxStatCondPairByMultiBtn->setToolTip(QStringLiteral("D395 ★A：剪贴板 0x ∩"));
  connect(memxStatCondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxStatCondPairByMultiBtn);
  auto* softStatUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址统计无条件址"), this);
  softStatUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D396 ★A：剪贴板 0x ∩"));
  connect(softStatUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softStatUncondAddrByMultiBtn2);
  auto* hwStatUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址统计无条件址"), this);
  hwStatUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D397 ★A：剪贴板 0x ∩"));
  connect(hwStatUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwStatUncondAddrByMultiBtn2);
  auto* memStatUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址统计无条件址"), this);
  memStatUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D398 ★A：剪贴板 0x ∩"));
  connect(memStatUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memStatUncondAddrByMultiBtn2);
  auto* hwwCopyCondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对"), this);
  hwwCopyCondPairByMultiBtn2->setToolTip(QStringLiteral("D399 ★A：剪贴板 0x ∩"));
  connect(hwwCopyCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwCopyCondPairByMultiBtn2);
  auto* memrCopyCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对"), this);
  memrCopyCondPairByMultiBtn2->setToolTip(QStringLiteral("D400 ★A：剪贴板 0x ∩"));
  connect(memrCopyCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrCopyCondPairByMultiBtn2);
  auto* memxCopyCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对"), this);
  memxCopyCondPairByMultiBtn2->setToolTip(QStringLiteral("D401 ★A：剪贴板 0x ∩"));
  connect(memxCopyCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxCopyCondPairByMultiBtn2);
  
  auto* softExportCondPairByMultiBtn3 = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅲ"), this);
  softExportCondPairByMultiBtn3->setToolTip(QStringLiteral("D402 ★A：剪贴板 0x ∩"));
  connect(softExportCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softExportCondPairByMultiBtn3);
  auto* hwExportCondPairByMultiBtn3 = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅲ"), this);
  hwExportCondPairByMultiBtn3->setToolTip(QStringLiteral("D403 ★A：剪贴板 0x ∩"));
  connect(hwExportCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwExportCondPairByMultiBtn3);
  auto* memExportCondPairByMultiBtn3 = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅲ"), this);
  memExportCondPairByMultiBtn3->setToolTip(QStringLiteral("D404 ★A：剪贴板 0x ∩"));
  connect(memExportCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memExportCondPairByMultiBtn3);
  auto* softCopyUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址复制无条件行对Ⅱ"), this);
  softCopyUncondPairByMultiBtn2->setToolTip(QStringLiteral("D405 ★A：剪贴板 0x ∩"));
  connect(softCopyUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softCopyUncondPairByMultiBtn2);
  auto* hwCopyUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址复制无条件行对Ⅱ"), this);
  hwCopyUncondPairByMultiBtn2->setToolTip(QStringLiteral("D406 ★A：剪贴板 0x ∩"));
  connect(hwCopyUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwCopyUncondPairByMultiBtn2);
  auto* memCopyUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址复制无条件行对Ⅱ"), this);
  memCopyUncondPairByMultiBtn2->setToolTip(QStringLiteral("D407 ★A：剪贴板 0x ∩"));
  connect(memCopyUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memCopyUncondPairByMultiBtn2);
  auto* hwwCountUncondPairByMultiBtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对"), this);
  hwwCountUncondPairByMultiBtn->setToolTip(QStringLiteral("D408 ★A：剪贴板 0x ∩"));
  connect(hwwCountUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwCountUncondPairByMultiBtn);
  auto* memrCountUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对"), this);
  memrCountUncondPairByMultiBtn->setToolTip(QStringLiteral("D409 ★A：剪贴板 0x ∩"));
  connect(memrCountUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrCountUncondPairByMultiBtn);
  auto* memxCountUncondPairByMultiBtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对"), this);
  memxCountUncondPairByMultiBtn->setToolTip(QStringLiteral("D410 ★A：剪贴板 0x ∩"));
  connect(memxCountUncondPairByMultiBtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxCountUncondPairByMultiBtn);
  auto* softExportUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址导出无条件行对Ⅱ"), this);
  softExportUncondPairByMultiBtn2->setToolTip(QStringLiteral("D411 ★A：剪贴板 0x ∩"));
  connect(softExportUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softExportUncondPairByMultiBtn2);
  auto* hwExportUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址导出无条件行对Ⅱ"), this);
  hwExportUncondPairByMultiBtn2->setToolTip(QStringLiteral("D412 ★A：剪贴板 0x ∩"));
  connect(hwExportUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwExportUncondPairByMultiBtn2);
  auto* memExportUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址导出无条件行对Ⅱ"), this);
  memExportUncondPairByMultiBtn2->setToolTip(QStringLiteral("D413 ★A：剪贴板 0x ∩"));
  connect(memExportUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memExportUncondPairByMultiBtn2);
  auto* hwwExportCondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对Ⅱ"), this);
  hwwExportCondPairByMultiBtn2->setToolTip(QStringLiteral("D414 ★A：剪贴板 0x ∩"));
  connect(hwwExportCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwExportCondPairByMultiBtn2);
  auto* memrExportCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对Ⅱ"), this);
  memrExportCondPairByMultiBtn2->setToolTip(QStringLiteral("D415 ★A：剪贴板 0x ∩"));
  connect(memrExportCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrExportCondPairByMultiBtn2);
  auto* memxExportCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对Ⅱ"), this);
  memxExportCondPairByMultiBtn2->setToolTip(QStringLiteral("D416 ★A：剪贴板 0x ∩"));
  connect(memxExportCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxExportCondPairByMultiBtn2);
  auto* softCountUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址统计无条件行对Ⅱ"), this);
  softCountUncondPairByMultiBtn2->setToolTip(QStringLiteral("D417 ★A：剪贴板 0x ∩"));
  connect(softCountUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softCountUncondPairByMultiBtn2);
  auto* hwCountUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址统计无条件行对Ⅱ"), this);
  hwCountUncondPairByMultiBtn2->setToolTip(QStringLiteral("D418 ★A：剪贴板 0x ∩"));
  connect(hwCountUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwCountUncondPairByMultiBtn2);
  auto* memCountUncondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址统计无条件行对Ⅱ"), this);
  memCountUncondPairByMultiBtn2->setToolTip(QStringLiteral("D419 ★A：剪贴板 0x ∩"));
  connect(memCountUncondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memCountUncondPairByMultiBtn2);
  auto* hwwCopyUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("HW-W 按址复制无条件址Ⅱ"), this);
  hwwCopyUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D420 ★A：剪贴板 0x ∩"));
  connect(hwwCopyUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwwCopyUncondAddrByMultiBtn2);
  auto* memrCopyUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址Ⅱ"), this);
  memrCopyUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D421 ★A：剪贴板 0x ∩"));
  connect(memrCopyUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memrCopyUncondAddrByMultiBtn2);
  auto* memxCopyUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址Ⅱ"), this);
  memxCopyUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D422 ★A：剪贴板 0x ∩"));
  connect(memxCopyUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memxCopyUncondAddrByMultiBtn2);
  auto* softExportUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅱ"), this);
  softExportUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D423 ★A：剪贴板 0x ∩"));
  connect(softExportUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softExportUncondAddrByMultiBtn2);
  auto* hwExportUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅱ"), this);
  hwExportUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D424 ★A：剪贴板 0x ∩"));
  connect(hwExportUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwExportUncondAddrByMultiBtn2);
  auto* memExportUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅱ"), this);
  memExportUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D425 ★A：剪贴板 0x ∩"));
  connect(memExportUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memExportUncondAddrByMultiBtn2);
  auto* softCopyCondPairByMultiBtn3 = new QPushButton(QStringLiteral("Soft 按址复制有条件行对Ⅲ"), this);
  softCopyCondPairByMultiBtn3->setToolTip(QStringLiteral("D426 ★A：剪贴板 0x ∩"));
  connect(softCopyCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softCopyCondPairByMultiBtn3);
  auto* hwCopyCondPairByMultiBtn3 = new QPushButton(QStringLiteral("HW 按址复制有条件行对Ⅲ"), this);
  hwCopyCondPairByMultiBtn3->setToolTip(QStringLiteral("D427 ★A：剪贴板 0x ∩"));
  connect(hwCopyCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwCopyCondPairByMultiBtn3);
  auto* memCopyCondPairByMultiBtn3 = new QPushButton(QStringLiteral("Mem 按址复制有条件行对Ⅲ"), this);
  memCopyCondPairByMultiBtn3->setToolTip(QStringLiteral("D428 ★A：剪贴板 0x ∩"));
  connect(memCopyCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memCopyCondPairByMultiBtn3);
  auto* softCountCondPairByMultiBtn3 = new QPushButton(QStringLiteral("Soft 按址计数有条件行对Ⅲ"), this);
  softCountCondPairByMultiBtn3->setToolTip(QStringLiteral("D429 ★A：剪贴板 0x ∩"));
  connect(softCountCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softCountCondPairByMultiBtn3);
  auto* hwCountCondPairByMultiBtn3 = new QPushButton(QStringLiteral("HW 按址计数有条件行对Ⅲ"), this);
  hwCountCondPairByMultiBtn3->setToolTip(QStringLiteral("D430 ★A：剪贴板 0x ∩"));
  connect(hwCountCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwCountCondPairByMultiBtn3);
  auto* memCountCondPairByMultiBtn3 = new QPushButton(QStringLiteral("Mem 按址计数有条件行对Ⅲ"), this);
  memCountCondPairByMultiBtn3->setToolTip(QStringLiteral("D431 ★A：剪贴板 0x ∩"));
  connect(memCountCondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memCountCondPairByMultiBtn3);

  auto* softCopyUncondAddrByMultiBtn2b = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅱ"), this);
  softCopyUncondAddrByMultiBtn2b->setToolTip(QStringLiteral("D432 ★A：剪贴板 0x ∩"));
  connect(softCopyUncondAddrByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softCopyUncondAddrByMultiBtn2b);
  auto* hwCopyUncondAddrByMultiBtn2b = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅱ"), this);
  hwCopyUncondAddrByMultiBtn2b->setToolTip(QStringLiteral("D433 ★A：剪贴板 0x ∩"));
  connect(hwCopyUncondAddrByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwCopyUncondAddrByMultiBtn2b);
  auto* memCopyUncondAddrByMultiBtn2b = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅱ"), this);
  memCopyUncondAddrByMultiBtn2b->setToolTip(QStringLiteral("D434 ★A：剪贴板 0x ∩"));
  connect(memCopyUncondAddrByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memCopyUncondAddrByMultiBtn2b);
  auto* hwwCopyUncondPairByMultiBtn2b = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对Ⅱ"), this);
  hwwCopyUncondPairByMultiBtn2b->setToolTip(QStringLiteral("D435 ★A：剪贴板 0x ∩"));
  connect(hwwCopyUncondPairByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwCopyUncondPairByMultiBtn2b);
  auto* memrCopyUncondPairByMultiBtn2b = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对Ⅱ"), this);
  memrCopyUncondPairByMultiBtn2b->setToolTip(QStringLiteral("D436 ★A：剪贴板 0x ∩"));
  connect(memrCopyUncondPairByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrCopyUncondPairByMultiBtn2b);
  auto* memxCopyUncondPairByMultiBtn2b = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对Ⅱ"), this);
  memxCopyUncondPairByMultiBtn2b->setToolTip(QStringLiteral("D437 ★A：剪贴板 0x ∩"));
  connect(memxCopyUncondPairByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxCopyUncondPairByMultiBtn2b);
  auto* softCountUncondAddrByMultiBtn2b = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅱ"), this);
  softCountUncondAddrByMultiBtn2b->setToolTip(QStringLiteral("D438 ★A：剪贴板 0x ∩"));
  connect(softCountUncondAddrByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softCountUncondAddrByMultiBtn2b);
  auto* hwCountUncondAddrByMultiBtn2b = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅱ"), this);
  hwCountUncondAddrByMultiBtn2b->setToolTip(QStringLiteral("D439 ★A：剪贴板 0x ∩"));
  connect(hwCountUncondAddrByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwCountUncondAddrByMultiBtn2b);
  auto* memCountUncondAddrByMultiBtn2b = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅱ"), this);
  memCountUncondAddrByMultiBtn2b->setToolTip(QStringLiteral("D440 ★A：剪贴板 0x ∩"));
  connect(memCountUncondAddrByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memCountUncondAddrByMultiBtn2b);
  auto* hwwExportUncondPairByMultiBtn2b = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对Ⅱ"), this);
  hwwExportUncondPairByMultiBtn2b->setToolTip(QStringLiteral("D441 ★A：剪贴板 0x ∩"));
  connect(hwwExportUncondPairByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwExportUncondPairByMultiBtn2b);
  auto* memrExportUncondPairByMultiBtn2b = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对Ⅱ"), this);
  memrExportUncondPairByMultiBtn2b->setToolTip(QStringLiteral("D442 ★A：剪贴板 0x ∩"));
  connect(memrExportUncondPairByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memrExportUncondPairByMultiBtn2b);
  auto* memxExportUncondPairByMultiBtn2b = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对Ⅱ"), this);
  memxExportUncondPairByMultiBtn2b->setToolTip(QStringLiteral("D443 ★A：剪贴板 0x ∩"));
  connect(memxExportUncondPairByMultiBtn2b, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxExportUncondPairByMultiBtn2b);
  auto* softExportCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅱ"), this);
  softExportCondAddrByMultiBtn2->setToolTip(QStringLiteral("D444 ★A：剪贴板 0x ∩"));
  connect(softExportCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softExportCondAddrByMultiBtn2);
  auto* hwExportCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅱ"), this);
  hwExportCondAddrByMultiBtn2->setToolTip(QStringLiteral("D445 ★A：剪贴板 0x ∩"));
  connect(hwExportCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwExportCondAddrByMultiBtn2);
  auto* memExportCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅱ"), this);
  memExportCondAddrByMultiBtn2->setToolTip(QStringLiteral("D446 ★A：剪贴板 0x ∩"));
  connect(memExportCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memExportCondAddrByMultiBtn2);
  auto* softCountCondAddrByMultiBtn3 = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅲ"), this);
  softCountCondAddrByMultiBtn3->setToolTip(QStringLiteral("D447 ★A：剪贴板 0x ∩"));
  connect(softCountCondAddrByMultiBtn3, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softCountCondAddrByMultiBtn3);
  auto* hwCountCondAddrByMultiBtn3 = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅲ"), this);
  hwCountCondAddrByMultiBtn3->setToolTip(QStringLiteral("D448 ★A：剪贴板 0x ∩"));
  connect(hwCountCondAddrByMultiBtn3, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwCountCondAddrByMultiBtn3);
  auto* memCountCondAddrByMultiBtn3 = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅲ"), this);
  memCountCondAddrByMultiBtn3->setToolTip(QStringLiteral("D449 ★A：剪贴板 0x ∩"));
  connect(memCountCondAddrByMultiBtn3, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memCountCondAddrByMultiBtn3);
  auto* softCopyCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅱ"), this);
  softCopyCondAddrByMultiBtn2->setToolTip(QStringLiteral("D450 ★A：剪贴板 0x ∩"));
  connect(softCopyCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(softCopyCondAddrByMultiBtn2);
  auto* hwCopyCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅱ"), this);
  hwCopyCondAddrByMultiBtn2->setToolTip(QStringLiteral("D451 ★A：剪贴板 0x ∩"));
  connect(hwCopyCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwCopyCondAddrByMultiBtn2);
  auto* memCopyCondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅱ"), this);
  memCopyCondAddrByMultiBtn2->setToolTip(QStringLiteral("D452 ★A：剪贴板 0x ∩"));
  connect(memCopyCondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memCopyCondAddrByMultiBtn2);
  auto* softExportUncondPairByMultiBtn3 = new QPushButton(QStringLiteral("Soft 按址导出无条件行对Ⅲ"), this);
  softExportUncondPairByMultiBtn3->setToolTip(QStringLiteral("D453 ★A：剪贴板 0x ∩"));
  connect(softExportUncondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softExportUncondPairByMultiBtn3);
  auto* hwExportUncondPairByMultiBtn3 = new QPushButton(QStringLiteral("HW 按址导出无条件行对Ⅲ"), this);
  hwExportUncondPairByMultiBtn3->setToolTip(QStringLiteral("D454 ★A：剪贴板 0x ∩"));
  connect(hwExportUncondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwExportUncondPairByMultiBtn3);
  auto* memExportUncondPairByMultiBtn3 = new QPushButton(QStringLiteral("Mem 按址导出无条件行对Ⅲ"), this);
  memExportUncondPairByMultiBtn3->setToolTip(QStringLiteral("D455 ★A：剪贴板 0x ∩"));
  connect(memExportUncondPairByMultiBtn3, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memExportUncondPairByMultiBtn3);
  auto* hwwExportUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("HW-W 按址导出无条件址Ⅱ"), this);
  hwwExportUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D456 ★A：剪贴板 0x ∩"));
  connect(hwwExportUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(hwwExportUncondAddrByMultiBtn2);
  auto* memrExportUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址Ⅱ"), this);
  memrExportUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D457 ★A：剪贴板 0x ∩"));
  connect(memrExportUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memrExportUncondAddrByMultiBtn2);
  auto* memxExportUncondAddrByMultiBtn2 = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址Ⅱ"), this);
  memxExportUncondAddrByMultiBtn2->setToolTip(QStringLiteral("D458 ★A：剪贴板 0x ∩"));
  connect(memxExportUncondAddrByMultiBtn2, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(memxExportUncondAddrByMultiBtn2);
  auto* softCountCondPairByMultiBtn4 = new QPushButton(QStringLiteral("Soft 按址计数有条件行对Ⅳ"), this);
  softCountCondPairByMultiBtn4->setToolTip(QStringLiteral("D459 ★A：剪贴板 0x ∩"));
  connect(softCountCondPairByMultiBtn4, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(softCountCondPairByMultiBtn4);
  auto* hwwCountCondPairByMultiBtn2 = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对Ⅱ"), this);
  hwwCountCondPairByMultiBtn2->setToolTip(QStringLiteral("D460 ★A：剪贴板 0x ∩"));
  connect(hwwCountCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(hwwCountCondPairByMultiBtn2);
  auto* memxCountCondPairByMultiBtn2 = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对Ⅱ"), this);
  memxCountCondPairByMultiBtn2->setToolTip(QStringLiteral("D461 ★A：剪贴板 0x ∩"));
  connect(memxCountCondPairByMultiBtn2, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(memxCountCondPairByMultiBtn2);

  // D462–D491 ★A （复用既有 by-multi signal；Ⅱ/Ⅲ/Ⅳ 仅为菜单入口）
  auto* d462ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址Ⅱ"), this);
  d462ABtn->setToolTip(QStringLiteral("D462 ★A：剪贴板 0x ∩"));
  connect(d462ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d462ABtn);
  auto* d463ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址Ⅱ"), this);
  d463ABtn->setToolTip(QStringLiteral("D463 ★A：剪贴板 0x ∩"));
  connect(d463ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d463ABtn);
  auto* d464ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址Ⅱ"), this);
  d464ABtn->setToolTip(QStringLiteral("D464 ★A：剪贴板 0x ∩"));
  connect(d464ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d464ABtn);
  auto* d465ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅲ"), this);
  d465ABtn->setToolTip(QStringLiteral("D465 ★A：剪贴板 0x ∩"));
  connect(d465ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d465ABtn);
  auto* d466ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅲ"), this);
  d466ABtn->setToolTip(QStringLiteral("D466 ★A：剪贴板 0x ∩"));
  connect(d466ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d466ABtn);
  auto* d467ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅲ"), this);
  d467ABtn->setToolTip(QStringLiteral("D467 ★A：剪贴板 0x ∩"));
  connect(d467ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d467ABtn);
  auto* d468ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅱ"), this);
  d468ABtn->setToolTip(QStringLiteral("D468 ★A：剪贴板 0x ∩"));
  connect(d468ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d468ABtn);
  auto* d469ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址Ⅱ"), this);
  d469ABtn->setToolTip(QStringLiteral("D469 ★A：剪贴板 0x ∩"));
  connect(d469ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d469ABtn);
  auto* d470ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址Ⅱ"), this);
  d470ABtn->setToolTip(QStringLiteral("D470 ★A：剪贴板 0x ∩"));
  connect(d470ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d470ABtn);
  auto* d471ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对Ⅲ"), this);
  d471ABtn->setToolTip(QStringLiteral("D471 ★A：剪贴板 0x ∩"));
  connect(d471ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d471ABtn);
  auto* d472ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对Ⅲ"), this);
  d472ABtn->setToolTip(QStringLiteral("D472 ★A：剪贴板 0x ∩"));
  connect(d472ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d472ABtn);
  auto* d473ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对Ⅲ"), this);
  d473ABtn->setToolTip(QStringLiteral("D473 ★A：剪贴板 0x ∩"));
  connect(d473ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d473ABtn);
  auto* d474ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对Ⅲ"), this);
  d474ABtn->setToolTip(QStringLiteral("D474 ★A：剪贴板 0x ∩"));
  connect(d474ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d474ABtn);
  auto* d475ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对Ⅲ"), this);
  d475ABtn->setToolTip(QStringLiteral("D475 ★A：剪贴板 0x ∩"));
  connect(d475ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d475ABtn);
  auto* d476ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对Ⅲ"), this);
  d476ABtn->setToolTip(QStringLiteral("D476 ★A：剪贴板 0x ∩"));
  connect(d476ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d476ABtn);
  auto* d477ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址Ⅱ"), this);
  d477ABtn->setToolTip(QStringLiteral("D477 ★A：剪贴板 0x ∩"));
  connect(d477ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d477ABtn);
  auto* d478ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址Ⅱ"), this);
  d478ABtn->setToolTip(QStringLiteral("D478 ★A：剪贴板 0x ∩"));
  connect(d478ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d478ABtn);
  auto* d479ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址Ⅱ"), this);
  d479ABtn->setToolTip(QStringLiteral("D479 ★A：剪贴板 0x ∩"));
  connect(d479ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d479ABtn);
  auto* d480ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅳ"), this);
  d480ABtn->setToolTip(QStringLiteral("D480 ★A：剪贴板 0x ∩"));
  connect(d480ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d480ABtn);
  auto* d481ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅳ"), this);
  d481ABtn->setToolTip(QStringLiteral("D481 ★A：剪贴板 0x ∩"));
  connect(d481ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d481ABtn);
  auto* d482ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅳ"), this);
  d482ABtn->setToolTip(QStringLiteral("D482 ★A：剪贴板 0x ∩"));
  connect(d482ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d482ABtn);
  auto* d483ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对Ⅲ"), this);
  d483ABtn->setToolTip(QStringLiteral("D483 ★A：剪贴板 0x ∩"));
  connect(d483ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d483ABtn);
  auto* d484ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对Ⅲ"), this);
  d484ABtn->setToolTip(QStringLiteral("D484 ★A：剪贴板 0x ∩"));
  connect(d484ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d484ABtn);
  auto* d485ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对Ⅲ"), this);
  d485ABtn->setToolTip(QStringLiteral("D485 ★A：剪贴板 0x ∩"));
  connect(d485ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d485ABtn);
  auto* d486ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对Ⅳ"), this);
  d486ABtn->setToolTip(QStringLiteral("D486 ★A：剪贴板 0x ∩"));
  connect(d486ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d486ABtn);
  auto* d487ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对Ⅳ"), this);
  d487ABtn->setToolTip(QStringLiteral("D487 ★A：剪贴板 0x ∩"));
  connect(d487ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d487ABtn);
  auto* d488ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对Ⅳ"), this);
  d488ABtn->setToolTip(QStringLiteral("D488 ★A：剪贴板 0x ∩"));
  connect(d488ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d488ABtn);
  auto* d489ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对Ⅱ"), this);
  d489ABtn->setToolTip(QStringLiteral("D489 ★A：剪贴板 0x ∩"));
  connect(d489ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d489ABtn);
  auto* d490ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅳ"), this);
  d490ABtn->setToolTip(QStringLiteral("D490 ★A：剪贴板 0x ∩"));
  connect(d490ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d490ABtn);
  auto* d491ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对Ⅲ"), this);
  d491ABtn->setToolTip(QStringLiteral("D491 ★A：剪贴板 0x ∩"));
  connect(d491ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d491ABtn);

  // D492–D541 ★A （复用既有 by-multi signal）
  auto* d492ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅲ"), this);
  d492ABtn->setToolTip(QStringLiteral("D492 ★A：剪贴板 0x ∩"));
  connect(d492ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d492ABtn);
  auto* d493ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅲ"), this);
  d493ABtn->setToolTip(QStringLiteral("D493 ★A：剪贴板 0x ∩"));
  connect(d493ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d493ABtn);
  auto* d494ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅲ"), this);
  d494ABtn->setToolTip(QStringLiteral("D494 ★A：剪贴板 0x ∩"));
  connect(d494ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d494ABtn);
  auto* d495ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅲ"), this);
  d495ABtn->setToolTip(QStringLiteral("D495 ★A：剪贴板 0x ∩"));
  connect(d495ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d495ABtn);
  auto* d496ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅲ"), this);
  d496ABtn->setToolTip(QStringLiteral("D496 ★A：剪贴板 0x ∩"));
  connect(d496ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d496ABtn);
  auto* d497ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅲ"), this);
  d497ABtn->setToolTip(QStringLiteral("D497 ★A：剪贴板 0x ∩"));
  connect(d497ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d497ABtn);
  auto* d498ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址Ⅲ"), this);
  d498ABtn->setToolTip(QStringLiteral("D498 ★A：剪贴板 0x ∩"));
  connect(d498ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d498ABtn);
  auto* d499ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址Ⅲ"), this);
  d499ABtn->setToolTip(QStringLiteral("D499 ★A：剪贴板 0x ∩"));
  connect(d499ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d499ABtn);
  auto* d500ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址Ⅲ"), this);
  d500ABtn->setToolTip(QStringLiteral("D500 ★A：剪贴板 0x ∩"));
  connect(d500ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d500ABtn);
  auto* d501ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对Ⅲ"), this);
  d501ABtn->setToolTip(QStringLiteral("D501 ★A：剪贴板 0x ∩"));
  connect(d501ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d501ABtn);
  auto* d502ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对Ⅲ"), this);
  d502ABtn->setToolTip(QStringLiteral("D502 ★A：剪贴板 0x ∩"));
  connect(d502ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d502ABtn);
  auto* d503ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对Ⅲ"), this);
  d503ABtn->setToolTip(QStringLiteral("D503 ★A：剪贴板 0x ∩"));
  connect(d503ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d503ABtn);
  auto* d504ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对Ⅳ"), this);
  d504ABtn->setToolTip(QStringLiteral("D504 ★A：剪贴板 0x ∩"));
  connect(d504ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d504ABtn);
  auto* d505ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对Ⅳ"), this);
  d505ABtn->setToolTip(QStringLiteral("D505 ★A：剪贴板 0x ∩"));
  connect(d505ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d505ABtn);
  auto* d506ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对Ⅳ"), this);
  d506ABtn->setToolTip(QStringLiteral("D506 ★A：剪贴板 0x ∩"));
  connect(d506ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d506ABtn);
  auto* d507ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址Ⅲ"), this);
  d507ABtn->setToolTip(QStringLiteral("D507 ★A：剪贴板 0x ∩"));
  connect(d507ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d507ABtn);
  auto* d508ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址Ⅲ"), this);
  d508ABtn->setToolTip(QStringLiteral("D508 ★A：剪贴板 0x ∩"));
  connect(d508ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d508ABtn);
  auto* d509ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址Ⅲ"), this);
  d509ABtn->setToolTip(QStringLiteral("D509 ★A：剪贴板 0x ∩"));
  connect(d509ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d509ABtn);
  auto* d510ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅲ"), this);
  d510ABtn->setToolTip(QStringLiteral("D510 ★A：剪贴板 0x ∩"));
  connect(d510ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d510ABtn);
  auto* d511ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅲ"), this);
  d511ABtn->setToolTip(QStringLiteral("D511 ★A：剪贴板 0x ∩"));
  connect(d511ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d511ABtn);
  auto* d512ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅲ"), this);
  d512ABtn->setToolTip(QStringLiteral("D512 ★A：剪贴板 0x ∩"));
  connect(d512ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d512ABtn);
  auto* d513ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对Ⅴ"), this);
  d513ABtn->setToolTip(QStringLiteral("D513 ★A：剪贴板 0x ∩"));
  connect(d513ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d513ABtn);
  auto* d514ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对Ⅴ"), this);
  d514ABtn->setToolTip(QStringLiteral("D514 ★A：剪贴板 0x ∩"));
  connect(d514ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d514ABtn);
  auto* d515ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对Ⅴ"), this);
  d515ABtn->setToolTip(QStringLiteral("D515 ★A：剪贴板 0x ∩"));
  connect(d515ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d515ABtn);
  auto* d516ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅲ"), this);
  d516ABtn->setToolTip(QStringLiteral("D516 ★A：剪贴板 0x ∩"));
  connect(d516ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d516ABtn);
  auto* d517ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅲ"), this);
  d517ABtn->setToolTip(QStringLiteral("D517 ★A：剪贴板 0x ∩"));
  connect(d517ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d517ABtn);
  auto* d518ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅲ"), this);
  d518ABtn->setToolTip(QStringLiteral("D518 ★A：剪贴板 0x ∩"));
  connect(d518ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d518ABtn);
  auto* d519ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对Ⅲ"), this);
  d519ABtn->setToolTip(QStringLiteral("D519 ★A：剪贴板 0x ∩"));
  connect(d519ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d519ABtn);
  auto* d520ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对Ⅲ"), this);
  d520ABtn->setToolTip(QStringLiteral("D520 ★A：剪贴板 0x ∩"));
  connect(d520ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d520ABtn);
  auto* d521ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对Ⅲ"), this);
  d521ABtn->setToolTip(QStringLiteral("D521 ★A：剪贴板 0x ∩"));
  connect(d521ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d521ABtn);
  auto* d522ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对Ⅲ"), this);
  d522ABtn->setToolTip(QStringLiteral("D522 ★A：剪贴板 0x ∩"));
  connect(d522ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d522ABtn);
  auto* d523ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对Ⅲ"), this);
  d523ABtn->setToolTip(QStringLiteral("D523 ★A：剪贴板 0x ∩"));
  connect(d523ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d523ABtn);
  auto* d524ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对Ⅲ"), this);
  d524ABtn->setToolTip(QStringLiteral("D524 ★A：剪贴板 0x ∩"));
  connect(d524ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d524ABtn);
  auto* d525ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对Ⅲ"), this);
  d525ABtn->setToolTip(QStringLiteral("D525 ★A：剪贴板 0x ∩"));
  connect(d525ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d525ABtn);
  auto* d526ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对Ⅲ"), this);
  d526ABtn->setToolTip(QStringLiteral("D526 ★A：剪贴板 0x ∩"));
  connect(d526ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d526ABtn);
  auto* d527ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对Ⅲ"), this);
  d527ABtn->setToolTip(QStringLiteral("D527 ★A：剪贴板 0x ∩"));
  connect(d527ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d527ABtn);
  auto* d528ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅴ"), this);
  d528ABtn->setToolTip(QStringLiteral("D528 ★A：剪贴板 0x ∩"));
  connect(d528ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d528ABtn);
  auto* d529ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅴ"), this);
  d529ABtn->setToolTip(QStringLiteral("D529 ★A：剪贴板 0x ∩"));
  connect(d529ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d529ABtn);
  auto* d530ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅴ"), this);
  d530ABtn->setToolTip(QStringLiteral("D530 ★A：剪贴板 0x ∩"));
  connect(d530ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d530ABtn);
  auto* d531ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对Ⅴ"), this);
  d531ABtn->setToolTip(QStringLiteral("D531 ★A：剪贴板 0x ∩"));
  connect(d531ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d531ABtn);
  auto* d532ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对Ⅴ"), this);
  d532ABtn->setToolTip(QStringLiteral("D532 ★A：剪贴板 0x ∩"));
  connect(d532ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d532ABtn);
  auto* d533ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对Ⅴ"), this);
  d533ABtn->setToolTip(QStringLiteral("D533 ★A：剪贴板 0x ∩"));
  connect(d533ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d533ABtn);
  auto* d534ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对Ⅳ"), this);
  d534ABtn->setToolTip(QStringLiteral("D534 ★A：剪贴板 0x ∩"));
  connect(d534ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d534ABtn);
  auto* d535ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对Ⅳ"), this);
  d535ABtn->setToolTip(QStringLiteral("D535 ★A：剪贴板 0x ∩"));
  connect(d535ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d535ABtn);
  auto* d536ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对Ⅳ"), this);
  d536ABtn->setToolTip(QStringLiteral("D536 ★A：剪贴板 0x ∩"));
  connect(d536ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d536ABtn);
  auto* d537ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅴ"), this);
  d537ABtn->setToolTip(QStringLiteral("D537 ★A：剪贴板 0x ∩"));
  connect(d537ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d537ABtn);
  auto* d538ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址Ⅲ"), this);
  d538ABtn->setToolTip(QStringLiteral("D538 ★A：剪贴板 0x ∩"));
  connect(d538ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d538ABtn);
  auto* d539ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址Ⅲ"), this);
  d539ABtn->setToolTip(QStringLiteral("D539 ★A：剪贴板 0x ∩"));
  connect(d539ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d539ABtn);
  auto* d540ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址Ⅲ"), this);
  d540ABtn->setToolTip(QStringLiteral("D540 ★A：剪贴板 0x ∩"));
  connect(d540ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d540ABtn);
  auto* d541ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅳ"), this);
  d541ABtn->setToolTip(QStringLiteral("D541 ★A：剪贴板 0x ∩"));
  connect(d541ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d541ABtn);

  // D542–D621 ★A
  auto* d542ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅵ"), this);
  d542ABtn->setToolTip(QStringLiteral("D542 ★A"));
  connect(d542ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d542ABtn);
  auto* d543ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅵ"), this);
  d543ABtn->setToolTip(QStringLiteral("D543 ★A"));
  connect(d543ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d543ABtn);
  auto* d544ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅵ"), this);
  d544ABtn->setToolTip(QStringLiteral("D544 ★A"));
  connect(d544ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d544ABtn);
  auto* d545ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅵ"), this);
  d545ABtn->setToolTip(QStringLiteral("D545 ★A"));
  connect(d545ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d545ABtn);
  auto* d546ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅵ"), this);
  d546ABtn->setToolTip(QStringLiteral("D546 ★A"));
  connect(d546ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d546ABtn);
  auto* d547ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅵ"), this);
  d547ABtn->setToolTip(QStringLiteral("D547 ★A"));
  connect(d547ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d547ABtn);
  auto* d548ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅵ"), this);
  d548ABtn->setToolTip(QStringLiteral("D548 ★A"));
  connect(d548ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d548ABtn);
  auto* d549ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅵ"), this);
  d549ABtn->setToolTip(QStringLiteral("D549 ★A"));
  connect(d549ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d549ABtn);
  auto* d550ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅵ"), this);
  d550ABtn->setToolTip(QStringLiteral("D550 ★A"));
  connect(d550ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d550ABtn);
  auto* d551ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对Ⅵ"), this);
  d551ABtn->setToolTip(QStringLiteral("D551 ★A"));
  connect(d551ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d551ABtn);
  auto* d552ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对Ⅵ"), this);
  d552ABtn->setToolTip(QStringLiteral("D552 ★A"));
  connect(d552ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d552ABtn);
  auto* d553ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对Ⅵ"), this);
  d553ABtn->setToolTip(QStringLiteral("D553 ★A"));
  connect(d553ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d553ABtn);
  auto* d554ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对Ⅵ"), this);
  d554ABtn->setToolTip(QStringLiteral("D554 ★A"));
  connect(d554ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d554ABtn);
  auto* d555ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对Ⅵ"), this);
  d555ABtn->setToolTip(QStringLiteral("D555 ★A"));
  connect(d555ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d555ABtn);
  auto* d556ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对Ⅵ"), this);
  d556ABtn->setToolTip(QStringLiteral("D556 ★A"));
  connect(d556ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d556ABtn);
  auto* d557ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对Ⅵ"), this);
  d557ABtn->setToolTip(QStringLiteral("D557 ★A"));
  connect(d557ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d557ABtn);
  auto* d558ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对Ⅵ"), this);
  d558ABtn->setToolTip(QStringLiteral("D558 ★A"));
  connect(d558ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d558ABtn);
  auto* d559ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对Ⅵ"), this);
  d559ABtn->setToolTip(QStringLiteral("D559 ★A"));
  connect(d559ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d559ABtn);
  auto* d560ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅵ"), this);
  d560ABtn->setToolTip(QStringLiteral("D560 ★A"));
  connect(d560ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d560ABtn);
  auto* d561ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅵ"), this);
  d561ABtn->setToolTip(QStringLiteral("D561 ★A"));
  connect(d561ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d561ABtn);
  auto* d562ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅵ"), this);
  d562ABtn->setToolTip(QStringLiteral("D562 ★A"));
  connect(d562ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d562ABtn);
  auto* d563ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅵ"), this);
  d563ABtn->setToolTip(QStringLiteral("D563 ★A"));
  connect(d563ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d563ABtn);
  auto* d564ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅵ"), this);
  d564ABtn->setToolTip(QStringLiteral("D564 ★A"));
  connect(d564ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d564ABtn);
  auto* d565ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅵ"), this);
  d565ABtn->setToolTip(QStringLiteral("D565 ★A"));
  connect(d565ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d565ABtn);
  auto* d566ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅵ"), this);
  d566ABtn->setToolTip(QStringLiteral("D566 ★A"));
  connect(d566ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d566ABtn);
  auto* d567ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅵ"), this);
  d567ABtn->setToolTip(QStringLiteral("D567 ★A"));
  connect(d567ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d567ABtn);
  auto* d568ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅵ"), this);
  d568ABtn->setToolTip(QStringLiteral("D568 ★A"));
  connect(d568ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d568ABtn);
  auto* d569ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对Ⅵ"), this);
  d569ABtn->setToolTip(QStringLiteral("D569 ★A"));
  connect(d569ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d569ABtn);
  auto* d570ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对Ⅵ"), this);
  d570ABtn->setToolTip(QStringLiteral("D570 ★A"));
  connect(d570ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d570ABtn);
  auto* d571ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对Ⅵ"), this);
  d571ABtn->setToolTip(QStringLiteral("D571 ★A"));
  connect(d571ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d571ABtn);
  auto* d572ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对Ⅵ"), this);
  d572ABtn->setToolTip(QStringLiteral("D572 ★A"));
  connect(d572ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d572ABtn);
  auto* d573ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对Ⅵ"), this);
  d573ABtn->setToolTip(QStringLiteral("D573 ★A"));
  connect(d573ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d573ABtn);
  auto* d574ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对Ⅵ"), this);
  d574ABtn->setToolTip(QStringLiteral("D574 ★A"));
  connect(d574ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d574ABtn);
  auto* d575ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅵ"), this);
  d575ABtn->setToolTip(QStringLiteral("D575 ★A"));
  connect(d575ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d575ABtn);
  auto* d576ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅵ"), this);
  d576ABtn->setToolTip(QStringLiteral("D576 ★A"));
  connect(d576ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d576ABtn);
  auto* d577ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅵ"), this);
  d577ABtn->setToolTip(QStringLiteral("D577 ★A"));
  connect(d577ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d577ABtn);
  auto* d578ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址Ⅵ"), this);
  d578ABtn->setToolTip(QStringLiteral("D578 ★A"));
  connect(d578ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d578ABtn);
  auto* d579ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址Ⅵ"), this);
  d579ABtn->setToolTip(QStringLiteral("D579 ★A"));
  connect(d579ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d579ABtn);
  auto* d580ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址Ⅵ"), this);
  d580ABtn->setToolTip(QStringLiteral("D580 ★A"));
  connect(d580ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d580ABtn);
  auto* d581ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址Ⅵ"), this);
  d581ABtn->setToolTip(QStringLiteral("D581 ★A"));
  connect(d581ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d581ABtn);
  auto* d582ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址Ⅵ"), this);
  d582ABtn->setToolTip(QStringLiteral("D582 ★A"));
  connect(d582ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d582ABtn);
  auto* d583ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址Ⅵ"), this);
  d583ABtn->setToolTip(QStringLiteral("D583 ★A"));
  connect(d583ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d583ABtn);
  auto* d584ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址Ⅵ"), this);
  d584ABtn->setToolTip(QStringLiteral("D584 ★A"));
  connect(d584ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d584ABtn);
  auto* d585ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址Ⅵ"), this);
  d585ABtn->setToolTip(QStringLiteral("D585 ★A"));
  connect(d585ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d585ABtn);
  auto* d586ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址Ⅵ"), this);
  d586ABtn->setToolTip(QStringLiteral("D586 ★A"));
  connect(d586ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d586ABtn);
  auto* d587ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对Ⅵ"), this);
  d587ABtn->setToolTip(QStringLiteral("D587 ★A"));
  connect(d587ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d587ABtn);
  auto* d588ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对Ⅵ"), this);
  d588ABtn->setToolTip(QStringLiteral("D588 ★A"));
  connect(d588ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d588ABtn);
  auto* d589ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对Ⅵ"), this);
  d589ABtn->setToolTip(QStringLiteral("D589 ★A"));
  connect(d589ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d589ABtn);
  auto* d590ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对Ⅵ"), this);
  d590ABtn->setToolTip(QStringLiteral("D590 ★A"));
  connect(d590ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d590ABtn);
  auto* d591ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对Ⅵ"), this);
  d591ABtn->setToolTip(QStringLiteral("D591 ★A"));
  connect(d591ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d591ABtn);
  auto* d592ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对Ⅵ"), this);
  d592ABtn->setToolTip(QStringLiteral("D592 ★A"));
  connect(d592ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d592ABtn);
  auto* d593ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对Ⅵ"), this);
  d593ABtn->setToolTip(QStringLiteral("D593 ★A"));
  connect(d593ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d593ABtn);
  auto* d594ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对Ⅵ"), this);
  d594ABtn->setToolTip(QStringLiteral("D594 ★A"));
  connect(d594ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d594ABtn);
  auto* d595ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对Ⅵ"), this);
  d595ABtn->setToolTip(QStringLiteral("D595 ★A"));
  connect(d595ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d595ABtn);
  auto* d596ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址Ⅵ"), this);
  d596ABtn->setToolTip(QStringLiteral("D596 ★A"));
  connect(d596ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d596ABtn);
  auto* d597ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址Ⅵ"), this);
  d597ABtn->setToolTip(QStringLiteral("D597 ★A"));
  connect(d597ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d597ABtn);
  auto* d598ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址Ⅵ"), this);
  d598ABtn->setToolTip(QStringLiteral("D598 ★A"));
  connect(d598ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d598ABtn);
  auto* d599ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅵ"), this);
  d599ABtn->setToolTip(QStringLiteral("D599 ★A"));
  connect(d599ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d599ABtn);
  auto* d600ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址Ⅵ"), this);
  d600ABtn->setToolTip(QStringLiteral("D600 ★A"));
  connect(d600ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d600ABtn);
  auto* d601ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址Ⅵ"), this);
  d601ABtn->setToolTip(QStringLiteral("D601 ★A"));
  connect(d601ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d601ABtn);
  auto* d602ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对Ⅵ"), this);
  d602ABtn->setToolTip(QStringLiteral("D602 ★A"));
  connect(d602ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d602ABtn);
  auto* d603ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对Ⅵ"), this);
  d603ABtn->setToolTip(QStringLiteral("D603 ★A"));
  connect(d603ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d603ABtn);
  auto* d604ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对Ⅵ"), this);
  d604ABtn->setToolTip(QStringLiteral("D604 ★A"));
  connect(d604ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d604ABtn);
  auto* d605ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对Ⅵ"), this);
  d605ABtn->setToolTip(QStringLiteral("D605 ★A"));
  connect(d605ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d605ABtn);
  auto* d606ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对Ⅵ"), this);
  d606ABtn->setToolTip(QStringLiteral("D606 ★A"));
  connect(d606ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d606ABtn);
  auto* d607ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对Ⅵ"), this);
  d607ABtn->setToolTip(QStringLiteral("D607 ★A"));
  connect(d607ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d607ABtn);
  auto* d608ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对Ⅵ"), this);
  d608ABtn->setToolTip(QStringLiteral("D608 ★A"));
  connect(d608ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d608ABtn);
  auto* d609ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对Ⅵ"), this);
  d609ABtn->setToolTip(QStringLiteral("D609 ★A"));
  connect(d609ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d609ABtn);
  auto* d610ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对Ⅵ"), this);
  d610ABtn->setToolTip(QStringLiteral("D610 ★A"));
  connect(d610ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d610ABtn);
  auto* d611ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅵ"), this);
  d611ABtn->setToolTip(QStringLiteral("D611 ★A"));
  connect(d611ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d611ABtn);
  auto* d612ABtn = new QPushButton(QStringLiteral("HW 按址统计行Ⅵ"), this);
  d612ABtn->setToolTip(QStringLiteral("D612 ★A"));
  connect(d612ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d612ABtn);
  auto* d613ABtn = new QPushButton(QStringLiteral("Mem 按址统计行Ⅵ"), this);
  d613ABtn->setToolTip(QStringLiteral("D613 ★A"));
  connect(d613ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d613ABtn);
  auto* d614ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅵ"), this);
  d614ABtn->setToolTip(QStringLiteral("D614 ★A"));
  connect(d614ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d614ABtn);
  auto* d615ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅵ"), this);
  d615ABtn->setToolTip(QStringLiteral("D615 ★A"));
  connect(d615ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d615ABtn);
  auto* d616ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅵ"), this);
  d616ABtn->setToolTip(QStringLiteral("D616 ★A"));
  connect(d616ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d616ABtn);
  auto* d617ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅵ"), this);
  d617ABtn->setToolTip(QStringLiteral("D617 ★A"));
  connect(d617ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d617ABtn);
  auto* d618ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅵ"), this);
  d618ABtn->setToolTip(QStringLiteral("D618 ★A"));
  connect(d618ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d618ABtn);
  auto* d619ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅵ"), this);
  d619ABtn->setToolTip(QStringLiteral("D619 ★A"));
  connect(d619ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d619ABtn);
  auto* d620ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅵ"), this);
  d620ABtn->setToolTip(QStringLiteral("D620 ★A"));
  connect(d620ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d620ABtn);
  auto* d621ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅵ"), this);
  d621ABtn->setToolTip(QStringLiteral("D621 ★A"));
  connect(d621ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d621ABtn);

  // D622–D701 ★A
  auto* d622ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅶ"), this);
  d622ABtn->setToolTip(QStringLiteral("D622 ★A"));
  connect(d622ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d622ABtn);
  auto* d623ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅶ"), this);
  d623ABtn->setToolTip(QStringLiteral("D623 ★A"));
  connect(d623ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d623ABtn);
  auto* d624ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅶ"), this);
  d624ABtn->setToolTip(QStringLiteral("D624 ★A"));
  connect(d624ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d624ABtn);
  auto* d625ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅶ"), this);
  d625ABtn->setToolTip(QStringLiteral("D625 ★A"));
  connect(d625ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d625ABtn);
  auto* d626ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅶ"), this);
  d626ABtn->setToolTip(QStringLiteral("D626 ★A"));
  connect(d626ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d626ABtn);
  auto* d627ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅶ"), this);
  d627ABtn->setToolTip(QStringLiteral("D627 ★A"));
  connect(d627ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d627ABtn);
  auto* d628ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅶ"), this);
  d628ABtn->setToolTip(QStringLiteral("D628 ★A"));
  connect(d628ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d628ABtn);
  auto* d629ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行Ⅶ"), this);
  d629ABtn->setToolTip(QStringLiteral("D629 ★A"));
  connect(d629ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d629ABtn);
  auto* d630ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行Ⅶ"), this);
  d630ABtn->setToolTip(QStringLiteral("D630 ★A"));
  connect(d630ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d630ABtn);
  auto* d631ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行Ⅶ"), this);
  d631ABtn->setToolTip(QStringLiteral("D631 ★A"));
  connect(d631ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d631ABtn);
  auto* d632ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅶ"), this);
  d632ABtn->setToolTip(QStringLiteral("D632 ★A"));
  connect(d632ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d632ABtn);
  auto* d633ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅶ"), this);
  d633ABtn->setToolTip(QStringLiteral("D633 ★A"));
  connect(d633ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d633ABtn);
  auto* d634ABtn = new QPushButton(QStringLiteral("Mem 按址复制址Ⅶ"), this);
  d634ABtn->setToolTip(QStringLiteral("D634 ★A"));
  connect(d634ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d634ABtn);
  auto* d635ABtn = new QPushButton(QStringLiteral("Soft 按址导出址Ⅶ"), this);
  d635ABtn->setToolTip(QStringLiteral("D635 ★A"));
  connect(d635ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d635ABtn);
  auto* d636ABtn = new QPushButton(QStringLiteral("HW 按址导出址Ⅶ"), this);
  d636ABtn->setToolTip(QStringLiteral("D636 ★A"));
  connect(d636ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d636ABtn);
  auto* d637ABtn = new QPushButton(QStringLiteral("Mem 按址导出址Ⅶ"), this);
  d637ABtn->setToolTip(QStringLiteral("D637 ★A"));
  connect(d637ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d637ABtn);
  auto* d638ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行Ⅶ"), this);
  d638ABtn->setToolTip(QStringLiteral("D638 ★A"));
  connect(d638ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d638ABtn);
  auto* d639ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行Ⅶ"), this);
  d639ABtn->setToolTip(QStringLiteral("D639 ★A"));
  connect(d639ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d639ABtn);
  auto* d640ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行Ⅶ"), this);
  d640ABtn->setToolTip(QStringLiteral("D640 ★A"));
  connect(d640ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d640ABtn);
  auto* d641ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行Ⅶ"), this);
  d641ABtn->setToolTip(QStringLiteral("D641 ★A"));
  connect(d641ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d641ABtn);
  auto* d642ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行Ⅶ"), this);
  d642ABtn->setToolTip(QStringLiteral("D642 ★A"));
  connect(d642ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d642ABtn);
  auto* d643ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行Ⅶ"), this);
  d643ABtn->setToolTip(QStringLiteral("D643 ★A"));
  connect(d643ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d643ABtn);
  auto* d644ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址Ⅶ"), this);
  d644ABtn->setToolTip(QStringLiteral("D644 ★A"));
  connect(d644ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d644ABtn);
  auto* d645ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址Ⅶ"), this);
  d645ABtn->setToolTip(QStringLiteral("D645 ★A"));
  connect(d645ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d645ABtn);
  auto* d646ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址Ⅶ"), this);
  d646ABtn->setToolTip(QStringLiteral("D646 ★A"));
  connect(d646ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d646ABtn);
  auto* d647ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行Ⅶ"), this);
  d647ABtn->setToolTip(QStringLiteral("D647 ★A"));
  connect(d647ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d647ABtn);
  auto* d648ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行Ⅶ"), this);
  d648ABtn->setToolTip(QStringLiteral("D648 ★A"));
  connect(d648ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d648ABtn);
  auto* d649ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行Ⅶ"), this);
  d649ABtn->setToolTip(QStringLiteral("D649 ★A"));
  connect(d649ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d649ABtn);
  auto* d650ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行Ⅶ"), this);
  d650ABtn->setToolTip(QStringLiteral("D650 ★A"));
  connect(d650ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d650ABtn);
  auto* d651ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行Ⅶ"), this);
  d651ABtn->setToolTip(QStringLiteral("D651 ★A"));
  connect(d651ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d651ABtn);
  auto* d652ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行Ⅶ"), this);
  d652ABtn->setToolTip(QStringLiteral("D652 ★A"));
  connect(d652ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d652ABtn);
  auto* d653ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行Ⅶ"), this);
  d653ABtn->setToolTip(QStringLiteral("D653 ★A"));
  connect(d653ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d653ABtn);
  auto* d654ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行Ⅶ"), this);
  d654ABtn->setToolTip(QStringLiteral("D654 ★A"));
  connect(d654ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d654ABtn);
  auto* d655ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行Ⅶ"), this);
  d655ABtn->setToolTip(QStringLiteral("D655 ★A"));
  connect(d655ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d655ABtn);
  auto* d656ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行Ⅶ"), this);
  d656ABtn->setToolTip(QStringLiteral("D656 ★A"));
  connect(d656ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d656ABtn);
  auto* d657ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行Ⅶ"), this);
  d657ABtn->setToolTip(QStringLiteral("D657 ★A"));
  connect(d657ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d657ABtn);
  auto* d658ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行Ⅶ"), this);
  d658ABtn->setToolTip(QStringLiteral("D658 ★A"));
  connect(d658ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d658ABtn);
  auto* d659ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行Ⅶ"), this);
  d659ABtn->setToolTip(QStringLiteral("D659 ★A"));
  connect(d659ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d659ABtn);
  auto* d660ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行Ⅶ"), this);
  d660ABtn->setToolTip(QStringLiteral("D660 ★A"));
  connect(d660ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d660ABtn);
  auto* d661ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行Ⅶ"), this);
  d661ABtn->setToolTip(QStringLiteral("D661 ★A"));
  connect(d661ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d661ABtn);
  auto* d662ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行Ⅶ"), this);
  d662ABtn->setToolTip(QStringLiteral("D662 ★A"));
  connect(d662ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d662ABtn);
  auto* d663ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行Ⅶ"), this);
  d663ABtn->setToolTip(QStringLiteral("D663 ★A"));
  connect(d663ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d663ABtn);
  auto* d664ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行Ⅶ"), this);
  d664ABtn->setToolTip(QStringLiteral("D664 ★A"));
  connect(d664ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d664ABtn);
  auto* d665ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行Ⅶ"), this);
  d665ABtn->setToolTip(QStringLiteral("D665 ★A"));
  connect(d665ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d665ABtn);
  auto* d666ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行Ⅶ"), this);
  d666ABtn->setToolTip(QStringLiteral("D666 ★A"));
  connect(d666ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d666ABtn);
  auto* d667ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行Ⅶ"), this);
  d667ABtn->setToolTip(QStringLiteral("D667 ★A"));
  connect(d667ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d667ABtn);
  auto* d668ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行Ⅶ"), this);
  d668ABtn->setToolTip(QStringLiteral("D668 ★A"));
  connect(d668ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d668ABtn);
  auto* d669ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行Ⅶ"), this);
  d669ABtn->setToolTip(QStringLiteral("D669 ★A"));
  connect(d669ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d669ABtn);
  auto* d670ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行Ⅶ"), this);
  d670ABtn->setToolTip(QStringLiteral("D670 ★A"));
  connect(d670ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d670ABtn);
  auto* d671ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行Ⅶ"), this);
  d671ABtn->setToolTip(QStringLiteral("D671 ★A"));
  connect(d671ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d671ABtn);
  auto* d672ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅶ"), this);
  d672ABtn->setToolTip(QStringLiteral("D672 ★A"));
  connect(d672ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d672ABtn);
  auto* d673ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅶ"), this);
  d673ABtn->setToolTip(QStringLiteral("D673 ★A"));
  connect(d673ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d673ABtn);
  auto* d674ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅶ"), this);
  d674ABtn->setToolTip(QStringLiteral("D674 ★A"));
  connect(d674ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d674ABtn);
  auto* d675ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅶ"), this);
  d675ABtn->setToolTip(QStringLiteral("D675 ★A"));
  connect(d675ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d675ABtn);
  auto* d676ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅶ"), this);
  d676ABtn->setToolTip(QStringLiteral("D676 ★A"));
  connect(d676ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d676ABtn);
  auto* d677ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅶ"), this);
  d677ABtn->setToolTip(QStringLiteral("D677 ★A"));
  connect(d677ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d677ABtn);
  auto* d678ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅶ"), this);
  d678ABtn->setToolTip(QStringLiteral("D678 ★A"));
  connect(d678ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d678ABtn);
  auto* d679ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅶ"), this);
  d679ABtn->setToolTip(QStringLiteral("D679 ★A"));
  connect(d679ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d679ABtn);
  auto* d680ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅶ"), this);
  d680ABtn->setToolTip(QStringLiteral("D680 ★A"));
  connect(d680ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d680ABtn);
  auto* d681ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅶ"), this);
  d681ABtn->setToolTip(QStringLiteral("D681 ★A"));
  connect(d681ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d681ABtn);
  auto* d682ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅶ"), this);
  d682ABtn->setToolTip(QStringLiteral("D682 ★A"));
  connect(d682ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d682ABtn);
  auto* d683ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅶ"), this);
  d683ABtn->setToolTip(QStringLiteral("D683 ★A"));
  connect(d683ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d683ABtn);
  auto* d684ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅶ"), this);
  d684ABtn->setToolTip(QStringLiteral("D684 ★A"));
  connect(d684ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d684ABtn);
  auto* d685ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅶ"), this);
  d685ABtn->setToolTip(QStringLiteral("D685 ★A"));
  connect(d685ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d685ABtn);
  auto* d686ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅶ"), this);
  d686ABtn->setToolTip(QStringLiteral("D686 ★A"));
  connect(d686ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d686ABtn);
  auto* d687ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行Ⅶ"), this);
  d687ABtn->setToolTip(QStringLiteral("D687 ★A"));
  connect(d687ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d687ABtn);
  auto* d688ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行Ⅶ"), this);
  d688ABtn->setToolTip(QStringLiteral("D688 ★A"));
  connect(d688ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d688ABtn);
  auto* d689ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行Ⅶ"), this);
  d689ABtn->setToolTip(QStringLiteral("D689 ★A"));
  connect(d689ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d689ABtn);
  auto* d690ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行Ⅶ"), this);
  d690ABtn->setToolTip(QStringLiteral("D690 ★A"));
  connect(d690ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d690ABtn);
  auto* d691ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行Ⅶ"), this);
  d691ABtn->setToolTip(QStringLiteral("D691 ★A"));
  connect(d691ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d691ABtn);
  auto* d692ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行Ⅶ"), this);
  d692ABtn->setToolTip(QStringLiteral("D692 ★A"));
  connect(d692ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d692ABtn);
  auto* d693ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅶ"), this);
  d693ABtn->setToolTip(QStringLiteral("D693 ★A"));
  connect(d693ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d693ABtn);
  auto* d694ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅶ"), this);
  d694ABtn->setToolTip(QStringLiteral("D694 ★A"));
  connect(d694ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d694ABtn);
  auto* d695ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅶ"), this);
  d695ABtn->setToolTip(QStringLiteral("D695 ★A"));
  connect(d695ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d695ABtn);
  auto* d696ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅶ"), this);
  d696ABtn->setToolTip(QStringLiteral("D696 ★A"));
  connect(d696ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d696ABtn);
  auto* d697ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址Ⅶ"), this);
  d697ABtn->setToolTip(QStringLiteral("D697 ★A"));
  connect(d697ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d697ABtn);
  auto* d698ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址Ⅶ"), this);
  d698ABtn->setToolTip(QStringLiteral("D698 ★A"));
  connect(d698ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d698ABtn);
  auto* d699ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅶ"), this);
  d699ABtn->setToolTip(QStringLiteral("D699 ★A"));
  connect(d699ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d699ABtn);
  auto* d700ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅶ"), this);
  d700ABtn->setToolTip(QStringLiteral("D700 ★A"));
  connect(d700ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d700ABtn);
  auto* d701ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅶ"), this);
  d701ABtn->setToolTip(QStringLiteral("D701 ★A"));
  connect(d701ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d701ABtn);

  // D702–D781 ★A
  auto* d702ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅷ"), this);
  d702ABtn->setToolTip(QStringLiteral("D702 ★A"));
  connect(d702ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d702ABtn);
  auto* d703ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅷ"), this);
  d703ABtn->setToolTip(QStringLiteral("D703 ★A"));
  connect(d703ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d703ABtn);
  auto* d704ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅷ"), this);
  d704ABtn->setToolTip(QStringLiteral("D704 ★A"));
  connect(d704ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d704ABtn);
  auto* d705ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅷ"), this);
  d705ABtn->setToolTip(QStringLiteral("D705 ★A"));
  connect(d705ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d705ABtn);
  auto* d706ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅷ"), this);
  d706ABtn->setToolTip(QStringLiteral("D706 ★A"));
  connect(d706ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d706ABtn);
  auto* d707ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅷ"), this);
  d707ABtn->setToolTip(QStringLiteral("D707 ★A"));
  connect(d707ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d707ABtn);
  auto* d708ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅷ"), this);
  d708ABtn->setToolTip(QStringLiteral("D708 ★A"));
  connect(d708ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d708ABtn);
  auto* d709ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行Ⅷ"), this);
  d709ABtn->setToolTip(QStringLiteral("D709 ★A"));
  connect(d709ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d709ABtn);
  auto* d710ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行Ⅷ"), this);
  d710ABtn->setToolTip(QStringLiteral("D710 ★A"));
  connect(d710ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d710ABtn);
  auto* d711ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行Ⅷ"), this);
  d711ABtn->setToolTip(QStringLiteral("D711 ★A"));
  connect(d711ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d711ABtn);
  auto* d712ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅷ"), this);
  d712ABtn->setToolTip(QStringLiteral("D712 ★A"));
  connect(d712ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d712ABtn);
  auto* d713ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅷ"), this);
  d713ABtn->setToolTip(QStringLiteral("D713 ★A"));
  connect(d713ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d713ABtn);
  auto* d714ABtn = new QPushButton(QStringLiteral("Mem 按址复制址Ⅷ"), this);
  d714ABtn->setToolTip(QStringLiteral("D714 ★A"));
  connect(d714ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d714ABtn);
  auto* d715ABtn = new QPushButton(QStringLiteral("Soft 按址导出址Ⅷ"), this);
  d715ABtn->setToolTip(QStringLiteral("D715 ★A"));
  connect(d715ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d715ABtn);
  auto* d716ABtn = new QPushButton(QStringLiteral("HW 按址导出址Ⅷ"), this);
  d716ABtn->setToolTip(QStringLiteral("D716 ★A"));
  connect(d716ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d716ABtn);
  auto* d717ABtn = new QPushButton(QStringLiteral("Mem 按址导出址Ⅷ"), this);
  d717ABtn->setToolTip(QStringLiteral("D717 ★A"));
  connect(d717ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d717ABtn);
  auto* d718ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行Ⅷ"), this);
  d718ABtn->setToolTip(QStringLiteral("D718 ★A"));
  connect(d718ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d718ABtn);
  auto* d719ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行Ⅷ"), this);
  d719ABtn->setToolTip(QStringLiteral("D719 ★A"));
  connect(d719ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d719ABtn);
  auto* d720ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行Ⅷ"), this);
  d720ABtn->setToolTip(QStringLiteral("D720 ★A"));
  connect(d720ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d720ABtn);
  auto* d721ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行Ⅷ"), this);
  d721ABtn->setToolTip(QStringLiteral("D721 ★A"));
  connect(d721ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d721ABtn);
  auto* d722ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行Ⅷ"), this);
  d722ABtn->setToolTip(QStringLiteral("D722 ★A"));
  connect(d722ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d722ABtn);
  auto* d723ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行Ⅷ"), this);
  d723ABtn->setToolTip(QStringLiteral("D723 ★A"));
  connect(d723ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d723ABtn);
  auto* d724ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址Ⅷ"), this);
  d724ABtn->setToolTip(QStringLiteral("D724 ★A"));
  connect(d724ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d724ABtn);
  auto* d725ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址Ⅷ"), this);
  d725ABtn->setToolTip(QStringLiteral("D725 ★A"));
  connect(d725ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d725ABtn);
  auto* d726ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址Ⅷ"), this);
  d726ABtn->setToolTip(QStringLiteral("D726 ★A"));
  connect(d726ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d726ABtn);
  auto* d727ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行Ⅷ"), this);
  d727ABtn->setToolTip(QStringLiteral("D727 ★A"));
  connect(d727ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d727ABtn);
  auto* d728ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行Ⅷ"), this);
  d728ABtn->setToolTip(QStringLiteral("D728 ★A"));
  connect(d728ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d728ABtn);
  auto* d729ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行Ⅷ"), this);
  d729ABtn->setToolTip(QStringLiteral("D729 ★A"));
  connect(d729ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d729ABtn);
  auto* d730ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行Ⅷ"), this);
  d730ABtn->setToolTip(QStringLiteral("D730 ★A"));
  connect(d730ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d730ABtn);
  auto* d731ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行Ⅷ"), this);
  d731ABtn->setToolTip(QStringLiteral("D731 ★A"));
  connect(d731ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d731ABtn);
  auto* d732ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行Ⅷ"), this);
  d732ABtn->setToolTip(QStringLiteral("D732 ★A"));
  connect(d732ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d732ABtn);
  auto* d733ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行Ⅷ"), this);
  d733ABtn->setToolTip(QStringLiteral("D733 ★A"));
  connect(d733ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d733ABtn);
  auto* d734ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行Ⅷ"), this);
  d734ABtn->setToolTip(QStringLiteral("D734 ★A"));
  connect(d734ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d734ABtn);
  auto* d735ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行Ⅷ"), this);
  d735ABtn->setToolTip(QStringLiteral("D735 ★A"));
  connect(d735ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d735ABtn);
  auto* d736ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行Ⅷ"), this);
  d736ABtn->setToolTip(QStringLiteral("D736 ★A"));
  connect(d736ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d736ABtn);
  auto* d737ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行Ⅷ"), this);
  d737ABtn->setToolTip(QStringLiteral("D737 ★A"));
  connect(d737ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d737ABtn);
  auto* d738ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行Ⅷ"), this);
  d738ABtn->setToolTip(QStringLiteral("D738 ★A"));
  connect(d738ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d738ABtn);
  auto* d739ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行Ⅷ"), this);
  d739ABtn->setToolTip(QStringLiteral("D739 ★A"));
  connect(d739ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d739ABtn);
  auto* d740ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行Ⅷ"), this);
  d740ABtn->setToolTip(QStringLiteral("D740 ★A"));
  connect(d740ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d740ABtn);
  auto* d741ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行Ⅷ"), this);
  d741ABtn->setToolTip(QStringLiteral("D741 ★A"));
  connect(d741ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d741ABtn);
  auto* d742ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行Ⅷ"), this);
  d742ABtn->setToolTip(QStringLiteral("D742 ★A"));
  connect(d742ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d742ABtn);
  auto* d743ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行Ⅷ"), this);
  d743ABtn->setToolTip(QStringLiteral("D743 ★A"));
  connect(d743ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d743ABtn);
  auto* d744ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行Ⅷ"), this);
  d744ABtn->setToolTip(QStringLiteral("D744 ★A"));
  connect(d744ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d744ABtn);
  auto* d745ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行Ⅷ"), this);
  d745ABtn->setToolTip(QStringLiteral("D745 ★A"));
  connect(d745ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d745ABtn);
  auto* d746ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行Ⅷ"), this);
  d746ABtn->setToolTip(QStringLiteral("D746 ★A"));
  connect(d746ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d746ABtn);
  auto* d747ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行Ⅷ"), this);
  d747ABtn->setToolTip(QStringLiteral("D747 ★A"));
  connect(d747ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d747ABtn);
  auto* d748ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行Ⅷ"), this);
  d748ABtn->setToolTip(QStringLiteral("D748 ★A"));
  connect(d748ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d748ABtn);
  auto* d749ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行Ⅷ"), this);
  d749ABtn->setToolTip(QStringLiteral("D749 ★A"));
  connect(d749ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d749ABtn);
  auto* d750ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行Ⅷ"), this);
  d750ABtn->setToolTip(QStringLiteral("D750 ★A"));
  connect(d750ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d750ABtn);
  auto* d751ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行Ⅷ"), this);
  d751ABtn->setToolTip(QStringLiteral("D751 ★A"));
  connect(d751ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d751ABtn);
  auto* d752ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅷ"), this);
  d752ABtn->setToolTip(QStringLiteral("D752 ★A"));
  connect(d752ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d752ABtn);
  auto* d753ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅷ"), this);
  d753ABtn->setToolTip(QStringLiteral("D753 ★A"));
  connect(d753ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d753ABtn);
  auto* d754ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅷ"), this);
  d754ABtn->setToolTip(QStringLiteral("D754 ★A"));
  connect(d754ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d754ABtn);
  auto* d755ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅷ"), this);
  d755ABtn->setToolTip(QStringLiteral("D755 ★A"));
  connect(d755ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d755ABtn);
  auto* d756ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅷ"), this);
  d756ABtn->setToolTip(QStringLiteral("D756 ★A"));
  connect(d756ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d756ABtn);
  auto* d757ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅷ"), this);
  d757ABtn->setToolTip(QStringLiteral("D757 ★A"));
  connect(d757ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d757ABtn);
  auto* d758ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅷ"), this);
  d758ABtn->setToolTip(QStringLiteral("D758 ★A"));
  connect(d758ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d758ABtn);
  auto* d759ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅷ"), this);
  d759ABtn->setToolTip(QStringLiteral("D759 ★A"));
  connect(d759ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d759ABtn);
  auto* d760ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅷ"), this);
  d760ABtn->setToolTip(QStringLiteral("D760 ★A"));
  connect(d760ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d760ABtn);
  auto* d761ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅷ"), this);
  d761ABtn->setToolTip(QStringLiteral("D761 ★A"));
  connect(d761ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d761ABtn);
  auto* d762ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅷ"), this);
  d762ABtn->setToolTip(QStringLiteral("D762 ★A"));
  connect(d762ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d762ABtn);
  auto* d763ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅷ"), this);
  d763ABtn->setToolTip(QStringLiteral("D763 ★A"));
  connect(d763ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d763ABtn);
  auto* d764ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅷ"), this);
  d764ABtn->setToolTip(QStringLiteral("D764 ★A"));
  connect(d764ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d764ABtn);
  auto* d765ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅷ"), this);
  d765ABtn->setToolTip(QStringLiteral("D765 ★A"));
  connect(d765ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d765ABtn);
  auto* d766ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅷ"), this);
  d766ABtn->setToolTip(QStringLiteral("D766 ★A"));
  connect(d766ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d766ABtn);
  auto* d767ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行Ⅷ"), this);
  d767ABtn->setToolTip(QStringLiteral("D767 ★A"));
  connect(d767ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d767ABtn);
  auto* d768ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行Ⅷ"), this);
  d768ABtn->setToolTip(QStringLiteral("D768 ★A"));
  connect(d768ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d768ABtn);
  auto* d769ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行Ⅷ"), this);
  d769ABtn->setToolTip(QStringLiteral("D769 ★A"));
  connect(d769ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d769ABtn);
  auto* d770ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行Ⅷ"), this);
  d770ABtn->setToolTip(QStringLiteral("D770 ★A"));
  connect(d770ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d770ABtn);
  auto* d771ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行Ⅷ"), this);
  d771ABtn->setToolTip(QStringLiteral("D771 ★A"));
  connect(d771ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d771ABtn);
  auto* d772ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行Ⅷ"), this);
  d772ABtn->setToolTip(QStringLiteral("D772 ★A"));
  connect(d772ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d772ABtn);
  auto* d773ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅷ"), this);
  d773ABtn->setToolTip(QStringLiteral("D773 ★A"));
  connect(d773ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d773ABtn);
  auto* d774ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅷ"), this);
  d774ABtn->setToolTip(QStringLiteral("D774 ★A"));
  connect(d774ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d774ABtn);
  auto* d775ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅷ"), this);
  d775ABtn->setToolTip(QStringLiteral("D775 ★A"));
  connect(d775ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d775ABtn);
  auto* d776ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅷ"), this);
  d776ABtn->setToolTip(QStringLiteral("D776 ★A"));
  connect(d776ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d776ABtn);
  auto* d777ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址Ⅷ"), this);
  d777ABtn->setToolTip(QStringLiteral("D777 ★A"));
  connect(d777ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d777ABtn);
  auto* d778ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址Ⅷ"), this);
  d778ABtn->setToolTip(QStringLiteral("D778 ★A"));
  connect(d778ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d778ABtn);
  auto* d779ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅷ"), this);
  d779ABtn->setToolTip(QStringLiteral("D779 ★A"));
  connect(d779ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d779ABtn);
  auto* d780ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅷ"), this);
  d780ABtn->setToolTip(QStringLiteral("D780 ★A"));
  connect(d780ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d780ABtn);
  auto* d781ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅷ"), this);
  d781ABtn->setToolTip(QStringLiteral("D781 ★A"));
  connect(d781ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d781ABtn);

  // D782–D861 ★A
  auto* d782ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅸ"), this);
  d782ABtn->setToolTip(QStringLiteral("D782 ★A"));
  connect(d782ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d782ABtn);
  auto* d783ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅸ"), this);
  d783ABtn->setToolTip(QStringLiteral("D783 ★A"));
  connect(d783ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d783ABtn);
  auto* d784ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅸ"), this);
  d784ABtn->setToolTip(QStringLiteral("D784 ★A"));
  connect(d784ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d784ABtn);
  auto* d785ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅸ"), this);
  d785ABtn->setToolTip(QStringLiteral("D785 ★A"));
  connect(d785ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d785ABtn);
  auto* d786ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅸ"), this);
  d786ABtn->setToolTip(QStringLiteral("D786 ★A"));
  connect(d786ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d786ABtn);
  auto* d787ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅸ"), this);
  d787ABtn->setToolTip(QStringLiteral("D787 ★A"));
  connect(d787ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d787ABtn);
  auto* d788ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅸ"), this);
  d788ABtn->setToolTip(QStringLiteral("D788 ★A"));
  connect(d788ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d788ABtn);
  auto* d789ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行Ⅸ"), this);
  d789ABtn->setToolTip(QStringLiteral("D789 ★A"));
  connect(d789ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d789ABtn);
  auto* d790ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行Ⅸ"), this);
  d790ABtn->setToolTip(QStringLiteral("D790 ★A"));
  connect(d790ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d790ABtn);
  auto* d791ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行Ⅸ"), this);
  d791ABtn->setToolTip(QStringLiteral("D791 ★A"));
  connect(d791ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d791ABtn);
  auto* d792ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅸ"), this);
  d792ABtn->setToolTip(QStringLiteral("D792 ★A"));
  connect(d792ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d792ABtn);
  auto* d793ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅸ"), this);
  d793ABtn->setToolTip(QStringLiteral("D793 ★A"));
  connect(d793ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d793ABtn);
  auto* d794ABtn = new QPushButton(QStringLiteral("Mem 按址复制址Ⅸ"), this);
  d794ABtn->setToolTip(QStringLiteral("D794 ★A"));
  connect(d794ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d794ABtn);
  auto* d795ABtn = new QPushButton(QStringLiteral("Soft 按址导出址Ⅸ"), this);
  d795ABtn->setToolTip(QStringLiteral("D795 ★A"));
  connect(d795ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d795ABtn);
  auto* d796ABtn = new QPushButton(QStringLiteral("HW 按址导出址Ⅸ"), this);
  d796ABtn->setToolTip(QStringLiteral("D796 ★A"));
  connect(d796ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d796ABtn);
  auto* d797ABtn = new QPushButton(QStringLiteral("Mem 按址导出址Ⅸ"), this);
  d797ABtn->setToolTip(QStringLiteral("D797 ★A"));
  connect(d797ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d797ABtn);
  auto* d798ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行Ⅸ"), this);
  d798ABtn->setToolTip(QStringLiteral("D798 ★A"));
  connect(d798ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d798ABtn);
  auto* d799ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行Ⅸ"), this);
  d799ABtn->setToolTip(QStringLiteral("D799 ★A"));
  connect(d799ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d799ABtn);
  auto* d800ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行Ⅸ"), this);
  d800ABtn->setToolTip(QStringLiteral("D800 ★A"));
  connect(d800ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d800ABtn);
  auto* d801ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行Ⅸ"), this);
  d801ABtn->setToolTip(QStringLiteral("D801 ★A"));
  connect(d801ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d801ABtn);
  auto* d802ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行Ⅸ"), this);
  d802ABtn->setToolTip(QStringLiteral("D802 ★A"));
  connect(d802ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d802ABtn);
  auto* d803ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行Ⅸ"), this);
  d803ABtn->setToolTip(QStringLiteral("D803 ★A"));
  connect(d803ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d803ABtn);
  auto* d804ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址Ⅸ"), this);
  d804ABtn->setToolTip(QStringLiteral("D804 ★A"));
  connect(d804ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d804ABtn);
  auto* d805ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址Ⅸ"), this);
  d805ABtn->setToolTip(QStringLiteral("D805 ★A"));
  connect(d805ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d805ABtn);
  auto* d806ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址Ⅸ"), this);
  d806ABtn->setToolTip(QStringLiteral("D806 ★A"));
  connect(d806ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d806ABtn);
  auto* d807ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行Ⅸ"), this);
  d807ABtn->setToolTip(QStringLiteral("D807 ★A"));
  connect(d807ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d807ABtn);
  auto* d808ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行Ⅸ"), this);
  d808ABtn->setToolTip(QStringLiteral("D808 ★A"));
  connect(d808ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d808ABtn);
  auto* d809ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行Ⅸ"), this);
  d809ABtn->setToolTip(QStringLiteral("D809 ★A"));
  connect(d809ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d809ABtn);
  auto* d810ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行Ⅸ"), this);
  d810ABtn->setToolTip(QStringLiteral("D810 ★A"));
  connect(d810ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d810ABtn);
  auto* d811ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行Ⅸ"), this);
  d811ABtn->setToolTip(QStringLiteral("D811 ★A"));
  connect(d811ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d811ABtn);
  auto* d812ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行Ⅸ"), this);
  d812ABtn->setToolTip(QStringLiteral("D812 ★A"));
  connect(d812ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d812ABtn);
  auto* d813ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行Ⅸ"), this);
  d813ABtn->setToolTip(QStringLiteral("D813 ★A"));
  connect(d813ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d813ABtn);
  auto* d814ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行Ⅸ"), this);
  d814ABtn->setToolTip(QStringLiteral("D814 ★A"));
  connect(d814ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d814ABtn);
  auto* d815ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行Ⅸ"), this);
  d815ABtn->setToolTip(QStringLiteral("D815 ★A"));
  connect(d815ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d815ABtn);
  auto* d816ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行Ⅸ"), this);
  d816ABtn->setToolTip(QStringLiteral("D816 ★A"));
  connect(d816ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d816ABtn);
  auto* d817ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行Ⅸ"), this);
  d817ABtn->setToolTip(QStringLiteral("D817 ★A"));
  connect(d817ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d817ABtn);
  auto* d818ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行Ⅸ"), this);
  d818ABtn->setToolTip(QStringLiteral("D818 ★A"));
  connect(d818ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d818ABtn);
  auto* d819ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行Ⅸ"), this);
  d819ABtn->setToolTip(QStringLiteral("D819 ★A"));
  connect(d819ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d819ABtn);
  auto* d820ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行Ⅸ"), this);
  d820ABtn->setToolTip(QStringLiteral("D820 ★A"));
  connect(d820ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d820ABtn);
  auto* d821ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行Ⅸ"), this);
  d821ABtn->setToolTip(QStringLiteral("D821 ★A"));
  connect(d821ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d821ABtn);
  auto* d822ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行Ⅸ"), this);
  d822ABtn->setToolTip(QStringLiteral("D822 ★A"));
  connect(d822ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d822ABtn);
  auto* d823ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行Ⅸ"), this);
  d823ABtn->setToolTip(QStringLiteral("D823 ★A"));
  connect(d823ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d823ABtn);
  auto* d824ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行Ⅸ"), this);
  d824ABtn->setToolTip(QStringLiteral("D824 ★A"));
  connect(d824ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d824ABtn);
  auto* d825ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行Ⅸ"), this);
  d825ABtn->setToolTip(QStringLiteral("D825 ★A"));
  connect(d825ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d825ABtn);
  auto* d826ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行Ⅸ"), this);
  d826ABtn->setToolTip(QStringLiteral("D826 ★A"));
  connect(d826ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d826ABtn);
  auto* d827ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行Ⅸ"), this);
  d827ABtn->setToolTip(QStringLiteral("D827 ★A"));
  connect(d827ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d827ABtn);
  auto* d828ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行Ⅸ"), this);
  d828ABtn->setToolTip(QStringLiteral("D828 ★A"));
  connect(d828ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d828ABtn);
  auto* d829ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行Ⅸ"), this);
  d829ABtn->setToolTip(QStringLiteral("D829 ★A"));
  connect(d829ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d829ABtn);
  auto* d830ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行Ⅸ"), this);
  d830ABtn->setToolTip(QStringLiteral("D830 ★A"));
  connect(d830ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d830ABtn);
  auto* d831ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行Ⅸ"), this);
  d831ABtn->setToolTip(QStringLiteral("D831 ★A"));
  connect(d831ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d831ABtn);
  auto* d832ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅸ"), this);
  d832ABtn->setToolTip(QStringLiteral("D832 ★A"));
  connect(d832ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d832ABtn);
  auto* d833ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅸ"), this);
  d833ABtn->setToolTip(QStringLiteral("D833 ★A"));
  connect(d833ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d833ABtn);
  auto* d834ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅸ"), this);
  d834ABtn->setToolTip(QStringLiteral("D834 ★A"));
  connect(d834ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d834ABtn);
  auto* d835ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅸ"), this);
  d835ABtn->setToolTip(QStringLiteral("D835 ★A"));
  connect(d835ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d835ABtn);
  auto* d836ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅸ"), this);
  d836ABtn->setToolTip(QStringLiteral("D836 ★A"));
  connect(d836ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d836ABtn);
  auto* d837ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅸ"), this);
  d837ABtn->setToolTip(QStringLiteral("D837 ★A"));
  connect(d837ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d837ABtn);
  auto* d838ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅸ"), this);
  d838ABtn->setToolTip(QStringLiteral("D838 ★A"));
  connect(d838ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d838ABtn);
  auto* d839ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅸ"), this);
  d839ABtn->setToolTip(QStringLiteral("D839 ★A"));
  connect(d839ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d839ABtn);
  auto* d840ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅸ"), this);
  d840ABtn->setToolTip(QStringLiteral("D840 ★A"));
  connect(d840ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d840ABtn);
  auto* d841ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅸ"), this);
  d841ABtn->setToolTip(QStringLiteral("D841 ★A"));
  connect(d841ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d841ABtn);
  auto* d842ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅸ"), this);
  d842ABtn->setToolTip(QStringLiteral("D842 ★A"));
  connect(d842ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d842ABtn);
  auto* d843ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅸ"), this);
  d843ABtn->setToolTip(QStringLiteral("D843 ★A"));
  connect(d843ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d843ABtn);
  auto* d844ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅸ"), this);
  d844ABtn->setToolTip(QStringLiteral("D844 ★A"));
  connect(d844ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d844ABtn);
  auto* d845ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅸ"), this);
  d845ABtn->setToolTip(QStringLiteral("D845 ★A"));
  connect(d845ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d845ABtn);
  auto* d846ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅸ"), this);
  d846ABtn->setToolTip(QStringLiteral("D846 ★A"));
  connect(d846ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d846ABtn);
  auto* d847ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行Ⅸ"), this);
  d847ABtn->setToolTip(QStringLiteral("D847 ★A"));
  connect(d847ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d847ABtn);
  auto* d848ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行Ⅸ"), this);
  d848ABtn->setToolTip(QStringLiteral("D848 ★A"));
  connect(d848ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d848ABtn);
  auto* d849ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行Ⅸ"), this);
  d849ABtn->setToolTip(QStringLiteral("D849 ★A"));
  connect(d849ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d849ABtn);
  auto* d850ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行Ⅸ"), this);
  d850ABtn->setToolTip(QStringLiteral("D850 ★A"));
  connect(d850ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d850ABtn);
  auto* d851ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行Ⅸ"), this);
  d851ABtn->setToolTip(QStringLiteral("D851 ★A"));
  connect(d851ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d851ABtn);
  auto* d852ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行Ⅸ"), this);
  d852ABtn->setToolTip(QStringLiteral("D852 ★A"));
  connect(d852ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d852ABtn);
  auto* d853ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅸ"), this);
  d853ABtn->setToolTip(QStringLiteral("D853 ★A"));
  connect(d853ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d853ABtn);
  auto* d854ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅸ"), this);
  d854ABtn->setToolTip(QStringLiteral("D854 ★A"));
  connect(d854ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d854ABtn);
  auto* d855ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅸ"), this);
  d855ABtn->setToolTip(QStringLiteral("D855 ★A"));
  connect(d855ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d855ABtn);
  auto* d856ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅸ"), this);
  d856ABtn->setToolTip(QStringLiteral("D856 ★A"));
  connect(d856ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d856ABtn);
  auto* d857ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址Ⅸ"), this);
  d857ABtn->setToolTip(QStringLiteral("D857 ★A"));
  connect(d857ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d857ABtn);
  auto* d858ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址Ⅸ"), this);
  d858ABtn->setToolTip(QStringLiteral("D858 ★A"));
  connect(d858ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d858ABtn);
  auto* d859ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅸ"), this);
  d859ABtn->setToolTip(QStringLiteral("D859 ★A"));
  connect(d859ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d859ABtn);
  auto* d860ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅸ"), this);
  d860ABtn->setToolTip(QStringLiteral("D860 ★A"));
  connect(d860ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d860ABtn);
  auto* d861ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅸ"), this);
  d861ABtn->setToolTip(QStringLiteral("D861 ★A"));
  connect(d861ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d861ABtn);

  // D862–D961 ★A
  auto* d862ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅹ"), this);
  d862ABtn->setToolTip(QStringLiteral("D862 ★A"));
  connect(d862ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d862ABtn);
  auto* d863ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅹ"), this);
  d863ABtn->setToolTip(QStringLiteral("D863 ★A"));
  connect(d863ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d863ABtn);
  auto* d864ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅹ"), this);
  d864ABtn->setToolTip(QStringLiteral("D864 ★A"));
  connect(d864ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d864ABtn);
  auto* d865ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅹ"), this);
  d865ABtn->setToolTip(QStringLiteral("D865 ★A"));
  connect(d865ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d865ABtn);
  auto* d866ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅹ"), this);
  d866ABtn->setToolTip(QStringLiteral("D866 ★A"));
  connect(d866ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d866ABtn);
  auto* d867ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅹ"), this);
  d867ABtn->setToolTip(QStringLiteral("D867 ★A"));
  connect(d867ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d867ABtn);
  auto* d868ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅹ"), this);
  d868ABtn->setToolTip(QStringLiteral("D868 ★A"));
  connect(d868ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d868ABtn);
  auto* d869ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行Ⅹ"), this);
  d869ABtn->setToolTip(QStringLiteral("D869 ★A"));
  connect(d869ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d869ABtn);
  auto* d870ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行Ⅹ"), this);
  d870ABtn->setToolTip(QStringLiteral("D870 ★A"));
  connect(d870ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d870ABtn);
  auto* d871ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行Ⅹ"), this);
  d871ABtn->setToolTip(QStringLiteral("D871 ★A"));
  connect(d871ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d871ABtn);
  auto* d872ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅹ"), this);
  d872ABtn->setToolTip(QStringLiteral("D872 ★A"));
  connect(d872ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d872ABtn);
  auto* d873ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅹ"), this);
  d873ABtn->setToolTip(QStringLiteral("D873 ★A"));
  connect(d873ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d873ABtn);
  auto* d874ABtn = new QPushButton(QStringLiteral("Mem 按址复制址Ⅹ"), this);
  d874ABtn->setToolTip(QStringLiteral("D874 ★A"));
  connect(d874ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d874ABtn);
  auto* d875ABtn = new QPushButton(QStringLiteral("Soft 按址导出址Ⅹ"), this);
  d875ABtn->setToolTip(QStringLiteral("D875 ★A"));
  connect(d875ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d875ABtn);
  auto* d876ABtn = new QPushButton(QStringLiteral("HW 按址导出址Ⅹ"), this);
  d876ABtn->setToolTip(QStringLiteral("D876 ★A"));
  connect(d876ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d876ABtn);
  auto* d877ABtn = new QPushButton(QStringLiteral("Mem 按址导出址Ⅹ"), this);
  d877ABtn->setToolTip(QStringLiteral("D877 ★A"));
  connect(d877ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d877ABtn);
  auto* d878ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行Ⅹ"), this);
  d878ABtn->setToolTip(QStringLiteral("D878 ★A"));
  connect(d878ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d878ABtn);
  auto* d879ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行Ⅹ"), this);
  d879ABtn->setToolTip(QStringLiteral("D879 ★A"));
  connect(d879ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d879ABtn);
  auto* d880ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行Ⅹ"), this);
  d880ABtn->setToolTip(QStringLiteral("D880 ★A"));
  connect(d880ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d880ABtn);
  auto* d881ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行Ⅹ"), this);
  d881ABtn->setToolTip(QStringLiteral("D881 ★A"));
  connect(d881ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d881ABtn);
  auto* d882ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行Ⅹ"), this);
  d882ABtn->setToolTip(QStringLiteral("D882 ★A"));
  connect(d882ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d882ABtn);
  auto* d883ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行Ⅹ"), this);
  d883ABtn->setToolTip(QStringLiteral("D883 ★A"));
  connect(d883ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d883ABtn);
  auto* d884ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址Ⅹ"), this);
  d884ABtn->setToolTip(QStringLiteral("D884 ★A"));
  connect(d884ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d884ABtn);
  auto* d885ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址Ⅹ"), this);
  d885ABtn->setToolTip(QStringLiteral("D885 ★A"));
  connect(d885ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d885ABtn);
  auto* d886ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址Ⅹ"), this);
  d886ABtn->setToolTip(QStringLiteral("D886 ★A"));
  connect(d886ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d886ABtn);
  auto* d887ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行Ⅹ"), this);
  d887ABtn->setToolTip(QStringLiteral("D887 ★A"));
  connect(d887ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d887ABtn);
  auto* d888ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行Ⅹ"), this);
  d888ABtn->setToolTip(QStringLiteral("D888 ★A"));
  connect(d888ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d888ABtn);
  auto* d889ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行Ⅹ"), this);
  d889ABtn->setToolTip(QStringLiteral("D889 ★A"));
  connect(d889ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d889ABtn);
  auto* d890ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行Ⅹ"), this);
  d890ABtn->setToolTip(QStringLiteral("D890 ★A"));
  connect(d890ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d890ABtn);
  auto* d891ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行Ⅹ"), this);
  d891ABtn->setToolTip(QStringLiteral("D891 ★A"));
  connect(d891ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d891ABtn);
  auto* d892ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行Ⅹ"), this);
  d892ABtn->setToolTip(QStringLiteral("D892 ★A"));
  connect(d892ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d892ABtn);
  auto* d893ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行Ⅹ"), this);
  d893ABtn->setToolTip(QStringLiteral("D893 ★A"));
  connect(d893ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d893ABtn);
  auto* d894ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行Ⅹ"), this);
  d894ABtn->setToolTip(QStringLiteral("D894 ★A"));
  connect(d894ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d894ABtn);
  auto* d895ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行Ⅹ"), this);
  d895ABtn->setToolTip(QStringLiteral("D895 ★A"));
  connect(d895ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d895ABtn);
  auto* d896ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行Ⅹ"), this);
  d896ABtn->setToolTip(QStringLiteral("D896 ★A"));
  connect(d896ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d896ABtn);
  auto* d897ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行Ⅹ"), this);
  d897ABtn->setToolTip(QStringLiteral("D897 ★A"));
  connect(d897ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d897ABtn);
  auto* d898ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行Ⅹ"), this);
  d898ABtn->setToolTip(QStringLiteral("D898 ★A"));
  connect(d898ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d898ABtn);
  auto* d899ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行Ⅹ"), this);
  d899ABtn->setToolTip(QStringLiteral("D899 ★A"));
  connect(d899ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d899ABtn);
  auto* d900ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行Ⅹ"), this);
  d900ABtn->setToolTip(QStringLiteral("D900 ★A"));
  connect(d900ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d900ABtn);
  auto* d901ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行Ⅹ"), this);
  d901ABtn->setToolTip(QStringLiteral("D901 ★A"));
  connect(d901ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d901ABtn);
  auto* d902ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行Ⅹ"), this);
  d902ABtn->setToolTip(QStringLiteral("D902 ★A"));
  connect(d902ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d902ABtn);
  auto* d903ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行Ⅹ"), this);
  d903ABtn->setToolTip(QStringLiteral("D903 ★A"));
  connect(d903ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d903ABtn);
  auto* d904ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行Ⅹ"), this);
  d904ABtn->setToolTip(QStringLiteral("D904 ★A"));
  connect(d904ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d904ABtn);
  auto* d905ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行Ⅹ"), this);
  d905ABtn->setToolTip(QStringLiteral("D905 ★A"));
  connect(d905ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d905ABtn);
  auto* d906ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行Ⅹ"), this);
  d906ABtn->setToolTip(QStringLiteral("D906 ★A"));
  connect(d906ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d906ABtn);
  auto* d907ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行Ⅹ"), this);
  d907ABtn->setToolTip(QStringLiteral("D907 ★A"));
  connect(d907ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d907ABtn);
  auto* d908ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行Ⅹ"), this);
  d908ABtn->setToolTip(QStringLiteral("D908 ★A"));
  connect(d908ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d908ABtn);
  auto* d909ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行Ⅹ"), this);
  d909ABtn->setToolTip(QStringLiteral("D909 ★A"));
  connect(d909ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d909ABtn);
  auto* d910ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行Ⅹ"), this);
  d910ABtn->setToolTip(QStringLiteral("D910 ★A"));
  connect(d910ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d910ABtn);
  auto* d911ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行Ⅹ"), this);
  d911ABtn->setToolTip(QStringLiteral("D911 ★A"));
  connect(d911ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d911ABtn);
  auto* d912ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅹ"), this);
  d912ABtn->setToolTip(QStringLiteral("D912 ★A"));
  connect(d912ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d912ABtn);
  auto* d913ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅹ"), this);
  d913ABtn->setToolTip(QStringLiteral("D913 ★A"));
  connect(d913ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d913ABtn);
  auto* d914ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅹ"), this);
  d914ABtn->setToolTip(QStringLiteral("D914 ★A"));
  connect(d914ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d914ABtn);
  auto* d915ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅹ"), this);
  d915ABtn->setToolTip(QStringLiteral("D915 ★A"));
  connect(d915ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d915ABtn);
  auto* d916ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅹ"), this);
  d916ABtn->setToolTip(QStringLiteral("D916 ★A"));
  connect(d916ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d916ABtn);
  auto* d917ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅹ"), this);
  d917ABtn->setToolTip(QStringLiteral("D917 ★A"));
  connect(d917ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d917ABtn);
  auto* d918ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅹ"), this);
  d918ABtn->setToolTip(QStringLiteral("D918 ★A"));
  connect(d918ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d918ABtn);
  auto* d919ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅹ"), this);
  d919ABtn->setToolTip(QStringLiteral("D919 ★A"));
  connect(d919ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d919ABtn);
  auto* d920ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅹ"), this);
  d920ABtn->setToolTip(QStringLiteral("D920 ★A"));
  connect(d920ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d920ABtn);
  auto* d921ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅹ"), this);
  d921ABtn->setToolTip(QStringLiteral("D921 ★A"));
  connect(d921ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d921ABtn);
  auto* d922ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅹ"), this);
  d922ABtn->setToolTip(QStringLiteral("D922 ★A"));
  connect(d922ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d922ABtn);
  auto* d923ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅹ"), this);
  d923ABtn->setToolTip(QStringLiteral("D923 ★A"));
  connect(d923ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d923ABtn);
  auto* d924ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅹ"), this);
  d924ABtn->setToolTip(QStringLiteral("D924 ★A"));
  connect(d924ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d924ABtn);
  auto* d925ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅹ"), this);
  d925ABtn->setToolTip(QStringLiteral("D925 ★A"));
  connect(d925ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d925ABtn);
  auto* d926ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅹ"), this);
  d926ABtn->setToolTip(QStringLiteral("D926 ★A"));
  connect(d926ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d926ABtn);
  auto* d927ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行Ⅹ"), this);
  d927ABtn->setToolTip(QStringLiteral("D927 ★A"));
  connect(d927ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d927ABtn);
  auto* d928ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行Ⅹ"), this);
  d928ABtn->setToolTip(QStringLiteral("D928 ★A"));
  connect(d928ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d928ABtn);
  auto* d929ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行Ⅹ"), this);
  d929ABtn->setToolTip(QStringLiteral("D929 ★A"));
  connect(d929ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d929ABtn);
  auto* d930ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行Ⅹ"), this);
  d930ABtn->setToolTip(QStringLiteral("D930 ★A"));
  connect(d930ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d930ABtn);
  auto* d931ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行Ⅹ"), this);
  d931ABtn->setToolTip(QStringLiteral("D931 ★A"));
  connect(d931ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d931ABtn);
  auto* d932ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行Ⅹ"), this);
  d932ABtn->setToolTip(QStringLiteral("D932 ★A"));
  connect(d932ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d932ABtn);
  auto* d933ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅹ"), this);
  d933ABtn->setToolTip(QStringLiteral("D933 ★A"));
  connect(d933ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d933ABtn);
  auto* d934ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅹ"), this);
  d934ABtn->setToolTip(QStringLiteral("D934 ★A"));
  connect(d934ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d934ABtn);
  auto* d935ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅹ"), this);
  d935ABtn->setToolTip(QStringLiteral("D935 ★A"));
  connect(d935ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d935ABtn);
  auto* d936ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅹ"), this);
  d936ABtn->setToolTip(QStringLiteral("D936 ★A"));
  connect(d936ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d936ABtn);
  auto* d937ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址Ⅹ"), this);
  d937ABtn->setToolTip(QStringLiteral("D937 ★A"));
  connect(d937ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d937ABtn);
  auto* d938ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址Ⅹ"), this);
  d938ABtn->setToolTip(QStringLiteral("D938 ★A"));
  connect(d938ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d938ABtn);
  auto* d939ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅹ"), this);
  d939ABtn->setToolTip(QStringLiteral("D939 ★A"));
  connect(d939ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d939ABtn);
  auto* d940ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅹ"), this);
  d940ABtn->setToolTip(QStringLiteral("D940 ★A"));
  connect(d940ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d940ABtn);
  auto* d941ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅹ"), this);
  d941ABtn->setToolTip(QStringLiteral("D941 ★A"));
  connect(d941ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d941ABtn);
  auto* d942ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对Ⅹ"), this);
  d942ABtn->setToolTip(QStringLiteral("D942 ★A"));
  connect(d942ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d942ABtn);
  auto* d943ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对Ⅹ"), this);
  d943ABtn->setToolTip(QStringLiteral("D943 ★A"));
  connect(d943ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d943ABtn);
  auto* d944ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对Ⅹ"), this);
  d944ABtn->setToolTip(QStringLiteral("D944 ★A"));
  connect(d944ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d944ABtn);
  auto* d945ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对Ⅹ"), this);
  d945ABtn->setToolTip(QStringLiteral("D945 ★A"));
  connect(d945ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d945ABtn);
  auto* d946ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对Ⅹ"), this);
  d946ABtn->setToolTip(QStringLiteral("D946 ★A"));
  connect(d946ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d946ABtn);
  auto* d947ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对Ⅹ"), this);
  d947ABtn->setToolTip(QStringLiteral("D947 ★A"));
  connect(d947ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d947ABtn);
  auto* d948ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对Ⅹ"), this);
  d948ABtn->setToolTip(QStringLiteral("D948 ★A"));
  connect(d948ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d948ABtn);
  auto* d949ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对Ⅹ"), this);
  d949ABtn->setToolTip(QStringLiteral("D949 ★A"));
  connect(d949ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d949ABtn);
  auto* d950ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对Ⅹ"), this);
  d950ABtn->setToolTip(QStringLiteral("D950 ★A"));
  connect(d950ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d950ABtn);
  auto* d951ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对Ⅹ"), this);
  d951ABtn->setToolTip(QStringLiteral("D951 ★A"));
  connect(d951ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d951ABtn);
  auto* d952ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对Ⅹ"), this);
  d952ABtn->setToolTip(QStringLiteral("D952 ★A"));
  connect(d952ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d952ABtn);
  auto* d953ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对Ⅹ"), this);
  d953ABtn->setToolTip(QStringLiteral("D953 ★A"));
  connect(d953ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d953ABtn);
  auto* d954ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对Ⅹ"), this);
  d954ABtn->setToolTip(QStringLiteral("D954 ★A"));
  connect(d954ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d954ABtn);
  auto* d955ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对Ⅹ"), this);
  d955ABtn->setToolTip(QStringLiteral("D955 ★A"));
  connect(d955ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d955ABtn);
  auto* d956ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对Ⅹ"), this);
  d956ABtn->setToolTip(QStringLiteral("D956 ★A"));
  connect(d956ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d956ABtn);
  auto* d957ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址Ⅹ"), this);
  d957ABtn->setToolTip(QStringLiteral("D957 ★A"));
  connect(d957ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d957ABtn);
  auto* d958ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址Ⅹ"), this);
  d958ABtn->setToolTip(QStringLiteral("D958 ★A"));
  connect(d958ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d958ABtn);
  auto* d959ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址Ⅹ"), this);
  d959ABtn->setToolTip(QStringLiteral("D959 ★A"));
  connect(d959ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d959ABtn);
  auto* d960ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址Ⅹ"), this);
  d960ABtn->setToolTip(QStringLiteral("D960 ★A"));
  connect(d960ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d960ABtn);
  auto* d961ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址Ⅹ"), this);
  d961ABtn->setToolTip(QStringLiteral("D961 ★A"));
  connect(d961ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d961ABtn);

  // D962–D1161 ★A
  auto* d962ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅺ"), this);
  d962ABtn->setToolTip(QStringLiteral("D962 ★A"));
  connect(d962ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d962ABtn);
  auto* d963ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅺ"), this);
  d963ABtn->setToolTip(QStringLiteral("D963 ★A"));
  connect(d963ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d963ABtn);
  auto* d964ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅺ"), this);
  d964ABtn->setToolTip(QStringLiteral("D964 ★A"));
  connect(d964ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d964ABtn);
  auto* d965ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅺ"), this);
  d965ABtn->setToolTip(QStringLiteral("D965 ★A"));
  connect(d965ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d965ABtn);
  auto* d966ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅺ"), this);
  d966ABtn->setToolTip(QStringLiteral("D966 ★A"));
  connect(d966ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d966ABtn);
  auto* d967ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅺ"), this);
  d967ABtn->setToolTip(QStringLiteral("D967 ★A"));
  connect(d967ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d967ABtn);
  auto* d968ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅺ"), this);
  d968ABtn->setToolTip(QStringLiteral("D968 ★A"));
  connect(d968ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d968ABtn);
  auto* d969ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行Ⅺ"), this);
  d969ABtn->setToolTip(QStringLiteral("D969 ★A"));
  connect(d969ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d969ABtn);
  auto* d970ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行Ⅺ"), this);
  d970ABtn->setToolTip(QStringLiteral("D970 ★A"));
  connect(d970ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d970ABtn);
  auto* d971ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行Ⅺ"), this);
  d971ABtn->setToolTip(QStringLiteral("D971 ★A"));
  connect(d971ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d971ABtn);
  auto* d972ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅺ"), this);
  d972ABtn->setToolTip(QStringLiteral("D972 ★A"));
  connect(d972ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d972ABtn);
  auto* d973ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅺ"), this);
  d973ABtn->setToolTip(QStringLiteral("D973 ★A"));
  connect(d973ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d973ABtn);
  auto* d974ABtn = new QPushButton(QStringLiteral("Mem 按址复制址Ⅺ"), this);
  d974ABtn->setToolTip(QStringLiteral("D974 ★A"));
  connect(d974ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d974ABtn);
  auto* d975ABtn = new QPushButton(QStringLiteral("Soft 按址导出址Ⅺ"), this);
  d975ABtn->setToolTip(QStringLiteral("D975 ★A"));
  connect(d975ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d975ABtn);
  auto* d976ABtn = new QPushButton(QStringLiteral("HW 按址导出址Ⅺ"), this);
  d976ABtn->setToolTip(QStringLiteral("D976 ★A"));
  connect(d976ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d976ABtn);
  auto* d977ABtn = new QPushButton(QStringLiteral("Mem 按址导出址Ⅺ"), this);
  d977ABtn->setToolTip(QStringLiteral("D977 ★A"));
  connect(d977ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d977ABtn);
  auto* d978ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行Ⅺ"), this);
  d978ABtn->setToolTip(QStringLiteral("D978 ★A"));
  connect(d978ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d978ABtn);
  auto* d979ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行Ⅺ"), this);
  d979ABtn->setToolTip(QStringLiteral("D979 ★A"));
  connect(d979ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d979ABtn);
  auto* d980ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行Ⅺ"), this);
  d980ABtn->setToolTip(QStringLiteral("D980 ★A"));
  connect(d980ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d980ABtn);
  auto* d981ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行Ⅺ"), this);
  d981ABtn->setToolTip(QStringLiteral("D981 ★A"));
  connect(d981ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d981ABtn);
  auto* d982ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行Ⅺ"), this);
  d982ABtn->setToolTip(QStringLiteral("D982 ★A"));
  connect(d982ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d982ABtn);
  auto* d983ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行Ⅺ"), this);
  d983ABtn->setToolTip(QStringLiteral("D983 ★A"));
  connect(d983ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d983ABtn);
  auto* d984ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址Ⅺ"), this);
  d984ABtn->setToolTip(QStringLiteral("D984 ★A"));
  connect(d984ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d984ABtn);
  auto* d985ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址Ⅺ"), this);
  d985ABtn->setToolTip(QStringLiteral("D985 ★A"));
  connect(d985ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d985ABtn);
  auto* d986ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址Ⅺ"), this);
  d986ABtn->setToolTip(QStringLiteral("D986 ★A"));
  connect(d986ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d986ABtn);
  auto* d987ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行Ⅺ"), this);
  d987ABtn->setToolTip(QStringLiteral("D987 ★A"));
  connect(d987ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d987ABtn);
  auto* d988ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行Ⅺ"), this);
  d988ABtn->setToolTip(QStringLiteral("D988 ★A"));
  connect(d988ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d988ABtn);
  auto* d989ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行Ⅺ"), this);
  d989ABtn->setToolTip(QStringLiteral("D989 ★A"));
  connect(d989ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d989ABtn);
  auto* d990ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行Ⅺ"), this);
  d990ABtn->setToolTip(QStringLiteral("D990 ★A"));
  connect(d990ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d990ABtn);
  auto* d991ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行Ⅺ"), this);
  d991ABtn->setToolTip(QStringLiteral("D991 ★A"));
  connect(d991ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d991ABtn);
  auto* d992ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行Ⅺ"), this);
  d992ABtn->setToolTip(QStringLiteral("D992 ★A"));
  connect(d992ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d992ABtn);
  auto* d993ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行Ⅺ"), this);
  d993ABtn->setToolTip(QStringLiteral("D993 ★A"));
  connect(d993ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d993ABtn);
  auto* d994ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行Ⅺ"), this);
  d994ABtn->setToolTip(QStringLiteral("D994 ★A"));
  connect(d994ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d994ABtn);
  auto* d995ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行Ⅺ"), this);
  d995ABtn->setToolTip(QStringLiteral("D995 ★A"));
  connect(d995ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d995ABtn);
  auto* d996ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行Ⅺ"), this);
  d996ABtn->setToolTip(QStringLiteral("D996 ★A"));
  connect(d996ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d996ABtn);
  auto* d997ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行Ⅺ"), this);
  d997ABtn->setToolTip(QStringLiteral("D997 ★A"));
  connect(d997ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d997ABtn);
  auto* d998ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行Ⅺ"), this);
  d998ABtn->setToolTip(QStringLiteral("D998 ★A"));
  connect(d998ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d998ABtn);
  auto* d999ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行Ⅺ"), this);
  d999ABtn->setToolTip(QStringLiteral("D999 ★A"));
  connect(d999ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d999ABtn);
  auto* d1000ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行Ⅺ"), this);
  d1000ABtn->setToolTip(QStringLiteral("D1000 ★A"));
  connect(d1000ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1000ABtn);
  auto* d1001ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行Ⅺ"), this);
  d1001ABtn->setToolTip(QStringLiteral("D1001 ★A"));
  connect(d1001ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1001ABtn);
  auto* d1002ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行Ⅺ"), this);
  d1002ABtn->setToolTip(QStringLiteral("D1002 ★A"));
  connect(d1002ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1002ABtn);
  auto* d1003ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行Ⅺ"), this);
  d1003ABtn->setToolTip(QStringLiteral("D1003 ★A"));
  connect(d1003ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1003ABtn);
  auto* d1004ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行Ⅺ"), this);
  d1004ABtn->setToolTip(QStringLiteral("D1004 ★A"));
  connect(d1004ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1004ABtn);
  auto* d1005ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行Ⅺ"), this);
  d1005ABtn->setToolTip(QStringLiteral("D1005 ★A"));
  connect(d1005ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1005ABtn);
  auto* d1006ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行Ⅺ"), this);
  d1006ABtn->setToolTip(QStringLiteral("D1006 ★A"));
  connect(d1006ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1006ABtn);
  auto* d1007ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行Ⅺ"), this);
  d1007ABtn->setToolTip(QStringLiteral("D1007 ★A"));
  connect(d1007ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1007ABtn);
  auto* d1008ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行Ⅺ"), this);
  d1008ABtn->setToolTip(QStringLiteral("D1008 ★A"));
  connect(d1008ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1008ABtn);
  auto* d1009ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行Ⅺ"), this);
  d1009ABtn->setToolTip(QStringLiteral("D1009 ★A"));
  connect(d1009ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1009ABtn);
  auto* d1010ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行Ⅺ"), this);
  d1010ABtn->setToolTip(QStringLiteral("D1010 ★A"));
  connect(d1010ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1010ABtn);
  auto* d1011ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行Ⅺ"), this);
  d1011ABtn->setToolTip(QStringLiteral("D1011 ★A"));
  connect(d1011ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1011ABtn);
  auto* d1012ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅺ"), this);
  d1012ABtn->setToolTip(QStringLiteral("D1012 ★A"));
  connect(d1012ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1012ABtn);
  auto* d1013ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅺ"), this);
  d1013ABtn->setToolTip(QStringLiteral("D1013 ★A"));
  connect(d1013ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1013ABtn);
  auto* d1014ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅺ"), this);
  d1014ABtn->setToolTip(QStringLiteral("D1014 ★A"));
  connect(d1014ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1014ABtn);
  auto* d1015ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅺ"), this);
  d1015ABtn->setToolTip(QStringLiteral("D1015 ★A"));
  connect(d1015ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1015ABtn);
  auto* d1016ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅺ"), this);
  d1016ABtn->setToolTip(QStringLiteral("D1016 ★A"));
  connect(d1016ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1016ABtn);
  auto* d1017ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅺ"), this);
  d1017ABtn->setToolTip(QStringLiteral("D1017 ★A"));
  connect(d1017ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1017ABtn);
  auto* d1018ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅺ"), this);
  d1018ABtn->setToolTip(QStringLiteral("D1018 ★A"));
  connect(d1018ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1018ABtn);
  auto* d1019ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅺ"), this);
  d1019ABtn->setToolTip(QStringLiteral("D1019 ★A"));
  connect(d1019ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1019ABtn);
  auto* d1020ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅺ"), this);
  d1020ABtn->setToolTip(QStringLiteral("D1020 ★A"));
  connect(d1020ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1020ABtn);
  auto* d1021ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅺ"), this);
  d1021ABtn->setToolTip(QStringLiteral("D1021 ★A"));
  connect(d1021ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1021ABtn);
  auto* d1022ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅺ"), this);
  d1022ABtn->setToolTip(QStringLiteral("D1022 ★A"));
  connect(d1022ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1022ABtn);
  auto* d1023ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅺ"), this);
  d1023ABtn->setToolTip(QStringLiteral("D1023 ★A"));
  connect(d1023ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1023ABtn);
  auto* d1024ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅺ"), this);
  d1024ABtn->setToolTip(QStringLiteral("D1024 ★A"));
  connect(d1024ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1024ABtn);
  auto* d1025ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅺ"), this);
  d1025ABtn->setToolTip(QStringLiteral("D1025 ★A"));
  connect(d1025ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1025ABtn);
  auto* d1026ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅺ"), this);
  d1026ABtn->setToolTip(QStringLiteral("D1026 ★A"));
  connect(d1026ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1026ABtn);
  auto* d1027ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行Ⅺ"), this);
  d1027ABtn->setToolTip(QStringLiteral("D1027 ★A"));
  connect(d1027ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1027ABtn);
  auto* d1028ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行Ⅺ"), this);
  d1028ABtn->setToolTip(QStringLiteral("D1028 ★A"));
  connect(d1028ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1028ABtn);
  auto* d1029ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行Ⅺ"), this);
  d1029ABtn->setToolTip(QStringLiteral("D1029 ★A"));
  connect(d1029ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1029ABtn);
  auto* d1030ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行Ⅺ"), this);
  d1030ABtn->setToolTip(QStringLiteral("D1030 ★A"));
  connect(d1030ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1030ABtn);
  auto* d1031ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行Ⅺ"), this);
  d1031ABtn->setToolTip(QStringLiteral("D1031 ★A"));
  connect(d1031ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1031ABtn);
  auto* d1032ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行Ⅺ"), this);
  d1032ABtn->setToolTip(QStringLiteral("D1032 ★A"));
  connect(d1032ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1032ABtn);
  auto* d1033ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅺ"), this);
  d1033ABtn->setToolTip(QStringLiteral("D1033 ★A"));
  connect(d1033ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1033ABtn);
  auto* d1034ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅺ"), this);
  d1034ABtn->setToolTip(QStringLiteral("D1034 ★A"));
  connect(d1034ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1034ABtn);
  auto* d1035ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅺ"), this);
  d1035ABtn->setToolTip(QStringLiteral("D1035 ★A"));
  connect(d1035ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1035ABtn);
  auto* d1036ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅺ"), this);
  d1036ABtn->setToolTip(QStringLiteral("D1036 ★A"));
  connect(d1036ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1036ABtn);
  auto* d1037ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址Ⅺ"), this);
  d1037ABtn->setToolTip(QStringLiteral("D1037 ★A"));
  connect(d1037ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1037ABtn);
  auto* d1038ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址Ⅺ"), this);
  d1038ABtn->setToolTip(QStringLiteral("D1038 ★A"));
  connect(d1038ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1038ABtn);
  auto* d1039ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅺ"), this);
  d1039ABtn->setToolTip(QStringLiteral("D1039 ★A"));
  connect(d1039ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1039ABtn);
  auto* d1040ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅺ"), this);
  d1040ABtn->setToolTip(QStringLiteral("D1040 ★A"));
  connect(d1040ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1040ABtn);
  auto* d1041ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅺ"), this);
  d1041ABtn->setToolTip(QStringLiteral("D1041 ★A"));
  connect(d1041ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1041ABtn);
  auto* d1042ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对Ⅺ"), this);
  d1042ABtn->setToolTip(QStringLiteral("D1042 ★A"));
  connect(d1042ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1042ABtn);
  auto* d1043ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对Ⅺ"), this);
  d1043ABtn->setToolTip(QStringLiteral("D1043 ★A"));
  connect(d1043ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1043ABtn);
  auto* d1044ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对Ⅺ"), this);
  d1044ABtn->setToolTip(QStringLiteral("D1044 ★A"));
  connect(d1044ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1044ABtn);
  auto* d1045ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对Ⅺ"), this);
  d1045ABtn->setToolTip(QStringLiteral("D1045 ★A"));
  connect(d1045ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1045ABtn);
  auto* d1046ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对Ⅺ"), this);
  d1046ABtn->setToolTip(QStringLiteral("D1046 ★A"));
  connect(d1046ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1046ABtn);
  auto* d1047ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对Ⅺ"), this);
  d1047ABtn->setToolTip(QStringLiteral("D1047 ★A"));
  connect(d1047ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1047ABtn);
  auto* d1048ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对Ⅺ"), this);
  d1048ABtn->setToolTip(QStringLiteral("D1048 ★A"));
  connect(d1048ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1048ABtn);
  auto* d1049ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对Ⅺ"), this);
  d1049ABtn->setToolTip(QStringLiteral("D1049 ★A"));
  connect(d1049ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1049ABtn);
  auto* d1050ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对Ⅺ"), this);
  d1050ABtn->setToolTip(QStringLiteral("D1050 ★A"));
  connect(d1050ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1050ABtn);
  auto* d1051ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对Ⅺ"), this);
  d1051ABtn->setToolTip(QStringLiteral("D1051 ★A"));
  connect(d1051ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1051ABtn);
  auto* d1052ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对Ⅺ"), this);
  d1052ABtn->setToolTip(QStringLiteral("D1052 ★A"));
  connect(d1052ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1052ABtn);
  auto* d1053ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对Ⅺ"), this);
  d1053ABtn->setToolTip(QStringLiteral("D1053 ★A"));
  connect(d1053ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1053ABtn);
  auto* d1054ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对Ⅺ"), this);
  d1054ABtn->setToolTip(QStringLiteral("D1054 ★A"));
  connect(d1054ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1054ABtn);
  auto* d1055ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对Ⅺ"), this);
  d1055ABtn->setToolTip(QStringLiteral("D1055 ★A"));
  connect(d1055ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1055ABtn);
  auto* d1056ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对Ⅺ"), this);
  d1056ABtn->setToolTip(QStringLiteral("D1056 ★A"));
  connect(d1056ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1056ABtn);
  auto* d1057ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址Ⅺ"), this);
  d1057ABtn->setToolTip(QStringLiteral("D1057 ★A"));
  connect(d1057ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1057ABtn);
  auto* d1058ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址Ⅺ"), this);
  d1058ABtn->setToolTip(QStringLiteral("D1058 ★A"));
  connect(d1058ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1058ABtn);
  auto* d1059ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址Ⅺ"), this);
  d1059ABtn->setToolTip(QStringLiteral("D1059 ★A"));
  connect(d1059ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1059ABtn);
  auto* d1060ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址Ⅺ"), this);
  d1060ABtn->setToolTip(QStringLiteral("D1060 ★A"));
  connect(d1060ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1060ABtn);
  auto* d1061ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址Ⅺ"), this);
  d1061ABtn->setToolTip(QStringLiteral("D1061 ★A"));
  connect(d1061ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1061ABtn);
  auto* d1062ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址Ⅺ"), this);
  d1062ABtn->setToolTip(QStringLiteral("D1062 ★A"));
  connect(d1062ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1062ABtn);
  auto* d1063ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址Ⅺ"), this);
  d1063ABtn->setToolTip(QStringLiteral("D1063 ★A"));
  connect(d1063ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1063ABtn);
  auto* d1064ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址Ⅺ"), this);
  d1064ABtn->setToolTip(QStringLiteral("D1064 ★A"));
  connect(d1064ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1064ABtn);
  auto* d1065ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址Ⅺ"), this);
  d1065ABtn->setToolTip(QStringLiteral("D1065 ★A"));
  connect(d1065ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1065ABtn);
  auto* d1066ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对Ⅺ"), this);
  d1066ABtn->setToolTip(QStringLiteral("D1066 ★A"));
  connect(d1066ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1066ABtn);
  auto* d1067ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对Ⅺ"), this);
  d1067ABtn->setToolTip(QStringLiteral("D1067 ★A"));
  connect(d1067ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1067ABtn);
  auto* d1068ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对Ⅺ"), this);
  d1068ABtn->setToolTip(QStringLiteral("D1068 ★A"));
  connect(d1068ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1068ABtn);
  auto* d1069ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对Ⅺ"), this);
  d1069ABtn->setToolTip(QStringLiteral("D1069 ★A"));
  connect(d1069ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1069ABtn);
  auto* d1070ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对Ⅺ"), this);
  d1070ABtn->setToolTip(QStringLiteral("D1070 ★A"));
  connect(d1070ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1070ABtn);
  auto* d1071ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对Ⅺ"), this);
  d1071ABtn->setToolTip(QStringLiteral("D1071 ★A"));
  connect(d1071ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1071ABtn);
  auto* d1072ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对Ⅺ"), this);
  d1072ABtn->setToolTip(QStringLiteral("D1072 ★A"));
  connect(d1072ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1072ABtn);
  auto* d1073ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对Ⅺ"), this);
  d1073ABtn->setToolTip(QStringLiteral("D1073 ★A"));
  connect(d1073ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1073ABtn);
  auto* d1074ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对Ⅺ"), this);
  d1074ABtn->setToolTip(QStringLiteral("D1074 ★A"));
  connect(d1074ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1074ABtn);
  auto* d1075ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对Ⅺ"), this);
  d1075ABtn->setToolTip(QStringLiteral("D1075 ★A"));
  connect(d1075ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1075ABtn);
  auto* d1076ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对Ⅺ"), this);
  d1076ABtn->setToolTip(QStringLiteral("D1076 ★A"));
  connect(d1076ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1076ABtn);
  auto* d1077ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对Ⅺ"), this);
  d1077ABtn->setToolTip(QStringLiteral("D1077 ★A"));
  connect(d1077ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1077ABtn);
  auto* d1078ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址Ⅺ"), this);
  d1078ABtn->setToolTip(QStringLiteral("D1078 ★A"));
  connect(d1078ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1078ABtn);
  auto* d1079ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址Ⅺ"), this);
  d1079ABtn->setToolTip(QStringLiteral("D1079 ★A"));
  connect(d1079ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1079ABtn);
  auto* d1080ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址Ⅺ"), this);
  d1080ABtn->setToolTip(QStringLiteral("D1080 ★A"));
  connect(d1080ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1080ABtn);
  auto* d1081ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对Ⅺ"), this);
  d1081ABtn->setToolTip(QStringLiteral("D1081 ★A"));
  connect(d1081ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1081ABtn);
  auto* d1082ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对Ⅺ"), this);
  d1082ABtn->setToolTip(QStringLiteral("D1082 ★A"));
  connect(d1082ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1082ABtn);
  auto* d1083ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对Ⅺ"), this);
  d1083ABtn->setToolTip(QStringLiteral("D1083 ★A"));
  connect(d1083ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1083ABtn);
  auto* d1084ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对Ⅺ"), this);
  d1084ABtn->setToolTip(QStringLiteral("D1084 ★A"));
  connect(d1084ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1084ABtn);
  auto* d1085ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对Ⅺ"), this);
  d1085ABtn->setToolTip(QStringLiteral("D1085 ★A"));
  connect(d1085ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1085ABtn);
  auto* d1086ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对Ⅺ"), this);
  d1086ABtn->setToolTip(QStringLiteral("D1086 ★A"));
  connect(d1086ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1086ABtn);
  auto* d1087ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅺ"), this);
  d1087ABtn->setToolTip(QStringLiteral("D1087 ★A"));
  connect(d1087ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1087ABtn);
  auto* d1088ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅺ"), this);
  d1088ABtn->setToolTip(QStringLiteral("D1088 ★A"));
  connect(d1088ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1088ABtn);
  auto* d1089ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅺ"), this);
  d1089ABtn->setToolTip(QStringLiteral("D1089 ★A"));
  connect(d1089ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1089ABtn);
  auto* d1090ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅺ"), this);
  d1090ABtn->setToolTip(QStringLiteral("D1090 ★A"));
  connect(d1090ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1090ABtn);
  auto* d1091ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅺ"), this);
  d1091ABtn->setToolTip(QStringLiteral("D1091 ★A"));
  connect(d1091ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1091ABtn);
  auto* d1092ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅺ"), this);
  d1092ABtn->setToolTip(QStringLiteral("D1092 ★A"));
  connect(d1092ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1092ABtn);
  auto* d1093ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅺ"), this);
  d1093ABtn->setToolTip(QStringLiteral("D1093 ★A"));
  connect(d1093ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1093ABtn);
  auto* d1094ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行Ⅺ"), this);
  d1094ABtn->setToolTip(QStringLiteral("D1094 ★A"));
  connect(d1094ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1094ABtn);
  auto* d1095ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行Ⅺ"), this);
  d1095ABtn->setToolTip(QStringLiteral("D1095 ★A"));
  connect(d1095ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1095ABtn);
  auto* d1096ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行Ⅺ"), this);
  d1096ABtn->setToolTip(QStringLiteral("D1096 ★A"));
  connect(d1096ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1096ABtn);
  auto* d1097ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅺ"), this);
  d1097ABtn->setToolTip(QStringLiteral("D1097 ★A"));
  connect(d1097ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1097ABtn);
  auto* d1098ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅺ"), this);
  d1098ABtn->setToolTip(QStringLiteral("D1098 ★A"));
  connect(d1098ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1098ABtn);
  auto* d1099ABtn = new QPushButton(QStringLiteral("Mem 按址复制址Ⅺ"), this);
  d1099ABtn->setToolTip(QStringLiteral("D1099 ★A"));
  connect(d1099ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1099ABtn);
  auto* d1100ABtn = new QPushButton(QStringLiteral("Soft 按址导出址Ⅺ"), this);
  d1100ABtn->setToolTip(QStringLiteral("D1100 ★A"));
  connect(d1100ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1100ABtn);
  auto* d1101ABtn = new QPushButton(QStringLiteral("HW 按址导出址Ⅺ"), this);
  d1101ABtn->setToolTip(QStringLiteral("D1101 ★A"));
  connect(d1101ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1101ABtn);
  auto* d1102ABtn = new QPushButton(QStringLiteral("Mem 按址导出址Ⅺ"), this);
  d1102ABtn->setToolTip(QStringLiteral("D1102 ★A"));
  connect(d1102ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1102ABtn);
  auto* d1103ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行Ⅺ"), this);
  d1103ABtn->setToolTip(QStringLiteral("D1103 ★A"));
  connect(d1103ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1103ABtn);
  auto* d1104ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行Ⅺ"), this);
  d1104ABtn->setToolTip(QStringLiteral("D1104 ★A"));
  connect(d1104ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1104ABtn);
  auto* d1105ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行Ⅺ"), this);
  d1105ABtn->setToolTip(QStringLiteral("D1105 ★A"));
  connect(d1105ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1105ABtn);
  auto* d1106ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行Ⅺ"), this);
  d1106ABtn->setToolTip(QStringLiteral("D1106 ★A"));
  connect(d1106ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1106ABtn);
  auto* d1107ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行Ⅺ"), this);
  d1107ABtn->setToolTip(QStringLiteral("D1107 ★A"));
  connect(d1107ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1107ABtn);
  auto* d1108ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行Ⅺ"), this);
  d1108ABtn->setToolTip(QStringLiteral("D1108 ★A"));
  connect(d1108ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1108ABtn);
  auto* d1109ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址Ⅺ"), this);
  d1109ABtn->setToolTip(QStringLiteral("D1109 ★A"));
  connect(d1109ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1109ABtn);
  auto* d1110ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址Ⅺ"), this);
  d1110ABtn->setToolTip(QStringLiteral("D1110 ★A"));
  connect(d1110ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1110ABtn);
  auto* d1111ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址Ⅺ"), this);
  d1111ABtn->setToolTip(QStringLiteral("D1111 ★A"));
  connect(d1111ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1111ABtn);
  auto* d1112ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行Ⅺ"), this);
  d1112ABtn->setToolTip(QStringLiteral("D1112 ★A"));
  connect(d1112ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1112ABtn);
  auto* d1113ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行Ⅺ"), this);
  d1113ABtn->setToolTip(QStringLiteral("D1113 ★A"));
  connect(d1113ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1113ABtn);
  auto* d1114ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行Ⅺ"), this);
  d1114ABtn->setToolTip(QStringLiteral("D1114 ★A"));
  connect(d1114ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1114ABtn);
  auto* d1115ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行Ⅺ"), this);
  d1115ABtn->setToolTip(QStringLiteral("D1115 ★A"));
  connect(d1115ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1115ABtn);
  auto* d1116ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行Ⅺ"), this);
  d1116ABtn->setToolTip(QStringLiteral("D1116 ★A"));
  connect(d1116ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1116ABtn);
  auto* d1117ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行Ⅺ"), this);
  d1117ABtn->setToolTip(QStringLiteral("D1117 ★A"));
  connect(d1117ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1117ABtn);
  auto* d1118ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行Ⅺ"), this);
  d1118ABtn->setToolTip(QStringLiteral("D1118 ★A"));
  connect(d1118ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1118ABtn);
  auto* d1119ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行Ⅺ"), this);
  d1119ABtn->setToolTip(QStringLiteral("D1119 ★A"));
  connect(d1119ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1119ABtn);
  auto* d1120ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行Ⅺ"), this);
  d1120ABtn->setToolTip(QStringLiteral("D1120 ★A"));
  connect(d1120ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1120ABtn);
  auto* d1121ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行Ⅺ"), this);
  d1121ABtn->setToolTip(QStringLiteral("D1121 ★A"));
  connect(d1121ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1121ABtn);
  auto* d1122ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行Ⅺ"), this);
  d1122ABtn->setToolTip(QStringLiteral("D1122 ★A"));
  connect(d1122ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1122ABtn);
  auto* d1123ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行Ⅺ"), this);
  d1123ABtn->setToolTip(QStringLiteral("D1123 ★A"));
  connect(d1123ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1123ABtn);
  auto* d1124ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行Ⅺ"), this);
  d1124ABtn->setToolTip(QStringLiteral("D1124 ★A"));
  connect(d1124ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1124ABtn);
  auto* d1125ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行Ⅺ"), this);
  d1125ABtn->setToolTip(QStringLiteral("D1125 ★A"));
  connect(d1125ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1125ABtn);
  auto* d1126ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行Ⅺ"), this);
  d1126ABtn->setToolTip(QStringLiteral("D1126 ★A"));
  connect(d1126ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1126ABtn);
  auto* d1127ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行Ⅺ"), this);
  d1127ABtn->setToolTip(QStringLiteral("D1127 ★A"));
  connect(d1127ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1127ABtn);
  auto* d1128ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行Ⅺ"), this);
  d1128ABtn->setToolTip(QStringLiteral("D1128 ★A"));
  connect(d1128ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1128ABtn);
  auto* d1129ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行Ⅺ"), this);
  d1129ABtn->setToolTip(QStringLiteral("D1129 ★A"));
  connect(d1129ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1129ABtn);
  auto* d1130ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行Ⅺ"), this);
  d1130ABtn->setToolTip(QStringLiteral("D1130 ★A"));
  connect(d1130ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1130ABtn);
  auto* d1131ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行Ⅺ"), this);
  d1131ABtn->setToolTip(QStringLiteral("D1131 ★A"));
  connect(d1131ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1131ABtn);
  auto* d1132ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行Ⅺ"), this);
  d1132ABtn->setToolTip(QStringLiteral("D1132 ★A"));
  connect(d1132ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1132ABtn);
  auto* d1133ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行Ⅺ"), this);
  d1133ABtn->setToolTip(QStringLiteral("D1133 ★A"));
  connect(d1133ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1133ABtn);
  auto* d1134ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行Ⅺ"), this);
  d1134ABtn->setToolTip(QStringLiteral("D1134 ★A"));
  connect(d1134ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1134ABtn);
  auto* d1135ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行Ⅺ"), this);
  d1135ABtn->setToolTip(QStringLiteral("D1135 ★A"));
  connect(d1135ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1135ABtn);
  auto* d1136ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行Ⅺ"), this);
  d1136ABtn->setToolTip(QStringLiteral("D1136 ★A"));
  connect(d1136ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1136ABtn);
  auto* d1137ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅺ"), this);
  d1137ABtn->setToolTip(QStringLiteral("D1137 ★A"));
  connect(d1137ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1137ABtn);
  auto* d1138ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅺ"), this);
  d1138ABtn->setToolTip(QStringLiteral("D1138 ★A"));
  connect(d1138ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1138ABtn);
  auto* d1139ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅺ"), this);
  d1139ABtn->setToolTip(QStringLiteral("D1139 ★A"));
  connect(d1139ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1139ABtn);
  auto* d1140ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅺ"), this);
  d1140ABtn->setToolTip(QStringLiteral("D1140 ★A"));
  connect(d1140ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1140ABtn);
  auto* d1141ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅺ"), this);
  d1141ABtn->setToolTip(QStringLiteral("D1141 ★A"));
  connect(d1141ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1141ABtn);
  auto* d1142ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅺ"), this);
  d1142ABtn->setToolTip(QStringLiteral("D1142 ★A"));
  connect(d1142ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1142ABtn);
  auto* d1143ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅺ"), this);
  d1143ABtn->setToolTip(QStringLiteral("D1143 ★A"));
  connect(d1143ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1143ABtn);
  auto* d1144ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅺ"), this);
  d1144ABtn->setToolTip(QStringLiteral("D1144 ★A"));
  connect(d1144ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1144ABtn);
  auto* d1145ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅺ"), this);
  d1145ABtn->setToolTip(QStringLiteral("D1145 ★A"));
  connect(d1145ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1145ABtn);
  auto* d1146ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅺ"), this);
  d1146ABtn->setToolTip(QStringLiteral("D1146 ★A"));
  connect(d1146ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1146ABtn);
  auto* d1147ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅺ"), this);
  d1147ABtn->setToolTip(QStringLiteral("D1147 ★A"));
  connect(d1147ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1147ABtn);
  auto* d1148ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅺ"), this);
  d1148ABtn->setToolTip(QStringLiteral("D1148 ★A"));
  connect(d1148ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1148ABtn);
  auto* d1149ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅺ"), this);
  d1149ABtn->setToolTip(QStringLiteral("D1149 ★A"));
  connect(d1149ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1149ABtn);
  auto* d1150ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅺ"), this);
  d1150ABtn->setToolTip(QStringLiteral("D1150 ★A"));
  connect(d1150ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1150ABtn);
  auto* d1151ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅺ"), this);
  d1151ABtn->setToolTip(QStringLiteral("D1151 ★A"));
  connect(d1151ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1151ABtn);
  auto* d1152ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行Ⅺ"), this);
  d1152ABtn->setToolTip(QStringLiteral("D1152 ★A"));
  connect(d1152ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1152ABtn);
  auto* d1153ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行Ⅺ"), this);
  d1153ABtn->setToolTip(QStringLiteral("D1153 ★A"));
  connect(d1153ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1153ABtn);
  auto* d1154ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行Ⅺ"), this);
  d1154ABtn->setToolTip(QStringLiteral("D1154 ★A"));
  connect(d1154ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1154ABtn);
  auto* d1155ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行Ⅺ"), this);
  d1155ABtn->setToolTip(QStringLiteral("D1155 ★A"));
  connect(d1155ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1155ABtn);
  auto* d1156ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行Ⅺ"), this);
  d1156ABtn->setToolTip(QStringLiteral("D1156 ★A"));
  connect(d1156ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1156ABtn);
  auto* d1157ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行Ⅺ"), this);
  d1157ABtn->setToolTip(QStringLiteral("D1157 ★A"));
  connect(d1157ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1157ABtn);
  auto* d1158ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅺ"), this);
  d1158ABtn->setToolTip(QStringLiteral("D1158 ★A"));
  connect(d1158ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1158ABtn);
  auto* d1159ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅺ"), this);
  d1159ABtn->setToolTip(QStringLiteral("D1159 ★A"));
  connect(d1159ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1159ABtn);
  auto* d1160ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅺ"), this);
  d1160ABtn->setToolTip(QStringLiteral("D1160 ★A"));
  connect(d1160ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1160ABtn);
  auto* d1161ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅺ"), this);
  d1161ABtn->setToolTip(QStringLiteral("D1161 ★A"));
  connect(d1161ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1161ABtn);

  // D1162–D1361 ★A
  auto* d1162ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅻ"), this);
  d1162ABtn->setToolTip(QStringLiteral("D1162 ★A"));
  connect(d1162ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1162ABtn);
  auto* d1163ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅻ"), this);
  d1163ABtn->setToolTip(QStringLiteral("D1163 ★A"));
  connect(d1163ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1163ABtn);
  auto* d1164ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅻ"), this);
  d1164ABtn->setToolTip(QStringLiteral("D1164 ★A"));
  connect(d1164ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1164ABtn);
  auto* d1165ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅻ"), this);
  d1165ABtn->setToolTip(QStringLiteral("D1165 ★A"));
  connect(d1165ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1165ABtn);
  auto* d1166ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅻ"), this);
  d1166ABtn->setToolTip(QStringLiteral("D1166 ★A"));
  connect(d1166ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1166ABtn);
  auto* d1167ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅻ"), this);
  d1167ABtn->setToolTip(QStringLiteral("D1167 ★A"));
  connect(d1167ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1167ABtn);
  auto* d1168ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅻ"), this);
  d1168ABtn->setToolTip(QStringLiteral("D1168 ★A"));
  connect(d1168ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1168ABtn);
  auto* d1169ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行Ⅻ"), this);
  d1169ABtn->setToolTip(QStringLiteral("D1169 ★A"));
  connect(d1169ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1169ABtn);
  auto* d1170ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行Ⅻ"), this);
  d1170ABtn->setToolTip(QStringLiteral("D1170 ★A"));
  connect(d1170ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1170ABtn);
  auto* d1171ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行Ⅻ"), this);
  d1171ABtn->setToolTip(QStringLiteral("D1171 ★A"));
  connect(d1171ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1171ABtn);
  auto* d1172ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅻ"), this);
  d1172ABtn->setToolTip(QStringLiteral("D1172 ★A"));
  connect(d1172ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1172ABtn);
  auto* d1173ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅻ"), this);
  d1173ABtn->setToolTip(QStringLiteral("D1173 ★A"));
  connect(d1173ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1173ABtn);
  auto* d1174ABtn = new QPushButton(QStringLiteral("Mem 按址复制址Ⅻ"), this);
  d1174ABtn->setToolTip(QStringLiteral("D1174 ★A"));
  connect(d1174ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1174ABtn);
  auto* d1175ABtn = new QPushButton(QStringLiteral("Soft 按址导出址Ⅻ"), this);
  d1175ABtn->setToolTip(QStringLiteral("D1175 ★A"));
  connect(d1175ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1175ABtn);
  auto* d1176ABtn = new QPushButton(QStringLiteral("HW 按址导出址Ⅻ"), this);
  d1176ABtn->setToolTip(QStringLiteral("D1176 ★A"));
  connect(d1176ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1176ABtn);
  auto* d1177ABtn = new QPushButton(QStringLiteral("Mem 按址导出址Ⅻ"), this);
  d1177ABtn->setToolTip(QStringLiteral("D1177 ★A"));
  connect(d1177ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1177ABtn);
  auto* d1178ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行Ⅻ"), this);
  d1178ABtn->setToolTip(QStringLiteral("D1178 ★A"));
  connect(d1178ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1178ABtn);
  auto* d1179ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行Ⅻ"), this);
  d1179ABtn->setToolTip(QStringLiteral("D1179 ★A"));
  connect(d1179ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1179ABtn);
  auto* d1180ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行Ⅻ"), this);
  d1180ABtn->setToolTip(QStringLiteral("D1180 ★A"));
  connect(d1180ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1180ABtn);
  auto* d1181ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行Ⅻ"), this);
  d1181ABtn->setToolTip(QStringLiteral("D1181 ★A"));
  connect(d1181ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1181ABtn);
  auto* d1182ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行Ⅻ"), this);
  d1182ABtn->setToolTip(QStringLiteral("D1182 ★A"));
  connect(d1182ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1182ABtn);
  auto* d1183ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行Ⅻ"), this);
  d1183ABtn->setToolTip(QStringLiteral("D1183 ★A"));
  connect(d1183ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1183ABtn);
  auto* d1184ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址Ⅻ"), this);
  d1184ABtn->setToolTip(QStringLiteral("D1184 ★A"));
  connect(d1184ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1184ABtn);
  auto* d1185ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址Ⅻ"), this);
  d1185ABtn->setToolTip(QStringLiteral("D1185 ★A"));
  connect(d1185ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1185ABtn);
  auto* d1186ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址Ⅻ"), this);
  d1186ABtn->setToolTip(QStringLiteral("D1186 ★A"));
  connect(d1186ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1186ABtn);
  auto* d1187ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行Ⅻ"), this);
  d1187ABtn->setToolTip(QStringLiteral("D1187 ★A"));
  connect(d1187ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1187ABtn);
  auto* d1188ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行Ⅻ"), this);
  d1188ABtn->setToolTip(QStringLiteral("D1188 ★A"));
  connect(d1188ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1188ABtn);
  auto* d1189ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行Ⅻ"), this);
  d1189ABtn->setToolTip(QStringLiteral("D1189 ★A"));
  connect(d1189ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1189ABtn);
  auto* d1190ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行Ⅻ"), this);
  d1190ABtn->setToolTip(QStringLiteral("D1190 ★A"));
  connect(d1190ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1190ABtn);
  auto* d1191ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行Ⅻ"), this);
  d1191ABtn->setToolTip(QStringLiteral("D1191 ★A"));
  connect(d1191ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1191ABtn);
  auto* d1192ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行Ⅻ"), this);
  d1192ABtn->setToolTip(QStringLiteral("D1192 ★A"));
  connect(d1192ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1192ABtn);
  auto* d1193ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行Ⅻ"), this);
  d1193ABtn->setToolTip(QStringLiteral("D1193 ★A"));
  connect(d1193ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1193ABtn);
  auto* d1194ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行Ⅻ"), this);
  d1194ABtn->setToolTip(QStringLiteral("D1194 ★A"));
  connect(d1194ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1194ABtn);
  auto* d1195ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行Ⅻ"), this);
  d1195ABtn->setToolTip(QStringLiteral("D1195 ★A"));
  connect(d1195ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1195ABtn);
  auto* d1196ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行Ⅻ"), this);
  d1196ABtn->setToolTip(QStringLiteral("D1196 ★A"));
  connect(d1196ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1196ABtn);
  auto* d1197ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行Ⅻ"), this);
  d1197ABtn->setToolTip(QStringLiteral("D1197 ★A"));
  connect(d1197ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1197ABtn);
  auto* d1198ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行Ⅻ"), this);
  d1198ABtn->setToolTip(QStringLiteral("D1198 ★A"));
  connect(d1198ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1198ABtn);
  auto* d1199ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行Ⅻ"), this);
  d1199ABtn->setToolTip(QStringLiteral("D1199 ★A"));
  connect(d1199ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1199ABtn);
  auto* d1200ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行Ⅻ"), this);
  d1200ABtn->setToolTip(QStringLiteral("D1200 ★A"));
  connect(d1200ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1200ABtn);
  auto* d1201ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行Ⅻ"), this);
  d1201ABtn->setToolTip(QStringLiteral("D1201 ★A"));
  connect(d1201ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1201ABtn);
  auto* d1202ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行Ⅻ"), this);
  d1202ABtn->setToolTip(QStringLiteral("D1202 ★A"));
  connect(d1202ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1202ABtn);
  auto* d1203ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行Ⅻ"), this);
  d1203ABtn->setToolTip(QStringLiteral("D1203 ★A"));
  connect(d1203ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1203ABtn);
  auto* d1204ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行Ⅻ"), this);
  d1204ABtn->setToolTip(QStringLiteral("D1204 ★A"));
  connect(d1204ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1204ABtn);
  auto* d1205ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行Ⅻ"), this);
  d1205ABtn->setToolTip(QStringLiteral("D1205 ★A"));
  connect(d1205ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1205ABtn);
  auto* d1206ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行Ⅻ"), this);
  d1206ABtn->setToolTip(QStringLiteral("D1206 ★A"));
  connect(d1206ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1206ABtn);
  auto* d1207ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行Ⅻ"), this);
  d1207ABtn->setToolTip(QStringLiteral("D1207 ★A"));
  connect(d1207ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1207ABtn);
  auto* d1208ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行Ⅻ"), this);
  d1208ABtn->setToolTip(QStringLiteral("D1208 ★A"));
  connect(d1208ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1208ABtn);
  auto* d1209ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行Ⅻ"), this);
  d1209ABtn->setToolTip(QStringLiteral("D1209 ★A"));
  connect(d1209ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1209ABtn);
  auto* d1210ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行Ⅻ"), this);
  d1210ABtn->setToolTip(QStringLiteral("D1210 ★A"));
  connect(d1210ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1210ABtn);
  auto* d1211ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行Ⅻ"), this);
  d1211ABtn->setToolTip(QStringLiteral("D1211 ★A"));
  connect(d1211ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1211ABtn);
  auto* d1212ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅻ"), this);
  d1212ABtn->setToolTip(QStringLiteral("D1212 ★A"));
  connect(d1212ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1212ABtn);
  auto* d1213ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅻ"), this);
  d1213ABtn->setToolTip(QStringLiteral("D1213 ★A"));
  connect(d1213ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1213ABtn);
  auto* d1214ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅻ"), this);
  d1214ABtn->setToolTip(QStringLiteral("D1214 ★A"));
  connect(d1214ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1214ABtn);
  auto* d1215ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅻ"), this);
  d1215ABtn->setToolTip(QStringLiteral("D1215 ★A"));
  connect(d1215ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1215ABtn);
  auto* d1216ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅻ"), this);
  d1216ABtn->setToolTip(QStringLiteral("D1216 ★A"));
  connect(d1216ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1216ABtn);
  auto* d1217ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅻ"), this);
  d1217ABtn->setToolTip(QStringLiteral("D1217 ★A"));
  connect(d1217ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1217ABtn);
  auto* d1218ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅻ"), this);
  d1218ABtn->setToolTip(QStringLiteral("D1218 ★A"));
  connect(d1218ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1218ABtn);
  auto* d1219ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅻ"), this);
  d1219ABtn->setToolTip(QStringLiteral("D1219 ★A"));
  connect(d1219ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1219ABtn);
  auto* d1220ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅻ"), this);
  d1220ABtn->setToolTip(QStringLiteral("D1220 ★A"));
  connect(d1220ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1220ABtn);
  auto* d1221ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅻ"), this);
  d1221ABtn->setToolTip(QStringLiteral("D1221 ★A"));
  connect(d1221ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1221ABtn);
  auto* d1222ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅻ"), this);
  d1222ABtn->setToolTip(QStringLiteral("D1222 ★A"));
  connect(d1222ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1222ABtn);
  auto* d1223ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅻ"), this);
  d1223ABtn->setToolTip(QStringLiteral("D1223 ★A"));
  connect(d1223ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1223ABtn);
  auto* d1224ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅻ"), this);
  d1224ABtn->setToolTip(QStringLiteral("D1224 ★A"));
  connect(d1224ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1224ABtn);
  auto* d1225ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅻ"), this);
  d1225ABtn->setToolTip(QStringLiteral("D1225 ★A"));
  connect(d1225ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1225ABtn);
  auto* d1226ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅻ"), this);
  d1226ABtn->setToolTip(QStringLiteral("D1226 ★A"));
  connect(d1226ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1226ABtn);
  auto* d1227ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行Ⅻ"), this);
  d1227ABtn->setToolTip(QStringLiteral("D1227 ★A"));
  connect(d1227ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1227ABtn);
  auto* d1228ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行Ⅻ"), this);
  d1228ABtn->setToolTip(QStringLiteral("D1228 ★A"));
  connect(d1228ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1228ABtn);
  auto* d1229ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行Ⅻ"), this);
  d1229ABtn->setToolTip(QStringLiteral("D1229 ★A"));
  connect(d1229ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1229ABtn);
  auto* d1230ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行Ⅻ"), this);
  d1230ABtn->setToolTip(QStringLiteral("D1230 ★A"));
  connect(d1230ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1230ABtn);
  auto* d1231ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行Ⅻ"), this);
  d1231ABtn->setToolTip(QStringLiteral("D1231 ★A"));
  connect(d1231ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1231ABtn);
  auto* d1232ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行Ⅻ"), this);
  d1232ABtn->setToolTip(QStringLiteral("D1232 ★A"));
  connect(d1232ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1232ABtn);
  auto* d1233ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅻ"), this);
  d1233ABtn->setToolTip(QStringLiteral("D1233 ★A"));
  connect(d1233ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1233ABtn);
  auto* d1234ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅻ"), this);
  d1234ABtn->setToolTip(QStringLiteral("D1234 ★A"));
  connect(d1234ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1234ABtn);
  auto* d1235ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅻ"), this);
  d1235ABtn->setToolTip(QStringLiteral("D1235 ★A"));
  connect(d1235ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1235ABtn);
  auto* d1236ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅻ"), this);
  d1236ABtn->setToolTip(QStringLiteral("D1236 ★A"));
  connect(d1236ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1236ABtn);
  auto* d1237ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址Ⅻ"), this);
  d1237ABtn->setToolTip(QStringLiteral("D1237 ★A"));
  connect(d1237ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1237ABtn);
  auto* d1238ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址Ⅻ"), this);
  d1238ABtn->setToolTip(QStringLiteral("D1238 ★A"));
  connect(d1238ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1238ABtn);
  auto* d1239ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对Ⅻ"), this);
  d1239ABtn->setToolTip(QStringLiteral("D1239 ★A"));
  connect(d1239ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1239ABtn);
  auto* d1240ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对Ⅻ"), this);
  d1240ABtn->setToolTip(QStringLiteral("D1240 ★A"));
  connect(d1240ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1240ABtn);
  auto* d1241ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对Ⅻ"), this);
  d1241ABtn->setToolTip(QStringLiteral("D1241 ★A"));
  connect(d1241ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1241ABtn);
  auto* d1242ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对Ⅻ"), this);
  d1242ABtn->setToolTip(QStringLiteral("D1242 ★A"));
  connect(d1242ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1242ABtn);
  auto* d1243ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对Ⅻ"), this);
  d1243ABtn->setToolTip(QStringLiteral("D1243 ★A"));
  connect(d1243ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1243ABtn);
  auto* d1244ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对Ⅻ"), this);
  d1244ABtn->setToolTip(QStringLiteral("D1244 ★A"));
  connect(d1244ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1244ABtn);
  auto* d1245ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对Ⅻ"), this);
  d1245ABtn->setToolTip(QStringLiteral("D1245 ★A"));
  connect(d1245ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1245ABtn);
  auto* d1246ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对Ⅻ"), this);
  d1246ABtn->setToolTip(QStringLiteral("D1246 ★A"));
  connect(d1246ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1246ABtn);
  auto* d1247ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对Ⅻ"), this);
  d1247ABtn->setToolTip(QStringLiteral("D1247 ★A"));
  connect(d1247ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1247ABtn);
  auto* d1248ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对Ⅻ"), this);
  d1248ABtn->setToolTip(QStringLiteral("D1248 ★A"));
  connect(d1248ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1248ABtn);
  auto* d1249ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对Ⅻ"), this);
  d1249ABtn->setToolTip(QStringLiteral("D1249 ★A"));
  connect(d1249ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1249ABtn);
  auto* d1250ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对Ⅻ"), this);
  d1250ABtn->setToolTip(QStringLiteral("D1250 ★A"));
  connect(d1250ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1250ABtn);
  auto* d1251ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对Ⅻ"), this);
  d1251ABtn->setToolTip(QStringLiteral("D1251 ★A"));
  connect(d1251ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1251ABtn);
  auto* d1252ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对Ⅻ"), this);
  d1252ABtn->setToolTip(QStringLiteral("D1252 ★A"));
  connect(d1252ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1252ABtn);
  auto* d1253ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对Ⅻ"), this);
  d1253ABtn->setToolTip(QStringLiteral("D1253 ★A"));
  connect(d1253ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1253ABtn);
  auto* d1254ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对Ⅻ"), this);
  d1254ABtn->setToolTip(QStringLiteral("D1254 ★A"));
  connect(d1254ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1254ABtn);
  auto* d1255ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对Ⅻ"), this);
  d1255ABtn->setToolTip(QStringLiteral("D1255 ★A"));
  connect(d1255ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1255ABtn);
  auto* d1256ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对Ⅻ"), this);
  d1256ABtn->setToolTip(QStringLiteral("D1256 ★A"));
  connect(d1256ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1256ABtn);
  auto* d1257ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址Ⅻ"), this);
  d1257ABtn->setToolTip(QStringLiteral("D1257 ★A"));
  connect(d1257ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1257ABtn);
  auto* d1258ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址Ⅻ"), this);
  d1258ABtn->setToolTip(QStringLiteral("D1258 ★A"));
  connect(d1258ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1258ABtn);
  auto* d1259ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址Ⅻ"), this);
  d1259ABtn->setToolTip(QStringLiteral("D1259 ★A"));
  connect(d1259ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1259ABtn);
  auto* d1260ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址Ⅻ"), this);
  d1260ABtn->setToolTip(QStringLiteral("D1260 ★A"));
  connect(d1260ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1260ABtn);
  auto* d1261ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址Ⅻ"), this);
  d1261ABtn->setToolTip(QStringLiteral("D1261 ★A"));
  connect(d1261ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1261ABtn);
  auto* d1262ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址Ⅻ"), this);
  d1262ABtn->setToolTip(QStringLiteral("D1262 ★A"));
  connect(d1262ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1262ABtn);
  auto* d1263ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址Ⅻ"), this);
  d1263ABtn->setToolTip(QStringLiteral("D1263 ★A"));
  connect(d1263ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1263ABtn);
  auto* d1264ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址Ⅻ"), this);
  d1264ABtn->setToolTip(QStringLiteral("D1264 ★A"));
  connect(d1264ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1264ABtn);
  auto* d1265ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址Ⅻ"), this);
  d1265ABtn->setToolTip(QStringLiteral("D1265 ★A"));
  connect(d1265ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1265ABtn);
  auto* d1266ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对Ⅻ"), this);
  d1266ABtn->setToolTip(QStringLiteral("D1266 ★A"));
  connect(d1266ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1266ABtn);
  auto* d1267ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对Ⅻ"), this);
  d1267ABtn->setToolTip(QStringLiteral("D1267 ★A"));
  connect(d1267ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1267ABtn);
  auto* d1268ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对Ⅻ"), this);
  d1268ABtn->setToolTip(QStringLiteral("D1268 ★A"));
  connect(d1268ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1268ABtn);
  auto* d1269ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对Ⅻ"), this);
  d1269ABtn->setToolTip(QStringLiteral("D1269 ★A"));
  connect(d1269ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1269ABtn);
  auto* d1270ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对Ⅻ"), this);
  d1270ABtn->setToolTip(QStringLiteral("D1270 ★A"));
  connect(d1270ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1270ABtn);
  auto* d1271ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对Ⅻ"), this);
  d1271ABtn->setToolTip(QStringLiteral("D1271 ★A"));
  connect(d1271ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1271ABtn);
  auto* d1272ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对Ⅻ"), this);
  d1272ABtn->setToolTip(QStringLiteral("D1272 ★A"));
  connect(d1272ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1272ABtn);
  auto* d1273ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对Ⅻ"), this);
  d1273ABtn->setToolTip(QStringLiteral("D1273 ★A"));
  connect(d1273ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1273ABtn);
  auto* d1274ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对Ⅻ"), this);
  d1274ABtn->setToolTip(QStringLiteral("D1274 ★A"));
  connect(d1274ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1274ABtn);
  auto* d1275ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对Ⅻ"), this);
  d1275ABtn->setToolTip(QStringLiteral("D1275 ★A"));
  connect(d1275ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1275ABtn);
  auto* d1276ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对Ⅻ"), this);
  d1276ABtn->setToolTip(QStringLiteral("D1276 ★A"));
  connect(d1276ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1276ABtn);
  auto* d1277ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对Ⅻ"), this);
  d1277ABtn->setToolTip(QStringLiteral("D1277 ★A"));
  connect(d1277ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1277ABtn);
  auto* d1278ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址Ⅻ"), this);
  d1278ABtn->setToolTip(QStringLiteral("D1278 ★A"));
  connect(d1278ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1278ABtn);
  auto* d1279ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址Ⅻ"), this);
  d1279ABtn->setToolTip(QStringLiteral("D1279 ★A"));
  connect(d1279ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1279ABtn);
  auto* d1280ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址Ⅻ"), this);
  d1280ABtn->setToolTip(QStringLiteral("D1280 ★A"));
  connect(d1280ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1280ABtn);
  auto* d1281ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对Ⅻ"), this);
  d1281ABtn->setToolTip(QStringLiteral("D1281 ★A"));
  connect(d1281ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1281ABtn);
  auto* d1282ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对Ⅻ"), this);
  d1282ABtn->setToolTip(QStringLiteral("D1282 ★A"));
  connect(d1282ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1282ABtn);
  auto* d1283ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对Ⅻ"), this);
  d1283ABtn->setToolTip(QStringLiteral("D1283 ★A"));
  connect(d1283ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1283ABtn);
  auto* d1284ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对Ⅻ"), this);
  d1284ABtn->setToolTip(QStringLiteral("D1284 ★A"));
  connect(d1284ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1284ABtn);
  auto* d1285ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对Ⅻ"), this);
  d1285ABtn->setToolTip(QStringLiteral("D1285 ★A"));
  connect(d1285ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1285ABtn);
  auto* d1286ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对Ⅻ"), this);
  d1286ABtn->setToolTip(QStringLiteral("D1286 ★A"));
  connect(d1286ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1286ABtn);
  auto* d1287ABtn = new QPushButton(QStringLiteral("Soft 按址复制行Ⅻ"), this);
  d1287ABtn->setToolTip(QStringLiteral("D1287 ★A"));
  connect(d1287ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1287ABtn);
  auto* d1288ABtn = new QPushButton(QStringLiteral("HW 按址复制行Ⅻ"), this);
  d1288ABtn->setToolTip(QStringLiteral("D1288 ★A"));
  connect(d1288ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1288ABtn);
  auto* d1289ABtn = new QPushButton(QStringLiteral("Mem 按址复制行Ⅻ"), this);
  d1289ABtn->setToolTip(QStringLiteral("D1289 ★A"));
  connect(d1289ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1289ABtn);
  auto* d1290ABtn = new QPushButton(QStringLiteral("Soft 按址导出行Ⅻ"), this);
  d1290ABtn->setToolTip(QStringLiteral("D1290 ★A"));
  connect(d1290ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1290ABtn);
  auto* d1291ABtn = new QPushButton(QStringLiteral("HW 按址导出行Ⅻ"), this);
  d1291ABtn->setToolTip(QStringLiteral("D1291 ★A"));
  connect(d1291ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1291ABtn);
  auto* d1292ABtn = new QPushButton(QStringLiteral("Mem 按址导出行Ⅻ"), this);
  d1292ABtn->setToolTip(QStringLiteral("D1292 ★A"));
  connect(d1292ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1292ABtn);
  auto* d1293ABtn = new QPushButton(QStringLiteral("Soft 按址统计行Ⅻ"), this);
  d1293ABtn->setToolTip(QStringLiteral("D1293 ★A"));
  connect(d1293ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1293ABtn);
  auto* d1294ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行Ⅻ"), this);
  d1294ABtn->setToolTip(QStringLiteral("D1294 ★A"));
  connect(d1294ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1294ABtn);
  auto* d1295ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行Ⅻ"), this);
  d1295ABtn->setToolTip(QStringLiteral("D1295 ★A"));
  connect(d1295ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1295ABtn);
  auto* d1296ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行Ⅻ"), this);
  d1296ABtn->setToolTip(QStringLiteral("D1296 ★A"));
  connect(d1296ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1296ABtn);
  auto* d1297ABtn = new QPushButton(QStringLiteral("Soft 按址复制址Ⅻ"), this);
  d1297ABtn->setToolTip(QStringLiteral("D1297 ★A"));
  connect(d1297ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1297ABtn);
  auto* d1298ABtn = new QPushButton(QStringLiteral("HW 按址复制址Ⅻ"), this);
  d1298ABtn->setToolTip(QStringLiteral("D1298 ★A"));
  connect(d1298ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1298ABtn);
  auto* d1299ABtn = new QPushButton(QStringLiteral("Mem 按址复制址Ⅻ"), this);
  d1299ABtn->setToolTip(QStringLiteral("D1299 ★A"));
  connect(d1299ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1299ABtn);
  auto* d1300ABtn = new QPushButton(QStringLiteral("Soft 按址导出址Ⅻ"), this);
  d1300ABtn->setToolTip(QStringLiteral("D1300 ★A"));
  connect(d1300ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1300ABtn);
  auto* d1301ABtn = new QPushButton(QStringLiteral("HW 按址导出址Ⅻ"), this);
  d1301ABtn->setToolTip(QStringLiteral("D1301 ★A"));
  connect(d1301ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1301ABtn);
  auto* d1302ABtn = new QPushButton(QStringLiteral("Mem 按址导出址Ⅻ"), this);
  d1302ABtn->setToolTip(QStringLiteral("D1302 ★A"));
  connect(d1302ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1302ABtn);
  auto* d1303ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行Ⅻ"), this);
  d1303ABtn->setToolTip(QStringLiteral("D1303 ★A"));
  connect(d1303ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1303ABtn);
  auto* d1304ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行Ⅻ"), this);
  d1304ABtn->setToolTip(QStringLiteral("D1304 ★A"));
  connect(d1304ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1304ABtn);
  auto* d1305ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行Ⅻ"), this);
  d1305ABtn->setToolTip(QStringLiteral("D1305 ★A"));
  connect(d1305ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1305ABtn);
  auto* d1306ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行Ⅻ"), this);
  d1306ABtn->setToolTip(QStringLiteral("D1306 ★A"));
  connect(d1306ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1306ABtn);
  auto* d1307ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行Ⅻ"), this);
  d1307ABtn->setToolTip(QStringLiteral("D1307 ★A"));
  connect(d1307ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1307ABtn);
  auto* d1308ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行Ⅻ"), this);
  d1308ABtn->setToolTip(QStringLiteral("D1308 ★A"));
  connect(d1308ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1308ABtn);
  auto* d1309ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址Ⅻ"), this);
  d1309ABtn->setToolTip(QStringLiteral("D1309 ★A"));
  connect(d1309ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1309ABtn);
  auto* d1310ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址Ⅻ"), this);
  d1310ABtn->setToolTip(QStringLiteral("D1310 ★A"));
  connect(d1310ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1310ABtn);
  auto* d1311ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址Ⅻ"), this);
  d1311ABtn->setToolTip(QStringLiteral("D1311 ★A"));
  connect(d1311ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1311ABtn);
  auto* d1312ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行Ⅻ"), this);
  d1312ABtn->setToolTip(QStringLiteral("D1312 ★A"));
  connect(d1312ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1312ABtn);
  auto* d1313ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行Ⅻ"), this);
  d1313ABtn->setToolTip(QStringLiteral("D1313 ★A"));
  connect(d1313ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1313ABtn);
  auto* d1314ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行Ⅻ"), this);
  d1314ABtn->setToolTip(QStringLiteral("D1314 ★A"));
  connect(d1314ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1314ABtn);
  auto* d1315ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行Ⅻ"), this);
  d1315ABtn->setToolTip(QStringLiteral("D1315 ★A"));
  connect(d1315ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1315ABtn);
  auto* d1316ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行Ⅻ"), this);
  d1316ABtn->setToolTip(QStringLiteral("D1316 ★A"));
  connect(d1316ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1316ABtn);
  auto* d1317ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行Ⅻ"), this);
  d1317ABtn->setToolTip(QStringLiteral("D1317 ★A"));
  connect(d1317ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1317ABtn);
  auto* d1318ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行Ⅻ"), this);
  d1318ABtn->setToolTip(QStringLiteral("D1318 ★A"));
  connect(d1318ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1318ABtn);
  auto* d1319ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行Ⅻ"), this);
  d1319ABtn->setToolTip(QStringLiteral("D1319 ★A"));
  connect(d1319ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1319ABtn);
  auto* d1320ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行Ⅻ"), this);
  d1320ABtn->setToolTip(QStringLiteral("D1320 ★A"));
  connect(d1320ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1320ABtn);
  auto* d1321ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行Ⅻ"), this);
  d1321ABtn->setToolTip(QStringLiteral("D1321 ★A"));
  connect(d1321ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1321ABtn);
  auto* d1322ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行Ⅻ"), this);
  d1322ABtn->setToolTip(QStringLiteral("D1322 ★A"));
  connect(d1322ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1322ABtn);
  auto* d1323ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行Ⅻ"), this);
  d1323ABtn->setToolTip(QStringLiteral("D1323 ★A"));
  connect(d1323ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1323ABtn);
  auto* d1324ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行Ⅻ"), this);
  d1324ABtn->setToolTip(QStringLiteral("D1324 ★A"));
  connect(d1324ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1324ABtn);
  auto* d1325ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行Ⅻ"), this);
  d1325ABtn->setToolTip(QStringLiteral("D1325 ★A"));
  connect(d1325ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1325ABtn);
  auto* d1326ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行Ⅻ"), this);
  d1326ABtn->setToolTip(QStringLiteral("D1326 ★A"));
  connect(d1326ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1326ABtn);
  auto* d1327ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行Ⅻ"), this);
  d1327ABtn->setToolTip(QStringLiteral("D1327 ★A"));
  connect(d1327ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1327ABtn);
  auto* d1328ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行Ⅻ"), this);
  d1328ABtn->setToolTip(QStringLiteral("D1328 ★A"));
  connect(d1328ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1328ABtn);
  auto* d1329ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行Ⅻ"), this);
  d1329ABtn->setToolTip(QStringLiteral("D1329 ★A"));
  connect(d1329ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1329ABtn);
  auto* d1330ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行Ⅻ"), this);
  d1330ABtn->setToolTip(QStringLiteral("D1330 ★A"));
  connect(d1330ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1330ABtn);
  auto* d1331ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行Ⅻ"), this);
  d1331ABtn->setToolTip(QStringLiteral("D1331 ★A"));
  connect(d1331ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1331ABtn);
  auto* d1332ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行Ⅻ"), this);
  d1332ABtn->setToolTip(QStringLiteral("D1332 ★A"));
  connect(d1332ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1332ABtn);
  auto* d1333ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行Ⅻ"), this);
  d1333ABtn->setToolTip(QStringLiteral("D1333 ★A"));
  connect(d1333ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1333ABtn);
  auto* d1334ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行Ⅻ"), this);
  d1334ABtn->setToolTip(QStringLiteral("D1334 ★A"));
  connect(d1334ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1334ABtn);
  auto* d1335ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行Ⅻ"), this);
  d1335ABtn->setToolTip(QStringLiteral("D1335 ★A"));
  connect(d1335ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1335ABtn);
  auto* d1336ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行Ⅻ"), this);
  d1336ABtn->setToolTip(QStringLiteral("D1336 ★A"));
  connect(d1336ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1336ABtn);
  auto* d1337ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址Ⅻ"), this);
  d1337ABtn->setToolTip(QStringLiteral("D1337 ★A"));
  connect(d1337ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1337ABtn);
  auto* d1338ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址Ⅻ"), this);
  d1338ABtn->setToolTip(QStringLiteral("D1338 ★A"));
  connect(d1338ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1338ABtn);
  auto* d1339ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址Ⅻ"), this);
  d1339ABtn->setToolTip(QStringLiteral("D1339 ★A"));
  connect(d1339ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1339ABtn);
  auto* d1340ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址Ⅻ"), this);
  d1340ABtn->setToolTip(QStringLiteral("D1340 ★A"));
  connect(d1340ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1340ABtn);
  auto* d1341ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址Ⅻ"), this);
  d1341ABtn->setToolTip(QStringLiteral("D1341 ★A"));
  connect(d1341ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1341ABtn);
  auto* d1342ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址Ⅻ"), this);
  d1342ABtn->setToolTip(QStringLiteral("D1342 ★A"));
  connect(d1342ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1342ABtn);
  auto* d1343ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址Ⅻ"), this);
  d1343ABtn->setToolTip(QStringLiteral("D1343 ★A"));
  connect(d1343ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1343ABtn);
  auto* d1344ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址Ⅻ"), this);
  d1344ABtn->setToolTip(QStringLiteral("D1344 ★A"));
  connect(d1344ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1344ABtn);
  auto* d1345ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址Ⅻ"), this);
  d1345ABtn->setToolTip(QStringLiteral("D1345 ★A"));
  connect(d1345ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1345ABtn);
  auto* d1346ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址Ⅻ"), this);
  d1346ABtn->setToolTip(QStringLiteral("D1346 ★A"));
  connect(d1346ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1346ABtn);
  auto* d1347ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址Ⅻ"), this);
  d1347ABtn->setToolTip(QStringLiteral("D1347 ★A"));
  connect(d1347ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1347ABtn);
  auto* d1348ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址Ⅻ"), this);
  d1348ABtn->setToolTip(QStringLiteral("D1348 ★A"));
  connect(d1348ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1348ABtn);
  auto* d1349ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址Ⅻ"), this);
  d1349ABtn->setToolTip(QStringLiteral("D1349 ★A"));
  connect(d1349ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1349ABtn);
  auto* d1350ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址Ⅻ"), this);
  d1350ABtn->setToolTip(QStringLiteral("D1350 ★A"));
  connect(d1350ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1350ABtn);
  auto* d1351ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址Ⅻ"), this);
  d1351ABtn->setToolTip(QStringLiteral("D1351 ★A"));
  connect(d1351ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1351ABtn);
  auto* d1352ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行Ⅻ"), this);
  d1352ABtn->setToolTip(QStringLiteral("D1352 ★A"));
  connect(d1352ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1352ABtn);
  auto* d1353ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行Ⅻ"), this);
  d1353ABtn->setToolTip(QStringLiteral("D1353 ★A"));
  connect(d1353ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1353ABtn);
  auto* d1354ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行Ⅻ"), this);
  d1354ABtn->setToolTip(QStringLiteral("D1354 ★A"));
  connect(d1354ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1354ABtn);
  auto* d1355ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行Ⅻ"), this);
  d1355ABtn->setToolTip(QStringLiteral("D1355 ★A"));
  connect(d1355ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1355ABtn);
  auto* d1356ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行Ⅻ"), this);
  d1356ABtn->setToolTip(QStringLiteral("D1356 ★A"));
  connect(d1356ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1356ABtn);
  auto* d1357ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行Ⅻ"), this);
  d1357ABtn->setToolTip(QStringLiteral("D1357 ★A"));
  connect(d1357ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1357ABtn);
  auto* d1358ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址Ⅻ"), this);
  d1358ABtn->setToolTip(QStringLiteral("D1358 ★A"));
  connect(d1358ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1358ABtn);
  auto* d1359ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址Ⅻ"), this);
  d1359ABtn->setToolTip(QStringLiteral("D1359 ★A"));
  connect(d1359ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1359ABtn);
  auto* d1360ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址Ⅻ"), this);
  d1360ABtn->setToolTip(QStringLiteral("D1360 ★A"));
  connect(d1360ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1360ABtn);
  auto* d1361ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址Ⅻ"), this);
  d1361ABtn->setToolTip(QStringLiteral("D1361 ★A"));
  connect(d1361ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1361ABtn);

  // D1362–D1661 ★A
  auto* d1362ABtn = new QPushButton(QStringLiteral("Soft 按址复制行XIII"), this);
  d1362ABtn->setToolTip(QStringLiteral("D1362 ★A"));
  connect(d1362ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1362ABtn);
  auto* d1363ABtn = new QPushButton(QStringLiteral("HW 按址复制行XIII"), this);
  d1363ABtn->setToolTip(QStringLiteral("D1363 ★A"));
  connect(d1363ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1363ABtn);
  auto* d1364ABtn = new QPushButton(QStringLiteral("Mem 按址复制行XIII"), this);
  d1364ABtn->setToolTip(QStringLiteral("D1364 ★A"));
  connect(d1364ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1364ABtn);
  auto* d1365ABtn = new QPushButton(QStringLiteral("Soft 按址导出行XIII"), this);
  d1365ABtn->setToolTip(QStringLiteral("D1365 ★A"));
  connect(d1365ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1365ABtn);
  auto* d1366ABtn = new QPushButton(QStringLiteral("HW 按址导出行XIII"), this);
  d1366ABtn->setToolTip(QStringLiteral("D1366 ★A"));
  connect(d1366ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1366ABtn);
  auto* d1367ABtn = new QPushButton(QStringLiteral("Mem 按址导出行XIII"), this);
  d1367ABtn->setToolTip(QStringLiteral("D1367 ★A"));
  connect(d1367ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1367ABtn);
  auto* d1368ABtn = new QPushButton(QStringLiteral("Soft 按址统计行XIII"), this);
  d1368ABtn->setToolTip(QStringLiteral("D1368 ★A"));
  connect(d1368ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1368ABtn);
  auto* d1369ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行XIII"), this);
  d1369ABtn->setToolTip(QStringLiteral("D1369 ★A"));
  connect(d1369ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1369ABtn);
  auto* d1370ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行XIII"), this);
  d1370ABtn->setToolTip(QStringLiteral("D1370 ★A"));
  connect(d1370ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1370ABtn);
  auto* d1371ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行XIII"), this);
  d1371ABtn->setToolTip(QStringLiteral("D1371 ★A"));
  connect(d1371ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1371ABtn);
  auto* d1372ABtn = new QPushButton(QStringLiteral("Soft 按址复制址XIII"), this);
  d1372ABtn->setToolTip(QStringLiteral("D1372 ★A"));
  connect(d1372ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1372ABtn);
  auto* d1373ABtn = new QPushButton(QStringLiteral("HW 按址复制址XIII"), this);
  d1373ABtn->setToolTip(QStringLiteral("D1373 ★A"));
  connect(d1373ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1373ABtn);
  auto* d1374ABtn = new QPushButton(QStringLiteral("Mem 按址复制址XIII"), this);
  d1374ABtn->setToolTip(QStringLiteral("D1374 ★A"));
  connect(d1374ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1374ABtn);
  auto* d1375ABtn = new QPushButton(QStringLiteral("Soft 按址导出址XIII"), this);
  d1375ABtn->setToolTip(QStringLiteral("D1375 ★A"));
  connect(d1375ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1375ABtn);
  auto* d1376ABtn = new QPushButton(QStringLiteral("HW 按址导出址XIII"), this);
  d1376ABtn->setToolTip(QStringLiteral("D1376 ★A"));
  connect(d1376ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1376ABtn);
  auto* d1377ABtn = new QPushButton(QStringLiteral("Mem 按址导出址XIII"), this);
  d1377ABtn->setToolTip(QStringLiteral("D1377 ★A"));
  connect(d1377ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1377ABtn);
  auto* d1378ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行XIII"), this);
  d1378ABtn->setToolTip(QStringLiteral("D1378 ★A"));
  connect(d1378ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1378ABtn);
  auto* d1379ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行XIII"), this);
  d1379ABtn->setToolTip(QStringLiteral("D1379 ★A"));
  connect(d1379ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1379ABtn);
  auto* d1380ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行XIII"), this);
  d1380ABtn->setToolTip(QStringLiteral("D1380 ★A"));
  connect(d1380ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1380ABtn);
  auto* d1381ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行XIII"), this);
  d1381ABtn->setToolTip(QStringLiteral("D1381 ★A"));
  connect(d1381ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1381ABtn);
  auto* d1382ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行XIII"), this);
  d1382ABtn->setToolTip(QStringLiteral("D1382 ★A"));
  connect(d1382ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1382ABtn);
  auto* d1383ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行XIII"), this);
  d1383ABtn->setToolTip(QStringLiteral("D1383 ★A"));
  connect(d1383ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1383ABtn);
  auto* d1384ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址XIII"), this);
  d1384ABtn->setToolTip(QStringLiteral("D1384 ★A"));
  connect(d1384ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1384ABtn);
  auto* d1385ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址XIII"), this);
  d1385ABtn->setToolTip(QStringLiteral("D1385 ★A"));
  connect(d1385ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1385ABtn);
  auto* d1386ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址XIII"), this);
  d1386ABtn->setToolTip(QStringLiteral("D1386 ★A"));
  connect(d1386ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1386ABtn);
  auto* d1387ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行XIII"), this);
  d1387ABtn->setToolTip(QStringLiteral("D1387 ★A"));
  connect(d1387ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1387ABtn);
  auto* d1388ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行XIII"), this);
  d1388ABtn->setToolTip(QStringLiteral("D1388 ★A"));
  connect(d1388ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1388ABtn);
  auto* d1389ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行XIII"), this);
  d1389ABtn->setToolTip(QStringLiteral("D1389 ★A"));
  connect(d1389ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1389ABtn);
  auto* d1390ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行XIII"), this);
  d1390ABtn->setToolTip(QStringLiteral("D1390 ★A"));
  connect(d1390ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1390ABtn);
  auto* d1391ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行XIII"), this);
  d1391ABtn->setToolTip(QStringLiteral("D1391 ★A"));
  connect(d1391ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1391ABtn);
  auto* d1392ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行XIII"), this);
  d1392ABtn->setToolTip(QStringLiteral("D1392 ★A"));
  connect(d1392ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1392ABtn);
  auto* d1393ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行XIII"), this);
  d1393ABtn->setToolTip(QStringLiteral("D1393 ★A"));
  connect(d1393ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1393ABtn);
  auto* d1394ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行XIII"), this);
  d1394ABtn->setToolTip(QStringLiteral("D1394 ★A"));
  connect(d1394ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1394ABtn);
  auto* d1395ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行XIII"), this);
  d1395ABtn->setToolTip(QStringLiteral("D1395 ★A"));
  connect(d1395ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1395ABtn);
  auto* d1396ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行XIII"), this);
  d1396ABtn->setToolTip(QStringLiteral("D1396 ★A"));
  connect(d1396ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1396ABtn);
  auto* d1397ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行XIII"), this);
  d1397ABtn->setToolTip(QStringLiteral("D1397 ★A"));
  connect(d1397ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1397ABtn);
  auto* d1398ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行XIII"), this);
  d1398ABtn->setToolTip(QStringLiteral("D1398 ★A"));
  connect(d1398ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1398ABtn);
  auto* d1399ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行XIII"), this);
  d1399ABtn->setToolTip(QStringLiteral("D1399 ★A"));
  connect(d1399ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1399ABtn);
  auto* d1400ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行XIII"), this);
  d1400ABtn->setToolTip(QStringLiteral("D1400 ★A"));
  connect(d1400ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1400ABtn);
  auto* d1401ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行XIII"), this);
  d1401ABtn->setToolTip(QStringLiteral("D1401 ★A"));
  connect(d1401ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1401ABtn);
  auto* d1402ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行XIII"), this);
  d1402ABtn->setToolTip(QStringLiteral("D1402 ★A"));
  connect(d1402ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1402ABtn);
  auto* d1403ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行XIII"), this);
  d1403ABtn->setToolTip(QStringLiteral("D1403 ★A"));
  connect(d1403ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1403ABtn);
  auto* d1404ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行XIII"), this);
  d1404ABtn->setToolTip(QStringLiteral("D1404 ★A"));
  connect(d1404ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1404ABtn);
  auto* d1405ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行XIII"), this);
  d1405ABtn->setToolTip(QStringLiteral("D1405 ★A"));
  connect(d1405ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1405ABtn);
  auto* d1406ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行XIII"), this);
  d1406ABtn->setToolTip(QStringLiteral("D1406 ★A"));
  connect(d1406ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1406ABtn);
  auto* d1407ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行XIII"), this);
  d1407ABtn->setToolTip(QStringLiteral("D1407 ★A"));
  connect(d1407ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1407ABtn);
  auto* d1408ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行XIII"), this);
  d1408ABtn->setToolTip(QStringLiteral("D1408 ★A"));
  connect(d1408ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1408ABtn);
  auto* d1409ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行XIII"), this);
  d1409ABtn->setToolTip(QStringLiteral("D1409 ★A"));
  connect(d1409ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1409ABtn);
  auto* d1410ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行XIII"), this);
  d1410ABtn->setToolTip(QStringLiteral("D1410 ★A"));
  connect(d1410ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1410ABtn);
  auto* d1411ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行XIII"), this);
  d1411ABtn->setToolTip(QStringLiteral("D1411 ★A"));
  connect(d1411ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1411ABtn);
  auto* d1412ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址XIII"), this);
  d1412ABtn->setToolTip(QStringLiteral("D1412 ★A"));
  connect(d1412ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1412ABtn);
  auto* d1413ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址XIII"), this);
  d1413ABtn->setToolTip(QStringLiteral("D1413 ★A"));
  connect(d1413ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1413ABtn);
  auto* d1414ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址XIII"), this);
  d1414ABtn->setToolTip(QStringLiteral("D1414 ★A"));
  connect(d1414ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1414ABtn);
  auto* d1415ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址XIII"), this);
  d1415ABtn->setToolTip(QStringLiteral("D1415 ★A"));
  connect(d1415ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1415ABtn);
  auto* d1416ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址XIII"), this);
  d1416ABtn->setToolTip(QStringLiteral("D1416 ★A"));
  connect(d1416ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1416ABtn);
  auto* d1417ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址XIII"), this);
  d1417ABtn->setToolTip(QStringLiteral("D1417 ★A"));
  connect(d1417ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1417ABtn);
  auto* d1418ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址XIII"), this);
  d1418ABtn->setToolTip(QStringLiteral("D1418 ★A"));
  connect(d1418ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1418ABtn);
  auto* d1419ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址XIII"), this);
  d1419ABtn->setToolTip(QStringLiteral("D1419 ★A"));
  connect(d1419ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1419ABtn);
  auto* d1420ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址XIII"), this);
  d1420ABtn->setToolTip(QStringLiteral("D1420 ★A"));
  connect(d1420ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1420ABtn);
  auto* d1421ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址XIII"), this);
  d1421ABtn->setToolTip(QStringLiteral("D1421 ★A"));
  connect(d1421ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1421ABtn);
  auto* d1422ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址XIII"), this);
  d1422ABtn->setToolTip(QStringLiteral("D1422 ★A"));
  connect(d1422ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1422ABtn);
  auto* d1423ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址XIII"), this);
  d1423ABtn->setToolTip(QStringLiteral("D1423 ★A"));
  connect(d1423ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1423ABtn);
  auto* d1424ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址XIII"), this);
  d1424ABtn->setToolTip(QStringLiteral("D1424 ★A"));
  connect(d1424ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1424ABtn);
  auto* d1425ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址XIII"), this);
  d1425ABtn->setToolTip(QStringLiteral("D1425 ★A"));
  connect(d1425ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1425ABtn);
  auto* d1426ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址XIII"), this);
  d1426ABtn->setToolTip(QStringLiteral("D1426 ★A"));
  connect(d1426ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1426ABtn);
  auto* d1427ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行XIII"), this);
  d1427ABtn->setToolTip(QStringLiteral("D1427 ★A"));
  connect(d1427ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1427ABtn);
  auto* d1428ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行XIII"), this);
  d1428ABtn->setToolTip(QStringLiteral("D1428 ★A"));
  connect(d1428ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1428ABtn);
  auto* d1429ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行XIII"), this);
  d1429ABtn->setToolTip(QStringLiteral("D1429 ★A"));
  connect(d1429ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1429ABtn);
  auto* d1430ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行XIII"), this);
  d1430ABtn->setToolTip(QStringLiteral("D1430 ★A"));
  connect(d1430ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1430ABtn);
  auto* d1431ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行XIII"), this);
  d1431ABtn->setToolTip(QStringLiteral("D1431 ★A"));
  connect(d1431ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1431ABtn);
  auto* d1432ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行XIII"), this);
  d1432ABtn->setToolTip(QStringLiteral("D1432 ★A"));
  connect(d1432ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1432ABtn);
  auto* d1433ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址XIII"), this);
  d1433ABtn->setToolTip(QStringLiteral("D1433 ★A"));
  connect(d1433ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1433ABtn);
  auto* d1434ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址XIII"), this);
  d1434ABtn->setToolTip(QStringLiteral("D1434 ★A"));
  connect(d1434ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1434ABtn);
  auto* d1435ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址XIII"), this);
  d1435ABtn->setToolTip(QStringLiteral("D1435 ★A"));
  connect(d1435ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1435ABtn);
  auto* d1436ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址XIII"), this);
  d1436ABtn->setToolTip(QStringLiteral("D1436 ★A"));
  connect(d1436ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1436ABtn);
  auto* d1437ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址XIII"), this);
  d1437ABtn->setToolTip(QStringLiteral("D1437 ★A"));
  connect(d1437ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1437ABtn);
  auto* d1438ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址XIII"), this);
  d1438ABtn->setToolTip(QStringLiteral("D1438 ★A"));
  connect(d1438ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1438ABtn);
  auto* d1439ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对XIII"), this);
  d1439ABtn->setToolTip(QStringLiteral("D1439 ★A"));
  connect(d1439ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1439ABtn);
  auto* d1440ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对XIII"), this);
  d1440ABtn->setToolTip(QStringLiteral("D1440 ★A"));
  connect(d1440ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1440ABtn);
  auto* d1441ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对XIII"), this);
  d1441ABtn->setToolTip(QStringLiteral("D1441 ★A"));
  connect(d1441ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1441ABtn);
  auto* d1442ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对XIII"), this);
  d1442ABtn->setToolTip(QStringLiteral("D1442 ★A"));
  connect(d1442ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1442ABtn);
  auto* d1443ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对XIII"), this);
  d1443ABtn->setToolTip(QStringLiteral("D1443 ★A"));
  connect(d1443ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1443ABtn);
  auto* d1444ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对XIII"), this);
  d1444ABtn->setToolTip(QStringLiteral("D1444 ★A"));
  connect(d1444ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1444ABtn);
  auto* d1445ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对XIII"), this);
  d1445ABtn->setToolTip(QStringLiteral("D1445 ★A"));
  connect(d1445ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1445ABtn);
  auto* d1446ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对XIII"), this);
  d1446ABtn->setToolTip(QStringLiteral("D1446 ★A"));
  connect(d1446ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1446ABtn);
  auto* d1447ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对XIII"), this);
  d1447ABtn->setToolTip(QStringLiteral("D1447 ★A"));
  connect(d1447ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1447ABtn);
  auto* d1448ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对XIII"), this);
  d1448ABtn->setToolTip(QStringLiteral("D1448 ★A"));
  connect(d1448ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1448ABtn);
  auto* d1449ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对XIII"), this);
  d1449ABtn->setToolTip(QStringLiteral("D1449 ★A"));
  connect(d1449ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1449ABtn);
  auto* d1450ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对XIII"), this);
  d1450ABtn->setToolTip(QStringLiteral("D1450 ★A"));
  connect(d1450ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1450ABtn);
  auto* d1451ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对XIII"), this);
  d1451ABtn->setToolTip(QStringLiteral("D1451 ★A"));
  connect(d1451ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1451ABtn);
  auto* d1452ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对XIII"), this);
  d1452ABtn->setToolTip(QStringLiteral("D1452 ★A"));
  connect(d1452ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1452ABtn);
  auto* d1453ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对XIII"), this);
  d1453ABtn->setToolTip(QStringLiteral("D1453 ★A"));
  connect(d1453ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1453ABtn);
  auto* d1454ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对XIII"), this);
  d1454ABtn->setToolTip(QStringLiteral("D1454 ★A"));
  connect(d1454ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1454ABtn);
  auto* d1455ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对XIII"), this);
  d1455ABtn->setToolTip(QStringLiteral("D1455 ★A"));
  connect(d1455ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1455ABtn);
  auto* d1456ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对XIII"), this);
  d1456ABtn->setToolTip(QStringLiteral("D1456 ★A"));
  connect(d1456ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1456ABtn);
  auto* d1457ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址XIII"), this);
  d1457ABtn->setToolTip(QStringLiteral("D1457 ★A"));
  connect(d1457ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1457ABtn);
  auto* d1458ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址XIII"), this);
  d1458ABtn->setToolTip(QStringLiteral("D1458 ★A"));
  connect(d1458ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1458ABtn);
  auto* d1459ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址XIII"), this);
  d1459ABtn->setToolTip(QStringLiteral("D1459 ★A"));
  connect(d1459ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1459ABtn);
  auto* d1460ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址XIII"), this);
  d1460ABtn->setToolTip(QStringLiteral("D1460 ★A"));
  connect(d1460ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1460ABtn);
  auto* d1461ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址XIII"), this);
  d1461ABtn->setToolTip(QStringLiteral("D1461 ★A"));
  connect(d1461ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1461ABtn);
  auto* d1462ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址XIII"), this);
  d1462ABtn->setToolTip(QStringLiteral("D1462 ★A"));
  connect(d1462ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1462ABtn);
  auto* d1463ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址XIII"), this);
  d1463ABtn->setToolTip(QStringLiteral("D1463 ★A"));
  connect(d1463ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1463ABtn);
  auto* d1464ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址XIII"), this);
  d1464ABtn->setToolTip(QStringLiteral("D1464 ★A"));
  connect(d1464ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1464ABtn);
  auto* d1465ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址XIII"), this);
  d1465ABtn->setToolTip(QStringLiteral("D1465 ★A"));
  connect(d1465ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1465ABtn);
  auto* d1466ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对XIII"), this);
  d1466ABtn->setToolTip(QStringLiteral("D1466 ★A"));
  connect(d1466ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1466ABtn);
  auto* d1467ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对XIII"), this);
  d1467ABtn->setToolTip(QStringLiteral("D1467 ★A"));
  connect(d1467ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1467ABtn);
  auto* d1468ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对XIII"), this);
  d1468ABtn->setToolTip(QStringLiteral("D1468 ★A"));
  connect(d1468ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1468ABtn);
  auto* d1469ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对XIII"), this);
  d1469ABtn->setToolTip(QStringLiteral("D1469 ★A"));
  connect(d1469ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1469ABtn);
  auto* d1470ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对XIII"), this);
  d1470ABtn->setToolTip(QStringLiteral("D1470 ★A"));
  connect(d1470ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1470ABtn);
  auto* d1471ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对XIII"), this);
  d1471ABtn->setToolTip(QStringLiteral("D1471 ★A"));
  connect(d1471ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1471ABtn);
  auto* d1472ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对XIII"), this);
  d1472ABtn->setToolTip(QStringLiteral("D1472 ★A"));
  connect(d1472ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1472ABtn);
  auto* d1473ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对XIII"), this);
  d1473ABtn->setToolTip(QStringLiteral("D1473 ★A"));
  connect(d1473ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1473ABtn);
  auto* d1474ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对XIII"), this);
  d1474ABtn->setToolTip(QStringLiteral("D1474 ★A"));
  connect(d1474ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1474ABtn);
  auto* d1475ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对XIII"), this);
  d1475ABtn->setToolTip(QStringLiteral("D1475 ★A"));
  connect(d1475ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1475ABtn);
  auto* d1476ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对XIII"), this);
  d1476ABtn->setToolTip(QStringLiteral("D1476 ★A"));
  connect(d1476ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1476ABtn);
  auto* d1477ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对XIII"), this);
  d1477ABtn->setToolTip(QStringLiteral("D1477 ★A"));
  connect(d1477ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1477ABtn);
  auto* d1478ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址XIII"), this);
  d1478ABtn->setToolTip(QStringLiteral("D1478 ★A"));
  connect(d1478ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1478ABtn);
  auto* d1479ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址XIII"), this);
  d1479ABtn->setToolTip(QStringLiteral("D1479 ★A"));
  connect(d1479ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1479ABtn);
  auto* d1480ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址XIII"), this);
  d1480ABtn->setToolTip(QStringLiteral("D1480 ★A"));
  connect(d1480ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1480ABtn);
  auto* d1481ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对XIII"), this);
  d1481ABtn->setToolTip(QStringLiteral("D1481 ★A"));
  connect(d1481ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1481ABtn);
  auto* d1482ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对XIII"), this);
  d1482ABtn->setToolTip(QStringLiteral("D1482 ★A"));
  connect(d1482ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1482ABtn);
  auto* d1483ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对XIII"), this);
  d1483ABtn->setToolTip(QStringLiteral("D1483 ★A"));
  connect(d1483ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1483ABtn);
  auto* d1484ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对XIII"), this);
  d1484ABtn->setToolTip(QStringLiteral("D1484 ★A"));
  connect(d1484ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1484ABtn);
  auto* d1485ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对XIII"), this);
  d1485ABtn->setToolTip(QStringLiteral("D1485 ★A"));
  connect(d1485ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1485ABtn);
  auto* d1486ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对XIII"), this);
  d1486ABtn->setToolTip(QStringLiteral("D1486 ★A"));
  connect(d1486ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1486ABtn);
  auto* d1487ABtn = new QPushButton(QStringLiteral("Soft 按址复制行XIII"), this);
  d1487ABtn->setToolTip(QStringLiteral("D1487 ★A"));
  connect(d1487ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1487ABtn);
  auto* d1488ABtn = new QPushButton(QStringLiteral("HW 按址复制行XIII"), this);
  d1488ABtn->setToolTip(QStringLiteral("D1488 ★A"));
  connect(d1488ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1488ABtn);
  auto* d1489ABtn = new QPushButton(QStringLiteral("Mem 按址复制行XIII"), this);
  d1489ABtn->setToolTip(QStringLiteral("D1489 ★A"));
  connect(d1489ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1489ABtn);
  auto* d1490ABtn = new QPushButton(QStringLiteral("Soft 按址导出行XIII"), this);
  d1490ABtn->setToolTip(QStringLiteral("D1490 ★A"));
  connect(d1490ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1490ABtn);
  auto* d1491ABtn = new QPushButton(QStringLiteral("HW 按址导出行XIII"), this);
  d1491ABtn->setToolTip(QStringLiteral("D1491 ★A"));
  connect(d1491ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1491ABtn);
  auto* d1492ABtn = new QPushButton(QStringLiteral("Mem 按址导出行XIII"), this);
  d1492ABtn->setToolTip(QStringLiteral("D1492 ★A"));
  connect(d1492ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1492ABtn);
  auto* d1493ABtn = new QPushButton(QStringLiteral("Soft 按址统计行XIII"), this);
  d1493ABtn->setToolTip(QStringLiteral("D1493 ★A"));
  connect(d1493ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1493ABtn);
  auto* d1494ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行XIII"), this);
  d1494ABtn->setToolTip(QStringLiteral("D1494 ★A"));
  connect(d1494ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1494ABtn);
  auto* d1495ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行XIII"), this);
  d1495ABtn->setToolTip(QStringLiteral("D1495 ★A"));
  connect(d1495ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1495ABtn);
  auto* d1496ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行XIII"), this);
  d1496ABtn->setToolTip(QStringLiteral("D1496 ★A"));
  connect(d1496ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1496ABtn);
  auto* d1497ABtn = new QPushButton(QStringLiteral("Soft 按址复制址XIII"), this);
  d1497ABtn->setToolTip(QStringLiteral("D1497 ★A"));
  connect(d1497ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1497ABtn);
  auto* d1498ABtn = new QPushButton(QStringLiteral("HW 按址复制址XIII"), this);
  d1498ABtn->setToolTip(QStringLiteral("D1498 ★A"));
  connect(d1498ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1498ABtn);
  auto* d1499ABtn = new QPushButton(QStringLiteral("Mem 按址复制址XIII"), this);
  d1499ABtn->setToolTip(QStringLiteral("D1499 ★A"));
  connect(d1499ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1499ABtn);
  auto* d1500ABtn = new QPushButton(QStringLiteral("Soft 按址导出址XIII"), this);
  d1500ABtn->setToolTip(QStringLiteral("D1500 ★A"));
  connect(d1500ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1500ABtn);
  auto* d1501ABtn = new QPushButton(QStringLiteral("HW 按址导出址XIII"), this);
  d1501ABtn->setToolTip(QStringLiteral("D1501 ★A"));
  connect(d1501ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1501ABtn);
  auto* d1502ABtn = new QPushButton(QStringLiteral("Mem 按址导出址XIII"), this);
  d1502ABtn->setToolTip(QStringLiteral("D1502 ★A"));
  connect(d1502ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1502ABtn);
  auto* d1503ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行XIII"), this);
  d1503ABtn->setToolTip(QStringLiteral("D1503 ★A"));
  connect(d1503ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1503ABtn);
  auto* d1504ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行XIII"), this);
  d1504ABtn->setToolTip(QStringLiteral("D1504 ★A"));
  connect(d1504ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1504ABtn);
  auto* d1505ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行XIII"), this);
  d1505ABtn->setToolTip(QStringLiteral("D1505 ★A"));
  connect(d1505ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1505ABtn);
  auto* d1506ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行XIII"), this);
  d1506ABtn->setToolTip(QStringLiteral("D1506 ★A"));
  connect(d1506ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1506ABtn);
  auto* d1507ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行XIII"), this);
  d1507ABtn->setToolTip(QStringLiteral("D1507 ★A"));
  connect(d1507ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1507ABtn);
  auto* d1508ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行XIII"), this);
  d1508ABtn->setToolTip(QStringLiteral("D1508 ★A"));
  connect(d1508ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1508ABtn);
  auto* d1509ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址XIII"), this);
  d1509ABtn->setToolTip(QStringLiteral("D1509 ★A"));
  connect(d1509ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1509ABtn);
  auto* d1510ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址XIII"), this);
  d1510ABtn->setToolTip(QStringLiteral("D1510 ★A"));
  connect(d1510ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1510ABtn);
  auto* d1511ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址XIII"), this);
  d1511ABtn->setToolTip(QStringLiteral("D1511 ★A"));
  connect(d1511ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1511ABtn);
  auto* d1512ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行XIII"), this);
  d1512ABtn->setToolTip(QStringLiteral("D1512 ★A"));
  connect(d1512ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1512ABtn);
  auto* d1513ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行XIII"), this);
  d1513ABtn->setToolTip(QStringLiteral("D1513 ★A"));
  connect(d1513ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1513ABtn);
  auto* d1514ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行XIII"), this);
  d1514ABtn->setToolTip(QStringLiteral("D1514 ★A"));
  connect(d1514ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1514ABtn);
  auto* d1515ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行XIII"), this);
  d1515ABtn->setToolTip(QStringLiteral("D1515 ★A"));
  connect(d1515ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1515ABtn);
  auto* d1516ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行XIII"), this);
  d1516ABtn->setToolTip(QStringLiteral("D1516 ★A"));
  connect(d1516ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1516ABtn);
  auto* d1517ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行XIII"), this);
  d1517ABtn->setToolTip(QStringLiteral("D1517 ★A"));
  connect(d1517ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1517ABtn);
  auto* d1518ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行XIII"), this);
  d1518ABtn->setToolTip(QStringLiteral("D1518 ★A"));
  connect(d1518ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1518ABtn);
  auto* d1519ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行XIII"), this);
  d1519ABtn->setToolTip(QStringLiteral("D1519 ★A"));
  connect(d1519ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1519ABtn);
  auto* d1520ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行XIII"), this);
  d1520ABtn->setToolTip(QStringLiteral("D1520 ★A"));
  connect(d1520ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1520ABtn);
  auto* d1521ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行XIII"), this);
  d1521ABtn->setToolTip(QStringLiteral("D1521 ★A"));
  connect(d1521ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1521ABtn);
  auto* d1522ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行XIII"), this);
  d1522ABtn->setToolTip(QStringLiteral("D1522 ★A"));
  connect(d1522ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1522ABtn);
  auto* d1523ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行XIII"), this);
  d1523ABtn->setToolTip(QStringLiteral("D1523 ★A"));
  connect(d1523ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1523ABtn);
  auto* d1524ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行XIII"), this);
  d1524ABtn->setToolTip(QStringLiteral("D1524 ★A"));
  connect(d1524ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1524ABtn);
  auto* d1525ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行XIII"), this);
  d1525ABtn->setToolTip(QStringLiteral("D1525 ★A"));
  connect(d1525ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1525ABtn);
  auto* d1526ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行XIII"), this);
  d1526ABtn->setToolTip(QStringLiteral("D1526 ★A"));
  connect(d1526ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1526ABtn);
  auto* d1527ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行XIII"), this);
  d1527ABtn->setToolTip(QStringLiteral("D1527 ★A"));
  connect(d1527ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1527ABtn);
  auto* d1528ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行XIII"), this);
  d1528ABtn->setToolTip(QStringLiteral("D1528 ★A"));
  connect(d1528ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1528ABtn);
  auto* d1529ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行XIII"), this);
  d1529ABtn->setToolTip(QStringLiteral("D1529 ★A"));
  connect(d1529ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1529ABtn);
  auto* d1530ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行XIII"), this);
  d1530ABtn->setToolTip(QStringLiteral("D1530 ★A"));
  connect(d1530ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1530ABtn);
  auto* d1531ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行XIII"), this);
  d1531ABtn->setToolTip(QStringLiteral("D1531 ★A"));
  connect(d1531ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1531ABtn);
  auto* d1532ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行XIII"), this);
  d1532ABtn->setToolTip(QStringLiteral("D1532 ★A"));
  connect(d1532ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1532ABtn);
  auto* d1533ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行XIII"), this);
  d1533ABtn->setToolTip(QStringLiteral("D1533 ★A"));
  connect(d1533ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1533ABtn);
  auto* d1534ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行XIII"), this);
  d1534ABtn->setToolTip(QStringLiteral("D1534 ★A"));
  connect(d1534ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1534ABtn);
  auto* d1535ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行XIII"), this);
  d1535ABtn->setToolTip(QStringLiteral("D1535 ★A"));
  connect(d1535ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1535ABtn);
  auto* d1536ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行XIII"), this);
  d1536ABtn->setToolTip(QStringLiteral("D1536 ★A"));
  connect(d1536ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1536ABtn);
  auto* d1537ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址XIII"), this);
  d1537ABtn->setToolTip(QStringLiteral("D1537 ★A"));
  connect(d1537ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1537ABtn);
  auto* d1538ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址XIII"), this);
  d1538ABtn->setToolTip(QStringLiteral("D1538 ★A"));
  connect(d1538ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1538ABtn);
  auto* d1539ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址XIII"), this);
  d1539ABtn->setToolTip(QStringLiteral("D1539 ★A"));
  connect(d1539ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1539ABtn);
  auto* d1540ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址XIII"), this);
  d1540ABtn->setToolTip(QStringLiteral("D1540 ★A"));
  connect(d1540ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1540ABtn);
  auto* d1541ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址XIII"), this);
  d1541ABtn->setToolTip(QStringLiteral("D1541 ★A"));
  connect(d1541ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1541ABtn);
  auto* d1542ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址XIII"), this);
  d1542ABtn->setToolTip(QStringLiteral("D1542 ★A"));
  connect(d1542ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1542ABtn);
  auto* d1543ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址XIII"), this);
  d1543ABtn->setToolTip(QStringLiteral("D1543 ★A"));
  connect(d1543ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1543ABtn);
  auto* d1544ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址XIII"), this);
  d1544ABtn->setToolTip(QStringLiteral("D1544 ★A"));
  connect(d1544ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1544ABtn);
  auto* d1545ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址XIII"), this);
  d1545ABtn->setToolTip(QStringLiteral("D1545 ★A"));
  connect(d1545ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1545ABtn);
  auto* d1546ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址XIII"), this);
  d1546ABtn->setToolTip(QStringLiteral("D1546 ★A"));
  connect(d1546ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1546ABtn);
  auto* d1547ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址XIII"), this);
  d1547ABtn->setToolTip(QStringLiteral("D1547 ★A"));
  connect(d1547ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1547ABtn);
  auto* d1548ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址XIII"), this);
  d1548ABtn->setToolTip(QStringLiteral("D1548 ★A"));
  connect(d1548ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1548ABtn);
  auto* d1549ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址XIII"), this);
  d1549ABtn->setToolTip(QStringLiteral("D1549 ★A"));
  connect(d1549ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1549ABtn);
  auto* d1550ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址XIII"), this);
  d1550ABtn->setToolTip(QStringLiteral("D1550 ★A"));
  connect(d1550ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1550ABtn);
  auto* d1551ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址XIII"), this);
  d1551ABtn->setToolTip(QStringLiteral("D1551 ★A"));
  connect(d1551ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1551ABtn);
  auto* d1552ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行XIII"), this);
  d1552ABtn->setToolTip(QStringLiteral("D1552 ★A"));
  connect(d1552ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1552ABtn);
  auto* d1553ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行XIII"), this);
  d1553ABtn->setToolTip(QStringLiteral("D1553 ★A"));
  connect(d1553ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1553ABtn);
  auto* d1554ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行XIII"), this);
  d1554ABtn->setToolTip(QStringLiteral("D1554 ★A"));
  connect(d1554ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1554ABtn);
  auto* d1555ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行XIII"), this);
  d1555ABtn->setToolTip(QStringLiteral("D1555 ★A"));
  connect(d1555ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1555ABtn);
  auto* d1556ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行XIII"), this);
  d1556ABtn->setToolTip(QStringLiteral("D1556 ★A"));
  connect(d1556ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1556ABtn);
  auto* d1557ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行XIII"), this);
  d1557ABtn->setToolTip(QStringLiteral("D1557 ★A"));
  connect(d1557ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1557ABtn);
  auto* d1558ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址XIII"), this);
  d1558ABtn->setToolTip(QStringLiteral("D1558 ★A"));
  connect(d1558ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1558ABtn);
  auto* d1559ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址XIII"), this);
  d1559ABtn->setToolTip(QStringLiteral("D1559 ★A"));
  connect(d1559ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1559ABtn);
  auto* d1560ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址XIII"), this);
  d1560ABtn->setToolTip(QStringLiteral("D1560 ★A"));
  connect(d1560ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1560ABtn);
  auto* d1561ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址XIII"), this);
  d1561ABtn->setToolTip(QStringLiteral("D1561 ★A"));
  connect(d1561ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1561ABtn);
  auto* d1562ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址XIII"), this);
  d1562ABtn->setToolTip(QStringLiteral("D1562 ★A"));
  connect(d1562ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1562ABtn);
  auto* d1563ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址XIII"), this);
  d1563ABtn->setToolTip(QStringLiteral("D1563 ★A"));
  connect(d1563ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1563ABtn);
  auto* d1564ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对XIII"), this);
  d1564ABtn->setToolTip(QStringLiteral("D1564 ★A"));
  connect(d1564ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1564ABtn);
  auto* d1565ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对XIII"), this);
  d1565ABtn->setToolTip(QStringLiteral("D1565 ★A"));
  connect(d1565ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1565ABtn);
  auto* d1566ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对XIII"), this);
  d1566ABtn->setToolTip(QStringLiteral("D1566 ★A"));
  connect(d1566ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1566ABtn);
  auto* d1567ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对XIII"), this);
  d1567ABtn->setToolTip(QStringLiteral("D1567 ★A"));
  connect(d1567ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1567ABtn);
  auto* d1568ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对XIII"), this);
  d1568ABtn->setToolTip(QStringLiteral("D1568 ★A"));
  connect(d1568ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1568ABtn);
  auto* d1569ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对XIII"), this);
  d1569ABtn->setToolTip(QStringLiteral("D1569 ★A"));
  connect(d1569ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1569ABtn);
  auto* d1570ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对XIII"), this);
  d1570ABtn->setToolTip(QStringLiteral("D1570 ★A"));
  connect(d1570ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1570ABtn);
  auto* d1571ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对XIII"), this);
  d1571ABtn->setToolTip(QStringLiteral("D1571 ★A"));
  connect(d1571ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1571ABtn);
  auto* d1572ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对XIII"), this);
  d1572ABtn->setToolTip(QStringLiteral("D1572 ★A"));
  connect(d1572ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1572ABtn);
  auto* d1573ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对XIII"), this);
  d1573ABtn->setToolTip(QStringLiteral("D1573 ★A"));
  connect(d1573ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1573ABtn);
  auto* d1574ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对XIII"), this);
  d1574ABtn->setToolTip(QStringLiteral("D1574 ★A"));
  connect(d1574ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1574ABtn);
  auto* d1575ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对XIII"), this);
  d1575ABtn->setToolTip(QStringLiteral("D1575 ★A"));
  connect(d1575ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1575ABtn);
  auto* d1576ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对XIII"), this);
  d1576ABtn->setToolTip(QStringLiteral("D1576 ★A"));
  connect(d1576ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1576ABtn);
  auto* d1577ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对XIII"), this);
  d1577ABtn->setToolTip(QStringLiteral("D1577 ★A"));
  connect(d1577ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1577ABtn);
  auto* d1578ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对XIII"), this);
  d1578ABtn->setToolTip(QStringLiteral("D1578 ★A"));
  connect(d1578ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1578ABtn);
  auto* d1579ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对XIII"), this);
  d1579ABtn->setToolTip(QStringLiteral("D1579 ★A"));
  connect(d1579ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1579ABtn);
  auto* d1580ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对XIII"), this);
  d1580ABtn->setToolTip(QStringLiteral("D1580 ★A"));
  connect(d1580ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1580ABtn);
  auto* d1581ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对XIII"), this);
  d1581ABtn->setToolTip(QStringLiteral("D1581 ★A"));
  connect(d1581ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1581ABtn);
  auto* d1582ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址XIII"), this);
  d1582ABtn->setToolTip(QStringLiteral("D1582 ★A"));
  connect(d1582ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1582ABtn);
  auto* d1583ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址XIII"), this);
  d1583ABtn->setToolTip(QStringLiteral("D1583 ★A"));
  connect(d1583ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1583ABtn);
  auto* d1584ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址XIII"), this);
  d1584ABtn->setToolTip(QStringLiteral("D1584 ★A"));
  connect(d1584ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1584ABtn);
  auto* d1585ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址XIII"), this);
  d1585ABtn->setToolTip(QStringLiteral("D1585 ★A"));
  connect(d1585ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1585ABtn);
  auto* d1586ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址XIII"), this);
  d1586ABtn->setToolTip(QStringLiteral("D1586 ★A"));
  connect(d1586ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1586ABtn);
  auto* d1587ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址XIII"), this);
  d1587ABtn->setToolTip(QStringLiteral("D1587 ★A"));
  connect(d1587ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1587ABtn);
  auto* d1588ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址XIII"), this);
  d1588ABtn->setToolTip(QStringLiteral("D1588 ★A"));
  connect(d1588ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1588ABtn);
  auto* d1589ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址XIII"), this);
  d1589ABtn->setToolTip(QStringLiteral("D1589 ★A"));
  connect(d1589ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1589ABtn);
  auto* d1590ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址XIII"), this);
  d1590ABtn->setToolTip(QStringLiteral("D1590 ★A"));
  connect(d1590ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1590ABtn);
  auto* d1591ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对XIII"), this);
  d1591ABtn->setToolTip(QStringLiteral("D1591 ★A"));
  connect(d1591ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1591ABtn);
  auto* d1592ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对XIII"), this);
  d1592ABtn->setToolTip(QStringLiteral("D1592 ★A"));
  connect(d1592ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1592ABtn);
  auto* d1593ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对XIII"), this);
  d1593ABtn->setToolTip(QStringLiteral("D1593 ★A"));
  connect(d1593ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1593ABtn);
  auto* d1594ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对XIII"), this);
  d1594ABtn->setToolTip(QStringLiteral("D1594 ★A"));
  connect(d1594ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1594ABtn);
  auto* d1595ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对XIII"), this);
  d1595ABtn->setToolTip(QStringLiteral("D1595 ★A"));
  connect(d1595ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1595ABtn);
  auto* d1596ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对XIII"), this);
  d1596ABtn->setToolTip(QStringLiteral("D1596 ★A"));
  connect(d1596ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1596ABtn);
  auto* d1597ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对XIII"), this);
  d1597ABtn->setToolTip(QStringLiteral("D1597 ★A"));
  connect(d1597ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1597ABtn);
  auto* d1598ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对XIII"), this);
  d1598ABtn->setToolTip(QStringLiteral("D1598 ★A"));
  connect(d1598ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1598ABtn);
  auto* d1599ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对XIII"), this);
  d1599ABtn->setToolTip(QStringLiteral("D1599 ★A"));
  connect(d1599ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1599ABtn);
  auto* d1600ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对XIII"), this);
  d1600ABtn->setToolTip(QStringLiteral("D1600 ★A"));
  connect(d1600ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1600ABtn);
  auto* d1601ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对XIII"), this);
  d1601ABtn->setToolTip(QStringLiteral("D1601 ★A"));
  connect(d1601ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1601ABtn);
  auto* d1602ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对XIII"), this);
  d1602ABtn->setToolTip(QStringLiteral("D1602 ★A"));
  connect(d1602ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1602ABtn);
  auto* d1603ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址XIII"), this);
  d1603ABtn->setToolTip(QStringLiteral("D1603 ★A"));
  connect(d1603ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1603ABtn);
  auto* d1604ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址XIII"), this);
  d1604ABtn->setToolTip(QStringLiteral("D1604 ★A"));
  connect(d1604ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1604ABtn);
  auto* d1605ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址XIII"), this);
  d1605ABtn->setToolTip(QStringLiteral("D1605 ★A"));
  connect(d1605ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1605ABtn);
  auto* d1606ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对XIII"), this);
  d1606ABtn->setToolTip(QStringLiteral("D1606 ★A"));
  connect(d1606ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1606ABtn);
  auto* d1607ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对XIII"), this);
  d1607ABtn->setToolTip(QStringLiteral("D1607 ★A"));
  connect(d1607ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1607ABtn);
  auto* d1608ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对XIII"), this);
  d1608ABtn->setToolTip(QStringLiteral("D1608 ★A"));
  connect(d1608ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1608ABtn);
  auto* d1609ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对XIII"), this);
  d1609ABtn->setToolTip(QStringLiteral("D1609 ★A"));
  connect(d1609ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1609ABtn);
  auto* d1610ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对XIII"), this);
  d1610ABtn->setToolTip(QStringLiteral("D1610 ★A"));
  connect(d1610ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1610ABtn);
  auto* d1611ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对XIII"), this);
  d1611ABtn->setToolTip(QStringLiteral("D1611 ★A"));
  connect(d1611ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1611ABtn);
  auto* d1612ABtn = new QPushButton(QStringLiteral("Soft 按址复制行XIII"), this);
  d1612ABtn->setToolTip(QStringLiteral("D1612 ★A"));
  connect(d1612ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1612ABtn);
  auto* d1613ABtn = new QPushButton(QStringLiteral("HW 按址复制行XIII"), this);
  d1613ABtn->setToolTip(QStringLiteral("D1613 ★A"));
  connect(d1613ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1613ABtn);
  auto* d1614ABtn = new QPushButton(QStringLiteral("Mem 按址复制行XIII"), this);
  d1614ABtn->setToolTip(QStringLiteral("D1614 ★A"));
  connect(d1614ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1614ABtn);
  auto* d1615ABtn = new QPushButton(QStringLiteral("Soft 按址导出行XIII"), this);
  d1615ABtn->setToolTip(QStringLiteral("D1615 ★A"));
  connect(d1615ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1615ABtn);
  auto* d1616ABtn = new QPushButton(QStringLiteral("HW 按址导出行XIII"), this);
  d1616ABtn->setToolTip(QStringLiteral("D1616 ★A"));
  connect(d1616ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1616ABtn);
  auto* d1617ABtn = new QPushButton(QStringLiteral("Mem 按址导出行XIII"), this);
  d1617ABtn->setToolTip(QStringLiteral("D1617 ★A"));
  connect(d1617ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1617ABtn);
  auto* d1618ABtn = new QPushButton(QStringLiteral("Soft 按址统计行XIII"), this);
  d1618ABtn->setToolTip(QStringLiteral("D1618 ★A"));
  connect(d1618ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1618ABtn);
  auto* d1619ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行XIII"), this);
  d1619ABtn->setToolTip(QStringLiteral("D1619 ★A"));
  connect(d1619ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1619ABtn);
  auto* d1620ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行XIII"), this);
  d1620ABtn->setToolTip(QStringLiteral("D1620 ★A"));
  connect(d1620ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1620ABtn);
  auto* d1621ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行XIII"), this);
  d1621ABtn->setToolTip(QStringLiteral("D1621 ★A"));
  connect(d1621ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1621ABtn);
  auto* d1622ABtn = new QPushButton(QStringLiteral("Soft 按址复制址XIII"), this);
  d1622ABtn->setToolTip(QStringLiteral("D1622 ★A"));
  connect(d1622ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1622ABtn);
  auto* d1623ABtn = new QPushButton(QStringLiteral("HW 按址复制址XIII"), this);
  d1623ABtn->setToolTip(QStringLiteral("D1623 ★A"));
  connect(d1623ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1623ABtn);
  auto* d1624ABtn = new QPushButton(QStringLiteral("Mem 按址复制址XIII"), this);
  d1624ABtn->setToolTip(QStringLiteral("D1624 ★A"));
  connect(d1624ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1624ABtn);
  auto* d1625ABtn = new QPushButton(QStringLiteral("Soft 按址导出址XIII"), this);
  d1625ABtn->setToolTip(QStringLiteral("D1625 ★A"));
  connect(d1625ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1625ABtn);
  auto* d1626ABtn = new QPushButton(QStringLiteral("HW 按址导出址XIII"), this);
  d1626ABtn->setToolTip(QStringLiteral("D1626 ★A"));
  connect(d1626ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1626ABtn);
  auto* d1627ABtn = new QPushButton(QStringLiteral("Mem 按址导出址XIII"), this);
  d1627ABtn->setToolTip(QStringLiteral("D1627 ★A"));
  connect(d1627ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1627ABtn);
  auto* d1628ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行XIII"), this);
  d1628ABtn->setToolTip(QStringLiteral("D1628 ★A"));
  connect(d1628ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1628ABtn);
  auto* d1629ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行XIII"), this);
  d1629ABtn->setToolTip(QStringLiteral("D1629 ★A"));
  connect(d1629ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1629ABtn);
  auto* d1630ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行XIII"), this);
  d1630ABtn->setToolTip(QStringLiteral("D1630 ★A"));
  connect(d1630ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1630ABtn);
  auto* d1631ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行XIII"), this);
  d1631ABtn->setToolTip(QStringLiteral("D1631 ★A"));
  connect(d1631ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1631ABtn);
  auto* d1632ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行XIII"), this);
  d1632ABtn->setToolTip(QStringLiteral("D1632 ★A"));
  connect(d1632ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1632ABtn);
  auto* d1633ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行XIII"), this);
  d1633ABtn->setToolTip(QStringLiteral("D1633 ★A"));
  connect(d1633ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1633ABtn);
  auto* d1634ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址XIII"), this);
  d1634ABtn->setToolTip(QStringLiteral("D1634 ★A"));
  connect(d1634ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1634ABtn);
  auto* d1635ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址XIII"), this);
  d1635ABtn->setToolTip(QStringLiteral("D1635 ★A"));
  connect(d1635ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1635ABtn);
  auto* d1636ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址XIII"), this);
  d1636ABtn->setToolTip(QStringLiteral("D1636 ★A"));
  connect(d1636ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1636ABtn);
  auto* d1637ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行XIII"), this);
  d1637ABtn->setToolTip(QStringLiteral("D1637 ★A"));
  connect(d1637ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1637ABtn);
  auto* d1638ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行XIII"), this);
  d1638ABtn->setToolTip(QStringLiteral("D1638 ★A"));
  connect(d1638ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1638ABtn);
  auto* d1639ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行XIII"), this);
  d1639ABtn->setToolTip(QStringLiteral("D1639 ★A"));
  connect(d1639ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1639ABtn);
  auto* d1640ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行XIII"), this);
  d1640ABtn->setToolTip(QStringLiteral("D1640 ★A"));
  connect(d1640ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1640ABtn);
  auto* d1641ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行XIII"), this);
  d1641ABtn->setToolTip(QStringLiteral("D1641 ★A"));
  connect(d1641ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1641ABtn);
  auto* d1642ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行XIII"), this);
  d1642ABtn->setToolTip(QStringLiteral("D1642 ★A"));
  connect(d1642ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1642ABtn);
  auto* d1643ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行XIII"), this);
  d1643ABtn->setToolTip(QStringLiteral("D1643 ★A"));
  connect(d1643ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1643ABtn);
  auto* d1644ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行XIII"), this);
  d1644ABtn->setToolTip(QStringLiteral("D1644 ★A"));
  connect(d1644ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1644ABtn);
  auto* d1645ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行XIII"), this);
  d1645ABtn->setToolTip(QStringLiteral("D1645 ★A"));
  connect(d1645ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1645ABtn);
  auto* d1646ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行XIII"), this);
  d1646ABtn->setToolTip(QStringLiteral("D1646 ★A"));
  connect(d1646ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1646ABtn);
  auto* d1647ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行XIII"), this);
  d1647ABtn->setToolTip(QStringLiteral("D1647 ★A"));
  connect(d1647ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1647ABtn);
  auto* d1648ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行XIII"), this);
  d1648ABtn->setToolTip(QStringLiteral("D1648 ★A"));
  connect(d1648ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1648ABtn);
  auto* d1649ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行XIII"), this);
  d1649ABtn->setToolTip(QStringLiteral("D1649 ★A"));
  connect(d1649ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1649ABtn);
  auto* d1650ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行XIII"), this);
  d1650ABtn->setToolTip(QStringLiteral("D1650 ★A"));
  connect(d1650ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1650ABtn);
  auto* d1651ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行XIII"), this);
  d1651ABtn->setToolTip(QStringLiteral("D1651 ★A"));
  connect(d1651ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1651ABtn);
  auto* d1652ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行XIII"), this);
  d1652ABtn->setToolTip(QStringLiteral("D1652 ★A"));
  connect(d1652ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1652ABtn);
  auto* d1653ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行XIII"), this);
  d1653ABtn->setToolTip(QStringLiteral("D1653 ★A"));
  connect(d1653ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1653ABtn);
  auto* d1654ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行XIII"), this);
  d1654ABtn->setToolTip(QStringLiteral("D1654 ★A"));
  connect(d1654ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1654ABtn);
  auto* d1655ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行XIII"), this);
  d1655ABtn->setToolTip(QStringLiteral("D1655 ★A"));
  connect(d1655ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1655ABtn);
  auto* d1656ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行XIII"), this);
  d1656ABtn->setToolTip(QStringLiteral("D1656 ★A"));
  connect(d1656ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1656ABtn);
  auto* d1657ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行XIII"), this);
  d1657ABtn->setToolTip(QStringLiteral("D1657 ★A"));
  connect(d1657ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1657ABtn);
  auto* d1658ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行XIII"), this);
  d1658ABtn->setToolTip(QStringLiteral("D1658 ★A"));
  connect(d1658ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1658ABtn);
  auto* d1659ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行XIII"), this);
  d1659ABtn->setToolTip(QStringLiteral("D1659 ★A"));
  connect(d1659ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1659ABtn);
  auto* d1660ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行XIII"), this);
  d1660ABtn->setToolTip(QStringLiteral("D1660 ★A"));
  connect(d1660ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1660ABtn);
  auto* d1661ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行XIII"), this);
  d1661ABtn->setToolTip(QStringLiteral("D1661 ★A"));
  connect(d1661ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1661ABtn);

  // D1662–D2161 ★A
  auto* d1662ABtn = new QPushButton(QStringLiteral("Soft 按址复制行XIV"), this);
  d1662ABtn->setToolTip(QStringLiteral("D1662 ★A"));
  connect(d1662ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1662ABtn);
  auto* d1663ABtn = new QPushButton(QStringLiteral("HW 按址复制行XIV"), this);
  d1663ABtn->setToolTip(QStringLiteral("D1663 ★A"));
  connect(d1663ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1663ABtn);
  auto* d1664ABtn = new QPushButton(QStringLiteral("Mem 按址复制行XIV"), this);
  d1664ABtn->setToolTip(QStringLiteral("D1664 ★A"));
  connect(d1664ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1664ABtn);
  auto* d1665ABtn = new QPushButton(QStringLiteral("Soft 按址导出行XIV"), this);
  d1665ABtn->setToolTip(QStringLiteral("D1665 ★A"));
  connect(d1665ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1665ABtn);
  auto* d1666ABtn = new QPushButton(QStringLiteral("HW 按址导出行XIV"), this);
  d1666ABtn->setToolTip(QStringLiteral("D1666 ★A"));
  connect(d1666ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1666ABtn);
  auto* d1667ABtn = new QPushButton(QStringLiteral("Mem 按址导出行XIV"), this);
  d1667ABtn->setToolTip(QStringLiteral("D1667 ★A"));
  connect(d1667ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1667ABtn);
  auto* d1668ABtn = new QPushButton(QStringLiteral("Soft 按址统计行XIV"), this);
  d1668ABtn->setToolTip(QStringLiteral("D1668 ★A"));
  connect(d1668ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1668ABtn);
  auto* d1669ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行XIV"), this);
  d1669ABtn->setToolTip(QStringLiteral("D1669 ★A"));
  connect(d1669ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1669ABtn);
  auto* d1670ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行XIV"), this);
  d1670ABtn->setToolTip(QStringLiteral("D1670 ★A"));
  connect(d1670ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1670ABtn);
  auto* d1671ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行XIV"), this);
  d1671ABtn->setToolTip(QStringLiteral("D1671 ★A"));
  connect(d1671ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1671ABtn);
  auto* d1672ABtn = new QPushButton(QStringLiteral("Soft 按址复制址XIV"), this);
  d1672ABtn->setToolTip(QStringLiteral("D1672 ★A"));
  connect(d1672ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1672ABtn);
  auto* d1673ABtn = new QPushButton(QStringLiteral("HW 按址复制址XIV"), this);
  d1673ABtn->setToolTip(QStringLiteral("D1673 ★A"));
  connect(d1673ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1673ABtn);
  auto* d1674ABtn = new QPushButton(QStringLiteral("Mem 按址复制址XIV"), this);
  d1674ABtn->setToolTip(QStringLiteral("D1674 ★A"));
  connect(d1674ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1674ABtn);
  auto* d1675ABtn = new QPushButton(QStringLiteral("Soft 按址导出址XIV"), this);
  d1675ABtn->setToolTip(QStringLiteral("D1675 ★A"));
  connect(d1675ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1675ABtn);
  auto* d1676ABtn = new QPushButton(QStringLiteral("HW 按址导出址XIV"), this);
  d1676ABtn->setToolTip(QStringLiteral("D1676 ★A"));
  connect(d1676ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1676ABtn);
  auto* d1677ABtn = new QPushButton(QStringLiteral("Mem 按址导出址XIV"), this);
  d1677ABtn->setToolTip(QStringLiteral("D1677 ★A"));
  connect(d1677ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1677ABtn);
  auto* d1678ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行XIV"), this);
  d1678ABtn->setToolTip(QStringLiteral("D1678 ★A"));
  connect(d1678ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1678ABtn);
  auto* d1679ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行XIV"), this);
  d1679ABtn->setToolTip(QStringLiteral("D1679 ★A"));
  connect(d1679ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1679ABtn);
  auto* d1680ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行XIV"), this);
  d1680ABtn->setToolTip(QStringLiteral("D1680 ★A"));
  connect(d1680ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1680ABtn);
  auto* d1681ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行XIV"), this);
  d1681ABtn->setToolTip(QStringLiteral("D1681 ★A"));
  connect(d1681ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1681ABtn);
  auto* d1682ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行XIV"), this);
  d1682ABtn->setToolTip(QStringLiteral("D1682 ★A"));
  connect(d1682ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1682ABtn);
  auto* d1683ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行XIV"), this);
  d1683ABtn->setToolTip(QStringLiteral("D1683 ★A"));
  connect(d1683ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1683ABtn);
  auto* d1684ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址XIV"), this);
  d1684ABtn->setToolTip(QStringLiteral("D1684 ★A"));
  connect(d1684ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1684ABtn);
  auto* d1685ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址XIV"), this);
  d1685ABtn->setToolTip(QStringLiteral("D1685 ★A"));
  connect(d1685ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1685ABtn);
  auto* d1686ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址XIV"), this);
  d1686ABtn->setToolTip(QStringLiteral("D1686 ★A"));
  connect(d1686ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1686ABtn);
  auto* d1687ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行XIV"), this);
  d1687ABtn->setToolTip(QStringLiteral("D1687 ★A"));
  connect(d1687ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1687ABtn);
  auto* d1688ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行XIV"), this);
  d1688ABtn->setToolTip(QStringLiteral("D1688 ★A"));
  connect(d1688ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1688ABtn);
  auto* d1689ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行XIV"), this);
  d1689ABtn->setToolTip(QStringLiteral("D1689 ★A"));
  connect(d1689ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1689ABtn);
  auto* d1690ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行XIV"), this);
  d1690ABtn->setToolTip(QStringLiteral("D1690 ★A"));
  connect(d1690ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1690ABtn);
  auto* d1691ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行XIV"), this);
  d1691ABtn->setToolTip(QStringLiteral("D1691 ★A"));
  connect(d1691ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1691ABtn);
  auto* d1692ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行XIV"), this);
  d1692ABtn->setToolTip(QStringLiteral("D1692 ★A"));
  connect(d1692ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1692ABtn);
  auto* d1693ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行XIV"), this);
  d1693ABtn->setToolTip(QStringLiteral("D1693 ★A"));
  connect(d1693ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1693ABtn);
  auto* d1694ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行XIV"), this);
  d1694ABtn->setToolTip(QStringLiteral("D1694 ★A"));
  connect(d1694ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1694ABtn);
  auto* d1695ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行XIV"), this);
  d1695ABtn->setToolTip(QStringLiteral("D1695 ★A"));
  connect(d1695ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1695ABtn);
  auto* d1696ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行XIV"), this);
  d1696ABtn->setToolTip(QStringLiteral("D1696 ★A"));
  connect(d1696ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1696ABtn);
  auto* d1697ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行XIV"), this);
  d1697ABtn->setToolTip(QStringLiteral("D1697 ★A"));
  connect(d1697ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1697ABtn);
  auto* d1698ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行XIV"), this);
  d1698ABtn->setToolTip(QStringLiteral("D1698 ★A"));
  connect(d1698ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1698ABtn);
  auto* d1699ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行XIV"), this);
  d1699ABtn->setToolTip(QStringLiteral("D1699 ★A"));
  connect(d1699ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1699ABtn);
  auto* d1700ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行XIV"), this);
  d1700ABtn->setToolTip(QStringLiteral("D1700 ★A"));
  connect(d1700ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1700ABtn);
  auto* d1701ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行XIV"), this);
  d1701ABtn->setToolTip(QStringLiteral("D1701 ★A"));
  connect(d1701ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1701ABtn);
  auto* d1702ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行XIV"), this);
  d1702ABtn->setToolTip(QStringLiteral("D1702 ★A"));
  connect(d1702ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1702ABtn);
  auto* d1703ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行XIV"), this);
  d1703ABtn->setToolTip(QStringLiteral("D1703 ★A"));
  connect(d1703ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1703ABtn);
  auto* d1704ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行XIV"), this);
  d1704ABtn->setToolTip(QStringLiteral("D1704 ★A"));
  connect(d1704ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1704ABtn);
  auto* d1705ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行XIV"), this);
  d1705ABtn->setToolTip(QStringLiteral("D1705 ★A"));
  connect(d1705ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1705ABtn);
  auto* d1706ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行XIV"), this);
  d1706ABtn->setToolTip(QStringLiteral("D1706 ★A"));
  connect(d1706ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1706ABtn);
  auto* d1707ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行XIV"), this);
  d1707ABtn->setToolTip(QStringLiteral("D1707 ★A"));
  connect(d1707ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1707ABtn);
  auto* d1708ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行XIV"), this);
  d1708ABtn->setToolTip(QStringLiteral("D1708 ★A"));
  connect(d1708ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1708ABtn);
  auto* d1709ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行XIV"), this);
  d1709ABtn->setToolTip(QStringLiteral("D1709 ★A"));
  connect(d1709ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1709ABtn);
  auto* d1710ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行XIV"), this);
  d1710ABtn->setToolTip(QStringLiteral("D1710 ★A"));
  connect(d1710ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1710ABtn);
  auto* d1711ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行XIV"), this);
  d1711ABtn->setToolTip(QStringLiteral("D1711 ★A"));
  connect(d1711ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1711ABtn);
  auto* d1712ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址XIV"), this);
  d1712ABtn->setToolTip(QStringLiteral("D1712 ★A"));
  connect(d1712ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1712ABtn);
  auto* d1713ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址XIV"), this);
  d1713ABtn->setToolTip(QStringLiteral("D1713 ★A"));
  connect(d1713ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1713ABtn);
  auto* d1714ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址XIV"), this);
  d1714ABtn->setToolTip(QStringLiteral("D1714 ★A"));
  connect(d1714ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1714ABtn);
  auto* d1715ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址XIV"), this);
  d1715ABtn->setToolTip(QStringLiteral("D1715 ★A"));
  connect(d1715ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1715ABtn);
  auto* d1716ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址XIV"), this);
  d1716ABtn->setToolTip(QStringLiteral("D1716 ★A"));
  connect(d1716ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1716ABtn);
  auto* d1717ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址XIV"), this);
  d1717ABtn->setToolTip(QStringLiteral("D1717 ★A"));
  connect(d1717ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1717ABtn);
  auto* d1718ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址XIV"), this);
  d1718ABtn->setToolTip(QStringLiteral("D1718 ★A"));
  connect(d1718ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1718ABtn);
  auto* d1719ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址XIV"), this);
  d1719ABtn->setToolTip(QStringLiteral("D1719 ★A"));
  connect(d1719ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1719ABtn);
  auto* d1720ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址XIV"), this);
  d1720ABtn->setToolTip(QStringLiteral("D1720 ★A"));
  connect(d1720ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1720ABtn);
  auto* d1721ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址XIV"), this);
  d1721ABtn->setToolTip(QStringLiteral("D1721 ★A"));
  connect(d1721ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1721ABtn);
  auto* d1722ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址XIV"), this);
  d1722ABtn->setToolTip(QStringLiteral("D1722 ★A"));
  connect(d1722ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1722ABtn);
  auto* d1723ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址XIV"), this);
  d1723ABtn->setToolTip(QStringLiteral("D1723 ★A"));
  connect(d1723ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1723ABtn);
  auto* d1724ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址XIV"), this);
  d1724ABtn->setToolTip(QStringLiteral("D1724 ★A"));
  connect(d1724ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1724ABtn);
  auto* d1725ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址XIV"), this);
  d1725ABtn->setToolTip(QStringLiteral("D1725 ★A"));
  connect(d1725ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1725ABtn);
  auto* d1726ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址XIV"), this);
  d1726ABtn->setToolTip(QStringLiteral("D1726 ★A"));
  connect(d1726ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1726ABtn);
  auto* d1727ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行XIV"), this);
  d1727ABtn->setToolTip(QStringLiteral("D1727 ★A"));
  connect(d1727ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1727ABtn);
  auto* d1728ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行XIV"), this);
  d1728ABtn->setToolTip(QStringLiteral("D1728 ★A"));
  connect(d1728ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1728ABtn);
  auto* d1729ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行XIV"), this);
  d1729ABtn->setToolTip(QStringLiteral("D1729 ★A"));
  connect(d1729ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1729ABtn);
  auto* d1730ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行XIV"), this);
  d1730ABtn->setToolTip(QStringLiteral("D1730 ★A"));
  connect(d1730ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1730ABtn);
  auto* d1731ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行XIV"), this);
  d1731ABtn->setToolTip(QStringLiteral("D1731 ★A"));
  connect(d1731ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1731ABtn);
  auto* d1732ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行XIV"), this);
  d1732ABtn->setToolTip(QStringLiteral("D1732 ★A"));
  connect(d1732ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1732ABtn);
  auto* d1733ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址XIV"), this);
  d1733ABtn->setToolTip(QStringLiteral("D1733 ★A"));
  connect(d1733ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1733ABtn);
  auto* d1734ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址XIV"), this);
  d1734ABtn->setToolTip(QStringLiteral("D1734 ★A"));
  connect(d1734ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1734ABtn);
  auto* d1735ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址XIV"), this);
  d1735ABtn->setToolTip(QStringLiteral("D1735 ★A"));
  connect(d1735ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1735ABtn);
  auto* d1736ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址XIV"), this);
  d1736ABtn->setToolTip(QStringLiteral("D1736 ★A"));
  connect(d1736ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1736ABtn);
  auto* d1737ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址XIV"), this);
  d1737ABtn->setToolTip(QStringLiteral("D1737 ★A"));
  connect(d1737ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1737ABtn);
  auto* d1738ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址XIV"), this);
  d1738ABtn->setToolTip(QStringLiteral("D1738 ★A"));
  connect(d1738ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1738ABtn);
  auto* d1739ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对XIV"), this);
  d1739ABtn->setToolTip(QStringLiteral("D1739 ★A"));
  connect(d1739ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1739ABtn);
  auto* d1740ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对XIV"), this);
  d1740ABtn->setToolTip(QStringLiteral("D1740 ★A"));
  connect(d1740ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1740ABtn);
  auto* d1741ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对XIV"), this);
  d1741ABtn->setToolTip(QStringLiteral("D1741 ★A"));
  connect(d1741ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1741ABtn);
  auto* d1742ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对XIV"), this);
  d1742ABtn->setToolTip(QStringLiteral("D1742 ★A"));
  connect(d1742ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1742ABtn);
  auto* d1743ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对XIV"), this);
  d1743ABtn->setToolTip(QStringLiteral("D1743 ★A"));
  connect(d1743ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1743ABtn);
  auto* d1744ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对XIV"), this);
  d1744ABtn->setToolTip(QStringLiteral("D1744 ★A"));
  connect(d1744ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1744ABtn);
  auto* d1745ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对XIV"), this);
  d1745ABtn->setToolTip(QStringLiteral("D1745 ★A"));
  connect(d1745ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1745ABtn);
  auto* d1746ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对XIV"), this);
  d1746ABtn->setToolTip(QStringLiteral("D1746 ★A"));
  connect(d1746ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1746ABtn);
  auto* d1747ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对XIV"), this);
  d1747ABtn->setToolTip(QStringLiteral("D1747 ★A"));
  connect(d1747ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1747ABtn);
  auto* d1748ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对XIV"), this);
  d1748ABtn->setToolTip(QStringLiteral("D1748 ★A"));
  connect(d1748ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1748ABtn);
  auto* d1749ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对XIV"), this);
  d1749ABtn->setToolTip(QStringLiteral("D1749 ★A"));
  connect(d1749ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1749ABtn);
  auto* d1750ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对XIV"), this);
  d1750ABtn->setToolTip(QStringLiteral("D1750 ★A"));
  connect(d1750ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1750ABtn);
  auto* d1751ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对XIV"), this);
  d1751ABtn->setToolTip(QStringLiteral("D1751 ★A"));
  connect(d1751ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1751ABtn);
  auto* d1752ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对XIV"), this);
  d1752ABtn->setToolTip(QStringLiteral("D1752 ★A"));
  connect(d1752ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1752ABtn);
  auto* d1753ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对XIV"), this);
  d1753ABtn->setToolTip(QStringLiteral("D1753 ★A"));
  connect(d1753ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1753ABtn);
  auto* d1754ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对XIV"), this);
  d1754ABtn->setToolTip(QStringLiteral("D1754 ★A"));
  connect(d1754ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1754ABtn);
  auto* d1755ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对XIV"), this);
  d1755ABtn->setToolTip(QStringLiteral("D1755 ★A"));
  connect(d1755ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1755ABtn);
  auto* d1756ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对XIV"), this);
  d1756ABtn->setToolTip(QStringLiteral("D1756 ★A"));
  connect(d1756ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1756ABtn);
  auto* d1757ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址XIV"), this);
  d1757ABtn->setToolTip(QStringLiteral("D1757 ★A"));
  connect(d1757ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1757ABtn);
  auto* d1758ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址XIV"), this);
  d1758ABtn->setToolTip(QStringLiteral("D1758 ★A"));
  connect(d1758ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1758ABtn);
  auto* d1759ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址XIV"), this);
  d1759ABtn->setToolTip(QStringLiteral("D1759 ★A"));
  connect(d1759ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1759ABtn);
  auto* d1760ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址XIV"), this);
  d1760ABtn->setToolTip(QStringLiteral("D1760 ★A"));
  connect(d1760ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1760ABtn);
  auto* d1761ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址XIV"), this);
  d1761ABtn->setToolTip(QStringLiteral("D1761 ★A"));
  connect(d1761ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1761ABtn);
  auto* d1762ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址XIV"), this);
  d1762ABtn->setToolTip(QStringLiteral("D1762 ★A"));
  connect(d1762ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1762ABtn);
  auto* d1763ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址XIV"), this);
  d1763ABtn->setToolTip(QStringLiteral("D1763 ★A"));
  connect(d1763ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1763ABtn);
  auto* d1764ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址XIV"), this);
  d1764ABtn->setToolTip(QStringLiteral("D1764 ★A"));
  connect(d1764ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1764ABtn);
  auto* d1765ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址XIV"), this);
  d1765ABtn->setToolTip(QStringLiteral("D1765 ★A"));
  connect(d1765ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1765ABtn);
  auto* d1766ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对XIV"), this);
  d1766ABtn->setToolTip(QStringLiteral("D1766 ★A"));
  connect(d1766ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1766ABtn);
  auto* d1767ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对XIV"), this);
  d1767ABtn->setToolTip(QStringLiteral("D1767 ★A"));
  connect(d1767ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1767ABtn);
  auto* d1768ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对XIV"), this);
  d1768ABtn->setToolTip(QStringLiteral("D1768 ★A"));
  connect(d1768ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1768ABtn);
  auto* d1769ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对XIV"), this);
  d1769ABtn->setToolTip(QStringLiteral("D1769 ★A"));
  connect(d1769ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1769ABtn);
  auto* d1770ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对XIV"), this);
  d1770ABtn->setToolTip(QStringLiteral("D1770 ★A"));
  connect(d1770ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1770ABtn);
  auto* d1771ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对XIV"), this);
  d1771ABtn->setToolTip(QStringLiteral("D1771 ★A"));
  connect(d1771ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1771ABtn);
  auto* d1772ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对XIV"), this);
  d1772ABtn->setToolTip(QStringLiteral("D1772 ★A"));
  connect(d1772ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1772ABtn);
  auto* d1773ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对XIV"), this);
  d1773ABtn->setToolTip(QStringLiteral("D1773 ★A"));
  connect(d1773ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1773ABtn);
  auto* d1774ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对XIV"), this);
  d1774ABtn->setToolTip(QStringLiteral("D1774 ★A"));
  connect(d1774ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1774ABtn);
  auto* d1775ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对XIV"), this);
  d1775ABtn->setToolTip(QStringLiteral("D1775 ★A"));
  connect(d1775ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1775ABtn);
  auto* d1776ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对XIV"), this);
  d1776ABtn->setToolTip(QStringLiteral("D1776 ★A"));
  connect(d1776ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1776ABtn);
  auto* d1777ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对XIV"), this);
  d1777ABtn->setToolTip(QStringLiteral("D1777 ★A"));
  connect(d1777ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1777ABtn);
  auto* d1778ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址XIV"), this);
  d1778ABtn->setToolTip(QStringLiteral("D1778 ★A"));
  connect(d1778ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1778ABtn);
  auto* d1779ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址XIV"), this);
  d1779ABtn->setToolTip(QStringLiteral("D1779 ★A"));
  connect(d1779ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1779ABtn);
  auto* d1780ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址XIV"), this);
  d1780ABtn->setToolTip(QStringLiteral("D1780 ★A"));
  connect(d1780ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1780ABtn);
  auto* d1781ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对XIV"), this);
  d1781ABtn->setToolTip(QStringLiteral("D1781 ★A"));
  connect(d1781ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1781ABtn);
  auto* d1782ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对XIV"), this);
  d1782ABtn->setToolTip(QStringLiteral("D1782 ★A"));
  connect(d1782ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1782ABtn);
  auto* d1783ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对XIV"), this);
  d1783ABtn->setToolTip(QStringLiteral("D1783 ★A"));
  connect(d1783ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1783ABtn);
  auto* d1784ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对XIV"), this);
  d1784ABtn->setToolTip(QStringLiteral("D1784 ★A"));
  connect(d1784ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1784ABtn);
  auto* d1785ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对XIV"), this);
  d1785ABtn->setToolTip(QStringLiteral("D1785 ★A"));
  connect(d1785ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1785ABtn);
  auto* d1786ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对XIV"), this);
  d1786ABtn->setToolTip(QStringLiteral("D1786 ★A"));
  connect(d1786ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1786ABtn);
  auto* d1787ABtn = new QPushButton(QStringLiteral("Soft 按址复制行XIV"), this);
  d1787ABtn->setToolTip(QStringLiteral("D1787 ★A"));
  connect(d1787ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1787ABtn);
  auto* d1788ABtn = new QPushButton(QStringLiteral("HW 按址复制行XIV"), this);
  d1788ABtn->setToolTip(QStringLiteral("D1788 ★A"));
  connect(d1788ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1788ABtn);
  auto* d1789ABtn = new QPushButton(QStringLiteral("Mem 按址复制行XIV"), this);
  d1789ABtn->setToolTip(QStringLiteral("D1789 ★A"));
  connect(d1789ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1789ABtn);
  auto* d1790ABtn = new QPushButton(QStringLiteral("Soft 按址导出行XIV"), this);
  d1790ABtn->setToolTip(QStringLiteral("D1790 ★A"));
  connect(d1790ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1790ABtn);
  auto* d1791ABtn = new QPushButton(QStringLiteral("HW 按址导出行XIV"), this);
  d1791ABtn->setToolTip(QStringLiteral("D1791 ★A"));
  connect(d1791ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1791ABtn);
  auto* d1792ABtn = new QPushButton(QStringLiteral("Mem 按址导出行XIV"), this);
  d1792ABtn->setToolTip(QStringLiteral("D1792 ★A"));
  connect(d1792ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1792ABtn);
  auto* d1793ABtn = new QPushButton(QStringLiteral("Soft 按址统计行XIV"), this);
  d1793ABtn->setToolTip(QStringLiteral("D1793 ★A"));
  connect(d1793ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1793ABtn);
  auto* d1794ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行XIV"), this);
  d1794ABtn->setToolTip(QStringLiteral("D1794 ★A"));
  connect(d1794ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1794ABtn);
  auto* d1795ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行XIV"), this);
  d1795ABtn->setToolTip(QStringLiteral("D1795 ★A"));
  connect(d1795ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1795ABtn);
  auto* d1796ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行XIV"), this);
  d1796ABtn->setToolTip(QStringLiteral("D1796 ★A"));
  connect(d1796ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1796ABtn);
  auto* d1797ABtn = new QPushButton(QStringLiteral("Soft 按址复制址XIV"), this);
  d1797ABtn->setToolTip(QStringLiteral("D1797 ★A"));
  connect(d1797ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1797ABtn);
  auto* d1798ABtn = new QPushButton(QStringLiteral("HW 按址复制址XIV"), this);
  d1798ABtn->setToolTip(QStringLiteral("D1798 ★A"));
  connect(d1798ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1798ABtn);
  auto* d1799ABtn = new QPushButton(QStringLiteral("Mem 按址复制址XIV"), this);
  d1799ABtn->setToolTip(QStringLiteral("D1799 ★A"));
  connect(d1799ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1799ABtn);
  auto* d1800ABtn = new QPushButton(QStringLiteral("Soft 按址导出址XIV"), this);
  d1800ABtn->setToolTip(QStringLiteral("D1800 ★A"));
  connect(d1800ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1800ABtn);
  auto* d1801ABtn = new QPushButton(QStringLiteral("HW 按址导出址XIV"), this);
  d1801ABtn->setToolTip(QStringLiteral("D1801 ★A"));
  connect(d1801ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1801ABtn);
  auto* d1802ABtn = new QPushButton(QStringLiteral("Mem 按址导出址XIV"), this);
  d1802ABtn->setToolTip(QStringLiteral("D1802 ★A"));
  connect(d1802ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1802ABtn);
  auto* d1803ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行XIV"), this);
  d1803ABtn->setToolTip(QStringLiteral("D1803 ★A"));
  connect(d1803ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1803ABtn);
  auto* d1804ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行XIV"), this);
  d1804ABtn->setToolTip(QStringLiteral("D1804 ★A"));
  connect(d1804ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1804ABtn);
  auto* d1805ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行XIV"), this);
  d1805ABtn->setToolTip(QStringLiteral("D1805 ★A"));
  connect(d1805ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1805ABtn);
  auto* d1806ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行XIV"), this);
  d1806ABtn->setToolTip(QStringLiteral("D1806 ★A"));
  connect(d1806ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1806ABtn);
  auto* d1807ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行XIV"), this);
  d1807ABtn->setToolTip(QStringLiteral("D1807 ★A"));
  connect(d1807ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1807ABtn);
  auto* d1808ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行XIV"), this);
  d1808ABtn->setToolTip(QStringLiteral("D1808 ★A"));
  connect(d1808ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1808ABtn);
  auto* d1809ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址XIV"), this);
  d1809ABtn->setToolTip(QStringLiteral("D1809 ★A"));
  connect(d1809ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1809ABtn);
  auto* d1810ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址XIV"), this);
  d1810ABtn->setToolTip(QStringLiteral("D1810 ★A"));
  connect(d1810ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1810ABtn);
  auto* d1811ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址XIV"), this);
  d1811ABtn->setToolTip(QStringLiteral("D1811 ★A"));
  connect(d1811ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1811ABtn);
  auto* d1812ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行XIV"), this);
  d1812ABtn->setToolTip(QStringLiteral("D1812 ★A"));
  connect(d1812ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1812ABtn);
  auto* d1813ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行XIV"), this);
  d1813ABtn->setToolTip(QStringLiteral("D1813 ★A"));
  connect(d1813ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1813ABtn);
  auto* d1814ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行XIV"), this);
  d1814ABtn->setToolTip(QStringLiteral("D1814 ★A"));
  connect(d1814ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1814ABtn);
  auto* d1815ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行XIV"), this);
  d1815ABtn->setToolTip(QStringLiteral("D1815 ★A"));
  connect(d1815ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1815ABtn);
  auto* d1816ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行XIV"), this);
  d1816ABtn->setToolTip(QStringLiteral("D1816 ★A"));
  connect(d1816ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1816ABtn);
  auto* d1817ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行XIV"), this);
  d1817ABtn->setToolTip(QStringLiteral("D1817 ★A"));
  connect(d1817ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1817ABtn);
  auto* d1818ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行XIV"), this);
  d1818ABtn->setToolTip(QStringLiteral("D1818 ★A"));
  connect(d1818ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1818ABtn);
  auto* d1819ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行XIV"), this);
  d1819ABtn->setToolTip(QStringLiteral("D1819 ★A"));
  connect(d1819ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1819ABtn);
  auto* d1820ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行XIV"), this);
  d1820ABtn->setToolTip(QStringLiteral("D1820 ★A"));
  connect(d1820ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1820ABtn);
  auto* d1821ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行XIV"), this);
  d1821ABtn->setToolTip(QStringLiteral("D1821 ★A"));
  connect(d1821ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1821ABtn);
  auto* d1822ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行XIV"), this);
  d1822ABtn->setToolTip(QStringLiteral("D1822 ★A"));
  connect(d1822ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1822ABtn);
  auto* d1823ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行XIV"), this);
  d1823ABtn->setToolTip(QStringLiteral("D1823 ★A"));
  connect(d1823ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1823ABtn);
  auto* d1824ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行XIV"), this);
  d1824ABtn->setToolTip(QStringLiteral("D1824 ★A"));
  connect(d1824ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1824ABtn);
  auto* d1825ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行XIV"), this);
  d1825ABtn->setToolTip(QStringLiteral("D1825 ★A"));
  connect(d1825ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1825ABtn);
  auto* d1826ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行XIV"), this);
  d1826ABtn->setToolTip(QStringLiteral("D1826 ★A"));
  connect(d1826ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1826ABtn);
  auto* d1827ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行XIV"), this);
  d1827ABtn->setToolTip(QStringLiteral("D1827 ★A"));
  connect(d1827ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1827ABtn);
  auto* d1828ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行XIV"), this);
  d1828ABtn->setToolTip(QStringLiteral("D1828 ★A"));
  connect(d1828ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1828ABtn);
  auto* d1829ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行XIV"), this);
  d1829ABtn->setToolTip(QStringLiteral("D1829 ★A"));
  connect(d1829ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1829ABtn);
  auto* d1830ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行XIV"), this);
  d1830ABtn->setToolTip(QStringLiteral("D1830 ★A"));
  connect(d1830ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1830ABtn);
  auto* d1831ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行XIV"), this);
  d1831ABtn->setToolTip(QStringLiteral("D1831 ★A"));
  connect(d1831ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1831ABtn);
  auto* d1832ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行XIV"), this);
  d1832ABtn->setToolTip(QStringLiteral("D1832 ★A"));
  connect(d1832ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1832ABtn);
  auto* d1833ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行XIV"), this);
  d1833ABtn->setToolTip(QStringLiteral("D1833 ★A"));
  connect(d1833ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1833ABtn);
  auto* d1834ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行XIV"), this);
  d1834ABtn->setToolTip(QStringLiteral("D1834 ★A"));
  connect(d1834ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1834ABtn);
  auto* d1835ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行XIV"), this);
  d1835ABtn->setToolTip(QStringLiteral("D1835 ★A"));
  connect(d1835ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1835ABtn);
  auto* d1836ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行XIV"), this);
  d1836ABtn->setToolTip(QStringLiteral("D1836 ★A"));
  connect(d1836ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1836ABtn);
  auto* d1837ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址XIV"), this);
  d1837ABtn->setToolTip(QStringLiteral("D1837 ★A"));
  connect(d1837ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1837ABtn);
  auto* d1838ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址XIV"), this);
  d1838ABtn->setToolTip(QStringLiteral("D1838 ★A"));
  connect(d1838ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1838ABtn);
  auto* d1839ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址XIV"), this);
  d1839ABtn->setToolTip(QStringLiteral("D1839 ★A"));
  connect(d1839ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1839ABtn);
  auto* d1840ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址XIV"), this);
  d1840ABtn->setToolTip(QStringLiteral("D1840 ★A"));
  connect(d1840ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1840ABtn);
  auto* d1841ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址XIV"), this);
  d1841ABtn->setToolTip(QStringLiteral("D1841 ★A"));
  connect(d1841ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1841ABtn);
  auto* d1842ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址XIV"), this);
  d1842ABtn->setToolTip(QStringLiteral("D1842 ★A"));
  connect(d1842ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1842ABtn);
  auto* d1843ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址XIV"), this);
  d1843ABtn->setToolTip(QStringLiteral("D1843 ★A"));
  connect(d1843ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1843ABtn);
  auto* d1844ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址XIV"), this);
  d1844ABtn->setToolTip(QStringLiteral("D1844 ★A"));
  connect(d1844ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1844ABtn);
  auto* d1845ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址XIV"), this);
  d1845ABtn->setToolTip(QStringLiteral("D1845 ★A"));
  connect(d1845ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1845ABtn);
  auto* d1846ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址XIV"), this);
  d1846ABtn->setToolTip(QStringLiteral("D1846 ★A"));
  connect(d1846ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1846ABtn);
  auto* d1847ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址XIV"), this);
  d1847ABtn->setToolTip(QStringLiteral("D1847 ★A"));
  connect(d1847ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1847ABtn);
  auto* d1848ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址XIV"), this);
  d1848ABtn->setToolTip(QStringLiteral("D1848 ★A"));
  connect(d1848ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1848ABtn);
  auto* d1849ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址XIV"), this);
  d1849ABtn->setToolTip(QStringLiteral("D1849 ★A"));
  connect(d1849ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1849ABtn);
  auto* d1850ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址XIV"), this);
  d1850ABtn->setToolTip(QStringLiteral("D1850 ★A"));
  connect(d1850ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1850ABtn);
  auto* d1851ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址XIV"), this);
  d1851ABtn->setToolTip(QStringLiteral("D1851 ★A"));
  connect(d1851ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1851ABtn);
  auto* d1852ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行XIV"), this);
  d1852ABtn->setToolTip(QStringLiteral("D1852 ★A"));
  connect(d1852ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1852ABtn);
  auto* d1853ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行XIV"), this);
  d1853ABtn->setToolTip(QStringLiteral("D1853 ★A"));
  connect(d1853ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1853ABtn);
  auto* d1854ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行XIV"), this);
  d1854ABtn->setToolTip(QStringLiteral("D1854 ★A"));
  connect(d1854ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1854ABtn);
  auto* d1855ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行XIV"), this);
  d1855ABtn->setToolTip(QStringLiteral("D1855 ★A"));
  connect(d1855ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1855ABtn);
  auto* d1856ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行XIV"), this);
  d1856ABtn->setToolTip(QStringLiteral("D1856 ★A"));
  connect(d1856ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1856ABtn);
  auto* d1857ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行XIV"), this);
  d1857ABtn->setToolTip(QStringLiteral("D1857 ★A"));
  connect(d1857ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1857ABtn);
  auto* d1858ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址XIV"), this);
  d1858ABtn->setToolTip(QStringLiteral("D1858 ★A"));
  connect(d1858ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1858ABtn);
  auto* d1859ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址XIV"), this);
  d1859ABtn->setToolTip(QStringLiteral("D1859 ★A"));
  connect(d1859ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1859ABtn);
  auto* d1860ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址XIV"), this);
  d1860ABtn->setToolTip(QStringLiteral("D1860 ★A"));
  connect(d1860ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1860ABtn);
  auto* d1861ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址XIV"), this);
  d1861ABtn->setToolTip(QStringLiteral("D1861 ★A"));
  connect(d1861ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1861ABtn);
  auto* d1862ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址XIV"), this);
  d1862ABtn->setToolTip(QStringLiteral("D1862 ★A"));
  connect(d1862ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1862ABtn);
  auto* d1863ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址XIV"), this);
  d1863ABtn->setToolTip(QStringLiteral("D1863 ★A"));
  connect(d1863ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1863ABtn);
  auto* d1864ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对XIV"), this);
  d1864ABtn->setToolTip(QStringLiteral("D1864 ★A"));
  connect(d1864ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1864ABtn);
  auto* d1865ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对XIV"), this);
  d1865ABtn->setToolTip(QStringLiteral("D1865 ★A"));
  connect(d1865ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1865ABtn);
  auto* d1866ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对XIV"), this);
  d1866ABtn->setToolTip(QStringLiteral("D1866 ★A"));
  connect(d1866ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1866ABtn);
  auto* d1867ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对XIV"), this);
  d1867ABtn->setToolTip(QStringLiteral("D1867 ★A"));
  connect(d1867ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1867ABtn);
  auto* d1868ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对XIV"), this);
  d1868ABtn->setToolTip(QStringLiteral("D1868 ★A"));
  connect(d1868ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1868ABtn);
  auto* d1869ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对XIV"), this);
  d1869ABtn->setToolTip(QStringLiteral("D1869 ★A"));
  connect(d1869ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1869ABtn);
  auto* d1870ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对XIV"), this);
  d1870ABtn->setToolTip(QStringLiteral("D1870 ★A"));
  connect(d1870ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1870ABtn);
  auto* d1871ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对XIV"), this);
  d1871ABtn->setToolTip(QStringLiteral("D1871 ★A"));
  connect(d1871ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1871ABtn);
  auto* d1872ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对XIV"), this);
  d1872ABtn->setToolTip(QStringLiteral("D1872 ★A"));
  connect(d1872ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1872ABtn);
  auto* d1873ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对XIV"), this);
  d1873ABtn->setToolTip(QStringLiteral("D1873 ★A"));
  connect(d1873ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1873ABtn);
  auto* d1874ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对XIV"), this);
  d1874ABtn->setToolTip(QStringLiteral("D1874 ★A"));
  connect(d1874ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1874ABtn);
  auto* d1875ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对XIV"), this);
  d1875ABtn->setToolTip(QStringLiteral("D1875 ★A"));
  connect(d1875ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1875ABtn);
  auto* d1876ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对XIV"), this);
  d1876ABtn->setToolTip(QStringLiteral("D1876 ★A"));
  connect(d1876ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1876ABtn);
  auto* d1877ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对XIV"), this);
  d1877ABtn->setToolTip(QStringLiteral("D1877 ★A"));
  connect(d1877ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1877ABtn);
  auto* d1878ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对XIV"), this);
  d1878ABtn->setToolTip(QStringLiteral("D1878 ★A"));
  connect(d1878ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1878ABtn);
  auto* d1879ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对XIV"), this);
  d1879ABtn->setToolTip(QStringLiteral("D1879 ★A"));
  connect(d1879ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1879ABtn);
  auto* d1880ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对XIV"), this);
  d1880ABtn->setToolTip(QStringLiteral("D1880 ★A"));
  connect(d1880ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1880ABtn);
  auto* d1881ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对XIV"), this);
  d1881ABtn->setToolTip(QStringLiteral("D1881 ★A"));
  connect(d1881ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1881ABtn);
  auto* d1882ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址XIV"), this);
  d1882ABtn->setToolTip(QStringLiteral("D1882 ★A"));
  connect(d1882ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1882ABtn);
  auto* d1883ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址XIV"), this);
  d1883ABtn->setToolTip(QStringLiteral("D1883 ★A"));
  connect(d1883ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1883ABtn);
  auto* d1884ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址XIV"), this);
  d1884ABtn->setToolTip(QStringLiteral("D1884 ★A"));
  connect(d1884ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1884ABtn);
  auto* d1885ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址XIV"), this);
  d1885ABtn->setToolTip(QStringLiteral("D1885 ★A"));
  connect(d1885ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1885ABtn);
  auto* d1886ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址XIV"), this);
  d1886ABtn->setToolTip(QStringLiteral("D1886 ★A"));
  connect(d1886ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1886ABtn);
  auto* d1887ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址XIV"), this);
  d1887ABtn->setToolTip(QStringLiteral("D1887 ★A"));
  connect(d1887ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1887ABtn);
  auto* d1888ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址XIV"), this);
  d1888ABtn->setToolTip(QStringLiteral("D1888 ★A"));
  connect(d1888ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1888ABtn);
  auto* d1889ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址XIV"), this);
  d1889ABtn->setToolTip(QStringLiteral("D1889 ★A"));
  connect(d1889ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1889ABtn);
  auto* d1890ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址XIV"), this);
  d1890ABtn->setToolTip(QStringLiteral("D1890 ★A"));
  connect(d1890ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1890ABtn);
  auto* d1891ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对XIV"), this);
  d1891ABtn->setToolTip(QStringLiteral("D1891 ★A"));
  connect(d1891ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1891ABtn);
  auto* d1892ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对XIV"), this);
  d1892ABtn->setToolTip(QStringLiteral("D1892 ★A"));
  connect(d1892ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1892ABtn);
  auto* d1893ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对XIV"), this);
  d1893ABtn->setToolTip(QStringLiteral("D1893 ★A"));
  connect(d1893ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1893ABtn);
  auto* d1894ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对XIV"), this);
  d1894ABtn->setToolTip(QStringLiteral("D1894 ★A"));
  connect(d1894ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1894ABtn);
  auto* d1895ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对XIV"), this);
  d1895ABtn->setToolTip(QStringLiteral("D1895 ★A"));
  connect(d1895ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1895ABtn);
  auto* d1896ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对XIV"), this);
  d1896ABtn->setToolTip(QStringLiteral("D1896 ★A"));
  connect(d1896ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1896ABtn);
  auto* d1897ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对XIV"), this);
  d1897ABtn->setToolTip(QStringLiteral("D1897 ★A"));
  connect(d1897ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1897ABtn);
  auto* d1898ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对XIV"), this);
  d1898ABtn->setToolTip(QStringLiteral("D1898 ★A"));
  connect(d1898ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1898ABtn);
  auto* d1899ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对XIV"), this);
  d1899ABtn->setToolTip(QStringLiteral("D1899 ★A"));
  connect(d1899ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1899ABtn);
  auto* d1900ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对XIV"), this);
  d1900ABtn->setToolTip(QStringLiteral("D1900 ★A"));
  connect(d1900ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1900ABtn);
  auto* d1901ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对XIV"), this);
  d1901ABtn->setToolTip(QStringLiteral("D1901 ★A"));
  connect(d1901ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1901ABtn);
  auto* d1902ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对XIV"), this);
  d1902ABtn->setToolTip(QStringLiteral("D1902 ★A"));
  connect(d1902ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1902ABtn);
  auto* d1903ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址XIV"), this);
  d1903ABtn->setToolTip(QStringLiteral("D1903 ★A"));
  connect(d1903ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1903ABtn);
  auto* d1904ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址XIV"), this);
  d1904ABtn->setToolTip(QStringLiteral("D1904 ★A"));
  connect(d1904ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1904ABtn);
  auto* d1905ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址XIV"), this);
  d1905ABtn->setToolTip(QStringLiteral("D1905 ★A"));
  connect(d1905ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1905ABtn);
  auto* d1906ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对XIV"), this);
  d1906ABtn->setToolTip(QStringLiteral("D1906 ★A"));
  connect(d1906ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1906ABtn);
  auto* d1907ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对XIV"), this);
  d1907ABtn->setToolTip(QStringLiteral("D1907 ★A"));
  connect(d1907ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1907ABtn);
  auto* d1908ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对XIV"), this);
  d1908ABtn->setToolTip(QStringLiteral("D1908 ★A"));
  connect(d1908ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1908ABtn);
  auto* d1909ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对XIV"), this);
  d1909ABtn->setToolTip(QStringLiteral("D1909 ★A"));
  connect(d1909ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1909ABtn);
  auto* d1910ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对XIV"), this);
  d1910ABtn->setToolTip(QStringLiteral("D1910 ★A"));
  connect(d1910ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1910ABtn);
  auto* d1911ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对XIV"), this);
  d1911ABtn->setToolTip(QStringLiteral("D1911 ★A"));
  connect(d1911ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1911ABtn);
  auto* d1912ABtn = new QPushButton(QStringLiteral("Soft 按址复制行XIV"), this);
  d1912ABtn->setToolTip(QStringLiteral("D1912 ★A"));
  connect(d1912ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d1912ABtn);
  auto* d1913ABtn = new QPushButton(QStringLiteral("HW 按址复制行XIV"), this);
  d1913ABtn->setToolTip(QStringLiteral("D1913 ★A"));
  connect(d1913ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d1913ABtn);
  auto* d1914ABtn = new QPushButton(QStringLiteral("Mem 按址复制行XIV"), this);
  d1914ABtn->setToolTip(QStringLiteral("D1914 ★A"));
  connect(d1914ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d1914ABtn);
  auto* d1915ABtn = new QPushButton(QStringLiteral("Soft 按址导出行XIV"), this);
  d1915ABtn->setToolTip(QStringLiteral("D1915 ★A"));
  connect(d1915ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1915ABtn);
  auto* d1916ABtn = new QPushButton(QStringLiteral("HW 按址导出行XIV"), this);
  d1916ABtn->setToolTip(QStringLiteral("D1916 ★A"));
  connect(d1916ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d1916ABtn);
  auto* d1917ABtn = new QPushButton(QStringLiteral("Mem 按址导出行XIV"), this);
  d1917ABtn->setToolTip(QStringLiteral("D1917 ★A"));
  connect(d1917ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d1917ABtn);
  auto* d1918ABtn = new QPushButton(QStringLiteral("Soft 按址统计行XIV"), this);
  d1918ABtn->setToolTip(QStringLiteral("D1918 ★A"));
  connect(d1918ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d1918ABtn);
  auto* d1919ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行XIV"), this);
  d1919ABtn->setToolTip(QStringLiteral("D1919 ★A"));
  connect(d1919ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1919ABtn);
  auto* d1920ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行XIV"), this);
  d1920ABtn->setToolTip(QStringLiteral("D1920 ★A"));
  connect(d1920ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1920ABtn);
  auto* d1921ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行XIV"), this);
  d1921ABtn->setToolTip(QStringLiteral("D1921 ★A"));
  connect(d1921ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1921ABtn);
  auto* d1922ABtn = new QPushButton(QStringLiteral("Soft 按址复制址XIV"), this);
  d1922ABtn->setToolTip(QStringLiteral("D1922 ★A"));
  connect(d1922ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1922ABtn);
  auto* d1923ABtn = new QPushButton(QStringLiteral("HW 按址复制址XIV"), this);
  d1923ABtn->setToolTip(QStringLiteral("D1923 ★A"));
  connect(d1923ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1923ABtn);
  auto* d1924ABtn = new QPushButton(QStringLiteral("Mem 按址复制址XIV"), this);
  d1924ABtn->setToolTip(QStringLiteral("D1924 ★A"));
  connect(d1924ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1924ABtn);
  auto* d1925ABtn = new QPushButton(QStringLiteral("Soft 按址导出址XIV"), this);
  d1925ABtn->setToolTip(QStringLiteral("D1925 ★A"));
  connect(d1925ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1925ABtn);
  auto* d1926ABtn = new QPushButton(QStringLiteral("HW 按址导出址XIV"), this);
  d1926ABtn->setToolTip(QStringLiteral("D1926 ★A"));
  connect(d1926ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1926ABtn);
  auto* d1927ABtn = new QPushButton(QStringLiteral("Mem 按址导出址XIV"), this);
  d1927ABtn->setToolTip(QStringLiteral("D1927 ★A"));
  connect(d1927ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1927ABtn);
  auto* d1928ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行XIV"), this);
  d1928ABtn->setToolTip(QStringLiteral("D1928 ★A"));
  connect(d1928ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1928ABtn);
  auto* d1929ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行XIV"), this);
  d1929ABtn->setToolTip(QStringLiteral("D1929 ★A"));
  connect(d1929ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1929ABtn);
  auto* d1930ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行XIV"), this);
  d1930ABtn->setToolTip(QStringLiteral("D1930 ★A"));
  connect(d1930ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1930ABtn);
  auto* d1931ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行XIV"), this);
  d1931ABtn->setToolTip(QStringLiteral("D1931 ★A"));
  connect(d1931ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d1931ABtn);
  auto* d1932ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行XIV"), this);
  d1932ABtn->setToolTip(QStringLiteral("D1932 ★A"));
  connect(d1932ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d1932ABtn);
  auto* d1933ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行XIV"), this);
  d1933ABtn->setToolTip(QStringLiteral("D1933 ★A"));
  connect(d1933ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d1933ABtn);
  auto* d1934ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址XIV"), this);
  d1934ABtn->setToolTip(QStringLiteral("D1934 ★A"));
  connect(d1934ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1934ABtn);
  auto* d1935ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址XIV"), this);
  d1935ABtn->setToolTip(QStringLiteral("D1935 ★A"));
  connect(d1935ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1935ABtn);
  auto* d1936ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址XIV"), this);
  d1936ABtn->setToolTip(QStringLiteral("D1936 ★A"));
  connect(d1936ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1936ABtn);
  auto* d1937ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行XIV"), this);
  d1937ABtn->setToolTip(QStringLiteral("D1937 ★A"));
  connect(d1937ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1937ABtn);
  auto* d1938ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行XIV"), this);
  d1938ABtn->setToolTip(QStringLiteral("D1938 ★A"));
  connect(d1938ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1938ABtn);
  auto* d1939ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行XIV"), this);
  d1939ABtn->setToolTip(QStringLiteral("D1939 ★A"));
  connect(d1939ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1939ABtn);
  auto* d1940ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行XIV"), this);
  d1940ABtn->setToolTip(QStringLiteral("D1940 ★A"));
  connect(d1940ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1940ABtn);
  auto* d1941ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行XIV"), this);
  d1941ABtn->setToolTip(QStringLiteral("D1941 ★A"));
  connect(d1941ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1941ABtn);
  auto* d1942ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行XIV"), this);
  d1942ABtn->setToolTip(QStringLiteral("D1942 ★A"));
  connect(d1942ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1942ABtn);
  auto* d1943ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行XIV"), this);
  d1943ABtn->setToolTip(QStringLiteral("D1943 ★A"));
  connect(d1943ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1943ABtn);
  auto* d1944ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行XIV"), this);
  d1944ABtn->setToolTip(QStringLiteral("D1944 ★A"));
  connect(d1944ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1944ABtn);
  auto* d1945ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行XIV"), this);
  d1945ABtn->setToolTip(QStringLiteral("D1945 ★A"));
  connect(d1945ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1945ABtn);
  auto* d1946ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行XIV"), this);
  d1946ABtn->setToolTip(QStringLiteral("D1946 ★A"));
  connect(d1946ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1946ABtn);
  auto* d1947ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行XIV"), this);
  d1947ABtn->setToolTip(QStringLiteral("D1947 ★A"));
  connect(d1947ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1947ABtn);
  auto* d1948ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行XIV"), this);
  d1948ABtn->setToolTip(QStringLiteral("D1948 ★A"));
  connect(d1948ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1948ABtn);
  auto* d1949ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行XIV"), this);
  d1949ABtn->setToolTip(QStringLiteral("D1949 ★A"));
  connect(d1949ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1949ABtn);
  auto* d1950ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行XIV"), this);
  d1950ABtn->setToolTip(QStringLiteral("D1950 ★A"));
  connect(d1950ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1950ABtn);
  auto* d1951ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行XIV"), this);
  d1951ABtn->setToolTip(QStringLiteral("D1951 ★A"));
  connect(d1951ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1951ABtn);
  auto* d1952ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行XIV"), this);
  d1952ABtn->setToolTip(QStringLiteral("D1952 ★A"));
  connect(d1952ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1952ABtn);
  auto* d1953ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行XIV"), this);
  d1953ABtn->setToolTip(QStringLiteral("D1953 ★A"));
  connect(d1953ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1953ABtn);
  auto* d1954ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行XIV"), this);
  d1954ABtn->setToolTip(QStringLiteral("D1954 ★A"));
  connect(d1954ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1954ABtn);
  auto* d1955ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行XIV"), this);
  d1955ABtn->setToolTip(QStringLiteral("D1955 ★A"));
  connect(d1955ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1955ABtn);
  auto* d1956ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行XIV"), this);
  d1956ABtn->setToolTip(QStringLiteral("D1956 ★A"));
  connect(d1956ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1956ABtn);
  auto* d1957ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行XIV"), this);
  d1957ABtn->setToolTip(QStringLiteral("D1957 ★A"));
  connect(d1957ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1957ABtn);
  auto* d1958ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行XIV"), this);
  d1958ABtn->setToolTip(QStringLiteral("D1958 ★A"));
  connect(d1958ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1958ABtn);
  auto* d1959ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行XIV"), this);
  d1959ABtn->setToolTip(QStringLiteral("D1959 ★A"));
  connect(d1959ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1959ABtn);
  auto* d1960ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行XIV"), this);
  d1960ABtn->setToolTip(QStringLiteral("D1960 ★A"));
  connect(d1960ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1960ABtn);
  auto* d1961ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行XIV"), this);
  d1961ABtn->setToolTip(QStringLiteral("D1961 ★A"));
  connect(d1961ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1961ABtn);
  auto* d1962ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址XIV"), this);
  d1962ABtn->setToolTip(QStringLiteral("D1962 ★A"));
  connect(d1962ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1962ABtn);
  auto* d1963ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址XIV"), this);
  d1963ABtn->setToolTip(QStringLiteral("D1963 ★A"));
  connect(d1963ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1963ABtn);
  auto* d1964ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址XIV"), this);
  d1964ABtn->setToolTip(QStringLiteral("D1964 ★A"));
  connect(d1964ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1964ABtn);
  auto* d1965ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址XIV"), this);
  d1965ABtn->setToolTip(QStringLiteral("D1965 ★A"));
  connect(d1965ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1965ABtn);
  auto* d1966ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址XIV"), this);
  d1966ABtn->setToolTip(QStringLiteral("D1966 ★A"));
  connect(d1966ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1966ABtn);
  auto* d1967ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址XIV"), this);
  d1967ABtn->setToolTip(QStringLiteral("D1967 ★A"));
  connect(d1967ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1967ABtn);
  auto* d1968ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址XIV"), this);
  d1968ABtn->setToolTip(QStringLiteral("D1968 ★A"));
  connect(d1968ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1968ABtn);
  auto* d1969ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址XIV"), this);
  d1969ABtn->setToolTip(QStringLiteral("D1969 ★A"));
  connect(d1969ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1969ABtn);
  auto* d1970ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址XIV"), this);
  d1970ABtn->setToolTip(QStringLiteral("D1970 ★A"));
  connect(d1970ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1970ABtn);
  auto* d1971ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址XIV"), this);
  d1971ABtn->setToolTip(QStringLiteral("D1971 ★A"));
  connect(d1971ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1971ABtn);
  auto* d1972ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址XIV"), this);
  d1972ABtn->setToolTip(QStringLiteral("D1972 ★A"));
  connect(d1972ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1972ABtn);
  auto* d1973ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址XIV"), this);
  d1973ABtn->setToolTip(QStringLiteral("D1973 ★A"));
  connect(d1973ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1973ABtn);
  auto* d1974ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址XIV"), this);
  d1974ABtn->setToolTip(QStringLiteral("D1974 ★A"));
  connect(d1974ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1974ABtn);
  auto* d1975ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址XIV"), this);
  d1975ABtn->setToolTip(QStringLiteral("D1975 ★A"));
  connect(d1975ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1975ABtn);
  auto* d1976ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址XIV"), this);
  d1976ABtn->setToolTip(QStringLiteral("D1976 ★A"));
  connect(d1976ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1976ABtn);
  auto* d1977ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行XIV"), this);
  d1977ABtn->setToolTip(QStringLiteral("D1977 ★A"));
  connect(d1977ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1977ABtn);
  auto* d1978ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行XIV"), this);
  d1978ABtn->setToolTip(QStringLiteral("D1978 ★A"));
  connect(d1978ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1978ABtn);
  auto* d1979ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行XIV"), this);
  d1979ABtn->setToolTip(QStringLiteral("D1979 ★A"));
  connect(d1979ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1979ABtn);
  auto* d1980ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行XIV"), this);
  d1980ABtn->setToolTip(QStringLiteral("D1980 ★A"));
  connect(d1980ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1980ABtn);
  auto* d1981ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行XIV"), this);
  d1981ABtn->setToolTip(QStringLiteral("D1981 ★A"));
  connect(d1981ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1981ABtn);
  auto* d1982ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行XIV"), this);
  d1982ABtn->setToolTip(QStringLiteral("D1982 ★A"));
  connect(d1982ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d1982ABtn);
  auto* d1983ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址XIV"), this);
  d1983ABtn->setToolTip(QStringLiteral("D1983 ★A"));
  connect(d1983ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1983ABtn);
  auto* d1984ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址XIV"), this);
  d1984ABtn->setToolTip(QStringLiteral("D1984 ★A"));
  connect(d1984ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1984ABtn);
  auto* d1985ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址XIV"), this);
  d1985ABtn->setToolTip(QStringLiteral("D1985 ★A"));
  connect(d1985ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1985ABtn);
  auto* d1986ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址XIV"), this);
  d1986ABtn->setToolTip(QStringLiteral("D1986 ★A"));
  connect(d1986ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1986ABtn);
  auto* d1987ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址XIV"), this);
  d1987ABtn->setToolTip(QStringLiteral("D1987 ★A"));
  connect(d1987ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1987ABtn);
  auto* d1988ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址XIV"), this);
  d1988ABtn->setToolTip(QStringLiteral("D1988 ★A"));
  connect(d1988ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d1988ABtn);
  auto* d1989ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对XIV"), this);
  d1989ABtn->setToolTip(QStringLiteral("D1989 ★A"));
  connect(d1989ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1989ABtn);
  auto* d1990ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对XIV"), this);
  d1990ABtn->setToolTip(QStringLiteral("D1990 ★A"));
  connect(d1990ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1990ABtn);
  auto* d1991ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对XIV"), this);
  d1991ABtn->setToolTip(QStringLiteral("D1991 ★A"));
  connect(d1991ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1991ABtn);
  auto* d1992ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对XIV"), this);
  d1992ABtn->setToolTip(QStringLiteral("D1992 ★A"));
  connect(d1992ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1992ABtn);
  auto* d1993ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对XIV"), this);
  d1993ABtn->setToolTip(QStringLiteral("D1993 ★A"));
  connect(d1993ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1993ABtn);
  auto* d1994ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对XIV"), this);
  d1994ABtn->setToolTip(QStringLiteral("D1994 ★A"));
  connect(d1994ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1994ABtn);
  auto* d1995ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对XIV"), this);
  d1995ABtn->setToolTip(QStringLiteral("D1995 ★A"));
  connect(d1995ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1995ABtn);
  auto* d1996ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对XIV"), this);
  d1996ABtn->setToolTip(QStringLiteral("D1996 ★A"));
  connect(d1996ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1996ABtn);
  auto* d1997ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对XIV"), this);
  d1997ABtn->setToolTip(QStringLiteral("D1997 ★A"));
  connect(d1997ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1997ABtn);
  auto* d1998ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对XIV"), this);
  d1998ABtn->setToolTip(QStringLiteral("D1998 ★A"));
  connect(d1998ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1998ABtn);
  auto* d1999ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对XIV"), this);
  d1999ABtn->setToolTip(QStringLiteral("D1999 ★A"));
  connect(d1999ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d1999ABtn);
  auto* d2000ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对XIV"), this);
  d2000ABtn->setToolTip(QStringLiteral("D2000 ★A"));
  connect(d2000ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2000ABtn);
  auto* d2001ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对XIV"), this);
  d2001ABtn->setToolTip(QStringLiteral("D2001 ★A"));
  connect(d2001ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2001ABtn);
  auto* d2002ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对XIV"), this);
  d2002ABtn->setToolTip(QStringLiteral("D2002 ★A"));
  connect(d2002ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2002ABtn);
  auto* d2003ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对XIV"), this);
  d2003ABtn->setToolTip(QStringLiteral("D2003 ★A"));
  connect(d2003ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2003ABtn);
  auto* d2004ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对XIV"), this);
  d2004ABtn->setToolTip(QStringLiteral("D2004 ★A"));
  connect(d2004ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2004ABtn);
  auto* d2005ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对XIV"), this);
  d2005ABtn->setToolTip(QStringLiteral("D2005 ★A"));
  connect(d2005ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2005ABtn);
  auto* d2006ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对XIV"), this);
  d2006ABtn->setToolTip(QStringLiteral("D2006 ★A"));
  connect(d2006ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2006ABtn);
  auto* d2007ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址XIV"), this);
  d2007ABtn->setToolTip(QStringLiteral("D2007 ★A"));
  connect(d2007ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2007ABtn);
  auto* d2008ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址XIV"), this);
  d2008ABtn->setToolTip(QStringLiteral("D2008 ★A"));
  connect(d2008ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2008ABtn);
  auto* d2009ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址XIV"), this);
  d2009ABtn->setToolTip(QStringLiteral("D2009 ★A"));
  connect(d2009ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2009ABtn);
  auto* d2010ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址XIV"), this);
  d2010ABtn->setToolTip(QStringLiteral("D2010 ★A"));
  connect(d2010ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2010ABtn);
  auto* d2011ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址XIV"), this);
  d2011ABtn->setToolTip(QStringLiteral("D2011 ★A"));
  connect(d2011ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2011ABtn);
  auto* d2012ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址XIV"), this);
  d2012ABtn->setToolTip(QStringLiteral("D2012 ★A"));
  connect(d2012ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2012ABtn);
  auto* d2013ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址XIV"), this);
  d2013ABtn->setToolTip(QStringLiteral("D2013 ★A"));
  connect(d2013ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2013ABtn);
  auto* d2014ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址XIV"), this);
  d2014ABtn->setToolTip(QStringLiteral("D2014 ★A"));
  connect(d2014ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2014ABtn);
  auto* d2015ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址XIV"), this);
  d2015ABtn->setToolTip(QStringLiteral("D2015 ★A"));
  connect(d2015ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2015ABtn);
  auto* d2016ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对XIV"), this);
  d2016ABtn->setToolTip(QStringLiteral("D2016 ★A"));
  connect(d2016ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2016ABtn);
  auto* d2017ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对XIV"), this);
  d2017ABtn->setToolTip(QStringLiteral("D2017 ★A"));
  connect(d2017ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2017ABtn);
  auto* d2018ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对XIV"), this);
  d2018ABtn->setToolTip(QStringLiteral("D2018 ★A"));
  connect(d2018ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2018ABtn);
  auto* d2019ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对XIV"), this);
  d2019ABtn->setToolTip(QStringLiteral("D2019 ★A"));
  connect(d2019ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2019ABtn);
  auto* d2020ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对XIV"), this);
  d2020ABtn->setToolTip(QStringLiteral("D2020 ★A"));
  connect(d2020ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2020ABtn);
  auto* d2021ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对XIV"), this);
  d2021ABtn->setToolTip(QStringLiteral("D2021 ★A"));
  connect(d2021ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2021ABtn);
  auto* d2022ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对XIV"), this);
  d2022ABtn->setToolTip(QStringLiteral("D2022 ★A"));
  connect(d2022ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2022ABtn);
  auto* d2023ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对XIV"), this);
  d2023ABtn->setToolTip(QStringLiteral("D2023 ★A"));
  connect(d2023ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2023ABtn);
  auto* d2024ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对XIV"), this);
  d2024ABtn->setToolTip(QStringLiteral("D2024 ★A"));
  connect(d2024ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2024ABtn);
  auto* d2025ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对XIV"), this);
  d2025ABtn->setToolTip(QStringLiteral("D2025 ★A"));
  connect(d2025ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2025ABtn);
  auto* d2026ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对XIV"), this);
  d2026ABtn->setToolTip(QStringLiteral("D2026 ★A"));
  connect(d2026ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2026ABtn);
  auto* d2027ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对XIV"), this);
  d2027ABtn->setToolTip(QStringLiteral("D2027 ★A"));
  connect(d2027ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2027ABtn);
  auto* d2028ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址XIV"), this);
  d2028ABtn->setToolTip(QStringLiteral("D2028 ★A"));
  connect(d2028ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2028ABtn);
  auto* d2029ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址XIV"), this);
  d2029ABtn->setToolTip(QStringLiteral("D2029 ★A"));
  connect(d2029ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2029ABtn);
  auto* d2030ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址XIV"), this);
  d2030ABtn->setToolTip(QStringLiteral("D2030 ★A"));
  connect(d2030ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2030ABtn);
  auto* d2031ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对XIV"), this);
  d2031ABtn->setToolTip(QStringLiteral("D2031 ★A"));
  connect(d2031ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2031ABtn);
  auto* d2032ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对XIV"), this);
  d2032ABtn->setToolTip(QStringLiteral("D2032 ★A"));
  connect(d2032ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2032ABtn);
  auto* d2033ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对XIV"), this);
  d2033ABtn->setToolTip(QStringLiteral("D2033 ★A"));
  connect(d2033ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2033ABtn);
  auto* d2034ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对XIV"), this);
  d2034ABtn->setToolTip(QStringLiteral("D2034 ★A"));
  connect(d2034ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2034ABtn);
  auto* d2035ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对XIV"), this);
  d2035ABtn->setToolTip(QStringLiteral("D2035 ★A"));
  connect(d2035ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2035ABtn);
  auto* d2036ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对XIV"), this);
  d2036ABtn->setToolTip(QStringLiteral("D2036 ★A"));
  connect(d2036ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2036ABtn);
  auto* d2037ABtn = new QPushButton(QStringLiteral("Soft 按址复制行XIV"), this);
  d2037ABtn->setToolTip(QStringLiteral("D2037 ★A"));
  connect(d2037ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointsByMultiRequested(); });
  addBpBtn(d2037ABtn);
  auto* d2038ABtn = new QPushButton(QStringLiteral("HW 按址复制行XIV"), this);
  d2038ABtn->setToolTip(QStringLiteral("D2038 ★A"));
  connect(d2038ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointsByMultiRequested(); });
  addBpBtn(d2038ABtn);
  auto* d2039ABtn = new QPushButton(QStringLiteral("Mem 按址复制行XIV"), this);
  d2039ABtn->setToolTip(QStringLiteral("D2039 ★A"));
  connect(d2039ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointsByMultiRequested(); });
  addBpBtn(d2039ABtn);
  auto* d2040ABtn = new QPushButton(QStringLiteral("Soft 按址导出行XIV"), this);
  d2040ABtn->setToolTip(QStringLiteral("D2040 ★A"));
  connect(d2040ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointsByMultiRequested(); });
  addBpBtn(d2040ABtn);
  auto* d2041ABtn = new QPushButton(QStringLiteral("HW 按址导出行XIV"), this);
  d2041ABtn->setToolTip(QStringLiteral("D2041 ★A"));
  connect(d2041ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointsByMultiRequested(); });
  addBpBtn(d2041ABtn);
  auto* d2042ABtn = new QPushButton(QStringLiteral("Mem 按址导出行XIV"), this);
  d2042ABtn->setToolTip(QStringLiteral("D2042 ★A"));
  connect(d2042ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointsByMultiRequested(); });
  addBpBtn(d2042ABtn);
  auto* d2043ABtn = new QPushButton(QStringLiteral("Soft 按址统计行XIV"), this);
  d2043ABtn->setToolTip(QStringLiteral("D2043 ★A"));
  connect(d2043ABtn, &QPushButton::clicked, this, [this]() { emit countSoftBreakpointsByMultiRequested(); });
  addBpBtn(d2043ABtn);
  auto* d2044ABtn = new QPushButton(QStringLiteral("HW-W 按址复制行XIV"), this);
  d2044ABtn->setToolTip(QStringLiteral("D2044 ★A"));
  connect(d2044ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d2044ABtn);
  auto* d2045ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制行XIV"), this);
  d2045ABtn->setToolTip(QStringLiteral("D2045 ★A"));
  connect(d2045ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d2045ABtn);
  auto* d2046ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制行XIV"), this);
  d2046ABtn->setToolTip(QStringLiteral("D2046 ★A"));
  connect(d2046ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d2046ABtn);
  auto* d2047ABtn = new QPushButton(QStringLiteral("Soft 按址复制址XIV"), this);
  d2047ABtn->setToolTip(QStringLiteral("D2047 ★A"));
  connect(d2047ABtn, &QPushButton::clicked, this, [this]() { emit copySoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2047ABtn);
  auto* d2048ABtn = new QPushButton(QStringLiteral("HW 按址复制址XIV"), this);
  d2048ABtn->setToolTip(QStringLiteral("D2048 ★A"));
  connect(d2048ABtn, &QPushButton::clicked, this, [this]() { emit copyHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2048ABtn);
  auto* d2049ABtn = new QPushButton(QStringLiteral("Mem 按址复制址XIV"), this);
  d2049ABtn->setToolTip(QStringLiteral("D2049 ★A"));
  connect(d2049ABtn, &QPushButton::clicked, this, [this]() { emit copyMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2049ABtn);
  auto* d2050ABtn = new QPushButton(QStringLiteral("Soft 按址导出址XIV"), this);
  d2050ABtn->setToolTip(QStringLiteral("D2050 ★A"));
  connect(d2050ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2050ABtn);
  auto* d2051ABtn = new QPushButton(QStringLiteral("HW 按址导出址XIV"), this);
  d2051ABtn->setToolTip(QStringLiteral("D2051 ★A"));
  connect(d2051ABtn, &QPushButton::clicked, this, [this]() { emit exportHwBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2051ABtn);
  auto* d2052ABtn = new QPushButton(QStringLiteral("Mem 按址导出址XIV"), this);
  d2052ABtn->setToolTip(QStringLiteral("D2052 ★A"));
  connect(d2052ABtn, &QPushButton::clicked, this, [this]() { emit exportMemBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2052ABtn);
  auto* d2053ABtn = new QPushButton(QStringLiteral("HW-W 按址导出行XIV"), this);
  d2053ABtn->setToolTip(QStringLiteral("D2053 ★A"));
  connect(d2053ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d2053ABtn);
  auto* d2054ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出行XIV"), this);
  d2054ABtn->setToolTip(QStringLiteral("D2054 ★A"));
  connect(d2054ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d2054ABtn);
  auto* d2055ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出行XIV"), this);
  d2055ABtn->setToolTip(QStringLiteral("D2055 ★A"));
  connect(d2055ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d2055ABtn);
  auto* d2056ABtn = new QPushButton(QStringLiteral("HW-W 按址统计行XIV"), this);
  d2056ABtn->setToolTip(QStringLiteral("D2056 ★A"));
  connect(d2056ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteBreakpointsByMultiRequested(); });
  addBpBtn(d2056ABtn);
  auto* d2057ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计行XIV"), this);
  d2057ABtn->setToolTip(QStringLiteral("D2057 ★A"));
  connect(d2057ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadBreakpointsByMultiRequested(); });
  addBpBtn(d2057ABtn);
  auto* d2058ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计行XIV"), this);
  d2058ABtn->setToolTip(QStringLiteral("D2058 ★A"));
  connect(d2058ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteBreakpointsByMultiRequested(); });
  addBpBtn(d2058ABtn);
  auto* d2059ABtn = new QPushButton(QStringLiteral("HW-W 按址复制址XIV"), this);
  d2059ABtn->setToolTip(QStringLiteral("D2059 ★A"));
  connect(d2059ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2059ABtn);
  auto* d2060ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制址XIV"), this);
  d2060ABtn->setToolTip(QStringLiteral("D2060 ★A"));
  connect(d2060ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2060ABtn);
  auto* d2061ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制址XIV"), this);
  d2061ABtn->setToolTip(QStringLiteral("D2061 ★A"));
  connect(d2061ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2061ABtn);
  auto* d2062ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行XIV"), this);
  d2062ABtn->setToolTip(QStringLiteral("D2062 ★A"));
  connect(d2062ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2062ABtn);
  auto* d2063ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行XIV"), this);
  d2063ABtn->setToolTip(QStringLiteral("D2063 ★A"));
  connect(d2063ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2063ABtn);
  auto* d2064ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行XIV"), this);
  d2064ABtn->setToolTip(QStringLiteral("D2064 ★A"));
  connect(d2064ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2064ABtn);
  auto* d2065ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行XIV"), this);
  d2065ABtn->setToolTip(QStringLiteral("D2065 ★A"));
  connect(d2065ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2065ABtn);
  auto* d2066ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行XIV"), this);
  d2066ABtn->setToolTip(QStringLiteral("D2066 ★A"));
  connect(d2066ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2066ABtn);
  auto* d2067ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行XIV"), this);
  d2067ABtn->setToolTip(QStringLiteral("D2067 ★A"));
  connect(d2067ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2067ABtn);
  auto* d2068ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行XIV"), this);
  d2068ABtn->setToolTip(QStringLiteral("D2068 ★A"));
  connect(d2068ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2068ABtn);
  auto* d2069ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行XIV"), this);
  d2069ABtn->setToolTip(QStringLiteral("D2069 ★A"));
  connect(d2069ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2069ABtn);
  auto* d2070ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行XIV"), this);
  d2070ABtn->setToolTip(QStringLiteral("D2070 ★A"));
  connect(d2070ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2070ABtn);
  auto* d2071ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行XIV"), this);
  d2071ABtn->setToolTip(QStringLiteral("D2071 ★A"));
  connect(d2071ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2071ABtn);
  auto* d2072ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行XIV"), this);
  d2072ABtn->setToolTip(QStringLiteral("D2072 ★A"));
  connect(d2072ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2072ABtn);
  auto* d2073ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行XIV"), this);
  d2073ABtn->setToolTip(QStringLiteral("D2073 ★A"));
  connect(d2073ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2073ABtn);
  auto* d2074ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行XIV"), this);
  d2074ABtn->setToolTip(QStringLiteral("D2074 ★A"));
  connect(d2074ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2074ABtn);
  auto* d2075ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行XIV"), this);
  d2075ABtn->setToolTip(QStringLiteral("D2075 ★A"));
  connect(d2075ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2075ABtn);
  auto* d2076ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行XIV"), this);
  d2076ABtn->setToolTip(QStringLiteral("D2076 ★A"));
  connect(d2076ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2076ABtn);
  auto* d2077ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行XIV"), this);
  d2077ABtn->setToolTip(QStringLiteral("D2077 ★A"));
  connect(d2077ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2077ABtn);
  auto* d2078ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行XIV"), this);
  d2078ABtn->setToolTip(QStringLiteral("D2078 ★A"));
  connect(d2078ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2078ABtn);
  auto* d2079ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行XIV"), this);
  d2079ABtn->setToolTip(QStringLiteral("D2079 ★A"));
  connect(d2079ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2079ABtn);
  auto* d2080ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行XIV"), this);
  d2080ABtn->setToolTip(QStringLiteral("D2080 ★A"));
  connect(d2080ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2080ABtn);
  auto* d2081ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行XIV"), this);
  d2081ABtn->setToolTip(QStringLiteral("D2081 ★A"));
  connect(d2081ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2081ABtn);
  auto* d2082ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行XIV"), this);
  d2082ABtn->setToolTip(QStringLiteral("D2082 ★A"));
  connect(d2082ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2082ABtn);
  auto* d2083ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行XIV"), this);
  d2083ABtn->setToolTip(QStringLiteral("D2083 ★A"));
  connect(d2083ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2083ABtn);
  auto* d2084ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行XIV"), this);
  d2084ABtn->setToolTip(QStringLiteral("D2084 ★A"));
  connect(d2084ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2084ABtn);
  auto* d2085ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行XIV"), this);
  d2085ABtn->setToolTip(QStringLiteral("D2085 ★A"));
  connect(d2085ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2085ABtn);
  auto* d2086ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行XIV"), this);
  d2086ABtn->setToolTip(QStringLiteral("D2086 ★A"));
  connect(d2086ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2086ABtn);
  auto* d2087ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件址XIV"), this);
  d2087ABtn->setToolTip(QStringLiteral("D2087 ★A"));
  connect(d2087ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2087ABtn);
  auto* d2088ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件址XIV"), this);
  d2088ABtn->setToolTip(QStringLiteral("D2088 ★A"));
  connect(d2088ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2088ABtn);
  auto* d2089ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件址XIV"), this);
  d2089ABtn->setToolTip(QStringLiteral("D2089 ★A"));
  connect(d2089ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2089ABtn);
  auto* d2090ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件址XIV"), this);
  d2090ABtn->setToolTip(QStringLiteral("D2090 ★A"));
  connect(d2090ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2090ABtn);
  auto* d2091ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件址XIV"), this);
  d2091ABtn->setToolTip(QStringLiteral("D2091 ★A"));
  connect(d2091ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2091ABtn);
  auto* d2092ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件址XIV"), this);
  d2092ABtn->setToolTip(QStringLiteral("D2092 ★A"));
  connect(d2092ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2092ABtn);
  auto* d2093ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件址XIV"), this);
  d2093ABtn->setToolTip(QStringLiteral("D2093 ★A"));
  connect(d2093ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2093ABtn);
  auto* d2094ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件址XIV"), this);
  d2094ABtn->setToolTip(QStringLiteral("D2094 ★A"));
  connect(d2094ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2094ABtn);
  auto* d2095ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件址XIV"), this);
  d2095ABtn->setToolTip(QStringLiteral("D2095 ★A"));
  connect(d2095ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2095ABtn);
  auto* d2096ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件址XIV"), this);
  d2096ABtn->setToolTip(QStringLiteral("D2096 ★A"));
  connect(d2096ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2096ABtn);
  auto* d2097ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件址XIV"), this);
  d2097ABtn->setToolTip(QStringLiteral("D2097 ★A"));
  connect(d2097ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2097ABtn);
  auto* d2098ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件址XIV"), this);
  d2098ABtn->setToolTip(QStringLiteral("D2098 ★A"));
  connect(d2098ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2098ABtn);
  auto* d2099ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件址XIV"), this);
  d2099ABtn->setToolTip(QStringLiteral("D2099 ★A"));
  connect(d2099ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2099ABtn);
  auto* d2100ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件址XIV"), this);
  d2100ABtn->setToolTip(QStringLiteral("D2100 ★A"));
  connect(d2100ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2100ABtn);
  auto* d2101ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件址XIV"), this);
  d2101ABtn->setToolTip(QStringLiteral("D2101 ★A"));
  connect(d2101ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2101ABtn);
  auto* d2102ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行XIV"), this);
  d2102ABtn->setToolTip(QStringLiteral("D2102 ★A"));
  connect(d2102ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2102ABtn);
  auto* d2103ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行XIV"), this);
  d2103ABtn->setToolTip(QStringLiteral("D2103 ★A"));
  connect(d2103ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2103ABtn);
  auto* d2104ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行XIV"), this);
  d2104ABtn->setToolTip(QStringLiteral("D2104 ★A"));
  connect(d2104ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2104ABtn);
  auto* d2105ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行XIV"), this);
  d2105ABtn->setToolTip(QStringLiteral("D2105 ★A"));
  connect(d2105ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2105ABtn);
  auto* d2106ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行XIV"), this);
  d2106ABtn->setToolTip(QStringLiteral("D2106 ★A"));
  connect(d2106ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2106ABtn);
  auto* d2107ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行XIV"), this);
  d2107ABtn->setToolTip(QStringLiteral("D2107 ★A"));
  connect(d2107ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointsByMultiRequested(); });
  addBpBtn(d2107ABtn);
  auto* d2108ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件址XIV"), this);
  d2108ABtn->setToolTip(QStringLiteral("D2108 ★A"));
  connect(d2108ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2108ABtn);
  auto* d2109ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件址XIV"), this);
  d2109ABtn->setToolTip(QStringLiteral("D2109 ★A"));
  connect(d2109ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2109ABtn);
  auto* d2110ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件址XIV"), this);
  d2110ABtn->setToolTip(QStringLiteral("D2110 ★A"));
  connect(d2110ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2110ABtn);
  auto* d2111ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件址XIV"), this);
  d2111ABtn->setToolTip(QStringLiteral("D2111 ★A"));
  connect(d2111ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2111ABtn);
  auto* d2112ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件址XIV"), this);
  d2112ABtn->setToolTip(QStringLiteral("D2112 ★A"));
  connect(d2112ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2112ABtn);
  auto* d2113ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件址XIV"), this);
  d2113ABtn->setToolTip(QStringLiteral("D2113 ★A"));
  connect(d2113ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2113ABtn);
  auto* d2114ABtn = new QPushButton(QStringLiteral("Soft 按址导出有条件行对XIV"), this);
  d2114ABtn->setToolTip(QStringLiteral("D2114 ★A"));
  connect(d2114ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2114ABtn);
  auto* d2115ABtn = new QPushButton(QStringLiteral("HW 按址导出有条件行对XIV"), this);
  d2115ABtn->setToolTip(QStringLiteral("D2115 ★A"));
  connect(d2115ABtn, &QPushButton::clicked, this, [this]() { emit exportHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2115ABtn);
  auto* d2116ABtn = new QPushButton(QStringLiteral("Mem 按址导出有条件行对XIV"), this);
  d2116ABtn->setToolTip(QStringLiteral("D2116 ★A"));
  connect(d2116ABtn, &QPushButton::clicked, this, [this]() { emit exportMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2116ABtn);
  auto* d2117ABtn = new QPushButton(QStringLiteral("Soft 按址复制有条件行对XIV"), this);
  d2117ABtn->setToolTip(QStringLiteral("D2117 ★A"));
  connect(d2117ABtn, &QPushButton::clicked, this, [this]() { emit copySoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2117ABtn);
  auto* d2118ABtn = new QPushButton(QStringLiteral("HW 按址复制有条件行对XIV"), this);
  d2118ABtn->setToolTip(QStringLiteral("D2118 ★A"));
  connect(d2118ABtn, &QPushButton::clicked, this, [this]() { emit copyHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2118ABtn);
  auto* d2119ABtn = new QPushButton(QStringLiteral("Mem 按址复制有条件行对XIV"), this);
  d2119ABtn->setToolTip(QStringLiteral("D2119 ★A"));
  connect(d2119ABtn, &QPushButton::clicked, this, [this]() { emit copyMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2119ABtn);
  auto* d2120ABtn = new QPushButton(QStringLiteral("HW-W 按址复制有条件行对XIV"), this);
  d2120ABtn->setToolTip(QStringLiteral("D2120 ★A"));
  connect(d2120ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2120ABtn);
  auto* d2121ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制有条件行对XIV"), this);
  d2121ABtn->setToolTip(QStringLiteral("D2121 ★A"));
  connect(d2121ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2121ABtn);
  auto* d2122ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制有条件行对XIV"), this);
  d2122ABtn->setToolTip(QStringLiteral("D2122 ★A"));
  connect(d2122ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2122ABtn);
  auto* d2123ABtn = new QPushButton(QStringLiteral("HW-W 按址导出有条件行对XIV"), this);
  d2123ABtn->setToolTip(QStringLiteral("D2123 ★A"));
  connect(d2123ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2123ABtn);
  auto* d2124ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出有条件行对XIV"), this);
  d2124ABtn->setToolTip(QStringLiteral("D2124 ★A"));
  connect(d2124ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2124ABtn);
  auto* d2125ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出有条件行对XIV"), this);
  d2125ABtn->setToolTip(QStringLiteral("D2125 ★A"));
  connect(d2125ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2125ABtn);
  auto* d2126ABtn = new QPushButton(QStringLiteral("Soft 按址导出无条件行对XIV"), this);
  d2126ABtn->setToolTip(QStringLiteral("D2126 ★A"));
  connect(d2126ABtn, &QPushButton::clicked, this, [this]() { emit exportSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2126ABtn);
  auto* d2127ABtn = new QPushButton(QStringLiteral("HW 按址导出无条件行对XIV"), this);
  d2127ABtn->setToolTip(QStringLiteral("D2127 ★A"));
  connect(d2127ABtn, &QPushButton::clicked, this, [this]() { emit exportHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2127ABtn);
  auto* d2128ABtn = new QPushButton(QStringLiteral("Mem 按址导出无条件行对XIV"), this);
  d2128ABtn->setToolTip(QStringLiteral("D2128 ★A"));
  connect(d2128ABtn, &QPushButton::clicked, this, [this]() { emit exportMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2128ABtn);
  auto* d2129ABtn = new QPushButton(QStringLiteral("Soft 按址复制无条件行对XIV"), this);
  d2129ABtn->setToolTip(QStringLiteral("D2129 ★A"));
  connect(d2129ABtn, &QPushButton::clicked, this, [this]() { emit copySoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2129ABtn);
  auto* d2130ABtn = new QPushButton(QStringLiteral("HW 按址复制无条件行对XIV"), this);
  d2130ABtn->setToolTip(QStringLiteral("D2130 ★A"));
  connect(d2130ABtn, &QPushButton::clicked, this, [this]() { emit copyHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2130ABtn);
  auto* d2131ABtn = new QPushButton(QStringLiteral("Mem 按址复制无条件行对XIV"), this);
  d2131ABtn->setToolTip(QStringLiteral("D2131 ★A"));
  connect(d2131ABtn, &QPushButton::clicked, this, [this]() { emit copyMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2131ABtn);
  auto* d2132ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件址XIV"), this);
  d2132ABtn->setToolTip(QStringLiteral("D2132 ★A"));
  connect(d2132ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2132ABtn);
  auto* d2133ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件址XIV"), this);
  d2133ABtn->setToolTip(QStringLiteral("D2133 ★A"));
  connect(d2133ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2133ABtn);
  auto* d2134ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件址XIV"), this);
  d2134ABtn->setToolTip(QStringLiteral("D2134 ★A"));
  connect(d2134ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2134ABtn);
  auto* d2135ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件址XIV"), this);
  d2135ABtn->setToolTip(QStringLiteral("D2135 ★A"));
  connect(d2135ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2135ABtn);
  auto* d2136ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件址XIV"), this);
  d2136ABtn->setToolTip(QStringLiteral("D2136 ★A"));
  connect(d2136ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2136ABtn);
  auto* d2137ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件址XIV"), this);
  d2137ABtn->setToolTip(QStringLiteral("D2137 ★A"));
  connect(d2137ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2137ABtn);
  auto* d2138ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件址XIV"), this);
  d2138ABtn->setToolTip(QStringLiteral("D2138 ★A"));
  connect(d2138ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2138ABtn);
  auto* d2139ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件址XIV"), this);
  d2139ABtn->setToolTip(QStringLiteral("D2139 ★A"));
  connect(d2139ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2139ABtn);
  auto* d2140ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件址XIV"), this);
  d2140ABtn->setToolTip(QStringLiteral("D2140 ★A"));
  connect(d2140ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2140ABtn);
  auto* d2141ABtn = new QPushButton(QStringLiteral("Soft 按址统计有条件行对XIV"), this);
  d2141ABtn->setToolTip(QStringLiteral("D2141 ★A"));
  connect(d2141ABtn, &QPushButton::clicked, this, [this]() { emit countSoftConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2141ABtn);
  auto* d2142ABtn = new QPushButton(QStringLiteral("HW 按址统计有条件行对XIV"), this);
  d2142ABtn->setToolTip(QStringLiteral("D2142 ★A"));
  connect(d2142ABtn, &QPushButton::clicked, this, [this]() { emit countHwConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2142ABtn);
  auto* d2143ABtn = new QPushButton(QStringLiteral("Mem 按址统计有条件行对XIV"), this);
  d2143ABtn->setToolTip(QStringLiteral("D2143 ★A"));
  connect(d2143ABtn, &QPushButton::clicked, this, [this]() { emit countMemConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2143ABtn);
  auto* d2144ABtn = new QPushButton(QStringLiteral("Soft 按址统计无条件行对XIV"), this);
  d2144ABtn->setToolTip(QStringLiteral("D2144 ★A"));
  connect(d2144ABtn, &QPushButton::clicked, this, [this]() { emit countSoftUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2144ABtn);
  auto* d2145ABtn = new QPushButton(QStringLiteral("HW 按址统计无条件行对XIV"), this);
  d2145ABtn->setToolTip(QStringLiteral("D2145 ★A"));
  connect(d2145ABtn, &QPushButton::clicked, this, [this]() { emit countHwUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2145ABtn);
  auto* d2146ABtn = new QPushButton(QStringLiteral("Mem 按址统计无条件行对XIV"), this);
  d2146ABtn->setToolTip(QStringLiteral("D2146 ★A"));
  connect(d2146ABtn, &QPushButton::clicked, this, [this]() { emit countMemUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2146ABtn);
  auto* d2147ABtn = new QPushButton(QStringLiteral("HW-W 按址复制无条件行对XIV"), this);
  d2147ABtn->setToolTip(QStringLiteral("D2147 ★A"));
  connect(d2147ABtn, &QPushButton::clicked, this, [this]() { emit copyHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2147ABtn);
  auto* d2148ABtn = new QPushButton(QStringLiteral("Mem-R 按址复制无条件行对XIV"), this);
  d2148ABtn->setToolTip(QStringLiteral("D2148 ★A"));
  connect(d2148ABtn, &QPushButton::clicked, this, [this]() { emit copyMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2148ABtn);
  auto* d2149ABtn = new QPushButton(QStringLiteral("Mem-X 按址复制无条件行对XIV"), this);
  d2149ABtn->setToolTip(QStringLiteral("D2149 ★A"));
  connect(d2149ABtn, &QPushButton::clicked, this, [this]() { emit copyMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2149ABtn);
  auto* d2150ABtn = new QPushButton(QStringLiteral("HW-W 按址导出无条件行对XIV"), this);
  d2150ABtn->setToolTip(QStringLiteral("D2150 ★A"));
  connect(d2150ABtn, &QPushButton::clicked, this, [this]() { emit exportHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2150ABtn);
  auto* d2151ABtn = new QPushButton(QStringLiteral("Mem-R 按址导出无条件行对XIV"), this);
  d2151ABtn->setToolTip(QStringLiteral("D2151 ★A"));
  connect(d2151ABtn, &QPushButton::clicked, this, [this]() { emit exportMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2151ABtn);
  auto* d2152ABtn = new QPushButton(QStringLiteral("Mem-X 按址导出无条件行对XIV"), this);
  d2152ABtn->setToolTip(QStringLiteral("D2152 ★A"));
  connect(d2152ABtn, &QPushButton::clicked, this, [this]() { emit exportMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2152ABtn);
  auto* d2153ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件址XIV"), this);
  d2153ABtn->setToolTip(QStringLiteral("D2153 ★A"));
  connect(d2153ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2153ABtn);
  auto* d2154ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件址XIV"), this);
  d2154ABtn->setToolTip(QStringLiteral("D2154 ★A"));
  connect(d2154ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2154ABtn);
  auto* d2155ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件址XIV"), this);
  d2155ABtn->setToolTip(QStringLiteral("D2155 ★A"));
  connect(d2155ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointAddressesByMultiRequested(); });
  addBpBtn(d2155ABtn);
  auto* d2156ABtn = new QPushButton(QStringLiteral("HW-W 按址统计有条件行对XIV"), this);
  d2156ABtn->setToolTip(QStringLiteral("D2156 ★A"));
  connect(d2156ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2156ABtn);
  auto* d2157ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计有条件行对XIV"), this);
  d2157ABtn->setToolTip(QStringLiteral("D2157 ★A"));
  connect(d2157ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2157ABtn);
  auto* d2158ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计有条件行对XIV"), this);
  d2158ABtn->setToolTip(QStringLiteral("D2158 ★A"));
  connect(d2158ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteConditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2158ABtn);
  auto* d2159ABtn = new QPushButton(QStringLiteral("HW-W 按址统计无条件行对XIV"), this);
  d2159ABtn->setToolTip(QStringLiteral("D2159 ★A"));
  connect(d2159ABtn, &QPushButton::clicked, this, [this]() { emit countHwWriteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2159ABtn);
  auto* d2160ABtn = new QPushButton(QStringLiteral("Mem-R 按址统计无条件行对XIV"), this);
  d2160ABtn->setToolTip(QStringLiteral("D2160 ★A"));
  connect(d2160ABtn, &QPushButton::clicked, this, [this]() { emit countMemReadUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2160ABtn);
  auto* d2161ABtn = new QPushButton(QStringLiteral("Mem-X 按址统计无条件行对XIV"), this);
  d2161ABtn->setToolTip(QStringLiteral("D2161 ★A"));
  connect(d2161ABtn, &QPushButton::clicked, this, [this]() { emit countMemExecuteUnconditionalBreakpointPairsByMultiRequested(); });
  addBpBtn(d2161ABtn);
auto* helpBtn = new QPushButton(QStringLiteral("条件语法帮助"), this);
  helpBtn->setToolTip(QStringLiteral("D64 ★C：P-cond-help 薄窗"));
  connect(helpBtn, &QPushButton::clicked, this, [this]() { emit conditionHelpRequested(); });
  addBpBtn(helpBtn);
  bpArchiveRow_ = new QWidget(this);
  bpArchiveRow_->setLayout(bpMenuRow);
  // FB-Chrome：bpSuiteBar_/归档不进左栏布局（菜单+右键触发）

    auto* graphBtn = new QPushButton(QStringLiteral("Graph"), this);
  graphBtn->setToolTip(QStringLiteral("FB-Graph L1：函数窗基本块表（失败回退 CIP 草图）"));
  connect(graphBtn, &QPushButton::clicked, this, [this]() { emit graphRequested(); });
  auto* exportGraphBtn = new QPushButton(QStringLiteral("导出 Graph"), this);
  exportGraphBtn->setToolTip(QStringLiteral("FB-Graph：导出函数窗 CFG（失败回退草图）"));
  connect(exportGraphBtn, &QPushButton::clicked, this, [this]() { emit exportGraphRequested(); });
  auto* sourceBtn = new QPushButton(QStringLiteral("Source"), this);
  sourceBtn->setToolTip(QStringLiteral("FB-Source L1：行号提示 + 跟到 CIP"));
  connect(sourceBtn, &QPushButton::clicked, this, [this]() { emit sourceRequested(); });
  auto* exportSrcBtn = new QPushButton(QStringLiteral("导出 Source"), this);
  exportSrcBtn->setToolTip(QStringLiteral("D123 ★A：【NovusDbg】N-10 子集 · 行号提示 → txt"));
  connect(exportSrcBtn, &QPushButton::clicked, this, [this]() { emit exportSourceRequested(); });
  auto* copySrcBtn = new QPushButton(QStringLiteral("复制 Source"), this);
  copySrcBtn->setToolTip(QStringLiteral("D132 ★A：【NovusDbg】N-10 子集 · 行号提示 → 剪贴板"));
  connect(copySrcBtn, &QPushButton::clicked, this, [this]() { emit copySourceRequested(); });
  auto* copyGraphBtn = new QPushButton(QStringLiteral("复制 Graph"), this);
  copyGraphBtn->setToolTip(QStringLiteral("FB-Graph：复制函数窗 CFG（失败回退草图）"));
  connect(copyGraphBtn, &QPushButton::clicked, this, [this]() { emit copyGraphRequested(); });
  auto* traceBtn = new QPushButton(QStringLiteral("Trace"), this);
  traceBtn->setToolTip(QStringLiteral("FB-Trace-View L1：闸停录 CIP；停录后双击跟跳"));
  connect(traceBtn, &QPushButton::clicked, this, [this]() { emit traceRequested(); });
  auto* copyTraceBtn = new QPushButton(QStringLiteral("复制 Trace"), this);
  copyTraceBtn->setToolTip(QStringLiteral("D134 ★A：【NovusDbg】N-28 子集 · traceLogRows → 剪贴板"));
  connect(copyTraceBtn, &QPushButton::clicked, this, [this]() { emit copyTraceRequested(); });
  auto* stackBtn = new QPushButton(QStringLiteral("Call Stack"), this);
  stackBtn->setToolTip(QStringLiteral("FB-CallStack L1：StackWalk64 帧表；双击跟跳 PC"));
  connect(stackBtn, &QPushButton::clicked, this, [this]() { emit callStackRequested(); });
  auto* exportStackBtn = new QPushButton(QStringLiteral("导出调用栈"), this);
  exportStackBtn->setToolTip(QStringLiteral("D110 ★A：【NovusDbg】N-13 子集 · 草图 → txt"));
  connect(exportStackBtn, &QPushButton::clicked, this, [this]() { emit exportCallStackRequested(); });
  auto* copyStackBtn = new QPushButton(QStringLiteral("复制调用栈"), this);
  copyStackBtn->setToolTip(QStringLiteral("D125 ★A：【NovusDbg】N-13 子集 · 草图 → 剪贴板"));
  connect(copyStackBtn, &QPushButton::clicked, this, [this]() { emit copyCallStackRequested(); });
    // D312 ★：视图类收入组菜单
  auto* viewMenuRow = new QHBoxLayout();
  viewMenuRow->setContentsMargins(0, 0, 0, 0);
  auto* viewTb = new QToolButton(this);
  viewTb->setText(QStringLiteral("视图 ▾"));
  viewTb->setPopupMode(QToolButton::InstantPopup);
  viewTb->setToolButtonStyle(Qt::ToolButtonTextOnly);
  viewTb->setMaximumHeight(26);
  auto* viewMenu = new QMenu(viewTb);
  viewToolsMenu_ = viewMenu;
  viewTb->setMenu(viewMenu);
  viewMenuRow->addWidget(viewTb);
  viewMenuRow->addStretch(1);
  graphBtn->hide();
  {
    QAction* act = viewMenu->addAction(graphBtn->text());
    act->setToolTip(graphBtn->toolTip());
    QObject::connect(act, &QAction::triggered, graphBtn, &QPushButton::click);
  }
  exportGraphBtn->hide();
  {
    QAction* act = viewMenu->addAction(exportGraphBtn->text());
    act->setToolTip(exportGraphBtn->toolTip());
    QObject::connect(act, &QAction::triggered, exportGraphBtn, &QPushButton::click);
  }
  sourceBtn->hide();
  {
    QAction* act = viewMenu->addAction(sourceBtn->text());
    act->setToolTip(sourceBtn->toolTip());
    QObject::connect(act, &QAction::triggered, sourceBtn, &QPushButton::click);
  }
  exportSrcBtn->hide();
  {
    QAction* act = viewMenu->addAction(exportSrcBtn->text());
    act->setToolTip(exportSrcBtn->toolTip());
    QObject::connect(act, &QAction::triggered, exportSrcBtn, &QPushButton::click);
  }
  copySrcBtn->hide();
  {
    QAction* act = viewMenu->addAction(copySrcBtn->text());
    act->setToolTip(copySrcBtn->toolTip());
    QObject::connect(act, &QAction::triggered, copySrcBtn, &QPushButton::click);
  }
  copyGraphBtn->hide();
  {
    QAction* act = viewMenu->addAction(copyGraphBtn->text());
    act->setToolTip(copyGraphBtn->toolTip());
    QObject::connect(act, &QAction::triggered, copyGraphBtn, &QPushButton::click);
  }
  traceBtn->hide();
  {
    QAction* act = viewMenu->addAction(traceBtn->text());
    act->setToolTip(traceBtn->toolTip());
    QObject::connect(act, &QAction::triggered, traceBtn, &QPushButton::click);
  }
  copyTraceBtn->hide();
  {
    QAction* act = viewMenu->addAction(copyTraceBtn->text());
    act->setToolTip(copyTraceBtn->toolTip());
    QObject::connect(act, &QAction::triggered, copyTraceBtn, &QPushButton::click);
  }
  stackBtn->hide();
  {
    QAction* act = viewMenu->addAction(stackBtn->text());
    act->setToolTip(stackBtn->toolTip());
    QObject::connect(act, &QAction::triggered, stackBtn, &QPushButton::click);
  }
  exportStackBtn->hide();
  {
    QAction* act = viewMenu->addAction(exportStackBtn->text());
    act->setToolTip(exportStackBtn->toolTip());
    QObject::connect(act, &QAction::triggered, exportStackBtn, &QPushButton::click);
  }
  copyStackBtn->hide();
  {
    QAction* act = viewMenu->addAction(copyStackBtn->text());
    act->setToolTip(copyStackBtn->toolTip());
    QObject::connect(act, &QAction::triggered, copyStackBtn, &QPushButton::click);
  }
  viewMenu->addSeparator();
  {
    QAction* act = viewMenu->addAction(QStringLiteral("Notes"));
    act->setToolTip(QStringLiteral("FB-Notes：会话按址笔记"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit notesRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("Bookmarks"));
    act->setToolTip(QStringLiteral("FB-Bookmarks：会话书签"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit bookmarksRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("Labels"));
    act->setToolTip(QStringLiteral("FB-Labels：会话标签"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit labelsRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("最近跟跳"));
    act->setToolTip(QStringLiteral("FB-Recent：最近反汇跟跳"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit recentGotosRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("写字节…"));
    act->setToolTip(QStringLiteral("FB-Patch：按址写 hex"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit patchHexRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("NOP 当前行"));
    act->setToolTip(QStringLiteral("FB-Patch：当前反汇行写 0x90"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit patchNopRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("汇编当前行…"));
    act->setToolTip(QStringLiteral("R-351：迷你助记符/hex → 预览 → 写回（闸停）"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit assembleAtRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("刷新 SEH / .pdata"));
    act->setToolTip(QStringLiteral("R-364：按当前反汇行/CIP 模块刷 SEH 常驻面板"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit sehPanelRefreshRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("助记符帮助（当前行）"));
    act->setToolTip(QStringLiteral("R-445：N-32 迷你释义"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit mnemonicHelpRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("寄存器帮助"));
    act->setToolTip(QStringLiteral("R-447：N-32 寄存器短文"));
    QObject::connect(act, &QAction::triggered, this, [this]() { emit registerHelpRequested(); });
  }
  {
    QAction* act = viewMenu->addAction(QStringLiteral("滚到 CIP 高亮"));
    act->setToolTip(QStringLiteral("R-486：就地滚到 ▶ CIP；无则回真 CIP"));
    QObject::connect(act, &QAction::triggered, this, [this]() { scrollToCipHighlight(); });
  }
  viewMenu->addSeparator();
  {
    auto addTool = [this, viewMenu](const QString& title, const QString& id) {
      QAction* act = viewMenu->addAction(title);
      QObject::connect(act, &QAction::triggered, this,
                       [this, id]() { emit toolActionRequested(id); });
    };
    addTool(QStringLiteral("SEH / .pdata"), QStringLiteral("seh"));
    addTool(QStringLiteral("PE 段表"), QStringLiteral("sections"));
    addTool(QStringLiteral("入口点"), QStringLiteral("entry"));
    addTool(QStringLiteral("导入表"), QStringLiteral("imports"));
    addTool(QStringLiteral("模块字符串"), QStringLiteral("strings"));
    addTool(QStringLiteral("TLS 回调"), QStringLiteral("tls"));
    addTool(QStringLiteral("导出注解 JSON"), QStringLiteral("anno-export"));
    addTool(QStringLiteral("导入注解 JSON"), QStringLiteral("anno-import"));
    addTool(QStringLiteral("填 NOP…"), QStringLiteral("fill-nop"));
    addTool(QStringLiteral("填 INT3…"), QStringLiteral("fill-int3"));
    addTool(QStringLiteral("复制指令 hex"), QStringLiteral("copy-insn"));
    addTool(QStringLiteral("跟剪贴板址"), QStringLiteral("goto-clip"));
    addTool(QStringLiteral("跟 CIP 模块基"), QStringLiteral("goto-modbase"));
    addTool(QStringLiteral("助记符帮助"), QStringLiteral("help-mnem"));
    addTool(QStringLiteral("寄存器帮助"), QStringLiteral("help-reg"));
    addTool(QStringLiteral("求值表达式"), QStringLiteral("eval"));
    addTool(QStringLiteral("监视 Watches"), QStringLiteral("watches"));
    addTool(QStringLiteral("搜 hex…"), QStringLiteral("search-hex"));
    addTool(QStringLiteral("各线程 CIP"), QStringLiteral("thread-cips"));
    addTool(QStringLiteral("反调试提示"), QStringLiteral("antidebug"));
    addTool(QStringLiteral("PE 摘要"), QStringLiteral("pe-summary"));
    addTool(QStringLiteral("重定位块"), QStringLiteral("relocs"));
    addTool(QStringLiteral("调试目录"), QStringLiteral("debugdir"));
    addTool(QStringLiteral("打开模块目录"), QStringLiteral("open-folder"));
    addTool(QStringLiteral("输入址反汇…"), QStringLiteral("disasm-prompt"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("迷你汇编…"), QStringLiteral("assemble"));
    addTool(QStringLiteral("UTF-16 字符串"), QStringLiteral("u16-strings"));
    addTool(QStringLiteral("VA↔RVA…"), QStringLiteral("va-rva"));
    addTool(QStringLiteral("入地址表"), QStringLiteral("add-table"));
    addTool(QStringLiteral("SoftBP 当前行"), QStringLiteral("softbp"));
    addTool(QStringLiteral("HWBP 当前行"), QStringLiteral("hwbp"));
    addTool(QStringLiteral("跟 Dump"), QStringLiteral("follow-dump"));
    addTool(QStringLiteral("复制 VA/RVA"), QStringLiteral("copy-va-rva"));
    addTool(QStringLiteral("PE 时间戳"), QStringLiteral("pe-stamp"));
    addTool(QStringLiteral("页保护查询"), QStringLiteral("protect-query"));
    addTool(QStringLiteral("补丁日志"), QStringLiteral("patch-log"));
    addTool(QStringLiteral("比内存…"), QStringLiteral("compare-mem"));
    addTool(QStringLiteral("保存内存…"), QStringLiteral("save-mem"));
    addTool(QStringLiteral("加载内存…"), QStringLiteral("load-mem"));
    addTool(QStringLiteral("复制反汇 N 行…"), QStringLiteral("copy-disasm-n"));
    addTool(QStringLiteral("找引用当前行"), QStringLiteral("xref-here"));
    addTool(QStringLiteral("监视→书签"), QStringLiteral("watches-to-bm"));
    addTool(QStringLiteral("清空会话注解"), QStringLiteral("clear-anno"));
    addTool(QStringLiteral("跟栈顶返回候选"), QStringLiteral("stack-ret"));
    addTool(QStringLiteral("读 UTF-16@址…"), QStringLiteral("u16-at"));
    addTool(QStringLiteral("符号名跟跳…"), QStringLiteral("sym-name"));
    addTool(QStringLiteral("快捷索引"), QStringLiteral("help-keys"));
    addTool(QStringLiteral("BP 模块入口"), QStringLiteral("bp-entry"));
    addTool(QStringLiteral("PE CheckSum"), QStringLiteral("pe-checksum"));
    addTool(QStringLiteral("工具索引"), QStringLiteral("tools-index"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("句柄计数"), QStringLiteral("handles-count"));
    addTool(QStringLiteral("句柄枚举（未接）"), QStringLiteral("handles-stub"));
    addTool(QStringLiteral("TCP 表(本PID)"), QStringLiteral("tcp-table"));
    addTool(QStringLiteral("进程特权"), QStringLiteral("privileges"));
    addTool(QStringLiteral("脚本（未接）"), QStringLiteral("script-stub"));
    addTool(QStringLiteral("插件（未接）"), QStringLiteral("plugin-stub"));
    addTool(QStringLiteral("Scylla（未接）"), QStringLiteral("scylla-stub"));
    addTool(QStringLiteral("字符串引用@当前"), QStringLiteral("u16-xref"));
    addTool(QStringLiteral("折叠（未接）"), QStringLiteral("folding-stub"));
    addTool(QStringLiteral("主题（未接）"), QStringLiteral("theme-stub"));
    addTool(QStringLiteral("热键定制（未接）"), QStringLiteral("hotkey-stub"));
    addTool(QStringLiteral("Path 提示"), QStringLiteral("path-hint"));
    addTool(QStringLiteral("API时间线（未接）"), QStringLiteral("api-tl-stub"));
    addTool(QStringLiteral("复制模块路径"), QStringLiteral("copy-mod-path"));
    addTool(QStringLiteral("复制 CIP"), QStringLiteral("copy-cip"));
    addTool(QStringLiteral("复制 CSP"), QStringLiteral("copy-csp"));
    addTool(QStringLiteral("模块数"), QStringLiteral("modules-count"));
    addTool(QStringLiteral("线程数"), QStringLiteral("threads-count"));
    addTool(QStringLiteral("断点数"), QStringLiteral("bp-count"));
    addTool(QStringLiteral("会话函数数"), QStringLiteral("sess-func-count"));
    addTool(QStringLiteral("会话xref边数"), QStringLiteral("sess-xref-count"));
    addTool(QStringLiteral("刷新模块"), QStringLiteral("refresh-mod"));
    addTool(QStringLiteral("刷新线程"), QStringLiteral("refresh-thr"));
    addTool(QStringLiteral("对齐页并跟"), QStringLiteral("page-align"));
    addTool(QStringLiteral("对齐16并跟"), QStringLiteral("align-16"));
    addTool(QStringLiteral("函数内 ret"), QStringLiteral("find-rets"));
    addTool(QStringLiteral("函数内 call"), QStringLiteral("find-calls"));
    addTool(QStringLiteral("导出补丁日志"), QStringLiteral("export-patchlog"));
    addTool(QStringLiteral("PE Machine"), QStringLiteral("pe-machine"));
    addTool(QStringLiteral("PE Characteristics"), QStringLiteral("pe-chars"));
    addTool(QStringLiteral("PE DllCharacteristics"), QStringLiteral("pe-dllchars"));
    addTool(QStringLiteral("PE ImageBase"), QStringLiteral("pe-pref-base"));
    addTool(QStringLiteral("YARA（未接）"), QStringLiteral("yara-stub"));
    addTool(QStringLiteral("Lua（未接）"), QStringLiteral("lua-stub"));
    addTool(QStringLiteral("Python（未接）"), QStringLiteral("py-stub"));
    addTool(QStringLiteral("首个 IAT"), QStringLiteral("first-iat"));
    addTool(QStringLiteral("首个导出"), QStringLiteral("first-eat"));
    addTool(QStringLiteral("反汇 CSP"), QStringLiteral("disasm-csp"));
    addTool(QStringLiteral("复制寄存器"), QStringLiteral("copy-regs"));
    addTool(QStringLiteral("跟指针@当前"), QStringLiteral("dump-ptr"));
    addTool(QStringLiteral("填 00…"), QStringLiteral("fill-00"));
    addTool(QStringLiteral("填 FF…"), QStringLiteral("fill-ff"));
    addTool(QStringLiteral("清空地址表"), QStringLiteral("table-clear"));
    addTool(QStringLiteral("解冻地址表"), QStringLiteral("table-unfreeze"));
    addTool(QStringLiteral("冻行提示"), QStringLiteral("freeze-here"));
    addTool(QStringLiteral("跟模块末页"), QStringLiteral("goto-image-end"));
    addTool(QStringLiteral("PEB 址"), QStringLiteral("peb-addr"));
    addTool(QStringLiteral("TEB 提示"), QStringLiteral("teb-hint"));
    addTool(QStringLiteral("批75索引"), QStringLiteral("batch75-index"));
    addTool(QStringLiteral("补办磨合召回"), QStringLiteral("recall-grind"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("断点列表(含条件)"), QStringLiteral("bp-list-conds"));
    addTool(QStringLiteral("编辑条件…"), QStringLiteral("bp-edit-cond"));
    addTool(QStringLiteral("清当前条件"), QStringLiteral("bp-clear-cond"));
    addTool(QStringLiteral("求值表达式…"), QStringLiteral("bp-eval-expr"));
    addTool(QStringLiteral("仅条件断点"), QStringLiteral("bp-conds-only"));
    addTool(QStringLiteral("复制条件行"), QStringLiteral("bp-copy-conds"));
    addTool(QStringLiteral("剪贴板→条件"), QStringLiteral("bp-set-cond-clip"));
    addTool(QStringLiteral("条件语法帮助"), QStringLiteral("bp-cond-help"));
    addTool(QStringLiteral("Trace 列表"), QStringLiteral("trace-show"));
    addTool(QStringLiteral("Trace 行数"), QStringLiteral("trace-count"));
    addTool(QStringLiteral("清空 Trace"), QStringLiteral("trace-clear"));
    addTool(QStringLiteral("Trace 开录"), QStringLiteral("trace-start"));
    addTool(QStringLiteral("Trace 停录"), QStringLiteral("trace-stop"));
    addTool(QStringLiteral("导出 Trace…"), QStringLiteral("trace-export"));
    addTool(QStringLiteral("复制 Trace 末行"), QStringLiteral("trace-copy-last"));
    addTool(QStringLiteral("Trace+模块"), QStringLiteral("trace-with-mod"));
    addTool(QStringLiteral("模块列表"), QStringLiteral("sym-mod-list"));
    addTool(QStringLiteral("模块导出表"), QStringLiteral("sym-exports"));
    addTool(QStringLiteral("导出过滤…"), QStringLiteral("sym-exports-filter"));
    addTool(QStringLiteral("导出条数"), QStringLiteral("sym-export-count"));
    addTool(QStringLiteral("导出名跟跳…"), QStringLiteral("sym-goto-export"));
    addTool(QStringLiteral("符号树（未接）"), QStringLiteral("sym-tree-stub"));
    addTool(QStringLiteral("复制导出表"), QStringLiteral("sym-copy-exports"));
    addTool(QStringLiteral("导出前 N…"), QStringLiteral("sym-exports-head"));
    addTool(QStringLiteral("源提示"), QStringLiteral("source-hint"));
    addTool(QStringLiteral("源提示跟 CIP"), QStringLiteral("source-follow"));
    addTool(QStringLiteral("源码窗（未接）"), QStringLiteral("source-panel-stub"));
    addTool(QStringLiteral("复制源提示"), QStringLiteral("source-copy"));
    addTool(QStringLiteral("源 CIP"), QStringLiteral("source-cip"));
    addTool(QStringLiteral("PDB（未接）"), QStringLiteral("pdb-stub"));
    addTool(QStringLiteral("源行号（未接）"), QStringLiteral("source-line-stub"));
    addTool(QStringLiteral("打开源文件（未接）"), QStringLiteral("source-open-stub"));
    addTool(QStringLiteral("视图线程 TID"), QStringLiteral("teb-view-tid"));
    addTool(QStringLiteral("TEB 完整（未接）"), QStringLiteral("teb-full-stub"));
    addTool(QStringLiteral("句柄类型（未接）"), QStringLiteral("handles-type-stub"));
    addTool(QStringLiteral("句柄操作（未接）"), QStringLiteral("handles-dup-stub"));
    addTool(QStringLiteral("NtQuery（未接）"), QStringLiteral("ntquery-stub"));
    addTool(QStringLiteral("跟 PEB"), QStringLiteral("peb-follow"));
    addTool(QStringLiteral("PEB 信息"), QStringLiteral("peb-info"));
    addTool(QStringLiteral("LDR（未接）"), QStringLiteral("ldr-stub"));
    addTool(QStringLiteral("禁用断点（未接）"), QStringLiteral("bp-disable-stub"));
    addTool(QStringLiteral("断点分组（未接）"), QStringLiteral("bp-group-stub"));
    addTool(QStringLiteral("地址表计数"), QStringLiteral("table-count"));
    addTool(QStringLiteral("导出冻行…"), QStringLiteral("table-export-frozen"));
    addTool(QStringLiteral("扫表路径提示"), QStringLiteral("scan-path-hint"));
    addTool(QStringLiteral("SoftBP 切换"), QStringLiteral("softbp-toggle"));
    addTool(QStringLiteral("硬件断点列表"), QStringLiteral("hwbp-list"));
    addTool(QStringLiteral("刷新断点列表"), QStringLiteral("refresh-bp"));
    addTool(QStringLiteral("批100索引"), QStringLiteral("batch100-index"));
    addTool(QStringLiteral("批100手测摘要"), QStringLiteral("help-batch100"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("校验全部条件"), QStringLiteral("bp-validate-all"));
    addTool(QStringLiteral("仅失败条件"), QStringLiteral("bp-mark-invalid"));
    addTool(QStringLiteral("清空全部条件"), QStringLiteral("bp-clear-all-conds"));
    addTool(QStringLiteral("条件断点数"), QStringLiteral("bp-count-conds"));
    addTool(QStringLiteral("条件写到全部Soft…"), QStringLiteral("bp-apply-cond-all-soft"));
    addTool(QStringLiteral("条件模板…"), QStringLiteral("bp-cond-template"));
    addTool(QStringLiteral("条件红字（未接）"), QStringLiteral("bp-red-stub"));
    addTool(QStringLiteral("仅 SoftBP"), QStringLiteral("bp-soft-only"));
    addTool(QStringLiteral("仅内存断点"), QStringLiteral("bp-mem-list"));
    addTool(QStringLiteral("导出断点列表…"), QStringLiteral("bp-export-list"));
    addTool(QStringLiteral("Trace 过滤…"), QStringLiteral("trace-filter"));
    addTool(QStringLiteral("Trace 含regs行数"), QStringLiteral("trace-has-regs"));
    addTool(QStringLiteral("复制全部 Trace"), QStringLiteral("trace-copy-all"));
    addTool(QStringLiteral("Trace 末 N…"), QStringLiteral("trace-last-n"));
    addTool(QStringLiteral("Trace 找 CIP…"), QStringLiteral("trace-find-cip"));
    addTool(QStringLiteral("Trace 状态"), QStringLiteral("trace-status"));
    addTool(QStringLiteral("Trace 开停切换"), QStringLiteral("trace-toggle"));
    addTool(QStringLiteral("确认清空 Trace"), QStringLiteral("trace-clear-confirm"));
    addTool(QStringLiteral("Trace 模块去重"), QStringLiteral("trace-mod-unique"));
    addTool(QStringLiteral("Trace字段（未接）"), QStringLiteral("trace-field-stub"));
    addTool(QStringLiteral("模块数(符)"), QStringLiteral("sym-mod-count"));
    addTool(QStringLiteral("模块过滤…"), QStringLiteral("sym-mod-filter"));
    addTool(QStringLiteral("符号文本树"), QStringLiteral("sym-tree-text"));
    addTool(QStringLiteral("全导出树（未接）"), QStringLiteral("sym-all-exports-stub"));
    addTool(QStringLiteral("跟模块基"), QStringLiteral("sym-goto-modbase"));
    addTool(QStringLiteral("复制模块列表"), QStringLiteral("sym-copy-mod-list"));
    addTool(QStringLiteral("刷新模块(符)"), QStringLiteral("sym-refresh"));
    addTool(QStringLiteral("查找导出跟跳…"), QStringLiteral("sym-find-export"));
    addTool(QStringLiteral("导入行数"), QStringLiteral("sym-iat-count"));
    addTool(QStringLiteral("跟第N导出…"), QStringLiteral("sym-eat-follow-n"));
    addTool(QStringLiteral("源提示面板"), QStringLiteral("source-panel"));
    addTool(QStringLiteral("刷新源提示"), QStringLiteral("source-refresh"));
    addTool(QStringLiteral("复制源CIP"), QStringLiteral("source-copy-cip"));
    addTool(QStringLiteral("源路径说明"), QStringLiteral("source-path-hint"));
    addTool(QStringLiteral("PDB路径（未接）"), QStringLiteral("pdb-path-stub"));
    addTool(QStringLiteral("源码分栏（未接）"), QStringLiteral("source-split-stub"));
    addTool(QStringLiteral("同步源CIP"), QStringLiteral("source-sync-cip"));
    addTool(QStringLiteral("无PDB说明"), QStringLiteral("source-empty-hint"));
    addTool(QStringLiteral("源语言（未接）"), QStringLiteral("source-lang-stub"));
    addTool(QStringLiteral("源书签（未接）"), QStringLiteral("source-bm-stub"));
    addTool(QStringLiteral("句柄计数2"), QStringLiteral("handles-count2"));
    addTool(QStringLiteral("句柄类型表（未接）"), QStringLiteral("handles-type-table-stub"));
    addTool(QStringLiteral("LDR-L1 模块顶替"), QStringLiteral("ldr-l1-modules"));
    addTool(QStringLiteral("LDR遍历（未接）"), QStringLiteral("ldr-walk-stub"));
    addTool(QStringLiteral("TEB自解析（未接）"), QStringLiteral("teb-self-stub"));
    addTool(QStringLiteral("复制PEB2"), QStringLiteral("peb-copy2"));
    addTool(QStringLiteral("PEB Dump提示"), QStringLiteral("peb-dump-hint"));
    addTool(QStringLiteral("特权条数"), QStringLiteral("privilege-count"));
    addTool(QStringLiteral("TCP行数"), QStringLiteral("tcp-count"));
    addTool(QStringLiteral("反调试提示"), QStringLiteral("antidebug-show"));
    addTool(QStringLiteral("导出地址表全部…"), QStringLiteral("table-export-all"));
    addTool(QStringLiteral("冻全部地址表"), QStringLiteral("table-freeze-all"));
    addTool(QStringLiteral("扫结果提示"), QStringLiteral("scan-result-hint"));
    addTool(QStringLiteral("反汇N行…"), QStringLiteral("disasm-n"));
    addTool(QStringLiteral("复制当前址"), QStringLiteral("copy-tip"));
    addTool(QStringLiteral("跟入口2"), QStringLiteral("goto-entry2"));
    addTool(QStringLiteral("刷新三列表"), QStringLiteral("refresh-lists"));
    addTool(QStringLiteral("批125索引"), QStringLiteral("batch125-index"));
    addTool(QStringLiteral("批125手测摘要"), QStringLiteral("help-batch125"));
    addTool(QStringLiteral("能力账本提示"), QStringLiteral("capability-hint"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("条件FAIL标记"), QStringLiteral("bp-fail-mark"));
    addTool(QStringLiteral("条件OK标记"), QStringLiteral("bp-ok-mark"));
    addTool(QStringLiteral("列表编辑条件…"), QStringLiteral("bp-edit-from-list"));
    addTool(QStringLiteral("清失败条件"), QStringLiteral("bp-clear-failed"));
    addTool(QStringLiteral("再校验条件"), QStringLiteral("bp-revalidate"));
    addTool(QStringLiteral("条件统计"), QStringLiteral("bp-cond-stats"));
    addTool(QStringLiteral("复制失败条件"), QStringLiteral("bp-copy-failed"));
    addTool(QStringLiteral("Soft条件=1"), QStringLiteral("bp-set-1-all-soft"));
    addTool(QStringLiteral("Soft条件=0"), QStringLiteral("bp-set-0-all-soft"));
    addTool(QStringLiteral("红字UI（未接）"), QStringLiteral("bp-red-ui-stub"));
    addTool(QStringLiteral("就地编辑（未接）"), QStringLiteral("bp-inline-edit-stub"));
    addTool(QStringLiteral("HW条件行"), QStringLiteral("bp-hw-conds"));
    addTool(QStringLiteral("Soft条件行"), QStringLiteral("bp-soft-conds"));
    addTool(QStringLiteral("导出条件…"), QStringLiteral("bp-export-conds"));
    addTool(QStringLiteral("条件导入（未接）"), QStringLiteral("bp-import-conds-stub"));
    addTool(QStringLiteral("监视条件（未接）"), QStringLiteral("bp-watch-cond-stub"));
    addTool(QStringLiteral("Trace列说明"), QStringLiteral("trace-cols-hint"));
    addTool(QStringLiteral("Trace去regs"), QStringLiteral("trace-strip-regs"));
    addTool(QStringLiteral("Trace只CIP"), QStringLiteral("trace-only-cip"));
    addTool(QStringLiteral("Trace只助记符"), QStringLiteral("trace-only-instr"));
    addTool(QStringLiteral("Trace按模块…"), QStringLiteral("trace-filter-mod"));
    addTool(QStringLiteral("Trace按reason…"), QStringLiteral("trace-filter-reason"));
    addTool(QStringLiteral("导出Trace+模块…"), QStringLiteral("trace-export-mod"));
    addTool(QStringLiteral("Trace前N…"), QStringLiteral("trace-head-n"));
    addTool(QStringLiteral("Trace diff（未接）"), QStringLiteral("trace-diff-stub"));
    addTool(QStringLiteral("Trace列配置（未接）"), QStringLiteral("trace-col-config-stub"));
    addTool(QStringLiteral("Trace采点提示"), QStringLiteral("trace-pause-hint"));
    addTool(QStringLiteral("Trace容量"), QStringLiteral("trace-size-cap"));
    addTool(QStringLiteral("清空并保持开录"), QStringLiteral("trace-clear-keep-on"));
    addTool(QStringLiteral("Trace末行详解"), QStringLiteral("trace-sample-last"));
    addTool(QStringLiteral("Trace搜助记符…"), QStringLiteral("trace-search-instr"));
    addTool(QStringLiteral("Trace书签（未接）"), QStringLiteral("trace-bookmark-stub"));
    addTool(QStringLiteral("符号树深"), QStringLiteral("sym-tree-deep"));
    addTool(QStringLiteral("符号树浅"), QStringLiteral("sym-tree-shallow"));
    addTool(QStringLiteral("模块基列表"), QStringLiteral("sym-mod-bases"));
    addTool(QStringLiteral("复制符号树"), QStringLiteral("sym-copy-tree"));
    addTool(QStringLiteral("过滤符号树…"), QStringLiteral("sym-filter-tree"));
    addTool(QStringLiteral("导出分页…"), QStringLiteral("sym-export-page"));
    addTool(QStringLiteral("当前导出数"), QStringLiteral("sym-count-all-exports"));
    addTool(QStringLiteral("RVA跟跳…"), QStringLiteral("sym-goto-by-rva"));
    addTool(QStringLiteral("QTree（未接）"), QStringLiteral("sym-qtree-stub"));
    addTool(QStringLiteral("树全展（未接）"), QStringLiteral("sym-expand-all-stub"));
    addTool(QStringLiteral("导入名列表"), QStringLiteral("sym-import-names"));
    addTool(QStringLiteral("跟第N导入…"), QStringLiteral("sym-import-follow-n"));
    addTool(QStringLiteral("段名列表"), QStringLiteral("sym-section-names"));
    addTool(QStringLiteral("入口标签"), QStringLiteral("sym-entry-label"));
    addTool(QStringLiteral("TLS数"), QStringLiteral("sym-tls-count"));
    addTool(QStringLiteral("reloc头数"), QStringLiteral("sym-reloc-count"));
    addTool(QStringLiteral("源面板2"), QStringLiteral("src-panel2"));
    addTool(QStringLiteral("源跟CIP2"), QStringLiteral("src-follow2"));
    addTool(QStringLiteral("复制源全文"), QStringLiteral("src-copy-all"));
    addTool(QStringLiteral("源分栏（未接）"), QStringLiteral("src-split-stub2"));
    addTool(QStringLiteral("加载PDB（未接）"), QStringLiteral("pdb-load-stub"));
    addTool(QStringLiteral("PDB路径（未接）"), QStringLiteral("pdb-path-query-stub"));
    addTool(QStringLiteral("行号映射（未接）"), QStringLiteral("src-line-map-stub"));
    addTool(QStringLiteral("打开源文件（未接）"), QStringLiteral("src-open-file-stub"));
    addTool(QStringLiteral("源语言（未接）"), QStringLiteral("src-lang-stub2"));
    addTool(QStringLiteral("源书签（未接）"), QStringLiteral("src-bm-stub2"));
    addTool(QStringLiteral("源同步反汇"), QStringLiteral("src-sync-disasm"));
    addTool(QStringLiteral("源状态"), QStringLiteral("src-status"));
    addTool(QStringLiteral("句柄计数3"), QStringLiteral("handles-count3"));
    addTool(QStringLiteral("句柄类型（未接）"), QStringLiteral("handles-type-stub2"));
    addTool(QStringLiteral("关闭句柄（未接）"), QStringLiteral("handles-close-stub"));
    addTool(QStringLiteral("LDR-L1再"), QStringLiteral("ldr-l1-again"));
    addTool(QStringLiteral("LDR遍历（未接）"), QStringLiteral("ldr-walk-stub2"));
    addTool(QStringLiteral("视图TID2"), QStringLiteral("teb-tid2"));
    addTool(QStringLiteral("TEB完整（未接）"), QStringLiteral("teb-full-stub2"));
    addTool(QStringLiteral("跟PEB2"), QStringLiteral("peb-follow2"));
    addTool(QStringLiteral("复制PEB3"), QStringLiteral("peb-copy3"));
    addTool(QStringLiteral("TCP表2"), QStringLiteral("tcp-show2"));
    addTool(QStringLiteral("特权表2"), QStringLiteral("priv-show2"));
    addTool(QStringLiteral("反调试2"), QStringLiteral("antidebug2"));
    addTool(QStringLiteral("解冻表2"), QStringLiteral("table-unfreeze2"));
    addTool(QStringLiteral("表计数2"), QStringLiteral("table-count2"));
    addTool(QStringLiteral("刷新断点2"), QStringLiteral("refresh-bp2"));
    addTool(QStringLiteral("SoftBP当前2"), QStringLiteral("softbp-here2"));
    addTool(QStringLiteral("复制CIP2"), QStringLiteral("copy-cip2"));
    addTool(QStringLiteral("批185索引"), QStringLiteral("batch185-index"));
    addTool(QStringLiteral("批185手测摘要"), QStringLiteral("help-batch185"));
    addTool(QStringLiteral("召回185"), QStringLiteral("recall-185"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("FAIL标记行"), QStringLiteral("b265-bp-fail-tag"));
    addTool(QStringLiteral("OK标记行"), QStringLiteral("b265-bp-ok-tag"));
    addTool(QStringLiteral("OK/FAIL混标"), QStringLiteral("b265-bp-mix-tag"));
    addTool(QStringLiteral("点选编辑条件"), QStringLiteral("b265-bp-edit-pick"));
    addTool(QStringLiteral("清失败条件"), QStringLiteral("b265-bp-clear-fail"));
    addTool(QStringLiteral("再校验"), QStringLiteral("b265-bp-reval"));
    addTool(QStringLiteral("条件统计"), QStringLiteral("b265-bp-stats"));
    addTool(QStringLiteral("复制失败"), QStringLiteral("b265-bp-copy-fail"));
    addTool(QStringLiteral("复制OK"), QStringLiteral("b265-bp-copy-ok"));
    addTool(QStringLiteral("Soft全=1"), QStringLiteral("b265-bp-soft1"));
    addTool(QStringLiteral("Soft全=0"), QStringLiteral("b265-bp-soft0"));
    addTool(QStringLiteral("Soft条件全清"), QStringLiteral("b265-bp-soft-clear"));
    addTool(QStringLiteral("HW条件"), QStringLiteral("b265-bp-hw-conds"));
    addTool(QStringLiteral("Soft条件"), QStringLiteral("b265-bp-soft-conds"));
    addTool(QStringLiteral("Mem条件"), QStringLiteral("b265-bp-mem-conds"));
    addTool(QStringLiteral("导出条件"), QStringLiteral("b265-bp-export-conds"));
    addTool(QStringLiteral("导出全部断点"), QStringLiteral("b265-bp-export-all"));
    addTool(QStringLiteral("断点数"), QStringLiteral("b265-bp-count"));
    addTool(QStringLiteral("刷新断点"), QStringLiteral("b265-bp-refresh"));
    addTool(QStringLiteral("Soft切换"), QStringLiteral("b265-bp-toggle-soft"));
    addTool(QStringLiteral("Soft当前"), QStringLiteral("b265-bp-soft-here"));
    addTool(QStringLiteral("HW当前"), QStringLiteral("b265-bp-hw-here"));
    addTool(QStringLiteral("条件帮助"), QStringLiteral("b265-bp-cond-help"));
    addTool(QStringLiteral("红字UI未接"), QStringLiteral("b265-bp-red-stub"));
    addTool(QStringLiteral("就地编辑未接"), QStringLiteral("b265-bp-inline-stub"));
    addTool(QStringLiteral("条件导入未接"), QStringLiteral("b265-bp-import-stub"));
    addTool(QStringLiteral("断点分组未接"), QStringLiteral("b265-bp-group-stub"));
    addTool(QStringLiteral("禁用断点未接"), QStringLiteral("b265-bp-disable-stub"));
    addTool(QStringLiteral("命中计数未接"), QStringLiteral("b265-bp-hitcount-stub"));
    addTool(QStringLiteral("条件日志未接"), QStringLiteral("b265-bp-log-stub"));
    addTool(QStringLiteral("Trace列表"), QStringLiteral("b265-tr-show"));
    addTool(QStringLiteral("Trace行数"), QStringLiteral("b265-tr-count"));
    addTool(QStringLiteral("Trace状态"), QStringLiteral("b265-tr-status"));
    addTool(QStringLiteral("Trace开录"), QStringLiteral("b265-tr-start"));
    addTool(QStringLiteral("Trace停录"), QStringLiteral("b265-tr-stop"));
    addTool(QStringLiteral("Trace切换"), QStringLiteral("b265-tr-toggle"));
    addTool(QStringLiteral("清空Trace"), QStringLiteral("b265-tr-clear"));
    addTool(QStringLiteral("清空保持开录"), QStringLiteral("b265-tr-clear-keep"));
    addTool(QStringLiteral("导出Trace"), QStringLiteral("b265-tr-export"));
    addTool(QStringLiteral("导出Trace+模块"), QStringLiteral("b265-tr-export-mod"));
    addTool(QStringLiteral("复制Trace"), QStringLiteral("b265-tr-copy-all"));
    addTool(QStringLiteral("复制末行"), QStringLiteral("b265-tr-copy-last"));
    addTool(QStringLiteral("末行详解"), QStringLiteral("b265-tr-last"));
    addTool(QStringLiteral("前N行"), QStringLiteral("b265-tr-head"));
    addTool(QStringLiteral("末N行"), QStringLiteral("b265-tr-tail"));
    addTool(QStringLiteral("去regs"), QStringLiteral("b265-tr-strip-regs"));
    addTool(QStringLiteral("只CIP"), QStringLiteral("b265-tr-only-cip"));
    addTool(QStringLiteral("只助记符"), QStringLiteral("b265-tr-only-instr"));
    addTool(QStringLiteral("带模块"), QStringLiteral("b265-tr-with-mod"));
    addTool(QStringLiteral("子串过滤"), QStringLiteral("b265-tr-filter"));
    addTool(QStringLiteral("模块过滤"), QStringLiteral("b265-tr-filter-mod"));
    addTool(QStringLiteral("reason过滤"), QStringLiteral("b265-tr-filter-reason"));
    addTool(QStringLiteral("找CIP"), QStringLiteral("b265-tr-find-cip"));
    addTool(QStringLiteral("搜助记符"), QStringLiteral("b265-tr-search-instr"));
    addTool(QStringLiteral("模块去重"), QStringLiteral("b265-tr-mod-unique"));
    addTool(QStringLiteral("含regs行数"), QStringLiteral("b265-tr-has-regs"));
    addTool(QStringLiteral("列说明"), QStringLiteral("b265-tr-cols-hint"));
    addTool(QStringLiteral("容量提示"), QStringLiteral("b265-tr-cap"));
    addTool(QStringLiteral("列配置未接"), QStringLiteral("b265-tr-col-stub"));
    addTool(QStringLiteral("Trace diff未接"), QStringLiteral("b265-tr-diff-stub"));
    addTool(QStringLiteral("模块列表"), QStringLiteral("b265-sy-mods"));
    addTool(QStringLiteral("模块数"), QStringLiteral("b265-sy-mod-count"));
    addTool(QStringLiteral("模块过滤"), QStringLiteral("b265-sy-mod-filter"));
    addTool(QStringLiteral("模块基"), QStringLiteral("b265-sy-mod-bases"));
    addTool(QStringLiteral("复制模块"), QStringLiteral("b265-sy-copy-mods"));
    addTool(QStringLiteral("刷新模块"), QStringLiteral("b265-sy-refresh"));
    addTool(QStringLiteral("符号树深"), QStringLiteral("b265-sy-tree-deep"));
    addTool(QStringLiteral("符号树浅"), QStringLiteral("b265-sy-tree-shallow"));
    addTool(QStringLiteral("复制树"), QStringLiteral("b265-sy-copy-tree"));
    addTool(QStringLiteral("过滤树"), QStringLiteral("b265-sy-filter-tree"));
    addTool(QStringLiteral("当前导出"), QStringLiteral("b265-sy-exports"));
    addTool(QStringLiteral("导出数"), QStringLiteral("b265-sy-export-count"));
    addTool(QStringLiteral("导出分页"), QStringLiteral("b265-sy-export-page"));
    addTool(QStringLiteral("导出过滤"), QStringLiteral("b265-sy-export-filter"));
    addTool(QStringLiteral("导出前N"), QStringLiteral("b265-sy-export-head"));
    addTool(QStringLiteral("导出名跟跳"), QStringLiteral("b265-sy-goto-export"));
    addTool(QStringLiteral("第N导出"), QStringLiteral("b265-sy-eat-n"));
    addTool(QStringLiteral("首导出"), QStringLiteral("b265-sy-first-eat"));
    addTool(QStringLiteral("跟模块基"), QStringLiteral("b265-sy-goto-base"));
    addTool(QStringLiteral("RVA跟跳"), QStringLiteral("b265-sy-goto-rva"));
    addTool(QStringLiteral("导入列表"), QStringLiteral("b265-sy-imports"));
    addTool(QStringLiteral("导入数"), QStringLiteral("b265-sy-iat-count"));
    addTool(QStringLiteral("第N导入"), QStringLiteral("b265-sy-iat-n"));
    addTool(QStringLiteral("段表"), QStringLiteral("b265-sy-sections"));
    addTool(QStringLiteral("入口"), QStringLiteral("b265-sy-entry"));
    addTool(QStringLiteral("TLS数"), QStringLiteral("b265-sy-tls"));
    addTool(QStringLiteral("reloc数"), QStringLiteral("b265-sy-reloc"));
    addTool(QStringLiteral("PE摘要"), QStringLiteral("b265-sy-pe-sum"));
    addTool(QStringLiteral("QTree未接"), QStringLiteral("b265-sy-qtree-stub"));
    addTool(QStringLiteral("树全展未接"), QStringLiteral("b265-sy-expand-stub"));
    addTool(QStringLiteral("源面板"), QStringLiteral("b265-src-panel"));
    addTool(QStringLiteral("源提示"), QStringLiteral("b265-src-hint"));
    addTool(QStringLiteral("源跟CIP"), QStringLiteral("b265-src-follow"));
    addTool(QStringLiteral("源同步反汇"), QStringLiteral("b265-src-sync"));
    addTool(QStringLiteral("复制源提示"), QStringLiteral("b265-src-copy"));
    addTool(QStringLiteral("复制源CIP"), QStringLiteral("b265-src-copy-cip"));
    addTool(QStringLiteral("源状态"), QStringLiteral("b265-src-status"));
    addTool(QStringLiteral("源路径说明"), QStringLiteral("b265-src-path-hint"));
    addTool(QStringLiteral("无PDB说明"), QStringLiteral("b265-src-empty-hint"));
    addTool(QStringLiteral("刷新源提示"), QStringLiteral("b265-src-refresh"));
    addTool(QStringLiteral("加载PDB未接"), QStringLiteral("b265-pdb-stub"));
    addTool(QStringLiteral("PDB路径未接"), QStringLiteral("b265-pdb-path-stub"));
    addTool(QStringLiteral("源分栏未接"), QStringLiteral("b265-src-split-stub"));
    addTool(QStringLiteral("行号映射未接"), QStringLiteral("b265-src-line-stub"));
    addTool(QStringLiteral("打开源文件未接"), QStringLiteral("b265-src-open-stub"));
    addTool(QStringLiteral("源语言未接"), QStringLiteral("b265-src-lang-stub"));
    addTool(QStringLiteral("源书签未接"), QStringLiteral("b265-src-bm-stub"));
    addTool(QStringLiteral("源内搜索未接"), QStringLiteral("b265-src-search-stub"));
    addTool(QStringLiteral("源历史未接"), QStringLiteral("b265-src-hist-stub"));
    addTool(QStringLiteral("源主题未接"), QStringLiteral("b265-src-theme-stub"));
    addTool(QStringLiteral("反汇N行"), QStringLiteral("b265-disasm-n"));
    addTool(QStringLiteral("复制当前址"), QStringLiteral("b265-copy-tip"));
    addTool(QStringLiteral("复制CIP"), QStringLiteral("b265-copy-cip"));
    addTool(QStringLiteral("复制CSP"), QStringLiteral("b265-copy-csp"));
    addTool(QStringLiteral("复制寄存器"), QStringLiteral("b265-copy-regs"));
    addTool(QStringLiteral("跟入口"), QStringLiteral("b265-goto-entry"));
    addTool(QStringLiteral("跟模块基2"), QStringLiteral("b265-goto-modbase"));
    addTool(QStringLiteral("页对齐跟"), QStringLiteral("b265-page-align"));
    addTool(QStringLiteral("16对齐跟"), QStringLiteral("b265-align16"));
    addTool(QStringLiteral("跟指针"), QStringLiteral("b265-dump-ptr"));
    addTool(QStringLiteral("句柄计数"), QStringLiteral("b265-h-count"));
    addTool(QStringLiteral("句柄类型未接"), QStringLiteral("b265-h-type-stub"));
    addTool(QStringLiteral("关句柄未接"), QStringLiteral("b265-h-close-stub"));
    addTool(QStringLiteral("句柄复制未接"), QStringLiteral("b265-h-dup-stub"));
    addTool(QStringLiteral("LDR-L1模块"), QStringLiteral("b265-ldr-l1"));
    addTool(QStringLiteral("真LDR未接"), QStringLiteral("b265-ldr-stub"));
    addTool(QStringLiteral("视图TID"), QStringLiteral("b265-teb-tid"));
    addTool(QStringLiteral("TEB完整未接"), QStringLiteral("b265-teb-stub"));
    addTool(QStringLiteral("跟PEB"), QStringLiteral("b265-peb-follow"));
    addTool(QStringLiteral("复制PEB"), QStringLiteral("b265-peb-copy"));
    addTool(QStringLiteral("PEB信息"), QStringLiteral("b265-peb-info"));
    addTool(QStringLiteral("TCP表"), QStringLiteral("b265-tcp"));
    addTool(QStringLiteral("TCP数"), QStringLiteral("b265-tcp-count"));
    addTool(QStringLiteral("特权表"), QStringLiteral("b265-priv"));
    addTool(QStringLiteral("特权数"), QStringLiteral("b265-priv-count"));
    addTool(QStringLiteral("反调试"), QStringLiteral("b265-antidebug"));
    addTool(QStringLiteral("地址表计数"), QStringLiteral("b265-table-count"));
    addTool(QStringLiteral("全冻表"), QStringLiteral("b265-table-freeze"));
    addTool(QStringLiteral("全解冻"), QStringLiteral("b265-table-unfreeze"));
    addTool(QStringLiteral("导出地址表"), QStringLiteral("b265-table-export"));
    addTool(QStringLiteral("导出冻行"), QStringLiteral("b265-table-export-frozen"));
    addTool(QStringLiteral("刷新三列表"), QStringLiteral("b265-refresh-lists"));
    addTool(QStringLiteral("刷新模块2"), QStringLiteral("b265-refresh-mod"));
    addTool(QStringLiteral("刷新线程"), QStringLiteral("b265-refresh-thr"));
    addTool(QStringLiteral("模块数2"), QStringLiteral("b265-mod-count"));
    addTool(QStringLiteral("线程数"), QStringLiteral("b265-thr-count"));
    addTool(QStringLiteral("会话函数数"), QStringLiteral("b265-sess-func"));
    addTool(QStringLiteral("批265索引"), QStringLiteral("b265-batch265-index"));
    addTool(QStringLiteral("批265手测摘要"), QStringLiteral("b265-help"));
    addTool(QStringLiteral("召回265"), QStringLiteral("b265-recall"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("FAIL标记"), QStringLiteral("b415-bp-fail"));
    addTool(QStringLiteral("OK标记"), QStringLiteral("b415-bp-ok"));
    addTool(QStringLiteral("混标"), QStringLiteral("b415-bp-mix"));
    addTool(QStringLiteral("点选编辑条件"), QStringLiteral("b415-bp-edit"));
    addTool(QStringLiteral("清失败条件"), QStringLiteral("b415-bp-clear-fail"));
    addTool(QStringLiteral("再校验"), QStringLiteral("b415-bp-reval"));
    addTool(QStringLiteral("条件统计"), QStringLiteral("b415-bp-stats"));
    addTool(QStringLiteral("复制失败"), QStringLiteral("b415-bp-copy-fail"));
    addTool(QStringLiteral("复制OK"), QStringLiteral("b415-bp-copy-ok"));
    addTool(QStringLiteral("Soft=1"), QStringLiteral("b415-bp-soft1"));
    addTool(QStringLiteral("Soft=0"), QStringLiteral("b415-bp-soft0"));
    addTool(QStringLiteral("Soft条件清"), QStringLiteral("b415-bp-soft-clear"));
    addTool(QStringLiteral("HW条件"), QStringLiteral("b415-bp-hw-conds"));
    addTool(QStringLiteral("Soft条件"), QStringLiteral("b415-bp-soft-conds"));
    addTool(QStringLiteral("Mem条件"), QStringLiteral("b415-bp-mem-conds"));
    addTool(QStringLiteral("导出条件"), QStringLiteral("b415-bp-export-conds"));
    addTool(QStringLiteral("导出全部BP"), QStringLiteral("b415-bp-export-all"));
    addTool(QStringLiteral("断点数"), QStringLiteral("b415-bp-count"));
    addTool(QStringLiteral("刷新BP"), QStringLiteral("b415-bp-refresh"));
    addTool(QStringLiteral("Soft切换"), QStringLiteral("b415-bp-toggle"));
    addTool(QStringLiteral("Soft当前"), QStringLiteral("b415-bp-soft-here"));
    addTool(QStringLiteral("HW当前"), QStringLiteral("b415-bp-hw-here"));
    addTool(QStringLiteral("条件帮助"), QStringLiteral("b415-bp-help"));
    addTool(QStringLiteral("红字UI未接"), QStringLiteral("b415-bp-red-stub"));
    addTool(QStringLiteral("就地编辑未接"), QStringLiteral("b415-bp-inline-stub"));
    addTool(QStringLiteral("条件导入未接"), QStringLiteral("b415-bp-import-stub"));
    addTool(QStringLiteral("分组未接"), QStringLiteral("b415-bp-group-stub"));
    addTool(QStringLiteral("禁用未接"), QStringLiteral("b415-bp-disable-stub"));
    addTool(QStringLiteral("命中计数未接"), QStringLiteral("b415-bp-hit-stub"));
    addTool(QStringLiteral("条件日志未接"), QStringLiteral("b415-bp-log-stub"));
    addTool(QStringLiteral("条件模板"), QStringLiteral("b415-bp-template"));
    addTool(QStringLiteral("求值表达式"), QStringLiteral("b415-bp-eval"));
    addTool(QStringLiteral("断点列表"), QStringLiteral("b415-bp-list"));
    addTool(QStringLiteral("仅条件断点"), QStringLiteral("b415-bp-conds-only"));
    addTool(QStringLiteral("剪贴板→条件"), QStringLiteral("b415-bp-set-clip"));
    addTool(QStringLiteral("清当前条件"), QStringLiteral("b415-bp-clear-here"));
    addTool(QStringLiteral("条件通过计数未接"), QStringLiteral("b415-bp-pass-stub"));
    addTool(QStringLiteral("条件列表面板未接"), QStringLiteral("b415-bp-ui-list-stub"));
    addTool(QStringLiteral("着色规则未接"), QStringLiteral("b415-bp-color-stub"));
    addTool(QStringLiteral("命中音未接"), QStringLiteral("b415-bp-sound-stub"));
    addTool(QStringLiteral("条件脚本未接"), QStringLiteral("b415-bp-script-stub"));
    addTool(QStringLiteral("远程BP未接"), QStringLiteral("b415-bp-remote-stub"));
    addTool(QStringLiteral("BP持久化未接"), QStringLiteral("b415-bp-persist-stub"));
    addTool(QStringLiteral("BP分享未接"), QStringLiteral("b415-bp-share-stub"));
    addTool(QStringLiteral("BP对比未接"), QStringLiteral("b415-bp-compare-stub"));
    addTool(QStringLiteral("BP监视联动未接"), QStringLiteral("b415-bp-watch-stub"));
    addTool(QStringLiteral("线程过滤BP未接"), QStringLiteral("b415-bp-thread-stub"));
    addTool(QStringLiteral("模块过滤BP未接"), QStringLiteral("b415-bp-module-stub"));
    addTool(QStringLiteral("一次性BP未接"), QStringLiteral("b415-bp-once-stub"));
    addTool(QStringLiteral("内存条件BP未接"), QStringLiteral("b415-bp-memory-stub"));
    addTool(QStringLiteral("Trace列表"), QStringLiteral("b415-tr-show"));
    addTool(QStringLiteral("Trace行数"), QStringLiteral("b415-tr-count"));
    addTool(QStringLiteral("Trace状态"), QStringLiteral("b415-tr-status"));
    addTool(QStringLiteral("开录"), QStringLiteral("b415-tr-start"));
    addTool(QStringLiteral("停录"), QStringLiteral("b415-tr-stop"));
    addTool(QStringLiteral("开停切换"), QStringLiteral("b415-tr-toggle"));
    addTool(QStringLiteral("清空"), QStringLiteral("b415-tr-clear"));
    addTool(QStringLiteral("清空保持开录"), QStringLiteral("b415-tr-clear-keep"));
    addTool(QStringLiteral("导出Trace"), QStringLiteral("b415-tr-export"));
    addTool(QStringLiteral("导出+模块"), QStringLiteral("b415-tr-export-mod"));
    addTool(QStringLiteral("复制全部"), QStringLiteral("b415-tr-copy"));
    addTool(QStringLiteral("复制末行"), QStringLiteral("b415-tr-copy-last"));
    addTool(QStringLiteral("末行详解"), QStringLiteral("b415-tr-last"));
    addTool(QStringLiteral("前N"), QStringLiteral("b415-tr-head"));
    addTool(QStringLiteral("末N"), QStringLiteral("b415-tr-tail"));
    addTool(QStringLiteral("去regs"), QStringLiteral("b415-tr-strip"));
    addTool(QStringLiteral("只CIP"), QStringLiteral("b415-tr-cip"));
    addTool(QStringLiteral("只助记符"), QStringLiteral("b415-tr-instr"));
    addTool(QStringLiteral("带模块"), QStringLiteral("b415-tr-mod"));
    addTool(QStringLiteral("子串过滤"), QStringLiteral("b415-tr-filter"));
    addTool(QStringLiteral("模块过滤"), QStringLiteral("b415-tr-fmod"));
    addTool(QStringLiteral("reason过滤"), QStringLiteral("b415-tr-freason"));
    addTool(QStringLiteral("找CIP"), QStringLiteral("b415-tr-find-cip"));
    addTool(QStringLiteral("搜助记符"), QStringLiteral("b415-tr-sinstr"));
    addTool(QStringLiteral("模块去重"), QStringLiteral("b415-tr-unique"));
    addTool(QStringLiteral("含regs行数"), QStringLiteral("b415-tr-regs-n"));
    addTool(QStringLiteral("列说明"), QStringLiteral("b415-tr-cols"));
    addTool(QStringLiteral("容量"), QStringLiteral("b415-tr-cap"));
    addTool(QStringLiteral("列配置未接"), QStringLiteral("b415-tr-col-stub"));
    addTool(QStringLiteral("diff未接"), QStringLiteral("b415-tr-diff-stub"));
    addTool(QStringLiteral("书签未接"), QStringLiteral("b415-tr-bm-stub"));
    addTool(QStringLiteral("Trace图未接"), QStringLiteral("b415-tr-graph-stub"));
    addTool(QStringLiteral("CSV未接"), QStringLiteral("b415-tr-export-csv-stub"));
    addTool(QStringLiteral("按寄存器过滤未接"), QStringLiteral("b415-tr-filter-reg-stub"));
    addTool(QStringLiteral("时间线未接"), QStringLiteral("b415-tr-timeline-stub"));
    addTool(QStringLiteral("热力未接"), QStringLiteral("b415-tr-heat-stub"));
    addTool(QStringLiteral("合并会话未接"), QStringLiteral("b415-tr-merge-stub"));
    addTool(QStringLiteral("实时面板未接"), QStringLiteral("b415-tr-live-stub"));
    addTool(QStringLiteral("逐步回放未接"), QStringLiteral("b415-tr-step-stub"));
    addTool(QStringLiteral("行注解未接"), QStringLiteral("b415-tr-annot-stub"));
    addTool(QStringLiteral("行着色未接"), QStringLiteral("b415-tr-color-stub"));
    addTool(QStringLiteral("多窗同步未接"), QStringLiteral("b415-tr-sync-stub"));
    addTool(QStringLiteral("性能剖析未接"), QStringLiteral("b415-tr-profile-stub"));
    addTool(QStringLiteral("调用折叠未接"), QStringLiteral("b415-tr-call-stub"));
    addTool(QStringLiteral("栈快照列未接"), QStringLiteral("b415-tr-stack-stub"));
    addTool(QStringLiteral("内存采样未接"), QStringLiteral("b415-tr-mem-stub"));
    addTool(QStringLiteral("API高亮未接"), QStringLiteral("b415-tr-api-stub"));
    addTool(QStringLiteral("异常过滤未接"), QStringLiteral("b415-tr-except-stub"));
    addTool(QStringLiteral("模块加载点未接"), QStringLiteral("b415-tr-modload-stub"));
    addTool(QStringLiteral("按线程分列未接"), QStringLiteral("b415-tr-thread-stub"));
    addTool(QStringLiteral("模块列表"), QStringLiteral("b415-sy-mods"));
    addTool(QStringLiteral("模块数"), QStringLiteral("b415-sy-mod-n"));
    addTool(QStringLiteral("模块过滤"), QStringLiteral("b415-sy-mod-f"));
    addTool(QStringLiteral("模块基"), QStringLiteral("b415-sy-bases"));
    addTool(QStringLiteral("复制模块"), QStringLiteral("b415-sy-copy-mods"));
    addTool(QStringLiteral("刷新模块"), QStringLiteral("b415-sy-ref"));
    addTool(QStringLiteral("树深"), QStringLiteral("b415-sy-tree-d"));
    addTool(QStringLiteral("树浅"), QStringLiteral("b415-sy-tree-s"));
    addTool(QStringLiteral("复制树"), QStringLiteral("b415-sy-copy-tree"));
    addTool(QStringLiteral("过滤树"), QStringLiteral("b415-sy-ftree"));
    addTool(QStringLiteral("导出表"), QStringLiteral("b415-sy-ex"));
    addTool(QStringLiteral("导出数"), QStringLiteral("b415-sy-ex-n"));
    addTool(QStringLiteral("导出分页"), QStringLiteral("b415-sy-ex-page"));
    addTool(QStringLiteral("导出过滤"), QStringLiteral("b415-sy-ex-f"));
    addTool(QStringLiteral("导出前N"), QStringLiteral("b415-sy-ex-head"));
    addTool(QStringLiteral("导出名跟"), QStringLiteral("b415-sy-ex-goto"));
    addTool(QStringLiteral("第N导出"), QStringLiteral("b415-sy-eat-n"));
    addTool(QStringLiteral("首导出"), QStringLiteral("b415-sy-eat0"));
    addTool(QStringLiteral("跟模块基"), QStringLiteral("b415-sy-base"));
    addTool(QStringLiteral("RVA跟"), QStringLiteral("b415-sy-rva"));
    addTool(QStringLiteral("导入"), QStringLiteral("b415-sy-imp"));
    addTool(QStringLiteral("导入数"), QStringLiteral("b415-sy-iat-n"));
    addTool(QStringLiteral("第N导入"), QStringLiteral("b415-sy-iat-i"));
    addTool(QStringLiteral("段表"), QStringLiteral("b415-sy-sec"));
    addTool(QStringLiteral("入口"), QStringLiteral("b415-sy-entry"));
    addTool(QStringLiteral("TLS数"), QStringLiteral("b415-sy-tls"));
    addTool(QStringLiteral("reloc数"), QStringLiteral("b415-sy-reloc"));
    addTool(QStringLiteral("PE摘要"), QStringLiteral("b415-sy-pe"));
    addTool(QStringLiteral("QTree未接"), QStringLiteral("b415-sy-qtree-stub"));
    addTool(QStringLiteral("全展未接"), QStringLiteral("b415-sy-exp-stub"));
    addTool(QStringLiteral("符号搜索未接"), QStringLiteral("b415-sy-search-stub"));
    addTool(QStringLiteral("去修饰未接"), QStringLiteral("b415-sy-demangle-stub"));
    addTool(QStringLiteral("PDB符号未接"), QStringLiteral("b415-sy-pdb-stub"));
    addTool(QStringLiteral("类型树未接"), QStringLiteral("b415-sy-type-stub"));
    addTool(QStringLiteral("虚表未接"), QStringLiteral("b415-sy-vtable-stub"));
    addTool(QStringLiteral("串索引未接"), QStringLiteral("b415-sy-string-stub"));
    addTool(QStringLiteral("符号xref未接"), QStringLiteral("b415-sy-xref-stub"));
    addTool(QStringLiteral("收藏符号未接"), QStringLiteral("b415-sy-fav-stub"));
    addTool(QStringLiteral("模块差分未接"), QStringLiteral("b415-sy-diff-stub"));
    addTool(QStringLiteral("map文件未接"), QStringLiteral("b415-sy-map-stub"));
    addTool(QStringLiteral("静库浏览未接"), QStringLiteral("b415-sy-lib-stub"));
    addTool(QStringLiteral("延迟导入未接"), QStringLiteral("b415-sy-delay-stub"));
    addTool(QStringLiteral("绑定导入未接"), QStringLiteral("b415-sy-bound-stub"));
    addTool(QStringLiteral("转发导出未接"), QStringLiteral("b415-sy-fwd-stub"));
    addTool(QStringLiteral("序号导出面板未接"), QStringLiteral("b415-sy-ord-stub"));
    addTool(QStringLiteral("富文本符号未接"), QStringLiteral("b415-sy-rich-stub"));
    addTool(QStringLiteral("图标树未接"), QStringLiteral("b415-sy-icon-stub"));
    addTool(QStringLiteral("拖放符号未接"), QStringLiteral("b415-sy-drag-stub"));
    addTool(QStringLiteral("多模块树未接"), QStringLiteral("b415-sy-multi-stub"));
    addTool(QStringLiteral("符号监视未接"), QStringLiteral("b415-sy-watch-stub"));
    addTool(QStringLiteral("源面板"), QStringLiteral("b415-src-panel"));
    addTool(QStringLiteral("源提示"), QStringLiteral("b415-src-hint"));
    addTool(QStringLiteral("源跟CIP"), QStringLiteral("b415-src-follow"));
    addTool(QStringLiteral("源同步"), QStringLiteral("b415-src-sync"));
    addTool(QStringLiteral("复制源提示"), QStringLiteral("b415-src-copy"));
    addTool(QStringLiteral("复制源CIP"), QStringLiteral("b415-src-ccip"));
    addTool(QStringLiteral("源状态"), QStringLiteral("b415-src-status"));
    addTool(QStringLiteral("源路径说明"), QStringLiteral("b415-src-path"));
    addTool(QStringLiteral("无PDB说明"), QStringLiteral("b415-src-empty"));
    addTool(QStringLiteral("刷新源"), QStringLiteral("b415-src-ref"));
    addTool(QStringLiteral("加载PDB未接"), QStringLiteral("b415-pdb-stub"));
    addTool(QStringLiteral("PDB路径未接"), QStringLiteral("b415-pdb-path-stub"));
    addTool(QStringLiteral("分栏未接"), QStringLiteral("b415-src-split-stub"));
    addTool(QStringLiteral("行号未接"), QStringLiteral("b415-src-line-stub"));
    addTool(QStringLiteral("打开源未接"), QStringLiteral("b415-src-open-stub"));
    addTool(QStringLiteral("语言未接"), QStringLiteral("b415-src-lang-stub"));
    addTool(QStringLiteral("源书签未接"), QStringLiteral("b415-src-bm-stub"));
    addTool(QStringLiteral("源搜索未接"), QStringLiteral("b415-src-search-stub"));
    addTool(QStringLiteral("源历史未接"), QStringLiteral("b415-src-hist-stub"));
    addTool(QStringLiteral("源主题未接"), QStringLiteral("b415-src-theme-stub"));
    addTool(QStringLiteral("反汇N"), QStringLiteral("b415-dis-n"));
    addTool(QStringLiteral("复制当前址"), QStringLiteral("b415-copy-tip"));
    addTool(QStringLiteral("复制CIP"), QStringLiteral("b415-copy-cip"));
    addTool(QStringLiteral("复制CSP"), QStringLiteral("b415-copy-csp"));
    addTool(QStringLiteral("复制寄存器"), QStringLiteral("b415-copy-regs"));
    addTool(QStringLiteral("跟入口"), QStringLiteral("b415-goto-entry"));
    addTool(QStringLiteral("跟模块基"), QStringLiteral("b415-goto-base"));
    addTool(QStringLiteral("页对齐"), QStringLiteral("b415-page"));
    addTool(QStringLiteral("16对齐"), QStringLiteral("b415-a16"));
    addTool(QStringLiteral("跟指针"), QStringLiteral("b415-ptr"));
    addTool(QStringLiteral("源折叠未接"), QStringLiteral("b415-src-fold-stub"));
    addTool(QStringLiteral("源diff未接"), QStringLiteral("b415-src-diff-stub"));
    addTool(QStringLiteral("源blame未接"), QStringLiteral("b415-src-blame-stub"));
    addTool(QStringLiteral("内联展开未接"), QStringLiteral("b415-src-inline-stub"));
    addTool(QStringLiteral("宏展开未接"), QStringLiteral("b415-src-macro-stub"));
    addTool(QStringLiteral("头文件树未接"), QStringLiteral("b415-src-include-stub"));
    addTool(QStringLiteral("编译库未接"), QStringLiteral("b415-src-build-stub"));
    addTool(QStringLiteral("远程源未接"), QStringLiteral("b415-src-remote-stub"));
    addTool(QStringLiteral("跟跳后退栈未接"), QStringLiteral("b415-nav-back-stub"));
    addTool(QStringLiteral("跟跳前进未接"), QStringLiteral("b415-nav-fwd-stub"));
    addTool(QStringLiteral("跟跳历史面板未接"), QStringLiteral("b415-nav-hist-stub"));
    addTool(QStringLiteral("Hex同步未接"), QStringLiteral("b415-hex-sync-stub"));
    addTool(QStringLiteral("Graph同步未接"), QStringLiteral("b415-graph-sync-stub"));
    addTool(QStringLiteral("栈同步未接"), QStringLiteral("b415-stack-sync-stub"));
    addTool(QStringLiteral("寄存器高亮未接"), QStringLiteral("b415-reg-hl-stub"));
    addTool(QStringLiteral("标志位面板未接"), QStringLiteral("b415-flag-hl-stub"));
    addTool(QStringLiteral("FPU面板未接"), QStringLiteral("b415-fpu-stub"));
    addTool(QStringLiteral("XMM面板未接"), QStringLiteral("b415-xmm-stub"));
    addTool(QStringLiteral("段寄存器面板未接"), QStringLiteral("b415-seg-stub"));
    addTool(QStringLiteral("调试提示条"), QStringLiteral("b415-dbg-hint"));
    addTool(QStringLiteral("句柄计数"), QStringLiteral("b415-h-count"));
    addTool(QStringLiteral("句柄类型未接"), QStringLiteral("b415-h-type-stub"));
    addTool(QStringLiteral("关句柄未接"), QStringLiteral("b415-h-close-stub"));
    addTool(QStringLiteral("句柄复制未接"), QStringLiteral("b415-h-dup-stub"));
    addTool(QStringLiteral("LDR-L1"), QStringLiteral("b415-ldr-l1"));
    addTool(QStringLiteral("真LDR未接"), QStringLiteral("b415-ldr-stub"));
    addTool(QStringLiteral("视图TID"), QStringLiteral("b415-teb-tid"));
    addTool(QStringLiteral("TEB未接"), QStringLiteral("b415-teb-stub"));
    addTool(QStringLiteral("跟PEB"), QStringLiteral("b415-peb-go"));
    addTool(QStringLiteral("复制PEB"), QStringLiteral("b415-peb-copy"));
    addTool(QStringLiteral("PEB信息"), QStringLiteral("b415-peb-info"));
    addTool(QStringLiteral("TCP表"), QStringLiteral("b415-tcp"));
    addTool(QStringLiteral("TCP数"), QStringLiteral("b415-tcp-n"));
    addTool(QStringLiteral("特权"), QStringLiteral("b415-priv"));
    addTool(QStringLiteral("特权数"), QStringLiteral("b415-priv-n"));
    addTool(QStringLiteral("反调试"), QStringLiteral("b415-anti"));
    addTool(QStringLiteral("表计数"), QStringLiteral("b415-tab-n"));
    addTool(QStringLiteral("全冻"), QStringLiteral("b415-tab-fz"));
    addTool(QStringLiteral("全解冻"), QStringLiteral("b415-tab-ufz"));
    addTool(QStringLiteral("导出表"), QStringLiteral("b415-tab-ex"));
    addTool(QStringLiteral("导出冻行"), QStringLiteral("b415-tab-exf"));
    addTool(QStringLiteral("刷新三列表"), QStringLiteral("b415-ref-3"));
    addTool(QStringLiteral("刷新模块"), QStringLiteral("b415-ref-mod"));
    addTool(QStringLiteral("刷新线程"), QStringLiteral("b415-ref-thr"));
    addTool(QStringLiteral("模块数"), QStringLiteral("b415-mod-n"));
    addTool(QStringLiteral("线程数"), QStringLiteral("b415-thr-n"));
    addTool(QStringLiteral("会话函数数"), QStringLiteral("b415-sess-fn"));
    addTool(QStringLiteral("会话xref边"), QStringLiteral("b415-sess-xr"));
    addTool(QStringLiteral("补丁日志"), QStringLiteral("b415-patch-log"));
    addTool(QStringLiteral("导出补丁日志"), QStringLiteral("b415-patch-ex"));
    addTool(QStringLiteral("句柄快照未接"), QStringLiteral("b415-h-snap-stub"));
    addTool(QStringLiteral("句柄泄漏未接"), QStringLiteral("b415-h-leak-stub"));
    addTool(QStringLiteral("UDP表未接"), QStringLiteral("b415-net-udp-stub"));
    addTool(QStringLiteral("监听表未接"), QStringLiteral("b415-net-listen-stub"));
    addTool(QStringLiteral("提权未接"), QStringLiteral("b415-priv-en-stub"));
    addTool(QStringLiteral("令牌未接"), QStringLiteral("b415-token-stub"));
    addTool(QStringLiteral("Job对象未接"), QStringLiteral("b415-job-stub"));
    addTool(QStringLiteral("环境块未接"), QStringLiteral("b415-env-stub"));
    addTool(QStringLiteral("命令行块未接"), QStringLiteral("b415-cmd-stub"));
    addTool(QStringLiteral("CWD未接"), QStringLiteral("b415-cwd-stub"));
    addTool(QStringLiteral("DLL注入观察未接"), QStringLiteral("b415-dll-inj-stub"));
    addTool(QStringLiteral("钩子枚举未接"), QStringLiteral("b415-hook-stub"));
    addTool(QStringLiteral("窗口枚举未接"), QStringLiteral("b415-win-stub"));
    addTool(QStringLiteral("GDI对象未接"), QStringLiteral("b415-gdi-stub"));
    addTool(QStringLiteral("堆枚举未接"), QStringLiteral("b415-heap-stub"));
    addTool(QStringLiteral("Fiber未接"), QStringLiteral("b415-fiber-stub"));
    addTool(QStringLiteral("批415索引"), QStringLiteral("b415-batch415-index"));
    addTool(QStringLiteral("批415手测摘要"), QStringLiteral("b415-help"));
    addTool(QStringLiteral("召回415"), QStringLiteral("b415-recall"));
    addTool(QStringLiteral("能力账本415"), QStringLiteral("b415-cap"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("bp-fail"), QStringLiteral("b665-bp-fail"));
    addTool(QStringLiteral("bp-ok"), QStringLiteral("b665-bp-ok"));
    addTool(QStringLiteral("bp-mix"), QStringLiteral("b665-bp-mix"));
    addTool(QStringLiteral("bp-edit"), QStringLiteral("b665-bp-edit"));
    addTool(QStringLiteral("bp-clear-fail"), QStringLiteral("b665-bp-clear-fail"));
    addTool(QStringLiteral("bp-reval"), QStringLiteral("b665-bp-reval"));
    addTool(QStringLiteral("bp-stats"), QStringLiteral("b665-bp-stats"));
    addTool(QStringLiteral("bp-copy-fail"), QStringLiteral("b665-bp-copy-fail"));
    addTool(QStringLiteral("bp-copy-ok"), QStringLiteral("b665-bp-copy-ok"));
    addTool(QStringLiteral("bp-soft1"), QStringLiteral("b665-bp-soft1"));
    addTool(QStringLiteral("bp-soft0"), QStringLiteral("b665-bp-soft0"));
    addTool(QStringLiteral("bp-soft-clear"), QStringLiteral("b665-bp-soft-clear"));
    addTool(QStringLiteral("bp-hw-conds"), QStringLiteral("b665-bp-hw-conds"));
    addTool(QStringLiteral("bp-soft-conds"), QStringLiteral("b665-bp-soft-conds"));
    addTool(QStringLiteral("bp-mem-conds"), QStringLiteral("b665-bp-mem-conds"));
    addTool(QStringLiteral("bp-export-conds"), QStringLiteral("b665-bp-export-conds"));
    addTool(QStringLiteral("bp-export-all"), QStringLiteral("b665-bp-export-all"));
    addTool(QStringLiteral("bp-count"), QStringLiteral("b665-bp-count"));
    addTool(QStringLiteral("bp-refresh"), QStringLiteral("b665-bp-refresh"));
    addTool(QStringLiteral("bp-toggle"), QStringLiteral("b665-bp-toggle"));
    addTool(QStringLiteral("bp-soft-here"), QStringLiteral("b665-bp-soft-here"));
    addTool(QStringLiteral("bp-hw-here"), QStringLiteral("b665-bp-hw-here"));
    addTool(QStringLiteral("bp-help"), QStringLiteral("b665-bp-help"));
    addTool(QStringLiteral("bp-red-stub"), QStringLiteral("b665-bp-red-stub"));
    addTool(QStringLiteral("bp-inline-stub"), QStringLiteral("b665-bp-inline-stub"));
    addTool(QStringLiteral("bp-import-stub"), QStringLiteral("b665-bp-import-stub"));
    addTool(QStringLiteral("bp-group-stub"), QStringLiteral("b665-bp-group-stub"));
    addTool(QStringLiteral("bp-disable-stub"), QStringLiteral("b665-bp-disable-stub"));
    addTool(QStringLiteral("bp-hit-stub"), QStringLiteral("b665-bp-hit-stub"));
    addTool(QStringLiteral("bp-log-stub"), QStringLiteral("b665-bp-log-stub"));
    addTool(QStringLiteral("bp-template"), QStringLiteral("b665-bp-template"));
    addTool(QStringLiteral("bp-eval"), QStringLiteral("b665-bp-eval"));
    addTool(QStringLiteral("bp-list"), QStringLiteral("b665-bp-list"));
    addTool(QStringLiteral("bp-conds-only"), QStringLiteral("b665-bp-conds-only"));
    addTool(QStringLiteral("bp-set-clip"), QStringLiteral("b665-bp-set-clip"));
    addTool(QStringLiteral("bp-clear-here"), QStringLiteral("b665-bp-clear-here"));
    addTool(QStringLiteral("bp-pass-stub"), QStringLiteral("b665-bp-pass-stub"));
    addTool(QStringLiteral("bp-ui-list-stub"), QStringLiteral("b665-bp-ui-list-stub"));
    addTool(QStringLiteral("bp-color-stub"), QStringLiteral("b665-bp-color-stub"));
    addTool(QStringLiteral("bp-sound-stub"), QStringLiteral("b665-bp-sound-stub"));
    addTool(QStringLiteral("bp-script-stub"), QStringLiteral("b665-bp-script-stub"));
    addTool(QStringLiteral("bp-remote-stub"), QStringLiteral("b665-bp-remote-stub"));
    addTool(QStringLiteral("bp-persist-stub"), QStringLiteral("b665-bp-persist-stub"));
    addTool(QStringLiteral("bp-share-stub"), QStringLiteral("b665-bp-share-stub"));
    addTool(QStringLiteral("bp-compare-stub"), QStringLiteral("b665-bp-compare-stub"));
    addTool(QStringLiteral("bp-watch-stub"), QStringLiteral("b665-bp-watch-stub"));
    addTool(QStringLiteral("bp-thread-stub"), QStringLiteral("b665-bp-thread-stub"));
    addTool(QStringLiteral("bp-module-stub"), QStringLiteral("b665-bp-module-stub"));
    addTool(QStringLiteral("bp-once-stub"), QStringLiteral("b665-bp-once-stub"));
    addTool(QStringLiteral("bp-memory-stub"), QStringLiteral("b665-bp-memory-stub"));
    addTool(QStringLiteral("tr-show"), QStringLiteral("b665-tr-show"));
    addTool(QStringLiteral("tr-count"), QStringLiteral("b665-tr-count"));
    addTool(QStringLiteral("tr-status"), QStringLiteral("b665-tr-status"));
    addTool(QStringLiteral("tr-start"), QStringLiteral("b665-tr-start"));
    addTool(QStringLiteral("tr-stop"), QStringLiteral("b665-tr-stop"));
    addTool(QStringLiteral("tr-toggle"), QStringLiteral("b665-tr-toggle"));
    addTool(QStringLiteral("tr-clear"), QStringLiteral("b665-tr-clear"));
    addTool(QStringLiteral("tr-clear-keep"), QStringLiteral("b665-tr-clear-keep"));
    addTool(QStringLiteral("tr-export"), QStringLiteral("b665-tr-export"));
    addTool(QStringLiteral("tr-export-mod"), QStringLiteral("b665-tr-export-mod"));
    addTool(QStringLiteral("tr-copy"), QStringLiteral("b665-tr-copy"));
    addTool(QStringLiteral("tr-copy-last"), QStringLiteral("b665-tr-copy-last"));
    addTool(QStringLiteral("tr-last"), QStringLiteral("b665-tr-last"));
    addTool(QStringLiteral("tr-head"), QStringLiteral("b665-tr-head"));
    addTool(QStringLiteral("tr-tail"), QStringLiteral("b665-tr-tail"));
    addTool(QStringLiteral("tr-strip"), QStringLiteral("b665-tr-strip"));
    addTool(QStringLiteral("tr-cip"), QStringLiteral("b665-tr-cip"));
    addTool(QStringLiteral("tr-instr"), QStringLiteral("b665-tr-instr"));
    addTool(QStringLiteral("tr-mod"), QStringLiteral("b665-tr-mod"));
    addTool(QStringLiteral("tr-filter"), QStringLiteral("b665-tr-filter"));
    addTool(QStringLiteral("tr-fmod"), QStringLiteral("b665-tr-fmod"));
    addTool(QStringLiteral("tr-freason"), QStringLiteral("b665-tr-freason"));
    addTool(QStringLiteral("tr-find-cip"), QStringLiteral("b665-tr-find-cip"));
    addTool(QStringLiteral("tr-sinstr"), QStringLiteral("b665-tr-sinstr"));
    addTool(QStringLiteral("tr-unique"), QStringLiteral("b665-tr-unique"));
    addTool(QStringLiteral("tr-regs-n"), QStringLiteral("b665-tr-regs-n"));
    addTool(QStringLiteral("tr-cols"), QStringLiteral("b665-tr-cols"));
    addTool(QStringLiteral("tr-cap"), QStringLiteral("b665-tr-cap"));
    addTool(QStringLiteral("tr-col-stub"), QStringLiteral("b665-tr-col-stub"));
    addTool(QStringLiteral("tr-diff-stub"), QStringLiteral("b665-tr-diff-stub"));
    addTool(QStringLiteral("tr-bm-stub"), QStringLiteral("b665-tr-bm-stub"));
    addTool(QStringLiteral("tr-graph-stub"), QStringLiteral("b665-tr-graph-stub"));
    addTool(QStringLiteral("tr-export-csv-stub"), QStringLiteral("b665-tr-export-csv-stub"));
    addTool(QStringLiteral("tr-filter-reg-stub"), QStringLiteral("b665-tr-filter-reg-stub"));
    addTool(QStringLiteral("tr-timeline-stub"), QStringLiteral("b665-tr-timeline-stub"));
    addTool(QStringLiteral("tr-heat-stub"), QStringLiteral("b665-tr-heat-stub"));
    addTool(QStringLiteral("tr-merge-stub"), QStringLiteral("b665-tr-merge-stub"));
    addTool(QStringLiteral("tr-live-stub"), QStringLiteral("b665-tr-live-stub"));
    addTool(QStringLiteral("tr-step-stub"), QStringLiteral("b665-tr-step-stub"));
    addTool(QStringLiteral("tr-annot-stub"), QStringLiteral("b665-tr-annot-stub"));
    addTool(QStringLiteral("tr-color-stub"), QStringLiteral("b665-tr-color-stub"));
    addTool(QStringLiteral("tr-sync-stub"), QStringLiteral("b665-tr-sync-stub"));
    addTool(QStringLiteral("tr-profile-stub"), QStringLiteral("b665-tr-profile-stub"));
    addTool(QStringLiteral("tr-call-stub"), QStringLiteral("b665-tr-call-stub"));
    addTool(QStringLiteral("tr-stack-stub"), QStringLiteral("b665-tr-stack-stub"));
    addTool(QStringLiteral("tr-mem-stub"), QStringLiteral("b665-tr-mem-stub"));
    addTool(QStringLiteral("tr-api-stub"), QStringLiteral("b665-tr-api-stub"));
    addTool(QStringLiteral("tr-except-stub"), QStringLiteral("b665-tr-except-stub"));
    addTool(QStringLiteral("tr-modload-stub"), QStringLiteral("b665-tr-modload-stub"));
    addTool(QStringLiteral("tr-thread-stub"), QStringLiteral("b665-tr-thread-stub"));
    addTool(QStringLiteral("sy-mods"), QStringLiteral("b665-sy-mods"));
    addTool(QStringLiteral("sy-mod-n"), QStringLiteral("b665-sy-mod-n"));
    addTool(QStringLiteral("sy-mod-f"), QStringLiteral("b665-sy-mod-f"));
    addTool(QStringLiteral("sy-bases"), QStringLiteral("b665-sy-bases"));
    addTool(QStringLiteral("sy-copy-mods"), QStringLiteral("b665-sy-copy-mods"));
    addTool(QStringLiteral("sy-ref"), QStringLiteral("b665-sy-ref"));
    addTool(QStringLiteral("sy-tree-d"), QStringLiteral("b665-sy-tree-d"));
    addTool(QStringLiteral("sy-tree-s"), QStringLiteral("b665-sy-tree-s"));
    addTool(QStringLiteral("sy-copy-tree"), QStringLiteral("b665-sy-copy-tree"));
    addTool(QStringLiteral("sy-ftree"), QStringLiteral("b665-sy-ftree"));
    addTool(QStringLiteral("sy-ex"), QStringLiteral("b665-sy-ex"));
    addTool(QStringLiteral("sy-ex-n"), QStringLiteral("b665-sy-ex-n"));
    addTool(QStringLiteral("sy-ex-page"), QStringLiteral("b665-sy-ex-page"));
    addTool(QStringLiteral("sy-ex-f"), QStringLiteral("b665-sy-ex-f"));
    addTool(QStringLiteral("sy-ex-head"), QStringLiteral("b665-sy-ex-head"));
    addTool(QStringLiteral("sy-ex-goto"), QStringLiteral("b665-sy-ex-goto"));
    addTool(QStringLiteral("sy-eat-n"), QStringLiteral("b665-sy-eat-n"));
    addTool(QStringLiteral("sy-eat0"), QStringLiteral("b665-sy-eat0"));
    addTool(QStringLiteral("sy-base"), QStringLiteral("b665-sy-base"));
    addTool(QStringLiteral("sy-rva"), QStringLiteral("b665-sy-rva"));
    addTool(QStringLiteral("sy-imp"), QStringLiteral("b665-sy-imp"));
    addTool(QStringLiteral("sy-iat-n"), QStringLiteral("b665-sy-iat-n"));
    addTool(QStringLiteral("sy-iat-i"), QStringLiteral("b665-sy-iat-i"));
    addTool(QStringLiteral("sy-sec"), QStringLiteral("b665-sy-sec"));
    addTool(QStringLiteral("sy-entry"), QStringLiteral("b665-sy-entry"));
    addTool(QStringLiteral("sy-tls"), QStringLiteral("b665-sy-tls"));
    addTool(QStringLiteral("sy-reloc"), QStringLiteral("b665-sy-reloc"));
    addTool(QStringLiteral("sy-pe"), QStringLiteral("b665-sy-pe"));
    addTool(QStringLiteral("sy-qtree-stub"), QStringLiteral("b665-sy-qtree-stub"));
    addTool(QStringLiteral("sy-exp-stub"), QStringLiteral("b665-sy-exp-stub"));
    addTool(QStringLiteral("sy-search-stub"), QStringLiteral("b665-sy-search-stub"));
    addTool(QStringLiteral("sy-demangle-stub"), QStringLiteral("b665-sy-demangle-stub"));
    addTool(QStringLiteral("sy-pdb-stub"), QStringLiteral("b665-sy-pdb-stub"));
    addTool(QStringLiteral("sy-type-stub"), QStringLiteral("b665-sy-type-stub"));
    addTool(QStringLiteral("sy-vtable-stub"), QStringLiteral("b665-sy-vtable-stub"));
    addTool(QStringLiteral("sy-string-stub"), QStringLiteral("b665-sy-string-stub"));
    addTool(QStringLiteral("sy-xref-stub"), QStringLiteral("b665-sy-xref-stub"));
    addTool(QStringLiteral("sy-fav-stub"), QStringLiteral("b665-sy-fav-stub"));
    addTool(QStringLiteral("sy-diff-stub"), QStringLiteral("b665-sy-diff-stub"));
    addTool(QStringLiteral("sy-map-stub"), QStringLiteral("b665-sy-map-stub"));
    addTool(QStringLiteral("sy-lib-stub"), QStringLiteral("b665-sy-lib-stub"));
    addTool(QStringLiteral("sy-delay-stub"), QStringLiteral("b665-sy-delay-stub"));
    addTool(QStringLiteral("sy-bound-stub"), QStringLiteral("b665-sy-bound-stub"));
    addTool(QStringLiteral("sy-fwd-stub"), QStringLiteral("b665-sy-fwd-stub"));
    addTool(QStringLiteral("sy-ord-stub"), QStringLiteral("b665-sy-ord-stub"));
    addTool(QStringLiteral("sy-rich-stub"), QStringLiteral("b665-sy-rich-stub"));
    addTool(QStringLiteral("sy-icon-stub"), QStringLiteral("b665-sy-icon-stub"));
    addTool(QStringLiteral("sy-drag-stub"), QStringLiteral("b665-sy-drag-stub"));
    addTool(QStringLiteral("sy-multi-stub"), QStringLiteral("b665-sy-multi-stub"));
    addTool(QStringLiteral("sy-watch-stub"), QStringLiteral("b665-sy-watch-stub"));
    addTool(QStringLiteral("src-panel"), QStringLiteral("b665-src-panel"));
    addTool(QStringLiteral("src-hint"), QStringLiteral("b665-src-hint"));
    addTool(QStringLiteral("src-follow"), QStringLiteral("b665-src-follow"));
    addTool(QStringLiteral("src-sync"), QStringLiteral("b665-src-sync"));
    addTool(QStringLiteral("src-copy"), QStringLiteral("b665-src-copy"));
    addTool(QStringLiteral("src-ccip"), QStringLiteral("b665-src-ccip"));
    addTool(QStringLiteral("src-status"), QStringLiteral("b665-src-status"));
    addTool(QStringLiteral("src-path"), QStringLiteral("b665-src-path"));
    addTool(QStringLiteral("src-empty"), QStringLiteral("b665-src-empty"));
    addTool(QStringLiteral("src-ref"), QStringLiteral("b665-src-ref"));
    addTool(QStringLiteral("pdb-stub"), QStringLiteral("b665-pdb-stub"));
    addTool(QStringLiteral("pdb-path-stub"), QStringLiteral("b665-pdb-path-stub"));
    addTool(QStringLiteral("src-split-stub"), QStringLiteral("b665-src-split-stub"));
    addTool(QStringLiteral("src-line-stub"), QStringLiteral("b665-src-line-stub"));
    addTool(QStringLiteral("src-open-stub"), QStringLiteral("b665-src-open-stub"));
    addTool(QStringLiteral("src-lang-stub"), QStringLiteral("b665-src-lang-stub"));
    addTool(QStringLiteral("src-bm-stub"), QStringLiteral("b665-src-bm-stub"));
    addTool(QStringLiteral("src-search-stub"), QStringLiteral("b665-src-search-stub"));
    addTool(QStringLiteral("src-hist-stub"), QStringLiteral("b665-src-hist-stub"));
    addTool(QStringLiteral("src-theme-stub"), QStringLiteral("b665-src-theme-stub"));
    addTool(QStringLiteral("dis-n"), QStringLiteral("b665-dis-n"));
    addTool(QStringLiteral("copy-tip"), QStringLiteral("b665-copy-tip"));
    addTool(QStringLiteral("copy-cip"), QStringLiteral("b665-copy-cip"));
    addTool(QStringLiteral("copy-csp"), QStringLiteral("b665-copy-csp"));
    addTool(QStringLiteral("copy-regs"), QStringLiteral("b665-copy-regs"));
    addTool(QStringLiteral("goto-entry"), QStringLiteral("b665-goto-entry"));
    addTool(QStringLiteral("goto-base"), QStringLiteral("b665-goto-base"));
    addTool(QStringLiteral("page"), QStringLiteral("b665-page"));
    addTool(QStringLiteral("a16"), QStringLiteral("b665-a16"));
    addTool(QStringLiteral("ptr"), QStringLiteral("b665-ptr"));
    addTool(QStringLiteral("src-fold-stub"), QStringLiteral("b665-src-fold-stub"));
    addTool(QStringLiteral("src-diff-stub"), QStringLiteral("b665-src-diff-stub"));
    addTool(QStringLiteral("src-blame-stub"), QStringLiteral("b665-src-blame-stub"));
    addTool(QStringLiteral("src-inline-stub"), QStringLiteral("b665-src-inline-stub"));
    addTool(QStringLiteral("src-macro-stub"), QStringLiteral("b665-src-macro-stub"));
    addTool(QStringLiteral("src-include-stub"), QStringLiteral("b665-src-include-stub"));
    addTool(QStringLiteral("src-build-stub"), QStringLiteral("b665-src-build-stub"));
    addTool(QStringLiteral("src-remote-stub"), QStringLiteral("b665-src-remote-stub"));
    addTool(QStringLiteral("nav-back-stub"), QStringLiteral("b665-nav-back-stub"));
    addTool(QStringLiteral("nav-fwd-stub"), QStringLiteral("b665-nav-fwd-stub"));
    addTool(QStringLiteral("nav-hist-stub"), QStringLiteral("b665-nav-hist-stub"));
    addTool(QStringLiteral("hex-sync-stub"), QStringLiteral("b665-hex-sync-stub"));
    addTool(QStringLiteral("graph-sync-stub"), QStringLiteral("b665-graph-sync-stub"));
    addTool(QStringLiteral("stack-sync-stub"), QStringLiteral("b665-stack-sync-stub"));
    addTool(QStringLiteral("reg-hl-stub"), QStringLiteral("b665-reg-hl-stub"));
    addTool(QStringLiteral("flag-hl-stub"), QStringLiteral("b665-flag-hl-stub"));
    addTool(QStringLiteral("fpu-stub"), QStringLiteral("b665-fpu-stub"));
    addTool(QStringLiteral("xmm-stub"), QStringLiteral("b665-xmm-stub"));
    addTool(QStringLiteral("seg-stub"), QStringLiteral("b665-seg-stub"));
    addTool(QStringLiteral("dbg-hint"), QStringLiteral("b665-dbg-hint"));
    addTool(QStringLiteral("h-count"), QStringLiteral("b665-h-count"));
    addTool(QStringLiteral("h-type-stub"), QStringLiteral("b665-h-type-stub"));
    addTool(QStringLiteral("h-close-stub"), QStringLiteral("b665-h-close-stub"));
    addTool(QStringLiteral("h-dup-stub"), QStringLiteral("b665-h-dup-stub"));
    addTool(QStringLiteral("ldr-l1"), QStringLiteral("b665-ldr-l1"));
    addTool(QStringLiteral("ldr-stub"), QStringLiteral("b665-ldr-stub"));
    addTool(QStringLiteral("teb-tid"), QStringLiteral("b665-teb-tid"));
    addTool(QStringLiteral("teb-stub"), QStringLiteral("b665-teb-stub"));
    addTool(QStringLiteral("peb-go"), QStringLiteral("b665-peb-go"));
    addTool(QStringLiteral("peb-copy"), QStringLiteral("b665-peb-copy"));
    addTool(QStringLiteral("peb-info"), QStringLiteral("b665-peb-info"));
    addTool(QStringLiteral("tcp"), QStringLiteral("b665-tcp"));
    addTool(QStringLiteral("tcp-n"), QStringLiteral("b665-tcp-n"));
    addTool(QStringLiteral("priv"), QStringLiteral("b665-priv"));
    addTool(QStringLiteral("priv-n"), QStringLiteral("b665-priv-n"));
    addTool(QStringLiteral("anti"), QStringLiteral("b665-anti"));
    addTool(QStringLiteral("tab-n"), QStringLiteral("b665-tab-n"));
    addTool(QStringLiteral("tab-fz"), QStringLiteral("b665-tab-fz"));
    addTool(QStringLiteral("tab-ufz"), QStringLiteral("b665-tab-ufz"));
    addTool(QStringLiteral("tab-ex"), QStringLiteral("b665-tab-ex"));
    addTool(QStringLiteral("tab-exf"), QStringLiteral("b665-tab-exf"));
    addTool(QStringLiteral("ref-3"), QStringLiteral("b665-ref-3"));
    addTool(QStringLiteral("ref-mod"), QStringLiteral("b665-ref-mod"));
    addTool(QStringLiteral("ref-thr"), QStringLiteral("b665-ref-thr"));
    addTool(QStringLiteral("mod-n"), QStringLiteral("b665-mod-n"));
    addTool(QStringLiteral("thr-n"), QStringLiteral("b665-thr-n"));
    addTool(QStringLiteral("sess-fn"), QStringLiteral("b665-sess-fn"));
    addTool(QStringLiteral("sess-xr"), QStringLiteral("b665-sess-xr"));
    addTool(QStringLiteral("patch-log"), QStringLiteral("b665-patch-log"));
    addTool(QStringLiteral("patch-ex"), QStringLiteral("b665-patch-ex"));
    addTool(QStringLiteral("h-snap-stub"), QStringLiteral("b665-h-snap-stub"));
    addTool(QStringLiteral("h-leak-stub"), QStringLiteral("b665-h-leak-stub"));
    addTool(QStringLiteral("net-udp-stub"), QStringLiteral("b665-net-udp-stub"));
    addTool(QStringLiteral("net-listen-stub"), QStringLiteral("b665-net-listen-stub"));
    addTool(QStringLiteral("priv-en-stub"), QStringLiteral("b665-priv-en-stub"));
    addTool(QStringLiteral("token-stub"), QStringLiteral("b665-token-stub"));
    addTool(QStringLiteral("job-stub"), QStringLiteral("b665-job-stub"));
    addTool(QStringLiteral("env-stub"), QStringLiteral("b665-env-stub"));
    addTool(QStringLiteral("cmd-stub"), QStringLiteral("b665-cmd-stub"));
    addTool(QStringLiteral("cwd-stub"), QStringLiteral("b665-cwd-stub"));
    addTool(QStringLiteral("dll-inj-stub"), QStringLiteral("b665-dll-inj-stub"));
    addTool(QStringLiteral("hook-stub"), QStringLiteral("b665-hook-stub"));
    addTool(QStringLiteral("win-stub"), QStringLiteral("b665-win-stub"));
    addTool(QStringLiteral("gdi-stub"), QStringLiteral("b665-gdi-stub"));
    addTool(QStringLiteral("heap-stub"), QStringLiteral("b665-heap-stub"));
    addTool(QStringLiteral("fiber-stub"), QStringLiteral("b665-fiber-stub"));
    addTool(QStringLiteral("批665索引"), QStringLiteral("b665-batch665-index"));
    addTool(QStringLiteral("批665手测摘要"), QStringLiteral("b665-help"));
    addTool(QStringLiteral("召回665"), QStringLiteral("b665-recall"));
    addTool(QStringLiteral("能力账本665"), QStringLiteral("b665-cap"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("bp-fail"), QStringLiteral("b1015-bp-fail"));
    addTool(QStringLiteral("bp-ok"), QStringLiteral("b1015-bp-ok"));
    addTool(QStringLiteral("bp-mix"), QStringLiteral("b1015-bp-mix"));
    addTool(QStringLiteral("bp-edit"), QStringLiteral("b1015-bp-edit"));
    addTool(QStringLiteral("bp-clear-fail"), QStringLiteral("b1015-bp-clear-fail"));
    addTool(QStringLiteral("bp-reval"), QStringLiteral("b1015-bp-reval"));
    addTool(QStringLiteral("bp-stats"), QStringLiteral("b1015-bp-stats"));
    addTool(QStringLiteral("bp-copy-fail"), QStringLiteral("b1015-bp-copy-fail"));
    addTool(QStringLiteral("bp-copy-ok"), QStringLiteral("b1015-bp-copy-ok"));
    addTool(QStringLiteral("bp-soft1"), QStringLiteral("b1015-bp-soft1"));
    addTool(QStringLiteral("bp-soft0"), QStringLiteral("b1015-bp-soft0"));
    addTool(QStringLiteral("bp-soft-clear"), QStringLiteral("b1015-bp-soft-clear"));
    addTool(QStringLiteral("bp-hw-conds"), QStringLiteral("b1015-bp-hw-conds"));
    addTool(QStringLiteral("bp-soft-conds"), QStringLiteral("b1015-bp-soft-conds"));
    addTool(QStringLiteral("bp-mem-conds"), QStringLiteral("b1015-bp-mem-conds"));
    addTool(QStringLiteral("bp-export-conds"), QStringLiteral("b1015-bp-export-conds"));
    addTool(QStringLiteral("bp-export-all"), QStringLiteral("b1015-bp-export-all"));
    addTool(QStringLiteral("bp-count"), QStringLiteral("b1015-bp-count"));
    addTool(QStringLiteral("bp-refresh"), QStringLiteral("b1015-bp-refresh"));
    addTool(QStringLiteral("bp-toggle"), QStringLiteral("b1015-bp-toggle"));
    addTool(QStringLiteral("bp-soft-here"), QStringLiteral("b1015-bp-soft-here"));
    addTool(QStringLiteral("bp-hw-here"), QStringLiteral("b1015-bp-hw-here"));
    addTool(QStringLiteral("bp-help"), QStringLiteral("b1015-bp-help"));
    addTool(QStringLiteral("bp-red-stub"), QStringLiteral("b1015-bp-red-stub"));
    addTool(QStringLiteral("bp-inline-stub"), QStringLiteral("b1015-bp-inline-stub"));
    addTool(QStringLiteral("bp-import-stub"), QStringLiteral("b1015-bp-import-stub"));
    addTool(QStringLiteral("bp-group-stub"), QStringLiteral("b1015-bp-group-stub"));
    addTool(QStringLiteral("bp-disable-stub"), QStringLiteral("b1015-bp-disable-stub"));
    addTool(QStringLiteral("bp-hit-stub"), QStringLiteral("b1015-bp-hit-stub"));
    addTool(QStringLiteral("bp-log-stub"), QStringLiteral("b1015-bp-log-stub"));
    addTool(QStringLiteral("bp-template"), QStringLiteral("b1015-bp-template"));
    addTool(QStringLiteral("bp-eval"), QStringLiteral("b1015-bp-eval"));
    addTool(QStringLiteral("bp-list"), QStringLiteral("b1015-bp-list"));
    addTool(QStringLiteral("bp-conds-only"), QStringLiteral("b1015-bp-conds-only"));
    addTool(QStringLiteral("bp-set-clip"), QStringLiteral("b1015-bp-set-clip"));
    addTool(QStringLiteral("bp-clear-here"), QStringLiteral("b1015-bp-clear-here"));
    addTool(QStringLiteral("bp-pass-stub"), QStringLiteral("b1015-bp-pass-stub"));
    addTool(QStringLiteral("bp-ui-list-stub"), QStringLiteral("b1015-bp-ui-list-stub"));
    addTool(QStringLiteral("bp-color-stub"), QStringLiteral("b1015-bp-color-stub"));
    addTool(QStringLiteral("bp-sound-stub"), QStringLiteral("b1015-bp-sound-stub"));
    addTool(QStringLiteral("bp-script-stub"), QStringLiteral("b1015-bp-script-stub"));
    addTool(QStringLiteral("bp-remote-stub"), QStringLiteral("b1015-bp-remote-stub"));
    addTool(QStringLiteral("bp-persist-stub"), QStringLiteral("b1015-bp-persist-stub"));
    addTool(QStringLiteral("bp-share-stub"), QStringLiteral("b1015-bp-share-stub"));
    addTool(QStringLiteral("bp-compare-stub"), QStringLiteral("b1015-bp-compare-stub"));
    addTool(QStringLiteral("bp-watch-stub"), QStringLiteral("b1015-bp-watch-stub"));
    addTool(QStringLiteral("bp-thread-stub"), QStringLiteral("b1015-bp-thread-stub"));
    addTool(QStringLiteral("bp-module-stub"), QStringLiteral("b1015-bp-module-stub"));
    addTool(QStringLiteral("bp-once-stub"), QStringLiteral("b1015-bp-once-stub"));
    addTool(QStringLiteral("bp-memory-stub"), QStringLiteral("b1015-bp-memory-stub"));
    addTool(QStringLiteral("tr-show"), QStringLiteral("b1015-tr-show"));
    addTool(QStringLiteral("tr-count"), QStringLiteral("b1015-tr-count"));
    addTool(QStringLiteral("tr-status"), QStringLiteral("b1015-tr-status"));
    addTool(QStringLiteral("tr-start"), QStringLiteral("b1015-tr-start"));
    addTool(QStringLiteral("tr-stop"), QStringLiteral("b1015-tr-stop"));
    addTool(QStringLiteral("tr-toggle"), QStringLiteral("b1015-tr-toggle"));
    addTool(QStringLiteral("tr-clear"), QStringLiteral("b1015-tr-clear"));
    addTool(QStringLiteral("tr-clear-keep"), QStringLiteral("b1015-tr-clear-keep"));
    addTool(QStringLiteral("tr-export"), QStringLiteral("b1015-tr-export"));
    addTool(QStringLiteral("tr-export-mod"), QStringLiteral("b1015-tr-export-mod"));
    addTool(QStringLiteral("tr-copy"), QStringLiteral("b1015-tr-copy"));
    addTool(QStringLiteral("tr-copy-last"), QStringLiteral("b1015-tr-copy-last"));
    addTool(QStringLiteral("tr-last"), QStringLiteral("b1015-tr-last"));
    addTool(QStringLiteral("tr-head"), QStringLiteral("b1015-tr-head"));
    addTool(QStringLiteral("tr-tail"), QStringLiteral("b1015-tr-tail"));
    addTool(QStringLiteral("tr-strip"), QStringLiteral("b1015-tr-strip"));
    addTool(QStringLiteral("tr-cip"), QStringLiteral("b1015-tr-cip"));
    addTool(QStringLiteral("tr-instr"), QStringLiteral("b1015-tr-instr"));
    addTool(QStringLiteral("tr-mod"), QStringLiteral("b1015-tr-mod"));
    addTool(QStringLiteral("tr-filter"), QStringLiteral("b1015-tr-filter"));
    addTool(QStringLiteral("tr-fmod"), QStringLiteral("b1015-tr-fmod"));
    addTool(QStringLiteral("tr-freason"), QStringLiteral("b1015-tr-freason"));
    addTool(QStringLiteral("tr-find-cip"), QStringLiteral("b1015-tr-find-cip"));
    addTool(QStringLiteral("tr-sinstr"), QStringLiteral("b1015-tr-sinstr"));
    addTool(QStringLiteral("tr-unique"), QStringLiteral("b1015-tr-unique"));
    addTool(QStringLiteral("tr-regs-n"), QStringLiteral("b1015-tr-regs-n"));
    addTool(QStringLiteral("tr-cols"), QStringLiteral("b1015-tr-cols"));
    addTool(QStringLiteral("tr-cap"), QStringLiteral("b1015-tr-cap"));
    addTool(QStringLiteral("tr-col-stub"), QStringLiteral("b1015-tr-col-stub"));
    addTool(QStringLiteral("tr-diff-stub"), QStringLiteral("b1015-tr-diff-stub"));
    addTool(QStringLiteral("tr-bm-stub"), QStringLiteral("b1015-tr-bm-stub"));
    addTool(QStringLiteral("tr-graph-stub"), QStringLiteral("b1015-tr-graph-stub"));
    addTool(QStringLiteral("tr-export-csv-stub"), QStringLiteral("b1015-tr-export-csv-stub"));
    addTool(QStringLiteral("tr-filter-reg-stub"), QStringLiteral("b1015-tr-filter-reg-stub"));
    addTool(QStringLiteral("tr-timeline-stub"), QStringLiteral("b1015-tr-timeline-stub"));
    addTool(QStringLiteral("tr-heat-stub"), QStringLiteral("b1015-tr-heat-stub"));
    addTool(QStringLiteral("tr-merge-stub"), QStringLiteral("b1015-tr-merge-stub"));
    addTool(QStringLiteral("tr-live-stub"), QStringLiteral("b1015-tr-live-stub"));
    addTool(QStringLiteral("tr-step-stub"), QStringLiteral("b1015-tr-step-stub"));
    addTool(QStringLiteral("tr-annot-stub"), QStringLiteral("b1015-tr-annot-stub"));
    addTool(QStringLiteral("tr-color-stub"), QStringLiteral("b1015-tr-color-stub"));
    addTool(QStringLiteral("tr-sync-stub"), QStringLiteral("b1015-tr-sync-stub"));
    addTool(QStringLiteral("tr-profile-stub"), QStringLiteral("b1015-tr-profile-stub"));
    addTool(QStringLiteral("tr-call-stub"), QStringLiteral("b1015-tr-call-stub"));
    addTool(QStringLiteral("tr-stack-stub"), QStringLiteral("b1015-tr-stack-stub"));
    addTool(QStringLiteral("tr-mem-stub"), QStringLiteral("b1015-tr-mem-stub"));
    addTool(QStringLiteral("tr-api-stub"), QStringLiteral("b1015-tr-api-stub"));
    addTool(QStringLiteral("tr-except-stub"), QStringLiteral("b1015-tr-except-stub"));
    addTool(QStringLiteral("tr-modload-stub"), QStringLiteral("b1015-tr-modload-stub"));
    addTool(QStringLiteral("tr-thread-stub"), QStringLiteral("b1015-tr-thread-stub"));
    addTool(QStringLiteral("sy-mods"), QStringLiteral("b1015-sy-mods"));
    addTool(QStringLiteral("sy-mod-n"), QStringLiteral("b1015-sy-mod-n"));
    addTool(QStringLiteral("sy-mod-f"), QStringLiteral("b1015-sy-mod-f"));
    addTool(QStringLiteral("sy-bases"), QStringLiteral("b1015-sy-bases"));
    addTool(QStringLiteral("sy-copy-mods"), QStringLiteral("b1015-sy-copy-mods"));
    addTool(QStringLiteral("sy-ref"), QStringLiteral("b1015-sy-ref"));
    addTool(QStringLiteral("sy-tree-d"), QStringLiteral("b1015-sy-tree-d"));
    addTool(QStringLiteral("sy-tree-s"), QStringLiteral("b1015-sy-tree-s"));
    addTool(QStringLiteral("sy-copy-tree"), QStringLiteral("b1015-sy-copy-tree"));
    addTool(QStringLiteral("sy-ftree"), QStringLiteral("b1015-sy-ftree"));
    addTool(QStringLiteral("sy-ex"), QStringLiteral("b1015-sy-ex"));
    addTool(QStringLiteral("sy-ex-n"), QStringLiteral("b1015-sy-ex-n"));
    addTool(QStringLiteral("sy-ex-page"), QStringLiteral("b1015-sy-ex-page"));
    addTool(QStringLiteral("sy-ex-f"), QStringLiteral("b1015-sy-ex-f"));
    addTool(QStringLiteral("sy-ex-head"), QStringLiteral("b1015-sy-ex-head"));
    addTool(QStringLiteral("sy-ex-goto"), QStringLiteral("b1015-sy-ex-goto"));
    addTool(QStringLiteral("sy-eat-n"), QStringLiteral("b1015-sy-eat-n"));
    addTool(QStringLiteral("sy-eat0"), QStringLiteral("b1015-sy-eat0"));
    addTool(QStringLiteral("sy-base"), QStringLiteral("b1015-sy-base"));
    addTool(QStringLiteral("sy-rva"), QStringLiteral("b1015-sy-rva"));
    addTool(QStringLiteral("sy-imp"), QStringLiteral("b1015-sy-imp"));
    addTool(QStringLiteral("sy-iat-n"), QStringLiteral("b1015-sy-iat-n"));
    addTool(QStringLiteral("sy-iat-i"), QStringLiteral("b1015-sy-iat-i"));
    addTool(QStringLiteral("sy-sec"), QStringLiteral("b1015-sy-sec"));
    addTool(QStringLiteral("sy-entry"), QStringLiteral("b1015-sy-entry"));
    addTool(QStringLiteral("sy-tls"), QStringLiteral("b1015-sy-tls"));
    addTool(QStringLiteral("sy-reloc"), QStringLiteral("b1015-sy-reloc"));
    addTool(QStringLiteral("sy-pe"), QStringLiteral("b1015-sy-pe"));
    addTool(QStringLiteral("sy-qtree-stub"), QStringLiteral("b1015-sy-qtree-stub"));
    addTool(QStringLiteral("sy-exp-stub"), QStringLiteral("b1015-sy-exp-stub"));
    addTool(QStringLiteral("sy-search-stub"), QStringLiteral("b1015-sy-search-stub"));
    addTool(QStringLiteral("sy-demangle-stub"), QStringLiteral("b1015-sy-demangle-stub"));
    addTool(QStringLiteral("sy-pdb-stub"), QStringLiteral("b1015-sy-pdb-stub"));
    addTool(QStringLiteral("sy-type-stub"), QStringLiteral("b1015-sy-type-stub"));
    addTool(QStringLiteral("sy-vtable-stub"), QStringLiteral("b1015-sy-vtable-stub"));
    addTool(QStringLiteral("sy-string-stub"), QStringLiteral("b1015-sy-string-stub"));
    addTool(QStringLiteral("sy-xref-stub"), QStringLiteral("b1015-sy-xref-stub"));
    addTool(QStringLiteral("sy-fav-stub"), QStringLiteral("b1015-sy-fav-stub"));
    addTool(QStringLiteral("sy-diff-stub"), QStringLiteral("b1015-sy-diff-stub"));
    addTool(QStringLiteral("sy-map-stub"), QStringLiteral("b1015-sy-map-stub"));
    addTool(QStringLiteral("sy-lib-stub"), QStringLiteral("b1015-sy-lib-stub"));
    addTool(QStringLiteral("sy-delay-stub"), QStringLiteral("b1015-sy-delay-stub"));
    addTool(QStringLiteral("sy-bound-stub"), QStringLiteral("b1015-sy-bound-stub"));
    addTool(QStringLiteral("sy-fwd-stub"), QStringLiteral("b1015-sy-fwd-stub"));
    addTool(QStringLiteral("sy-ord-stub"), QStringLiteral("b1015-sy-ord-stub"));
    addTool(QStringLiteral("sy-rich-stub"), QStringLiteral("b1015-sy-rich-stub"));
    addTool(QStringLiteral("sy-icon-stub"), QStringLiteral("b1015-sy-icon-stub"));
    addTool(QStringLiteral("sy-drag-stub"), QStringLiteral("b1015-sy-drag-stub"));
    addTool(QStringLiteral("sy-multi-stub"), QStringLiteral("b1015-sy-multi-stub"));
    addTool(QStringLiteral("sy-watch-stub"), QStringLiteral("b1015-sy-watch-stub"));
    addTool(QStringLiteral("src-panel"), QStringLiteral("b1015-src-panel"));
    addTool(QStringLiteral("src-hint"), QStringLiteral("b1015-src-hint"));
    addTool(QStringLiteral("src-follow"), QStringLiteral("b1015-src-follow"));
    addTool(QStringLiteral("src-sync"), QStringLiteral("b1015-src-sync"));
    addTool(QStringLiteral("src-copy"), QStringLiteral("b1015-src-copy"));
    addTool(QStringLiteral("src-ccip"), QStringLiteral("b1015-src-ccip"));
    addTool(QStringLiteral("src-status"), QStringLiteral("b1015-src-status"));
    addTool(QStringLiteral("src-path"), QStringLiteral("b1015-src-path"));
    addTool(QStringLiteral("src-empty"), QStringLiteral("b1015-src-empty"));
    addTool(QStringLiteral("src-ref"), QStringLiteral("b1015-src-ref"));
    addTool(QStringLiteral("pdb-stub"), QStringLiteral("b1015-pdb-stub"));
    addTool(QStringLiteral("pdb-path-stub"), QStringLiteral("b1015-pdb-path-stub"));
    addTool(QStringLiteral("src-split-stub"), QStringLiteral("b1015-src-split-stub"));
    addTool(QStringLiteral("src-line-stub"), QStringLiteral("b1015-src-line-stub"));
    addTool(QStringLiteral("src-open-stub"), QStringLiteral("b1015-src-open-stub"));
    addTool(QStringLiteral("src-lang-stub"), QStringLiteral("b1015-src-lang-stub"));
    addTool(QStringLiteral("src-bm-stub"), QStringLiteral("b1015-src-bm-stub"));
    addTool(QStringLiteral("src-search-stub"), QStringLiteral("b1015-src-search-stub"));
    addTool(QStringLiteral("src-hist-stub"), QStringLiteral("b1015-src-hist-stub"));
    addTool(QStringLiteral("src-theme-stub"), QStringLiteral("b1015-src-theme-stub"));
    addTool(QStringLiteral("dis-n"), QStringLiteral("b1015-dis-n"));
    addTool(QStringLiteral("copy-tip"), QStringLiteral("b1015-copy-tip"));
    addTool(QStringLiteral("copy-cip"), QStringLiteral("b1015-copy-cip"));
    addTool(QStringLiteral("copy-csp"), QStringLiteral("b1015-copy-csp"));
    addTool(QStringLiteral("copy-regs"), QStringLiteral("b1015-copy-regs"));
    addTool(QStringLiteral("goto-entry"), QStringLiteral("b1015-goto-entry"));
    addTool(QStringLiteral("goto-base"), QStringLiteral("b1015-goto-base"));
    addTool(QStringLiteral("page"), QStringLiteral("b1015-page"));
    addTool(QStringLiteral("a16"), QStringLiteral("b1015-a16"));
    addTool(QStringLiteral("ptr"), QStringLiteral("b1015-ptr"));
    addTool(QStringLiteral("src-fold-stub"), QStringLiteral("b1015-src-fold-stub"));
    addTool(QStringLiteral("src-diff-stub"), QStringLiteral("b1015-src-diff-stub"));
    addTool(QStringLiteral("src-blame-stub"), QStringLiteral("b1015-src-blame-stub"));
    addTool(QStringLiteral("src-inline-stub"), QStringLiteral("b1015-src-inline-stub"));
    addTool(QStringLiteral("src-macro-stub"), QStringLiteral("b1015-src-macro-stub"));
    addTool(QStringLiteral("src-include-stub"), QStringLiteral("b1015-src-include-stub"));
    addTool(QStringLiteral("src-build-stub"), QStringLiteral("b1015-src-build-stub"));
    addTool(QStringLiteral("src-remote-stub"), QStringLiteral("b1015-src-remote-stub"));
    addTool(QStringLiteral("nav-back-stub"), QStringLiteral("b1015-nav-back-stub"));
    addTool(QStringLiteral("nav-fwd-stub"), QStringLiteral("b1015-nav-fwd-stub"));
    addTool(QStringLiteral("nav-hist-stub"), QStringLiteral("b1015-nav-hist-stub"));
    addTool(QStringLiteral("hex-sync-stub"), QStringLiteral("b1015-hex-sync-stub"));
    addTool(QStringLiteral("graph-sync-stub"), QStringLiteral("b1015-graph-sync-stub"));
    addTool(QStringLiteral("stack-sync-stub"), QStringLiteral("b1015-stack-sync-stub"));
    addTool(QStringLiteral("reg-hl-stub"), QStringLiteral("b1015-reg-hl-stub"));
    addTool(QStringLiteral("flag-hl-stub"), QStringLiteral("b1015-flag-hl-stub"));
    addTool(QStringLiteral("fpu-stub"), QStringLiteral("b1015-fpu-stub"));
    addTool(QStringLiteral("xmm-stub"), QStringLiteral("b1015-xmm-stub"));
    addTool(QStringLiteral("seg-stub"), QStringLiteral("b1015-seg-stub"));
    addTool(QStringLiteral("dbg-hint"), QStringLiteral("b1015-dbg-hint"));
    addTool(QStringLiteral("h-count"), QStringLiteral("b1015-h-count"));
    addTool(QStringLiteral("h-type-stub"), QStringLiteral("b1015-h-type-stub"));
    addTool(QStringLiteral("h-close-stub"), QStringLiteral("b1015-h-close-stub"));
    addTool(QStringLiteral("h-dup-stub"), QStringLiteral("b1015-h-dup-stub"));
    addTool(QStringLiteral("ldr-l1"), QStringLiteral("b1015-ldr-l1"));
    addTool(QStringLiteral("ldr-stub"), QStringLiteral("b1015-ldr-stub"));
    addTool(QStringLiteral("teb-tid"), QStringLiteral("b1015-teb-tid"));
    addTool(QStringLiteral("teb-stub"), QStringLiteral("b1015-teb-stub"));
    addTool(QStringLiteral("peb-go"), QStringLiteral("b1015-peb-go"));
    addTool(QStringLiteral("peb-copy"), QStringLiteral("b1015-peb-copy"));
    addTool(QStringLiteral("peb-info"), QStringLiteral("b1015-peb-info"));
    addTool(QStringLiteral("tcp"), QStringLiteral("b1015-tcp"));
    addTool(QStringLiteral("tcp-n"), QStringLiteral("b1015-tcp-n"));
    addTool(QStringLiteral("priv"), QStringLiteral("b1015-priv"));
    addTool(QStringLiteral("priv-n"), QStringLiteral("b1015-priv-n"));
    addTool(QStringLiteral("anti"), QStringLiteral("b1015-anti"));
    addTool(QStringLiteral("tab-n"), QStringLiteral("b1015-tab-n"));
    addTool(QStringLiteral("tab-fz"), QStringLiteral("b1015-tab-fz"));
    addTool(QStringLiteral("tab-ufz"), QStringLiteral("b1015-tab-ufz"));
    addTool(QStringLiteral("tab-ex"), QStringLiteral("b1015-tab-ex"));
    addTool(QStringLiteral("tab-exf"), QStringLiteral("b1015-tab-exf"));
    addTool(QStringLiteral("ref-3"), QStringLiteral("b1015-ref-3"));
    addTool(QStringLiteral("ref-mod"), QStringLiteral("b1015-ref-mod"));
    addTool(QStringLiteral("ref-thr"), QStringLiteral("b1015-ref-thr"));
    addTool(QStringLiteral("mod-n"), QStringLiteral("b1015-mod-n"));
    addTool(QStringLiteral("thr-n"), QStringLiteral("b1015-thr-n"));
    addTool(QStringLiteral("sess-fn"), QStringLiteral("b1015-sess-fn"));
    addTool(QStringLiteral("sess-xr"), QStringLiteral("b1015-sess-xr"));
    addTool(QStringLiteral("patch-log"), QStringLiteral("b1015-patch-log"));
    addTool(QStringLiteral("patch-ex"), QStringLiteral("b1015-patch-ex"));
    addTool(QStringLiteral("h-snap-stub"), QStringLiteral("b1015-h-snap-stub"));
    addTool(QStringLiteral("h-leak-stub"), QStringLiteral("b1015-h-leak-stub"));
    addTool(QStringLiteral("net-udp-stub"), QStringLiteral("b1015-net-udp-stub"));
    addTool(QStringLiteral("net-listen-stub"), QStringLiteral("b1015-net-listen-stub"));
    addTool(QStringLiteral("priv-en-stub"), QStringLiteral("b1015-priv-en-stub"));
    addTool(QStringLiteral("token-stub"), QStringLiteral("b1015-token-stub"));
    addTool(QStringLiteral("job-stub"), QStringLiteral("b1015-job-stub"));
    addTool(QStringLiteral("env-stub"), QStringLiteral("b1015-env-stub"));
    addTool(QStringLiteral("cmd-stub"), QStringLiteral("b1015-cmd-stub"));
    addTool(QStringLiteral("cwd-stub"), QStringLiteral("b1015-cwd-stub"));
    addTool(QStringLiteral("dll-inj-stub"), QStringLiteral("b1015-dll-inj-stub"));
    addTool(QStringLiteral("hook-stub"), QStringLiteral("b1015-hook-stub"));
    addTool(QStringLiteral("win-stub"), QStringLiteral("b1015-win-stub"));
    addTool(QStringLiteral("gdi-stub"), QStringLiteral("b1015-gdi-stub"));
    addTool(QStringLiteral("heap-stub"), QStringLiteral("b1015-heap-stub"));
    addTool(QStringLiteral("fiber-stub"), QStringLiteral("b1015-fiber-stub"));
    addTool(QStringLiteral("批1015索引"), QStringLiteral("b1015-batch1015-index"));
    addTool(QStringLiteral("批1015手测摘要"), QStringLiteral("b1015-help"));
    addTool(QStringLiteral("召回1015"), QStringLiteral("b1015-recall"));
    addTool(QStringLiteral("能力账本1015"), QStringLiteral("b1015-cap"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("bp-fail"), QStringLiteral("b1515-bp-fail"));
    addTool(QStringLiteral("bp-ok"), QStringLiteral("b1515-bp-ok"));
    addTool(QStringLiteral("bp-mix"), QStringLiteral("b1515-bp-mix"));
    addTool(QStringLiteral("bp-edit"), QStringLiteral("b1515-bp-edit"));
    addTool(QStringLiteral("bp-clear-fail"), QStringLiteral("b1515-bp-clear-fail"));
    addTool(QStringLiteral("bp-reval"), QStringLiteral("b1515-bp-reval"));
    addTool(QStringLiteral("bp-stats"), QStringLiteral("b1515-bp-stats"));
    addTool(QStringLiteral("bp-copy-fail"), QStringLiteral("b1515-bp-copy-fail"));
    addTool(QStringLiteral("bp-copy-ok"), QStringLiteral("b1515-bp-copy-ok"));
    addTool(QStringLiteral("bp-soft1"), QStringLiteral("b1515-bp-soft1"));
    addTool(QStringLiteral("bp-soft0"), QStringLiteral("b1515-bp-soft0"));
    addTool(QStringLiteral("bp-soft-clear"), QStringLiteral("b1515-bp-soft-clear"));
    addTool(QStringLiteral("bp-hw-conds"), QStringLiteral("b1515-bp-hw-conds"));
    addTool(QStringLiteral("bp-soft-conds"), QStringLiteral("b1515-bp-soft-conds"));
    addTool(QStringLiteral("bp-mem-conds"), QStringLiteral("b1515-bp-mem-conds"));
    addTool(QStringLiteral("bp-export-conds"), QStringLiteral("b1515-bp-export-conds"));
    addTool(QStringLiteral("bp-export-all"), QStringLiteral("b1515-bp-export-all"));
    addTool(QStringLiteral("bp-count"), QStringLiteral("b1515-bp-count"));
    addTool(QStringLiteral("bp-refresh"), QStringLiteral("b1515-bp-refresh"));
    addTool(QStringLiteral("bp-toggle"), QStringLiteral("b1515-bp-toggle"));
    addTool(QStringLiteral("bp-soft-here"), QStringLiteral("b1515-bp-soft-here"));
    addTool(QStringLiteral("bp-hw-here"), QStringLiteral("b1515-bp-hw-here"));
    addTool(QStringLiteral("bp-help"), QStringLiteral("b1515-bp-help"));
    addTool(QStringLiteral("bp-red-stub"), QStringLiteral("b1515-bp-red-stub"));
    addTool(QStringLiteral("bp-inline-stub"), QStringLiteral("b1515-bp-inline-stub"));
    addTool(QStringLiteral("bp-import-stub"), QStringLiteral("b1515-bp-import-stub"));
    addTool(QStringLiteral("bp-group-stub"), QStringLiteral("b1515-bp-group-stub"));
    addTool(QStringLiteral("bp-disable-stub"), QStringLiteral("b1515-bp-disable-stub"));
    addTool(QStringLiteral("bp-hit-stub"), QStringLiteral("b1515-bp-hit-stub"));
    addTool(QStringLiteral("bp-log-stub"), QStringLiteral("b1515-bp-log-stub"));
    addTool(QStringLiteral("bp-template"), QStringLiteral("b1515-bp-template"));
    addTool(QStringLiteral("bp-eval"), QStringLiteral("b1515-bp-eval"));
    addTool(QStringLiteral("bp-list"), QStringLiteral("b1515-bp-list"));
    addTool(QStringLiteral("bp-conds-only"), QStringLiteral("b1515-bp-conds-only"));
    addTool(QStringLiteral("bp-set-clip"), QStringLiteral("b1515-bp-set-clip"));
    addTool(QStringLiteral("bp-clear-here"), QStringLiteral("b1515-bp-clear-here"));
    addTool(QStringLiteral("bp-pass-stub"), QStringLiteral("b1515-bp-pass-stub"));
    addTool(QStringLiteral("bp-ui-list-stub"), QStringLiteral("b1515-bp-ui-list-stub"));
    addTool(QStringLiteral("bp-color-stub"), QStringLiteral("b1515-bp-color-stub"));
    addTool(QStringLiteral("bp-sound-stub"), QStringLiteral("b1515-bp-sound-stub"));
    addTool(QStringLiteral("bp-script-stub"), QStringLiteral("b1515-bp-script-stub"));
    addTool(QStringLiteral("bp-remote-stub"), QStringLiteral("b1515-bp-remote-stub"));
    addTool(QStringLiteral("bp-persist-stub"), QStringLiteral("b1515-bp-persist-stub"));
    addTool(QStringLiteral("bp-share-stub"), QStringLiteral("b1515-bp-share-stub"));
    addTool(QStringLiteral("bp-compare-stub"), QStringLiteral("b1515-bp-compare-stub"));
    addTool(QStringLiteral("bp-watch-stub"), QStringLiteral("b1515-bp-watch-stub"));
    addTool(QStringLiteral("bp-thread-stub"), QStringLiteral("b1515-bp-thread-stub"));
    addTool(QStringLiteral("bp-module-stub"), QStringLiteral("b1515-bp-module-stub"));
    addTool(QStringLiteral("bp-once-stub"), QStringLiteral("b1515-bp-once-stub"));
    addTool(QStringLiteral("bp-memory-stub"), QStringLiteral("b1515-bp-memory-stub"));
    addTool(QStringLiteral("tr-show"), QStringLiteral("b1515-tr-show"));
    addTool(QStringLiteral("tr-count"), QStringLiteral("b1515-tr-count"));
    addTool(QStringLiteral("tr-status"), QStringLiteral("b1515-tr-status"));
    addTool(QStringLiteral("tr-start"), QStringLiteral("b1515-tr-start"));
    addTool(QStringLiteral("tr-stop"), QStringLiteral("b1515-tr-stop"));
    addTool(QStringLiteral("tr-toggle"), QStringLiteral("b1515-tr-toggle"));
    addTool(QStringLiteral("tr-clear"), QStringLiteral("b1515-tr-clear"));
    addTool(QStringLiteral("tr-clear-keep"), QStringLiteral("b1515-tr-clear-keep"));
    addTool(QStringLiteral("tr-export"), QStringLiteral("b1515-tr-export"));
    addTool(QStringLiteral("tr-export-mod"), QStringLiteral("b1515-tr-export-mod"));
    addTool(QStringLiteral("tr-copy"), QStringLiteral("b1515-tr-copy"));
    addTool(QStringLiteral("tr-copy-last"), QStringLiteral("b1515-tr-copy-last"));
    addTool(QStringLiteral("tr-last"), QStringLiteral("b1515-tr-last"));
    addTool(QStringLiteral("tr-head"), QStringLiteral("b1515-tr-head"));
    addTool(QStringLiteral("tr-tail"), QStringLiteral("b1515-tr-tail"));
    addTool(QStringLiteral("tr-strip"), QStringLiteral("b1515-tr-strip"));
    addTool(QStringLiteral("tr-cip"), QStringLiteral("b1515-tr-cip"));
    addTool(QStringLiteral("tr-instr"), QStringLiteral("b1515-tr-instr"));
    addTool(QStringLiteral("tr-mod"), QStringLiteral("b1515-tr-mod"));
    addTool(QStringLiteral("tr-filter"), QStringLiteral("b1515-tr-filter"));
    addTool(QStringLiteral("tr-fmod"), QStringLiteral("b1515-tr-fmod"));
    addTool(QStringLiteral("tr-freason"), QStringLiteral("b1515-tr-freason"));
    addTool(QStringLiteral("tr-find-cip"), QStringLiteral("b1515-tr-find-cip"));
    addTool(QStringLiteral("tr-sinstr"), QStringLiteral("b1515-tr-sinstr"));
    addTool(QStringLiteral("tr-unique"), QStringLiteral("b1515-tr-unique"));
    addTool(QStringLiteral("tr-regs-n"), QStringLiteral("b1515-tr-regs-n"));
    addTool(QStringLiteral("tr-cols"), QStringLiteral("b1515-tr-cols"));
    addTool(QStringLiteral("tr-cap"), QStringLiteral("b1515-tr-cap"));
    addTool(QStringLiteral("tr-col-stub"), QStringLiteral("b1515-tr-col-stub"));
    addTool(QStringLiteral("tr-diff-stub"), QStringLiteral("b1515-tr-diff-stub"));
    addTool(QStringLiteral("tr-bm-stub"), QStringLiteral("b1515-tr-bm-stub"));
    addTool(QStringLiteral("tr-graph-stub"), QStringLiteral("b1515-tr-graph-stub"));
    addTool(QStringLiteral("tr-export-csv-stub"), QStringLiteral("b1515-tr-export-csv-stub"));
    addTool(QStringLiteral("tr-filter-reg-stub"), QStringLiteral("b1515-tr-filter-reg-stub"));
    addTool(QStringLiteral("tr-timeline-stub"), QStringLiteral("b1515-tr-timeline-stub"));
    addTool(QStringLiteral("tr-heat-stub"), QStringLiteral("b1515-tr-heat-stub"));
    addTool(QStringLiteral("tr-merge-stub"), QStringLiteral("b1515-tr-merge-stub"));
    addTool(QStringLiteral("tr-live-stub"), QStringLiteral("b1515-tr-live-stub"));
    addTool(QStringLiteral("tr-step-stub"), QStringLiteral("b1515-tr-step-stub"));
    addTool(QStringLiteral("tr-annot-stub"), QStringLiteral("b1515-tr-annot-stub"));
    addTool(QStringLiteral("tr-color-stub"), QStringLiteral("b1515-tr-color-stub"));
    addTool(QStringLiteral("tr-sync-stub"), QStringLiteral("b1515-tr-sync-stub"));
    addTool(QStringLiteral("tr-profile-stub"), QStringLiteral("b1515-tr-profile-stub"));
    addTool(QStringLiteral("tr-call-stub"), QStringLiteral("b1515-tr-call-stub"));
    addTool(QStringLiteral("tr-stack-stub"), QStringLiteral("b1515-tr-stack-stub"));
    addTool(QStringLiteral("tr-mem-stub"), QStringLiteral("b1515-tr-mem-stub"));
    addTool(QStringLiteral("tr-api-stub"), QStringLiteral("b1515-tr-api-stub"));
    addTool(QStringLiteral("tr-except-stub"), QStringLiteral("b1515-tr-except-stub"));
    addTool(QStringLiteral("tr-modload-stub"), QStringLiteral("b1515-tr-modload-stub"));
    addTool(QStringLiteral("tr-thread-stub"), QStringLiteral("b1515-tr-thread-stub"));
    addTool(QStringLiteral("sy-mods"), QStringLiteral("b1515-sy-mods"));
    addTool(QStringLiteral("sy-mod-n"), QStringLiteral("b1515-sy-mod-n"));
    addTool(QStringLiteral("sy-mod-f"), QStringLiteral("b1515-sy-mod-f"));
    addTool(QStringLiteral("sy-bases"), QStringLiteral("b1515-sy-bases"));
    addTool(QStringLiteral("sy-copy-mods"), QStringLiteral("b1515-sy-copy-mods"));
    addTool(QStringLiteral("sy-ref"), QStringLiteral("b1515-sy-ref"));
    addTool(QStringLiteral("sy-tree-d"), QStringLiteral("b1515-sy-tree-d"));
    addTool(QStringLiteral("sy-tree-s"), QStringLiteral("b1515-sy-tree-s"));
    addTool(QStringLiteral("sy-copy-tree"), QStringLiteral("b1515-sy-copy-tree"));
    addTool(QStringLiteral("sy-ftree"), QStringLiteral("b1515-sy-ftree"));
    addTool(QStringLiteral("sy-ex"), QStringLiteral("b1515-sy-ex"));
    addTool(QStringLiteral("sy-ex-n"), QStringLiteral("b1515-sy-ex-n"));
    addTool(QStringLiteral("sy-ex-page"), QStringLiteral("b1515-sy-ex-page"));
    addTool(QStringLiteral("sy-ex-f"), QStringLiteral("b1515-sy-ex-f"));
    addTool(QStringLiteral("sy-ex-head"), QStringLiteral("b1515-sy-ex-head"));
    addTool(QStringLiteral("sy-ex-goto"), QStringLiteral("b1515-sy-ex-goto"));
    addTool(QStringLiteral("sy-eat-n"), QStringLiteral("b1515-sy-eat-n"));
    addTool(QStringLiteral("sy-eat0"), QStringLiteral("b1515-sy-eat0"));
    addTool(QStringLiteral("sy-base"), QStringLiteral("b1515-sy-base"));
    addTool(QStringLiteral("sy-rva"), QStringLiteral("b1515-sy-rva"));
    addTool(QStringLiteral("sy-imp"), QStringLiteral("b1515-sy-imp"));
    addTool(QStringLiteral("sy-iat-n"), QStringLiteral("b1515-sy-iat-n"));
    addTool(QStringLiteral("sy-iat-i"), QStringLiteral("b1515-sy-iat-i"));
    addTool(QStringLiteral("sy-sec"), QStringLiteral("b1515-sy-sec"));
    addTool(QStringLiteral("sy-entry"), QStringLiteral("b1515-sy-entry"));
    addTool(QStringLiteral("sy-tls"), QStringLiteral("b1515-sy-tls"));
    addTool(QStringLiteral("sy-reloc"), QStringLiteral("b1515-sy-reloc"));
    addTool(QStringLiteral("sy-pe"), QStringLiteral("b1515-sy-pe"));
    addTool(QStringLiteral("sy-qtree-stub"), QStringLiteral("b1515-sy-qtree-stub"));
    addTool(QStringLiteral("sy-exp-stub"), QStringLiteral("b1515-sy-exp-stub"));
    addTool(QStringLiteral("sy-search-stub"), QStringLiteral("b1515-sy-search-stub"));
    addTool(QStringLiteral("sy-demangle-stub"), QStringLiteral("b1515-sy-demangle-stub"));
    addTool(QStringLiteral("sy-pdb-stub"), QStringLiteral("b1515-sy-pdb-stub"));
    addTool(QStringLiteral("sy-type-stub"), QStringLiteral("b1515-sy-type-stub"));
    addTool(QStringLiteral("sy-vtable-stub"), QStringLiteral("b1515-sy-vtable-stub"));
    addTool(QStringLiteral("sy-string-stub"), QStringLiteral("b1515-sy-string-stub"));
    addTool(QStringLiteral("sy-xref-stub"), QStringLiteral("b1515-sy-xref-stub"));
    addTool(QStringLiteral("sy-fav-stub"), QStringLiteral("b1515-sy-fav-stub"));
    addTool(QStringLiteral("sy-diff-stub"), QStringLiteral("b1515-sy-diff-stub"));
    addTool(QStringLiteral("sy-map-stub"), QStringLiteral("b1515-sy-map-stub"));
    addTool(QStringLiteral("sy-lib-stub"), QStringLiteral("b1515-sy-lib-stub"));
    addTool(QStringLiteral("sy-delay-stub"), QStringLiteral("b1515-sy-delay-stub"));
    addTool(QStringLiteral("sy-bound-stub"), QStringLiteral("b1515-sy-bound-stub"));
    addTool(QStringLiteral("sy-fwd-stub"), QStringLiteral("b1515-sy-fwd-stub"));
    addTool(QStringLiteral("sy-ord-stub"), QStringLiteral("b1515-sy-ord-stub"));
    addTool(QStringLiteral("sy-rich-stub"), QStringLiteral("b1515-sy-rich-stub"));
    addTool(QStringLiteral("sy-icon-stub"), QStringLiteral("b1515-sy-icon-stub"));
    addTool(QStringLiteral("sy-drag-stub"), QStringLiteral("b1515-sy-drag-stub"));
    addTool(QStringLiteral("sy-multi-stub"), QStringLiteral("b1515-sy-multi-stub"));
    addTool(QStringLiteral("sy-watch-stub"), QStringLiteral("b1515-sy-watch-stub"));
    addTool(QStringLiteral("src-panel"), QStringLiteral("b1515-src-panel"));
    addTool(QStringLiteral("src-hint"), QStringLiteral("b1515-src-hint"));
    addTool(QStringLiteral("src-follow"), QStringLiteral("b1515-src-follow"));
    addTool(QStringLiteral("src-sync"), QStringLiteral("b1515-src-sync"));
    addTool(QStringLiteral("src-copy"), QStringLiteral("b1515-src-copy"));
    addTool(QStringLiteral("src-ccip"), QStringLiteral("b1515-src-ccip"));
    addTool(QStringLiteral("src-status"), QStringLiteral("b1515-src-status"));
    addTool(QStringLiteral("src-path"), QStringLiteral("b1515-src-path"));
    addTool(QStringLiteral("src-empty"), QStringLiteral("b1515-src-empty"));
    addTool(QStringLiteral("src-ref"), QStringLiteral("b1515-src-ref"));
    addTool(QStringLiteral("pdb-stub"), QStringLiteral("b1515-pdb-stub"));
    addTool(QStringLiteral("pdb-path-stub"), QStringLiteral("b1515-pdb-path-stub"));
    addTool(QStringLiteral("src-split-stub"), QStringLiteral("b1515-src-split-stub"));
    addTool(QStringLiteral("src-line-stub"), QStringLiteral("b1515-src-line-stub"));
    addTool(QStringLiteral("src-open-stub"), QStringLiteral("b1515-src-open-stub"));
    addTool(QStringLiteral("src-lang-stub"), QStringLiteral("b1515-src-lang-stub"));
    addTool(QStringLiteral("src-bm-stub"), QStringLiteral("b1515-src-bm-stub"));
    addTool(QStringLiteral("src-search-stub"), QStringLiteral("b1515-src-search-stub"));
    addTool(QStringLiteral("src-hist-stub"), QStringLiteral("b1515-src-hist-stub"));
    addTool(QStringLiteral("src-theme-stub"), QStringLiteral("b1515-src-theme-stub"));
    addTool(QStringLiteral("dis-n"), QStringLiteral("b1515-dis-n"));
    addTool(QStringLiteral("copy-tip"), QStringLiteral("b1515-copy-tip"));
    addTool(QStringLiteral("copy-cip"), QStringLiteral("b1515-copy-cip"));
    addTool(QStringLiteral("copy-csp"), QStringLiteral("b1515-copy-csp"));
    addTool(QStringLiteral("copy-regs"), QStringLiteral("b1515-copy-regs"));
    addTool(QStringLiteral("goto-entry"), QStringLiteral("b1515-goto-entry"));
    addTool(QStringLiteral("goto-base"), QStringLiteral("b1515-goto-base"));
    addTool(QStringLiteral("page"), QStringLiteral("b1515-page"));
    addTool(QStringLiteral("a16"), QStringLiteral("b1515-a16"));
    addTool(QStringLiteral("ptr"), QStringLiteral("b1515-ptr"));
    addTool(QStringLiteral("src-fold-stub"), QStringLiteral("b1515-src-fold-stub"));
    addTool(QStringLiteral("src-diff-stub"), QStringLiteral("b1515-src-diff-stub"));
    addTool(QStringLiteral("src-blame-stub"), QStringLiteral("b1515-src-blame-stub"));
    addTool(QStringLiteral("src-inline-stub"), QStringLiteral("b1515-src-inline-stub"));
    addTool(QStringLiteral("src-macro-stub"), QStringLiteral("b1515-src-macro-stub"));
    addTool(QStringLiteral("src-include-stub"), QStringLiteral("b1515-src-include-stub"));
    addTool(QStringLiteral("src-build-stub"), QStringLiteral("b1515-src-build-stub"));
    addTool(QStringLiteral("src-remote-stub"), QStringLiteral("b1515-src-remote-stub"));
    addTool(QStringLiteral("nav-back-stub"), QStringLiteral("b1515-nav-back-stub"));
    addTool(QStringLiteral("nav-fwd-stub"), QStringLiteral("b1515-nav-fwd-stub"));
    addTool(QStringLiteral("nav-hist-stub"), QStringLiteral("b1515-nav-hist-stub"));
    addTool(QStringLiteral("hex-sync-stub"), QStringLiteral("b1515-hex-sync-stub"));
    addTool(QStringLiteral("graph-sync-stub"), QStringLiteral("b1515-graph-sync-stub"));
    addTool(QStringLiteral("stack-sync-stub"), QStringLiteral("b1515-stack-sync-stub"));
    addTool(QStringLiteral("reg-hl-stub"), QStringLiteral("b1515-reg-hl-stub"));
    addTool(QStringLiteral("flag-hl-stub"), QStringLiteral("b1515-flag-hl-stub"));
    addTool(QStringLiteral("fpu-stub"), QStringLiteral("b1515-fpu-stub"));
    addTool(QStringLiteral("xmm-stub"), QStringLiteral("b1515-xmm-stub"));
    addTool(QStringLiteral("seg-stub"), QStringLiteral("b1515-seg-stub"));
    addTool(QStringLiteral("dbg-hint"), QStringLiteral("b1515-dbg-hint"));
    addTool(QStringLiteral("h-count"), QStringLiteral("b1515-h-count"));
    addTool(QStringLiteral("h-type-stub"), QStringLiteral("b1515-h-type-stub"));
    addTool(QStringLiteral("h-close-stub"), QStringLiteral("b1515-h-close-stub"));
    addTool(QStringLiteral("h-dup-stub"), QStringLiteral("b1515-h-dup-stub"));
    addTool(QStringLiteral("ldr-l1"), QStringLiteral("b1515-ldr-l1"));
    addTool(QStringLiteral("ldr-stub"), QStringLiteral("b1515-ldr-stub"));
    addTool(QStringLiteral("teb-tid"), QStringLiteral("b1515-teb-tid"));
    addTool(QStringLiteral("teb-stub"), QStringLiteral("b1515-teb-stub"));
    addTool(QStringLiteral("peb-go"), QStringLiteral("b1515-peb-go"));
    addTool(QStringLiteral("peb-copy"), QStringLiteral("b1515-peb-copy"));
    addTool(QStringLiteral("peb-info"), QStringLiteral("b1515-peb-info"));
    addTool(QStringLiteral("tcp"), QStringLiteral("b1515-tcp"));
    addTool(QStringLiteral("tcp-n"), QStringLiteral("b1515-tcp-n"));
    addTool(QStringLiteral("priv"), QStringLiteral("b1515-priv"));
    addTool(QStringLiteral("priv-n"), QStringLiteral("b1515-priv-n"));
    addTool(QStringLiteral("anti"), QStringLiteral("b1515-anti"));
    addTool(QStringLiteral("tab-n"), QStringLiteral("b1515-tab-n"));
    addTool(QStringLiteral("tab-fz"), QStringLiteral("b1515-tab-fz"));
    addTool(QStringLiteral("tab-ufz"), QStringLiteral("b1515-tab-ufz"));
    addTool(QStringLiteral("tab-ex"), QStringLiteral("b1515-tab-ex"));
    addTool(QStringLiteral("tab-exf"), QStringLiteral("b1515-tab-exf"));
    addTool(QStringLiteral("ref-3"), QStringLiteral("b1515-ref-3"));
    addTool(QStringLiteral("ref-mod"), QStringLiteral("b1515-ref-mod"));
    addTool(QStringLiteral("ref-thr"), QStringLiteral("b1515-ref-thr"));
    addTool(QStringLiteral("mod-n"), QStringLiteral("b1515-mod-n"));
    addTool(QStringLiteral("thr-n"), QStringLiteral("b1515-thr-n"));
    addTool(QStringLiteral("sess-fn"), QStringLiteral("b1515-sess-fn"));
    addTool(QStringLiteral("sess-xr"), QStringLiteral("b1515-sess-xr"));
    addTool(QStringLiteral("patch-log"), QStringLiteral("b1515-patch-log"));
    addTool(QStringLiteral("patch-ex"), QStringLiteral("b1515-patch-ex"));
    addTool(QStringLiteral("h-snap-stub"), QStringLiteral("b1515-h-snap-stub"));
    addTool(QStringLiteral("h-leak-stub"), QStringLiteral("b1515-h-leak-stub"));
    addTool(QStringLiteral("net-udp-stub"), QStringLiteral("b1515-net-udp-stub"));
    addTool(QStringLiteral("net-listen-stub"), QStringLiteral("b1515-net-listen-stub"));
    addTool(QStringLiteral("priv-en-stub"), QStringLiteral("b1515-priv-en-stub"));
    addTool(QStringLiteral("token-stub"), QStringLiteral("b1515-token-stub"));
    addTool(QStringLiteral("job-stub"), QStringLiteral("b1515-job-stub"));
    addTool(QStringLiteral("env-stub"), QStringLiteral("b1515-env-stub"));
    addTool(QStringLiteral("cmd-stub"), QStringLiteral("b1515-cmd-stub"));
    addTool(QStringLiteral("cwd-stub"), QStringLiteral("b1515-cwd-stub"));
    addTool(QStringLiteral("dll-inj-stub"), QStringLiteral("b1515-dll-inj-stub"));
    addTool(QStringLiteral("hook-stub"), QStringLiteral("b1515-hook-stub"));
    addTool(QStringLiteral("win-stub"), QStringLiteral("b1515-win-stub"));
    addTool(QStringLiteral("gdi-stub"), QStringLiteral("b1515-gdi-stub"));
    addTool(QStringLiteral("heap-stub"), QStringLiteral("b1515-heap-stub"));
    addTool(QStringLiteral("fiber-stub"), QStringLiteral("b1515-fiber-stub"));
    addTool(QStringLiteral("批1515索引"), QStringLiteral("b1515-batch1515-index"));
    addTool(QStringLiteral("批1515手测摘要"), QStringLiteral("b1515-help"));
    addTool(QStringLiteral("召回1515"), QStringLiteral("b1515-recall"));
    addTool(QStringLiteral("能力账本1515"), QStringLiteral("b1515-cap"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("bp-fail"), QStringLiteral("b2065-bp-fail"));
    addTool(QStringLiteral("bp-ok"), QStringLiteral("b2065-bp-ok"));
    addTool(QStringLiteral("bp-mix"), QStringLiteral("b2065-bp-mix"));
    addTool(QStringLiteral("bp-edit"), QStringLiteral("b2065-bp-edit"));
    addTool(QStringLiteral("bp-clear-fail"), QStringLiteral("b2065-bp-clear-fail"));
    addTool(QStringLiteral("bp-reval"), QStringLiteral("b2065-bp-reval"));
    addTool(QStringLiteral("bp-stats"), QStringLiteral("b2065-bp-stats"));
    addTool(QStringLiteral("bp-copy-fail"), QStringLiteral("b2065-bp-copy-fail"));
    addTool(QStringLiteral("bp-copy-ok"), QStringLiteral("b2065-bp-copy-ok"));
    addTool(QStringLiteral("bp-soft1"), QStringLiteral("b2065-bp-soft1"));
    addTool(QStringLiteral("bp-soft0"), QStringLiteral("b2065-bp-soft0"));
    addTool(QStringLiteral("bp-soft-clear"), QStringLiteral("b2065-bp-soft-clear"));
    addTool(QStringLiteral("bp-hw-conds"), QStringLiteral("b2065-bp-hw-conds"));
    addTool(QStringLiteral("bp-soft-conds"), QStringLiteral("b2065-bp-soft-conds"));
    addTool(QStringLiteral("bp-mem-conds"), QStringLiteral("b2065-bp-mem-conds"));
    addTool(QStringLiteral("bp-export-conds"), QStringLiteral("b2065-bp-export-conds"));
    addTool(QStringLiteral("bp-export-all"), QStringLiteral("b2065-bp-export-all"));
    addTool(QStringLiteral("bp-count"), QStringLiteral("b2065-bp-count"));
    addTool(QStringLiteral("bp-refresh"), QStringLiteral("b2065-bp-refresh"));
    addTool(QStringLiteral("bp-toggle"), QStringLiteral("b2065-bp-toggle"));
    addTool(QStringLiteral("bp-soft-here"), QStringLiteral("b2065-bp-soft-here"));
    addTool(QStringLiteral("bp-hw-here"), QStringLiteral("b2065-bp-hw-here"));
    addTool(QStringLiteral("bp-help"), QStringLiteral("b2065-bp-help"));
    addTool(QStringLiteral("bp-red-stub"), QStringLiteral("b2065-bp-red-stub"));
    addTool(QStringLiteral("bp-inline-stub"), QStringLiteral("b2065-bp-inline-stub"));
    addTool(QStringLiteral("bp-import-stub"), QStringLiteral("b2065-bp-import-stub"));
    addTool(QStringLiteral("bp-group-stub"), QStringLiteral("b2065-bp-group-stub"));
    addTool(QStringLiteral("bp-disable-stub"), QStringLiteral("b2065-bp-disable-stub"));
    addTool(QStringLiteral("bp-hit-stub"), QStringLiteral("b2065-bp-hit-stub"));
    addTool(QStringLiteral("bp-log-stub"), QStringLiteral("b2065-bp-log-stub"));
    addTool(QStringLiteral("bp-template"), QStringLiteral("b2065-bp-template"));
    addTool(QStringLiteral("bp-eval"), QStringLiteral("b2065-bp-eval"));
    addTool(QStringLiteral("bp-list"), QStringLiteral("b2065-bp-list"));
    addTool(QStringLiteral("bp-conds-only"), QStringLiteral("b2065-bp-conds-only"));
    addTool(QStringLiteral("bp-set-clip"), QStringLiteral("b2065-bp-set-clip"));
    addTool(QStringLiteral("bp-clear-here"), QStringLiteral("b2065-bp-clear-here"));
    addTool(QStringLiteral("bp-pass-stub"), QStringLiteral("b2065-bp-pass-stub"));
    addTool(QStringLiteral("bp-ui-list-stub"), QStringLiteral("b2065-bp-ui-list-stub"));
    addTool(QStringLiteral("bp-color-stub"), QStringLiteral("b2065-bp-color-stub"));
    addTool(QStringLiteral("bp-sound-stub"), QStringLiteral("b2065-bp-sound-stub"));
    addTool(QStringLiteral("bp-script-stub"), QStringLiteral("b2065-bp-script-stub"));
    addTool(QStringLiteral("bp-remote-stub"), QStringLiteral("b2065-bp-remote-stub"));
    addTool(QStringLiteral("bp-persist-stub"), QStringLiteral("b2065-bp-persist-stub"));
    addTool(QStringLiteral("bp-share-stub"), QStringLiteral("b2065-bp-share-stub"));
    addTool(QStringLiteral("bp-compare-stub"), QStringLiteral("b2065-bp-compare-stub"));
    addTool(QStringLiteral("bp-watch-stub"), QStringLiteral("b2065-bp-watch-stub"));
    addTool(QStringLiteral("bp-thread-stub"), QStringLiteral("b2065-bp-thread-stub"));
    addTool(QStringLiteral("bp-module-stub"), QStringLiteral("b2065-bp-module-stub"));
    addTool(QStringLiteral("bp-once-stub"), QStringLiteral("b2065-bp-once-stub"));
    addTool(QStringLiteral("bp-memory-stub"), QStringLiteral("b2065-bp-memory-stub"));
    addTool(QStringLiteral("tr-show"), QStringLiteral("b2065-tr-show"));
    addTool(QStringLiteral("tr-count"), QStringLiteral("b2065-tr-count"));
    addTool(QStringLiteral("tr-status"), QStringLiteral("b2065-tr-status"));
    addTool(QStringLiteral("tr-start"), QStringLiteral("b2065-tr-start"));
    addTool(QStringLiteral("tr-stop"), QStringLiteral("b2065-tr-stop"));
    addTool(QStringLiteral("tr-toggle"), QStringLiteral("b2065-tr-toggle"));
    addTool(QStringLiteral("tr-clear"), QStringLiteral("b2065-tr-clear"));
    addTool(QStringLiteral("tr-clear-keep"), QStringLiteral("b2065-tr-clear-keep"));
    addTool(QStringLiteral("tr-export"), QStringLiteral("b2065-tr-export"));
    addTool(QStringLiteral("tr-export-mod"), QStringLiteral("b2065-tr-export-mod"));
    addTool(QStringLiteral("tr-copy"), QStringLiteral("b2065-tr-copy"));
    addTool(QStringLiteral("tr-copy-last"), QStringLiteral("b2065-tr-copy-last"));
    addTool(QStringLiteral("tr-last"), QStringLiteral("b2065-tr-last"));
    addTool(QStringLiteral("tr-head"), QStringLiteral("b2065-tr-head"));
    addTool(QStringLiteral("tr-tail"), QStringLiteral("b2065-tr-tail"));
    addTool(QStringLiteral("tr-strip"), QStringLiteral("b2065-tr-strip"));
    addTool(QStringLiteral("tr-cip"), QStringLiteral("b2065-tr-cip"));
    addTool(QStringLiteral("tr-instr"), QStringLiteral("b2065-tr-instr"));
    addTool(QStringLiteral("tr-mod"), QStringLiteral("b2065-tr-mod"));
    addTool(QStringLiteral("tr-filter"), QStringLiteral("b2065-tr-filter"));
    addTool(QStringLiteral("tr-fmod"), QStringLiteral("b2065-tr-fmod"));
    addTool(QStringLiteral("tr-freason"), QStringLiteral("b2065-tr-freason"));
    addTool(QStringLiteral("tr-find-cip"), QStringLiteral("b2065-tr-find-cip"));
    addTool(QStringLiteral("tr-sinstr"), QStringLiteral("b2065-tr-sinstr"));
    addTool(QStringLiteral("tr-unique"), QStringLiteral("b2065-tr-unique"));
    addTool(QStringLiteral("tr-regs-n"), QStringLiteral("b2065-tr-regs-n"));
    addTool(QStringLiteral("tr-cols"), QStringLiteral("b2065-tr-cols"));
    addTool(QStringLiteral("tr-cap"), QStringLiteral("b2065-tr-cap"));
    addTool(QStringLiteral("tr-col-stub"), QStringLiteral("b2065-tr-col-stub"));
    addTool(QStringLiteral("tr-diff-stub"), QStringLiteral("b2065-tr-diff-stub"));
    addTool(QStringLiteral("tr-bm-stub"), QStringLiteral("b2065-tr-bm-stub"));
    addTool(QStringLiteral("tr-graph-stub"), QStringLiteral("b2065-tr-graph-stub"));
    addTool(QStringLiteral("tr-export-csv-stub"), QStringLiteral("b2065-tr-export-csv-stub"));
    addTool(QStringLiteral("tr-filter-reg-stub"), QStringLiteral("b2065-tr-filter-reg-stub"));
    addTool(QStringLiteral("tr-timeline-stub"), QStringLiteral("b2065-tr-timeline-stub"));
    addTool(QStringLiteral("tr-heat-stub"), QStringLiteral("b2065-tr-heat-stub"));
    addTool(QStringLiteral("tr-merge-stub"), QStringLiteral("b2065-tr-merge-stub"));
    addTool(QStringLiteral("tr-live-stub"), QStringLiteral("b2065-tr-live-stub"));
    addTool(QStringLiteral("tr-step-stub"), QStringLiteral("b2065-tr-step-stub"));
    addTool(QStringLiteral("tr-annot-stub"), QStringLiteral("b2065-tr-annot-stub"));
    addTool(QStringLiteral("tr-color-stub"), QStringLiteral("b2065-tr-color-stub"));
    addTool(QStringLiteral("tr-sync-stub"), QStringLiteral("b2065-tr-sync-stub"));
    addTool(QStringLiteral("tr-profile-stub"), QStringLiteral("b2065-tr-profile-stub"));
    addTool(QStringLiteral("tr-call-stub"), QStringLiteral("b2065-tr-call-stub"));
    addTool(QStringLiteral("tr-stack-stub"), QStringLiteral("b2065-tr-stack-stub"));
    addTool(QStringLiteral("tr-mem-stub"), QStringLiteral("b2065-tr-mem-stub"));
    addTool(QStringLiteral("tr-api-stub"), QStringLiteral("b2065-tr-api-stub"));
    addTool(QStringLiteral("tr-except-stub"), QStringLiteral("b2065-tr-except-stub"));
    addTool(QStringLiteral("tr-modload-stub"), QStringLiteral("b2065-tr-modload-stub"));
    addTool(QStringLiteral("tr-thread-stub"), QStringLiteral("b2065-tr-thread-stub"));
    addTool(QStringLiteral("sy-mods"), QStringLiteral("b2065-sy-mods"));
    addTool(QStringLiteral("sy-mod-n"), QStringLiteral("b2065-sy-mod-n"));
    addTool(QStringLiteral("sy-mod-f"), QStringLiteral("b2065-sy-mod-f"));
    addTool(QStringLiteral("sy-bases"), QStringLiteral("b2065-sy-bases"));
    addTool(QStringLiteral("sy-copy-mods"), QStringLiteral("b2065-sy-copy-mods"));
    addTool(QStringLiteral("sy-ref"), QStringLiteral("b2065-sy-ref"));
    addTool(QStringLiteral("sy-tree-d"), QStringLiteral("b2065-sy-tree-d"));
    addTool(QStringLiteral("sy-tree-s"), QStringLiteral("b2065-sy-tree-s"));
    addTool(QStringLiteral("sy-copy-tree"), QStringLiteral("b2065-sy-copy-tree"));
    addTool(QStringLiteral("sy-ftree"), QStringLiteral("b2065-sy-ftree"));
    addTool(QStringLiteral("sy-ex"), QStringLiteral("b2065-sy-ex"));
    addTool(QStringLiteral("sy-ex-n"), QStringLiteral("b2065-sy-ex-n"));
    addTool(QStringLiteral("sy-ex-page"), QStringLiteral("b2065-sy-ex-page"));
    addTool(QStringLiteral("sy-ex-f"), QStringLiteral("b2065-sy-ex-f"));
    addTool(QStringLiteral("sy-ex-head"), QStringLiteral("b2065-sy-ex-head"));
    addTool(QStringLiteral("sy-ex-goto"), QStringLiteral("b2065-sy-ex-goto"));
    addTool(QStringLiteral("sy-eat-n"), QStringLiteral("b2065-sy-eat-n"));
    addTool(QStringLiteral("sy-eat0"), QStringLiteral("b2065-sy-eat0"));
    addTool(QStringLiteral("sy-base"), QStringLiteral("b2065-sy-base"));
    addTool(QStringLiteral("sy-rva"), QStringLiteral("b2065-sy-rva"));
    addTool(QStringLiteral("sy-imp"), QStringLiteral("b2065-sy-imp"));
    addTool(QStringLiteral("sy-iat-n"), QStringLiteral("b2065-sy-iat-n"));
    addTool(QStringLiteral("sy-iat-i"), QStringLiteral("b2065-sy-iat-i"));
    addTool(QStringLiteral("sy-sec"), QStringLiteral("b2065-sy-sec"));
    addTool(QStringLiteral("sy-entry"), QStringLiteral("b2065-sy-entry"));
    addTool(QStringLiteral("sy-tls"), QStringLiteral("b2065-sy-tls"));
    addTool(QStringLiteral("sy-reloc"), QStringLiteral("b2065-sy-reloc"));
    addTool(QStringLiteral("sy-pe"), QStringLiteral("b2065-sy-pe"));
    addTool(QStringLiteral("sy-qtree-stub"), QStringLiteral("b2065-sy-qtree-stub"));
    addTool(QStringLiteral("sy-exp-stub"), QStringLiteral("b2065-sy-exp-stub"));
    addTool(QStringLiteral("sy-search-stub"), QStringLiteral("b2065-sy-search-stub"));
    addTool(QStringLiteral("sy-demangle-stub"), QStringLiteral("b2065-sy-demangle-stub"));
    addTool(QStringLiteral("sy-pdb-stub"), QStringLiteral("b2065-sy-pdb-stub"));
    addTool(QStringLiteral("sy-type-stub"), QStringLiteral("b2065-sy-type-stub"));
    addTool(QStringLiteral("sy-vtable-stub"), QStringLiteral("b2065-sy-vtable-stub"));
    addTool(QStringLiteral("sy-string-stub"), QStringLiteral("b2065-sy-string-stub"));
    addTool(QStringLiteral("sy-xref-stub"), QStringLiteral("b2065-sy-xref-stub"));
    addTool(QStringLiteral("sy-fav-stub"), QStringLiteral("b2065-sy-fav-stub"));
    addTool(QStringLiteral("sy-diff-stub"), QStringLiteral("b2065-sy-diff-stub"));
    addTool(QStringLiteral("sy-map-stub"), QStringLiteral("b2065-sy-map-stub"));
    addTool(QStringLiteral("sy-lib-stub"), QStringLiteral("b2065-sy-lib-stub"));
    addTool(QStringLiteral("sy-delay-stub"), QStringLiteral("b2065-sy-delay-stub"));
    addTool(QStringLiteral("sy-bound-stub"), QStringLiteral("b2065-sy-bound-stub"));
    addTool(QStringLiteral("sy-fwd-stub"), QStringLiteral("b2065-sy-fwd-stub"));
    addTool(QStringLiteral("sy-ord-stub"), QStringLiteral("b2065-sy-ord-stub"));
    addTool(QStringLiteral("sy-rich-stub"), QStringLiteral("b2065-sy-rich-stub"));
    addTool(QStringLiteral("sy-icon-stub"), QStringLiteral("b2065-sy-icon-stub"));
    addTool(QStringLiteral("sy-drag-stub"), QStringLiteral("b2065-sy-drag-stub"));
    addTool(QStringLiteral("sy-multi-stub"), QStringLiteral("b2065-sy-multi-stub"));
    addTool(QStringLiteral("sy-watch-stub"), QStringLiteral("b2065-sy-watch-stub"));
    addTool(QStringLiteral("src-panel"), QStringLiteral("b2065-src-panel"));
    addTool(QStringLiteral("src-hint"), QStringLiteral("b2065-src-hint"));
    addTool(QStringLiteral("src-follow"), QStringLiteral("b2065-src-follow"));
    addTool(QStringLiteral("src-sync"), QStringLiteral("b2065-src-sync"));
    addTool(QStringLiteral("src-copy"), QStringLiteral("b2065-src-copy"));
    addTool(QStringLiteral("src-ccip"), QStringLiteral("b2065-src-ccip"));
    addTool(QStringLiteral("src-status"), QStringLiteral("b2065-src-status"));
    addTool(QStringLiteral("src-path"), QStringLiteral("b2065-src-path"));
    addTool(QStringLiteral("src-empty"), QStringLiteral("b2065-src-empty"));
    addTool(QStringLiteral("src-ref"), QStringLiteral("b2065-src-ref"));
    addTool(QStringLiteral("pdb-stub"), QStringLiteral("b2065-pdb-stub"));
    addTool(QStringLiteral("pdb-path-stub"), QStringLiteral("b2065-pdb-path-stub"));
    addTool(QStringLiteral("src-split-stub"), QStringLiteral("b2065-src-split-stub"));
    addTool(QStringLiteral("src-line-stub"), QStringLiteral("b2065-src-line-stub"));
    addTool(QStringLiteral("src-open-stub"), QStringLiteral("b2065-src-open-stub"));
    addTool(QStringLiteral("src-lang-stub"), QStringLiteral("b2065-src-lang-stub"));
    addTool(QStringLiteral("src-bm-stub"), QStringLiteral("b2065-src-bm-stub"));
    addTool(QStringLiteral("src-search-stub"), QStringLiteral("b2065-src-search-stub"));
    addTool(QStringLiteral("src-hist-stub"), QStringLiteral("b2065-src-hist-stub"));
    addTool(QStringLiteral("src-theme-stub"), QStringLiteral("b2065-src-theme-stub"));
    addTool(QStringLiteral("dis-n"), QStringLiteral("b2065-dis-n"));
    addTool(QStringLiteral("copy-tip"), QStringLiteral("b2065-copy-tip"));
    addTool(QStringLiteral("copy-cip"), QStringLiteral("b2065-copy-cip"));
    addTool(QStringLiteral("copy-csp"), QStringLiteral("b2065-copy-csp"));
    addTool(QStringLiteral("copy-regs"), QStringLiteral("b2065-copy-regs"));
    addTool(QStringLiteral("goto-entry"), QStringLiteral("b2065-goto-entry"));
    addTool(QStringLiteral("goto-base"), QStringLiteral("b2065-goto-base"));
    addTool(QStringLiteral("page"), QStringLiteral("b2065-page"));
    addTool(QStringLiteral("a16"), QStringLiteral("b2065-a16"));
    addTool(QStringLiteral("ptr"), QStringLiteral("b2065-ptr"));
    addTool(QStringLiteral("src-fold-stub"), QStringLiteral("b2065-src-fold-stub"));
    addTool(QStringLiteral("src-diff-stub"), QStringLiteral("b2065-src-diff-stub"));
    addTool(QStringLiteral("src-blame-stub"), QStringLiteral("b2065-src-blame-stub"));
    addTool(QStringLiteral("src-inline-stub"), QStringLiteral("b2065-src-inline-stub"));
    addTool(QStringLiteral("src-macro-stub"), QStringLiteral("b2065-src-macro-stub"));
    addTool(QStringLiteral("src-include-stub"), QStringLiteral("b2065-src-include-stub"));
    addTool(QStringLiteral("src-build-stub"), QStringLiteral("b2065-src-build-stub"));
    addTool(QStringLiteral("src-remote-stub"), QStringLiteral("b2065-src-remote-stub"));
    addTool(QStringLiteral("nav-back-stub"), QStringLiteral("b2065-nav-back-stub"));
    addTool(QStringLiteral("nav-fwd-stub"), QStringLiteral("b2065-nav-fwd-stub"));
    addTool(QStringLiteral("nav-hist-stub"), QStringLiteral("b2065-nav-hist-stub"));
    addTool(QStringLiteral("hex-sync-stub"), QStringLiteral("b2065-hex-sync-stub"));
    addTool(QStringLiteral("graph-sync-stub"), QStringLiteral("b2065-graph-sync-stub"));
    addTool(QStringLiteral("stack-sync-stub"), QStringLiteral("b2065-stack-sync-stub"));
    addTool(QStringLiteral("reg-hl-stub"), QStringLiteral("b2065-reg-hl-stub"));
    addTool(QStringLiteral("flag-hl-stub"), QStringLiteral("b2065-flag-hl-stub"));
    addTool(QStringLiteral("fpu-stub"), QStringLiteral("b2065-fpu-stub"));
    addTool(QStringLiteral("xmm-stub"), QStringLiteral("b2065-xmm-stub"));
    addTool(QStringLiteral("seg-stub"), QStringLiteral("b2065-seg-stub"));
    addTool(QStringLiteral("dbg-hint"), QStringLiteral("b2065-dbg-hint"));
    addTool(QStringLiteral("h-count"), QStringLiteral("b2065-h-count"));
    addTool(QStringLiteral("h-type-stub"), QStringLiteral("b2065-h-type-stub"));
    addTool(QStringLiteral("h-close-stub"), QStringLiteral("b2065-h-close-stub"));
    addTool(QStringLiteral("h-dup-stub"), QStringLiteral("b2065-h-dup-stub"));
    addTool(QStringLiteral("ldr-l1"), QStringLiteral("b2065-ldr-l1"));
    addTool(QStringLiteral("ldr-stub"), QStringLiteral("b2065-ldr-stub"));
    addTool(QStringLiteral("teb-tid"), QStringLiteral("b2065-teb-tid"));
    addTool(QStringLiteral("teb-stub"), QStringLiteral("b2065-teb-stub"));
    addTool(QStringLiteral("peb-go"), QStringLiteral("b2065-peb-go"));
    addTool(QStringLiteral("peb-copy"), QStringLiteral("b2065-peb-copy"));
    addTool(QStringLiteral("peb-info"), QStringLiteral("b2065-peb-info"));
    addTool(QStringLiteral("tcp"), QStringLiteral("b2065-tcp"));
    addTool(QStringLiteral("tcp-n"), QStringLiteral("b2065-tcp-n"));
    addTool(QStringLiteral("priv"), QStringLiteral("b2065-priv"));
    addTool(QStringLiteral("priv-n"), QStringLiteral("b2065-priv-n"));
    addTool(QStringLiteral("anti"), QStringLiteral("b2065-anti"));
    addTool(QStringLiteral("tab-n"), QStringLiteral("b2065-tab-n"));
    addTool(QStringLiteral("tab-fz"), QStringLiteral("b2065-tab-fz"));
    addTool(QStringLiteral("tab-ufz"), QStringLiteral("b2065-tab-ufz"));
    addTool(QStringLiteral("tab-ex"), QStringLiteral("b2065-tab-ex"));
    addTool(QStringLiteral("tab-exf"), QStringLiteral("b2065-tab-exf"));
    addTool(QStringLiteral("ref-3"), QStringLiteral("b2065-ref-3"));
    addTool(QStringLiteral("ref-mod"), QStringLiteral("b2065-ref-mod"));
    addTool(QStringLiteral("ref-thr"), QStringLiteral("b2065-ref-thr"));
    addTool(QStringLiteral("mod-n"), QStringLiteral("b2065-mod-n"));
    addTool(QStringLiteral("thr-n"), QStringLiteral("b2065-thr-n"));
    addTool(QStringLiteral("sess-fn"), QStringLiteral("b2065-sess-fn"));
    addTool(QStringLiteral("sess-xr"), QStringLiteral("b2065-sess-xr"));
    addTool(QStringLiteral("patch-log"), QStringLiteral("b2065-patch-log"));
    addTool(QStringLiteral("patch-ex"), QStringLiteral("b2065-patch-ex"));
    addTool(QStringLiteral("h-snap-stub"), QStringLiteral("b2065-h-snap-stub"));
    addTool(QStringLiteral("h-leak-stub"), QStringLiteral("b2065-h-leak-stub"));
    addTool(QStringLiteral("net-udp-stub"), QStringLiteral("b2065-net-udp-stub"));
    addTool(QStringLiteral("net-listen-stub"), QStringLiteral("b2065-net-listen-stub"));
    addTool(QStringLiteral("priv-en-stub"), QStringLiteral("b2065-priv-en-stub"));
    addTool(QStringLiteral("token-stub"), QStringLiteral("b2065-token-stub"));
    addTool(QStringLiteral("job-stub"), QStringLiteral("b2065-job-stub"));
    addTool(QStringLiteral("env-stub"), QStringLiteral("b2065-env-stub"));
    addTool(QStringLiteral("cmd-stub"), QStringLiteral("b2065-cmd-stub"));
    addTool(QStringLiteral("cwd-stub"), QStringLiteral("b2065-cwd-stub"));
    addTool(QStringLiteral("dll-inj-stub"), QStringLiteral("b2065-dll-inj-stub"));
    addTool(QStringLiteral("hook-stub"), QStringLiteral("b2065-hook-stub"));
    addTool(QStringLiteral("win-stub"), QStringLiteral("b2065-win-stub"));
    addTool(QStringLiteral("gdi-stub"), QStringLiteral("b2065-gdi-stub"));
    addTool(QStringLiteral("heap-stub"), QStringLiteral("b2065-heap-stub"));
    addTool(QStringLiteral("fiber-stub"), QStringLiteral("b2065-fiber-stub"));
    addTool(QStringLiteral("批2065索引"), QStringLiteral("b2065-batch2065-index"));
    addTool(QStringLiteral("批2065手测摘要"), QStringLiteral("b2065-help"));
    addTool(QStringLiteral("召回2065"), QStringLiteral("b2065-recall"));
    addTool(QStringLiteral("能力账本2065"), QStringLiteral("b2065-cap"));
    viewMenu->addSeparator();
    addTool(QStringLiteral("批2415索引"), QStringLiteral("b2415-batch2415-index"));
    addTool(QStringLiteral("批2415手测摘要"), QStringLiteral("b2415-help"));
    addTool(QStringLiteral("召回2415"), QStringLiteral("b2415-recall"));
    addTool(QStringLiteral("能力账本2415"), QStringLiteral("b2415-cap"));
    addTool(QStringLiteral("bp-fail"), QStringLiteral("b2415-bp-fail"));
    addTool(QStringLiteral("bp-ok"), QStringLiteral("b2415-bp-ok"));
    addTool(QStringLiteral("bp-mix"), QStringLiteral("b2415-bp-mix"));
    addTool(QStringLiteral("bp-edit"), QStringLiteral("b2415-bp-edit"));
    addTool(QStringLiteral("bp-clear-fail"), QStringLiteral("b2415-bp-clear-fail"));
    addTool(QStringLiteral("bp-reval"), QStringLiteral("b2415-bp-reval"));
    addTool(QStringLiteral("bp-stats"), QStringLiteral("b2415-bp-stats"));
    addTool(QStringLiteral("bp-copy-fail"), QStringLiteral("b2415-bp-copy-fail"));
    addTool(QStringLiteral("bp-copy-ok"), QStringLiteral("b2415-bp-copy-ok"));
    addTool(QStringLiteral("bp-soft1"), QStringLiteral("b2415-bp-soft1"));
    addTool(QStringLiteral("bp-soft0"), QStringLiteral("b2415-bp-soft0"));
    addTool(QStringLiteral("bp-soft-clear"), QStringLiteral("b2415-bp-soft-clear"));
    addTool(QStringLiteral("bp-hw-conds"), QStringLiteral("b2415-bp-hw-conds"));
    addTool(QStringLiteral("bp-soft-conds"), QStringLiteral("b2415-bp-soft-conds"));
    addTool(QStringLiteral("bp-mem-conds"), QStringLiteral("b2415-bp-mem-conds"));
    addTool(QStringLiteral("bp-export-conds"), QStringLiteral("b2415-bp-export-conds"));
    addTool(QStringLiteral("bp-export-all"), QStringLiteral("b2415-bp-export-all"));
    addTool(QStringLiteral("bp-count"), QStringLiteral("b2415-bp-count"));
    addTool(QStringLiteral("bp-refresh"), QStringLiteral("b2415-bp-refresh"));
    addTool(QStringLiteral("bp-toggle"), QStringLiteral("b2415-bp-toggle"));
    addTool(QStringLiteral("bp-soft-here"), QStringLiteral("b2415-bp-soft-here"));
    addTool(QStringLiteral("bp-hw-here"), QStringLiteral("b2415-bp-hw-here"));
    addTool(QStringLiteral("bp-help"), QStringLiteral("b2415-bp-help"));
    addTool(QStringLiteral("bp-red-stub"), QStringLiteral("b2415-bp-red-stub"));
    addTool(QStringLiteral("bp-inline-stub"), QStringLiteral("b2415-bp-inline-stub"));
    addTool(QStringLiteral("bp-import-stub"), QStringLiteral("b2415-bp-import-stub"));
    addTool(QStringLiteral("bp-group-stub"), QStringLiteral("b2415-bp-group-stub"));
    addTool(QStringLiteral("bp-disable-stub"), QStringLiteral("b2415-bp-disable-stub"));
    addTool(QStringLiteral("bp-hit-stub"), QStringLiteral("b2415-bp-hit-stub"));
    addTool(QStringLiteral("bp-log-stub"), QStringLiteral("b2415-bp-log-stub"));
    addTool(QStringLiteral("bp-template"), QStringLiteral("b2415-bp-template"));
    addTool(QStringLiteral("bp-eval"), QStringLiteral("b2415-bp-eval"));
    addTool(QStringLiteral("bp-list"), QStringLiteral("b2415-bp-list"));
    addTool(QStringLiteral("bp-conds-only"), QStringLiteral("b2415-bp-conds-only"));
    addTool(QStringLiteral("bp-set-clip"), QStringLiteral("b2415-bp-set-clip"));
    addTool(QStringLiteral("bp-clear-here"), QStringLiteral("b2415-bp-clear-here"));
    addTool(QStringLiteral("bp-pass-stub"), QStringLiteral("b2415-bp-pass-stub"));
    addTool(QStringLiteral("bp-ui-list-stub"), QStringLiteral("b2415-bp-ui-list-stub"));
    addTool(QStringLiteral("bp-color-stub"), QStringLiteral("b2415-bp-color-stub"));
    addTool(QStringLiteral("bp-sound-stub"), QStringLiteral("b2415-bp-sound-stub"));
    addTool(QStringLiteral("bp-script-stub"), QStringLiteral("b2415-bp-script-stub"));
    addTool(QStringLiteral("bp-remote-stub"), QStringLiteral("b2415-bp-remote-stub"));
    addTool(QStringLiteral("bp-persist-stub"), QStringLiteral("b2415-bp-persist-stub"));
    addTool(QStringLiteral("bp-share-stub"), QStringLiteral("b2415-bp-share-stub"));
    addTool(QStringLiteral("bp-compare-stub"), QStringLiteral("b2415-bp-compare-stub"));
    addTool(QStringLiteral("bp-watch-stub"), QStringLiteral("b2415-bp-watch-stub"));
    addTool(QStringLiteral("bp-thread-stub"), QStringLiteral("b2415-bp-thread-stub"));
    addTool(QStringLiteral("bp-module-stub"), QStringLiteral("b2415-bp-module-stub"));
    addTool(QStringLiteral("bp-once-stub"), QStringLiteral("b2415-bp-once-stub"));
    addTool(QStringLiteral("bp-memory-stub"), QStringLiteral("b2415-bp-memory-stub"));
    addTool(QStringLiteral("tr-show"), QStringLiteral("b2415-tr-show"));
    addTool(QStringLiteral("tr-count"), QStringLiteral("b2415-tr-count"));
    addTool(QStringLiteral("tr-status"), QStringLiteral("b2415-tr-status"));
    addTool(QStringLiteral("tr-start"), QStringLiteral("b2415-tr-start"));
    addTool(QStringLiteral("tr-stop"), QStringLiteral("b2415-tr-stop"));
    addTool(QStringLiteral("tr-toggle"), QStringLiteral("b2415-tr-toggle"));
    addTool(QStringLiteral("tr-clear"), QStringLiteral("b2415-tr-clear"));
    addTool(QStringLiteral("tr-clear-keep"), QStringLiteral("b2415-tr-clear-keep"));
    addTool(QStringLiteral("tr-export"), QStringLiteral("b2415-tr-export"));
    addTool(QStringLiteral("tr-export-mod"), QStringLiteral("b2415-tr-export-mod"));
    addTool(QStringLiteral("tr-copy"), QStringLiteral("b2415-tr-copy"));
    addTool(QStringLiteral("tr-copy-last"), QStringLiteral("b2415-tr-copy-last"));
    addTool(QStringLiteral("tr-last"), QStringLiteral("b2415-tr-last"));
    addTool(QStringLiteral("tr-head"), QStringLiteral("b2415-tr-head"));
    addTool(QStringLiteral("tr-tail"), QStringLiteral("b2415-tr-tail"));
    addTool(QStringLiteral("tr-strip"), QStringLiteral("b2415-tr-strip"));
    addTool(QStringLiteral("tr-cip"), QStringLiteral("b2415-tr-cip"));
    addTool(QStringLiteral("tr-instr"), QStringLiteral("b2415-tr-instr"));
    addTool(QStringLiteral("tr-mod"), QStringLiteral("b2415-tr-mod"));
    addTool(QStringLiteral("tr-filter"), QStringLiteral("b2415-tr-filter"));
    addTool(QStringLiteral("tr-fmod"), QStringLiteral("b2415-tr-fmod"));
    addTool(QStringLiteral("tr-freason"), QStringLiteral("b2415-tr-freason"));
    addTool(QStringLiteral("tr-find-cip"), QStringLiteral("b2415-tr-find-cip"));
    addTool(QStringLiteral("tr-sinstr"), QStringLiteral("b2415-tr-sinstr"));
    addTool(QStringLiteral("tr-unique"), QStringLiteral("b2415-tr-unique"));
    addTool(QStringLiteral("tr-regs-n"), QStringLiteral("b2415-tr-regs-n"));
    addTool(QStringLiteral("tr-cols"), QStringLiteral("b2415-tr-cols"));
    addTool(QStringLiteral("tr-cap"), QStringLiteral("b2415-tr-cap"));
    addTool(QStringLiteral("tr-col-stub"), QStringLiteral("b2415-tr-col-stub"));
    addTool(QStringLiteral("tr-diff-stub"), QStringLiteral("b2415-tr-diff-stub"));
    addTool(QStringLiteral("tr-bm-stub"), QStringLiteral("b2415-tr-bm-stub"));
    addTool(QStringLiteral("tr-graph-stub"), QStringLiteral("b2415-tr-graph-stub"));
    addTool(QStringLiteral("tr-export-csv-stub"), QStringLiteral("b2415-tr-export-csv-stub"));
    addTool(QStringLiteral("tr-filter-reg-stub"), QStringLiteral("b2415-tr-filter-reg-stub"));
    addTool(QStringLiteral("tr-timeline-stub"), QStringLiteral("b2415-tr-timeline-stub"));
    addTool(QStringLiteral("tr-heat-stub"), QStringLiteral("b2415-tr-heat-stub"));
    addTool(QStringLiteral("tr-merge-stub"), QStringLiteral("b2415-tr-merge-stub"));
    addTool(QStringLiteral("tr-live-stub"), QStringLiteral("b2415-tr-live-stub"));
    addTool(QStringLiteral("tr-step-stub"), QStringLiteral("b2415-tr-step-stub"));
    addTool(QStringLiteral("tr-annot-stub"), QStringLiteral("b2415-tr-annot-stub"));
    addTool(QStringLiteral("tr-color-stub"), QStringLiteral("b2415-tr-color-stub"));
    addTool(QStringLiteral("tr-sync-stub"), QStringLiteral("b2415-tr-sync-stub"));
    addTool(QStringLiteral("tr-profile-stub"), QStringLiteral("b2415-tr-profile-stub"));
    addTool(QStringLiteral("tr-call-stub"), QStringLiteral("b2415-tr-call-stub"));
    addTool(QStringLiteral("tr-stack-stub"), QStringLiteral("b2415-tr-stack-stub"));
    addTool(QStringLiteral("tr-mem-stub"), QStringLiteral("b2415-tr-mem-stub"));
    addTool(QStringLiteral("tr-api-stub"), QStringLiteral("b2415-tr-api-stub"));
    addTool(QStringLiteral("tr-except-stub"), QStringLiteral("b2415-tr-except-stub"));
    addTool(QStringLiteral("tr-modload-stub"), QStringLiteral("b2415-tr-modload-stub"));
    addTool(QStringLiteral("tr-thread-stub"), QStringLiteral("b2415-tr-thread-stub"));
    addTool(QStringLiteral("sy-mods"), QStringLiteral("b2415-sy-mods"));
    addTool(QStringLiteral("sy-mod-n"), QStringLiteral("b2415-sy-mod-n"));
    addTool(QStringLiteral("sy-mod-f"), QStringLiteral("b2415-sy-mod-f"));
    addTool(QStringLiteral("sy-bases"), QStringLiteral("b2415-sy-bases"));
    addTool(QStringLiteral("sy-copy-mods"), QStringLiteral("b2415-sy-copy-mods"));
    addTool(QStringLiteral("sy-ref"), QStringLiteral("b2415-sy-ref"));
    addTool(QStringLiteral("sy-tree-d"), QStringLiteral("b2415-sy-tree-d"));
    addTool(QStringLiteral("sy-tree-s"), QStringLiteral("b2415-sy-tree-s"));
    addTool(QStringLiteral("sy-copy-tree"), QStringLiteral("b2415-sy-copy-tree"));
    addTool(QStringLiteral("sy-ftree"), QStringLiteral("b2415-sy-ftree"));
    addTool(QStringLiteral("sy-ex"), QStringLiteral("b2415-sy-ex"));
    addTool(QStringLiteral("sy-ex-n"), QStringLiteral("b2415-sy-ex-n"));
    addTool(QStringLiteral("sy-ex-page"), QStringLiteral("b2415-sy-ex-page"));
    addTool(QStringLiteral("sy-ex-f"), QStringLiteral("b2415-sy-ex-f"));
    addTool(QStringLiteral("sy-ex-head"), QStringLiteral("b2415-sy-ex-head"));
    addTool(QStringLiteral("sy-ex-goto"), QStringLiteral("b2415-sy-ex-goto"));
    addTool(QStringLiteral("sy-eat-n"), QStringLiteral("b2415-sy-eat-n"));
    addTool(QStringLiteral("sy-eat0"), QStringLiteral("b2415-sy-eat0"));
    addTool(QStringLiteral("sy-base"), QStringLiteral("b2415-sy-base"));
    addTool(QStringLiteral("sy-rva"), QStringLiteral("b2415-sy-rva"));
    addTool(QStringLiteral("sy-imp"), QStringLiteral("b2415-sy-imp"));
    addTool(QStringLiteral("sy-iat-n"), QStringLiteral("b2415-sy-iat-n"));
    addTool(QStringLiteral("sy-iat-i"), QStringLiteral("b2415-sy-iat-i"));
    addTool(QStringLiteral("sy-sec"), QStringLiteral("b2415-sy-sec"));
    addTool(QStringLiteral("sy-entry"), QStringLiteral("b2415-sy-entry"));
    addTool(QStringLiteral("sy-tls"), QStringLiteral("b2415-sy-tls"));
    addTool(QStringLiteral("sy-reloc"), QStringLiteral("b2415-sy-reloc"));
    addTool(QStringLiteral("sy-pe"), QStringLiteral("b2415-sy-pe"));
    addTool(QStringLiteral("sy-qtree-stub"), QStringLiteral("b2415-sy-qtree-stub"));
    addTool(QStringLiteral("sy-exp-stub"), QStringLiteral("b2415-sy-exp-stub"));
    addTool(QStringLiteral("sy-search-stub"), QStringLiteral("b2415-sy-search-stub"));
    addTool(QStringLiteral("sy-demangle-stub"), QStringLiteral("b2415-sy-demangle-stub"));
    addTool(QStringLiteral("sy-pdb-stub"), QStringLiteral("b2415-sy-pdb-stub"));
    addTool(QStringLiteral("sy-type-stub"), QStringLiteral("b2415-sy-type-stub"));
    addTool(QStringLiteral("sy-vtable-stub"), QStringLiteral("b2415-sy-vtable-stub"));
    addTool(QStringLiteral("sy-string-stub"), QStringLiteral("b2415-sy-string-stub"));
    addTool(QStringLiteral("sy-xref-stub"), QStringLiteral("b2415-sy-xref-stub"));
    addTool(QStringLiteral("sy-fav-stub"), QStringLiteral("b2415-sy-fav-stub"));
    addTool(QStringLiteral("sy-diff-stub"), QStringLiteral("b2415-sy-diff-stub"));
    addTool(QStringLiteral("sy-map-stub"), QStringLiteral("b2415-sy-map-stub"));
    addTool(QStringLiteral("sy-lib-stub"), QStringLiteral("b2415-sy-lib-stub"));
    addTool(QStringLiteral("sy-delay-stub"), QStringLiteral("b2415-sy-delay-stub"));
    addTool(QStringLiteral("sy-bound-stub"), QStringLiteral("b2415-sy-bound-stub"));
    addTool(QStringLiteral("sy-fwd-stub"), QStringLiteral("b2415-sy-fwd-stub"));
    addTool(QStringLiteral("sy-ord-stub"), QStringLiteral("b2415-sy-ord-stub"));
    addTool(QStringLiteral("sy-rich-stub"), QStringLiteral("b2415-sy-rich-stub"));
    addTool(QStringLiteral("sy-icon-stub"), QStringLiteral("b2415-sy-icon-stub"));
    addTool(QStringLiteral("sy-drag-stub"), QStringLiteral("b2415-sy-drag-stub"));
    addTool(QStringLiteral("sy-multi-stub"), QStringLiteral("b2415-sy-multi-stub"));
    addTool(QStringLiteral("sy-watch-stub"), QStringLiteral("b2415-sy-watch-stub"));
    addTool(QStringLiteral("src-panel"), QStringLiteral("b2415-src-panel"));
    addTool(QStringLiteral("src-hint"), QStringLiteral("b2415-src-hint"));
    addTool(QStringLiteral("src-follow"), QStringLiteral("b2415-src-follow"));
    addTool(QStringLiteral("src-sync"), QStringLiteral("b2415-src-sync"));
    addTool(QStringLiteral("src-copy"), QStringLiteral("b2415-src-copy"));
    addTool(QStringLiteral("src-ccip"), QStringLiteral("b2415-src-ccip"));
    addTool(QStringLiteral("src-status"), QStringLiteral("b2415-src-status"));
    addTool(QStringLiteral("src-path"), QStringLiteral("b2415-src-path"));
    addTool(QStringLiteral("src-empty"), QStringLiteral("b2415-src-empty"));
    addTool(QStringLiteral("src-ref"), QStringLiteral("b2415-src-ref"));
    addTool(QStringLiteral("pdb-stub"), QStringLiteral("b2415-pdb-stub"));
    addTool(QStringLiteral("pdb-path-stub"), QStringLiteral("b2415-pdb-path-stub"));
    addTool(QStringLiteral("src-split-stub"), QStringLiteral("b2415-src-split-stub"));
    addTool(QStringLiteral("src-line-stub"), QStringLiteral("b2415-src-line-stub"));
    addTool(QStringLiteral("src-open-stub"), QStringLiteral("b2415-src-open-stub"));
    addTool(QStringLiteral("src-lang-stub"), QStringLiteral("b2415-src-lang-stub"));
    addTool(QStringLiteral("src-bm-stub"), QStringLiteral("b2415-src-bm-stub"));
    addTool(QStringLiteral("src-search-stub"), QStringLiteral("b2415-src-search-stub"));
    addTool(QStringLiteral("src-hist-stub"), QStringLiteral("b2415-src-hist-stub"));
    addTool(QStringLiteral("src-theme-stub"), QStringLiteral("b2415-src-theme-stub"));
    addTool(QStringLiteral("dis-n"), QStringLiteral("b2415-dis-n"));
    addTool(QStringLiteral("copy-tip"), QStringLiteral("b2415-copy-tip"));
    addTool(QStringLiteral("copy-cip"), QStringLiteral("b2415-copy-cip"));
    addTool(QStringLiteral("copy-csp"), QStringLiteral("b2415-copy-csp"));
    addTool(QStringLiteral("copy-regs"), QStringLiteral("b2415-copy-regs"));
    addTool(QStringLiteral("goto-entry"), QStringLiteral("b2415-goto-entry"));
    addTool(QStringLiteral("goto-base"), QStringLiteral("b2415-goto-base"));
    addTool(QStringLiteral("page"), QStringLiteral("b2415-page"));
    addTool(QStringLiteral("a16"), QStringLiteral("b2415-a16"));
    addTool(QStringLiteral("ptr"), QStringLiteral("b2415-ptr"));
    addTool(QStringLiteral("src-fold-stub"), QStringLiteral("b2415-src-fold-stub"));
    addTool(QStringLiteral("src-diff-stub"), QStringLiteral("b2415-src-diff-stub"));
    addTool(QStringLiteral("src-blame-stub"), QStringLiteral("b2415-src-blame-stub"));
    addTool(QStringLiteral("src-inline-stub"), QStringLiteral("b2415-src-inline-stub"));
    addTool(QStringLiteral("src-macro-stub"), QStringLiteral("b2415-src-macro-stub"));
    addTool(QStringLiteral("src-include-stub"), QStringLiteral("b2415-src-include-stub"));
    addTool(QStringLiteral("src-build-stub"), QStringLiteral("b2415-src-build-stub"));
    addTool(QStringLiteral("src-remote-stub"), QStringLiteral("b2415-src-remote-stub"));
    addTool(QStringLiteral("nav-back-stub"), QStringLiteral("b2415-nav-back-stub"));
    addTool(QStringLiteral("nav-fwd-stub"), QStringLiteral("b2415-nav-fwd-stub"));
    addTool(QStringLiteral("nav-hist-stub"), QStringLiteral("b2415-nav-hist-stub"));
    addTool(QStringLiteral("hex-sync-stub"), QStringLiteral("b2415-hex-sync-stub"));
    addTool(QStringLiteral("graph-sync-stub"), QStringLiteral("b2415-graph-sync-stub"));
    addTool(QStringLiteral("stack-sync-stub"), QStringLiteral("b2415-stack-sync-stub"));
    addTool(QStringLiteral("reg-hl-stub"), QStringLiteral("b2415-reg-hl-stub"));
    addTool(QStringLiteral("flag-hl-stub"), QStringLiteral("b2415-flag-hl-stub"));
    addTool(QStringLiteral("fpu-stub"), QStringLiteral("b2415-fpu-stub"));
    addTool(QStringLiteral("xmm-stub"), QStringLiteral("b2415-xmm-stub"));
    addTool(QStringLiteral("seg-stub"), QStringLiteral("b2415-seg-stub"));
    addTool(QStringLiteral("dbg-hint"), QStringLiteral("b2415-dbg-hint"));
    addTool(QStringLiteral("h-count"), QStringLiteral("b2415-h-count"));
    addTool(QStringLiteral("h-type-stub"), QStringLiteral("b2415-h-type-stub"));
    addTool(QStringLiteral("h-close-stub"), QStringLiteral("b2415-h-close-stub"));
    addTool(QStringLiteral("h-dup-stub"), QStringLiteral("b2415-h-dup-stub"));
    addTool(QStringLiteral("ldr-l1"), QStringLiteral("b2415-ldr-l1"));
    addTool(QStringLiteral("ldr-stub"), QStringLiteral("b2415-ldr-stub"));
    addTool(QStringLiteral("teb-tid"), QStringLiteral("b2415-teb-tid"));
    addTool(QStringLiteral("teb-stub"), QStringLiteral("b2415-teb-stub"));
    addTool(QStringLiteral("peb-go"), QStringLiteral("b2415-peb-go"));
    addTool(QStringLiteral("peb-copy"), QStringLiteral("b2415-peb-copy"));
    addTool(QStringLiteral("peb-info"), QStringLiteral("b2415-peb-info"));
    addTool(QStringLiteral("tcp"), QStringLiteral("b2415-tcp"));
    addTool(QStringLiteral("tcp-n"), QStringLiteral("b2415-tcp-n"));
    addTool(QStringLiteral("priv"), QStringLiteral("b2415-priv"));
    addTool(QStringLiteral("priv-n"), QStringLiteral("b2415-priv-n"));
    addTool(QStringLiteral("anti"), QStringLiteral("b2415-anti"));
    addTool(QStringLiteral("tab-n"), QStringLiteral("b2415-tab-n"));
    addTool(QStringLiteral("tab-fz"), QStringLiteral("b2415-tab-fz"));
    addTool(QStringLiteral("tab-ufz"), QStringLiteral("b2415-tab-ufz"));
    addTool(QStringLiteral("tab-ex"), QStringLiteral("b2415-tab-ex"));
    addTool(QStringLiteral("tab-exf"), QStringLiteral("b2415-tab-exf"));
    addTool(QStringLiteral("ref-3"), QStringLiteral("b2415-ref-3"));
    addTool(QStringLiteral("ref-mod"), QStringLiteral("b2415-ref-mod"));
    addTool(QStringLiteral("ref-thr"), QStringLiteral("b2415-ref-thr"));
    addTool(QStringLiteral("mod-n"), QStringLiteral("b2415-mod-n"));
    addTool(QStringLiteral("thr-n"), QStringLiteral("b2415-thr-n"));
    addTool(QStringLiteral("sess-fn"), QStringLiteral("b2415-sess-fn"));
    addTool(QStringLiteral("sess-xr"), QStringLiteral("b2415-sess-xr"));
    addTool(QStringLiteral("patch-log"), QStringLiteral("b2415-patch-log"));
    addTool(QStringLiteral("patch-ex"), QStringLiteral("b2415-patch-ex"));
    addTool(QStringLiteral("h-snap-stub"), QStringLiteral("b2415-h-snap-stub"));
    addTool(QStringLiteral("h-leak-stub"), QStringLiteral("b2415-h-leak-stub"));
    addTool(QStringLiteral("net-udp-stub"), QStringLiteral("b2415-net-udp-stub"));
    addTool(QStringLiteral("net-listen-stub"), QStringLiteral("b2415-net-listen-stub"));
    addTool(QStringLiteral("priv-en-stub"), QStringLiteral("b2415-priv-en-stub"));
    addTool(QStringLiteral("token-stub"), QStringLiteral("b2415-token-stub"));
    addTool(QStringLiteral("job-stub"), QStringLiteral("b2415-job-stub"));
    addTool(QStringLiteral("env-stub"), QStringLiteral("b2415-env-stub"));
    addTool(QStringLiteral("cmd-stub"), QStringLiteral("b2415-cmd-stub"));
    addTool(QStringLiteral("cwd-stub"), QStringLiteral("b2415-cwd-stub"));
    addTool(QStringLiteral("dll-inj-stub"), QStringLiteral("b2415-dll-inj-stub"));
    addTool(QStringLiteral("hook-stub"), QStringLiteral("b2415-hook-stub"));
    addTool(QStringLiteral("win-stub"), QStringLiteral("b2415-win-stub"));
    addTool(QStringLiteral("gdi-stub"), QStringLiteral("b2415-gdi-stub"));
    addTool(QStringLiteral("heap-stub"), QStringLiteral("b2415-heap-stub"));
    addTool(QStringLiteral("fiber-stub"), QStringLiteral("b2415-fiber-stub"));
    addTool(QStringLiteral("红字L1-01"), QStringLiteral("b2415-x-rh-01"));
    addTool(QStringLiteral("红字L1-02"), QStringLiteral("b2415-x-rh-02"));
    addTool(QStringLiteral("红字L1-03"), QStringLiteral("b2415-x-rh-03"));
    addTool(QStringLiteral("红字L1-04"), QStringLiteral("b2415-x-rh-04"));
    addTool(QStringLiteral("红字L1-05"), QStringLiteral("b2415-x-rh-05"));
    addTool(QStringLiteral("红字L1-06"), QStringLiteral("b2415-x-rh-06"));
    addTool(QStringLiteral("红字L1-07"), QStringLiteral("b2415-x-rh-07"));
    addTool(QStringLiteral("红字L1-08"), QStringLiteral("b2415-x-rh-08"));
    addTool(QStringLiteral("红字L1-09"), QStringLiteral("b2415-x-rh-09"));
    addTool(QStringLiteral("红字L1-10"), QStringLiteral("b2415-x-rh-10"));
    addTool(QStringLiteral("红字L1-11"), QStringLiteral("b2415-x-rh-11"));
    addTool(QStringLiteral("红字L1-12"), QStringLiteral("b2415-x-rh-12"));
    addTool(QStringLiteral("红字L1-13"), QStringLiteral("b2415-x-rh-13"));
    addTool(QStringLiteral("红字L1-14"), QStringLiteral("b2415-x-rh-14"));
    addTool(QStringLiteral("红字L1-15"), QStringLiteral("b2415-x-rh-15"));
    addTool(QStringLiteral("红字L1-16"), QStringLiteral("b2415-x-rh-16"));
    addTool(QStringLiteral("红字L1-17"), QStringLiteral("b2415-x-rh-17"));
    addTool(QStringLiteral("红字L1-18"), QStringLiteral("b2415-x-rh-18"));
    addTool(QStringLiteral("红字L1-19"), QStringLiteral("b2415-x-rh-19"));
    addTool(QStringLiteral("红字L1-20"), QStringLiteral("b2415-x-rh-20"));
    addTool(QStringLiteral("Trace列L1-01"), QStringLiteral("b2415-x-trcol-01"));
    addTool(QStringLiteral("Trace列L1-02"), QStringLiteral("b2415-x-trcol-02"));
    addTool(QStringLiteral("Trace列L1-03"), QStringLiteral("b2415-x-trcol-03"));
    addTool(QStringLiteral("Trace列L1-04"), QStringLiteral("b2415-x-trcol-04"));
    addTool(QStringLiteral("Trace列L1-05"), QStringLiteral("b2415-x-trcol-05"));
    addTool(QStringLiteral("Trace列L1-06"), QStringLiteral("b2415-x-trcol-06"));
    addTool(QStringLiteral("Trace列L1-07"), QStringLiteral("b2415-x-trcol-07"));
    addTool(QStringLiteral("Trace列L1-08"), QStringLiteral("b2415-x-trcol-08"));
    addTool(QStringLiteral("Trace列L1-09"), QStringLiteral("b2415-x-trcol-09"));
    addTool(QStringLiteral("Trace列L1-10"), QStringLiteral("b2415-x-trcol-10"));
    addTool(QStringLiteral("Trace列L1-11"), QStringLiteral("b2415-x-trcol-11"));
    addTool(QStringLiteral("Trace列L1-12"), QStringLiteral("b2415-x-trcol-12"));
    addTool(QStringLiteral("Trace列L1-13"), QStringLiteral("b2415-x-trcol-13"));
    addTool(QStringLiteral("Trace列L1-14"), QStringLiteral("b2415-x-trcol-14"));
    addTool(QStringLiteral("Trace列L1-15"), QStringLiteral("b2415-x-trcol-15"));
    addTool(QStringLiteral("QTree符号L1-01"), QStringLiteral("b2415-x-qtree-01"));
    addTool(QStringLiteral("QTree符号L1-02"), QStringLiteral("b2415-x-qtree-02"));
    addTool(QStringLiteral("QTree符号L1-03"), QStringLiteral("b2415-x-qtree-03"));
    addTool(QStringLiteral("QTree符号L1-04"), QStringLiteral("b2415-x-qtree-04"));
    addTool(QStringLiteral("QTree符号L1-05"), QStringLiteral("b2415-x-qtree-05"));
    addTool(QStringLiteral("QTree符号L1-06"), QStringLiteral("b2415-x-qtree-06"));
    addTool(QStringLiteral("QTree符号L1-07"), QStringLiteral("b2415-x-qtree-07"));
    addTool(QStringLiteral("QTree符号L1-08"), QStringLiteral("b2415-x-qtree-08"));
    addTool(QStringLiteral("QTree符号L1-09"), QStringLiteral("b2415-x-qtree-09"));
    addTool(QStringLiteral("QTree符号L1-10"), QStringLiteral("b2415-x-qtree-10"));
    addTool(QStringLiteral("QTree符号L1-11"), QStringLiteral("b2415-x-qtree-11"));
    addTool(QStringLiteral("QTree符号L1-12"), QStringLiteral("b2415-x-qtree-12"));
    addTool(QStringLiteral("QTree符号L1-13"), QStringLiteral("b2415-x-qtree-13"));
    addTool(QStringLiteral("QTree符号L1-14"), QStringLiteral("b2415-x-qtree-14"));
    addTool(QStringLiteral("QTree符号L1-15"), QStringLiteral("b2415-x-qtree-15"));
    addTool(QStringLiteral("断点面板L1-01"), QStringLiteral("b2415-w-bp-01"));
    addTool(QStringLiteral("断点面板L1-02"), QStringLiteral("b2415-w-bp-02"));
    addTool(QStringLiteral("断点面板L1-03"), QStringLiteral("b2415-w-bp-03"));
    addTool(QStringLiteral("断点面板L1-04"), QStringLiteral("b2415-w-bp-04"));
    addTool(QStringLiteral("断点面板L1-05"), QStringLiteral("b2415-w-bp-05"));
    addTool(QStringLiteral("断点面板L1-06"), QStringLiteral("b2415-w-bp-06"));
    addTool(QStringLiteral("断点面板L1-07"), QStringLiteral("b2415-w-bp-07"));
    addTool(QStringLiteral("断点面板L1-08"), QStringLiteral("b2415-w-bp-08"));
    addTool(QStringLiteral("断点面板L1-09"), QStringLiteral("b2415-w-bp-09"));
    addTool(QStringLiteral("断点面板L1-10"), QStringLiteral("b2415-w-bp-10"));
    addTool(QStringLiteral("Trace面板L1-01"), QStringLiteral("b2415-w-tr-01"));
    addTool(QStringLiteral("Trace面板L1-02"), QStringLiteral("b2415-w-tr-02"));
    addTool(QStringLiteral("Trace面板L1-03"), QStringLiteral("b2415-w-tr-03"));
    addTool(QStringLiteral("Trace面板L1-04"), QStringLiteral("b2415-w-tr-04"));
    addTool(QStringLiteral("Trace面板L1-05"), QStringLiteral("b2415-w-tr-05"));
    addTool(QStringLiteral("Trace面板L1-06"), QStringLiteral("b2415-w-tr-06"));
    addTool(QStringLiteral("Trace面板L1-07"), QStringLiteral("b2415-w-tr-07"));
    addTool(QStringLiteral("Trace面板L1-08"), QStringLiteral("b2415-w-tr-08"));
    addTool(QStringLiteral("符号面板L1-01"), QStringLiteral("b2415-w-sym-01"));
    addTool(QStringLiteral("符号面板L1-02"), QStringLiteral("b2415-w-sym-02"));
    addTool(QStringLiteral("符号面板L1-03"), QStringLiteral("b2415-w-sym-03"));
    addTool(QStringLiteral("符号面板L1-04"), QStringLiteral("b2415-w-sym-04"));
    addTool(QStringLiteral("符号面板L1-05"), QStringLiteral("b2415-w-sym-05"));
    addTool(QStringLiteral("符号面板L1-06"), QStringLiteral("b2415-w-sym-06"));
    addTool(QStringLiteral("符号面板L1-07"), QStringLiteral("b2415-w-sym-07"));
    addTool(QStringLiteral("符号面板L1-08"), QStringLiteral("b2415-w-sym-08"));
    addTool(QStringLiteral("PDB面板L1-01"), QStringLiteral("b2415-w-pdb-01"));
    addTool(QStringLiteral("PDB面板L1-02"), QStringLiteral("b2415-w-pdb-02"));
    addTool(QStringLiteral("PDB面板L1-03"), QStringLiteral("b2415-w-pdb-03"));
    addTool(QStringLiteral("PDB面板L1-04"), QStringLiteral("b2415-w-pdb-04"));
    addTool(QStringLiteral("PDB面板L1-05"), QStringLiteral("b2415-w-pdb-05"));
    addTool(QStringLiteral("PDB面板L1-06"), QStringLiteral("b2415-w-pdb-06"));
    addTool(QStringLiteral("源码面板L1-01"), QStringLiteral("b2415-w-src-01"));
    addTool(QStringLiteral("源码面板L1-02"), QStringLiteral("b2415-w-src-02"));
    addTool(QStringLiteral("源码面板L1-03"), QStringLiteral("b2415-w-src-03"));
    addTool(QStringLiteral("源码面板L1-04"), QStringLiteral("b2415-w-src-04"));
    addTool(QStringLiteral("源码面板L1-05"), QStringLiteral("b2415-w-src-05"));
    addTool(QStringLiteral("源码面板L1-06"), QStringLiteral("b2415-w-src-06"));
    addTool(QStringLiteral("内存面板L1-01"), QStringLiteral("b2415-w-mem-01"));
    addTool(QStringLiteral("内存面板L1-02"), QStringLiteral("b2415-w-mem-02"));
    addTool(QStringLiteral("内存面板L1-03"), QStringLiteral("b2415-w-mem-03"));
    addTool(QStringLiteral("内存面板L1-04"), QStringLiteral("b2415-w-mem-04"));
    addTool(QStringLiteral("内存面板L1-05"), QStringLiteral("b2415-w-mem-05"));
    addTool(QStringLiteral("内存面板L1-06"), QStringLiteral("b2415-w-mem-06"));
    addTool(QStringLiteral("壳态提示L1-01"), QStringLiteral("b2415-w-ux-01"));
    addTool(QStringLiteral("壳态提示L1-02"), QStringLiteral("b2415-w-ux-02"));
    addTool(QStringLiteral("壳态提示L1-03"), QStringLiteral("b2415-w-ux-03"));
    addTool(QStringLiteral("壳态提示L1-04"), QStringLiteral("b2415-w-ux-04"));
    addTool(QStringLiteral("壳态提示L1-05"), QStringLiteral("b2415-w-ux-05"));
    addTool(QStringLiteral("壳态提示L1-06"), QStringLiteral("b2415-w-ux-06"));
    addTool(QStringLiteral("红字L1-01"), QStringLiteral("b2065-x-rh-01"));
    addTool(QStringLiteral("红字L1-02"), QStringLiteral("b2065-x-rh-02"));
    addTool(QStringLiteral("红字L1-03"), QStringLiteral("b2065-x-rh-03"));
    addTool(QStringLiteral("红字L1-04"), QStringLiteral("b2065-x-rh-04"));
    addTool(QStringLiteral("红字L1-05"), QStringLiteral("b2065-x-rh-05"));
    addTool(QStringLiteral("红字L1-06"), QStringLiteral("b2065-x-rh-06"));
    addTool(QStringLiteral("红字L1-07"), QStringLiteral("b2065-x-rh-07"));
    addTool(QStringLiteral("红字L1-08"), QStringLiteral("b2065-x-rh-08"));
    addTool(QStringLiteral("红字L1-09"), QStringLiteral("b2065-x-rh-09"));
    addTool(QStringLiteral("红字L1-10"), QStringLiteral("b2065-x-rh-10"));
    addTool(QStringLiteral("红字L1-11"), QStringLiteral("b2065-x-rh-11"));
    addTool(QStringLiteral("红字L1-12"), QStringLiteral("b2065-x-rh-12"));
    addTool(QStringLiteral("红字L1-13"), QStringLiteral("b2065-x-rh-13"));
    addTool(QStringLiteral("红字L1-14"), QStringLiteral("b2065-x-rh-14"));
    addTool(QStringLiteral("红字L1-15"), QStringLiteral("b2065-x-rh-15"));
    addTool(QStringLiteral("红字L1-16"), QStringLiteral("b2065-x-rh-16"));
    addTool(QStringLiteral("红字L1-17"), QStringLiteral("b2065-x-rh-17"));
    addTool(QStringLiteral("红字L1-18"), QStringLiteral("b2065-x-rh-18"));
    addTool(QStringLiteral("红字L1-19"), QStringLiteral("b2065-x-rh-19"));
    addTool(QStringLiteral("红字L1-20"), QStringLiteral("b2065-x-rh-20"));
    addTool(QStringLiteral("Trace列L1-01"), QStringLiteral("b2065-x-trcol-01"));
    addTool(QStringLiteral("Trace列L1-02"), QStringLiteral("b2065-x-trcol-02"));
    addTool(QStringLiteral("Trace列L1-03"), QStringLiteral("b2065-x-trcol-03"));
    addTool(QStringLiteral("Trace列L1-04"), QStringLiteral("b2065-x-trcol-04"));
    addTool(QStringLiteral("Trace列L1-05"), QStringLiteral("b2065-x-trcol-05"));
    addTool(QStringLiteral("Trace列L1-06"), QStringLiteral("b2065-x-trcol-06"));
    addTool(QStringLiteral("Trace列L1-07"), QStringLiteral("b2065-x-trcol-07"));
    addTool(QStringLiteral("Trace列L1-08"), QStringLiteral("b2065-x-trcol-08"));
    addTool(QStringLiteral("Trace列L1-09"), QStringLiteral("b2065-x-trcol-09"));
    addTool(QStringLiteral("Trace列L1-10"), QStringLiteral("b2065-x-trcol-10"));
    addTool(QStringLiteral("Trace列L1-11"), QStringLiteral("b2065-x-trcol-11"));
    addTool(QStringLiteral("Trace列L1-12"), QStringLiteral("b2065-x-trcol-12"));
    addTool(QStringLiteral("Trace列L1-13"), QStringLiteral("b2065-x-trcol-13"));
    addTool(QStringLiteral("Trace列L1-14"), QStringLiteral("b2065-x-trcol-14"));
    addTool(QStringLiteral("Trace列L1-15"), QStringLiteral("b2065-x-trcol-15"));
    addTool(QStringLiteral("QTree符号L1-01"), QStringLiteral("b2065-x-qtree-01"));
    addTool(QStringLiteral("QTree符号L1-02"), QStringLiteral("b2065-x-qtree-02"));
    addTool(QStringLiteral("QTree符号L1-03"), QStringLiteral("b2065-x-qtree-03"));
    addTool(QStringLiteral("QTree符号L1-04"), QStringLiteral("b2065-x-qtree-04"));
    addTool(QStringLiteral("QTree符号L1-05"), QStringLiteral("b2065-x-qtree-05"));
    addTool(QStringLiteral("QTree符号L1-06"), QStringLiteral("b2065-x-qtree-06"));
    addTool(QStringLiteral("QTree符号L1-07"), QStringLiteral("b2065-x-qtree-07"));
    addTool(QStringLiteral("QTree符号L1-08"), QStringLiteral("b2065-x-qtree-08"));
    addTool(QStringLiteral("QTree符号L1-09"), QStringLiteral("b2065-x-qtree-09"));
    addTool(QStringLiteral("QTree符号L1-10"), QStringLiteral("b2065-x-qtree-10"));
    addTool(QStringLiteral("QTree符号L1-11"), QStringLiteral("b2065-x-qtree-11"));
    addTool(QStringLiteral("QTree符号L1-12"), QStringLiteral("b2065-x-qtree-12"));
    addTool(QStringLiteral("QTree符号L1-13"), QStringLiteral("b2065-x-qtree-13"));
    addTool(QStringLiteral("QTree符号L1-14"), QStringLiteral("b2065-x-qtree-14"));
    addTool(QStringLiteral("QTree符号L1-15"), QStringLiteral("b2065-x-qtree-15"));
    addTool(QStringLiteral("PDBL1-01"), QStringLiteral("b2065-x-pdb-01"));
    addTool(QStringLiteral("PDBL1-02"), QStringLiteral("b2065-x-pdb-02"));
    addTool(QStringLiteral("PDBL1-03"), QStringLiteral("b2065-x-pdb-03"));
    addTool(QStringLiteral("PDBL1-04"), QStringLiteral("b2065-x-pdb-04"));
    addTool(QStringLiteral("PDBL1-05"), QStringLiteral("b2065-x-pdb-05"));
    addTool(QStringLiteral("PDBL1-06"), QStringLiteral("b2065-x-pdb-06"));
    addTool(QStringLiteral("PDBL1-07"), QStringLiteral("b2065-x-pdb-07"));
    addTool(QStringLiteral("PDBL1-08"), QStringLiteral("b2065-x-pdb-08"));
    addTool(QStringLiteral("PDBL1-09"), QStringLiteral("b2065-x-pdb-09"));
    addTool(QStringLiteral("PDBL1-10"), QStringLiteral("b2065-x-pdb-10"));
    addTool(QStringLiteral("PDBL1-11"), QStringLiteral("b2065-x-pdb-11"));
    addTool(QStringLiteral("PDBL1-12"), QStringLiteral("b2065-x-pdb-12"));
    addTool(QStringLiteral("PDBL1-13"), QStringLiteral("b2065-x-pdb-13"));
    addTool(QStringLiteral("PDBL1-14"), QStringLiteral("b2065-x-pdb-14"));
    addTool(QStringLiteral("PDBL1-15"), QStringLiteral("b2065-x-pdb-15"));
    addTool(QStringLiteral("源码窗L1-01"), QStringLiteral("b2065-x-src-01"));
    addTool(QStringLiteral("源码窗L1-02"), QStringLiteral("b2065-x-src-02"));
    addTool(QStringLiteral("源码窗L1-03"), QStringLiteral("b2065-x-src-03"));
    addTool(QStringLiteral("源码窗L1-04"), QStringLiteral("b2065-x-src-04"));
    addTool(QStringLiteral("源码窗L1-05"), QStringLiteral("b2065-x-src-05"));
    addTool(QStringLiteral("源码窗L1-06"), QStringLiteral("b2065-x-src-06"));
    addTool(QStringLiteral("源码窗L1-07"), QStringLiteral("b2065-x-src-07"));
    addTool(QStringLiteral("源码窗L1-08"), QStringLiteral("b2065-x-src-08"));
    addTool(QStringLiteral("源码窗L1-09"), QStringLiteral("b2065-x-src-09"));
    addTool(QStringLiteral("源码窗L1-10"), QStringLiteral("b2065-x-src-10"));
    addTool(QStringLiteral("句柄类型L1-01"), QStringLiteral("b2065-x-hnd-01"));
    addTool(QStringLiteral("句柄类型L1-02"), QStringLiteral("b2065-x-hnd-02"));
    addTool(QStringLiteral("句柄类型L1-03"), QStringLiteral("b2065-x-hnd-03"));
    addTool(QStringLiteral("句柄类型L1-04"), QStringLiteral("b2065-x-hnd-04"));
    addTool(QStringLiteral("句柄类型L1-05"), QStringLiteral("b2065-x-hnd-05"));
    addTool(QStringLiteral("句柄类型L1-06"), QStringLiteral("b2065-x-hnd-06"));
    addTool(QStringLiteral("句柄类型L1-07"), QStringLiteral("b2065-x-hnd-07"));
    addTool(QStringLiteral("句柄类型L1-08"), QStringLiteral("b2065-x-hnd-08"));
    addTool(QStringLiteral("句柄类型L1-09"), QStringLiteral("b2065-x-hnd-09"));
    addTool(QStringLiteral("句柄类型L1-10"), QStringLiteral("b2065-x-hnd-10"));
    addTool(QStringLiteral("LDR模块L1-01"), QStringLiteral("b2065-x-ldr-01"));
    addTool(QStringLiteral("LDR模块L1-02"), QStringLiteral("b2065-x-ldr-02"));
    addTool(QStringLiteral("LDR模块L1-03"), QStringLiteral("b2065-x-ldr-03"));
    addTool(QStringLiteral("LDR模块L1-04"), QStringLiteral("b2065-x-ldr-04"));
    addTool(QStringLiteral("LDR模块L1-05"), QStringLiteral("b2065-x-ldr-05"));
    addTool(QStringLiteral("LDR模块L1-06"), QStringLiteral("b2065-x-ldr-06"));
    addTool(QStringLiteral("LDR模块L1-07"), QStringLiteral("b2065-x-ldr-07"));
    addTool(QStringLiteral("LDR模块L1-08"), QStringLiteral("b2065-x-ldr-08"));
    addTool(QStringLiteral("LDR模块L1-09"), QStringLiteral("b2065-x-ldr-09"));
    addTool(QStringLiteral("LDR模块L1-10"), QStringLiteral("b2065-x-ldr-10"));
    addTool(QStringLiteral("TEB视图L1-01"), QStringLiteral("b2065-x-teb-01"));
    addTool(QStringLiteral("TEB视图L1-02"), QStringLiteral("b2065-x-teb-02"));
    addTool(QStringLiteral("TEB视图L1-03"), QStringLiteral("b2065-x-teb-03"));
    addTool(QStringLiteral("TEB视图L1-04"), QStringLiteral("b2065-x-teb-04"));
    addTool(QStringLiteral("TEB视图L1-05"), QStringLiteral("b2065-x-teb-05"));
    addTool(QStringLiteral("条件红字L1-01"), QStringLiteral("b2065-y-cond-01"));
    addTool(QStringLiteral("条件红字L1-02"), QStringLiteral("b2065-y-cond-02"));
    addTool(QStringLiteral("条件红字L1-03"), QStringLiteral("b2065-y-cond-03"));
    addTool(QStringLiteral("条件红字L1-04"), QStringLiteral("b2065-y-cond-04"));
    addTool(QStringLiteral("条件红字L1-05"), QStringLiteral("b2065-y-cond-05"));
    addTool(QStringLiteral("条件红字L1-06"), QStringLiteral("b2065-y-cond-06"));
    addTool(QStringLiteral("条件红字L1-07"), QStringLiteral("b2065-y-cond-07"));
    addTool(QStringLiteral("条件红字L1-08"), QStringLiteral("b2065-y-cond-08"));
    addTool(QStringLiteral("条件红字L1-09"), QStringLiteral("b2065-y-cond-09"));
    addTool(QStringLiteral("条件红字L1-10"), QStringLiteral("b2065-y-cond-10"));
    addTool(QStringLiteral("条件红字L1-11"), QStringLiteral("b2065-y-cond-11"));
    addTool(QStringLiteral("条件红字L1-12"), QStringLiteral("b2065-y-cond-12"));
    addTool(QStringLiteral("条件红字L1-13"), QStringLiteral("b2065-y-cond-13"));
    addTool(QStringLiteral("条件红字L1-14"), QStringLiteral("b2065-y-cond-14"));
    addTool(QStringLiteral("条件红字L1-15"), QStringLiteral("b2065-y-cond-15"));
    addTool(QStringLiteral("条件红字L1-16"), QStringLiteral("b2065-y-cond-16"));
    addTool(QStringLiteral("条件红字L1-17"), QStringLiteral("b2065-y-cond-17"));
    addTool(QStringLiteral("条件红字L1-18"), QStringLiteral("b2065-y-cond-18"));
    addTool(QStringLiteral("条件红字L1-19"), QStringLiteral("b2065-y-cond-19"));
    addTool(QStringLiteral("条件红字L1-20"), QStringLiteral("b2065-y-cond-20"));
    addTool(QStringLiteral("条件红字L1-21"), QStringLiteral("b2065-y-cond-21"));
    addTool(QStringLiteral("条件红字L1-22"), QStringLiteral("b2065-y-cond-22"));
    addTool(QStringLiteral("条件红字L1-23"), QStringLiteral("b2065-y-cond-23"));
    addTool(QStringLiteral("条件红字L1-24"), QStringLiteral("b2065-y-cond-24"));
    addTool(QStringLiteral("条件红字L1-25"), QStringLiteral("b2065-y-cond-25"));
    addTool(QStringLiteral("Trace配置L1-01"), QStringLiteral("b2065-y-trcfg-01"));
    addTool(QStringLiteral("Trace配置L1-02"), QStringLiteral("b2065-y-trcfg-02"));
    addTool(QStringLiteral("Trace配置L1-03"), QStringLiteral("b2065-y-trcfg-03"));
    addTool(QStringLiteral("Trace配置L1-04"), QStringLiteral("b2065-y-trcfg-04"));
    addTool(QStringLiteral("Trace配置L1-05"), QStringLiteral("b2065-y-trcfg-05"));
    addTool(QStringLiteral("Trace配置L1-06"), QStringLiteral("b2065-y-trcfg-06"));
    addTool(QStringLiteral("Trace配置L1-07"), QStringLiteral("b2065-y-trcfg-07"));
    addTool(QStringLiteral("Trace配置L1-08"), QStringLiteral("b2065-y-trcfg-08"));
    addTool(QStringLiteral("Trace配置L1-09"), QStringLiteral("b2065-y-trcfg-09"));
    addTool(QStringLiteral("Trace配置L1-10"), QStringLiteral("b2065-y-trcfg-10"));
    addTool(QStringLiteral("Trace配置L1-11"), QStringLiteral("b2065-y-trcfg-11"));
    addTool(QStringLiteral("Trace配置L1-12"), QStringLiteral("b2065-y-trcfg-12"));
    addTool(QStringLiteral("Trace配置L1-13"), QStringLiteral("b2065-y-trcfg-13"));
    addTool(QStringLiteral("Trace配置L1-14"), QStringLiteral("b2065-y-trcfg-14"));
    addTool(QStringLiteral("Trace配置L1-15"), QStringLiteral("b2065-y-trcfg-15"));
    addTool(QStringLiteral("Trace配置L1-16"), QStringLiteral("b2065-y-trcfg-16"));
    addTool(QStringLiteral("Trace配置L1-17"), QStringLiteral("b2065-y-trcfg-17"));
    addTool(QStringLiteral("Trace配置L1-18"), QStringLiteral("b2065-y-trcfg-18"));
    addTool(QStringLiteral("Trace配置L1-19"), QStringLiteral("b2065-y-trcfg-19"));
    addTool(QStringLiteral("Trace配置L1-20"), QStringLiteral("b2065-y-trcfg-20"));
    addTool(QStringLiteral("符号树真接L1-01"), QStringLiteral("b2065-y-sym-01"));
    addTool(QStringLiteral("符号树真接L1-02"), QStringLiteral("b2065-y-sym-02"));
    addTool(QStringLiteral("符号树真接L1-03"), QStringLiteral("b2065-y-sym-03"));
    addTool(QStringLiteral("符号树真接L1-04"), QStringLiteral("b2065-y-sym-04"));
    addTool(QStringLiteral("符号树真接L1-05"), QStringLiteral("b2065-y-sym-05"));
    addTool(QStringLiteral("符号树真接L1-06"), QStringLiteral("b2065-y-sym-06"));
    addTool(QStringLiteral("符号树真接L1-07"), QStringLiteral("b2065-y-sym-07"));
    addTool(QStringLiteral("符号树真接L1-08"), QStringLiteral("b2065-y-sym-08"));
    addTool(QStringLiteral("符号树真接L1-09"), QStringLiteral("b2065-y-sym-09"));
    addTool(QStringLiteral("符号树真接L1-10"), QStringLiteral("b2065-y-sym-10"));
    addTool(QStringLiteral("符号树真接L1-11"), QStringLiteral("b2065-y-sym-11"));
    addTool(QStringLiteral("符号树真接L1-12"), QStringLiteral("b2065-y-sym-12"));
    addTool(QStringLiteral("符号树真接L1-13"), QStringLiteral("b2065-y-sym-13"));
    addTool(QStringLiteral("符号树真接L1-14"), QStringLiteral("b2065-y-sym-14"));
    addTool(QStringLiteral("符号树真接L1-15"), QStringLiteral("b2065-y-sym-15"));
    addTool(QStringLiteral("符号树真接L1-16"), QStringLiteral("b2065-y-sym-16"));
    addTool(QStringLiteral("符号树真接L1-17"), QStringLiteral("b2065-y-sym-17"));
    addTool(QStringLiteral("符号树真接L1-18"), QStringLiteral("b2065-y-sym-18"));
    addTool(QStringLiteral("符号树真接L1-19"), QStringLiteral("b2065-y-sym-19"));
    addTool(QStringLiteral("符号树真接L1-20"), QStringLiteral("b2065-y-sym-20"));
    addTool(QStringLiteral("PDB深链L1-01"), QStringLiteral("b2065-y-pdb2-01"));
    addTool(QStringLiteral("PDB深链L1-02"), QStringLiteral("b2065-y-pdb2-02"));
    addTool(QStringLiteral("PDB深链L1-03"), QStringLiteral("b2065-y-pdb2-03"));
    addTool(QStringLiteral("PDB深链L1-04"), QStringLiteral("b2065-y-pdb2-04"));
    addTool(QStringLiteral("PDB深链L1-05"), QStringLiteral("b2065-y-pdb2-05"));
    addTool(QStringLiteral("PDB深链L1-06"), QStringLiteral("b2065-y-pdb2-06"));
    addTool(QStringLiteral("PDB深链L1-07"), QStringLiteral("b2065-y-pdb2-07"));
    addTool(QStringLiteral("PDB深链L1-08"), QStringLiteral("b2065-y-pdb2-08"));
    addTool(QStringLiteral("PDB深链L1-09"), QStringLiteral("b2065-y-pdb2-09"));
    addTool(QStringLiteral("PDB深链L1-10"), QStringLiteral("b2065-y-pdb2-10"));
    addTool(QStringLiteral("PDB深链L1-11"), QStringLiteral("b2065-y-pdb2-11"));
    addTool(QStringLiteral("PDB深链L1-12"), QStringLiteral("b2065-y-pdb2-12"));
    addTool(QStringLiteral("PDB深链L1-13"), QStringLiteral("b2065-y-pdb2-13"));
    addTool(QStringLiteral("PDB深链L1-14"), QStringLiteral("b2065-y-pdb2-14"));
    addTool(QStringLiteral("PDB深链L1-15"), QStringLiteral("b2065-y-pdb2-15"));
    addTool(QStringLiteral("PDB深链L1-16"), QStringLiteral("b2065-y-pdb2-16"));
    addTool(QStringLiteral("PDB深链L1-17"), QStringLiteral("b2065-y-pdb2-17"));
    addTool(QStringLiteral("PDB深链L1-18"), QStringLiteral("b2065-y-pdb2-18"));
    addTool(QStringLiteral("PDB深链L1-19"), QStringLiteral("b2065-y-pdb2-19"));
    addTool(QStringLiteral("PDB深链L1-20"), QStringLiteral("b2065-y-pdb2-20"));
    addTool(QStringLiteral("源码映射L1-01"), QStringLiteral("b2065-y-src2-01"));
    addTool(QStringLiteral("源码映射L1-02"), QStringLiteral("b2065-y-src2-02"));
    addTool(QStringLiteral("源码映射L1-03"), QStringLiteral("b2065-y-src2-03"));
    addTool(QStringLiteral("源码映射L1-04"), QStringLiteral("b2065-y-src2-04"));
    addTool(QStringLiteral("源码映射L1-05"), QStringLiteral("b2065-y-src2-05"));
    addTool(QStringLiteral("源码映射L1-06"), QStringLiteral("b2065-y-src2-06"));
    addTool(QStringLiteral("源码映射L1-07"), QStringLiteral("b2065-y-src2-07"));
    addTool(QStringLiteral("源码映射L1-08"), QStringLiteral("b2065-y-src2-08"));
    addTool(QStringLiteral("源码映射L1-09"), QStringLiteral("b2065-y-src2-09"));
    addTool(QStringLiteral("源码映射L1-10"), QStringLiteral("b2065-y-src2-10"));
    addTool(QStringLiteral("源码映射L1-11"), QStringLiteral("b2065-y-src2-11"));
    addTool(QStringLiteral("源码映射L1-12"), QStringLiteral("b2065-y-src2-12"));
    addTool(QStringLiteral("源码映射L1-13"), QStringLiteral("b2065-y-src2-13"));
    addTool(QStringLiteral("源码映射L1-14"), QStringLiteral("b2065-y-src2-14"));
    addTool(QStringLiteral("源码映射L1-15"), QStringLiteral("b2065-y-src2-15"));
    addTool(QStringLiteral("句柄类型表L1-01"), QStringLiteral("b2065-y-hnd2-01"));
    addTool(QStringLiteral("句柄类型表L1-02"), QStringLiteral("b2065-y-hnd2-02"));
    addTool(QStringLiteral("句柄类型表L1-03"), QStringLiteral("b2065-y-hnd2-03"));
    addTool(QStringLiteral("句柄类型表L1-04"), QStringLiteral("b2065-y-hnd2-04"));
    addTool(QStringLiteral("句柄类型表L1-05"), QStringLiteral("b2065-y-hnd2-05"));
    addTool(QStringLiteral("句柄类型表L1-06"), QStringLiteral("b2065-y-hnd2-06"));
    addTool(QStringLiteral("句柄类型表L1-07"), QStringLiteral("b2065-y-hnd2-07"));
    addTool(QStringLiteral("句柄类型表L1-08"), QStringLiteral("b2065-y-hnd2-08"));
    addTool(QStringLiteral("句柄类型表L1-09"), QStringLiteral("b2065-y-hnd2-09"));
    addTool(QStringLiteral("句柄类型表L1-10"), QStringLiteral("b2065-y-hnd2-10"));
    addTool(QStringLiteral("句柄类型表L1-11"), QStringLiteral("b2065-y-hnd2-11"));
    addTool(QStringLiteral("句柄类型表L1-12"), QStringLiteral("b2065-y-hnd2-12"));
    addTool(QStringLiteral("句柄类型表L1-13"), QStringLiteral("b2065-y-hnd2-13"));
    addTool(QStringLiteral("句柄类型表L1-14"), QStringLiteral("b2065-y-hnd2-14"));
    addTool(QStringLiteral("句柄类型表L1-15"), QStringLiteral("b2065-y-hnd2-15"));
    addTool(QStringLiteral("LDR真读L1-01"), QStringLiteral("b2065-y-ldr2-01"));
    addTool(QStringLiteral("LDR真读L1-02"), QStringLiteral("b2065-y-ldr2-02"));
    addTool(QStringLiteral("LDR真读L1-03"), QStringLiteral("b2065-y-ldr2-03"));
    addTool(QStringLiteral("LDR真读L1-04"), QStringLiteral("b2065-y-ldr2-04"));
    addTool(QStringLiteral("LDR真读L1-05"), QStringLiteral("b2065-y-ldr2-05"));
    addTool(QStringLiteral("LDR真读L1-06"), QStringLiteral("b2065-y-ldr2-06"));
    addTool(QStringLiteral("LDR真读L1-07"), QStringLiteral("b2065-y-ldr2-07"));
    addTool(QStringLiteral("LDR真读L1-08"), QStringLiteral("b2065-y-ldr2-08"));
    addTool(QStringLiteral("LDR真读L1-09"), QStringLiteral("b2065-y-ldr2-09"));
    addTool(QStringLiteral("LDR真读L1-10"), QStringLiteral("b2065-y-ldr2-10"));
    addTool(QStringLiteral("LDR真读L1-11"), QStringLiteral("b2065-y-ldr2-11"));
    addTool(QStringLiteral("LDR真读L1-12"), QStringLiteral("b2065-y-ldr2-12"));
    addTool(QStringLiteral("LDR真读L1-13"), QStringLiteral("b2065-y-ldr2-13"));
    addTool(QStringLiteral("LDR真读L1-14"), QStringLiteral("b2065-y-ldr2-14"));
    addTool(QStringLiteral("LDR真读L1-15"), QStringLiteral("b2065-y-ldr2-15"));
    addTool(QStringLiteral("TEB字段L1-01"), QStringLiteral("b2065-y-teb2-01"));
    addTool(QStringLiteral("TEB字段L1-02"), QStringLiteral("b2065-y-teb2-02"));
    addTool(QStringLiteral("TEB字段L1-03"), QStringLiteral("b2065-y-teb2-03"));
    addTool(QStringLiteral("TEB字段L1-04"), QStringLiteral("b2065-y-teb2-04"));
    addTool(QStringLiteral("TEB字段L1-05"), QStringLiteral("b2065-y-teb2-05"));
    addTool(QStringLiteral("TEB字段L1-06"), QStringLiteral("b2065-y-teb2-06"));
    addTool(QStringLiteral("TEB字段L1-07"), QStringLiteral("b2065-y-teb2-07"));
    addTool(QStringLiteral("TEB字段L1-08"), QStringLiteral("b2065-y-teb2-08"));
    addTool(QStringLiteral("TEB字段L1-09"), QStringLiteral("b2065-y-teb2-09"));
    addTool(QStringLiteral("TEB字段L1-10"), QStringLiteral("b2065-y-teb2-10"));
    addTool(QStringLiteral("汇编注释L1-01"), QStringLiteral("b2065-y-asm-01"));
    addTool(QStringLiteral("汇编注释L1-02"), QStringLiteral("b2065-y-asm-02"));
    addTool(QStringLiteral("汇编注释L1-03"), QStringLiteral("b2065-y-asm-03"));
    addTool(QStringLiteral("汇编注释L1-04"), QStringLiteral("b2065-y-asm-04"));
    addTool(QStringLiteral("汇编注释L1-05"), QStringLiteral("b2065-y-asm-05"));
    addTool(QStringLiteral("汇编注释L1-06"), QStringLiteral("b2065-y-asm-06"));
    addTool(QStringLiteral("汇编注释L1-07"), QStringLiteral("b2065-y-asm-07"));
    addTool(QStringLiteral("汇编注释L1-08"), QStringLiteral("b2065-y-asm-08"));
    addTool(QStringLiteral("汇编注释L1-09"), QStringLiteral("b2065-y-asm-09"));
    addTool(QStringLiteral("汇编注释L1-10"), QStringLiteral("b2065-y-asm-10"));
    addTool(QStringLiteral("断点UXL1-01"), QStringLiteral("b2065-z-bpux-01"));
    addTool(QStringLiteral("断点UXL1-02"), QStringLiteral("b2065-z-bpux-02"));
    addTool(QStringLiteral("断点UXL1-03"), QStringLiteral("b2065-z-bpux-03"));
    addTool(QStringLiteral("断点UXL1-04"), QStringLiteral("b2065-z-bpux-04"));
    addTool(QStringLiteral("断点UXL1-05"), QStringLiteral("b2065-z-bpux-05"));
    addTool(QStringLiteral("断点UXL1-06"), QStringLiteral("b2065-z-bpux-06"));
    addTool(QStringLiteral("断点UXL1-07"), QStringLiteral("b2065-z-bpux-07"));
    addTool(QStringLiteral("断点UXL1-08"), QStringLiteral("b2065-z-bpux-08"));
    addTool(QStringLiteral("断点UXL1-09"), QStringLiteral("b2065-z-bpux-09"));
    addTool(QStringLiteral("断点UXL1-10"), QStringLiteral("b2065-z-bpux-10"));
    addTool(QStringLiteral("Trace UXL1-01"), QStringLiteral("b2065-z-trux-01"));
    addTool(QStringLiteral("Trace UXL1-02"), QStringLiteral("b2065-z-trux-02"));
    addTool(QStringLiteral("Trace UXL1-03"), QStringLiteral("b2065-z-trux-03"));
    addTool(QStringLiteral("Trace UXL1-04"), QStringLiteral("b2065-z-trux-04"));
    addTool(QStringLiteral("Trace UXL1-05"), QStringLiteral("b2065-z-trux-05"));
    addTool(QStringLiteral("Trace UXL1-06"), QStringLiteral("b2065-z-trux-06"));
    addTool(QStringLiteral("Trace UXL1-07"), QStringLiteral("b2065-z-trux-07"));
    addTool(QStringLiteral("Trace UXL1-08"), QStringLiteral("b2065-z-trux-08"));
    addTool(QStringLiteral("符号UXL1-01"), QStringLiteral("b2065-z-symux-01"));
    addTool(QStringLiteral("符号UXL1-02"), QStringLiteral("b2065-z-symux-02"));
    addTool(QStringLiteral("符号UXL1-03"), QStringLiteral("b2065-z-symux-03"));
    addTool(QStringLiteral("符号UXL1-04"), QStringLiteral("b2065-z-symux-04"));
    addTool(QStringLiteral("符号UXL1-05"), QStringLiteral("b2065-z-symux-05"));
    addTool(QStringLiteral("符号UXL1-06"), QStringLiteral("b2065-z-symux-06"));
    addTool(QStringLiteral("符号UXL1-07"), QStringLiteral("b2065-z-symux-07"));
    addTool(QStringLiteral("符号UXL1-08"), QStringLiteral("b2065-z-symux-08"));
    addTool(QStringLiteral("PDB UXL1-01"), QStringLiteral("b2065-z-pdbux-01"));
    addTool(QStringLiteral("PDB UXL1-02"), QStringLiteral("b2065-z-pdbux-02"));
    addTool(QStringLiteral("PDB UXL1-03"), QStringLiteral("b2065-z-pdbux-03"));
    addTool(QStringLiteral("PDB UXL1-04"), QStringLiteral("b2065-z-pdbux-04"));
    addTool(QStringLiteral("PDB UXL1-05"), QStringLiteral("b2065-z-pdbux-05"));
    addTool(QStringLiteral("PDB UXL1-06"), QStringLiteral("b2065-z-pdbux-06"));
    addTool(QStringLiteral("源码UXL1-01"), QStringLiteral("b2065-z-srcux-01"));
    addTool(QStringLiteral("源码UXL1-02"), QStringLiteral("b2065-z-srcux-02"));
    addTool(QStringLiteral("源码UXL1-03"), QStringLiteral("b2065-z-srcux-03"));
    addTool(QStringLiteral("源码UXL1-04"), QStringLiteral("b2065-z-srcux-04"));
    addTool(QStringLiteral("源码UXL1-05"), QStringLiteral("b2065-z-srcux-05"));
    addTool(QStringLiteral("源码UXL1-06"), QStringLiteral("b2065-z-srcux-06"));
    addTool(QStringLiteral("内存视图L1-01"), QStringLiteral("b2065-z-memux-01"));
    addTool(QStringLiteral("内存视图L1-02"), QStringLiteral("b2065-z-memux-02"));
    addTool(QStringLiteral("内存视图L1-03"), QStringLiteral("b2065-z-memux-03"));
    addTool(QStringLiteral("内存视图L1-04"), QStringLiteral("b2065-z-memux-04"));
    addTool(QStringLiteral("内存视图L1-05"), QStringLiteral("b2065-z-memux-05"));
    addTool(QStringLiteral("内存视图L1-06"), QStringLiteral("b2065-z-memux-06"));
    addTool(QStringLiteral("会话账本L1-01"), QStringLiteral("b2065-z-sess-01"));
    addTool(QStringLiteral("会话账本L1-02"), QStringLiteral("b2065-z-sess-02"));
    addTool(QStringLiteral("会话账本L1-03"), QStringLiteral("b2065-z-sess-03"));
    addTool(QStringLiteral("会话账本L1-04"), QStringLiteral("b2065-z-sess-04"));
    addTool(QStringLiteral("会话账本L1-05"), QStringLiteral("b2065-z-sess-05"));
    addTool(QStringLiteral("会话账本L1-06"), QStringLiteral("b2065-z-sess-06"));
    addTool(QStringLiteral("红字L1-01"), QStringLiteral("b1515-x-rh-01"));
    addTool(QStringLiteral("红字L1-02"), QStringLiteral("b1515-x-rh-02"));
    addTool(QStringLiteral("红字L1-03"), QStringLiteral("b1515-x-rh-03"));
    addTool(QStringLiteral("红字L1-04"), QStringLiteral("b1515-x-rh-04"));
    addTool(QStringLiteral("红字L1-05"), QStringLiteral("b1515-x-rh-05"));
    addTool(QStringLiteral("红字L1-06"), QStringLiteral("b1515-x-rh-06"));
    addTool(QStringLiteral("红字L1-07"), QStringLiteral("b1515-x-rh-07"));
    addTool(QStringLiteral("红字L1-08"), QStringLiteral("b1515-x-rh-08"));
    addTool(QStringLiteral("红字L1-09"), QStringLiteral("b1515-x-rh-09"));
    addTool(QStringLiteral("红字L1-10"), QStringLiteral("b1515-x-rh-10"));
    addTool(QStringLiteral("红字L1-11"), QStringLiteral("b1515-x-rh-11"));
    addTool(QStringLiteral("红字L1-12"), QStringLiteral("b1515-x-rh-12"));
    addTool(QStringLiteral("红字L1-13"), QStringLiteral("b1515-x-rh-13"));
    addTool(QStringLiteral("红字L1-14"), QStringLiteral("b1515-x-rh-14"));
    addTool(QStringLiteral("红字L1-15"), QStringLiteral("b1515-x-rh-15"));
    addTool(QStringLiteral("红字L1-16"), QStringLiteral("b1515-x-rh-16"));
    addTool(QStringLiteral("红字L1-17"), QStringLiteral("b1515-x-rh-17"));
    addTool(QStringLiteral("红字L1-18"), QStringLiteral("b1515-x-rh-18"));
    addTool(QStringLiteral("红字L1-19"), QStringLiteral("b1515-x-rh-19"));
    addTool(QStringLiteral("红字L1-20"), QStringLiteral("b1515-x-rh-20"));
    addTool(QStringLiteral("Trace列L1-01"), QStringLiteral("b1515-x-trcol-01"));
    addTool(QStringLiteral("Trace列L1-02"), QStringLiteral("b1515-x-trcol-02"));
    addTool(QStringLiteral("Trace列L1-03"), QStringLiteral("b1515-x-trcol-03"));
    addTool(QStringLiteral("Trace列L1-04"), QStringLiteral("b1515-x-trcol-04"));
    addTool(QStringLiteral("Trace列L1-05"), QStringLiteral("b1515-x-trcol-05"));
    addTool(QStringLiteral("Trace列L1-06"), QStringLiteral("b1515-x-trcol-06"));
    addTool(QStringLiteral("Trace列L1-07"), QStringLiteral("b1515-x-trcol-07"));
    addTool(QStringLiteral("Trace列L1-08"), QStringLiteral("b1515-x-trcol-08"));
    addTool(QStringLiteral("Trace列L1-09"), QStringLiteral("b1515-x-trcol-09"));
    addTool(QStringLiteral("Trace列L1-10"), QStringLiteral("b1515-x-trcol-10"));
    addTool(QStringLiteral("Trace列L1-11"), QStringLiteral("b1515-x-trcol-11"));
    addTool(QStringLiteral("Trace列L1-12"), QStringLiteral("b1515-x-trcol-12"));
    addTool(QStringLiteral("Trace列L1-13"), QStringLiteral("b1515-x-trcol-13"));
    addTool(QStringLiteral("Trace列L1-14"), QStringLiteral("b1515-x-trcol-14"));
    addTool(QStringLiteral("Trace列L1-15"), QStringLiteral("b1515-x-trcol-15"));
    addTool(QStringLiteral("QTree符号L1-01"), QStringLiteral("b1515-x-qtree-01"));
    addTool(QStringLiteral("QTree符号L1-02"), QStringLiteral("b1515-x-qtree-02"));
    addTool(QStringLiteral("QTree符号L1-03"), QStringLiteral("b1515-x-qtree-03"));
    addTool(QStringLiteral("QTree符号L1-04"), QStringLiteral("b1515-x-qtree-04"));
    addTool(QStringLiteral("QTree符号L1-05"), QStringLiteral("b1515-x-qtree-05"));
    addTool(QStringLiteral("QTree符号L1-06"), QStringLiteral("b1515-x-qtree-06"));
    addTool(QStringLiteral("QTree符号L1-07"), QStringLiteral("b1515-x-qtree-07"));
    addTool(QStringLiteral("QTree符号L1-08"), QStringLiteral("b1515-x-qtree-08"));
    addTool(QStringLiteral("QTree符号L1-09"), QStringLiteral("b1515-x-qtree-09"));
    addTool(QStringLiteral("QTree符号L1-10"), QStringLiteral("b1515-x-qtree-10"));
    addTool(QStringLiteral("QTree符号L1-11"), QStringLiteral("b1515-x-qtree-11"));
    addTool(QStringLiteral("QTree符号L1-12"), QStringLiteral("b1515-x-qtree-12"));
    addTool(QStringLiteral("QTree符号L1-13"), QStringLiteral("b1515-x-qtree-13"));
    addTool(QStringLiteral("QTree符号L1-14"), QStringLiteral("b1515-x-qtree-14"));
    addTool(QStringLiteral("QTree符号L1-15"), QStringLiteral("b1515-x-qtree-15"));
    addTool(QStringLiteral("PDBL1-01"), QStringLiteral("b1515-x-pdb-01"));
    addTool(QStringLiteral("PDBL1-02"), QStringLiteral("b1515-x-pdb-02"));
    addTool(QStringLiteral("PDBL1-03"), QStringLiteral("b1515-x-pdb-03"));
    addTool(QStringLiteral("PDBL1-04"), QStringLiteral("b1515-x-pdb-04"));
    addTool(QStringLiteral("PDBL1-05"), QStringLiteral("b1515-x-pdb-05"));
    addTool(QStringLiteral("PDBL1-06"), QStringLiteral("b1515-x-pdb-06"));
    addTool(QStringLiteral("PDBL1-07"), QStringLiteral("b1515-x-pdb-07"));
    addTool(QStringLiteral("PDBL1-08"), QStringLiteral("b1515-x-pdb-08"));
    addTool(QStringLiteral("PDBL1-09"), QStringLiteral("b1515-x-pdb-09"));
    addTool(QStringLiteral("PDBL1-10"), QStringLiteral("b1515-x-pdb-10"));
    addTool(QStringLiteral("PDBL1-11"), QStringLiteral("b1515-x-pdb-11"));
    addTool(QStringLiteral("PDBL1-12"), QStringLiteral("b1515-x-pdb-12"));
    addTool(QStringLiteral("PDBL1-13"), QStringLiteral("b1515-x-pdb-13"));
    addTool(QStringLiteral("PDBL1-14"), QStringLiteral("b1515-x-pdb-14"));
    addTool(QStringLiteral("PDBL1-15"), QStringLiteral("b1515-x-pdb-15"));
    addTool(QStringLiteral("源码窗L1-01"), QStringLiteral("b1515-x-src-01"));
    addTool(QStringLiteral("源码窗L1-02"), QStringLiteral("b1515-x-src-02"));
    addTool(QStringLiteral("源码窗L1-03"), QStringLiteral("b1515-x-src-03"));
    addTool(QStringLiteral("源码窗L1-04"), QStringLiteral("b1515-x-src-04"));
    addTool(QStringLiteral("源码窗L1-05"), QStringLiteral("b1515-x-src-05"));
    addTool(QStringLiteral("源码窗L1-06"), QStringLiteral("b1515-x-src-06"));
    addTool(QStringLiteral("源码窗L1-07"), QStringLiteral("b1515-x-src-07"));
    addTool(QStringLiteral("源码窗L1-08"), QStringLiteral("b1515-x-src-08"));
    addTool(QStringLiteral("源码窗L1-09"), QStringLiteral("b1515-x-src-09"));
    addTool(QStringLiteral("源码窗L1-10"), QStringLiteral("b1515-x-src-10"));
    addTool(QStringLiteral("句柄类型L1-01"), QStringLiteral("b1515-x-hnd-01"));
    addTool(QStringLiteral("句柄类型L1-02"), QStringLiteral("b1515-x-hnd-02"));
    addTool(QStringLiteral("句柄类型L1-03"), QStringLiteral("b1515-x-hnd-03"));
    addTool(QStringLiteral("句柄类型L1-04"), QStringLiteral("b1515-x-hnd-04"));
    addTool(QStringLiteral("句柄类型L1-05"), QStringLiteral("b1515-x-hnd-05"));
    addTool(QStringLiteral("句柄类型L1-06"), QStringLiteral("b1515-x-hnd-06"));
    addTool(QStringLiteral("句柄类型L1-07"), QStringLiteral("b1515-x-hnd-07"));
    addTool(QStringLiteral("句柄类型L1-08"), QStringLiteral("b1515-x-hnd-08"));
    addTool(QStringLiteral("句柄类型L1-09"), QStringLiteral("b1515-x-hnd-09"));
    addTool(QStringLiteral("句柄类型L1-10"), QStringLiteral("b1515-x-hnd-10"));
    addTool(QStringLiteral("LDR模块L1-01"), QStringLiteral("b1515-x-ldr-01"));
    addTool(QStringLiteral("LDR模块L1-02"), QStringLiteral("b1515-x-ldr-02"));
    addTool(QStringLiteral("LDR模块L1-03"), QStringLiteral("b1515-x-ldr-03"));
    addTool(QStringLiteral("LDR模块L1-04"), QStringLiteral("b1515-x-ldr-04"));
    addTool(QStringLiteral("LDR模块L1-05"), QStringLiteral("b1515-x-ldr-05"));
    addTool(QStringLiteral("LDR模块L1-06"), QStringLiteral("b1515-x-ldr-06"));
    addTool(QStringLiteral("LDR模块L1-07"), QStringLiteral("b1515-x-ldr-07"));
    addTool(QStringLiteral("LDR模块L1-08"), QStringLiteral("b1515-x-ldr-08"));
    addTool(QStringLiteral("LDR模块L1-09"), QStringLiteral("b1515-x-ldr-09"));
    addTool(QStringLiteral("LDR模块L1-10"), QStringLiteral("b1515-x-ldr-10"));
    addTool(QStringLiteral("TEB视图L1-01"), QStringLiteral("b1515-x-teb-01"));
    addTool(QStringLiteral("TEB视图L1-02"), QStringLiteral("b1515-x-teb-02"));
    addTool(QStringLiteral("TEB视图L1-03"), QStringLiteral("b1515-x-teb-03"));
    addTool(QStringLiteral("TEB视图L1-04"), QStringLiteral("b1515-x-teb-04"));
    addTool(QStringLiteral("TEB视图L1-05"), QStringLiteral("b1515-x-teb-05"));
    addTool(QStringLiteral("条件红字L1-01"), QStringLiteral("b1515-y-cond-01"));
    addTool(QStringLiteral("条件红字L1-02"), QStringLiteral("b1515-y-cond-02"));
    addTool(QStringLiteral("条件红字L1-03"), QStringLiteral("b1515-y-cond-03"));
    addTool(QStringLiteral("条件红字L1-04"), QStringLiteral("b1515-y-cond-04"));
    addTool(QStringLiteral("条件红字L1-05"), QStringLiteral("b1515-y-cond-05"));
    addTool(QStringLiteral("条件红字L1-06"), QStringLiteral("b1515-y-cond-06"));
    addTool(QStringLiteral("条件红字L1-07"), QStringLiteral("b1515-y-cond-07"));
    addTool(QStringLiteral("条件红字L1-08"), QStringLiteral("b1515-y-cond-08"));
    addTool(QStringLiteral("条件红字L1-09"), QStringLiteral("b1515-y-cond-09"));
    addTool(QStringLiteral("条件红字L1-10"), QStringLiteral("b1515-y-cond-10"));
    addTool(QStringLiteral("条件红字L1-11"), QStringLiteral("b1515-y-cond-11"));
    addTool(QStringLiteral("条件红字L1-12"), QStringLiteral("b1515-y-cond-12"));
    addTool(QStringLiteral("条件红字L1-13"), QStringLiteral("b1515-y-cond-13"));
    addTool(QStringLiteral("条件红字L1-14"), QStringLiteral("b1515-y-cond-14"));
    addTool(QStringLiteral("条件红字L1-15"), QStringLiteral("b1515-y-cond-15"));
    addTool(QStringLiteral("条件红字L1-16"), QStringLiteral("b1515-y-cond-16"));
    addTool(QStringLiteral("条件红字L1-17"), QStringLiteral("b1515-y-cond-17"));
    addTool(QStringLiteral("条件红字L1-18"), QStringLiteral("b1515-y-cond-18"));
    addTool(QStringLiteral("条件红字L1-19"), QStringLiteral("b1515-y-cond-19"));
    addTool(QStringLiteral("条件红字L1-20"), QStringLiteral("b1515-y-cond-20"));
    addTool(QStringLiteral("条件红字L1-21"), QStringLiteral("b1515-y-cond-21"));
    addTool(QStringLiteral("条件红字L1-22"), QStringLiteral("b1515-y-cond-22"));
    addTool(QStringLiteral("条件红字L1-23"), QStringLiteral("b1515-y-cond-23"));
    addTool(QStringLiteral("条件红字L1-24"), QStringLiteral("b1515-y-cond-24"));
    addTool(QStringLiteral("条件红字L1-25"), QStringLiteral("b1515-y-cond-25"));
    addTool(QStringLiteral("Trace配置L1-01"), QStringLiteral("b1515-y-trcfg-01"));
    addTool(QStringLiteral("Trace配置L1-02"), QStringLiteral("b1515-y-trcfg-02"));
    addTool(QStringLiteral("Trace配置L1-03"), QStringLiteral("b1515-y-trcfg-03"));
    addTool(QStringLiteral("Trace配置L1-04"), QStringLiteral("b1515-y-trcfg-04"));
    addTool(QStringLiteral("Trace配置L1-05"), QStringLiteral("b1515-y-trcfg-05"));
    addTool(QStringLiteral("Trace配置L1-06"), QStringLiteral("b1515-y-trcfg-06"));
    addTool(QStringLiteral("Trace配置L1-07"), QStringLiteral("b1515-y-trcfg-07"));
    addTool(QStringLiteral("Trace配置L1-08"), QStringLiteral("b1515-y-trcfg-08"));
    addTool(QStringLiteral("Trace配置L1-09"), QStringLiteral("b1515-y-trcfg-09"));
    addTool(QStringLiteral("Trace配置L1-10"), QStringLiteral("b1515-y-trcfg-10"));
    addTool(QStringLiteral("Trace配置L1-11"), QStringLiteral("b1515-y-trcfg-11"));
    addTool(QStringLiteral("Trace配置L1-12"), QStringLiteral("b1515-y-trcfg-12"));
    addTool(QStringLiteral("Trace配置L1-13"), QStringLiteral("b1515-y-trcfg-13"));
    addTool(QStringLiteral("Trace配置L1-14"), QStringLiteral("b1515-y-trcfg-14"));
    addTool(QStringLiteral("Trace配置L1-15"), QStringLiteral("b1515-y-trcfg-15"));
    addTool(QStringLiteral("Trace配置L1-16"), QStringLiteral("b1515-y-trcfg-16"));
    addTool(QStringLiteral("Trace配置L1-17"), QStringLiteral("b1515-y-trcfg-17"));
    addTool(QStringLiteral("Trace配置L1-18"), QStringLiteral("b1515-y-trcfg-18"));
    addTool(QStringLiteral("Trace配置L1-19"), QStringLiteral("b1515-y-trcfg-19"));
    addTool(QStringLiteral("Trace配置L1-20"), QStringLiteral("b1515-y-trcfg-20"));
    addTool(QStringLiteral("符号树真接L1-01"), QStringLiteral("b1515-y-sym-01"));
    addTool(QStringLiteral("符号树真接L1-02"), QStringLiteral("b1515-y-sym-02"));
    addTool(QStringLiteral("符号树真接L1-03"), QStringLiteral("b1515-y-sym-03"));
    addTool(QStringLiteral("符号树真接L1-04"), QStringLiteral("b1515-y-sym-04"));
    addTool(QStringLiteral("符号树真接L1-05"), QStringLiteral("b1515-y-sym-05"));
    addTool(QStringLiteral("符号树真接L1-06"), QStringLiteral("b1515-y-sym-06"));
    addTool(QStringLiteral("符号树真接L1-07"), QStringLiteral("b1515-y-sym-07"));
    addTool(QStringLiteral("符号树真接L1-08"), QStringLiteral("b1515-y-sym-08"));
    addTool(QStringLiteral("符号树真接L1-09"), QStringLiteral("b1515-y-sym-09"));
    addTool(QStringLiteral("符号树真接L1-10"), QStringLiteral("b1515-y-sym-10"));
    addTool(QStringLiteral("符号树真接L1-11"), QStringLiteral("b1515-y-sym-11"));
    addTool(QStringLiteral("符号树真接L1-12"), QStringLiteral("b1515-y-sym-12"));
    addTool(QStringLiteral("符号树真接L1-13"), QStringLiteral("b1515-y-sym-13"));
    addTool(QStringLiteral("符号树真接L1-14"), QStringLiteral("b1515-y-sym-14"));
    addTool(QStringLiteral("符号树真接L1-15"), QStringLiteral("b1515-y-sym-15"));
    addTool(QStringLiteral("符号树真接L1-16"), QStringLiteral("b1515-y-sym-16"));
    addTool(QStringLiteral("符号树真接L1-17"), QStringLiteral("b1515-y-sym-17"));
    addTool(QStringLiteral("符号树真接L1-18"), QStringLiteral("b1515-y-sym-18"));
    addTool(QStringLiteral("符号树真接L1-19"), QStringLiteral("b1515-y-sym-19"));
    addTool(QStringLiteral("符号树真接L1-20"), QStringLiteral("b1515-y-sym-20"));
    addTool(QStringLiteral("PDB深链L1-01"), QStringLiteral("b1515-y-pdb2-01"));
    addTool(QStringLiteral("PDB深链L1-02"), QStringLiteral("b1515-y-pdb2-02"));
    addTool(QStringLiteral("PDB深链L1-03"), QStringLiteral("b1515-y-pdb2-03"));
    addTool(QStringLiteral("PDB深链L1-04"), QStringLiteral("b1515-y-pdb2-04"));
    addTool(QStringLiteral("PDB深链L1-05"), QStringLiteral("b1515-y-pdb2-05"));
    addTool(QStringLiteral("PDB深链L1-06"), QStringLiteral("b1515-y-pdb2-06"));
    addTool(QStringLiteral("PDB深链L1-07"), QStringLiteral("b1515-y-pdb2-07"));
    addTool(QStringLiteral("PDB深链L1-08"), QStringLiteral("b1515-y-pdb2-08"));
    addTool(QStringLiteral("PDB深链L1-09"), QStringLiteral("b1515-y-pdb2-09"));
    addTool(QStringLiteral("PDB深链L1-10"), QStringLiteral("b1515-y-pdb2-10"));
    addTool(QStringLiteral("PDB深链L1-11"), QStringLiteral("b1515-y-pdb2-11"));
    addTool(QStringLiteral("PDB深链L1-12"), QStringLiteral("b1515-y-pdb2-12"));
    addTool(QStringLiteral("PDB深链L1-13"), QStringLiteral("b1515-y-pdb2-13"));
    addTool(QStringLiteral("PDB深链L1-14"), QStringLiteral("b1515-y-pdb2-14"));
    addTool(QStringLiteral("PDB深链L1-15"), QStringLiteral("b1515-y-pdb2-15"));
    addTool(QStringLiteral("PDB深链L1-16"), QStringLiteral("b1515-y-pdb2-16"));
    addTool(QStringLiteral("PDB深链L1-17"), QStringLiteral("b1515-y-pdb2-17"));
    addTool(QStringLiteral("PDB深链L1-18"), QStringLiteral("b1515-y-pdb2-18"));
    addTool(QStringLiteral("PDB深链L1-19"), QStringLiteral("b1515-y-pdb2-19"));
    addTool(QStringLiteral("PDB深链L1-20"), QStringLiteral("b1515-y-pdb2-20"));
    addTool(QStringLiteral("源码映射L1-01"), QStringLiteral("b1515-y-src2-01"));
    addTool(QStringLiteral("源码映射L1-02"), QStringLiteral("b1515-y-src2-02"));
    addTool(QStringLiteral("源码映射L1-03"), QStringLiteral("b1515-y-src2-03"));
    addTool(QStringLiteral("源码映射L1-04"), QStringLiteral("b1515-y-src2-04"));
    addTool(QStringLiteral("源码映射L1-05"), QStringLiteral("b1515-y-src2-05"));
    addTool(QStringLiteral("源码映射L1-06"), QStringLiteral("b1515-y-src2-06"));
    addTool(QStringLiteral("源码映射L1-07"), QStringLiteral("b1515-y-src2-07"));
    addTool(QStringLiteral("源码映射L1-08"), QStringLiteral("b1515-y-src2-08"));
    addTool(QStringLiteral("源码映射L1-09"), QStringLiteral("b1515-y-src2-09"));
    addTool(QStringLiteral("源码映射L1-10"), QStringLiteral("b1515-y-src2-10"));
    addTool(QStringLiteral("源码映射L1-11"), QStringLiteral("b1515-y-src2-11"));
    addTool(QStringLiteral("源码映射L1-12"), QStringLiteral("b1515-y-src2-12"));
    addTool(QStringLiteral("源码映射L1-13"), QStringLiteral("b1515-y-src2-13"));
    addTool(QStringLiteral("源码映射L1-14"), QStringLiteral("b1515-y-src2-14"));
    addTool(QStringLiteral("源码映射L1-15"), QStringLiteral("b1515-y-src2-15"));
    addTool(QStringLiteral("句柄类型表L1-01"), QStringLiteral("b1515-y-hnd2-01"));
    addTool(QStringLiteral("句柄类型表L1-02"), QStringLiteral("b1515-y-hnd2-02"));
    addTool(QStringLiteral("句柄类型表L1-03"), QStringLiteral("b1515-y-hnd2-03"));
    addTool(QStringLiteral("句柄类型表L1-04"), QStringLiteral("b1515-y-hnd2-04"));
    addTool(QStringLiteral("句柄类型表L1-05"), QStringLiteral("b1515-y-hnd2-05"));
    addTool(QStringLiteral("句柄类型表L1-06"), QStringLiteral("b1515-y-hnd2-06"));
    addTool(QStringLiteral("句柄类型表L1-07"), QStringLiteral("b1515-y-hnd2-07"));
    addTool(QStringLiteral("句柄类型表L1-08"), QStringLiteral("b1515-y-hnd2-08"));
    addTool(QStringLiteral("句柄类型表L1-09"), QStringLiteral("b1515-y-hnd2-09"));
    addTool(QStringLiteral("句柄类型表L1-10"), QStringLiteral("b1515-y-hnd2-10"));
    addTool(QStringLiteral("句柄类型表L1-11"), QStringLiteral("b1515-y-hnd2-11"));
    addTool(QStringLiteral("句柄类型表L1-12"), QStringLiteral("b1515-y-hnd2-12"));
    addTool(QStringLiteral("句柄类型表L1-13"), QStringLiteral("b1515-y-hnd2-13"));
    addTool(QStringLiteral("句柄类型表L1-14"), QStringLiteral("b1515-y-hnd2-14"));
    addTool(QStringLiteral("句柄类型表L1-15"), QStringLiteral("b1515-y-hnd2-15"));
    addTool(QStringLiteral("LDR真读L1-01"), QStringLiteral("b1515-y-ldr2-01"));
    addTool(QStringLiteral("LDR真读L1-02"), QStringLiteral("b1515-y-ldr2-02"));
    addTool(QStringLiteral("LDR真读L1-03"), QStringLiteral("b1515-y-ldr2-03"));
    addTool(QStringLiteral("LDR真读L1-04"), QStringLiteral("b1515-y-ldr2-04"));
    addTool(QStringLiteral("LDR真读L1-05"), QStringLiteral("b1515-y-ldr2-05"));
    addTool(QStringLiteral("LDR真读L1-06"), QStringLiteral("b1515-y-ldr2-06"));
    addTool(QStringLiteral("LDR真读L1-07"), QStringLiteral("b1515-y-ldr2-07"));
    addTool(QStringLiteral("LDR真读L1-08"), QStringLiteral("b1515-y-ldr2-08"));
    addTool(QStringLiteral("LDR真读L1-09"), QStringLiteral("b1515-y-ldr2-09"));
    addTool(QStringLiteral("LDR真读L1-10"), QStringLiteral("b1515-y-ldr2-10"));
    addTool(QStringLiteral("LDR真读L1-11"), QStringLiteral("b1515-y-ldr2-11"));
    addTool(QStringLiteral("LDR真读L1-12"), QStringLiteral("b1515-y-ldr2-12"));
    addTool(QStringLiteral("LDR真读L1-13"), QStringLiteral("b1515-y-ldr2-13"));
    addTool(QStringLiteral("LDR真读L1-14"), QStringLiteral("b1515-y-ldr2-14"));
    addTool(QStringLiteral("LDR真读L1-15"), QStringLiteral("b1515-y-ldr2-15"));
    addTool(QStringLiteral("TEB字段L1-01"), QStringLiteral("b1515-y-teb2-01"));
    addTool(QStringLiteral("TEB字段L1-02"), QStringLiteral("b1515-y-teb2-02"));
    addTool(QStringLiteral("TEB字段L1-03"), QStringLiteral("b1515-y-teb2-03"));
    addTool(QStringLiteral("TEB字段L1-04"), QStringLiteral("b1515-y-teb2-04"));
    addTool(QStringLiteral("TEB字段L1-05"), QStringLiteral("b1515-y-teb2-05"));
    addTool(QStringLiteral("TEB字段L1-06"), QStringLiteral("b1515-y-teb2-06"));
    addTool(QStringLiteral("TEB字段L1-07"), QStringLiteral("b1515-y-teb2-07"));
    addTool(QStringLiteral("TEB字段L1-08"), QStringLiteral("b1515-y-teb2-08"));
    addTool(QStringLiteral("TEB字段L1-09"), QStringLiteral("b1515-y-teb2-09"));
    addTool(QStringLiteral("TEB字段L1-10"), QStringLiteral("b1515-y-teb2-10"));
    addTool(QStringLiteral("汇编注释L1-01"), QStringLiteral("b1515-y-asm-01"));
    addTool(QStringLiteral("汇编注释L1-02"), QStringLiteral("b1515-y-asm-02"));
    addTool(QStringLiteral("汇编注释L1-03"), QStringLiteral("b1515-y-asm-03"));
    addTool(QStringLiteral("汇编注释L1-04"), QStringLiteral("b1515-y-asm-04"));
    addTool(QStringLiteral("汇编注释L1-05"), QStringLiteral("b1515-y-asm-05"));
    addTool(QStringLiteral("汇编注释L1-06"), QStringLiteral("b1515-y-asm-06"));
    addTool(QStringLiteral("汇编注释L1-07"), QStringLiteral("b1515-y-asm-07"));
    addTool(QStringLiteral("汇编注释L1-08"), QStringLiteral("b1515-y-asm-08"));
    addTool(QStringLiteral("汇编注释L1-09"), QStringLiteral("b1515-y-asm-09"));
    addTool(QStringLiteral("汇编注释L1-10"), QStringLiteral("b1515-y-asm-10"));
    addTool(QStringLiteral("红字L1-01"), QStringLiteral("b1015-x-rh-01"));
    addTool(QStringLiteral("红字L1-02"), QStringLiteral("b1015-x-rh-02"));
    addTool(QStringLiteral("红字L1-03"), QStringLiteral("b1015-x-rh-03"));
    addTool(QStringLiteral("红字L1-04"), QStringLiteral("b1015-x-rh-04"));
    addTool(QStringLiteral("红字L1-05"), QStringLiteral("b1015-x-rh-05"));
    addTool(QStringLiteral("红字L1-06"), QStringLiteral("b1015-x-rh-06"));
    addTool(QStringLiteral("红字L1-07"), QStringLiteral("b1015-x-rh-07"));
    addTool(QStringLiteral("红字L1-08"), QStringLiteral("b1015-x-rh-08"));
    addTool(QStringLiteral("红字L1-09"), QStringLiteral("b1015-x-rh-09"));
    addTool(QStringLiteral("红字L1-10"), QStringLiteral("b1015-x-rh-10"));
    addTool(QStringLiteral("红字L1-11"), QStringLiteral("b1015-x-rh-11"));
    addTool(QStringLiteral("红字L1-12"), QStringLiteral("b1015-x-rh-12"));
    addTool(QStringLiteral("红字L1-13"), QStringLiteral("b1015-x-rh-13"));
    addTool(QStringLiteral("红字L1-14"), QStringLiteral("b1015-x-rh-14"));
    addTool(QStringLiteral("红字L1-15"), QStringLiteral("b1015-x-rh-15"));
    addTool(QStringLiteral("红字L1-16"), QStringLiteral("b1015-x-rh-16"));
    addTool(QStringLiteral("红字L1-17"), QStringLiteral("b1015-x-rh-17"));
    addTool(QStringLiteral("红字L1-18"), QStringLiteral("b1015-x-rh-18"));
    addTool(QStringLiteral("红字L1-19"), QStringLiteral("b1015-x-rh-19"));
    addTool(QStringLiteral("红字L1-20"), QStringLiteral("b1015-x-rh-20"));
    addTool(QStringLiteral("Trace列L1-01"), QStringLiteral("b1015-x-trcol-01"));
    addTool(QStringLiteral("Trace列L1-02"), QStringLiteral("b1015-x-trcol-02"));
    addTool(QStringLiteral("Trace列L1-03"), QStringLiteral("b1015-x-trcol-03"));
    addTool(QStringLiteral("Trace列L1-04"), QStringLiteral("b1015-x-trcol-04"));
    addTool(QStringLiteral("Trace列L1-05"), QStringLiteral("b1015-x-trcol-05"));
    addTool(QStringLiteral("Trace列L1-06"), QStringLiteral("b1015-x-trcol-06"));
    addTool(QStringLiteral("Trace列L1-07"), QStringLiteral("b1015-x-trcol-07"));
    addTool(QStringLiteral("Trace列L1-08"), QStringLiteral("b1015-x-trcol-08"));
    addTool(QStringLiteral("Trace列L1-09"), QStringLiteral("b1015-x-trcol-09"));
    addTool(QStringLiteral("Trace列L1-10"), QStringLiteral("b1015-x-trcol-10"));
    addTool(QStringLiteral("Trace列L1-11"), QStringLiteral("b1015-x-trcol-11"));
    addTool(QStringLiteral("Trace列L1-12"), QStringLiteral("b1015-x-trcol-12"));
    addTool(QStringLiteral("Trace列L1-13"), QStringLiteral("b1015-x-trcol-13"));
    addTool(QStringLiteral("Trace列L1-14"), QStringLiteral("b1015-x-trcol-14"));
    addTool(QStringLiteral("Trace列L1-15"), QStringLiteral("b1015-x-trcol-15"));
    addTool(QStringLiteral("QTree符号L1-01"), QStringLiteral("b1015-x-qtree-01"));
    addTool(QStringLiteral("QTree符号L1-02"), QStringLiteral("b1015-x-qtree-02"));
    addTool(QStringLiteral("QTree符号L1-03"), QStringLiteral("b1015-x-qtree-03"));
    addTool(QStringLiteral("QTree符号L1-04"), QStringLiteral("b1015-x-qtree-04"));
    addTool(QStringLiteral("QTree符号L1-05"), QStringLiteral("b1015-x-qtree-05"));
    addTool(QStringLiteral("QTree符号L1-06"), QStringLiteral("b1015-x-qtree-06"));
    addTool(QStringLiteral("QTree符号L1-07"), QStringLiteral("b1015-x-qtree-07"));
    addTool(QStringLiteral("QTree符号L1-08"), QStringLiteral("b1015-x-qtree-08"));
    addTool(QStringLiteral("QTree符号L1-09"), QStringLiteral("b1015-x-qtree-09"));
    addTool(QStringLiteral("QTree符号L1-10"), QStringLiteral("b1015-x-qtree-10"));
    addTool(QStringLiteral("QTree符号L1-11"), QStringLiteral("b1015-x-qtree-11"));
    addTool(QStringLiteral("QTree符号L1-12"), QStringLiteral("b1015-x-qtree-12"));
    addTool(QStringLiteral("QTree符号L1-13"), QStringLiteral("b1015-x-qtree-13"));
    addTool(QStringLiteral("QTree符号L1-14"), QStringLiteral("b1015-x-qtree-14"));
    addTool(QStringLiteral("QTree符号L1-15"), QStringLiteral("b1015-x-qtree-15"));
    addTool(QStringLiteral("PDBL1-01"), QStringLiteral("b1015-x-pdb-01"));
    addTool(QStringLiteral("PDBL1-02"), QStringLiteral("b1015-x-pdb-02"));
    addTool(QStringLiteral("PDBL1-03"), QStringLiteral("b1015-x-pdb-03"));
    addTool(QStringLiteral("PDBL1-04"), QStringLiteral("b1015-x-pdb-04"));
    addTool(QStringLiteral("PDBL1-05"), QStringLiteral("b1015-x-pdb-05"));
    addTool(QStringLiteral("PDBL1-06"), QStringLiteral("b1015-x-pdb-06"));
    addTool(QStringLiteral("PDBL1-07"), QStringLiteral("b1015-x-pdb-07"));
    addTool(QStringLiteral("PDBL1-08"), QStringLiteral("b1015-x-pdb-08"));
    addTool(QStringLiteral("PDBL1-09"), QStringLiteral("b1015-x-pdb-09"));
    addTool(QStringLiteral("PDBL1-10"), QStringLiteral("b1015-x-pdb-10"));
    addTool(QStringLiteral("PDBL1-11"), QStringLiteral("b1015-x-pdb-11"));
    addTool(QStringLiteral("PDBL1-12"), QStringLiteral("b1015-x-pdb-12"));
    addTool(QStringLiteral("PDBL1-13"), QStringLiteral("b1015-x-pdb-13"));
    addTool(QStringLiteral("PDBL1-14"), QStringLiteral("b1015-x-pdb-14"));
    addTool(QStringLiteral("PDBL1-15"), QStringLiteral("b1015-x-pdb-15"));
    addTool(QStringLiteral("源码窗L1-01"), QStringLiteral("b1015-x-src-01"));
    addTool(QStringLiteral("源码窗L1-02"), QStringLiteral("b1015-x-src-02"));
    addTool(QStringLiteral("源码窗L1-03"), QStringLiteral("b1015-x-src-03"));
    addTool(QStringLiteral("源码窗L1-04"), QStringLiteral("b1015-x-src-04"));
    addTool(QStringLiteral("源码窗L1-05"), QStringLiteral("b1015-x-src-05"));
    addTool(QStringLiteral("源码窗L1-06"), QStringLiteral("b1015-x-src-06"));
    addTool(QStringLiteral("源码窗L1-07"), QStringLiteral("b1015-x-src-07"));
    addTool(QStringLiteral("源码窗L1-08"), QStringLiteral("b1015-x-src-08"));
    addTool(QStringLiteral("源码窗L1-09"), QStringLiteral("b1015-x-src-09"));
    addTool(QStringLiteral("源码窗L1-10"), QStringLiteral("b1015-x-src-10"));
    addTool(QStringLiteral("句柄类型L1-01"), QStringLiteral("b1015-x-hnd-01"));
    addTool(QStringLiteral("句柄类型L1-02"), QStringLiteral("b1015-x-hnd-02"));
    addTool(QStringLiteral("句柄类型L1-03"), QStringLiteral("b1015-x-hnd-03"));
    addTool(QStringLiteral("句柄类型L1-04"), QStringLiteral("b1015-x-hnd-04"));
    addTool(QStringLiteral("句柄类型L1-05"), QStringLiteral("b1015-x-hnd-05"));
    addTool(QStringLiteral("句柄类型L1-06"), QStringLiteral("b1015-x-hnd-06"));
    addTool(QStringLiteral("句柄类型L1-07"), QStringLiteral("b1015-x-hnd-07"));
    addTool(QStringLiteral("句柄类型L1-08"), QStringLiteral("b1015-x-hnd-08"));
    addTool(QStringLiteral("句柄类型L1-09"), QStringLiteral("b1015-x-hnd-09"));
    addTool(QStringLiteral("句柄类型L1-10"), QStringLiteral("b1015-x-hnd-10"));
    addTool(QStringLiteral("LDR模块L1-01"), QStringLiteral("b1015-x-ldr-01"));
    addTool(QStringLiteral("LDR模块L1-02"), QStringLiteral("b1015-x-ldr-02"));
    addTool(QStringLiteral("LDR模块L1-03"), QStringLiteral("b1015-x-ldr-03"));
    addTool(QStringLiteral("LDR模块L1-04"), QStringLiteral("b1015-x-ldr-04"));
    addTool(QStringLiteral("LDR模块L1-05"), QStringLiteral("b1015-x-ldr-05"));
    addTool(QStringLiteral("LDR模块L1-06"), QStringLiteral("b1015-x-ldr-06"));
    addTool(QStringLiteral("LDR模块L1-07"), QStringLiteral("b1015-x-ldr-07"));
    addTool(QStringLiteral("LDR模块L1-08"), QStringLiteral("b1015-x-ldr-08"));
    addTool(QStringLiteral("LDR模块L1-09"), QStringLiteral("b1015-x-ldr-09"));
    addTool(QStringLiteral("LDR模块L1-10"), QStringLiteral("b1015-x-ldr-10"));
    addTool(QStringLiteral("TEB视图L1-01"), QStringLiteral("b1015-x-teb-01"));
    addTool(QStringLiteral("TEB视图L1-02"), QStringLiteral("b1015-x-teb-02"));
    addTool(QStringLiteral("TEB视图L1-03"), QStringLiteral("b1015-x-teb-03"));
    addTool(QStringLiteral("TEB视图L1-04"), QStringLiteral("b1015-x-teb-04"));
    addTool(QStringLiteral("TEB视图L1-05"), QStringLiteral("b1015-x-teb-05"));
  }
  viewCmdRow_ = new QWidget(this);
  viewCmdRow_->setLayout(viewMenuRow);

  auto* memRow = new QHBoxLayout();
  auto* mapBtn = new QPushButton(QStringLiteral("Memory Map"), this);
  mapBtn->setToolTip(QStringLiteral("D68 ★A：【NovusDbg】N-08 VirtualQueryEx 子集"));
  connect(mapBtn, &QPushButton::clicked, this, [this]() { emit memoryMapRequested(); });
  memRow->addWidget(mapBtn);
  auto* exportMapBtn = new QPushButton(QStringLiteral("导出 Map"), this);
  exportMapBtn->setToolTip(QStringLiteral("D112 ★A：【NovusDbg】N-08 子集 · VirtualQuery → txt"));
  connect(exportMapBtn, &QPushButton::clicked, this, [this]() { emit exportMemoryMapRequested(); });
  memRow->addWidget(exportMapBtn);
  auto* copyMapBtn = new QPushButton(QStringLiteral("复制 Map"), this);
  copyMapBtn->setToolTip(QStringLiteral("D127 ★A：【NovusDbg】N-08 子集 · VirtualQuery → 剪贴板"));
  connect(copyMapBtn, &QPushButton::clicked, this, [this]() { emit copyMemoryMapRequested(); });
  memRow->addWidget(copyMapBtn);
  auto* dumpBtn = new QPushButton(QStringLiteral("Dump"), this);
  dumpBtn->setToolTip(QStringLiteral("D68/D89：【NovusDbg】N-16 hex+dword/float 叠子集"));
  connect(dumpBtn, &QPushButton::clicked, this, [this]() { emit memoryDumpRequested(); });
  memRow->addWidget(dumpBtn);
  auto* stackBtn2 = new QPushButton(QStringLiteral("Stack"), this);
  stackBtn2->setToolTip(QStringLiteral("FB-Stack L1：CSP 指针槽表 · 双击跟跳"));
  connect(stackBtn2, &QPushButton::clicked, this, [this]() { emit stackSlotsRequested(); });
  memRow->addWidget(stackBtn2);
  auto* exportStackDumpBtn = new QPushButton(QStringLiteral("导出栈"), this);
  exportStackDumpBtn->setToolTip(QStringLiteral("D120 ★A：【NovusDbg】N-17 子集 · CSP Dump → txt"));
  connect(exportStackDumpBtn, &QPushButton::clicked, this,
          [this]() { emit exportStackDumpRequested(); });
  memRow->addWidget(exportStackDumpBtn);
  auto* copyStackDumpBtn = new QPushButton(QStringLiteral("复制栈"), this);
  copyStackDumpBtn->setToolTip(QStringLiteral("D131 ★A：【NovusDbg】N-17 子集 · CSP Dump → 剪贴板"));
  connect(copyStackDumpBtn, &QPushButton::clicked, this, [this]() { emit copyStackDumpRequested(); });
  memRow->addWidget(copyStackDumpBtn);
  memCmdRow_ = new QWidget(this);
  memCmdRow_->setLayout(memRow);

  disasm_ = new QListWidget(this);
  disasm_->setUniformItemSizes(true);
  disasm_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  disasm_->addItem(QStringLiteral("; 反汇 FB-CPU · N-04/N-29 · 滚底/滚顶续解 · ←→ 跟跳"));
  disasm_->addItem(QStringLiteral("; 进入调试并首停后显示 IP 附近；双击 SoftBP"));
  disasm_->viewport()->installEventFilter(this);
  disasm_->setToolTip(QStringLiteral("FB-CPU：滚动续解；双击 SoftBP；多选后「复制选中」"));
  connect(disasm_->verticalScrollBar(), &QScrollBar::valueChanged, this,
          &DebugModePage::onDisasmScroll);
  auto* cipRow = new QHBoxLayout();
  auto* copyDisasmBtn = new QPushButton(QStringLiteral("复制反汇"), this);
  copyDisasmBtn->setToolTip(QStringLiteral("D133 ★A / FB-CPU：反汇列表 → 剪贴板"));
  connect(copyDisasmBtn, &QPushButton::clicked, this, [this]() {
    if (!disasm_) return;
    QStringList lines;
    for (int i = 0; i < disasm_->count(); ++i) {
      if (const auto* it = disasm_->item(i)) lines << it->text();
    }
    emit copyDisasmRequested(lines.join(QLatin1Char('\n')));
  });
  auto* copySelDisasmBtn = new QPushButton(QStringLiteral("复制选中"), this);
  copySelDisasmBtn->setToolTip(QStringLiteral("R-1011：仅复制反汇多选行；无选中诚实拒"));
  connect(copySelDisasmBtn, &QPushButton::clicked, this, [this]() {
    if (!disasm_) return;
    const auto selected = disasm_->selectedItems();
    if (selected.isEmpty()) {
      emit copyDisasmRequested(QString());
      return;
    }
    QStringList lines;
    for (const auto* it : selected) {
      if (it) lines << it->text();
    }
    emit copyDisasmRequested(lines.join(QLatin1Char('\n')));
  });
  auto* copyCipBtn = new QPushButton(QStringLiteral("复制 CIP"), this);
  copyCipBtn->setToolTip(QStringLiteral("D109 ★A：【NovusDbg】N-04 子集 · 反汇当前行址 → 剪贴板"));
  connect(copyCipBtn, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!currentDisasmAddr(&addr) || addr == 0) return;
    emit copyCipRequested(addr);
  });
  auto* gotoBtn = new QPushButton(QStringLiteral("反汇跳转…"), this);
  gotoBtn->setToolTip(QStringLiteral("D115 ★A：【NovusDbg】N-04 子集 · 视图跳转（不改 CIP）"));
  connect(gotoBtn, &QPushButton::clicked, this, [this]() {
    QString pref;
    quint64 cur = 0;
    if (currentDisasmAddr(&cur)) pref = QStringLiteral("0x%1").arg(cur, 0, 16);
    bool ok = false;
    const QString text = QInputDialog::getText(
        this, QStringLiteral("反汇跳转"), QStringLiteral("地址（hex，可带 0x）· 不改 CIP"),
        QLineEdit::Normal, pref, &ok);
    if (!ok) return;
    quint64 addr = 0;
    if (!parseHexAddr(text.trimmed(), &addr) || addr == 0) return;
    emit gotoDisasmRequested(addr);
  });
  auto* exportRegsBtn = new QPushButton(QStringLiteral("导出寄存器"), this);
  exportRegsBtn->setToolTip(QStringLiteral("D116 ★A：【NovusDbg】N-12 子集 · 快照 → txt"));
  connect(exportRegsBtn, &QPushButton::clicked, this, [this]() { emit exportRegistersRequested(); });
  auto* copyRegsBtn = new QPushButton(QStringLiteral("复制寄存器"), this);
  copyRegsBtn->setToolTip(QStringLiteral("D126 ★A：【NovusDbg】N-12 子集 · 快照 → 剪贴板"));
  connect(copyRegsBtn, &QPushButton::clicked, this, [this]() { emit copyRegistersRequested(); });
  auto* returnCipBtn = new QPushButton(QStringLiteral("回到 CIP"), this);
  returnCipBtn->setToolTip(
      QStringLiteral("D117/R-485：视图归位真 CIP 并高亮 ▶ 行"));
  connect(returnCipBtn, &QPushButton::clicked, this, [this]() { emit returnToCipRequested(); });
  auto* exportDumpBtn = new QPushButton(QStringLiteral("导出 Dump"), this);
  exportDumpBtn->setToolTip(QStringLiteral("D118 ★A：【NovusDbg】N-16 子集 · CIP Dump → txt"));
  connect(exportDumpBtn, &QPushButton::clicked, this, [this]() { emit exportDumpRequested(); });
  auto* copyDumpBtn = new QPushButton(QStringLiteral("复制 Dump"), this);
  copyDumpBtn->setToolTip(QStringLiteral("D130 ★A：【NovusDbg】N-16 子集 · CIP Dump → 剪贴板"));
  connect(copyDumpBtn, &QPushButton::clicked, this, [this]() { emit copyDumpRequested(); });
  cipRow->addWidget(copyDisasmBtn);
  cipRow->addWidget(copySelDisasmBtn);
  cipRow->addWidget(copyCipBtn);
  cipRow->addWidget(gotoBtn);
  cipRow->addWidget(returnCipBtn);
  cipRow->addWidget(exportRegsBtn);
  cipRow->addWidget(copyRegsBtn);
  cipRow->addWidget(exportDumpBtn);
  cipRow->addWidget(copyDumpBtn);
  cipCmdRow_ = new QWidget(this);
  cipCmdRow_->setLayout(cipRow);

  auto* rightCol = new QVBoxLayout();
  regs_ = new QPlainTextEdit(this);
  regs_->setReadOnly(true);
  regs_->setPlainText(QStringLiteral("寄存器（N-12）\n"));
  rightCol->addWidget(regs_, 1);

  // FB-Xref · E1：范围下拉 + 入边/出边
  auto* xrefBox = new QVBoxLayout();
  xrefBox->addWidget(new QLabel(QStringLiteral("引用（FB-Xref）"), this));
  auto* xrefTop = new QHBoxLayout();
  xrefMatchModeCombo_ = new QComboBox(this);
  xrefMatchModeCombo_->addItem(QStringLiteral("代码入边"), 0);
  xrefMatchModeCombo_->addItem(QStringLiteral("数据引用"), 1);
  xrefMatchModeCombo_->addItem(QStringLiteral("字符串"), 2);
  xrefMatchModeCombo_->addItem(QStringLiteral("裸指针"), 3);
  xrefMatchModeCombo_->setToolTip(
      QStringLiteral("代码=call/jmp；数据=指令操作数；字符串=strref；裸指针=对齐指针宽字节==T"));
  xrefScopeCombo_ = new QComboBox(this);
  xrefScopeCombo_->addItem(QStringLiteral("当前函数"), 6);
  xrefScopeCombo_->addItem(QStringLiteral("当前页"), 3);
  xrefScopeCombo_->addItem(QStringLiteral("当前模块"), 0);
  xrefScopeCombo_->addItem(QStringLiteral("用户模块"), 4);
  xrefScopeCombo_->addItem(QStringLiteral("系统模块"), 5);
  xrefScopeCombo_->addItem(QStringLiteral("全部可执行段"), 1);
  xrefScopeCombo_->addItem(QStringLiteral("自选区…"), 2);
  xrefScopeCombo_->setCurrentIndex(2);  // 默认仍「当前模块」
  xrefScopeCombo_->setToolTip(
      QStringLiteral("含当前函数（.pdata/符号/会话表·Fn3）；完整分析库仍后置；默认模块"));
  xrefFindBtn_ = new QPushButton(QStringLiteral("找引用"), this);
  xrefFindBtn_->setToolTip(QStringLiteral("按模式找引用；出边见次栏"));
  xrefAnalyzeBtn_ = new QPushButton(QStringLiteral("分析当前模块"), this);
  xrefAnalyzeBtn_->setToolTip(
      QStringLiteral("L1+X1：.pdata→函数表 + 模块代码入边→会话xref缓存；需选中行定位模块"));
  xrefTop->addWidget(xrefMatchModeCombo_);
  xrefTop->addWidget(xrefScopeCombo_, 1);
  xrefTop->addWidget(xrefAnalyzeBtn_);
  xrefTop->addWidget(xrefFindBtn_);
  xrefBox->addLayout(xrefTop);
  xrefStatus_ = new QLabel(QStringLiteral("范围：当前模块（未扫）"), this);
  xrefStatus_->setWordWrap(true);
  xrefStatus_->setStyleSheet(QStringLiteral("color:#555;"));
  xrefBox->addWidget(xrefStatus_);
  xrefBox->addWidget(new QLabel(QStringLiteral("结果（入边/数据/字符串/裸指针）"), this));
  xrefIncomingFilterEdit_ = new QLineEdit(this);
  xrefIncomingFilterEdit_->setPlaceholderText(QStringLiteral("过滤入边（R-421）"));
  xrefIncomingFilterEdit_->setClearButtonEnabled(true);
  connect(xrefIncomingFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyXrefIncomingFilter(); });
  xrefBox->addWidget(xrefIncomingFilterEdit_);
  xrefIncoming_ = new QListWidget(this);
  xrefIncoming_->setUniformItemSizes(true);
  xrefIncoming_->setToolTip(
      QStringLiteral("双击跟到源址（进跟跳栈）；裸指针跟存放址（反汇可能 ???）"));
  xrefBox->addWidget(xrefIncoming_, 2);
  {
    auto* row = new QHBoxLayout();
    auto* copyBtn = new QPushButton(QStringLiteral("复制入边"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit xrefIncomingCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出入边"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit xrefIncomingExportRequested(); });
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    xrefBox->addLayout(row);
  }
  xrefBox->addWidget(new QLabel(QStringLiteral("出边"), this));
  xrefOutgoingFilterEdit_ = new QLineEdit(this);
  xrefOutgoingFilterEdit_->setPlaceholderText(QStringLiteral("过滤出边（R-422）"));
  xrefOutgoingFilterEdit_->setClearButtonEnabled(true);
  connect(xrefOutgoingFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyXrefOutgoingFilter(); });
  xrefBox->addWidget(xrefOutgoingFilterEdit_);
  xrefOutgoing_ = new QListWidget(this);
  xrefOutgoing_->setMaximumHeight(72);
  xrefBox->addWidget(xrefOutgoing_);
  {
    auto* row = new QHBoxLayout();
    auto* copyBtn = new QPushButton(QStringLiteral("复制出边"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit xrefOutgoingCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出出边"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit xrefOutgoingExportRequested(); });
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    xrefBox->addLayout(row);
  }
  rightCol->addLayout(xrefBox, 2);

  connect(xrefAnalyzeBtn_, &QPushButton::clicked, this, [this]() {
    if (xrefBusy_) return;
    quint64 addr = 0;
    if (!currentDisasmAddr(&addr) || addr == 0) {
      if (xrefStatus_) xrefStatus_->setText(QStringLiteral("请先选中反汇行（定位模块）"));
      return;
    }
    setXrefBusy(QStringLiteral("分析模块中…"));
    emit analyzeModuleRequested(addr);
  });
  connect(xrefFindBtn_, &QPushButton::clicked, this, [this]() {
    if (xrefBusy_) return;
    quint64 target = 0;
    if (!currentDisasmAddr(&target) || target == 0) {
      if (xrefStatus_) xrefStatus_->setText(QStringLiteral("请先选中反汇行"));
      return;
    }
    int kind = xrefScopeCombo_ ? xrefScopeCombo_->currentData().toInt() : 0;
    int matchMode = xrefMatchModeCombo_ ? xrefMatchModeCombo_->currentData().toInt() : 0;
    quint64 cStart = 0, cSize = 0;
    if (kind == 2) {
      bool ok = false;
      const QString a = QInputDialog::getText(
          this, QStringLiteral("自选区"), QStringLiteral("起始址（hex，可带 0x）"),
          QLineEdit::Normal, QStringLiteral("0x%1").arg(target, 0, 16), &ok);
      if (!ok) return;
      if (!parseHexAddr(a.trimmed(), &cStart) || cStart == 0) {
        if (xrefStatus_) xrefStatus_->setText(QStringLiteral("自选区起始无效"));
        return;
      }
      const QString s = QInputDialog::getText(
          this, QStringLiteral("自选区"), QStringLiteral("大小（hex 字节数）"),
          QLineEdit::Normal, QStringLiteral("0x100000"), &ok);
      if (!ok) return;
      if (!parseHexAddr(s.trimmed(), &cSize) || cSize == 0) {
        if (xrefStatus_) xrefStatus_->setText(QStringLiteral("自选区大小无效"));
        return;
      }
    }
    setXrefBusy(QStringLiteral("扫描中…"));
    emit xrefFindRequested(target, kind, cStart, cSize, matchMode);
  });
  connect(xrefIncoming_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    const quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (addr != 0) emit gotoDisasmRequested(addr);
  });
  connect(xrefOutgoing_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    const quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (addr != 0) emit gotoDisasmRequested(addr);
  });

  setRegBtn_ = new QPushButton(QStringLiteral("改寄存器…"), this);
  setRegBtn_->setToolTip(QStringLiteral("D101/R-691：闸上 SetContextDataEx · rax/…/rip/段寄存器"));
  connect(setRegBtn_, &QPushButton::clicked, this, [this]() {
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, QStringLiteral("改寄存器"), QStringLiteral("寄存器名（rax/rbx/…/rip）"),
        QLineEdit::Normal, QStringLiteral("rax"), &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    const QString valText = QInputDialog::getText(
        this, QStringLiteral("改寄存器"), QStringLiteral("新值（十进制或 0x…）"), QLineEdit::Normal,
        QStringLiteral("0"), &ok);
    if (!ok) return;
    QString t = valText.trimmed();
    int base = 10;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
      t = t.mid(2);
      base = 16;
    }
    const quint64 v = t.toULongLong(&ok, base);
    if (!ok) return;
    emit setRegisterRequested(name.trimmed(), v);
  });
  setGprBtn_ = new QPushButton(QStringLiteral("改 RAX～R15…"), this);
  setGprBtn_->setEnabled(false);
  setGprBtn_->setToolTip(QStringLiteral("G-CPU-REG：闸停时写通用寄存器，只收十六进制"));
  connect(setGprBtn_, &QPushButton::clicked, this, [this]() {
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, QStringLiteral("改通用寄存器"),
        QStringLiteral("RAX RBX RCX RDX RSI RDI RBP RSP R8～R15"),
        QLineEdit::Normal, QStringLiteral("rax"), &ok);
    if (!ok) return;
    const QString n = name.trimmed().toLower();
    const QStringList allow = {QStringLiteral("rax"), QStringLiteral("rbx"), QStringLiteral("rcx"),
                               QStringLiteral("rdx"), QStringLiteral("rsi"), QStringLiteral("rdi"),
                               QStringLiteral("rbp"), QStringLiteral("rsp"), QStringLiteral("r8"),
                               QStringLiteral("r9"),  QStringLiteral("r10"), QStringLiteral("r11"),
                               QStringLiteral("r12"), QStringLiteral("r13"), QStringLiteral("r14"),
                               QStringLiteral("r15")};
    if (!allow.contains(n)) {
      emit bottomNoticeRequested(QStringLiteral("只接受 RAX～R15"), QString());
      return;
    }
    const QString valText = QInputDialog::getText(
        this, QStringLiteral("改通用寄存器"), QStringLiteral("十六进制（可带 0x）"),
        QLineEdit::Normal, QStringLiteral("0"), &ok);
    if (!ok) return;
    QString t = valText.trimmed();
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
    if (t.isEmpty()) {
      emit bottomNoticeRequested(QStringLiteral("非法十六进制"), QString());
      return;
    }
    for (const QChar c : t) {
      const bool hex = (c >= QLatin1Char('0') && c <= QLatin1Char('9')) ||
                       (c >= QLatin1Char('a') && c <= QLatin1Char('f')) ||
                       (c >= QLatin1Char('A') && c <= QLatin1Char('F'));
      if (!hex) {
        emit bottomNoticeRequested(QStringLiteral("非法十六进制"), QString());
        return;
      }
    }
    const quint64 v = t.toULongLong(&ok, 16);
    if (!ok) {
      emit bottomNoticeRequested(QStringLiteral("非法十六进制"), QString());
      return;
    }
    emit setRegisterRequested(n, v);
  });
  // FB-Chrome：改寄存器进顶栏「调试」菜单
  auto* flagBtn = new QPushButton(QStringLiteral("改 FLAGS"), this);
  flagBtn->setToolTip(QStringLiteral("R-651：闸上切换 CF/PF/AF/ZF/SF/DF/OF"));
  {
    auto* menu = new QMenu(flagBtn);
    const char* bits[] = {"CF", "PF", "AF", "ZF", "SF", "DF", "OF"};
    for (const char* b : bits) {
      const QString name = QString::fromLatin1(b);
      QAction* onAct = menu->addAction(QStringLiteral("置 %1=1").arg(name));
      connect(onAct, &QAction::triggered, this, [this, name]() { emit flagBitSetRequested(name, true); });
      QAction* offAct = menu->addAction(QStringLiteral("清 %1=0").arg(name));
      connect(offAct, &QAction::triggered, this, [this, name]() { emit flagBitSetRequested(name, false); });
      menu->addSeparator();
    }
    flagBtn->setMenu(menu);
  }
  auto* segBtn = new QPushButton(QStringLiteral("改段寄存器"), this);
  segBtn->setToolTip(QStringLiteral("R-691：闸上改 CS/DS/ES/FS/GS/SS 选择子"));
  {
    auto* menu = new QMenu(segBtn);
    const char* segs[] = {"CS", "DS", "ES", "FS", "GS", "SS"};
    for (const char* s : segs) {
      const QString name = QString::fromLatin1(s);
      QAction* act = menu->addAction(QStringLiteral("改 %1…").arg(name));
      connect(act, &QAction::triggered, this, [this, name]() {
        bool ok = false;
        const QString valText = QInputDialog::getText(
            this, QStringLiteral("改段选择子"),
            QStringLiteral("%1（十六进制选择子，如 0x2B）").arg(name), QLineEdit::Normal,
            QStringLiteral("0x"), &ok);
        if (!ok) return;
        QString t = valText.trimmed();
        int base = 10;
        if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
          t = t.mid(2);
          base = 16;
        }
        const quint64 v = t.toULongLong(&ok, base);
        if (!ok) return;
        emit setRegisterRequested(name.toLower(), v);
      });
    }
    segBtn->setMenu(menu);
  }
  status_ = new QLabel(QStringLiteral("A · 调试"), this);

  // FB-CPU 加厚：侧栏箭头（跟跳栈）— 页内保留细条，不进 hiddenChrome
  auto* disasmCol = new QVBoxLayout();
  auto* disasmNavRow = new QHBoxLayout();
  disasmNavBackBtn_ = new QPushButton(QStringLiteral("←"), this);
  disasmNavBackBtn_->setFixedWidth(32);
  disasmNavBackBtn_->setEnabled(false);
  disasmNavBackBtn_->setToolTip(QStringLiteral("FB-CPU：反汇跟跳后退"));
  connect(disasmNavBackBtn_, &QPushButton::clicked, this, [this]() { navigateDisasmHistory(-1); });
  disasmNavFwdBtn_ = new QPushButton(QStringLiteral("→"), this);
  disasmNavFwdBtn_->setFixedWidth(32);
  disasmNavFwdBtn_->setEnabled(false);
  disasmNavFwdBtn_->setToolTip(QStringLiteral("FB-CPU：反汇跟跳前进"));
  connect(disasmNavFwdBtn_, &QPushButton::clicked, this, [this]() { navigateDisasmHistory(+1); });
  disasmFollowBtn_ = new QPushButton(QStringLiteral("跟跳目标"), this);
  disasmFollowBtn_->setToolTip(QStringLiteral("R-672：跟当前行 → 0xDEST（压跟跳栈）"));
  connect(disasmFollowBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = disasm_ ? disasm_->currentItem() : nullptr;
    if (!item) {
      emit followDisasmTargetRequested(0);
      return;
    }
    quint64 tgt = item->data(Qt::UserRole + 1).toULongLong();
    if (!tgt) parseFollowTargetFromDisasmLine(item->text(), &tgt);
    quint64 from = 0;
    parseAddrFromDisasmLine(item->text(), &from);
    disasmNavPendingFrom_ = tgt != 0 ? from : 0;
    emit followDisasmTargetRequested(tgt);
    disasmNavPendingFrom_ = 0;
  });
  disasmNavRow->addWidget(disasmNavBackBtn_);
  disasmNavRow->addWidget(disasmNavFwdBtn_);
  auto* clearNavBtn = new QPushButton(QStringLiteral("清空历史"), this);
  clearNavBtn->setToolTip(QStringLiteral("R-1091：清空跟跳历史迷你列表（←→ 同步灰）"));
  connect(clearNavBtn, &QPushButton::clicked, this, [this]() {
    disasmNavHistory_.clear();
    disasmNavInsn_.clear();
    disasmNavFrom_.clear();
    disasmNavPendingFrom_ = 0;
    disasmNavIndex_ = -1;
    disasmNavIndexBeforeApply_ = -1;
    disasmNavApplying_ = false;
    updateDisasmNavButtons();
  });
  disasmNavRow->addWidget(clearNavBtn);
  auto navHistoryText = [this]() -> QString {
    if (disasmNavHistory_.isEmpty()) return {};
    QStringList lines;
    for (int i = 0; i < disasmNavHistory_.size(); ++i)
      lines << disasmNavHistoryLine(i);
    return lines.join(QLatin1Char('\n'));
  };
  disasmNavCopyBtn_ = new QPushButton(QStringLiteral("复制全部"), this);
  disasmNavCopyBtn_->setEnabled(false);
  disasmNavCopyBtn_->setToolTip(QStringLiteral("G-CPU-NAV：复制跟跳历史；空历史拒绝"));
  connect(disasmNavCopyBtn_, &QPushButton::clicked, this, [this, navHistoryText]() {
    const QString text = navHistoryText();
    if (text.isEmpty()) {
      emit bottomNoticeRequested(QStringLiteral("跟跳历史为空"), QString());
      return;
    }
    QApplication::clipboard()->setText(text);
    emit bottomNoticeRequested(QString(),
                               QStringLiteral("已复制跟跳历史 %1 条").arg(disasmNavHistory_.size()));
  });
  disasmNavExportBtn_ = new QPushButton(QStringLiteral("导出历史"), this);
  disasmNavExportBtn_->setEnabled(false);
  disasmNavExportBtn_->setToolTip(QStringLiteral("G-CPU-NAV：导出跟跳历史并记住路径"));
  connect(disasmNavExportBtn_, &QPushButton::clicked, this, [this, navHistoryText]() {
    const QString text = navHistoryText();
    if (text.isEmpty()) {
      emit bottomNoticeRequested(QStringLiteral("跟跳历史为空"), QString());
      return;
    }
    QSettings s;
    const QString last = s.value(QStringLiteral("disasmNavHistoryExport/lastPath")).toString();
    const QString start = last.isEmpty() ? QStringLiteral("novuslab-disasm-nav.txt") : last;
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出跟跳历史"), start, QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      emit bottomNoticeRequested(QStringLiteral("无法写文件"), QString());
      return;
    }
    QTextStream out(&f);
    out << text;
    s.setValue(QStringLiteral("disasmNavHistoryExport/lastPath"), path);
    emit bottomNoticeRequested(QString(), QStringLiteral("跟跳历史已导出 %1").arg(path));
  });
  disasmNavRow->addWidget(disasmNavCopyBtn_);
  disasmNavRow->addWidget(disasmNavExportBtn_);
  disasmNavRow->addWidget(disasmFollowBtn_);
  disasmNavFromBtn_ = new QPushButton(QStringLiteral("跟来处"), this);
  disasmNavFromBtn_->setEnabled(false);
  disasmNavFromBtn_->setToolTip(
      QStringLiteral("G-CPU-FROM：选中带「来自」的历史行，回到离开的那一条；双击仍跟那一窗"));
  connect(disasmNavFromBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = disasmNavHistoryList_ ? disasmNavHistoryList_->currentItem() : nullptr;
    const int idx = item && disasmNavHistoryList_ ? disasmNavHistoryList_->row(item) : -1;
    const quint64 from =
        (idx >= 0 && idx < disasmNavFrom_.size()) ? disasmNavFrom_.at(idx) : 0;
    if (from == 0) {
      emit bottomNoticeRequested(QStringLiteral("这一行没有来处"), QString());
      return;
    }
    emit gotoDisasmRequested(from);
  });
  disasmNavRow->addWidget(disasmNavFromBtn_);
  disasmRunToBtn_ = new QPushButton(QStringLiteral("跑到这里"), this);
  disasmRunToBtn_->setEnabled(false);
  disasmRunToBtn_->setToolTip(
      QStringLiteral("G-CPU-RUN：闸停时跑到选中行；未闸停灰。已有断点则沿用"));
  connect(disasmRunToBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = disasm_ ? disasm_->currentItem() : nullptr;
    quint64 addr = 0;
    if (!item || !parseAddrFromDisasmLine(item->text(), &addr) || addr == 0) {
      emit bottomNoticeRequested(QStringLiteral("这一行没有地址"), QString());
      return;
    }
    if (lastHighlightCip_ != 0 && addr == lastHighlightCip_) {
      emit bottomNoticeRequested(QStringLiteral("已经在这一行"), QString());
      return;
    }
    emit runToDisasmLineRequested(addr);
  });
  disasmNavRow->addWidget(disasmRunToBtn_);
  disasmDumpLineBtn_ = new QPushButton(QStringLiteral("Dump 这一行"), this);
  disasmDumpLineBtn_->setEnabled(false);
  disasmDumpLineBtn_->setToolTip(
      QStringLiteral("G-MEM-LINE：把选中反汇行的地址打开到同一个 Dump 工作台；未调试灰"));
  connect(disasmDumpLineBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = disasm_ ? disasm_->currentItem() : nullptr;
    quint64 addr = 0;
    if (!item || !parseAddrFromDisasmLine(item->text(), &addr) || addr == 0) {
      emit bottomNoticeRequested(QStringLiteral("这一行没有地址"), QString());
      return;
    }
    emit memoryMapDumpAtRequested(addr);
  });
  disasmNavRow->addWidget(disasmDumpLineBtn_);
  disasmNavRow->addWidget(flagBtn);
  disasmNavRow->addWidget(segBtn);
  disasmNavRow->addWidget(new QLabel(QStringLiteral("跟跳"), this));
  auto* scrollCipBtn = new QPushButton(QStringLiteral("滚到 CIP 高亮"), this);
  scrollCipBtn->setToolTip(QStringLiteral("R-484：就地滚到 ▶ CIP 行；无则回真 CIP"));
  connect(scrollCipBtn, &QPushButton::clicked, this, [this]() { scrollToCipHighlight(); });
  disasmNavRow->addWidget(scrollCipBtn);
  disasmGotoEdit_ = new QLineEdit(this);
  disasmGotoEdit_->setPlaceholderText(QStringLiteral("转到地址 0x…"));
  disasmGotoEdit_->setMaximumWidth(160);
  disasmGotoEdit_->setToolTip(QStringLiteral("R-861：Enter 跳转；压跟跳历史"));
  auto* gotoAddrBtn = new QPushButton(QStringLiteral("转"), this);
  gotoAddrBtn->setFixedWidth(28);
  gotoAddrBtn->setToolTip(QStringLiteral("R-861：转到地址"));
  auto doGotoAddr = [this]() {
    if (!disasmGotoEdit_) return;
    QString s = disasmGotoEdit_->text().trimmed();
    if (s.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) s = s.mid(2);
    bool ok = false;
    const quint64 addr = s.toULongLong(&ok, 16);
    // 非法址仍发 0，MainWindow viewDisasmAt 拒并诚实提示
    emit gotoDisasmRequested(ok ? addr : 0);
  };
  connect(gotoAddrBtn, &QPushButton::clicked, this, doGotoAddr);
  connect(disasmGotoEdit_, &QLineEdit::returnPressed, this, doGotoAddr);
  disasmNavRow->addWidget(disasmGotoEdit_);
  disasmNavRow->addWidget(gotoAddrBtn);
  disasmNavRow->addStretch(1);
  disasmCol->addLayout(disasmNavRow);
  cipBannerLabel_ = new QLabel(QStringLiteral("CIP 高亮：无"), this);
  cipBannerLabel_->setStyleSheet(QStringLiteral("color:#2a6; font-weight:600;"));
  cipBannerLabel_->setToolTip(QStringLiteral("R-483：N-29 CIP 当前行高亮"));
  disasmCol->addWidget(cipBannerLabel_);
  disasmNavHistoryList_ = new QListWidget(this);
  disasmNavHistoryList_->setMaximumHeight(72);
  disasmNavHistoryList_->setToolTip(
      QStringLiteral("R-731：跟跳历史迷你列表 · 双击跟跳 · 与 ←→ 同步 · 真停住清空"));
  disasmNavHistoryList_->addItem(QStringLiteral("（跟跳历史空）"));
  connect(disasmNavHistoryList_, &QListWidget::itemDoubleClicked, this,
          [this](QListWidgetItem* item) {
            if (!item) return;
            const int idx = disasmNavHistoryList_->row(item);
            if (idx < 0 || idx >= disasmNavHistory_.size()) return;
            disasmNavIndexBeforeApply_ = disasmNavIndex_;
            disasmNavIndex_ = idx;
            disasmNavApplying_ = true;
            updateDisasmNavButtons();
            emit gotoDisasmRequested(disasmNavHistory_.at(idx));
          });
  disasmCol->addWidget(disasmNavHistoryList_);
  disasmCol->addWidget(disasm_, 1);
  insnHelpLabel_ = new QLabel(QStringLiteral("帮助：选中反汇行查看助记符释义"), this);
  insnHelpLabel_->setWordWrap(true);
  insnHelpLabel_->setStyleSheet(QStringLiteral("color:#555;"));
  insnHelpLabel_->setToolTip(QStringLiteral("R-443：N-32 迷你助记符帮助"));
  disasmCol->addWidget(insnHelpLabel_);
  connect(disasm_, &QListWidget::currentRowChanged, this, [this](int) {
    if (!insnHelpLabel_ || !disasm_) return;
    const auto* it = disasm_->currentItem();
    if (!it) {
      insnHelpLabel_->setText(QStringLiteral("帮助：选中反汇行查看助记符释义"));
      return;
    }
    insnHelpLabel_->setText(QStringLiteral("帮助：%1")
                                .arg(DebugBackendClient::mnemonicHelpForDisasmLine(it->text())));
  });

  body->addLayout(left, 1);
  body->addLayout(disasmCol, 3);
  body->addLayout(rightCol, 1);
  root->addLayout(body, 1);
  root->addWidget(status_);

  hidePageCommandChrome();
  setupObjectContextMenus();

  setAttached(false);
  setBreakpointUiEnabled(false);
}

bool DebugModePage::eventFilter(QObject* watched, QEvent* event) {
  if (disasm_ && watched == disasm_->viewport() &&
      event->type() == QEvent::MouseButtonDblClick && bpUiEnabled_) {
    const auto* me = static_cast<QMouseEvent*>(event);
    if (auto* item = disasm_->itemAt(me->pos())) {
      quint64 addr = 0;
      if (parseAddrFromDisasmLine(item->text(), &addr)) {
        emit breakpointAddressRequested(addr);
        return true;
      }
    }
  }
  return QWidget::eventFilter(watched, event);
}

bool DebugModePage::parseHexAddr(const QString& token, quint64* out) {
  if (!out || token.isEmpty()) return false;
  QString t = token.trimmed();
  if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
  if (t.isEmpty()) return false;
  bool ok = false;
  const quint64 v = t.toULongLong(&ok, 16);
  if (!ok) return false;
  *out = v;
  return true;
}

bool DebugModePage::parseAddrFromDisasmLine(const QString& line, quint64* out) const {
  QString s = line.trimmed();
  if (s.isEmpty() || s.startsWith(QLatin1Char(';'))) return false;
  // R-487：CIP 高亮前缀；R-671：分支箭头前缀
  if (s.startsWith(QStringLiteral("▶"))) s = s.mid(1).trimmed();
  if (s.startsWith(QStringLiteral("→"))) s = s.mid(1).trimmed();
  // buildDisasm: "0123456789abcdef  instr"
  const QString token = s.section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
  return parseHexAddr(token, out);
}

bool DebugModePage::parseFollowTargetFromDisasmLine(const QString& line, quint64* out) const {
  if (!out) return false;
  *out = 0;
  // 取最后一个「→ 0x…」（避免行首侧栏前缀 → 误吃指令址）
  const QRegularExpression edge(QStringLiteral("→\\s*0x([0-9A-Fa-f]+)"));
  auto it = edge.globalMatch(line);
  QString last;
  while (it.hasNext()) last = it.next().captured(1);
  if (last.isEmpty()) return false;
  bool ok = false;
  const quint64 v = last.toULongLong(&ok, 16);
  if (!ok || v == 0) return false;
  *out = v;
  return true;
}

bool DebugModePage::parseAddrFromBpRow(const QString& row, quint64* out) const {
  // "Soft · 0xADDR" | "Soft · 0xADDR  ·  cond" | "HW · DRn · 0xADDR" | legacy "0xADDR"
  const int idx = row.indexOf(QStringLiteral("0x"), 0, Qt::CaseInsensitive);
  if (idx < 0) return false;
  int end = idx + 2;
  while (end < row.size()) {
    const QChar c = row.at(end);
    if (!((c >= QLatin1Char('0') && c <= QLatin1Char('9')) ||
          (c >= QLatin1Char('a') && c <= QLatin1Char('f')) ||
          (c >= QLatin1Char('A') && c <= QLatin1Char('F'))))
      break;
    ++end;
  }
  return parseHexAddr(row.mid(idx, end - idx), out);
}

bool DebugModePage::currentDisasmAddr(quint64* out) const {
  if (!out || !disasm_) return false;
  const auto* item = disasm_->currentItem();
  if (!item) item = disasm_->item(disasm_->currentRow() >= 0 ? disasm_->currentRow() : 0);
  if (!item) return false;
  return parseAddrFromDisasmLine(item->text(), out);
}

QString DebugModePage::currentDisasmLineText() const {
  if (!disasm_) return {};
  const auto* item = disasm_->currentItem();
  if (!item) item = disasm_->item(disasm_->currentRow() >= 0 ? disasm_->currentRow() : 0);
  return item ? item->text() : QString();
}

bool DebugModePage::currentDisasmInsnSpan(quint64* addrOut, int* lenOut) const {
  if (!addrOut || !lenOut || !disasm_) return false;
  *lenOut = 0;
  if (!currentDisasmAddr(addrOut) || *addrOut == 0) return false;
  int row = disasm_->currentRow();
  if (row < 0) {
    for (int i = 0; i < disasm_->count(); ++i) {
      quint64 a = 0;
      if (disasm_->item(i) && parseAddrFromDisasmLine(disasm_->item(i)->text(), &a) &&
          a == *addrOut) {
        row = i;
        break;
      }
    }
  }
  for (int i = row + 1; i < disasm_->count(); ++i) {
    const auto* it = disasm_->item(i);
    if (!it) continue;
    quint64 next = 0;
    if (!parseAddrFromDisasmLine(it->text(), &next) || next <= *addrOut) continue;
    const qint64 d = static_cast<qint64>(next - *addrOut);
    if (d > 0 && d <= 15) {
      *lenOut = static_cast<int>(d);
      return true;
    }
    break;
  }
  return true;  // addr 有效，len=0 表示未知槽
}

bool DebugModePage::parseCipFromRegsText(const QString& regsText, quint64* out) {
  if (!out) return false;
  *out = 0;
  const QStringList lines = regsText.split(QLatin1Char('\n'));
  for (const QString& raw : lines) {
    const QString line = raw.trimmed();
    if (!line.startsWith(QStringLiteral("RIP"), Qt::CaseInsensitive) &&
        !line.startsWith(QStringLiteral("EIP"), Qt::CaseInsensitive))
      continue;
    const QStringList parts = line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    if (parts.size() < 2) continue;
    quint64 a = 0;
    if (!parseHexAddr(parts.at(1), &a) || a == 0) continue;
    *out = a;
    return true;
  }
  return false;
}

void DebugModePage::fillDisasmList(const QStringList& disasmLines, quint64 highlightCip) {
  if (!disasm_) return;
  disasmLoading_ = true;
  disasm_->clear();
  lastHighlightCip_ = highlightCip;
  int highlightRow = -1;
  int firstAddrRow = -1;
  for (const QString& line : disasmLines) {
    if (line.trimmed().isEmpty()) continue;
    quint64 a = 0;
    const bool hasAddr = parseAddrFromDisasmLine(line, &a) && a != 0;
    quint64 follow = 0;
    const bool hasFollow = parseFollowTargetFromDisasmLine(line, &follow) && follow != 0;
    QString display = line;
    if (hasAddr && highlightCip != 0 && a == highlightCip &&
        !display.trimmed().startsWith(QStringLiteral("▶"))) {
      display = QStringLiteral("▶ ") + display;
    } else if (hasFollow && !display.trimmed().startsWith(QStringLiteral("▶")) &&
               !display.trimmed().startsWith(QStringLiteral("→"))) {
      display = QStringLiteral("→ ") + display;
    }
    auto* item = new QListWidgetItem(display);
    if (hasFollow) item->setData(Qt::UserRole + 1, follow);
    if (hasFollow && !(hasAddr && highlightCip != 0 && a == highlightCip)) {
      item->setForeground(QBrush(QColor(0x15, 0x65, 0xC0)));
    }
    disasm_->addItem(item);
    if (!hasAddr) continue;
    if (firstAddrRow < 0) firstAddrRow = disasm_->count() - 1;
    if (highlightCip != 0 && a == highlightCip) highlightRow = disasm_->count() - 1;
  }
  if (highlightRow < 0 && highlightCip != 0) highlightRow = firstAddrRow;  // 窗首≈CIP 时兜底
  if (highlightRow >= 0) {
    if (auto* it = disasm_->item(highlightRow)) {
      it->setBackground(QColor(32, 72, 40));
      it->setForeground(QColor(210, 255, 210));
      QFont f = it->font();
      f.setBold(true);
      it->setFont(f);
      disasm_->setCurrentRow(highlightRow);
      disasm_->scrollToItem(it, QAbstractItemView::PositionAtCenter);
    }
  } else if (disasm_->count() > 0) {
    disasm_->setCurrentRow(0);
  }
  if (cipBannerLabel_) {
    if (highlightCip != 0 && highlightRow >= 0) {
      cipBannerLabel_->setText(
          QStringLiteral("CIP 高亮 0x%1 · 行 %2").arg(highlightCip, 0, 16).arg(highlightRow + 1));
    } else if (highlightCip != 0) {
      cipBannerLabel_->setText(
          QStringLiteral("CIP 0x%1 · 当前窗无匹配行").arg(highlightCip, 0, 16));
    } else {
      cipBannerLabel_->setText(QStringLiteral("CIP 高亮：无"));
    }
  }

  quint64 base = highlightCip;
  if (base == 0 && firstAddrRow >= 0) {
    parseAddrFromDisasmLine(disasm_->item(firstAddrRow)->text(), &base);
  }
  const quint64 pendingFrom = disasmNavPendingFrom_;
  disasmNavPendingFrom_ = 0;
  if (disasmNavApplying_) {
    disasmNavApplying_ = false;
    disasmNavIndexBeforeApply_ = -1;
  } else if (base != 0) {
    if (disasmNavIndex_ >= 0 && disasmNavIndex_ + 1 < disasmNavHistory_.size()) {
      disasmNavHistory_.resize(disasmNavIndex_ + 1);
      disasmNavInsn_.resize(disasmNavIndex_ + 1);
      disasmNavFrom_.resize(disasmNavIndex_ + 1);
    }
    const QString insn = currentWindowFirstInsn();
    if (disasmNavHistory_.isEmpty() || disasmNavHistory_.last() != base) {
      disasmNavHistory_.append(base);
      disasmNavInsn_.append(insn);
      disasmNavFrom_.append(pendingFrom);
      disasmNavIndex_ = disasmNavHistory_.size() - 1;
    } else {
      if (!disasmNavInsn_.isEmpty()) disasmNavInsn_.last() = insn;
      if (pendingFrom != 0) {
        if (disasmNavFrom_.size() < disasmNavHistory_.size())
          disasmNavFrom_.resize(disasmNavHistory_.size());
        disasmNavFrom_.last() = pendingFrom;
      }
      disasmNavIndex_ = disasmNavHistory_.size() - 1;
    }
  }
  updateDisasmNavButtons();
  disasmLoading_ = false;
}

void DebugModePage::scrollToCipHighlight() {
  if (!disasm_ || disasm_->count() < 1) {
    emit returnToCipRequested();
    return;
  }
  int row = -1;
  for (int i = 0; i < disasm_->count(); ++i) {
    const auto* it = disasm_->item(i);
    if (!it) continue;
    if (it->text().trimmed().startsWith(QStringLiteral("▶"))) {
      row = i;
      break;
    }
    quint64 a = 0;
    if (lastHighlightCip_ != 0 && parseAddrFromDisasmLine(it->text(), &a) &&
        a == lastHighlightCip_) {
      row = i;
      break;
    }
  }
  if (row < 0) {
    emit returnToCipRequested();
    return;
  }
  if (auto* it = disasm_->item(row)) {
    it->setBackground(QColor(32, 72, 40));
    it->setForeground(QColor(210, 255, 210));
    QFont f = it->font();
    f.setBold(true);
    it->setFont(f);
    disasm_->setCurrentRow(row);
    disasm_->scrollToItem(it, QAbstractItemView::PositionAtCenter);
  }
  if (cipBannerLabel_ && lastHighlightCip_ != 0) {
    cipBannerLabel_->setText(
        QStringLiteral("CIP 高亮 0x%1 · 行 %2").arg(lastHighlightCip_, 0, 16).arg(row + 1));
  }
}

int DebugModePage::currentPatchPanelIndex() const {
  if (!patchList_) return -1;
  return patchList_->currentRow();
}

QString DebugModePage::currentWindowFirstInsn() const {
  if (!disasm_) return {};
  for (int i = 0; i < disasm_->count(); ++i) {
    const auto* it = disasm_->item(i);
    if (!it) continue;
    quint64 addr = 0;
    if (!parseAddrFromDisasmLine(it->text(), &addr) || addr == 0) continue;
    QString text = it->text().trimmed();
    if (text.startsWith(QStringLiteral("▶"))) text = text.mid(1).trimmed();
    if (text.startsWith(QStringLiteral("→"))) text = text.mid(1).trimmed();
    const int sp = text.indexOf(QLatin1Char(' '));
    if (sp < 0) return {};
    return text.mid(sp).trimmed();
  }
  return {};
}

QString DebugModePage::disasmNavHistoryLine(int index) const {
  if (index < 0 || index >= disasmNavHistory_.size()) return {};
  QString insn = index < disasmNavInsn_.size() ? disasmNavInsn_.at(index).trimmed() : QString();
  if (insn.isEmpty()) insn = QStringLiteral("无指令");
  QString line = QStringLiteral("%1  0x%2  %3")
                     .arg(index + 1)
                     .arg(disasmNavHistory_.at(index), 0, 16)
                     .arg(insn);
  if (index < disasmNavFrom_.size() && disasmNavFrom_.at(index) != 0)
    line += QStringLiteral("  来自 0x%1").arg(disasmNavFrom_.at(index), 0, 16);
  return line;
}

void DebugModePage::refreshDisasmNavHistoryList() {
  if (!disasmNavHistoryList_) return;
  disasmNavHistoryList_->clear();
  if (disasmNavHistory_.isEmpty()) {
    disasmNavHistoryList_->addItem(QStringLiteral("（跟跳历史空）"));
    return;
  }
  for (int i = 0; i < disasmNavHistory_.size(); ++i) {
    const quint64 a = disasmNavHistory_.at(i);
    auto* it = new QListWidgetItem(disasmNavHistoryLine(i));
    it->setData(Qt::UserRole, a);
    if (i == disasmNavIndex_) {
      it->setBackground(QColor(32, 72, 40));
      it->setForeground(QColor(210, 255, 210));
    }
    disasmNavHistoryList_->addItem(it);
  }
  if (disasmNavIndex_ >= 0 && disasmNavIndex_ < disasmNavHistoryList_->count())
    disasmNavHistoryList_->setCurrentRow(disasmNavIndex_);
}

void DebugModePage::updateDisasmNavButtons() {
  if (disasmNavBackBtn_)
    disasmNavBackBtn_->setEnabled(disasmNavIndex_ > 0);
  if (disasmNavFwdBtn_)
    disasmNavFwdBtn_->setEnabled(disasmNavIndex_ >= 0 &&
                                 disasmNavIndex_ + 1 < disasmNavHistory_.size());
  refreshDisasmNavHistoryList();
}

void DebugModePage::navigateDisasmHistory(int delta) {
  if (disasmNavHistory_.isEmpty()) return;
  const int next = disasmNavIndex_ + delta;
  if (next < 0 || next >= disasmNavHistory_.size()) return;
  disasmNavIndexBeforeApply_ = disasmNavIndex_;
  disasmNavIndex_ = next;
  disasmNavApplying_ = true;
  updateDisasmNavButtons();
  emit gotoDisasmRequested(disasmNavHistory_.at(disasmNavIndex_));
}

void DebugModePage::appendDisasmLines(const QStringList& disasmLines) {
  if (!disasm_) {
    disasmLoading_ = false;
    return;
  }
  for (const QString& line : disasmLines) {
    if (line.trimmed().isEmpty() || line.trimmed().startsWith(QLatin1Char(';'))) continue;
    quint64 a = 0;
    if (parseAddrFromDisasmLine(line, &a) && disasm_->count() > 0) {
      quint64 last = 0;
      if (parseAddrFromDisasmLine(disasm_->item(disasm_->count() - 1)->text(), &last) && last == a)
        continue;
    }
    disasm_->addItem(line);
  }
  disasmLoading_ = false;
}

void DebugModePage::prependDisasmLines(const QStringList& disasmLines) {
  if (!disasm_) {
    disasmLoading_ = false;
    return;
  }
  auto* bar = disasm_->verticalScrollBar();
  const int oldMax = bar ? bar->maximum() : 0;
  const int oldVal = bar ? bar->value() : 0;
  int inserted = 0;
  for (int i = disasmLines.size() - 1; i >= 0; --i) {
    const QString& line = disasmLines.at(i);
    if (line.trimmed().isEmpty() || line.trimmed().startsWith(QLatin1Char(';'))) continue;
    disasm_->insertItem(0, line);
    ++inserted;
  }
  if (bar && inserted > 0) bar->setValue(oldVal + (bar->maximum() - oldMax));
  disasmLoading_ = false;
}

void DebugModePage::onDisasmScroll(int value) {
  if (disasmLoading_ || !disasm_ || disasm_->count() < 1) return;
  auto* bar = disasm_->verticalScrollBar();
  if (!bar) return;
  constexpr int kEdge = 2;
  const bool atBottom = value >= bar->maximum() - kEdge;
  const bool atTop = value <= kEdge;
  if (!atBottom) disasmBottomLatch_ = false;
  if (!atTop) disasmTopLatch_ = false;
  if (atBottom && !disasmBottomLatch_) {
    for (int i = disasm_->count() - 1; i >= 0; --i) {
      quint64 addr = 0;
      if (parseAddrFromDisasmLine(disasm_->item(i)->text(), &addr) && addr != 0) {
        disasmBottomLatch_ = true;
        disasmLoading_ = true;
        emit disasmExtendForwardRequested(addr);
        return;
      }
    }
  } else if (atTop && !disasmTopLatch_) {
    for (int i = 0; i < disasm_->count(); ++i) {
      quint64 addr = 0;
      if (parseAddrFromDisasmLine(disasm_->item(i)->text(), &addr) && addr != 0) {
        disasmTopLatch_ = true;
        disasmLoading_ = true;
        emit disasmExtendBackwardRequested(addr);
        return;
      }
    }
  }
}

void DebugModePage::setAttached(bool attached) {
  banner_->setVisible(!attached);
  if (!attached) {
    status_->setText(QStringLiteral("A · 调试 · 未附加"));
  } else {
    status_->setText(QStringLiteral("A · 调试 · 已锚定（可进入调试）"));
  }
}

void DebugModePage::setEnterDebugEnabled(bool on) {
  enterDebugBtn_->setEnabled(on);
}

void DebugModePage::setStoppedSnapshot(const QStringList& disasmLines, const QString& regsText) {
  // 真停住：跟跳栈重开
  disasmNavHistory_.clear();
  disasmNavInsn_.clear();
  disasmNavFrom_.clear();
  disasmNavPendingFrom_ = 0;
  disasmNavIndex_ = -1;
  disasmNavApplying_ = false;
  applyDisasmView(disasmLines, regsText);
  status_->setText(QStringLiteral("A · 调试 · 已停住（反汇+寄存器 · FB-CPU）"));
}

void DebugModePage::abortDisasmNavApply() {
  if (disasmNavIndexBeforeApply_ >= 0) disasmNavIndex_ = disasmNavIndexBeforeApply_;
  disasmNavIndexBeforeApply_ = -1;
  disasmNavApplying_ = false;
  updateDisasmNavButtons();
}
void DebugModePage::setXrefBusy(const QString& status) {
  xrefBusy_ = true;
  if (xrefFindBtn_) xrefFindBtn_->setEnabled(false);
  if (xrefAnalyzeBtn_) xrefAnalyzeBtn_->setEnabled(false);
  if (xrefStatus_) xrefStatus_->setText(status);
}

void DebugModePage::setXrefResults(const QString& scopeLabel, const QStringList& incoming,
                                   const QStringList& outgoing, const QString& error) {
  xrefBusy_ = false;
  if (xrefFindBtn_) xrefFindBtn_->setEnabled(true);
  if (xrefAnalyzeBtn_) xrefAnalyzeBtn_->setEnabled(true);
  if (!error.isEmpty()) {
    if (xrefStatus_) xrefStatus_->setText(error);
    allXrefIncomingRows_ = QStringList{error};
    allXrefOutgoingRows_.clear();
    applyXrefIncomingFilter();
    applyXrefOutgoingFilter();
    return;
  }
  if (xrefStatus_)
    xrefStatus_->setText(scopeLabel.isEmpty() ? QStringLiteral("完成") : scopeLabel);
  allXrefIncomingRows_.clear();
  for (const QString& line : incoming) {
    if (line.trimmed().isEmpty()) continue;
    QString t = line;
    if (t.contains(QStringLiteral("indirect"))) t += QStringLiteral(" · 间接·未解析");
    allXrefIncomingRows_ << t;
  }
  allXrefOutgoingRows_.clear();
  for (const QString& line : outgoing) {
    if (line.trimmed().isEmpty()) continue;
    QString t = line;
    if (t.contains(QStringLiteral("indirect"))) t += QStringLiteral(" · 间接·未解析");
    allXrefOutgoingRows_ << t;
  }
  applyXrefIncomingFilter();
  applyXrefOutgoingFilter();
}



void DebugModePage::applyRegsTextWithChangeHighlight(const QString& regsText) {
  if (!regs_) return;
  regs_->setPlainText(regsText);
  QList<QTextEdit::ExtraSelection> extras;
  if (!lastRegsText_.isEmpty()) {
    auto splitReg = [](const QString& line, QString* key, QString* val) -> bool {
      const int eq = line.indexOf(QLatin1Char('='));
      if (eq > 0) {
        *key = line.left(eq).trimmed();
        *val = line.mid(eq + 1).trimmed();
        return !key->isEmpty();
      }
      const QString trimmed = line.trimmed();
      const int sp = trimmed.indexOf(QLatin1Char(' '));
      if (sp <= 0) return false;
      *key = trimmed.left(sp);
      *val = trimmed.mid(sp).trimmed();
      return !key->isEmpty();
    };
    QHash<QString, QString> oldMap;
    for (const QString& line : lastRegsText_.split(QLatin1Char('\n'))) {
      QString key;
      QString val;
      if (!splitReg(line, &key, &val)) continue;
      oldMap.insert(key, val);
    }
    QTextCharFormat fmt;
    fmt.setBackground(QColor(255, 220, 120));
    QTextDocument* doc = regs_->document();
    const QStringList newLines = regsText.split(QLatin1Char('\n'));
    for (int i = 0; i < newLines.size(); ++i) {
      const QString& line = newLines.at(i);
      QString key;
      QString val;
      if (!splitReg(line, &key, &val)) continue;
      if (!oldMap.contains(key) || oldMap.value(key) == val) continue;
      const QTextBlock block = doc->findBlockByNumber(i);
      if (!block.isValid()) continue;
      QTextEdit::ExtraSelection sel;
      sel.format = fmt;
      sel.cursor = QTextCursor(block);
      sel.cursor.select(QTextCursor::LineUnderCursor);
      extras.append(sel);
    }
  }
  regs_->setExtraSelections(extras);
  lastRegsText_ = regsText;
}

void DebugModePage::applyDisasmView(const QStringList& disasmLines, const QString& regsText) {
  disasmBottomLatch_ = false;
  disasmTopLatch_ = false;
  applyRegsTextWithChangeHighlight(regsText);
  quint64 cip = 0;
  parseCipFromRegsText(regsText, &cip);
  fillDisasmList(disasmLines, cip);
}

void DebugModePage::setModuleRows(const QStringList& rows) {
  allModuleRows_ = rows;
  applyModuleFilter();
}

void DebugModePage::setupSymbolSourcePanel(QVBoxLayout* left) {
  if (!left) return;
  left->addWidget(new QLabel(QStringLiteral("符号树（模块→导出）"), this));
  symbolFilterEdit_ = new QLineEdit(this);
  symbolFilterEdit_->setPlaceholderText(QStringLiteral("过滤符号树（子串）"));
  symbolFilterEdit_->setClearButtonEnabled(true);
  symbolFilterEdit_->setToolTip(QStringLiteral("W2-207：按子串过滤模块与导出行"));
  connect(symbolFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applySymbolTreeFilter(); });
  left->addWidget(symbolFilterEdit_);
  symbolTree_ = new QTreeWidget(this);
  symbolTree_->setHeaderHidden(true);
  symbolTree_->setRootIsDecorated(true);
  symbolTree_->setUniformRowHeights(true);
  symbolTree_->setToolTip(QStringLiteral("双击模块基址或导出行 → 跳转反汇编（R-133）"));
  connect(symbolTree_, &QTreeWidget::itemDoubleClicked, this,
          [this](QTreeWidgetItem* item, int) {
            if (!item) return;
            const QString role = item->data(0, Qt::UserRole).toString();
            quint64 addr = 0;
            if (!parseHexAddr(role.isEmpty() ? item->text(0).section(QLatin1Char(' '), 0, 0) : role,
                              &addr) ||
                addr == 0)
              return;
            emit gotoDisasmRequested(addr);
          });
  left->addWidget(symbolTree_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* copyBtn = new QPushButton(QStringLiteral("复制树"), this);
    copyBtn->setToolTip(QStringLiteral("W2-208：复制符号树文本"));
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit symbolTreeCopyRequested(); });
    auto* expandBtn = new QPushButton(QStringLiteral("展开"), this);
    connect(expandBtn, &QPushButton::clicked, this, [this]() {
      if (symbolTree_) symbolTree_->expandToDepth(1);
    });
    auto* collapseBtn = new QPushButton(QStringLiteral("折叠"), this);
    connect(collapseBtn, &QPushButton::clicked, this, [this]() {
      if (symbolTree_) symbolTree_->collapseAll();
    });
    row->addWidget(copyBtn);
    row->addWidget(expandBtn);
    row->addWidget(collapseBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("PDB 搜索路径"), this));
  pdbPathEdit_ = new QLineEdit(this);
  pdbPathEdit_->setPlaceholderText(QStringLiteral("可选；空=系统默认；多分号分隔"));
  pdbPathEdit_->setToolTip(QStringLiteral("PDB 路径持久化到本机设置"));
  {
    QSettings s(QStringLiteral("NovusLab"), QStringLiteral("NovusLab"));
    const QString saved = s.value(QStringLiteral("pdbSearchPath")).toString();
    if (!saved.isEmpty()) pdbPathEdit_->setText(saved);
  }
  connect(pdbPathEdit_, &QLineEdit::editingFinished, this, [this]() {
    const QString path = pdbPathEdit_ ? pdbPathEdit_->text().trimmed() : QString();
    QSettings s(QStringLiteral("NovusLab"), QStringLiteral("NovusLab"));
    s.setValue(QStringLiteral("pdbSearchPath"), path);
    emit pdbSearchPathEdited(path);
  });
  left->addWidget(pdbPathEdit_);

  left->addWidget(new QLabel(QStringLiteral("Source（常驻）"), this));
  sourcePanel_ = new QPlainTextEdit(this);
  sourcePanel_->setReadOnly(true);
  sourcePanel_->setMaximumBlockCount(4000);
  sourcePanel_->setPlainText(QStringLiteral("（进入调试后刷新 · 无 PDB 会诚实提示）"));
  left->addWidget(sourcePanel_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新"), this);
    connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit sourcePanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    copyBtn->setToolTip(QStringLiteral("R-278：复制 Source 面板"));
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit sourcePanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    expBtn->setToolTip(QStringLiteral("R-277：导出 Source 面板"));
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit sourcePanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }
}

void DebugModePage::applySymbolTreeFilter() {
  if (!symbolTree_) return;
  const QString needle =
      symbolFilterEdit_ ? symbolFilterEdit_->text().trimmed().toLower() : QString();
  symbolTree_->clear();
  if (allSymbolFlatRows_.isEmpty()) {
    auto* empty = new QTreeWidgetItem(symbolTree_);
    empty->setText(0, QStringLiteral("（空树 · 进入调试后随模块刷新）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  QString pendingMod;
  QString pendingRole;
  QStringList pendingChildren;
  int kept = 0;
  auto flush = [&]() {
    if (pendingMod.isEmpty()) return;
    const bool keepMod = needle.isEmpty() || pendingMod.toLower().contains(needle);
    QStringList kids;
    for (const QString& c : pendingChildren) {
      if (needle.isEmpty() || keepMod || c.toLower().contains(needle)) kids << c;
    }
    if (!keepMod && kids.isEmpty() && !needle.isEmpty()) {
      pendingMod.clear();
      pendingRole.clear();
      pendingChildren.clear();
      return;
    }
    auto* mod = new QTreeWidgetItem(symbolTree_);
    mod->setText(0, pendingMod);
    if (!pendingRole.isEmpty()) mod->setData(0, Qt::UserRole, pendingRole);
    mod->setExpanded(!needle.isEmpty());
    for (const QString& c : kids) {
      auto* child = new QTreeWidgetItem(mod);
      child->setText(0, c);
      const auto m = hx.match(c);
      if (m.hasMatch()) child->setData(0, Qt::UserRole, QStringLiteral("0x") + m.captured(1));
      ++kept;
    }
    ++kept;
    pendingMod.clear();
    pendingRole.clear();
    pendingChildren.clear();
  };
  for (const QString& row : allSymbolFlatRows_) {
    if (row.startsWith(QStringLiteral("  "))) {
      pendingChildren << row.trimmed();
    } else {
      flush();
      pendingMod = row;
      pendingRole.clear();
      const auto m = hx.match(row);
      if (m.hasMatch()) pendingRole = QStringLiteral("0x") + m.captured(1);
    }
  }
  flush();
  if (kept == 0) {
    auto* empty = new QTreeWidgetItem(symbolTree_);
    empty->setText(0, QStringLiteral("（过滤后无匹配）"));
  }
}

void DebugModePage::setSymbolTreeFlat(const QStringList& flatRows) {
  allSymbolFlatRows_ = flatRows;
  applySymbolTreeFilter();
}

void DebugModePage::setupLdrPanel(QVBoxLayout* left) {
  if (!left) return;
  left->addWidget(new QLabel(QStringLiteral("LDR（PEB InLoadOrder）"), this));
  ldrFilterEdit_ = new QLineEdit(this);
  ldrFilterEdit_->setPlaceholderText(QStringLiteral("过滤 LDR（路径/基址）"));
  ldrFilterEdit_->setClearButtonEnabled(true);
  connect(ldrFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyLdrFilter(); });
  left->addWidget(ldrFilterEdit_);
  ldrModules_ = new QListWidget(this);
  ldrModules_->addItem(QStringLiteral("（进入调试后刷新）"));
  ldrModules_->setToolTip(
      QStringLiteral("R-161～R-170：真读 PEB→Ldr；双击基址跳转；⚠ 行为对照/缺失告警"));
  connect(ldrModules_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 base = item->data(Qt::UserRole).toULongLong();
    if (!base) {
      if (!parseHexAddr(item->text().section(QLatin1Char(' '), 0, 0), &base) || base == 0) return;
    }
    emit gotoDisasmRequested(base);
  });
  left->addWidget(ldrModules_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新LDR"), this);
    connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit ldrRefreshRequested(); });
    auto* dumpLdrBtn = new QPushButton(QStringLiteral("Dump基址"), this);
    dumpLdrBtn->setToolTip(QStringLiteral("R-874：MapDump 跟 LDR 行基址"));
    connect(dumpLdrBtn, &QPushButton::clicked, this, [this]() {
      const auto* item = ldrModules_ ? ldrModules_->currentItem() : nullptr;
      if (!item) {
        emit moduleDumpBaseRequested(0);
        return;
      }
      quint64 base = item->data(Qt::UserRole).toULongLong();
      if (!base)
        parseHexAddr(item->text().section(QLatin1Char(' '), 0, 0), &base);
      emit moduleDumpBaseRequested(base);
    });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    copyBtn->setToolTip(QStringLiteral("R-168：复制 LDR 面板"));
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit ldrPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    expBtn->setToolTip(QStringLiteral("R-167：导出 LDR 面板"));
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit ldrPanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(dumpLdrBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("字符串（模块 ASCII）"), this));
  stringsFilterEdit_ = new QLineEdit(this);
  stringsFilterEdit_->setPlaceholderText(QStringLiteral("过滤字符串"));
  stringsFilterEdit_->setClearButtonEnabled(true);
  stringsFilterEdit_->setToolTip(QStringLiteral("R-395：子串过滤"));
  connect(stringsFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyStringsFilter(); });
  left->addWidget(stringsFilterEdit_);
  stringsList_ = new QListWidget(this);
  stringsList_->addItem(QStringLiteral("（进入调试后刷新）"));
  stringsList_->setToolTip(QStringLiteral("R-391～R-398：tip 模块 ASCII；双击跟串址"));
  connect(stringsList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit stringsGotoRequested(addr);
  });
  left->addWidget(stringsList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新字符串"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit stringsPanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit stringsPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit stringsPanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("UTF-16（模块）"), this));
  utf16FilterEdit_ = new QLineEdit(this);
  utf16FilterEdit_->setPlaceholderText(QStringLiteral("过滤 UTF-16"));
  utf16FilterEdit_->setClearButtonEnabled(true);
  utf16FilterEdit_->setToolTip(QStringLiteral("R-415：子串过滤"));
  connect(utf16FilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyUtf16Filter(); });
  left->addWidget(utf16FilterEdit_);
  utf16List_ = new QListWidget(this);
  utf16List_->addItem(QStringLiteral("（进入调试后刷新）"));
  utf16List_->setToolTip(QStringLiteral("R-411～R-418：tip 模块 UTF-16LE；双击跟串址"));
  connect(utf16List_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit utf16GotoRequested(addr);
  });
  left->addWidget(utf16List_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新UTF16"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit utf16PanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit utf16PanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit utf16PanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }
}

void DebugModePage::applyLdrFilter() {
  if (!ldrModules_) return;
  ldrModules_->clear();
  const QString needle =
      ldrFilterEdit_ ? ldrFilterEdit_->text().trimmed().toLower() : QString();
  if (allLdrRows_.isEmpty()) {
    ldrModules_->addItem(QStringLiteral("（无 LDR 行 · 进入调试后刷新）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("^\\s*0x([0-9A-Fa-f]+)"));
  int shown = 0;
  for (const QString& row : allLdrRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 base = m.captured(1).toULongLong(&ok, 16);
      if (ok && base != 0) it->setData(Qt::UserRole, base);
    }
    if (row.contains(QStringLiteral("⚠"))) {
      it->setForeground(QBrush(QColor(0xC0, 0x28, 0x28)));
    }
    ldrModules_->addItem(it);
    ++shown;
  }
  if (shown == 0) ldrModules_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setLdrModuleRows(const QStringList& rows) {
  allLdrRows_ = rows;
  applyLdrFilter();
}

QString DebugModePage::ldrPanelText() const { return listWidgetPlainText(ldrModules_); }

namespace {
bool traceRowIsCallOrJmp(const QString& row) {
  const int hx = row.indexOf(QStringLiteral("0x"), 0, Qt::CaseInsensitive);
  QString instr = hx >= 0 ? row.mid(hx) : row;
  const int sp = instr.indexOf(QLatin1Char(' '));
  if (sp >= 0) instr = instr.mid(sp).trimmed();
  const QString tok = instr.section(QLatin1Char(' '), 0, 0).toLower();
  return tok == QLatin1String("call") || tok == QLatin1String("callq") ||
         tok == QLatin1String("jmp") || tok == QLatin1String("jmpq");
}

bool traceDirectTarget(const QString& row, quint64* out) {
  if (out) *out = 0;
  if (!traceRowIsCallOrJmp(row)) return false;
  const int hx = row.indexOf(QStringLiteral("0x"), 0, Qt::CaseInsensitive);
  QString instr = hx >= 0 ? row.mid(hx) : row;
  int sp = instr.indexOf(QLatin1Char(' '));
  if (sp < 0) return false;
  instr = instr.mid(sp).trimmed();
  sp = instr.indexOf(QLatin1Char(' '));
  if (sp < 0) return false;
  QString rest = instr.mid(sp).trimmed();
  const int rax = rest.indexOf(QStringLiteral(" rax="));
  const int eax = rest.indexOf(QStringLiteral(" eax="));
  int brief = -1;
  if (rax >= 0 && eax >= 0) brief = qMin(rax, eax);
  else if (rax >= 0) brief = rax;
  else brief = eax;
  if (brief >= 0) rest = rest.left(brief).trimmed();
  if (rest.isEmpty() || rest.contains(QLatin1Char('[')) || rest.contains(QLatin1Char(' ')))
    return false;
  if (!rest.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) return false;
  bool ok = false;
  const quint64 target = rest.mid(2).toULongLong(&ok, 16);
  if (!ok || target == 0) return false;
  if (out) *out = target;
  return true;
}
}  // namespace

void DebugModePage::setupTracePanel(QVBoxLayout* left) {
  if (!left) return;
  left->addWidget(new QLabel(QStringLiteral("Trace（列/过滤/跟随）"), this));
  {
    auto* row = new QHBoxLayout();
    traceColModuleBox_ = new QCheckBox(QStringLiteral("模块"), this);
    traceColModuleBox_->setChecked(true);
    traceColModuleBox_->setToolTip(QStringLiteral("R-094：显示模块列"));
    traceColRawBox_ = new QCheckBox(QStringLiteral("原始"), this);
    traceColRawBox_->setChecked(false);
    traceColRawBox_->setToolTip(QStringLiteral("R-095：附加原始行"));
    traceFollowBox_ = new QCheckBox(QStringLiteral("跟随"), this);
    traceFollowBox_->setChecked(true);
    traceFollowBox_->setToolTip(QStringLiteral("R-099：刷新后滚到最新 CIP 行"));
    traceOnlyModuleBox_ = new QCheckBox(QStringLiteral("仅当前模块"), this);
    traceOnlyModuleBox_->setChecked(false);
    traceOnlyModuleBox_->setToolTip(
        QStringLiteral("R-821：只显示 CIP 属当前模块的行；与子串 AND；默认关"));
    connect(traceColModuleBox_, &QCheckBox::toggled, this, [this](bool) { emit traceColumnsChanged(); });
    connect(traceColRawBox_, &QCheckBox::toggled, this, [this](bool) { emit traceColumnsChanged(); });
    connect(traceOnlyModuleBox_, &QCheckBox::toggled, this, [this](bool) {
      emit traceCurrentModuleFilterToggled();
      applyTraceFilter();
    });
    row->addWidget(traceColModuleBox_);
    row->addWidget(traceColRawBox_);
    row->addWidget(traceFollowBox_);
    row->addWidget(traceOnlyModuleBox_);
    traceCallJmpBox_ = new QCheckBox(QStringLiteral("仅含 call/jmp"), this);
    traceCallJmpBox_->setChecked(false);
    traceCallJmpBox_->setToolTip(
        QStringLiteral("G-TR-CF：只留 call/jmp；与子串、仅当前模块一起生效；默认关"));
    connect(traceCallJmpBox_, &QCheckBox::toggled, this, [this](bool) { applyTraceFilter(); });
    row->addWidget(traceCallJmpBox_);
    row->addStretch(1);
    left->addLayout(row);
  }
  traceFilterEdit_ = new QLineEdit(this);
  traceFilterEdit_->setPlaceholderText(QStringLiteral("过滤 Trace（子串 / 0x 址）"));
  traceFilterEdit_->setClearButtonEnabled(true);
  traceFilterEdit_->setToolTip(QStringLiteral("R-096：过滤常驻 Trace 列表"));
  connect(traceFilterEdit_, &QLineEdit::textChanged, this, [this](const QString&) { applyTraceFilter(); });
  left->addWidget(traceFilterEdit_);
  traceCapacityLabel_ = new QLabel(QStringLiteral("容量 0/2000"), this);
  traceCapacityLabel_->setToolTip(QStringLiteral("R-100：薄 Trace 上限 kMaxTraceRows=2000"));
  left->addWidget(traceCapacityLabel_);
  traceList_ = new QListWidget(this);
  traceList_->setToolTip(QStringLiteral("双击行 → 反汇跟跳该 CIP（地址列）"));
  connect(traceList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (addr == 0) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (m.hasMatch()) {
        bool ok = false;
        addr = m.captured(1).toULongLong(&ok, 16);
        if (!ok) addr = 0;
      }
    }
    if (addr != 0) emit gotoDisasmRequested(addr);
  });
  traceList_->addItem(QStringLiteral("（开 Trace 录制后自动刷新）"));
  left->addWidget(traceList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* recBtn = new QPushButton(QStringLiteral("录制开关"), this);
    recBtn->setToolTip(QStringLiteral("R-091：开/停 Trace 录制（同顶栏 Trace）"));
    connect(recBtn, &QPushButton::clicked, this, [this]() { emit traceRequested(); });
    auto* clearBtn = new QPushButton(QStringLiteral("清空"), this);
    clearBtn->setToolTip(QStringLiteral("R-092：清空 Trace 缓冲"));
    connect(clearBtn, &QPushButton::clicked, this, [this]() { emit tracePanelClearRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit tracePanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit tracePanelExportRequested(); });
    traceFollowTargetBtn_ = new QPushButton(QStringLiteral("跟目标"), this);
    traceFollowTargetBtn_->setEnabled(false);
    traceFollowTargetBtn_->setToolTip(
        QStringLiteral("G-TR-TGT：选中 call/jmp 的直接地址时，反汇跟到目标；双击仍跟 CIP"));
    connect(traceFollowTargetBtn_, &QPushButton::clicked, this, [this]() {
      const auto* item = traceList_ ? traceList_->currentItem() : nullptr;
      quint64 target = 0;
      if (!item || !traceDirectTarget(item->text(), &target)) {
        emit bottomNoticeRequested(QStringLiteral("这一行没有直接目标"), QString());
        return;
      }
      emit gotoDisasmRequested(target);
    });
    row->addWidget(recBtn);
    row->addWidget(clearBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addWidget(traceFollowTargetBtn_);
    row->addStretch(1);
    left->addLayout(row);
  }
}

void DebugModePage::setTraceCurrentModuleName(const QString& mod) {
  traceCurrentModuleName_ = mod.trimmed();
  applyTraceFilter();
}

void DebugModePage::applyTraceFilter() {
  if (!traceList_) return;
  const QString needle = traceFilterEdit_ ? traceFilterEdit_->text().trimmed() : QString();
  const bool onlyMod = traceOnlyModuleBox_ && traceOnlyModuleBox_->isChecked();
  const bool callJmp = traceCallJmpBox_ && traceCallJmpBox_->isChecked();
  const QString modNeedle = traceCurrentModuleName_;
  traceList_->clear();
  if (allTraceRows_.isEmpty()) {
    traceList_->addItem(QStringLiteral("（无 Trace 行）"));
    if (traceCapacityLabel_) traceCapacityLabel_->setText(QStringLiteral("容量 0/2000"));
    return;
  }
  if (onlyMod && modNeedle.isEmpty()) {
    traceList_->addItem(QStringLiteral("（仅当前模块：无模块名 · 请先停住/开模块列）"));
    if (traceCapacityLabel_)
      traceCapacityLabel_->setText(
          QStringLiteral("容量 %1/2000（显示 0）").arg(allTraceRows_.size()));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  int shown = 0;
  for (const QString& row : allTraceRows_) {
    if (onlyMod && !row.contains(modNeedle, Qt::CaseInsensitive)) continue;
    if (callJmp && !traceRowIsCallOrJmp(row)) continue;
    if (!needle.isEmpty() && !row.contains(needle, Qt::CaseInsensitive)) continue;
    auto* item = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) item->setData(Qt::UserRole, QVariant::fromValue(addr));
    }
    traceList_->addItem(item);
    ++shown;
  }
  if (shown == 0) {
    traceList_->addItem(QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allTraceRows_.size()));
  }
  if (traceCapacityLabel_) {
    traceCapacityLabel_->setText(
        QStringLiteral("容量 %1/2000（显示 %2）").arg(allTraceRows_.size()).arg(shown));
  }
  if (traceFollowBox_ && traceFollowBox_->isChecked() && shown > 0) {
    traceList_->scrollToBottom();
    traceList_->setCurrentRow(traceList_->count() - 1);
  }
}

void DebugModePage::setTracePanelRows(const QStringList& rows) {
  allTraceRows_ = rows;
  applyTraceFilter();
}

QString DebugModePage::tracePanelText() const { return listWidgetPlainText(traceList_); }

void DebugModePage::setupThrPanels(QVBoxLayout* left) {
  if (!left) return;

  left->addWidget(new QLabel(QStringLiteral("TEB（视图线程）"), this));
  tebList_ = new QListWidget(this);
  tebList_->addItem(QStringLiteral("（进入调试后刷新）"));
  tebList_->setToolTip(QStringLiteral("R-201～R-207：TID/TEB/Stack/Self/ClientId/PEB；双击含址行跟跳"));
  connect(tebList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit gotoDisasmRequested(addr);
  });
  left->addWidget(tebList_);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新TEB"), this);
    connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit tebRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    copyBtn->setToolTip(QStringLiteral("R-210：复制 TEB 面板"));
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit tebPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    expBtn->setToolTip(QStringLiteral("R-209：导出 TEB 面板"));
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit tebPanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("栈槽（常驻）"), this));
  stackSlotList_ = new QListWidget(this);
  stackSlotList_->addItem(QStringLiteral("（进入调试后刷新）"));
  connect(stackSlotList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit stackSlotGotoRequested(addr);
  });
  left->addWidget(stackSlotList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新栈槽"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit stackSlotsPanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit stackSlotsPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit stackSlotsPanelExportRequested(); });
    auto* dumpBtn = new QPushButton(QStringLiteral("Dump选中"), this);
    dumpBtn->setToolTip(QStringLiteral("R-891：MapDump 跟选中槽值（=0x…）；与双击跟反汇不打架"));
    connect(dumpBtn, &QPushButton::clicked, this, [this]() {
      const auto* item = stackSlotList_ ? stackSlotList_->currentItem() : nullptr;
      if (!item) {
        emit memoryMapDumpAtRequested(0);
        return;
      }
      quint64 addr = item->data(Qt::UserRole).toULongLong();
      if (!addr) {
        const QRegularExpression hx(QStringLiteral("=\\s*0x([0-9A-Fa-f]+)"));
        const auto m = hx.match(item->text());
        if (m.hasMatch()) {
          bool ok = false;
          addr = m.captured(1).toULongLong(&ok, 16);
          if (!ok) addr = 0;
        }
      }
      emit memoryMapDumpAtRequested(addr);
    });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addWidget(dumpBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("调用栈（常驻）"), this));
  callStackList_ = new QListWidget(this);
  callStackList_->addItem(QStringLiteral("（进入调试后刷新）"));
  callStackList_->setToolTip(QStringLiteral("双击帧 → 跟 PC（R-133 同面）"));
  connect(callStackList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 pc = item->data(Qt::UserRole).toULongLong();
    if (!pc) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      pc = m.captured(1).toULongLong(&ok, 16);
      if (!ok || pc == 0) return;
    }
    emit callStackFrameGotoRequested(pc);
  });
  left->addWidget(callStackList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新调用栈"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit callStackPanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit callStackPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit callStackPanelExportRequested(); });
    auto* dumpBtn = new QPushButton(QStringLiteral("Dump 帧PC"), this);
    dumpBtn->setToolTip(QStringLiteral("R-931：MapDump 跟选中帧 PC；与双击跟反汇不打架"));
    connect(dumpBtn, &QPushButton::clicked, this, [this]() {
      const auto* item = callStackList_ ? callStackList_->currentItem() : nullptr;
      if (!item) {
        emit memoryMapDumpAtRequested(0);
        return;
      }
      quint64 pc = item->data(Qt::UserRole).toULongLong();
      if (!pc) {
        const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
        const auto m = hx.match(item->text());
        if (m.hasMatch()) {
          bool ok = false;
          pc = m.captured(1).toULongLong(&ok, 16);
          if (!ok) pc = 0;
        }
      }
      emit memoryMapDumpAtRequested(pc);
    });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addWidget(dumpBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("SEH / .pdata（常驻）"), this));
  sehFilterEdit_ = new QLineEdit(this);
  sehFilterEdit_->setPlaceholderText(QStringLiteral("过滤 SEH（址/序号）"));
  sehFilterEdit_->setClearButtonEnabled(true);
  sehFilterEdit_->setToolTip(QStringLiteral("R-365：子串过滤"));
  connect(sehFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applySehFilter(); });
  left->addWidget(sehFilterEdit_);
  sehList_ = new QListWidget(this);
  sehList_->addItem(QStringLiteral("（进入调试后刷新）"));
  sehList_->setToolTip(QStringLiteral("R-361～R-368：当前 tip 模块 .pdata；双击跟 Begin"));
  connect(sehList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit sehBeginGotoRequested(addr);
  });
  left->addWidget(sehList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新SEH"), this);
    connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit sehPanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    copyBtn->setToolTip(QStringLiteral("R-366：复制 SEH 面板"));
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit sehPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    expBtn->setToolTip(QStringLiteral("R-367：导出 SEH 面板"));
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit sehPanelExportRequested(); });
    auto* dumpBtn = new QPushButton(QStringLiteral("Dump选中"), this);
    dumpBtn->setToolTip(QStringLiteral("R-1021：MapDump 跟选中 .pdata Begin；与双击跟反汇不打架"));
    connect(dumpBtn, &QPushButton::clicked, this, [this]() {
      const auto* item = sehList_ ? sehList_->currentItem() : nullptr;
      if (!item) {
        emit memoryMapDumpAtRequested(0);
        return;
      }
      quint64 addr = item->data(Qt::UserRole).toULongLong();
      if (!addr) {
        const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
        const auto m = hx.match(item->text());
        if (m.hasMatch()) {
          bool ok = false;
          addr = m.captured(1).toULongLong(&ok, 16);
          if (!ok) addr = 0;
        }
      }
      emit memoryMapDumpAtRequested(addr);
    });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addWidget(dumpBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("补丁日志（会话）"), this));
  patchFilterEdit_ = new QLineEdit(this);
  patchFilterEdit_->setPlaceholderText(QStringLiteral("过滤补丁日志"));
  patchFilterEdit_->setClearButtonEnabled(true);
  patchFilterEdit_->setToolTip(QStringLiteral("R-375：子串过滤"));
  connect(patchFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyPatchFilter(); });
  left->addWidget(patchFilterEdit_);
  patchList_ = new QListWidget(this);
  patchList_->addItem(QStringLiteral("（无补丁 · 写内存/汇编后刷新）"));
  patchList_->setToolTip(QStringLiteral("R-371～R-378：sessionPatchLog；双击跟 0x 址"));
  connect(patchList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit patchLogGotoRequested(addr);
  });
  left->addWidget(patchList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新补丁"), this);
    connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit patchPanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit patchPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit patchPanelExportRequested(); });
    auto* rollbackBtn = new QPushButton(QStringLiteral("回滚选中"), this);
    rollbackBtn->setToolTip(QStringLiteral("R-503：写回 was: 原字节（闸停）"));
    connect(rollbackBtn, &QPushButton::clicked, this, [this]() {
      const int idx = currentPatchPanelIndex();
      if (idx < 0) return;
      emit patchPanelRollbackRequested(idx);
    });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addWidget(rollbackBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("Notes（会话）"), this));
  notesFilterEdit_ = new QLineEdit(this);
  notesFilterEdit_->setPlaceholderText(QStringLiteral("过滤笔记"));
  notesFilterEdit_->setClearButtonEnabled(true);
  notesFilterEdit_->setToolTip(QStringLiteral("R-385：子串过滤"));
  connect(notesFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyNotesFilter(); });
  left->addWidget(notesFilterEdit_);
  notesList_ = new QListWidget(this);
  notesList_->addItem(QStringLiteral("（无笔记 · 加/改当前行）"));
  notesList_->setToolTip(QStringLiteral("R-381～R-388：sessionNotes；双击跟跳"));
  connect(notesList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit notesGotoRequested(addr);
  });
  left->addWidget(notesList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新笔记"), this);
    connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit notesPanelRefreshRequested(); });
    auto* addBtn = new QPushButton(QStringLiteral("加/改"), this);
    addBtn->setToolTip(QStringLiteral("R-386：当前反汇行加/改笔记"));
    connect(addBtn, &QPushButton::clicked, this, [this]() { emit notesPanelAddEditRequested(); });
    auto* delBtn = new QPushButton(QStringLiteral("删"), this);
    connect(delBtn, &QPushButton::clicked, this, [this]() {
      const auto* item = notesList_ ? notesList_->currentItem() : nullptr;
      if (!item) return;
      quint64 addr = item->data(Qt::UserRole).toULongLong();
      if (!addr) {
        const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
        const auto m = hx.match(item->text());
        if (!m.hasMatch()) return;
        bool ok = false;
        addr = m.captured(1).toULongLong(&ok, 16);
        if (!ok || addr == 0) return;
      }
      emit notesPanelDeleteRequested(addr);
    });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit notesPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit notesPanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(addBtn);
    row->addWidget(delBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("Bookmarks（会话）"), this));
  bookmarksFilterEdit_ = new QLineEdit(this);
  bookmarksFilterEdit_->setPlaceholderText(QStringLiteral("过滤书签"));
  bookmarksFilterEdit_->setClearButtonEnabled(true);
  bookmarksFilterEdit_->setToolTip(QStringLiteral("R-407：子串过滤"));
  connect(bookmarksFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyBookmarksFilter(); });
  left->addWidget(bookmarksFilterEdit_);
  bookmarksList_ = new QListWidget(this);
  bookmarksList_->addItem(QStringLiteral("（无书签 · 切换当前行）"));
  bookmarksList_->setToolTip(QStringLiteral("R-401～R-408：sessionBookmarks；双击跟跳"));
  connect(bookmarksList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit bookmarksGotoRequested(addr);
  });
  left->addWidget(bookmarksList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新书签"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit bookmarksPanelRefreshRequested(); });
    auto* togBtn = new QPushButton(QStringLiteral("切换当前"), this);
    togBtn->setToolTip(QStringLiteral("R-405：切换当前反汇行书签"));
    connect(togBtn, &QPushButton::clicked, this, [this]() { emit bookmarksPanelToggleRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit bookmarksPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit bookmarksPanelExportRequested(); });
    auto* jsonExpBtn = new QPushButton(QStringLiteral("JSON导出"), this);
    jsonExpBtn->setToolTip(QStringLiteral("R-581：会话书签/标签/笔记/监视 → JSON"));
    connect(jsonExpBtn, &QPushButton::clicked, this,
            [this]() { emit annotationsJsonExportRequested(); });
    auto* jsonImpBtn = new QPushButton(QStringLiteral("JSON导入"), this);
    jsonImpBtn->setToolTip(QStringLiteral("R-582：从 JSON 合并进会话库"));
    connect(jsonImpBtn, &QPushButton::clicked, this,
            [this]() { emit annotationsJsonImportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(togBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addWidget(jsonExpBtn);
    row->addWidget(jsonImpBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("Labels（会话）"), this));
  labelsFilterEdit_ = new QLineEdit(this);
  labelsFilterEdit_->setPlaceholderText(QStringLiteral("过滤标签"));
  labelsFilterEdit_->setClearButtonEnabled(true);
  labelsFilterEdit_->setToolTip(QStringLiteral("R-407：子串过滤"));
  connect(labelsFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyLabelsFilter(); });
  left->addWidget(labelsFilterEdit_);
  labelsList_ = new QListWidget(this);
  labelsList_->addItem(QStringLiteral("（无标签 · 标当前行）"));
  labelsList_->setToolTip(QStringLiteral("R-401～R-408：sessionLabels；双击跟跳"));
  connect(labelsList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit labelsGotoRequested(addr);
  });
  left->addWidget(labelsList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新标签"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit labelsPanelRefreshRequested(); });
    auto* setBtn = new QPushButton(QStringLiteral("标/改"), this);
    setBtn->setToolTip(QStringLiteral("R-406：当前反汇行设标签"));
    connect(setBtn, &QPushButton::clicked, this, [this]() { emit labelsPanelSetRequested(); });
    auto* delBtn = new QPushButton(QStringLiteral("删"), this);
    connect(delBtn, &QPushButton::clicked, this, [this]() {
      const auto* item = labelsList_ ? labelsList_->currentItem() : nullptr;
      if (!item) return;
      quint64 addr = item->data(Qt::UserRole).toULongLong();
      if (!addr) {
        const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
        const auto m = hx.match(item->text());
        if (!m.hasMatch()) return;
        bool ok = false;
        addr = m.captured(1).toULongLong(&ok, 16);
        if (!ok || addr == 0) return;
      }
      emit labelsPanelDeleteRequested(addr);
    });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit labelsPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit labelsPanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(setBtn);
    row->addWidget(delBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("最近跟跳（会话）"), this));
  recentFilterEdit_ = new QLineEdit(this);
  recentFilterEdit_->setPlaceholderText(QStringLiteral("过滤最近跟跳"));
  recentFilterEdit_->setClearButtonEnabled(true);
  recentFilterEdit_->setToolTip(QStringLiteral("R-435：子串过滤"));
  connect(recentFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyRecentFilter(); });
  left->addWidget(recentFilterEdit_);
  recentList_ = new QListWidget(this);
  recentList_->addItem(QStringLiteral("（无最近跟跳）"));
  recentList_->setToolTip(QStringLiteral("R-431～R-438：recentGotoRows；双击跟跳"));
  connect(recentList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit recentGotoRequested(addr);
  });
  left->addWidget(recentList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新最近"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit recentPanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit recentPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit recentPanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }
}

QString DebugModePage::listWidgetPlainText(QListWidget* w) const {
  if (!w) return {};
  QStringList lines;
  lines.reserve(w->count());
  for (int i = 0; i < w->count(); ++i) {
    if (const auto* it = w->item(i)) lines << it->text();
  }
  return lines.join(QLatin1Char('\n'));
}

void DebugModePage::setTebViewRows(const QStringList& rows) {
  if (!tebList_) return;
  tebList_->clear();
  if (rows.isEmpty()) {
    tebList_->addItem(QStringLiteral("（无 TEB）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  for (const QString& row : rows) {
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) it->setData(Qt::UserRole, addr);
    }
    tebList_->addItem(it);
  }
}

void DebugModePage::setupHndPanels(QVBoxLayout* left) {
  if (!left) return;

  left->addWidget(new QLabel(QStringLiteral("句柄类型汇总"), this));
  handleTypeFilterEdit_ = new QLineEdit(this);
  handleTypeFilterEdit_->setPlaceholderText(QStringLiteral("过滤句柄类型（子串）"));
  handleTypeFilterEdit_->setClearButtonEnabled(true);
  handleTypeFilterEdit_->setToolTip(QStringLiteral("R-247：按类型名/索引过滤"));
  connect(handleTypeFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyHandleTypeFilter(); });
  left->addWidget(handleTypeFilterEdit_);
  handleTypeList_ = new QListWidget(this);
  handleTypeList_->addItem(QStringLiteral("（进入调试后刷新）"));
  handleTypeList_->setToolTip(
      QStringLiteral("R-241～R-250：按 PID 汇总；count≥100 标高占用；双击类型说明 R-801"));
  connect(handleTypeList_, &QListWidget::itemDoubleClicked, this,
          [this](QListWidgetItem* item) {
            if (!item) return;
            const QString row = item->text();
            if (row.startsWith(QStringLiteral("（")) || row.startsWith(QStringLiteral("pid=")))
              return;
            // typeIndex=N  Name  count=…
            QString label;
            const QRegularExpression re(
                QStringLiteral("typeIndex=\\d+\\s+(\\S+)"));
            const auto m = re.match(row);
            if (m.hasMatch())
              label = m.captured(1);
            else
              label = row.section(QLatin1Char(' '), 1, 1);
            if (label.isEmpty()) label = row;
            emit handleTypeExplainRequested(label);
          });
  left->addWidget(handleTypeList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新句柄"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit handleTypesRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    copyBtn->setToolTip(QStringLiteral("R-246：复制句柄汇总"));
    connect(copyBtn, &QPushButton::clicked, this,
            [this]() { emit handleTypesPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    expBtn->setToolTip(QStringLiteral("R-245：导出句柄汇总"));
    connect(expBtn, &QPushButton::clicked, this,
            [this]() { emit handleTypesPanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("特权（常驻）"), this));
  privilegeList_ = new QListWidget(this);
  privilegeList_->addItem(QStringLiteral("（进入调试后刷新）"));
  privilegeList_->setToolTip(QStringLiteral("off 行灰色；ON 正常"));
  left->addWidget(privilegeList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新特权"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit privilegePanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    connect(copyBtn, &QPushButton::clicked, this,
            [this]() { emit privilegePanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    connect(expBtn, &QPushButton::clicked, this,
            [this]() { emit privilegePanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }

  left->addWidget(new QLabel(QStringLiteral("TCP/UDP（本 PID）"), this));
  tcpFilterEdit_ = new QLineEdit(this);
  tcpFilterEdit_->setPlaceholderText(QStringLiteral("过滤 TCP/UDP（地址/状态/pid）"));
  tcpFilterEdit_->setClearButtonEnabled(true);
  tcpFilterEdit_->setToolTip(QStringLiteral("R-255：子串过滤"));
  connect(tcpFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyTcpFilter(); });
  left->addWidget(tcpFilterEdit_);
  tcpList_ = new QListWidget(this);
  tcpList_->addItem(QStringLiteral("（进入调试后刷新）"));
  tcpList_->setToolTip(
      QStringLiteral("R-251～·R-941：本进程 TCP [v4]/[v6] + UDP [udp-v4]/[udp-v6]"));
  left->addWidget(tcpList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新TCP"), this);
    connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit tcpPanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    copyBtn->setToolTip(QStringLiteral("R-256：复制 TCP 面板"));
    connect(copyBtn, &QPushButton::clicked, this, [this]() { emit tcpPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    expBtn->setToolTip(QStringLiteral("R-257：导出 TCP 面板"));
    connect(expBtn, &QPushButton::clicked, this, [this]() { emit tcpPanelExportRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addStretch(1);
    left->addLayout(row);
  }
}

void DebugModePage::applyHandleTypeFilter() {
  if (!handleTypeList_) return;
  handleTypeList_->clear();
  const QString needle =
      handleTypeFilterEdit_ ? handleTypeFilterEdit_->text().trimmed().toLower() : QString();
  if (allHandleTypeRows_.isEmpty()) {
    handleTypeList_->addItem(QStringLiteral("（无句柄汇总 · 进入调试后刷新）"));
    return;
  }
  const QRegularExpression countRe(QStringLiteral("count=(\\d+)"));
  int shown = 0;
  for (const QString& row : allHandleTypeRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    const auto m = countRe.match(row);
    if (m.hasMatch()) {
      const int c = m.captured(1).toInt();
      if (c >= 100) {
        it->setForeground(QBrush(QColor(0xC0, 0x28, 0x28)));
        it->setToolTip(QStringLiteral("R-248：高占用 count≥100"));
        it->setText(row + QStringLiteral("  ⚠高占用"));
      }
    }
    handleTypeList_->addItem(it);
    ++shown;
  }
  if (shown == 0) {
    handleTypeList_->addItem(QStringLiteral("（过滤无命中）"));
  }
}

void DebugModePage::setHandleTypeRows(const QStringList& rows) {
  allHandleTypeRows_ = rows;
  applyHandleTypeFilter();
}

QString DebugModePage::handleTypePanelText() const { return listWidgetPlainText(handleTypeList_); }

QString DebugModePage::privilegePanelText() const { return listWidgetPlainText(privilegeList_); }

void DebugModePage::applyTcpFilter() {
  if (!tcpList_) return;
  tcpList_->clear();
  const QString needle =
      tcpFilterEdit_ ? tcpFilterEdit_->text().trimmed().toLower() : QString();
  if (allTcpRows_.isEmpty()) {
    tcpList_->addItem(QStringLiteral("（无 TCP/UDP · 进入调试后刷新）"));
    return;
  }
  int shown = 0;
  for (const QString& row : allTcpRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    if (row.contains(QStringLiteral("ESTAB")))
      it->setForeground(QBrush(QColor(0x1B, 0x5E, 0x20)));
    else if (row.contains(QStringLiteral("LISTEN")))
      it->setForeground(QBrush(QColor(0x15, 0x65, 0xC0)));
    tcpList_->addItem(it);
    ++shown;
  }
  if (shown == 0) tcpList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setTcpPanelRows(const QStringList& rows) {
  allTcpRows_ = rows;
  applyTcpFilter();
}

QString DebugModePage::tcpPanelText() const { return listWidgetPlainText(tcpList_); }

void DebugModePage::applySehFilter() {
  if (!sehList_) return;
  sehList_->clear();
  const QString needle =
      sehFilterEdit_ ? sehFilterEdit_->text().trimmed().toLower() : QString();
  if (allSehRows_.isEmpty()) {
    sehList_->addItem(QStringLiteral("（无 SEH · 进入调试后刷新）"));
    return;
  }
  int shown = 0;
  for (int i = 0; i < allSehRows_.size(); ++i) {
    const QString& row = allSehRows_.at(i);
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    if (i < allSehAddrs_.size() && allSehAddrs_.at(i) != 0)
      it->setData(Qt::UserRole, allSehAddrs_.at(i));
    sehList_->addItem(it);
    ++shown;
  }
  if (shown == 0) sehList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setSehPanelRows(const QStringList& rows, const QVector<quint64>& addrs) {
  allSehRows_ = rows;
  allSehAddrs_ = addrs;
  if (allSehAddrs_.size() < allSehRows_.size())
    allSehAddrs_.resize(allSehRows_.size());
  applySehFilter();
}

QString DebugModePage::sehPanelText() const { return listWidgetPlainText(sehList_); }

void DebugModePage::applyPatchFilter() {
  if (!patchList_) return;
  patchList_->clear();
  const QString needle =
      patchFilterEdit_ ? patchFilterEdit_->text().trimmed().toLower() : QString();
  if (allPatchRows_.isEmpty()) {
    patchList_->addItem(QStringLiteral("（无补丁 · 写内存/汇编后刷新）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  int shown = 0;
  for (const QString& row : allPatchRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) it->setData(Qt::UserRole, addr);
    }
    patchList_->addItem(it);
    ++shown;
  }
  if (shown == 0) patchList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setPatchPanelRows(const QStringList& rows) {
  allPatchRows_ = rows;
  applyPatchFilter();
}

QString DebugModePage::patchPanelText() const { return listWidgetPlainText(patchList_); }

void DebugModePage::applyNotesFilter() {
  if (!notesList_) return;
  notesList_->clear();
  const QString needle =
      notesFilterEdit_ ? notesFilterEdit_->text().trimmed().toLower() : QString();
  if (allNotesRows_.isEmpty()) {
    notesList_->addItem(QStringLiteral("（无笔记 · 加/改当前行）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  int shown = 0;
  for (const QString& row : allNotesRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) it->setData(Qt::UserRole, addr);
    }
    notesList_->addItem(it);
    ++shown;
  }
  if (shown == 0) notesList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setNotesPanelRows(const QStringList& rows) {
  allNotesRows_ = rows;
  applyNotesFilter();
}

QString DebugModePage::notesPanelText() const { return listWidgetPlainText(notesList_); }

void DebugModePage::applyBookmarksFilter() {
  if (!bookmarksList_) return;
  bookmarksList_->clear();
  const QString needle =
      bookmarksFilterEdit_ ? bookmarksFilterEdit_->text().trimmed().toLower() : QString();
  if (allBookmarksRows_.isEmpty()) {
    bookmarksList_->addItem(QStringLiteral("（无书签 · 切换当前行）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  int shown = 0;
  for (const QString& row : allBookmarksRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) it->setData(Qt::UserRole, addr);
    }
    bookmarksList_->addItem(it);
    ++shown;
  }
  if (shown == 0) bookmarksList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setBookmarksPanelRows(const QStringList& rows) {
  allBookmarksRows_ = rows;
  applyBookmarksFilter();
}

QString DebugModePage::bookmarksPanelText() const { return listWidgetPlainText(bookmarksList_); }

void DebugModePage::applyLabelsFilter() {
  if (!labelsList_) return;
  labelsList_->clear();
  const QString needle =
      labelsFilterEdit_ ? labelsFilterEdit_->text().trimmed().toLower() : QString();
  if (allLabelsRows_.isEmpty()) {
    labelsList_->addItem(QStringLiteral("（无标签 · 标当前行）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  int shown = 0;
  for (const QString& row : allLabelsRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) it->setData(Qt::UserRole, addr);
    }
    labelsList_->addItem(it);
    ++shown;
  }
  if (shown == 0) labelsList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setLabelsPanelRows(const QStringList& rows) {
  allLabelsRows_ = rows;
  applyLabelsFilter();
}

QString DebugModePage::labelsPanelText() const { return listWidgetPlainText(labelsList_); }

void DebugModePage::applyStringsFilter() {
  if (!stringsList_) return;
  stringsList_->clear();
  const QString needle =
      stringsFilterEdit_ ? stringsFilterEdit_->text().trimmed().toLower() : QString();
  if (allStringsRows_.isEmpty()) {
    stringsList_->addItem(QStringLiteral("（无字符串 · 进入调试后刷新）"));
    return;
  }
  int shown = 0;
  for (int i = 0; i < allStringsRows_.size(); ++i) {
    const QString& row = allStringsRows_.at(i);
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    if (i < allStringsAddrs_.size() && allStringsAddrs_.at(i) != 0)
      it->setData(Qt::UserRole, allStringsAddrs_.at(i));
    stringsList_->addItem(it);
    ++shown;
  }
  if (shown == 0) stringsList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setStringsPanelRows(const QStringList& rows, const QVector<quint64>& addrs) {
  allStringsRows_ = rows;
  allStringsAddrs_ = addrs;
  if (allStringsAddrs_.size() < allStringsRows_.size())
    allStringsAddrs_.resize(allStringsRows_.size());
  applyStringsFilter();
}

QString DebugModePage::stringsPanelText() const { return listWidgetPlainText(stringsList_); }

void DebugModePage::applyUtf16Filter() {
  if (!utf16List_) return;
  utf16List_->clear();
  const QString needle =
      utf16FilterEdit_ ? utf16FilterEdit_->text().trimmed().toLower() : QString();
  if (allUtf16Rows_.isEmpty()) {
    utf16List_->addItem(QStringLiteral("（无 UTF-16 · 进入调试后刷新）"));
    return;
  }
  int shown = 0;
  for (int i = 0; i < allUtf16Rows_.size(); ++i) {
    const QString& row = allUtf16Rows_.at(i);
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    if (i < allUtf16Addrs_.size() && allUtf16Addrs_.at(i) != 0)
      it->setData(Qt::UserRole, allUtf16Addrs_.at(i));
    utf16List_->addItem(it);
    ++shown;
  }
  if (shown == 0) utf16List_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setUtf16PanelRows(const QStringList& rows, const QVector<quint64>& addrs) {
  allUtf16Rows_ = rows;
  allUtf16Addrs_ = addrs;
  if (allUtf16Addrs_.size() < allUtf16Rows_.size())
    allUtf16Addrs_.resize(allUtf16Rows_.size());
  applyUtf16Filter();
}

QString DebugModePage::utf16PanelText() const { return listWidgetPlainText(utf16List_); }

void DebugModePage::applyRecentFilter() {
  if (!recentList_) return;
  recentList_->clear();
  const QString needle =
      recentFilterEdit_ ? recentFilterEdit_->text().trimmed().toLower() : QString();
  if (allRecentRows_.isEmpty()) {
    recentList_->addItem(QStringLiteral("（无最近跟跳）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  int shown = 0;
  for (const QString& row : allRecentRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) it->setData(Qt::UserRole, addr);
    }
    recentList_->addItem(it);
    ++shown;
  }
  if (shown == 0) recentList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setRecentPanelRows(const QStringList& rows) {
  allRecentRows_ = rows;
  applyRecentFilter();
}

QString DebugModePage::recentPanelText() const { return listWidgetPlainText(recentList_); }

void DebugModePage::applyXrefIncomingFilter() {
  if (!xrefIncoming_) return;
  xrefIncoming_->clear();
  const QString needle =
      xrefIncomingFilterEdit_ ? xrefIncomingFilterEdit_->text().trimmed().toLower() : QString();
  if (allXrefIncomingRows_.isEmpty()) {
    xrefIncoming_->addItem(QStringLiteral("（无入边 · 找引用）"));
    return;
  }
  int shown = 0;
  for (const QString& line : allXrefIncomingRows_) {
    if (!needle.isEmpty() && !line.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(line);
    const QStringList parts = line.split(QLatin1Char('\t'));
    if (!parts.isEmpty()) {
      QString a = parts.first().trimmed();
      if (a.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) a = a.mid(2);
      bool ok = false;
      const quint64 addr = a.toULongLong(&ok, 16);
      if (ok) it->setData(Qt::UserRole, QVariant::fromValue(addr));
    }
    xrefIncoming_->addItem(it);
    ++shown;
  }
  if (shown == 0) xrefIncoming_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::applyXrefOutgoingFilter() {
  if (!xrefOutgoing_) return;
  xrefOutgoing_->clear();
  const QString needle =
      xrefOutgoingFilterEdit_ ? xrefOutgoingFilterEdit_->text().trimmed().toLower() : QString();
  if (allXrefOutgoingRows_.isEmpty()) {
    xrefOutgoing_->addItem(QStringLiteral("（无出边）"));
    return;
  }
  int shown = 0;
  for (const QString& line : allXrefOutgoingRows_) {
    if (!needle.isEmpty() && !line.toLower().contains(needle)) continue;
    auto* it = new QListWidgetItem(line);
    const QStringList parts = line.split(QLatin1Char('\t'));
    if (!parts.isEmpty()) {
      QString a = parts.first().trimmed();
      if (a.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) a = a.mid(2);
      bool ok = false;
      quint64 addr = a.toULongLong(&ok, 16);
      if (ok) it->setData(Qt::UserRole, QVariant::fromValue(addr));
    }
    for (const QString& p : parts) {
      if (p.startsWith(QStringLiteral("→0x")) || p.startsWith(QStringLiteral("->0x"))) {
        QString d = p;
        d.remove(QStringLiteral("→"));
        d.remove(QStringLiteral("->"));
        if (d.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) d = d.mid(2);
        bool ok = false;
        const quint64 dest = d.toULongLong(&ok, 16);
        if (ok) it->setData(Qt::UserRole, QVariant::fromValue(dest));
      }
    }
    xrefOutgoing_->addItem(it);
    ++shown;
  }
  if (shown == 0) xrefOutgoing_->addItem(QStringLiteral("（过滤无命中）"));
}

QString DebugModePage::xrefIncomingPanelText() const { return listWidgetPlainText(xrefIncoming_); }

QString DebugModePage::xrefOutgoingPanelText() const { return listWidgetPlainText(xrefOutgoing_); }

bool DebugModePage::traceColModule() const {
  return traceColModuleBox_ && traceColModuleBox_->isChecked();
}

bool DebugModePage::traceColRaw() const {
  return traceColRawBox_ && traceColRawBox_->isChecked();
}

void DebugModePage::setSourcePanelText(const QString& text) {
  if (!sourcePanel_) return;
  sourcePanel_->setPlainText(text.isEmpty() ? QStringLiteral("（空）") : text);
}

void DebugModePage::setStackSlotRows(const QStringList& rows) {
  if (!stackSlotList_) return;
  stackSlotList_->clear();
  if (rows.isEmpty()) {
    stackSlotList_->addItem(QStringLiteral("（无栈槽）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("=\\s*0x([0-9A-Fa-f]+)"));
  for (const QString& row : rows) {
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 addr = m.captured(1).toULongLong(&ok, 16);
      if (ok && addr != 0) it->setData(Qt::UserRole, addr);
    }
    stackSlotList_->addItem(it);
  }
}

QString DebugModePage::pdbSearchPathText() const {
  return pdbPathEdit_ ? pdbPathEdit_->text().trimmed() : QString();
}

QString DebugModePage::sourcePanelText() const {
  return sourcePanel_ ? sourcePanel_->toPlainText() : QString();
}

QString DebugModePage::tebPanelText() const { return listWidgetPlainText(tebList_); }

QString DebugModePage::stackSlotPanelText() const { return listWidgetPlainText(stackSlotList_); }

QString DebugModePage::callStackPanelText() const { return listWidgetPlainText(callStackList_); }

void DebugModePage::setCallStackPanelRows(const QStringList& rows) {
  if (!callStackList_) return;
  callStackList_->clear();
  if (rows.isEmpty()) {
    callStackList_->addItem(QStringLiteral("（无帧）"));
    return;
  }
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  for (const QString& row : rows) {
    auto* it = new QListWidgetItem(row);
    const auto m = hx.match(row);
    if (m.hasMatch()) {
      bool ok = false;
      const quint64 pc = m.captured(1).toULongLong(&ok, 16);
      if (ok && pc != 0) it->setData(Qt::UserRole, pc);
    }
    callStackList_->addItem(it);
  }
}

void DebugModePage::setupMemPanel(QVBoxLayout* left) {
  if (!left) return;
  left->addWidget(new QLabel(QStringLiteral("内存图（常驻）"), this));
  memoryMapFilterEdit_ = new QLineEdit(this);
  memoryMapFilterEdit_->setPlaceholderText(QStringLiteral("过滤内存图（IMG/RWX/基址…）"));
  memoryMapFilterEdit_->setClearButtonEnabled(true);
  memoryMapFilterEdit_->setToolTip(QStringLiteral("W4-139：按子串过滤区划"));
  connect(memoryMapFilterEdit_, &QLineEdit::textChanged, this,
          [this](const QString&) { applyMemoryMapFilter(); });
  left->addWidget(memoryMapFilterEdit_);
  {
    auto* protRow = new QHBoxLayout();
    mapProtExecBox_ = new QCheckBox(QStringLiteral("可执行"), this);
    mapProtWriteBox_ = new QCheckBox(QStringLiteral("可写"), this);
    mapProtReadBox_ = new QCheckBox(QStringLiteral("只读"), this);
    mapProtExecBox_->setToolTip(QStringLiteral("R-541：含 X（--X/R-X/RWX）"));
    mapProtWriteBox_->setToolTip(QStringLiteral("R-542：含 W（RW-/RWX）"));
    mapProtReadBox_->setToolTip(QStringLiteral("R-543：仅 R--（不含 W/X）"));
    mapProtExecBox_->setChecked(false);
    mapProtWriteBox_->setChecked(false);
    mapProtReadBox_->setChecked(false);
    connect(mapProtExecBox_, &QCheckBox::toggled, this, [this](bool) { applyMemoryMapFilter(); });
    connect(mapProtWriteBox_, &QCheckBox::toggled, this, [this](bool) { applyMemoryMapFilter(); });
    connect(mapProtReadBox_, &QCheckBox::toggled, this, [this](bool) { applyMemoryMapFilter(); });
    protRow->addWidget(mapProtExecBox_);
    protRow->addWidget(mapProtWriteBox_);
    protRow->addWidget(mapProtReadBox_);
    protRow->addStretch(1);
    left->addLayout(protRow);
  }
  memoryMapList_ = new QListWidget(this);
  memoryMapList_->addItem(QStringLiteral("（进入调试后刷新）"));
  memoryMapList_->setToolTip(QStringLiteral("双击区划 → Dump 工作台跟该基址（R-301/R-302）"));
  connect(memoryMapList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = item->data(Qt::UserRole).toULongLong();
    if (!addr) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(item->text());
      if (!m.hasMatch()) return;
      bool ok = false;
      addr = m.captured(1).toULongLong(&ok, 16);
      if (!ok || addr == 0) return;
    }
    emit memoryMapDumpAtRequested(addr);
  });
  left->addWidget(memoryMapList_, 1);
  {
    auto* row = new QHBoxLayout();
    auto* refreshBtn = new QPushButton(QStringLiteral("刷新"), this);
    connect(refreshBtn, &QPushButton::clicked, this,
            [this]() { emit memoryMapPanelRefreshRequested(); });
    auto* copyBtn = new QPushButton(QStringLiteral("复制"), this);
    copyBtn->setToolTip(QStringLiteral("R-309：复制内存图面板"));
    connect(copyBtn, &QPushButton::clicked, this,
            [this]() { emit memoryMapPanelCopyRequested(); });
    auto* expBtn = new QPushButton(QStringLiteral("导出"), this);
    expBtn->setToolTip(QStringLiteral("R-308：导出内存图面板"));
    connect(expBtn, &QPushButton::clicked, this,
            [this]() { emit memoryMapPanelExportRequested(); });
    auto* dumpBtn = new QPushButton(QStringLiteral("Dump选中"), this);
    dumpBtn->setToolTip(QStringLiteral("R-301：打开 Map/Dump 工作台到选中基址"));
    connect(dumpBtn, &QPushButton::clicked, this, [this]() {
      const auto* item = memoryMapList_ ? memoryMapList_->currentItem() : nullptr;
      if (!item) {
        emit memoryDumpRequested();
        return;
      }
      quint64 addr = item->data(Qt::UserRole).toULongLong();
      if (!addr) {
        const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
        const auto m = hx.match(item->text());
        if (m.hasMatch()) {
          bool ok = false;
          addr = m.captured(1).toULongLong(&ok, 16);
          if (!ok) addr = 0;
        }
      }
      if (addr)
        emit memoryMapDumpAtRequested(addr);
      else
        emit memoryDumpRequested();
    });
    auto* protBtn = new QPushButton(QStringLiteral("改保护"), this);
    protBtn->setToolTip(QStringLiteral("R-661：VirtualProtectEx 常用档（闸停可写）"));
    {
      auto* menu = new QMenu(protBtn);
      struct ProtItem {
        const char* label;
        quint32 value;
      };
      // PAGE_READONLY=0x02, READWRITE=0x04, EXECUTE_READ=0x20, EXECUTE_READWRITE=0x40
      const ProtItem items[] = {
          {"R-- (READONLY)", 0x02},
          {"RW- (READWRITE)", 0x04},
          {"R-X (EXECUTE_READ)", 0x20},
          {"RWX (EXECUTE_READWRITE)", 0x40},
      };
      auto emitProt = [this](quint32 prot) {
        const auto* item = memoryMapList_ ? memoryMapList_->currentItem() : nullptr;
        if (!item) {
          emit memoryProtectSelectionEmpty();
          return;
        }
        quint64 base = item->data(Qt::UserRole).toULongLong();
        quint64 size = item->data(Qt::UserRole + 1).toULongLong();
        if (!base || !size) {
          const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
          auto it = hx.globalMatch(item->text());
          QStringList hexs;
          while (it.hasNext()) hexs << it.next().captured(1);
          if (hexs.size() >= 2) {
            bool ok1 = false;
            bool ok2 = false;
            if (!base) base = hexs.at(0).toULongLong(&ok1, 16);
            if (!size) size = hexs.at(1).toULongLong(&ok2, 16);
          }
        }
        if (!base || !size) {
          emit memoryProtectSelectionEmpty();
          return;
        }
        emit memoryProtectChangeRequested(base, size, prot);
      };
      for (const auto& it : items) {
        QAction* act = menu->addAction(QString::fromUtf8(it.label));
        const quint32 prot = it.value;
        connect(act, &QAction::triggered, this, [emitProt, prot]() { emitProt(prot); });
      }
      protBtn->setMenu(menu);
    }
    auto* mapBtn = new QPushButton(QStringLiteral("工作台"), this);
    mapBtn->setToolTip(QStringLiteral("打开分栏 Map/Dump 工作台"));
    connect(mapBtn, &QPushButton::clicked, this, [this]() { emit memoryMapRequested(); });
    row->addWidget(refreshBtn);
    row->addWidget(copyBtn);
    row->addWidget(expBtn);
    row->addWidget(dumpBtn);
    row->addWidget(protBtn);
    row->addWidget(mapBtn);
    row->addStretch(1);
    left->addLayout(row);
  }
}

void DebugModePage::applyMemoryMapFilter() {
  if (!memoryMapList_) return;
  memoryMapList_->clear();
  const QString needle =
      memoryMapFilterEdit_ ? memoryMapFilterEdit_->text().trimmed().toLower() : QString();
  if (allMemoryMapRows_.isEmpty()) {
    memoryMapList_->addItem(QStringLiteral("（空图 · 进入调试后刷新）"));
    return;
  }
  const bool wantExec = mapProtExecBox_ && mapProtExecBox_->isChecked();
  const bool wantWrite = mapProtWriteBox_ && mapProtWriteBox_->isChecked();
  const bool wantReadOnly = mapProtReadBox_ && mapProtReadBox_->isChecked();
  const bool anyProt = wantExec || wantWrite || wantReadOnly;
  const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
  int shown = 0;
  for (const QString& row : allMemoryMapRows_) {
    if (!needle.isEmpty() && !row.toLower().contains(needle)) continue;
    if (anyProt) {
      const bool isExec = row.contains(QStringLiteral("RWX")) ||
                          row.contains(QStringLiteral("--X")) ||
                          row.contains(QStringLiteral("R-X"));
      const bool isWrite = row.contains(QStringLiteral("RW-")) ||
                           row.contains(QStringLiteral("RWX")) ||
                           row.contains(QStringLiteral("RWC"));
      const bool isReadOnly = row.contains(QStringLiteral("R--"));
      bool okProt = false;
      if (wantExec && isExec) okProt = true;
      if (wantWrite && isWrite) okProt = true;
      if (wantReadOnly && isReadOnly) okProt = true;
      if (!okProt) continue;
    }
    auto* it = new QListWidgetItem(row);
    auto git = hx.globalMatch(row);
    QStringList hexs;
    while (git.hasNext()) hexs << git.next().captured(1);
    if (hexs.size() >= 1) {
      bool ok = false;
      const quint64 addr = hexs.at(0).toULongLong(&ok, 16);
      if (ok && addr != 0) it->setData(Qt::UserRole, addr);
    }
    if (hexs.size() >= 2) {
      bool ok = false;
      const quint64 sz = hexs.at(1).toULongLong(&ok, 16);
      if (ok && sz != 0) it->setData(Qt::UserRole + 1, sz);
    }
    if (row.contains(QStringLiteral("RWX")) || row.contains(QStringLiteral("--X")) ||
        row.contains(QStringLiteral("R-X"))) {
      it->setForeground(QBrush(QColor(0x15, 0x65, 0xC0)));
    }
    memoryMapList_->addItem(it);
    ++shown;
  }
  if (shown == 0) memoryMapList_->addItem(QStringLiteral("（过滤无命中）"));
}

void DebugModePage::setMemoryMapPanelRows(const QStringList& rows) {
  allMemoryMapRows_ = rows;
  applyMemoryMapFilter();
}

QString DebugModePage::memoryMapPanelText() const { return listWidgetPlainText(memoryMapList_); }

void DebugModePage::setPrivilegePanelRows(const QStringList& rows) {
  if (!privilegeList_) return;
  privilegeList_->clear();
  if (rows.isEmpty()) {
    privilegeList_->addItem(QStringLiteral("（空）"));
    return;
  }
  for (const QString& row : rows) {
    auto* it = new QListWidgetItem(row);
    if (row.contains(QStringLiteral("  off"), Qt::CaseSensitive) ||
        row.endsWith(QStringLiteral(" off"))) {
      it->setForeground(QBrush(QColor(0x88, 0x88, 0x88)));
      it->setToolTip(QStringLiteral("未启用（off）"));
    } else if (row.contains(QStringLiteral("  ON"))) {
      it->setForeground(QBrush(QColor(0x1B, 0x5E, 0x20)));
    }
    privilegeList_->addItem(it);
  }
}

void DebugModePage::applyModuleFilter() {
  if (!modules_) return;
  modules_->clear();
  if (allModuleRows_.isEmpty()) {
    modules_->addItem(QStringLiteral("（无模块 / 枚举失败）"));
    return;
  }
  const QString needle = moduleFilterEdit_ ? moduleFilterEdit_->text().trimmed() : QString();
  int shown = 0;
  for (const QString& row : allModuleRows_) {
    if (!needle.isEmpty() && !row.contains(needle, Qt::CaseInsensitive)) continue;
    modules_->addItem(row);
    ++shown;
  }
  if (shown == 0) {
    modules_->addItem(QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allModuleRows_.size()));
  }
}

void DebugModePage::setThreadRows(const QStringList& rows) {
  allThreadRows_ = rows;
  applyThreadFilter();
}

void DebugModePage::applyThreadFilter() {
  if (!threads_) return;
  threads_->clear();
  if (allThreadRows_.isEmpty()) {
    threads_->addItem(QStringLiteral("（无线程 / 枚举失败）"));
    return;
  }
  const QString needle = threadFilterEdit_ ? threadFilterEdit_->text().trimmed() : QString();
  int shown = 0;
  for (const QString& row : allThreadRows_) {
    if (!needle.isEmpty() && !row.contains(needle, Qt::CaseInsensitive)) continue;
    auto* item = new QListWidgetItem(row, threads_);
    const int idx = row.indexOf(QStringLiteral("TID="));
    if (idx >= 0) {
      bool ok = false;
      const quint32 tid = row.mid(idx + 4).section(QLatin1Char(' '), 0, 0).toUInt(&ok);
      if (ok && tid != 0) item->setData(Qt::UserRole, tid);
    }
    ++shown;
  }
  if (shown == 0) {
    threads_->addItem(QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allThreadRows_.size()));
  }
}

void DebugModePage::setBreakpointRows(const QStringList& rows) {
  allBreakpointRows_ = rows;
  applyBreakpointFilter();
}

void DebugModePage::applyBreakpointFilter() {
  if (!breakpoints_) return;
  bpRowsUpdating_ = true;
  breakpoints_->clear();
  if (allBreakpointRows_.isEmpty()) {
    breakpoints_->addItem(bpUiEnabled_
                              ? QStringLiteral("（无用户断点 · 双击就地编辑条件 / 「设条件…」）")
                              : QStringLiteral("（进入调试后：双击就地编辑条件 / 「设条件…」）"));
    bpRowsUpdating_ = false;
    refreshLogBpHitSummary();
    refreshLogBpHitBar();
    return;
  }
  const QString needle = bpFilterEdit_ ? bpFilterEdit_->text().trimmed() : QString();
  const bool condOnly = bpCondOnlyBox_ && bpCondOnlyBox_->isChecked();
  const bool uncondOnly = bpUncondOnlyBox_ && bpUncondOnlyBox_->isChecked();
  const bool hitsOnly = bpHitsOnlyBox_ && bpHitsOnlyBox_->isChecked();
  const bool disabledOnly = bpDisabledOnlyBox_ && bpDisabledOnlyBox_->isChecked();
  const bool enabledOnly = bpEnabledOnlyBox_ && bpEnabledOnlyBox_->isChecked();
  const bool condErrOnly = bpCondErrOnlyBox_ && bpCondErrOnlyBox_->isChecked();
  const bool softOnly = bpSoftOnlyBox_ && bpSoftOnlyBox_->isChecked();
  const bool hwOnly = bpHwOnlyBox_ && bpHwOnlyBox_->isChecked();
    const bool memOnly = bpMemOnlyBox_ && bpMemOnlyBox_->isChecked();
    const bool logOnly = bpLogOnlyBox_ && bpLogOnlyBox_->isChecked();
  int shown = 0;
  for (const QString& row : allBreakpointRows_) {
    if (condOnly && !row.contains(QStringLiteral("  ·  "))) continue;
    if (uncondOnly && row.contains(QStringLiteral("  ·  "))) continue;
    if (hitsOnly && !row.contains(QStringLiteral(" hits="))) continue;
    if (disabledOnly && !row.contains(QStringLiteral("[禁用]"))) continue;
    if (enabledOnly && row.contains(QStringLiteral("[禁用]"))) continue;
    if (condErrOnly && !row.contains(QStringLiteral("[条件错]"))) continue;
    if (softOnly && !row.startsWith(QStringLiteral("Soft"))) continue;
    if (hwOnly && !row.startsWith(QStringLiteral("HW"))) continue;
    if (memOnly && !row.startsWith(QStringLiteral("Mem"))) continue;
    if (logOnly && !row.contains(QStringLiteral("[日志]"))) continue;
    if (!needle.isEmpty() && !row.contains(needle, Qt::CaseInsensitive)) continue;
    auto* item = new QListWidgetItem(row);
    quint64 addr = 0;
    if (parseAddrFromBpRow(row, &addr) && addr != 0) {
      item->setData(Qt::UserRole, QVariant::fromValue(addr));
    }
    item->setFlags(item->flags() | Qt::ItemIsEditable);
    if (row.contains(QStringLiteral("[禁用]"))) {
      item->setForeground(QBrush(QColor(0x88, 0x88, 0x88)));
      item->setToolTip(QStringLiteral("R-523/605：已禁用 · 引擎断已卸 · 可「启用选中」"));
    } else if (row.contains(QStringLiteral("[条件错]"))) {
      item->setForeground(QBrush(QColor(0xC6, 0x28, 0x28)));
      item->setToolTip(QStringLiteral("R-682：条件求值/校验失败 · 双击就地编辑"));
    } else if (row.contains(QStringLiteral("[条件]")) || row.contains(QStringLiteral("  ·  "))) {
      item->setForeground(QBrush(QColor(0xE6, 0x51, 0x00)));
      item->setToolTip(QStringLiteral("R-681：有条件断点（琥珀）· 双击就地编辑"));
    } else if (row.contains(QStringLiteral("[日志]"))) {
      item->setToolTip(QStringLiteral("日志断点：命中写底栏，不闸停"));
    } else if (row.contains(QStringLiteral(" hits="))) {
      item->setToolTip(QStringLiteral("命中计数 hits=N（R-049）"));
    }
    breakpoints_->addItem(item);
    ++shown;
  }
  if (shown == 0) {
    breakpoints_->addItem(
        QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allBreakpointRows_.size()));
  }
  bpRowsUpdating_ = false;
  refreshLogBpHitSummary();
  refreshLogBpHitBar();
}

void DebugModePage::refreshLogBpHitBar() {
  if (!bpHitBar_) return;
  bpHitBar_->clear();
  int shown = 0;
  for (const QString& row : allBreakpointRows_) {
    if (!row.contains(QStringLiteral("[日志]"))) continue;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(row, &addr) || addr == 0) continue;
    int hits = 0;
    const int idx = row.indexOf(QStringLiteral("hits="));
    if (idx >= 0) {
      bool ok = false;
      hits = row.mid(idx + 5).section(QLatin1Char(' '), 0, 0).toInt(&ok);
      if (!ok || hits < 0) hits = 0;
    }
    const int cells = qMin(hits, 16);
    QString blocks(cells, QChar(0x25A0));
    if (hits > 16) blocks += QLatin1Char('+');
    auto* item = new QListWidgetItem(
        QStringLiteral("0x%1  %2  %3").arg(addr, 0, 16).arg(blocks).arg(hits));
    item->setData(Qt::UserRole, QVariant::fromValue(addr));
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    bpHitBar_->addItem(item);
    ++shown;
  }
  if (shown == 0) bpHitBar_->addItem(QStringLiteral("没有日志断点"));
}

bool DebugModePage::selectedLogBreakpointAddr(quint64* out) {
  if (out) *out = 0;
  const auto* item = breakpoints_ ? breakpoints_->currentItem() : nullptr;
  if (!item || !item->text().contains(QStringLiteral("[日志]"))) {
    emit bottomNoticeRequested(QStringLiteral("选中的不是日志断点"), QString());
    return false;
  }
  quint64 addr = 0;
  if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) {
    emit bottomNoticeRequested(QStringLiteral("选中的不是日志断点"), QString());
    return false;
  }
  if (out) *out = addr;
  return true;
}

void DebugModePage::refreshLogBpHitSummary() {
  if (!bpHitSummary_) return;
  const auto* item = breakpoints_ ? breakpoints_->currentItem() : nullptr;
  if (!item || !item->text().contains(QStringLiteral("[日志]"))) {
    bpHitSummary_->setText(QStringLiteral("选中带 [日志] 的行后，这里显示命中次数"));
    return;
  }
  quint64 addr = 0;
  parseAddrFromBpRow(item->text(), &addr);
  int hits = 0;
  const int idx = item->text().indexOf(QStringLiteral("hits="));
  if (idx >= 0) {
    bool ok = false;
    hits = item->text().mid(idx + 5).section(QLatin1Char(' '), 0, 0).toInt(&ok);
    if (!ok) hits = 0;
  }
  const QString row = item->text();
  const int quote = row.indexOf(QStringLiteral("「"));
  const int quoteEnd = row.indexOf(QStringLiteral("」"), quote + 1);
  const QString preview =
      (quote >= 0 && quoteEnd > quote) ? row.mid(quote + 1, quoteEnd - quote - 1) : QString();
  if (preview.isEmpty()) {
    bpHitSummary_->setText(QStringLiteral("[日志] 0x%1 · 命中 %2 次 · 命中不闸停，写入底栏")
                               .arg(addr, 0, 16)
                               .arg(hits));
  } else {
    bpHitSummary_->setText(QStringLiteral("[日志] 0x%1 · 命中 %2 次 · 「%3」")
                               .arg(addr, 0, 16)
                               .arg(hits)
                               .arg(preview));
  }
}

void DebugModePage::setBreakpointUiEnabled(bool on) {
  bpUiEnabled_ = on;
  if (bpSuiteBar_) {
    const auto btns = bpSuiteBar_->findChildren<QPushButton*>();
    for (QPushButton* b : btns) b->setEnabled(on);
  }
  if (setGprBtn_) setGprBtn_->setEnabled(on);
  if (disasmNavCopyBtn_) disasmNavCopyBtn_->setEnabled(on);
  if (disasmNavExportBtn_) disasmNavExportBtn_->setEnabled(on);
  if (disasmNavFromBtn_) disasmNavFromBtn_->setEnabled(on);
  if (disasmRunToBtn_) disasmRunToBtn_->setEnabled(on);
  if (deleteBpBtn_) deleteBpBtn_->setEnabled(on);
  if (clearAllBpBtn_) clearAllBpBtn_->setEnabled(on);
  if (condBpBtn_) condBpBtn_->setEnabled(on);
  if (pasteCondBtn_) pasteCondBtn_->setEnabled(on);
  if (hwBpBtn_) hwBpBtn_->setEnabled(on);
  if (hwWriteBpBtn_) hwWriteBpBtn_->setEnabled(on);
  if (memBpBtn_) memBpBtn_->setEnabled(on);
}

void DebugModePage::setTraceFollowTargetEnabled(bool on) {
  if (traceFollowTargetBtn_) traceFollowTargetBtn_->setEnabled(on);
}

void DebugModePage::setDisasmDumpLineEnabled(bool on) {
  if (disasmDumpLineBtn_) disasmDumpLineBtn_->setEnabled(on);
}

void DebugModePage::setPausedShellEnabled(bool on) {
  setBreakpointUiEnabled(on);
  auto enableEdits = [on](QWidget* w) {
    if (w) w->setEnabled(on);
  };
  enableEdits(moduleFilterEdit_);
  enableEdits(symbolFilterEdit_);
  enableEdits(ldrFilterEdit_);
  enableEdits(traceFilterEdit_);
  enableEdits(handleTypeFilterEdit_);
  enableEdits(tcpFilterEdit_);
  enableEdits(memoryMapFilterEdit_);
  enableEdits(threadFilterEdit_);
  enableEdits(bpFilterEdit_);
  enableEdits(pdbPathEdit_);
  enableEdits(moduleCmdRow_);
  enableEdits(threadCmdRow_);
  if (status_) {
    if (on)
      status_->setText(QStringLiteral("A · 调试 · 已停住（壳可写 · 左栏已对齐）"));
    else
      status_->setText(QStringLiteral("A · 调试 · 运行中/未闸停（写操作灰显）"));
  }
}

void DebugModePage::showDisconnectedReadonly(bool on) {
  disasm_->setEnabled(true);
  regs_->setEnabled(true);
  if (on) {
    status_->setText(QStringLiteral("A · 调试 · 已断开（最后一帧只读 · D17）"));
    enterDebugBtn_->setEnabled(false);
    setPausedShellEnabled(false);
    setTraceFollowTargetEnabled(false);
    setDisasmDumpLineEnabled(false);
    if (modules_) {
      allModuleRows_.clear();
      modules_->clear();
      modules_->addItem(QStringLiteral("（已断开）"));
    }
    if (threads_) {
      allThreadRows_.clear();
      threads_->clear();
      threads_->addItem(QStringLiteral("（已断开）"));
    }
    if (regs_) {
      lastRegsText_.clear();
      regs_->setExtraSelections({});
    }
    if (symbolTree_) {
      allSymbolFlatRows_.clear();
      symbolTree_->clear();
      auto* empty = new QTreeWidgetItem(symbolTree_);
      empty->setText(0, QStringLiteral("（已断开）"));
    }
    setLdrModuleRows(QStringList{QStringLiteral("（已断开）")});
    setTracePanelRows(QStringList{QStringLiteral("（已断开）")});
    setTebViewRows(QStringList{QStringLiteral("（已断开）")});
    setHandleTypeRows(QStringList{QStringLiteral("（已断开）")});
    setTcpPanelRows(QStringList{QStringLiteral("（已断开）")});
    setSehPanelRows(QStringList{QStringLiteral("（已断开）")});
    setPatchPanelRows(QStringList{QStringLiteral("（已断开）")});
    setNotesPanelRows(QStringList{QStringLiteral("（已断开）")});
    setBookmarksPanelRows(QStringList{QStringLiteral("（已断开）")});
    setLabelsPanelRows(QStringList{QStringLiteral("（已断开）")});
    setStringsPanelRows(QStringList{QStringLiteral("（已断开）")});
    setUtf16PanelRows(QStringList{QStringLiteral("（已断开）")});
    setRecentPanelRows(QStringList{QStringLiteral("（已断开）")});
    setStackSlotRows(QStringList{QStringLiteral("（已断开）")});
    setCallStackPanelRows(QStringList{QStringLiteral("（已断开）")});
    setMemoryMapPanelRows(QStringList{QStringLiteral("（已断开）")});
    setPrivilegePanelRows(QStringList{QStringLiteral("（已断开）")});
    setSourcePanelText(QStringLiteral("（已断开）"));
  }
}

void DebugModePage::hidePageCommandChrome() {
  hiddenChromeHost_ = new QWidget(this);
  hiddenChromeHost_->hide();
  auto park = [this](QWidget* w) {
    if (!w) return;
    w->setParent(hiddenChromeHost_);
    w->hide();
  };
  park(enterDebugBtn_);
  park(bpSuiteBar_);
  park(bpArchiveRow_);
  park(moduleCmdRow_);
  park(threadCmdRow_);
  park(viewCmdRow_);
  park(memCmdRow_);
  park(cipCmdRow_);
  park(setRegBtn_);
  park(setGprBtn_);
}

void DebugModePage::addMenuActionForButton(QMenu* menu, QPushButton* btn) {
  if (!menu || !btn) return;
  QAction* act = menu->addAction(btn->text());
  act->setToolTip(btn->toolTip());
  act->setEnabled(btn->isEnabled());
  act->setData(QVariant::fromValue(static_cast<void*>(btn)));
  QObject::connect(act, &QAction::triggered, btn, &QPushButton::click);
}

static void syncMenuActionsEnabled(QMenu* menu) {
  if (!menu) return;
  for (QAction* act : menu->actions()) {
    if (!act) continue;
    if (act->menu()) {
      syncMenuActionsEnabled(act->menu());
      continue;
    }
    if (auto* btn = static_cast<QPushButton*>(act->data().value<void*>()))
      act->setEnabled(btn->isEnabled());
  }
}

void DebugModePage::populateTopMenus(QMenu* debugMenu, QMenu* breakpointMenu, QMenu* viewMenu) {
  // 不 clear 调试/视图菜单：MainWindow 已放运行控制与底栏开关
  if (debugMenu) {
    debugMenu->addSeparator();
    addMenuActionForButton(debugMenu, setRegBtn_);
    addMenuActionForButton(debugMenu, setGprBtn_);
    if (disasmNavBackBtn_) addMenuActionForButton(debugMenu, disasmNavBackBtn_);
    if (disasmNavFwdBtn_) addMenuActionForButton(debugMenu, disasmNavFwdBtn_);
    if (cipCmdRow_) {
      debugMenu->addSeparator();
      const auto btns = cipCmdRow_->findChildren<QPushButton*>();
      for (QPushButton* b : btns) {
        if (!b) continue;
        const QString t = b->text();
        if (t.contains(QStringLiteral("跳转")) || t.contains(QStringLiteral("CIP")) ||
            t.contains(QStringLiteral("复制反汇")))
          addMenuActionForButton(debugMenu, b);
      }
      auto* more = debugMenu->addMenu(QStringLiteral("更多（寄存器/Dump）"));
      for (QPushButton* b : btns) {
        if (!b) continue;
        const QString t = b->text();
        if (t.contains(QStringLiteral("跳转")) || t.contains(QStringLiteral("CIP")) ||
            t.contains(QStringLiteral("复制反汇")))
          continue;
        addMenuActionForButton(more, b);
      }
    }
    if (moduleCmdRow_ || threadCmdRow_) {
      auto* ctx = debugMenu->addMenu(QStringLiteral("模块/线程"));
      if (moduleCmdRow_) {
        for (QPushButton* b : moduleCmdRow_->findChildren<QPushButton*>())
          addMenuActionForButton(ctx, b);
      }
      if (threadCmdRow_) {
        for (QPushButton* b : threadCmdRow_->findChildren<QPushButton*>())
          addMenuActionForButton(ctx, b);
      }
    }
    QObject::connect(debugMenu, &QMenu::aboutToShow, debugMenu,
                     [debugMenu]() { syncMenuActionsEnabled(debugMenu); });
  }

  if (breakpointMenu) {
    breakpointMenu->clear();
    if (bpSuiteBar_) {
      for (QPushButton* b : bpSuiteBar_->findChildren<QPushButton*>())
        addMenuActionForButton(breakpointMenu, b);
    }
    breakpointMenu->addSeparator();
    auto* more = breakpointMenu->addMenu(QStringLiteral("更多（归档）"));
    if (bpArchiveMenu_) {
      for (QAction* a : bpArchiveMenu_->actions()) {
        if (!a) continue;
        more->addAction(a);
      }
    }
    QObject::connect(breakpointMenu, &QMenu::aboutToShow, breakpointMenu,
                     [breakpointMenu]() { syncMenuActionsEnabled(breakpointMenu); });
  }

  if (viewMenu) {
    viewMenu->addSeparator();
    if (viewToolsMenu_) {
      for (QAction* a : viewToolsMenu_->actions()) {
        if (a) viewMenu->addAction(a);
      }
    }
    if (memCmdRow_) {
      viewMenu->addSeparator();
      for (QPushButton* b : memCmdRow_->findChildren<QPushButton*>())
        addMenuActionForButton(viewMenu, b);
    }
    QObject::connect(viewMenu, &QMenu::aboutToShow, viewMenu,
                     [viewMenu]() { syncMenuActionsEnabled(viewMenu); });
  }
}

void DebugModePage::setupObjectContextMenus() {
  if (disasm_) {
    disasm_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(disasm_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
      if (!disasm_) return;
      QMenu menu(this);
      auto* soft = menu.addAction(QStringLiteral("下 Soft 断点"));
      soft->setEnabled(bpUiEnabled_);
      auto* logBp = menu.addAction(QStringLiteral("下日志断点"));
      logBp->setEnabled(bpUiEnabled_);
      auto* hw = menu.addAction(QStringLiteral("下 HW 执行断"));
      hw->setEnabled(bpUiEnabled_);
      menu.addSeparator();
      auto* asmAct = menu.addAction(QStringLiteral("汇编…"));
      asmAct->setEnabled(bpUiEnabled_);
      auto* nopAct = menu.addAction(QStringLiteral("NOP 本行"));
      nopAct->setEnabled(bpUiEnabled_);
      menu.addSeparator();
      auto* copyAddr = menu.addAction(QStringLiteral("复制地址"));
      auto* copyLine = menu.addAction(QStringLiteral("复制本行"));
      QAction* chosen = menu.exec(disasm_->viewport()->mapToGlobal(pos));
      if (!chosen) return;
      quint64 addr = 0;
      const bool haveAddr = currentDisasmAddr(&addr) && addr != 0;
      if (chosen == soft && haveAddr) {
        emit breakpointAddressRequested(addr);
      } else if (chosen == logBp && haveAddr) {
        emit logBreakpointAddressRequested(addr);
      } else if (chosen == hw && haveAddr && hwBpBtn_) {
        hwBpBtn_->click();
      } else if (chosen == asmAct) {
        emit assembleAtRequested();
      } else if (chosen == nopAct) {
        emit patchNopRequested();
      } else if (chosen == copyAddr && haveAddr) {
        emit copyCipRequested(addr);
      } else if (chosen == copyLine) {
        if (const auto* it = disasm_->currentItem())
          emit copyDisasmRequested(it->text());
      }
    });
  }

  if (breakpoints_) {
    breakpoints_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(breakpoints_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
      if (!breakpoints_) return;
      QMenu menu(this);
      auto* del = menu.addAction(QStringLiteral("删除选中"));
      del->setEnabled(bpUiEnabled_ && breakpoints_->currentItem());
      auto* disableAct = menu.addAction(QStringLiteral("禁用选中"));
      disableAct->setEnabled(bpUiEnabled_ && !breakpoints_->selectedItems().isEmpty());
      auto* enableAct = menu.addAction(QStringLiteral("启用选中"));
      enableAct->setEnabled(bpUiEnabled_ && !breakpoints_->selectedItems().isEmpty());
      auto* cond = menu.addAction(QStringLiteral("设条件…"));
      cond->setEnabled(bpUiEnabled_ && breakpoints_->currentItem());
      auto* logMsg = menu.addAction(QStringLiteral("写留言…"));
      logMsg->setEnabled(bpUiEnabled_ && breakpoints_->currentItem());
      auto* rememberMsg = menu.addAction(QStringLiteral("记下这句话"));
      rememberMsg->setEnabled(bpUiEnabled_ && breakpoints_->currentItem());
      auto* applyMsg = menu.addAction(QStringLiteral("套用记下的话"));
      applyMsg->setEnabled(bpUiEnabled_ && breakpoints_->currentItem());
      auto* clearLogHits = menu.addAction(QStringLiteral("清零次数"));
      clearLogHits->setEnabled(bpUiEnabled_ && breakpoints_->currentItem());
      menu.addSeparator();
      auto* clearAll = menu.addAction(QStringLiteral("清空断点"));
      clearAll->setEnabled(bpUiEnabled_);
      QAction* chosen = menu.exec(breakpoints_->viewport()->mapToGlobal(pos));
      if (!chosen) return;
      if (chosen == del && deleteBpBtn_)
        deleteBpBtn_->click();
      else if (chosen == disableAct) {
        QVector<quint64> addrs;
        for (QListWidgetItem* item : breakpoints_->selectedItems()) {
          if (!item) continue;
          quint64 addr = 0;
          if (parseAddrFromBpRow(item->text(), &addr) && addr != 0) addrs.append(addr);
        }
        if (!addrs.isEmpty()) emit setBreakpointsEnabledRequested(addrs, false);
      } else if (chosen == enableAct) {
        QVector<quint64> addrs;
        for (QListWidgetItem* item : breakpoints_->selectedItems()) {
          if (!item) continue;
          quint64 addr = 0;
          if (parseAddrFromBpRow(item->text(), &addr) && addr != 0) addrs.append(addr);
        }
        if (!addrs.isEmpty()) emit setBreakpointsEnabledRequested(addrs, true);
      }       else if (chosen == cond && condBpBtn_)
        condBpBtn_->click();
      else if (chosen == logMsg) {
        const auto* item = breakpoints_->currentItem();
        if (!item || !item->text().contains(QStringLiteral("[日志]"))) {
          emit bottomNoticeRequested(QStringLiteral("选中的不是日志断点"), QString());
        } else {
          quint64 addr = 0;
          if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0)
            emit bottomNoticeRequested(QStringLiteral("选中的不是日志断点"), QString());
          else
            emit logBreakpointMessageRequested(addr);
        }
      } else if (chosen == rememberMsg) {
        quint64 addr = 0;
        if (selectedLogBreakpointAddr(&addr))
          emit rememberLogBreakpointMessageRequested(addr);
      } else if (chosen == applyMsg) {
        quint64 addr = 0;
        if (selectedLogBreakpointAddr(&addr))
          emit applyRememberedLogBreakpointMessageRequested(addr);
      } else if (chosen == clearLogHits) {
        quint64 addr = 0;
        if (selectedLogBreakpointAddr(&addr))
          emit clearLogBreakpointHitsRequested(addr);
      } else if (chosen == clearAll && clearAllBpBtn_)
        clearAllBpBtn_->click();
    });
  }
}
