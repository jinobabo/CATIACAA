// HWOOcxReader.cpp - see HWOOcxReader.h
//   Element names follow OCX 3.1.0 (https://3docx.org, V310) as found in H2597_A-OCX (NAPA Steel B274) [C, MD/DEEP_INDEX/OCX_H2597_A.md]
//   and in the AVEVA E3D / DNV 2.8.6 samples [C, MD/DEEP_INDEX/OCX_SAMPLE.md].
#include "HWOOcxReader.h"
#include "HWOOcxXml.h"
#include <chrono>
#include <cmath>
#include <fstream>

namespace hwo { namespace ocx {

const char* KindName(Kind k)
{
    static const char* n[] = { "Plate", "Bracket", "Stiffener", "EdgeReinforcement", "Seam", "Hole2DContour" };
    return k >= 0 && k < kKindCount ? n[k] : "?";
}
int OcxModel::Count(Kind k) const { int n = 0; for (size_t i = 0; i < objs.size(); i++) if (objs[i].kind == k) n++; return n; }

bool LengthToMm(const std::string& u, double& f)
{
    if (u == "Um") f = 1000.0; else if (u == "Umm") f = 1.0; else if (u == "Ucm") f = 10.0; else if (u == "Udm") f = 100.0;
    else if (u == "Ukm") f = 1.0e6; else if (u == "Uin") f = 25.4; else if (u == "Uft") f = 304.8;
    else { f = 1.0; return false; }
    return true;
}
static bool AreaToM2(const std::string& u, double& f)
{
    if (u == "Um2") f = 1.0; else if (u == "Umm2") f = 1.0e-6; else if (u == "Ucm2") f = 1.0e-4; else { f = 1.0; return false; }
    return true;
}
static bool MassToKg(const std::string& u, double& f)
{
    if (u == "UKg" || u == "Ukg") f = 1.0; else if (u == "Ut" || u == "Utonne") f = 1000.0; else if (u == "Ug") f = 1.0e-3; else { f = 1.0; return false; }
    return true;
}
static std::string Lower(std::string s) { for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]); return s; }
static std::string Trim(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
static bool IsObjElem(const std::string& l, Kind& k)
{
    if (l == "Plate") k = kPlate; else if (l == "Bracket") k = kBracket; else if (l == "Stiffener") k = kStiffener;
    else if (l == "EdgeReinforcement") k = kEdge; else if (l == "Seam") k = kSeam; else if (l == "Hole2DContour") k = kHole; else return false;
    return true;
}
static bool IsCurvePrim(const std::string& l)
{
    return l == "Line3D" || l == "NURBS3D" || l == "CircumArc3D" || l == "Arc3D" || l == "Circle3D" || l == "CircumCircle3D"
        || l == "Ellipse3D" || l == "PolyLine3D" || l == "Polyline3D";
}

namespace {
struct Frame { std::string local; int obj; int panel; int sec; int hole; };

struct Reader {
    OcxModel& M; XmlPullReader& X;
    std::vector<Frame> st;
    int curveOwner; size_t curveDepth;
    std::string err;
    Reader(OcxModel& m, XmlPullReader& x) : M(m), X(x), curveOwner(-1), curveDepth(0) {}

    const std::string* A(const char* n) { return X.Attr(n); }
    std::string As(const char* n) { const std::string* p = X.Attr(n); return p ? *p : std::string(); }
    const std::string& Parent(size_t up = 1) { static const std::string e; return st.size() > up ? st[st.size() - 1 - up].local : e; }

    bool Len(double& v, const std::string& elem)        // numericvalue + unit -> mm
    {
        const std::string* nv = A("numericvalue"); if (!nv) return false;
        bool ok; v = ToDouble(*nv, &ok); if (!ok) return false;
        double f; std::string u = As("unit"); if (!LengthToMm(u, f) && !u.empty() && !M.unknownUnits.count(u)) M.unknownUnits[u] = elem;
        v *= f; return true;
    }
    bool Coords(Vec3& p, const std::string& elem)
    {
        const std::string* c = A("coordinates"); if (!c) return false;
        std::vector<double> w; SplitWords(*c, w); if (w.size() < 3) return false;
        double f; std::string u = As("unit"); if (!LengthToMm(u, f) && !u.empty() && !M.unknownUnits.count(u)) M.unknownUnits[u] = elem;
        p = Vec3(w[0] * f, w[1] * f, w[2] * f); return true;
    }
    bool Dir(Vec3& d)
    {
        const std::string* c = A("direction"); if (!c) return false;
        std::vector<double> w; SplitWords(*c, w); if (w.size() < 3) return false;
        d = Vec3(w[0], w[1], w[2]); return true;
    }
    int CurObj() const { return st.empty() ? -1 : st.back().obj; }
    int CurPanel() const { return st.empty() ? -1 : st.back().panel; }

    bool Start()
    {
        const std::string& L = X.Local();
        M.elementCount[L]++;
        Frame f; f.local = L; f.obj = CurObj(); f.panel = CurPanel(); f.sec = st.empty() ? -1 : st.back().sec; f.hole = st.empty() ? -1 : st.back().hole;
        long line = X.Line();

        if (st.empty()) {                                                     // root
            M.rootName = L; M.schemaVersion = As("schemaVersion");
            std::string pre = X.QName().size() > L.size() ? X.QName().substr(0, X.QName().size() - L.size() - 1) : std::string();
            std::string key = pre.empty() ? "xmlns" : "xmlns:" + pre;
            for (size_t i = 0; i < X.Attrs().size(); i++) if (X.Attrs()[i].qname == key) M.rootNs = X.Attrs()[i].value;
            std::string ns = Lower(M.rootNs);
            if (L != "ocxXML") { err = "루트 요소가 ocxXML이 아닙니다 (<" + X.QName() + ">) — OCX 파일이 아닙니다"; return false; }
            if (ns.find("3docx") == std::string::npos && ns.find("ocx") == std::string::npos) { err = "OCX 네임스페이스가 아닙니다: " + M.rootNs; return false; }
        }
        // ids, GUIDs, references (generic, every element)
        if (const std::string* id = A("id")) {
            std::map<std::string, OcxIdDef>::iterator it = M.ids.find(*id);
            if (it != M.ids.end()) M.duplicateIds.push_back(std::make_pair(*id, line));
            else { OcxIdDef d; d.elem = L; d.line = line; M.ids[*id] = d; }
            if (const std::string* g = A("GUIDRef")) M.guidCount[*g]++;
        }
        if (const std::string* r = A("localRef")) {
            OcxRef ref; ref.localRef = *r; ref.line = line; std::string t = As("refType"); size_t p = t.find(':'); ref.refType = p == std::string::npos ? t : t.substr(p + 1);
            int o = CurObj(), pn = CurPanel();
            ref.owner = o >= 0 ? M.objs[o].name : pn >= 0 ? M.panels[pn].name : L;
            M.refs.push_back(ref);
        }

        Kind k;
        if (L == "Header") { for (size_t i = 0; i < X.Attrs().size(); i++) M.header[X.Attrs()[i].local] = X.Attrs()[i].value; }
        else if (L == "Vessel" && M.vesselName.empty()) M.vesselName = As("name");
        else if (L == "DistanceTolerance") { double v; if (Len(v, L)) M.distTol = v; }
        else if (L == "AngleTolerance") { if (const std::string* nv = A("numericvalue")) M.angleTol = ToDouble(*nv); }
        else if (Parent(0) == "PrincipalParticulars") {
            if (const std::string* nv = A("numericvalue")) {
                std::string u = As("unit"); double v = ToDouble(*nv), fct;
                if (LengthToMm(u, fct)) v *= fct;
                M.particulars[L] = v; M.particularUnits[L] = u;
            }
        }
        else if (L == "RefPlane") {
            const std::string& p = Parent(0); OcxRefPlane r; r.id = As("id"); r.name = As("name"); r.pos = 0;
            r.axis = p == "XRefPlanes" ? 'X' : p == "YRefPlanes" ? 'Y' : p == "ZRefPlanes" ? 'Z' : '?';
            M.refPlanes.push_back(r);
        }
        else if (L == "ReferenceLocation" && Parent(0) == "RefPlane" && !M.refPlanes.empty()) { double v; if (Len(v, L)) M.refPlanes.back().pos = v; }
        else if (L == "Material" && A("id")) { OcxMaterial m; m.id = As("id"); m.name = As("name"); m.grade = As("grade"); m.line = line; M.materials.push_back(m); }
        else if (L == "BarSection") { OcxSection s; s.id = As("id"); s.name = As("name"); s.line = line; M.sections.push_back(s); f.sec = (int)M.sections.size() - 1; }
        else if (L == "Hole2D") { OcxHoleDef h; h.id = As("id"); h.name = As("name"); h.line = line; M.holes.push_back(h); f.hole = (int)M.holes.size() - 1; }
        else if (L == "Panel") {
            OcxPanel p; p.id = As("id"); p.name = As("name"); p.guid = As("GUIDRef"); p.func = As("functionType"); p.tight = As("tightness"); p.line = line;
            M.panels.push_back(p); f.panel = (int)M.panels.size() - 1; f.obj = -1;
        }
        else if (IsObjElem(L, k)) {
            OcxObj o; o.kind = k; o.panel = CurPanel(); o.id = As("id"); o.name = As("name"); o.guid = As("GUIDRef"); o.func = As("functionType"); o.line = line;
            M.objs.push_back(o); int idx = (int)M.objs.size() - 1; f.obj = idx;
            if (o.panel >= 0) M.panels[o.panel].objs.push_back(idx);
        }
        else if (f.sec >= 0 && Parent(0) == "BarSection") M.sections[f.sec].type = L;       // first child = section type (FlatBar, LBar ...)
        else if (f.hole >= 0 && Parent(0) == "Hole2D") M.holes[f.hole].type = L;            // RectangularHole, ParametricCircle ...
        // numeric dimensions inside a section / hole definition
        if (f.sec >= 0 && L != "BarSection" && A("numericvalue")) { double v; if (Len(v, L)) M.sections[f.sec].dims[L] = v; }
        if (f.hole >= 0 && L != "Hole2D" && A("numericvalue")) { double v; if (Len(v, L)) M.holes[f.hole].dims[L] = v; }
        if (f.hole >= 0 && (L == "StartPoint" || L == "EndPoint")) {                         // v04: Contour hole outline (local 2D)
            Vec3 p; std::vector<Vec3>& q = M.holes[f.hole].pts;
            if (Coords(p, L) && (q.empty() || std::abs(q.back().x - p.x) + std::abs(q.back().y - p.y) > 1e-6)) q.push_back(p);
        }

        // panel-level data
        if (f.panel >= 0 && f.obj < 0 && L != "Panel") {
            OcxPanel& P = M.panels[f.panel];
            if (L == "SurfaceRef" && Parent(0) == "UnboundedGeometry" && Parent(1) == "Panel") P.surfaceRef = As("localRef");
            if (Parent(0) == "LimitedBy" && Parent(1) == "Panel") P.limitedBy++;
        }
        // object-level data
        int oi = f.obj;
        if (oi >= 0 && !IsObjElem(L, k)) {
            OcxObj& o = M.objs[oi]; const std::string& par = Parent(0);
            bool direct = st.size() >= 1 && st.back().obj == oi && IsObjElem(st.back().local, k);   // parent is the object element
            if (direct && (L == "OuterContour" || L == "TraceLine")) { curveOwner = oi; curveDepth = st.size() + 1; }
            else if (direct && L == "InnerContour") o.innerContours++;
            else if (curveOwner == oi && st.size() + 1 > curveDepth) {
                if (IsCurvePrim(L)) o.curves++;
                else if (L == "ControlPoint" || L == "StartPoint" || L == "EndPoint" || L == "IntermediatePoint") {
                    Vec3 p; if (Coords(p, L)) { if (o.pts.empty() || std::abs(o.pts.back().x - p.x) + std::abs(o.pts.back().y - p.y) + std::abs(o.pts.back().z - p.z) > 1e-6) o.pts.push_back(p); }
                }
            }
            else if (L == "NetArea") { const std::string* nv = A("numericvalue"); double fc; AreaToM2(As("unit"), fc); if (nv) o.netArea = ToDouble(*nv) * fc; }
            else if (L == "DryWeight") { const std::string* nv = A("numericvalue"); double fc; MassToKg(As("unit"), fc); if (nv) o.weight = ToDouble(*nv) * fc; }
            else if (L == "CenterOfGravity") { o.hasCog = Coords(o.cog, L); }
            else if (L == "PlateMaterial") o.matRef = As("localRef");
            else if (L == "Thickness" && par == "PlateMaterial") { double v; if (Len(v, L)) o.thk = v; }
            else if (L == "MaterialRef" && direct) o.matRef = As("localRef");
            else if (L == "SectionRef" && direct) o.secRef = As("localRef");
            else if (L == "HoleRef" && direct) o.holeRef = As("localRef");
            else if (L == "WebDirection" && par == "Inclination") o.hasWeb = Dir(o.web);
            else if (L == "FlangeDirection" && par == "Inclination") o.hasFlange = Dir(o.flange);
            else if (o.kind == kHole && par == "Transformation") {
                if (L == "Origin") o.hasTransform = Coords(o.origin, L);
                else if (L == "PrimaryAxis") Dir(o.u); else if (L == "SecondaryAxis") Dir(o.v);
            }
            else if (L == "Normal" && par == "Plane3D" && Parent(1) == "UnboundedGeometry") o.hasNormal = Dir(o.normal);
        }
        st.push_back(f);
        return true;
    }
    void End()
    {
        if (curveOwner >= 0 && st.size() == curveDepth) curveOwner = -1;
        if (!st.empty()) st.pop_back();
    }
    void Text()
    {
        if (st.size() >= 2 && st.back().local == "Description" && Parent(1) == "Panel" && st.back().panel >= 0)
            M.panels[st.back().panel].desc += Trim(X.Text());
    }
};
}

bool ReadOcx(std::istream& is, OcxModel& M)
{
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    XmlPullReader X(is); Reader R(M, X); bool ok = true;
    for (;;) {
        XmlEvent e = X.Next();
        if (e == XmlEvent::Start) { if (!R.Start()) { M.parseError = R.err; ok = false; break; } }
        else if (e == XmlEvent::End) R.End();
        else if (e == XmlEvent::Text) R.Text();
        else if (e == XmlEvent::Eof) break;
        else { M.parseError = X.Error(); ok = false; break; }
    }
    M.bytes = X.BytesRead();
    M.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return ok;
}

bool ReadOcxFile(const std::string& path, OcxModel& M)
{
    M.path = path;
    std::ifstream f(path.c_str(), std::ios::binary);
    if (!f) { M.parseError = "파일을 열 수 없습니다: " + path; return false; }
    return ReadOcx(f, M);
}

} }
