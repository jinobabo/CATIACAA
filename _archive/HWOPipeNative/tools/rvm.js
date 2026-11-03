
/* ===== AVEVA RVM / REV core: parser + tessellator (no DOM) ===== */
const RVM = (() => {
  const KIND = { 1: 'Pyramid', 2: 'Box', 3: 'RectTorus', 4: 'CircTorus', 5: 'EllipDish', 6: 'SphereDish', 7: 'Snout', 8: 'Cylinder', 9: 'Sphere', 10: 'Line', 11: 'FacetGroup' };
  const NPRM = { 1: 7, 2: 3, 3: 4, 4: 3, 5: 2, 6: 2, 7: 9, 8: 2, 9: 1, 10: 2 };
  const QUAL = { low: 30, mid: 20, high: 12 }; // degrees per segment

  /* Shared tessellator: both the binary RVM reader and the text REV reader feed it the same events. */
  function builder(opt = {}) {
    const step = (QUAL[opt.quality] || 20) * Math.PI / 180;
    const head = {}, nodes = [], stack = [], kinds = {}, colr = {};
    let pos = new Float32Array(1 << 16), pn = 0, tn = new Uint32Array(1 << 14), tc = 0, cur = -1, nPrim = 0;
    const bb = [Infinity, Infinity, Infinity, -Infinity, -Infinity, -Infinity];
    let M = null;
    const grow = () => { if (pn + 9 > pos.length) { const a = new Float32Array(pos.length * 2); a.set(pos); pos = a; } if (tc + 1 > tn.length) { const b = new Uint32Array(tn.length * 2); b.set(tn); tn = b; } };
    const X = (x, y, z) => M[0] * x + M[3] * y + M[6] * z + M[9], Y = (x, y, z) => M[1] * x + M[4] * y + M[7] * z + M[10], Z = (x, y, z) => M[2] * x + M[5] * y + M[8] * z + M[11];
    const tri = (a, b, c) => {
      grow();
      for (const v of [a, b, c]) { const x = X(v[0], v[1], v[2]), y = Y(v[0], v[1], v[2]), z = Z(v[0], v[1], v[2]); pos[pn++] = x; pos[pn++] = y; pos[pn++] = z; if (x < bb[0]) bb[0] = x; if (y < bb[1]) bb[1] = y; if (z < bb[2]) bb[2] = z; if (x > bb[3]) bb[3] = x; if (y > bb[4]) bb[4] = y; if (z > bb[5]) bb[5] = z; }
      tn[tc++] = cur;
    };
    const quad = (a, b, c, d) => { tri(a, b, c); tri(a, c, d); };
    const segs = (ang, r) => Math.max(r < 8 ? 6 : 8, Math.min(48, Math.ceil(Math.abs(ang) / step)));
    function loft(rings, capA, capB) {
      for (let i = 1; i < rings.length; i++) { const A = rings[i - 1], B = rings[i]; for (let j = 0; j < A.length; j++) { const k = (j + 1) % A.length; quad(A[j], A[k], B[k], B[j]); } }
      if (capA) { const R = rings[0], c = centroid(R); for (let j = 0; j < R.length; j++) tri(c, R[(j + 1) % R.length], R[j]); }
      if (capB) { const R = rings[rings.length - 1], c = centroid(R); for (let j = 0; j < R.length; j++) tri(c, R[j], R[(j + 1) % R.length]); }
    }
    const centroid = R => { const c = [0, 0, 0]; R.forEach(q => { c[0] += q[0]; c[1] += q[1]; c[2] += q[2]; }); return c.map(v => v / R.length); };
    const circle = (cx, cy, z, r, n) => { const o = []; for (let i = 0; i < n; i++) { const t = i / n * Math.PI * 2; o.push([cx + r * Math.cos(t), cy + r * Math.sin(t), z]); } return o; };

    function shape(k, P) {
      if (k === 2) { const [lx, ly, lz] = P.map(v => v / 2); if (!(lx > 0 && ly > 0 && lz > 0)) return; const v = (i, j, l) => [i * lx, j * ly, l * lz]; loft([[v(-1, -1, -1), v(1, -1, -1), v(1, 1, -1), v(-1, 1, -1)], [v(-1, -1, 1), v(1, -1, 1), v(1, 1, 1), v(-1, 1, 1)]], true, true); return; }
      if (k === 1) { const [bx, by, tx, ty, ox, oy, h] = P; const r = (cx, cy, hx, hy, z) => [[cx - hx, cy - hy, z], [cx + hx, cy - hy, z], [cx + hx, cy + hy, z], [cx - hx, cy + hy, z]]; loft([r(-ox / 2, -oy / 2, bx / 2, by / 2, -h / 2), r(ox / 2, oy / 2, tx / 2, ty / 2, h / 2)], true, true); return; }
      if (k === 8 || k === 10) { const [r, h] = P; if (!(r > 0 && h > 0)) return; const n = segs(Math.PI * 2, r); loft([circle(0, 0, -h / 2, r, n), circle(0, 0, h / 2, r, n)], true, true); return; }
      if (k === 7) { const [rb, rt, h, ox, oy] = P; const n = segs(Math.PI * 2, Math.max(rb, rt)); loft([circle(-ox / 2, -oy / 2, -h / 2, rb, n), circle(ox / 2, oy / 2, h / 2, rt, n)], rb > 0, rt > 0); return; }
      if (k === 9) { const r = P[0] / 2, n = segs(Math.PI * 2, r), m = Math.max(4, n >> 1), rings = []; for (let i = 1; i < m; i++) { const f = i / m * Math.PI; rings.push(circle(0, 0, -r * Math.cos(f), r * Math.sin(f), n)); } loft(rings, true, true); return; }
      if (k === 4 || k === 3) {
        const a = k === 4 ? P[2] : P[3], ns = segs(a, 100), rings = [];
        let sec; if (k === 4) { const [R, r] = P, nt = segs(Math.PI * 2, r); sec = []; for (let j = 0; j < nt; j++) { const f = j / nt * Math.PI * 2; sec.push([R + r * Math.cos(f), r * Math.sin(f)]); } }
        else { const [ri, ro, h] = P; sec = [[ri, -h / 2], [ro, -h / 2], [ro, h / 2], [ri, h / 2]]; }
        for (let i = 0; i <= ns; i++) { const t = i / ns * a, c = Math.cos(t), s = Math.sin(t); rings.push(sec.map(([rr, z]) => [rr * c, rr * s, z])); }
        loft(rings, Math.abs(a) < Math.PI * 2 - 1e-3, Math.abs(a) < Math.PI * 2 - 1e-3); return;
      }
      if (k === 5) { const [rb, h] = P, n = segs(Math.PI * 2, rb), m = Math.max(3, n >> 2), rings = []; for (let i = 0; i < m; i++) { const f = (Math.PI / 2) * (1 - i / m); rings.push(circle(0, 0, h * Math.cos(f), rb * Math.sin(f), n)); } loft(rings, true, true); return; }
      if (k === 6) { const [rb, h] = P; if (!(h > 0)) return; const Rs = (rb * rb + h * h) / (2 * h), fm = Math.acos(Math.max(-1, Math.min(1, 1 - h / Rs))), n = segs(Math.PI * 2, rb), m = Math.max(3, n >> 2), rings = []; for (let i = 0; i < m; i++) { const f = fm * (1 - i / m); rings.push(circle(0, 0, h - Rs + Rs * Math.cos(f), Rs * Math.sin(f), n)); } loft(rings, true, true); return; }
    }
    // one polygon = array of contours (first = outer); each contour = array of [x,y,z]
    function polygon(C) {
      const R = C[0]; if (!R || R.length < 3) return;
      if (C.length === 1 && R.length === 3) { tri(R[0], R[1], R[2]); return; }
      if (C.length === 1 && R.length === 4) { quad(R[0], R[1], R[2], R[3]); return; }
      let nx = 0, ny = 0, nz = 0; for (let j = 0; j < R.length; j++) { const a = R[j], b = R[(j + 1) % R.length]; nx += (a[1] - b[1]) * (a[2] + b[2]); ny += (a[2] - b[2]) * (a[0] + b[0]); nz += (a[0] - b[0]) * (a[1] + b[1]); }
      const ax = Math.abs(nx), ay = Math.abs(ny), az = Math.abs(nz), pr = az >= ax && az >= ay ? q => [q[0], q[1]] : ax >= ay ? q => [q[1], q[2]] : q => [q[2], q[0]];
      const all = [].concat(...C);
      let tris = null;
      if (typeof THREE !== 'undefined' && THREE.ShapeUtils) { try { tris = THREE.ShapeUtils.triangulateShape(R.map(q => { const t = pr(q); return new THREE.Vector2(t[0], t[1]); }), C.slice(1).map(h => h.map(q => { const t = pr(q); return new THREE.Vector2(t[0], t[1]); }))); } catch (e) { tris = null; } }
      if (tris && tris.length) tris.forEach(t => tri(all[t[0]], all[t[1]], all[t[2]]));
      else for (let j = 1; j < R.length - 1; j++) tri(R[0], R[j], R[j + 1]);
    }
    return {
      head, colr,
      begin(name, mat) { nodes.push({ name, parent: stack.length ? stack[stack.length - 1] : -1, depth: stack.length, mat, np: 0 }); stack.push(nodes.length - 1); cur = nodes.length - 1; },
      end() { stack.pop(); cur = stack.length ? stack[stack.length - 1] : -1; },
      prim(k, m12) { M = m12; nPrim++; kinds[k] = (kinds[k] || 0) + 1; if (cur >= 0) nodes[cur].np++; },
      shape, polygon,
      result(fmt) { return { fmt, head, nodes, pos: pos.slice(0, pn), triNode: tn.slice(0, tc), kinds, colr, bbox: bb, nPrim }; }
    };
  }

  /* ---------- binary RVM ---------- */
  function parse(buf, opt = {}) {
    const dv = new DataView(buf), N = buf.byteLength, B = builder(opt), head = B.head;
    let p = 0;
    const u32 = () => { const v = dv.getUint32(p, false); p += 4; return v; };
    const f32 = () => { const v = dv.getFloat32(p, false); p += 4; return v; };
    const dec = typeof TextDecoder !== 'undefined' ? new TextDecoder('utf-8') : null;
    const str = () => { const n = u32(), b = new Uint8Array(buf, p, n * 4); p += n * 4; let e = b.indexOf(0); if (e < 0) e = b.length; return dec ? dec.decode(b.subarray(0, e)) : String.fromCharCode(...b.subarray(0, e)); };
    function facets() {
      const np = u32();
      for (let i = 0; i < np; i++) {
        const nc = u32(), C = [];
        for (let c = 0; c < nc; c++) { const nv = u32(), R = []; for (let v = 0; v < nv; v++) { const x = f32(), y = f32(), z = f32(); p += 12; R.push([x, y, z]); } C.push(R); }
        B.polygon(C);
      }
    }
    while (p + 24 <= N) {
      const start = p, id = String.fromCharCode(u32(), u32(), u32(), u32()), next = u32(); u32();
      if (id === 'END:') break;
      if (id === 'HEAD') { const v = u32(); head.info = str(); head.note = str(); head.date = str(); head.user = str(); if (v >= 2) head.enc = str(); }
      else if (id === 'MODL') { u32(); head.project = str(); head.model = str(); }
      else if (id === 'CNTB') { u32(); const name = str(); p += 12; B.begin(name, u32()); }
      else if (id === 'CNTE') B.end();
      else if (id === 'PRIM') {
        u32(); const k = u32(), M = []; for (let i = 0; i < 12; i++) M.push(f32()); p += 24;
        B.prim(k, M);
        if (k === 11) facets(); else if (NPRM[k]) { const P = []; for (let i = 0; i < NPRM[k]; i++) P.push(f32()); B.shape(k, P); }
      }
      if (next > start && next <= N) p = next; else if (id !== 'PRIM' && id !== 'CNTB' && id !== 'CNTE' && id !== 'HEAD' && id !== 'MODL') break;
    }
    return B.result('RVM');
  }

  /* ---------- REV (AVEVA Review text / ASCII RVM) ----------
     Same record order as the binary file, written as text lines:
       PRIM / "1 1" / kind / 3 matrix rows (r0 r1 r2 tx, tx in m) / bbox min / bbox max / params
       facet group: nPoly, per poly nContour, per contour nVert, per vertex "x y z" + "nx ny nz"     */
  const REV_KEY = new Set(['HEAD', 'MODL', 'CNTB', 'CNTE', 'PRIM', 'OBST', 'INSU', 'COLR', 'END:']);
  function parseREV(src, opt = {}) {
    let text = typeof src === 'string' ? src : new TextDecoder('utf-8').decode(src);
    if (text.charCodeAt(0) === 0xFEFF) text = text.slice(1);
    const L = text.split(/\r?\n/), NL = L.length, B = builder(opt), head = B.head;
    let li = 0, tk = [], ti = 0;
    const line = () => { tk = []; ti = 0; return li < NL ? L[li++] : null; };
    const num = () => { while (ti >= tk.length) { if (li >= NL) throw new Error('REV 파일이 중간에 끝났습니다 (줄 ' + li + ')'); const s = L[li++].trim(); tk = s ? s.split(/\s+/) : []; ti = 0; } const v = +tk[ti++]; if (Number.isNaN(v)) throw new Error('REV 숫자를 읽을 수 없습니다: "' + tk[ti - 1] + '" (줄 ' + li + ')'); return v; };
    const nums = n => { const o = new Array(n); for (let i = 0; i < n; i++) o[i] = num(); return o; };
    const endLine = () => { tk = []; ti = 0; };
    let seen = false;
    while (li < NL) {
      const kw = L[li].trim(); li++; endLine();
      if (!REV_KEY.has(kw)) { if (!seen && kw) throw new Error('REV 형식이 아닙니다 (HEAD로 시작하지 않음)'); continue; }
      seen = true;
      if (kw === 'END:') break;
      const ver = nums(2); endLine();
      if (kw === 'HEAD') { head.info = (line() || '').trim(); head.note = (line() || '').trim(); head.date = (line() || '').trim(); head.user = (line() || '').trim(); if (ver[1] >= 2) head.enc = (line() || '').trim(); }
      else if (kw === 'MODL') { head.project = (line() || '').trim(); head.model = (line() || '').trim(); }
      else if (kw === 'CNTB') { const name = (line() || '').trim(); nums(3); const mat = num(); endLine(); B.begin(name, mat); }
      else if (kw === 'CNTE') B.end();
      else if (kw === 'COLR') { const c = nums(4); endLine(); B.colr[c[0]] = [c[1], c[2], c[3]]; }
      else { // PRIM / OBST / INSU
        const k = num(), R = nums(12); nums(6); // bbox (local) not needed
        // rows (r0c0 r0c1 r0c2 t0 / r1.. / r2..) → column-major 3x4 used by the binary reader
        const M = [R[0], R[4], R[8], R[1], R[5], R[9], R[2], R[6], R[10], R[3], R[7], R[11]];
        B.prim(k, M);
        if (k === 11) {
          const np = num();
          for (let i = 0; i < np; i++) {
            const nc = num(), C = [];
            for (let c = 0; c < nc; c++) { const nv = num(), Q = []; for (let v = 0; v < nv; v++) { const x = num(), y = num(), z = num(); num(); num(); num(); Q.push([x, y, z]); } C.push(Q); }
            B.polygon(C);
          }
        } else if (NPRM[k]) B.shape(k, nums(NPRM[k]));
        else throw new Error('알 수 없는 Primitive 번호 ' + k + ' (줄 ' + li + ')');
        endLine();
      }
    }
    if (!seen) throw new Error('REV 형식이 아닙니다');
    return B.result('REV');
  }

  // ---------- ATT ----------
  const KEEP = ['TYPE', 'DESC', 'FUNC', 'PURP', 'GTYP', 'SPRE', 'POSS', 'POSE', 'BANG', 'JUSL', 'MATR', 'PSPE', 'HEIG', 'POS', 'ORI', 'OWNER', 'BUIL', 'SPWD', 'MATREF', 'CATREF', 'DWZCOLOR', ':DWZCOLOR'];
  function parseATT(text) {
    const map = new Map(); let cur = null;
    for (const raw of text.split(/\r?\n/)) {
      const s = raw.trim(); if (!s) continue;
      if (s.startsWith('NEW ')) { cur = {}; map.set(s.slice(4).trim(), cur); continue; }
      if (s === 'END') { cur = null; continue; }
      if (!cur) continue;
      const i = s.indexOf(':='); if (i < 0) continue;
      const k = s.slice(0, i).trim(), v = s.slice(i + 2).trim();
      if (KEEP.includes(k) && v !== 'unset' && v !== '=0/0') cur[k] = v;
    }
    return map;
  }
  function parsePos(s) {
    if (!s) return null; const r = [0, 0, 0], re = /([XYZENUWSD])\s*(-?[\d.]+)\s*mm/g; let m, hit = 0;
    while ((m = re.exec(s))) { const v = +m[2], ax = { X: 0, E: 0, W: 0, Y: 1, N: 1, S: 1, Z: 2, U: 2, D: 2 }[m[1]], sg = 'WSD'.includes(m[1]) ? -1 : 1; r[ax] = sg * v; hit++; }
    return hit ? r : null;
  }
  function elemType(name, depth) {
    const m = /^([A-Z]{3,8})\s+\d+\s+of\s/.exec(name); if (m) return m[1];
    return ['SITE', 'ZONE', 'STRU'][depth] || 'ELEM';
  }
  return { KIND, parse, parseREV, parseATT, parsePos, elemType, builder };
})();
if (typeof module !== 'undefined') module.exports = RVM;

