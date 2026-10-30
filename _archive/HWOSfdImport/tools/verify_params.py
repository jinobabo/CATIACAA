#!/usr/bin/env python3
"""Independent check: rebuild each member's bounding box from the parameter CSV
(trace, web dir, flange dir, anchor, section dims / plate plane + throw) and compare
with the bounding box of the original STEP solid."""
import sys, csv, importlib.util, os, argparse
spec = importlib.util.spec_from_file_location('g', os.path.join(os.path.dirname(__file__), 'step_to_sfd_params.py'))
g = importlib.util.module_from_spec(spec); spec.loader.exec_module(g)
A = 'XYZ'
def F(r, k): return float(r[k]) if r.get(k) not in (None, '') else 0.0
def bbox_from_row(r):
    if r['member_type'] == 'PLATE':
        lo, hi = [0]*3, [0]*3
        it = A.index(r['thickness_axis']); n = [F(r, 'plane_nx'), F(r, 'plane_ny'), F(r, 'plane_nz')]
        off = F(r, 'plane_offset')*(1 if n[it] > 0 else -1); th = [F(r, 'throw_dx'), F(r, 'throw_dy'), F(r, 'throw_dz')][it]; t = F(r, 'thickness')
        lo[it], hi[it] = (off, off+t) if th > 0 else ((off-t, off) if th < 0 else (off-t/2, off+t/2))
        for ax, a, b in ((r['u_axis'], 'u_min', 'u_max'), (r['v_axis'], 'v_min', 'v_max')):
            lo[A.index(ax)], hi[A.index(ax)] = F(r, a), F(r, b)
        return lo, hi
    il, it, ih = (A.index(r[k]) for k in ('length_axis', 'thickness_axis', 'height_axis'))
    p0 = [F(r, 'p0_x'), F(r, 'p0_y'), F(r, 'p0_z')]; p1 = [F(r, 'p1_x'), F(r, 'p1_y'), F(r, 'p1_z')]
    web = [F(r, 'web_dx'), F(r, 'web_dy'), F(r, 'web_dz')][ih]; fl = [F(r, 'flange_dx'), F(r, 'flange_dy'), F(r, 'flange_dz')][it]
    H, tw, bf = F(r, 'height'), F(r, 'thickness'), F(r, 'flange_width')
    lo, hi = [0]*3, [0]*3
    lo[il], hi[il] = min(p0[il], p1[il]), max(p0[il], p1[il])
    v = p0[ih]; lo[ih], hi[ih] = sorted((v, v + web*H))
    w = p0[it]; st = r['section_type']
    if r['anchor'] == 'WEB_CENTER': span = (w - tw/2, w + tw/2)
    else:
        span = sorted((w, w + fl*tw))
        if st in ('L', 'HP') and bf: span = sorted((w, w + fl*bf))
        if st == 'T' and bf: c = w + fl*tw/2; span = (c - bf/2, c + bf/2)   # tee flange centred on the web
    lo[it], hi[it] = span
    return lo, hi
ap = argparse.ArgumentParser(); ap.add_argument('step'); ap.add_argument('csv'); ap.add_argument('--tol', type=float, default=1.0)
a = ap.parse_args()
sol = {s['name']: s for s in g.load_solids(g.Step(a.step))}
bad = 0
for r in csv.DictReader(open(a.csv, encoding='utf-8')):
    if r['member_type'] == 'REVIEW': print(f"{r['member_id']:<30} REVIEW - skipped"); continue
    s = sol[r['member_id']]; res = bbox_from_row(r)
    lo, hi = res[0], res[1]
    worst = max(max(abs(lo[k]-s['lo'][k]), abs(hi[k]-s['hi'][k])) for k in range(3))
    ok = worst <= a.tol; bad += not ok
    print(f"{r['member_id']:<30} {r.get('section') or 'PLATE t'+r['thickness']:<24} max dev {worst:7.3f} mm  {'OK' if ok else 'NG'}")
sys.exit(1 if bad else 0)
