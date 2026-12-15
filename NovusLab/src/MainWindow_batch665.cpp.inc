bool MainWindow::tryToolActionBatch665(const QString& id) {
  if (!id.startsWith(QStringLiteral("b665-"))) return false;

  QString err;
  auto tip = [this]() -> quint64 { return toolTipAddr(); };
  auto showText = [this](const QString& title, const QString& body) { showToolTextDialog(title, body); };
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

  if (id.endsWith(QStringLiteral("-stub"))) {
    showText(QStringLiteral("未接能力"),
             QStringLiteral("id=%1\nL1 诚实未接。见 docs/fb-batch-665-2026-12-15.md\n").arg(id));
    return true;
  }
  if (id == QStringLiteral("b665-batch665-index")) {
    showText(QStringLiteral("批665"), QStringLiteral("见 docs/fb-batch-665-2026-12-15.md（250 项）\n"));
    return true;
  }
  if (id == QStringLiteral("b665-help")) {
    showText(QStringLiteral("批665手测"),
             QStringLiteral("抽检：条件混标/Soft=0|1 → Trace裁列/过滤 → 符号树/RVA → 源跟CIP → "
                            "LDR-L1/TCP → 召回665；其余桩弹未接。\n"));
    return true;
  }
  if (id == QStringLiteral("b665-recall") || id == QStringLiteral("b665-cap")) {
    showText(QStringLiteral("召回665"),
             QStringLiteral("磨合条件断点 UX\n磨合 Trace 字段\n磨合符号树\n磨合源码窗\n磨合 PDB\n"
                            "磨合句柄视图\n磨合 LDR\n磨合 TEB 视图\n"
                            "SSOT: docs/fb-batch-665-2026-12-15.md\n"));
    return true;
  }
  if (id == QStringLiteral("b665-dbg-hint")) {
    showText(QStringLiteral("调试提示"),
             QStringLiteral("闸停后采 Trace；条件空=必停；符号树为文本 L1。\n"));
    return true;
  }

  // ===== BP =====
  if (id.startsWith(QStringLiteral("b665-bp-"))) {
    if (id == QStringLiteral("b665-bp-fail") || id == QStringLiteral("b665-bp-ok") ||
        id == QStringLiteral("b665-bp-mix")) {
      QStringList out;
      for (const QString& row : debugBackend_->breakpointRowsWithCondition()) {
        const int sep = row.lastIndexOf(QStringLiteral("  ·  "));
        const QString expr = sep >= 0 ? row.mid(sep + 4).trimmed() : QString();
        const int v = expr.isEmpty() ? -1 : debugBackend_->evalConditionExpr(expr);
        const bool fail = v < 0;
        if (id.endsWith(QStringLiteral("fail")) && fail) out << QStringLiteral("[FAIL] ") + row;
        else if (id.endsWith(QStringLiteral("ok")) && !fail) out << QStringLiteral("[OK] ") + row;
        else if (id.endsWith(QStringLiteral("mix")))
          out << ((fail ? QStringLiteral("[FAIL] ") : QStringLiteral("[OK] ")) + row);
      }
      if (out.isEmpty()) bottom_->appendLog(QStringLiteral("无匹配"));
      else showText(id, out.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b665-bp-edit")) {
      const QStringList rows = debugBackend_->breakpointRowsWithCondition();
      if (rows.isEmpty()) { bottom_->setProblem(QStringLiteral("无条件断点")); return true; }
      bool ok = false;
      const QString pick = QInputDialog::getItem(this, QStringLiteral("选行"), QStringLiteral("BP"), rows, 0, false, &ok);
      if (!ok) return true;
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      const auto m = hx.match(pick);
      if (!m.hasMatch()) return true;
      bool aok = false; const quint64 a = m.captured(1).toULongLong(&aok, 16);
      if (!aok || !a) return true;
      const QString cur = debugBackend_->conditionAtAddress(a);
      const QString expr = QInputDialog::getText(this, QStringLiteral("编辑"), QStringLiteral("条件"), QLineEdit::Normal, cur, &ok);
      if (!ok) return true;
      debugBackend_->setUserBreakpointCondition(a, expr.trimmed());
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("条件已更新"));
      return true;
    }
    if (id == QStringLiteral("b665-bp-clear-fail")) {
      int n = 0;
      for (const QString& row : debugBackend_->validateBreakpointConditions()) {
        const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
        const auto m = hx.match(row);
        if (!m.hasMatch()) continue;
        bool aok = false; const quint64 a = m.captured(1).toULongLong(&aok, 16);
        if (!aok || !a) continue;
        debugBackend_->setUserBreakpointCondition(a, QString()); ++n;
      }
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("清失败 %1").arg(n));
      return true;
    }
    if (id == QStringLiteral("b665-bp-reval")) {
      const QStringList bad = debugBackend_->validateBreakpointConditions();
      showText(QStringLiteral("再校验"), QStringLiteral("失败=%1\n%2").arg(bad.size()).arg(bad.join(QLatin1Char('\n'))));
      return true;
    }
    if (id == QStringLiteral("b665-bp-stats") || id == QStringLiteral("b665-bp-count")) {
      bottom_->appendLog(QStringLiteral("断点=%1 条件=%2 失败=%3")
                             .arg(debugBackend_->userBreakpointRows().size())
                             .arg(debugBackend_->breakpointRowsWithCondition().size())
                             .arg(debugBackend_->validateBreakpointConditions().size()));
      return true;
    }
    if (id == QStringLiteral("b665-bp-copy-fail") || id == QStringLiteral("b665-bp-copy-ok")) {
      QStringList out;
      for (const QString& row : debugBackend_->breakpointRowsWithCondition()) {
        const int sep = row.lastIndexOf(QStringLiteral("  ·  "));
        const QString expr = sep >= 0 ? row.mid(sep + 4).trimmed() : QString();
        const int v = expr.isEmpty() ? -1 : debugBackend_->evalConditionExpr(expr);
        if (id.contains(QStringLiteral("fail")) && v < 0) out << row;
        if (id.contains(QStringLiteral("ok")) && v >= 0) out << row;
      }
      QApplication::clipboard()->setText(out.join(QLatin1Char('\n')));
      bottom_->appendLog(QStringLiteral("已复制 %1").arg(out.size()));
      return true;
    }
    if (id == QStringLiteral("b665-bp-soft1") || id == QStringLiteral("b665-bp-soft0") ||
        id == QStringLiteral("b665-bp-soft-clear")) {
      QString expr;
      if (id.endsWith(QStringLiteral("1"))) expr = QStringLiteral("1");
      else if (id.endsWith(QStringLiteral("0"))) expr = QStringLiteral("0");
      const int n = debugBackend_->applyConditionToAllSoft(expr);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("Soft×%1").arg(n));
      return true;
    }
    if (id == QStringLiteral("b665-bp-hw-conds") || id == QStringLiteral("b665-bp-soft-conds") ||
        id == QStringLiteral("b665-bp-mem-conds") || id == QStringLiteral("b665-bp-conds-only") ||
        id == QStringLiteral("b665-bp-list")) {
      QStringList rows;
      if (id == QStringLiteral("b665-bp-list")) rows = debugBackend_->userBreakpointRows();
      else if (id == QStringLiteral("b665-bp-conds-only")) rows = debugBackend_->breakpointRowsWithCondition();
      else if (id.contains(QStringLiteral("hw"))) {
        for (const QString& r : debugBackend_->hardwareBreakpointRows())
          if (r.contains(QStringLiteral("  ·  "))) rows << r;
      } else if (id.contains(QStringLiteral("soft"))) {
        for (const QString& r : debugBackend_->softBreakpointRows())
          if (r.contains(QStringLiteral("  ·  "))) rows << r;
      } else {
        for (const QString& r : debugBackend_->memoryBreakpointRows())
          if (r.contains(QStringLiteral("  ·  "))) rows << r;
      }
      if (rows.isEmpty()) bottom_->setProblem(QStringLiteral("无匹配"));
      else showText(id, rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b665-bp-export-conds") || id == QStringLiteral("b665-bp-export-all")) {
      saveLines(QStringLiteral("导出"), QStringLiteral("bp.txt"),
                id.contains(QStringLiteral("conds")) ? debugBackend_->breakpointRowsWithCondition()
                                                     : debugBackend_->userBreakpointRows());
      return true;
    }
    if (id == QStringLiteral("b665-bp-refresh")) {
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("BP已刷新"));
      return true;
    }
    if (id == QStringLiteral("b665-bp-toggle") || id == QStringLiteral("b665-bp-soft-here")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      if (id.contains(QStringLiteral("toggle")) && debugBackend_->hasUserBreakpoint(a))
        debugBackend_->deleteUserBreakpoint(a);
      else debugBackend_->setUserBreakpoint(a);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("SoftBP @ 0x%1").arg(a, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b665-bp-hw-here")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      debugBackend_->setUserHardwareBreakpoint(a);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("HW @ 0x%1").arg(a, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b665-bp-help")) {
      showText(QStringLiteral("条件帮助"), QStringLiteral("空=必停；红字 UI 后置（磨合条件断点 UX）。\n"));
      return true;
    }
    if (id == QStringLiteral("b665-bp-template")) {
      const QStringList temps = {QStringLiteral("1"), QStringLiteral("0"), QStringLiteral("cip"),
                                 QStringLiteral("rax==0"), QStringLiteral("eax==0")};
      bool ok = false;
      const QString pick = QInputDialog::getItem(this, QStringLiteral("模板"), QStringLiteral("写到当前"), temps, 0, false, &ok);
      if (!ok) return true;
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      debugBackend_->setUserBreakpointCondition(a, pick);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("模板已写"));
      return true;
    }
    if (id == QStringLiteral("b665-bp-eval")) {
      bool ok = false;
      const QString expr = QInputDialog::getText(this, QStringLiteral("求值"), QStringLiteral("表达式"), QLineEdit::Normal, QString(), &ok);
      if (!ok || expr.trimmed().isEmpty()) return true;
      const int v = debugBackend_->evalConditionExpr(expr.trimmed());
      showText(QStringLiteral("求值"), QStringLiteral("%1 → %2").arg(expr.trimmed()).arg(v));
      return true;
    }
    if (id == QStringLiteral("b665-bp-set-clip")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      const QString clip = QApplication::clipboard()->text().trimmed();
      if (clip.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板空")); return true; }
      debugBackend_->setUserBreakpointCondition(a, clip);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("剪贴板→条件"));
      return true;
    }
    if (id == QStringLiteral("b665-bp-clear-here")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      debugBackend_->setUserBreakpointCondition(a, QString());
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("条件已清"));
      return true;
    }
    return false;
  }

  // ===== Trace =====
  if (id.startsWith(QStringLiteral("b665-tr-"))) {
    if (id == QStringLiteral("b665-tr-show") || id == QStringLiteral("b665-tr-mod")) {
      showText(QStringLiteral("Trace"),
               (id.endsWith(QStringLiteral("mod")) ? debugBackend_->traceRowsWithModule()
                                                   : debugBackend_->traceLogRows())
                   .join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b665-tr-count") || id == QStringLiteral("b665-tr-cap") ||
        id == QStringLiteral("b665-tr-status")) {
      bottom_->appendLog(QStringLiteral("Trace %1 行=%2")
                             .arg(debugBackend_->isTraceRecording() ? QStringLiteral("录中") : QStringLiteral("停"))
                             .arg(debugBackend_->traceLogRows().size()));
      return true;
    }
    if (id == QStringLiteral("b665-tr-start")) { debugBackend_->setTraceRecording(true); bottom_->appendLog(QStringLiteral("开录")); return true; }
    if (id == QStringLiteral("b665-tr-stop")) { debugBackend_->setTraceRecording(false); bottom_->appendLog(QStringLiteral("停录")); return true; }
    if (id == QStringLiteral("b665-tr-toggle")) {
      const bool n = !debugBackend_->isTraceRecording();
      debugBackend_->setTraceRecording(n);
      bottom_->appendLog(n ? QStringLiteral("开录") : QStringLiteral("停录"));
      return true;
    }
    if (id == QStringLiteral("b665-tr-clear")) { debugBackend_->clearTraceLog(); bottom_->appendLog(QStringLiteral("已清空")); return true; }
    if (id == QStringLiteral("b665-tr-clear-keep")) {
      const bool on = debugBackend_->isTraceRecording();
      debugBackend_->clearTraceLog();
      if (on) debugBackend_->setTraceRecording(true);
      bottom_->appendLog(QStringLiteral("清空 keep=%1").arg(on ? 1 : 0));
      return true;
    }
    if (id == QStringLiteral("b665-tr-export") || id == QStringLiteral("b665-tr-export-mod")) {
      saveLines(QStringLiteral("导出"), QStringLiteral("trace.txt"),
                id.endsWith(QStringLiteral("mod")) ? debugBackend_->traceRowsWithModule()
                                                   : debugBackend_->traceLogRows());
      return true;
    }
    if (id == QStringLiteral("b665-tr-copy")) {
      QApplication::clipboard()->setText(debugBackend_->traceLogRows().join(QLatin1Char('\n')));
      bottom_->appendLog(QStringLiteral("已复制"));
      return true;
    }
    if (id == QStringLiteral("b665-tr-copy-last") || id == QStringLiteral("b665-tr-last")) {
      const QStringList rows = debugBackend_->traceLogRows();
      if (rows.isEmpty()) { bottom_->setProblem(QStringLiteral("空")); return true; }
      if (id == QStringLiteral("b665-tr-last")) showText(QStringLiteral("末行"), rows.last());
      else { QApplication::clipboard()->setText(rows.last()); bottom_->appendLog(QStringLiteral("末行已复制")); }
      return true;
    }
    if (id == QStringLiteral("b665-tr-head") || id == QStringLiteral("b665-tr-tail")) {
      bool ok = false;
      const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("N"), 20, 1, 2000, 1, &ok);
      if (!ok) return true;
      QStringList rows = debugBackend_->traceLogRows();
      if (id.endsWith(QStringLiteral("head"))) { if (rows.size() > n) rows = rows.mid(0, n); }
      else if (rows.size() > n) rows = rows.mid(rows.size() - n);
      showText(id, rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b665-tr-strip") || id == QStringLiteral("b665-tr-cip") ||
        id == QStringLiteral("b665-tr-instr")) {
      QStringList out;
      const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
      for (QString row : debugBackend_->traceLogRows()) {
        if (id.endsWith(QStringLiteral("strip"))) {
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
    if (id == QStringLiteral("b665-tr-filter") || id == QStringLiteral("b665-tr-fmod") ||
        id == QStringLiteral("b665-tr-freason") || id == QStringLiteral("b665-tr-find-cip") ||
        id == QStringLiteral("b665-tr-sinstr")) {
      bool ok = false;
      QString f = QInputDialog::getText(this, QStringLiteral("过滤"), QStringLiteral("子串"), QLineEdit::Normal, QString(), &ok).trimmed();
      if (!ok) return true;
      QStringList src = id.contains(QStringLiteral("fmod")) ? debugBackend_->traceRowsWithModule()
                                                            : debugBackend_->traceLogRows();
      QStringList kept;
      if (id.contains(QStringLiteral("freason"))) {
        for (const QString& row : src) if (f.isEmpty() || row.startsWith(f)) kept << row;
      } else if (id.contains(QStringLiteral("cip"))) {
        if (!f.toLower().startsWith(QStringLiteral("0x"))) f.prepend(QStringLiteral("0x"));
        f = f.toLower();
        for (const QString& row : src) if (row.toLower().contains(f)) kept << row;
      } else {
        f = f.toLower();
        for (const QString& row : src) if (f.isEmpty() || row.toLower().contains(f)) kept << row;
      }
      showText(id, kept.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b665-tr-unique")) {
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
    if (id == QStringLiteral("b665-tr-regs-n")) {
      int n = 0;
      for (const QString& row : debugBackend_->traceLogRows())
        if (row.contains(QStringLiteral("rax=")) || row.contains(QStringLiteral("eax="))) ++n;
      bottom_->appendLog(QStringLiteral("含regs=%1").arg(n));
      return true;
    }
    if (id == QStringLiteral("b665-tr-cols")) {
      showText(QStringLiteral("Trace列"), QStringLiteral("reason+CIP+助记符+可选regs。列勾选未接（磨合 Trace 字段）。\n"));
      return true;
    }
    return false;
  }

  // ===== Symbol =====
  if (id.startsWith(QStringLiteral("b665-sy-"))) {
    if (id == QStringLiteral("b665-sy-mods") || id == QStringLiteral("b665-sy-mod-n") ||
        id == QStringLiteral("b665-sy-copy-mods") || id == QStringLiteral("b665-sy-ref") ||
        id == QStringLiteral("b665-sy-mod-f") || id == QStringLiteral("b665-sy-bases")) {
      QStringList mods = debugBackend_->buildModuleRows();
      if (id.endsWith(QStringLiteral("mod-n"))) { bottom_->appendLog(QStringLiteral("模块=%1").arg(mods.size())); return true; }
      if (id.endsWith(QStringLiteral("ref"))) { debugPage_->setModuleRows(mods); bottom_->appendLog(QStringLiteral("已刷新")); return true; }
      if (id.contains(QStringLiteral("copy"))) { QApplication::clipboard()->setText(mods.join(QLatin1Char('\n'))); bottom_->appendLog(QStringLiteral("已复制")); return true; }
      if (id.endsWith(QStringLiteral("mod-f"))) {
        bool ok = false;
        const QString f = QInputDialog::getText(this, QStringLiteral("过滤"), QStringLiteral("子串"), QLineEdit::Normal, QString(), &ok).trimmed().toLower();
        if (!ok) return true;
        QStringList kept; for (const QString& r : mods) if (f.isEmpty() || r.toLower().contains(f)) kept << r;
        mods = kept;
      }
      if (id.endsWith(QStringLiteral("bases"))) {
        QStringList out; const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
        for (const QString& r : mods) { const auto m = hx.match(r); if (m.hasMatch()) out << QStringLiteral("0x%1  %2").arg(m.captured(1), r); }
        mods = out;
      }
      showText(QStringLiteral("模块"), mods.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b665-sy-tree-d") || id == QStringLiteral("b665-sy-tree-s") ||
        id == QStringLiteral("b665-sy-copy-tree") || id == QStringLiteral("b665-sy-ftree")) {
      QStringList tree = debugBackend_->symbolTreeText(id.contains(QStringLiteral("tree-s")) ? 3 : 16);
      if (id.contains(QStringLiteral("copy"))) { QApplication::clipboard()->setText(tree.join(QLatin1Char('\n'))); bottom_->appendLog(QStringLiteral("已复制")); return true; }
      if (id.contains(QStringLiteral("ftree"))) {
        bool ok = false;
        const QString f = QInputDialog::getText(this, QStringLiteral("过滤"), QStringLiteral("子串"), QLineEdit::Normal, QString(), &ok).trimmed().toLower();
        if (!ok) return true;
        QStringList kept; for (const QString& r : tree) if (f.isEmpty() || r.toLower().contains(f)) kept << r;
        tree = kept;
      }
      showText(QStringLiteral("树"), tree.join(QLatin1Char('\n')));
      return true;
    }
    quint64 base = 0, sz = 0;
    auto needBase = [&]() -> bool {
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        bottom_->setProblem(err.isEmpty() ? QStringLiteral("无模块") : err);
        return false;
      }
      return true;
    };
    if (id == QStringLiteral("b665-sy-ex") || id == QStringLiteral("b665-sy-ex-n") ||
        id == QStringLiteral("b665-sy-ex-page") || id == QStringLiteral("b665-sy-ex-f") ||
        id == QStringLiteral("b665-sy-ex-head") || id == QStringLiteral("b665-sy-ex-goto") ||
        id == QStringLiteral("b665-sy-eat-n") || id == QStringLiteral("b665-sy-eat0")) {
      if (!needBase()) return true;
      QStringList ex = debugBackend_->buildModuleExportRows(base);
      if (id.endsWith(QStringLiteral("ex-n"))) { bottom_->appendLog(QStringLiteral("导出=%1").arg(ex.size())); return true; }
      if (id.endsWith(QStringLiteral("ex-f")) || id.endsWith(QStringLiteral("ex-goto"))) {
        bool ok = false;
        const QString f = QInputDialog::getText(this, QStringLiteral("导出"), QStringLiteral("子串"), QLineEdit::Normal, QString(), &ok).trimmed().toLower();
        if (!ok) return true;
        if (id.endsWith(QStringLiteral("goto"))) {
          const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
          for (const QString& row : ex) {
            if (!row.toLower().contains(f)) continue;
            const auto m = hx.match(row);
            if (!m.hasMatch()) continue;
            bool aok = false; const quint64 a = m.captured(1).toULongLong(&aok, 16);
            if (aok && a) { jumpViewAt(a, QStringLiteral("导出")); return true; }
          }
          bottom_->setProblem(QStringLiteral("未命中")); return true;
        }
        QStringList kept; for (const QString& r : ex) if (f.isEmpty() || r.toLower().contains(f)) kept << r;
        ex = kept;
      }
      if (id.endsWith(QStringLiteral("page")) || id.endsWith(QStringLiteral("head")) || id.endsWith(QStringLiteral("eat-n")) || id.endsWith(QStringLiteral("eat0"))) {
        bool ok = false;
        if (id.endsWith(QStringLiteral("page"))) {
          const int from = QInputDialog::getInt(this, QStringLiteral("起"), QStringLiteral("从"), 1, 1, 100000, 1, &ok);
          if (!ok) return true;
          const int to = QInputDialog::getInt(this, QStringLiteral("止"), QStringLiteral("到"), from + 31, from, 100000, 1, &ok);
          if (!ok) return true;
          if (from > ex.size()) { bottom_->setProblem(QStringLiteral("超出")); return true; }
          ex = ex.mid(from - 1, to - from + 1);
        } else if (id.endsWith(QStringLiteral("eat-n")) || id.endsWith(QStringLiteral("eat0"))) {
          const int idx = id.endsWith(QStringLiteral("eat0")) ? 1
              : QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("N"), 1, 1, 100000, 1, &ok);
          if (!id.endsWith(QStringLiteral("eat0")) && !ok) return true;
          if (idx > ex.size()) { bottom_->setProblem(QStringLiteral("超出")); return true; }
          const QRegularExpression hx(QStringLiteral("0x([0-9A-Fa-f]+)"));
          const auto m = hx.match(ex[idx - 1]);
          if (!m.hasMatch()) { bottom_->setProblem(QStringLiteral("无址")); return true; }
          bool aok = false; const quint64 a = m.captured(1).toULongLong(&aok, 16);
          if (aok && a) jumpViewAt(a, QStringLiteral("EAT"));
          return true;
        } else {
          const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("N"), 32, 1, 100000, 1, &ok);
          if (!ok) return true;
          if (ex.size() > n) ex = ex.mid(0, n);
        }
      }
      showText(QStringLiteral("导出"), ex.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b665-sy-base")) {
      if (!needBase()) return true;
      jumpViewAt(base, QStringLiteral("基"));
      return true;
    }
    if (id == QStringLiteral("b665-sy-rva")) {
      if (!needBase()) return true;
      bool ok = false;
      QString s = QInputDialog::getText(this, QStringLiteral("RVA"), QStringLiteral("hex"), QLineEdit::Normal, QString(), &ok).trimmed();
      if (!ok || s.isEmpty()) return true;
      if (s.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) s = s.mid(2);
      bool aok = false; const quint64 rva = s.toULongLong(&aok, 16);
      if (!aok) { bottom_->setProblem(QStringLiteral("无效")); return true; }
      jumpViewAt(base + rva, QStringLiteral("RVA"));
      return true;
    }
    if (id == QStringLiteral("b665-sy-imp") || id == QStringLiteral("b665-sy-iat-n") || id == QStringLiteral("b665-sy-iat-i")) {
      QStringList rows; QVector<quint64> addrs;
      if (!debugBackend_->buildImportRows(tip(), &rows, &addrs, &err)) { bottom_->setProblem(err); return true; }
      if (id.endsWith(QStringLiteral("iat-n"))) { bottom_->appendLog(QStringLiteral("导入=%1").arg(rows.size())); return true; }
      if (id.endsWith(QStringLiteral("iat-i"))) {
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
    if (id == QStringLiteral("b665-sy-sec")) {
      QStringList rows; QVector<quint64> addrs;
      if (!debugBackend_->buildSectionRows(tip(), &rows, &addrs, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("段"), rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b665-sy-entry")) {
      quint64 entry = 0; QString label;
      if (!debugBackend_->buildEntryAddr(tip(), &entry, &label, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("入口"), QStringLiteral("%1\n0x%2").arg(label).arg(entry, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b665-sy-tls") || id == QStringLiteral("b665-sy-reloc")) {
      QStringList rows; QVector<quint64> addrs;
      const bool ok = id.endsWith(QStringLiteral("tls"))
                          ? debugBackend_->buildTlsCallbackRows(tip(), &rows, &addrs, &err)
                          : debugBackend_->buildRelocHeadRows(tip(), &rows, &addrs, &err);
      if (!ok) { bottom_->setProblem(err); return true; }
      bottom_->appendLog(QStringLiteral("%1=%2").arg(id).arg(rows.size()));
      return true;
    }
    if (id == QStringLiteral("b665-sy-pe")) {
      const QString t = debugBackend_->buildPeSummary(tip(), &err);
      if (t.isEmpty()) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("PE"), t);
      return true;
    }
    return false;
  }

  // ===== Source / nav =====
  if (id.startsWith(QStringLiteral("b665-src-")) || id.startsWith(QStringLiteral("b665-pdb-")) ||
      id.startsWith(QStringLiteral("b665-dis-")) || id.startsWith(QStringLiteral("b665-copy-")) ||
      id.startsWith(QStringLiteral("b665-goto-")) || id == QStringLiteral("b665-page") ||
      id == QStringLiteral("b665-a16") || id == QStringLiteral("b665-ptr") ||
      id.startsWith(QStringLiteral("b665-nav-")) || id.startsWith(QStringLiteral("b665-hex-")) ||
      id.startsWith(QStringLiteral("b665-graph-")) || id.startsWith(QStringLiteral("b665-stack-")) ||
      id.startsWith(QStringLiteral("b665-reg-")) || id.startsWith(QStringLiteral("b665-flag-")) ||
      id.startsWith(QStringLiteral("b665-fpu-")) || id.startsWith(QStringLiteral("b665-xmm-")) ||
      id.startsWith(QStringLiteral("b665-seg-"))) {
    // stubs already handled
    if (id == QStringLiteral("b665-src-panel") || id == QStringLiteral("b665-src-hint") ||
        id == QStringLiteral("b665-src-ref")) {
      showText(QStringLiteral("源"), debugBackend_->buildSourceHint());
      return true;
    }
    if (id == QStringLiteral("b665-src-follow") || id == QStringLiteral("b665-src-sync")) {
      QString text; quint64 cip = 0;
      if (!debugBackend_->buildSourceFollow(&text, &cip, &err)) { bottom_->setProblem(err); return true; }
      if (id.endsWith(QStringLiteral("follow"))) showText(QStringLiteral("源跟"), text);
      if (cip) jumpViewAt(cip, QStringLiteral("源CIP"));
      return true;
    }
    if (id == QStringLiteral("b665-src-copy") || id == QStringLiteral("b665-src-ccip")) {
      if (id.endsWith(QStringLiteral("ccip"))) {
        QString text; quint64 cip = 0;
        if (!debugBackend_->buildSourceFollow(&text, &cip, &err) || !cip) {
          bottom_->setProblem(err.isEmpty() ? QStringLiteral("无CIP") : err); return true;
        }
        QApplication::clipboard()->setText(QStringLiteral("0x%1").arg(cip, 0, 16));
      } else QApplication::clipboard()->setText(debugBackend_->buildSourceHint());
      bottom_->appendLog(QStringLiteral("已复制"));
      return true;
    }
    if (id == QStringLiteral("b665-src-status")) {
      QString text; quint64 cip = 0;
      const bool ok = debugBackend_->buildSourceFollow(&text, &cip, &err);
      bottom_->appendLog(QStringLiteral("ok=%1 cip=0x%2").arg(ok ? 1 : 0).arg(cip, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b665-src-path") || id == QStringLiteral("b665-src-empty")) {
      showText(QStringLiteral("源说明"), QStringLiteral("L1 提示+CIP；PDB/分栏后置（磨合源码窗 / 磨合 PDB）。\n"));
      return true;
    }
    if (id == QStringLiteral("b665-dis-n")) {
      bool ok = false;
      const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("行"), 32, 1, 512, 1, &ok);
      if (!ok) return true;
      QStringList lines;
      if (!debugBackend_->disassembleWindow(tip(), n, &lines, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("反汇"), lines.join(QLatin1Char('\n')));
      return true;
    }
    if (id.startsWith(QStringLiteral("b665-copy-"))) {
      QString t;
      if (id.endsWith(QStringLiteral("tip"))) t = QStringLiteral("0x%1").arg(tip(), 0, 16);
      else if (id.endsWith(QStringLiteral("cip"))) t = QStringLiteral("0x%1").arg(debugBackend_->currentCip(), 0, 16);
      else if (id.endsWith(QStringLiteral("csp"))) t = QStringLiteral("0x%1").arg(debugBackend_->currentCsp(), 0, 16);
      else t = debugBackend_->currentRegsText();
      QApplication::clipboard()->setText(t);
      bottom_->appendLog(QStringLiteral("已复制"));
      return true;
    }
    if (id == QStringLiteral("b665-goto-entry")) {
      quint64 entry = 0; QString label;
      if (!debugBackend_->buildEntryAddr(tip(), &entry, &label, &err)) { bottom_->setProblem(err); return true; }
      jumpViewAt(entry, label);
      return true;
    }
    if (id == QStringLiteral("b665-goto-base")) {
      quint64 base = 0, sz = 0;
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        bottom_->setProblem(err); return true;
      }
      jumpViewAt(base, QStringLiteral("基"));
      return true;
    }
    if (id == QStringLiteral("b665-page") || id == QStringLiteral("b665-a16")) {
      quint64 a = tip();
      a = (id == QStringLiteral("b665-page")) ? (a & ~0xfffull) : (a & ~0xfull);
      jumpViewAt(a, QStringLiteral("对齐"));
      return true;
    }
    if (id == QStringLiteral("b665-ptr")) {
      quint64 v = 0;
      if (!debugBackend_->readPointerAt(tip(), &v, &err) || !v) {
        bottom_->setProblem(err.isEmpty() ? QStringLiteral("空") : err); return true;
      }
      jumpViewAt(v, QStringLiteral("指针"));
      return true;
    }
    return false;
  }

  // ===== misc =====
  if (id == QStringLiteral("b665-h-count")) {
    quint32 c = 0;
    if (!debugBackend_->processHandleCount(&c, &err)) { bottom_->setProblem(err); return true; }
    bottom_->appendLog(QStringLiteral("句柄=%1").arg(c));
    return true;
  }
  if (id == QStringLiteral("b665-ldr-l1")) {
    showText(QStringLiteral("LDR-L1"), QStringLiteral("真LDR未接；模块顶替：\n\n") +
                                           debugBackend_->buildModuleRows().join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b665-teb-tid")) {
    bottom_->appendLog(QStringLiteral("TID=%1").arg(debugBackend_->viewThreadId()));
    return true;
  }
  if (id == QStringLiteral("b665-peb-go") || id == QStringLiteral("b665-peb-copy") ||
      id == QStringLiteral("b665-peb-info")) {
    const quint64 peb = debugBackend_->pebAddress(&err);
    if (!peb) { bottom_->setProblem(err); return true; }
    if (id.endsWith(QStringLiteral("copy"))) {
      QApplication::clipboard()->setText(QStringLiteral("0x%1").arg(peb, 0, 16));
      bottom_->appendLog(QStringLiteral("PEB已复制"));
    } else if (id.endsWith(QStringLiteral("info"))) {
      showText(QStringLiteral("PEB"), QStringLiteral("0x%1\n").arg(peb, 0, 16));
    } else jumpViewAt(peb, QStringLiteral("PEB"));
    return true;
  }
  if (id == QStringLiteral("b665-tcp") || id == QStringLiteral("b665-tcp-n")) {
    QStringList rows;
    if (!debugBackend_->buildTcpRowsForDebugPid(&rows, &err)) { bottom_->setProblem(err); return true; }
    if (id.endsWith(QStringLiteral("n"))) { bottom_->appendLog(QStringLiteral("TCP=%1").arg(rows.size())); return true; }
    showText(QStringLiteral("TCP"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b665-priv") || id == QStringLiteral("b665-priv-n")) {
    QStringList rows;
    if (!debugBackend_->buildPrivilegeRows(&rows, &err)) { bottom_->setProblem(err); return true; }
    if (id.endsWith(QStringLiteral("n"))) { bottom_->appendLog(QStringLiteral("特权=%1").arg(rows.size())); return true; }
    showText(QStringLiteral("特权"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b665-anti")) {
    const QString t = debugBackend_->buildAntiDebugHint(&err);
    if (t.isEmpty()) { bottom_->setProblem(err); return true; }
    showText(QStringLiteral("反调试"), t);
    return true;
  }
  if (id.startsWith(QStringLiteral("b665-tab-"))) {
    if (id.endsWith(QStringLiteral("n"))) {
      int total = 0, frozen = 0; addressTable_->countRows(&total, &frozen);
      bottom_->appendLog(QStringLiteral("表 总=%1 冻=%2").arg(total).arg(frozen));
      return true;
    }
    if (id.endsWith(QStringLiteral("fz")) && !id.endsWith(QStringLiteral("ufz"))) {
      addressTable_->setAllFrozen(true); bottom_->appendLog(QStringLiteral("全冻")); return true;
    }
    if (id.endsWith(QStringLiteral("ufz"))) {
      addressTable_->setAllFrozen(false); bottom_->appendLog(QStringLiteral("全解冻")); return true;
    }
    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);
    if (id.endsWith(QStringLiteral("exf"))) {
      QStringList frozen;
      for (const QString& t : texts) if (t.contains(QStringLiteral(" [冻]"))) frozen << t;
      texts = frozen;
    }
    saveLines(QStringLiteral("导出表"), QStringLiteral("table.txt"), texts);
    return true;
  }
  if (id == QStringLiteral("b665-ref-3")) {
    debugPage_->setModuleRows(debugBackend_->buildModuleRows());
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
    debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
    bottom_->appendLog(QStringLiteral("三列表已刷新"));
    return true;
  }
  if (id == QStringLiteral("b665-ref-mod")) {
    debugPage_->setModuleRows(debugBackend_->buildModuleRows());
    bottom_->appendLog(QStringLiteral("模块已刷新"));
    return true;
  }
  if (id == QStringLiteral("b665-ref-thr")) {
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
    bottom_->appendLog(QStringLiteral("线程已刷新"));
    return true;
  }
  if (id == QStringLiteral("b665-mod-n")) {
    bottom_->appendLog(QStringLiteral("模块=%1").arg(debugBackend_->buildModuleRows().size()));
    return true;
  }
  if (id == QStringLiteral("b665-thr-n")) {
    bottom_->appendLog(QStringLiteral("线程=%1").arg(debugBackend_->buildThreadRows().size()));
    return true;
  }
  if (id == QStringLiteral("b665-sess-fn")) {
    bottom_->appendLog(QStringLiteral("会话函数=%1").arg(debugBackend_->sessionFunctionCount()));
    return true;
  }
  if (id == QStringLiteral("b665-sess-xr")) {
    bottom_->appendLog(QStringLiteral("xref边=%1").arg(debugBackend_->sessionXrefEdgeCount()));
    return true;
  }
  if (id == QStringLiteral("b665-patch-log")) {
    showText(QStringLiteral("补丁日志"), debugBackend_->sessionPatchLogRows().join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b665-patch-ex")) {
    saveLines(QStringLiteral("导出补丁"), QStringLiteral("patchlog.txt"), debugBackend_->sessionPatchLogRows());
    return true;
  }

  bottom_->setProblem(QStringLiteral("批665未实现：%1").arg(id));
  return true;
}
