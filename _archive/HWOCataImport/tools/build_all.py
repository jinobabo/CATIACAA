"""python tools/build_all.py out/templates_all.json out/all.build  -> BuildScript of every component (reference for the C++ core)"""
import sys, os, json, collections
sys.path.insert(0, os.path.dirname(__file__)); import hwo_build as B
T = json.load(open(sys.argv[1])); dup = collections.Counter(); n = 0
with open(sys.argv[2], 'w', encoding='utf-8', newline='\n') as f:
    for cat in T['cats']:
        for row in cat['rows']:
            res = B.compile_row(T, cat, row); L = B.script(res); n += 1
            names = [l.split()[1] for l in L if l.startswith(('VAR ', 'PARAM '))]
            c = collections.Counter(names); d = [k for k, v in c.items() if v > 1]
            if d: dup[cat['cat']] += 1
            f.write('\n'.join(L) + '\n')
print('components', n, 'with duplicate parameter names', sum(dup.values()), dict(list(dup.items())[:8]))
