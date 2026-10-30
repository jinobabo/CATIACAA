// ConsoleSddBuilder.h - dry-run builder (v04, SDD target): prints the SDD products and the
// CAA call sequence HWOSddApiBridge would issue. SRS simulated from the grid file (as ConsoleBuilder).
#ifndef ConsoleSddBuilder_H
#define ConsoleSddBuilder_H
#include "ConsoleBuilder.h"
namespace hwo {
class ConsoleSddBuilder : public ConsoleBuilder {
public:
    explicit ConsoleSddBuilder(const GridSnapper& g, const std::string& plateObject = "PANEL") : ConsoleBuilder(g), obj_(plateObject) {}
    BuildResult Begin(const ImportOptions&) override {
        std::printf("[BEGIN] SDD root product (CATISddUseProductFactoryExt on root occurrence); SRS product = root part (simulated from grid)\n");
        std::printf("        absolute planes / trace lines -> 3D shape product 'HWO_SDD_Ref'\n");
        return BuildResult::Ok("CTX");
    }
    BuildResult CreateSupportPanel(const PlaneDef& p, double t) override {
        std::printf("[PRODUCT %s] temporary support on %s t=%.1f\n", obj_.c_str(), p.key.c_str(), t);
        return BuildResult::Ok("SUP_" + p.key);
    }
    BuildResult CreatePlate(const MemberRecord& m, const PlaneDef& p, const std::vector<std::string>& lim) override {
        bool panel = obj_ != "PLATE";
        std::printf("[PRODUCT %s] %-18s %s -> %s\n", panel ? "Panel" : "Plate", m.memberId.c_str(),
                    panel ? "CreateProductPanel" : "CreateProductPlate", panel ? "GetPanel" : "GetPlate");
        std::printf("        SetCategory(Panel) SetName(%s) | SetSupport(%s, ctx=%s, ctx=this product) | Material on product: %s\n",
                    m.memberId.c_str(), p.srsId.empty() ? ("HWO_REF " + p.key).c_str() : p.gridRef.c_str(),
                    p.srsId.empty() ? "HWO_SDD_Ref" : "SRS product", m.material.empty() ? "-" : m.material.c_str());
        std::printf("        thickness %.1f, throw(%.0f,%.0f,%.0f) | limits (ctx each):", m.thickness, m.throwDir.x, m.throwDir.y, m.throwDir.z);
        for (const std::string& l : lim) std::printf(" %s", l.c_str());
        std::printf("\n        LimitDetailLevel=Coarse | CATISddUsePlatesMngt::Run()\n");
        return BuildResult::Ok("SDD_" + m.memberId);
    }
    BuildResult CreateStiffener(const MemberRecord& m, const std::string& sup, const TraceDef& t) override {
        std::printf("[PRODUCT Stiffener] %-18s %-3s %-20s root->AddStiffener -> GetStiffener | material on product\n",
                    m.memberId.c_str(), m.sectionType.c_str(), (m.catalogName.empty() ? m.section : m.catalogName).c_str());
        if (t.mode == "SURFSURF")
            std::printf("        SurfSurf: First=(%s function, %s product) Second=(%s, SRS product) offset %.1f | limits: %s\n",
                        sup.c_str(), sup.c_str(), t.webPlaneName.c_str(), t.webOffset,
                        m.endLimit == "PANEL_BOUNDARY" ? "ExplicitLimits() from support plate"
                                                       : ("ExplicitLimits() + " + t.startLimitName + " .. " + t.endLimitName).c_str());
        else
            std::printf("        OnCurve: Reference=(%s function, product) Curve=(line in HWO_SDD_Ref) P0(%.0f,%.0f,%.0f) P1(%.0f,%.0f,%.0f) | %s\n",
                        sup.c_str(), m.p0.x, m.p0.y, m.p0.z, m.p1.x, m.p1.y, m.p1.z,
                        sup.compare(0, 4, "SUP_") == 0 ? "length = trace (temporary support, no ExplicitLimits)" : "ExplicitLimits()");
        return BuildResult::Ok(m.memberId);
    }
    BuildResult End(bool commit) override { std::printf("[END] %s (SDD: UpdateAll(root))\n", commit ? "commit" : "rollback/dry-run"); return BuildResult::Ok("CTX"); }
private:
    std::string obj_;
};
}
#endif
