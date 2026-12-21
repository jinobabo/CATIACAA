// HWOMidFiles.cpp - v01 (see HWOMidFiles.h)
#include "HWOMidFiles.h"
#include "HWOMidCore.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace hwo { namespace mid {

static std::string Env(const char* n) { const char* v = std::getenv(n); return v ? std::string(v) : std::string(); }
static std::string Join(const std::string& d, const std::string& f)
{
    if (d.empty()) return f;
    char last = d[d.size() - 1];
    return (last == '/' || last == '\\') ? d + f : d + "/" + f;            // '/' accepted by the Windows CRT
}

std::string WorkDir()
{
    std::string d = Env("HWO_MID_WORKDIR");
    if (d.empty()) d = Env("TEMP");
    if (d.empty()) d = Env("TMP");
    return d.empty() ? std::string(".") : d;
}
std::string ConfigDir() { std::string d = Env("HWO_MID_CONFIG"); return d.empty() ? WorkDir() : d; }

bool ReadTextFile(const std::string& path, std::string& o)
{
    std::ifstream f(path.c_str(), std::ios::binary); if (!f) return false;
    std::stringstream ss; ss << f.rdbuf(); o = ss.str();
    if (o.size() >= 3 && (unsigned char)o[0] == 0xEF && (unsigned char)o[1] == 0xBB && (unsigned char)o[2] == 0xBF) o = o.substr(3);
    return true;
}
bool WriteTextFile(const std::string& path, const std::string& t)
{
    std::ofstream f(path.c_str(), std::ios::binary); if (!f) return false;
    f << t; return (bool)f;
}

bool ReadSpec(const std::string& tag, Inputs& io)
{
    std::string t; if (!ReadTextFile(Join(WorkDir(), "HWO_MID_" + tag + ".txt"), t)) return false;
    Inputs I = io; if (!InputsFromText(t, I)) return false;
    io = I; return true;
}
bool WriteSpec(const std::string& tag, const Inputs& inp) { return WriteTextFile(Join(WorkDir(), "HWO_MID_" + tag + ".txt"), InputsToText(inp)); }

static int LoadMap(const std::string& path, std::map<std::string, std::string>& m)
{
    std::string t; if (!ReadTextFile(path, t)) return -1;
    std::istringstream in(t); std::string line; int n = 0, row = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.empty() || line[0] == '#' || row++ == 0) continue;          // header line
        size_t c = line.find(','); if (c == std::string::npos) continue;
        std::string k = line.substr(0, c), v = line.substr(c + 1);
        if (!k.empty() && !v.empty()) { m[k] = v; n++; }
    }
    return n;
}

std::string LoadConfig(PlanOptions& o)
{
    std::string d = ConfigDir(), t, r;
    if (ReadTextFile(Join(d, "hwo_mid_options.txt"), t) && LoadOptionsText(t, o)) r += "options OK";
    else r += "options default";
    int s = LoadMap(Join(d, "hwo_mid_section_map.csv"), o.sectionMap), m = LoadMap(Join(d, "hwo_mid_material_map.csv"), o.materialMap);
    r += s < 0 ? ", section map none (demo names used)" : ", section map " + std::to_string(s);
    r += m < 0 ? ", material map none (demo grades used)" : ", material map " + std::to_string(m);
    return r + " (" + d + ")";
}

std::string WriteOutputs(const Model& m, const MidPlan& p, const std::string& report, const std::string& iso)
{
    std::string d = WorkDir(), b = "HWO_MID_" + p.tag;
    if (m.ok) {
        WriteTextFile(Join(d, b + "_buildplan.json"), BuildPlanJson(m, iso));
        WriteTextFile(Join(d, b + "_scantling.csv"), ScantCsv(m));
    }
    WriteTextFile(Join(d, b + "_plan.csv"), PlanCsv(p));
    WriteTextFile(Join(d, b + "_report.txt"), report);
    return d;
}

}} // namespace hwo::mid
