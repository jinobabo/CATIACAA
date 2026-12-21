// =====================================================================
// HWOMidPlanner.cpp  -  v01 : demo model -> CATIA creation plan (see HWOMidPlanner.h for the conventions)
// =====================================================================
#include "HWOMidPlanner.h"
#include "HWOMidCore.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace hwo { namespace mid {

PlanOptions::PlanOptions() : tag("MS"), stiffeners(true), transverse(true), openings(true), sideFrames(true), tankHoles(true),
    plateThrow("away"), anchor("catStrWebCenter"), hpFlange("cl") {}
std::string PlanOptions::Section(const std::string& d) const { std::map<std::string, std::string>::const_iterator it = sectionMap.find(d); return it == sectionMap.end() ? d : it->second; }
std::string PlanOptions::Material(const std::string& d) const { std::map<std::string, std::string>::const_iterator it = materialMap.find(d); return it == materialMap.end() ? d : it->second; }
std::string PlanOptions::Category(const std::string& g) const { std::map<std::string, std::string>::const_iterator it = categoryMap.find(g); return it == categoryMap.end() ? "" : it->second; }

namespace {
long long Rnd(double v) { return (long long)std::floor(v + 0.5); }
std::string I2(int i) { char b[16]; std::snprintf(b, sizeof b, "%02d", i); return b; }

// ------------------------------------------------------------------ v02.3 : tank lightening holes (port side, m)
//   The demo core only pierces the double-bottom bays and the double side. Real hopper / topside tank webs carry a large
//   lightening hole parallel to the sloping plate (user drawing 2026-12-09). Built here, outside the core, so the core
//   stays identical to the demo (parity) :
//     region = convex intersection of half-planes  (each boundary plate moved inward by margin m = deepest longitudinal + 0.25 m)
//     lower hopper : below the hopper slope, inboard of the side (ySide), outboard of the hopper toe (yHS), above the bottom,
//                    inside the bilge circle (tangents every 22.5 deg)
//     topside      : above the topside slope, below the deck, inboard of the side, outboard of the hatch side (yTE)
//     corners rounded (fillet, radius <= 0.5 m) ; hole dropped when too small (area < 0.6 m2 or width < 0.6 m)
Poly ClipHalf(const Poly& P, double a, double b, double c)            // keep a*y + b*z <= c
{
    Poly o; const size_t n = P.size();
    for (size_t i = 0; i < n; i++) {
        const Pt &p = P[i], &q = P[(i + 1) % n];
        double fp = a * p[0] + b * p[1] - c, fq = a * q[0] + b * q[1] - c;
        if (fp <= 0) o.push_back(p);
        if ((fp < 0 && fq > 0) || (fp > 0 && fq < 0)) { double t = fp / (fp - fq); o.push_back({ p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1]) }); }
    }
    Poly r;                                                              // drop duplicate points
    for (size_t i = 0; i < o.size(); i++) if (r.empty() || std::hypot(o[i][0] - r.back()[0], o[i][1] - r.back()[1]) > 1e-6) r.push_back(o[i]);
    if (r.size() > 1 && std::hypot(r[0][0] - r.back()[0], r[0][1] - r.back()[1]) < 1e-6) r.pop_back();
    return r;
}
double PolyArea2(const Poly& P) { double a = 0; for (size_t i = 0; i < P.size(); i++) { const Pt &p = P[i], &q = P[(i + 1) % P.size()]; a += p[0] * q[1] - q[0] * p[1]; } return a / 2; }
double MinWidth(const Poly& P)                                         // convex : min over edges of the max distance to that edge
{
    double w = 1e9;
    for (size_t i = 0; i < P.size(); i++) {
        const Pt &p = P[i], &q = P[(i + 1) % P.size()]; double l = std::hypot(q[0] - p[0], q[1] - p[1]); if (l < 1e-9) continue;
        double d = 0; for (size_t k = 0; k < P.size(); k++) d = std::max(d, std::fabs((q[0] - p[0]) * (P[k][1] - p[1]) - (q[1] - p[1]) * (P[k][0] - p[0])) / l);
        w = std::min(w, d);
    }
    return w;
}
Poly Fillet(const Poly& P, double rMax, int nSeg)                      // convex CCW polygon, rounded corners
{
    const size_t n = P.size(); Poly o;
    for (size_t i = 0; i < n; i++) {
        const Pt &v = P[i], &a = P[(i + n - 1) % n], &b = P[(i + 1) % n];
        double la = std::hypot(a[0] - v[0], a[1] - v[1]), lb = std::hypot(b[0] - v[0], b[1] - v[1]);
        double ua[2] = { (a[0] - v[0]) / la, (a[1] - v[1]) / la }, ub[2] = { (b[0] - v[0]) / lb, (b[1] - v[1]) / lb };
        double th = std::acos(std::max(-1.0, std::min(1.0, ua[0] * ub[0] + ua[1] * ub[1])));     // interior angle
        if (th > 3.1316) { o.push_back(v); continue; }                                            // ~straight : no fillet
        double tn = std::tan(th / 2), t = std::min(rMax / tn, 0.45 * std::min(la, lb)), r = t * tn;
        Pt s = { v[0] + ua[0] * t, v[1] + ua[1] * t }, e = { v[0] + ub[0] * t, v[1] + ub[1] * t };
        double bis[2] = { ua[0] + ub[0], ua[1] + ub[1] }, bl = std::hypot(bis[0], bis[1]); bis[0] /= bl; bis[1] /= bl;
        double dc = r / std::sin(th / 2); Pt c = { v[0] + bis[0] * dc, v[1] + bis[1] * dc };
        double a0 = std::atan2(s[1] - c[1], s[0] - c[0]), a1 = std::atan2(e[1] - c[1], e[0] - c[0]);
        double sw = a1 - a0; while (sw > 3.14159265358979) sw -= 2 * 3.14159265358979; while (sw < -3.14159265358979) sw += 2 * 3.14159265358979;
        for (int k = 0; k <= nSeg; k++) { double ang = a0 + sw * k / nSeg; o.push_back({ c[0] + r * std::cos(ang), c[1] + r * std::sin(ang) }); }
    }
    return o;
}
// keep the side of line p->q away from the plate : (P - p) . n >= m, n = unit normal of p->q pointing into the tank (nIn)
Poly KeepInside(const Poly& P, const Pt& p, const Pt& nIn, double m)
{
    return ClipHalf(P, -nIn[0], -nIn[1], -(nIn[0] * p[0] + nIn[1] * p[1] + m));
}
std::vector<Poly> TankHoles(const Model& M)
{
    const Geo& g = M.geo; std::vector<Poly> out;
    double hMax = 0; for (size_t i = 0; i < M.stiffs.size(); i++) hMax = std::max(hMax, M.stiffs[i].P.h / 1000);
    const double m = std::max(0.6, hMax + 0.25), big = 1e3;
    auto finish = [&](Poly P) {
        if (P.size() < 3) return;
        if (PolyArea2(P) < 0) std::reverse(P.begin(), P.end());
        if (PolyArea2(P) < 0.6 || MinWidth(P) < 0.6) return;
        out.push_back(Fillet(P, std::min(0.5, 0.2 * MinWidth(P)), 6));
    };
    if (g.hop) {                                                         // lower hopper tank
        Pt a = { g.yHS, g.hDB }, b = { g.ySide, g.zHT }; double l = std::hypot(b[0] - a[0], b[1] - a[1]);
        Pt nIn = { (b[1] - a[1]) / l, -(b[0] - a[0]) / l };              // below / outboard of the slope = into the tank
        Poly P = { { g.yHS, -big }, { big, -big }, { big, big }, { g.yHS, big } };
        P = KeepInside(P, a, nIn, m);
        P = ClipHalf(P, -1, 0, -(g.yHS + m));                            // outboard of the hopper toe
        P = ClipHalf(P, 1, 0, g.ySide - m);                              // inboard of the side (inner side when double side)
        P = ClipHalf(P, 0, -1, -m);                                      // above the bottom
        if (g.R > m) for (int k = 0; k <= 4; k++) {                      // inside the bilge circle (radius R - m)
            double t = -3.14159265358979 / 2 + k * 3.14159265358979 / 8, cy = g.B2 - g.R, cz = g.R;
            P = ClipHalf(P, std::cos(t), std::sin(t), std::cos(t) * cy + std::sin(t) * cz + (g.R - m));
        }
        finish(P);
    }
    if (g.top) {                                                         // topside tank
        Pt a = { g.ySide, g.zTL }, b = { g.yTE, g.D }; double l = std::hypot(b[0] - a[0], b[1] - a[1]);
        Pt nIn = { (b[1] - a[1]) / l, -(b[0] - a[0]) / l };              // above / outboard of the slope = into the tank
        Poly P = { { g.yTE, -big }, { big, -big }, { big, big }, { g.yTE, big } };
        P = KeepInside(P, a, nIn, m);
        P = ClipHalf(P, 0, 1, g.D - m);                                  // below the deck
        P = ClipHalf(P, 1, 0, g.ySide - m);                              // inboard of the side
        P = ClipHalf(P, -1, 0, -(g.yTE + m));                            // outboard of the hatch side
        finish(P);
    }
    return out;
}
bool PtInPoly(double y, double z, const Poly& P)
{
    bool in = false;
    for (size_t i = 0, j = P.size() - 1; i < P.size(); j = i++)
        if (((P[i][1] > z) != (P[j][1] > z)) && (y < (P[j][0] - P[i][0]) * (z - P[i][1]) / (P[j][1] - P[i][1]) + P[i][0])) in = !in;
    return in;
}
bool SegCross(const Pt& a, const Pt& b, const Pt& c, const Pt& d)
{
    auto cr = [](const Pt& o, const Pt& p, const Pt& q) { return (p[0] - o[0]) * (q[1] - o[1]) - (p[1] - o[1]) * (q[0] - o[0]); };
    double d1 = cr(c, d, a), d2 = cr(c, d, b), d3 = cr(a, b, c), d4 = cr(a, b, d);
    return ((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0));
}
bool PolyCross(const Poly& A, const Poly& B)
{
    for (size_t i = 0; i < A.size(); i++) for (size_t k = 0; k < B.size(); k++)
        if (SegCross(A[i], A[(i + 1) % A.size()], B[k], B[(k + 1) % B.size()])) return true;
    return false;
}
// hole fits in the ring : inside the outer contour, no crossing with it, clear of the existing holes
bool HoleFits(const Poly& H, const PolyWithHoles& ring)
{
    for (size_t i = 0; i < H.size(); i++) if (!PtInPoly(H[i][0], H[i][1], ring.c)) return false;
    if (PolyCross(H, ring.c)) return false;
    for (size_t k = 0; k < ring.h.size(); k++) {
        if (PolyCross(H, ring.h[k])) return false;
        if (PtInPoly(ring.h[k][0][0], ring.h[k][0][1], H) || PtInPoly(H[0][0], H[0][1], ring.h[k])) return false;
    }
    return true;
}

