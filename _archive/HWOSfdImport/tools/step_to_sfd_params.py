#!/usr/bin/env python3
"""
step_to_sfd_params.py  v2 (+v05: input may also be a .brep neutral dump)
STEP (AP203 / AP214 / AP242) structural model -> HWO SFD import parameter CSV.

What it does
  * Reads B-Rep solids (MANIFOLD_SOLID_BREP) incl. assembly placements
    (ITEM_DEFINED_TRANSFORMATION chain) -> ship global coordinates.
  * Edges: straight (LINE / degree-1 B-spline) and circular arcs (CIRCLE, sampled).
  * Member name = PRODUCT name (fallback: B-Rep name), made unique.
  * Classification of axis-aligned prismatic members:
        PLATE      rectangular section, H/T > --fb-max-ratio or H > --fb-max-height
        STIFFENER  FB (flat bar), L (angle), T (tee), HP (bulb flat)
        REVIEW     anything else (non-prismatic, skewed, unknown section)
  * Support detection: a stiffener face coplanar with (and inside) a plate face
    -> support_ref = that plate's member_id, trace lies on the plate's moulded plane.
    Without a plate: support side = --support-side (ASSUMPTION).
  * Moulded web face: flat web face opposite the flange/bulb (L, HP);
    for symmetric sections (FB, T) the web face lying on a grid line, else web centre.
  * Grid: names like 'xxx-L.14' -> grid line L.14; spacing solved from geometry
    and written to <csv>_grid.csv (axis,name,position).
  * Plate moulded plane = face in contact with its stiffeners, throw away from them.

Usage
  python3 step_to_sfd_params.py input.stp output.csv [--support-side max|min]
"""
import re, sys, csv, math, argparse
from collections import defaultdict, Counter

# ----------------------------------------------------------------- vector utils
def sub(a, b): return (a[0]-b[0], a[1]-b[1], a[2]-b[2])
def add(a, b): return (a[0]+b[0], a[1]+b[1], a[2]+b[2])
def mul(a, s): return (a[0]*s, a[1]*s, a[2]*s)
def dot(a, b): return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def norm(a): return math.sqrt(dot(a, a))
def unit(a): n = norm(a); return (a[0]/n, a[1]/n, a[2]/n)
AX = 'XYZ'
def axis_of(n, tol=1e-4):
    for i in range(3):
        if abs(abs(n[i]) - 1) < tol: return i
    return None

# 4x4 as nested lists
def mat_mul(A, B): return [[sum(A[i][k]*B[k][j] for k in range(4)) for j in range(4)] for i in range(4)]
def mat_inv_rigid(M):
    R = [[M[j][i] for j in range(3)] for i in range(3)]
    t = [M[0][3], M[1][3], M[2][3]]
    ti = [-sum(R[i][k]*t[k] for k in range(3)) for i in range(3)]
    return [R[0]+[ti[0]], R[1]+[ti[1]], R[2]+[ti[2]], [0, 0, 0, 1]]
def xf(M, p): return tuple(M[i][0]*p[0]+M[i][1]*p[1]+M[i][2]*p[2]+M[i][3] for i in range(3))
def xv(M, v): return tuple(M[i][0]*v[0]+M[i][1]*v[1]+M[i][2]*v[2] for i in range(3))
I4 = [[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]]

# ----------------------------------------------------------------- STEP parse
class Step:
    def __init__(self, path):
        txt = open(path, encoding='latin-1').read()
        self.header = txt.split('DATA;', 1)[0]
        data = txt.split('DATA;', 1)[1]
        self.E = {}
        for m in re.finditer(r'#(\d+)\s*=\s*(.*?)\s*;\s*(?=#\d+\s*=|ENDSEC)', data, re.S):
            self.E[int(m.group(1))] = ' '.join(m.group(2).split())
    def t(self, i): return re.match(r'\(?\s*([A-Z_0-9]+)', self.E[i]).group(1)
    def r(self, i): return [int(x) for x in re.findall(r'#(\d+)', self.E[i])]
    def name(self, i):
        m = re.search(r"\(\s*'([^']*)'", self.E[i]); return m.group(1) if m else ''
    def last_real(self, i): return float(re.findall(r'([-\d.E+]+)\s*\)\s*$', self.E[i])[0])
    def coords(self, i):
        s = self.E[i]; inner = s[s.index('(')+1:s.rindex(')')]
        return tuple(float(x) for x in re.findall(r'\(([^()]*)\)', inner)[-1].split(','))
    def ax2(self, i):
        r = self.r(i); o = self.coords(r[0])
        z = unit(self.coords(r[1])) if len(r) > 1 else (0, 0, 1)
        x = unit(self.coords(r[2])) if len(r) > 2 else ((1, 0, 0) if abs(z[0]) < 0.9 else (0, 1, 0))
        x = unit(sub(x, mul(z, dot(x, z)))); y = cross(z, x)
        return [[x[0], y[0], z[0], o[0]], [x[1], y[1], z[1], o[1]], [x[2], y[2], z[2], o[2]], [0, 0, 0, 1]]
    def vtx(self, i): return self.coords(self.r(i)[0])

