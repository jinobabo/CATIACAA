# compare_dump.py - JS (demo core) vs C++ dump: numbers within tol, strings / bools / list lengths exact
import json, sys, math
a = json.load(open(sys.argv[1], encoding='utf-8')); b = json.load(open(sys.argv[2], encoding='utf-8'))
tol = float(sys.argv[3]) if len(sys.argv) > 3 else 1e-6
diffs = []; nnum = [0]; maxd = [0.0]
def cmp(x, y, p):
    if len(diffs) > 60: return
    if isinstance(x, bool) or isinstance(y, bool):
        if x != y: diffs.append((p, x, y)); return
    if isinstance(x, (int, float)) and isinstance(y, (int, float)):
        nnum[0] += 1; d = abs(x - y); s = max(1.0, abs(x)); maxd[0] = max(maxd[0], d / s)
        if d > tol * s: diffs.append((p, x, y)); return
        return
    if x is None or y is None:
        if x != y: diffs.append((p, x, y)); return
    if type(x) != type(y): diffs.append((p, 'type ' + type(x).__name__, type(y).__name__)); return
    if isinstance(x, dict):
        for k in sorted(set(x) | set(y)):
            if k not in x or k not in y: diffs.append((p + '.' + k, k in x, k in y)); continue
            cmp(x[k], y[k], p + '.' + k)
    elif isinstance(x, list):
        if len(x) != len(y): diffs.append((p, 'len %d' % len(x), 'len %d' % len(y))); return
        for i, (u, v) in enumerate(zip(x, y)): cmp(u, v, '%s[%d]' % (p, i))
    elif x != y: diffs.append((p, x, y))
cmp(a, b, '$')
print('numbers compared %d, max rel diff %.3g, differences %d' % (nnum[0], maxd[0], len(diffs)))
for d in diffs[:40]: print('  ', d[0], '| JS:', str(d[1])[:160], '| C++:', str(d[2])[:160])
sys.exit(1 if diffs else 0)
