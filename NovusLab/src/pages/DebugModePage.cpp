#include "pages/DebugModePage.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextBlock>
#include <QTextCursor>
#include <QVBoxLayout>

DebugModePage::DebugModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);

  banner_ = new QWidget(this);
  auto* bannerLayout = new QHBoxLayout(banner_);
  bannerLayout->addWidget(
      new QLabel(QStringLiteral("先附加进程后再使用调试面（D18 同类提示）。"), banner_));
  root->addWidget(banner_);

  auto* body = new QHBoxLayout();

  auto* left = new QVBoxLayout();
  enterDebugBtn_ = new QPushButton(QStringLiteral("进入调试"), this);
  enterDebugBtn_->setEnabled(false);
  connect(enterDebugBtn_, &QPushButton::clicked, this, &DebugModePage::enterDebugRequested);
  left->addWidget(enterDebugBtn_);

  left->addWidget(new QLabel(QStringLiteral("模块（D67 · 【NovusDbg】N-09 子集）"), this));
  modules_ = new QListWidget(this);
  modules_->addItem(QStringLiteral("（进入调试并停住后列出）"));
  left->addWidget(modules_, 1);

  left->addWidget(new QLabel(QStringLiteral("线程（D67/D72 · 双击切换）"), this));
  threads_ = new QListWidget(this);
  threads_->addItem(QStringLiteral("（进入调试并停住后列出）"));
  threads_->setToolTip(QStringLiteral("D72 ★A：双击 TID 切换视图线程（反汇+寄存器）"));
  auto parseTid = [](const QString& t, quint32* out) -> bool {
    if (!out) return false;
    const int idx = t.indexOf(QStringLiteral("TID="));
    if (idx < 0) return false;
    bool ok = false;
    const quint32 tid = t.mid(idx + 4).section(QLatin1Char(' '), 0, 0).toUInt(&ok);
    if (!ok || tid == 0) return false;
    *out = tid;
    return true;
  };
  connect(threads_, &QListWidget::itemDoubleClicked, this, [this, parseTid](QListWidgetItem* item) {
    if (!item) return;
    quint32 tid = 0;
    if (!parseTid(item->text(), &tid)) return;
    emit threadSelected(tid);
  });
  left->addWidget(threads_, 1);
  auto* thrRow = new QHBoxLayout();
  auto* susBtn = new QPushButton(QStringLiteral("挂起线程"), this);
  susBtn->setToolTip(QStringLiteral("D74 ★A：SuspendThread（拒绝挂起 engine 线程）"));
  connect(susBtn, &QPushButton::clicked, this, [this, parseTid]() {
    const auto* item = threads_->currentItem();
    if (!item) return;
    quint32 tid = 0;
    if (!parseTid(item->text(), &tid)) return;
    emit threadSuspendRequested(tid);
  });
  auto* resBtn = new QPushButton(QStringLiteral("恢复线程"), this);
  resBtn->setToolTip(QStringLiteral("D74 ★A：ResumeThread"));
  connect(resBtn, &QPushButton::clicked, this, [this, parseTid]() {
    const auto* item = threads_->currentItem();
    if (!item) return;
    quint32 tid = 0;
    if (!parseTid(item->text(), &tid)) return;
    emit threadResumeRequested(tid);
  });
  thrRow->addWidget(susBtn);
  thrRow->addWidget(resBtn);
  left->addLayout(thrRow);

  left->addWidget(new QLabel(QStringLiteral("断点（【NovusDbg】Soft / HW / 条件）"), this));
  breakpoints_ = new QListWidget(this);
  breakpoints_->addItem(QStringLiteral("（进入调试后：双击 Soft；或「下硬件断」）"));
  left->addWidget(breakpoints_, 1);
  deleteBpBtn_ = new QPushButton(QStringLiteral("删除选中断点"), this);
  deleteBpBtn_->setEnabled(false);
  connect(deleteBpBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr)) return;
    emit deleteBreakpointRequested(addr);
  });
  left->addWidget(deleteBpBtn_);
  hwBpBtn_ = new QPushButton(QStringLiteral("下硬件断（执行）"), this);
  hwBpBtn_->setEnabled(false);
  hwBpBtn_->setToolTip(
      QStringLiteral("D58 ★A：对反汇当前行设【NovusDbg】EXECUTE HW（最多 4 槽）"));
  connect(hwBpBtn_, &QPushButton::clicked, this, [this]() {
    quint64 addr = 0;
    if (!currentDisasmAddr(&addr)) return;
    emit hardwareBreakpointAddressRequested(addr);
  });
  left->addWidget(hwBpBtn_);
  hwWriteBpBtn_ = new QPushButton(QStringLiteral("下写断（HW-W）"), this);
  hwWriteBpBtn_->setEnabled(false);
  hwWriteBpBtn_->setToolTip(
      QStringLiteral("D59/D63：【NovusDbg】WRITE + size 1/2/4/8；手输地址（可预填反汇行）"));
  connect(hwWriteBpBtn_, &QPushButton::clicked, this, [this]() {
    QString pref;
    quint64 cur = 0;
    if (currentDisasmAddr(&cur)) pref = QStringLiteral("0x%1").arg(cur, 0, 16);
    bool ok = false;
    const QString text = QInputDialog::getText(
        this, QStringLiteral("写硬件断点"),
        QStringLiteral("监视写入地址（hex，可带 0x）\n与执行型共 4 个 DR 槽"),
        QLineEdit::Normal, pref, &ok);
    if (!ok) return;
    quint64 addr = 0;
    if (!parseHexAddr(text.trimmed(), &addr) || addr == 0) return;
    const QStringList sizes = {QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("4"),
                               QStringLiteral("8")};
    bool okSz = false;
    const QString szText = QInputDialog::getItem(
        this, QStringLiteral("写硬件断点"), QStringLiteral("监视宽度（字节）"), sizes, 0, false,
        &okSz);
    if (!okSz) return;
    const quint32 sizeBytes = static_cast<quint32>(szText.toUInt());
    emit hardwareWriteBreakpointAddressRequested(addr, sizeBytes);
  });
  left->addWidget(hwWriteBpBtn_);
  memBpBtn_ = new QPushButton(QStringLiteral("下内存断"), this);
  memBpBtn_->setEnabled(false);
  memBpBtn_->setToolTip(
      QStringLiteral("D60/D62：【NovusDbg】Mem-W / Mem-R / Mem-X；基址+长度（默认 0x1000）"));
  connect(memBpBtn_, &QPushButton::clicked, this, [this]() {
    const QStringList kinds = {QStringLiteral("写（Mem-W）"), QStringLiteral("读（Mem-R）"),
                               QStringLiteral("执行（Mem-X）")};
    bool okKind = false;
    const QString kindText = QInputDialog::getItem(
        this, QStringLiteral("内存断点"), QStringLiteral("类型"), kinds, 0, false, &okKind);
    if (!okKind) return;
    const int kind = kinds.indexOf(kindText);  // 0=W 1=R 2=X
    if (kind < 0) return;

    QString pref;
    quint64 cur = 0;
    if (currentDisasmAddr(&cur)) pref = QStringLiteral("0x%1").arg(cur, 0, 16);
    bool okAddr = false;
    const QString baseText = QInputDialog::getText(
        this, QStringLiteral("内存断点"), QStringLiteral("基址（hex）"), QLineEdit::Normal, pref,
        &okAddr);
    if (!okAddr) return;
    quint64 base = 0;
    if (!parseHexAddr(baseText.trimmed(), &base) || base == 0) return;
    bool okLen = false;
    const int len = QInputDialog::getInt(this, QStringLiteral("内存断点"),
                                         QStringLiteral("长度（字节）"), 0x1000, 1,
                                         16 * 1024 * 1024, 1, &okLen);
    if (!okLen) return;
    emit memoryBreakpointRequested(base, static_cast<quint64>(len), kind);
  });
  left->addWidget(memBpBtn_);
  condBpBtn_ = new QPushButton(QStringLiteral("设条件（breakCondition）"), this);
  condBpBtn_->setEnabled(false);
  condBpBtn_->setToolTip(QStringLiteral(
      "【NovusDbg】表达式：rax==0 / [rsp]==1 / mod.main()!=0 / kernel32.GetProcAddress；"
      "Soft/HW/Mem 均可；空=清条件"));
  connect(condBpBtn_, &QPushButton::clicked, this, [this]() {
    const auto* item = breakpoints_->currentItem();
    if (!item) return;
    quint64 addr = 0;
    if (!parseAddrFromBpRow(item->text(), &addr)) return;
    QString current;
    const QString row = item->text();
    const int sep = row.lastIndexOf(QStringLiteral("·"));
    if (sep >= 0) {
      const QString after = row.mid(sep + 1).trimmed();
      if (!after.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("DR"), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("len="), Qt::CaseInsensitive) &&
          !after.startsWith(QStringLiteral("sz="), Qt::CaseInsensitive))
        current = after;
    }
    bool ok = false;
    const QString expr = QInputDialog::getText(
        this, QStringLiteral("断点条件"),
        QStringLiteral("breakCondition @ 0x%1\n（空=无条件必停；Soft/HW/Mem）").arg(addr, 0, 16),
        QLineEdit::Normal, current, &ok);
    if (!ok) return;
    emit breakpointConditionRequested(addr, expr);
  });
  left->addWidget(condBpBtn_);

  auto* helpBtn = new QPushButton(QStringLiteral("条件语法帮助"), this);
  helpBtn->setToolTip(QStringLiteral("D64 ★C：P-cond-help 薄窗"));
  connect(helpBtn, &QPushButton::clicked, this, [this]() { emit conditionHelpRequested(); });
  left->addWidget(helpBtn);

  auto* viewRow = new QHBoxLayout();
  auto* graphBtn = new QPushButton(QStringLiteral("Graph"), this);
  graphBtn->setToolTip(QStringLiteral("D64 ★F：CIP 控制流草图（Zydis 分支）"));
  connect(graphBtn, &QPushButton::clicked, this, [this]() { emit graphRequested(); });
  viewRow->addWidget(graphBtn);
  auto* sourceBtn = new QPushButton(QStringLiteral("Source"), this);
  sourceBtn->setToolTip(QStringLiteral("D64 ★F：dbghelp 行号（需 PDB）"));
  connect(sourceBtn, &QPushButton::clicked, this, [this]() { emit sourceRequested(); });
  viewRow->addWidget(sourceBtn);
  auto* traceBtn = new QPushButton(QStringLiteral("Trace"), this);
  traceBtn->setToolTip(QStringLiteral("D66 ★C：闸停 CIP 流（薄 Trace，非完整引擎）"));
  connect(traceBtn, &QPushButton::clicked, this, [this]() { emit traceRequested(); });
  viewRow->addWidget(traceBtn);
  auto* stackBtn = new QPushButton(QStringLiteral("Call Stack"), this);
  stackBtn->setToolTip(QStringLiteral("D67 ★C：StackWalk64 薄列表（非完整 CallStack 视图）"));
  connect(stackBtn, &QPushButton::clicked, this, [this]() { emit callStackRequested(); });
  viewRow->addWidget(stackBtn);
  left->addLayout(viewRow);

  auto* memRow = new QHBoxLayout();
  auto* mapBtn = new QPushButton(QStringLiteral("Memory Map"), this);
  mapBtn->setToolTip(QStringLiteral("D68 ★A：【NovusDbg】N-08 VirtualQueryEx 子集"));
  connect(mapBtn, &QPushButton::clicked, this, [this]() { emit memoryMapRequested(); });
  memRow->addWidget(mapBtn);
  auto* dumpBtn = new QPushButton(QStringLiteral("Dump"), this);
  dumpBtn->setToolTip(QStringLiteral("D68 ★B：【NovusDbg】N-16 hex Dump 子集"));
  connect(dumpBtn, &QPushButton::clicked, this, [this]() { emit memoryDumpRequested(); });
  memRow->addWidget(dumpBtn);
  auto* stackBtn2 = new QPushButton(QStringLiteral("Stack"), this);
  stackBtn2->setToolTip(QStringLiteral("D72 ★B：【NovusDbg】N-17 栈数据子集 · 自 CSP hex"));
  connect(stackBtn2, &QPushButton::clicked, this, [this]() { emit stackDumpRequested(); });
  memRow->addWidget(stackBtn2);
  left->addLayout(memRow);

  disasm_ = new QPlainTextEdit(this);
  disasm_->setReadOnly(true);
  disasm_->setPlainText(
      QStringLiteral("; 反汇（N-04 · 【NovusDbg】对齐）\n"
                     "; 进入调试并首停后显示 IP 附近指令\n"
                     "; 双击 Soft；HW 执行/写(size)；Mem-W/R/X（D60/62）\n"));
  disasm_->viewport()->installEventFilter(this);
  disasm_->setToolTip(QStringLiteral("双击 SoftBP；HW/Mem 见左侧按钮"));

  regs_ = new QPlainTextEdit(this);
  regs_->setReadOnly(true);
  regs_->setPlainText(QStringLiteral("寄存器（N-12）\n"));

  status_ = new QLabel(QStringLiteral("A · 调试"), this);

  body->addLayout(left, 1);
  body->addWidget(disasm_, 3);
  body->addWidget(regs_, 1);
  root->addLayout(body, 1);
  root->addWidget(status_);

  setAttached(false);
  setBreakpointUiEnabled(false);
}

