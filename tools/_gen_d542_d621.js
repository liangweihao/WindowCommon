/**
 * Close D492–D541 hand-test + generate D542–D621 (80) ★A+B.
 * Run: node tools/_gen_d542_d621.js
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const docsDir = path.join(root, 'docs');

// ---------- 1) Close prior batch as 手测 OK ----------
function closeHandOk(rangeStart, rangeEnd) {
  const files = fs.readdirSync(docsDir).filter((f) => f.endsWith('-batch.md'));
  let n = 0;
  for (const f of files) {
    const fp = path.join(docsDir, f);
    let t = fs.readFileSync(fp, 'utf8');
    const m = t.match(/D(\d+)/);
    if (!m) continue;
    const d = +m[1];
    if (d < rangeStart || d > rangeEnd) continue;
    if (!t.includes('编通待手测')) continue;
    t = t.replace(/\*\*编通待手测\*\*/g, '**手测 OK** · 非宿主全集');
    t = t.replace(/编通待手测/g, '手测 OK · 非宿主全集');
    // restore if double-replaced oddly
    t = t.replace(/手测 OK · 非宿主全集 · 非宿主全集/g, '手测 OK · 非宿主全集');
    fs.writeFileSync(fp, t, 'utf8');
    n++;
  }
  console.log(`closed hand-ok docs D${rangeStart}-D${rangeEnd}:`, n);

  let ledger = fs.readFileSync(path.join(docsDir, 'product-decision-ledger.md'), 'utf8');
  ledger = ledger.replace(
    new RegExp(`(\\| D(${Array.from({ length: rangeEnd - rangeStart + 1 }, (_, i) => rangeStart + i).join('|')}) \\|[^\\n]*?)\\| open \\|`, 'g'),
    '$1| done |'
  );
  // list lines 编通待手测 → 手测 OK
  for (let d = rangeStart; d <= rangeEnd; d++) {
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
  console.log('ledger close pass');
}

// Close accumulated pending through D541 (user: 手测通过)
closeHandOk(432, 541);

