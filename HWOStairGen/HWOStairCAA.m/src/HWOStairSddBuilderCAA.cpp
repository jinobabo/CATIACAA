// HWOStairSddBuilderCAA.cpp - v04 (contour sketch on the plate support)  (CAA evidence of each call: HWOStairSddBridge.cpp / HWOStairBridge.cpp)
#include "HWOStairSddBuilderCAA.h"
#include "HWOStairBuilderCAA.h"          // WorkDir / spec side files (shared with the SFD builder)
#include "CATUnicodeString.h"
#include <cstdio>
#include <cstdlib>

using namespace hwo::stair;

static CATUnicodeString U(const std::string& s) { return CATUnicodeString(s.c_str()); }

// RefGeomCache axis code -> CATStrOrientation  [C] enum CATStrOrientation (StrGlobalOrientation_*)
static CATStrOrientation Orientation(int axisCode)
{
    switch (axisCode) {
    case 1: return StrGlobalOrientation_Xp; case 2: return StrGlobalOrientation_Xm;
    case 3: return StrGlobalOrientation_Yp; case 4: return StrGlobalOrientation_Ym;
    case 5: return StrGlobalOrientation_Zp; case 6: return StrGlobalOrientation_Zm;
    default: return StrUnknownOrientation;   // inclined plate: molded conventions [E]
    }
}

std::string HWOStairSddBuilderCAA::DefaultRefProductTitle()
{
    const char* t = std::getenv("HWO_STAIR_REF_PRODUCT");
    return (t && *t) ? std::string(t) : std::string("HWO_SDD_Ref");
}

// v03 : plate limits = one closed contour sketch per plate (default), or one plane per edge (v02)
//   set HWO_STAIR_PLATE_LIMITS=planes to go back to the v02 behaviour
static bool ContourLimitsWanted()
{
    const char* t = std::getenv("HWO_STAIR_PLATE_LIMITS");
    return !(t && std::string(t) == "planes");
}

// v04 : plate support = the plate's own plane (default) -> the contour sketch is drawn ON that support
//   HWO_STAIR_SUPPORT=shared : one base plane per normal direction (through the origin) + support offset (v03);
//                              the sketch is then drawn on the base plane (outline projected along the normal)
//   HWO_STAIR_SUPPORT_OFFSET_SIGN=-1 : shared mode only, if the plates come out mirrored
static bool SharedSupportWanted()
{
    const char* t = std::getenv("HWO_STAIR_SUPPORT");
    return (t && std::string(t) == "shared");
}
static double OffsetSign()
{
    const char* t = std::getenv("HWO_STAIR_SUPPORT_OFFSET_SIGN");
    return (t && std::string(t) == "-1") ? -1.0 : 1.0;
}

HWOStairSddBuilderCAA::HWOStairSddBuilderCAA(const std::string& iRefProductTitle)
    : _refTitle(iRefProductTitle), _geom(NULL), _contourLimits(ContourLimitsWanted()), _nbContours(0),
      _sharedSupport(SharedSupportWanted() && ContourLimitsWanted()), _offsetSign(OffsetSign()) {}
HWOStairSddBuilderCAA::~HWOStairSddBuilderCAA() { delete _geom; }

// ---------------------------------------------------------------------
BuildResult HWOStairSddBuilderCAA::Begin(const StairPlan& plan, int& oDeleted)
{
    oDeleted = 0; _params = plan.params;
    delete _geom; _geom = new RefGeomCache(_params.tag);
    _ptFeat.clear(); _plFeat.clear(); _nbContours = 0;

    CATUnicodeString msg;
    if (FAILED(HWOStairSddBridge::Init(_ctx, U(_refTitle), msg))) return BuildResult(false, "", msg.ConvertToChar());

    _map.Load(HWOStairBuilderCAA::WorkDir() + "/hwo_stair_sections.csv", _mapMsg);   // optional

    const std::string setName = "HWO_STAIR_" + _params.tag;
    HWOStairSddBridge::DeleteByPrefix(_ctx, U(_params.tag + "_"), U(setName), oDeleted);   // regeneration
    _ctx.createdProducts.RemoveAll(); _ctx.ref.created.RemoveAll();                        // deletions are not rolled back

    CATIMmiMechanicalFeature_var spNone;
    if (FAILED(HWOStairBridge::CreateSet(_ctx.ref, spNone, U(setName), _set)))
        return BuildResult(false, "", "cannot create geometrical set " + setName + " in the reference product");
    CATBaseUnknown_var spOwner = _set;
    HWOStairBridge::PublishSpec(_ctx.ref, spOwner, U(_params.tag + "_Spec"), U(StairPlanner::ToSpecText(_params)));
    return BuildResult(true, setName);
}

HRESULT HWOStairSddBuilderCAA::PointFeat(const Vec3& p, CATIMmiMechanicalFeature_var& o)
{
    bool isNew = false;
    int k = _geom->Point(p, isNew);
    if (!isNew) { o = _ptFeat[k]; return !!o ? S_OK : E_FAIL; }
    double mm[3] = { p.x, p.y, p.z };
    HRESULT hr = HWOStairBridge::CreatePoint(_ctx.ref, _set, mm, U(_geom->points[k].name), o);
    _ptFeat.push_back(SUCCEEDED(hr) ? o : CATIMmiMechanicalFeature_var());
    return hr;
}

