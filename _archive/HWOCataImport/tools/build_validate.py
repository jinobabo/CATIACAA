"""Validate the BuildScript compiler over the whole catalogue (python tools/build_validate.py out/templates_all.json out/all.plan outdir)
  A  op values carried with the formulas == numeric Feature Plan (paragon all.plan) for every row
  B  every formula re-evaluated from PARA/ANGL/DDRADIUS (CATIA text -> number) == its carried value
  C  parametric test input: PARA*1.03 (+ANGL 7deg for ELBO/BEND) replayed through the formulas -> <outdir>/perturbed_formula.txt
     (compared with the JS evaluator in tools/build_perturb_check.js)
  D  family consistency: identical formulas/operations for every row of a category (one CATIA part + Design Table)"""
import sys, os, json, math, collections, re
sys.path.insert(0, os.path.dirname(__file__)); import paragon as P, hwo_build as B
T = json.load(open(sys.argv[1])); plan = open(sys.argv[2]).read().split('\n'); od = sys.argv[3]; os.makedirs(od, exist_ok=True)
blocks, cur = [], None
for l in plan:
    if l.startswith('COMP '): cur = [l]
    elif cur is not None:
        cur.append(l)
        if l == 'END': blocks.append(cur); cur = None
FEAT = ('CYL', 'SNOUT', 'CTORUS', 'RTORUS', 'DISH', 'SPHERE', 'BOX', 'PYR', 'EXTR', 'REV', 'SKIP')
def close(a, b):
    ta, tb = a.split(), b.split()
    if len(ta) != len(tb): return False
    for x, y in zip(ta, tb):
        if x == y: continue
        try:
            fx, fy = float(x), float(y)
            if abs(fx - fy) <= 2.5e-4 + 1e-7 * max(abs(fx), abs(fy)): continue
        except ValueError: pass
        return False
    return True
def plan_feats(bl):
    out = []
    for l in bl:
        if l.split(' ', 1)[0] not in FEAT: continue
        out.append(l)
    return out
st = collections.Counter(); ex = collections.defaultdict(list); famdiff = []
pert = open(os.path.join(od, 'perturbed_formula.txt'), 'w'); k = 0
for cat in T['cats']:
    sigs = collections.Counter()
    for row in cat['rows']:
        bl = blocks[k]; k += 1
        st['comp'] += 1
        try: res = B.compile_row(T, cat, row)
        except Exception as e:
            st['EXC'] += 1; ex['EXC'].append(f"{row['name']}: {e!r}"); continue
        mine = [B.feat_text(B.op_to_feat(o, lambda a: a.v)) for o in res['ops']]
        ref = plan_feats(bl)
        same = len(mine) == len(ref) and all(close(a, b) for a, b in zip(mine, ref))
        errs_ref = [l[6:] for l in bl if l.startswith('ERROR ')]
        same = same and errs_ref == res['errors']
        st['A_ok' if same else 'A_bad'] += 1
        if not same and len(ex['A']) < 8: ex['A'].append((row['name'], mine[:6], ref[:6], res['errors'], errs_ref))
        try:
            env = B.replay_env(res)
            okb = all(abs(env[n] - v) <= 1e-6 * max(1, abs(v)) for n, kd, v, t in res['x'].vars)
        except Exception as e:
            okb = False; ex['B'].append(f"{row['name']}: {e!r}")
        st['B_ok' if okb else 'B_bad'] += 1
        sig = tuple(l.split(' ', 4)[1] + ' ' + l.split(' ', 4)[2] + ' ' + l.split(' ', 4)[4] if l.startswith('VAR') else re.sub(r'^(AXIS P\d+ )\S+ \S+', r'\1', l)
                    for l in B.script(res)[2:] if not l.startswith(('PARAM', 'ERROR')))
        sigs[sig] += 1
        # C: perturbed replay
        texts = {int(q): v for q, v in cat['texts'].items()}
        pp = [v * 1.03 if isinstance(v, float) else v for v in row['para']]
        des = P.default_design(texts, pp, None)
        ang = des['ANGL'] + 7 if row['gtyp'] in ('ELBO', 'BEND') else None
        if ang is not None: des['ANGL'] = ang
        try:
            env = B.replay_env(res, pp, des)
            E = lambda a: a.v if B.is_c(a) else B.eval_text(a.t, env)
            lines = [B.feat_text(B.op_to_feat(o, E)) for o in res['ops']]
        except Exception as e:
            lines = [f'REPLAYFAIL {e!r}']
        pert.write(json.dumps({'cat': cat['cat'], 'row': row['name'], 'para': pp, 'angl': ang, 'struct': res['x'].struct, 'feats': lines}) + '\n')
    if len(sigs) > 1: famdiff.append((cat['file'], cat['cat'], len(cat['rows']), len(sigs)))
    st['fam'] += 1; st['fam_same' if len(sigs) <= 1 else 'fam_split'] += 1
pert.close()
print(dict(st))
for kk, v in ex.items():
    print('---', kk); [print(' ', q) for q in v[:6]]
json.dump(famdiff, open(os.path.join(od, 'family_split.json'), 'w'), indent=0)
print('families with more than one structure:', len(famdiff)); [print(' ', f) for f in famdiff[:12]]
