#!/usr/bin/env python3
"""
paragon.py  (HWO Catalogue Migration v02: expression AST + CATIA formula export) - AVEVA Paragon catalogue DATAL -> neutral Feature Plan

Reference implementation (the C++ core HWOCataPlan must produce the same dump byte for byte).

  python3 paragon.py <datal.txt|folder> [--dump out.plan] [--report out.csv] [--angle 90]

Feature Plan per SCOMPONENT (component frame, mm, degrees):
  PORT   n  pos  dir  conn  bore            P-points with a connection code (piping ports)
  PPT    n  pos  dir                        other P-points (construction)
  CYL    base axis height radius            SCYLINDER / LCYLINDER  (NEG flag for NSCYLINDER)
  SNOUT  base axis height rBottom rTop offset(vec)      LSNOUT (POFF along PBAX)
  CTORUS center axis start sweep R r        SCTORUS (circular section)
  RTORUS center axis start sweep R width height          SRTORUS (rectangular section)
  DISH   base axis height radius knuckle    SDSH
  SPHERE center radius                      SSPHERE
  BOX    center lx ly lz                    SBOX (component axes)
  PYR    base A B C dBottom dTop bB cB bT cT offB offC  LPYRAMID
  EXTR   origin Z X height  n (x y rad)*n   SEXTRUSION (+SLOOP/SVERTEX)
  REV    origin axis X angle n (x y rad)*n SREVOLUTION
  SKIP   type reason                        excluded primitive (centreline marker, symbol line ...)
Representation rule: a primitive is solid geometry when TUFL true, or when it is neither
centreline-only (CLFL without TUFL) nor OBST 0 without TUFL. LINE = drawing symbol (never solid).
Design-time values (not in the catalogue): ANGL / DDANGLE (default --angle, else PARA titled
'...Angle'), DDRADIUS (default 1.5 x PARA[2]), DESP[n] = 0, IPAR[n] = 0 (insulation).
"""
import math, os, re, sys, csv, argparse, collections
from collections import OrderedDict

# ------------------------------------------------------------------ DATAL blocks
class Node:
    __slots__ = ('type', 'name', 'attrs', 'kids', 'file')
    def __init__(s, t, n, f): s.type, s.name, s.attrs, s.kids, s.file = t, n, [], [], f
    def get(s, k, d=None):
        for kk, v in s.attrs:
            if kk == k: return v
        return d

def parse_datal(path):
    """returns (list of top-level nodes, dict OLD name -> attrs)"""
    lines = open(path, encoding='latin-1').read().replace('\r', '').split('\n')
    root = Node('ROOT', '', path); stack = [root]; old = OrderedDict(); cur_old = None; i = 0
    while i < len(lines):
        l = lines[i].strip(); i += 1
        if not l or l.startswith('INPUT '): continue
        m = re.match(r'NEW (\w+)\s*(/\S+)?\s*$', l)
        if m:
            n = Node(m.group(1), m.group(2) or '', path); stack[-1].kids.append(n); stack.append(n); cur_old = None; continue
        m = re.match(r'OLD (\w+)\s+(/\S+)', l)
        if m: cur_old = old.setdefault(m.group(2), OrderedDict()); continue
        if l == 'END':
            if len(stack) > 1: stack.pop()
            cur_old = None if len(stack) == 1 and cur_old is None else cur_old
            continue
        # continuation: '$' at end, or unbalanced parentheses
        while (l.endswith('$') or l.count('(') > l.count(')')) and i < len(lines):
            nxt = lines[i].strip(); i += 1
            l = (l[:-1].rstrip() if l.endswith('$') else l) + ' ' + nxt
        k, _, v = l.partition(' ')
        if cur_old is not None and len(stack) == 1: cur_old[k] = v.strip()
        else: stack[-1].attrs.append((k, v.strip()))
    return root.kids, old

# ------------------------------------------------------------------ expressions
TOK = re.compile(r"\s*(?:(?P<num>\d+\.?\d*(?:[eE][-+]?\d+)?|\.\d+)(?P<unit>mm|degree|deg)?|(?P<id>:?[A-Za-z_][A-Za-z_0-9]*)|(?P<op>\[|\]|\(|\)|,|\+|-|\*|/))")

class EvalError(Exception): pass
class Degenerate(EvalError): pass      # zero-size geometry for this size: AVEVA draws nothing -> SKIP

def tokenize(s):
    out, pos = [], 0
    s = s.strip()
    if s.lower() == 'unset': s = 'UNSET'
    while pos < len(s):
        m = TOK.match(s, pos)
        if not m or m.end() == pos: raise EvalError(f'bad token at {s[pos:pos+12]!r}')
        pos = m.end()
        if m.group('num') is not None: out.append(('n', float(m.group('num'))))
        elif m.group('id'): out.append(('i', m.group('id').upper() if not m.group('id').startswith(':') else m.group('id')))
        else: out.append(('o', m.group('op')))
    return out

class Ctx:
    def __init__(s, para, design, rpro=None):
        s.para, s.design, s.rpro = para, design, rpro or {}
    def P(s, n):
        if n < 1 or n > len(s.para): raise EvalError(f'PARA[{n}] not set')
        v = s.para[n - 1]
        return v

CMP = ('EQ', 'NE', 'GT', 'LT', 'GE', 'LE')

