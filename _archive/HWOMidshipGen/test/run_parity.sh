#!/bin/sh
# 1) parity : demo JS core (ref/midship_core_v01.js) vs C++ core on 259 cases (3 presets, 16 edge cases, 240 seeded random)
# 2) plan geometry checks on every valid case          needs : node, python3, g++
set -e
cd "$(dirname "$0")"
make -s all
python3 make_cases.py
node js_dump.js cases.json js_out.json
./cpp_dump cases.txt cpp_out.json
python3 compare.py js_out.json cpp_out.json
for p in bulk tanker container; do ./plan_main $p - results/plan_$p.csv > results/plan_$p.txt; done
cat results/plan_*.txt
