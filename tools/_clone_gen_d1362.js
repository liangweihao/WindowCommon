/**
 * Clone _gen_d1162_d1361.js → _gen_d1362_d1661.js (300 slices).
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
let t = fs.readFileSync(path.join(root, 'tools/_gen_d1162_d1361.js'), 'utf8');

const reps = [
  [/D1162–D1361/g, 'D1362–D1661'],
  [/D1162-D1361/g, 'D1362-D1661'],
  [/_gen_d1162_d1361/g, '_gen_d1362_d1661'],
  [/1162 \+ i/g, '1362 + i'],
  [/for \(let i = 0; i < 200; i\+\+/g, 'for (let i = 0; i < 300; i++'],
  [/slices\[199\]/g, 'slices[299]'],
  [/Ⅻ/g, 'XIII'],
  [/Ⅹ/g, 'Ⅺ'],
  [/note10/g, 'note11'],
  [/grp10/g, 'grp11'],
  [/QStringLiteral\("f10"\)/g, 'QStringLiteral("f11")'],
  [/QStringLiteral\("uf10"\)/g, 'QStringLiteral("uf11")'],
  [/QStringLiteral\("fg10"\)/g, 'QStringLiteral("fg11")'],
  [/QStringLiteral\("ufg10"\)/g, 'QStringLiteral("ufg11")'],
  [/QStringLiteral\("g10"\)/g, 'QStringLiteral("g11")'],
  [/QStringLiteral\("ug10"\)/g, 'QStringLiteral("ug11")'],
  [/QStringLiteral\("d10"\)/g, 'QStringLiteral("d11")'],
  [/QStringLiteral\("nd10"\)/g, 'QStringLiteral("nd11")'],
  [/冻行备注 f10/g, '冻行备注 f11'],
  [/未冻备注 uf10/g, '未冻备注 uf11'],
  [/冻行分组 fg10/g, '冻行分组 fg11'],
  [/未冻分组 ufg10/g, '未冻分组 ufg11'],
  [/有组备注 g10/g, '有组备注 g11'],
  [/无组备注 ug10/g, '无组备注 ug11'],
  [/有备注分组 d10/g, '有备注分组 d11'],
  [/无备注分组 nd10/g, '无备注分组 nd11'],
  [/d1161ABtn/g, 'd1361ABtn'],
  [/d1161BBtn/g, 'd1361BBtn'],
  [/\| D1162 \|/g, '| D1362 |'],
  [/\| D1161 \|/g, '| D1361 |'],
  [/rr1162/g, 'rr1362'],
  [/pr1162/g, 'pr1362'],
  [/su1162/g, 'su1362'],
  [/Set-FrozenByGroup1162/g, 'Set-FrozenByGroup1362'],
  [/freeze grouped X D1162/g, 'freeze grouped XI D1362'],
  [/Soft by-multi D1162/g, 'Soft by-multi D1362'],
  [/filter frozen X D1260ish/g, 'filter frozen XI D1510ish'],
  [/filter nodesc noptr X D1361ish/g, 'filter nodesc noptr XI D1661ish'],
  [/freeze\/set\/rm X \+ export\/filter X/g, 'freeze/set/rm XI + export/filter XI'],
  [
    /Prior D962–D1161 closed by 手测完成; this batch 编通待手测 until next 口令\./,
    'Prior D1162–D1361 closed by 手测完成; this batch 编通待手测 until next 口令.',
  ],
];

for (const [re, to] of reps) t = t.replace(re, to);
t = t.replace(/Generate D1362–D1661 \(200\)/, 'Generate D1362–D1661 (300)');
t = t.replace(/Generate D1162–D1361 \(200\)/, 'Generate D1362–D1661 (300)');
t = t.replace(/Generate D1362–D1661 \(200\)/, 'Generate D1362–D1661 (300)');

const out = path.join(root, 'tools/_gen_d1362_d1661.js');
fs.writeFileSync(out, t, 'utf8');

if (!/for \(let i = 0; i < 300; i\+\+\) \{/.test(t)) {
  throw new Error('bad for-loop: ' + (t.match(/for \(let i = 0;[\s\S]{0,50}/) || [''])[0]);
}
if (!t.includes('d1361ABtn') || !t.includes('1362 + i') || !t.includes('slices[299]')) {
  throw new Error('missing anchors/start/end');
}
console.log('wrote', out, {
  d1362: t.includes('1362 + i'),
  threeHundred: t.includes('i < 300'),
  anchor: t.includes('d1361ABtn'),
  roman: t.includes('XIII'),
  eleven: t.includes('Ⅺ'),
});