def load_solids(S):
    E = S.E
    parent = {}
    for i, s in E.items():
        if 'REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION' in s:
            r = S.r(i); child, par, idt = r[0], r[1], r[2]
            if S.t(idt) != 'ITEM_DEFINED_TRANSFORMATION': continue
            a, b = S.r(idt)
            parent[child] = (par, mat_mul(S.ax2(b), mat_inv_rigid(S.ax2(a))))
    def to_global(rep):
        M, seen = I4, set()
        while rep in parent and rep not in seen:
            seen.add(rep); p, X = parent[rep]; M = mat_mul(X, M); rep = p
        return M
    rep_of, prod_of_rep = {}, {}
    for i in E:
        tt = S.t(i)
        if tt.endswith('SHAPE_REPRESENTATION') and 'RELATIONSHIP' not in tt:
            for k in S.r(i):
                if k in E and S.t(k) == 'MANIFOLD_SOLID_BREP': rep_of[k] = i
        if tt == 'SHAPE_DEFINITION_REPRESENTATION':
            pds, rep = S.r(i)[:2]
            pd = S.r(pds)[0]
            if pd in E and S.t(pd) == 'PRODUCT_DEFINITION':
                prod = S.r(S.r(pd)[0])[0]; prod_of_rep[rep] = S.name(prod)
    solids = []
    for sid in sorted(k for k in E if S.t(k) == 'MANIFOLD_SOLID_BREP'):
        rep = rep_of.get(sid); M = to_global(rep) if rep else I4
        faces = []
        for f in S.r(S.r(sid)[0]):
            fr = S.r(f); surf = fr[-1]; st = S.t(surf)
            loops = []
            for b in fr[:-1]:
                bori = S.E[b].rstrip().endswith('.T.)')
                pts = []
                for oe in S.r(S.r(b)[0]):
                    ori = S.E[oe].rstrip().endswith('.T.)')
                    ec = S.r(oe)[-1]; e = S.r(ec)
                    v1, v2, cur = S.vtx(e[0]), S.vtx(e[1]), e[2]
                    same = S.E[ec].rstrip().endswith('.T.)')
                    a, b2 = (v1, v2) if ori else (v2, v1)
                    seg = [a]
                    if S.t(cur) == 'CIRCLE':
                        A = S.ax2(S.r(cur)[0]); rad = S.last_real(cur)
                        c = (A[0][3], A[1][3], A[2][3]); ux = (A[0][0], A[1][0], A[2][0]); uy = (A[0][1], A[1][1], A[2][1])
                        ang = lambda p: math.atan2(dot(sub(p, c), uy), dot(sub(p, c), ux))
                        t0, t1 = ang(a), ang(b2)
                        ccw = (same == ori)          # edge traversal follows circle sense
                        d = (t1 - t0) % (2*math.pi) if ccw else -((t0 - t1) % (2*math.pi))
                        if abs(d) < 1e-9: d = 2*math.pi if ccw else -2*math.pi
                        n = max(2, int(abs(d)/(math.pi/18)))
                        for k in range(1, n):
                            tt = t0 + d*k/n
                            seg.append(add(c, add(mul(ux, rad*math.cos(tt)), mul(uy, rad*math.sin(tt)))))
                    pts += seg
                if not bori: pts = pts[::-1]
                loops.append([xf(M, p) for p in pts])
            outer = loops[0]
            nv = [0.0, 0.0, 0.0]
            for k in range(len(outer)):
                a, c = outer[k], outer[(k+1) % len(outer)]
                nv[0] += (a[1]-c[1])*(a[2]+c[2]); nv[1] += (a[2]-c[2])*(a[0]+c[0]); nv[2] += (a[0]-c[0])*(a[1]+c[1])
            area2 = norm(nv); n = unit(nv) if area2 > 1e-9 else (0, 0, 0)
            planar = st == 'PLANE' or (area2 > 1e-9 and max(abs(dot(sub(p, outer[0]), n)) for p in outer) < 1e-3)
            info = dict(type=st, planar=planar, n=n, loops=loops, area=area2/2)
            if planar: info['d'] = dot(n, outer[0])
            if st == 'CYLINDRICAL_SURFACE':
                A = S.ax2(S.r(surf)[0]); info['r'] = S.last_real(surf); info['axis'] = unit(xv(M, (A[0][2], A[1][2], A[2][2])))
            faces.append(info)
        allp = [p for f in faces for l in f['loops'] for p in l]
        lo = tuple(min(p[i] for p in allp) for i in range(3)); hi = tuple(max(p[i] for p in allp) for i in range(3))
        name = prod_of_rep.get(rep) or S.name(sid) or f'SOLID_{sid}'
        solids.append(dict(sid=sid, name=name, brep=S.name(sid), faces=faces, lo=lo, hi=hi))
    cnt = Counter(s['name'] for s in solids); seen = Counter()
    for s in solids:
        if cnt[s['name']] > 1:
            seen[s['name']] += 1; s['name'] = f"{s['name']}_{seen[s['name']]:03d}"
    return solids

