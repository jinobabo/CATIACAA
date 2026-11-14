#!/bin/sh
# Syntax-check the CAA layer of HWOSuppRule.edu (command + Design Rules dialog) against refman stub headers. Not a substitute for a RADE build.
# The add-in (workshop macros, TIE) is not covered.
D=$(cd "$(dirname "$0")" && pwd); B="$D/../.."; M="$B/HWOSrlCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOSrlCmd.cpp $M/src/HWOSrlDlg.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -Wall -Wextra -Wno-unused-parameter -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (HWOSrlCmd + HWOSrlDlg)"
