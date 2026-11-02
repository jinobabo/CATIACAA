#!/usr/bin/env python3
"""
hwo_build.py  (HWO Catalogue Migration v03) - parametric BuildScript compiler (reference implementation)

Template (paragon.py export) + one Design-Table row  ->  BuildScript:
  the CATIA parameters (PARAn, ANGL, DDRADIUS, IPARn), one Formula per intermediate value and
  the geometry operations (axis systems / connectors, Pad, Shaft, Loft, Sphere) whose every input
  is a parameter driven by those formulas.  The C++ core (HWOCataBuild) must write the same text.

Every value is carried twice: as a number (to choose the topology and for checks) and as CATIA
Knowledgeware text.  Intermediate values become Real parameters "T<n>" / named parameters
("P1_X", "F3_R" ...) with a Formula.  Lengths are Real numbers in mm; the builder adds "* 1mm".

BuildScript (one line per record, fields separated by one space, formula text last):
  BUILD 1
  COMP <name> <category> <gtyp>
  PARAM <name> REAL|STRING <value>                 user parameters (Design Table columns)
  VAR <name> F|R <value> <formula>                 F: Formula, R: Rule (IFTRUE)
  AXIS P<n> <conn|-> <bore> <ox> <oy> <oz> <dx> <dy> <dz>     P-point axis system (+ connector)
  OP <kind> <id> <neg> key=value ...                 kind: PAD SHAFT LOFT SPHERE
     values are parameter names or numbers; vectors are written a,b,c ; point lists p1;p2;...
  SKIP <primitive> <reason>
  ERROR <message>
  END
"""
import math, re, sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import paragon as P

class Sym:
    __slots__ = ('v', 't', 'p')
    def __init__(s, v, t, p=9): s.v, s.t, s.p = v, t, p
    def __repr__(s): return f'Sym({s.v}, {s.t!r})'

def g(v): return P._g(v)
def C(v):
    v = float(v)
    if v == 0: v = 0.0
    return Sym(v, g(v), 9 if v >= 0 else 4)
def is_c(a): return isinstance(a, Sym) and a.p >= 4 and re.fullmatch(r'-?[0-9.eE+-]+', a.t) is not None

class Ctx:
    """formula store of one component"""
    def __init__(s):
        s.vars = []                 # (name, kind, value, text)
        s.byname = {}
        s.cache = {}
        s.n = 0
    def var(s, a, name=None, kind='F'):
        """materialise a Sym as a parameter with a formula (returns a reference Sym)"""
        if not isinstance(a, Sym): raise P.EvalError('symbolic value expected')
        if name is None:
            if a.p == 9 and (is_c(a) or re.fullmatch(r'[A-Za-z_]\w*', a.t)): return a
            key = (kind, a.t)
            if key in s.cache: return Sym(a.v, s.cache[key], 9)
            s.n += 1; name = f'T{s.n}'; s.cache[key] = name
        s.vars.append((name, kind, a.v, a.t)); s.byname[name] = a.v
        return Sym(a.v, name, 9)

MAXLEN = 90
def wrap(ctx, a):
    return ctx.var(a) if len(a.t) > MAXLEN else a

def par(a, p, right=False):
    return f'({a.t})' if a.p < p or (right and a.p == p) else a.t

def add(x, a, b):
    if is_c(a) and is_c(b): return C(a.v + b.v)
    if is_c(b) and b.v == 0: return a
    if is_c(a) and a.v == 0: return a if False else b
    if is_c(b) and b.v < 0: return wrap(x, Sym(a.v + b.v, f'{par(a, 2)} - {g(-b.v)}', 2))
    if b.p == 4 and b.t.startswith('-') and not is_c(b):
        inner = b.t[1:]; return wrap(x, Sym(a.v + b.v, f'{par(a, 2)} - {inner}', 2))
    return wrap(x, Sym(a.v + b.v, f'{par(a, 2)} + {par(b, 2, True)}', 2))
def sub(x, a, b):
    if is_c(a) and is_c(b): return C(a.v - b.v)
    if a.t == b.t and a.p == b.p: return C(0.0)
    if is_c(b) and b.v == 0: return a
    if is_c(a) and a.v == 0: return neg(x, b)
    return wrap(x, Sym(a.v - b.v, f'{par(a, 2)} - {par(b, 2, True)}', 2))
def mul(x, a, b):
    if is_c(a) and is_c(b): return C(a.v * b.v)
    for u, w in ((a, b), (b, a)):
        if is_c(u):
            if u.v == 0: return C(0.0)
            if u.v == 1: return w
            if u.v == -1: return neg(x, w)
    return wrap(x, Sym(a.v * b.v, f'{par(a, 3)} * {par(b, 3, True)}', 3))
def div(x, a, b):
    if is_c(b) and b.v == 0: raise P.EvalError('division by zero')
    if b.v == 0: raise P.EvalError('division by zero')
    if is_c(a) and is_c(b): return C(a.v / b.v)
    if is_c(b) and b.v == 1: return a
    if is_c(a) and a.v == 0: return C(0.0)
    return wrap(x, Sym(a.v / b.v, f'{par(a, 3)} / {par(b, 3, True)}', 3))
def neg(x, a):
    if is_c(a): return C(-a.v)
    if a.p == 4 and a.t.startswith('-'): return Sym(-a.v, a.t[1:].strip('()') if False else a.t[1:], 9 if re.fullmatch(r'[A-Za-z_]\w*', a.t[1:]) else 4)
    return Sym(-a.v, f'-{par(a, 4)}', 4)
def fn(x, name, a, val):
    return wrap(x, Sym(val, f'{name}({a.t})', 9))
