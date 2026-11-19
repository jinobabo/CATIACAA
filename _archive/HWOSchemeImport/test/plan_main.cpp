// plan_main.cpp - dry run of the SFD / SDD build plan (ConsoleSchBuilder) on a scheme folder
//   plan <schemeDir> <configDir: GenTab_FR.csv GenTab_LP.csv [slot_rules.json endcut_map.csv ...]> <SFD|SDD> [plan.csv] [log.txt]
#include "HWOSchPlanner.h"
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace hwosch;
static std::string Read(const std::string& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
int main(int argc, char** argv) {
    if (argc < 3) return 2;
    std::string sdir = argv[1], dir = argv[2]; argv++; argc--; std::vector<std::string> names; std::vector<SchemeFile> files;
    if (DIR* d = opendir(sdir.c_str())) { while (dirent* e = readdir(d)) { std::string n = e->d_name; if (n.size() > 4 && (n.substr(n.size() - 4) == ".sch" || n.substr(n.size() - 4) == ".SCH")) names.push_back(n); } closedir(d); }
    std::sort(names.begin(), names.end()); for (auto& n : names) files.push_back({ n, Read(sdir + "/" + n) });
    Tables T; std::string err; if (!LoadTablesCsv(Read(dir + "/GenTab_FR.csv"), Read(dir + "/GenTab_LP.csv"), T, err)) { std::cerr << err; return 1; }
    Result R = ResolveAll(ReadFolder(files), T, ResolveOptions());
    SlotRuleTable rules; std::string rj = Read(dir + "/slot_rules.json"); if (!rj.empty() && LoadSlotRules(rj, rules, err)) ApplySlotRules(R, rules);
    BuildOptions o; o.target = argv[2]; o.slots = o.endcuts = (o.target == "SDD");
    std::string em = Read(dir + "/endcut_map.csv"); if (!em.empty()) LoadMapCsv(em, o.endcutMap, err);
    ConsoleSchBuilder b; PlanReport rep = ExecutePlan(R, o, b);
    std::printf("%s\n", rep.Summary().c_str());
    if (argc > 3) std::ofstream(argv[3], std::ios::binary) << rep.Csv();
    if (argc > 4) { std::ofstream f(argv[4], std::ios::binary); for (auto& l : b.log) f << l << "\n"; }
    return 0;
}
