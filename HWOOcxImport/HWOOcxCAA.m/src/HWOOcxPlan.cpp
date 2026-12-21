// HWOOcxPlan.cpp - see HWOOcxPlan.h
#include "HWOOcxPlan.h"
#include "HWOOcxXml.h"
#include "HWOOcxRun.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace hwo { namespace ocx {

static std::string Trim(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
static std::string Fx(double v, int d) { char b[64]; std::snprintf(b, sizeof b, "%.*f", d, v); return b; }

void LoadSfdOptions(const std::string& text, SfdOptions& o, std::string& err)
{
    std::istringstream is(text); std::string l;
    while (std::getline(is, l)) {
        size_t h = l.find('#'); if (h != std::string::npos) l = l.substr(0, h);
        l = Trim(l); if (l.empty()) continue;
        if (l.compare(0, 5, "desc:") == 0) {                                   // desc: General Deck = Deck
            size_t e = l.rfind('='); if (e == std::string::npos) { err += "형식 오류: " + l + "\n"; continue; }
            o.categoryByDesc[Trim(l.substr(5, e - 5))] = Trim(l.substr(e + 1)); continue;
        }
        size_t e = l.find('='); if (e == std::string::npos) continue;
        std::string k = Trim(l.substr(0, e)), v = Trim(l.substr(e + 1));
        bool ok = true; double d = ToDouble(v, &ok);
        if (k == "prefix") o.prefix = v; else if (k == "setName") o.setName = v; else if (k == "category") o.category = v;
        else if (k == "descFilter") o.descFilter = v; else if (k == "nameFilter") o.nameFilter = v;
        else if (k == "includeCurved") o.includeCurved = v == "1" || v == "true" || v == "yes";
        else if (k == "includeBrackets") o.includeBrackets = v == "1" || v == "true" || v == "yes";
        else if (k == "splitKinked") o.splitKinked = v == "1" || v == "true" || v == "yes";
        else if (k == "bracketCategory") o.bracketCategory = v;
        else if (k == "includeOpenings") o.includeOpenings = v == "1" || v == "true" || v == "yes";
        else if (!ok) err += "옵션 값 오류: " + k + "\n";
        else if (k == "contourTol") o.contourTol = d; else if (k == "planeTol") o.planeTol = d; else if (k == "axisSnap") o.axisSnap = d;
        else if (k == "throwSign") o.throwSign = (int)d; else if (k == "maxPlates") o.maxPlates = (int)d;
        else if (k == "holeTol") o.holeTol = d;
        else if (k == "approxTol") o.approxTol = d; else if (k == "facetTol") o.facetTol = d; else if (k == "maxFacets") o.maxFacets = (int)d;
        else err += "알 수 없는 옵션: " + k + "\n";
    }
}
void LoadMaterialMap(const std::string& csv, SfdOptions& o)
{
    std::istringstream is(csv); std::string l; bool first = true;
    while (std::getline(is, l)) {
        if (first && l.size() >= 3 && (unsigned char)l[0] == 0xEF) l = l.substr(3);
        first = false; size_t h = l.find('#'); if (h != std::string::npos) l = l.substr(0, h);
        size_t c = l.find(','); if (c == std::string::npos) continue;
        std::string a = Trim(l.substr(0, c)), b = Trim(l.substr(c + 1)); if (a.empty() || a == "ocx_name") continue;
        o.materialMap[a] = b;
    }
}

std::string SfdName(const std::string& prefix, const std::string& panel, const std::string& ocx)
{
    // "P:P1/A_DKSK" -> "A_DKSK_P1" ; "B:3I2RA1CFYX/A_DKSG_NW2_X1_S" -> "A_DKSG_NW2_X1_S_B_3I2RA1CFYX" (v03)
    std::string n = ocx, tail;
    size_t c = n.find(':'); if (c != std::string::npos) n = n.substr(c + 1);
    size_t s = n.find('/'); if (s != std::string::npos) { tail = n.substr(0, s); n = n.substr(s + 1); }
    if (n.empty()) n = panel;
    bool bracket = ocx.compare(0, 2, "B:") == 0;
    std::string r = prefix + n + (tail.empty() ? "" : (bracket ? "_B_" : "_") + tail);
    for (size_t i = 0; i < r.size(); i++) { unsigned char ch = (unsigned char)r[i];
        if (!(isalnum(ch) || ch == '_' || ch == '-' || ch == '.')) r[i] = '_'; }
    return r;
}

// ---------------------------------------------------------------- geometry
static Vec3 Sub(const Vec3& a, const Vec3& b) { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
static double Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static double Len(const Vec3& a) { return std::sqrt(Dot(a, a)); }
static double SegDist(const Vec3& p, const Vec3& a, const Vec3& b)
{
    Vec3 ab = Sub(b, a), ap = Sub(p, a); double L = Dot(ab, ab); if (L < 1e-12) return Len(ap);
    double t = (std::max)(0.0, (std::min)(1.0, Dot(ab, ap) / L));
    return Len(Vec3(ap.x - ab.x * t, ap.y - ab.y * t, ap.z - ab.z * t));
}
static void DP(const std::vector<Vec3>& p, size_t i, size_t j, double tol, std::vector<char>& keep)
{
    if (j <= i + 1) return;
    double mx = -1; size_t k = i;
    for (size_t m = i + 1; m < j; m++) { double d = SegDist(p[m], p[i], p[j]); if (d > mx) { mx = d; k = m; } }
    if (mx > tol) { keep[k] = 1; DP(p, i, k, tol, keep); DP(p, k, j, tol, keep); }
}
// closed polygon simplification: split at the point farthest from p[0], simplify both halves
static std::vector<Vec3> SimplifyLoop(const std::vector<Vec3>& in, double tol)
{
    std::vector<Vec3> p = in; if (p.size() > 3 && Len(Sub(p.front(), p.back())) < 1e-3) p.pop_back();
    if (p.size() <= 3 || tol <= 0) return p;
    size_t iFar = 0; double fd = -1; for (size_t i = 1; i < p.size(); i++) { double d = Len(Sub(p[i], p[0])); if (d > fd) { fd = d; iFar = i; } }
    std::vector<Vec3> q = p; q.push_back(p[0]);
    std::vector<char> keep(q.size(), 0); keep[0] = keep[iFar] = keep[q.size() - 1] = 1;
    DP(q, 0, iFar, tol, keep); DP(q, iFar, q.size() - 1, tol, keep);
    std::vector<Vec3> o; for (size_t i = 0; i + 1 < q.size(); i++) if (keep[i]) o.push_back(q[i]);
    return o;
}

// ---------------------------------------------------------------- v03: knuckled plate -> flat facets
// Candidate planes through (p[i], p[i+1], first later point off that line); exact-cover search of the loop points
// with the fewest facets (2..maxFacets); facet polygon = its inlier points in loop order. Validation: every jump between
// non-adjacent loop points (a knuckle line) must be shared by exactly two facets - rejects planes that only contain
// one boundary curve (an end edge, a flat edge of a curved plate).
struct FacetPlane { Vec3 n; double d; std::vector<char> in; int count; };
static Vec3 Newell(const std::vector<Vec3>& p, const std::vector<size_t>& idx)
{
    Vec3 n; for (size_t k = 0; k < idx.size(); k++) { const Vec3& a = p[idx[k]]; const Vec3& b = p[idx[(k + 1) % idx.size()]];
        n.x += (a.y - b.y) * (a.z + b.z); n.y += (a.z - b.z) * (a.x + b.x); n.z += (a.x - b.x) * (a.y + b.y); }
    return n;
}
static bool ValidFacets(const std::vector<Vec3>& p, const std::vector<FacetPlane>& cand, size_t n, const std::vector<int>& pick)
{
    std::map<std::pair<size_t, size_t>, int> jumps; std::vector<Vec3> nf; Vec3 sum;
    for (size_t f = 0; f < pick.size(); f++) {
        std::vector<size_t> idx; for (size_t k = 0; k < n; k++) if (cand[pick[f]].in[k]) idx.push_back(k);
        if (idx.size() < 3) return false;
        Vec3 v = Newell(p, idx); nf.push_back(v); sum.x += v.x; sum.y += v.y; sum.z += v.z;
        for (size_t m = 0; m < idx.size(); m++) {
            size_t a = idx[m], b = idx[(m + 1) % idx.size()];
            if (b == (a + 1) % n) continue;                                             // along the plate contour
            jumps[std::make_pair((std::min)(a, b), (std::max)(a, b))]++;
        }
    }
    if (jumps.empty()) return false;
    for (std::map<std::pair<size_t, size_t>, int>::const_iterator j = jumps.begin(); j != jumps.end(); ++j) if (j->second != 2) return false;
    // a knuckled plate is a graph over its mean plane: every facet must face the same way as the whole plate
    // (rejects closed "caps" such as end planes + chord of a curved plate, and folds steeper than ~78 deg)
    double ls = Len(sum); if (ls < 1e-9) return false;
    for (size_t f = 0; f < nf.size(); f++) { double lf = Len(nf[f]); if (lf < 1e-9 || Dot(nf[f], sum) / (lf * ls) < 0.2) return false; }
    return true;
}
static void Search(const std::vector<Vec3>& p, const std::vector<FacetPlane>& cand, size_t n, int k, std::vector<char>& cov, std::vector<int>& pick, std::vector<int>& found, long& budget)
{
    if (!found.empty() || --budget < 0) return;
    size_t first = n; for (size_t i = 0; i < n; i++) if (!cov[i]) { first = i; break; }
    if (first == n) { if (ValidFacets(p, cand, n, pick)) found = pick; return; }
    if ((int)pick.size() >= k) return;
    for (size_t q = 0; q < cand.size() && found.empty(); q++) {
        if (!cand[q].in[first]) continue;
        std::vector<char> c2 = cov; for (size_t i = 0; i < n; i++) if (cand[q].in[i]) c2[i] = 1;
        pick.push_back((int)q); Search(p, cand, n, k, c2, pick, found, budget); pick.pop_back();
    }
}
bool SplitFacets(const std::vector<Vec3>& loop, double tol, int maxFacets, std::vector<std::vector<Vec3> >& facets)
{
    facets.clear();
    std::vector<Vec3> p = loop; if (p.size() > 3 && Len(Sub(p.front(), p.back())) < 1e-3) p.pop_back();
    const size_t n = p.size(); if (n < 4 || maxFacets < 2) return false;
    std::vector<FacetPlane> cand; std::map<std::vector<char>, int> seenIn;
    const size_t step = (std::max)((size_t)1, n / 40);                                  // third point sampled along the loop
    for (size_t i = 0; i < n; i++) {
        const Vec3& a = p[i]; const Vec3& b = p[(i + 1) % n]; Vec3 ab = Sub(b, a); if (Len(ab) < 1e-6) continue;
        for (size_t s = 2; s < n; s += step) {
            const Vec3& c = p[(i + s) % n]; Vec3 ac = Sub(c, a);
            Vec3 nn(ab.y * ac.z - ab.z * ac.y, ab.z * ac.x - ab.x * ac.z, ab.x * ac.y - ab.y * ac.x); double l = Len(nn);
            if (l / Len(ab) < 20 * tol) continue;                                        // c within 20 tol of line ab
            FacetPlane f; f.n = Vec3(nn.x / l, nn.y / l, nn.z / l); f.d = Dot(f.n, a); f.in.assign(n, 0); f.count = 0;
            for (size_t k = 0; k < n; k++) if (std::fabs(Dot(f.n, p[k]) - f.d) <= tol) { f.in[k] = 1; f.count++; }
            if (f.count < 3 || seenIn.count(f.in)) continue;
            seenIn[f.in] = 1; cand.push_back(f);
        }
    }
    std::sort(cand.begin(), cand.end(), [](const FacetPlane& x, const FacetPlane& y) { return x.count > y.count; });   // big facets first
    // exact-cover style search: the first uncovered point must be covered by the next facet; fewest facets first;
    // a candidate set is accepted only when its knuckle lines pair up (Valid)
    std::vector<int> pick, found;
    for (int k = 2; k <= maxFacets && found.empty(); k++) {
        long budget = 200000;
        std::vector<char> cov0(n, 0);
        Search(p, cand, n, k, cov0, pick, found, budget);
    }
    if (found.empty()) return false;
    pick = found;
    std::vector<std::vector<size_t> > idx(pick.size());
    for (size_t f = 0; f < pick.size(); f++) for (size_t k = 0; k < n; k++) if (cand[pick[f]].in[k]) idx[f].push_back(k);
    for (size_t f = 0; f < pick.size(); f++) { std::vector<Vec3> poly; for (size_t m = 0; m < idx[f].size(); m++) poly.push_back(p[idx[f][m]]); facets.push_back(poly); }
    return true;
}

// one SFD panel item: plane (shared) + simplified contour
static bool AddItem(SfdPlan& P, const SfdOptions& O, const std::vector<Vec3>& pts, PlatePlan pl, std::string& why)
{
    std::vector<Vec3> q = pts; if (q.size() > 3 && Len(Sub(q.front(), q.back())) < 1e-3) q.pop_back();
    if (q.size() < 3) { why = "외곽선 점 부족"; return false; }
    Vec3 n, c; for (size_t k = 0; k < q.size(); k++) { const Vec3& a = q[k]; const Vec3& b = q[(k + 1) % q.size()];
        n.x += (a.y - b.y) * (a.z + b.z); n.y += (a.z - b.z) * (a.x + b.x); n.z += (a.x - b.x) * (a.y + b.y); c.x += a.x; c.y += a.y; c.z += a.z; }
    double nl = Len(n); if (nl < 1e-6) { why = "외곽선 퇴화"; return false; }
    n = Vec3(n.x / nl, n.y / nl, n.z / nl); c = Vec3(c.x / q.size(), c.y / q.size(), c.z / q.size());
    double ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);           // canonical sign: largest component > 0
    if ((ax >= ay && ax >= az && n.x < 0) || (ay > ax && ay >= az && n.y < 0) || (az > ax && az > ay && n.z < 0)) n = Vec3(-n.x, -n.y, -n.z);
    char axis = 0;
    if (ax > 1 - O.axisSnap) { n = Vec3(1, 0, 0); axis = 'X'; } else if (ay > 1 - O.axisSnap) { n = Vec3(0, 1, 0); axis = 'Y'; } else if (az > 1 - O.axisSnap) { n = Vec3(0, 0, 1); axis = 'Z'; }
    double d = Dot(n, c);
    if (axis) d = std::floor(d * 10.0 + 0.5) / 10.0;                                    // 0.1 mm
    pl.contour = SimplifyLoop(q, O.contourTol);
    if (pl.contour.size() < 3) { why = "단순화 후 점 부족"; return false; }
    int pi = -1;
    for (size_t k = 0; k < P.planes.size(); k++) { const PlanePlan& pp = P.planes[k];
        if (std::fabs(pp.a * n.x + pp.b * n.y + pp.c * n.z) > 1 - 1e-6 && std::fabs(pp.d - d) <= O.planeTol) { pi = (int)k; break; } }
    if (pi < 0) {
        PlanePlan pp; pp.a = n.x; pp.b = n.y; pp.c = n.z; pp.d = d; pp.uses = 0;
        char b[64]; if (axis) std::snprintf(b, sizeof b, "PL_%c%.0f", axis, d); else std::snprintf(b, sizeof b, "PL_%03d", (int)P.planes.size() + 1);
        pp.name = O.prefix + b; for (size_t k = 0; k < pp.name.size(); k++) if (pp.name[k] == '-') pp.name[k] = 'M';   // Y-1690 -> YM1690
        P.planes.push_back(pp); pi = (int)P.planes.size() - 1;
    }
    P.planes[pi].uses++; pl.plane = pi;
    P.contourPtsIn += (int)q.size(); P.contourPtsOut += (int)pl.contour.size();
    P.plates.push_back(pl);
    return true;
}

// ---------------------------------------------------------------- v04: openings
static int ArcSegs(double r, double ang, double tol)
{
    if (r <= tol) return 1;
    double step = 2.0 * std::acos(1.0 - tol / r); if (step <= 1e-6) step = 1e-6;
    int n = (int)std::ceil(ang / step); return n < 2 ? 2 : n;
}
// arc of radius r around (cx, cy) from angle a0 to a1 (rad, a1 > a0), end point excluded
static void Arc(std::vector<Vec3>& o, double cx, double cy, double r, double a0, double a1, double tol)
{
    int n = ArcSegs(r, a1 - a0, tol);
    double h = (a1 - a0) / n, rr = r + r * (1.0 - std::cos(h / 2)) / 2;          // vertices slightly outside: chord error split +/- (area kept)
    for (int i = 0; i < n; i++) { double a = a0 + h * i; o.push_back(Vec3(cx + rr * std::cos(a), cy + rr * std::sin(a), 0)); }
}
bool HoleOutline2D(const OcxHoleDef& h, double tol, std::vector<Vec3>& o, std::string& why)
{
    const double PI = 3.14159265358979323846; o.clear();
    std::map<std::string, double>::const_iterator it;
    double W = (it = h.dims.find("Width")) != h.dims.end() ? it->second : 0, H = (it = h.dims.find("Height")) != h.dims.end() ? it->second : 0;
    double R = (it = h.dims.find("FilletRadius")) != h.dims.end() ? it->second : 0, D = (it = h.dims.find("Diameter")) != h.dims.end() ? it->second : 0;
    if (tol <= 0) tol = 2.0;
    if (h.type == "ParametricCircle" || h.type == "Circle") {
        if (D <= 0) { why = "지름 없음"; return false; }
        Arc(o, 0, 0, D / 2, 0, 2 * PI, tol); return true;
    }
    if (h.type == "RectangularHole") {
        if (W <= 0 || H <= 0) { why = "폭/높이 없음"; return false; }
        double r = (std::max)(0.0, (std::min)(R, (std::min)(W, H) / 2 - 1e-6)), x = W / 2 - r, y = H / 2 - r;
        if (r < 1e-3) { o.push_back(Vec3(x, y, 0)); o.push_back(Vec3(-x, y, 0)); o.push_back(Vec3(-x, -y, 0)); o.push_back(Vec3(x, -y, 0)); return true; }
        Arc(o, x, y, r, 0, PI / 2, tol); o.push_back(Vec3(x, H / 2, 0));
        Arc(o, -x, y, r, PI / 2, PI, tol); o.push_back(Vec3(-W / 2, y, 0));
        Arc(o, -x, -y, r, PI, 1.5 * PI, tol); o.push_back(Vec3(-x, -H / 2, 0));
        Arc(o, x, -y, r, 1.5 * PI, 2 * PI, tol); o.push_back(Vec3(W / 2, -y, 0));
        // remove exact duplicates produced by Arc start == previous push
        std::vector<Vec3> q; for (size_t i = 0; i < o.size(); i++) if (q.empty() || std::fabs(q.back().x - o[i].x) + std::fabs(q.back().y - o[i].y) > 1e-6) q.push_back(o[i]);
        o.swap(q); return true;
    }
    if (h.type == "SymmetricalHole") {                     // half-circle ends on the short side (Confirmed: plate NetArea, 137 / 148 plates)
        if (W <= 0 || H <= 0) { why = "폭/높이 없음"; return false; }
        if (std::fabs(W - H) < 1e-6) { Arc(o, 0, 0, W / 2, 0, 2 * PI, tol); return true; }
        if (H > W) { double r = W / 2, c = H / 2 - r; Arc(o, 0, c, r, 0, PI, tol); o.push_back(Vec3(-r, c, 0)); Arc(o, 0, -c, r, PI, 2 * PI, tol); o.push_back(Vec3(r, -c, 0)); }
        else       { double r = H / 2, c = W / 2 - r; Arc(o, -c, 0, r, PI / 2, 1.5 * PI, tol); o.push_back(Vec3(-c, -r, 0)); Arc(o, c, 0, r, -PI / 2, PI / 2, tol); o.push_back(Vec3(c, r, 0)); }
        return true;
    }
    if (h.type == "Contour") {                              // corners: chord between the arc end points (fillets <= a few cm)
        std::vector<Vec3> q = h.pts; if (q.size() > 3 && std::fabs(q.front().x - q.back().x) + std::fabs(q.front().y - q.back().y) < 1e-3) q.pop_back();
        if (q.size() < 3) { why = "Contour 점 부족"; return false; }
        for (size_t i = 0; i < q.size(); i++) o.push_back(Vec3(q[i].x, q[i].y, 0));
        return true;
    }
    why = "지원하지 않는 형상 " + h.type; return false;
}
struct Frame2 { Vec3 o, e1, e2; };
static Frame2 PlaneFrame(const PlanePlan& q)
{
    Frame2 f; Vec3 n(q.a, q.b, q.c); f.o = Vec3(n.x * q.d, n.y * q.d, n.z * q.d);
    Vec3 t = std::fabs(n.z) < 0.9 ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
    Vec3 e1(t.y * n.z - t.z * n.y, t.z * n.x - t.x * n.z, t.x * n.y - t.y * n.x); double l = Len(e1); f.e1 = Vec3(e1.x / l, e1.y / l, e1.z / l);
    f.e2 = Vec3(n.y * f.e1.z - n.z * f.e1.y, n.z * f.e1.x - n.x * f.e1.z, n.x * f.e1.y - n.y * f.e1.x);
    return f;
}
struct P2d { double u, v; };
static std::vector<P2d> To2(const Frame2& f, const std::vector<Vec3>& p)
{
    std::vector<P2d> o; for (size_t i = 0; i < p.size(); i++) { Vec3 d = Sub(p[i], f.o); P2d q = { Dot(d, f.e1), Dot(d, f.e2) }; o.push_back(q); } return o;
}
static bool Inside(const std::vector<P2d>& poly, P2d p)
{
    bool in = false;
    for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++)
        if (((poly[i].v > p.v) != (poly[j].v > p.v)) && p.u < (poly[j].u - poly[i].u) * (p.v - poly[i].v) / (poly[j].v - poly[i].v) + poly[i].u) in = !in;
    return in;
}
static double Cr2(P2d a, P2d b, P2d c) { return (b.u - a.u) * (c.v - a.v) - (b.v - a.v) * (c.u - a.u); }
static bool Crosses(const std::vector<P2d>& A, const std::vector<P2d>& B)
{
    for (size_t i = 0; i < A.size(); i++) { P2d a = A[i], b = A[(i + 1) % A.size()];
        for (size_t j = 0; j < B.size(); j++) { P2d c = B[j], d = B[(j + 1) % B.size()];
            double d1 = Cr2(c, d, a), d2 = Cr2(c, d, b), d3 = Cr2(a, b, c), d4 = Cr2(a, b, d);
            if (((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0)) && d1 != 0 && d2 != 0 && d3 != 0 && d4 != 0) return true; } }
    return false;
}
static double Area2(const std::vector<P2d>& p) { double a = 0; for (size_t i = 0; i < p.size(); i++) { const P2d& A = p[i]; const P2d& B = p[(i + 1) % p.size()]; a += A.u * B.v - B.u * A.v; } return a / 2; }
// Greiner-Hormann difference A - B of two simple polygons (B usually convex: an opening that crosses the plate edge).
// Returns false on a degenerate configuration (vertex on edge / collinear overlap) - the caller perturbs B and retries.
struct GhNode { P2d p; int next, prev, nb; bool inter, entry, visited; double alpha; };
static void GhInsert(std::vector<GhNode>& L, int from, GhNode n)
{
    int cur = from, to = L[from].next;                                     // walk the intersections already between from and the next original vertex
    while (to != from && L[to].inter && L[to].alpha < n.alpha) { cur = to; to = L[to].next; }
    n.prev = cur; n.next = to; L.push_back(n); int k = (int)L.size() - 1; L[cur].next = k; L[to].prev = k;
}
static bool PolyDifference(const std::vector<P2d>& A, const std::vector<P2d>& B, std::vector<std::vector<P2d> >& out, bool& degenerate)
{
    out.clear(); degenerate = false;
    std::vector<GhNode> LA, LB;
    for (int k = 0; k < 2; k++) { const std::vector<P2d>& P = k ? B : A; std::vector<GhNode>& L = k ? LB : LA; int n = (int)P.size();
        for (int i = 0; i < n; i++) { GhNode g; g.p = P[i]; g.next = (i + 1) % n; g.prev = (i + n - 1) % n; g.nb = -1; g.inter = g.entry = g.visited = false; g.alpha = 0; L.push_back(g); } }
    const int na = (int)A.size(), nb = (int)B.size(); const double eps = 1e-9; int nInter = 0;
    for (int i = 0; i < na; i++) { P2d a = A[i], b = A[(i + 1) % na];
        for (int j = 0; j < nb; j++) { P2d c = B[j], d = B[(j + 1) % nb];
            double den = (b.u - a.u) * (d.v - c.v) - (b.v - a.v) * (d.u - c.u);
            double ta = ((c.u - a.u) * (d.v - c.v) - (c.v - a.v) * (d.u - c.u)), tb = ((c.u - a.u) * (b.v - a.v) - (c.v - a.v) * (b.u - a.u));
            if (std::fabs(den) < 1e-12) { if (std::fabs(ta) < 1e-9) { degenerate = true; return false; } continue; }   // collinear overlap
            ta /= den; tb /= den;
            if (ta < -eps || ta > 1 + eps || tb < -eps || tb > 1 + eps) continue;
            if (ta < 1e-7 || ta > 1 - 1e-7 || tb < 1e-7 || tb > 1 - 1e-7) { degenerate = true; return false; }
            GhNode x; x.p.u = a.u + ta * (b.u - a.u); x.p.v = a.v + ta * (b.v - a.v); x.inter = true; x.entry = x.visited = false;
            x.alpha = ta; x.nb = -1; GhInsert(LA, i, x); int ia = (int)LA.size() - 1;
            x.alpha = tb; GhInsert(LB, j, x); int ib = (int)LB.size() - 1;
            LA[ia].nb = ib; LB[ib].nb = ia; nInter++;
        } }
    if (nInter == 0) return true;                                                  // caller handles inside / outside cases
    if (nInter % 2) { degenerate = true; return false; }
    // entry flags: A inverted (difference), B as is
    { bool in = Inside(B, A[0]); int k = 0; do { if (LA[k].inter) { LA[k].entry = in; in = !in; } k = LA[k].next; } while (k != 0); }   // inverted: !(!in)
    { bool in = Inside(A, B[0]); int k = 0; do { if (LB[k].inter) { LB[k].entry = !in; in = !in; } k = LB[k].next; } while (k != 0); }
    for (;;) {
        int start = -1; for (size_t k = 0; k < LA.size(); k++) if (LA[k].inter && !LA[k].visited) { start = (int)k; break; }
        if (start < 0) break;
        std::vector<P2d> poly; bool onA = true; int cur = start; int guard = 0;
        do {
            std::vector<GhNode>& L = onA ? LA : LB; std::vector<GhNode>& O = onA ? LB : LA;
            L[cur].visited = true; O[L[cur].nb].visited = true;
            bool fwd = L[cur].entry; poly.push_back(L[cur].p);
            do { cur = fwd ? L[cur].next : L[cur].prev; if (!L[cur].inter) poly.push_back(L[cur].p); } while (!L[cur].inter && ++guard < 100000);
            L[cur].visited = true; cur = L[cur].nb; onA = !onA; O[cur].visited = true;
            if (++guard > 100000) { degenerate = true; return false; }
        } while (!(onA && cur == start));
        if (poly.size() >= 3) out.push_back(poly);
    }
    return true;
}
bool PolygonDifference2D(const std::vector<Vec3>& A, const std::vector<Vec3>& B, std::vector<std::vector<Vec3> >& out)
{
    std::vector<P2d> a, b; for (size_t i = 0; i < A.size(); i++) { P2d p = { A[i].x, A[i].y }; a.push_back(p); }
    for (size_t i = 0; i < B.size(); i++) { P2d p = { B[i].x, B[i].y }; b.push_back(p); }
    std::vector<std::vector<P2d> > r; bool degen = false; out.clear();
    if (!PolyDifference(a, b, r, degen)) return false;
    for (size_t k = 0; k < r.size(); k++) { std::vector<Vec3> q; for (size_t i = 0; i < r[k].size(); i++) q.push_back(Vec3(r[k][i].u, r[k][i].v, 0)); out.push_back(q); }
    return true;
}
static std::vector<Vec3> To3(const Frame2& f, const std::vector<P2d>& p)
{
    std::vector<Vec3> o; for (size_t i = 0; i < p.size(); i++) o.push_back(Vec3(f.o.x + p[i].u * f.e1.x + p[i].v * f.e2.x, f.o.y + p[i].u * f.e1.y + p[i].v * f.e2.y, f.o.z + p[i].u * f.e1.z + p[i].v * f.e2.z));
    return o;
}
// apply one opening to one plate item: 0 = does not touch it, 1 = inner loop, 2 = edge notch, <0 = touches but rejected (why)
static int ApplyOpening(PlatePlan& pl, const PlanePlan& q, const HolePlan& hp, std::string& why)
{
    Frame2 f = PlaneFrame(q);
    std::vector<P2d> outer = To2(f, pl.contour), hole = To2(f, hp.loop);
    size_t nin = 0; for (size_t k = 0; k < hole.size(); k++) if (Inside(outer, hole[k])) nin++;
    bool cross = Crosses(outer, hole);
    if (nin == hole.size() && !cross) {
        for (size_t k = 0; k < pl.holes.size(); k++) { std::vector<P2d> other = To2(f, pl.holes[k].loop);
            if (Crosses(other, hole) || Inside(other, hole[0]) || Inside(hole, other[0])) { why = "같은 판의 다른 Opening과 겹침"; return -1; } }
        pl.holes.push_back(hp); return 1;
    }
    if (nin == 0 && !cross && !Inside(hole, outer[0])) return 0;                          // elsewhere on the panel
    std::vector<std::vector<P2d> > parts; bool degen = false, ok = false; std::vector<P2d> h2 = hole;
    for (int t = 0; t < 4 && !ok; t++) {
        ok = PolyDifference(outer, h2, parts, degen);
        if (!ok) for (size_t k = 0; k < h2.size(); k++) { h2[k].u += 0.0137 * (t + 1); h2[k].v += 0.0071 * (t + 1); }   // < 0.1 mm shift
    }
    if (!ok) { why = "판 가장자리 노치 계산 실패 (겹치는 변)"; return -1; }
    if (parts.empty()) { why = "판 전체를 덮음"; return -1; }
    size_t big = 0; double ab = 0, at = 0;
    for (size_t k = 0; k < parts.size(); k++) { double a = std::fabs(Area2(parts[k])); at += a; if (a > ab) { ab = a; big = k; } }
    for (size_t k = 0; k < pl.holes.size(); k++) { std::vector<P2d> other = To2(f, pl.holes[k].loop);
        if (Crosses(parts[big], other) || !Inside(parts[big], other[0])) { why = "노치가 같은 판의 다른 Opening과 겹침"; return -1; } }
    pl.contour = To3(f, parts[big]);
    if (parts.size() > 1 && at - ab > 1e-3 * at) pl.note += std::string(pl.note.empty() ? "" : "; ") + "노치로 판이 나뉨 — 큰 조각만 생성";
    HolePlan n = hp; n.loop.clear(); n.shape += " (notch)"; pl.notches.push_back(n);
    return 2;
}
static void PlaceOpenings(const OcxModel& M, const CheckResult& R, const SfdOptions& O, SfdPlan& P)
{
    std::map<std::string, const OcxHoleDef*> def; for (size_t i = 0; i < M.holes.size(); i++) def[M.holes[i].id] = &M.holes[i];
    std::map<int, std::vector<size_t> > byPanel; std::map<int, bool> planned;                 // plan items (plates / facets) by OCX panel
    for (size_t k = 0; k < P.plates.size(); k++) if (P.plates[k].kind == kPlate) { byPanel[M.objs[P.plates[k].obj].panel].push_back(k); planned[P.plates[k].obj] = true; }
    std::map<int, std::string> skippedPlate; for (size_t k = 0; k < P.skipped.size(); k++) skippedPlate[P.skipped[k].obj] = P.skipped[k].reason;
    std::map<std::string, std::vector<Vec3> > outlines; std::map<std::string, std::string> outlineWhy;
    const double planeTol = 60.0;                                                          // = Check holePlaneTol default
    for (size_t i = 0; i < M.objs.size(); i++) {
        const OcxObj& o = M.objs[i]; if (o.kind != kHole) continue;
        SkipInfo sk; sk.obj = (int)i; sk.name = o.name;
        int host = R.obj.size() > i ? R.obj[i].hostPlate : -1;
        if (o.panel < 0 || !byPanel.count(o.panel)) {                                       // nothing of this panel in the run
            if (host >= 0 && skippedPlate.count(host)) { sk.reason = "판이 제외됨: " + skippedPlate[host]; P.holeSkipped.push_back(sk); }
            continue;
        }
        std::map<std::string, const OcxHoleDef*>::const_iterator d = def.find(o.holeRef);
        if (d == def.end()) { sk.reason = "Hole2D 정의 없음 (" + o.holeRef + ")"; P.holeSkipped.push_back(sk); continue; }
        if (!o.hasTransform) { sk.reason = "Transformation 없음"; P.holeSkipped.push_back(sk); continue; }
        if (host >= 0 && !planned.count(host)) {
            if (skippedPlate.count(host)) { sk.reason = "판이 제외됨: " + skippedPlate[host]; P.holeSkipped.push_back(sk); }
            continue;                                                                      // host plate filtered out of this run
        }
        if (!outlines.count(d->first)) { std::string why; std::vector<Vec3> ol; if (!HoleOutline2D(*d->second, O.holeTol, ol, why)) ol.clear(); outlines[d->first] = ol; outlineWhy[d->first] = why; }
        const std::vector<Vec3>& ol = outlines[d->first];
        if (ol.size() < 3) { sk.reason = d->second->name + ": " + outlineWhy[d->first]; P.holeSkipped.push_back(sk); continue; }
        double lu = Len(o.u), lv = Len(o.v);
        if (lu < 1e-9 || lv < 1e-9) { sk.reason = "축 방향 없음"; P.holeSkipped.push_back(sk); continue; }
        Vec3 u(o.u.x / lu, o.u.y / lu, o.u.z / lu), v(o.v.x / lv, o.v.y / lv, o.v.z / lv);
        HolePlan hp; hp.obj = (int)i; hp.name = o.name; hp.shape = d->second->name;
        for (size_t k = 0; k < ol.size(); k++) hp.loop.push_back(Vec3(o.origin.x + ol[k].x * u.x + ol[k].y * v.x, o.origin.y + ol[k].x * u.y + ol[k].y * v.y, o.origin.z + ol[k].x * u.z + ol[k].y * v.z));
        // candidates: plan items of the panel whose plane passes near the opening centre (Check host first)
        std::vector<size_t> cand; const std::vector<size_t>& pk = byPanel[o.panel];
        for (int pass = 0; pass < 2; pass++) for (size_t k = 0; k < pk.size(); k++) {
            const PlatePlan& pl = P.plates[pk[k]]; if ((pl.obj == host) != (pass == 0)) continue;
            const PlanePlan& q = P.planes[pl.plane];
            if (std::fabs(q.a * o.origin.x + q.b * o.origin.y + q.c * o.origin.z - q.d) <= planeTol + pl.planarDev) cand.push_back(pk[k]);
        }
        int inner = 0, notch = 0; std::string why;
        for (size_t k = 0; k < cand.size() && !inner; k++) {
            std::string w; int r = ApplyOpening(P.plates[cand[k]], P.planes[P.plates[cand[k]].plane], hp, w);
            if (r == 1) inner++; else if (r == 2) notch++; else if (r < 0 && why.empty()) why = w;
        }
        if (inner) P.nHoles++; else if (notch) P.nNotches++;
        else { sk.reason = d->second->name + ": " + (!why.empty() ? why : cand.empty() ? std::string("Panel의 어느 판 평면에도 없음") : std::string("판 외곽선 밖")); P.holeSkipped.push_back(sk); }
    }
}

