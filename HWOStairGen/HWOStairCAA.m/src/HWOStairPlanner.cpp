// =====================================================================
// HWOStairPlanner.cpp  —  v01
//   Parameters (H, W, theta, rise rule, options) -> members + plates.
//   Local stair frame:  s = horizontal distance from topRef in the descent
//   direction, y = across (0 = left stringer web plane, W = right), z = global Z.
//   global = topRef + s * eS + y * eY + (z - topRef.z) * eZ
//   Default dimensions reproduce AVEVA 152UM-FTIL301-P-11A
//   (see test/stair_parity.py : deviations listed in test/results/).
// =====================================================================
#include "HWOStairPlanner.h"
#include "HWOIStairBuilder.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <fstream>

namespace hwo { namespace stair {

static const double PI = 3.14159265358979323846;

StairParams::StairParams()
  : tag("152UM-FTIL301"), heightMm(4319.0), widthMm(600.0), angleDeg(55.0), maxRiseMm(230.0),
    riseMode(RiseEqual), fixedRiseMm(229.42), topRef(-33790.0, 6010.0, 13922.956), heading(HeadingMinusX),
    withHandrail(true), withEnds(true), withSupport(true), withTreadLips(true),
    landingDropMm(112.5), topExtMm(80.0), bottomEndRiseMm(179.413), footLenMm(140.0), footBackMm(125.0),
    treadDepthMm(180.0), treadNosingMm(30.0), treadThkMm(2.3), lipMm(30.0),
    railOffsetYMm(25.0), railVertMm(784.551), postSpacingMm(800.0), postFirstMm(798.954), postMinTopMm(200.0),
    railLegOffsetMm(13.6), railKinkAboveMm(3.744), railTopSMm(-40.0), railTopRiseMm(1169.209),
    supportRatio(0.654251), supportPerpMm(-206.899), supportReachMm(720.0), bracketAtMm(112.0), bracketGapMm(16.0),
    clipThkMm(6.0), bracketThkMm(8.0), webThkMm(3.2),
    secStringer("SCC125X50X3.2X20"), secRail("ERW-SPP-20A"), secSupport("SEA75X6"), material("SS400")
{}

// ---------------------------------------------------------------------
namespace {
struct Frame {
    Vec3 o, eS, eY;
    Vec3 G(double s, double y, double z) const { return Vec3(o.x + s * eS.x + y * eY.x, o.y + s * eS.y + y * eY.y, z); }
    Vec3 Dir(double ds, double dy, double dz) const { return Vec3(ds * eS.x + dy * eY.x, ds * eS.y + dy * eY.y, dz); }
};
Frame MakeFrame(const StairParams& p) {
    Frame f; f.o = p.topRef;
    switch (p.heading) {                     // eS x eY = -Z for every heading (same handedness as the original)
    case HeadingPlusX:  f.eS = Vec3(1, 0, 0);  f.eY = Vec3(0, -1, 0); break;
    case HeadingMinusY: f.eS = Vec3(0, -1, 0); f.eY = Vec3(-1, 0, 0); break;
    case HeadingPlusY:  f.eS = Vec3(0, 1, 0);  f.eY = Vec3(1, 0, 0);  break;
    default:            f.eS = Vec3(-1, 0, 0); f.eY = Vec3(0, 1, 0);  break;
    }
    return f;
}
std::string Num2(int i) { char b[16]; std::snprintf(b, sizeof b, "%02d", i); return b; }
std::string Fmt(const char* f, double a, double b = 0, double c = 0) { char buf[256]; std::snprintf(buf, sizeof buf, f, a, b, c); return buf; }
}

// ---------------------------------------------------------------------
StairPlan StairPlanner::Plan(const StairParams& p)
{
    StairPlan plan; plan.params = p;
    std::vector<std::string>& E = plan.errors; std::vector<std::string>& W = plan.warnings;

    // ---- validation (hard limits) ----------------------------------------
    if (p.tag.empty()) E.push_back("Tag is empty");
    for (size_t i = 0; i < p.tag.size(); i++) { char c = p.tag[i]; if (!(isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.')) { E.push_back("Tag: only letters, digits, - _ . allowed"); break; } }
    if (!(p.heightMm >= 500 && p.heightMm <= 12000)) E.push_back(Fmt("Height %.1f mm out of range 500 .. 12000", p.heightMm));
    if (!(p.widthMm >= 300 && p.widthMm <= 1500))   E.push_back(Fmt("Width %.1f mm out of range 300 .. 1500", p.widthMm));
    if (!(p.angleDeg >= 30 && p.angleDeg <= 75))    E.push_back(Fmt("Angle %.1f deg out of range 30 .. 75", p.angleDeg));
    if (p.riseMode == RiseEqual && !(p.maxRiseMm >= 120 && p.maxRiseMm <= 350)) E.push_back(Fmt("Max rise %.1f mm out of range 120 .. 350", p.maxRiseMm));
    if (p.riseMode == RiseFixedTop && !(p.fixedRiseMm >= 120 && p.fixedRiseMm <= 350)) E.push_back(Fmt("Fixed rise %.1f mm out of range 120 .. 350", p.fixedRiseMm));
    if (p.heading < 0 || p.heading > 3) E.push_back("Heading must be 0..3");
    if (!E.empty()) return plan;

    const double th = p.angleDeg * PI / 180.0, sn = std::sin(th), cs = std::cos(th), tn = std::tan(th);
    const Frame F = MakeFrame(p);
    StairDerived& d = plan.d;
    d.zTop = p.topRef.z; d.zLanding = d.zTop - p.landingDropMm; d.zFloor = d.zLanding - p.heightMm;
    const double zB = d.zFloor + p.bottomEndRiseMm;
    if (zB >= d.zTop - 50) { E.push_back("Height too small for the stringer end detail (bottomEndRise / landingDrop)"); return plan; }
    d.run = (d.zTop - zB) / tn; d.length = (d.zTop - zB) / sn;
    const double sB = d.run;
    auto sLine = [&](double z) { return (d.zTop - z) / tn; };
    auto zLine = [&](double s) { return d.zTop - s * tn; };

    // ---- tread spacing -------------------------------------------------
    std::vector<double> zt;                             // tread surfaces, top -> bottom
    if (p.riseMode == RiseFixedTop) {
        for (int k = 1; ; k++) { double z = d.zLanding - k * p.fixedRiseMm; if (z - d.zFloor < 0.5 * p.fixedRiseMm) break; zt.push_back(z); }
        d.risers = (int)zt.size() + 1; d.rise = p.fixedRiseMm;
        double last = (zt.empty() ? d.zLanding : zt.back()) - d.zFloor;
        if (std::fabs(last - p.fixedRiseMm) > 1.0) W.push_back(Fmt("Fixed rise: bottom step %.1f mm (others %.1f mm)", last, p.fixedRiseMm));
    } else {
        d.risers = (int)std::ceil(p.heightMm / p.maxRiseMm - 1e-9); if (d.risers < 2) d.risers = 2;
        d.rise = p.heightMm / d.risers;
        for (int k = 1; k < d.risers; k++) zt.push_back(d.zLanding - k * d.rise);
    }
    d.treads = (int)zt.size();
    d.going = d.rise / tn;

    // ---- soft checks (ship stair practice; HWO rule to be confirmed) ------
    if (p.angleDeg < 45 || p.angleDeg > 65) W.push_back(Fmt("Angle %.1f deg: inclined ladders are usually 45 .. 65 deg", p.angleDeg));
    if (d.going > p.treadDepthMm) W.push_back(Fmt("Going %.1f mm > tread depth %.1f mm: gap between treads seen from above", d.going, p.treadDepthMm));
    if (p.treadDepthMm - d.going > 60) W.push_back(Fmt("Tread overlap %.1f mm (> 60 mm)", p.treadDepthMm - d.going));
    {   // headroom along the slope between a tread nosing and the next tread underside is not checked (needs deck geometry)
        double clear = d.rise - p.lipMm - 2 * p.treadThkMm;
        if (clear < 100) W.push_back(Fmt("Clear height between treads %.1f mm (< 100 mm)", clear));
    }

    const std::string& T = p.tag;
    auto M = [&](const std::string& id, const char* role, const std::string& sec, const char* anchor, double beta, Vec3 a, Vec3 b) {
        MemberSpec m; m.id = T + "_" + id; m.role = role; m.section = sec; m.anchor = anchor; m.betaDeg = beta; m.p1 = a; m.p2 = b;
        plan.members.push_back(m);
    };
    auto P = [&](const std::string& id, const char* role, double thk, const std::vector<Vec3>& poly, Vec3 thr) {
        PlateSpec q; q.id = T + "_" + id; q.role = role; q.thkMm = thk; q.poly = poly; q.throwDir = thr;
        plan.plates.push_back(q);
    };
    const double Wd = p.widthMm;
    const Vec3 down(0, 0, -1), up(0, 0, 1);

    // ---- stringers (AVEVA: left BANG 0 LTOC, right BANG 180 LBOC) ---------
    M("STR_L", "STRINGER", p.secStringer, "catStrTopLeft",  0.0,   F.G(0, 0, d.zTop),  F.G(sB, 0, zB));
    M("STR_R", "STRINGER", p.secStringer, "catStrTopRight", 180.0, F.G(0, Wd, d.zTop), F.G(sB, Wd, zB));
    if (p.withEnds) {
        M("TOP_L", "TOP_EXT", p.secStringer, "catStrTopLeft",  0.0,   F.G(-p.topExtMm, 0, d.zTop),  F.G(0, 0, d.zTop));
        M("TOP_R", "TOP_EXT", p.secStringer, "catStrTopRight", 180.0, F.G(-p.topExtMm, Wd, d.zTop), F.G(0, Wd, d.zTop));
        double sf = sB - p.footBackMm;
        M("FOOT_L", "FOOT", p.secStringer, "catStrBottomLeft", -90.0, F.G(sf, 0, d.zFloor + p.footLenMm),  F.G(sf, 0, d.zFloor));
        M("FOOT_R", "FOOT", p.secStringer, "catStrTopLeft",     90.0, F.G(sf, Wd, d.zFloor + p.footLenMm), F.G(sf, Wd, d.zFloor));
    }

    // ---- treads, lips, landing --------------------------------------------
    auto rect = [&](double s0, double s1, double y0, double y1, double z) {   // horizontal, CCW seen from +Z in the local frame
        std::vector<Vec3> r; r.push_back(F.G(s0, y0, z)); r.push_back(F.G(s1, y0, z)); r.push_back(F.G(s1, y1, z)); r.push_back(F.G(s0, y1, z)); return r; };
    auto vrectS = [&](double s, double y0, double y1, double z0, double z1) { // vertical, normal along eS
        std::vector<Vec3> r; r.push_back(F.G(s, y0, z0)); r.push_back(F.G(s, y1, z0)); r.push_back(F.G(s, y1, z1)); r.push_back(F.G(s, y0, z1)); return r; };
    auto vrectY = [&](double y, double s0, double s1, double z0, double z1) { // vertical, normal along eY
        std::vector<Vec3> r; r.push_back(F.G(s0, y, z0)); r.push_back(F.G(s1, y, z0)); r.push_back(F.G(s1, y, z1)); r.push_back(F.G(s0, y, z1)); return r; };
    const double back = p.treadDepthMm - p.treadNosingMm;
    for (size_t k = 0; k < zt.size(); k++) {
        double z = zt[k], sl = sLine(z), sFront = sl + p.treadNosingMm, sBack = sl - back;
        std::string n = Num2((int)k + 1);
        P("TRD_" + n, "TREAD", p.treadThkMm, rect(sBack, sFront, 0, Wd, z), down);
        if (p.withTreadLips) {
            P("LIPF_" + n, "LIP", p.treadThkMm, vrectS(sFront, 0, Wd, z - p.treadThkMm - p.lipMm, z - p.treadThkMm), F.Dir(-1, 0, 0));
            P("LIPB_" + n, "LIP", p.treadThkMm, vrectS(sBack,  0, Wd, z - p.treadThkMm - p.lipMm, z - p.treadThkMm), F.Dir(1, 0, 0));
        }
    }
    P("LANDING", "LANDING", p.treadThkMm, rect(-p.topExtMm, sLine(d.zLanding) + p.treadNosingMm, 0, Wd, d.zLanding), down);
    if (p.withEnds) {   // end clip plates on the outer face of each stringer web
        double yl = -p.webThkMm, yr = Wd + p.webThkMm, sf = sB - p.footBackMm;
        P("CLIPT_L", "CLIP", p.clipThkMm, vrectY(yl, -95.0, 5.0, d.zLanding, d.zLanding + 65.0), F.Dir(0, -1, 0));
        P("CLIPT_R", "CLIP", p.clipThkMm, vrectY(yr, -95.0, 5.0, d.zLanding, d.zLanding + 65.0), F.Dir(0, 1, 0));
        P("CLIPB_L", "CLIP", p.clipThkMm, vrectY(yl, sf + 30.0, sf + 95.0, d.zFloor - 32.66, d.zFloor + 70.0), F.Dir(0, -1, 0));
        P("CLIPB_R", "CLIP", p.clipThkMm, vrectY(yr, sf + 30.0, sf + 95.0, d.zFloor - 32.66, d.zFloor + 70.0), F.Dir(0, 1, 0));
    }

    // ---- handrails (both sides) --------------------------------------------
    if (p.withHandrail) {
        const double perp = p.railVertMm * cs;                       // post length (normal to the stringer line)
        std::vector<double> dPost;
        for (double dd = d.length - p.postFirstMm; dd >= p.postMinTopMm; dd -= p.postSpacingMm) dPost.push_back(dd);
        d.posts = (int)dPost.size();
        const double sLeg = sB + p.railLegOffsetMm;
        const double zLeg0 = d.zFloor + p.footLenMm;
        const double sKink = (p.railVertMm - p.railKinkAboveMm) / tn;
        if (sKink <= p.railTopSMm + 50) W.push_back("Top rail: kink point is beyond the top end (check railTopS / railVert)");
        if (sLeg <= sKink) W.push_back("Top rail: bottom leg above the kink (stair too short for the rail detail)");
        for (int side = 0; side < 2; side++) {
            const double yr = side == 0 ? -p.railOffsetYMm : Wd + p.railOffsetYMm;
            const std::string S = side == 0 ? "L" : "R";
            Vec3 a = F.G(sLeg, yr, zLeg0), b = F.G(sLeg, yr, zLine(sLeg) + p.railVertMm),
                 c = F.G(sKink, yr, d.zTop + p.railKinkAboveMm), e = F.G(p.railTopSMm, yr, d.zTop + p.railTopRiseMm),
                 f = F.G(p.railTopSMm, yr, d.zTop);
            M("RAIL_" + S + "1", "RAIL_TOP", p.secRail, "catStrGravity", 0.0, a, b);
            M("RAIL_" + S + "2", "RAIL_TOP", p.secRail, "catStrGravity", 0.0, b, c);
            M("RAIL_" + S + "3", "RAIL_TOP", p.secRail, "catStrGravity", 0.0, c, e);
            M("RAIL_" + S + "4", "RAIL_TOP", p.secRail, "catStrGravity", 0.0, e, f);
            M("RAILM_" + S, "RAIL_MID", p.secRail, "catStrGravity", 0.0,
              F.G(sLeg, yr, zLine(sLeg) + p.railVertMm / 2), F.G(p.railTopSMm, yr, zLine(p.railTopSMm) + p.railVertMm / 2));
            for (size_t k = 0; k < dPost.size(); k++) {
                double s0 = dPost[k] * cs, z0 = d.zTop - dPost[k] * sn;
                M("POST_" + S + Num2((int)k + 1), "POST", p.secRail, "catStrGravity", 0.0,
                  F.G(s0 + perp * sn, yr, z0 + perp * cs), F.G(s0, yr, z0));
            }
        }
    }

    // ---- middle support ------------------------------------------------------
    if (p.withSupport) {
        double ds = p.supportRatio * d.length;
        double ss = ds * cs + p.supportPerpMm * sn, zs = d.zTop - ds * sn + p.supportPerpMm * cs;
        double y1 = Wd + p.bracketAtMm, y2 = y1 + p.bracketGapMm, y3 = Wd + p.supportReachMm;
        if (y3 <= y2 + 50) W.push_back("Support reach too short for the bracket");
        double beta = p.angleDeg - 90.0;                              // AVEVA BANG -35 at 55 deg
        M("SUP_1", "SUPPORT", p.secSupport, "catStrTopLeft", beta, F.G(ss, 0, zs),  F.G(ss, y1, zs));
        M("SUP_2", "SUPPORT", p.secSupport, "catStrTopLeft", beta, F.G(ss, y2, zs), F.G(ss, y3, zs));
        // bracket triangle measured at 55 deg relative to the support point (s, z); rotated with the angle
        const double tri[3][2] = { { 76.077, -82.497 }, { 3.684, 20.891 }, { -99.704, -51.502 } };
        double r = (p.angleDeg - 55.0) * PI / 180.0, cr = std::cos(r), sr = std::sin(r);
        for (int b = 0; b < 2; b++) {
            double yb = b == 0 ? y1 : y2;
            std::vector<Vec3> poly;
            for (int i = 0; i < 3; i++) {   // rotation in the (s, z) plane: + angle steepens (s->z)
                double ls = tri[i][0] * cr + tri[i][1] * sr, lz = -tri[i][0] * sr + tri[i][1] * cr;
                poly.push_back(F.G(ss + ls, yb, zs + lz));
            }
            P(b == 0 ? "BRKT_1" : "BRKT_2", "BRACKET", p.bracketThkMm, poly, b == 0 ? F.Dir(0, 1, 0) : F.Dir(0, -1, 0));
        }
    }
    return plan;
}

// ---------------------------------------------------------------------
std::string StairPlanner::Summary(const StairPlan& pl)
{
    if (!pl.ok()) { std::string s = "NG: "; for (size_t i = 0; i < pl.errors.size(); i++) { if (i) s += " / "; s += pl.errors[i]; } return s; }
    char b[400];
    std::snprintf(b, sizeof b, "Risers %d x %.1f mm | going %.1f mm | treads %d | stringer %.0f mm (run %.0f) | posts %d/side | members %d, plates %d%s",
                  pl.d.risers, pl.d.rise, pl.d.going, pl.d.treads, pl.d.length, pl.d.run, pl.d.posts,
                  (int)pl.members.size(), (int)pl.plates.size(), pl.warnings.empty() ? "" : " | WARN");
    return b;
}

// ---------------------------------------------------------------------
std::string StairPlanner::ToSpecText(const StairParams& p)
{
    std::ostringstream o; o.precision(10);
    o << "TAG=" << p.tag << ";H=" << p.heightMm << ";W=" << p.widthMm << ";A=" << p.angleDeg << ";RMAX=" << p.maxRiseMm
      << ";RMODE=" << p.riseMode << ";RFIX=" << p.fixedRiseMm << ";X=" << p.topRef.x << ";Y=" << p.topRef.y << ";Z=" << p.topRef.z
      << ";HEAD=" << p.heading << ";RAIL=" << (p.withHandrail ? 1 : 0) << ";ENDS=" << (p.withEnds ? 1 : 0)
      << ";SUP=" << (p.withSupport ? 1 : 0) << ";LIPS=" << (p.withTreadLips ? 1 : 0);
    return o.str();
}

int StairPlanner::FromSpecText(const std::string& text, StairParams& p)
{
    int n = 0; std::stringstream ss(text); std::string kv;
    while (std::getline(ss, kv, ';')) {
        size_t e = kv.find('='); if (e == std::string::npos) continue;
        std::string k = kv.substr(0, e), v = kv.substr(e + 1); double x = std::atof(v.c_str());
        if (k == "TAG") p.tag = v; else if (k == "H") p.heightMm = x; else if (k == "W") p.widthMm = x; else if (k == "A") p.angleDeg = x;
        else if (k == "RMAX") p.maxRiseMm = x; else if (k == "RMODE") p.riseMode = (int)x; else if (k == "RFIX") p.fixedRiseMm = x;
        else if (k == "X") p.topRef.x = x; else if (k == "Y") p.topRef.y = x; else if (k == "Z") p.topRef.z = x; else if (k == "HEAD") p.heading = (int)x;
        else if (k == "RAIL") p.withHandrail = x != 0; else if (k == "ENDS") p.withEnds = x != 0; else if (k == "SUP") p.withSupport = x != 0;
        else if (k == "LIPS") p.withTreadLips = x != 0; else continue;
        n++;
    }
    return n;
}

// ---------------------------------------------------------------------
bool StairSectionMap::Load(const std::string& path, std::string& oMsg)
{
    std::ifstream f(path.c_str()); if (!f) { oMsg = "section map not found: " + path; return false; }
    std::string line; int n = 0;
    while (std::getline(f, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.empty() || line[0] == '#') continue;
        size_t c = line.find(','); if (c == std::string::npos) continue;
        std::string a = line.substr(0, c), b = line.substr(c + 1);
        if (a == "aveva_name") continue;
        _a.push_back(a); _c.push_back(b); n++;
    }
    char b[64]; std::snprintf(b, sizeof b, "%d sections", n); oMsg = b; return true;
}
std::string StairSectionMap::Catia(const std::string& aveva) const
{
    for (size_t i = 0; i < _a.size(); i++) if (_a[i] == aveva) return _c[i];
    return aveva;
}

// ---------------------------------------------------------------------
BuildSummary BuildStair(const StairPlan& plan, IStairBuilder& b, bool rollbackOnFailure)
{
    BuildSummary s;
    if (!plan.ok()) { s.log.push_back(StairPlanner::Summary(plan)); return s; }
    int del = 0;
    BuildResult r = b.Begin(plan, del); s.deletedOld = del;
    if (!r.ok) { s.log.push_back("BEGIN FAILED: " + r.msg); return s; }
    for (size_t i = 0; i < plan.members.size(); i++) {
        BuildResult m = b.CreateMember(plan.members[i]);
        if (m.ok) { s.membersOk++; if (!m.msg.empty()) s.log.push_back("WARN MEMBER " + plan.members[i].id + ": " + m.msg); }
        else { s.membersFailed++; s.log.push_back("MEMBER " + plan.members[i].id + ": " + m.msg); }
    }
    for (size_t i = 0; i < plan.plates.size(); i++) {
        BuildResult m = b.CreatePlate(plan.plates[i]);
        if (m.ok) { s.platesOk++; if (!m.msg.empty()) s.log.push_back("WARN PLATE " + plan.plates[i].id + ": " + m.msg); }
        else { s.platesFailed++; s.log.push_back("PLATE " + plan.plates[i].id + ": " + m.msg); }
    }
    bool commit = !(rollbackOnFailure && (s.membersFailed || s.platesFailed));
    BuildResult e = b.End(commit);
    if (!e.ok) s.log.push_back("END: " + e.msg);
    if (!commit) s.log.push_back("Rolled back (failures and rollbackOnFailure=true)");
    return s;
}

}} // namespace hwo::stair
