#!/bin/sh
# v05: C++ STEP reader + recognizer (same code as the "from STEP file" commands) vs Python v03 on the same STEP.
#   sh step_parity.sh model.stp [more.stp ...]      (run "make" first)
D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); rc=0
for f in "$@"; do
  n=$(basename "$f" | sed 's/\.[^.]*$//' | tr ' ' '_')
  echo "=== $f"
  python3 "$D/../tools/step_to_brep_dump.py" "$f" "$W/$n.py.brep" > /dev/null
  "$D/brep_recognize" "$f" "$W/$n.cpp.csv" --dump "$W/$n.cpp.brep" | sed 's/^/  /'
  python3 "$D/../tools/step_to_sfd_params.py" "$f" "$W/$n.py.csv" > /dev/null
  cmp -s "$W/$n.py.brep" "$W/$n.cpp.brep" && echo "  [reader]     B-Rep dump C++ == Python (byte-identical)" || { echo "  [reader]     DIFFERENT"; rc=1; }
  cmp -s "$W/$n.py.csv" "$W/$n.cpp.csv" && echo "  [recognizer] params CSV C++ == Python (byte-identical)" || { echo "  [recognizer] DIFFERENT"; rc=1; }
  if [ -f "$W/$n.py_grid.csv" ]; then cmp -s "$W/$n.py_grid.csv" "$W/$n.cpp_grid.csv" && echo "  [grid]       C++ == Python (byte-identical)" || { echo "  [grid] DIFFERENT"; rc=1; }; fi
  if [ -s "$W/$n.cpp.csv" ] && [ $(wc -l < "$W/$n.cpp.csv") -gt 1 ]; then
    g="$W/$n.cpp_grid.csv"; [ -f "$g" ] || g=-
    echo "  [dry-run SFD] $("$D/dryrun" "$W/$n.cpp.csv" "$g" - SFD | tail -1)"
  fi
done
exit $rc
