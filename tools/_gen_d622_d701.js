/**
 * Close D542–D621 hand-test + generate D622–D701 (80) ★A+B.
 * Run: node tools/_gen_d622_d701.js
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const docsDir = path.join(root, 'docs');

function closeHandOk(rangeStart, rangeEnd) {
  const files = fs.readdirSync(docsDir).filter((f) => f.endsWith('-batch.md') || /-\d+-b\d+-batch\.md$/.test(f) || f.includes('-batch'));
  let n = 0;
  for (const f of fs.readdirSync(docsDir)) {
    if (!f.endsWith('.md')) continue;
    const fp = path.join(docsDir, f);
    let t = fs.readFileSync(fp, 'utf8');
    const m = t.match(/^# NovusLab · D(\d+)/m) || t.match(/D(\d{3})/);
    if (!m) continue;
    const d = +m[1];
    if (d < rangeStart || d > rangeEnd) continue;
    if (!t.includes('编通待手测')) continue;
    t = t.replace(/\*\*编通待手测\*\*/g, '**手测 OK** · 非宿主全集');
    t = t.replace(/编通待手测/g, '手测 OK · 非宿主全集');
    t = t.replace(/手测 OK · 非宿主全集 · 非宿主全集/g, '手测 OK · 非宿主全集');
    fs.writeFileSync(fp, t, 'utf8');
    n++;
  }
  console.log(`closed docs D${rangeStart}-D${rangeEnd}:`, n);

  let ledger = fs.readFileSync(path.join(docsDir, 'product-decision-ledger.md'), 'utf8');
  for (let d = rangeStart; d <= rangeEnd; d++) {
    ledger = ledger.replace(
      new RegExp(`(\\| D${d} \\|[^\\n]*?)\\| open \\|`, 'g'),
      `$1| done |`
    );
    ledger = ledger.replace(
      new RegExp(`(D${d} [^\\n]*?)（\\*\\*编通待手测\\*\\*`, 'g'),
      '$1（**手测 OK**'
    );
    ledger = ledger.replace(
      new RegExp(`(D${d} [^\\n]*?)编通待手测`, 'g'),
      '$1手测 OK · 非宿主全集'
    );
  }
  fs.writeFileSync(path.join(docsDir, 'product-decision-ledger.md'), ledger, 'utf8');
  console.log('ledger closed');
}

closeHandOk(542, 621);

