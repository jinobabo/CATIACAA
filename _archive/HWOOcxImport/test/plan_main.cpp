// plan_main.cpp - dry run of the v02 SFD plate plan (same core as the CATIA command).  usage: plan_main <file> [options.txt] [out.csv]
#include "HWOOcxRun.h"
#include "HWOOcxPlan.h"
#include <cstdio>
#include <iostream>
using namespace hwo::ocx;
int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    RunOutput r; RunCheck(argv[1], r, "/tmp");
    SfdOptions o; std::string err, txt;
    if (argc > 2 && ReadUtf8File(argv[2], txt)) LoadSfdOptions(txt, o, err);
    if (!err.empty()) std::cerr << err;
    SfdPlan p = PlanSfdPlates(r.model, r.result, o);
    std::cout << "set: " << p.setName << "\n" << p.Summary();
    if (argc > 3) WriteUtf8File(argv[3], p.Csv());
    for (size_t i = 0; i < p.skipped.size() && i < 10; i++) std::cout << "  SKIP " << p.skipped[i].name << " : " << p.skipped[i].reason << "\n";
    return 0;
}