HRESULT HWOStairSddBuilderCAA::PlaneFeat(int k, CATIMmiMechanicalFeature_var& o)
{
    while ((int)_plFeat.size() <= k) _plFeat.push_back(CATIMmiMechanicalFeature_var());
    if (!!_plFeat[k]) { o = _plFeat[k]; return S_OK; }
    const RefPlane& r = _geom->planes[k];
    HRESULT hr = HWOStairBridge::CreatePlane(_ctx.ref, _set, r.a, r.b, r.c, r.d, U(r.name), o);
    if (SUCCEEDED(hr)) _plFeat[k] = o;
    return hr;
}

BuildResult HWOStairSddBuilderCAA::CreateMember(const MemberSpec& m)
{
    CATIMmiMechanicalFeature_var p1, p2;
    if (FAILED(PointFeat(m.p1, p1)) || FAILED(PointFeat(m.p2, p2))) return BuildResult(false, m.id, "point creation failed");
    HWOStairMemberSpec s;                                  // category "Beam" (UC-SMBR)
    s.name = U(m.id);
    s.sectionName = U(_map.Catia(m.section));
    s.anchorPoint = U(m.anchor);
    s.betaDeg = m.betaDeg;
    s.material = U(_map.Catia(_params.material));
    HWOStairSddObject obj;
    if (FAILED(HWOStairSddBridge::CreateMemberPtPt(_ctx, p1, p2, s, obj))) {
        std::string at = _ctx.lastStep.ConvertToChar();
        HWOStairSddBridge::DiscardLast(_ctx);              // v02-R2026x : no half-built product
        return BuildResult(false, m.id, "SDD member failed at " + at);
    }
    return BuildResult(true, m.id, _ctx.warning.ConvertToChar());
}

BuildResult HWOStairSddBuilderCAA::CreatePlate(const PlateSpec& p)
{
    PlateGeom g; std::vector<int> fresh;
    if (!_geom->Plate(p, g, fresh)) return BuildResult(false, p.id, "degenerate polygon");
    CATIMmiMechanicalFeature_var support;
    double supportOffset = 0.0;
    if (_sharedSupport) {                                  // v03 : base plane a x + b y + c z = 0, offset = d
        const RefPlane r = _geom->planes[g.support];
        bool isNew = false;
        int base = _geom->Plane(r.a, r.b, r.c, 0.0, isNew);
        if (FAILED(PlaneFeat(base, support))) return BuildResult(false, p.id, "base support plane failed");
        supportOffset = _offsetSign * r.d;
    } else if (FAILED(PlaneFeat(g.support, support))) return BuildResult(false, p.id, "support plane failed");
    CATListValCATIMmiMechanicalFeature_var limits;
    if (_contourLimits) {                                  // v03 : one closed contour = whole boundary
        // v04 : sketch created ON the support plane, outline expressed in the sketch's own axis
        std::vector<double> xyz;
        for (size_t i = 0; i < p.poly.size(); i++) { xyz.push_back(p.poly[i].x); xyz.push_back(p.poly[i].y); xyz.push_back(p.poly[i].z); }
        CATIMmiMechanicalFeature_var ctr;
        CATUnicodeString step;
        if (FAILED(HWOStairBridge::CreateContourSketch(_ctx.ref, _set, support, &xyz[0], (int)p.poly.size(),
                                                       U(p.id + "_CTR"), ctr, &step)))
            return BuildResult(false, p.id, std::string("contour sketch on support failed at ") + step.ConvertToChar());
        _nbContours++;
        limits.Append(ctr);
    } else {                                               // v02 : one plane per polygon edge
        for (size_t i = 0; i < g.limits.size(); i++) {
            CATIMmiMechanicalFeature_var lim;
            if (FAILED(PlaneFeat(g.limits[i], lim))) return BuildResult(false, p.id, "limit plane failed");
            limits.Append(lim);
        }
    }
    HWOStairPanelSpec s;
    s.category = "Panel";                                  // [C] UC-SPLT SetCategory("Panel") on an SDD plate
    s.name = U(p.id);
    s.thicknessMm = p.thkMm;
    s.throwOrientation = Orientation(g.throwAxis);
    s.material = U(_map.Catia(_params.material));
    s.supportOffsetMm = supportOffset;
    HWOStairSddObject obj;
    if (FAILED(HWOStairSddBridge::CreatePlate(_ctx, support, limits, s, obj))) {
        std::string at = _ctx.lastStep.ConvertToChar();
        HWOStairSddBridge::DiscardLast(_ctx);              // v02-R2026x : no half-built product
        return BuildResult(false, p.id, "SDD plate failed at " + at);
    }
    return BuildResult(true, p.id, _ctx.warning.ConvertToChar());
}

BuildResult HWOStairSddBuilderCAA::End(bool commit)
{
    if (!commit) { HWOStairSddBridge::Rollback(_ctx); return BuildResult(true, "", "rolled back"); }
    CATBaseUnknown_var spRefPart = _ctx.ref.spPart;
    HWOStairBridge::Update(_ctx.ref, spRefPart);           // reference geometry first
    HRESULT hr = HWOStairSddBridge::UpdateAll(_ctx);       // then every SDD product   [C] UC-SGEN
    HWOStairBuilderCAA::WriteSpecFile(_params);
    int nPlanes = 0;
    for (size_t i = 0; i < _plFeat.size(); i++) if (!!_plFeat[i]) nPlanes++;
    char b[200]; std::snprintf(b, sizeof b, "SDD products %d, reference points %d, planes %d, contour sketches %d (%s limits, %s support)",
                               _ctx.createdProducts.Size(), (int)_geom->points.size(), nPlanes, _nbContours,
                               _contourLimits ? "contour" : "plane", _sharedSupport ? "shared+offset" : "own plane");
    return BuildResult(SUCCEEDED(hr), "", SUCCEEDED(hr) ? b : "SDD UpdateAll failed (see the CATIA update error list)");
}
