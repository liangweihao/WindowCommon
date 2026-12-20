#include "widgets/BottomStatusPanel.h"

#include <QAction>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTextBlock>
#include <QToolButton>
#include <QVBoxLayout>

static QString humanizeLogLine(QString s) {
  static const QRegularExpression ledger(QStringLiteral(R"(（(?:D|R-|W-|F-|N-)\d+[^）]*）)"));
  static const QRegularExpression hostTag(QStringLiteral(R"(【(?:NovusDbg|ForgeLab|自有)】)"));
  static const QRegularExpression star(QStringLiteral(R"(\s*★[ABD])"));
  static const QRegularExpression idPrefix(QStringLiteral(R"(^(?:W|D|R|F|N)-\d+[a-z]?：)"));
  static const QRegularExpression spaces(QStringLiteral(R"(\s{2,})"));
  s.replace(ledger, QString());
  s.replace(hostTag, QString());
  s.replace(star, QString());
  s.replace(idPrefix, QString());
  s.replace(QStringLiteral("AddressTable："), QStringLiteral("地址表："));
  s.replace(QStringLiteral("Memory map："), QStringLiteral("内存图："));
  s.replace(spaces, QStringLiteral(" "));
  s.replace(QRegularExpression(QStringLiteral(R"( · $)")), QString());
  return s.trimmed();
}

