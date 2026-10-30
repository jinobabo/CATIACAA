#!/usr/bin/env python3
"""compare_params.py (v05): field-by-field comparison of two parameter CSVs (numbers with tolerance).
    python3 compare_params.py reference.csv candidate.csv [--ignore col,col] [--tol 0.01]"""
import csv, sys, argparse
ap = argparse.ArgumentParser(); ap.add_argument('ref'); ap.add_argument('cand')
ap.add_argument('--ignore', default=''); ap.add_argument('--tol', type=float, default=0.01)
a = ap.parse_args(); ign = set(x for x in a.ignore.split(',') if x)
R = {r['member_id']: r for r in csv.DictReader(open(a.ref, encoding='utf-8'))}
Cn = {r['member_id']: r for r in csv.DictReader(open(a.cand, encoding='utf-8'))}
diff = 0
for mid, r in R.items():
    c = Cn.get(mid)
    if c is None: print(f'MISSING {mid}'); diff += 1; continue
    for k, v in r.items():
        if k in ign: continue
        w = c.get(k, '')
        try: same = abs(float(v) - float(w)) <= a.tol
        except ValueError: same = v == w
        if not same: print(f'{mid:<30} {k:<16} ref={v!r:<28} cand={w!r}'); diff += 1
print(f'{len(R)} reference rows, {diff} differences' + (f' (ignored: {",".join(sorted(ign))})' if ign else ''))
sys.exit(1 if diff else 0)