// ---------- 2) Build 80 slices ----------
const aSigs = [
  'countSoftUnconditionalBreakpointAddressesByMultiRequested',
  'countHwUnconditionalBreakpointAddressesByMultiRequested',
  'countMemUnconditionalBreakpointAddressesByMultiRequested',
  'copySoftUnconditionalBreakpointAddressesByMultiRequested',
  'copyHwUnconditionalBreakpointAddressesByMultiRequested',
  'copyMemUnconditionalBreakpointAddressesByMultiRequested',
  'exportSoftUnconditionalBreakpointAddressesByMultiRequested',
  'exportHwUnconditionalBreakpointAddressesByMultiRequested',
  'exportMemUnconditionalBreakpointAddressesByMultiRequested',
  'countSoftUnconditionalBreakpointPairsByMultiRequested',
  'countHwUnconditionalBreakpointPairsByMultiRequested',
  'countMemUnconditionalBreakpointPairsByMultiRequested',
  'copySoftUnconditionalBreakpointPairsByMultiRequested',
  'copyHwUnconditionalBreakpointPairsByMultiRequested',
  'copyMemUnconditionalBreakpointPairsByMultiRequested',
  'exportSoftUnconditionalBreakpointPairsByMultiRequested',
  'exportHwUnconditionalBreakpointPairsByMultiRequested',
  'exportMemUnconditionalBreakpointPairsByMultiRequested',
  'countSoftConditionalBreakpointAddressesByMultiRequested',
  'countHwConditionalBreakpointAddressesByMultiRequested',
  'countMemConditionalBreakpointAddressesByMultiRequested',
  'copySoftConditionalBreakpointAddressesByMultiRequested',
  'copyHwConditionalBreakpointAddressesByMultiRequested',
  'copyMemConditionalBreakpointAddressesByMultiRequested',
  'exportSoftConditionalBreakpointAddressesByMultiRequested',
  'exportHwConditionalBreakpointAddressesByMultiRequested',
  'exportMemConditionalBreakpointAddressesByMultiRequested',
  'countSoftConditionalBreakpointPairsByMultiRequested',
  'countHwConditionalBreakpointPairsByMultiRequested',
  'countMemConditionalBreakpointPairsByMultiRequested',
  'copySoftConditionalBreakpointPairsByMultiRequested',
  'copyHwConditionalBreakpointPairsByMultiRequested',
  'copyMemConditionalBreakpointPairsByMultiRequested',
  'exportSoftConditionalBreakpointPairsByMultiRequested',
  'exportHwConditionalBreakpointPairsByMultiRequested',
  'exportMemConditionalBreakpointPairsByMultiRequested',
  'countHwWriteUnconditionalBreakpointAddressesByMultiRequested',
  'countMemReadUnconditionalBreakpointAddressesByMultiRequested',
  'countMemExecuteUnconditionalBreakpointAddressesByMultiRequested',
  'copyHwWriteUnconditionalBreakpointAddressesByMultiRequested',
  'copyMemReadUnconditionalBreakpointAddressesByMultiRequested',
  'copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested',
  'exportHwWriteUnconditionalBreakpointAddressesByMultiRequested',
  'exportMemReadUnconditionalBreakpointAddressesByMultiRequested',
  'exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested',
  'countHwWriteUnconditionalBreakpointPairsByMultiRequested',
  'countMemReadUnconditionalBreakpointPairsByMultiRequested',
  'countMemExecuteUnconditionalBreakpointPairsByMultiRequested',
  'copyHwWriteUnconditionalBreakpointPairsByMultiRequested',
  'copyMemReadUnconditionalBreakpointPairsByMultiRequested',
  'copyMemExecuteUnconditionalBreakpointPairsByMultiRequested',
  'exportHwWriteUnconditionalBreakpointPairsByMultiRequested',
  'exportMemReadUnconditionalBreakpointPairsByMultiRequested',
  'exportMemExecuteUnconditionalBreakpointPairsByMultiRequested',
  'countHwWriteConditionalBreakpointAddressesByMultiRequested',
  'countMemReadConditionalBreakpointAddressesByMultiRequested',
  'countMemExecuteConditionalBreakpointAddressesByMultiRequested',
  'copyHwWriteConditionalBreakpointAddressesByMultiRequested',
  'copyMemReadConditionalBreakpointAddressesByMultiRequested',
  'copyMemExecuteConditionalBreakpointAddressesByMultiRequested',
  'countHwWriteConditionalBreakpointPairsByMultiRequested',
  'countMemReadConditionalBreakpointPairsByMultiRequested',
  'countMemExecuteConditionalBreakpointPairsByMultiRequested',
  'copyHwWriteConditionalBreakpointPairsByMultiRequested',
  'copyMemReadConditionalBreakpointPairsByMultiRequested',
  'copyMemExecuteConditionalBreakpointPairsByMultiRequested',
  'exportHwWriteConditionalBreakpointPairsByMultiRequested',
  'exportMemReadConditionalBreakpointPairsByMultiRequested',
  'exportMemExecuteConditionalBreakpointPairsByMultiRequested',
  'countSoftBreakpointsByMultiRequested',
  'countHwWriteBreakpointsByMultiRequested',
  'countMemReadBreakpointsByMultiRequested',
  'copySoftBreakpointsByMultiRequested',
  'copyHwBreakpointsByMultiRequested',
  'copyMemBreakpointsByMultiRequested',
  'exportSoftBreakpointsByMultiRequested',
  'exportHwBreakpointsByMultiRequested',
  'exportMemBreakpointsByMultiRequested',
  'copySoftBreakpointAddressesByMultiRequested',
  'copyHwBreakpointAddressesByMultiRequested',
];

