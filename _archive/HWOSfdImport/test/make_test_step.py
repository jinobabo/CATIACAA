#!/usr/bin/env python3
"""
make_test_step.py  (v05 test helper)
Writes a small AP214-style STEP assembly that exercises the reader paths the sample
files do not cover: nested ITEM_DEFINED_TRANSFORMATION placements (rotation + translation),
CIRCLE edges with both EDGE_CURVE senses / ORIENTED_EDGE orientations, a CYLINDRICAL_SURFACE
fillet face, an inner FACE_BOUND (hole) and a duplicated product name.
    python3 make_test_step.py out.stp
Members (ship coordinates after placement):
  ASM root  --(translate 10000,2000,5000)-->  SUB  --(rotate 90 deg about Z)-->  parts
  PLT-DK         plate 2000 x 1000 x 12 with a 200 x 100 hole (inner bound)
  STF-L.3        FB 150x15 standing on the plate, one rounded top edge R5 (circle edges, cylinder face)
  STF-L.5 (x2)   FB 100x10, same product name twice -> _001 / _002
"""
import math, sys

class W:
    def __init__(s): s.n = 0; s.lines = []
    def add(s, txt): s.n += 1; s.lines.append(f"#{s.n}={txt};"); return s.n
    def pt(s, p): return s.add("CARTESIAN_POINT('',(%s))" % ','.join(f"{v:.6f}" for v in p))
    def dr(s, d): return s.add("DIRECTION('',(%s))" % ','.join(f"{v:.9f}" for v in d))
    def ax(s, o, z=(0, 0, 1), x=(1, 0, 0)): return s.add(f"AXIS2_PLACEMENT_3D('',#{s.pt(o)},#{s.dr(z)},#{s.dr(x)})")

def prism(w, sec, L, flip=0):
    """sec: list of (point2d, arc_center_or_None for the segment starting at this point) in (y,z); extruded along x 0..L"""
    n = len(sec); P = lambda l, p: (l, p[0], p[1])
    V0 = [w.add(f"VERTEX_POINT('',#{w.pt(P(0, p))})") for p, _ in sec]
    V1 = [w.add(f"VERTEX_POINT('',#{w.pt(P(L, p))})") for p, _ in sec]
    def line(a, b):
        d = [b[k]-a[k] for k in range(3)]; m = math.sqrt(sum(x*x for x in d))
        return w.add(f"LINE('',#{w.pt(a)},#{w.add(f'VECTOR(\'\',#{w.dr([x/m for x in d])},{m:.6f})')})")
    def ec(va, vb, cur, sense): return w.add(f"EDGE_CURVE('',#{va},#{vb},#{cur},{sense})")
    cap0, cap1, lon = [], [], []
    for k in range(n):
        (p, c), (q, _) = sec[k], sec[(k+1) % n]
        for V, l, cap in ((V0, 0, cap0), (V1, L, cap1)):
            if c is None:
                sense = '.T.' if (k + flip) % 2 == 0 else '.F.'
                cur = line(P(l, p), P(l, q))
                e = ec(V[k], V[(k+1) % n], cur, '.T.') if sense == '.T.' else ec(V[(k+1) % n], V[k], cur, '.F.')
                cap.append((e, sense == '.T.'))
            else:
                r = math.dist(p, c)
                cur = w.add(f"CIRCLE('',#{w.ax(P(l, c), (1, 0, 0), (0, 1, 0))},{r:.6f})")
                # arc p->q is clockwise or counter-clockwise in (y,z); write it with sense .T. if CCW about +x
                cr = (p[0]-c[0])*(q[1]-c[1]) - (p[1]-c[1])*(q[0]-c[0])
                if cr > 0: e = ec(V[k], V[(k+1) % n], cur, '.T.'); cap.append((e, True))
                else:      e = ec(V[(k+1) % n], V[k], cur, '.T.'); cap.append((e, False))
        lon.append(ec(V0[k], V1[k], line(P(0, sec[k][0]), P(L, sec[k][0])), '.T.'))
    def oe(e, fwd): return w.add(f"ORIENTED_EDGE('',*,*,#{e},{'.T.' if fwd else '.F.'})")
    def face(uses, surf, bound='FACE_OUTER_BOUND', bori='.T.', extra=()):
        lp = w.add("EDGE_LOOP('',(%s))" % ','.join(f"#{oe(e, f)}" for e, f in uses))
        b = w.add(f"{bound}('',#{lp},{bori})")
        return w.add("ADVANCED_FACE('',(%s),#%d,.T.)" % (','.join(f"#{x}" for x in (b,) + tuple(extra)), surf))
    faces = []
    faces.append(face([(e, not f) for e, f in reversed(cap0)], w.add(f"PLANE('',#{w.ax((0, 0, 0), (-1, 0, 0), (0, 1, 0))})")))
    faces.append(face(cap1, w.add(f"PLANE('',#{w.ax((L, 0, 0), (1, 0, 0), (0, 1, 0))})"), bori='.F.') if flip else face(cap1, w.add(f"PLANE('',#{w.ax((L, 0, 0), (1, 0, 0), (0, 1, 0))})")))
    for k in range(n):
        (p, c), (q, _) = sec[k], sec[(k+1) % n]
        if c is None:
            d = (q[0]-p[0], q[1]-p[1]); nn = (d[1], -d[0]); m = math.hypot(*nn)
            surf = w.add(f"PLANE('',#{w.ax(P(0, p), (0, nn[0]/m, nn[1]/m), (1, 0, 0))})")
        else:
            surf = w.add(f"CYLINDRICAL_SURFACE('',#{w.ax(P(0, c), (1, 0, 0), (0, 1, 0))},{math.dist(p, c):.6f})")
        e0, f0 = cap0[k]; e1, f1 = cap1[k]
        faces.append(face([(e0, f0), (lon[(k+1) % n], True), (e1, not f1), (lon[k], False)], surf))
    return faces