def SIN(x, a): return C(math.sin(math.radians(a.v))) if is_c(a) else wrap(x, Sym(math.sin(math.radians(a.v)), f'sin({par(a, 3)} * 1deg)', 9))
def COS(x, a): return C(math.cos(math.radians(a.v))) if is_c(a) else wrap(x, Sym(math.cos(math.radians(a.v)), f'cos({par(a, 3)} * 1deg)', 9))
def TAN(x, a): return C(math.tan(math.radians(a.v))) if is_c(a) else wrap(x, Sym(math.tan(math.radians(a.v)), f'tan({par(a, 3)} * 1deg)', 9))
def SQRT(x, a):
    if a.v < 0: raise P.EvalError('sqrt of negative')
    return C(math.sqrt(a.v)) if is_c(a) else fn(x, 'sqrt', a, math.sqrt(a.v))
def ABS(x, a): return C(abs(a.v)) if is_c(a) else fn(x, 'abs', a, abs(a.v))
def MIN(x, a, b): return C(min(a.v, b.v)) if is_c(a) and is_c(b) else wrap(x, Sym(min(a.v, b.v), f'min({a.t}, {b.t})', 9))
def MAX(x, a, b): return C(max(a.v, b.v)) if is_c(a) and is_c(b) else wrap(x, Sym(max(a.v, b.v), f'max({a.t}, {b.t})', 9))
def ACOSD(x, a):
    v = max(-1.0, min(1.0, a.v))
    if is_c(a): return C(math.degrees(math.acos(v)))
    return wrap(x, Sym(math.degrees(math.acos(v)), f'acos(max(-1, min(1, {a.t}))) / 1deg', 3))

class SBool:
    __slots__ = ('v', 't')
    def __init__(s, v, t): s.v, s.t = v, t

def num(x, v):
    if isinstance(v, Sym): return v
    if isinstance(v, bool): return C(1.0 if v else 0.0)
    if isinstance(v, SBool): raise P.EvalError('boolean used as number')
    if isinstance(v, str):
        try: return C(float(v))
        except ValueError: raise P.EvalError(f'non-numeric value {v!r}')
    return C(v)

# ------------------------------------------------------------------ symbolic expression evaluation (mirrors paragon.ev)
def sev(n, c, x):
    t = n[0]
    if t == 'n': return C(n[1])
    if t == 'err': raise P.EvalError(n[1])
    if t == 'para':
        k = int(round(num(x, sev(n[1], c, x)).v)); v = c.P(k)
        return v if isinstance(v, str) else Sym(float(v), f'PARA{k}', 9)
    if t == 'ipar':
        k = int(round(num(x, sev(n[1], c, x)).v)); x.used_ipar.add(k)
        return Sym(0.0, f'IPAR{k}', 9)
    if t == 'desp': sev(n[1], c, x); return C(0.0)
    if t == 'angl': return Sym(c.design['ANGL'], 'ANGL', 9)
    if t == 'radi': return Sym(c.design['RADI'], 'DDRADIUS', 9)
    if t == 'heig': return C(c.design.get('HEIG', 0.0))
    if t == 'bool': return n[1]
    if t == 'rpro':
        if n[1] not in c.rpro: raise P.EvalError(f'RPRO {n[1]} not in DTSET')
        return sev(P.ast_of(c.rpro[n[1]]), c, x)
    if t == 'neg': return neg(x, num(x, sev(n[1], c, x)))
    if t == 'pos': return num(x, sev(n[1], c, x))
    if t == 'bin':
        a = num(x, sev(n[2], c, x)); b = num(x, sev(n[3], c, x))
        return {'+': add, '-': sub, '*': mul, '/': div}[n[1]](x, a, b)
    if t == 'cmp':
        a, b = sev(n[2], c, x), sev(n[3], c, x)
        if n[1] in ('EQ', 'NE') and (not isinstance(a, Sym) or not isinstance(b, Sym)):
            va = a.v if isinstance(a, Sym) else a; vb = b.v if isinstance(b, Sym) else b
            return (va == vb) if n[1] == 'EQ' else (va != vb)          # string compare: fixed per row
        a, b = num(x, a), num(x, b)
        op = {'EQ': '==', 'NE': '<>', 'GT': '>', 'LT': '<', 'GE': '>=', 'LE': '<='}[n[1]]
        val = {'EQ': a.v == b.v, 'NE': a.v != b.v, 'GT': a.v > b.v, 'LT': a.v < b.v, 'GE': a.v >= b.v, 'LE': a.v <= b.v}[n[1]]
        if is_c(a) and is_c(b): return val
        return SBool(val, f'{a.t} {op} {b.t}')
    if t == 'if':
        cnd, a, b = sev(n[1], c, x), sev(n[2], c, x), sev(n[3], c, x)
        if isinstance(cnd, bool) or isinstance(cnd, Sym):
            v = cnd if isinstance(cnd, bool) else cnd.v != 0
            return a if v else b
        a, b = num(x, a), num(x, b)
        return x.var(Sym(a.v if cnd.v else b.v, f'if {cnd.t} then {a.t} else {b.t}', 0), kind='R')
    if t == 'fn':
        f = n[1]; A = [num(x, sev(q, c, x)) for q in n[2:]]; a = A[0]
        if f == 'SUM': return add(x, a, A[1])
        if f == 'DIFFERENCE': return sub(x, a, A[1])
        if f == 'PRODUCT': return mul(x, a, A[1])
        if f == 'QUOTIENT': return div(x, a, A[1])
        if f == 'TANF': return mul(x, a, TAN(x, div(x, A[1], C(2))))
        if f == 'TWICE': return mul(x, C(2), a)
        if f == 'HALF': return div(x, a, C(2))
        if f == 'NEGATE': return neg(x, a)
        if f == 'SIN': return SIN(x, a)
        if f == 'COS': return COS(x, a)
        if f == 'TAN': return TAN(x, a)
        if f == 'ASIN': return C(math.degrees(math.asin(a.v))) if is_c(a) else wrap(x, Sym(math.degrees(math.asin(a.v)), f'asin({a.t}) / 1deg', 3))
        if f == 'ACOS': return C(math.degrees(math.acos(a.v))) if is_c(a) else wrap(x, Sym(math.degrees(math.acos(a.v)), f'acos({a.t}) / 1deg', 3))
        if f == 'ATAN': return C(math.degrees(math.atan(a.v))) if is_c(a) else wrap(x, Sym(math.degrees(math.atan(a.v)), f'atan({a.t}) / 1deg', 3))
        if f == 'SQRT': return SQRT(x, a)
        if f == 'ABS': return ABS(x, a)
        if f == 'INT': return C(float(int(a.v))) if is_c(a) else fn(x, 'int', a, float(int(a.v)))
        if f == 'NINT': return C(float(round(a.v))) if is_c(a) else fn(x, 'round', a, float(round(a.v)))
        if f == 'POW':
            if is_c(a) and is_c(A[1]): return C(a.v ** A[1].v)
            return wrap(x, Sym(a.v ** A[1].v, f'{par(a, 5)} ** {par(A[1], 5)}', 4))
        if f == 'ATANT':
            v = math.degrees(math.atan2(a.v, A[1].v))
            return C(v) if is_c(a) and is_c(A[1]) else wrap(x, Sym(v, f'atan2({a.t}, {A[1].t}) / 1deg', 3))
        if f == 'MAX': return MAX(x, a, A[1])
        if f == 'MIN': return MIN(x, a, A[1])
    raise P.EvalError(f'bad node {t}')

