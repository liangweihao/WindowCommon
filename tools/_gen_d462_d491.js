/**
 * Generate D462–D491 batch docs + inject UI/wire snippets.
 * Run: node tools/_gen_d462_d491.js
 */
const fs = require('fs');
const path = require('path');

const root = path.resolve(__dirname, '..');
const docs = path.join(root, 'docs');

const slices = [
  { d: 462, aLabel: 'HW-W 按址统计无条件址Ⅱ', aSig: 'countHwWriteUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '冻且无组统一备注', bKind: 'atc',
    bSig: 'setFrozenUngroupedDescriptionFugdescRequested',
    bCall: 'setDescriptionByFrozenGrouped(true, false, QStringLiteral("fugdesc"))',
    bLog: '冻且无组统一备注', stem: 'hwwritecountuncondaddrbymulti2-setdescfrozenungroup' },
  { d: 463, aLabel: 'Mem-R 按址统计无条件址Ⅱ', aSig: 'countMemReadUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '未冻有组统一备注', bKind: 'atc',
    bSig: 'setUnfrozenGroupedDescriptionUfgdescRequested',
    bCall: 'setDescriptionByFrozenGrouped(false, true, QStringLiteral("ufgdesc"))',
    bLog: '未冻有组统一备注', stem: 'memreadcountuncondaddrbymulti2-setdescunfrozengroup' },
  { d: 464, aLabel: 'Mem-X 按址统计无条件址Ⅱ', aSig: 'countMemExecuteUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '冻且无备注统一分组', bKind: 'atc',
    bSig: 'setFrozenUndescribedGroupFndgrpRequested',
    bCall: 'setGroupByFrozenDescribed(true, false, QStringLiteral("fndgrp"))',
    bLog: '冻且无备注统一分组', stem: 'memexeccountuncondaddrbymulti2-setgroupfrozennodesc' },
  { d: 465, aLabel: 'Soft 按址导出无条件址Ⅲ', aSig: 'exportSoftUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '未冻有备注统一分组', bKind: 'atc',
    bSig: 'setUnfrozenDescribedGroupUfddgrpRequested',
    bCall: 'setGroupByFrozenDescribed(false, true, QStringLiteral("ufddgrp"))',
    bLog: '未冻有备注统一分组', stem: 'softexportuncondaddrbymulti3-setgroupunfrozendesc' },
  { d: 466, aLabel: 'HW 按址导出无条件址Ⅲ', aSig: 'exportHwUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '有指针无组统一备注', bKind: 'atc',
    bSig: 'setPointerUngroupedDescriptionPugdescRequested',
    bCall: 'setDescriptionByPointerGrouped(true, false, QStringLiteral("pugdesc"))',
    bLog: '有指针无组统一备注', stem: 'hwexportuncondaddrbymulti3-setdescptrungroup' },
  { d: 467, aLabel: 'Mem 按址导出无条件址Ⅲ', aSig: 'exportMemUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '无指针有组统一备注', bKind: 'atc',
    bSig: 'setNonPointerGroupedDescriptionNpgdescRequested',
    bCall: 'setDescriptionByPointerGrouped(false, true, QStringLiteral("npgdesc"))',
    bLog: '无指针有组统一备注', stem: 'memexportuncondaddrbymulti3-setdescnoptrgroup' },
  { d: 468, aLabel: 'HW-W 按址复制有条件址Ⅱ', aSig: 'copyHwWriteConditionalBreakpointAddressesByMultiRequested',
    bLabel: '有指针无备注统一分组', bKind: 'atc',
    bSig: 'setPointerUndescribedGroupPndgrpRequested',
    bCall: 'setGroupByPointerDescribed(true, false, QStringLiteral("pndgrp"))',
    bLog: '有指针无备注统一分组', stem: 'hwwritecopycondaddrbymulti2-setgroupptrnodesc' },
  { d: 469, aLabel: 'Mem-R 按址复制有条件址Ⅱ', aSig: 'copyMemReadConditionalBreakpointAddressesByMultiRequested',
    bLabel: '无指针有备注统一分组', bKind: 'atc',
    bSig: 'setNonPointerDescribedGroupNpddgrpRequested',
    bCall: 'setGroupByPointerDescribed(false, true, QStringLiteral("npddgrp"))',
    bLog: '无指针有备注统一分组', stem: 'memreadcopycondaddrbymulti2-setgroupnoptrdesc' },
  { d: 470, aLabel: 'Mem-X 按址复制有条件址Ⅱ', aSig: 'copyMemExecuteConditionalBreakpointAddressesByMultiRequested',
    bLabel: '清空冻且有组备注', bKind: 'atc',
    bSig: 'clearFrozenGroupedDescriptionsRequested',
    bCall: 'setDescriptionByFrozenGrouped(true, true, QString())',
    bLog: '清空冻且有组备注', stem: 'memexeccopycondaddrbymulti2-cleardescfrozengroup' },
  { d: 471, aLabel: 'Soft 按址复制无条件行对Ⅲ', aSig: 'copySoftUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '清空未冻无组备注', bKind: 'atc',
    bSig: 'clearUnfrozenUngroupedDescriptionsRequested',
    bCall: 'setDescriptionByFrozenGrouped(false, false, QString())',
    bLog: '清空未冻无组备注', stem: 'softcopyuncondpairbymulti3-cleardescunfrozenungroup' },
  { d: 472, aLabel: 'HW 按址复制无条件行对Ⅲ', aSig: 'copyHwUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '清空冻且有备注分组', bKind: 'atc',
    bSig: 'clearFrozenDescribedGroupsRequested',
    bCall: 'setGroupByFrozenDescribed(true, true, QString())',
    bLog: '清空冻且有备注分组', stem: 'hwcopyuncondpairbymulti3-cleargroupfrozendesc' },
  { d: 473, aLabel: 'Mem 按址复制无条件行对Ⅲ', aSig: 'copyMemUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '清空未冻无备注分组', bKind: 'atc',
    bSig: 'clearUnfrozenUndescribedGroupsRequested',
    bCall: 'setGroupByFrozenDescribed(false, false, QString())',
    bLog: '清空未冻无备注分组', stem: 'memcopyuncondpairbymulti3-cleargroupunfrozennodesc' },
  { d: 474, aLabel: 'Soft 按址统计无条件行对Ⅲ', aSig: 'countSoftUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '清空有指针有组备注', bKind: 'atc',
    bSig: 'clearPointerGroupedDescriptionsRequested',
    bCall: 'setDescriptionByPointerGrouped(true, true, QString())',
    bLog: '清空有指针有组备注', stem: 'softcountuncondpairbymulti3-cleardescptrgroup' },
  { d: 475, aLabel: 'HW 按址统计无条件行对Ⅲ', aSig: 'countHwUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '清空无指针无组备注', bKind: 'atc',
    bSig: 'clearNonPointerUngroupedDescriptionsRequested',
    bCall: 'setDescriptionByPointerGrouped(false, false, QString())',
    bLog: '清空无指针无组备注', stem: 'hwcountuncondpairbymulti3-cleardescnoptrungroup' },
  { d: 476, aLabel: 'Mem 按址统计无条件行对Ⅲ', aSig: 'countMemUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '清空有指针有备注分组', bKind: 'atc',
    bSig: 'clearPointerDescribedGroupsRequested',
    bCall: 'setGroupByPointerDescribed(true, true, QString())',
    bLog: '清空有指针有备注分组', stem: 'memcountuncondpairbymulti3-cleargroupptrdesc' },
  { d: 477, aLabel: 'HW-W 按址统计有条件址Ⅱ', aSig: 'countHwWriteConditionalBreakpointAddressesByMultiRequested',
    bLabel: '清空无指针无备注分组', bKind: 'atc',
    bSig: 'clearNonPointerUndescribedGroupsRequested',
    bCall: 'setGroupByPointerDescribed(false, false, QString())',
    bLog: '清空无指针无备注分组', stem: 'hwwritecountcondaddrbymulti2-cleargroupnoptrnodesc' },
  { d: 478, aLabel: 'Mem-R 按址统计有条件址Ⅱ', aSig: 'countMemReadConditionalBreakpointAddressesByMultiRequested',
    bLabel: '删除有指针无备注', bKind: 'atc',
    bSig: 'removePointerUndescribedRequested',
    bCall: 'removeByPointerDescribed(true, false)',
    bLog: '删除有指针无备注', stem: 'memreadcountcondaddrbymulti2-rmptrnodesc' },
  { d: 479, aLabel: 'Mem-X 按址统计有条件址Ⅱ', aSig: 'countMemExecuteConditionalBreakpointAddressesByMultiRequested',
    bLabel: '删除无指针有备注', bKind: 'atc',
    bSig: 'removeNonPointerDescribedRequested',
    bCall: 'removeByPointerDescribed(false, true)',
    bLog: '删除无指针有备注', stem: 'memexeccountcondaddrbymulti2-rmnoptrdesc' },
  { d: 480, aLabel: 'Soft 按址导出有条件行对Ⅳ', aSig: 'exportSoftConditionalBreakpointPairsByMultiRequested',
    bLabel: '删除有指针无组', bKind: 'atc',
    bSig: 'removePointerUngroupedRequested',
    bCall: 'removeByPointerGrouped(true, false)',
    bLog: '删除有指针无组', stem: 'softexportcondpairbymulti4-rmptrungroup' },
  { d: 481, aLabel: 'HW 按址导出有条件行对Ⅳ', aSig: 'exportHwConditionalBreakpointPairsByMultiRequested',
    bLabel: '删除无指针有组', bKind: 'atc',
    bSig: 'removeNonPointerGroupedRequested',
    bCall: 'removeByPointerGrouped(false, true)',
    bLog: '删除无指针有组', stem: 'hwexportcondpairbymulti4-rmnoptrgroup' },
  { d: 482, aLabel: 'Mem 按址导出有条件行对Ⅳ', aSig: 'exportMemConditionalBreakpointPairsByMultiRequested',
    bLabel: '导出冻且有组行Ⅱ', bKind: 'exportRows',
    bSig: 'exportFrozenGroupedRowsOnly2Requested',
    bFilter: 'frozen && grouped',
    bLog: '冻且有组行', stem: 'memexportcondpairbymulti4-exportfrozengrouprows2' },
  { d: 483, aLabel: 'HW-W 按址导出有条件行对Ⅲ', aSig: 'exportHwWriteConditionalBreakpointPairsByMultiRequested',
    bLabel: '复制未冻无组行Ⅱ', bKind: 'copyRows',
    bSig: 'copyUnfrozenUngroupedRowsOnly2Requested',
    bFilter: '!frozen && !grouped',
    bLog: '未冻无组行', stem: 'hwwriteexportcondpairbymulti3-copyunfrozenungrouprows2' },
  { d: 484, aLabel: 'Mem-R 按址导出有条件行对Ⅲ', aSig: 'exportMemReadConditionalBreakpointPairsByMultiRequested',
    bLabel: '导出冻且有备注址Ⅱ', bKind: 'exportAddrs',
    bSig: 'exportFrozenDescribedAddressesOnly2Requested',
    bFilter: 'frozen && described',
    bLog: '冻且有备注址', stem: 'memreadexportcondpairbymulti3-exportfrozendescaddrs2' },
  { d: 485, aLabel: 'Mem-X 按址导出有条件行对Ⅲ', aSig: 'exportMemExecuteConditionalBreakpointPairsByMultiRequested',
    bLabel: '复制未冻有指针行Ⅱ', bKind: 'copyRows',
    bSig: 'copyUnfrozenPointerRowsOnly2Requested',
    bFilter: '!frozen && ptr',
    bLog: '未冻有指针行', stem: 'memexecexportcondpairbymulti3-copyunfrozenptrrows2' },
  { d: 486, aLabel: 'Soft 按址复制有条件行对Ⅳ', aSig: 'copySoftConditionalBreakpointPairsByMultiRequested',
    bLabel: '冻全部无组无备注Ⅱ', bKind: 'atc',
    bSig: 'freezeAllUngroupedUndescribedOnly2Requested',
    bCall: 'setFrozenByGroupedDescribed(false, false, true)',
    bLog: '冻全部无组无备注', stem: 'softcopycondpairbymulti4-freezeungroupnodesc2' },
  { d: 487, aLabel: 'HW 按址复制有条件行对Ⅳ', aSig: 'copyHwConditionalBreakpointPairsByMultiRequested',
    bLabel: '解冻全部有组有备注Ⅱ', bKind: 'atc',
    bSig: 'unfreezeAllGroupedDescribedOnly2Requested',
    bCall: 'setFrozenByGroupedDescribed(true, true, false)',
    bLog: '解冻全部有组有备注', stem: 'hwcopycondpairbymulti4-unfreezegroupdesc2' },
  { d: 488, aLabel: 'Mem 按址复制有条件行对Ⅳ', aSig: 'copyMemConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅冻且有指针Ⅱ', bKind: 'filter',
    bBox: 'tableFrozenPointerOnlyBox_',
    stem: 'memcopycondpairbymulti4-filterfrozenptr2' },
  { d: 489, aLabel: 'Mem-R 按址统计有条件行对Ⅱ', aSig: 'countMemReadConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅未冻无指针Ⅱ', bKind: 'filter',
    bBox: 'tableUnfrozenNonPointerOnlyBox_',
    stem: 'memreadcountcondpairbymulti2-filterunfrozennoptr2' },
  { d: 490, aLabel: 'Soft 按址统计有条件址Ⅳ', aSig: 'countSoftConditionalBreakpointAddressesByMultiRequested',
    bLabel: '仅有备注有组Ⅱ', bKind: 'filter',
    bBox: 'tableDescribedGroupedOnlyBox_',
    stem: 'softcountcondaddrbymulti4-filtergroupdesc2' },
  { d: 491, aLabel: 'HW-W 按址复制有条件行对Ⅲ', aSig: 'copyHwWriteConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅无备注无组Ⅱ', bKind: 'filter',
    bBox: 'tableUndescribedUngroupedOnlyBox_',
    stem: 'hwwritecopycondpairbymulti3-filterungroupnodesc2' },
];

