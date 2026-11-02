// ConsoleStairBuilder.h - dry-run builder: writes the creation plan as CSV (same calls as the CATIA builder)
#ifndef ConsoleStairBuilder_H
#define ConsoleStairBuilder_H
#include "HWOIStairBuilder.h"
#include <cstdio>
namespace hwo { namespace stair {
class ConsoleStairBuilder : public IStairBuilder {
public:
    explicit ConsoleStairBuilder(FILE* f) : _f(f) {}
    BuildResult Begin(const StairPlan& p, int& del) override {
        del = 0; std::fprintf(_f, "# BEGIN tag=%s spec=%s\n", p.params.tag.c_str(), StairPlanner::ToSpecText(p.params).c_str());
        std::fprintf(_f, "kind,id,role,section_or_thk,anchor,beta,x1,y1,z1,x2,y2,z2,extra\n"); return BuildResult(true, ""); }
    BuildResult CreateMember(const MemberSpec& m) override {
        std::fprintf(_f, "M,%s,%s,%s,%s,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,\n", m.id.c_str(), m.role.c_str(), m.section.c_str(), m.anchor.c_str(), m.betaDeg,
                     m.p1.x, m.p1.y, m.p1.z, m.p2.x, m.p2.y, m.p2.z); return BuildResult(true, m.id); }
    BuildResult CreatePlate(const PlateSpec& p) override {
        std::fprintf(_f, "P,%s,%s,%.2f,,,", p.id.c_str(), p.role.c_str(), p.thkMm);
        for (size_t i = 0; i < p.poly.size(); i++) std::fprintf(_f, "%s%.3f %.3f %.3f", i ? "|" : "", p.poly[i].x, p.poly[i].y, p.poly[i].z);
        std::fprintf(_f, ",,,,,throw %.0f %.0f %.0f\n", p.throwDir.x, p.throwDir.y, p.throwDir.z); return BuildResult(true, p.id); }
    BuildResult End(bool c) override { std::fprintf(_f, "# END commit=%d\n", c ? 1 : 0); return BuildResult(true, ""); }
private:
    FILE* _f;
};
}}
#endif
