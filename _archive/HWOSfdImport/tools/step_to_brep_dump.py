#!/usr/bin/env python3
"""
step_to_brep_dump.py  (v05)
STEP -> neutral B-Rep text dump (HWO-BREP 1, see caa/.../HWOSfdBrepTypes.h).
Uses the same STEP reader as step_to_sfd_params.py. The dump is what the CAA extractor
(HWOSfdBrepExtractorCAA) writes inside CATIA, so CATIA-side and offline results can be compared:
    python3 step_to_brep_dump.py model.stp model.brep
    test/brep_recognize model.brep out.csv          (C++ recognizer, same code as in CATIA)
    python3 step_to_sfd_params.py model.brep ref.csv  (Python reference)
"""
import sys, os, importlib.util
spec = importlib.util.spec_from_file_location('g', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'step_to_sfd_params.py'))
g = importlib.util.module_from_spec(spec); spec.loader.exec_module(g)

def dump(solids, path):
    with open(path, 'w', encoding='utf-8') as f:
        f.write('HWO-BREP 1\n')
        for s in solids:
            f.write(f"SOLID {s['name']}|{s['brep']}\n")
            for fc in s['faces']:
                kind = 'PLANE' if fc['type'] == 'PLANE' else ('CYLINDER' if 'r' in fc else 'OTHER')
                ax = fc.get('axis', (0, 0, 0))
                f.write(f"FACE {kind} {fc.get('r', 0.0):.6f} {ax[0]:.9f} {ax[1]:.9f} {ax[2]:.9f}\n")
                for i, l in enumerate(fc['loops']):
                    f.write(f"LOOP {'OUTER' if i == 0 else 'INNER'} {len(l)}\n")
                    for p in l: f.write(f"{p[0]:.6f} {p[1]:.6f} {p[2]:.6f}\n")
            f.write('ENDSOLID\n')

if __name__ == '__main__':
    if len(sys.argv) != 3: print(__doc__); sys.exit(2)
    sol = g.load_solids(g.Step(sys.argv[1])); dump(sol, sys.argv[2])
    print(f"{len(sol)} solids -> {sys.argv[2]}")