bool DebugModePage::eventFilter(QObject* watched, QEvent* event) {
  if (watched == disasm_->viewport() && event->type() == QEvent::MouseButtonDblClick &&
      bpUiEnabled_) {
    const auto* me = static_cast<QMouseEvent*>(event);
    QTextCursor cur = disasm_->cursorForPosition(me->pos());
    const QString line = cur.block().text();
    quint64 addr = 0;
    if (parseAddrFromDisasmLine(line, &addr)) {
      emit breakpointAddressRequested(addr);
      return true;
    }
  }
  return QWidget::eventFilter(watched, event);
}

bool DebugModePage::parseHexAddr(const QString& token, quint64* out) {
  if (!out || token.isEmpty()) return false;
  QString t = token.trimmed();
  if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
  if (t.isEmpty()) return false;
  bool ok = false;
  const quint64 v = t.toULongLong(&ok, 16);
  if (!ok) return false;
  *out = v;
  return true;
}

bool DebugModePage::parseAddrFromDisasmLine(const QString& line, quint64* out) const {
  const QString s = line.trimmed();
  if (s.isEmpty() || s.startsWith(QLatin1Char(';'))) return false;
  // buildDisasm: "0123456789abcdef  instr"
  const QString token = s.section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
  return parseHexAddr(token, out);
}