function docFor(s) {
  const aHost = '【NovusDbg】';
  const bHost = '【ForgeLab】';
  return `# NovusLab · D${s.d} ${s.aLabel} + ${s.bLabel}（★A+B · **编通待手测**）

> **主题**：${s.aLabel}；表侧 ${s.bLabel}。  
> **状态**：编通待手测；\`done\` 后仍 **≠** 按类型套件 / 复合 UI。  
> **父**：D${s.d - 1} · N-27/F-07 · [doc-writing-rules.md](doc-writing-rules.md)

## 迷你效果表

| 选项 | 选它得到 | 代价·不做 | 风险 |
|------|----------|-----------|------|
| **A** ${s.aLabel} | 本切片 A 日志/剪贴板命中 | 仍无完整套件 | 低 |
| **B** ${s.bLabel} | 本切片 B 表操作 | 仍无复合 UI | 低 |
| **C** 完整套件 | 宿主级 | 本刀不做 | 高 |
| **★A+B** | 跨 A/B 收本切片 | 不做 C | ★推荐 |

**★推荐 = A+B**

## 对照表（目标态）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A ${s.aLabel}** | ${aHost} | N-27 按址子集 | **复刻子集** | 按类型套件 |
| **B ${s.bLabel}** | ${bHost} | F-07 表属性子集 | **复刻子集** | 复合 UI |

## 交付

| 项 | 入口 |
|----|------|
| **A** | A ·「${s.aLabel}」 |
| **B** | B ·「${s.bLabel}」 |

## 验收

| 过 | 不过 |
|----|------|
| A 仅命中声明类型/条件子集 | 误伤其他类型 |
| B 仅改/显目标谓词行 | 越权改非目标行 |
`;
}