class AstParser:
    """DATAL expression -> AST (JSON-friendly lists). The same AST is evaluated here, in the JS
    preview and in the C++ core, and is translated to CATIA formula text (catia_formula)."""
    def __init__(s, toks): s.t, s.i = toks, 0
    def peek(s, k=0): return s.t[s.i + k] if s.i + k < len(s.t) else (None, None)
    def take(s): tok = s.peek(); s.i += 1; return tok
    def expect(s, v):
        t = s.take()
        if t[1] != v: raise EvalError(f'expected {v} got {t[1]}')
    def expr(s):
        a = s.add(); t = s.peek()
        if t[0] == 'i' and t[1] in CMP:
            s.take(); return ['cmp', t[1], a, s.add()]
        return a
    def add(s):
        a = s.mul()
        while s.peek()[1] in ('+', '-'):
            op = s.take()[1]; a = ['bin', op, a, s.mul()]
        return a
    def mul(s):
        a = s.unary()
        while s.peek()[1] in ('*', '/', 'TIMES'):
            op = s.take()[1]; a = ['bin', '/' if op == '/' else '*', a, s.unary()]
        return a
    def unary(s):
        if s.peek()[1] == '-': s.take(); return ['neg', s.unary()]
        if s.peek()[1] == '+': s.take(); return ['pos', s.unary()]
        return s.primary()
    def index(s):
        s.expect('['); v = s.expr(); s.expect(']'); return v
    def primary(s):
        kind, v = s.take()
        if kind == 'n': return ['n', v]
        if v == '(':
            r = s.expr(); s.expect(')'); return r
        if kind != 'i': raise EvalError(f'unexpected {v!r}')
        if v == 'ATTRIB':
            _, a = s.take()
            if a == 'PARA': return ['para', s.index()]
            if a == 'IPAR': return ['ipar', s.index()]
            if a == 'DESP': return ['desp', s.index()]
            if a in ('ANGL', 'DDANGLE'): return ['angl']
            if a in ('RADI', 'DDRADIUS'): return ['radi']
            if a == 'RPRO': _, key = s.take(); return ['rpro', key]
            raise EvalError(f'ATTRIB {a} not supported')
        if v == 'PARAM': return ['para', s.primary()]
        if v in ('IPARAM', 'IPAR'): return ['ipar', s.primary()]
        if v in ('DESP', 'DESIGN'): return ['desp', s.primary()]
        if v == 'DDANGLE': return ['angl']
        if v == 'DDRADIUS': return ['radi']
        if v == 'DDHEIGHT': return ['heig']
        if v == 'UNSET' and s.peek()[1] != '(': return ['n', 0.0]          # 'PX unset' = default 0 [E]
        if v == 'UNSET':
            s.expect('('); depth = 1
            while depth:
                t = s.take()[1]
                if t is None: raise EvalError('unbalanced UNSET(')
                depth += (t == '(') - (t == ')')
            return ['bool', False]                                          # user attribute assumed set
        if v in ('TRUE', 'FALSE'): return ['bool', v == 'TRUE']
        if v in ('SUM', 'TANF', 'DIFFERENCE', 'PRODUCT', 'QUOTIENT'): return ['fn', v, s.unary(), s.unary()]
        if v in ('TWICE', 'HALF', 'NEGATE'): return ['fn', v, s.unary()]
        if v in ('SIN', 'COS', 'TAN', 'ASIN', 'ACOS', 'ATAN', 'SQRT', 'ABS', 'INT', 'NINT'):
            s.expect('('); a = s.expr(); s.expect(')'); return ['fn', v, a]
        if v in ('POW', 'ATANT', 'MAX', 'MIN'):
            s.expect('('); a = s.expr(); s.expect(','); b = s.expr(); s.expect(')'); return ['fn', v, a, b]
        if v == 'IFTRUE':
            s.expect('('); c = s.expr(); s.expect(','); a = s.expr(); s.expect(','); b = s.expr(); s.expect(')')
            return ['if', c, a, b]
        raise EvalError(f'unknown word {v}')

_AST = {}
def ast_of(text):
    """cached parse; a parse failure is cached as ['err', msg] and raised on evaluation"""
    if text not in _AST:
        try:
            p = AstParser(tokenize(text)); v = p.expr()
            if p.i != len(p.t): raise EvalError(f'trailing tokens in {text!r}')
            _AST[text] = v
        except EvalError as e:
            _AST[text] = ['err', str(e)]
    return _AST[text]

def _num(v):
    if isinstance(v, str):
        try: return float(v)
        except ValueError: raise EvalError(f'non-numeric value {v!r}')
    return v

def ev(n, c):
    t = n[0]
    if t == 'n': return n[1]
    if t == 'err': raise EvalError(n[1])
    if t == 'para': return c.P(int(round(_num(ev(n[1], c)))))
    if t in ('ipar', 'desp'): ev(n[1], c); return 0.0
    if t == 'angl': return c.design['ANGL']
    if t == 'radi': return c.design['RADI']
    if t == 'heig': return c.design.get('HEIG', 0.0)
    if t == 'bool': return n[1]
    if t == 'rpro':
        if n[1] not in c.rpro: raise EvalError(f'RPRO {n[1]} not in DTSET')
        return ev(ast_of(c.rpro[n[1]]), c)
    if t == 'neg': return -_num(ev(n[1], c))
    if t == 'pos': return _num(ev(n[1], c))
    if t == 'bin':
        a = _num(ev(n[2], c)); b = _num(ev(n[3], c))
        if n[1] == '+': return a + b
        if n[1] == '-': return a - b
        if n[1] == '*': return a * b
        if b == 0: raise EvalError('division by zero')
        return a / b
    if t == 'cmp':
        a, b = ev(n[2], c), ev(n[3], c)
        if n[1] == 'EQ': return a == b
        if n[1] == 'NE': return a != b
        a, b = _num(a), _num(b)
        return {'GT': a > b, 'LT': a < b, 'GE': a >= b, 'LE': a <= b}[n[1]]
    if t == 'if':
        cnd, a, b = ev(n[1], c), ev(n[2], c), ev(n[3], c)     # eager, like the v01 evaluator
        return a if cnd else b
    if t == 'fn':
        f = n[1]; args = [_num(ev(x, c)) for x in n[2:]]; a = args[0]
        if f == 'SUM': return a + args[1]
        if f == 'DIFFERENCE': return a - args[1]
        if f == 'PRODUCT': return a * args[1]
        if f == 'QUOTIENT': return a / args[1]
        if f == 'TANF': return a * math.tan(math.radians(args[1]) / 2)
        if f == 'TWICE': return 2 * a
        if f == 'HALF': return a / 2
        if f == 'NEGATE': return -a
        if f == 'SIN': return math.sin(math.radians(a))
        if f == 'COS': return math.cos(math.radians(a))
        if f == 'TAN': return math.tan(math.radians(a))
        if f == 'ASIN': return math.degrees(math.asin(a))
        if f == 'ACOS': return math.degrees(math.acos(a))
        if f == 'ATAN': return math.degrees(math.atan(a))
        if f == 'SQRT':
            if a < 0: raise EvalError('sqrt of negative')
            return math.sqrt(a)
        if f == 'ABS': return abs(a)
        if f == 'INT': return float(int(a))
        if f == 'NINT': return float(round(a))
        if f == 'POW': return a ** args[1]
        if f == 'ATANT': return math.degrees(math.atan2(a, args[1]))
        if f == 'MAX': return max(a, args[1])
        if f == 'MIN': return min(a, args[1])
    raise EvalError(f'bad node {t}')

# ---------------- CATIA Knowledgeware text (parameters are Real, values in mm / degree)
_PREC = {'cmp': 1, '+': 2, '-': 2, '*': 3, '/': 3, 'neg': 4}
def _g(v):
    s = '%.10g' % v
    return s
