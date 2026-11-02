#!/bin/sh
# Runs HWOCataBuilderCAA::Build on every BuildScript of <all.build> against the recording stubs.
D=$(cd "$(dirname "$0")" && pwd); B="$D/../.."; M="$B/HWOCataImportCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' "$M/src/HWOCataBuilderCAA.cpp" "$M/LocalInterfaces/HWOCataBuilderCAA.h" | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -O2 -w -I"$T" -I"$B/ProtectedInterfaces" -I"$B/HWOCataCore.m/src" -I"$M/LocalInterfaces" "$D/mock_builder_test.cpp" \
    "$M/src/HWOCataBuilderCAA.cpp" "$B"/HWOCataCore.m/src/*.cpp -o "$T/mock" && "$T/mock" "$1"