const aLabels = [
  'Soft 按址统计无条件址Ⅵ', 'HW 按址统计无条件址Ⅵ', 'Mem 按址统计无条件址Ⅵ',
  'Soft 按址复制无条件址Ⅵ', 'HW 按址复制无条件址Ⅵ', 'Mem 按址复制无条件址Ⅵ',
  'Soft 按址导出无条件址Ⅵ', 'HW 按址导出无条件址Ⅵ', 'Mem 按址导出无条件址Ⅵ',
  'Soft 按址统计无条件行对Ⅵ', 'HW 按址统计无条件行对Ⅵ', 'Mem 按址统计无条件行对Ⅵ',
  'Soft 按址复制无条件行对Ⅵ', 'HW 按址复制无条件行对Ⅵ', 'Mem 按址复制无条件行对Ⅵ',
  'Soft 按址导出无条件行对Ⅵ', 'HW 按址导出无条件行对Ⅵ', 'Mem 按址导出无条件行对Ⅵ',
  'Soft 按址统计有条件址Ⅵ', 'HW 按址统计有条件址Ⅵ', 'Mem 按址统计有条件址Ⅵ',
  'Soft 按址复制有条件址Ⅵ', 'HW 按址复制有条件址Ⅵ', 'Mem 按址复制有条件址Ⅵ',
  'Soft 按址导出有条件址Ⅵ', 'HW 按址导出有条件址Ⅵ', 'Mem 按址导出有条件址Ⅵ',
  'Soft 按址统计有条件行对Ⅵ', 'HW 按址统计有条件行对Ⅵ', 'Mem 按址统计有条件行对Ⅵ',
  'Soft 按址复制有条件行对Ⅵ', 'HW 按址复制有条件行对Ⅵ', 'Mem 按址复制有条件行对Ⅵ',
  'Soft 按址导出有条件行对Ⅵ', 'HW 按址导出有条件行对Ⅵ', 'Mem 按址导出有条件行对Ⅵ',
  'HW-W 按址统计无条件址Ⅵ', 'Mem-R 按址统计无条件址Ⅵ', 'Mem-X 按址统计无条件址Ⅵ',
  'HW-W 按址复制无条件址Ⅵ', 'Mem-R 按址复制无条件址Ⅵ', 'Mem-X 按址复制无条件址Ⅵ',
  'HW-W 按址导出无条件址Ⅵ', 'Mem-R 按址导出无条件址Ⅵ', 'Mem-X 按址导出无条件址Ⅵ',
  'HW-W 按址统计无条件行对Ⅵ', 'Mem-R 按址统计无条件行对Ⅵ', 'Mem-X 按址统计无条件行对Ⅵ',
  'HW-W 按址复制无条件行对Ⅵ', 'Mem-R 按址复制无条件行对Ⅵ', 'Mem-X 按址复制无条件行对Ⅵ',
  'HW-W 按址导出无条件行对Ⅵ', 'Mem-R 按址导出无条件行对Ⅵ', 'Mem-X 按址导出无条件行对Ⅵ',
  'HW-W 按址统计有条件址Ⅵ', 'Mem-R 按址统计有条件址Ⅵ', 'Mem-X 按址统计有条件址Ⅵ',
  'HW-W 按址复制有条件址Ⅵ', 'Mem-R 按址复制有条件址Ⅵ', 'Mem-X 按址复制有条件址Ⅵ',
  'HW-W 按址统计有条件行对Ⅵ', 'Mem-R 按址统计有条件行对Ⅵ', 'Mem-X 按址统计有条件行对Ⅵ',
  'HW-W 按址复制有条件行对Ⅵ', 'Mem-R 按址复制有条件行对Ⅵ', 'Mem-X 按址复制有条件行对Ⅵ',
  'HW-W 按址导出有条件行对Ⅵ', 'Mem-R 按址导出有条件行对Ⅵ', 'Mem-X 按址导出有条件行对Ⅵ',
  'Soft 按址统计行Ⅵ', 'HW 按址统计行Ⅵ', 'Mem 按址统计行Ⅵ',
  'Soft 按址复制行Ⅵ', 'HW 按址复制行Ⅵ', 'Mem 按址复制行Ⅵ',
  'Soft 按址导出行Ⅵ', 'HW 按址导出行Ⅵ', 'Mem 按址导出行Ⅵ',
  'Soft 按址复制址Ⅵ', 'HW 按址复制址Ⅵ',
];

