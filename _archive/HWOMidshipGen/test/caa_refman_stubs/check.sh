#!/bin/sh
# Compile-check the HWOMidshipGen CAA layer (bridge + builder + command/dialog) against stub headers transcribed from the
# R2026x refman (Source/win_b64.doc/generated/refman : L1Class.txt + class / interface pages). Not a substitute for a RADE build.
# The add-in (workshop macros, TIE) is not covered (same as HWOStairGen / HWOSfdImport).
D=$(cd "$(dirname "$0")" && pwd); B="$D/../../HWOMidshipGen"; M="$B/HWOMidshipCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOMidBridge.cpp $M/src/HWOMidBuilderCAA.cpp $M/src/HWOMidCmd.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
# v02.1: per-header stubs where the real header matters (missing include -> error here as in RADE, v02 build C2065)
printf '#include "_all.h"\nconst unsigned int CATGRID_LEFT = 1, CATGRID_RIGHT = 2, CATGRID_4SIDES = 15;\n' > "$T/CATDlgGridConstraints.h"
g++ -std=c++14 -Wall -Wno-unused-variable -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (HWOMidshipGen v02.2 : bridge, builder, command/dialog)"