SfdPlan PlanSfdPlates(const OcxModel& M, const CheckResult& R, const SfdOptions& O)
{
    SfdPlan P;
    if (!O.setName.empty()) P.setName = O.setName;
    else {
        P.setName = "HWO_OCX_" + (M.vesselName.empty() ? FileStem(M.path) : M.vesselName);
        for (size_t k = 0; k < P.setName.size(); k++) { unsigned char ch = (unsigned char)P.setName[k]; if (!(isalnum(ch) || ch == '_' || ch == '-')) P.setName[k] = '_'; }
    }
    std::map<std::string, std::string> matName; for (size_t i = 0; i < M.materials.size(); i++) matName[M.materials[i].id] = M.materials[i].name;
    int taken = 0;
    for (int pass = 0; pass < 2; pass++)                                                 // plates first, then brackets
    for (size_t i = 0; i < M.objs.size(); i++) {
        const OcxObj& ob = M.objs[i];
        if (ob.kind != (pass == 0 ? kPlate : kBracket)) continue;
        if (ob.kind == kBracket && !O.includeBrackets) continue;
        const OcxPanel* pn = ob.panel >= 0 ? &M.panels[ob.panel] : 0;
        std::string panel = pn ? pn->name : "", desc = pn ? pn->desc : "";
        SkipInfo sk; sk.obj = (int)i; sk.name = ob.name;
        if (!O.descFilter.empty() && desc != O.descFilter) continue;                                 // filtered out: not listed
        if (!O.nameFilter.empty() && panel.find(O.nameFilter) == std::string::npos && ob.name.find(O.nameFilter) == std::string::npos) continue;
        if (O.maxPlates > 0 && taken >= O.maxPlates) { sk.reason = "maxPlates 초과"; P.skipped.push_back(sk); continue; }
        const ObjResult* res = R.obj.size() > i ? &R.obj[i] : 0;
        if (res && res->status == kError) { sk.reason = "검사 ERROR (Check 결과 참조)"; P.skipped.push_back(sk); continue; }
        if (ob.thk <= 0) { sk.reason = "두께 없음"; P.skipped.push_back(sk); continue; }
        PlatePlan pl; pl.obj = (int)i; pl.kind = ob.kind; pl.facet = 0; pl.panelName = panel; pl.ocxName = ob.name; pl.desc = desc; pl.thk = ob.thk; pl.plane = -1; pl.planarDev = res ? res->planarDev : 0;
        pl.sfdName = SfdName(O.prefix, panel, ob.name);
        std::map<std::string, std::string>::const_iterator cm = O.categoryByDesc.find(desc); pl.category = cm != O.categoryByDesc.end() ? cm->second : O.category;
        if (ob.kind == kBracket && !O.bracketCategory.empty()) pl.category = O.bracketCategory;
        std::string mn = matName.count(ob.matRef) ? matName[ob.matRef] : ""; std::map<std::string, std::string>::const_iterator mm = O.materialMap.find(mn);
        pl.material = mm != O.materialMap.end() ? mm->second : "";
        if (res && res->holes && !O.includeOpenings) pl.note = "Opening " + std::to_string(res->holes) + "개 미반영 (옵션 꺼짐)";
        // flat / approximately flat / knuckled / curved
        std::vector<std::vector<Vec3> > facets; bool curved = res && !res->flat;
        if (curved && pl.planarDev <= O.approxTol) {
            pl.note = "근사 평면 (편차 " + Fx(pl.planarDev, 1) + " mm)" + (pl.note.empty() ? "" : "; " + pl.note); curved = false; P.nApprox++;
        }
        if (curved && O.splitKinked && SplitFacets(ob.pts, O.facetTol, O.maxFacets, facets)) {
            size_t before = P.plates.size(); std::string why;
            for (size_t f = 0; f < facets.size(); f++) {
                PlatePlan pf = pl; pf.facet = (int)f + 1; pf.sfdName = pl.sfdName + "_F" + std::to_string(f + 1); pf.planarDev = 0;
                pf.note = "꺾인 판 조각 " + std::to_string(f + 1) + "/" + std::to_string(facets.size()) + (pl.note.empty() ? "" : "; " + pl.note);
                if (!AddItem(P, O, facets[f], pf, why)) break;
            }
            if (P.plates.size() - before == facets.size()) { P.nSplit++; P.nFacets += (int)facets.size(); taken++; P.nPlates++; continue; }
            for (size_t k = before; k < P.plates.size(); k++) P.planes[P.plates[k].plane].uses--;       // undo a partial split
            P.plates.resize(before);
        }
        if (curved && !O.includeCurved) {
            sk.reason = "곡면 판 (평면 편차 " + Fx(pl.planarDev, 1) + " mm, 평면 조각 " + std::to_string(O.maxFacets) + "개로 분할 불가) — 곡면 지원 전까지 제외, includeCurved=1이면 근사 평면";
            P.skipped.push_back(sk); continue;
        }
        if (curved) { pl.note = "곡판 근사 평면 (편차 " + Fx(pl.planarDev, 1) + " mm)" + (pl.note.empty() ? "" : "; " + pl.note); P.nApprox++; }
        std::string why;
        if (!AddItem(P, O, ob.pts, pl, why)) { sk.reason = why; P.skipped.push_back(sk); continue; }
        taken++; if (ob.kind == kBracket) P.nBrackets++; else P.nPlates++;
    }
    // unique SFD names (two OCX plates could map to the same text)
    std::map<std::string, int> seen;
    for (size_t k = 0; k < P.plates.size(); k++) { int& n = seen[P.plates[k].sfdName]; if (n++) P.plates[k].sfdName += "_" + std::to_string(n); }
    // drop planes that ended unused
    std::vector<int> remap(P.planes.size(), -1); std::vector<PlanePlan> kept;
    for (size_t k = 0; k < P.planes.size(); k++) if (P.planes[k].uses > 0) { remap[k] = (int)kept.size(); kept.push_back(P.planes[k]); }
    P.planes.swap(kept); for (size_t k = 0; k < P.plates.size(); k++) P.plates[k].plane = remap[P.plates[k].plane];
    if (O.includeOpenings) PlaceOpenings(M, R, O, P);
    return P;
}

