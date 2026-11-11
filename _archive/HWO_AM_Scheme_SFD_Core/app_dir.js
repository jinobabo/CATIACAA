/* ---------------- v02: Scheme Directory 열기 (scheme + 선체 IGES + GenTab 위치표) ---------------- */
const BUILTIN_T = () => { const n = o => Object.fromEntries(Object.entries(o).map(([k, v]) => [+k, v])); return new SchemeCore.Tables(n(SAMPLE.tables.FR), n(SAMPLE.tables.LPY), n(SAMPLE.tables.LPZ), { proj: SAMPLE.tables.proj }); };
const DS = { busy: false, job: 0, recs: [], dir: '' };
function kindOf(p) {
  if (!p.plane) return '';
  const v = Math.round(+p.plane[1]);
  let frs = ''; if (p.plane[0] === 'X' && MODEL.tables) { const e = Object.entries(MODEL.tables.FR).map(([k, x]) => [+k, x]).sort((a, b) => Math.abs(a[1] - v) - Math.abs(b[1] - v))[0]; const off = Math.round(v - e[1]); frs = 'FR' + e[0] + (off ? (off > 0 ? '+' : '') + off : ''); }
  const br = /-B\d|-B[A-Z]?\d*$/.test(p.name);
  return p.plane[0] === 'Z' ? `Deck / Tank top (Z=${v})` : p.plane[0] === 'Y' ? `Girder / L.BHD (Y=${v})` : `${br ? 'Bracket' : 'Floor / Web'} (X=${frs || v})`;
}
function setModel(R, folder, T, hull, meta) {
  freeAll(); S.built = false; S.sel = null; S.view = 'summary'; S.open = { blk: true }; HULL = hull; S.hullOn = false;
  SRC = {}; for (const [n, P] of folder.panels) SRC[n] = { file: P.file, text: P.text };
  MODEL = Object.assign(MODEL, meta, { tables: T, proj: T.meta.proj || '-' });
  const firstPan = [...folder.panels.values()][0];
  MODEL.block = firstPan ? (/BLO='([^']+)'/.exec(firstPan.text) || [, ''])[1] && `Block ${(/BLO='([^']+)'/.exec(firstPan.text))[1]}` : 'Block';
  const frs = [...Object.values(SRC).map(s => s.text).join(' ').matchAll(/FR(\d+)/g)].map(m => +m[1]);
  MODEL.frRange = frs.length ? [Math.min(...frs), Math.max(...frs)] : null;
  const ad = p => {
    const P = folder.panels.get(p.name), sts = P ? P.sts : [];
    p.kind = kindOf(p); if (Array.isArray(p.why)) { const w = p.why.filter((m, i, a) => a.indexOf(m) === i && !(/^점 (P\d+) 미해석$/.test(m) && a.some(x => x.startsWith(m.slice(2, m.indexOf(' ', 2)) + ':')))); p.whyAll = w; p.why = w.join(' · '); }
    p.nsti = sts.filter(s => s.kw === 'STI').length; p.npla = sts.filter(s => s.kw === 'PLA').length; if (!p.boundary) p.boundary = { poly: [], src: '', resolved: '' };
    return p;
  };
  const byName = (a, b) => a.name.localeCompare(b.name), ok = R.panels.filter(p => p.status === 'ok').map(ad).sort(byName), gh = R.ghosts.map(p => { ad(p); p.kind += ' — 대칭 가정'; return p; }), nd = R.panels.filter(p => p.status !== 'ok').map(ad).sort(byName);
  PAN = [...ok, ...gh, ...nd]; OK = PAN.filter(p => p.status !== 'need');
  // hull coverage vs the resolved panels
  MODEL.hullNote = '';
  if (hull && hull.ok) {
    const xs = ok.flatMap(p => p.plates.flatMap(q => q.poly3.map(v => v[0])));
    if (xs.length) { const a = Math.min(...xs), b = Math.max(...xs), over = !(b < hull.lo[0] || a > hull.hi[0]);
      MODEL.hullNote = `선체 IGES 범위 X ${(hull.lo[0] / 1000).toFixed(1)}~${(hull.hi[0] / 1000).toFixed(1)} m · Z ${(hull.lo[2] / 1000).toFixed(1)}~${(hull.hi[2] / 1000).toFixed(1)} m — scheme 블록 X ${(a / 1000).toFixed(1)}~${(b / 1000).toFixed(1)} m와 ${over ? '겹침' : '겹치지 않음'}`; }
  }
  $('#hint').hidden = false; renderTree(); renderResult(); render();
}
function loadSample() {
  const T = BUILTIN_T(), folder = SchemeCore.readFolder(SAMPLE.files), R = SchemeCore.resolveAll(folder, T, null, { approx: approxCfg() });
  MODEL.src = { folder, T, hull: null };
  setModel(R, folder, T, null, { dir: '(내장 샘플 · Source/Scheme 13개)', tsrc: `GenTab 내장 (PROJ ${SAMPLE.tables.proj})` });
  DS.recs = SAMPLE.files.map(f => { const p = PAN.find(q => q.file === f.name); return { path: f.name, kind: 'scheme', st: p ? p.status : 'need', info: p ? (p.status === 'ok' ? `${p.name} · 생성 가능` : `${p.name} · ${p.why}`) : '' }; });
  DS.dir = '(내장 샘플)';
}
function hullItem() {
  const mb = MB(); for (const t of HULL.tris) { const a = L(t[0]), b = L(t[1]), c = L(t[2]), n = unit(cross(sub(b, a), sub(c, a))); if (!isFinite(n[0])) continue; tri(mb, a, b, c, n); }
  return { id: '__hull', panel: '__hull', kind: 'hull', obj: null, mb, col: 0xc9b27c, alpha: 0.35, opt: 'hull', on: true };
}
function toggleHull() {
  if (!HULL || !HULL.ok) { prompt('선체 IGES가 없습니다 — Scheme 폴더에 *.igs를 같이 넣고 다시 여세요'); return; }
  S.hullOn = !S.hullOn;
  if (S.hullOn) { if (!S.meshes.some(m => m.kind === 'hull')) { const h = hullItem(); if (GLOK) h.g = upload(h.mb); S.meshes.push(h); } fitView(S.meshes.filter(m => m.kind === 'hull' || (m.on && !m.ghost))); }
  prompt(MODEL.hullNote || '선체 곡면 표시'); render(); renderTools();
}

/* dialog */
function openSchemeDir() { $('#dlg').hidden = true; $('#sdlg').hidden = false; sRender(); prompt('「폴더 선택…」으로 scheme(*.sch)이 있는 Directory를 고르세요. 같은 폴더의 선체 IGES(*.igs)와 GenTab FR·LP(*.xlsx)도 함께 읽습니다'); }
function sPick() {
  if (DS.busy) return;
  if (window.showDirectoryPicker && window.self === window.top)
    window.showDirectoryPicker({ id: 'hwo-scheme', mode: 'read' }).then(h => sFromHandle(h)).catch(e => { if (e && e.name !== 'AbortError') $('#schDir').click(); });
  else $('#schDir').click();
}
async function sFromHandle(h) {
  const out = []; async function walk(dh, path) { for await (const [name, e] of dh.entries()) { if (e.kind === 'file') out.push({ file: await e.getFile(), rel: path + name }); else await walk(e, path + name + '/'); } }
  try { await walk(h, h.name + '/'); } catch (e) { sStatus('폴더를 읽지 못했습니다: ' + e.message, true); return; }
  sLoad(out, h.name);
}
$('#schDir').onchange = e => { const fs = [...e.target.files]; if (fs.length) sLoad(fs.map(f => ({ file: f, rel: f.webkitRelativePath || f.name })), (fs[0].webkitRelativePath || '').split('/')[0]); e.target.value = ''; };
['#sdlg', '#vpwrap'].forEach(sel => { const el = $(sel);
  el.addEventListener('dragover', e => { if ([...e.dataTransfer.types].includes('Files')) { e.preventDefault(); $('#sdrop').classList.add('on'); } });
  el.addEventListener('dragleave', () => $('#sdrop').classList.remove('on'));
  el.addEventListener('drop', async e => { e.preventDefault(); $('#sdrop').classList.remove('on'); if (DS.busy) return; $('#sdlg').hidden = false;
    const out = [], ents = [...e.dataTransfer.items].map(i => i.webkitGetAsEntry && i.webkitGetAsEntry()).filter(Boolean);
    const read = (en, path) => new Promise(res => { if (en.isFile) en.file(f => { out.push({ file: f, rel: path + f.name }); res(); }, () => res());
      else if (en.isDirectory) { const rd = en.createReader(), all = []; const next = () => rd.readEntries(es => { if (!es.length) Promise.all(all.map(x => read(x, path + en.name + '/'))).then(res); else { all.push(...es); next(); } }, () => res()); next(); } else res(); });
    await Promise.all(ents.map(en => read(en, ''))); sLoad(out, ents.length === 1 && ents[0].isDirectory ? ents[0].name : '(끌어다 놓은 파일)', !(ents.length === 1 && ents[0].isDirectory)); }); });
function sStatus(t, bad) { const s = $('#sstat'); s.innerHTML = t; s.className = bad ? 'res-bad' : ''; prompt(t.replace(/<br>/g, ' · ').replace(/<[^>]+>/g, '')); }
const dec = buf => { try { return new TextDecoder('utf-8', { fatal: true }).decode(buf); } catch (e) { return new TextDecoder('latin1').decode(buf); } };
async function sLoad(list, dirName, flat) {
  const job = ++DS.job, sub = $('#sSub').checked; DS.busy = true; DS.dir = dirName || '(선택한 폴더)'; DS.recs = []; $('#sdir').textContent = DS.dir; $('#sOK').disabled = true;
  const sch = [], frRows = [], lpRows = []; let hull = null, tnames = [];
  sStatus(`${list.length}개 파일 읽는 중…`);
  for (const f of list) {
    if (job !== DS.job) return;
    const parts = f.rel.split('/'), name = parts[parts.length - 1], depth = flat ? 0 : parts.length - 2, path = (flat ? parts : parts.slice(1)).join('/') || name;
    const rec = { path, kind: '', st: '', info: '' }; DS.recs.push(rec);
    if (!sub && depth > 0) { rec.st = 'skip'; rec.info = '하위 폴더 (옵션 꺼짐)'; continue; }
    try {
      if (/\.sch$/i.test(name)) { rec.kind = 'scheme'; sch.push({ name: path, text: dec(await f.file.arrayBuffer()), rec }); }
      else if (/\.(igs|iges)$/i.test(name)) { rec.kind = 'hull'; hull = SchemeCore.loadHull(new TextDecoder('latin1').decode(await f.file.arrayBuffer()), path); rec.st = hull.ok ? 'ok' : 'skip';
        rec.info = hull.ok ? `선체 곡면 ${hull.surfaces}면 · X ${(hull.lo[0] / 1000).toFixed(1)}~${(hull.hi[0] / 1000).toFixed(1)} m · Z ${(hull.lo[2] / 1000).toFixed(1)}~${(hull.hi[2] / 1000).toFixed(1)} m${hull.scale === 1000 ? ' (m 단위 → mm)' : ''}` : hull.why; }
      else if (/\.xlsx$/i.test(name)) { const rows = await SchemeCore.readXlsx(await f.file.arrayBuffer()), h = Object.values(rows[0] || {}).map(x => String(x).trim().toUpperCase());
        if (h.includes('X_VALUE')) { frRows.push(...(frRows.length ? rows.slice(1) : rows)); rec.kind = 'table'; rec.st = 'ok'; rec.info = `FR 위치표 ${rows.length - 1}행`; tnames.push(name); }
        else if (h.includes('LOC') && h.includes('LP')) { lpRows.push(...(lpRows.length ? rows.slice(1) : rows)); rec.kind = 'table'; rec.st = 'ok'; rec.info = `LP 위치표 ${rows.length - 1}행`; tnames.push(name); }
        else { rec.st = 'skip'; rec.info = 'GenTab FR/LP 형식 아님'; } }
      else { rec.st = 'skip'; rec.info = '파일 형식 제외'; }
    } catch (e) { rec.st = 'err'; rec.info = '읽기 오류: ' + e.message; }
    if (DS.recs.length % 10 === 0) { sRender(); await new Promise(r => setTimeout(r)); }
  }
  if (!sch.length) { DS.busy = false; sRender(); sStatus(`${esc(DS.dir)}: scheme(*.sch)이 없습니다 — 기존 모델을 유지합니다`, true); return; }
  const T = (frRows.length || lpRows.length) ? SchemeCore.tablesFromRows(frRows.length ? frRows : null, lpRows.length ? lpRows : null, BUILTIN_T()) : BUILTIN_T();
  const tsrc = tnames.length ? `${tnames.join(' · ')}${T.meta.proj ? ` (PROJ ${T.meta.proj})` : ''}` + (!frRows.length || !lpRows.length ? ' + 내장 표 보충' : '') : `GenTab 내장 (PROJ ${SAMPLE.tables.proj}) — 폴더에 위치표 없음`;
  if (!T.meta.proj) T.meta.proj = SAMPLE.tables.proj;
  const folder = SchemeCore.readFolder(sch.map(s => ({ name: s.name, text: s.text }))), R = SchemeCore.resolveAll(folder, T, hull && hull.ok ? hull : null, { approx: approxCfg() });
  MODEL.src = { folder, T, hull: hull && hull.ok ? hull : null };
  for (const s of sch) { const p = [...R.panels].find(q => q.file === s.name); s.rec.st = p ? p.status : 'skip'; s.rec.info = p ? (p.status === 'ok' ? `${p.name} · 생성 가능${p.assume.length ? ' (가정 포함)' : ''}` : `${p.name} · ${(Array.isArray(p.why) ? p.why : [p.why]).filter((m, i, a) => a.indexOf(m) === i).slice(0, 3).join(' · ')}${p.why.length > 3 ? ' …' : ''}`) : 'PAN 문장 없음'; }
  setModel(R, folder, T, hull && hull.ok ? hull : null, { dir: DS.dir, tsrc });
  DS.busy = false; $('#sOK').disabled = false; sRender();
  const nOk = PAN.filter(p => p.status === 'ok').length, nNeed = PAN.filter(p => p.status === 'need').length;
  sStatus(`<b>${esc(DS.dir)}</b> — scheme ${sch.length}개 · 생성 가능 ${nOk} · 자료 필요 ${nNeed}${MODEL.hullNote ? '<br><span class="res-warn">' + esc(MODEL.hullNote) + '</span>' : ''}<br>OK를 누르면 생성 창이 열립니다`);
}
function sRender() {
  const ord = r => ({ scheme: 0, table: 1, hull: 2 }[r.kind] ?? 3); DS.recs.sort((a, b) => ord(a) - ord(b) || a.path.localeCompare(b.path));
  const R = DS.recs, n = k => R.filter(r => r.kind === k).length;
  $('#ssum').innerHTML = `<div><span class="dim">scheme</span><b>${n('scheme')}</b></div><div><span class="dim">생성 가능</span><b>${R.filter(r => r.kind === 'scheme' && r.st === 'ok').length}</b></div><div><span class="dim">선체·위치표</span><b>${n('hull') + n('table')}</b></div>`;
  $('#sdir').textContent = DS.dir;
  $('#slist').innerHTML = R.length ? '<table class="rep"><tr><th>파일</th><th>결과</th></tr>' + R.map(r => `<tr${r.st === 'ok' ? '' : ' class="dimrow"'}><td class="mono" title="${esc(r.path)}">${esc(r.path)}</td><td>${r.st === 'ok' ? '<span class="res-ok">●</span> ' : r.st === 'need' ? '<span class="res-warn">●</span> ' : r.st === 'err' ? '<span class="res-bad">●</span> ' : ''}${esc(r.info)}</td></tr>`).join('') + '</table>' : '';
}
$('#sPick').onclick = sPick;
$('#sSample').onclick = () => { DS.job++; DS.busy = false; loadSample(); sRender(); $('#sdir').textContent = DS.dir; sStatus('내장 샘플(Source/Scheme 13개 + GenTab 5485)로 되돌렸습니다'); };
$('#sOK').onclick = () => { if (DS.busy) return; $('#sdlg').hidden = true; openDlg(); };
$('#sCancel').onclick = $('#sdlgX').onclick = () => { $('#sdlg').hidden = true; prompt('명령 취소'); };
makeDrag($('#sdlg'), $('#sdlgH'));
ICON.hull = '<path d="M1 6h14l-2 6H3z" fill="none" stroke="currentColor"/><path d="M4 6V3h5v3" fill="none" stroke="currentColor"/>';


/* ---------------- v03: 근사 모드 (선체 Offset · 빠진 패널 이름 규칙) ---------------- */
const APPROX = { on: true, ttDeg: 10, ttY0: 11040, rows: null };
function defaultRows(T) {     // calibrated so that every 222-000 bottom longitudinal / plate lies on the flat bottom (FR67 10,700 → FR71 16,250) [E]
  const x67 = T.fr(67), x71 = T.fr(71), yf = x => Math.round(10700 + (x - x67) * (16250 - 10700) / (x71 - x67));
  return [66, 67, 68, 69, 70, 71, 72].filter(f => { try { T.fr(f); return true; } catch (e) { return false; } }).map(fr => ({ fr, yf: yf(T.fr(fr)), deg: 12 }));
}
function approxCfg() { const T = (MODEL.src && MODEL.src.T) || BUILTIN_T(); if (!APPROX.rows) APPROX.rows = defaultRows(T); APPROX.on = $('#sApprox') ? $('#sApprox').checked : APPROX.on; return APPROX; }
function rerun(msg) {
  const s = MODEL.src; if (!s) return;
  const wasBuilt = S.built, R = SchemeCore.resolveAll(s.folder, s.T, s.hull, { approx: approxCfg() });
  setModel(R, s.folder, s.T, s.hull, {}); MODEL.src = s; fillDialog();
  if (wasBuilt) { readOpts(); build(false); }
  prompt(msg || `다시 해석 — 생성 ${PAN.filter(p => p.status === 'ok').length} · 근사 포함 ${PAN.filter(p => p.status === 'ok' && p.approx && p.approx.length).length} · 자료 필요 ${PAN.filter(p => p.status === 'need').length}`);
}
function openApprox() {
  approxCfg(); $('#sdlg').hidden = true; $('#dlg').hidden = true; $('#adlg').hidden = false; aFill();
  prompt('근사 선체: 프레임별 평저 반폭(Y)과 그 바깥 바닥 상승각을 고친 뒤 Apply — 선도/Offset 값이 있으면 그대로 넣으세요');
}
function aFill() {
  $('#aOn').checked = APPROX.on;
  $('#arows').innerHTML = APPROX.rows.map((r, k) => `<tr><td class="nm">FR${r.fr}</td><td class="dim">${Math.round(MODEL.src.T.fr(r.fr)).toLocaleString()}</td><td><input data-k="${k}" data-f="yf" type="number" step="10" value="${r.yf}"></td><td><input data-k="${k}" data-f="deg" type="number" step="0.5" value="${r.deg}"></td></tr>`).join('');
  $('#aTT').value = APPROX.ttDeg; $('#aTY').value = APPROX.ttY0; aPreview();
}
function aRead() {
  document.querySelectorAll('#arows input').forEach(i => { APPROX.rows[+i.dataset.k][i.dataset.f] = +i.value; });
  APPROX.ttDeg = +$('#aTT').value; APPROX.ttY0 = +$('#aTY').value; APPROX.on = $('#aOn').checked; if ($('#sApprox')) $('#sApprox').checked = APPROX.on;
}
function aPreview() {   // small section sketch of the approximate hull at FR69 + the assumed outer tank top
  const c = $('#apv'), g = c.getContext('2d'), W = c.width, H = c.height; g.clearRect(0, 0, W, H);
  const T = MODEL.src.T, H0 = SchemeCore.approxHull(T, APPROX), sx = W / 24000, sy = H / 6000, X = y => 10 + y * sx, Y = z => H - 12 - z * sy;
  g.strokeStyle = '#c9d1dc'; g.lineWidth = 1; for (let y = 0; y <= 22000; y += 2000) { g.beginPath(); g.moveTo(X(y), 0); g.lineTo(X(y), H); g.stroke(); }
  const fr = [67, 69, 71].filter(f => { try { T.fr(f); return true; } catch (e) { return false; } }), cols = ['#9a7b2f', '#c29a34', '#e0b955'];
  fr.forEach((f, k) => { const x = T.fr(f); g.strokeStyle = cols[k]; g.lineWidth = 2; g.beginPath(); for (let y = 0; y <= 22000; y += 250) { const z = H0.z(x, y); y ? g.lineTo(X(y), Y(z)) : g.moveTo(X(y), Y(z)); } g.stroke(); g.fillStyle = cols[k]; g.fillText('FR' + f, X(22000) - 34, Y(H0.z(x, 22000)) - 4 > 10 ? Y(H0.z(x, 22000)) - 4 : 10 + k * 11); });
  g.strokeStyle = '#5f7fa6'; g.setLineDash([5, 3]); g.beginPath(); g.moveTo(X(0), Y(3000)); g.lineTo(X(APPROX.ttY0), Y(3000)); g.lineTo(X(22000), Y(3000 + Math.tan(APPROX.ttDeg * Math.PI / 180) * (22000 - APPROX.ttY0))); g.stroke(); g.setLineDash([]);
  g.fillStyle = '#5f7fa6'; g.fillText('Tank top (TT1A Z3000 · TT1B 경사)', X(600), Y(3000) - 6); g.fillStyle = '#6b7684'; g.fillText('Y 0', 6, H - 2); g.fillText('22,000', X(22000) - 34, H - 2);
}
$('#arows').addEventListener('input', () => { aRead(); aPreview(); });
['#aTT', '#aTY'].forEach(s => $(s).addEventListener('input', () => { aRead(); aPreview(); }));
$('#aDefault').onclick = () => { APPROX.rows = defaultRows(MODEL.src.T); APPROX.ttDeg = 10; APPROX.ttY0 = 11040; aFill(); };
$('#aApply').onclick = () => { aRead(); rerun(); };
$('#aOK').onclick = () => { aRead(); $('#adlg').hidden = true; rerun(); };
$('#aCancel').onclick = $('#adlgX').onclick = () => { $('#adlg').hidden = true; prompt('명령 취소'); };
makeDrag($('#adlg'), $('#adlgH'));
$('#sApprox').onchange = () => { APPROX.on = $('#sApprox').checked; rerun(APPROX.on ? '근사 모드 켬 — 다시 해석했습니다' : '근사 모드 끔 — scheme·위치표·IGES로 확정되는 것만 생성'); sRefreshList(); };
function sRefreshList() { for (const r of DS.recs) if (r.kind === 'scheme') { const p = PAN.find(q => q.file === r.path); if (p) { r.st = p.status; r.info = p.status === 'ok' ? `${p.name} · 생성 가능${p.approx && p.approx.length ? ' (근사)' : ''}${p.assume.length ? ' (가정 포함)' : ''}` : `${p.name} · ${(p.whyAll || [p.why]).slice(0, 3).join(' · ')}`; } } sRender(); }
ICON.ahull = '<path d="M1 4h4l3 6h7" fill="none" stroke="currentColor"/><path d="M1 13h14" stroke="currentColor" stroke-dasharray="2 2"/>';
// approximate hull surface for display (FR range of the rows, |Y| ≤ 25 m, Z ≤ 6 m)
function ahullItem() {
  const T = MODEL.src.T, H0 = SchemeCore.approxHull(T, APPROX), xs = APPROX.rows.map(r => T.fr(r.fr)), mb = MB(), ny = 40;
  for (let i = 0; i + 1 < xs.length; i++) for (let k = 0; k < ny; k++) {
    const y0 = -25000 + 50000 * k / ny, y1 = -25000 + 50000 * (k + 1) / ny, P = (x, y) => L([x, y, Math.min(H0.z(x, y), 6000)]);
    const a = P(xs[i], y0), b = P(xs[i + 1], y0), c = P(xs[i + 1], y1), d = P(xs[i], y1), n = unit(cross(sub(b, a), sub(d, a)));
    if (isFinite(n[0])) quad(mb, a, b, c, d, n);
  }
  return { id: '__ahull', panel: '__ahull', kind: 'ahull', obj: null, mb, col: COL.ahull, alpha: 0.28, opt: 'hull', on: true };
}
