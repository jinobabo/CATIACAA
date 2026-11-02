// node tools/build_perturb_check.js out/templates_all.json out/build/perturbed_formula.txt
// Parametric check: the formulas of the BuildScript, replayed with changed PARA/ANGL (Python),
// must give the same features as the evaluator run directly with those values (JS port of paragon).
const fs = require('fs'), P = require('./paragon_eval.js');
const T = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
const cats = new Map(T.cats.map(c => [c.cat, c]));
const close = (a, b) => { const x = a.split(' '), y = b.split(' '); if (x.length !== y.length) return false;
  for (let i = 0; i < x.length; i++) { if (x[i] === y[i]) continue; const p = +x[i], q = +y[i]; if (isNaN(p) || isNaN(q) || Math.abs(p - q) > 2.5e-4 + 1e-7 * Math.max(Math.abs(p), Math.abs(q))) return false; } return true; };
let n = 0, same = 0, struct = 0, fail = 0, diff = 0; const ex = [], bystruct = {};
for (const line of fs.readFileSync(process.argv[3], 'utf8').split('\n')) {
  if (!line) continue; const r = JSON.parse(line); n++;
  const cat = cats.get(r.cat), row = cat.rows.find(q => q.name === r.row);
  if (r.feats[0] && r.feats[0].startsWith('REPLAYFAIL')) { fail++; if (ex.length < 6) ex.push(['replay', r.row, r.feats[0]]); continue; }
  let ref;
  try { ref = P.evaluateRow(T, cat, row, { para: r.para, angl: r.angl === null ? undefined : r.angl }); } catch (e) { fail++; continue; }
  const js = ref.feats.map(f => P.dumpFeature(f));
  if (js.length !== r.feats.length || js.some((l, i) => (l.split(' ')[0] === 'SKIP') !== (r.feats[i].split(' ')[0] === 'SKIP')) || ref.errors.length) { struct++; const k = r.cat; bystruct[k] = (bystruct[k] || 0) + 1; continue; }
  if (js.every((l, i) => close(l, r.feats[i]))) same++;
  else { diff++; if (ex.length < 8) { const i = js.findIndex((l, i) => !close(l, r.feats[i])); ex.push([r.row, r.struct.join(','), 'js ' + js[i], 'fx ' + r.feats[i]]); } }
}
console.log(`rows ${n}  formulas==evaluator ${same}  differ ${diff}  topology changed by the perturbation ${struct}  replay failed ${fail}`);
for (const e of ex) console.log(e.join('\n   '));
console.log('topology changes by category:', JSON.stringify(Object.entries(bystruct).sort((a, b) => b[1] - a[1]).slice(0, 10)));
