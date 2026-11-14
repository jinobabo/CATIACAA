#!/bin/sh
# Syntax-check the CAA layer of HWOSuppUtil.edu against refman stub headers. Not a substitute for a RADE build.
# Needs HWOSuppRule.edu (OUT-223) and HWOSuppModel.edu (OUT-224) next to it (RULE=, MODEL= to override).
D=$(cd "$(dirname "$0")" && pwd); B="$D/../.."; M="$B/HWOSutCAA.m"; T=$(mktemp -d)
RULE=${RULE:-$B/../../HWOSuppRule_CAA_v01/HWOSuppRule.edu}; MODEL=${MODEL:-$B/../../HWOSuppModel_CAA_v01/HWOSuppModel.edu}
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOSutDlg.cpp $M/src/HWOSutCmd.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h $MODEL/ProtectedInterfaces/HWOSmdCatia.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
g++ -std=c++11 -Wall -Wextra -Wno-unused-parameter -fsyntax-only -I"$T" -I"$B/ProtectedInterfaces" -I"$MODEL/ProtectedInterfaces" -I"$RULE/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC && echo "STUB CHECK OK (HWOSutDlg + HWOSutCmd)"
