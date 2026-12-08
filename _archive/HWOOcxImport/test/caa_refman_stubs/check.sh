#!/bin/sh
# Compile-check the HWOOcxImport CAA command (HWOOcxCheckCmd) against stub headers transcribed from the R2026x refman.
# Not a substitute for a RADE build. The add-in (workshop macros, TIE) is not covered (same as HWOStairGen / HWOMidshipGen).
D=$(cd "$(dirname "$0")" && pwd); B="$D/../../HWOOcxImport"; M="$B/HWOOcxCAA.m"; T=$(mktemp -d)
cp "$D/_all.h" "$T/"
SRC="$M/src/HWOOcxCheckCmd.cpp"
for h in $(grep -ho '#include "[A-Za-z_0-9]*\.h"' $SRC $M/LocalInterfaces/*.h | sed 's/#include "//;s/"//' | sort -u); do
  case $h in HWO*) ;; *) echo '#include "_all.h"' > "$T/$h";; esac
done
for def in "" "-D_WIN32"; do
  if [ -n "$def" ]; then printf '#pragma once\ntypedef unsigned int UINT; typedef unsigned long DWORD; typedef int BOOL; typedef const char* LPCCH;\n#define CP_UTF8 65001\nint WideCharToMultiByte(UINT,DWORD,const wchar_t*,int,char*,int,const char*,BOOL*);\n' > "$T/windows.h"; fi
  g++ -std=c++14 -Wall -Wextra -Wno-unused-parameter -fsyntax-only $def -I"$T" -I"$B/ProtectedInterfaces" -I"$M/LocalInterfaces" $SRC || exit 1
done
echo "STUB CHECK OK (HWOOcxImport v01 : HWOOcxCheckCmd, Linux + _WIN32 paths)"
