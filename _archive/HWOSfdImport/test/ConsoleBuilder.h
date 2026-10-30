// ConsoleBuilder.h - dry-run builder (v03): prints what the CAA builder would create.
// SRS planes are simulated with the grid file (srs_name column).
#ifndef ConsoleBuilder_H
#define ConsoleBuilder_H
#include "HWOISfdBuilder.h"
#include "HWOSfdGridSnapper.h"
#include <cstdio>
#include <vector>
namespace hwo {
class ConsoleBuilder : public ISfdBuilder {
public:
    explicit ConsoleBuilder(const GridSnapper& g) : grid_(g) {}
    std::vector<PlaneDef> existingPanels;   // simulate panels already in the model
    BuildResult Begin(const ImportOptions&) override { std::printf("[BEGIN] open SFD context (SRS simulated from grid file)\n"); return BuildResult::Ok("CTX"); }
    BuildResult ResolveSrsPlane(char axis, double v, const std::string& hint, SrsRef& out) override {
        const GridLine* best = nullptr;
        for (const GridLine& g : grid_.Lines()) {
            if (g.axis != axis || g.srsName.empty()) continue;
            if (!hint.empty()) { if (g.srsName == hint) { best = &g; break; } continue; }
            if (!best || std::fabs(g.Position() - v) < std::fabs(best->Position() - v)) best = &g;
        }
        if (!best) return BuildResult::Fail("no SRS plane");
        out.id = "SRS_" + best->srsName; out.name = best->srsName; out.offset = v - best->Position(); out.srs = true;
        return BuildResult::Ok(out.id);
    }
    BuildResult CreateRefPlane(char axis, double v, SrsRef& out) override {
        char b[64]; std::snprintf(b, sizeof b, "HWO_REF_%c=%.1f", axis, v);
        out.id = b; out.name = b; out.offset = 0; out.srs = false;
        std::printf("[PLANE] %s (absolute reference plane)\n", b);
        return BuildResult::Ok(out.id);
    }
    BuildResult FindSupportPanel(const PlaneDef& p) override {
        for (size_t i = 0; i < existingPanels.size(); ++i)
            if (existingPanels[i].key == p.key) return BuildResult::Ok("PANEL_EXIST_" + std::to_string(i));
        return BuildResult::Fail("not found");
    }
    BuildResult CreateSupportPanel(const PlaneDef& p, double t) override {
        std::printf("[PANEL] temporary support on %s (n=%.0f,%.0f,%.0f) t=%.1f\n", p.key.c_str(), p.normal.x, p.normal.y, p.normal.z, t);
        return BuildResult::Ok("SUP_" + p.key);
    }
    BuildResult CreatePlate(const MemberRecord& m, const PlaneDef& p, const std::vector<std::string>& lim) override {
        std::printf("[PANEL] %-20s t=%.1f support %s throw(%.0f,%.0f,%.0f) limits:", m.memberId.c_str(), m.thickness,
            p.srsId.empty() ? ("absolute " + p.key).c_str() : p.gridRef.c_str(), m.throwDir.x, m.throwDir.y, m.throwDir.z);
        for (const std::string& l : lim) std::printf(" %s", l.c_str());
        std::printf("\n");
        return BuildResult::Ok("PANEL_" + m.memberId);
    }
    BuildResult CreateStiffener(const MemberRecord& m, const std::string& sup, const TraceDef& t) override {
        std::printf("[STIFF] %-20s %-3s %-22s on %-28s web(%.0f,%.0f,%.0f) flg(%.0f,%.0f,%.0f) %s\n",
            m.memberId.c_str(), m.sectionType.c_str(), m.section.c_str(), sup.c_str(),
            m.web.x, m.web.y, m.web.z, m.flange.x, m.flange.y, m.flange.z, m.anchor.c_str());
        if (t.mode == "SURFSURF")
            std::printf("        SurfSurf: first = DMS(%s), second = %s offset %.1f, limits %s .. %s\n", sup.c_str(), t.webPlaneName.c_str(), t.webOffset,
                        t.startLimitName.empty() ? "-" : t.startLimitName.c_str(), t.endLimitName.empty() ? "-" : t.endLimitName.c_str());
        else std::printf("        OnCurve: reference = DMS(%s), curve = line P0(%.1f,%.1f,%.1f) P1(%.1f,%.1f,%.1f)\n", sup.c_str(),
                         m.p0.x, m.p0.y, m.p0.z, m.p1.x, m.p1.y, m.p1.z);
        return BuildResult::Ok(m.memberId);
    }
    BuildResult End(bool commit) override { std::printf("[END] %s\n", commit ? "commit" : "rollback/dry-run"); return BuildResult::Ok("CTX"); }
private:
    const GridSnapper& grid_;
};
}
#endif
