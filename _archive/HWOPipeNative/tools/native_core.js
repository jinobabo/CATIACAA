/* ===== HWO REV/DATAL → CATIA Native Piping core (no DOM, no 3D library) =====
   Inputs : design DATAL (PIPE/BRANCH/components, PSPOOL, PPIECE)  +  Spec REV (one CNTB per SPCOMPONENT, name = SPRE-TYPE)
   Output : plan = { refs (part references = REV shape + ports), lines → runs → parts / pipes / connections, checks }
   Tags   : [C] confirmed in data · [D] derived · [E] estimate
   Units  : mm, degrees in output */
const PNC = (() => {
  const C = (typeof CORE !== 'undefined') ? CORE : require('./datal_core.js');
  const RP = (typeof REVP !== 'undefined') ? REVP : require('./revprim.js');
  const { v3, DEG, RAD, r2 } = C;

  /* ---------- small linear algebra (3x3 row-major) ---------- */
  const mmul = (A, B) => { const o = new Array(9); for (let i = 0; i < 3; i++) for (let j = 0; j < 3; j++) o[i * 3 + j] = A[i * 3] * B[j] + A[i * 3 + 1] * B[3 + j] + A[i * 3 + 2] * B[6 + j]; return o; };
  const mv = (A, p) => [A[0] * p[0] + A[1] * p[1] + A[2] * p[2], A[3] * p[0] + A[4] * p[1] + A[5] * p[2], A[6] * p[0] + A[7] * p[1] + A[8] * p[2]];
  const mt = A => [A[0], A[3], A[6], A[1], A[4], A[7], A[2], A[5], A[8]];
  const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]], sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
  const scl = (a, s) => [a[0] * s, a[1] * s, a[2] * s], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
  const crs = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
  const len = a => Math.hypot(a[0], a[1], a[2]), nrm = a => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
  const I3 = [1, 0, 0, 0, 1, 0, 0, 0, 1];
  const perp = d => { const a = Math.abs(d[2]) < 0.9 ? [0, 0, 1] : [1, 0, 0]; return nrm(crs(d, a)); };
  const rd = (x, n = 4) => Math.round(x * 10 ** n) / 10 ** n;

  /* ---------- ORI: "Y is -Y and Z is X 85 Z" → rotation (columns = local X,Y,Z in world) [C syntax] ---------- */
  function parseOri(s) {
    if (!s) return { R: I3.slice(), ok: true, def: true };
    const t = String(s).replace(/\bWRT\b.*$/i, '').trim();
    const cl = t.split(/\s+and\s+/i).map(c => /^([XYZENWSUD])\s+is\s+(.+)$/i.exec(c.trim())).filter(Boolean);
    if (!cl.length) return { R: I3.slice(), ok: false };
    const ax = {}; cl.forEach(m => { const lk = 'XYZ'['XYZ'.indexOf(m[1].toUpperCase())] || { E: 'X', N: 'Y', U: 'Z' }[m[1].toUpperCase()]; const d = C.parseDir(m[2]); if (lk && d) ax[lk] = [d.x, d.y, d.z]; });
    let X = ax.X, Y = ax.Y, Z = ax.Z;
    if (X && Y && !Z) Z = crs(X, Y); else if (Y && Z && !X) X = crs(Y, Z); else if (X && Z && !Y) Y = crs(Z, X);
    else if (!(X && Y && Z)) return { R: I3.slice(), ok: false };
    // orthonormalise (keep the first-named axis exact)
    X = nrm(X); Y = nrm(sub(Y, scl(X, dot(X, Y)))); Z = crs(X, Y);
    return { R: [X[0], Y[0], Z[0], X[1], Y[1], Z[1], X[2], Y[2], Z[2]], ok: true };
  }

  /* ---------- REV → part library ---------- */
  const TYPEOF = s => (/-([A-Z]{3,4})$/.exec(s) || [])[1] || '';
  const keyOf = name => String(name).replace(/-[A-Z]{3,4}$/, '').toUpperCase();
  const boreOf = spre => { const m = /-(\d+)(?:X(\d+))?-[^-/]*$/i.exec(spre || '') || /_(\d+)x(\d+)/i.exec(spre || ''); return m ? +m[1] : NaN; };
  function primBox(p) {                      // local AABB of a primitive in the component frame
    const b = p.bb, o = [Infinity, Infinity, Infinity, -Infinity, -Infinity, -Infinity];
    for (let i = 0; i < 8; i++) { const c = [b[i & 1 ? 3 : 0], b[i & 2 ? 4 : 1], b[i & 4 ? 5 : 2]]; const w = add(mv(p.R, c), p.t); for (let k = 0; k < 3; k++) { o[k] = Math.min(o[k], w[k]); o[k + 3] = Math.max(o[k + 3], w[k]); } }
    return o;
  }
  const degenerate = p => p.k !== 11 && p.P && p.P.every(x => Math.abs(x) < 1e-6) || (p.k !== 11 && (p.bb[3] - p.bb[0]) + (p.bb[4] - p.bb[1]) + (p.bb[5] - p.bb[2]) < 1e-6);
  function libFromRev(file, text) {
    const m = RP.parse(text), out = [];
    const specOf = (n, i) => { let x = n.parent; while (x >= 0 && m.nodes[x].depth > 2) x = m.nodes[x].parent; return x >= 0 ? m.nodes[x].name : ''; };
    m.nodes.forEach((n, i) => {
      if (!n.prims.length || n.depth < 3) return;
      const P0 = n.pos, prims = [], lines = []; let nFacet = 0, nDeg = 0;
      n.prims.forEach(p => {
        const q = { k: p.k, R: p.R.map(x => rd(x, 6)), t: sub(p.t, P0).map(x => rd(x, 4)), bb: p.bb, P: p.P, polys: p.polys, obst: p.kw !== 'PRIM' };
        if (p.k === 10) { lines.push(q); return; }
        if (degenerate(q)) { nDeg++; return; }
        if (p.k === 11) nFacet++;
        prims.push(q);
      });
      out.push(makeRef(keyOf(n.name), TYPEOF(n.name), file, specOf(n, i), prims, lines, { nFacet, nDeg, samplePos: P0, colr: m.colr[n.mat] }));
    });
    return { head: m.head, refs: out };
  }
  function makeRef(key, type, file, spec, prims, lines, info) {
    const box = [Infinity, Infinity, Infinity, -Infinity, -Infinity, -Infinity];
    prims.forEach(p => { const b = primBox(p); for (let k = 0; k < 3; k++) { box[k] = Math.min(box[k], b[k]); box[k + 3] = Math.max(box[k + 3], b[k + 3]); } });
    // axial extent: an OBST/Line primitive lying on the local X axis through the origin = P1–P2 distance [D: flange 0..9 = 142NM-EG107 공제 9]
    let ax = null, axSrc = '';
    lines.forEach(l => {   // RVM Line: centre-line along local Z of the primitive, half length = bbox z extent / 2
      const dz = nrm([l.R[2], l.R[5], l.R[8]]), hl = (l.bb[5] - l.bb[2]) / 2, c = add(mv(l.R, [0, 0, (l.bb[5] + l.bb[2]) / 2]), l.t);
      if (Math.abs(Math.abs(dz[0]) - 1) < 1e-4 && Math.abs(c[1]) < 0.5 && Math.abs(c[2]) < 0.5 && hl > 0.25) { const x0 = c[0] - hl, x1 = c[0] + hl; if (x0 < 0.5 && x1 > -0.5 && (!ax || x1 - x0 > ax[1] - ax[0])) ax = [x0, x1]; } });
    if (ax) axSrc = 'REV 축선(P1–P2)';
    else if (isFinite(box[0])) { ax = [Math.min(box[0], 0), Math.max(box[3], 0)]; axSrc = 'REV 형상 X 범위'; }
    else { ax = [0, 0]; axSrc = '형상 없음'; }
    const tor = prims.find(p => p.k === 4);           // CircTorus: P = [centre-line radius, tube radius, angle(rad)]
    const R = { key, type, file, spec, prims, lines, box: isFinite(box[0]) ? box.map(x => rd(x, 3)) : null, ax: ax.map(x => rd(x, 3)), axSrc, bore: boreOf(key), info,
      torus: tor ? { R: tor.P[0], r: tor.P[1], ang: DEG(tor.P[2]) } : null };
    R.od = tor ? rd(2 * tor.P[1], 3) : null;
    return R;
  }

  /* ---------- library (all REV) ---------- */
  function library(revFiles) {
    const map = new Map(), dup = [], heads = [];
    revFiles.forEach(f => { try { const L = libFromRev(f.name, f.text); heads.push({ file: f.name, head: L.head, n: L.refs.length }); L.refs.forEach(r => { if (map.has(r.key)) dup.push(r.key); else map.set(r.key, r); }); } catch (e) { heads.push({ file: f.name, err: e.message }); } });
    // pipe OD per spec+bore from torus tube radius (ELBO/BEND) [D]
    const od = new Map(); map.forEach(r => { if (r.od && r.type === 'ELBO' && !isNaN(r.bore)) { const k = r.spec.replace(/^.*-SPEC-/, '/') + '|' + r.bore; if (!od.has(k)) od.set(k, r.od); const k2 = '*|' + r.bore; if (!od.has(k2)) od.set(k2, r.od); } });
    return { map, dup, heads, od };
  }
  function odFor(lib, spec, bore) { return (lib && (lib.od.get(spec + '|' + bore) || lib.od.get('*|' + bore))) || C.ASSUME.od(bore); }
  const odSrc = (lib, spec, bore) => lib && lib.od.get(spec + '|' + bore) ? 'REV 엘보/벤드 관경 (같은 Spec)' : lib && lib.od.get('*|' + bore) ? 'REV 엘보/벤드 관경 (다른 Spec)' : 'Bore→OD 표 [E]';

  /* ---------- route helpers (on CORE branch model B.R) ---------- */
  function pointAt(R, s) {                    // developed length s → point & tangent
    for (const st of R.sStr) {
      const L = Math.max(st.len, 0);
      if (s <= st.s0 + L + 1e-6) { const t = Math.max(0, s - st.s0); const d = R.u[st.i]; return { p: [st.from.x + d.x * t, st.from.y + d.y * t, st.from.z + d.z * t], d: [d.x, d.y, d.z] }; }
      const bd = R.bends.find(b => b.k === st.i + 1);
      if (bd && s <= bd.s1 + 1e-6) { const f = bd.arc > 0 ? (s - bd.s0) / bd.arc * bd.th : 0; const O = bd.O, a = bd.a, n = bd.n;
        const p = [O.x - n.x * bd.R * Math.cos(f) + a.x * bd.R * Math.sin(f), O.y - n.y * bd.R * Math.cos(f) + a.y * bd.R * Math.sin(f), O.z - n.z * bd.R * Math.cos(f) + a.z * bd.R * Math.sin(f)];
        const d = nrm([a.x * Math.cos(f) + n.x * Math.sin(f), a.y * Math.cos(f) + n.y * Math.sin(f), a.z * Math.cos(f) + n.z * Math.sin(f)]); return { p, d }; }
    }
    const last = R.sStr[R.sStr.length - 1], d = R.u[last.i]; return { p: [last.to.x, last.to.y, last.to.z], d: [d.x, d.y, d.z] };
  }

  /* ---------- plan ---------- */
  const PARTLESS = new Set(['BEND']);            // pipe bends become nodes of the rigid pipe
  const NOGEOM = new Set(['WELD', 'ATTA']);       // zero-length markers (no part) [D]
  function plan(designFiles, revFiles, opt = {}) {
    const lib = library(revFiles);
    C.HOOK.radius = c => { if (c.type !== 'ELBO') return null; const r = lib.map.get(String(c.spre || '').toUpperCase()); return r && r.torus && r.torus.R > 0 ? { R: r.torus.R, src: 'REV 엘보 반경' } : null; };
    const lines = [], files = [];
    try { designFiles.forEach(f => { try { const m = C.model({ name: f.name, path: f.path || f.name }, f.text); files.push({ file: f.name, path: f.path || f.name, pipes: m.pipes.length, warn: m.warn }); lines.push(...m.pipes); } catch (e) { files.push({ file: f.name, err: e.message }); } }); } finally { C.HOOK.radius = null; }
    // Spec 견본 DATAL(ZONE /PIPE-SPEC-LINE, REV를 만든 원본)은 설계 배관이 아님 → 제외하고 보고 [C: pipeSpecData.txt]
    const sample = lines.filter(L => /^\/PIPE-SPEC-/i.test(L.name));
    if (sample.length) { const fs = new Set(sample.map(L => L.file)); files.forEach(f => { if (fs.has(f.path || f.file) || fs.has(f.file)) f.note = `Spec 견본 ${sample.filter(L => L.file === (f.path || f.file) || L.file === f.file).length}개 제외`; }); }
    const keep = lines.filter(L => !/^\/PIPE-SPEC-/i.test(L.name)); lines.length = 0; lines.push(...keep);
    C.finalize(lines);
    const refs = new Map(), used = new Map();
    const refFor = (key, variant, mk) => { const id = key + (variant ? '#' + variant : ''); if (!refs.has(id)) { const r = mk(); r.id = id; r.n = 0; refs.set(id, r); } const r = refs.get(id); r.n++; return r; };
    const out = { schema: 'HWO.PipeNative.Plan/1.0', created: new Date().toISOString(), files, revHeads: lib.heads, lines: [], refs: [], stats: {} };
    lines.forEach(L => {
      const PL = { lineId: L.name, file: L.file, spec: L.spec, bore: L.bore, status: L.status, zone: L.zone, unit: L.unit, attrs: pickAttrs(L.attrs), spools: L.spools, runs: [], issues: L.issues.slice(), pieceChk: [] };
      L.branches.forEach(B => { const run = buildRun(B, L, lib, refFor, used); PL.runs.push(run); PL.issues.push(...run.issues); });
      PL.pieceChk = checkPieces(L, PL);
      const all = [].concat(PL.issues, PL.pieceChk.filter(x => x.status !== 'INFO').map(x => [x.status, 'piece']));
      PL.status = all.some(x => x[0] === 'NG') ? 'NG' : all.some(x => x[0] === 'WARN') ? 'WARN' : 'OK';
      out.lines.push(PL);
    });
    // connections across lines (HREF / TREF → head / tail of other branch) [D]
    const ends = new Map(); out.lines.forEach(PL => PL.runs.forEach(r => { ends.set(r.branch.toUpperCase() + ' HEAD', r.headItem); ends.set(r.branch.toUpperCase() + ' TAIL', r.tailItem); ends.set(r.branch.toUpperCase(), r.headItem); }));
    out.lines.forEach(PL => PL.runs.forEach(r => r.xconn.forEach(x => { const t = ends.get(x.ref.toUpperCase() + (x.end ? ' ' + x.end : '')) || ends.get(x.ref.toUpperCase()); x.target = t || null; x.internal = !!t; })));
    out.refs = [...refs.values()].map(r => ({ id: r.id, key: r.key, type: r.type, spec: r.spec, file: r.file, bore: r.bore, n: r.n, src: r.src, axSrc: r.axSrc, ax: r.ax, box: r.box, od: r.od, ports: r.ports, ops: r.ops, prims: r.prims, nFacet: (r.info && r.info.nFacet) || 0, nDeg: (r.info && r.info.nDeg) || 0, issues: r.issues || [] }));
    const S = out.stats; S.lines = out.lines.length; S.runs = out.lines.reduce((a, L) => a + L.runs.length, 0);
    S.parts = out.lines.reduce((a, L) => a + L.runs.reduce((b, r) => b + r.parts.length, 0), 0); S.pipes = out.lines.reduce((a, L) => a + L.runs.reduce((b, r) => b + r.pipes.length, 0), 0);
    S.refs = out.refs.length; S.refsRev = out.refs.filter(r => r.src === 'REV').length; S.conn = out.lines.reduce((a, L) => a + L.runs.reduce((b, r) => b + r.conns.length, 0), 0);
    S.ops = out.refs.reduce((a, r) => a + r.ops.length, 0); S.facetEnv = out.refs.reduce((a, r) => a + r.ops.filter(o => o.op === 'ENV').length, 0);
    S.ok = out.lines.filter(L => L.status === 'OK').length; S.warn = out.lines.filter(L => L.status === 'WARN').length; S.ng = out.lines.filter(L => L.status === 'NG').length;
    out.lib = lib;
    return out;
  }
  const pickAttrs = a => Object.entries(a || {}).filter(([k, v]) => ['BORE', 'PSPE', 'TEMP', 'PRES', 'DUTY', 'LNTP', 'INSC', 'PTSP', 'DSCO', 'MDSYSF', ':USERMOD'].includes(k) && v && !/unset/i.test(v)).map(([k, v]) => [k, C.unq(v)]);

  function buildRun(B, L, lib, refFor, used) {
    const run = { branch: B.name, short: B.short, bore: B.bore, hcon: B.hcon, tcon: B.tcon, issues: B.issues.slice(), parts: [], pipes: [], markers: [], conns: [], items: [], xconn: [], od: null, odSrc: '', route: null };
    if (B.href) run.xconn.push({ k: 'HREF', ref: B.href, at: 'HEAD', end: '' });
    if (B.tref) run.xconn.push({ k: 'TREF', ref: B.tref, at: 'TAIL', end: (/\b(HEAD|TAIL)\b/i.exec(B.attrs.TREF || '') || [])[1] || '' });
    if (!B.R) return run;
    const R = B.R, spec = L.spec;
    run.od = odFor(lib, spec, B.bore); run.odSrc = odSrc(lib, spec, B.bore);
    run.route = { P: R.P.map(p => p.arr().map(x => rd(x, 3))), dev: rd(R.dev, 3), bends: R.bends.map(b => ({ k: b.k, R: rd(b.R, 3), deg: rd(b.deg, 4), Rsrc: b.Rsrc, comp: b.comp ? b.comp.id : null })) };
    // 1) parts with occupied interval on the developed route
    const occ = [];
    B.comps.forEach(c => {
      if (PARTLESS.has(c.type)) { if (c.type === 'BEND' && !c.bend) run.issues.push(['WARN', `${c.id}: 경로 코너와 맞지 않음`]); return; }
      if (c.s == null) { run.issues.push(['WARN', `${c.id}: POS 없음 → 배치 안 함`]); return; }
      const key = String(c.spre || '').toUpperCase(), lr = lib.map.get(key), ori = parseOri(c.ori);
      if (c.ori && !ori.ok) run.issues.push(['WARN', `${c.id}: ORI 해석 실패 (${c.ori}) → 단위 행렬`]);
      const pos = c.pos.slice();
      let lo, hi, ref, ports, dir, pLo = 'P1', pHi = 'P2';
      if ((c.type === 'ELBO') && c.bend) {                       // elbow = corner fitting: ports at the tangent points
        const bd = c.bend; lo = bd.s0; hi = bd.s1;
        const same = lr && lr.torus && Math.abs(lr.torus.ang - bd.deg) < 0.05 && Math.abs(lr.torus.R - bd.R) < 0.05;
        ref = refFor(key, same ? '' : 'A' + r2(bd.deg) + 'R' + r2(bd.R), () => elbowRef(key, lr, bd, B.bore, run.od));
        if (lr && lr.torus && Math.abs(lr.torus.R - bd.R) > 0.5) run.issues.push(['WARN', `${c.id}: REV 엘보 반경 ${r2(lr.torus.R)} ≠ 경로 반경 ${r2(bd.R)} (${bd.Rsrc})`]);
      } else {
        if (NOGEOM.has(c.type)) { run.markers.push({ id: `${B.short}/${c.id}`, type: c.rawType, spre: c.spre, s: rd(c.s, 3), pos: c.pos.map(x => rd(x, 3)) }); return; }
        ref = refFor(key, '', () => inlineRef(key, lr, c));
        const Xw = mv(ori.R, [1, 0, 0]), d = pointAt(R, c.s).d, sgn = dot(Xw, d) >= 0 ? 1 : -1;
        const a = ref.ax[0], b = ref.ax[1];
        lo = sgn > 0 ? c.s + a : c.s - b; hi = sgn > 0 ? c.s + b : c.s - a; if (sgn < 0) { pLo = 'P2'; pHi = 'P1'; }   // 역방향 배치 → 경로 상류 쪽이 P2
        if (Math.abs(dot(Xw, d)) < 0.99) run.issues.push(['WARN', `${c.id}: 부품 X축이 배관 방향과 ${r2(DEG(Math.acos(Math.min(1, Math.abs(dot(Xw, d))))))}° 어긋남`]);
      }
      if (!lr) run.issues.push(['WARN', `${c.id}: REV에 ${c.spre || '(SPRE 없음)'} 없음 → 형상·길이 가정`]);
      const part = { id: `${B.short}/${c.id}`, comp: c.id, type: c.rawType, spre: c.spre, ref: ref.id, pos: pos.map(x => rd(x, 3)), R: ori.R.map(x => rd(x, 6)), oriDef: !!ori.def, s: rd(c.s, 3), lo: rd(lo, 3), hi: rd(hi, 3), iso: c.iso, src: lr ? 'REV' : 'ASSUME', pLo, pHi };
      // elbow placement frame = local frame of the generated elbow ref (corner at origin, legs -X / +Y) [D]
      if (c.type === 'ELBO' && c.bend) { const bd = c.bend; const X = [-bd.a.x, -bd.a.y, -bd.a.z]; const b2 = R.u[bd.k]; const Y = [b2.x, b2.y, b2.z]; const Z = nrm(crs(X, Y)); const Y2 = crs(Z, X); part.R = [X[0], Y2[0], Z[0], X[1], Y2[1], Z[1], X[2], Y2[2], Z[2]].map(x => rd(x, 6)); part.pos = bd.C.arr().map(x => rd(x, 3)); part.frame = 'route'; }
      run.parts.push(part); occ.push({ lo, hi, part });
    });
    occ.sort((x, y) => x.lo - y.lo);
    for (let i = 1; i < occ.length; i++) if (occ[i].lo < occ[i - 1].hi - 0.5) run.issues.push(['NG', `${occ[i - 1].part.comp}와 ${occ[i].part.comp} 겹침 ${r2(occ[i - 1].hi - occ[i].lo)} mm`]);
    // 2) pipes = gaps between parts (rigid pipe: start, BEND corners, end) [D: PPIECE와 같은 단위]
    const gaps = []; let cur = 0, prev = null;
    const tiny = (a, b, g) => g < 20 && ((a && a.part.src !== 'REV') || (b && b.part.src !== 'REV'));   // REV 없는 부품 사이 짧은 틈은 Pipe로 보지 않음 [E]
    occ.forEach(o => { if (o.lo - cur > 0.5 && !tiny(prev, o, o.lo - cur)) gaps.push({ s0: cur, s1: o.lo, from: prev, to: o }); cur = Math.max(cur, o.hi); prev = o; });
    if (R.dev - cur > 0.5 && !tiny(prev, null, R.dev - cur)) gaps.push({ s0: cur, s1: R.dev, from: prev, to: null });
    gaps.forEach((g, gi) => {
      const pts = [], A = pointAt(R, g.s0), Z = pointAt(R, g.s1);
      pts.push({ p: A.p.map(x => rd(x, 3)), r: 0 });
      R.bends.forEach(bd => { if (bd.s0 >= g.s0 - 0.01 && bd.s1 <= g.s1 + 0.01 && bd.th > 1e-6) pts.push({ p: bd.C.arr().map(x => rd(x, 3)), r: rd(bd.R, 3), deg: rd(bd.deg, 4), comp: bd.comp ? bd.comp.id : null }); else if (bd.s0 < g.s1 && bd.s1 > g.s0 && !(bd.s0 >= g.s0 - 0.01 && bd.s1 <= g.s1 + 0.01)) run.issues.push(['NG', `Pipe ${gi + 1}: Bend ${bd.comp ? bd.comp.id : bd.k}가 부품과 겹침`]); });
      pts.push({ p: Z.p.map(x => rd(x, 3)), r: 0 });
      const act = []; let ps = g.s0, prevN = null;
      R.bends.filter(bd => bd.s0 >= g.s0 - 0.01 && bd.s1 <= g.s1 + 0.01 && bd.th > 1e-6).forEach(bd => { const n = bd.a.cross(R.u[bd.k]); act.push([rd(bd.s0 - ps, 3), prevN ? rd(DEG(prevN.angleTo(n)), 3) : 0, rd(bd.deg, 4)]); ps = bd.s1; prevN = n; });
      const cl = [], brk = [g.s0]; R.bends.forEach(bd => { if (bd.s1 > g.s0 && bd.s0 < g.s1 && bd.arc > 0) for (let k = 0; k <= 12; k++) brk.push(bd.s0 + bd.arc * k / 12); }); brk.push(g.s1);
      brk.filter(x => x >= g.s0 - 1e-6 && x <= g.s1 + 1e-6).sort((x, y) => x - y).forEach(x => cl.push(pointAt(R, x).p.map(v => rd(v, 2))));
      run.pipes.push({ cl, id: `${B.short}/PIPE ${gi + 1}`, od: run.od, s0: rd(g.s0, 3), s1: rd(g.s1, 3), cut: rd(g.s1 - g.s0, 3), pts, act, last: rd(g.s1 - ps, 3), dirA: A.d.map(x => rd(x, 6)), dirZ: Z.d.map(x => rd(x, 6)) });
      g.pipe = run.pipes[run.pipes.length - 1];
    });
    // 3) ordered items and connections
    const items = [...occ.map(o => ({ s: o.lo, kind: 'part', o })), ...gaps.map(g => ({ s: g.s0, kind: 'pipe', g }))].sort((a, b) => a.s - b.s);
    run.items = items.map(x => x.kind === 'part' ? x.o.part.id : x.g.pipe.id);
    for (let i = 0; i + 1 < items.length; i++) {
      const a = items[i], b = items[i + 1];
      const ea = a.kind === 'part' ? { id: a.o.part.id, port: a.o.part.pHi, at: a.o.hi } : { id: a.g.pipe.id, port: 'End2', at: a.g.s1 };
      const eb = b.kind === 'part' ? { id: b.o.part.id, port: b.o.part.pLo, at: b.o.lo } : { id: b.g.pipe.id, port: 'End1', at: b.g.s0 };
      const gap = eb.at - ea.at;
      run.conns.push({ a: ea.id + '.' + ea.port, b: eb.id + '.' + eb.port, gap: rd(gap, 3) });
      if (Math.abs(gap) > 0.5) run.issues.push(['WARN', `${ea.id} – ${eb.id} 사이 간격 ${r2(gap)} mm`]);
    }
    const first = items[0], last = items[items.length - 1];
    run.headItem = first ? (first.kind === 'part' ? first.o.part.id + '.' + first.o.part.pLo : first.g.pipe.id + '.End1') : null;
    run.tailItem = last ? (last.kind === 'part' ? last.o.part.id + '.' + last.o.part.pHi : last.g.pipe.id + '.End2') : null;
    // world ports of each part (for preview + validation of ref ports)
    run.parts.forEach(pt => { const o = occ.find(x => x.part === pt); const A = pointAt(R, o.lo), Zp = pointAt(R, o.hi); pt.portsW = [{ n: pt.pLo, p: A.p.map(x => rd(x, 3)), d: scl(A.d, -1).map(x => rd(x, 6)) }, { n: pt.pHi, p: Zp.p.map(x => rd(x, 3)), d: Zp.d.map(x => rd(x, 6)) }]; });
    return run;
  }

  /* ---------- reference builders (shape ops + ports in the part's local frame) ---------- */
  function inlineRef(key, lr, c) {
    const r = { key, type: lr ? lr.type : c.rawType.slice(0, 4), spec: lr ? lr.spec : '', file: lr ? lr.file : '', bore: lr ? lr.bore : boreOf(key), src: lr ? 'REV' : 'ASSUME', issues: [] };
    if (lr) { Object.assign(r, { prims: lr.prims, ax: lr.ax, axSrc: lr.axSrc, box: lr.box, od: lr.od, info: lr.info }); }
    else Object.assign(r, { prims: [], ax: [0, 0], axSrc: 'REV 없음 → 길이 0 [E]', box: null, od: null, info: {} });
    r.ports = [{ n: 'P1', p: [r.ax[0], 0, 0], d: [-1, 0, 0], u: [0, 0, 1] }, { n: 'P2', p: [r.ax[1], 0, 0], d: [1, 0, 0], u: [0, 0, 1] }];
    if (r.type === 'TEE' && r.box) r.ports.push({ n: 'P3', p: [0, rd(r.box[4], 3), 0], d: [0, 1, 0], u: [0, 0, 1], est: true });
    r.ops = shapeOps(r.prims, r.issues);
    return r;
  }
  function elbowRef(key, lr, bd, bore, od) {
    // corner at origin, arrive leg along -X, leave leg along +Y (AVEVA REV elbow: torus centre (-R, +R)) [C: JACA3 ESR4]
    const Rb = bd.R, th = bd.th, tub = (lr && lr.torus ? lr.torus.r : od / 2);
    const tl = Rb * Math.tan(th / 2);
    // in the local frame: X = −(arrive direction)  so arrive point = (tl, 0, 0); leave direction d2 = rotate(−X) by th toward +Y
    const a = [-1, 0, 0], b = [-Math.cos(th), Math.sin(th), 0];
    const T1 = scl(a, -tl), T2 = scl(b, tl), n = nrm(sub(b, scl(a, dot(a, b)))), O = add(T1, scl(n, Rb));
    const r = { key, type: 'ELBO', spec: lr ? lr.spec : '', file: lr ? lr.file : '', bore, src: lr ? 'REV' : 'ASSUME', issues: [], axSrc: lr ? 'REV 토러스 관경 + 경로 각도' : '관경 가정 [E]', ax: [0, 0], box: null, od: rd(2 * tub, 3), info: lr ? lr.info : {} };
    // torus as REV-style primitive: local torus frame: centre O, plane XY, start at T1
    const ang0 = Math.atan2(T1[1] - O[1], T1[0] - O[0]);
    const Rt = [Math.cos(ang0), -Math.sin(ang0), 0, Math.sin(ang0), Math.cos(ang0), 0, 0, 0, 1];
    const sweep = Math.sign(crs(sub(T1, O), sub(T2, O))[2]) >= 0 ? 1 : -1;
    const Rt2 = sweep > 0 ? Rt : mmul(Rt, [1, 0, 0, 0, -1, 0, 0, 0, -1]);
    r.prims = [{ k: 4, R: Rt2.map(x => rd(x, 6)), t: O.map(x => rd(x, 4)), P: [Rb, tub, th], bb: [0, 0, -tub, Rb + tub, Rb + tub, tub] }];
    r.ports = [{ n: 'P1', p: T1.map(x => rd(x, 4)), d: [1, 0, 0], u: [0, 0, 1] }, { n: 'P2', p: T2.map(x => rd(x, 4)), d: b.map(x => rd(x, 6)), u: [0, 0, 1] }];
    r.ops = shapeOps(r.prims, r.issues);
    return r;
  }

  /* ---------- REV primitive → native shape operation (Shaft = revolve closed profile, Pad = extrude polygon) [D] ---------- */
  const SEG = 1;   // profiles are exact (line segments only); arcs use 'ARC' via sampled points for dishes
  function shapeOps(prims, issues) {
    const ops = [];
    prims.forEach((p, i) => {
      const W = q => add(mv(p.R, q), p.t), Wd = q => nrm(mv(p.R, q));
      const P = p.P || [];
      switch (p.k) {
        case 8: { const [r, h] = P; if (!(r > 0 && h > 0)) break;                                       // Cylinder: radius, height (centred on origin) [C: v02 뷰어 bbox 일치]
          ops.push(rev(W([0, 0, -h / 2]), Wd([0, 0, 1]), Wd([1, 0, 0]), [[0, 0], [r, 0], [r, h], [0, h]], 360, 'CYL')); break; }
        case 7: { const [rb, rt, h, ox, oy] = P; if (!(h > 0) || !(rb > 0 || rt > 0)) break;              // Snout: rBottom, rTop, height, x/y offset of top vs bottom
          if (Math.abs(ox) > 1e-6 || Math.abs(oy) > 1e-6) { ops.push(loftOp(W, rb, rt, h, ox, oy)); break; }
          ops.push(rev(W([0, 0, -h / 2]), Wd([0, 0, 1]), Wd([1, 0, 0]), [[0, 0], [rb, 0], [rt, h], [0, h]], 360, 'SNOUT')); break; }
        case 4: { const [Rc, rt, ang] = P; if (!(rt > 0) || !(ang > 0)) break;                            // CircTorus: centre-line radius, tube radius, angle (rad); axis local Z, starts on +X
          const prof = []; for (let k = 0; k < 24; k++) { const f = k / 24 * 2 * Math.PI; prof.push([Rc + rt * Math.cos(f), rt * Math.sin(f)]); }
          ops.push(rev(W([0, 0, 0]), Wd([0, 0, 1]), Wd([1, 0, 0]), prof, DEG(ang), 'TORUS')); break; }
        case 3: { const [ri, ro, h, ang] = P; if (!(ro > ri) || !(h > 0)) break;                          // RectTorus: rInside, rOutside, height, angle
          ops.push(rev(W([0, 0, 0]), Wd([0, 0, 1]), Wd([1, 0, 0]), [[ri, -h / 2], [ro, -h / 2], [ro, h / 2], [ri, h / 2]], DEG(ang), 'RTORUS')); break; }
        case 2: { const [x, y, z] = P; if (!(x > 0 && y > 0 && z > 0)) break;                             // Box (centred)
          ops.push(ext([W([-x / 2, -y / 2, -z / 2]), W([x / 2, -y / 2, -z / 2]), W([x / 2, y / 2, -z / 2]), W([-x / 2, y / 2, -z / 2])], Wd([0, 0, 1]), z, 'BOX')); break; }
        case 1: { const [bx, by, tx, ty, ox, oy, h] = P; if (!(h > 0)) break;                             // Pyramid: bottom x/y, top x/y, offset x/y, height → LOFT of two rectangles
          const rc = (cx, cy, hx, hy, z) => [[cx - hx, cy - hy, z], [cx + hx, cy - hy, z], [cx + hx, cy + hy, z], [cx - hx, cy + hy, z]].map(W).map(v => v.map(x => rd(x, 4)));
          ops.push({ op: 'LOFT', tag: 'PYRAMID', a: rc(-ox / 2, -oy / 2, bx / 2, by / 2, -h / 2), b: rc(ox / 2, oy / 2, tx / 2, ty / 2, h / 2) }); break; }
        case 5: { const [rb, h] = P; if (!(rb > 0 && h > 0)) break;                                       // EllipDish: base radius, height (base at z=0)
          const prof = [[0, 0]]; for (let k = 0; k <= 12; k++) { const f = k / 12 * Math.PI / 2; prof.push([rb * Math.cos(f), h * Math.sin(f)]); } prof[prof.length - 1][0] = 0;
          ops.push(rev(W([0, 0, 0]), Wd([0, 0, 1]), Wd([1, 0, 0]), prof, 360, 'EDISH')); break; }
        case 6: { const [rb, h] = P; if (!(rb > 0 && h > 0)) break;                                       // SphereDish: base radius, height
          const Rs = (rb * rb + h * h) / (2 * h), fm = Math.acos(Math.max(-1, Math.min(1, 1 - h / Rs))), prof = [[0, 0]];
          for (let k = 0; k <= 12; k++) { const f = fm * (1 - k / 12); prof.push([Rs * Math.sin(f), h - Rs + Rs * Math.cos(f)]); }
          ops.push(rev(W([0, 0, 0]), Wd([0, 0, 1]), Wd([1, 0, 0]), prof, 360, 'SDISH')); break; }
        case 9: { const r = P[0] / 2; if (!(r > 0)) break; const prof = [[0, -r]];                       // Sphere: diameter
          for (let k = 1; k < 24; k++) { const f = -Math.PI / 2 + k / 24 * Math.PI; prof.push([r * Math.cos(f), r * Math.sin(f)]); } prof.push([0, r]);
          ops.push(rev(W([0, 0, 0]), Wd([0, 0, 1]), Wd([1, 0, 0]), prof, 360, 'SPHERE')); break; }
        case 11: { const b = primBox(p); ops.push({ op: 'ENV', tag: 'FACET', min: b.slice(0, 3).map(x => rd(x, 3)), max: b.slice(3).map(x => rd(x, 3)), faces: p.polys.length }); break; }
        default: issues.push(`Primitive ${p.k} 미지원`);
      }
    });
    return ops;
  }
  // REV op: origin o, axis a (revolution axis), radial direction e (profile plane = span(a, e)); profile [radius, height]
  function rev(o, a, e, prof, angle, tag, offAxis) {
    return { op: 'REV', tag, o: o.map(x => rd(x, 4)), a: a.map(x => rd(x, 6)), e: e.map(x => rd(x, 6)), prof: prof.map(([r, h]) => [rd(r, 4), rd(h, 4)]), ang: rd(angle, 4) };
  }
  function ext(poly, dir, h, tag) { return { op: 'EXT', tag, poly: poly.map(v => v.map(x => rd(x, 4))), d: dir.map(x => rd(x, 6)), h: rd(h, 4) }; }
  function loftOp(W, rb, rt, h, ox, oy) {
    const ring = (r, z, x0, y0) => { const o = []; for (let k = 0; k < 24; k++) { const f = k / 24 * 2 * Math.PI; o.push(W([x0 + r * Math.cos(f), y0 + r * Math.sin(f), z]).map(x => rd(x, 4))); } return o; };
    return { op: 'LOFT', tag: 'ESNOUT', a: ring(rb, -h / 2, -ox / 2, -oy / 2), b: ring(rt, h / 2, ox / 2, oy / 2) };
  }

  /* ---------- PPIECE check (DATAL fabrication data vs. computed pipes) ---------- */
  function checkPieces(L, PL) {
    const pipes = []; PL.runs.forEach(r => r.pipes.forEach(p => pipes.push(p)));
    const used = new Set(), res = [];
    const pcs = L.pieces.filter(pp => !isNaN(pp.cut) || !isNaN(pp.fin) || pp.bendAct.length);
    pcs.sort((a, b) => (isNaN(a.cut) && !a.bendAct.length ? 1 : 0) - (isNaN(b.cut) && !b.bendAct.length ? 1 : 0));   // cut/bend data first, fin-only last
    pcs.forEach(pp => {
      const nb = Math.floor(pp.bendAct.length / 3); let best = null;
      pipes.forEach((p, j) => { if (used.has(j)) return; const ref = !isNaN(pp.cut) ? pp.cut : !isNaN(pp.fin) ? pp.fin : p.cut; const sc = Math.abs(ref - p.cut) + (nb === p.act.length ? 0 : 5000); if (!best || sc < best.sc) best = { j, sc, p }; });
      if (!best) { res.push({ pp: pp.name, status: 'WARN', rows: [['대응 Pipe', '없음', '', 'WARN']] }); return; }
      used.add(best.j); const p = best.p, rows = [];
      if (nb !== p.act.length) rows.push(['Bend 수', String(p.act.length), String(nb), 'NG']);
      for (let i = 0; i < nb && i < p.act.length; i++) {
        const t = pp.bendAct.slice(i * 3, i * 3 + 3), c = p.act[i];
        rows.push([`Feed ${i + 1}`, r2(c[0]), String(t[0]), Math.abs(c[0] - t[0]) <= 0.15 ? 'OK' : 'NG']);
        if (i > 0) { const fr = Math.abs(t[1]) % 360, fileRot = Math.min(fr, 360 - fr); rows.push([`Rotation ${i + 1}`, r2(c[1]) + '°', String(t[1]), Math.abs(c[1] - fileRot) <= 0.1 ? 'OK' : 'NG']); }
        rows.push([`Bend ${i + 1}`, r2(c[2]) + '°', String(t[2]), Math.abs(c[2] - t[2]) <= 0.05 ? 'OK' : 'NG']);
      }
      if (!isNaN(pp.cut)) rows.push(['Cut length', r2(p.cut), String(pp.cut), Math.abs(p.cut - pp.cut) <= 1.0 ? 'OK' : 'NG']);
      else if (!isNaN(pp.fin)) rows.push(['Fin length', r2(p.cut), String(pp.fin), Math.abs(p.cut - pp.fin) <= 1.0 ? 'OK' : 'INFO']);   // Fin = 완성 길이(소켓 삽입·용접 여유 포함 가능) → 참고
      res.push({ pp: pp.name, pipe: p.id, status: rows.some(r => r[3] === 'NG') ? 'NG' : rows.some(r => r[3] === 'INFO') ? 'INFO' : 'OK', rows });
    });
    return res;
  }

  /* ---------- exports ---------- */
  const TAB = '\t', cl = s => String(s == null ? '' : s).replace(/[\t\r\n]+/g, ' ');
  const f6 = a => a.map(x => (+x).toFixed(6)).join(TAB), f4 = a => a.map(x => (+x).toFixed(4)).join(TAB);
  function toHNB(P) {     // line-oriented, tab-separated build script read by the CAA builder (HWOPipeNativeCore) — mm / deg
    const o = ['HWOPN' + TAB + '1' + TAB + 'mm' + TAB + P.created];
    P.refs.forEach(r => {
      o.push(['REF', r.id, r.type, cl(r.spec), isNaN(r.bore) ? 0 : r.bore, r.od || 0, r.src, cl(r.file)].join(TAB));
      r.ops.forEach(op => {
        if (op.op === 'REV') o.push(['OP', 'REV', op.tag, f4(op.o), f6(op.a), f6(op.e), (+op.ang).toFixed(4), op.prof.length, op.prof.map(f4).join(TAB)].join(TAB));
        else if (op.op === 'EXT') o.push(['OP', 'EXT', op.tag, f6(op.d), (+op.h).toFixed(4), op.poly.length, op.poly.map(f4).join(TAB)].join(TAB));
        else if (op.op === 'LOFT') o.push(['OP', 'LOFT', op.tag, op.a.length, op.a.map(f4).join(TAB), op.b.map(f4).join(TAB)].join(TAB));
        else if (op.op === 'ENV') o.push(['OP', 'ENV', op.tag, f4(op.min), f4(op.max), op.faces].join(TAB));
      });
      r.ports.forEach(p => o.push(['PORT', p.n, f4(p.p), f6(p.d), f6(p.u)].join(TAB)));
      o.push('ENDREF');
    });
    P.lines.forEach(L => {
      o.push(['LINE', L.lineId, cl(L.spec), L.bore, L.status, cl(L.file)].join(TAB));
      L.attrs.forEach(([k, v]) => o.push(['ATTR', k, cl(v)].join(TAB)));
      L.spools.forEach(s => { o.push(['SPOOL', s.name].join(TAB)); s.attrs.forEach(([k, v]) => o.push(['SATTR', k, cl(v)].join(TAB))); });
      L.runs.forEach(r => {
        o.push(['RUN', r.branch, r.bore, r.od || 0, cl(r.hcon), cl(r.tcon)].join(TAB));
        r.parts.forEach(p => o.push(['PART', p.id, p.ref, f6(p.R), f4(p.pos), cl(p.spre)].join(TAB)));
        r.pipes.forEach(p => { o.push(['PIPE', p.id, (+p.od).toFixed(3), p.pts.length].join(TAB)); p.pts.forEach(q => o.push(['PT', f4(q.p), (+q.r).toFixed(4)].join(TAB))); });
        r.conns.forEach(c => o.push(['CONN', c.a, c.b].join(TAB)));
        r.xconn.forEach(x => o.push(['XCONN', x.k, r.headItem && x.at === 'HEAD' ? r.headItem : r.tailItem || '', cl(x.ref), x.target || ''].join(TAB)));
        o.push('ENDRUN');
      });
      o.push('ENDLINE');
    });
    o.push('END');
    return o.join('\r\n') + '\r\n';
  }
  function toJSON(P) { const { lib, ...rest } = P; return JSON.stringify(rest, (k, v) => (k === 'polys' || k === 'cl' ? undefined : v), 1); }
  const csvq = v => { v = v == null ? '' : String(v); return /[",\n]/.test(v) ? `"${v.replace(/"/g, '""')}"` : v; };
  function reportCSV(P) {
    const rows = [['Line ID', 'Source', 'Spec', 'Bore', 'Status', 'Run', 'OD (mm)', 'OD source', 'Parts', 'Parts from REV', 'Pipes', 'Bends', 'Connections', 'PPIECE check', 'Issues']];
    P.lines.forEach(L => L.runs.forEach(r => rows.push([L.lineId, L.file, L.spec, L.bore, L.status, r.branch, r.od, r.odSrc, r.parts.length, r.parts.filter(p => p.src === 'REV').length, r.pipes.length,
      r.pipes.reduce((a, p) => a + p.pts.length - 2, 0), r.conns.length, L.pieceChk.map(x => x.status).join(' '), r.issues.map(x => x[0] + ': ' + x[1]).join(' | ')])));
    return '﻿' + rows.map(r => r.map(csvq).join(',')).join('\r\n');
  }
  function refsCSV(P) {
    const rows = [['Ref ID', 'Type', 'Spec', 'Bore', 'Source', 'Instances', 'P1–P2 (mm)', 'Length source', 'Ops (REV/EXT/LOFT/ENV)', 'Facet envelope', 'REV file']];
    P.refs.forEach(r => rows.push([r.id, r.type, r.spec, r.bore, r.src, r.n, `${r.ax[0]} … ${r.ax[1]}`, r.axSrc, ['REV', 'EXT', 'LOFT', 'ENV'].map(k => r.ops.filter(o => o.op === k).length).join('/'), r.nFacet, r.file]));
    return '﻿' + rows.map(r => r.map(csvq).join(',')).join('\r\n');
  }

  return { plan, library, libFromRev, _shapeOps: shapeOps, _primBox: primBox, parseOri, toHNB, toJSON, reportCSV, refsCSV, pointAt, mv, mmul, add, sub, scl, nrm, crs, dot, I3, keyOf, boreOf };
})();
if (typeof module !== 'undefined') module.exports = PNC;
