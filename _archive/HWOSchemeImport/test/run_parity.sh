#!/bin/sh
# run_parity.sh <schemeDir> [configDir=../sample]
#   C++ core (HWOSchBase/Resolver/SlotJson/Planner in HWOSchemeCAA.m) vs demo v24 JS core (ref/scheme_core.js + ref/slot_param.js) on the same scheme folder:
#   approx on/off x slot rules on/off. Needs g++ (C++14), node, python3.
D=$(cd "$(dirname "$0")" && pwd); R="$D/.."; S="$1"; C="${2:-$R/sample}"; T=$(mktemp -d)
g++ -std=c++14 -O2 -I"$R/HWOSchemeImport/ProtectedInterfaces" "$R"/HWOSchemeImport/HWOSchemeCAA.m/src/HWOSchBase.cpp "$R"/HWOSchemeImport/HWOSchemeCAA.m/src/HWOSchResolver.cpp "$R"/HWOSchemeImport/HWOSchemeCAA.m/src/HWOSchSlotJson.cpp "$R"/HWOSchemeImport/HWOSchemeCAA.m/src/HWOSchPlanner.cpp "$D/scheme_check_main.cpp" -o "$T/sc" || exit 1
rc=0
for ap in 1 0; do for rl in "$C/slot_rules.json" -; do
  APPROX=$ap node "$R/ref/js_ref.js" "$S" "$C" "$rl" "$T/js.json" > /dev/null || exit 1
  APPROX=$ap "$T/sc" "$S" "$C" "$rl" "$T/cpp.json" > "$T/out.txt"
  printf "approx=%s rules=%-3s %s | " $ap $( [ "$rl" = "-" ] && echo no || echo yes ) "$(cat $T/out.txt)"
  python3 "$D/compare_dump.py" "$T/js.json" "$T/cpp.json" | head -4 || rc=1
done; done
exit $rc
