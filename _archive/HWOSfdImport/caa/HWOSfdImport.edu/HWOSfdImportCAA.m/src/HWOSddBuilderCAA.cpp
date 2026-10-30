// HWOSddBuilderCAA.cpp (v04) - maps the planner calls to HWOSddApiBridge (Structure Detail Design)
//   Differences with HWOSfdBuilderCAA:
//     * every plate / stiffener is a product under the root (CATISddUseProduct*)
//     * plane handles keep their product occurrence (SRS product / HWO_SDD_Ref product)
//     * stiffener limits: ExplicitLimits() from the support plate (PANEL_BOUNDARY), explicit planes otherwise
#include "HWOSddBuilderCAA.h"
#include "HWOSfdSpecMap.h"
#include <cstdio>
#include <cmath>

using namespace hwo;
using namespace hwomap;

HWOSddGeomRef HWOSddBuilderCAA::Plane(const std::string& id) const
{
    auto it = planes_.find(id);
    return it == planes_.end() ? HWOSddGeomRef() : it->second;
}

BuildResult HWOSddBuilderCAA::Begin(const ImportOptions& opt)
{
    opt_ = opt;
    if (opt_.dryRun) return BuildResult::Ok("ROOT", "dry-run (SDD)");
    CATUnicodeString msg;
    HRESULT hr = HWOSddApiBridge::Init(ctx_, root_, U(opt_.sddSrsProductTitle), U(opt_.sddRefProductTitle), msg);
    if (FAILED(hr)) return BuildResult::Fail(std::string("no SDD root: ") + msg.ConvertToChar());
    HWOSddApiBridge::BeginTransaction(ctx_);
    char b[96]; std::snprintf(b, sizeof b, "SDD root OK, SRS planes indexed: %d", ctx_.srs.srsNames.Size());
    return BuildResult::Ok("ROOT", b);
}

BuildResult HWOSddBuilderCAA::ResolveSrsPlane(char axis, double value, const std::string& hint, SrsRef& out)
{
    int ai = AxisIdx(axis);
    if (ai < 0) return BuildResult::Fail("bad axis");
    if (opt_.dryRun) return BuildResult::Fail("dry-run: SRS not available");     // planner falls back to absolute
    CATUnicodeString name = U(hint);
    double dist = 0.0; bool haveDist = false;
    if (hint.empty()) {
        double p[3] = { 0, 0, 0 }; p[ai] = value;
        if (FAILED(HWOSfdApiBridge::ConvertToSrs(ctx_.srs, p, ai, name, dist))) return BuildResult::Fail("SRS converter unavailable");
        haveDist = true;
    }
    HWOSddGeomRef g;
    if (HWOSddApiBridge::FindSrsPlane(ctx_, name, g) != S_OK) return BuildResult::Fail(std::string("SRS plane not found: ") + name.ConvertToChar());
    if (!haveDist) { double pos; if (SUCCEEDED(HWOSfdApiBridge::GetPlanePositionMm(g.spFeat, ai, pos))) dist = value - pos; }
    out.id = std::string("SRS_") + name.ConvertToChar(); out.name = name.ConvertToChar(); out.offset = dist; out.srs = true;
    planes_[out.id] = g;
    return BuildResult::Ok(out.id);
}

BuildResult HWOSddBuilderCAA::CreateRefPlane(char axis, double value, SrsRef& out)
{
    char b[64]; std::snprintf(b, sizeof b, "HWO_REF_%c=%.1f", axis, value);
    out.id = b; out.name = b; out.offset = 0; out.srs = false;
    if (opt_.dryRun) return BuildResult::Ok(out.id, "dry-run");
    int ai = AxisIdx(axis); if (ai < 0) return BuildResult::Fail("bad axis");
    double n[3] = { 0, 0, 0 }; n[ai] = 1.0;
    HWOSddGeomRef g;
    HRESULT hr = HWOSddApiBridge::CreateRefPlane(ctx_, n[0], n[1], n[2], value, U(b), g);
    if (FAILED(hr)) return BuildResult::Fail(Hr(hr, ("CreateRefPlane (needs 3D shape product '" + opt_.sddRefProductTitle + "')").c_str()));
    planes_[out.id] = g;
    return BuildResult::Ok(out.id, "in " + opt_.sddRefProductTitle);
}

BuildResult HWOSddBuilderCAA::FindSupportPanel(const PlaneDef& p)
{
    if (opt_.dryRun) return BuildResult::Fail("dry-run: no model");
    HWOSddObject o;
    if (HWOSddApiBridge::FindPlateProductOnPlane(ctx_, PlaneAxis(p), PlaneValue(p), opt_.coordTolerance, o) != S_OK)
        return BuildResult::Fail("no existing SDD panel/plate on " + p.key);
    std::string id = "SDD_FOUND_" + p.key; plates_[id] = o;
    return BuildResult::Ok(id, "existing SDD product reused");
}

BuildResult HWOSddBuilderCAA::NewPlate(const std::string& id, const HWOSddGeomRef& support,
                                       const std::vector<HWOSddGeomRef>& limits, const HWOSfdPanelSpec& spec)
{
    int asPanel = opt_.sddPlateObject != "PLATE";
    HWOSddObject o;
    HRESULT hr = HWOSddApiBridge::CreatePlateProduct(ctx_, asPanel, support, limits, spec, o);
    if (FAILED(hr)) return BuildResult::Fail(Hr(hr, asPanel ? "CreateProductPanel" : "CreateProductPlate"));
    std::vector<HWOSddGeomRef> noCuts;
    hr = HWOSddApiBridge::GeneratePlates(ctx_, o, noCuts);                  // seams: stage 2 (CSV has no seam data yet)
    if (FAILED(hr)) return BuildResult::Fail(Hr(hr, "SDD PlatesMngt::Run"));
    plates_[id] = o;
    return BuildResult::Ok(id, asPanel ? "SDD product panel" : "SDD product plate");
}

