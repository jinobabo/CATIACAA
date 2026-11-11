"use strict";
/* HWO AM Hull Scheme → CATIA SFD demo v01 — geometry precomputed by the scheme resolver (FR/LP GenTab, PROJ 5485) */
const $ = s => document.querySelector(s);
const esc = s => String(s).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const f0 = v => Math.round(v).toLocaleString('en-US');
const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]], sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const mul = (a, s) => [a[0] * s, a[1] * s, a[2] * s], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const len = a => Math.hypot(a[0], a[1], a[2]), unit = a => { const l = len(a) || 1; return mul(a, 1 / l); };
const rad = d => d * Math.PI / 180;
const ORG = [85000, 0, 1500];                                   // model origin shift (ship coordinates are ~1e5 mm)
const L = p => sub(p, ORG);

/* ---------------- mesh builders (mm) ---------------- */
function MB() { return { p: [], n: [], i: [] }; }
function tri(mb, a, b, c, n) { const k = mb.p.length / 3; mb.p.push(...a, ...b, ...c); mb.n.push(...n, ...n, ...n); mb.i.push(k, k + 1, k + 2); }
function quad(mb, a, b, c, d, n) { tri(mb, a, b, c, n); tri(mb, a, c, d, n); }
function earcut2(P) {                                           // simple ear clipping, returns index triples
  const idx = P.map((_, i) => i), out = [];
  let area = 0; for (let i = 0; i < P.length; i++) { const a = P[i], b = P[(i + 1) % P.length]; area += a[0] * b[1] - b[0] * a[1]; }
  if (area < 0) idx.reverse();
  const inside = (p, a, b, c) => { const s = (u, v, w) => (v[0] - u[0]) * (w[1] - u[1]) - (v[1] - u[1]) * (w[0] - u[0]); return s(a, b, p) >= 0 && s(b, c, p) >= 0 && s(c, a, p) >= 0; };
  let guard = 0;
  while (idx.length > 3 && guard++ < 5000) {
    let cut = false;
    for (let k = 0; k < idx.length; k++) {
      const i0 = idx[(k + idx.length - 1) % idx.length], i1 = idx[k], i2 = idx[(k + 1) % idx.length], a = P[i0], b = P[i1], c = P[i2];
      if ((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]) <= 1e-9) continue;
      if (idx.some(j => j !== i0 && j !== i1 && j !== i2 && inside(P[j], a, b, c))) continue;
      out.push([i0, i1, i2]); idx.splice(k, 1); cut = true; break;
    }
    if (!cut) { for (let k = 1; k < idx.length - 1; k++) out.push([idx[0], idx[k], idx[k + 1]]); return out; }
  }
  if (idx.length === 3) out.push([idx[0], idx[1], idx[2]]);
  return out;
}
function plateMesh(poly3, n, t) {                               // extrude a planar polygon by t along n
  const mb = MB(), u = Math.abs(n[2]) > 0.9 ? [1, 0, 0] : [0, 0, 1], v = cross(n, u);
  const P = poly3.map(L), P2 = P.map(p => [dot(p, u), dot(p, v)]), T = earcut2(P2), off = mul(n, t);
  for (const [a, b, c] of T) { tri(mb, add(P[a], off), add(P[b], off), add(P[c], off), n); tri(mb, P[c], P[b], P[a], mul(n, -1)); }
  for (let i = 0; i < P.length; i++) { const a = P[i], b = P[(i + 1) % P.length]; const sn = unit(cross(sub(b, a), n)); quad(mb, a, b, add(b, off), add(a, off), sn); }
  return mb;
}
function boxMesh(mb, o, ax, ay, az) {                           // o = corner, ax/ay/az = edge vectors
  const P = [o, add(o, ax), add(add(o, ax), ay), add(o, ay)].map(p => p), Q = P.map(p => add(p, az));
  const f = (a, b, c, d) => { const n = unit(cross(sub(b, a), sub(d, a))); quad(mb, a, b, c, d, n); };
  f(P[3], P[2], P[1], P[0]); f(Q[0], Q[1], Q[2], Q[3]);
  for (let i = 0; i < 4; i++) { const j = (i + 1) % 4; f(P[i], P[j], Q[j], Q[i]); }
}
function stiffMesh(s) {                                         // web hangs along s.down from the moulded line
  const mb = MB(), a = L(s.a), b = L(s.b), ax = sub(b, a), dn = s.down, across = unit(cross(unit(ax), dn)), p = s.prof;
  if (p.type === 'T') {
    boxMesh(mb, add(a, mul(across, -p.tw / 2)), ax, mul(dn, p.h - p.tf), mul(across, p.tw));
    boxMesh(mb, add(add(a, mul(dn, p.h - p.tf)), mul(across, -p.bf / 2)), ax, mul(dn, p.tf), mul(across, p.bf));
  } else boxMesh(mb, add(a, mul(across, -p.tw / 2)), ax, mul(dn, p.h), mul(across, p.tw));
  return mb;
}
function flangeMesh(f, n, interior) {                           // face plate along the free edge: width w across the plane, thickness t outwards
  const mb = MB(), P = f.path.map(L);
  for (let i = 0; i < P.length - 1; i++) {
    const a = P[i], b = P[i + 1], d = sub(b, a); if (len(d) < 1e-6) continue;
    let out = unit(cross(d, n)); if (dot(out, sub(mul(add(a, b), 0.5), interior)) < 0) out = mul(out, -1);
    boxMesh(mb, add(a, mul(n, -f.w / 2)), d, mul(out, f.t), mul(n, f.w));
  }
  return mb;
}
function holeMesh(h, t) {                                       // dark rounded opening drawn through the plate
  const mb = MB(), c = L(h.c), n = h.n, u = h.u, v = cross(n, u), N = 28, rx = h.w / 2, ry = h.h / 2, r = Math.min(rx, ry);
  const pts = [];
  for (let k = 0; k < N; k++) {                               // stadium (slot) outline
    const a = 2 * Math.PI * k / N, cx = Math.cos(a), cy = Math.sin(a);
    const x = rx > ry ? Math.sign(cx) * (rx - r) + r * cx : r * cx, y = ry > rx ? Math.sign(cy) * (ry - r) + r * cy : r * cy;
    pts.push(add(add(c, mul(u, x)), mul(v, y)));
  }
  for (const s of [-1, 1]) { const o = mul(n, s > 0 ? t + 3 : -3); for (let k = 0; k < N; k++) tri(mb, add(c, o), add(pts[k], o), add(pts[(k + 1) % N], o), mul(n, s)); }
  return mb;
}
function lineMesh(a, b, n, w) { const mb = MB(), A = L(a), B = L(b), d = sub(B, A), s = mul(unit(cross(d, n)), w / 2); quad(mb, sub(A, s), sub(B, s), add(B, s), add(A, s), n); quad(mb, add(A, s), add(B, s), sub(B, s), sub(A, s), mul(n, -1)); return mb; }