def catia_formula(n, rpro=None, flags=None):
    """-> (text, precedence). flags collects 'rule' (needs a CATIA Rule) and 'E' (function mapping to verify)"""
    flags = flags if flags is not None else set()
    def sub(x, p, right=False):
        txt, q = catia_formula(x, rpro, flags)
        return f'({txt})' if q < p or (right and q == p) else txt
    t = n[0]
    if t == 'n': return _g(n[1]), 9
    if t == 'err': flags.add('err'); return f'<{n[1]}>', 9
    if t in ('para', 'ipar', 'desp'):
        k = n[1]
        if k[0] != 'n': flags.add('err'); return f'{t.upper()}[?]', 9
        return f'{ {"para": "PARA", "ipar": "IPAR", "desp": "DESP"}[t] }{int(k[1])}', 9
    if t == 'angl': return 'ANGL', 9
    if t == 'radi': return 'DDRADIUS', 9
    if t == 'heig': return 'DDHEIGHT', 9
    if t == 'bool': return ('true' if n[1] else 'false'), 9
    if t == 'rpro':
        if rpro and n[1] in rpro: return catia_formula(ast_of(rpro[n[1]]), rpro, flags)
        return f'RPRO_{n[1]}', 9
    if t == 'neg': return '-' + sub(n[1], 4), 4
    if t == 'pos': return catia_formula(n[1], rpro, flags)
    if t == 'bin':
        p = _PREC[n[1]]; return f'{sub(n[2], p)} {n[1]} {sub(n[3], p, True)}', p
    if t == 'cmp':
        op = {'EQ': '==', 'NE': '<>', 'GT': '>', 'LT': '<', 'GE': '>=', 'LE': '<='}[n[1]]
        return f'{sub(n[2], 2)} {op} {sub(n[3], 2)}', 1
    if t == 'if':
        flags.add('rule')
        c, _ = catia_formula(n[1], rpro, flags); a, _ = catia_formula(n[2], rpro, flags); b, _ = catia_formula(n[3], rpro, flags)
        return f'if {c} then {a} else {b}', 0
    if t == 'fn':
        f = n[1]; A = lambda i, p=0: sub(n[2 + i], p)
        if f == 'SUM': return f'{A(0, 2)} + {A(1, 3)}', 2
        if f == 'DIFFERENCE': return f'{A(0, 2)} - {A(1, 3)}', 2
        if f == 'PRODUCT': return f'{A(0, 3)} * {A(1, 4)}', 3
        if f == 'QUOTIENT': return f'{A(0, 3)} / {A(1, 4)}', 3
        if f == 'TANF': return f'{A(0, 3)} * tan({A(1, 3)} * 1deg / 2)', 3
        if f == 'TWICE': return f'2 * {A(0, 4)}', 3
        if f == 'HALF': return f'{A(0, 3)} / 2', 3
        if f == 'NEGATE': return f'-{A(0, 4)}', 4
        if f in ('SIN', 'COS', 'TAN'): return f'{f.lower()}({A(0, 3)} * 1deg)', 9
        if f in ('ASIN', 'ACOS', 'ATAN'): return f'{f.lower()}({A(0)}) / 1deg', 3
        if f in ('SQRT', 'ABS', 'INT'): return f'{f.lower()}({A(0)})', 9
        if f == 'NINT': flags.add('E'); return f'round({A(0)})', 9
        if f == 'POW': return f'{A(0, 5)} ** {A(1, 5)}', 4
        if f == 'ATANT': flags.add('E'); return f'atan2({A(0)}, {A(1)}) / 1deg', 3
        if f in ('MAX', 'MIN'): return f'{f.lower()}({A(0)}, {A(1)})', 9
    return f'<{t}>', 9

def evaluate(text, ctx):
    if text is None: raise EvalError('missing value')
    return ev(ast_of(text), ctx)

def evalnum(text, ctx, default=None):
    if text is None:
        if default is None: raise EvalError('missing value')
        return default
    v = evaluate(text, ctx)
    if isinstance(v, bool): return 1.0 if v else 0.0
    if isinstance(v, str):
        try: return float(v)
        except ValueError: raise EvalError(f'non-numeric {v!r}')
    return float(v)

# ------------------------------------------------------------------ vectors
def vadd(a, b): return (a[0]+b[0], a[1]+b[1], a[2]+b[2])
def vsub(a, b): return (a[0]-b[0], a[1]-b[1], a[2]-b[2])
def vmul(a, s): return (a[0]*s, a[1]*s, a[2]*s)
def vdot(a, b): return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
def vcross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def vlen(a): return math.sqrt(vdot(a, a))
def vunit(a):
    l = vlen(a)
    if l < 1e-12: raise EvalError('zero-length direction')
    return vmul(a, 1.0 / l)
def perp(a):
    """a unit vector perpendicular to a (deterministic)"""
    t = (0.0, 0.0, 1.0) if abs(a[2]) < 0.9 else (1.0, 0.0, 0.0)
    return vunit(vcross(t, a))

AXV = {'X': (1.0, 0.0, 0.0), 'Y': (0.0, 1.0, 0.0), 'Z': (0.0, 0.0, 1.0),
       'E': (1.0, 0.0, 0.0), 'N': (0.0, 1.0, 0.0), 'U': (0.0, 0.0, 1.0),
       'W': (-1.0, 0.0, 0.0), 'S': (0.0, -1.0, 0.0), 'D': (0.0, 0.0, -1.0)}

# ------------------------------------------------------------------ directions / axes
_DIR = {}
def dir_ast(text):
    """direction text -> ['ft', a, b] | ['pp', n, neg] | ['ax', [[sign, letter]...], [angle AST...]] | ['err', msg]"""
    if text in _DIR: return _DIR[text]
    try:
        s = re.sub(r'^AXIS\s+', '', text.strip())
        m = re.match(r'^FROM\s+PP\s+(\d+)\s+TO\s+PP\s+(\d+)$', s)
        if m: r = ['ft', int(m.group(1)), int(m.group(2))]
        else:
            m = re.match(r'^(-?)P(\d+)$', s)
            if m: r = ['pp', int(m.group(2)), bool(m.group(1))]
            else:
                m = re.match(r'^(-?[XYZENUWSD])(\d+\.?\d*)(-?[XYZENUWSD])$', s)
                if m: s = f'{m.group(1)} ( {m.group(2)} ) {m.group(3)}'
                toks = tokenize(s); p = AstParser(toks); axes, angles = [], []
                def axis():
                    sign = 1
                    if p.peek()[1] == '-': p.take(); sign = -1
                    k, v = p.take()
                    if k != 'i' or v not in AXV: raise EvalError(f'bad axis in {text!r}')
                    return [sign, v]
                axes.append(axis())
                while p.i < len(toks):
                    if p.peek()[1] == '(':
                        p.take(); ang = p.expr(); p.expect(')')
                    else:
                        ang = p.unary()
                    angles.append(ang); axes.append(axis())
                r = ['ax', axes, angles]
    except EvalError as e:
        r = ['err', str(e)]
    _DIR[text] = r
    return r

