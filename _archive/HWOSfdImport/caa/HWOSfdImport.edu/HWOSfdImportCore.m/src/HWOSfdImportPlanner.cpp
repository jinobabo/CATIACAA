// HWOSfdImportPlanner.cpp  (v03: SFD Space Reference System)
//  Follows the CAA Encyclopedia SFD use cases:
//   - panel support / limits on SRS planes (DECK.n, LONG.n, CROSS.n)   UC CreatePanel
//   - stiffener SurfSurf : first = panel DMS, second = SRS plane          UC CreateStiffener
//   - stiffener limits on SRS / panel limit planes                       UC EditStiffener
//   - no SRS plane -> absolute reference plane / stiffener on curve       UC CreateStiffenerOnCrv
//  Associativity (grid spacing change) is then native SFD behaviour.
#include "HWOSfdImportPlanner.h"
#include "HWOSfdValidator.h"
#include <fstream>
#include <map>
#include <cstdio>

namespace hwo {

static char AxisOf(const Vec3& n)
{
    if (std::fabs(n.x) > 0.999) return 'X';
    if (std::fabs(n.y) > 0.999) return 'Y';
    if (std::fabs(n.z) > 0.999) return 'Z';
    return 0;
}

static std::string PlaneKey(const Vec3& n, double off)
{
    char b[64]; char a = AxisOf(n);
    if (a) std::snprintf(b, sizeof b, "%c=%.1f", a, off * (n.Get(a) < 0 ? -1.0 : 1.0));
    else   std::snprintf(b, sizeof b, "N(%.3f,%.3f,%.3f)d=%.1f", n.x, n.y, n.z, off);
    return b;
}

PlaneDef SfdImportPlanner::SupportPlaneOf(const MemberRecord& m)
{
    PlaneDef p;
    p.normal = Vec3(0.0 - m.web.x, 0.0 - m.web.y, 0.0 - m.web.z);   // away from web (avoids -0)
    p.offset = p.normal.Dot(m.p0);
    p.key = PlaneKey(p.normal, p.offset);
    return p;
}

PlaneDef SfdImportPlanner::MouldedPlaneOf(const MemberRecord& m)
{
    PlaneDef p;
    p.normal = m.planeNormal;
    p.offset = m.planeOffset;
    p.key = PlaneKey(p.normal, p.offset);
    return p;
}

void SfdImportPlanner::Add(const std::string& id, const std::string& act, const BuildResult& r)
{
    report_.push_back(ReportLine{ id, act, r.ok ? "OK" : "FAIL", r.objectId, r.message });
}

static std::string Fmt(const char* f, double v) { char b[64]; std::snprintf(b, sizeof b, f, v); return b; }

ImportSummary SfdImportPlanner::Run(const std::vector<MemberRecord>& members, ISfdBuilder& b)
{
    ImportSummary s; s.total = (int)members.size();
    report_.clear();
    SfdValidator val(opt_);
    const double tol = opt_.coordTolerance;

    BuildResult br = b.Begin(opt_);
    Add("-", "BEGIN", br);
    if (!br.ok) { s.failed = s.total; return s; }

    // ---- plane resolution with cache: SRS first, absolute plane as fallback ----------------
    std::map<std::string, SrsRef> cache;
    auto srsHint = [&](char axis, double value, const std::string& gridName) -> std::string {
        const GridLine* g = gridName.empty() ? nullptr : grid_.Find(gridName);
        if (!g) g = grid_.FindAt(axis, value, tol);
        return g ? g->srsName : std::string();
    };
    // exact = true -> only accept an SRS plane at the value (offset 0); else any offset
    auto resolve = [&](char axis, double value, const std::string& gridName, bool exact, bool allowAbs, SrsRef& out) -> bool {
        std::string key = std::string(1, axis) + Fmt("%.1f", value) + (exact ? "E" : "O") + (allowAbs ? "A" : "");
        auto c = cache.find(key);
        if (c != cache.end()) { out = c->second; return true; }
        std::string hint = srsHint(axis, value, gridName);
        SrsRef r;
        BuildResult rr = b.ResolveSrsPlane(axis, value, hint, r);
        bool ok = rr.ok && (!exact || std::fabs(r.offset) <= tol);
        if (ok) { r.srs = true; ++s.srsPlanes; Add("-", "SRS " + std::string(1, axis) + "=" + Fmt("%.1f", value), BuildResult::Ok(r.id, r.name + (std::fabs(r.offset) > tol ? Fmt(" offset %.1f", r.offset) : ""))); }
        else if (allowAbs) {
            BuildResult ab = b.CreateRefPlane(axis, value, r);
            Add("-", "REF_PLANE " + std::string(1, axis) + "=" + Fmt("%.1f", value), ab.ok ? BuildResult::Ok(ab.objectId, "no SRS plane" + (hint.empty() ? std::string() : " (" + hint + " not found)") + " -> absolute plane") : ab);
            if (!ab.ok) return false;
            r.srs = false; r.offset = 0; ++s.absPlanes; ok = true;
        }
        if (ok) cache[key] = r;
        out = r;
        return ok;
    };

    std::map<std::string, std::string> supportCache;   // plane key -> panel id
    std::map<std::string, std::string> memberPanel;    // member id -> panel id
    struct Lim { char axis; double lo, hi; std::string loId, hiId, loName, hiName; };
    std::map<std::string, std::vector<Lim>> plateLim; // member id -> panel limits

    // ---- pass 1: plates -------------------------------------------------------------------
    for (const MemberRecord& m0 : members) {
        if (m0.type != MemberType::Plate) continue;
        MemberRecord m = m0;
        if (m.material.empty()) m.material = opt_.defaultMaterial;
        if (m.grade.empty())    m.grade = opt_.defaultGrade;
        std::string why = val.Check(m);
        if (!why.empty()) { Add(m.memberId, "VALIDATE", BuildResult::Fail(why)); ++s.skipped; continue; }

        PlaneDef pl = MouldedPlaneOf(m);
        char ax = AxisOf(pl.normal);
        double mv = pl.normal.Get(ax) * pl.offset;
        SrsRef sup;
        if (ax && resolve(ax, mv, m.planeGrid, true, false, sup)) { pl.srsId = sup.id; pl.gridRef = sup.name; }
        // limits: contour edges (u min/max, v min/max) on SRS planes, else absolute planes
        std::vector<std::string> limIds; std::vector<Lim> lims; bool limOk = true;
        const char axes[2] = { m.uAxis, m.vAxis }; const double los[2] = { m.uMin, m.vMin }, his[2] = { m.uMax, m.vMax };
        for (int k = 0; k < 2 && limOk; ++k) {
            SrsRef a, c;
            limOk = resolve(axes[k], los[k], "", true, true, a) && resolve(axes[k], his[k], "", true, true, c);
            if (limOk) { limIds.push_back(a.id); limIds.push_back(c.id); lims.push_back(Lim{ axes[k], los[k], his[k], a.id, c.id, a.name, c.name }); }
        }
        if (!limOk) { Add(m.memberId, "PANEL_LIMITS", BuildResult::Fail("cannot create panel limits")); ++s.failed; continue; }

        BuildResult r = b.CreatePlate(m, pl, limIds);
        Add(m.memberId, "CREATE_PLATE t=" + std::to_string((int)m.thickness) + " on " + (pl.srsId.empty() ? pl.key : pl.gridRef), r);
        if (r.ok) {
            ++s.created;
            if (!supportCache.count(pl.key)) { supportCache[pl.key] = r.objectId; ++s.supportsFromPlates; }
            memberPanel[m.memberId] = r.objectId; plateLim[m.memberId] = lims;
        } else ++s.failed;
    }

    // ---- pass 2: stiffeners and the rest ---------------------------------------------------
    for (const MemberRecord& m0 : members) {
        if (m0.type == MemberType::Plate) continue;
        MemberRecord m = m0;
        if (m.material.empty()) m.material = opt_.defaultMaterial;
        if (m.grade.empty())    m.grade = opt_.defaultGrade;

        std::string why = val.Check(m);
        if (!why.empty()) { Add(m.memberId, "VALIDATE", BuildResult::Fail(why)); ++s.skipped; continue; }

        PlaneDef spl = SupportPlaneOf(m);
        char ax = AxisOf(spl.normal);
        if (ax && !grid_.Empty()) spl.gridRef = grid_.Reference(ax, spl.normal.Get(ax) * spl.offset);
        if (!grid_.Empty() && m.thicknessAxis) m.gridRef = grid_.Reference(m.thicknessAxis, m.p0.Get(m.thicknessAxis));

        // support panel
        std::string supportId;
        auto byMember = memberPanel.find(m.supportRef);
        auto byPlane  = supportCache.find(spl.key);
        if (byMember != memberPanel.end())      supportId = byMember->second;
        else if (byPlane != supportCache.end()) supportId = byPlane->second;
        else {
            BuildResult f = b.FindSupportPanel(spl);
            if (f.ok) { supportId = f.objectId; ++s.supportsFound; Add(m.memberId, "FIND_SUPPORT " + spl.key, f); }
            else if (opt_.createMissingSupport) {
                BuildResult c = b.CreateSupportPanel(spl, opt_.supportPanelThickness);
                Add(m.memberId, "CREATE_SUPPORT " + spl.key, c);
                if (!c.ok) { ++s.failed; continue; }
                supportId = c.objectId; ++s.supportsCreated;
            } else {
                Add(m.memberId, "FIND_SUPPORT " + spl.key, BuildResult::Fail("no support panel on " + spl.key + " (createMissingSupport=false)"));
                ++s.failed; continue;
            }
            supportCache[spl.key] = supportId;
        }

        // trace definition: SurfSurf on the SRS plane of the moulded web face when available
        TraceDef tr;
        char ta = m.thicknessAxis, la = m.lengthAxis;
        SrsRef web;
        bool wantSrs = (m.traceMode == "GRID_INTERSECT") || !m.webGrid.empty() || grid_.FindAt(ta, m.p0.Get(ta), tol);
        if (ta && wantSrs && resolve(ta, m.p0.Get(ta), m.webGrid, false, false, web)) {
            tr.mode = "SURFSURF"; tr.webPlaneId = web.id; tr.webPlaneName = web.name; tr.webOffset = web.offset;
            // limits: panel boundary planes when the stiffener spans the panel, else SRS/absolute planes at the ends
            double a0 = m.p0.Get(la), a1 = m.p1.Get(la);
            auto pl = plateLim.find(m.supportRef);
            bool done = false;
            if (m.endLimit == "PANEL_BOUNDARY" && pl != plateLim.end())
                for (const Lim& L : pl->second)
                    if (L.axis == la) {
                        tr.startLimitId = std::fabs(a0 - L.lo) <= tol ? L.loId : L.hiId; tr.startLimitName = std::fabs(a0 - L.lo) <= tol ? L.loName : L.hiName;
                        tr.endLimitId   = std::fabs(a1 - L.hi) <= tol ? L.hiId : L.loId; tr.endLimitName   = std::fabs(a1 - L.hi) <= tol ? L.hiName : L.loName;
                        done = true;
                    }
            if (!done) {
                SrsRef e0, e1;
                if (resolve(la, a0, "", true, true, e0) && resolve(la, a1, "", true, true, e1)) {
                    tr.startLimitId = e0.id; tr.endLimitId = e1.id; tr.startLimitName = e0.name; tr.endLimitName = e1.name;
                }
            }
            ++s.surfSurf;
        } else { tr.mode = "ON_CURVE"; ++s.onCurve; }

        BuildResult r = b.CreateStiffener(m, supportId, tr);
        std::string how = tr.mode == "SURFSURF"
            ? " [DMS x " + tr.webPlaneName + (std::fabs(tr.webOffset) > tol ? Fmt("%+.1f", tr.webOffset) : "") + ", " + tr.startLimitName + " .. " + tr.endLimitName + "]"
            : " [on curve, absolute trace]";
        Add(m.memberId, "CREATE_STIFFENER " + (m.catalogName.empty() ? m.section : m.catalogName) + " on " + supportId + how, r);
        if (r.ok) ++s.created; else ++s.failed;
    }
    Add("-", opt_.dryRun ? "END (dry-run)" : "END", b.End(!opt_.dryRun));
    return s;
}

bool SfdImportPlanner::WriteReport(const std::string& path) const
{
    std::ofstream o(path.c_str());
    if (!o) return false;
    auto q = [](const std::string& v) { std::string r = "\""; for (char c : v) { if (c == '"') r += '"'; r += c; } return r + "\""; };
    o << "member_id,action,result,object_id,message\n";
    for (const ReportLine& r : report_)
        o << q(r.memberId) << ',' << q(r.action) << ',' << r.result << ',' << q(r.objectId) << ',' << q(r.message) << "\n";
    return true;
}

} // namespace hwo