/* ---------------- WebGL ---------------- */
const cv = $('#vp'), gl = cv.getContext('webgl', { antialias: true, alpha: true }) || cv.getContext('experimental-webgl');
let GLOK = !!gl, prog, loc;
if (GLOK) gl.getExtension('OES_element_index_uint');
function sh(type, src) { const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s); if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s)); return s; }
if (GLOK) {
  try {
    prog = gl.createProgram();
    gl.attachShader(prog, sh(gl.VERTEX_SHADER, 'attribute vec3 p;attribute vec3 n;uniform mat4 mvp;uniform mat3 nm;varying vec3 vn;void main(){vn=nm*n;gl_Position=mvp*vec4(p,1.0);}'));
    gl.attachShader(prog, sh(gl.FRAGMENT_SHADER, 'precision mediump float;uniform vec3 col;uniform float al;varying vec3 vn;void main(){vec3 N=normalize(vn);if(!gl_FrontFacing)N=-N;float l=0.38+0.55*max(dot(N,normalize(vec3(0.35,0.55,1.0))),0.0)+0.18*max(dot(N,normalize(vec3(-0.6,-0.3,0.5))),0.0);float sp=pow(max(dot(N,normalize(vec3(0.2,0.3,1.0))),0.0),28.0)*0.18;gl_FragColor=vec4(col*l+sp,al);}'));
    gl.linkProgram(prog); gl.useProgram(prog);
    loc = { p: gl.getAttribLocation(prog, 'p'), n: gl.getAttribLocation(prog, 'n'), mvp: gl.getUniformLocation(prog, 'mvp'), nm: gl.getUniformLocation(prog, 'nm'), col: gl.getUniformLocation(prog, 'col'), al: gl.getUniformLocation(prog, 'al') };
  } catch (e) { GLOK = false; console.error(e); }
}
function upload(mb) {
  const o = { n: mb.i.length };
  o.pb = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, o.pb); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(mb.p), gl.STATIC_DRAW);
  o.nb = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, o.nb); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(mb.n), gl.STATIC_DRAW);
  o.ib = gl.createBuffer(); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, o.ib); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint32Array(mb.i), gl.STATIC_DRAW);
  return o;
}
const persp = (fov, as, n, f) => { const t = 1 / Math.tan(fov / 2); return [t / as, 0, 0, 0, 0, t, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0]; };
function lookAt(e, c, up) { const z = unit(sub(e, c)), x = unit(cross(up, z)), y = cross(z, x); return [x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, -dot(x, e), -dot(y, e), -dot(z, e), 1]; }
function mm(a, b) { const o = new Array(16).fill(0); for (let i = 0; i < 4; i++) for (let j = 0; j < 4; j++) for (let k = 0; k < 4; k++) o[j * 4 + i] += a[k * 4 + i] * b[j * 4 + k]; return o; }
const hex = h => [((h >> 16) & 255) / 255, ((h >> 8) & 255) / 255, (h & 255) / 255];

/* ---------------- model ---------------- */
let PAN = [], OK = [], SRC = {}, HULL = null, MODEL = { dir: '(내장 샘플)', tables: null, tsrc: '', files: [] };
const COL = { approx: [0xe3cd8f, 0xd6bd76, 0xecd9a6, 0xcfb468], ahull: 0xd8c08a, plate: [0x9db8d6, 0x88a9cc, 0xb3c7de, 0x7f9fc3], stiffT: 0x5f7fa6, stiffF: 0x4f9a7a, flange: 0x8e7cc3, hole: 0x2b3440, seam: 0xc2185b, ghost: 0x6b7a8c, sel: 0xf08c1a };
const S = { hullOn: false, ahullOn: true, meshes: [], built: false, shown: 0, sel: null, open: { blk: true }, tab: 0, view: 'summary', ghost: true, holes: true, labels: true, timer: null, panel: null,
            cam: { yaw: rad(-150), pitch: rad(25), dist: 42000, tgt: [0, -2000, 0] }, opt: { pla: true, sti: true, hol: true, fla: true } };
