#include "pages/ScanModePage.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>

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
  widthBox_->setCurrentIndex(2);
  widthBox_->setToolTip(QStringLiteral("D75 ★B：Float=vtSingle 精确位比较（无 CE 舍入窗）"));
  left->addWidget(widthBox_);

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
  nextModeBox_->setToolTip(
      QStringLiteral("增减相对上次；区间/大于/小于须填值；D76 ★B"));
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
    const bool isFloat = widthBox_ && widthBox_->currentIndex() == 4;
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
      valueEdit_->setPlaceholderText(isFloat ? QStringLiteral("Float 精确值 · 例 3.14")
                                             : QStringLiteral("精确值 · 十进制或 0x"));
    }
  };
  connect(firstModeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [refreshValueHint](int) { refreshValueHint(); });
  connect(widthBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [refreshValueHint](int) { refreshValueHint(); });
  auto* ptrBtn = new QPushButton(QStringLiteral("指针扫描"), this);
  ptrBtn->setToolTip(QStringLiteral("D66/D71：一层或二层（【ForgeLab】F-07 子集）"));
  connect(ptrBtn, &QPushButton::clicked, this, [this]() { emit pointerScanRequested(); });
  left->addWidget(ptrBtn);
  auto* aobBtn = new QPushButton(QStringLiteral("AOB 扫描"), this);
  aobBtn->setToolTip(QStringLiteral("D69 ★B：【ForgeLab】F-28 薄子集；例 48 8B ?? C3"));
  connect(aobBtn, &QPushButton::clicked, this, [this]() { emit aobScanRequested(); });
  left->addWidget(aobBtn);
  auto* strBtn = new QPushButton(QStringLiteral("字符串扫描"), this);
  strBtn->setToolTip(QStringLiteral("D73/D76：【ForgeLab】ASCII/UTF-16；可选忽略大小写"));
  connect(strBtn, &QPushButton::clicked, this, [this]() { emit stringScanRequested(); });
  left->addWidget(strBtn);
  left->addStretch(1);

  auto* mid = new QVBoxLayout();
  mid->addWidget(new QLabel(QStringLiteral("结果"), this));
  results_ = new QListWidget(this);
  mid->addWidget(results_, 1);
  mid->addWidget(
      new QLabel(QStringLiteral("双击结果 → 加入地址表（D69 · 带当前宽度）"), this));

  auto* right = new QVBoxLayout();
  right->addWidget(new QLabel(QStringLiteral("地址表（D69 · 多宽度）"), this));
  addressTable_ = new QListWidget(this);
  right->addWidget(addressTable_, 1);
  tableValueEdit_ = new QLineEdit(this);
  tableValueEdit_->setPlaceholderText(QStringLiteral("新值 · 十进制或 0x（按行宽写）"));
  right->addWidget(tableValueEdit_);
  auto* tableBtns = new QHBoxLayout();
  tableWriteBtn_ = new QPushButton(QStringLiteral("改值写入"), this);
  tableFreezeBtn_ = new QPushButton(QStringLiteral("冻结/解冻"), this);
  tableRemoveBtn_ = new QPushButton(QStringLiteral("删除"), this);
  tableBtns->addWidget(tableWriteBtn_);
  tableBtns->addWidget(tableFreezeBtn_);
  tableBtns->addWidget(tableRemoveBtn_);
  right->addLayout(tableBtns);
  auto* tableIo = new QHBoxLayout();
  auto* saveBtn = new QPushButton(QStringLiteral("保存表"), this);
  saveBtn->setToolTip(QStringLiteral("D71 ★A：*.nltable.json（非二进制 .CT）"));
  auto* loadBtn = new QPushButton(QStringLiteral("加载表"), this);
  connect(saveBtn, &QPushButton::clicked, this, [this]() { emit tableSaveRequested(); });
  connect(loadBtn, &QPushButton::clicked, this, [this]() { emit tableLoadRequested(); });
  tableIo->addWidget(saveBtn);
  tableIo->addWidget(loadBtn);
  right->addLayout(tableIo);
  auto* groupBtn = new QPushButton(QStringLiteral("设分组"), this);
  groupBtn->setToolTip(QStringLiteral("D73 ★B：行级分组标签（非树）"));
  connect(groupBtn, &QPushButton::clicked, this, [this]() {
    const int row = addressTable_->currentRow();
    if (row < 0) return;
    bool ok = false;
    const QString g = QInputDialog::getText(this, QStringLiteral("设分组"),
                                            QStringLiteral("分组名（空=清除）"), QLineEdit::Normal,
                                            QString(), &ok);
    if (!ok) return;
    emit tableGroupRequested(row, g);
  });
  right->addWidget(groupBtn);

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
    quint64 addr = 0;
    quint64 val = 0;
    if (!parseResultLine(item->text(), &addr, &val)) return;
    int w = widthBox_ ? widthBox_->currentIndex() : 2;
    if (item->text().contains(QStringLiteral("[AOB]")) ||
        item->text().contains(QStringLiteral("[STR]")))
      w = 0;  // AOB/字符串默认 Byte
    emit addResultToTableRequested(addr, val, w);
  });
  connect(tableWriteBtn_, &QPushButton::clicked, this, [this]() {
    const int row = addressTable_->currentRow();
    if (row < 0) return;
    bool ok = false;
    const QString t = tableValueEdit_->text().trimmed();
    quint64 v = 0;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
      v = t.mid(2).toULongLong(&ok, 16);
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
    emit tableSetValueRequested(row, v);
  });
  connect(tableFreezeBtn_, &QPushButton::clicked, this, [this]() {
    const int row = addressTable_->currentRow();
    if (row < 0) return;
    const auto* item = addressTable_->item(row);
    const bool currentlyFrozen = item && item->text().contains(QStringLiteral("[冻]"));
    emit tableFreezeRequested(row, !currentlyFrozen);
  });
  connect(tableRemoveBtn_, &QPushButton::clicked, this, [this]() {
    const int row = addressTable_->currentRow();
    if (row < 0) return;
    emit tableRemoveRequested(row);
  });

  setAttached(false);
  setResultsStub({});
  setAddressTableRows({});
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
  results_->clear();
  if (rows.isEmpty()) {
    results_->addItem(QStringLiteral("（无结果）"));
  } else {
    results_->addItems(rows);
  }
}

void ScanModePage::setAddressTableRows(const QStringList& displayRows) {
  addressTable_->clear();
  if (displayRows.isEmpty()) {
    addressTable_->addItem(QStringLiteral("（空表）"));
  } else {
    addressTable_->addItems(displayRows);
  }
}
