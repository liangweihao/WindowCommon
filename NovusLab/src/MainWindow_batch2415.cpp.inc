bool MainWindow::tryToolActionBatch2415(const QString& id) {
  if (!id.startsWith(QStringLiteral("b2415-"))) return false;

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
             QStringLiteral("id=%1\nL1 诚实未接。见 docs/fb-batch-2415-2026-12-15.md\n").arg(id));
    return true;
  }
  if (id == QStringLiteral("b2415-batch2415-index")) {
    showText(QStringLiteral("批2415"), QStringLiteral("见 docs/fb-batch-2415-2026-12-15.md（250 项）\n"));
    return true;
  }
  if (id == QStringLiteral("b2415-help")) {
    showText(QStringLiteral("批2415手测"),
             QStringLiteral("抽检：条件混标/Soft=0|1 → Trace裁列/过滤 → 符号树/RVA → 源跟CIP → "
                            "LDR-L1/TCP → 召回2415；其余桩弹未接。\n"));
    return true;
  }
  if (id == QStringLiteral("b2415-recall") || id == QStringLiteral("b2415-cap")) {
    showText(QStringLiteral("召回2415"),
             QStringLiteral("磨合条件断点 UX\n磨合 Trace 字段\n磨合符号树\n磨合源码窗\n磨合 PDB\n"
                            "磨合句柄视图\n磨合 LDR\n磨合 TEB 视图\n"
                            "SSOT: docs/fb-batch-2415-2026-12-15.md\n"));
    return true;
  }
  if (id == QStringLiteral("b2415-dbg-hint")) {
    showText(QStringLiteral("调试提示"),
             QStringLiteral("闸停后采 Trace；条件空=必停；符号树为文本 L1。\n"));
    return true;
  }

  // ===== BP =====
  if (id.startsWith(QStringLiteral("b2415-bp-"))) {
    if (id == QStringLiteral("b2415-bp-fail") || id == QStringLiteral("b2415-bp-ok") ||
        id == QStringLiteral("b2415-bp-mix")) {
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
    if (id == QStringLiteral("b2415-bp-edit")) {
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
    if (id == QStringLiteral("b2415-bp-clear-fail")) {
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
    if (id == QStringLiteral("b2415-bp-reval")) {
      const QStringList bad = debugBackend_->validateBreakpointConditions();
      showText(QStringLiteral("再校验"), QStringLiteral("失败=%1\n%2").arg(bad.size()).arg(bad.join(QLatin1Char('\n'))));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-stats") || id == QStringLiteral("b2415-bp-count")) {
      bottom_->appendLog(QStringLiteral("断点=%1 条件=%2 失败=%3")
                             .arg(debugBackend_->userBreakpointRows().size())
                             .arg(debugBackend_->breakpointRowsWithCondition().size())
                             .arg(debugBackend_->validateBreakpointConditions().size()));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-copy-fail") || id == QStringLiteral("b2415-bp-copy-ok")) {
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
    if (id == QStringLiteral("b2415-bp-soft1") || id == QStringLiteral("b2415-bp-soft0") ||
        id == QStringLiteral("b2415-bp-soft-clear")) {
      QString expr;
      if (id.endsWith(QStringLiteral("1"))) expr = QStringLiteral("1");
      else if (id.endsWith(QStringLiteral("0"))) expr = QStringLiteral("0");
      const int n = debugBackend_->applyConditionToAllSoft(expr);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("Soft×%1").arg(n));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-hw-conds") || id == QStringLiteral("b2415-bp-soft-conds") ||
        id == QStringLiteral("b2415-bp-mem-conds") || id == QStringLiteral("b2415-bp-conds-only") ||
        id == QStringLiteral("b2415-bp-list")) {
      QStringList rows;
      if (id == QStringLiteral("b2415-bp-list")) rows = debugBackend_->userBreakpointRows();
      else if (id == QStringLiteral("b2415-bp-conds-only")) rows = debugBackend_->breakpointRowsWithCondition();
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
    if (id == QStringLiteral("b2415-bp-export-conds") || id == QStringLiteral("b2415-bp-export-all")) {
      saveLines(QStringLiteral("导出"), QStringLiteral("bp.txt"),
                id.contains(QStringLiteral("conds")) ? debugBackend_->breakpointRowsWithCondition()
                                                     : debugBackend_->userBreakpointRows());
      return true;
    }
    if (id == QStringLiteral("b2415-bp-refresh")) {
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("BP已刷新"));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-toggle") || id == QStringLiteral("b2415-bp-soft-here")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      if (id.contains(QStringLiteral("toggle")) && debugBackend_->hasUserBreakpoint(a))
        debugBackend_->deleteUserBreakpoint(a);
      else debugBackend_->setUserBreakpoint(a);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("SoftBP @ 0x%1").arg(a, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-hw-here")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      debugBackend_->setUserHardwareBreakpoint(a);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("HW @ 0x%1").arg(a, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-help")) {
      showText(QStringLiteral("条件帮助"), QStringLiteral("空=必停；红字 UI 后置（磨合条件断点 UX）。\n"));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-template")) {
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
    if (id == QStringLiteral("b2415-bp-eval")) {
      bool ok = false;
      const QString expr = QInputDialog::getText(this, QStringLiteral("求值"), QStringLiteral("表达式"), QLineEdit::Normal, QString(), &ok);
      if (!ok || expr.trimmed().isEmpty()) return true;
      const int v = debugBackend_->evalConditionExpr(expr.trimmed());
      showText(QStringLiteral("求值"), QStringLiteral("%1 → %2").arg(expr.trimmed()).arg(v));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-set-clip")) {
      const quint64 a = tip();
      if (!a) { bottom_->setProblem(QStringLiteral("无当前址")); return true; }
      const QString clip = QApplication::clipboard()->text().trimmed();
      if (clip.isEmpty()) { bottom_->setProblem(QStringLiteral("剪贴板空")); return true; }
      debugBackend_->setUserBreakpointCondition(a, clip);
      debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
      bottom_->appendLog(QStringLiteral("剪贴板→条件"));
      return true;
    }
    if (id == QStringLiteral("b2415-bp-clear-here")) {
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
  if (id.startsWith(QStringLiteral("b2415-tr-"))) {
    if (id == QStringLiteral("b2415-tr-show") || id == QStringLiteral("b2415-tr-mod")) {
      showText(QStringLiteral("Trace"),
               (id.endsWith(QStringLiteral("mod")) ? debugBackend_->traceRowsWithModule()
                                                   : debugBackend_->traceLogRows())
                   .join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b2415-tr-count") || id == QStringLiteral("b2415-tr-cap") ||
        id == QStringLiteral("b2415-tr-status")) {
      bottom_->appendLog(QStringLiteral("Trace %1 行=%2")
                             .arg(debugBackend_->isTraceRecording() ? QStringLiteral("录中") : QStringLiteral("停"))
                             .arg(debugBackend_->traceLogRows().size()));
      return true;
    }
    if (id == QStringLiteral("b2415-tr-start")) { debugBackend_->setTraceRecording(true); bottom_->appendLog(QStringLiteral("开录")); return true; }
    if (id == QStringLiteral("b2415-tr-stop")) { debugBackend_->setTraceRecording(false); bottom_->appendLog(QStringLiteral("停录")); return true; }
    if (id == QStringLiteral("b2415-tr-toggle")) {
      const bool n = !debugBackend_->isTraceRecording();
      debugBackend_->setTraceRecording(n);
      bottom_->appendLog(n ? QStringLiteral("开录") : QStringLiteral("停录"));
      return true;
    }
    if (id == QStringLiteral("b2415-tr-clear")) { debugBackend_->clearTraceLog(); bottom_->appendLog(QStringLiteral("已清空")); return true; }
    if (id == QStringLiteral("b2415-tr-clear-keep")) {
      const bool on = debugBackend_->isTraceRecording();
      debugBackend_->clearTraceLog();
      if (on) debugBackend_->setTraceRecording(true);
      bottom_->appendLog(QStringLiteral("清空 keep=%1").arg(on ? 1 : 0));
      return true;
    }
    if (id == QStringLiteral("b2415-tr-export") || id == QStringLiteral("b2415-tr-export-mod")) {
      saveLines(QStringLiteral("导出"), QStringLiteral("trace.txt"),
                id.endsWith(QStringLiteral("mod")) ? debugBackend_->traceRowsWithModule()
                                                   : debugBackend_->traceLogRows());
      return true;
    }
    if (id == QStringLiteral("b2415-tr-copy")) {
      QApplication::clipboard()->setText(debugBackend_->traceLogRows().join(QLatin1Char('\n')));
      bottom_->appendLog(QStringLiteral("已复制"));
      return true;
    }
    if (id == QStringLiteral("b2415-tr-copy-last") || id == QStringLiteral("b2415-tr-last")) {
      const QStringList rows = debugBackend_->traceLogRows();
      if (rows.isEmpty()) { bottom_->setProblem(QStringLiteral("空")); return true; }
      if (id == QStringLiteral("b2415-tr-last")) showText(QStringLiteral("末行"), rows.last());
      else { QApplication::clipboard()->setText(rows.last()); bottom_->appendLog(QStringLiteral("末行已复制")); }
      return true;
    }
    if (id == QStringLiteral("b2415-tr-head") || id == QStringLiteral("b2415-tr-tail")) {
      bool ok = false;
      const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("N"), 20, 1, 2000, 1, &ok);
      if (!ok) return true;
      QStringList rows = debugBackend_->traceLogRows();
      if (id.endsWith(QStringLiteral("head"))) { if (rows.size() > n) rows = rows.mid(0, n); }
      else if (rows.size() > n) rows = rows.mid(rows.size() - n);
      showText(id, rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b2415-tr-strip") || id == QStringLiteral("b2415-tr-cip") ||
        id == QStringLiteral("b2415-tr-instr")) {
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
    if (id == QStringLiteral("b2415-tr-filter") || id == QStringLiteral("b2415-tr-fmod") ||
        id == QStringLiteral("b2415-tr-freason") || id == QStringLiteral("b2415-tr-find-cip") ||
        id == QStringLiteral("b2415-tr-sinstr")) {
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
    if (id == QStringLiteral("b2415-tr-unique")) {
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
    if (id == QStringLiteral("b2415-tr-regs-n")) {
      int n = 0;
      for (const QString& row : debugBackend_->traceLogRows())
        if (row.contains(QStringLiteral("rax=")) || row.contains(QStringLiteral("eax="))) ++n;
      bottom_->appendLog(QStringLiteral("含regs=%1").arg(n));
      return true;
    }
    if (id == QStringLiteral("b2415-tr-cols")) {
      showText(QStringLiteral("Trace列"), QStringLiteral("reason+CIP+助记符+可选regs。列勾选未接（磨合 Trace 字段）。\n"));
      return true;
    }
    return false;
  }

  // ===== Symbol =====
  if (id.startsWith(QStringLiteral("b2415-sy-"))) {
    if (id == QStringLiteral("b2415-sy-mods") || id == QStringLiteral("b2415-sy-mod-n") ||
        id == QStringLiteral("b2415-sy-copy-mods") || id == QStringLiteral("b2415-sy-ref") ||
        id == QStringLiteral("b2415-sy-mod-f") || id == QStringLiteral("b2415-sy-bases")) {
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
    if (id == QStringLiteral("b2415-sy-tree-d") || id == QStringLiteral("b2415-sy-tree-s") ||
        id == QStringLiteral("b2415-sy-copy-tree") || id == QStringLiteral("b2415-sy-ftree")) {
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
    if (id == QStringLiteral("b2415-sy-ex") || id == QStringLiteral("b2415-sy-ex-n") ||
        id == QStringLiteral("b2415-sy-ex-page") || id == QStringLiteral("b2415-sy-ex-f") ||
        id == QStringLiteral("b2415-sy-ex-head") || id == QStringLiteral("b2415-sy-ex-goto") ||
        id == QStringLiteral("b2415-sy-eat-n") || id == QStringLiteral("b2415-sy-eat0")) {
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
    if (id == QStringLiteral("b2415-sy-base")) {
      if (!needBase()) return true;
      jumpViewAt(base, QStringLiteral("基"));
      return true;
    }
    if (id == QStringLiteral("b2415-sy-rva")) {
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
    if (id == QStringLiteral("b2415-sy-imp") || id == QStringLiteral("b2415-sy-iat-n") || id == QStringLiteral("b2415-sy-iat-i")) {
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
    if (id == QStringLiteral("b2415-sy-sec")) {
      QStringList rows; QVector<quint64> addrs;
      if (!debugBackend_->buildSectionRows(tip(), &rows, &addrs, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("段"), rows.join(QLatin1Char('\n')));
      return true;
    }
    if (id == QStringLiteral("b2415-sy-entry")) {
      quint64 entry = 0; QString label;
      if (!debugBackend_->buildEntryAddr(tip(), &entry, &label, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("入口"), QStringLiteral("%1\n0x%2").arg(label).arg(entry, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b2415-sy-tls") || id == QStringLiteral("b2415-sy-reloc")) {
      QStringList rows; QVector<quint64> addrs;
      const bool ok = id.endsWith(QStringLiteral("tls"))
                          ? debugBackend_->buildTlsCallbackRows(tip(), &rows, &addrs, &err)
                          : debugBackend_->buildRelocHeadRows(tip(), &rows, &addrs, &err);
      if (!ok) { bottom_->setProblem(err); return true; }
      bottom_->appendLog(QStringLiteral("%1=%2").arg(id).arg(rows.size()));
      return true;
    }
    if (id == QStringLiteral("b2415-sy-pe")) {
      const QString t = debugBackend_->buildPeSummary(tip(), &err);
      if (t.isEmpty()) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("PE"), t);
      return true;
    }
    return false;
  }

  // ===== Source / nav =====
  if (id.startsWith(QStringLiteral("b2415-src-")) || id.startsWith(QStringLiteral("b2415-pdb-")) ||
      id.startsWith(QStringLiteral("b2415-dis-")) || id.startsWith(QStringLiteral("b2415-copy-")) ||
      id.startsWith(QStringLiteral("b2415-goto-")) || id == QStringLiteral("b2415-page") ||
      id == QStringLiteral("b2415-a16") || id == QStringLiteral("b2415-ptr") ||
      id.startsWith(QStringLiteral("b2415-nav-")) || id.startsWith(QStringLiteral("b2415-hex-")) ||
      id.startsWith(QStringLiteral("b2415-graph-")) || id.startsWith(QStringLiteral("b2415-stack-")) ||
      id.startsWith(QStringLiteral("b2415-reg-")) || id.startsWith(QStringLiteral("b2415-flag-")) ||
      id.startsWith(QStringLiteral("b2415-fpu-")) || id.startsWith(QStringLiteral("b2415-xmm-")) ||
      id.startsWith(QStringLiteral("b2415-seg-"))) {
    // stubs already handled
    if (id == QStringLiteral("b2415-src-panel") || id == QStringLiteral("b2415-src-hint") ||
        id == QStringLiteral("b2415-src-ref")) {
      showText(QStringLiteral("源"), debugBackend_->buildSourceHint());
      return true;
    }
    if (id == QStringLiteral("b2415-src-follow") || id == QStringLiteral("b2415-src-sync")) {
      QString text; quint64 cip = 0;
      if (!debugBackend_->buildSourceFollow(&text, &cip, &err)) { bottom_->setProblem(err); return true; }
      if (id.endsWith(QStringLiteral("follow"))) showText(QStringLiteral("源跟"), text);
      if (cip) jumpViewAt(cip, QStringLiteral("源CIP"));
      return true;
    }
    if (id == QStringLiteral("b2415-src-copy") || id == QStringLiteral("b2415-src-ccip")) {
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
    if (id == QStringLiteral("b2415-src-status")) {
      QString text; quint64 cip = 0;
      const bool ok = debugBackend_->buildSourceFollow(&text, &cip, &err);
      bottom_->appendLog(QStringLiteral("ok=%1 cip=0x%2").arg(ok ? 1 : 0).arg(cip, 0, 16));
      return true;
    }
    if (id == QStringLiteral("b2415-src-path") || id == QStringLiteral("b2415-src-empty")) {
      showText(QStringLiteral("源说明"), QStringLiteral("L1 提示+CIP；PDB/分栏后置（磨合源码窗 / 磨合 PDB）。\n"));
      return true;
    }
    if (id == QStringLiteral("b2415-dis-n")) {
      bool ok = false;
      const int n = QInputDialog::getInt(this, QStringLiteral("N"), QStringLiteral("行"), 32, 1, 512, 1, &ok);
      if (!ok) return true;
      QStringList lines;
      if (!debugBackend_->disassembleWindow(tip(), n, &lines, &err)) { bottom_->setProblem(err); return true; }
      showText(QStringLiteral("反汇"), lines.join(QLatin1Char('\n')));
      return true;
    }
    if (id.startsWith(QStringLiteral("b2415-copy-"))) {
      QString t;
      if (id.endsWith(QStringLiteral("tip"))) t = QStringLiteral("0x%1").arg(tip(), 0, 16);
      else if (id.endsWith(QStringLiteral("cip"))) t = QStringLiteral("0x%1").arg(debugBackend_->currentCip(), 0, 16);
      else if (id.endsWith(QStringLiteral("csp"))) t = QStringLiteral("0x%1").arg(debugBackend_->currentCsp(), 0, 16);
      else t = debugBackend_->currentRegsText();
      QApplication::clipboard()->setText(t);
      bottom_->appendLog(QStringLiteral("已复制"));
      return true;
    }
    if (id == QStringLiteral("b2415-goto-entry")) {
      quint64 entry = 0; QString label;
      if (!debugBackend_->buildEntryAddr(tip(), &entry, &label, &err)) { bottom_->setProblem(err); return true; }
      jumpViewAt(entry, label);
      return true;
    }
    if (id == QStringLiteral("b2415-goto-base")) {
      quint64 base = 0, sz = 0;
      if (!debugBackend_->toolModuleBaseForTip(tip(), &base, &sz, &err) || !base) {
        bottom_->setProblem(err); return true;
      }
      jumpViewAt(base, QStringLiteral("基"));
      return true;
    }
    if (id == QStringLiteral("b2415-page") || id == QStringLiteral("b2415-a16")) {
      quint64 a = tip();
      a = (id == QStringLiteral("b2415-page")) ? (a & ~0xfffull) : (a & ~0xfull);
      jumpViewAt(a, QStringLiteral("对齐"));
      return true;
    }
    if (id == QStringLiteral("b2415-ptr")) {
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
  if (id == QStringLiteral("b2415-h-count")) {
    quint32 c = 0;
    if (!debugBackend_->processHandleCount(&c, &err)) { bottom_->setProblem(err); return true; }
    bottom_->appendLog(QStringLiteral("句柄=%1").arg(c));
    return true;
  }
  if (id == QStringLiteral("b2415-ldr-l1")) {
    showText(QStringLiteral("LDR-L1"), QStringLiteral("真LDR未接；模块顶替：\n\n") +
                                           debugBackend_->buildModuleRows().join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b2415-teb-tid")) {
    bottom_->appendLog(QStringLiteral("TID=%1").arg(debugBackend_->viewThreadId()));
    return true;
  }
  if (id == QStringLiteral("b2415-peb-go") || id == QStringLiteral("b2415-peb-copy") ||
      id == QStringLiteral("b2415-peb-info")) {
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
  if (id == QStringLiteral("b2415-tcp") || id == QStringLiteral("b2415-tcp-n")) {
    QStringList rows;
    if (!debugBackend_->buildTcpRowsForDebugPid(&rows, &err)) { bottom_->setProblem(err); return true; }
    if (id.endsWith(QStringLiteral("n"))) { bottom_->appendLog(QStringLiteral("TCP=%1").arg(rows.size())); return true; }
    showText(QStringLiteral("TCP"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b2415-priv") || id == QStringLiteral("b2415-priv-n")) {
    QStringList rows;
    if (!debugBackend_->buildPrivilegeRows(&rows, &err)) { bottom_->setProblem(err); return true; }
    if (id.endsWith(QStringLiteral("n"))) { bottom_->appendLog(QStringLiteral("特权=%1").arg(rows.size())); return true; }
    showText(QStringLiteral("特权"), rows.join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b2415-anti")) {
    const QString t = debugBackend_->buildAntiDebugHint(&err);
    if (t.isEmpty()) { bottom_->setProblem(err); return true; }
    showText(QStringLiteral("反调试"), t);
    return true;
  }
  if (id.startsWith(QStringLiteral("b2415-tab-"))) {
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
  if (id == QStringLiteral("b2415-ref-3")) {
    debugPage_->setModuleRows(debugBackend_->buildModuleRows());
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
    debugPage_->setBreakpointRows(debugBackend_->userBreakpointRows());
    bottom_->appendLog(QStringLiteral("三列表已刷新"));
    return true;
  }
  if (id == QStringLiteral("b2415-ref-mod")) {
    debugPage_->setModuleRows(debugBackend_->buildModuleRows());
    bottom_->appendLog(QStringLiteral("模块已刷新"));
    return true;
  }
  if (id == QStringLiteral("b2415-ref-thr")) {
    debugPage_->setThreadRows(debugBackend_->buildThreadRows());
    bottom_->appendLog(QStringLiteral("线程已刷新"));
    return true;
  }
  if (id == QStringLiteral("b2415-mod-n")) {
    bottom_->appendLog(QStringLiteral("模块=%1").arg(debugBackend_->buildModuleRows().size()));
    return true;
  }
  if (id == QStringLiteral("b2415-thr-n")) {
    bottom_->appendLog(QStringLiteral("线程=%1").arg(debugBackend_->buildThreadRows().size()));
    return true;
  }
  if (id == QStringLiteral("b2415-sess-fn")) {
    bottom_->appendLog(QStringLiteral("会话函数=%1").arg(debugBackend_->sessionFunctionCount()));
    return true;
  }
  if (id == QStringLiteral("b2415-sess-xr")) {
    bottom_->appendLog(QStringLiteral("xref边=%1").arg(debugBackend_->sessionXrefEdgeCount()));
    return true;
  }
  if (id == QStringLiteral("b2415-patch-log")) {
    showText(QStringLiteral("补丁日志"), debugBackend_->sessionPatchLogRows().join(QLatin1Char('\n')));
    return true;
  }
  if (id == QStringLiteral("b2415-patch-ex")) {
    saveLines(QStringLiteral("导出补丁"), QStringLiteral("patchlog.txt"), debugBackend_->sessionPatchLogRows());
    return true;
  }

    if (id == QStringLiteral("b2415-x-rh-01")) {
    showText(QStringLiteral("红字L1-01"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-02")) {
    showText(QStringLiteral("红字L1-02"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-03")) {
    showText(QStringLiteral("红字L1-03"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-04")) {
    showText(QStringLiteral("红字L1-04"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-05")) {
    showText(QStringLiteral("红字L1-05"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-06")) {
    showText(QStringLiteral("红字L1-06"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-07")) {
    showText(QStringLiteral("红字L1-07"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-08")) {
    showText(QStringLiteral("红字L1-08"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-09")) {
    showText(QStringLiteral("红字L1-09"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-10")) {
    showText(QStringLiteral("红字L1-10"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-11")) {
    showText(QStringLiteral("红字L1-11"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-12")) {
    showText(QStringLiteral("红字L1-12"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-13")) {
    showText(QStringLiteral("红字L1-13"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-14")) {
    showText(QStringLiteral("红字L1-14"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-15")) {
    showText(QStringLiteral("红字L1-15"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-16")) {
    showText(QStringLiteral("红字L1-16"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #16\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-17")) {
    showText(QStringLiteral("红字L1-17"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #17\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-18")) {
    showText(QStringLiteral("红字L1-18"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #18\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-19")) {
    showText(QStringLiteral("红字L1-19"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #19\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-rh-20")) {
    showText(QStringLiteral("红字L1-20"),
             QStringLiteral("批2415自★ · 红字 L1 诚实桩 #20\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-01")) {
    showText(QStringLiteral("Trace列L1-01"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-02")) {
    showText(QStringLiteral("Trace列L1-02"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-03")) {
    showText(QStringLiteral("Trace列L1-03"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-04")) {
    showText(QStringLiteral("Trace列L1-04"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-05")) {
    showText(QStringLiteral("Trace列L1-05"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-06")) {
    showText(QStringLiteral("Trace列L1-06"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-07")) {
    showText(QStringLiteral("Trace列L1-07"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-08")) {
    showText(QStringLiteral("Trace列L1-08"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-09")) {
    showText(QStringLiteral("Trace列L1-09"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-10")) {
    showText(QStringLiteral("Trace列L1-10"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-11")) {
    showText(QStringLiteral("Trace列L1-11"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-12")) {
    showText(QStringLiteral("Trace列L1-12"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-13")) {
    showText(QStringLiteral("Trace列L1-13"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-14")) {
    showText(QStringLiteral("Trace列L1-14"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-trcol-15")) {
    showText(QStringLiteral("Trace列L1-15"),
             QStringLiteral("批2415自★ · Trace列 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-01")) {
    showText(QStringLiteral("QTree符号L1-01"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-02")) {
    showText(QStringLiteral("QTree符号L1-02"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-03")) {
    showText(QStringLiteral("QTree符号L1-03"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-04")) {
    showText(QStringLiteral("QTree符号L1-04"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-05")) {
    showText(QStringLiteral("QTree符号L1-05"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-06")) {
    showText(QStringLiteral("QTree符号L1-06"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-07")) {
    showText(QStringLiteral("QTree符号L1-07"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-08")) {
    showText(QStringLiteral("QTree符号L1-08"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-09")) {
    showText(QStringLiteral("QTree符号L1-09"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-10")) {
    showText(QStringLiteral("QTree符号L1-10"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-11")) {
    showText(QStringLiteral("QTree符号L1-11"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-12")) {
    showText(QStringLiteral("QTree符号L1-12"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-13")) {
    showText(QStringLiteral("QTree符号L1-13"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-14")) {
    showText(QStringLiteral("QTree符号L1-14"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-qtree-15")) {
    showText(QStringLiteral("QTree符号L1-15"),
             QStringLiteral("批2415自★ · QTree符号 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-01")) {
    showText(QStringLiteral("PDBL1-01"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-02")) {
    showText(QStringLiteral("PDBL1-02"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-03")) {
    showText(QStringLiteral("PDBL1-03"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-04")) {
    showText(QStringLiteral("PDBL1-04"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-05")) {
    showText(QStringLiteral("PDBL1-05"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-06")) {
    showText(QStringLiteral("PDBL1-06"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-07")) {
    showText(QStringLiteral("PDBL1-07"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-08")) {
    showText(QStringLiteral("PDBL1-08"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-09")) {
    showText(QStringLiteral("PDBL1-09"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-10")) {
    showText(QStringLiteral("PDBL1-10"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-11")) {
    showText(QStringLiteral("PDBL1-11"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-12")) {
    showText(QStringLiteral("PDBL1-12"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-13")) {
    showText(QStringLiteral("PDBL1-13"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-14")) {
    showText(QStringLiteral("PDBL1-14"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-pdb-15")) {
    showText(QStringLiteral("PDBL1-15"),
             QStringLiteral("批2415自★ · PDB L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-01")) {
    showText(QStringLiteral("源码窗L1-01"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-02")) {
    showText(QStringLiteral("源码窗L1-02"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-03")) {
    showText(QStringLiteral("源码窗L1-03"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-04")) {
    showText(QStringLiteral("源码窗L1-04"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-05")) {
    showText(QStringLiteral("源码窗L1-05"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-06")) {
    showText(QStringLiteral("源码窗L1-06"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-07")) {
    showText(QStringLiteral("源码窗L1-07"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-08")) {
    showText(QStringLiteral("源码窗L1-08"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-09")) {
    showText(QStringLiteral("源码窗L1-09"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-src-10")) {
    showText(QStringLiteral("源码窗L1-10"),
             QStringLiteral("批2415自★ · 源码窗 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-01")) {
    showText(QStringLiteral("句柄类型L1-01"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-02")) {
    showText(QStringLiteral("句柄类型L1-02"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-03")) {
    showText(QStringLiteral("句柄类型L1-03"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-04")) {
    showText(QStringLiteral("句柄类型L1-04"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-05")) {
    showText(QStringLiteral("句柄类型L1-05"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-06")) {
    showText(QStringLiteral("句柄类型L1-06"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-07")) {
    showText(QStringLiteral("句柄类型L1-07"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-08")) {
    showText(QStringLiteral("句柄类型L1-08"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-09")) {
    showText(QStringLiteral("句柄类型L1-09"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-hnd-10")) {
    showText(QStringLiteral("句柄类型L1-10"),
             QStringLiteral("批2415自★ · 句柄类型 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-01")) {
    showText(QStringLiteral("LDR模块L1-01"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-02")) {
    showText(QStringLiteral("LDR模块L1-02"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-03")) {
    showText(QStringLiteral("LDR模块L1-03"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-04")) {
    showText(QStringLiteral("LDR模块L1-04"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-05")) {
    showText(QStringLiteral("LDR模块L1-05"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-06")) {
    showText(QStringLiteral("LDR模块L1-06"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-07")) {
    showText(QStringLiteral("LDR模块L1-07"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-08")) {
    showText(QStringLiteral("LDR模块L1-08"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-09")) {
    showText(QStringLiteral("LDR模块L1-09"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-ldr-10")) {
    showText(QStringLiteral("LDR模块L1-10"),
             QStringLiteral("批2415自★ · LDR模块 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-teb-01")) {
    showText(QStringLiteral("TEB视图L1-01"),
             QStringLiteral("批2415自★ · TEB视图 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-teb-02")) {
    showText(QStringLiteral("TEB视图L1-02"),
             QStringLiteral("批2415自★ · TEB视图 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-teb-03")) {
    showText(QStringLiteral("TEB视图L1-03"),
             QStringLiteral("批2415自★ · TEB视图 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-teb-04")) {
    showText(QStringLiteral("TEB视图L1-04"),
             QStringLiteral("批2415自★ · TEB视图 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-x-teb-05")) {
    showText(QStringLiteral("TEB视图L1-05"),
             QStringLiteral("批2415自★ · TEB视图 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-01")) {
    showText(QStringLiteral("条件红字L1-01"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-02")) {
    showText(QStringLiteral("条件红字L1-02"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-03")) {
    showText(QStringLiteral("条件红字L1-03"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-04")) {
    showText(QStringLiteral("条件红字L1-04"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-05")) {
    showText(QStringLiteral("条件红字L1-05"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-06")) {
    showText(QStringLiteral("条件红字L1-06"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-07")) {
    showText(QStringLiteral("条件红字L1-07"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-08")) {
    showText(QStringLiteral("条件红字L1-08"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-09")) {
    showText(QStringLiteral("条件红字L1-09"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-10")) {
    showText(QStringLiteral("条件红字L1-10"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-11")) {
    showText(QStringLiteral("条件红字L1-11"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-12")) {
    showText(QStringLiteral("条件红字L1-12"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-13")) {
    showText(QStringLiteral("条件红字L1-13"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-14")) {
    showText(QStringLiteral("条件红字L1-14"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-15")) {
    showText(QStringLiteral("条件红字L1-15"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-16")) {
    showText(QStringLiteral("条件红字L1-16"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #16\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-17")) {
    showText(QStringLiteral("条件红字L1-17"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #17\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-18")) {
    showText(QStringLiteral("条件红字L1-18"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #18\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-19")) {
    showText(QStringLiteral("条件红字L1-19"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #19\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-20")) {
    showText(QStringLiteral("条件红字L1-20"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #20\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-21")) {
    showText(QStringLiteral("条件红字L1-21"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #21\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-22")) {
    showText(QStringLiteral("条件红字L1-22"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #22\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-23")) {
    showText(QStringLiteral("条件红字L1-23"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #23\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-24")) {
    showText(QStringLiteral("条件红字L1-24"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #24\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-cond-25")) {
    showText(QStringLiteral("条件红字L1-25"),
             QStringLiteral("批2415自★ · 条件红字 L1 诚实桩 #25\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-01")) {
    showText(QStringLiteral("Trace配置L1-01"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-02")) {
    showText(QStringLiteral("Trace配置L1-02"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-03")) {
    showText(QStringLiteral("Trace配置L1-03"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-04")) {
    showText(QStringLiteral("Trace配置L1-04"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-05")) {
    showText(QStringLiteral("Trace配置L1-05"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-06")) {
    showText(QStringLiteral("Trace配置L1-06"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-07")) {
    showText(QStringLiteral("Trace配置L1-07"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-08")) {
    showText(QStringLiteral("Trace配置L1-08"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-09")) {
    showText(QStringLiteral("Trace配置L1-09"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-10")) {
    showText(QStringLiteral("Trace配置L1-10"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-11")) {
    showText(QStringLiteral("Trace配置L1-11"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-12")) {
    showText(QStringLiteral("Trace配置L1-12"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-13")) {
    showText(QStringLiteral("Trace配置L1-13"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-14")) {
    showText(QStringLiteral("Trace配置L1-14"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-15")) {
    showText(QStringLiteral("Trace配置L1-15"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-16")) {
    showText(QStringLiteral("Trace配置L1-16"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #16\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-17")) {
    showText(QStringLiteral("Trace配置L1-17"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #17\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-18")) {
    showText(QStringLiteral("Trace配置L1-18"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #18\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-19")) {
    showText(QStringLiteral("Trace配置L1-19"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #19\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-trcfg-20")) {
    showText(QStringLiteral("Trace配置L1-20"),
             QStringLiteral("批2415自★ · Trace配置 L1 诚实桩 #20\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-01")) {
    showText(QStringLiteral("符号树真接L1-01"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-02")) {
    showText(QStringLiteral("符号树真接L1-02"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-03")) {
    showText(QStringLiteral("符号树真接L1-03"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-04")) {
    showText(QStringLiteral("符号树真接L1-04"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-05")) {
    showText(QStringLiteral("符号树真接L1-05"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-06")) {
    showText(QStringLiteral("符号树真接L1-06"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-07")) {
    showText(QStringLiteral("符号树真接L1-07"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-08")) {
    showText(QStringLiteral("符号树真接L1-08"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-09")) {
    showText(QStringLiteral("符号树真接L1-09"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-10")) {
    showText(QStringLiteral("符号树真接L1-10"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-11")) {
    showText(QStringLiteral("符号树真接L1-11"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-12")) {
    showText(QStringLiteral("符号树真接L1-12"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-13")) {
    showText(QStringLiteral("符号树真接L1-13"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-14")) {
    showText(QStringLiteral("符号树真接L1-14"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-15")) {
    showText(QStringLiteral("符号树真接L1-15"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-16")) {
    showText(QStringLiteral("符号树真接L1-16"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #16\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-17")) {
    showText(QStringLiteral("符号树真接L1-17"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #17\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-18")) {
    showText(QStringLiteral("符号树真接L1-18"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #18\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-19")) {
    showText(QStringLiteral("符号树真接L1-19"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #19\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-sym-20")) {
    showText(QStringLiteral("符号树真接L1-20"),
             QStringLiteral("批2415自★ · 符号树真接 L1 诚实桩 #20\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-01")) {
    showText(QStringLiteral("PDB深链L1-01"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-02")) {
    showText(QStringLiteral("PDB深链L1-02"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-03")) {
    showText(QStringLiteral("PDB深链L1-03"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-04")) {
    showText(QStringLiteral("PDB深链L1-04"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-05")) {
    showText(QStringLiteral("PDB深链L1-05"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-06")) {
    showText(QStringLiteral("PDB深链L1-06"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-07")) {
    showText(QStringLiteral("PDB深链L1-07"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-08")) {
    showText(QStringLiteral("PDB深链L1-08"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-09")) {
    showText(QStringLiteral("PDB深链L1-09"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-10")) {
    showText(QStringLiteral("PDB深链L1-10"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-11")) {
    showText(QStringLiteral("PDB深链L1-11"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-12")) {
    showText(QStringLiteral("PDB深链L1-12"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-13")) {
    showText(QStringLiteral("PDB深链L1-13"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-14")) {
    showText(QStringLiteral("PDB深链L1-14"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-15")) {
    showText(QStringLiteral("PDB深链L1-15"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-16")) {
    showText(QStringLiteral("PDB深链L1-16"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #16\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-17")) {
    showText(QStringLiteral("PDB深链L1-17"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #17\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-18")) {
    showText(QStringLiteral("PDB深链L1-18"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #18\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-19")) {
    showText(QStringLiteral("PDB深链L1-19"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #19\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-pdb2-20")) {
    showText(QStringLiteral("PDB深链L1-20"),
             QStringLiteral("批2415自★ · PDB深链 L1 诚实桩 #20\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-01")) {
    showText(QStringLiteral("源码映射L1-01"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-02")) {
    showText(QStringLiteral("源码映射L1-02"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-03")) {
    showText(QStringLiteral("源码映射L1-03"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-04")) {
    showText(QStringLiteral("源码映射L1-04"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-05")) {
    showText(QStringLiteral("源码映射L1-05"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-06")) {
    showText(QStringLiteral("源码映射L1-06"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-07")) {
    showText(QStringLiteral("源码映射L1-07"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-08")) {
    showText(QStringLiteral("源码映射L1-08"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-09")) {
    showText(QStringLiteral("源码映射L1-09"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-10")) {
    showText(QStringLiteral("源码映射L1-10"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-11")) {
    showText(QStringLiteral("源码映射L1-11"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-12")) {
    showText(QStringLiteral("源码映射L1-12"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-13")) {
    showText(QStringLiteral("源码映射L1-13"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-14")) {
    showText(QStringLiteral("源码映射L1-14"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-src2-15")) {
    showText(QStringLiteral("源码映射L1-15"),
             QStringLiteral("批2415自★ · 源码映射 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-01")) {
    showText(QStringLiteral("句柄类型表L1-01"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-02")) {
    showText(QStringLiteral("句柄类型表L1-02"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-03")) {
    showText(QStringLiteral("句柄类型表L1-03"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-04")) {
    showText(QStringLiteral("句柄类型表L1-04"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-05")) {
    showText(QStringLiteral("句柄类型表L1-05"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-06")) {
    showText(QStringLiteral("句柄类型表L1-06"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-07")) {
    showText(QStringLiteral("句柄类型表L1-07"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-08")) {
    showText(QStringLiteral("句柄类型表L1-08"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-09")) {
    showText(QStringLiteral("句柄类型表L1-09"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-10")) {
    showText(QStringLiteral("句柄类型表L1-10"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-11")) {
    showText(QStringLiteral("句柄类型表L1-11"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-12")) {
    showText(QStringLiteral("句柄类型表L1-12"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-13")) {
    showText(QStringLiteral("句柄类型表L1-13"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-14")) {
    showText(QStringLiteral("句柄类型表L1-14"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-hnd2-15")) {
    showText(QStringLiteral("句柄类型表L1-15"),
             QStringLiteral("批2415自★ · 句柄类型表 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-01")) {
    showText(QStringLiteral("LDR真读L1-01"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-02")) {
    showText(QStringLiteral("LDR真读L1-02"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-03")) {
    showText(QStringLiteral("LDR真读L1-03"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-04")) {
    showText(QStringLiteral("LDR真读L1-04"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-05")) {
    showText(QStringLiteral("LDR真读L1-05"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-06")) {
    showText(QStringLiteral("LDR真读L1-06"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-07")) {
    showText(QStringLiteral("LDR真读L1-07"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-08")) {
    showText(QStringLiteral("LDR真读L1-08"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-09")) {
    showText(QStringLiteral("LDR真读L1-09"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-10")) {
    showText(QStringLiteral("LDR真读L1-10"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-11")) {
    showText(QStringLiteral("LDR真读L1-11"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #11\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-12")) {
    showText(QStringLiteral("LDR真读L1-12"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #12\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-13")) {
    showText(QStringLiteral("LDR真读L1-13"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #13\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-14")) {
    showText(QStringLiteral("LDR真读L1-14"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #14\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-ldr2-15")) {
    showText(QStringLiteral("LDR真读L1-15"),
             QStringLiteral("批2415自★ · LDR真读 L1 诚实桩 #15\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-01")) {
    showText(QStringLiteral("TEB字段L1-01"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-02")) {
    showText(QStringLiteral("TEB字段L1-02"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-03")) {
    showText(QStringLiteral("TEB字段L1-03"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-04")) {
    showText(QStringLiteral("TEB字段L1-04"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-05")) {
    showText(QStringLiteral("TEB字段L1-05"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-06")) {
    showText(QStringLiteral("TEB字段L1-06"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-07")) {
    showText(QStringLiteral("TEB字段L1-07"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-08")) {
    showText(QStringLiteral("TEB字段L1-08"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-09")) {
    showText(QStringLiteral("TEB字段L1-09"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-teb2-10")) {
    showText(QStringLiteral("TEB字段L1-10"),
             QStringLiteral("批2415自★ · TEB字段 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-01")) {
    showText(QStringLiteral("汇编注释L1-01"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-02")) {
    showText(QStringLiteral("汇编注释L1-02"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-03")) {
    showText(QStringLiteral("汇编注释L1-03"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-04")) {
    showText(QStringLiteral("汇编注释L1-04"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-05")) {
    showText(QStringLiteral("汇编注释L1-05"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-06")) {
    showText(QStringLiteral("汇编注释L1-06"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-07")) {
    showText(QStringLiteral("汇编注释L1-07"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-08")) {
    showText(QStringLiteral("汇编注释L1-08"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-09")) {
    showText(QStringLiteral("汇编注释L1-09"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-y-asm-10")) {
    showText(QStringLiteral("汇编注释L1-10"),
             QStringLiteral("批2415自★ · 汇编注释 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-01")) {
    showText(QStringLiteral("断点UXL1-01"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-02")) {
    showText(QStringLiteral("断点UXL1-02"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-03")) {
    showText(QStringLiteral("断点UXL1-03"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-04")) {
    showText(QStringLiteral("断点UXL1-04"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-05")) {
    showText(QStringLiteral("断点UXL1-05"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-06")) {
    showText(QStringLiteral("断点UXL1-06"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-07")) {
    showText(QStringLiteral("断点UXL1-07"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-08")) {
    showText(QStringLiteral("断点UXL1-08"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-09")) {
    showText(QStringLiteral("断点UXL1-09"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-bpux-10")) {
    showText(QStringLiteral("断点UXL1-10"),
             QStringLiteral("批2415自★ · 断点UX L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-trux-01")) {
    showText(QStringLiteral("Trace UXL1-01"),
             QStringLiteral("批2415自★ · Trace UX L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-trux-02")) {
    showText(QStringLiteral("Trace UXL1-02"),
             QStringLiteral("批2415自★ · Trace UX L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-trux-03")) {
    showText(QStringLiteral("Trace UXL1-03"),
             QStringLiteral("批2415自★ · Trace UX L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-trux-04")) {
    showText(QStringLiteral("Trace UXL1-04"),
             QStringLiteral("批2415自★ · Trace UX L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-trux-05")) {
    showText(QStringLiteral("Trace UXL1-05"),
             QStringLiteral("批2415自★ · Trace UX L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-trux-06")) {
    showText(QStringLiteral("Trace UXL1-06"),
             QStringLiteral("批2415自★ · Trace UX L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-trux-07")) {
    showText(QStringLiteral("Trace UXL1-07"),
             QStringLiteral("批2415自★ · Trace UX L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-trux-08")) {
    showText(QStringLiteral("Trace UXL1-08"),
             QStringLiteral("批2415自★ · Trace UX L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-symux-01")) {
    showText(QStringLiteral("符号UXL1-01"),
             QStringLiteral("批2415自★ · 符号UX L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-symux-02")) {
    showText(QStringLiteral("符号UXL1-02"),
             QStringLiteral("批2415自★ · 符号UX L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-symux-03")) {
    showText(QStringLiteral("符号UXL1-03"),
             QStringLiteral("批2415自★ · 符号UX L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-symux-04")) {
    showText(QStringLiteral("符号UXL1-04"),
             QStringLiteral("批2415自★ · 符号UX L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-symux-05")) {
    showText(QStringLiteral("符号UXL1-05"),
             QStringLiteral("批2415自★ · 符号UX L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-symux-06")) {
    showText(QStringLiteral("符号UXL1-06"),
             QStringLiteral("批2415自★ · 符号UX L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-symux-07")) {
    showText(QStringLiteral("符号UXL1-07"),
             QStringLiteral("批2415自★ · 符号UX L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-symux-08")) {
    showText(QStringLiteral("符号UXL1-08"),
             QStringLiteral("批2415自★ · 符号UX L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-pdbux-01")) {
    showText(QStringLiteral("PDB UXL1-01"),
             QStringLiteral("批2415自★ · PDB UX L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-pdbux-02")) {
    showText(QStringLiteral("PDB UXL1-02"),
             QStringLiteral("批2415自★ · PDB UX L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-pdbux-03")) {
    showText(QStringLiteral("PDB UXL1-03"),
             QStringLiteral("批2415自★ · PDB UX L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-pdbux-04")) {
    showText(QStringLiteral("PDB UXL1-04"),
             QStringLiteral("批2415自★ · PDB UX L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-pdbux-05")) {
    showText(QStringLiteral("PDB UXL1-05"),
             QStringLiteral("批2415自★ · PDB UX L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-pdbux-06")) {
    showText(QStringLiteral("PDB UXL1-06"),
             QStringLiteral("批2415自★ · PDB UX L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-srcux-01")) {
    showText(QStringLiteral("源码UXL1-01"),
             QStringLiteral("批2415自★ · 源码UX L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-srcux-02")) {
    showText(QStringLiteral("源码UXL1-02"),
             QStringLiteral("批2415自★ · 源码UX L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-srcux-03")) {
    showText(QStringLiteral("源码UXL1-03"),
             QStringLiteral("批2415自★ · 源码UX L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-srcux-04")) {
    showText(QStringLiteral("源码UXL1-04"),
             QStringLiteral("批2415自★ · 源码UX L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-srcux-05")) {
    showText(QStringLiteral("源码UXL1-05"),
             QStringLiteral("批2415自★ · 源码UX L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-srcux-06")) {
    showText(QStringLiteral("源码UXL1-06"),
             QStringLiteral("批2415自★ · 源码UX L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-memux-01")) {
    showText(QStringLiteral("内存视图L1-01"),
             QStringLiteral("批2415自★ · 内存视图 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-memux-02")) {
    showText(QStringLiteral("内存视图L1-02"),
             QStringLiteral("批2415自★ · 内存视图 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-memux-03")) {
    showText(QStringLiteral("内存视图L1-03"),
             QStringLiteral("批2415自★ · 内存视图 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-memux-04")) {
    showText(QStringLiteral("内存视图L1-04"),
             QStringLiteral("批2415自★ · 内存视图 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-memux-05")) {
    showText(QStringLiteral("内存视图L1-05"),
             QStringLiteral("批2415自★ · 内存视图 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-memux-06")) {
    showText(QStringLiteral("内存视图L1-06"),
             QStringLiteral("批2415自★ · 内存视图 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-sess-01")) {
    showText(QStringLiteral("会话账本L1-01"),
             QStringLiteral("批2415自★ · 会话账本 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-sess-02")) {
    showText(QStringLiteral("会话账本L1-02"),
             QStringLiteral("批2415自★ · 会话账本 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-sess-03")) {
    showText(QStringLiteral("会话账本L1-03"),
             QStringLiteral("批2415自★ · 会话账本 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-sess-04")) {
    showText(QStringLiteral("会话账本L1-04"),
             QStringLiteral("批2415自★ · 会话账本 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-sess-05")) {
    showText(QStringLiteral("会话账本L1-05"),
             QStringLiteral("批2415自★ · 会话账本 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-z-sess-06")) {
    showText(QStringLiteral("会话账本L1-06"),
             QStringLiteral("批2415自★ · 会话账本 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-01")) {
    showText(QStringLiteral("断点面板L1-01"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-02")) {
    showText(QStringLiteral("断点面板L1-02"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-03")) {
    showText(QStringLiteral("断点面板L1-03"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-04")) {
    showText(QStringLiteral("断点面板L1-04"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-05")) {
    showText(QStringLiteral("断点面板L1-05"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-06")) {
    showText(QStringLiteral("断点面板L1-06"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-07")) {
    showText(QStringLiteral("断点面板L1-07"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-08")) {
    showText(QStringLiteral("断点面板L1-08"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-09")) {
    showText(QStringLiteral("断点面板L1-09"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #09\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-bp-10")) {
    showText(QStringLiteral("断点面板L1-10"),
             QStringLiteral("批2415自★ · 断点面板 L1 诚实桩 #10\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-tr-01")) {
    showText(QStringLiteral("Trace面板L1-01"),
             QStringLiteral("批2415自★ · Trace面板 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-tr-02")) {
    showText(QStringLiteral("Trace面板L1-02"),
             QStringLiteral("批2415自★ · Trace面板 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-tr-03")) {
    showText(QStringLiteral("Trace面板L1-03"),
             QStringLiteral("批2415自★ · Trace面板 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-tr-04")) {
    showText(QStringLiteral("Trace面板L1-04"),
             QStringLiteral("批2415自★ · Trace面板 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-tr-05")) {
    showText(QStringLiteral("Trace面板L1-05"),
             QStringLiteral("批2415自★ · Trace面板 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-tr-06")) {
    showText(QStringLiteral("Trace面板L1-06"),
             QStringLiteral("批2415自★ · Trace面板 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-tr-07")) {
    showText(QStringLiteral("Trace面板L1-07"),
             QStringLiteral("批2415自★ · Trace面板 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-tr-08")) {
    showText(QStringLiteral("Trace面板L1-08"),
             QStringLiteral("批2415自★ · Trace面板 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-sym-01")) {
    showText(QStringLiteral("符号面板L1-01"),
             QStringLiteral("批2415自★ · 符号面板 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-sym-02")) {
    showText(QStringLiteral("符号面板L1-02"),
             QStringLiteral("批2415自★ · 符号面板 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-sym-03")) {
    showText(QStringLiteral("符号面板L1-03"),
             QStringLiteral("批2415自★ · 符号面板 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-sym-04")) {
    showText(QStringLiteral("符号面板L1-04"),
             QStringLiteral("批2415自★ · 符号面板 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-sym-05")) {
    showText(QStringLiteral("符号面板L1-05"),
             QStringLiteral("批2415自★ · 符号面板 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-sym-06")) {
    showText(QStringLiteral("符号面板L1-06"),
             QStringLiteral("批2415自★ · 符号面板 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-sym-07")) {
    showText(QStringLiteral("符号面板L1-07"),
             QStringLiteral("批2415自★ · 符号面板 L1 诚实桩 #07\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-sym-08")) {
    showText(QStringLiteral("符号面板L1-08"),
             QStringLiteral("批2415自★ · 符号面板 L1 诚实桩 #08\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-pdb-01")) {
    showText(QStringLiteral("PDB面板L1-01"),
             QStringLiteral("批2415自★ · PDB面板 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-pdb-02")) {
    showText(QStringLiteral("PDB面板L1-02"),
             QStringLiteral("批2415自★ · PDB面板 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-pdb-03")) {
    showText(QStringLiteral("PDB面板L1-03"),
             QStringLiteral("批2415自★ · PDB面板 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-pdb-04")) {
    showText(QStringLiteral("PDB面板L1-04"),
             QStringLiteral("批2415自★ · PDB面板 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-pdb-05")) {
    showText(QStringLiteral("PDB面板L1-05"),
             QStringLiteral("批2415自★ · PDB面板 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-pdb-06")) {
    showText(QStringLiteral("PDB面板L1-06"),
             QStringLiteral("批2415自★ · PDB面板 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-src-01")) {
    showText(QStringLiteral("源码面板L1-01"),
             QStringLiteral("批2415自★ · 源码面板 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-src-02")) {
    showText(QStringLiteral("源码面板L1-02"),
             QStringLiteral("批2415自★ · 源码面板 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-src-03")) {
    showText(QStringLiteral("源码面板L1-03"),
             QStringLiteral("批2415自★ · 源码面板 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-src-04")) {
    showText(QStringLiteral("源码面板L1-04"),
             QStringLiteral("批2415自★ · 源码面板 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-src-05")) {
    showText(QStringLiteral("源码面板L1-05"),
             QStringLiteral("批2415自★ · 源码面板 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-src-06")) {
    showText(QStringLiteral("源码面板L1-06"),
             QStringLiteral("批2415自★ · 源码面板 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-mem-01")) {
    showText(QStringLiteral("内存面板L1-01"),
             QStringLiteral("批2415自★ · 内存面板 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-mem-02")) {
    showText(QStringLiteral("内存面板L1-02"),
             QStringLiteral("批2415自★ · 内存面板 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-mem-03")) {
    showText(QStringLiteral("内存面板L1-03"),
             QStringLiteral("批2415自★ · 内存面板 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-mem-04")) {
    showText(QStringLiteral("内存面板L1-04"),
             QStringLiteral("批2415自★ · 内存面板 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-mem-05")) {
    showText(QStringLiteral("内存面板L1-05"),
             QStringLiteral("批2415自★ · 内存面板 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-mem-06")) {
    showText(QStringLiteral("内存面板L1-06"),
             QStringLiteral("批2415自★ · 内存面板 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-ux-01")) {
    showText(QStringLiteral("壳态提示L1-01"),
             QStringLiteral("批2415自★ · 壳态提示 L1 诚实桩 #01\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-ux-02")) {
    showText(QStringLiteral("壳态提示L1-02"),
             QStringLiteral("批2415自★ · 壳态提示 L1 诚实桩 #02\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-ux-03")) {
    showText(QStringLiteral("壳态提示L1-03"),
             QStringLiteral("批2415自★ · 壳态提示 L1 诚实桩 #03\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-ux-04")) {
    showText(QStringLiteral("壳态提示L1-04"),
             QStringLiteral("批2415自★ · 壳态提示 L1 诚实桩 #04\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-ux-05")) {
    showText(QStringLiteral("壳态提示L1-05"),
             QStringLiteral("批2415自★ · 壳态提示 L1 诚实桩 #05\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
  if (id == QStringLiteral("b2415-w-ux-06")) {
    showText(QStringLiteral("壳态提示L1-06"),
             QStringLiteral("批2415自★ · 壳态提示 L1 诚实桩 #06\n真能力未接；点此仅记账。\n召回 docs/fb-batch-2415-2026-12-15.md"));
    return true;
  }
bottom_->setProblem(QStringLiteral("批2415未实现：%1").arg(id));
  return true;
}