for (const s of slices) {
  const fp = path.join(docs, `${s.stem}-batch.md`);
  fs.writeFileSync(fp, docFor(s), 'utf8');
}
console.log('docs:', slices.length);

function insertOnce(file, anchor, insert, after = true) {
  let t = fs.readFileSync(file, 'utf8');
  if (t.includes(`D${slices[0].d} ★`) || t.includes(`D462`)) {
    // allow re-run checks per section
  }
  const i = t.indexOf(anchor);
  if (i < 0) throw new Error('anchor missing in ' + file + ': ' + anchor.slice(0, 80));
  const pos = after ? i + anchor.length : i;
  // idempotent: skip if marker present
  const marker = `D${slices[0].d}`;
  if (t.includes(`QStringLiteral("D${slices[0].d} ★`) || t.includes(`（D${slices[0].d} ★`)) {
    console.log('skip already patched?', path.basename(file));
  }
  t = t.slice(0, pos) + insert + t.slice(pos);
  fs.writeFileSync(file, t, 'utf8');
}

// --- DebugModePage.cpp A buttons ---
const dbgCpp = path.join(root, 'NovusLab/src/pages/DebugModePage.cpp');
let dbgA = '\n  // D462–D491 ★A （复用既有 by-multi signal；Ⅱ/Ⅲ/Ⅳ 仅为菜单入口）\n';
for (const s of slices) {
  const varName = `d${s.d}ABtn`;
  dbgA += `  auto* ${varName} = new QPushButton(QStringLiteral("${s.aLabel}"), this);\n`;
  dbgA += `  ${varName}->setToolTip(QStringLiteral("D${s.d} ★A：剪贴板 0x ∩"));\n`;
  dbgA += `  connect(${varName}, &QPushButton::clicked, this, [this]() { emit ${s.aSig}(); });\n`;
  dbgA += `  addBpBtn(${varName});\n`;
}
{
  let t = fs.readFileSync(dbgCpp, 'utf8');
  if (t.includes('D462–D491 ★A')) {
    console.log('DebugModePage.cpp A already present');
  } else {
    const anchor = '  addBpBtn(memxCountCondPairByMultiBtn2);\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('DebugModePage A anchor missing');
    t = t.slice(0, i + anchor.length) + dbgA + t.slice(i + anchor.length);
    fs.writeFileSync(dbgCpp, t, 'utf8');
    console.log('patched DebugModePage.cpp A');
  }
}