struct Planner {
    const Model& M; const PlanOptions& O; MidPlan P;
    std::map<std::string, int> planeKey;
    int inclined;
    Planner(const Model& m, const PlanOptions& o) : M(m), O(o), inclined(0) {}
    std::string N(const std::string& s) const { return O.tag + "_" + s; }

    // canonical plane: first significant component positive; returns the limit side seen from the canonical normal
    LimitRef Plane(double nx, double ny, double nz, double dMm, int side)
    {
        double l = std::sqrt(nx * nx + ny * ny + nz * nz); nx /= l; ny /= l; nz /= l; dMm /= l;
        double c[3] = { nx, ny, nz }; int f = 0; while (f < 3 && std::fabs(c[f]) < 1e-9) f++;
        if (f < 3 && c[f] < 0) { nx = -nx; ny = -ny; nz = -nz; dMm = -dMm; side = -side; }
        for (double* v : { &nx, &ny, &nz }) if (std::fabs(*v) < 1e-12) *v = 0;
        char key[160]; std::snprintf(key, sizeof key, "%.6f,%.6f,%.6f,%.1f", nx, ny, nz, dMm);
        LimitRef r; r.side = side;
        std::map<std::string, int>::iterator it = planeKey.find(key);
        if (it != planeKey.end()) { r.plane = it->second; return r; }
        RefPlane p; p.key = key; p.n[0] = nx; p.n[1] = ny; p.n[2] = nz; p.dMm = dMm; p.axis = -1; p.posMm = 0;
        if (std::fabs(nx - 1) < 1e-9) { p.axis = 0; p.posMm = dMm; }
        else if (std::fabs(ny - 1) < 1e-9) { p.axis = 1; p.posMm = dMm; }
        else if (std::fabs(nz - 1) < 1e-9) { p.axis = 2; p.posMm = dMm; }
        char nm[64];
        if (p.axis == 0) {
            double fsMm = M.inp.fs; double fr = dMm / fsMm; long long fi = Rnd(fr);
            if (std::fabs(fr - fi) * fsMm < 0.5) std::snprintf(nm, sizeof nm, "FR%lld", fi); else std::snprintf(nm, sizeof nm, "X%lld", Rnd(dMm));
        } else if (p.axis == 1) std::snprintf(nm, sizeof nm, "Y%lld", Rnd(dMm));
        else if (p.axis == 2) std::snprintf(nm, sizeof nm, "Z%lld", Rnd(dMm));
        else std::snprintf(nm, sizeof nm, "P%03d", ++inclined);
        p.name = N(nm);
        P.planes.push_back(p); r.plane = (int)P.planes.size() - 1; planeKey[key] = r.plane;
        return r;
    }
    LimitRef PlaneX(double xMm, int side) { return Plane(1, 0, 0, xMm, side); }

