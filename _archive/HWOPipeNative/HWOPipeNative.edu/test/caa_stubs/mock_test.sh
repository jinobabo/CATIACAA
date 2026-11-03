#!/bin/sh
# Runs HWOPipeNativeBuilder::Build on a Build script (.hnb) against the recording stubs (see mock_builder_test.cpp).
D=$(cd "$(dirname "$0")" && pwd); B="$D/../.."; M="$B/HWOPipeNativeCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' "$M/src/HWOPipeNativeBuilder.cpp" "$M/LocalInterfaces/HWOPipeNativeBuilder.h" | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++14 -O2 -w -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" "$D/mock_builder_test.cpp" "$M/src/HWOPipeNativeBuilder.cpp" "$B/HWOPipeNativeCore.m/src/HWOPipeNativePlan.cpp" -o "$T/mock" && "$T/mock" "$1"