def solid(w, name, faces):
    sh = w.add("CLOSED_SHELL('',(%s))" % ','.join(f"#{f}" for f in faces))
    return w.add(f"MANIFOLD_SOLID_BREP('{name}',#{sh})")

def product(w, name, items, ctx):
    pr = w.add(f"PRODUCT('{name}','{name}','',(#{ctx['pc']}))")
    fm = w.add(f"PRODUCT_DEFINITION_FORMATION('','',#{pr})")
    pd = w.add(f"PRODUCT_DEFINITION('design','',#{fm},#{ctx['pdc']})")
    pds = w.add(f"PRODUCT_DEFINITION_SHAPE('','',#{pd})")
    ax0 = w.ax((0, 0, 0))
    rep = w.add("ADVANCED_BREP_SHAPE_REPRESENTATION('',(%s),#%d)" % (','.join(f"#{i}" for i in (ax0,) + tuple(items)), ctx['grc']))
    w.add(f"SHAPE_DEFINITION_REPRESENTATION(#{pds},#{rep})")
    return rep, ax0

def place(w, child_rep, child_ax, parent_rep, parent_ax):
    idt = w.add(f"ITEM_DEFINED_TRANSFORMATION('','',#{child_ax},#{parent_ax})")
    w.add(f"(REPRESENTATION_RELATIONSHIP('','',#{child_rep},#{parent_rep})REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION(#{idt})SHAPE_REPRESENTATION_RELATIONSHIP())")

