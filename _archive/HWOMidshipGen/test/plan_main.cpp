// plan_main.cpp - offline check of the creation plan (no CATIA)
//   plan_main <preset|spec.txt> [options.txt] [out.csv]
//   1. builds the model with the C++ core, 2. plans, 3. runs the console builder through BuildMidship,
//   4. checks the plan geometry (support / limits / traces / contours) and prints the counts.
#include "HWOMidCore.h"
#include "HWOMidPlanner.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace hwo::mid;

struct ConsoleBuilder : HWOIMidBuilder {
    int calls[7] = { 0, 0, 0, 0, 0, 0, 0 };
    bool Begin(const MidPlan&, std::string&) { return true; }
    int DeletePrevious(const MidPlan&) { return 0; }
    bool Plane(int, const RefPlane&, std::string&) { calls[0]++; return true; }
    bool Cylinder(int, const RefCylinder&, std::string&) { calls[1]++; return true; }
    bool ContourGeom(int, const Contour&, std::string&) { calls[2]++; return true; }
    bool Panel(int, const PanelReq&, std::string&) { calls[3]++; return true; }
    bool Stiffener(int, const StiffReq&, std::string&) { calls[4]++; return true; }
    bool Opening(int, const OpeningReq&, std::string&) { calls[5]++; return true; }
    void End(bool) { calls[6]++; }
};

static int fails = 0;
static void Check(bool c, const std::string& what) { if (!c) { if (fails < 25) std::cout << "CHECK FAIL " << what << "\n"; fails++; } }
static double Ev(const RefPlane& p, double x, double y, double z) { return p.n[0] * x + p.n[1] * y + p.n[2] * z - p.dMm; }

static bool InPoly2(double y, double z, const std::vector<double>& xyz)
{
    bool c = false; size_t n = xyz.size() / 3;
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        double ay = xyz[3 * i + 1], az = xyz[3 * i + 2], by = xyz[3 * j + 1], bz = xyz[3 * j + 2];
        if ((az > z) != (bz > z) && y < (by - ay) * (z - az) / (bz - az) + ay) c = !c;
    }
    return c;
}