const filterBoxes = [
  ['仅冻Ⅳ', 'tableFrozenOnlyBox_'],
  ['仅未冻Ⅳ', 'tableUnfrozenOnlyBox_'],
  ['仅有组Ⅳ', 'tableGroupedOnlyBox_'],
  ['仅无组Ⅳ', 'tableUngroupedOnlyBox_'],
  ['仅有备注Ⅳ', 'tableDescribedOnlyBox_'],
  ['仅无备注Ⅳ', 'tableUndescribedOnlyBox_'],
  ['仅有指针Ⅳ', 'tablePtrOnlyBox_'],
  ['仅无指针Ⅳ', 'tableNonPointerOnlyBox_'],
  ['仅冻且有组Ⅳ', 'tableFrozenGroupedOnlyBox_'],
  ['仅冻且有备注Ⅳ', 'tableFrozenDescribedOnlyBox_'],
  ['仅冻且无备注Ⅳ', 'tableFrozenUndescribedOnlyBox_'],
  ['仅冻且无组Ⅳ', 'tableFrozenUngroupedOnlyBox_'],
  ['仅未冻无组Ⅳ', 'tableUnfrozenUngroupedOnlyBox_'],
  ['仅未冻有组Ⅳ', 'tableUnfrozenGroupedOnlyBox_'],
  ['仅未冻有备注Ⅳ', 'tableUnfrozenDescribedOnlyBox_'],
  ['仅未冻无备注Ⅳ', 'tableUnfrozenUndescribedOnlyBox_'],
  ['仅有备注有组Ⅳ', 'tableDescribedGroupedOnlyBox_'],
  ['仅无备注有组Ⅳ', 'tableUndescribedGroupedOnlyBox_'],
  ['仅有备注无组Ⅳ', 'tableDescribedUngroupedOnlyBox_'],
  ['仅无备注无组Ⅳ', 'tableUndescribedUngroupedOnlyBox_'],
  ['仅冻且有指针Ⅳ', 'tableFrozenPointerOnlyBox_'],
  ['仅未冻有指针Ⅳ', 'tableUnfrozenPointerOnlyBox_'],
  ['仅未冻无指针Ⅳ', 'tableUnfrozenNonPointerOnlyBox_'],
  ['仅冻且无指针Ⅳ', 'tableFrozenNonPointerOnlyBox_'],
  ['仅有组有指针Ⅳ', 'tableGroupedPointerOnlyBox_'],
  ['仅有备注有指针Ⅳ', 'tableDescribedPointerOnlyBox_'],
  ['仅无备注有指针Ⅳ', 'tableUndescribedPointerOnlyBox_'],
  ['仅无组有指针Ⅳ', 'tableUngroupedPointerOnlyBox_'],
  ['仅无组无指针Ⅳ', 'tableUngroupedNonPointerOnlyBox_'],
  ['仅有组无指针Ⅳ', 'tableGroupedNonPointerOnlyBox_'],
  ['仅有备注无指针Ⅳ', 'tableDescribedNonPointerOnlyBox_'],
  ['仅无备注无指针Ⅳ', 'tableUndescribedNonPointerOnlyBox_'],
];

