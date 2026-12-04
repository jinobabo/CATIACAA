# make_cases.py - parity cases: 3 presets, hand-made edge cases (NG / WARN paths) and seeded random variants
import json, random, sys
sys.path.insert(0, '.')
GK = ["bot","bilge","side","deck","ib","hop","is","top","lb","gir","str","co","web","sf"]
P = {
 'bulk': dict(type='bulk', L=283, B=45, D=24.8, T=18.1, Cb=0.85, hDB=2200, wDS=0, R=2000, hHop=4300, wHop=7000, hTop=6500, wTop=11000, hatchW=23000, hCo=1800, coCont=False, nLB=0, yLB=0, fs=850, webN=3, sB=850, sS=850, sD=850, sG=4250, sStr=0, nWeb=5),
 'tanker': dict(type='tanker', L=239, B=44, D=21, T=14.8, Cb=0.83, hDB=2300, wDS=2300, R=2600, hHop=2800, wHop=2800, hTop=0, wTop=0, hatchW=0, hCo=0, coCont=False, nLB=1, yLB=0, fs=900, webN=5, sB=900, sS=900, sD=900, sG=4500, sStr=4500, nWeb=5),
 'container': dict(type='container', L=320, B=42.8, D=24.6, T=14.5, Cb=0.65, hDB=2000, wDS=2400, R=1800, hHop=0, wHop=0, hTop=0, wTop=0, hatchW=38000, hCo=2300, coCont=True, nLB=0, yLB=0, fs=800, webN=4, sB=800, sS=800, sD=800, sG=4000, sStr=3000, nWeb=5)}
def r5(x): import math; return math.floor(x*2+0.5)/2
def autoscant(L):
    big = 'HP280x12' if L<150 else 'HP370x13' if L<220 else 'T450x12+150x20' if L<280 else 'T550x12+150x25'
    mid = 'HP240x11' if L<150 else 'HP320x13' if L<220 else 'HP430x17' if L<280 else 'T450x12+150x20'
    t = dict(bot=.040*L+7, bilge=.040*L+7, side=.032*L+6, deck=.040*L+6, ib=.032*L+8, hop=.030*L+6, **{'is':.028*L+6}, top=.028*L+6, lb=.030*L+5, gir=.022*L+7, str=.020*L+6, co=.040*L+8, web=.020*L+6)
    mat = dict(bot='AH36', bilge='AH36', deck='AH36', co='AH36')
    prof = dict(bot=big, ib=big, bilge=big, hop=big, side=mid, **{'is':mid}, lb=mid, deck=mid, top=mid, sf='T450x12+150x20' if L>=200 else 'T350x11+125x16')
    return {k: dict(t=(r5(t[k]) if k in t else None), mat=mat.get(k,'AH32'), prof=prof.get(k,'')) for k in GK}
def case(base, **kw):
    d = dict(P[base]); d.update(kw); d['sc'] = autoscant(d['L']); return d
cases = [dict(name='preset_'+k, preset=k) for k in P]
E = [('bulk_nLB2', case('bulk', nLB=2, yLB=8000)), ('bulk_noHop', case('bulk', hHop=0, wHop=0, R=1500)), ('bulk_noTop_noHatch', case('bulk', hTop=0, wTop=0, hatchW=0, hCo=0)),
     ('bulk_badR', case('bulk', R=200)), ('bulk_L80', case('bulk', L=80, B=14, D=7, T=5, hDB=1000, R=600, hHop=1500, wHop=2500, hTop=1500, wTop=3000, hatchW=7000, hCo=900, fs=600, sB=600, sS=600, sD=600, sG=2400)),
     ('tanker_nLB2', case('tanker', nLB=2, yLB=9000)), ('tanker_lowDB', case('tanker', hDB=1500)), ('tanker_narrowDS', case('tanker', wDS=900, R=3500)), ('tanker_nWeb4', case('tanker', nWeb=4, webN=4)),
     ('container_noStr', case('container', sStr=0)), ('container_weak', case('container')), ('cont_badSpacing', case('container', fs=1600)), ('cont_hatchTooWide', case('container', hatchW=42000)),
     ('tanker_hatch', case('tanker', hatchW=20000, hCo=1500)), ('bulk_coCont', case('bulk', coCont=True)), ('bulk_nWeb1', case('bulk', nWeb=1, webN=1))]
for n, d in E:
    if n == 'container_weak':
        for k in ('deck', 'bot', 'side'): d['sc'][k]['t'] = 12
    cases.append(dict(name=n, inp=d))
rnd = random.Random(20261204)
for i in range(240):
    base = rnd.choice(list(P)); d = dict(P[base])
    for k in ('L','B','D','T'): d[k] = round(d[k] * rnd.uniform(0.75, 1.25), 2)
    for k in ('hDB','wDS','R','hHop','wHop','hTop','wTop','hatchW','hCo','yLB','sG','sStr'):
        if d[k]: d[k] = round(d[k] * rnd.uniform(0.6, 1.4) / 50) * 50
    for k in ('fs','sB','sS','sD'): d[k] = rnd.choice([600, 650, 700, 750, 800, 850, 900, 950])
    d['webN'] = rnd.randint(2, 6); d['nWeb'] = rnd.randint(1, 7); d['Cb'] = round(rnd.uniform(0.55, 0.9), 3)
    if base != 'bulk' and rnd.random() < 0.3: d['nLB'] = 2; d['yLB'] = round(d['B'] * 1000 * rnd.uniform(0.1, 0.3) / 50) * 50
    if rnd.random() < 0.2: d['coCont'] = not d['coCont']
    d['sc'] = autoscant(d['L'])
    if rnd.random() < 0.5:
        for k in GK:
            if d['sc'][k]['t'] is not None: d['sc'][k]['t'] += rnd.choice([-2, -1, 0, 0, 1, 3])
            d['sc'][k]['mat'] = rnd.choice(['MS', 'AH32', 'AH36', 'AH40', 'EH47'])
    cases.append(dict(name='rnd%03d_%s' % (i, base), inp=d))
json.dump(cases, open('cases.json', 'w'))
with open('cases.txt', 'w') as f:
    for c in cases:
        f.write('### %s\n' % c['name'])
        if 'preset' in c: f.write('preset=%s\n' % c['preset']); continue
        d = c['inp']
        for k in ['type','L','B','D','T','Cb','hDB','wDS','R','hHop','wHop','hTop','wTop','hatchW','hCo','coCont','nLB','yLB','fs','webN','sB','sS','sD','sG','sStr','nWeb']:
            v = d[k]; f.write('%s=%s\n' % (k, (1 if v else 0) if isinstance(v, bool) else (v if isinstance(v, str) else repr(v))))
        for k in GK:
            s = d['sc'][k]; f.write('sc.%s=%s;%s;%s\n' % (k, -1 if s['t'] is None else repr(s['t']), s['mat'], s['prof']))
print(len(cases), 'cases')
