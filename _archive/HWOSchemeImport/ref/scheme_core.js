/* scheme_core.js (HWO Scheme → SFD v02) — AM Hull planar-panel scheme reader + generic resolver (browser / node)
 *   read:    *.sch text → statements → panels
 *   resolve: FR / LP tables (GenTab) → 2D boundary polygon in the panel plane → seams → plates → stiffeners → flanges → openings
 *   hull:    optional IGES (Type 128 NURBS) → triangle mesh → plane sections for SUR='DMHULL' boundaries
 * Unresolved references are reported per panel (status 'need', why[]); assumptions per panel (assume[]).
 */
(function (root) {
  'use strict';
  // ------------------------------------------------------------------ text
  function splitTop(s, sep) {
    const out = []; let cur = '', q = false, d = 0;
    for (const ch of s) {
      if (ch === "'") q = !q;
      if (!q) { if (ch === '(') d++; if (ch === ')') d--; if (ch === sep && d === 0) { out.push(cur); cur = ''; continue; } }
      cur += ch;
    }
    out.push(cur); return out;
  }
  function statements(text) {
    const lines = text.replace(/\r/g, '').split('\n'), name = (lines[0] || '').trim(), body = lines.slice(1).map(l => l.trim()).join(' ');
    const sts = [];
    for (let raw of splitTop(body, ';')) {
      raw = raw.trim(); if (!raw) continue;
      const k = raw.indexOf(','), kw = (k < 0 ? raw : raw.slice(0, k)).trim().toUpperCase(), rest = k < 0 ? '' : raw.slice(k + 1);
      sts.push({ kw, raw: raw.replace(/\s+/g, ' '), parts: splitTop(rest, '/').map(p => splitTop(p, ',').map(a => a.trim()).filter(Boolean)) });
    }
    return { name, sts };
  }
  function attrs(args) {
    const d = {}, flags = []; let cur = null;
    for (const a of args) {
      const m = /^([A-Z][A-Z0-9]*)=(.*)$/.exec(a);
      if (m) { cur = m[1]; (d[cur] = d[cur] || []).push(m[2]); }
      else if (cur && /^([-+]?[\d.]|(FR|LP|P|L|ST|SL)-?\d)/.test(a) && a[0] !== "'") d[cur].push(a);
      else { flags.push(a); cur = (a[0] === "'" || /^[A-Z]+$/.test(a)) ? null : cur; }
    }
    return [d, flags];
  }
  function expand(tok) {
    const m = /^([A-Z]*)(-?[\d.]+)\((-?[\d.]+)\)(-?[\d.]+)(.*)$/.exec(tok);
    if (!m) return [tok];
    const p = m[1], a = +m[2], st = +m[3], b = +m[4], tail = m[5], n = Math.max(1, Math.round((b - a) / st) + 1), out = [];
    for (let i = 0; i < n; i++) out.push(p + String(+(a + i * st).toFixed(6)) + tail);
    return out;
  }
  const unq = s => s.replace(/^'+|'+$/g, '');

  // ------------------------------------------------------------------ tables
  function Tables(fr, lpy, lpz, meta) { this.FR = fr; this.LPY = lpy; this.LPZ = lpz; this.meta = meta || {}; }
  Tables.prototype.interp = function (tab, n, what) {
    const a = Math.floor(n), f = n - a;
    if (!(a in tab) || (f && !((a + 1) in tab))) throw new Error(`${what}${n} 이(가) 위치표에 없음`);
    return f ? tab[a] + (tab[a + 1] - tab[a]) * f : tab[a];
  };
  Tables.prototype.fr = function (n) { return this.interp(this.FR, +n, 'FR'); };
  Tables.prototype.lp = function (n, axis) { n = +n; const s = n < 0 ? -1 : 1; return s * this.interp(axis === 'Z' ? this.LPZ : this.LPY, Math.abs(n), 'LP'); };

  // ------------------------------------------------------------------ 2D geometry
  const EPS = 1e-6;
  const AX = { Z: ['X', 'Y'], Y: ['X', 'Z'], X: ['Y', 'Z'] };
  function to3(plane, u, v) { const [a, b] = AX[plane[0]], o = { X: 0, Y: 0, Z: 0 }; o[plane[0]] = plane[1]; o[a] = u; o[b] = v; return [o.X, o.Y, o.Z]; }
  const lineConst = (k, c) => k === 0 ? { kind: 'line', p: [c, 0], d: [0, 1] } : { kind: 'line', p: [0, c], d: [1, 0] };
  const line2 = (a, b) => ({ kind: 'line', p: a, d: [b[0] - a[0], b[1] - a[1]] });
  function segs(e) { return e.kind === 'poly' ? e.pts.slice(0, -1).map((a, i) => [a, e.pts[i + 1]]) : null; }
  function xLL(p, d, q, e) { const den = d[0] * e[1] - d[1] * e[0]; if (Math.abs(den) < 1e-12) return null; const w = [q[0] - p[0], q[1] - p[1]]; return [(w[0] * e[1] - w[1] * e[0]) / den, (w[0] * d[1] - w[1] * d[0]) / den]; }
  // intersections of two elements -> [{pt, ta, tb}] ; t for poly = segment index + fraction
  function intersect(A, B) {
    const out = [];
    const SA = A.kind === 'poly' ? segs(A) : [[A.p, [A.p[0] + A.d[0], A.p[1] + A.d[1]]]], SB = B.kind === 'poly' ? segs(B) : [[B.p, [B.p[0] + B.d[0], B.p[1] + B.d[1]]]];
    SA.forEach(([a0, a1], i) => SB.forEach(([b0, b1], j) => {
      const r = xLL(a0, [a1[0] - a0[0], a1[1] - a0[1]], b0, [b1[0] - b0[0], b1[1] - b0[1]]); if (!r) return;
      const [s, t] = r;
      if (A.kind === 'poly' && (s < -EPS || s > 1 + EPS)) return;
      if (B.kind === 'poly' && (t < -EPS || t > 1 + EPS)) return;
      out.push({ pt: [a0[0] + (a1[0] - a0[0]) * s, a0[1] + (a1[1] - a0[1]) * s], ta: A.kind === 'poly' ? i + s : s, tb: B.kind === 'poly' ? j + t : t });
    }));
    return out;
  }
  function polyBetween(e, t0, t1) {     // points of a polyline strictly between params t0 -> t1 (either direction)
    const out = [];
    if (t0 < t1) { for (let k = Math.floor(t0) + 1; k <= Math.ceil(t1) - 1 + 1e-9; k++) if (k > t0 + EPS && k < t1 - EPS) out.push(e.pts[k]); }
    else { for (let k = Math.ceil(t0) - 1; k >= Math.floor(t1) + 1 - 1e-9; k--) if (k < t0 - EPS && k > t1 + EPS) out.push(e.pts[k]); }
    return out;
  }
  function area(P) { let s = 0; for (let i = 0; i < P.length; i++) { const a = P[i], b = P[(i + 1) % P.length]; s += a[0] * b[1] - b[0] * a[1]; } return s / 2; }
  function inside(P, q) { let c = false; for (let i = 0, j = P.length - 1; i < P.length; j = i++) { const a = P[i], b = P[j]; if (((a[1] > q[1]) !== (b[1] > q[1])) && q[0] < (b[0] - a[0]) * (q[1] - a[1]) / (b[1] - a[1]) + a[0]) c = !c; } return c; }
  function clipLine(p, d, P) {           // parametric extent of an infinite line inside polygon P (outermost)
    const ts = [];
    for (let i = 0; i < P.length; i++) { const a = P[i], b = P[(i + 1) % P.length], r = xLL(p, d, a, [b[0] - a[0], b[1] - a[1]]); if (r && r[1] >= -EPS && r[1] <= 1 + EPS) ts.push(r[0]); }
    return ts.length >= 2 ? [Math.min(...ts), Math.max(...ts)] : null;
  }
  function splitPoly(P, p, d) {          // split by infinite line -> [left, right]
    const side = q => d[0] * (q[1] - p[1]) - d[1] * (q[0] - p[0]); const L = [], R = [];
    for (let i = 0; i < P.length; i++) {
      const a = P[i], b = P[(i + 1) % P.length], sa = side(a), sb = side(b);
      (sa >= 0 ? L : R).push(a);
      if ((sa >= 0) !== (sb >= 0)) { const t = sa / (sa - sb), q = [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]; L.push(q); R.push(q); }
    }
    return [L, R].filter(x => x.length >= 3 && Math.abs(area(x)) > 1);
  }
  function arcPts(p0, p1, r) {
    const R = Math.abs(r), dx = p1[0] - p0[0], dy = p1[1] - p0[1], c = Math.hypot(dx, dy);
    if (c < 1e-9 || R < c / 2) return [p1];
    const h = Math.sqrt(Math.max(R * R - c * c / 4, 0)), mx = (p0[0] + p1[0]) / 2, my = (p0[1] + p1[1]) / 2, nx = -dy / c, ny = dx / c, s = r > 0 ? 1 : -1;
    const cx = mx + s * h * nx, cy = my + s * h * ny, a0 = Math.atan2(p0[1] - cy, p0[0] - cx), a1 = Math.atan2(p1[1] - cy, p1[0] - cx);
    let da = a1 - a0; while (da > Math.PI) da -= 2 * Math.PI; while (da < -Math.PI) da += 2 * Math.PI;
    const n = Math.max(2, Math.floor(Math.abs(da) / (4 * Math.PI / 180)) + 1), out = [];
    for (let k = 1; k <= n; k++) out.push([cx + R * Math.cos(a0 + da * k / n), cy + R * Math.sin(a0 + da * k / n)]);
    return out;
  }

  // ------------------------------------------------------------------ profiles
  function prof(pro) {
    const v = pro.map(Number), t = v[0];
    if (t === 10) return { type: 'FB', am: 10, h: v[1], tw: v[2], label: `FB ${v[1]}x${v[2]}`, catia: 'RectangularBar' };
    if (t === 43 || t === 40) return { type: 'T', am: t, h: v[1], bf: v[2], tw: v[3], tf: v[4], label: `T ${v[1]}x${v[2]}x${v[3]}x${v[4]}`, catia: t === 43 ? 'Tee (Built-up)' : 'Tee' };
    if (t >= 20 && t <= 23) return { type: 'FB', am: t, h: v[1], tw: v[2], label: `BP ${v[1]}x${v[2]}`, catia: 'Bulb' };
    if (t >= 30 && t <= 38) return { type: 'L', am: t, h: v[1], bf: v[2], tw: v[3], tf: v[4] || v[3], label: `L ${v.slice(1).join('x')}`, catia: 'Angle' };
    return { type: 'FB', am: t, h: v[1] || 100, tw: v[v.length - 1] || 10, label: `${t} ${v.slice(1).join('x')}`, catia: '?' };
  }
  const SIDE = { BOT: ['Z', -1], TOP: ['Z', 1], SB: ['Y', -1], PS: ['Y', 1], AFT: ['X', -1], FOR: ['X', 1] };
  const dirOf = sid => { const s = SIDE[sid]; if (!s) return null; const o = [0, 0, 0]; o['XYZ'.indexOf(s[0])] = s[1]; return o; };

  // ------------------------------------------------------------------ hull (IGES Type 128)
  function igesSurfaces(text) {
    const L = text.replace(/\r/g, '').split('\n'), D = [], P = {};
    for (const l of L) { if (l.length < 73) continue; const c = l[72]; if (c === 'D') D.push(l); else if (c === 'P') { const de = +l.slice(64, 72); P[de] = (P[de] || '') + l.slice(0, 64); } }
    const out = [];
    for (let i = 0; i + 1 < D.length; i += 2) {
      const a = D[i], b = D[i + 1], type = +a.slice(0, 8), seq = +a.slice(73, 80);
      if (type !== 128) continue;
      const p = (P[seq] || '').split(';')[0].replace(/D/g, 'E').split(',').map(s => s.trim());
      const K1 = +p[1], K2 = +p[2], M1 = +p[3], M2 = +p[4]; let k = 10;
      const S = p.slice(k, k += K1 + M1 + 2).map(Number), T = p.slice(k, k += K2 + M2 + 2).map(Number), nw = (K1 + 1) * (K2 + 1);
      const W = p.slice(k, k += nw).map(Number), C = p.slice(k, k += 3 * nw).map(Number), U = p.slice(k, k + 4).map(Number);
      out.push({ K1, K2, M1, M2, S, T, W, C, U, label: b.slice(56, 64).trim() + ' ' + b.slice(64, 72).trim() });
    }
    return out;
  }
  function basis(kn, deg, n, t) {
    if (t >= kn[n + 1]) t = kn[n + 1] - 1e-10;
    let N = []; for (let i = 0; i < kn.length - 1; i++) N.push(kn[i] <= t && t < kn[i + 1] ? 1 : 0);
    for (let d = 1; d <= deg; d++) {
      const M = [];
      for (let i = 0; i < kn.length - 1 - d; i++) {
        const a = kn[i + d] === kn[i] ? 0 : (t - kn[i]) / (kn[i + d] - kn[i]) * N[i];
        const b = kn[i + d + 1] === kn[i + 1] ? 0 : (kn[i + d + 1] - t) / (kn[i + d + 1] - kn[i + 1]) * N[i + 1];
        M.push(a + b);
      }
      N = M;
    }
    return N.slice(0, n + 1);
  }
  function tessellate(s, nu, nv, scale) {
    const P = [];
    for (let j = 0; j <= nv; j++) {
      const v = s.U[2] + (s.U[3] - s.U[2]) * j / nv, Bv = basis(s.T, s.M2, s.K2, v);
      for (let i = 0; i <= nu; i++) {
        const u = s.U[0] + (s.U[1] - s.U[0]) * i / nu, Bu = basis(s.S, s.M1, s.K1, u); let x = 0, y = 0, z = 0, w = 0;
        for (let b = 0; b <= s.K2; b++) for (let a = 0; a <= s.K1; a++) { const k = b * (s.K1 + 1) + a, f = Bv[b] * Bu[a] * s.W[k]; if (!f) continue; x += f * s.C[3 * k]; y += f * s.C[3 * k + 1]; z += f * s.C[3 * k + 2]; w += f; }
        P.push([x / w * scale, y / w * scale, z / w * scale]);
      }
    }
    const tris = [];
    for (let j = 0; j < nv; j++) for (let i = 0; i < nu; i++) { const a = j * (nu + 1) + i, b = a + 1, c = a + nu + 2, d = a + nu + 1; tris.push([P[a], P[b], P[c]], [P[a], P[c], P[d]]); }
    return tris;
  }
  function loadHull(text, name) {
    const surfs = igesSurfaces(text);
    if (!surfs.length) return { name, ok: false, why: 'IGES에 NURBS 곡면(Type 128)이 없음' };
    let ext = 0; for (const s of surfs) for (let k = 0; k < s.C.length; k++) ext = Math.max(ext, Math.abs(s.C[k]));
    const scale = ext < 2000 ? 1000 : 1;                                   // m -> mm when the model is in metres [E]
    const tris = []; for (const s of surfs) tris.push(...tessellate(s, 12, 12, scale));
    const lo = [1e12, 1e12, 1e12], hi = [-1e12, -1e12, -1e12];
    for (const t of tris) for (const p of t) for (let k = 0; k < 3; k++) { lo[k] = Math.min(lo[k], p[k]); hi[k] = Math.max(hi[k], p[k]); }
    return { name, ok: true, surfaces: surfs.length, scale, tris, lo, hi };
  }
  function hullSection(hull, plane) {   // plane X/Y/Z = c -> 2D polyline (longest chain)
    const ax = 'XYZ'.indexOf(plane[0]), c = plane[1], [ua, va] = AX[plane[0]].map(a => 'XYZ'.indexOf(a)), segsOut = [];
    if (c < hull.lo[ax] || c > hull.hi[ax]) return null;
    for (const t of hull.tris) {
      const pts = [];
      for (let i = 0; i < 3; i++) { const a = t[i], b = t[(i + 1) % 3], da = a[ax] - c, db = b[ax] - c; if ((da <= 0) !== (db <= 0)) { const f = da / (da - db); pts.push([a[ua] + (b[ua] - a[ua]) * f, a[va] + (b[va] - a[va]) * f]); } }
      if (pts.length === 2) segsOut.push(pts);
    }
    if (!segsOut.length) return null;
    const key = p => p[0].toFixed(1) + ',' + p[1].toFixed(1), used = new Set(), chains = [];
    for (let s = 0; s < segsOut.length; s++) {
      if (used.has(s)) continue; used.add(s); let ch = [segsOut[s][0], segsOut[s][1]], grew = true;
      while (grew) { grew = false; for (let k = 0; k < segsOut.length; k++) { if (used.has(k)) continue; const [a, b] = segsOut[k], e = ch[ch.length - 1], f = ch[0];
        if (Math.hypot(a[0] - e[0], a[1] - e[1]) < 2) { ch.push(b); used.add(k); grew = true; } else if (Math.hypot(b[0] - e[0], b[1] - e[1]) < 2) { ch.push(a); used.add(k); grew = true; }
        else if (Math.hypot(b[0] - f[0], b[1] - f[1]) < 2) { ch.unshift(a); used.add(k); grew = true; } else if (Math.hypot(a[0] - f[0], a[1] - f[1]) < 2) { ch.unshift(b); used.add(k); grew = true; } } }
      chains.push(ch);
    }
    chains.sort((a, b) => b.length - a.length);
    return { kind: 'poly', pts: chains[0] };
  }

  // ------------------------------------------------------------------ catalogue of panels
  function readFolder(files) {           // files: [{name, text}] -> {panels: Map name -> {file, name, sts, pan}, hull}
    const panels = new Map(), skipped = [];
    for (const f of files) {
      const r = statements(f.text); const pan = r.sts.find(s => s.kw === 'PAN');
      if (!pan) { skipped.push({ name: f.name, why: 'PAN 문장 없음' }); continue; }
      const name = unq(pan.parts[0][0]).toUpperCase();
      panels.set(name, { name, file: f.name, text: f.text, sts: r.sts.filter(s => !s.kw.startsWith('COM')), ncom: r.sts.filter(s => s.kw.startsWith('COM')).length });
    }
    return { panels, skipped };
  }
  function planeOf(P) {
    const pan = P.sts.find(s => s.kw === 'PAN'); const [d, fl] = attrs(pan.parts.flat());
    const k = ['X', 'Y', 'Z'].find(a => a in d); return k ? { axis: k, tok: d[k][0], sym: fl.find(x => ['P', 'S', 'SP', 'SBP'].includes(x)) || '', blo: (d.BLO || [''])[0], pan } : null;
  }
  const SYM = { P: '좌현', S: '우현', SBP: '양현 대칭', SP: '중심선' };

  // ------------------------------------------------------------------ resolver
  // ------------------------------------------------------------------ approximate hull (v03)
  // rows: [{fr, yf, deg}] — yf = half width of the flat bottom (Z=0), deg = rise angle of the bottom outside yf. Linear in X between rows.
  function approxHull(T, A) {
    const rows = A.rows.map(r => ({ x: T.fr(r.fr), yf: +r.yf, s: Math.tan(+r.deg * Math.PI / 180) })).sort((a, b) => a.x - b.x);
    const at = x => { if (x <= rows[0].x) return rows[0]; const k = rows.findIndex(r => r.x >= x); if (k < 0) return rows[rows.length - 1]; const a = rows[k - 1], b = rows[k], f = (x - a.x) / (b.x - a.x); return { yf: a.yf + (b.yf - a.yf) * f, s: a.s + (b.s - a.s) * f }; };
    const z = (x, y) => { const r = at(x), ay = Math.abs(y); return ay <= r.yf ? 0 : (ay - r.yf) * r.s; };
    const sectionX = x => { const r = at(x), Y = 40000; return { kind: 'poly', pts: [[-Y, (Y - r.yf) * r.s], [-r.yf, 0], [r.yf, 0], [Y, (Y - r.yf) * r.s]], approx: true }; };
    const flatLine = (side) => { const pts = []; for (let x = rows[0].x - 20000; x <= rows[rows.length - 1].x + 20000; x += 2000) pts.push([x, side * at(x).yf]); return { kind: 'poly', pts, approx: true }; };
    return { at, z, sectionX, flatLine, rows };
  }

  // ---- v09: 구조 Catalog Slot 형상 — 구조_공통_3.7 구조상세 「DETAIL OF SLOT」 표 + 그림 [표 값 Confirmed · 형상 해석 Derived]
  //   R  (scallop, D 기준): D<140 0 · 140≤D<200 0 (Bulb 35) · 200≤D≤350 50 · 350<D≤500 75 · 500<D 100
  //   R' (모서리): D<250 35 · 250≤D 50     폭 W = d + t + 15 (d 플랜지 폭, t 웨브 두께)     바닥 모서리 2R'
  //   local 좌표: u = 판 가장자리 방향(웨브 중심 0), v = 판 안쪽 깊이(가장자리 0)
  function slotCatalog(pr) {
    const D = pr.h, t = pr.tw || 10, d = pr.type === 'T' || pr.type === 'L' ? (pr.bf || 0) : 0, tf = pr.tf || 0;
    const R = D < 140 ? 0 : D < 200 ? (pr.type === 'BP' ? 35 : 0) : D <= 350 ? 50 : D <= 500 ? 75 : 100, Rp = D < 250 ? 35 : 50;
    const W = d + t + 15, c2 = 15, x0 = -t / 2, depth = D + c2, arc = (cx, cy, r, a0, a1, n) => { const o = []; for (let i = 0; i <= n; i++) { const a = a0 + (a1 - a0) * i / n; o.push([cx + r * Math.cos(a), cy + r * Math.sin(a)]); } return o; };
    const uR = x0 + W, pts = [];
    if (R > 0) pts.push(...arc(x0 - R, R, R, -Math.PI / 2, 0, 5)); else pts.push([x0, 0]);          // 웨브 쪽 위 Scallop R (용접 통과)
    if (pr.type === 'T') { const f = (d - t) / 2, xl = x0 - f - Rp / 2;                           // 플랜지 왼쪽 끝을 R'로 감싸며 내려감
      pts.push([x0, D - tf - Rp], [xl + Rp / 2, D - tf - Rp], [xl, D - tf - Rp / 2], [xl, depth - Rp / 2], [xl + Rp / 2, depth]); }
    else if (pr.type === 'L') { pts.push([x0, depth - Rp], [x0 + Rp * 0.3, depth - Rp * 0.3], [x0 + Rp, depth]); }
    else pts.push([x0, depth]);
    const r2 = Math.min(2 * Rp, (uR - x0) * 0.45);                                                  // 바닥 오른쪽 2R'
    pts.push(...arc(uR - r2, depth - r2, r2, Math.PI / 2, 0, 6), [uR, 0]);
    return { pts, D, t, d, tf, R, Rp, W, depth, uL: pts[0][0], uR, src: '구조_공통_3.7 구조상세 DETAIL OF SLOT' };
  }
  const sub3 = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], len3 = v => Math.hypot(v[0], v[1], v[2]);
  function resolveAll(folder, T, hull, opts) {
    opts = opts || {}; const A = opts.approx && opts.approx.on ? opts.approx : null, AH = A ? approxHull(T, A) : null;
    const RV = opts.rev && opts.rev.sections ? opts.rev : null; let revOnly = [], ctxRevNote = null;          // v21: REV(실제 AM 모델) 기준 형상 — 가정보다 우선
    const f0 = v => Math.round(v).toLocaleString('en-US');
    // REV 선체 단면 → 패널 평면의 2D 원소 (좌현 단면을 중심선 대칭으로 이어 붙임, 중심 쪽은 Z=0 평저로 연장 — 222-000 Z=0 바닥판)
    function revHullX(s, nm, ctx) {
      const P = s.pts, port = [[0, 0], ...P.map(p => [p[0], p[1]])], star = port.slice(1).reverse().map(p => [-p[0], p[1]]);
      const e = { kind: 'poly', pts: [...star, ...port.slice(1)], rev: true, ref: nm + ' (REV)' };
      const pts = e.pts; if (pts[0][0] > -P[0][0] - 1) pts.unshift([-P[0][0], 0]);
      if (A) {   // REV 단면 끝(yEnd) 바깥은 근사 선체로 연장 — 근사 표시
        const x = ctx.plane[1], z = y => AH.z(x, y), ye = s.yEnd, ze = P[P.length - 1][1], dz = ze - z(ye), ext = [];
        for (let y = ye + 250; y <= 40000; y += 250) ext.push([y, z(y) + dz * Math.max(0, 1 - (y - ye) / 2000)]);
        pts.push(...ext); pts.unshift(...ext.map(p => [-p[0], p[1]]).reverse());
        ctx.approx.add(`선체 경계 '${nm}': REV 단면 끝 Y ${f0(ye)} 바깥은 근사 선체로 연장 (2 m 안에서 REV 높이에 맞춤)`);
      }
      if (s.how === 'exact') ctx.rev.add(`선체 경계 '${nm}' = REV ${s.a.src} 실제 단면 (X ${f0(s.a.x)} · 평저 반폭 ${f0(s.yFlat)} · Y ${f0(s.yEnd)}·Z ${Math.round(s.a.zEnd)}까지)`);
      else ctx.rev.add(`선체 경계 '${nm}' = REV 단면 보간 [Derived] ${s.a.src.replace(/^5485-/, '')}(X ${f0(s.a.x)}) ↔ ${s.b.src.replace(/^5485-/, '')}(X ${f0(s.b.x)}) · ${(s.f * 100).toFixed(0)}% · 평저 반폭 ${f0(s.yFlat)}`);
      return e;
    }
    const res = new Map(), sibling = name => {          // 222-X <-> 232-X (port / starboard block pair) [E]
      const m = /^(\d)(\d)(\d)-(.*)$/.exec(name); if (!m) return null;
      for (const [k, P] of folder.panels) { const n = /^(\d)(\d)(\d)-(.*)$/.exec(k); if (n && n[4] === m[4] && n[1] === m[1] && n[3] === m[3] && n[2] !== m[2]) return P; }
      return null;
    };
    const sideOfName = name => { const m = /^\d(\d)\d-/.exec(name); return m ? (m[1] === '3' ? -1 : 1) : 1; };   // 222 port / 232 starboard [E]
    const val = (tok, axis, ctx) => {
      tok = String(tok).trim(); const m = /^(FR|LP|P)(-?[\d.]+)([+-][\d.]+)?$/.exec(tok);
      if (!m) { if (/^[-+]?[\d.]+$/.test(tok)) return +tok; throw new Error(`값 '${tok}' 해석 불가`); }
      const off = +(m[3] || 0);
      if (m[1] === 'FR') return T.fr(m[2]) + off;
      if (m[1] === 'LP') return T.lp(m[2], axis) + off;
      const p = ctx && ctx.pts[m[2]]; if (!p) throw new Error(`점 P${m[2]} 미해석`);
      const k = AX[ctx.plane[0]].indexOf(axis); if (k < 0) throw new Error(`P${m[2]}의 ${axis} 성분`); return p[k] + off;
    };
    const planeVal = (P) => { const pl = planeOf(P); return pl ? [pl.axis, val(pl.tok, pl.axis)] : null; };
    const ttZ = () => { for (const [k, P] of folder.panels) if (/TT\dA$/.test(k)) { const pv = planeVal(P); if (pv && pv[0] === 'Z') return pv[1]; } return 3000; };
    function panelPlane(name, ctx) {     // plane of another panel: scheme / sibling mirror / name rule (approx)
      const P = folder.panels.get(name);
      if (P) return { plane: planeVal(P), how: 'scheme' };
      const s = sibling(name);
      if (s) { const pv = planeVal(s); if (pv) { const mir = pv[0] === 'Y' ? [pv[0], -pv[1]] : pv; ctx.assume.add(`'${name}' scheme 없음 → '${s.name}'의 대칭(${mir[0]}=${+mir[1].toFixed(1)})으로 가정`);
        if (RV && mir[0] === 'Z' && /TT\d/.test(name)) { const tp = RV.ttPlane(); if (tp) ctx.rev.add(`'${name}' 높이 Z ${+mir[1].toFixed(1)} — REV Tank top Z ${tp.z} (${tp.src[0].replace(/^5485-/, '')} 등)와 ${Math.abs(tp.z - mir[1]) < 1 ? '일치' : '불일치 ' + Math.round(tp.z - mir[1])}`); }
        return { plane: mir, how: 'sibling', sib: s.name }; } }
      if (RV) { let m;
        if (/TT\d[A-Z]?$/.test(name)) { const tp = RV.ttPlane(); if (tp) { ctx.rev.add(`'${name}' 없음 → REV Tank top 평면 Z ${tp.z} (${tp.src.map(q => q.replace(/^5485-/, '')).join('·')}, 평탄) [Derived: 이웃 블록]`); return { plane: ['Z', tp.z], how: 'rev' }; } }
        if ((m = /^(\d{3})-GR(\d+)[A-Z]*$/.exec(name))) { let yR = null; try { yR = T.lp(+m[2], 'Y'); } catch (e) { }
          const g = yR !== null ? RV.girderY(m[1], yR) : null;
          if (g) { const y = sideOfName(name) * g.y; ctx.rev.add(`'${name}' 없음 → REV ${g.src.replace(/^5485-/, '')} 안쪽 수직 변 Y ${f0(g.y)} [Derived] (이름 규칙 LP${m[2]} = ${f0(yR)} → 차이 ${Math.round(g.y - yR)})`); return { plane: ['Y', y], how: 'rev' }; } }
      }
      if (A) {
        const side = sideOfName(name); let m;
        if ((m = /GR(\d+)[A-Z]*$/.exec(name))) { const y = side * T.lp(+m[1], 'Y'); ctx.approx.add(`'${name}' 없음 → 이름 규칙 GR${m[1]} = Y LP${m[1]} (${Math.round(y)})`); return { plane: ['Y', y], how: 'rule' }; }
        if ((m = /TT(\d)B$/.test(name))) { const z0 = ttZ(), y0 = A.ttY0, k = Math.tan(A.ttDeg * Math.PI / 180);
          ctx.approx.add(`'${name}' 없음 → 바깥쪽 Tank top: Y ${y0}에서 Z ${z0}, 바깥으로 ${A.ttDeg}° 상승하는 경사면`);
          return { plane: { n: [0, -side * k, 1], p0: [0, side * y0, z0] }, how: 'rule' }; }
      }
      return null;
    }
    function planeLine(pl, ctx) {        // intersection of another plane with ctx.plane -> 2D line
      const [ua, va] = AX[ctx.plane[0]];
      if (Array.isArray(pl)) { if (pl[0] === ctx.plane[0]) return null; const k = AX[ctx.plane[0]].indexOf(pl[0]); return lineConst(k, pl[1]); }
      const iu = 'XYZ'.indexOf(ua), iv = 'XYZ'.indexOf(va), iA = 'XYZ'.indexOf(ctx.plane[0]), n = pl.n, rhs = n[0] * pl.p0[0] + n[1] * pl.p0[1] + n[2] * pl.p0[2] - n[iA] * ctx.plane[1];
      const a = n[iu], b = n[iv]; if (Math.abs(a) < 1e-12 && Math.abs(b) < 1e-12) return null;
      return { kind: 'line', p: Math.abs(a) > Math.abs(b) ? [rhs / a, 0] : [0, rhs / b], d: [-b, a] };
    }
    // ---- v21: REV에 같은 이름·같은 평면의 Plate가 있으면 그 패널은 REV 실형상으로 만든다 (scheme 해석 결과는 비교용으로 보관)
    const shortN = nm => nm.replace(/^\d{4}-/, '').toUpperCase(), keyOf = nm => shortN(nm).replace(/-[^-]+$/, '');
    function revPanel(P, r0) {
      const pl = planeOf(P); if (!pl || !RV.plates) return null; let pv; try { pv = val(pl.tok, pl.axis); } catch (e) { return null; }
      const key = P.name.toUpperCase(), plates = RV.plates.filter(q => q.axis === pl.axis && Math.abs(q.c - pv) <= 2 && shortN(q.name).startsWith(key + '-'));
      if (!plates.length) return null;
      const out = buildRev(key, plates, P, r0, [pl.axis, pv]);
      out.sym = SYM[pl.sym] || pl.sym; out.pan = P.sts.find(s => s.kw === 'PAN').raw;
      const pla = P.sts.filter(s => s.kw === 'PLA').map(s => attrs(s.parts.flat())[0]);
      out.plates.forEach((q, k) => { const d = pla[k] || pla[0] || {}; q.pos = (d.POS || [k + 1])[0]; q.qua = (d.QUA || [''])[0]; q.msi = q.side = (d.MSI || [''])[0]; });
      out.boundary.src = (P.sts.find(s => s.kw === 'BOU') || {}).raw || '';
      if (pla.length !== plates.length) out.notes.push(`scheme PLA ${pla.length}장 ↔ REV Plate ${plates.length}장 — REV 기준으로 생성 (Seam 없음)`);
      out.notes.push(`scheme STI ${P.sts.filter(s => s.kw === 'STI').length}문장 ↔ REV 보강재 ${out.stiffs.length}개 · FLA ${P.sts.filter(s => s.kw === 'FLA').length} ↔ REV Flange ${out.flanges.length}`);
      out.notes.push(`scheme 해석 결과: ${r0.status === 'ok' ? '생성됨 (비교용으로 보관)' : '자료 필요 — ' + [].concat(r0.why).slice(0, 2).join(' · ')}`);
      return out;
    }
    // REV 부재 묶음(key = 5485-블록-패널) → 패널 하나: Plate = key 이름의 같은 평면 판, 나머지 부재 = 보강재·Flange(SFD 선) + 실제 삼각형(SDD 표시)
    function buildRev(key, plates, P, r0, plane) {
      const axn = plane[0], ax = 'XYZ'.indexOf(axn), [ua, va] = AX[axn].map(a => 'XYZ'.indexOf(a)), t3 = (u, v) => to3(plane, u, v), n = [0, 0, 0]; n[ax] = 1;
      const out = { name: P ? P.name : key, file: P ? P.file : `(REV ${plates[0].file})`, status: 'ok', why: [], assume: [], approx: [], rev: [], plates: [], seams: [], stiffs: [], flanges: [], holes: [], notes: [], sym: '', pan: '', plane,
        sdd: { slots: [], endcuts: [], notches: [], skipped: [] }, revPanel: { src: plates.map(q => q.name), file: plates[0].file, key, scheme: r0 ? { status: r0.status, why: r0.why, poly: r0.boundary ? r0.boundary.poly : null, approx: r0.approx, rev: r0.rev } : null } };
      const meshOf = nm => (RV.mesh.find(m => m.name === nm && plates.some(q => q.file === m.file)) || {}).T;
      const mo = plates.map(q => { const c = RV.closeNotches(q.outer); return { q, poly: c.poly, closed: c.closed || 0, notches: RV.notchesOf ? RV.notchesOf(q.outer, c.poly) : [] }; });
      mo.forEach(({ q, poly, closed }) => out.plates.push({ pos: '', mat: q.t, qua: '', msi: '', side: '', poly3: poly.map(p => t3(p[0], p[1])), revOuter3: q.outer.map(p => t3(p[0], p[1])), revT: meshOf(q.name), n,
        src: `REV ${q.name} (${q.file})`, res: `REV 실형상 · 두께 ${q.t} · Slot·Notch ${closed}곳 메운 몰드 외곽${q.holes ? ` · 구멍 ${q.holes}` : ''}` }));
      out.revPanel.notches = mo[0].notches; out.revPanel.moulded = mo[0].poly;
      out.boundary = { src: '', poly: mo[0].poly, n: mo[0].poly.length, resolved: `REV ${mo[0].q.name} 외곽 (꼭짓점 ${mo[0].poly.length})`, curve: '' };
      const c0 = plates[0].c, tt = plates[0].t, mine = RV.mesh.filter(m => m.file === plates[0].file && shortN(m.name).startsWith(key + '-') && !plates.some(q => q.name === m.name));
      for (const m of mine) {
        const V = []; for (const tr of m.T) for (const p of tr) V.push(p); if (!V.length) continue;
        let wlo = 1e12, whi = -1e12; for (const p of V) { wlo = Math.min(wlo, p[ax]); whi = Math.max(whi, p[ax]); }
        const U = V.map(p => [p[ua], p[va]]), mu = [0, 1].map(k => U.reduce((s2, p) => s2 + p[k], 0) / U.length);
        let sxx = 0, syy = 0, sxy = 0; for (const p of U) { const a = p[0] - mu[0], b = p[1] - mu[1]; sxx += a * a; syy += b * b; sxy += a * b; }
        const th = 0.5 * Math.atan2(2 * sxy, sxx - syy), d = [Math.cos(th), Math.sin(th)], nn = [-d[1], d[0]];
        let t0 = 1e12, t1 = -1e12; for (const p of U) { const t = (p[0] - mu[0]) * d[0] + (p[1] - mu[1]) * d[1]; t0 = Math.min(t0, t); t1 = Math.max(t1, t); }
        const sideW = whi <= c0 + tt + 1 ? -1 : 1, face = sideW < 0 ? c0 : c0 + tt, att = V.filter(q => Math.abs(q[ax] - face) <= 5);   // Plate 면에 붙은 변 = 몰드 라인
        let o0 = 1e12, o1 = -1e12; for (const q of (att.length >= 2 ? att : V)) { const o = (q[ua] - mu[0]) * nn[0] + (q[va] - mu[1]) * nn[1]; o0 = Math.min(o0, o); o1 = Math.max(o1, o); }
        const om = (o0 + o1) / 2, A2 = [mu[0] + d[0] * t0 + nn[0] * om, mu[1] + d[1] * t0 + nn[1] * om], B2 = [mu[0] + d[0] * t1 + nn[0] * om, mu[1] + d[1] * t1 + nn[1] * om], tw = Math.min(Math.round(o1 - o0), 40), len = t1 - t0;
        const tail = shortN(m.name).slice(key.length + 1), straddle = wlo < c0 - 5 && whi > c0 + tt + 5;
        if (len < 30) continue;
        if (straddle) { const w = Math.round(whi - wlo), pr = { type: 'FB', am: 10, h: w, tw, label: `FB ${w}x${tw}`, catia: 'RectangularBar' };
          out.flanges.push({ path: [t3(...A2), t3(...B2)], w, t: tw, prof: pr, qua: '', src: `REV ${m.name}`, res: `REV 실형상 Flange · 길이 ${Math.round(len)}`, name: tail, revT: m.T }); continue; }
        const h = Math.round(sideW < 0 ? c0 - wlo : whi - (c0 + tt)), down = [0, 0, 0]; down[ax] = sideW;
        const pr = { type: 'FB', am: 10, h, tw, label: `FB ${h}x${tw}`, catia: 'RectangularBar' };
        out.stiffs.push({ name: tail, tok: null, a: t3(...A2), b: t3(...B2), down, prof: pr, rev: false, qua: '', src: `REV ${m.name}`, res: `REV 실형상 (${Math.round(A2[0])},${Math.round(A2[1])}) → (${Math.round(B2[0])},${Math.round(B2[1])}) · ${sideW < 0 ? '−' : '+'}${axn} 쪽 · 웨브 실제 형상(끝단·Lug 포함)은 SDD 모드`, len, fromRev: true, revT: m.T });
      }
      out.rev.push(`패널 전체 = REV 실형상 [Confirmed]: ${plates.map(q => q.name).join(' · ')} — 경계 꼭짓점 ${mo[0].poly.length} · 보강재 ${out.stiffs.length} · Flange ${out.flanges.length} · SDD는 REV 삼각형 그대로 (Web 형상·Slot·구멍)`);
      return out;
    }
    // REV에만 있는 부재 묶음 → REV 패널 (scheme 없음)
    function revOnlyPanels(taken) {
      const G = new Map();
      for (const q of RV.plates) { const k = keyOf(q.name); if (!k || taken.has(k)) continue; (G.get(k) || G.set(k, []).get(k)).push(q); }
      const out = [];
      for (const [k, qs] of G) {
        const S = new Map(); for (const q of qs) { const sk = q.axis + Math.round(q.c); (S.get(sk) || S.set(sk, []).get(sk)).push(q); }
        const ar = q => (q.bb.hi[0] - q.bb.lo[0] + 1) * (q.bb.hi[1] - q.bb.lo[1] + 1) * (q.bb.hi[2] - q.bb.lo[2] + 1) / (q.t + 1);
        const main = [...S.values()].sort((a, b) => b.reduce((s2, q) => s2 + ar(q), 0) - a.reduce((s2, q) => s2 + ar(q), 0))[0];
        try { const p = buildRev(k, main, null, null, [main[0].axis, main[0].c]); p.revOnly = true; p.notes.push('scheme 없음 — REV에만 있는 부재 (이웃 블록 등)'); out.push(p); } catch (e) { }
      }
      return out;
    }
    // REV 패널의 실제 Slot → 같은 Slot 코드(CUT 형식)를 쓰는 scheme 패널에 형상 적용
    function revSlotTemplates(rp, P) {
      const TPL = {}, used = new Set(), N = rp.revPanel.notches || [], M = rp.revPanel.moulded;
      const insideM = q => { let c = false; for (let i = 0, j = M.length - 1; i < M.length; j = i++) { const a = M[i], b = M[j]; if (((a[1] > q[1]) !== (b[1] > q[1])) && q[0] < (b[0] - a[0]) * (q[1] - a[1]) / (b[1] - a[1]) + a[0]) c = !c; } return c; };
      const side = rp.plane && P ? (planeOf(P).sym === 'S' ? -1 : 1) : 1;
      for (const st of P.sts.filter(s2 => s2.kw === 'CUT')) {
        const p0 = st.parts[0], typ = p0[0], q = p0.find(x => x[0] === "'"), nm = q ? unq(q).toUpperCase() : '', hullSide = nm === 'DMHULL' || /^DMS/.test(nm);
        for (const ref of p0.filter(x => /^(ST|SL|L)-?\d/.test(x)).flatMap(expand)) {
          if (TPL[typ]) continue; let yExp; try { yExp = side * T.lp(ref[0] === 'L' ? +ref.slice(1) / 10 : +ref.replace(/^\D+/, ''), 'Y'); } catch (e) { continue; }
          let best = null;
          N.forEach((nt, k) => { if (used.has(k)) return; const zs = nt.pts.map(p => p[1]), ys = nt.pts.map(p => p[0]), em = (nt.edge[0][1] + nt.edge[1][1]) / 2;
            if (hullSide !== (em < 1500)) return; if (Math.max(...ys) - Math.min(...ys) < 120) return;
            if (yExp < Math.min(...ys) - 150 || yExp > Math.max(...ys) + 150) return; const dd = Math.abs((Math.min(...ys) + Math.max(...ys)) / 2 - yExp); if (!best || dd < best.dd) best = { k, nt, dd }; });
          if (!best) continue; used.add(best.k);
          const nt = best.nt, a = nt.edge[0], b = nt.edge[1]; let d = [b[0] - a[0], b[1] - a[1]]; const Ld = Math.hypot(...d); d = [d[0] / Ld, d[1] / Ld]; if (d[0] < 0) d = [-d[0], -d[1]];
          let nI = [-d[1], d[0]]; const mid = [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2]; if (!insideM([mid[0] + nI[0] * 60, mid[1] + nI[1] * 60])) nI = [-nI[0], -nI[1]];
          const tt0 = (yExp - a[0]) / (d[0] || 1e-9), A = [a[0] + d[0] * tt0, a[1] + d[1] * tt0];
          let pts = nt.pts.map(p => [Math.round(((p[0] - A[0]) * d[0] + (p[1] - A[1]) * d[1]) * 10) / 10, Math.round(((p[0] - A[0]) * nI[0] + (p[1] - A[1]) * nI[1]) * 10) / 10]);
          if (pts[0][0] > pts[pts.length - 1][0]) pts.reverse();
          if (pts[0][0] > 60 || pts[pts.length - 1][0] < -60 || Math.max(...pts.map(p => p[1])) < 150) { used.delete(best.k); continue; }   // 웨브 위치(u=0)가 Slot 입구 안에 없으면(빌지 Longi 위치 차이 등) 견본으로 쓰지 않음
          TPL[typ] = { pts, src: `REV ${rp.revPanel.src[0]} · ${nm} ${ref}`, depth: Math.max(...pts.map(p => p[1])), w: pts[pts.length - 1][0] - pts[0][0] };
        }
      }
      return TPL;
    }
    function hullElement(nm, ctx) {
      if (RV && ctx.plane[0] === 'X') { const s = RV.sectionAt(ctx.plane[1]); if (s) return revHullX(s, nm, ctx); }
      if (RV && ctx.plane[0] === 'Z' && Math.abs(ctx.plane[1]) < 1 && RV.sections.length) {   // 바닥판 위 선체 곡선 = REV 단면들의 평저 끝선
        const S = RV.sections, pts = S.map(q => [q.x, ctx.side * q.yFlat]);
        if (A) { const lo = S[0].x, hi = S[S.length - 1].x; const pre = [], post = []; for (let x = lo - 20000; x < lo - 1; x += 2000) pre.push([x, ctx.side * AH.at(x).yf]); for (let x = hi + 2000; x <= hi + 20000; x += 2000) post.push([x, ctx.side * AH.at(x).yf]);
          ctx.approx.add(`선체 곡선 '${nm}': REV 범위(X ${f0(lo)}~${f0(hi)}) 밖은 근사 평저 끝선으로 연장`); pts.unshift(...pre); pts.push(...post); }
        ctx.rev.add(`선체 곡선 '${nm}' = REV 평저 끝선 (${S.map(q => q.src.replace(/^5485-/, '').replace(/ \+ .*/, '') + ' Y ' + f0(q.yFlat)).join(' · ')})`);
        return { kind: 'poly', pts, rev: true, ref: nm + ' (REV)' };
      }
      if (hull) { const sec = ctx.plane[0] === 'X' ? hullSection(hull, ctx.plane) : null; if (sec) return sec; }
      if (A && ctx.plane[0] === 'X') { ctx.approx.add(`선체 경계 '${nm}' = 근사 선체 단면 (평저 반폭 ${Math.round(AH.at(ctx.plane[1]).yf)} · 상승 ${(Math.atan(AH.at(ctx.plane[1]).s) * 180 / Math.PI).toFixed(1)}°)`); const e = AH.sectionX(ctx.plane[1]); e.ref = nm + ' (근사)'; return e; }
      if (A && ctx.plane[0] === 'Z' && Math.abs(ctx.plane[1]) < 1) { ctx.approx.add(`선체 곡선 '${nm}' = 근사 평저 끝선 (Y = 평저 반폭)`); const e = AH.flatLine(ctx.side); e.ref = nm + ' (근사)'; return e; }
      if (!hull) throw new Error(`선체 곡면 '${nm}' (IGES 없음)`);
      throw new Error(`선체 곡면 '${nm}'이 ${ctx.plane[0]}=${Math.round(ctx.plane[1])}를 포함하지 않음 (IGES 범위 ${ctx.plane[0]} ${Math.round(hull.lo['XYZ'.indexOf(ctx.plane[0])])}~${Math.round(hull.hi['XYZ'.indexOf(ctx.plane[0])])})`);
    }
    // stiffener of another panel crossing this plane -> 2D point (+ web direction)
    function crossPoint(name, ref, ctx) {
      const iA = 'XYZ'.indexOf(ctx.plane[0]), [ua, va] = AX[ctx.plane[0]].map(a => 'XYZ'.indexOf(a));
      if (name === 'DMHULL' || /^DMS/.test(name)) {
        const m = /^L(\d+)$/.exec(ref); if (!m) throw new Error(`선체 참조 ${ref}`);
        const y = ctx.side * T.lp(+m[1] / 10, 'Y');
        if (ctx.plane[0] !== 'X') throw new Error('선체 Longi 교차(X 평면만)');
        let z;
        if (hull) { const sec = hullSection(hull, ctx.plane); if (sec) { const x = intersect(sec, lineConst(0, y)); if (x.length) z = x[0].pt[1]; } }
        if (z === undefined && RV) { const s = RV.sectionAt(ctx.plane[1]); if (s) { const zz = s.z(y); if (zz !== null) { z = zz; ctx.rev.add(`선체 Longi ${ref}: Y는 LP${+m[1] / 10} 규칙 (${f0(y)}) · Z ${zz.toFixed(1)} = REV ${s.how === 'exact' ? '실제' : '보간'} 단면 위`); } else if (!A) throw new Error(`선체 Longi ${ref} Y ${f0(y)}: REV 단면(Y ${f0(s.yEnd)}까지) 밖`); else ctx.approx.add(`선체 Longi ${ref} Y ${f0(y)}: REV 단면 끝(Y ${f0(s.yEnd)}) 밖 → 근사 선체`); } }
        if (z === undefined) { if (!A) throw new Error(`선체 Longi ${ref} (IGES 범위 밖)`); z = AH.z(ctx.plane[1], y); ctx.approx.add(`선체 Longi L${m[1]} = Y LP${+m[1] / 10} (${Math.round(y)}) · 근사 선체 위`); }
        return { pt: [y, z], dir: [0, 1] };
      }
      const r = res.get(name) || ghostMap.get(name);
      if (r && r.status !== 'need') {
        if (r.ghost) ctx.assume.add(`'${name}' scheme 없음 → '${r.assume[0].match(/'([^']+)'를/)[1]}' 대칭 형상의 보강재 사용`);
        const st = r.stiffs.find(s => s.name === ref) || r.stiffs.find(s => s.tok && (s.tok === 'LP' + ref.slice(2) || s.tok === 'LP' + (ctx.side * +ref.slice(2))) && ref.startsWith('SL'));
        if (st) { const a = st.a, b = st.b, da = a[iA] - ctx.plane[1], db = b[iA] - ctx.plane[1];
          if (Math.abs(b[iA] - a[iA]) > 1e-9) { const f = (ctx.plane[1] - a[iA]) / (b[iA] - a[iA]), p = [0, 1, 2].map(k => a[k] + (b[k] - a[k]) * f);
            if (f > -0.05 && f < 1.05) return { pt: [p[ua], p[va]], dir: [st.down[ua], st.down[va]], st, ghost: !!r.ghost }; } }
      }
      const pp = panelPlane(name, ctx); if (!pp) throw new Error(`패널 '${name}' 없음`);
      const ln = planeLine(pp.plane, ctx); if (!ln) throw new Error(`'${name}' 평면 평행`);
      const m = /^(?:ST|SL)(-?\d+)$/.exec(ref); if (!m) throw new Error(`참조 ${ref}`);
      if (!A) throw new Error(`'${name}' ${ref} 위치 모름`);
      const yR = T.lp(+m[1], 'Y'), ky = AX[ctx.plane[0]].indexOf('Y'); if (ky < 0) throw new Error(`'${name}' ${ref}: Y 축 없음`);
      const rl = lineConst(ky, yR), x = xLL(ln.p, ln.d, rl.p, rl.d); if (!x) throw new Error(`${ref} 교점 없음`);
      ctx.approx.add(`'${name}' ${ref} = Y LP${m[1]} (${Math.round(yR)}, 이름 규칙)`);
      return { pt: [ln.p[0] + ln.d[0] * x[0], ln.p[1] + ln.d[1] * x[0]], dir: ky === 0 ? [0, 1] : [1, 0] };
    }
    function element(part, ctx, curves) {   // one boundary / limit element -> 2D element or throws reason
      const [d, fl] = attrs(part), axes = AX[ctx.plane[0]];
      if (d.SUR) return hullElement(unq(d.SUR[0]), ctx);
      const q = fl.find(x => x[0] === "'");
      if (fl.includes('CRO')) {
        const nm = q ? unq(q).toUpperCase() : '', ref = fl.find(x => /^(ST|SL|L)-?\d/.test(x));
        if (!nm || !ref) throw new Error(`교차 경계 형식 (${part.join(',')})`);
        try { const c = crossPoint(nm, ref, ctx); const e = { kind: 'line', p: c.pt, d: c.dir }; e.ref = `CRO ${nm} ${ref}`; return e; }
        catch (er) { throw new Error(`교차 보강재 경계 ${nm} ${ref}: ${er.message}`); }
      }
      if (q) {
        const nm = unq(q).toUpperCase();
        if (curves[nm]) { if (curves[nm].skip) return curves[nm]; if (curves[nm].err) throw new Error(`곡선 '${nm}': ${curves[nm].err}`); return curves[nm]; }
        if (nm === 'DMHULL' || /^DMS\d/.test(nm)) return hullElement(nm, ctx);
        const pp = panelPlane(nm, ctx); if (!pp) throw new Error(`패널/곡선 '${nm}' 없음`);
        const ln = planeLine(pp.plane, ctx); if (!ln) throw new Error(`'${nm}'이 같은 방향 평면`); ln.ref = nm + (pp.how === 'rule' ? ' (근사)' : ''); return ln;
      }
      const has = k => k in d;
      for (const [a, b] of [[axes[0], axes[1]]]) {
        if (has(a + 'T') || has(b + 'T')) { const p0 = [val(d[a][0], a, ctx), val(d[b][0], b, ctx)], p1 = [val((d[a + 'T'] || d[a])[0], a, ctx), val((d[b + 'T'] || d[b])[0], b, ctx)]; return line2(p0, p1); }
        if (has(a + '1') && has(a + '2')) return line2([val(d[a + '1'][0], a, ctx), val(d[b + '1'][0], b, ctx)], [val(d[a + '2'][0], a, ctx), val(d[b + '2'][0], b, ctx)]);
        if (has(a) && !has(b)) return lineConst(0, val(d[a][0], a, ctx));
        if (has(b) && !has(a)) return lineConst(1, val(d[b][0], b, ctx));
      }
      throw new Error(`경계 요소 해석 불가 (${part.join(',')})`);
    }
    function curve(st, ctx) {
      const parts = st.parts, nm = unq(parts[0].find(x => x[0] === "'") || "'?'").toUpperCase();
      try {
        if (parts[0].includes('YZ') || parts[0].includes('XY') || parts[0].includes('XZ')) {
          const pts = []; parts.forEach((p, k) => {
            const nums = p.filter(x => /^R?-?[\d.]+$/.test(x));
            if (k === 0) { pts.push([+nums[nums.length - 2], +nums[nums.length - 1]]); return; }
            const kind = nums[0], q = [+nums[1], +nums[2]];
            if (kind[0] === 'R') pts.push(...arcPts(pts[pts.length - 1], q, +kind.slice(1))); else pts.push(q);
          });
          return [nm, { kind: 'poly', pts }];
        }
        if (parts.length === 1) { const e = element(parts[0].filter(x => x[0] !== "'"), ctx, {}); e.ref = nm; return [nm, e]; }   // straight curve = infinite line [E]
        if (A) {                            // multi-part curve: first part = single straight line -> approximation, else skip the element
          try { const p0 = parts[0].filter(x => x[0] !== "'" && !/^(COL|LTY)=/.test(x) && x !== 'REV'); const [d0] = attrs(p0), axes = AX[ctx.plane[0]];
            if (Object.keys(d0).filter(k => axes.includes(k)).length === 1 && parts.length >= 4) { const e = element(p0, ctx, {}); e.ref = nm + ' (근사: 첫 구간)'; ctx.approx.add(`곡선 '${nm}'(${parts.length}구간) → 첫 구간 직선으로 근사`); return [nm, e]; } } catch (e) { }
          return [nm, { skip: true, err: '여러 구간 곡선', ref: nm }];
        }
        throw new Error('여러 구간 곡선(패널·점 기준)');
      } catch (er) { return [nm, A ? { skip: true, err: er.message, ref: nm } : { err: er.message }]; }
    }
    function point(st, ctx, curves) {
      const [d, fl] = attrs(st.parts[0]), no = (d.NO || ['?'])[0], axes = AX[ctx.plane[0]];
      const offs = p => { const o = [...p]; if (d.DU) o[0] += +d.DU[0]; if (d.DV) o[1] += +d.DV[0]; axes.forEach((a, k) => { if (d['D' + a]) o[k] += +d['D' + a][0]; }); return o; };
      if (fl.includes('CRO')) {
        const q = fl.find(x => x[0] === "'"), ref = fl.find(x => /^(ST|SL|L)-?\d/.test(x)); if (!q || !ref) throw new Error(`P${no}: 교차점 형식`);
        try { return [no, offs(crossPoint(unq(q).toUpperCase(), ref, ctx).pt)]; } catch (e) { throw new Error(`P${no}: 교차점(CRO) ${unq(q)} ${ref} — ${e.message}`); }
      }
      if (d.COR) return [no, { cor: +d.COR[0] }];
      if (fl.includes('INT') && st.parts.length > 1) {
        const p0 = st.parts[0].filter(x => !/^(NO|SID|DY|DV|DU|DZ|M1|M2)=/.test(x) && x !== 'INT' && x !== 'REF' && !/^(TOP|BOT|PS|SB|DIS)$/.test(x));
        const e1 = element(p0, ctx, curves); if (e1.skip) throw new Error(`P${no}: 곡선 생략됨`);
        const [d2] = attrs(st.parts[1]);
        let e2;
        if ((axes[0] + '2') in d2 || (axes[1] + '2') in d2) { const k = (axes[0] + '2') in d2 ? 0 : 1; e2 = lineConst(k, val(d2[axes[k] + '2'][0], axes[k], ctx)); }
        else { const p1 = st.parts[1].filter(x => !/^(SID|SI2|M1|M2)=/.test(x)); e2 = element(p1, ctx, curves); if (e2.skip) throw new Error(`P${no}: 곡선 생략됨`); }
        const x = intersect(e1, e2);
        if (!x.length) throw new Error(`P${no}: 교점 없음`); return [no, offs(x[0].pt)];
      }
      throw new Error(`P${no}: 형식 미지원`);
    }

    function resolvePanel(P) {
      const pl = planeOf(P), ctx = { plane: null, pts: {}, assume: new Set(), approx: new Set(), rev: new Set(), why: [], side: 1 },
        out = { name: P.name, file: P.file, status: 'need', why: [], assume: [], approx: [], rev: [], plates: [], seams: [], stiffs: [], flanges: [], holes: [], notes: [] };
      if (!pl) { out.why.push('PAN에 지지 평면 없음'); return out; }
      out.sym = SYM[pl.sym] || pl.sym; out.pan = P.sts.find(s => s.kw === 'PAN').raw; ctx.side = pl.sym === 'S' ? -1 : 1;
      try { ctx.plane = [pl.axis, val(pl.tok, pl.axis)]; } catch (e) { out.why.push(e.message); return out; }
      out.plane = ctx.plane; const curves = {};
      let bou = null; const deferredPts = [];
      const fin = () => { out.assume = [...ctx.assume]; out.approx = [...ctx.approx]; out.rev = [...ctx.rev]; return out; };
      for (const st of P.sts) {
        try {
          if (st.kw === 'CUR') { const [n, e] = curve(st, ctx); curves[n] = e; }
          else if (st.kw === 'POI') { const [n, p] = point(st, ctx, curves); if (p.cor) deferredPts.push([n, p.cor]); else ctx.pts[n] = p; }
          else if (st.kw === 'BOU') bou = st;
        } catch (e) { if (st.kw === 'POI') ctx.badPts = (ctx.badPts || []).concat(e.message); }
        if (st.kw === 'BOU') break;
      }
      if (!bou) { out.why.push('BOU 없음'); return fin(); }
      // curves defined by points (CUR after POI) may need a second chance now that points exist
      for (const st of P.sts) { if (st.kw === 'BOU') break; if (st.kw === 'CUR') { const nm = unq(st.parts[0].find(x => x[0] === "'") || "'?'").toUpperCase(); if (curves[nm] && (curves[nm].err || curves[nm].skip)) { const [n, e] = curve(st, ctx); curves[n] = e; } } }
      const els = [];
      bou.parts.forEach((part, idx) => { try { const e = element(part, ctx, curves); e.idx = idx; if (e.skip) { out.notes.push(`경계 ${idx + 1}번 '${e.ref}' 생략 (근사: 인접 경계를 바로 연결)`); return; } els.push(e); } catch (e) { out.why.push(e.message); } });
      if (out.why.length) { if (ctx.badPts) out.why.push(...ctx.badPts); Object.entries(curves).forEach(([k, c]) => { if (c.skip || c.err) out.why.push(`곡선 '${k}': ${c.err || '생략'}`); }); out.why = [...new Set(out.why)]; return fin(); }
      // polygon: v_i = e_i ∩ e_{i+1}
      let n, V;
      const resolveAgain = () => { n = els.length; V = [];
      for (let i = 0; i < n; i++) {
        const a = els[i], b = els[(i + 1) % n], x = intersect(a, b);
        if (!x.length && (A || RV) && a.kind === 'line' && b.kind === 'line' && Math.abs(a.d[0] * b.d[1] - a.d[1] * b.d[0]) < 1e-9 * Math.hypot(...a.d) * Math.hypot(...b.d) && Math.abs((b.p[0] - a.p[0]) * a.d[1] - (b.p[1] - a.p[1]) * a.d[0]) < 1e-3 * Math.hypot(...a.d)) {
          out.notes.push(`경계 ${a.idx + 1}·${b.idx + 1} 같은 평면 (${a.ref || ''} · ${b.ref || ''}) → 하나로 합침${A ? ' (근사)' : ''}`); els.splice((i + 1) % n, 1); return resolveAgain(); }
        if (!x.length) { out.why.push(`경계 ${a.idx + 1}·${b.idx + 1} 교점 없음${a.ref || b.ref ? ` (${[a.ref, b.ref].filter(Boolean).join(' · ')})` : ''}`); return false; }
        let best = x[0];
        if (x.length > 1 && V.length) { const pv = V[V.length - 1].pt; best = x.reduce((m, q) => Math.hypot(q.pt[0] - pv[0], q.pt[1] - pv[1]) > Math.hypot(m.pt[0] - pv[0], m.pt[1] - pv[1]) ? m : q); }
        V.push(best);
      }
      return true; };
      if (!resolveAgain()) return fin();
      const poly = [], edges = {};
      for (let i = 0; i < n; i++) {
        const e = els[i], vin = V[(i - 1 + n) % n], vout = V[i], start = poly.length;
        poly.push(vin.pt);
        if (e.kind === 'poly') poly.push(...polyBetween(e, vin.tb, vout.ta));
        edges[e.idx] = { from: start, el: e, i };
      }
      Object.values(edges).forEach(ed => { const nx = Object.values(edges).find(o => o.i === ed.i + 1); ed.to = nx ? nx.from : poly.length; });
      // drop duplicate consecutive vertices
      for (let i = poly.length - 1; i > 0; i--) if (Math.hypot(poly[i][0] - poly[i - 1][0], poly[i][1] - poly[i - 1][1]) < 0.5) { poly.splice(i, 1); Object.values(edges).forEach(ed => { if (ed.from >= i) ed.from--; if (ed.to >= i) ed.to--; }); }
      if (Math.abs(area(poly)) < 10) { out.why.push('경계 다각형 면적 0'); return fin(); }
      deferredPts.forEach(([no, c]) => { if (V[c - 1]) ctx.pts[no] = V[(c - 2 + n) % n].pt; });
      ctx.poly = poly;
      { let after = false; for (const st of P.sts) { if (st.kw === 'BOU') { after = true; continue; } if (!after || st.kw !== 'POI') continue;
          try { const [nn, p] = point(st, ctx, curves); if (p.cor) { if (V[p.cor - 1]) ctx.pts[nn] = V[(p.cor - 2 + n) % n].pt; } else ctx.pts[nn] = p; } catch (e) { out.notes.push(e.message); } } }
      const lbl = e => e.ref ? `'${e.ref}'` : e.kind === 'poly' ? `곡선 ${e.pts.length}점` : (e.d[0] === 0 ? `${AX[ctx.plane[0]][0]}=${Math.round(e.p[0])}` : e.d[1] === 0 ? `${AX[ctx.plane[0]][1]}=${Math.round(e.p[1])}` : `선 (${e.p.map(Math.round)})→(${[e.p[0] + e.d[0], e.p[1] + e.d[1]].map(Math.round)})`);
      out.boundary = { src: bou.raw, poly, n: els.length, resolved: els.map(lbl).join(' / '), curve: P.sts.filter(s => s.kw === 'CUR').map(s => s.raw).join('\n') };
      const pn = dirOf({ X: 'FOR', Y: 'PS', Z: 'TOP' }[ctx.plane[0]]);
      // ---- seams -> pieces
      let pieces = [poly];
      for (const st of P.sts.filter(s => s.kw === 'SEA')) {
        const [d, fl] = attrs(st.parts[0]), axes = AX[ctx.plane[0]];
        let done = false;
        for (let k = 0; k < 2 && !done; k++) {
          const a = axes[k]; if (!(a in d) || (a + 'T') in d) continue;
          for (const tok of d[a]) for (const t of expand(tok)) {
            let c; try { c = val(t, a, ctx); } catch (e) { out.notes.push(`Seam ${t}: ${e.message}`); continue; }
            const ln = lineConst(k, c), ext = clipLine(ln.p, ln.d, poly); if (!ext) continue;
            const A2 = [ln.p[0] + ln.d[0] * ext[0], ln.p[1] + ln.d[1] * ext[0]], B = [ln.p[0] + ln.d[0] * ext[1], ln.p[1] + ln.d[1] * ext[1]];
            out.seams.push({ a: to3(ctx.plane, ...A2), b: to3(ctx.plane, ...B), src: st.raw, res: `${a}=${Math.round(c)}` });
            pieces = pieces.flatMap(pc => splitPoly(pc, ln.p, ln.d)); done = true;
          }
        }
        if (!done) out.notes.push(`Seam 미표시 (곡선·점·경계 평행 기준): ${st.raw.slice(0, 60)}`);
      }
      // ---- plates
      const plas = P.sts.filter(s => s.kw === 'PLA'), usedPieces = new Set();
      for (const st of plas) {
        const [d] = attrs(st.parts[0]), axes = AX[ctx.plane[0]], mat = d.MAT.map(Number), poss = (d.POS || ['?']).flatMap(x => expand(x.replace(/:$/, '')));
        let pts = [];
        try {
          if (d.U && d.V) { const U = d.U.flatMap(expand), Vv = d.V.flatMap(expand); pts = [[val(U[0], axes[0], ctx), val(Vv[0], axes[1], ctx)]]; }
          else if (d[axes[0]] && d[axes[1]]) { const A1 = d[axes[0]].flatMap(expand), B = d[axes[1]].flatMap(expand), m = Math.max(A1.length, B.length); for (let i = 0; i < m; i++) pts.push([val(A1[Math.min(i, A1.length - 1)], axes[0], ctx), val(B[Math.min(i, B.length - 1)], axes[1], ctx)]); }
        } catch (e) { out.notes.push(`Plate 점: ${e.message}`); }
        if (!pts.length) pts = [null];
        pts.forEach((q, i) => {
          let pc = q ? pieces.find(pp => inside(pp, q)) : pieces.find((pp, k) => !usedPieces.has(k)) || pieces[0];
          if (!pc && q) { pc = pieces.find((pp, k) => !usedPieces.has(k)); if (pc) out.notes.push(`Plate POS${poss[i] || '?'}: 기준점이 해석 경계 밖 → 남은 영역에 배정 (근사)`); }
          if (!pc) { out.notes.push(`Plate POS${poss[i] || '?'}: 점이 패널 밖`); return; }
          usedPieces.add(pieces.indexOf(pc));
          out.plates.push({ pos: poss[Math.min(i, poss.length - 1)], mat: mat[0], qua: (d.QUA || [''])[0], msi: (d.MSI || [''])[0] + (mat.length > 1 ? ` · 테이퍼 MAT=${d.MAT.join(',')}` : ''),
            poly3: pc.map(p => to3(ctx.plane, ...p)), n: pn, side: (d.MSI || [''])[0], src: st.raw, res: q ? `점 (${q.map(Math.round)}) 포함 영역` : '패널 전체' });
        });
      }
      // ---- stiffeners
      const lines = {};                    // 'ST11' / 'SL-6' -> {p,d}
      const stis = P.sts.filter(s => s.kw === 'STI');
      const locs = st => {
        const [d] = attrs(st.parts[0]), axes = AX[ctx.plane[0]], out2 = [];
        if ((axes[0] + 'T') in d || (axes[1] + 'T') in d) {
          const p0 = [val(d[axes[0]][0], axes[0], ctx), val(d[axes[1]][0], axes[1], ctx)], p1 = [val((d[axes[0] + 'T'] || d[axes[0]])[0], axes[0], ctx), val((d[axes[1] + 'T'] || d[axes[1]])[0], axes[1], ctx)];
          out2.push({ ...line2(p0, p1), tok: 'slant' }); return out2;
        }
        for (let k = 0; k < 2; k++) { const a = axes[k]; if (!(a in d)) continue; for (const tok of d[a]) for (const t of expand(tok)) { const ln = lineConst(k, val(t, a, ctx)); ln.tok = t; out2.push(ln); } }
        if (!out2.length && d.LIM && d.M1 && +d.LIM[0] > 0) {   // v06: LIM=n, M1=거리 → 경계 n번(직선)에 평행, 안쪽으로 M1
          const ed = edges[+d.LIM[0] - 1], e = ed && ed.el;
          if (e && e.kind === 'line') { const L0 = Math.hypot(e.d[0], e.d[1]), nrm = [-e.d[1] / L0, e.d[0] / L0], c = poly.reduce((s2, q) => [s2[0] + q[0] / poly.length, s2[1] + q[1] / poly.length], [0, 0]);
            const sg = ((c[0] - e.p[0]) * nrm[0] + (c[1] - e.p[1]) * nrm[1]) > 0 ? 1 : -1, m1 = +d.M1[0];
            out2.push({ kind: 'line', p: [e.p[0] + nrm[0] * m1 * sg, e.p[1] + nrm[1] * m1 * sg], d: e.d, tok: `경계${d.LIM[0]}+${m1}` }); }
        }
        return out2;
      };
      const ownBracket = q => unq(q).toUpperCase().startsWith(P.name + '-');
      const quoted = part => part.find(x => x[0] === "'" && !ownBracket(x));
      const refsOf = part => part.filter(x => /^(ST|SL|L|F)-?\d/.test(x)).flatMap(expand);
      const pr0 = st => prof(attrs(st.parts[0])[0].PRO);
      const pushSt = (st, d, A2, B, nm, ln) => {
        const pr = prof(d.PRO), dn = dirOf((d.SID || [''])[0]) || pn.map(x => -x);
        out.stiffs.push({ name: nm, tok: ln && ln.tok, a: to3(ctx.plane, ...A2), b: to3(ctx.plane, ...B), down: dn, prof: pr, rev: attrs(st.parts[0])[1].includes('REV'), qua: (d.QUA || [''])[0], src: st.raw, res: `(${A2.map(Math.round)}) → (${B.map(Math.round)})`, len: Math.hypot(B[0] - A2[0], B[1] - A2[1]) });
      };
      const endPt = (name, ref) => {                // v04: end on the face of the other panel's stiffener, not on its moulded line [A]
        const c = crossPoint(name, ref, ctx); if (name === 'DMHULL' || /^DMS/.test(name) || !c.st || !c.st.prof || !c.st.prof.h) return c.pt;
        const h = c.st.prof.h, q = [c.pt[0] + c.dir[0] * h, c.pt[1] + c.dir[1] * h];
        ctx.assume.add(`Frame 보강재 끝 = '${name}' 보강재 면에 닿음 (몰드선에서 ${c.st.prof.type} ${h}만큼 띄움${c.ghost ? ' · ' + name + '는 가정 패널' : ''})`);
        return q;
      };
      // pass 1: stiffeners defined between stiffeners of two other panels / the hull (no own location)
      const pass1 = new Set();
      for (const st of stis) {
        const [d] = attrs(st.parts[0]); let L = []; try { L = locs(st); } catch (e) { }
        const q1 = quoted(st.parts[0]), q2 = quoted(st.parts[1] || []);
        if (L.length || !q1 || !q2 || d.LIM) continue;
        pass1.add(st);
        const r1 = refsOf(st.parts[0]), r2 = refsOf(st.parts[1]), tags = (d.TAG || []).flatMap(expand), nS = Math.max(r1.length, r2.length);
        for (let i = 0; i < nS; i++) {
          const a1 = r1[Math.min(i, r1.length - 1)], a2 = r2[Math.min(i, r2.length - 1)];
          try {
            const A2 = endPt(unq(q1).toUpperCase(), a1), B = endPt(unq(q2).toUpperCase(), a2), ln = line2(A2, B);
            const nm = tags[i] ? 'ST' + tags[i] : (a1.startsWith('L') ? 'SL' + (+a1.slice(1) / 10) : a1);
            lines[nm] = ln; if (/^SL/.test(a1)) lines[a1] = ln; if (/^L\d/.test(a1)) lines['SL' + (+a1.slice(1) / 10)] = ln;
            pushSt(st, d, A2, B, `${nm}`, null);
          } catch (e) { out.notes.push(`보강재 ${tags[i] || a1}: ${e.message}`); }
        }
      }
      for (const st of stis) {
        if (pass1.has(st)) continue;
        try { const [d] = attrs(st.parts[0]), L = locs(st), tags = (d.TAG || []).flatMap(expand);
          L.forEach((ln, i) => { if (tags[i]) lines['ST' + tags[i]] = ln; const m = /^LP(-?[\d.]+)$/.exec(ln.tok || ''); if (m && !lines['SL' + m[1]]) lines['SL' + m[1]] = ln; });
        } catch (e) { }
      }
      const refT = (ref, ln, part) => {
        const qn = part && quoted(part);
        if (qn) { const c = crossPoint(unq(qn).toUpperCase(), ref, ctx).pt, k = Math.abs(ln.d[0]) > Math.abs(ln.d[1]) ? 0 : 1; return (c[k] - ln.p[k]) / ln.d[k]; }
        if (/^(ST|SL)-?\d/.test(ref)) {
          let r = lines[ref];
          if (!r && ref.startsWith('SL')) { try { const k = AX[ctx.plane[0]].indexOf('Y'); if (k >= 0) r = lineConst(k, T.lp(ref.slice(2), 'Y')); } catch (e) { } }
          if (!r) throw new Error(`참조 ${ref} 없음`);
          const x = xLL(ln.p, ln.d, r.p, r.d); if (!x) throw new Error(`${ref}와 평행`); return x[0];
        }
        throw new Error(`참조 ${ref} 미지원`);
      };
      for (const st of stis) {
        if (pass1.has(st)) continue;
        const [d] = attrs(st.parts[0]); let L;
        try { L = locs(st); } catch (e) { out.notes.push(`보강재 위치: ${e.message}`); continue; }
        if (!L.length) { out.notes.push(`보강재 위치 형식 미지원 (${(st.raw.match(/LIM=-?\d+, M1=[\d.]+/) || ['기준 없음'])[0]})`); continue; }
        const tags = (d.TAG || []).flatMap(expand), e1 = refsOf(st.parts[0]).filter(x => !/^F/.test(x)), part2 = st.parts[1] || [], [d2] = attrs(part2), e2 = refsOf(part2).filter(x => !/^F/.test(x));
        const axes = AX[ctx.plane[0]];
        const nSt = Math.max(L.length, e1.length, e2.length, tags.length);
        const f1 = v => +(+v).toFixed(1);
        const inPoly = q => { let c = false; for (let a = 0, b = poly.length - 1; a < poly.length; b = a++) { const A0 = poly[a], B0 = poly[b]; if ((A0[1] > q[1]) !== (B0[1] > q[1]) && q[0] < (B0[0] - A0[0]) * (q[1] - A0[1]) / (B0[1] - A0[1]) + A0[0]) c = !c; } return c; };
        for (const ln of L) if (ln.tok === 'slant') {        // v06: 경사 보강재 시작점 ≠ 끝 제한 기준점(Pn) 위치면 그 점으로 평행 이동 (FR69A: 시작 Y=LP5 = 제한 Y2=LP5+38의 기준) [A]
          for (const [dd, key] of [[d2, axes[0] + '2'], [d2, axes[1] + '2'], [d, axes[0] + '1'], [d, axes[1] + '1']]) {
            const m = dd[key] && /^P(\d+)([+-][\d.]+)?$/.exec(dd[key][0]), pt = m && ctx.pts[m[1]]; if (!pt) continue;
            const k = axes.indexOf(key[0]), sh = pt[k] - ln.p[k]; if (Math.abs(sh) < 1) break; ln.p = ln.p.slice(); ln.p[k] += sh;
            ctx.approx.add(`경사 보강재 ${axes[0]}=${f1(ln.p[0] - (k === 0 ? sh : 0))}~ 시작점이 끝 제한 기준점과 어긋남 (근사 선체 ≠ 실제 선체) → ${key}의 기준점 P${m[1]}(${key[0]} ${Math.round(pt[k])})에 시작점을 맞춰 ${key[0]} 방향으로 ${Math.round(sh)} 평행 이동 (FR69A와 같은 배치: 시작점 = Longi 위치)`);
            break; }
        }
        for (let i = 0; i < nSt; i++) { const ln = L[Math.min(i, L.length - 1)];
          try {
            const ext = clipLine(ln.p, ln.d, poly); if (!ext) throw new Error('패널 밖');
            let t0 = ext[0], t1 = ext[1];
            const r1 = e1.length ? e1[Math.min(i, e1.length - 1)] : null, r2 = e2.length ? e2[Math.min(i, e2.length - 1)] : null;
            const lim1 = axes.map(a => d[a + '1'] && (a + '1')).find(Boolean), lim2 = axes.map(a => d2[a + '2'] && (a + '2')).find(Boolean);
            const tAt = (key, dd) => { const a = key[0], k = axes.indexOf(a), c = val(dd[key][0], a, ctx); return (c - ln.p[k]) / (ln.d[k] || 1e-12); };
            if (r1 && r2) { t0 = refT(r1, ln, st.parts[0]); t1 = refT(r2, ln, part2); }
            else { if (r1) t0 = refT(r1, ln, st.parts[0]); if (r2) t1 = refT(r2, ln, part2); if (lim1) t0 = tAt(lim1, d); if (lim2) t1 = tAt(lim2, d2); }
            const A2 = [ln.p[0] + ln.d[0] * t0, ln.p[1] + ln.d[1] * t0], B = [ln.p[0] + ln.d[0] * t1, ln.p[1] + ln.d[1] * t1];
            const nm = tags[i] ? 'ST' + tags[i] : (unq((d.AS3 || [''])[0]) || ln.tok || 'STI') + (nSt > 1 && !tags[i] ? `·${ln.tok}` : '');
            pushSt(st, d, A2, B, nm, ln);
          } catch (e) { out.notes.push(`보강재 ${tags[i] || ln.tok || ''}: ${e.message}`); }
        }
      }
      // ---- flanges along a boundary element (LIM=n)
      for (const st of P.sts.filter(s => s.kw === 'FLA')) {
        const [d] = attrs(st.parts[0]); const lim = d.LIM ? +d.LIM[0] : null, ed = lim ? edges[lim - 1] : null;
        if (!ed) { out.notes.push(`Flange 기준 미지원: ${st.raw.slice(0, 50)}`); continue; }
        const path = poly.slice(ed.from, Math.min(ed.to + 1, poly.length)); if (ed.to >= poly.length) path.push(poly[0]);
        const pr = prof(d.PRO);
        out.flanges.push({ path: path.map(p => to3(ctx.plane, ...p)), w: pr.h, t: pr.tw, prof: pr, qua: (d.QUA || [''])[0], src: st.raw, res: `경계 ${lim}번 요소를 따라 ${path.length}점` });
      }
      // ---- openings
      const seen = new Set();
      const cen = poly.reduce((s, p) => [s[0] + p[0] / poly.length, s[1] + p[1] / poly.length], [0, 0]);
      for (const st of P.sts.filter(s => s.kw === 'HOL')) {
        const [d] = attrs(st.parts[0]), typ = st.parts[0][0], axes = AX[ctx.plane[0]], m = /^([A-Z]+)([\d.*]+)$/.exec(typ);
        if (!m) continue; const dims = m[2].split('*').map(Number), w = dims[0], h = dims[1] || dims[0];
        try {
          if (d.U && d.V) { const q = [val(d.U[0], axes[0], ctx), val(d.V[0], axes[1], ctx)], key = q.map(Math.round).join(); if (seen.has(key)) continue; seen.add(key);
            out.holes.push({ c: to3(ctx.plane, ...q), w, h, n: pn, u: to3([ctx.plane[0], 0], 1, 0), typ, src: st.raw, res: `중심 (${q.map(Math.round)})`, approx: false }); continue; }
          const refs = st.parts[0].filter(x => /^(ST|SL)-?\d/.test(x)).flatMap(expand), k0 = axes.findIndex(a => a in d);
          if (k0 >= 0 && refs.length) {
            for (const xt of d[axes[k0]].flatMap(expand)) { const c = val(xt, axes[k0], ctx);
              for (const r of refs) { const ln = lines[r]; if (!ln) continue; const cl = lineConst(k0, c), x = xLL(cl.p, cl.d, ln.p, ln.d); if (!x) continue;
                const q = [cl.p[0] + cl.d[0] * x[0], cl.p[1] + cl.d[1] * x[0]], m1 = +((d.M1 || ['0'])[0]); q[1 - k0] -= (m1 + h / 2);
                out.holes.push({ c: to3(ctx.plane, ...q), w, h, n: pn, u: to3([ctx.plane[0], 0], k0 === 0 ? 0 : 1, k0 === 0 ? 1 : 0), typ, src: st.raw, res: `${axes[k0]}=${Math.round(c)}, ${r} 옆 (M1=${m1})`, approx: true }); } }
            continue;
          }
          if (k0 >= 0 && d.LIM && edges[+d.LIM[0] - 1]) {      // along boundary element LIM at given coordinates, M1 inside
            const ed = edges[+d.LIM[0] - 1], path = poly.slice(ed.from, Math.min(ed.to + 1, poly.length)); if (ed.to >= poly.length) path.push(poly[0]);
            const el = { kind: 'poly', pts: path }, m1 = +((d.M1 || ['0'])[0]);
            for (const xt of d[axes[k0]].flatMap(expand)) { let c; try { c = val(xt, axes[k0], ctx); } catch (e) { out.notes.push(`Opening ${xt}: ${e.message}`); continue; }
              const x = intersect(el, lineConst(k0, c)); if (!x.length) continue;
              const p = x[0].pt, s = Math.floor(x[0].ta), a = path[s], b = path[Math.min(s + 1, path.length - 1)]; let nrm = [-(b[1] - a[1]), b[0] - a[0]]; const l = Math.hypot(...nrm) || 1; nrm = [nrm[0] / l, nrm[1] / l];
              if ((cen[0] - p[0]) * nrm[0] + (cen[1] - p[1]) * nrm[1] < 0) nrm = [-nrm[0], -nrm[1]];
              const off = m1 + h / 2, q = [p[0] + nrm[0] * off, p[1] + nrm[1] * off];
              out.holes.push({ c: to3(ctx.plane, ...q), w, h, n: pn, u: to3([ctx.plane[0], 0], ...(Math.abs(b[0] - a[0]) > Math.abs(b[1] - a[1]) ? [1, 0] : [0, 1])), typ, src: st.raw, res: `경계 ${d.LIM[0]}번에서 ${axes[k0]}=${Math.round(c)}, 안쪽 ${m1}`, approx: true }); }
            continue;
          }
          out.notes.push(`Opening 위치 미지원: ${st.raw.slice(0, 50)}`);
        } catch (e) { out.notes.push(`Opening: ${e.message}`); }
      }
      const ncut = P.sts.filter(s => s.kw === 'CUT').length, nnot = P.sts.filter(s => s.kw === 'NOT').length;
      // ---- v07 SDD: Slot(CUT) · Endcut(STI CUT=) · Corner notch(NOT R/KS COR=) [A: 크기 규칙은 가정]
      out.sdd = { slots: [], endcuts: [], notches: [], skipped: [] };
      const f0 = v => Math.round(v).toLocaleString('en-US');
      const inP = q => { let c = false; for (let a = 0, b = poly.length - 1; a < poly.length; b = a++) { const A0 = poly[a], B0 = poly[b]; if ((A0[1] > q[1]) !== (B0[1] > q[1]) && q[0] < (B0[0] - A0[0]) * (q[1] - A0[1]) / (B0[1] - A0[1]) + A0[0]) c = !c; } return c; };
      const v3 = (x, y) => to3([ctx.plane[0], 0], x, y);
      const profByLP = (lp) => {               // 같은 LP의 Deck Longi 단면 (선체 Longi 단면 가정)
        for (const r of res.values()) if (r && r.status === 'ok' && r.plane && r.plane[0] === 'Z') { const st = r.stiffs.find(q => q.tok === 'LP' + lp || q.tok === 'LP-' + lp || new RegExp('LP-?' + lp + '$').test(q.name)); if (st) return [st.prof, `'${r.name}' LP${lp} Longi 단면`]; }
        return null; };
      const profByFamily = (nm) => {           // 같은 계열 패널(222-TT1B → *-TT1A)의 대표 단면
        const fam = (nm.match(/-(\D+\d)/) || [])[1]; if (!fam) return null;
        for (const r of [...res.values(), ...ghostMap.values()]) if (r && r.stiffs && r.name.includes('-' + fam) && r.name !== nm) { const st = r.stiffs.find(q => q.prof && q.prof.type === 'T') || r.stiffs[0]; if (st) return [st.prof, `'${r.name}'의 ${st.prof.label} 단면`]; }
        return null; };
      for (const st of P.sts.filter(s2 => s2.kw === 'CUT')) {
        const p0 = st.parts[0], typ = p0[0], q = p0.find(x => x[0] === "'"), nm = q ? unq(q).toUpperCase() : '', [d] = attrs(p0);
        const refs = p0.filter(x => /^(ST|SL|L)-?\d/.test(x)).flatMap(expand);
        const collar = ['PO1', 'PO2'].filter(k => d[k]).map(k => `${k}=${d[k][0]}`).join(' ');
        for (const ref of refs) {
          let c; try { c = crossPoint(nm, ref, ctx); } catch (e) { out.sdd.skipped.push(`Slot ${typ} ${nm} ${ref}: ${e.message}`); continue; }
          let pr = c.st && c.st.prof, how = c.st ? `'${nm}' ${ref} 보강재 단면${c.ghost ? ' (가정 패널)' : ''}` : null, asm = !c.st;
          if (!pr && (nm === 'DMHULL' || /^DMS/.test(nm))) { const r2 = profByLP(+ref.slice(1) / 10); if (r2) [pr, how] = r2; }
          if (!pr) { const r2 = profByFamily(nm); if (r2) [pr, how] = r2; }
          if (!pr) { pr = { type: 'FB', h: 200, tw: 15, label: 'FB 200x15' }; how = '단면 모름 → FB 200x15 가정'; }
          const cat = slotCatalog(pr), w = cat.uR - cat.uL, dep = cat.depth;
          let dir = c.dir.slice(); const L0 = Math.hypot(dir[0], dir[1]) || 1; dir = [dir[0] / L0, dir[1] / L0];
          if (!inP([c.pt[0] + dir[0] * 60, c.pt[1] + dir[1] * 60])) dir = [-dir[0], -dir[1]];
          // v10: 경사진 판 가장자리 — Slot 벽은 웨브와 평행(inward) 유지, 윗변(v=0)은 가장자리를 따라가도록 전단(shear)
          let kSh = 0; { let best = 1e9, eb = null; for (let i = 0; i < poly.length; i++) { const A = poly[i], B = poly[(i + 1) % poly.length], ex = B[0] - A[0], ey = B[1] - A[1], Le = Math.hypot(ex, ey); if (Le < 1) continue;
              const tt = Math.max(0, Math.min(Le, ((c.pt[0] - A[0]) * ex + (c.pt[1] - A[1]) * ey) / Le)), dd = Math.hypot(A[0] + ex / Le * tt - c.pt[0], A[1] + ey / Le * tt - c.pt[1]); if (dd < best) { best = dd; eb = [ex / Le, ey / Le]; } }
            if (eb && best < 200) { const ne = [-eb[1], eb[0]], al = [-dir[1], dir[0]], dn = dir[0] * ne[0] + dir[1] * ne[1]; if (Math.abs(dn) > 0.3) { const k = -(al[0] * ne[0] + al[1] * ne[1]) / dn; if (Math.abs(k) < 1) kSh = k; } } }
          out.sdd.slots.push({ c: to3(ctx.plane, ...c.pt), inward: v3(...dir), along: v3(-dir[1], dir[0]), w, h: dep, typ, ref: `${nm} ${ref}`, collar, prof: pr, how, approx: asm || (ctx.approx.size > 0 && nm !== '' && !res.has(nm)),
            shape: cat.pts.map(([uu, vv]) => [uu, vv + kSh * uu]), shear: kSh, cat,
            src: st.raw, res: `${typ} · ${nm} ${ref} 관통 → 구조상세 Slot 표준 (D ${f0(cat.D)} · W = d+t+15 = ${f0(cat.W)} · R ${cat.R} · R' ${cat.Rp}) · ${how}` });
        }
      }
      for (const s2 of out.stiffs) {
        const st = stis.find(x => x.raw === s2.src); if (!st) continue;
        const ends = [[attrs(st.parts[0])[0], 'start', s2.a, s2.b], [attrs(st.parts[1] || [])[0], 'end', s2.b, s2.a]];
        for (const [dd, which, at, other] of ends) if (dd && dd.CUT) out.sdd.endcuts.push({ stiff: s2.name, which, at, other, down: s2.down, prof: s2.prof, code: dd.CUT.join(','), con: (dd.CON || [''])[0], src: st.raw,
          res: `${s2.name} ${which === 'start' ? '시작' : '끝'} · CUT=${dd.CUT.join(',')}${dd.CON ? ' · CON=' + dd.CON[0] : ''} (Endcut 이름 매핑 필요)` });
      }
      for (const st of P.sts.filter(s2 => s2.kw === 'NOT')) {
        const p0 = st.parts[0], typ = p0[0], [d] = attrs(p0), m = /^(R|KS)([\d.]+)$/.exec(typ);
        if (!m || !d.COR) { out.sdd.skipped.push(`Notch ${typ} — 위치 형식 미지원 (${st.raw.slice(5, 60)})`); continue; }
        for (const k of d.COR.flatMap(expand)) { const v = V[(+k - 2 + n) % n]; if (!v) continue;
          out.sdd.notches.push({ c: to3(ctx.plane, ...v.pt), kind: m[1], size: +m[2], typ, src: st.raw, res: `코너 ${k} · ${m[1] === 'R' ? '라운드 R' + m[2] : '모따기 ' + m[2]}` }); }
      }
      if (ncut) out.notes.push(`Slot(CUT) ${ncut}문장 → SDD Slot ${out.sdd.slots.length}개`); if (nnot) out.notes.push(`Notch ${nnot}문장 → 코너 ${out.sdd.notches.length}개 (나머지 미표시)`);
      out.status = 'ok';
      return fin();
    }
    // v05 생성 순서 Rule — 참조 그래프 위상 정렬 [D]
    //   1) 다른 패널을 참조하는 문장(BOU·POI·CUR·STI·CUT·FLA·NOT·HOL…)의 패널 이름 = 먼저 있어야 하는 패널
    //   2) 동시에 만들 수 있으면 부재 종류 순: Deck(Z) → Girder/L.BHD(Y) → Floor/Web(X) → Bracket, 그다음 이름 순
    //   3) scheme 없는 패널은 반대 현(222↔232) 패널이 있으면 대칭 가정 패널로 만들어 원본 바로 뒤에 둠
    //   4) 선체(DMHULL·DMS*)는 0단계 외부 참조, 순환이 생기면 2)의 순서로 끊고 표시
    const ghostMap = new Map(), list = [...folder.panels.values()];
    const isBracket = name => /^\d{3}-[A-Z0-9]+-/.test(name) && folder.panels.has(name.replace(/-[A-Z0-9]+$/, '')) || /-B\d|-B[A-Z]?\d*$/.test(name);
    const rankOf = (name, axis) => isBracket(name) ? 3 : axis === 'Z' ? 0 : axis === 'Y' ? 1 : 2;
    const refsOfPanel = P => { const out = new Map();
      for (const st of P.sts) for (const m of st.raw.matchAll(/'(\d{3}-[A-Z0-9-]+|DMHULL|DMS\d+)'/gi)) {
        const r = m[1].toUpperCase(); if (r === P.name || r.startsWith(P.name + '-')) continue;
        if (!out.has(r)) out.set(r, new Set()); out.get(r).add(st.kw); }
      return out; };
    const nodes = new Map();             // name -> {name, ghost, src, rank, deps:[{name,kws,kind}]}
    for (const P of list) { const pl = planeOf(P); nodes.set(P.name, { name: P.name, ghost: false, rank: rankOf(P.name, pl && pl.axis), refs: refsOfPanel(P) }); }
    for (const P of list) for (const r of nodes.get(P.name).refs.keys()) {
      if (nodes.has(r) || r === 'DMHULL' || /^DMS/.test(r)) continue; const s = sibling(r);
      if (s) { const pl = planeOf(s); nodes.set(r, { name: r, ghost: true, src: s.name, rank: rankOf(r, pl && pl.axis), refs: new Map([[s.name, new Set(['대칭 원본'])]]) }); }
    }
    for (const nd of nodes.values()) nd.deps = [...nd.refs].map(([r, k]) => ({ name: r, kws: [...k], kind: r === 'DMHULL' || /^DMS/.test(r) ? 'hull' : nodes.has(r) ? (nodes.get(r).ghost ? 'ghost' : 'panel') : 'missing' }));
    const need = nd => nd.deps.filter(d => d.kind === 'panel' || d.kind === 'ghost').map(d => d.name);
    const done = new Set(), order = [], cmp = (a, b) => a.rank - b.rank || a.name.localeCompare(b.name);
    while (done.size < nodes.size) {
      const left = [...nodes.values()].filter(nd => !done.has(nd.name));
      let ready = left.filter(nd => need(nd).every(n => done.has(n))).sort(cmp), cycle = false;
      if (!ready.length) { ready = left.sort(cmp); cycle = true; }
      const nd = ready[0]; done.add(nd.name); order.push({ n: order.length + 1, name: nd.name, ghost: nd.ghost, src: nd.src, rank: nd.rank, deps: nd.deps, cycle, waitFor: cycle ? need(nd).filter(n => !done.has(n)) : [] });
      if (!nd.ghost) { const P0 = folder.panels.get(nd.name), r0 = resolvePanel(P0); res.set(nd.name, (RV && revPanel(P0, r0)) || r0); continue; }
      const r = res.get(nd.src); if (!r || r.status !== 'ok' || r.plane[0] === 'Y') { order[order.length - 1].skip = true; continue; }
      const mir = p => [p[0], -p[1], p[2]], name = nd.name;
      ghostMap.set(name, { name, file: `(없음 — ${r.file} 대칭)`, status: 'ghost', ghost: true, plane: r.plane, why: [], notes: [], approx: [], assume: [`'${name}' scheme 없음 → '${nd.src}'를 중심선 대칭으로 뒤집어 가정 패널로 먼저 생성 (이 패널을 참조하는 패널보다 앞)`],
        plates: r.plates.map(q => ({ ...q, poly3: q.poly3.map(mir) })), seams: [], stiffs: r.stiffs.map(q => ({ ...q, a: mir(q.a), b: mir(q.b), tok: q.tok && q.tok.replace(/^LP-/, 'LP') })), flanges: [], holes: [], boundary: r.boundary });
    }
    const panels = list.map(p => res.get(p.name));
    const ghosts = [...ghostMap.values()].filter(g => panels.some(p => p.status === 'ok' && (p.assume.some(a => a.includes(`'${g.name}'`)))));
    // v11: 빠진 Floor 가정 — scheme 있는 222-FR69A를 다른 Frame 위치로 복사(222) · 중심선 대칭(232) [A, 비교용]
    const copies = [], src = res.get('222-FR69A');
    if (opts.floorCopies !== false && src && src.status === 'ok') {
      const x0 = src.plane[1], frs = [68, 69, 70, 71].filter(f => { try { T.fr(f); return true; } catch (e) { return false; } });
      for (const side of [222, 232]) for (const f of frs) {
        const name = `${side}-FR${f}A`; if (folder.panels.has(name) || res.has(name) || (side === 222 && f === 69)) continue;
        const dx = T.fr(f) - x0, my = side === 232 ? -1 : 1, P = q => [q[0] + dx, my * q[1], q[2]], V = q => [q[0], my * q[1], q[2]];
        const cp = { name, file: `(없음 — ${src.file} ${side === 232 ? '대칭 · ' : ''}FR${f} 복사)`, status: 'ghost', ghost: true, copyOf: src.name, plane: ['X', src.plane[1] + dx], why: [], notes: [], approx: src.approx.slice(),
          assume: [`'${name}' scheme 없음 → '${src.name}'를 FR${f}(X ${Math.round(T.fr(f))})로 ${side === 232 ? '옮기고 중심선 대칭으로 뒤집어' : '옮겨'} 만든 비교용 가정 Floor — Slot·구멍·보강재 위치는 FR69 기준 그대로`],
          plates: src.plates.map(q => ({ ...q, poly3: q.poly3.map(P) })), seams: src.seams.map(q => ({ ...q, a: P(q.a), b: P(q.b) })),
          stiffs: src.stiffs.map(q => ({ ...q, a: P(q.a), b: P(q.b), down: V(q.down) })), flanges: src.flanges.map(q => ({ ...q, path: q.path.map(P) })),
          holes: src.holes.map(q => ({ ...q, c: P(q.c), u: V(q.u) })), boundary: { ...src.boundary, poly: src.boundary.poly.map(q => [my * q[0], q[1]]) },
          sdd: src.sdd ? { slots: src.sdd.slots.map(q => ({ ...q, c: P(q.c), inward: V(q.inward), along: V(q.along) })), endcuts: src.sdd.endcuts.map(q => ({ ...q, at: P(q.at), other: P(q.other), down: V(q.down) })),
            notches: src.sdd.notches.map(q => ({ ...q, c: P(q.c) })), skipped: [] } : null };
        if (cp.sdd) for (const e of cp.sdd.endcuts) { const st = cp.stiffs.find(q => q.src === e.src && (len3(sub3(q.a, e.at)) < 1 || len3(sub3(q.b, e.at)) < 1)); if (st) e.at = len3(sub3(st.a, e.at)) < 1 ? st.a : st.b; }
        copies.push(cp);
      }
    }
    const ordered = order.filter(o => !o.ghost || ghosts.some(g => g.name === o.name));
    for (const cp of copies) ordered.push({ name: cp.name, ghost: true, src: cp.copyOf, rank: 2, deps: [{ name: cp.copyOf, kws: ['복사 원본'], kind: 'panel' }], cycle: false, waitFor: [] });
    if (RV) {   // v23: REV Slot → 형식·파라미터 인식 → (1) REV 패널 Slot을 파라미터로 다시 생성 (2) 같은 CUT 코드 scheme Slot에 단면 기준 규칙 적용
      const SPm = (typeof SlotParam !== 'undefined' ? SlotParam : (typeof require !== 'undefined' ? require('./slot_param.js') : null));
      if (opts.revOnly !== false && RV.revOnlyOn !== false) { const taken = new Set([...panels.filter(Boolean).map(p => p.name.toUpperCase()), ...copies.map(p => p.name.toUpperCase())]); revOnly = revOnlyPanels(taken); }
      const firstT = re => { for (const p of panels) if (p && re.test(p.name) && p.stiffs) { const st = p.stiffs.find(q => q.prof && q.prof.type === 'T'); if (st) return st.prof; } return null; };
      const PROF = { hull: firstT(/-000$/) || { type: 'T', h: 625, bf: 200, tw: 12.5, tf: 25, label: 'T 625x200x12.5x25' }, tt: firstT(/TT1A$/) || { type: 'T', h: 600, bf: 200, tw: 12.5, tf: 25, label: 'T 600x200x12.5x25' } };
      const RULE = {}, stat = { rev: 0, fit: 0, raw: 0, applied: 0 };
      if (SPm) for (const rp of [...panels.filter(p => p && p.revPanel), ...revOnly]) {
        if (rp.plane[0] !== 'X') continue;
        const P = rp.revOnly ? null : folder.panels.get(rp.name), want = P ? cutWants(P) : [];
        for (const nt of rp.revPanel.notches || []) {
          const a = nt.edge[0], b = nt.edge[1], k = (b[1] - a[1]) / ((b[0] - a[0]) || 1e-9), zl = y => a[1] + k * (y - a[0]), top = (a[1] + b[1]) / 2 > 1500, sgn = top ? -1 : 1;
          if (Math.abs(k) > 0.6) continue;                                           // 가로(선체·Tank top 쪽) 변의 Slot만
          let pts = nt.pts.map(q => [q[0], Math.abs(q[1] - zl(q[0]))]); if (pts[0][0] > pts[pts.length - 1][0]) pts.reverse();
          const y0 = Math.min(...pts.map(q => q[0])), W = Math.max(...pts.map(q => q[0])) - y0, Hn = Math.max(...pts.map(q => q[1])); if (W < 120 || Hn < 60) continue;
          const loc = pts.map(q => [q[0] - y0, q[1]]), pr = top ? PROF.tt : PROF.hull;
          let Q = null; try { Q = SPm.recognize(loc, pr); } catch (e) { Q = null; }
          stat.rev++; const good = Q && Q.dev.max <= 15; if (good) stat.fit++; else stat.raw++;
          const webY = y0 + (Q ? Q.web : 0), c = to3(rp.plane, webY, zl(webY)), inward = [0, 0, sgn], along = [0, 1, 0];
          const base = good ? SPm.build(Q) : loc.map(q => [q[0] - (Q ? Q.web : 0), q[1]]);
          const shape = base.map(([u, v]) => [u, v + sgn * k * u]);
          const fam = Q ? `HWO_SLOT_${Q.fam}${Q.drain ? 'D' : ''}${Q.open ? 'O' : ''}` : 'HWO_SLOT_?';
          rp.sdd.slots.push({ c, inward, along, w: W, h: Hn, typ: fam, ref: 'REV Slot', prof: pr, shape, shear: 0, param: good ? { Q, rule: Q.rule, dev: Q.dev, prof: pr.label } : null, revNotch: true,
            src: `REV ${rp.revPanel.src[0]} · Y ${Math.round(y0)}~${Math.round(y0 + W)} ${top ? '윗변' : '아랫변'}`,
            res: good ? `${fam} 인식 → 파라미터로 다시 생성 · REV와 최대 ${Q.dev.max.toFixed(1)} mm / 평균 ${Q.dev.mean.toFixed(1)} mm` : `형식 인식 안 됨${Q ? ` (최대 편차 ${Q.dev.max.toFixed(0)} mm)` : ''} → REV 원형 그대로 (형식 추가 필요)` });
          // scheme CUT 코드 ↔ 이 Slot (예상 Y로 짝)
          if (good && want.length) { const mid = y0 + W / 2; const w = want.find(x => !x.done && x.top === top && Math.abs(x.y - mid) < W / 2 + 150); if (w) { w.done = true; if (!RULE[w.typ]) RULE[w.typ] = { rule: Q.rule, fam, src: `REV ${rp.revPanel.src[0]} · ${w.nm} ${w.ref}`, dev: Q.dev, prof: pr.label }; } }
        }
        rp.rev.push(`Slot ${rp.sdd.slots.length}곳 = REV 인식 → 파라미터 다시 생성 ${rp.sdd.slots.filter(q => q.param).length} · 형식 없음(REV 원형) ${rp.sdd.slots.filter(q => !q.param).length}`);
      }
      for (const p of [...panels, ...copies]) if (p && p.sdd && p.sdd.slots && p.plane && p.plane[0] === 'X' && !p.revPanel) for (const sl of p.sdd.slots) { const R = RULE[sl.typ]; if (!R) continue;
        const pr = sl.prof && sl.prof.h ? sl.prof : PROF.hull; let Q; try { Q = SPm.fromRule(R.rule, pr); } catch (e) { continue; }
        const sg = (sl.along[1] || 0) >= 0 ? 1 : -1; let sh = SPm.build(Q).map(([u, v]) => [u * sg, v + (sl.shear || 0) * u * sg]); if (sh[0][0] > sh[sh.length - 1][0]) sh.reverse();
        sl.shape = sh; sl.param = { rule: R.rule, prof: pr.label || '', fam: R.fam, src: R.src }; sl.revTpl = null; sl.w = Math.max(...sh.map(q => q[0])) - Math.min(...sh.map(q => q[0])); sl.h = Math.max(...sh.map(q => q[1]));
        sl.res = `${sl.typ} · ${sl.ref} 관통 → Slot 형식 ${R.fam} 규칙 (REV에서 인식: ${R.src}) + 관통 단면 ${pr.label || ''} → 폭 ${Math.round(sl.w)} · 깊이 ${Math.round(sl.h)}`; stat.applied++;
        p.rev = p.rev || []; if (!p.rev.some(t => t.startsWith('Slot 형식'))) p.rev.push(`Slot 형식 규칙 = REV에서 인식한 파라미터 + 관통 단면 (CUT 코드: ${Object.keys(RULE).join(' · ')}) [Derived]`); }
      ctxRevNote = { rules: RULE, stat, prof: PROF };
    }
    function cutWants(P) { const o = []; const side = (planeOf(P) || {}).sym === 'S' ? -1 : 1;
      for (const st of P.sts.filter(s2 => s2.kw === 'CUT')) { const p0 = st.parts[0], typ = p0[0], q = p0.find(x => x[0] === "'"), nm = q ? unq(q).toUpperCase() : '', hull = nm === 'DMHULL' || /^DMS/.test(nm);
        for (const ref of p0.filter(x => /^(ST|SL|L)-?\d/.test(x)).flatMap(expand)) { try { o.push({ typ, nm, ref, top: !hull, y: side * T.lp(ref[0] === 'L' ? +ref.slice(1) / 10 : +ref.replace(/^\D+/, ''), 'Y') }); } catch (e) { } } }
      return o; }
    return { panels: [...panels, ...revOnly], ghosts: [...ghosts, ...copies], order: ordered.map((o, k) => ({ ...o, n: k + 1 })), revSlot: ctxRevNote };
  }

  // ------------------------------------------------------------------ minimal XLSX (GenTab FR / LP) reader — browser only (DecompressionStream)
  async function readXlsx(buf) {
    const dv = new DataView(buf), u8 = new Uint8Array(buf), files = {};
    let eocd = -1; for (let i = buf.byteLength - 22; i >= 0; i--) if (dv.getUint32(i, true) === 0x06054b50) { eocd = i; break; }
    if (eocd < 0) throw new Error('zip 아님');
    let p = dv.getUint32(eocd + 16, true); const n = dv.getUint16(eocd + 10, true);
    for (let k = 0; k < n; k++) {
      const meth = dv.getUint16(p + 10, true), csz = dv.getUint32(p + 20, true), nl = dv.getUint16(p + 28, true), el = dv.getUint16(p + 30, true), cl = dv.getUint16(p + 32, true), off = dv.getUint32(p + 42, true);
      const name = new TextDecoder().decode(u8.slice(p + 46, p + 46 + nl)); p += 46 + nl + el + cl;
      const lnl = dv.getUint16(off + 26, true), lel = dv.getUint16(off + 28, true), data = u8.slice(off + 30 + lnl + lel, off + 30 + lnl + lel + csz);
      files[name] = { meth, data };
    }
    const text = async f => { if (!f) return ''; if (f.meth === 0) return new TextDecoder().decode(f.data); const s = new Blob([f.data]).stream().pipeThrough(new DecompressionStream('deflate-raw')); return await new Response(s).text(); };
    const ss = [...(await text(files['xl/sharedStrings.xml'])).matchAll(/<si>([\s\S]*?)<\/si>/g)].map(m => [...m[1].matchAll(/<t[^>]*>([\s\S]*?)<\/t>/g)].map(x => x[1]).join(''));
    const sheet = await text(files['xl/worksheets/sheet1.xml']), rows = [];
    for (const r of sheet.matchAll(/<row[^>]*>([\s\S]*?)<\/row>/g)) {
      const row = {};
      for (const c of r[1].matchAll(/<c r="([A-Z]+)\d+"([^>]*?)(?:\/>|>([\s\S]*?)<\/c>)/g)) {
        const col = c[1], t = /t="(\w+)"/.exec(c[2]), v = /<v>([\s\S]*?)<\/v>/.exec(c[3] || ''), is = /<t[^>]*>([\s\S]*?)<\/t>/.exec(c[3] || '');
        row[col] = t && t[1] === 's' ? ss[+v[1]] : t && t[1] === 'inlineStr' ? (is ? is[1] : '') : v ? v[1] : '';
      }
      rows.push(row);
    }
    return rows;
  }
  function tablesFromRows(frRows, lpRows, base) {
    const FR = Object.assign({}, base ? base.FR : {}), LPY = Object.assign({}, base ? base.LPY : {}), LPZ = Object.assign({}, base ? base.LPZ : {}); let proj = '';
    if (frRows) { const h = frRows[0], col = k => Object.keys(h).find(c => String(h[c]).trim().toUpperCase() === k);
      const cf = col('FR'), cx = col('X_VALUE'), cp = col('PROJ_NO'); for (const r of frRows.slice(1)) if (r[cf] !== undefined && r[cf] !== '' && r[cx] !== undefined) { FR[+r[cf]] = +r[cx]; proj = proj || r[cp]; } }
    if (lpRows) { const h = lpRows[0], col = k => Object.keys(h).find(c => String(h[c]).trim().toUpperCase() === k);
      const cl = col('LOC'), cn = col('LP'), cv = col('VALUE'); for (const r of lpRows.slice(1)) if (r[cn] !== undefined && r[cn] !== '' && r[cv] !== undefined) (String(r[cl]).trim() === 'Z' ? LPZ : LPY)[+r[cn]] = +r[cv]; }
    return new Tables(FR, LPY, LPZ, { proj });
  }

  const API = { approxHull, area, statements, attrs, expand, Tables, readFolder, resolveAll, loadHull, hullSection, readXlsx, tablesFromRows, prof, AX, to3 };
  if (typeof module !== 'undefined' && module.exports) module.exports = API; else root.SchemeCore = API;
})(typeof window !== 'undefined' ? window : globalThis);


