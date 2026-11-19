// scheme_check_main.cpp - console run of the core (same flow as the CATIA "Scheme Check" command)
//   scheme_check <schemeDir> <configDir: GenTab_FR.csv GenTab_LP.csv> [slot_rules.json|-] [dump.json] [buildspec.json] [report.csv]
#include "HWOSchCore.h"
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace hwosch;
static std::string Read(const std::string& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: scheme_check <dir> [rules.json] [dump.json] [spec.json] [report.csv]\n"; return 2; }
    std::string sdir = argv[1], dir = argc > 2 ? argv[2] : argv[1]; argv++; argc--; std::vector<SchemeFile> files; std::vector<std::string> names;
    if (DIR* d = opendir(sdir.c_str())) { while (dirent* e = readdir(d)) { std::string n = e->d_name; if (n.size() > 4) { std::string ext = n.substr(n.size() - 4); for (auto& c : ext) c = (char)tolower(c); if (ext == ".sch") names.push_back(n); } } closedir(d); }
    std::sort(names.begin(), names.end());
    for (auto& n : names) files.push_back({ n, Read(sdir + "/" + n) });
    Tables T; std::string err; if (!LoadTablesCsv(Read(dir + "/GenTab_FR.csv"), Read(dir + "/GenTab_LP.csv"), T, err)) { std::cerr << err << "\n"; return 1; }
    Folder F = ReadFolder(files); ResolveOptions opt; if (getenv("APPROX") && std::string(getenv("APPROX")) == "0") opt.approx.on = false; Result R = ResolveAll(F, T, opt);
    int applied = 0; if (argc > 2 && std::string(argv[2]) != "-") { SlotRuleTable rules; if (!LoadSlotRules(Read(argv[2]), rules, err)) { std::cerr << err << "\n"; return 1; } applied = ApplySlotRules(R, rules); }
    int ok = 0, slots = 0; for (auto& p : R.panels) if (p && p->status == "ok") ok++; for (auto& p : R.panels) if (p) slots += (int)p->slots.size(); for (auto& g : R.ghosts) slots += (int)g->slots.size();
    std::printf("panels %zu ok %d ghosts %zu slots %d withRule %d\n", R.panels.size(), ok, R.ghosts.size(), slots, applied);
    if (argc > 3) std::ofstream(argv[3], std::ios::binary) << DumpCanonicalJson(R);
    if (argc > 4) std::ofstream(argv[4], std::ios::binary) << BuildSpecJson(R, T.proj, "DM222", false);
    if (argc > 5) std::ofstream(argv[5], std::ios::binary) << ReportCsv(R);
    return 0;
}