    // stiffener-side normal of a long. plate (demo rule), in (y, z)
    void StiffSide(const Plate& p, double& ny, double& nz) const
    {
        const StiffSys* s = M.StiffOfPlate(p.id);
        if (s && !s->list.empty()) { ny = s->list[0].ny; nz = s->list[0].nz; return; }
        double sg = p.side == "S" ? -1 : 1;
        if (p.grp == "bot") { ny = 0; nz = 1; return; }
        if (p.grp == "deck" || p.grp == "ib") { ny = 0; nz = -1; return; }
        if (p.grp == "side") { ny = -sg; nz = 0; return; }
        if (p.grp == "is" || p.grp == "lb") { ny = sg; nz = 0; return; }
        // hop / top / others : demo formula on the port-side copy, then mirrored
        Pt a = p.pts.front(), b = p.pts.back();
        if (sg < 0) { a[0] = -a[0]; b[0] = -b[0]; }
        double l = std::hypot(b[0] - a[0], b[1] - a[1]); ny = (b[1] - a[1]) / l * sg; nz = -(b[0] - a[0]) / l;
    }

    bool Centred(const std::string& g) const { return g == "gir" || g == "str" || g == "co" || g == "lb"; }

    std::map<std::string, int> panelOfPlate;
    int AddPanel(const PanelReq& r) { P.panels.push_back(r); return (int)P.panels.size() - 1; }