# ----------------------------------------------------------------- section analysis
def poly_width(poly, v, ui=0, vi=1):
    """total inside length of a horizontal line v=const through a closed 2D polygon"""
    xs = []
    for k in range(len(poly)):
        a, b = poly[k], poly[(k+1) % len(poly)]
        if (a[vi] <= v < b[vi]) or (b[vi] <= v < a[vi]):
            xs.append(a[ui] + (v - a[vi])*(b[ui]-a[ui])/(b[vi]-a[vi]))
    xs.sort(); return sum(xs[i+1]-xs[i] for i in range(0, len(xs)-1, 2)), (xs[0], xs[-1]) if xs else (0, 0)

def analyse(s, a):
    ext = [s['hi'][i]-s['lo'][i] for i in range(3)]
    il = max(range(3), key=lambda i: ext[i])
    ends = [f for f in s['faces'] if f['planar'] and axis_of(f['n']) == il]
    others = [f for f in s['faces'] if f not in ends]
    prismatic = all((f['planar'] and abs(f['n'][il]) < 1e-6) or ('axis' in f and axis_of(f['axis']) == il) for f in others)
    res = dict(il=il, ext=ext, ends=len(ends), prismatic=prismatic)
    if len(ends) < 2 or not prismatic:
        res['kind'] = 'REVIEW'; res['why'] = 'non-prismatic or endcut / skew geometry (SDD detail)'
        return res
    end = min(ends, key=lambda f: f['loops'][0][0][il])
    ia, ib = [i for i in range(3) if i != il]
    poly = [(p[ia], p[ib]) for p in end['loops'][0]]
    res.update(ia=ia, ib=ib, poly=poly, holes=len(end['loops']) - 1)
    curved = any('r' in f for f in others)
    slanted = any(f['planar'] and axis_of(f['n']) is None for f in others)
    # distinct side planes (faces split by the exporter count once)
    nside = len({(tuple(round(c, 4) for c in f['n']), round(f['d'], 2)) for f in others if f['planar']}) + sum(1 for f in others if not f['planar'])
    res['planes'] = {k: sorted({round(abs(f['d']), 3) for f in others if f['planar'] and axis_of(f['n']) == k}) for k in range(3)}
    res['radii'] = sorted({round(f['r'], 1) for f in others if 'r' in f})
    if nside == 4 and not curved and not slanted:
        ea, eb = ext[ia], ext[ib]
        it, ih = (ia, ib) if ea <= eb else (ib, ia)
        T, H = ext[it], ext[ih]
        res.update(it=it, ih=ih, T=T, H=H)
        res['kind'] = 'FB' if (H/T <= a.fb_max_ratio and H <= a.fb_max_height) else 'PLATE'
        return res
    res['kind'] = 'PROFILE'          # resolved once the attached side is known
    res['slanted'] = slanted
    return res