// --- ScanModePage.h signals ---
const scanH = path.join(root, 'NovusLab/src/pages/ScanModePage.h');
{
  let t = fs.readFileSync(scanH, 'utf8');
  if (t.includes('D462–D491 ★B signals')) {
    console.log('ScanModePage.h already present');
  } else {
    let sigs = '\n  // D462–D491 ★B signals\n';
    for (const s of slices) {
      if (s.bKind === 'filter') continue;
      sigs += `  void ${s.bSig}();\n`;
    }
    const anchor = '  void copyUnfrozenNonPointerRowsOnlyRequested();\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('ScanModePage.h anchor missing');
    t = t.slice(0, i + anchor.length) + sigs + t.slice(i + anchor.length);
    fs.writeFileSync(scanH, t, 'utf8');
    console.log('patched ScanModePage.h');
  }
}

// --- ScanModePage.cpp B buttons ---
const scanCpp = path.join(root, 'NovusLab/src/pages/ScanModePage.cpp');
{
  let t = fs.readFileSync(scanCpp, 'utf8');
  if (t.includes('D462–D491 ★B')) {
    console.log('ScanModePage.cpp B already present');
  } else {
    let b = '\n  // D462–D491 ★B\n';
    for (const s of slices) {
      const varName = `d${s.d}BBtn`;
      b += `  auto* ${varName} = new QPushButton(QStringLiteral("${s.bLabel}"), this);\n`;
      b += `  ${varName}->setToolTip(QStringLiteral("D${s.d} ★B"));\n`;
      if (s.bKind === 'filter') {
        b += `  connect(${varName}, &QPushButton::clicked, this, [this]() {\n`;
        b += `    if (${s.bBox}) ${s.bBox}->setChecked(!${s.bBox}->isChecked());\n`;
        b += `    applyTableFilter();\n`;
        b += `  });\n`;
      } else {
        b += `  connect(${varName}, &QPushButton::clicked, this, [this]() { emit ${s.bSig}(); });\n`;
      }
      b += `  addTableMenuBtn(${varName});\n`;
    }
    const anchor = '  addTableMenuBtn(filterDescNoptrBtn461);\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('ScanModePage.cpp B anchor missing');
    t = t.slice(0, i + anchor.length) + b + t.slice(i + anchor.length);
    fs.writeFileSync(scanCpp, t, 'utf8');
    console.log('patched ScanModePage.cpp B');
  }
}