function itemsFor(p) {
  const out = [], gh = !!p.ghost; const _push = out.push.bind(out); out.push = (...a) => _push(...a.map(m => (m.ghost = gh, m)));
  const pn = p.plane[0] === 'Z' ? [0, 0, 1] : p.plane[0] === 'Y' ? [0, 1, 0] : [1, 0, 0];
  p.plates.forEach((q, k) => {
    let t = q.mat, base = q.poly3;
    if (p.plane[0] === 'Y') base = q.poly3.map(v => [v[0], v[1] - t / 2, v[2]]);           // girder: centred (A-5)
    out.push({ id: `${p.name}|PL|${k}`, panel: p.name, kind: 'plate', obj: q, mb: plateMesh(base, pn, t), col: gh ? COL.ghost : (p.approx && p.approx.length ? COL.approx[k % 4] : COL.plate[k % 4]), alpha: gh ? 0.2 : 1, opt: 'pla' });
  });
  p.seams.forEach((s, k) => out.push({ id: `${p.name}|SE|${k}`, panel: p.name, kind: 'seam', obj: s, mb: lineMesh(add(s.a, mul(pn, (p.plates[0] ? p.plates[0].mat : 20) + 4)), add(s.b, mul(pn, (p.plates[0] ? p.plates[0].mat : 20) + 4)), pn, 60), col: gh ? COL.ghost : COL.seam, alpha: gh ? 0.3 : 1, opt: 'pla' }));
  p.stiffs.forEach((s, k) => out.push({ id: `${p.name}|ST|${k}`, panel: p.name, kind: 'stiff', obj: s, mb: stiffMesh(s), col: gh ? COL.ghost : (s.prof.type === 'T' ? COL.stiffT : COL.stiffF), alpha: gh ? 0.2 : 1, opt: 'sti' }));
    p.flanges.forEach((f, k) => {
    const poly = p.boundary.poly, c2 = poly.reduce((a, v) => [a[0] + v[0], a[1] + v[1]], [0, 0]).map(x => x / poly.length);
    const interior = L(SchemeCore.to3(p.plane, c2[0], c2[1]));
    out.push({ id: `${p.name}|FL|${k}`, panel: p.name, kind: 'flange', obj: f, mb: flangeMesh(f, pn, interior), col: COL.flange, alpha: 1, opt: 'fla' });
  });
  if (!gh) p.holes.forEach((h, k) => out.push({ id: `${p.name}|HO|${k}`, panel: p.name, kind: 'hole', obj: h, mb: holeMesh(h, p.plates[0] ? p.plates[0].mat : 20), col: COL.hole, alpha: 1, opt: 'hol' }));
  return out;
}
function bbox(list) { let lo = [1e12, 1e12, 1e12], hi = [-1e12, -1e12, -1e12]; for (const m of list) for (let k = 0; k < m.mb.p.length; k += 3) for (let j = 0; j < 3; j++) { lo[j] = Math.min(lo[j], m.mb.p[k + j]); hi[j] = Math.max(hi[j], m.mb.p[k + j]); } return [lo, hi]; }
function fitView(list) { if (!list.length) return; const [lo, hi] = bbox(list); S.cam.tgt = mul(add(lo, hi), 0.5); S.cam.dist = Math.max(3000, len(sub(hi, lo)) * 1.25); }
function freeAll() { if (GLOK) for (const m of S.meshes) if (m.g) for (const b of [m.g.pb, m.g.nb, m.g.ib]) gl.deleteBuffer(b); S.meshes = []; }

/* ---------------- render ---------------- */
function visible(m) { if (m.kind === 'hull') return S.hullOn; if (m.kind === 'ahull') return S.ahullOn; return m.on && S.opt[m.opt] && (!m.ghost || S.ghost) && (m.kind !== 'hole' || S.holes); }
function render() {
  if (!GLOK) { labels(); return; }
  const w = cv.clientWidth, h = cv.clientHeight, dpr = Math.min(2, window.devicePixelRatio || 1);
  if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(h * dpr)) { cv.width = Math.round(w * dpr); cv.height = Math.round(h * dpr); }
  gl.viewport(0, 0, cv.width, cv.height); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.enable(gl.DEPTH_TEST);
  const c = S.cam, eye = add(c.tgt, mul([Math.cos(c.pitch) * Math.cos(c.yaw), Math.cos(c.pitch) * Math.sin(c.yaw), Math.sin(c.pitch)], c.dist));
  const V = lookAt(eye, c.tgt, [0, 0, 1]), P = persp(rad(35), w / Math.max(1, h), c.dist * 0.02, c.dist * 20), MVP = mm(P, V);
  S.mvp = MVP; S.V = V;
  gl.uniformMatrix4fv(loc.mvp, false, new Float32Array(MVP));
  gl.uniformMatrix3fv(loc.nm, false, new Float32Array([V[0], V[1], V[2], V[4], V[5], V[6], V[8], V[9], V[10]]));
  const draw = m => {
    gl.bindBuffer(gl.ARRAY_BUFFER, m.g.pb); gl.enableVertexAttribArray(loc.p); gl.vertexAttribPointer(loc.p, 3, gl.FLOAT, false, 0, 0);
    gl.bindBuffer(gl.ARRAY_BUFFER, m.g.nb); gl.enableVertexAttribArray(loc.n); gl.vertexAttribPointer(loc.n, 3, gl.FLOAT, false, 0, 0);
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, m.g.ib);
    const sel = S.sel && (S.sel === m.id || (S.sel === 'P:' + m.panel));
    gl.uniform3fv(loc.col, hex(sel ? COL.sel : m.col)); gl.uniform1f(loc.al, sel ? 1 : m.alpha);
    gl.drawElements(gl.TRIANGLES, m.g.n, gl.UNSIGNED_INT, 0);
  };
  const vis = S.meshes.filter(visible);
  gl.disable(gl.BLEND); gl.depthMask(true); vis.filter(m => m.alpha >= 1).forEach(draw);
  gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA); gl.depthMask(false); vis.filter(m => m.alpha < 1).forEach(draw); gl.depthMask(true);
  labels(); triad();
}
function project(p) { const M = S.mvp, w = cv.clientWidth, h = cv.clientHeight; if (!M) return null; const x = M[0] * p[0] + M[4] * p[1] + M[8] * p[2] + M[12], y = M[1] * p[0] + M[5] * p[1] + M[9] * p[2] + M[13], ww = M[3] * p[0] + M[7] * p[1] + M[11] * p[2] + M[15]; return ww <= 0 ? null : [(x / ww * 0.5 + 0.5) * w, (0.5 - y / ww * 0.5) * h]; }
function labels() {
  const Lb = $('#labels'); let html = '';
  if (S.labels && S.mvp) for (const p of OK) {
    if (p.ghost && !S.ghost) continue;
    const ms = S.meshes.filter(m => m.panel === p.name && m.on && m.kind === 'plate'); if (!ms.length) continue;
    const [lo, hi] = bbox(ms), q = project(mul(add(lo, hi), 0.5));
    if (q) html += `<span class="cn" style="left:${q[0].toFixed(0)}px;top:${q[1].toFixed(0)}px">${esc(p.name)}${p.ghost ? ' (가정)' : ''}</span>`;
  }
  Lb.innerHTML = html;
}
function triad() {
  const t = $('#triad'), c = t.getContext('2d'); c.clearRect(0, 0, 192, 192); if (!S.V) return;
  const V = S.V, ax = [[1, 0, 0, '#c23b3b', 'X'], [0, 1, 0, '#1f8a4c', 'Y'], [0, 0, 1, '#0b6bcb', 'Z']];
  c.lineWidth = 4; c.font = '600 22px system-ui';
  for (const [x, y, z, col, n] of ax) { const sx = V[0] * x + V[4] * y + V[8] * z, sy = V[1] * x + V[5] * y + V[9] * z; c.strokeStyle = c.fillStyle = col; c.beginPath(); c.moveTo(96, 96); c.lineTo(96 + sx * 62, 96 - sy * 62); c.stroke(); c.fillText(n, 90 + sx * 80, 104 - sy * 80); }
}

