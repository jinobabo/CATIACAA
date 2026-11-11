import json, sys
css = open('base.css', encoding='utf-8').read()
css += '''
#dlg{width:400px}
#plist{display:grid;gap:2px;max-height:250px;overflow:auto;border:1px solid #d3dbe5;border-radius:3px;padding:4px 6px;font-size:12px}
#plist label{align-items:flex-start}#plist label.dim{color:#7a8796}
#plist .dim{font-size:11px}
.dlg .grp{font-weight:600;color:var(--muted);font-size:11.5px;margin-top:4px}
'''
G = open('geo.json', encoding='utf-8').read()
js = open('app.js', encoding='utf-8').read()
html = f'''<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>HWO AM Hull Scheme → CATIA SFD 데모 v01</title>
<style>{css}</style>
</head>
<body>
<header>
  <span class="brand">3DEXPERIENCE · CATIA</span>
  <span class="app">Structure Functional Design — HWO AM Hull Scheme(.sch) → SFD · Block DM222</span>
  <span class="spacer"></span>
  <span class="chip">데모 · 좌표는 FR/LP GenTab(5485)로 해석</span>
  <button type="button" class="btn" id="reset" style="background:#36424f;color:#fff;border-color:#4b5866">처음부터</button>
</header>
<main>
  <aside class="side left"><h2>Spec Tree</h2><div id="tree" role="tree"></div></aside>
  <section id="vpwrap" aria-label="3D viewport">
    <canvas id="vp"></canvas>
    <div id="labels"></div>
    <div id="hint">Scheme 열기 → Apply로 SFD 모델을 만듭니다</div>
    <canvas id="triad" width="192" height="192" aria-hidden="true"></canvas>
    <div class="legend"><span><i style="background:#9db8d6"></i>Plate</span><span><i style="background:#c2185b"></i>Seam</span><span><i style="background:#5f7fa6"></i>T 보강재</span><span><i style="background:#6f9a8a"></i>FB 보강재</span><span><i style="background:#8e7cc3"></i>Flange</span><span><i style="background:#2b3440"></i>Opening</span><span><i style="background:#b9c2cc"></i>가정</span><span><i style="background:#f08c1a"></i>선택</span></div>
    <div id="err"></div>
    <div class="dlg" id="dlg" role="dialog" aria-labelledby="dlgT">
      <div class="ttl" id="dlgH"><span id="dlgT">Scheme → SFD</span><button type="button" id="dlgX" aria-label="닫기">×</button></div>
      <div class="bd">
        <div class="fld"><span>Scheme</span><code title="Source/Scheme">Source/Scheme · *.sch 13개</code></div>
        <div class="fld"><span>위치표</span><code title="DR_02.GenTab_FR.xlsx · DR_02.GenTab_LP.xlsx">GenTab FR 148 · LP Y31 / Z29 (5485)</code></div>
        <div class="grp">패널</div>
        <div id="plist"></div>
        <div class="grp">생성 항목</div>
        <div class="opt">
          <label><input type="checkbox" checked disabled> Panel · Plate · Seam (경계 = 평면·패널·곡선)</label>
          <label><input type="checkbox" id="oSti" checked> Stiffener → Section 카탈로그 (FB / T Built-up)</label>
          <label><input type="checkbox" id="oFla" checked> Flange (Face plate)</label>
          <label><input type="checkbox" id="oHol" checked> Opening (HOT · HE, HE 위치 근사)</label>
          <label><input type="checkbox" id="oGhost" checked> 가정 참조 형상: 222-TT1A = 232-TT1A 대칭</label>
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
<script>
const G = {G};
</script>
<script>
{js}
</script>
</body>
</html>
'''
open(sys.argv[1], 'w', encoding='utf-8').write(html); print(len(html))
