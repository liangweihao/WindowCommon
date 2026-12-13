/**
 * Clone _gen_d1362_d1661.js → _gen_d1662_d2161.js (500 slices).
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
let t = fs.readFileSync(path.join(root, 'tools/_gen_d1362_d1661.js'), 'utf8');

const reps = [
  [/D1362–D1661/g, 'D1662–D2161'],
  [/D1362-D1661/g, 'D1662-D2161'],
  [/_gen_d1362_d1661/g, '_gen_d1662_d2161'],
  [/1362 \+ i/g, '1662 + i'],
  [/for \(let i = 0; i < 300; i\+\+/g, 'for (let i = 0; i < 500; i++'],
  [/slices\[299\]/g, 'slices[499]'],
  [/XIII/g, 'XIV'],
  [/Ⅺ/g, 'Ⅻ'],
  [/note11/g, 'note12'],
  [/grp11/g, 'grp12'],
  [/QStringLiteral\("f11"\)/g, 'QStringLiteral("f12")'],
  [/QStringLiteral\("uf11"\)/g, 'QStringLiteral("uf12")'],
  [/QStringLiteral\("fg11"\)/g, 'QStringLiteral("fg12")'],
  [/QStringLiteral\("ufg11"\)/g, 'QStringLiteral("ufg12")'],
  [/QStringLiteral\("g11"\)/g, 'QStringLiteral("g12")'],
  [/QStringLiteral\("ug11"\)/g, 'QStringLiteral("ug12")'],
  [/QStringLiteral\("d11"\)/g, 'QStringLiteral("d12")'],
  [/QStringLiteral\("nd11"\)/g, 'QStringLiteral("nd12")'],
  [/冻行备注 f11/g, '冻行备注 f12'],
  [/未冻备注 uf11/g, '未冻备注 uf12'],
  [/冻行分组 fg11/g, '冻行分组 fg12'],
  [/未冻分组 ufg11/g, '未冻分组 ufg12'],
  [/有组备注 g11/g, '有组备注 g12'],
  [/无组备注 ug11/g, '无组备注 ug12'],
  [/有备注分组 d11/g, '有备注分组 d12'],
  [/无备注分组 nd11/g, '无备注分组 nd12'],
  [/d1361ABtn/g, 'd1661ABtn'],
  [/d1361BBtn/g, 'd1661BBtn'],
  [/\| D1362 \|/g, '| D1662 |'],
  [/\| D1361 \|/g, '| D1661 |'],
  [/rr1362/g, 'rr1662'],
  [/pr1362/g, 'pr1662'],
  [/su1362/g, 'su1662'],
  [/Set-FrozenByGroup1362/g, 'Set-FrozenByGroup1662'],
  [/freeze grouped XI D1362/g, 'freeze grouped XII D1662'],
  [/Soft by-multi D1362/g, 'Soft by-multi D1662'],
  [/filter frozen XI D1510ish/g, 'filter frozen XII D1910ish'],
  [/filter nodesc noptr XI D1661ish/g, 'filter nodesc noptr XII D2161ish'],
  [/freeze\/set\/rm XI \+ export\/filter XI/g, 'freeze/set/rm XII + export/filter XII'],
  [
    /Prior D1162–D1361 closed by 手测完成; this batch 编通待手测 until next 口令\./,
    'Prior D1362–D1661 closed by 手测完成; this batch 编通待手测 until next 口令.',
  ],
];

for (const [re, to] of reps) t = t.replace(re, to);
t = t.replace(/Generate D1662–D2161 \(300\)/, 'Generate D1662–D2161 (500)');
t = t.replace(/Generate D1362–D1661 \(300\)/, 'Generate D1662–D2161 (500)');
t = t.replace(/Generate D1662–D2161 \(300\)/, 'Generate D1662–D2161 (500)');

const out = path.join(root, 'tools/_gen_d1662_d2161.js');
fs.writeFileSync(out, t, 'utf8');

if (!/for \(let i = 0; i < 500; i\+\+\) \{/.test(t)) {
  throw new Error('bad for-loop: ' + (t.match(/for \(let i = 0;[\s\S]{0,50}/) || [''])[0]);
}
if (!t.includes('d1661ABtn') || !t.includes('1662 + i') || !t.includes('slices[499]')) {
  throw new Error('missing anchors/start/end');
}
console.log('wrote', out, {
  d1662: t.includes('1662 + i'),
  fiveHundred: t.includes('i < 500'),
  anchor: t.includes('d1661ABtn'),
  roman: t.includes('XIV'),
  twelve: t.includes('Ⅻ'),
});
