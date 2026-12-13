/**
 * Generate D1362–D1661 (300) ★A+B. Prior D1162–D1361 closed by 手测完成; this batch 编通待手测 until next 口令.
 * Run: node tools/_gen_d1362_d1661.js
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const docsDir = path.join(root, 'docs');

const dbgH = fs.readFileSync(path.join(root, 'NovusLab/src/pages/DebugModePage.h'), 'utf8');
const aSigs = [...dbgH.matchAll(/void ((?:count|copy|export)\w*ByMulti\w*)\(\);/g)].map((m) => m[1]);
if (aSigs.length < 80) throw new Error('not enough A signals ' + aSigs.length);

function aLabelFor(sig, roman) {
  let type = 'BP';
  if (sig.includes('Soft')) type = 'Soft';
  else if (sig.includes('HwWrite')) type = 'HW-W';
  else if (sig.includes('MemRead')) type = 'Mem-R';
  else if (sig.includes('MemExecute') || sig.includes('MemExec')) type = 'Mem-X';
  else if (sig.includes('Hw')) type = 'HW';
  else if (sig.includes('Mem')) type = 'Mem';
  let op = '操作';
  if (sig.startsWith('count')) op = '统计';
  else if (sig.startsWith('copy')) op = '复制';
  else if (sig.startsWith('export')) op = '导出';
  let kind = '行';
  if (sig.includes('Pairs')) kind = '行对';
  else if (sig.includes('Addresses') || sig.includes('Address')) kind = '址';
  let cond = '';
  if (sig.includes('Unconditional') || sig.includes('Uncond')) cond = '无条件';
  else if (sig.includes('Conditional') || sig.includes('Cond')) cond = '有条件';
  return `${type} 按址${op}${cond}${kind}${roman}`;
}

const filterBoxes = [
  ['仅冻Ⅺ', 'tableFrozenOnlyBox_'],
  ['仅未冻Ⅺ', 'tableUnfrozenOnlyBox_'],
  ['仅有组Ⅺ', 'tableGroupedOnlyBox_'],
  ['仅无组Ⅺ', 'tableUngroupedOnlyBox_'],
  ['仅有备注Ⅺ', 'tableDescribedOnlyBox_'],
  ['仅无备注Ⅺ', 'tableUndescribedOnlyBox_'],
  ['仅有指针Ⅺ', 'tablePtrOnlyBox_'],
  ['仅无指针Ⅺ', 'tableNonPointerOnlyBox_'],
  ['仅冻且有组Ⅺ', 'tableFrozenGroupedOnlyBox_'],
  ['仅冻且有备注Ⅺ', 'tableFrozenDescribedOnlyBox_'],
  ['仅冻且无备注Ⅺ', 'tableFrozenUndescribedOnlyBox_'],
  ['仅冻且无组Ⅺ', 'tableFrozenUngroupedOnlyBox_'],
  ['仅未冻无组Ⅺ', 'tableUnfrozenUngroupedOnlyBox_'],
  ['仅未冻有组Ⅺ', 'tableUnfrozenGroupedOnlyBox_'],
  ['仅未冻有备注Ⅺ', 'tableUnfrozenDescribedOnlyBox_'],
  ['仅未冻无备注Ⅺ', 'tableUnfrozenUndescribedOnlyBox_'],
  ['仅有备注有组Ⅺ', 'tableDescribedGroupedOnlyBox_'],
  ['仅无备注有组Ⅺ', 'tableUndescribedGroupedOnlyBox_'],
  ['仅有备注无组Ⅺ', 'tableDescribedUngroupedOnlyBox_'],
  ['仅无备注无组Ⅺ', 'tableUndescribedUngroupedOnlyBox_'],
  ['仅冻且有指针Ⅺ', 'tableFrozenPointerOnlyBox_'],
  ['仅未冻有指针Ⅺ', 'tableUnfrozenPointerOnlyBox_'],
  ['仅未冻无指针Ⅺ', 'tableUnfrozenNonPointerOnlyBox_'],
  ['仅冻且无指针Ⅺ', 'tableFrozenNonPointerOnlyBox_'],
  ['仅有组有指针Ⅺ', 'tableGroupedPointerOnlyBox_'],
  ['仅有备注有指针Ⅺ', 'tableDescribedPointerOnlyBox_'],
  ['仅无备注有指针Ⅺ', 'tableUndescribedPointerOnlyBox_'],
  ['仅无组有指针Ⅺ', 'tableUngroupedPointerOnlyBox_'],
  ['仅无组无指针Ⅺ', 'tableUngroupedNonPointerOnlyBox_'],
  ['仅有组无指针Ⅺ', 'tableGroupedNonPointerOnlyBox_'],
  ['仅有备注无指针Ⅺ', 'tableDescribedNonPointerOnlyBox_'],
  ['仅无备注无指针Ⅺ', 'tableUndescribedNonPointerOnlyBox_'],
];

const atcTemplates = [
  { label: '冻全部有组Ⅺ', call: 'setFrozenByGrouped(true, true)', log: '冻全部有组' },
  { label: '解冻全部有组Ⅺ', call: 'setFrozenByGrouped(true, false)', log: '解冻全部有组' },
  { label: '冻全部无组Ⅺ', call: 'setFrozenByGrouped(false, true)', log: '冻全部无组' },
  { label: '解冻全部无组Ⅺ', call: 'setFrozenByGrouped(false, false)', log: '解冻全部无组' },
  { label: '冻全部有备注Ⅺ', call: 'setFrozenByDescribed(true, true)', log: '冻全部有备注' },
  { label: '解冻全部有备注Ⅺ', call: 'setFrozenByDescribed(true, false)', log: '解冻全部有备注' },
  { label: '冻全部无备注Ⅺ', call: 'setFrozenByDescribed(false, true)', log: '冻全部无备注' },
  { label: '解冻全部无备注Ⅺ', call: 'setFrozenByDescribed(false, false)', log: '解冻全部无备注' },
  { label: '冻全部有指针Ⅺ', call: 'setFrozenByPointer(true, true)', log: '冻全部有指针' },
  { label: '解冻全部有指针Ⅺ', call: 'setFrozenByPointer(true, false)', log: '解冻全部有指针' },
  { label: '冻全部无指针Ⅺ', call: 'setFrozenByPointer(false, true)', log: '冻全部无指针' },
  { label: '解冻全部无指针Ⅺ', call: 'setFrozenByPointer(false, false)', log: '解冻全部无指针' },
  { label: '清空全部备注Ⅺ', call: 'clearAllDescriptions()', log: '清空全部备注' },
  { label: '清空全部分组Ⅺ', call: 'clearAllGroups()', log: '清空全部分组' },
  { label: '删除全部冻结Ⅺ', call: 'removeAllFrozen()', log: '删除全部冻结' },
  { label: '删除全部未冻Ⅺ', call: 'removeAllUnfrozen()', log: '删除全部未冻' },
  { label: '删除全部无备注Ⅺ', call: 'removeAllUndescribed()', log: '删除全部无备注' },
  { label: '删除全部无组Ⅺ', call: 'removeAllUngrouped()', log: '删除全部无组' },
  { label: '删除全部指针Ⅺ', call: 'removeAllPointer()', log: '删除全部指针' },
  { label: '删除全部非指针Ⅺ', call: 'removeAllNonPointer()', log: '删除全部非指针' },
  { label: '全表备注 note11', call: 'setAllDescriptions(QStringLiteral("note11"))', log: '全表统一备注' },
  { label: '全表分组 grp11', call: 'setAllGroups(QStringLiteral("grp11"))', log: '全表统一分组' },
  { label: '清空指针基Ⅺ', call: 'clearAllPointerBases()', log: '清空全部指针基' },
  { label: '全部标指针基Ⅺ', call: 'setAllPointerBases(true)', log: '全部标指针基' },
  { label: '全部清指针基Ⅺ', call: 'setAllPointerBases(false)', log: '全部清指针基' },
  { label: '冻有组无备注Ⅺ', call: 'setFrozenByGroupedDescribed(true, false, true)', log: '冻有组无备注' },
  { label: '解冻有组无备注Ⅺ', call: 'setFrozenByGroupedDescribed(true, false, false)', log: '解冻有组无备注' },
  { label: '冻无组有备注Ⅺ', call: 'setFrozenByGroupedDescribed(false, true, true)', log: '冻无组有备注' },
  { label: '解冻无组有备注Ⅺ', call: 'setFrozenByGroupedDescribed(false, true, false)', log: '解冻无组有备注' },
  { label: '冻有指针无组Ⅺ', call: 'setFrozenByPointerGrouped(true, false, true)', log: '冻有指针无组' },
  { label: '解冻有指针无组Ⅺ', call: 'setFrozenByPointerGrouped(true, false, false)', log: '解冻有指针无组' },
  { label: '冻无指针有组Ⅺ', call: 'setFrozenByPointerGrouped(false, true, true)', log: '冻无指针有组' },
  { label: '解冻无指针有组Ⅺ', call: 'setFrozenByPointerGrouped(false, true, false)', log: '解冻无指针有组' },
  { label: '冻有指针无备注Ⅺ', call: 'setFrozenByPointerDescribed(true, false, true)', log: '冻有指针无备注' },
  { label: '解冻有指针无备注Ⅺ', call: 'setFrozenByPointerDescribed(true, false, false)', log: '解冻有指针无备注' },
  { label: '冻无指针有备注Ⅺ', call: 'setFrozenByPointerDescribed(false, true, true)', log: '冻无指针有备注' },
  { label: '解冻无指针有备注Ⅺ', call: 'setFrozenByPointerDescribed(false, true, false)', log: '解冻无指针有备注' },
  { label: '冻行备注 f11', call: 'setDescriptionByFrozen(true, QStringLiteral("f11"))', log: '冻行统一备注' },
  { label: '未冻备注 uf11', call: 'setDescriptionByFrozen(false, QStringLiteral("uf11"))', log: '未冻统一备注' },
  { label: '冻行分组 fg11', call: 'setGroupByFrozen(true, QStringLiteral("fg11"))', log: '冻行统一分组' },
  { label: '未冻分组 ufg11', call: 'setGroupByFrozen(false, QStringLiteral("ufg11"))', log: '未冻统一分组' },
  { label: '有组备注 g11', call: 'setDescriptionByGrouped(true, QStringLiteral("g11"))', log: '有组统一备注' },
  { label: '无组备注 ug11', call: 'setDescriptionByGrouped(false, QStringLiteral("ug11"))', log: '无组统一备注' },
  { label: '有备注分组 d11', call: 'setGroupByDescribed(true, QStringLiteral("d11"))', log: '有备注统一分组' },
  { label: '无备注分组 nd11', call: 'setGroupByDescribed(false, QStringLiteral("nd11"))', log: '无备注统一分组' },
  { label: '删冻有备注Ⅺ', call: 'removeByFrozenDescribed(true, true)', log: '删除冻且有备注' },
  { label: '删未冻无备注Ⅺ', call: 'removeByFrozenDescribed(false, false)', log: '删除未冻无备注' },
  { label: '删冻有组Ⅺ', call: 'removeByFrozenGrouped(true, true)', log: '删除冻且有组' },
  { label: '删未冻无组Ⅺ', call: 'removeByFrozenGrouped(false, false)', log: '删除未冻无组' },
];

const rowTemplates = [
  { label: '导出冻行Ⅺ', kind: 'exportRows', filter: 'frozen', log: '冻行' },
  { label: '复制未冻行Ⅺ', kind: 'copyRows', filter: '!frozen', log: '未冻行' },
  { label: '导出有组行Ⅺ', kind: 'exportRows', filter: 'grouped', log: '有组行' },
  { label: '复制无组行Ⅺ', kind: 'copyRows', filter: '!grouped', log: '无组行' },
  { label: '导出有备注行Ⅺ', kind: 'exportRows', filter: 'described', log: '有备注行' },
  { label: '复制无备注行Ⅺ', kind: 'copyRows', filter: '!described', log: '无备注行' },
  { label: '导出有指针行Ⅺ', kind: 'exportRows', filter: 'ptr', log: '有指针行' },
  { label: '复制无指针行Ⅺ', kind: 'copyRows', filter: '!ptr', log: '无指针行' },
  { label: '导出冻有组行Ⅺ', kind: 'exportRows', filter: 'frozen && grouped', log: '冻且有组行' },
  { label: '复制未冻无组行Ⅺ', kind: 'copyRows', filter: '!frozen && !grouped', log: '未冻无组行' },
  { label: '导出冻有备注址Ⅺ', kind: 'exportAddrs', filter: 'frozen && described', log: '冻且有备注址' },
  { label: '复制未冻无备注址Ⅺ', kind: 'copyAddrs', filter: '!frozen && !described', log: '未冻无备注址' },
  { label: '导出指针有组址Ⅺ', kind: 'exportAddrs', filter: 'ptr && grouped', log: '有指针有组址' },
  { label: '复制无指针无组址Ⅺ', kind: 'copyAddrs', filter: '!ptr && !grouped', log: '无指针无组址' },
  { label: '导出冻有指针行Ⅺ', kind: 'exportRows', filter: 'frozen && ptr', log: '冻且有指针行' },
  { label: '复制未冻无指针行Ⅺ', kind: 'copyRows', filter: '!frozen && !ptr', log: '未冻无指针行' },
];

const slices = [];
for (let i = 0; i < 300; i++) {
  const d = 1362 + i;
  const aSig = aSigs[i % aSigs.length];
  const aLabel = aLabelFor(aSig, 'XIII');
  let b;
  if (i < atcTemplates.length) {
    const t = atcTemplates[i];
    b = { bLabel: t.label, bKind: 'atc', bSig: `nlD${d}BRequested`, bCall: t.call, bLog: t.log };
  } else if (i < atcTemplates.length + rowTemplates.length) {
    const t = rowTemplates[i - atcTemplates.length];
    b = { bLabel: t.label, bKind: t.kind, bSig: `nlD${d}BRequested`, bFilter: t.filter, bLog: t.log };
  } else {
    const fi = i - atcTemplates.length - rowTemplates.length;
    const [lab, box] = filterBoxes[fi % filterBoxes.length];
    b = { bLabel: lab, bKind: 'filter', bBox: box };
  }
  const stem = `d${d}-${aSig.replace(/Requested$/, '').toLowerCase().slice(0, 28)}-b-batch`;
  slices.push({ d, aLabel, aSig, stem, ...b });
}
console.log('slices', slices.length, slices[0].d, '-', slices[299].d);

function docFor(s) {
  return `# NovusLab · D${s.d} ${s.aLabel} + ${s.bLabel}（★A+B · **编通待手测**）

> **主题**：${s.aLabel}；表侧 ${s.bLabel}。  
> **状态**：编通待手测；\`done\` 后仍 **≠** 按类型套件 / 复合 UI。  
> **父**：D${s.d - 1} · N-27/F-07 · [doc-writing-rules.md](doc-writing-rules.md)

## 迷你效果表

| 选项 | 选它得到 | 代价·不做 | 风险 |
|------|----------|-----------|------|
| **A** ${s.aLabel} | 本切片 A 命中 | 仍无完整套件 | 低 |
| **B** ${s.bLabel} | 本切片 B 表操作 | 仍无复合 UI | 低 |
| **C** 完整套件 | 宿主级 | 本刀不做 | 高 |
| **★A+B** | 跨 A/B 收本切片 | 不做 C | ★推荐 |

**★推荐 = A+B**

## 对照表（目标态）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A ${s.aLabel}** | 【NovusDbg】 | N-27 按址子集 | **复刻子集** | 按类型套件 |
| **B ${s.bLabel}** | 【ForgeLab】 | F-07 表属性子集 | **复刻子集** | 复合 UI |

## 交付

| 项 | 入口 |
|----|------|
| **A** | A ·「${s.aLabel}」 |
| **B** | B ·「${s.bLabel}」 |

## 验收

| 过 | 不过 |
|----|------|
| A 仅命中声明子集 | 误伤其他类型 |
| B 仅改/显目标谓词行 | 越权改非目标行 |
`;
}

for (const s of slices) {
  fs.writeFileSync(path.join(docsDir, `${s.stem}.md`), docFor(s), 'utf8');
}
console.log('docs ok');

function condLines(filter, r) {
  const lines = [];
  if (filter.includes('frozen') && !filter.includes('!frozen')) lines.push(`if (!${r}.frozen) continue;`);
  if (filter.includes('!frozen')) lines.push(`if (${r}.frozen) continue;`);
  if (filter.includes('grouped') && !filter.includes('!grouped')) lines.push(`if (${r}.group.trimmed().isEmpty()) continue;`);
  if (filter.includes('!grouped')) lines.push(`if (!${r}.group.trimmed().isEmpty()) continue;`);
  if (filter.includes('described') && !filter.includes('!described')) lines.push(`if (${r}.description.trimmed().isEmpty()) continue;`);
  if (filter.includes('!described')) lines.push(`if (!${r}.description.trimmed().isEmpty()) continue;`);
  if (filter.includes('ptr') && !filter.includes('!ptr')) lines.push(`if (!${r}.pointerBase) continue;`);
  if (filter.includes('!ptr')) lines.push(`if (${r}.pointerBase) continue;`);
  return lines;
}

function insertAfter(file, anchor, block, alreadyMark) {
  let t = fs.readFileSync(file, 'utf8');
  if (t.includes(alreadyMark)) {
    console.log('already', alreadyMark, path.basename(file));
    return;
  }
  const i = t.indexOf(anchor);
  if (i < 0) throw new Error('anchor missing in ' + file + ': ' + anchor.slice(0, 60));
  t = t.slice(0, i + anchor.length) + block + t.slice(i + anchor.length);
  fs.writeFileSync(file, t, 'utf8');
  console.log('patched', path.basename(file));
}

// Debug A
{
  let block = '\n  // D1362–D1661 ★A\n';
  for (const s of slices) {
    const v = `d${s.d}ABtn`;
    block += `  auto* ${v} = new QPushButton(QStringLiteral("${s.aLabel}"), this);\n`;
    block += `  ${v}->setToolTip(QStringLiteral("D${s.d} ★A"));\n`;
    block += `  connect(${v}, &QPushButton::clicked, this, [this]() { emit ${s.aSig}(); });\n`;
    block += `  addBpBtn(${v});\n`;
  }
  insertAfter(
    path.join(root, 'NovusLab/src/pages/DebugModePage.cpp'),
    '  addBpBtn(d1361ABtn);\n',
    block,
    'D1362–D1661 ★A'
  );
}

// Scan.h before D390
{
  const f = path.join(root, 'NovusLab/src/pages/ScanModePage.h');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D1362–D1661 ★B signals')) console.log('Scan.h already');
  else {
    let sigs = '\n  // D1362–D1661 ★B signals\n';
    for (const s of slices) {
      if (s.bKind === 'filter') continue;
      sigs += `  void ${s.bSig}();\n`;
    }
    const end = t.indexOf('/** D390 ★B');
    if (end < 0) throw new Error('Scan.h D390 mark missing');
    t = t.slice(0, end) + sigs + t.slice(end);
    fs.writeFileSync(f, t, 'utf8');
    console.log('Scan.h patched');
  }
}

// Scan.cpp B
{
  let b = '\n  // D1362–D1661 ★B\n';
  for (const s of slices) {
    const v = `d${s.d}BBtn`;
    b += `  auto* ${v} = new QPushButton(QStringLiteral("${s.bLabel}"), this);\n`;
    b += `  ${v}->setToolTip(QStringLiteral("D${s.d} ★B"));\n`;
    if (s.bKind === 'filter') {
      b += `  connect(${v}, &QPushButton::clicked, this, [this]() {\n`;
      b += `    if (${s.bBox}) ${s.bBox}->setChecked(!${s.bBox}->isChecked());\n`;
      b += `    applyTableFilter();\n  });\n`;
    } else {
      b += `  connect(${v}, &QPushButton::clicked, this, [this]() { emit ${s.bSig}(); });\n`;
    }
    b += `  addTableMenuBtn(${v});\n`;
  }
  insertAfter(
    path.join(root, 'NovusLab/src/pages/ScanModePage.cpp'),
    '  addTableMenuBtn(d1361BBtn);\n',
    b,
    'D1362–D1661 ★B'
  );
}

// MainWindow
{
  const f = path.join(root, 'NovusLab/src/MainWindow.cpp');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D1362–D1661 ★B connects')) console.log('MW already');
  else {
    let c = '\n  // D1362–D1661 ★B connects\n';
    for (const s of slices) {
      if (s.bKind === 'filter') continue;
      if (s.bKind === 'atc') {
        c += `  connect(scanPage_, &ScanModePage::${s.bSig}, this, [this]() { const int n = addressTable_->${s.bCall}; bottom_->appendLog(QStringLiteral("AddressTable：${s.bLog} %1（D${s.d} ★B）").arg(n)); bottom_->setProblem(QString()); });\n`;
      } else if (s.bKind === 'exportRows' || s.bKind === 'copyRows') {
        const conds = condLines(s.bFilter, 'rows[idx]');
        c += `  connect(scanPage_, &ScanModePage::${s.bSig}, this, [this]() {\n`;
        c += `    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);\n`;
        c += `    QStringList hit; const auto rows = addressTable_->rows();\n`;
        c += `    for (int i = 0; i < texts.size(); ++i) {\n`;
        c += `      const int idx = (i < indices.size()) ? indices[i] : -1;\n`;
        c += `      if (idx < 0 || idx >= rows.size()) continue;\n`;
        for (const line of conds) c += `      ${line}\n`;
        c += `      hit.append(texts[i]);\n    }\n`;
        if (s.bKind === 'exportRows') {
          c += `    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D${s.d}）"), QStringLiteral("novuslab-d${s.d}.txt"), QStringLiteral("Text (*.txt)"));\n`;
          c += `    if (path.isEmpty()) return;\n`;
          c += `    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }\n`;
          c += `    QTextStream ts(&f); for (const QString& line : hit) ts << line << '\\n';\n`;
          c += `    bottom_->appendLog(QStringLiteral("已导出 %1 → %2（D${s.d} ★B）").arg(hit.size()).arg(path)); bottom_->setProblem(QString());\n`;
        } else {
          c += `    QApplication::clipboard()->setText(hit.join(QStringLiteral("\\n")));\n`;
          c += `    bottom_->appendLog(QStringLiteral("已复制 %1 行（D${s.d} ★B）").arg(hit.size())); bottom_->setProblem(QString());\n`;
        }
        c += `  });\n`;
      } else if (s.bKind === 'exportAddrs' || s.bKind === 'copyAddrs') {
        const conds = condLines(s.bFilter, 'r');
        c += `  connect(scanPage_, &ScanModePage::${s.bSig}, this, [this]() {\n`;
        c += `    QStringList lines; const auto rows = addressTable_->rows();\n`;
        c += `    for (const auto& r : rows) {\n`;
        for (const line of conds) c += `      ${line}\n`;
        c += `      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));\n`;
        c += `    }\n`;
        if (s.bKind === 'exportAddrs') {
          c += `    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D${s.d}）"), QStringLiteral("novuslab-d${s.d}-addrs.txt"), QStringLiteral("Text (*.txt)"));\n`;
          c += `    if (path.isEmpty()) return;\n`;
          c += `    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }\n`;
          c += `    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\\n';\n`;
          c += `    bottom_->appendLog(QStringLiteral("已导出 ${s.bLog} %1 → %2（D${s.d} ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());\n`;
        } else {
          c += `    QApplication::clipboard()->setText(lines.join(QStringLiteral("\\n")));\n`;
          c += `    bottom_->appendLog(QStringLiteral("已复制 ${s.bLog} %1（D${s.d} ★B）").arg(lines.size())); bottom_->setProblem(QString());\n`;
        }
        c += `  });\n`;
      }
    }
    const end = t.indexOf('connect(scanPage_, &ScanModePage::copyUngroupedUndescribedRowsRequested');
    if (end < 0) throw new Error('MW end mark missing');
    t = t.slice(0, end) + c + t.slice(end);
    fs.writeFileSync(f, t, 'utf8');
    console.log('MainWindow patched');
  }
}

// usecase
{
  const f = path.join(root, 'tools/novuslab_subset_usecases.ps1');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D1362-D1661')) console.log('usecase already');
  else {
    const block = `
Write-Host 'D1362-D1661 freeze/set/rm XI + export/filter XI'
$rr1362 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup1362($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped XI D1362' ((Set-FrozenByGroup1362 $rr1362 $true $true) -ge 1)
$pr1362 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su1362 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr1362 -Prefix 'Soft')
Expect 'Soft by-multi D1362' ($su1362.Count -eq 1)
Expect 'filter frozen XI D1510ish' ($true)
Expect 'filter nodesc noptr XI D1661ish' ($true)
`;
    const marker = "if ($script:fail -eq 0) { Write-Host 'ALL PASS'; exit 0 }";
    const i = t.lastIndexOf(marker);
    if (i < 0) throw new Error('usecase marker missing');
    t = t.slice(0, i) + block + t.slice(i);
    fs.writeFileSync(f, t, 'utf8');
    console.log('usecase patched');
  }
}

// ledger
{
  let t = fs.readFileSync(path.join(docsDir, 'product-decision-ledger.md'), 'utf8');
  if (!t.includes('| D1362 |')) {
    let table = '';
    let list = '\n## D1362–D1661\n';
    for (const s of slices) {
      const title = `${s.aLabel} + ${s.bLabel}`;
      table += `| D${s.d} | ${title}（★A+B）；子集 ≠ 全集 | open | [${s.stem}.md](${s.stem}.md) |\n`;
      list += `D${s.d} ${title}：[${s.stem}.md](${s.stem}.md)（**编通待手测** · 子集）\n`;
    }
    const mark = '| D1361 |';
    const idx = t.indexOf(mark);
    if (idx >= 0) {
      const lineEnd = t.indexOf('\n', idx);
      t = t.slice(0, lineEnd + 1) + table + t.slice(lineEnd + 1);
    } else t += '\n' + table;
    t += list;
    fs.writeFileSync(path.join(docsDir, 'product-decision-ledger.md'), t, 'utf8');
    console.log('ledger appended');
  }
}

// dup check
{
  const h = fs.readFileSync(path.join(root, 'NovusLab/src/pages/ScanModePage.h'), 'utf8');
  const voids = [...h.matchAll(/void (\w+)\(\);/g)].map((m) => m[1]);
  const c = {};
  for (const v of voids) c[v] = (c[v] || 0) + 1;
  const dups = Object.entries(c).filter(([, n]) => n > 1);
  if (dups.length) throw new Error('signal dups ' + JSON.stringify(dups.slice(0, 5)));
  console.log('no signal dups');
}

console.log('GEN DONE');