def eval_dir(d, ctx, ppts, text=''):
    """-> (origin or None, unit dir). origin = P-point position when the axis is a P-point."""
    t = d[0]
    if t == 'err': raise EvalError(d[1])
    if t == 'ft':
        a, b = d[1], d[2]
        if a not in ppts or b not in ppts: raise EvalError(f'P-point {a}/{b} not defined')
        v = vsub(ppts[b]['pos'], ppts[a]['pos'])
        if vlen(v) < 1e-9: raise Degenerate('FROM/TO points coincide')
        return ppts[a]['pos'], vunit(v)
    if t == 'pp':
        n = d[1]
        if n not in ppts: raise EvalError(f'P{n} not defined')
        dv = ppts[n]['dir']
        return ppts[n]['pos'], (vmul(dv, -1) if d[2] else dv)
    axes = [vmul(AXV[v], float(sg)) for sg, v in d[1]]
    dv = axes[0]
    for k, an in enumerate(d[2]):
        a = math.radians(_num(ev(an, ctx)))
        dv = vadd(vmul(dv, math.cos(a)), vmul(axes[k + 1], math.sin(a)))
    return None, vunit(dv)

def parse_direction(text, ctx, ppts):
    return eval_dir(dir_ast(text), ctx, ppts, text)

def catia_direction(d, rpro=None):
    """human/CATIA description of an axis: P-point reference, two-point line or rotated base axis"""
    t = d[0]
    if t == 'err': return f'<{d[1]}>'
    if t == 'ft': return f'Line(P{d[1]} → P{d[2]})'
    if t == 'pp': return f'{"-" if d[2] else ""}P{d[1]}.axis'
    s = ('-' if d[1][0][0] < 0 else '') + d[1][0][1]
    for k, an in enumerate(d[2]):
        txt, _ = catia_formula(an, rpro)
        ax = d[1][k + 1]
        s += f' →({txt})° {"-" if ax[0] < 0 else ""}{ax[1]}'
    return s

def pos_from(text_x, text_y, text_z, ctx):
    return (evalnum(text_x, ctx, 0.0), evalnum(text_y, ctx, 0.0), evalnum(text_z, ctx, 0.0))

def eval_ppoints(ptset, ctx, gtyp=''):
    ppts = OrderedDict(); pending = list(ptset.kids) if ptset else []; errors = []
    for _ in range(4):                       # PTPOS may reference later P-points
        rest = []
        for n in pending:
            try:
                num = int(evalnum(n.get('NUMB'), ctx))
                a = dict(n.attrs)
                if n.type == 'PTAXIS':
                    dflt = 'Y'   # PAXI omitted by the export = default Y [E] (TEE branch P3, fixed-angle ELBO P2)
                    _, d = parse_direction(a.get('PAXI', dflt), ctx, ppts)
                    pos = vmul(d, evalnum(a.get('PDIS'), ctx, 0.0))
                elif n.type == 'PTCAR':
                    pos = pos_from(a.get('PX'), a.get('PY'), a.get('PZ'), ctx)
                    _, d = parse_direction(a.get('PTCDI', 'X'), ctx, ppts)
                elif n.type == 'PTMIX':
                    pos = pos_from(a.get('PX'), a.get('PY'), a.get('PZ'), ctx)
                    _, d = parse_direction(a.get('PAXI', 'X'), ctx, ppts)
                elif n.type == 'PTPOS':
                    m = re.match(r'^PP\s+(\d+)$', a.get('PTCPOS', '').strip())
                    if not m or int(m.group(1)) not in ppts: raise EvalError('PTCPOS not resolved yet')
                    pos = ppts[int(m.group(1))]['pos']
                    try: _, d = parse_direction(a.get('PTCDI', 'X'), ctx, ppts)
                    except Degenerate: d = ppts[int(m.group(1))]['dir']      # coincident FROM/TO [E]
                else:
                    continue
                conn = a.get('PCON')
                if conn is not None and re.match(r'^PARAM\s+\d+$', conn):
                    conn = ctx.P(int(conn.split()[1]))
                conn = '' if conn in (None, 'NULL', 'unset') else str(conn)
                if isinstance(conn, str) and re.match(r'^-?\d+(\.0+)?$', conn) and float(conn) == 0: conn = ''
                bore = 0.0
                try: bore = evalnum(a.get('PBOR'), ctx, 0.0)
                except EvalError: bore = 0.0
                ppts[num] = dict(pos=pos, dir=d, conn=str(conn), bore=bore, type=n.type)
            except EvalError as e:
                rest.append((n, str(e)))
        if not rest: return ppts, errors
        if len(rest) == len(pending): break
        pending = [n for n, _m in rest]
    errors = [f'{n.type} {n.get("NUMB")}: {msg}' for n, msg in rest]
    return ppts, errors

# ------------------------------------------------------------------ primitives -> features
def is_solid(a):
    tufl = a.get('TUFL', '').lower() == 'true'
    clfl = a.get('CLFL', '').lower() == 'true'
    obst = a.get('OBST')
    if tufl: return True
    if clfl: return False
    if obst is not None and obst.strip() == '0': return False
    return True

def axis_of(a, key, ctx, ppts, default='Z'):
    o, d = parse_direction(a.get(key, default), ctx, ppts)
    return (o or (0.0, 0.0, 0.0)), d

def profile(node, ctx):
    loops = [k for k in node.kids if k.type == 'SLOOP']
    if not loops: raise EvalError('no SLOOP')
    pts = []
    for v in loops[0].kids:
        if v.type != 'SVERTEX': continue
        a = dict(v.attrs)
        pts.append((evalnum(a.get('PX'), ctx, 0.0), evalnum(a.get('PY'), ctx, 0.0), evalnum(a.get('PRAD'), ctx, 0.0)))
    if len(pts) < 3: raise EvalError('profile with < 3 vertices')
    return pts, len(loops)