def snum(attr, c, x, default=None):
    if attr is None:
        if default is None: raise P.EvalError('missing value')
        return C(default)
    v = sev(attr['e'], c, x)
    if isinstance(v, bool): return C(1.0 if v else 0.0)
    if isinstance(v, SBool): raise P.EvalError('boolean used as number')
    return num(x, v)

# ------------------------------------------------------------------ symbolic vectors
def V(x, *c): return tuple(c)
def vadd(x, a, b): return tuple(add(x, a[i], b[i]) for i in range(3))
def vsub(x, a, b): return tuple(sub(x, a[i], b[i]) for i in range(3))
def vmul(x, a, s): return tuple(mul(x, a[i], s) for i in range(3))
def vdot(x, a, b): return add(x, add(x, mul(x, a[0], b[0]), mul(x, a[1], b[1])), mul(x, a[2], b[2]))
def vcross(x, a, b): return (sub(x, mul(x, a[1], b[2]), mul(x, a[2], b[1])), sub(x, mul(x, a[2], b[0]), mul(x, a[0], b[2])), sub(x, mul(x, a[0], b[1]), mul(x, a[1], b[0])))
def vval(a): return tuple(q.v for q in a)
def vlen(x, a): return SQRT(x, vdot(x, a, a))
def vunit(x, a, name=None):
    if all(is_c(q) for q in a):
        l = math.sqrt(sum(q.v * q.v for q in a))
        if l < 1e-12: raise P.EvalError('zero-length direction')
        return tuple(C(q.v / l) for q in a)
    l = math.sqrt(sum(q.v * q.v for q in a))
    if l < 1e-12: raise P.EvalError('zero-length direction')
    L = x.var(vlen(x, a))
    return tuple(div(x, q, L) for q in a)
def vconst(v): return tuple(C(q) for q in v)
def vperp(x, a):
    t = (0.0, 0.0, 1.0) if abs(a[2].v) < 0.9 else (1.0, 0.0, 0.0)      # branch fixed by the current value [structural]
    x.struct.append('perp%d' % (t[0] == 1.0))
    return vunit(x, vcross(x, vconst(t), a))
def isref(a): return is_c(a) or (a.p == 9 and re.fullmatch(r'[A-Za-z_]\w*', a.t) is not None)
def vvar(x, a, base):
    return tuple(a[i] if isref(a[i]) else x.var(a[i], f'{base}_{"XYZ"[i]}') for i in range(3))
def svar(x, a, name):
    return a if isref(a) else x.var(a, name)

AXV = {k: v for k, v in P.AXV.items()}

def sdir(d, c, x, ppts):
    """symbolic eval_dir -> (origin vec or None, unit dir vec)"""
    t = d[0]
    if t == 'err': raise P.EvalError(d[1])
    if t == 'ft':
        a, b = d[1], d[2]
        if a not in ppts or b not in ppts: raise P.EvalError(f'P-point {a}/{b} not defined')
        v = vsub(x, ppts[b]['pos'], ppts[a]['pos'])
        if math.sqrt(sum(q.v * q.v for q in v)) < 1e-9: raise P.Degenerate('FROM/TO points coincide')
        return ppts[a]['pos'], vunit(x, v)
    if t == 'pp':
        n = d[1]
        if n not in ppts: raise P.EvalError(f'P{n} not defined')
        dv = ppts[n]['dir']
        return ppts[n]['pos'], (tuple(neg(x, q) for q in dv) if d[2] else dv)
    axes = [vconst(P.vmul(AXV[v], float(sg))) for sg, v in d[1]]
    dv = axes[0]
    for k, an in enumerate(d[2]):
        a = num(x, sev(an, c, x))
        dv = vadd(x, vmul(x, dv, COS(x, a)), vmul(x, axes[k + 1], SIN(x, a)))
    return None, vunit(x, dv)

DEF = lambda l: ['ax', [[1, l]], []]
def sdir_of(a, key, c, x, ppts, dflt='Z'):
    return sdir(a[key]['d'] if key in a else DEF(dflt), c, x, ppts)

