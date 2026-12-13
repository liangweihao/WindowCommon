/**
 * Clone _gen_d782_d861.js → _gen_d862_d961.js (100 slices).
 * Closes prior hand-test messaging only in docs separately.
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
let t = fs.readFileSync(path.join(root, 'tools/_gen_d782_d861.js'), 'utf8');

const reps = [
  [/D782–D861/g, 'D862–D961'],
  [/D782-D861/g, 'D862-D961'],
  [/_gen_d782_d861/g, '_gen_d862_d961'],
  [/782 \+ i/g, '862 + i'],
  [/for \(let i = 0; i < 80; i\+\+/g, 'for (let i = 0; i < 100; i++'],
  [/slices\[79\]/g, 'slices[99]'],
  [/Ⅸ/g, 'Ⅹ'],
  [/Ⅶ/g, 'Ⅷ'],
  [/note7/g, 'note8'],
  [/grp7/g, 'grp8'],
  [/QStringLiteral\("f7"\)/g, 'QStringLiteral("f8")'],
  [/QStringLiteral\("uf7"\)/g, 'QStringLiteral("uf8")'],
  [/QStringLiteral\("fg7"\)/g, 'QStringLiteral("fg8")'],
  [/QStringLiteral\("ufg7"\)/g, 'QStringLiteral("ufg8")'],
  [/QStringLiteral\("g7"\)/g, 'QStringLiteral("g8")'],
  [/QStringLiteral\("ug7"\)/g, 'QStringLiteral("ug8")'],
  [/QStringLiteral\("d7"\)/g, 'QStringLiteral("d8")'],
  [/QStringLiteral\("nd7"\)/g, 'QStringLiteral("nd8")'],
  [/冻行备注 f7/g, '冻行备注 f8'],
  [/未冻备注 uf7/g, '未冻备注 uf8'],
  [/冻行分组 fg7/g, '冻行分组 fg8'],
  [/未冻分组 ufg7/g, '未冻分组 ufg8'],
  [/有组备注 g7/g, '有组备注 g8'],
  [/无组备注 ug7/g, '无组备注 ug8'],
  [/有备注分组 d7/g, '有备注分组 d8'],
  [/无备注分组 nd7/g, '无备注分组 nd8'],
  [/d781ABtn/g, 'd861ABtn'],
  [/d781BBtn/g, 'd861BBtn'],
  [/\| D782 \|/g, '| D862 |'],
  [/\| D781 \|/g, '| D861 |'],
  [/rr782/g, 'rr862'],
  [/pr782/g, 'pr862'],
  [/su782/g, 'su862'],
  [/Set-FrozenByGroup782/g, 'Set-FrozenByGroup862'],
  [/freeze grouped VII D782/g, 'freeze grouped VIII D862'],
  [/Soft by-multi D782/g, 'Soft by-multi D862'],
  [/filter frozen VII D830ish/g, 'filter frozen VIII D910ish'],
  [/filter nodesc noptr VII D861ish/g, 'filter nodesc noptr VIII D961ish'],
  [/freeze\/set\/rm VII \+ export\/filter VII/g, 'freeze/set/rm VIII + export/filter VIII'],
  [
    /Does NOT close prior hand-test \(D702–D781 stay 编通待手测\)\./,
    'Prior D782–D861 closed by 手测通过; this batch 编通待手测 until next 口令.',
  ],
  [/Generate D862–D961 \(80\)/g, 'Generate D862–D961 (100)'],
  [/Generate D782–D861 \(80\)/g, 'Generate D862–D961 (100)'],
];

for (const [re, to] of reps) t = t.replace(re, to);

// Ensure header comment is correct if first replace already changed range
t = t.replace(
  /Generate D862–D961 \(80\)/,
  'Generate D862–D961 (100)'
);

const out = path.join(root, 'tools/_gen_d862_d961.js');
fs.writeFileSync(out, t, 'utf8');
console.log('wrote', out);
console.log({
  d862: t.includes('862 + i'),
  hundred: t.includes('i < 100'),
  anchor: t.includes('d861ABtn'),
  roman: t.includes('Ⅹ'),
  eight: t.includes('Ⅷ'),
  slices99: t.includes('slices[99]'),
});