def torus_from(pa, da, pb, db):
    """circular arc from pa (end normal da) to pb (end normal db). Returns center, axis, start, sweep, R"""
    n = vcross(da, db)
    if vlen(n) < 1e-9:
        w = vsub(pb, pa); L = vlen(w)
        if L < 1e-6: raise Degenerate('torus ends coincide')
        if vdot(da, db) < 0 or abs(vdot(w, da)) > 1e-3 * L: raise EvalError('torus end directions are parallel')
        c = vmul(vadd(pa, pb), 0.5); sa = vunit(vsub(pa, c))      # U-shape, both ends open towards da
        return c, vunit(vcross(da, sa)), sa, 180.0, L / 2
    n = vunit(n)
    ua = vunit(vcross(n, da))               # in-plane, perpendicular to da
    ub = vunit(vcross(n, db))
    # center = pa + s*ua = pb + t*ub  (least squares in plane)
    w = vsub(pb, pa)
    a11, a12, a22 = vdot(ua, ua), -vdot(ua, ub), vdot(ub, ub)
    b1, b2 = vdot(w, ua), -vdot(w, ub)
    det = a11 * a22 - a12 * a12
    if abs(det) < 1e-12: raise EvalError('torus axes do not intersect')
    s_ = (b1 * a22 - a12 * b2) / det
    c = vadd(pa, vmul(ua, s_))
    ra, rb = vlen(vsub(pa, c)), vlen(vsub(pb, c))
    if ra < 1e-6: raise Degenerate('torus radius 0')
    if abs(ra - rb) > max(0.5, 1e-3 * ra): raise EvalError(f'torus ends not equidistant ({ra:.3f}/{rb:.3f})')
    sa, sb = vunit(vsub(pa, c)), vunit(vsub(pb, c))
    axis = vunit(vcross(sa, sb)) if vlen(vcross(sa, sb)) > 1e-9 else n
    sweep = math.degrees(math.atan2(vdot(vcross(sa, sb), axis), vdot(sa, sb)))
    if sweep < 0: axis = vmul(axis, -1); sweep = -sweep
    return c, axis, sa, sweep, ra

def build_features(gmset, ctx, ppts):
    feats, errors = [], []
    for g in (gmset.kids if gmset else []):
        a = dict(g.attrs); t = g.type
        try:
            if t == 'LINE':
                feats.append(('SKIP', t, 'drawing symbol line')); continue
            if not is_solid(a):
                feats.append(('SKIP', t, 'centreline / non-obstruction marker')); continue
            neg = t.startswith('N') and t not in ('NULL',)
            base_t = t[1:] if neg else t
            if base_t == 'SCYLINDER':
                o, d = axis_of(a, 'PAXI', ctx, ppts)
                dist, h, dia = evalnum(a.get('PDIS'), ctx, 0.0), evalnum(a.get('PHEI'), ctx), evalnum(a.get('PDIA'), ctx)
                base = vadd(o, vmul(d, dist))
                if h < 0: base, h = vadd(base, vmul(d, h)), -h
                feats.append(('CYL', neg, base, d, h, dia / 2))
            elif base_t == 'LCYLINDER':
                o, d = axis_of(a, 'PAXI', ctx, ppts)
                b, tt, dia = evalnum(a.get('PBDI'), ctx, 0.0), evalnum(a.get('PTDI'), ctx), evalnum(a.get('PDIA'), ctx)
                lo, hi = min(b, tt), max(b, tt)
                feats.append(('CYL', neg, vadd(o, vmul(d, lo)), d, hi - lo, dia / 2))
            elif base_t == 'LSNOUT':
                o, d = axis_of(a, 'PAAX', ctx, ppts)
                b, tt = evalnum(a.get('PBDI'), ctx, 0.0), evalnum(a.get('PTDI'), ctx)
                rb, rt = evalnum(a.get('PBDM'), ctx) / 2, evalnum(a.get('PTDM'), ctx) / 2
                off = evalnum(a.get('POFF'), ctx, 0.0)
                bdir = parse_direction(a['PBAX'], ctx, ppts)[1] if a.get('PBAX') else perp(d)
                bdir = vunit(vsub(bdir, vmul(d, vdot(bdir, d))))
                base, h, dd = vadd(o, vmul(d, b)), tt - b, d        # bottom stays at PBDI, POFF moves the PTDI end (v02 fix)
                if h < 0: dd, h = vmul(d, -1), -h
                feats.append(('SNOUT', neg, base, dd, h, rb, rt, vmul(bdir, off)))
            elif base_t in ('SCTORUS', 'SRTORUS'):
                oa, da = axis_of(a, 'PAAX', ctx, ppts)
                ob, db = axis_of(a, 'PBAX', ctx, ppts)
                c, ax, st, sw, R = torus_from(oa, da, ob, db)
                if base_t == 'SCTORUS':
                    feats.append(('CTORUS', neg, c, ax, st, sw, R, evalnum(a.get('PDIA'), ctx) / 2))
                else:
                    feats.append(('RTORUS', neg, c, ax, st, sw, R, evalnum(a.get('PDIA'), ctx), evalnum(a.get('PHEI'), ctx)))
            elif base_t == 'SDSH':
                o, d = axis_of(a, 'PAXI', ctx, ppts)
                base = vadd(o, vmul(d, evalnum(a.get('PDIS'), ctx, 0.0)))
                h = evalnum(a.get('PHEI'), ctx); dia = evalnum(a.get('PDIA'), ctx); kr = evalnum(a.get('PRAD'), ctx, 0.0)
                if h < 0: d, h = vmul(d, -1), -h
                feats.append(('DISH', neg, base, d, h, dia / 2, kr))
            elif base_t == 'SSPHERE':
                o, d = axis_of(a, 'PAXI', ctx, ppts)
                feats.append(('SPHERE', neg, vadd(o, vmul(d, evalnum(a.get('PDIS'), ctx, 0.0))), evalnum(a.get('PDIA'), ctx) / 2))
            elif base_t == 'SBOX':
                c = pos_from(a.get('PX'), a.get('PY'), a.get('PZ'), ctx)
                feats.append(('BOX', neg, c, abs(evalnum(a.get('PXLE'), ctx)), abs(evalnum(a.get('PYLE'), ctx)), abs(evalnum(a.get('PZLE'), ctx))))
            elif base_t == 'LPYRAMID':
                o, A = axis_of(a, 'PAAX', ctx, ppts)
                B = parse_direction(a['PBAX'], ctx, ppts)[1] if a.get('PBAX') else perp(A)
                B = vunit(vsub(B, vmul(A, vdot(B, A))))
                C = parse_direction(a['PCAX'], ctx, ppts)[1] if a.get('PCAX') else vcross(A, B)
                C = vunit(vsub(vsub(C, vmul(A, vdot(C, A))), vmul(B, vdot(C, B))))
                vals = [evalnum(a.get(k), ctx, 0.0) for k in ('PBDI', 'PTDI', 'PBBT', 'PCBT', 'PBTP', 'PCTP', 'PBOF', 'PCOF')]
                feats.append(('PYR', neg, o, A, B, C) + tuple(vals))
            elif base_t == 'SEXTRUSION':
                org = pos_from(a.get('PX'), a.get('PY'), a.get('PZ'), ctx)
                Z = parse_direction(a.get('PAAX', 'Z'), ctx, ppts)[1]
                X = parse_direction(a['PBAX'], ctx, ppts)[1] if a.get('PBAX') else perp(Z)
                X = vsub(X, vmul(Z, vdot(X, Z)))
                X = vunit(X) if vlen(X) > 1e-9 else perp(Z)
                h = evalnum(a.get('PHEI'), ctx)
                pts, nl = profile(g, ctx)
                if h < 0: org, h = vadd(org, vmul(Z, h)), -h
                feats.append(('EXTR', neg, org, Z, X, h, pts))
            elif base_t == 'SREVOLUTION':
                org = pos_from(a.get('PX'), a.get('PY'), a.get('PZ'), ctx)
                Z = parse_direction(a.get('PAAX', 'Z'), ctx, ppts)[1]
                X = parse_direction(a['PBAX'], ctx, ppts)[1] if a.get('PBAX') else perp(Z)
                X = vsub(X, vmul(Z, vdot(X, Z)))
                X = vunit(X) if vlen(X) > 1e-9 else perp(Z)
                pts, nl = profile(g, ctx)
                feats.append(('REV', neg, org, Z, X, evalnum(a.get('PANG'), ctx, 360.0), pts))
            else:
                errors.append(f'{t}: primitive not supported')
        except Degenerate as e:
            feats.append(('SKIP', t, f'zero size ({e})'))
        except (EvalError, ZeroDivisionError, ValueError, OverflowError) as e:
            errors.append(f'{t}: {e}')
    return feats, errors