/* ---------------- build (Apply / OK) ---------------- */
function build(animate) {
  clearTimeout(S.timer); freeAll(); S.sel = null;
  const sel = OK.filter(p => p.ghost ? S.ghost : $(`#chk_${cssId(p.name)}`)?.checked !== false);
  const items = []; for (const p of sel) items.push(...itemsFor(p)); if (HULL && HULL.ok) items.push(hullItem()); if (APPROX.on && PAN.some(p => p.approx && p.approx.some(t => /근사 선체|평저/.test(t)))) items.push(ahullItem());
  if (GLOK) for (const m of items) m.g = upload(m.mb);
  S.meshes = items; S.built = true; fitView(items.filter(m => !m.ghost && m.kind !== 'hull' && m.kind !== 'ahull')); S.cam.dist *= 0.9; $('#hint').hidden = true;
  const order = []; for (const p of sel) for (const k of ['plate', 'seam', 'stiff', 'flange', 'hole']) order.push(...items.filter(m => m.panel === p.name && m.kind === k));
  items.filter(m => m.kind === 'hull' || m.kind === 'ahull').forEach(m => m.on = true);
  S.shown = 0; const N = order.length, batch = Math.max(1, Math.ceil(N / 60));
  const step = () => {
    for (let k = 0; k < batch && S.shown < N; k++) order[S.shown++].on = true;
    render(); renderTree();
    const cur = order[Math.min(S.shown, N) - 1];
    prompt(S.shown < N ? `SFD 생성 중… ${cur.panel} · ${KIND[cur.kind]} (${S.shown}/${N})` : `생성 완료 — 패널 ${sel.filter(p => !p.ghost).length}개 · Plate ${cnt('plate')} · 보강재 ${cnt('stiff')} · Opening ${cnt('hole')} · Flange ${cnt('flange')}. Spec Tree에서 객체를 고르면 scheme 원문과 해석 값이 보입니다`);
    if (S.shown < N) S.timer = setTimeout(step, animate ? 30 : 0); else { S.view = 'summary'; renderResult(); }
  };
  step();
}
const KIND = { plate: 'Plate', seam: 'Seam', stiff: 'Stiffener', flange: 'Flange', hole: 'Opening' };
const cnt = k => S.meshes.filter(m => m.kind === k && !m.ghost).length;
const nonGeo = m => m.kind === 'hull' || m.kind === 'ahull';
const cssId = s => s.replace(/[^A-Za-z0-9]/g, '_');

