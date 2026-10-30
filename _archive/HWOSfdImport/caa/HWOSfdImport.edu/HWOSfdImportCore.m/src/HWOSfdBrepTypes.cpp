// HWOSfdBrepTypes.cpp  -  v05 : neutral B-Rep helpers + text dump
#include "HWOSfdBrepTypes.h"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <algorithm>

namespace hwo {

static Vec3 Cross(const Vec3& a, const Vec3& b) { return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }

void BrepComputeFace(BrepFace& f)
{
    f.planar = false; f.n = Vec3(); f.d = 0; f.area = 0;
    if (f.loops.empty() || f.loops[0].size() < 3) return;
    const std::vector<Vec3>& o = f.loops[0];
    Vec3 nv;                                                     // Newell normal of the outer loop
    for (size_t k = 0; k < o.size(); ++k) {
        const Vec3& a = o[k]; const Vec3& c = o[(k + 1) % o.size()];
        nv.x += (a.y - c.y) * (a.z + c.z); nv.y += (a.z - c.z) * (a.x + c.x); nv.z += (a.x - c.x) * (a.y + c.y);
    }
    double area2 = nv.Norm();
    if (area2 > 1e-9) f.n = nv * (1.0 / area2);
    f.area = area2 / 2;
    double dev = 0;
    if (area2 > 1e-9) for (const Vec3& p : o) dev = std::max(dev, std::fabs((p - o[0]).Dot(f.n)));
    f.planar = (f.kind == BrepSurfKind::Plane) || (area2 > 1e-9 && dev < 1e-3);
    if (f.planar) f.d = f.n.Dot(o[0]);
    (void)Cross;
}

void BrepComputeSolid(BrepSolid& s)
{
    bool first = true;
    for (BrepFace& f : s.faces) {
        BrepComputeFace(f);
        for (const auto& l : f.loops) for (const Vec3& p : l) {
            if (first) { s.lo = s.hi = p; first = false; continue; }
            s.lo = Vec3(std::min(s.lo.x, p.x), std::min(s.lo.y, p.y), std::min(s.lo.z, p.z));
            s.hi = Vec3(std::max(s.hi.x, p.x), std::max(s.hi.y, p.y), std::max(s.hi.z, p.z));
        }
    }
}

bool BrepWrite(const std::string& path, const std::vector<BrepSolid>& solids)
{
    FILE* fp = std::fopen(path.c_str(), "w");
    if (!fp) return false;
    std::fprintf(fp, "HWO-BREP 1\n");
    for (const BrepSolid& s : solids) {
        std::fprintf(fp, "SOLID %s|%s\n", s.name.c_str(), s.sourceName.c_str());
        for (const BrepFace& f : s.faces) {
            const char* k = f.kind == BrepSurfKind::Plane ? "PLANE" : (f.kind == BrepSurfKind::Cylinder ? "CYLINDER" : "OTHER");
            std::fprintf(fp, "FACE %s %.6f %.9f %.9f %.9f\n", k, f.radius, f.axis.x, f.axis.y, f.axis.z);
            for (size_t i = 0; i < f.loops.size(); ++i) {
                std::fprintf(fp, "LOOP %s %d\n", i == 0 ? "OUTER" : "INNER", (int)f.loops[i].size());
                for (const Vec3& p : f.loops[i]) std::fprintf(fp, "%.6f %.6f %.6f\n", p.x, p.y, p.z);
            }
        }
        std::fprintf(fp, "ENDSOLID\n");
    }
    std::fclose(fp);
    return true;
}

bool BrepRead(const std::string& path, std::vector<BrepSolid>& solids, std::vector<std::string>& errors)
{
    std::ifstream in(path.c_str());
    if (!in) { errors.push_back("cannot open " + path); return false; }
    std::string line; int no = 0;
    BrepSolid* s = NULL; BrepFace* f = NULL; std::vector<Vec3>* loop = NULL; int left = 0;
    while (std::getline(in, line)) {
        ++no;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        if (left > 0) {
            std::istringstream ss(line); Vec3 p;
            if (!(ss >> p.x >> p.y >> p.z)) { errors.push_back("line " + std::to_string(no) + ": bad point"); return false; }
            loop->push_back(p); --left; continue;
        }
        std::istringstream ss(line); std::string tag; ss >> tag;
        if (tag == "HWO-BREP") continue;
        if (tag == "SOLID") {
            std::string rest = line.substr(6); size_t bar = rest.find('|');
            solids.push_back(BrepSolid());
            s = &solids.back(); f = NULL;
            s->name = rest.substr(0, bar); s->sourceName = bar == std::string::npos ? "" : rest.substr(bar + 1);
        } else if (tag == "FACE" && s) {
            std::string k; s->faces.push_back(BrepFace()); f = &s->faces.back();
            ss >> k >> f->radius >> f->axis.x >> f->axis.y >> f->axis.z;
            f->kind = k == "PLANE" ? BrepSurfKind::Plane : (k == "CYLINDER" ? BrepSurfKind::Cylinder : BrepSurfKind::Other);
        } else if (tag == "LOOP" && f) {
            std::string loc; ss >> loc >> left;
            f->loops.push_back(std::vector<Vec3>()); loop = &f->loops.back();
        } else if (tag == "ENDSOLID") {
            if (s) BrepComputeSolid(*s);
            s = NULL; f = NULL;
        } else {
            errors.push_back("line " + std::to_string(no) + ": unexpected '" + tag + "'");
            return false;
        }
    }
    return true;
}

} // namespace hwo