    void LongPlates()
    {
        const Geo& g = M.geo; const double x0 = g.x0 * 1000, x1 = g.x1 * 1000;
        for (size_t k = 0; k < M.plates.size(); k++) {
            const Plate& p = M.plates[k];
            PanelReq r; r.id = p.id; r.name = N(p.id); r.grp = p.grp; r.side = p.side; r.kind = "long"; r.tMm = p.t * 1000;
            r.material = O.Material(p.mat); r.category = O.Category(p.grp);
            r.limits.push_back(PlaneX(x0, +1)); r.limits.push_back(PlaneX(x1, -1));
            double ny, nz; StiffSide(p, ny, nz);
            int throwRel = O.plateThrow == "away" ? -1 : O.plateThrow == "toward" ? 1 : 0;
            if (p.grp == "bilge") {
                double sg = p.side == "S" ? -1 : 1, yc = sg * (g.B2 - g.R) * 1000, zc = g.R * 1000, half = (x1 - x0) / 2 + 500;
                RefCylinder c; c.name = N(p.id + "_CYL"); c.c[0] = (x0 + x1) / 2; c.c[1] = yc; c.c[2] = zc; c.axis[0] = 1; c.axis[1] = 0; c.axis[2] = 0;
                c.rMm = g.R * 1000; c.len1Mm = half; c.len2Mm = half;
                c.a0Deg = sg > 0 ? -90 : 180; c.a1Deg = sg > 0 ? 0 : 270;     // v02.2 : quarter between bottom and side tangent points
                P.cylinders.push_back(c); r.supportCylinder = (int)P.cylinders.size() - 1;
                r.limits.push_back(Plane(0, 1, 0, yc, sg > 0 ? +1 : -1));     // outboard of the bilge centre
                r.limits.push_back(Plane(0, 0, 1, zc, -1));                    // below the bilge centre
                r.throwSide = -throwRel;                                       // stiffeners inside -> away = outward = + (cylinder normal outward [E])
            } else {
                const Pt &a = p.pts.front(), &b = p.pts.back();
                double ay = a[0] * 1000, az = a[1] * 1000, by = b[0] * 1000, bz = b[1] * 1000, l = std::hypot(by - ay, bz - az);
                double ty = (by - ay) / l, tz = (bz - az) / l;
                double my, mz; int ts;
                if (Centred(p.grp)) { my = -tz; mz = ty; ts = 0; r.centred = true; }
                else if (throwRel == 0) { my = ny; mz = nz; ts = 0; }
                else { my = throwRel * ny; mz = throwRel * nz; ts = 1; }
                LimitRef s = Plane(0, my, mz, my * ay + mz * az, ts ? 1 : 0);
                r.supportPlane = s.plane; r.throwSide = ts ? s.side : 0;
                r.limits.push_back(Plane(0, ty, tz, ty * ay + tz * az, +1));
                r.limits.push_back(Plane(0, ty, tz, ty * by + tz * bz, -1));
            }
            panelOfPlate[p.id] = AddPanel(r);
        }
    }