def nev(attr, c, default=None):
    """numeric value of a template attribute (paragon.evalnum on the AST)"""
    if attr is None:
        if default is None: raise P.EvalError('missing value')
        return default
    v = P.ev(attr['e'], c)
    if isinstance(v, bool): return 1.0 if v else 0.0
    if isinstance(v, str):
        try: return float(v)
        except ValueError: raise P.EvalError(f'non-numeric {v!r}')
    return float(v)

# ------------------------------------------------------------------ P-points
def sppoints(ptset, c, x):
    ppts = {}; order = []; pending = list(ptset['k']) if ptset else []; rest = []
    for _ in range(4):
        rest = []
        for n in pending:
            mark = len(x.vars), x.n, dict(x.cache), len(x.struct)
            try:
                a = n['a']; numb = int(nev(a.get('NUMB'), c))
                if n['type'] == 'PTAXIS':
                    _, d = sdir_of(a, 'PAXI', c, x, ppts, 'Y'); pos = vmul(x, d, snum(a.get('PDIS'), c, x, 0.0))
                elif n['type'] in ('PTCAR', 'PTMIX'):
                    pos = (snum(a.get('PX'), c, x, 0.0), snum(a.get('PY'), c, x, 0.0), snum(a.get('PZ'), c, x, 0.0))
                    _, d = sdir_of(a, 'PTCDI' if n['type'] == 'PTCAR' else 'PAXI', c, x, ppts, 'X')
                elif n['type'] == 'PTPOS':
                    m = re.match(r'^PP\s+(\d+)$', (a.get('PTCPOS') or '').strip())
                    if not m or int(m.group(1)) not in ppts: raise P.EvalError('PTCPOS not resolved yet')
                    pos = ppts[int(m.group(1))]['pos']
                    try: _, d = sdir_of(a, 'PTCDI', c, x, ppts, 'X')
                    except P.Degenerate: d = ppts[int(m.group(1))]['dir']
                else:
                    continue
                conn = a.get('PCON')
                if conn is not None and re.match(r'^PARAM\s+\d+$', conn): conn = c.P(int(conn.split()[1]))
                conn = '' if conn in (None, 'NULL', 'unset') else str(conn)
                if re.match(r'^-?\d+(\.0+)?$', conn) and float(conn) == 0: conn = ''
                try: bore = nev(a.get('PBOR'), c, 0.0)
                except P.EvalError: bore = 0.0
                pos = vvar(x, pos, f'P{numb}'); d = vvar(x, d, f'P{numb}_D')
                ppts[numb] = dict(pos=pos, dir=d, conn=conn, bore=bore); order.append(numb)
            except P.EvalError as e:
                del x.vars[mark[0]:]; x.n = mark[1]; x.cache = mark[2]; del x.struct[mark[3]:]
                x.byname = {k: v for k, _, v, _ in x.vars}
                rest.append((n, str(e)))
        if not rest: return ppts, order, []
        if len(rest) == len(pending): break
        pending = [n for n, _ in rest]
    return ppts, order, [f'{n["type"]} {n["a"]["NUMB"]["t"] if "NUMB" in n["a"] and "t" in n["a"]["NUMB"] else "None"}: {m}' for n, m in rest]

# ------------------------------------------------------------------ primitives -> operations
def sym_torus(x, pa, da, pb, db):
    n0 = vcross(x, da, db)
    if math.sqrt(sum(q.v * q.v for q in n0)) < 1e-9:
        w = vsub(x, pb, pa); L = math.sqrt(sum(q.v * q.v for q in w))
        if L < 1e-6: raise P.Degenerate('torus ends coincide')
        if sum(p.v * q.v for p, q in zip(da, db)) < 0 or abs(sum(p.v * q.v for p, q in zip(w, da))) > 1e-3 * L:
            raise P.EvalError('torus end directions are parallel')
        x.struct.append('torusU')
        cc = vmul(x, vadd(x, pa, pb), C(0.5)); sa = vunit(x, vsub(x, pa, cc))
        return cc, vunit(x, vcross(x, da, sa)), sa, C(180.0), x.var(div(x, vlen(x, w), C(2)))
    n = vunit(x, n0)
    ua = vunit(x, vcross(x, n, da)); ub = vunit(x, vcross(x, n, db)); w = vsub(x, pb, pa)
    a11, a12, a22 = vdot(x, ua, ua), neg(x, vdot(x, ua, ub)), vdot(x, ub, ub)
    b1, b2 = vdot(x, w, ua), neg(x, vdot(x, w, ub))
    det = sub(x, mul(x, a11, a22), mul(x, a12, a12))
    if abs(det.v) < 1e-12: raise P.EvalError('torus axes do not intersect')
    s = x.var(div(x, sub(x, mul(x, b1, a22), mul(x, a12, b2)), det))
    cc = vadd(x, pa, vmul(x, ua, s))
    ra, rb = math.dist(vval(pa), vval(cc)), math.dist(vval(pb), vval(cc))
    if ra < 1e-6: raise P.Degenerate('torus radius 0')
    if abs(ra - rb) > max(0.5, 1e-3 * ra): raise P.EvalError(f'torus ends not equidistant ({ra:.3f}/{rb:.3f})')
    x.struct.append('torus')
    R = x.var(vlen(x, vsub(x, pa, cc)))
    sa = vunit(x, vsub(x, pa, cc)); sb = vunit(x, vsub(x, pb, cc))
    cr = vcross(x, sa, sb)
    if math.sqrt(sum(q.v * q.v for q in cr)) <= 1e-9: raise P.EvalError('torus sweep undefined')
    axis = vunit(x, cr)
    sweep = ACOSD(x, vdot(x, sa, sb))
    return cc, axis, sa, sweep, R