BuildResult HWOSddBuilderCAA::CreateSupportPanel(const PlaneDef& p, double t)
{
    std::string id = "HWO_SUPPORT_" + p.key;
    if (opt_.dryRun) return BuildResult::Ok(id, "dry-run SDD");
    int ai = PlaneAxis(p); double v = PlaneValue(p);
    SrsRef r; HWOSddGeomRef sup;
    BuildResult pr = ResolveSrsPlane("XYZ"[ai], v, "", r);
    if (pr.ok && std::fabs(r.offset) <= opt_.coordTolerance) sup = Plane(r.id);
    else { BuildResult ab = CreateRefPlane("XYZ"[ai], v, r); if (!ab.ok) return ab; sup = Plane(r.id); }
    HWOSfdPanelSpec sp; sp.name = U(id); sp.thicknessMm = t; sp.material = U(opt_.defaultMaterial); sp.category = "Panel";
    std::vector<HWOSddGeomRef> noLimits;                                   // temporary: limits by the user [A3]
    BuildResult r2 = NewPlate(id, sup, noLimits, sp);
    if (r2.ok) r2.message = "temporary SDD support - replace by real deck panel";
    return r2;
}

BuildResult HWOSddBuilderCAA::CreatePlate(const MemberRecord& m, const PlaneDef& p, const std::vector<std::string>& limitIds)
{
    std::string id = "SDD_" + m.memberId;
    if (opt_.dryRun) return BuildResult::Ok(id, "dry-run SDD " + opt_.sddPlateObject);
    HWOSddGeomRef sup;
    if (!p.srsId.empty()) sup = Plane(p.srsId);
    if (!sup.IsValid()) {
        SrsRef r; BuildResult ab = CreateRefPlane("XYZ"[PlaneAxis(p)], PlaneValue(p), r); if (!ab.ok) return ab;
        sup = Plane(r.id);
    }
    std::vector<HWOSddGeomRef> limits;
    for (const std::string& l : limitIds) { HWOSddGeomRef g = Plane(l); if (g.IsValid()) limits.push_back(g); }
    HWOSfdPanelSpec sp; sp.name = U(m.memberId); sp.thicknessMm = m.thickness; sp.material = U(m.material);
    sp.category = "Panel";                                                   // UC-SPNL / UC-SPLT category  [C]
    sp.throwOrientation = ThrowOf(m);
    BuildResult r = NewPlate(id, sup, limits, sp);
    if (r.ok) r.message += p.srsId.empty() ? ", support: absolute plane" : ", support: " + p.gridRef;
    return r;
}

BuildResult HWOSddBuilderCAA::CreateStiffener(const MemberRecord& m, const std::string& supportId, const TraceDef& t)
{
    if (opt_.dryRun) return BuildResult::Ok(m.memberId, "dry-run SDD " + t.mode + (m.endLimit == "PANEL_BOUNDARY" ? " + ExplicitLimits" : ""));
    auto it = plates_.find(supportId);
    if (it == plates_.end()) return BuildResult::Fail("support product handle lost: " + supportId);
    HWOSfdStiffenerSpec sp = StiffSpec(m, opt_);
    HWOSddObject stf; HRESULT hr;
    if (t.mode == "SURFSURF") {
        // PANEL_BOUNDARY -> ExplicitLimits() of the support plate is enough ; else explicit planes
        bool explicitPlanes = m.endLimit != "PANEL_BOUNDARY";
        HWOSddGeomRef s0 = explicitPlanes ? Plane(t.startLimitId) : HWOSddGeomRef();
        HWOSddGeomRef s1 = explicitPlanes ? Plane(t.endLimitId)   : HWOSddGeomRef();
        hr = HWOSddApiBridge::CreateStiffenerSurfSurf(ctx_, it->second, Plane(t.webPlaneId), t.webOffset, s0, s1, sp, stf);
        if (FAILED(hr)) return BuildResult::Fail(Hr(hr, "SDD CreateStiffenerSurfSurf"));
    } else {
        double a[3] = { m.p0.x, m.p0.y, m.p0.z }, b[3] = { m.p1.x, m.p1.y, m.p1.z };
        HWOSddGeomRef line;
        hr = HWOSddApiBridge::CreateRefLine(ctx_, a, b, U("HWO_TRACE_" + m.memberId), line);
        if (FAILED(hr)) return BuildResult::Fail(Hr(hr, ("CreateRefLine (needs 3D shape product '" + opt_.sddRefProductTitle + "')").c_str()));
        int explicitLimits = supportId.compare(0, 12, "HWO_SUPPORT_") != 0;   // temporary support has no limits
        hr = HWOSddApiBridge::CreateStiffenerOnCurve(ctx_, it->second, line, sp, stf, explicitLimits);
        if (FAILED(hr)) return BuildResult::Fail(Hr(hr, "SDD CreateStiffenerOnCurve"));
    }
    return BuildResult::Ok(m.memberId, "SDD " + t.mode);
}

BuildResult HWOSddBuilderCAA::End(bool commit)
{
    if (!opt_.dryRun) {
        if (commit) HWOSddApiBridge::UpdateAll(ctx_);                        // UC: update the assembly at the end
        HWOSddApiBridge::EndTransaction(ctx_, commit ? 1 : 0);
    }
    planes_.clear(); plates_.clear();
    return BuildResult::Ok("ROOT", commit ? "committed (SDD)" : "rolled back (SDD)");
}