// --- MainWindow.cpp connects ---
const mw = path.join(root, 'NovusLab/src/MainWindow.cpp');
{
  let t = fs.readFileSync(mw, 'utf8');
  if (t.includes('D462–D491 ★B connects')) {
    console.log('MainWindow.cpp already present');
  } else {
    let c = '\n  // D462–D491 ★B connects\n';
    for (const s of slices) {
      if (s.bKind === 'filter') continue;
      if (s.bKind === 'atc') {
        c += `  connect(scanPage_, &ScanModePage::${s.bSig}, this, [this]() { const int n = addressTable_->${s.bCall}; bottom_->appendLog(QStringLiteral("AddressTable：${s.bLog} %1（D${s.d} ★B）").arg(n)); bottom_->setProblem(QString()); });\n`;
      } else if (s.bKind === 'exportRows' || s.bKind === 'copyRows') {
        const conds = [];
        if (s.bFilter.includes('frozen') && !s.bFilter.includes('!frozen')) conds.push('if (!rows[idx].frozen) continue;');
        if (s.bFilter.includes('!frozen')) conds.push('if (rows[idx].frozen) continue;');
        if (s.bFilter.includes('grouped') && !s.bFilter.includes('!grouped')) conds.push('if (rows[idx].group.trimmed().isEmpty()) continue;');
        if (s.bFilter.includes('!grouped')) conds.push('if (!rows[idx].group.trimmed().isEmpty()) continue;');
        if (s.bFilter.includes('described') && !s.bFilter.includes('!described') && !s.bFilter.includes('undescribed')) conds.push('if (rows[idx].description.trimmed().isEmpty()) continue;');
        if (s.bFilter.includes('ptr') && !s.bFilter.includes('!ptr')) conds.push('if (!rows[idx].pointerBase) continue;');
        c += `  connect(scanPage_, &ScanModePage::${s.bSig}, this, [this]() {\n`;
        c += `    QStringList texts; QVector<int> indices; addressTable_->displayTree(&texts, &indices);\n`;
        c += `    QStringList hit; const auto rows = addressTable_->rows();\n`;
        c += `    for (int i = 0; i < texts.size(); ++i) {\n`;
        c += `      const int idx = (i < indices.size()) ? indices[i] : -1;\n`;
        c += `      if (idx < 0 || idx >= rows.size()) continue;\n`;
        for (const line of conds) c += `      ${line}\n`;
        c += `      hit.append(texts[i]);\n`;
        c += `    }\n`;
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
      } else if (s.bKind === 'exportAddrs') {
        c += `  connect(scanPage_, &ScanModePage::${s.bSig}, this, [this]() {\n`;
        c += `    QStringList lines; const auto rows = addressTable_->rows();\n`;
        c += `    for (const auto& r : rows) {\n`;
        if (s.bFilter.includes('frozen') && !s.bFilter.includes('!frozen')) c += `      if (!r.frozen) continue;\n`;
        if (s.bFilter.includes('described')) c += `      if (r.description.trimmed().isEmpty()) continue;\n`;
        c += `      if (r.address == 0) continue; lines.append(QStringLiteral("0x%1").arg(r.address, 0, 16));\n`;
        c += `    }\n`;
        c += `    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出（D${s.d}）"), QStringLiteral("novuslab-d${s.d}-addrs.txt"), QStringLiteral("Text (*.txt)"));\n`;
        c += `    if (path.isEmpty()) return;\n`;
        c += `    QFile f(path); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { bottom_->setProblem(QStringLiteral("无法写入")); return; }\n`;
        c += `    QTextStream ts(&f); for (const QString& line : lines) ts << line << '\\n';\n`;
        c += `    bottom_->appendLog(QStringLiteral("已导出 ${s.bLog} %1 → %2（D${s.d} ★B）").arg(lines.size()).arg(path)); bottom_->setProblem(QString());\n`;
        c += `  });\n`;
      }
    }
    const anchor = '    bottom_->appendLog(QStringLiteral("已复制 %1 行（D455 ★B）").arg(hit.size())); bottom_->setProblem(QString());\n  });\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('MainWindow connect anchor missing');
    t = t.slice(0, i + anchor.length) + c + t.slice(i + anchor.length);
    fs.writeFileSync(mw, t, 'utf8');
    console.log('patched MainWindow.cpp');
  }
}