class Op:
    def __init__(s, kind, neg, **kw): s.kind, s.neg, s.kw = kind, neg, kw

def build_ops(gmset, c, x, ppts):
    ops, errors = [], []
    for gi, gnode in enumerate(gmset['k'] if gmset else []):
        a = gnode['a']; t = gnode['type']
        raw = {k: v for k, v in a.items() if isinstance(v, str)}
        mark = len(x.vars), x.n, dict(x.cache), len(x.struct)
        try:
            if t == 'LINE': ops.append(('SKIP', t, 'drawing symbol line')); continue
            if not P.is_solid(raw): ops.append(('SKIP', t, 'centreline / non-obstruction marker')); continue
            neg_ = t.startswith('N') and t != 'NULL'; bt = t[1:] if neg_ else t
            fid = f'F{gi + 1}'
            def o_of(key, dflt='Z'):
                o, d = sdir_of(a, key, c, x, ppts, dflt)
                return (o if o is not None else vconst((0.0, 0.0, 0.0))), d
            if bt in ('SCYLINDER', 'LCYLINDER'):
                o, d = o_of('PAXI')
                if bt == 'SCYLINDER':
                    dist = snum(a.get('PDIS'), c, x, 0.0); h = snum(a.get('PHEI'), c, x)
                    base = vadd(x, o, vmul(x, d, add(x, dist, MIN(x, h, C(0.0)))) if not is_c(h) or h.v < 0 else vmul(x, d, dist))
                    L = ABS(x, h) if (not is_c(h) or h.v < 0) else h
                else:
                    b = snum(a.get('PBDI'), c, x, 0.0); tt = snum(a.get('PTDI'), c, x)
                    base = vadd(x, o, vmul(x, d, MIN(x, b, tt))); L = ABS(x, sub(x, tt, b))
                r = div(x, snum(a.get('PDIA'), c, x), C(2))
                ops.append(Op('PAD', neg_, id=fid, src=gi, prof='CIRCLE', c=vvar(x, base, fid + '_C'), n=vvar(x, d, fid + '_N'),
                              r=svar(x, r, fid + '_R'), dir=None, len=svar(x, L, fid + '_L')))
            elif bt == 'LSNOUT':
                o, d = o_of('PAAX')
                b = snum(a.get('PBDI'), c, x, 0.0); tt = snum(a.get('PTDI'), c, x)
                rb = div(x, snum(a.get('PBDM'), c, x), C(2)); rt = div(x, snum(a.get('PTDM'), c, x), C(2)); off = snum(a.get('POFF'), c, x, 0.0)
                bdir = sdir(a['PBAX']['d'], c, x, ppts)[1] if 'PBAX' in a else vperp(x, d)
                bdir = vunit(x, vsub(x, bdir, vmul(x, d, vdot(x, bdir, d))))
                c0 = vadd(x, o, vmul(x, d, b)); c1 = vadd(x, vadd(x, o, vmul(x, d, tt)), vmul(x, bdir, off))
                c0 = vvar(x, c0, fid + '_C0'); c1 = vvar(x, c1, fid + '_C1')
                rb = svar(x, rb, fid + '_R0'); rt = svar(x, rt, fid + '_R1')
                nd = vvar(x, d, fid + '_N')
                if is_c(off) and off.v == 0:
                    u = vvar(x, bdir, fid + '_U')
                    pts = [c0, vadd(x, c0, vmul(x, u, rb)), vadd(x, c1, vmul(x, u, rt)), c1]
                    pts = [vvar(x, p_, f'{fid}_Q{i}') for i, p_ in enumerate(pts)]
                    ops.append(Op('SHAFT', neg_, id=fid, src=gi, prof='POLY', pts=pts, n=vvar(x, vcross(x, nd, u), fid + '_PN'),
                                  ax_o=c0, ax_d=nd, ang=C(360.0), shape='SNOUT', r0=rb, r1=rt))
                else:
                    ops.append(Op('LOFT', neg_, id=fid, src=gi, c0=c0, c1=c1, n=nd, r0=rb, r1=rt, shape='SNOUT'))
            elif bt in ('SCTORUS', 'SRTORUS'):
                oa, da = o_of('PAAX'); ob, db = o_of('PBAX')
                cc, ax, st, sw, R = sym_torus(x, oa, da, ob, db)
                cc = vvar(x, cc, fid + '_C'); ax = vvar(x, ax, fid + '_A'); st = vvar(x, st, fid + '_S')
                sw = svar(x, sw, fid + '_ANG')
                pa = vvar(x, vadd(x, cc, vmul(x, st, R)), fid + '_P')
                tn = vvar(x, vcross(x, ax, st), fid + '_N')            # profile plane normal = tangent at the start
                if bt == 'SCTORUS':
                    r = div(x, snum(a.get('PDIA'), c, x), C(2)); r = svar(x, r, fid + '_R')
                    ops.append(Op('SHAFT', neg_, id=fid, src=gi, prof='CIRCLE', c=pa, n=tn, r=r, ax_o=cc, ax_d=ax, ang=sw, shape='CTORUS', R=R, st=st))
                else:
                    wv = snum(a.get('PDIA'), c, x); hv = snum(a.get('PHEI'), c, x)
                    hw, hh = div(x, wv, C(2)), div(x, hv, C(2))
                    pts = [vadd(x, vadd(x, pa, vmul(x, st, sx)), vmul(x, ax, sz)) for sx, sz in
                           ((neg(x, hw), neg(x, hh)), (hw, neg(x, hh)), (hw, hh), (neg(x, hw), hh))]
                    pts = [vvar(x, p_, f'{fid}_Q{i}') for i, p_ in enumerate(pts)]
                    ops.append(Op('SHAFT', neg_, id=fid, src=gi, prof='POLY', pts=pts, n=tn, ax_o=cc, ax_d=ax, ang=sw, shape='RTORUS', R=R, st=st,
                                  w=svar(x, wv, fid + '_W'), hh=svar(x, hv, fid + '_H')))
            elif bt in ('SDSH', 'SSPHERE'):
                o, d = o_of('PAXI')
                base = vadd(x, o, vmul(x, d, snum(a.get('PDIS'), c, x, 0.0)))
                rad = div(x, snum(a.get('PDIA'), c, x), C(2))
                if bt == 'SSPHERE':
                    ops.append(Op('SPHERE', neg_, id=fid, src=gi, c=vvar(x, base, fid + '_C'), n=vconst((0.0, 0.0, 1.0)),
                                  r=svar(x, rad, fid + '_R'), lat0=C(-90.0), lat1=C(90.0), shape='SPHERE'))
                else:
                    h = snum(a.get('PHEI'), c, x); kr = snum(a.get('PRAD'), c, x, 0.0)
                    if h.v < 0 or not is_c(h):
                        sg = div(x, h, ABS(x, h)) if not is_c(h) else C(-1.0 if h.v < 0 else 1.0)
                        d = vmul(x, d, sg); h = ABS(x, h)
                    if h.v <= 1e-9: raise P.Degenerate('dish height 0')
                    Rs = x.var(div(x, add(x, mul(x, rad, rad), mul(x, h, h)), mul(x, C(2), h)), fid + '_RS')
                    cen = vvar(x, vadd(x, base, vmul(x, d, sub(x, h, Rs))), fid + '_C')
                    lat0 = x.var(sub(x, C(90.0), ACOSD(x, div(x, sub(x, Rs, h), Rs))), fid + '_LAT')
                    ops.append(Op('SPHERE', neg_, id=fid, src=gi, c=cen, n=vvar(x, d, fid + '_N'), r=Rs, lat0=lat0, lat1=C(90.0), shape='DISH',
                                  base=vvar(x, base, fid + '_B'), h=svar(x, h, fid + '_H'), a=svar(x, rad, fid + '_A'), kr=kr))
                    if kr.v > 0: x.struct.append('dishKnuckle')
            elif bt == 'SBOX':
                cen = (snum(a.get('PX'), c, x, 0.0), snum(a.get('PY'), c, x, 0.0), snum(a.get('PZ'), c, x, 0.0))
                lx, ly, lz = (ABS(x, snum(a.get(k), c, x)) for k in ('PXLE', 'PYLE', 'PZLE'))
                hx, hy, hz = div(x, lx, C(2)), div(x, ly, C(2)), div(x, lz, C(2))
                z0 = sub(x, cen[2], hz)
                pts = [(add(x, cen[0], sx), add(x, cen[1], sy), z0) for sx, sy in ((neg(x, hx), neg(x, hy)), (hx, neg(x, hy)), (hx, hy), (neg(x, hx), hy))]
                pts = [vvar(x, p_, f'{fid}_Q{i}') for i, p_ in enumerate(pts)]
                ops.append(Op('PAD', neg_, id=fid, src=gi, prof='POLY', pts=pts, n=vconst((0.0, 0.0, 1.0)), dir=None,
                              len=svar(x, lz, fid + '_L'), shape='BOX'))
            elif bt == 'LPYRAMID':
                o, A = o_of('PAAX')
                B = sdir(a['PBAX']['d'], c, x, ppts)[1] if 'PBAX' in a else vperp(x, A)
                B = vunit(x, vsub(x, B, vmul(x, A, vdot(x, B, A))))
                Cv = sdir(a['PCAX']['d'], c, x, ppts)[1] if 'PCAX' in a else vcross(x, A, B)
                Cv = vunit(x, vsub(x, vsub(x, Cv, vmul(x, A, vdot(x, Cv, A))), vmul(x, B, vdot(x, Cv, B))))
                bdi, tdi, bB, cB, bT, cT, bof, cof = (snum(a.get(k), c, x, 0.0) for k in ('PBDI', 'PTDI', 'PBBT', 'PCBT', 'PBTP', 'PCTP', 'PBOF', 'PCOF'))
                cb = vadd(x, o, vmul(x, A, bdi)); ct = vadd(x, vadd(x, vadd(x, o, vmul(x, A, tdi)), vmul(x, B, bof)), vmul(x, Cv, cof))
                def rect(cn, bl, cl, tag):
                    hb, hc = div(x, bl, C(2)), div(x, cl, C(2))
                    return [vvar(x, vadd(x, vadd(x, cn, vmul(x, B, sb)), vmul(x, Cv, sc)), f'{fid}_{tag}{i}') for i, (sb, sc) in
                            enumerate(((neg(x, hb), neg(x, hc)), (hb, neg(x, hc)), (hb, hc), (neg(x, hb), hc)))]
                ops.append(Op('LOFT', neg_, id=fid, src=gi, prof='POLY', lo=rect(cb, bB, cB, 'L'), hi=rect(ct, bT, cT, 'H'), n=vvar(x, A, fid + '_N'), shape='PYR',
                              pyr=(o, A, B, Cv, (bdi, tdi, bB, cB, bT, cT, bof, cof))))
            elif bt in ('SEXTRUSION', 'SREVOLUTION'):
                org = (snum(a.get('PX'), c, x, 0.0), snum(a.get('PY'), c, x, 0.0), snum(a.get('PZ'), c, x, 0.0))
                Z = sdir_of(a, 'PAAX', c, x, ppts)[1]
                Xv = sdir(a['PBAX']['d'], c, x, ppts)[1] if 'PBAX' in a else vperp(x, Z)
                Xv = vsub(x, Xv, vmul(x, Z, vdot(x, Xv, Z)))
                Xv = vunit(x, Xv) if math.sqrt(sum(q.v * q.v for q in Xv)) > 1e-9 else vperp(x, Z)
                loops = [k for k in gnode.get('k', []) if k['type'] == 'SLOOP']
                if not loops: raise P.EvalError('no SLOOP')
                prof = [(snum(v['a'].get('PX'), c, x, 0.0), snum(v['a'].get('PY'), c, x, 0.0), snum(v['a'].get('PRAD'), c, x, 0.0))
                        for v in loops[0].get('k', []) if v['type'] == 'SVERTEX']
                if len(prof) < 3: raise P.EvalError('profile with < 3 vertices')
                Z = vvar(x, Z, fid + '_Z'); Xv = vvar(x, Xv, fid + '_X')
                if bt == 'SEXTRUSION':
                    h = snum(a.get('PHEI'), c, x)
                    if h.v < 0 or not is_c(h):
                        org = vadd(x, org, vmul(x, Z, MIN(x, h, C(0.0)))); h = ABS(x, h)
                    Y = vvar(x, vcross(x, Z, Xv), fid + '_Y')
                    pts = [vvar(x, vadd(x, org, vadd(x, vmul(x, Xv, px), vmul(x, Y, py))), f'{fid}_Q{i}') for i, (px, py, _) in enumerate(prof)]
                    rads = [svar(x, r_, f'{fid}_RAD{i}') for i, (_, _, r_) in enumerate(prof)]
                    ops.append(Op('PAD', neg_, id=fid, src=gi, prof='POLY', pts=pts, rads=rads, n=Z, dir=None,
                                  len=svar(x, h, fid + '_L'), shape='EXTR', o=vvar(x, org, fid + '_O'), X=Xv, loc=[(px, py, r_) for px, py, r_ in prof]))
                else:
                    pts = [vvar(x, vadd(x, org, vadd(x, vmul(x, Xv, px), vmul(x, Z, py))), f'{fid}_Q{i}') for i, (px, py, _) in enumerate(prof)]
                    rads = [svar(x, r_, f'{fid}_RAD{i}') for i, (_, _, r_) in enumerate(prof)]
                    ang = snum(a.get('PANG'), c, x, 360.0)
                    ops.append(Op('SHAFT', neg_, id=fid, src=gi, prof='POLY', pts=pts, rads=rads, n=vvar(x, vcross(x, Z, Xv), fid + '_PN'),
                                  ax_o=vvar(x, org, fid + '_O'), ax_d=Z, ang=svar(x, ang, fid + '_ANG'), shape='REV', X=Xv,
                                  loc=[(px, py, r_) for px, py, r_ in prof]))
            else:
                errors.append(f'{t}: primitive not supported')
        except P.Degenerate as e:
            del x.vars[mark[0]:]; x.n = mark[1]; x.cache = mark[2]; del x.struct[mark[3]:]
            ops.append(('SKIP', t, f'zero size ({e})'))
        except (P.EvalError, ZeroDivisionError, ValueError, OverflowError) as e:
            del x.vars[mark[0]:]; x.n = mark[1]; x.cache = mark[2]; del x.struct[mark[3]:]
            errors.append(f'{t}: {e}')
    return ops, errors

