#!/usr/bin/env python3
"""
make_test_brep.py  (v05 test helper)
Rebuilds prismatic solids from a v03 parameter CSV (exact FB / L / T / HP / PLATE sections)
and writes a neutral B-Rep dump (HWO-BREP 1). Used while the original STEP files are not at hand:
the C++ recognizer and the Python reference both read the same dump (parity test), and the
recognized CSV is compared with the v03 CSV (round-trip test).
    python3 make_test_brep.py params.csv out.brep [--extra]
--extra adds edge cases: a duplicated member name, a wedge (REVIEW), an arc-sampled
cylindrical fillet face (CYLINDER), and a stiffener without plate/grid (support assumption).
"""
import csv, sys, math

A = 'XYZ'
def F(r, k): return float(r[k]) if r.get(k) not in (None, '') else 0.0

def prism(name, il, lo, hi, poly_pts, to3d, src='PartBody', cyl=None):
    """poly_pts: closed 2D section polygon; to3d(l, p2) -> (x,y,z). cyl: list of edge indices that are fillets"""
    faces = []
    cap0 = [to3d(lo, p) for p in poly_pts]
    cap1 = [to3d(hi, p) for p in reversed(poly_pts)]
    faces.append(('PLANE', 0.0, (0, 0, 0), cap0))
    faces.append(('PLANE', 0.0, (0, 0, 0), cap1))
    n = len(poly_pts)
    for k in range(n):
        a, b = poly_pts[k], poly_pts[(k+1) % n]
        quad = [to3d(lo, b), to3d(lo, a), to3d(hi, a), to3d(hi, b)]
        faces.append(('PLANE', 0.0, (0, 0, 0), quad))
    return dict(name=name, src=src, faces=faces)

def member_solid(r):
    if r['member_type'] == 'PLATE':
        it = A.index(r['thickness_axis']); iu = A.index(r['u_axis']); iv = A.index(r['v_axis'])
        n = [F(r, 'plane_nx'), F(r, 'plane_ny'), F(r, 'plane_nz')]
        off = F(r, 'plane_offset') * (1 if n[it] > 0 else -1)
        th = [F(r, 'throw_dx'), F(r, 'throw_dy'), F(r, 'throw_dz')][it]; t = F(r, 'thickness')
        t0, t1 = (off, off+t) if th > 0 else ((off-t, off) if th < 0 else (off-t/2, off+t/2))
        v0, v1 = F(r, 'v_min'), F(r, 'v_max')
        poly = [(t0, v0), (t1, v0), (t1, v1), (t0, v1)]
        def to3d(l, p, it=it, iv=iv, iu=iu):
            c = [0, 0, 0]; c[iu] = l; c[it] = p[0]; c[iv] = p[1]; return tuple(c)
        return prism(r['member_id'], iu, F(r, 'u_min'), F(r, 'u_max'), poly, to3d, r.get('source_name') or 'PlateBody')
    il, it, ih = (A.index(r[k]) for k in ('length_axis', 'thickness_axis', 'height_axis'))
    p0 = [F(r, 'p0_x'), F(r, 'p0_y'), F(r, 'p0_z')]; p1 = [F(r, 'p1_x'), F(r, 'p1_y'), F(r, 'p1_z')]
    wd = [F(r, 'web_dx'), F(r, 'web_dy'), F(r, 'web_dz')][ih]
    fl = [F(r, 'flange_dx'), F(r, 'flange_dy'), F(r, 'flange_dz')][it]
    H, tw, bf, tf = F(r, 'height'), F(r, 'thickness'), F(r, 'flange_width'), F(r, 'flange_thickness')
    v, w, st = p0[ih], p0[it], r['section_type']
    if st == 'FB':
        t0, t1 = (w - tw/2, w + tw/2) if r['anchor'] == 'WEB_CENTER' else sorted((w, w + fl*tw))
        poly = [(t0, 0), (t1, 0), (t1, H), (t0, H)]
    elif st == 'L':
        poly = [(w, 0), (w+fl*tw, 0), (w+fl*tw, H-tf), (w+fl*bf, H-tf), (w+fl*bf, H), (w, H)]
    elif st == 'T':
        c = w + fl*tw/2
        poly = [(c-tw/2, 0), (c+tw/2, 0), (c+tw/2, H-tf), (c+bf/2, H-tf), (c+bf/2, H), (c-bf/2, H), (c-bf/2, H-tf), (c-tw/2, H-tf)]
    elif st == 'HP':
        poly = [(w, 0), (w+fl*tw, 0), (w+fl*tw, 0.75*H), (w+fl*bf, 0.92*H), (w+fl*bf, H), (w, H)]
    else:
        raise SystemExit('unsupported section ' + st)
    def to3d(l, p, il=il, it=it, ih=ih):
        c = [0, 0, 0]; c[il] = l; c[it] = p[0]; c[ih] = v + wd*p[1]; return tuple(c)
    return prism(r['member_id'], il, min(p0[il], p1[il]), max(p0[il], p1[il]), poly, to3d, r.get('source_name') or 'PartBody')