int main(int argc, char** argv)
{
    std::string src = argc > 1 ? argv[1] : "bulk";
    Inputs I;
    if (src == "bulk" || src == "tanker" || src == "container") I = Preset(src);
    else { std::ifstream f(src); std::stringstream ss; ss << f.rdbuf(); I = Preset("bulk"); InputsFromText(ss.str(), I); }
    PlanOptions O; O.tag = "MS";
    if (argc > 2 && std::string(argv[2]) != "-") { std::ifstream f(argv[2]); std::stringstream ss; ss << f.rdbuf(); LoadOptionsText(ss.str(), O); }
    Model M = Build(I);
    if (!M.ok) { for (auto& i : M.issues) std::cout << i.lv << " " << i.msg << "\n"; return 1; }
    MidPlan P = PlanMidship(M, O);
    std::cout << src << " : plates " << M.plates.size() << ", longitudinals " << M.StiffenerCount() << ", members " << M.members.size()
              << " | Z_deck/Wmin " << Fmt(M.props.rd, 2) << ", Z_bot/Wmin " << Fmt(M.props.rb, 2) << "\n" << PlanSummary(P) << "\n";

    const double x0 = M.geo.x0 * 1000, x1 = M.geo.x1 * 1000, xm = (x0 + x1) / 2, tol = 1e-6;
    // panels
    for (size_t i = 0; i < P.panels.size(); i++) {
        const PanelReq& r = P.panels[i];
        if (r.kind == "long") {
            const Plate* pl = M.PlateById(r.id); Check(pl != 0, "plate of " + r.name);
            if (!pl) continue;
            const Pt &a = pl->pts.front(), &b = pl->pts.back();
            if (r.supportPlane >= 0) {
                const RefPlane& s = P.planes[r.supportPlane];
                Check(std::fabs(Ev(s, xm, a[0] * 1000, a[1] * 1000)) < 1e-6 && std::fabs(Ev(s, xm, b[0] * 1000, b[1] * 1000)) < 1e-6, "support contains " + r.name);
                if (r.throwSide) {                                   // thickness away from the stiffener side
                    const StiffSys* st = M.StiffOfPlate(r.id);
                    if (st) Check((s.n[1] * st->list[0].ny + s.n[2] * st->list[0].nz) * r.throwSide < -0.99, "throw away from stiffeners " + r.name);
                }
            }
            double my = (a[0] + b[0]) / 2 * 1000, mz = (a[1] + b[1]) / 2 * 1000;
            if (r.supportCylinder >= 0) { size_t k = pl->pts.size() / 2; my = pl->pts[k][0] * 1000; mz = pl->pts[k][1] * 1000; }
            if (r.supportCylinder >= 0) {                        // v02.2 : the arc support ends exactly at the plate end points
                const RefCylinder& cy = P.cylinders[r.supportCylinder];
                double d0 = cy.a0Deg * M_PI / 180, d1 = cy.a1Deg * M_PI / 180;
                double sy = cy.c[1] + cy.rMm * std::cos(d0), sz = cy.c[2] + cy.rMm * std::sin(d0), ey = cy.c[1] + cy.rMm * std::cos(d1), ez = cy.c[2] + cy.rMm * std::sin(d1);
                double fy = a[0] * 1000, fz = a[1] * 1000, ly = b[0] * 1000, lz = b[1] * 1000;
                bool same = std::hypot(sy - fy, sz - fz) < 1 && std::hypot(ey - ly, ez - lz) < 1, swap = std::hypot(sy - ly, sz - lz) < 1 && std::hypot(ey - fy, ez - fz) < 1;
                Check(same || swap, "bilge arc ends = plate end points " + r.name);
                double am = (d0 + d1) / 2, cmy = cy.c[1] + cy.rMm * std::cos(am), cmz = cy.c[2] + cy.rMm * std::sin(am);
                Check(std::hypot(cmy - my, cmz - mz) < 0.02 * cy.rMm, "bilge arc mid = plate mid " + r.name);
                Check(std::fabs(std::fabs(cy.a1Deg - cy.a0Deg) - 90) < 1e-9, "bilge arc = quarter " + r.name);
            }
            for (auto& L : r.limits) Check(Ev(P.planes[L.plane], xm, my, mz) * L.side > tol, "mid point inside limits " + r.name + " / " + P.planes[L.plane].name);
            for (auto& L : r.limits) { double e1 = Ev(P.planes[L.plane], xm, a[0] * 1000, a[1] * 1000) * L.side, e2 = Ev(P.planes[L.plane], xm, b[0] * 1000, b[1] * 1000) * L.side;
                Check(e1 > -1e-6 && e2 > -1e-6, "end points not cut by " + P.planes[L.plane].name + " on " + r.name); }
        } else if (r.kind == "trans") {
            const RefPlane& s = P.planes[r.supportPlane]; const Contour& c = P.contours[r.contour];
            for (size_t k = 0; k < c.xyzMm.size(); k += 3) Check(std::fabs(Ev(s, c.xyzMm[k], c.xyzMm[k + 1], c.xyzMm[k + 2])) < 1e-6, "contour on frame plane " + r.name);
            Check(s.axis == 0 && s.posMm > x0 && s.posMm < x1, "web inside the model " + r.name);
        }
    }
    for (auto& o : P.openings) {                                     // hole inside its web contour
        const Contour &h = P.contours[o.contour], &c = P.contours[P.panels[o.panel].contour];
        for (size_t k = 0; k < h.xyzMm.size(); k += 3) Check(InPoly2(h.xyzMm[k + 1], h.xyzMm[k + 2], c.xyzMm), "opening inside web " + o.name);
    }
    // v02.3 : openings do not cross their web contour nor each other; tank lightening holes clear of every longitudinal
    {
        auto Seg = [](double ay, double az, double by, double bz, double cy, double cz, double dy, double dz) {
            auto cr = [](double oy, double oz, double py, double pz, double qy, double qz) { return (py - oy) * (qz - oz) - (pz - oz) * (qy - oy); };
            double d1 = cr(cy, cz, dy, dz, ay, az), d2 = cr(cy, cz, dy, dz, by, bz), d3 = cr(ay, az, by, bz, cy, cz), d4 = cr(ay, az, by, bz, dy, dz);
            return ((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0)); };
        auto Cross = [&](const std::vector<double>& A, const std::vector<double>& B) {
            size_t na = A.size() / 3, nb = B.size() / 3;
            for (size_t i = 0; i < na; i++) for (size_t k = 0; k < nb; k++) {
                size_t i2 = (i + 1) % na, k2 = (k + 1) % nb;
                if (Seg(A[3*i+1], A[3*i+2], A[3*i2+1], A[3*i2+2], B[3*k+1], B[3*k+2], B[3*k2+1], B[3*k2+2])) return true; }
            return false; };
        int nLH = 0;
        for (size_t a = 0; a < P.openings.size(); a++) {
            const OpeningReq& o = P.openings[a]; const Contour& h = P.contours[o.contour];
            Check(!Cross(h.xyzMm, P.contours[P.panels[o.panel].contour].xyzMm), "opening does not cross its web " + o.name);
            for (size_t b = a + 1; b < P.openings.size(); b++) if (P.openings[b].panel == o.panel) {
                const Contour& g = P.contours[P.openings[b].contour];
                Check(!Cross(h.xyzMm, g.xyzMm) && !InPoly2(g.xyzMm[1], g.xyzMm[2], h.xyzMm) && !InPoly2(h.xyzMm[1], h.xyzMm[2], g.xyzMm), "openings apart " + o.name + " / " + P.openings[b].name);
            }
            if (o.name.find("_LH") == std::string::npos) continue;
            nLH++;
            for (auto& st : M.stiffs) for (auto& q : st.list) {        // web of the longitudinal (plate -> toe) + 100 mm clear
                double hh = st.P.h / 1000 + 0.1, ay = q.y * 1000, az = q.z * 1000, by = (q.y + q.ny * hh) * 1000, bz = (q.z + q.nz * hh) * 1000;
                bool hit = InPoly2(ay, az, h.xyzMm) || InPoly2(by, bz, h.xyzMm);
                size_t n = h.xyzMm.size() / 3;
                for (size_t i = 0; i < n && !hit; i++) { size_t i2 = (i + 1) % n; hit = Seg(ay, az, by, bz, h.xyzMm[3*i+1], h.xyzMm[3*i+2], h.xyzMm[3*i2+1], h.xyzMm[3*i2+2]); }
                Check(!hit, "lightening hole clear of longitudinal " + st.id + " / " + o.name);
            }
        }
        std::cout << "tank lightening holes : " << nLH << "\n";
    }
    // v02: every contour carries its sketch support plane = the panel / web plane, and lies on it
    for (size_t i = 0; i < P.contours.size(); i++) {
        const Contour& c = P.contours[i];
        Check(c.plane >= 0 && c.plane < (int)P.planes.size(), "contour has a sketch plane " + c.name);
        if (c.plane < 0) continue;
        for (size_t k = 0; k < c.xyzMm.size(); k += 3) Check(std::fabs(Ev(P.planes[c.plane], c.xyzMm[k], c.xyzMm[k + 1], c.xyzMm[k + 2])) < 1e-6, "contour on its sketch plane " + c.name);
    }
    for (auto& r : P.panels) if (r.contour >= 0) Check(P.contours[r.contour].plane == r.supportPlane, "web contour sketch plane = panel support " + r.name);
    for (auto& o : P.openings) Check(P.contours[o.contour].plane == P.panels[o.panel].supportPlane, "opening sketch plane = panel support " + o.name);
    // stiffeners
    for (auto& s : P.stiffeners) {
        const RefPlane& sp = P.planes[s.secondPlane]; const PanelReq& pn = P.panels[s.panel];
        if (s.kind == "long") {
            const StiffSys* st = M.StiffOfPlate(s.plateId); int idx = std::atoi(s.name.substr(s.name.size() - 2).c_str()) - 1;
            const StiffPos& q = st->list[idx];
            Check(std::fabs(Ev(sp, xm, q.y * 1000, q.z * 1000)) < 1e-6, "trace plane through " + s.name);
            Check(std::fabs(sp.n[1] * q.ny + sp.n[2] * q.nz) < 1e-9, "trace plane normal to the plate " + s.name);
            for (auto& L : pn.limits) Check(Ev(P.planes[L.plane], xm, q.y * 1000, q.z * 1000) * L.side > -1e-6, "trace inside panel " + s.name);
        } else Check(sp.axis == 0 && sp.posMm >= x0 - 1e-6 && sp.posMm <= x1 + 1e-6, "side frame on a frame plane " + s.name);
    }
    ConsoleBuilder cb; BuildSummary sum = BuildMidship(P, cb, true);
    std::cout << SummaryText(sum) << "\nchecks: " << (fails ? std::to_string(fails) + " FAILED" : std::string("all passed")) << "\n";
    if (argc > 3) { std::ofstream f(argv[3]); f << PlanCsv(P); }
    return fails ? 1 : 0;
}
