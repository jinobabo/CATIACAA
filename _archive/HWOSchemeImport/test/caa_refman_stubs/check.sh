#!/bin/sh
# Compile-check the HWOSchemeImport CAA layer (scheme bridge + SFD/SDD builders + commands + add-in + copied
# HWOSfdImport v05.1 bridges) against stub headers transcribed from the R2026x refman (Source/win_b64.doc/generated/refman).
# Not a substitute for a RADE build.
D=$(cd "$(dirname "$0")" && pwd); B="$D/../../HWOSchemeImport.edu"; M="$B/HWOSchemeCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOSfdApiBridge.cpp $M/src/HWOSddApiBridge.cpp $M/src/HWOSddNav.cpp $M/src/HWOSchApiBridge.cpp $M/src/HWOSchBuilderCAA.cpp $M/src/HWOSchemeCmd.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++14 -Wall -Wno-unused-variable -Wno-unused-function -Wno-misleading-indentation -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (HWOSchemeImport v01: bridges + builders + commands)"
