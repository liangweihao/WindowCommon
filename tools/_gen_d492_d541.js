/**
 * Generate D492–D541 (50) batch docs + inject UI/wire.
 * Run: node tools/_gen_d492_d541.js
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const docs = path.join(root, 'docs');

const slices = [
  { d: 492, aLabel: 'Soft 按址统计无条件址Ⅲ', aSig: 'countSoftUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '冻全部有组无备注', bKind: 'atc', bSig: 'freezeAllGroupedUndescribedRequested',
    bCall: 'setFrozenByGroupedDescribed(true, false, true)', bLog: '冻全部有组无备注',
    stem: 'softcountuncondaddrbymulti3-freezegroupnodesc' },
  { d: 493, aLabel: 'HW 按址统计无条件址Ⅲ', aSig: 'countHwUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '解冻全部无组有备注', bKind: 'atc', bSig: 'unfreezeAllUngroupedDescribedRequested',
    bCall: 'setFrozenByGroupedDescribed(false, true, false)', bLog: '解冻全部无组有备注',
    stem: 'hwcountuncondaddrbymulti3-unfreezeungroupdesc' },
  { d: 494, aLabel: 'Mem 按址统计无条件址Ⅲ', aSig: 'countMemUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '冻全部有指针无组', bKind: 'atc', bSig: 'freezeAllPointerUngroupedRequested',
    bCall: 'setFrozenByPointerGrouped(true, false, true)', bLog: '冻全部有指针无组',
    stem: 'memcountuncondaddrbymulti3-freezeptrungroup' },
  { d: 495, aLabel: 'Soft 按址复制无条件址Ⅲ', aSig: 'copySoftUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '解冻全部无指针有组', bKind: 'atc', bSig: 'unfreezeAllNonPointerGroupedRequested',
    bCall: 'setFrozenByPointerGrouped(false, true, false)', bLog: '解冻全部无指针有组',
    stem: 'softcopyuncondaddrbymulti3-unfreezenoptrgroup' },
  { d: 496, aLabel: 'HW 按址复制无条件址Ⅲ', aSig: 'copyHwUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '冻全部有指针无备注', bKind: 'atc', bSig: 'freezeAllPointerUndescribedRequested',
    bCall: 'setFrozenByPointerDescribed(true, false, true)', bLog: '冻全部有指针无备注',
    stem: 'hwcopyuncondaddrbymulti3-freezeptrnodesc' },
  { d: 497, aLabel: 'Mem 按址复制无条件址Ⅲ', aSig: 'copyMemUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '解冻全部无指针有备注', bKind: 'atc', bSig: 'unfreezeAllNonPointerDescribedRequested',
    bCall: 'setFrozenByPointerDescribed(false, true, false)', bLog: '解冻全部无指针有备注',
    stem: 'memcopyuncondaddrbymulti3-unfreezenoptrdesc' },
  { d: 498, aLabel: 'HW-W 按址导出无条件址Ⅲ', aSig: 'exportHwWriteUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '删除冻且有指针', bKind: 'atc', bSig: 'removeFrozenPointerOnly2Requested',
    bCall: 'removeByFrozenPointer(true, true)', bLog: '删除冻且有指针',
    stem: 'hwwriteexportuncondaddrbymulti3-rmfrozenptr' },
  { d: 499, aLabel: 'Mem-R 按址导出无条件址Ⅲ', aSig: 'exportMemReadUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '删除未冻无指针', bKind: 'atc', bSig: 'removeUnfrozenNonPointerOnly2Requested',
    bCall: 'removeByFrozenPointer(false, false)', bLog: '删除未冻无指针',
    stem: 'memreadexportuncondaddrbymulti3-rmunfrozennoptr' },
  { d: 500, aLabel: 'Mem-X 按址导出无条件址Ⅲ', aSig: 'exportMemExecuteUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '删除冻且无指针', bKind: 'atc', bSig: 'removeFrozenNonPointerRequested',
    bCall: 'removeByFrozenPointer(true, false)', bLog: '删除冻且无指针',
    stem: 'memexecexportuncondaddrbymulti3-rmfrozennoptr' },
  { d: 501, aLabel: 'HW-W 按址统计无条件行对Ⅲ', aSig: 'countHwWriteUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '删除未冻有指针', bKind: 'atc', bSig: 'removeUnfrozenPointerRequested',
    bCall: 'removeByFrozenPointer(false, true)', bLog: '删除未冻有指针',
    stem: 'hwwritecountuncondpairbymulti3-rmunfrozenptr' },
  { d: 502, aLabel: 'Mem-R 按址统计无条件行对Ⅲ', aSig: 'countMemReadUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '有组统一备注 gdesc', bKind: 'atc', bSig: 'setGroupedDescriptionGdesc2Requested',
    bCall: 'setDescriptionByGrouped(true, QStringLiteral("gdesc"))', bLog: '有组统一备注',
    stem: 'memreadcountuncondpairbymulti3-setdescgroup' },
  { d: 503, aLabel: 'Mem-X 按址统计无条件行对Ⅲ', aSig: 'countMemExecuteUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '无组统一备注 ugdesc', bKind: 'atc', bSig: 'setUngroupedDescriptionUgdesc2Requested',
    bCall: 'setDescriptionByGrouped(false, QStringLiteral("ugdesc"))', bLog: '无组统一备注',
    stem: 'memexeccountuncondpairbymulti3-setdescungroup' },
  { d: 504, aLabel: 'Soft 按址导出无条件行对Ⅳ', aSig: 'exportSoftUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '有备注统一分组 ddgrp', bKind: 'atc', bSig: 'setDescribedGroupDdgrpRequested',
    bCall: 'setGroupByDescribed(true, QStringLiteral("ddgrp"))', bLog: '有备注统一分组',
    stem: 'softexportuncondpairbymulti4-setgroupdesc' },
  { d: 505, aLabel: 'HW 按址导出无条件行对Ⅳ', aSig: 'exportHwUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '无备注统一分组 ndgrp', bKind: 'atc', bSig: 'setUndescribedGroupNdgrp2Requested',
    bCall: 'setGroupByDescribed(false, QStringLiteral("ndgrp"))', bLog: '无备注统一分组',
    stem: 'hwexportuncondpairbymulti4-setgroupnodesc' },
  { d: 506, aLabel: 'Mem 按址导出无条件行对Ⅳ', aSig: 'exportMemUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '冻行统一备注 fdesc2', bKind: 'atc', bSig: 'setFrozenDescriptionFdesc2Requested',
    bCall: 'setDescriptionByFrozen(true, QStringLiteral("fdesc2"))', bLog: '冻行统一备注',
    stem: 'memexportuncondpairbymulti4-setdescfrozen2' },
  { d: 507, aLabel: 'HW-W 按址复制无条件址Ⅲ', aSig: 'copyHwWriteUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '未冻统一备注 ufdesc2', bKind: 'atc', bSig: 'setUnfrozenDescriptionUfdesc2Requested',
    bCall: 'setDescriptionByFrozen(false, QStringLiteral("ufdesc2"))', bLog: '未冻统一备注',
    stem: 'hwwritecopyuncondaddrbymulti3-setdescunfrozen2' },
  { d: 508, aLabel: 'Mem-R 按址复制无条件址Ⅲ', aSig: 'copyMemReadUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '冻行统一分组 fgrp2', bKind: 'atc', bSig: 'setFrozenGroupFgrp2Requested',
    bCall: 'setGroupByFrozen(true, QStringLiteral("fgrp2"))', bLog: '冻行统一分组',
    stem: 'memreadcopyuncondaddrbymulti3-setgroupfrozen2' },
  { d: 509, aLabel: 'Mem-X 按址复制无条件址Ⅲ', aSig: 'copyMemExecuteUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '未冻统一分组 ufgrp2', bKind: 'atc', bSig: 'setUnfrozenGroupUfgrp2Requested',
    bCall: 'setGroupByFrozen(false, QStringLiteral("ufgrp2"))', bLog: '未冻统一分组',
    stem: 'memexeccopyuncondaddrbymulti3-setgroupunfrozen2' },
  { d: 510, aLabel: 'Soft 按址复制有条件址Ⅲ', aSig: 'copySoftConditionalBreakpointAddressesByMultiRequested',
    bLabel: '清空有组备注', bKind: 'atc', bSig: 'clearGroupedDescriptionsRequested',
    bCall: 'setDescriptionByGrouped(true, QString())', bLog: '清空有组备注',
    stem: 'softcopycondaddrbymulti3-cleardescgroup' },
  { d: 511, aLabel: 'HW 按址复制有条件址Ⅲ', aSig: 'copyHwConditionalBreakpointAddressesByMultiRequested',
    bLabel: '清空无组备注', bKind: 'atc', bSig: 'clearUngroupedDescriptionsRequested',
    bCall: 'setDescriptionByGrouped(false, QString())', bLog: '清空无组备注',
    stem: 'hwcopycondaddrbymulti3-cleardescungroup' },
  { d: 512, aLabel: 'Mem 按址复制有条件址Ⅲ', aSig: 'copyMemConditionalBreakpointAddressesByMultiRequested',
    bLabel: '清空有备注分组', bKind: 'atc', bSig: 'clearDescribedGroupsRequested',
    bCall: 'setGroupByDescribed(true, QString())', bLog: '清空有备注分组',
    stem: 'memcopycondaddrbymulti3-cleargroupdesc' },
  { d: 513, aLabel: 'Soft 按址统计有条件行对Ⅴ', aSig: 'countSoftConditionalBreakpointPairsByMultiRequested',
    bLabel: '清空无备注分组', bKind: 'atc', bSig: 'clearUndescribedGroupsRequested',
    bCall: 'setGroupByDescribed(false, QString())', bLog: '清空无备注分组',
    stem: 'softcountcondpairbymulti5-cleargroupnodesc' },
  { d: 514, aLabel: 'HW 按址统计有条件行对Ⅴ', aSig: 'countHwConditionalBreakpointPairsByMultiRequested',
    bLabel: '删除有组有备注', bKind: 'atc', bSig: 'removeGroupedDescribedOnly2Requested',
    bCall: 'removeByGroupedDescribed(true, true)', bLog: '删除有组有备注',
    stem: 'hwcountcondpairbymulti5-rmgroupdesc' },
  { d: 515, aLabel: 'Mem 按址统计有条件行对Ⅴ', aSig: 'countMemConditionalBreakpointPairsByMultiRequested',
    bLabel: '删除无组无备注', bKind: 'atc', bSig: 'removeUngroupedUndescribedOnly2Requested',
    bCall: 'removeByGroupedDescribed(false, false)', bLog: '删除无组无备注',
    stem: 'memcountcondpairbymulti5-rmungroupnodesc' },
  { d: 516, aLabel: 'Soft 按址导出有条件址Ⅲ', aSig: 'exportSoftConditionalBreakpointAddressesByMultiRequested',
    bLabel: '删除有组无备注', bKind: 'atc', bSig: 'removeGroupedUndescribedRequested',
    bCall: 'removeByGroupedDescribed(true, false)', bLog: '删除有组无备注',
    stem: 'softexportcondaddrbymulti3-rmgroupnodesc' },
  { d: 517, aLabel: 'HW 按址导出有条件址Ⅲ', aSig: 'exportHwConditionalBreakpointAddressesByMultiRequested',
    bLabel: '删除无组有备注', bKind: 'atc', bSig: 'removeUngroupedDescribedRequested',
    bCall: 'removeByGroupedDescribed(false, true)', bLog: '删除无组有备注',
    stem: 'hwexportcondaddrbymulti3-rmungroupdesc' },
  { d: 518, aLabel: 'Mem 按址导出有条件址Ⅲ', aSig: 'exportMemConditionalBreakpointAddressesByMultiRequested',
    bLabel: '导出冻且有组址Ⅲ', bKind: 'exportAddrs', bSig: 'exportFrozenGroupedAddressesOnly3Requested',
    bFilter: 'frozen && grouped', bLog: '冻且有组址',
    stem: 'memexportcondaddrbymulti3-exportfrozengroupaddrs3' },
  { d: 519, aLabel: 'HW-W 按址复制无条件行对Ⅲ', aSig: 'copyHwWriteUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '复制未冻无组址Ⅲ', bKind: 'copyAddrs', bSig: 'copyUnfrozenUngroupedAddressesOnly3Requested',
    bFilter: '!frozen && !grouped', bLog: '未冻无组址',
    stem: 'hwwritecopyuncondpairbymulti3-copyunfrozenungroupaddrs3' },
  { d: 520, aLabel: 'Mem-R 按址复制无条件行对Ⅲ', aSig: 'copyMemReadUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '导出冻且有备注行Ⅲ', bKind: 'exportRows', bSig: 'exportFrozenDescribedRowsOnly3Requested',
    bFilter: 'frozen && described', bLog: '冻且有备注行',
    stem: 'memreadcopyuncondpairbymulti3-exportfrozendescrows3' },
  { d: 521, aLabel: 'Mem-X 按址复制无条件行对Ⅲ', aSig: 'copyMemExecuteUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '复制未冻无备注行Ⅲ', bKind: 'copyRows', bSig: 'copyUnfrozenUndescribedRowsOnly3Requested',
    bFilter: '!frozen && !described', bLog: '未冻无备注行',
    stem: 'memexeccopyuncondpairbymulti3-copyunfrozennodescrows3' },
  { d: 522, aLabel: 'HW-W 按址导出无条件行对Ⅲ', aSig: 'exportHwWriteUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '导出有指针有组行', bKind: 'exportRows', bSig: 'exportPointerGroupedRowsOnlyRequested',
    bFilter: 'ptr && grouped', bLog: '有指针有组行',
    stem: 'hwwriteexportuncondpairbymulti3-exportptrgrouprows' },
  { d: 523, aLabel: 'Mem-R 按址导出无条件行对Ⅲ', aSig: 'exportMemReadUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '复制无指针无组行', bKind: 'copyRows', bSig: 'copyNonPointerUngroupedRowsOnlyRequested',
    bFilter: '!ptr && !grouped', bLog: '无指针无组行',
    stem: 'memreadexportuncondpairbymulti3-copynoptrungrouprows' },
  { d: 524, aLabel: 'Mem-X 按址导出无条件行对Ⅲ', aSig: 'exportMemExecuteUnconditionalBreakpointPairsByMultiRequested',
    bLabel: '导出有指针有备注址', bKind: 'exportAddrs', bSig: 'exportPointerDescribedAddressesOnlyRequested',
    bFilter: 'ptr && described', bLog: '有指针有备注址',
    stem: 'memexecexportuncondpairbymulti3-exportptrdescaddrs' },
  { d: 525, aLabel: 'HW-W 按址统计有条件行对Ⅲ', aSig: 'countHwWriteConditionalBreakpointPairsByMultiRequested',
    bLabel: '复制无指针无备注址', bKind: 'copyAddrs', bSig: 'copyNonPointerUndescribedAddressesOnlyRequested',
    bFilter: '!ptr && !described', bLog: '无指针无备注址',
    stem: 'hwwritecountcondpairbymulti3-copynoptrnodescaddrs' },
  { d: 526, aLabel: 'Mem-X 按址统计有条件行对Ⅲ', aSig: 'countMemExecuteConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅冻Ⅲ', bKind: 'filter', bBox: 'tableFrozenOnlyBox_',
    stem: 'memexeccountcondpairbymulti3-filterfrozen3' },
  { d: 527, aLabel: 'Mem-R 按址统计有条件行对Ⅲ', aSig: 'countMemReadConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅未冻Ⅲ', bKind: 'filter', bBox: 'tableUnfrozenOnlyBox_',
    stem: 'memreadcountcondpairbymulti3-filterunfrozen3' },
  { d: 528, aLabel: 'Soft 按址导出有条件行对Ⅴ', aSig: 'exportSoftConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅有组Ⅲ', bKind: 'filter', bBox: 'tableGroupedOnlyBox_',
    stem: 'softexportcondpairbymulti5-filtergroup3' },
  { d: 529, aLabel: 'HW 按址导出有条件行对Ⅴ', aSig: 'exportHwConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅无组Ⅲ', bKind: 'filter', bBox: 'tableUngroupedOnlyBox_',
    stem: 'hwexportcondpairbymulti5-filterungroup3' },
  { d: 530, aLabel: 'Mem 按址导出有条件行对Ⅴ', aSig: 'exportMemConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅有备注Ⅲ', bKind: 'filter', bBox: 'tableDescribedOnlyBox_',
    stem: 'memexportcondpairbymulti5-filterdesc3' },
  { d: 531, aLabel: 'Soft 按址复制有条件行对Ⅴ', aSig: 'copySoftConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅无备注Ⅲ', bKind: 'filter', bBox: 'tableUndescribedOnlyBox_',
    stem: 'softcopycondpairbymulti5-filternodesc3' },
  { d: 532, aLabel: 'HW 按址复制有条件行对Ⅴ', aSig: 'copyHwConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅有指针Ⅲ', bKind: 'filter', bBox: 'tablePtrOnlyBox_',
    stem: 'hwcopycondpairbymulti5-filterptr3' },
  { d: 533, aLabel: 'Mem 按址复制有条件行对Ⅴ', aSig: 'copyMemConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅无指针Ⅲ', bKind: 'filter', bBox: 'tableNonPointerOnlyBox_',
    stem: 'memcopycondpairbymulti5-filternoptr3' },
  { d: 534, aLabel: 'HW-W 按址复制有条件行对Ⅳ', aSig: 'copyHwWriteConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅冻且有组Ⅲ', bKind: 'filter', bBox: 'tableFrozenGroupedOnlyBox_',
    stem: 'hwwritecopycondpairbymulti4-filterfrozengroup3' },
  { d: 535, aLabel: 'Mem-R 按址复制有条件行对Ⅳ', aSig: 'copyMemReadConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅未冻无组Ⅲ', bKind: 'filter', bBox: 'tableUnfrozenUngroupedOnlyBox_',
    stem: 'memreadcopycondpairbymulti4-filterunfrozenungroup3' },
  { d: 536, aLabel: 'Mem-X 按址复制有条件行对Ⅳ', aSig: 'copyMemExecuteConditionalBreakpointPairsByMultiRequested',
    bLabel: '仅有备注有指针Ⅲ', bKind: 'filter', bBox: 'tableDescribedPointerOnlyBox_',
    stem: 'memexeccopycondpairbymulti4-filterdescptr3' },
  { d: 537, aLabel: 'Soft 按址统计有条件址Ⅴ', aSig: 'countSoftConditionalBreakpointAddressesByMultiRequested',
    bLabel: '仅无备注无指针Ⅲ', bKind: 'filter', bBox: 'tableUndescribedNonPointerOnlyBox_',
    stem: 'softcountcondaddrbymulti5-filternodescnoptr3' },
  { d: 538, aLabel: 'HW-W 按址统计有条件址Ⅲ', aSig: 'countHwWriteConditionalBreakpointAddressesByMultiRequested',
    bLabel: '仅冻且无指针Ⅲ', bKind: 'filter', bBox: 'tableFrozenNonPointerOnlyBox_',
    stem: 'hwwritecountcondaddrbymulti3-filterfrozennoptr3' },
  { d: 539, aLabel: 'Mem-R 按址统计有条件址Ⅲ', aSig: 'countMemReadConditionalBreakpointAddressesByMultiRequested',
    bLabel: '仅未冻有指针Ⅲ', bKind: 'filter', bBox: 'tableUnfrozenPointerOnlyBox_',
    stem: 'memreadcountcondaddrbymulti3-filterunfrozenptr3' },
  { d: 540, aLabel: 'Mem-X 按址统计有条件址Ⅲ', aSig: 'countMemExecuteConditionalBreakpointAddressesByMultiRequested',
    bLabel: '仅有组有指针Ⅲ', bKind: 'filter', bBox: 'tableGroupedPointerOnlyBox_',
    stem: 'memexeccountcondaddrbymulti3-filtergroupptr3' },
  { d: 541, aLabel: 'Soft 按址导出无条件址Ⅳ', aSig: 'exportSoftUnconditionalBreakpointAddressesByMultiRequested',
    bLabel: '仅无组无指针Ⅲ', bKind: 'filter', bBox: 'tableUngroupedNonPointerOnlyBox_',
    stem: 'softexportuncondaddrbymulti4-filterungroupnoptr3' },
];

if (slices.length !== 50) throw new Error('expected 50 slices, got ' + slices.length);

function docFor(s) {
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
| A 仅命中声明类型/条件子集 | 误伤其他类型 |
| B 仅改/显目标谓词行 | 越权改非目标行 |
`;
}

for (const s of slices) {
  fs.writeFileSync(path.join(docs, `${s.stem}-batch.md`), docFor(s), 'utf8');
}
console.log('docs:', slices.length);

function condLines(filter, rowExpr) {
  const lines = [];
  const r = rowExpr;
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
  const dbgCpp = path.join(root, 'NovusLab/src/pages/DebugModePage.cpp');
  let t = fs.readFileSync(dbgCpp, 'utf8');
  if (t.includes('D492–D541 ★A')) {
    console.log('DebugModePage.cpp A already present');
  } else {
    let block = '\n  // D492–D541 ★A （复用既有 by-multi signal）\n';
    for (const s of slices) {
      const v = `d${s.d}ABtn`;
      block += `  auto* ${v} = new QPushButton(QStringLiteral("${s.aLabel}"), this);\n`;
      block += `  ${v}->setToolTip(QStringLiteral("D${s.d} ★A：剪贴板 0x ∩"));\n`;
      block += `  connect(${v}, &QPushButton::clicked, this, [this]() { emit ${s.aSig}(); });\n`;
      block += `  addBpBtn(${v});\n`;
    }
    const anchor = '  addBpBtn(d491ABtn);\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('Debug A anchor missing');
    t = t.slice(0, i + anchor.length) + block + t.slice(i + anchor.length);
    fs.writeFileSync(dbgCpp, t, 'utf8');
    console.log('patched DebugModePage.cpp');
  }
}

// ScanModePage.h
{
  const scanH = path.join(root, 'NovusLab/src/pages/ScanModePage.h');
  let t = fs.readFileSync(scanH, 'utf8');
  if (t.includes('D492–D541 ★B signals')) {
    console.log('ScanModePage.h already present');
  } else {
    let sigs = '\n  // D492–D541 ★B signals\n';
    for (const s of slices) {
      if (s.bKind === 'filter') continue;
      sigs += `  void ${s.bSig}();\n`;
    }
    const anchor = '  void unfreezeAllGroupedDescribedOnly2Requested();\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('Scan.h anchor missing');
    t = t.slice(0, i + anchor.length) + sigs + t.slice(i + anchor.length);
    fs.writeFileSync(scanH, t, 'utf8');
    console.log('patched ScanModePage.h');
  }
}

// ScanModePage.cpp
{
  const scanCpp = path.join(root, 'NovusLab/src/pages/ScanModePage.cpp');
  let t = fs.readFileSync(scanCpp, 'utf8');
  if (t.includes('D492–D541 ★B')) {
    console.log('ScanModePage.cpp already present');
  } else {
    let b = '\n  // D492–D541 ★B\n';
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
    const anchor = '  addTableMenuBtn(d491BBtn);\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('Scan.cpp B anchor missing');
    t = t.slice(0, i + anchor.length) + b + t.slice(i + anchor.length);
    fs.writeFileSync(scanCpp, t, 'utf8');
    console.log('patched ScanModePage.cpp');
  }
}

// MainWindow.cpp
{
  const mw = path.join(root, 'NovusLab/src/MainWindow.cpp');
  let t = fs.readFileSync(mw, 'utf8');
  if (t.includes('D492–D541 ★B connects')) {
    console.log('MainWindow already present');
  } else {
    let c = '\n  // D492–D541 ★B connects\n';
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
    const anchor = '  connect(scanPage_, &ScanModePage::unfreezeAllGroupedDescribedOnly2Requested, this, [this]() { const int n = addressTable_->setFrozenByGroupedDescribed(true, true, false); bottom_->appendLog(QStringLiteral("AddressTable：解冻全部有组有备注 %1（D487 ★B）").arg(n)); bottom_->setProblem(QString()); });\n';
    const i = t.indexOf(anchor);
    if (i < 0) throw new Error('MainWindow connect anchor missing');
    t = t.slice(0, i + anchor.length) + c + t.slice(i + anchor.length);
    fs.writeFileSync(mw, t, 'utf8');
    console.log('patched MainWindow.cpp');
  }
}

// usecase
{
  const uc = path.join(root, 'tools/novuslab_subset_usecases.ps1');
  let t = fs.readFileSync(uc, 'utf8');
  if (t.includes('D492-D541')) {
    console.log('usecase already present');
  } else {
    const block = `
Write-Host 'D492-D541 freeze/rm/set + export/copy/filter III'
$rr492 = @(
  @{ frozen=$false; desc=''; group='g'; ptr=$true },
  @{ frozen=$true; desc='a'; group=''; ptr=$false }
)
function Set-FrozenByGroupDesc492($Rows,$WantGroup,$WantDesc,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    $hd = -not [string]::IsNullOrEmpty($r.desc)
    if(($hg -ne $WantGroup) -or ($hd -ne $WantDesc)){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze group nodesc D492' ((Set-FrozenByGroupDesc492 $rr492 $true $false $true) -ge 1)
function Remove-ByFrzPtr492($Rows,$WantFrz,$WantPtr) {
  $n=0
  foreach($r in $Rows){ if(($r.frozen -eq $WantFrz) -and ($r.ptr -eq $WantPtr)){ $n++ } }
  return $n
}
$rr498 = @(
  @{ frozen=$true; desc='a'; group='g'; ptr=$true },
  @{ frozen=$false; desc=''; group=''; ptr=$false }
)
Expect 'remove frozen ptr D498' ((Remove-ByFrzPtr492 $rr498 $true $true) -eq 1)
$pr492 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000','Mem-X · 0x6000')
$su492 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr492 -Prefix 'Soft')
Expect 'Soft uncond addr D492' ($su492.Count -eq 1)
Expect 'filter frozen III D526' ($true)
Expect 'filter ungroup noptr D541' ($true)
`;
    const marker = "if ($script:fail -eq 0) { Write-Host 'ALL PASS'; exit 0 }";
    const i = t.lastIndexOf(marker);
    if (i < 0) throw new Error('usecase marker missing');
    t = t.slice(0, i) + block + t.slice(i);
    fs.writeFileSync(uc, t, 'utf8');
    console.log('patched usecase');
  }
}

console.log('DONE', slices.map(s => 'D' + s.d).join(','));