def profile_section(res, attach_axis, attach_val, free_dir):
    """attach_axis: height axis index; attach_val: coordinate of attached face; free_dir: +1/-1 toward free end"""
    ih = attach_axis; it = res['ia'] if res['ib'] == ih else res['ib']
    poly = res['poly']; ui = 0 if it == res['ia'] else 1; vi = 1 - ui
    H = res['ext'][ih]
    def at(frac):
        v = attach_val + free_dir*H*frac
        return poly_width(poly, v, ui, vi)
    tw, (w0, w1) = at(0.05)
    samples = [(k/400, at(k/400)) for k in range(200, 400)]
    fbest, (bfree, (f0, f1)) = max(samples, key=lambda x: x[1][0])
    tf = 0.0
    if bfree > 1.5*tw:
        for k in range(2000):
            frac = 1 - (k+0.5)/2000
            if at(frac)[0] >= 0.9*bfree: tf = H*(k+1)/2000
            elif frac < fbest: break
    fe = attach_val + free_dir*H
    cand = [abs(pv - fe) for pv in res['planes'].get(ih, []) if 0 < abs(pv - fe) < H]
    if tf and cand: tf = min(cand, key=lambda c: abs(c - tf))     # snap to the real flange plane
    sec = dict(tw=tw, H=H, bf=bfree, tf=tf, it=it, web=(w0, w1), free=(f0, f1))
    left, right = w0 - f0, f1 - w1            # flange overhang each side of the web
    if res['slanted']:
        sec['type'] = 'HP'
        sec['flange_side'] = -1 if left > right else 1
    elif min(left, right) > 2*tw:
        sec['type'] = 'T'; sec['flange_side'] = 0
    elif max(left, right) > tw:
        sec['type'] = 'L'; sec['flange_side'] = -1 if left > right else 1
    else:
        sec['type'] = 'UNKNOWN'
    return sec

def fmt(v): return ('%.1f' % v).rstrip('0').rstrip('.')

# ----------------------------------------------------------------- main build
COLS = ['member_id', 'source_name', 'member_type', 'section_type', 'section', 'catalog_name',
        'thickness', 'height', 'length', 'flange_width', 'flange_thickness', 'fillet_radii',
        'length_axis', 'thickness_axis', 'height_axis',
        'p0_x', 'p0_y', 'p0_z', 'p1_x', 'p1_y', 'p1_z', 'web_dx', 'web_dy', 'web_dz',
        'flange_dx', 'flange_dy', 'flange_dz', 'anchor',
        'plane_nx', 'plane_ny', 'plane_nz', 'plane_offset', 'throw_dx', 'throw_dy', 'throw_dz',
        'u_axis', 'u_min', 'u_max', 'v_axis', 'v_min', 'v_max',
        'support_ref', 'grid_ref', 'plane_grid', 'trace_mode', 'web_grid', 'support_grid', 'end_limit',
        'material', 'grade', 'status', 'note']

GRID_RE = re.compile(r'(?:^|[-_ ])([A-Z]{1,3})\.?(\d+)$')

def load_brep_dump(path):
    """v05: neutral B-Rep text dump (HWO-BREP 1, see HWOSfdBrepTypes.h) -> same solid dicts as load_solids"""
    solids, s, f, loop, left = [], None, None, None, 0
    for line in open(path, encoding='utf-8'):
        line = line.rstrip('\r\n')
        if not line or line.startswith('#'): continue
        if left:
            loop.append(tuple(float(x) for x in line.split())); left -= 1; continue
        tag = line.split()[0]
        if tag == 'SOLID':
            name, _, src = line[6:].partition('|'); s = dict(name=name, brep=src, faces=[]); solids.append(s)
        elif tag == 'FACE':
            k, r, ax, ay, az = line.split()[1:6]
            f = dict(type={'PLANE': 'PLANE', 'CYLINDER': 'CYLINDRICAL_SURFACE'}.get(k, k), loops=[])
            if k == 'CYLINDER': f['r'] = float(r); f['axis'] = (float(ax), float(ay), float(az))
            s['faces'].append(f)
        elif tag == 'LOOP':
            left = int(line.split()[2]); loop = []; f['loops'].append(loop)
        elif tag == 'ENDSOLID':
            for f in s['faces']:
                outer = f['loops'][0]; nv = [0.0, 0.0, 0.0]
                for k in range(len(outer)):
                    a, c = outer[k], outer[(k+1) % len(outer)]
                    nv[0] += (a[1]-c[1])*(a[2]+c[2]); nv[1] += (a[2]-c[2])*(a[0]+c[0]); nv[2] += (a[0]-c[0])*(a[1]+c[1])
                area2 = norm(nv); n = unit(nv) if area2 > 1e-9 else (0, 0, 0)
                f['planar'] = f['type'] == 'PLANE' or (area2 > 1e-9 and max(abs(dot(sub(p, outer[0]), n)) for p in outer) < 1e-3)
                f['n'] = n; f['area'] = area2/2
                if f['planar']: f['d'] = dot(n, outer[0])
            allp = [p for f in s['faces'] for l in f['loops'] for p in l]
            s['lo'] = tuple(min(p[i] for p in allp) for i in range(3)); s['hi'] = tuple(max(p[i] for p in allp) for i in range(3))
    cnt = Counter(x['name'] for x in solids); seen = Counter()
    for x in solids:
        if cnt[x['name']] > 1:
            seen[x['name']] += 1; x['name'] = f"{x['name']}_{seen[x['name']]:03d}"
    return solids

