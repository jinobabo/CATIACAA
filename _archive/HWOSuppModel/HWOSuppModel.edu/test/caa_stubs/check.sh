#!/bin/sh
# Syntax-check the CAA layer of HWOSuppModel.edu against refman stub headers. Not a substitute for a RADE build.
# Needs HWOSuppRule.edu (OUT-223) next to this framework: RULE=<path to HWOSuppRule.edu> (default ../../../HWOSuppRule_CAA_v01/HWOSuppRule.edu)
D=$(cd "$(dirname "$0")" && pwd); B="$D/../.."; M="$B/HWOSmdCAA.m"; T=$(mktemp -d)
RULE=${RULE:-$B/../../HWOSuppRule_CAA_v01/HWOSuppRule.edu}
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOSmdCatia.cpp $M/src/HWOSmdSddNav.cpp $M/src/HWOSmdCreateDlg.cpp $M/src/HWOSmdCmd.cpp $M/src/HWOSmdUpdateActor.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h $B/ProtectedInterfaces/HWOSmdCatia.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -Wall -Wextra -Wno-unused-parameter -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$RULE/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (HWOSmdCatia + SddNav + CreateDlg + Cmd + UpdateActor)"
