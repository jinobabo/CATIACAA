// HWOStairBuilderCAA.cpp - v01  (see HWOStairBridge.cpp for the evidence of each CAA call)
#include "HWOStairBuilderCAA.h"
#include "CATUnicodeString.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>

using namespace hwo::stair;

static CATUnicodeString U(const std::string& s) { return CATUnicodeString(s.c_str()); }
static Vec3 Sub(const Vec3& a, const Vec3& b) { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vec3 Cross(const Vec3& a, const Vec3& b) { return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static double Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec3 Unit(const Vec3& a) { double l = std::sqrt(Dot(a, a)); return l > 0 ? Vec3(a.x / l, a.y / l, a.z / l) : a; }

// global axis -> SFD orientation  [C] enum CATStrOrientation (StrGlobalOrientation_*)
static CATStrOrientation AxisOrientation(const Vec3& d)
{
    const double t = 0.999;
    if (d.x > t)  return StrGlobalOrientation_Xp;
    if (d.x < -t) return StrGlobalOrientation_Xm;
    if (d.y > t)  return StrGlobalOrientation_Yp;
    if (d.y < -t) return StrGlobalOrientation_Ym;
    if (d.z > t)  return StrGlobalOrientation_Zp;
    if (d.z < -t) return StrGlobalOrientation_Zm;
    return StrUnknownOrientation;            // inclined plate: molded conventions
}

HWOStairBuilderCAA::HWOStairBuilderCAA() : _nPt(0), _nPl(0) {}
HWOStairBuilderCAA::~HWOStairBuilderCAA() {}

std::string HWOStairBuilderCAA::WorkDir()
{
    const char* w = std::getenv("HWO_STAIR_WORKDIR");
    if (!w || !*w) w = std::getenv("TEMP");
    if (!w || !*w) w = ".";
    return w;
}

bool HWOStairBuilderCAA::ReadSpecFile(const std::string& tag, StairParams& ioP)
{
    std::ifstream f((WorkDir() + "/HWO_STAIR_" + tag + ".txt").c_str());
    std::string line; if (!f || !std::getline(f, line)) return false;
    return StairPlanner::FromSpecText(line, ioP) > 0;
}

bool HWOStairBuilderCAA::WriteSpecFile(const StairParams& p)
{
    std::string spec = StairPlanner::ToSpecText(p);
    std::ofstream f((WorkDir() + "/HWO_STAIR_" + p.tag + ".txt").c_str());
    if (f) f << spec << "\n";
    std::ofstream l((WorkDir() + "/HWO_STAIR_last.txt").c_str());       // dialog default for the next new stair
    if (l) l << spec << "\n";
    return (bool)f;
}

// ---------------------------------------------------------------------
BuildResult HWOStairBuilderCAA::Begin(const StairPlan& plan, int& oDeleted)
{
    oDeleted = 0; _params = plan.params; _points.clear(); _planes.clear(); _nPt = _nPl = 0;
    CATUnicodeString msg;
    if (FAILED(HWOStairBridge::InitFromActivePart(_ctx, msg))) return BuildResult(false, "", msg.ConvertToChar());

    _map.Load(WorkDir() + "/hwo_stair_sections.csv", _mapMsg);          // optional (unknown names pass through)

    const std::string setName = "HWO_STAIR_" + _params.tag;
    HWOStairBridge::DeleteByPrefix(_ctx, U(_params.tag + "_"), U(setName), oDeleted);   // regeneration
    _ctx.created.RemoveAll();                                           // deletions are not rolled back

    CATIMmiMechanicalFeature_var spNone;
    if (FAILED(HWOStairBridge::CreateSet(_ctx, spNone, U(setName), _set)))  return BuildResult(false, "", "cannot create geometrical set " + setName);
    if (FAILED(HWOStairBridge::CreateSet(_ctx, _set, U(_params.tag + "_REF"), _ref))) return BuildResult(false, "", "cannot create reference set");
    // spec text as a string parameter (visible); failure is not blocking  [E] set as publisher
    CATBaseUnknown_var spOwner = _set;
    HWOStairBridge::PublishSpec(_ctx, spOwner, U(_params.tag + "_Spec"), U(StairPlanner::ToSpecText(_params)));
    return BuildResult(true, setName);
}

HRESULT HWOStairBuilderCAA::Point(const Vec3& p, CATIMmiMechanicalFeature_var& o)
{
    char key[96]; std::snprintf(key, sizeof key, "%.2f/%.2f/%.2f", p.x, p.y, p.z);
    std::map<std::string, CATIMmiMechanicalFeature_var>::iterator it = _points.find(key);
    if (it != _points.end()) { o = it->second; return S_OK; }
    double mm[3] = { p.x, p.y, p.z };
    char name[64]; std::snprintf(name, sizeof name, "%s_P%03d", _params.tag.c_str(), ++_nPt);
    HRESULT hr = HWOStairBridge::CreatePoint(_ctx, _ref, mm, CATUnicodeString(name), o);
    if (SUCCEEDED(hr)) _points[key] = o;
    return hr;
}

HRESULT HWOStairBuilderCAA::Plane(double a, double b, double c, double d, CATIMmiMechanicalFeature_var& o)
{
    // canonical sign: first non-zero component positive -> shared planes are created once
    double s = std::fabs(a) > 1e-9 ? a : std::fabs(b) > 1e-9 ? b : c;
    if (s < 0) { a = -a; b = -b; c = -c; d = -d; }
    // rounding 1e-4 (normal) / 0.1 mm (distance), -0 folded to 0 -> float noise does not split shared planes
    if (std::fabs(a) < 5e-5) a = 0;
    if (std::fabs(b) < 5e-5) b = 0;
    if (std::fabs(c) < 5e-5) c = 0;
    if (std::fabs(d) < 0.05) d = 0;
    char key[128]; std::snprintf(key, sizeof key, "%.4f/%.4f/%.4f/%.1f", a, b, c, d);
    std::map<std::string, CATIMmiMechanicalFeature_var>::iterator it = _planes.find(key);
    if (it != _planes.end()) { o = it->second; return S_OK; }
    char name[64]; std::snprintf(name, sizeof name, "%s_PL%03d", _params.tag.c_str(), ++_nPl);
    HRESULT hr = HWOStairBridge::CreatePlane(_ctx, _ref, a, b, c, d, CATUnicodeString(name), o);
    if (SUCCEEDED(hr)) _planes[key] = o;
    return hr;
}

BuildResult HWOStairBuilderCAA::CreateMember(const MemberSpec& m)
{
    CATIMmiMechanicalFeature_var p1, p2;
    if (FAILED(Point(m.p1, p1)) || FAILED(Point(m.p2, p2))) return BuildResult(false, m.id, "point creation failed");
    HWOStairMemberSpec s;
    s.name = U(m.id);
    s.sectionName = U(_map.Catia(m.section));
    s.anchorPoint = U(m.anchor);
    s.betaDeg = m.betaDeg;
    s.material = U(_map.Catia(_params.material));
    CATBaseUnknown_var spMember;
    if (FAILED(HWOStairBridge::CreateMemberPtPt(_ctx, _set, p1, p2, s, spMember)))
        return BuildResult(false, m.id, "member failed (section '" + _map.Catia(m.section) + "' in Structure resources?)");
    return BuildResult(true, m.id);
}

BuildResult HWOStairBuilderCAA::CreatePlate(const PlateSpec& p)
{
    if (p.poly.size() < 3) return BuildResult(false, p.id, "polygon < 3 points");
    Vec3 n(0, 0, 0);                                                    // Newell normal
    for (size_t i = 0; i < p.poly.size(); i++) { const Vec3& a = p.poly[i]; const Vec3& b = p.poly[(i + 1) % p.poly.size()];
        n.x += (a.y - b.y) * (a.z + b.z); n.y += (a.z - b.z) * (a.x + b.x); n.z += (a.x - b.x) * (a.y + b.y); }
    n = Unit(n);
    CATIMmiMechanicalFeature_var support;
    if (FAILED(Plane(n.x, n.y, n.z, Dot(n, p.poly[0]), support))) return BuildResult(false, p.id, "support plane failed");
    CATListValCATIMmiMechanicalFeature_var limits;
    for (size_t i = 0; i < p.poly.size(); i++) {                        // one limiting plane per edge, normal to the support
        const Vec3& a = p.poly[i]; const Vec3& b = p.poly[(i + 1) % p.poly.size()];
        Vec3 e = Unit(Cross(Sub(b, a), n));
        CATIMmiMechanicalFeature_var lim;
        if (FAILED(Plane(e.x, e.y, e.z, Dot(e, a), lim))) return BuildResult(false, p.id, "limit plane failed");
        limits.Append(lim);
    }
    HWOStairPanelSpec s;
    s.name = U(p.id);
    s.thicknessMm = p.thkMm;
    s.throwOrientation = AxisOrientation(p.throwDir);
    s.material = U(_map.Catia(_params.material));
    CATIMmiMechanicalFeature_var panel;
    if (FAILED(HWOStairBridge::CreatePanel(_ctx, _set, support, limits, s, panel)))
        return BuildResult(false, p.id, "panel / plate failed");
    return BuildResult(true, p.id);
}

BuildResult HWOStairBuilderCAA::End(bool commit)
{
    if (!commit) { HWOStairBridge::Rollback(_ctx); return BuildResult(true, "", "rolled back"); }
    CATBaseUnknown_var spPart = _ctx.spPart;
    HRESULT hr = HWOStairBridge::Update(_ctx, spPart);
    WriteSpecFile(_params);
    char b[96]; std::snprintf(b, sizeof b, "points %d, planes %d", _nPt, _nPl);
    return BuildResult(SUCCEEDED(hr), "", SUCCEEDED(hr) ? b : "part update failed (see the CATIA update error list)");
}
