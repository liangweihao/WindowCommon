#include "widgets/BottomStatusPanel.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextBlock>
#include <QVBoxLayout>

BottomStatusPanel::BottomStatusPanel(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(4, 4, 4, 4);

  auto* head = new QHBoxLayout();
  task_ = new QLabel(QStringLiteral("任务态：无后台任务"), this);
  clearBtn_ = new QPushButton(QStringLiteral("清空"), this);
  clearBtn_->setToolTip(QStringLiteral("D99 ★A：清空底栏日志（【NovusDbg】N-06 子集）"));
  connect(clearBtn_, &QPushButton::clicked, this, &BottomStatusPanel::clearLog);
  exportBtn_ = new QPushButton(QStringLiteral("导出日志"), this);
  exportBtn_->setToolTip(QStringLiteral("D95：导出底栏会话日志（【NovusDbg】N-06 子集）"));
  connect(exportBtn_, &QPushButton::clicked, this, &BottomStatusPanel::exportLogRequested);
  copyLogBtn_ = new QPushButton(QStringLiteral("复制日志"), this);
  copyLogBtn_->setToolTip(QStringLiteral("D134 ★B：【NovusDbg】N-06 子集 · 可见日志 → 剪贴板"));
  connect(copyLogBtn_, &QPushButton::clicked, this, &BottomStatusPanel::copyLogRequested);
  auto* followLogBtn = new QPushButton(QStringLiteral("跟这一行"), this);
  followLogBtn->setToolTip(QStringLiteral("G-LOG-GO：反汇跟到光标所在日志行里最后一处 0x 地址"));
  connect(followLogBtn, &QPushButton::clicked, this, [this]() {
    const QString line = log_ ? log_->textCursor().block().text().trimmed() : QString();
    emit followLogLineRequested(line);
  });
  head->addWidget(task_, 1);
  head->addWidget(clearBtn_);
  head->addWidget(exportBtn_);
  head->addWidget(copyLogBtn_);
  head->addWidget(followLogBtn);

  problem_ = new QLabel(QStringLiteral("问题：—"), this);
  problem_->setStyleSheet(QStringLiteral("color: #a33;"));

  filterEdit_ = new QLineEdit(this);
  filterEdit_->setPlaceholderText(QStringLiteral("过滤日志（D99 · 子串）"));
  filterEdit_->setClearButtonEnabled(true);
  connect(filterEdit_, &QLineEdit::textChanged, this, [this](const QString&) { applyLogFilter(); });
  onlyConclusionBox_ = new QCheckBox(QStringLiteral("仅结论"), this);
  onlyConclusionBox_->setToolTip(QStringLiteral("R-461：只显示含「结论：」的行"));
  connect(onlyConclusionBox_, &QCheckBox::toggled, this, [this](bool) { applyLogFilter(); });
  onlyWarnErrorBox_ = new QCheckBox(QStringLiteral("仅错误/警告"), this);
  onlyWarnErrorBox_->setChecked(false);
  onlyWarnErrorBox_->setToolTip(
      QStringLiteral("R-771：只显示含错误/警告/失败等的行；可与「仅结论」叠用（AND）"));
  connect(onlyWarnErrorBox_, &QCheckBox::toggled, this, [this](bool) { applyLogFilter(); });
  logMatchLabel_ = new QLabel(QStringLiteral("可见 0 / 0"), this);
  logMatchLabel_->setStyleSheet(QStringLiteral("color:#555;"));
  auto* filterRow = new QHBoxLayout();
  filterRow->addWidget(filterEdit_, 1);
  filterRow->addWidget(onlyConclusionBox_);
  filterRow->addWidget(onlyWarnErrorBox_);
  filterRow->addWidget(logMatchLabel_);

  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  log_->setMaximumBlockCount(500);
  log_->setPlaceholderText(QStringLiteral("Log"));

  layout->addLayout(head);
  layout->addWidget(problem_);
  layout->addLayout(filterRow);
  layout->addWidget(log_, 1);
}

QString BottomStatusPanel::logPlainText() const {
  return log_ ? log_->toPlainText() : QString();
}

void BottomStatusPanel::appendLog(const QString& line) {
  allLogLines_.append(line);
  while (allLogLines_.size() > 500) allLogLines_.removeFirst();
  applyLogFilter();
}

void BottomStatusPanel::clearLog() {
  allLogLines_.clear();
  applyLogFilter();
}

void BottomStatusPanel::applyLogFilter() {
  if (!log_) return;
  const QString needle = filterEdit_ ? filterEdit_->text().trimmed() : QString();
  const bool onlyConc = onlyConclusionBox_ && onlyConclusionBox_->isChecked();
  const bool onlyWarn = onlyWarnErrorBox_ && onlyWarnErrorBox_->isChecked();
  auto isWarnOrError = [](const QString& line) -> bool {
    const QString l = line.toLower();
    return line.contains(QStringLiteral("错误")) || line.contains(QStringLiteral("警告")) ||
           line.contains(QStringLiteral("失败")) || line.contains(QStringLiteral("问题：")) ||
           l.contains(QStringLiteral("error")) || l.contains(QStringLiteral("warn")) ||
           l.contains(QStringLiteral("fail")) || l.contains(QStringLiteral("exception"));
  };
  log_->clear();
  int n = 0;
  for (const QString& line : allLogLines_) {
    if (onlyConc && !line.contains(QStringLiteral("结论："))) continue;
    if (onlyWarn && !isWarnOrError(line)) continue;
    if (!needle.isEmpty() && !line.contains(needle, Qt::CaseInsensitive)) continue;
    log_->appendPlainText(line);
    ++n;
  }
  if (n == 0 && !allLogLines_.isEmpty()) {
    log_->appendPlainText(
        QStringLiteral("（过滤后无匹配 · 源 %1 行）").arg(allLogLines_.size()));
  }
  if (logMatchLabel_)
    logMatchLabel_->setText(
        QStringLiteral("可见 %1 / %2").arg(n).arg(allLogLines_.size()));
}

void BottomStatusPanel::setProblem(const QString& text) {
  problem_->setText(QStringLiteral("问题：%1").arg(text.isEmpty() ? QStringLiteral("—") : text));
}

void BottomStatusPanel::setTaskStatus(const QString& text) {
  task_->setText(QStringLiteral("任务态：%1").arg(text));
}