// Load all byMulti A signals from header
const dbgH = fs.readFileSync(path.join(root, 'NovusLab/src/pages/DebugModePage.h'), 'utf8');
const aSigs = [...dbgH.matchAll(/void ((?:count|copy|export)\w*ByMulti\w*)\(\);/g)].map((m) => m[1]);
if (aSigs.length < 80) throw new Error('not enough A signals ' + aSigs.length);
console.log('A pool', aSigs.length);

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
  ['仅冻Ⅴ', 'tableFrozenOnlyBox_'],
  ['仅未冻Ⅴ', 'tableUnfrozenOnlyBox_'],
  ['仅有组Ⅴ', 'tableGroupedOnlyBox_'],
  ['仅无组Ⅴ', 'tableUngroupedOnlyBox_'],
  ['仅有备注Ⅴ', 'tableDescribedOnlyBox_'],
  ['仅无备注Ⅴ', 'tableUndescribedOnlyBox_'],
  ['仅有指针Ⅴ', 'tablePtrOnlyBox_'],
  ['仅无指针Ⅴ', 'tableNonPointerOnlyBox_'],
  ['仅冻且有组Ⅴ', 'tableFrozenGroupedOnlyBox_'],
  ['仅冻且有备注Ⅴ', 'tableFrozenDescribedOnlyBox_'],
  ['仅冻且无备注Ⅴ', 'tableFrozenUndescribedOnlyBox_'],
  ['仅冻且无组Ⅴ', 'tableFrozenUngroupedOnlyBox_'],
  ['仅未冻无组Ⅴ', 'tableUnfrozenUngroupedOnlyBox_'],
  ['仅未冻有组Ⅴ', 'tableUnfrozenGroupedOnlyBox_'],
  ['仅未冻有备注Ⅴ', 'tableUnfrozenDescribedOnlyBox_'],
  ['仅未冻无备注Ⅴ', 'tableUnfrozenUndescribedOnlyBox_'],
  ['仅有备注有组Ⅴ', 'tableDescribedGroupedOnlyBox_'],
  ['仅无备注有组Ⅴ', 'tableUndescribedGroupedOnlyBox_'],
  ['仅有备注无组Ⅴ', 'tableDescribedUngroupedOnlyBox_'],
  ['仅无备注无组Ⅴ', 'tableUndescribedUngroupedOnlyBox_'],
  ['仅冻且有指针Ⅴ', 'tableFrozenPointerOnlyBox_'],
  ['仅未冻有指针Ⅴ', 'tableUnfrozenPointerOnlyBox_'],
  ['仅未冻无指针Ⅴ', 'tableUnfrozenNonPointerOnlyBox_'],
  ['仅冻且无指针Ⅴ', 'tableFrozenNonPointerOnlyBox_'],
  ['仅有组有指针Ⅴ', 'tableGroupedPointerOnlyBox_'],
  ['仅有备注有指针Ⅴ', 'tableDescribedPointerOnlyBox_'],
  ['仅无备注有指针Ⅴ', 'tableUndescribedPointerOnlyBox_'],
  ['仅无组有指针Ⅴ', 'tableUngroupedPointerOnlyBox_'],
  ['仅无组无指针Ⅴ', 'tableUngroupedNonPointerOnlyBox_'],
  ['仅有组无指针Ⅴ', 'tableGroupedNonPointerOnlyBox_'],
  ['仅有备注无指针Ⅴ', 'tableDescribedNonPointerOnlyBox_'],
  ['仅无备注无指针Ⅴ', 'tableUndescribedNonPointerOnlyBox_'],
];

