/**
 * Clone _gen_d962_d1161.js → _gen_d1162_d1361.js (200 slices).
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
let t = fs.readFileSync(path.join(root, 'tools/_gen_d962_d1161.js'), 'utf8');

const reps = [
  [/D962–D1161/g, 'D1162–D1361'],
  [/D962-D1161/g, 'D1162-D1361'],
  [/_gen_d962_d1161/g, '_gen_d1162_d1361'],
  [/962 \+ i/g, '1162 + i'],
  [/for \(let i = 0; i < 200; i\+\+/g, 'for (let i = 0; i < 200; i++'],
  [/slices\[199\]/g, 'slices[199]'],
  [/Ⅺ/g, 'Ⅻ'],
  [/Ⅸ/g, 'Ⅹ'],
  [/note9/g, 'note10'],
  [/grp9/g, 'grp10'],
  [/QStringLiteral\("f9"\)/g, 'QStringLiteral("f10")'],
  [/QStringLiteral\("uf9"\)/g, 'QStringLiteral("uf10")'],
  [/QStringLiteral\("fg9"\)/g, 'QStringLiteral("fg10")'],
  [/QStringLiteral\("ufg9"\)/g, 'QStringLiteral("ufg10")'],
  [/QStringLiteral\("g9"\)/g, 'QStringLiteral("g10")'],
  [/QStringLiteral\("ug9"\)/g, 'QStringLiteral("ug10")'],
  [/QStringLiteral\("d9"\)/g, 'QStringLiteral("d10")'],
  [/QStringLiteral\("nd9"\)/g, 'QStringLiteral("nd10")'],
  [/冻行备注 f9/g, '冻行备注 f10'],
  [/未冻备注 uf9/g, '未冻备注 uf10'],
  [/冻行分组 fg9/g, '冻行分组 fg10'],
  [/未冻分组 ufg9/g, '未冻分组 ufg10'],
  [/有组备注 g9/g, '有组备注 g10'],
  [/无组备注 ug9/g, '无组备注 ug10'],
  [/有备注分组 d9/g, '有备注分组 d10'],
  [/无备注分组 nd9/g, '无备注分组 nd10'],
  [/d961ABtn/g, 'd1161ABtn'],
  [/d961BBtn/g, 'd1161BBtn'],
  [/\| D962 \|/g, '| D1162 |'],
  [/\| D961 \|/g, '| D1161 |'],
  [/rr962/g, 'rr1162'],
  [/pr962/g, 'pr1162'],
  [/su962/g, 'su1162'],
  [/Set-FrozenByGroup962/g, 'Set-FrozenByGroup1162'],
  [/freeze grouped IX D962/g, 'freeze grouped X D1162'],
  [/Soft by-multi D962/g, 'Soft by-multi D1162'],
  [/filter frozen IX D1060ish/g, 'filter frozen X D1260ish'],
  [/filter nodesc noptr IX D1161ish/g, 'filter nodesc noptr X D1361ish'],
  [/freeze\/set\/rm IX \+ export\/filter IX/g, 'freeze/set/rm X + export/filter X'],
  [
    /Prior D862–D961 closed by 手测完成; this batch 编通待手测 until next 口令\./,
    'Prior D962–D1161 closed by 手测完成; this batch 编通待手测 until next 口令.',
  ],
];

for (const [re, to] of reps) t = t.replace(re, to);
t = t.replace(/Generate D1162–D1361 \(200\)/, 'Generate D1162–D1361 (200)');
t = t.replace(/Generate D962–D1161 \(200\)/, 'Generate D1162–D1361 (200)');

const out = path.join(root, 'tools/_gen_d1162_d1361.js');
fs.writeFileSync(out, t, 'utf8');

if (!/for \(let i = 0; i < 200; i\+\+\) \{/.test(t)) {
  throw new Error('bad for-loop: ' + (t.match(/for \(let i = 0;[\s\S]{0,50}/) || [''])[0]);
}
if (!t.includes('d1161ABtn') || !t.includes('1162 + i')) {
  throw new Error('missing anchors/start');
}
console.log('wrote', out, {
  d1162: t.includes('1162 + i'),
  anchor: t.includes('d1161ABtn'),
  roman: t.includes('Ⅻ'),
  ten: t.includes('Ⅹ'),
});
