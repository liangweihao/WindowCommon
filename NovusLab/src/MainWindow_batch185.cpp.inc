bool MainWindow::tryToolActionBatch185(const QString& id) {
  QString err;
  auto tip = [this]() -> quint64 { return toolTipAddr(); };
  auto showText = [this](const QString& title, const QString& body) {
    showToolTextDialog(title, body);
  };
  auto jumpViewAt = [this](quint64 addr, const QString& tag) { toolJumpViewAt(addr, tag); };

  if (id == QStringLiteral("bp-fail-mark") || id == QStringLiteral("bp-ok-mark")) {
    QStringList out;
    for (const QString& row : debugBackend_->breakpointRowsWithCondition()) {
      const int sep = row.lastIndexOf(QStringLiteral("  ·  "));
      const QString expr = sep >= 0 ? row.mid(sep + 4).trimmed() : QString();
      const int v = expr.isEmpty() ? -1 : debugBackend_->evalConditionExpr(expr);
      const bool fail = (v < 0);
      if (id == QStringLiteral("bp-fail-mark") && fail)
        out << QStringLiteral("[FAIL] ") + row;
      else if (id == QStringLiteral("bp-ok-mark") && !fail && v >= 0)
        out << QStringLiteral("[OK] ") + row;
    }
    if (out.isEmpty())
      bottom_->appendLog(QStringLiteral("无匹配行"));
    else
      showText(id, out.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("bp-edit-from-list")) {
    const QStringList rows = debugBackend_->breakpointRowsWithCondition();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("无条件断点"));
      return true;
    }
    bool ok = false;
    const QString pick = QInputDialog::getItem(this, QStringLiteral("选条件行"), QStringLiteral("行"),
                                               rows, 0, false, &ok);
    if (!ok) return true;
    const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
    const auto m = hx.match(pick);
    if (!m.hasMatch()) {
      bottom_->setProblem(QStringLiteral("无地址"));
      return true;
    }
    bool aok = false;
    const quint64 a = m.captured(1).toULongLong(&aok, 16);
    if (!aok || !a) return true;
    const QString cur = debugBackend_->conditionAtAddress(a);
    const QString expr = QInputDialog::getText(this, QStringLiteral("编辑条件"),
                                               QStringLiteral("0x%1").arg(a, 0, 16), QLineEdit::Normal,
                                               cur, &ok);
    if (!ok) return true;
    debugBackend_->setUserBreakpointCondition(a, expr.trimmed());
    debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
    bottom_->appendLog(QStringLiteral("条件已更新"));
    return true;
  }
  if (id == QStringLiteral("bp-clear-failed")) {
    int n = 0;
    for (const QString& row : debugBackend_->validateBreakpointConditions()) {
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(row);
      if (!m.hasMatch()) continue;
      bool aok = false;
      const quint64 a = m.captured(1).toULongLong(&aok, 16);
      if (!aok || !a) continue;
      debugBackend_->setUserBreakpointCondition(a, QString());
      ++n;
    }
    debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
    bottom_->appendLog(QStringLiteral("已清失败条件 %1").arg(n));
    return true;
  }
  if (id == QStringLiteral("bp-revalidate")) {
    const QStringList bad = debugBackend_->validateBreakpointConditions();
    showText(QStringLiteral("再校验"),
             QStringLiteral("失败=%1\n%2")
                 .arg(bad.size())
                 .arg(bad.isEmpty() ? QStringLiteral("(无)") : bad.join(QLatin1Char('\n'))));
    return true;
  }
  if (id == QStringLiteral("bp-cond-stats")) {
    const int all = debugBackend_->userBreakpointRows().size();
    const int cond = debugBackend_->breakpointRowsWithCondition().size();
    const int fail = debugBackend_->validateBreakpointConditions().size();
    bottom_->appendLog(QStringLiteral("断点=%1 有条件=%2 失败=%3").arg(all).arg(cond).arg(fail));
    return true;
  }
  if (id == QStringLiteral("bp-copy-failed")) {
    const QStringList bad = debugBackend_->validateBreakpointConditions();
    QApplication::clipboard()->setText(bad.join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("已复制失败 %1").arg(bad.size()));
    return true;
  }
  if (id == QStringLiteral("bp-set-1-all-soft") || id == QStringLiteral("bp-set-0-all-soft")) {
    const QString expr = (id.endsWith(QStringLiteral("1-all-soft"))) ? QStringLiteral("1")
                                                                     : QStringLiteral("0");
    const int n = debugBackend_->applyConditionToAllSoft(expr);
    debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
    bottom_->appendLog(QStringLiteral("Soft 条件=%1 ×%2").arg(expr).arg(n));
    return true;
  }
  if (id == QStringLiteral("bp-hw-conds") || id == QStringLiteral("bp-soft-conds")) {
    QStringList out;
    const QStringList src = (id == QStringLiteral("bp-hw-conds"))
                                ? debugBackend_->hardwareBreakpointRows()
                                : debugBackend_->softBreakpointRows();
    for (const QString& row : src) {
      if (row.contains(QStringLiteral("  ·  "))) out << row;
    }
    if (out.isEmpty())
      bottom_->setProblem(QStringLiteral("无匹配"));
    else
      showText(id, out.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("bp-export-conds")) {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出条件"), QStringLiteral("bp-conds.txt"),
        QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return true;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写文件"));
      return true;
    }
    QTextStream out(&f);
    out << debugBackend_->breakpointRowsWithCondition().join(QLatin1Char('\n'));
    bottom_->appendLog(QStringLiteral("条件已导出"));
    return true;
  }
  if (id == QStringLiteral("trace-cols-hint")) {
    showText(QStringLiteral("Trace 列"),
             QStringLiteral("现行薄 Trace 行≈ reason + CIP + 助记符 + 可选 regs。\n"
                            "列勾选 UI 未接（磨合 Trace 字段）。\n"));
    return true;
  }
  if (id == QStringLiteral("trace-strip-regs") || id == QStringLiteral("trace-only-cip") ||
      id == QStringLiteral("trace-only-instr")) {
    QStringList out;
    const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
    for (QString row : debugBackend_->traceLogRows()) {
      if (id == QStringLiteral("trace-strip-regs")) {
        const int p = row.indexOf(QStringLiteral("  rax="));
        const int p2 = row.indexOf(QStringLiteral("  eax="));
        const int cut = (p >= 0) ? p : p2;
        if (cut >= 0) row = row.left(cut);
        out << row;
      } else if (id == QStringLiteral("trace-only-cip")) {
        const auto m = hx.match(row);
        out << (m.hasMatch() ? (QStringLiteral("0x") + m.captured(1)) : row);
      } else {
        const auto m = hx.match(row);
        if (!m.hasMatch()) {
          out << row;
          continue;
        }
        const int after = m.capturedEnd(0);
        QString rest = row.mid(after).trimmed();
        const int reg = rest.indexOf(QStringLiteral("  rax="));
        const int reg2 = rest.indexOf(QStringLiteral("  eax="));
        const int cut = (reg >= 0) ? reg : reg2;
        if (cut >= 0) rest = rest.left(cut).trimmed();
        out << rest;
      }
    }
    showText(id, out.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("trace-filter-mod")) {
    bool ok = false;
    const QString filt = QInputDialog::getText(this, QStringLiteral("模块过滤"), QStringLiteral("子串"),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok) return true;
    const QString f = filt.trimmed().toLower();
    QStringList kept;
    for (const QString& row : debugBackend_->traceRowsWithModule()) {
      if (f.isEmpty() || row.toLower().contains(f)) kept << row;
    }
    showText(QStringLiteral("Trace 模块过滤"), kept.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("trace-filter-reason")) {
    bool ok = false;
    const QString filt = QInputDialog::getText(this, QStringLiteral("reason 前缀"), QStringLiteral("前缀"),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok) return true;
    const QString f = filt.trimmed();
    QStringList kept;
    for (const QString& row : debugBackend_->traceLogRows()) {
      if (f.isEmpty() || row.startsWith(f)) kept << row;
    }
    showText(QStringLiteral("Trace reason"), kept.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("trace-export-mod")) {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 Trace+模块"), QStringLiteral("trace-mod.txt"),
        QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return true;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写文件"));
      return true;
    }
    QTextStream out(&f);
    out << debugBackend_->traceRowsWithModule().join(QLatin1Char('\n'));
    bottom_->appendLog(QStringLiteral("Trace+模块已导出"));
    return true;
  }
  if (id == QStringLiteral("trace-head-n")) {
    bool ok = false;
    const int n =
        QInputDialog::getInt(this, QStringLiteral("前 N"), QStringLiteral("N"), 20, 1, 2000, 1, &ok);
    if (!ok) return true;
    QStringList rows = debugBackend_->traceLogRows();
    if (rows.size() > n) rows = rows.mid(0, n);
    showText(QStringLiteral("Trace 前N"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("trace-pause-hint")) {
    showText(QStringLiteral("Trace 采点"),
             QStringLiteral("开录后需闸停才会追加行；Step/命中断点均可。\n"));
    return true;
  }
  if (id == QStringLiteral("trace-size-cap")) {
    bottom_->appendLog(QStringLiteral("Trace 行=%1（后端上限见 kMaxTraceRows）")
                           .arg(debugBackend_->traceLogRows().size()));
    return true;
  }
  if (id == QStringLiteral("trace-clear-keep-on")) {
    const bool on = debugBackend_->isTraceRecording();
    debugBackend_->clearTraceLog();
    if (on) debugBackend_->setTraceRecording(true);
    bottom_->appendLog(QStringLiteral("已清空；开录=%1").arg(on ? 1 : 0));
    return true;
  }
  if (id == QStringLiteral("trace-sample-last")) {
    const QStringList rows = debugBackend_->traceLogRows();
    if (rows.isEmpty()) {
      bottom_->setProblem(QStringLiteral("Trace 空"));
      return true;
    }
    showText(QStringLiteral("末行"), rows.last());
    return true;
  }
  if (id == QStringLiteral("trace-search-instr")) {
    bool ok = false;
    const QString filt = QInputDialog::getText(this, QStringLiteral("助记符"), QStringLiteral("子串"),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok) return true;
    const QString f = filt.trimmed().toLower();
    QStringList kept;
    for (const QString& row : debugBackend_->traceLogRows()) {
      if (f.isEmpty() || row.toLower().contains(f)) kept << row;
    }
    showText(QStringLiteral("Trace 助记符"), kept.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("sym-tree-deep")) {
    showText(QStringLiteral("符号树深"), debugBackend_->symbolTreeText(16).join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("sym-tree-shallow")) {
    showText(QStringLiteral("符号树浅"), debugBackend_->symbolTreeText(3).join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("sym-mod-bases")) {
    QStringList out;
    const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
    for (const QString& row : debugBackend_->buildModuleRows()) {
      const auto m = hx.match(row);
      if (m.hasMatch()) out << (QStringLiteral("0x") + m.captured(1) + QStringLiteral("  ") + row);
    }
    showText(QStringLiteral("模块基"), out.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("sym-copy-tree")) {
    QApplication::clipboard()->setText(debugBackend_->symbolTreeText(8).join(QLatin1Char('\n')));
    bottom_->appendLog(QStringLiteral("文本树已复制"));
    return true;
  }
  if (id == QStringLiteral("sym-filter-tree")) {
    bool ok = false;
    const QString filt = QInputDialog::getText(this, QStringLiteral("树过滤"), QStringLiteral("子串"),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok) return true;
    const QString f = filt.trimmed().toLower();
    QStringList kept;
    for (const QString& row : debugBackend_->symbolTreeText(8)) {
      if (f.isEmpty() || row.toLower().contains(f)) kept << row;
    }
    showText(QStringLiteral("过滤树"), kept.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("sym-export-page")) {
    quint64 base = 0, sz = 0;
    if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    bool ok = false;
    const int from =
        QInputDialog::getInt(this, QStringLiteral("起"), QStringLiteral("从(1)"), 1, 1, 100000, 1, &ok);
    if (!ok) return true;
    const int to =
        QInputDialog::getInt(this, QStringLiteral("止"), QStringLiteral("到"), from + 31, from, 100000,
                             1, &ok);
    if (!ok) return true;
    QStringList ex = debugBackend_->buildModuleExportRows(base);
    if (from > ex.size()) {
      bottom_->setProblem(QStringLiteral("超出"));
      return true;
    }
    ex = ex.mid(from - 1, to - from + 1);
    showText(QStringLiteral("导出页"), ex.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("sym-count-all-exports")) {
    quint64 base = 0, sz = 0;
    if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    bottom_->appendLog(
        QStringLiteral("导出=%1").arg(debugBackend_->buildModuleExportRows(base).size()));
    return true;
  }
  if (id == QStringLiteral("sym-goto-by-rva")) {
    quint64 base = 0, sz = 0;
    if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
      bottom_->setProblem(err.isEmpty() ? QStringLiteral("无模块基") : err);
      return true;
    }
    bool ok = false;
    const QString hex = QInputDialog::getText(this, QStringLiteral("RVA"), QStringLiteral("十六进制"),
                                              QLineEdit::Normal, QString(), &ok);
    if (!ok || hex.trimmed().isEmpty()) return true;
    QString s = hex.trimmed();
    if (s.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) s = s.mid(2);
    bool aok = false;
    const quint64 rva = s.toULongLong(&aok, 16);
    if (!aok) {
      bottom_->setProblem(QStringLiteral("RVA 无效"));
      return true;
    }
    jumpViewAt(base + rva, QStringLiteral("RVA"));
    return true;
  }
  if (id == QStringLiteral("sym-import-names")) {
    QStringList rows;
    QVector<quint64> addrs;
    if (!debugBackend_->buildImportRows(tip(), &rows, &addrs, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    showText(QStringLiteral("导入"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("sym-import-follow-n")) {
    QStringList rows;
    QVector<quint64> addrs;
    if (!debugBackend_->buildImportRows(tip(), &rows, &addrs, &err) || addrs.isEmpty()) {
      bottom_->setProblem(err.isEmpty() ? QStringLiteral("无导入") : err);
      return true;
    }
    bool ok = false;
    const int n = QInputDialog::getInt(this, QStringLiteral("第 N 导入"), QStringLiteral("N(1起)"), 1, 1,
                                       addrs.size(), 1, &ok);
    if (!ok) return true;
    jumpViewAt(addrs[n - 1], QStringLiteral("IATN"));
    return true;
  }
  if (id == QStringLiteral("sym-section-names")) {
    QStringList rows;
    QVector<quint64> addrs;
    if (!debugBackend_->buildSectionRows(tip(), &rows, &addrs, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    showText(QStringLiteral("段"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("sym-entry-label")) {
    quint64 entry = 0;
    QString label;
    if (!debugBackend_->buildEntryAddr(tip(), &entry, &label, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    showText(QStringLiteral("入口"), QStringLiteral("%1\n0x%2").arg(label).arg(entry, 0, 16));
    return true;
  }
  if (id == QStringLiteral("sym-tls-count")) {
    QStringList rows;
    QVector<quint64> addrs;
    if (!debugBackend_->buildTlsCallbackRows(tip(), &rows, &addrs, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    bottom_->appendLog(QStringLiteral("TLS=%1").arg(rows.size()));
    return true;
  }
  if (id == QStringLiteral("sym-reloc-count")) {
    QStringList rows;
    QVector<quint64> addrs;
    if (!debugBackend_->buildRelocHeadRows(tip(), &rows, &addrs, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    bottom_->appendLog(QStringLiteral("reloc头=%1").arg(rows.size()));
    return true;
  }
  if (id == QStringLiteral("src-panel2") || id == QStringLiteral("src-copy-all")) {
    const QString hint = debugBackend_->buildSourceHint();
    if (id == QStringLiteral("src-copy-all")) {
      QApplication::clipboard()->setText(hint);
      bottom_->appendLog(QStringLiteral("源提示已复制"));
      return true;
    }
    showText(QStringLiteral("源提示"), hint);
    return true;
  }
  if (id == QStringLiteral("src-follow2") || id == QStringLiteral("src-sync-disasm")) {
    QString text;
    quint64 cip = 0;
    if (!debugBackend_->buildSourceFollow(&text, &cip, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    if (id == QStringLiteral("src-follow2")) showText(QStringLiteral("源跟"), text);
    if (cip) jumpViewAt(cip, QStringLiteral("源CIP"));
    return true;
  }
  if (id == QStringLiteral("src-status")) {
    QString text;
    quint64 cip = 0;
    const bool ok = debugBackend_->buildSourceFollow(&text, &cip, &err);
    bottom_->appendLog(QStringLiteral("源状态 ok=%1 cip=0x%2 len=%3")
                           .arg(ok ? 1 : 0)
                           .arg(cip, 0, 16)
                           .arg(text.size()));
    return true;
  }
  if (id == QStringLiteral("handles-count3")) {
    quint32 c = 0;
    if (!debugBackend_->processHandleCount(&c, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    bottom_->appendLog(QStringLiteral("句柄=%1").arg(c));
    return true;
  }
  if (id == QStringLiteral("ldr-l1-again")) {
    showText(QStringLiteral("LDR-L1"),
             QStringLiteral("真 PEB_LDR 未接；模块列表顶替：\n\n") +
                 debugBackend_->buildModuleRows().join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("teb-tid2")) {
    bottom_->appendLog(QStringLiteral("视图 TID=%1").arg(debugBackend_->viewThreadId()));
    return true;
  }
  if (id == QStringLiteral("peb-follow2") || id == QStringLiteral("peb-copy3")) {
    const quint64 peb = debugBackend_->pebAddress(&err);
    if (!peb) {
      bottom_->setProblem(err);
      return true;
    }
    if (id == QStringLiteral("peb-copy3")) {
      QApplication::clipboard()->setText(QStringLiteral("0x%1").arg(peb, 0, 16));
      bottom_->appendLog(QStringLiteral("PEB 已复制"));
      return true;
    }
    jumpViewAt(peb, QStringLiteral("PEB"));
    return true;
  }
  if (id == QStringLiteral("tcp-show2")) {
    QStringList rows;
    if (!debugBackend_->buildTcpRowsForDebugPid(&rows, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    showText(QStringLiteral("TCP"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("priv-show2")) {
    QStringList rows;
    if (!debugBackend_->buildPrivilegeRows(&rows, &err)) {
      bottom_->setProblem(err);
      return true;
    }
    showText(QStringLiteral("特权"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("antidebug2")) {
    const QString t = debugBackend_->buildAntiDebugHint(&err);
    if (t.isEmpty()) {
      bottom_->setProblem(err);
      return true;
    }
    showText(QStringLiteral("反调试"), t);
    return true;
  }
  if (id == QStringLiteral("table-unfreeze2")) {
    addressTable_->setAllFrozen(false);
    bottom_->appendLog(QStringLiteral("地址表已解冻"));
    return true;
  }
  if (id == QStringLiteral("table-count2")) {
    int total = 0, frozen = 0;
    addressTable_->countRows(&total, &frozen);
    bottom_->appendLog(QStringLiteral("表 总=%1 冻=%2").arg(total).arg(frozen));
    return true;
  }
  if (id == QStringLiteral("refresh-bp2")) {
    debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
    bottom_->appendLog(QStringLiteral("断点已刷新"));
    return true;
  }
  if (id == QStringLiteral("softbp-here2")) {
    const quint64 a = tip();
    if (!a) {
      bottom_->setProblem(QStringLiteral("无当前址"));
      return true;
    }
    debugBackend_->setUserBreakpoint(a);
    debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
    bottom_->appendLog(QStringLiteral("SoftBP @ 0x%1").arg(a, 0, 16));
    return true;
  }
  if (id == QStringLiteral("copy-cip2")) {
    const quint64 c = debugBackend_->currentCip();
    QApplication::clipboard()->setText(QStringLiteral("0x%1").arg(c, 0, 16));
    bottom_->appendLog(QStringLiteral("CIP 已复制"));
    return true;
  }
  if (id == QStringLiteral("batch185-index")) {
    showText(QStringLiteral("批185"),
             QStringLiteral("见 docs/fb-batch-185-2026-12-15.md（80 项）\n"));
    return true;
  }
  if (id == QStringLiteral("help-batch185")) {
    showText(QStringLiteral("批185手测"),
             QStringLiteral("1) 条件 FAIL/OK 标记、列表编辑、清失败、统计\n"
                            "2) Trace 去regs/只CIP/模块过滤/导出+模块\n"
                            "3) 符号深浅树、RVA跟跳、导入第N、段/TLS计数\n"
                            "4) 源面板/跟CIP；LDR-L1；TCP/特权；表解冻\n"
                            "5) 桩项与召回185\n"));
    return true;
  }
  if (id == QStringLiteral("recall-185")) {
    showText(QStringLiteral("召回185"),
             QStringLiteral("磨合条件断点 UX\n磨合 Trace 字段\n磨合符号树\n磨合源码窗\n磨合 PDB\n"
                            "磨合句柄视图\n磨合 LDR\n磨合 TEB 视图\n"
                            "SSOT: docs/fb-batch-185-2026-12-15.md\n"));
    return true;
  }
  if (id == QStringLiteral("bp-red-ui-stub") || id == QStringLiteral("bp-inline-edit-stub") ||
      id == QStringLiteral("bp-import-conds-stub") || id == QStringLiteral("bp-watch-cond-stub") ||
      id == QStringLiteral("trace-diff-stub") || id == QStringLiteral("trace-col-config-stub") ||
      id == QStringLiteral("trace-bookmark-stub") || id == QStringLiteral("sym-qtree-stub") ||
      id == QStringLiteral("sym-expand-all-stub") || id == QStringLiteral("src-split-stub2") ||
      id == QStringLiteral("pdb-load-stub") || id == QStringLiteral("pdb-path-query-stub") ||
      id == QStringLiteral("src-line-map-stub") || id == QStringLiteral("src-open-file-stub") ||
      id == QStringLiteral("src-lang-stub2") || id == QStringLiteral("src-bm-stub2") ||
      id == QStringLiteral("handles-type-stub2") || id == QStringLiteral("handles-close-stub") ||
      id == QStringLiteral("ldr-walk-stub2") || id == QStringLiteral("teb-full-stub2")) {
    showText(QStringLiteral("未接能力"),
             QStringLiteral("id=%1\nL1 诚实未接。见 docs/fb-batch-185-2026-12-15.md\n").arg(id));
    return true;
  }
  return false;
}