/* ---------------- spec tree ---------------- */
function node(lvl, html, o = {}) {
  return `<div class="node${o.pick ? ' pick' : ''}${S.sel && S.sel === o.id ? ' sel' : ''}${o.dim ? ' hidden-node' : ''}" role="treeitem" style="padding-left:${6 + lvl * 14}px" ${o.id ? `data-id="${esc(o.id)}"` : ''} ${o.tw ? `data-tw="${esc(o.tw)}" aria-expanded="${!!S.open[o.tw]}"` : ''}>` +
    `<span class="tw">${o.tw ? (S.open[o.tw] ? '▾' : '▸') : ''}</span>${o.ico ? `<span class="ico" style="background:${o.ico}"></span>` : ''}<span>${html}</span></div>`;
}
function renderTree() {
  let h = node(0, `<b>${esc(MODEL.block || 'Block')}</b> <span class="dim">${esc(MODEL.dir)} · PROJ ${esc(MODEL.proj || '-')}</span>`, { tw: 'blk', ico: '#26303d' });
  if (S.open.blk) {
    for (const p of PAN) {
      if (p.status === 'need') { h += node(1, `${esc(p.name)} <span class="dim">${esc(p.kind)}</span> <span class="badge">자료 필요</span>`, { id: 'N:' + p.name, pick: 1, dim: 1, ico: '#c9d1dc' }); continue; }
      const ms = S.meshes.filter(m => m.panel === p.name && m.on);
      if (p.ghost && !S.ghost) continue;
      const k = 'P' + p.name;
      h += node(1, `<b>${esc(p.name)}</b> <span class="dim">${esc(p.kind)}</span>${p.ghost ? ' <span class="badge">가정</span>' : ''}${p.approx && p.approx.length ? ' <span class="badge" style="background:#fff6d6;color:#7a5a00;border-color:#e3cd8f">근사</span>' : ''}${S.built && !ms.length ? ' <span class="dim">(대기)</span>' : ''}`, { tw: ms.length ? k : null, id: 'P:' + p.name, pick: 1, ico: p.ghost ? '#b9c2cc' : p.approx && p.approx.length ? '#e3cd8f' : '#7aa7d8' });
      if (S.open[k] && ms.length) for (const kind of ['plate', 'seam', 'stiff', 'flange', 'hole']) {
        const list = ms.filter(m => m.kind === kind); if (!list.length) continue;
        const gk = k + kind; h += node(2, `${KIND[kind]}s <span class="dim">(${list.length})</span>`, { tw: gk, ico: kind === 'hole' ? '#2b3440' : kind === 'seam' ? '#c2185b' : kind === 'flange' ? '#8e7cc3' : '#9db8d6' });
        if (S.open[gk]) for (const m of list) h += node(3, label(m), { id: m.id, pick: 1 });
      }
    }
  }
  $('#tree').innerHTML = h;
}
function label(m) {
  const o = m.obj;
  if (m.kind === 'plate') return `Plate POS${esc(o.pos)} <span class="dim">t${o.mat} ${esc(o.qua)}</span>`;
  if (m.kind === 'seam') return `Seam <span class="dim">${esc(o.res)}</span>`;
  if (m.kind === 'stiff') return `${esc(o.name)} <span class="dim">${esc(o.prof.label)}</span>`;
  if (m.kind === 'flange') return `Flange <span class="dim">${esc(o.prof.label)}</span>`;
  return `${esc(o.typ)}${o.approx ? ' <span class="dim">~</span>' : ''}`;
}
$('#tree').onclick = e => {
  const n = e.target.closest('.node'); if (!n) return;
  if (n.dataset.tw && (e.target.classList.contains('tw') || !n.dataset.id)) { S.open[n.dataset.tw] = !S.open[n.dataset.tw]; renderTree(); return; }
  if (n.dataset.id) select(n.dataset.id);
};
function select(id) {
  S.sel = id; S.view = 'obj'; render(); renderTree(); renderResult();
  const m = S.meshes.find(x => x.id === id);
  $('#selinfo').textContent = m ? `${m.panel} · ${KIND[m.kind]}` : id.slice(2);
}

