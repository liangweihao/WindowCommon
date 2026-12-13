/**
 * Clone _gen_d702_d781.js → _gen_d782_d861.js with batch remaps.
 */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
let t = fs.readFileSync(path.join(root, 'tools/_gen_d702_d781.js'), 'utf8');

const reps = [
  [/D702–D781/g, 'D782–D861'],
  [/D702-D781/g, 'D782-D861'],
  [/_gen_d702_d781/g, '_gen_d782_d861'],
  [/702 \+ i/g, '782 + i'],
  [/Ⅷ/g, 'Ⅸ'],
  [/Ⅵ/g, 'Ⅶ'],
  [/note6/g, 'note7'],
  [/grp6/g, 'grp7'],
  [/QStringLiteral\("f6"\)/g, 'QStringLiteral("f7")'],
  [/QStringLiteral\("uf6"\)/g, 'QStringLiteral("uf7")'],
  [/QStringLiteral\("fg6"\)/g, 'QStringLiteral("fg7")'],
  [/QStringLiteral\("ufg6"\)/g, 'QStringLiteral("ufg7")'],
  [/QStringLiteral\("g6"\)/g, 'QStringLiteral("g7")'],
  [/QStringLiteral\("ug6"\)/g, 'QStringLiteral("ug7")'],
  [/QStringLiteral\("d6"\)/g, 'QStringLiteral("d7")'],
  [/QStringLiteral\("nd6"\)/g, 'QStringLiteral("nd7")'],
  [/冻行备注 f6/g, '冻行备注 f7'],
  [/未冻备注 uf6/g, '未冻备注 uf7'],
  [/冻行分组 fg6/g, '冻行分组 fg7'],
  [/未冻分组 ufg6/g, '未冻分组 ufg7'],
  [/有组备注 g6/g, '有组备注 g7'],
  [/无组备注 ug6/g, '无组备注 ug7'],
  [/有备注分组 d6/g, '有备注分组 d7'],
  [/无备注分组 nd6/g, '无备注分组 nd7'],
  [/d701ABtn/g, 'd781ABtn'],
  [/d701BBtn/g, 'd781BBtn'],
  [/\| D702 \|/g, '| D782 |'],
  [/\| D701 \|/g, '| D781 |'],
  [/rr702/g, 'rr782'],
  [/pr702/g, 'pr782'],
  [/su702/g, 'su782'],
  [/Set-FrozenByGroup702/g, 'Set-FrozenByGroup782'],
  [/freeze grouped VI D702/g, 'freeze grouped VII D782'],
  [/Soft by-multi D702/g, 'Soft by-multi D782'],
  [/filter frozen VI D750ish/g, 'filter frozen VII D830ish'],
  [/filter nodesc noptr VI D781ish/g, 'filter nodesc noptr VII D861ish'],
  [/freeze\/set\/rm VI \+ export\/filter VI/g, 'freeze/set/rm VII + export/filter VII'],
  [
    /Does NOT close prior hand-test\./,
    'Does NOT close prior hand-test (D702–D781 stay 编通待手测).',
  ],
];

for (const [re, to] of reps) t = t.replace(re, to);

const out = path.join(root, 'tools/_gen_d782_d861.js');
fs.writeFileSync(out, t, 'utf8');
console.log('wrote', out);
console.log({
  d782: t.includes('782 + i'),
  anchorA: t.includes('d781ABtn'),
  roman: t.includes('Ⅸ'),
  seven: t.includes('Ⅶ'),
  batch: t.includes('D782–D861'),
});