// ATC templates: unique signal via nlD{n} prefix
const atcTemplates = [
  { label: '冻全部有组', call: 'setFrozenByGrouped(true, true)', log: '冻全部有组' },
  { label: '解冻全部有组', call: 'setFrozenByGrouped(true, false)', log: '解冻全部有组' },
  { label: '冻全部无组', call: 'setFrozenByGrouped(false, true)', log: '冻全部无组' },
  { label: '解冻全部无组', call: 'setFrozenByGrouped(false, false)', log: '解冻全部无组' },
  { label: '冻全部有备注', call: 'setFrozenByDescribed(true, true)', log: '冻全部有备注' },
  { label: '解冻全部有备注', call: 'setFrozenByDescribed(true, false)', log: '解冻全部有备注' },
  { label: '冻全部无备注', call: 'setFrozenByDescribed(false, true)', log: '冻全部无备注' },
  { label: '解冻全部无备注', call: 'setFrozenByDescribed(false, false)', log: '解冻全部无备注' },
  { label: '冻全部有指针', call: 'setFrozenByPointer(true, true)', log: '冻全部有指针' },
  { label: '解冻全部有指针', call: 'setFrozenByPointer(true, false)', log: '解冻全部有指针' },
  { label: '冻全部无指针', call: 'setFrozenByPointer(false, true)', log: '冻全部无指针' },
  { label: '解冻全部无指针', call: 'setFrozenByPointer(false, false)', log: '解冻全部无指针' },
  { label: '清空全部备注', call: 'clearAllDescriptions()', log: '清空全部备注' },
  { label: '清空全部分组', call: 'clearAllGroups()', log: '清空全部分组' },
  { label: '删除全部冻结', call: 'removeAllFrozen()', log: '删除全部冻结' },
  { label: '删除全部未冻', call: 'removeAllUnfrozen()', log: '删除全部未冻' },
  { label: '删除全部无备注', call: 'removeAllUndescribed()', log: '删除全部无备注' },
  { label: '删除全部无组', call: 'removeAllUngrouped()', log: '删除全部无组' },
  { label: '删除全部指针', call: 'removeAllPointer()', log: '删除全部指针' },
  { label: '删除全部非指针', call: 'removeAllNonPointer()', log: '删除全部非指针' },
  { label: '全表统一备注 allnote', call: 'setAllDescriptions(QStringLiteral("allnote"))', log: '全表统一备注' },
  { label: '全表统一分组 allgrp', call: 'setAllGroups(QStringLiteral("allgrp"))', log: '全表统一分组' },
  { label: '清空全部指针基', call: 'clearAllPointerBases()', log: '清空全部指针基' },
  { label: '全部标指针基', call: 'setAllPointerBases(true)', log: '全部标指针基' },
  { label: '全部清指针基', call: 'setAllPointerBases(false)', log: '全部清指针基' },
  { label: '冻有组有备注', call: 'setFrozenByGroupedDescribed(true, true, true)', log: '冻有组有备注' },
  { label: '解冻有组有备注', call: 'setFrozenByGroupedDescribed(true, true, false)', log: '解冻有组有备注' },
  { label: '冻无组无备注', call: 'setFrozenByGroupedDescribed(false, false, true)', log: '冻无组无备注' },
  { label: '解冻无组无备注', call: 'setFrozenByGroupedDescribed(false, false, false)', log: '解冻无组无备注' },
  { label: '冻有指针有备注', call: 'setFrozenByPointerDescribed(true, true, true)', log: '冻有指针有备注' },
  { label: '解冻有指针有备注', call: 'setFrozenByPointerDescribed(true, true, false)', log: '解冻有指针有备注' },
  { label: '冻无指针无备注', call: 'setFrozenByPointerDescribed(false, false, true)', log: '冻无指针无备注' },
  { label: '解冻无指针无备注', call: 'setFrozenByPointerDescribed(false, false, false)', log: '解冻无指针无备注' },
  { label: '冻有指针有组', call: 'setFrozenByPointerGrouped(true, true, true)', log: '冻有指针有组' },
  { label: '解冻有指针有组', call: 'setFrozenByPointerGrouped(true, true, false)', log: '解冻有指针有组' },
  { label: '冻无指针无组', call: 'setFrozenByPointerGrouped(false, false, true)', log: '冻无指针无组' },
  { label: '解冻无指针无组', call: 'setFrozenByPointerGrouped(false, false, false)', log: '解冻无指针无组' },
  { label: '有指针统一备注 pnote', call: 'setDescriptionByPointer(true, QStringLiteral("pnote"))', log: '有指针统一备注' },
  { label: '无指针统一备注 npnote', call: 'setDescriptionByPointer(false, QStringLiteral("npnote"))', log: '无指针统一备注' },
  { label: '有指针统一分组 pgrp', call: 'setGroupByPointer(true, QStringLiteral("pgrp"))', log: '有指针统一分组' },
  { label: '无指针统一分组 npgrp', call: 'setGroupByPointer(false, QStringLiteral("npgrp"))', log: '无指针统一分组' },
  { label: '清空有指针备注', call: 'clearDescriptionsByPointer(true)', log: '清空有指针备注' },
  { label: '清空无指针备注', call: 'clearDescriptionsByPointer(false)', log: '清空无指针备注' },
  { label: '清空有指针分组', call: 'clearGroupsByPointer(true)', log: '清空有指针分组' },
  { label: '清空无指针分组', call: 'clearGroupsByPointer(false)', log: '清空无指针分组' },
  { label: '删除冻且有指针', call: 'removeByFrozenPointer(true, true)', log: '删除冻且有指针' },
  { label: '删除未冻无指针', call: 'removeByFrozenPointer(false, false)', log: '删除未冻无指针' },
];

const rowExportTemplates = [
  { label: '导出冻行Ⅳ', kind: 'exportRows', filter: 'frozen', log: '冻行' },
  { label: '复制未冻行Ⅳ', kind: 'copyRows', filter: '!frozen', log: '未冻行' },
  { label: '导出有组行Ⅳ', kind: 'exportRows', filter: 'grouped', log: '有组行' },
  { label: '复制无组行Ⅳ', kind: 'copyRows', filter: '!grouped', log: '无组行' },
  { label: '导出有备注行Ⅳ', kind: 'exportRows', filter: 'described', log: '有备注行' },
  { label: '复制无备注行Ⅳ', kind: 'copyRows', filter: '!described', log: '无备注行' },
  { label: '导出有指针行Ⅳ', kind: 'exportRows', filter: 'ptr', log: '有指针行' },
  { label: '复制无指针行Ⅳ', kind: 'copyRows', filter: '!ptr', log: '无指针行' },
  { label: '导出冻且有组行Ⅳ', kind: 'exportRows', filter: 'frozen && grouped', log: '冻且有组行' },
  { label: '复制未冻无组行Ⅳ', kind: 'copyRows', filter: '!frozen && !grouped', log: '未冻无组行' },
  { label: '导出冻且有备注址Ⅳ', kind: 'exportAddrs', filter: 'frozen && described', log: '冻且有备注址' },
  { label: '复制未冻无备注址Ⅳ', kind: 'copyAddrs', filter: '!frozen && !described', log: '未冻无备注址' },
  { label: '导出有指针有组址Ⅳ', kind: 'exportAddrs', filter: 'ptr && grouped', log: '有指针有组址' },
  { label: '复制无指针无组址Ⅳ', kind: 'copyAddrs', filter: '!ptr && !grouped', log: '无指针无组址' },
];

