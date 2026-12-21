// node tools/js_parity.js out/templates_all.json out/all.plan  -> compares JS evaluator with the Python reference
const fs = require('fs'), P = require('./paragon_eval.js');
const T = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
const ref = fs.readFileSync(process.argv[3], 'utf8').split('\n');
const blocks = []; let cur = null;
for (const l of ref) { if (l.startsWith('COMP ')) cur = [l]; else if (cur) { cur.push(l); if (l === 'END') { blocks.push(cur); cur = null; } } }
const isNum = s => /^-?\d+\.\d{4}$/.test(s);
let k = 0, same = 0, diff = 0, maxd = 0; const ex = [];
for (const cat of T.cats) for (const row of cat.rows) {
  const js = P.dumpRow(P.evaluateRow(T, cat, row)), py = blocks[k++];
  let ok = js.length === py.length;
  for (let i = 0; ok && i < js.length; i++) {
    const a = js[i].split(' '), b = py[i].split(' ');
    if (a.length !== b.length) { ok = false; break; }
    for (let j = 0; j < a.length; j++) {
      if (a[j] === b[j]) continue;
      if (isNum(a[j]) && isNum(b[j])) { const d = Math.abs(+a[j] - +b[j]); maxd = Math.max(maxd, d); if (d <= 2e-4) continue; }
      ok = false; break;
    }
  }
  if (ok) same++; else { diff++; if (ex.length < 6) ex.push({ js: js.slice(0, 40).join('\n'), py: py.slice(0, 40).join('\n') }); }
}
console.log(`components ${k} (python ${blocks.length})  identical ${same}  different ${diff}  max numeric diff ${maxd}`);
for (const e of ex) { console.log('--- JS\n' + e.js + '\n--- PY\n' + e.py); }
