#include "widgets/BottomStatusPanel.h"

#include <QLabel>
#include <QPlainTextEdit>
#include <QVBoxLayout>

BottomStatusPanel::BottomStatusPanel(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(4, 4, 4, 4);

  task_ = new QLabel(QStringLiteral("任务态：无后台任务"), this);
  problem_ = new QLabel(QStringLiteral("问题：—"), this);
  problem_->setStyleSheet(QStringLiteral("color: #a33;"));
  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  log_->setMaximumBlockCount(500);
  log_->setPlaceholderText(QStringLiteral("Log"));

  layout->addWidget(task_);
  layout->addWidget(problem_);
  layout->addWidget(log_, 1);
}

void BottomStatusPanel::appendLog(const QString& line) {
  log_->appendPlainText(line);
}

void BottomStatusPanel::setProblem(const QString& text) {
  problem_->setText(QStringLiteral("问题：%1").arg(text.isEmpty() ? QStringLiteral("—") : text));
}

void BottomStatusPanel::setTaskStatus(const QString& text) {
  task_->setText(QStringLiteral("任务态：%1").arg(text));
}