bool DebugModePage::parseAddrFromBpRow(const QString& row, quint64* out) const {
  // "Soft · 0xADDR" | "Soft · 0xADDR  ·  cond" | "HW · DRn · 0xADDR" | legacy "0xADDR"
  const int idx = row.indexOf(QStringLiteral("0x"), 0, Qt::CaseInsensitive);
  if (idx < 0) return false;
  int end = idx + 2;
  while (end < row.size()) {
    const QChar c = row.at(end);
    if (!((c >= QLatin1Char('0') && c <= QLatin1Char('9')) ||
          (c >= QLatin1Char('a') && c <= QLatin1Char('f')) ||
          (c >= QLatin1Char('A') && c <= QLatin1Char('F'))))
      break;
    ++end;
  }
  return parseHexAddr(row.mid(idx, end - idx), out);
}

bool DebugModePage::currentDisasmAddr(quint64* out) const {
  if (!out || !disasm_) return false;
  const QString line = disasm_->textCursor().block().text();
  return parseAddrFromDisasmLine(line, out);
}

void DebugModePage::setAttached(bool attached) {
  banner_->setVisible(!attached);
  if (!attached) {
    status_->setText(QStringLiteral("A · 调试 · 未附加"));
  } else {
    status_->setText(QStringLiteral("A · 调试 · 已锚定（可进入调试）"));
  }
}

