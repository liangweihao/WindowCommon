/** Mark D782–D861 ledger list entries as 手测 OK after user 口令. */
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const ledger = path.join(root, 'docs/product-decision-ledger.md');
let t = fs.readFileSync(ledger, 'utf8');
const start = t.indexOf('## D782–D861');
const end = t.indexOf('## D862–D961');
if (start < 0 || end < 0 || end <= start) {
  console.log('skip list section', { start, end });
} else {
  const head = t.slice(0, start);
  let mid = t.slice(start, end);
  mid = mid.replace(/\*\*编通待手测\*\*/g, '**手测 OK**');
  t = head + mid + t.slice(end);
}
// table rows D782–D861: open → done-ish note if still open
t = t.replace(
  /(\| D(78[2-9]|79\d|8[0-5]\d|86[01]) \|[^|\n]+\| )open( \|)/g,
  '$1done$3'
);
fs.writeFileSync(ledger, t, 'utf8');
console.log('ledger hand-test close D782–D861');