# ------------------------------------------------------------------ canonical dump (shared with C++)
def f4(v):
    s = '%.4f' % v
    return '0.0000' if s == '-0.0000' else s
def fv(v): return ' '.join(f4(x) for x in v)

def dump_feature(f):
    t = f[0]
    if t == 'SKIP': return f'SKIP {f[1]} {f[2]}'
    neg = ' NEG' if f[1] else ''
    if t == 'CYL':    return f'CYL{neg} {fv(f[2])} {fv(f[3])} {f4(f[4])} {f4(f[5])}'
    if t == 'SNOUT':  return f'SNOUT{neg} {fv(f[2])} {fv(f[3])} {f4(f[4])} {f4(f[5])} {f4(f[6])} {fv(f[7])}'
    if t == 'CTORUS': return f'CTORUS{neg} {fv(f[2])} {fv(f[3])} {fv(f[4])} {f4(f[5])} {f4(f[6])} {f4(f[7])}'
    if t == 'RTORUS': return f'RTORUS{neg} {fv(f[2])} {fv(f[3])} {fv(f[4])} {f4(f[5])} {f4(f[6])} {f4(f[7])} {f4(f[8])}'
    if t == 'DISH':   return f'DISH{neg} {fv(f[2])} {fv(f[3])} {f4(f[4])} {f4(f[5])} {f4(f[6])}'
    if t == 'SPHERE': return f'SPHERE{neg} {fv(f[2])} {f4(f[3])}'
    if t == 'BOX':    return f'BOX{neg} {fv(f[2])} {f4(f[3])} {f4(f[4])} {f4(f[5])}'
    if t == 'PYR':    return f'PYR{neg} {fv(f[2])} {fv(f[3])} {fv(f[4])} {fv(f[5])} ' + ' '.join(f4(x) for x in f[6:14])
    if t in ('EXTR', 'REV'):
        pts = ' '.join(f'{f4(x)} {f4(y)} {f4(r)}' for x, y, r in f[6])
        mid = f4(f[5])
        return f'{t}{neg} {fv(f[2])} {fv(f[3])} {fv(f[4])} {mid} {len(f[6])} {pts}'
    raise ValueError(t)

# ------------------------------------------------------------------ checks
def end_disks(f):
    """(center, normal, radius) of planar end faces, used to test port consistency"""
    t = f[0]
    if t == 'CYL':
        b, d, h, r = f[2], f[3], f[4], f[5]; return [(b, d, r), (vadd(b, vmul(d, h)), d, r)]
    if t == 'SNOUT':
        b, d, h, rb, rt, off = f[2], f[3], f[4], f[5], f[6], f[7]; return [(b, d, rb), (vadd(vadd(b, vmul(d, h)), off), d, rt)]
    if t in ('CTORUS', 'RTORUS'):
        c, ax, st, sw, R = f[2], f[3], f[4], f[5], f[6]
        rr = f[7] if t == 'CTORUS' else max(f[7], f[8]) / 2
        e = vunit(vadd(vmul(st, math.cos(math.radians(sw))), vmul(vcross(ax, st), math.sin(math.radians(sw)))))
        return [(vadd(c, vmul(st, R)), vcross(ax, st), rr), (vadd(c, vmul(e, R)), vcross(ax, e), rr)]
    if t == 'DISH': return [(f[2], f[3], f[5])]
    if t == 'SPHERE': return [(f[2], (0, 0, 1), f[3])]
    if t == 'BOX':
        c = f[2]; return [(vadd(c, vmul(ax, s * L / 2)), ax, math.hypot(*[q for q in (f[3], f[4], f[5]) if True]) / 2) for ax, L in (((1, 0, 0), f[3]), ((0, 1, 0), f[4]), ((0, 0, 1), f[5])) for s in (1, -1)]
    if t == 'PYR':
        o, A = f[2], f[3]; return [(vadd(o, vmul(A, f[6])), A, math.hypot(f[8], f[9]) / 2), (vadd(o, vmul(A, f[7])), A, math.hypot(f[10], f[11]) / 2)]
    if t == 'EXTR':
        o, Z, X, h, pts = f[2], f[3], f[4], f[5], f[6]; Y = vcross(Z, X)
        cx = sum(p[0] for p in pts) / len(pts); cy = sum(p[1] for p in pts) / len(pts)
        rr = max(math.hypot(p[0] - cx, p[1] - cy) for p in pts)
        c0 = vadd(o, vadd(vmul(X, cx), vmul(Y, cy)))
        return [(c0, Z, rr), (vadd(c0, vmul(Z, h)), Z, rr)]
    return []

def dist_point_disk(p, c, n, r):
    n = vunit(n); w = vsub(p, c); h = vdot(w, n); q = vsub(w, vmul(n, h)); rq = vlen(q)
    return math.hypot(h, max(0.0, rq - r))

def check_ports(ports, feats, tol=1.0):
    solid = [f for f in feats if f[0] != 'SKIP' and not f[1]]
    if not solid: return 0, len(ports)
    disks = [d for f in solid for d in end_disks(f)]
    bad = 0
    for p in ports:
        dmin = min(dist_point_disk(p['pos'], *d) for d in disks) if disks else 1e9
        if dmin > tol: bad += 1
    return len(ports) - bad, bad

# ------------------------------------------------------------------ driver
STD_ANGLES = (11.25, 15.0, 22.5, 30.0, 45.0, 60.0, 90.0, 180.0)