def extra_solids():
    out = []
    # duplicated name -> X_001 / X_002 ; FB 120x12 standing on Z=20000, no plate -> support assumption (max side)
    for k, y in enumerate((100.0, 700.0)):
        poly = [(y, 0), (y+12, 0), (y+12, 120), (y, 120)]
        out.append(prism('DUP-FB', 0, 1000.0, 2000.0, poly, lambda l, p: (l, p[0], 20000.0 - p[1])))
    # wedge (sloped end) -> REVIEW
    f = []
    P = [(0, 0, 0), (1000, 0, 0), (1000, 10, 0), (0, 10, 0), (0, 0, 100), (800, 0, 100), (800, 10, 100), (0, 10, 100)]
    P = [(x+5000, y+3000, z+20000) for x, y, z in P]
    for q in ((0, 1, 2, 3), (4, 7, 6, 5), (0, 4, 5, 1), (3, 2, 6, 7), (0, 3, 7, 4), (1, 5, 6, 2)):
        f.append(('PLANE', 0.0, (0, 0, 0), [P[i] for i in q]))
    out.append(dict(name='WEDGE-ENDCUT', src='PartBody', faces=f))
    # FB 150x15 with one rounded top edge (R5 cylinder face, arc sampled every 10 deg like the extractor)
    y0, z0, R, lo, hi = 6000.0, 18000.0, 5.0, 3000.0, 4500.0
    arc = [(y0 + 15 - R + R*math.cos(math.radians(a)), 150 - R + R*math.sin(math.radians(a))) for a in range(0, 91, 10)]
    poly = [(y0, 0), (y0+15, 0)] + arc + [(y0, 150)]
    t3 = lambda l, p: (l, p[0], z0 + p[1])
    f = [('PLANE', 0.0, (0, 0, 0), [t3(lo, p) for p in poly]), ('PLANE', 0.0, (0, 0, 0), [t3(hi, p) for p in reversed(poly)])]
    for a, b in ((poly[0], poly[1]), (poly[1], arc[0]), (arc[-1], poly[-1]), (poly[-1], poly[0])):
        f.append(('PLANE', 0.0, (0, 0, 0), [t3(lo, b), t3(lo, a), t3(hi, a), t3(hi, b)]))
    f.append(('CYLINDER', R, (1.0, 0.0, 0.0), [t3(lo, p) for p in arc] + [t3(hi, p) for p in reversed(arc)]))
    out.append(dict(name='FILLET-FB', src='PartBody', faces=f))
    return out

def write(solids, path):
    with open(path, 'w', encoding='utf-8') as f:
        f.write('HWO-BREP 1\n')
        for s in solids:
            f.write(f"SOLID {s['name']}|{s['src']}\n")
            for kind, rad, ax, loop in s['faces']:
                f.write(f"FACE {kind} {rad:.6f} {ax[0]:.9f} {ax[1]:.9f} {ax[2]:.9f}\nLOOP OUTER {len(loop)}\n")
                for p in loop: f.write(f"{p[0]:.6f} {p[1]:.6f} {p[2]:.6f}\n")
            f.write('ENDSOLID\n')

if __name__ == '__main__':
    rows = [r for r in csv.DictReader(open(sys.argv[1], encoding='utf-8')) if r['member_type'] in ('PLATE', 'STIFFENER')]
    sol = [member_solid(r) for r in rows]
    if '--extra' in sys.argv: sol += extra_solids()
    write(sol, sys.argv[2])
    print(f"{len(sol)} solids -> {sys.argv[2]}")
