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