def default_design(cat_texts, para, angle):
    """design-time values [E]. A PARA titled 'Angle' is used only when it holds a standard fitting angle;
    some catalogues (e.g. P5332S(VAR)) carry other numbers in that column."""
    ang = angle
    if ang is None:
        ang = 90.0
        for i, t in sorted(cat_texts.items()):
            if 'ANGLE' in t.upper() and i <= len(para) and isinstance(para[i - 1], float):
                if any(abs(para[i - 1] - a) < 1e-6 for a in STD_ANGLES): ang = para[i - 1]
                break
    radi = None
    for i, t in sorted(cat_texts.items()):                     # a PARA titled 'Radius' is the bend radius
        if 'RADIUS' in t.upper() and i <= len(para) and isinstance(para[i - 1], float) and para[i - 1] > 0:
            radi = para[i - 1]; break
    if radi is None: radi = 1.5 * float(para[1]) if len(para) > 1 and isinstance(para[1], float) else 100.0
    return {'ANGL': ang, 'RADI': radi}

def para_values(text):
    out = []
    for tok in text.split():
        try: out.append(float(re.sub(r'mm$', '', tok)))
        except ValueError: out.append(tok.strip("'"))
    return out

def process(paths, angle=None):
    nodes, old = [], OrderedDict()
    for p in paths:
        n, o = parse_datal(p); nodes += [(x, p) for x in n]; old.update(o)
    sets = {}
    cats = []
    def walk(n, cat, path):
        if n.type in ('PTSET', 'GMSET', 'DTSET', 'NGMSET', 'BTSET') and n.name: sets[n.name] = n
        if n.type == 'CATEGORY': cat = n; cats.append((n, path))
        for k in n.kids: walk(k, cat, path)
    for n, p in nodes: walk(n, None, p)
    results = []
    for cat, path in cats:
        texts = {}
        for k in cat.kids:
            if k.type == 'TEXT':
                m = re.search(r'-PA(\d+)$', k.name)
                if m: texts[int(m.group(1))] = (k.get('STEX') or '').strip("'")
        for sc in [k for k in cat.kids if k.type == 'SCOMPONENT']:
            o = old.get(sc.name, {})
            ref = lambda key: sets.get((o.get(key) or '').split(' ', 1)[-1].strip()) if o.get(key) else None
            pt, gm, dt = ref('PTRE'), ref('GMRE'), ref('DTRE')
            para = para_values(sc.get('PARA', ''))
            design = default_design(texts, para, angle)
            rpro = {}
            if dt:
                for d in dt.kids:
                    if d.type == 'DATA' and d.get('DKEY') and d.get('DPRO'):
                        e = d.get('DPRO').strip()
                        e = re.sub(r'^\(\s*ATTRIB\s+', '( ATTRIB ', e)
                        rpro[d.get('DKEY')] = e
            ctx = Ctx(para, design, rpro)
            errors = []
            if pt is None: errors.append('PTSET not found')
            if gm is None: errors.append('GMSET not found')
            ppts, e1 = eval_ppoints(pt, ctx, sc.get('GTYP') or cat.get('GTYP') or '') if pt else ({}, [])
            feats, e2 = build_features(gm, ctx, ppts) if gm else ([], [])
            errors += e1 + e2
            ports = [dict(n=k, **v) for k, v in ppts.items() if v['conn']]
            ok, bad = check_ports(ports, feats)
            results.append(dict(file=os.path.relpath(path), category=cat.name, gtyp=sc.get('GTYP') or cat.get('GTYP'), name=sc.name,
                                desc=(sc.get('DESC') or '').strip("'"), para=para, design=design, ppts=ppts, ports=ports,
                                feats=feats, errors=errors, port_ok=ok, port_bad=bad, bolt=o.get('BLRF', '')))
    return results

def dump(results, out):
    with open(out, 'w', encoding='utf-8', newline='\n') as f:
        for r in results:
            f.write(f"COMP {r['name']} {r['category']} {r['gtyp']}\n")
            f.write(f"DESIGN ANGL {f4(r['design']['ANGL'])} RADI {f4(r['design']['RADI'])}\n")
            for k, p in r['ppts'].items():
                tag = 'PORT' if p['conn'] else 'PPT'
                extra = f" {p['conn']} {f4(p['bore'])}" if p['conn'] else ''
                f.write(f"{tag} {k} {fv(p['pos'])} {fv(p['dir'])}{extra}\n")
            for ft in r['feats']: f.write(dump_feature(ft) + '\n')
            for e in r['errors']: f.write(f'ERROR {e}\n')
            f.write('END\n')

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('src'); ap.add_argument('--dump'); ap.add_argument('--report'); ap.add_argument('--angle', type=float)
    a = ap.parse_args()
    paths = [a.src] if os.path.isfile(a.src) else sorted(os.path.join(d, f) for d, _, fs in os.walk(a.src) for f in fs if f.lower().endswith('.txt'))
    res = process(paths, a.angle)
    if a.dump: dump(res, a.dump)
    n = len(res); err = sum(1 for r in res if r['errors']); nosolid = sum(1 for r in res if not any(f[0] != 'SKIP' for f in r['feats']))
    pb = sum(r['port_bad'] for r in res); pt = sum(r['port_ok'] + r['port_bad'] for r in res)
    print(f'components {n}  with errors {err}  without solid {nosolid}  ports {pt} (not on an end face {pb})')
    if a.report:
        with open(a.report, 'w', newline='', encoding='utf-8-sig') as f:
            w = csv.writer(f); w.writerow(['file', 'category', 'gtyp', 'component', 'desc', 'features', 'skipped', 'ports', 'ports_off_face', 'errors'])
            for r in res:
                w.writerow([r['file'], r['category'], r['gtyp'], r['name'], r['desc'], sum(1 for x in r['feats'] if x[0] != 'SKIP'), sum(1 for x in r['feats'] if x[0] == 'SKIP'),
                            len(r['ports']), r['port_bad'], ' | '.join(r['errors'])])

if __name__ == '__main__':
    main()

# ------------------------------------------------------------------ parametric template export (v02)
DIRK = ('PAXI', 'PAAX', 'PBAX', 'PCAX', 'PTCDI', 'PZAXI')
RAWK = ('PCON', 'PTCPOS', 'TUFL', 'CLFL', 'OBST', 'LEVE', 'SETP', 'DESC', 'PURP', 'PTYP')

def enc_node(n):
    attrs = {}
    for k, v in n.attrs:
        if k in DIRK: attrs[k] = {'d': dir_ast(v), 't': v}
        elif k in RAWK: attrs[k] = v
        elif k in ('PCON',): attrs[k] = v
        else: attrs[k] = {'e': ast_of(v), 't': v}
    o = {'type': n.type, 'a': attrs}
    if n.kids: o['k'] = [enc_node(x) for x in n.kids]
    return o

