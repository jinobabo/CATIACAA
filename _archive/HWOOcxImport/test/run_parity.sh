#!/bin/sh
# C++ reader vs independent Python reader, byte-for-byte dump comparison.   usage: ./run_parity.sh <file.ocx> [...]
cd "$(dirname "$0")"
g++ -std=c++14 -O2 -I../HWOOcxImport/ProtectedInterfaces -o dump_cpp dump_main.cpp ../HWOOcxImport/HWOOcxCAA.m/src/HWOOcxXml.cpp ../HWOOcxImport/HWOOcxCAA.m/src/HWOOcxReader.cpp || exit 1
rc=0
for f in "$@"; do
  ./dump_cpp "$f" > /tmp/ocx_cpp.tsv; python3 -I ref_dump.py "$f" > /tmp/ocx_py.tsv
  n=$(wc -l < /tmp/ocx_cpp.tsv)
  if cmp -s /tmp/ocx_cpp.tsv /tmp/ocx_py.tsv; then echo "PARITY OK  $f  ($n lines identical)"; head -1 /tmp/ocx_cpp.tsv
  else echo "PARITY DIFF $f"; diff /tmp/ocx_cpp.tsv /tmp/ocx_py.tsv | head -20; rc=1; fi
done
exit $rc