    static std::string Dom(double ny, double nz)
    {
        if (std::fabs(nz) >= std::fabs(ny)) return nz >= 0 ? "Zp" : "Zm";
        return ny >= 0 ? "Yp" : "Ym";
    }

    void Longitudinals()
    {
        const Geo& g = M.geo; const double x0 = g.x0 * 1000, x1 = g.x1 * 1000;
        for (size_t k = 0; k < M.stiffs.size(); k++) {
            const StiffSys& s = M.stiffs[k];
            std::map<std::string, int>::iterator it = panelOfPlate.find(s.plate); if (it == panelOfPlate.end()) continue;
            for (size_t i = 0; i < s.list.size(); i++) {
                const StiffPos& q = s.list[i];
                StiffReq r; r.kind = "long"; r.plateId = s.plate; r.panel = it->second; r.name = N("L-" + s.plate + "-" + I2((int)i + 1));
                double y = q.y * 1000, z = q.z * 1000, py = -q.nz, pz = q.ny;          // plane through the trace, normal to the plate
                r.secondPlane = Plane(0, py, pz, py * y + pz * z, 0).plane;
                r.startLimit = PlaneX(x0, 0).plane; r.endLimit = PlaneX(x1, 0).plane;
                r.section = O.Section(s.prof); r.material = O.Material(M.inp.sc.at(s.grp).mat); r.category = O.Category("stiff"); r.anchor = O.anchor;
                r.web = Dom(q.ny, q.nz);
                if (s.P.type == "HP" && O.hpFlange != "none") {
                    if (O.hpFlange == "cl" && std::fabs(q.nz) > 0.99) r.flange = q.y > 1e-9 ? "Ym" : q.y < -1e-9 ? "Yp" : "Ym";
                    else r.flange = "Zm";
                }
                P.stiffeners.push_back(r);
            }
        }
    }

    void SideFrames()
    {
        const Geo& g = M.geo;
        for (size_t k = 0; k < M.members.size(); k++) {
            const Member& m = M.members[k]; if (m.grp != "sf") continue;
            Profile pr; ParseProf(m.prof, pr);
            const double zb = g.zHT * 1000, zt = (g.top ? g.zTL : g.D) * 1000;
            for (int s = 0; s < 2; s++) {
                std::string pid = s ? "SID-S" : "SID-P";
                std::map<std::string, int>::iterator it = panelOfPlate.find(pid); if (it == panelOfPlate.end()) continue;
                StiffReq r; r.kind = "sideframe"; r.plateId = pid; r.panel = it->second; r.name = N(m.id + (s ? "-S" : "-P"));
                r.secondPlane = PlaneX(m.x * 1000, 0).plane;
                r.startLimit = Plane(0, 0, 1, zb, 0).plane; r.endLimit = Plane(0, 0, 1, zt, 0).plane;
                r.section = O.Section(m.prof); r.material = O.Material(M.inp.sc.at("sf").mat); r.category = O.Category("sf"); r.anchor = O.anchor;
                r.web = s ? "Yp" : "Ym";                                              // toward CL
                if (pr.type == "HP" && O.hpFlange != "none") r.flange = "Zm";
                P.stiffeners.push_back(r);
            }
        }
    }

    int AddContour(const std::string& name, const Poly& c, double xMm)
    {
        Contour ct; ct.name = name; ct.plane = PlaneX(xMm, 0).plane;      // v02: the frame plane carries the contour sketch
        for (size_t i = 0; i < c.size(); i++) { ct.xyzMm.push_back(xMm); ct.xyzMm.push_back(c[i][0] * 1000); ct.xyzMm.push_back(c[i][1] * 1000); }
        P.contours.push_back(ct); return (int)P.contours.size() - 1;
    }

