/* ===== v23: Slot 파라메트릭 (REV 실제 Slot → 형식·파라미터 → 다시 생성 → 편차) — DOM 없음 =====
 * 좌표: u = 판 가장자리 방향(+Y 쪽), v = 판 안쪽 깊이. 웨브 중심 u = 0 기준으로 저장.
 * 형식 K (Keyhole: 웨브 양쪽 좁은 틈 + Flange 주머니) / O (Open: 한쪽이 입구부터 열림, 웨브는 반대쪽 벽에 붙음)
 * 공통 파라미터: 틈(웨브 면 u0·u1), 주머니(uL·uR·vB·vT·r), 배수 구멍(Drain R·중심), 입구 모따기 c
 */
(function (root) {
  'use strict';
  const D2 = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
  function walls(P, minLen) { const o = []; for (let i = 0; i + 1 < P.length; i++) { const a = P[i], b = P[i + 1]; if (Math.abs(a[0] - b[0]) < 1.5 && Math.abs(a[1] - b[1]) >= minLen) o.push({ u: (a[0] + b[0]) / 2, v0: Math.min(a[1], b[1]), v1: Math.max(a[1], b[1]), i }); } return o; }
  // REV Slot 점열 → 형식·파라미터
  function recognize(P0, prof) {
    let P = P0.map(p => [p[0], p[1]]); if (P[0][0] > P[P.length - 1][0]) P.reverse();
    const vT = Math.max(...P.map(p => p[1])), W = walls(P, 80).filter(w => w.v1 < vT - 30);
    if (W.length < 2) return null;
    let fam, u0, u1, vB, open = null;
    const pairs = []; for (let i = 0; i < W.length; i++) for (let j = i + 1; j < W.length; j++) { const g = Math.abs(W[i].u - W[j].u); if (g > 3 && g < 40) pairs.push([W[i], W[j], g]); }
    if (pairs.length) { const [a, b] = pairs.sort((x, y) => (y[0].v1 - y[0].v0 + y[1].v1 - y[1].v0) - (x[0].v1 - x[0].v0 + x[1].v1 - x[1].v0))[0]; fam = 'K'; u0 = Math.min(a.u, b.u); u1 = Math.max(a.u, b.u); vB = Math.min(a.v1, b.v1); }
    else {
      const uMin = Math.min(...P.map(p => p[0])), uMax = Math.max(...P.map(p => p[0]));
      const ow = W.filter(w => w.v0 < 15 && (Math.abs(w.u - uMin) < 2 || Math.abs(w.u - uMax) < 2)).sort((a, b) => (b.v1 - b.v0) - (a.v1 - a.v0))[0];
      const ww = W.filter(w => w !== ow).sort((a, b) => (b.v1 - b.v0) - (a.v1 - a.v0))[0];
      if (!ow || !ww) return null;
      fam = 'O'; const side = ow.u < ww.u ? -1 : 1; open = { side, u: ow.u, vTop: ow.v1 };
      u0 = u1 = ww.u; vB = ww.v1;
    }
    const pk = P.filter(p => p[1] >= vB - 1), uL = Math.min(...pk.map(p => p[0])), uR = Math.max(...pk.map(p => p[0]));
    const endSpan = x => { const q = pk.filter(p => Math.abs(p[0] - x) < 2).map(p => p[1]); return q.length ? Math.max(...q) - Math.min(...q) : 0; };
    const r = Math.max(0, Math.min((vT - vB) / 2, ((vT - vB) - Math.min(endSpan(uL), endSpan(uR))) / 2, (uR - uL) / 2));
    // 배수 구멍: 틈 아래쪽(vB-50 미만)에서 틈 밖으로 튀어나온 둥근 부분
    let drain = null;
    for (const sd of [-1, 1]) {
      if (open && sd === open.side) continue;
      const wallU = sd < 0 ? u0 : u1, lob = P.filter(p => p[1] < vB - 50 && (sd < 0 ? p[0] < wallU - 3 : p[0] > wallU + 3));
      if (lob.length < 3) continue;
      const ext = lob.reduce((m, p) => (sd < 0 ? p[0] < m[0] : p[0] > m[0]) ? p : m, lob[0]), top = Math.max(...lob.map(p => p[1])), R = top - ext[1];
      const onWall = P.filter(p => Math.abs(p[0] - wallU) < 1.5 && p[1] > 20 && p[1] < vB - 20).map(p => p[1]);
      if (R > 15) drain = { side: sd, R, uc: ext[0] - sd * R, vc: ext[1], um: (sd < 0 ? P[0][0] : P[P.length - 1][0]), vw: onWall.length ? Math.min(...onWall) : ext[1] + R * 0.3 };
    }
    const c = Math.max(0, Math.min(15, Math.round(Math.min(...W.filter(w => w.v0 < 20).map(w => w.v0).concat([20])))));
    const web = fam === 'K' ? (u0 + u1) / 2 : (open.side < 0 ? u0 - (prof ? prof.tw / 2 : 6) : u0 + (prof ? prof.tw / 2 : 6));   // 웨브 중심 (O형은 벽에 붙은 웨브 두께 반)
    const Q = { fam, web, gap: [u0 - web, u1 - web], vB, vT, uL: uL - web, uR: uR - web, r: Math.round(r), c, drain: drain && { side: drain.side, R: Math.round(drain.R), uc: Math.round(drain.uc - web), vc: Math.round(drain.vc), um: Math.round(drain.um - web), vw: Math.round(drain.vw) }, open: open && { side: open.side, u: Math.round(open.u - web), vTop: Math.round(open.vTop) },
      mouth: [P[0][0] - web, P[P.length - 1][0] - web] };
    const Pw = P.map(p => [p[0] - web, p[1]]);
    const devRect = deviation(generate(Q), Pw); Q.model = 'rect'; Q.dev = devRect;
    try { const M = lobeModel(Pw, Q); if (M) { const g = genLobe(Q, M), dl = deviation(g, Pw); if (dl.max < devRect.max) { Q.model = 'lobe'; Q.lobe = M; Q.dev = dl; } } } catch (e) { }
    if (prof && prof.h) Q.rule = toRule(Q, prof);
    return Q;
  }
  // 관통 단면 기준 여유값 (단면이 바뀌어도 같은 규칙으로 다시 만들 수 있게)
  // 관통 단면(h·bf·tw·tf) 기준 여유값 = Slot 형식 규칙. 단면이 바뀌면 같은 여유로 다시 만든다
  const rd = v => Math.round(v * 10) / 10;
  function toRule(Q, pr) {
    const h = pr.h, tf = pr.tf || 0, bf = pr.bf || pr.tw, tw = pr.tw;
    const R = { fam: Q.fam, model: Q.model, webClear: Q.fam === 'K' ? rd(((Q.gap[1] - Q.gap[0]) - tw) / 2) : 0, flangeLow: rd((h - tf) - Q.vB), flangeTop: rd(Q.vT - h), flangeL: rd(-Q.uL - bf / 2), flangeR: rd(Q.uR - bf / 2), r: Q.r, c: Q.c,
      drain: Q.drain, open: Q.open && { side: Q.open.side, du: rd(Q.open.u + Q.open.side * -1 * bf / 2 * -1), vTop: Q.open.vTop } };
    if (Q.open) R.open.du = rd(-Q.open.side * Q.open.u - bf / 2);   // 플랜지 끝에서 열린 벽까지
    if (Q.model === 'lobe' && Q.lobe) { const L = Q.lobe; R.lobe = { ends: {}, apex: { u: rd(L.apex[0]), dv: rd(L.apex[1] - h) }, oc: L.openCorner ? { r: rd(L.openCorner.r), dvS: rd(L.openCorner.vS - h) } : null };
      for (const sd of [-1, 1]) if (L.ends[sd]) { const e = L.ends[sd]; R.lobe.ends[sd] = { du: rd(sd * e.u - bf / 2), dv: rd(e.v - h), r: rd(e.r) }; } }
    return R;
  }
  function fromRule(R, pr) {
    const h = pr.h, tf = pr.tf || 0, bf = pr.bf || pr.tw, tw = pr.tw;
    const gap = R.fam === 'K' ? [-tw / 2 - R.webClear, tw / 2 + R.webClear] : (R.open && R.open.side < 0 ? [tw / 2, tw / 2] : [-tw / 2, -tw / 2]);
    const Q = { fam: R.fam, model: R.model, web: 0, gap, vB: h - tf - R.flangeLow, vT: h + R.flangeTop, uL: -bf / 2 - R.flangeL, uR: bf / 2 + R.flangeR, r: R.r, c: R.c, drain: R.drain,
      open: R.open && { side: R.open.side, u: -R.open.side * (bf / 2 + R.open.du), vTop: R.open.vTop } };
    if (R.lobe) { Q.lobe = { ends: {}, apex: [R.lobe.apex.u, h + R.lobe.apex.dv], openCorner: R.lobe.oc ? { r: R.lobe.oc.r, vS: h + R.lobe.oc.dvS } : null };
      for (const sd of [-1, 1]) if (R.lobe.ends[sd]) { const e = R.lobe.ends[sd]; Q.lobe.ends[sd] = { u: sd * (bf / 2 + e.du), v: h + e.dv, r: e.r }; } }
    return Q;
  }
  const arc = (cx, cy, r, a0, a1, n) => { const o = []; for (let i = 0; i <= n; i++) { const a = a0 + (a1 - a0) * i / n; o.push([cx + r * Math.cos(a), cy + r * Math.sin(a)]); } return o; };
  // 파라미터 → Slot 점열 (입구 왼쪽 → 오른쪽, u 웨브 기준)
  function generate(Q) {
    const { gap, vB, vT, uL, uR, c } = Q, r = Math.min(Q.r, (vT - vB) / 2, (uR - uL) / 2), out = [], H = Math.PI / 2;
    const pocket = () => { const o = [];
      o.push([uL + r, vB]); o.push(...arc(uL + r, vB + r, r, -H, -Math.PI, 5).slice(1)); o.push([uL, vT - r]); o.push(...arc(uL + r, vT - r, r, Math.PI, H, 5).slice(1));
      o.push([uR - r, vT]); o.push(...arc(uR - r, vT - r, r, H, 0, 5).slice(1)); o.push([uR, vB + r]); o.push(...arc(uR - r, vB + r, r, 0, -H, 5).slice(1)); return o; };
    const P = pocket(), iL = 0, before = [], after = [];
    const leftDown = [], rightDown = [];
    // 왼쪽 벽 (입구 → 주머니)
    if (Q.open && Q.open.side < 0) { before.push([Q.open.u, 0], [Q.open.u, Math.min(Q.open.vTop, vB)]); }
    else { const u = gap[0]; if (Q.drain && Q.drain.side < 0) before.push(...drainPts(Q.drain, u, -1)); else before.push([u - c, 0], [u, c]); before.push([u, vB]); }
    if (Q.open && Q.open.side > 0) { after.push([Q.open.u, Math.min(Q.open.vTop, vB)], [Q.open.u, 0]); }
    else { const u = gap[1]; after.push([u, vB]); if (Q.drain && Q.drain.side > 0) after.push(...drainPts(Q.drain, u, 1).reverse()); else after.push([u, c], [u + c, 0]); }
    // 주머니: 왼쪽 벽 끝에서 아래 변을 따라 왼쪽 → 둘레 → 오른쪽 벽 끝
    return [...before, ...P.filter(p => !(p[1] <= vB + 0.1 && p[0] > before[before.length - 1][0] && p[0] < after[0][0])), ...after];
  }
  function drainPts(d, wallU, sd) {   // 입구(v=0, u=um) → 원 둘레(바깥쪽으로 돌아 위로) → 벽 높이 vw에서 벽(wallU)으로
    const { R, uc, vc, um, vw } = d, o = [[um, 0]];
    const dx = um - uc, v0 = Math.abs(dx) < R ? vc - Math.sqrt(R * R - dx * dx) : vc;
    const a0 = Math.atan2(v0 - vc, um - uc), dy = vw - vc, ue = Math.abs(dy) < R ? uc - sd * Math.sqrt(R * R - dy * dy) : uc - sd * R, a1r = Math.atan2(vw - vc, ue - uc);
    let a1 = a1r; if (sd > 0) { while (a1 < a0) a1 += 2 * Math.PI; } else { while (a1 > a0) a1 -= 2 * Math.PI; }
    o.push([um, v0]); o.push(...arc(uc, vc, R, a0, a1, 14).slice(1)); o.push([wallU, vw]);
    return sd < 0 ? o : o;
  }


  function fitCircle(Q) {   // Kasa 최소제곱 원 맞춤
    const n = Q.length; if (n < 3) return null; let sx = 0, sy = 0; for (const p of Q) { sx += p[0]; sy += p[1]; } const mx = sx / n, my = sy / n;
    let suu = 0, svv = 0, suv = 0, suuu = 0, svvv = 0, suvv = 0, svuu = 0;
    for (const p of Q) { const u = p[0] - mx, v = p[1] - my; suu += u * u; svv += v * v; suv += u * v; suuu += u * u * u; svvv += v * v * v; suvv += u * v * v; svuu += v * u * u; }
    const a = suu, b = suv, c = suv, d = svv, e = 0.5 * (suuu + suvv), f = 0.5 * (svvv + svuu), det = a * d - b * c; if (Math.abs(det) < 1e-9) return null;
    const uc = (d * e - b * f) / det, vc = (a * f - c * e) / det, r = Math.sqrt(uc * uc + vc * vc + (suu + svv) / n);
    return { u: uc + mx, v: vc + my, r };
  }
  // 주머니 끝 둥근 부분(Lobe) + 꼭대기(Apex) 모델
  function lobeModel(P, Q) {
    const pk = P.filter(p => p[1] >= Q.vB + 3), out = { ends: {} };
    for (const sd of [-1, 1]) {
      if (Q.open && Q.open.side === sd) continue;
      const ext = sd < 0 ? Math.min(...pk.map(p => p[0])) : Math.max(...pk.map(p => p[0])), near = pk.filter(p => Math.abs(p[0] - ext) < 70);
      const dense = []; for (let i = 0; i + 1 < P.length; i++) { const a = P[i], b = P[i + 1]; if (a[1] < Q.vB + 3 || b[1] < Q.vB + 3) continue; if (Math.abs(a[0] - ext) > 70 || Math.abs(b[0] - ext) > 70) continue; const n = Math.ceil(D2(a, b) / 4); for (let k = 0; k <= n; k++) dense.push([a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n]); }
      const c = fitCircle(dense.length >= 3 ? dense : near); if (!c || c.r > 200) return null; out.ends[sd] = { u: c.u, v: c.v, r: c.r };
    }
    const top = pk.reduce((m, p) => p[1] > m[1] ? p : m, pk[0]); out.apex = [top[0], top[1]];
    if (Q.open) { const ow = Q.open.u, cr = pk.filter(p => Math.abs(p[0] - ow) < 60); const vS = Math.max(...pk.filter(p => Math.abs(p[0] - ow) < 120).map(p => p[1])); out.openCorner = { r: Math.max(0, vS - Math.max(...cr.filter(p => Math.abs(p[0] - ow) < 1).map(p => p[1]).concat([Q.open.vTop]))), vS }; }
    return out;
  }
  function genLobe(Q, M) {
    const { gap, vB, c } = Q, o = [], H = Math.PI / 2;
    const L = M.ends[-1], R = M.ends[1];
    // 왼쪽 입구 → 주머니 왼쪽
    if (Q.open && Q.open.side < 0) { const oc = M.openCorner, rr = Math.min(oc.r, 80); o.push([Q.open.u, 0], [Q.open.u, oc.vS - rr]); o.push(...arc(Q.open.u + rr, oc.vS - rr, rr, Math.PI, H, 6).slice(1)); }
    else { const u = gap[0]; if (Q.drain && Q.drain.side < 0) o.push(...drainPts(Q.drain, u, -1)); else o.push([u - c, 0], [u, c]); o.push([u, vB]);
      if (L) { const b = Math.max(-H, Math.min(H, Math.asin(Math.max(-1, Math.min(1, (vB - L.v) / L.r))))); o.push([L.u + L.r * Math.cos(Math.PI - b) , vB]); o.push(...arc(L.u, L.v, L.r, Math.PI - b + 0, Math.PI - b, 0)); o.push(...arc(L.u, L.v, L.r, -H - (H + b) * 0 + (Math.PI + b) - Math.PI, H, 0)); o.pop(); o.pop(); o.push(...arc(L.u, L.v, L.r, -Math.PI - b, -Math.PI * 1.5, 14).map(p => p)); } }
    o.push([M.apex[0], M.apex[1]]);
    if (R) { const b = Math.asin(Math.max(-1, Math.min(1, (vB - R.v) / R.r))); o.push(...arc(R.u, R.v, R.r, H, b, 14)); }
    const u = gap[1]; if (!(Q.open && Q.open.side > 0)) { o.push([u, vB]); if (Q.drain && Q.drain.side > 0) o.push(...drainPts(Q.drain, u, 1).reverse()); else o.push([u, c], [u + c, 0]); }
    return o;
  }
  function sample(P, step) { const o = []; for (let i = 0; i + 1 < P.length; i++) { const a = P[i], b = P[i + 1], n = Math.max(1, Math.ceil(D2(a, b) / step)); for (let k = 0; k < n; k++) o.push([a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n]); } o.push(P[P.length - 1]); return o; }
  function distPL(q, P) { let d = 1e12; for (let i = 0; i + 1 < P.length; i++) { const a = P[i], b = P[i + 1], dx = b[0] - a[0], dy = b[1] - a[1], L2 = dx * dx + dy * dy || 1, t = Math.max(0, Math.min(1, ((q[0] - a[0]) * dx + (q[1] - a[1]) * dy) / L2)); d = Math.min(d, Math.hypot(a[0] + dx * t - q[0], a[1] + dy * t - q[1])); } return d; }
  function deviation(A, B) { const sa = sample(A, 5), sb = sample(B, 5), d1 = sa.map(q => distPL(q, B)), d2 = sb.map(q => distPL(q, A)), all = d1.concat(d2); return { max: Math.max(...all), mean: all.reduce((s, x) => s + x, 0) / all.length }; }
  const SlotParam = { recognize, generate, genLobe, toRule, fromRule, deviation, build: Q => Q.model === 'lobe' ? genLobe(Q, Q.lobe) : generate(Q) };
  if (typeof module !== 'undefined' && module.exports) module.exports = SlotParam; else root.SlotParam = SlotParam;
})(typeof window !== 'undefined' ? window : globalThis);

