// HWOSectionRules.cpp — v01
// Shape rules = the same geometry as the v01 demo (OUTPUT/DEMO/HWO_Profile_Section_Catalog_SFD_SDD_Demo_v01_CATIA-UI.html),
// extended with sketch constraints and Section keys.
#include "HWOSectionRules.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace hwo {

const char* LevelName(PlanLevel l)
{ return l == PL_Full ? "Full" : (l == PL_Partial ? "Partial" : "GeometryOnly"); }

static const char* KEYS[26] = {   // "Naming Section Edges", List of Section Keys  [C]
  "UnknownFace", "Start", "End", "MoldedFlange1", "Flange1Toe+", "Flange1Toe-", "Flange1ToeInner+", "Flange1ToeInner-",
  "Flange1Inner+", "Flange1Inner-", "WebFlange1Root+", "WebFlange1Root-", "WebInner+", "WebInner-", "WebFlange2Root+",
  "WebFlange2Root-", "Flange2Inner+", "Flange2Inner-", "Flange2Toe+", "Flange2Toe-", "Flange2ToeInner+", "Flange2ToeInner-",
  "MoldedFlange2", "Outer", "Inner", "WebInner" };

int SectionRules::KeyNo(const std::string& k)
{
    for (int i = 25; i >= 0; --i) if (k == KEYS[i]) return i;   // "WebInner" -> 25 (not 12/13)
    return 0;
}

const std::vector<ShapeInfo>& SectionRules::Shapes()
{
    static std::vector<ShapeInfo> v;
    if (v.empty()) {
        ShapeInfo s[] = {
          {"FB","Flat Bar","RectangularBar",PL_Full}, {"BP","Bulb Bar","Bulb",PL_GeometryOnly}, {"JB","Jumbo Bulb Bar","Bulb",PL_GeometryOnly},
          {"EA","Angle (Equal thk.)","Angle",PL_Full}, {"UA","Angle (Unequal thk.)","Angle",PL_Full},
          {"L2","Built-up L2","Angle",PL_Full}, {"L3","Built-up L3","Angle",PL_Full},
          {"TR","Rolled T-bar","Tee",PL_Full}, {"TW","Welded T-bar","Tee",PL_Full}, {"ZB","Z-bar","Zee",PL_Full},
          {"RB","Round Bar","RoundBar",PL_Full}, {"HRB","Half Round Bar","HalfRound",PL_GeometryOnly}, {"HOB","Half Oval Bar","HalfOval",PL_GeometryOnly},
          {"SQ","Square Bar","RectangularBar",PL_Full}, {"HEX","Hexagon Bar","Hexagon",PL_Partial}, {"OCT","Octagon Bar","Octagon",PL_Partial},
          {"STP","Steel Pipe","Pipe",PL_Full}, {"RTU","Rectangular Tube","RectangularHollow",PL_Full} };
        v.assign(s, s + sizeof(s) / sizeof(s[0]));
    }
    return v;
}

const ShapeInfo* SectionRules::Find(const std::string& c)
{
    for (const ShapeInfo& s : Shapes()) if (c == s.code) return &s;
    return 0;
}

// ---------------------------------------------------------------------------
namespace {
struct Ctx {
    SectionPlan& p;
    explicit Ctx(SectionPlan& pl) : p(pl) {}
    // closed polygon: one line per edge, key per edge; H/V + coincident constraints added automatically
    int Poly(const std::vector<P2>& pts, const std::vector<const char*>& keys) {
        int first = (int)p.segs.size(), n = (int)pts.size();
        for (int i = 0; i < n; ++i) {
            SegDef s; s.kind = SK_Line; s.a = pts[i]; s.b = pts[(i + 1) % n]; s.c = P2{0, 0}; s.r = 0;
            s.key = keys[i]; s.keyNo = SectionRules::KeyNo(s.key);
            p.segs.push_back(s);
            int k = first + i;
            if (std::fabs(s.a.y - s.b.y) < 1e-9) p.csts.push_back(CstDef{CK_Horizontal, k, -1, -1, -1, "", 0});
            else if (std::fabs(s.a.x - s.b.x) < 1e-9) p.csts.push_back(CstDef{CK_Vertical, k, -1, -1, -1, "", 0});
        }
        for (int i = 0; i < n; ++i)
            p.csts.push_back(CstDef{CK_Coincident, first + i, 1, first + (i + 1) % n, 0, "", 0});
        return first;
    }
    int Circle(P2 c, double r, const char* key) {
        SegDef s; s.kind = SK_Circle; s.a = s.b = P2{0, 0}; s.c = c; s.r = r; s.key = key; s.keyNo = SectionRules::KeyNo(key);
        p.segs.push_back(s); return (int)p.segs.size() - 1;
    }
    void Dist(int s1, int s2, const std::string& parm, double v) { p.csts.push_back(CstDef{CK_Distance, s1, -1, s2, -1, parm, v}); }
    void Rad(int s1, const std::string& parm, double v)          { p.csts.push_back(CstDef{CK_Radius, s1, -1, -1, -1, parm, v}); }
    void Helper(const std::string& n, double v, const std::string& expr, std::vector<std::string> in) {
        p.parms.push_back(ParmDef{n, PK_Length, v, "", true});
        p.formulas.push_back(FormulaDef{n, expr, in});
    }
};
double G(const std::map<std::string, double>& r, const char* k, bool& ok)
{ std::map<std::string, double>::const_iterator it = r.find(k); if (it == r.end()) { ok = false; return 0; } return it->second; }
}

