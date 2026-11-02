#!/bin/sh
# Compile-check the stair CAA layer (bridge + builder + command/dialog) against stub headers transcribed
# from the R2026x refman (Source/win_b64.doc/generated/refman: L1Class.txt + class pages). Not a substitute for a RADE build.
# The add-in (workshop macros, TIE) is not covered (same as HWOSfdImport v05.1).
D=$(cd "$(dirname "$0")" && pwd); B="$D/../../caa/HWOStairGen.edu"; M="$B/HWOStairCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOStairBridge.cpp $M/src/HWOStairBuilderCAA.cpp $M/src/HWOStairCmd.cpp $M/src/HWOStairSddNav.cpp $M/src/HWOStairSddBridge.cpp $M/src/HWOStairSddBuilderCAA.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -Wall -Wno-unused-variable -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (SFD + SDD bridge, builders, command/dialog)"
