"""HWO AM Hull scheme -> SFD geometry (demo resolver v01)
Resolves FR / LP symbols with the GenTab tables (PROJ 5485) and builds plates, seams, stiffeners, flanges and openings
for the panels that the 13 sample files define completely. Every object keeps its source statement.
Assumptions (A-*) are recorded per panel."""
import json, math, re, sys, glob, os
sys.path.insert(0, os.path.dirname(__file__))
from scheme_parse import statements, attrs, expand

T = json.load(open(os.path.join(os.path.dirname(__file__), 'tables.json')))
FR = {int(k): v for k, v in T['FR'].items()}; LPY = {int(k): v for k, v in T['LPY'].items()}

def frx(n):
    n = float(n); a = math.floor(n); f = n - a
    return FR[int(a)] + (FR[int(a) + 1] - FR[int(a)]) * f if f else FR[int(a)]
def lpy(n):
    n = float(n); s = -1 if n < 0 else 1; n = abs(n); a = math.floor(n); f = n - a
    v = LPY[int(a)] + (LPY[int(a) + 1] - LPY[int(a)]) * f if f else LPY[int(a)]
    return s * v
def val(tok, pts=None):
    """'FR67+1410' 'LP-7' 'LP13+150' 'P11+375' '-2925' -> mm"""
    tok = tok.strip()
    m = re.match(r'^(FR|LP|P)(-?[\d.]+)([+-][\d.]+)?$', tok)
    if m:
        k, n, off = m.group(1), m.group(2), float(m.group(3) or 0)
        if k == 'FR': return frx(n) + off
        if k == 'LP': return lpy(n) + off
        raise KeyError(tok)
    return float(tok)

def seg_poly_clip(p0, d, poly):
    """parametric line p0 + t d (2D) clipped to polygon -> (tmin, tmax) of the inside part (convex/simple polygon, take outermost)"""
    ts = []
    for i in range(len(poly)):
        a, b = poly[i], poly[(i + 1) % len(poly)]
        e = (b[0] - a[0], b[1] - a[1]); den = d[0] * e[1] - d[1] * e[0]
        if abs(den) < 1e-12: continue
        w = (a[0] - p0[0], a[1] - p0[1])
        t = (w[0] * e[1] - w[1] * e[0]) / den; s = (w[0] * d[1] - w[1] * d[0]) / den
        if -1e-9 <= s <= 1 + 1e-9: ts.append(t)
    return (min(ts), max(ts)) if len(ts) >= 2 else None

