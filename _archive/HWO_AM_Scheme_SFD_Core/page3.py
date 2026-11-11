import json, sys, os
css=open('style.css',encoding='utf-8').read(); body=open('body.html',encoding='utf-8').read()
files=[{'name':f,'text':open('sch/'+f,encoding='latin-1').read()} for f in sorted(os.listdir('sch'))]
T=json.load(open('tables.json'))
SAMPLE=json.dumps({'files':files,'tables':T},ensure_ascii=False)
core=open('scheme_core.js',encoding='utf-8').read(); app=open('app2.js',encoding='utf-8').read(); dj=open('app_dir.js',encoding='utf-8').read()
body=body.replace('<span class="chip">데모 · Scheme Directory → 좌표 해석 → SFD 생성</span>','<span class="chip">데모 · Scheme Directory → 좌표 해석(근사 포함) → SFD 생성</span>')
html=f'''<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>HWO AM Hull Scheme → CATIA SFD 데모 v03 (근사)</title>
<style>{css}</style>
</head>
{body}<script>
const SAMPLE = {SAMPLE};
</script>
<script>
{core}
</script>
<script>
{app}
{dj}
/* start */
loadSample(); renderTools(); openSchemeDir(); render();
</script>
</body>
</html>
'''
open(sys.argv[1],'w',encoding='utf-8').write(html); print(len(html))