/* ---------------- result panel ---------------- */
const CATIA = { plate: 'SFD Panel 영역 → SDD Plate (두께·재질)', seam: 'SFD Seam → SDD Plate 분할 (Cutting element)', stiff: 'SFD Stiffener (Section 카탈로그)', flange: 'SFD Flange / Face plate', hole: 'SFD Opening' };
const CAA = { plate: 'CATIStrUseMaterialMngt · CATISddUseProductFactory::CreateProductPlate', seam: 'CATISddUsePlatesMngt::SetCuttingElements → Run', stiff: 'CATIStrUseStiffenerMngt::AddStiffener · SetFirst/SecondSurface', flange: 'CAASfdUcCreateFlange (Use Case)', hole: 'CAASfdUcCreateOpeningOnPanel (Use Case)' };
function srcBlock(t) { return `<pre style="white-space:pre-wrap;font:11.5px var(--font-mono);background:#f6f8fb;border:1px solid var(--line);border-radius:3px;padding:6px;margin:4px 8px">${esc(t)}</pre>`; }
function renderResult() {
  const R = $('#result');
  if (S.view === 'tables') return renderTables();
  if (S.view === 'status') return renderStatus();
  if (S.view === 'src') return renderSrc();
  if (S.view === 'obj' && S.sel) {
    if (S.sel.startsWith('N:')) { const p = PAN.find(q => q.name === S.sel.slice(2)); $('#rtitle').textContent = p.name;
      R.innerHTML = `<div class="sect"><table><tr><th>상태</th><td class="res-warn">생성 보류 — 자료 필요</td></tr><tr><th>종류</th><td>${esc(p.kind)}</td></tr><tr><th>필요한 것</th><td>${esc(p.why)}</td></tr>${p.assume.length ? `<tr><th>가정</th><td>${p.assume.map(esc).join('<br>')}</td></tr>` : ''}<tr><th>scheme</th><td>보강재 문장 ${p.nsti} · Plate 문장 ${p.npla}</td></tr></table></div>${srcBlock(SRC[p.name].text)}`; return; }
    if (S.sel.startsWith('P:')) { const p = PAN.find(q => q.name === S.sel.slice(2)); $('#rtitle').textContent = p.name; R.innerHTML = panelInfo(p); return; }
    const m = S.meshes.find(x => x.id === S.sel); if (!m) return;
    const o = m.obj, p = PAN.find(q => q.name === m.panel); $('#rtitle').textContent = `${m.panel} · ${KIND[m.kind]}`;
    let rows = `<tr><th>CATIA 대상</th><td>${CATIA[m.kind]}</td></tr><tr><th>CAA</th><td class="fx">${CAA[m.kind]}</td></tr><tr><th>해석 값</th><td>${esc(o.res)}</td></tr>`;
    if (m.kind === 'plate') rows += `<tr><th>두께 / 재질</th><td>${o.mat} mm · ${esc(o.qua)}</td></tr><tr><th>Moulded side</th><td>${esc(o.msi)}</td></tr><tr><th>꼭짓점</th><td>${o.poly3.length}점</td></tr>`;
    if (m.kind === 'stiff') rows += `<tr><th>Section</th><td>${esc(o.prof.label)} (AM Type ${o.prof.am} → ${esc(o.prof.catia)})</td></tr><tr><th>재질</th><td>${esc(o.qua)}</td></tr><tr><th>길이</th><td>${f0(o.len)} mm</td></tr><tr><th>시작 → 끝</th><td>(${o.a.map(f0).join(', ')}) → (${o.b.map(f0).join(', ')})</td></tr>`;
    if (m.kind === 'flange') rows += `<tr><th>Section</th><td>${esc(o.prof.label)} · ${esc(o.qua)}</td></tr>`;
    if (m.kind === 'hole') rows += `<tr><th>Type · 크기</th><td>${esc(o.typ)} (${o.w} × ${o.h})</td></tr>${o.approx ? '<tr><th>위치</th><td class="res-warn">근사 — M1 오프셋 방향 확인 필요</td></tr>' : ''}`;
    R.innerHTML = `<div class="sect"><table>${rows}</table></div><div class="sect"><h3>scheme 원문 (${esc(p.file)})</h3>${srcBlock(o.src)}</div>` + approxNote(p) + (p.assume.length ? `<div class="note">${p.assume.map(esc).join('<br>')}</div>` : '');
    return;
  }
  renderSummary();
}
function approxNote(p) { return p.approx && p.approx.length ? `<div class="sect"><h3 style="color:#7a5a00">근사 근거 (${p.approx.length})</h3><div class="note" style="background:#fffaf0;border-left:3px solid #e3cd8f">${p.approx.map(esc).join('<br>')}</div></div>` : ''; }
function panelInfo(p) {
  const ms = S.meshes.filter(m => m.panel === p.name && m.on), c = k => ms.filter(m => m.kind === k).length;
  return `<div class="sect"><table><tr><th>종류</th><td>${esc(p.kind)}</td></tr><tr><th>파일</th><td>${esc(p.file)}</td></tr><tr><th>대칭</th><td>${esc(p.sym || '-')}</td></tr><tr><th>지지 평면</th><td>${p.plane[0]} = ${f0(+p.plane[1])} mm</td></tr>
    <tr><th>경계 (해석)</th><td>${esc(p.boundary.resolved)}</td></tr><tr><th>생성</th><td>Plate ${c('plate')} · Seam ${c('seam')} · 보강재 ${c('stiff')} · Flange ${c('flange')} · Opening ${c('hole')}</td></tr></table></div>
    <div class="sect"><h3>PAN · BOU 원문</h3>${srcBlock((p.pan || '') + '\n' + p.boundary.src + (p.boundary.curve ? '\n' + p.boundary.curve : ''))}</div>` + approxNote(p) + (p.assume.length ? `<div class="note"><b>가정</b><br>${p.assume.map(esc).join('<br>')}</div>` : '') + ((p.notes || []).length ? `<div class="note"><b>생략·참고</b><br>${p.notes.map(esc).join('<br>')}</div>` : '');
}
function renderSummary() {
  $('#rtitle').textContent = '결과 — Scheme → SFD';
  const ok = PAN.filter(p => p.status === 'ok'), need = PAN.filter(p => p.status === 'need');
  let h = `<div class="sect"><div class="sum" style="padding:0 8px"><div><span class="dim">생성 패널</span><b>${ok.length}</b></div><div><span class="dim">근사 포함</span><b>${ok.filter(p => p.approx && p.approx.length).length}</b></div><div><span class="dim">자료 필요</span><b>${need.length}</b></div></div>`;
  if (S.built) h += `<div class="sum" style="padding:6px 8px 0"><div><span class="dim">Plate</span><b>${cnt('plate')}</b></div><div><span class="dim">보강재</span><b>${cnt('stiff')}</b></div><div><span class="dim">Opening</span><b>${cnt('hole')}</b></div></div>`;
  h += `</div><div class="sect"><h3>패널</h3><table class="rep"><tr><th>패널</th><th>상태</th></tr>` + PAN.map(p => `<tr class="pk" data-id="${p.status === 'need' ? 'N:' : 'P:'}${esc(p.name)}" style="cursor:pointer"><td>${esc(p.name)}</td><td>${p.status === 'ok' ? (p.approx && p.approx.length ? '<span class="res-warn">생성 (근사)</span>' : '<span class="res-ok">생성</span>') : p.ghost ? '<span class="res-warn">가정(대칭)</span>' : `<span class="dim">${esc((p.whyAll || [p.why]).slice(0, 2).join(' · '))}${(p.whyAll || []).length > 2 ? ` 외 ${p.whyAll.length - 2}건` : ''}</span>`}</td></tr>`).join('') + '</table></div>';
  h += `<div class="note">좌표: FR·LP GenTab(PROJ 5485)으로 FR67+1410 → X 75,400 처럼 풀었습니다. Hole 중 HE는 위치 근사(~).</div>`;
  $('#result').innerHTML = h;
}
function renderTables() {
  $('#rtitle').textContent = `위치표 — ${MODEL.tsrc}`;
  const T = MODEL.tables, frk = Object.keys(T.FR).map(Number).sort((a, b) => a - b), lo = MODEL.frRange ? MODEL.frRange[0] - 3 : frk[0], hi = MODEL.frRange ? MODEL.frRange[1] + 3 : frk[frk.length - 1];
  const fr = Object.entries(T.FR).filter(([k]) => +k >= lo && +k <= hi).map(([k, v]) => `<tr><td>FR${k}</td><td>${f0(v)}</td></tr>`).join('');
  const lp = Object.entries(T.LPY).slice(0, 16).map(([k, v]) => `<tr><td>LP${k}</td><td>${f0(v)}</td></tr>`).join('');
  $('#result').innerHTML = `<div class="sect"><h3>FR → X (FR${lo}~${hi}, 사용 구간 주변)</h3><table class="rep"><tr><th>FR</th><th>X mm</th></tr>${fr}</table></div>
    <div class="sect"><h3>LP → Y (920 간격, 음수 LP = 우현 −Y)</h3><table class="rep"><tr><th>LP</th><th>Y mm</th></tr>${lp}</table></div>
    <div class="note">FR ${Object.keys(T.FR).length}개 · LP(Y) ${Object.keys(T.LPY).length}개 · LP(Z) ${Object.keys(T.LPZ).length}개. 내장 표의 TANK TOP = Z 3410, scheme 232-TT1A는 Z=3000 — 확인 필요.</div>`;
}
function renderStatus() {
  $('#rtitle').textContent = `판정 보고서 — scheme ${Object.keys(SRC).length}개`;
  $('#result').innerHTML = `<div class="sect"><table class="rep"><tr><th>패널</th><th>종류</th><th>판정</th></tr>` + PAN.map(p => `<tr><td>${esc(p.name)}</td><td class="dim">${esc(p.kind)}</td><td>${p.status === 'ok' ? '<span class="res-ok">생성</span>' + (p.approx && p.approx.length ? ` <span class="res-warn">(근사 ${p.approx.length})</span>` : '') + (p.assume.length ? ' <span class="res-warn">(가정 포함)</span>' : '') : p.ghost ? '<span class="res-warn">대칭 가정</span>' : esc(p.why)}</td></tr>`).join('') +
    `</table></div><div class="sect"><h3>가정</h3><div class="note">${[...new Set(PAN.flatMap(p => p.assume || []))].map(esc).join('<br>')}</div></div>`;
}
function renderSrc() {
  const name = S.sel && S.sel.includes(':') ? S.sel.slice(2) : S.sel ? S.sel.split('|')[0] : '232-TT1A';
  const p = PAN.find(q => q.name === name && SRC[q.name]) || PAN.find(q => SRC[q.name]), src = SRC[p.name];
  $('#rtitle').textContent = `scheme 원문 — ${src.file}`; $('#result').innerHTML = srcBlock(src.text);
}
$('#result').onclick = e => { const r = e.target.closest('tr[data-id]'); if (r) select(r.dataset.id); };

