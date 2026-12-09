// =====================================================================
// HWOMidPlanner.cpp  -  v01 : demo model -> CATIA creation plan (see HWOMidPlanner.h for the conventions)
// =====================================================================
#include "HWOMidPlanner.h"
#include "HWOMidCore.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace hwo { namespace mid {

PlanOptions::PlanOptions() : tag("MS"), stiffeners(true), transverse(true), openings(true), sideFrames(true),
    plateThrow("away"), anchor("catStrWebCenter"), hpFlange("cl") {}
std::string PlanOptions::Section(const std::string& d) const { std::map<std::string, std::string>::const_iterator it = sectionMap.find(d); return it == sectionMap.end() ? d : it->second; }
std::string PlanOptions::Material(const std::string& d) const { std::map<std::string, std::string>::const_iterator it = materialMap.find(d); return it == materialMap.end() ? d : it->second; }
std::string PlanOptions::Category(const std::string& g) const { std::map<std::string, std::string>::const_iterator it = categoryMap.find(g); return it == categoryMap.end() ? "" : it->second; }

namespace {
long long Rnd(double v) { return (long long)std::floor(v + 0.5); }
std::string I2(int i) { char b[16]; std::snprintf(b, sizeof b, "%02d", i); return b; }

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
        else if (k == "anchor") O.anchor = v; else if (k == "hpFlange") O.hpFlange = v;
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
      << "\nplateThrow=" << O.plateThrow << "\nanchor=" << O.anchor << "\nhpFlange=" << O.hpFlange << "\n";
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
