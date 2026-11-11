import json, sys, os
css = open('v01.css', encoding='utf-8').read() + '''
#sdlg{left:12px;right:auto;width:470px}
#sdlg[hidden],#dlg[hidden]{display:none}
#sdlg .row{display:flex;gap:6px;align-items:center;margin:2px 0 6px}
#sdlg .path{flex:1;min-width:0;padding:4px 6px;border:1px solid #b9c5d4;border-radius:3px;background:#fff;font-family:ui-monospace,Consolas,monospace;font-size:12px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#slist{max-height:250px;overflow:auto;border:1px solid #d3dbe5;border-radius:3px;margin-top:6px}
#slist td.mono{max-width:170px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#slist tr.dimrow td{color:#6f7c8b}
#sstat{font-size:12px;margin-top:4px;line-height:1.45}
#sdrop{display:none;position:absolute;inset:0;border:2px dashed #0b6bcb;background:rgba(11,107,203,.08);border-radius:4px;pointer-events:none;align-items:center;justify-content:center;font-weight:600;color:#0b6bcb}
#sdrop.on{display:flex}
'''
files = [{'name': f, 'text': open('sch/' + f, encoding='latin-1').read()} for f in sorted(os.listdir('sch'))]
T = json.load(open('tables.json'))
SAMPLE = json.dumps({'files': files, 'tables': T}, ensure_ascii=False)
core = open('scheme_core.js', encoding='utf-8').read(); app = open('app2.js', encoding='utf-8').read(); dirjs = open('app_dir.js', encoding='utf-8').read()
html = f'''<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>HWO AM Hull Scheme → CATIA SFD 데모 v02</title>
<style>{css}</style>
</head>
<body>
<header>
  <span class="brand">3DEXPERIENCE · CATIA</span>
  <span class="app">Structure Functional Design — HWO AM Hull Scheme(.sch) → SFD</span>
  <span class="spacer"></span>
  <span class="chip">데모 · Scheme Directory → 좌표 해석 → SFD 생성</span>
  <button type="button" class="btn" id="reset" style="background:#36424f;color:#fff;border-color:#4b5866">처음부터</button>
</header>
<main>
  <aside class="side left"><h2>Spec Tree</h2><div id="tree" role="tree"></div></aside>
  <section id="vpwrap" aria-label="3D viewport">
    <canvas id="vp"></canvas>
    <div id="labels"></div>
    <div id="hint">Scheme 열기 (Directory) → OK → Apply로 SFD 모델을 만듭니다</div>
    <canvas id="triad" width="192" height="192" aria-hidden="true"></canvas>
    <div class="legend"><span><i style="background:#9db8d6"></i>Plate</span><span><i style="background:#c2185b"></i>Seam</span><span><i style="background:#5f7fa6"></i>T 보강재</span><span><i style="background:#4f9a7a"></i>FB 보강재</span><span><i style="background:#8e7cc3"></i>Flange</span><span><i style="background:#2b3440"></i>Opening</span><span><i style="background:#6b7a8c"></i>가정</span><span><i style="background:#c9b27c"></i>선체</span><span><i style="background:#f08c1a"></i>선택</span></div>
    <div id="err"></div>
    <div class="dlg" id="sdlg" role="dialog" aria-labelledby="sdlgT" hidden>
      <div class="ttl" id="sdlgH"><span id="sdlgT">Scheme 열기 — Directory 선택</span><button type="button" id="sdlgX" aria-label="닫기">×</button></div>
      <div class="bd" style="position:relative">
        <div class="fld" style="margin-bottom:0"><span>Directory</span></div>
        <div class="row"><span class="path" id="sdir">(내장 샘플)</span><button type="button" class="btn" id="sPick">폴더 선택…</button></div>
        <div class="opt">
          <label><input type="checkbox" id="sSub" checked> 하위 폴더 포함</label>
          <label><input type="checkbox" checked disabled> Scheme *.sch — 패널 (PAN · BOU · PLA · SEA · STI · FLA · HOL)</label>
          <label><input type="checkbox" checked disabled> 선체 곡면 *.igs · *.iges (NURBS) — SUR='DMHULL' 경계용</label>
          <label><input type="checkbox" checked disabled> 위치표 GenTab FR · LP *.xlsx (없으면 내장 5485)</label>
        </div>
        <div class="sum" id="ssum"></div>
        <div id="sstat"></div>
        <div id="slist"></div>
        <div id="sdrop">여기에 폴더를 놓으세요</div>
      </div>
      <div class="ft"><button type="button" class="btn" id="sSample" style="margin-right:auto">내장 샘플</button><button type="button" class="btn primary" id="sOK">OK</button><button type="button" class="btn" id="sCancel">Cancel</button></div>
    </div>
    <div class="dlg" id="dlg" role="dialog" aria-labelledby="dlgT" hidden>
      <div class="ttl" id="dlgH"><span id="dlgT">Scheme → SFD</span><button type="button" id="dlgX" aria-label="닫기">×</button></div>
      <div class="bd">
        <div class="fld"><span>Scheme</span><code id="dSrc"></code></div>
        <div class="fld"><span>위치표</span><code id="dTab"></code></div>
        <div class="fld"><span>선체</span><code id="dHull"></code></div>
        <div class="grp">패널</div>
        <div id="plist"></div>
        <div class="grp">생성 항목</div>
        <div class="opt">
          <label><input type="checkbox" checked disabled> Panel · Plate · Seam (경계 = 평면·패널·곡선·선체)</label>
          <label><input type="checkbox" id="oSti" checked> Stiffener → Section 카탈로그 (FB / T Built-up)</label>
          <label><input type="checkbox" id="oFla" checked> Flange (Face plate)</label>
          <label><input type="checkbox" id="oHol" checked> Opening (HOT · HE, HE 위치 근사)</label>
          <label><input type="checkbox" id="oGhost" checked> 가정 참조 형상 (빠진 패널 = 반대 현 대칭)</label>
        </div>
      </div>
      <div class="ft"><button type="button" class="btn primary" id="bOK">OK</button><button type="button" class="btn" id="bCancel">Cancel</button><button type="button" class="btn" id="bApply">Apply</button></div>
    </div>
  </section>
  <aside class="side right"><div class="rhead"><h2 id="rtitle">결과</h2></div><div id="result"></div></aside>
</main>
<div id="actionbar">
  <div class="tabs" role="tablist" id="tabs"></div>
  <div class="tools" id="tools"></div>
</div>
<footer><span class="prompt" id="prompt"></span><span class="sep">|</span><span id="selinfo">선택 없음</span><span class="sep">|</span><span>단위 mm · 선박 좌표 (X 선수, Y 좌현, Z 상방)</span></footer>
<input type="file" id="schDir" webkitdirectory directory multiple hidden>
<script>
const SAMPLE = {SAMPLE};
</script>
<script>
{core}
</script>
<script>
{app}
{dirjs}
/* start */
loadSample(); renderTools(); openSchemeDir(); render();
</script>
</body>
</html>
'''
open(sys.argv[1], 'w', encoding='utf-8').write(html); print(len(html))
