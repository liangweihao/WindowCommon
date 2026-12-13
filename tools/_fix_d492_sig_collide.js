const fs = require('fs');

const map = {
  removeFrozenPointerRequested: 'removeFrozenPointerOnly2Requested',
  removeUnfrozenNonPointerRequested: 'removeUnfrozenNonPointerOnly2Requested',
  setGroupedDescriptionGdescRequested: 'setGroupedDescriptionGdesc2Requested',
  setUngroupedDescriptionUgdescRequested: 'setUngroupedDescriptionUgdesc2Requested',
  setUndescribedGroupNdgrpRequested: 'setUndescribedGroupNdgrp2Requested',
  removeGroupedDescribedRequested: 'removeGroupedDescribedOnly2Requested',
  removeUngroupedUndescribedRequested: 'removeUngroupedUndescribedOnly2Requested',
};

function patchSection(file, startMark, endMark) {
  let t = fs.readFileSync(file, 'utf8');
  const start = t.indexOf(startMark);
  if (start < 0) throw new Error('no mark ' + file + ' ' + startMark);
  let end = t.indexOf(endMark, start + startMark.length);
  if (end < 0) throw new Error('no end mark ' + file + ' ' + endMark);
  let section = t.slice(start, end);
  for (const [a, b] of Object.entries(map)) {
    section = section.split(a).join(b);
  }
  t = t.slice(0, start) + section + t.slice(end);
  fs.writeFileSync(file, t, 'utf8');
  console.log('ok', file);
}

patchSection(
  'NovusLab/src/pages/ScanModePage.h',
  '// D492–D541 ★B signals',
  '/** D390 ★B'
);
patchSection(
  'NovusLab/src/pages/ScanModePage.cpp',
  '// D492–D541 ★B',
  'auto* exportFrozenPtrAddrBtn342'
);
patchSection(
  'NovusLab/src/MainWindow.cpp',
  '// D492–D541 ★B connects',
  'connect(scanPage_, &ScanModePage::copyUngroupedUndescribedRowsRequested'
);

let g = fs.readFileSync('tools/_gen_d492_d541.js', 'utf8');
for (const [a, b] of Object.entries(map)) {
  g = g.split("bSig: '" + a + "'").join("bSig: '" + b + "'");
}
fs.writeFileSync('tools/_gen_d492_d541.js', g);

const h = fs.readFileSync('NovusLab/src/pages/ScanModePage.h', 'utf8');
const voids = [...h.matchAll(/void (\w+)\(\);/g)].map((m) => m[1]);
const counts = {};
for (const v of voids) counts[v] = (counts[v] || 0) + 1;
const dups = Object.entries(counts).filter(([, n]) => n > 1);
console.log('dups', dups);
