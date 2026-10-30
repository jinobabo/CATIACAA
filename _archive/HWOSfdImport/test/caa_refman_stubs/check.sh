#!/bin/sh
# Compile-check the CAA layer (SFD bridge v04 + SDD bridge v04 + builders + v05 B-Rep extractor / STEP-model commands) against stub headers transcribed
# from the R2026x refman (Source/win_b64.doc/generated/refman) and the SDD Use Case sample signatures.
# Not a substitute for a RADE build.
D=$(cd "$(dirname "$0")" && pwd); B="$D/../../caa/HWOSfdImport.edu"; M="$B/HWOSfdImportCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOSfdApiBridge.cpp $M/src/HWOSfdBuilderCAA.cpp $M/src/HWOSddApiBridge.cpp $M/src/HWOSddNav.cpp $M/src/HWOSddBuilderCAA.cpp $M/src/HWOSfdBrepExtractorCAA.cpp $M/src/HWOSfdStepImportCmd.cpp $M/src/HWOSfdImportCmd.cpp $M/src/HWOSfdStepFileCmd.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -Wall -Wno-unused-variable -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (SFD + SDD + v05 STEP model + STEP file)"