# ------------------------------------------------------------------ driver + text
def compile_row(T, cat, row):
    texts = {int(k): v for k, v in cat['texts'].items()}
    para = row['para']
    des = P.default_design(texts, para, None)
    dt = T['sets'].get(row['dt']); rp = {k: v['t'] for k, v in (dt or {}).get('rpro', {}).items()}
    c = P.Ctx(para, des, rp); x = Ctx(); x.used_ipar = set(); x.struct = []
    pt, gm = T['sets'].get(row['pt']), T['sets'].get(row['gm'])
    errs = []
    if pt is None: errs.append('PTSET not found')
    if gm is None: errs.append('GMSET not found')
    ppts, order, e1 = sppoints(pt, c, x) if pt else ({}, [], [])
    ops, e2 = build_ops(gm, c, x, ppts) if gm else ([], [])
    return dict(row=row, cat=cat, para=para, design=des, x=x, ppts=ppts, order=order, ops=ops, errors=errs + e1 + e2)

def fmtv(a): return a.t if a.p == 9 else f'({a.t})'
def vtxt(v): return ','.join(fmtv(q) for q in v)
def f6(v):
    s = '%.6f' % v
    return '0.000000' if s == '-0.000000' else s

def script(res):
    L = ['BUILD 1', f"COMP {res['row']['name']} {res['cat']['cat']} {res['row']['gtyp']}"]
    for k, v in enumerate(res['para'], 1):
        L.append(f'PARAM PARA{k} STRING {v}' if isinstance(v, str) else f'PARAM PARA{k} REAL {g(v)}')
    L.append(f"PARAM ANGL REAL {g(res['design']['ANGL'])}")
    L.append(f"PARAM DDRADIUS REAL {g(res['design']['RADI'])}")
    for k in sorted(res['x'].used_ipar): L.append(f'PARAM IPAR{k} REAL 0')
    for name, kind, v, t in res['x'].vars: L.append(f'VAR {name} {kind} {f6(v)} {t}')
    for n in res['order']:
        p = res['ppts'][n]
        L.append(f"AXIS P{n} {p['conn'] or '-'} {g(p['bore'])} {vtxt(p['pos'])} {vtxt(p['dir'])}")
    for o in res['ops']:
        if isinstance(o, tuple): L.append(f'SKIP {o[1]} {o[2]}'); continue
        kv = []
        for k, v in o.kw.items():
            if k in ('src', 'loc', 'kr', 'pyr') or v is None: continue
            if isinstance(v, Sym): kv.append(f'{k}={fmtv(v)}')
            elif isinstance(v, str): kv.append(f'{k}={v}')
            elif isinstance(v, tuple): kv.append(f'{k}={vtxt(v)}')
            elif isinstance(v, list):
                kv.append(f'{k}=' + ';'.join(vtxt(q) if isinstance(q, tuple) else fmtv(q) for q in v))
        L.append(f'OP {o.kind} {o.kw["id"]} {int(o.neg)} ' + ' '.join(kv[1:] if kv[0].startswith('id=') else kv))
    for e in res['errors']: L.append(f'ERROR {e}')
    L.append('END')
    return L

