#include "pages/DebugModePage.h"

#include <QCheckBox>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QStringList>
#include <QListWidgetItem>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextBlock>
#include <QTextCursor>
#include <QVBoxLayout>
#include <QAction>
#include <QMenu>
#include <QToolButton>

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
  left->addWidget(enterDebugBtn_);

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
  expRow->addWidget(expBtn);
  expRow->addWidget(exportModsBtn);
  expRow->addWidget(copyModsBtn);
  expRow->addWidget(copyExportsBtn);
  left->addLayout(expRow);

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
  threads_->setToolTip(QStringLiteral("D72 ★A：双击 TID 切换视图线程（反汇+寄存器）"));
  auto parseTid = [](const QString& t, quint32* out) -> bool {
    if (!out) return false;
    const int idx = t.indexOf(QStringLiteral("TID="));
    if (idx < 0) return false;
    bool ok = false;
    const quint32 tid = t.mid(idx + 4).section(QLatin1Char(' '), 0, 0).toUInt(&ok);
    if (!ok || tid == 0) return false;
    *out = tid;
    return true;
  };
  connect(threads_, &QListWidget::itemDoubleClicked, this, [this, parseTid](QListWidgetItem* item) {
    if (!item) return;
    quint32 tid = 0;
    if (!parseTid(item->text(), &tid)) return;
    emit threadSelected(tid);
  });
  left->addWidget(threads_, 1);
  auto* thrRow = new QHBoxLayout();
  auto* susBtn = new QPushButton(QStringLiteral("挂起线程"), this);
  susBtn->setToolTip(QStringLiteral("D74 ★A：SuspendThread（拒绝挂起 engine 线程）"));
  connect(susBtn, &QPushButton::clicked, this, [this, parseTid]() {
    const auto* item = threads_->currentItem();
    if (!item) return;
    quint32 tid = 0;
    if (!parseTid(item->text(), &tid)) return;
    emit threadSuspendRequested(tid);
  });
  auto* resBtn = new QPushButton(QStringLiteral("恢复线程"), this);
  resBtn->setToolTip(QStringLiteral("D74 ★A：ResumeThread"));
  connect(resBtn, &QPushButton::clicked, this, [this, parseTid]() {
    const auto* item = threads_->currentItem();
    if (!item) return;
    quint32 tid = 0;
    if (!parseTid(item->text(), &tid)) return;
    emit threadResumeRequested(tid);
  });
  thrRow->addWidget(susBtn);
  thrRow->addWidget(resBtn);
  auto* exportThrBtn = new QPushButton(QStringLiteral("导出线程"), this);
  exportThrBtn->setToolTip(QStringLiteral("D114 ★A：【NovusDbg】N-11 子集 · 线程列表 → txt"));
  connect(exportThrBtn, &QPushButton::clicked, this, [this]() { emit exportThreadsRequested(); });
  thrRow->addWidget(exportThrBtn);
  auto* copyThrBtn = new QPushButton(QStringLiteral("复制线程"), this);
  copyThrBtn->setToolTip(QStringLiteral("D129 ★A：【NovusDbg】N-11 子集 · 线程列表 → 剪贴板"));
  connect(copyThrBtn, &QPushButton::clicked, this, [this]() { emit copyThreadsRequested(); });
  thrRow->addWidget(copyThrBtn);
  left->addLayout(thrRow);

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
  bpFilterGrid->addWidget(bpSoftOnlyBox_, 0, 2);
  bpFilterGrid->addWidget(bpHwOnlyBox_, 1, 0);
  bpFilterGrid->addWidget(bpMemOnlyBox_, 1, 1);
  left->addLayout(bpFilterGrid);
  breakpoints_ = new QListWidget(this);
  breakpoints_->addItem(QStringLiteral("（进入调试后：双击 Soft；或「下硬件断」）"));
  left->addWidget(breakpoints_, 1);
  // D312 ★：断点能力收进组菜单，避免按钮铺满挤压窗口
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
  QMenu* mBpBasic = makeBpMenu(QStringLiteral("断点·基础 ▾"));
  QMenu* mBpPaste = makeBpMenu(QStringLiteral("下断/粘贴 ▾"));
  QMenu* mBpClear = makeBpMenu(QStringLiteral("清空/清条件 ▾"));
  QMenu* mBpCopy = makeBpMenu(QStringLiteral("复制 ▾"));
  QMenu* mBpExport = makeBpMenu(QStringLiteral("导出 ▾"));
  QMenu* mBpByMulti = makeBpMenu(QStringLiteral("按址 ▾"));
  QMenu* mBpCondPair = makeBpMenu(QStringLiteral("条件带址 ▾"));
  QMenu* mBpStats = makeBpMenu(QStringLiteral("统计 ▾"));
  bpMenuRow->addStretch(1);
  auto classifyBp = [&](const QString& t) -> QMenu* {
    if (t.contains(QStringLiteral("按址"))) return mBpByMulti;
    if (t.contains(QStringLiteral("条件带址")) || t.contains(QStringLiteral("粘贴并建")))
      return mBpCondPair;
    if (t.contains(QStringLiteral("统计"))) return mBpStats;
    if (t.contains(QStringLiteral("粘贴")) || t.contains(QStringLiteral("下硬件")) ||
        t.contains(QStringLiteral("下写断")) || t.contains(QStringLiteral("下内存")) ||
        t.contains(QStringLiteral("粘贴多址")))
      return mBpPaste;
    if (t.contains(QStringLiteral("清空")) || t.contains(QStringLiteral("清除"))) return mBpClear;
    if (t.startsWith(QStringLiteral("导出"))) return mBpExport;
    if (t.startsWith(QStringLiteral("复制"))) return mBpCopy;
    return mBpBasic;
  };
  auto addBpBtn = [&](QWidget* w) {
    auto* btn = qobject_cast<QPushButton*>(w);
    if (!btn) return;
    btn->hide();
    QMenu* menu = classifyBp(btn->text());
    QAction* act = menu->addAction(btn->text());
    act->setToolTip(btn->toolTip());
    QObject::connect(act, &QAction::triggered, btn, &QPushButton::click);
  };
  deleteBpBtn_ = new QPushButton(QStringLiteral("删除选中"), this);
  deleteBpBtn_->setToolTip(QStringLiteral("删除选中断点"));
  deleteBpBtn_->setEnabled(false);
  connect(deleteBpBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr)) return;
    emit deleteBreakpointRequested(addr);
  });
  addBpBtn(deleteBpBtn_);
  clearAllBpBtn_ = new QPushButton(QStringLiteral("清空全部"), this);
  clearAllBpBtn_->setEnabled(false);
  clearAllBpBtn_->setToolTip(QStringLiteral("D105 ★A：【NovusDbg】N-27 子集 · Soft/HW/Mem 全清"));
  connect(clearAllBpBtn_, &QPushButton::clicked, this, [this]() { emit clearAllBreakpointsRequested(); });
  addBpBtn(clearAllBpBtn_);
  auto* softCipBtn = new QPushButton(QStringLiteral("CIP SoftBP"), this);
  softCipBtn->setToolTip(QStringLiteral("D119 ★A：【NovusDbg】N-27 子集 · 真 CIP → Soft"));
  connect(softCipBtn, &QPushButton::clicked, this, [this]() { emit softBpAtCipRequested(); });
  addBpBtn(softCipBtn);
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
  hwBpBtn_ = new QPushButton(QStringLiteral("下硬件断（执行）"), this);
  hwBpBtn_->setEnabled(false);
  hwBpBtn_->setToolTip(
      QStringLiteral("D58 ★A：对反汇当前行设【NovusDbg】EXECUTE HW（最多 4 槽）"));
  connect(hwBpBtn_, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!currentDisasmAddr(&addr)) return;
    emit hardwareBreakpointAddressRequested(addr);
  });
  addBpBtn(hwBpBtn_);
  hwWriteBpBtn_ = new QPushButton(QStringLiteral("下写断（HW-W）"), this);
  hwWriteBpBtn_->setEnabled(false);
  hwWriteBpBtn_->setToolTip(
      QStringLiteral("D59/D63：【NovusDbg】WRITE + size 1/2/4/8；手输地址（可预填反汇行）"));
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
  addBpBtn(hwWriteBpBtn_);
  memBpBtn_ = new QPushButton(QStringLiteral("下内存断"), this);
  memBpBtn_->setEnabled(false);
  memBpBtn_->setToolTip(
      QStringLiteral("D60/D62：【NovusDbg】Mem-W / Mem-R / Mem-X；基址+长度（默认 0x1000）"));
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
  addBpBtn(memBpBtn_);
  condBpBtn_ = new QPushButton(QStringLiteral("设条件（breakCondition）"), this);
  condBpBtn_->setEnabled(false);
  condBpBtn_->setToolTip(QStringLiteral(
      "【NovusDbg】表达式：rax==0 / mem.dword(rsp) / mem.readstring(rax)==\"x\" / "
      "mem.valid(rsp)；Soft/HW/Mem 均可；空=清条件"));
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
  addBpBtn(condBpBtn_);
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
  auto* gotoSelBpBtn = new QPushButton(QStringLiteral("跳转选中断点"), this);
  gotoSelBpBtn->setToolTip(QStringLiteral("D160 ★A：【NovusDbg】N-04/N-27 · 选中断 → 反汇视图跳转（不改 CIP）"));
  connect(gotoSelBpBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr) || addr == 0) return;
    emit gotoDisasmRequested(addr);
  });
  addBpBtn(gotoSelBpBtn);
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
auto* helpBtn = new QPushButton(QStringLiteral("条件语法帮助"), this);
  helpBtn->setToolTip(QStringLiteral("D64 ★C：P-cond-help 薄窗"));
  connect(helpBtn, &QPushButton::clicked, this, [this]() { emit conditionHelpRequested(); });
  addBpBtn(helpBtn);
  left->addLayout(bpMenuRow);

    auto* graphBtn = new QPushButton(QStringLiteral("Graph"), this);
  graphBtn->setToolTip(QStringLiteral("D64 ★F：CIP 控制流草图（Zydis 分支）"));
  connect(graphBtn, &QPushButton::clicked, this, [this]() { emit graphRequested(); });
  auto* exportGraphBtn = new QPushButton(QStringLiteral("导出 Graph"), this);
  exportGraphBtn->setToolTip(QStringLiteral("D121 ★A：【NovusDbg】N-30 子集 · 草图 → txt"));
  connect(exportGraphBtn, &QPushButton::clicked, this, [this]() { emit exportGraphRequested(); });
  auto* sourceBtn = new QPushButton(QStringLiteral("Source"), this);
  sourceBtn->setToolTip(QStringLiteral("D64 ★F：dbghelp 行号（需 PDB）"));
  connect(sourceBtn, &QPushButton::clicked, this, [this]() { emit sourceRequested(); });
  auto* exportSrcBtn = new QPushButton(QStringLiteral("导出 Source"), this);
  exportSrcBtn->setToolTip(QStringLiteral("D123 ★A：【NovusDbg】N-10 子集 · 行号提示 → txt"));
  connect(exportSrcBtn, &QPushButton::clicked, this, [this]() { emit exportSourceRequested(); });
  auto* copySrcBtn = new QPushButton(QStringLiteral("复制 Source"), this);
  copySrcBtn->setToolTip(QStringLiteral("D132 ★A：【NovusDbg】N-10 子集 · 行号提示 → 剪贴板"));
  connect(copySrcBtn, &QPushButton::clicked, this, [this]() { emit copySourceRequested(); });
  auto* copyGraphBtn = new QPushButton(QStringLiteral("复制 Graph"), this);
  copyGraphBtn->setToolTip(QStringLiteral("D124 ★A：【NovusDbg】N-30 子集 · 草图 → 剪贴板"));
  connect(copyGraphBtn, &QPushButton::clicked, this, [this]() { emit copyGraphRequested(); });
  auto* traceBtn = new QPushButton(QStringLiteral("Trace"), this);
  traceBtn->setToolTip(QStringLiteral("D66/D82/D85：CIP+rax/rbx/rcx/rsp；可导出"));
  connect(traceBtn, &QPushButton::clicked, this, [this]() { emit traceRequested(); });
  auto* copyTraceBtn = new QPushButton(QStringLiteral("复制 Trace"), this);
  copyTraceBtn->setToolTip(QStringLiteral("D134 ★A：【NovusDbg】N-28 子集 · traceLogRows → 剪贴板"));
  connect(copyTraceBtn, &QPushButton::clicked, this, [this]() { emit copyTraceRequested(); });
  auto* stackBtn = new QPushButton(QStringLiteral("Call Stack"), this);
  stackBtn->setToolTip(QStringLiteral("D67 ★C：StackWalk64 薄列表（非完整 CallStack 视图）"));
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
left->addLayout(viewMenuRow);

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
  stackBtn2->setToolTip(QStringLiteral("D72 ★B：【NovusDbg】N-17 栈数据子集 · 自 CSP hex"));
  connect(stackBtn2, &QPushButton::clicked, this, [this]() { emit stackDumpRequested(); });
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
  left->addLayout(memRow);

  disasm_ = new QPlainTextEdit(this);
  disasm_->setReadOnly(true);
  disasm_->setPlainText(
      QStringLiteral("; 反汇（N-04 · 【NovusDbg】对齐）\n"
                     "; 进入调试并首停后显示 IP 附近指令\n"
                     "; 双击 Soft；HW 执行/写(size)；Mem-W/R/X（D60/62）\n"));
  disasm_->viewport()->installEventFilter(this);
  disasm_->setToolTip(QStringLiteral("双击 SoftBP；HW/Mem 见左侧按钮"));
  auto* cipRow = new QHBoxLayout();
  auto* copyDisasmBtn = new QPushButton(QStringLiteral("复制反汇"), this);
  copyDisasmBtn->setToolTip(QStringLiteral("D133 ★A：【NovusDbg】N-04 子集 · 反汇面板 → 剪贴板"));
  connect(copyDisasmBtn, &QPushButton::clicked, this, [this]() {
    emit copyDisasmRequested(disasm_ ? disasm_->toPlainText() : QString());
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
  returnCipBtn->setToolTip(QStringLiteral("D117 ★A：【NovusDbg】N-04 子集 · 视图归位真 CIP"));
  connect(returnCipBtn, &QPushButton::clicked, this, [this]() { emit returnToCipRequested(); });
  auto* exportDumpBtn = new QPushButton(QStringLiteral("导出 Dump"), this);
  exportDumpBtn->setToolTip(QStringLiteral("D118 ★A：【NovusDbg】N-16 子集 · CIP Dump → txt"));
  connect(exportDumpBtn, &QPushButton::clicked, this, [this]() { emit exportDumpRequested(); });
  auto* copyDumpBtn = new QPushButton(QStringLiteral("复制 Dump"), this);
  copyDumpBtn->setToolTip(QStringLiteral("D130 ★A：【NovusDbg】N-16 子集 · CIP Dump → 剪贴板"));
  connect(copyDumpBtn, &QPushButton::clicked, this, [this]() { emit copyDumpRequested(); });
  cipRow->addWidget(copyDisasmBtn);
  cipRow->addWidget(copyCipBtn);
  cipRow->addWidget(gotoBtn);
  cipRow->addWidget(returnCipBtn);
  cipRow->addWidget(exportRegsBtn);
  cipRow->addWidget(copyRegsBtn);
  cipRow->addWidget(exportDumpBtn);
  cipRow->addWidget(copyDumpBtn);
  left->addLayout(cipRow);

  auto* rightCol = new QVBoxLayout();
  regs_ = new QPlainTextEdit(this);
  regs_->setReadOnly(true);
  regs_->setPlainText(QStringLiteral("寄存器（N-12）\n"));
  rightCol->addWidget(regs_, 1);
  auto* setRegBtn = new QPushButton(QStringLiteral("改寄存器…"), this);
  setRegBtn->setToolTip(QStringLiteral("D101 ★A：闸上 SetContextDataEx · rax/rbx/…/rip"));
  connect(setRegBtn, &QPushButton::clicked, this, [this]() {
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
  rightCol->addWidget(setRegBtn);

  status_ = new QLabel(QStringLiteral("A · 调试"), this);

  body->addLayout(left, 1);
  body->addWidget(disasm_, 3);
  body->addLayout(rightCol, 1);
  root->addLayout(body, 1);
  root->addWidget(status_);

  setAttached(false);
  setBreakpointUiEnabled(false);
}

bool DebugModePage::eventFilter(QObject* watched, QEvent* event) {
  if (watched == disasm_->viewport() && event->type() == QEvent::MouseButtonDblClick &&
      bpUiEnabled_) {
    const auto* me = static_cast<QMouseEvent*>(event);
    QTextCursor cur = disasm_->cursorForPosition(me->pos());
    const QString line = cur.block().text();
    quint64 addr = 0;
    if (parseAddrFromDisasmLine(line, &addr)) {
      emit breakpointAddressRequested(addr);
      return true;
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
  const QString s = line.trimmed();
  if (s.isEmpty() || s.startsWith(QLatin1Char(';'))) return false;
  // buildDisasm: "0123456789abcdef  instr"
  const QString token = s.section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
  return parseHexAddr(token, out);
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
  const QString line = disasm_->textCursor().block().text();
  return parseAddrFromDisasmLine(line, out);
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
  disasm_->setPlainText(disasmLines.join(QLatin1Char('\n')));
  regs_->setPlainText(regsText);
  status_->setText(QStringLiteral("A · 调试 · 已停住（反汇+寄存器）"));
}

void DebugModePage::setModuleRows(const QStringList& rows) {
  allModuleRows_ = rows;
  applyModuleFilter();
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
    threads_->addItem(row);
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
  breakpoints_->clear();
  if (allBreakpointRows_.isEmpty()) {
    breakpoints_->addItem(bpUiEnabled_
                              ? QStringLiteral("（无用户断点 · 双击 Soft / 「下硬件断」）")
                              : QStringLiteral("（进入调试后：双击 Soft / 「下硬件断」）"));
    return;
  }
  const QString needle = bpFilterEdit_ ? bpFilterEdit_->text().trimmed() : QString();
  const bool condOnly = bpCondOnlyBox_ && bpCondOnlyBox_->isChecked();
  const bool uncondOnly = bpUncondOnlyBox_ && bpUncondOnlyBox_->isChecked();
  const bool softOnly = bpSoftOnlyBox_ && bpSoftOnlyBox_->isChecked();
  const bool hwOnly = bpHwOnlyBox_ && bpHwOnlyBox_->isChecked();
  const bool memOnly = bpMemOnlyBox_ && bpMemOnlyBox_->isChecked();
  int shown = 0;
  for (const QString& row : allBreakpointRows_) {
    if (condOnly && !row.contains(QStringLiteral("  ·  "))) continue;
    if (uncondOnly && row.contains(QStringLiteral("  ·  "))) continue;
    if (softOnly && !row.startsWith(QStringLiteral("Soft"))) continue;
    if (hwOnly && !row.startsWith(QStringLiteral("HW"))) continue;
    if (memOnly && !row.startsWith(QStringLiteral("Mem"))) continue;
    if (!needle.isEmpty() && !row.contains(needle, Qt::CaseInsensitive)) continue;
    breakpoints_->addItem(row);
    ++shown;
  }
  if (shown == 0) {
    breakpoints_->addItem(
        QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allBreakpointRows_.size()));
  }
}

void DebugModePage::setBreakpointUiEnabled(bool on) {
  bpUiEnabled_ = on;
  deleteBpBtn_->setEnabled(on);
  if (clearAllBpBtn_) clearAllBpBtn_->setEnabled(on);
  if (condBpBtn_) condBpBtn_->setEnabled(on);
  if (pasteCondBtn_) pasteCondBtn_->setEnabled(on);
  if (hwBpBtn_) hwBpBtn_->setEnabled(on);
  if (hwWriteBpBtn_) hwWriteBpBtn_->setEnabled(on);
  if (memBpBtn_) memBpBtn_->setEnabled(on);
  if (!on && breakpoints_->count() <= 1) {
    // keep placeholder unless backend pushed rows
  }
}

void DebugModePage::showDisconnectedReadonly(bool on) {
  disasm_->setEnabled(true);
  regs_->setEnabled(true);
  if (on) {
    status_->setText(QStringLiteral("A · 调试 · 已断开（最后一帧只读 · D17）"));
    enterDebugBtn_->setEnabled(false);
    setBreakpointUiEnabled(false);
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
  }
}