    void Transverse()
    {
        std::vector<Poly> tank; if (O.openings && O.tankHoles) tank = TankHoles(M);   // v02.3 (port side)
        for (size_t k = 0; k < M.members.size(); k++) {
            const Member& m = M.members[k]; if (m.grp != "web") continue;
            const double x = m.x * 1000;
            if (!m.polys.empty()) {
                for (size_t i = 0; i < m.polys.size(); i++) {
                    std::string suf = (i / 2 == 0 ? "" : "-T" + std::to_string(i / 2)) + (i % 2 ? "-S" : "-P");
                    PanelReq r; r.id = m.id + suf; r.name = N(r.id); r.grp = "web"; r.side = i % 2 ? "S" : "P"; r.kind = "trans"; r.tMm = m.t * 1000; r.centred = true;
                    r.material = O.Material(M.inp.sc.at("web").mat); r.category = O.Category("web");
                    r.supportPlane = PlaneX(x, 0).plane; r.contour = AddContour(N(r.id + "_C"), m.polys[i].c, x);
                    int pi = AddPanel(r);
                    if (O.openings) for (size_t h = 0; h < m.polys[i].h.size(); h++) {
                        OpeningReq o; o.name = N(r.id + "_MH" + I2((int)h + 1)); o.panel = pi; o.contour = AddContour(o.name + "_C", m.polys[i].h[h], x);
                        P.openings.push_back(o);
                    }
                    if (O.openings && O.tankHoles) {                                // v02.3 : hopper / topside lightening holes
                        int nLH = 0;
                        for (size_t t = 0; t < tank.size(); t++) {
                            Poly H = tank[t];
                            if (i % 2) { for (size_t q = 0; q < H.size(); q++) H[q][0] = -H[q][0]; std::reverse(H.begin(), H.end()); }
                            if (!HoleFits(H, m.polys[i])) continue;                  // not in this ring (e.g. topside ring)
                            OpeningReq o; o.name = N(r.id + "_LH" + I2(++nLH)); o.panel = pi; o.contour = AddContour(o.name + "_C", H, x);
                            P.openings.push_back(o);
                        }
                    }
                }
            } else if (O.sideFrames && m.boxes.size() == 2) {                       // deck transverse : web + face plate
                const Box &w = m.boxes[0], &f = m.boxes[1];
                PanelReq r; r.id = m.id + "-W"; r.name = N(r.id); r.grp = "web"; r.side = "C"; r.kind = "trans"; r.tMm = w.dx * 1000; r.centred = true;
                r.material = O.Material(M.inp.sc.at("web").mat); r.category = O.Category("web");
                r.supportPlane = PlaneX(x, 0).plane; r.contour = AddContour(N(r.id + "_C"), w.rect, x);
                AddPanel(r);
                double y0 = f.rect[0][0] * 1000, y1 = f.rect[1][0] * 1000, zf = f.rect[0][1] * 1000, tf = (f.rect[2][1] - f.rect[0][1]) * 1000;
                PanelReq q; q.id = m.id + "-F"; q.name = N(q.id); q.grp = "web"; q.side = "C"; q.kind = "flange"; q.tMm = tf;
                q.material = r.material; q.category = r.category;
                LimitRef s = Plane(0, 0, 1, zf, 1); q.supportPlane = s.plane; q.throwSide = s.side;   // face plate above its lower face
                q.limits.push_back(PlaneX(x - f.dx * 500, +1)); q.limits.push_back(PlaneX(x + f.dx * 500, -1));
                q.limits.push_back(Plane(0, 1, 0, y0, +1)); q.limits.push_back(Plane(0, 1, 0, y1, -1));
                AddPanel(q);
            }
        }
    }
};
}

MidPlan PlanMidship(const Model& m, const PlanOptions& o)
{
    Planner pl(m, o); MidPlan& P = pl.P;
    P.tag = o.tag; P.setName = "HWO_MID_" + o.tag;
    if (!m.ok) { P.ok = false; P.notes.push_back("model has NG issues"); return P; }
    pl.LongPlates();
    if (o.stiffeners) pl.Longitudinals();
    if (o.sideFrames) pl.SideFrames();
    if (o.transverse) pl.Transverse();
    int nC = 0; for (size_t i = 0; i < P.panels.size(); i++) if (P.panels[i].centred) nC++;
    P.notes.push_back("plate throw: " + o.plateThrow + " (stiffener side) · centred panels " + std::to_string(nC));
    P.ok = true;
    return P;
}

std::string PlanSummary(const MidPlan& p)
{
    int nL = 0, nT = 0, nF = 0, sL = 0, sF = 0;
    for (size_t i = 0; i < p.panels.size(); i++) { if (p.panels[i].kind == "long") nL++; else if (p.panels[i].kind == "trans") nT++; else nF++; }
    for (size_t i = 0; i < p.stiffeners.size(); i++) { if (p.stiffeners[i].kind == "long") sL++; else sF++; }
    char b[400];
    std::snprintf(b, sizeof b, "Plan %s: ref planes %d, cylinders %d, contours %d | panels %d (long. %d, webs/floors %d, face plates %d) | longitudinals %d, side frames %d | openings %d",
                  p.tag.c_str(), (int)p.planes.size(), (int)p.cylinders.size(), (int)p.contours.size(), (int)p.panels.size(), nL, nT, nF, sL, sF, (int)p.openings.size());
    return b;
}