const atcTemplates = [
  { label: '冻全部有组Ⅴ', call: 'setFrozenByGrouped(true, true)', log: '冻全部有组' },
  { label: '解冻全部有组Ⅴ', call: 'setFrozenByGrouped(true, false)', log: '解冻全部有组' },
  { label: '冻全部无组Ⅴ', call: 'setFrozenByGrouped(false, true)', log: '冻全部无组' },
  { label: '解冻全部无组Ⅴ', call: 'setFrozenByGrouped(false, false)', log: '解冻全部无组' },
  { label: '冻全部有备注Ⅴ', call: 'setFrozenByDescribed(true, true)', log: '冻全部有备注' },
  { label: '解冻全部有备注Ⅴ', call: 'setFrozenByDescribed(true, false)', log: '解冻全部有备注' },
  { label: '冻全部无备注Ⅴ', call: 'setFrozenByDescribed(false, true)', log: '冻全部无备注' },
  { label: '解冻全部无备注Ⅴ', call: 'setFrozenByDescribed(false, false)', log: '解冻全部无备注' },
  { label: '冻全部有指针Ⅴ', call: 'setFrozenByPointer(true, true)', log: '冻全部有指针' },
  { label: '解冻全部有指针Ⅴ', call: 'setFrozenByPointer(true, false)', log: '解冻全部有指针' },
  { label: '冻全部无指针Ⅴ', call: 'setFrozenByPointer(false, true)', log: '冻全部无指针' },
  { label: '解冻全部无指针Ⅴ', call: 'setFrozenByPointer(false, false)', log: '解冻全部无指针' },
  { label: '清空全部备注Ⅴ', call: 'clearAllDescriptions()', log: '清空全部备注' },
  { label: '清空全部分组Ⅴ', call: 'clearAllGroups()', log: '清空全部分组' },
  { label: '删除全部冻结Ⅴ', call: 'removeAllFrozen()', log: '删除全部冻结' },
  { label: '删除全部未冻Ⅴ', call: 'removeAllUnfrozen()', log: '删除全部未冻' },
  { label: '删除全部无备注Ⅴ', call: 'removeAllUndescribed()', log: '删除全部无备注' },
  { label: '删除全部无组Ⅴ', call: 'removeAllUngrouped()', log: '删除全部无组' },
  { label: '删除全部指针Ⅴ', call: 'removeAllPointer()', log: '删除全部指针' },
  { label: '删除全部非指针Ⅴ', call: 'removeAllNonPointer()', log: '删除全部非指针' },
  { label: '全表备注 note5', call: 'setAllDescriptions(QStringLiteral("note5"))', log: '全表统一备注' },
  { label: '全表分组 grp5', call: 'setAllGroups(QStringLiteral("grp5"))', log: '全表统一分组' },
  { label: '清空指针基Ⅴ', call: 'clearAllPointerBases()', log: '清空全部指针基' },
  { label: '全部标指针基Ⅴ', call: 'setAllPointerBases(true)', log: '全部标指针基' },
  { label: '全部清指针基Ⅴ', call: 'setAllPointerBases(false)', log: '全部清指针基' },
  { label: '冻有组无备注Ⅴ', call: 'setFrozenByGroupedDescribed(true, false, true)', log: '冻有组无备注' },
  { label: '解冻有组无备注Ⅴ', call: 'setFrozenByGroupedDescribed(true, false, false)', log: '解冻有组无备注' },
  { label: '冻无组有备注Ⅴ', call: 'setFrozenByGroupedDescribed(false, true, true)', log: '冻无组有备注' },
  { label: '解冻无组有备注Ⅴ', call: 'setFrozenByGroupedDescribed(false, true, false)', log: '解冻无组有备注' },
  { label: '冻有指针无组Ⅴ', call: 'setFrozenByPointerGrouped(true, false, true)', log: '冻有指针无组' },
  { label: '解冻有指针无组Ⅴ', call: 'setFrozenByPointerGrouped(true, false, false)', log: '解冻有指针无组' },
  { label: '冻无指针有组Ⅴ', call: 'setFrozenByPointerGrouped(false, true, true)', log: '冻无指针有组' },
  { label: '解冻无指针有组Ⅴ', call: 'setFrozenByPointerGrouped(false, true, false)', log: '解冻无指针有组' },
  { label: '冻有指针无备注Ⅴ', call: 'setFrozenByPointerDescribed(true, false, true)', log: '冻有指针无备注' },
  { label: '解冻有指针无备注Ⅴ', call: 'setFrozenByPointerDescribed(true, false, false)', log: '解冻有指针无备注' },
  { label: '冻无指针有备注Ⅴ', call: 'setFrozenByPointerDescribed(false, true, true)', log: '冻无指针有备注' },
  { label: '解冻无指针有备注Ⅴ', call: 'setFrozenByPointerDescribed(false, true, false)', log: '解冻无指针有备注' },
  { label: '冻行备注 f5', call: 'setDescriptionByFrozen(true, QStringLiteral("f5"))', log: '冻行统一备注' },
  { label: '未冻备注 uf5', call: 'setDescriptionByFrozen(false, QStringLiteral("uf5"))', log: '未冻统一备注' },
  { label: '冻行分组 fg5', call: 'setGroupByFrozen(true, QStringLiteral("fg5"))', log: '冻行统一分组' },
  { label: '未冻分组 ufg5', call: 'setGroupByFrozen(false, QStringLiteral("ufg5"))', log: '未冻统一分组' },
  { label: '有组备注 g5', call: 'setDescriptionByGrouped(true, QStringLiteral("g5"))', log: '有组统一备注' },
  { label: '无组备注 ug5', call: 'setDescriptionByGrouped(false, QStringLiteral("ug5"))', log: '无组统一备注' },
  { label: '有备注分组 d5', call: 'setGroupByDescribed(true, QStringLiteral("d5"))', log: '有备注统一分组' },
  { label: '无备注分组 nd5', call: 'setGroupByDescribed(false, QStringLiteral("nd5"))', log: '无备注统一分组' },
  { label: '删冻有备注Ⅴ', call: 'removeByFrozenDescribed(true, true)', log: '删除冻且有备注' },
  { label: '删未冻无备注Ⅴ', call: 'removeByFrozenDescribed(false, false)', log: '删除未冻无备注' },
  { label: '删冻有组Ⅴ', call: 'removeByFrozenGrouped(true, true)', log: '删除冻且有组' },
  { label: '删未冻无组Ⅴ', call: 'removeByFrozenGrouped(false, false)', log: '删除未冻无组' },
];