# ------------------------------------------------------------------ replay: formulas -> numbers -> Feature Plan (validation)
DEG = math.pi / 180
def to_py(t):
    t = re.sub(r'\bif (.+?) then (.+?) else (.+)$', r'((\2) if (\1) else (\3))', t)
    t = t.replace('1deg', 'DEG').replace('<>', '!=')
    return t
def replay_env(res, para_over=None, design_over=None):
    env = {'sin': math.sin, 'cos': math.cos, 'tan': math.tan, 'asin': math.asin, 'acos': math.acos, 'atan': math.atan, 'sqrt': math.sqrt,
           'abs': abs, 'int': lambda v: float(int(v)), 'round': lambda v: float(round(v)), 'max': max, 'min': min, 'atan2': math.atan2, 'DEG': DEG}
    para = para_over or res['para']
    for k, v in enumerate(para, 1): env[f'PARA{k}'] = v
    des = design_over or res['design']
    env['ANGL'] = des['ANGL']; env['DDRADIUS'] = des['RADI']
    for k in range(1, 10): env[f'IPAR{k}'] = 0.0
    for name, kind, v, t in res['x'].vars:
        env[name] = float(eval(to_py(t), {'__builtins__': {}}, env))
    return env

def op_to_feat(o, val):
    """operation (+ value function) -> canonical feature tuple of paragon.py (for the dump comparison)"""
    if isinstance(o, tuple): return ('SKIP',) + o[1:]
    k = o.kw; sh = k.get('shape'); VV = lambda v: tuple(val(q) for q in v)
    if o.kind == 'PAD' and k['prof'] == 'CIRCLE':
        return ('CYL', o.neg, VV(k['c']), VV(k['n']), val(k['len']), val(k['r']))
    if sh == 'SNOUT':
        c0 = VV(k['c0'] if 'c0' in k else k['pts'][0]); c1 = VV(k['c1'] if 'c1' in k else k['pts'][3])
        n = VV(k['n'] if o.kind == 'LOFT' else k['ax_d'])
        v = P.vsub(c1, c0); h = P.vdot(v, n)
        if h < 0: n, h = P.vmul(n, -1), -h
        return ('SNOUT', o.neg, c0, n, h, val(k['r0']), val(k['r1']), P.vsub(v, P.vmul(n, h)))
    if sh in ('CTORUS', 'RTORUS'):
        t = (sh, o.neg, VV(k['ax_o']), VV(k['ax_d']), VV(k['st']), val(k['ang']), val(k['R']))
        return t + ((val(k['r']),) if sh == 'CTORUS' else (val(k['w']), val(k['hh'])))
    if sh == 'SPHERE': return ('SPHERE', o.neg, VV(k['c']), val(k['r']))
    if sh == 'DISH': return ('DISH', o.neg, VV(k['base']), VV(k['n']), val(k['h']), val(k['a']), val(k['kr']))
    if sh == 'BOX':
        q = [VV(p_) for p_ in k['pts']]; Lz = val(k['len'])
        return ('BOX', o.neg, ((q[0][0] + q[2][0]) / 2, (q[0][1] + q[2][1]) / 2, q[0][2] + Lz / 2), abs(q[1][0] - q[0][0]), abs(q[2][1] - q[1][1]), Lz)
    if sh == 'PYR':
        o_, A, B_, C_, vv = k['pyr']
        return ('PYR', o.neg, VV(o_), VV(A), VV(B_), VV(C_)) + tuple(val(q) for q in vv)
    if sh == 'EXTR': return ('EXTR', o.neg, VV(k['o']), VV(k['n']), VV(k['X']), val(k['len']), [(val(a), val(b), val(r)) for a, b, r in k['loc']])
    if sh == 'REV': return ('REV', o.neg, VV(k['ax_o']), VV(k['ax_d']), VV(k['X']), val(k['ang']), [(val(a), val(b), val(r)) for a, b, r in k['loc']])
    raise ValueError(sh)

