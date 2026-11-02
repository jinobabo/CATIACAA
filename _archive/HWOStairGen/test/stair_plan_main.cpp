// stair_plan_main: dry run of the CATIA command.  usage: stair_plan [KEY=VALUE;...] [out.csv]
//   keys = spec text keys (TAG H W A RMAX RMODE RFIX X Y Z HEAD RAIL ENDS SUP LIPS)
#include "HWOStairPlanner.h"
#include "ConsoleStairBuilder.h"
#include <cstdio>
#include <string>
using namespace hwo::stair;
int main(int argc, char** argv) {
    StairParams p;
    if (argc > 1) StairPlanner::FromSpecText(argv[1], p);
    StairPlan plan = StairPlanner::Plan(p);
    std::printf("%s\n", StairPlanner::Summary(plan).c_str());
    for (auto& w : plan.warnings) std::printf("WARN %s\n", w.c_str());
    for (auto& e : plan.errors) std::printf("NG   %s\n", e.c_str());
    FILE* f = argc > 2 ? std::fopen(argv[2], "w") : stdout;
    if (!f) return 2;
    ConsoleStairBuilder b(f);
    BuildSummary s = BuildStair(plan, b);
    if (f != stdout) std::fclose(f);
    std::printf("members %d ok / %d failed, plates %d ok / %d failed\n", s.membersOk, s.membersFailed, s.platesOk, s.platesFailed);
    return plan.ok() ? 0 : 1;
}
