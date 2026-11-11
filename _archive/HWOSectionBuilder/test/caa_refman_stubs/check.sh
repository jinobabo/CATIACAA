#!/bin/sh
# Compile-check (syntax only) of the CAA layer against stub headers transcribed from the R2026x refman
# (Source/win_b64.doc/generated/refman). Not a substitute for a RADE build.
D=$(cd "$(dirname "$0")" && pwd); B="$D/../../caa/HWOSectionBuilder.edu"; M="$B/HWOSectionBuilderCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOSectionBuilderCAA.cpp $M/src/HWOSectionCmd.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -Wall -Wno-unused-variable -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (HWOSectionBuilderCAA + commands)"
