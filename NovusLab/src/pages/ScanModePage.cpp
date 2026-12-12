#include "pages/ScanModePage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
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

  auto* right = new QVBoxLayout();
  right->addWidget(new QLabel(QStringLiteral("地址表"), this));
  addressTable_ = new QListWidget(this);
  addressTable_->addItem(QStringLiteral("（从结果加入 · F-05/F-06）"));
  right->addWidget(addressTable_, 1);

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
    addressTable_->addItem(item->text());
  });

  setAttached(false);
}

void ScanModePage::setAttached(bool attached) {
  banner_->setVisible(!attached);
  if (!scanRunning_) {
    scanBtn_->setEnabled(attached);
    valueEdit_->setEnabled(attached);
    scanBtn_->setText(QStringLiteral("开始扫描"));
  }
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
