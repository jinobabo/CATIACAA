// js_dump.js - run the demo JS core (ref/midship_core_v01.js) on every case of cases.json -> js_out.json
const fs = require('fs'), path = require('path');
const C = require(path.join(__dirname, '..', 'ref', 'midship_core_v01.js'));
const cases = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
const out = cases.map(c => {
  const inp = c.preset ? C.preset(c.preset) : c.inp;
  const M = C.build(inp);
  const r = { name: c.name, model: canon(M) };
  if (M.ok) {
    const bp = C.buildPlan(M); bp.generated = 'X'; r.plan = bp; r.csv = C.scantCSV(M);
    const a = C.autoSize(inp); r.auto = { ok: a.ok, log: a.log, props: a.model && a.model.ok ? a.model.props : null };
  }
  return r;
});
fs.writeFileSync(process.argv[3], JSON.stringify(out));
function canon(M) {
  if (!M.ok) return { ok: false, issues: M.issues };
  return { ok: true, issues: M.issues, FRm: M.FRm, webFR: M.webFR, frames: M.frames,
    plates: M.plates.map(p => ({ id: p.id, grp: p.grp, side: p.side, label: p.label || '', pts: p.pts, t: p.t, mat: p.mat, strength: p.strength })),
    stiffs: M.stiffs.map(s => ({ id: s.id, plate: s.plate, prof: s.prof, list: s.list, pr: s.pr, t: s.t })),
    members: M.members.map(m => ({ id: m.id, grp: m.grp, mtype: m.mtype, fr: m.fr, x: m.x, t: m.t || 0, prof: m.prof || '', area: m.area, vol: m.vol == null ? null : m.vol, polys: m.polys || [], boxes: m.boxes || [] })),
    props: M.props, geo: { x0: M.geo.x0, x1: M.geo.x1, yIS: M.geo.yIS, yHS: M.geo.yHS, zHT: M.geo.zHT, zTL: M.geo.zTL, girY: M.geo.girY, strZ: M.geo.strZ } };
}