def build(path, a):
    S = None if path.lower().endswith('.brep') else Step(path)
    solids = load_brep_dump(path) if S is None else load_solids(S)
    rows, mem = [], []
    for s in solids:
        res = analyse(s, a); mem.append((s, res))
    plates = [(s, r) for s, r in mem if r['kind'] == 'PLATE']

    def contact_plate(s, r):
        """find plate whose face is coplanar with an extreme face of s along a section axis"""
        for p, pr in plates:
            if p is s: continue
            ipn = pr['it']
            for val in (s['lo'][ipn], s['hi'][ipn]):
                for pv in (p['lo'][ipn], p['hi'][ipn]):
                    if abs(val - pv) < a.tol and all(s['lo'][k] >= p['lo'][k]-a.tol and s['hi'][k] <= p['hi'][k]+a.tol for k in range(3) if k != ipn):
                        return p, ipn, pv, (1 if val == s['lo'][ipn] else -1)
        return None

    # --- grid from names ----------------------------------------------------------
    grid_votes, stiff_info = defaultdict(Counter), {}
    plate_moulded = {}
    for s, r in mem:
        if r['kind'] not in ('FB', 'PROFILE'): continue
        c = contact_plate(s, r)
        if c:
            p, ih, val, free = c
            plate_moulded[p['name']] = (ih, val, -free)   # throw away from stiffeners
        else:
            ih = r['ih'] if r['kind'] == 'FB' else r['ib']
            val = s['hi'][ih] if a.support_side == 'max' else s['lo'][ih]
            free = -1 if a.support_side == 'max' else 1; p = None
        sec = profile_section(r, ih, val, free) if r['kind'] == 'PROFILE' else \
              dict(type='FB', tw=r['T'], H=r['H'], bf=0, tf=0, it=r['it'], web=(s['lo'][r['it']], s['hi'][r['it']]), flange_side=0)
        stiff_info[s['name']] = (p, ih, val, free, sec)
        m = GRID_RE.search(s['name'])
        if m:
            n = int(m.group(2))
            if n:
                for face in sec['web']:
                    grid_votes[(m.group(1), sec['it'])][round(face/n, 1)] += 1
    grid = {}
    for (lbl, axis), votes in grid_votes.items():
        sp, cnt = votes.most_common(1)[0]
        if cnt >= 2: grid[(lbl, axis)] = sp

    # --- rows -----------------------------------------------------------------------
    grid_lines = set(); plate_grid = {}
    plate_by = {p['name']: p for p, _ in plates}
    for s, r in sorted(mem, key=lambda x: 0 if x[1]['kind'] == 'PLATE' else 1):
        row = dict(member_id=s['name'], source_name=s['brep'], status='OK', note='')
        il = r['il']
        if r['kind'] == 'REVIEW' or (r['kind'] == 'PROFILE' and stiff_info[s['name']][4]['type'] == 'UNKNOWN'):
            row.update(member_type='REVIEW', status='REVIEW', thickness=0, height=0, length=r['ext'][il],
                       note=r.get('why', 'unrecognised section'))
            rows.append(row); continue
        if r['kind'] == 'PLATE':
            it = r['it']; ih = r['ih']
            pgrid = ''
            if s['name'] in plate_moulded:
                _, mv, throw = plate_moulded[s['name']]; how = 'moulded = stiffener side'
                pgrid = f"DECK_{AX[it]}{fmt(mv)}"
                grid_lines.add((AX[it], pgrid, mv, pgrid, 0, 0.0, mv))
                plate_grid[s['name']] = pgrid
            else:
                mv = (s['lo'][it]+s['hi'][it])/2; throw = 0; how = 'no stiffener contact: mid-plane, throw centred (ASSUMPTION)'
            n = [0, 0, 0]; n[it] = 1; td = [0, 0, 0]; td[it] = throw
            row.update(member_type='PLATE', section_type='PLATE', thickness=r['T'], height=r['H'], length=r['ext'][il],
                       thickness_axis=AX[it], height_axis=AX[ih], length_axis=AX[il],
                       plane_nx=n[0], plane_ny=n[1], plane_nz=n[2], plane_offset=mv,
                       throw_dx=td[0], throw_dy=td[1], throw_dz=td[2],
                       u_axis=AX[il], u_min=s['lo'][il], u_max=s['hi'][il],
                       v_axis=AX[ih], v_min=s['lo'][ih], v_max=s['hi'][ih], plane_grid=pgrid, note=how)
            rows.append(row); continue
        p, ih, val, free, sec = stiff_info[s['name']]
        it = sec['it']; w0, w1 = sec['web']
        # moulded web face
        m = GRID_RE.search(s['name']); gref = ''; anchor = 'WEB_CENTER'; wpos = (w0+w1)/2
        if sec['flange_side'] in (-1, 1):
            wpos = w1 if sec['flange_side'] < 0 else w0; anchor = 'WEB_FACE'
        if m and (m.group(1), it) in grid:
            gpos = grid[(m.group(1), it)]*int(m.group(2))
            for face in (w0, w1):
                if abs(face - gpos) < a.tol:
                    wpos = face; anchor = 'WEB_FACE'
            if abs(wpos - gpos) < a.tol:
                gref = f"{m.group(1)}.{m.group(2)}+0"
                grid_lines.add((AX[it], f"{m.group(1)}.{m.group(2)}", gpos, m.group(1), int(m.group(2)), grid[(m.group(1), it)], 0.0))
        p0 = [0, 0, 0]; p1 = [0, 0, 0]
        p0[il], p1[il] = s['lo'][il], s['hi'][il]
        p0[ih] = p1[ih] = val; p0[it] = p1[it] = wpos
        web = [0, 0, 0]; web[ih] = free
        fl = [0, 0, 0]
        if sec['flange_side'] in (-1, 1): fl[it] = sec['flange_side']
        elif anchor == 'WEB_FACE':        # symmetric section anchored on a face: material side
            fl[it] = -1 if abs(wpos - w1) < a.tol else 1
        t = sec['type']
        if t == 'FB':   name = f"FB{fmt(sec['H'])}x{fmt(sec['tw'])}"
        elif t == 'L':  name = f"L{fmt(sec['H'])}x{fmt(sec['bf'])}x{fmt(sec['tw'])}/{fmt(sec['tf'])}"
        elif t == 'T':  name = f"T{fmt(sec['H'])}x{fmt(sec['bf'])}x{fmt(sec['tw'])}/{fmt(sec['tf'])}"
        else:           name = f"HP{fmt(sec['H'])}x{fmt(sec['tw'])}"
        sup = p['name'] if p else f"SUPPORT_{AX[ih]}{fmt(val)}"
        # associative trace: web grid plane x support (deck) grid plane; ends on the panel boundary
        tmode, wg, sg, lim = 'ABSOLUTE', '', '', 'ABSOLUTE'
        if p and gref and p['name'] in plate_grid:
            tmode, wg, sg = 'GRID_INTERSECT', gref.split('+')[0], plate_grid[p['name']]
            if abs(s['lo'][il] - p['lo'][il]) < a.tol and abs(s['hi'][il] - p['hi'][il]) < a.tol:
                lim = 'PANEL_BOUNDARY'
        note = ('support=' + (p['name'] if p else f"{AX[ih]} {'max' if free < 0 else 'min'} side (ASSUMPTION)"))
        if anchor == 'WEB_CENTER': note += '; trace at web centre'
        row.update(member_type='STIFFENER', section_type=t, section=name, catalog_name='',
                   thickness=sec['tw'], height=sec['H'], length=r['ext'][il],
                   flange_width=sec.get('bf', 0) if t != 'FB' else '', flange_thickness=sec.get('tf', 0) if t in ('L', 'T') else '',
                   fillet_radii=' '.join(fmt(x) for x in r.get('radii', [])),
                   length_axis=AX[il], thickness_axis=AX[it], height_axis=AX[ih],
                   p0_x=p0[0], p0_y=p0[1], p0_z=p0[2], p1_x=p1[0], p1_y=p1[1], p1_z=p1[2],
                   web_dx=web[0], web_dy=web[1], web_dz=web[2], flange_dx=fl[0], flange_dy=fl[1], flange_dz=fl[2],
                   anchor=anchor, support_ref=sup, grid_ref=gref, trace_mode=tmode, web_grid=wg, support_grid=sg,
                   end_limit=lim, note=note)
        rows.append(row)
    # plates first so they exist as supports
    rows.sort(key=lambda r: 0 if r['member_type'] == 'PLATE' else (1 if r['member_type'] == 'STIFFENER' else 2))
    return rows, grid_lines, S

