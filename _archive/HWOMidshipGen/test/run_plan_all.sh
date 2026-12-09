#!/bin/sh
# v02 : plan geometry checks on every case of cases.txt (run run_parity.sh first : builds plan_main and cases.txt)
cd "$(dirname "$0")"; T=$(mktemp -d); pass=0; ng=0; fail=0
python3 - "$T" <<'PY'
import sys, os
t = sys.argv[1]; name = None; body = []
def flush():
    if name: open(os.path.join(t, name + ".txt"), "w").write("\n".join(body) + "\n")
for line in open("cases.txt"):
    line = line.rstrip("\n")
    if line.startswith("### "): flush(); name = line[4:].strip(); body = []
    else: body.append(line)
flush()
PY
for f in "$T"/*.txt; do
  out=$(./plan_main "$f" - 2>&1); rc=$?; echo "$out" | grep "tank lightening" >> "$T/lh.txt"
  if echo "$out" | grep -q "checks: all passed"; then pass=$((pass+1));
  elif [ $rc -ne 0 ] && echo "$out" | grep -q "checks:"; then fail=$((fail+1)); echo "FAILED $(basename "$f")"; echo "$out" | grep -i fail | head -3;
  else ng=$((ng+1)); fi
done
echo "plan checks: passed $pass, NG models $ng, failed $fail"; awk -F": " "{n++; s+=\$2; if(\$2>0)k++} END{print \"tank lightening holes: \" s \" in \" k \" of \" n \" valid models\"}" "$T/lh.txt"
rm -rf "$T"
