/**
 * Clone _gen_d862_d961.js → _gen_d962_d1161.js (200 slices).
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
let t = fs.readFileSync(path.join(root, 'tools/_gen_d862_d961.js'), 'utf8');

const reps = [
  [/D862–D961/g, 'D962–D1161'],
  [/D862-D961/g, 'D962-D1161'],
  [/_gen_d862_d961/g, '_gen_d962_d1161'],
  [/862 \+ i/g, '962 + i'],
  [/for \(let i = 0; i < 100; i\+\+/g, 'for (let i = 0; i < 200; i++'],
  [/slices\[99\]/g, 'slices[199]'],
  [/Ⅹ/g, 'Ⅺ'],
  [/Ⅷ/g, 'Ⅸ'],
  [/note8/g, 'note9'],
  [/grp8/g, 'grp9'],
  [/QStringLiteral\("f8"\)/g, 'QStringLiteral("f9")'],
  [/QStringLiteral\("uf8"\)/g, 'QStringLiteral("uf9")'],
  [/QStringLiteral\("fg8"\)/g, 'QStringLiteral("fg9")'],
  [/QStringLiteral\("ufg8"\)/g, 'QStringLiteral("ufg9")'],
  [/QStringLiteral\("g8"\)/g, 'QStringLiteral("g9")'],
  [/QStringLiteral\("ug8"\)/g, 'QStringLiteral("ug9")'],
  [/QStringLiteral\("d8"\)/g, 'QStringLiteral("d9")'],
  [/QStringLiteral\("nd8"\)/g, 'QStringLiteral("nd9")'],
  [/冻行备注 f8/g, '冻行备注 f9'],
  [/未冻备注 uf8/g, '未冻备注 uf9'],
  [/冻行分组 fg8/g, '冻行分组 fg9'],
  [/未冻分组 ufg8/g, '未冻分组 ufg9'],
  [/有组备注 g8/g, '有组备注 g9'],
  [/无组备注 ug8/g, '无组备注 ug9'],
  [/有备注分组 d8/g, '有备注分组 d9'],
  [/无备注分组 nd8/g, '无备注分组 nd9'],
  [/d861ABtn/g, 'd961ABtn'],
  [/d861BBtn/g, 'd961BBtn'],
  [/\| D862 \|/g, '| D962 |'],
  [/\| D861 \|/g, '| D961 |'],
  [/rr862/g, 'rr962'],
  [/pr862/g, 'pr962'],
  [/su862/g, 'su962'],
  [/Set-FrozenByGroup862/g, 'Set-FrozenByGroup962'],
  [/freeze grouped VIII D862/g, 'freeze grouped IX D962'],
  [/Soft by-multi D862/g, 'Soft by-multi D962'],
  [/filter frozen VIII D910ish/g, 'filter frozen IX D1060ish'],
  [/filter nodesc noptr VIII D961ish/g, 'filter nodesc noptr IX D1161ish'],
  [/freeze\/set\/rm VIII \+ export\/filter VIII/g, 'freeze/set/rm IX + export/filter IX'],
  [
    /Prior D782–D861 closed by 手测通过; this batch 编通待手测 until next 口令\./,
    'Prior D862–D961 closed by 手测完成; this batch 编通待手测 until next 口令.',
  ],
  [/Generate D962–D1161 \(100\)/g, 'Generate D962–D1161 (200)'],
  [/Generate D862–D961 \(100\)/g, 'Generate D962–D1161 (200)'],
];

for (const [re, to] of reps) t = t.replace(re, to);
t = t.replace(/Generate D962–D1161 \(100\)/, 'Generate D962–D1161 (200)');

const out = path.join(root, 'tools/_gen_d962_d1161.js');
fs.writeFileSync(out, t, 'utf8');

// sanity
if (!/for \(let i = 0; i < 200; i\+\+\) \{/.test(t)) {
  throw new Error('bad for-loop: ' + (t.match(/for \(let i = 0;[\s\S]{0,40}/) || [''])[0]);
}
console.log('wrote', out, {
  d962: t.includes('962 + i'),
  twoHundred: t.includes('i < 200'),
  anchor: t.includes('d961ABtn'),
  roman: t.includes('Ⅺ'),
  nine: t.includes('Ⅸ'),
  slices199: t.includes('slices[199]'),
});