/* ---------------- dialog ---------------- */
function fillDialog() {
  $('#plist').innerHTML = PAN.map(p => `<label class="${p.status === 'need' ? 'dim' : ''}" title="${esc(p.why || p.kind)}"><input type="checkbox" id="chk_${cssId(p.name)}" ${p.status === 'need' ? 'disabled' : 'checked'} ${p.ghost ? 'disabled' : ''}> ${esc(p.name)} <span class="dim">— ${esc(p.status === 'need' ? p.why : p.ghost ? '대칭 가정 (아래 옵션)' : p.kind)}</span></label>`).join('');
}
function openDlg() { fillDialog(); $('#dSrc').textContent = `${MODEL.dir} · *.sch ${Object.keys(SRC).length}개`; $('#dTab').textContent = MODEL.tsrc; $('#dHull').textContent = HULL ? (MODEL.hullNote || HULL.name) : '없음'; $('#sdlg').hidden = true; $('#dlg').hidden = false; prompt(`scheme ${Object.keys(SRC).length}개 · 위치표 ${MODEL.tsrc} 준비 — 생성할 패널을 확인하고 Apply 또는 OK를 누르세요`); }
$('#bApply').onclick = () => { readOpts(); build(true); };
$('#bOK').onclick = () => { readOpts(); build(true); $('#dlg').hidden = true; };
$('#bCancel').onclick = $('#dlgX').onclick = () => { $('#dlg').hidden = true; prompt('명령 취소'); };
function readOpts() { S.opt.pla = true; S.opt.sti = $('#oSti').checked; S.opt.hol = $('#oHol').checked; S.opt.fla = $('#oFla').checked; S.ghost = $('#oGhost').checked; renderTools(); }
function makeDrag(d, hnd) { let s = null;
  hnd.onpointerdown = e => { if (e.target.tagName === 'BUTTON') return; const r = d.getBoundingClientRect(), p = d.parentElement.getBoundingClientRect(); s = [e.clientX - r.left + p.left, e.clientY - r.top + p.top]; hnd.setPointerCapture(e.pointerId); };
  hnd.onpointermove = e => { if (!s) return; d.style.left = (e.clientX - s[0]) + 'px'; d.style.top = (e.clientY - s[1]) + 'px'; d.style.right = 'auto'; };
  hnd.onpointerup = () => { s = null; }; }
makeDrag($('#dlg'), $('#dlgH'));

