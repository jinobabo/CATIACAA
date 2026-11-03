// node validate_all.js <Spec folder: rev/*.rev + data/PIPE/*.txt> [out.hnb]
// 1) converts DATAL + REV → plan, 2) shape ops vs REV primitive boxes, 3) reference ports placed with the part matrix vs route points,
// 4) PPIECE fabrication data check, 5) writes the Build script (.hnb) for the C++ check / mock.
const PNC = require('./native_core.js'), C = require('./datal_core.js'), fs = require('fs'), path = require('path');
const B = process.argv[2]; if (!B) { console.error('usage: node validate_all.js <Spec folder> [out.hnb]'); process.exit(2); }
const walk = d => fs.readdirSync(d, { withFileTypes: true }).flatMap(e => e.isDirectory() ? walk(path.join(d, e.name)) : [path.join(d, e.name)]);
const all = walk(B), rev = all.filter(f => /\.rev$/i.test(f)).map(f => ({ name: path.basename(f), text: fs.readFileSync(f, 'utf8') }));
const des = all.filter(f => /\.txt$/i.test(f)).map(f => ({ name: path.basename(f), path: path.relative(B, f), text: C.decode(fs.readFileSync(f)) })).filter(x => C.classify(x.text) === 'design');
const P = PNC.plan(des, rev);
console.log('[1] plan', JSON.stringify(P.stats));
P.lines.forEach(L => console.log('    ', L.status.padEnd(4), L.lineId, 'PPIECE', L.pieceChk.map(x => x.status).join(',') || '-'));
// 2) ops vs REV boxes
const { add, scl, crs } = PNC; let tot = 0, ok = 0, inside = 0, out = [];
const opBox = op => { const b = [1e18, 1e18, 1e18, -1e18, -1e18, -1e18], put = p => { for (let k = 0; k < 3; k++) { b[k] = Math.min(b[k], p[k]); b[k + 3] = Math.max(b[k + 3], p[k]); } };
  if (op.op === 'REV') { const f = crs(op.a, op.e); for (const [r, h] of op.prof) for (let i = 0; i <= 1440; i++) { const t = op.ang * Math.PI / 180 * i / 1440; put(add(op.o, add(scl(op.a, h), add(scl(op.e, r * Math.cos(t)), scl(f, r * Math.sin(t)))))); } }
  else if (op.op === 'EXT') op.poly.forEach(p => { put(p); put(add(p, scl(op.d, op.h))); }); else if (op.op === 'LOFT') { op.a.forEach(put); op.b.forEach(put); } else { put(op.min); put(op.max); } return b; };
P.lib.map.forEach(r => r.prims.forEach(p => { if (p.k === 11) return; const ops = PNC._shapeOps([p], []); if (!ops.length) return; tot++; const pb = PNC._primBox(p), ob = opBox(ops[0]);
  const d = Math.max(...[0, 1, 2].map(k => Math.max(Math.abs(ob[k] - pb[k]), Math.abs(ob[k + 3] - pb[k + 3])))); if (d <= 0.05) { ok++; return; }
  if ([0, 1, 2].every(k => ob[k] >= pb[k] - 0.05 && ob[k + 3] <= pb[k + 3] + 0.05)) inside++; else out.push([r.key, p.k, +d.toFixed(3)]); }));
console.log(`[2] REV primitives (all spec REV) → native ops: ${tot}; box equal ±0.05 mm ${ok}; inside a looser REV box ${inside}; outside ${out.length}`, out.slice(0, 5));
// 3) ports
const refs = new Map(P.refs.map(r => [r.id, r])); let np = 0, bad = [];
P.lines.forEach(L => L.runs.forEach(r => r.parts.forEach(pt => { const ref = refs.get(pt.ref); pt.portsW.forEach(w => { const lp = ref.ports.find(p => p.n === w.n); const wp = add(PNC.mv(pt.R, lp.p), pt.pos); np++; const d = Math.hypot(...PNC.sub(wp, w.p)); if (d > 0.5) bad.push([pt.id, w.n, +d.toFixed(2)]); }); })));
console.log(`[3] reference ports placed with the part matrix vs route: ${np}; off > 0.5 mm ${bad.length}`, bad);
let cn = 0, cb = []; P.lines.forEach(L => L.runs.forEach(r => r.conns.forEach(c => { cn++; if (Math.abs(c.gap) > 0.5) cb.push([r.branch, c.a, c.b, c.gap]); })));
console.log(`[4] connections ${cn}; gap > 0.5 mm ${cb.length}`, cb);
if (process.argv[3]) { fs.writeFileSync(process.argv[3], PNC.toHNB(P)); console.log('[5] build script', process.argv[3]); }
