
/* ===== HWO Design DATAL core (no 3D dependency) ===== */
const CORE = (() => {
  /* ---------- vector ---------- */
  class V { constructor(x = 0, y = 0, z = 0) { this.x = x; this.y = y; this.z = z; }
    clone() { return new V(this.x, this.y, this.z); } sub(b) { this.x -= b.x; this.y -= b.y; this.z -= b.z; return this; }
    add(b) { this.x += b.x; this.y += b.y; this.z += b.z; return this; }
    addScaledVector(b, s) { this.x += b.x * s; this.y += b.y * s; this.z += b.z * s; return this; }
    multiplyScalar(s) { this.x *= s; this.y *= s; this.z *= s; return this; }
    dot(b) { return this.x * b.x + this.y * b.y + this.z * b.z; } length() { return Math.sqrt(this.dot(this)); }
    normalize() { const l = this.length() || 1; this.x /= l; this.y /= l; this.z /= l; return this; } negate() { return new V(-this.x, -this.y, -this.z); }
    angleTo(b) { return Math.acos(Math.min(1, Math.max(-1, this.dot(b) / (this.length() * b.length() || 1)))); }
    cross(b) { return new V(this.y * b.z - this.z * b.y, this.z * b.x - this.x * b.z, this.x * b.y - this.y * b.x); }
    dist(b) { return this.clone().sub(b).length(); } arr() { return [this.x, this.y, this.z]; } }
  const v3 = a => new V(a[0], a[1], a[2]);
  const DEG = r => r * 180 / Math.PI, RAD = d => d * Math.PI / 180;

  /* ---------- assumptions [E] (Spec /catalogue not received) ---------- */
  const OD = { 6: 10.2, 8: 13.5, 10: 17.2, 15: 21.3, 20: 26.9, 25: 33.7, 32: 42.4, 40: 48.3, 50: 60.3, 65: 76.1, 80: 88.9, 90: 101.6, 100: 114.3, 125: 139.7, 150: 168.3, 200: 219.1, 250: 273.0, 300: 323.9, 350: 355.6, 400: 406.4, 450: 457.0, 500: 508.0, 550: 559.0, 600: 610.0, 650: 660.0, 700: 711.0, 750: 762.0, 800: 813.0, 900: 914.0, 1000: 1016.0 };
  const ASSUME = {
    od: b => OD[Math.round(b)] || Math.round(b * 1.12 + 2),     // nominal bore → OD (ISO/ASME 계열 가정)
    flgDed: 9,                 // Flange 쪽 공제 (142NM-EG107 가공 데이터에서 도출 [D], 다른 Spec은 [E])
    elboR: b => 1.5 * b,       // RADI 없는 ELBO: 1.5D [E]
    bendR: b => 3 * b,         // RADI 없는 BEND: 3D [E]
    minPiece: 20               // 이보다 짧으면 Pipe piece로 보지 않음
  };

  const HOOK = { radius: null };   // set by the native converter: REV elbow radius when RADI is missing
  /* ---------- text → element tree ---------- */
  const canon = t => { t = String(t || '').toUpperCase(); const m = { TEE: 'TEE', CAP: 'CAP', OLET: 'OLET', CROSS: 'CROS' }; return m[t] || t.slice(0, 4); };
  function decode(buf) {
    try { return new TextDecoder('utf-8', { fatal: true }).decode(buf); }
    catch (e) { try { return new TextDecoder('euc-kr').decode(buf); } catch (e2) { return new TextDecoder('latin1').decode(buf); } }
  }
  function classify(text) {
    const t = text.slice(0, 400000);
    if (/^\s*NEW\s+(PIPE|BRANCH|BRAN)\b/im.test(t)) return 'design';
    if (/^\s*OLD\s+(PIPE|BRANCH|BRAN)\b/im.test(t)) return 'design';
    if (/^\s*NEW\s+(CATEGORY|CATE|SCOMPONENT|SCOM)\b/im.test(t)) return 'catalogue';
    if (/^\s*NEW\s+(SPEC|SPCOMPONENT|SPCO)\b/im.test(t)) return 'spec';
    return 'other';
  }
  function parse(text, file) {
    const root = { type: 'ROOT', name: file, attrs: {}, kids: [], line: 0 };
    const stack = [root], byName = new Map(), byType = new Map(), warn = [];
    const raw = text.replace(/\r\n?/g, '\n').split('\n');
    let buf = '', start = 0;
    for (let i = 0; i < raw.length; i++) {
      let l = raw[i];
      const tr = l.trim();
      if (!buf && (tr === '' || tr.startsWith('$*') || tr.startsWith('$(') || tr === '$.' || /^--/.test(tr))) continue;
      if (/\s\$$/.test(l) || (tr.endsWith('$') && tr.length > 1 && !tr.startsWith('$'))) { if (!buf) start = i + 1; buf += tr.slice(0, -1) + ' '; continue; }
      const s = (buf + tr).trim(); if (!buf) start = i + 1; buf = '';
      if (!s) continue;
      const up = s.toUpperCase();
      if (/^INPUT\s+(BEGIN|FINISH)/.test(up) || /^(ONERROR|ONERR|HANDLE|ENDHANDLE|AUTOCOLOUR|VAR\s)/.test(up)) continue;
      if (/^INPUT\s+END/.test(up)) break;
      let m;
      if ((m = /^(NEW|OLD)\s+([A-Z0-9_]+)\s*(\/\S+)?(.*)$/i.exec(s))) {
        const [, kind, type, name, rest] = m;
        let el = kind.toUpperCase() === 'OLD' && name ? byName.get(name) : null;
        if (!el && kind.toUpperCase() === 'OLD' && !name) {   // OLD PPIECE 1 of PPLIST 1 of PIPE /X → n-th element of that type in the file
          const k = /^\s*(\d+)\s+of\b/i.exec(rest || ''); const lst = byType.get(canon(type)) || [];
          if (k && lst[+k[1] - 1]) el = lst[+k[1] - 1];
        }
        if (!el) { el = { type: canon(type), rawType: type.toUpperCase(), name: name || '', attrs: {}, kids: [], line: start, parent: stack[stack.length - 1] }; stack[stack.length - 1].kids.push(el); if (name) byName.set(name, el); if (!byType.has(el.type)) byType.set(el.type, []); byType.get(el.type).push(el); }
        stack.push(el); continue;
      }
      if (/^END\b/.test(up) && !/^END\s*HANDLE/.test(up)) { if (stack.length > 1) stack.pop(); else warn.push(`${start}행: 여는 NEW 없이 END`); continue; }
      const k = /^(:?[A-Za-z][A-Za-z0-9_]*)\s*(.*)$/.exec(s);
      if (!k) continue;
      const key = k[1].toUpperCase(), val = k[2].trim();
      const a = stack[stack.length - 1].attrs;
      a[key] = a[key] === undefined ? val : a[key] + ' ' + val;
    }
    if (stack.length > 1) warn.push(`END가 ${stack.length - 1}개 부족 (파일 끝까지 열린 요소: ${stack.slice(1).map(e => e.rawType + (e.name ? ' ' + e.name : '')).join(', ')})`);
    return { root, warn };
  }

  /* ---------- attribute values ---------- */
  const unq = s => String(s == null ? '' : s).trim().replace(/^'(.*)'$/s, '$1').replace(/^"(.*)"$/s, '$1');
  const num = s => { if (s == null) return NaN; const m = /-?\d+(?:\.\d+)?(?:[eE][-+]?\d+)?/.exec(String(s)); if (!m) return NaN; let v = parseFloat(m[0]); if (/\d\s*m(?![m])\b/i.test(s) && !/mm/i.test(s)) v *= 1000; return v; };
  const ref = s => { const m = /\/[^\s']+/.exec(String(s || '')); return m ? m[0] : unq(s); };
  const AX = { X: [1, 0, 0], E: [1, 0, 0], W: [-1, 0, 0], Y: [0, 1, 0], N: [0, 1, 0], S: [0, -1, 0], Z: [0, 0, 1], U: [0, 0, 1], D: [0, 0, -1] };
  function axis(tok) { const m = /^([-+]?)([XYZENWSUD])$/i.exec(tok); if (!m) return null; const a = v3(AX[m[2].toUpperCase()]); return m[1] === '-' ? a.negate() : a; }
  function parsePos(s) {
    if (s == null) return null; s = String(s).replace(/\bWRT\b.*$/i, '');
    const re = /([-+]?)([XYZENWSUD])\s+([-+]?\d+(?:\.\d+)?)\s*(mm|m)?\b/gi; const p = [NaN, NaN, NaN]; let m, n = 0;
    while ((m = re.exec(s))) { const a = axis(m[1] + m[2]); let v = parseFloat(m[3]); if (m[4] && m[4].toLowerCase() === 'm') v *= 1000; const i = a.x ? 0 : a.y ? 1 : 2; const sg = a.x + a.y + a.z; p[i] = v * sg; n++; }
    if (n === 0) { const ns = String(s).match(/-?\d+(?:\.\d+)?/g); if (ns && ns.length >= 3) return ns.slice(0, 3).map(Number); return null; }
    return p.map(x => isNaN(x) ? 0 : x);
  }
  function parseDir(s) {
    if (s == null) return null; const t = String(s).replace(/\bWRT\b.*$/i, '').trim().split(/\s+/).filter(Boolean);
    if (!t.length) return null; let d = axis(t[0]); if (!d) return null;
    for (let i = 1; i + 1 < t.length; i += 2) {
      const a = parseFloat(t[i]), b = axis(t[i + 1]); if (isNaN(a) || !b) return null;
      const perp = b.clone().addScaledVector(d, -b.dot(d)); if (perp.length() < 1e-9) continue; perp.normalize();
      d = d.clone().multiplyScalar(Math.cos(RAD(a))).addScaledVector(perp, Math.sin(RAD(a))).normalize();
    }
    return d;
  }
  const walk = (el, f) => { f(el); el.kids.forEach(k => walk(k, f)); };

  /* ---------- model ---------- */
  function model(file, text) {
    const { root, warn } = parse(text, file.name);
    const pipes = [];
    walk(root, el => {
      if (el.type === 'PIPE') pipes.push(el);
    });
    // branches written without a PIPE (OLD BRANCH / branch-only output)
    const orphan = []; walk(root, el => { if (el.type === 'BRAN' && !(el.parent && el.parent.type === 'PIPE')) orphan.push(el); });
    if (orphan.length) { const p = { type: 'PIPE', name: orphan[0].name.replace(/\/[^/]*$/, '') || file.name, attrs: {}, kids: orphan, line: orphan[0].line }; pipes.push(p); warn.push('PIPE 없이 BRANCH만 있음 → Branch 이름으로 Line 생성'); }
    return { file, warn, pipes: pipes.map(p => pipeModel(p, file)) };
  }
  function pipeModel(p, file) {
    const a = p.attrs, L = { name: p.name || '(이름 없음)', file: file.path || file.name, line: p.line, bore: num(a.BORE), spec: ref(a.PSPE), attrs: a, branches: [], spools: [], pieces: [], issues: [] };
    walk(p, el => {
      if (el.type === 'PSPO') L.spools.push({ name: el.name, attrs: Object.entries(el.attrs).filter(([k]) => k.startsWith(':')).map(([k, v]) => [k, unq(v)]) });
      if (el.type === 'PPIE') L.pieces.push({ name: el.name || 'PPIECE ' + (L.pieces.length + 1), attrs: el.attrs, stock: num(el.attrs.STOCKL), bendAct: (unq(el.attrs[':PFBENDACT']).match(/-?\d+(?:\.\d+)?/g) || []).map(Number), cut: num(el.attrs[':PFCUTLENGTH']), fin: num(el.attrs[':PFFINLENGTH']) });
    });
    p.kids.filter(k => k.type === 'BRAN').forEach((b, i) => L.branches.push(branchModel(b, L, i)));
    if (!L.branches.length) L.issues.push(['NG', 'BRANCH 없음']);
    if (isNaN(L.bore) && L.branches[0]) L.bore = L.branches[0].bore;
    L.zone = (L.spools[0] && (L.spools[0].attrs.find(([k]) => k === ':DWZZONE') || [])[1]) || '';
    L.unit = (L.spools[0] && (L.spools[0].attrs.find(([k]) => k === ':DWZUNITNO') || [])[1]) || '';
    return L;
  }
  function branchModel(b, L, idx) {
    const a = b.attrs;
    const B = { name: b.name || `${L.name}/B${idx + 1}`, short: (b.name || '').split('/').pop() || 'B' + (idx + 1), line: b.line, attrs: a,
      hpos: parsePos(a.HPOS), tpos: parsePos(a.TPOS), hdir: parseDir(a.HDIR), tdir: parseDir(a.TDIR), hdirS: unq(a.HDIR), tdirS: unq(a.TDIR),
      bore: num(a.HBOR) || L.bore, tbore: num(a.TBOR), hcon: unq(a.HCON), tcon: unq(a.TCON), hstu: ref(a.HSTU), href: a.HREF ? ref(a.HREF) : '', tref: a.TREF ? ref(a.TREF) : '',
      comps: [], issues: [], checks: [], pieces: [] };
    let n = { };
    b.kids.forEach(c => {
      if (['PSLI', 'PSPO', 'PPLI', 'PPIE'].includes(c.type)) return;
      n[c.type] = (n[c.type] || 0) + 1;
      B.comps.push({ type: c.type, rawType: c.rawType, id: `${c.rawType} ${n[c.type]}`, name: c.name, line: c.line, attrs: c.attrs,
        pos: parsePos(c.attrs.POS), ori: unq(c.attrs.ORI), spre: ref(c.attrs.SPRE), lstu: c.attrs.LSTU ? ref(c.attrs.LSTU) : '', angl: num(c.attrs.ANGL), radi: num(c.attrs.RADI),
        arri: num(c.attrs.ARRI), leav: num(c.attrs.LEAV), iso: unq(c.attrs[':ISOSHIPCOORD']) });
    });
    if (isNaN(B.bore)) {   // [D] SPCOMPONENT 이름의 '-<bore>-' (예: /JACA3/PFG3W00AAA2-100-FLAN)
      const bs = B.comps.map(c => +((/-(\d+)(?:X\d+)?-[^-]*$/.exec(c.spre || '') || [])[1])).filter(x => x > 0);
      if (bs.length) { B.bore = bs[0]; B.issues.push(['WARN', `BORE 없음 → SPRE 이름에서 ${B.bore} 사용`]); }
      else { B.bore = 100; B.issues.push(['WARN', 'BORE 없음 → 100 가정']); }
    }
    route(B);
    return B;
  }

  /* ---------- route reconstruction ---------- */
  const isCorner = c => (c.type === 'BEND' || c.type === 'ELBO') && c.pos;
  function route(B) {
    if (!B.hpos || !B.tpos) { B.issues.push(['NG', `${!B.hpos ? 'HPOS' : 'TPOS'} 없음 → 경로 복원 불가`]); return; }
    const corners = [{ p: v3(B.hpos), c: null }];
    B.comps.forEach(c => { if (isCorner(c)) corners.push({ p: v3(c.pos), c }); });
    corners.push({ p: v3(B.tpos), c: null });
    const P = []; corners.forEach(k => { const last = P[P.length - 1]; if (last && last.p.dist(k.p) < 0.5) { if (k.c && !last.c) last.c = k.c; return; } P.push(k); });
    if (P.length < 2) { B.issues.push(['NG', 'Head와 Tail이 같은 점']); return; }
    const seg = [], u = [], len = [];
    for (let i = 0; i + 1 < P.length; i++) { const s = P[i + 1].p.clone().sub(P[i].p); seg.push(s); len.push(s.length()); u.push(s.clone().normalize()); }
    const od = ASSUME.od(B.bore);
    const bends = [];
    for (let k = 1; k + 1 < P.length; k++) {
      const c = P[k].c, a = u[k - 1], b = u[k], th = a.angleTo(b);
      let R = c && !isNaN(c.radi) ? c.radi : null, Rsrc = 'RADI';
      if (R == null && c && HOOK.radius) { const h = HOOK.radius(c, B); if (h) { R = h.R; Rsrc = h.src; } }
      if (R == null) { R = c && c.type === 'ELBO' ? ASSUME.elboR(B.bore) : ASSUME.bendR(B.bore); Rsrc = c && c.type === 'ELBO' ? '1.5D 가정' : '3D 가정'; }
      if (th > RAD(179.5)) { B.issues.push(['NG', `코너 ${k}${c ? ' (' + c.id + ')' : ''}: 경로가 되돌아감 (꺾임 ${r2(DEG(th))}°) → Bend 불가`]); bends.push({ k, comp: c, th: 0, deg: DEG(th), R, Rsrc, tl: 0, arc: 0, C: P[k].p, Ta: P[k].p, Tb: P[k].p, O: P[k].p, a, n: new V(0, 0, 1), flip: true }); continue; }
      const tl = th > 1e-6 ? R * Math.tan(th / 2) : 0, arc = R * th, C = P[k].p;
      const Ta = C.clone().addScaledVector(a, -tl), Tb = C.clone().addScaledVector(b, tl);
      let nrm = b.clone().addScaledVector(a, -a.dot(b)); if (nrm.length() < 1e-9) nrm = new V(0, 0, 1); nrm.normalize();
      const O = Ta.clone().addScaledVector(nrm, R);
      bends.push({ k, comp: c, th, deg: DEG(th), R, Rsrc, tl, arc, C, Ta, Tb, O, a, n: nrm });
    }
    // tangent overlap
    const tlAt = i => (bends.find(x => x.k === i) || { tl: 0 }).tl;
    for (let i = 0; i < seg.length; i++) { const need = tlAt(i) + tlAt(i + 1); if (need > len[i] + 0.01) B.issues.push(['NG', `직관 ${i + 1}: 길이 ${r2(len[i])} < Bend 접선 합 ${r2(need)} (Bend 겹침)`]); }
    // developed length coordinates
    const sStr = [], sArc = []; let s = 0;
    for (let i = 0; i < seg.length; i++) {
      const st = len[i] - tlAt(i) - tlAt(i + 1); sStr.push({ i, s0: s, len: st, from: P[i].p.clone().addScaledVector(u[i], tlAt(i)), to: P[i + 1].p.clone().addScaledVector(u[i], -tlAt(i + 1)) }); s += Math.max(st, 0);
      const bd = bends.find(x => x.k === i + 1); if (bd) { bd.s0 = s; bd.s1 = s + bd.arc; sArc.push(bd); s += bd.arc; }
    }
    const dev = s;
    // place non-corner components on the route
    B.comps.forEach(c => {
      if (isCorner(c)) { const bd = bends.find(x => x.comp === c); if (bd) { c.s = (bd.s0 + bd.s1) / 2; c.at = bd.C; c.dir = bd.a; c.bend = bd; } else { const k = P.findIndex(x => x.c === c); c.s = k <= 0 ? 0 : dev; c.at = P[Math.max(k, 0)].p; c.dir = u[Math.min(Math.max(k, 0), u.length - 1)]; } return; }
      if (!c.pos) { c.s = null; return; }
      const Q = v3(c.pos); let best = null;
      sStr.forEach(st => { const d = u[st.i]; const t = Q.clone().sub(P[st.i].p).dot(d); const tt = Math.min(Math.max(t, 0), len[st.i]); const foot = P[st.i].p.clone().addScaledVector(d, tt); const dist = foot.dist(Q); if (!best || dist < best.dist) best = { st, t: tt, dist, d }; });
      c.s = Math.min(Math.max(best.st.s0 + best.t - tlAt(best.st.i), 0), dev); c.at = Q; c.dir = best.d; c.off = best.dist;
      if (best.dist > 1) B.issues.push(['WARN', `${c.id}: POS가 경로에서 ${r2(best.dist)} mm 떨어짐`]);
    });
    B.R = { P: P.map(x => x.p), corners: P, seg, u, len, bends, sStr, dev, od };
    checksFor(B);
    piecesFor(B);
  }
  const r2 = v => (Math.round(v * 100) / 100).toFixed(2);

  /* ---------- checks against DATAL values ---------- */
  function checksFor(B) {
    const R = B.R, ck = B.checks;
    R.bends.forEach((bd, i) => {
      const c = bd.comp; const lab = c ? c.id : `코너 ${bd.k}`;
      if (c && !isNaN(c.angl)) ck.push([`${lab} 각도`, r2(bd.deg) + '°', 'ANGL ' + c.angl, Math.abs(bd.deg - c.angl) <= 0.05 ? 'OK' : 'NG']);
      else ck.push([`${lab} 각도`, r2(bd.deg) + '°', c ? 'ANGL 없음' : 'Bend 부품 없음', c ? 'INFO' : 'WARN']);
      if (bd.Rsrc !== 'RADI') ck.push([`${lab} 반경`, r2(bd.R), bd.Rsrc, 'WARN']);
    });
    if (B.hdir) { const d = DEG(B.hdir.angleTo(R.u[0])); ck.push(['Head 방향', `${r2(d)}° 차이`, 'HDIR ' + B.hdirS, d <= 0.05 ? 'OK' : (Math.abs(d - 180) <= 0.05 ? 'WARN' : 'NG')]); }
    if (B.tdir) { const d = DEG(B.tdir.angleTo(R.u[R.u.length - 1].negate())); ck.push(['Tail 방향', `${r2(d)}° 차이`, 'TDIR ' + B.tdirS, d <= 0.05 ? 'OK' : (Math.abs(d - 180) <= 0.05 ? 'WARN' : 'NG')]); }
    B.comps.forEach(c => { if ((c.type === 'BEND' || c.type === 'ELBO') && !c.pos) B.issues.push(['NG', `${c.id}: POS 없음`]); });
  }

  /* ---------- pipe pieces (cut between fittings) ---------- */
  const NOBREAK = new Set(['BEND', 'ATTA']);
  function piecesFor(B) {
    const R = B.R, br = [];
    B.comps.forEach(c => {
      if (NOBREAK.has(c.type) || c.s == null) return;
      if (c.type === 'ELBO' && c.bend) br.push({ c, lo: c.bend.s0, hi: c.bend.s1, ded: 0 });
      else br.push({ c, lo: c.s, hi: c.s, ded: c.type === 'FLAN' ? ASSUME.flgDed : 0 });
    });
    br.sort((x, y) => x.lo - y.lo);
    let cur = 0, from = null;
    const push = (end, to) => { if (end - cur > ASSUME.minPiece) B.pieces.push(pieceMetrics(B, cur, end, from, to)); };
    br.forEach(x => { push(x.lo - x.ded, x); cur = x.hi + x.ded; from = x; });
    push(R.dev, null);
  }
  function pieceMetrics(B, s0, s1, from, to) {
    const bs = B.R.bends.filter(b => b.s0 >= s0 - 0.01 && b.s1 <= s1 + 0.01 && (!b.comp || b.comp.type === 'BEND'));
    const feeds = []; let prev = s0, prevN = null; const act = [];
    bs.forEach(b => {
      const nrm = b.a.cross(B.R.u[b.k]); let rot = 0;
      if (prevN) { rot = DEG(prevN.angleTo(nrm)); }
      act.push([b.s0 - prev, rot, b.deg]); prev = b.s1; prevN = nrm;
    });
    return { s0, s1, cut: s1 - s0, from: from && from.c, to: to && to.c, ded: [from ? from.ded : 0, to ? to.ded : 0], act, last: s1 - prev };
  }
  function matchPieces(L) {
    const comp = []; L.branches.forEach(b => b.pieces.forEach(p => comp.push({ b, p })));
    const used = new Set(), res = [];
    L.pieces.forEach((pp, i) => {
      let best = null;
      comp.forEach((x, j) => { if (used.has(j)) return; const nb = Math.round(pp.bendAct.length / 3); const sc = Math.abs((isNaN(pp.cut) ? x.p.cut : pp.cut) - x.p.cut) + (nb === x.p.act.length ? 0 : 5000) + (j === i ? 0 : 0.5); if (!best || sc < best.sc) best = { j, sc, x }; });
      if (!best) { res.push({ pp, rows: [], status: 'WARN', note: '대응하는 계산 piece 없음' }); return; }
      used.add(best.j); res.push(cmpPiece(pp, best.x.p, best.x.b));
    });
    return res;
  }
  function cmpPiece(pp, p, b) {
    const rows = [], tri = []; for (let i = 0; i + 2 < pp.bendAct.length + 0; i += 3) tri.push(pp.bendAct.slice(i, i + 3));
    const st = (ok, d) => ok ? (d ? 'OK*' : 'OK') : 'NG';
    if (tri.length !== p.act.length) rows.push(['Bend 수', String(p.act.length), String(tri.length), 'NG']);
    tri.forEach((t, i) => {
      const c = p.act[i]; if (!c) return;
      const ded = i === 0 ? p.ded[0] : 0;
      rows.push([`Feed ${i + 1}`, ded ? `${r2(c[0] + ded)} − ${ded}` : r2(c[0]), String(t[0]), st(Math.abs(c[0] - t[0]) <= 0.1, ded)]);
      if (i > 0) { const fr = Math.abs(t[1]) % 360, fileRot = Math.min(fr, 360 - fr); rows.push([`Rotation ${i + 1}`, r2(c[1]) + '°', String(t[1]), st(Math.abs(c[1] - fileRot) <= 0.1)]); }
      rows.push([`Bend ${i + 1}`, r2(c[2]) + '°', String(t[2]), st(Math.abs(c[2] - t[2]) <= 0.05)]);
    });
    if (!isNaN(pp.cut)) { const dd = p.ded[0] + p.ded[1]; rows.push(['Cut length', dd ? `${r2(p.cut + dd)} − ${r2(dd)}` : r2(p.cut), String(pp.cut), st(Math.abs(p.cut - pp.cut) <= 1.0, dd)]); }
    const status = rows.some(r => r[3] === 'NG') ? 'NG' : 'OK';
    return { pp, p, b, rows, status };
  }

  /* ---------- batch ---------- */
  function finalize(lines) {
    const byBranch = new Map(); lines.forEach(L => L.branches.forEach(b => byBranch.set(b.name.toUpperCase(), b)));
    const byPipe = new Map(lines.map(L => [L.name.toUpperCase(), L]));
    lines.forEach(L => {
      L.pieceChk = L.pieces.length ? matchPieces(L) : [];
      L.branches.forEach(b => {
        b.conn = [['HREF', b.href], ['TREF', b.tref]].filter(x => x[1]).map(([k, r]) => {
          const key = r.toUpperCase(); const hit = byBranch.get(key) || (byPipe.get(key) && byPipe.get(key).branches[0]);
          return { k, ref: r, internal: !!hit, target: hit ? hit.name : '' };
        });
      });
      const all = [].concat(L.issues, ...L.branches.map(b => b.issues), ...L.branches.map(b => b.checks.map(c => [c[3] === 'OK' || c[3] === 'INFO' ? 'OK' : c[3], c[0]])), ...L.pieceChk.map(x => [x.status, 'piece']));
      L.status = all.some(x => x[0] === 'NG') ? 'NG' : all.some(x => x[0] === 'WARN') ? 'WARN' : 'OK';
      L.nBend = L.branches.reduce((n, b) => n + (b.R ? b.R.bends.length : 0), 0);
      L.nComp = L.branches.reduce((n, b) => n + b.comps.length, 0);
      L.dev = L.branches.reduce((n, b) => n + (b.R ? b.R.dev : 0), 0);
      L.buildable = L.branches.some(b => b.R);
    });
    return lines;
  }

  /* ---------- exports ---------- */
  const csvq = v => { v = v == null ? '' : String(v); return /[",\n]/.test(v) ? `"${v.replace(/"/g, '""')}"` : v; };
  function reportCSV(lines) {
    const h = ['Source file', 'Line ID (PIPE)', 'Spec', 'Bore', 'Branch', 'Status', 'Corners', 'Bends', 'Components', 'Developed length (mm)', 'Pipe pieces (calc)', 'PPIECE (DATAL)', 'Piece check', 'HREF', 'TREF', 'Zone', 'Unit', 'Issues'];
    const rows = [h];
    lines.forEach(L => L.branches.forEach(b => rows.push([L.file, L.name, L.spec, L.bore, b.name, L.status, b.R ? b.R.P.length : 0, b.R ? b.R.bends.length : 0, b.comps.length, b.R ? r2(b.R.dev) : '', b.pieces.length, L.pieces.length,
      L.pieceChk.map(x => x.status).join(' '), b.href, b.tref, L.zone, L.unit, [].concat(L.issues, b.issues).map(x => x[0] + ': ' + x[1]).join(' | ')])));
    return '﻿' + rows.map(r => r.map(csvq).join(',')).join('\r\n');
  }
  function buildPlan(lines) {
    const rd = a => a.map(x => Math.round(x * 1000) / 1000);
    return { schema: 'HWO.DesignDATAL.NativePipingPlan/0.2', note: 'CATIA 생성 입력(가정 포함). Spec/카탈로그 매핑 전 — spre는 AVEVA 이름 그대로.', created: new Date().toISOString(),
      assumptions: { flangeDeduction_mm: ASSUME.flgDed, od: 'nominal bore → ISO/ASME OD table', elbowRadius: '1.5D if RADI missing', bendRadius: '3D if RADI missing' },
      lines: lines.filter(L => L.buildable).map(L => ({ lineId: L.name, sourceFile: L.file, spec: L.spec, nominalSize: L.bore, status: L.status, zone: L.zone, unit: L.unit,
        spools: L.spools, runs: L.branches.filter(b => b.R).map(b => ({ branch: b.name, bore: b.bore, od_assumed: b.R.od, hcon: b.hcon, tcon: b.tcon, href: b.href, tref: b.tref,
          corners: b.R.P.map(p => rd(p.arr())), bendRadius: b.R.bends.map(x => Math.round(x.R * 1000) / 1000), developedLength: Math.round(b.R.dev * 100) / 100,
          parts: b.comps.map(c => ({ type: c.rawType, id: c.id, spre: c.spre, pos: c.pos ? rd(c.pos) : null, ori: c.ori, angl: isNaN(c.angl) ? null : c.angl, radi: isNaN(c.radi) ? null : c.radi, arri: isNaN(c.arri) ? null : c.arri, leav: isNaN(c.leav) ? null : c.leav })),
          pipePieces: b.pieces.map(p => ({ cut: Math.round(p.cut * 100) / 100, bendAct: p.act.map(t => t.map(x => Math.round(x * 100) / 100)) })) })) })) };
  }

  return { HOOK, V, v3, DEG, RAD, ASSUME, decode, classify, parse, model, finalize, reportCSV, buildPlan, parsePos, parseDir, r2, unq, num, ref, walk, axis };
})();
if (typeof module !== 'undefined') module.exports = CORE;