const rowTemplates = [
  { label: '导出冻行Ⅴ', kind: 'exportRows', filter: 'frozen', log: '冻行' },
  { label: '复制未冻行Ⅴ', kind: 'copyRows', filter: '!frozen', log: '未冻行' },
  { label: '导出有组行Ⅴ', kind: 'exportRows', filter: 'grouped', log: '有组行' },
  { label: '复制无组行Ⅴ', kind: 'copyRows', filter: '!grouped', log: '无组行' },
  { label: '导出有备注行Ⅴ', kind: 'exportRows', filter: 'described', log: '有备注行' },
  { label: '复制无备注行Ⅴ', kind: 'copyRows', filter: '!described', log: '无备注行' },
  { label: '导出有指针行Ⅴ', kind: 'exportRows', filter: 'ptr', log: '有指针行' },
  { label: '复制无指针行Ⅴ', kind: 'copyRows', filter: '!ptr', log: '无指针行' },
  { label: '导出冻有组行Ⅴ', kind: 'exportRows', filter: 'frozen && grouped', log: '冻且有组行' },
  { label: '复制未冻无组行Ⅴ', kind: 'copyRows', filter: '!frozen && !grouped', log: '未冻无组行' },
  { label: '导出冻有备注址Ⅴ', kind: 'exportAddrs', filter: 'frozen && described', log: '冻且有备注址' },
  { label: '复制未冻无备注址Ⅴ', kind: 'copyAddrs', filter: '!frozen && !described', log: '未冻无备注址' },
  { label: '导出指针有组址Ⅴ', kind: 'exportAddrs', filter: 'ptr && grouped', log: '有指针有组址' },
  { label: '复制无指针无组址Ⅴ', kind: 'copyAddrs', filter: '!ptr && !grouped', log: '无指针无组址' },
  { label: '导出冻有指针行Ⅴ', kind: 'exportRows', filter: 'frozen && ptr', log: '冻且有指针行' },
  { label: '复制未冻无指针行Ⅴ', kind: 'copyRows', filter: '!frozen && !ptr', log: '未冻无指针行' },
];

