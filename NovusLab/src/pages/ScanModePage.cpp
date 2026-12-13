#include "pages/ScanModePage.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QSpinBox>
#include <QComboBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QVector>
#include <QVBoxLayout>
#include <QAction>
#include <QMenu>
#include <QToolButton>

#include <cstring>

ScanModePage::ScanModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);

  banner_ = new QWidget(this);
  auto* bl = new QHBoxLayout(banner_);
  bl->addWidget(new QLabel(QStringLiteral("先附加进程（D18）。扫描模式保持在场，不隐藏。"), banner_));
  bannerAttach_ = new QPushButton(QStringLiteral("附加进程"), banner_);
  bl->addWidget(bannerAttach_);
  connect(bannerAttach_, &QPushButton::clicked, this, &ScanModePage::attachRequested);
  root->addWidget(banner_);

  auto* body = new QHBoxLayout();

  auto* left = new QVBoxLayout();
  left->addWidget(new QLabel(QStringLiteral("扫描类型（D65–D76 · 【ForgeLab】子集）"), this));
  widthBox_ = new QComboBox(this);
  widthBox_->addItem(QStringLiteral("Byte (1)"));
  widthBox_->addItem(QStringLiteral("Word (2)"));
  widthBox_->addItem(QStringLiteral("Dword (4)"));
  widthBox_->addItem(QStringLiteral("Qword (8)"));
  widthBox_->addItem(QStringLiteral("Float (4)"));
  widthBox_->addItem(QStringLiteral("Double (8)"));
  widthBox_->setCurrentIndex(2);
  widthBox_->setToolTip(QStringLiteral("D75/D78/D80：Float/Double；可勾舍入容差"));
  left->addWidget(widthBox_);
  floatRoundBox_ = new QCheckBox(QStringLiteral("Float 舍入"), this);
  floatRoundBox_->setToolTip(
      QStringLiteral("D80/D91：相对容差；勾选后可用位数窗（有意差异≠CE 有效数字）"));
  floatDigitsSpin_ = new QSpinBox(this);
  floatDigitsSpin_->setRange(1, 8);
  floatDigitsSpin_->setValue(4);
  floatDigitsSpin_->setPrefix(QStringLiteral("位数 "));
  floatDigitsSpin_->setToolTip(
      QStringLiteral("D91 ★A：相对容差 10^(-n)；默认 4≈1e-4"));
  floatDigitsSpin_->setEnabled(false);
  connect(floatRoundBox_, &QCheckBox::toggled, floatDigitsSpin_, &QWidget::setEnabled);
  auto* roundRow = new QHBoxLayout();
  roundRow->addWidget(floatRoundBox_);
  roundRow->addWidget(floatDigitsSpin_);
  left->addLayout(roundRow);

  firstModeBox_ = new QComboBox(this);
  firstModeBox_->addItem(QStringLiteral("首扫 · 精确值"));
  firstModeBox_->addItem(QStringLiteral("首扫 · 未知初始"));
  firstModeBox_->addItem(QStringLiteral("首扫 · 区间 Between"));
  firstModeBox_->addItem(QStringLiteral("首扫 · 大于"));
  firstModeBox_->addItem(QStringLiteral("首扫 · 小于"));
  firstModeBox_->setToolTip(
      QStringLiteral("D70 未知；D75 区间 lo..hi；D76 ★B 大于/小于"));
  left->addWidget(firstModeBox_);

  nextModeBox_ = new QComboBox(this);
  nextModeBox_->addItem(QStringLiteral("再次 · 精确值"));
  nextModeBox_->addItem(QStringLiteral("再次 · 变动了"));
  nextModeBox_->addItem(QStringLiteral("再次 · 未变动"));
  nextModeBox_->addItem(QStringLiteral("再次 · 增加了"));
  nextModeBox_->addItem(QStringLiteral("再次 · 减少了"));
  nextModeBox_->addItem(QStringLiteral("再次 · 区间 Between"));
  nextModeBox_->addItem(QStringLiteral("再次 · 大于"));
  nextModeBox_->addItem(QStringLiteral("再次 · 小于"));
  nextModeBox_->addItem(QStringLiteral("再次 · 增加了 X"));
  nextModeBox_->addItem(QStringLiteral("再次 · 减少了 X"));
  nextModeBox_->addItem(QStringLiteral("再次 · 增加了 X%"));
  nextModeBox_->addItem(QStringLiteral("再次 · 减少了 X%"));
  nextModeBox_->setToolTip(
      QStringLiteral("增减相对上次；区间/大于/小于/增减量/%须填值；D76/D79/D81"));
  left->addWidget(nextModeBox_);

  valueEdit_ = new QLineEdit(this);
  valueEdit_->setPlaceholderText(QStringLiteral("精确值 · 十进制或 0x（未知初始可空）"));
  scanBtn_ = new QPushButton(QStringLiteral("开始扫描"), this);
  nextScanBtn_ = new QPushButton(QStringLiteral("再次扫描"), this);
  nextScanBtn_->setEnabled(false);
  left->addWidget(valueEdit_);
  left->addWidget(scanBtn_);
  left->addWidget(nextScanBtn_);
  auto refreshValueHint = [this]() {
    if (!valueEdit_ || !firstModeBox_) return;
    const int fm = firstModeBox_->currentIndex();
    const int wi = widthBox_ ? widthBox_->currentIndex() : 2;
    const bool isFloat = (wi == 4 || wi == 5);
    if (fm == 1) {
      valueEdit_->setPlaceholderText(QStringLiteral("未知初始 · 值可空"));
    } else if (fm == 2) {
      valueEdit_->setPlaceholderText(isFloat ? QStringLiteral("区间 · 例 1.0..2.5")
                                             : QStringLiteral("区间 · 例 10..20 或 10-20"));
    } else if (fm == 3) {
      valueEdit_->setPlaceholderText(QStringLiteral("大于 · 填阈值"));
    } else if (fm == 4) {
      valueEdit_->setPlaceholderText(QStringLiteral("小于 · 填阈值"));
    } else {
      if (wi == 5)
        valueEdit_->setPlaceholderText(QStringLiteral("Double 精确值 · 例 3.14159"));
      else if (wi == 4)
        valueEdit_->setPlaceholderText(QStringLiteral("Float 精确值 · 例 3.14"));
      else
        valueEdit_->setPlaceholderText(QStringLiteral("精确值 · 十进制或 0x"));
    }
  };
  connect(firstModeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [refreshValueHint](int) { refreshValueHint(); });
  connect(widthBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [refreshValueHint](int) { refreshValueHint(); });
  auto* ptrBtn = new QPushButton(QStringLiteral("指针扫描"), this);
  ptrBtn->setToolTip(QStringLiteral("D66/D71/D79/D85：深度 1–4（【ForgeLab】F-07 子集）"));
  connect(ptrBtn, &QPushButton::clicked, this, [this]() { emit pointerScanRequested(); });
  left->addWidget(ptrBtn);
  auto* aobBtn = new QPushButton(QStringLiteral("AOB 扫描"), this);
  aobBtn->setToolTip(
      QStringLiteral("D69/D89：【ForgeLab】F-28 薄子集；例 48 8B ?? C3；可限模块"));
  connect(aobBtn, &QPushButton::clicked, this, [this]() { emit aobScanRequested(); });
  left->addWidget(aobBtn);
  auto* strBtn = new QPushButton(QStringLiteral("字符串扫描"), this);
  strBtn->setToolTip(QStringLiteral("D73/D76/D78/D83/D84：通配；正则 ASCII/UTF-16"));
  connect(strBtn, &QPushButton::clicked, this, [this]() { emit stringScanRequested(); });
  left->addWidget(strBtn);
  auto* aaBtn = new QPushButton(QStringLiteral("AA（薄）"), this);
  aaBtn->setToolTip(QStringLiteral("D84/D86：【ForgeLab】F-10 子集 · alloc/dealloc/fill/db"));
  connect(aaBtn, &QPushButton::clicked, this, [this]() { emit thinAaRequested(); });
  left->addWidget(aaBtn);
  left->addStretch(1);

  auto* mid = new QVBoxLayout();
  mid->addWidget(new QLabel(QStringLiteral("结果"), this));
  resultsFilterEdit_ = new QLineEdit(this);
  resultsFilterEdit_->setPlaceholderText(QStringLiteral("过滤结果（D98 · F-04 子集 · 子串）"));
  resultsFilterEdit_->setClearButtonEnabled(true);
  connect(resultsFilterEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
    applyResultsFilter();
  });
  mid->addWidget(resultsFilterEdit_);
  results_ = new QListWidget(this);
  mid->addWidget(results_, 1);
  auto* copyResRow = new QHBoxLayout();
  auto* copyResBtn = new QPushButton(QStringLiteral("复制址"), this);
  copyResBtn->setToolTip(QStringLiteral("D103 ★B：复制选中结果行地址到剪贴板"));
  connect(copyResBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = results_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    quint64 val = 0;
    quint64 base = 0;
    qint64 off = 0;
    quint64 target = 0;
    if (parsePointerChainLine(item->text(), &base, &off, &target)) {
      emit copyAddressRequested(base);
      return;
    }
    if (!parseResultLine(item->text(), &addr, &val) || addr == 0) return;
    emit copyAddressRequested(addr);
  });
  auto* copyAllResBtn = new QPushButton(QStringLiteral("复制全部址"), this);
  copyAllResBtn->setToolTip(QStringLiteral("D108 ★B：【ForgeLab】F-04 子集 · 过滤后可见行全部址"));
  connect(copyAllResBtn, &QPushButton::clicked, this, [this]() {
    QStringList lines;
    const QString needle = resultsFilterEdit_ ? resultsFilterEdit_->text().trimmed() : QString();
    for (const QString& row : allResultRows_) {
      if (!needle.isEmpty() && !row.contains(needle, Qt::CaseInsensitive)) continue;
      quint64 addr = 0;
      quint64 val = 0;
      quint64 base = 0;
      qint64 off = 0;
      quint64 target = 0;
      if (parsePointerChainLine(row, &base, &off, &target) && base != 0) {
        lines.append(QStringLiteral("0x%1").arg(base, 0, 16));
        continue;
      }
      if (parseResultLine(row, &addr, &val) && addr != 0) {
        lines.append(QStringLiteral("0x%1").arg(addr, 0, 16));
      }
    }
    emit copyAllResultAddressesRequested(lines);
  });
  copyResRow->addWidget(copyResBtn);
  copyResRow->addWidget(copyAllResBtn);
  mid->addLayout(copyResRow);
  auto* addAllBtn = new QPushButton(QStringLiteral("全部入表"), this);
  addAllBtn->setToolTip(QStringLiteral("D109 ★B：【ForgeLab】F-04→F-05 · 过滤后可见行入表"));
  connect(addAllBtn, &QPushButton::clicked, this, [this]() {
    const QString needle = resultsFilterEdit_ ? resultsFilterEdit_->text().trimmed() : QString();
    QStringList matched;
    for (const QString& row : allResultRows_) {
      if (!needle.isEmpty() && !row.contains(needle, Qt::CaseInsensitive)) continue;
      matched.append(row);
    }
    if (matched.isEmpty()) return;
    if (matched.size() > 100) {
      if (QMessageBox::question(
              this, QStringLiteral("全部入表"),
              QStringLiteral("将加入 %1 行（>100）。继续？").arg(matched.size()),
              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
      }
    }
    for (const QString& text : matched) {
      quint64 base = 0;
      qint64 off = 0;
      quint64 target = 0;
      QVector<quint64> bases;
      QVector<qint64> offs;
      if (parsePointerChainDeep(text, &bases, &offs, &target) && bases.size() > 1) {
        emit addPointerChainDeepRequested(bases, offs, target);
        continue;
      }
      if (parsePointerChainLine(text, &base, &off, &target)) {
        emit addPointerChainRequested(base, off, target);
        continue;
      }
      quint64 addr = 0;
      quint64 val = 0;
      if (!parseResultLine(text, &addr, &val)) continue;
      int w = widthBox_ ? widthBox_->currentIndex() : 2;
      if (text.contains(QStringLiteral("[AOB]")) || text.contains(QStringLiteral("[STR]"))) w = 0;
      emit addResultToTableRequested(addr, val, w);
    }
  });
  mid->addWidget(addAllBtn);
  auto* resIoRow = new QHBoxLayout();
  auto* clearResBtn = new QPushButton(QStringLiteral("清空结果"), this);
  clearResBtn->setToolTip(QStringLiteral("D112 ★B：【ForgeLab】F-04 子集 · 清 hits+列表"));
  connect(clearResBtn, &QPushButton::clicked, this, [this]() { emit clearResultsRequested(); });
  auto* exportResBtn = new QPushButton(QStringLiteral("导出结果"), this);
  exportResBtn->setToolTip(QStringLiteral("D113 ★B：【ForgeLab】F-04 子集 · 过滤源 → txt"));
  connect(exportResBtn, &QPushButton::clicked, this, [this]() {
    emit exportResultsRequested(allResultRows_);
  });
  auto* resultStatsBtn = new QPushButton(QStringLiteral("结果统计"), this);
  resultStatsBtn->setToolTip(QStringLiteral("D136 ★B：【ForgeLab】F-04 子集 · 过滤源行数"));
  connect(resultStatsBtn, &QPushButton::clicked, this,
          [this]() { emit resultStatsRequested(allResultRows_.size()); });
  resIoRow->addWidget(clearResBtn);
  resIoRow->addWidget(exportResBtn);
  resIoRow->addWidget(resultStatsBtn);
  mid->addLayout(resIoRow);
  mid->addWidget(new QLabel(
      QStringLiteral("双击结果 → 入表（D69；指针行 D94 → 指针基+子项）"), this));

  auto* right = new QVBoxLayout();
  right->addWidget(new QLabel(QStringLiteral("地址表（D69/D77/D80/D81/D102 · 折叠·拖组·过滤）"), this));
  tableFilterEdit_ = new QLineEdit(this);
  tableFilterEdit_->setPlaceholderText(QStringLiteral("过滤地址表（D102 · F-05 子集 · 子串）"));
  tableFilterEdit_->setClearButtonEnabled(true);
  connect(tableFilterEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
    applyTableFilter();
  });
  right->addWidget(tableFilterEdit_);
  tableFrozenOnlyBox_ = new QCheckBox(QStringLiteral("仅冻"), this);
  tableFrozenOnlyBox_->setToolTip(QStringLiteral("D106 ★B：【ForgeLab】F-06 子集 · 只显示带[冻]行"));
  connect(tableFrozenOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenOnlyBox_);
  tableUnfrozenOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻"), this);
  tableUnfrozenOnlyBox_->setToolTip(QStringLiteral("D149 ★B：【ForgeLab】F-06 子集 · 只显示非[冻]行"));
  connect(tableUnfrozenOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenOnlyBox_);
  tableUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅无分组"), this);
  tableUngroupedOnlyBox_->setToolTip(QStringLiteral("D144 ★B：【ForgeLab】F-05 子集 · 只显示无 [g:] 行"));
  connect(tableUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUngroupedOnlyBox_);
  tableDescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注"), this);
  tableDescribedOnlyBox_->setToolTip(QStringLiteral("D146 ★B：【ForgeLab】F-05 子集 · 只显示含「…」备注行"));
  connect(tableDescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedOnlyBox_);
  tableUndescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注"), this);
  tableUndescribedOnlyBox_->setToolTip(QStringLiteral("D151 ★B：【ForgeLab】F-05 子集 · 只显示无「…」备注行"));
  connect(tableUndescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedOnlyBox_);
  tableGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅有分组"), this);
  tableGroupedOnlyBox_->setToolTip(QStringLiteral("D148 ★B：【ForgeLab】F-05 子集 · 只显示含 [g:] 行"));
  connect(tableGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableGroupedOnlyBox_);
  tablePtrOnlyBox_ = new QCheckBox(QStringLiteral("仅指针基"), this);
  tablePtrOnlyBox_->setToolTip(QStringLiteral("D158 ★B：【ForgeLab】F-07 子集 · 只显示含 [ptr] 行"));
  connect(tablePtrOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tablePtrOnlyBox_);
  tableNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无指针"), this);
  tableNonPointerOnlyBox_->setToolTip(QStringLiteral("D254 ★B：【ForgeLab】F-07 子集 · 只显示无 [ptr] 行"));
  connect(tableNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableNonPointerOnlyBox_);
  tableFrozenGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且有组"), this);
  tableFrozenGroupedOnlyBox_->setToolTip(
      QStringLiteral("D160 ★B：【ForgeLab】F-06∩F-05 · 只显示同时含 [冻] 与 [g:] 行"));
  connect(tableFrozenGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenGroupedOnlyBox_);
  tableFrozenDescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且有备注"), this);
  tableFrozenDescribedOnlyBox_->setToolTip(
      QStringLiteral("D162 ★B：【ForgeLab】F-06∩F-05 · 只显示同时含 [冻] 与「…」行"));
  connect(tableFrozenDescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenDescribedOnlyBox_);
  tableFrozenUndescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且无备注"), this);
  tableFrozenUndescribedOnlyBox_->setToolTip(
      QStringLiteral("D214 ★B：【ForgeLab】F-06∩F-05 · 只显示 冻∧¬desc 行"));
  connect(tableFrozenUndescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenUndescribedOnlyBox_);
  tableFrozenUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且无组"), this);
  tableFrozenUngroupedOnlyBox_->setToolTip(
      QStringLiteral("D216 ★B：【ForgeLab】F-06∩F-05 · 只显示 冻∧¬group 行"));
  connect(tableFrozenUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenUngroupedOnlyBox_);
  tableUnfrozenUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且无组"), this);
  tableUnfrozenUngroupedOnlyBox_->setToolTip(
      QStringLiteral("D217 ★B：【ForgeLab】F-06∩F-05 · 只显示 ¬冻∧¬group 行"));
  connect(tableUnfrozenUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenUngroupedOnlyBox_);
  tableUnfrozenGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且有组"), this);
  tableUnfrozenGroupedOnlyBox_->setToolTip(
      QStringLiteral("D164 ★B：【ForgeLab】F-06∩F-05 · 只显示无 [冻] 且含 [g:] 行"));
  connect(tableUnfrozenGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenGroupedOnlyBox_);
  tableUnfrozenDescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且有备注"), this);
  tableUnfrozenDescribedOnlyBox_->setToolTip(
      QStringLiteral("D165 ★B：【ForgeLab】F-06∩F-05 · 只显示无 [冻] 且含「…」行"));
  connect(tableUnfrozenDescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenDescribedOnlyBox_);
  tableUnfrozenUndescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且无备注"), this);
  tableUnfrozenUndescribedOnlyBox_->setToolTip(
      QStringLiteral("D215 ★B：【ForgeLab】F-06∩F-05 · 只显示 ¬冻∧¬desc 行"));
  connect(tableUnfrozenUndescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenUndescribedOnlyBox_);
  tableDescribedGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注且有组"), this);
  tableDescribedGroupedOnlyBox_->setToolTip(
      QStringLiteral("D218 ★B：【ForgeLab】F-05 · 只显示 desc∧group 行"));
  connect(tableDescribedGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedGroupedOnlyBox_);
  tableUndescribedGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注且有组"), this);
  tableUndescribedGroupedOnlyBox_->setToolTip(
      QStringLiteral("D219 ★B：【ForgeLab】F-05 · 只显示 ¬desc∧group 行"));
  connect(tableUndescribedGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedGroupedOnlyBox_);
  tableDescribedUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注且无组"), this);
  tableDescribedUngroupedOnlyBox_->setToolTip(
      QStringLiteral("D220 ★B：【ForgeLab】F-05 · 只显示 desc∧¬group 行"));
  connect(tableDescribedUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedUngroupedOnlyBox_);
  tableUndescribedUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注且无组"), this);
  tableUndescribedUngroupedOnlyBox_->setToolTip(
      QStringLiteral("D221 ★B：【ForgeLab】F-05 · 只显示 ¬desc∧¬group 行"));
  connect(tableUndescribedUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedUngroupedOnlyBox_);
  tableFrozenPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且有指针"), this);
  tableFrozenPointerOnlyBox_->setToolTip(
      QStringLiteral("D167 ★B：【ForgeLab】F-06∩F-07 · 只显示同时含 [冻] 与 [ptr] 行"));
  connect(tableFrozenPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenPointerOnlyBox_);
  tableUnfrozenPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且有指针"), this);
  tableUnfrozenPointerOnlyBox_->setToolTip(
      QStringLiteral("D169 ★B：【ForgeLab】F-06∩F-07 · 只显示无 [冻] 且含 [ptr] 行"));
  connect(tableUnfrozenPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenPointerOnlyBox_);
  tableUnfrozenNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且无指针"), this);
  tableUnfrozenNonPointerOnlyBox_->setToolTip(
      QStringLiteral("D197 ★B：【ForgeLab】F-06∩F-07 · 只显示 ¬冻∧¬ptr 行"));
  connect(tableUnfrozenNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenNonPointerOnlyBox_);
  tableFrozenNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且无指针"), this);
  tableFrozenNonPointerOnlyBox_->setToolTip(
      QStringLiteral("D198 ★B：【ForgeLab】F-06∩F-07 · 只显示 冻∧¬ptr 行"));
  connect(tableFrozenNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenNonPointerOnlyBox_);
  tableGroupedPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅有组且有指针"), this);
  tableGroupedPointerOnlyBox_->setToolTip(
      QStringLiteral("D171 ★B：【ForgeLab】F-05∩F-07 · 只显示同时含 [g:] 与 [ptr] 行"));
  connect(tableGroupedPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableGroupedPointerOnlyBox_);
  tableDescribedPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注且有指针"), this);
  tableDescribedPointerOnlyBox_->setToolTip(
      QStringLiteral("D173 ★B：【ForgeLab】F-05∩F-07 · 只显示同时含「…」与 [ptr] 行"));
  connect(tableDescribedPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedPointerOnlyBox_);
  tableUndescribedPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注且有指针"), this);
  tableUndescribedPointerOnlyBox_->setToolTip(
      QStringLiteral("D211 ★B：【ForgeLab】F-05∩F-07 · 只显示 ¬desc∧ptr 行"));
  connect(tableUndescribedPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedPointerOnlyBox_);
  tableUngroupedPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无组且有指针"), this);
  tableUngroupedPointerOnlyBox_->setToolTip(
      QStringLiteral("D175 ★B：【ForgeLab】F-05∩F-07 · 只显示无 [g:] 且含 [ptr] 行"));
  connect(tableUngroupedPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUngroupedPointerOnlyBox_);
  tableUngroupedNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无组且无指针"), this);
  tableUngroupedNonPointerOnlyBox_->setToolTip(
      QStringLiteral("D199 ★B：【ForgeLab】F-05∩F-07 · 只显示 ¬group∧¬ptr 行"));
  connect(tableUngroupedNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUngroupedNonPointerOnlyBox_);
  tableGroupedNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅有组且无指针"), this);
  tableGroupedNonPointerOnlyBox_->setToolTip(
      QStringLiteral("D200 ★B：【ForgeLab】F-05∩F-07 · 只显示 group∧¬ptr 行"));
  connect(tableGroupedNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableGroupedNonPointerOnlyBox_);
  tableDescribedNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注且无指针"), this);
  tableDescribedNonPointerOnlyBox_->setToolTip(
      QStringLiteral("D201 ★B：【ForgeLab】F-05∩F-07 · 只显示 desc∧¬ptr 行"));
  connect(tableDescribedNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedNonPointerOnlyBox_);
  tableUndescribedNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注且无指针"), this);
  tableUndescribedNonPointerOnlyBox_->setToolTip(
      QStringLiteral("D202 ★B：【ForgeLab】F-05∩F-07 · 只显示 ¬desc∧¬ptr 行"));
  connect(tableUndescribedNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedNonPointerOnlyBox_);
  addressTable_ = new QListWidget(this);
  addressTable_->setToolTip(
      QStringLiteral("单击组头折叠；拖行到组头改分组（D80/D81）"));
  addressTable_->setDragEnabled(true);
  addressTable_->setAcceptDrops(true);
  addressTable_->setDropIndicatorShown(true);
  addressTable_->setDefaultDropAction(Qt::CopyAction);
  addressTable_->setDragDropMode(QAbstractItemView::DragDrop);
  addressTable_->viewport()->installEventFilter(this);
  connect(addressTable_, &QListWidget::itemPressed, this, [this](QListWidgetItem* item) {
    dragSourceIndex_ = item ? item->data(Qt::UserRole).toInt() : -1;
  });
  connect(addressTable_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
    if (!item || item->data(Qt::UserRole).toInt() >= 0) return;
    const QString g = groupNameFromHeader(item->text());
    emit tableToggleGroupRequested(g);
  });
  right->addWidget(addressTable_, 1);
  tableValueEdit_ = new QLineEdit(this);
  tableValueEdit_->setPlaceholderText(QStringLiteral("新值 · 十进制或 0x（按行宽写）"));
  right->addWidget(tableValueEdit_);
  auto* tableBtns = new QHBoxLayout();
  tableWriteBtn_ = new QPushButton(QStringLiteral("改值写入"), this);
  auto* refreshBtn = new QPushButton(QStringLiteral("刷新值"), this);
  refreshBtn->setToolTip(QStringLiteral("D99 ★B：【ForgeLab】F-06 读回 · 按宽重读当前值"));
  connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit tableRefreshRequested(); });
  tableBtns->addWidget(refreshBtn);
  auto* dumpHereBtn = new QPushButton(QStringLiteral("Dump此址"), this);
  dumpHereBtn->setToolTip(QStringLiteral("D100 ★B：【ForgeLab】F-08 子集 · 附加即可读 hex"));
  connect(dumpHereBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tableDumpRequested(idx);
  });
  tableBtns->addWidget(dumpHereBtn);
  auto* copyTblBtn = new QPushButton(QStringLiteral("复制址"), this);
  copyTblBtn->setToolTip(QStringLiteral("D103 ★B：复制选中表行有效址到剪贴板"));
  connect(copyTblBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = addressTable_->currentItem();
    if (!item) return;
    QString t = item->text().trimmed().section(QLatin1Char(' '), 0, 0);
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
    bool ok = false;
    const quint64 addr = t.toULongLong(&ok, 16);
    if (!ok || addr == 0) return;
    emit copyAddressRequested(addr);
  });
  tableBtns->addWidget(copyTblBtn);
  tableFreezeBtn_ = new QPushButton(QStringLiteral("冻结/解冻"), this);
  tableRemoveBtn_ = new QPushButton(QStringLiteral("删除"), this);
  tableBtns->addWidget(tableWriteBtn_);
  tableBtns->addWidget(tableFreezeBtn_);
  tableBtns->addWidget(tableRemoveBtn_);
  auto* copyRowBtn = new QPushButton(QStringLiteral("复制表行"), this);
  copyRowBtn->setToolTip(QStringLiteral("D114 ★B：【ForgeLab】F-05 子集 · 选中显示行 → 剪贴板"));
  connect(copyRowBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = addressTable_->currentItem();
    if (!item) return;
    const int idx = item->data(Qt::UserRole).toInt();
    if (idx < 0) return;  // 组头跳过
    emit copyTableRowRequested(item->text());
  });
  auto* dupBtn = new QPushButton(QStringLiteral("再加入"), this);
  dupBtn->setToolTip(QStringLiteral("D115 ★B：【ForgeLab】F-05 子集 · 根行副本入表"));
  connect(dupBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tableDuplicateRequested(idx);
  });
  tableBtns->addWidget(copyRowBtn);
  tableBtns->addWidget(dupBtn);
  // D312 ★：地址表能力收进组菜单，避免横向铺满挤压
  auto* tableMenuRow = new QHBoxLayout();
  tableMenuRow->setContentsMargins(0, 0, 0, 0);
  tableMenuRow->setSpacing(4);
  auto makeTableMenu = [&](const QString& title) -> QMenu* {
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
    tableMenuRow->addWidget(tb);
    return menu;
  };
  QMenu* mTblFreeze = makeTableMenu(QStringLiteral("冻结 ▾"));
  QMenu* mTblGroup = makeTableMenu(QStringLiteral("分组/备注 ▾"));
  QMenu* mTblPtr = makeTableMenu(QStringLiteral("指针 ▾"));
  QMenu* mTblCopy = makeTableMenu(QStringLiteral("复制址/行 ▾"));
  QMenu* mTblExport = makeTableMenu(QStringLiteral("导出处/行 ▾"));
  QMenu* mTblStats = makeTableMenu(QStringLiteral("统计/批处理 ▾"));
  QMenu* mTblIo = makeTableMenu(QStringLiteral("表 I/O ▾"));
  tableMenuRow->addStretch(1);
  auto classifyTable = [&](const QString& t) -> QMenu* {
    if (t.contains(QStringLiteral("冻")) || t.contains(QStringLiteral("解冻")) ||
        t.contains(QStringLiteral("冻结")))
      return mTblFreeze;
    if (t.contains(QStringLiteral("指针"))) return mTblPtr;
    if (t.contains(QStringLiteral("统计")) || t.contains(QStringLiteral("清除")) ||
        t.contains(QStringLiteral("统一")) || t.contains(QStringLiteral("清空备注")) ||
        t.contains(QStringLiteral("清空")) || t.contains(QStringLiteral("删除")) ||
        t.contains(QStringLiteral("取反")) || t.contains(QStringLiteral("标指针")))
      return mTblStats;
    if (t.contains(QStringLiteral("分组")) || t.contains(QStringLiteral("备注")) ||
        t.contains(QStringLiteral("设备注")) || t.contains(QStringLiteral("粘贴分组")) ||
        t.contains(QStringLiteral("粘贴备注")) || t.contains(QStringLiteral("设分组")) ||
        t.contains(QStringLiteral("全折")) || t.contains(QStringLiteral("全展")))
      return mTblGroup;
    if (t.contains(QStringLiteral("保存表")) || t.contains(QStringLiteral("加载表")) ||
        t == QStringLiteral("导出表文本") || t.contains(QStringLiteral("粘贴址")))
      return mTblIo;
    if (t.startsWith(QStringLiteral("导出"))) return mTblExport;
    if (t.startsWith(QStringLiteral("复制"))) return mTblCopy;
    return mTblStats;
  };
  auto addTableMenuBtn = [&](QPushButton* btn) {
    if (!btn) return;
    btn->hide();
    QMenu* menu = classifyTable(btn->text());
    QAction* act = menu->addAction(btn->text());
    act->setToolTip(btn->toolTip());
    QObject::connect(act, &QAction::triggered, btn, &QPushButton::click);
  };

  right->addLayout(tableBtns);
  right->addLayout(tableMenuRow);
  auto* freezeAllRow = new QHBoxLayout();
  auto* freezeAllBtn = new QPushButton(QStringLiteral("全冻"), this);
  freezeAllBtn->setToolTip(QStringLiteral("D104 ★B：【ForgeLab】F-06 子集 · 全部冻结"));
  connect(freezeAllBtn, &QPushButton::clicked, this, [this]() { emit tableFreezeAllRequested(true); });
  auto* unfreezeAllBtn = new QPushButton(QStringLiteral("全解"), this);
  unfreezeAllBtn->setToolTip(QStringLiteral("D104 ★B：全部解冻"));
  connect(unfreezeAllBtn, &QPushButton::clicked, this,
          [this]() { emit tableFreezeAllRequested(false); });
  auto* invertFreezeBtn = new QPushButton(QStringLiteral("反转冻结"), this);
  invertFreezeBtn->setToolTip(QStringLiteral("D138 ★B：【ForgeLab】F-06 子集 · 全表冻↔解"));
  connect(invertFreezeBtn, &QPushButton::clicked, this,
          [this]() { emit tableInvertFreezeRequested(); });
  addTableMenuBtn(freezeAllBtn);
  addTableMenuBtn(unfreezeAllBtn);
  addTableMenuBtn(invertFreezeBtn);
  auto* clearTableBtn = new QPushButton(QStringLiteral("清空表"), this);
  clearTableBtn->setToolTip(QStringLiteral("D105 ★B：【ForgeLab】F-05 子集 · 确认后清空"));
  connect(clearTableBtn, &QPushButton::clicked, this, [this]() { emit tableClearRequested(); });
  addTableMenuBtn(clearTableBtn);
  auto* rmFrozenBtn = new QPushButton(QStringLiteral("删冻行"), this);
  rmFrozenBtn->setToolTip(QStringLiteral("D111 ★B：【ForgeLab】F-06 子集 · 确认后删全部 [冻]"));
  connect(rmFrozenBtn, &QPushButton::clicked, this, [this]() { emit tableRemoveFrozenRequested(); });
  addTableMenuBtn(rmFrozenBtn);
  auto* rmUnfrozenBtn = new QPushButton(QStringLiteral("删未冻行"), this);
  rmUnfrozenBtn->setToolTip(QStringLiteral("D116 ★B：【ForgeLab】F-06 子集 · 确认后删非冻（保留冻）"));
  connect(rmUnfrozenBtn, &QPushButton::clicked, this,
          [this]() { emit tableRemoveUnfrozenRequested(); });
  addTableMenuBtn(rmUnfrozenBtn);
  auto* exportFrozenBtn = new QPushButton(QStringLiteral("导出冻行"), this);
  exportFrozenBtn->setToolTip(QStringLiteral("D117 ★B：【ForgeLab】F-06 子集 · 仅 [冻] → txt"));
  connect(exportFrozenBtn, &QPushButton::clicked, this,
          [this]() { emit exportFrozenRowsRequested(); });
  addTableMenuBtn(exportFrozenBtn);
  auto* copyFrozenBtn = new QPushButton(QStringLiteral("复制冻址"), this);
  copyFrozenBtn->setToolTip(QStringLiteral("D119 ★B：【ForgeLab】F-06 子集 · 冻行有效址 → 剪贴板"));
  connect(copyFrozenBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenAddressesRequested(); });
  addTableMenuBtn(copyFrozenBtn);
  auto* exportUnfrozenBtn = new QPushButton(QStringLiteral("导出未冻行"), this);
  exportUnfrozenBtn->setToolTip(QStringLiteral("D124 ★B：【ForgeLab】F-06 子集 · 非 [冻] → txt"));
  connect(exportUnfrozenBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnfrozenRowsRequested(); });
  addTableMenuBtn(exportUnfrozenBtn);
  auto* copyUnfrozenBtn = new QPushButton(QStringLiteral("复制未冻址"), this);
  copyUnfrozenBtn->setToolTip(QStringLiteral("D125 ★B：【ForgeLab】F-06 子集 · 非冻有效址 → 剪贴板"));
  connect(copyUnfrozenBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenAddressesRequested(); });
  addTableMenuBtn(copyUnfrozenBtn);
  auto* copyAllTblAddrBtn = new QPushButton(QStringLiteral("复制全部表址"), this);
  copyAllTblAddrBtn->setToolTip(QStringLiteral("D126 ★B：【ForgeLab】F-05 子集 · 全部有效址 → 剪贴板"));
  connect(copyAllTblAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyAllTableAddressesRequested(); });
  addTableMenuBtn(copyAllTblAddrBtn);
  right->addLayout(freezeAllRow);
  auto* foldRow = new QHBoxLayout();
  auto* foldAllBtn = new QPushButton(QStringLiteral("全折"), this);
  foldAllBtn->setToolTip(QStringLiteral("D120 ★B：【ForgeLab】F-05 子集 · 全部折叠"));
  connect(foldAllBtn, &QPushButton::clicked, this, [this]() { emit tableFoldAllRequested(true); });
  auto* expandAllBtn = new QPushButton(QStringLiteral("全展"), this);
  expandAllBtn->setToolTip(QStringLiteral("D120 ★B：全部展开"));
  connect(expandAllBtn, &QPushButton::clicked, this, [this]() { emit tableFoldAllRequested(false); });
  addTableMenuBtn(foldAllBtn);
  addTableMenuBtn(expandAllBtn);
  auto* clearGroupsBtn = new QPushButton(QStringLiteral("清全部分组"), this);
  clearGroupsBtn->setToolTip(QStringLiteral("D121 ★B：【ForgeLab】F-05 子集 · 确认后清 group"));
  connect(clearGroupsBtn, &QPushButton::clicked, this,
          [this]() { emit tableClearGroupsRequested(); });
  addTableMenuBtn(clearGroupsBtn);
  auto* rmUngroupedBtn = new QPushButton(QStringLiteral("删无分组行"), this);
  rmUngroupedBtn->setToolTip(QStringLiteral("D139 ★B：【ForgeLab】F-05 子集 · 确认后删无 group 行"));
  connect(rmUngroupedBtn, &QPushButton::clicked, this,
          [this]() { emit tableRemoveUngroupedRequested(); });
  addTableMenuBtn(rmUngroupedBtn);
  auto* groupStatsBtn = new QPushButton(QStringLiteral("分组统计"), this);
  groupStatsBtn->setToolTip(QStringLiteral("D140 ★B：【ForgeLab】F-05 子集 · 有组/无组/组数"));
  connect(groupStatsBtn, &QPushButton::clicked, this, [this]() { emit groupStatsRequested(); });
  addTableMenuBtn(groupStatsBtn);
  auto* statsBtn = new QPushButton(QStringLiteral("表统计"), this);
  statsBtn->setToolTip(QStringLiteral("D122 ★B：【ForgeLab】F-05 子集 · 行数/冻数"));
  connect(statsBtn, &QPushButton::clicked, this, [this]() { emit tableStatsRequested(); });
  addTableMenuBtn(statsBtn);
  auto* descStatsBtn = new QPushButton(QStringLiteral("备注统计"), this);
  descStatsBtn->setToolTip(QStringLiteral("D137 ★B：【ForgeLab】F-05 子集 · 有备注/无备注计数"));
  connect(descStatsBtn, &QPushButton::clicked, this, [this]() { emit descriptionStatsRequested(); });
  addTableMenuBtn(descStatsBtn);
  right->addLayout(foldRow);
  auto* tableIo = new QHBoxLayout();
  auto* saveBtn = new QPushButton(QStringLiteral("保存表"), this);
  saveBtn->setToolTip(QStringLiteral("D71/D77：*.nltable.json 或 *.CT（CheatTable XML 子集）"));
  auto* loadBtn = new QPushButton(QStringLiteral("加载表"), this);
  connect(saveBtn, &QPushButton::clicked, this, [this]() { emit tableSaveRequested(); });
  connect(loadBtn, &QPushButton::clicked, this, [this]() { emit tableLoadRequested(); });
  auto* exportTblTxtBtn = new QPushButton(QStringLiteral("导出表文本"), this);
  exportTblTxtBtn->setToolTip(QStringLiteral("D107 ★B：【ForgeLab】F-26 旁路 · 显示行 → txt"));
  connect(exportTblTxtBtn, &QPushButton::clicked, this, [this]() { emit exportTableTextRequested(); });
  auto* exportDescBtn = new QPushButton(QStringLiteral("导出有备注行"), this);
  exportDescBtn->setToolTip(QStringLiteral("D128 ★B：【ForgeLab】F-05 子集 · 有 description → txt"));
  connect(exportDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportDescribedRowsRequested(); });
  auto* exportNoDescBtn = new QPushButton(QStringLiteral("导出无备注行"), this);
  exportNoDescBtn->setToolTip(QStringLiteral("D145 ★B：【ForgeLab】F-05 子集 · 无 description → txt"));
  connect(exportNoDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportUndescribedRowsRequested(); });
  auto* exportBothMarkBtn = new QPushButton(QStringLiteral("导出有组有备注行"), this);
  exportBothMarkBtn->setToolTip(QStringLiteral("D147 ★B：【ForgeLab】F-05 子集 · group∩desc → txt"));
  connect(exportBothMarkBtn, &QPushButton::clicked, this,
          [this]() { emit exportGroupedDescribedRowsRequested(); });
  auto* exportGroupNoDescBtn = new QPushButton(QStringLiteral("导出有组无备注行"), this);
  exportGroupNoDescBtn->setToolTip(QStringLiteral("D150 ★B：【ForgeLab】F-05 子集 · group∩¬desc → txt"));
  connect(exportGroupNoDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportGroupedUndescribedRowsRequested(); });
  auto* exportUngroupDescBtn = new QPushButton(QStringLiteral("导出无组有备注行"), this);
  exportUngroupDescBtn->setToolTip(QStringLiteral("D152 ★B：【ForgeLab】F-05 子集 · ¬group∩desc → txt"));
  connect(exportUngroupDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportUngroupedDescribedRowsRequested(); });
  auto* exportUngroupNoDescBtn = new QPushButton(QStringLiteral("导出无组无备注行"), this);
  exportUngroupNoDescBtn->setToolTip(QStringLiteral("D153 ★B：【ForgeLab】F-05 子集 · ¬group∩¬desc → txt"));
  connect(exportUngroupNoDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportUngroupedUndescribedRowsRequested(); });
  auto* exportGroupPtrBtn = new QPushButton(QStringLiteral("导出有组且有指针行"), this);
  exportGroupPtrBtn->setToolTip(QStringLiteral("D176 ★B：【ForgeLab】F-05∩F-07 · group∧ptr → txt"));
  connect(exportGroupPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportGroupedPointerRowsRequested(); });
  auto* exportUngroupPtrBtn = new QPushButton(QStringLiteral("导出无组且有指针行"), this);
  exportUngroupPtrBtn->setToolTip(QStringLiteral("D177 ★B：【ForgeLab】F-05∩F-07 · ¬group∧ptr → txt"));
  connect(exportUngroupPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportUngroupedPointerRowsRequested(); });
  auto* exportDescPtrBtn = new QPushButton(QStringLiteral("导出有备注且有指针行"), this);
  exportDescPtrBtn->setToolTip(QStringLiteral("D178 ★B：【ForgeLab】F-05∩F-07 · desc∧ptr → txt"));
  connect(exportDescPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportDescribedPointerRowsRequested(); });
  auto* exportNoDescPtrBtn = new QPushButton(QStringLiteral("导出无备注且有指针行"), this);
  exportNoDescPtrBtn->setToolTip(QStringLiteral("D213 ★B：【ForgeLab】F-05∩F-07 · ¬desc∧ptr → txt"));
  connect(exportNoDescPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportUndescribedPointerRowsRequested(); });
  auto* exportFrozenPtrBtn = new QPushButton(QStringLiteral("导出冻且有指针行"), this);
  exportFrozenPtrBtn->setToolTip(QStringLiteral("D179 ★B：【ForgeLab】F-06∩F-07 · 冻∧ptr → txt"));
  connect(exportFrozenPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportFrozenPointerRowsRequested(); });
  auto* exportUnfrozenPtrBtn = new QPushButton(QStringLiteral("导出未冻且有指针行"), this);
  exportUnfrozenPtrBtn->setToolTip(QStringLiteral("D180 ★B：【ForgeLab】F-06∩F-07 · ¬冻∧ptr → txt"));
  connect(exportUnfrozenPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnfrozenPointerRowsRequested(); });
  auto* exportUnfrozenNoPtrBtn = new QPushButton(QStringLiteral("导出未冻且无指针行"), this);
  exportUnfrozenNoPtrBtn->setToolTip(QStringLiteral("D193 ★B：【ForgeLab】F-06∩F-07 · ¬冻∧¬ptr → txt"));
  connect(exportUnfrozenNoPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnfrozenNonPointerRowsRequested(); });
  auto* exportFrozenNoPtrBtn = new QPushButton(QStringLiteral("导出冻且无指针行"), this);
  exportFrozenNoPtrBtn->setToolTip(QStringLiteral("D194 ★B：【ForgeLab】F-06∩F-07 · 冻∧¬ptr → txt"));
  connect(exportFrozenNoPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportFrozenNonPointerRowsRequested(); });
  auto* exportDescNoPtrBtn = new QPushButton(QStringLiteral("导出有备注且无指针行"), this);
  exportDescNoPtrBtn->setToolTip(QStringLiteral("D203 ★B：【ForgeLab】F-05∩F-07 · desc∧¬ptr → txt"));
  connect(exportDescNoPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportDescribedNonPointerRowsRequested(); });
  auto* exportNoDescNoPtrBtn = new QPushButton(QStringLiteral("导出无备注且无指针行"), this);
  exportNoDescNoPtrBtn->setToolTip(QStringLiteral("D204 ★B：【ForgeLab】F-05∩F-07 · ¬desc∧¬ptr → txt"));
  connect(exportNoDescNoPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportUndescribedNonPointerRowsRequested(); });
  auto* exportUngroupNoPtrBtn = new QPushButton(QStringLiteral("导出无组且无指针行"), this);
  exportUngroupNoPtrBtn->setToolTip(QStringLiteral("D207 ★B：【ForgeLab】F-05∩F-07 · ¬group∧¬ptr → txt"));
  connect(exportUngroupNoPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportUngroupedNonPointerRowsRequested(); });
  auto* exportGroupNoPtrBtn = new QPushButton(QStringLiteral("导出有组且无指针行"), this);
  exportGroupNoPtrBtn->setToolTip(QStringLiteral("D208 ★B：【ForgeLab】F-05∩F-07 · group∧¬ptr → txt"));
  connect(exportGroupNoPtrBtn, &QPushButton::clicked, this,
          [this]() { emit exportGroupedNonPointerRowsRequested(); });
  auto* exportFrozenGroupBtn = new QPushButton(QStringLiteral("导出冻且有组行"), this);
  exportFrozenGroupBtn->setToolTip(QStringLiteral("D181 ★B：【ForgeLab】F-06∩F-05 · 冻∧group → txt"));
  connect(exportFrozenGroupBtn, &QPushButton::clicked, this,
          [this]() { emit exportFrozenGroupedRowsRequested(); });
  auto* exportFrozenDescBtn = new QPushButton(QStringLiteral("导出冻且有备注行"), this);
  exportFrozenDescBtn->setToolTip(QStringLiteral("D182 ★B：【ForgeLab】F-06∩F-05 · 冻∧desc → txt"));
  connect(exportFrozenDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportFrozenDescribedRowsRequested(); });
  auto* exportUnfrozenGroupBtn = new QPushButton(QStringLiteral("导出未冻且有组行"), this);
  exportUnfrozenGroupBtn->setToolTip(QStringLiteral("D183 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧group → txt"));
  connect(exportUnfrozenGroupBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnfrozenGroupedRowsRequested(); });
  auto* exportUnfrozenDescBtn = new QPushButton(QStringLiteral("导出未冻且有备注行"), this);
  exportUnfrozenDescBtn->setToolTip(QStringLiteral("D184 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧desc → txt"));
  connect(exportUnfrozenDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnfrozenDescribedRowsRequested(); });
  auto* exportUnfrozenUngroupBtn = new QPushButton(QStringLiteral("导出未冻且无组行"), this);
  exportUnfrozenUngroupBtn->setToolTip(QStringLiteral("D185 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧¬group → txt"));
  connect(exportUnfrozenUngroupBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnfrozenUngroupedRowsRequested(); });
  auto* exportFrozenUngroupBtn = new QPushButton(QStringLiteral("导出冻且无组行"), this);
  exportFrozenUngroupBtn->setToolTip(QStringLiteral("D186 ★B：【ForgeLab】F-06∩F-05 · 冻∧¬group → txt"));
  connect(exportFrozenUngroupBtn, &QPushButton::clicked, this,
          [this]() { emit exportFrozenUngroupedRowsRequested(); });
  auto* exportUnfrozenNoDescBtn = new QPushButton(QStringLiteral("导出未冻且无备注行"), this);
  exportUnfrozenNoDescBtn->setToolTip(QStringLiteral("D187 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧¬desc → txt"));
  connect(exportUnfrozenNoDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnfrozenUndescribedRowsRequested(); });
  auto* exportFrozenNoDescBtn = new QPushButton(QStringLiteral("导出冻且无备注行"), this);
  exportFrozenNoDescBtn->setToolTip(QStringLiteral("D188 ★B：【ForgeLab】F-06∩F-05 · 冻∧¬desc → txt"));
  connect(exportFrozenNoDescBtn, &QPushButton::clicked, this,
          [this]() { emit exportFrozenUndescribedRowsRequested(); });
  auto* exportGroupedBtn = new QPushButton(QStringLiteral("导出有分组行"), this);
  exportGroupedBtn->setToolTip(QStringLiteral("D129 ★B：【ForgeLab】F-05 子集 · 有 group → txt"));
  connect(exportGroupedBtn, &QPushButton::clicked, this,
          [this]() { emit exportGroupedRowsRequested(); });
  auto* exportUngroupedBtn = new QPushButton(QStringLiteral("导出无分组行"), this);
  exportUngroupedBtn->setToolTip(QStringLiteral("D131 ★B：【ForgeLab】F-05 子集 · 无 group → txt"));
  connect(exportUngroupedBtn, &QPushButton::clicked, this,
          [this]() { emit exportUngroupedRowsRequested(); });
  addTableMenuBtn(saveBtn);
  addTableMenuBtn(loadBtn);
  addTableMenuBtn(exportTblTxtBtn);
  addTableMenuBtn(exportDescBtn);
  addTableMenuBtn(exportNoDescBtn);
  addTableMenuBtn(exportBothMarkBtn);
  addTableMenuBtn(exportGroupNoDescBtn);
  addTableMenuBtn(exportUngroupDescBtn);
  addTableMenuBtn(exportUngroupNoDescBtn);
  addTableMenuBtn(exportGroupPtrBtn);
  addTableMenuBtn(exportUngroupPtrBtn);
  addTableMenuBtn(exportDescPtrBtn);
  addTableMenuBtn(exportNoDescPtrBtn);
  addTableMenuBtn(exportFrozenPtrBtn);
  addTableMenuBtn(exportUnfrozenPtrBtn);
  addTableMenuBtn(exportUnfrozenNoPtrBtn);
  addTableMenuBtn(exportFrozenNoPtrBtn);
  addTableMenuBtn(exportDescNoPtrBtn);
  addTableMenuBtn(exportNoDescNoPtrBtn);
  addTableMenuBtn(exportUngroupNoPtrBtn);
  addTableMenuBtn(exportGroupNoPtrBtn);
  addTableMenuBtn(exportFrozenGroupBtn);
  addTableMenuBtn(exportFrozenDescBtn);
  addTableMenuBtn(exportUnfrozenGroupBtn);
  addTableMenuBtn(exportUnfrozenDescBtn);
  addTableMenuBtn(exportUnfrozenUngroupBtn);
  addTableMenuBtn(exportFrozenUngroupBtn);
  addTableMenuBtn(exportUnfrozenNoDescBtn);
  addTableMenuBtn(exportFrozenNoDescBtn);
  addTableMenuBtn(exportGroupedBtn);
  addTableMenuBtn(exportUngroupedBtn);
  right->addLayout(tableIo);
  auto* pasteAddrBtn = new QPushButton(QStringLiteral("粘贴址入表"), this);
  pasteAddrBtn->setToolTip(QStringLiteral("D110 ★B：【ForgeLab】F-05 子集 · 剪贴板多行 0x → 表"));
  connect(pasteAddrBtn, &QPushButton::clicked, this, [this]() { emit pasteAddressesRequested(); });
  right->addWidget(pasteAddrBtn);
  auto* groupRow = new QHBoxLayout();
  auto* groupBtn = new QPushButton(QStringLiteral("设分组"), this);
  groupBtn->setToolTip(QStringLiteral("D73/D77：设分组名；表按组缩进树显"));
  connect(groupBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    bool ok = false;
    const QString g = QInputDialog::getText(this, QStringLiteral("设分组"),
                                            QStringLiteral("分组名（空=清除）"), QLineEdit::Normal,
                                            QString(), &ok);
    if (!ok) return;
    emit tableGroupRequested(idx, g);
  });
  auto* pasteGroupBtn = new QPushButton(QStringLiteral("粘贴分组"), this);
  pasteGroupBtn->setToolTip(QStringLiteral("D127 ★B：【ForgeLab】F-05 子集 · 剪贴板 → 选中行分组"));
  connect(pasteGroupBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit pasteGroupRequested(idx);
  });
  auto* copyGroupsBtn = new QPushButton(QStringLiteral("复制分组名"), this);
  copyGroupsBtn->setToolTip(QStringLiteral("D130 ★B：【ForgeLab】F-05 子集 · 去重分组名 → 剪贴板"));
  connect(copyGroupsBtn, &QPushButton::clicked, this, [this]() { emit copyGroupNamesRequested(); });
  auto* copyGroupedAddrBtn = new QPushButton(QStringLiteral("复制有分组址"), this);
  copyGroupedAddrBtn->setToolTip(QStringLiteral("D133 ★B：【ForgeLab】F-05 子集 · 有 group 有效址 → 剪贴板"));
  connect(copyGroupedAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedAddressesRequested(); });
  auto* copyUngroupedAddrBtn = new QPushButton(QStringLiteral("复制无分组址"), this);
  copyUngroupedAddrBtn->setToolTip(QStringLiteral("D141 ★B：【ForgeLab】F-05 子集 · 无 group 有效址 → 剪贴板"));
  connect(copyUngroupedAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedAddressesRequested(); });
  auto* copyBothMarkBtn = new QPushButton(QStringLiteral("复制有组有备注址"), this);
  copyBothMarkBtn->setToolTip(QStringLiteral("D142 ★B：【ForgeLab】F-05 子集 · group∩desc 有效址 → 剪贴板"));
  connect(copyBothMarkBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedDescribedAddressesRequested(); });
  auto* copyGroupNoDescBtn = new QPushButton(QStringLiteral("复制有组无备注址"), this);
  copyGroupNoDescBtn->setToolTip(QStringLiteral("D154 ★B：【ForgeLab】F-05 子集 · group∩¬desc 有效址 → 剪贴板"));
  connect(copyGroupNoDescBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedUndescribedAddressesRequested(); });
  auto* copyUngroupDescAddrBtn = new QPushButton(QStringLiteral("复制无组有备注址"), this);
  copyUngroupDescAddrBtn->setToolTip(QStringLiteral("D155 ★B：【ForgeLab】F-05 子集 · ¬group∩desc 有效址 → 剪贴板"));
  connect(copyUngroupDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedDescribedAddressesRequested(); });
  auto* copyUngroupNoDescAddrBtn = new QPushButton(QStringLiteral("复制无组无备注址"), this);
  copyUngroupNoDescAddrBtn->setToolTip(QStringLiteral("D156 ★B：【ForgeLab】F-05 子集 · ¬group∩¬desc 有效址 → 剪贴板"));
  connect(copyUngroupNoDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedUndescribedAddressesRequested(); });
  auto* copyUngroupNoDescRowsBtn = new QPushButton(QStringLiteral("复制无备注且无组行"), this);
  copyUngroupNoDescRowsBtn->setToolTip(QStringLiteral("D222 ★B：【ForgeLab】F-05 · ¬desc∧¬group 显示行 → 剪贴板"));
  connect(copyUngroupNoDescRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedUndescribedRowsRequested(); });
  auto* copyUngroupDescRowsBtn = new QPushButton(QStringLiteral("复制有备注且无组行"), this);
  copyUngroupDescRowsBtn->setToolTip(QStringLiteral("D223 ★B：【ForgeLab】F-05 · desc∧¬group 显示行 → 剪贴板"));
  connect(copyUngroupDescRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedDescribedRowsRequested(); });
  auto* copyGroupNoDescRowsBtn = new QPushButton(QStringLiteral("复制无备注且有组行"), this);
  copyGroupNoDescRowsBtn->setToolTip(QStringLiteral("D224 ★B：【ForgeLab】F-05 · ¬desc∧group 显示行 → 剪贴板"));
  connect(copyGroupNoDescRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedUndescribedRowsRequested(); });
  auto* copyGroupDescRowsBtn = new QPushButton(QStringLiteral("复制有备注且有组行"), this);
  copyGroupDescRowsBtn->setToolTip(QStringLiteral("D225 ★B：【ForgeLab】F-05 · desc∧group 显示行 → 剪贴板"));
  connect(copyGroupDescRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedDescribedRowsRequested(); });
  auto* copyFrozenNoDescRowsBtn = new QPushButton(QStringLiteral("复制冻且无备注行"), this);
  copyFrozenNoDescRowsBtn->setToolTip(QStringLiteral("D226 ★B：【ForgeLab】F-06∩F-05 · 冻∧¬desc 显示行 → 剪贴板"));
  connect(copyFrozenNoDescRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenUndescribedRowsRequested(); });
  auto* copyUnfrozenNoDescRowsBtn = new QPushButton(QStringLiteral("复制未冻且无备注行"), this);
  copyUnfrozenNoDescRowsBtn->setToolTip(QStringLiteral("D227 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧¬desc 显示行 → 剪贴板"));
  connect(copyUnfrozenNoDescRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenUndescribedRowsRequested(); });
  auto* copyFrozenDescRowsBtn = new QPushButton(QStringLiteral("复制冻且有备注行"), this);
  copyFrozenDescRowsBtn->setToolTip(QStringLiteral("D228 ★B：【ForgeLab】F-06∩F-05 · 冻∧desc 显示行 → 剪贴板"));
  connect(copyFrozenDescRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenDescribedRowsRequested(); });
  auto* copyUnfrozenDescRowsBtn = new QPushButton(QStringLiteral("复制未冻且有备注行"), this);
  copyUnfrozenDescRowsBtn->setToolTip(QStringLiteral("D229 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧desc 显示行 → 剪贴板"));
  connect(copyUnfrozenDescRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenDescribedRowsRequested(); });
  auto* copyFrozenGroupRowsBtn = new QPushButton(QStringLiteral("复制冻且有组行"), this);
  copyFrozenGroupRowsBtn->setToolTip(QStringLiteral("D230 ★B：【ForgeLab】F-06∩F-05 · 冻∧group 显示行 → 剪贴板"));
  connect(copyFrozenGroupRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenGroupedRowsRequested(); });
  auto* copyUnfrozenGroupRowsBtn = new QPushButton(QStringLiteral("复制未冻且有组行"), this);
  copyUnfrozenGroupRowsBtn->setToolTip(QStringLiteral("D231 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧group 显示行 → 剪贴板"));
  connect(copyUnfrozenGroupRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenGroupedRowsRequested(); });
  auto* copyFrozenUngroupRowsBtn = new QPushButton(QStringLiteral("复制冻且无组行"), this);
  copyFrozenUngroupRowsBtn->setToolTip(QStringLiteral("D232 ★B：【ForgeLab】F-06∩F-05 · 冻∧¬group 显示行 → 剪贴板"));
  connect(copyFrozenUngroupRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenUngroupedRowsRequested(); });
  auto* copyUnfrozenUngroupRowsBtn = new QPushButton(QStringLiteral("复制未冻且无组行"), this);
  copyUnfrozenUngroupRowsBtn->setToolTip(QStringLiteral("D233 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧¬group 显示行 → 剪贴板"));
  connect(copyUnfrozenUngroupRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenUngroupedRowsRequested(); });
  auto* copyFrozenPtrRowsBtn = new QPushButton(QStringLiteral("复制冻且有指针行"), this);
  copyFrozenPtrRowsBtn->setToolTip(QStringLiteral("D234 ★B：【ForgeLab】F-06∩F-07 · 冻∧ptr 显示行 → 剪贴板"));
  connect(copyFrozenPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenPointerRowsRequested(); });
  auto* copyUnfrozenPtrRowsBtn = new QPushButton(QStringLiteral("复制未冻且有指针行"), this);
  copyUnfrozenPtrRowsBtn->setToolTip(QStringLiteral("D235 ★B：【ForgeLab】F-06∩F-07 · ¬冻∧ptr 显示行 → 剪贴板"));
  connect(copyUnfrozenPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenPointerRowsRequested(); });
  auto* copyGroupPtrRowsBtn = new QPushButton(QStringLiteral("复制有组且有指针行"), this);
  copyGroupPtrRowsBtn->setToolTip(QStringLiteral("D236 ★B：【ForgeLab】F-05∩F-07 · group∧ptr 显示行 → 剪贴板"));
  connect(copyGroupPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedPointerRowsRequested(); });
  auto* copyUngroupPtrRowsBtn = new QPushButton(QStringLiteral("复制无组且有指针行"), this);
  copyUngroupPtrRowsBtn->setToolTip(QStringLiteral("D237 ★B：【ForgeLab】F-05∩F-07 · ¬group∧ptr 显示行 → 剪贴板"));
  connect(copyUngroupPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedPointerRowsRequested(); });
  auto* copyDescPtrRowsBtn = new QPushButton(QStringLiteral("复制有备注且有指针行"), this);
  copyDescPtrRowsBtn->setToolTip(QStringLiteral("D238 ★B：【ForgeLab】F-05∩F-07 · desc∧ptr 显示行 → 剪贴板"));
  connect(copyDescPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyDescribedPointerRowsRequested(); });
  auto* copyNoDescPtrRowsBtn = new QPushButton(QStringLiteral("复制无备注且有指针行"), this);
  copyNoDescPtrRowsBtn->setToolTip(QStringLiteral("D239 ★B：【ForgeLab】F-05∩F-07 · ¬desc∧ptr 显示行 → 剪贴板"));
  connect(copyNoDescPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUndescribedPointerRowsRequested(); });
  auto* copyFrozenNoPtrRowsBtn = new QPushButton(QStringLiteral("复制冻且无指针行"), this);
  copyFrozenNoPtrRowsBtn->setToolTip(QStringLiteral("D240 ★B：【ForgeLab】F-06∩F-07 · 冻∧¬ptr 显示行 → 剪贴板"));
  connect(copyFrozenNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenNonPointerRowsRequested(); });
  auto* copyUnfrozenNoPtrRowsBtn = new QPushButton(QStringLiteral("复制未冻且无指针行"), this);
  copyUnfrozenNoPtrRowsBtn->setToolTip(QStringLiteral("D241 ★B：【ForgeLab】F-06∩F-07 · ¬冻∧¬ptr 显示行 → 剪贴板"));
  connect(copyUnfrozenNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenNonPointerRowsRequested(); });
  auto* copyGroupNoPtrRowsBtn = new QPushButton(QStringLiteral("复制有组且无指针行"), this);
  copyGroupNoPtrRowsBtn->setToolTip(QStringLiteral("D242 ★B：【ForgeLab】F-05∩F-07 · group∧¬ptr 显示行 → 剪贴板"));
  connect(copyGroupNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedNonPointerRowsRequested(); });
  auto* copyUngroupNoPtrRowsBtn = new QPushButton(QStringLiteral("复制无组且无指针行"), this);
  copyUngroupNoPtrRowsBtn->setToolTip(QStringLiteral("D243 ★B：【ForgeLab】F-05∩F-07 · ¬group∧¬ptr 显示行 → 剪贴板"));
  connect(copyUngroupNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedNonPointerRowsRequested(); });
  auto* copyDescNoPtrRowsBtn = new QPushButton(QStringLiteral("复制有备注且无指针行"), this);
  copyDescNoPtrRowsBtn->setToolTip(QStringLiteral("D244 ★B：【ForgeLab】F-05∩F-07 · desc∧¬ptr 显示行 → 剪贴板"));
  connect(copyDescNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyDescribedNonPointerRowsRequested(); });
  auto* copyNoDescNoPtrRowsBtn = new QPushButton(QStringLiteral("复制无备注且无指针行"), this);
  copyNoDescNoPtrRowsBtn->setToolTip(QStringLiteral("D245 ★B：【ForgeLab】F-05∩F-07 · ¬desc∧¬ptr 显示行 → 剪贴板"));
  connect(copyNoDescNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyUndescribedNonPointerRowsRequested(); });
  auto* copyNoPtrRowsBtn = new QPushButton(QStringLiteral("复制无指针行"), this);
  copyNoPtrRowsBtn->setToolTip(QStringLiteral("D246 ★B：【ForgeLab】F-07 · ¬ptr 显示行 → 剪贴板"));
  connect(copyNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyNonPointerRowsRequested(); });
  auto* copyPtrRowsBtn = new QPushButton(QStringLiteral("复制有指针行"), this);
  copyPtrRowsBtn->setToolTip(QStringLiteral("D247 ★B：【ForgeLab】F-07 · ptr 显示行 → 剪贴板"));
  connect(copyPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit copyPointerRowsRequested(); });
  auto* exportNoPtrRowsBtn = new QPushButton(QStringLiteral("导出无指针行"), this);
  exportNoPtrRowsBtn->setToolTip(QStringLiteral("D248 ★B：【ForgeLab】F-07 · ¬ptr 显示行 → txt"));
  connect(exportNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit exportNonPointerRowsRequested(); });
  auto* exportPtrRowsBtn = new QPushButton(QStringLiteral("导出有指针行"), this);
  exportPtrRowsBtn->setToolTip(QStringLiteral("D249 ★B：【ForgeLab】F-07 · ptr 显示行 → txt"));
  connect(exportPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit exportPointerRowsRequested(); });
  auto* exportPtrAddrBtn = new QPushButton(QStringLiteral("导出有指针址"), this);
  exportPtrAddrBtn->setToolTip(QStringLiteral("D250 ★B：【ForgeLab】F-07 · ptr 有效址 → txt"));
  connect(exportPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportPointerAddressesRequested(); });
  auto* copyPtrAddrBtn = new QPushButton(QStringLiteral("复制有指针址"), this);
  copyPtrAddrBtn->setToolTip(QStringLiteral("D251 ★B：【ForgeLab】F-07 · ptr 有效址 → 剪贴板"));
  connect(copyPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyPointerAddressesRequested(); });
  auto* exportNoPtrAddrBtn = new QPushButton(QStringLiteral("导出无指针址"), this);
  exportNoPtrAddrBtn->setToolTip(QStringLiteral("D252 ★B：【ForgeLab】F-07 · ¬ptr 有效址 → txt"));
  connect(exportNoPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportNonPointerAddressesRequested(); });
  auto* copyNoPtrAddrBtn = new QPushButton(QStringLiteral("复制无指针址"), this);
  copyNoPtrAddrBtn->setToolTip(QStringLiteral("D253 ★B：【ForgeLab】F-07 · ¬ptr 有效址 → 剪贴板"));
  connect(copyNoPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyNonPointerAddressesRequested(); });
  auto* rmPtrRowsBtn = new QPushButton(QStringLiteral("删除有指针行"), this);
  rmPtrRowsBtn->setToolTip(QStringLiteral("D255 ★B：【ForgeLab】F-07 · 确认后删 pointerBase 行"));
  connect(rmPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit tableRemovePointerRequested(); });
  auto* rmNoPtrRowsBtn = new QPushButton(QStringLiteral("删除无指针行"), this);
  rmNoPtrRowsBtn->setToolTip(QStringLiteral("D256 ★B：【ForgeLab】F-07 · 确认后删 ¬pointerBase 行"));
  connect(rmNoPtrRowsBtn, &QPushButton::clicked, this,
          [this]() { emit tableRemoveNonPointerRequested(); });
  auto* clearPtrMarksBtn = new QPushButton(QStringLiteral("清除指针标记"), this);
  clearPtrMarksBtn->setToolTip(QStringLiteral("D257 ★B：【ForgeLab】F-07 · 全表 pointerBase OFF（保留行）"));
  connect(clearPtrMarksBtn, &QPushButton::clicked, this,
          [this]() { emit clearAllPointerMarksRequested(); });
  auto* setAllPtrBtn = new QPushButton(QStringLiteral("全部标指针"), this);
  setAllPtrBtn->setToolTip(QStringLiteral("D258 ★B：【ForgeLab】F-07 · 根行 pointerBase ON"));
  connect(setAllPtrBtn, &QPushButton::clicked, this,
          [this]() { emit setAllPointerMarksRequested(); });
  auto* clearAllPtrBtn = new QPushButton(QStringLiteral("全部取消指针"), this);
  clearAllPtrBtn->setToolTip(QStringLiteral("D259 ★B：【ForgeLab】F-07 · 根行 pointerBase OFF"));
  connect(clearAllPtrBtn, &QPushButton::clicked, this,
          [this]() { emit clearAllPointerMarksOffRequested(); });
  auto* ptrStatsBtn = new QPushButton(QStringLiteral("指针统计"), this);
  ptrStatsBtn->setToolTip(QStringLiteral("D260 ★B：【ForgeLab】F-07 · ptr/¬ptr 行数 → 日志"));
  connect(ptrStatsBtn, &QPushButton::clicked, this,
          [this]() { emit pointerStatsRequested(); });
  auto* exportAllAddrBtn = new QPushButton(QStringLiteral("导出全部有效址"), this);
  exportAllAddrBtn->setToolTip(QStringLiteral("D261 ★B：【ForgeLab】F-07 · 全表有效址 → txt"));
  connect(exportAllAddrBtn, &QPushButton::clicked, this,
          [this]() { emit exportAllTableAddressesRequested(); });
  auto* freezePtrBtn = new QPushButton(QStringLiteral("冻全部有指针"), this);
  freezePtrBtn->setToolTip(QStringLiteral("D262 ★B：【ForgeLab】F-07∩F-06 · pointerBase → 冻"));
  connect(freezePtrBtn, &QPushButton::clicked, this,
          [this]() { emit freezeAllPointerRequested(); });
  auto* unfreezePtrBtn = new QPushButton(QStringLiteral("解冻全部有指针"), this);
  unfreezePtrBtn->setToolTip(QStringLiteral("D263 ★B：【ForgeLab】F-07∩F-06 · pointerBase → 解冻"));
  connect(unfreezePtrBtn, &QPushButton::clicked, this,
          [this]() { emit unfreezeAllPointerRequested(); });
  auto* freezeNoPtrBtn = new QPushButton(QStringLiteral("冻全部无指针"), this);
  freezeNoPtrBtn->setToolTip(QStringLiteral("D264 ★B：【ForgeLab】F-07∩F-06 · ¬pointerBase → 冻"));
  connect(freezeNoPtrBtn, &QPushButton::clicked, this,
          [this]() { emit freezeAllNonPointerRequested(); });
  auto* unfreezeNoPtrBtn = new QPushButton(QStringLiteral("解冻全部无指针"), this);
  unfreezeNoPtrBtn->setToolTip(QStringLiteral("D265 ★B：【ForgeLab】F-07∩F-06 · ¬pointerBase → 解冻"));
  connect(unfreezeNoPtrBtn, &QPushButton::clicked, this,
          [this]() { emit unfreezeAllNonPointerRequested(); });
  auto* invertPtrBtn = new QPushButton(QStringLiteral("指针标记取反"), this);
  invertPtrBtn->setToolTip(QStringLiteral("D266 ★B：【ForgeLab】F-07 · 根行 pointerBase 翻转"));
  connect(invertPtrBtn, &QPushButton::clicked, this,
          [this]() { emit invertAllPointerMarksRequested(); });

  auto* clearPtrDescBtn = new QPushButton(QStringLiteral("清除有指针备注"), this);
  clearPtrDescBtn->setToolTip(QStringLiteral("D267 ★B：ptr 备注清空"));
  connect(clearPtrDescBtn, &QPushButton::clicked, this, [this]() { emit clearPointerDescriptionsRequested(); });
  auto* clearNoPtrDescBtn = new QPushButton(QStringLiteral("清除无指针备注"), this);
  clearNoPtrDescBtn->setToolTip(QStringLiteral("D268 ★B：¬ptr 备注清空"));
  connect(clearNoPtrDescBtn, &QPushButton::clicked, this, [this]() { emit clearNonPointerDescriptionsRequested(); });
  auto* clearPtrGroupBtn = new QPushButton(QStringLiteral("清除有指针分组"), this);
  clearPtrGroupBtn->setToolTip(QStringLiteral("D269 ★B：ptr 分组清空"));
  connect(clearPtrGroupBtn, &QPushButton::clicked, this, [this]() { emit clearPointerGroupsRequested(); });
  auto* clearNoPtrGroupBtn = new QPushButton(QStringLiteral("清除无指针分组"), this);
  clearNoPtrGroupBtn->setToolTip(QStringLiteral("D270 ★B：¬ptr 分组清空"));
  connect(clearNoPtrGroupBtn, &QPushButton::clicked, this, [this]() { emit clearNonPointerGroupsRequested(); });
  auto* ptrDescStatsBtn = new QPushButton(QStringLiteral("有指针备注统计"), this);
  ptrDescStatsBtn->setToolTip(QStringLiteral("D271 ★B：ptr 备注统计"));
  connect(ptrDescStatsBtn, &QPushButton::clicked, this, [this]() { emit pointerDescriptionStatsRequested(); });
  auto* noptrDescStatsBtn = new QPushButton(QStringLiteral("无指针备注统计"), this);
  noptrDescStatsBtn->setToolTip(QStringLiteral("D272 ★B：¬ptr 备注统计"));
  connect(noptrDescStatsBtn, &QPushButton::clicked, this, [this]() { emit nonPointerDescriptionStatsRequested(); });
  auto* ptrGroupStatsBtn = new QPushButton(QStringLiteral("有指针分组统计"), this);
  ptrGroupStatsBtn->setToolTip(QStringLiteral("D273 ★B：ptr 分组统计"));
  connect(ptrGroupStatsBtn, &QPushButton::clicked, this, [this]() { emit pointerGroupStatsRequested(); });
  auto* noptrGroupStatsBtn = new QPushButton(QStringLiteral("无指针分组统计"), this);
  noptrGroupStatsBtn->setToolTip(QStringLiteral("D274 ★B：¬ptr 分组统计"));
  connect(noptrGroupStatsBtn, &QPushButton::clicked, this, [this]() { emit nonPointerGroupStatsRequested(); });
  auto* freezeDescPtrBtn = new QPushButton(QStringLiteral("冻有备注有指针"), this);
  freezeDescPtrBtn->setToolTip(QStringLiteral("D275 ★B：ptr∧desc 冻"));
  connect(freezeDescPtrBtn, &QPushButton::clicked, this, [this]() { emit freezeDescribedPointerRequested(); });
  auto* unfreezeDescPtrBtn = new QPushButton(QStringLiteral("解冻有备注有指针"), this);
  unfreezeDescPtrBtn->setToolTip(QStringLiteral("D276 ★B：ptr∧desc 解冻"));
  connect(unfreezeDescPtrBtn, &QPushButton::clicked, this, [this]() { emit unfreezeDescribedPointerRequested(); });
  auto* freezeNoDescNoPtrBtn = new QPushButton(QStringLiteral("冻无备注无指针"), this);
  freezeNoDescNoPtrBtn->setToolTip(QStringLiteral("D277 ★B：¬ptr∧¬desc 冻"));
  connect(freezeNoDescNoPtrBtn, &QPushButton::clicked, this, [this]() { emit freezeUndescribedNonPointerRequested(); });
  auto* unfreezeNoDescNoPtrBtn = new QPushButton(QStringLiteral("解冻无备注无指针"), this);
  unfreezeNoDescNoPtrBtn->setToolTip(QStringLiteral("D278 ★B：¬ptr∧¬desc 解冻"));
  connect(unfreezeNoDescNoPtrBtn, &QPushButton::clicked, this, [this]() { emit unfreezeUndescribedNonPointerRequested(); });
  auto* freezeGroupPtrBtn = new QPushButton(QStringLiteral("冻有组有指针"), this);
  freezeGroupPtrBtn->setToolTip(QStringLiteral("D279 ★B：ptr∧group 冻"));
  connect(freezeGroupPtrBtn, &QPushButton::clicked, this, [this]() { emit freezeGroupedPointerRequested(); });
  auto* unfreezeGroupPtrBtn = new QPushButton(QStringLiteral("解冻有组有指针"), this);
  unfreezeGroupPtrBtn->setToolTip(QStringLiteral("D280 ★B：ptr∧group 解冻"));
  connect(unfreezeGroupPtrBtn, &QPushButton::clicked, this, [this]() { emit unfreezeGroupedPointerRequested(); });
  auto* freezeUngroupNoPtrBtn = new QPushButton(QStringLiteral("冻无组无指针"), this);
  freezeUngroupNoPtrBtn->setToolTip(QStringLiteral("D281 ★B：¬ptr∧¬group 冻"));
  connect(freezeUngroupNoPtrBtn, &QPushButton::clicked, this, [this]() { emit freezeUngroupedNonPointerRequested(); });
  auto* unfreezeUngroupNoPtrBtn = new QPushButton(QStringLiteral("解冻无组无指针"), this);
  unfreezeUngroupNoPtrBtn->setToolTip(QStringLiteral("D282 ★B：¬ptr∧¬group 解冻"));
  connect(unfreezeUngroupNoPtrBtn, &QPushButton::clicked, this, [this]() { emit unfreezeUngroupedNonPointerRequested(); });
  auto* setPtrDescBtn = new QPushButton(QStringLiteral("有指针统一备注"), this);
  setPtrDescBtn->setToolTip(QStringLiteral("D283 ★B：ptr 备注=ptr"));
  connect(setPtrDescBtn, &QPushButton::clicked, this, [this]() { emit setAllPointerDescriptionPtrRequested(); });
  auto* clearNoptrDescAllBtn = new QPushButton(QStringLiteral("无指针清空备注"), this);
  clearNoptrDescAllBtn->setToolTip(QStringLiteral("D284 ★B：¬ptr 备注清空"));
  connect(clearNoptrDescAllBtn, &QPushButton::clicked, this, [this]() { emit clearAllNonPointerDescriptionsRequested(); });
  auto* exportPtrDescAddrBtn = new QPushButton(QStringLiteral("导出有指针有备注址"), this);
  exportPtrDescAddrBtn->setToolTip(QStringLiteral("D285 ★B：ptr∧desc 址→txt"));
  connect(exportPtrDescAddrBtn, &QPushButton::clicked, this, [this]() { emit exportDescribedPointerAddressesRequested(); });
  auto* exportNoptrNodescAddrBtn = new QPushButton(QStringLiteral("导出无指针无备注址"), this);
  exportNoptrNodescAddrBtn->setToolTip(QStringLiteral("D286 ★B：¬ptr∧¬desc 址→txt"));
  connect(exportNoptrNodescAddrBtn, &QPushButton::clicked, this, [this]() { emit exportUndescribedNonPointerAddressesRequested(); });
  auto* exportFrozenDescAddrBtn372 = new QPushButton(QStringLiteral("导出冻且有备注址"), this);
  exportFrozenDescAddrBtn372->setToolTip(QStringLiteral("D372 ★B"));
  connect(exportFrozenDescAddrBtn372, &QPushButton::clicked, this, [this]() { emit exportFrozenDescribedAddressesOnlyRequested(); });
  addTableMenuBtn(exportFrozenDescAddrBtn372);
  auto* exportUnfrozenNodescAddrBtn373 = new QPushButton(QStringLiteral("导出未冻无备注址"), this);
  exportUnfrozenNodescAddrBtn373->setToolTip(QStringLiteral("D373 ★B"));
  connect(exportUnfrozenNodescAddrBtn373, &QPushButton::clicked, this, [this]() { emit exportUnfrozenUndescribedAddressesOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenNodescAddrBtn373);
  auto* copyFrozenDescAddrBtn374 = new QPushButton(QStringLiteral("复制冻且有备注址"), this);
  copyFrozenDescAddrBtn374->setToolTip(QStringLiteral("D374 ★B"));
  connect(copyFrozenDescAddrBtn374, &QPushButton::clicked, this, [this]() { emit copyFrozenDescribedAddressesOnlyRequested(); });
  addTableMenuBtn(copyFrozenDescAddrBtn374);
  auto* copyUnfrozenNodescAddrBtn375 = new QPushButton(QStringLiteral("复制未冻无备注址"), this);
  copyUnfrozenNodescAddrBtn375->setToolTip(QStringLiteral("D375 ★B"));
  connect(copyUnfrozenNodescAddrBtn375, &QPushButton::clicked, this, [this]() { emit copyUnfrozenUndescribedAddressesOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenNodescAddrBtn375);
  auto* freezeAllNodescBtn376 = new QPushButton(QStringLiteral("冻全部无备注"), this);
  freezeAllNodescBtn376->setToolTip(QStringLiteral("D376 ★B"));
  connect(freezeAllNodescBtn376, &QPushButton::clicked, this, [this]() { emit freezeAllUndescribedRequested(); });
  addTableMenuBtn(freezeAllNodescBtn376);
  auto* unfreezeAllNodescBtn377 = new QPushButton(QStringLiteral("解冻全部无备注"), this);
  unfreezeAllNodescBtn377->setToolTip(QStringLiteral("D377 ★B"));
  connect(unfreezeAllNodescBtn377, &QPushButton::clicked, this, [this]() { emit unfreezeAllUndescribedRequested(); });
  addTableMenuBtn(unfreezeAllNodescBtn377);
  auto* exportFrozenGroupRowsBtn378 = new QPushButton(QStringLiteral("导出冻且有组行"), this);
  exportFrozenGroupRowsBtn378->setToolTip(QStringLiteral("D378 ★B"));
  connect(exportFrozenGroupRowsBtn378, &QPushButton::clicked, this, [this]() { emit exportFrozenGroupedRowsOnlyRequested(); });
  addTableMenuBtn(exportFrozenGroupRowsBtn378);
  auto* exportUnfrozenGroupRowsBtn379 = new QPushButton(QStringLiteral("导出未冻有组行"), this);
  exportUnfrozenGroupRowsBtn379->setToolTip(QStringLiteral("D379 ★B"));
  connect(exportUnfrozenGroupRowsBtn379, &QPushButton::clicked, this, [this]() { emit exportUnfrozenGroupedRowsOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenGroupRowsBtn379);
  auto* copyFrozenUngroupRowsBtn380 = new QPushButton(QStringLiteral("复制冻且无组行"), this);
  copyFrozenUngroupRowsBtn380->setToolTip(QStringLiteral("D380 ★B"));
  connect(copyFrozenUngroupRowsBtn380, &QPushButton::clicked, this, [this]() { emit copyFrozenUngroupedRowsOnlyRequested(); });
  addTableMenuBtn(copyFrozenUngroupRowsBtn380);
  auto* copyUnfrozenUngroupRowsBtn381 = new QPushButton(QStringLiteral("复制未冻无组行"), this);
  copyUnfrozenUngroupRowsBtn381->setToolTip(QStringLiteral("D381 ★B"));
  connect(copyUnfrozenUngroupRowsBtn381, &QPushButton::clicked, this, [this]() { emit copyUnfrozenUngroupedRowsOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenUngroupRowsBtn381);
  auto* rmFrozenPtrBtn382 = new QPushButton(QStringLiteral("删除冻且有指针"), this);
  rmFrozenPtrBtn382->setToolTip(QStringLiteral("D382 ★B"));
  connect(rmFrozenPtrBtn382, &QPushButton::clicked, this, [this]() { emit removeFrozenPointerRequested(); });
  addTableMenuBtn(rmFrozenPtrBtn382);
  auto* rmUnfrozenNoptrBtn383 = new QPushButton(QStringLiteral("删除未冻无指针"), this);
  rmUnfrozenNoptrBtn383->setToolTip(QStringLiteral("D383 ★B"));
  connect(rmUnfrozenNoptrBtn383, &QPushButton::clicked, this, [this]() { emit removeUnfrozenNonPointerRequested(); });
  addTableMenuBtn(rmUnfrozenNoptrBtn383);
  auto* rmGroupDescBtn384 = new QPushButton(QStringLiteral("删除有组有备注"), this);
  rmGroupDescBtn384->setToolTip(QStringLiteral("D384 ★B"));
  connect(rmGroupDescBtn384, &QPushButton::clicked, this, [this]() { emit removeGroupedDescribedRequested(); });
  addTableMenuBtn(rmGroupDescBtn384);
  auto* rmUngroupNodescBtn385 = new QPushButton(QStringLiteral("删除无组无备注"), this);
  rmUngroupNodescBtn385->setToolTip(QStringLiteral("D385 ★B"));
  connect(rmUngroupNodescBtn385, &QPushButton::clicked, this, [this]() { emit removeUngroupedUndescribedRequested(); });
  addTableMenuBtn(rmUngroupNodescBtn385);
  auto* setGroupDescGdescBtn386 = new QPushButton(QStringLiteral("有组统一备注"), this);
  setGroupDescGdescBtn386->setToolTip(QStringLiteral("D386 ★B"));
  connect(setGroupDescGdescBtn386, &QPushButton::clicked, this, [this]() { emit setGroupedDescriptionGdescRequested(); });
  addTableMenuBtn(setGroupDescGdescBtn386);
  auto* setUngroupDescUgdescBtn387 = new QPushButton(QStringLiteral("无组统一备注"), this);
  setUngroupDescUgdescBtn387->setToolTip(QStringLiteral("D387 ★B"));
  connect(setUngroupDescUgdescBtn387, &QPushButton::clicked, this, [this]() { emit setUngroupedDescriptionUgdescRequested(); });
  addTableMenuBtn(setUngroupDescUgdescBtn387);
  auto* setDescGroupDgrpBtn388 = new QPushButton(QStringLiteral("有备注统一分组"), this);
  setDescGroupDgrpBtn388->setToolTip(QStringLiteral("D388 ★B"));
  connect(setDescGroupDgrpBtn388, &QPushButton::clicked, this, [this]() { emit setDescribedGroupDgrpRequested(); });
  addTableMenuBtn(setDescGroupDgrpBtn388);
  auto* setNodescGroupNdgrpBtn389 = new QPushButton(QStringLiteral("无备注统一分组"), this);
  setNodescGroupNdgrpBtn389->setToolTip(QStringLiteral("D389 ★B"));
  connect(setNodescGroupNdgrpBtn389, &QPushButton::clicked, this, [this]() { emit setUndescribedGroupNdgrpRequested(); });
  addTableMenuBtn(setNodescGroupNdgrpBtn389);
  auto* exportFrozenPtrAddrBtn390 = new QPushButton(QStringLiteral("导出冻且有指针址"), this);
  exportFrozenPtrAddrBtn390->setToolTip(QStringLiteral("D390 ★B"));
  connect(exportFrozenPtrAddrBtn390, &QPushButton::clicked, this, [this]() { emit exportFrozenPointerAddressesOnly2Requested(); });
  addTableMenuBtn(exportFrozenPtrAddrBtn390);
  auto* exportUnfrozenNoptrAddrBtn391 = new QPushButton(QStringLiteral("导出未冻无指针址"), this);
  exportUnfrozenNoptrAddrBtn391->setToolTip(QStringLiteral("D391 ★B"));
  connect(exportUnfrozenNoptrAddrBtn391, &QPushButton::clicked, this, [this]() { emit exportUnfrozenNonPointerAddressesOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenNoptrAddrBtn391);
  auto* copyFrozenUngroupAddrBtn392 = new QPushButton(QStringLiteral("复制冻且无组址"), this);
  copyFrozenUngroupAddrBtn392->setToolTip(QStringLiteral("D392 ★B"));
  connect(copyFrozenUngroupAddrBtn392, &QPushButton::clicked, this, [this]() { emit copyFrozenUngroupedAddressesOnly2Requested(); });
  addTableMenuBtn(copyFrozenUngroupAddrBtn392);
  auto* copyUnfrozenGroupAddrBtn393 = new QPushButton(QStringLiteral("复制未冻有组址"), this);
  copyUnfrozenGroupAddrBtn393->setToolTip(QStringLiteral("D393 ★B"));
  connect(copyUnfrozenGroupAddrBtn393, &QPushButton::clicked, this, [this]() { emit copyUnfrozenGroupedAddressesOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenGroupAddrBtn393);
  auto* filterFrozenGroupBtn394 = new QPushButton(QStringLiteral("仅冻且有组"), this);
  filterFrozenGroupBtn394->setToolTip(QStringLiteral("D394 ★B"));
  connect(filterFrozenGroupBtn394, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenGroupBtn394);
  auto* filterUnfrozenGroupBtn395 = new QPushButton(QStringLiteral("仅未冻有组"), this);
  filterUnfrozenGroupBtn395->setToolTip(QStringLiteral("D395 ★B"));
  connect(filterUnfrozenGroupBtn395, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUnfrozenGroupBtn395);
  auto* filterFrozenDescBtn396 = new QPushButton(QStringLiteral("仅冻且有备注"), this);
  filterFrozenDescBtn396->setToolTip(QStringLiteral("D396 ★B"));
  connect(filterFrozenDescBtn396, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenDescBtn396);
  auto* filterUnfrozenNodescBtn397 = new QPushButton(QStringLiteral("仅未冻无备注"), this);
  filterUnfrozenNodescBtn397->setToolTip(QStringLiteral("D397 ★B"));
  connect(filterUnfrozenNodescBtn397, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUnfrozenNodescBtn397);
  auto* filterFrozenPtrBtn398 = new QPushButton(QStringLiteral("仅冻且有指针"), this);
  filterFrozenPtrBtn398->setToolTip(QStringLiteral("D398 ★B"));
  connect(filterFrozenPtrBtn398, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenPtrBtn398);
  auto* filterUnfrozenPtrBtn399 = new QPushButton(QStringLiteral("仅未冻有指针"), this);
  filterUnfrozenPtrBtn399->setToolTip(QStringLiteral("D399 ★B"));
  connect(filterUnfrozenPtrBtn399, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUnfrozenPtrBtn399);
  auto* filterFrozenNoptrBtn400 = new QPushButton(QStringLiteral("仅冻且无指针"), this);
  filterFrozenNoptrBtn400->setToolTip(QStringLiteral("D400 ★B"));
  connect(filterFrozenNoptrBtn400, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenNoptrBtn400);
  auto* filterUnfrozenNoptrBtn401 = new QPushButton(QStringLiteral("仅未冻无指针"), this);
  filterUnfrozenNoptrBtn401->setToolTip(QStringLiteral("D401 ★B"));
  connect(filterUnfrozenNoptrBtn401, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUnfrozenNoptrBtn401);
  auto* rmFrozenDescBtn402 = new QPushButton(QStringLiteral("删除冻且有备注"), this);
  rmFrozenDescBtn402->setToolTip(QStringLiteral("D402 ★B"));
  connect(rmFrozenDescBtn402, &QPushButton::clicked, this, [this]() { emit removeFrozenDescribedRequested(); });
  addTableMenuBtn(rmFrozenDescBtn402);
  auto* rmUnfrozenNodescBtn403 = new QPushButton(QStringLiteral("删除未冻无备注"), this);
  rmUnfrozenNodescBtn403->setToolTip(QStringLiteral("D403 ★B"));
  connect(rmUnfrozenNodescBtn403, &QPushButton::clicked, this, [this]() { emit removeUnfrozenUndescribedRequested(); });
  addTableMenuBtn(rmUnfrozenNodescBtn403);
  auto* rmFrozenGroupBtn404 = new QPushButton(QStringLiteral("删除冻且有组"), this);
  rmFrozenGroupBtn404->setToolTip(QStringLiteral("D404 ★B"));
  connect(rmFrozenGroupBtn404, &QPushButton::clicked, this, [this]() { emit removeFrozenGroupedRequested(); });
  addTableMenuBtn(rmFrozenGroupBtn404);
  auto* rmUnfrozenUngroupBtn405 = new QPushButton(QStringLiteral("删除未冻无组"), this);
  rmUnfrozenUngroupBtn405->setToolTip(QStringLiteral("D405 ★B"));
  connect(rmUnfrozenUngroupBtn405, &QPushButton::clicked, this, [this]() { emit removeUnfrozenUngroupedRequested(); });
  addTableMenuBtn(rmUnfrozenUngroupBtn405);
  auto* rmPtrDescBtn406 = new QPushButton(QStringLiteral("删除有指针有备注"), this);
  rmPtrDescBtn406->setToolTip(QStringLiteral("D406 ★B"));
  connect(rmPtrDescBtn406, &QPushButton::clicked, this, [this]() { emit removePointerDescribedRequested(); });
  addTableMenuBtn(rmPtrDescBtn406);
  auto* rmNoptrNodescBtn407 = new QPushButton(QStringLiteral("删除无指针无备注"), this);
  rmNoptrNodescBtn407->setToolTip(QStringLiteral("D407 ★B"));
  connect(rmNoptrNodescBtn407, &QPushButton::clicked, this, [this]() { emit removeNonPointerUndescribedRequested(); });
  addTableMenuBtn(rmNoptrNodescBtn407);
  auto* setFrozenDescFdescBtn408 = new QPushButton(QStringLiteral("冻行统一备注"), this);
  setFrozenDescFdescBtn408->setToolTip(QStringLiteral("D408 ★B"));
  connect(setFrozenDescFdescBtn408, &QPushButton::clicked, this, [this]() { emit setFrozenDescriptionFdescRequested(); });
  addTableMenuBtn(setFrozenDescFdescBtn408);
  auto* setUnfrozenDescUfdescBtn409 = new QPushButton(QStringLiteral("未冻统一备注"), this);
  setUnfrozenDescUfdescBtn409->setToolTip(QStringLiteral("D409 ★B"));
  connect(setUnfrozenDescUfdescBtn409, &QPushButton::clicked, this, [this]() { emit setUnfrozenDescriptionUfdescRequested(); });
  addTableMenuBtn(setUnfrozenDescUfdescBtn409);
  auto* setFrozenGroupFgrpBtn410 = new QPushButton(QStringLiteral("冻行统一分组"), this);
  setFrozenGroupFgrpBtn410->setToolTip(QStringLiteral("D410 ★B"));
  connect(setFrozenGroupFgrpBtn410, &QPushButton::clicked, this, [this]() { emit setFrozenGroupFgrpRequested(); });
  addTableMenuBtn(setFrozenGroupFgrpBtn410);
  auto* setUnfrozenGroupUfgrpBtn411 = new QPushButton(QStringLiteral("未冻统一分组"), this);
  setUnfrozenGroupUfgrpBtn411->setToolTip(QStringLiteral("D411 ★B"));
  connect(setUnfrozenGroupUfgrpBtn411, &QPushButton::clicked, this, [this]() { emit setUnfrozenGroupUfgrpRequested(); });
  addTableMenuBtn(setUnfrozenGroupUfgrpBtn411);
  auto* clearFrozenDescBtn412 = new QPushButton(QStringLiteral("清空冻行备注"), this);
  clearFrozenDescBtn412->setToolTip(QStringLiteral("D412 ★B"));
  connect(clearFrozenDescBtn412, &QPushButton::clicked, this, [this]() { emit clearFrozenDescriptionsRequested(); });
  addTableMenuBtn(clearFrozenDescBtn412);
  auto* clearUnfrozenGroupBtn413 = new QPushButton(QStringLiteral("清空未冻分组"), this);
  clearUnfrozenGroupBtn413->setToolTip(QStringLiteral("D413 ★B"));
  connect(clearUnfrozenGroupBtn413, &QPushButton::clicked, this, [this]() { emit clearUnfrozenGroupsRequested(); });
  addTableMenuBtn(clearUnfrozenGroupBtn413);
  auto* rmPtrGroupBtn414 = new QPushButton(QStringLiteral("删除有指针有组"), this);
  rmPtrGroupBtn414->setToolTip(QStringLiteral("D414 ★B"));
  connect(rmPtrGroupBtn414, &QPushButton::clicked, this, [this]() { emit removePointerGroupedRequested(); });
  addTableMenuBtn(rmPtrGroupBtn414);
  auto* rmNoptrUngroupBtn415 = new QPushButton(QStringLiteral("删除无指针无组"), this);
  rmNoptrUngroupBtn415->setToolTip(QStringLiteral("D415 ★B"));
  connect(rmNoptrUngroupBtn415, &QPushButton::clicked, this, [this]() { emit removeNonPointerUngroupedRequested(); });
  addTableMenuBtn(rmNoptrUngroupBtn415);
  auto* exportFrozenDescRowsBtn416 = new QPushButton(QStringLiteral("导出冻且有备注行Ⅱ"), this);
  exportFrozenDescRowsBtn416->setToolTip(QStringLiteral("D416 ★B"));
  connect(exportFrozenDescRowsBtn416, &QPushButton::clicked, this, [this]() { emit exportFrozenDescribedRowsOnly2Requested(); });
  addTableMenuBtn(exportFrozenDescRowsBtn416);
  auto* copyUnfrozenNodescRowsBtn417 = new QPushButton(QStringLiteral("复制未冻无备注行"), this);
  copyUnfrozenNodescRowsBtn417->setToolTip(QStringLiteral("D417 ★B"));
  connect(copyUnfrozenNodescRowsBtn417, &QPushButton::clicked, this, [this]() { emit copyUnfrozenUndescribedRowsOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenNodescRowsBtn417);
  auto* exportFrozenGroupAddrBtn418 = new QPushButton(QStringLiteral("导出冻且有组址"), this);
  exportFrozenGroupAddrBtn418->setToolTip(QStringLiteral("D418 ★B"));
  connect(exportFrozenGroupAddrBtn418, &QPushButton::clicked, this, [this]() { emit exportFrozenGroupedAddressesOnly2Requested(); });
  addTableMenuBtn(exportFrozenGroupAddrBtn418);
  auto* copyUnfrozenUngroupAddrBtn419 = new QPushButton(QStringLiteral("复制未冻无组址"), this);
  copyUnfrozenUngroupAddrBtn419->setToolTip(QStringLiteral("D419 ★B"));
  connect(copyUnfrozenUngroupAddrBtn419, &QPushButton::clicked, this, [this]() { emit copyUnfrozenUngroupedAddressesOnly2Requested(); });
  addTableMenuBtn(copyUnfrozenUngroupAddrBtn419);
  auto* setNoptrDescNpdescBtn420 = new QPushButton(QStringLiteral("无指针统一备注"), this);
  setNoptrDescNpdescBtn420->setToolTip(QStringLiteral("D420 ★B"));
  connect(setNoptrDescNpdescBtn420, &QPushButton::clicked, this, [this]() { emit setNonPointerDescriptionNpdescRequested(); });
  addTableMenuBtn(setNoptrDescNpdescBtn420);
  auto* setPtrGroupPg2Btn421 = new QPushButton(QStringLiteral("有指针统一分组Ⅱ"), this);
  setPtrGroupPg2Btn421->setToolTip(QStringLiteral("D421 ★B"));
  connect(setPtrGroupPg2Btn421, &QPushButton::clicked, this, [this]() { emit setPointerGroupPg2Requested(); });
  addTableMenuBtn(setPtrGroupPg2Btn421);
  auto* freezeGroupDescBtn422 = new QPushButton(QStringLiteral("冻全部有组有备注"), this);
  freezeGroupDescBtn422->setToolTip(QStringLiteral("D422 ★B"));
  connect(freezeGroupDescBtn422, &QPushButton::clicked, this, [this]() { emit freezeAllGroupedDescribedRequested(); });
  addTableMenuBtn(freezeGroupDescBtn422);
  auto* unfreezeUngroupNodescBtn423 = new QPushButton(QStringLiteral("解冻全部无组无备注"), this);
  unfreezeUngroupNodescBtn423->setToolTip(QStringLiteral("D423 ★B"));
  connect(unfreezeUngroupNodescBtn423, &QPushButton::clicked, this, [this]() { emit unfreezeAllUngroupedUndescribedRequested(); });
  addTableMenuBtn(unfreezeUngroupNodescBtn423);
  auto* filterFrozenDescBtn424 = new QPushButton(QStringLiteral("仅冻且有备注Ⅱ"), this);
  filterFrozenDescBtn424->setToolTip(QStringLiteral("D424 ★B"));
  connect(filterFrozenDescBtn424, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenDescBtn424);
  auto* filterUnfrozenNodescBtn425 = new QPushButton(QStringLiteral("仅未冻无备注Ⅱ"), this);
  filterUnfrozenNodescBtn425->setToolTip(QStringLiteral("D425 ★B"));
  connect(filterUnfrozenNodescBtn425, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUnfrozenNodescBtn425);
  auto* filterFrozenGroupBtn426 = new QPushButton(QStringLiteral("仅冻且有组Ⅱ"), this);
  filterFrozenGroupBtn426->setToolTip(QStringLiteral("D426 ★B"));
  connect(filterFrozenGroupBtn426, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenGroupBtn426);
  auto* filterUnfrozenUngroupBtn427 = new QPushButton(QStringLiteral("仅未冻无组Ⅱ"), this);
  filterUnfrozenUngroupBtn427->setToolTip(QStringLiteral("D427 ★B"));
  connect(filterUnfrozenUngroupBtn427, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUnfrozenUngroupBtn427);
  auto* filterDescPtrBtn428 = new QPushButton(QStringLiteral("仅有备注有指针Ⅱ"), this);
  filterDescPtrBtn428->setToolTip(QStringLiteral("D428 ★B"));
  connect(filterDescPtrBtn428, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterDescPtrBtn428);
  auto* filterNodescNoptrBtn429 = new QPushButton(QStringLiteral("仅无备注无指针Ⅱ"), this);
  filterNodescNoptrBtn429->setToolTip(QStringLiteral("D429 ★B"));
  connect(filterNodescNoptrBtn429, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterNodescNoptrBtn429);
  auto* filterGroupPtrBtn430 = new QPushButton(QStringLiteral("仅有组有指针Ⅱ"), this);
  filterGroupPtrBtn430->setToolTip(QStringLiteral("D430 ★B"));
  connect(filterGroupPtrBtn430, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterGroupPtrBtn430);
  auto* filterUngroupNoptrBtn431 = new QPushButton(QStringLiteral("仅无组无指针Ⅱ"), this);
  filterUngroupNoptrBtn431->setToolTip(QStringLiteral("D431 ★B"));
  connect(filterUngroupNoptrBtn431, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUngroupNoptrBtn431);
  auto* setFgdescBtn432 = new QPushButton(QStringLiteral("冻且有组统一备注"), this);
  setFgdescBtn432->setToolTip(QStringLiteral("D432 ★B"));
  connect(setFgdescBtn432, &QPushButton::clicked, this, [this]() { emit setFrozenGroupedDescriptionFgdescRequested(); });
  addTableMenuBtn(setFgdescBtn432);
  auto* setUfugdescBtn433 = new QPushButton(QStringLiteral("未冻无组统一备注"), this);
  setUfugdescBtn433->setToolTip(QStringLiteral("D433 ★B"));
  connect(setUfugdescBtn433, &QPushButton::clicked, this, [this]() { emit setUnfrozenUngroupedDescriptionUfugdescRequested(); });
  addTableMenuBtn(setUfugdescBtn433);
  auto* setFddgrpBtn434 = new QPushButton(QStringLiteral("冻且有备注统一分组"), this);
  setFddgrpBtn434->setToolTip(QStringLiteral("D434 ★B"));
  connect(setFddgrpBtn434, &QPushButton::clicked, this, [this]() { emit setFrozenDescribedGroupFddgrpRequested(); });
  addTableMenuBtn(setFddgrpBtn434);
  auto* setUfndgrpBtn435 = new QPushButton(QStringLiteral("未冻无备注统一分组"), this);
  setUfndgrpBtn435->setToolTip(QStringLiteral("D435 ★B"));
  connect(setUfndgrpBtn435, &QPushButton::clicked, this, [this]() { emit setUnfrozenUndescribedGroupUfndgrpRequested(); });
  addTableMenuBtn(setUfndgrpBtn435);
  auto* clearPtrDescBtn436 = new QPushButton(QStringLiteral("清空有指针备注"), this);
  clearPtrDescBtn436->setToolTip(QStringLiteral("D436 ★B"));
  connect(clearPtrDescBtn436, &QPushButton::clicked, this, [this]() { emit clearPointerDescriptionsOnly2Requested(); });
  addTableMenuBtn(clearPtrDescBtn436);
  auto* clearNoptrDescBtn437 = new QPushButton(QStringLiteral("清空无指针备注"), this);
  clearNoptrDescBtn437->setToolTip(QStringLiteral("D437 ★B"));
  connect(clearNoptrDescBtn437, &QPushButton::clicked, this, [this]() { emit clearNonPointerDescriptionsOnly2Requested(); });
  addTableMenuBtn(clearNoptrDescBtn437);
  auto* clearPtrGroupBtn438 = new QPushButton(QStringLiteral("清空有指针分组"), this);
  clearPtrGroupBtn438->setToolTip(QStringLiteral("D438 ★B"));
  connect(clearPtrGroupBtn438, &QPushButton::clicked, this, [this]() { emit clearPointerGroupsOnly2Requested(); });
  addTableMenuBtn(clearPtrGroupBtn438);
  auto* clearNoptrGroupBtn439 = new QPushButton(QStringLiteral("清空无指针分组"), this);
  clearNoptrGroupBtn439->setToolTip(QStringLiteral("D439 ★B"));
  connect(clearNoptrGroupBtn439, &QPushButton::clicked, this, [this]() { emit clearNonPointerGroupsOnly2Requested(); });
  addTableMenuBtn(clearNoptrGroupBtn439);
  auto* setPgdescBtn440 = new QPushButton(QStringLiteral("有指针有组统一备注"), this);
  setPgdescBtn440->setToolTip(QStringLiteral("D440 ★B"));
  connect(setPgdescBtn440, &QPushButton::clicked, this, [this]() { emit setPointerGroupedDescriptionPgdescRequested(); });
  addTableMenuBtn(setPgdescBtn440);
  auto* setNpugdescBtn441 = new QPushButton(QStringLiteral("无指针无组统一备注"), this);
  setNpugdescBtn441->setToolTip(QStringLiteral("D441 ★B"));
  connect(setNpugdescBtn441, &QPushButton::clicked, this, [this]() { emit setNonPointerUngroupedDescriptionNpugdescRequested(); });
  addTableMenuBtn(setNpugdescBtn441);
  auto* setPddgrpBtn442 = new QPushButton(QStringLiteral("有指针有备注统一分组"), this);
  setPddgrpBtn442->setToolTip(QStringLiteral("D442 ★B"));
  connect(setPddgrpBtn442, &QPushButton::clicked, this, [this]() { emit setPointerDescribedGroupPddgrpRequested(); });
  addTableMenuBtn(setPddgrpBtn442);
  auto* setNpndgrpBtn443 = new QPushButton(QStringLiteral("无指针无备注统一分组"), this);
  setNpndgrpBtn443->setToolTip(QStringLiteral("D443 ★B"));
  connect(setNpndgrpBtn443, &QPushButton::clicked, this, [this]() { emit setNonPointerUndescribedGroupNpndgrpRequested(); });
  addTableMenuBtn(setNpndgrpBtn443);
  auto* exportFrozenUngroupRowsBtn444 = new QPushButton(QStringLiteral("导出冻且无组行Ⅱ"), this);
  exportFrozenUngroupRowsBtn444->setToolTip(QStringLiteral("D444 ★B"));
  connect(exportFrozenUngroupRowsBtn444, &QPushButton::clicked, this, [this]() { emit exportFrozenUngroupedRowsOnly2Requested(); });
  addTableMenuBtn(exportFrozenUngroupRowsBtn444);
  auto* copyUnfrozenDescRowsBtn445 = new QPushButton(QStringLiteral("复制未冻有备注行"), this);
  copyUnfrozenDescRowsBtn445->setToolTip(QStringLiteral("D445 ★B"));
  connect(copyUnfrozenDescRowsBtn445, &QPushButton::clicked, this, [this]() { emit copyUnfrozenDescribedRowsOnly2Requested(); });
  addTableMenuBtn(copyUnfrozenDescRowsBtn445);
  auto* exportFrozenNodescAddrBtn446 = new QPushButton(QStringLiteral("导出冻且无备注址"), this);
  exportFrozenNodescAddrBtn446->setToolTip(QStringLiteral("D446 ★B"));
  connect(exportFrozenNodescAddrBtn446, &QPushButton::clicked, this, [this]() { emit exportFrozenUndescribedAddressesOnly2Requested(); });
  addTableMenuBtn(exportFrozenNodescAddrBtn446);
  auto* copyUnfrozenGroupAddrBtn447 = new QPushButton(QStringLiteral("复制未冻有组址Ⅱ"), this);
  copyUnfrozenGroupAddrBtn447->setToolTip(QStringLiteral("D447 ★B"));
  connect(copyUnfrozenGroupAddrBtn447, &QPushButton::clicked, this, [this]() { emit copyUnfrozenGroupedAddressesOnly3Requested(); });
  addTableMenuBtn(copyUnfrozenGroupAddrBtn447);
  auto* freezePtrDescBtn448 = new QPushButton(QStringLiteral("冻全部有指针有备注"), this);
  freezePtrDescBtn448->setToolTip(QStringLiteral("D448 ★B"));
  connect(freezePtrDescBtn448, &QPushButton::clicked, this, [this]() { emit freezeAllPointerDescribedRequested(); });
  addTableMenuBtn(freezePtrDescBtn448);
  auto* unfreezeNoptrNodescBtn449 = new QPushButton(QStringLiteral("解冻全部无指针无备注"), this);
  unfreezeNoptrNodescBtn449->setToolTip(QStringLiteral("D449 ★B"));
  connect(unfreezeNoptrNodescBtn449, &QPushButton::clicked, this, [this]() { emit unfreezeAllNonPointerUndescribedRequested(); });
  addTableMenuBtn(unfreezeNoptrNodescBtn449);
  auto* rmFrozenNodescBtn450 = new QPushButton(QStringLiteral("删除冻且无备注"), this);
  rmFrozenNodescBtn450->setToolTip(QStringLiteral("D450 ★B"));
  connect(rmFrozenNodescBtn450, &QPushButton::clicked, this, [this]() { emit removeFrozenUndescribedRequested(); });
  addTableMenuBtn(rmFrozenNodescBtn450);
  auto* rmUnfrozenDescBtn451 = new QPushButton(QStringLiteral("删除未冻有备注"), this);
  rmUnfrozenDescBtn451->setToolTip(QStringLiteral("D451 ★B"));
  connect(rmUnfrozenDescBtn451, &QPushButton::clicked, this, [this]() { emit removeUnfrozenDescribedRequested(); });
  addTableMenuBtn(rmUnfrozenDescBtn451);
  auto* rmFrozenUngroupBtn452 = new QPushButton(QStringLiteral("删除冻且无组"), this);
  rmFrozenUngroupBtn452->setToolTip(QStringLiteral("D452 ★B"));
  connect(rmFrozenUngroupBtn452, &QPushButton::clicked, this, [this]() { emit removeFrozenUngroupedRequested(); });
  addTableMenuBtn(rmFrozenUngroupBtn452);
  auto* rmUnfrozenGroupBtn453 = new QPushButton(QStringLiteral("删除未冻有组"), this);
  rmUnfrozenGroupBtn453->setToolTip(QStringLiteral("D453 ★B"));
  connect(rmUnfrozenGroupBtn453, &QPushButton::clicked, this, [this]() { emit removeUnfrozenGroupedRequested(); });
  addTableMenuBtn(rmUnfrozenGroupBtn453);
  auto* exportFrozenPtrRowsBtn454 = new QPushButton(QStringLiteral("导出冻且有指针行Ⅱ"), this);
  exportFrozenPtrRowsBtn454->setToolTip(QStringLiteral("D454 ★B"));
  connect(exportFrozenPtrRowsBtn454, &QPushButton::clicked, this, [this]() { emit exportFrozenPointerRowsOnly2Requested(); });
  addTableMenuBtn(exportFrozenPtrRowsBtn454);
  auto* copyUnfrozenNoptrRowsBtn455 = new QPushButton(QStringLiteral("复制未冻无指针行"), this);
  copyUnfrozenNoptrRowsBtn455->setToolTip(QStringLiteral("D455 ★B"));
  connect(copyUnfrozenNoptrRowsBtn455, &QPushButton::clicked, this, [this]() { emit copyUnfrozenNonPointerRowsOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenNoptrRowsBtn455);
  auto* filterFrozenNodescBtn456 = new QPushButton(QStringLiteral("仅冻且无备注Ⅱ"), this);
  filterFrozenNodescBtn456->setToolTip(QStringLiteral("D456 ★B"));
  connect(filterFrozenNodescBtn456, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenNodescBtn456);
  auto* filterUnfrozenDescBtn457 = new QPushButton(QStringLiteral("仅未冻有备注Ⅱ"), this);
  filterUnfrozenDescBtn457->setToolTip(QStringLiteral("D457 ★B"));
  connect(filterUnfrozenDescBtn457, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUnfrozenDescBtn457);
  auto* filterFrozenUngroupBtn458 = new QPushButton(QStringLiteral("仅冻且无组Ⅱ"), this);
  filterFrozenUngroupBtn458->setToolTip(QStringLiteral("D458 ★B"));
  connect(filterFrozenUngroupBtn458, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenUngroupBtn458);
  auto* filterUnfrozenGroupBtn459 = new QPushButton(QStringLiteral("仅未冻有组Ⅱ"), this);
  filterUnfrozenGroupBtn459->setToolTip(QStringLiteral("D459 ★B"));
  connect(filterUnfrozenGroupBtn459, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUnfrozenGroupBtn459);
  auto* filterNodescPtrBtn460 = new QPushButton(QStringLiteral("仅无备注有指针Ⅱ"), this);
  filterNodescPtrBtn460->setToolTip(QStringLiteral("D460 ★B"));
  connect(filterNodescPtrBtn460, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterNodescPtrBtn460);
  auto* filterDescNoptrBtn461 = new QPushButton(QStringLiteral("仅有备注无指针Ⅱ"), this);
  filterDescNoptrBtn461->setToolTip(QStringLiteral("D461 ★B"));
  connect(filterDescNoptrBtn461, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterDescNoptrBtn461);

  // D462–D491 ★B
  auto* d462BBtn = new QPushButton(QStringLiteral("冻且无组统一备注"), this);
  d462BBtn->setToolTip(QStringLiteral("D462 ★B"));
  connect(d462BBtn, &QPushButton::clicked, this, [this]() { emit setFrozenUngroupedDescriptionFugdescRequested(); });
  addTableMenuBtn(d462BBtn);
  auto* d463BBtn = new QPushButton(QStringLiteral("未冻有组统一备注"), this);
  d463BBtn->setToolTip(QStringLiteral("D463 ★B"));
  connect(d463BBtn, &QPushButton::clicked, this, [this]() { emit setUnfrozenGroupedDescriptionUfgdescRequested(); });
  addTableMenuBtn(d463BBtn);
  auto* d464BBtn = new QPushButton(QStringLiteral("冻且无备注统一分组"), this);
  d464BBtn->setToolTip(QStringLiteral("D464 ★B"));
  connect(d464BBtn, &QPushButton::clicked, this, [this]() { emit setFrozenUndescribedGroupFndgrpRequested(); });
  addTableMenuBtn(d464BBtn);
  auto* d465BBtn = new QPushButton(QStringLiteral("未冻有备注统一分组"), this);
  d465BBtn->setToolTip(QStringLiteral("D465 ★B"));
  connect(d465BBtn, &QPushButton::clicked, this, [this]() { emit setUnfrozenDescribedGroupUfddgrpRequested(); });
  addTableMenuBtn(d465BBtn);
  auto* d466BBtn = new QPushButton(QStringLiteral("有指针无组统一备注"), this);
  d466BBtn->setToolTip(QStringLiteral("D466 ★B"));
  connect(d466BBtn, &QPushButton::clicked, this, [this]() { emit setPointerUngroupedDescriptionPugdescRequested(); });
  addTableMenuBtn(d466BBtn);
  auto* d467BBtn = new QPushButton(QStringLiteral("无指针有组统一备注"), this);
  d467BBtn->setToolTip(QStringLiteral("D467 ★B"));
  connect(d467BBtn, &QPushButton::clicked, this, [this]() { emit setNonPointerGroupedDescriptionNpgdescRequested(); });
  addTableMenuBtn(d467BBtn);
  auto* d468BBtn = new QPushButton(QStringLiteral("有指针无备注统一分组"), this);
  d468BBtn->setToolTip(QStringLiteral("D468 ★B"));
  connect(d468BBtn, &QPushButton::clicked, this, [this]() { emit setPointerUndescribedGroupPndgrpRequested(); });
  addTableMenuBtn(d468BBtn);
  auto* d469BBtn = new QPushButton(QStringLiteral("无指针有备注统一分组"), this);
  d469BBtn->setToolTip(QStringLiteral("D469 ★B"));
  connect(d469BBtn, &QPushButton::clicked, this, [this]() { emit setNonPointerDescribedGroupNpddgrpRequested(); });
  addTableMenuBtn(d469BBtn);
  auto* d470BBtn = new QPushButton(QStringLiteral("清空冻且有组备注"), this);
  d470BBtn->setToolTip(QStringLiteral("D470 ★B"));
  connect(d470BBtn, &QPushButton::clicked, this, [this]() { emit clearFrozenGroupedDescriptionsRequested(); });
  addTableMenuBtn(d470BBtn);
  auto* d471BBtn = new QPushButton(QStringLiteral("清空未冻无组备注"), this);
  d471BBtn->setToolTip(QStringLiteral("D471 ★B"));
  connect(d471BBtn, &QPushButton::clicked, this, [this]() { emit clearUnfrozenUngroupedDescriptionsRequested(); });
  addTableMenuBtn(d471BBtn);
  auto* d472BBtn = new QPushButton(QStringLiteral("清空冻且有备注分组"), this);
  d472BBtn->setToolTip(QStringLiteral("D472 ★B"));
  connect(d472BBtn, &QPushButton::clicked, this, [this]() { emit clearFrozenDescribedGroupsRequested(); });
  addTableMenuBtn(d472BBtn);
  auto* d473BBtn = new QPushButton(QStringLiteral("清空未冻无备注分组"), this);
  d473BBtn->setToolTip(QStringLiteral("D473 ★B"));
  connect(d473BBtn, &QPushButton::clicked, this, [this]() { emit clearUnfrozenUndescribedGroupsRequested(); });
  addTableMenuBtn(d473BBtn);
  auto* d474BBtn = new QPushButton(QStringLiteral("清空有指针有组备注"), this);
  d474BBtn->setToolTip(QStringLiteral("D474 ★B"));
  connect(d474BBtn, &QPushButton::clicked, this, [this]() { emit clearPointerGroupedDescriptionsRequested(); });
  addTableMenuBtn(d474BBtn);
  auto* d475BBtn = new QPushButton(QStringLiteral("清空无指针无组备注"), this);
  d475BBtn->setToolTip(QStringLiteral("D475 ★B"));
  connect(d475BBtn, &QPushButton::clicked, this, [this]() { emit clearNonPointerUngroupedDescriptionsRequested(); });
  addTableMenuBtn(d475BBtn);
  auto* d476BBtn = new QPushButton(QStringLiteral("清空有指针有备注分组"), this);
  d476BBtn->setToolTip(QStringLiteral("D476 ★B"));
  connect(d476BBtn, &QPushButton::clicked, this, [this]() { emit clearPointerDescribedGroupsRequested(); });
  addTableMenuBtn(d476BBtn);
  auto* d477BBtn = new QPushButton(QStringLiteral("清空无指针无备注分组"), this);
  d477BBtn->setToolTip(QStringLiteral("D477 ★B"));
  connect(d477BBtn, &QPushButton::clicked, this, [this]() { emit clearNonPointerUndescribedGroupsRequested(); });
  addTableMenuBtn(d477BBtn);
  auto* d478BBtn = new QPushButton(QStringLiteral("删除有指针无备注"), this);
  d478BBtn->setToolTip(QStringLiteral("D478 ★B"));
  connect(d478BBtn, &QPushButton::clicked, this, [this]() { emit removePointerUndescribedRequested(); });
  addTableMenuBtn(d478BBtn);
  auto* d479BBtn = new QPushButton(QStringLiteral("删除无指针有备注"), this);
  d479BBtn->setToolTip(QStringLiteral("D479 ★B"));
  connect(d479BBtn, &QPushButton::clicked, this, [this]() { emit removeNonPointerDescribedRequested(); });
  addTableMenuBtn(d479BBtn);
  auto* d480BBtn = new QPushButton(QStringLiteral("删除有指针无组"), this);
  d480BBtn->setToolTip(QStringLiteral("D480 ★B"));
  connect(d480BBtn, &QPushButton::clicked, this, [this]() { emit removePointerUngroupedRequested(); });
  addTableMenuBtn(d480BBtn);
  auto* d481BBtn = new QPushButton(QStringLiteral("删除无指针有组"), this);
  d481BBtn->setToolTip(QStringLiteral("D481 ★B"));
  connect(d481BBtn, &QPushButton::clicked, this, [this]() { emit removeNonPointerGroupedRequested(); });
  addTableMenuBtn(d481BBtn);
  auto* d482BBtn = new QPushButton(QStringLiteral("导出冻且有组行Ⅱ"), this);
  d482BBtn->setToolTip(QStringLiteral("D482 ★B"));
  connect(d482BBtn, &QPushButton::clicked, this, [this]() { emit exportFrozenGroupedRowsOnly2Requested(); });
  addTableMenuBtn(d482BBtn);
  auto* d483BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅱ"), this);
  d483BBtn->setToolTip(QStringLiteral("D483 ★B"));
  connect(d483BBtn, &QPushButton::clicked, this, [this]() { emit copyUnfrozenUngroupedRowsOnly2Requested(); });
  addTableMenuBtn(d483BBtn);
  auto* d484BBtn = new QPushButton(QStringLiteral("导出冻且有备注址Ⅱ"), this);
  d484BBtn->setToolTip(QStringLiteral("D484 ★B"));
  connect(d484BBtn, &QPushButton::clicked, this, [this]() { emit exportFrozenDescribedAddressesOnly2Requested(); });
  addTableMenuBtn(d484BBtn);
  auto* d485BBtn = new QPushButton(QStringLiteral("复制未冻有指针行Ⅱ"), this);
  d485BBtn->setToolTip(QStringLiteral("D485 ★B"));
  connect(d485BBtn, &QPushButton::clicked, this, [this]() { emit copyUnfrozenPointerRowsOnly2Requested(); });
  addTableMenuBtn(d485BBtn);
  auto* d486BBtn = new QPushButton(QStringLiteral("冻全部无组无备注Ⅱ"), this);
  d486BBtn->setToolTip(QStringLiteral("D486 ★B"));
  connect(d486BBtn, &QPushButton::clicked, this, [this]() { emit freezeAllUngroupedUndescribedOnly2Requested(); });
  addTableMenuBtn(d486BBtn);
  auto* d487BBtn = new QPushButton(QStringLiteral("解冻全部有组有备注Ⅱ"), this);
  d487BBtn->setToolTip(QStringLiteral("D487 ★B"));
  connect(d487BBtn, &QPushButton::clicked, this, [this]() { emit unfreezeAllGroupedDescribedOnly2Requested(); });
  addTableMenuBtn(d487BBtn);
  auto* d488BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅱ"), this);
  d488BBtn->setToolTip(QStringLiteral("D488 ★B"));
  connect(d488BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d488BBtn);
  auto* d489BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅱ"), this);
  d489BBtn->setToolTip(QStringLiteral("D489 ★B"));
  connect(d489BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d489BBtn);
  auto* d490BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅱ"), this);
  d490BBtn->setToolTip(QStringLiteral("D490 ★B"));
  connect(d490BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d490BBtn);
  auto* d491BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅱ"), this);
  d491BBtn->setToolTip(QStringLiteral("D491 ★B"));
  connect(d491BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d491BBtn);

  // D492–D541 ★B
  auto* d492BBtn = new QPushButton(QStringLiteral("冻全部有组无备注"), this);
  d492BBtn->setToolTip(QStringLiteral("D492 ★B"));
  connect(d492BBtn, &QPushButton::clicked, this, [this]() { emit freezeAllGroupedUndescribedRequested(); });
  addTableMenuBtn(d492BBtn);
  auto* d493BBtn = new QPushButton(QStringLiteral("解冻全部无组有备注"), this);
  d493BBtn->setToolTip(QStringLiteral("D493 ★B"));
  connect(d493BBtn, &QPushButton::clicked, this, [this]() { emit unfreezeAllUngroupedDescribedRequested(); });
  addTableMenuBtn(d493BBtn);
  auto* d494BBtn = new QPushButton(QStringLiteral("冻全部有指针无组"), this);
  d494BBtn->setToolTip(QStringLiteral("D494 ★B"));
  connect(d494BBtn, &QPushButton::clicked, this, [this]() { emit freezeAllPointerUngroupedRequested(); });
  addTableMenuBtn(d494BBtn);
  auto* d495BBtn = new QPushButton(QStringLiteral("解冻全部无指针有组"), this);
  d495BBtn->setToolTip(QStringLiteral("D495 ★B"));
  connect(d495BBtn, &QPushButton::clicked, this, [this]() { emit unfreezeAllNonPointerGroupedRequested(); });
  addTableMenuBtn(d495BBtn);
  auto* d496BBtn = new QPushButton(QStringLiteral("冻全部有指针无备注"), this);
  d496BBtn->setToolTip(QStringLiteral("D496 ★B"));
  connect(d496BBtn, &QPushButton::clicked, this, [this]() { emit freezeAllPointerUndescribedRequested(); });
  addTableMenuBtn(d496BBtn);
  auto* d497BBtn = new QPushButton(QStringLiteral("解冻全部无指针有备注"), this);
  d497BBtn->setToolTip(QStringLiteral("D497 ★B"));
  connect(d497BBtn, &QPushButton::clicked, this, [this]() { emit unfreezeAllNonPointerDescribedRequested(); });
  addTableMenuBtn(d497BBtn);
  auto* d498BBtn = new QPushButton(QStringLiteral("删除冻且有指针"), this);
  d498BBtn->setToolTip(QStringLiteral("D498 ★B"));
  connect(d498BBtn, &QPushButton::clicked, this, [this]() { emit removeFrozenPointerOnly2Requested(); });
  addTableMenuBtn(d498BBtn);
  auto* d499BBtn = new QPushButton(QStringLiteral("删除未冻无指针"), this);
  d499BBtn->setToolTip(QStringLiteral("D499 ★B"));
  connect(d499BBtn, &QPushButton::clicked, this, [this]() { emit removeUnfrozenNonPointerOnly2Requested(); });
  addTableMenuBtn(d499BBtn);
  auto* d500BBtn = new QPushButton(QStringLiteral("删除冻且无指针"), this);
  d500BBtn->setToolTip(QStringLiteral("D500 ★B"));
  connect(d500BBtn, &QPushButton::clicked, this, [this]() { emit removeFrozenNonPointerRequested(); });
  addTableMenuBtn(d500BBtn);
  auto* d501BBtn = new QPushButton(QStringLiteral("删除未冻有指针"), this);
  d501BBtn->setToolTip(QStringLiteral("D501 ★B"));
  connect(d501BBtn, &QPushButton::clicked, this, [this]() { emit removeUnfrozenPointerRequested(); });
  addTableMenuBtn(d501BBtn);
  auto* d502BBtn = new QPushButton(QStringLiteral("有组统一备注 gdesc"), this);
  d502BBtn->setToolTip(QStringLiteral("D502 ★B"));
  connect(d502BBtn, &QPushButton::clicked, this, [this]() { emit setGroupedDescriptionGdesc2Requested(); });
  addTableMenuBtn(d502BBtn);
  auto* d503BBtn = new QPushButton(QStringLiteral("无组统一备注 ugdesc"), this);
  d503BBtn->setToolTip(QStringLiteral("D503 ★B"));
  connect(d503BBtn, &QPushButton::clicked, this, [this]() { emit setUngroupedDescriptionUgdesc2Requested(); });
  addTableMenuBtn(d503BBtn);
  auto* d504BBtn = new QPushButton(QStringLiteral("有备注统一分组 ddgrp"), this);
  d504BBtn->setToolTip(QStringLiteral("D504 ★B"));
  connect(d504BBtn, &QPushButton::clicked, this, [this]() { emit setDescribedGroupDdgrpRequested(); });
  addTableMenuBtn(d504BBtn);
  auto* d505BBtn = new QPushButton(QStringLiteral("无备注统一分组 ndgrp"), this);
  d505BBtn->setToolTip(QStringLiteral("D505 ★B"));
  connect(d505BBtn, &QPushButton::clicked, this, [this]() { emit setUndescribedGroupNdgrp2Requested(); });
  addTableMenuBtn(d505BBtn);
  auto* d506BBtn = new QPushButton(QStringLiteral("冻行统一备注 fdesc2"), this);
  d506BBtn->setToolTip(QStringLiteral("D506 ★B"));
  connect(d506BBtn, &QPushButton::clicked, this, [this]() { emit setFrozenDescriptionFdesc2Requested(); });
  addTableMenuBtn(d506BBtn);
  auto* d507BBtn = new QPushButton(QStringLiteral("未冻统一备注 ufdesc2"), this);
  d507BBtn->setToolTip(QStringLiteral("D507 ★B"));
  connect(d507BBtn, &QPushButton::clicked, this, [this]() { emit setUnfrozenDescriptionUfdesc2Requested(); });
  addTableMenuBtn(d507BBtn);
  auto* d508BBtn = new QPushButton(QStringLiteral("冻行统一分组 fgrp2"), this);
  d508BBtn->setToolTip(QStringLiteral("D508 ★B"));
  connect(d508BBtn, &QPushButton::clicked, this, [this]() { emit setFrozenGroupFgrp2Requested(); });
  addTableMenuBtn(d508BBtn);
  auto* d509BBtn = new QPushButton(QStringLiteral("未冻统一分组 ufgrp2"), this);
  d509BBtn->setToolTip(QStringLiteral("D509 ★B"));
  connect(d509BBtn, &QPushButton::clicked, this, [this]() { emit setUnfrozenGroupUfgrp2Requested(); });
  addTableMenuBtn(d509BBtn);
  auto* d510BBtn = new QPushButton(QStringLiteral("清空有组备注"), this);
  d510BBtn->setToolTip(QStringLiteral("D510 ★B"));
  connect(d510BBtn, &QPushButton::clicked, this, [this]() { emit clearGroupedDescriptionsRequested(); });
  addTableMenuBtn(d510BBtn);
  auto* d511BBtn = new QPushButton(QStringLiteral("清空无组备注"), this);
  d511BBtn->setToolTip(QStringLiteral("D511 ★B"));
  connect(d511BBtn, &QPushButton::clicked, this, [this]() { emit clearUngroupedDescriptionsRequested(); });
  addTableMenuBtn(d511BBtn);
  auto* d512BBtn = new QPushButton(QStringLiteral("清空有备注分组"), this);
  d512BBtn->setToolTip(QStringLiteral("D512 ★B"));
  connect(d512BBtn, &QPushButton::clicked, this, [this]() { emit clearDescribedGroupsRequested(); });
  addTableMenuBtn(d512BBtn);
  auto* d513BBtn = new QPushButton(QStringLiteral("清空无备注分组"), this);
  d513BBtn->setToolTip(QStringLiteral("D513 ★B"));
  connect(d513BBtn, &QPushButton::clicked, this, [this]() { emit clearUndescribedGroupsRequested(); });
  addTableMenuBtn(d513BBtn);
  auto* d514BBtn = new QPushButton(QStringLiteral("删除有组有备注"), this);
  d514BBtn->setToolTip(QStringLiteral("D514 ★B"));
  connect(d514BBtn, &QPushButton::clicked, this, [this]() { emit removeGroupedDescribedOnly2Requested(); });
  addTableMenuBtn(d514BBtn);
  auto* d515BBtn = new QPushButton(QStringLiteral("删除无组无备注"), this);
  d515BBtn->setToolTip(QStringLiteral("D515 ★B"));
  connect(d515BBtn, &QPushButton::clicked, this, [this]() { emit removeUngroupedUndescribedOnly2Requested(); });
  addTableMenuBtn(d515BBtn);
  auto* d516BBtn = new QPushButton(QStringLiteral("删除有组无备注"), this);
  d516BBtn->setToolTip(QStringLiteral("D516 ★B"));
  connect(d516BBtn, &QPushButton::clicked, this, [this]() { emit removeGroupedUndescribedRequested(); });
  addTableMenuBtn(d516BBtn);
  auto* d517BBtn = new QPushButton(QStringLiteral("删除无组有备注"), this);
  d517BBtn->setToolTip(QStringLiteral("D517 ★B"));
  connect(d517BBtn, &QPushButton::clicked, this, [this]() { emit removeUngroupedDescribedRequested(); });
  addTableMenuBtn(d517BBtn);
  auto* d518BBtn = new QPushButton(QStringLiteral("导出冻且有组址Ⅲ"), this);
  d518BBtn->setToolTip(QStringLiteral("D518 ★B"));
  connect(d518BBtn, &QPushButton::clicked, this, [this]() { emit exportFrozenGroupedAddressesOnly3Requested(); });
  addTableMenuBtn(d518BBtn);
  auto* d519BBtn = new QPushButton(QStringLiteral("复制未冻无组址Ⅲ"), this);
  d519BBtn->setToolTip(QStringLiteral("D519 ★B"));
  connect(d519BBtn, &QPushButton::clicked, this, [this]() { emit copyUnfrozenUngroupedAddressesOnly3Requested(); });
  addTableMenuBtn(d519BBtn);
  auto* d520BBtn = new QPushButton(QStringLiteral("导出冻且有备注行Ⅲ"), this);
  d520BBtn->setToolTip(QStringLiteral("D520 ★B"));
  connect(d520BBtn, &QPushButton::clicked, this, [this]() { emit exportFrozenDescribedRowsOnly3Requested(); });
  addTableMenuBtn(d520BBtn);
  auto* d521BBtn = new QPushButton(QStringLiteral("复制未冻无备注行Ⅲ"), this);
  d521BBtn->setToolTip(QStringLiteral("D521 ★B"));
  connect(d521BBtn, &QPushButton::clicked, this, [this]() { emit copyUnfrozenUndescribedRowsOnly3Requested(); });
  addTableMenuBtn(d521BBtn);
  auto* d522BBtn = new QPushButton(QStringLiteral("导出有指针有组行"), this);
  d522BBtn->setToolTip(QStringLiteral("D522 ★B"));
  connect(d522BBtn, &QPushButton::clicked, this, [this]() { emit exportPointerGroupedRowsOnlyRequested(); });
  addTableMenuBtn(d522BBtn);
  auto* d523BBtn = new QPushButton(QStringLiteral("复制无指针无组行"), this);
  d523BBtn->setToolTip(QStringLiteral("D523 ★B"));
  connect(d523BBtn, &QPushButton::clicked, this, [this]() { emit copyNonPointerUngroupedRowsOnlyRequested(); });
  addTableMenuBtn(d523BBtn);
  auto* d524BBtn = new QPushButton(QStringLiteral("导出有指针有备注址"), this);
  d524BBtn->setToolTip(QStringLiteral("D524 ★B"));
  connect(d524BBtn, &QPushButton::clicked, this, [this]() { emit exportPointerDescribedAddressesOnlyRequested(); });
  addTableMenuBtn(d524BBtn);
  auto* d525BBtn = new QPushButton(QStringLiteral("复制无指针无备注址"), this);
  d525BBtn->setToolTip(QStringLiteral("D525 ★B"));
  connect(d525BBtn, &QPushButton::clicked, this, [this]() { emit copyNonPointerUndescribedAddressesOnlyRequested(); });
  addTableMenuBtn(d525BBtn);
  auto* d526BBtn = new QPushButton(QStringLiteral("仅冻Ⅲ"), this);
  d526BBtn->setToolTip(QStringLiteral("D526 ★B"));
  connect(d526BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d526BBtn);
  auto* d527BBtn = new QPushButton(QStringLiteral("仅未冻Ⅲ"), this);
  d527BBtn->setToolTip(QStringLiteral("D527 ★B"));
  connect(d527BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d527BBtn);
  auto* d528BBtn = new QPushButton(QStringLiteral("仅有组Ⅲ"), this);
  d528BBtn->setToolTip(QStringLiteral("D528 ★B"));
  connect(d528BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d528BBtn);
  auto* d529BBtn = new QPushButton(QStringLiteral("仅无组Ⅲ"), this);
  d529BBtn->setToolTip(QStringLiteral("D529 ★B"));
  connect(d529BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d529BBtn);
  auto* d530BBtn = new QPushButton(QStringLiteral("仅有备注Ⅲ"), this);
  d530BBtn->setToolTip(QStringLiteral("D530 ★B"));
  connect(d530BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d530BBtn);
  auto* d531BBtn = new QPushButton(QStringLiteral("仅无备注Ⅲ"), this);
  d531BBtn->setToolTip(QStringLiteral("D531 ★B"));
  connect(d531BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d531BBtn);
  auto* d532BBtn = new QPushButton(QStringLiteral("仅有指针Ⅲ"), this);
  d532BBtn->setToolTip(QStringLiteral("D532 ★B"));
  connect(d532BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d532BBtn);
  auto* d533BBtn = new QPushButton(QStringLiteral("仅无指针Ⅲ"), this);
  d533BBtn->setToolTip(QStringLiteral("D533 ★B"));
  connect(d533BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d533BBtn);
  auto* d534BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅲ"), this);
  d534BBtn->setToolTip(QStringLiteral("D534 ★B"));
  connect(d534BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d534BBtn);
  auto* d535BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅲ"), this);
  d535BBtn->setToolTip(QStringLiteral("D535 ★B"));
  connect(d535BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d535BBtn);
  auto* d536BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅲ"), this);
  d536BBtn->setToolTip(QStringLiteral("D536 ★B"));
  connect(d536BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d536BBtn);
  auto* d537BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅲ"), this);
  d537BBtn->setToolTip(QStringLiteral("D537 ★B"));
  connect(d537BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d537BBtn);
  auto* d538BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅲ"), this);
  d538BBtn->setToolTip(QStringLiteral("D538 ★B"));
  connect(d538BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d538BBtn);
  auto* d539BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅲ"), this);
  d539BBtn->setToolTip(QStringLiteral("D539 ★B"));
  connect(d539BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d539BBtn);
  auto* d540BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅲ"), this);
  d540BBtn->setToolTip(QStringLiteral("D540 ★B"));
  connect(d540BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d540BBtn);
  auto* d541BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅲ"), this);
  d541BBtn->setToolTip(QStringLiteral("D541 ★B"));
  connect(d541BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d541BBtn);

  // D542–D621 ★B
  auto* d542BBtn = new QPushButton(QStringLiteral("冻全部有组"), this);
  d542BBtn->setToolTip(QStringLiteral("D542 ★B"));
  connect(d542BBtn, &QPushButton::clicked, this, [this]() { emit nlD542BRequested(); });
  addTableMenuBtn(d542BBtn);
  auto* d543BBtn = new QPushButton(QStringLiteral("解冻全部有组"), this);
  d543BBtn->setToolTip(QStringLiteral("D543 ★B"));
  connect(d543BBtn, &QPushButton::clicked, this, [this]() { emit nlD543BRequested(); });
  addTableMenuBtn(d543BBtn);
  auto* d544BBtn = new QPushButton(QStringLiteral("冻全部无组"), this);
  d544BBtn->setToolTip(QStringLiteral("D544 ★B"));
  connect(d544BBtn, &QPushButton::clicked, this, [this]() { emit nlD544BRequested(); });
  addTableMenuBtn(d544BBtn);
  auto* d545BBtn = new QPushButton(QStringLiteral("解冻全部无组"), this);
  d545BBtn->setToolTip(QStringLiteral("D545 ★B"));
  connect(d545BBtn, &QPushButton::clicked, this, [this]() { emit nlD545BRequested(); });
  addTableMenuBtn(d545BBtn);
  auto* d546BBtn = new QPushButton(QStringLiteral("冻全部有备注"), this);
  d546BBtn->setToolTip(QStringLiteral("D546 ★B"));
  connect(d546BBtn, &QPushButton::clicked, this, [this]() { emit nlD546BRequested(); });
  addTableMenuBtn(d546BBtn);
  auto* d547BBtn = new QPushButton(QStringLiteral("解冻全部有备注"), this);
  d547BBtn->setToolTip(QStringLiteral("D547 ★B"));
  connect(d547BBtn, &QPushButton::clicked, this, [this]() { emit nlD547BRequested(); });
  addTableMenuBtn(d547BBtn);
  auto* d548BBtn = new QPushButton(QStringLiteral("冻全部无备注"), this);
  d548BBtn->setToolTip(QStringLiteral("D548 ★B"));
  connect(d548BBtn, &QPushButton::clicked, this, [this]() { emit nlD548BRequested(); });
  addTableMenuBtn(d548BBtn);
  auto* d549BBtn = new QPushButton(QStringLiteral("解冻全部无备注"), this);
  d549BBtn->setToolTip(QStringLiteral("D549 ★B"));
  connect(d549BBtn, &QPushButton::clicked, this, [this]() { emit nlD549BRequested(); });
  addTableMenuBtn(d549BBtn);
  auto* d550BBtn = new QPushButton(QStringLiteral("冻全部有指针"), this);
  d550BBtn->setToolTip(QStringLiteral("D550 ★B"));
  connect(d550BBtn, &QPushButton::clicked, this, [this]() { emit nlD550BRequested(); });
  addTableMenuBtn(d550BBtn);
  auto* d551BBtn = new QPushButton(QStringLiteral("解冻全部有指针"), this);
  d551BBtn->setToolTip(QStringLiteral("D551 ★B"));
  connect(d551BBtn, &QPushButton::clicked, this, [this]() { emit nlD551BRequested(); });
  addTableMenuBtn(d551BBtn);
  auto* d552BBtn = new QPushButton(QStringLiteral("冻全部无指针"), this);
  d552BBtn->setToolTip(QStringLiteral("D552 ★B"));
  connect(d552BBtn, &QPushButton::clicked, this, [this]() { emit nlD552BRequested(); });
  addTableMenuBtn(d552BBtn);
  auto* d553BBtn = new QPushButton(QStringLiteral("解冻全部无指针"), this);
  d553BBtn->setToolTip(QStringLiteral("D553 ★B"));
  connect(d553BBtn, &QPushButton::clicked, this, [this]() { emit nlD553BRequested(); });
  addTableMenuBtn(d553BBtn);
  auto* d554BBtn = new QPushButton(QStringLiteral("清空全部备注"), this);
  d554BBtn->setToolTip(QStringLiteral("D554 ★B"));
  connect(d554BBtn, &QPushButton::clicked, this, [this]() { emit nlD554BRequested(); });
  addTableMenuBtn(d554BBtn);
  auto* d555BBtn = new QPushButton(QStringLiteral("清空全部分组"), this);
  d555BBtn->setToolTip(QStringLiteral("D555 ★B"));
  connect(d555BBtn, &QPushButton::clicked, this, [this]() { emit nlD555BRequested(); });
  addTableMenuBtn(d555BBtn);
  auto* d556BBtn = new QPushButton(QStringLiteral("删除全部冻结"), this);
  d556BBtn->setToolTip(QStringLiteral("D556 ★B"));
  connect(d556BBtn, &QPushButton::clicked, this, [this]() { emit nlD556BRequested(); });
  addTableMenuBtn(d556BBtn);
  auto* d557BBtn = new QPushButton(QStringLiteral("删除全部未冻"), this);
  d557BBtn->setToolTip(QStringLiteral("D557 ★B"));
  connect(d557BBtn, &QPushButton::clicked, this, [this]() { emit nlD557BRequested(); });
  addTableMenuBtn(d557BBtn);
  auto* d558BBtn = new QPushButton(QStringLiteral("删除全部无备注"), this);
  d558BBtn->setToolTip(QStringLiteral("D558 ★B"));
  connect(d558BBtn, &QPushButton::clicked, this, [this]() { emit nlD558BRequested(); });
  addTableMenuBtn(d558BBtn);
  auto* d559BBtn = new QPushButton(QStringLiteral("删除全部无组"), this);
  d559BBtn->setToolTip(QStringLiteral("D559 ★B"));
  connect(d559BBtn, &QPushButton::clicked, this, [this]() { emit nlD559BRequested(); });
  addTableMenuBtn(d559BBtn);
  auto* d560BBtn = new QPushButton(QStringLiteral("删除全部指针"), this);
  d560BBtn->setToolTip(QStringLiteral("D560 ★B"));
  connect(d560BBtn, &QPushButton::clicked, this, [this]() { emit nlD560BRequested(); });
  addTableMenuBtn(d560BBtn);
  auto* d561BBtn = new QPushButton(QStringLiteral("删除全部非指针"), this);
  d561BBtn->setToolTip(QStringLiteral("D561 ★B"));
  connect(d561BBtn, &QPushButton::clicked, this, [this]() { emit nlD561BRequested(); });
  addTableMenuBtn(d561BBtn);
  auto* d562BBtn = new QPushButton(QStringLiteral("全表统一备注 allnote"), this);
  d562BBtn->setToolTip(QStringLiteral("D562 ★B"));
  connect(d562BBtn, &QPushButton::clicked, this, [this]() { emit nlD562BRequested(); });
  addTableMenuBtn(d562BBtn);
  auto* d563BBtn = new QPushButton(QStringLiteral("全表统一分组 allgrp"), this);
  d563BBtn->setToolTip(QStringLiteral("D563 ★B"));
  connect(d563BBtn, &QPushButton::clicked, this, [this]() { emit nlD563BRequested(); });
  addTableMenuBtn(d563BBtn);
  auto* d564BBtn = new QPushButton(QStringLiteral("清空全部指针基"), this);
  d564BBtn->setToolTip(QStringLiteral("D564 ★B"));
  connect(d564BBtn, &QPushButton::clicked, this, [this]() { emit nlD564BRequested(); });
  addTableMenuBtn(d564BBtn);
  auto* d565BBtn = new QPushButton(QStringLiteral("全部标指针基"), this);
  d565BBtn->setToolTip(QStringLiteral("D565 ★B"));
  connect(d565BBtn, &QPushButton::clicked, this, [this]() { emit nlD565BRequested(); });
  addTableMenuBtn(d565BBtn);
  auto* d566BBtn = new QPushButton(QStringLiteral("全部清指针基"), this);
  d566BBtn->setToolTip(QStringLiteral("D566 ★B"));
  connect(d566BBtn, &QPushButton::clicked, this, [this]() { emit nlD566BRequested(); });
  addTableMenuBtn(d566BBtn);
  auto* d567BBtn = new QPushButton(QStringLiteral("冻有组有备注"), this);
  d567BBtn->setToolTip(QStringLiteral("D567 ★B"));
  connect(d567BBtn, &QPushButton::clicked, this, [this]() { emit nlD567BRequested(); });
  addTableMenuBtn(d567BBtn);
  auto* d568BBtn = new QPushButton(QStringLiteral("解冻有组有备注"), this);
  d568BBtn->setToolTip(QStringLiteral("D568 ★B"));
  connect(d568BBtn, &QPushButton::clicked, this, [this]() { emit nlD568BRequested(); });
  addTableMenuBtn(d568BBtn);
  auto* d569BBtn = new QPushButton(QStringLiteral("冻无组无备注"), this);
  d569BBtn->setToolTip(QStringLiteral("D569 ★B"));
  connect(d569BBtn, &QPushButton::clicked, this, [this]() { emit nlD569BRequested(); });
  addTableMenuBtn(d569BBtn);
  auto* d570BBtn = new QPushButton(QStringLiteral("解冻无组无备注"), this);
  d570BBtn->setToolTip(QStringLiteral("D570 ★B"));
  connect(d570BBtn, &QPushButton::clicked, this, [this]() { emit nlD570BRequested(); });
  addTableMenuBtn(d570BBtn);
  auto* d571BBtn = new QPushButton(QStringLiteral("冻有指针有备注"), this);
  d571BBtn->setToolTip(QStringLiteral("D571 ★B"));
  connect(d571BBtn, &QPushButton::clicked, this, [this]() { emit nlD571BRequested(); });
  addTableMenuBtn(d571BBtn);
  auto* d572BBtn = new QPushButton(QStringLiteral("解冻有指针有备注"), this);
  d572BBtn->setToolTip(QStringLiteral("D572 ★B"));
  connect(d572BBtn, &QPushButton::clicked, this, [this]() { emit nlD572BRequested(); });
  addTableMenuBtn(d572BBtn);
  auto* d573BBtn = new QPushButton(QStringLiteral("冻无指针无备注"), this);
  d573BBtn->setToolTip(QStringLiteral("D573 ★B"));
  connect(d573BBtn, &QPushButton::clicked, this, [this]() { emit nlD573BRequested(); });
  addTableMenuBtn(d573BBtn);
  auto* d574BBtn = new QPushButton(QStringLiteral("解冻无指针无备注"), this);
  d574BBtn->setToolTip(QStringLiteral("D574 ★B"));
  connect(d574BBtn, &QPushButton::clicked, this, [this]() { emit nlD574BRequested(); });
  addTableMenuBtn(d574BBtn);
  auto* d575BBtn = new QPushButton(QStringLiteral("冻有指针有组"), this);
  d575BBtn->setToolTip(QStringLiteral("D575 ★B"));
  connect(d575BBtn, &QPushButton::clicked, this, [this]() { emit nlD575BRequested(); });
  addTableMenuBtn(d575BBtn);
  auto* d576BBtn = new QPushButton(QStringLiteral("解冻有指针有组"), this);
  d576BBtn->setToolTip(QStringLiteral("D576 ★B"));
  connect(d576BBtn, &QPushButton::clicked, this, [this]() { emit nlD576BRequested(); });
  addTableMenuBtn(d576BBtn);
  auto* d577BBtn = new QPushButton(QStringLiteral("冻无指针无组"), this);
  d577BBtn->setToolTip(QStringLiteral("D577 ★B"));
  connect(d577BBtn, &QPushButton::clicked, this, [this]() { emit nlD577BRequested(); });
  addTableMenuBtn(d577BBtn);
  auto* d578BBtn = new QPushButton(QStringLiteral("解冻无指针无组"), this);
  d578BBtn->setToolTip(QStringLiteral("D578 ★B"));
  connect(d578BBtn, &QPushButton::clicked, this, [this]() { emit nlD578BRequested(); });
  addTableMenuBtn(d578BBtn);
  auto* d579BBtn = new QPushButton(QStringLiteral("有指针统一备注 pnote"), this);
  d579BBtn->setToolTip(QStringLiteral("D579 ★B"));
  connect(d579BBtn, &QPushButton::clicked, this, [this]() { emit nlD579BRequested(); });
  addTableMenuBtn(d579BBtn);
  auto* d580BBtn = new QPushButton(QStringLiteral("无指针统一备注 npnote"), this);
  d580BBtn->setToolTip(QStringLiteral("D580 ★B"));
  connect(d580BBtn, &QPushButton::clicked, this, [this]() { emit nlD580BRequested(); });
  addTableMenuBtn(d580BBtn);
  auto* d581BBtn = new QPushButton(QStringLiteral("有指针统一分组 pgrp"), this);
  d581BBtn->setToolTip(QStringLiteral("D581 ★B"));
  connect(d581BBtn, &QPushButton::clicked, this, [this]() { emit nlD581BRequested(); });
  addTableMenuBtn(d581BBtn);
  auto* d582BBtn = new QPushButton(QStringLiteral("无指针统一分组 npgrp"), this);
  d582BBtn->setToolTip(QStringLiteral("D582 ★B"));
  connect(d582BBtn, &QPushButton::clicked, this, [this]() { emit nlD582BRequested(); });
  addTableMenuBtn(d582BBtn);
  auto* d583BBtn = new QPushButton(QStringLiteral("清空有指针备注"), this);
  d583BBtn->setToolTip(QStringLiteral("D583 ★B"));
  connect(d583BBtn, &QPushButton::clicked, this, [this]() { emit nlD583BRequested(); });
  addTableMenuBtn(d583BBtn);
  auto* d584BBtn = new QPushButton(QStringLiteral("清空无指针备注"), this);
  d584BBtn->setToolTip(QStringLiteral("D584 ★B"));
  connect(d584BBtn, &QPushButton::clicked, this, [this]() { emit nlD584BRequested(); });
  addTableMenuBtn(d584BBtn);
  auto* d585BBtn = new QPushButton(QStringLiteral("清空有指针分组"), this);
  d585BBtn->setToolTip(QStringLiteral("D585 ★B"));
  connect(d585BBtn, &QPushButton::clicked, this, [this]() { emit nlD585BRequested(); });
  addTableMenuBtn(d585BBtn);
  auto* d586BBtn = new QPushButton(QStringLiteral("清空无指针分组"), this);
  d586BBtn->setToolTip(QStringLiteral("D586 ★B"));
  connect(d586BBtn, &QPushButton::clicked, this, [this]() { emit nlD586BRequested(); });
  addTableMenuBtn(d586BBtn);
  auto* d587BBtn = new QPushButton(QStringLiteral("删除冻且有指针"), this);
  d587BBtn->setToolTip(QStringLiteral("D587 ★B"));
  connect(d587BBtn, &QPushButton::clicked, this, [this]() { emit nlD587BRequested(); });
  addTableMenuBtn(d587BBtn);
  auto* d588BBtn = new QPushButton(QStringLiteral("删除未冻无指针"), this);
  d588BBtn->setToolTip(QStringLiteral("D588 ★B"));
  connect(d588BBtn, &QPushButton::clicked, this, [this]() { emit nlD588BRequested(); });
  addTableMenuBtn(d588BBtn);
  auto* d589BBtn = new QPushButton(QStringLiteral("导出冻行Ⅳ"), this);
  d589BBtn->setToolTip(QStringLiteral("D589 ★B"));
  connect(d589BBtn, &QPushButton::clicked, this, [this]() { emit nlD589BRequested(); });
  addTableMenuBtn(d589BBtn);
  auto* d590BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅳ"), this);
  d590BBtn->setToolTip(QStringLiteral("D590 ★B"));
  connect(d590BBtn, &QPushButton::clicked, this, [this]() { emit nlD590BRequested(); });
  addTableMenuBtn(d590BBtn);
  auto* d591BBtn = new QPushButton(QStringLiteral("导出有组行Ⅳ"), this);
  d591BBtn->setToolTip(QStringLiteral("D591 ★B"));
  connect(d591BBtn, &QPushButton::clicked, this, [this]() { emit nlD591BRequested(); });
  addTableMenuBtn(d591BBtn);
  auto* d592BBtn = new QPushButton(QStringLiteral("复制无组行Ⅳ"), this);
  d592BBtn->setToolTip(QStringLiteral("D592 ★B"));
  connect(d592BBtn, &QPushButton::clicked, this, [this]() { emit nlD592BRequested(); });
  addTableMenuBtn(d592BBtn);
  auto* d593BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅳ"), this);
  d593BBtn->setToolTip(QStringLiteral("D593 ★B"));
  connect(d593BBtn, &QPushButton::clicked, this, [this]() { emit nlD593BRequested(); });
  addTableMenuBtn(d593BBtn);
  auto* d594BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅳ"), this);
  d594BBtn->setToolTip(QStringLiteral("D594 ★B"));
  connect(d594BBtn, &QPushButton::clicked, this, [this]() { emit nlD594BRequested(); });
  addTableMenuBtn(d594BBtn);
  auto* d595BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅳ"), this);
  d595BBtn->setToolTip(QStringLiteral("D595 ★B"));
  connect(d595BBtn, &QPushButton::clicked, this, [this]() { emit nlD595BRequested(); });
  addTableMenuBtn(d595BBtn);
  auto* d596BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅳ"), this);
  d596BBtn->setToolTip(QStringLiteral("D596 ★B"));
  connect(d596BBtn, &QPushButton::clicked, this, [this]() { emit nlD596BRequested(); });
  addTableMenuBtn(d596BBtn);
  auto* d597BBtn = new QPushButton(QStringLiteral("导出冻且有组行Ⅳ"), this);
  d597BBtn->setToolTip(QStringLiteral("D597 ★B"));
  connect(d597BBtn, &QPushButton::clicked, this, [this]() { emit nlD597BRequested(); });
  addTableMenuBtn(d597BBtn);
  auto* d598BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅳ"), this);
  d598BBtn->setToolTip(QStringLiteral("D598 ★B"));
  connect(d598BBtn, &QPushButton::clicked, this, [this]() { emit nlD598BRequested(); });
  addTableMenuBtn(d598BBtn);
  auto* d599BBtn = new QPushButton(QStringLiteral("导出冻且有备注址Ⅳ"), this);
  d599BBtn->setToolTip(QStringLiteral("D599 ★B"));
  connect(d599BBtn, &QPushButton::clicked, this, [this]() { emit nlD599BRequested(); });
  addTableMenuBtn(d599BBtn);
  auto* d600BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅳ"), this);
  d600BBtn->setToolTip(QStringLiteral("D600 ★B"));
  connect(d600BBtn, &QPushButton::clicked, this, [this]() { emit nlD600BRequested(); });
  addTableMenuBtn(d600BBtn);
  auto* d601BBtn = new QPushButton(QStringLiteral("导出有指针有组址Ⅳ"), this);
  d601BBtn->setToolTip(QStringLiteral("D601 ★B"));
  connect(d601BBtn, &QPushButton::clicked, this, [this]() { emit nlD601BRequested(); });
  addTableMenuBtn(d601BBtn);
  auto* d602BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅳ"), this);
  d602BBtn->setToolTip(QStringLiteral("D602 ★B"));
  connect(d602BBtn, &QPushButton::clicked, this, [this]() { emit nlD602BRequested(); });
  addTableMenuBtn(d602BBtn);
  auto* d603BBtn = new QPushButton(QStringLiteral("仅冻Ⅳ"), this);
  d603BBtn->setToolTip(QStringLiteral("D603 ★B"));
  connect(d603BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d603BBtn);
  auto* d604BBtn = new QPushButton(QStringLiteral("仅未冻Ⅳ"), this);
  d604BBtn->setToolTip(QStringLiteral("D604 ★B"));
  connect(d604BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d604BBtn);
  auto* d605BBtn = new QPushButton(QStringLiteral("仅有组Ⅳ"), this);
  d605BBtn->setToolTip(QStringLiteral("D605 ★B"));
  connect(d605BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d605BBtn);
  auto* d606BBtn = new QPushButton(QStringLiteral("仅无组Ⅳ"), this);
  d606BBtn->setToolTip(QStringLiteral("D606 ★B"));
  connect(d606BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d606BBtn);
  auto* d607BBtn = new QPushButton(QStringLiteral("仅有备注Ⅳ"), this);
  d607BBtn->setToolTip(QStringLiteral("D607 ★B"));
  connect(d607BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d607BBtn);
  auto* d608BBtn = new QPushButton(QStringLiteral("仅无备注Ⅳ"), this);
  d608BBtn->setToolTip(QStringLiteral("D608 ★B"));
  connect(d608BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d608BBtn);
  auto* d609BBtn = new QPushButton(QStringLiteral("仅有指针Ⅳ"), this);
  d609BBtn->setToolTip(QStringLiteral("D609 ★B"));
  connect(d609BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d609BBtn);
  auto* d610BBtn = new QPushButton(QStringLiteral("仅无指针Ⅳ"), this);
  d610BBtn->setToolTip(QStringLiteral("D610 ★B"));
  connect(d610BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d610BBtn);
  auto* d611BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅳ"), this);
  d611BBtn->setToolTip(QStringLiteral("D611 ★B"));
  connect(d611BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d611BBtn);
  auto* d612BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅳ"), this);
  d612BBtn->setToolTip(QStringLiteral("D612 ★B"));
  connect(d612BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d612BBtn);
  auto* d613BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅳ"), this);
  d613BBtn->setToolTip(QStringLiteral("D613 ★B"));
  connect(d613BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d613BBtn);
  auto* d614BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅳ"), this);
  d614BBtn->setToolTip(QStringLiteral("D614 ★B"));
  connect(d614BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d614BBtn);
  auto* d615BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅳ"), this);
  d615BBtn->setToolTip(QStringLiteral("D615 ★B"));
  connect(d615BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d615BBtn);
  auto* d616BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅳ"), this);
  d616BBtn->setToolTip(QStringLiteral("D616 ★B"));
  connect(d616BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d616BBtn);
  auto* d617BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅳ"), this);
  d617BBtn->setToolTip(QStringLiteral("D617 ★B"));
  connect(d617BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d617BBtn);
  auto* d618BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅳ"), this);
  d618BBtn->setToolTip(QStringLiteral("D618 ★B"));
  connect(d618BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d618BBtn);
  auto* d619BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅳ"), this);
  d619BBtn->setToolTip(QStringLiteral("D619 ★B"));
  connect(d619BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d619BBtn);
  auto* d620BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅳ"), this);
  d620BBtn->setToolTip(QStringLiteral("D620 ★B"));
  connect(d620BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d620BBtn);
  auto* d621BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅳ"), this);
  d621BBtn->setToolTip(QStringLiteral("D621 ★B"));
  connect(d621BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d621BBtn);

  // D622–D701 ★B
  auto* d622BBtn = new QPushButton(QStringLiteral("冻全部有组Ⅴ"), this);
  d622BBtn->setToolTip(QStringLiteral("D622 ★B"));
  connect(d622BBtn, &QPushButton::clicked, this, [this]() { emit nlD622BRequested(); });
  addTableMenuBtn(d622BBtn);
  auto* d623BBtn = new QPushButton(QStringLiteral("解冻全部有组Ⅴ"), this);
  d623BBtn->setToolTip(QStringLiteral("D623 ★B"));
  connect(d623BBtn, &QPushButton::clicked, this, [this]() { emit nlD623BRequested(); });
  addTableMenuBtn(d623BBtn);
  auto* d624BBtn = new QPushButton(QStringLiteral("冻全部无组Ⅴ"), this);
  d624BBtn->setToolTip(QStringLiteral("D624 ★B"));
  connect(d624BBtn, &QPushButton::clicked, this, [this]() { emit nlD624BRequested(); });
  addTableMenuBtn(d624BBtn);
  auto* d625BBtn = new QPushButton(QStringLiteral("解冻全部无组Ⅴ"), this);
  d625BBtn->setToolTip(QStringLiteral("D625 ★B"));
  connect(d625BBtn, &QPushButton::clicked, this, [this]() { emit nlD625BRequested(); });
  addTableMenuBtn(d625BBtn);
  auto* d626BBtn = new QPushButton(QStringLiteral("冻全部有备注Ⅴ"), this);
  d626BBtn->setToolTip(QStringLiteral("D626 ★B"));
  connect(d626BBtn, &QPushButton::clicked, this, [this]() { emit nlD626BRequested(); });
  addTableMenuBtn(d626BBtn);
  auto* d627BBtn = new QPushButton(QStringLiteral("解冻全部有备注Ⅴ"), this);
  d627BBtn->setToolTip(QStringLiteral("D627 ★B"));
  connect(d627BBtn, &QPushButton::clicked, this, [this]() { emit nlD627BRequested(); });
  addTableMenuBtn(d627BBtn);
  auto* d628BBtn = new QPushButton(QStringLiteral("冻全部无备注Ⅴ"), this);
  d628BBtn->setToolTip(QStringLiteral("D628 ★B"));
  connect(d628BBtn, &QPushButton::clicked, this, [this]() { emit nlD628BRequested(); });
  addTableMenuBtn(d628BBtn);
  auto* d629BBtn = new QPushButton(QStringLiteral("解冻全部无备注Ⅴ"), this);
  d629BBtn->setToolTip(QStringLiteral("D629 ★B"));
  connect(d629BBtn, &QPushButton::clicked, this, [this]() { emit nlD629BRequested(); });
  addTableMenuBtn(d629BBtn);
  auto* d630BBtn = new QPushButton(QStringLiteral("冻全部有指针Ⅴ"), this);
  d630BBtn->setToolTip(QStringLiteral("D630 ★B"));
  connect(d630BBtn, &QPushButton::clicked, this, [this]() { emit nlD630BRequested(); });
  addTableMenuBtn(d630BBtn);
  auto* d631BBtn = new QPushButton(QStringLiteral("解冻全部有指针Ⅴ"), this);
  d631BBtn->setToolTip(QStringLiteral("D631 ★B"));
  connect(d631BBtn, &QPushButton::clicked, this, [this]() { emit nlD631BRequested(); });
  addTableMenuBtn(d631BBtn);
  auto* d632BBtn = new QPushButton(QStringLiteral("冻全部无指针Ⅴ"), this);
  d632BBtn->setToolTip(QStringLiteral("D632 ★B"));
  connect(d632BBtn, &QPushButton::clicked, this, [this]() { emit nlD632BRequested(); });
  addTableMenuBtn(d632BBtn);
  auto* d633BBtn = new QPushButton(QStringLiteral("解冻全部无指针Ⅴ"), this);
  d633BBtn->setToolTip(QStringLiteral("D633 ★B"));
  connect(d633BBtn, &QPushButton::clicked, this, [this]() { emit nlD633BRequested(); });
  addTableMenuBtn(d633BBtn);
  auto* d634BBtn = new QPushButton(QStringLiteral("清空全部备注Ⅴ"), this);
  d634BBtn->setToolTip(QStringLiteral("D634 ★B"));
  connect(d634BBtn, &QPushButton::clicked, this, [this]() { emit nlD634BRequested(); });
  addTableMenuBtn(d634BBtn);
  auto* d635BBtn = new QPushButton(QStringLiteral("清空全部分组Ⅴ"), this);
  d635BBtn->setToolTip(QStringLiteral("D635 ★B"));
  connect(d635BBtn, &QPushButton::clicked, this, [this]() { emit nlD635BRequested(); });
  addTableMenuBtn(d635BBtn);
  auto* d636BBtn = new QPushButton(QStringLiteral("删除全部冻结Ⅴ"), this);
  d636BBtn->setToolTip(QStringLiteral("D636 ★B"));
  connect(d636BBtn, &QPushButton::clicked, this, [this]() { emit nlD636BRequested(); });
  addTableMenuBtn(d636BBtn);
  auto* d637BBtn = new QPushButton(QStringLiteral("删除全部未冻Ⅴ"), this);
  d637BBtn->setToolTip(QStringLiteral("D637 ★B"));
  connect(d637BBtn, &QPushButton::clicked, this, [this]() { emit nlD637BRequested(); });
  addTableMenuBtn(d637BBtn);
  auto* d638BBtn = new QPushButton(QStringLiteral("删除全部无备注Ⅴ"), this);
  d638BBtn->setToolTip(QStringLiteral("D638 ★B"));
  connect(d638BBtn, &QPushButton::clicked, this, [this]() { emit nlD638BRequested(); });
  addTableMenuBtn(d638BBtn);
  auto* d639BBtn = new QPushButton(QStringLiteral("删除全部无组Ⅴ"), this);
  d639BBtn->setToolTip(QStringLiteral("D639 ★B"));
  connect(d639BBtn, &QPushButton::clicked, this, [this]() { emit nlD639BRequested(); });
  addTableMenuBtn(d639BBtn);
  auto* d640BBtn = new QPushButton(QStringLiteral("删除全部指针Ⅴ"), this);
  d640BBtn->setToolTip(QStringLiteral("D640 ★B"));
  connect(d640BBtn, &QPushButton::clicked, this, [this]() { emit nlD640BRequested(); });
  addTableMenuBtn(d640BBtn);
  auto* d641BBtn = new QPushButton(QStringLiteral("删除全部非指针Ⅴ"), this);
  d641BBtn->setToolTip(QStringLiteral("D641 ★B"));
  connect(d641BBtn, &QPushButton::clicked, this, [this]() { emit nlD641BRequested(); });
  addTableMenuBtn(d641BBtn);
  auto* d642BBtn = new QPushButton(QStringLiteral("全表备注 note5"), this);
  d642BBtn->setToolTip(QStringLiteral("D642 ★B"));
  connect(d642BBtn, &QPushButton::clicked, this, [this]() { emit nlD642BRequested(); });
  addTableMenuBtn(d642BBtn);
  auto* d643BBtn = new QPushButton(QStringLiteral("全表分组 grp5"), this);
  d643BBtn->setToolTip(QStringLiteral("D643 ★B"));
  connect(d643BBtn, &QPushButton::clicked, this, [this]() { emit nlD643BRequested(); });
  addTableMenuBtn(d643BBtn);
  auto* d644BBtn = new QPushButton(QStringLiteral("清空指针基Ⅴ"), this);
  d644BBtn->setToolTip(QStringLiteral("D644 ★B"));
  connect(d644BBtn, &QPushButton::clicked, this, [this]() { emit nlD644BRequested(); });
  addTableMenuBtn(d644BBtn);
  auto* d645BBtn = new QPushButton(QStringLiteral("全部标指针基Ⅴ"), this);
  d645BBtn->setToolTip(QStringLiteral("D645 ★B"));
  connect(d645BBtn, &QPushButton::clicked, this, [this]() { emit nlD645BRequested(); });
  addTableMenuBtn(d645BBtn);
  auto* d646BBtn = new QPushButton(QStringLiteral("全部清指针基Ⅴ"), this);
  d646BBtn->setToolTip(QStringLiteral("D646 ★B"));
  connect(d646BBtn, &QPushButton::clicked, this, [this]() { emit nlD646BRequested(); });
  addTableMenuBtn(d646BBtn);
  auto* d647BBtn = new QPushButton(QStringLiteral("冻有组无备注Ⅴ"), this);
  d647BBtn->setToolTip(QStringLiteral("D647 ★B"));
  connect(d647BBtn, &QPushButton::clicked, this, [this]() { emit nlD647BRequested(); });
  addTableMenuBtn(d647BBtn);
  auto* d648BBtn = new QPushButton(QStringLiteral("解冻有组无备注Ⅴ"), this);
  d648BBtn->setToolTip(QStringLiteral("D648 ★B"));
  connect(d648BBtn, &QPushButton::clicked, this, [this]() { emit nlD648BRequested(); });
  addTableMenuBtn(d648BBtn);
  auto* d649BBtn = new QPushButton(QStringLiteral("冻无组有备注Ⅴ"), this);
  d649BBtn->setToolTip(QStringLiteral("D649 ★B"));
  connect(d649BBtn, &QPushButton::clicked, this, [this]() { emit nlD649BRequested(); });
  addTableMenuBtn(d649BBtn);
  auto* d650BBtn = new QPushButton(QStringLiteral("解冻无组有备注Ⅴ"), this);
  d650BBtn->setToolTip(QStringLiteral("D650 ★B"));
  connect(d650BBtn, &QPushButton::clicked, this, [this]() { emit nlD650BRequested(); });
  addTableMenuBtn(d650BBtn);
  auto* d651BBtn = new QPushButton(QStringLiteral("冻有指针无组Ⅴ"), this);
  d651BBtn->setToolTip(QStringLiteral("D651 ★B"));
  connect(d651BBtn, &QPushButton::clicked, this, [this]() { emit nlD651BRequested(); });
  addTableMenuBtn(d651BBtn);
  auto* d652BBtn = new QPushButton(QStringLiteral("解冻有指针无组Ⅴ"), this);
  d652BBtn->setToolTip(QStringLiteral("D652 ★B"));
  connect(d652BBtn, &QPushButton::clicked, this, [this]() { emit nlD652BRequested(); });
  addTableMenuBtn(d652BBtn);
  auto* d653BBtn = new QPushButton(QStringLiteral("冻无指针有组Ⅴ"), this);
  d653BBtn->setToolTip(QStringLiteral("D653 ★B"));
  connect(d653BBtn, &QPushButton::clicked, this, [this]() { emit nlD653BRequested(); });
  addTableMenuBtn(d653BBtn);
  auto* d654BBtn = new QPushButton(QStringLiteral("解冻无指针有组Ⅴ"), this);
  d654BBtn->setToolTip(QStringLiteral("D654 ★B"));
  connect(d654BBtn, &QPushButton::clicked, this, [this]() { emit nlD654BRequested(); });
  addTableMenuBtn(d654BBtn);
  auto* d655BBtn = new QPushButton(QStringLiteral("冻有指针无备注Ⅴ"), this);
  d655BBtn->setToolTip(QStringLiteral("D655 ★B"));
  connect(d655BBtn, &QPushButton::clicked, this, [this]() { emit nlD655BRequested(); });
  addTableMenuBtn(d655BBtn);
  auto* d656BBtn = new QPushButton(QStringLiteral("解冻有指针无备注Ⅴ"), this);
  d656BBtn->setToolTip(QStringLiteral("D656 ★B"));
  connect(d656BBtn, &QPushButton::clicked, this, [this]() { emit nlD656BRequested(); });
  addTableMenuBtn(d656BBtn);
  auto* d657BBtn = new QPushButton(QStringLiteral("冻无指针有备注Ⅴ"), this);
  d657BBtn->setToolTip(QStringLiteral("D657 ★B"));
  connect(d657BBtn, &QPushButton::clicked, this, [this]() { emit nlD657BRequested(); });
  addTableMenuBtn(d657BBtn);
  auto* d658BBtn = new QPushButton(QStringLiteral("解冻无指针有备注Ⅴ"), this);
  d658BBtn->setToolTip(QStringLiteral("D658 ★B"));
  connect(d658BBtn, &QPushButton::clicked, this, [this]() { emit nlD658BRequested(); });
  addTableMenuBtn(d658BBtn);
  auto* d659BBtn = new QPushButton(QStringLiteral("冻行备注 f5"), this);
  d659BBtn->setToolTip(QStringLiteral("D659 ★B"));
  connect(d659BBtn, &QPushButton::clicked, this, [this]() { emit nlD659BRequested(); });
  addTableMenuBtn(d659BBtn);
  auto* d660BBtn = new QPushButton(QStringLiteral("未冻备注 uf5"), this);
  d660BBtn->setToolTip(QStringLiteral("D660 ★B"));
  connect(d660BBtn, &QPushButton::clicked, this, [this]() { emit nlD660BRequested(); });
  addTableMenuBtn(d660BBtn);
  auto* d661BBtn = new QPushButton(QStringLiteral("冻行分组 fg5"), this);
  d661BBtn->setToolTip(QStringLiteral("D661 ★B"));
  connect(d661BBtn, &QPushButton::clicked, this, [this]() { emit nlD661BRequested(); });
  addTableMenuBtn(d661BBtn);
  auto* d662BBtn = new QPushButton(QStringLiteral("未冻分组 ufg5"), this);
  d662BBtn->setToolTip(QStringLiteral("D662 ★B"));
  connect(d662BBtn, &QPushButton::clicked, this, [this]() { emit nlD662BRequested(); });
  addTableMenuBtn(d662BBtn);
  auto* d663BBtn = new QPushButton(QStringLiteral("有组备注 g5"), this);
  d663BBtn->setToolTip(QStringLiteral("D663 ★B"));
  connect(d663BBtn, &QPushButton::clicked, this, [this]() { emit nlD663BRequested(); });
  addTableMenuBtn(d663BBtn);
  auto* d664BBtn = new QPushButton(QStringLiteral("无组备注 ug5"), this);
  d664BBtn->setToolTip(QStringLiteral("D664 ★B"));
  connect(d664BBtn, &QPushButton::clicked, this, [this]() { emit nlD664BRequested(); });
  addTableMenuBtn(d664BBtn);
  auto* d665BBtn = new QPushButton(QStringLiteral("有备注分组 d5"), this);
  d665BBtn->setToolTip(QStringLiteral("D665 ★B"));
  connect(d665BBtn, &QPushButton::clicked, this, [this]() { emit nlD665BRequested(); });
  addTableMenuBtn(d665BBtn);
  auto* d666BBtn = new QPushButton(QStringLiteral("无备注分组 nd5"), this);
  d666BBtn->setToolTip(QStringLiteral("D666 ★B"));
  connect(d666BBtn, &QPushButton::clicked, this, [this]() { emit nlD666BRequested(); });
  addTableMenuBtn(d666BBtn);
  auto* d667BBtn = new QPushButton(QStringLiteral("删冻有备注Ⅴ"), this);
  d667BBtn->setToolTip(QStringLiteral("D667 ★B"));
  connect(d667BBtn, &QPushButton::clicked, this, [this]() { emit nlD667BRequested(); });
  addTableMenuBtn(d667BBtn);
  auto* d668BBtn = new QPushButton(QStringLiteral("删未冻无备注Ⅴ"), this);
  d668BBtn->setToolTip(QStringLiteral("D668 ★B"));
  connect(d668BBtn, &QPushButton::clicked, this, [this]() { emit nlD668BRequested(); });
  addTableMenuBtn(d668BBtn);
  auto* d669BBtn = new QPushButton(QStringLiteral("删冻有组Ⅴ"), this);
  d669BBtn->setToolTip(QStringLiteral("D669 ★B"));
  connect(d669BBtn, &QPushButton::clicked, this, [this]() { emit nlD669BRequested(); });
  addTableMenuBtn(d669BBtn);
  auto* d670BBtn = new QPushButton(QStringLiteral("删未冻无组Ⅴ"), this);
  d670BBtn->setToolTip(QStringLiteral("D670 ★B"));
  connect(d670BBtn, &QPushButton::clicked, this, [this]() { emit nlD670BRequested(); });
  addTableMenuBtn(d670BBtn);
  auto* d671BBtn = new QPushButton(QStringLiteral("导出冻行Ⅴ"), this);
  d671BBtn->setToolTip(QStringLiteral("D671 ★B"));
  connect(d671BBtn, &QPushButton::clicked, this, [this]() { emit nlD671BRequested(); });
  addTableMenuBtn(d671BBtn);
  auto* d672BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅴ"), this);
  d672BBtn->setToolTip(QStringLiteral("D672 ★B"));
  connect(d672BBtn, &QPushButton::clicked, this, [this]() { emit nlD672BRequested(); });
  addTableMenuBtn(d672BBtn);
  auto* d673BBtn = new QPushButton(QStringLiteral("导出有组行Ⅴ"), this);
  d673BBtn->setToolTip(QStringLiteral("D673 ★B"));
  connect(d673BBtn, &QPushButton::clicked, this, [this]() { emit nlD673BRequested(); });
  addTableMenuBtn(d673BBtn);
  auto* d674BBtn = new QPushButton(QStringLiteral("复制无组行Ⅴ"), this);
  d674BBtn->setToolTip(QStringLiteral("D674 ★B"));
  connect(d674BBtn, &QPushButton::clicked, this, [this]() { emit nlD674BRequested(); });
  addTableMenuBtn(d674BBtn);
  auto* d675BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅴ"), this);
  d675BBtn->setToolTip(QStringLiteral("D675 ★B"));
  connect(d675BBtn, &QPushButton::clicked, this, [this]() { emit nlD675BRequested(); });
  addTableMenuBtn(d675BBtn);
  auto* d676BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅴ"), this);
  d676BBtn->setToolTip(QStringLiteral("D676 ★B"));
  connect(d676BBtn, &QPushButton::clicked, this, [this]() { emit nlD676BRequested(); });
  addTableMenuBtn(d676BBtn);
  auto* d677BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅴ"), this);
  d677BBtn->setToolTip(QStringLiteral("D677 ★B"));
  connect(d677BBtn, &QPushButton::clicked, this, [this]() { emit nlD677BRequested(); });
  addTableMenuBtn(d677BBtn);
  auto* d678BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅴ"), this);
  d678BBtn->setToolTip(QStringLiteral("D678 ★B"));
  connect(d678BBtn, &QPushButton::clicked, this, [this]() { emit nlD678BRequested(); });
  addTableMenuBtn(d678BBtn);
  auto* d679BBtn = new QPushButton(QStringLiteral("导出冻有组行Ⅴ"), this);
  d679BBtn->setToolTip(QStringLiteral("D679 ★B"));
  connect(d679BBtn, &QPushButton::clicked, this, [this]() { emit nlD679BRequested(); });
  addTableMenuBtn(d679BBtn);
  auto* d680BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅴ"), this);
  d680BBtn->setToolTip(QStringLiteral("D680 ★B"));
  connect(d680BBtn, &QPushButton::clicked, this, [this]() { emit nlD680BRequested(); });
  addTableMenuBtn(d680BBtn);
  auto* d681BBtn = new QPushButton(QStringLiteral("导出冻有备注址Ⅴ"), this);
  d681BBtn->setToolTip(QStringLiteral("D681 ★B"));
  connect(d681BBtn, &QPushButton::clicked, this, [this]() { emit nlD681BRequested(); });
  addTableMenuBtn(d681BBtn);
  auto* d682BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅴ"), this);
  d682BBtn->setToolTip(QStringLiteral("D682 ★B"));
  connect(d682BBtn, &QPushButton::clicked, this, [this]() { emit nlD682BRequested(); });
  addTableMenuBtn(d682BBtn);
  auto* d683BBtn = new QPushButton(QStringLiteral("导出指针有组址Ⅴ"), this);
  d683BBtn->setToolTip(QStringLiteral("D683 ★B"));
  connect(d683BBtn, &QPushButton::clicked, this, [this]() { emit nlD683BRequested(); });
  addTableMenuBtn(d683BBtn);
  auto* d684BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅴ"), this);
  d684BBtn->setToolTip(QStringLiteral("D684 ★B"));
  connect(d684BBtn, &QPushButton::clicked, this, [this]() { emit nlD684BRequested(); });
  addTableMenuBtn(d684BBtn);
  auto* d685BBtn = new QPushButton(QStringLiteral("导出冻有指针行Ⅴ"), this);
  d685BBtn->setToolTip(QStringLiteral("D685 ★B"));
  connect(d685BBtn, &QPushButton::clicked, this, [this]() { emit nlD685BRequested(); });
  addTableMenuBtn(d685BBtn);
  auto* d686BBtn = new QPushButton(QStringLiteral("复制未冻无指针行Ⅴ"), this);
  d686BBtn->setToolTip(QStringLiteral("D686 ★B"));
  connect(d686BBtn, &QPushButton::clicked, this, [this]() { emit nlD686BRequested(); });
  addTableMenuBtn(d686BBtn);
  auto* d687BBtn = new QPushButton(QStringLiteral("仅冻Ⅴ"), this);
  d687BBtn->setToolTip(QStringLiteral("D687 ★B"));
  connect(d687BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d687BBtn);
  auto* d688BBtn = new QPushButton(QStringLiteral("仅未冻Ⅴ"), this);
  d688BBtn->setToolTip(QStringLiteral("D688 ★B"));
  connect(d688BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d688BBtn);
  auto* d689BBtn = new QPushButton(QStringLiteral("仅有组Ⅴ"), this);
  d689BBtn->setToolTip(QStringLiteral("D689 ★B"));
  connect(d689BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d689BBtn);
  auto* d690BBtn = new QPushButton(QStringLiteral("仅无组Ⅴ"), this);
  d690BBtn->setToolTip(QStringLiteral("D690 ★B"));
  connect(d690BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d690BBtn);
  auto* d691BBtn = new QPushButton(QStringLiteral("仅有备注Ⅴ"), this);
  d691BBtn->setToolTip(QStringLiteral("D691 ★B"));
  connect(d691BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d691BBtn);
  auto* d692BBtn = new QPushButton(QStringLiteral("仅无备注Ⅴ"), this);
  d692BBtn->setToolTip(QStringLiteral("D692 ★B"));
  connect(d692BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d692BBtn);
  auto* d693BBtn = new QPushButton(QStringLiteral("仅有指针Ⅴ"), this);
  d693BBtn->setToolTip(QStringLiteral("D693 ★B"));
  connect(d693BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d693BBtn);
  auto* d694BBtn = new QPushButton(QStringLiteral("仅无指针Ⅴ"), this);
  d694BBtn->setToolTip(QStringLiteral("D694 ★B"));
  connect(d694BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d694BBtn);
  auto* d695BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅴ"), this);
  d695BBtn->setToolTip(QStringLiteral("D695 ★B"));
  connect(d695BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d695BBtn);
  auto* d696BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅴ"), this);
  d696BBtn->setToolTip(QStringLiteral("D696 ★B"));
  connect(d696BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d696BBtn);
  auto* d697BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅴ"), this);
  d697BBtn->setToolTip(QStringLiteral("D697 ★B"));
  connect(d697BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d697BBtn);
  auto* d698BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅴ"), this);
  d698BBtn->setToolTip(QStringLiteral("D698 ★B"));
  connect(d698BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d698BBtn);
  auto* d699BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅴ"), this);
  d699BBtn->setToolTip(QStringLiteral("D699 ★B"));
  connect(d699BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d699BBtn);
  auto* d700BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅴ"), this);
  d700BBtn->setToolTip(QStringLiteral("D700 ★B"));
  connect(d700BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d700BBtn);
  auto* d701BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅴ"), this);
  d701BBtn->setToolTip(QStringLiteral("D701 ★B"));
  connect(d701BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d701BBtn);

  // D702–D781 ★B
  auto* d702BBtn = new QPushButton(QStringLiteral("冻全部有组Ⅵ"), this);
  d702BBtn->setToolTip(QStringLiteral("D702 ★B"));
  connect(d702BBtn, &QPushButton::clicked, this, [this]() { emit nlD702BRequested(); });
  addTableMenuBtn(d702BBtn);
  auto* d703BBtn = new QPushButton(QStringLiteral("解冻全部有组Ⅵ"), this);
  d703BBtn->setToolTip(QStringLiteral("D703 ★B"));
  connect(d703BBtn, &QPushButton::clicked, this, [this]() { emit nlD703BRequested(); });
  addTableMenuBtn(d703BBtn);
  auto* d704BBtn = new QPushButton(QStringLiteral("冻全部无组Ⅵ"), this);
  d704BBtn->setToolTip(QStringLiteral("D704 ★B"));
  connect(d704BBtn, &QPushButton::clicked, this, [this]() { emit nlD704BRequested(); });
  addTableMenuBtn(d704BBtn);
  auto* d705BBtn = new QPushButton(QStringLiteral("解冻全部无组Ⅵ"), this);
  d705BBtn->setToolTip(QStringLiteral("D705 ★B"));
  connect(d705BBtn, &QPushButton::clicked, this, [this]() { emit nlD705BRequested(); });
  addTableMenuBtn(d705BBtn);
  auto* d706BBtn = new QPushButton(QStringLiteral("冻全部有备注Ⅵ"), this);
  d706BBtn->setToolTip(QStringLiteral("D706 ★B"));
  connect(d706BBtn, &QPushButton::clicked, this, [this]() { emit nlD706BRequested(); });
  addTableMenuBtn(d706BBtn);
  auto* d707BBtn = new QPushButton(QStringLiteral("解冻全部有备注Ⅵ"), this);
  d707BBtn->setToolTip(QStringLiteral("D707 ★B"));
  connect(d707BBtn, &QPushButton::clicked, this, [this]() { emit nlD707BRequested(); });
  addTableMenuBtn(d707BBtn);
  auto* d708BBtn = new QPushButton(QStringLiteral("冻全部无备注Ⅵ"), this);
  d708BBtn->setToolTip(QStringLiteral("D708 ★B"));
  connect(d708BBtn, &QPushButton::clicked, this, [this]() { emit nlD708BRequested(); });
  addTableMenuBtn(d708BBtn);
  auto* d709BBtn = new QPushButton(QStringLiteral("解冻全部无备注Ⅵ"), this);
  d709BBtn->setToolTip(QStringLiteral("D709 ★B"));
  connect(d709BBtn, &QPushButton::clicked, this, [this]() { emit nlD709BRequested(); });
  addTableMenuBtn(d709BBtn);
  auto* d710BBtn = new QPushButton(QStringLiteral("冻全部有指针Ⅵ"), this);
  d710BBtn->setToolTip(QStringLiteral("D710 ★B"));
  connect(d710BBtn, &QPushButton::clicked, this, [this]() { emit nlD710BRequested(); });
  addTableMenuBtn(d710BBtn);
  auto* d711BBtn = new QPushButton(QStringLiteral("解冻全部有指针Ⅵ"), this);
  d711BBtn->setToolTip(QStringLiteral("D711 ★B"));
  connect(d711BBtn, &QPushButton::clicked, this, [this]() { emit nlD711BRequested(); });
  addTableMenuBtn(d711BBtn);
  auto* d712BBtn = new QPushButton(QStringLiteral("冻全部无指针Ⅵ"), this);
  d712BBtn->setToolTip(QStringLiteral("D712 ★B"));
  connect(d712BBtn, &QPushButton::clicked, this, [this]() { emit nlD712BRequested(); });
  addTableMenuBtn(d712BBtn);
  auto* d713BBtn = new QPushButton(QStringLiteral("解冻全部无指针Ⅵ"), this);
  d713BBtn->setToolTip(QStringLiteral("D713 ★B"));
  connect(d713BBtn, &QPushButton::clicked, this, [this]() { emit nlD713BRequested(); });
  addTableMenuBtn(d713BBtn);
  auto* d714BBtn = new QPushButton(QStringLiteral("清空全部备注Ⅵ"), this);
  d714BBtn->setToolTip(QStringLiteral("D714 ★B"));
  connect(d714BBtn, &QPushButton::clicked, this, [this]() { emit nlD714BRequested(); });
  addTableMenuBtn(d714BBtn);
  auto* d715BBtn = new QPushButton(QStringLiteral("清空全部分组Ⅵ"), this);
  d715BBtn->setToolTip(QStringLiteral("D715 ★B"));
  connect(d715BBtn, &QPushButton::clicked, this, [this]() { emit nlD715BRequested(); });
  addTableMenuBtn(d715BBtn);
  auto* d716BBtn = new QPushButton(QStringLiteral("删除全部冻结Ⅵ"), this);
  d716BBtn->setToolTip(QStringLiteral("D716 ★B"));
  connect(d716BBtn, &QPushButton::clicked, this, [this]() { emit nlD716BRequested(); });
  addTableMenuBtn(d716BBtn);
  auto* d717BBtn = new QPushButton(QStringLiteral("删除全部未冻Ⅵ"), this);
  d717BBtn->setToolTip(QStringLiteral("D717 ★B"));
  connect(d717BBtn, &QPushButton::clicked, this, [this]() { emit nlD717BRequested(); });
  addTableMenuBtn(d717BBtn);
  auto* d718BBtn = new QPushButton(QStringLiteral("删除全部无备注Ⅵ"), this);
  d718BBtn->setToolTip(QStringLiteral("D718 ★B"));
  connect(d718BBtn, &QPushButton::clicked, this, [this]() { emit nlD718BRequested(); });
  addTableMenuBtn(d718BBtn);
  auto* d719BBtn = new QPushButton(QStringLiteral("删除全部无组Ⅵ"), this);
  d719BBtn->setToolTip(QStringLiteral("D719 ★B"));
  connect(d719BBtn, &QPushButton::clicked, this, [this]() { emit nlD719BRequested(); });
  addTableMenuBtn(d719BBtn);
  auto* d720BBtn = new QPushButton(QStringLiteral("删除全部指针Ⅵ"), this);
  d720BBtn->setToolTip(QStringLiteral("D720 ★B"));
  connect(d720BBtn, &QPushButton::clicked, this, [this]() { emit nlD720BRequested(); });
  addTableMenuBtn(d720BBtn);
  auto* d721BBtn = new QPushButton(QStringLiteral("删除全部非指针Ⅵ"), this);
  d721BBtn->setToolTip(QStringLiteral("D721 ★B"));
  connect(d721BBtn, &QPushButton::clicked, this, [this]() { emit nlD721BRequested(); });
  addTableMenuBtn(d721BBtn);
  auto* d722BBtn = new QPushButton(QStringLiteral("全表备注 note6"), this);
  d722BBtn->setToolTip(QStringLiteral("D722 ★B"));
  connect(d722BBtn, &QPushButton::clicked, this, [this]() { emit nlD722BRequested(); });
  addTableMenuBtn(d722BBtn);
  auto* d723BBtn = new QPushButton(QStringLiteral("全表分组 grp6"), this);
  d723BBtn->setToolTip(QStringLiteral("D723 ★B"));
  connect(d723BBtn, &QPushButton::clicked, this, [this]() { emit nlD723BRequested(); });
  addTableMenuBtn(d723BBtn);
  auto* d724BBtn = new QPushButton(QStringLiteral("清空指针基Ⅵ"), this);
  d724BBtn->setToolTip(QStringLiteral("D724 ★B"));
  connect(d724BBtn, &QPushButton::clicked, this, [this]() { emit nlD724BRequested(); });
  addTableMenuBtn(d724BBtn);
  auto* d725BBtn = new QPushButton(QStringLiteral("全部标指针基Ⅵ"), this);
  d725BBtn->setToolTip(QStringLiteral("D725 ★B"));
  connect(d725BBtn, &QPushButton::clicked, this, [this]() { emit nlD725BRequested(); });
  addTableMenuBtn(d725BBtn);
  auto* d726BBtn = new QPushButton(QStringLiteral("全部清指针基Ⅵ"), this);
  d726BBtn->setToolTip(QStringLiteral("D726 ★B"));
  connect(d726BBtn, &QPushButton::clicked, this, [this]() { emit nlD726BRequested(); });
  addTableMenuBtn(d726BBtn);
  auto* d727BBtn = new QPushButton(QStringLiteral("冻有组无备注Ⅵ"), this);
  d727BBtn->setToolTip(QStringLiteral("D727 ★B"));
  connect(d727BBtn, &QPushButton::clicked, this, [this]() { emit nlD727BRequested(); });
  addTableMenuBtn(d727BBtn);
  auto* d728BBtn = new QPushButton(QStringLiteral("解冻有组无备注Ⅵ"), this);
  d728BBtn->setToolTip(QStringLiteral("D728 ★B"));
  connect(d728BBtn, &QPushButton::clicked, this, [this]() { emit nlD728BRequested(); });
  addTableMenuBtn(d728BBtn);
  auto* d729BBtn = new QPushButton(QStringLiteral("冻无组有备注Ⅵ"), this);
  d729BBtn->setToolTip(QStringLiteral("D729 ★B"));
  connect(d729BBtn, &QPushButton::clicked, this, [this]() { emit nlD729BRequested(); });
  addTableMenuBtn(d729BBtn);
  auto* d730BBtn = new QPushButton(QStringLiteral("解冻无组有备注Ⅵ"), this);
  d730BBtn->setToolTip(QStringLiteral("D730 ★B"));
  connect(d730BBtn, &QPushButton::clicked, this, [this]() { emit nlD730BRequested(); });
  addTableMenuBtn(d730BBtn);
  auto* d731BBtn = new QPushButton(QStringLiteral("冻有指针无组Ⅵ"), this);
  d731BBtn->setToolTip(QStringLiteral("D731 ★B"));
  connect(d731BBtn, &QPushButton::clicked, this, [this]() { emit nlD731BRequested(); });
  addTableMenuBtn(d731BBtn);
  auto* d732BBtn = new QPushButton(QStringLiteral("解冻有指针无组Ⅵ"), this);
  d732BBtn->setToolTip(QStringLiteral("D732 ★B"));
  connect(d732BBtn, &QPushButton::clicked, this, [this]() { emit nlD732BRequested(); });
  addTableMenuBtn(d732BBtn);
  auto* d733BBtn = new QPushButton(QStringLiteral("冻无指针有组Ⅵ"), this);
  d733BBtn->setToolTip(QStringLiteral("D733 ★B"));
  connect(d733BBtn, &QPushButton::clicked, this, [this]() { emit nlD733BRequested(); });
  addTableMenuBtn(d733BBtn);
  auto* d734BBtn = new QPushButton(QStringLiteral("解冻无指针有组Ⅵ"), this);
  d734BBtn->setToolTip(QStringLiteral("D734 ★B"));
  connect(d734BBtn, &QPushButton::clicked, this, [this]() { emit nlD734BRequested(); });
  addTableMenuBtn(d734BBtn);
  auto* d735BBtn = new QPushButton(QStringLiteral("冻有指针无备注Ⅵ"), this);
  d735BBtn->setToolTip(QStringLiteral("D735 ★B"));
  connect(d735BBtn, &QPushButton::clicked, this, [this]() { emit nlD735BRequested(); });
  addTableMenuBtn(d735BBtn);
  auto* d736BBtn = new QPushButton(QStringLiteral("解冻有指针无备注Ⅵ"), this);
  d736BBtn->setToolTip(QStringLiteral("D736 ★B"));
  connect(d736BBtn, &QPushButton::clicked, this, [this]() { emit nlD736BRequested(); });
  addTableMenuBtn(d736BBtn);
  auto* d737BBtn = new QPushButton(QStringLiteral("冻无指针有备注Ⅵ"), this);
  d737BBtn->setToolTip(QStringLiteral("D737 ★B"));
  connect(d737BBtn, &QPushButton::clicked, this, [this]() { emit nlD737BRequested(); });
  addTableMenuBtn(d737BBtn);
  auto* d738BBtn = new QPushButton(QStringLiteral("解冻无指针有备注Ⅵ"), this);
  d738BBtn->setToolTip(QStringLiteral("D738 ★B"));
  connect(d738BBtn, &QPushButton::clicked, this, [this]() { emit nlD738BRequested(); });
  addTableMenuBtn(d738BBtn);
  auto* d739BBtn = new QPushButton(QStringLiteral("冻行备注 f6"), this);
  d739BBtn->setToolTip(QStringLiteral("D739 ★B"));
  connect(d739BBtn, &QPushButton::clicked, this, [this]() { emit nlD739BRequested(); });
  addTableMenuBtn(d739BBtn);
  auto* d740BBtn = new QPushButton(QStringLiteral("未冻备注 uf6"), this);
  d740BBtn->setToolTip(QStringLiteral("D740 ★B"));
  connect(d740BBtn, &QPushButton::clicked, this, [this]() { emit nlD740BRequested(); });
  addTableMenuBtn(d740BBtn);
  auto* d741BBtn = new QPushButton(QStringLiteral("冻行分组 fg6"), this);
  d741BBtn->setToolTip(QStringLiteral("D741 ★B"));
  connect(d741BBtn, &QPushButton::clicked, this, [this]() { emit nlD741BRequested(); });
  addTableMenuBtn(d741BBtn);
  auto* d742BBtn = new QPushButton(QStringLiteral("未冻分组 ufg6"), this);
  d742BBtn->setToolTip(QStringLiteral("D742 ★B"));
  connect(d742BBtn, &QPushButton::clicked, this, [this]() { emit nlD742BRequested(); });
  addTableMenuBtn(d742BBtn);
  auto* d743BBtn = new QPushButton(QStringLiteral("有组备注 g6"), this);
  d743BBtn->setToolTip(QStringLiteral("D743 ★B"));
  connect(d743BBtn, &QPushButton::clicked, this, [this]() { emit nlD743BRequested(); });
  addTableMenuBtn(d743BBtn);
  auto* d744BBtn = new QPushButton(QStringLiteral("无组备注 ug6"), this);
  d744BBtn->setToolTip(QStringLiteral("D744 ★B"));
  connect(d744BBtn, &QPushButton::clicked, this, [this]() { emit nlD744BRequested(); });
  addTableMenuBtn(d744BBtn);
  auto* d745BBtn = new QPushButton(QStringLiteral("有备注分组 d6"), this);
  d745BBtn->setToolTip(QStringLiteral("D745 ★B"));
  connect(d745BBtn, &QPushButton::clicked, this, [this]() { emit nlD745BRequested(); });
  addTableMenuBtn(d745BBtn);
  auto* d746BBtn = new QPushButton(QStringLiteral("无备注分组 nd6"), this);
  d746BBtn->setToolTip(QStringLiteral("D746 ★B"));
  connect(d746BBtn, &QPushButton::clicked, this, [this]() { emit nlD746BRequested(); });
  addTableMenuBtn(d746BBtn);
  auto* d747BBtn = new QPushButton(QStringLiteral("删冻有备注Ⅵ"), this);
  d747BBtn->setToolTip(QStringLiteral("D747 ★B"));
  connect(d747BBtn, &QPushButton::clicked, this, [this]() { emit nlD747BRequested(); });
  addTableMenuBtn(d747BBtn);
  auto* d748BBtn = new QPushButton(QStringLiteral("删未冻无备注Ⅵ"), this);
  d748BBtn->setToolTip(QStringLiteral("D748 ★B"));
  connect(d748BBtn, &QPushButton::clicked, this, [this]() { emit nlD748BRequested(); });
  addTableMenuBtn(d748BBtn);
  auto* d749BBtn = new QPushButton(QStringLiteral("删冻有组Ⅵ"), this);
  d749BBtn->setToolTip(QStringLiteral("D749 ★B"));
  connect(d749BBtn, &QPushButton::clicked, this, [this]() { emit nlD749BRequested(); });
  addTableMenuBtn(d749BBtn);
  auto* d750BBtn = new QPushButton(QStringLiteral("删未冻无组Ⅵ"), this);
  d750BBtn->setToolTip(QStringLiteral("D750 ★B"));
  connect(d750BBtn, &QPushButton::clicked, this, [this]() { emit nlD750BRequested(); });
  addTableMenuBtn(d750BBtn);
  auto* d751BBtn = new QPushButton(QStringLiteral("导出冻行Ⅵ"), this);
  d751BBtn->setToolTip(QStringLiteral("D751 ★B"));
  connect(d751BBtn, &QPushButton::clicked, this, [this]() { emit nlD751BRequested(); });
  addTableMenuBtn(d751BBtn);
  auto* d752BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅵ"), this);
  d752BBtn->setToolTip(QStringLiteral("D752 ★B"));
  connect(d752BBtn, &QPushButton::clicked, this, [this]() { emit nlD752BRequested(); });
  addTableMenuBtn(d752BBtn);
  auto* d753BBtn = new QPushButton(QStringLiteral("导出有组行Ⅵ"), this);
  d753BBtn->setToolTip(QStringLiteral("D753 ★B"));
  connect(d753BBtn, &QPushButton::clicked, this, [this]() { emit nlD753BRequested(); });
  addTableMenuBtn(d753BBtn);
  auto* d754BBtn = new QPushButton(QStringLiteral("复制无组行Ⅵ"), this);
  d754BBtn->setToolTip(QStringLiteral("D754 ★B"));
  connect(d754BBtn, &QPushButton::clicked, this, [this]() { emit nlD754BRequested(); });
  addTableMenuBtn(d754BBtn);
  auto* d755BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅵ"), this);
  d755BBtn->setToolTip(QStringLiteral("D755 ★B"));
  connect(d755BBtn, &QPushButton::clicked, this, [this]() { emit nlD755BRequested(); });
  addTableMenuBtn(d755BBtn);
  auto* d756BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅵ"), this);
  d756BBtn->setToolTip(QStringLiteral("D756 ★B"));
  connect(d756BBtn, &QPushButton::clicked, this, [this]() { emit nlD756BRequested(); });
  addTableMenuBtn(d756BBtn);
  auto* d757BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅵ"), this);
  d757BBtn->setToolTip(QStringLiteral("D757 ★B"));
  connect(d757BBtn, &QPushButton::clicked, this, [this]() { emit nlD757BRequested(); });
  addTableMenuBtn(d757BBtn);
  auto* d758BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅵ"), this);
  d758BBtn->setToolTip(QStringLiteral("D758 ★B"));
  connect(d758BBtn, &QPushButton::clicked, this, [this]() { emit nlD758BRequested(); });
  addTableMenuBtn(d758BBtn);
  auto* d759BBtn = new QPushButton(QStringLiteral("导出冻有组行Ⅵ"), this);
  d759BBtn->setToolTip(QStringLiteral("D759 ★B"));
  connect(d759BBtn, &QPushButton::clicked, this, [this]() { emit nlD759BRequested(); });
  addTableMenuBtn(d759BBtn);
  auto* d760BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅵ"), this);
  d760BBtn->setToolTip(QStringLiteral("D760 ★B"));
  connect(d760BBtn, &QPushButton::clicked, this, [this]() { emit nlD760BRequested(); });
  addTableMenuBtn(d760BBtn);
  auto* d761BBtn = new QPushButton(QStringLiteral("导出冻有备注址Ⅵ"), this);
  d761BBtn->setToolTip(QStringLiteral("D761 ★B"));
  connect(d761BBtn, &QPushButton::clicked, this, [this]() { emit nlD761BRequested(); });
  addTableMenuBtn(d761BBtn);
  auto* d762BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅵ"), this);
  d762BBtn->setToolTip(QStringLiteral("D762 ★B"));
  connect(d762BBtn, &QPushButton::clicked, this, [this]() { emit nlD762BRequested(); });
  addTableMenuBtn(d762BBtn);
  auto* d763BBtn = new QPushButton(QStringLiteral("导出指针有组址Ⅵ"), this);
  d763BBtn->setToolTip(QStringLiteral("D763 ★B"));
  connect(d763BBtn, &QPushButton::clicked, this, [this]() { emit nlD763BRequested(); });
  addTableMenuBtn(d763BBtn);
  auto* d764BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅵ"), this);
  d764BBtn->setToolTip(QStringLiteral("D764 ★B"));
  connect(d764BBtn, &QPushButton::clicked, this, [this]() { emit nlD764BRequested(); });
  addTableMenuBtn(d764BBtn);
  auto* d765BBtn = new QPushButton(QStringLiteral("导出冻有指针行Ⅵ"), this);
  d765BBtn->setToolTip(QStringLiteral("D765 ★B"));
  connect(d765BBtn, &QPushButton::clicked, this, [this]() { emit nlD765BRequested(); });
  addTableMenuBtn(d765BBtn);
  auto* d766BBtn = new QPushButton(QStringLiteral("复制未冻无指针行Ⅵ"), this);
  d766BBtn->setToolTip(QStringLiteral("D766 ★B"));
  connect(d766BBtn, &QPushButton::clicked, this, [this]() { emit nlD766BRequested(); });
  addTableMenuBtn(d766BBtn);
  auto* d767BBtn = new QPushButton(QStringLiteral("仅冻Ⅵ"), this);
  d767BBtn->setToolTip(QStringLiteral("D767 ★B"));
  connect(d767BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d767BBtn);
  auto* d768BBtn = new QPushButton(QStringLiteral("仅未冻Ⅵ"), this);
  d768BBtn->setToolTip(QStringLiteral("D768 ★B"));
  connect(d768BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d768BBtn);
  auto* d769BBtn = new QPushButton(QStringLiteral("仅有组Ⅵ"), this);
  d769BBtn->setToolTip(QStringLiteral("D769 ★B"));
  connect(d769BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d769BBtn);
  auto* d770BBtn = new QPushButton(QStringLiteral("仅无组Ⅵ"), this);
  d770BBtn->setToolTip(QStringLiteral("D770 ★B"));
  connect(d770BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d770BBtn);
  auto* d771BBtn = new QPushButton(QStringLiteral("仅有备注Ⅵ"), this);
  d771BBtn->setToolTip(QStringLiteral("D771 ★B"));
  connect(d771BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d771BBtn);
  auto* d772BBtn = new QPushButton(QStringLiteral("仅无备注Ⅵ"), this);
  d772BBtn->setToolTip(QStringLiteral("D772 ★B"));
  connect(d772BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d772BBtn);
  auto* d773BBtn = new QPushButton(QStringLiteral("仅有指针Ⅵ"), this);
  d773BBtn->setToolTip(QStringLiteral("D773 ★B"));
  connect(d773BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d773BBtn);
  auto* d774BBtn = new QPushButton(QStringLiteral("仅无指针Ⅵ"), this);
  d774BBtn->setToolTip(QStringLiteral("D774 ★B"));
  connect(d774BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d774BBtn);
  auto* d775BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅵ"), this);
  d775BBtn->setToolTip(QStringLiteral("D775 ★B"));
  connect(d775BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d775BBtn);
  auto* d776BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅵ"), this);
  d776BBtn->setToolTip(QStringLiteral("D776 ★B"));
  connect(d776BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d776BBtn);
  auto* d777BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅵ"), this);
  d777BBtn->setToolTip(QStringLiteral("D777 ★B"));
  connect(d777BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d777BBtn);
  auto* d778BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅵ"), this);
  d778BBtn->setToolTip(QStringLiteral("D778 ★B"));
  connect(d778BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d778BBtn);
  auto* d779BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅵ"), this);
  d779BBtn->setToolTip(QStringLiteral("D779 ★B"));
  connect(d779BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d779BBtn);
  auto* d780BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅵ"), this);
  d780BBtn->setToolTip(QStringLiteral("D780 ★B"));
  connect(d780BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d780BBtn);
  auto* d781BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅵ"), this);
  d781BBtn->setToolTip(QStringLiteral("D781 ★B"));
  connect(d781BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d781BBtn);

  // D782–D861 ★B
  auto* d782BBtn = new QPushButton(QStringLiteral("冻全部有组Ⅶ"), this);
  d782BBtn->setToolTip(QStringLiteral("D782 ★B"));
  connect(d782BBtn, &QPushButton::clicked, this, [this]() { emit nlD782BRequested(); });
  addTableMenuBtn(d782BBtn);
  auto* d783BBtn = new QPushButton(QStringLiteral("解冻全部有组Ⅶ"), this);
  d783BBtn->setToolTip(QStringLiteral("D783 ★B"));
  connect(d783BBtn, &QPushButton::clicked, this, [this]() { emit nlD783BRequested(); });
  addTableMenuBtn(d783BBtn);
  auto* d784BBtn = new QPushButton(QStringLiteral("冻全部无组Ⅶ"), this);
  d784BBtn->setToolTip(QStringLiteral("D784 ★B"));
  connect(d784BBtn, &QPushButton::clicked, this, [this]() { emit nlD784BRequested(); });
  addTableMenuBtn(d784BBtn);
  auto* d785BBtn = new QPushButton(QStringLiteral("解冻全部无组Ⅶ"), this);
  d785BBtn->setToolTip(QStringLiteral("D785 ★B"));
  connect(d785BBtn, &QPushButton::clicked, this, [this]() { emit nlD785BRequested(); });
  addTableMenuBtn(d785BBtn);
  auto* d786BBtn = new QPushButton(QStringLiteral("冻全部有备注Ⅶ"), this);
  d786BBtn->setToolTip(QStringLiteral("D786 ★B"));
  connect(d786BBtn, &QPushButton::clicked, this, [this]() { emit nlD786BRequested(); });
  addTableMenuBtn(d786BBtn);
  auto* d787BBtn = new QPushButton(QStringLiteral("解冻全部有备注Ⅶ"), this);
  d787BBtn->setToolTip(QStringLiteral("D787 ★B"));
  connect(d787BBtn, &QPushButton::clicked, this, [this]() { emit nlD787BRequested(); });
  addTableMenuBtn(d787BBtn);
  auto* d788BBtn = new QPushButton(QStringLiteral("冻全部无备注Ⅶ"), this);
  d788BBtn->setToolTip(QStringLiteral("D788 ★B"));
  connect(d788BBtn, &QPushButton::clicked, this, [this]() { emit nlD788BRequested(); });
  addTableMenuBtn(d788BBtn);
  auto* d789BBtn = new QPushButton(QStringLiteral("解冻全部无备注Ⅶ"), this);
  d789BBtn->setToolTip(QStringLiteral("D789 ★B"));
  connect(d789BBtn, &QPushButton::clicked, this, [this]() { emit nlD789BRequested(); });
  addTableMenuBtn(d789BBtn);
  auto* d790BBtn = new QPushButton(QStringLiteral("冻全部有指针Ⅶ"), this);
  d790BBtn->setToolTip(QStringLiteral("D790 ★B"));
  connect(d790BBtn, &QPushButton::clicked, this, [this]() { emit nlD790BRequested(); });
  addTableMenuBtn(d790BBtn);
  auto* d791BBtn = new QPushButton(QStringLiteral("解冻全部有指针Ⅶ"), this);
  d791BBtn->setToolTip(QStringLiteral("D791 ★B"));
  connect(d791BBtn, &QPushButton::clicked, this, [this]() { emit nlD791BRequested(); });
  addTableMenuBtn(d791BBtn);
  auto* d792BBtn = new QPushButton(QStringLiteral("冻全部无指针Ⅶ"), this);
  d792BBtn->setToolTip(QStringLiteral("D792 ★B"));
  connect(d792BBtn, &QPushButton::clicked, this, [this]() { emit nlD792BRequested(); });
  addTableMenuBtn(d792BBtn);
  auto* d793BBtn = new QPushButton(QStringLiteral("解冻全部无指针Ⅶ"), this);
  d793BBtn->setToolTip(QStringLiteral("D793 ★B"));
  connect(d793BBtn, &QPushButton::clicked, this, [this]() { emit nlD793BRequested(); });
  addTableMenuBtn(d793BBtn);
  auto* d794BBtn = new QPushButton(QStringLiteral("清空全部备注Ⅶ"), this);
  d794BBtn->setToolTip(QStringLiteral("D794 ★B"));
  connect(d794BBtn, &QPushButton::clicked, this, [this]() { emit nlD794BRequested(); });
  addTableMenuBtn(d794BBtn);
  auto* d795BBtn = new QPushButton(QStringLiteral("清空全部分组Ⅶ"), this);
  d795BBtn->setToolTip(QStringLiteral("D795 ★B"));
  connect(d795BBtn, &QPushButton::clicked, this, [this]() { emit nlD795BRequested(); });
  addTableMenuBtn(d795BBtn);
  auto* d796BBtn = new QPushButton(QStringLiteral("删除全部冻结Ⅶ"), this);
  d796BBtn->setToolTip(QStringLiteral("D796 ★B"));
  connect(d796BBtn, &QPushButton::clicked, this, [this]() { emit nlD796BRequested(); });
  addTableMenuBtn(d796BBtn);
  auto* d797BBtn = new QPushButton(QStringLiteral("删除全部未冻Ⅶ"), this);
  d797BBtn->setToolTip(QStringLiteral("D797 ★B"));
  connect(d797BBtn, &QPushButton::clicked, this, [this]() { emit nlD797BRequested(); });
  addTableMenuBtn(d797BBtn);
  auto* d798BBtn = new QPushButton(QStringLiteral("删除全部无备注Ⅶ"), this);
  d798BBtn->setToolTip(QStringLiteral("D798 ★B"));
  connect(d798BBtn, &QPushButton::clicked, this, [this]() { emit nlD798BRequested(); });
  addTableMenuBtn(d798BBtn);
  auto* d799BBtn = new QPushButton(QStringLiteral("删除全部无组Ⅶ"), this);
  d799BBtn->setToolTip(QStringLiteral("D799 ★B"));
  connect(d799BBtn, &QPushButton::clicked, this, [this]() { emit nlD799BRequested(); });
  addTableMenuBtn(d799BBtn);
  auto* d800BBtn = new QPushButton(QStringLiteral("删除全部指针Ⅶ"), this);
  d800BBtn->setToolTip(QStringLiteral("D800 ★B"));
  connect(d800BBtn, &QPushButton::clicked, this, [this]() { emit nlD800BRequested(); });
  addTableMenuBtn(d800BBtn);
  auto* d801BBtn = new QPushButton(QStringLiteral("删除全部非指针Ⅶ"), this);
  d801BBtn->setToolTip(QStringLiteral("D801 ★B"));
  connect(d801BBtn, &QPushButton::clicked, this, [this]() { emit nlD801BRequested(); });
  addTableMenuBtn(d801BBtn);
  auto* d802BBtn = new QPushButton(QStringLiteral("全表备注 note7"), this);
  d802BBtn->setToolTip(QStringLiteral("D802 ★B"));
  connect(d802BBtn, &QPushButton::clicked, this, [this]() { emit nlD802BRequested(); });
  addTableMenuBtn(d802BBtn);
  auto* d803BBtn = new QPushButton(QStringLiteral("全表分组 grp7"), this);
  d803BBtn->setToolTip(QStringLiteral("D803 ★B"));
  connect(d803BBtn, &QPushButton::clicked, this, [this]() { emit nlD803BRequested(); });
  addTableMenuBtn(d803BBtn);
  auto* d804BBtn = new QPushButton(QStringLiteral("清空指针基Ⅶ"), this);
  d804BBtn->setToolTip(QStringLiteral("D804 ★B"));
  connect(d804BBtn, &QPushButton::clicked, this, [this]() { emit nlD804BRequested(); });
  addTableMenuBtn(d804BBtn);
  auto* d805BBtn = new QPushButton(QStringLiteral("全部标指针基Ⅶ"), this);
  d805BBtn->setToolTip(QStringLiteral("D805 ★B"));
  connect(d805BBtn, &QPushButton::clicked, this, [this]() { emit nlD805BRequested(); });
  addTableMenuBtn(d805BBtn);
  auto* d806BBtn = new QPushButton(QStringLiteral("全部清指针基Ⅶ"), this);
  d806BBtn->setToolTip(QStringLiteral("D806 ★B"));
  connect(d806BBtn, &QPushButton::clicked, this, [this]() { emit nlD806BRequested(); });
  addTableMenuBtn(d806BBtn);
  auto* d807BBtn = new QPushButton(QStringLiteral("冻有组无备注Ⅶ"), this);
  d807BBtn->setToolTip(QStringLiteral("D807 ★B"));
  connect(d807BBtn, &QPushButton::clicked, this, [this]() { emit nlD807BRequested(); });
  addTableMenuBtn(d807BBtn);
  auto* d808BBtn = new QPushButton(QStringLiteral("解冻有组无备注Ⅶ"), this);
  d808BBtn->setToolTip(QStringLiteral("D808 ★B"));
  connect(d808BBtn, &QPushButton::clicked, this, [this]() { emit nlD808BRequested(); });
  addTableMenuBtn(d808BBtn);
  auto* d809BBtn = new QPushButton(QStringLiteral("冻无组有备注Ⅶ"), this);
  d809BBtn->setToolTip(QStringLiteral("D809 ★B"));
  connect(d809BBtn, &QPushButton::clicked, this, [this]() { emit nlD809BRequested(); });
  addTableMenuBtn(d809BBtn);
  auto* d810BBtn = new QPushButton(QStringLiteral("解冻无组有备注Ⅶ"), this);
  d810BBtn->setToolTip(QStringLiteral("D810 ★B"));
  connect(d810BBtn, &QPushButton::clicked, this, [this]() { emit nlD810BRequested(); });
  addTableMenuBtn(d810BBtn);
  auto* d811BBtn = new QPushButton(QStringLiteral("冻有指针无组Ⅶ"), this);
  d811BBtn->setToolTip(QStringLiteral("D811 ★B"));
  connect(d811BBtn, &QPushButton::clicked, this, [this]() { emit nlD811BRequested(); });
  addTableMenuBtn(d811BBtn);
  auto* d812BBtn = new QPushButton(QStringLiteral("解冻有指针无组Ⅶ"), this);
  d812BBtn->setToolTip(QStringLiteral("D812 ★B"));
  connect(d812BBtn, &QPushButton::clicked, this, [this]() { emit nlD812BRequested(); });
  addTableMenuBtn(d812BBtn);
  auto* d813BBtn = new QPushButton(QStringLiteral("冻无指针有组Ⅶ"), this);
  d813BBtn->setToolTip(QStringLiteral("D813 ★B"));
  connect(d813BBtn, &QPushButton::clicked, this, [this]() { emit nlD813BRequested(); });
  addTableMenuBtn(d813BBtn);
  auto* d814BBtn = new QPushButton(QStringLiteral("解冻无指针有组Ⅶ"), this);
  d814BBtn->setToolTip(QStringLiteral("D814 ★B"));
  connect(d814BBtn, &QPushButton::clicked, this, [this]() { emit nlD814BRequested(); });
  addTableMenuBtn(d814BBtn);
  auto* d815BBtn = new QPushButton(QStringLiteral("冻有指针无备注Ⅶ"), this);
  d815BBtn->setToolTip(QStringLiteral("D815 ★B"));
  connect(d815BBtn, &QPushButton::clicked, this, [this]() { emit nlD815BRequested(); });
  addTableMenuBtn(d815BBtn);
  auto* d816BBtn = new QPushButton(QStringLiteral("解冻有指针无备注Ⅶ"), this);
  d816BBtn->setToolTip(QStringLiteral("D816 ★B"));
  connect(d816BBtn, &QPushButton::clicked, this, [this]() { emit nlD816BRequested(); });
  addTableMenuBtn(d816BBtn);
  auto* d817BBtn = new QPushButton(QStringLiteral("冻无指针有备注Ⅶ"), this);
  d817BBtn->setToolTip(QStringLiteral("D817 ★B"));
  connect(d817BBtn, &QPushButton::clicked, this, [this]() { emit nlD817BRequested(); });
  addTableMenuBtn(d817BBtn);
  auto* d818BBtn = new QPushButton(QStringLiteral("解冻无指针有备注Ⅶ"), this);
  d818BBtn->setToolTip(QStringLiteral("D818 ★B"));
  connect(d818BBtn, &QPushButton::clicked, this, [this]() { emit nlD818BRequested(); });
  addTableMenuBtn(d818BBtn);
  auto* d819BBtn = new QPushButton(QStringLiteral("冻行备注 f7"), this);
  d819BBtn->setToolTip(QStringLiteral("D819 ★B"));
  connect(d819BBtn, &QPushButton::clicked, this, [this]() { emit nlD819BRequested(); });
  addTableMenuBtn(d819BBtn);
  auto* d820BBtn = new QPushButton(QStringLiteral("未冻备注 uf7"), this);
  d820BBtn->setToolTip(QStringLiteral("D820 ★B"));
  connect(d820BBtn, &QPushButton::clicked, this, [this]() { emit nlD820BRequested(); });
  addTableMenuBtn(d820BBtn);
  auto* d821BBtn = new QPushButton(QStringLiteral("冻行分组 fg7"), this);
  d821BBtn->setToolTip(QStringLiteral("D821 ★B"));
  connect(d821BBtn, &QPushButton::clicked, this, [this]() { emit nlD821BRequested(); });
  addTableMenuBtn(d821BBtn);
  auto* d822BBtn = new QPushButton(QStringLiteral("未冻分组 ufg7"), this);
  d822BBtn->setToolTip(QStringLiteral("D822 ★B"));
  connect(d822BBtn, &QPushButton::clicked, this, [this]() { emit nlD822BRequested(); });
  addTableMenuBtn(d822BBtn);
  auto* d823BBtn = new QPushButton(QStringLiteral("有组备注 g7"), this);
  d823BBtn->setToolTip(QStringLiteral("D823 ★B"));
  connect(d823BBtn, &QPushButton::clicked, this, [this]() { emit nlD823BRequested(); });
  addTableMenuBtn(d823BBtn);
  auto* d824BBtn = new QPushButton(QStringLiteral("无组备注 ug7"), this);
  d824BBtn->setToolTip(QStringLiteral("D824 ★B"));
  connect(d824BBtn, &QPushButton::clicked, this, [this]() { emit nlD824BRequested(); });
  addTableMenuBtn(d824BBtn);
  auto* d825BBtn = new QPushButton(QStringLiteral("有备注分组 d7"), this);
  d825BBtn->setToolTip(QStringLiteral("D825 ★B"));
  connect(d825BBtn, &QPushButton::clicked, this, [this]() { emit nlD825BRequested(); });
  addTableMenuBtn(d825BBtn);
  auto* d826BBtn = new QPushButton(QStringLiteral("无备注分组 nd7"), this);
  d826BBtn->setToolTip(QStringLiteral("D826 ★B"));
  connect(d826BBtn, &QPushButton::clicked, this, [this]() { emit nlD826BRequested(); });
  addTableMenuBtn(d826BBtn);
  auto* d827BBtn = new QPushButton(QStringLiteral("删冻有备注Ⅶ"), this);
  d827BBtn->setToolTip(QStringLiteral("D827 ★B"));
  connect(d827BBtn, &QPushButton::clicked, this, [this]() { emit nlD827BRequested(); });
  addTableMenuBtn(d827BBtn);
  auto* d828BBtn = new QPushButton(QStringLiteral("删未冻无备注Ⅶ"), this);
  d828BBtn->setToolTip(QStringLiteral("D828 ★B"));
  connect(d828BBtn, &QPushButton::clicked, this, [this]() { emit nlD828BRequested(); });
  addTableMenuBtn(d828BBtn);
  auto* d829BBtn = new QPushButton(QStringLiteral("删冻有组Ⅶ"), this);
  d829BBtn->setToolTip(QStringLiteral("D829 ★B"));
  connect(d829BBtn, &QPushButton::clicked, this, [this]() { emit nlD829BRequested(); });
  addTableMenuBtn(d829BBtn);
  auto* d830BBtn = new QPushButton(QStringLiteral("删未冻无组Ⅶ"), this);
  d830BBtn->setToolTip(QStringLiteral("D830 ★B"));
  connect(d830BBtn, &QPushButton::clicked, this, [this]() { emit nlD830BRequested(); });
  addTableMenuBtn(d830BBtn);
  auto* d831BBtn = new QPushButton(QStringLiteral("导出冻行Ⅶ"), this);
  d831BBtn->setToolTip(QStringLiteral("D831 ★B"));
  connect(d831BBtn, &QPushButton::clicked, this, [this]() { emit nlD831BRequested(); });
  addTableMenuBtn(d831BBtn);
  auto* d832BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅶ"), this);
  d832BBtn->setToolTip(QStringLiteral("D832 ★B"));
  connect(d832BBtn, &QPushButton::clicked, this, [this]() { emit nlD832BRequested(); });
  addTableMenuBtn(d832BBtn);
  auto* d833BBtn = new QPushButton(QStringLiteral("导出有组行Ⅶ"), this);
  d833BBtn->setToolTip(QStringLiteral("D833 ★B"));
  connect(d833BBtn, &QPushButton::clicked, this, [this]() { emit nlD833BRequested(); });
  addTableMenuBtn(d833BBtn);
  auto* d834BBtn = new QPushButton(QStringLiteral("复制无组行Ⅶ"), this);
  d834BBtn->setToolTip(QStringLiteral("D834 ★B"));
  connect(d834BBtn, &QPushButton::clicked, this, [this]() { emit nlD834BRequested(); });
  addTableMenuBtn(d834BBtn);
  auto* d835BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅶ"), this);
  d835BBtn->setToolTip(QStringLiteral("D835 ★B"));
  connect(d835BBtn, &QPushButton::clicked, this, [this]() { emit nlD835BRequested(); });
  addTableMenuBtn(d835BBtn);
  auto* d836BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅶ"), this);
  d836BBtn->setToolTip(QStringLiteral("D836 ★B"));
  connect(d836BBtn, &QPushButton::clicked, this, [this]() { emit nlD836BRequested(); });
  addTableMenuBtn(d836BBtn);
  auto* d837BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅶ"), this);
  d837BBtn->setToolTip(QStringLiteral("D837 ★B"));
  connect(d837BBtn, &QPushButton::clicked, this, [this]() { emit nlD837BRequested(); });
  addTableMenuBtn(d837BBtn);
  auto* d838BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅶ"), this);
  d838BBtn->setToolTip(QStringLiteral("D838 ★B"));
  connect(d838BBtn, &QPushButton::clicked, this, [this]() { emit nlD838BRequested(); });
  addTableMenuBtn(d838BBtn);
  auto* d839BBtn = new QPushButton(QStringLiteral("导出冻有组行Ⅶ"), this);
  d839BBtn->setToolTip(QStringLiteral("D839 ★B"));
  connect(d839BBtn, &QPushButton::clicked, this, [this]() { emit nlD839BRequested(); });
  addTableMenuBtn(d839BBtn);
  auto* d840BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅶ"), this);
  d840BBtn->setToolTip(QStringLiteral("D840 ★B"));
  connect(d840BBtn, &QPushButton::clicked, this, [this]() { emit nlD840BRequested(); });
  addTableMenuBtn(d840BBtn);
  auto* d841BBtn = new QPushButton(QStringLiteral("导出冻有备注址Ⅶ"), this);
  d841BBtn->setToolTip(QStringLiteral("D841 ★B"));
  connect(d841BBtn, &QPushButton::clicked, this, [this]() { emit nlD841BRequested(); });
  addTableMenuBtn(d841BBtn);
  auto* d842BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅶ"), this);
  d842BBtn->setToolTip(QStringLiteral("D842 ★B"));
  connect(d842BBtn, &QPushButton::clicked, this, [this]() { emit nlD842BRequested(); });
  addTableMenuBtn(d842BBtn);
  auto* d843BBtn = new QPushButton(QStringLiteral("导出指针有组址Ⅶ"), this);
  d843BBtn->setToolTip(QStringLiteral("D843 ★B"));
  connect(d843BBtn, &QPushButton::clicked, this, [this]() { emit nlD843BRequested(); });
  addTableMenuBtn(d843BBtn);
  auto* d844BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅶ"), this);
  d844BBtn->setToolTip(QStringLiteral("D844 ★B"));
  connect(d844BBtn, &QPushButton::clicked, this, [this]() { emit nlD844BRequested(); });
  addTableMenuBtn(d844BBtn);
  auto* d845BBtn = new QPushButton(QStringLiteral("导出冻有指针行Ⅶ"), this);
  d845BBtn->setToolTip(QStringLiteral("D845 ★B"));
  connect(d845BBtn, &QPushButton::clicked, this, [this]() { emit nlD845BRequested(); });
  addTableMenuBtn(d845BBtn);
  auto* d846BBtn = new QPushButton(QStringLiteral("复制未冻无指针行Ⅶ"), this);
  d846BBtn->setToolTip(QStringLiteral("D846 ★B"));
  connect(d846BBtn, &QPushButton::clicked, this, [this]() { emit nlD846BRequested(); });
  addTableMenuBtn(d846BBtn);
  auto* d847BBtn = new QPushButton(QStringLiteral("仅冻Ⅶ"), this);
  d847BBtn->setToolTip(QStringLiteral("D847 ★B"));
  connect(d847BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d847BBtn);
  auto* d848BBtn = new QPushButton(QStringLiteral("仅未冻Ⅶ"), this);
  d848BBtn->setToolTip(QStringLiteral("D848 ★B"));
  connect(d848BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d848BBtn);
  auto* d849BBtn = new QPushButton(QStringLiteral("仅有组Ⅶ"), this);
  d849BBtn->setToolTip(QStringLiteral("D849 ★B"));
  connect(d849BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d849BBtn);
  auto* d850BBtn = new QPushButton(QStringLiteral("仅无组Ⅶ"), this);
  d850BBtn->setToolTip(QStringLiteral("D850 ★B"));
  connect(d850BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d850BBtn);
  auto* d851BBtn = new QPushButton(QStringLiteral("仅有备注Ⅶ"), this);
  d851BBtn->setToolTip(QStringLiteral("D851 ★B"));
  connect(d851BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d851BBtn);
  auto* d852BBtn = new QPushButton(QStringLiteral("仅无备注Ⅶ"), this);
  d852BBtn->setToolTip(QStringLiteral("D852 ★B"));
  connect(d852BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d852BBtn);
  auto* d853BBtn = new QPushButton(QStringLiteral("仅有指针Ⅶ"), this);
  d853BBtn->setToolTip(QStringLiteral("D853 ★B"));
  connect(d853BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d853BBtn);
  auto* d854BBtn = new QPushButton(QStringLiteral("仅无指针Ⅶ"), this);
  d854BBtn->setToolTip(QStringLiteral("D854 ★B"));
  connect(d854BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d854BBtn);
  auto* d855BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅶ"), this);
  d855BBtn->setToolTip(QStringLiteral("D855 ★B"));
  connect(d855BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d855BBtn);
  auto* d856BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅶ"), this);
  d856BBtn->setToolTip(QStringLiteral("D856 ★B"));
  connect(d856BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d856BBtn);
  auto* d857BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅶ"), this);
  d857BBtn->setToolTip(QStringLiteral("D857 ★B"));
  connect(d857BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d857BBtn);
  auto* d858BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅶ"), this);
  d858BBtn->setToolTip(QStringLiteral("D858 ★B"));
  connect(d858BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d858BBtn);
  auto* d859BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅶ"), this);
  d859BBtn->setToolTip(QStringLiteral("D859 ★B"));
  connect(d859BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d859BBtn);
  auto* d860BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅶ"), this);
  d860BBtn->setToolTip(QStringLiteral("D860 ★B"));
  connect(d860BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d860BBtn);
  auto* d861BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅶ"), this);
  d861BBtn->setToolTip(QStringLiteral("D861 ★B"));
  connect(d861BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d861BBtn);

  // D862–D961 ★B
  auto* d862BBtn = new QPushButton(QStringLiteral("冻全部有组Ⅷ"), this);
  d862BBtn->setToolTip(QStringLiteral("D862 ★B"));
  connect(d862BBtn, &QPushButton::clicked, this, [this]() { emit nlD862BRequested(); });
  addTableMenuBtn(d862BBtn);
  auto* d863BBtn = new QPushButton(QStringLiteral("解冻全部有组Ⅷ"), this);
  d863BBtn->setToolTip(QStringLiteral("D863 ★B"));
  connect(d863BBtn, &QPushButton::clicked, this, [this]() { emit nlD863BRequested(); });
  addTableMenuBtn(d863BBtn);
  auto* d864BBtn = new QPushButton(QStringLiteral("冻全部无组Ⅷ"), this);
  d864BBtn->setToolTip(QStringLiteral("D864 ★B"));
  connect(d864BBtn, &QPushButton::clicked, this, [this]() { emit nlD864BRequested(); });
  addTableMenuBtn(d864BBtn);
  auto* d865BBtn = new QPushButton(QStringLiteral("解冻全部无组Ⅷ"), this);
  d865BBtn->setToolTip(QStringLiteral("D865 ★B"));
  connect(d865BBtn, &QPushButton::clicked, this, [this]() { emit nlD865BRequested(); });
  addTableMenuBtn(d865BBtn);
  auto* d866BBtn = new QPushButton(QStringLiteral("冻全部有备注Ⅷ"), this);
  d866BBtn->setToolTip(QStringLiteral("D866 ★B"));
  connect(d866BBtn, &QPushButton::clicked, this, [this]() { emit nlD866BRequested(); });
  addTableMenuBtn(d866BBtn);
  auto* d867BBtn = new QPushButton(QStringLiteral("解冻全部有备注Ⅷ"), this);
  d867BBtn->setToolTip(QStringLiteral("D867 ★B"));
  connect(d867BBtn, &QPushButton::clicked, this, [this]() { emit nlD867BRequested(); });
  addTableMenuBtn(d867BBtn);
  auto* d868BBtn = new QPushButton(QStringLiteral("冻全部无备注Ⅷ"), this);
  d868BBtn->setToolTip(QStringLiteral("D868 ★B"));
  connect(d868BBtn, &QPushButton::clicked, this, [this]() { emit nlD868BRequested(); });
  addTableMenuBtn(d868BBtn);
  auto* d869BBtn = new QPushButton(QStringLiteral("解冻全部无备注Ⅷ"), this);
  d869BBtn->setToolTip(QStringLiteral("D869 ★B"));
  connect(d869BBtn, &QPushButton::clicked, this, [this]() { emit nlD869BRequested(); });
  addTableMenuBtn(d869BBtn);
  auto* d870BBtn = new QPushButton(QStringLiteral("冻全部有指针Ⅷ"), this);
  d870BBtn->setToolTip(QStringLiteral("D870 ★B"));
  connect(d870BBtn, &QPushButton::clicked, this, [this]() { emit nlD870BRequested(); });
  addTableMenuBtn(d870BBtn);
  auto* d871BBtn = new QPushButton(QStringLiteral("解冻全部有指针Ⅷ"), this);
  d871BBtn->setToolTip(QStringLiteral("D871 ★B"));
  connect(d871BBtn, &QPushButton::clicked, this, [this]() { emit nlD871BRequested(); });
  addTableMenuBtn(d871BBtn);
  auto* d872BBtn = new QPushButton(QStringLiteral("冻全部无指针Ⅷ"), this);
  d872BBtn->setToolTip(QStringLiteral("D872 ★B"));
  connect(d872BBtn, &QPushButton::clicked, this, [this]() { emit nlD872BRequested(); });
  addTableMenuBtn(d872BBtn);
  auto* d873BBtn = new QPushButton(QStringLiteral("解冻全部无指针Ⅷ"), this);
  d873BBtn->setToolTip(QStringLiteral("D873 ★B"));
  connect(d873BBtn, &QPushButton::clicked, this, [this]() { emit nlD873BRequested(); });
  addTableMenuBtn(d873BBtn);
  auto* d874BBtn = new QPushButton(QStringLiteral("清空全部备注Ⅷ"), this);
  d874BBtn->setToolTip(QStringLiteral("D874 ★B"));
  connect(d874BBtn, &QPushButton::clicked, this, [this]() { emit nlD874BRequested(); });
  addTableMenuBtn(d874BBtn);
  auto* d875BBtn = new QPushButton(QStringLiteral("清空全部分组Ⅷ"), this);
  d875BBtn->setToolTip(QStringLiteral("D875 ★B"));
  connect(d875BBtn, &QPushButton::clicked, this, [this]() { emit nlD875BRequested(); });
  addTableMenuBtn(d875BBtn);
  auto* d876BBtn = new QPushButton(QStringLiteral("删除全部冻结Ⅷ"), this);
  d876BBtn->setToolTip(QStringLiteral("D876 ★B"));
  connect(d876BBtn, &QPushButton::clicked, this, [this]() { emit nlD876BRequested(); });
  addTableMenuBtn(d876BBtn);
  auto* d877BBtn = new QPushButton(QStringLiteral("删除全部未冻Ⅷ"), this);
  d877BBtn->setToolTip(QStringLiteral("D877 ★B"));
  connect(d877BBtn, &QPushButton::clicked, this, [this]() { emit nlD877BRequested(); });
  addTableMenuBtn(d877BBtn);
  auto* d878BBtn = new QPushButton(QStringLiteral("删除全部无备注Ⅷ"), this);
  d878BBtn->setToolTip(QStringLiteral("D878 ★B"));
  connect(d878BBtn, &QPushButton::clicked, this, [this]() { emit nlD878BRequested(); });
  addTableMenuBtn(d878BBtn);
  auto* d879BBtn = new QPushButton(QStringLiteral("删除全部无组Ⅷ"), this);
  d879BBtn->setToolTip(QStringLiteral("D879 ★B"));
  connect(d879BBtn, &QPushButton::clicked, this, [this]() { emit nlD879BRequested(); });
  addTableMenuBtn(d879BBtn);
  auto* d880BBtn = new QPushButton(QStringLiteral("删除全部指针Ⅷ"), this);
  d880BBtn->setToolTip(QStringLiteral("D880 ★B"));
  connect(d880BBtn, &QPushButton::clicked, this, [this]() { emit nlD880BRequested(); });
  addTableMenuBtn(d880BBtn);
  auto* d881BBtn = new QPushButton(QStringLiteral("删除全部非指针Ⅷ"), this);
  d881BBtn->setToolTip(QStringLiteral("D881 ★B"));
  connect(d881BBtn, &QPushButton::clicked, this, [this]() { emit nlD881BRequested(); });
  addTableMenuBtn(d881BBtn);
  auto* d882BBtn = new QPushButton(QStringLiteral("全表备注 note8"), this);
  d882BBtn->setToolTip(QStringLiteral("D882 ★B"));
  connect(d882BBtn, &QPushButton::clicked, this, [this]() { emit nlD882BRequested(); });
  addTableMenuBtn(d882BBtn);
  auto* d883BBtn = new QPushButton(QStringLiteral("全表分组 grp8"), this);
  d883BBtn->setToolTip(QStringLiteral("D883 ★B"));
  connect(d883BBtn, &QPushButton::clicked, this, [this]() { emit nlD883BRequested(); });
  addTableMenuBtn(d883BBtn);
  auto* d884BBtn = new QPushButton(QStringLiteral("清空指针基Ⅷ"), this);
  d884BBtn->setToolTip(QStringLiteral("D884 ★B"));
  connect(d884BBtn, &QPushButton::clicked, this, [this]() { emit nlD884BRequested(); });
  addTableMenuBtn(d884BBtn);
  auto* d885BBtn = new QPushButton(QStringLiteral("全部标指针基Ⅷ"), this);
  d885BBtn->setToolTip(QStringLiteral("D885 ★B"));
  connect(d885BBtn, &QPushButton::clicked, this, [this]() { emit nlD885BRequested(); });
  addTableMenuBtn(d885BBtn);
  auto* d886BBtn = new QPushButton(QStringLiteral("全部清指针基Ⅷ"), this);
  d886BBtn->setToolTip(QStringLiteral("D886 ★B"));
  connect(d886BBtn, &QPushButton::clicked, this, [this]() { emit nlD886BRequested(); });
  addTableMenuBtn(d886BBtn);
  auto* d887BBtn = new QPushButton(QStringLiteral("冻有组无备注Ⅷ"), this);
  d887BBtn->setToolTip(QStringLiteral("D887 ★B"));
  connect(d887BBtn, &QPushButton::clicked, this, [this]() { emit nlD887BRequested(); });
  addTableMenuBtn(d887BBtn);
  auto* d888BBtn = new QPushButton(QStringLiteral("解冻有组无备注Ⅷ"), this);
  d888BBtn->setToolTip(QStringLiteral("D888 ★B"));
  connect(d888BBtn, &QPushButton::clicked, this, [this]() { emit nlD888BRequested(); });
  addTableMenuBtn(d888BBtn);
  auto* d889BBtn = new QPushButton(QStringLiteral("冻无组有备注Ⅷ"), this);
  d889BBtn->setToolTip(QStringLiteral("D889 ★B"));
  connect(d889BBtn, &QPushButton::clicked, this, [this]() { emit nlD889BRequested(); });
  addTableMenuBtn(d889BBtn);
  auto* d890BBtn = new QPushButton(QStringLiteral("解冻无组有备注Ⅷ"), this);
  d890BBtn->setToolTip(QStringLiteral("D890 ★B"));
  connect(d890BBtn, &QPushButton::clicked, this, [this]() { emit nlD890BRequested(); });
  addTableMenuBtn(d890BBtn);
  auto* d891BBtn = new QPushButton(QStringLiteral("冻有指针无组Ⅷ"), this);
  d891BBtn->setToolTip(QStringLiteral("D891 ★B"));
  connect(d891BBtn, &QPushButton::clicked, this, [this]() { emit nlD891BRequested(); });
  addTableMenuBtn(d891BBtn);
  auto* d892BBtn = new QPushButton(QStringLiteral("解冻有指针无组Ⅷ"), this);
  d892BBtn->setToolTip(QStringLiteral("D892 ★B"));
  connect(d892BBtn, &QPushButton::clicked, this, [this]() { emit nlD892BRequested(); });
  addTableMenuBtn(d892BBtn);
  auto* d893BBtn = new QPushButton(QStringLiteral("冻无指针有组Ⅷ"), this);
  d893BBtn->setToolTip(QStringLiteral("D893 ★B"));
  connect(d893BBtn, &QPushButton::clicked, this, [this]() { emit nlD893BRequested(); });
  addTableMenuBtn(d893BBtn);
  auto* d894BBtn = new QPushButton(QStringLiteral("解冻无指针有组Ⅷ"), this);
  d894BBtn->setToolTip(QStringLiteral("D894 ★B"));
  connect(d894BBtn, &QPushButton::clicked, this, [this]() { emit nlD894BRequested(); });
  addTableMenuBtn(d894BBtn);
  auto* d895BBtn = new QPushButton(QStringLiteral("冻有指针无备注Ⅷ"), this);
  d895BBtn->setToolTip(QStringLiteral("D895 ★B"));
  connect(d895BBtn, &QPushButton::clicked, this, [this]() { emit nlD895BRequested(); });
  addTableMenuBtn(d895BBtn);
  auto* d896BBtn = new QPushButton(QStringLiteral("解冻有指针无备注Ⅷ"), this);
  d896BBtn->setToolTip(QStringLiteral("D896 ★B"));
  connect(d896BBtn, &QPushButton::clicked, this, [this]() { emit nlD896BRequested(); });
  addTableMenuBtn(d896BBtn);
  auto* d897BBtn = new QPushButton(QStringLiteral("冻无指针有备注Ⅷ"), this);
  d897BBtn->setToolTip(QStringLiteral("D897 ★B"));
  connect(d897BBtn, &QPushButton::clicked, this, [this]() { emit nlD897BRequested(); });
  addTableMenuBtn(d897BBtn);
  auto* d898BBtn = new QPushButton(QStringLiteral("解冻无指针有备注Ⅷ"), this);
  d898BBtn->setToolTip(QStringLiteral("D898 ★B"));
  connect(d898BBtn, &QPushButton::clicked, this, [this]() { emit nlD898BRequested(); });
  addTableMenuBtn(d898BBtn);
  auto* d899BBtn = new QPushButton(QStringLiteral("冻行备注 f8"), this);
  d899BBtn->setToolTip(QStringLiteral("D899 ★B"));
  connect(d899BBtn, &QPushButton::clicked, this, [this]() { emit nlD899BRequested(); });
  addTableMenuBtn(d899BBtn);
  auto* d900BBtn = new QPushButton(QStringLiteral("未冻备注 uf8"), this);
  d900BBtn->setToolTip(QStringLiteral("D900 ★B"));
  connect(d900BBtn, &QPushButton::clicked, this, [this]() { emit nlD900BRequested(); });
  addTableMenuBtn(d900BBtn);
  auto* d901BBtn = new QPushButton(QStringLiteral("冻行分组 fg8"), this);
  d901BBtn->setToolTip(QStringLiteral("D901 ★B"));
  connect(d901BBtn, &QPushButton::clicked, this, [this]() { emit nlD901BRequested(); });
  addTableMenuBtn(d901BBtn);
  auto* d902BBtn = new QPushButton(QStringLiteral("未冻分组 ufg8"), this);
  d902BBtn->setToolTip(QStringLiteral("D902 ★B"));
  connect(d902BBtn, &QPushButton::clicked, this, [this]() { emit nlD902BRequested(); });
  addTableMenuBtn(d902BBtn);
  auto* d903BBtn = new QPushButton(QStringLiteral("有组备注 g8"), this);
  d903BBtn->setToolTip(QStringLiteral("D903 ★B"));
  connect(d903BBtn, &QPushButton::clicked, this, [this]() { emit nlD903BRequested(); });
  addTableMenuBtn(d903BBtn);
  auto* d904BBtn = new QPushButton(QStringLiteral("无组备注 ug8"), this);
  d904BBtn->setToolTip(QStringLiteral("D904 ★B"));
  connect(d904BBtn, &QPushButton::clicked, this, [this]() { emit nlD904BRequested(); });
  addTableMenuBtn(d904BBtn);
  auto* d905BBtn = new QPushButton(QStringLiteral("有备注分组 d8"), this);
  d905BBtn->setToolTip(QStringLiteral("D905 ★B"));
  connect(d905BBtn, &QPushButton::clicked, this, [this]() { emit nlD905BRequested(); });
  addTableMenuBtn(d905BBtn);
  auto* d906BBtn = new QPushButton(QStringLiteral("无备注分组 nd8"), this);
  d906BBtn->setToolTip(QStringLiteral("D906 ★B"));
  connect(d906BBtn, &QPushButton::clicked, this, [this]() { emit nlD906BRequested(); });
  addTableMenuBtn(d906BBtn);
  auto* d907BBtn = new QPushButton(QStringLiteral("删冻有备注Ⅷ"), this);
  d907BBtn->setToolTip(QStringLiteral("D907 ★B"));
  connect(d907BBtn, &QPushButton::clicked, this, [this]() { emit nlD907BRequested(); });
  addTableMenuBtn(d907BBtn);
  auto* d908BBtn = new QPushButton(QStringLiteral("删未冻无备注Ⅷ"), this);
  d908BBtn->setToolTip(QStringLiteral("D908 ★B"));
  connect(d908BBtn, &QPushButton::clicked, this, [this]() { emit nlD908BRequested(); });
  addTableMenuBtn(d908BBtn);
  auto* d909BBtn = new QPushButton(QStringLiteral("删冻有组Ⅷ"), this);
  d909BBtn->setToolTip(QStringLiteral("D909 ★B"));
  connect(d909BBtn, &QPushButton::clicked, this, [this]() { emit nlD909BRequested(); });
  addTableMenuBtn(d909BBtn);
  auto* d910BBtn = new QPushButton(QStringLiteral("删未冻无组Ⅷ"), this);
  d910BBtn->setToolTip(QStringLiteral("D910 ★B"));
  connect(d910BBtn, &QPushButton::clicked, this, [this]() { emit nlD910BRequested(); });
  addTableMenuBtn(d910BBtn);
  auto* d911BBtn = new QPushButton(QStringLiteral("导出冻行Ⅷ"), this);
  d911BBtn->setToolTip(QStringLiteral("D911 ★B"));
  connect(d911BBtn, &QPushButton::clicked, this, [this]() { emit nlD911BRequested(); });
  addTableMenuBtn(d911BBtn);
  auto* d912BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅷ"), this);
  d912BBtn->setToolTip(QStringLiteral("D912 ★B"));
  connect(d912BBtn, &QPushButton::clicked, this, [this]() { emit nlD912BRequested(); });
  addTableMenuBtn(d912BBtn);
  auto* d913BBtn = new QPushButton(QStringLiteral("导出有组行Ⅷ"), this);
  d913BBtn->setToolTip(QStringLiteral("D913 ★B"));
  connect(d913BBtn, &QPushButton::clicked, this, [this]() { emit nlD913BRequested(); });
  addTableMenuBtn(d913BBtn);
  auto* d914BBtn = new QPushButton(QStringLiteral("复制无组行Ⅷ"), this);
  d914BBtn->setToolTip(QStringLiteral("D914 ★B"));
  connect(d914BBtn, &QPushButton::clicked, this, [this]() { emit nlD914BRequested(); });
  addTableMenuBtn(d914BBtn);
  auto* d915BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅷ"), this);
  d915BBtn->setToolTip(QStringLiteral("D915 ★B"));
  connect(d915BBtn, &QPushButton::clicked, this, [this]() { emit nlD915BRequested(); });
  addTableMenuBtn(d915BBtn);
  auto* d916BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅷ"), this);
  d916BBtn->setToolTip(QStringLiteral("D916 ★B"));
  connect(d916BBtn, &QPushButton::clicked, this, [this]() { emit nlD916BRequested(); });
  addTableMenuBtn(d916BBtn);
  auto* d917BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅷ"), this);
  d917BBtn->setToolTip(QStringLiteral("D917 ★B"));
  connect(d917BBtn, &QPushButton::clicked, this, [this]() { emit nlD917BRequested(); });
  addTableMenuBtn(d917BBtn);
  auto* d918BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅷ"), this);
  d918BBtn->setToolTip(QStringLiteral("D918 ★B"));
  connect(d918BBtn, &QPushButton::clicked, this, [this]() { emit nlD918BRequested(); });
  addTableMenuBtn(d918BBtn);
  auto* d919BBtn = new QPushButton(QStringLiteral("导出冻有组行Ⅷ"), this);
  d919BBtn->setToolTip(QStringLiteral("D919 ★B"));
  connect(d919BBtn, &QPushButton::clicked, this, [this]() { emit nlD919BRequested(); });
  addTableMenuBtn(d919BBtn);
  auto* d920BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅷ"), this);
  d920BBtn->setToolTip(QStringLiteral("D920 ★B"));
  connect(d920BBtn, &QPushButton::clicked, this, [this]() { emit nlD920BRequested(); });
  addTableMenuBtn(d920BBtn);
  auto* d921BBtn = new QPushButton(QStringLiteral("导出冻有备注址Ⅷ"), this);
  d921BBtn->setToolTip(QStringLiteral("D921 ★B"));
  connect(d921BBtn, &QPushButton::clicked, this, [this]() { emit nlD921BRequested(); });
  addTableMenuBtn(d921BBtn);
  auto* d922BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅷ"), this);
  d922BBtn->setToolTip(QStringLiteral("D922 ★B"));
  connect(d922BBtn, &QPushButton::clicked, this, [this]() { emit nlD922BRequested(); });
  addTableMenuBtn(d922BBtn);
  auto* d923BBtn = new QPushButton(QStringLiteral("导出指针有组址Ⅷ"), this);
  d923BBtn->setToolTip(QStringLiteral("D923 ★B"));
  connect(d923BBtn, &QPushButton::clicked, this, [this]() { emit nlD923BRequested(); });
  addTableMenuBtn(d923BBtn);
  auto* d924BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅷ"), this);
  d924BBtn->setToolTip(QStringLiteral("D924 ★B"));
  connect(d924BBtn, &QPushButton::clicked, this, [this]() { emit nlD924BRequested(); });
  addTableMenuBtn(d924BBtn);
  auto* d925BBtn = new QPushButton(QStringLiteral("导出冻有指针行Ⅷ"), this);
  d925BBtn->setToolTip(QStringLiteral("D925 ★B"));
  connect(d925BBtn, &QPushButton::clicked, this, [this]() { emit nlD925BRequested(); });
  addTableMenuBtn(d925BBtn);
  auto* d926BBtn = new QPushButton(QStringLiteral("复制未冻无指针行Ⅷ"), this);
  d926BBtn->setToolTip(QStringLiteral("D926 ★B"));
  connect(d926BBtn, &QPushButton::clicked, this, [this]() { emit nlD926BRequested(); });
  addTableMenuBtn(d926BBtn);
  auto* d927BBtn = new QPushButton(QStringLiteral("仅冻Ⅷ"), this);
  d927BBtn->setToolTip(QStringLiteral("D927 ★B"));
  connect(d927BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d927BBtn);
  auto* d928BBtn = new QPushButton(QStringLiteral("仅未冻Ⅷ"), this);
  d928BBtn->setToolTip(QStringLiteral("D928 ★B"));
  connect(d928BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d928BBtn);
  auto* d929BBtn = new QPushButton(QStringLiteral("仅有组Ⅷ"), this);
  d929BBtn->setToolTip(QStringLiteral("D929 ★B"));
  connect(d929BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d929BBtn);
  auto* d930BBtn = new QPushButton(QStringLiteral("仅无组Ⅷ"), this);
  d930BBtn->setToolTip(QStringLiteral("D930 ★B"));
  connect(d930BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d930BBtn);
  auto* d931BBtn = new QPushButton(QStringLiteral("仅有备注Ⅷ"), this);
  d931BBtn->setToolTip(QStringLiteral("D931 ★B"));
  connect(d931BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d931BBtn);
  auto* d932BBtn = new QPushButton(QStringLiteral("仅无备注Ⅷ"), this);
  d932BBtn->setToolTip(QStringLiteral("D932 ★B"));
  connect(d932BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d932BBtn);
  auto* d933BBtn = new QPushButton(QStringLiteral("仅有指针Ⅷ"), this);
  d933BBtn->setToolTip(QStringLiteral("D933 ★B"));
  connect(d933BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d933BBtn);
  auto* d934BBtn = new QPushButton(QStringLiteral("仅无指针Ⅷ"), this);
  d934BBtn->setToolTip(QStringLiteral("D934 ★B"));
  connect(d934BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d934BBtn);
  auto* d935BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅷ"), this);
  d935BBtn->setToolTip(QStringLiteral("D935 ★B"));
  connect(d935BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d935BBtn);
  auto* d936BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅷ"), this);
  d936BBtn->setToolTip(QStringLiteral("D936 ★B"));
  connect(d936BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d936BBtn);
  auto* d937BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅷ"), this);
  d937BBtn->setToolTip(QStringLiteral("D937 ★B"));
  connect(d937BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d937BBtn);
  auto* d938BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅷ"), this);
  d938BBtn->setToolTip(QStringLiteral("D938 ★B"));
  connect(d938BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d938BBtn);
  auto* d939BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅷ"), this);
  d939BBtn->setToolTip(QStringLiteral("D939 ★B"));
  connect(d939BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d939BBtn);
  auto* d940BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅷ"), this);
  d940BBtn->setToolTip(QStringLiteral("D940 ★B"));
  connect(d940BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d940BBtn);
  auto* d941BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅷ"), this);
  d941BBtn->setToolTip(QStringLiteral("D941 ★B"));
  connect(d941BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d941BBtn);
  auto* d942BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅷ"), this);
  d942BBtn->setToolTip(QStringLiteral("D942 ★B"));
  connect(d942BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d942BBtn);
  auto* d943BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅷ"), this);
  d943BBtn->setToolTip(QStringLiteral("D943 ★B"));
  connect(d943BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d943BBtn);
  auto* d944BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅷ"), this);
  d944BBtn->setToolTip(QStringLiteral("D944 ★B"));
  connect(d944BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d944BBtn);
  auto* d945BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅷ"), this);
  d945BBtn->setToolTip(QStringLiteral("D945 ★B"));
  connect(d945BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d945BBtn);
  auto* d946BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅷ"), this);
  d946BBtn->setToolTip(QStringLiteral("D946 ★B"));
  connect(d946BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d946BBtn);
  auto* d947BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅷ"), this);
  d947BBtn->setToolTip(QStringLiteral("D947 ★B"));
  connect(d947BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d947BBtn);
  auto* d948BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅷ"), this);
  d948BBtn->setToolTip(QStringLiteral("D948 ★B"));
  connect(d948BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d948BBtn);
  auto* d949BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅷ"), this);
  d949BBtn->setToolTip(QStringLiteral("D949 ★B"));
  connect(d949BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d949BBtn);
  auto* d950BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅷ"), this);
  d950BBtn->setToolTip(QStringLiteral("D950 ★B"));
  connect(d950BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d950BBtn);
  auto* d951BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅷ"), this);
  d951BBtn->setToolTip(QStringLiteral("D951 ★B"));
  connect(d951BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d951BBtn);
  auto* d952BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅷ"), this);
  d952BBtn->setToolTip(QStringLiteral("D952 ★B"));
  connect(d952BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d952BBtn);
  auto* d953BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅷ"), this);
  d953BBtn->setToolTip(QStringLiteral("D953 ★B"));
  connect(d953BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d953BBtn);
  auto* d954BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅷ"), this);
  d954BBtn->setToolTip(QStringLiteral("D954 ★B"));
  connect(d954BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d954BBtn);
  auto* d955BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅷ"), this);
  d955BBtn->setToolTip(QStringLiteral("D955 ★B"));
  connect(d955BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d955BBtn);
  auto* d956BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅷ"), this);
  d956BBtn->setToolTip(QStringLiteral("D956 ★B"));
  connect(d956BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d956BBtn);
  auto* d957BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅷ"), this);
  d957BBtn->setToolTip(QStringLiteral("D957 ★B"));
  connect(d957BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d957BBtn);
  auto* d958BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅷ"), this);
  d958BBtn->setToolTip(QStringLiteral("D958 ★B"));
  connect(d958BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d958BBtn);
  auto* d959BBtn = new QPushButton(QStringLiteral("仅冻Ⅷ"), this);
  d959BBtn->setToolTip(QStringLiteral("D959 ★B"));
  connect(d959BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d959BBtn);
  auto* d960BBtn = new QPushButton(QStringLiteral("仅未冻Ⅷ"), this);
  d960BBtn->setToolTip(QStringLiteral("D960 ★B"));
  connect(d960BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d960BBtn);
  auto* d961BBtn = new QPushButton(QStringLiteral("仅有组Ⅷ"), this);
  d961BBtn->setToolTip(QStringLiteral("D961 ★B"));
  connect(d961BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d961BBtn);

  // D962–D1161 ★B
  auto* d962BBtn = new QPushButton(QStringLiteral("冻全部有组Ⅸ"), this);
  d962BBtn->setToolTip(QStringLiteral("D962 ★B"));
  connect(d962BBtn, &QPushButton::clicked, this, [this]() { emit nlD962BRequested(); });
  addTableMenuBtn(d962BBtn);
  auto* d963BBtn = new QPushButton(QStringLiteral("解冻全部有组Ⅸ"), this);
  d963BBtn->setToolTip(QStringLiteral("D963 ★B"));
  connect(d963BBtn, &QPushButton::clicked, this, [this]() { emit nlD963BRequested(); });
  addTableMenuBtn(d963BBtn);
  auto* d964BBtn = new QPushButton(QStringLiteral("冻全部无组Ⅸ"), this);
  d964BBtn->setToolTip(QStringLiteral("D964 ★B"));
  connect(d964BBtn, &QPushButton::clicked, this, [this]() { emit nlD964BRequested(); });
  addTableMenuBtn(d964BBtn);
  auto* d965BBtn = new QPushButton(QStringLiteral("解冻全部无组Ⅸ"), this);
  d965BBtn->setToolTip(QStringLiteral("D965 ★B"));
  connect(d965BBtn, &QPushButton::clicked, this, [this]() { emit nlD965BRequested(); });
  addTableMenuBtn(d965BBtn);
  auto* d966BBtn = new QPushButton(QStringLiteral("冻全部有备注Ⅸ"), this);
  d966BBtn->setToolTip(QStringLiteral("D966 ★B"));
  connect(d966BBtn, &QPushButton::clicked, this, [this]() { emit nlD966BRequested(); });
  addTableMenuBtn(d966BBtn);
  auto* d967BBtn = new QPushButton(QStringLiteral("解冻全部有备注Ⅸ"), this);
  d967BBtn->setToolTip(QStringLiteral("D967 ★B"));
  connect(d967BBtn, &QPushButton::clicked, this, [this]() { emit nlD967BRequested(); });
  addTableMenuBtn(d967BBtn);
  auto* d968BBtn = new QPushButton(QStringLiteral("冻全部无备注Ⅸ"), this);
  d968BBtn->setToolTip(QStringLiteral("D968 ★B"));
  connect(d968BBtn, &QPushButton::clicked, this, [this]() { emit nlD968BRequested(); });
  addTableMenuBtn(d968BBtn);
  auto* d969BBtn = new QPushButton(QStringLiteral("解冻全部无备注Ⅸ"), this);
  d969BBtn->setToolTip(QStringLiteral("D969 ★B"));
  connect(d969BBtn, &QPushButton::clicked, this, [this]() { emit nlD969BRequested(); });
  addTableMenuBtn(d969BBtn);
  auto* d970BBtn = new QPushButton(QStringLiteral("冻全部有指针Ⅸ"), this);
  d970BBtn->setToolTip(QStringLiteral("D970 ★B"));
  connect(d970BBtn, &QPushButton::clicked, this, [this]() { emit nlD970BRequested(); });
  addTableMenuBtn(d970BBtn);
  auto* d971BBtn = new QPushButton(QStringLiteral("解冻全部有指针Ⅸ"), this);
  d971BBtn->setToolTip(QStringLiteral("D971 ★B"));
  connect(d971BBtn, &QPushButton::clicked, this, [this]() { emit nlD971BRequested(); });
  addTableMenuBtn(d971BBtn);
  auto* d972BBtn = new QPushButton(QStringLiteral("冻全部无指针Ⅸ"), this);
  d972BBtn->setToolTip(QStringLiteral("D972 ★B"));
  connect(d972BBtn, &QPushButton::clicked, this, [this]() { emit nlD972BRequested(); });
  addTableMenuBtn(d972BBtn);
  auto* d973BBtn = new QPushButton(QStringLiteral("解冻全部无指针Ⅸ"), this);
  d973BBtn->setToolTip(QStringLiteral("D973 ★B"));
  connect(d973BBtn, &QPushButton::clicked, this, [this]() { emit nlD973BRequested(); });
  addTableMenuBtn(d973BBtn);
  auto* d974BBtn = new QPushButton(QStringLiteral("清空全部备注Ⅸ"), this);
  d974BBtn->setToolTip(QStringLiteral("D974 ★B"));
  connect(d974BBtn, &QPushButton::clicked, this, [this]() { emit nlD974BRequested(); });
  addTableMenuBtn(d974BBtn);
  auto* d975BBtn = new QPushButton(QStringLiteral("清空全部分组Ⅸ"), this);
  d975BBtn->setToolTip(QStringLiteral("D975 ★B"));
  connect(d975BBtn, &QPushButton::clicked, this, [this]() { emit nlD975BRequested(); });
  addTableMenuBtn(d975BBtn);
  auto* d976BBtn = new QPushButton(QStringLiteral("删除全部冻结Ⅸ"), this);
  d976BBtn->setToolTip(QStringLiteral("D976 ★B"));
  connect(d976BBtn, &QPushButton::clicked, this, [this]() { emit nlD976BRequested(); });
  addTableMenuBtn(d976BBtn);
  auto* d977BBtn = new QPushButton(QStringLiteral("删除全部未冻Ⅸ"), this);
  d977BBtn->setToolTip(QStringLiteral("D977 ★B"));
  connect(d977BBtn, &QPushButton::clicked, this, [this]() { emit nlD977BRequested(); });
  addTableMenuBtn(d977BBtn);
  auto* d978BBtn = new QPushButton(QStringLiteral("删除全部无备注Ⅸ"), this);
  d978BBtn->setToolTip(QStringLiteral("D978 ★B"));
  connect(d978BBtn, &QPushButton::clicked, this, [this]() { emit nlD978BRequested(); });
  addTableMenuBtn(d978BBtn);
  auto* d979BBtn = new QPushButton(QStringLiteral("删除全部无组Ⅸ"), this);
  d979BBtn->setToolTip(QStringLiteral("D979 ★B"));
  connect(d979BBtn, &QPushButton::clicked, this, [this]() { emit nlD979BRequested(); });
  addTableMenuBtn(d979BBtn);
  auto* d980BBtn = new QPushButton(QStringLiteral("删除全部指针Ⅸ"), this);
  d980BBtn->setToolTip(QStringLiteral("D980 ★B"));
  connect(d980BBtn, &QPushButton::clicked, this, [this]() { emit nlD980BRequested(); });
  addTableMenuBtn(d980BBtn);
  auto* d981BBtn = new QPushButton(QStringLiteral("删除全部非指针Ⅸ"), this);
  d981BBtn->setToolTip(QStringLiteral("D981 ★B"));
  connect(d981BBtn, &QPushButton::clicked, this, [this]() { emit nlD981BRequested(); });
  addTableMenuBtn(d981BBtn);
  auto* d982BBtn = new QPushButton(QStringLiteral("全表备注 note9"), this);
  d982BBtn->setToolTip(QStringLiteral("D982 ★B"));
  connect(d982BBtn, &QPushButton::clicked, this, [this]() { emit nlD982BRequested(); });
  addTableMenuBtn(d982BBtn);
  auto* d983BBtn = new QPushButton(QStringLiteral("全表分组 grp9"), this);
  d983BBtn->setToolTip(QStringLiteral("D983 ★B"));
  connect(d983BBtn, &QPushButton::clicked, this, [this]() { emit nlD983BRequested(); });
  addTableMenuBtn(d983BBtn);
  auto* d984BBtn = new QPushButton(QStringLiteral("清空指针基Ⅸ"), this);
  d984BBtn->setToolTip(QStringLiteral("D984 ★B"));
  connect(d984BBtn, &QPushButton::clicked, this, [this]() { emit nlD984BRequested(); });
  addTableMenuBtn(d984BBtn);
  auto* d985BBtn = new QPushButton(QStringLiteral("全部标指针基Ⅸ"), this);
  d985BBtn->setToolTip(QStringLiteral("D985 ★B"));
  connect(d985BBtn, &QPushButton::clicked, this, [this]() { emit nlD985BRequested(); });
  addTableMenuBtn(d985BBtn);
  auto* d986BBtn = new QPushButton(QStringLiteral("全部清指针基Ⅸ"), this);
  d986BBtn->setToolTip(QStringLiteral("D986 ★B"));
  connect(d986BBtn, &QPushButton::clicked, this, [this]() { emit nlD986BRequested(); });
  addTableMenuBtn(d986BBtn);
  auto* d987BBtn = new QPushButton(QStringLiteral("冻有组无备注Ⅸ"), this);
  d987BBtn->setToolTip(QStringLiteral("D987 ★B"));
  connect(d987BBtn, &QPushButton::clicked, this, [this]() { emit nlD987BRequested(); });
  addTableMenuBtn(d987BBtn);
  auto* d988BBtn = new QPushButton(QStringLiteral("解冻有组无备注Ⅸ"), this);
  d988BBtn->setToolTip(QStringLiteral("D988 ★B"));
  connect(d988BBtn, &QPushButton::clicked, this, [this]() { emit nlD988BRequested(); });
  addTableMenuBtn(d988BBtn);
  auto* d989BBtn = new QPushButton(QStringLiteral("冻无组有备注Ⅸ"), this);
  d989BBtn->setToolTip(QStringLiteral("D989 ★B"));
  connect(d989BBtn, &QPushButton::clicked, this, [this]() { emit nlD989BRequested(); });
  addTableMenuBtn(d989BBtn);
  auto* d990BBtn = new QPushButton(QStringLiteral("解冻无组有备注Ⅸ"), this);
  d990BBtn->setToolTip(QStringLiteral("D990 ★B"));
  connect(d990BBtn, &QPushButton::clicked, this, [this]() { emit nlD990BRequested(); });
  addTableMenuBtn(d990BBtn);
  auto* d991BBtn = new QPushButton(QStringLiteral("冻有指针无组Ⅸ"), this);
  d991BBtn->setToolTip(QStringLiteral("D991 ★B"));
  connect(d991BBtn, &QPushButton::clicked, this, [this]() { emit nlD991BRequested(); });
  addTableMenuBtn(d991BBtn);
  auto* d992BBtn = new QPushButton(QStringLiteral("解冻有指针无组Ⅸ"), this);
  d992BBtn->setToolTip(QStringLiteral("D992 ★B"));
  connect(d992BBtn, &QPushButton::clicked, this, [this]() { emit nlD992BRequested(); });
  addTableMenuBtn(d992BBtn);
  auto* d993BBtn = new QPushButton(QStringLiteral("冻无指针有组Ⅸ"), this);
  d993BBtn->setToolTip(QStringLiteral("D993 ★B"));
  connect(d993BBtn, &QPushButton::clicked, this, [this]() { emit nlD993BRequested(); });
  addTableMenuBtn(d993BBtn);
  auto* d994BBtn = new QPushButton(QStringLiteral("解冻无指针有组Ⅸ"), this);
  d994BBtn->setToolTip(QStringLiteral("D994 ★B"));
  connect(d994BBtn, &QPushButton::clicked, this, [this]() { emit nlD994BRequested(); });
  addTableMenuBtn(d994BBtn);
  auto* d995BBtn = new QPushButton(QStringLiteral("冻有指针无备注Ⅸ"), this);
  d995BBtn->setToolTip(QStringLiteral("D995 ★B"));
  connect(d995BBtn, &QPushButton::clicked, this, [this]() { emit nlD995BRequested(); });
  addTableMenuBtn(d995BBtn);
  auto* d996BBtn = new QPushButton(QStringLiteral("解冻有指针无备注Ⅸ"), this);
  d996BBtn->setToolTip(QStringLiteral("D996 ★B"));
  connect(d996BBtn, &QPushButton::clicked, this, [this]() { emit nlD996BRequested(); });
  addTableMenuBtn(d996BBtn);
  auto* d997BBtn = new QPushButton(QStringLiteral("冻无指针有备注Ⅸ"), this);
  d997BBtn->setToolTip(QStringLiteral("D997 ★B"));
  connect(d997BBtn, &QPushButton::clicked, this, [this]() { emit nlD997BRequested(); });
  addTableMenuBtn(d997BBtn);
  auto* d998BBtn = new QPushButton(QStringLiteral("解冻无指针有备注Ⅸ"), this);
  d998BBtn->setToolTip(QStringLiteral("D998 ★B"));
  connect(d998BBtn, &QPushButton::clicked, this, [this]() { emit nlD998BRequested(); });
  addTableMenuBtn(d998BBtn);
  auto* d999BBtn = new QPushButton(QStringLiteral("冻行备注 f9"), this);
  d999BBtn->setToolTip(QStringLiteral("D999 ★B"));
  connect(d999BBtn, &QPushButton::clicked, this, [this]() { emit nlD999BRequested(); });
  addTableMenuBtn(d999BBtn);
  auto* d1000BBtn = new QPushButton(QStringLiteral("未冻备注 uf9"), this);
  d1000BBtn->setToolTip(QStringLiteral("D1000 ★B"));
  connect(d1000BBtn, &QPushButton::clicked, this, [this]() { emit nlD1000BRequested(); });
  addTableMenuBtn(d1000BBtn);
  auto* d1001BBtn = new QPushButton(QStringLiteral("冻行分组 fg9"), this);
  d1001BBtn->setToolTip(QStringLiteral("D1001 ★B"));
  connect(d1001BBtn, &QPushButton::clicked, this, [this]() { emit nlD1001BRequested(); });
  addTableMenuBtn(d1001BBtn);
  auto* d1002BBtn = new QPushButton(QStringLiteral("未冻分组 ufg9"), this);
  d1002BBtn->setToolTip(QStringLiteral("D1002 ★B"));
  connect(d1002BBtn, &QPushButton::clicked, this, [this]() { emit nlD1002BRequested(); });
  addTableMenuBtn(d1002BBtn);
  auto* d1003BBtn = new QPushButton(QStringLiteral("有组备注 g9"), this);
  d1003BBtn->setToolTip(QStringLiteral("D1003 ★B"));
  connect(d1003BBtn, &QPushButton::clicked, this, [this]() { emit nlD1003BRequested(); });
  addTableMenuBtn(d1003BBtn);
  auto* d1004BBtn = new QPushButton(QStringLiteral("无组备注 ug9"), this);
  d1004BBtn->setToolTip(QStringLiteral("D1004 ★B"));
  connect(d1004BBtn, &QPushButton::clicked, this, [this]() { emit nlD1004BRequested(); });
  addTableMenuBtn(d1004BBtn);
  auto* d1005BBtn = new QPushButton(QStringLiteral("有备注分组 d9"), this);
  d1005BBtn->setToolTip(QStringLiteral("D1005 ★B"));
  connect(d1005BBtn, &QPushButton::clicked, this, [this]() { emit nlD1005BRequested(); });
  addTableMenuBtn(d1005BBtn);
  auto* d1006BBtn = new QPushButton(QStringLiteral("无备注分组 nd9"), this);
  d1006BBtn->setToolTip(QStringLiteral("D1006 ★B"));
  connect(d1006BBtn, &QPushButton::clicked, this, [this]() { emit nlD1006BRequested(); });
  addTableMenuBtn(d1006BBtn);
  auto* d1007BBtn = new QPushButton(QStringLiteral("删冻有备注Ⅸ"), this);
  d1007BBtn->setToolTip(QStringLiteral("D1007 ★B"));
  connect(d1007BBtn, &QPushButton::clicked, this, [this]() { emit nlD1007BRequested(); });
  addTableMenuBtn(d1007BBtn);
  auto* d1008BBtn = new QPushButton(QStringLiteral("删未冻无备注Ⅸ"), this);
  d1008BBtn->setToolTip(QStringLiteral("D1008 ★B"));
  connect(d1008BBtn, &QPushButton::clicked, this, [this]() { emit nlD1008BRequested(); });
  addTableMenuBtn(d1008BBtn);
  auto* d1009BBtn = new QPushButton(QStringLiteral("删冻有组Ⅸ"), this);
  d1009BBtn->setToolTip(QStringLiteral("D1009 ★B"));
  connect(d1009BBtn, &QPushButton::clicked, this, [this]() { emit nlD1009BRequested(); });
  addTableMenuBtn(d1009BBtn);
  auto* d1010BBtn = new QPushButton(QStringLiteral("删未冻无组Ⅸ"), this);
  d1010BBtn->setToolTip(QStringLiteral("D1010 ★B"));
  connect(d1010BBtn, &QPushButton::clicked, this, [this]() { emit nlD1010BRequested(); });
  addTableMenuBtn(d1010BBtn);
  auto* d1011BBtn = new QPushButton(QStringLiteral("导出冻行Ⅸ"), this);
  d1011BBtn->setToolTip(QStringLiteral("D1011 ★B"));
  connect(d1011BBtn, &QPushButton::clicked, this, [this]() { emit nlD1011BRequested(); });
  addTableMenuBtn(d1011BBtn);
  auto* d1012BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅸ"), this);
  d1012BBtn->setToolTip(QStringLiteral("D1012 ★B"));
  connect(d1012BBtn, &QPushButton::clicked, this, [this]() { emit nlD1012BRequested(); });
  addTableMenuBtn(d1012BBtn);
  auto* d1013BBtn = new QPushButton(QStringLiteral("导出有组行Ⅸ"), this);
  d1013BBtn->setToolTip(QStringLiteral("D1013 ★B"));
  connect(d1013BBtn, &QPushButton::clicked, this, [this]() { emit nlD1013BRequested(); });
  addTableMenuBtn(d1013BBtn);
  auto* d1014BBtn = new QPushButton(QStringLiteral("复制无组行Ⅸ"), this);
  d1014BBtn->setToolTip(QStringLiteral("D1014 ★B"));
  connect(d1014BBtn, &QPushButton::clicked, this, [this]() { emit nlD1014BRequested(); });
  addTableMenuBtn(d1014BBtn);
  auto* d1015BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅸ"), this);
  d1015BBtn->setToolTip(QStringLiteral("D1015 ★B"));
  connect(d1015BBtn, &QPushButton::clicked, this, [this]() { emit nlD1015BRequested(); });
  addTableMenuBtn(d1015BBtn);
  auto* d1016BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅸ"), this);
  d1016BBtn->setToolTip(QStringLiteral("D1016 ★B"));
  connect(d1016BBtn, &QPushButton::clicked, this, [this]() { emit nlD1016BRequested(); });
  addTableMenuBtn(d1016BBtn);
  auto* d1017BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅸ"), this);
  d1017BBtn->setToolTip(QStringLiteral("D1017 ★B"));
  connect(d1017BBtn, &QPushButton::clicked, this, [this]() { emit nlD1017BRequested(); });
  addTableMenuBtn(d1017BBtn);
  auto* d1018BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅸ"), this);
  d1018BBtn->setToolTip(QStringLiteral("D1018 ★B"));
  connect(d1018BBtn, &QPushButton::clicked, this, [this]() { emit nlD1018BRequested(); });
  addTableMenuBtn(d1018BBtn);
  auto* d1019BBtn = new QPushButton(QStringLiteral("导出冻有组行Ⅸ"), this);
  d1019BBtn->setToolTip(QStringLiteral("D1019 ★B"));
  connect(d1019BBtn, &QPushButton::clicked, this, [this]() { emit nlD1019BRequested(); });
  addTableMenuBtn(d1019BBtn);
  auto* d1020BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅸ"), this);
  d1020BBtn->setToolTip(QStringLiteral("D1020 ★B"));
  connect(d1020BBtn, &QPushButton::clicked, this, [this]() { emit nlD1020BRequested(); });
  addTableMenuBtn(d1020BBtn);
  auto* d1021BBtn = new QPushButton(QStringLiteral("导出冻有备注址Ⅸ"), this);
  d1021BBtn->setToolTip(QStringLiteral("D1021 ★B"));
  connect(d1021BBtn, &QPushButton::clicked, this, [this]() { emit nlD1021BRequested(); });
  addTableMenuBtn(d1021BBtn);
  auto* d1022BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅸ"), this);
  d1022BBtn->setToolTip(QStringLiteral("D1022 ★B"));
  connect(d1022BBtn, &QPushButton::clicked, this, [this]() { emit nlD1022BRequested(); });
  addTableMenuBtn(d1022BBtn);
  auto* d1023BBtn = new QPushButton(QStringLiteral("导出指针有组址Ⅸ"), this);
  d1023BBtn->setToolTip(QStringLiteral("D1023 ★B"));
  connect(d1023BBtn, &QPushButton::clicked, this, [this]() { emit nlD1023BRequested(); });
  addTableMenuBtn(d1023BBtn);
  auto* d1024BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅸ"), this);
  d1024BBtn->setToolTip(QStringLiteral("D1024 ★B"));
  connect(d1024BBtn, &QPushButton::clicked, this, [this]() { emit nlD1024BRequested(); });
  addTableMenuBtn(d1024BBtn);
  auto* d1025BBtn = new QPushButton(QStringLiteral("导出冻有指针行Ⅸ"), this);
  d1025BBtn->setToolTip(QStringLiteral("D1025 ★B"));
  connect(d1025BBtn, &QPushButton::clicked, this, [this]() { emit nlD1025BRequested(); });
  addTableMenuBtn(d1025BBtn);
  auto* d1026BBtn = new QPushButton(QStringLiteral("复制未冻无指针行Ⅸ"), this);
  d1026BBtn->setToolTip(QStringLiteral("D1026 ★B"));
  connect(d1026BBtn, &QPushButton::clicked, this, [this]() { emit nlD1026BRequested(); });
  addTableMenuBtn(d1026BBtn);
  auto* d1027BBtn = new QPushButton(QStringLiteral("仅冻Ⅸ"), this);
  d1027BBtn->setToolTip(QStringLiteral("D1027 ★B"));
  connect(d1027BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1027BBtn);
  auto* d1028BBtn = new QPushButton(QStringLiteral("仅未冻Ⅸ"), this);
  d1028BBtn->setToolTip(QStringLiteral("D1028 ★B"));
  connect(d1028BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1028BBtn);
  auto* d1029BBtn = new QPushButton(QStringLiteral("仅有组Ⅸ"), this);
  d1029BBtn->setToolTip(QStringLiteral("D1029 ★B"));
  connect(d1029BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1029BBtn);
  auto* d1030BBtn = new QPushButton(QStringLiteral("仅无组Ⅸ"), this);
  d1030BBtn->setToolTip(QStringLiteral("D1030 ★B"));
  connect(d1030BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1030BBtn);
  auto* d1031BBtn = new QPushButton(QStringLiteral("仅有备注Ⅸ"), this);
  d1031BBtn->setToolTip(QStringLiteral("D1031 ★B"));
  connect(d1031BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1031BBtn);
  auto* d1032BBtn = new QPushButton(QStringLiteral("仅无备注Ⅸ"), this);
  d1032BBtn->setToolTip(QStringLiteral("D1032 ★B"));
  connect(d1032BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1032BBtn);
  auto* d1033BBtn = new QPushButton(QStringLiteral("仅有指针Ⅸ"), this);
  d1033BBtn->setToolTip(QStringLiteral("D1033 ★B"));
  connect(d1033BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1033BBtn);
  auto* d1034BBtn = new QPushButton(QStringLiteral("仅无指针Ⅸ"), this);
  d1034BBtn->setToolTip(QStringLiteral("D1034 ★B"));
  connect(d1034BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1034BBtn);
  auto* d1035BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅸ"), this);
  d1035BBtn->setToolTip(QStringLiteral("D1035 ★B"));
  connect(d1035BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1035BBtn);
  auto* d1036BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅸ"), this);
  d1036BBtn->setToolTip(QStringLiteral("D1036 ★B"));
  connect(d1036BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1036BBtn);
  auto* d1037BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅸ"), this);
  d1037BBtn->setToolTip(QStringLiteral("D1037 ★B"));
  connect(d1037BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1037BBtn);
  auto* d1038BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅸ"), this);
  d1038BBtn->setToolTip(QStringLiteral("D1038 ★B"));
  connect(d1038BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1038BBtn);
  auto* d1039BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅸ"), this);
  d1039BBtn->setToolTip(QStringLiteral("D1039 ★B"));
  connect(d1039BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1039BBtn);
  auto* d1040BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅸ"), this);
  d1040BBtn->setToolTip(QStringLiteral("D1040 ★B"));
  connect(d1040BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1040BBtn);
  auto* d1041BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅸ"), this);
  d1041BBtn->setToolTip(QStringLiteral("D1041 ★B"));
  connect(d1041BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1041BBtn);
  auto* d1042BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅸ"), this);
  d1042BBtn->setToolTip(QStringLiteral("D1042 ★B"));
  connect(d1042BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1042BBtn);
  auto* d1043BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅸ"), this);
  d1043BBtn->setToolTip(QStringLiteral("D1043 ★B"));
  connect(d1043BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1043BBtn);
  auto* d1044BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅸ"), this);
  d1044BBtn->setToolTip(QStringLiteral("D1044 ★B"));
  connect(d1044BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1044BBtn);
  auto* d1045BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅸ"), this);
  d1045BBtn->setToolTip(QStringLiteral("D1045 ★B"));
  connect(d1045BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1045BBtn);
  auto* d1046BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅸ"), this);
  d1046BBtn->setToolTip(QStringLiteral("D1046 ★B"));
  connect(d1046BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1046BBtn);
  auto* d1047BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅸ"), this);
  d1047BBtn->setToolTip(QStringLiteral("D1047 ★B"));
  connect(d1047BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1047BBtn);
  auto* d1048BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅸ"), this);
  d1048BBtn->setToolTip(QStringLiteral("D1048 ★B"));
  connect(d1048BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1048BBtn);
  auto* d1049BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅸ"), this);
  d1049BBtn->setToolTip(QStringLiteral("D1049 ★B"));
  connect(d1049BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1049BBtn);
  auto* d1050BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅸ"), this);
  d1050BBtn->setToolTip(QStringLiteral("D1050 ★B"));
  connect(d1050BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1050BBtn);
  auto* d1051BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅸ"), this);
  d1051BBtn->setToolTip(QStringLiteral("D1051 ★B"));
  connect(d1051BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1051BBtn);
  auto* d1052BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅸ"), this);
  d1052BBtn->setToolTip(QStringLiteral("D1052 ★B"));
  connect(d1052BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1052BBtn);
  auto* d1053BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅸ"), this);
  d1053BBtn->setToolTip(QStringLiteral("D1053 ★B"));
  connect(d1053BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1053BBtn);
  auto* d1054BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅸ"), this);
  d1054BBtn->setToolTip(QStringLiteral("D1054 ★B"));
  connect(d1054BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1054BBtn);
  auto* d1055BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅸ"), this);
  d1055BBtn->setToolTip(QStringLiteral("D1055 ★B"));
  connect(d1055BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1055BBtn);
  auto* d1056BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅸ"), this);
  d1056BBtn->setToolTip(QStringLiteral("D1056 ★B"));
  connect(d1056BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1056BBtn);
  auto* d1057BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅸ"), this);
  d1057BBtn->setToolTip(QStringLiteral("D1057 ★B"));
  connect(d1057BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1057BBtn);
  auto* d1058BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅸ"), this);
  d1058BBtn->setToolTip(QStringLiteral("D1058 ★B"));
  connect(d1058BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1058BBtn);
  auto* d1059BBtn = new QPushButton(QStringLiteral("仅冻Ⅸ"), this);
  d1059BBtn->setToolTip(QStringLiteral("D1059 ★B"));
  connect(d1059BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1059BBtn);
  auto* d1060BBtn = new QPushButton(QStringLiteral("仅未冻Ⅸ"), this);
  d1060BBtn->setToolTip(QStringLiteral("D1060 ★B"));
  connect(d1060BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1060BBtn);
  auto* d1061BBtn = new QPushButton(QStringLiteral("仅有组Ⅸ"), this);
  d1061BBtn->setToolTip(QStringLiteral("D1061 ★B"));
  connect(d1061BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1061BBtn);
  auto* d1062BBtn = new QPushButton(QStringLiteral("仅无组Ⅸ"), this);
  d1062BBtn->setToolTip(QStringLiteral("D1062 ★B"));
  connect(d1062BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1062BBtn);
  auto* d1063BBtn = new QPushButton(QStringLiteral("仅有备注Ⅸ"), this);
  d1063BBtn->setToolTip(QStringLiteral("D1063 ★B"));
  connect(d1063BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1063BBtn);
  auto* d1064BBtn = new QPushButton(QStringLiteral("仅无备注Ⅸ"), this);
  d1064BBtn->setToolTip(QStringLiteral("D1064 ★B"));
  connect(d1064BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1064BBtn);
  auto* d1065BBtn = new QPushButton(QStringLiteral("仅有指针Ⅸ"), this);
  d1065BBtn->setToolTip(QStringLiteral("D1065 ★B"));
  connect(d1065BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1065BBtn);
  auto* d1066BBtn = new QPushButton(QStringLiteral("仅无指针Ⅸ"), this);
  d1066BBtn->setToolTip(QStringLiteral("D1066 ★B"));
  connect(d1066BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1066BBtn);
  auto* d1067BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅸ"), this);
  d1067BBtn->setToolTip(QStringLiteral("D1067 ★B"));
  connect(d1067BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1067BBtn);
  auto* d1068BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅸ"), this);
  d1068BBtn->setToolTip(QStringLiteral("D1068 ★B"));
  connect(d1068BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1068BBtn);
  auto* d1069BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅸ"), this);
  d1069BBtn->setToolTip(QStringLiteral("D1069 ★B"));
  connect(d1069BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1069BBtn);
  auto* d1070BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅸ"), this);
  d1070BBtn->setToolTip(QStringLiteral("D1070 ★B"));
  connect(d1070BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1070BBtn);
  auto* d1071BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅸ"), this);
  d1071BBtn->setToolTip(QStringLiteral("D1071 ★B"));
  connect(d1071BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1071BBtn);
  auto* d1072BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅸ"), this);
  d1072BBtn->setToolTip(QStringLiteral("D1072 ★B"));
  connect(d1072BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1072BBtn);
  auto* d1073BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅸ"), this);
  d1073BBtn->setToolTip(QStringLiteral("D1073 ★B"));
  connect(d1073BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1073BBtn);
  auto* d1074BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅸ"), this);
  d1074BBtn->setToolTip(QStringLiteral("D1074 ★B"));
  connect(d1074BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1074BBtn);
  auto* d1075BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅸ"), this);
  d1075BBtn->setToolTip(QStringLiteral("D1075 ★B"));
  connect(d1075BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1075BBtn);
  auto* d1076BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅸ"), this);
  d1076BBtn->setToolTip(QStringLiteral("D1076 ★B"));
  connect(d1076BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1076BBtn);
  auto* d1077BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅸ"), this);
  d1077BBtn->setToolTip(QStringLiteral("D1077 ★B"));
  connect(d1077BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1077BBtn);
  auto* d1078BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅸ"), this);
  d1078BBtn->setToolTip(QStringLiteral("D1078 ★B"));
  connect(d1078BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1078BBtn);
  auto* d1079BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅸ"), this);
  d1079BBtn->setToolTip(QStringLiteral("D1079 ★B"));
  connect(d1079BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1079BBtn);
  auto* d1080BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅸ"), this);
  d1080BBtn->setToolTip(QStringLiteral("D1080 ★B"));
  connect(d1080BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1080BBtn);
  auto* d1081BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅸ"), this);
  d1081BBtn->setToolTip(QStringLiteral("D1081 ★B"));
  connect(d1081BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1081BBtn);
  auto* d1082BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅸ"), this);
  d1082BBtn->setToolTip(QStringLiteral("D1082 ★B"));
  connect(d1082BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1082BBtn);
  auto* d1083BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅸ"), this);
  d1083BBtn->setToolTip(QStringLiteral("D1083 ★B"));
  connect(d1083BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1083BBtn);
  auto* d1084BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅸ"), this);
  d1084BBtn->setToolTip(QStringLiteral("D1084 ★B"));
  connect(d1084BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1084BBtn);
  auto* d1085BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅸ"), this);
  d1085BBtn->setToolTip(QStringLiteral("D1085 ★B"));
  connect(d1085BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1085BBtn);
  auto* d1086BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅸ"), this);
  d1086BBtn->setToolTip(QStringLiteral("D1086 ★B"));
  connect(d1086BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1086BBtn);
  auto* d1087BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅸ"), this);
  d1087BBtn->setToolTip(QStringLiteral("D1087 ★B"));
  connect(d1087BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1087BBtn);
  auto* d1088BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅸ"), this);
  d1088BBtn->setToolTip(QStringLiteral("D1088 ★B"));
  connect(d1088BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1088BBtn);
  auto* d1089BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅸ"), this);
  d1089BBtn->setToolTip(QStringLiteral("D1089 ★B"));
  connect(d1089BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1089BBtn);
  auto* d1090BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅸ"), this);
  d1090BBtn->setToolTip(QStringLiteral("D1090 ★B"));
  connect(d1090BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1090BBtn);
  auto* d1091BBtn = new QPushButton(QStringLiteral("仅冻Ⅸ"), this);
  d1091BBtn->setToolTip(QStringLiteral("D1091 ★B"));
  connect(d1091BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1091BBtn);
  auto* d1092BBtn = new QPushButton(QStringLiteral("仅未冻Ⅸ"), this);
  d1092BBtn->setToolTip(QStringLiteral("D1092 ★B"));
  connect(d1092BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1092BBtn);
  auto* d1093BBtn = new QPushButton(QStringLiteral("仅有组Ⅸ"), this);
  d1093BBtn->setToolTip(QStringLiteral("D1093 ★B"));
  connect(d1093BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1093BBtn);
  auto* d1094BBtn = new QPushButton(QStringLiteral("仅无组Ⅸ"), this);
  d1094BBtn->setToolTip(QStringLiteral("D1094 ★B"));
  connect(d1094BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1094BBtn);
  auto* d1095BBtn = new QPushButton(QStringLiteral("仅有备注Ⅸ"), this);
  d1095BBtn->setToolTip(QStringLiteral("D1095 ★B"));
  connect(d1095BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1095BBtn);
  auto* d1096BBtn = new QPushButton(QStringLiteral("仅无备注Ⅸ"), this);
  d1096BBtn->setToolTip(QStringLiteral("D1096 ★B"));
  connect(d1096BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1096BBtn);
  auto* d1097BBtn = new QPushButton(QStringLiteral("仅有指针Ⅸ"), this);
  d1097BBtn->setToolTip(QStringLiteral("D1097 ★B"));
  connect(d1097BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1097BBtn);
  auto* d1098BBtn = new QPushButton(QStringLiteral("仅无指针Ⅸ"), this);
  d1098BBtn->setToolTip(QStringLiteral("D1098 ★B"));
  connect(d1098BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1098BBtn);
  auto* d1099BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅸ"), this);
  d1099BBtn->setToolTip(QStringLiteral("D1099 ★B"));
  connect(d1099BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1099BBtn);
  auto* d1100BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅸ"), this);
  d1100BBtn->setToolTip(QStringLiteral("D1100 ★B"));
  connect(d1100BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1100BBtn);
  auto* d1101BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅸ"), this);
  d1101BBtn->setToolTip(QStringLiteral("D1101 ★B"));
  connect(d1101BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1101BBtn);
  auto* d1102BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅸ"), this);
  d1102BBtn->setToolTip(QStringLiteral("D1102 ★B"));
  connect(d1102BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1102BBtn);
  auto* d1103BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅸ"), this);
  d1103BBtn->setToolTip(QStringLiteral("D1103 ★B"));
  connect(d1103BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1103BBtn);
  auto* d1104BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅸ"), this);
  d1104BBtn->setToolTip(QStringLiteral("D1104 ★B"));
  connect(d1104BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1104BBtn);
  auto* d1105BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅸ"), this);
  d1105BBtn->setToolTip(QStringLiteral("D1105 ★B"));
  connect(d1105BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1105BBtn);
  auto* d1106BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅸ"), this);
  d1106BBtn->setToolTip(QStringLiteral("D1106 ★B"));
  connect(d1106BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1106BBtn);
  auto* d1107BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅸ"), this);
  d1107BBtn->setToolTip(QStringLiteral("D1107 ★B"));
  connect(d1107BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1107BBtn);
  auto* d1108BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅸ"), this);
  d1108BBtn->setToolTip(QStringLiteral("D1108 ★B"));
  connect(d1108BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1108BBtn);
  auto* d1109BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅸ"), this);
  d1109BBtn->setToolTip(QStringLiteral("D1109 ★B"));
  connect(d1109BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1109BBtn);
  auto* d1110BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅸ"), this);
  d1110BBtn->setToolTip(QStringLiteral("D1110 ★B"));
  connect(d1110BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1110BBtn);
  auto* d1111BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅸ"), this);
  d1111BBtn->setToolTip(QStringLiteral("D1111 ★B"));
  connect(d1111BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1111BBtn);
  auto* d1112BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅸ"), this);
  d1112BBtn->setToolTip(QStringLiteral("D1112 ★B"));
  connect(d1112BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1112BBtn);
  auto* d1113BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅸ"), this);
  d1113BBtn->setToolTip(QStringLiteral("D1113 ★B"));
  connect(d1113BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1113BBtn);
  auto* d1114BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅸ"), this);
  d1114BBtn->setToolTip(QStringLiteral("D1114 ★B"));
  connect(d1114BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1114BBtn);
  auto* d1115BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅸ"), this);
  d1115BBtn->setToolTip(QStringLiteral("D1115 ★B"));
  connect(d1115BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1115BBtn);
  auto* d1116BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅸ"), this);
  d1116BBtn->setToolTip(QStringLiteral("D1116 ★B"));
  connect(d1116BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1116BBtn);
  auto* d1117BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅸ"), this);
  d1117BBtn->setToolTip(QStringLiteral("D1117 ★B"));
  connect(d1117BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1117BBtn);
  auto* d1118BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅸ"), this);
  d1118BBtn->setToolTip(QStringLiteral("D1118 ★B"));
  connect(d1118BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1118BBtn);
  auto* d1119BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅸ"), this);
  d1119BBtn->setToolTip(QStringLiteral("D1119 ★B"));
  connect(d1119BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1119BBtn);
  auto* d1120BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅸ"), this);
  d1120BBtn->setToolTip(QStringLiteral("D1120 ★B"));
  connect(d1120BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1120BBtn);
  auto* d1121BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅸ"), this);
  d1121BBtn->setToolTip(QStringLiteral("D1121 ★B"));
  connect(d1121BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1121BBtn);
  auto* d1122BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅸ"), this);
  d1122BBtn->setToolTip(QStringLiteral("D1122 ★B"));
  connect(d1122BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1122BBtn);
  auto* d1123BBtn = new QPushButton(QStringLiteral("仅冻Ⅸ"), this);
  d1123BBtn->setToolTip(QStringLiteral("D1123 ★B"));
  connect(d1123BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1123BBtn);
  auto* d1124BBtn = new QPushButton(QStringLiteral("仅未冻Ⅸ"), this);
  d1124BBtn->setToolTip(QStringLiteral("D1124 ★B"));
  connect(d1124BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1124BBtn);
  auto* d1125BBtn = new QPushButton(QStringLiteral("仅有组Ⅸ"), this);
  d1125BBtn->setToolTip(QStringLiteral("D1125 ★B"));
  connect(d1125BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1125BBtn);
  auto* d1126BBtn = new QPushButton(QStringLiteral("仅无组Ⅸ"), this);
  d1126BBtn->setToolTip(QStringLiteral("D1126 ★B"));
  connect(d1126BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1126BBtn);
  auto* d1127BBtn = new QPushButton(QStringLiteral("仅有备注Ⅸ"), this);
  d1127BBtn->setToolTip(QStringLiteral("D1127 ★B"));
  connect(d1127BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1127BBtn);
  auto* d1128BBtn = new QPushButton(QStringLiteral("仅无备注Ⅸ"), this);
  d1128BBtn->setToolTip(QStringLiteral("D1128 ★B"));
  connect(d1128BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1128BBtn);
  auto* d1129BBtn = new QPushButton(QStringLiteral("仅有指针Ⅸ"), this);
  d1129BBtn->setToolTip(QStringLiteral("D1129 ★B"));
  connect(d1129BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1129BBtn);
  auto* d1130BBtn = new QPushButton(QStringLiteral("仅无指针Ⅸ"), this);
  d1130BBtn->setToolTip(QStringLiteral("D1130 ★B"));
  connect(d1130BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1130BBtn);
  auto* d1131BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅸ"), this);
  d1131BBtn->setToolTip(QStringLiteral("D1131 ★B"));
  connect(d1131BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1131BBtn);
  auto* d1132BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅸ"), this);
  d1132BBtn->setToolTip(QStringLiteral("D1132 ★B"));
  connect(d1132BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1132BBtn);
  auto* d1133BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅸ"), this);
  d1133BBtn->setToolTip(QStringLiteral("D1133 ★B"));
  connect(d1133BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1133BBtn);
  auto* d1134BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅸ"), this);
  d1134BBtn->setToolTip(QStringLiteral("D1134 ★B"));
  connect(d1134BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1134BBtn);
  auto* d1135BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅸ"), this);
  d1135BBtn->setToolTip(QStringLiteral("D1135 ★B"));
  connect(d1135BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1135BBtn);
  auto* d1136BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅸ"), this);
  d1136BBtn->setToolTip(QStringLiteral("D1136 ★B"));
  connect(d1136BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1136BBtn);
  auto* d1137BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅸ"), this);
  d1137BBtn->setToolTip(QStringLiteral("D1137 ★B"));
  connect(d1137BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1137BBtn);
  auto* d1138BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅸ"), this);
  d1138BBtn->setToolTip(QStringLiteral("D1138 ★B"));
  connect(d1138BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1138BBtn);
  auto* d1139BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅸ"), this);
  d1139BBtn->setToolTip(QStringLiteral("D1139 ★B"));
  connect(d1139BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1139BBtn);
  auto* d1140BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅸ"), this);
  d1140BBtn->setToolTip(QStringLiteral("D1140 ★B"));
  connect(d1140BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1140BBtn);
  auto* d1141BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅸ"), this);
  d1141BBtn->setToolTip(QStringLiteral("D1141 ★B"));
  connect(d1141BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1141BBtn);
  auto* d1142BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅸ"), this);
  d1142BBtn->setToolTip(QStringLiteral("D1142 ★B"));
  connect(d1142BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1142BBtn);
  auto* d1143BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅸ"), this);
  d1143BBtn->setToolTip(QStringLiteral("D1143 ★B"));
  connect(d1143BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1143BBtn);
  auto* d1144BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅸ"), this);
  d1144BBtn->setToolTip(QStringLiteral("D1144 ★B"));
  connect(d1144BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1144BBtn);
  auto* d1145BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅸ"), this);
  d1145BBtn->setToolTip(QStringLiteral("D1145 ★B"));
  connect(d1145BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1145BBtn);
  auto* d1146BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅸ"), this);
  d1146BBtn->setToolTip(QStringLiteral("D1146 ★B"));
  connect(d1146BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1146BBtn);
  auto* d1147BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅸ"), this);
  d1147BBtn->setToolTip(QStringLiteral("D1147 ★B"));
  connect(d1147BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1147BBtn);
  auto* d1148BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅸ"), this);
  d1148BBtn->setToolTip(QStringLiteral("D1148 ★B"));
  connect(d1148BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1148BBtn);
  auto* d1149BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅸ"), this);
  d1149BBtn->setToolTip(QStringLiteral("D1149 ★B"));
  connect(d1149BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1149BBtn);
  auto* d1150BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅸ"), this);
  d1150BBtn->setToolTip(QStringLiteral("D1150 ★B"));
  connect(d1150BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1150BBtn);
  auto* d1151BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅸ"), this);
  d1151BBtn->setToolTip(QStringLiteral("D1151 ★B"));
  connect(d1151BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1151BBtn);
  auto* d1152BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅸ"), this);
  d1152BBtn->setToolTip(QStringLiteral("D1152 ★B"));
  connect(d1152BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1152BBtn);
  auto* d1153BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅸ"), this);
  d1153BBtn->setToolTip(QStringLiteral("D1153 ★B"));
  connect(d1153BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1153BBtn);
  auto* d1154BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅸ"), this);
  d1154BBtn->setToolTip(QStringLiteral("D1154 ★B"));
  connect(d1154BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1154BBtn);
  auto* d1155BBtn = new QPushButton(QStringLiteral("仅冻Ⅸ"), this);
  d1155BBtn->setToolTip(QStringLiteral("D1155 ★B"));
  connect(d1155BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1155BBtn);
  auto* d1156BBtn = new QPushButton(QStringLiteral("仅未冻Ⅸ"), this);
  d1156BBtn->setToolTip(QStringLiteral("D1156 ★B"));
  connect(d1156BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1156BBtn);
  auto* d1157BBtn = new QPushButton(QStringLiteral("仅有组Ⅸ"), this);
  d1157BBtn->setToolTip(QStringLiteral("D1157 ★B"));
  connect(d1157BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1157BBtn);
  auto* d1158BBtn = new QPushButton(QStringLiteral("仅无组Ⅸ"), this);
  d1158BBtn->setToolTip(QStringLiteral("D1158 ★B"));
  connect(d1158BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1158BBtn);
  auto* d1159BBtn = new QPushButton(QStringLiteral("仅有备注Ⅸ"), this);
  d1159BBtn->setToolTip(QStringLiteral("D1159 ★B"));
  connect(d1159BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1159BBtn);
  auto* d1160BBtn = new QPushButton(QStringLiteral("仅无备注Ⅸ"), this);
  d1160BBtn->setToolTip(QStringLiteral("D1160 ★B"));
  connect(d1160BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1160BBtn);
  auto* d1161BBtn = new QPushButton(QStringLiteral("仅有指针Ⅸ"), this);
  d1161BBtn->setToolTip(QStringLiteral("D1161 ★B"));
  connect(d1161BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1161BBtn);


  auto* exportFrozenPtrAddrBtn342 = new QPushButton(QStringLiteral("导出冻且有指针址"), this);
  exportFrozenPtrAddrBtn342->setToolTip(QStringLiteral("D342 ★B"));
  connect(exportFrozenPtrAddrBtn342, &QPushButton::clicked, this, [this]() { emit exportFrozenPointerAddressesOnlyRequested(); });
  addTableMenuBtn(exportFrozenPtrAddrBtn342);
  auto* exportUnfrozenPtrAddrBtn343 = new QPushButton(QStringLiteral("导出未冻有指针址"), this);
  exportUnfrozenPtrAddrBtn343->setToolTip(QStringLiteral("D343 ★B"));
  connect(exportUnfrozenPtrAddrBtn343, &QPushButton::clicked, this, [this]() { emit exportUnfrozenPointerAddressesOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenPtrAddrBtn343);
  auto* copyFrozenNoptrAddrBtn344 = new QPushButton(QStringLiteral("复制冻且无指针址"), this);
  copyFrozenNoptrAddrBtn344->setToolTip(QStringLiteral("D344 ★B"));
  connect(copyFrozenNoptrAddrBtn344, &QPushButton::clicked, this, [this]() { emit copyFrozenNonPointerAddressesOnlyRequested(); });
  addTableMenuBtn(copyFrozenNoptrAddrBtn344);
  auto* copyUnfrozenNoptrAddrBtn345 = new QPushButton(QStringLiteral("复制未冻无指针址"), this);
  copyUnfrozenNoptrAddrBtn345->setToolTip(QStringLiteral("D345 ★B"));
  connect(copyUnfrozenNoptrAddrBtn345, &QPushButton::clicked, this, [this]() { emit copyUnfrozenNonPointerAddressesOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenNoptrAddrBtn345);
  auto* freezeAllGroupedBtn346 = new QPushButton(QStringLiteral("冻全部有组"), this);
  freezeAllGroupedBtn346->setToolTip(QStringLiteral("D346 ★B"));
  connect(freezeAllGroupedBtn346, &QPushButton::clicked, this, [this]() { emit freezeAllGroupedRequested(); });
  addTableMenuBtn(freezeAllGroupedBtn346);
  auto* unfreezeAllGroupedBtn347 = new QPushButton(QStringLiteral("解冻全部有组"), this);
  unfreezeAllGroupedBtn347->setToolTip(QStringLiteral("D347 ★B"));
  connect(unfreezeAllGroupedBtn347, &QPushButton::clicked, this, [this]() { emit unfreezeAllGroupedRequested(); });
  addTableMenuBtn(unfreezeAllGroupedBtn347);
  auto* freezeAllDescribedBtn348 = new QPushButton(QStringLiteral("冻全部有备注"), this);
  freezeAllDescribedBtn348->setToolTip(QStringLiteral("D348 ★B"));
  connect(freezeAllDescribedBtn348, &QPushButton::clicked, this, [this]() { emit freezeAllDescribedRequested(); });
  addTableMenuBtn(freezeAllDescribedBtn348);
  auto* unfreezeAllDescribedBtn349 = new QPushButton(QStringLiteral("解冻全部有备注"), this);
  unfreezeAllDescribedBtn349->setToolTip(QStringLiteral("D349 ★B"));
  connect(unfreezeAllDescribedBtn349, &QPushButton::clicked, this, [this]() { emit unfreezeAllDescribedRequested(); });
  addTableMenuBtn(unfreezeAllDescribedBtn349);
  auto* freezeAllUngroupedBtn350 = new QPushButton(QStringLiteral("冻全部无组"), this);
  freezeAllUngroupedBtn350->setToolTip(QStringLiteral("D350 ★B"));
  connect(freezeAllUngroupedBtn350, &QPushButton::clicked, this, [this]() { emit freezeAllUngroupedRequested(); });
  addTableMenuBtn(freezeAllUngroupedBtn350);
  auto* unfreezeAllUngroupedBtn351 = new QPushButton(QStringLiteral("解冻全部无组"), this);
  unfreezeAllUngroupedBtn351->setToolTip(QStringLiteral("D351 ★B"));
  connect(unfreezeAllUngroupedBtn351, &QPushButton::clicked, this, [this]() { emit unfreezeAllUngroupedRequested(); });
  addTableMenuBtn(unfreezeAllUngroupedBtn351);
  auto* exportFrozenPtrRowsBtn352 = new QPushButton(QStringLiteral("导出冻且有指针行"), this);
  exportFrozenPtrRowsBtn352->setToolTip(QStringLiteral("D352 ★B"));
  connect(exportFrozenPtrRowsBtn352, &QPushButton::clicked, this, [this]() { emit exportFrozenPointerRowsOnlyRequested(); });
  addTableMenuBtn(exportFrozenPtrRowsBtn352);
  auto* exportUnfrozenPtrRowsBtn353 = new QPushButton(QStringLiteral("导出未冻有指针行"), this);
  exportUnfrozenPtrRowsBtn353->setToolTip(QStringLiteral("D353 ★B"));
  connect(exportUnfrozenPtrRowsBtn353, &QPushButton::clicked, this, [this]() { emit exportUnfrozenPointerRowsOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenPtrRowsBtn353);
  auto* copyFrozenPtrRowsBtn354 = new QPushButton(QStringLiteral("复制冻且有指针行"), this);
  copyFrozenPtrRowsBtn354->setToolTip(QStringLiteral("D354 ★B"));
  connect(copyFrozenPtrRowsBtn354, &QPushButton::clicked, this, [this]() { emit copyFrozenPointerRowsOnlyRequested(); });
  addTableMenuBtn(copyFrozenPtrRowsBtn354);
  auto* copyUnfrozenPtrRowsBtn355 = new QPushButton(QStringLiteral("复制未冻有指针行"), this);
  copyUnfrozenPtrRowsBtn355->setToolTip(QStringLiteral("D355 ★B"));
  connect(copyUnfrozenPtrRowsBtn355, &QPushButton::clicked, this, [this]() { emit copyUnfrozenPointerRowsOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenPtrRowsBtn355);
  auto* exportFrozenNoptrRowsBtn356 = new QPushButton(QStringLiteral("导出冻且无指针行"), this);
  exportFrozenNoptrRowsBtn356->setToolTip(QStringLiteral("D356 ★B"));
  connect(exportFrozenNoptrRowsBtn356, &QPushButton::clicked, this, [this]() { emit exportFrozenNonPointerRowsOnlyRequested(); });
  addTableMenuBtn(exportFrozenNoptrRowsBtn356);
  auto* exportUnfrozenNoptrRowsBtn357 = new QPushButton(QStringLiteral("导出未冻无指针行"), this);
  exportUnfrozenNoptrRowsBtn357->setToolTip(QStringLiteral("D357 ★B"));
  connect(exportUnfrozenNoptrRowsBtn357, &QPushButton::clicked, this, [this]() { emit exportUnfrozenNonPointerRowsOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenNoptrRowsBtn357);
  auto* setAllDescNoteBtn358 = new QPushButton(QStringLiteral("全部统一备注"), this);
  setAllDescNoteBtn358->setToolTip(QStringLiteral("D358 ★B"));
  connect(setAllDescNoteBtn358, &QPushButton::clicked, this, [this]() { emit setAllDescriptionsNoteRequested(); });
  addTableMenuBtn(setAllDescNoteBtn358);
  auto* clearAllDescBtn359 = new QPushButton(QStringLiteral("清空全部备注"), this);
  clearAllDescBtn359->setToolTip(QStringLiteral("D359 ★B"));
  connect(clearAllDescBtn359, &QPushButton::clicked, this, [this]() { emit clearAllDescriptionsAliasRequested(); });
  addTableMenuBtn(clearAllDescBtn359);
  auto* setAllGroupG2Btn360 = new QPushButton(QStringLiteral("全部统一分组"), this);
  setAllGroupG2Btn360->setToolTip(QStringLiteral("D360 ★B"));
  connect(setAllGroupG2Btn360, &QPushButton::clicked, this, [this]() { emit setAllGroupsG2Requested(); });
  addTableMenuBtn(setAllGroupG2Btn360);
  auto* clearAllGroupBtn361 = new QPushButton(QStringLiteral("清空全部分组"), this);
  clearAllGroupBtn361->setToolTip(QStringLiteral("D361 ★B"));
  connect(clearAllGroupBtn361, &QPushButton::clicked, this, [this]() { emit clearAllGroupsAliasRequested(); });
  addTableMenuBtn(clearAllGroupBtn361);
  auto* invertAllFreezeBtn362 = new QPushButton(QStringLiteral("反转全部冻结"), this);
  invertAllFreezeBtn362->setToolTip(QStringLiteral("D362 ★B"));
  connect(invertAllFreezeBtn362, &QPushButton::clicked, this, [this]() { emit invertAllFreezeAliasRequested(); });
  addTableMenuBtn(invertAllFreezeBtn362);
  auto* exportGroupDescRowsBtn363 = new QPushButton(QStringLiteral("导出有组有备注行"), this);
  exportGroupDescRowsBtn363->setToolTip(QStringLiteral("D363 ★B"));
  connect(exportGroupDescRowsBtn363, &QPushButton::clicked, this, [this]() { emit exportGroupedDescribedRowsOnlyRequested(); });
  addTableMenuBtn(exportGroupDescRowsBtn363);
  auto* exportUngroupNodescRowsBtn364 = new QPushButton(QStringLiteral("导出无组无备注行"), this);
  exportUngroupNodescRowsBtn364->setToolTip(QStringLiteral("D364 ★B"));
  connect(exportUngroupNodescRowsBtn364, &QPushButton::clicked, this, [this]() { emit exportUngroupedUndescribedRowsOnlyRequested(); });
  addTableMenuBtn(exportUngroupNodescRowsBtn364);
  auto* copyGroupNodescRowsBtn365 = new QPushButton(QStringLiteral("复制有组无备注行"), this);
  copyGroupNodescRowsBtn365->setToolTip(QStringLiteral("D365 ★B"));
  connect(copyGroupNodescRowsBtn365, &QPushButton::clicked, this, [this]() { emit copyGroupedUndescribedRowsOnlyRequested(); });
  addTableMenuBtn(copyGroupNodescRowsBtn365);
  auto* copyUngroupDescRowsBtn366 = new QPushButton(QStringLiteral("复制无组有备注行"), this);
  copyUngroupDescRowsBtn366->setToolTip(QStringLiteral("D366 ★B"));
  connect(copyUngroupDescRowsBtn366, &QPushButton::clicked, this, [this]() { emit copyUngroupedDescribedRowsOnlyRequested(); });
  addTableMenuBtn(copyUngroupDescRowsBtn366);
  auto* filterDescPtrBtn367 = new QPushButton(QStringLiteral("仅有备注有指针"), this);
  filterDescPtrBtn367->setToolTip(QStringLiteral("D367 ★B"));
  connect(filterDescPtrBtn367, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterDescPtrBtn367);
  auto* filterNodescNoptrBtn368 = new QPushButton(QStringLiteral("仅无备注无指针"), this);
  filterNodescNoptrBtn368->setToolTip(QStringLiteral("D368 ★B"));
  connect(filterNodescNoptrBtn368, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterNodescNoptrBtn368);
  auto* filterUngroupPtrBtn369 = new QPushButton(QStringLiteral("仅无组有指针"), this);
  filterUngroupPtrBtn369->setToolTip(QStringLiteral("D369 ★B"));
  connect(filterUngroupPtrBtn369, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterUngroupPtrBtn369);
  auto* filterGroupNoptrBtn370 = new QPushButton(QStringLiteral("仅有组无指针"), this);
  filterGroupNoptrBtn370->setToolTip(QStringLiteral("D370 ★B"));
  connect(filterGroupNoptrBtn370, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterGroupNoptrBtn370);
  auto* filterFrozenUngroupBtn371 = new QPushButton(QStringLiteral("仅冻且无组"), this);
  filterFrozenUngroupBtn371->setToolTip(QStringLiteral("D371 ★B"));
  connect(filterFrozenUngroupBtn371, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(filterFrozenUngroupBtn371);
  auto* noptrGroupStatsBtn313 = new QPushButton(QStringLiteral("无指针有组统计"), this);
  noptrGroupStatsBtn313->setToolTip(QStringLiteral("D313 ★B"));
  connect(noptrGroupStatsBtn313, &QPushButton::clicked, this, [this]() { emit nonPointerGroupedStatsAliasRequested(); });
  addTableMenuBtn(noptrGroupStatsBtn313);
  auto* ungroupNoptrStatsBtn313 = new QPushButton(QStringLiteral("无指针无组统计"), this);
  ungroupNoptrStatsBtn313->setToolTip(QStringLiteral("D314 ★B"));
  connect(ungroupNoptrStatsBtn313, &QPushButton::clicked, this, [this]() { emit ungroupedNonPointerStatsRequested(); });
  addTableMenuBtn(ungroupNoptrStatsBtn313);
  auto* exportGroupDescAddrBtn313 = new QPushButton(QStringLiteral("导出有组有备注址"), this);
  exportGroupDescAddrBtn313->setToolTip(QStringLiteral("D315 ★B"));
  connect(exportGroupDescAddrBtn313, &QPushButton::clicked, this, [this]() { emit exportGroupedDescribedAddressesOnlyRequested(); });
  addTableMenuBtn(exportGroupDescAddrBtn313);
  auto* exportUngroupNodescAddrBtn313 = new QPushButton(QStringLiteral("导出无组无备注址"), this);
  exportUngroupNodescAddrBtn313->setToolTip(QStringLiteral("D316 ★B"));
  connect(exportUngroupNodescAddrBtn313, &QPushButton::clicked, this, [this]() { emit exportUngroupedUndescribedAddressesOnlyRequested(); });
  addTableMenuBtn(exportUngroupNodescAddrBtn313);
  auto* copyGroupNodescAddrBtn313 = new QPushButton(QStringLiteral("复制有组无备注址"), this);
  copyGroupNodescAddrBtn313->setToolTip(QStringLiteral("D317 ★B"));
  connect(copyGroupNodescAddrBtn313, &QPushButton::clicked, this, [this]() { emit copyGroupedUndescribedAddressesOnlyRequested(); });
  addTableMenuBtn(copyGroupNodescAddrBtn313);
  auto* copyUngroupDescAddrBtn313 = new QPushButton(QStringLiteral("复制无组有备注址"), this);
  copyUngroupDescAddrBtn313->setToolTip(QStringLiteral("D318 ★B"));
  connect(copyUngroupDescAddrBtn313, &QPushButton::clicked, this, [this]() { emit copyUngroupedDescribedAddressesOnlyRequested(); });
  addTableMenuBtn(copyUngroupDescAddrBtn313);
  auto* freezeGroupDescBtn313 = new QPushButton(QStringLiteral("冻有组有备注"), this);
  freezeGroupDescBtn313->setToolTip(QStringLiteral("D319 ★B"));
  connect(freezeGroupDescBtn313, &QPushButton::clicked, this, [this]() { emit freezeGroupedDescribedRequested(); });
  addTableMenuBtn(freezeGroupDescBtn313);
  auto* unfreezeGroupDescBtn313 = new QPushButton(QStringLiteral("解冻有组有备注"), this);
  unfreezeGroupDescBtn313->setToolTip(QStringLiteral("D320 ★B"));
  connect(unfreezeGroupDescBtn313, &QPushButton::clicked, this, [this]() { emit unfreezeGroupedDescribedRequested(); });
  addTableMenuBtn(unfreezeGroupDescBtn313);
  auto* freezeUngroupNodescBtn313 = new QPushButton(QStringLiteral("冻无组无备注"), this);
  freezeUngroupNodescBtn313->setToolTip(QStringLiteral("D321 ★B"));
  connect(freezeUngroupNodescBtn313, &QPushButton::clicked, this, [this]() { emit freezeUngroupedUndescribedRequested(); });
  addTableMenuBtn(freezeUngroupNodescBtn313);
  auto* unfreezeUngroupNodescBtn313 = new QPushButton(QStringLiteral("解冻无组无备注"), this);
  unfreezeUngroupNodescBtn313->setToolTip(QStringLiteral("D322 ★B"));
  connect(unfreezeUngroupNodescBtn313, &QPushButton::clicked, this, [this]() { emit unfreezeUngroupedUndescribedRequested(); });
  addTableMenuBtn(unfreezeUngroupNodescBtn313);
  auto* freezeUngroupDescBtn313 = new QPushButton(QStringLiteral("冻无组有备注"), this);
  freezeUngroupDescBtn313->setToolTip(QStringLiteral("D323 ★B"));
  connect(freezeUngroupDescBtn313, &QPushButton::clicked, this, [this]() { emit freezeUngroupedDescribedRequested(); });
  addTableMenuBtn(freezeUngroupDescBtn313);
  auto* unfreezeUngroupDescBtn313 = new QPushButton(QStringLiteral("解冻无组有备注"), this);
  unfreezeUngroupDescBtn313->setToolTip(QStringLiteral("D324 ★B"));
  connect(unfreezeUngroupDescBtn313, &QPushButton::clicked, this, [this]() { emit unfreezeUngroupedDescribedRequested(); });
  addTableMenuBtn(unfreezeUngroupDescBtn313);
  auto* freezeGroupNodescBtn313 = new QPushButton(QStringLiteral("冻有组无备注"), this);
  freezeGroupNodescBtn313->setToolTip(QStringLiteral("D325 ★B"));
  connect(freezeGroupNodescBtn313, &QPushButton::clicked, this, [this]() { emit freezeGroupedUndescribedRequested(); });
  addTableMenuBtn(freezeGroupNodescBtn313);
  auto* unfreezeGroupNodescBtn313 = new QPushButton(QStringLiteral("解冻有组无备注"), this);
  unfreezeGroupNodescBtn313->setToolTip(QStringLiteral("D326 ★B"));
  connect(unfreezeGroupNodescBtn313, &QPushButton::clicked, this, [this]() { emit unfreezeGroupedUndescribedRequested(); });
  addTableMenuBtn(unfreezeGroupNodescBtn313);
  auto* exportFrozenGroupAddrBtn313 = new QPushButton(QStringLiteral("导出冻且有组址"), this);
  exportFrozenGroupAddrBtn313->setToolTip(QStringLiteral("D327 ★B"));
  connect(exportFrozenGroupAddrBtn313, &QPushButton::clicked, this, [this]() { emit exportFrozenGroupedAddressesOnlyRequested(); });
  addTableMenuBtn(exportFrozenGroupAddrBtn313);
  auto* exportFrozenNodescAddrBtn313 = new QPushButton(QStringLiteral("导出冻且无备注址"), this);
  exportFrozenNodescAddrBtn313->setToolTip(QStringLiteral("D328 ★B"));
  connect(exportFrozenNodescAddrBtn313, &QPushButton::clicked, this, [this]() { emit exportFrozenUndescribedAddressesOnlyRequested(); });
  addTableMenuBtn(exportFrozenNodescAddrBtn313);
  auto* exportUnfrozenDescAddrBtn313 = new QPushButton(QStringLiteral("导出未冻有备注址"), this);
  exportUnfrozenDescAddrBtn313->setToolTip(QStringLiteral("D329 ★B"));
  connect(exportUnfrozenDescAddrBtn313, &QPushButton::clicked, this, [this]() { emit exportUnfrozenDescribedAddressesOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenDescAddrBtn313);
  auto* copyFrozenGroupAddrBtn313 = new QPushButton(QStringLiteral("复制冻且有组址"), this);
  copyFrozenGroupAddrBtn313->setToolTip(QStringLiteral("D330 ★B"));
  connect(copyFrozenGroupAddrBtn313, &QPushButton::clicked, this, [this]() { emit copyFrozenGroupedAddressesOnlyRequested(); });
  addTableMenuBtn(copyFrozenGroupAddrBtn313);
  auto* copyFrozenNodescAddrBtn313 = new QPushButton(QStringLiteral("复制冻且无备注址"), this);
  copyFrozenNodescAddrBtn313->setToolTip(QStringLiteral("D331 ★B"));
  connect(copyFrozenNodescAddrBtn313, &QPushButton::clicked, this, [this]() { emit copyFrozenUndescribedAddressesOnlyRequested(); });
  addTableMenuBtn(copyFrozenNodescAddrBtn313);
  auto* copyUnfrozenDescAddrBtn313 = new QPushButton(QStringLiteral("复制未冻有备注址"), this);
  copyUnfrozenDescAddrBtn313->setToolTip(QStringLiteral("D332 ★B"));
  connect(copyUnfrozenDescAddrBtn313, &QPushButton::clicked, this, [this]() { emit copyUnfrozenDescribedAddressesOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenDescAddrBtn313);
  auto* exportUnfrozenUngroupAddrBtn313 = new QPushButton(QStringLiteral("导出未冻无组址"), this);
  exportUnfrozenUngroupAddrBtn313->setToolTip(QStringLiteral("D333 ★B"));
  connect(exportUnfrozenUngroupAddrBtn313, &QPushButton::clicked, this, [this]() { emit exportUnfrozenUngroupedAddressesOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenUngroupAddrBtn313);
  auto* exportFrozenUngroupAddrBtn313 = new QPushButton(QStringLiteral("导出冻且无组址"), this);
  exportFrozenUngroupAddrBtn313->setToolTip(QStringLiteral("D334 ★B"));
  connect(exportFrozenUngroupAddrBtn313, &QPushButton::clicked, this, [this]() { emit exportFrozenUngroupedAddressesOnlyRequested(); });
  addTableMenuBtn(exportFrozenUngroupAddrBtn313);
  auto* copyUnfrozenUngroupAddrBtn313 = new QPushButton(QStringLiteral("复制未冻无组址"), this);
  copyUnfrozenUngroupAddrBtn313->setToolTip(QStringLiteral("D335 ★B"));
  connect(copyUnfrozenUngroupAddrBtn313, &QPushButton::clicked, this, [this]() { emit copyUnfrozenUngroupedAddressesOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenUngroupAddrBtn313);
  auto* copyFrozenGroupRowsBtn313 = new QPushButton(QStringLiteral("复制冻且有组行"), this);
  copyFrozenGroupRowsBtn313->setToolTip(QStringLiteral("D336 ★B"));
  connect(copyFrozenGroupRowsBtn313, &QPushButton::clicked, this, [this]() { emit copyFrozenGroupedRowsOnlyRequested(); });
  addTableMenuBtn(copyFrozenGroupRowsBtn313);
  auto* copyFrozenNodescRowsBtn313 = new QPushButton(QStringLiteral("复制冻且无备注行"), this);
  copyFrozenNodescRowsBtn313->setToolTip(QStringLiteral("D337 ★B"));
  connect(copyFrozenNodescRowsBtn313, &QPushButton::clicked, this, [this]() { emit copyFrozenUndescribedRowsOnlyRequested(); });
  addTableMenuBtn(copyFrozenNodescRowsBtn313);
  auto* copyUnfrozenDescRowsBtn313 = new QPushButton(QStringLiteral("复制未冻有备注行"), this);
  copyUnfrozenDescRowsBtn313->setToolTip(QStringLiteral("D338 ★B"));
  connect(copyUnfrozenDescRowsBtn313, &QPushButton::clicked, this, [this]() { emit copyUnfrozenDescribedRowsOnlyRequested(); });
  addTableMenuBtn(copyUnfrozenDescRowsBtn313);
  auto* exportUnfrozenUngroupRowsBtn313 = new QPushButton(QStringLiteral("导出未冻无组行"), this);
  exportUnfrozenUngroupRowsBtn313->setToolTip(QStringLiteral("D339 ★B"));
  connect(exportUnfrozenUngroupRowsBtn313, &QPushButton::clicked, this, [this]() { emit exportUnfrozenUngroupedRowsOnlyRequested(); });
  addTableMenuBtn(exportUnfrozenUngroupRowsBtn313);
  auto* filterNodescPtrBtn313 = new QPushButton(QStringLiteral("仅无备注有指针"), this);
  filterNodescPtrBtn313->setToolTip(QStringLiteral("D340 ★B"));
  connect(filterNodescPtrBtn313, &QPushButton::clicked, this, [this]() { /* D340 ★B filter apply */
    if (tableUndescribedPointerOnlyBox_) {
      const bool on = !tableUndescribedPointerOnlyBox_->isChecked();
      tableUndescribedPointerOnlyBox_->setChecked(on);
    }
    applyTableFilter();
  });
  addTableMenuBtn(filterNodescPtrBtn313);
  auto* filterDescNoptrBtn313 = new QPushButton(QStringLiteral("仅有备注无指针"), this);
  filterDescNoptrBtn313->setToolTip(QStringLiteral("D341 ★B"));
  connect(filterDescNoptrBtn313, &QPushButton::clicked, this, [this]() { /* D341 ★B filter apply */
    if (tableDescribedNonPointerOnlyBox_) {
      const bool on = !tableDescribedNonPointerOnlyBox_->isChecked();
      tableDescribedNonPointerOnlyBox_->setChecked(on);
    }
    applyTableFilter();
  });
  addTableMenuBtn(filterDescNoptrBtn313);
  auto* exportPtrNodescAddrBtn = new QPushButton(QStringLiteral("导出有指针无备注址"), this);
  exportPtrNodescAddrBtn->setToolTip(QStringLiteral("D287 ★B：ptr∧¬desc 址→txt"));
  connect(exportPtrNodescAddrBtn, &QPushButton::clicked, this, [this]() { emit exportUndescribedPointerAddressesRequested(); });
  auto* exportNoptrDescAddrOnlyBtn = new QPushButton(QStringLiteral("导出无指针有备注址"), this);
  exportNoptrDescAddrOnlyBtn->setToolTip(QStringLiteral("D288 ★B：¬ptr∧desc 址→txt"));
  connect(exportNoptrDescAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit exportDescribedNonPointerAddressesOnlyRequested(); });
  auto* exportPtrGroupAddrOnlyBtn = new QPushButton(QStringLiteral("导出有指针有组址"), this);
  exportPtrGroupAddrOnlyBtn->setToolTip(QStringLiteral("D289 ★B：ptr∧group 址→txt"));
  connect(exportPtrGroupAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit exportGroupedPointerAddressesOnlyRequested(); });
  auto* exportPtrUngroupAddrOnlyBtn = new QPushButton(QStringLiteral("导出有指针无组址"), this);
  exportPtrUngroupAddrOnlyBtn->setToolTip(QStringLiteral("D290 ★B：ptr∧¬group 址→txt"));
  connect(exportPtrUngroupAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit exportUngroupedPointerAddressesOnlyRequested(); });
  auto* exportNoptrGroupAddrOnlyBtn = new QPushButton(QStringLiteral("导出无指针有组址"), this);
  exportNoptrGroupAddrOnlyBtn->setToolTip(QStringLiteral("D291 ★B：¬ptr∧group 址→txt"));
  connect(exportNoptrGroupAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit exportGroupedNonPointerAddressesOnlyRequested(); });
  auto* exportNoptrUngroupAddrOnlyBtn = new QPushButton(QStringLiteral("导出无指针无组址"), this);
  exportNoptrUngroupAddrOnlyBtn->setToolTip(QStringLiteral("D292 ★B：¬ptr∧¬group 址→txt"));
  connect(exportNoptrUngroupAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit exportUngroupedNonPointerAddressesOnlyRequested(); });
  auto* setPtrGroupGBtn = new QPushButton(QStringLiteral("有指针统一分组"), this);
  setPtrGroupGBtn->setToolTip(QStringLiteral("D293 ★B：ptr 分组=g"));
  connect(setPtrGroupGBtn, &QPushButton::clicked, this, [this]() { emit setAllPointerGroupGRequested(); });
  auto* setNoptrGroupNgBtn = new QPushButton(QStringLiteral("无指针统一分组"), this);
  setNoptrGroupNgBtn->setToolTip(QStringLiteral("D294 ★B：noptr 分组=ng"));
  connect(setNoptrGroupNgBtn, &QPushButton::clicked, this, [this]() { emit setAllNonPointerGroupNgRequested(); });
  auto* freezeDescNoptrBtn = new QPushButton(QStringLiteral("冻有备注无指针"), this);
  freezeDescNoptrBtn->setToolTip(QStringLiteral("D295 ★B：¬ptr∧desc 冻"));
  connect(freezeDescNoptrBtn, &QPushButton::clicked, this, [this]() { emit freezeDescribedNonPointerRequested(); });
  auto* unfreezeDescNoptrBtn = new QPushButton(QStringLiteral("解冻有备注无指针"), this);
  unfreezeDescNoptrBtn->setToolTip(QStringLiteral("D296 ★B：¬ptr∧desc 解冻"));
  connect(unfreezeDescNoptrBtn, &QPushButton::clicked, this, [this]() { emit unfreezeDescribedNonPointerRequested(); });
  auto* freezeNodescPtrBtn = new QPushButton(QStringLiteral("冻无备注有指针"), this);
  freezeNodescPtrBtn->setToolTip(QStringLiteral("D297 ★B：ptr∧¬desc 冻"));
  connect(freezeNodescPtrBtn, &QPushButton::clicked, this, [this]() { emit freezeUndescribedPointerRequested(); });
  auto* unfreezeNodescPtrBtn = new QPushButton(QStringLiteral("解冻无备注有指针"), this);
  unfreezeNodescPtrBtn->setToolTip(QStringLiteral("D298 ★B：ptr∧¬desc 解冻"));
  connect(unfreezeNodescPtrBtn, &QPushButton::clicked, this, [this]() { emit unfreezeUndescribedPointerRequested(); });
  auto* freezeUngroupPtrBtn = new QPushButton(QStringLiteral("冻无组有指针"), this);
  freezeUngroupPtrBtn->setToolTip(QStringLiteral("D299 ★B：ptr∧¬group 冻"));
  connect(freezeUngroupPtrBtn, &QPushButton::clicked, this, [this]() { emit freezeUngroupedPointerRequested(); });
  auto* unfreezeUngroupPtrBtn = new QPushButton(QStringLiteral("解冻无组有指针"), this);
  unfreezeUngroupPtrBtn->setToolTip(QStringLiteral("D300 ★B：ptr∧¬group 解冻"));
  connect(unfreezeUngroupPtrBtn, &QPushButton::clicked, this, [this]() { emit unfreezeUngroupedPointerRequested(); });
  auto* freezeGroupNoptrBtn = new QPushButton(QStringLiteral("冻有组无指针"), this);
  freezeGroupNoptrBtn->setToolTip(QStringLiteral("D301 ★B：¬ptr∧group 冻"));
  connect(freezeGroupNoptrBtn, &QPushButton::clicked, this, [this]() { emit freezeGroupedNonPointerRequested(); });
  auto* unfreezeGroupNoptrBtn = new QPushButton(QStringLiteral("解冻有组无指针"), this);
  unfreezeGroupNoptrBtn->setToolTip(QStringLiteral("D302 ★B：¬ptr∧group 解冻"));
  connect(unfreezeGroupNoptrBtn, &QPushButton::clicked, this, [this]() { emit unfreezeGroupedNonPointerRequested(); });
  auto* copyPtrNodescAddrD303Btn = new QPushButton(QStringLiteral("复制有指针无备注址"), this);
  copyPtrNodescAddrD303Btn->setToolTip(QStringLiteral("D303 ★B：ptr∧¬desc 址复制（复用 D212 信号）"));
  connect(copyPtrNodescAddrD303Btn, &QPushButton::clicked, this, [this]() { emit copyUndescribedPointerAddressesRequested(); });
  auto* copyNoptrDescAddrOnlyBtn = new QPushButton(QStringLiteral("复制无指针有备注址"), this);
  copyNoptrDescAddrOnlyBtn->setToolTip(QStringLiteral("D304 ★B：¬ptr∧desc 址复制"));
  connect(copyNoptrDescAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit copyDescribedNonPointerAddressesOnlyRequested(); });
  auto* copyPtrGroupAddrOnlyBtn = new QPushButton(QStringLiteral("复制有指针有组址"), this);
  copyPtrGroupAddrOnlyBtn->setToolTip(QStringLiteral("D305 ★B：ptr∧group 址复制"));
  connect(copyPtrGroupAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit copyGroupedPointerAddressesOnlyRequested(); });
  auto* copyNoptrUngroupAddrOnlyBtn = new QPushButton(QStringLiteral("复制无指针无组址"), this);
  copyNoptrUngroupAddrOnlyBtn->setToolTip(QStringLiteral("D306 ★B：¬ptr∧¬group 址复制"));
  connect(copyNoptrUngroupAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit copyUngroupedNonPointerAddressesOnlyRequested(); });
  auto* copyPtrUngroupAddrOnlyBtn = new QPushButton(QStringLiteral("复制有指针无组址"), this);
  copyPtrUngroupAddrOnlyBtn->setToolTip(QStringLiteral("D307 ★B：ptr∧¬group 址复制"));
  connect(copyPtrUngroupAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit copyUngroupedPointerAddressesOnlyRequested(); });
  auto* copyNoptrGroupAddrOnlyBtn = new QPushButton(QStringLiteral("复制无指针有组址"), this);
  copyNoptrGroupAddrOnlyBtn->setToolTip(QStringLiteral("D308 ★B：¬ptr∧group 址复制"));
  connect(copyNoptrGroupAddrOnlyBtn, &QPushButton::clicked, this, [this]() { emit copyGroupedNonPointerAddressesOnlyRequested(); });
  auto* ptrNodescStatsBtn = new QPushButton(QStringLiteral("有指针无备注统计"), this);
  ptrNodescStatsBtn->setToolTip(QStringLiteral("D309 ★B：ptr∧¬desc 计数"));
  connect(ptrNodescStatsBtn, &QPushButton::clicked, this, [this]() { emit undescribedPointerStatsRequested(); });
  auto* ptrUngroupStatsBtn = new QPushButton(QStringLiteral("有指针无组统计"), this);
  ptrUngroupStatsBtn->setToolTip(QStringLiteral("D311 ★B：ptr∧¬group 计数"));
  connect(ptrUngroupStatsBtn, &QPushButton::clicked, this, [this]() { emit ungroupedPointerStatsRequested(); });
  auto* copyFrozenGroupAddrBtn = new QPushButton(QStringLiteral("复制冻且有组址"), this);
  copyFrozenGroupAddrBtn->setToolTip(QStringLiteral("D157 ★B：【ForgeLab】F-06∩F-05 · 冻∧group 有效址 → 剪贴板"));
  connect(copyFrozenGroupAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenGroupedAddressesRequested(); });
  auto* copyFrozenDescAddrBtn = new QPushButton(QStringLiteral("复制冻且有备注址"), this);
  copyFrozenDescAddrBtn->setToolTip(QStringLiteral("D159 ★B：【ForgeLab】F-06∩F-05 · 冻∧desc 有效址 → 剪贴板"));
  connect(copyFrozenDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenDescribedAddressesRequested(); });
  auto* copyUnfrozenGroupAddrBtn = new QPushButton(QStringLiteral("复制未冻且有组址"), this);
  copyUnfrozenGroupAddrBtn->setToolTip(QStringLiteral("D161 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧group 有效址 → 剪贴板"));
  connect(copyUnfrozenGroupAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenGroupedAddressesRequested(); });
  auto* copyUnfrozenDescAddrBtn = new QPushButton(QStringLiteral("复制未冻且有备注址"), this);
  copyUnfrozenDescAddrBtn->setToolTip(QStringLiteral("D163 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧desc 有效址 → 剪贴板"));
  connect(copyUnfrozenDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenDescribedAddressesRequested(); });
  auto* copyUnfrozenNoDescAddrBtn = new QPushButton(QStringLiteral("复制未冻且无备注址"), this);
  copyUnfrozenNoDescAddrBtn->setToolTip(QStringLiteral("D189 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧¬desc 有效址 → 剪贴板"));
  connect(copyUnfrozenNoDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenUndescribedAddressesRequested(); });
  auto* copyFrozenNoDescAddrBtn = new QPushButton(QStringLiteral("复制冻且无备注址"), this);
  copyFrozenNoDescAddrBtn->setToolTip(QStringLiteral("D190 ★B：【ForgeLab】F-06∩F-05 · 冻∧¬desc 有效址 → 剪贴板"));
  connect(copyFrozenNoDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenUndescribedAddressesRequested(); });
  auto* copyUnfrozenUngroupAddrBtn = new QPushButton(QStringLiteral("复制未冻且无组址"), this);
  copyUnfrozenUngroupAddrBtn->setToolTip(QStringLiteral("D191 ★B：【ForgeLab】F-06∩F-05 · ¬冻∧¬group 有效址 → 剪贴板"));
  connect(copyUnfrozenUngroupAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenUngroupedAddressesRequested(); });
  auto* copyFrozenUngroupAddrBtn = new QPushButton(QStringLiteral("复制冻且无组址"), this);
  copyFrozenUngroupAddrBtn->setToolTip(QStringLiteral("D192 ★B：【ForgeLab】F-06∩F-05 · 冻∧¬group 有效址 → 剪贴板"));
  connect(copyFrozenUngroupAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenUngroupedAddressesRequested(); });
  auto* copyUnfrozenNoPtrAddrBtn = new QPushButton(QStringLiteral("复制未冻且无指针址"), this);
  copyUnfrozenNoPtrAddrBtn->setToolTip(QStringLiteral("D195 ★B：【ForgeLab】F-06∩F-07 · ¬冻∧¬ptr 有效址 → 剪贴板"));
  connect(copyUnfrozenNoPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenNonPointerAddressesRequested(); });
  auto* copyFrozenNoPtrAddrBtn = new QPushButton(QStringLiteral("复制冻且无指针址"), this);
  copyFrozenNoPtrAddrBtn->setToolTip(QStringLiteral("D196 ★B：【ForgeLab】F-06∩F-07 · 冻∧¬ptr 有效址 → 剪贴板"));
  connect(copyFrozenNoPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenNonPointerAddressesRequested(); });
  auto* copyDescNoPtrAddrBtn = new QPushButton(QStringLiteral("复制备注且无指针址"), this);
  copyDescNoPtrAddrBtn->setToolTip(QStringLiteral("D205 ★B：【ForgeLab】F-05∩F-07 · desc∧¬ptr 有效址 → 剪贴板"));
  connect(copyDescNoPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyDescribedNonPointerAddressesRequested(); });
  auto* copyNoDescNoPtrAddrBtn = new QPushButton(QStringLiteral("复制无备注且无指针址"), this);
  copyNoDescNoPtrAddrBtn->setToolTip(QStringLiteral("D206 ★B：【ForgeLab】F-05∩F-07 · ¬desc∧¬ptr 有效址 → 剪贴板"));
  connect(copyNoDescNoPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUndescribedNonPointerAddressesRequested(); });
  auto* copyUngroupNoPtrAddrBtn = new QPushButton(QStringLiteral("复制无组且无指针址"), this);
  copyUngroupNoPtrAddrBtn->setToolTip(QStringLiteral("D209 ★B：【ForgeLab】F-05∩F-07 · ¬group∧¬ptr 有效址 → 剪贴板"));
  connect(copyUngroupNoPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedNonPointerAddressesRequested(); });
  auto* copyGroupNoPtrAddrBtn = new QPushButton(QStringLiteral("复制有组且无指针址"), this);
  copyGroupNoPtrAddrBtn->setToolTip(QStringLiteral("D210 ★B：【ForgeLab】F-05∩F-07 · group∧¬ptr 有效址 → 剪贴板"));
  connect(copyGroupNoPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedNonPointerAddressesRequested(); });
  auto* copyFrozenPtrAddrBtn = new QPushButton(QStringLiteral("复制冻且有指针址"), this);
  copyFrozenPtrAddrBtn->setToolTip(QStringLiteral("D166 ★B：【ForgeLab】F-06∩F-07 · 冻∧ptr 有效址 → 剪贴板"));
  connect(copyFrozenPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenPointerAddressesRequested(); });
  auto* copyUnfrozenPtrAddrBtn = new QPushButton(QStringLiteral("复制未冻且有指针址"), this);
  copyUnfrozenPtrAddrBtn->setToolTip(QStringLiteral("D168 ★B：【ForgeLab】F-06∩F-07 · ¬冻∧ptr 有效址 → 剪贴板"));
  connect(copyUnfrozenPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenPointerAddressesRequested(); });
  auto* copyGroupPtrAddrBtn = new QPushButton(QStringLiteral("复制有组且有指针址"), this);
  copyGroupPtrAddrBtn->setToolTip(QStringLiteral("D170 ★B：【ForgeLab】F-05∩F-07 · group∧ptr 有效址 → 剪贴板"));
  connect(copyGroupPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedPointerAddressesRequested(); });
  auto* copyDescPtrAddrBtn = new QPushButton(QStringLiteral("复制备注且有指针址"), this);
  copyDescPtrAddrBtn->setToolTip(QStringLiteral("D172 ★B：【ForgeLab】F-05∩F-07 · desc∧ptr 有效址 → 剪贴板"));
  connect(copyDescPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyDescribedPointerAddressesRequested(); });
  auto* copyNoDescPtrAddrBtn = new QPushButton(QStringLiteral("复制无备注且有指针址"), this);
  copyNoDescPtrAddrBtn->setToolTip(QStringLiteral("D212 ★B：【ForgeLab】F-05∩F-07 · ¬desc∧ptr 有效址 → 剪贴板"));
  connect(copyNoDescPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUndescribedPointerAddressesRequested(); });
  auto* copyUngroupPtrAddrBtn = new QPushButton(QStringLiteral("复制无组且有指针址"), this);
  copyUngroupPtrAddrBtn->setToolTip(QStringLiteral("D174 ★B：【ForgeLab】F-05∩F-07 · ¬group∧ptr 有效址 → 剪贴板"));
  connect(copyUngroupPtrAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUngroupedPointerAddressesRequested(); });
  addTableMenuBtn(groupBtn);
  addTableMenuBtn(pasteGroupBtn);
  addTableMenuBtn(copyGroupsBtn);
  addTableMenuBtn(copyGroupedAddrBtn);
  addTableMenuBtn(copyUngroupedAddrBtn);
  addTableMenuBtn(copyBothMarkBtn);
  addTableMenuBtn(copyGroupNoDescBtn);
  addTableMenuBtn(copyUngroupDescAddrBtn);
  addTableMenuBtn(copyUngroupNoDescAddrBtn);
  addTableMenuBtn(copyUngroupNoDescRowsBtn);
  addTableMenuBtn(copyUngroupDescRowsBtn);
  addTableMenuBtn(copyGroupNoDescRowsBtn);
  addTableMenuBtn(copyGroupDescRowsBtn);
  addTableMenuBtn(copyFrozenNoDescRowsBtn);
  addTableMenuBtn(copyUnfrozenNoDescRowsBtn);
  addTableMenuBtn(copyFrozenDescRowsBtn);
  addTableMenuBtn(copyUnfrozenDescRowsBtn);
  addTableMenuBtn(copyFrozenGroupRowsBtn);
  addTableMenuBtn(copyUnfrozenGroupRowsBtn);
  addTableMenuBtn(copyFrozenUngroupRowsBtn);
  addTableMenuBtn(copyUnfrozenUngroupRowsBtn);
  addTableMenuBtn(copyFrozenPtrRowsBtn);
  addTableMenuBtn(copyUnfrozenPtrRowsBtn);
  addTableMenuBtn(copyGroupPtrRowsBtn);
  addTableMenuBtn(copyUngroupPtrRowsBtn);
  addTableMenuBtn(copyDescPtrRowsBtn);
  addTableMenuBtn(copyNoDescPtrRowsBtn);
  addTableMenuBtn(copyFrozenNoPtrRowsBtn);
  addTableMenuBtn(copyUnfrozenNoPtrRowsBtn);
  addTableMenuBtn(copyGroupNoPtrRowsBtn);
  addTableMenuBtn(copyUngroupNoPtrRowsBtn);
  addTableMenuBtn(copyDescNoPtrRowsBtn);
  addTableMenuBtn(copyNoDescNoPtrRowsBtn);
  addTableMenuBtn(copyNoPtrRowsBtn);
  addTableMenuBtn(copyPtrRowsBtn);
  addTableMenuBtn(exportNoPtrRowsBtn);
  addTableMenuBtn(exportPtrRowsBtn);
  addTableMenuBtn(exportPtrAddrBtn);
  addTableMenuBtn(copyPtrAddrBtn);
  addTableMenuBtn(exportNoPtrAddrBtn);
  addTableMenuBtn(copyNoPtrAddrBtn);
  addTableMenuBtn(rmPtrRowsBtn);
  addTableMenuBtn(rmNoPtrRowsBtn);
  addTableMenuBtn(clearPtrMarksBtn);
  addTableMenuBtn(setAllPtrBtn);
  addTableMenuBtn(clearAllPtrBtn);
  addTableMenuBtn(ptrStatsBtn);
  addTableMenuBtn(exportAllAddrBtn);
  addTableMenuBtn(freezePtrBtn);
  addTableMenuBtn(unfreezePtrBtn);
  addTableMenuBtn(freezeNoPtrBtn);
  addTableMenuBtn(unfreezeNoPtrBtn);
  addTableMenuBtn(invertPtrBtn);
  addTableMenuBtn(clearPtrDescBtn);
  addTableMenuBtn(clearNoPtrDescBtn);
  addTableMenuBtn(clearPtrGroupBtn);
  addTableMenuBtn(clearNoPtrGroupBtn);
  addTableMenuBtn(ptrDescStatsBtn);
  addTableMenuBtn(noptrDescStatsBtn);
  addTableMenuBtn(ptrGroupStatsBtn);
  addTableMenuBtn(noptrGroupStatsBtn);
  addTableMenuBtn(freezeDescPtrBtn);
  addTableMenuBtn(unfreezeDescPtrBtn);
  addTableMenuBtn(freezeNoDescNoPtrBtn);
  addTableMenuBtn(unfreezeNoDescNoPtrBtn);
  addTableMenuBtn(freezeGroupPtrBtn);
  addTableMenuBtn(unfreezeGroupPtrBtn);
  addTableMenuBtn(freezeUngroupNoPtrBtn);
  addTableMenuBtn(unfreezeUngroupNoPtrBtn);
  addTableMenuBtn(setPtrDescBtn);
  addTableMenuBtn(clearNoptrDescAllBtn);
  addTableMenuBtn(exportPtrDescAddrBtn);
  addTableMenuBtn(exportNoptrNodescAddrBtn);
  addTableMenuBtn(exportPtrNodescAddrBtn);
  addTableMenuBtn(exportNoptrDescAddrOnlyBtn);
  addTableMenuBtn(exportPtrGroupAddrOnlyBtn);
  addTableMenuBtn(exportPtrUngroupAddrOnlyBtn);
  addTableMenuBtn(exportNoptrGroupAddrOnlyBtn);
  addTableMenuBtn(exportNoptrUngroupAddrOnlyBtn);
  addTableMenuBtn(setPtrGroupGBtn);
  addTableMenuBtn(setNoptrGroupNgBtn);
  addTableMenuBtn(freezeDescNoptrBtn);
  addTableMenuBtn(unfreezeDescNoptrBtn);
  addTableMenuBtn(freezeNodescPtrBtn);
  addTableMenuBtn(unfreezeNodescPtrBtn);
  addTableMenuBtn(freezeUngroupPtrBtn);
  addTableMenuBtn(unfreezeUngroupPtrBtn);
  addTableMenuBtn(freezeGroupNoptrBtn);
  addTableMenuBtn(unfreezeGroupNoptrBtn);
  addTableMenuBtn(copyPtrNodescAddrD303Btn);
  addTableMenuBtn(copyNoptrDescAddrOnlyBtn);
  addTableMenuBtn(copyPtrGroupAddrOnlyBtn);
  addTableMenuBtn(copyNoptrUngroupAddrOnlyBtn);
  addTableMenuBtn(copyPtrUngroupAddrOnlyBtn);
  addTableMenuBtn(copyNoptrGroupAddrOnlyBtn);
  addTableMenuBtn(ptrNodescStatsBtn);
  addTableMenuBtn(ptrUngroupStatsBtn);
  addTableMenuBtn(copyFrozenGroupAddrBtn);
  addTableMenuBtn(copyFrozenDescAddrBtn);
  addTableMenuBtn(copyUnfrozenGroupAddrBtn);
  addTableMenuBtn(copyUnfrozenDescAddrBtn);
  addTableMenuBtn(copyUnfrozenNoDescAddrBtn);
  addTableMenuBtn(copyFrozenNoDescAddrBtn);
  addTableMenuBtn(copyUnfrozenUngroupAddrBtn);
  addTableMenuBtn(copyFrozenUngroupAddrBtn);
  addTableMenuBtn(copyUnfrozenNoPtrAddrBtn);
  addTableMenuBtn(copyFrozenNoPtrAddrBtn);
  addTableMenuBtn(copyDescNoPtrAddrBtn);
  addTableMenuBtn(copyNoDescNoPtrAddrBtn);
  addTableMenuBtn(copyUngroupNoPtrAddrBtn);
  addTableMenuBtn(copyGroupNoPtrAddrBtn);
  addTableMenuBtn(copyFrozenPtrAddrBtn);
  addTableMenuBtn(copyUnfrozenPtrAddrBtn);
  addTableMenuBtn(copyGroupPtrAddrBtn);
  addTableMenuBtn(copyDescPtrAddrBtn);
  addTableMenuBtn(copyNoDescPtrAddrBtn);
  addTableMenuBtn(copyUngroupPtrAddrBtn);
  right->addLayout(groupRow);
  auto* descRow = new QHBoxLayout();
  auto* descBtn = new QPushButton(QStringLiteral("设备注"), this);
  descBtn->setToolTip(QStringLiteral("D96 ★B：【ForgeLab】F-05 Description 子集；空=清除"));
  connect(descBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    bool ok = false;
    const QString d = QInputDialog::getText(this, QStringLiteral("设备注"),
                                            QStringLiteral("备注（空=清除）"), QLineEdit::Normal,
                                            QString(), &ok);
    if (!ok) return;
    emit tableDescriptionRequested(idx, d);
  });
  auto* pasteDescBtn = new QPushButton(QStringLiteral("粘贴备注"), this);
  pasteDescBtn->setToolTip(QStringLiteral("D118 ★B：【ForgeLab】F-05 子集 · 剪贴板 → 选中行备注"));
  connect(pasteDescBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit pasteDescriptionRequested(idx);
  });
  addTableMenuBtn(descBtn);
  addTableMenuBtn(pasteDescBtn);
  auto* clearDescBtn = new QPushButton(QStringLiteral("清全部备注"), this);
  clearDescBtn->setToolTip(QStringLiteral("D123 ★B：【ForgeLab】F-05 子集 · 确认后清 description"));
  connect(clearDescBtn, &QPushButton::clicked, this,
          [this]() { emit tableClearDescriptionsRequested(); });
  addTableMenuBtn(clearDescBtn);
  auto* copyDescAddrBtn = new QPushButton(QStringLiteral("复制有备注址"), this);
  copyDescAddrBtn->setToolTip(QStringLiteral("D132 ★B：【ForgeLab】F-05 子集 · 有备注有效址 → 剪贴板"));
  connect(copyDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyDescribedAddressesRequested(); });
  addTableMenuBtn(copyDescAddrBtn);
  auto* copyNoDescAddrBtn = new QPushButton(QStringLiteral("复制无备注址"), this);
  copyNoDescAddrBtn->setToolTip(QStringLiteral("D143 ★B：【ForgeLab】F-05 子集 · 无 description 有效址 → 剪贴板"));
  connect(copyNoDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUndescribedAddressesRequested(); });
  addTableMenuBtn(copyNoDescAddrBtn);
  auto* rmNoDescBtn = new QPushButton(QStringLiteral("删无备注行"), this);
  rmNoDescBtn->setToolTip(QStringLiteral("D135 ★B：【ForgeLab】F-05 子集 · 确认后删无 description 行"));
  connect(rmNoDescBtn, &QPushButton::clicked, this,
          [this]() { emit tableRemoveUndescribedRequested(); });
  addTableMenuBtn(rmNoDescBtn);
  right->addLayout(descRow);
  auto* childBtn = new QPushButton(QStringLiteral("挂子项"), this);
  childBtn->setToolTip(QStringLiteral("D92 ★A：选中父行 → 输入偏移 → 挂一层子项"));
  connect(childBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    bool ok = false;
    const QString offText = QInputDialog::getText(
        this, QStringLiteral("挂子项"),
        QStringLiteral("相对父址偏移（十进制或 0x…）"), QLineEdit::Normal, QStringLiteral("0x0"),
        &ok);
    if (!ok) return;
    QString t = offText.trimmed();
    int base = 10;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
      t = t.mid(2);
      base = 16;
    }
    const qint64 off = t.toLongLong(&ok, base);
    if (!ok) return;
    emit tableChildRequested(idx, off);
  });
  right->addWidget(childBtn);
  auto* ptrBaseBtn = new QPushButton(QStringLiteral("指针基"), this);
  ptrBaseBtn->setToolTip(QStringLiteral("D93：切换选中根行为指针基（子项=*[父]+偏移）"));
  connect(ptrBaseBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tablePointerBaseRequested(idx, true);
  });
  auto* ptrFollowBtn = new QPushButton(QStringLiteral("指针跟随"), this);
  ptrFollowBtn->setToolTip(QStringLiteral("D93：读 *[父] 并刷新其子项地址"));
  connect(ptrFollowBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tablePointerFollowRequested(idx);
  });
  auto* ptrRow = new QHBoxLayout();
  ptrRow->addWidget(ptrBaseBtn);
  ptrRow->addWidget(ptrFollowBtn);
  right->addLayout(ptrRow);

  body->addLayout(left, 1);
  body->addLayout(mid, 2);
  body->addLayout(right, 2);
  root->addLayout(body, 1);

  status_ = new QLabel(QStringLiteral("B · 扫描"), this);
  root->addWidget(status_);

  connect(scanBtn_, &QPushButton::clicked, this, [this]() {
    if (scanRunning_) {
      emit cancelScanRequested();
    } else {
      emit startScanRequested(valueEdit_->text(), widthBox_->currentIndex(),
                              firstModeBox_ ? firstModeBox_->currentIndex() : 0);
    }
  });
  connect(nextScanBtn_, &QPushButton::clicked, this, [this]() {
    if (scanRunning_) return;
    emit nextScanRequested(valueEdit_->text(), widthBox_->currentIndex(),
                           nextModeBox_->currentIndex());
  });
  connect(results_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    const QString text = item->text();
    quint64 base = 0;
    qint64 off = 0;
    quint64 target = 0;
    QVector<quint64> bases;
    QVector<qint64> offs;
    if (parsePointerChainDeep(text, &bases, &offs, &target) && bases.size() > 1) {
      emit addPointerChainDeepRequested(bases, offs, target);
      return;
    }
    if (parsePointerChainLine(text, &base, &off, &target)) {
      emit addPointerChainRequested(base, off, target);
      return;
    }
    quint64 addr = 0;
    quint64 val = 0;
    if (!parseResultLine(text, &addr, &val)) return;
    int w = widthBox_ ? widthBox_->currentIndex() : 2;
    if (text.contains(QStringLiteral("[AOB]")) || text.contains(QStringLiteral("[STR]")))
      w = 0;  // AOB/字符串默认 Byte
    emit addResultToTableRequested(addr, val, w);
  });
  connect(tableWriteBtn_, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    bool ok = false;
    const QString t = tableValueEdit_->text().trimmed();
    quint64 v = 0;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
      v = t.mid(2).toULongLong(&ok, 16);
    } else if (widthBox_ && widthBox_->currentIndex() == 5) {
      const double d = t.toDouble(&ok);
      if (ok) {
        std::uint64_t bits = 0;
        std::memcpy(&bits, &d, sizeof(bits));
        v = bits;
      }
    } else if (t.contains(QLatin1Char('.')) ||
               (widthBox_ && widthBox_->currentIndex() == 4)) {
      const float f = t.toFloat(&ok);
      if (ok) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &f, sizeof(bits));
        v = bits;
      }
    } else {
      v = t.toULongLong(&ok, 10);
    }
    if (!ok) return;
    emit tableSetValueRequested(idx, v);
  });
  connect(tableFreezeBtn_, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    const auto* item = addressTable_->currentItem();
    const bool currentlyFrozen = item && item->text().contains(QStringLiteral("[冻]"));
    emit tableFreezeRequested(idx, !currentlyFrozen);
  });
  connect(tableRemoveBtn_, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tableRemoveRequested(idx);
  });

  setAttached(false);
  setResultsStub({});
  setAddressTableRows({});
}

bool ScanModePage::parsePointerChainDeep(const QString& line, QVector<quint64>* bases,
                                         QVector<qint64>* offsets, quint64* target) const {
  if (!bases || !offsets || !target) return false;
  bases->clear();
  offsets->clear();
  const QString s = line.trimmed();
  if (!s.contains(QLatin1Char('@'))) return false;

  // 收集 pN@0xADDR / ptr@0xADDR
  int search = 0;
  while (search < s.size()) {
    const int at = s.indexOf(QLatin1Char('@'), search);
    if (at < 0) break;
    QString tok = s.mid(at + 1).trimmed();
    tok = tok.section(QChar(0x2192), 0, 0).trimmed();
    tok = tok.section(QLatin1Char(' '), 0, 0);
    if (tok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) tok = tok.mid(2);
    bool ok = false;
    const quint64 addr = tok.toULongLong(&ok, 16);
    if (ok && addr != 0) bases->push_back(addr);
    search = at + 1;
  }
  if (bases->isEmpty()) return false;

  // 收集所有 +0xOFF（按出现顺序）
  search = 0;
  while (search < s.size()) {
    const int plus = s.indexOf(QStringLiteral("+0x"), search, Qt::CaseInsensitive);
    if (plus < 0) break;
    QString offTok = s.mid(plus + 3);
    offTok = offTok.section(QChar(0x2192), 0, 0).trimmed();
    offTok = offTok.section(QLatin1Char(' '), 0, 0);
    bool ok = false;
    const qint64 off = static_cast<qint64>(offTok.toULongLong(&ok, 16));
    if (ok) offsets->push_back(off);
    search = plus + 3;
  }
  if (offsets->isEmpty() || offsets->size() != bases->size()) return false;

  const int last0x = s.lastIndexOf(QStringLiteral("0x"), -1, Qt::CaseInsensitive);
  if (last0x < 0) return false;
  QString tgt = s.mid(last0x + 2).trimmed().section(QLatin1Char(' '), 0, 0);
  bool okT = false;
  *target = tgt.toULongLong(&okT, 16);
  return okT;
}

bool ScanModePage::parsePointerChainLine(const QString& line, quint64* base, qint64* offset,
                                         quint64* target) const {
  if (!base || !offset || !target) return false;
  const QString s = line.trimmed();
  if (!s.contains(QStringLiteral("→")) || !s.contains(QLatin1Char('@'))) return false;
  const int at = s.indexOf(QLatin1Char('@'));
  if (at < 0) return false;
  QString baseTok = s.mid(at + 1).section(QChar(0x2192), 0, 0);  // →
  baseTok = baseTok.trimmed();
  // also split on ascii arrow sequence if present as "->"
  if (baseTok.contains(QLatin1Char(' '))) baseTok = baseTok.section(QLatin1Char(' '), 0, 0);
  if (baseTok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) baseTok = baseTok.mid(2);
  bool okB = false;
  *base = baseTok.toULongLong(&okB, 16);
  if (!okB || *base == 0) return false;

  // first +0x offset after first arrow
  const int plus = s.indexOf(QStringLiteral("+0x"), at);
  if (plus < 0) return false;
  QString offTok = s.mid(plus + 1);  // skip '+'
  if (offTok.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) offTok = offTok.mid(2);
  offTok = offTok.section(QChar(0x2192), 0, 0).trimmed();
  offTok = offTok.section(QLatin1Char(' '), 0, 0);
  bool okO = false;
  *offset = static_cast<qint64>(offTok.toULongLong(&okO, 16));
  if (!okO) return false;

  // last 0x as target
  const int last0x = s.lastIndexOf(QStringLiteral("0x"), -1, Qt::CaseInsensitive);
  if (last0x < 0) return false;
  QString tgt = s.mid(last0x + 2).trimmed().section(QLatin1Char(' '), 0, 0);
  bool okT = false;
  *target = tgt.toULongLong(&okT, 16);
  return okT;
}

bool ScanModePage::parseResultLine(const QString& line, quint64* address, quint64* value) const {
  // "0xADDR  = VAL"
  const QString s = line.trimmed();
  const int eq = s.indexOf(QLatin1Char('='));
  if (eq < 0) return false;
  QString a = s.left(eq).trimmed();
  // "VAL" or "0xVAL [AOB]" → 只取第一段
  QString v = s.mid(eq + 1).trimmed().section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
  if (a.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) a = a.mid(2);
  bool okA = false;
  bool okV = false;
  const quint64 addr = a.toULongLong(&okA, 16);
  quint64 val = 0;
  if (v.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
    val = v.mid(2).toULongLong(&okV, 16);
  } else if (v.contains(QLatin1Char('.'))) {
    const float f = v.toFloat(&okV);
    if (okV) {
      std::uint32_t bits = 0;
      std::memcpy(&bits, &f, sizeof(bits));
      val = bits;
    }
  } else {
    val = v.toULongLong(&okV, 10);
  }
  if (!okA || !okV || !address || !value) return false;
  *address = addr;
  *value = val;
  return true;
}

void ScanModePage::setAttached(bool attached) {
  banner_->setVisible(!attached);
  scanBtn_->setEnabled(attached);
  refreshNextScanButton();
  status_->setText(attached ? QStringLiteral("B · 扫描 · 已附加")
                            : QStringLiteral("B · 扫描 · 未附加"));
}

void ScanModePage::setScanRunning(bool running) {
  scanRunning_ = running;
  scanBtn_->setText(running ? QStringLiteral("取消扫描") : QStringLiteral("开始扫描"));
  refreshNextScanButton();
}

void ScanModePage::setNextScanEnabled(bool enabled) {
  nextScanAllowed_ = enabled;
  refreshNextScanButton();
}

void ScanModePage::refreshNextScanButton() {
  nextScanBtn_->setEnabled(!scanRunning_ && nextScanAllowed_ && !banner_->isVisible());
}

void ScanModePage::setResultsStub(const QStringList& rows) {
  allResultRows_ = rows;
  applyResultsFilter();
}

void ScanModePage::applyResultsFilter() {
  if (!results_) return;
  results_->clear();
  if (allResultRows_.isEmpty()) {
    results_->addItem(QStringLiteral("（无结果）"));
    return;
  }
  const QString needle = resultsFilterEdit_ ? resultsFilterEdit_->text().trimmed() : QString();
  QStringList shown;
  if (needle.isEmpty()) {
    shown = allResultRows_;
  } else {
    for (const QString& row : allResultRows_) {
      if (row.contains(needle, Qt::CaseInsensitive)) shown.append(row);
    }
  }
  if (shown.isEmpty()) {
    results_->addItem(QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allResultRows_.size()));
  } else {
    results_->addItems(shown);
    if (!needle.isEmpty() && shown.size() != allResultRows_.size()) {
      results_->insertItem(0, QStringLiteral("（显示 %1 / %2）")
                                  .arg(shown.size())
                                  .arg(allResultRows_.size()));
    }
  }
}

int ScanModePage::currentTableIndex() const {
  const auto* item = addressTable_ ? addressTable_->currentItem() : nullptr;
  if (!item) return -1;
  return item->data(Qt::UserRole).toInt();
}

bool ScanModePage::floatRounded() const {
  return floatRoundBox_ && floatRoundBox_->isChecked();
}

int ScanModePage::floatDigits() const {
  if (!floatRounded() || !floatDigitsSpin_) return 0;
  return floatDigitsSpin_->value();
}

QString ScanModePage::groupNameFromHeader(const QString& text) {
  QString t = text.trimmed();
  if (t.startsWith(QStringLiteral("▾ ")) || t.startsWith(QStringLiteral("▸ "))) t = t.mid(2);
  // "name (n)" when collapsed
  const int paren = t.lastIndexOf(QStringLiteral(" ("));
  if (paren > 0 && t.endsWith(QLatin1Char(')'))) t = t.left(paren);
  if (t == QStringLiteral("（未分组）")) return QString();
  return t;
}

bool ScanModePage::eventFilter(QObject* watched, QEvent* event) {
  if (addressTable_ && watched == addressTable_->viewport()) {
    if (event->type() == QEvent::DragEnter) {
      auto* e = static_cast<QDragEnterEvent*>(event);
      if (e->source() == addressTable_ && dragSourceIndex_ >= 0) {
        e->acceptProposedAction();
        return true;
      }
    } else if (event->type() == QEvent::DragMove) {
      auto* e = static_cast<QDragMoveEvent*>(event);
      if (e->source() == addressTable_ && dragSourceIndex_ >= 0) {
        e->acceptProposedAction();
        return true;
      }
    } else if (event->type() == QEvent::Drop) {
      auto* e = static_cast<QDropEvent*>(event);
      if (e->source() != addressTable_ || dragSourceIndex_ < 0) return false;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
      const QPoint pos = e->position().toPoint();
#else
      const QPoint pos = e->pos();
#endif
      QListWidgetItem* target = addressTable_->itemAt(pos);
      if (!target || target->data(Qt::UserRole).toInt() >= 0) {
        e->ignore();
        return true;
      }
      const QString g = groupNameFromHeader(target->text());
      emit tableGroupRequested(dragSourceIndex_, g);
      e->acceptProposedAction();
      dragSourceIndex_ = -1;
      return true;
    }
  }
  return QWidget::eventFilter(watched, event);
}

void ScanModePage::setAddressTableRows(const QStringList& displayRows,
                                       const QVector<int>& rowIndices) {
  allTableTexts_ = displayRows;
  allTableIndices_ = rowIndices;
  if (allTableIndices_.size() < allTableTexts_.size()) {
    allTableIndices_.resize(allTableTexts_.size());
    for (int i = 0; i < allTableTexts_.size(); ++i) {
      if (i >= rowIndices.size()) allTableIndices_[i] = i;
    }
  }
  applyTableFilter();
}

void ScanModePage::applyTableFilter() {
  if (!addressTable_) return;
  addressTable_->clear();
  if (allTableTexts_.isEmpty()) {
    auto* empty = new QListWidgetItem(QStringLiteral("（空表）"));
    empty->setData(Qt::UserRole, -1);
    addressTable_->addItem(empty);
    return;
  }
  const QString needle = tableFilterEdit_ ? tableFilterEdit_->text().trimmed() : QString();
  const bool frozenOnly = tableFrozenOnlyBox_ && tableFrozenOnlyBox_->isChecked();
  const bool unfrozenOnly = tableUnfrozenOnlyBox_ && tableUnfrozenOnlyBox_->isChecked();
  const bool ungroupedOnly = tableUngroupedOnlyBox_ && tableUngroupedOnlyBox_->isChecked();
  const bool describedOnly = tableDescribedOnlyBox_ && tableDescribedOnlyBox_->isChecked();
  const bool undescribedOnly = tableUndescribedOnlyBox_ && tableUndescribedOnlyBox_->isChecked();
  const bool groupedOnly = tableGroupedOnlyBox_ && tableGroupedOnlyBox_->isChecked();
  const bool ptrOnly = tablePtrOnlyBox_ && tablePtrOnlyBox_->isChecked();
  const bool nonPointerOnly = tableNonPointerOnlyBox_ && tableNonPointerOnlyBox_->isChecked();
  const bool frozenGroupedOnly =
      tableFrozenGroupedOnlyBox_ && tableFrozenGroupedOnlyBox_->isChecked();
  const bool frozenDescribedOnly =
      tableFrozenDescribedOnlyBox_ && tableFrozenDescribedOnlyBox_->isChecked();
  const bool frozenUndescribedOnly =
      tableFrozenUndescribedOnlyBox_ && tableFrozenUndescribedOnlyBox_->isChecked();
  const bool frozenUngroupedOnly =
      tableFrozenUngroupedOnlyBox_ && tableFrozenUngroupedOnlyBox_->isChecked();
  const bool unfrozenUngroupedOnly =
      tableUnfrozenUngroupedOnlyBox_ && tableUnfrozenUngroupedOnlyBox_->isChecked();
  const bool unfrozenGroupedOnly =
      tableUnfrozenGroupedOnlyBox_ && tableUnfrozenGroupedOnlyBox_->isChecked();
  const bool unfrozenDescribedOnly =
      tableUnfrozenDescribedOnlyBox_ && tableUnfrozenDescribedOnlyBox_->isChecked();
  const bool unfrozenUndescribedOnly =
      tableUnfrozenUndescribedOnlyBox_ && tableUnfrozenUndescribedOnlyBox_->isChecked();
  const bool describedGroupedOnly =
      tableDescribedGroupedOnlyBox_ && tableDescribedGroupedOnlyBox_->isChecked();
  const bool undescribedGroupedOnly =
      tableUndescribedGroupedOnlyBox_ && tableUndescribedGroupedOnlyBox_->isChecked();
  const bool describedUngroupedOnly =
      tableDescribedUngroupedOnlyBox_ && tableDescribedUngroupedOnlyBox_->isChecked();
  const bool undescribedUngroupedOnly =
      tableUndescribedUngroupedOnlyBox_ && tableUndescribedUngroupedOnlyBox_->isChecked();
  const bool frozenPointerOnly =
      tableFrozenPointerOnlyBox_ && tableFrozenPointerOnlyBox_->isChecked();
  const bool unfrozenPointerOnly =
      tableUnfrozenPointerOnlyBox_ && tableUnfrozenPointerOnlyBox_->isChecked();
  const bool unfrozenNonPointerOnly =
      tableUnfrozenNonPointerOnlyBox_ && tableUnfrozenNonPointerOnlyBox_->isChecked();
  const bool frozenNonPointerOnly =
      tableFrozenNonPointerOnlyBox_ && tableFrozenNonPointerOnlyBox_->isChecked();
  const bool groupedPointerOnly =
      tableGroupedPointerOnlyBox_ && tableGroupedPointerOnlyBox_->isChecked();
  const bool describedPointerOnly =
      tableDescribedPointerOnlyBox_ && tableDescribedPointerOnlyBox_->isChecked();
  const bool undescribedPointerOnly =
      tableUndescribedPointerOnlyBox_ && tableUndescribedPointerOnlyBox_->isChecked();
  const bool ungroupedPointerOnly =
      tableUngroupedPointerOnlyBox_ && tableUngroupedPointerOnlyBox_->isChecked();
  const bool ungroupedNonPointerOnly =
      tableUngroupedNonPointerOnlyBox_ && tableUngroupedNonPointerOnlyBox_->isChecked();
  const bool groupedNonPointerOnly =
      tableGroupedNonPointerOnlyBox_ && tableGroupedNonPointerOnlyBox_->isChecked();
  const bool describedNonPointerOnly =
      tableDescribedNonPointerOnlyBox_ && tableDescribedNonPointerOnlyBox_->isChecked();
  const bool undescribedNonPointerOnly =
      tableUndescribedNonPointerOnlyBox_ && tableUndescribedNonPointerOnlyBox_->isChecked();
  int shown = 0;
  for (int i = 0; i < allTableTexts_.size(); ++i) {
    const QString& text = allTableTexts_[i];
    const int idx = (i < allTableIndices_.size()) ? allTableIndices_[i] : i;
    if (frozenOnly) {
      if (idx < 0) continue;  // 组头在仅冻下跳过
      if (!text.contains(QStringLiteral(" [冻]"))) continue;
    }
    if (unfrozenOnly) {
      if (idx < 0) continue;  // 组头在仅未冻下跳过
      if (text.contains(QStringLiteral(" [冻]"))) continue;
    }
    if (ungroupedOnly) {
      if (idx < 0) continue;  // 组头在仅无分组下跳过
      if (text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (describedOnly) {
      if (idx < 0) continue;  // 组头在仅有备注下跳过
      if (!text.contains(QStringLiteral("「"))) continue;
    }
    if (undescribedOnly) {
      if (idx < 0) continue;  // 组头在仅无备注下跳过
      if (text.contains(QStringLiteral("「"))) continue;
    }
    if (groupedOnly) {
      if (idx < 0) continue;  // 组头在仅有分组下跳过（组头非数据行）
      if (!text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (ptrOnly) {
      if (idx < 0) continue;  // 组头在仅指针基下跳过
      if (!text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (nonPointerOnly) {
      if (idx < 0) continue;  // 组头在仅无指针下跳过
      if (text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (frozenGroupedOnly) {
      if (idx < 0) continue;  // 组头在仅冻且有组下跳过
      if (!text.contains(QStringLiteral(" [冻]"))) continue;
      if (!text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (frozenDescribedOnly) {
      if (idx < 0) continue;  // 组头在仅冻且有备注下跳过
      if (!text.contains(QStringLiteral(" [冻]"))) continue;
      if (!text.contains(QStringLiteral("「"))) continue;
    }
    if (frozenUndescribedOnly) {
      if (idx < 0) continue;  // 组头在仅冻且无备注下跳过
      if (!text.contains(QStringLiteral(" [冻]"))) continue;
      if (text.contains(QStringLiteral("「"))) continue;
    }
    if (frozenUngroupedOnly) {
      if (idx < 0) continue;  // 组头在仅冻且无组下跳过
      if (!text.contains(QStringLiteral(" [冻]"))) continue;
      if (text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (unfrozenUngroupedOnly) {
      if (idx < 0) continue;  // 组头在仅未冻且无组下跳过
      if (text.contains(QStringLiteral(" [冻]"))) continue;
      if (text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (unfrozenGroupedOnly) {
      if (idx < 0) continue;  // 组头在仅未冻且有组下跳过
      if (text.contains(QStringLiteral(" [冻]"))) continue;
      if (!text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (unfrozenDescribedOnly) {
      if (idx < 0) continue;  // 组头在仅未冻且有备注下跳过
      if (text.contains(QStringLiteral(" [冻]"))) continue;
      if (!text.contains(QStringLiteral("「"))) continue;
    }
    if (unfrozenUndescribedOnly) {
      if (idx < 0) continue;  // 组头在仅未冻且无备注下跳过
      if (text.contains(QStringLiteral(" [冻]"))) continue;
      if (text.contains(QStringLiteral("「"))) continue;
    }
    if (describedGroupedOnly) {
      if (idx < 0) continue;  // 组头在仅有备注且有组下跳过
      if (!text.contains(QStringLiteral("「"))) continue;
      if (!text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (undescribedGroupedOnly) {
      if (idx < 0) continue;  // 组头在仅无备注且有组下跳过
      if (text.contains(QStringLiteral("「"))) continue;
      if (!text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (describedUngroupedOnly) {
      if (idx < 0) continue;  // 组头在仅有备注且无组下跳过
      if (!text.contains(QStringLiteral("「"))) continue;
      if (text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (undescribedUngroupedOnly) {
      if (idx < 0) continue;  // 组头在仅无备注且无组下跳过
      if (text.contains(QStringLiteral("「"))) continue;
      if (text.contains(QStringLiteral(" [g:"))) continue;
    }
    if (frozenPointerOnly) {
      if (idx < 0) continue;  // 组头在仅冻且有指针下跳过
      if (!text.contains(QStringLiteral(" [冻]"))) continue;
      if (!text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (unfrozenPointerOnly) {
      if (idx < 0) continue;  // 组头在仅未冻且有指针下跳过
      if (text.contains(QStringLiteral(" [冻]"))) continue;
      if (!text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (unfrozenNonPointerOnly) {
      if (idx < 0) continue;  // 组头在仅未冻且无指针下跳过
      if (text.contains(QStringLiteral(" [冻]"))) continue;
      if (text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (frozenNonPointerOnly) {
      if (idx < 0) continue;  // 组头在仅冻且无指针下跳过
      if (!text.contains(QStringLiteral(" [冻]"))) continue;
      if (text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (groupedPointerOnly) {
      if (idx < 0) continue;  // 组头在仅有组且有指针下跳过
      if (!text.contains(QStringLiteral(" [g:"))) continue;
      if (!text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (describedPointerOnly) {
      if (idx < 0) continue;  // 组头在仅有备注且有指针下跳过
      if (!text.contains(QStringLiteral("「"))) continue;
      if (!text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (undescribedPointerOnly) {
      if (idx < 0) continue;  // 组头在仅无备注且有指针下跳过
      if (text.contains(QStringLiteral("「"))) continue;
      if (!text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (ungroupedPointerOnly) {
      if (idx < 0) continue;  // 组头在仅无组且有指针下跳过
      if (text.contains(QStringLiteral(" [g:"))) continue;
      if (!text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (ungroupedNonPointerOnly) {
      if (idx < 0) continue;  // 组头在仅无组且无指针下跳过
      if (text.contains(QStringLiteral(" [g:"))) continue;
      if (text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (groupedNonPointerOnly) {
      if (idx < 0) continue;  // 组头在仅有组且无指针下跳过
      if (!text.contains(QStringLiteral(" [g:"))) continue;
      if (text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (describedNonPointerOnly) {
      if (idx < 0) continue;  // 组头在仅有备注且无指针下跳过
      if (!text.contains(QStringLiteral("「"))) continue;
      if (text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (undescribedNonPointerOnly) {
      if (idx < 0) continue;  // 组头在仅无备注且无指针下跳过
      if (text.contains(QStringLiteral("「"))) continue;
      if (text.contains(QStringLiteral(" [ptr]"))) continue;
    }
    if (!needle.isEmpty() && !text.contains(needle, Qt::CaseInsensitive)) continue;
    auto* item = new QListWidgetItem(text);
    item->setData(Qt::UserRole, idx);
    if (idx < 0) {
      QFont f = item->font();
      f.setBold(true);
      item->setFont(f);
      item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDropEnabled);
    } else {
      item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
    }
    addressTable_->addItem(item);
    ++shown;
  }
  if (shown == 0) {
    auto* empty = new QListWidgetItem(
        QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allTableTexts_.size()));
    empty->setData(Qt::UserRole, -1);
    addressTable_->addItem(empty);
  }
}
