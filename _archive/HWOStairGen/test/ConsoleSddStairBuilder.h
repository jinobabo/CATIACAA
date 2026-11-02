// ConsoleSddStairBuilder.h - v02 dry run of HWOStairSddBuilderCAA: same RefGeomCache, same call order.
//   Writes the SDD object list the CATIA command will create (one line per CAA creation call):
//     REF_POINT / REF_PLANE : GSD feature in the reference product (set HWO_STAIR_<tag>)
//     SDD_MEMBER            : CreateProductMember, Pt-Pt, start / end point names
//     SDD_PLATE             : CreateProductPlate, support plane + limit planes, thickness, throw axis
#ifndef ConsoleSddStairBuilder_H
#define ConsoleSddStairBuilder_H
#include "HWOIStairBuilder.h"
#include "HWOStairPlanner.h"
#include "HWOStairRefGeom.h"
#include <cstdio>
#include <memory>
namespace hwo { namespace stair {
class ConsoleSddStairBuilder : public IStairBuilder {
public:
    explicit ConsoleSddStairBuilder(FILE* f, const std::string& ref = "HWO_SDD_Ref") : _f(f), _ref(ref) {}
    int nMembers = 0, nPlates = 0;
    std::unique_ptr<RefGeomCache> geom;
    BuildResult Begin(const StairPlan& p, int& del) override {
        del = 0; geom.reset(new RefGeomCache(p.params.tag));
        std::fprintf(_f, "# SDD BEGIN tag=%s ref_product=%s set=HWO_STAIR_%s\n", p.params.tag.c_str(), _ref.c_str(), p.params.tag.c_str());
        std::fprintf(_f, "kind,name,detail\n"); return BuildResult(true, ""); }
    std::string Pt(const Vec3& v) { bool n; int k = geom->Point(v, n); const RefPoint& r = geom->points[k];
        if (n) std::fprintf(_f, "REF_POINT,%s,%.3f %.3f %.3f\n", r.name.c_str(), r.p.x, r.p.y, r.p.z);
        return r.name; }
    std::string Pl(int k) { const RefPlane& r = geom->planes[k];
        if (_done.size() <= (size_t)k) _done.resize(k + 1, 0);
        if (!_done[k]) { _done[k] = 1; std::fprintf(_f, "REF_PLANE,%s,%.5f %.5f %.5f %.2f\n", r.name.c_str(), r.a, r.b, r.c, r.d); }
        return r.name; }
    BuildResult CreateMember(const MemberSpec& m) override {
        std::string a = Pt(m.p1), b = Pt(m.p2); nMembers++;
        std::fprintf(_f, "SDD_MEMBER,%s,Beam %s anchor=%s beta=%.1f start=%s end=%s\n", m.id.c_str(), m.section.c_str(), m.anchor.c_str(), m.betaDeg, a.c_str(), b.c_str());
        return BuildResult(true, m.id); }
    BuildResult CreatePlate(const PlateSpec& p) override {
        PlateGeom g; std::vector<int> fresh;
        if (!geom->Plate(p, g, fresh)) return BuildResult(false, p.id, "degenerate");
        std::string sup = Pl(g.support), lim;
        for (size_t i = 0; i < g.limits.size(); i++) { lim += (i ? "|" : ""); lim += Pl(g.limits[i]); }
        nPlates++;
        std::fprintf(_f, "SDD_PLATE,%s,Panel t=%.1f support=%s limits=%s throw_axis=%d\n", p.id.c_str(), p.thkMm, sup.c_str(), lim.c_str(), g.throwAxis);
        return BuildResult(true, p.id); }
    BuildResult End(bool c) override {
        std::fprintf(_f, "# SDD END commit=%d products=%d (members %d, plates %d) ref points=%zu planes=%zu\n", c ? 1 : 0,
                     nMembers + nPlates, nMembers, nPlates, geom->points.size(), geom->planes.size());
        return BuildResult(true, ""); }
private:
    FILE* _f; std::string _ref; std::vector<int> _done;
};
}}
#endif
