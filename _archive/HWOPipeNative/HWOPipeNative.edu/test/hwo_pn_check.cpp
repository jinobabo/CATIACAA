// hwo_pn_check.cpp (v01) — console: read a Build script (.hnb), print the summary and the consistency check.
//   g++ -std=c++11 -I ProtectedInterfaces HWOPipeNativeCore.m/src/HWOPipeNativePlan.cpp test/hwo_pn_check.cpp -o hwo_pn_check
//   ./hwo_pn_check plan.hnb
#include "HWOPipeNativePlan.h"
#include <cstdio>
int main(int argc, char **argv)
{
  if (argc < 2) { fprintf(stderr, "usage: hwo_pn_check <file.hnb>\n"); return 2; }
  HWOPN::Plan P; std::string err;
  if (!HWOPN::ReadPlan(argv[1], P, err)) { fprintf(stderr, "READ ERROR: %s\n", err.c_str()); return 1; }
  HWOPN::CheckResult C = HWOPN::Check(P);
  fputs(HWOPN::Summary(P, C).c_str(), stdout);
  return (C.connBad || C.portMissing || C.refMissing) ? 3 : 0;
}