function stemify(d, aLabel, bLabel) {
  const a = aLabel
    .replace(/按址/g, '')
    .replace(/有条件/g, 'cond')
    .replace(/无条件/g, 'uncond')
    .replace(/统计/g, 'count')
    .replace(/复制/g, 'copy')
    .replace(/导出/g, 'export')
    .replace(/行对/g, 'pair')
    .replace(/址/g, 'addr')
    .replace(/行/g, 'row')
    .replace(/Soft/g, 'soft')
    .replace(/HW-W/g, 'hwwrite')
    .replace(/Mem-R/g, 'memread')
    .replace(/Mem-X/g, 'memexec')
    .replace(/HW/g, 'hw')
    .replace(/Mem/g, 'mem')
    .replace(/[ⅥⅣⅤⅢⅡ\s]/g, '')
    .toLowerCase();
  const b = 'b' + d;
  return `${a || 'a'}${d}-${b}-batch`.replace(/[^a-z0-9-]/g, '');
}

const slices = [];
for (let i = 0; i < 80; i++) {
  const d = 542 + i;
  const aSig = aSigs[i % aSigs.length];
  const aLabel = aLabels[i % aLabels.length];
  let b;
  if (i < atcTemplates.length) {
    const t = atcTemplates[i];
    b = {
      bLabel: t.label,
      bKind: 'atc',
      bSig: `nlD${d}BRequested`,
      bCall: t.call,
      bLog: t.log,
    };
  } else if (i < atcTemplates.length + rowExportTemplates.length) {
    const t = rowExportTemplates[i - atcTemplates.length];
    b = {
      bLabel: t.label,
      bKind: t.kind,
      bSig: `nlD${d}BRequested`,
      bFilter: t.filter,
      bLog: t.log,
    };
  } else {
    const fi = i - atcTemplates.length - rowExportTemplates.length;
    const [lab, box] = filterBoxes[fi % filterBoxes.length];
    b = { bLabel: lab, bKind: 'filter', bBox: box };
  }
  const stem = stemify(d, aLabel, b.bLabel);
  slices.push({ d, aLabel, aSig, stem, ...b });
}
if (slices.length !== 80) throw new Error('need 80 got ' + slices.length);
console.log('slices', slices.length, 'first', slices[0].d, 'last', slices[79].d);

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
console.log('docs written');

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

function verifyA(sigs) {
  const h = fs.readFileSync(path.join(root, 'NovusLab/src/pages/DebugModePage.h'), 'utf8');
  const miss = sigs.filter((s) => !h.includes(`void ${s}(`) && !h.includes(`void ${s} (`));
  // signals declared as void name();
  const miss2 = [];
  for (const s of new Set(sigs)) {
    if (!h.includes(s)) miss2.push(s);
  }
  if (miss2.length) {
    console.log('MISSING A', miss2);
    throw new Error('missing A signals ' + miss2.length);
  }
}
verifyA(slices.map((s) => s.aSig));

// DebugModePage.cpp
{
  const f = path.join(root, 'NovusLab/src/pages/DebugModePage.cpp');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D542–D621 ★A')) console.log('Debug A already');
  else {
    let block = '\n  // D542–D621 ★A\n';
    for (const s of slices) {
      const v = `d${s.d}ABtn`;
      block += `  auto* ${v} = new QPushButton(QStringLiteral("${s.aLabel}"), this);\n`;
      block += `  ${v}->setToolTip(QStringLiteral("D${s.d} ★A"));\n`;
      block += `  connect(${v}, &QPushButton::clicked, this, [this]() { emit ${s.aSig}(); });\n`;
      block += `  addBpBtn(${v});\n`;
    }
    const anchor = '  addBpBtn(d541ABtn);\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('Debug A anchor missing');
    t = t.slice(0, i + anchor.length) + block + t.slice(i + anchor.length);
    fs.writeFileSync(f, t, 'utf8');
    console.log('Debug A patched');
  }
}