def split_poly(poly, axis, c):
    """split polygon by line coord[axis] = c -> (part >= c, part < c)"""
    hi, lo = [], []
    for i in range(len(poly)):
        a, b = poly[i], poly[(i + 1) % len(poly)]
        ia, ib = a[axis] >= c, b[axis] >= c
        (hi if ia else lo).append(a)
        if ia != ib:
            t = (c - a[axis]) / (b[axis] - a[axis]); p = (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
            hi.append(p); lo.append(p)
    return hi, lo

def arc_pts(p0, p1, r, n=None):
    """arc from p0 to p1 with radius |r|; r > 0 = centre left of p0->p1 [E]"""
    R = abs(r); dx, dy = p1[0] - p0[0], p1[1] - p0[1]; c = math.hypot(dx, dy)
    if c < 1e-9 or R < c / 2: return [p1]
    h = math.sqrt(max(R * R - c * c / 4, 0)); mx, my = (p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2
    nx, ny = -dy / c, dx / c; s = 1 if r > 0 else -1
    cx, cy = mx + s * h * nx, my + s * h * ny
    a0 = math.atan2(p0[1] - cy, p0[0] - cx); a1 = math.atan2(p1[1] - cy, p1[0] - cx)
    da = a1 - a0
    while da > math.pi: da -= 2 * math.pi
    while da < -math.pi: da += 2 * math.pi
    n = n or max(2, int(abs(da) / math.radians(4)) + 1)
    return [(cx + R * math.cos(a0 + da * k / n), cy + R * math.sin(a0 + da * k / n)) for k in range(1, n + 1)]

def yz_curve(parts):
    """CUR 'LIM', YZ, y,z / 0, y,z / R r, y,z ..."""
    pts = []
    for k, p in enumerate(parts):
        nums = [x for x in p if re.match(r'^R?-?[\d.]+$', x)]
        if k == 0:
            nums = [x for x in nums]; pts.append((float(nums[-2]), float(nums[-1]))); continue
        kind, y, z = nums[0], float(nums[1]), float(nums[2])
        if kind.startswith('R'): pts += arc_pts(pts[-1], (y, z), float(kind[1:]))
        else: pts.append((y, z))
    return pts

def at_coord(poly_line, axis, c):
    for a, b in zip(poly_line, poly_line[1:]):
        if (a[axis] - c) * (b[axis] - c) <= 0 and a[axis] != b[axis]:
            t = (c - a[axis]) / (b[axis] - a[axis]); return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t), t
    return None, None

def prof(pro):
    v = [float(x) for x in pro]; t = int(v[0])
    if t == 10: return {'type': 'FB', 'am': 10, 'h': v[1], 'tw': v[2], 'label': f'FB {v[1]:g}x{v[2]:g}', 'catia': 'RectangularBar'}
    if t == 43: return {'type': 'T', 'am': 43, 'h': v[1], 'bf': v[2], 'tw': v[3], 'tf': v[4], 'label': f'T {v[1]:g}x{v[2]:g}x{v[3]:g}x{v[4]:g}', 'catia': 'Tee (Built-up)'}
    return {'type': str(t), 'am': t, 'h': v[1], 'tw': v[-1], 'label': ' '.join(pro)}

def raw(s): return s['raw'].replace('  ', ' ')

# ------------------------------------------------------------------ panels
def tank_top(name, sts, z0, mirror=1, ghost=False):
    """232-TT1A (S) and its assumed port mirror 222-TT1A"""
    P = {'name': name, 'plane': ['Z', z0], 'plates': [], 'seams': [], 'stiffs': [], 'flanges': [], 'holes': [], 'assume': []}
    S = {s['kw']: s for s in sts}
    bou = S['BOU']; cur = S['CUR']
    d, _ = attrs(cur['parts'][0]); L = ((val(d['X'][0]), val(d['Y'][0]) * mirror), (val(d['XT'][0]), val(d['YT'][0]) * mirror))
    xa = val(attrs(bou['parts'][0])[0]['X'][0]); xb = val(attrs(bou['parts'][2])[0]['X'][0]); yc = val(attrs(bou['parts'][3])[0]['Y'][0]) * mirror
    yl = lambda x: L[0][1] + (L[1][1] - L[0][1]) * (x - L[0][0]) / (L[1][0] - L[0][0])
    poly = [(xa, yc), (xa, yl(xa)), (xb, yl(xb)), (xb, yc)]
    P['boundary'] = {'src': raw(bou), 'curve': raw(cur), 'poly': poly,
                     'resolved': f"X={xa:g} / 'L12' ({L[0][0]:g},{L[0][1]:g})→({L[1][0]:g},{L[1][1]:g}) / X={xb:g} / Y={yc:g}"}
    # seams (Y lines) -> plates
    seam_y = []
    for s in sts:
        if s['kw'] == 'SEA':
            d, _ = attrs(s['parts'][0]); ys = [val(v) * mirror for v in d['Y']]
            for y in ys: seam_y.append(y); P['seams'].append({'a': [xa, y, z0], 'b': [xb, y, z0], 'src': raw(s), 'res': f'Y={y:g}'})
    pieces = [poly]
    for y in sorted(seam_y):
        nxt = []
        for pc in pieces:
            hi, lo = split_poly(pc, 1, y); nxt += [q for q in (hi, lo) if len(q) >= 3]
        pieces = nxt
    pla = S['PLA']; d, _ = attrs(pla['parts'][0])
    xs = val(d['X'][0]); ys = [val(v) * mirror for v in d['Y']]; poss = [p for v in d['POS'] for p in expand(v)]
    msi = d.get('MSI', ['TOP'])[0]
    for k, y in enumerate(ys):
        for pc in pieces:
            inside = seg_poly_clip((xs, y), (0, 1), pc)
            if inside and inside[0] <= 0 <= inside[1]:
                P['plates'].append({'pos': poss[k] if k < len(poss) else '?', 'mat': float(d['MAT'][0]), 'qua': d['QUA'][0], 'msi': msi,
                                    'poly3': [[p[0], p[1], z0] for p in pc], 'n': [0, 0, 1], 'src': raw(pla), 'res': f'점 ({xs:g},{y:g}) 포함 영역'})
    # stiffeners
    longi = {}            # SL-k -> y ; ST<tag> -> line
    tagline = {}
    sid = None
    stis = [s for s in sts if s['kw'] == 'STI']
    def stiff(a, b, s, pro, name, d):
        side = d.get('SID', ['BOT'])[0]; dn = [0, 0, -1] if side == 'BOT' else [0, 0, 1]
        P['stiffs'].append({'name': name, 'a': [a[0], a[1], z0], 'b': [b[0], b[1], z0], 'down': dn, 'prof': prof(pro), 'qua': d.get('QUA', [''])[0],
                            'src': raw(s), 'res': f'({a[0]:.0f},{a[1]:.0f}) → ({b[0]:.0f},{b[1]:.0f})', 'len': math.hypot(b[0] - a[0], b[1] - a[1])})
    # pass 1: longitudinals (Y=..), slanted (X..XT)
    for s in stis:
        d, fl = attrs(s['parts'][0]); pro = d['PRO']
        e1 = s['parts'][0]; e2 = s['parts'][1] if len(s['parts']) > 1 else []
        d2, _ = attrs(e2)
        if 'XT' in d:
            p0 = (val(d['X'][0]), val(d['Y'][0]) * mirror); p1 = (val(d['XT'][0]), val(d['YT'][0]) * mirror)
            dv = (p1[0] - p0[0], p1[1] - p0[1]); t0, t1 = seg_poly_clip(p0, dv, poly)
            a = (p0[0] + dv[0] * t0, p0[1] + dv[1] * t0); b = (p0[0] + dv[0] * t1, p0[1] + dv[1] * t1)
            if 'X2' in d2: xb2 = val(d2['X2'][0]); tb = (xb2 - p0[0]) / dv[0]; b = (p0[0] + dv[0] * tb, p0[1] + dv[1] * tb)
            if 'X1' in d: xa1 = val(d['X1'][0]); ta = (xa1 - p0[0]) / dv[0]; a = (p0[0] + dv[0] * ta, p0[1] + dv[1] * ta)
            for t in d.get('TAG', []): tagline[f'ST{t}'] = (p0, dv)
            stiff(a, b, s, pro, f"{d.get('AS3', [''])[0].strip(chr(39)) or 'ST' + d.get('TAG', ['?'])[0]}", d)
        elif 'Y' in d and 'X' not in d:
            for tok in d['Y']:
                for yv in expand(tok):
                    y = val(yv) * mirror; k = re.match(r'^LP(-?[\d.]+)', yv).group(1); longi[f'SL{k}'.replace('SL-', 'SL-')] = y
                    if mirror == -1: longi[f"SL{-int(float(k))}"] = y
    for s in stis:                         # pass 2 now that every SL / ST is known
        d, fl = attrs(s['parts'][0]); pro = d['PRO']
        e1 = s['parts'][0]; e2 = s['parts'][1] if len(s['parts']) > 1 else []
        d2, fl2 = attrs(e2)
        if 'XT' in d: continue
        if 'Y' in d and 'X' not in d:
            for tok in d['Y']:
                for yv in expand(tok):
                    y = val(yv) * mirror; t0, t1 = seg_poly_clip((0, y), (1, 0), poly); xa_, xb_ = t0, t1
                    refs = [x for x in e1 if re.match(r'^ST\d+$', x)]
                    if refs and refs[0] in tagx: xa_ = tagx[refs[0]]
                    if 'X1' in d: xa_ = val(d['X1'][0])
                    if 'X2' in d2: xb_ = val(d2['X2'][0])
                    stiff((xa_, y), (xb_, y), s, pro, (d.get('AS3', [''])[0].strip("'") or yv) + ('' if len(expand(tok)) == 1 else f'·{yv}'), d)
        elif 'X' in d:
            xs_ = [x for tok in d['X'] for x in expand(tok)]
            ends1 = [x for x in e1 if re.match(r'^(SL|ST)-?\d', x)]; ends2 = [x for x in e2 if re.match(r'^(SL|ST)-?\d', x)]
            ends1 = [y for x in ends1 for y in expand(x)]; ends2 = [y for x in ends2 for y in expand(x)]
            tags = [t for tok in d.get('TAG', []) for t in expand(tok)]
            n = max(len(xs_), len(ends1))
            for i in range(n):
                x = val(xs_[min(i, len(xs_) - 1)]); r1 = ends1[min(i, len(ends1) - 1)]; r2 = ends2[min(i, len(ends2) - 1)]
                def yref(r):
                    if r.startswith('SL'): return lpy(r[2:]) * mirror
                    p0, dv = tagline[r]; return p0[1] + dv[1] * (x - p0[0]) / dv[0]
                stiff((x, yref(r1)), (x, yref(r2)), s, pro, f"ST{tags[i]}" if i < len(tags) else f'X={xs_[min(i, len(xs_) - 1)]}', d)
    # openings: HOT manholes (U,V pairs T=180/0 -> one hole), HE along stiffeners (position approximate)
    seen = set()
    for s in sts:
        if s['kw'] != 'HOL': continue
        d, fl = attrs(s['parts'][0]); typ = s['parts'][0][0]
        if typ.startswith('HOT') and 'U' in d:
            u, v = val(d['U'][0]), val(d['V'][0]) * mirror; key = (round(u), round(v))
            if key in seen: continue
            seen.add(key); w, h = [float(x) for x in typ[3:].split('*')[:2]]
            P['holes'].append({'c': [u, v, z0], 'w': w, 'h': h, 'n': [0, 0, 1], 'u': [1, 0, 0], 'typ': typ, 'src': raw(s), 'res': f'중심 ({u:g},{v:g})', 'approx': False})
        elif typ.startswith('HE') and 'X' in d:
            w, h = [float(x) for x in typ[2:].split('*')]
            refs = [y for x in s['parts'][0] if re.match(r'^(SL|ST)-?\d', x) for y in expand(x)]
            for xt in [x for tok in d['X'] for x in expand(tok)]:
                x = val(xt)
                for r in refs:
                    if r.startswith('SL'): y = lpy(r[2:]) * mirror
                    elif r in tagline: p0, dv = tagline[r]; y = p0[1] + dv[1] * (x - p0[0]) / dv[0]
                    else: continue
                    m1 = float(d.get('M1', ['0'])[0]); yc = y + mirror * (m1 + h / 2) * (1 if mirror == 1 else 1)
                    P['holes'].append({'c': [x, y - (m1 + h / 2), z0], 'w': w, 'h': h, 'n': [0, 0, 1], 'u': [1, 0, 0], 'typ': typ, 'src': raw(s),
                                       'res': f'X={x:g}, {r} 옆 (M1={m1:g})', 'approx': True})
    return P

tagx = {}

def girder(name, sts, tt_z, bottom_z):
    P = {'name': name, 'plane': ['Y', 0.0], 'plates': [], 'seams': [], 'stiffs': [], 'flanges': [], 'holes': [], 'assume': []}
    S = {s['kw']: s for s in sts}; bou = S['BOU']
    xa = val(attrs(bou['parts'][0])[0]['X'][0]); xb = val(attrs(bou['parts'][2])[0]['X'][0])
    poly = [(xa, bottom_z), (xb, bottom_z), (xb, tt_z), (xa, tt_z)]
    P['boundary'] = {'src': raw(bou), 'poly': poly, 'resolved': f"X={xa:g} / '232-000' (Z={bottom_z:g}) / X={xb:g} / '232-TT1A' (Z={tt_z:g})"}
    pla = S['PLA']; d, _ = attrs(pla['parts'][0]); mat = [float(x) for x in d['MAT']]
    P['plates'].append({'pos': d['POS'][0], 'mat': mat[0], 'qua': d['QUA'][0], 'msi': 'MAT=' + ','.join(d['MAT']), 'poly3': [[p[0], 0, p[1]] for p in poly], 'n': [0, 1, 0],
                        'src': raw(pla), 'res': '패널 전체 1장'})
    s = S['STI']; d, _ = attrs(s['parts'][0]); tags = [t for tok in d.get('TAG', []) for t in expand(tok)]
    for i, zt in enumerate(d['Z']):
        z = val(zt)
        P['stiffs'].append({'name': f'ST{tags[i]}' if i < len(tags) else f'Z={zt}', 'a': [xa, 0, z], 'b': [xb, 0, z], 'down': [0, -1, 0], 'prof': prof(d['PRO']), 'qua': d['QUA'][0],
                            'src': raw(s), 'res': f'Z={z:g}, X {xa:g}→{xb:g}', 'len': xb - xa})
    hs = [x for x in sts if x['kw'] == 'HOL']
    for hsr in hs:
        d, _ = attrs(hsr['parts'][0]); typ = hsr['parts'][0][0]; w, h = [float(x) for x in typ[2:].split('*')]
        refs = [y for x in hsr['parts'][0] if re.match(r'^ST\d', x) for y in expand(x)]
        for xt in [x for tok in d['X'] for x in expand(tok)]:
            for r in refs:
                st = next((q for q in P['stiffs'] if q['name'] == r), None)
                if not st: continue
                m1 = float(d.get('M1', ['0'])[0])
                P['holes'].append({'c': [val(xt), 0, st['a'][2] + m1 + h / 2], 'w': w, 'h': h, 'n': [0, 1, 0], 'u': [1, 0, 0], 'typ': typ, 'src': raw(hsr),
                                   'res': f'X={val(xt):g}, {r} 위 (M1={m1:g})', 'approx': True})
    return P

def web_bracket(name, sts, xpl, tt_z):
    P = {'name': name, 'plane': ['X', xpl], 'plates': [], 'seams': [], 'stiffs': [], 'flanges': [], 'holes': [], 'assume': []}
    cur = next(s for s in sts if s['kw'] == 'CUR'); lim = yz_curve(cur['parts'])
    pois = {}
    for s in sts:
        if s['kw'] != 'POI': continue
        d, fl = attrs(s['parts'][0]); no = d['NO'][0]
        if 'Y' in d and len(s['parts']) > 1:
            d2, _ = attrs(s['parts'][1])
            if 'Z2' in d2: pois[no] = (val(d['Y'][0]), float(d2['Z2'][0]))
        elif "'LIM'" in s['parts'][0] and len(s['parts']) > 1:
            d2, _ = attrs(s['parts'][1]); y = val(d2['Y2'][0].replace('P11', str(pois['11'][0])).replace('+', '+')) if 'P11' not in d2['Y2'][0] else pois['11'][0] + float(d2['Y2'][0][3:])
            pt, _t = at_coord(lim, 0, y); pois[no] = pt
    # region: LIM from z = tt_z up to P12, then P11, back along z = tt_z
    start, _ = at_coord(lim, 1, tt_z)
    p12 = pois['12']; inner = []
    for a in lim:
        if a[1] > tt_z and a[0] < p12[0]: inner.append(a)
    reg = [start] + inner + [p12, pois['11']]
    P['boundary'] = {'src': raw(next(s for s in sts if s['kw'] == 'BOU')), 'curve': raw(cur), 'poly': reg,
                     'resolved': f"'LIM'(좌표 {len(lim)}점) / '222-TT1A'(Z={tt_z:g}, 가정) / P11({pois['11'][0]:g},{pois['11'][1]:g})→P12({p12[0]:.0f},{p12[1]:.0f})"}
    seam_y = []
    for s in sts:
        if s['kw'] == 'SEA':
            d, _ = attrs(s['parts'][0]); y = val(d['Y'][0]); seam_y.append(y)
            zz = [p[1] for p in reg]; P['seams'].append({'a': [xpl, y, tt_z], 'b': [xpl, y, at_coord(lim, 0, y)[0][1]], 'src': raw(s), 'res': f'Y={y:g}'})
    pieces = [reg]
    for y in seam_y:
        nxt = []
        for pc in pieces: hi, lo = split_poly(pc, 0, y); nxt += [q for q in (hi, lo) if len(q) >= 3]
        pieces = nxt
    for s in sts:
        if s['kw'] != 'PLA': continue
        d, _ = attrs(s['parts'][0]); mat = [float(x) for x in d['MAT']]
        if 'Y' in d:
            y, z = float(d['Y'][0]), float(d['Z'][0])
            pc = next((q for q in pieces if seg_poly_clip((y, z), (0, 1), q) and seg_poly_clip((y, z), (0, 1), q)[0] <= 0 <= seg_poly_clip((y, z), (0, 1), q)[1]), pieces[0]); res = f'점 (Y={y:g}, Z={z:g}) 포함 영역'
        else: pc = pieces[0]; res = '패널 전체 1장'
        P['plates'].append({'pos': d['POS'][0], 'mat': mat[0], 'qua': d['QUA'][0], 'msi': d.get('MSI', [''])[0] + (' · 테이퍼 MAT=' + ','.join(d['MAT']) if len(mat) > 1 else ''),
                            'poly3': [[xpl, p[0], p[1]] for p in pc], 'n': [1, 0, 0], 'src': raw(s), 'res': res})
    fla = next((s for s in sts if s['kw'] == 'FLA'), None)
    if fla:
        d, _ = attrs(fla['parts'][0]); pr = prof(d['PRO'])
        path = [start] + inner + [p12]
        P['flanges'].append({'path': [[xpl, p[0], p[1]] for p in path], 'w': pr['h'], 't': pr['tw'], 'prof': pr, 'qua': d['QUA'][0], 'src': raw(fla), 'res': f"'LIM' 경계(LIM=1)를 따라 {len(path)}점"})
    return P

def main(folder, out):
    files = sorted(glob.glob(os.path.join(folder, '*.sch'))); src = {}; parsed = {}
    for f in files:
        name, sts = statements(open(f, encoding='latin-1').read())
        pan = sts[0]['parts'][0][0].strip("'").upper(); parsed[pan] = sts; src[pan] = {'file': os.path.basename(f), 'text': open(f, encoding='latin-1').read().replace('\r', '')}
    act = lambda p: [s for s in parsed[p] if not s['kw'].startswith('COM')]
    panels = []
    tt = tank_top('232-TT1A', act('232-TT1A'), 3000.0, 1)
    for s in tt['stiffs']:
        if s['name'].startswith('ST') and abs(s['a'][0] - s['b'][0]) < 1e-6: tagx[s['name']] = s['a'][0]
    tagx.clear()
    # transverse FB tags give the X where BL7C..BL10C start ("ST1, CON=70")
    for s in act('232-TT1A'):
        if s['kw'] == 'STI':
            d, _ = attrs(s['parts'][0])
            if 'X' in d and 'XT' not in d and 'TAG' in d and len(d['X']) == 1 and len(d['TAG']) == 1: tagx['ST' + d['TAG'][0]] = val(d['X'][0])
    tt = tank_top('232-TT1A', act('232-TT1A'), 3000.0, 1); tt['status'] = 'ok'
    tt['assume'] = ["A-1 MSI=TOP: 판 두께를 Z=3000 위쪽(+Z)으로 표시", "A-2 'L12' 경계의 COR=100(모서리 R100)은 표시 생략"]
    panels.append(tt)
    gh = tank_top('222-TT1A', act('232-TT1A'), 3000.0, -1); gh['status'] = 'ghost'; gh['ghost'] = True
    gh['assume'] = ["A-3 222-TT1A scheme 없음 → 232-TT1A를 중심선 대칭(Y 부호 반전)으로 가정해 회색 참조 형상으로만 표시"]
    panels.append(gh)
    g = girder('232-GR0A', act('232-GR0A'), 3000.0, 0.0); g['status'] = 'ok'
    g['assume'] = ["A-4 경계 '232-000'(scheme 없음) = Bottom Z=0 으로 가정", "A-5 MAT=11.5,-10: 두께 11.5, 두 번째 값(-10)은 오프셋으로 추정 — 중심 배치로 표시"]
    panels.append(g)
    for nm, x in (('222-FR70C', frx(70)), ('222-FR71C', frx(71))):
        w = web_bracket(nm, act(nm), x, 3000.0); w['status'] = 'ok'
        w['assume'] = ["A-3 경계 '222-TT1A' = Z 3000 (232-TT1A 대칭 가정)", "A-6 원호 R의 부호: + = 진행 방향 왼쪽 중심으로 해석 [E]", "A-7 MSI=FOR: 판 두께를 +X 쪽으로 표시"]
        panels.append(w)
    need = {
        '222-000': ("선체 곡선 'DMS81'·'DMS89' 필요", 'Bottom (좌현, Z=0)'),
        '222-FR68C': ("패널 '222-TT1A'·'722-000' 필요", 'Web (X=FR68)'),
        '222-FR69A': ("선체 곡면 DMHULL·Longi, 패널 '222-GR12A'·'222-TT1A' 필요", 'Floor (X=FR69)'),
        '222-FR69B': ("선체 곡면 DMHULL·Longi L130~L220, 패널 '222-TT1B'·'222-GR12A' 필요", 'Floor (X=FR69)'),
        '222-FR70B': ("선체 곡면 DMHULL·Longi, 패널 '222-TT1B'·'222-GR12A' 필요", 'Floor (X=FR70)'),
        '222-FR71B': ("선체 곡면 DMHULL·Longi, 패널 '222-TT1B'·'222-GR12A' 필요", 'Floor (X=FR71)'),
        '222-TT1A-B1B': ("패널 '222-TT1A'의 보강재 SL2·SL3 필요 (원본 scheme)", 'Bracket'),
        '222-TT1A-B1C': ("패널 '222-TT1A'의 보강재 SL2·SL3 필요 (원본 scheme)", 'Bracket'),
        '222-TT1A-B2': ("패널 '222-TT1A' 원본 필요 (경계·교차)", 'Bracket'),
    }
    for p, (why, kind) in need.items():
        sts = act(p); d, fl = attrs(sts[0]['parts'][0])
        panels.append({'name': p, 'status': 'need', 'why': why, 'kind': kind, 'plane': [k for k in ('X', 'Y', 'Z') if k in d][:1] + [d[[k for k in ('X', 'Y', 'Z') if k in d][0]][0]],
                       'nsti': sum(1 for s in sts if s['kw'] == 'STI'), 'npla': sum(1 for s in sts if s['kw'] == 'PLA')})
    kinds = {'232-TT1A': 'Tank top (우현, Z=3000)', '222-TT1A': 'Tank top (좌현) — 대칭 가정', '232-GR0A': 'Centre girder (Y=0)', '222-FR70C': 'Web / Bracket (X=FR70)', '222-FR71C': 'Web / Bracket (X=FR71)'}
    for p in panels:
        p.setdefault('kind', kinds.get(p['name'], ''))
        if p['name'] in src: p['file'] = src[p['name']]['file']
        elif p['name'] == '222-TT1A': p['file'] = '(없음 — 232-tt1a.sch 대칭)'
    sym = {'P': '좌현', 'S': '우현', 'SBP': '양현 대칭', 'SP': '중심선'}
    for p in panels:
        if p['name'] in parsed:
            d, fl = attrs(parsed[p['name']][0]['parts'][0]); p['sym'] = next((sym[x] for x in fl if x in sym), ''); p['pan'] = raw(parsed[p['name']][0])
    data = {'panels': panels, 'src': src, 'tables': {'FR': {k: FR[k] for k in range(60, 75)}, 'LPY': LPY, 'notes': T['notes']},
            'proj': '5485', 'block': 'DM222'}
    json.dump(data, open(out, 'w'), ensure_ascii=False)
    for p in panels:
        print(p['name'], p['status'], len(p.get('plates', [])), 'plates', len(p.get('stiffs', [])), 'stiff', len(p.get('holes', [])), 'holes', len(p.get('flanges', [])), 'fla', p.get('why', ''))

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
