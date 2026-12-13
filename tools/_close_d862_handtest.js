/** Mark D862–D961 ledger list entries as 手测 OK after user 口令. */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const ledger = path.join(root, 'docs/product-decision-ledger.md');
let t = fs.readFileSync(ledger, 'utf8');
const start = t.indexOf('## D862–D961');
const end = t.indexOf('## D962–D1161');
if (start >= 0 && end > start) {
  const head = t.slice(0, start);
  let mid = t.slice(start, end);
  mid = mid.replace(/\*\*编通待手测\*\*/g, '**手测 OK**');
  t = head + mid + t.slice(end);
} else if (start >= 0) {
  // new section not yet appended — close until EOF-ish after D862 header
  const head = t.slice(0, start);
  let mid = t.slice(start);
  mid = mid.replace(/\*\*编通待手测\*\*/g, '**手测 OK**');
  t = head + mid;
}
t = t.replace(/(\| D(86[2-9]|87\d|88\d|89\d|9[0-5]\d|96[01]) \|[^|\n]+\| )open( \|)/g, '$1done$3');
fs.writeFileSync(ledger, t, 'utf8');
console.log('ledger hand-test close D862–D961', { start, end });
