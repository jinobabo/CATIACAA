#!/usr/bin/env python3
"""Compare the planner output (original rise rule, RMODE=1) with the AVEVA ATT of 152UM-FTIL301-P-11A.
usage: stair_parity.py <stair.att> <plan.csv> <report.csv>"""
import re, sys, math, csv
att, plan, out = sys.argv[1:4]
txt = open(att, encoding='utf-8-sig', errors='replace').read()
blocks = re.split(r'\n\s*NEW ', txt)
num = lambda s: [float(x) for x in re.findall(r'-?\d+(?:\.\d+)?', s or '')]
def xyz(s):
    r = {}
    for k, v in re.findall(r'([XYZ])\s*(-?\d+(?:\.\d+)?)mm', s or ''): r[k] = float(v)
    return (r.get('X', 0.0), r.get('Y', 0.0), r.get('Z', 0.0))
rows = []
for b in blocks:
    name = b.split('\n', 1)[0].strip()
    d = dict((m.group(1), m.group(2).strip()) for m in re.finditer(r'^\s*([A-Z:][A-Z0-9:]*):=\s*(.*)$', b, re.M))
    rows.append((name, d))
sctn = [(n, xyz(d['POSS']), xyz(d['POSE']), d.get('SPRE', '')) for n, d in rows if d.get('TYPE') == 'SCTN']
# GENSEC spine (top rail): global = POS + (|a| along +X, -b along Z)
gens = []
cur = None
for n, d in rows:
    if d.get('TYPE') == 'GENSEC': cur = {'n': n, 'pos': xyz(d.get('POS')), 'pts': []}; gens.append(cur)
    elif d.get('TYPE') in ('POINSP', 'CURVE') and cur is not None:
        a, b_, _ = xyz(d.get('POS')); P = cur['pos']; cur['pts'].append((d['TYPE'], (P[0] + abs(a), P[1], P[2] - b_)))
pans = []; curp = None
for n, d in rows:
    if d.get('TYPE') == 'PANE': curp = {'n': n, 'spre': d.get('SPRE'), 'pos': xyz(d.get('POS')), 'ori': d.get('ORI'), 'v': []}; pans.append(curp)
    elif d.get('TYPE') == 'PAVE' and curp is not None: curp['v'].append(xyz(d.get('POS')))

P_members, P_plates = [], []
for r in csv.reader(open(plan)):
    if not r or r[0].startswith('#') or r[0] == 'kind': continue
    if r[0] == 'M': P_members.append((r[1], r[2], (float(r[6]), float(r[7]), float(r[8])), (float(r[9]), float(r[10]), float(r[11]))))
    else: P_plates.append((r[1], r[2], [tuple(map(float, q.split())) for q in r[6].split('|')]))

dist = lambda a, b: math.dist(a, b)
rep = []
def best(a1, a2, cands):
    bb = None
    for c in cands:
        e = max(dist(a1, c[1]), dist(a2, c[2])); e2 = max(dist(a1, c[2]), dist(a2, c[1]))
        e = min(e, e2)
        if bb is None or e < bb[0]: bb = (e, c)
    return bb
# 1) straight members vs SCTN
for mid, role, a, b in P_members:
    if role.startswith('RAIL_TOP'): continue
    e, c = best(a, b, sctn)
    rep.append(('member', mid, role, re.sub(r' of STRUCTURE.*', '', c[0]), c[3], round(e, 3)))
# 2) top rail vs GENSEC spine points (POINSP1, CURVE1, CURVE2, CURVE3, POINSP4)
for g in gens:
    keypts = [g['pts'][i][1] for i in (0, 1, 3, 5, 6)]
    side = 'L' if g['pos'][1] < 6300 else 'R'
    mine = [m for m in P_members if m[1] == 'RAIL_TOP' and m[0].endswith('RAIL_' + side + '1') or m[0].endswith('RAIL_' + side + '2') or m[0].endswith('RAIL_' + side + '3') or m[0].endswith('RAIL_' + side + '4')]
    mine = [m for m in mine if '_RAIL_' + side in m[0]]
    mine.sort(key=lambda m: m[0])
    chain = [mine[0][2]] + [m[3] for m in mine]
    for i, (k, q) in enumerate(zip(['start', 'leg top (CURVE1)', 'kink (CURVE2)', 'top (CURVE3)', 'end (POINSP4)'], keypts)):
        rep.append(('rail_point', f'RAIL_{side} {k}', 'RAIL_TOP', re.sub(r' of STRUCTURE.*', '', g['n']), 'ERW-SPP-20A', round(dist(chain[i], q), 3)))
# 3) plates: compare by bounding box against ATT panels of same thickness (bbox from POS + verts, orientation-free -> compare centroid in plane)
def bbox(pts):
    return [min(p[i] for p in pts) for i in range(3)] + [max(p[i] for p in pts) for i in range(3)]
# ATT panel corner points in global: needs ORI; use known mappings for the panel families
AX = {'X': (1, 0, 0), 'Y': (0, 1, 0), 'Z': (0, 0, 1)}
def axis(t):
    t = t.strip(); sg = -1 if t.startswith('-') else 1; v = AX[t.lstrip('-')]; return tuple(sg * c for c in v)
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def att_corners(pn):
    m = re.match(r'Y is (-?[XYZ]) and Z is (-?[XYZ])$', pn['ori'] or '')
    if not m: return None                       # inclined panels (cleats, kick plates) are not planned
    ey, ez = axis(m.group(1)), axis(m.group(2)); ex = cross(ey, ez); P = pn['pos']
    return [tuple(P[i] + u * ex[i] + v * ey[i] for i in range(3)) for (u, v, _) in pn['v']]
cands = []
for pn in pans:
    c = att_corners(pn)
    if c: cands.append((re.sub(r' of STRUCTURE.*', '', pn['n']), pn['spre'], bbox(c)))
for pid, role, poly in P_plates:
    bb = bbox(poly)
    best_e, best_c = None, None
    for c in cands:
        e = max(abs(bb[i] - c[2][i]) for i in range(6))
        if best_e is None or e < best_e: best_e, best_c = e, c
    rep.append(('plate', pid, role, best_c[0], best_c[1], round(best_e, 3)))
with open(out, 'w', newline='') as f:
    w = csv.writer(f); w.writerow(['kind', 'planned_id', 'role', 'aveva_element', 'aveva_spre', 'max_dev_mm']); w.writerows(rep)
from collections import defaultdict
agg = defaultdict(list)
for r in rep: agg[r[2]].append(r[5])
print('role, count, max deviation mm')
for k, v in agg.items(): print(f'{k:10s} {len(v):3d}  {max(v):9.3f}')
