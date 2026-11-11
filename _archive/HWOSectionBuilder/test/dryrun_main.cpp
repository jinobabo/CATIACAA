// dryrun_main.cpp — v01: every DT_HWO_<SHAPE>.txt -> plan (first row) -> self-check + recording builder + SVG
// usage: dryrun <data dir> <out dir>
#include "HWODesignTableText.h"
#include "HWOSectionRules.h"
#include "HWOSectionRunner.h"
#include <cstdio>
#include <fstream>
#include <iostream>
using namespace hwo;
int main(int argc, char** argv)
{
    std::string dir = argc > 1 ? argv[1] : "data", out = argc > 2 ? argv[2] : "test/results";
    int bad = 0; std::ofstream sum((out + "/dryrun_summary.csv").c_str());
    sum << "shape,level,rows,row,parms,segs,csts,bound,formulas,selfcheck,report_lines\n";
    std::ofstream html((out + "/plans.html").c_str());
    html << "<html><body style='margin:0;display:grid;grid-template-columns:repeat(6,360px);gap:4px;background:#ccc'>";
    for (const ShapeInfo& si : SectionRules::Shapes()) {
        std::string p = dir + "/DT_HWO_" + si.code + ".txt", err;
        DesignTableText dt; if (!dt.Read(p, err)) { std::cout << si.code << " READ FAIL " << err << "\n"; ++bad; continue; }
        if (DesignTableText::ShapeFromFileName(p) != si.code) { std::cout << si.code << " filename shape mismatch\n"; ++bad; }
        int rowsOk = 0, worst = 0;
        // self-check every row, report the first
        SectionPlan first;
        for (int r = 0; r < dt.RowCount(); ++r) {
            std::map<std::string, double> n; std::map<std::string, std::string> t; dt.Row(r, n, t);
            SectionPlan P; if (!SectionRules::BuildPlan(si.code, n, t, P, err)) { std::cout << si.code << " row " << r << " PLAN FAIL " << err << "\n"; ++bad; continue; }
            std::vector<std::string> pr = PlanTools::SelfCheck(P);
            if (pr.empty()) ++rowsOk; else { ++bad; worst = 1; std::cout << si.code << " row " << r << ": " << pr[0] << "\n"; }
            if (r == 0) first = P;
        }
        RecordingSectionBuilder rb; SectionRunner run; BuildOptions o; o.dryRun = true; o.dtPath = p;
        BuildSummary s = run.Run(first, rb, o);
        run.WriteReport(out + "/" + si.code + "_report.csv");
        std::ofstream(out + "/" + si.code + "_plan.txt") << PlanTools::Text(first) << "\n--- builder calls ---\n" << [&]{ std::string a; for (auto& c : rb.calls) a += c + "\n"; return a; }();
        std::string svg = PlanTools::Svg(first); std::ofstream(out + "/" + si.code + ".svg") << svg; html << "<div>" << svg << "</div>";
        char b[300]; std::snprintf(b, sizeof b, "%s,%s,%d,%s,%d,%d,%d,%d,%d,%s,%d\n", si.code, LevelName(first.level), dt.RowCount(), first.rowName.c_str(),
            s.parms, s.segs, s.csts, s.cstBound, s.formulas, worst ? "FAIL" : (std::to_string(rowsOk) + "/" + std::to_string(dt.RowCount()) + " OK").c_str(), (int)run.Report().size());
        sum << b; std::cout << b;
    }
    html << "</body></html>";
    std::cout << (bad ? "PROBLEMS: " : "ALL OK ") << bad << "\n";
    return bad ? 1 : 0;
}
