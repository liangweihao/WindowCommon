bool MainWindow::tryToolActionBatch265(const QString& id) {
  if (!id.startsWith(QStringLiteral("b265-"))) return false;

  QString err;
  auto tip = [this]() -> quint64 { return toolTipAddr(); };
  auto showText = [this](const QString& title, const QString& body) {
    showToolTextDialog(title, body);
  };
  auto jumpViewAt = [this](quint64 addr, const QString& tag) { toolJumpViewAt(addr, tag); };
  auto saveLines = [this](const QString& title, const QString& defName, const QStringList& rows) {
    const QString path = QFileDialog::getSaveFileName(this, title, defName, QStringLiteral("Text (*.txt)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      bottom_->setProblem(QStringLiteral("无法写文件"));
      return;
    }
    QTextStream out(&f);
    out << rows.join(QLatin1Char('\n'));
    bottom_->appendLog(QStringLiteral("已导出 %1").arg(rows.size()));
  };

  // stubs
  if (id.endsWith(QStringLiteral("-stub"))) {
    showText(QStringLiteral("未接能力"),
             QStringLiteral("id=%1\nL1 诚实未接。见 docs/fb-batch-265-2026-12-15.md\n").arg(id));
    return true;
  }

  if (id == QStringLiteral("b265-batch265-index")) {
    showText(QStringLiteral("批265"), QStringLiteral("见 docs/fb-batch-265-2026-12-15.md（150 项）\n"));
    return true;
  }
  if (id == QStringLiteral("b265-help")) {
    showText(QStringLiteral("批265手测"),
             QStringLiteral("1) BP：FAIL/OK/混标、清失败、Soft=0/1、导出\n"
                            "2) Trace：裁列/过滤/模块/开关/导出\n"
                            "3) 符号树/导出分页/RVA/导入第N\n"
                            "4) 源面板/跟CIP；LDR-L1；TCP/特权；地址表\n"
                            "5) 召回265 与桩项\n"));
    return true;
  }
  if (id == QStringLiteral("b265-recall")) {
    showText(QStringLiteral("召回265"),
             QStringLiteral("磨合条件断点 UX\n磨合 Trace 字段\n磨合符号树\n磨合源码窗\n磨合 PDB\n"
                            "磨合句柄视图\n磨合 LDR\n磨合 TEB 视图\n"
                            "SSOT: docs/fb-batch-265-2026-12-15.md\n"));
    return true;
  }

  // ---- BP ----
  if (id.startsWith(QStringLiteral("b265-bp-"))) {
    if (id == QStringLiteral("b265-bp-fail-tag") || id == QStringLiteral("b265-bp-ok-tag") ||
        id == QStringLiteral("b265-bp-mix-tag")) {
      QStringList out;
      for (const QString& row : debugBackend_->breakpointRowsWithCondition()) {
        const int sep = row.lastIndexOf(QStringLiteral("  ·  "));
        const QString expr = sep >= 0 ? row.mid(sep + 4).trimmed() : QString();
        const int v = expr.isEmpty() ? -1 : debugBackend_->evalConditionExpr(expr);
        const bool fail = v < 0;
        if (id == QStringLiteral("b265-bp-fail-tag") && fail) out << QStringLiteral("[FAIL] ") + row;
        else if (id == QStringLiteral("b265-bp-ok-tag") && !fail) out << QStringLiteral("[OK] ") + row;
        else if (id == QStringLiteral("b265-bp-mix-tag"))
          out << (fail ? QStringLiteral("[FAIL] ") : QStringLiteral("[OK] ")) + row;
      }
      if (out.isEmpty()) bottom_->appendLog(QStringLiteral("无匹配"));
      else showText(id, out.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-bp-edit-pick")) {
      const QStringList rows = debugBackend_->breakpointRowsWithCondition();
      if (rows.isEmpty()) { bottom_->setProblem(QStringLiteral("无条件断点")); return true; }
      bool ok = false;
      const QString pick = QInputDialog::getItem(this, QStringLiteral("选行"), QStringLiteral("条件断点"), rows, 0, false, &ok);
      if (!ok) return true;
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(pick);
      if (!m.hasMatch()) { bottom_->setProblem(QStringLiteral("无地址")); return true; }
      bool aok = false;
      const quint64 a = m.captured(1).toULongLong(&aok, 16);
      if (!aok || !a) return true;
      const QString cur = debugBackend_->conditionAtAddress(a);
      const QString expr = QInputDialog::getText(this, QStringLiteral("编辑"), QStringLiteral("条件"), QLineEdit::Normal, cur, &ok);
      if (!ok) return true;
      debugBackend_->setUserBreakpointCondition(a, expr.trimmed());
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("条件已更新"));
      return true;
    }
    if (id == QStringLiteral("b265-bp-clear-fail")) {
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
      bottom_->appendLog(QStringLiteral("清失败 %1").arg(n));
      return true;
    }
    if (id == QStringLiteral("b265-bp-reval")) {
      const QStringList bad = debugBackend_->validateBreakpointConditions();
      showText(QStringLiteral("再校验"), QStringLiteral("失败=%1\n%2").arg(bad.size()).arg(bad.join(QLatin1Char('\n'))));
      return true;
    }
    if (id == QStringLiteral("b265-bp-stats")) {
      bottom_->appendLog(QStringLiteral("断点=%1 条件=%2 失败=%3")
                             .arg(debugBackend_->userBreakpointRows().size())
                             .arg(debugBackend_->breakpointRowsWithCondition().size())
                             .arg(debugBackend_->validateBreakpointConditions().size()));
      return true;
    }
    if (id == QStringLiteral("b265-bp-copy-fail") || id == QStringLiteral("b265-bp-copy-ok")) {
      QStringList out;
      for (const QString& row : debugBackend_->breakpointRowsWithCondition()) {
        const int sep = row.lastIndexOf(QStringLiteral("  ·  "));
        const QString expr = sep >= 0 ? row.mid(sep + 4).trimmed() : QString();
        const int v = expr.isEmpty() ? -1 : debugBackend_->evalConditionExpr(expr);
        if (id.endsWith(QStringLiteral("fail")) && v < 0) out << row;
        if (id.endsWith(QStringLiteral("ok")) && v >= 0) out << row;
      }
      QApplication::clipboard()->setText(out.join(QLatin1Char('\n')));
      bottom_->appendLog(QStringLiteral("已复制 %1").arg(out.size()));
      return true;
    }
    if (id == QStringLiteral("b265-bp-soft1") || id == QStringLiteral("b265-bp-soft0") ||
        id == QStringLiteral("b265-bp-soft-clear")) {
      QString expr;
      if (id.endsWith(QStringLiteral("1"))) expr = QStringLiteral("1");
      else if (id.endsWith(QStringLiteral("0"))) expr = QStringLiteral("0");
      const int n = debugBackend_->applyConditionToAllSoft(expr);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("Soft×%1").arg(n));
      return true;
    }
    if (id == QStringLiteral("b265-bp-hw-conds") || id == QStringLiteral("b265-bp-soft-conds") ||
        id == QStringLiteral("b265-bp-mem-conds")) {
      QStringList src;
      if (id.contains(QStringLiteral("hw"))) src = debugBackend_->hardwareBreakpointRows();
      else if (id.contains(QStringLiteral("soft"))) src = debugBackend_->softBreakpointRows();
      else src = debugBackend_->memoryBreakpointRows();
      QStringList out;
      for (const QString& row : src)
        if (row.contains(QStringLiteral("  ·  "))) out << row;
      if (out.isEmpty()) bottom_->setProblem(QStringLiteral("无匹配"));
      else showText(id, out.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-bp-export-conds")) {
      saveLines(QStringLiteral("导出条件"), QStringLiteral("bp-conds.txt"),
                debugBackend_->breakpointRowsWithCondition());
      return true;
    }
    if (id == QStringLiteral("b265-bp-export-all")) {
      saveLines(QStringLiteral("导出断点"), QStringLiteral("breakpoints.txt"),
                debugBackend_->userBreakpointRows());
      return true;
    }
    if (id == QStringLiteral("b265-bp-count")) {
      bottom_->appendLog(QStringLiteral("断点=%1").arg(debugBackend_->userBreakpointRows().size()));
      return true;
    }
    if (id == QStringLiteral("b265-bp-refresh")) {
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("断点已刷新"));
      return true;
    }
    if (id == QStringLiteral("b265-bp-toggle-soft") || id == QStringLiteral("b265-bp-soft-here")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      if (id.contains(QStringLiteral("toggle")) && debugBackend_->hasUserBreakpoint(a))
        debugBackend_->deleteUserBreakpoint(a);
      else
        debugBackend_->setUserBreakpoint(a);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("SoftBP @ 0x%1").arg(a, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b265-bp-hw-here")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      debugBackend_->setUserHardwareBreakpoint(a);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("HWBP @ 0x%1").arg(a, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b265-bp-cond-help")) {
      showText(QStringLiteral("条件帮助"),
               QStringLiteral("空=必停；表达式走 ExpressionParser。红字 UI 后置（磨合条件断点 UX）。\n"));
      return true;
    }
    return false;
  }

  // ---- Trace ----
  if (id.startsWith(QStringLiteral("b265-tr-"))) {
    if (id == QStringLiteral("b265-tr-show") || id == QStringLiteral("b265-tr-with-mod")) {
      const QStringList rows = id.endsWith(QStringLiteral("mod")) ? debugBackend_->traceRowsWithModule()
                                                                  : debugBackend_->traceLogRows();
      showText(QStringLiteral("Trace"), rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-tr-count") || id == QStringLiteral("b265-tr-cap")) {
      bottom_->appendLog(QStringLiteral("Trace 行=%1").arg(debugBackend_->traceLogRows().size()));
      return true;
    }
    if (id == QStringLiteral("b265-tr-status")) {
      bottom_->appendLog(QStringLiteral("Trace %1 行=%2")
                             .arg(debugBackend_->isTraceRecording() ? QStringLiteral("录中") : QStringLiteral("停"))
                             .arg(debugBackend_->traceLogRows().size()));
      return true;
    }
    if (id == QStringLiteral("b265-tr-start")) { debugBackend_->setTraceRecording(true); bottom_->appendLog(QStringLiteral("开录")); return true; }
    if (id == QStringLiteral("b265-tr-stop")) { debugBackend_->setTraceRecording(false); bottom_->appendLog(QStringLiteral("停录")); return true; }
    if (id == QStringLiteral("b265-tr-toggle")) {
      const bool n = !debugBackend_->isTraceRecording();
      debugBackend_->setTraceRecording(n);
      bottom_->appendLog(n ? QStringLiteral("开录") : QStringLiteral("停录"));
      return true;
    }
    if (id == QStringLiteral("b265-tr-clear")) { debugBackend_->clearTraceLog(); bottom_->appendLog(QStringLiteral("已清空")); return true; }
    if (id == QStringLiteral("b265-tr-clear-keep")) {
      const bool on = debugBackend_->isTraceRecording();
      debugBackend_->clearTraceLog();
      if (on) debugBackend_->setTraceRecording(true);
      bottom_->appendLog(QStringLiteral("清空 keep=%1").arg(on ? 1 : 0));
      return true;
    }
    if (id == QStringLiteral("b265-tr-export") || id == QStringLiteral("b265-tr-export-mod")) {
      saveLines(QStringLiteral("导出 Trace"), QStringLiteral("trace.txt"),
                id.endsWith(QStringLiteral("mod")) ? debugBackend_->traceRowsWithModule()
                                                   : debugBackend_->traceLogRows());
      return true;
    }
    if (id == QStringLiteral("b265-tr-copy-all")) {
      QApplication::clipboard()->setText(debugBackend_->traceLogRows().join(QLatin1Char('\n')));
      bottom_->appendLog(QStringLiteral("已复制"));
      return true;
    }
    if (id == QStringLiteral("b265-tr-copy-last") || id == QStringLiteral("b265-tr-last")) {
      const QStringList rows = debugBackend_->traceLogRows();
      if (rows.isEmpty()) { bottom_->setProblem(QStringLiteral("空")); return true; }
      if (id.endsWith(QStringLiteral("last")) && !id.contains(QStringLiteral("copy")))
        showText(QStringLiteral("末行"), rows.last());
      else {
        QApplication::clipboard()->setText(rows.last());
        bottom_->appendLog(QStringLiteral("末行已复制"));
      }
      return true;
    }
    if (id == QStringLiteral("b265-tr-head") || id == QStringLiteral("b265-tr-tail")) {
      bool ok = false;
      const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("N"), 20, 1, 2000, 1, &ok);
      if (!ok) return true;
      QStringList rows = debugBackend_->traceLogRows();
      if (id.endsWith(QStringLiteral("head"))) {
        if (rows.size() > n) rows = rows.mid(0, n);
      } else if (rows.size() > n) {
        rows = rows.mid(rows.size() - n);
      }
      showText(id, rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-tr-strip-regs") || id == QStringLiteral("b265-tr-only-cip") ||
        id == QStringLiteral("b265-tr-only-instr")) {
      QStringList out;
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      for (QString row : debugBackend_->traceLogRows()) {
        if (id.endsWith(QStringLiteral("regs"))) {
          int p = row.indexOf(QStringLiteral("  rax="));
          if (p < 0) p = row.indexOf(QStringLiteral("  eax="));
          if (p >= 0) row = row.left(p);
          out << row;
        } else if (id.endsWith(QStringLiteral("cip"))) {
          const auto m = hx.match(row);
          out << (m.hasMatch() ? QStringLiteral("0x") + m.captured(1) : row);
        } else {
          const auto m = hx.match(row);
          if (!m.hasMatch()) { out << row; continue; }
          QString rest = row.mid(m.capturedEnd(0)).trimmed();
          int p = rest.indexOf(QStringLiteral("  rax="));
          if (p < 0) p = rest.indexOf(QStringLiteral("  eax="));
          if (p >= 0) rest = rest.left(p).trimmed();
          out << rest;
        }
      }
      showText(id, out.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-tr-filter") || id == QStringLiteral("b265-tr-filter-mod") ||
        id == QStringLiteral("b265-tr-filter-reason") || id == QStringLiteral("b265-tr-search-instr") ||
        id == QStringLiteral("b265-tr-find-cip")) {
      bool ok = false;
      const QString filt = QInputDialog::getText(this, QStringLiteral("过滤"), QStringLiteral("子串/前缀"),
                                                 QLineEdit::Normal, QString(), &ok);
      if (!ok) return true;
      QString f = filt.trimmed();
      QStringList src = id.contains(QStringLiteral("mod")) ? debugBackend_->traceRowsWithModule()
                                                           : debugBackend_->traceLogRows();
      QStringList kept;
      if (id.contains(QStringLiteral("reason"))) {
        for (const QString& row : src)
          if (f.isEmpty() || row.startsWith(f)) kept << row;
      } else if (id.contains(QStringLiteral("cip"))) {
        if (!f.toLower().startsWith(QStringLiteral("0x"))) f = QStringLiteral("0x") + f;
        f = f.toLower();
        for (const QString& row : src)
          if (row.toLower().contains(f)) kept << row;
      } else {
        f = f.toLower();
        for (const QString& row : src)
          if (f.isEmpty() || row.toLower().contains(f)) kept << row;
      }
      showText(id, kept.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-tr-mod-unique")) {
      QSet<QString> mods;
      for (const QString& row : debugBackend_->traceRowsWithModule()) {
        if (row.startsWith(QLatin1Char('['))) {
          const int e = row.indexOf(QLatin1Char(']'));
          if (e > 1) mods.insert(row.mid(1, e - 1));
        }
      }
      showText(QStringLiteral("模块"), QStringList(mods.values()).join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-tr-has-regs")) {
      int n = 0;
      for (const QString& row : debugBackend_->traceLogRows())
        if (row.contains(QStringLiteral("rax=")) || row.contains(QStringLiteral("eax="))) ++n;
      bottom_->appendLog(QStringLiteral("含regs=%1").arg(n));
      return true;
    }
    if (id == QStringLiteral("b265-tr-cols-hint")) {
      showText(QStringLiteral("Trace列"),
               QStringLiteral("行≈ reason + CIP + 助记符 + 可选 regs。列勾选 UI 未接（磨合 Trace 字段）。\n"));
      return true;
    }
    return false;
  }

  // ---- Symbol ----
  if (id.startsWith(QStringLiteral("b265-sy-"))) {
    if (id == QStringLiteral("b265-sy-mods") || id == QStringLiteral("b265-sy-mod-count") ||
        id == QStringLiteral("b265-sy-copy-mods") || id == QStringLiteral("b265-sy-refresh") ||
        id == QStringLiteral("b265-sy-mod-filter") || id == QStringLiteral("b265-sy-mod-bases")) {
      QStringList mods = debugBackend_->buildModuleRows();
      if (id.endsWith(QStringLiteral("count"))) {
        bottom_->appendLog(QStringLiteral("模块=%1").arg(mods.size()));
        return true;
      }
      if (id.endsWith(QStringLiteral("refresh"))) {
        debugPage_->setModuleRows(mods);
        bottom_->appendLog(QStringLiteral("模块已刷新"));
        return true;
      }
      if (id.endsWith(QStringLiteral("copy-mods"))) {
        QApplication::clipboard()->setText(mods.join(QLatin1Char('\n')));
        bottom_->appendLog(QStringLiteral("已复制"));
        return true;
      }
      if (id.endsWith(QStringLiteral("filter"))) {
        bool ok = false;
        const QString f = QInputDialog::getText(this, QStringLiteral("过滤"), QStringLiteral("子串"),
                                                QLineEdit::Normal, QString(), &ok)
                              .trimmed()
                              .toLower();
        if (!ok) return true;
        QStringList kept;
        for (const QString& row : mods)
          if (f.isEmpty() || row.toLower().contains(f)) kept << row;
        mods = kept;
      }
      if (id.endsWith(QStringLiteral("bases"))) {
        QStringList out;
        const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
        for (const QString& row : mods) {
          const auto m = hx.match(row);
          if (m.hasMatch()) out << QStringLiteral("0x%1  %2").arg(m.captured(1), row);
        }
        mods = out;
      }
      showText(QStringLiteral("模块"), mods.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-sy-tree-deep") || id == QStringLiteral("b265-sy-tree-shallow") ||
        id == QStringLiteral("b265-sy-copy-tree") || id == QStringLiteral("b265-sy-filter-tree")) {
      const int depth = id.contains(QStringLiteral("shallow")) ? 3 : (id.contains(QStringLiteral("deep")) ? 16 : 8);
      QStringList tree = debugBackend_->symbolTreeText(depth);
      if (id.contains(QStringLiteral("copy"))) {
        QApplication::clipboard()->setText(tree.join(QLatin1Char('\n')));
        bottom_->appendLog(QStringLiteral("树已复制"));
        return true;
      }
      if (id.contains(QStringLiteral("filter"))) {
        bool ok = false;
        const QString f = QInputDialog::getText(this, QStringLiteral("过滤"), QStringLiteral("子串"),
                                                QLineEdit::Normal, QString(), &ok)
                              .trimmed()
                              .toLower();
        if (!ok) return true;
        QStringList kept;
        for (const QString& row : tree)
          if (f.isEmpty() || row.toLower().contains(f)) kept << row;
        tree = kept;
      }
      showText(QStringLiteral("符号树"), tree.join(QLatin1Char('\n')));
      return true;
    }
    // exports / imports helpers
    quint64 base = 0, sz = 0;
    const bool needMod = id.contains(QStringLiteral("export")) || id.contains(QStringLiteral("eat")) ||
                         id.contains(QStringLiteral("goto-base")) || id.contains(QStringLiteral("goto-rva")) ||
                         id.contains(QStringLiteral("first-eat"));
    if (needMod && id != QStringLiteral("b265-sy-entry") && id != QStringLiteral("b265-sy-imports") &&
        id != QStringLiteral("b265-sy-iat-count") && id != QStringLiteral("b265-sy-iat-n") &&
        id != QStringLiteral("b265-sy-sections") && id != QStringLiteral("b265-sy-tls") &&
        id != QStringLiteral("b265-sy-reloc") && id != QStringLiteral("b265-sy-pe-sum")) {
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        // fallthrough for non-export ids below
      }
    }

    if (id == QStringLiteral("b265-sy-exports") || id == QStringLiteral("b265-sy-export-count") ||
        id == QStringLiteral("b265-sy-export-page") || id == QStringLiteral("b265-sy-export-filter") ||
        id == QStringLiteral("b265-sy-export-head") || id == QStringLiteral("b265-sy-goto-export") ||
        id == QStringLiteral("b265-sy-eat-n") || id == QStringLiteral("b265-sy-first-eat")) {
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        bottom_->setProblem(err.isEmpty() ? QStringLiteral("无模块") : err);
        return true;
      }
      QStringList ex = debugBackend_->buildModuleExportRows(base);
      if (id.endsWith(QStringLiteral("count"))) {
        bottom_->appendLog(QStringLiteral("导出=%1").arg(ex.size()));
        return true;
      }
      if (id.endsWith(QStringLiteral("filter")) || id.endsWith(QStringLiteral("goto-export"))) {
        bool ok = false;
        const QString f = QInputDialog::getText(this, QStringLiteral("导出"), QStringLiteral("子串"),
                                                QLineEdit::Normal, QString(), &ok)
                              .trimmed()
                              .toLower();
        if (!ok) return true;
        if (id.endsWith(QStringLiteral("goto-export"))) {
          const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
          for (const QString& row : ex) {
            if (!row.toLower().contains(f)) continue;
            const auto m = hx.match(row);
            if (!m.hasMatch()) continue;
            bool aok = false;
            const quint64 a = m.captured(1).toULongLong(&aok, 16);
            if (aok && a) { jumpViewAt(a, QStringLiteral("导出")); return true; }
          }
          bottom_->setProblem(QStringLiteral("未命中"));
          return true;
        }
        QStringList kept;
        for (const QString& row : ex)
          if (f.isEmpty() || row.toLower().contains(f)) kept << row;
        ex = kept;
      }
      if (id.endsWith(QStringLiteral("page")) || id.endsWith(QStringLiteral("head")) ||
          id.endsWith(QStringLiteral("eat-n"))) {
        bool ok = false;
        if (id.endsWith(QStringLiteral("page"))) {
          const int from = QInputDialog::getInt(this, QStringLiteral("起"), QStringLiteral("从"), 1, 1, 100000, 1, &ok);
          if (!ok) return true;
          const int to = QInputDialog::getInt(this, QStringLiteral("止"), QStringLiteral("到"), from + 31, from, 100000, 1, &ok);
          if (!ok) return true;
          if (from > ex.size()) { bottom_->setProblem(QStringLiteral("超出")); return true; }
          ex = ex.mid(from - 1, to - from + 1);
        } else {
          const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("N"), 1, 1, 100000, 1, &ok);
          if (!ok) return true;
          if (id.endsWith(QStringLiteral("eat-n")) || id.endsWith(QStringLiteral("first-eat"))) {
            const int idx = id.endsWith(QStringLiteral("first-eat")) ? 1 : n;
            if (idx > ex.size()) { bottom_->setProblem(QStringLiteral("超出")); return true; }
            const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
            const auto m = hx.match(ex[idx - 1]);
            if (!m.hasMatch()) { bottom_->setProblem(QStringLiteral("无址")); return true; }
            bool aok = false;
            const quint64 a = m.captured(1).toULongLong(&aok, 16);
            if (aok && a) jumpViewAt(a, QStringLiteral("EAT"));
            return true;
          }
          if (ex.size() > n) ex = ex.mid(0, n);
        }
      }
      if (id.endsWith(QStringLiteral("first-eat"))) {
        // handled above when combined; keep
      }
      showText(QStringLiteral("导出"), ex.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-sy-first-eat")) {
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        bottom_->setProblem(err); return true;
      }
      const QStringList ex = debugBackend_->buildModuleExportRows(base);
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      for (const QString& row : ex) {
        const auto m = hx.match(row);
        if (!m.hasMatch()) continue;
        bool aok = false;
        const quint64 a = m.captured(1).toULongLong(&aok, 16);
        if (aok && a) { jumpViewAt(a, QStringLiteral("EAT0")); return true; }
      }
      bottom_->setProblem(QStringLiteral("无导出"));
      return true;
    }
    if (id == QStringLiteral("b265-sy-goto-base")) {
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        bottom_->setProblem(err); return true;
      }
      jumpViewAt(base, QStringLiteral("基"));
      return true;
    }
    if (id == QStringLiteral("b265-sy-goto-rva")) {
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        bottom_->setProblem(err); return true;
      }
      bool ok = false;
      QString s = QInputDialog::getText(this, QStringLiteral("RVA"), QStringLiteral("hex"), QLineEdit::Normal, QString(), &ok).trimmed();
      if (!ok || s.isEmpty()) return true;
      if (s.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) s = s.mid(2);
      bool aok = false;
      const quint64 rva = s.toULongLong(&aok, 16);
      if (!aok) { bottom_->setProblem(QStringLiteral("无效")); return true; }
      jumpViewAt(base + rva, QStringLiteral("RVA"));
      return true;
    }
    if (id == QStringLiteral("b265-sy-imports") || id == QStringLiteral("b265-sy-iat-count") ||
        id == QStringLiteral("b265-sy-iat-n")) {
      QStringList rows; QVector<quint64> addrs;
      if (!debugBackend_->buildImportRows(tip(), &rows, &addrs, &err)) { bottom_->setProblem(err); return true; }
      if (id.endsWith(QStringLiteral("count"))) { bottom_->appendLog(QStringLiteral("导入=%1").arg(rows.size())); return true; }
      if (id.endsWith(QStringLiteral("iat-n"))) {
        if (addrs.isEmpty()) { bottom_->setProblem(QStringLiteral("无")); return true; }
        bool ok = false;
        const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("N"), 1, 1, addrs.size(), 1, &ok);
        if (!ok) return true;
        jumpViewAt(addrs[n - 1], QStringLiteral("IAT"));
        return true;
      }
      showText(QStringLiteral("导入"), rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-sy-sections")) {
      QStringList rows; QVector<quint64> addrs;
      if (!debugBackend_->buildSectionRows(tip(), &rows, &addrs, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("段"), rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-sy-entry")) {
      quint64 entry = 0; QString label;
      if (!debugBackend_->buildEntryAddr(tip(), &entry, &label, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("入口"), QStringLiteral("%1\n0x%2").arg(label).arg(entry, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b265-sy-tls") || id == QStringLiteral("b265-sy-reloc")) {
      QStringList rows; QVector<quint64> addrs;
      const bool ok = id.endsWith(QStringLiteral("tls"))
                          ? debugBackend_->buildTlsCallbackRows(tip(), &rows, &addrs, &err)
                          : debugBackend_->buildRelocHeadRows(tip(), &rows, &addrs, &err);
      if (!ok) { bottom_->setProblem(err); return true; }
      bottom_->appendLog(QStringLiteral("%1=%2").arg(id).arg(rows.size()));
      return true;
    }
    if (id == QStringLiteral("b265-sy-pe-sum")) {
      const QString t = debugBackend_->buildPeSummary(tip(), &err);
      if (t.isEmpty()) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("PE"), t);
      return true;
    }
    return false;
  }

  // ---- Source / nav ----
  if (id.startsWith(QStringLiteral("b265-src-")) || id.startsWith(QStringLiteral("b265-pdb-")) ||
      id.startsWith(QStringLiteral("b265-disasm-")) || id.startsWith(QStringLiteral("b265-copy-")) ||
      id.startsWith(QStringLiteral("b265-goto-")) || id.startsWith(QStringLiteral("b265-page-")) ||
      id.startsWith(QStringLiteral("b265-align")) || id.startsWith(QStringLiteral("b265-dump-"))) {
    if (id == QStringLiteral("b265-src-panel") || id == QStringLiteral("b265-src-hint") ||
        id == QStringLiteral("b265-src-refresh")) {
      showText(QStringLiteral("源"), debugBackend_->buildSourceHint());
      return true;
    }
    if (id == QStringLiteral("b265-src-follow") || id == QStringLiteral("b265-src-sync")) {
      QString text; quint64 cip = 0;
      if (!debugBackend_->buildSourceFollow(&text, &cip, &err)) { bottom_->setProblem(err); return true; }
      if (id.endsWith(QStringLiteral("follow"))) showText(QStringLiteral("源跟"), text);
      if (cip) jumpViewAt(cip, QStringLiteral("源CIP"));
      return true;
    }
    if (id == QStringLiteral("b265-src-copy") || id == QStringLiteral("b265-src-copy-cip")) {
      if (id.endsWith(QStringLiteral("cip"))) {
        QString text; quint64 cip = 0;
        if (!debugBackend_->buildSourceFollow(&text, &cip, &err) || !cip) {
          bottom_->setProblem(err.isEmpty() ? QStringLiteral("无CIP") : err);
          return true;
        }
        QApplication::clipboard()->setText(QStringLiteral("0x%1").arg(cip, 0, 16));
      } else {
        QApplication::clipboard()->setText(debugBackend_->buildSourceHint());
      }
      bottom_->appendLog(QStringLiteral("已复制"));
      return true;
    }
    if (id == QStringLiteral("b265-src-status")) {
      QString text; quint64 cip = 0;
      const bool ok = debugBackend_->buildSourceFollow(&text, &cip, &err);
      bottom_->appendLog(QStringLiteral("ok=%1 cip=0x%2").arg(ok ? 1 : 0).arg(cip, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b265-src-path-hint") || id == QStringLiteral("b265-src-empty-hint")) {
      showText(QStringLiteral("源说明"),
               QStringLiteral("L1 提示+CIP；PDB/分栏/行号未接（磨合源码窗 / 磨合 PDB）。\n"));
      return true;
    }
    if (id == QStringLiteral("b265-disasm-n")) {
      bool ok = false;
      const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("行"), 32, 1, 512, 1, &ok);
      if (!ok) return true;
      QStringList lines;
      if (!debugBackend_->disassembleWindow(tip(), n, &lines, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("反汇"), lines.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b265-copy-tip") || id == QStringLiteral("b265-copy-cip") ||
        id == QStringLiteral("b265-copy-csp") || id == QStringLiteral("b265-copy-regs")) {
      QString t;
      if (id.endsWith(QStringLiteral("tip"))) t = QStringLiteral("0x%1").arg(tip(), 0, 16);
      else if (id.endsWith(QStringLiteral("cip"))) t = QStringLiteral("0x%1").arg(debugBackend_->currentCip(), 0, 16);
      else if (id.endsWith(QStringLiteral("csp"))) t = QStringLiteral("0x%1").arg(debugBackend_->currentCsp(), 0, 16);
      else t = debugBackend_->currentRegsText();
      QApplication::clipboard()->setText(t);
      bottom_->appendLog(QStringLiteral("已复制"));
      return true;
    }
    if (id == QStringLiteral("b265-goto-entry")) {
      quint64 entry = 0; QString label;
      if (!debugBackend_->buildEntryAddr(tip(), &entry, &label, &err)) { bottom_->setProblem(err); return true; }
      jumpViewAt(entry, label);
      return true;
    }
    if (id == QStringLiteral("b265-goto-modbase")) {
      quint64 base = 0, sz = 0;
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        bottom_->setProblem(err); return true;
      }
      jumpViewAt(base, QStringLiteral("基"));
      return true;
    }
    if (id == QStringLiteral("b265-page-align") || id == QStringLiteral("b265-align16")) {
      quint64 a = tip();
      a = id.contains(QStringLiteral("page")) ? (a & ~0xfffull) : (a & ~0xfull);
      jumpViewAt(a, QStringLiteral("对齐"));
      return true;
    }
    if (id == QStringLiteral("b265-dump-ptr")) {
      quint64 v = 0;
      if (!debugBackend_->readPointerAt(tip(), &v, &err) || !v) {
        bottom_->setProblem(err.isEmpty() ? QStringLiteral("空") : err);
        return true;
      }
      jumpViewAt(v, QStringLiteral("指针"));
      return true;
    }
    return false;
  }

  // ---- misc ----
  if (id == QStringLiteral("b265-h-count")) {
    quint32 c = 0;
    if (!debugBackend_->processHandleCount(&c, &err)) { bottom_->setProblem(err); return true; }
    bottom_->appendLog(QStringLiteral("句柄=%1").arg(c));
    return true;
  }
  if (id == QStringLiteral("b265-ldr-l1")) {
    showText(QStringLiteral("LDR-L1"), QStringLiteral("真LDR未接；模块顶替：\n\n") +
                                           debugBackend_->buildModuleRows().join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b265-teb-tid")) {
    bottom_->appendLog(QStringLiteral("TID=%1").arg(debugBackend_->viewThreadId()));
    return true;
  }
  if (id == QStringLiteral("b265-peb-follow") || id == QStringLiteral("b265-peb-copy") ||
      id == QStringLiteral("b265-peb-info")) {
    const quint64 peb = debugBackend_->pebAddress(&err);
    if (!peb) { bottom_->setProblem(err); return true; }
    if (id.endsWith(QStringLiteral("copy"))) {
      QApplication::clipboard()->setText(QStringLiteral("0x%1").arg(peb, 0, 16));
      bottom_->appendLog(QStringLiteral("PEB已复制"));
    } else if (id.endsWith(QStringLiteral("info"))) {
      showText(QStringLiteral("PEB"), QStringLiteral("0x%1\nLDR后置\n").arg(peb, 0, 16));
    } else {
      jumpViewAt(peb, QStringLiteral("PEB"));
    }
    return true;
  }
  if (id == QStringLiteral("b265-tcp") || id == QStringLiteral("b265-tcp-count")) {
    QStringList rows;
    if (!debugBackend_->buildTcpRowsForDebugPid(&rows, &err)) { bottom_->setProblem(err); return true; }
    if (id.endsWith(QStringLiteral("count"))) { bottom_->appendLog(QStringLiteral("TCP=%1").arg(rows.size())); return true; }
    showText(QStringLiteral("TCP"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b265-priv") || id == QStringLiteral("b265-priv-count")) {
    QStringList rows;
    if (!debugBackend_->buildPrivilegeRows(&rows, &err)) { bottom_->setProblem(err); return true; }
    if (id.endsWith(QStringLiteral("count"))) { bottom_->appendLog(QStringLiteral("特权=%1").arg(rows.size())); return true; }
    showText(QStringLiteral("特权"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b265-antidebug")) {
    const QString t = debugBackend_->buildAntiDebugHint(&err);
    if (t.isEmpty()) { bottom_->setProblem(err); return true; }
    showText(QStringLiteral("反调试"), t);
    return true;
  }
  if (id.startsWith(QStringLiteral("b265-table-"))) {
    if (id.endsWith(QStringLiteral("count"))) {
      int total = 0, frozen = 0;
      addressTable_->countRows(&total, &frozen);
      bottom_->appendLog(QStringLiteral("表 总=%1 冻=%2").arg(total).arg(frozen));
      return true;
    }
    if (id.endsWith(QStringLiteral("freeze"))) { addressTable_->setAllFrozen(true); bottom_->appendLog(QStringLiteral("全冻")); return true; }
    if (id.endsWith(QStringLiteral("unfreeze"))) { addressTable_->setAllFrozen(false); bottom_->appendLog(QStringLiteral("全解冻")); return true; }
    QStringList texts; QVector<int> indices;
    addressTable_->displayTree(&texts, &indices);
    if (id.endsWith(QStringLiteral("frozen"))) {
      QStringList frozen;
      for (const QString& t : texts)
        if (t.contains(QStringLiteral(" [冻]"))) frozen << t;
      texts = frozen;
    }
    saveLines(QStringLiteral("导出表"), QStringLiteral("table.txt"), texts);
    return true;
  }
  if (id == QStringLiteral("b265-refresh-lists")) {
    debugPage_->setModuleRows(debugBackend_->buildModuleRows());
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
    debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
    bottom_->appendLog(QStringLiteral("三列表已刷新"));
    return true;
  }
  if (id == QStringLiteral("b265-refresh-mod")) {
    debugPage_->setModuleRows(debugBackend_->buildModuleRows());
    bottom_->appendLog(QStringLiteral("模块已刷新"));
    return true;
  }
  if (id == QStringLiteral("b265-refresh-thr")) {
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
    bottom_->appendLog(QStringLiteral("线程已刷新"));
    return true;
  }
  if (id == QStringLiteral("b265-mod-count")) {
    bottom_->appendLog(QStringLiteral("模块=%1").arg(debugBackend_->buildModuleRows().size()));
    return true;
  }
  if (id == QStringLiteral("b265-thr-count")) {
    bottom_->appendLog(QStringLiteral("线程=%1").arg(debugBackend_->buildThreadRows().size()));
    return true;
  }
  if (id == QStringLiteral("b265-sess-func")) {
    bottom_->appendLog(QStringLiteral("会话函数=%1").arg(debugBackend_->sessionFunctionCount()));
    return true;
  }

  bottom_->setProblem(QStringLiteral("批265未实现：%1").arg(id));
  return true;
}
