#!/bin/sh
# v05: runs the B-Rep extractor (HWOSfdBrepExtractorCAA::ExtractBody) on a mock CGM box + recognizer.
D=$(cd "$(dirname "$0")" && pwd); B="$D/../../caa/HWOSfdImport.edu"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' "$B/HWOSfdImportCAA.m/src/HWOSfdBrepExtractorCAA.cpp" "$B/HWOSfdImportCAA.m/LocalInterfaces/HWOSfdBrepExtractorCAA.h" | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -w -I"$T" -I"$B/ProtectedInterfaces" -I"$B/HWOSfdImportCAA.m/LocalInterfaces" "$D/mock_extractor_test.cpp" \
    "$B/HWOSfdImportCAA.m/src/HWOSfdBrepExtractorCAA.cpp" "$B"/HWOSfdImportCore.m/src/HWOSfdBrep*.cpp \
    -Wl,--unresolved-symbols=ignore-all -o "$T/mock" 2>/dev/null && "$T/mock"
