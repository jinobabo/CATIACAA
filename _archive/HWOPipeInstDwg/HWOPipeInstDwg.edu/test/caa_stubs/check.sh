#!/bin/sh
# Syntax-check the CAA layer of HWOPipeInstDwg.edu (extractor, writer, command) against the refman stub headers. Not a substitute for a RADE build.
D=$(cd "$(dirname "$0")" && pwd); B="$D/../.."; M="$B/HWOPidCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOPidExtractor.cpp $M/src/HWOPidWriter.cpp $M/src/HWOPidCmd.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -Wall -Wextra -Wno-unused-parameter -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (HWOPidExtractor + HWOPidWriter + HWOPidCmd)"