static std::string F2(double v) { char b[40]; std::snprintf(b, sizeof b, "%.2f", v); return b; }
std::string PlanCsv(const MidPlan& p)
{
    std::ostringstream o;
    o << "kind,index,name,detail\n";
    for (size_t i = 0; i < p.planes.size(); i++) { const RefPlane& r = p.planes[i];
        o << "plane," << i << "," << r.name << ",n=(" << F2(r.n[0]) << " " << F2(r.n[1]) << " " << F2(r.n[2]) << ") d=" << F2(r.dMm) << " axis=" << r.axis << "\n"; }
    for (size_t i = 0; i < p.cylinders.size(); i++) { const RefCylinder& c = p.cylinders[i];
        o << "cylinder," << i << "," << c.name << ",c=(" << F2(c.c[0]) << " " << F2(c.c[1]) << " " << F2(c.c[2]) << ") r=" << F2(c.rMm) << " len=" << F2(c.len1Mm) << "+" << F2(c.len2Mm) << " arc=" << F2(c.a0Deg) << ".." << F2(c.a1Deg) << "\n"; }
    for (size_t i = 0; i < p.contours.size(); i++) o << "contour," << i << "," << p.contours[i].name << ",points=" << p.contours[i].xyzMm.size() / 3 << "\n";
    for (size_t i = 0; i < p.panels.size(); i++) { const PanelReq& r = p.panels[i];
        o << "panel," << i << "," << r.name << "," << r.kind << " grp=" << r.grp << " t=" << F2(r.tMm) << " mat=" << r.material
          << " support=" << (r.supportPlane >= 0 ? p.planes[r.supportPlane].name : p.cylinders[r.supportCylinder].name) << " throw=" << (r.centred ? std::string("centre") : std::to_string(r.throwSide)) << " limits=";
        for (size_t k = 0; k < r.limits.size(); k++) o << (k ? "|" : "") << p.planes[r.limits[k].plane].name << (r.limits[k].side > 0 ? "+" : "-");
        if (r.contour >= 0) o << "contour:" << p.contours[r.contour].name;
        o << "\n"; }
    for (size_t i = 0; i < p.stiffeners.size(); i++) { const StiffReq& s = p.stiffeners[i];
        o << "stiffener," << i << "," << s.name << "," << s.kind << " panel=" << p.panels[s.panel].name << " second=" << p.planes[s.secondPlane].name
          << " limits=" << p.planes[s.startLimit].name << "|" << p.planes[s.endLimit].name << " section=" << s.section << " web=" << s.web << " flange=" << (s.flange.empty() ? "-" : s.flange) << "\n"; }
    for (size_t i = 0; i < p.openings.size(); i++) o << "opening," << i << "," << p.openings[i].name << ",panel=" << p.panels[p.openings[i].panel].name << " contour=" << p.contours[p.openings[i].contour].name << "\n";
    return o.str();
}

// ------------------------------------------------------------------ options
static bool B(const std::string& v) { return v == "1" || v == "true" || v == "yes" || v == "on"; }
bool LoadOptionsText(const std::string& text, PlanOptions& O)
{
    std::istringstream in(text); std::string line; int n = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        size_t eq = line.find('='); if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        while (!k.empty() && k.back() == ' ') k.pop_back();
        while (!v.empty() && v[0] == ' ') v.erase(0, 1);
        n++;
        if (k == "tag") O.tag = v; else if (k == "stiffeners") O.stiffeners = B(v); else if (k == "transverse") O.transverse = B(v);
        else if (k == "openings") O.openings = B(v); else if (k == "sideFrames") O.sideFrames = B(v); else if (k == "plateThrow") O.plateThrow = v;
        else if (k == "anchor") O.anchor = v; else if (k == "hpFlange") O.hpFlange = v; else if (k == "tankHoles") O.tankHoles = B(v);
        else if (k.compare(0, 8, "section.") == 0) O.sectionMap[k.substr(8)] = v;
        else if (k.compare(0, 9, "material.") == 0) O.materialMap[k.substr(9)] = v;
        else if (k.compare(0, 9, "category.") == 0) O.categoryMap[k.substr(9)] = v;
        else n--;
    }
    return n > 0;
}
std::string OptionsToText(const PlanOptions& O)
{
    std::ostringstream o;
    o << "tag=" << O.tag << "\nstiffeners=" << O.stiffeners << "\ntransverse=" << O.transverse << "\nopenings=" << O.openings << "\nsideFrames=" << O.sideFrames
      << "\ntankHoles=" << O.tankHoles << "\nplateThrow=" << O.plateThrow << "\nanchor=" << O.anchor << "\nhpFlange=" << O.hpFlange << "\n";
    return o.str();
}