def pyr_corners(f):
    o, A, B, C_ = f[2], f[3], f[4], f[5]; bdi, tdi, bB, cB, bT, cT, bof, cof = f[6:14]
    cb = P.vadd(o, P.vmul(A, bdi)); ct = P.vadd(P.vadd(P.vadd(o, P.vmul(A, tdi)), P.vmul(B, bof)), P.vmul(C_, cof))
    R = lambda cn, bl, cl: [P.vadd(P.vadd(cn, P.vmul(B, sb * bl / 2)), P.vmul(C_, sc * cl / 2)) for sb, sc in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    return ('PYRC', f[1], R(cb, bB, cB), R(ct, bT, cT))

def feat_text(f):
    if f[0] == 'PYRC': return 'PYRC%s %s' % (' NEG' if f[1] else '', ' '.join(P.fv(p) for p in f[2] + f[3]))
    return P.dump_feature(f)

def eval_text(t, env): return float(eval(to_py(t), {'__builtins__': {}}, env))

if __name__ == '__main__':
    T = json.load(open(sys.argv[1]))
    cat = next(c for c in T['cats'] if sys.argv[2] in c['file'])
    res = compile_row(T, cat, cat['rows'][int(sys.argv[3]) if len(sys.argv) > 3 else 0])
    print('\n'.join(script(res)))
