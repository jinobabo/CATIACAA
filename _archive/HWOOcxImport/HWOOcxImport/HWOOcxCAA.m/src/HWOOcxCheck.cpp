// HWOOcxCheck.cpp - see HWOOcxCheck.h. Messages are UTF-8 Korean (shown in CATIA through CATUnicodeString::BuildFromUTF8).
#include "HWOOcxCheck.h"
#include "HWOOcxXml.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>

namespace hwo { namespace ocx {

const char* SevName(Sev s) { return s == kError ? "ERROR" : s == kWarn ? "WARN" : "INFO"; }

static std::string Trim(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
static std::string Upper(std::string s) { for (size_t i = 0; i < s.size(); i++) s[i] = (char)toupper((unsigned char)s[i]); return s; }
static std::string F(double v, int d)
{
    char b[64]; std::snprintf(b, sizeof b, "%.*f", d, v); return b;
}
static std::string N(long long v)                     // 12,345
{
    std::string s = std::to_string(v < 0 ? -v : v), o; int c = 0;
    for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++c % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
    return v < 0 ? "-" + o : o;
}

void LoadOptions(const std::string& text, CheckOptions& o, std::string& err)
{
    std::istringstream is(text); std::string l;
    while (std::getline(is, l)) {
        size_t h = l.find('#'); if (h != std::string::npos) l = l.substr(0, h);
        size_t e = l.find('='); if (e == std::string::npos) continue;
        std::string k = Trim(l.substr(0, e)), v = Trim(l.substr(e + 1)); if (k.empty() || v.empty()) continue;
        bool ok; double d = ToDouble(v, &ok); if (!ok) { err += "옵션 값 오류: " + k + "\n"; continue; }
        if (k == "closeTol") o.closeTol = d; else if (k == "planarTol") o.planarTol = d; else if (k == "straightTol") o.straightTol = d;
        else if (k == "areaTol") o.areaTol = d; else if (k == "weightTol") o.weightTol = d; else if (k == "density") o.density = d;
        else if (k == "holePlaneTol") o.holePlaneTol = d; else if (k == "thkMin") o.thkMin = d; else if (k == "thkMax") o.thkMax = d;
        else err += "알 수 없는 옵션: " + k + "\n";
    }
}

// ------------------------------------------------------------------ geometry
static Vec3 Sub(const Vec3& a, const Vec3& b) { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
static double Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec3 Cross(const Vec3& a, const Vec3& b) { return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static double Len(const Vec3& a) { return std::sqrt(Dot(a, a)); }
static Vec3 Unit(const Vec3& a) { double l = Len(a); return l > 0 ? Vec3(a.x / l, a.y / l, a.z / l) : Vec3(0, 0, 1); }

struct Plane2D {                                            // best-fit plane + 2D basis for a closed contour
    Vec3 c, n, u, v; double area;                           // area mm2 (Newell, projected)
    std::vector<std::pair<double, double> > poly;
};
static std::vector<Vec3> OpenLoop(const std::vector<Vec3>& p)
{
    std::vector<Vec3> q = p; if (q.size() > 3 && Len(Sub(q.front(), q.back())) < 1e-3) q.pop_back(); return q;
}
static bool MakePlane(const std::vector<Vec3>& pts, Plane2D& P)
{
    std::vector<Vec3> q = OpenLoop(pts); if (q.size() < 3) return false;
    Vec3 nw; for (size_t i = 0; i < q.size(); i++) { const Vec3& a = q[i]; const Vec3& b = q[(i + 1) % q.size()];
        nw.x += (a.y - b.y) * (a.z + b.z); nw.y += (a.z - b.z) * (a.x + b.x); nw.z += (a.x - b.x) * (a.y + b.y); }
    P.area = Len(nw) / 2.0; if (P.area < 1e-6) return false;
    P.n = Unit(nw); P.c = Vec3(); for (size_t i = 0; i < q.size(); i++) { P.c.x += q[i].x; P.c.y += q[i].y; P.c.z += q[i].z; }
    P.c.x /= q.size(); P.c.y /= q.size(); P.c.z /= q.size();
    Vec3 t = std::fabs(P.n.z) < 0.9 ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
    P.u = Unit(Cross(t, P.n)); P.v = Cross(P.n, P.u);
    P.poly.clear(); for (size_t i = 0; i < q.size(); i++) { Vec3 d = Sub(q[i], P.c); P.poly.push_back(std::make_pair(Dot(d, P.u), Dot(d, P.v))); }
    return true;
}
static double PlanarDev(const std::vector<Vec3>& pts, const Plane2D& P)
{
    double m = 0; for (size_t i = 0; i < pts.size(); i++) m = (std::max)(m, std::fabs(Dot(Sub(pts[i], P.c), P.n))); return m;
}
static bool InPoly(double x, double y, const std::vector<std::pair<double, double> >& p)
{
    bool c = false;
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
        if (((p[i].second > y) != (p[j].second > y)) && (x < (p[j].first - p[i].first) * (y - p[i].second) / (p[j].second - p[i].second) + p[i].first)) c = !c;
    return c;
}
static bool Straight(const std::vector<Vec3>& p, double tol)
{
    if (p.size() < 3) return true;
    Vec3 a = p.front(), d = Sub(p.back(), a); double L = Len(d); if (L < 1e-6) return false; d = Unit(d);
    for (size_t i = 1; i + 1 < p.size(); i++) { Vec3 w = Sub(p[i], a); double t = Dot(w, d); Vec3 q(w.x - d.x * t, w.y - d.y * t, w.z - d.z * t); if (Len(q) > tol) return false; }
    return true;
}
static double Dim(const OcxHoleDef& h, const char* k) { std::map<std::string, double>::const_iterator i = h.dims.find(k); return i == h.dims.end() ? -1 : i->second; }
bool IsParametricHole(const OcxHoleDef& h) { return h.type == "RectangularHole" || h.type == "ParametricCircle" || h.type == "SymmetricalHole" || h.type == "Circle" || h.type == "RectangularMickeyMouseEars"; }
double HoleAreaM2(const OcxHoleDef& h)
{
    const double PI = 3.14159265358979323846;
    double W = Dim(h, "Width"), H = Dim(h, "Height"), R = Dim(h, "FilletRadius"), D = Dim(h, "Diameter");
    if (h.type == "ParametricCircle" || h.type == "Circle") return D > 0 ? PI * D * D / 4.0 / 1e6 : -1;
    if (h.type == "RectangularHole") { if (W <= 0 || H <= 0) return -1; double r = (std::max)(0.0, (std::min)(R, (std::min)(W, H) / 2)); return (W * H - (4.0 - PI) * r * r) / 1e6; }
    if (h.type == "SymmetricalHole") { if (W <= 0 || H <= 0) return -1; double a = (std::min)(W, H), b = (std::max)(W, H); return ((b - a) * a + PI * a * a / 4.0) / 1e6; }   // slot / oval with half-circle ends
    return -1;
}

// ------------------------------------------------------------------ checks
namespace {
struct Ctx {
    const OcxModel& M; const CheckOptions& O; CheckResult& R;
    Ctx(const OcxModel& m, const CheckOptions& o, CheckResult& r) : M(m), O(o), R(r) {}
    void Add(Sev s, const char* code, const std::string& object, const std::string& msg, long line, int obj = -1)
    {
        Issue i; i.sev = s; i.code = code; i.object = object; i.msg = msg; i.line = line; i.obj = obj; R.issues.push_back(i);
        R.codeCount[code]++; if (s == kError) R.nErr++; else if (s == kWarn) R.nWarn++; else R.nInfo++;
        if (obj >= 0 && s > R.obj[obj].status) R.obj[obj].status = s;
    }
    std::string Label(int i) const { const OcxObj& o = M.objs[i]; return o.name.empty() ? std::string(KindName(o.kind)) + " " + o.id : o.name; }
};
}

CheckResult CheckModel(const OcxModel& M, const CheckOptions& O)
{
    CheckResult R; Ctx C(M, O, R);
    R.obj.resize(M.objs.size());
    if (!M.parseError.empty()) {
        C.Add(kError, "E001", M.path, M.parseError, 0); R.fatal = M.rootName.empty() || M.rootName != "ocxXML" || M.panels.empty();
        if (R.fatal) return R;                                   // partial XML: keep checking what was read
    }
    // ---- file / header
    if (M.schemaVersion.empty()) C.Add(kWarn, "W002", "ocxXML", "schemaVersion 속성이 없습니다", 1);
    else if (M.schemaVersion.compare(0, 2, "3.") != 0) C.Add(kWarn, "W002", "ocxXML", "schemaVersion " + M.schemaVersion + " — v01은 3.x 기준으로 확인했습니다 (2.x는 요소 이름이 다를 수 있음)", 1);
    if (M.distTol < 0) C.Add(kInfo, "I003", "Vessel", "DistanceTolerance 없음 → 기본 1 mm 사용", 0);
    for (std::map<std::string, std::string>::const_iterator u = M.unknownUnits.begin(); u != M.unknownUnits.end(); ++u)
        C.Add(kWarn, "W090", u->second, "알 수 없는 길이 단위 '" + u->first + "' — 값을 변환하지 않았습니다", 0);
    for (std::map<std::string, double>::const_iterator p = M.particulars.begin(); p != M.particulars.end(); ++p)
        if (p->second == 0.0 && p->first != "AP_Pos") C.Add(kWarn, "W080", "PrincipalParticulars", p->first + " = 0 (미입력)", 0);

    // ---- ids, GUIDs, references
    for (size_t i = 0; i < M.duplicateIds.size(); i++) C.Add(kError, "E010", M.duplicateIds[i].first, "id 중복", M.duplicateIds[i].second);
    int dupGuid = 0; for (std::map<std::string, int>::const_iterator g = M.guidCount.begin(); g != M.guidCount.end(); ++g) if (g->second > 1) {
        if (dupGuid++ < 50) C.Add(kWarn, "W013", g->first, "GUIDRef가 " + std::to_string(g->second) + "개 요소에서 중복", 0); }
    if (dupGuid > 50) C.Add(kWarn, "W013", "(외 " + N(dupGuid - 50) + "건)", "GUIDRef 중복 — 목록 생략", 0);
    std::map<std::string, long> mism; std::map<std::string, std::string> mismOwner;
    for (size_t i = 0; i < M.refs.size(); i++) {
        const OcxRef& r = M.refs[i]; std::map<std::string, OcxIdDef>::const_iterator t = M.ids.find(r.localRef);
        if (t == M.ids.end()) { C.Add(kError, "E011", r.owner, "참조 대상 없음: localRef=\"" + r.localRef + "\" (" + r.refType + ")", r.line); continue; }
        const std::string& e = t->second.elem; const std::string& rt = r.refType;
        bool okType = rt.empty() || rt == e || (rt == "ReferencePlane" && e == "RefPlane") || (rt == "Surface" && (e.find("Surface") != std::string::npos || e.find("3D") != std::string::npos || e == "Cylinder3D"))
            || (rt == "Curve" && e.find("3D") != std::string::npos) || (rt == "Hole2D" && e == "Hole2D");
        if (!okType) { std::string k = rt + " → <" + e + ">"; if (!mism.count(k)) { mism[k] = r.line; mismOwner[k] = r.owner; } }
    }
    for (std::map<std::string, long>::const_iterator m = mism.begin(); m != mism.end(); ++m) C.Add(kWarn, "W012", mismOwner[m->first], "refType 불일치: " + m->first, m->second);

    // ---- library
    std::map<std::string, const OcxMaterial*> mat; for (size_t i = 0; i < M.materials.size(); i++) mat[M.materials[i].id] = &M.materials[i];
    std::map<std::string, const OcxSection*> sec;  for (size_t i = 0; i < M.sections.size(); i++) sec[M.sections[i].id] = &M.sections[i];
    std::map<std::string, const OcxHoleDef*> hol;  for (size_t i = 0; i < M.holes.size(); i++) hol[M.holes[i].id] = &M.holes[i];
    for (size_t i = 0; i < M.materials.size(); i++) {
        const OcxMaterial& m = M.materials[i]; std::string a = Upper(m.name), g = Upper(m.grade), a2 = a; a2.erase(std::remove(a2.begin(), a2.end(), 'H'), a2.end());
        if (!g.empty() && g != a && g != a2) C.Add(kWarn, "W070", "Material " + m.name, "grade 속성 \"" + m.grade + "\"이 이름 \"" + m.name + "\"과 다름 → 3DX 재질 매핑은 name 기준 권장", m.line);
    }
    for (size_t i = 0; i < M.sections.size(); i++) if (M.sections[i].type.empty() || M.sections[i].dims.empty())
        C.Add(kWarn, "W071", "BarSection " + M.sections[i].name, "단면 형식/치수 없음", M.sections[i].line);
    for (size_t i = 0; i < M.holes.size(); i++) if (!IsParametricHole(M.holes[i]))
        C.Add(kWarn, "W050", "Hole2D " + M.holes[i].name, "형식 " + M.holes[i].type + " — 표준 Opening이 아님 (v02: Contour Opening)", M.holes[i].line);

    // ---- panels
    int undef = 0;
    for (size_t p = 0; p < M.panels.size(); p++) {
        const OcxPanel& P = M.panels[p]; int plates = 0;
        for (size_t k = 0; k < P.objs.size(); k++) if (M.objs[P.objs[k]].kind == kPlate) plates++;
        if (P.func.empty() || P.func.find("UNDEFINED") == 0) undef++;
        if (plates == 0) C.Add(kWarn, "W061", P.name, "Panel에 Plate가 없습니다", P.line);
        if (P.desc.empty()) C.Add(kInfo, "I062", P.name, "Description 없음 → 분류 불가 (기본: SFD Plate)", P.line);
    }
    if (undef) C.Add(kWarn, "W060", "(" + N(undef) + " / " + N((long long)M.panels.size()) + " panels)", "functionType이 UNDEFINED → Panel 분류는 Description으로 합니다", 0);

    // ---- objects
    std::vector<Plane2D> planes(M.objs.size()); std::vector<bool> hasPlane(M.objs.size(), false);
    for (size_t i = 0; i < M.objs.size(); i++) {
        const OcxObj& o = M.objs[i]; ObjResult& r = R.obj[i]; std::string L = C.Label((int)i);
        if (o.kind == kPlate || o.kind == kBracket) {
            if (o.pts.size() < 3) { C.Add(kError, "E020", L, "외곽선(OuterContour) 점 부족: " + std::to_string(o.pts.size()), o.line, (int)i); }
            else {
                double gap = Len(Sub(o.pts.front(), o.pts.back()));
                if (gap > O.closeTol) C.Add(kWarn, "W021", L, "외곽선이 닫히지 않음 (시작-끝 " + F(gap, 1) + " mm)", o.line, (int)i);
                if (MakePlane(o.pts, planes[i])) {
                    hasPlane[i] = true; r.planarDev = PlanarDev(o.pts, planes[i]); r.flat = r.planarDev <= O.planarTol; r.outerArea = planes[i].area / 1e6;
                    if (!r.flat) C.Add(kInfo, "I022", L, "곡판/꺾인 판 (평면 편차 " + F(r.planarDev, 1) + " mm) → 곡면 Support 필요", o.line, (int)i);
                } else C.Add(kError, "E020", L, "외곽선 면적 0 (퇴화)", o.line, (int)i);
            }
            if (o.thk <= 0) C.Add(kError, "E023", L, "두께(PlateMaterial/Thickness) 없음", o.line, (int)i);
            else if (o.thk < O.thkMin || o.thk > O.thkMax) C.Add(kWarn, "W024", L, "두께 " + F(o.thk, 1) + " mm — 범위(" + F(O.thkMin, 0) + "~" + F(O.thkMax, 0) + ") 밖", o.line, (int)i);
            if (o.matRef.empty()) C.Add(kWarn, "W033", L, "재질 참조 없음", o.line, (int)i);
            if (o.innerContours) C.Add(kInfo, "I025", L, "InnerContour " + std::to_string(o.innerContours) + "개 (판 안쪽 Cut)", o.line, (int)i);
            r.target = o.kind == kBracket ? "SDD Bracket (Sketch-based Plate)" : r.flat ? "SFD Plate (평면 Support)" : "SFD Plate (곡면 Support)";
        }
        else if (o.kind == kStiffener || o.kind == kEdge) {
            if (o.pts.size() < 2) C.Add(kError, "E030", L, "TraceLine 점 부족: " + std::to_string(o.pts.size()), o.line, (int)i);
            else r.straight = Straight(o.pts, O.straightTol);
            if (o.secRef.empty()) C.Add(kError, "E031", L, "SectionRef 없음", o.line, (int)i);
            else if (!sec.count(o.secRef)) C.Add(kError, "E031", L, "단면 정의 없음: " + o.secRef, o.line, (int)i);
            if (!o.hasWeb) C.Add(kWarn, "W032", L, "Inclination/WebDirection 없음 → 방향 기본값 필요", o.line, (int)i);
            if (o.matRef.empty()) C.Add(kWarn, "W033", L, "재질 참조 없음", o.line, (int)i);
            r.target = o.kind == kEdge ? "SFD Stiffener (Free Edge)" : r.straight ? "SFD Stiffener (SurfSurf)" : "SFD Stiffener (곡선 Trace)";
        }
        else if (o.kind == kSeam) {
            if (o.pts.size() < 2) C.Add(kWarn, "W040", L, "Seam TraceLine 점 부족", o.line, (int)i);
            r.target = "SFD Seam (Plate Split)";
        }
    }
    // ---- openings: def, placement on a plate of the same panel
    for (size_t i = 0; i < M.objs.size(); i++) {
        const OcxObj& o = M.objs[i]; if (o.kind != kHole) continue; ObjResult& r = R.obj[i]; std::string L = C.Label((int)i);
        std::map<std::string, const OcxHoleDef*>::const_iterator d = hol.find(o.holeRef);
        if (o.holeRef.empty() || d == hol.end()) { C.Add(kError, "E051", L, "Hole2D 정의 없음: " + o.holeRef, o.line, (int)i); r.target = "생성 불가"; continue; }
        if (!o.hasTransform) { C.Add(kError, "E053", L, "Transformation/Origin 없음", o.line, (int)i); r.target = "생성 불가"; continue; }
        bool param = IsParametricHole(*d->second);
        r.target = param ? "SFD Opening (표준 형상)" : "SFD Opening (Contour, v02)";
        if (o.panel < 0) { C.Add(kWarn, "W052", L, "Panel 밖의 Opening", o.line, (int)i); continue; }
        const OcxPanel& P = M.panels[o.panel];
        for (size_t k = 0; k < P.objs.size(); k++) {
            int pi = P.objs[k]; if (M.objs[pi].kind != kPlate || !hasPlane[pi]) continue; const Plane2D& pl = planes[pi];
            Vec3 d3 = Sub(o.origin, pl.c); if (std::fabs(Dot(d3, pl.n)) > O.holePlaneTol + R.obj[pi].planarDev) continue;
            if (!InPoly(Dot(d3, pl.u), Dot(d3, pl.v), pl.poly)) continue;
            r.hostPlate = pi; R.obj[pi].holes++; double a = HoleAreaM2(*d->second); if (a > 0) R.obj[pi].holeArea += a; break;
        }
        if (r.hostPlate < 0) C.Add(kWarn, "W052", L, "Opening 중심이 같은 Panel의 어느 Plate 위에도 없음 (" + d->second->name + ")", o.line, (int)i);
    }
    // ---- plate area / weight consistency (flat plates)
    for (size_t i = 0; i < M.objs.size(); i++) {
        const OcxObj& o = M.objs[i]; ObjResult& r = R.obj[i]; if (o.kind != kPlate || r.outerArea <= 0) continue; std::string L = C.Label((int)i);
        if (o.netArea > 0 && r.flat) {
            double expect = r.outerArea - r.holeArea, dev = (expect - o.netArea) / o.netArea;
            if (std::fabs(dev) > O.areaTol)
                C.Add(kWarn, "W026", L, "면적 불일치: 외곽 " + F(r.outerArea, 2) + " − Opening " + F(r.holeArea, 2) + " = " + F(expect, 2) + " m², OCX NetArea " + F(o.netArea, 2)
                    + " m² (" + (dev > 0 ? "+" : "") + F(dev * 100, 1) + "%)" + (dev > 0 ? " → OCX에 없는 개구부/Cut 추정" : ""), o.line, (int)i);
        }
        if (o.netArea > 0 && o.thk > 0 && o.weight > 0) {
            double w = o.netArea * o.thk / 1000.0 * O.density, dev = (w - o.weight) / o.weight;
            if (std::fabs(dev) > O.weightTol) C.Add(kWarn, "W027", L, "중량 불일치: NetArea×t×ρ = " + F(w, 1) + " kg, OCX DryWeight " + F(o.weight, 1) + " kg (" + F(dev * 100, 1) + "%)", o.line, (int)i);
        }
    }
    // ---- OCX concepts present in the file but not interpreted by v01
    static const char* notUsed[] = { "Pillar", "Compartment", "Member", "CorrugatedPanel", "FeatureCope", "EndCutEnd1", "EndCutEnd2", "SlotParameters", "CollarPlate", "Notch", "WeldDefinition", 0 };
    for (int k = 0; notUsed[k]; k++) { std::map<std::string, long long>::const_iterator e = M.elementCount.find(notUsed[k]);
        if (e != M.elementCount.end() && e->second > 0) C.Add(kInfo, "I091", notUsed[k], N(e->second) + "개 — v01에서 해석하지 않음 (v02 이후)", 0); }
    for (size_t i = 0; i < R.obj.size(); i++) if (R.obj[i].status == kError) R.obj[i].target = "생성 불가 (오류)";
    return R;
}

// ------------------------------------------------------------------ report files
static std::string Csv(const std::string& s)
{
    if (s.find_first_of(",\"\r\n") == std::string::npos) return s;
    std::string o = "\""; for (size_t i = 0; i < s.size(); i++) { if (s[i] == '"') o += "\"\""; else o += s[i]; } return o + "\"";
}
static const char* kBom = "\xEF\xBB\xBF";

std::string ObjectsCsv(const OcxModel& M, const CheckResult& R)
{
    std::map<std::string, std::string> mat, sec, hol;
    for (size_t i = 0; i < M.materials.size(); i++) mat[M.materials[i].id] = M.materials[i].name;
    for (size_t i = 0; i < M.sections.size(); i++) sec[M.sections[i].id] = M.sections[i].name;
    for (size_t i = 0; i < M.holes.size(); i++) hol[M.holes[i].id] = M.holes[i].name;
    std::ostringstream s; s << kBom << "no,type,id,name,panel,description,thickness_mm,section,material,points,net_area_m2,outer_area_m2,openings,dry_weight_kg,flat_or_straight,status,target_3dx(proposal),line\n";
    for (size_t i = 0; i < M.objs.size(); i++) {
        const OcxObj& o = M.objs[i]; const ObjResult& r = R.obj.size() > i ? R.obj[i] : ObjResult();
        const OcxPanel* P = o.panel >= 0 ? &M.panels[o.panel] : 0;
        std::string geo = (o.kind == kPlate || o.kind == kBracket) ? (r.flat ? "flat" : "curved(" + F(r.planarDev, 0) + "mm)") : (o.kind == kStiffener || o.kind == kEdge) ? (r.straight ? "straight" : "curved") : "";
        s << i + 1 << ',' << KindName(o.kind) << ',' << Csv(o.id) << ',' << Csv(o.name) << ',' << Csv(P ? P->name : "") << ',' << Csv(P ? P->desc : "") << ','
          << (o.thk > 0 ? F(o.thk, 1) : "") << ',' << Csv(o.kind == kHole ? (hol.count(o.holeRef) ? hol[o.holeRef] : o.holeRef) : sec.count(o.secRef) ? sec[o.secRef] : o.secRef) << ','
          << Csv(mat.count(o.matRef) ? mat[o.matRef] : o.matRef) << ',' << o.pts.size() << ',' << (o.netArea > 0 ? F(o.netArea, 3) : "") << ',' << (r.outerArea > 0 ? F(r.outerArea, 3) : "") << ','
          << (o.kind == kPlate ? std::to_string(r.holes) : "") << ',' << (o.weight > 0 ? F(o.weight, 1) : "") << ',' << geo << ',' << SevName(r.status) << ',' << Csv(r.target) << ',' << o.line << '\n';
    }
    return s.str();
}
std::string IssuesCsv(const OcxModel& M, const CheckResult& R)
{
    std::ostringstream s; s << kBom << "severity,code,object,message,line\n";
    std::vector<size_t> ord(R.issues.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = i;
    std::stable_sort(ord.begin(), ord.end(), [&](size_t a, size_t b) { return R.issues[a].sev > R.issues[b].sev; });
    for (size_t k = 0; k < ord.size(); k++) { const Issue& i = R.issues[ord[k]]; s << SevName(i.sev) << ',' << i.code << ',' << Csv(i.object) << ',' << Csv(i.msg) << ',' << (i.line > 0 ? std::to_string(i.line) : "") << '\n'; }
    (void)M; return s.str();
}
std::string PanelsCsv(const OcxModel& M, const CheckResult& R)
{
    std::ostringstream s; s << kBom << "no,id,name,description,functionType,tightness,plates,brackets,stiffeners,edge_reinf,seams,openings,openings_placed,dry_weight_kg,worst_status,line\n";
    for (size_t p = 0; p < M.panels.size(); p++) {
        const OcxPanel& P = M.panels[p]; int c[kKindCount] = { 0 }, placed = 0; double w = 0; Sev worst = kInfo;
        for (size_t k = 0; k < P.objs.size(); k++) { int i = P.objs[k]; const OcxObj& o = M.objs[i]; c[o.kind]++; if (o.weight > 0) w += o.weight;
            if (R.obj.size() > (size_t)i) { if (R.obj[i].status > worst) worst = R.obj[i].status; if (o.kind == kHole && R.obj[i].hostPlate >= 0) placed++; } }
        s << p + 1 << ',' << Csv(P.id) << ',' << Csv(P.name) << ',' << Csv(P.desc) << ',' << Csv(P.func) << ',' << Csv(P.tight) << ','
          << c[kPlate] << ',' << c[kBracket] << ',' << c[kStiffener] << ',' << c[kEdge] << ',' << c[kSeam] << ',' << c[kHole] << ',' << placed << ',' << F(w, 1) << ',' << SevName(worst) << ',' << P.line << '\n';
    }
    return s.str();
}

std::string ReportText(const OcxModel& M, const CheckResult& R, const CheckOptions& O)
{
    std::ostringstream s;
    s << "HWO OCX Check v01 — 결과 보고\n";
    s << "======================================================\n";
    s << "파일      : " << M.path << "\n";
    s << "크기/시간 : " << N(M.bytes) << " bytes · 읽기 " << F(M.seconds, 2) << " s\n";
    if (R.fatal) {
        s << "\n[ERROR] " << M.parseError << "\n";
        if (M.bytes > 0) s << "→ OCX로 읽을 수 없습니다. XML 형식과 루트 요소(ocx:ocxXML)를 확인하세요. 확장자(.doc 등)는 상관없습니다.\n";
        return s.str();
    }
    auto Hdr = [&](const char* k) { std::map<std::string, std::string>::const_iterator h = M.header.find(k); return h == M.header.end() ? std::string("-") : h->second; };
    s << "스키마    : " << M.schemaVersion << " (" << M.rootNs << ")\n";
    s << "작성 CAD  : " << Hdr("originating_system") << " " << Hdr("application_version") << "\n";
    s << "작성 시각 : " << Hdr("time_stamp") << "\n";
    s << "선박      : " << M.vesselName << "\n";
    if (!M.particulars.empty()) { s << "주요 치수 : "; int k = 0;
        for (std::map<std::string, double>::const_iterator p = M.particulars.begin(); p != M.particulars.end(); ++p) {
            std::string u = M.particularUnits.count(p->first) ? M.particularUnits.find(p->first)->second : "";
            bool len = u == "Um" || u == "Umm" || u == "Ucm";
            s << (k++ ? " · " : "") << p->first << " " << (len ? F(p->second / 1000.0, 2) + " m" : F(p->second, 2)); }
        s << "\n"; }
    s << "\n[1] 객체 수\n";
    s << "  Panel " << N((long long)M.panels.size()) << " · Plate " << N(M.Count(kPlate)) << " · Stiffener " << N(M.Count(kStiffener)) << " · Bracket " << N(M.Count(kBracket))
      << " · EdgeReinforcement " << N(M.Count(kEdge)) << " · Seam " << N(M.Count(kSeam)) << " · Opening " << N(M.Count(kHole)) << "\n";
    s << "  Library: Material " << M.materials.size() << " · BarSection " << M.sections.size() << " · Hole2D " << M.holes.size() << " · RefPlane " << M.refPlanes.size()
      << " (X " << std::count_if(M.refPlanes.begin(), M.refPlanes.end(), [](const OcxRefPlane& r) { return r.axis == 'X'; })
      << " / Y " << std::count_if(M.refPlanes.begin(), M.refPlanes.end(), [](const OcxRefPlane& r) { return r.axis == 'Y'; })
      << " / Z " << std::count_if(M.refPlanes.begin(), M.refPlanes.end(), [](const OcxRefPlane& r) { return r.axis == 'Z'; }) << ")\n";
    // bbox + weight
    double mn[3] = { 1e300, 1e300, 1e300 }, mx[3] = { -1e300, -1e300, -1e300 }, wk[kKindCount] = { 0 };
    for (size_t i = 0; i < M.objs.size(); i++) { const OcxObj& o = M.objs[i]; if (o.weight > 0) wk[o.kind] += o.weight;
        for (size_t k = 0; k < o.pts.size(); k++) { const double v[3] = { o.pts[k].x, o.pts[k].y, o.pts[k].z }; for (int a = 0; a < 3; a++) { mn[a] = (std::min)(mn[a], v[a]); mx[a] = (std::max)(mx[a], v[a]); } } }
    if (mn[0] < 1e299) s << "  범위(m): X " << F(mn[0] / 1000, 2) << " ~ " << F(mx[0] / 1000, 2) << " · Y " << F(mn[1] / 1000, 2) << " ~ " << F(mx[1] / 1000, 2) << " · Z " << F(mn[2] / 1000, 2) << " ~ " << F(mx[2] / 1000, 2) << "\n";
    double wt = 0; for (int k = 0; k < kKindCount; k++) wt += wk[k];
    s << "  DryWeight 합계: " << F(wt / 1000, 1) << " t (Plate " << F(wk[kPlate] / 1000, 1) << " · Stiffener " << F(wk[kStiffener] / 1000, 1) << " · Bracket " << F(wk[kBracket] / 1000, 1) << " · Edge " << F(wk[kEdge] / 1000, 1) << ")\n";

    s << "\n[2] Panel 분류 (Description · WaterTight)\n";
    std::map<std::string, std::pair<int, int> > byDesc;
    for (size_t p = 0; p < M.panels.size(); p++) { std::pair<int, int>& c = byDesc[M.panels[p].desc.empty() ? "(없음)" : M.panels[p].desc]; c.first++; if (M.panels[p].tight == "WaterTight") c.second++; }
    std::vector<std::pair<std::string, std::pair<int, int> > > bd(byDesc.begin(), byDesc.end());
    std::sort(bd.begin(), bd.end(), [](const std::pair<std::string, std::pair<int, int> >& a, const std::pair<std::string, std::pair<int, int> >& b) { return a.second.first > b.second.first; });
    for (size_t i = 0; i < bd.size(); i++) s << "  " << bd[i].first << " " << bd[i].second.first << (bd[i].second.second ? " (WT " + std::to_string(bd[i].second.second) + ")" : "") << "\n";

    s << "\n[3] 판 · 보강재 · Opening\n";
    int flat = 0, curved = 0, straight = 0, crv = 0, placed = 0, param = 0; std::map<double, int> thk; std::map<std::string, int> secUse;
    std::map<std::string, std::string> secName; for (size_t i = 0; i < M.sections.size(); i++) secName[M.sections[i].id] = M.sections[i].name;
    std::map<std::string, const OcxHoleDef*> hol; for (size_t i = 0; i < M.holes.size(); i++) hol[M.holes[i].id] = &M.holes[i];
    for (size_t i = 0; i < M.objs.size(); i++) { const OcxObj& o = M.objs[i]; const ObjResult& r = R.obj[i];
        if (o.kind == kPlate) { (r.flat ? flat : curved)++; if (o.thk > 0) thk[o.thk]++; }
        if (o.kind == kStiffener || o.kind == kEdge) { (r.straight ? straight : crv)++; secUse[secName.count(o.secRef) ? secName[o.secRef] : o.secRef]++; }
        if (o.kind == kHole) { if (r.hostPlate >= 0) placed++; if (hol.count(o.holeRef) && IsParametricHole(*hol[o.holeRef])) param++; } }
    s << "  Plate: 평판 " << flat << " · 곡판/꺾인 판 " << curved << " (평면 허용 " << F(O.planarTol, 0) << " mm)\n";
    if (!thk.empty()) { s << "  두께(mm): "; int k = 0; for (std::map<double, int>::const_iterator t = thk.begin(); t != thk.end(); ++t) s << (k++ ? ", " : "") << F(t->first, 1) << "×" << t->second; s << "\n"; }
    s << "  Stiffener/Edge: 직선 " << straight << " · 곡선 " << crv << "\n";
    std::vector<std::pair<std::string, int> > su(secUse.begin(), secUse.end());
    std::sort(su.begin(), su.end(), [](const std::pair<std::string, int>& a, const std::pair<std::string, int>& b) { return a.second > b.second; });
    s << "  단면 사용 상위: "; for (size_t i = 0; i < su.size() && i < 6; i++) s << (i ? ", " : "") << su[i].first << " ×" << su[i].second; s << (su.size() > 6 ? " …" : "") << "\n";
    s << "  Opening: " << M.Count(kHole) << " 중 판 위 배치 확인 " << placed << " · 표준 형상 " << param << "\n";

    s << "\n[4] 검사 결과: ERROR " << R.nErr << " · WARN " << R.nWarn << " · INFO " << R.nInfo << "\n";
    for (std::map<std::string, int>::const_iterator c = R.codeCount.begin(); c != R.codeCount.end(); ++c) {
        std::string ex; for (size_t i = 0; i < R.issues.size(); i++) if (R.issues[i].code == c->first) { ex = R.issues[i].msg; break; }
        if (ex.size() > 90) { size_t cut = 90; while (cut > 0 && ((unsigned char)ex[cut] & 0xC0) == 0x80) cut--; ex = ex.substr(0, cut) + "…"; }
        s << "  " << c->first << " ×" << c->second << "  예) " << ex << "\n";
    }
    s << "\n[5] 3DEXPERIENCE 생성 준비도 (v02 제안, Assumption)\n";
    std::map<std::string, int> tg; for (size_t i = 0; i < R.obj.size(); i++) if (!R.obj[i].target.empty()) tg[R.obj[i].target]++;
    for (std::map<std::string, int>::const_iterator t = tg.begin(); t != tg.end(); ++t) s << "  " << t->first << " : " << N(t->second) << "\n";
    int ready = 0; for (size_t i = 0; i < R.obj.size(); i++) if (R.obj[i].status != kError) ready++;
    s << "  → 오류 없는 객체 " << N(ready) << " / " << N((long long)R.obj.size()) << " (" << (R.obj.empty() ? std::string("-") : F(100.0 * ready / R.obj.size(), 1) + "%") << ")\n";
    return s.str();
}

} }