// ------------------------------------------------------------------ orchestration
BuildSummary BuildMidship(const MidPlan& P, HWOIMidBuilder& b, bool iDelete)
{
    BuildSummary s; std::string msg;
    auto Log = [&](const std::string& t) { if (s.log.size() < 60) s.log.push_back(t); };
    if (!P.ok) { Log("plan not valid"); return s; }
    if (!b.Begin(P, msg)) { Log("start: " + msg); return s; }
    s.started = true;
    if (iDelete) s.deleted = b.DeletePrevious(P);
    std::vector<char> plOk(P.planes.size(), 0), cyOk(P.cylinders.size(), 0), ctOk(P.contours.size(), 0), pnOk(P.panels.size(), 0);
    for (size_t i = 0; i < P.planes.size(); i++) { msg.clear(); plOk[i] = b.Plane((int)i, P.planes[i], msg); if (plOk[i]) s.planesOk++; else { s.planesFail++; Log("FAIL plane " + P.planes[i].name + " " + msg); } }
    for (size_t i = 0; i < P.cylinders.size(); i++) { msg.clear(); cyOk[i] = b.Cylinder((int)i, P.cylinders[i], msg); if (cyOk[i]) s.geomOk++; else { s.geomFail++; Log("FAIL cylinder " + P.cylinders[i].name + " " + msg); } }
    for (size_t i = 0; i < P.contours.size(); i++) { msg.clear(); ctOk[i] = b.ContourGeom((int)i, P.contours[i], msg); if (ctOk[i]) s.geomOk++; else { s.geomFail++; Log("FAIL contour " + P.contours[i].name + " " + msg); } }
    for (size_t i = 0; i < P.panels.size(); i++) {
        const PanelReq& r = P.panels[i];
        bool dep = (r.supportPlane >= 0 ? plOk[r.supportPlane] : cyOk[r.supportCylinder]) && (r.contour < 0 || ctOk[r.contour]);
        for (size_t k = 0; k < r.limits.size(); k++) dep = dep && plOk[r.limits[k].plane];
        if (!dep) { s.skipped++; Log("SKIP panel " + r.name + " (reference geometry failed)"); continue; }
        msg.clear(); pnOk[i] = b.Panel((int)i, r, msg);
        if (pnOk[i]) s.panelsOk++; else { s.panelsFail++; Log("FAIL panel " + r.name + " " + msg); }
    }
    for (size_t i = 0; i < P.stiffeners.size(); i++) {
        const StiffReq& r = P.stiffeners[i];
        if (!pnOk[r.panel] || !plOk[r.secondPlane] || !plOk[r.startLimit] || !plOk[r.endLimit]) { s.skipped++; Log("SKIP stiffener " + r.name + " (panel / plane missing)"); continue; }
        msg.clear(); if (b.Stiffener((int)i, r, msg)) s.stiffOk++; else { s.stiffFail++; Log("FAIL stiffener " + r.name + " " + msg); }
    }
    for (size_t i = 0; i < P.openings.size(); i++) {
        const OpeningReq& r = P.openings[i];
        if (!pnOk[r.panel] || !ctOk[r.contour]) { s.skipped++; Log("SKIP opening " + r.name); continue; }
        msg.clear(); if (b.Opening((int)i, r, msg)) s.openOk++; else { s.openFail++; Log("FAIL opening " + r.name + " " + msg); }
    }
    b.End(s.panelsFail == 0 && s.planesFail == 0);
    return s;
}

std::string SummaryText(const BuildSummary& s)
{
    char b[500];
    std::snprintf(b, sizeof b, "Deleted (previous, same tag): %d\nReference planes: %d OK / %d failed\nCylinder + contours: %d OK / %d failed\nPanels: %d OK / %d failed\n"
                  "Stiffeners (longitudinals + side frames): %d OK / %d failed\nOpenings: %d OK / %d failed\nSkipped (dependency): %d",
                  s.deleted, s.planesOk, s.planesFail, s.geomOk, s.geomFail, s.panelsOk, s.panelsFail, s.stiffOk, s.stiffFail, s.openOk, s.openFail, s.skipped);
    return b;
}

}} // namespace hwo::mid
