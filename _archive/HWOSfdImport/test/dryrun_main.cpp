// dryrun_main.cpp - out-of-CATIA test of the core logic.
//   dryrun <params.csv> [grid.csv] [report.csv] [SFD|SDD|SDD_PLATE]   (v04: target)
#include "HWOSfdParamReader.h"
#include "HWOSfdImportPlanner.h"
#include "ConsoleBuilder.h"
#include "ConsoleSddBuilder.h"
#include <cstdio>
using namespace hwo;
int main(int argc, char** argv)
{
    if (argc < 2) { std::printf("usage: dryrun params.csv [grid.csv] [report.csv]\n"); return 2; }
    std::vector<MemberRecord> mem; std::vector<std::string> err;
    if (!SfdParamReader().Read(argv[1], mem, err)) { for (auto& e : err) std::printf("ERR %s\n", e.c_str()); return 1; }
    GridSnapper grid;
    std::string gpath = (argc > 2) ? argv[2] : "";
    if (gpath.empty()) { std::string p(argv[1]); gpath = p.substr(0, p.size() - 4) + "_grid.csv"; }   // same rule as the CATIA command
    if (gpath != "-") { std::vector<std::string> gErr; if (grid.Load(gpath, gErr)) std::printf("grid: %s\n", gpath.c_str()); }
    for (auto& e : err) std::printf("WARN %s\n", e.c_str());
    ImportOptions opt; opt.dryRun = true; opt.defaultMaterial = "STEEL (TBD)";
    std::string target = argc > 4 ? argv[4] : "SFD";
    opt.targetModel = target.compare(0, 3, "SDD") == 0 ? "SDD" : "SFD";
    opt.sddPlateObject = target == "SDD_PLATE" ? "PLATE" : "PANEL";
    ConsoleBuilder bSfd(grid);
    ConsoleSddBuilder bSdd(grid, opt.sddPlateObject);
    ISfdBuilder& b = opt.targetModel == "SDD" ? static_cast<ISfdBuilder&>(bSdd) : static_cast<ISfdBuilder&>(bSfd);
    std::printf("target: %s%s\n", opt.targetModel.c_str(), opt.targetModel == "SDD" ? (" (" + opt.sddPlateObject + ")").c_str() : "");
    SfdImportPlanner pl(opt, grid);
    ImportSummary s = pl.Run(mem, b);
    std::printf("SUMMARY total=%d created=%d skipped=%d failed=%d supports(fromPlates=%d created=%d found=%d) planes(srs=%d abs=%d) stiffeners(surfsurf=%d oncurve=%d)\n",
                s.total, s.created, s.skipped, s.failed, s.supportsFromPlates, s.supportsCreated, s.supportsFound, s.srsPlanes, s.absPlanes, s.surfSurf, s.onCurve);
    if (argc > 3 && std::string(argv[3]) != "-") pl.WriteReport(argv[3]);
    return s.failed ? 1 : 0;
}
