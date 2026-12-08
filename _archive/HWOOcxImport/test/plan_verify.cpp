// plan_verify.cpp - geometric acceptance of the v02 plate plan on a real OCX file:
//   (1) every ORIGINAL contour point lies on the chosen support plane (<= planarTol)
//   (2) simplified polygon area vs original area (projected on the support plane)
//   (3) simplified polygon is simple (no self-intersection) - a crossing sketch profile would fail in CATIA
#include "HWOOcxRun.h"
#include "HWOOcxPlan.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <algorithm>
#include <vector>
#include <string>
using namespace hwo::ocx;
struct P2 { double u, v; };
static std::vector<P2> Proj(const std::vector<Vec3>& q, const PlanePlan& pl)
{
    double n[3] = { pl.a, pl.b, pl.c }, t[3] = { 0, 0, 1 }; if (std::fabs(n[2]) > 0.9) { t[0] = 1; t[2] = 0; }
    double u[3] = { t[1]*n[2]-t[2]*n[1], t[2]*n[0]-t[0]*n[2], t[0]*n[1]-t[1]*n[0] }; double L = std::sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]); for (int i=0;i<3;i++) u[i]/=L;
    double v[3] = { n[1]*u[2]-n[2]*u[1], n[2]*u[0]-n[0]*u[2], n[0]*u[1]-n[1]*u[0] };
    std::vector<P2> o; for (auto& p : q) o.push_back({ p.x*u[0]+p.y*u[1]+p.z*u[2], p.x*v[0]+p.y*v[1]+p.z*v[2] }); return o;
}
static double Area(const std::vector<P2>& p) { double a = 0; for (size_t i = 0; i < p.size(); i++) { auto& A = p[i]; auto& B = p[(i+1)%p.size()]; a += A.u*B.v - B.u*A.v; } return std::fabs(a) / 2; }
static double Cr(P2 a, P2 b, P2 c) { return (b.u-a.u)*(c.v-a.v) - (b.v-a.v)*(c.u-a.u); }
static bool Cross(P2 a, P2 b, P2 c, P2 d) { double d1=Cr(c,d,a), d2=Cr(c,d,b), d3=Cr(a,b,c), d4=Cr(a,b,d); return ((d1>1e-9&&d2<-1e-9)||(d1<-1e-9&&d2>1e-9)) && ((d3>1e-9&&d4<-1e-9)||(d3<-1e-9&&d4>1e-9)); }
static int SelfX(const std::vector<P2>& p) { int n = (int)p.size(), x = 0; for (int i = 0; i < n; i++) for (int j = i + 2; j < n; j++) { if (i == 0 && j == n - 1) continue; if (Cross(p[i], p[(i+1)%n], p[j], p[(j+1)%n])) x++; } return x; }
int main(int argc, char** argv)
{
    RunOutput r; RunCheck(argv[1], r, "/tmp"); SfdOptions o; SfdPlan pl = PlanSfdPlates(r.model, r.result, o);
    double worstDev = 0, worstArea = 0, worstApprox = 0; int selfx = 0, origSelfx = 0, n = 0, nb = 0, nf = 0, na = 0; std::string wd, wa;
    std::map<int, double> facetArea;
    for (auto& p : pl.plates) {
        const PlanePlan& q = pl.planes[p.plane]; const OcxObj& ob = r.model.objs[p.obj];
        bool approx = p.note.find("근사 평면") != std::string::npos;
        std::vector<Vec3> orig = p.facet ? p.contour : ob.pts;                       // facet: its own points (subset of the OCX contour)
        if (!p.facet && orig.size() > 3) orig.pop_back();
        for (auto& v : orig) { double d = std::fabs(q.a*v.x + q.b*v.y + q.c*v.z - q.d);
            if (approx) { if (d > worstApprox) worstApprox = d; } else if (d > worstDev) { worstDev = d; wd = p.sfdName; } }
        double a0 = Area(Proj(orig, q)), a1 = Area(Proj(p.contour, q)), e = std::fabs(a1 - a0) / a0;
        if (p.facet) { facetArea[p.obj] += a1 / 1e6; nf++; std::printf("  facet %s: %zu pts, %.3f m2\n", p.sfdName.c_str(), p.contour.size(), a1 / 1e6); }
        if (!approx && p.notches.empty() && e > worstArea) { worstArea = e; wa = p.sfdName; }   // notched outlines differ on purpose
        if (approx) na++;
        if (p.kind == kBracket) nb++;
        int sx = SelfX(Proj(p.contour, q)); if (sx) { selfx++; if (SelfX(Proj(orig, q))) origSelfx++; std::printf("  self-intersection: %s (%d)\n", p.sfdName.c_str(), sx); }
        n++;
    }
    // v04: plate net area (notched outline - inner openings) vs OCX NetArea, plates that carry openings
    { int nn = 0, over1 = 0, over3 = 0; double worst = 0; std::string wn; std::vector<double> errs;
      for (auto& p : pl.plates) { if (p.holes.empty() && p.notches.empty()) continue; const OcxObj& ob = r.model.objs[p.obj]; if (ob.netArea <= 0 || p.facet) continue;
        const PlanePlan& q = pl.planes[p.plane]; double a = Area(Proj(p.contour, q)); for (auto& h : p.holes) a -= Area(Proj(h.loop, q)); a /= 1e6;
        double e = std::fabs(a - ob.netArea) / ob.netArea; errs.push_back(e); nn++; if (e > 0.01) over1++; if (e > 0.03) { over3++; std::printf("  net area %s: plan %.3f OCX %.3f (%.1f%%)\n", p.sfdName.c_str(), a, ob.netArea, e * 100); }
        if (e > worst) { worst = e; wn = p.sfdName; } }
      std::sort(errs.begin(), errs.end());
      std::printf("openings: holes %d, notches %d, not placed %zu · plates with openings %d · net-area error median %.3f%% · >1%% %d · >3%% %d · worst %.2f%% (%s)\n",
        pl.nHoles, pl.nNotches, pl.holeSkipped.size(), nn, errs.empty() ? 0 : errs[errs.size() / 2] * 100, over1, over3, worst * 100, wn.c_str()); }
    for (auto& f : facetArea) std::printf("  %s: facets total %.3f m2 (OCX OuterContour projected %.3f m2)\n", r.model.objs[f.first].name.c_str(), f.second, r.result.obj[f.first].outerArea);
    std::printf("items %d (brackets %d, facets %d, approx %d) · max point-to-support %.2f mm (%s) · approx max %.1f mm · max area change %.3f%% (%s) · self-intersecting %d (already in OCX: %d)\n",
        n, nb, nf, na, worstDev, wd.c_str(), worstApprox, worstArea*100, wa.c_str(), selfx, origSelfx);
    return selfx ? 1 : 0;
}
