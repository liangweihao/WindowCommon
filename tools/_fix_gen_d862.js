const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');

const gen = path.join(root, 'tools/_gen_d862_d961.js');
let t = fs.readFileSync(gen, 'utf8');
t = t.replace(/for \(let i = 0; i < 100; i\+\+\)\)/g, 'for (let i = 0; i < 100; i++)');
fs.writeFileSync(gen, t, 'utf8');
console.log('gen ok', /for \(let i = 0; i < 100; i\+\+\) \{/.test(t));

const clone = path.join(root, 'tools/_clone_gen_d862.js');
let c = fs.readFileSync(clone, 'utf8');
c = c.replace(
  "[/for \\(let i = 0; i < 80; i\\+\\+/g, 'for (let i = 0; i < 100; i++)']",
  "[/for \\(let i = 0; i < 80; i\\+\\+/g, 'for (let i = 0; i < 100; i++']"
);
fs.writeFileSync(clone, c, 'utf8');
console.log('clone ok');