def main(out):
    w = W()
    ac = w.add("APPLICATION_CONTEXT('automotive design')")
    ctx = dict(pc=w.add(f"PRODUCT_CONTEXT('',#{ac},'mechanical')"), pdc=w.add(f"PRODUCT_DEFINITION_CONTEXT('part definition',#{ac},'design')"),
               grc=w.add("(GEOMETRIC_REPRESENTATION_CONTEXT(3)GLOBAL_UNIT_ASSIGNED_CONTEXT((#1))REPRESENTATION_CONTEXT('',''))"))
    # plate 2000 (x) x 1000 (y) x 12 (z: 0..12) with a 200 x 100 hole -> hole faces as an inner bound on both caps is not
    # expressible with this simple prism writer, so the hole is cut through the thickness as inner bounds of the top/bottom
    plate = prism(w, [((0, 0), None), ((1000, 0), None), ((1000, 12), None), ((0, 12), None)], 2000)
    # add a hole as an extra inner bound on the last side face (top z=12) -> exercises FACE_BOUND with .F.
    hp = [(500, 400, 12), (700, 400, 12), (700, 500, 12), (500, 500, 12)]
    hole = [w.add(f"VERTEX_POINT('',#{w.pt(p)})") for p in hp]
    hl = []
    for k in range(4):
        pa, pb = hp[k], hp[(k+1) % 4]
        d = [pb[i]-pa[i] for i in range(3)]; m = math.sqrt(sum(x*x for x in d))
        v = w.add(f"VECTOR('',#{w.dr([x/m for x in d])},{m:.6f})")
        ln = w.add(f"LINE('',#{w.pt(pa)},#{v})")
        hl.append(w.add(f"EDGE_CURVE('',#{hole[k]},#{hole[(k+1) % 4]},#{ln},.T.)"))
    lp = w.add("EDGE_LOOP('',(%s))" % ','.join(f"#{w.add(f'ORIENTED_EDGE(\'\',*,*,#{e},.T.)')}" for e in hl))
    fb = w.add(f"FACE_BOUND('',#{lp},.F.)")
    top = plate[2 + 2]                                     # side face k=2 : z = 12 (top)
    w.lines[top-1] = w.lines[top-1].replace("),#", f",#{fb}),#", 1)
    s_plate = solid(w, 'PlateBody', plate)
    # FB 150x15 standing on z=12 at y=300..315, rounded corner R5 at (315,162) top-outer edge
    R = 5.0
    sec = [((300, 12), None), ((315, 12), None), ((315, 162 - R), (310, 162 - R)), ((310, 162), None), ((300, 162), None)]
    s_fb = solid(w, 'PartBody', prism(w, sec, 2000, flip=1))
    s5a = solid(w, 'PartBody', prism(w, [((500, 12), None), ((510, 12), None), ((510, 112), None), ((500, 112), None)], 2000))
    s5b = solid(w, 'PartBody', prism(w, [((800, 12), None), ((810, 12), None), ((810, 112), None), ((800, 112), None)], 2000))
    parts = [('PLT-DK', s_plate), ('STF-L.3', s_fb), ('STF-L.5', s5a), ('STF-L.5', s5b)]
    asm_rep, asm_ax = product(w, 'ASM', [], ctx)
    sub_rep, sub_ax = product(w, 'SUB', [], ctx)
    place(w, sub_rep, sub_ax, asm_rep, w.ax((10000, 2000, 5000)))
    for nm, s in parts:
        rep, ax0 = product(w, nm, [s], ctx)
        place(w, rep, ax0, sub_rep, w.ax((0, 0, 0), (0, 0, 1), (0, 1, 0)))   # rotate 90 deg about Z
    with open(out, 'w', encoding='latin-1') as f:
        f.write("ISO-10303-21;\nHEADER;\nFILE_DESCRIPTION(('HWO v05 reader test'),'2;1');\nFILE_NAME('t.stp','2026-10-31',(''),(''),'','','');\n"
                "FILE_SCHEMA(('AUTOMOTIVE_DESIGN'));\nENDSEC;\nDATA;\n" + '\n'.join(w.lines) + "\nENDSEC;\nEND-ISO-10303-21;\n")
    print(f"{w.n} entities -> {out}")

if __name__ == '__main__':
    main(sys.argv[1])