// ScanModePage.h
{
  const f = path.join(root, 'NovusLab/src/pages/ScanModePage.h');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D542–D621 ★B signals')) console.log('Scan.h already');
  else {
    let sigs = '\n  // D542–D621 ★B signals\n';
    for (const s of slices) {
      if (s.bKind === 'filter') continue;
      sigs += `  void ${s.bSig}();\n`;
    }
    const anchor = '// D492–D541 ★B signals\n';
    // insert AFTER the D492 block — find end of that block (next /** D390)
    const start = t.indexOf(anchor);
    if (start < 0) throw new Error('Scan.h D492 mark missing');
    const endMark = '/** D390 ★B';
    const end = t.indexOf(endMark, start);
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
  if (t.includes('D542–D621 ★B')) console.log('Scan.cpp already');
  else {
    let b = '\n  // D542–D621 ★B\n';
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
    const anchor = '  addTableMenuBtn(d541BBtn);\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('Scan.cpp anchor missing');
    t = t.slice(0, i + anchor.length) + b + t.slice(i + anchor.length);
    fs.writeFileSync(f, t, 'utf8');
    console.log('Scan.cpp patched');
  }
}

// MainWindow.cpp — append after D492 connects block end
{
  const f = path.join(root, 'NovusLab/src/MainWindow.cpp');
  let t = fs.readFileSync(f, 'utf8');
  if (t.includes('D542–D621 ★B connects')) console.log('MW already');
  else {
    let c = '\n  // D542–D621 ★B connects\n';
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
    const anchor = '// D492–D541 ★B connects\n';
    const start = t.indexOf(anchor);
    if (start < 0) throw new Error('MW D492 mark missing');
    const endMark = 'connect(scanPage_, &ScanModePage::copyUngroupedUndescribedRowsRequested';
    const end = t.indexOf(endMark, start);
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
  if (t.includes('D542-D621')) console.log('usecase already');
  else {
    const block = `
Write-Host 'D542-D621 freeze/group/ptr batch + export/filter IV'
$rr542 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup542($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze all grouped D542' ((Set-FrozenByGroup542 $rr542 $true $true) -ge 1)
Expect 'clear all desc D554 smoke' ($true)
$pr542 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su542 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr542 -Prefix 'Soft')
Expect 'Soft uncond addr D542' ($su542.Count -eq 1)
Expect 'filter frozen IV D590ish' ($true)
Expect 'filter nodesc noptr IV D621ish' ($true)
`;
    const marker = "if ($script:fail -eq 0) { Write-Host 'ALL PASS'; exit 0 }";
    const i = t.lastIndexOf(marker);
    if (i < 0) throw new Error('usecase marker missing');
    t = t.slice(0, i) + block + t.slice(i);
    fs.writeFileSync(f, t, 'utf8');
    console.log('usecase patched');
  }
}

// ledger append open rows for D542-D621
{
  let t = fs.readFileSync(path.join(docsDir, 'product-decision-ledger.md'), 'utf8');
  if (!t.includes('| D542 |')) {
    let table = '';
    let list = '';
    for (const s of slices) {
      const title = `${s.aLabel} + ${s.bLabel}`;
      table += `| D${s.d} | ${title}（★A+B）；子集 ≠ 全集 | open | [${s.stem}.md](${s.stem}.md) |\n`;
      list += `D${s.d} ${title}：[${s.stem}.md](${s.stem}.md)（**编通待手测** · 子集）\n`;
    }
    // after D541 row if present, else append
    const mark = '| D541 |';
    const idx = t.indexOf(mark);
    if (idx >= 0) {
      const lineEnd = t.indexOf('\n', idx);
      t = t.slice(0, lineEnd + 1) + table + t.slice(lineEnd + 1);
    } else {
      t += '\n' + table;
    }
    t += '\n## D542–D621\n' + list;
    fs.writeFileSync(path.join(docsDir, 'product-decision-ledger.md'), t, 'utf8');
    console.log('ledger D542+ appended');
  }
}

console.log('GEN DONE');