BottomStatusPanel::BottomStatusPanel(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(4, 4, 4, 4);

  auto* head = new QHBoxLayout();
  task_ = new QLabel(QStringLiteral("无后台任务"), this);
  clearBtn_ = new QPushButton(QStringLiteral("清空"), this);
  clearBtn_->setToolTip(QStringLiteral("清空底栏日志"));
  connect(clearBtn_, &QPushButton::clicked, this, &BottomStatusPanel::clearLog);
  exportBtn_ = new QPushButton(QStringLiteral("导出日志"), this);
  exportBtn_->setToolTip(QStringLiteral("把底栏日志存成文本"));
  connect(exportBtn_, &QPushButton::clicked, this, &BottomStatusPanel::exportLogRequested);
  copyLogBtn_ = new QPushButton(QStringLiteral("复制日志"), this);
  copyLogBtn_->setToolTip(QStringLiteral("复制当前看得见的日志"));
  connect(copyLogBtn_, &QPushButton::clicked, this, &BottomStatusPanel::copyLogRequested);
  auto* followLogBtn = new QPushButton(QStringLiteral("跟这一行"), this);
  followLogBtn->setToolTip(QStringLiteral("反汇跟到这一行里最后一处地址"));
  connect(followLogBtn, &QPushButton::clicked, this, [this]() {
    const QString line = log_ ? log_->textCursor().block().text().trimmed() : QString();
    emit followLogLineRequested(line);
  });
  followLogBtn_ = followLogBtn;
  head->addWidget(task_, 1);
  head->addWidget(clearBtn_);
  task_->hide();
  exportBtn_->hide();
  copyLogBtn_->hide();
  followLogBtn_->hide();

  problem_ = new QLabel(this);
  // 偏亮红：亮/暗底都能认；勿用 #a33（暗色下发黑）
  problem_->setStyleSheet(QStringLiteral("color: #e53935;"));
  problem_->setWordWrap(true);
  problem_->hide();

  filterEdit_ = new QLineEdit(this);
  filterEdit_->setPlaceholderText(QStringLiteral("过滤日志"));
  filterEdit_->setClearButtonEnabled(true);
  connect(filterEdit_, &QLineEdit::textChanged, this, [this](const QString&) { applyLogFilter(); });
  onlyConclusionBox_ = new QCheckBox(QStringLiteral("仅结论"), this);
  onlyConclusionBox_->hide();
  connect(onlyConclusionBox_, &QCheckBox::toggled, this, [this](bool) { applyLogFilter(); });
  onlyWarnErrorBox_ = new QCheckBox(QStringLiteral("仅错误/警告"), this);
  onlyWarnErrorBox_->setChecked(false);
  onlyWarnErrorBox_->hide();
  connect(onlyWarnErrorBox_, &QCheckBox::toggled, this, [this](bool) { applyLogFilter(); });
  logMatchLabel_ = new QLabel(this);
  logMatchLabel_->setStyleSheet(QStringLiteral("color: palette(mid);"));
  logMatchLabel_->hide();
  auto* filterMore = new QToolButton(this);
  filterMore->setText(QStringLiteral("筛选"));
  filterMore->setToolButtonStyle(Qt::ToolButtonTextOnly);
  filterMore->setPopupMode(QToolButton::InstantPopup);
  filterMore->setToolTip(QStringLiteral("仅结论 / 仅错误警告"));
  auto* filterMenu = new QMenu(filterMore);
  filterMore->setMenu(filterMenu);
  auto* concAct = filterMenu->addAction(QStringLiteral("仅结论"));
  concAct->setCheckable(true);
  auto* warnAct = filterMenu->addAction(QStringLiteral("仅错误/警告"));
  warnAct->setCheckable(true);
  connect(concAct, &QAction::toggled, this, [this](bool on) {
    if (onlyConclusionBox_ && onlyConclusionBox_->isChecked() != on)
      onlyConclusionBox_->setChecked(on);
  });
  connect(warnAct, &QAction::toggled, this, [this](bool on) {
    if (onlyWarnErrorBox_ && onlyWarnErrorBox_->isChecked() != on)
      onlyWarnErrorBox_->setChecked(on);
  });
  connect(filterMenu, &QMenu::aboutToShow, this, [this, concAct, warnAct]() {
    if (concAct && onlyConclusionBox_) concAct->setChecked(onlyConclusionBox_->isChecked());
    if (warnAct && onlyWarnErrorBox_) warnAct->setChecked(onlyWarnErrorBox_->isChecked());
  });
  auto* filterRow = new QHBoxLayout();
  filterRow->addWidget(filterEdit_, 1);
  filterRow->addWidget(filterMore);
  filterRow->addWidget(logMatchLabel_);

  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  log_->setMaximumBlockCount(500);
  log_->setPlaceholderText(QStringLiteral("日志"));
  log_->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(log_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
    QMenu menu(this);
    auto* follow = menu.addAction(QStringLiteral("跟这一行"));
    menu.addSeparator();
    auto* copy = menu.addAction(QStringLiteral("复制日志"));
    auto* exp = menu.addAction(QStringLiteral("导出日志"));
    auto* clear = menu.addAction(QStringLiteral("清空"));
    QAction* chosen = menu.exec(log_->viewport()->mapToGlobal(pos));
    if (!chosen) return;
    if (chosen == follow && followLogBtn_)
      followLogBtn_->click();
    else if (chosen == copy && copyLogBtn_)
      copyLogBtn_->click();
    else if (chosen == exp && exportBtn_)
      exportBtn_->click();
    else if (chosen == clear && clearBtn_)
      clearBtn_->click();
  });

  layout->addLayout(head);
  layout->addWidget(problem_);
  layout->addLayout(filterRow);
  layout->addWidget(log_, 1);
}

QString BottomStatusPanel::logPlainText() const {
  return log_ ? log_->toPlainText() : QString();
}

void BottomStatusPanel::appendLog(const QString& line) {
  allLogLines_.append(humanizeLogLine(line));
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
  const bool filtering = !needle.isEmpty() || onlyConc || onlyWarn;
  if (logMatchLabel_) {
    logMatchLabel_->setText(QStringLiteral("%1 / %2").arg(n).arg(allLogLines_.size()));
    logMatchLabel_->setVisible(filtering && !allLogLines_.isEmpty());
  }
}

void BottomStatusPanel::setProblem(const QString& text) {
  if (!problem_) return;
  if (text.isEmpty()) {
    problem_->clear();
    problem_->hide();
    return;
  }
  problem_->setText(text);
  problem_->show();
}

void BottomStatusPanel::setTaskStatus(const QString& text) {
  if (!task_) return;
  const QString t = text.trimmed();
  if (t.isEmpty() || t == QStringLiteral("无后台任务")) {
    task_->setText(QStringLiteral("无后台任务"));
    task_->hide();
    return;
  }
  task_->setText(t);
  task_->show();
}