bool SectionRules::BuildPlan(const std::string& shape, const std::map<std::string, double>& row,
                             const std::map<std::string, std::string>& text, SectionPlan& P, std::string& err)
{
    const ShapeInfo* si = Find(shape);
    if (!si) { err = "Unknown shape '" + shape + "'"; return false; }
    P = SectionPlan(); P.shape = si->code; P.title = si->title; P.profileType = si->profileType; P.level = si->level;
    std::map<std::string, std::string>::const_iterator t = text.find("Section size");
    if (t != text.end()) P.rowName = t->second;
    else { std::map<std::string, double>::const_iterator n = row.find("Section size"); if (n != row.end()) { char b[40]; std::snprintf(b, sizeof b, "%g", n->second); P.rowName = b; } }

    // parameters = numeric DT columns (except Section size) + strings  ------------------------
    const char* LEN[] = {"D", "Bf", "Tw", "Tf", "C", "vxm", "WallThickness"};
    for (const char* k : LEN) { std::map<std::string, double>::const_iterator it = row.find(k); if (it != row.end()) P.parms.push_back(ParmDef{k, PK_Length, it->second, "", false}); }
    { std::map<std::string, double>::const_iterator it = row.find("A"); if (it != row.end()) P.parms.push_back(ParmDef{"A", PK_Area, it->second, "", false}); }
    t = text.find("CatalogName"); P.parms.push_back(ParmDef{"CatalogName", PK_String, 0, t != text.end() ? t->second : "HWO", false});
    t = text.find("ProfileType"); P.parms.push_back(ParmDef{"ProfileType", PK_String, 0, t != text.end() ? t->second : si->profileType, false});

    bool ok = true; Ctx c(P); const std::string s = shape;
    if (s == "FB") {
        double D = G(row, "D", ok), w = G(row, "Tw", ok); if (!ok) goto missing;
        int e = c.Poly({{0,0},{w,0},{w,D},{0,D}}, {"MoldedFlange1","WebInner-","MoldedFlange2","WebInner+"});
        c.Dist(e+0, e+2, "D", D); c.Dist(e+3, e+1, "Tw", w);
    } else if (s == "EA" || s == "UA" || s == "L3") {
        double D = G(row,"D",ok), B = G(row,"Bf",ok), w = G(row,"Tw",ok), f = G(row,"Tf",ok); if (!ok) goto missing;
        int e = c.Poly({{0,0},{w,0},{w,D-f},{B,D-f},{B,D},{0,D}},
                       {"MoldedFlange1","WebInner-","Flange2Inner-","Flange2Toe-","MoldedFlange2","WebInner+"});
        c.Dist(e+0,e+4,"D",D); c.Dist(e+5,e+1,"Tw",w); c.Dist(e+5,e+3,"Bf",B); c.Dist(e+4,e+2,"Tf",f);
        if (s == "L3") P.warnings.push_back("L3: C column is not used in the sketch (web at the flange end); confirm the meaning of C");
    } else if (s == "L2" || s == "TR" || s == "TW") {
        double D = G(row,"D",ok), B = G(row,"Bf",ok), w = G(row,"Tw",ok), f = G(row,"Tf",ok); if (!ok) goto missing;
        double l, r; std::string overParm; double over;
        if (s == "L2") { double C = G(row,"C",ok); if (!ok) goto missing; l = -C; r = B - C; overParm = "C"; over = C; }
        else { l = w/2 - B/2; r = w/2 + B/2; overParm = "HWO_Overhang"; over = (B - w) / 2;
               c.Helper("HWO_Overhang", over, "(Bf - Tw) / 2", {"Bf", "Tw"}); }
        int e = c.Poly({{0,0},{w,0},{w,D-f},{r,D-f},{r,D},{l,D},{l,D-f},{0,D-f}},
                       {"MoldedFlange1","WebInner-","Flange2Inner-","Flange2Toe-","MoldedFlange2","Flange2Toe+","Flange2Inner+","WebInner+"});
        c.Dist(e+0,e+4,"D",D); c.Dist(e+7,e+1,"Tw",w); c.Dist(e+4,e+2,"Tf",f); c.Dist(e+4,e+6,"Tf",f);
        c.Dist(e+5,e+3,"Bf",B); c.Dist(e+5,e+7,overParm,over);
        if (s != "L2") P.warnings.push_back("D is taken as the overall height (flange included)  [E] confirm");
    } else if (s == "ZB") {
        double D = G(row,"D",ok), B = G(row,"Bf",ok), w = G(row,"Tw",ok), f = G(row,"Tf",ok); if (!ok) goto missing;
        int e = c.Poly({{-(B-w),0},{w,0},{w,D-f},{B,D-f},{B,D},{0,D},{0,f},{-(B-w),f}},
                       {"MoldedFlange1","WebInner-","Flange2Inner-","Flange2Toe-","MoldedFlange2","WebInner+","Flange1Inner+","Flange1Toe+"});
        c.Dist(e+0,e+4,"D",D); c.Dist(e+5,e+1,"Tw",w); c.Dist(e+4,e+2,"Tf",f); c.Dist(e+0,e+6,"Tf",f);
        c.Dist(e+5,e+3,"Bf",B); c.Dist(e+7,e+1,"Bf",B);
    } else if (s == "SQ") {
        double D = G(row,"D",ok), B = G(row,"Bf",ok); if (!ok) goto missing;
        int e = c.Poly({{0,0},{B,0},{B,D},{0,D}}, {"MoldedFlange1","Outer","Outer","Outer"});
        c.Dist(e+0,e+2,"D",D); c.Dist(e+3,e+1,"Bf",B);
    } else if (s == "RTU") {
        double D = G(row,"D",ok), B = G(row,"Bf",ok), t2 = G(row,"WallThickness",ok); if (!ok) goto missing;
        int e = c.Poly({{0,0},{B,0},{B,D},{0,D}}, {"MoldedFlange1","Outer","Outer","Outer"});
        int i = c.Poly({{t2,t2},{B-t2,t2},{B-t2,D-t2},{t2,D-t2}}, {"Inner","Inner","Inner","Inner"});
        c.Dist(e+0,e+2,"D",D); c.Dist(e+3,e+1,"Bf",B);
        for (int k = 0; k < 4; ++k) c.Dist(e+k, i+k, "WallThickness", t2);
        P.warnings.push_back("RTU: a/b direction (D = a, Bf = b) to be confirmed (1.1 OI-06)");
    } else if (s == "RB") {
        double r = G(row,"vxm",ok); if (!ok) goto missing;
        int e = c.Circle({r, r}, r, "Outer"); c.Rad(e, "vxm", r);
    } else if (s == "STP") {
        double r = G(row,"vxm",ok), t2 = G(row,"WallThickness",ok); if (!ok) goto missing;
        int o = c.Circle({r, r}, r, "Outer"), i = c.Circle({r, r}, r - t2, "Inner");
        c.Rad(o, "vxm", r);
        c.Helper("HWO_InnerR", r - t2, "vxm - WallThickness", {"vxm", "WallThickness"});
        c.Rad(i, "HWO_InnerR", r - t2);
        P.csts.push_back(CstDef{CK_Concentric, o, -1, i, -1, "", 0});
    } else if (s == "HEX" || s == "OCT") {
        double D = G(row,"D",ok); if (!ok) goto missing;
        int n = s == "HEX" ? 6 : 8; std::vector<P2> pts; std::vector<const char*> keys;
        double R = D / 2 / std::cos(M_PI / n), minx = 1e30;
        for (int k = 0; k < n; ++k) { double a = -M_PI / 2 - M_PI / n + k * 2 * M_PI / n; pts.push_back(P2{R * std::cos(a), D / 2 + R * std::sin(a)}); minx = std::min(minx, pts.back().x); keys.push_back(k == 0 ? "MoldedFlange1" : "Outer"); }
        for (P2& q : pts) q.x -= minx;
        int e = c.Poly(pts, keys);
        c.Dist(e + 0, e + n / 2, "D", D);
        P.warnings.push_back("Partial: only D (across flats) is driven; regular polygon equal-length / angle constraints to add by hand");
    } else if (s == "BP" || s == "JB") {
        double D = G(row,"D",ok), w = G(row,"Tw",ok); if (!ok) goto missing;
        double hh = std::max(0.17 * D, 10.0), hw = w + std::max(0.09 * D, 5.0);
        c.Poly({{0,0},{w,0},{w,D-hh},{w+(hw-w)*0.55,D-hh*0.72},{hw,D-hh*0.35},{hw-0.6,D-hh*0.08},{hw-3,D},{0,D}},
               {"MoldedFlange1","WebInner-","Outer","Outer","Outer","Outer","MoldedFlange2","WebInner+"});
        P.csts.clear();   // geometry only
        P.warnings.push_back("GeometryOnly: bulb head dimensions are not in AM (a x s) -> approximate polyline, no driving dimensions. Sketch the bulb by hand from the HP standard");
    } else if (s == "HRB" || s == "HOB") {
        double B = G(row,"Bf",ok), D = G(row,"D",ok); if (!ok) goto missing;
        std::vector<P2> q; q.push_back(P2{0,0}); q.push_back(P2{B,0});
        for (int k = 1; k < 12; ++k) { double a = k * M_PI / 12; q.push_back(P2{B/2 + B/2*std::cos(a), D*std::sin(a)}); }
        std::vector<const char*> kk(q.size(), "Outer"); kk[0] = "MoldedFlange1";
        c.Poly(q, kk); P.csts.clear();
        P.warnings.push_back("GeometryOnly: half round / half oval approximated by 12 lines; replace by an arc / half ellipse by hand");
    }
    return true;
missing:
    err = "Design Table row lacks a column required by shape " + shape;
    return false;
}

} // namespace hwo
