#!/bin/sh
# v04: command flow test (directory dialog -> folder load -> selection dialog -> build) against recording stubs.
#   sh mock_cmd_test.sh <DATAL directory> [category-substring] [row]
D=$(cd "$(dirname "$0")" && pwd); B="$D/../.."; M="$B/HWOCataImportCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' "$M"/src/*.cpp "$M"/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -O2 -w -I"$T" -I"$D" -I"$B/ProtectedInterfaces" -I"$B/HWOCataCore.m/src" -I"$M/LocalInterfaces" "$D/mock_cmd_test.cpp" \
    "$M/src/HWOCataBuilderCAA.cpp" "$M/src/HWOCataImportCmd.cpp" "$M/src/HWOCataSelectDlg.cpp" "$B"/HWOCataCore.m/src/*.cpp -o "$T/mockcmd" && "$T/mockcmd" "$@"