void DebugModePage::setEnterDebugEnabled(bool on) {
  enterDebugBtn_->setEnabled(on);
}

void DebugModePage::setStoppedSnapshot(const QStringList& disasmLines, const QString& regsText) {
  disasm_->setPlainText(disasmLines.join(QLatin1Char('\n')));
  regs_->setPlainText(regsText);
  status_->setText(QStringLiteral("A · 调试 · 已停住（反汇+寄存器）"));
}

void DebugModePage::setModuleRows(const QStringList& rows) {
  modules_->clear();
  if (rows.isEmpty()) {
    modules_->addItem(QStringLiteral("（无模块 / 枚举失败）"));
  } else {
    modules_->addItems(rows);
  }
}

void DebugModePage::setThreadRows(const QStringList& rows) {
  threads_->clear();
  if (rows.isEmpty()) {
    threads_->addItem(QStringLiteral("（无线程 / 枚举失败）"));
  } else {
    threads_->addItems(rows);
  }
}

void DebugModePage::setBreakpointRows(const QStringList& rows) {
  breakpoints_->clear();
  if (rows.isEmpty()) {
    breakpoints_->addItem(bpUiEnabled_
                              ? QStringLiteral("（无用户断点 · 双击 Soft / 「下硬件断」）")
                              : QStringLiteral("（进入调试后：双击 Soft / 「下硬件断」）"));
  } else {
    breakpoints_->addItems(rows);
  }
}

void DebugModePage::setBreakpointUiEnabled(bool on) {
  bpUiEnabled_ = on;
  deleteBpBtn_->setEnabled(on);
  if (condBpBtn_) condBpBtn_->setEnabled(on);
  if (hwBpBtn_) hwBpBtn_->setEnabled(on);
  if (hwWriteBpBtn_) hwWriteBpBtn_->setEnabled(on);
  if (memBpBtn_) memBpBtn_->setEnabled(on);
  if (!on && breakpoints_->count() <= 1) {
    // keep placeholder unless backend pushed rows
  }
}

void DebugModePage::showDisconnectedReadonly(bool on) {
  disasm_->setEnabled(true);
  regs_->setEnabled(true);
  if (on) {
    status_->setText(QStringLiteral("A · 调试 · 已断开（最后一帧只读 · D17）"));
    enterDebugBtn_->setEnabled(false);
    setBreakpointUiEnabled(false);
    if (modules_) {
      modules_->clear();
      modules_->addItem(QStringLiteral("（已断开）"));
    }
    if (threads_) {
      threads_->clear();
      threads_->addItem(QStringLiteral("（已断开）"));
    }
  }
}