/* ---------------- action bar ---------------- */
const ICON = { open: '<path d="M2 4h5l1 2h6v7H2z" fill="none" stroke="currentColor"/>', part: '<path d="M3 6l5-3 5 3v5l-5 3-5-3z" fill="none" stroke="currentColor"/><path d="M3 6l5 3 5-3M8 9v5" stroke="currentColor" fill="none"/>',
  tab: '<rect x="2" y="2.5" width="12" height="11" fill="none" stroke="currentColor"/><path d="M2 6h12M2 9.5h12M6.5 2.5v11" stroke="currentColor"/>', rep: '<path d="M3 2h7l3 3v9H3z" fill="none" stroke="currentColor"/><path d="M5 8h6M5 10.5h6M5 5.5h3" stroke="currentColor"/>',
  src: '<path d="M5 4L2 8l3 4M11 4l3 4-3 4" fill="none" stroke="currentColor"/>', iso: '<path d="M8 2l6 3.5v5L8 14l-6-3.5v-5z" fill="none" stroke="currentColor"/>', fit: '<path d="M2 6V2h4M10 2h4v4M14 10v4h-4M6 14H2v-4" fill="none" stroke="currentColor"/>',
  ghost: '<path d="M3 13V7a5 5 0 0 1 10 0v6l-2-1.5L9 13l-1-1.5L7 13l-2-1.5z" fill="none" stroke="currentColor"/>', hole: '<ellipse cx="8" cy="8" rx="6" ry="3.5" fill="none" stroke="currentColor"/>', lbl: '<path d="M2 4h9l3 4-3 4H2z" fill="none" stroke="currentColor"/>',
  sti: '<path d="M2 4h12M8 4v9M5 13h6" stroke="currentColor" fill="none"/>' };
const TABS = [
  { n: 'Scheme 이관', tools: [['open', 'Scheme 열기 (Directory)', () => openSchemeDir()], ['part', 'SFD 생성', () => openDlg()], ['tab', '위치표 FR · LP', () => { S.view = 'tables'; renderResult(); prompt('FR·LP 기호를 mm로 바꾸는 표 (GenTab)'); }],
    ['rep', '판정 보고서', () => { S.view = 'status'; renderResult(); prompt('scheme별 생성 가능 여부 · 근사 · 가정'); }], ['ahull', '근사 설정 (선체 Offset)', () => openApprox()], ['src', 'scheme 원문', () => { S.view = 'src'; renderResult(); prompt('선택한 패널의 scheme 원문'); }]] },
  { n: '보기', tools: [['iso', 'Isometric', () => setView(-150, 25)], ['iso', '아래에서 (보강재)', () => setView(-125, -28)], ['iso', 'Top (Z)', () => setView(-90, 89)], ['iso', 'Front (−Y)', () => setView(-90, 0)], ['iso', 'Section (X)', () => setView(180, 0)],
    ['fit', 'Fit All', () => { fitView(S.meshes.filter(visible)); render(); }],
    ['ghost', '가정 형상 (대칭)', () => { S.ghost = !S.ghost; $('#oGhost').checked = S.ghost; render(); renderTree(); renderTools(); }, () => S.ghost],
    ['sti', '보강재', () => { S.opt.sti = !S.opt.sti; $('#oSti').checked = S.opt.sti; render(); renderTools(); }, () => S.opt.sti],
    ['hole', 'Opening', () => { S.holes = !S.holes; render(); renderTools(); }, () => S.holes], ['hull', '선체 곡면 (IGES)', () => toggleHull(), () => S.hullOn], ['ahull', '근사 선체', () => { S.ahullOn = !S.ahullOn; render(); renderTools(); }, () => S.ahullOn], ['lbl', '패널 이름', () => { S.labels = !S.labels; render(); renderTools(); }, () => S.labels]] },
];
function setView(y, p) { S.cam.yaw = rad(y); S.cam.pitch = rad(p); render(); }
function renderTools() {
  $('#tabs').innerHTML = TABS.map((t, k) => `<button type="button" class="tab" role="tab" aria-selected="${k === S.tab}" data-tab="${k}">${t.n}</button>`).join('');
  $('#tools').innerHTML = TABS[S.tab].tools.map((t, k) => `<button type="button" class="tool" data-tool="${k}" ${t[3] ? `aria-pressed="${t[3]()}"` : ''}><svg viewBox="0 0 16 16">${ICON[t[0]]}</svg>${t[1]}</button>`).join('');
}
$('#tabs').onclick = e => { const b = e.target.closest('[data-tab]'); if (b) { S.tab = +b.dataset.tab; renderTools(); } };
$('#tools').onclick = e => { const b = e.target.closest('[data-tool]'); if (b) TABS[S.tab].tools[+b.dataset.tool][2](); };

/* ---------------- viewport mouse ---------------- */
(function orbit() { let d = null;
  cv.addEventListener('pointerdown', e => { d = { x: e.clientX, y: e.clientY, b: e.button, sh: e.shiftKey }; cv.setPointerCapture(e.pointerId); });
  cv.addEventListener('pointermove', e => { if (!d) return; const dx = e.clientX - d.x, dy = e.clientY - d.y; d.x = e.clientX; d.y = e.clientY; const c = S.cam;
    if (d.b === 2 || d.b === 1 || d.sh) { const V = S.V, s = c.dist * 0.0016; c.tgt = add(c.tgt, add(mul([V[0], V[4], V[8]], -dx * s), mul([V[1], V[5], V[9]], dy * s))); }
    else { c.yaw -= dx * 0.008; c.pitch = Math.max(-1.5, Math.min(1.5, c.pitch + dy * 0.008)); }
    render(); });
  cv.addEventListener('pointerup', () => { d = null; });
  cv.addEventListener('contextmenu', e => e.preventDefault());
  cv.addEventListener('wheel', e => { e.preventDefault(); S.cam.dist *= Math.exp(e.deltaY * 0.001); render(); }, { passive: false });
})();
window.addEventListener('resize', render);
function prompt(t) { $('#prompt').textContent = t; }
$('#reset').onclick = () => location.reload();

/* ---------------- start ---------------- */
if (!GLOK) { const e = $('#err'); e.style.display = 'block'; e.textContent = '이 브라우저에서 WebGL을 쓸 수 없어 3D 미리보기를 표시하지 못합니다. Spec Tree와 결과 패널은 정상 동작합니다.'; }




