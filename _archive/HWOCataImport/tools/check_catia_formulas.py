"""Self-check: every CATIA formula text, evaluated with the first Design Table row of its category,
must give the same value as the DATAL expression AST (translation keeps the meaning)."""
import sys, os, re, json, math, collections
sys.path.insert(0, os.path.dirname(__file__)); import paragon as P
T = json.load(open(sys.argv[1]))
DEG = math.pi / 180
def to_py(t):
    t = re.sub(r'(?<![\w.])(\d+(?:\.\d+)?(?:e[-+]?\d+)?)(mm|deg)\b', lambda m: m.group(1) + ('*DEG' if m.group(2) == 'deg' else ''), t)
    t = t.replace('* 1mm', '').replace('1deg', 'DEG').replace('<>', '!=')
    t = re.sub(r'\bif (.+?) then (.+?) else (.+?)\)', r'((\2) if (\1) else (\3)))', t)
    return t
stat = collections.Counter(); bad = []
for cat in T['cats']:
    if not cat['rows']: continue
    r0 = cat['rows'][0]; dt = T['sets'].get(r0['dt']); rp = {k: v['t'] for k, v in (dt or {}).get('rpro', {}).items()}
    des = P.default_design({int(k): v for k, v in cat['texts'].items()}, r0['para'], None)
    ctx = P.Ctx(r0['para'], des, rp)
    env = {'sin': math.sin, 'cos': math.cos, 'tan': math.tan, 'asin': math.asin, 'acos': math.acos, 'atan': math.atan, 'sqrt': math.sqrt, 'abs': abs,
           'int': int, 'round': round, 'max': max, 'min': min, 'atan2': math.atan2, 'DEG': DEG, 'ANGL': des['ANGL'], 'DDRADIUS': des['RADI'], 'DDHEIGHT': 0.0, 'true': True, 'false': False}
    for i, v in enumerate(r0['para'], 1): env[f'PARA{i}'] = v
    for i in range(1, 10): env[f'IPAR{i}'] = 0.0; env[f'DESP{i}'] = 0.0
    def walk(n):
        for k, v in n['a'].items():
            if isinstance(v, dict) and 'e' in v and k != 'NUMB':
                try: ref = P.ev(v['e'], ctx)
                except Exception: stat['datal-error'] += 1; continue
                txt, fl = P.formula_of(v, rp, k == 'PANG')
                try:
                    got = eval(to_py(txt), {'__builtins__': {}}, env)
                    if k == 'PANG': got = got / DEG
                    if isinstance(ref, bool): ref = float(ref)
                    if isinstance(ref, str): stat['string'] += 1; continue
                    if abs(got - ref) <= 1e-9 * max(1, abs(ref)): stat['same'] += 1
                    else: stat['DIFF'] += 1; bad.append((v['t'], txt, ref, got))
                except Exception as e:
                    stat['eval-fail'] += 1; bad.append((v['t'], txt, str(e), ''))
        for kid in n.get('k', []): walk(kid)
    for key in ('pt', 'gm'):
        S = T['sets'].get(r0[key])
        if S:
            for n in S['k']: walk(n)
print(dict(stat))
for b in bad[:10]: print(b)
