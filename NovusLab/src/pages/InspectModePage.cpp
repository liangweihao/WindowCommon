#include "pages/InspectModePage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

InspectModePage::InspectModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);

  auto* top = new QHBoxLayout();
  auto* loadBtn = new QPushButton(QStringLiteral("加载 PE 概览（接 wc_pe）"), this);
  top->addWidget(loadBtn);
  auto* pathGrey = new QPushButton(QStringLiteral("Path 追踪（未接通）"), this);
  pathGrey->setStyleSheet(QStringLiteral("color: gray;"));
  pathGrey->setToolTip(QStringLiteral("未接通 · 见账本 W-02"));
  auto* apiGrey = new QPushButton(QStringLiteral("API 时间线（未接通）"), this);
  apiGrey->setStyleSheet(QStringLiteral("color: gray;"));
  apiGrey->setToolTip(QStringLiteral("未接通 · 见账本 W-03"));
  top->addWidget(pathGrey);
  top->addWidget(apiGrey);
  top->addStretch(1);
  root->addLayout(top);

  peView_ = new QPlainTextEdit(this);
  peView_->setReadOnly(true);
  peView_->setPlainText(
      QStringLiteral("检视 W · PE 概览（W-01）\n下一步链接 ../ WindowCommon wc_pe_parse_*\n"));
  root->addWidget(peView_, 1);

  status_ = new QLabel(QStringLiteral("W · 检视"), this);
  root->addWidget(status_);

  connect(loadBtn, &QPushButton::clicked, this, &InspectModePage::loadPeRequested);
  connect(pathGrey, &QPushButton::clicked, this, [this]() {
    emit greyCapabilityClicked(QStringLiteral("W-02"), QStringLiteral("Path 追踪"));
  });
  connect(apiGrey, &QPushButton::clicked, this, [this]() {
    emit greyCapabilityClicked(QStringLiteral("W-03"), QStringLiteral("API 时间线"));
  });
}

void InspectModePage::setPeStubText(const QString& text) {
  peView_->setPlainText(text);
  status_->setText(QStringLiteral("W · 检视 · PE 桩已刷新"));
}
