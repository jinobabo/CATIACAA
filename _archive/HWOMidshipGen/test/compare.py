# compare.py - value-by-value comparison of js_out.json and cpp_out.json (numbers: |a-b| <= 1e-9*max(1,|a|))
import json, sys
a, b = json.load(open(sys.argv[1])), json.load(open(sys.argv[2]))
bad = []; nnum = [0]; maxd = [0.0]
def cmp(x, y, p):
    if isinstance(x, bool) or isinstance(y, bool):
        if x != y: bad.append((p, x, y)); return
    elif isinstance(x, (int, float)) and isinstance(y, (int, float)):
        nnum[0] += 1; d = abs(x - y); maxd[0] = max(maxd[0], d / max(1, abs(x)))
        if d > 1e-9 * max(1, abs(x)): bad.append((p, x, y)); return
    elif isinstance(x, dict) and isinstance(y, dict):
        if set(x) != set(y): bad.append((p, sorted(set(x) ^ set(y)), '')); return
        for k in x: cmp(x[k], y[k], p + '.' + k)
    elif isinstance(x, list) and isinstance(y, list):
        if len(x) != len(y): bad.append((p, 'len %d' % len(x), 'len %d' % len(y))); return
        for i, (u, v) in enumerate(zip(x, y)): cmp(u, v, '%s[%d]' % (p, i))
    elif x != y: bad.append((p, x, y))
if len(a) != len(b): print('case count differs', len(a), len(b)); sys.exit(1)
ok = sum(1 for c in a if c['model']['ok'])
for ca, cb in zip(a, b): cmp(ca, cb, ca['name'])
print('cases %d (model ok %d, NG %d) · numbers compared %d · max rel diff %.3g · differences %d' % (len(a), ok, len(a) - ok, nnum[0], maxd[0], len(bad)))
for x in bad[:30]: print('DIFF', x)
sys.exit(1 if bad else 0)
