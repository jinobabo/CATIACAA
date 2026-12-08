// facet_tests.cpp - v03 SplitFacets + v04 opening geometry unit tests (synthetic)
#include "HWOOcxPlan.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <string>
using namespace hwo::ocx;
static int fails = 0;
static void Expect(const char* name, bool ok) { std::printf("%-46s %s\n", name, ok ? "PASS" : "FAIL"); if (!ok) fails++; }
static std::vector<Vec3> Line(Vec3 a, Vec3 b, int n) { std::vector<Vec3> o; for (int i = 0; i < n; i++) { double t = (double)i / n; o.push_back(Vec3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t)); } return o; }
static void Add(std::vector<Vec3>& p, const std::vector<Vec3>& q) { p.insert(p.end(), q.begin(), q.end()); }
int main()
{
    std::vector<std::vector<Vec3> > f;
    // 1) L knuckle (two faces), extra points on edges, closed (last == first)
    { std::vector<Vec3> p; Vec3 A(0,0,0), B(0,0,1000), C(0,800,1600), D(2000,800,1600), E(2000,0,1000), F(2000,0,0);
      Add(p, Line(A,B,3)); Add(p, Line(B,C,4)); Add(p, Line(C,D,2)); Add(p, Line(D,E,4)); Add(p, Line(E,F,3)); Add(p, Line(F,A,5)); p.push_back(A);
      Expect("L knuckle -> 2 facets", SplitFacets(p, 1.0, 4, f) && f.size() == 2); }
    // 2) trough (three faces: 45 deg side, bottom, 45 deg side)
    { std::vector<Vec3> p; Vec3 a(0,-1000,1000), b(0,0,0), c(0,1000,0), d(0,2000,1000), e(3000,2000,1000), g(3000,1000,0), h(3000,0,0), k(3000,-1000,1000);
      Add(p, Line(a,b,2)); Add(p, Line(b,c,3)); Add(p, Line(c,d,2)); Add(p, Line(d,e,4)); Add(p, Line(e,g,2)); Add(p, Line(g,h,3)); Add(p, Line(h,k,2)); Add(p, Line(k,a,4));
      Expect("trough -> 3 facets", SplitFacets(p, 1.0, 4, f) && f.size() == 3); }
    // 3) cylinder patch (curved) -> rejected
    { std::vector<Vec3> p; const double R = 3000, pi = 3.14159265358979;
      for (int i = 0; i <= 40; i++) { double t = pi / 2 * i / 40; p.push_back(Vec3(0, R * std::sin(t), R - R * std::cos(t))); }
      for (int i = 40; i >= 0; i--) { double t = pi / 2 * i / 40; p.push_back(Vec3(4000, R * std::sin(t), R - R * std::cos(t))); }
      Expect("cylinder patch -> rejected", !SplitFacets(p, 1.0, 4, f)); }
    // 4) flat plate -> not a split (one plane)
    { std::vector<Vec3> p; Add(p, Line(Vec3(0,0,0), Vec3(1000,0,0), 3)); Add(p, Line(Vec3(1000,0,0), Vec3(1000,500,0), 2)); Add(p, Line(Vec3(1000,500,0), Vec3(0,500,0), 3)); Add(p, Line(Vec3(0,500,0), Vec3(0,0,0), 2));
      Expect("flat plate -> no split", !SplitFacets(p, 1.0, 4, f)); }
    // 5) maxFacets limit
    { std::vector<Vec3> p; Vec3 a(0,0,1000), b(0,0,0), c(0,1000,0), d(0,1000,1000), e(3000,1000,1000), g(3000,1000,0), h(3000,0,0), k(3000,0,1000);
      Add(p, Line(a,b,2)); Add(p, Line(b,c,3)); Add(p, Line(c,d,2)); Add(p, Line(d,e,4)); Add(p, Line(e,g,2)); Add(p, Line(g,h,3)); Add(p, Line(h,k,2)); Add(p, Line(k,a,4));
      Expect("U channel, maxFacets 2 -> rejected", !SplitFacets(p, 1.0, 2, f)); }
    // 6) U channel with 90 deg sides -> rejected (sides do not face the mean plane)
    { std::vector<Vec3> p; Vec3 a(0,0,1000), b(0,0,0), c(0,1000,0), d(0,1000,1000), e(3000,1000,1000), g(3000,1000,0), h(3000,0,0), k(3000,0,1000);
      Add(p, Line(a,b,2)); Add(p, Line(b,c,3)); Add(p, Line(c,d,2)); Add(p, Line(d,e,4)); Add(p, Line(e,g,2)); Add(p, Line(g,h,3)); Add(p, Line(h,k,2)); Add(p, Line(k,a,4));
      Expect("U channel 90 deg -> rejected", !SplitFacets(p, 1.0, 4, f)); }
    // ---- v04 openings
    auto area = [](const std::vector<Vec3>& p) { double a = 0; for (size_t i = 0; i < p.size(); i++) { const Vec3& A = p[i]; const Vec3& B = p[(i + 1) % p.size()]; a += A.x * B.y - B.x * A.y; } return std::fabs(a) / 2; };
    auto sq = [](double x0, double y0, double x1, double y1) { std::vector<Vec3> p; p.push_back(Vec3(x0,y0,0)); p.push_back(Vec3(x1,y0,0)); p.push_back(Vec3(x1,y1,0)); p.push_back(Vec3(x0,y1,0)); return p; };
    std::vector<std::vector<Vec3> > out;
    { bool ok = PolygonDifference2D(sq(0,0,10,10), sq(8,4,12,6), out); double a = out.size() == 1 ? area(out[0]) : -1;
      Expect("notch: 10x10 - edge 4x2 -> 96", ok && std::fabs(a - 96) < 1e-9); }
    { bool ok = PolygonDifference2D(sq(0,0,10,10), sq(-1,4,11,6), out); double a = 0; for (auto& q : out) a += area(q);
      Expect("slot across: 2 parts, 80", ok && out.size() == 2 && std::fabs(a - 80) < 1e-9); }
    { bool ok = PolygonDifference2D(sq(0,0,10,10), sq(3,3,5,5), out); Expect("inner hole: no crossing", ok && out.empty()); }
    { bool ok = PolygonDifference2D(sq(0,0,10,10), sq(8,0,12,6), out); Expect("collinear edge -> degenerate", !ok); }
    { std::vector<Vec3> U; double xy[][2] = {{0,0},{10,0},{10,10},{7,10},{7,3},{3,3},{3,10},{0,10}}; for (auto& q : xy) U.push_back(Vec3(q[0], q[1], 0));
      bool ok = PolygonDifference2D(U, sq(-1,5,1,6), out); double a = out.size() == 1 ? area(out[0]) : -1;
      Expect("concave U plate - edge notch -> 71", ok && std::fabs(a - 71) < 1e-9); }
    OcxHoleDef h; std::vector<Vec3> ol; std::string why; const double PI = 3.14159265358979323846;
    h.type = "RectangularHole"; h.dims["Width"] = 2700; h.dims["Height"] = 1500; h.dims["FilletRadius"] = 200;
    { bool ok = HoleOutline2D(h, 2.0, ol, why); double ex = 2700.0 * 1500 - (4 - PI) * 200 * 200; Expect("RR2700X1500X200 area (0.2%)", ok && std::fabs(area(ol) - ex) / ex < 0.002); }
    h.dims.clear(); h.type = "SymmetricalHole"; h.dims["Width"] = 500; h.dims["Height"] = 700;
    { bool ok = HoleOutline2D(h, 2.0, ol, why); double ex = 200.0 * 500 + PI * 250 * 250; double mx = 0, my = 0; for (auto& p : ol) { mx = std::max(mx, std::fabs(p.x)); my = std::max(my, std::fabs(p.y)); }
      Expect("500X700 obround area + W on x, H on y", ok && std::fabs(area(ol) - ex) / ex < 0.003 && std::fabs(mx - 250) < 1 && std::fabs(my - 350) < 1); }
    h.dims.clear(); h.type = "ParametricCircle"; h.dims["Diameter"] = 500;
    { bool ok = HoleOutline2D(h, 2.0, ol, why); double ex = PI * 250 * 250; Expect("D500 area (0.3%)", ok && std::fabs(area(ol) - ex) / ex < 0.003); }
    std::printf("%s\n", fails ? "FAILED" : "ALL PASS"); return fails;
}
