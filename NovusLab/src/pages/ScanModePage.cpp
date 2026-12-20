#include "pages/ScanModePage.h"

#include <functional>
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
#include <QSet>
#include <QVector>
#include <QVBoxLayout>
#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QMenu>
#include <QScrollArea>
#include <QToolButton>
#include <QVariant>
#include <QVBoxLayout>

#include <cstring>

ScanModePage::ScanModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);

  banner_ = new QWidget(this);
  auto* bl = new QHBoxLayout(banner_);
  bl->addWidget(new QLabel(QStringLiteral("请先附加进程，再扫描。"), banner_));
  bannerAttach_ = new QPushButton(QStringLiteral("附加进程"), banner_);
  bl->addWidget(bannerAttach_);
  connect(bannerAttach_, &QPushButton::clicked, this, &ScanModePage::attachRequested);
  root->addWidget(banner_);

  auto* body = new QHBoxLayout();

  auto* left = new QVBoxLayout();
  left->addWidget(new QLabel(QStringLiteral("扫描类型"), this));
  widthBox_ = new QComboBox(this);
  widthBox_->addItem(QStringLiteral("Byte"));
  widthBox_->addItem(QStringLiteral("Word"));
  widthBox_->addItem(QStringLiteral("Dword"));
  widthBox_->addItem(QStringLiteral("Qword"));
  widthBox_->addItem(QStringLiteral("Float"));
  widthBox_->addItem(QStringLiteral("Double"));
  widthBox_->setCurrentIndex(2);
  widthBox_->setToolTip(QStringLiteral("选 Float/Double 时可勾舍入"));
  left->addWidget(widthBox_);
  floatRoundBox_ = new QCheckBox(QStringLiteral("舍入"), this);
  floatRoundBox_->setToolTip(QStringLiteral("按位数做相对容差"));
  floatDigitsSpin_ = new QSpinBox(this);
  floatDigitsSpin_->setRange(1, 8);
  floatDigitsSpin_->setValue(4);
  floatDigitsSpin_->setPrefix(QStringLiteral("位数 "));
  floatDigitsSpin_->setToolTip(QStringLiteral("默认 4 位"));
  floatDigitsSpin_->setEnabled(false);
  connect(floatRoundBox_, &QCheckBox::toggled, floatDigitsSpin_, &QWidget::setEnabled);
  auto* roundRow = new QHBoxLayout();
  roundRow->setContentsMargins(0, 0, 0, 0);
  roundRow->addWidget(floatRoundBox_);
  roundRow->addWidget(floatDigitsSpin_);
  floatRoundHost_ = new QWidget(this);
  floatRoundHost_->setLayout(roundRow);
  floatRoundHost_->hide();
  left->addWidget(floatRoundHost_);

  firstModeBox_ = new QComboBox(this);
  firstModeBox_->addItem(QStringLiteral("精确值"));
  firstModeBox_->addItem(QStringLiteral("未知初始"));
  firstModeBox_->addItem(QStringLiteral("区间"));
  firstModeBox_->addItem(QStringLiteral("大于"));
  firstModeBox_->addItem(QStringLiteral("小于"));
  firstModeBox_->setToolTip(QStringLiteral("未知初始可以不填值"));
  left->addWidget(firstModeBox_);

  nextModeBox_ = new QComboBox(this);
  nextModeBox_->addItem(QStringLiteral("精确值"));
  nextModeBox_->addItem(QStringLiteral("变动了"));
  nextModeBox_->addItem(QStringLiteral("未变动"));
  nextModeBox_->addItem(QStringLiteral("增加了"));
  nextModeBox_->addItem(QStringLiteral("减少了"));
  nextModeBox_->addItem(QStringLiteral("区间"));
  nextModeBox_->addItem(QStringLiteral("大于"));
  nextModeBox_->addItem(QStringLiteral("小于"));
  nextModeBox_->addItem(QStringLiteral("增加了 X"));
  nextModeBox_->addItem(QStringLiteral("减少了 X"));
  nextModeBox_->addItem(QStringLiteral("增加了 X%"));
  nextModeBox_->addItem(QStringLiteral("减少了 X%"));
  nextModeBox_->setToolTip(QStringLiteral("相对上次结果再滤；区间/大于/小于/增减要填值"));
  left->addWidget(nextModeBox_);
  nextModeBox_->hide();

  valueEdit_ = new QLineEdit(this);
  valueEdit_->setPlaceholderText(QStringLiteral("值 · 十进制或 0x"));
  scanBtn_ = new QPushButton(QStringLiteral("开始扫描"), this);
  nextScanBtn_ = new QPushButton(QStringLiteral("再次扫描"), this);
  nextScanBtn_->setEnabled(false);
  left->addWidget(valueEdit_);
  // FB-Scan-Core：主路径仅留 开始/再次（表单提交，非命令墙）
  auto* scanMainRow = new QHBoxLayout();
  scanMainRow->addWidget(scanBtn_);
  scanMainRow->addWidget(nextScanBtn_);
  left->addLayout(scanMainRow);
  pathHint_ = new QLabel(this);
  pathHint_->hide();
  connect(valueEdit_, &QLineEdit::returnPressed, this, [this]() {
    if (scanRunning_) return;
    if (nextScanBtn_ && nextScanBtn_->isEnabled())
      nextScanBtn_->click();
    else if (scanBtn_ && scanBtn_->isEnabled())
      scanBtn_->click();
  });
  connect(firstModeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [this](int) { refreshValuePlaceholder(); });
  connect(nextModeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [this](int) { refreshValuePlaceholder(); });
  connect(widthBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [this](int) {
            refreshFloatRoundChrome();
            refreshValuePlaceholder();
          });
  refreshFloatRoundChrome();
  // 次要扫描进顶栏「扫描」菜单（FB-Chrome）；不占左栏
  auto* ptrBtn = new QPushButton(QStringLiteral("指针扫描"), this);
  ptrBtn->setToolTip(QStringLiteral("按目标地址扫指针，深度 1–4"));
  connect(ptrBtn, &QPushButton::clicked, this, [this]() { emit pointerScanRequested(); });
  auto* aobBtn = new QPushButton(QStringLiteral("AOB 扫描"), this);
  aobBtn->setToolTip(QStringLiteral("按字节模式扫，?? 为通配，可限模块"));
  connect(aobBtn, &QPushButton::clicked, this, [this]() { emit aobScanRequested(); });
  auto* strBtn = new QPushButton(QStringLiteral("字符串扫描"), this);
  strBtn->setToolTip(QStringLiteral("扫 ASCII 或 UTF-16 字符串"));
  connect(strBtn, &QPushButton::clicked, this, [this]() { emit stringScanRequested(); });
  auto* aaBtn = new QPushButton(QStringLiteral("AA（薄）"), this);
  aaBtn->setToolTip(QStringLiteral("薄脚本：alloc / fill / db"));
  connect(aaBtn, &QPushButton::clicked, this, [this]() { emit thinAaRequested(); });
  left->addStretch(1);

  auto* mid = new QVBoxLayout();
  mid->addWidget(new QLabel(QStringLiteral("结果"), this));
  resultsFilterEdit_ = new QLineEdit(this);
  resultsFilterEdit_->setPlaceholderText(QStringLiteral("过滤结果"));
  resultsFilterEdit_->setClearButtonEnabled(true);
  connect(resultsFilterEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
    applyResultsFilter();
  });
  resultsInvertFilterBox_ = new QCheckBox(QStringLiteral("不含这些字"), this);
  resultsInvertFilterBox_->setToolTip(QStringLiteral("勾上后只留下过滤框对不上的行"));
  connect(resultsInvertFilterBox_, &QCheckBox::toggled, this, [this](bool) { applyResultsFilter(); });
  resultsCountLabel_ = new QLabel(this);
  resultsCountLabel_->setStyleSheet(QStringLiteral("color: palette(mid);"));
  resultsCountLabel_->hide();
  {
    auto* fr = new QHBoxLayout();
    fr->addWidget(resultsFilterEdit_, 1);
    fr->addWidget(resultsInvertFilterBox_);
    fr->addWidget(resultsCountLabel_);
    mid->addLayout(fr);
  }
  results_ = new QListWidget(this);
  results_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  results_->setToolTip(QStringLiteral("双击加入地址表，可多选"));
  mid->addWidget(results_, 1);
  auto* copyResRow = new QHBoxLayout();
  auto* copyResBtn = new QPushButton(QStringLiteral("复制址"), this);
  copyResBtn->setToolTip(QStringLiteral("复制选中结果的地址"));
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
  auto* valBtn = new QPushButton(QStringLiteral("复制这个值"), this);
  valBtn->setToolTip(QStringLiteral("只复制等号后面的值，不复制地址"));
  connect(valBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = results_ ? results_->currentItem() : nullptr;
    if (!item || item->text().trimmed().startsWith(QStringLiteral("（"))) {
      emit copyScanValueRequested(QString(), 0);
      return;
    }
    const QString text = item->text();
    quint64 base = 0;
    qint64 off = 0;
    quint64 target = 0;
    if (parsePointerChainLine(text, &base, &off, &target)) {
      emit copyScanValueRequested(QString(), 1);
      return;
    }
    quint64 addr = 0;
    quint64 val = 0;
    if (!parseResultLine(text, &addr, &val)) {
      emit copyScanValueRequested(QString(), 1);
      return;
    }
    const int eq = text.indexOf(QLatin1Char('='));
    const QString token =
        eq < 0 ? QString()
               : text.mid(eq + 1).trimmed().section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
    if (token.isEmpty()) {
      emit copyScanValueRequested(QString(), 1);
      return;
    }
    emit copyScanValueRequested(token, 2);
  });
  auto* copyAllResBtn = new QPushButton(QStringLiteral("复制全部址"), this);
  copyAllResBtn->setToolTip(QStringLiteral("复制过滤后看得见的全部地址"));
  connect(copyAllResBtn, &QPushButton::clicked, this, [this]() {
    QStringList lines;
    const QString needle = resultsFilterEdit_ ? resultsFilterEdit_->text().trimmed() : QString();
    const bool invert = resultsInvertFilterBox_ && resultsInvertFilterBox_->isChecked();
    for (const QString& row : allResultRows_) {
      if (!needle.isEmpty()) {
        const bool hit = row.contains(needle, Qt::CaseInsensitive);
        if (invert ? hit : !hit) continue;
      }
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
  copyResRow->addWidget(valBtn);
  copyResRow->addWidget(copyAllResBtn);
  auto* goDisasmBtn = new QPushButton(QStringLiteral("跟到反汇"), this);
  goDisasmBtn->setToolTip(QStringLiteral("反汇跟到选中结果，不加入地址表"));
  connect(goDisasmBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = results_ ? results_->currentItem() : nullptr;
    if (!item) {
      emit scanResultDisasmRequested(0, false);
      return;
    }
    const QString text = item->text();
    quint64 follow = 0;
    QVector<quint64> bases;
    QVector<qint64> offs;
    quint64 target = 0;
    if (parsePointerChainDeep(text, &bases, &offs, &target) && !bases.isEmpty()) {
      follow = target != 0 ? target : bases.last();
    } else {
      quint64 base = 0;
      qint64 off = 0;
      if (parsePointerChainLine(text, &base, &off, &target)) {
        follow = target != 0 ? target : base;
      } else {
        quint64 val = 0;
        parseResultLine(text, &follow, &val);
      }
    }
    emit scanResultDisasmRequested(follow, true);
  });
  copyResRow->addWidget(goDisasmBtn);
  auto* resCmdPark = new QWidget(this);
  resCmdPark->hide();
  resCmdPark->setLayout(copyResRow);
  auto* addSelectedBtn = new QPushButton(QStringLiteral("选中入表"), this);
  addSelectedBtn->setToolTip(QStringLiteral("把选中的结果加入地址表"));
  connect(addSelectedBtn, &QPushButton::clicked, this, [this]() {
    if (!results_) return;
    const auto items = results_->selectedItems();
    if (items.isEmpty()) {
      emit bottomNoticeRequested(QStringLiteral("请先选中结果"), QString());
      return;
    }
    QStringList matched;
    for (const QListWidgetItem* item : items) {
      if (!item) continue;
      const QString text = item->text();
      if (text.startsWith(QStringLiteral("（"))) continue;
      matched.append(text);
    }
    if (matched.isEmpty()) {
      emit bottomNoticeRequested(QStringLiteral("这一行没有地址"), QString());
      return;
    }
    if (matched.size() > 100) {
      if (QMessageBox::question(
              this, QStringLiteral("选中入表"),
              QStringLiteral("将加入 %1 行（>100）。继续？").arg(matched.size()),
              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
      }
    }
    int n = 0;
    for (const QString& text : matched) {
      quint64 base = 0;
      qint64 off = 0;
      quint64 target = 0;
      QVector<quint64> bases;
      QVector<qint64> offs;
      if (parsePointerChainDeep(text, &bases, &offs, &target) && bases.size() > 1) {
        emit addPointerChainDeepRequested(bases, offs, target);
        ++n;
        continue;
      }
      if (parsePointerChainLine(text, &base, &off, &target)) {
        emit addPointerChainRequested(base, off, target);
        ++n;
        continue;
      }
      quint64 addr = 0;
      quint64 val = 0;
      if (!parseResultLine(text, &addr, &val)) continue;
      int w = widthBox_ ? widthBox_->currentIndex() : 2;
      if (text.contains(QStringLiteral("[AOB]")) || text.contains(QStringLiteral("[STR]"))) w = 0;
      emit addResultToTableRequested(addr, val, w);
      ++n;
    }
    if (status_) status_->setText(QStringLiteral("已入表 %1 行").arg(n));
    emit selectedResultsAdded(n);
  });
  auto* addAllBtn = new QPushButton(QStringLiteral("全部入表"), this);
  addAllBtn->setToolTip(QStringLiteral("把过滤后看得见的结果全部加入地址表"));
  connect(addAllBtn, &QPushButton::clicked, this, [this]() {
    const QString needle = resultsFilterEdit_ ? resultsFilterEdit_->text().trimmed() : QString();
    const bool invert = resultsInvertFilterBox_ && resultsInvertFilterBox_->isChecked();
    QStringList matched;
    for (const QString& row : allResultRows_) {
      if (!needle.isEmpty()) {
        const bool hit = row.contains(needle, Qt::CaseInsensitive);
        if (invert ? hit : !hit) continue;
      }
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
  // 全部入表：结果右键；不占列表底下
  auto* resIoRow = new QHBoxLayout();
  auto* clearResBtn = new QPushButton(QStringLiteral("清空结果"), this);
  clearResBtn->setToolTip(QStringLiteral("清空扫描结果"));
  connect(clearResBtn, &QPushButton::clicked, this, [this]() { emit clearResultsRequested(); });
  auto* exportResBtn = new QPushButton(QStringLiteral("导出结果"), this);
  exportResBtn->setToolTip(QStringLiteral("把扫描结果存成文本"));
  connect(exportResBtn, &QPushButton::clicked, this, [this]() {
    emit exportResultsRequested(allResultRows_);
  });
  auto* resultStatsBtn = new QPushButton(QStringLiteral("结果统计"), this);
  resultStatsBtn->setToolTip(QStringLiteral("看有多少条扫描结果"));
  connect(resultStatsBtn, &QPushButton::clicked, this,
          [this]() { emit resultStatsRequested(allResultRows_.size()); });
  resIoRow->addWidget(clearResBtn);
  resIoRow->addWidget(exportResBtn);
  resIoRow->addWidget(resultStatsBtn);
  // 清空/导出/统计：结果右键与「扫描」菜单，不占中栏

  auto* right = new QVBoxLayout();
  right->addWidget(new QLabel(QStringLiteral("地址表"), this));
  {
    auto* goRow = new QHBoxLayout();
    auto* goBtn = new QPushButton(QStringLiteral("跟表行"), this);
    goBtn->setToolTip(QStringLiteral("反汇跟到选中表行，不打开 Dump"));
    connect(goBtn, &QPushButton::clicked, this, [this]() {
      emit tableDisasmRequested(currentTableIndex());
    });
    goRow->addWidget(goBtn);
    auto* descBtn = new QPushButton(QStringLiteral("复制描述"), this);
    descBtn->setToolTip(QStringLiteral("只复制选中表行备注里的字"));
    connect(descBtn, &QPushButton::clicked, this, [this]() {
      const int idx = currentTableIndex();
      const auto* item = addressTable_ ? addressTable_->currentItem() : nullptr;
      if (idx < 0 || !item) {
        emit copyTableDescriptionRequested(QString(), 0);
        return;
      }
      const QString text = item->text();
      const int open = text.indexOf(QStringLiteral("「"));
      const int close = open < 0 ? -1 : text.indexOf(QStringLiteral("」"), open + 1);
      if (open < 0 || close <= open + 1) {
        emit copyTableDescriptionRequested(QString(), 1);
        return;
      }
      emit copyTableDescriptionRequested(text.mid(open + 1, close - open - 1), 2);
    });
    goRow->addWidget(descBtn);
    goRow->addStretch(1);
    // 跟表行 / 复制描述：右键 + 地址表菜单，不占右栏
  }
  tableFilterEdit_ = new QLineEdit(this);
  tableFilterEdit_->setPlaceholderText(QStringLiteral("过滤地址表"));
  tableFilterEdit_->setClearButtonEnabled(true);
  connect(tableFilterEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
    applyTableFilter();
  });
  auto* tableFilterBtn = new QToolButton(this);
  tableFilterBtn->setText(QStringLiteral("过滤"));
  tableFilterBtn->setToolTip(QStringLiteral("冻/备注/分组等细筛"));
  tableFilterBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
  connect(tableFilterBtn, &QToolButton::clicked, this, &ScanModePage::showTableFilterDialog);
  {
    auto* tf = new QHBoxLayout();
    tf->setContentsMargins(0, 0, 0, 0);
    tf->addWidget(tableFilterEdit_, 1);
    tf->addWidget(tableFilterBtn);
    right->addLayout(tf);
  }
  tableFrozenOnlyBox_ = new QCheckBox(QStringLiteral("仅冻"), this);
  tableFrozenOnlyBox_->setToolTip(QStringLiteral("只显示已冻结的行"));
  connect(tableFrozenOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenOnlyBox_);
  tableUnfrozenOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻"), this);
  tableUnfrozenOnlyBox_->setToolTip(QStringLiteral("只显示未冻结的行"));
  connect(tableUnfrozenOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenOnlyBox_);
  tableUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅无分组"), this);
  tableUngroupedOnlyBox_->setToolTip(QStringLiteral("只显示没有分组的行"));
  connect(tableUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUngroupedOnlyBox_);
  tableDescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注"), this);
  tableDescribedOnlyBox_->setToolTip(QStringLiteral("只显示有备注的行"));
  connect(tableDescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedOnlyBox_);
  tableUndescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注"), this);
  tableUndescribedOnlyBox_->setToolTip(QStringLiteral("只显示没有备注的行"));
  connect(tableUndescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedOnlyBox_);
  tableGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅有分组"), this);
  tableGroupedOnlyBox_->setToolTip(QStringLiteral("只显示有分组的行"));
  connect(tableGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableGroupedOnlyBox_);
  tablePtrOnlyBox_ = new QCheckBox(QStringLiteral("仅指针基"), this);
  tablePtrOnlyBox_->setToolTip(QStringLiteral("只显示指针基址行"));
  connect(tablePtrOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tablePtrOnlyBox_);
  tableNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无指针"), this);
  tableNonPointerOnlyBox_->setToolTip(QStringLiteral("只显示不是指针基的行"));
  connect(tableNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableNonPointerOnlyBox_);
  tableFrozenGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且有组"), this);
  tableFrozenGroupedOnlyBox_->setToolTip(
      QStringLiteral("只显示既冻结又有分组的行"));
  connect(tableFrozenGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenGroupedOnlyBox_);
  tableFrozenDescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且有备注"), this);
  tableFrozenDescribedOnlyBox_->setToolTip(
      QStringLiteral("只显示既冻结又有备注的行"));
  connect(tableFrozenDescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenDescribedOnlyBox_);
  tableFrozenUndescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且无备注"), this);
  tableFrozenUndescribedOnlyBox_->setToolTip(
      QStringLiteral("只显示冻结且没有备注的行"));
  connect(tableFrozenUndescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenUndescribedOnlyBox_);
  tableFrozenUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且无组"), this);
  tableFrozenUngroupedOnlyBox_->setToolTip(
      QStringLiteral("只显示冻结且没有分组的行"));
  connect(tableFrozenUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenUngroupedOnlyBox_);
  tableUnfrozenUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且无组"), this);
  tableUnfrozenUngroupedOnlyBox_->setToolTip(
      QStringLiteral("只显示未冻结且没有分组的行"));
  connect(tableUnfrozenUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenUngroupedOnlyBox_);
  tableUnfrozenGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且有组"), this);
  tableUnfrozenGroupedOnlyBox_->setToolTip(
      QStringLiteral("只显示未冻结且有分组的行"));
  connect(tableUnfrozenGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenGroupedOnlyBox_);
  tableUnfrozenDescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且有备注"), this);
  tableUnfrozenDescribedOnlyBox_->setToolTip(
      QStringLiteral("只显示未冻结且有备注的行"));
  connect(tableUnfrozenDescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenDescribedOnlyBox_);
  tableUnfrozenUndescribedOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且无备注"), this);
  tableUnfrozenUndescribedOnlyBox_->setToolTip(
      QStringLiteral("只显示未冻结且没有备注的行"));
  connect(tableUnfrozenUndescribedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenUndescribedOnlyBox_);
  tableDescribedGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注且有组"), this);
  tableDescribedGroupedOnlyBox_->setToolTip(
      QStringLiteral("只显示既有备注又有分组的行"));
  connect(tableDescribedGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedGroupedOnlyBox_);
  tableUndescribedGroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注且有组"), this);
  tableUndescribedGroupedOnlyBox_->setToolTip(
      QStringLiteral("只显示没有备注但有分组的行"));
  connect(tableUndescribedGroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedGroupedOnlyBox_);
  tableDescribedUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注且无组"), this);
  tableDescribedUngroupedOnlyBox_->setToolTip(
      QStringLiteral("只显示有备注但没有分组的行"));
  connect(tableDescribedUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedUngroupedOnlyBox_);
  tableUndescribedUngroupedOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注且无组"), this);
  tableUndescribedUngroupedOnlyBox_->setToolTip(
      QStringLiteral("只显示既没有备注也没有分组的行"));
  connect(tableUndescribedUngroupedOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedUngroupedOnlyBox_);
  tableFrozenPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且有指针"), this);
  tableFrozenPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示既冻结又是指针基的行"));
  connect(tableFrozenPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenPointerOnlyBox_);
  tableUnfrozenPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且有指针"), this);
  tableUnfrozenPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示未冻结且是指针基的行"));
  connect(tableUnfrozenPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenPointerOnlyBox_);
  tableUnfrozenNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅未冻且无指针"), this);
  tableUnfrozenNonPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示未冻结且不是指针基的行"));
  connect(tableUnfrozenNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUnfrozenNonPointerOnlyBox_);
  tableFrozenNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅冻且无指针"), this);
  tableFrozenNonPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示冻结且不是指针基的行"));
  connect(tableFrozenNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableFrozenNonPointerOnlyBox_);
  tableGroupedPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅有组且有指针"), this);
  tableGroupedPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示既有分组又是指针基的行"));
  connect(tableGroupedPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableGroupedPointerOnlyBox_);
  tableDescribedPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注且有指针"), this);
  tableDescribedPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示既有备注又是指针基的行"));
  connect(tableDescribedPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedPointerOnlyBox_);
  tableUndescribedPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注且有指针"), this);
  tableUndescribedPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示没有备注但是指针基的行"));
  connect(tableUndescribedPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedPointerOnlyBox_);
  tableUngroupedPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无组且有指针"), this);
  tableUngroupedPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示没有分组但是指针基的行"));
  connect(tableUngroupedPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUngroupedPointerOnlyBox_);
  tableUngroupedNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无组且无指针"), this);
  tableUngroupedNonPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示没有分组且不是指针基的行"));
  connect(tableUngroupedNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUngroupedNonPointerOnlyBox_);
  tableGroupedNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅有组且无指针"), this);
  tableGroupedNonPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示有分组但不是指针基的行"));
  connect(tableGroupedNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableGroupedNonPointerOnlyBox_);
  tableDescribedNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅有备注且无指针"), this);
  tableDescribedNonPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示有备注但不是指针基的行"));
  connect(tableDescribedNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableDescribedNonPointerOnlyBox_);
  tableUndescribedNonPointerOnlyBox_ = new QCheckBox(QStringLiteral("仅无备注且无指针"), this);
  tableUndescribedNonPointerOnlyBox_->setToolTip(
      QStringLiteral("只显示没有备注且不是指针基的行"));
  connect(tableUndescribedNonPointerOnlyBox_, &QCheckBox::toggled, this, [this](bool) { applyTableFilter(); });
  right->addWidget(tableUndescribedNonPointerOnlyBox_);
  addressTable_ = new QListWidget(this);
  addressTable_->setToolTip(
      QStringLiteral("单击组头折叠；把行拖到组头可改分组"));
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
  tableValueEdit_->setPlaceholderText(QStringLiteral("选中行，填值后回车写入"));
  right->addWidget(tableValueEdit_);
  connect(tableValueEdit_, &QLineEdit::returnPressed, this, [this]() {
    if (tableWriteBtn_) tableWriteBtn_->click();
  });
  auto* tableBtns = new QHBoxLayout();
  tableWriteBtn_ = new QPushButton(QStringLiteral("改值写入"), this);
  tableWriteBtn_->setToolTip(QStringLiteral("把下面填的值写进选中行"));
  auto* refreshBtn = new QPushButton(QStringLiteral("刷新值"), this);
  refreshBtn->setToolTip(QStringLiteral("重读当前看得见的行，并数成功/失败/变化"));
  connect(refreshBtn, &QPushButton::clicked, this, [this]() { emit tableRefreshRequested(); });
  tableBtns->addWidget(refreshBtn);
  tableRefreshStatusLabel_ = new QLabel(QStringLiteral("刷值：—"), this);
  tableRefreshStatusLabel_->setStyleSheet(QStringLiteral("color: palette(mid);"));
  tableRefreshStatusLabel_->setToolTip(QStringLiteral("最近一次刷值的结果"));
  tableBtns->addWidget(tableRefreshStatusLabel_);
  auto* dumpHereBtn = new QPushButton(QStringLiteral("Dump此址"), this);
  dumpHereBtn->setToolTip(QStringLiteral("打开选中地址的内存 Dump"));
  connect(dumpHereBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tableDumpRequested(idx);
  });
  tableBtns->addWidget(dumpHereBtn);
  auto* copyTblBtn = new QPushButton(QStringLiteral("复制址"), this);
  copyTblBtn->setToolTip(QStringLiteral("复制选中表行的地址"));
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
  tableFreezeBtn_->setToolTip(QStringLiteral("冻住或解冻选中行"));
  tableRemoveBtn_ = new QPushButton(QStringLiteral("删除"), this);
  tableRemoveBtn_->setToolTip(QStringLiteral("从表里删掉选中行"));
  tableBtns->addWidget(tableWriteBtn_);
  tableBtns->addWidget(tableFreezeBtn_);
  tableBtns->addWidget(tableRemoveBtn_);
  auto* copyRowBtn = new QPushButton(QStringLiteral("复制表行"), this);
  copyRowBtn->setToolTip(QStringLiteral("复制选中的这一行到剪贴板"));
  connect(copyRowBtn, &QPushButton::clicked, this, [this]() {
    const auto* item = addressTable_->currentItem();
    if (!item) return;
    const int idx = item->data(Qt::UserRole).toInt();
    if (idx < 0) return;  // 组头跳过
    emit copyTableRowRequested(item->text());
  });
  auto* dupBtn = new QPushButton(QStringLiteral("再加入"), this);
  dupBtn->setToolTip(QStringLiteral("再往表里加一份同样的地址"));
  connect(dupBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tableDuplicateRequested(idx);
  });
  tableBtns->addWidget(copyRowBtn);
  tableBtns->addWidget(dupBtn);
  // FB-Table-Suite → 顶栏/右键（页内条隐藏）
  tableSuiteBar_ = new QWidget(this);
  auto* tableSuiteRow = new QHBoxLayout(tableSuiteBar_);
  tableSuiteRow->setContentsMargins(0, 0, 0, 0);
  tableSuiteRow->setSpacing(4);
  auto addTableSuiteBtn = [&](QPushButton* btn) {
    if (!btn) return;
    btn->setMaximumHeight(28);
    tableSuiteRow->addWidget(btn);
  };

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
  QMenu* mTblArchive = makeTableMenu(QStringLiteral("归档工具 ▾"));
  tableArchiveMenu_ = mTblArchive;
  tableMenuRow->addStretch(1);
  auto addTableMenuBtn = [&](QPushButton* btn) {
    if (!btn) return;
    btn->hide();
    QAction* act = mTblArchive->addAction(btn->text());
    act->setToolTip(btn->toolTip());
    QObject::connect(act, &QAction::triggered, btn, &QPushButton::click);
  };

  // 不进 right 布局：tableBtns / suite / 归档 由 hidePageCommandChrome 收纳
  auto* freezeAllRow = new QHBoxLayout();
  auto* freezeAllBtn = new QPushButton(QStringLiteral("全冻"), this);
  freezeAllBtn->setToolTip(QStringLiteral("冻结表里全部行"));
  connect(freezeAllBtn, &QPushButton::clicked, this, [this]() { emit tableFreezeAllRequested(true); });
  auto* unfreezeAllBtn = new QPushButton(QStringLiteral("全解"), this);
  unfreezeAllBtn->setToolTip(QStringLiteral("解冻表里全部行"));
  connect(unfreezeAllBtn, &QPushButton::clicked, this,
          [this]() { emit tableFreezeAllRequested(false); });
  auto* invertFreezeBtn = new QPushButton(QStringLiteral("反转冻结"), this);
  invertFreezeBtn->setToolTip(QStringLiteral("冻的解掉，没冻的冻上"));
  connect(invertFreezeBtn, &QPushButton::clicked, this,
          [this]() { emit tableInvertFreezeRequested(); });
  addTableSuiteBtn(freezeAllBtn);
  addTableSuiteBtn(unfreezeAllBtn);
  addTableSuiteBtn(invertFreezeBtn);
  auto* clearTableBtn = new QPushButton(QStringLiteral("清空表"), this);
  clearTableBtn->setToolTip(QStringLiteral("确认后清空整张地址表"));
  connect(clearTableBtn, &QPushButton::clicked, this, [this]() { emit tableClearRequested(); });
  addTableSuiteBtn(clearTableBtn);
  auto* rmFrozenBtn = new QPushButton(QStringLiteral("删冻行"), this);
  rmFrozenBtn->setToolTip(QStringLiteral("确认后删掉全部已冻结的行"));
  connect(rmFrozenBtn, &QPushButton::clicked, this, [this]() { emit tableRemoveFrozenRequested(); });
  addTableMenuBtn(rmFrozenBtn);
  auto* rmUnfrozenBtn = new QPushButton(QStringLiteral("删未冻行"), this);
  rmUnfrozenBtn->setToolTip(QStringLiteral("确认后删掉未冻结的行，留下冻着的"));
  connect(rmUnfrozenBtn, &QPushButton::clicked, this,
          [this]() { emit tableRemoveUnfrozenRequested(); });
  addTableMenuBtn(rmUnfrozenBtn);
  auto* exportFrozenBtn = new QPushButton(QStringLiteral("导出冻行"), this);
  exportFrozenBtn->setToolTip(QStringLiteral("只把已冻结的行存成文本"));
  connect(exportFrozenBtn, &QPushButton::clicked, this,
          [this]() { emit exportFrozenRowsRequested(); });
  addTableMenuBtn(exportFrozenBtn);
  auto* copyFrozenBtn = new QPushButton(QStringLiteral("复制冻址"), this);
  copyFrozenBtn->setToolTip(QStringLiteral("复制已冻结行的地址"));
  connect(copyFrozenBtn, &QPushButton::clicked, this,
          [this]() { emit copyFrozenAddressesRequested(); });
  addTableMenuBtn(copyFrozenBtn);
  auto* exportUnfrozenBtn = new QPushButton(QStringLiteral("导出未冻行"), this);
  exportUnfrozenBtn->setToolTip(QStringLiteral("只把未冻结的行存成文本"));
  connect(exportUnfrozenBtn, &QPushButton::clicked, this,
          [this]() { emit exportUnfrozenRowsRequested(); });
  addTableMenuBtn(exportUnfrozenBtn);
  auto* copyUnfrozenBtn = new QPushButton(QStringLiteral("复制未冻址"), this);
  copyUnfrozenBtn->setToolTip(QStringLiteral("复制未冻结行的地址"));
  connect(copyUnfrozenBtn, &QPushButton::clicked, this,
          [this]() { emit copyUnfrozenAddressesRequested(); });
  addTableMenuBtn(copyUnfrozenBtn);
  auto* copyAllTblAddrBtn = new QPushButton(QStringLiteral("复制全部表址"), this);
  copyAllTblAddrBtn->setToolTip(QStringLiteral("复制表里全部有效地址"));
  connect(copyAllTblAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyAllTableAddressesRequested(); });
  addTableMenuBtn(copyAllTblAddrBtn);
  // freezeAllRow 空：按钮已进 suite
  auto* foldRow = new QHBoxLayout();
  auto* foldAllBtn = new QPushButton(QStringLiteral("全折"), this);
  foldAllBtn->setToolTip(QStringLiteral("折叠全部分组"));
  connect(foldAllBtn, &QPushButton::clicked, this, [this]() { emit tableFoldAllRequested(true); });
  auto* expandAllBtn = new QPushButton(QStringLiteral("全展"), this);
  expandAllBtn->setToolTip(QStringLiteral("展开全部分组"));
  connect(expandAllBtn, &QPushButton::clicked, this, [this]() { emit tableFoldAllRequested(false); });
  addTableMenuBtn(foldAllBtn);
  addTableMenuBtn(expandAllBtn);
  auto* clearGroupsBtn = new QPushButton(QStringLiteral("清全部分组"), this);
  clearGroupsBtn->setToolTip(QStringLiteral("确认后清掉全部分组名"));
  connect(clearGroupsBtn, &QPushButton::clicked, this,
          [this]() { emit tableClearGroupsRequested(); });
  addTableMenuBtn(clearGroupsBtn);
  auto* rmUngroupedBtn = new QPushButton(QStringLiteral("删无分组行"), this);
  rmUngroupedBtn->setToolTip(QStringLiteral("确认后删掉没有分组的行"));
  connect(rmUngroupedBtn, &QPushButton::clicked, this,
          [this]() { emit tableRemoveUngroupedRequested(); });
  addTableMenuBtn(rmUngroupedBtn);
  auto* groupStatsBtn = new QPushButton(QStringLiteral("分组统计"), this);
  groupStatsBtn->setToolTip(QStringLiteral("看有多少行有分组、多少没有"));
  connect(groupStatsBtn, &QPushButton::clicked, this, [this]() { emit groupStatsRequested(); });
  addTableMenuBtn(groupStatsBtn);
  auto* statsBtn = new QPushButton(QStringLiteral("表统计"), this);
  statsBtn->setToolTip(QStringLiteral("看表里有多少行、冻了多少"));
  connect(statsBtn, &QPushButton::clicked, this, [this]() { emit tableStatsRequested(); });
  addTableMenuBtn(statsBtn);
  auto* descStatsBtn = new QPushButton(QStringLiteral("备注统计"), this);
  descStatsBtn->setToolTip(QStringLiteral("看有多少行有备注、多少没有"));
  connect(descStatsBtn, &QPushButton::clicked, this, [this]() { emit descriptionStatsRequested(); });
  addTableMenuBtn(descStatsBtn);
  // foldRow 空：按钮已进归档菜单
  auto* tableIo = new QHBoxLayout();
  auto* saveBtn = new QPushButton(QStringLiteral("保存表"), this);
  saveBtn->setToolTip(QStringLiteral("存成 .nltable.json 或 .CT"));
  auto* loadBtn = new QPushButton(QStringLiteral("加载表"), this);
  loadBtn->setToolTip(QStringLiteral("从文件加载地址表"));
  connect(saveBtn, &QPushButton::clicked, this, [this]() { emit tableSaveRequested(); });
  connect(loadBtn, &QPushButton::clicked, this, [this]() { emit tableLoadRequested(); });
  addTableSuiteBtn(saveBtn);
  addTableSuiteBtn(loadBtn);
  tableSuiteRow->addStretch(1);
  auto* exportTblTxtBtn = new QPushButton(QStringLiteral("导出表文本"), this);
  exportTblTxtBtn->setToolTip(QStringLiteral("把看得见的表行存成文本"));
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
  // tableIo 空：保存/加载已进 suite
  auto* pasteAddrBtn = new QPushButton(QStringLiteral("粘贴址入表"), this);
  pasteAddrBtn->setToolTip(QStringLiteral("把剪贴板里的地址粘进表"));
  connect(pasteAddrBtn, &QPushButton::clicked, this, [this]() { emit pasteAddressesRequested(); });
  auto* groupRow = new QHBoxLayout();
  auto* groupBtn = new QPushButton(QStringLiteral("设分组"), this);
  groupBtn->setToolTip(QStringLiteral("给选中行设分组名；表按组缩进显示"));
  connect(groupBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) {
      emit bottomNoticeRequested(QStringLiteral("请先选中表行"), QString());
      return;
    }
    bool ok = false;
    const QString g = QInputDialog::getText(this, QStringLiteral("设分组"),
                                            QStringLiteral("分组名（空=清除）"), QLineEdit::Normal,
                                            QString(), &ok);
    if (!ok) return;
    emit tableGroupRequested(idx, g);
  });
  auto* pasteGroupBtn = new QPushButton(QStringLiteral("粘贴分组"), this);
  pasteGroupBtn->setToolTip(QStringLiteral("用剪贴板文字当选中行的分组名"));
  connect(pasteGroupBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit pasteGroupRequested(idx);
  });
  auto* copyGroupsBtn = new QPushButton(QStringLiteral("复制分组名"), this);
  copyGroupsBtn->setToolTip(QStringLiteral("复制表里用过的分组名"));
  connect(copyGroupsBtn, &QPushButton::clicked, this, [this]() { emit copyGroupNamesRequested(); });
  auto* copyGroupedAddrBtn = new QPushButton(QStringLiteral("复制有分组址"), this);
  copyGroupedAddrBtn->setToolTip(QStringLiteral("复制有分组行的有效地址"));
  connect(copyGroupedAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyGroupedAddressesRequested(); });
  auto* copyUngroupedAddrBtn = new QPushButton(QStringLiteral("复制无分组址"), this);
  copyUngroupedAddrBtn->setToolTip(QStringLiteral("复制没有分组行的有效地址"));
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

  // D1162–D1361 ★B
  auto* d1162BBtn = new QPushButton(QStringLiteral("冻全部有组Ⅹ"), this);
  d1162BBtn->setToolTip(QStringLiteral("D1162 ★B"));
  connect(d1162BBtn, &QPushButton::clicked, this, [this]() { emit nlD1162BRequested(); });
  addTableMenuBtn(d1162BBtn);
  auto* d1163BBtn = new QPushButton(QStringLiteral("解冻全部有组Ⅹ"), this);
  d1163BBtn->setToolTip(QStringLiteral("D1163 ★B"));
  connect(d1163BBtn, &QPushButton::clicked, this, [this]() { emit nlD1163BRequested(); });
  addTableMenuBtn(d1163BBtn);
  auto* d1164BBtn = new QPushButton(QStringLiteral("冻全部无组Ⅹ"), this);
  d1164BBtn->setToolTip(QStringLiteral("D1164 ★B"));
  connect(d1164BBtn, &QPushButton::clicked, this, [this]() { emit nlD1164BRequested(); });
  addTableMenuBtn(d1164BBtn);
  auto* d1165BBtn = new QPushButton(QStringLiteral("解冻全部无组Ⅹ"), this);
  d1165BBtn->setToolTip(QStringLiteral("D1165 ★B"));
  connect(d1165BBtn, &QPushButton::clicked, this, [this]() { emit nlD1165BRequested(); });
  addTableMenuBtn(d1165BBtn);
  auto* d1166BBtn = new QPushButton(QStringLiteral("冻全部有备注Ⅹ"), this);
  d1166BBtn->setToolTip(QStringLiteral("D1166 ★B"));
  connect(d1166BBtn, &QPushButton::clicked, this, [this]() { emit nlD1166BRequested(); });
  addTableMenuBtn(d1166BBtn);
  auto* d1167BBtn = new QPushButton(QStringLiteral("解冻全部有备注Ⅹ"), this);
  d1167BBtn->setToolTip(QStringLiteral("D1167 ★B"));
  connect(d1167BBtn, &QPushButton::clicked, this, [this]() { emit nlD1167BRequested(); });
  addTableMenuBtn(d1167BBtn);
  auto* d1168BBtn = new QPushButton(QStringLiteral("冻全部无备注Ⅹ"), this);
  d1168BBtn->setToolTip(QStringLiteral("D1168 ★B"));
  connect(d1168BBtn, &QPushButton::clicked, this, [this]() { emit nlD1168BRequested(); });
  addTableMenuBtn(d1168BBtn);
  auto* d1169BBtn = new QPushButton(QStringLiteral("解冻全部无备注Ⅹ"), this);
  d1169BBtn->setToolTip(QStringLiteral("D1169 ★B"));
  connect(d1169BBtn, &QPushButton::clicked, this, [this]() { emit nlD1169BRequested(); });
  addTableMenuBtn(d1169BBtn);
  auto* d1170BBtn = new QPushButton(QStringLiteral("冻全部有指针Ⅹ"), this);
  d1170BBtn->setToolTip(QStringLiteral("D1170 ★B"));
  connect(d1170BBtn, &QPushButton::clicked, this, [this]() { emit nlD1170BRequested(); });
  addTableMenuBtn(d1170BBtn);
  auto* d1171BBtn = new QPushButton(QStringLiteral("解冻全部有指针Ⅹ"), this);
  d1171BBtn->setToolTip(QStringLiteral("D1171 ★B"));
  connect(d1171BBtn, &QPushButton::clicked, this, [this]() { emit nlD1171BRequested(); });
  addTableMenuBtn(d1171BBtn);
  auto* d1172BBtn = new QPushButton(QStringLiteral("冻全部无指针Ⅹ"), this);
  d1172BBtn->setToolTip(QStringLiteral("D1172 ★B"));
  connect(d1172BBtn, &QPushButton::clicked, this, [this]() { emit nlD1172BRequested(); });
  addTableMenuBtn(d1172BBtn);
  auto* d1173BBtn = new QPushButton(QStringLiteral("解冻全部无指针Ⅹ"), this);
  d1173BBtn->setToolTip(QStringLiteral("D1173 ★B"));
  connect(d1173BBtn, &QPushButton::clicked, this, [this]() { emit nlD1173BRequested(); });
  addTableMenuBtn(d1173BBtn);
  auto* d1174BBtn = new QPushButton(QStringLiteral("清空全部备注Ⅹ"), this);
  d1174BBtn->setToolTip(QStringLiteral("D1174 ★B"));
  connect(d1174BBtn, &QPushButton::clicked, this, [this]() { emit nlD1174BRequested(); });
  addTableMenuBtn(d1174BBtn);
  auto* d1175BBtn = new QPushButton(QStringLiteral("清空全部分组Ⅹ"), this);
  d1175BBtn->setToolTip(QStringLiteral("D1175 ★B"));
  connect(d1175BBtn, &QPushButton::clicked, this, [this]() { emit nlD1175BRequested(); });
  addTableMenuBtn(d1175BBtn);
  auto* d1176BBtn = new QPushButton(QStringLiteral("删除全部冻结Ⅹ"), this);
  d1176BBtn->setToolTip(QStringLiteral("D1176 ★B"));
  connect(d1176BBtn, &QPushButton::clicked, this, [this]() { emit nlD1176BRequested(); });
  addTableMenuBtn(d1176BBtn);
  auto* d1177BBtn = new QPushButton(QStringLiteral("删除全部未冻Ⅹ"), this);
  d1177BBtn->setToolTip(QStringLiteral("D1177 ★B"));
  connect(d1177BBtn, &QPushButton::clicked, this, [this]() { emit nlD1177BRequested(); });
  addTableMenuBtn(d1177BBtn);
  auto* d1178BBtn = new QPushButton(QStringLiteral("删除全部无备注Ⅹ"), this);
  d1178BBtn->setToolTip(QStringLiteral("D1178 ★B"));
  connect(d1178BBtn, &QPushButton::clicked, this, [this]() { emit nlD1178BRequested(); });
  addTableMenuBtn(d1178BBtn);
  auto* d1179BBtn = new QPushButton(QStringLiteral("删除全部无组Ⅹ"), this);
  d1179BBtn->setToolTip(QStringLiteral("D1179 ★B"));
  connect(d1179BBtn, &QPushButton::clicked, this, [this]() { emit nlD1179BRequested(); });
  addTableMenuBtn(d1179BBtn);
  auto* d1180BBtn = new QPushButton(QStringLiteral("删除全部指针Ⅹ"), this);
  d1180BBtn->setToolTip(QStringLiteral("D1180 ★B"));
  connect(d1180BBtn, &QPushButton::clicked, this, [this]() { emit nlD1180BRequested(); });
  addTableMenuBtn(d1180BBtn);
  auto* d1181BBtn = new QPushButton(QStringLiteral("删除全部非指针Ⅹ"), this);
  d1181BBtn->setToolTip(QStringLiteral("D1181 ★B"));
  connect(d1181BBtn, &QPushButton::clicked, this, [this]() { emit nlD1181BRequested(); });
  addTableMenuBtn(d1181BBtn);
  auto* d1182BBtn = new QPushButton(QStringLiteral("全表备注 note10"), this);
  d1182BBtn->setToolTip(QStringLiteral("D1182 ★B"));
  connect(d1182BBtn, &QPushButton::clicked, this, [this]() { emit nlD1182BRequested(); });
  addTableMenuBtn(d1182BBtn);
  auto* d1183BBtn = new QPushButton(QStringLiteral("全表分组 grp10"), this);
  d1183BBtn->setToolTip(QStringLiteral("D1183 ★B"));
  connect(d1183BBtn, &QPushButton::clicked, this, [this]() { emit nlD1183BRequested(); });
  addTableMenuBtn(d1183BBtn);
  auto* d1184BBtn = new QPushButton(QStringLiteral("清空指针基Ⅹ"), this);
  d1184BBtn->setToolTip(QStringLiteral("D1184 ★B"));
  connect(d1184BBtn, &QPushButton::clicked, this, [this]() { emit nlD1184BRequested(); });
  addTableMenuBtn(d1184BBtn);
  auto* d1185BBtn = new QPushButton(QStringLiteral("全部标指针基Ⅹ"), this);
  d1185BBtn->setToolTip(QStringLiteral("D1185 ★B"));
  connect(d1185BBtn, &QPushButton::clicked, this, [this]() { emit nlD1185BRequested(); });
  addTableMenuBtn(d1185BBtn);
  auto* d1186BBtn = new QPushButton(QStringLiteral("全部清指针基Ⅹ"), this);
  d1186BBtn->setToolTip(QStringLiteral("D1186 ★B"));
  connect(d1186BBtn, &QPushButton::clicked, this, [this]() { emit nlD1186BRequested(); });
  addTableMenuBtn(d1186BBtn);
  auto* d1187BBtn = new QPushButton(QStringLiteral("冻有组无备注Ⅹ"), this);
  d1187BBtn->setToolTip(QStringLiteral("D1187 ★B"));
  connect(d1187BBtn, &QPushButton::clicked, this, [this]() { emit nlD1187BRequested(); });
  addTableMenuBtn(d1187BBtn);
  auto* d1188BBtn = new QPushButton(QStringLiteral("解冻有组无备注Ⅹ"), this);
  d1188BBtn->setToolTip(QStringLiteral("D1188 ★B"));
  connect(d1188BBtn, &QPushButton::clicked, this, [this]() { emit nlD1188BRequested(); });
  addTableMenuBtn(d1188BBtn);
  auto* d1189BBtn = new QPushButton(QStringLiteral("冻无组有备注Ⅹ"), this);
  d1189BBtn->setToolTip(QStringLiteral("D1189 ★B"));
  connect(d1189BBtn, &QPushButton::clicked, this, [this]() { emit nlD1189BRequested(); });
  addTableMenuBtn(d1189BBtn);
  auto* d1190BBtn = new QPushButton(QStringLiteral("解冻无组有备注Ⅹ"), this);
  d1190BBtn->setToolTip(QStringLiteral("D1190 ★B"));
  connect(d1190BBtn, &QPushButton::clicked, this, [this]() { emit nlD1190BRequested(); });
  addTableMenuBtn(d1190BBtn);
  auto* d1191BBtn = new QPushButton(QStringLiteral("冻有指针无组Ⅹ"), this);
  d1191BBtn->setToolTip(QStringLiteral("D1191 ★B"));
  connect(d1191BBtn, &QPushButton::clicked, this, [this]() { emit nlD1191BRequested(); });
  addTableMenuBtn(d1191BBtn);
  auto* d1192BBtn = new QPushButton(QStringLiteral("解冻有指针无组Ⅹ"), this);
  d1192BBtn->setToolTip(QStringLiteral("D1192 ★B"));
  connect(d1192BBtn, &QPushButton::clicked, this, [this]() { emit nlD1192BRequested(); });
  addTableMenuBtn(d1192BBtn);
  auto* d1193BBtn = new QPushButton(QStringLiteral("冻无指针有组Ⅹ"), this);
  d1193BBtn->setToolTip(QStringLiteral("D1193 ★B"));
  connect(d1193BBtn, &QPushButton::clicked, this, [this]() { emit nlD1193BRequested(); });
  addTableMenuBtn(d1193BBtn);
  auto* d1194BBtn = new QPushButton(QStringLiteral("解冻无指针有组Ⅹ"), this);
  d1194BBtn->setToolTip(QStringLiteral("D1194 ★B"));
  connect(d1194BBtn, &QPushButton::clicked, this, [this]() { emit nlD1194BRequested(); });
  addTableMenuBtn(d1194BBtn);
  auto* d1195BBtn = new QPushButton(QStringLiteral("冻有指针无备注Ⅹ"), this);
  d1195BBtn->setToolTip(QStringLiteral("D1195 ★B"));
  connect(d1195BBtn, &QPushButton::clicked, this, [this]() { emit nlD1195BRequested(); });
  addTableMenuBtn(d1195BBtn);
  auto* d1196BBtn = new QPushButton(QStringLiteral("解冻有指针无备注Ⅹ"), this);
  d1196BBtn->setToolTip(QStringLiteral("D1196 ★B"));
  connect(d1196BBtn, &QPushButton::clicked, this, [this]() { emit nlD1196BRequested(); });
  addTableMenuBtn(d1196BBtn);
  auto* d1197BBtn = new QPushButton(QStringLiteral("冻无指针有备注Ⅹ"), this);
  d1197BBtn->setToolTip(QStringLiteral("D1197 ★B"));
  connect(d1197BBtn, &QPushButton::clicked, this, [this]() { emit nlD1197BRequested(); });
  addTableMenuBtn(d1197BBtn);
  auto* d1198BBtn = new QPushButton(QStringLiteral("解冻无指针有备注Ⅹ"), this);
  d1198BBtn->setToolTip(QStringLiteral("D1198 ★B"));
  connect(d1198BBtn, &QPushButton::clicked, this, [this]() { emit nlD1198BRequested(); });
  addTableMenuBtn(d1198BBtn);
  auto* d1199BBtn = new QPushButton(QStringLiteral("冻行备注 f10"), this);
  d1199BBtn->setToolTip(QStringLiteral("D1199 ★B"));
  connect(d1199BBtn, &QPushButton::clicked, this, [this]() { emit nlD1199BRequested(); });
  addTableMenuBtn(d1199BBtn);
  auto* d1200BBtn = new QPushButton(QStringLiteral("未冻备注 uf10"), this);
  d1200BBtn->setToolTip(QStringLiteral("D1200 ★B"));
  connect(d1200BBtn, &QPushButton::clicked, this, [this]() { emit nlD1200BRequested(); });
  addTableMenuBtn(d1200BBtn);
  auto* d1201BBtn = new QPushButton(QStringLiteral("冻行分组 fg10"), this);
  d1201BBtn->setToolTip(QStringLiteral("D1201 ★B"));
  connect(d1201BBtn, &QPushButton::clicked, this, [this]() { emit nlD1201BRequested(); });
  addTableMenuBtn(d1201BBtn);
  auto* d1202BBtn = new QPushButton(QStringLiteral("未冻分组 ufg10"), this);
  d1202BBtn->setToolTip(QStringLiteral("D1202 ★B"));
  connect(d1202BBtn, &QPushButton::clicked, this, [this]() { emit nlD1202BRequested(); });
  addTableMenuBtn(d1202BBtn);
  auto* d1203BBtn = new QPushButton(QStringLiteral("有组备注 g10"), this);
  d1203BBtn->setToolTip(QStringLiteral("D1203 ★B"));
  connect(d1203BBtn, &QPushButton::clicked, this, [this]() { emit nlD1203BRequested(); });
  addTableMenuBtn(d1203BBtn);
  auto* d1204BBtn = new QPushButton(QStringLiteral("无组备注 ug10"), this);
  d1204BBtn->setToolTip(QStringLiteral("D1204 ★B"));
  connect(d1204BBtn, &QPushButton::clicked, this, [this]() { emit nlD1204BRequested(); });
  addTableMenuBtn(d1204BBtn);
  auto* d1205BBtn = new QPushButton(QStringLiteral("有备注分组 d10"), this);
  d1205BBtn->setToolTip(QStringLiteral("D1205 ★B"));
  connect(d1205BBtn, &QPushButton::clicked, this, [this]() { emit nlD1205BRequested(); });
  addTableMenuBtn(d1205BBtn);
  auto* d1206BBtn = new QPushButton(QStringLiteral("无备注分组 nd10"), this);
  d1206BBtn->setToolTip(QStringLiteral("D1206 ★B"));
  connect(d1206BBtn, &QPushButton::clicked, this, [this]() { emit nlD1206BRequested(); });
  addTableMenuBtn(d1206BBtn);
  auto* d1207BBtn = new QPushButton(QStringLiteral("删冻有备注Ⅹ"), this);
  d1207BBtn->setToolTip(QStringLiteral("D1207 ★B"));
  connect(d1207BBtn, &QPushButton::clicked, this, [this]() { emit nlD1207BRequested(); });
  addTableMenuBtn(d1207BBtn);
  auto* d1208BBtn = new QPushButton(QStringLiteral("删未冻无备注Ⅹ"), this);
  d1208BBtn->setToolTip(QStringLiteral("D1208 ★B"));
  connect(d1208BBtn, &QPushButton::clicked, this, [this]() { emit nlD1208BRequested(); });
  addTableMenuBtn(d1208BBtn);
  auto* d1209BBtn = new QPushButton(QStringLiteral("删冻有组Ⅹ"), this);
  d1209BBtn->setToolTip(QStringLiteral("D1209 ★B"));
  connect(d1209BBtn, &QPushButton::clicked, this, [this]() { emit nlD1209BRequested(); });
  addTableMenuBtn(d1209BBtn);
  auto* d1210BBtn = new QPushButton(QStringLiteral("删未冻无组Ⅹ"), this);
  d1210BBtn->setToolTip(QStringLiteral("D1210 ★B"));
  connect(d1210BBtn, &QPushButton::clicked, this, [this]() { emit nlD1210BRequested(); });
  addTableMenuBtn(d1210BBtn);
  auto* d1211BBtn = new QPushButton(QStringLiteral("导出冻行Ⅹ"), this);
  d1211BBtn->setToolTip(QStringLiteral("D1211 ★B"));
  connect(d1211BBtn, &QPushButton::clicked, this, [this]() { emit nlD1211BRequested(); });
  addTableMenuBtn(d1211BBtn);
  auto* d1212BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅹ"), this);
  d1212BBtn->setToolTip(QStringLiteral("D1212 ★B"));
  connect(d1212BBtn, &QPushButton::clicked, this, [this]() { emit nlD1212BRequested(); });
  addTableMenuBtn(d1212BBtn);
  auto* d1213BBtn = new QPushButton(QStringLiteral("导出有组行Ⅹ"), this);
  d1213BBtn->setToolTip(QStringLiteral("D1213 ★B"));
  connect(d1213BBtn, &QPushButton::clicked, this, [this]() { emit nlD1213BRequested(); });
  addTableMenuBtn(d1213BBtn);
  auto* d1214BBtn = new QPushButton(QStringLiteral("复制无组行Ⅹ"), this);
  d1214BBtn->setToolTip(QStringLiteral("D1214 ★B"));
  connect(d1214BBtn, &QPushButton::clicked, this, [this]() { emit nlD1214BRequested(); });
  addTableMenuBtn(d1214BBtn);
  auto* d1215BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅹ"), this);
  d1215BBtn->setToolTip(QStringLiteral("D1215 ★B"));
  connect(d1215BBtn, &QPushButton::clicked, this, [this]() { emit nlD1215BRequested(); });
  addTableMenuBtn(d1215BBtn);
  auto* d1216BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅹ"), this);
  d1216BBtn->setToolTip(QStringLiteral("D1216 ★B"));
  connect(d1216BBtn, &QPushButton::clicked, this, [this]() { emit nlD1216BRequested(); });
  addTableMenuBtn(d1216BBtn);
  auto* d1217BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅹ"), this);
  d1217BBtn->setToolTip(QStringLiteral("D1217 ★B"));
  connect(d1217BBtn, &QPushButton::clicked, this, [this]() { emit nlD1217BRequested(); });
  addTableMenuBtn(d1217BBtn);
  auto* d1218BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅹ"), this);
  d1218BBtn->setToolTip(QStringLiteral("D1218 ★B"));
  connect(d1218BBtn, &QPushButton::clicked, this, [this]() { emit nlD1218BRequested(); });
  addTableMenuBtn(d1218BBtn);
  auto* d1219BBtn = new QPushButton(QStringLiteral("导出冻有组行Ⅹ"), this);
  d1219BBtn->setToolTip(QStringLiteral("D1219 ★B"));
  connect(d1219BBtn, &QPushButton::clicked, this, [this]() { emit nlD1219BRequested(); });
  addTableMenuBtn(d1219BBtn);
  auto* d1220BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅹ"), this);
  d1220BBtn->setToolTip(QStringLiteral("D1220 ★B"));
  connect(d1220BBtn, &QPushButton::clicked, this, [this]() { emit nlD1220BRequested(); });
  addTableMenuBtn(d1220BBtn);
  auto* d1221BBtn = new QPushButton(QStringLiteral("导出冻有备注址Ⅹ"), this);
  d1221BBtn->setToolTip(QStringLiteral("D1221 ★B"));
  connect(d1221BBtn, &QPushButton::clicked, this, [this]() { emit nlD1221BRequested(); });
  addTableMenuBtn(d1221BBtn);
  auto* d1222BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅹ"), this);
  d1222BBtn->setToolTip(QStringLiteral("D1222 ★B"));
  connect(d1222BBtn, &QPushButton::clicked, this, [this]() { emit nlD1222BRequested(); });
  addTableMenuBtn(d1222BBtn);
  auto* d1223BBtn = new QPushButton(QStringLiteral("导出指针有组址Ⅹ"), this);
  d1223BBtn->setToolTip(QStringLiteral("D1223 ★B"));
  connect(d1223BBtn, &QPushButton::clicked, this, [this]() { emit nlD1223BRequested(); });
  addTableMenuBtn(d1223BBtn);
  auto* d1224BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅹ"), this);
  d1224BBtn->setToolTip(QStringLiteral("D1224 ★B"));
  connect(d1224BBtn, &QPushButton::clicked, this, [this]() { emit nlD1224BRequested(); });
  addTableMenuBtn(d1224BBtn);
  auto* d1225BBtn = new QPushButton(QStringLiteral("导出冻有指针行Ⅹ"), this);
  d1225BBtn->setToolTip(QStringLiteral("D1225 ★B"));
  connect(d1225BBtn, &QPushButton::clicked, this, [this]() { emit nlD1225BRequested(); });
  addTableMenuBtn(d1225BBtn);
  auto* d1226BBtn = new QPushButton(QStringLiteral("复制未冻无指针行Ⅹ"), this);
  d1226BBtn->setToolTip(QStringLiteral("D1226 ★B"));
  connect(d1226BBtn, &QPushButton::clicked, this, [this]() { emit nlD1226BRequested(); });
  addTableMenuBtn(d1226BBtn);
  auto* d1227BBtn = new QPushButton(QStringLiteral("仅冻Ⅹ"), this);
  d1227BBtn->setToolTip(QStringLiteral("D1227 ★B"));
  connect(d1227BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1227BBtn);
  auto* d1228BBtn = new QPushButton(QStringLiteral("仅未冻Ⅹ"), this);
  d1228BBtn->setToolTip(QStringLiteral("D1228 ★B"));
  connect(d1228BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1228BBtn);
  auto* d1229BBtn = new QPushButton(QStringLiteral("仅有组Ⅹ"), this);
  d1229BBtn->setToolTip(QStringLiteral("D1229 ★B"));
  connect(d1229BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1229BBtn);
  auto* d1230BBtn = new QPushButton(QStringLiteral("仅无组Ⅹ"), this);
  d1230BBtn->setToolTip(QStringLiteral("D1230 ★B"));
  connect(d1230BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1230BBtn);
  auto* d1231BBtn = new QPushButton(QStringLiteral("仅有备注Ⅹ"), this);
  d1231BBtn->setToolTip(QStringLiteral("D1231 ★B"));
  connect(d1231BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1231BBtn);
  auto* d1232BBtn = new QPushButton(QStringLiteral("仅无备注Ⅹ"), this);
  d1232BBtn->setToolTip(QStringLiteral("D1232 ★B"));
  connect(d1232BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1232BBtn);
  auto* d1233BBtn = new QPushButton(QStringLiteral("仅有指针Ⅹ"), this);
  d1233BBtn->setToolTip(QStringLiteral("D1233 ★B"));
  connect(d1233BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1233BBtn);
  auto* d1234BBtn = new QPushButton(QStringLiteral("仅无指针Ⅹ"), this);
  d1234BBtn->setToolTip(QStringLiteral("D1234 ★B"));
  connect(d1234BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1234BBtn);
  auto* d1235BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅹ"), this);
  d1235BBtn->setToolTip(QStringLiteral("D1235 ★B"));
  connect(d1235BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1235BBtn);
  auto* d1236BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅹ"), this);
  d1236BBtn->setToolTip(QStringLiteral("D1236 ★B"));
  connect(d1236BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1236BBtn);
  auto* d1237BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅹ"), this);
  d1237BBtn->setToolTip(QStringLiteral("D1237 ★B"));
  connect(d1237BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1237BBtn);
  auto* d1238BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅹ"), this);
  d1238BBtn->setToolTip(QStringLiteral("D1238 ★B"));
  connect(d1238BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1238BBtn);
  auto* d1239BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅹ"), this);
  d1239BBtn->setToolTip(QStringLiteral("D1239 ★B"));
  connect(d1239BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1239BBtn);
  auto* d1240BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅹ"), this);
  d1240BBtn->setToolTip(QStringLiteral("D1240 ★B"));
  connect(d1240BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1240BBtn);
  auto* d1241BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅹ"), this);
  d1241BBtn->setToolTip(QStringLiteral("D1241 ★B"));
  connect(d1241BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1241BBtn);
  auto* d1242BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅹ"), this);
  d1242BBtn->setToolTip(QStringLiteral("D1242 ★B"));
  connect(d1242BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1242BBtn);
  auto* d1243BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅹ"), this);
  d1243BBtn->setToolTip(QStringLiteral("D1243 ★B"));
  connect(d1243BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1243BBtn);
  auto* d1244BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅹ"), this);
  d1244BBtn->setToolTip(QStringLiteral("D1244 ★B"));
  connect(d1244BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1244BBtn);
  auto* d1245BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅹ"), this);
  d1245BBtn->setToolTip(QStringLiteral("D1245 ★B"));
  connect(d1245BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1245BBtn);
  auto* d1246BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅹ"), this);
  d1246BBtn->setToolTip(QStringLiteral("D1246 ★B"));
  connect(d1246BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1246BBtn);
  auto* d1247BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅹ"), this);
  d1247BBtn->setToolTip(QStringLiteral("D1247 ★B"));
  connect(d1247BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1247BBtn);
  auto* d1248BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅹ"), this);
  d1248BBtn->setToolTip(QStringLiteral("D1248 ★B"));
  connect(d1248BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1248BBtn);
  auto* d1249BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅹ"), this);
  d1249BBtn->setToolTip(QStringLiteral("D1249 ★B"));
  connect(d1249BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1249BBtn);
  auto* d1250BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅹ"), this);
  d1250BBtn->setToolTip(QStringLiteral("D1250 ★B"));
  connect(d1250BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1250BBtn);
  auto* d1251BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅹ"), this);
  d1251BBtn->setToolTip(QStringLiteral("D1251 ★B"));
  connect(d1251BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1251BBtn);
  auto* d1252BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅹ"), this);
  d1252BBtn->setToolTip(QStringLiteral("D1252 ★B"));
  connect(d1252BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1252BBtn);
  auto* d1253BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅹ"), this);
  d1253BBtn->setToolTip(QStringLiteral("D1253 ★B"));
  connect(d1253BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1253BBtn);
  auto* d1254BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅹ"), this);
  d1254BBtn->setToolTip(QStringLiteral("D1254 ★B"));
  connect(d1254BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1254BBtn);
  auto* d1255BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅹ"), this);
  d1255BBtn->setToolTip(QStringLiteral("D1255 ★B"));
  connect(d1255BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1255BBtn);
  auto* d1256BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅹ"), this);
  d1256BBtn->setToolTip(QStringLiteral("D1256 ★B"));
  connect(d1256BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1256BBtn);
  auto* d1257BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅹ"), this);
  d1257BBtn->setToolTip(QStringLiteral("D1257 ★B"));
  connect(d1257BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1257BBtn);
  auto* d1258BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅹ"), this);
  d1258BBtn->setToolTip(QStringLiteral("D1258 ★B"));
  connect(d1258BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1258BBtn);
  auto* d1259BBtn = new QPushButton(QStringLiteral("仅冻Ⅹ"), this);
  d1259BBtn->setToolTip(QStringLiteral("D1259 ★B"));
  connect(d1259BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1259BBtn);
  auto* d1260BBtn = new QPushButton(QStringLiteral("仅未冻Ⅹ"), this);
  d1260BBtn->setToolTip(QStringLiteral("D1260 ★B"));
  connect(d1260BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1260BBtn);
  auto* d1261BBtn = new QPushButton(QStringLiteral("仅有组Ⅹ"), this);
  d1261BBtn->setToolTip(QStringLiteral("D1261 ★B"));
  connect(d1261BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1261BBtn);
  auto* d1262BBtn = new QPushButton(QStringLiteral("仅无组Ⅹ"), this);
  d1262BBtn->setToolTip(QStringLiteral("D1262 ★B"));
  connect(d1262BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1262BBtn);
  auto* d1263BBtn = new QPushButton(QStringLiteral("仅有备注Ⅹ"), this);
  d1263BBtn->setToolTip(QStringLiteral("D1263 ★B"));
  connect(d1263BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1263BBtn);
  auto* d1264BBtn = new QPushButton(QStringLiteral("仅无备注Ⅹ"), this);
  d1264BBtn->setToolTip(QStringLiteral("D1264 ★B"));
  connect(d1264BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1264BBtn);
  auto* d1265BBtn = new QPushButton(QStringLiteral("仅有指针Ⅹ"), this);
  d1265BBtn->setToolTip(QStringLiteral("D1265 ★B"));
  connect(d1265BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1265BBtn);
  auto* d1266BBtn = new QPushButton(QStringLiteral("仅无指针Ⅹ"), this);
  d1266BBtn->setToolTip(QStringLiteral("D1266 ★B"));
  connect(d1266BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1266BBtn);
  auto* d1267BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅹ"), this);
  d1267BBtn->setToolTip(QStringLiteral("D1267 ★B"));
  connect(d1267BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1267BBtn);
  auto* d1268BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅹ"), this);
  d1268BBtn->setToolTip(QStringLiteral("D1268 ★B"));
  connect(d1268BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1268BBtn);
  auto* d1269BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅹ"), this);
  d1269BBtn->setToolTip(QStringLiteral("D1269 ★B"));
  connect(d1269BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1269BBtn);
  auto* d1270BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅹ"), this);
  d1270BBtn->setToolTip(QStringLiteral("D1270 ★B"));
  connect(d1270BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1270BBtn);
  auto* d1271BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅹ"), this);
  d1271BBtn->setToolTip(QStringLiteral("D1271 ★B"));
  connect(d1271BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1271BBtn);
  auto* d1272BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅹ"), this);
  d1272BBtn->setToolTip(QStringLiteral("D1272 ★B"));
  connect(d1272BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1272BBtn);
  auto* d1273BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅹ"), this);
  d1273BBtn->setToolTip(QStringLiteral("D1273 ★B"));
  connect(d1273BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1273BBtn);
  auto* d1274BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅹ"), this);
  d1274BBtn->setToolTip(QStringLiteral("D1274 ★B"));
  connect(d1274BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1274BBtn);
  auto* d1275BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅹ"), this);
  d1275BBtn->setToolTip(QStringLiteral("D1275 ★B"));
  connect(d1275BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1275BBtn);
  auto* d1276BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅹ"), this);
  d1276BBtn->setToolTip(QStringLiteral("D1276 ★B"));
  connect(d1276BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1276BBtn);
  auto* d1277BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅹ"), this);
  d1277BBtn->setToolTip(QStringLiteral("D1277 ★B"));
  connect(d1277BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1277BBtn);
  auto* d1278BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅹ"), this);
  d1278BBtn->setToolTip(QStringLiteral("D1278 ★B"));
  connect(d1278BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1278BBtn);
  auto* d1279BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅹ"), this);
  d1279BBtn->setToolTip(QStringLiteral("D1279 ★B"));
  connect(d1279BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1279BBtn);
  auto* d1280BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅹ"), this);
  d1280BBtn->setToolTip(QStringLiteral("D1280 ★B"));
  connect(d1280BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1280BBtn);
  auto* d1281BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅹ"), this);
  d1281BBtn->setToolTip(QStringLiteral("D1281 ★B"));
  connect(d1281BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1281BBtn);
  auto* d1282BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅹ"), this);
  d1282BBtn->setToolTip(QStringLiteral("D1282 ★B"));
  connect(d1282BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1282BBtn);
  auto* d1283BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅹ"), this);
  d1283BBtn->setToolTip(QStringLiteral("D1283 ★B"));
  connect(d1283BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1283BBtn);
  auto* d1284BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅹ"), this);
  d1284BBtn->setToolTip(QStringLiteral("D1284 ★B"));
  connect(d1284BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1284BBtn);
  auto* d1285BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅹ"), this);
  d1285BBtn->setToolTip(QStringLiteral("D1285 ★B"));
  connect(d1285BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1285BBtn);
  auto* d1286BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅹ"), this);
  d1286BBtn->setToolTip(QStringLiteral("D1286 ★B"));
  connect(d1286BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1286BBtn);
  auto* d1287BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅹ"), this);
  d1287BBtn->setToolTip(QStringLiteral("D1287 ★B"));
  connect(d1287BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1287BBtn);
  auto* d1288BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅹ"), this);
  d1288BBtn->setToolTip(QStringLiteral("D1288 ★B"));
  connect(d1288BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1288BBtn);
  auto* d1289BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅹ"), this);
  d1289BBtn->setToolTip(QStringLiteral("D1289 ★B"));
  connect(d1289BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1289BBtn);
  auto* d1290BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅹ"), this);
  d1290BBtn->setToolTip(QStringLiteral("D1290 ★B"));
  connect(d1290BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1290BBtn);
  auto* d1291BBtn = new QPushButton(QStringLiteral("仅冻Ⅹ"), this);
  d1291BBtn->setToolTip(QStringLiteral("D1291 ★B"));
  connect(d1291BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1291BBtn);
  auto* d1292BBtn = new QPushButton(QStringLiteral("仅未冻Ⅹ"), this);
  d1292BBtn->setToolTip(QStringLiteral("D1292 ★B"));
  connect(d1292BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1292BBtn);
  auto* d1293BBtn = new QPushButton(QStringLiteral("仅有组Ⅹ"), this);
  d1293BBtn->setToolTip(QStringLiteral("D1293 ★B"));
  connect(d1293BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1293BBtn);
  auto* d1294BBtn = new QPushButton(QStringLiteral("仅无组Ⅹ"), this);
  d1294BBtn->setToolTip(QStringLiteral("D1294 ★B"));
  connect(d1294BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1294BBtn);
  auto* d1295BBtn = new QPushButton(QStringLiteral("仅有备注Ⅹ"), this);
  d1295BBtn->setToolTip(QStringLiteral("D1295 ★B"));
  connect(d1295BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1295BBtn);
  auto* d1296BBtn = new QPushButton(QStringLiteral("仅无备注Ⅹ"), this);
  d1296BBtn->setToolTip(QStringLiteral("D1296 ★B"));
  connect(d1296BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1296BBtn);
  auto* d1297BBtn = new QPushButton(QStringLiteral("仅有指针Ⅹ"), this);
  d1297BBtn->setToolTip(QStringLiteral("D1297 ★B"));
  connect(d1297BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1297BBtn);
  auto* d1298BBtn = new QPushButton(QStringLiteral("仅无指针Ⅹ"), this);
  d1298BBtn->setToolTip(QStringLiteral("D1298 ★B"));
  connect(d1298BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1298BBtn);
  auto* d1299BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅹ"), this);
  d1299BBtn->setToolTip(QStringLiteral("D1299 ★B"));
  connect(d1299BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1299BBtn);
  auto* d1300BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅹ"), this);
  d1300BBtn->setToolTip(QStringLiteral("D1300 ★B"));
  connect(d1300BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1300BBtn);
  auto* d1301BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅹ"), this);
  d1301BBtn->setToolTip(QStringLiteral("D1301 ★B"));
  connect(d1301BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1301BBtn);
  auto* d1302BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅹ"), this);
  d1302BBtn->setToolTip(QStringLiteral("D1302 ★B"));
  connect(d1302BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1302BBtn);
  auto* d1303BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅹ"), this);
  d1303BBtn->setToolTip(QStringLiteral("D1303 ★B"));
  connect(d1303BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1303BBtn);
  auto* d1304BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅹ"), this);
  d1304BBtn->setToolTip(QStringLiteral("D1304 ★B"));
  connect(d1304BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1304BBtn);
  auto* d1305BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅹ"), this);
  d1305BBtn->setToolTip(QStringLiteral("D1305 ★B"));
  connect(d1305BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1305BBtn);
  auto* d1306BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅹ"), this);
  d1306BBtn->setToolTip(QStringLiteral("D1306 ★B"));
  connect(d1306BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1306BBtn);
  auto* d1307BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅹ"), this);
  d1307BBtn->setToolTip(QStringLiteral("D1307 ★B"));
  connect(d1307BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1307BBtn);
  auto* d1308BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅹ"), this);
  d1308BBtn->setToolTip(QStringLiteral("D1308 ★B"));
  connect(d1308BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1308BBtn);
  auto* d1309BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅹ"), this);
  d1309BBtn->setToolTip(QStringLiteral("D1309 ★B"));
  connect(d1309BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1309BBtn);
  auto* d1310BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅹ"), this);
  d1310BBtn->setToolTip(QStringLiteral("D1310 ★B"));
  connect(d1310BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1310BBtn);
  auto* d1311BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅹ"), this);
  d1311BBtn->setToolTip(QStringLiteral("D1311 ★B"));
  connect(d1311BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1311BBtn);
  auto* d1312BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅹ"), this);
  d1312BBtn->setToolTip(QStringLiteral("D1312 ★B"));
  connect(d1312BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1312BBtn);
  auto* d1313BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅹ"), this);
  d1313BBtn->setToolTip(QStringLiteral("D1313 ★B"));
  connect(d1313BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1313BBtn);
  auto* d1314BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅹ"), this);
  d1314BBtn->setToolTip(QStringLiteral("D1314 ★B"));
  connect(d1314BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1314BBtn);
  auto* d1315BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅹ"), this);
  d1315BBtn->setToolTip(QStringLiteral("D1315 ★B"));
  connect(d1315BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1315BBtn);
  auto* d1316BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅹ"), this);
  d1316BBtn->setToolTip(QStringLiteral("D1316 ★B"));
  connect(d1316BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1316BBtn);
  auto* d1317BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅹ"), this);
  d1317BBtn->setToolTip(QStringLiteral("D1317 ★B"));
  connect(d1317BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1317BBtn);
  auto* d1318BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅹ"), this);
  d1318BBtn->setToolTip(QStringLiteral("D1318 ★B"));
  connect(d1318BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1318BBtn);
  auto* d1319BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅹ"), this);
  d1319BBtn->setToolTip(QStringLiteral("D1319 ★B"));
  connect(d1319BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1319BBtn);
  auto* d1320BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅹ"), this);
  d1320BBtn->setToolTip(QStringLiteral("D1320 ★B"));
  connect(d1320BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1320BBtn);
  auto* d1321BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅹ"), this);
  d1321BBtn->setToolTip(QStringLiteral("D1321 ★B"));
  connect(d1321BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1321BBtn);
  auto* d1322BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅹ"), this);
  d1322BBtn->setToolTip(QStringLiteral("D1322 ★B"));
  connect(d1322BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1322BBtn);
  auto* d1323BBtn = new QPushButton(QStringLiteral("仅冻Ⅹ"), this);
  d1323BBtn->setToolTip(QStringLiteral("D1323 ★B"));
  connect(d1323BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1323BBtn);
  auto* d1324BBtn = new QPushButton(QStringLiteral("仅未冻Ⅹ"), this);
  d1324BBtn->setToolTip(QStringLiteral("D1324 ★B"));
  connect(d1324BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1324BBtn);
  auto* d1325BBtn = new QPushButton(QStringLiteral("仅有组Ⅹ"), this);
  d1325BBtn->setToolTip(QStringLiteral("D1325 ★B"));
  connect(d1325BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1325BBtn);
  auto* d1326BBtn = new QPushButton(QStringLiteral("仅无组Ⅹ"), this);
  d1326BBtn->setToolTip(QStringLiteral("D1326 ★B"));
  connect(d1326BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1326BBtn);
  auto* d1327BBtn = new QPushButton(QStringLiteral("仅有备注Ⅹ"), this);
  d1327BBtn->setToolTip(QStringLiteral("D1327 ★B"));
  connect(d1327BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1327BBtn);
  auto* d1328BBtn = new QPushButton(QStringLiteral("仅无备注Ⅹ"), this);
  d1328BBtn->setToolTip(QStringLiteral("D1328 ★B"));
  connect(d1328BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1328BBtn);
  auto* d1329BBtn = new QPushButton(QStringLiteral("仅有指针Ⅹ"), this);
  d1329BBtn->setToolTip(QStringLiteral("D1329 ★B"));
  connect(d1329BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1329BBtn);
  auto* d1330BBtn = new QPushButton(QStringLiteral("仅无指针Ⅹ"), this);
  d1330BBtn->setToolTip(QStringLiteral("D1330 ★B"));
  connect(d1330BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1330BBtn);
  auto* d1331BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅹ"), this);
  d1331BBtn->setToolTip(QStringLiteral("D1331 ★B"));
  connect(d1331BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1331BBtn);
  auto* d1332BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅹ"), this);
  d1332BBtn->setToolTip(QStringLiteral("D1332 ★B"));
  connect(d1332BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1332BBtn);
  auto* d1333BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅹ"), this);
  d1333BBtn->setToolTip(QStringLiteral("D1333 ★B"));
  connect(d1333BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1333BBtn);
  auto* d1334BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅹ"), this);
  d1334BBtn->setToolTip(QStringLiteral("D1334 ★B"));
  connect(d1334BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1334BBtn);
  auto* d1335BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅹ"), this);
  d1335BBtn->setToolTip(QStringLiteral("D1335 ★B"));
  connect(d1335BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1335BBtn);
  auto* d1336BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅹ"), this);
  d1336BBtn->setToolTip(QStringLiteral("D1336 ★B"));
  connect(d1336BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1336BBtn);
  auto* d1337BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅹ"), this);
  d1337BBtn->setToolTip(QStringLiteral("D1337 ★B"));
  connect(d1337BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1337BBtn);
  auto* d1338BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅹ"), this);
  d1338BBtn->setToolTip(QStringLiteral("D1338 ★B"));
  connect(d1338BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1338BBtn);
  auto* d1339BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅹ"), this);
  d1339BBtn->setToolTip(QStringLiteral("D1339 ★B"));
  connect(d1339BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1339BBtn);
  auto* d1340BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅹ"), this);
  d1340BBtn->setToolTip(QStringLiteral("D1340 ★B"));
  connect(d1340BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1340BBtn);
  auto* d1341BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅹ"), this);
  d1341BBtn->setToolTip(QStringLiteral("D1341 ★B"));
  connect(d1341BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1341BBtn);
  auto* d1342BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅹ"), this);
  d1342BBtn->setToolTip(QStringLiteral("D1342 ★B"));
  connect(d1342BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1342BBtn);
  auto* d1343BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅹ"), this);
  d1343BBtn->setToolTip(QStringLiteral("D1343 ★B"));
  connect(d1343BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1343BBtn);
  auto* d1344BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅹ"), this);
  d1344BBtn->setToolTip(QStringLiteral("D1344 ★B"));
  connect(d1344BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1344BBtn);
  auto* d1345BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅹ"), this);
  d1345BBtn->setToolTip(QStringLiteral("D1345 ★B"));
  connect(d1345BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1345BBtn);
  auto* d1346BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅹ"), this);
  d1346BBtn->setToolTip(QStringLiteral("D1346 ★B"));
  connect(d1346BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1346BBtn);
  auto* d1347BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅹ"), this);
  d1347BBtn->setToolTip(QStringLiteral("D1347 ★B"));
  connect(d1347BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1347BBtn);
  auto* d1348BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅹ"), this);
  d1348BBtn->setToolTip(QStringLiteral("D1348 ★B"));
  connect(d1348BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1348BBtn);
  auto* d1349BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅹ"), this);
  d1349BBtn->setToolTip(QStringLiteral("D1349 ★B"));
  connect(d1349BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1349BBtn);
  auto* d1350BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅹ"), this);
  d1350BBtn->setToolTip(QStringLiteral("D1350 ★B"));
  connect(d1350BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1350BBtn);
  auto* d1351BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅹ"), this);
  d1351BBtn->setToolTip(QStringLiteral("D1351 ★B"));
  connect(d1351BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1351BBtn);
  auto* d1352BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅹ"), this);
  d1352BBtn->setToolTip(QStringLiteral("D1352 ★B"));
  connect(d1352BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1352BBtn);
  auto* d1353BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅹ"), this);
  d1353BBtn->setToolTip(QStringLiteral("D1353 ★B"));
  connect(d1353BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1353BBtn);
  auto* d1354BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅹ"), this);
  d1354BBtn->setToolTip(QStringLiteral("D1354 ★B"));
  connect(d1354BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1354BBtn);
  auto* d1355BBtn = new QPushButton(QStringLiteral("仅冻Ⅹ"), this);
  d1355BBtn->setToolTip(QStringLiteral("D1355 ★B"));
  connect(d1355BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1355BBtn);
  auto* d1356BBtn = new QPushButton(QStringLiteral("仅未冻Ⅹ"), this);
  d1356BBtn->setToolTip(QStringLiteral("D1356 ★B"));
  connect(d1356BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1356BBtn);
  auto* d1357BBtn = new QPushButton(QStringLiteral("仅有组Ⅹ"), this);
  d1357BBtn->setToolTip(QStringLiteral("D1357 ★B"));
  connect(d1357BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1357BBtn);
  auto* d1358BBtn = new QPushButton(QStringLiteral("仅无组Ⅹ"), this);
  d1358BBtn->setToolTip(QStringLiteral("D1358 ★B"));
  connect(d1358BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1358BBtn);
  auto* d1359BBtn = new QPushButton(QStringLiteral("仅有备注Ⅹ"), this);
  d1359BBtn->setToolTip(QStringLiteral("D1359 ★B"));
  connect(d1359BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1359BBtn);
  auto* d1360BBtn = new QPushButton(QStringLiteral("仅无备注Ⅹ"), this);
  d1360BBtn->setToolTip(QStringLiteral("D1360 ★B"));
  connect(d1360BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1360BBtn);
  auto* d1361BBtn = new QPushButton(QStringLiteral("仅有指针Ⅹ"), this);
  d1361BBtn->setToolTip(QStringLiteral("D1361 ★B"));
  connect(d1361BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1361BBtn);

  // D1362–D1661 ★B
  auto* d1362BBtn = new QPushButton(QStringLiteral("冻全部有组Ⅺ"), this);
  d1362BBtn->setToolTip(QStringLiteral("D1362 ★B"));
  connect(d1362BBtn, &QPushButton::clicked, this, [this]() { emit nlD1362BRequested(); });
  addTableMenuBtn(d1362BBtn);
  auto* d1363BBtn = new QPushButton(QStringLiteral("解冻全部有组Ⅺ"), this);
  d1363BBtn->setToolTip(QStringLiteral("D1363 ★B"));
  connect(d1363BBtn, &QPushButton::clicked, this, [this]() { emit nlD1363BRequested(); });
  addTableMenuBtn(d1363BBtn);
  auto* d1364BBtn = new QPushButton(QStringLiteral("冻全部无组Ⅺ"), this);
  d1364BBtn->setToolTip(QStringLiteral("D1364 ★B"));
  connect(d1364BBtn, &QPushButton::clicked, this, [this]() { emit nlD1364BRequested(); });
  addTableMenuBtn(d1364BBtn);
  auto* d1365BBtn = new QPushButton(QStringLiteral("解冻全部无组Ⅺ"), this);
  d1365BBtn->setToolTip(QStringLiteral("D1365 ★B"));
  connect(d1365BBtn, &QPushButton::clicked, this, [this]() { emit nlD1365BRequested(); });
  addTableMenuBtn(d1365BBtn);
  auto* d1366BBtn = new QPushButton(QStringLiteral("冻全部有备注Ⅺ"), this);
  d1366BBtn->setToolTip(QStringLiteral("D1366 ★B"));
  connect(d1366BBtn, &QPushButton::clicked, this, [this]() { emit nlD1366BRequested(); });
  addTableMenuBtn(d1366BBtn);
  auto* d1367BBtn = new QPushButton(QStringLiteral("解冻全部有备注Ⅺ"), this);
  d1367BBtn->setToolTip(QStringLiteral("D1367 ★B"));
  connect(d1367BBtn, &QPushButton::clicked, this, [this]() { emit nlD1367BRequested(); });
  addTableMenuBtn(d1367BBtn);
  auto* d1368BBtn = new QPushButton(QStringLiteral("冻全部无备注Ⅺ"), this);
  d1368BBtn->setToolTip(QStringLiteral("D1368 ★B"));
  connect(d1368BBtn, &QPushButton::clicked, this, [this]() { emit nlD1368BRequested(); });
  addTableMenuBtn(d1368BBtn);
  auto* d1369BBtn = new QPushButton(QStringLiteral("解冻全部无备注Ⅺ"), this);
  d1369BBtn->setToolTip(QStringLiteral("D1369 ★B"));
  connect(d1369BBtn, &QPushButton::clicked, this, [this]() { emit nlD1369BRequested(); });
  addTableMenuBtn(d1369BBtn);
  auto* d1370BBtn = new QPushButton(QStringLiteral("冻全部有指针Ⅺ"), this);
  d1370BBtn->setToolTip(QStringLiteral("D1370 ★B"));
  connect(d1370BBtn, &QPushButton::clicked, this, [this]() { emit nlD1370BRequested(); });
  addTableMenuBtn(d1370BBtn);
  auto* d1371BBtn = new QPushButton(QStringLiteral("解冻全部有指针Ⅺ"), this);
  d1371BBtn->setToolTip(QStringLiteral("D1371 ★B"));
  connect(d1371BBtn, &QPushButton::clicked, this, [this]() { emit nlD1371BRequested(); });
  addTableMenuBtn(d1371BBtn);
  auto* d1372BBtn = new QPushButton(QStringLiteral("冻全部无指针Ⅺ"), this);
  d1372BBtn->setToolTip(QStringLiteral("D1372 ★B"));
  connect(d1372BBtn, &QPushButton::clicked, this, [this]() { emit nlD1372BRequested(); });
  addTableMenuBtn(d1372BBtn);
  auto* d1373BBtn = new QPushButton(QStringLiteral("解冻全部无指针Ⅺ"), this);
  d1373BBtn->setToolTip(QStringLiteral("D1373 ★B"));
  connect(d1373BBtn, &QPushButton::clicked, this, [this]() { emit nlD1373BRequested(); });
  addTableMenuBtn(d1373BBtn);
  auto* d1374BBtn = new QPushButton(QStringLiteral("清空全部备注Ⅺ"), this);
  d1374BBtn->setToolTip(QStringLiteral("D1374 ★B"));
  connect(d1374BBtn, &QPushButton::clicked, this, [this]() { emit nlD1374BRequested(); });
  addTableMenuBtn(d1374BBtn);
  auto* d1375BBtn = new QPushButton(QStringLiteral("清空全部分组Ⅺ"), this);
  d1375BBtn->setToolTip(QStringLiteral("D1375 ★B"));
  connect(d1375BBtn, &QPushButton::clicked, this, [this]() { emit nlD1375BRequested(); });
  addTableMenuBtn(d1375BBtn);
  auto* d1376BBtn = new QPushButton(QStringLiteral("删除全部冻结Ⅺ"), this);
  d1376BBtn->setToolTip(QStringLiteral("D1376 ★B"));
  connect(d1376BBtn, &QPushButton::clicked, this, [this]() { emit nlD1376BRequested(); });
  addTableMenuBtn(d1376BBtn);
  auto* d1377BBtn = new QPushButton(QStringLiteral("删除全部未冻Ⅺ"), this);
  d1377BBtn->setToolTip(QStringLiteral("D1377 ★B"));
  connect(d1377BBtn, &QPushButton::clicked, this, [this]() { emit nlD1377BRequested(); });
  addTableMenuBtn(d1377BBtn);
  auto* d1378BBtn = new QPushButton(QStringLiteral("删除全部无备注Ⅺ"), this);
  d1378BBtn->setToolTip(QStringLiteral("D1378 ★B"));
  connect(d1378BBtn, &QPushButton::clicked, this, [this]() { emit nlD1378BRequested(); });
  addTableMenuBtn(d1378BBtn);
  auto* d1379BBtn = new QPushButton(QStringLiteral("删除全部无组Ⅺ"), this);
  d1379BBtn->setToolTip(QStringLiteral("D1379 ★B"));
  connect(d1379BBtn, &QPushButton::clicked, this, [this]() { emit nlD1379BRequested(); });
  addTableMenuBtn(d1379BBtn);
  auto* d1380BBtn = new QPushButton(QStringLiteral("删除全部指针Ⅺ"), this);
  d1380BBtn->setToolTip(QStringLiteral("D1380 ★B"));
  connect(d1380BBtn, &QPushButton::clicked, this, [this]() { emit nlD1380BRequested(); });
  addTableMenuBtn(d1380BBtn);
  auto* d1381BBtn = new QPushButton(QStringLiteral("删除全部非指针Ⅺ"), this);
  d1381BBtn->setToolTip(QStringLiteral("D1381 ★B"));
  connect(d1381BBtn, &QPushButton::clicked, this, [this]() { emit nlD1381BRequested(); });
  addTableMenuBtn(d1381BBtn);
  auto* d1382BBtn = new QPushButton(QStringLiteral("全表备注 note11"), this);
  d1382BBtn->setToolTip(QStringLiteral("D1382 ★B"));
  connect(d1382BBtn, &QPushButton::clicked, this, [this]() { emit nlD1382BRequested(); });
  addTableMenuBtn(d1382BBtn);
  auto* d1383BBtn = new QPushButton(QStringLiteral("全表分组 grp11"), this);
  d1383BBtn->setToolTip(QStringLiteral("D1383 ★B"));
  connect(d1383BBtn, &QPushButton::clicked, this, [this]() { emit nlD1383BRequested(); });
  addTableMenuBtn(d1383BBtn);
  auto* d1384BBtn = new QPushButton(QStringLiteral("清空指针基Ⅺ"), this);
  d1384BBtn->setToolTip(QStringLiteral("D1384 ★B"));
  connect(d1384BBtn, &QPushButton::clicked, this, [this]() { emit nlD1384BRequested(); });
  addTableMenuBtn(d1384BBtn);
  auto* d1385BBtn = new QPushButton(QStringLiteral("全部标指针基Ⅺ"), this);
  d1385BBtn->setToolTip(QStringLiteral("D1385 ★B"));
  connect(d1385BBtn, &QPushButton::clicked, this, [this]() { emit nlD1385BRequested(); });
  addTableMenuBtn(d1385BBtn);
  auto* d1386BBtn = new QPushButton(QStringLiteral("全部清指针基Ⅺ"), this);
  d1386BBtn->setToolTip(QStringLiteral("D1386 ★B"));
  connect(d1386BBtn, &QPushButton::clicked, this, [this]() { emit nlD1386BRequested(); });
  addTableMenuBtn(d1386BBtn);
  auto* d1387BBtn = new QPushButton(QStringLiteral("冻有组无备注Ⅺ"), this);
  d1387BBtn->setToolTip(QStringLiteral("D1387 ★B"));
  connect(d1387BBtn, &QPushButton::clicked, this, [this]() { emit nlD1387BRequested(); });
  addTableMenuBtn(d1387BBtn);
  auto* d1388BBtn = new QPushButton(QStringLiteral("解冻有组无备注Ⅺ"), this);
  d1388BBtn->setToolTip(QStringLiteral("D1388 ★B"));
  connect(d1388BBtn, &QPushButton::clicked, this, [this]() { emit nlD1388BRequested(); });
  addTableMenuBtn(d1388BBtn);
  auto* d1389BBtn = new QPushButton(QStringLiteral("冻无组有备注Ⅺ"), this);
  d1389BBtn->setToolTip(QStringLiteral("D1389 ★B"));
  connect(d1389BBtn, &QPushButton::clicked, this, [this]() { emit nlD1389BRequested(); });
  addTableMenuBtn(d1389BBtn);
  auto* d1390BBtn = new QPushButton(QStringLiteral("解冻无组有备注Ⅺ"), this);
  d1390BBtn->setToolTip(QStringLiteral("D1390 ★B"));
  connect(d1390BBtn, &QPushButton::clicked, this, [this]() { emit nlD1390BRequested(); });
  addTableMenuBtn(d1390BBtn);
  auto* d1391BBtn = new QPushButton(QStringLiteral("冻有指针无组Ⅺ"), this);
  d1391BBtn->setToolTip(QStringLiteral("D1391 ★B"));
  connect(d1391BBtn, &QPushButton::clicked, this, [this]() { emit nlD1391BRequested(); });
  addTableMenuBtn(d1391BBtn);
  auto* d1392BBtn = new QPushButton(QStringLiteral("解冻有指针无组Ⅺ"), this);
  d1392BBtn->setToolTip(QStringLiteral("D1392 ★B"));
  connect(d1392BBtn, &QPushButton::clicked, this, [this]() { emit nlD1392BRequested(); });
  addTableMenuBtn(d1392BBtn);
  auto* d1393BBtn = new QPushButton(QStringLiteral("冻无指针有组Ⅺ"), this);
  d1393BBtn->setToolTip(QStringLiteral("D1393 ★B"));
  connect(d1393BBtn, &QPushButton::clicked, this, [this]() { emit nlD1393BRequested(); });
  addTableMenuBtn(d1393BBtn);
  auto* d1394BBtn = new QPushButton(QStringLiteral("解冻无指针有组Ⅺ"), this);
  d1394BBtn->setToolTip(QStringLiteral("D1394 ★B"));
  connect(d1394BBtn, &QPushButton::clicked, this, [this]() { emit nlD1394BRequested(); });
  addTableMenuBtn(d1394BBtn);
  auto* d1395BBtn = new QPushButton(QStringLiteral("冻有指针无备注Ⅺ"), this);
  d1395BBtn->setToolTip(QStringLiteral("D1395 ★B"));
  connect(d1395BBtn, &QPushButton::clicked, this, [this]() { emit nlD1395BRequested(); });
  addTableMenuBtn(d1395BBtn);
  auto* d1396BBtn = new QPushButton(QStringLiteral("解冻有指针无备注Ⅺ"), this);
  d1396BBtn->setToolTip(QStringLiteral("D1396 ★B"));
  connect(d1396BBtn, &QPushButton::clicked, this, [this]() { emit nlD1396BRequested(); });
  addTableMenuBtn(d1396BBtn);
  auto* d1397BBtn = new QPushButton(QStringLiteral("冻无指针有备注Ⅺ"), this);
  d1397BBtn->setToolTip(QStringLiteral("D1397 ★B"));
  connect(d1397BBtn, &QPushButton::clicked, this, [this]() { emit nlD1397BRequested(); });
  addTableMenuBtn(d1397BBtn);
  auto* d1398BBtn = new QPushButton(QStringLiteral("解冻无指针有备注Ⅺ"), this);
  d1398BBtn->setToolTip(QStringLiteral("D1398 ★B"));
  connect(d1398BBtn, &QPushButton::clicked, this, [this]() { emit nlD1398BRequested(); });
  addTableMenuBtn(d1398BBtn);
  auto* d1399BBtn = new QPushButton(QStringLiteral("冻行备注 f11"), this);
  d1399BBtn->setToolTip(QStringLiteral("D1399 ★B"));
  connect(d1399BBtn, &QPushButton::clicked, this, [this]() { emit nlD1399BRequested(); });
  addTableMenuBtn(d1399BBtn);
  auto* d1400BBtn = new QPushButton(QStringLiteral("未冻备注 uf11"), this);
  d1400BBtn->setToolTip(QStringLiteral("D1400 ★B"));
  connect(d1400BBtn, &QPushButton::clicked, this, [this]() { emit nlD1400BRequested(); });
  addTableMenuBtn(d1400BBtn);
  auto* d1401BBtn = new QPushButton(QStringLiteral("冻行分组 fg11"), this);
  d1401BBtn->setToolTip(QStringLiteral("D1401 ★B"));
  connect(d1401BBtn, &QPushButton::clicked, this, [this]() { emit nlD1401BRequested(); });
  addTableMenuBtn(d1401BBtn);
  auto* d1402BBtn = new QPushButton(QStringLiteral("未冻分组 ufg11"), this);
  d1402BBtn->setToolTip(QStringLiteral("D1402 ★B"));
  connect(d1402BBtn, &QPushButton::clicked, this, [this]() { emit nlD1402BRequested(); });
  addTableMenuBtn(d1402BBtn);
  auto* d1403BBtn = new QPushButton(QStringLiteral("有组备注 g11"), this);
  d1403BBtn->setToolTip(QStringLiteral("D1403 ★B"));
  connect(d1403BBtn, &QPushButton::clicked, this, [this]() { emit nlD1403BRequested(); });
  addTableMenuBtn(d1403BBtn);
  auto* d1404BBtn = new QPushButton(QStringLiteral("无组备注 ug11"), this);
  d1404BBtn->setToolTip(QStringLiteral("D1404 ★B"));
  connect(d1404BBtn, &QPushButton::clicked, this, [this]() { emit nlD1404BRequested(); });
  addTableMenuBtn(d1404BBtn);
  auto* d1405BBtn = new QPushButton(QStringLiteral("有备注分组 d11"), this);
  d1405BBtn->setToolTip(QStringLiteral("D1405 ★B"));
  connect(d1405BBtn, &QPushButton::clicked, this, [this]() { emit nlD1405BRequested(); });
  addTableMenuBtn(d1405BBtn);
  auto* d1406BBtn = new QPushButton(QStringLiteral("无备注分组 nd11"), this);
  d1406BBtn->setToolTip(QStringLiteral("D1406 ★B"));
  connect(d1406BBtn, &QPushButton::clicked, this, [this]() { emit nlD1406BRequested(); });
  addTableMenuBtn(d1406BBtn);
  auto* d1407BBtn = new QPushButton(QStringLiteral("删冻有备注Ⅺ"), this);
  d1407BBtn->setToolTip(QStringLiteral("D1407 ★B"));
  connect(d1407BBtn, &QPushButton::clicked, this, [this]() { emit nlD1407BRequested(); });
  addTableMenuBtn(d1407BBtn);
  auto* d1408BBtn = new QPushButton(QStringLiteral("删未冻无备注Ⅺ"), this);
  d1408BBtn->setToolTip(QStringLiteral("D1408 ★B"));
  connect(d1408BBtn, &QPushButton::clicked, this, [this]() { emit nlD1408BRequested(); });
  addTableMenuBtn(d1408BBtn);
  auto* d1409BBtn = new QPushButton(QStringLiteral("删冻有组Ⅺ"), this);
  d1409BBtn->setToolTip(QStringLiteral("D1409 ★B"));
  connect(d1409BBtn, &QPushButton::clicked, this, [this]() { emit nlD1409BRequested(); });
  addTableMenuBtn(d1409BBtn);
  auto* d1410BBtn = new QPushButton(QStringLiteral("删未冻无组Ⅺ"), this);
  d1410BBtn->setToolTip(QStringLiteral("D1410 ★B"));
  connect(d1410BBtn, &QPushButton::clicked, this, [this]() { emit nlD1410BRequested(); });
  addTableMenuBtn(d1410BBtn);
  auto* d1411BBtn = new QPushButton(QStringLiteral("导出冻行Ⅺ"), this);
  d1411BBtn->setToolTip(QStringLiteral("D1411 ★B"));
  connect(d1411BBtn, &QPushButton::clicked, this, [this]() { emit nlD1411BRequested(); });
  addTableMenuBtn(d1411BBtn);
  auto* d1412BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅺ"), this);
  d1412BBtn->setToolTip(QStringLiteral("D1412 ★B"));
  connect(d1412BBtn, &QPushButton::clicked, this, [this]() { emit nlD1412BRequested(); });
  addTableMenuBtn(d1412BBtn);
  auto* d1413BBtn = new QPushButton(QStringLiteral("导出有组行Ⅺ"), this);
  d1413BBtn->setToolTip(QStringLiteral("D1413 ★B"));
  connect(d1413BBtn, &QPushButton::clicked, this, [this]() { emit nlD1413BRequested(); });
  addTableMenuBtn(d1413BBtn);
  auto* d1414BBtn = new QPushButton(QStringLiteral("复制无组行Ⅺ"), this);
  d1414BBtn->setToolTip(QStringLiteral("D1414 ★B"));
  connect(d1414BBtn, &QPushButton::clicked, this, [this]() { emit nlD1414BRequested(); });
  addTableMenuBtn(d1414BBtn);
  auto* d1415BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅺ"), this);
  d1415BBtn->setToolTip(QStringLiteral("D1415 ★B"));
  connect(d1415BBtn, &QPushButton::clicked, this, [this]() { emit nlD1415BRequested(); });
  addTableMenuBtn(d1415BBtn);
  auto* d1416BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅺ"), this);
  d1416BBtn->setToolTip(QStringLiteral("D1416 ★B"));
  connect(d1416BBtn, &QPushButton::clicked, this, [this]() { emit nlD1416BRequested(); });
  addTableMenuBtn(d1416BBtn);
  auto* d1417BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅺ"), this);
  d1417BBtn->setToolTip(QStringLiteral("D1417 ★B"));
  connect(d1417BBtn, &QPushButton::clicked, this, [this]() { emit nlD1417BRequested(); });
  addTableMenuBtn(d1417BBtn);
  auto* d1418BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅺ"), this);
  d1418BBtn->setToolTip(QStringLiteral("D1418 ★B"));
  connect(d1418BBtn, &QPushButton::clicked, this, [this]() { emit nlD1418BRequested(); });
  addTableMenuBtn(d1418BBtn);
  auto* d1419BBtn = new QPushButton(QStringLiteral("导出冻有组行Ⅺ"), this);
  d1419BBtn->setToolTip(QStringLiteral("D1419 ★B"));
  connect(d1419BBtn, &QPushButton::clicked, this, [this]() { emit nlD1419BRequested(); });
  addTableMenuBtn(d1419BBtn);
  auto* d1420BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅺ"), this);
  d1420BBtn->setToolTip(QStringLiteral("D1420 ★B"));
  connect(d1420BBtn, &QPushButton::clicked, this, [this]() { emit nlD1420BRequested(); });
  addTableMenuBtn(d1420BBtn);
  auto* d1421BBtn = new QPushButton(QStringLiteral("导出冻有备注址Ⅺ"), this);
  d1421BBtn->setToolTip(QStringLiteral("D1421 ★B"));
  connect(d1421BBtn, &QPushButton::clicked, this, [this]() { emit nlD1421BRequested(); });
  addTableMenuBtn(d1421BBtn);
  auto* d1422BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅺ"), this);
  d1422BBtn->setToolTip(QStringLiteral("D1422 ★B"));
  connect(d1422BBtn, &QPushButton::clicked, this, [this]() { emit nlD1422BRequested(); });
  addTableMenuBtn(d1422BBtn);
  auto* d1423BBtn = new QPushButton(QStringLiteral("导出指针有组址Ⅺ"), this);
  d1423BBtn->setToolTip(QStringLiteral("D1423 ★B"));
  connect(d1423BBtn, &QPushButton::clicked, this, [this]() { emit nlD1423BRequested(); });
  addTableMenuBtn(d1423BBtn);
  auto* d1424BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅺ"), this);
  d1424BBtn->setToolTip(QStringLiteral("D1424 ★B"));
  connect(d1424BBtn, &QPushButton::clicked, this, [this]() { emit nlD1424BRequested(); });
  addTableMenuBtn(d1424BBtn);
  auto* d1425BBtn = new QPushButton(QStringLiteral("导出冻有指针行Ⅺ"), this);
  d1425BBtn->setToolTip(QStringLiteral("D1425 ★B"));
  connect(d1425BBtn, &QPushButton::clicked, this, [this]() { emit nlD1425BRequested(); });
  addTableMenuBtn(d1425BBtn);
  auto* d1426BBtn = new QPushButton(QStringLiteral("复制未冻无指针行Ⅺ"), this);
  d1426BBtn->setToolTip(QStringLiteral("D1426 ★B"));
  connect(d1426BBtn, &QPushButton::clicked, this, [this]() { emit nlD1426BRequested(); });
  addTableMenuBtn(d1426BBtn);
  auto* d1427BBtn = new QPushButton(QStringLiteral("仅冻Ⅺ"), this);
  d1427BBtn->setToolTip(QStringLiteral("D1427 ★B"));
  connect(d1427BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1427BBtn);
  auto* d1428BBtn = new QPushButton(QStringLiteral("仅未冻Ⅺ"), this);
  d1428BBtn->setToolTip(QStringLiteral("D1428 ★B"));
  connect(d1428BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1428BBtn);
  auto* d1429BBtn = new QPushButton(QStringLiteral("仅有组Ⅺ"), this);
  d1429BBtn->setToolTip(QStringLiteral("D1429 ★B"));
  connect(d1429BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1429BBtn);
  auto* d1430BBtn = new QPushButton(QStringLiteral("仅无组Ⅺ"), this);
  d1430BBtn->setToolTip(QStringLiteral("D1430 ★B"));
  connect(d1430BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1430BBtn);
  auto* d1431BBtn = new QPushButton(QStringLiteral("仅有备注Ⅺ"), this);
  d1431BBtn->setToolTip(QStringLiteral("D1431 ★B"));
  connect(d1431BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1431BBtn);
  auto* d1432BBtn = new QPushButton(QStringLiteral("仅无备注Ⅺ"), this);
  d1432BBtn->setToolTip(QStringLiteral("D1432 ★B"));
  connect(d1432BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1432BBtn);
  auto* d1433BBtn = new QPushButton(QStringLiteral("仅有指针Ⅺ"), this);
  d1433BBtn->setToolTip(QStringLiteral("D1433 ★B"));
  connect(d1433BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1433BBtn);
  auto* d1434BBtn = new QPushButton(QStringLiteral("仅无指针Ⅺ"), this);
  d1434BBtn->setToolTip(QStringLiteral("D1434 ★B"));
  connect(d1434BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1434BBtn);
  auto* d1435BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅺ"), this);
  d1435BBtn->setToolTip(QStringLiteral("D1435 ★B"));
  connect(d1435BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1435BBtn);
  auto* d1436BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅺ"), this);
  d1436BBtn->setToolTip(QStringLiteral("D1436 ★B"));
  connect(d1436BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1436BBtn);
  auto* d1437BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅺ"), this);
  d1437BBtn->setToolTip(QStringLiteral("D1437 ★B"));
  connect(d1437BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1437BBtn);
  auto* d1438BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅺ"), this);
  d1438BBtn->setToolTip(QStringLiteral("D1438 ★B"));
  connect(d1438BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1438BBtn);
  auto* d1439BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅺ"), this);
  d1439BBtn->setToolTip(QStringLiteral("D1439 ★B"));
  connect(d1439BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1439BBtn);
  auto* d1440BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅺ"), this);
  d1440BBtn->setToolTip(QStringLiteral("D1440 ★B"));
  connect(d1440BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1440BBtn);
  auto* d1441BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅺ"), this);
  d1441BBtn->setToolTip(QStringLiteral("D1441 ★B"));
  connect(d1441BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1441BBtn);
  auto* d1442BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅺ"), this);
  d1442BBtn->setToolTip(QStringLiteral("D1442 ★B"));
  connect(d1442BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1442BBtn);
  auto* d1443BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅺ"), this);
  d1443BBtn->setToolTip(QStringLiteral("D1443 ★B"));
  connect(d1443BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1443BBtn);
  auto* d1444BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅺ"), this);
  d1444BBtn->setToolTip(QStringLiteral("D1444 ★B"));
  connect(d1444BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1444BBtn);
  auto* d1445BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅺ"), this);
  d1445BBtn->setToolTip(QStringLiteral("D1445 ★B"));
  connect(d1445BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1445BBtn);
  auto* d1446BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅺ"), this);
  d1446BBtn->setToolTip(QStringLiteral("D1446 ★B"));
  connect(d1446BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1446BBtn);
  auto* d1447BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅺ"), this);
  d1447BBtn->setToolTip(QStringLiteral("D1447 ★B"));
  connect(d1447BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1447BBtn);
  auto* d1448BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅺ"), this);
  d1448BBtn->setToolTip(QStringLiteral("D1448 ★B"));
  connect(d1448BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1448BBtn);
  auto* d1449BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅺ"), this);
  d1449BBtn->setToolTip(QStringLiteral("D1449 ★B"));
  connect(d1449BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1449BBtn);
  auto* d1450BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅺ"), this);
  d1450BBtn->setToolTip(QStringLiteral("D1450 ★B"));
  connect(d1450BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1450BBtn);
  auto* d1451BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅺ"), this);
  d1451BBtn->setToolTip(QStringLiteral("D1451 ★B"));
  connect(d1451BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1451BBtn);
  auto* d1452BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅺ"), this);
  d1452BBtn->setToolTip(QStringLiteral("D1452 ★B"));
  connect(d1452BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1452BBtn);
  auto* d1453BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅺ"), this);
  d1453BBtn->setToolTip(QStringLiteral("D1453 ★B"));
  connect(d1453BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1453BBtn);
  auto* d1454BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅺ"), this);
  d1454BBtn->setToolTip(QStringLiteral("D1454 ★B"));
  connect(d1454BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1454BBtn);
  auto* d1455BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅺ"), this);
  d1455BBtn->setToolTip(QStringLiteral("D1455 ★B"));
  connect(d1455BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1455BBtn);
  auto* d1456BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅺ"), this);
  d1456BBtn->setToolTip(QStringLiteral("D1456 ★B"));
  connect(d1456BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1456BBtn);
  auto* d1457BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅺ"), this);
  d1457BBtn->setToolTip(QStringLiteral("D1457 ★B"));
  connect(d1457BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1457BBtn);
  auto* d1458BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅺ"), this);
  d1458BBtn->setToolTip(QStringLiteral("D1458 ★B"));
  connect(d1458BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1458BBtn);
  auto* d1459BBtn = new QPushButton(QStringLiteral("仅冻Ⅺ"), this);
  d1459BBtn->setToolTip(QStringLiteral("D1459 ★B"));
  connect(d1459BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1459BBtn);
  auto* d1460BBtn = new QPushButton(QStringLiteral("仅未冻Ⅺ"), this);
  d1460BBtn->setToolTip(QStringLiteral("D1460 ★B"));
  connect(d1460BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1460BBtn);
  auto* d1461BBtn = new QPushButton(QStringLiteral("仅有组Ⅺ"), this);
  d1461BBtn->setToolTip(QStringLiteral("D1461 ★B"));
  connect(d1461BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1461BBtn);
  auto* d1462BBtn = new QPushButton(QStringLiteral("仅无组Ⅺ"), this);
  d1462BBtn->setToolTip(QStringLiteral("D1462 ★B"));
  connect(d1462BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1462BBtn);
  auto* d1463BBtn = new QPushButton(QStringLiteral("仅有备注Ⅺ"), this);
  d1463BBtn->setToolTip(QStringLiteral("D1463 ★B"));
  connect(d1463BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1463BBtn);
  auto* d1464BBtn = new QPushButton(QStringLiteral("仅无备注Ⅺ"), this);
  d1464BBtn->setToolTip(QStringLiteral("D1464 ★B"));
  connect(d1464BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1464BBtn);
  auto* d1465BBtn = new QPushButton(QStringLiteral("仅有指针Ⅺ"), this);
  d1465BBtn->setToolTip(QStringLiteral("D1465 ★B"));
  connect(d1465BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1465BBtn);
  auto* d1466BBtn = new QPushButton(QStringLiteral("仅无指针Ⅺ"), this);
  d1466BBtn->setToolTip(QStringLiteral("D1466 ★B"));
  connect(d1466BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1466BBtn);
  auto* d1467BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅺ"), this);
  d1467BBtn->setToolTip(QStringLiteral("D1467 ★B"));
  connect(d1467BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1467BBtn);
  auto* d1468BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅺ"), this);
  d1468BBtn->setToolTip(QStringLiteral("D1468 ★B"));
  connect(d1468BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1468BBtn);
  auto* d1469BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅺ"), this);
  d1469BBtn->setToolTip(QStringLiteral("D1469 ★B"));
  connect(d1469BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1469BBtn);
  auto* d1470BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅺ"), this);
  d1470BBtn->setToolTip(QStringLiteral("D1470 ★B"));
  connect(d1470BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1470BBtn);
  auto* d1471BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅺ"), this);
  d1471BBtn->setToolTip(QStringLiteral("D1471 ★B"));
  connect(d1471BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1471BBtn);
  auto* d1472BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅺ"), this);
  d1472BBtn->setToolTip(QStringLiteral("D1472 ★B"));
  connect(d1472BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1472BBtn);
  auto* d1473BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅺ"), this);
  d1473BBtn->setToolTip(QStringLiteral("D1473 ★B"));
  connect(d1473BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1473BBtn);
  auto* d1474BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅺ"), this);
  d1474BBtn->setToolTip(QStringLiteral("D1474 ★B"));
  connect(d1474BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1474BBtn);
  auto* d1475BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅺ"), this);
  d1475BBtn->setToolTip(QStringLiteral("D1475 ★B"));
  connect(d1475BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1475BBtn);
  auto* d1476BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅺ"), this);
  d1476BBtn->setToolTip(QStringLiteral("D1476 ★B"));
  connect(d1476BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1476BBtn);
  auto* d1477BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅺ"), this);
  d1477BBtn->setToolTip(QStringLiteral("D1477 ★B"));
  connect(d1477BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1477BBtn);
  auto* d1478BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅺ"), this);
  d1478BBtn->setToolTip(QStringLiteral("D1478 ★B"));
  connect(d1478BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1478BBtn);
  auto* d1479BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅺ"), this);
  d1479BBtn->setToolTip(QStringLiteral("D1479 ★B"));
  connect(d1479BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1479BBtn);
  auto* d1480BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅺ"), this);
  d1480BBtn->setToolTip(QStringLiteral("D1480 ★B"));
  connect(d1480BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1480BBtn);
  auto* d1481BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅺ"), this);
  d1481BBtn->setToolTip(QStringLiteral("D1481 ★B"));
  connect(d1481BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1481BBtn);
  auto* d1482BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅺ"), this);
  d1482BBtn->setToolTip(QStringLiteral("D1482 ★B"));
  connect(d1482BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1482BBtn);
  auto* d1483BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅺ"), this);
  d1483BBtn->setToolTip(QStringLiteral("D1483 ★B"));
  connect(d1483BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1483BBtn);
  auto* d1484BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅺ"), this);
  d1484BBtn->setToolTip(QStringLiteral("D1484 ★B"));
  connect(d1484BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1484BBtn);
  auto* d1485BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅺ"), this);
  d1485BBtn->setToolTip(QStringLiteral("D1485 ★B"));
  connect(d1485BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1485BBtn);
  auto* d1486BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅺ"), this);
  d1486BBtn->setToolTip(QStringLiteral("D1486 ★B"));
  connect(d1486BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1486BBtn);
  auto* d1487BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅺ"), this);
  d1487BBtn->setToolTip(QStringLiteral("D1487 ★B"));
  connect(d1487BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1487BBtn);
  auto* d1488BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅺ"), this);
  d1488BBtn->setToolTip(QStringLiteral("D1488 ★B"));
  connect(d1488BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1488BBtn);
  auto* d1489BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅺ"), this);
  d1489BBtn->setToolTip(QStringLiteral("D1489 ★B"));
  connect(d1489BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1489BBtn);
  auto* d1490BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅺ"), this);
  d1490BBtn->setToolTip(QStringLiteral("D1490 ★B"));
  connect(d1490BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1490BBtn);
  auto* d1491BBtn = new QPushButton(QStringLiteral("仅冻Ⅺ"), this);
  d1491BBtn->setToolTip(QStringLiteral("D1491 ★B"));
  connect(d1491BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1491BBtn);
  auto* d1492BBtn = new QPushButton(QStringLiteral("仅未冻Ⅺ"), this);
  d1492BBtn->setToolTip(QStringLiteral("D1492 ★B"));
  connect(d1492BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1492BBtn);
  auto* d1493BBtn = new QPushButton(QStringLiteral("仅有组Ⅺ"), this);
  d1493BBtn->setToolTip(QStringLiteral("D1493 ★B"));
  connect(d1493BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1493BBtn);
  auto* d1494BBtn = new QPushButton(QStringLiteral("仅无组Ⅺ"), this);
  d1494BBtn->setToolTip(QStringLiteral("D1494 ★B"));
  connect(d1494BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1494BBtn);
  auto* d1495BBtn = new QPushButton(QStringLiteral("仅有备注Ⅺ"), this);
  d1495BBtn->setToolTip(QStringLiteral("D1495 ★B"));
  connect(d1495BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1495BBtn);
  auto* d1496BBtn = new QPushButton(QStringLiteral("仅无备注Ⅺ"), this);
  d1496BBtn->setToolTip(QStringLiteral("D1496 ★B"));
  connect(d1496BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1496BBtn);
  auto* d1497BBtn = new QPushButton(QStringLiteral("仅有指针Ⅺ"), this);
  d1497BBtn->setToolTip(QStringLiteral("D1497 ★B"));
  connect(d1497BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1497BBtn);
  auto* d1498BBtn = new QPushButton(QStringLiteral("仅无指针Ⅺ"), this);
  d1498BBtn->setToolTip(QStringLiteral("D1498 ★B"));
  connect(d1498BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1498BBtn);
  auto* d1499BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅺ"), this);
  d1499BBtn->setToolTip(QStringLiteral("D1499 ★B"));
  connect(d1499BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1499BBtn);
  auto* d1500BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅺ"), this);
  d1500BBtn->setToolTip(QStringLiteral("D1500 ★B"));
  connect(d1500BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1500BBtn);
  auto* d1501BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅺ"), this);
  d1501BBtn->setToolTip(QStringLiteral("D1501 ★B"));
  connect(d1501BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1501BBtn);
  auto* d1502BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅺ"), this);
  d1502BBtn->setToolTip(QStringLiteral("D1502 ★B"));
  connect(d1502BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1502BBtn);
  auto* d1503BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅺ"), this);
  d1503BBtn->setToolTip(QStringLiteral("D1503 ★B"));
  connect(d1503BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1503BBtn);
  auto* d1504BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅺ"), this);
  d1504BBtn->setToolTip(QStringLiteral("D1504 ★B"));
  connect(d1504BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1504BBtn);
  auto* d1505BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅺ"), this);
  d1505BBtn->setToolTip(QStringLiteral("D1505 ★B"));
  connect(d1505BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1505BBtn);
  auto* d1506BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅺ"), this);
  d1506BBtn->setToolTip(QStringLiteral("D1506 ★B"));
  connect(d1506BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1506BBtn);
  auto* d1507BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅺ"), this);
  d1507BBtn->setToolTip(QStringLiteral("D1507 ★B"));
  connect(d1507BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1507BBtn);
  auto* d1508BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅺ"), this);
  d1508BBtn->setToolTip(QStringLiteral("D1508 ★B"));
  connect(d1508BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1508BBtn);
  auto* d1509BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅺ"), this);
  d1509BBtn->setToolTip(QStringLiteral("D1509 ★B"));
  connect(d1509BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1509BBtn);
  auto* d1510BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅺ"), this);
  d1510BBtn->setToolTip(QStringLiteral("D1510 ★B"));
  connect(d1510BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1510BBtn);
  auto* d1511BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅺ"), this);
  d1511BBtn->setToolTip(QStringLiteral("D1511 ★B"));
  connect(d1511BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1511BBtn);
  auto* d1512BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅺ"), this);
  d1512BBtn->setToolTip(QStringLiteral("D1512 ★B"));
  connect(d1512BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1512BBtn);
  auto* d1513BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅺ"), this);
  d1513BBtn->setToolTip(QStringLiteral("D1513 ★B"));
  connect(d1513BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1513BBtn);
  auto* d1514BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅺ"), this);
  d1514BBtn->setToolTip(QStringLiteral("D1514 ★B"));
  connect(d1514BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1514BBtn);
  auto* d1515BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅺ"), this);
  d1515BBtn->setToolTip(QStringLiteral("D1515 ★B"));
  connect(d1515BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1515BBtn);
  auto* d1516BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅺ"), this);
  d1516BBtn->setToolTip(QStringLiteral("D1516 ★B"));
  connect(d1516BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1516BBtn);
  auto* d1517BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅺ"), this);
  d1517BBtn->setToolTip(QStringLiteral("D1517 ★B"));
  connect(d1517BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1517BBtn);
  auto* d1518BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅺ"), this);
  d1518BBtn->setToolTip(QStringLiteral("D1518 ★B"));
  connect(d1518BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1518BBtn);
  auto* d1519BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅺ"), this);
  d1519BBtn->setToolTip(QStringLiteral("D1519 ★B"));
  connect(d1519BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1519BBtn);
  auto* d1520BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅺ"), this);
  d1520BBtn->setToolTip(QStringLiteral("D1520 ★B"));
  connect(d1520BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1520BBtn);
  auto* d1521BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅺ"), this);
  d1521BBtn->setToolTip(QStringLiteral("D1521 ★B"));
  connect(d1521BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1521BBtn);
  auto* d1522BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅺ"), this);
  d1522BBtn->setToolTip(QStringLiteral("D1522 ★B"));
  connect(d1522BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1522BBtn);
  auto* d1523BBtn = new QPushButton(QStringLiteral("仅冻Ⅺ"), this);
  d1523BBtn->setToolTip(QStringLiteral("D1523 ★B"));
  connect(d1523BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1523BBtn);
  auto* d1524BBtn = new QPushButton(QStringLiteral("仅未冻Ⅺ"), this);
  d1524BBtn->setToolTip(QStringLiteral("D1524 ★B"));
  connect(d1524BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1524BBtn);
  auto* d1525BBtn = new QPushButton(QStringLiteral("仅有组Ⅺ"), this);
  d1525BBtn->setToolTip(QStringLiteral("D1525 ★B"));
  connect(d1525BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1525BBtn);
  auto* d1526BBtn = new QPushButton(QStringLiteral("仅无组Ⅺ"), this);
  d1526BBtn->setToolTip(QStringLiteral("D1526 ★B"));
  connect(d1526BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1526BBtn);
  auto* d1527BBtn = new QPushButton(QStringLiteral("仅有备注Ⅺ"), this);
  d1527BBtn->setToolTip(QStringLiteral("D1527 ★B"));
  connect(d1527BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1527BBtn);
  auto* d1528BBtn = new QPushButton(QStringLiteral("仅无备注Ⅺ"), this);
  d1528BBtn->setToolTip(QStringLiteral("D1528 ★B"));
  connect(d1528BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1528BBtn);
  auto* d1529BBtn = new QPushButton(QStringLiteral("仅有指针Ⅺ"), this);
  d1529BBtn->setToolTip(QStringLiteral("D1529 ★B"));
  connect(d1529BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1529BBtn);
  auto* d1530BBtn = new QPushButton(QStringLiteral("仅无指针Ⅺ"), this);
  d1530BBtn->setToolTip(QStringLiteral("D1530 ★B"));
  connect(d1530BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1530BBtn);
  auto* d1531BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅺ"), this);
  d1531BBtn->setToolTip(QStringLiteral("D1531 ★B"));
  connect(d1531BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1531BBtn);
  auto* d1532BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅺ"), this);
  d1532BBtn->setToolTip(QStringLiteral("D1532 ★B"));
  connect(d1532BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1532BBtn);
  auto* d1533BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅺ"), this);
  d1533BBtn->setToolTip(QStringLiteral("D1533 ★B"));
  connect(d1533BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1533BBtn);
  auto* d1534BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅺ"), this);
  d1534BBtn->setToolTip(QStringLiteral("D1534 ★B"));
  connect(d1534BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1534BBtn);
  auto* d1535BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅺ"), this);
  d1535BBtn->setToolTip(QStringLiteral("D1535 ★B"));
  connect(d1535BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1535BBtn);
  auto* d1536BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅺ"), this);
  d1536BBtn->setToolTip(QStringLiteral("D1536 ★B"));
  connect(d1536BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1536BBtn);
  auto* d1537BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅺ"), this);
  d1537BBtn->setToolTip(QStringLiteral("D1537 ★B"));
  connect(d1537BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1537BBtn);
  auto* d1538BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅺ"), this);
  d1538BBtn->setToolTip(QStringLiteral("D1538 ★B"));
  connect(d1538BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1538BBtn);
  auto* d1539BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅺ"), this);
  d1539BBtn->setToolTip(QStringLiteral("D1539 ★B"));
  connect(d1539BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1539BBtn);
  auto* d1540BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅺ"), this);
  d1540BBtn->setToolTip(QStringLiteral("D1540 ★B"));
  connect(d1540BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1540BBtn);
  auto* d1541BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅺ"), this);
  d1541BBtn->setToolTip(QStringLiteral("D1541 ★B"));
  connect(d1541BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1541BBtn);
  auto* d1542BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅺ"), this);
  d1542BBtn->setToolTip(QStringLiteral("D1542 ★B"));
  connect(d1542BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1542BBtn);
  auto* d1543BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅺ"), this);
  d1543BBtn->setToolTip(QStringLiteral("D1543 ★B"));
  connect(d1543BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1543BBtn);
  auto* d1544BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅺ"), this);
  d1544BBtn->setToolTip(QStringLiteral("D1544 ★B"));
  connect(d1544BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1544BBtn);
  auto* d1545BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅺ"), this);
  d1545BBtn->setToolTip(QStringLiteral("D1545 ★B"));
  connect(d1545BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1545BBtn);
  auto* d1546BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅺ"), this);
  d1546BBtn->setToolTip(QStringLiteral("D1546 ★B"));
  connect(d1546BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1546BBtn);
  auto* d1547BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅺ"), this);
  d1547BBtn->setToolTip(QStringLiteral("D1547 ★B"));
  connect(d1547BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1547BBtn);
  auto* d1548BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅺ"), this);
  d1548BBtn->setToolTip(QStringLiteral("D1548 ★B"));
  connect(d1548BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1548BBtn);
  auto* d1549BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅺ"), this);
  d1549BBtn->setToolTip(QStringLiteral("D1549 ★B"));
  connect(d1549BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1549BBtn);
  auto* d1550BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅺ"), this);
  d1550BBtn->setToolTip(QStringLiteral("D1550 ★B"));
  connect(d1550BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1550BBtn);
  auto* d1551BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅺ"), this);
  d1551BBtn->setToolTip(QStringLiteral("D1551 ★B"));
  connect(d1551BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1551BBtn);
  auto* d1552BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅺ"), this);
  d1552BBtn->setToolTip(QStringLiteral("D1552 ★B"));
  connect(d1552BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1552BBtn);
  auto* d1553BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅺ"), this);
  d1553BBtn->setToolTip(QStringLiteral("D1553 ★B"));
  connect(d1553BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1553BBtn);
  auto* d1554BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅺ"), this);
  d1554BBtn->setToolTip(QStringLiteral("D1554 ★B"));
  connect(d1554BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1554BBtn);
  auto* d1555BBtn = new QPushButton(QStringLiteral("仅冻Ⅺ"), this);
  d1555BBtn->setToolTip(QStringLiteral("D1555 ★B"));
  connect(d1555BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1555BBtn);
  auto* d1556BBtn = new QPushButton(QStringLiteral("仅未冻Ⅺ"), this);
  d1556BBtn->setToolTip(QStringLiteral("D1556 ★B"));
  connect(d1556BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1556BBtn);
  auto* d1557BBtn = new QPushButton(QStringLiteral("仅有组Ⅺ"), this);
  d1557BBtn->setToolTip(QStringLiteral("D1557 ★B"));
  connect(d1557BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1557BBtn);
  auto* d1558BBtn = new QPushButton(QStringLiteral("仅无组Ⅺ"), this);
  d1558BBtn->setToolTip(QStringLiteral("D1558 ★B"));
  connect(d1558BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1558BBtn);
  auto* d1559BBtn = new QPushButton(QStringLiteral("仅有备注Ⅺ"), this);
  d1559BBtn->setToolTip(QStringLiteral("D1559 ★B"));
  connect(d1559BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1559BBtn);
  auto* d1560BBtn = new QPushButton(QStringLiteral("仅无备注Ⅺ"), this);
  d1560BBtn->setToolTip(QStringLiteral("D1560 ★B"));
  connect(d1560BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1560BBtn);
  auto* d1561BBtn = new QPushButton(QStringLiteral("仅有指针Ⅺ"), this);
  d1561BBtn->setToolTip(QStringLiteral("D1561 ★B"));
  connect(d1561BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1561BBtn);
  auto* d1562BBtn = new QPushButton(QStringLiteral("仅无指针Ⅺ"), this);
  d1562BBtn->setToolTip(QStringLiteral("D1562 ★B"));
  connect(d1562BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1562BBtn);
  auto* d1563BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅺ"), this);
  d1563BBtn->setToolTip(QStringLiteral("D1563 ★B"));
  connect(d1563BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1563BBtn);
  auto* d1564BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅺ"), this);
  d1564BBtn->setToolTip(QStringLiteral("D1564 ★B"));
  connect(d1564BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1564BBtn);
  auto* d1565BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅺ"), this);
  d1565BBtn->setToolTip(QStringLiteral("D1565 ★B"));
  connect(d1565BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1565BBtn);
  auto* d1566BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅺ"), this);
  d1566BBtn->setToolTip(QStringLiteral("D1566 ★B"));
  connect(d1566BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1566BBtn);
  auto* d1567BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅺ"), this);
  d1567BBtn->setToolTip(QStringLiteral("D1567 ★B"));
  connect(d1567BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1567BBtn);
  auto* d1568BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅺ"), this);
  d1568BBtn->setToolTip(QStringLiteral("D1568 ★B"));
  connect(d1568BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1568BBtn);
  auto* d1569BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅺ"), this);
  d1569BBtn->setToolTip(QStringLiteral("D1569 ★B"));
  connect(d1569BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1569BBtn);
  auto* d1570BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅺ"), this);
  d1570BBtn->setToolTip(QStringLiteral("D1570 ★B"));
  connect(d1570BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1570BBtn);
  auto* d1571BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅺ"), this);
  d1571BBtn->setToolTip(QStringLiteral("D1571 ★B"));
  connect(d1571BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1571BBtn);
  auto* d1572BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅺ"), this);
  d1572BBtn->setToolTip(QStringLiteral("D1572 ★B"));
  connect(d1572BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1572BBtn);
  auto* d1573BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅺ"), this);
  d1573BBtn->setToolTip(QStringLiteral("D1573 ★B"));
  connect(d1573BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1573BBtn);
  auto* d1574BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅺ"), this);
  d1574BBtn->setToolTip(QStringLiteral("D1574 ★B"));
  connect(d1574BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1574BBtn);
  auto* d1575BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅺ"), this);
  d1575BBtn->setToolTip(QStringLiteral("D1575 ★B"));
  connect(d1575BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1575BBtn);
  auto* d1576BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅺ"), this);
  d1576BBtn->setToolTip(QStringLiteral("D1576 ★B"));
  connect(d1576BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1576BBtn);
  auto* d1577BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅺ"), this);
  d1577BBtn->setToolTip(QStringLiteral("D1577 ★B"));
  connect(d1577BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1577BBtn);
  auto* d1578BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅺ"), this);
  d1578BBtn->setToolTip(QStringLiteral("D1578 ★B"));
  connect(d1578BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1578BBtn);
  auto* d1579BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅺ"), this);
  d1579BBtn->setToolTip(QStringLiteral("D1579 ★B"));
  connect(d1579BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1579BBtn);
  auto* d1580BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅺ"), this);
  d1580BBtn->setToolTip(QStringLiteral("D1580 ★B"));
  connect(d1580BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1580BBtn);
  auto* d1581BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅺ"), this);
  d1581BBtn->setToolTip(QStringLiteral("D1581 ★B"));
  connect(d1581BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1581BBtn);
  auto* d1582BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅺ"), this);
  d1582BBtn->setToolTip(QStringLiteral("D1582 ★B"));
  connect(d1582BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1582BBtn);
  auto* d1583BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅺ"), this);
  d1583BBtn->setToolTip(QStringLiteral("D1583 ★B"));
  connect(d1583BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1583BBtn);
  auto* d1584BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅺ"), this);
  d1584BBtn->setToolTip(QStringLiteral("D1584 ★B"));
  connect(d1584BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1584BBtn);
  auto* d1585BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅺ"), this);
  d1585BBtn->setToolTip(QStringLiteral("D1585 ★B"));
  connect(d1585BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1585BBtn);
  auto* d1586BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅺ"), this);
  d1586BBtn->setToolTip(QStringLiteral("D1586 ★B"));
  connect(d1586BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1586BBtn);
  auto* d1587BBtn = new QPushButton(QStringLiteral("仅冻Ⅺ"), this);
  d1587BBtn->setToolTip(QStringLiteral("D1587 ★B"));
  connect(d1587BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1587BBtn);
  auto* d1588BBtn = new QPushButton(QStringLiteral("仅未冻Ⅺ"), this);
  d1588BBtn->setToolTip(QStringLiteral("D1588 ★B"));
  connect(d1588BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1588BBtn);
  auto* d1589BBtn = new QPushButton(QStringLiteral("仅有组Ⅺ"), this);
  d1589BBtn->setToolTip(QStringLiteral("D1589 ★B"));
  connect(d1589BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1589BBtn);
  auto* d1590BBtn = new QPushButton(QStringLiteral("仅无组Ⅺ"), this);
  d1590BBtn->setToolTip(QStringLiteral("D1590 ★B"));
  connect(d1590BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1590BBtn);
  auto* d1591BBtn = new QPushButton(QStringLiteral("仅有备注Ⅺ"), this);
  d1591BBtn->setToolTip(QStringLiteral("D1591 ★B"));
  connect(d1591BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1591BBtn);
  auto* d1592BBtn = new QPushButton(QStringLiteral("仅无备注Ⅺ"), this);
  d1592BBtn->setToolTip(QStringLiteral("D1592 ★B"));
  connect(d1592BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1592BBtn);
  auto* d1593BBtn = new QPushButton(QStringLiteral("仅有指针Ⅺ"), this);
  d1593BBtn->setToolTip(QStringLiteral("D1593 ★B"));
  connect(d1593BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1593BBtn);
  auto* d1594BBtn = new QPushButton(QStringLiteral("仅无指针Ⅺ"), this);
  d1594BBtn->setToolTip(QStringLiteral("D1594 ★B"));
  connect(d1594BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1594BBtn);
  auto* d1595BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅺ"), this);
  d1595BBtn->setToolTip(QStringLiteral("D1595 ★B"));
  connect(d1595BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1595BBtn);
  auto* d1596BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅺ"), this);
  d1596BBtn->setToolTip(QStringLiteral("D1596 ★B"));
  connect(d1596BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1596BBtn);
  auto* d1597BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅺ"), this);
  d1597BBtn->setToolTip(QStringLiteral("D1597 ★B"));
  connect(d1597BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1597BBtn);
  auto* d1598BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅺ"), this);
  d1598BBtn->setToolTip(QStringLiteral("D1598 ★B"));
  connect(d1598BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1598BBtn);
  auto* d1599BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅺ"), this);
  d1599BBtn->setToolTip(QStringLiteral("D1599 ★B"));
  connect(d1599BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1599BBtn);
  auto* d1600BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅺ"), this);
  d1600BBtn->setToolTip(QStringLiteral("D1600 ★B"));
  connect(d1600BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1600BBtn);
  auto* d1601BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅺ"), this);
  d1601BBtn->setToolTip(QStringLiteral("D1601 ★B"));
  connect(d1601BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1601BBtn);
  auto* d1602BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅺ"), this);
  d1602BBtn->setToolTip(QStringLiteral("D1602 ★B"));
  connect(d1602BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1602BBtn);
  auto* d1603BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅺ"), this);
  d1603BBtn->setToolTip(QStringLiteral("D1603 ★B"));
  connect(d1603BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1603BBtn);
  auto* d1604BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅺ"), this);
  d1604BBtn->setToolTip(QStringLiteral("D1604 ★B"));
  connect(d1604BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1604BBtn);
  auto* d1605BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅺ"), this);
  d1605BBtn->setToolTip(QStringLiteral("D1605 ★B"));
  connect(d1605BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1605BBtn);
  auto* d1606BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅺ"), this);
  d1606BBtn->setToolTip(QStringLiteral("D1606 ★B"));
  connect(d1606BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1606BBtn);
  auto* d1607BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅺ"), this);
  d1607BBtn->setToolTip(QStringLiteral("D1607 ★B"));
  connect(d1607BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1607BBtn);
  auto* d1608BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅺ"), this);
  d1608BBtn->setToolTip(QStringLiteral("D1608 ★B"));
  connect(d1608BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1608BBtn);
  auto* d1609BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅺ"), this);
  d1609BBtn->setToolTip(QStringLiteral("D1609 ★B"));
  connect(d1609BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1609BBtn);
  auto* d1610BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅺ"), this);
  d1610BBtn->setToolTip(QStringLiteral("D1610 ★B"));
  connect(d1610BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1610BBtn);
  auto* d1611BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅺ"), this);
  d1611BBtn->setToolTip(QStringLiteral("D1611 ★B"));
  connect(d1611BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1611BBtn);
  auto* d1612BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅺ"), this);
  d1612BBtn->setToolTip(QStringLiteral("D1612 ★B"));
  connect(d1612BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1612BBtn);
  auto* d1613BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅺ"), this);
  d1613BBtn->setToolTip(QStringLiteral("D1613 ★B"));
  connect(d1613BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1613BBtn);
  auto* d1614BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅺ"), this);
  d1614BBtn->setToolTip(QStringLiteral("D1614 ★B"));
  connect(d1614BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1614BBtn);
  auto* d1615BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅺ"), this);
  d1615BBtn->setToolTip(QStringLiteral("D1615 ★B"));
  connect(d1615BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1615BBtn);
  auto* d1616BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅺ"), this);
  d1616BBtn->setToolTip(QStringLiteral("D1616 ★B"));
  connect(d1616BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1616BBtn);
  auto* d1617BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅺ"), this);
  d1617BBtn->setToolTip(QStringLiteral("D1617 ★B"));
  connect(d1617BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1617BBtn);
  auto* d1618BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅺ"), this);
  d1618BBtn->setToolTip(QStringLiteral("D1618 ★B"));
  connect(d1618BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1618BBtn);
  auto* d1619BBtn = new QPushButton(QStringLiteral("仅冻Ⅺ"), this);
  d1619BBtn->setToolTip(QStringLiteral("D1619 ★B"));
  connect(d1619BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1619BBtn);
  auto* d1620BBtn = new QPushButton(QStringLiteral("仅未冻Ⅺ"), this);
  d1620BBtn->setToolTip(QStringLiteral("D1620 ★B"));
  connect(d1620BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1620BBtn);
  auto* d1621BBtn = new QPushButton(QStringLiteral("仅有组Ⅺ"), this);
  d1621BBtn->setToolTip(QStringLiteral("D1621 ★B"));
  connect(d1621BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1621BBtn);
  auto* d1622BBtn = new QPushButton(QStringLiteral("仅无组Ⅺ"), this);
  d1622BBtn->setToolTip(QStringLiteral("D1622 ★B"));
  connect(d1622BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1622BBtn);
  auto* d1623BBtn = new QPushButton(QStringLiteral("仅有备注Ⅺ"), this);
  d1623BBtn->setToolTip(QStringLiteral("D1623 ★B"));
  connect(d1623BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1623BBtn);
  auto* d1624BBtn = new QPushButton(QStringLiteral("仅无备注Ⅺ"), this);
  d1624BBtn->setToolTip(QStringLiteral("D1624 ★B"));
  connect(d1624BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1624BBtn);
  auto* d1625BBtn = new QPushButton(QStringLiteral("仅有指针Ⅺ"), this);
  d1625BBtn->setToolTip(QStringLiteral("D1625 ★B"));
  connect(d1625BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1625BBtn);
  auto* d1626BBtn = new QPushButton(QStringLiteral("仅无指针Ⅺ"), this);
  d1626BBtn->setToolTip(QStringLiteral("D1626 ★B"));
  connect(d1626BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1626BBtn);
  auto* d1627BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅺ"), this);
  d1627BBtn->setToolTip(QStringLiteral("D1627 ★B"));
  connect(d1627BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1627BBtn);
  auto* d1628BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅺ"), this);
  d1628BBtn->setToolTip(QStringLiteral("D1628 ★B"));
  connect(d1628BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1628BBtn);
  auto* d1629BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅺ"), this);
  d1629BBtn->setToolTip(QStringLiteral("D1629 ★B"));
  connect(d1629BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1629BBtn);
  auto* d1630BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅺ"), this);
  d1630BBtn->setToolTip(QStringLiteral("D1630 ★B"));
  connect(d1630BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1630BBtn);
  auto* d1631BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅺ"), this);
  d1631BBtn->setToolTip(QStringLiteral("D1631 ★B"));
  connect(d1631BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1631BBtn);
  auto* d1632BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅺ"), this);
  d1632BBtn->setToolTip(QStringLiteral("D1632 ★B"));
  connect(d1632BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1632BBtn);
  auto* d1633BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅺ"), this);
  d1633BBtn->setToolTip(QStringLiteral("D1633 ★B"));
  connect(d1633BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1633BBtn);
  auto* d1634BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅺ"), this);
  d1634BBtn->setToolTip(QStringLiteral("D1634 ★B"));
  connect(d1634BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1634BBtn);
  auto* d1635BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅺ"), this);
  d1635BBtn->setToolTip(QStringLiteral("D1635 ★B"));
  connect(d1635BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1635BBtn);
  auto* d1636BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅺ"), this);
  d1636BBtn->setToolTip(QStringLiteral("D1636 ★B"));
  connect(d1636BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1636BBtn);
  auto* d1637BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅺ"), this);
  d1637BBtn->setToolTip(QStringLiteral("D1637 ★B"));
  connect(d1637BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1637BBtn);
  auto* d1638BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅺ"), this);
  d1638BBtn->setToolTip(QStringLiteral("D1638 ★B"));
  connect(d1638BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1638BBtn);
  auto* d1639BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅺ"), this);
  d1639BBtn->setToolTip(QStringLiteral("D1639 ★B"));
  connect(d1639BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1639BBtn);
  auto* d1640BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅺ"), this);
  d1640BBtn->setToolTip(QStringLiteral("D1640 ★B"));
  connect(d1640BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1640BBtn);
  auto* d1641BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅺ"), this);
  d1641BBtn->setToolTip(QStringLiteral("D1641 ★B"));
  connect(d1641BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1641BBtn);
  auto* d1642BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅺ"), this);
  d1642BBtn->setToolTip(QStringLiteral("D1642 ★B"));
  connect(d1642BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1642BBtn);
  auto* d1643BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅺ"), this);
  d1643BBtn->setToolTip(QStringLiteral("D1643 ★B"));
  connect(d1643BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1643BBtn);
  auto* d1644BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅺ"), this);
  d1644BBtn->setToolTip(QStringLiteral("D1644 ★B"));
  connect(d1644BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1644BBtn);
  auto* d1645BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅺ"), this);
  d1645BBtn->setToolTip(QStringLiteral("D1645 ★B"));
  connect(d1645BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1645BBtn);
  auto* d1646BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅺ"), this);
  d1646BBtn->setToolTip(QStringLiteral("D1646 ★B"));
  connect(d1646BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1646BBtn);
  auto* d1647BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅺ"), this);
  d1647BBtn->setToolTip(QStringLiteral("D1647 ★B"));
  connect(d1647BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1647BBtn);
  auto* d1648BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅺ"), this);
  d1648BBtn->setToolTip(QStringLiteral("D1648 ★B"));
  connect(d1648BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1648BBtn);
  auto* d1649BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅺ"), this);
  d1649BBtn->setToolTip(QStringLiteral("D1649 ★B"));
  connect(d1649BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1649BBtn);
  auto* d1650BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅺ"), this);
  d1650BBtn->setToolTip(QStringLiteral("D1650 ★B"));
  connect(d1650BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1650BBtn);
  auto* d1651BBtn = new QPushButton(QStringLiteral("仅冻Ⅺ"), this);
  d1651BBtn->setToolTip(QStringLiteral("D1651 ★B"));
  connect(d1651BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1651BBtn);
  auto* d1652BBtn = new QPushButton(QStringLiteral("仅未冻Ⅺ"), this);
  d1652BBtn->setToolTip(QStringLiteral("D1652 ★B"));
  connect(d1652BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1652BBtn);
  auto* d1653BBtn = new QPushButton(QStringLiteral("仅有组Ⅺ"), this);
  d1653BBtn->setToolTip(QStringLiteral("D1653 ★B"));
  connect(d1653BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1653BBtn);
  auto* d1654BBtn = new QPushButton(QStringLiteral("仅无组Ⅺ"), this);
  d1654BBtn->setToolTip(QStringLiteral("D1654 ★B"));
  connect(d1654BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1654BBtn);
  auto* d1655BBtn = new QPushButton(QStringLiteral("仅有备注Ⅺ"), this);
  d1655BBtn->setToolTip(QStringLiteral("D1655 ★B"));
  connect(d1655BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1655BBtn);
  auto* d1656BBtn = new QPushButton(QStringLiteral("仅无备注Ⅺ"), this);
  d1656BBtn->setToolTip(QStringLiteral("D1656 ★B"));
  connect(d1656BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1656BBtn);
  auto* d1657BBtn = new QPushButton(QStringLiteral("仅有指针Ⅺ"), this);
  d1657BBtn->setToolTip(QStringLiteral("D1657 ★B"));
  connect(d1657BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1657BBtn);
  auto* d1658BBtn = new QPushButton(QStringLiteral("仅无指针Ⅺ"), this);
  d1658BBtn->setToolTip(QStringLiteral("D1658 ★B"));
  connect(d1658BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1658BBtn);
  auto* d1659BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅺ"), this);
  d1659BBtn->setToolTip(QStringLiteral("D1659 ★B"));
  connect(d1659BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1659BBtn);
  auto* d1660BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅺ"), this);
  d1660BBtn->setToolTip(QStringLiteral("D1660 ★B"));
  connect(d1660BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1660BBtn);
  auto* d1661BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅺ"), this);
  d1661BBtn->setToolTip(QStringLiteral("D1661 ★B"));
  connect(d1661BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1661BBtn);

  // D1662–D2161 ★B
  auto* d1662BBtn = new QPushButton(QStringLiteral("冻全部有组Ⅻ"), this);
  d1662BBtn->setToolTip(QStringLiteral("D1662 ★B"));
  connect(d1662BBtn, &QPushButton::clicked, this, [this]() { emit nlD1662BRequested(); });
  addTableMenuBtn(d1662BBtn);
  auto* d1663BBtn = new QPushButton(QStringLiteral("解冻全部有组Ⅻ"), this);
  d1663BBtn->setToolTip(QStringLiteral("D1663 ★B"));
  connect(d1663BBtn, &QPushButton::clicked, this, [this]() { emit nlD1663BRequested(); });
  addTableMenuBtn(d1663BBtn);
  auto* d1664BBtn = new QPushButton(QStringLiteral("冻全部无组Ⅻ"), this);
  d1664BBtn->setToolTip(QStringLiteral("D1664 ★B"));
  connect(d1664BBtn, &QPushButton::clicked, this, [this]() { emit nlD1664BRequested(); });
  addTableMenuBtn(d1664BBtn);
  auto* d1665BBtn = new QPushButton(QStringLiteral("解冻全部无组Ⅻ"), this);
  d1665BBtn->setToolTip(QStringLiteral("D1665 ★B"));
  connect(d1665BBtn, &QPushButton::clicked, this, [this]() { emit nlD1665BRequested(); });
  addTableMenuBtn(d1665BBtn);
  auto* d1666BBtn = new QPushButton(QStringLiteral("冻全部有备注Ⅻ"), this);
  d1666BBtn->setToolTip(QStringLiteral("D1666 ★B"));
  connect(d1666BBtn, &QPushButton::clicked, this, [this]() { emit nlD1666BRequested(); });
  addTableMenuBtn(d1666BBtn);
  auto* d1667BBtn = new QPushButton(QStringLiteral("解冻全部有备注Ⅻ"), this);
  d1667BBtn->setToolTip(QStringLiteral("D1667 ★B"));
  connect(d1667BBtn, &QPushButton::clicked, this, [this]() { emit nlD1667BRequested(); });
  addTableMenuBtn(d1667BBtn);
  auto* d1668BBtn = new QPushButton(QStringLiteral("冻全部无备注Ⅻ"), this);
  d1668BBtn->setToolTip(QStringLiteral("D1668 ★B"));
  connect(d1668BBtn, &QPushButton::clicked, this, [this]() { emit nlD1668BRequested(); });
  addTableMenuBtn(d1668BBtn);
  auto* d1669BBtn = new QPushButton(QStringLiteral("解冻全部无备注Ⅻ"), this);
  d1669BBtn->setToolTip(QStringLiteral("D1669 ★B"));
  connect(d1669BBtn, &QPushButton::clicked, this, [this]() { emit nlD1669BRequested(); });
  addTableMenuBtn(d1669BBtn);
  auto* d1670BBtn = new QPushButton(QStringLiteral("冻全部有指针Ⅻ"), this);
  d1670BBtn->setToolTip(QStringLiteral("D1670 ★B"));
  connect(d1670BBtn, &QPushButton::clicked, this, [this]() { emit nlD1670BRequested(); });
  addTableMenuBtn(d1670BBtn);
  auto* d1671BBtn = new QPushButton(QStringLiteral("解冻全部有指针Ⅻ"), this);
  d1671BBtn->setToolTip(QStringLiteral("D1671 ★B"));
  connect(d1671BBtn, &QPushButton::clicked, this, [this]() { emit nlD1671BRequested(); });
  addTableMenuBtn(d1671BBtn);
  auto* d1672BBtn = new QPushButton(QStringLiteral("冻全部无指针Ⅻ"), this);
  d1672BBtn->setToolTip(QStringLiteral("D1672 ★B"));
  connect(d1672BBtn, &QPushButton::clicked, this, [this]() { emit nlD1672BRequested(); });
  addTableMenuBtn(d1672BBtn);
  auto* d1673BBtn = new QPushButton(QStringLiteral("解冻全部无指针Ⅻ"), this);
  d1673BBtn->setToolTip(QStringLiteral("D1673 ★B"));
  connect(d1673BBtn, &QPushButton::clicked, this, [this]() { emit nlD1673BRequested(); });
  addTableMenuBtn(d1673BBtn);
  auto* d1674BBtn = new QPushButton(QStringLiteral("清空全部备注Ⅻ"), this);
  d1674BBtn->setToolTip(QStringLiteral("D1674 ★B"));
  connect(d1674BBtn, &QPushButton::clicked, this, [this]() { emit nlD1674BRequested(); });
  addTableMenuBtn(d1674BBtn);
  auto* d1675BBtn = new QPushButton(QStringLiteral("清空全部分组Ⅻ"), this);
  d1675BBtn->setToolTip(QStringLiteral("D1675 ★B"));
  connect(d1675BBtn, &QPushButton::clicked, this, [this]() { emit nlD1675BRequested(); });
  addTableMenuBtn(d1675BBtn);
  auto* d1676BBtn = new QPushButton(QStringLiteral("删除全部冻结Ⅻ"), this);
  d1676BBtn->setToolTip(QStringLiteral("D1676 ★B"));
  connect(d1676BBtn, &QPushButton::clicked, this, [this]() { emit nlD1676BRequested(); });
  addTableMenuBtn(d1676BBtn);
  auto* d1677BBtn = new QPushButton(QStringLiteral("删除全部未冻Ⅻ"), this);
  d1677BBtn->setToolTip(QStringLiteral("D1677 ★B"));
  connect(d1677BBtn, &QPushButton::clicked, this, [this]() { emit nlD1677BRequested(); });
  addTableMenuBtn(d1677BBtn);
  auto* d1678BBtn = new QPushButton(QStringLiteral("删除全部无备注Ⅻ"), this);
  d1678BBtn->setToolTip(QStringLiteral("D1678 ★B"));
  connect(d1678BBtn, &QPushButton::clicked, this, [this]() { emit nlD1678BRequested(); });
  addTableMenuBtn(d1678BBtn);
  auto* d1679BBtn = new QPushButton(QStringLiteral("删除全部无组Ⅻ"), this);
  d1679BBtn->setToolTip(QStringLiteral("D1679 ★B"));
  connect(d1679BBtn, &QPushButton::clicked, this, [this]() { emit nlD1679BRequested(); });
  addTableMenuBtn(d1679BBtn);
  auto* d1680BBtn = new QPushButton(QStringLiteral("删除全部指针Ⅻ"), this);
  d1680BBtn->setToolTip(QStringLiteral("D1680 ★B"));
  connect(d1680BBtn, &QPushButton::clicked, this, [this]() { emit nlD1680BRequested(); });
  addTableMenuBtn(d1680BBtn);
  auto* d1681BBtn = new QPushButton(QStringLiteral("删除全部非指针Ⅻ"), this);
  d1681BBtn->setToolTip(QStringLiteral("D1681 ★B"));
  connect(d1681BBtn, &QPushButton::clicked, this, [this]() { emit nlD1681BRequested(); });
  addTableMenuBtn(d1681BBtn);
  auto* d1682BBtn = new QPushButton(QStringLiteral("全表备注 note12"), this);
  d1682BBtn->setToolTip(QStringLiteral("D1682 ★B"));
  connect(d1682BBtn, &QPushButton::clicked, this, [this]() { emit nlD1682BRequested(); });
  addTableMenuBtn(d1682BBtn);
  auto* d1683BBtn = new QPushButton(QStringLiteral("全表分组 grp12"), this);
  d1683BBtn->setToolTip(QStringLiteral("D1683 ★B"));
  connect(d1683BBtn, &QPushButton::clicked, this, [this]() { emit nlD1683BRequested(); });
  addTableMenuBtn(d1683BBtn);
  auto* d1684BBtn = new QPushButton(QStringLiteral("清空指针基Ⅻ"), this);
  d1684BBtn->setToolTip(QStringLiteral("D1684 ★B"));
  connect(d1684BBtn, &QPushButton::clicked, this, [this]() { emit nlD1684BRequested(); });
  addTableMenuBtn(d1684BBtn);
  auto* d1685BBtn = new QPushButton(QStringLiteral("全部标指针基Ⅻ"), this);
  d1685BBtn->setToolTip(QStringLiteral("D1685 ★B"));
  connect(d1685BBtn, &QPushButton::clicked, this, [this]() { emit nlD1685BRequested(); });
  addTableMenuBtn(d1685BBtn);
  auto* d1686BBtn = new QPushButton(QStringLiteral("全部清指针基Ⅻ"), this);
  d1686BBtn->setToolTip(QStringLiteral("D1686 ★B"));
  connect(d1686BBtn, &QPushButton::clicked, this, [this]() { emit nlD1686BRequested(); });
  addTableMenuBtn(d1686BBtn);
  auto* d1687BBtn = new QPushButton(QStringLiteral("冻有组无备注Ⅻ"), this);
  d1687BBtn->setToolTip(QStringLiteral("D1687 ★B"));
  connect(d1687BBtn, &QPushButton::clicked, this, [this]() { emit nlD1687BRequested(); });
  addTableMenuBtn(d1687BBtn);
  auto* d1688BBtn = new QPushButton(QStringLiteral("解冻有组无备注Ⅻ"), this);
  d1688BBtn->setToolTip(QStringLiteral("D1688 ★B"));
  connect(d1688BBtn, &QPushButton::clicked, this, [this]() { emit nlD1688BRequested(); });
  addTableMenuBtn(d1688BBtn);
  auto* d1689BBtn = new QPushButton(QStringLiteral("冻无组有备注Ⅻ"), this);
  d1689BBtn->setToolTip(QStringLiteral("D1689 ★B"));
  connect(d1689BBtn, &QPushButton::clicked, this, [this]() { emit nlD1689BRequested(); });
  addTableMenuBtn(d1689BBtn);
  auto* d1690BBtn = new QPushButton(QStringLiteral("解冻无组有备注Ⅻ"), this);
  d1690BBtn->setToolTip(QStringLiteral("D1690 ★B"));
  connect(d1690BBtn, &QPushButton::clicked, this, [this]() { emit nlD1690BRequested(); });
  addTableMenuBtn(d1690BBtn);
  auto* d1691BBtn = new QPushButton(QStringLiteral("冻有指针无组Ⅻ"), this);
  d1691BBtn->setToolTip(QStringLiteral("D1691 ★B"));
  connect(d1691BBtn, &QPushButton::clicked, this, [this]() { emit nlD1691BRequested(); });
  addTableMenuBtn(d1691BBtn);
  auto* d1692BBtn = new QPushButton(QStringLiteral("解冻有指针无组Ⅻ"), this);
  d1692BBtn->setToolTip(QStringLiteral("D1692 ★B"));
  connect(d1692BBtn, &QPushButton::clicked, this, [this]() { emit nlD1692BRequested(); });
  addTableMenuBtn(d1692BBtn);
  auto* d1693BBtn = new QPushButton(QStringLiteral("冻无指针有组Ⅻ"), this);
  d1693BBtn->setToolTip(QStringLiteral("D1693 ★B"));
  connect(d1693BBtn, &QPushButton::clicked, this, [this]() { emit nlD1693BRequested(); });
  addTableMenuBtn(d1693BBtn);
  auto* d1694BBtn = new QPushButton(QStringLiteral("解冻无指针有组Ⅻ"), this);
  d1694BBtn->setToolTip(QStringLiteral("D1694 ★B"));
  connect(d1694BBtn, &QPushButton::clicked, this, [this]() { emit nlD1694BRequested(); });
  addTableMenuBtn(d1694BBtn);
  auto* d1695BBtn = new QPushButton(QStringLiteral("冻有指针无备注Ⅻ"), this);
  d1695BBtn->setToolTip(QStringLiteral("D1695 ★B"));
  connect(d1695BBtn, &QPushButton::clicked, this, [this]() { emit nlD1695BRequested(); });
  addTableMenuBtn(d1695BBtn);
  auto* d1696BBtn = new QPushButton(QStringLiteral("解冻有指针无备注Ⅻ"), this);
  d1696BBtn->setToolTip(QStringLiteral("D1696 ★B"));
  connect(d1696BBtn, &QPushButton::clicked, this, [this]() { emit nlD1696BRequested(); });
  addTableMenuBtn(d1696BBtn);
  auto* d1697BBtn = new QPushButton(QStringLiteral("冻无指针有备注Ⅻ"), this);
  d1697BBtn->setToolTip(QStringLiteral("D1697 ★B"));
  connect(d1697BBtn, &QPushButton::clicked, this, [this]() { emit nlD1697BRequested(); });
  addTableMenuBtn(d1697BBtn);
  auto* d1698BBtn = new QPushButton(QStringLiteral("解冻无指针有备注Ⅻ"), this);
  d1698BBtn->setToolTip(QStringLiteral("D1698 ★B"));
  connect(d1698BBtn, &QPushButton::clicked, this, [this]() { emit nlD1698BRequested(); });
  addTableMenuBtn(d1698BBtn);
  auto* d1699BBtn = new QPushButton(QStringLiteral("冻行备注 f12"), this);
  d1699BBtn->setToolTip(QStringLiteral("D1699 ★B"));
  connect(d1699BBtn, &QPushButton::clicked, this, [this]() { emit nlD1699BRequested(); });
  addTableMenuBtn(d1699BBtn);
  auto* d1700BBtn = new QPushButton(QStringLiteral("未冻备注 uf12"), this);
  d1700BBtn->setToolTip(QStringLiteral("D1700 ★B"));
  connect(d1700BBtn, &QPushButton::clicked, this, [this]() { emit nlD1700BRequested(); });
  addTableMenuBtn(d1700BBtn);
  auto* d1701BBtn = new QPushButton(QStringLiteral("冻行分组 fg12"), this);
  d1701BBtn->setToolTip(QStringLiteral("D1701 ★B"));
  connect(d1701BBtn, &QPushButton::clicked, this, [this]() { emit nlD1701BRequested(); });
  addTableMenuBtn(d1701BBtn);
  auto* d1702BBtn = new QPushButton(QStringLiteral("未冻分组 ufg12"), this);
  d1702BBtn->setToolTip(QStringLiteral("D1702 ★B"));
  connect(d1702BBtn, &QPushButton::clicked, this, [this]() { emit nlD1702BRequested(); });
  addTableMenuBtn(d1702BBtn);
  auto* d1703BBtn = new QPushButton(QStringLiteral("有组备注 g12"), this);
  d1703BBtn->setToolTip(QStringLiteral("D1703 ★B"));
  connect(d1703BBtn, &QPushButton::clicked, this, [this]() { emit nlD1703BRequested(); });
  addTableMenuBtn(d1703BBtn);
  auto* d1704BBtn = new QPushButton(QStringLiteral("无组备注 ug12"), this);
  d1704BBtn->setToolTip(QStringLiteral("D1704 ★B"));
  connect(d1704BBtn, &QPushButton::clicked, this, [this]() { emit nlD1704BRequested(); });
  addTableMenuBtn(d1704BBtn);
  auto* d1705BBtn = new QPushButton(QStringLiteral("有备注分组 d12"), this);
  d1705BBtn->setToolTip(QStringLiteral("D1705 ★B"));
  connect(d1705BBtn, &QPushButton::clicked, this, [this]() { emit nlD1705BRequested(); });
  addTableMenuBtn(d1705BBtn);
  auto* d1706BBtn = new QPushButton(QStringLiteral("无备注分组 nd12"), this);
  d1706BBtn->setToolTip(QStringLiteral("D1706 ★B"));
  connect(d1706BBtn, &QPushButton::clicked, this, [this]() { emit nlD1706BRequested(); });
  addTableMenuBtn(d1706BBtn);
  auto* d1707BBtn = new QPushButton(QStringLiteral("删冻有备注Ⅻ"), this);
  d1707BBtn->setToolTip(QStringLiteral("D1707 ★B"));
  connect(d1707BBtn, &QPushButton::clicked, this, [this]() { emit nlD1707BRequested(); });
  addTableMenuBtn(d1707BBtn);
  auto* d1708BBtn = new QPushButton(QStringLiteral("删未冻无备注Ⅻ"), this);
  d1708BBtn->setToolTip(QStringLiteral("D1708 ★B"));
  connect(d1708BBtn, &QPushButton::clicked, this, [this]() { emit nlD1708BRequested(); });
  addTableMenuBtn(d1708BBtn);
  auto* d1709BBtn = new QPushButton(QStringLiteral("删冻有组Ⅻ"), this);
  d1709BBtn->setToolTip(QStringLiteral("D1709 ★B"));
  connect(d1709BBtn, &QPushButton::clicked, this, [this]() { emit nlD1709BRequested(); });
  addTableMenuBtn(d1709BBtn);
  auto* d1710BBtn = new QPushButton(QStringLiteral("删未冻无组Ⅻ"), this);
  d1710BBtn->setToolTip(QStringLiteral("D1710 ★B"));
  connect(d1710BBtn, &QPushButton::clicked, this, [this]() { emit nlD1710BRequested(); });
  addTableMenuBtn(d1710BBtn);
  auto* d1711BBtn = new QPushButton(QStringLiteral("导出冻行Ⅻ"), this);
  d1711BBtn->setToolTip(QStringLiteral("D1711 ★B"));
  connect(d1711BBtn, &QPushButton::clicked, this, [this]() { emit nlD1711BRequested(); });
  addTableMenuBtn(d1711BBtn);
  auto* d1712BBtn = new QPushButton(QStringLiteral("复制未冻行Ⅻ"), this);
  d1712BBtn->setToolTip(QStringLiteral("D1712 ★B"));
  connect(d1712BBtn, &QPushButton::clicked, this, [this]() { emit nlD1712BRequested(); });
  addTableMenuBtn(d1712BBtn);
  auto* d1713BBtn = new QPushButton(QStringLiteral("导出有组行Ⅻ"), this);
  d1713BBtn->setToolTip(QStringLiteral("D1713 ★B"));
  connect(d1713BBtn, &QPushButton::clicked, this, [this]() { emit nlD1713BRequested(); });
  addTableMenuBtn(d1713BBtn);
  auto* d1714BBtn = new QPushButton(QStringLiteral("复制无组行Ⅻ"), this);
  d1714BBtn->setToolTip(QStringLiteral("D1714 ★B"));
  connect(d1714BBtn, &QPushButton::clicked, this, [this]() { emit nlD1714BRequested(); });
  addTableMenuBtn(d1714BBtn);
  auto* d1715BBtn = new QPushButton(QStringLiteral("导出有备注行Ⅻ"), this);
  d1715BBtn->setToolTip(QStringLiteral("D1715 ★B"));
  connect(d1715BBtn, &QPushButton::clicked, this, [this]() { emit nlD1715BRequested(); });
  addTableMenuBtn(d1715BBtn);
  auto* d1716BBtn = new QPushButton(QStringLiteral("复制无备注行Ⅻ"), this);
  d1716BBtn->setToolTip(QStringLiteral("D1716 ★B"));
  connect(d1716BBtn, &QPushButton::clicked, this, [this]() { emit nlD1716BRequested(); });
  addTableMenuBtn(d1716BBtn);
  auto* d1717BBtn = new QPushButton(QStringLiteral("导出有指针行Ⅻ"), this);
  d1717BBtn->setToolTip(QStringLiteral("D1717 ★B"));
  connect(d1717BBtn, &QPushButton::clicked, this, [this]() { emit nlD1717BRequested(); });
  addTableMenuBtn(d1717BBtn);
  auto* d1718BBtn = new QPushButton(QStringLiteral("复制无指针行Ⅻ"), this);
  d1718BBtn->setToolTip(QStringLiteral("D1718 ★B"));
  connect(d1718BBtn, &QPushButton::clicked, this, [this]() { emit nlD1718BRequested(); });
  addTableMenuBtn(d1718BBtn);
  auto* d1719BBtn = new QPushButton(QStringLiteral("导出冻有组行Ⅻ"), this);
  d1719BBtn->setToolTip(QStringLiteral("D1719 ★B"));
  connect(d1719BBtn, &QPushButton::clicked, this, [this]() { emit nlD1719BRequested(); });
  addTableMenuBtn(d1719BBtn);
  auto* d1720BBtn = new QPushButton(QStringLiteral("复制未冻无组行Ⅻ"), this);
  d1720BBtn->setToolTip(QStringLiteral("D1720 ★B"));
  connect(d1720BBtn, &QPushButton::clicked, this, [this]() { emit nlD1720BRequested(); });
  addTableMenuBtn(d1720BBtn);
  auto* d1721BBtn = new QPushButton(QStringLiteral("导出冻有备注址Ⅻ"), this);
  d1721BBtn->setToolTip(QStringLiteral("D1721 ★B"));
  connect(d1721BBtn, &QPushButton::clicked, this, [this]() { emit nlD1721BRequested(); });
  addTableMenuBtn(d1721BBtn);
  auto* d1722BBtn = new QPushButton(QStringLiteral("复制未冻无备注址Ⅻ"), this);
  d1722BBtn->setToolTip(QStringLiteral("D1722 ★B"));
  connect(d1722BBtn, &QPushButton::clicked, this, [this]() { emit nlD1722BRequested(); });
  addTableMenuBtn(d1722BBtn);
  auto* d1723BBtn = new QPushButton(QStringLiteral("导出指针有组址Ⅻ"), this);
  d1723BBtn->setToolTip(QStringLiteral("D1723 ★B"));
  connect(d1723BBtn, &QPushButton::clicked, this, [this]() { emit nlD1723BRequested(); });
  addTableMenuBtn(d1723BBtn);
  auto* d1724BBtn = new QPushButton(QStringLiteral("复制无指针无组址Ⅻ"), this);
  d1724BBtn->setToolTip(QStringLiteral("D1724 ★B"));
  connect(d1724BBtn, &QPushButton::clicked, this, [this]() { emit nlD1724BRequested(); });
  addTableMenuBtn(d1724BBtn);
  auto* d1725BBtn = new QPushButton(QStringLiteral("导出冻有指针行Ⅻ"), this);
  d1725BBtn->setToolTip(QStringLiteral("D1725 ★B"));
  connect(d1725BBtn, &QPushButton::clicked, this, [this]() { emit nlD1725BRequested(); });
  addTableMenuBtn(d1725BBtn);
  auto* d1726BBtn = new QPushButton(QStringLiteral("复制未冻无指针行Ⅻ"), this);
  d1726BBtn->setToolTip(QStringLiteral("D1726 ★B"));
  connect(d1726BBtn, &QPushButton::clicked, this, [this]() { emit nlD1726BRequested(); });
  addTableMenuBtn(d1726BBtn);
  auto* d1727BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1727BBtn->setToolTip(QStringLiteral("D1727 ★B"));
  connect(d1727BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1727BBtn);
  auto* d1728BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1728BBtn->setToolTip(QStringLiteral("D1728 ★B"));
  connect(d1728BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1728BBtn);
  auto* d1729BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1729BBtn->setToolTip(QStringLiteral("D1729 ★B"));
  connect(d1729BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1729BBtn);
  auto* d1730BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1730BBtn->setToolTip(QStringLiteral("D1730 ★B"));
  connect(d1730BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1730BBtn);
  auto* d1731BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1731BBtn->setToolTip(QStringLiteral("D1731 ★B"));
  connect(d1731BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1731BBtn);
  auto* d1732BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1732BBtn->setToolTip(QStringLiteral("D1732 ★B"));
  connect(d1732BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1732BBtn);
  auto* d1733BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1733BBtn->setToolTip(QStringLiteral("D1733 ★B"));
  connect(d1733BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1733BBtn);
  auto* d1734BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1734BBtn->setToolTip(QStringLiteral("D1734 ★B"));
  connect(d1734BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1734BBtn);
  auto* d1735BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1735BBtn->setToolTip(QStringLiteral("D1735 ★B"));
  connect(d1735BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1735BBtn);
  auto* d1736BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1736BBtn->setToolTip(QStringLiteral("D1736 ★B"));
  connect(d1736BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1736BBtn);
  auto* d1737BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1737BBtn->setToolTip(QStringLiteral("D1737 ★B"));
  connect(d1737BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1737BBtn);
  auto* d1738BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1738BBtn->setToolTip(QStringLiteral("D1738 ★B"));
  connect(d1738BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1738BBtn);
  auto* d1739BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1739BBtn->setToolTip(QStringLiteral("D1739 ★B"));
  connect(d1739BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1739BBtn);
  auto* d1740BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1740BBtn->setToolTip(QStringLiteral("D1740 ★B"));
  connect(d1740BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1740BBtn);
  auto* d1741BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1741BBtn->setToolTip(QStringLiteral("D1741 ★B"));
  connect(d1741BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1741BBtn);
  auto* d1742BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1742BBtn->setToolTip(QStringLiteral("D1742 ★B"));
  connect(d1742BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1742BBtn);
  auto* d1743BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1743BBtn->setToolTip(QStringLiteral("D1743 ★B"));
  connect(d1743BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1743BBtn);
  auto* d1744BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d1744BBtn->setToolTip(QStringLiteral("D1744 ★B"));
  connect(d1744BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1744BBtn);
  auto* d1745BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d1745BBtn->setToolTip(QStringLiteral("D1745 ★B"));
  connect(d1745BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1745BBtn);
  auto* d1746BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d1746BBtn->setToolTip(QStringLiteral("D1746 ★B"));
  connect(d1746BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1746BBtn);
  auto* d1747BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d1747BBtn->setToolTip(QStringLiteral("D1747 ★B"));
  connect(d1747BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1747BBtn);
  auto* d1748BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d1748BBtn->setToolTip(QStringLiteral("D1748 ★B"));
  connect(d1748BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1748BBtn);
  auto* d1749BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d1749BBtn->setToolTip(QStringLiteral("D1749 ★B"));
  connect(d1749BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1749BBtn);
  auto* d1750BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d1750BBtn->setToolTip(QStringLiteral("D1750 ★B"));
  connect(d1750BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1750BBtn);
  auto* d1751BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d1751BBtn->setToolTip(QStringLiteral("D1751 ★B"));
  connect(d1751BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1751BBtn);
  auto* d1752BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d1752BBtn->setToolTip(QStringLiteral("D1752 ★B"));
  connect(d1752BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1752BBtn);
  auto* d1753BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d1753BBtn->setToolTip(QStringLiteral("D1753 ★B"));
  connect(d1753BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1753BBtn);
  auto* d1754BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d1754BBtn->setToolTip(QStringLiteral("D1754 ★B"));
  connect(d1754BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1754BBtn);
  auto* d1755BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d1755BBtn->setToolTip(QStringLiteral("D1755 ★B"));
  connect(d1755BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1755BBtn);
  auto* d1756BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d1756BBtn->setToolTip(QStringLiteral("D1756 ★B"));
  connect(d1756BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1756BBtn);
  auto* d1757BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d1757BBtn->setToolTip(QStringLiteral("D1757 ★B"));
  connect(d1757BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1757BBtn);
  auto* d1758BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d1758BBtn->setToolTip(QStringLiteral("D1758 ★B"));
  connect(d1758BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1758BBtn);
  auto* d1759BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1759BBtn->setToolTip(QStringLiteral("D1759 ★B"));
  connect(d1759BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1759BBtn);
  auto* d1760BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1760BBtn->setToolTip(QStringLiteral("D1760 ★B"));
  connect(d1760BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1760BBtn);
  auto* d1761BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1761BBtn->setToolTip(QStringLiteral("D1761 ★B"));
  connect(d1761BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1761BBtn);
  auto* d1762BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1762BBtn->setToolTip(QStringLiteral("D1762 ★B"));
  connect(d1762BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1762BBtn);
  auto* d1763BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1763BBtn->setToolTip(QStringLiteral("D1763 ★B"));
  connect(d1763BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1763BBtn);
  auto* d1764BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1764BBtn->setToolTip(QStringLiteral("D1764 ★B"));
  connect(d1764BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1764BBtn);
  auto* d1765BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1765BBtn->setToolTip(QStringLiteral("D1765 ★B"));
  connect(d1765BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1765BBtn);
  auto* d1766BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1766BBtn->setToolTip(QStringLiteral("D1766 ★B"));
  connect(d1766BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1766BBtn);
  auto* d1767BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1767BBtn->setToolTip(QStringLiteral("D1767 ★B"));
  connect(d1767BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1767BBtn);
  auto* d1768BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1768BBtn->setToolTip(QStringLiteral("D1768 ★B"));
  connect(d1768BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1768BBtn);
  auto* d1769BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1769BBtn->setToolTip(QStringLiteral("D1769 ★B"));
  connect(d1769BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1769BBtn);
  auto* d1770BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1770BBtn->setToolTip(QStringLiteral("D1770 ★B"));
  connect(d1770BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1770BBtn);
  auto* d1771BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1771BBtn->setToolTip(QStringLiteral("D1771 ★B"));
  connect(d1771BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1771BBtn);
  auto* d1772BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1772BBtn->setToolTip(QStringLiteral("D1772 ★B"));
  connect(d1772BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1772BBtn);
  auto* d1773BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1773BBtn->setToolTip(QStringLiteral("D1773 ★B"));
  connect(d1773BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1773BBtn);
  auto* d1774BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1774BBtn->setToolTip(QStringLiteral("D1774 ★B"));
  connect(d1774BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1774BBtn);
  auto* d1775BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1775BBtn->setToolTip(QStringLiteral("D1775 ★B"));
  connect(d1775BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1775BBtn);
  auto* d1776BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d1776BBtn->setToolTip(QStringLiteral("D1776 ★B"));
  connect(d1776BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1776BBtn);
  auto* d1777BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d1777BBtn->setToolTip(QStringLiteral("D1777 ★B"));
  connect(d1777BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1777BBtn);
  auto* d1778BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d1778BBtn->setToolTip(QStringLiteral("D1778 ★B"));
  connect(d1778BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1778BBtn);
  auto* d1779BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d1779BBtn->setToolTip(QStringLiteral("D1779 ★B"));
  connect(d1779BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1779BBtn);
  auto* d1780BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d1780BBtn->setToolTip(QStringLiteral("D1780 ★B"));
  connect(d1780BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1780BBtn);
  auto* d1781BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d1781BBtn->setToolTip(QStringLiteral("D1781 ★B"));
  connect(d1781BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1781BBtn);
  auto* d1782BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d1782BBtn->setToolTip(QStringLiteral("D1782 ★B"));
  connect(d1782BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1782BBtn);
  auto* d1783BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d1783BBtn->setToolTip(QStringLiteral("D1783 ★B"));
  connect(d1783BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1783BBtn);
  auto* d1784BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d1784BBtn->setToolTip(QStringLiteral("D1784 ★B"));
  connect(d1784BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1784BBtn);
  auto* d1785BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d1785BBtn->setToolTip(QStringLiteral("D1785 ★B"));
  connect(d1785BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1785BBtn);
  auto* d1786BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d1786BBtn->setToolTip(QStringLiteral("D1786 ★B"));
  connect(d1786BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1786BBtn);
  auto* d1787BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d1787BBtn->setToolTip(QStringLiteral("D1787 ★B"));
  connect(d1787BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1787BBtn);
  auto* d1788BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d1788BBtn->setToolTip(QStringLiteral("D1788 ★B"));
  connect(d1788BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1788BBtn);
  auto* d1789BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d1789BBtn->setToolTip(QStringLiteral("D1789 ★B"));
  connect(d1789BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1789BBtn);
  auto* d1790BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d1790BBtn->setToolTip(QStringLiteral("D1790 ★B"));
  connect(d1790BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1790BBtn);
  auto* d1791BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1791BBtn->setToolTip(QStringLiteral("D1791 ★B"));
  connect(d1791BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1791BBtn);
  auto* d1792BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1792BBtn->setToolTip(QStringLiteral("D1792 ★B"));
  connect(d1792BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1792BBtn);
  auto* d1793BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1793BBtn->setToolTip(QStringLiteral("D1793 ★B"));
  connect(d1793BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1793BBtn);
  auto* d1794BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1794BBtn->setToolTip(QStringLiteral("D1794 ★B"));
  connect(d1794BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1794BBtn);
  auto* d1795BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1795BBtn->setToolTip(QStringLiteral("D1795 ★B"));
  connect(d1795BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1795BBtn);
  auto* d1796BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1796BBtn->setToolTip(QStringLiteral("D1796 ★B"));
  connect(d1796BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1796BBtn);
  auto* d1797BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1797BBtn->setToolTip(QStringLiteral("D1797 ★B"));
  connect(d1797BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1797BBtn);
  auto* d1798BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1798BBtn->setToolTip(QStringLiteral("D1798 ★B"));
  connect(d1798BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1798BBtn);
  auto* d1799BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1799BBtn->setToolTip(QStringLiteral("D1799 ★B"));
  connect(d1799BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1799BBtn);
  auto* d1800BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1800BBtn->setToolTip(QStringLiteral("D1800 ★B"));
  connect(d1800BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1800BBtn);
  auto* d1801BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1801BBtn->setToolTip(QStringLiteral("D1801 ★B"));
  connect(d1801BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1801BBtn);
  auto* d1802BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1802BBtn->setToolTip(QStringLiteral("D1802 ★B"));
  connect(d1802BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1802BBtn);
  auto* d1803BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1803BBtn->setToolTip(QStringLiteral("D1803 ★B"));
  connect(d1803BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1803BBtn);
  auto* d1804BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1804BBtn->setToolTip(QStringLiteral("D1804 ★B"));
  connect(d1804BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1804BBtn);
  auto* d1805BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1805BBtn->setToolTip(QStringLiteral("D1805 ★B"));
  connect(d1805BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1805BBtn);
  auto* d1806BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1806BBtn->setToolTip(QStringLiteral("D1806 ★B"));
  connect(d1806BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1806BBtn);
  auto* d1807BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1807BBtn->setToolTip(QStringLiteral("D1807 ★B"));
  connect(d1807BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1807BBtn);
  auto* d1808BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d1808BBtn->setToolTip(QStringLiteral("D1808 ★B"));
  connect(d1808BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1808BBtn);
  auto* d1809BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d1809BBtn->setToolTip(QStringLiteral("D1809 ★B"));
  connect(d1809BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1809BBtn);
  auto* d1810BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d1810BBtn->setToolTip(QStringLiteral("D1810 ★B"));
  connect(d1810BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1810BBtn);
  auto* d1811BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d1811BBtn->setToolTip(QStringLiteral("D1811 ★B"));
  connect(d1811BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1811BBtn);
  auto* d1812BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d1812BBtn->setToolTip(QStringLiteral("D1812 ★B"));
  connect(d1812BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1812BBtn);
  auto* d1813BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d1813BBtn->setToolTip(QStringLiteral("D1813 ★B"));
  connect(d1813BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1813BBtn);
  auto* d1814BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d1814BBtn->setToolTip(QStringLiteral("D1814 ★B"));
  connect(d1814BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1814BBtn);
  auto* d1815BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d1815BBtn->setToolTip(QStringLiteral("D1815 ★B"));
  connect(d1815BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1815BBtn);
  auto* d1816BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d1816BBtn->setToolTip(QStringLiteral("D1816 ★B"));
  connect(d1816BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1816BBtn);
  auto* d1817BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d1817BBtn->setToolTip(QStringLiteral("D1817 ★B"));
  connect(d1817BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1817BBtn);
  auto* d1818BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d1818BBtn->setToolTip(QStringLiteral("D1818 ★B"));
  connect(d1818BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1818BBtn);
  auto* d1819BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d1819BBtn->setToolTip(QStringLiteral("D1819 ★B"));
  connect(d1819BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1819BBtn);
  auto* d1820BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d1820BBtn->setToolTip(QStringLiteral("D1820 ★B"));
  connect(d1820BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1820BBtn);
  auto* d1821BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d1821BBtn->setToolTip(QStringLiteral("D1821 ★B"));
  connect(d1821BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1821BBtn);
  auto* d1822BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d1822BBtn->setToolTip(QStringLiteral("D1822 ★B"));
  connect(d1822BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1822BBtn);
  auto* d1823BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1823BBtn->setToolTip(QStringLiteral("D1823 ★B"));
  connect(d1823BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1823BBtn);
  auto* d1824BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1824BBtn->setToolTip(QStringLiteral("D1824 ★B"));
  connect(d1824BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1824BBtn);
  auto* d1825BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1825BBtn->setToolTip(QStringLiteral("D1825 ★B"));
  connect(d1825BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1825BBtn);
  auto* d1826BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1826BBtn->setToolTip(QStringLiteral("D1826 ★B"));
  connect(d1826BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1826BBtn);
  auto* d1827BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1827BBtn->setToolTip(QStringLiteral("D1827 ★B"));
  connect(d1827BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1827BBtn);
  auto* d1828BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1828BBtn->setToolTip(QStringLiteral("D1828 ★B"));
  connect(d1828BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1828BBtn);
  auto* d1829BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1829BBtn->setToolTip(QStringLiteral("D1829 ★B"));
  connect(d1829BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1829BBtn);
  auto* d1830BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1830BBtn->setToolTip(QStringLiteral("D1830 ★B"));
  connect(d1830BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1830BBtn);
  auto* d1831BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1831BBtn->setToolTip(QStringLiteral("D1831 ★B"));
  connect(d1831BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1831BBtn);
  auto* d1832BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1832BBtn->setToolTip(QStringLiteral("D1832 ★B"));
  connect(d1832BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1832BBtn);
  auto* d1833BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1833BBtn->setToolTip(QStringLiteral("D1833 ★B"));
  connect(d1833BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1833BBtn);
  auto* d1834BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1834BBtn->setToolTip(QStringLiteral("D1834 ★B"));
  connect(d1834BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1834BBtn);
  auto* d1835BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1835BBtn->setToolTip(QStringLiteral("D1835 ★B"));
  connect(d1835BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1835BBtn);
  auto* d1836BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1836BBtn->setToolTip(QStringLiteral("D1836 ★B"));
  connect(d1836BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1836BBtn);
  auto* d1837BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1837BBtn->setToolTip(QStringLiteral("D1837 ★B"));
  connect(d1837BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1837BBtn);
  auto* d1838BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1838BBtn->setToolTip(QStringLiteral("D1838 ★B"));
  connect(d1838BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1838BBtn);
  auto* d1839BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1839BBtn->setToolTip(QStringLiteral("D1839 ★B"));
  connect(d1839BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1839BBtn);
  auto* d1840BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d1840BBtn->setToolTip(QStringLiteral("D1840 ★B"));
  connect(d1840BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1840BBtn);
  auto* d1841BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d1841BBtn->setToolTip(QStringLiteral("D1841 ★B"));
  connect(d1841BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1841BBtn);
  auto* d1842BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d1842BBtn->setToolTip(QStringLiteral("D1842 ★B"));
  connect(d1842BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1842BBtn);
  auto* d1843BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d1843BBtn->setToolTip(QStringLiteral("D1843 ★B"));
  connect(d1843BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1843BBtn);
  auto* d1844BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d1844BBtn->setToolTip(QStringLiteral("D1844 ★B"));
  connect(d1844BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1844BBtn);
  auto* d1845BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d1845BBtn->setToolTip(QStringLiteral("D1845 ★B"));
  connect(d1845BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1845BBtn);
  auto* d1846BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d1846BBtn->setToolTip(QStringLiteral("D1846 ★B"));
  connect(d1846BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1846BBtn);
  auto* d1847BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d1847BBtn->setToolTip(QStringLiteral("D1847 ★B"));
  connect(d1847BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1847BBtn);
  auto* d1848BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d1848BBtn->setToolTip(QStringLiteral("D1848 ★B"));
  connect(d1848BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1848BBtn);
  auto* d1849BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d1849BBtn->setToolTip(QStringLiteral("D1849 ★B"));
  connect(d1849BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1849BBtn);
  auto* d1850BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d1850BBtn->setToolTip(QStringLiteral("D1850 ★B"));
  connect(d1850BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1850BBtn);
  auto* d1851BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d1851BBtn->setToolTip(QStringLiteral("D1851 ★B"));
  connect(d1851BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1851BBtn);
  auto* d1852BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d1852BBtn->setToolTip(QStringLiteral("D1852 ★B"));
  connect(d1852BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1852BBtn);
  auto* d1853BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d1853BBtn->setToolTip(QStringLiteral("D1853 ★B"));
  connect(d1853BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1853BBtn);
  auto* d1854BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d1854BBtn->setToolTip(QStringLiteral("D1854 ★B"));
  connect(d1854BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1854BBtn);
  auto* d1855BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1855BBtn->setToolTip(QStringLiteral("D1855 ★B"));
  connect(d1855BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1855BBtn);
  auto* d1856BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1856BBtn->setToolTip(QStringLiteral("D1856 ★B"));
  connect(d1856BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1856BBtn);
  auto* d1857BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1857BBtn->setToolTip(QStringLiteral("D1857 ★B"));
  connect(d1857BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1857BBtn);
  auto* d1858BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1858BBtn->setToolTip(QStringLiteral("D1858 ★B"));
  connect(d1858BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1858BBtn);
  auto* d1859BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1859BBtn->setToolTip(QStringLiteral("D1859 ★B"));
  connect(d1859BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1859BBtn);
  auto* d1860BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1860BBtn->setToolTip(QStringLiteral("D1860 ★B"));
  connect(d1860BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1860BBtn);
  auto* d1861BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1861BBtn->setToolTip(QStringLiteral("D1861 ★B"));
  connect(d1861BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1861BBtn);
  auto* d1862BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1862BBtn->setToolTip(QStringLiteral("D1862 ★B"));
  connect(d1862BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1862BBtn);
  auto* d1863BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1863BBtn->setToolTip(QStringLiteral("D1863 ★B"));
  connect(d1863BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1863BBtn);
  auto* d1864BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1864BBtn->setToolTip(QStringLiteral("D1864 ★B"));
  connect(d1864BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1864BBtn);
  auto* d1865BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1865BBtn->setToolTip(QStringLiteral("D1865 ★B"));
  connect(d1865BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1865BBtn);
  auto* d1866BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1866BBtn->setToolTip(QStringLiteral("D1866 ★B"));
  connect(d1866BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1866BBtn);
  auto* d1867BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1867BBtn->setToolTip(QStringLiteral("D1867 ★B"));
  connect(d1867BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1867BBtn);
  auto* d1868BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1868BBtn->setToolTip(QStringLiteral("D1868 ★B"));
  connect(d1868BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1868BBtn);
  auto* d1869BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1869BBtn->setToolTip(QStringLiteral("D1869 ★B"));
  connect(d1869BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1869BBtn);
  auto* d1870BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1870BBtn->setToolTip(QStringLiteral("D1870 ★B"));
  connect(d1870BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1870BBtn);
  auto* d1871BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1871BBtn->setToolTip(QStringLiteral("D1871 ★B"));
  connect(d1871BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1871BBtn);
  auto* d1872BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d1872BBtn->setToolTip(QStringLiteral("D1872 ★B"));
  connect(d1872BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1872BBtn);
  auto* d1873BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d1873BBtn->setToolTip(QStringLiteral("D1873 ★B"));
  connect(d1873BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1873BBtn);
  auto* d1874BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d1874BBtn->setToolTip(QStringLiteral("D1874 ★B"));
  connect(d1874BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1874BBtn);
  auto* d1875BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d1875BBtn->setToolTip(QStringLiteral("D1875 ★B"));
  connect(d1875BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1875BBtn);
  auto* d1876BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d1876BBtn->setToolTip(QStringLiteral("D1876 ★B"));
  connect(d1876BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1876BBtn);
  auto* d1877BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d1877BBtn->setToolTip(QStringLiteral("D1877 ★B"));
  connect(d1877BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1877BBtn);
  auto* d1878BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d1878BBtn->setToolTip(QStringLiteral("D1878 ★B"));
  connect(d1878BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1878BBtn);
  auto* d1879BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d1879BBtn->setToolTip(QStringLiteral("D1879 ★B"));
  connect(d1879BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1879BBtn);
  auto* d1880BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d1880BBtn->setToolTip(QStringLiteral("D1880 ★B"));
  connect(d1880BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1880BBtn);
  auto* d1881BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d1881BBtn->setToolTip(QStringLiteral("D1881 ★B"));
  connect(d1881BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1881BBtn);
  auto* d1882BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d1882BBtn->setToolTip(QStringLiteral("D1882 ★B"));
  connect(d1882BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1882BBtn);
  auto* d1883BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d1883BBtn->setToolTip(QStringLiteral("D1883 ★B"));
  connect(d1883BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1883BBtn);
  auto* d1884BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d1884BBtn->setToolTip(QStringLiteral("D1884 ★B"));
  connect(d1884BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1884BBtn);
  auto* d1885BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d1885BBtn->setToolTip(QStringLiteral("D1885 ★B"));
  connect(d1885BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1885BBtn);
  auto* d1886BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d1886BBtn->setToolTip(QStringLiteral("D1886 ★B"));
  connect(d1886BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1886BBtn);
  auto* d1887BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1887BBtn->setToolTip(QStringLiteral("D1887 ★B"));
  connect(d1887BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1887BBtn);
  auto* d1888BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1888BBtn->setToolTip(QStringLiteral("D1888 ★B"));
  connect(d1888BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1888BBtn);
  auto* d1889BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1889BBtn->setToolTip(QStringLiteral("D1889 ★B"));
  connect(d1889BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1889BBtn);
  auto* d1890BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1890BBtn->setToolTip(QStringLiteral("D1890 ★B"));
  connect(d1890BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1890BBtn);
  auto* d1891BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1891BBtn->setToolTip(QStringLiteral("D1891 ★B"));
  connect(d1891BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1891BBtn);
  auto* d1892BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1892BBtn->setToolTip(QStringLiteral("D1892 ★B"));
  connect(d1892BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1892BBtn);
  auto* d1893BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1893BBtn->setToolTip(QStringLiteral("D1893 ★B"));
  connect(d1893BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1893BBtn);
  auto* d1894BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1894BBtn->setToolTip(QStringLiteral("D1894 ★B"));
  connect(d1894BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1894BBtn);
  auto* d1895BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1895BBtn->setToolTip(QStringLiteral("D1895 ★B"));
  connect(d1895BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1895BBtn);
  auto* d1896BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1896BBtn->setToolTip(QStringLiteral("D1896 ★B"));
  connect(d1896BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1896BBtn);
  auto* d1897BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1897BBtn->setToolTip(QStringLiteral("D1897 ★B"));
  connect(d1897BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1897BBtn);
  auto* d1898BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1898BBtn->setToolTip(QStringLiteral("D1898 ★B"));
  connect(d1898BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1898BBtn);
  auto* d1899BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1899BBtn->setToolTip(QStringLiteral("D1899 ★B"));
  connect(d1899BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1899BBtn);
  auto* d1900BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1900BBtn->setToolTip(QStringLiteral("D1900 ★B"));
  connect(d1900BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1900BBtn);
  auto* d1901BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1901BBtn->setToolTip(QStringLiteral("D1901 ★B"));
  connect(d1901BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1901BBtn);
  auto* d1902BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1902BBtn->setToolTip(QStringLiteral("D1902 ★B"));
  connect(d1902BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1902BBtn);
  auto* d1903BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1903BBtn->setToolTip(QStringLiteral("D1903 ★B"));
  connect(d1903BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1903BBtn);
  auto* d1904BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d1904BBtn->setToolTip(QStringLiteral("D1904 ★B"));
  connect(d1904BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1904BBtn);
  auto* d1905BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d1905BBtn->setToolTip(QStringLiteral("D1905 ★B"));
  connect(d1905BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1905BBtn);
  auto* d1906BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d1906BBtn->setToolTip(QStringLiteral("D1906 ★B"));
  connect(d1906BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1906BBtn);
  auto* d1907BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d1907BBtn->setToolTip(QStringLiteral("D1907 ★B"));
  connect(d1907BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1907BBtn);
  auto* d1908BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d1908BBtn->setToolTip(QStringLiteral("D1908 ★B"));
  connect(d1908BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1908BBtn);
  auto* d1909BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d1909BBtn->setToolTip(QStringLiteral("D1909 ★B"));
  connect(d1909BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1909BBtn);
  auto* d1910BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d1910BBtn->setToolTip(QStringLiteral("D1910 ★B"));
  connect(d1910BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1910BBtn);
  auto* d1911BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d1911BBtn->setToolTip(QStringLiteral("D1911 ★B"));
  connect(d1911BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1911BBtn);
  auto* d1912BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d1912BBtn->setToolTip(QStringLiteral("D1912 ★B"));
  connect(d1912BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1912BBtn);
  auto* d1913BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d1913BBtn->setToolTip(QStringLiteral("D1913 ★B"));
  connect(d1913BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1913BBtn);
  auto* d1914BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d1914BBtn->setToolTip(QStringLiteral("D1914 ★B"));
  connect(d1914BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1914BBtn);
  auto* d1915BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d1915BBtn->setToolTip(QStringLiteral("D1915 ★B"));
  connect(d1915BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1915BBtn);
  auto* d1916BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d1916BBtn->setToolTip(QStringLiteral("D1916 ★B"));
  connect(d1916BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1916BBtn);
  auto* d1917BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d1917BBtn->setToolTip(QStringLiteral("D1917 ★B"));
  connect(d1917BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1917BBtn);
  auto* d1918BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d1918BBtn->setToolTip(QStringLiteral("D1918 ★B"));
  connect(d1918BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1918BBtn);
  auto* d1919BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1919BBtn->setToolTip(QStringLiteral("D1919 ★B"));
  connect(d1919BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1919BBtn);
  auto* d1920BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1920BBtn->setToolTip(QStringLiteral("D1920 ★B"));
  connect(d1920BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1920BBtn);
  auto* d1921BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1921BBtn->setToolTip(QStringLiteral("D1921 ★B"));
  connect(d1921BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1921BBtn);
  auto* d1922BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1922BBtn->setToolTip(QStringLiteral("D1922 ★B"));
  connect(d1922BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1922BBtn);
  auto* d1923BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1923BBtn->setToolTip(QStringLiteral("D1923 ★B"));
  connect(d1923BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1923BBtn);
  auto* d1924BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1924BBtn->setToolTip(QStringLiteral("D1924 ★B"));
  connect(d1924BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1924BBtn);
  auto* d1925BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1925BBtn->setToolTip(QStringLiteral("D1925 ★B"));
  connect(d1925BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1925BBtn);
  auto* d1926BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1926BBtn->setToolTip(QStringLiteral("D1926 ★B"));
  connect(d1926BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1926BBtn);
  auto* d1927BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1927BBtn->setToolTip(QStringLiteral("D1927 ★B"));
  connect(d1927BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1927BBtn);
  auto* d1928BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1928BBtn->setToolTip(QStringLiteral("D1928 ★B"));
  connect(d1928BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1928BBtn);
  auto* d1929BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1929BBtn->setToolTip(QStringLiteral("D1929 ★B"));
  connect(d1929BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1929BBtn);
  auto* d1930BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1930BBtn->setToolTip(QStringLiteral("D1930 ★B"));
  connect(d1930BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1930BBtn);
  auto* d1931BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1931BBtn->setToolTip(QStringLiteral("D1931 ★B"));
  connect(d1931BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1931BBtn);
  auto* d1932BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1932BBtn->setToolTip(QStringLiteral("D1932 ★B"));
  connect(d1932BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1932BBtn);
  auto* d1933BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1933BBtn->setToolTip(QStringLiteral("D1933 ★B"));
  connect(d1933BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1933BBtn);
  auto* d1934BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1934BBtn->setToolTip(QStringLiteral("D1934 ★B"));
  connect(d1934BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1934BBtn);
  auto* d1935BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1935BBtn->setToolTip(QStringLiteral("D1935 ★B"));
  connect(d1935BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1935BBtn);
  auto* d1936BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d1936BBtn->setToolTip(QStringLiteral("D1936 ★B"));
  connect(d1936BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1936BBtn);
  auto* d1937BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d1937BBtn->setToolTip(QStringLiteral("D1937 ★B"));
  connect(d1937BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1937BBtn);
  auto* d1938BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d1938BBtn->setToolTip(QStringLiteral("D1938 ★B"));
  connect(d1938BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1938BBtn);
  auto* d1939BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d1939BBtn->setToolTip(QStringLiteral("D1939 ★B"));
  connect(d1939BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1939BBtn);
  auto* d1940BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d1940BBtn->setToolTip(QStringLiteral("D1940 ★B"));
  connect(d1940BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1940BBtn);
  auto* d1941BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d1941BBtn->setToolTip(QStringLiteral("D1941 ★B"));
  connect(d1941BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1941BBtn);
  auto* d1942BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d1942BBtn->setToolTip(QStringLiteral("D1942 ★B"));
  connect(d1942BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1942BBtn);
  auto* d1943BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d1943BBtn->setToolTip(QStringLiteral("D1943 ★B"));
  connect(d1943BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1943BBtn);
  auto* d1944BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d1944BBtn->setToolTip(QStringLiteral("D1944 ★B"));
  connect(d1944BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1944BBtn);
  auto* d1945BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d1945BBtn->setToolTip(QStringLiteral("D1945 ★B"));
  connect(d1945BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1945BBtn);
  auto* d1946BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d1946BBtn->setToolTip(QStringLiteral("D1946 ★B"));
  connect(d1946BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1946BBtn);
  auto* d1947BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d1947BBtn->setToolTip(QStringLiteral("D1947 ★B"));
  connect(d1947BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1947BBtn);
  auto* d1948BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d1948BBtn->setToolTip(QStringLiteral("D1948 ★B"));
  connect(d1948BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1948BBtn);
  auto* d1949BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d1949BBtn->setToolTip(QStringLiteral("D1949 ★B"));
  connect(d1949BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1949BBtn);
  auto* d1950BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d1950BBtn->setToolTip(QStringLiteral("D1950 ★B"));
  connect(d1950BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1950BBtn);
  auto* d1951BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1951BBtn->setToolTip(QStringLiteral("D1951 ★B"));
  connect(d1951BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1951BBtn);
  auto* d1952BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1952BBtn->setToolTip(QStringLiteral("D1952 ★B"));
  connect(d1952BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1952BBtn);
  auto* d1953BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1953BBtn->setToolTip(QStringLiteral("D1953 ★B"));
  connect(d1953BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1953BBtn);
  auto* d1954BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1954BBtn->setToolTip(QStringLiteral("D1954 ★B"));
  connect(d1954BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1954BBtn);
  auto* d1955BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1955BBtn->setToolTip(QStringLiteral("D1955 ★B"));
  connect(d1955BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1955BBtn);
  auto* d1956BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1956BBtn->setToolTip(QStringLiteral("D1956 ★B"));
  connect(d1956BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1956BBtn);
  auto* d1957BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1957BBtn->setToolTip(QStringLiteral("D1957 ★B"));
  connect(d1957BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1957BBtn);
  auto* d1958BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1958BBtn->setToolTip(QStringLiteral("D1958 ★B"));
  connect(d1958BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1958BBtn);
  auto* d1959BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1959BBtn->setToolTip(QStringLiteral("D1959 ★B"));
  connect(d1959BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1959BBtn);
  auto* d1960BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1960BBtn->setToolTip(QStringLiteral("D1960 ★B"));
  connect(d1960BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1960BBtn);
  auto* d1961BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1961BBtn->setToolTip(QStringLiteral("D1961 ★B"));
  connect(d1961BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1961BBtn);
  auto* d1962BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1962BBtn->setToolTip(QStringLiteral("D1962 ★B"));
  connect(d1962BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1962BBtn);
  auto* d1963BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1963BBtn->setToolTip(QStringLiteral("D1963 ★B"));
  connect(d1963BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1963BBtn);
  auto* d1964BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1964BBtn->setToolTip(QStringLiteral("D1964 ★B"));
  connect(d1964BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1964BBtn);
  auto* d1965BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1965BBtn->setToolTip(QStringLiteral("D1965 ★B"));
  connect(d1965BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1965BBtn);
  auto* d1966BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1966BBtn->setToolTip(QStringLiteral("D1966 ★B"));
  connect(d1966BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1966BBtn);
  auto* d1967BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1967BBtn->setToolTip(QStringLiteral("D1967 ★B"));
  connect(d1967BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1967BBtn);
  auto* d1968BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d1968BBtn->setToolTip(QStringLiteral("D1968 ★B"));
  connect(d1968BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1968BBtn);
  auto* d1969BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d1969BBtn->setToolTip(QStringLiteral("D1969 ★B"));
  connect(d1969BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1969BBtn);
  auto* d1970BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d1970BBtn->setToolTip(QStringLiteral("D1970 ★B"));
  connect(d1970BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1970BBtn);
  auto* d1971BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d1971BBtn->setToolTip(QStringLiteral("D1971 ★B"));
  connect(d1971BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1971BBtn);
  auto* d1972BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d1972BBtn->setToolTip(QStringLiteral("D1972 ★B"));
  connect(d1972BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1972BBtn);
  auto* d1973BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d1973BBtn->setToolTip(QStringLiteral("D1973 ★B"));
  connect(d1973BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1973BBtn);
  auto* d1974BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d1974BBtn->setToolTip(QStringLiteral("D1974 ★B"));
  connect(d1974BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1974BBtn);
  auto* d1975BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d1975BBtn->setToolTip(QStringLiteral("D1975 ★B"));
  connect(d1975BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1975BBtn);
  auto* d1976BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d1976BBtn->setToolTip(QStringLiteral("D1976 ★B"));
  connect(d1976BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1976BBtn);
  auto* d1977BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d1977BBtn->setToolTip(QStringLiteral("D1977 ★B"));
  connect(d1977BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1977BBtn);
  auto* d1978BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d1978BBtn->setToolTip(QStringLiteral("D1978 ★B"));
  connect(d1978BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1978BBtn);
  auto* d1979BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d1979BBtn->setToolTip(QStringLiteral("D1979 ★B"));
  connect(d1979BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1979BBtn);
  auto* d1980BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d1980BBtn->setToolTip(QStringLiteral("D1980 ★B"));
  connect(d1980BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1980BBtn);
  auto* d1981BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d1981BBtn->setToolTip(QStringLiteral("D1981 ★B"));
  connect(d1981BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1981BBtn);
  auto* d1982BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d1982BBtn->setToolTip(QStringLiteral("D1982 ★B"));
  connect(d1982BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1982BBtn);
  auto* d1983BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d1983BBtn->setToolTip(QStringLiteral("D1983 ★B"));
  connect(d1983BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1983BBtn);
  auto* d1984BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d1984BBtn->setToolTip(QStringLiteral("D1984 ★B"));
  connect(d1984BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1984BBtn);
  auto* d1985BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d1985BBtn->setToolTip(QStringLiteral("D1985 ★B"));
  connect(d1985BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1985BBtn);
  auto* d1986BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d1986BBtn->setToolTip(QStringLiteral("D1986 ★B"));
  connect(d1986BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1986BBtn);
  auto* d1987BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d1987BBtn->setToolTip(QStringLiteral("D1987 ★B"));
  connect(d1987BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1987BBtn);
  auto* d1988BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d1988BBtn->setToolTip(QStringLiteral("D1988 ★B"));
  connect(d1988BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1988BBtn);
  auto* d1989BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d1989BBtn->setToolTip(QStringLiteral("D1989 ★B"));
  connect(d1989BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1989BBtn);
  auto* d1990BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d1990BBtn->setToolTip(QStringLiteral("D1990 ★B"));
  connect(d1990BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1990BBtn);
  auto* d1991BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d1991BBtn->setToolTip(QStringLiteral("D1991 ★B"));
  connect(d1991BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1991BBtn);
  auto* d1992BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d1992BBtn->setToolTip(QStringLiteral("D1992 ★B"));
  connect(d1992BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1992BBtn);
  auto* d1993BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d1993BBtn->setToolTip(QStringLiteral("D1993 ★B"));
  connect(d1993BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1993BBtn);
  auto* d1994BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d1994BBtn->setToolTip(QStringLiteral("D1994 ★B"));
  connect(d1994BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1994BBtn);
  auto* d1995BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d1995BBtn->setToolTip(QStringLiteral("D1995 ★B"));
  connect(d1995BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1995BBtn);
  auto* d1996BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d1996BBtn->setToolTip(QStringLiteral("D1996 ★B"));
  connect(d1996BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1996BBtn);
  auto* d1997BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d1997BBtn->setToolTip(QStringLiteral("D1997 ★B"));
  connect(d1997BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1997BBtn);
  auto* d1998BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d1998BBtn->setToolTip(QStringLiteral("D1998 ★B"));
  connect(d1998BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1998BBtn);
  auto* d1999BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d1999BBtn->setToolTip(QStringLiteral("D1999 ★B"));
  connect(d1999BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d1999BBtn);
  auto* d2000BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d2000BBtn->setToolTip(QStringLiteral("D2000 ★B"));
  connect(d2000BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2000BBtn);
  auto* d2001BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d2001BBtn->setToolTip(QStringLiteral("D2001 ★B"));
  connect(d2001BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2001BBtn);
  auto* d2002BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d2002BBtn->setToolTip(QStringLiteral("D2002 ★B"));
  connect(d2002BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2002BBtn);
  auto* d2003BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d2003BBtn->setToolTip(QStringLiteral("D2003 ★B"));
  connect(d2003BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2003BBtn);
  auto* d2004BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d2004BBtn->setToolTip(QStringLiteral("D2004 ★B"));
  connect(d2004BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2004BBtn);
  auto* d2005BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d2005BBtn->setToolTip(QStringLiteral("D2005 ★B"));
  connect(d2005BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2005BBtn);
  auto* d2006BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d2006BBtn->setToolTip(QStringLiteral("D2006 ★B"));
  connect(d2006BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2006BBtn);
  auto* d2007BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d2007BBtn->setToolTip(QStringLiteral("D2007 ★B"));
  connect(d2007BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2007BBtn);
  auto* d2008BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d2008BBtn->setToolTip(QStringLiteral("D2008 ★B"));
  connect(d2008BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2008BBtn);
  auto* d2009BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d2009BBtn->setToolTip(QStringLiteral("D2009 ★B"));
  connect(d2009BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2009BBtn);
  auto* d2010BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d2010BBtn->setToolTip(QStringLiteral("D2010 ★B"));
  connect(d2010BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2010BBtn);
  auto* d2011BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d2011BBtn->setToolTip(QStringLiteral("D2011 ★B"));
  connect(d2011BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2011BBtn);
  auto* d2012BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d2012BBtn->setToolTip(QStringLiteral("D2012 ★B"));
  connect(d2012BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2012BBtn);
  auto* d2013BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d2013BBtn->setToolTip(QStringLiteral("D2013 ★B"));
  connect(d2013BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2013BBtn);
  auto* d2014BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d2014BBtn->setToolTip(QStringLiteral("D2014 ★B"));
  connect(d2014BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2014BBtn);
  auto* d2015BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d2015BBtn->setToolTip(QStringLiteral("D2015 ★B"));
  connect(d2015BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2015BBtn);
  auto* d2016BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d2016BBtn->setToolTip(QStringLiteral("D2016 ★B"));
  connect(d2016BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2016BBtn);
  auto* d2017BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d2017BBtn->setToolTip(QStringLiteral("D2017 ★B"));
  connect(d2017BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2017BBtn);
  auto* d2018BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d2018BBtn->setToolTip(QStringLiteral("D2018 ★B"));
  connect(d2018BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2018BBtn);
  auto* d2019BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d2019BBtn->setToolTip(QStringLiteral("D2019 ★B"));
  connect(d2019BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2019BBtn);
  auto* d2020BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d2020BBtn->setToolTip(QStringLiteral("D2020 ★B"));
  connect(d2020BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2020BBtn);
  auto* d2021BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d2021BBtn->setToolTip(QStringLiteral("D2021 ★B"));
  connect(d2021BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2021BBtn);
  auto* d2022BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d2022BBtn->setToolTip(QStringLiteral("D2022 ★B"));
  connect(d2022BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2022BBtn);
  auto* d2023BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d2023BBtn->setToolTip(QStringLiteral("D2023 ★B"));
  connect(d2023BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2023BBtn);
  auto* d2024BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d2024BBtn->setToolTip(QStringLiteral("D2024 ★B"));
  connect(d2024BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2024BBtn);
  auto* d2025BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d2025BBtn->setToolTip(QStringLiteral("D2025 ★B"));
  connect(d2025BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2025BBtn);
  auto* d2026BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d2026BBtn->setToolTip(QStringLiteral("D2026 ★B"));
  connect(d2026BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2026BBtn);
  auto* d2027BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d2027BBtn->setToolTip(QStringLiteral("D2027 ★B"));
  connect(d2027BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2027BBtn);
  auto* d2028BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d2028BBtn->setToolTip(QStringLiteral("D2028 ★B"));
  connect(d2028BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2028BBtn);
  auto* d2029BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d2029BBtn->setToolTip(QStringLiteral("D2029 ★B"));
  connect(d2029BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2029BBtn);
  auto* d2030BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d2030BBtn->setToolTip(QStringLiteral("D2030 ★B"));
  connect(d2030BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2030BBtn);
  auto* d2031BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d2031BBtn->setToolTip(QStringLiteral("D2031 ★B"));
  connect(d2031BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2031BBtn);
  auto* d2032BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d2032BBtn->setToolTip(QStringLiteral("D2032 ★B"));
  connect(d2032BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2032BBtn);
  auto* d2033BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d2033BBtn->setToolTip(QStringLiteral("D2033 ★B"));
  connect(d2033BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2033BBtn);
  auto* d2034BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d2034BBtn->setToolTip(QStringLiteral("D2034 ★B"));
  connect(d2034BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2034BBtn);
  auto* d2035BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d2035BBtn->setToolTip(QStringLiteral("D2035 ★B"));
  connect(d2035BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2035BBtn);
  auto* d2036BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d2036BBtn->setToolTip(QStringLiteral("D2036 ★B"));
  connect(d2036BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2036BBtn);
  auto* d2037BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d2037BBtn->setToolTip(QStringLiteral("D2037 ★B"));
  connect(d2037BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2037BBtn);
  auto* d2038BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d2038BBtn->setToolTip(QStringLiteral("D2038 ★B"));
  connect(d2038BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2038BBtn);
  auto* d2039BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d2039BBtn->setToolTip(QStringLiteral("D2039 ★B"));
  connect(d2039BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2039BBtn);
  auto* d2040BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d2040BBtn->setToolTip(QStringLiteral("D2040 ★B"));
  connect(d2040BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2040BBtn);
  auto* d2041BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d2041BBtn->setToolTip(QStringLiteral("D2041 ★B"));
  connect(d2041BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2041BBtn);
  auto* d2042BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d2042BBtn->setToolTip(QStringLiteral("D2042 ★B"));
  connect(d2042BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2042BBtn);
  auto* d2043BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d2043BBtn->setToolTip(QStringLiteral("D2043 ★B"));
  connect(d2043BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2043BBtn);
  auto* d2044BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d2044BBtn->setToolTip(QStringLiteral("D2044 ★B"));
  connect(d2044BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2044BBtn);
  auto* d2045BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d2045BBtn->setToolTip(QStringLiteral("D2045 ★B"));
  connect(d2045BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2045BBtn);
  auto* d2046BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d2046BBtn->setToolTip(QStringLiteral("D2046 ★B"));
  connect(d2046BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2046BBtn);
  auto* d2047BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d2047BBtn->setToolTip(QStringLiteral("D2047 ★B"));
  connect(d2047BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2047BBtn);
  auto* d2048BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d2048BBtn->setToolTip(QStringLiteral("D2048 ★B"));
  connect(d2048BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2048BBtn);
  auto* d2049BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d2049BBtn->setToolTip(QStringLiteral("D2049 ★B"));
  connect(d2049BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2049BBtn);
  auto* d2050BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d2050BBtn->setToolTip(QStringLiteral("D2050 ★B"));
  connect(d2050BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2050BBtn);
  auto* d2051BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d2051BBtn->setToolTip(QStringLiteral("D2051 ★B"));
  connect(d2051BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2051BBtn);
  auto* d2052BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d2052BBtn->setToolTip(QStringLiteral("D2052 ★B"));
  connect(d2052BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2052BBtn);
  auto* d2053BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d2053BBtn->setToolTip(QStringLiteral("D2053 ★B"));
  connect(d2053BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2053BBtn);
  auto* d2054BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d2054BBtn->setToolTip(QStringLiteral("D2054 ★B"));
  connect(d2054BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2054BBtn);
  auto* d2055BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d2055BBtn->setToolTip(QStringLiteral("D2055 ★B"));
  connect(d2055BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2055BBtn);
  auto* d2056BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d2056BBtn->setToolTip(QStringLiteral("D2056 ★B"));
  connect(d2056BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2056BBtn);
  auto* d2057BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d2057BBtn->setToolTip(QStringLiteral("D2057 ★B"));
  connect(d2057BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2057BBtn);
  auto* d2058BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d2058BBtn->setToolTip(QStringLiteral("D2058 ★B"));
  connect(d2058BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2058BBtn);
  auto* d2059BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d2059BBtn->setToolTip(QStringLiteral("D2059 ★B"));
  connect(d2059BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2059BBtn);
  auto* d2060BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d2060BBtn->setToolTip(QStringLiteral("D2060 ★B"));
  connect(d2060BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2060BBtn);
  auto* d2061BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d2061BBtn->setToolTip(QStringLiteral("D2061 ★B"));
  connect(d2061BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2061BBtn);
  auto* d2062BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d2062BBtn->setToolTip(QStringLiteral("D2062 ★B"));
  connect(d2062BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2062BBtn);
  auto* d2063BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d2063BBtn->setToolTip(QStringLiteral("D2063 ★B"));
  connect(d2063BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2063BBtn);
  auto* d2064BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d2064BBtn->setToolTip(QStringLiteral("D2064 ★B"));
  connect(d2064BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2064BBtn);
  auto* d2065BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d2065BBtn->setToolTip(QStringLiteral("D2065 ★B"));
  connect(d2065BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2065BBtn);
  auto* d2066BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d2066BBtn->setToolTip(QStringLiteral("D2066 ★B"));
  connect(d2066BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2066BBtn);
  auto* d2067BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d2067BBtn->setToolTip(QStringLiteral("D2067 ★B"));
  connect(d2067BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2067BBtn);
  auto* d2068BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d2068BBtn->setToolTip(QStringLiteral("D2068 ★B"));
  connect(d2068BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2068BBtn);
  auto* d2069BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d2069BBtn->setToolTip(QStringLiteral("D2069 ★B"));
  connect(d2069BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2069BBtn);
  auto* d2070BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d2070BBtn->setToolTip(QStringLiteral("D2070 ★B"));
  connect(d2070BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2070BBtn);
  auto* d2071BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d2071BBtn->setToolTip(QStringLiteral("D2071 ★B"));
  connect(d2071BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2071BBtn);
  auto* d2072BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d2072BBtn->setToolTip(QStringLiteral("D2072 ★B"));
  connect(d2072BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2072BBtn);
  auto* d2073BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d2073BBtn->setToolTip(QStringLiteral("D2073 ★B"));
  connect(d2073BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2073BBtn);
  auto* d2074BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d2074BBtn->setToolTip(QStringLiteral("D2074 ★B"));
  connect(d2074BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2074BBtn);
  auto* d2075BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d2075BBtn->setToolTip(QStringLiteral("D2075 ★B"));
  connect(d2075BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2075BBtn);
  auto* d2076BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d2076BBtn->setToolTip(QStringLiteral("D2076 ★B"));
  connect(d2076BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2076BBtn);
  auto* d2077BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d2077BBtn->setToolTip(QStringLiteral("D2077 ★B"));
  connect(d2077BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2077BBtn);
  auto* d2078BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d2078BBtn->setToolTip(QStringLiteral("D2078 ★B"));
  connect(d2078BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2078BBtn);
  auto* d2079BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d2079BBtn->setToolTip(QStringLiteral("D2079 ★B"));
  connect(d2079BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2079BBtn);
  auto* d2080BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d2080BBtn->setToolTip(QStringLiteral("D2080 ★B"));
  connect(d2080BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2080BBtn);
  auto* d2081BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d2081BBtn->setToolTip(QStringLiteral("D2081 ★B"));
  connect(d2081BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2081BBtn);
  auto* d2082BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d2082BBtn->setToolTip(QStringLiteral("D2082 ★B"));
  connect(d2082BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2082BBtn);
  auto* d2083BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d2083BBtn->setToolTip(QStringLiteral("D2083 ★B"));
  connect(d2083BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2083BBtn);
  auto* d2084BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d2084BBtn->setToolTip(QStringLiteral("D2084 ★B"));
  connect(d2084BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2084BBtn);
  auto* d2085BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d2085BBtn->setToolTip(QStringLiteral("D2085 ★B"));
  connect(d2085BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2085BBtn);
  auto* d2086BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d2086BBtn->setToolTip(QStringLiteral("D2086 ★B"));
  connect(d2086BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2086BBtn);
  auto* d2087BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d2087BBtn->setToolTip(QStringLiteral("D2087 ★B"));
  connect(d2087BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2087BBtn);
  auto* d2088BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d2088BBtn->setToolTip(QStringLiteral("D2088 ★B"));
  connect(d2088BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2088BBtn);
  auto* d2089BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d2089BBtn->setToolTip(QStringLiteral("D2089 ★B"));
  connect(d2089BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2089BBtn);
  auto* d2090BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d2090BBtn->setToolTip(QStringLiteral("D2090 ★B"));
  connect(d2090BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2090BBtn);
  auto* d2091BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d2091BBtn->setToolTip(QStringLiteral("D2091 ★B"));
  connect(d2091BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2091BBtn);
  auto* d2092BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d2092BBtn->setToolTip(QStringLiteral("D2092 ★B"));
  connect(d2092BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2092BBtn);
  auto* d2093BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d2093BBtn->setToolTip(QStringLiteral("D2093 ★B"));
  connect(d2093BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2093BBtn);
  auto* d2094BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d2094BBtn->setToolTip(QStringLiteral("D2094 ★B"));
  connect(d2094BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2094BBtn);
  auto* d2095BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d2095BBtn->setToolTip(QStringLiteral("D2095 ★B"));
  connect(d2095BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2095BBtn);
  auto* d2096BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d2096BBtn->setToolTip(QStringLiteral("D2096 ★B"));
  connect(d2096BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2096BBtn);
  auto* d2097BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d2097BBtn->setToolTip(QStringLiteral("D2097 ★B"));
  connect(d2097BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2097BBtn);
  auto* d2098BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d2098BBtn->setToolTip(QStringLiteral("D2098 ★B"));
  connect(d2098BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2098BBtn);
  auto* d2099BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d2099BBtn->setToolTip(QStringLiteral("D2099 ★B"));
  connect(d2099BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2099BBtn);
  auto* d2100BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d2100BBtn->setToolTip(QStringLiteral("D2100 ★B"));
  connect(d2100BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2100BBtn);
  auto* d2101BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d2101BBtn->setToolTip(QStringLiteral("D2101 ★B"));
  connect(d2101BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2101BBtn);
  auto* d2102BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d2102BBtn->setToolTip(QStringLiteral("D2102 ★B"));
  connect(d2102BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2102BBtn);
  auto* d2103BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d2103BBtn->setToolTip(QStringLiteral("D2103 ★B"));
  connect(d2103BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2103BBtn);
  auto* d2104BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d2104BBtn->setToolTip(QStringLiteral("D2104 ★B"));
  connect(d2104BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2104BBtn);
  auto* d2105BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d2105BBtn->setToolTip(QStringLiteral("D2105 ★B"));
  connect(d2105BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2105BBtn);
  auto* d2106BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d2106BBtn->setToolTip(QStringLiteral("D2106 ★B"));
  connect(d2106BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2106BBtn);
  auto* d2107BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d2107BBtn->setToolTip(QStringLiteral("D2107 ★B"));
  connect(d2107BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2107BBtn);
  auto* d2108BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d2108BBtn->setToolTip(QStringLiteral("D2108 ★B"));
  connect(d2108BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2108BBtn);
  auto* d2109BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d2109BBtn->setToolTip(QStringLiteral("D2109 ★B"));
  connect(d2109BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2109BBtn);
  auto* d2110BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d2110BBtn->setToolTip(QStringLiteral("D2110 ★B"));
  connect(d2110BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2110BBtn);
  auto* d2111BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d2111BBtn->setToolTip(QStringLiteral("D2111 ★B"));
  connect(d2111BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2111BBtn);
  auto* d2112BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d2112BBtn->setToolTip(QStringLiteral("D2112 ★B"));
  connect(d2112BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2112BBtn);
  auto* d2113BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d2113BBtn->setToolTip(QStringLiteral("D2113 ★B"));
  connect(d2113BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2113BBtn);
  auto* d2114BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d2114BBtn->setToolTip(QStringLiteral("D2114 ★B"));
  connect(d2114BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2114BBtn);
  auto* d2115BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d2115BBtn->setToolTip(QStringLiteral("D2115 ★B"));
  connect(d2115BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2115BBtn);
  auto* d2116BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d2116BBtn->setToolTip(QStringLiteral("D2116 ★B"));
  connect(d2116BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2116BBtn);
  auto* d2117BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d2117BBtn->setToolTip(QStringLiteral("D2117 ★B"));
  connect(d2117BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2117BBtn);
  auto* d2118BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d2118BBtn->setToolTip(QStringLiteral("D2118 ★B"));
  connect(d2118BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2118BBtn);
  auto* d2119BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d2119BBtn->setToolTip(QStringLiteral("D2119 ★B"));
  connect(d2119BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2119BBtn);
  auto* d2120BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d2120BBtn->setToolTip(QStringLiteral("D2120 ★B"));
  connect(d2120BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2120BBtn);
  auto* d2121BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d2121BBtn->setToolTip(QStringLiteral("D2121 ★B"));
  connect(d2121BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2121BBtn);
  auto* d2122BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d2122BBtn->setToolTip(QStringLiteral("D2122 ★B"));
  connect(d2122BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2122BBtn);
  auto* d2123BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d2123BBtn->setToolTip(QStringLiteral("D2123 ★B"));
  connect(d2123BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2123BBtn);
  auto* d2124BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d2124BBtn->setToolTip(QStringLiteral("D2124 ★B"));
  connect(d2124BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2124BBtn);
  auto* d2125BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d2125BBtn->setToolTip(QStringLiteral("D2125 ★B"));
  connect(d2125BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2125BBtn);
  auto* d2126BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d2126BBtn->setToolTip(QStringLiteral("D2126 ★B"));
  connect(d2126BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2126BBtn);
  auto* d2127BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d2127BBtn->setToolTip(QStringLiteral("D2127 ★B"));
  connect(d2127BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2127BBtn);
  auto* d2128BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d2128BBtn->setToolTip(QStringLiteral("D2128 ★B"));
  connect(d2128BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2128BBtn);
  auto* d2129BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d2129BBtn->setToolTip(QStringLiteral("D2129 ★B"));
  connect(d2129BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2129BBtn);
  auto* d2130BBtn = new QPushButton(QStringLiteral("仅无备注无组Ⅻ"), this);
  d2130BBtn->setToolTip(QStringLiteral("D2130 ★B"));
  connect(d2130BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedUngroupedOnlyBox_) tableUndescribedUngroupedOnlyBox_->setChecked(!tableUndescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2130BBtn);
  auto* d2131BBtn = new QPushButton(QStringLiteral("仅冻且有指针Ⅻ"), this);
  d2131BBtn->setToolTip(QStringLiteral("D2131 ★B"));
  connect(d2131BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenPointerOnlyBox_) tableFrozenPointerOnlyBox_->setChecked(!tableFrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2131BBtn);
  auto* d2132BBtn = new QPushButton(QStringLiteral("仅未冻有指针Ⅻ"), this);
  d2132BBtn->setToolTip(QStringLiteral("D2132 ★B"));
  connect(d2132BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenPointerOnlyBox_) tableUnfrozenPointerOnlyBox_->setChecked(!tableUnfrozenPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2132BBtn);
  auto* d2133BBtn = new QPushButton(QStringLiteral("仅未冻无指针Ⅻ"), this);
  d2133BBtn->setToolTip(QStringLiteral("D2133 ★B"));
  connect(d2133BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenNonPointerOnlyBox_) tableUnfrozenNonPointerOnlyBox_->setChecked(!tableUnfrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2133BBtn);
  auto* d2134BBtn = new QPushButton(QStringLiteral("仅冻且无指针Ⅻ"), this);
  d2134BBtn->setToolTip(QStringLiteral("D2134 ★B"));
  connect(d2134BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenNonPointerOnlyBox_) tableFrozenNonPointerOnlyBox_->setChecked(!tableFrozenNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2134BBtn);
  auto* d2135BBtn = new QPushButton(QStringLiteral("仅有组有指针Ⅻ"), this);
  d2135BBtn->setToolTip(QStringLiteral("D2135 ★B"));
  connect(d2135BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedPointerOnlyBox_) tableGroupedPointerOnlyBox_->setChecked(!tableGroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2135BBtn);
  auto* d2136BBtn = new QPushButton(QStringLiteral("仅有备注有指针Ⅻ"), this);
  d2136BBtn->setToolTip(QStringLiteral("D2136 ★B"));
  connect(d2136BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedPointerOnlyBox_) tableDescribedPointerOnlyBox_->setChecked(!tableDescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2136BBtn);
  auto* d2137BBtn = new QPushButton(QStringLiteral("仅无备注有指针Ⅻ"), this);
  d2137BBtn->setToolTip(QStringLiteral("D2137 ★B"));
  connect(d2137BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedPointerOnlyBox_) tableUndescribedPointerOnlyBox_->setChecked(!tableUndescribedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2137BBtn);
  auto* d2138BBtn = new QPushButton(QStringLiteral("仅无组有指针Ⅻ"), this);
  d2138BBtn->setToolTip(QStringLiteral("D2138 ★B"));
  connect(d2138BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedPointerOnlyBox_) tableUngroupedPointerOnlyBox_->setChecked(!tableUngroupedPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2138BBtn);
  auto* d2139BBtn = new QPushButton(QStringLiteral("仅无组无指针Ⅻ"), this);
  d2139BBtn->setToolTip(QStringLiteral("D2139 ★B"));
  connect(d2139BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedNonPointerOnlyBox_) tableUngroupedNonPointerOnlyBox_->setChecked(!tableUngroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2139BBtn);
  auto* d2140BBtn = new QPushButton(QStringLiteral("仅有组无指针Ⅻ"), this);
  d2140BBtn->setToolTip(QStringLiteral("D2140 ★B"));
  connect(d2140BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedNonPointerOnlyBox_) tableGroupedNonPointerOnlyBox_->setChecked(!tableGroupedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2140BBtn);
  auto* d2141BBtn = new QPushButton(QStringLiteral("仅有备注无指针Ⅻ"), this);
  d2141BBtn->setToolTip(QStringLiteral("D2141 ★B"));
  connect(d2141BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedNonPointerOnlyBox_) tableDescribedNonPointerOnlyBox_->setChecked(!tableDescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2141BBtn);
  auto* d2142BBtn = new QPushButton(QStringLiteral("仅无备注无指针Ⅻ"), this);
  d2142BBtn->setToolTip(QStringLiteral("D2142 ★B"));
  connect(d2142BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedNonPointerOnlyBox_) tableUndescribedNonPointerOnlyBox_->setChecked(!tableUndescribedNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2142BBtn);
  auto* d2143BBtn = new QPushButton(QStringLiteral("仅冻Ⅻ"), this);
  d2143BBtn->setToolTip(QStringLiteral("D2143 ★B"));
  connect(d2143BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenOnlyBox_) tableFrozenOnlyBox_->setChecked(!tableFrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2143BBtn);
  auto* d2144BBtn = new QPushButton(QStringLiteral("仅未冻Ⅻ"), this);
  d2144BBtn->setToolTip(QStringLiteral("D2144 ★B"));
  connect(d2144BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenOnlyBox_) tableUnfrozenOnlyBox_->setChecked(!tableUnfrozenOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2144BBtn);
  auto* d2145BBtn = new QPushButton(QStringLiteral("仅有组Ⅻ"), this);
  d2145BBtn->setToolTip(QStringLiteral("D2145 ★B"));
  connect(d2145BBtn, &QPushButton::clicked, this, [this]() {
    if (tableGroupedOnlyBox_) tableGroupedOnlyBox_->setChecked(!tableGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2145BBtn);
  auto* d2146BBtn = new QPushButton(QStringLiteral("仅无组Ⅻ"), this);
  d2146BBtn->setToolTip(QStringLiteral("D2146 ★B"));
  connect(d2146BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUngroupedOnlyBox_) tableUngroupedOnlyBox_->setChecked(!tableUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2146BBtn);
  auto* d2147BBtn = new QPushButton(QStringLiteral("仅有备注Ⅻ"), this);
  d2147BBtn->setToolTip(QStringLiteral("D2147 ★B"));
  connect(d2147BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedOnlyBox_) tableDescribedOnlyBox_->setChecked(!tableDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2147BBtn);
  auto* d2148BBtn = new QPushButton(QStringLiteral("仅无备注Ⅻ"), this);
  d2148BBtn->setToolTip(QStringLiteral("D2148 ★B"));
  connect(d2148BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedOnlyBox_) tableUndescribedOnlyBox_->setChecked(!tableUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2148BBtn);
  auto* d2149BBtn = new QPushButton(QStringLiteral("仅有指针Ⅻ"), this);
  d2149BBtn->setToolTip(QStringLiteral("D2149 ★B"));
  connect(d2149BBtn, &QPushButton::clicked, this, [this]() {
    if (tablePtrOnlyBox_) tablePtrOnlyBox_->setChecked(!tablePtrOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2149BBtn);
  auto* d2150BBtn = new QPushButton(QStringLiteral("仅无指针Ⅻ"), this);
  d2150BBtn->setToolTip(QStringLiteral("D2150 ★B"));
  connect(d2150BBtn, &QPushButton::clicked, this, [this]() {
    if (tableNonPointerOnlyBox_) tableNonPointerOnlyBox_->setChecked(!tableNonPointerOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2150BBtn);
  auto* d2151BBtn = new QPushButton(QStringLiteral("仅冻且有组Ⅻ"), this);
  d2151BBtn->setToolTip(QStringLiteral("D2151 ★B"));
  connect(d2151BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenGroupedOnlyBox_) tableFrozenGroupedOnlyBox_->setChecked(!tableFrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2151BBtn);
  auto* d2152BBtn = new QPushButton(QStringLiteral("仅冻且有备注Ⅻ"), this);
  d2152BBtn->setToolTip(QStringLiteral("D2152 ★B"));
  connect(d2152BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenDescribedOnlyBox_) tableFrozenDescribedOnlyBox_->setChecked(!tableFrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2152BBtn);
  auto* d2153BBtn = new QPushButton(QStringLiteral("仅冻且无备注Ⅻ"), this);
  d2153BBtn->setToolTip(QStringLiteral("D2153 ★B"));
  connect(d2153BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUndescribedOnlyBox_) tableFrozenUndescribedOnlyBox_->setChecked(!tableFrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2153BBtn);
  auto* d2154BBtn = new QPushButton(QStringLiteral("仅冻且无组Ⅻ"), this);
  d2154BBtn->setToolTip(QStringLiteral("D2154 ★B"));
  connect(d2154BBtn, &QPushButton::clicked, this, [this]() {
    if (tableFrozenUngroupedOnlyBox_) tableFrozenUngroupedOnlyBox_->setChecked(!tableFrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2154BBtn);
  auto* d2155BBtn = new QPushButton(QStringLiteral("仅未冻无组Ⅻ"), this);
  d2155BBtn->setToolTip(QStringLiteral("D2155 ★B"));
  connect(d2155BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUngroupedOnlyBox_) tableUnfrozenUngroupedOnlyBox_->setChecked(!tableUnfrozenUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2155BBtn);
  auto* d2156BBtn = new QPushButton(QStringLiteral("仅未冻有组Ⅻ"), this);
  d2156BBtn->setToolTip(QStringLiteral("D2156 ★B"));
  connect(d2156BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenGroupedOnlyBox_) tableUnfrozenGroupedOnlyBox_->setChecked(!tableUnfrozenGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2156BBtn);
  auto* d2157BBtn = new QPushButton(QStringLiteral("仅未冻有备注Ⅻ"), this);
  d2157BBtn->setToolTip(QStringLiteral("D2157 ★B"));
  connect(d2157BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenDescribedOnlyBox_) tableUnfrozenDescribedOnlyBox_->setChecked(!tableUnfrozenDescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2157BBtn);
  auto* d2158BBtn = new QPushButton(QStringLiteral("仅未冻无备注Ⅻ"), this);
  d2158BBtn->setToolTip(QStringLiteral("D2158 ★B"));
  connect(d2158BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUnfrozenUndescribedOnlyBox_) tableUnfrozenUndescribedOnlyBox_->setChecked(!tableUnfrozenUndescribedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2158BBtn);
  auto* d2159BBtn = new QPushButton(QStringLiteral("仅有备注有组Ⅻ"), this);
  d2159BBtn->setToolTip(QStringLiteral("D2159 ★B"));
  connect(d2159BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedGroupedOnlyBox_) tableDescribedGroupedOnlyBox_->setChecked(!tableDescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2159BBtn);
  auto* d2160BBtn = new QPushButton(QStringLiteral("仅无备注有组Ⅻ"), this);
  d2160BBtn->setToolTip(QStringLiteral("D2160 ★B"));
  connect(d2160BBtn, &QPushButton::clicked, this, [this]() {
    if (tableUndescribedGroupedOnlyBox_) tableUndescribedGroupedOnlyBox_->setChecked(!tableUndescribedGroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2160BBtn);
  auto* d2161BBtn = new QPushButton(QStringLiteral("仅有备注无组Ⅻ"), this);
  d2161BBtn->setToolTip(QStringLiteral("D2161 ★B"));
  connect(d2161BBtn, &QPushButton::clicked, this, [this]() {
    if (tableDescribedUngroupedOnlyBox_) tableDescribedUngroupedOnlyBox_->setChecked(!tableDescribedUngroupedOnlyBox_->isChecked());
    applyTableFilter();
  });
  addTableMenuBtn(d2161BBtn);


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
  auto* descRow = new QHBoxLayout();
  auto* descBtn = new QPushButton(QStringLiteral("设备注"), this);
  descBtn->setToolTip(QStringLiteral("给选中行写备注；留空则清除"));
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
  pasteDescBtn->setToolTip(QStringLiteral("用剪贴板文字当选中行的备注"));
  connect(pasteDescBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit pasteDescriptionRequested(idx);
  });
  addTableMenuBtn(descBtn);
  addTableMenuBtn(pasteDescBtn);
  auto* clearDescBtn = new QPushButton(QStringLiteral("清全部备注"), this);
  clearDescBtn->setToolTip(QStringLiteral("确认后清除全部行的备注（不删行）"));
  connect(clearDescBtn, &QPushButton::clicked, this,
          [this]() { emit tableClearDescriptionsRequested(); });
  addTableMenuBtn(clearDescBtn);
  auto* copyDescAddrBtn = new QPushButton(QStringLiteral("复制有备注址"), this);
  copyDescAddrBtn->setToolTip(QStringLiteral("复制有备注行的有效地址"));
  connect(copyDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyDescribedAddressesRequested(); });
  addTableMenuBtn(copyDescAddrBtn);
  auto* copyNoDescAddrBtn = new QPushButton(QStringLiteral("复制无备注址"), this);
  copyNoDescAddrBtn->setToolTip(QStringLiteral("复制没有备注行的有效地址"));
  connect(copyNoDescAddrBtn, &QPushButton::clicked, this,
          [this]() { emit copyUndescribedAddressesRequested(); });
  addTableMenuBtn(copyNoDescAddrBtn);
  auto* rmNoDescBtn = new QPushButton(QStringLiteral("删无备注行"), this);
  rmNoDescBtn->setToolTip(QStringLiteral("确认后删除全部没有备注的行"));
  connect(rmNoDescBtn, &QPushButton::clicked, this,
          [this]() { emit tableRemoveUndescribedRequested(); });
  addTableMenuBtn(rmNoDescBtn);
  auto* childBtn = new QPushButton(QStringLiteral("挂子项"), this);
  childBtn->setToolTip(QStringLiteral("选中父行，输入偏移，挂一层子项"));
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
  auto* ptrBaseBtn = new QPushButton(QStringLiteral("指针基"), this);
  ptrBaseBtn->setToolTip(QStringLiteral("把选中根行标成指针基；子项按 *[父]+偏移"));
  connect(ptrBaseBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tablePointerBaseRequested(idx, true);
  });
  auto* ptrFollowBtn = new QPushButton(QStringLiteral("指针跟随"), this);
  ptrFollowBtn->setToolTip(QStringLiteral("读指针基，刷新下面子项地址"));
  connect(ptrFollowBtn, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) return;
    emit tablePointerFollowRequested(idx);
  });
  auto* ptrRow = new QHBoxLayout();
  ptrRow->addWidget(ptrBaseBtn);
  ptrRow->addWidget(ptrFollowBtn);

  body->addLayout(left, 1);
  body->addLayout(mid, 2);
  body->addLayout(right, 2);
  root->addLayout(body, 1);

  status_ = new QLabel(this);
  status_->hide();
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
      emit selectedResultsAdded(1);
      return;
    }
    if (parsePointerChainLine(text, &base, &off, &target)) {
      emit addPointerChainRequested(base, off, target);
      emit selectedResultsAdded(1);
      return;
    }
    quint64 addr = 0;
    quint64 val = 0;
    if (!parseResultLine(text, &addr, &val)) {
      emit bottomNoticeRequested(QStringLiteral("这一行没有地址"), QString());
      return;
    }
    int w = widthBox_ ? widthBox_->currentIndex() : 2;
    if (text.contains(QStringLiteral("[AOB]")) || text.contains(QStringLiteral("[STR]")))
      w = 0;  // AOB/字符串默认 Byte
    emit addResultToTableRequested(addr, val, w);
    emit selectedResultsAdded(1);
  });
  connect(tableWriteBtn_, &QPushButton::clicked, this, [this]() {
    const int idx = currentTableIndex();
    if (idx < 0) {
      emit bottomNoticeRequested(QStringLiteral("请先选中表行"), QString());
      return;
    }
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
    emit tableRemoveRequested(currentTableIndex());
  });

  hidePageCommandChrome();
  setupObjectContextMenus();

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

void ScanModePage::beginExactHexScan(const QString& hexText, int widthIndex) {
  int w = widthIndex;
  if (w < 0 || w > 3) w = 3;
  if (valueEdit_) valueEdit_->setText(hexText);
  if (firstModeBox_) firstModeBox_->setCurrentIndex(0);
  if (widthBox_) widthBox_->setCurrentIndex(w);
  emit startScanRequested(hexText, w, 0);
}

void ScanModePage::setAttached(bool attached) {
  banner_->setVisible(!attached);
  scanBtn_->setEnabled(attached);
  refreshNextScanButton();
  status_->setText(attached ? QStringLiteral("已附加 · 可开始扫描")
                            : QStringLiteral("请先附加进程"));
}

void ScanModePage::setScanRunning(bool running) {
  scanRunning_ = running;
  scanBtn_->setText(running ? QStringLiteral("取消扫描") : QStringLiteral("开始扫描"));
  refreshNextScanButton();
  if (running)
    status_->setText(QStringLiteral("扫描进行中…"));
  else if (nextScanAllowed_)
    status_->setText(QStringLiteral("有结果 · 可再次扫描或双击入表"));
  else if (banner_ && !banner_->isVisible())
    status_->setText(QStringLiteral("已附加 · 可开始扫描"));
}

void ScanModePage::setNextScanEnabled(bool enabled) {
  nextScanAllowed_ = enabled;
  refreshNextScanButton();
  if (!scanRunning_ && enabled)
    status_->setText(QStringLiteral("有结果 · 可再次扫描或双击入表"));
}

void ScanModePage::refreshFloatRoundChrome() {
  const int wi = widthBox_ ? widthBox_->currentIndex() : 2;
  const bool isFloat = (wi == 4 || wi == 5);
  if (floatRoundHost_) floatRoundHost_->setVisible(isFloat);
  if (!isFloat && floatDigitsSpin_) floatDigitsSpin_->setEnabled(false);
}

void ScanModePage::refreshNextScanButton() {
  nextScanBtn_->setEnabled(!scanRunning_ && nextScanAllowed_ && !banner_->isVisible());
  const bool showNext = nextScanAllowed_;
  if (firstModeBox_) firstModeBox_->setVisible(!showNext);
  if (nextModeBox_) nextModeBox_->setVisible(showNext);
  refreshValuePlaceholder();
}

void ScanModePage::refreshValuePlaceholder() {
  if (!valueEdit_) return;
  const int wi = widthBox_ ? widthBox_->currentIndex() : 2;
  const bool isFloat = (wi == 4 || wi == 5);
  const QString intervalPh = isFloat ? QStringLiteral("区间 · 例 1.0..2.5")
                                     : QStringLiteral("区间 · 例 10..20 或 10-20");
  QString exactPh = QStringLiteral("精确值 · 十进制或 0x");
  if (wi == 5)
    exactPh = QStringLiteral("Double · 例 3.14159");
  else if (wi == 4)
    exactPh = QStringLiteral("Float · 例 3.14");
  if (nextScanAllowed_ && nextModeBox_) {
    switch (nextModeBox_->currentIndex()) {
      case 1:
      case 2:
      case 3:
      case 4:
        valueEdit_->setPlaceholderText(QStringLiteral("相对上次 · 值可空"));
        return;
      case 5:
        valueEdit_->setPlaceholderText(intervalPh);
        return;
      case 6:
        valueEdit_->setPlaceholderText(QStringLiteral("大于 · 填阈值"));
        return;
      case 7:
        valueEdit_->setPlaceholderText(QStringLiteral("小于 · 填阈值"));
        return;
      case 8:
      case 9:
        valueEdit_->setPlaceholderText(QStringLiteral("增减量 X"));
        return;
      case 10:
      case 11:
        valueEdit_->setPlaceholderText(QStringLiteral("增减百分比 · 例 10"));
        return;
      default:
        valueEdit_->setPlaceholderText(exactPh);
        return;
    }
  }
  if (!firstModeBox_) return;
  const int fm = firstModeBox_->currentIndex();
  if (fm == 1)
    valueEdit_->setPlaceholderText(QStringLiteral("未知初始 · 值可空"));
  else if (fm == 2)
    valueEdit_->setPlaceholderText(intervalPh);
  else if (fm == 3)
    valueEdit_->setPlaceholderText(QStringLiteral("大于 · 填阈值"));
  else if (fm == 4)
    valueEdit_->setPlaceholderText(QStringLiteral("小于 · 填阈值"));
  else
    valueEdit_->setPlaceholderText(exactPh);
}

void ScanModePage::setResultsStub(const QStringList& rows) {
  allResultRows_ = rows;
  applyResultsFilter();
}

void ScanModePage::setAobHitHint(int hitCount, const QString& moduleName) {
  const QString scope = moduleName.trimmed().isEmpty()
                            ? QStringLiteral("全进程")
                            : QStringLiteral("限模块 %1").arg(moduleName.trimmed());
  if (status_)
    status_->setText(QStringLiteral("AOB 命中 %1 · %2").arg(hitCount).arg(scope));
  if (resultsCountLabel_) {
    resultsCountLabel_->setText(QStringLiteral("AOB %1 · %2").arg(hitCount).arg(scope));
    resultsCountLabel_->show();
  }
}

void ScanModePage::applyResultsFilter() {
  if (!results_) return;
  results_->clear();
  if (allResultRows_.isEmpty()) {
    results_->addItem(QStringLiteral("（无结果）"));
    if (resultsCountLabel_) resultsCountLabel_->hide();
    return;
  }
  const QString needle = resultsFilterEdit_ ? resultsFilterEdit_->text().trimmed() : QString();
  const bool invert = resultsInvertFilterBox_ && resultsInvertFilterBox_->isChecked();
  QStringList shown;
  if (needle.isEmpty()) {
    shown = allResultRows_;
  } else {
    for (const QString& row : allResultRows_) {
      const bool hit = row.contains(needle, Qt::CaseInsensitive);
      if (invert ? !hit : hit) shown.append(row);
    }
  }
  if (resultsCountLabel_) {
    resultsCountLabel_->setText(
        QStringLiteral("%1 / %2").arg(shown.size()).arg(allResultRows_.size()));
    resultsCountLabel_->show();
  }
  if (shown.isEmpty()) {
    results_->addItem(QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allResultRows_.size()));
  } else {
    results_->addItems(shown);
    focusFirstResult();
  }
}

void ScanModePage::focusFirstResult() {
  if (!results_ || results_->count() == 0) return;
  QListWidgetItem* first = results_->item(0);
  if (!first) return;
  const QString t = first->text().trimmed();
  if (t.startsWith(QStringLiteral("（"))) return;
  results_->setCurrentItem(first);
  results_->scrollToItem(first);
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

QVector<int> ScanModePage::visibleTableRowIndices() const {
  QVector<int> out;
  if (!addressTable_) return out;
  QSet<int> seen;
  for (int i = 0; i < addressTable_->count(); ++i) {
    const auto* it = addressTable_->item(i);
    if (!it) continue;
    const int idx = it->data(Qt::UserRole).toInt();
    if (idx < 0 || seen.contains(idx)) continue;
    seen.insert(idx);
    out.append(idx);
  }
  return out;
}

void ScanModePage::setTableRefreshStatus(int ok, int fail, int changed) {
  if (!tableRefreshStatusLabel_) return;
  tableRefreshStatusLabel_->setText(
      QStringLiteral("刷值：成功%1 失败%2 变化%3").arg(ok).arg(fail).arg(changed));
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

void ScanModePage::addMenuActionForButton(QMenu* menu, QPushButton* btn) {
  if (!menu || !btn) return;
  QAction* act = menu->addAction(btn->text());
  act->setToolTip(btn->toolTip());
  act->setEnabled(btn->isEnabled());
  act->setData(QVariant::fromValue(static_cast<void*>(btn)));
  QObject::connect(act, &QAction::triggered, btn, &QPushButton::click);
}

static void syncScanMenuActionsEnabled(QMenu* menu) {
  if (!menu) return;
  for (QAction* act : menu->actions()) {
    if (!act) continue;
    if (act->menu()) {
      syncScanMenuActionsEnabled(act->menu());
      continue;
    }
    if (auto* btn = static_cast<QPushButton*>(act->data().value<void*>()))
      act->setEnabled(btn->isEnabled());
  }
}

void ScanModePage::hidePageCommandChrome() {
  hiddenChromeHost_ = new QWidget(this);
  hiddenChromeHost_->hide();

  // 表过滤复选：离开右栏，进可弹出面板
  tableFilterHost_ = new QWidget(hiddenChromeHost_);
  auto* filterLay = new QVBoxLayout(tableFilterHost_);
  filterLay->setContentsMargins(4, 4, 4, 4);
  for (QCheckBox* box : findChildren<QCheckBox*>()) {
    if (!box || box == floatRoundBox_ || box == resultsInvertFilterBox_) continue;
    filterLay->addWidget(box);
  }

  if (tableSuiteBar_) {
    tableSuiteBar_->setParent(hiddenChromeHost_);
    tableSuiteBar_->hide();
  }

  // 页内命令钮收纳；FB-Scan-Core 保留「开始/再次」在左栏主路径
  for (QPushButton* btn : findChildren<QPushButton*>()) {
    if (!btn || btn == bannerAttach_) continue;
    if (btn == scanBtn_ || btn == nextScanBtn_) continue;
    if (btn->parent() == hiddenChromeHost_ || btn->parent() == tableSuiteBar_) continue;
    if (tableSuiteBar_ && tableSuiteBar_->isAncestorOf(btn)) continue;
    btn->setParent(hiddenChromeHost_);
    btn->hide();
  }
  for (QToolButton* tb : findChildren<QToolButton*>()) {
    if (!tb) continue;
    if (tb->text() == QStringLiteral("过滤")) continue;
    tb->setParent(hiddenChromeHost_);
    tb->hide();
  }
  if (tableRefreshStatusLabel_) tableRefreshStatusLabel_->hide();
}

void ScanModePage::showTableFilterDialog() {
  if (!tableFilterHost_) return;
  QDialog dlg(this);
  dlg.setWindowTitle(QStringLiteral("地址表过滤"));
  dlg.resize(360, 480);
  auto* lay = new QVBoxLayout(&dlg);
  auto* scroll = new QScrollArea(&dlg);
  scroll->setWidgetResizable(true);
  scroll->setWidget(tableFilterHost_);
  tableFilterHost_->show();
  lay->addWidget(scroll, 1);
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
  lay->addWidget(buttons);
  QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  dlg.exec();
  scroll->takeWidget();
  tableFilterHost_->setParent(hiddenChromeHost_);
  tableFilterHost_->hide();
}

void ScanModePage::populateTopMenus(QMenu* scanMenu, QMenu* tableMenu) {
  // G-UX-SCAN/TABLE-MENU：更多勿扁平倾倒；语义子组 + 前 10 挂根，超出「续·11–20」
  struct CapLeaf {
    enum { kMax = 10 };
    QMenu* root = nullptr;
    QMenu* page = nullptr;
    int n = 0;
    int pageNo = 0;
    QMenu* leaf() {
      if (!root) return nullptr;
      if (pageNo == 0 && n < kMax) return root;
      if (!page || n >= kMax) {
        if (pageNo == 0)
          pageNo = 1;
        else
          ++pageNo;
        n = 0;
        page = root->addMenu(
            QStringLiteral("续·%1–%2").arg(pageNo * kMax + 1).arg((pageNo + 1) * kMax));
      }
      return page;
    }
  };
  auto makeCap = [](QMenu* parent, const QString& name) -> CapLeaf {
    CapLeaf c;
    c.root = parent ? parent->addMenu(name) : nullptr;
    return c;
  };

  if (scanMenu) {
    scanMenu->clear();
    addMenuActionForButton(scanMenu, scanBtn_);
    addMenuActionForButton(scanMenu, nextScanBtn_);
    scanMenu->addSeparator();
    auto* kind = scanMenu->addMenu(QStringLiteral("专项扫描"));
    for (QPushButton* btn : hiddenChromeHost_ ? hiddenChromeHost_->findChildren<QPushButton*>()
                                              : findChildren<QPushButton*>()) {
      if (!btn) continue;
      const QString t = btn->text();
      if (t == QStringLiteral("指针扫描") || t == QStringLiteral("AOB 扫描") ||
          t == QStringLiteral("字符串扫描") || t == QStringLiteral("AA（薄）"))
        addMenuActionForButton(kind, btn);
    }
    scanMenu->addSeparator();
    auto* more = scanMenu->addMenu(QStringLiteral("更多（结果）"));
    CapLeaf resCopy = makeCap(more, QStringLiteral("复制"));
    CapLeaf resAdd = makeCap(more, QStringLiteral("入表"));
    CapLeaf resIo = makeCap(more, QStringLiteral("清空·导出"));
    CapLeaf resStat = makeCap(more, QStringLiteral("统计"));
    for (QPushButton* btn : hiddenChromeHost_ ? hiddenChromeHost_->findChildren<QPushButton*>()
                                              : QList<QPushButton*>()) {
      if (!btn) continue;
      const QString t = btn->text();
      CapLeaf* bucket = nullptr;
      if (t.contains(QStringLiteral("结果统计")))
        bucket = &resStat;
      else if (t.contains(QStringLiteral("入表")))
        bucket = &resAdd;
      else if (t.contains(QStringLiteral("清空结果")) || t.contains(QStringLiteral("导出结果")))
        bucket = &resIo;
      else if (t.contains(QStringLiteral("复制")))
        bucket = &resCopy;
      else
        continue;
      QMenu* m = bucket->leaf();
      if (!m) continue;
      addMenuActionForButton(m, btn);
      ++bucket->n;
    }
    QObject::connect(scanMenu, &QMenu::aboutToShow, scanMenu,
                     [scanMenu]() { syncScanMenuActionsEnabled(scanMenu); });
  }

  if (tableMenu) {
    tableMenu->clear();
    CapLeaf tblFreeze = makeCap(tableMenu, QStringLiteral("冻结"));
    CapLeaf tblFile = makeCap(tableMenu, QStringLiteral("存取"));
    CapLeaf tblRow = makeCap(tableMenu, QStringLiteral("行操作"));
    CapLeaf tblOtherSuite = makeCap(tableMenu, QStringLiteral("其它"));
    auto placeSuite = [&](QPushButton* b) {
      if (!b) return;
      const QString t = b->text();
      CapLeaf* bucket = &tblOtherSuite;
      if (t.contains(QStringLiteral("冻")))
        bucket = &tblFreeze;
      else if (t.contains(QStringLiteral("保存")) || t.contains(QStringLiteral("加载")))
        bucket = &tblFile;
      else if (t.contains(QStringLiteral("清空")))
        bucket = &tblFile;
      QMenu* m = bucket->leaf();
      if (!m) return;
      addMenuActionForButton(m, b);
      ++bucket->n;
    };
    if (tableSuiteBar_) {
      for (QPushButton* b : tableSuiteBar_->findChildren<QPushButton*>()) placeSuite(b);
    }
    // 行级核心
    {
      QMenu* m = tblRow.leaf();
      if (m) {
        addMenuActionForButton(m, tableWriteBtn_);
        ++tblRow.n;
        addMenuActionForButton(m, tableFreezeBtn_);
        ++tblRow.n;
        addMenuActionForButton(m, tableRemoveBtn_);
        ++tblRow.n;
      }
    }
    tableMenu->addSeparator();
    QAction* filterAct = tableMenu->addAction(QStringLiteral("表过滤…"));
    QObject::connect(filterAct, &QAction::triggered, this, &ScanModePage::showTableFilterDialog);
    tableMenu->addSeparator();
    auto* more = tableMenu->addMenu(QStringLiteral("更多（归档）"));
    CapLeaf arCopy = makeCap(more, QStringLiteral("复制"));
    CapLeaf arExport = makeCap(more, QStringLiteral("导出"));
    CapLeaf arImport = makeCap(more, QStringLiteral("导入·加载"));
    CapLeaf arClear = makeCap(more, QStringLiteral("清空"));
    CapLeaf arGroup = makeCap(more, QStringLiteral("分组·备注"));
    CapLeaf arOther = makeCap(more, QStringLiteral("其它"));
    auto placeArchiveText = [&](const QString& t, const std::function<void(QMenu*)>& addTo) {
      CapLeaf* bucket = &arOther;
      if (t.contains(QStringLiteral("分组")) || t.contains(QStringLiteral("备注")) ||
          t.contains(QStringLiteral("描述")))
        bucket = &arGroup;
      else if (t.contains(QStringLiteral("导出")))
        bucket = &arExport;
      else if (t.contains(QStringLiteral("导入")) || t.contains(QStringLiteral("加载")))
        bucket = &arImport;
      else if (t.contains(QStringLiteral("清空")) || t.contains(QStringLiteral("删除")))
        bucket = &arClear;
      else if (t.contains(QStringLiteral("复制")))
        bucket = &arCopy;
      QMenu* m = bucket->leaf();
      if (!m) return;
      addTo(m);
      ++bucket->n;
    };
    if (tableArchiveMenu_) {
      for (QAction* a : tableArchiveMenu_->actions()) {
        if (!a || a->isSeparator()) continue;
        placeArchiveText(a->text(), [a](QMenu* m) {
          QAction* copy = m->addAction(a->text());
          copy->setToolTip(a->toolTip());
          QObject::connect(copy, &QAction::triggered, a, &QAction::trigger);
        });
      }
    }
    // 其余仍挂在 hidden 里的表侧按钮
    if (hiddenChromeHost_) {
      for (QPushButton* btn : hiddenChromeHost_->findChildren<QPushButton*>()) {
        if (!btn || btn == tableWriteBtn_ || btn == tableFreezeBtn_ || btn == tableRemoveBtn_)
          continue;
        if (tableSuiteBar_ && tableSuiteBar_->isAncestorOf(btn)) continue;
        const QString t = btn->text();
        if (t.contains(QStringLiteral("扫描")) || t.contains(QStringLiteral("结果")) ||
            (t.contains(QStringLiteral("入表")) && t.contains(QStringLiteral("全部"))))
          continue;
        if (t == QStringLiteral("指针扫描") || t == QStringLiteral("AOB 扫描") ||
            t == QStringLiteral("字符串扫描") || t == QStringLiteral("AA（薄）") ||
            t == QStringLiteral("开始扫描") || t == QStringLiteral("再次扫描") ||
            t == QStringLiteral("取消扫描") || t.contains(QStringLiteral("复制址")) ||
            t.contains(QStringLiteral("复制全部址")) || t.contains(QStringLiteral("清空结果")) ||
            t.contains(QStringLiteral("导出结果")) || t.contains(QStringLiteral("结果统计")) ||
            t.contains(QStringLiteral("全部入表")))
          continue;
        bool inArchive = false;
        if (tableArchiveMenu_) {
          for (QAction* a : tableArchiveMenu_->actions()) {
            if (a && a->text() == t) {
              inArchive = true;
              break;
            }
          }
        }
        if (inArchive) continue;
        placeArchiveText(t, [this, btn](QMenu* m) { addMenuActionForButton(m, btn); });
      }
    }
    QObject::connect(tableMenu, &QMenu::aboutToShow, tableMenu,
                     [tableMenu]() { syncScanMenuActionsEnabled(tableMenu); });
  }
}

void ScanModePage::setupObjectContextMenus() {
  if (results_) {
    results_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(results_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
      QMenu menu(this);
      auto* go = menu.addAction(QStringLiteral("跟到反汇"));
      auto* copyVal = menu.addAction(QStringLiteral("复制这个值"));
      menu.addSeparator();
      auto* add = menu.addAction(QStringLiteral("加入地址表"));
      auto* addSel = menu.addAction(QStringLiteral("选中入表"));
      auto* copy = menu.addAction(QStringLiteral("复制地址"));
      menu.addSeparator();
      auto* addAll = menu.addAction(QStringLiteral("全部入表"));
      auto* clear = menu.addAction(QStringLiteral("清空结果"));
      QAction* chosen = menu.exec(results_->viewport()->mapToGlobal(pos));
      if (!chosen) return;
      auto clickNamed = [this](const QString& name) {
        for (QPushButton* b : findChildren<QPushButton*>()) {
          if (b && b->text() == name) {
            b->click();
            return true;
          }
        }
        return false;
      };
      if (chosen == go) {
        clickNamed(QStringLiteral("跟到反汇"));
      } else if (chosen == copyVal) {
        clickNamed(QStringLiteral("复制这个值"));
      } else if (chosen == addSel) {
        const auto buttons = findChildren<QPushButton*>();
        for (QPushButton* b : buttons) {
          if (b && b->text() == QStringLiteral("选中入表")) {
            b->click();
            break;
          }
        }
      } else if (chosen == add) {
        auto* item = results_->itemAt(pos);
        if (!item) item = results_->currentItem();
        if (item) {
          const QString text = item->text();
          quint64 base = 0;
          qint64 off = 0;
          quint64 target = 0;
          QVector<quint64> bases;
          QVector<qint64> offs;
          if (parsePointerChainDeep(text, &bases, &offs, &target) && bases.size() > 1) {
            emit addPointerChainDeepRequested(bases, offs, target);
          } else if (parsePointerChainLine(text, &base, &off, &target)) {
            emit addPointerChainRequested(base, off, target);
          } else {
            quint64 addr = 0;
            quint64 val = 0;
            if (parseResultLine(text, &addr, &val)) {
              int w = widthBox_ ? widthBox_->currentIndex() : 2;
              if (text.contains(QStringLiteral("[AOB]")) || text.contains(QStringLiteral("[STR]")))
                w = 0;
              emit addResultToTableRequested(addr, val, w);
            }
          }
        }
      } else if (chosen == copy) {
        if (auto* item = results_->currentItem()) {
          quint64 addr = 0, val = 0, base = 0, target = 0;
          qint64 off = 0;
          if (parsePointerChainLine(item->text(), &base, &off, &target) && base != 0)
            emit copyAddressRequested(base);
          else if (parseResultLine(item->text(), &addr, &val) && addr != 0)
            emit copyAddressRequested(addr);
        }
      } else if (chosen == addAll) {
        for (QPushButton* b : findChildren<QPushButton*>()) {
          if (b && b->text() == QStringLiteral("全部入表")) {
            b->click();
            break;
          }
        }
      } else if (chosen == clear) {
        emit clearResultsRequested();
      }
    });
  }

  if (addressTable_) {
    addressTable_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(addressTable_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
      QMenu menu(this);
      auto* go = menu.addAction(QStringLiteral("跟到反汇"));
      auto* copyDesc = menu.addAction(QStringLiteral("复制描述"));
      menu.addSeparator();
      auto* write = menu.addAction(QStringLiteral("写入值"));
      auto* freeze = menu.addAction(QStringLiteral("冻结/解冻"));
      auto* remove = menu.addAction(QStringLiteral("删除行"));
      menu.addSeparator();
      auto* freezeAll = menu.addAction(QStringLiteral("全冻"));
      auto* unfreezeAll = menu.addAction(QStringLiteral("全解"));
      const int idx = currentTableIndex();
      go->setEnabled(idx >= 0);
      copyDesc->setEnabled(idx >= 0);
      write->setEnabled(idx >= 0);
      freeze->setEnabled(idx >= 0);
      remove->setEnabled(idx >= 0);
      QAction* chosen = menu.exec(addressTable_->viewport()->mapToGlobal(pos));
      if (!chosen) return;
      auto clickNamed = [this](const QString& name) {
        for (QPushButton* b : findChildren<QPushButton*>()) {
          if (b && b->text() == name) {
            b->click();
            return;
          }
        }
      };
      if (chosen == go)
        clickNamed(QStringLiteral("跟表行"));
      else if (chosen == copyDesc)
        clickNamed(QStringLiteral("复制描述"));
      else if (chosen == write && tableWriteBtn_)
        tableWriteBtn_->click();
      else if (chosen == freeze && tableFreezeBtn_)
        tableFreezeBtn_->click();
      else if (chosen == remove && tableRemoveBtn_)
        tableRemoveBtn_->click();
      else if (chosen == freezeAll)
        emit tableFreezeAllRequested(true);
      else if (chosen == unfreezeAll)
        emit tableFreezeAllRequested(false);
    });
  }
}
