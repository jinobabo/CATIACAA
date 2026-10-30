// HWOSfdBuilderCAA.cpp (v04: mapping helpers moved to HWOSfdSpecMap.h; logic unchanged from v03) - maps the planner calls to HWOSfdApiBridge v03
#include "HWOSfdBuilderCAA.h"
#include "HWOSfdSpecMap.h"   // v04: shared mapping (also used by HWOSddBuilderCAA)
#include <cstdio>
#include <cmath>

using namespace hwo;

using namespace hwomap;

CATIMmiMechanicalFeature_var HWOSfdBuilderCAA::Plane(const std::string& id) const
{
    auto it = planes_.find(id);
    return it == planes_.end() ? CATIMmiMechanicalFeature_var() : it->second;
}

BuildResult HWOSfdBuilderCAA::Begin(const ImportOptions& opt)
{
    opt_ = opt;
    CATUnicodeString msg;
    HRESULT hr = HWOSfdApiBridge::GetActiveSfdRoot(ctx_, msg);
    if (FAILED(hr)) return BuildResult::Fail(std::string("no SFD root: ") + msg.ConvertToChar());
    if (!opt_.dryRun) HWOSfdApiBridge::BeginTransaction(ctx_);
    HWOSfdApiBridge::LoadSrsPlanes(ctx_);
    char b[64]; std::snprintf(b, sizeof b, "SRS planes indexed: %d", ctx_.srsNames.Size());
    return BuildResult::Ok("ROOT", b);
}

BuildResult HWOSfdBuilderCAA::ResolveSrsPlane(char axis, double value, const std::string& hint, SrsRef& out)
{
    int ai = AxisIdx(axis);
    if (ai < 0) return BuildResult::Fail("bad axis");
    CATUnicodeString name = U(hint);
    double dist = 0.0; bool haveDist = false;
    if (hint.empty()) {                                              // by coordinate (SRS converter)
        double p[3] = { 0, 0, 0 }; p[ai] = value;                    // other coordinates irrelevant for this axis [D]
        if (FAILED(HWOSfdApiBridge::ConvertToSrs(ctx_, p, ai, name, dist))) return BuildResult::Fail("SRS converter unavailable");
        haveDist = true;
    }
    CATIMmiMechanicalFeature_var spPlane;
    if (HWOSfdApiBridge::FindSrsPlaneByName(ctx_, name, spPlane) != S_OK || !spPlane)
        return BuildResult::Fail(std::string("SRS plane not found: ") + name.ConvertToChar());
    if (!haveDist) {                                                 // offset from the plane position
        double pos;
        if (SUCCEEDED(HWOSfdApiBridge::GetPlanePositionMm(spPlane, ai, pos))) dist = value - pos;
    }
    out.id = std::string("SRS_") + name.ConvertToChar(); out.name = name.ConvertToChar(); out.offset = dist; out.srs = true;
    planes_[out.id] = spPlane;
    return BuildResult::Ok(out.id);
}

BuildResult HWOSfdBuilderCAA::CreateRefPlane(char axis, double value, SrsRef& out)
{
    char b[64]; std::snprintf(b, sizeof b, "HWO_REF_%c=%.1f", axis, value);
    out.id = b; out.name = b; out.offset = 0; out.srs = false;
    if (opt_.dryRun) return BuildResult::Ok(out.id, "dry-run");
    double n[3] = { 0, 0, 0 }; int ai = AxisIdx(axis); if (ai < 0) return BuildResult::Fail("bad axis");
    n[ai] = 1.0;
    CATIMmiMechanicalFeature_var spPl;
    HRESULT hr = HWOSfdApiBridge::CreateRefPlane(ctx_, n[0], n[1], n[2], value, U(b), spPl);
    if (FAILED(hr) || !spPl) return BuildResult::Fail(Hr(hr, "CreateRefPlane"));
    planes_[out.id] = spPl;
    return BuildResult::Ok(out.id);
}

BuildResult HWOSfdBuilderCAA::FindSupportPanel(const PlaneDef& p)
{
    int ai = std::fabs(p.normal.x) > 0.5 ? 0 : (std::fabs(p.normal.y) > 0.5 ? 1 : 2);
    double v = (ai == 0 ? p.normal.x : ai == 1 ? p.normal.y : p.normal.z) * p.offset;
    CATIMmiMechanicalFeature_var spPanel;
    if (HWOSfdApiBridge::FindPanelOnPlane(ctx_, ai, v, opt_.coordTolerance, spPanel) != S_OK || !spPanel)
        return BuildResult::Fail("no existing panel on " + p.key);
    std::string id = "PANEL_FOUND_" + p.key; panels_[id] = spPanel;
    return BuildResult::Ok(id, "existing panel reused");
}

BuildResult HWOSfdBuilderCAA::CreateSupportPanel(const PlaneDef& p, double t)
{
    std::string id = "HWO_SUPPORT_" + p.key;
    if (opt_.dryRun) return BuildResult::Ok(id, "dry-run");
    int ai = std::fabs(p.normal.x) > 0.5 ? 0 : (std::fabs(p.normal.y) > 0.5 ? 1 : 2);
    double v = (ai == 0 ? p.normal.x : ai == 1 ? p.normal.y : p.normal.z) * p.offset;
    SrsRef r;
    BuildResult pr = ResolveSrsPlane("XYZ"[ai], v, "", r);
    CATIMmiMechanicalFeature_var spSup;
    if (pr.ok && std::fabs(r.offset) <= opt_.coordTolerance) spSup = Plane(r.id);
    else { BuildResult ab = CreateRefPlane("XYZ"[ai], v, r); if (!ab.ok) return ab; spSup = Plane(r.id); }
    HWOSfdPanelSpec sp; sp.name = U(id); sp.thicknessMm = t; sp.material = U(opt_.defaultMaterial);
    CATListValCATIMmiMechanicalFeature_var noLimits;                  // temporary panel: limits to be set by user [A3]
    CATIMmiMechanicalFeature_var spPanel;
    HRESULT hr = HWOSfdApiBridge::CreatePanel(ctx_, spSup, noLimits, sp, spPanel);
    if (FAILED(hr) || !spPanel) return BuildResult::Fail(Hr(hr, "CreatePanel"));
    CATListValCATIMmiMechanicalFeature_var noCuts;
    HWOSfdApiBridge::CreatePlateOnPlane(ctx_, spPanel, noCuts);
    panels_[id] = spPanel;
    return BuildResult::Ok(id, "temporary support panel - replace by real deck panel");
}

