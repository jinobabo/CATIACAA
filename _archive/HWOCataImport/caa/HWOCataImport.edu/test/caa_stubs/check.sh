#!/bin/sh
# Compile-check the CAA layer of HWOCataImport.edu (builder + commands) against the refman stub headers.
# Not a substitute for a RADE build.
D=$(cd "$(dirname "$0")" && pwd); B="$D/../.."; M="$B/HWOCataImportCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOCataBuilderCAA.cpp $M/src/HWOCataImportCmd.cpp $M/src/HWOCataSelectDlg.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -Wall -Wextra -Wno-unused-parameter -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (HWOCataBuilderCAA + HWOCataImportCmd + HWOCataSelectDlg)"
