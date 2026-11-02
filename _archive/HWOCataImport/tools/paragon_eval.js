/* paragon_eval.js (HWO Catalogue Migration v02)
 * JS port of the paragon.py evaluator: parametric template (expression AST) + PARA row -> Feature Plan.
 * Used by the live parametric demo and checked against the Python reference over the whole catalogue
 * (tools/js_parity.js). Keep in step with paragon.py: same rules, same error texts.
 */
(function (root) {
  'use strict';
  class EvalError extends Error {}
  class Degenerate extends EvalError {}
  const R = Math.PI / 180;
  const NUMRE = /^\s*[-+]?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?\s*$/;
  const num = v => {
    if (typeof v === 'string') { if (!NUMRE.test(v)) throw new EvalError(`non-numeric value '${v}'`); return parseFloat(v); }
    if (typeof v === 'boolean') return v ? 1 : 0;
    return v;
  };
  const pyRound = x => { const r = Math.round(x); return (Math.abs(x % 1) === 0.5 && r % 2 !== 0) ? r - 1 : r; };

  class Ctx {
    constructor(para, design, rpro) { this.para = para; this.design = design; this.rpro = rpro || {}; }
    P(n) { if (n < 1 || n > this.para.length) throw new EvalError(`PARA[${n}] not set`); return this.para[n - 1]; }
  }

  function ev(n, c) {
    const t = n[0];
    switch (t) {
      case 'n': return n[1];
      case 'err': throw new EvalError(n[1]);
      case 'para': return c.P(pyRound(num(ev(n[1], c))));
      case 'ipar': { const k = pyRound(num(ev(n[1], c))); return (c.design.IPAR && c.design.IPAR[k]) || 0; }   // insulation: 0 unless set (demo)
      case 'desp': ev(n[1], c); return 0;
      case 'angl': return c.design.ANGL;
      case 'radi': return c.design.RADI;
      case 'heig': return c.design.HEIG || 0;
      case 'bool': return n[1];
      case 'rpro': if (!(n[1] in c.rpro)) throw new EvalError(`RPRO ${n[1]} not in DTSET`); return ev(c.rpro[n[1]].e, c);
      case 'neg': return -num(ev(n[1], c));
      case 'pos': return num(ev(n[1], c));
      case 'bin': {
        const a = num(ev(n[2], c)), b = num(ev(n[3], c));
        if (n[1] === '+') return a + b; if (n[1] === '-') return a - b; if (n[1] === '*') return a * b;
        if (b === 0) throw new EvalError('division by zero'); return a / b;
      }
      case 'cmp': {
        let a = ev(n[2], c), b = ev(n[3], c);
        if (n[1] === 'EQ') return a === b; if (n[1] === 'NE') return a !== b;
        a = num(a); b = num(b);
        return { GT: a > b, LT: a < b, GE: a >= b, LE: a <= b }[n[1]];
      }
      case 'if': { const cnd = ev(n[1], c), a = ev(n[2], c), b = ev(n[3], c); return cnd ? a : b; }
      case 'fn': {
        const f = n[1], g = n.slice(2).map(x => num(ev(x, c))), a = g[0];
        switch (f) {
          case 'SUM': return a + g[1]; case 'DIFFERENCE': return a - g[1]; case 'PRODUCT': return a * g[1];
          case 'QUOTIENT': if (g[1] === 0) throw new EvalError('division by zero'); return a / g[1];
          case 'TANF': return a * Math.tan(g[1] * R / 2);
          case 'TWICE': return 2 * a; case 'HALF': return a / 2; case 'NEGATE': return -a;
          case 'SIN': return Math.sin(a * R); case 'COS': return Math.cos(a * R); case 'TAN': return Math.tan(a * R);
          case 'ASIN': return Math.asin(a) / R; case 'ACOS': return Math.acos(a) / R; case 'ATAN': return Math.atan(a) / R;
          case 'SQRT': if (a < 0) throw new EvalError('sqrt of negative'); return Math.sqrt(a);
          case 'ABS': return Math.abs(a); case 'INT': return Math.trunc(a); case 'NINT': return pyRound(a);
          case 'POW': return Math.pow(a, g[1]); case 'ATANT': return Math.atan2(a, g[1]) / R;
          case 'MAX': return Math.max(a, g[1]); case 'MIN': return Math.min(a, g[1]);
        }
      }
    }
    throw new EvalError(`bad node ${t}`);
  }
  function evalnum(attr, c, dflt) {
    if (attr === undefined || attr === null) { if (dflt === undefined) throw new EvalError('missing value'); return dflt; }
    const v = ev(attr.e, c);
    if (typeof v === 'boolean') return v ? 1 : 0;
    if (typeof v === 'string') { if (!NUMRE.test(v)) throw new EvalError(`non-numeric '${v}'`); return parseFloat(v); }
    return v;
  }

  /* vectors */
  const add = (a, b) => [a[0]+b[0], a[1]+b[1], a[2]+b[2]], sub = (a, b) => [a[0]-b[0], a[1]-b[1], a[2]-b[2]];
  const mul = (a, s) => [a[0]*s, a[1]*s, a[2]*s], dot = (a, b) => a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
  const cross = (a, b) => [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]];
  const len = a => Math.sqrt(dot(a, a));
  const unit = a => { const l = len(a); if (l < 1e-12) throw new EvalError('zero-length direction'); return mul(a, 1 / l); };
  const perp = a => unit(cross(Math.abs(a[2]) < 0.9 ? [0, 0, 1] : [1, 0, 0], a));
  const AXV = { X: [1,0,0], Y: [0,1,0], Z: [0,0,1], E: [1,0,0], N: [0,1,0], U: [0,0,1], W: [-1,0,0], S: [0,-1,0], D: [0,0,-1] };

  function evalDir(d, c, ppts) {
    const t = d[0];
    if (t === 'err') throw new EvalError(d[1]);
    if (t === 'ft') {
      const a = d[1], b = d[2];
      if (!ppts.has(a) || !ppts.has(b)) throw new EvalError(`P-point ${a}/${b} not defined`);
      const v = sub(ppts.get(b).pos, ppts.get(a).pos);
      if (len(v) < 1e-9) throw new Degenerate('FROM/TO points coincide');
      return [ppts.get(a).pos, unit(v)];
    }
    if (t === 'pp') {
      const n = d[1]; if (!ppts.has(n)) throw new EvalError(`P${n} not defined`);
      const dv = ppts.get(n).dir; return [ppts.get(n).pos, d[2] ? mul(dv, -1) : dv];
    }
    const axes = d[1].map(([sg, v]) => mul(AXV[v], sg));
    let dv = axes[0];
    d[2].forEach((an, k) => { const a = num(ev(an, c)) * R; dv = add(mul(dv, Math.cos(a)), mul(axes[k + 1], Math.sin(a))); });
    return [null, unit(dv)];
  }
  const DEF = l => ['ax', [[1, l]], []];
  const dirOf = (a, key, c, ppts, dflt) => evalDir(a[key] ? a[key].d : DEF(dflt || 'Z'), c, ppts);

  function evalPpoints(ptset, c) {
    const ppts = new Map(); let pending = ptset ? ptset.k.slice() : [], rest = [];
    for (let it = 0; it < 4; it++) {
      rest = [];
      for (const n of pending) {
        try {
          const a = n.a; const numb = Math.trunc(evalnum(a.NUMB, c));
          let pos, d;
          if (n.type === 'PTAXIS') { d = dirOf(a, 'PAXI', c, ppts, 'Y')[1]; pos = mul(d, evalnum(a.PDIS, c, 0)); }
          else if (n.type === 'PTCAR') { pos = [evalnum(a.PX, c, 0), evalnum(a.PY, c, 0), evalnum(a.PZ, c, 0)]; d = dirOf(a, 'PTCDI', c, ppts, 'X')[1]; }
          else if (n.type === 'PTMIX') { pos = [evalnum(a.PX, c, 0), evalnum(a.PY, c, 0), evalnum(a.PZ, c, 0)]; d = dirOf(a, 'PAXI', c, ppts, 'X')[1]; }
          else if (n.type === 'PTPOS') {
            const m = /^PP\s+(\d+)$/.exec((a.PTCPOS || '').trim());
            if (!m || !ppts.has(+m[1])) throw new EvalError('PTCPOS not resolved yet');
            pos = ppts.get(+m[1]).pos;
            try { d = dirOf(a, 'PTCDI', c, ppts, 'X')[1]; } catch (e) { if (e instanceof Degenerate) d = ppts.get(+m[1]).dir; else throw e; }
          } else continue;
          let conn = a.PCON;
          if (conn !== undefined && /^PARAM\s+\d+$/.test(conn)) conn = c.P(parseInt(conn.split(/\s+/)[1], 10));
          conn = (conn === undefined || conn === 'NULL' || conn === 'unset') ? '' : pyStr(conn);
          if (/^-?\d+(\.0+)?$/.test(conn) && parseFloat(conn) === 0) conn = '';
          let bore = 0; try { bore = evalnum(a.PBOR, c, 0); } catch (e) { if (!(e instanceof EvalError)) throw e; bore = 0; }
          ppts.set(numb, { pos, dir: d, conn, bore, type: n.type, node: n });
        } catch (e) {
          if (!(e instanceof EvalError)) throw e;
          rest.push([n, e.message]);
        }
      }
      if (!rest.length) return [ppts, []];
      if (rest.length === pending.length) break;
      pending = rest.map(x => x[0]);
    }
    return [ppts, rest.map(([n, msg]) => `${n.type} ${n.a.NUMB ? n.a.NUMB.t : 'None'}: ${msg}`)];
  }
  const pyStr = v => typeof v === 'number' ? (Number.isInteger(v) ? v.toFixed(1) : String(v)) : String(v);

  function isSolid(a) {
    const tufl = (a.TUFL || '').toLowerCase() === 'true', clfl = (a.CLFL || '').toLowerCase() === 'true', obst = a.OBST;
    if (tufl) return true; if (clfl) return false;
    if (obst !== undefined && obst.trim() === '0') return false;
    return true;
  }
  function profile(node, c) {
    const loops = (node.k || []).filter(k => k.type === 'SLOOP');
    if (!loops.length) throw new EvalError('no SLOOP');
    const pts = [];
    for (const v of loops[0].k || []) { if (v.type !== 'SVERTEX') continue; pts.push([evalnum(v.a.PX, c, 0), evalnum(v.a.PY, c, 0), evalnum(v.a.PRAD, c, 0)]); }
    if (pts.length < 3) throw new EvalError('profile with < 3 vertices');
    return pts;
  }
  function torusFrom(pa, da, pb, db) {
    let n = cross(da, db);
    if (len(n) < 1e-9) {
      const w = sub(pb, pa), L = len(w);
      if (L < 1e-6) throw new Degenerate('torus ends coincide');
      if (dot(da, db) < 0 || Math.abs(dot(w, da)) > 1e-3 * L) throw new EvalError('torus end directions are parallel');
      const c = mul(add(pa, pb), 0.5), sa = unit(sub(pa, c));
      return [c, unit(cross(da, sa)), sa, 180, L / 2];
    }
    n = unit(n);
    const ua = unit(cross(n, da)), ub = unit(cross(n, db)), w = sub(pb, pa);
    const a11 = dot(ua, ua), a12 = -dot(ua, ub), a22 = dot(ub, ub), b1 = dot(w, ua), b2 = -dot(w, ub);
    const det = a11 * a22 - a12 * a12;
    if (Math.abs(det) < 1e-12) throw new EvalError('torus axes do not intersect');
    const s = (b1 * a22 - a12 * b2) / det, c = add(pa, mul(ua, s));
    const ra = len(sub(pa, c)), rb = len(sub(pb, c));
    if (ra < 1e-6) throw new Degenerate('torus radius 0');
    if (Math.abs(ra - rb) > Math.max(0.5, 1e-3 * ra)) throw new EvalError(`torus ends not equidistant (${ra.toFixed(3)}/${rb.toFixed(3)})`);
    const sa = unit(sub(pa, c)), sb = unit(sub(pb, c));
    let axis = len(cross(sa, sb)) > 1e-9 ? unit(cross(sa, sb)) : n;
    let sweep = Math.atan2(dot(cross(sa, sb), axis), dot(sa, sb)) / R;
    if (sweep < 0) { axis = mul(axis, -1); sweep = -sweep; }
    return [c, axis, sa, sweep, ra];
  }
  const ortho = (v, d) => sub(v, mul(d, dot(v, d)));

  function buildFeatures(gmset, c, ppts) {
    const feats = [], errors = [];
    for (const [gi, g] of (gmset ? gmset.k : []).entries()) {
      const a = g.a, t = g.type;
      try {
        if (t === 'LINE') { feats.push({ t: 'SKIP', prim: t, why: 'drawing symbol line', gi }); continue; }
        if (!isSolid(a)) { feats.push({ t: 'SKIP', prim: t, why: 'centreline / non-obstruction marker', gi }); continue; }
        const neg = t.startsWith('N') && t !== 'NULL', bt = neg ? t.slice(1) : t, src = { prim: t, gi };
        if (bt === 'SCYLINDER') {
          const [o0, d] = dirOf(a, 'PAXI', c, ppts), o = o0 || [0, 0, 0];
          const dist = evalnum(a.PDIS, c, 0); let h = evalnum(a.PHEI, c); const dia = evalnum(a.PDIA, c);
          let base = add(o, mul(d, dist)); if (h < 0) { base = add(base, mul(d, h)); h = -h; }
          feats.push({ t: 'CYL', neg, b: base, d, h, r: dia / 2, src });
        } else if (bt === 'LCYLINDER') {
          const [o0, d] = dirOf(a, 'PAXI', c, ppts), o = o0 || [0, 0, 0];
          const b = evalnum(a.PBDI, c, 0), tt = evalnum(a.PTDI, c), dia = evalnum(a.PDIA, c), lo = Math.min(b, tt), hi = Math.max(b, tt);
          feats.push({ t: 'CYL', neg, b: add(o, mul(d, lo)), d, h: hi - lo, r: dia / 2, src });
        } else if (bt === 'LSNOUT') {
          const [o0, d] = dirOf(a, 'PAAX', c, ppts), o = o0 || [0, 0, 0];
          let b = evalnum(a.PBDI, c, 0), tt = evalnum(a.PTDI, c), rb = evalnum(a.PBDM, c) / 2, rt = evalnum(a.PTDM, c) / 2, off = evalnum(a.POFF, c, 0);
          let bdir = a.PBAX ? evalDir(a.PBAX.d, c, ppts)[1] : perp(d);
          bdir = unit(ortho(bdir, d));
          let h = tt - b, dd = d;                       // bottom stays at PBDI, POFF moves the PTDI end (v02 fix)
          if (h < 0) { dd = mul(d, -1); h = -h; }
          feats.push({ t: 'SNOUT', neg, b: add(o, mul(d, b)), d: dd, h, rb, rt, off: mul(bdir, off), src });
        } else if (bt === 'SCTORUS' || bt === 'SRTORUS') {
          const [oa0, da] = dirOf(a, 'PAAX', c, ppts), [ob0, db] = dirOf(a, 'PBAX', c, ppts);
          const [cc, ax, st, sw, Rr] = torusFrom(oa0 || [0, 0, 0], da, ob0 || [0, 0, 0], db);
          if (bt === 'SCTORUS') feats.push({ t: 'CTORUS', neg, c: cc, ax, st, sw, R: Rr, r: evalnum(a.PDIA, c) / 2, src });
          else feats.push({ t: 'RTORUS', neg, c: cc, ax, st, sw, R: Rr, w: evalnum(a.PDIA, c), hh: evalnum(a.PHEI, c), src });
        } else if (bt === 'SDSH') {
          const [o0, d0] = dirOf(a, 'PAXI', c, ppts), o = o0 || [0, 0, 0]; let d = d0;
          const base = add(o, mul(d, evalnum(a.PDIS, c, 0)));
          let h = evalnum(a.PHEI, c); const dia = evalnum(a.PDIA, c), kr = evalnum(a.PRAD, c, 0);
          if (h < 0) { d = mul(d, -1); h = -h; }
          feats.push({ t: 'DISH', neg, b: base, d, h, r: dia / 2, kr, src });
        } else if (bt === 'SSPHERE') {
          const [o0, d] = dirOf(a, 'PAXI', c, ppts), o = o0 || [0, 0, 0];
          feats.push({ t: 'SPHERE', neg, c: add(o, mul(d, evalnum(a.PDIS, c, 0))), r: evalnum(a.PDIA, c) / 2, src });
        } else if (bt === 'SBOX') {
          feats.push({ t: 'BOX', neg, c: [evalnum(a.PX, c, 0), evalnum(a.PY, c, 0), evalnum(a.PZ, c, 0)], l: [Math.abs(evalnum(a.PXLE, c)), Math.abs(evalnum(a.PYLE, c)), Math.abs(evalnum(a.PZLE, c))], src });
        } else if (bt === 'LPYRAMID') {
          const [o0, A] = dirOf(a, 'PAAX', c, ppts), o = o0 || [0, 0, 0];
          let B = a.PBAX ? evalDir(a.PBAX.d, c, ppts)[1] : perp(A); B = unit(ortho(B, A));
          let C = a.PCAX ? evalDir(a.PCAX.d, c, ppts)[1] : cross(A, B); C = unit(ortho(ortho(C, A), B));
          const v = ['PBDI', 'PTDI', 'PBBT', 'PCBT', 'PBTP', 'PCTP', 'PBOF', 'PCOF'].map(k => evalnum(a[k], c, 0));
          feats.push({ t: 'PYR', neg, o, A, B, C, v, src });
        } else if (bt === 'SEXTRUSION' || bt === 'SREVOLUTION') {
          let org = [evalnum(a.PX, c, 0), evalnum(a.PY, c, 0), evalnum(a.PZ, c, 0)];
          const Z = dirOf(a, 'PAAX', c, ppts)[1];
          let X = a.PBAX ? evalDir(a.PBAX.d, c, ppts)[1] : perp(Z); X = ortho(X, Z); X = len(X) > 1e-9 ? unit(X) : perp(Z);
          if (bt === 'SEXTRUSION') {
            let h = evalnum(a.PHEI, c); const pts = profile(g, c);
            if (h < 0) { org = add(org, mul(Z, h)); h = -h; }
            feats.push({ t: 'EXTR', neg, o: org, Z, X, k: h, pts, src });
          } else {
            const pts = profile(g, c);
            feats.push({ t: 'REV', neg, o: org, Z, X, k: evalnum(a.PANG, c, 360), pts, src });
          }
        } else errors.push(`${t}: primitive not supported`);
      } catch (e) {
        if (e instanceof Degenerate) feats.push({ t: 'SKIP', prim: t, why: `zero size (${e.message})` });
        else if (e instanceof EvalError) errors.push(`${t}: ${e.message}`);
        else throw e;
      }
    }
    return [feats, errors];
  }

  const STD = [11.25, 15, 22.5, 30, 45, 60, 90, 180];
  function defaultDesign(texts, para, angle) {
    let ang = angle;
    if (ang === undefined || ang === null) {
      ang = 90;
      for (const i of Object.keys(texts).map(Number).sort((x, y) => x - y)) {
        if (texts[i].toUpperCase().includes('ANGLE') && i <= para.length && typeof para[i - 1] === 'number') {
          if (STD.some(s => Math.abs(para[i - 1] - s) < 1e-6)) ang = para[i - 1];
          break;
        }
      }
    }
    let radi = null;
    for (const i of Object.keys(texts).map(Number).sort((x, y) => x - y))
      if (texts[i].toUpperCase().includes('RADIUS') && i <= para.length && typeof para[i - 1] === 'number' && para[i - 1] > 0) { radi = para[i - 1]; break; }
    if (radi === null) radi = para.length > 1 && typeof para[1] === 'number' ? 1.5 * para[1] : 100;
    return { ANGL: ang, RADI: radi };
  }

  /* port consistency (same heuristic as paragon.py) */
  function endDisks(f) {
    const t = f.t;
    if (t === 'CYL') return [[f.b, f.d, f.r], [add(f.b, mul(f.d, f.h)), f.d, f.r]];
    if (t === 'SNOUT') return [[f.b, f.d, f.rb], [add(add(f.b, mul(f.d, f.h)), f.off), f.d, f.rt]];
    if (t === 'CTORUS' || t === 'RTORUS') {
      const rr = t === 'CTORUS' ? f.r : Math.max(f.w, f.hh) / 2, sw = f.sw * R;
      const e = unit(add(mul(f.st, Math.cos(sw)), mul(cross(f.ax, f.st), Math.sin(sw))));
      return [[add(f.c, mul(f.st, f.R)), cross(f.ax, f.st), rr], [add(f.c, mul(e, f.R)), cross(f.ax, e), rr]];
    }
    if (t === 'DISH') return [[f.b, f.d, f.r]];
    if (t === 'SPHERE') return [[f.c, [0, 0, 1], f.r]];
    if (t === 'BOX') { const hyp = Math.hypot(...f.l) / 2, o = []; [[1,0,0],[0,1,0],[0,0,1]].forEach((ax, i) => [1, -1].forEach(s => o.push([add(f.c, mul(ax, s * f.l[i] / 2)), ax, hyp]))); return o; }
    if (t === 'PYR') return [[add(f.o, mul(f.A, f.v[0])), f.A, Math.hypot(f.v[2], f.v[3]) / 2], [add(f.o, mul(f.A, f.v[1])), f.A, Math.hypot(f.v[4], f.v[5]) / 2]];
    if (t === 'EXTR') {
      const Y = cross(f.Z, f.X), cx = f.pts.reduce((s, p) => s + p[0], 0) / f.pts.length, cy = f.pts.reduce((s, p) => s + p[1], 0) / f.pts.length;
      const rr = Math.max(...f.pts.map(p => Math.hypot(p[0] - cx, p[1] - cy))), c0 = add(f.o, add(mul(f.X, cx), mul(Y, cy)));
      return [[c0, f.Z, rr], [add(c0, mul(f.Z, f.k)), f.Z, rr]];
    }
    return [];
  }
  function checkPorts(ports, feats, tol = 1) {
    const solid = feats.filter(f => f.t !== 'SKIP' && !f.neg);
    if (!solid.length) return [0, ports.length];
    const disks = [].concat(...solid.map(endDisks)); let bad = 0;
    for (const p of ports) {
      let dmin = 1e9;
      for (const [cc, n0, r] of disks) { const n = unit(n0), w = sub(p.pos, cc), h = dot(w, n), q = sub(w, mul(n, h)); dmin = Math.min(dmin, Math.hypot(h, Math.max(0, len(q) - r))); }
      if (dmin > tol) bad++;
    }
    return [ports.length - bad, bad];
  }

  /* one component: template sets + row (+ optional overrides) -> plan */
  function evaluateRow(T, cat, row, over) {
    over = over || {};
    const para = over.para || row.para;
    const design = defaultDesign(cat.texts || {}, para, over.angl);
    if (over.radi !== undefined) design.RADI = over.radi;
    if (over.ipar) design.IPAR = over.ipar;
    const dt = T.sets[row.dt], ctx = new Ctx(para, design, dt && dt.rpro);
    const pt = T.sets[row.pt], gm = T.sets[row.gm], errors = [];
    if (!pt) errors.push('PTSET not found'); if (!gm) errors.push('GMSET not found');
    const [ppts, e1] = pt ? evalPpoints(pt, ctx) : [new Map(), []];
    const [feats, e2] = gm ? buildFeatures(gm, ctx, ppts) : [[], []];
    errors.push(...e1, ...e2);
    const ports = [...ppts].filter(([, v]) => v.conn).map(([n, v]) => Object.assign({ n }, v));
    const [pok, pbad] = checkPorts(ports, feats);
    return { name: row.name, cat: cat.cat, gtyp: row.gtyp, design, ppts, ports, feats, errors, pok, pbad, ctx };
  }

  /* canonical dump, same text as paragon.py dump() */
  const f4 = v => { const s = v.toFixed(4); return s === '-0.0000' ? '0.0000' : s; };
  const fv = v => v.map(f4).join(' ');
  function dumpFeature(f) {
    if (f.t === 'SKIP') return `SKIP ${f.prim} ${f.why}`;
    const n = f.neg ? ' NEG' : '';
    switch (f.t) {
      case 'CYL': return `CYL${n} ${fv(f.b)} ${fv(f.d)} ${f4(f.h)} ${f4(f.r)}`;
      case 'SNOUT': return `SNOUT${n} ${fv(f.b)} ${fv(f.d)} ${f4(f.h)} ${f4(f.rb)} ${f4(f.rt)} ${fv(f.off)}`;
      case 'CTORUS': return `CTORUS${n} ${fv(f.c)} ${fv(f.ax)} ${fv(f.st)} ${f4(f.sw)} ${f4(f.R)} ${f4(f.r)}`;
      case 'RTORUS': return `RTORUS${n} ${fv(f.c)} ${fv(f.ax)} ${fv(f.st)} ${f4(f.sw)} ${f4(f.R)} ${f4(f.w)} ${f4(f.hh)}`;
      case 'DISH': return `DISH${n} ${fv(f.b)} ${fv(f.d)} ${f4(f.h)} ${f4(f.r)} ${f4(f.kr)}`;
      case 'SPHERE': return `SPHERE${n} ${fv(f.c)} ${f4(f.r)}`;
      case 'BOX': return `BOX${n} ${fv(f.c)} ${f4(f.l[0])} ${f4(f.l[1])} ${f4(f.l[2])}`;
      case 'PYR': return `PYR${n} ${fv(f.o)} ${fv(f.A)} ${fv(f.B)} ${fv(f.C)} ${f.v.map(f4).join(' ')}`;
      case 'EXTR': case 'REV': return `${f.t}${n} ${fv(f.o)} ${fv(f.Z)} ${fv(f.X)} ${f4(f.k)} ${f.pts.length} ${f.pts.map(p => p.map(f4).join(' ')).join(' ')}`;
    }
  }
  function dumpRow(r) {
    const L = [`COMP ${r.name} ${r.cat} ${r.gtyp}`, `DESIGN ANGL ${f4(r.design.ANGL)} RADI ${f4(r.design.RADI)}`];
    for (const [k, p] of r.ppts) L.push(`${p.conn ? 'PORT' : 'PPT'} ${k} ${fv(p.pos)} ${fv(p.dir)}${p.conn ? ` ${p.conn} ${f4(p.bore)}` : ''}`);
    for (const f of r.feats) L.push(dumpFeature(f));
    for (const e of r.errors) L.push(`ERROR ${e}`);
    L.push('END');
    return L;
  }

  const API = { dumpFeature, EvalError, Degenerate, Ctx, ev, evalnum, evalDir, evalPpoints, buildFeatures, defaultDesign, checkPorts, evaluateRow, dumpRow, vec: { add, sub, mul, dot, cross, len, unit, perp } };
  if (typeof module !== 'undefined' && module.exports) module.exports = API; else root.Paragon = API;
})(typeof window !== 'undefined' ? window : globalThis);