SRS_PREFIX = {'L': 'LONG', 'LP': 'LONG', 'LONG': 'LONG', 'FR': 'CROSS', 'F': 'CROSS', 'CROSS': 'CROSS', 'DK': 'DECK', 'D': 'DECK', 'DECK': 'DECK'}

def load_srs_map(path):
    m = {}
    if path:
        for line in open(path, encoding='utf-8'):
            line = line.strip()
            if not line or line.startswith('#') or line.lower().startswith('grid_name'): continue
            k, v = [x.strip() for x in line.split(',')[:2]]
            m[k] = v
    return m

def add_boundary_lines(rows, grid_lines, tol):
    """plate edges lying on a grid family become grid lines too (panel limits on SRS planes)"""
    fams = {}
    for ax, nm, pos, fam, idx, sp, base in grid_lines:
        if sp: fams[fam] = (ax, sp, base)
    for r in rows:
        if r['member_type'] != 'PLATE': continue
        for axk, lo, hi in (('u_axis', 'u_min', 'u_max'), ('v_axis', 'v_min', 'v_max')):
            for fam, (ax, sp, base) in fams.items():
                if r[axk] != ax: continue
                for val in (r[lo], r[hi]):
                    n = (val - base) / sp
                    if abs(n - round(n)) * sp < tol:
                        n = int(round(n)); grid_lines.add((ax, f"{fam}.{n}", base + n * sp, fam, n, sp, base))

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('step'); ap.add_argument('csv')
    ap.add_argument('--support-side', choices=['max', 'min'], default='max')
    ap.add_argument('--fb-max-ratio', type=float, default=30.0)
    ap.add_argument('--fb-max-height', type=float, default=500.0)
    ap.add_argument('--tol', type=float, default=0.5)
    ap.add_argument('--srs-map', help='csv grid_name,srs_name (e.g. DECK_Z8500,DECK.5) overrides the prefix rule')
    a = ap.parse_args()
    rows, grid_lines, S = build(a.step, a)
    add_boundary_lines(rows, grid_lines, a.tol)
    srs_map = load_srs_map(a.srs_map)
    def cell(v):
        if isinstance(v, float): return ('%.3f' % v).rstrip('0').rstrip('.')
        return v
    with open(a.csv, 'w', newline='', encoding='utf-8') as f:
        w = csv.DictWriter(f, fieldnames=COLS, extrasaction='ignore'); w.writeheader()
        for r in rows: w.writerow({k: cell(v) for k, v in r.items()})
    if grid_lines:
        g = a.csv[:-4] + '_grid.csv'
        with open(g, 'w', encoding='utf-8') as f:
            f.write('axis,name,position,family,index,spacing,base,srs_name\n')
            f.write('# srs_name = SFD Space Reference System plane (LONG.n / CROSS.n / DECK.n). Empty -> resolved in CATIA by coordinate, else absolute plane\n')
            for ax, nm, pos, fam, idx, sp, base in sorted(grid_lines, key=lambda x: (x[0], x[2])):
                srs = srs_map.get(nm, '')
                if not srs and sp and fam in SRS_PREFIX: srs = f"{SRS_PREFIX[fam]}.{idx}"
                f.write(f'{ax},{nm},{cell(pos)},{fam},{idx},{cell(sp)},{cell(base)},{srs}\n')
        print('grid ->', g)
    for r in rows:
        print(f"{r['member_id']:<34} {r['member_type']:<9} {r.get('section', ''):<26} {r.get('anchor', ''):<10} {r.get('support_ref', ''):<34} {r.get('grid_ref', '')}")

if __name__ == '__main__':
    main()