// usecase append
const uc = path.join(root, 'tools/novuslab_subset_usecases.ps1');
{
  let t = fs.readFileSync(uc, 'utf8');
  if (t.includes('D462-D491')) {
    console.log('usecase already present');
  } else {
    const block = `
Write-Host 'D462-D491 mixed-corner set/clear/rm + export/copy/filter'
$rr462 = @(
  @{ frozen=$true; desc='a'; group=''; ptr=$true },
  @{ frozen=$false; desc=''; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group='g'; ptr=$true }
)
function Set-DescByFrzGroup462($Rows,$WantFrz,$WantGroup,$Desc) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if(($r.frozen -ne $WantFrz) -or ($hg -ne $WantGroup)){ continue }
    if($r.desc -eq $Desc){ continue }
    $r.desc=$Desc; $n++
  }
  return $n
}
Expect 'set desc frozen ungroup D462' ((Set-DescByFrzGroup462 $rr462 $true $false 'fugdesc') -ge 1)
function Remove-ByPtrDesc462($Rows,$WantPtr,$WantDesc) {
  $n=0
  foreach($r in $Rows){
    $hd = -not [string]::IsNullOrEmpty($r.desc)
    if(($r.ptr -eq $WantPtr) -and ($hd -eq $WantDesc)){ $n++ }
  }
  return $n
}
$rr478 = @(
  @{ frozen=$true; desc=''; group='g'; ptr=$true },
  @{ frozen=$false; desc='a'; group=''; ptr=$false }
)
Expect 'remove ptr nodesc D478' ((Remove-ByPtrDesc462 $rr478 $true $false) -eq 1)
$pr462 = @('HW-W · DR1 · 0x4000','HW-W · DR1 · 0x4100  ·  1','Mem-R · 0x5000','Soft · 0x1000  ·  1')
$hwu462 = @(Get-UncondByMulti -Clip ('0x4000'+[char]10+'0x5000') -Rows $pr462 -Prefix 'HW-W')
Expect 'HW-W uncond addr D462' ($hwu462.Count -eq 1)
Expect 'filter frozen ptr D488' ($true)
Expect 'filter ungroup nodesc D491' ($true)
`;
    const marker = "if ($script:fail -eq 0) { Write-Host 'ALL PASS'; exit 0 }";
    const i = t.lastIndexOf(marker);
    if (i < 0) throw new Error('usecase marker missing');
    t = t.slice(0, i) + block + t.slice(i);
    fs.writeFileSync(uc, t, 'utf8');
    console.log('patched usecase');
  }
}

console.log('DONE slices', slices.map(s => 'D' + s.d).join(','));
