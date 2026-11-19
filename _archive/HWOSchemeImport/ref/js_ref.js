// usage: node js_ref.js <schemeDir> <configDir: GenTab_FR.csv GenTab_LP.csv> <slot_rules.json | -> <out.json>
// JS reference: demo v24 SchemeCore (rev=null, hull=null, approx = demo default) + slot rules from file -> canonical dump
const fs = require('fs'), path = require('path');
const SC = require('./scheme_core.js'), SP = require('./slot_param.js');
const schemeDir = process.argv[2], dir = process.argv[3], rulesFile = process.argv[4], out = process.argv[5];
const files = fs.readdirSync(schemeDir).filter(f => /\.sch$/i.test(f)).sort().map(f => ({ name: f, text: fs.readFileSync(path.join(schemeDir, f), 'utf8') }));
const csv = f => fs.readFileSync(f, 'utf8').replace(/\r/g, '').split('\n').filter(Boolean).map(l => l.split(','));
const fr = csv(path.join(dir, 'GenTab_FR.csv')), lp = csv(path.join(dir, 'GenTab_LP.csv'));
const FR = {}, LPY = {}, LPZ = {}; fr.slice(1).forEach(r => FR[+r[1]] = +r[2]); lp.slice(1).forEach(r => (r[0] === 'Z' ? LPZ : LPY)[+r[1]] = +r[2]);
const T = new SC.Tables(FR, LPY, LPZ, { proj: fr[1][0] });
const x67 = T.fr(67), x71 = T.fr(71), yf = x => Math.round(10700 + (x - x67) * (16250 - 10700) / (x71 - x67));
const APPROX = { on: process.env.APPROX !== '0', ttDeg: 10, ttY0: 11040, rows: [66, 67, 68, 69, 70, 71, 72].filter(f => { try { T.fr(f); return true; } catch (e) { return false; } }).map(fr => ({ fr, yf: yf(T.fr(fr)), deg: 12 })) };
const folder = SC.readFolder(files), R = SC.resolveAll(folder, T, null, { approx: APPROX, rev: null });
// slot rules (v23 RULE loop, rule table from file instead of REV recognition)
const RULE = rulesFile && rulesFile !== '-' ? JSON.parse(fs.readFileSync(rulesFile, 'utf8')) : {};
const panels = R.panels, copies = R.ghosts.filter(g => g.copyOf);
const firstT = re => { for (const p of panels) if (p && re.test(p.name) && p.stiffs) { const st = p.stiffs.find(q => q.prof && q.prof.type === 'T'); if (st) return st.prof; } return null; };
const PROF = { hull: firstT(/-000$/) || { type: 'T', h: 625, bf: 200, tw: 12.5, tf: 25, label: 'T 625x200x12.5x25' } };
for (const p of [...panels, ...copies]) if (p && p.sdd && p.sdd.slots && p.plane && p.plane[0] === 'X') for (const sl of p.sdd.slots) { const Rr = RULE[sl.typ]; if (!Rr) continue;
  const pr = sl.prof && sl.prof.h ? sl.prof : PROF.hull; let Q; try { Q = SP.fromRule(Rr.rule, pr); } catch (e) { continue; }
  const sg = (sl.along[1] || 0) >= 0 ? 1 : -1; let sh = SP.build(Q).map(([u, v]) => [u * sg, v + (sl.shear || 0) * u * sg]); if (sh[0][0] > sh[sh.length - 1][0]) sh.reverse();
  sl.shape = sh; sl.param = { rule: Rr.rule, prof: pr.label || '', fam: Rr.fam, src: Rr.src }; sl.w = Math.max(...sh.map(q => q[0])) - Math.min(...sh.map(q => q[0])); sl.h = Math.max(...sh.map(q => q[1])); }
// canonical dump
const pr = p => p ? { type: p.type, h: p.h, bf: p.bf || 0, tw: p.tw || 0, tf: p.tf || 0, label: p.label } : null;
const pan = p => p && ({ name: p.name, status: p.status, ghost: !!p.ghost, copyOf: p.copyOf || '', plane: p.plane || null, why: p.why || [], notes: p.notes || [], assume: p.assume || [], approx: p.approx || [],
  boundary: p.boundary ? p.boundary.poly || null : null,
  plates: (p.plates || []).map(q => ({ pos: String(q.pos), mat: q.mat, qua: q.qua, msi: q.msi, poly3: q.poly3 })),
  seams: (p.seams || []).map(s => ({ a: s.a, b: s.b })), stiffs: (p.stiffs || []).map(s => ({ name: s.name, a: s.a, b: s.b, down: s.down, prof: pr(s.prof), rev: !!s.rev, qua: s.qua || '' })),
  flanges: (p.flanges || []).map(f => ({ path: f.path, prof: pr(f.prof) })), holes: (p.holes || []).map(h => ({ c: h.c, w: h.w, h: h.h, u: h.u, typ: h.typ })),
  slots: p.sdd ? p.sdd.slots.map(s => ({ c: s.c, inward: s.inward, along: s.along, w: s.w, h: s.h, typ: s.typ, ref: s.ref, prof: pr(s.prof), shear: s.shear, fam: s.param ? s.param.fam : '' })) : [],
  endcuts: p.sdd ? p.sdd.endcuts.map(e => ({ stiff: e.stiff, which: e.which, at: e.at, code: e.code, con: e.con })) : [],
  notches: p.sdd ? p.sdd.notches.map(n => ({ c: n.c, kind: n.kind, size: n.size })) : [], skipped: p.sdd ? p.sdd.skipped : [] });
fs.writeFileSync(out, JSON.stringify({ panels: R.panels.map(pan), ghosts: R.ghosts.map(pan), order: R.order.map(o => ({ n: o.n, name: o.name, ghost: !!o.ghost, cycle: !!o.cycle })) }, null, 1));
console.log('panels', R.panels.length, 'ok', R.panels.filter(p => p.status === 'ok').length, 'ghosts', R.ghosts.length, 'slots', [...panels, ...copies].reduce((s, p) => s + (p.sdd ? p.sdd.slots.length : 0), 0), 'withRule', [...panels, ...copies].reduce((s, p) => s + (p.sdd ? p.sdd.slots.filter(q => q.param).length : 0), 0));
