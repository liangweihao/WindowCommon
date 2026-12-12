#include "pages/ScanModePage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>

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
  left->addWidget(new QLabel(QStringLiteral("扫描类型"), this));
  left->addWidget(new QLabel(QStringLiteral("精确值 dword"), this));
  valueEdit_ = new QLineEdit(this);
  valueEdit_->setPlaceholderText(QStringLiteral("十进制或 0x 十六进制"));
  scanBtn_ = new QPushButton(QStringLiteral("开始扫描"), this);
  left->addWidget(valueEdit_);
  left->addWidget(scanBtn_);
  auto* greyPtr = new QPushButton(QStringLiteral("指针扫描（未接通）"), this);
  greyPtr->setStyleSheet(QStringLiteral("color: gray;"));
  greyPtr->setToolTip(QStringLiteral("未接通 · 见账本 F-07"));
  connect(greyPtr, &QPushButton::clicked, this, [this]() {
    emit greyCapabilityClicked(QStringLiteral("F-07"), QStringLiteral("指针扫描"));
  });
  left->addWidget(greyPtr);
  left->addStretch(1);

  auto* mid = new QVBoxLayout();
  mid->addWidget(new QLabel(QStringLiteral("结果"), this));
  results_ = new QListWidget(this);
  mid->addWidget(results_, 1);
  mid->addWidget(new QLabel(QStringLiteral("双击结果 → 加入地址表"), this));

  auto* right = new QVBoxLayout();
  right->addWidget(new QLabel(QStringLiteral("地址表"), this));
  addressTable_ = new QListWidget(this);
  right->addWidget(addressTable_, 1);
  tableValueEdit_ = new QLineEdit(this);
  tableValueEdit_->setPlaceholderText(QStringLiteral("新 dword 值"));
  right->addWidget(tableValueEdit_);
  auto* tableBtns = new QHBoxLayout();
  tableWriteBtn_ = new QPushButton(QStringLiteral("改值写入"), this);
  tableFreezeBtn_ = new QPushButton(QStringLiteral("冻结/解冻"), this);
  tableRemoveBtn_ = new QPushButton(QStringLiteral("删除"), this);
  tableBtns->addWidget(tableWriteBtn_);
  tableBtns->addWidget(tableFreezeBtn_);
  tableBtns->addWidget(tableRemoveBtn_);
  right->addLayout(tableBtns);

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
      emit startScanRequested(valueEdit_->text());
    }
  });
  connect(results_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    quint64 addr = 0;
    quint32 val = 0;
    if (!parseResultLine(item->text(), &addr, &val)) {
      return;
    }
    emit addResultToTableRequested(addr, val);
  });
  connect(tableWriteBtn_, &QPushButton::clicked, this, [this]() {
    const int row = addressTable_->currentRow();
    if (row < 0) return;
    bool ok = false;
    const QString t = tableValueEdit_->text().trimmed();
    quint32 v = 0;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
      v = t.mid(2).toUInt(&ok, 16);
    } else {
      v = t.toUInt(&ok, 10);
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
}

bool ScanModePage::parseResultLine(const QString& line, quint64* address, quint32* value) const {
  // "0xHHHH...  = N"
  const QString t = line.trimmed();
  const int eq = t.indexOf(QLatin1Char('='));
  if (eq <= 0 || !address || !value) {
    return false;
  }
  QString addrPart = t.left(eq).trimmed();
  QString valPart = t.mid(eq + 1).trimmed();
  if (addrPart.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
    addrPart = addrPart.mid(2);
  }
  bool okA = false;
  bool okV = false;
  *address = addrPart.toULongLong(&okA, 16);
  *value = valPart.toUInt(&okV, 10);
  return okA && okV && *address != 0;
}

void ScanModePage::setAttached(bool attached) {
  banner_->setVisible(!attached);
  if (!scanRunning_) {
    scanBtn_->setEnabled(attached);
    valueEdit_->setEnabled(attached);
    scanBtn_->setText(QStringLiteral("开始扫描"));
  }
  tableValueEdit_->setEnabled(attached);
  tableWriteBtn_->setEnabled(attached);
  tableFreezeBtn_->setEnabled(attached);
  tableRemoveBtn_->setEnabled(attached);
  status_->setText(attached ? QStringLiteral("B · 扫描 · 已附加")
                            : QStringLiteral("B · 扫描 · 未附加"));
}

void ScanModePage::setScanRunning(bool running) {
  scanRunning_ = running;
  const bool attached = banner_->isHidden();
  valueEdit_->setEnabled(!running && attached);
  scanBtn_->setEnabled(attached);
  if (running) {
    scanBtn_->setText(QStringLiteral("取消扫描"));
    status_->setText(QStringLiteral("B · 扫描进行中（切走 A 应继续 · D16）"));
  } else {
    scanBtn_->setText(QStringLiteral("开始扫描"));
    status_->setText(attached ? QStringLiteral("B · 扫描 · 已附加")
                              : QStringLiteral("B · 扫描 · 未附加"));
  }
}

void ScanModePage::setResultsStub(const QStringList& rows) {
  results_->clear();
  results_->addItems(rows);
}

void ScanModePage::setAddressTableRows(const QStringList& displayRows) {
  const int keep = addressTable_->currentRow();
  addressTable_->clear();
  addressTable_->addItems(displayRows);
  if (keep >= 0 && keep < addressTable_->count()) {
    addressTable_->setCurrentRow(keep);
  }
}
