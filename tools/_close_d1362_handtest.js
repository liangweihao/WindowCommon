/** Mark D1362–D1661 ledger list entries as 手测 OK after user 口令. */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const ledger = path.join(root, 'docs/product-decision-ledger.md');
let t = fs.readFileSync(ledger, 'utf8');
const start = t.indexOf('## D1362–D1661');
const end = t.indexOf('## D1662–D2161');
if (start >= 0 && end > start) {
  const head = t.slice(0, start);
  let mid = t.slice(start, end);
  mid = mid.replace(/\*\*编通待手测\*\*/g, '**手测 OK**');
  t = head + mid + t.slice(end);
} else if (start >= 0) {
  const head = t.slice(0, start);
  let mid = t.slice(start);
  mid = mid.replace(/\*\*编通待手测\*\*/g, '**手测 OK**');
  t = head + mid;
}
t = t.replace(
  /(\| D(136[2-9]|13[7-9]\d|1[4-5]\d\d|16[0-5]\d|166[01]) \|[^|\n]+\| )open( \|)/g,
  '$1done$3'
);
fs.writeFileSync(ledger, t, 'utf8');
console.log('ledger hand-test close D1362–D1661', { start, end });