static std::string Csv(const std::string& s)
{
    if (s.find_first_of(",\"\r\n") == std::string::npos) return s;
    std::string o = "\""; for (size_t i = 0; i < s.size(); i++) { if (s[i] == '"') o += "\"\""; else o += s[i]; } return o + "\"";
}
std::string SfdPlan::Csv() const
{
    std::ostringstream s; s << "\xEF\xBB\xBF" << "status,kind,sfd_name,ocx_object,panel,description,category,thickness_mm,material,support_plane,plane_A,plane_B,plane_C,plane_D_mm,contour_points,openings,note\n";
    for (size_t i = 0; i < plates.size(); i++) { const PlatePlan& p = plates[i]; const PlanePlan& q = planes[p.plane];
        s << "PLAN," << (p.kind == kBracket ? "Bracket" : p.facet ? "Facet" : "Plate") << ',' << hwo::ocx::Csv(p.sfdName) << ',' << hwo::ocx::Csv(p.ocxName) << ',' << hwo::ocx::Csv(p.panelName) << ',' << hwo::ocx::Csv(p.desc) << ',' << hwo::ocx::Csv(p.category) << ','
          << Fx(p.thk, 1) << ',' << hwo::ocx::Csv(p.material) << ',' << q.name << ',' << Fx(q.a, 6) << ',' << Fx(q.b, 6) << ',' << Fx(q.c, 6) << ',' << Fx(q.d, 1) << ',' << p.contour.size() << ',' << p.holes.size() + p.notches.size() << ',' << hwo::ocx::Csv(p.note) << '\n'; }
    for (size_t i = 0; i < skipped.size(); i++) s << "SKIP,,," << hwo::ocx::Csv(skipped[i].name) << ",,,,,,,,,,,,," << hwo::ocx::Csv(skipped[i].reason) << '\n';
    for (size_t i = 0; i < holeSkipped.size(); i++) s << "SKIP_OPENING,Opening,," << hwo::ocx::Csv(holeSkipped[i].name) << ",,,,,,,,,,,,," << hwo::ocx::Csv(holeSkipped[i].reason) << '\n';
    return s.str();
}
std::string SfdPlan::Summary() const
{
    std::map<std::string, int> byDesc; for (size_t i = 0; i < plates.size(); i++) byDesc[plates[i].desc]++;
    std::string s = "계획: SFD Panel " + std::to_string(plates.size()) + " (Plate " + std::to_string(nPlates) + " · Bracket " + std::to_string(nBrackets)
        + " · 꺾인 판 " + std::to_string(nSplit) + "→조각 " + std::to_string(nFacets) + " · 근사 평면 " + std::to_string(nApprox) + ") · Opening " + std::to_string(nHoles + nNotches) + " (구멍 " + std::to_string(nHoles) + " · 가장자리 노치 " + std::to_string(nNotches)
        + " · 미반영 " + std::to_string(holeSkipped.size()) + ") · 지지 평면 " + std::to_string(planes.size()) + " · 제외 " + std::to_string(skipped.size())
        + " · 윤곽 점 " + std::to_string(contourPtsIn) + " → " + std::to_string(contourPtsOut) + "\n";
    for (std::map<std::string, int>::const_iterator i = byDesc.begin(); i != byDesc.end(); ++i) s += "  " + (i->first.empty() ? std::string("(Description 없음)") : i->first) + " " + std::to_string(i->second) + "\n";
    return s;
}

} }
