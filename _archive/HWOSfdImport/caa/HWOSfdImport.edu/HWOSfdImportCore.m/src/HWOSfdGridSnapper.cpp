// HWOSfdGridSnapper.cpp
#include "HWOSfdGridSnapper.h"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cstdlib>
#include <cctype>

namespace hwo {

bool GridSnapper::Load(const std::string& path, std::vector<std::string>& errors)
{
    std::ifstream in(path.c_str());
    if (!in) { errors.push_back("grid file not found: " + path); return false; }
    std::string line; int n = 0;
    while (std::getline(in, line)) {
        ++n;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#' || line.compare(0, 4, "axis") == 0) continue;
        std::vector<std::string> f; std::stringstream ss(line); std::string c;
        while (std::getline(ss, c, ',')) f.push_back(c);
        if (f.size() < 3 || f[0].empty() || f[1].empty() || f[2].empty()) { errors.push_back("grid line " + std::to_string(n) + " invalid"); continue; }
        GridLine g;
        g.axis = (char)std::toupper((unsigned char)f[0][0]); g.name = f[1]; g.pos = std::atof(f[2].c_str());
        if (f.size() >= 7 && !f[3].empty()) {
            g.family = f[3]; g.index = std::atoi(f[4].c_str());
            g.spacing = std::atof(f[5].c_str()); g.base = std::atof(f[6].c_str()); g.hasFamily = true;
        }
        if (f.size() >= 8) g.srsName = f[7];
        lines_.push_back(g);
    }
    return true;
}

const GridLine* GridSnapper::FindAt(char axis, double value, double tol) const
{
    for (const GridLine& g : lines_) if (g.axis == axis && std::fabs(g.Position() - value) <= tol) return &g;
    return nullptr;
}

const GridLine* GridSnapper::Find(const std::string& name) const
{
    for (const GridLine& g : lines_) if (g.name == name) return &g;
    return nullptr;
}

std::vector<GridFamily> GridSnapper::Families() const
{
    std::vector<GridFamily> out;
    for (const GridLine& g : lines_) {
        if (!g.hasFamily) continue;
        bool seen = false;
        for (const GridFamily& f : out) if (f.name == g.family) seen = true;
        if (!seen) { GridFamily f; f.name = g.family; f.axis = g.axis; f.spacing = g.spacing; f.base = g.base; out.push_back(f); }
    }
    return out;
}

std::string GridSnapper::Reference(char axis, double v) const
{
    const GridLine* best = nullptr;
    for (const GridLine& g : lines_)
        if (g.axis == axis && (!best || std::fabs(v - g.Position()) < std::fabs(v - best->Position()))) best = &g;
    if (!best) return "";
    double d = v - best->Position();
    char buf[64];
    if (std::fabs(d) < 0.05) std::snprintf(buf, sizeof buf, "%s+0", best->name.c_str());
    else std::snprintf(buf, sizeof buf, "%s%+.1f", best->name.c_str(), d);
    return buf;
}

bool GridSnapper::OnGrid(char axis, double v, double tol) const
{
    for (const GridLine& g : lines_) if (g.axis == axis && std::fabs(v - g.Position()) <= tol) return true;
    return false;
}

} // namespace hwo
