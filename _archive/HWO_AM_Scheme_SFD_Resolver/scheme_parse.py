# HWO_AM_Scheme_Reader_v01.py (2026-11-11) — usage: python HWO_AM_Scheme_Reader_v01.py <scheme folder> <out.json>
"""AM (Tribon/AVEVA Marine) Hull planar-panel scheme (.sch) reader — prototype for analysis.
statement = KEYWORD, args... ;   continuation lines; '/' separates sub-parts (boundary elements, stiffener ends)."""
import re, sys, os, glob, json, collections

def split_top(s, sep):
    out, cur, q, d = [], '', False, 0
    for ch in s:
        if ch == "'": q = not q
        if not q:
            if ch in '(': d += 1
            if ch in ')': d -= 1
            if ch == sep and d == 0: out.append(cur); cur = ''; continue
        cur += ch
    out.append(cur); return out

def statements(text):
    lines = text.replace('\r', '').split('\n')
    name = lines[0].strip(); body = ' '.join(l.strip() for l in lines[1:])
    sts = []
    for raw in split_top(body, ';'):
        raw = raw.strip()
        if not raw: continue
        # some files end a statement with ':' continuation typo (POS=4:\n 6) -> keep raw
        kw, _, rest = raw.partition(',')
        kw = kw.strip().upper()
        parts = [p.strip() for p in split_top(rest, '/')]
        sts.append({'kw': kw, 'raw': raw, 'parts': [[a.strip() for a in split_top(p, ',') if a.strip()] for p in parts]})
    return name, sts

def attrs(args):
    """KEY=value items (value may continue in following bare items, e.g. PRO=43,625,200 / Y=LP1,LP3)."""
    d, flags, cur = collections.OrderedDict(), [], None
    for a in args:
        m = re.match(r"^([A-Z][A-Z0-9]*)=(.*)$", a)
        if m: cur = m.group(1); d.setdefault(cur, []).append(m.group(2))
        elif cur and re.match(r"^[-+]?[\d.]|^(FR|LP|P|L|ST|SL)[-\d]", a) and not a.startswith("'"): d[cur].append(a)
        else: flags.append(a); cur = None if a.startswith("'") or a.isalpha() else cur
    return d, flags

def expand(tok):
    """LP1(1)6 -> LP1..LP6 ; FR68(1)71-1400 -> 4 values ; L150(10)180 -> 4"""
    m = re.match(r"^([A-Z]*)(-?[\d.]+)\((-?[\d.]+)\)(-?[\d.]+)(.*)$", tok)
    if not m: return [tok]
    p, a, st, b, tail = m.group(1), float(m.group(2)), float(m.group(3)), float(m.group(4)), m.group(5)
    n = int(round((b - a) / st)) + 1
    f = lambda v: ('%g' % v)
    return [f"{p}{f(a + i * st)}{tail}" for i in range(max(n, 1))]

if __name__ == '__main__':
    files = sorted(glob.glob(os.path.join(sys.argv[1], '*.sch')))
    out = []
    for f in files:
        name, sts = statements(open(f, encoding='latin-1').read())
        out.append({'file': os.path.basename(f), 'name': name, 'sts': sts})
    json.dump(out, open(sys.argv[2], 'w'), indent=1)
    print(len(files), 'files', sum(len(o['sts']) for o in out), 'statements')
