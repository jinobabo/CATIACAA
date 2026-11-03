/* ===== AVEVA REV (text) → primitive list per CNTB (no tessellation) ===== */
const REVP = (() => {
  const KEY = new Set(['HEAD', 'MODL', 'CNTB', 'CNTE', 'PRIM', 'OBST', 'INSU', 'COLR', 'END:']);
  const NPRM = { 1: 7, 2: 3, 3: 4, 4: 3, 5: 2, 6: 2, 7: 9, 8: 2, 9: 1, 10: 2 };
  const KIND = { 1: 'Pyramid', 2: 'Box', 3: 'RectTorus', 4: 'CircTorus', 5: 'EllipDish', 6: 'SphereDish', 7: 'Snout', 8: 'Cylinder', 9: 'Sphere', 10: 'Line', 11: 'FacetGroup' };
  /* matrix: column-major 12 (RVM convention). rotation part ×0.001 (mm→m), translation in m.
     We convert to mm-space 3x4 row-major: R (pure rotation·scale) and t (mm). */
  function parse(text) {
    if (typeof text !== 'string') text = new TextDecoder('utf-8').decode(text);
    if (text.charCodeAt(0) === 0xFEFF) text = text.slice(1);
    const L = text.split(/\r?\n/), NL = L.length; let li = 0, tk = [], ti = 0;
    const num = () => { while (ti >= tk.length) { if (li >= NL) throw new Error('REV 파일이 중간에 끝났습니다 (줄 ' + li + ')'); const s = L[li++].trim(); tk = s ? s.split(/\s+/) : []; ti = 0; } const v = +tk[ti++]; if (Number.isNaN(v)) throw new Error('REV 숫자 오류 (줄 ' + li + ')'); return v; };
    const nums = n => { const o = new Array(n); for (let i = 0; i < n; i++) o[i] = num(); return o; };
    const endLine = () => { tk = []; ti = 0; };
    const line = () => { endLine(); return li < NL ? L[li++] : ''; };
    const head = {}, nodes = [], stack = [], colr = {}; let seen = false;
    while (li < NL) {
      const kw = L[li].trim(); li++; endLine();
      if (!KEY.has(kw)) { if (!seen && kw) throw new Error('REV 형식이 아닙니다 (HEAD로 시작하지 않음)'); continue; }
      seen = true; if (kw === 'END:') break;
      const ver = nums(2); endLine();
      if (kw === 'HEAD') { head.info = line().trim(); head.note = line().trim(); head.date = line().trim(); head.user = line().trim(); if (ver[1] >= 2) head.enc = line().trim(); }
      else if (kw === 'MODL') { head.project = line().trim(); head.model = line().trim(); }
      else if (kw === 'CNTB') { const name = line().trim(); const p = nums(3), mat = num(); endLine(); nodes.push({ name, pos: p, mat, parent: stack.length ? stack[stack.length - 1] : -1, depth: stack.length, prims: [] }); stack.push(nodes.length - 1); }
      else if (kw === 'CNTE') stack.pop();
      else if (kw === 'COLR') { const c = nums(4); endLine(); colr[c[0]] = [c[1], c[2], c[3]]; }
      else {
        const k = num(), Rw = nums(12), bb = nums(6);
        // REV rows: r0c0 r0c1 r0c2 t0 / r1.. / r2..  → mm space
        const R = [Rw[0], Rw[1], Rw[2], Rw[4], Rw[5], Rw[6], Rw[8], Rw[9], Rw[10]].map(x => x * 1000), t = [Rw[3] * 1000, Rw[7] * 1000, Rw[11] * 1000];
        const pr = { k, R, t, bb, kw };
        if (k === 11) {
          const np = num(), polys = [];
          for (let i = 0; i < np; i++) { const nc = num(), C = []; for (let c = 0; c < nc; c++) { const nv = num(), Q = []; for (let v = 0; v < nv; v++) { const x = num(), y = num(), z = num(); num(); num(); num(); Q.push([x, y, z]); } C.push(Q); } polys.push(C); }
          pr.polys = polys;
        } else if (NPRM[k]) pr.P = nums(NPRM[k]);
        else throw new Error('알 수 없는 Primitive 번호 ' + k + ' (줄 ' + li + ')');
        endLine();
        if (stack.length) nodes[stack[stack.length - 1]].prims.push(pr);
      }
    }
    if (!seen) throw new Error('REV 형식이 아닙니다');
    return { head, nodes, colr };
  }
  return { parse, KIND, NPRM };
})();
if (typeof module !== 'undefined') module.exports = REVP;