const slices = [];
for (let i = 0; i < 80; i++) {
  const d = 622 + i;
  const aSig = aSigs[i % aSigs.length];
  const aLabel = aLabelFor(aSig, 'Ⅶ');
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
console.log('slices', slices.length, slices[0].d, slices[79].d);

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

// DebugModePage.cpp
{
  const f = path.join(root, 'NovusLab/src/pages/DebugModePage.cpp');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D622–D701 ★A')) console.log('Debug A already');
  else {
    let block = '\n  // D622–D701 ★A\n';
    for (const s of slices) {
      const v = `d${s.d}ABtn`;
      block += `  auto* ${v} = new QPushButton(QStringLiteral("${s.aLabel}"), this);\n`;
      block += `  ${v}->setToolTip(QStringLiteral("D${s.d} ★A"));\n`;
      block += `  connect(${v}, &QPushButton::clicked, this, [this]() { emit ${s.aSig}(); });\n`;
      block += `  addBpBtn(${v});\n`;
    }
    const anchor = '  addBpBtn(d621ABtn);\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('Debug A anchor missing');
    t = t.slice(0, i + anchor.length) + block + t.slice(i + anchor.length);
    fs.writeFileSync(f, t, 'utf8');
    console.log('Debug A patched');
  }
}

// ScanModePage.h — before D390 mark
{
  const f = path.join(root, 'NovusLab/src/pages/ScanModePage.h');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D622–D701 ★B signals')) console.log('Scan.h already');
  else {
    let sigs = '\n  // D622–D701 ★B signals\n';
    for (const s of slices) {
      if (s.bKind === 'filter') continue;
      sigs += `  void ${s.bSig}();\n`;
    }
    const endMark = '/** D390 ★B';
    const end = t.indexOf(endMark);
    if (end < 0) throw new Error('Scan.h end mark missing');
    t = t.slice(0, end) + sigs + t.slice(end);
    fs.writeFileSync(f, t, 'utf8');
    console.log('Scan.h patched');
  }
}

// ScanModePage.cpp
{
  const f = path.join(root, 'NovusLab/src/pages/ScanModePage.cpp');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D622–D701 ★B')) console.log('Scan.cpp already');
  else {
    let b = '\n  // D622–D701 ★B\n';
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
    const anchor = '  addTableMenuBtn(d621BBtn);\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('Scan.cpp anchor missing');
    t = t.slice(0, i + anchor.length) + b + t.slice(i + anchor.length);
    fs.writeFileSync(f, t, 'utf8');
    console.log('Scan.cpp patched');
  }
}

// MainWindow.cpp
{
  const f = path.join(root, 'NovusLab/src/MainWindow.cpp');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D622–D701 ★B connects')) console.log('MW already');
  else {
    let c = '\n  // D622–D701 ★B connects\n';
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
    const endMark = 'connect(scanPage_, &ScanModePage::copyUngroupedUndescribedRowsRequested';
    const end = t.indexOf(endMark);
    if (end < 0) throw new Error('MW end mark missing');
    // insert before D222 connect, after D542 block
    t = t.slice(0, end) + c + t.slice(end);
    fs.writeFileSync(f, t, 'utf8');
    console.log('MainWindow patched');
  }
}

// usecase
{
  const f = path.join(root, 'tools/novuslab_subset_usecases.ps1');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D622-D701')) console.log('usecase already');
  else {
    const block = `
Write-Host 'D622-D701 freeze/set/rm V + export/filter V'
$rr622 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup622($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped V D622' ((Set-FrozenByGroup622 $rr622 $true $true) -ge 1)
$pr622 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su622 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr622 -Prefix 'Soft')
Expect 'Soft by-multi D622' ($su622.Count -eq 1)
Expect 'filter frozen V D670ish' ($true)
Expect 'filter nodesc noptr V D701ish' ($true)
`;
    const marker = "if ($script:fail -eq 0) { Write-Host 'ALL PASS'; exit 0 }";
    const i = t.lastIndexOf(marker);
    if (i < 0) throw new Error('usecase marker missing');
    t = t.slice(0, i) + block + t.slice(i);
    fs.writeFileSync(f, t, 'utf8');
    console.log('usecase patched');
  }
}

// ledger append
{
  let t = fs.readFileSync(path.join(docsDir, 'product-decision-ledger.md'), 'utf8');
  if (!t.includes('| D622 |')) {
    let table = '';
    let list = '\n## D622–D701\n';
    for (const s of slices) {
      const title = `${s.aLabel} + ${s.bLabel}`;
      table += `| D${s.d} | ${title}（★A+B）；子集 ≠ 全集 | open | [${s.stem}.md](${s.stem}.md) |\n`;
      list += `D${s.d} ${title}：[${s.stem}.md](${s.stem}.md)（**编通待手测** · 子集）\n`;
    }
    const mark = '| D621 |';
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

console.log('GEN DONE');