def export_templates(paths, angle=None):
    nodes, old = [], OrderedDict()
    for p in paths:
        n, o = parse_datal(p); nodes += [(x, p) for x in n]; old.update(o)
    sets, cats = {}, []
    def walk(n, path):
        if n.type in ('PTSET', 'GMSET', 'DTSET') and n.name: sets[n.name] = n
        if n.type == 'CATEGORY': cats.append((n, path))
        for k in n.kids: walk(k, path)
    for n, p in nodes: walk(n, p)
    used, out = set(), []
    for cat, path in cats:
        texts = {}
        for k in cat.kids:
            if k.type == 'TEXT':
                m = re.search(r'-PA(\d+)$', k.name)
                if m: texts[int(m.group(1))] = (k.get('STEX') or '').strip("'")
        rows = []
        for sc in [k for k in cat.kids if k.type == 'SCOMPONENT']:
            o = old.get(sc.name, {})
            ref = lambda key: (o.get(key) or '').split(' ', 1)[-1].strip() if o.get(key) else ''
            para = para_values(sc.get('PARA', ''))
            des = default_design(texts, para, angle)
            r = dict(name=sc.name, desc=(sc.get('DESC') or '').strip("'"), gtyp=sc.get('GTYP') or cat.get('GTYP') or '',
                     para=para, pt=ref('PTRE'), gm=ref('GMRE'), dt=ref('DTRE'), angl=des['ANGL'], radi=des['RADI'])
            for k in ('pt', 'gm', 'dt'):
                if r[k] in sets: used.add(r[k])
            rows.append(r)
        out.append(dict(cat=cat.name, file=os.path.basename(path), gtyp=cat.get('GTYP') or (rows[0]['gtyp'] if rows else ''), texts=texts, rows=rows))
    S = {}
    for name in used:
        n = sets[name]
        if n.type == 'DTSET':
            rp = {}
            for d in n.kids:
                if d.type == 'DATA' and d.get('DKEY') and d.get('DPRO'):
                    e = re.sub(r'^\(\s*ATTRIB\s+', '( ATTRIB ', d.get('DPRO').strip()); rp[d.get('DKEY')] = {'e': ast_of(e), 't': e}
            S[name] = {'type': 'DTSET', 'rpro': rp}
        else:
            S[name] = {'type': n.type, 'k': [enc_node(x) for x in n.kids]}
    return {'sets': S, 'cats': out}

# ------------------------------------------------------------------ CATIA formula export (v02)
ROLE = {
    'PDIS': 'sketch plane offset along axis', 'PDIA': 'diameter', 'PHEI': 'length / height', 'PBDI': 'start offset along axis',
    'PTDI': 'end offset along axis', 'PBDM': 'bottom diameter', 'PTDM': 'top diameter', 'POFF': 'eccentric offset', 'PRAD': 'knuckle / fillet radius',
    'PX': 'X', 'PY': 'Y', 'PZ': 'Z', 'PXLE': 'X length', 'PYLE': 'Y length', 'PZLE': 'Z length', 'PANG': 'revolve angle',
    'PBTP': 'top B length', 'PCTP': 'top C length', 'PBBT': 'bottom B length', 'PCBT': 'bottom C length', 'PBOF': 'top B offset', 'PCOF': 'top C offset',
    'PAXI': 'axis', 'PZAXI': 'secondary axis (orientation)', 'PAAX': 'A axis', 'PBAX': 'B axis', 'PCAX': 'C axis', 'PTCDI': 'direction', 'PBOR': 'connector bore', 'NUMB': 'P-point number'}
ANGLE_ATTR = ('PANG',)
FEAT = {'SCYLINDER': 'Pad', 'LCYLINDER': 'Pad', 'LSNOUT': 'Shaft/Loft', 'SCTORUS': 'Shaft', 'SRTORUS': 'Shaft', 'SDSH': 'Shaft', 'SSPHERE': 'Shaft',
        'SBOX': 'Pad', 'LPYRAMID': 'Multi-sections Solid', 'SEXTRUSION': 'Pad', 'SREVOLUTION': 'Shaft'}

def formula_of(attr, rpro=None, angle=False):
    """template attribute -> (CATIA text, flags)"""
    flags = set()
    if 'd' in attr: return catia_direction(attr['d'], rpro), flags
    txt, prec = catia_formula(attr['e'], rpro, flags)
    unit = 'deg' if angle else 'mm'
    if attr['e'][0] == 'n': return f'{txt}{unit}', flags
    return (f'({txt}) * 1{unit}' if prec < 3 else f'{txt} * 1{unit}'), flags

def export_formulas(T, out_csv):
    rows, stat = [], collections.Counter()
    for cat in T['cats']:
        if not cat['rows']: continue
        r0 = cat['rows'][0]; dt = T['sets'].get(r0['dt']); rp = {k: v['t'] for k, v in (dt or {}).get('rpro', {}).items()}
        for setkey, kind in (('pt', 'P-point'), ('gm', 'Primitive')):
            S = T['sets'].get(r0[setkey])
            if not S: continue
            for i, n in enumerate(S['k'], 1):
                solid = n['type'] != 'LINE' and is_solid({k: v for k, v in n['a'].items() if isinstance(v, str)})
                tgt = (FEAT.get(n['type'][1:] if n['type'].startswith('N') else n['type'], '-') if solid else 'excluded') if kind == 'Primitive' else 'Axis System / Connector'
                items = [(k, v) for k, v in n['a'].items() if isinstance(v, dict) and k in ROLE and k != 'NUMB']
                for kid in n.get('k', []):
                    for kk, vertex in enumerate(kid.get('k', []), 1):
                        items += [(f'{k}[{kk}]', v) for k, v in vertex['a'].items() if isinstance(v, dict) and k in ROLE]
                for k, v in items:
                    base = k.split('[')[0]
                    txt, fl = formula_of(v, rp, base in ANGLE_ATTR)
                    kindf = 'rule' if 'rule' in fl else ('error' if 'err' in fl else ('verify' if 'E' in fl else ('direction' if 'd' in v else ('constant' if v.get('e', [''])[0] == 'n' else 'formula'))))
                    stat[kindf] += 1
                    rows.append([cat['file'], cat['cat'], cat['gtyp'], kind, i, n['type'], tgt, k, ROLE.get(base, ''), v['t'], txt, kindf])
    with open(out_csv, 'w', newline='', encoding='utf-8-sig') as f:
        w = csv.writer(f); w.writerow(['file', 'category', 'gtyp', 'set', 'item', 'primitive', 'catia_target', 'attribute', 'role', 'datal_expression', 'catia_formula', 'kind'])
        w.writerows(rows)
    return stat
