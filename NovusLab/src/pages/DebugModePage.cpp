#include "pages/DebugModePage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

DebugModePage::DebugModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);

  banner_ = new QWidget(this);
  auto* bannerLayout = new QHBoxLayout(banner_);
  auto* bannerText =
      new QLabel(QStringLiteral("先附加进程后再使用调试面（D18 同类提示）。"), banner_);
  bannerLayout->addWidget(bannerText);
  root->addWidget(banner_);

  auto* body = new QHBoxLayout();

  auto* left = new QVBoxLayout();
  left->addWidget(new QLabel(QStringLiteral("模块"), this));
  modules_ = new QListWidget(this);
  modules_->addItem(QStringLiteral("（附加后列出）"));
  left->addWidget(modules_, 1);
  left->addWidget(new QLabel(QStringLiteral("断点"), this));
  breakpoints_ = new QListWidget(this);
  breakpoints_->addItem(QStringLiteral("（简单断点 · M0）"));
  left->addWidget(breakpoints_, 1);

  auto* greyRow = new QHBoxLayout();
  const struct {
    const char* id;
    const char* title;
  } greys[] = {
      {"N-30", "Graph"},
      {"N-10", "Source"},
      {"N-35", "Trace"},
  };
  for (const auto& g : greys) {
    const QString id = QString::fromUtf8(g.id);
    const QString title = QString::fromUtf8(g.title);
    auto* btn = new QPushButton(title + QStringLiteral("（未接通）"), this);
    btn->setStyleSheet(QStringLiteral("color: gray;"));
    btn->setToolTip(QStringLiteral("未接通 · 见账本 %1").arg(id));
    connect(btn, &QPushButton::clicked, this, [this, id, title]() {
      emit greyCapabilityClicked(id, title);
    });
    greyRow->addWidget(btn);
  }
  left->addLayout(greyRow);

  disasm_ = new QPlainTextEdit(this);
  disasm_->setReadOnly(true);
  disasm_->setPlainText(
      QStringLiteral("; 反汇主视图（N-04 / N-29 子集）\n; 外进程调试后端接通后显示 IP 附近指令\n"));

  regs_ = new QPlainTextEdit(this);
  regs_->setReadOnly(true);
  regs_->setPlainText(QStringLiteral("寄存器（N-12）\nRAX …\nRIP …\n"));

  status_ = new QLabel(QStringLiteral("A · 调试"), this);

  body->addLayout(left, 1);
  body->addWidget(disasm_, 3);
  body->addWidget(regs_, 1);
  root->addLayout(body, 1);
  root->addWidget(status_);

  setAttached(false);
}

void DebugModePage::setAttached(bool attached) {
  banner_->setVisible(!attached);
  if (!attached) {
    status_->setText(QStringLiteral("A · 调试 · 未附加"));
  } else {
    status_->setText(QStringLiteral("A · 调试 · 已附加（后端桩）"));
  }
}

void DebugModePage::showDisconnectedReadonly(bool on) {
  disasm_->setEnabled(true);
  regs_->setEnabled(true);
  if (on) {
    status_->setText(QStringLiteral("A · 调试 · 已断开（最后一帧只读 · D17）"));
  }
}