BuildResult HWOSfdBuilderCAA::CreatePlate(const MemberRecord& m, const PlaneDef& p, const std::vector<std::string>& limitIds)
{
    std::string id = "PANEL_" + m.memberId;
    if (opt_.dryRun) return BuildResult::Ok(id, "dry-run");
    CATIMmiMechanicalFeature_var spSup;
    if (!p.srsId.empty()) spSup = Plane(p.srsId);
    if (!spSup) {
        int ai = std::fabs(p.normal.x) > 0.5 ? 0 : (std::fabs(p.normal.y) > 0.5 ? 1 : 2);
        double v = (ai == 0 ? p.normal.x : ai == 1 ? p.normal.y : p.normal.z) * p.offset;
        SrsRef r; BuildResult ab = CreateRefPlane("XYZ"[ai], v, r); if (!ab.ok) return ab;
        spSup = Plane(r.id);
    }
    CATListValCATIMmiMechanicalFeature_var limits;
    for (const std::string& l : limitIds) { CATIMmiMechanicalFeature_var f = Plane(l); if (!!f) limits.Append(f); }
    HWOSfdPanelSpec sp; sp.name = U(m.memberId); sp.thicknessMm = m.thickness; sp.material = U(m.material);
    double tn = m.throwDir.Dot(m.planeNormal);
    sp.throwOrientation = tn > 0.5 ? StrSameOrientation : (tn < -0.5 ? StrInvertOrientation : StrUnknownOrientation);  // [E] vs support normal
    CATIMmiMechanicalFeature_var spPanel;
    HRESULT hr = HWOSfdApiBridge::CreatePanel(ctx_, spSup, limits, sp, spPanel);
    if (FAILED(hr) || !spPanel) return BuildResult::Fail(Hr(hr, "CreatePanel"));
    CATListValCATIMmiMechanicalFeature_var noCuts;
    hr = HWOSfdApiBridge::CreatePlateOnPlane(ctx_, spPanel, noCuts);
    if (FAILED(hr)) return BuildResult::Fail(Hr(hr, "CreatePlateOnPlane"));
    panels_[id] = spPanel;
    return BuildResult::Ok(id, p.srsId.empty() ? "support: absolute plane" : "support: " + p.gridRef);
}

BuildResult HWOSfdBuilderCAA::CreateStiffener(const MemberRecord& m, const std::string& supportId, const TraceDef& t)
{
    if (opt_.dryRun) return BuildResult::Ok(m.memberId, "dry-run " + t.mode);
    auto it = panels_.find(supportId);
    if (it == panels_.end()) return BuildResult::Fail("support panel handle lost: " + supportId);
    HWOSfdStiffenerSpec sp = StiffSpec(m, opt_);
    CATBaseUnknown_var spStf; HRESULT hr;
    if (t.mode == "SURFSURF") {
        hr = HWOSfdApiBridge::CreateStiffenerSurfSurf(ctx_, it->second, Plane(t.webPlaneId), t.webOffset,
                                                      Plane(t.startLimitId), Plane(t.endLimitId), sp, spStf);
        if (FAILED(hr)) return BuildResult::Fail(Hr(hr, "CreateStiffenerSurfSurf"));
    } else {
        double a[3] = { m.p0.x, m.p0.y, m.p0.z }, b[3] = { m.p1.x, m.p1.y, m.p1.z };
        CATIMmiMechanicalFeature_var spLine;
        hr = HWOSfdApiBridge::CreateRefLine(ctx_, a, b, U("HWO_TRACE_" + m.memberId), spLine);
        if (FAILED(hr)) return BuildResult::Fail(Hr(hr, "CreateRefLine"));
        hr = HWOSfdApiBridge::CreateStiffenerOnCurve(ctx_, it->second, spLine, sp, spStf);
        if (FAILED(hr)) return BuildResult::Fail(Hr(hr, "CreateStiffenerOnCurve"));
    }
    CATListOfCATUnicodeString n, v;
    n.Append("HWO_SourceName"); v.Append(U(m.sourceName));
    n.Append("HWO_MemberId");   v.Append(U(m.memberId));
    HWOSfdApiBridge::SetTraceAttributes(ctx_, spStf, n, v);          // [E] optional, failure ignored
    HWOSfdApiBridge::Update(ctx_, spStf);
    return BuildResult::Ok(m.memberId, t.mode);
}

BuildResult HWOSfdBuilderCAA::End(bool commit)
{
    if (!opt_.dryRun) {
        if (commit) HWOSfdApiBridge::Update(ctx_, CATBaseUnknown_var());
        HWOSfdApiBridge::EndTransaction(ctx_, commit ? 1 : 0);
    }
    planes_.clear(); panels_.clear();
    return BuildResult::Ok("ROOT", commit ? "committed" : "rolled back");
}
