
/* ===== HWO Midship SFD core (no 3D dependency) ===== */
const CORE = (() => {
  // key, English, Korean, display category
  const GROUPS = [
    ['bot', 'Bottom Shell', '선저 외판', 'shell'],
    ['bilge', 'Bilge Plate', '빌지 외판', 'shell'],
    ['side', 'Side Shell', '선측 외판', 'shell'],
    ['deck', 'Strength Deck', '강력 갑판', 'deck'],
    ['ib', 'Inner Bottom', '내저판', 'inner'],
    ['hop', 'Hopper Plate', '호퍼 경사판', 'inner'],
    ['is', 'Inner Side', '내측판', 'inner'],
    ['top', 'Topside Sloping', '톱사이드 경사판', 'inner'],
    ['lb', 'Long. Bulkhead', '종격벽', 'lbhd'],
    ['gir', 'DB Girder', '이중저 거더', 'girder'],
    ['str', 'Side Stringer', '사이드 스트링거', 'girder'],
    ['co', 'Hatch Coaming', '해치 코밍', 'coaming'],
    ['web', 'Floor / Trans. Web', '플로어 · 트랜스 웹', 'trans'],
    ['sf', 'Side Frame', '사이드 프레임', 'trans']
  ];
  const G = Object.fromEntries(GROUPS.map(g => [g[0], { key: g[0], en: g[1], ko: g[2], cat: g[3] }]));
  const MATK = { MS: 1.0, AH32: 0.78, AH36: 0.72, AH40: 0.68, EH47: 0.62 };
  const PROFILES = ['FB150x12', 'HP200x10', 'HP240x11', 'HP280x12', 'HP320x13', 'HP370x13', 'HP430x17',
    'T350x11+125x16', 'T400x12+150x18', 'T450x12+150x20', 'T500x12+150x22', 'T550x12+150x25', 'T600x13+150x25', 'T700x13+200x25'];

  function parseProf(n) {
    let m = /^FB(\d+)x(\d+)$/.exec(n); if (m) return { name: n, type: 'FB', h: +m[1], tw: +m[2] };
    m = /^HP(\d+)x(\d+)$/.exec(n); if (m) return { name: n, type: 'HP', h: +m[1], tw: +m[2], hb: 0.18 * m[1], bw: 1.5 * m[2] };
    m = /^T(\d+)x(\d+)\+(\d+)x(\d+)$/.exec(n); if (m) return { name: n, type: 'T', h: +m[1], tw: +m[2], bf: +m[3], tf: +m[4] };
    return null;
  }
  // rectangles [u0, v0, w, h] in mm; u across the stiffener, v away from the plate
  function profRects(p) {
    if (p.type === 'FB') return [[-p.tw / 2, 0, p.tw, p.h]];
    if (p.type === 'HP') return [[-p.tw / 2, 0, p.tw, p.h], [p.tw / 2, p.h - p.hb, p.bw, p.hb]];
    return [[-p.tw / 2, 0, p.tw, p.h - p.tf], [-p.bf / 2, p.h - p.tf, p.bf, p.tf]];
  }
  function profPoly(p) { // outline, mm
    const t = p.tw / 2;
    if (p.type === 'FB') return [[-t, 0], [t, 0], [t, p.h], [-t, p.h]];
    if (p.type === 'HP') return [[-t, 0], [t, 0], [t, p.h - p.hb], [t + p.bw, p.h - p.hb * 0.45], [t + p.bw, p.h], [-t, p.h]];
    const hw = p.h - p.tf, b = p.bf / 2;
    return [[-t, 0], [t, 0], [t, hw], [b, hw], [b, p.h], [-b, p.h], [-b, hw], [-t, hw]];
  }
  function profProps(p) { // m units: A m², e m (centroid from plate), Is m⁴ (bending about axis parallel to plate), Iw m⁴
    const R = profRects(p).map(r => r.map(v => v / 1000));
    const A = R.reduce((s, r) => s + r[2] * r[3], 0);
    const e = R.reduce((s, r) => s + r[2] * r[3] * (r[1] + r[3] / 2), 0) / A;
    const uc = R.reduce((s, r) => s + r[2] * r[3] * (r[0] + r[2] / 2), 0) / A;
    const Is = R.reduce((s, r) => s + r[2] * r[3] ** 3 / 12 + r[2] * r[3] * (r[1] + r[3] / 2 - e) ** 2, 0);
    const Iw = R.reduce((s, r) => s + r[3] * r[2] ** 3 / 12 + r[2] * r[3] * (r[0] + r[2] / 2 - uc) ** 2, 0);
    return { A, e, Is, Iw };
  }

  const r5 = x => Math.round(x * 2) / 2;
  function autoScant(inp) {
    const L = inp.L;
    const big = L < 150 ? 'HP280x12' : L < 220 ? 'HP370x13' : L < 280 ? 'T450x12+150x20' : 'T550x12+150x25';
    const mid = L < 150 ? 'HP240x11' : L < 220 ? 'HP320x13' : L < 280 ? 'HP430x17' : 'T450x12+150x20';
    const t = {
      bot: 0.040 * L + 7, bilge: 0.040 * L + 7, side: 0.032 * L + 6, deck: 0.040 * L + 6, ib: 0.032 * L + 8, hop: 0.030 * L + 6,
      is: 0.028 * L + 6, top: 0.028 * L + 6, lb: 0.030 * L + 5, gir: 0.022 * L + 7, str: 0.020 * L + 6, co: 0.040 * L + 8, web: 0.020 * L + 6, sf: null
    };
    const mat = { bot: 'AH36', bilge: 'AH36', deck: 'AH36', co: 'AH36' };
    const prof = { bot: big, ib: big, bilge: big, hop: big, side: mid, is: mid, lb: mid, deck: mid, top: mid, sf: L >= 200 ? 'T450x12+150x20' : 'T350x11+125x16' };
    const sc = {};
    GROUPS.forEach(([k]) => { sc[k] = { t: t[k] == null ? null : r5(t[k]), mat: mat[k] || 'AH32', prof: prof[k] || '' }; });
    return sc;
  }

  const PRESETS = {
    bulk: { label: 'Bulk Carrier (Capesize급, 단일 선측)', type: 'bulk', L: 283, B: 45, D: 24.8, T: 18.1, Cb: 0.85,
      hDB: 2200, wDS: 0, R: 2000, hHop: 4300, wHop: 7000, hTop: 6500, wTop: 11000, hatchW: 23000, hCo: 1800, coCont: false,
      nLB: 0, yLB: 0, fs: 850, webN: 3, sB: 850, sS: 850, sD: 850, sG: 4250, sStr: 0, nWeb: 5 },
    tanker: { label: 'Crude Oil Tanker (Aframax급, 이중 선체)', type: 'tanker', L: 239, B: 44, D: 21, T: 14.8, Cb: 0.83,
      hDB: 2300, wDS: 2300, R: 2600, hHop: 2800, wHop: 2800, hTop: 0, wTop: 0, hatchW: 0, hCo: 0, coCont: false,
      nLB: 1, yLB: 0, fs: 900, webN: 5, sB: 900, sS: 900, sD: 900, sG: 4500, sStr: 4500, nWeb: 5 },
    container: { label: 'Container Carrier (8,000 TEU급, 이중 선측)', type: 'container', L: 320, B: 42.8, D: 24.6, T: 14.5, Cb: 0.65,
      hDB: 2000, wDS: 2400, R: 1800, hHop: 0, wHop: 0, hTop: 0, wTop: 0, hatchW: 38000, hCo: 2300, coCont: true,
      nLB: 0, yLB: 0, fs: 800, webN: 4, sB: 800, sS: 800, sD: 800, sG: 4000, sStr: 3000, nWeb: 5 }
  };
  function preset(k) { const p = JSON.parse(JSON.stringify(PRESETS[k])); delete p.label; p.sc = autoScant(p); if (k === 'container') { p.sc.deck.mat = 'EH47'; p.sc.co.mat = 'EH47'; p.sc.side.mat = 'AH40'; p.sc.is.mat = 'AH40'; } return p; }

  // ---------- geometry helpers ----------
  const segLen = (a, b) => Math.hypot(b[0] - a[0], b[1] - a[1]);
  const polyLen = P => P.slice(1).reduce((s, p, i) => s + segLen(P[i], p), 0);
  function pointAt(P, d) { // point + unit tangent at distance d along polyline
    for (let i = 1; i < P.length; i++) {
      const l = segLen(P[i - 1], P[i]);
      if (d <= l || i === P.length - 1) { const f = Math.min(d / l, 1); return { p: [P[i - 1][0] + (P[i][0] - P[i - 1][0]) * f, P[i - 1][1] + (P[i][1] - P[i - 1][1]) * f], u: [(P[i][0] - P[i - 1][0]) / l, (P[i][1] - P[i - 1][1]) / l] }; }
      d -= l;
    }
  }
  function inPoly(pt, P) { let c = false; for (let i = 0, j = P.length - 1; i < P.length; j = i++) { const a = P[i], b = P[j]; if ((a[1] > pt[1]) !== (b[1] > pt[1]) && pt[0] < (b[0] - a[0]) * (pt[1] - a[1]) / (b[1] - a[1]) + a[0]) c = !c; } return c; }
  const area = P => Math.abs(P.reduce((s, p, i) => { const q = P[(i + 1) % P.length]; return s + p[0] * q[1] - q[0] * p[1]; }, 0)) / 2;
  const mir = P => P.map(p => [-p[0], p[1]]);
  function ellipse(cy, cz, a, b, n = 20) { const r = []; for (let i = 0; i < n; i++) { const t = i / n * Math.PI * 2; r.push([cy + a * Math.cos(t), cz + b * Math.sin(t)]); } return r; }
  const near = (v, arr, tol = 0.06) => arr.some(a => Math.abs(a - v) < tol);

  // ---------- build ----------
  function build(inp) {
    const I = inp, mm = v => (+v || 0) / 1000, issues = [];
    const L = +I.L, B = +I.B, D = +I.D, T = +I.T, Cb = +I.Cb, B2 = B / 2;
    const hDB = mm(I.hDB), wDS = mm(I.wDS), R = mm(I.R), hHop = mm(I.hHop), wHop = mm(I.wHop), hTop = mm(I.hTop), wTop = mm(I.wTop);
    const hH = mm(I.hatchW) / 2, hCo = mm(I.hCo), yLB = mm(I.yLB), nLB = +I.nLB | 0;
    const fs = mm(I.fs), webN = Math.max(1, +I.webN | 0), sB = mm(I.sB), sS = mm(I.sS), sD = mm(I.sD), sG = mm(I.sG), sStr = mm(I.sStr), nWeb = Math.max(1, +I.nWeb | 0);
    const NG = m => issues.push({ lv: 'NG', msg: m }), WN = m => issues.push({ lv: 'WARN', msg: m });

    if (!(L > 20 && B > 3 && D > 2)) NG('L·B·D 값을 확인하세요.');
    if (!(T > 0 && T < D)) NG('흘수 T는 0보다 크고 D보다 작아야 합니다.');
    if (!(Cb > 0.4 && Cb < 0.95)) NG('Cb는 0.40~0.95 범위로 입력하세요.');
    if (!(hDB > 0.6 && hDB < D / 3)) NG('이중저 높이(hDB)는 600 mm 이상, D/3 미만이어야 합니다.');
    if (!(R > 0.3 && R < Math.min(B2, D) / 2)) NG('빌지 반경 R을 확인하세요 (300 mm 초과, B/4·D/2 미만).');
    if (wDS && wDS < 0.8) NG('이중 선측 폭(wDS)은 0(단일 선측) 또는 800 mm 이상이어야 합니다.');
    if ([fs, sB, sS, sD].some(s => !(s >= 0.3 && s <= 1.5))) NG('Frame·Longi 간격은 300~1,500 mm 범위로 입력하세요.');
    if (!(sG >= 1.5)) NG('거더 간격은 1,500 mm 이상이어야 합니다.');
    if (hH && hH > B2 - 0.5) NG('Hatch 폭이 너무 큽니다 (B − 1,000 mm 이하).');
    if (nLB === 2 && !(yLB > 1 && yLB < B2 - wDS - 1)) NG('종격벽 2열이면 CL 거리(yLB)를 내측판 안쪽으로 입력하세요.');
    if (Math.abs(L / B) > 9 || L / D > 18) WN('L/B 또는 L/D 비가 일반 범위를 벗어납니다.');
    if (L < 90) WN('L < 90 m: IACS UR S7 최소 단면계수식 적용 범위 밖입니다.');
    if (issues.some(i => i.lv === 'NG')) return { ok: false, issues };

    const ds = wDS > 0, yIS = B2 - wDS, ySide = ds ? yIS : B2;
    const hop = hHop > 0 && wHop > 0, yHS = hop ? ySide - wHop : ySide, zHT = hDB + (hop ? hHop : 0);
    const top = hTop > 0 && wTop > 0, zTL = D - hTop, yTE = ySide - wTop;
    if (yHS < 1.5) NG('Hopper 폭이 너무 커서 내저판이 남지 않습니다.');
    if (top && zTL < zHT + 1) NG('Topside 하단이 Hopper 상단보다 낮습니다.');
    if (top && hH && Math.abs(hH - yTE) > 0.01 && hH > yTE + 0.01) WN('Hatch 폭이 Topside 안쪽 끝보다 넓습니다.');
    if (!ds && !hop && R >= hDB) NG('단일 선측·Hopper 없음이면 R은 hDB보다 작아야 합니다.');

    // outer contour (port, CL → deck at side)
    const arc = []; for (let i = 0; i <= 12; i++) { const a = -Math.PI / 2 + i / 12 * Math.PI / 2; arc.push([B2 - R + R * Math.cos(a), R + R * Math.sin(a)]); }
    const outer = [[0, 0], ...arc, [B2, D], [0, D]];
    // inner hull lines (port)
    const IC = ds ? [[0, hDB], [yHS, hDB], ...(hop ? [[yIS, zHT]] : []), ...(top ? [[yIS, zTL], [yTE, D]] : [[yIS, D]])]
      : [[0, hDB], [yHS, hDB], ...(hop ? [[B2, zHT]] : [])];
    const chk = []; IC.forEach((p, i) => { if (i) for (const f of [0.02, 0.25, 0.5, 0.75, 0.98]) chk.push([IC[i - 1][0] + (p[0] - IC[i - 1][0]) * f, IC[i - 1][1] + (p[1] - IC[i - 1][1]) * f]); });
    if (chk.some(p => !inPoly(p, outer))) NG('내부 선각(내저판·Hopper·내측판)이 외판 밖으로 나갑니다. 빌지 반경·Hopper 치수를 확인하세요.');
    if (!ds && hop && zHT < R + 0.2) NG('Hopper 상단이 빌지 원호보다 낮습니다 (hDB + Hopper 높이 > R + 200 mm).');
    if (ds) { // double-hull clearance (inner hull → outer shell)
      const segD = (p, a, b) => { const dx = b[0] - a[0], dy = b[1] - a[1], l2 = dx * dx + dy * dy, t = Math.max(0, Math.min(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2)); return Math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy); };
      let dmin = Infinity; IC.forEach((p, i) => { if (!i) return; for (let f = 0; f <= 1.0001; f += 0.05) { const q = [IC[i - 1][0] + (p[0] - IC[i - 1][0]) * f, IC[i - 1][1] + (p[1] - IC[i - 1][1]) * f]; if (q[1] > D - 0.3) continue; for (let j = 1; j < outer.length - 1; j++) dmin = Math.min(dmin, segD(q, outer[j - 1], outer[j])); } });
      if (dmin < 0.5) NG(`이중 선체 간격이 ${fmt(dmin * 1000, 0)} mm로 너무 좁습니다 (빌지부 확인).`);
      else if (dmin < 1.0) WN(`이중 선체 최소 간격 ${fmt(dmin * 1000, 0)} mm — 1,000 mm 미만입니다 (MARPOL 등 확인 필요).`);
      if (I.type === 'tanker' && hDB < Math.max(1.0, Math.min(B / 15, 2.0)) - 1e-6) WN(`이중저 높이가 MARPOL 기준값 min(B/15, 2.0 m) = ${fmt(Math.min(B / 15, 2), 2)} m보다 낮습니다.`);
    }
    if (issues.some(i => i.lv === 'NG')) return { ok: false, issues };

    // ---------- grid ----------
    const webSp = webN * fs, FRm = Math.round(L / 2 / webSp) * webN;
    const webFR = []; for (let i = 0; i < nWeb; i++) webFR.push(FRm + (i - Math.floor(nWeb / 2)) * webN);
    const x0 = webFR[0] * fs - webSp / 2, x1 = webFR[webFR.length - 1] * fs + webSp / 2, xm = FRm * fs;
    const frames = []; for (let f = Math.ceil(x0 / fs - 1e-6); f * fs <= x1 + 1e-6; f++) frames.push({ name: 'FR' + f, fr: f, x: f * fs, web: webFR.includes(f) });

    // ---------- plate systems ----------
    const sc = I.sc, plates = [], stiffs = [];
    const add = (id, grp, side, pts, extra = {}) => { const s = sc[grp]; const o = { id, kind: 'plate', grp, side, pts, t: s.t / 1000, mat: s.mat, strength: true, ...extra }; plates.push(o); return o; };
    const pair = (id, grp, pts, extra) => [add(id + '-P', grp, 'P', pts, extra), add(id + '-S', grp, 'S', mir(pts), extra)];

    add('BOT', 'bot', 'C', [[-(B2 - R), 0], [B2 - R, 0]]);
    pair('BLG', 'bilge', arc);
    pair('SID', 'side', [[B2, R], [B2, D]]);
    if (hH > 0) pair('DCK', 'deck', [[hH, D], [B2, D]]); else add('DCK', 'deck', 'C', [[-B2, D], [B2, D]]);
    add('IB', 'ib', 'C', [[-yHS, hDB], [yHS, hDB]]);
    if (hop) pair('HOP', 'hop', [[yHS, hDB], [ySide, zHT]]);
    if (ds) pair('INS', 'is', [[yIS, zHT], [yIS, top ? zTL : D]]);
    if (top) pair('TSS', 'top', [[ySide, zTL], [yTE, D]]);
    const lbY = nLB === 1 ? [0] : nLB === 2 ? [yLB, -yLB] : [];
    if (nLB === 1) add('LBH', 'lb', 'C', [[0, hDB], [0, D]]);
    if (nLB === 2) pair('LBH', 'lb', [[yLB, hDB], [yLB, D]]);
    const girY = [0]; for (let k = 1; k * sG < yHS - 0.4; k++) girY.push(k * sG);
    add('GIR-CL', 'gir', 'C', [[0, 0], [0, hDB]], { label: 'CL' });
    girY.slice(1).forEach((g, i) => pair('GIR-' + (i + 1), 'gir', [[g, 0], [g, hDB]], { label: 'No.' + (i + 1) }));
    const strZ = []; if (ds && sStr > 0) for (let z = zHT + sStr; z < (top ? zTL : D) - 0.8; z += sStr) strZ.push(z);
    strZ.forEach((z, i) => pair('STR-' + (i + 1), 'str', [[yIS, z], [B2, z]], { label: 'No.' + (i + 1) }));
    if (hH > 0 && hCo > 0) {
      pair('COA', 'co', [[hH, D], [hH, D + hCo]], { strength: !!I.coCont, label: 'Side' });
      pair('COT', 'co', [[hH - 0.15, D + hCo], [hH + 0.75, D + hCo]], { strength: !!I.coCont, label: 'Top' });
    }

    // ---------- stiffener systems ----------
    const allG = [...girY, ...girY.map(g => -g)], lbAll = lbY;
    function sys(plate, list) {
      const pn = sc[plate.grp].prof; if (!pn || !list.length) return;
      const p = parseProf(pn); if (!p) return;
      stiffs.push({ id: 'SS-' + plate.id, kind: 'stiff', grp: plate.grp, side: plate.side, plate: plate.id, prof: pn, P: p, pr: profProps(p), list, t: plate.t });
    }
    const PS = id => plates.find(p => p.id === id);
    const mirS = l => l.map(s => ({ y: -s.y, z: s.z, ny: -s.ny, nz: s.nz }));
    const lin = (from, to, step, fn) => { const r = []; for (let k = 1; k * step < to + 1e-9; k++) { const v = k * step; if (v > from) r.push(fn(v)); } return r; };
    { // bottom & inner bottom & deck (centre or P/S)
      const ys = []; for (let k = 1; k * sB < B2 - R - 0.1; k++) ys.push(k * sB);
      sys(PS('BOT'), [...ys, ...ys.map(y => -y)].filter(y => !near(y, allG) && !near(y, lbAll)).sort((a, b) => a - b).map(y => ({ y, z: 0, ny: 0, nz: 1 })));
      const yi = ys.filter(y => y < yHS - 0.15);
      sys(PS('IB'), [...yi, ...yi.map(y => -y)].filter(y => !near(y, allG) && !near(y, lbAll)).sort((a, b) => a - b).map(y => ({ y, z: hDB, ny: 0, nz: -1 })));
      if (hH > 0) { const l = lin(hH + 0.15, B2 - 0.2, sD, y => ({ y, z: D, ny: 0, nz: -1 })); sys(PS('DCK-P'), l); sys(PS('DCK-S'), mirS(l)); }
      else { const yd = []; for (let k = 1; k * sD < B2 - 0.2; k++) yd.push(k * sD); sys(PS('DCK'), [...yd, ...yd.map(y => -y)].filter(y => !near(y, lbAll)).sort((a, b) => a - b).map(y => ({ y, z: D, ny: 0, nz: -1 }))); }
    }
    { // bilge
      const al = Math.PI * R / 2, n = Math.max(0, Math.round(al / sB) - 1), l = [];
      for (let i = 1; i <= n; i++) { const a = -Math.PI / 2 + i / (n + 1) * Math.PI / 2, c = [B2 - R, R]; l.push({ y: c[0] + R * Math.cos(a), z: c[1] + R * Math.sin(a), ny: -Math.cos(a), nz: -Math.sin(a) }); }
      sys(PS('BLG-P'), l); sys(PS('BLG-S'), mirS(l));
    }
    { // side shell
      const l = lin(R + 0.15, D - 0.2, sS, z => z).filter(z => (ds || z < zHT - 0.1 || (top && z > zTL + 0.1)) && !near(z, strZ, 0.1)).map(z => ({ y: B2, z, ny: -1, nz: 0 }));
      sys(PS('SID-P'), l); sys(PS('SID-S'), mirS(l));
    }
    if (ds) { const zt = top ? zTL : D; const l = lin(zHT + 0.15, zt - 0.2, sS, z => z).filter(z => !near(z, strZ, 0.1)).map(z => ({ y: yIS, z, ny: 1, nz: 0 })); sys(PS('INS-P'), l); sys(PS('INS-S'), mirS(l)); }
    const along = (a, b, step, n) => { const P = [a, b], Ln = polyLen(P), r = []; for (let d = step; d < Ln - 0.15; d += step) { const q = pointAt(P, d); r.push({ y: q.p[0], z: q.p[1], ny: n[0], nz: n[1] }); } return r; };
    if (hop) { const a = [yHS, hDB], b = [ySide, zHT], l0 = segLen(a, b), n = [(b[1] - a[1]) / l0, -(b[0] - a[0]) / l0]; const l = along(a, b, sB, n); sys(PS('HOP-P'), l); sys(PS('HOP-S'), mirS(l)); }
    if (top) { const a = [ySide, zTL], b = [yTE, D], l0 = segLen(a, b), n = [(b[1] - a[1]) / l0, -(b[0] - a[0]) / l0]; const l = along(a, b, sD, n); sys(PS('TSS-P'), l); sys(PS('TSS-S'), mirS(l)); }
    if (nLB === 1) sys(PS('LBH'), lin(hDB + 0.2, D - 0.2, sS, z => ({ y: 0, z, ny: 1, nz: 0 })));
    if (nLB === 2) { const l = lin(hDB + 0.2, D - 0.2, sS, z => ({ y: yLB, z, ny: 1, nz: 0 })); sys(PS('LBH-P'), l); sys(PS('LBH-S'), mirS(l)); }

    // ---------- transverse members ----------
    const members = [], tw = sc.web.t / 1000;
    const holesDB = []; { const bays = [...girY, yHS]; for (let i = 0; i < bays.length - 1; i++) { const w = bays[i + 1] - bays[i], a = Math.min(0.4, w / 2 - 0.3), b = Math.min(0.3, hDB / 2 - 0.35); if (a > 0.15 && b > 0.12) holesDB.push(ellipse((bays[i] + bays[i + 1]) / 2, hDB / 2, a, b)); } }
    const holesDS = []; if (ds && wDS >= 1.4) { const zs = [zHT, ...strZ, top ? zTL : D]; for (let i = 0; i < zs.length - 1; i++) { const h = zs[i + 1] - zs[i]; if (h > 1.6) holesDS.push(ellipse(yIS + wDS / 2, (zs[i] + zs[i + 1]) / 2, Math.min(0.4, wDS / 2 - 0.35), Math.min(0.6, h / 2 - 0.5))); } }
    let ringPolys;
    if (ds) {
      const inner = IC.slice().reverse();
      ringPolys = [{ c: [...outer.slice(0, -1).filter(p => !(p[0] === B2 && p[1] === D)), [B2, D], ...inner], h: [...holesDB, ...holesDS] }];
    } else {
      const lowOuter = [[0, 0], ...arc, ...(hop ? [[B2, zHT]] : [])];
      const low = hop ? [...lowOuter, [yHS, hDB], [0, hDB]] : [...lowOuter.filter(p => p[1] <= hDB), [B2, hDB], [0, hDB]];
      ringPolys = [{ c: low, h: holesDB }];
      if (top) ringPolys.push({ c: [[B2, zTL], [B2, D], [yTE, D]], h: [] });
    }
    const ringArea = ringPolys.reduce((s, r) => s + area(r.c) - r.h.reduce((a, h) => a + area(h), 0), 0) * 2;
    webFR.forEach(f => {
      const polys = []; ringPolys.forEach(r => { polys.push(r); polys.push({ c: mir(r.c), h: r.h.map(mir) }); });
      members.push({ id: 'TW-FR' + f, kind: 'member', grp: 'web', mtype: ds ? 'Transverse Web Ring' : 'Floor + Hopper/Topside Web', fr: f, x: f * fs, t: tw, polys, area: ringArea });
    });
    let sfW = 0;
    if (!ds) {
      const p = parseProf(sc.sf.prof || 'T450x12+150x20'), tS = sc.side.t / 1000, zb = zHT, zt = top ? zTL : D, h = p.h / 1000, t1 = p.tw / 1000;
      const bf = (p.bf || p.tw * 2.5) / 1000, tf = (p.tf || p.tw) / 1000;
      const yOut = B2 - tS / 2;
      const boxes = s => [{ rect: [[s * yOut, zb], [s * (yOut - h), zb], [s * (yOut - h), zt], [s * yOut, zt]], dx: t1 }, { rect: [[s * (yOut - h), zb], [s * (yOut - h + tf), zb], [s * (yOut - h + tf), zt], [s * (yOut - h), zt]], dx: bf }];
      const a1 = profProps(p).A * (zt - zb) * 2; sfW = a1;
      frames.forEach(F => members.push({ id: 'SF-' + F.name, kind: 'member', grp: 'sf', mtype: 'Side Frame (P/S)', fr: F.fr, x: F.x, prof: p.name, boxes: [...boxes(1), ...boxes(-1)], area: 0, vol: a1 }));
    }
    if (ds && hH === 0) {
      const dDT = Math.max(0.8, Math.round(0.045 * B * 10) / 10), tD = sc.deck.t / 1000, zt = D - tD / 2, bf = 0.2, tf = 0.02;
      webFR.forEach(f => members.push({ id: 'DT-FR' + f, kind: 'member', grp: 'web', mtype: 'Deck Transverse', fr: f, x: f * fs, t: tw,
        boxes: [{ rect: [[-yIS, zt - dDT], [yIS, zt - dDT], [yIS, zt], [-yIS, zt]], dx: tw }, { rect: [[-yIS, zt - dDT], [yIS, zt - dDT], [yIS, zt - dDT + tf], [-yIS, zt - dDT + tf]], dx: bf }],
        area: 0, vol: (2 * yIS) * (dDT * tw + bf * tf) }));
    }

    const geo = { B, B2, D, T, L, R, hDB, wDS, yIS, ySide, yHS, zHT, zTL, yTE, hH, hCo, ds, hop, top, arc, outer, IC, girY, strZ, lbY, x0, x1, xm, fs, webSp };
    const model = { ok: true, issues, inp: JSON.parse(JSON.stringify(I)), geo, frames, webFR, FRm, plates, stiffs, members };
    model.props = sectionProps(model);
    const transVol = members.reduce((s, m) => s + (m.vol != null ? m.vol : m.area * m.t), 0);
    model.props.wTrans = transVol * 7.85 / (x1 - x0);
    if (model.props.rd < 1) WN(`갑판 단면계수 부족: Z_deck ${fmt(model.props.Zd, 2)} m³ < 최소 ${fmt(model.props.Wd, 2)} m³ — "Scantling 자동 조정"으로 보강하세요.`);
    if (model.props.rb < 1) WN(`선저 단면계수 부족: Z_bottom ${fmt(model.props.Zb, 2)} m³ < 최소 ${fmt(model.props.Wb, 2)} m³.`);
    return model;
  }
  const fmt = (v, d = 1) => (+v).toLocaleString('en-US', { minimumFractionDigits: d, maximumFractionDigits: d });

  // ---------- midship section properties ----------
  function sectionProps(M) {
    const el = []; // {name, A, z, Io}
    M.plates.filter(p => p.strength).forEach(p => {
      for (let i = 1; i < p.pts.length; i++) {
        const a = p.pts[i - 1], b = p.pts[i], l = segLen(a, b), A = l * p.t, dz = b[1] - a[1];
        el.push({ id: p.id, A, z: (a[1] + b[1]) / 2, Io: A * dz * dz / 12 });
      }
    });
    M.stiffs.forEach(s => s.list.forEach(q => {
      const z = q.z + q.nz * (s.t / 2 + s.pr.e), nz2 = q.nz * q.nz;
      el.push({ id: s.id, A: s.pr.A, z, Io: s.pr.Is * nz2 + s.pr.Iw * (1 - nz2) });
    }));
    const A = el.reduce((s, e) => s + e.A, 0), NA = el.reduce((s, e) => s + e.A * e.z, 0) / A;
    const Iy = el.reduce((s, e) => s + e.Io + e.A * (e.z - NA) ** 2, 0);
    const g = M.geo, I = M.inp, L = +I.L;
    const Zd = Iy / (g.D - NA), Zb = Iy / NA;
    const cn = L <= 300 ? 10.75 - Math.pow(Math.max(0, 300 - L) / 100, 1.5) : L <= 350 ? 10.75 : 10.75 - Math.pow((L - 350) / 150, 1.5);
    const kd = MATK[I.sc.deck.mat] || 1, kb = MATK[I.sc.bot.mat] || 1;
    const W0 = cn * L * L * g.B * (+I.Cb + 0.7) * 1e-6; // m³ (k=1)
    const Wd = W0 * kd, Wb = W0 * kb;
    const byGrp = {}; el.forEach(e => { const k = e.id.replace(/^SS-/, 'stiff:'); byGrp[k] = (byGrp[k] || 0) + e.A; });
    return { A, NA, I: Iy, Zd, Zb, cn, kd, kb, Wd, Wb, rd: Zd / Wd, rb: Zb / Wb, wLong: A * 7.85, nEl: el.length };
  }

  // ---------- scantling auto-size (deck / bottom flange only) ----------
  function autoSize(inp) {
    const W = JSON.parse(JSON.stringify(inp)), log = [];
    const UP = { deck: 50, top: 35, side: 45, is: 45, co: 90 }, DN = { bot: 40, bilge: 40, ib: 40 };
    const before = {}; [...Object.keys(UP), ...Object.keys(DN)].forEach(k => before[k] = W.sc[k].t);
    let M = build(W); if (!M.ok) return { ok: false, model: M, log };
    const has = k => M.plates.some(p => p.grp === k && p.strength);
    const bump = caps => { let ch = false; for (const k in caps) if (has(k) && W.sc[k].t < caps[k]) { W.sc[k].t += 0.5; ch = true; } return ch; };
    for (let i = 0; i < 200 && (M.props.rd < 1 || M.props.rb < 1); i++) {
      let ch = false;
      if (M.props.rd < 1) ch = bump(UP) || ch;
      if (M.props.rb < 1) ch = bump(DN) || ch;
      if (!ch) break;
      M = build(W);
    }
    for (const k in before) if (before[k] !== W.sc[k].t) log.push({ grp: k, from: before[k], to: W.sc[k].t });
    return { ok: M.props.rd >= 1 && M.props.rb >= 1, inp: W, model: M, log };
  }

  // ---------- exports ----------
  const mmP = P => P.map(p => [Math.round(p[0] * 1000), Math.round(p[1] * 1000)]);
  function buildPlan(M) {
    const g = M.geo, I = M.inp;
    return {
      schema: 'HWO.SFD.Midship.BuildPlan/v1', generated: new Date().toISOString(), units: 'mm', coordinate: 'X fwd from AP · Y port · Z up from BL',
      note: 'Scantling은 가정값(선급 계산 아님). CAA/EKL로 3DEXPERIENCE SFD 객체 생성 시 입력용.',
      input: I,
      grid: {
        frameSystem: { spacing: +I.fs, frames: M.frames.map(f => ({ name: f.name, x: Math.round(f.x * 1000), web: f.web })) },
        longitudinalPlanes: [...new Set(M.stiffs.flatMap(s => s.list.filter(q => q.nz !== 0 && Math.abs(q.ny) < 1e-6).map(q => Math.round(Math.abs(q.y) * 1000))))].sort((a, b) => a - b).map(y => ({ name: 'LP' + Math.round(y / +I.sB), y })),
        deckPlanes: [{ name: 'BL', z: 0 }, { name: 'IB', z: Math.round(g.hDB * 1000) }, { name: 'UD', z: Math.round(g.D * 1000) }]
      },
      plateSystems: M.plates.map(p => ({ id: p.id, type: G[p.grp].en, side: p.side, support: { plane: 'YZ section', polyline: mmP(p.pts) }, xRange: [Math.round(g.x0 * 1000), Math.round(g.x1 * 1000)], thickness: Math.round(p.t * 10000) / 10, material: p.mat, longitudinalStrength: p.strength })),
      stiffenerSystems: M.stiffs.map(s => ({ id: s.id, onPlate: s.plate, profile: s.prof, count: s.list.length, orientation: 'normal toward stiffener side', positions: s.list.map(q => ({ y: Math.round(q.y * 1000), z: Math.round(q.z * 1000), n: [+q.ny.toFixed(3), +q.nz.toFixed(3)] })) })),
      members: M.members.map(m => ({ id: m.id, type: m.mtype, frame: 'FR' + m.fr, x: Math.round(m.x * 1000), thickness: m.t ? Math.round(m.t * 10000) / 10 : null, profile: m.prof || null })),
      sectionProperties: { area_m2: +M.props.A.toFixed(4), NA_m: +M.props.NA.toFixed(3), I_m4: +M.props.I.toFixed(3), Zdeck_m3: +M.props.Zd.toFixed(3), Zbottom_m3: +M.props.Zb.toFixed(3), WminDeck_m3: +M.props.Wd.toFixed(3), WminBottom_m3: +M.props.Wb.toFixed(3), rule: 'IACS UR S7 Wmin = cn·L²·B·(Cb+0.7)·k (참고용)' }
    };
  }
  function scantCSV(M) {
    const rows = [['ID', 'Group', 'Side', 'Thickness_mm', 'Material', 'Stiffener', 'Stiffener_Count', 'Longitudinal_Strength']];
    M.plates.forEach(p => { const s = M.stiffs.find(x => x.plate === p.id); rows.push([p.id, G[p.grp].en, p.side, (p.t * 1000).toFixed(1), p.mat, s ? s.prof : '', s ? s.list.length : 0, p.strength ? 'Y' : 'N']); });
    M.members.forEach(m => rows.push([m.id, m.mtype, 'P/S', m.t ? (m.t * 1000).toFixed(1) : '', m.t ? M.inp.sc.web.mat : M.inp.sc.sf.mat, m.prof || '', '', 'N']));
    return '﻿' + rows.map(r => r.map(v => /[",\n]/.test(String(v)) ? '"' + String(v).replace(/"/g, '""') + '"' : v).join(',')).join('\r\n');
  }

  return { GROUPS, G, MATK, PROFILES, PRESETS, parseProf, profPoly, profProps, autoScant, preset, build, sectionProps, autoSize, buildPlan, scantCSV, fmt };
})();
if (typeof module !== 'undefined') module.exports = CORE;

