// HWOSchResolver.cpp - scheme panel resolver (port of scheme_core.js resolveAll, REV / IGES branches removed)
//   Every message text is kept identical to the demo so reports read the same in CATIA and in the browser.
#include "HWOSchCore.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <regex>
#include <set>

namespace hwosch {

static const double EPS = 1e-6;
static const double PI = 3.14159265358979323846;

// ================================================================ 2D geometry
static int AxIdx(char a) { return a == 'X' ? 0 : a == 'Y' ? 1 : 2; }
static void AxPair(char plane, char& a, char& b) { if (plane == 'Z') { a = 'X'; b = 'Y'; } else if (plane == 'Y') { a = 'X'; b = 'Z'; } else { a = 'Y'; b = 'Z'; } }
static int AxIndexIn(char plane, char axis) { char a, b; AxPair(plane, a, b); return axis == a ? 0 : axis == b ? 1 : -1; }
static P3 To3(char axis, double c, double u, double v) { char a, b; AxPair(axis, a, b); double o[3] = { 0, 0, 0 }; o[AxIdx(axis)] = c; o[AxIdx(a)] = u; o[AxIdx(b)] = v; return P3{ { o[0], o[1], o[2] } }; }

static ElementPtr LineConst(int k, double c) { auto e = std::make_shared<Element>(); e->kind = Element::Line; if (k == 0) { e->p = { { c, 0 } }; e->d = { { 0, 1 } }; } else { e->p = { { 0, c } }; e->d = { { 1, 0 } }; } return e; }
static ElementPtr Line2(P2 a, P2 b) { auto e = std::make_shared<Element>(); e->kind = Element::Line; e->p = a; e->d = { { b[0] - a[0], b[1] - a[1] } }; return e; }
static bool XLL(P2 p, P2 d, P2 q, P2 e, double& s, double& t) {
    double den = d[0] * e[1] - d[1] * e[0]; if (std::fabs(den) < 1e-12) return false;
    double w0 = q[0] - p[0], w1 = q[1] - p[1]; s = (w0 * e[1] - w1 * e[0]) / den; t = (w0 * d[1] - w1 * d[0]) / den; return true;
}
struct XPt { P2 pt; double ta, tb; };
static std::vector<std::pair<P2, P2> > Segs(const Element& e) {
    std::vector<std::pair<P2, P2> > s;
    if (e.kind == Element::Poly) { for (size_t i = 0; i + 1 < e.pts.size(); ++i) s.push_back({ e.pts[i], e.pts[i + 1] }); }
    else s.push_back({ e.p, P2{ { e.p[0] + e.d[0], e.p[1] + e.d[1] } } });
    return s;
}
static std::vector<XPt> Intersect(const Element& A, const Element& B) {
    std::vector<XPt> out; auto SA = Segs(A), SB = Segs(B);
    for (size_t i = 0; i < SA.size(); ++i) for (size_t j = 0; j < SB.size(); ++j) {
        P2 a0 = SA[i].first, a1 = SA[i].second, b0 = SB[j].first, b1 = SB[j].second; double s, t;
        if (!XLL(a0, P2{ { a1[0] - a0[0], a1[1] - a0[1] } }, b0, P2{ { b1[0] - b0[0], b1[1] - b0[1] } }, s, t)) continue;
        if (A.kind == Element::Poly && (s < -EPS || s > 1 + EPS)) continue;
        if (B.kind == Element::Poly && (t < -EPS || t > 1 + EPS)) continue;
        out.push_back({ P2{ { a0[0] + (a1[0] - a0[0]) * s, a0[1] + (a1[1] - a0[1]) * s } }, A.kind == Element::Poly ? i + s : s, B.kind == Element::Poly ? j + t : t });
    }
    return out;
}
static std::vector<P2> PolyBetween(const Element& e, double t0, double t1) {
    std::vector<P2> out;
    if (t0 < t1) { for (long k = (long)std::floor(t0) + 1; k <= std::ceil(t1) - 1 + 1 + 1e-9; ++k) if (k > t0 + EPS && k < t1 - EPS) out.push_back(e.pts[k]); }
    else { for (long k = (long)std::ceil(t0) - 1; k >= std::floor(t1) + 1 - 1e-9; --k) if (k < t0 - EPS && k > t1 + EPS) out.push_back(e.pts[k]); }
    return out;
}
static double Area(const std::vector<P2>& P) { double s = 0; for (size_t i = 0; i < P.size(); ++i) { const P2& a = P[i]; const P2& b = P[(i + 1) % P.size()]; s += a[0] * b[1] - b[0] * a[1]; } return s / 2; }
static bool Inside(const std::vector<P2>& P, P2 q) {
    bool c = false; for (size_t i = 0, j = P.size() - 1; i < P.size(); j = i++) { const P2& a = P[i]; const P2& b = P[j]; if (((a[1] > q[1]) != (b[1] > q[1])) && q[0] < (b[0] - a[0]) * (q[1] - a[1]) / (b[1] - a[1]) + a[0]) c = !c; } return c;
}
static bool ClipLine(P2 p, P2 d, const std::vector<P2>& P, double& t0, double& t1) {
    std::vector<double> ts;
    for (size_t i = 0; i < P.size(); ++i) { const P2& a = P[i]; const P2& b = P[(i + 1) % P.size()]; double s, t; if (XLL(p, d, a, P2{ { b[0] - a[0], b[1] - a[1] } }, s, t) && t >= -EPS && t <= 1 + EPS) ts.push_back(s); }
    if (ts.size() < 2) return false; t0 = *std::min_element(ts.begin(), ts.end()); t1 = *std::max_element(ts.begin(), ts.end()); return true;
}
static std::vector<std::vector<P2> > SplitPoly(const std::vector<P2>& P, P2 p, P2 d) {
    auto side = [&](P2 q) { return d[0] * (q[1] - p[1]) - d[1] * (q[0] - p[0]); };
    std::vector<P2> L, R;
    for (size_t i = 0; i < P.size(); ++i) {
        P2 a = P[i], b = P[(i + 1) % P.size()]; double sa = side(a), sb = side(b);
        (sa >= 0 ? L : R).push_back(a);
        if ((sa >= 0) != (sb >= 0)) { double t = sa / (sa - sb); P2 q{ { a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t } }; L.push_back(q); R.push_back(q); }
    }
    std::vector<std::vector<P2> > o; for (auto* x : { &L, &R }) if (x->size() >= 3 && std::fabs(Area(*x)) > 1) o.push_back(*x); return o;
}
static std::vector<P2> ArcPts(P2 p0, P2 p1, double r) {
    double R = std::fabs(r), dx = p1[0] - p0[0], dy = p1[1] - p0[1], c = std::hypot(dx, dy);
    if (c < 1e-9 || R < c / 2) return { p1 };
    double h = std::sqrt(std::max(R * R - c * c / 4, 0.0)), mx = (p0[0] + p1[0]) / 2, my = (p0[1] + p1[1]) / 2, nx = -dy / c, ny = dx / c, s = r > 0 ? 1 : -1;
    double cx = mx + s * h * nx, cy = my + s * h * ny, a0 = std::atan2(p0[1] - cy, p0[0] - cx), a1 = std::atan2(p1[1] - cy, p1[0] - cx);
    double da = a1 - a0; while (da > PI) da -= 2 * PI; while (da < -PI) da += 2 * PI;
    int n = std::max(2, (int)std::floor(std::fabs(da) / (4 * PI / 180)) + 1); std::vector<P2> out;
    for (int k = 1; k <= n; ++k) out.push_back(P2{ { cx + R * std::cos(a0 + da * k / n), cy + R * std::sin(a0 + da * k / n) } });
    return out;
}
static bool Truthy(double x) { return x != 0 && !std::isnan(x); }
static std::vector<P2> SlicePoly(const std::vector<P2>& poly, int from, int to1) { int n = (int)poly.size(); int a = std::max(0, std::min(from, n)), b = std::max(0, std::min(to1, n)); return a < b ? std::vector<P2>(poly.begin() + a, poly.begin() + b) : std::vector<P2>(); }
static double D2(P2 a, P2 b) { return std::hypot(a[0] - b[0], a[1] - b[1]); }
static std::string Rnd(double v) { return JsNum(JsRound(v)); }
static std::string Rnd2(P2 q) { return Rnd(q[0]) + "," + Rnd(q[1]); }
static bool StartsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }
static bool Rx(const std::string& s, const char* re) { return std::regex_search(s, std::regex(re)); }
static std::string Slice(const std::string& s, size_t n) {   // JS slice(0, n) on code units (BMP)
    size_t i = 0, cnt = 0; while (i < s.size() && cnt < n) { unsigned char c = s[i]; i += c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; cnt++; } return s.substr(0, std::min(i, s.size()));
}
static std::vector<std::string> FlatExpand(const std::vector<std::string>& v) { std::vector<std::string> o; for (auto& x : v) for (auto& y : Expand(x)) o.push_back(y); return o; }
static std::string Idx(const std::vector<std::string>& v, long i) { return i >= 0 && i < (long)v.size() ? v[i] : std::string("undefined"); }

// ================================================================ approximate hull
struct AHull {
    struct Row { double x, yf, s; };
    std::vector<Row> rows;
    Row At(double x) const {
        if (x <= rows[0].x) return rows[0];
        size_t k = 0; bool f = false; for (; k < rows.size(); ++k) if (rows[k].x >= x) { f = true; break; }
        if (!f) return rows.back();
        const Row& a = rows[k - 1]; const Row& b = rows[k]; double t = (x - a.x) / (b.x - a.x); return Row{ x, a.yf + (b.yf - a.yf) * t, a.s + (b.s - a.s) * t };
    }
    double Z(double x, double y) const { Row r = At(x); double ay = std::fabs(y); return ay <= r.yf ? 0 : (ay - r.yf) * r.s; }
    ElementPtr SectionX(double x) const { Row r = At(x); double Y = 40000; auto e = std::make_shared<Element>(); e->kind = Element::Poly; e->approx = true;
        e->pts = { P2{ { -Y, (Y - r.yf) * r.s } }, P2{ { -r.yf, 0 } }, P2{ { r.yf, 0 } }, P2{ { Y, (Y - r.yf) * r.s } } }; return e; }
    ElementPtr FlatLine(double side) const { auto e = std::make_shared<Element>(); e->kind = Element::Poly; e->approx = true;
        for (double x = rows[0].x - 20000; x <= rows.back().x + 20000; x += 2000) e->pts.push_back(P2{ { x, side * At(x).yf } }); return e; }
};

// ================================================================ slot catalogue (구조_공통_3.7 DETAIL OF SLOT)
static SlotCat SlotCatalog(const Prof& pr) {
    SlotCat c; double D = pr.h, t = Truthy(pr.tw) ? pr.tw : 10, d = (pr.type == "T" || pr.type == "L") ? (Truthy(pr.bf) ? pr.bf : 0) : 0, tf = Truthy(pr.tf) ? pr.tf : 0;
    double R = D < 140 ? 0 : D < 200 ? (pr.type == "BP" ? 35 : 0) : D <= 350 ? 50 : D <= 500 ? 75 : 100, Rp = D < 250 ? 35 : 50;
    double W = d + t + 15, c2 = 15, x0 = -t / 2, depth = D + c2;
    auto arc = [](double cx, double cy, double r, double a0, double a1, int n) { std::vector<P2> o; for (int i = 0; i <= n; ++i) { double a = a0 + (a1 - a0) * i / n; o.push_back(P2{ { cx + r * std::cos(a), cy + r * std::sin(a) } }); } return o; };
    double uR = x0 + W; std::vector<P2> pts;
    if (R > 0) { auto a = arc(x0 - R, R, R, -PI / 2, 0, 5); pts.insert(pts.end(), a.begin(), a.end()); } else pts.push_back(P2{ { x0, 0 } });
    if (pr.type == "T") { double f = (d - t) / 2, xl = x0 - f - Rp / 2;
        pts.push_back(P2{ { x0, D - tf - Rp } }); pts.push_back(P2{ { xl + Rp / 2, D - tf - Rp } }); pts.push_back(P2{ { xl, D - tf - Rp / 2 } }); pts.push_back(P2{ { xl, depth - Rp / 2 } }); pts.push_back(P2{ { xl + Rp / 2, depth } }); }
    else if (pr.type == "L") { pts.push_back(P2{ { x0, depth - Rp } }); pts.push_back(P2{ { x0 + Rp * 0.3, depth - Rp * 0.3 } }); pts.push_back(P2{ { x0 + Rp, depth } }); }
    else pts.push_back(P2{ { x0, depth } });
    double r2 = std::min(2 * Rp, (uR - x0) * 0.45);
    auto a2 = arc(uR - r2, depth - r2, r2, PI / 2, 0, 6); pts.insert(pts.end(), a2.begin(), a2.end()); pts.push_back(P2{ { uR, 0 } });
    c.pts = pts; c.D = D; c.t = t; c.d = d; c.tf = tf; c.R = R; c.Rp = Rp; c.W = W; c.depth = depth; c.uL = pts[0][0]; c.uR = uR; return c;
}

static P3 DirOf(const std::string& sid, bool& ok) {
    static const std::map<std::string, std::pair<char, int> > SIDE = { { "BOT", { 'Z', -1 } }, { "TOP", { 'Z', 1 } }, { "SB", { 'Y', -1 } }, { "PS", { 'Y', 1 } }, { "AFT", { 'X', -1 } }, { "FOR", { 'X', 1 } } };
    auto it = SIDE.find(sid); ok = it != SIDE.end(); P3 o{ { 0, 0, 0 } }; if (ok) o[AxIdx(it->second.first)] = it->second.second; return o;
}

// ================================================================ resolver state
struct PlaneSpec { bool general = false; char axis = 0; double c = 0; P3 n{ { 0, 0, 0 } }, p0{ { 0, 0, 0 } }; };
struct PlaneInfo { char axis = 0; std::string tok, sym, blo; const Statement* pan = nullptr; };
struct Ctx {
    char axis = 0; double c = 0; bool hasPlane = false;
    std::map<std::string, P2> pts;
    OrderedSet assume, approx;
    double side = 1;
    std::vector<P2> poly;
    std::vector<std::string> badPts; bool hasBad = false;
};
struct CrossRes { P2 pt, dir; const Stiff* st = nullptr; bool ghost = false; };

class Resolver {
public:
    Resolver(const Folder& f, const Tables& t, const ResolveOptions& o) : F(f), T(t), opt(o) {
        if (opt.approx.on) {
            std::vector<ApproxRow> rows = opt.approx.rows.empty() ? DefaultApproxRows(T) : opt.approx.rows;
            for (auto& r : rows) AH.rows.push_back(AHull::Row{ T.Fr(r.fr), r.yf, std::tan(r.deg * PI / 180) });
            std::stable_sort(AH.rows.begin(), AH.rows.end(), [](const AHull::Row& a, const AHull::Row& b) { return a.x < b.x; });
            A = true;
        }
    }
    Result Run();
private:
    const Folder& F; const Tables& T; ResolveOptions opt; bool A = false; AHull AH;
    std::vector<std::string> resOrder; std::map<std::string, PanelPtr> res;
    std::vector<std::string> ghostOrder; std::map<std::string, PanelPtr> ghostMap;

    PanelPtr ResGet(const std::string& n) const { auto it = res.find(n); return it == res.end() ? nullptr : it->second; }
    PanelPtr GhostGet(const std::string& n) const { auto it = ghostMap.find(n); return it == ghostMap.end() ? nullptr : it->second; }
    void ResSet(const std::string& n, PanelPtr p) { if (!res.count(n)) resOrder.push_back(n); res[n] = p; }

    bool PlaneOf(const FolderPanel& P, PlaneInfo& pi) const;
    const FolderPanel* Sibling(const std::string& name) const;
    static double SideOfName(const std::string& name) { std::smatch m; if (std::regex_search(name, m, std::regex("^\\d(\\d)\\d-"))) return m[1] == "3" ? -1 : 1; return 1; }
    double Val(const std::string& tok, char axis, const Ctx* ctx) const;
    bool PlaneVal(const FolderPanel& P, char& axis, double& v) const;
    double TtZ() const;
    bool PanelPlane(const std::string& name, Ctx& ctx, PlaneSpec& out, std::string& how) const;
    ElementPtr PlaneLine(const PlaneSpec& pl, const Ctx& ctx) const;
    ElementPtr HullElement(const std::string& nm, Ctx& ctx) const;
    CrossRes CrossPoint(const std::string& name, const std::string& ref, Ctx& ctx) const;
    ElementPtr ElementOf(const std::vector<std::string>& part, Ctx& ctx, std::map<std::string, ElementPtr>& curves) const;
    std::pair<std::string, ElementPtr> Curve(const Statement& st, Ctx& ctx) const;
    struct PtRes { bool isCor = false; double cor = 0; P2 p; };
    std::pair<std::string, PtRes> Point(const Statement& st, Ctx& ctx, std::map<std::string, ElementPtr>& curves) const;
    PanelPtr ResolvePanel(const FolderPanel& P);
};

bool Resolver::PlaneOf(const FolderPanel& P, PlaneInfo& pi) const {
    const Statement* pan = nullptr; for (auto& s : P.sts) if (s.kw == "PAN") { pan = &s; break; }
    if (!pan) return false;
    std::vector<std::string> flat; for (auto& p : pan->parts) flat.insert(flat.end(), p.begin(), p.end());
    Attrs a = ParseAttrs(flat);
    for (char k : { 'X', 'Y', 'Z' }) if (a.has(std::string(1, k))) {
        pi.axis = k; pi.tok = a.first(std::string(1, k)); pi.blo = a.firstOr("BLO", ""); pi.pan = pan; pi.sym = "";
        for (auto& x : a.flags) if (x == "P" || x == "S" || x == "SP" || x == "SBP") { pi.sym = x; break; }
        return true;
    }
    return false;
}

const FolderPanel* Resolver::Sibling(const std::string& name) const {
    static const std::regex re("^(\\d)(\\d)(\\d)-(.*)$"); std::smatch m; if (!std::regex_match(name, m, re)) return nullptr;
    for (auto& k : F.order) { std::smatch n; if (std::regex_match(k, n, re) && n[4] == m[4] && n[1] == m[1] && n[3] == m[3] && n[2] != m[2]) return &F.panels.at(k); }
    return nullptr;
}

double Resolver::Val(const std::string& tok0, char axis, const Ctx* ctx) const {
    std::string tok = Trim(tok0); static const std::regex re("^(FR|LP|P)(-?[\\d.]+)([+-][\\d.]+)?$"); std::smatch m;
    if (!std::regex_match(tok, m, re)) { if (std::regex_match(tok, std::regex("^[-+]?[\\d.]+$"))) return JsNumber(tok); throw SchErr("값 '" + tok + "' 해석 불가"); }
    double off = m[3].matched ? JsNumber(m[3]) : 0;
    if (m[1] == "FR") return T.Fr(std::string(m[2])) + off;
    if (m[1] == "LP") return T.Lp(std::string(m[2]), axis) + off;
    if (!ctx) throw SchErr("점 P" + std::string(m[2]) + " 미해석");
    auto it = ctx->pts.find(m[2]); if (it == ctx->pts.end()) throw SchErr("점 P" + std::string(m[2]) + " 미해석");
    int k = AxIndexIn(ctx->axis, axis); if (k < 0) throw SchErr("P" + std::string(m[2]) + "의 " + std::string(1, axis) + " 성분");
    return it->second[k] + off;
}
bool Resolver::PlaneVal(const FolderPanel& P, char& axis, double& v) const { PlaneInfo pi; if (!PlaneOf(P, pi)) return false; axis = pi.axis; v = Val(pi.tok, pi.axis, nullptr); return true; }
double Resolver::TtZ() const {
    for (auto& k : F.order) if (std::regex_search(k, std::regex("TT\\dA$"))) { char a; double v; if (PlaneVal(F.panels.at(k), a, v) && a == 'Z') return v; }
    return 3000;
}

bool Resolver::PanelPlane(const std::string& name, Ctx& ctx, PlaneSpec& out, std::string& how) const {
    const FolderPanel* P = F.Get(name);
    if (P) { char a; double v; if (!PlaneVal(*P, a, v)) throw SchErr("Cannot read properties of null (reading 'n')"); out.axis = a; out.c = v; how = "scheme"; return true; }
    const FolderPanel* s = Sibling(name);
    if (s) { char a; double v; if (PlaneVal(*s, a, v)) { if (a == 'Y') v = -v;
        ctx.assume.add("'" + name + "' scheme 없음 → '" + s->name + "'의 대칭(" + std::string(1, a) + "=" + JsNum(JsNumber(JsFixed(v, 1))) + ")으로 가정");
        out.axis = a; out.c = v; how = "sibling"; return true; } }
    if (A) {
        double side = SideOfName(name); std::smatch m;
        if (std::regex_search(name, m, std::regex("GR(\\d+)[A-Z]*$"))) { double y = side * T.Lp(JsNumber(m[1]), 'Y');
            ctx.approx.add("'" + name + "' 없음 → 이름 규칙 GR" + std::string(m[1]) + " = Y LP" + std::string(m[1]) + " (" + Rnd(y) + ")"); out.axis = 'Y'; out.c = y; how = "rule"; return true; }
        if (std::regex_search(name, std::regex("TT(\\d)B$"))) { double z0 = TtZ(), y0 = opt.approx.ttY0, k = std::tan(opt.approx.ttDeg * PI / 180);
            ctx.approx.add("'" + name + "' 없음 → 바깥쪽 Tank top: Y " + JsNum(y0) + "에서 Z " + JsNum(z0) + ", 바깥으로 " + JsNum(opt.approx.ttDeg) + "° 상승하는 경사면");
            out.general = true; out.n = P3{ { 0, -side * k, 1 } }; out.p0 = P3{ { 0, side * y0, z0 } }; how = "rule"; return true; }
    }
    return false;
}

ElementPtr Resolver::PlaneLine(const PlaneSpec& pl, const Ctx& ctx) const {
    char ua, va; AxPair(ctx.axis, ua, va);
    if (!pl.general) { if (pl.axis == ctx.axis) return nullptr; int k = AxIndexIn(ctx.axis, pl.axis); return LineConst(k, pl.c); }
    int iu = AxIdx(ua), iv = AxIdx(va), iA = AxIdx(ctx.axis); const P3& n = pl.n;
    double rhs = n[0] * pl.p0[0] + n[1] * pl.p0[1] + n[2] * pl.p0[2] - n[iA] * ctx.c, a = n[iu], b = n[iv];
    if (std::fabs(a) < 1e-12 && std::fabs(b) < 1e-12) return nullptr;
    auto e = std::make_shared<Element>(); e->kind = Element::Line;
    e->p = std::fabs(a) > std::fabs(b) ? P2{ { rhs / a, 0 } } : P2{ { 0, rhs / b } }; e->d = P2{ { -b, a } }; return e;
}

ElementPtr Resolver::HullElement(const std::string& nm, Ctx& ctx) const {
    if (A && ctx.axis == 'X') { AHull::Row r = AH.At(ctx.c);
        ctx.approx.add("선체 경계 '" + nm + "' = 근사 선체 단면 (평저 반폭 " + Rnd(r.yf) + " · 상승 " + JsFixed(std::atan(r.s) * 180 / PI, 1) + "°)");
        auto e = AH.SectionX(ctx.c); e->ref = nm + " (근사)"; e->hasRef = true; return e; }
    if (A && ctx.axis == 'Z' && std::fabs(ctx.c) < 1) { ctx.approx.add("선체 곡선 '" + nm + "' = 근사 평저 끝선 (Y = 평저 반폭)"); auto e = AH.FlatLine(ctx.side); e->ref = nm + " (근사)"; e->hasRef = true; return e; }
    throw SchErr("선체 곡면 '" + nm + "' (IGES 없음)");
}

CrossRes Resolver::CrossPoint(const std::string& name, const std::string& ref, Ctx& ctx) const {
    int iA = AxIdx(ctx.axis); char ua, va; AxPair(ctx.axis, ua, va); int iu = AxIdx(ua), iv = AxIdx(va);
    CrossRes out;
    if (name == "DMHULL" || StartsWith(name, "DMS")) {
        std::smatch m; if (!std::regex_match(ref, m, std::regex("^L(\\d+)$"))) throw SchErr("선체 참조 " + ref);
        double lp = JsNumber(m[1]) / 10, y = ctx.side * T.Lp(lp, 'Y');
        if (ctx.axis != 'X') throw SchErr("선체 Longi 교차(X 평면만)");
        if (!A) throw SchErr("선체 Longi " + ref + " (IGES 범위 밖)");
        double z = AH.Z(ctx.c, y);
        ctx.approx.add("선체 Longi L" + std::string(m[1]) + " = Y LP" + JsNum(lp) + " (" + Rnd(y) + ") · 근사 선체 위");
        out.pt = P2{ { y, z } }; out.dir = P2{ { 0, 1 } }; return out;
    }
    PanelPtr r = ResGet(name); if (!r) r = GhostGet(name);
    if (r && r->status != "need") {
        if (r->ghost) { std::smatch m; std::string a0 = r->assume.empty() ? "" : r->assume[0];
            if (!std::regex_search(a0, m, std::regex("'([^']+)'를"))) throw SchErr("Cannot read properties of null (reading '1')");
            ctx.assume.add("'" + name + "' scheme 없음 → '" + std::string(m[1]) + "' 대칭 형상의 보강재 사용"); }
        const Stiff* st = nullptr;
        for (auto& s : r->stiffs) if (s.name == ref) { st = &s; break; }
        if (!st && StartsWith(ref, "SL")) { std::string tail = ref.substr(2), alt = "LP" + JsNum(ctx.side * JsNumber(tail));
            for (auto& s : r->stiffs) if (s.hasTok && !s.tok.empty() && (s.tok == "LP" + tail || s.tok == alt)) { st = &s; break; } }
        if (st) { const P3& a = st->a; const P3& b = st->b;
            if (std::fabs(b[iA] - a[iA]) > 1e-9) { double f = (ctx.c - a[iA]) / (b[iA] - a[iA]); P3 p{ { a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f } };
                if (f > -0.05 && f < 1.05) { out.pt = P2{ { p[iu], p[iv] } }; out.dir = P2{ { st->down[iu], st->down[iv] } }; out.st = st; out.ghost = r->ghost; return out; } } }
    }
    PlaneSpec pp; std::string how; if (!PanelPlane(name, ctx, pp, how)) throw SchErr("패널 '" + name + "' 없음");
    ElementPtr ln = PlaneLine(pp, ctx); if (!ln) throw SchErr("'" + name + "' 평면 평행");
    std::smatch m; if (!std::regex_match(ref, m, std::regex("^(?:ST|SL)(-?\\d+)$"))) throw SchErr("참조 " + ref);
    if (!A) throw SchErr("'" + name + "' " + ref + " 위치 모름");
    double yR = T.Lp(JsNumber(m[1]), 'Y'); int ky = AxIndexIn(ctx.axis, 'Y'); if (ky < 0) throw SchErr("'" + name + "' " + ref + ": Y 축 없음");
    ElementPtr rl = LineConst(ky, yR); double s, t; if (!XLL(ln->p, ln->d, rl->p, rl->d, s, t)) throw SchErr(ref + " 교점 없음");
    ctx.approx.add("'" + name + "' " + ref + " = Y LP" + std::string(m[1]) + " (" + Rnd(yR) + ", 이름 규칙)");
    out.pt = P2{ { ln->p[0] + ln->d[0] * s, ln->p[1] + ln->d[1] * s } }; out.dir = ky == 0 ? P2{ { 0, 1 } } : P2{ { 1, 0 } }; return out;
}

static std::string Join(const std::vector<std::string>& v, const char* sep) { std::string o; for (size_t i = 0; i < v.size(); ++i) { if (i) o += sep; o += v[i]; } return o; }
static const std::string* FindQuoted(const std::vector<std::string>& v) { for (auto& x : v) if (!x.empty() && x[0] == '\'') return &x; return nullptr; }
static bool Has(const std::vector<std::string>& v, const char* s) { return std::find(v.begin(), v.end(), std::string(s)) != v.end(); }

ElementPtr Resolver::ElementOf(const std::vector<std::string>& part, Ctx& ctx, std::map<std::string, ElementPtr>& curves) const {
    Attrs d = ParseAttrs(part); char a, b; AxPair(ctx.axis, a, b);
    if (d.has("SUR")) return HullElement(Unq(d.first("SUR")), ctx);
    const std::string* q = FindQuoted(d.flags);
    if (Has(d.flags, "CRO")) {
        std::string nm = q ? Upper(Unq(*q)) : ""; std::string ref; bool hasRef = false;
        for (auto& x : d.flags) if (Rx(x, "^(ST|SL|L)-?\\d")) { ref = x; hasRef = true; break; }
        if (nm.empty() || !hasRef) throw SchErr("교차 경계 형식 (" + Join(part, ",") + ")");
        try { CrossRes c = CrossPoint(nm, ref, ctx); auto e = std::make_shared<Element>(); e->kind = Element::Line; e->p = c.pt; e->d = c.dir; e->ref = "CRO " + nm + " " + ref; e->hasRef = true; return e; }
        catch (const SchErr& er) { throw SchErr("교차 보강재 경계 " + nm + " " + ref + ": " + er.what()); }
    }
    if (q) {
        std::string nm = Upper(Unq(*q));
        auto it = curves.find(nm);
        if (it != curves.end() && it->second) { if (it->second->skip) return it->second; if (it->second->hasErr) throw SchErr("곡선 '" + nm + "': " + it->second->err); return it->second; }
        if (nm == "DMHULL" || Rx(nm, "^DMS\\d")) return HullElement(nm, ctx);
        PlaneSpec pp; std::string how; if (!PanelPlane(nm, ctx, pp, how)) throw SchErr("패널/곡선 '" + nm + "' 없음");
        ElementPtr ln = PlaneLine(pp, ctx); if (!ln) throw SchErr("'" + nm + "'이 같은 방향 평면");
        ln->ref = nm + (how == "rule" ? " (근사)" : ""); ln->hasRef = true; return ln;
    }
    std::string sa(1, a), sb(1, b);
    if (d.has(sa + "T") || d.has(sb + "T")) {
        P2 p0{ { Val(d.first(sa), a, &ctx), Val(d.first(sb), b, &ctx) } };
        P2 p1{ { Val(d.has(sa + "T") ? d.first(sa + "T") : d.first(sa), a, &ctx), Val(d.has(sb + "T") ? d.first(sb + "T") : d.first(sb), b, &ctx) } };
        return Line2(p0, p1);
    }
    if (d.has(sa + "1") && d.has(sa + "2")) { P2 q0{ { Val(d.first(sa + "1"), a, &ctx), Val(d.first(sb + "1"), b, &ctx) } }; P2 q1{ { Val(d.first(sa + "2"), a, &ctx), Val(d.first(sb + "2"), b, &ctx) } }; return Line2(q0, q1); }
    if (d.has(sa) && !d.has(sb)) return LineConst(0, Val(d.first(sa), a, &ctx));
    if (d.has(sb) && !d.has(sa)) return LineConst(1, Val(d.first(sb), b, &ctx));
    throw SchErr("경계 요소 해석 불가 (" + Join(part, ",") + ")");
}

std::pair<std::string, ElementPtr> Resolver::Curve(const Statement& st, Ctx& ctx) const {
    const auto& parts = st.parts; const std::string* qq = parts.empty() ? nullptr : FindQuoted(parts[0]);
    std::string nm = Upper(Unq(qq ? *qq : std::string("'?'")));
    try {
        if (!parts.empty() && (Has(parts[0], "YZ") || Has(parts[0], "XY") || Has(parts[0], "XZ"))) {
            auto e = std::make_shared<Element>(); e->kind = Element::Poly;
            for (size_t k = 0; k < parts.size(); ++k) {
                std::vector<std::string> nums; for (auto& x : parts[k]) if (Rx(x, "^R?-?[\\d.]+$")) nums.push_back(x);
                if (k == 0) { if (nums.size() < 2) throw SchErr("Cannot read properties of undefined"); e->pts.push_back(P2{ { JsNumber(nums[nums.size() - 2]), JsNumber(nums[nums.size() - 1]) } }); continue; }
                if (nums.size() < 3) throw SchErr("Cannot read properties of undefined (reading '0')");
                std::string kind = nums[0]; P2 q{ { JsNumber(nums[1]), JsNumber(nums[2]) } };
                if (kind[0] == 'R') { auto ap = ArcPts(e->pts.back(), q, JsNumber(kind.substr(1))); e->pts.insert(e->pts.end(), ap.begin(), ap.end()); } else e->pts.push_back(q);
            }
            return { nm, e };
        }
        if (parts.size() == 1) { std::vector<std::string> p0; for (auto& x : parts[0]) if (x.empty() || x[0] != '\'') p0.push_back(x);
            std::map<std::string, ElementPtr> none; auto e = ElementOf(p0, ctx, none); e->ref = nm; e->hasRef = true; return { nm, e }; }
        if (A) {
            try { std::vector<std::string> p0; for (auto& x : parts[0]) if (!(x.size() && x[0] == '\'') && !Rx(x, "^(COL|LTY)=") && x != "REV") p0.push_back(x);
                Attrs d0 = ParseAttrs(p0); char a, b; AxPair(ctx.axis, a, b); int cnt = 0; for (auto& kv : d0.d) if (kv.first == std::string(1, a) || kv.first == std::string(1, b)) cnt++;
                if (cnt == 1 && parts.size() >= 4) { std::map<std::string, ElementPtr> none; auto e = ElementOf(p0, ctx, none); e->ref = nm + " (근사: 첫 구간)"; e->hasRef = true;
                    ctx.approx.add("곡선 '" + nm + "'(" + JsNum((double)parts.size()) + "구간) → 첫 구간 직선으로 근사"); return { nm, e }; } }
            catch (const SchErr&) { }
            auto e = std::make_shared<Element>(); e->skip = true; e->hasErr = true; e->err = "여러 구간 곡선"; e->ref = nm; e->hasRef = true; return { nm, e };
        }
        throw SchErr("여러 구간 곡선(패널·점 기준)");
    }
    catch (const SchErr& er) {
        auto e = std::make_shared<Element>(); e->hasErr = true; e->err = er.what(); if (A) { e->skip = true; e->ref = nm; e->hasRef = true; } return { nm, e };
    }
}

std::pair<std::string, Resolver::PtRes> Resolver::Point(const Statement& st, Ctx& ctx, std::map<std::string, ElementPtr>& curves) const {
    Attrs d = ParseAttrs(st.parts.empty() ? std::vector<std::string>() : st.parts[0]); std::string no = d.firstOr("NO", "?"); char ax0, ax1; AxPair(ctx.axis, ax0, ax1);
    auto offs = [&](P2 p) { P2 o = p; if (d.has("DU")) o[0] += JsNumber(d.first("DU")); if (d.has("DV")) o[1] += JsNumber(d.first("DV"));
        char axs[2] = { ax0, ax1 }; for (int k = 0; k < 2; ++k) { std::string key = std::string("D") + axs[k]; if (d.has(key)) o[k] += JsNumber(d.first(key)); } return o; };
    PtRes r;
    if (Has(d.flags, "CRO")) {
        const std::string* q = FindQuoted(d.flags); std::string ref; bool hasRef = false; for (auto& x : d.flags) if (Rx(x, "^(ST|SL|L)-?\\d")) { ref = x; hasRef = true; break; }
        if (!q || !hasRef) throw SchErr("P" + no + ": 교차점 형식");
        try { r.p = offs(CrossPoint(Upper(Unq(*q)), ref, ctx).pt); return { no, r }; }
        catch (const SchErr& e) { throw SchErr("P" + no + ": 교차점(CRO) " + Unq(*q) + " " + ref + " — " + e.what()); }
    }
    if (d.has("COR")) { r.isCor = true; r.cor = JsNumber(d.first("COR")); return { no, r }; }
    if (Has(d.flags, "INT") && st.parts.size() > 1) {
        std::vector<std::string> p0; for (auto& x : st.parts[0]) if (!Rx(x, "^(NO|SID|DY|DV|DU|DZ|M1|M2)=") && x != "INT" && x != "REF" && !Rx(x, "^(TOP|BOT|PS|SB|DIS)$")) p0.push_back(x);
        ElementPtr e1 = ElementOf(p0, ctx, curves); if (e1->skip) throw SchErr("P" + no + ": 곡선 생략됨");
        Attrs d2 = ParseAttrs(st.parts[1]); ElementPtr e2;
        std::string k0 = std::string(1, ax0) + "2", k1 = std::string(1, ax1) + "2";
        if (d2.has(k0) || d2.has(k1)) { int k = d2.has(k0) ? 0 : 1; char ak = k == 0 ? ax0 : ax1; e2 = LineConst(k, Val(d2.first(std::string(1, ak) + "2"), ak, &ctx)); }
        else { std::vector<std::string> p1; for (auto& x : st.parts[1]) if (!Rx(x, "^(SID|SI2|M1|M2)=")) p1.push_back(x); e2 = ElementOf(p1, ctx, curves); if (e2->skip) throw SchErr("P" + no + ": 곡선 생략됨"); }
        auto x = Intersect(*e1, *e2);
        if (x.empty()) throw SchErr("P" + no + ": 교점 없음");
        r.p = offs(x[0].pt); return { no, r };
    }
    throw SchErr("P" + no + ": 형식 미지원");
}

// ================================================================ panel
PanelPtr Resolver::ResolvePanel(const FolderPanel& P) {
    auto out = std::make_shared<Panel>(); out->name = P.name; out->file = P.file; out->status = "need";
    Ctx ctx; PlaneInfo pl;
    auto fin = [&]() { out->assume = ctx.assume.v; out->approx = ctx.approx.v; return out; };
    auto uniqWhy = [&]() { OrderedSet s; for (auto& w : out->why) s.add(w); out->why = s.v; };
    if (!PlaneOf(P, pl)) { out->why.push_back("PAN에 지지 평면 없음"); return out; }
    static const std::map<std::string, std::string> SYM = { { "P", "좌현" }, { "S", "우현" }, { "SBP", "양현 대칭" }, { "SP", "중심선" } };
    out->sym = SYM.count(pl.sym) ? SYM.at(pl.sym) : pl.sym; out->pan = pl.pan->raw; ctx.side = pl.sym == "S" ? -1 : 1;
    try { ctx.axis = pl.axis; ctx.c = Val(pl.tok, pl.axis, nullptr); ctx.hasPlane = true; }
    catch (const SchErr& e) { out->why.push_back(e.what()); return out; }
    out->hasPlane = true; out->planeAxis = ctx.axis; out->planeVal = ctx.c;
    char ax0, ax1; AxPair(ctx.axis, ax0, ax1); const std::string sa0(1, ax0), sa1(1, ax1);
    std::map<std::string, ElementPtr> curves; std::vector<std::string> curveOrder;
    auto setCurve = [&](const std::string& n, ElementPtr e) { if (!curves.count(n)) curveOrder.push_back(n); curves[n] = e; };
    const Statement* bou = nullptr; std::vector<std::pair<std::string, double> > deferredPts;
    for (auto& st : P.sts) {
        try {
            if (st.kw == "CUR") { auto r = Curve(st, ctx); setCurve(r.first, r.second); }
            else if (st.kw == "POI") { auto r = Point(st, ctx, curves); if (r.second.isCor && r.second.cor) deferredPts.push_back({ r.first, r.second.cor }); else if (r.second.isCor) ctx.pts[r.first] = P2{ { NAN, NAN } }; else ctx.pts[r.first] = r.second.p; }
            else if (st.kw == "BOU") bou = &st;
        }
        catch (const SchErr& e) { if (st.kw == "POI") { ctx.badPts.push_back(e.what()); ctx.hasBad = true; } }
        if (st.kw == "BOU") break;
    }
    if (!bou) { out->why.push_back("BOU 없음"); return fin(); }
    for (auto& st : P.sts) { if (st.kw == "BOU") break; if (st.kw == "CUR") { const std::string* qq = st.parts.empty() ? nullptr : FindQuoted(st.parts[0]); std::string nm = Upper(Unq(qq ? *qq : std::string("'?'")));
        auto it = curves.find(nm); if (it != curves.end() && (it->second->hasErr || it->second->skip)) { auto r = Curve(st, ctx); setCurve(r.first, r.second); } } }
    std::vector<ElementPtr> els;
    for (size_t idx = 0; idx < bou->parts.size(); ++idx) {
        try { ElementPtr e = ElementOf(bou->parts[idx], ctx, curves); e->idx = (int)idx;
            if (e->skip) { out->notes.push_back("경계 " + JsNum((double)idx + 1) + "번 '" + e->ref + "' 생략 (근사: 인접 경계를 바로 연결)"); continue; }
            els.push_back(e); }
        catch (const SchErr& e) { out->why.push_back(e.what()); }
    }
    if (!out->why.empty()) {
        if (ctx.hasBad) out->why.insert(out->why.end(), ctx.badPts.begin(), ctx.badPts.end());
        for (auto& k : curveOrder) { auto& c = curves[k]; if (c->skip || c->hasErr) out->why.push_back("곡선 '" + k + "': " + (c->hasErr && !c->err.empty() ? c->err : std::string("생략"))); }
        uniqWhy(); return fin();
    }
    // polygon v_i = e_i x e_{i+1}
    int n = 0; std::vector<XPt> V;
    for (;;) {
        n = (int)els.size(); V.clear(); bool merged = false, fail = false;
        for (int i = 0; i < n; ++i) {
            const Element& a = *els[i]; const Element& b = *els[(i + 1) % n]; auto x = Intersect(a, b);
            if (x.empty() && A && a.kind == Element::Line && b.kind == Element::Line && std::fabs(a.d[0] * b.d[1] - a.d[1] * b.d[0]) < 1e-9 * std::hypot(a.d[0], a.d[1]) * std::hypot(b.d[0], b.d[1])
                && std::fabs((b.p[0] - a.p[0]) * a.d[1] - (b.p[1] - a.p[1]) * a.d[0]) < 1e-3 * std::hypot(a.d[0], a.d[1])) {
                out->notes.push_back("경계 " + JsNum(a.idx + 1.0) + "·" + JsNum(b.idx + 1.0) + " 같은 평면 (" + (a.hasRef ? a.ref : "") + " · " + (b.hasRef ? b.ref : "") + ") → 하나로 합침" + (A ? " (근사)" : ""));
                els.erase(els.begin() + (i + 1) % n); merged = true; break; }
            if (x.empty()) { std::vector<std::string> rr; if (a.hasRef && !a.ref.empty()) rr.push_back(a.ref); if (b.hasRef && !b.ref.empty()) rr.push_back(b.ref);
                out->why.push_back("경계 " + JsNum(a.idx + 1.0) + "·" + JsNum(b.idx + 1.0) + " 교점 없음" + (rr.empty() ? "" : " (" + Join(rr, " · ") + ")")); fail = true; break; }
            XPt best = x[0];
            if (x.size() > 1 && !V.empty()) { P2 pv = V.back().pt; best = x[0]; for (size_t k = 1; k < x.size(); ++k) best = D2(x[k].pt, pv) > D2(best.pt, pv) ? best : x[k]; }
            V.push_back(best);
        }
        if (fail) return fin();
        if (!merged) break;
    }
    std::vector<P2> poly; struct Edge { int from = 0, to = 0, i = 0; ElementPtr el; }; std::map<int, Edge> edges;
    for (int i = 0; i < n; ++i) {
        ElementPtr e = els[i]; const XPt& vin = V[(i - 1 + n) % n]; const XPt& vout = V[i]; int start = (int)poly.size();
        poly.push_back(vin.pt);
        if (e->kind == Element::Poly) { auto pb = PolyBetween(*e, vin.tb, vout.ta); poly.insert(poly.end(), pb.begin(), pb.end()); }
        Edge ed; ed.from = start; ed.el = e; ed.i = i; edges[e->idx] = ed;
    }
    for (auto& kv : edges) { int to = (int)poly.size(); for (auto& o : edges) if (o.second.i == kv.second.i + 1) { to = o.second.from; break; } kv.second.to = to; }
    for (int i = (int)poly.size() - 1; i > 0; --i) if (D2(poly[i], poly[i - 1]) < 0.5) { poly.erase(poly.begin() + i); for (auto& kv : edges) { if (kv.second.from >= i) kv.second.from--; if (kv.second.to >= i) kv.second.to--; } }
    if (std::fabs(Area(poly)) < 10) { out->why.push_back("경계 다각형 면적 0"); return fin(); }
    auto vAt = [&](double c, P2& pt) { long k = (long)c; if (c != k || k - 1 < 0 || k - 1 >= (long)V.size()) return false; long j = ((k - 2 + n) % n + n) % n; long jj = (k - 2 + n) % n; if (jj < 0) return false; pt = V[j].pt; return true; };
    for (auto& dp : deferredPts) { P2 pt; if (vAt(dp.second, pt)) ctx.pts[dp.first] = pt; }
    ctx.poly = poly;
    { bool after = false; for (auto& st : P.sts) { if (st.kw == "BOU") { after = true; continue; } if (!after || st.kw != "POI") continue;
        try { auto r = Point(st, ctx, curves); if (r.second.isCor) { P2 pt; if (r.second.cor && vAt(r.second.cor, pt)) ctx.pts[r.first] = pt; } else ctx.pts[r.first] = r.second.p; }
        catch (const SchErr& e) { out->notes.push_back(e.what()); } } }
    out->boundary.has = true; out->boundary.src = bou->raw; out->boundary.poly = poly; out->boundary.n = (int)els.size();
    bool okd; P3 pn = DirOf(ctx.axis == 'X' ? "FOR" : ctx.axis == 'Y' ? "PS" : "TOP", okd);
    char PA = ctx.axis; double PC = ctx.c;
    auto to3 = [&](P2 q) { return To3(PA, PC, q[0], q[1]); };

    // ---- seams -> pieces
    std::vector<std::vector<P2> > pieces = { poly };
    for (auto& st : P.sts) { if (st.kw != "SEA") continue;
        Attrs d = ParseAttrs(st.parts.empty() ? std::vector<std::string>() : st.parts[0]); bool done = false;
        for (int k = 0; k < 2 && !done; ++k) {
            std::string a(1, k == 0 ? ax0 : ax1); if (!d.has(a) || d.has(a + "T")) continue;
            for (auto& tok : *d.get(a)) for (auto& t : Expand(tok)) {
                double c; try { c = Val(t, a[0], &ctx); } catch (const SchErr& e) { out->notes.push_back("Seam " + t + ": " + e.what()); continue; }
                ElementPtr ln = LineConst(k, c); double t0, t1; if (!ClipLine(ln->p, ln->d, poly, t0, t1)) continue;
                P2 A2{ { ln->p[0] + ln->d[0] * t0, ln->p[1] + ln->d[1] * t0 } }, B{ { ln->p[0] + ln->d[0] * t1, ln->p[1] + ln->d[1] * t1 } };
                Seam sm; sm.a = to3(A2); sm.b = to3(B); sm.src = st.raw; sm.res = a + "=" + Rnd(c); out->seams.push_back(sm);
                std::vector<std::vector<P2> > np; for (auto& pc : pieces) { auto sp = SplitPoly(pc, ln->p, ln->d); np.insert(np.end(), sp.begin(), sp.end()); } pieces = np; done = true;
            }
        }
        if (!done) out->notes.push_back("Seam 미표시 (곡선·점·경계 평행 기준): " + Slice(st.raw, 60));
    }
    // ---- plates
    std::set<size_t> usedPieces;
    for (auto& st : P.sts) { if (st.kw != "PLA") continue;
        Attrs d = ParseAttrs(st.parts.empty() ? std::vector<std::string>() : st.parts[0]);
        if (!d.has("MAT")) throw SchErr("Cannot read properties of undefined (reading 'map')");
        std::vector<double> mat; for (auto& m : *d.get("MAT")) mat.push_back(JsNumber(m));
        std::vector<std::string> poss; { std::vector<std::string> src = d.has("POS") ? *d.get("POS") : std::vector<std::string>{ "?" };
            for (auto x : src) { if (!x.empty() && x.back() == ':') x.pop_back(); for (auto& y : Expand(x)) poss.push_back(y); } }
        std::vector<P2> pts; bool hasNull = false;
        try {
            if (d.has("U") && d.has("V")) { auto U = FlatExpand(*d.get("U")), Vv = FlatExpand(*d.get("V")); pts.push_back(P2{ { Val(Idx(U, 0), ax0, &ctx), Val(Idx(Vv, 0), ax1, &ctx) } }); }
            else if (d.has(sa0) && d.has(sa1)) { auto A1 = FlatExpand(*d.get(sa0)), B = FlatExpand(*d.get(sa1)); size_t m = std::max(A1.size(), B.size());
                for (size_t i = 0; i < m; ++i) pts.push_back(P2{ { Val(A1[std::min(i, A1.size() - 1)], ax0, &ctx), Val(B[std::min(i, B.size() - 1)], ax1, &ctx) } }); }
        }
        catch (const SchErr& e) { out->notes.push_back(std::string("Plate 점: ") + e.what()); }
        if (pts.empty()) hasNull = true;
        size_t np = hasNull ? 1 : pts.size();
        for (size_t i = 0; i < np; ++i) {
            bool isQ = !hasNull; P2 q = isQ ? pts[i] : P2{ { 0, 0 } }; long pc = -1;
            std::string posI = Idx(poss, (long)i), posS = poss.empty() ? std::string("undefined") : poss[std::min(i, poss.size() - 1)];
            if (isQ) { for (size_t k = 0; k < pieces.size(); ++k) if (Inside(pieces[k], q)) { pc = (long)k; break; } }
            else { for (size_t k = 0; k < pieces.size(); ++k) if (!usedPieces.count(k)) { pc = (long)k; break; } if (pc < 0 && !pieces.empty()) pc = 0; }
            if (pc < 0 && isQ) { for (size_t k = 0; k < pieces.size(); ++k) if (!usedPieces.count(k)) { pc = (long)k; break; }
                if (pc >= 0) out->notes.push_back("Plate POS" + (posI == "undefined" ? std::string("?") : posI) + ": 기준점이 해석 경계 밖 → 남은 영역에 배정 (근사)"); }
            if (pc < 0) { out->notes.push_back("Plate POS" + (posI == "undefined" ? std::string("?") : posI) + ": 점이 패널 밖"); continue; }
            usedPieces.insert((size_t)pc);
            Plate pl2; pl2.pos = posS; pl2.mat = mat.empty() ? NAN : mat[0]; pl2.qua = d.firstOr("QUA", "");
            pl2.msi = d.firstOr("MSI", "") + (mat.size() > 1 ? " · 테이퍼 MAT=" + Join(*d.get("MAT"), ",") : "");
            for (auto& p : pieces[pc]) pl2.poly3.push_back(to3(p)); pl2.n = pn; pl2.side = d.firstOr("MSI", ""); pl2.src = st.raw;
            pl2.res = isQ ? "점 (" + Rnd2(q) + ") 포함 영역" : "패널 전체"; out->plates.push_back(pl2);
        }
    }
    // ---- stiffeners
    std::map<std::string, ElementPtr> lines;
    std::vector<const Statement*> stis; for (auto& s : P.sts) if (s.kw == "STI") stis.push_back(&s);
    auto part0 = [](const Statement* s) { return s->parts.empty() ? std::vector<std::string>() : s->parts[0]; };
    auto part1 = [](const Statement* s) { return s->parts.size() > 1 ? s->parts[1] : std::vector<std::string>(); };
    auto locs = [&](const Statement* st) {
        Attrs d = ParseAttrs(part0(st)); std::vector<ElementPtr> o2;
        if (d.has(sa0 + "T") || d.has(sa1 + "T")) {
            P2 p0{ { Val(d.first(sa0), ax0, &ctx), Val(d.first(sa1), ax1, &ctx) } };
            P2 p1{ { Val(d.has(sa0 + "T") ? d.first(sa0 + "T") : d.first(sa0), ax0, &ctx), Val(d.has(sa1 + "T") ? d.first(sa1 + "T") : d.first(sa1), ax1, &ctx) } };
            auto ln = Line2(p0, p1); ln->tok = "slant"; o2.push_back(ln); return o2;
        }
        for (int k = 0; k < 2; ++k) { std::string a(1, k == 0 ? ax0 : ax1); if (!d.has(a)) continue; for (auto& tok : *d.get(a)) for (auto& t : Expand(tok)) { auto ln = LineConst(k, Val(t, a[0], &ctx)); ln->tok = t; o2.push_back(ln); } }
        if (o2.empty() && d.has("LIM") && d.has("M1") && JsNumber(d.first("LIM")) > 0) {
            auto it = edges.find((int)JsNumber(d.first("LIM")) - 1);
            if (it != edges.end() && it->second.el && it->second.el->kind == Element::Line) { const Element& e = *it->second.el;
                double L0 = std::hypot(e.d[0], e.d[1]); P2 nrm{ { -e.d[1] / L0, e.d[0] / L0 } }; P2 c{ { 0, 0 } }; for (auto& q : poly) { c[0] += q[0] / poly.size(); c[1] += q[1] / poly.size(); }
                double sg = ((c[0] - e.p[0]) * nrm[0] + (c[1] - e.p[1]) * nrm[1]) > 0 ? 1 : -1, m1 = JsNumber(d.first("M1"));
                auto ln = std::make_shared<Element>(); ln->kind = Element::Line; ln->p = P2{ { e.p[0] + nrm[0] * m1 * sg, e.p[1] + nrm[1] * m1 * sg } }; ln->d = e.d; ln->tok = "경계" + d.first("LIM") + "+" + JsNum(m1); o2.push_back(ln); }
        }
        return o2;
    };
    const std::string pnameDash = P.name + "-";
    auto quoted = [&](const std::vector<std::string>& part) -> const std::string* { for (auto& x : part) if (!x.empty() && x[0] == '\'' && !StartsWith(Upper(Unq(x)), pnameDash)) return &x; return nullptr; };
    auto refsOf = [&](const std::vector<std::string>& part) { std::vector<std::string> o; for (auto& x : part) if (Rx(x, "^(ST|SL|L|F)-?\\d")) for (auto& y : Expand(x)) o.push_back(y); return o; };
    auto pushSt = [&](const Statement* st, const Attrs& d, P2 A2, P2 B, const std::string& nm, const ElementPtr& ln) {
        if (!d.has("PRO")) throw SchErr("Cannot read properties of undefined (reading 'map')");
        Stiff s; s.prof = ProfOf(*d.get("PRO")); bool ok; s.down = DirOf(d.firstOr("SID", ""), ok); if (!ok) s.down = P3{ { -pn[0], -pn[1], -pn[2] } };
        s.name = nm; if (ln) { s.tok = ln->tok; s.hasTok = true; } s.a = to3(A2); s.b = to3(B); s.rev = Has(ParseAttrs(part0(st)).flags, "REV"); s.qua = d.firstOr("QUA", ""); s.src = st->raw;
        s.res = "(" + Rnd2(A2) + ") → (" + Rnd2(B) + ")"; s.len = std::hypot(B[0] - A2[0], B[1] - A2[1]); out->stiffs.push_back(s);
    };
    auto endPt = [&](const std::string& name, const std::string& ref) -> P2 {
        CrossRes c = CrossPoint(name, ref, ctx); if (name == "DMHULL" || StartsWith(name, "DMS") || !c.st || !c.st->prof.valid || !Truthy(c.st->prof.h)) return c.pt;
        double h = c.st->prof.h; P2 q{ { c.pt[0] + c.dir[0] * h, c.pt[1] + c.dir[1] * h } };
        ctx.assume.add("Frame 보강재 끝 = '" + name + "' 보강재 면에 닿음 (몰드선에서 " + c.st->prof.type + " " + JsNum(h) + "만큼 띄움" + (c.ghost ? " · " + name + "는 가정 패널" : "") + ")");
        return q;
    };
    std::set<const Statement*> pass1;
    for (auto* st : stis) {
        Attrs d = ParseAttrs(part0(st)); std::vector<ElementPtr> L; try { L = locs(st); } catch (const SchErr&) { }
        auto pp0 = part0(st); const std::string* q1 = quoted(pp0); auto p1 = part1(st); const std::string* q2 = quoted(p1);
        if (!L.empty() || !q1 || !q2 || d.has("LIM")) continue;
        pass1.insert(st);
        auto r1 = refsOf(pp0), r2 = refsOf(p1); std::vector<std::string> tags = d.has("TAG") ? FlatExpand(*d.get("TAG")) : std::vector<std::string>();
        size_t nS = std::max(r1.size(), r2.size());
        for (size_t i = 0; i < nS; ++i) {
            std::string a1 = Idx(r1, (long)std::min(i, r1.size() - 1)), a2 = Idx(r2, (long)std::min(i, r2.size() - 1)); if (r1.empty()) a1 = "undefined"; if (r2.empty()) a2 = "undefined";
            std::string tg = Idx(tags, (long)i); bool hasTag = tg != "undefined" && !tg.empty();
            try {
                P2 A2 = endPt(Upper(Unq(*q1)), a1), B = endPt(Upper(Unq(*q2)), a2); ElementPtr ln = Line2(A2, B);
                std::string nm = hasTag ? "ST" + tg : (StartsWith(a1, "L") ? "SL" + JsNum(JsNumber(a1.substr(1)) / 10) : a1);
                lines[nm] = ln; if (StartsWith(a1, "SL")) lines[a1] = ln; if (Rx(a1, "^L\\d")) lines["SL" + JsNum(JsNumber(a1.substr(1)) / 10)] = ln;
                pushSt(st, d, A2, B, nm, nullptr);
            }
            catch (const SchErr& e) { out->notes.push_back("보강재 " + (hasTag ? tg : a1) + ": " + e.what()); }
        }
    }
    for (auto* st : stis) { if (pass1.count(st)) continue;
        try { Attrs d = ParseAttrs(part0(st)); auto L = locs(st); std::vector<std::string> tags = d.has("TAG") ? FlatExpand(*d.get("TAG")) : std::vector<std::string>();
            for (size_t i = 0; i < L.size(); ++i) { std::string tg = Idx(tags, (long)i); if (tg != "undefined" && !tg.empty()) lines["ST" + tg] = L[i];
                std::smatch m; std::string tk = L[i]->tok; if (std::regex_match(tk, m, std::regex("^LP(-?[\\d.]+)$")) && !lines.count("SL" + std::string(m[1]))) lines["SL" + std::string(m[1])] = L[i]; } }
        catch (const SchErr&) { }
    }
    auto refT = [&](const std::string& ref, const Element& ln, const std::vector<std::string>* part) -> double {
        const std::string* qn = part ? quoted(*part) : nullptr;
        if (qn) { P2 c = CrossPoint(Upper(Unq(*qn)), ref, ctx).pt; int k = std::fabs(ln.d[0]) > std::fabs(ln.d[1]) ? 0 : 1; return (c[k] - ln.p[k]) / ln.d[k]; }
        if (Rx(ref, "^(ST|SL)-?\\d")) {
            ElementPtr r; auto it = lines.find(ref); if (it != lines.end()) r = it->second;
            if (!r && StartsWith(ref, "SL")) { try { int k = AxIndexIn(ctx.axis, 'Y'); if (k >= 0) r = LineConst(k, T.Lp(ref.substr(2), 'Y')); } catch (const SchErr&) { } }
            if (!r) throw SchErr("참조 " + ref + " 없음");
            double s, t; if (!XLL(ln.p, ln.d, r->p, r->d, s, t)) throw SchErr(ref + "와 평행"); return s;
        }
        throw SchErr("참조 " + ref + " 미지원");
    };
    for (auto* st : stis) { if (pass1.count(st)) continue;
        Attrs d = ParseAttrs(part0(st)); std::vector<ElementPtr> L;
        try { L = locs(st); } catch (const SchErr& e) { out->notes.push_back(std::string("보강재 위치: ") + e.what()); continue; }
        if (L.empty()) { std::smatch m; std::string why = "기준 없음"; if (std::regex_search(st->raw, m, std::regex("LIM=-?\\d+, M1=[\\d.]+"))) why = m[0]; out->notes.push_back("보강재 위치 형식 미지원 (" + why + ")"); continue; }
        std::vector<std::string> tags = d.has("TAG") ? FlatExpand(*d.get("TAG")) : std::vector<std::string>();
        std::vector<std::string> e1, e2; for (auto& x : refsOf(part0(st))) if (!StartsWith(x, "F")) e1.push_back(x);
        auto p2 = part1(st); Attrs d2 = ParseAttrs(p2); for (auto& x : refsOf(p2)) if (!StartsWith(x, "F")) e2.push_back(x);
        size_t nSt = std::max(std::max(L.size(), e1.size()), std::max(e2.size(), tags.size()));
        auto f1 = [](double v) { return JsNum(JsNumber(JsFixed(v, 1))); };
        for (auto& ln : L) if (ln->tok == "slant") {
            const Attrs* dds[4] = { &d2, &d2, &d, &d }; std::string keys[4] = { sa0 + "2", sa1 + "2", sa0 + "1", sa1 + "1" };
            for (int c = 0; c < 4; ++c) { const Attrs& dd = *dds[c]; const std::string& key = keys[c]; if (!dd.has(key)) continue;
                std::smatch m; std::string v0 = dd.first(key); if (!std::regex_match(v0, m, std::regex("^P(\\d+)([+-][\\d.]+)?$"))) continue;
                auto pit = ctx.pts.find(m[1]); if (pit == ctx.pts.end()) continue; P2 pt = pit->second;
                int k = AxIndexIn(ctx.axis, key[0]); double sh = pt[k] - ln->p[k]; if (std::fabs(sh) < 1) break; ln->p[k] += sh;
                ctx.approx.add("경사 보강재 " + sa0 + "=" + f1(ln->p[0] - (k == 0 ? sh : 0)) + "~ 시작점이 끝 제한 기준점과 어긋남 (근사 선체 ≠ 실제 선체) → " + key + "의 기준점 P" + std::string(m[1]) + "(" + std::string(1, key[0]) + " " + Rnd(pt[k]) + ")에 시작점을 맞춰 " + std::string(1, key[0]) + " 방향으로 " + Rnd(sh) + " 평행 이동 (FR69A와 같은 배치: 시작점 = Longi 위치)");
                break; }
        }
        for (size_t i = 0; i < nSt; ++i) { ElementPtr ln = L[std::min(i, L.size() - 1)]; std::string tg = Idx(tags, (long)i); bool hasTag = tg != "undefined" && !tg.empty();
            try {
                double t0, t1; if (!ClipLine(ln->p, ln->d, poly, t0, t1)) throw SchErr("패널 밖");
                std::string r1 = e1.empty() ? "" : e1[std::min(i, e1.size() - 1)], r2 = e2.empty() ? "" : e2[std::min(i, e2.size() - 1)];
                std::string lim1, lim2; for (char a : { ax0, ax1 }) if (lim1.empty() && d.has(std::string(1, a) + "1")) lim1 = std::string(1, a) + "1";
                for (char a : { ax0, ax1 }) if (lim2.empty() && d2.has(std::string(1, a) + "2")) lim2 = std::string(1, a) + "2";
                auto tAt = [&](const std::string& key, const Attrs& dd) { char a = key[0]; int k = AxIndexIn(ctx.axis, a); double c = Val(dd.first(key), a, &ctx); return (c - ln->p[k]) / (ln->d[k] ? ln->d[k] : 1e-12); };
                std::vector<std::string> p0v = part0(st);
                if (!r1.empty() && !r2.empty()) { t0 = refT(r1, *ln, &p0v); t1 = refT(r2, *ln, &p2); }
                else { if (!r1.empty()) t0 = refT(r1, *ln, &p0v); if (!r2.empty()) t1 = refT(r2, *ln, &p2); if (!lim1.empty()) t0 = tAt(lim1, d); if (!lim2.empty()) t1 = tAt(lim2, d2); }
                P2 A2{ { ln->p[0] + ln->d[0] * t0, ln->p[1] + ln->d[1] * t0 } }, B{ { ln->p[0] + ln->d[0] * t1, ln->p[1] + ln->d[1] * t1 } };
                std::string as3 = Unq(d.firstOr("AS3", "")), base = !as3.empty() ? as3 : (!ln->tok.empty() ? ln->tok : std::string("STI"));
                std::string nm = hasTag ? "ST" + tg : base + (nSt > 1 && !hasTag ? "·" + ln->tok : "");
                pushSt(st, d, A2, B, nm, ln);
            }
            catch (const SchErr& e) { out->notes.push_back("보강재 " + (hasTag ? tg : (!ln->tok.empty() ? ln->tok : std::string(""))) + ": " + e.what()); }
        }
    }
    // ---- flanges (LIM = n)
    for (auto& st : P.sts) { if (st.kw != "FLA") continue;
        Attrs d = ParseAttrs(st.parts.empty() ? std::vector<std::string>() : st.parts[0]); double lim = d.has("LIM") ? JsNumber(d.first("LIM")) : 0;
        auto it = (lim && lim == std::floor(lim)) ? edges.find((int)lim - 1) : edges.end();
        if (it == edges.end()) { out->notes.push_back("Flange 기준 미지원: " + Slice(st.raw, 50)); continue; }
        const Edge& ed = it->second; std::vector<P2> path = SlicePoly(poly, ed.from, std::min(ed.to + 1, (int)poly.size())); if (ed.to >= (int)poly.size()) path.push_back(poly[0]);
        if (!d.has("PRO")) throw SchErr("Cannot read properties of undefined (reading 'map')");
        Flange fl; fl.prof = ProfOf(*d.get("PRO")); fl.w = fl.prof.h; fl.t = fl.prof.tw; for (auto& p : path) fl.path.push_back(to3(p)); fl.qua = d.firstOr("QUA", ""); fl.src = st.raw;
        fl.res = "경계 " + JsNum(lim) + "번 요소를 따라 " + JsNum((double)path.size()) + "점"; out->flanges.push_back(fl);
    }
    // ---- openings
    std::set<std::string> seen; P2 cen{ { 0, 0 } }; for (auto& p : poly) { cen[0] += p[0] / poly.size(); cen[1] += p[1] / poly.size(); }
    for (auto& st : P.sts) { if (st.kw != "HOL") continue;
        std::vector<std::string> p0 = st.parts.empty() ? std::vector<std::string>() : st.parts[0]; Attrs d = ParseAttrs(p0); std::string typ = p0.empty() ? "" : p0[0];
        std::smatch m; if (!std::regex_match(typ, m, std::regex("^([A-Z]+)([\\d.*]+)$"))) continue;
        std::vector<double> dims; { std::string s = m[2], cur; for (char c : s) { if (c == '*') { dims.push_back(JsNumber(cur)); cur.clear(); } else cur += c; } dims.push_back(JsNumber(cur)); }
        double w = dims[0], h = (dims.size() > 1 && dims[1] && !std::isnan(dims[1])) ? dims[1] : dims[0];
        try {
            if (d.has("U") && d.has("V")) { P2 q{ { Val(d.first("U"), ax0, &ctx), Val(d.first("V"), ax1, &ctx) } }; std::string key = Rnd2(q); if (seen.count(key)) continue; seen.insert(key);
                Hole ho; ho.c = to3(q); ho.w = w; ho.h = h; ho.n = pn; ho.u = To3(PA, 0, 1, 0); ho.typ = typ; ho.src = st.raw; ho.res = "중심 (" + Rnd2(q) + ")"; ho.approx = false; out->holes.push_back(ho); continue; }
            std::vector<std::string> refs; for (auto& x : p0) if (Rx(x, "^(ST|SL)-?\\d")) for (auto& y : Expand(x)) refs.push_back(y);
            int k0 = d.has(sa0) ? 0 : d.has(sa1) ? 1 : -1;
            if (k0 >= 0 && !refs.empty()) { char ak = k0 == 0 ? ax0 : ax1;
                for (auto& xt : FlatExpand(*d.get(std::string(1, ak)))) { double c = Val(xt, ak, &ctx);
                    for (auto& r : refs) { auto it = lines.find(r); if (it == lines.end()) continue; ElementPtr cl = LineConst(k0, c); double s, t; if (!XLL(cl->p, cl->d, it->second->p, it->second->d, s, t)) continue;
                        P2 q{ { cl->p[0] + cl->d[0] * s, cl->p[1] + cl->d[1] * s } }; double m1 = JsNumber(d.firstOr("M1", "0")); q[1 - k0] -= (m1 + h / 2);
                        Hole ho; ho.c = to3(q); ho.w = w; ho.h = h; ho.n = pn; ho.u = To3(PA, 0, k0 == 0 ? 0 : 1, k0 == 0 ? 1 : 0); ho.typ = typ; ho.src = st.raw;
                        ho.res = std::string(1, ak) + "=" + Rnd(c) + ", " + r + " 옆 (M1=" + JsNum(m1) + ")"; ho.approx = true; out->holes.push_back(ho); } }
                continue; }
            double lim = d.has("LIM") ? JsNumber(d.first("LIM")) : 0; auto eit = (lim && lim == std::floor(lim)) ? edges.find((int)lim - 1) : edges.end();
            if (k0 >= 0 && d.has("LIM") && eit != edges.end()) { char ak = k0 == 0 ? ax0 : ax1;
                const Edge& ed = eit->second; std::vector<P2> path = SlicePoly(poly, ed.from, std::min(ed.to + 1, (int)poly.size())); if (ed.to >= (int)poly.size()) path.push_back(poly[0]);
                Element el; el.kind = Element::Poly; el.pts = path; double m1 = JsNumber(d.firstOr("M1", "0"));
                for (auto& xt : FlatExpand(*d.get(std::string(1, ak)))) { double c; try { c = Val(xt, ak, &ctx); } catch (const SchErr& e) { out->notes.push_back("Opening " + xt + ": " + e.what()); continue; }
                    auto x = Intersect(el, *LineConst(k0, c)); if (x.empty()) continue;
                    P2 p = x[0].pt; size_t s = (size_t)std::floor(x[0].ta); P2 a = path[s], b = path[std::min(s + 1, path.size() - 1)];
                    P2 nrm{ { -(b[1] - a[1]), b[0] - a[0] } }; double l = std::hypot(nrm[0], nrm[1]); if (!l) l = 1; nrm = P2{ { nrm[0] / l, nrm[1] / l } };
                    if ((cen[0] - p[0]) * nrm[0] + (cen[1] - p[1]) * nrm[1] < 0) nrm = P2{ { -nrm[0], -nrm[1] } };
                    double off = m1 + h / 2; P2 q{ { p[0] + nrm[0] * off, p[1] + nrm[1] * off } };
                    bool hz = std::fabs(b[0] - a[0]) > std::fabs(b[1] - a[1]);
                    Hole ho; ho.c = to3(q); ho.w = w; ho.h = h; ho.n = pn; ho.u = To3(PA, 0, hz ? 1 : 0, hz ? 0 : 1); ho.typ = typ; ho.src = st.raw;
                    ho.res = "경계 " + d.first("LIM") + "번에서 " + std::string(1, ak) + "=" + Rnd(c) + ", 안쪽 " + JsNum(m1); ho.approx = true; out->holes.push_back(ho); }
                continue; }
            out->notes.push_back("Opening 위치 미지원: " + Slice(st.raw, 50));
        }
        catch (const SchErr& e) { out->notes.push_back(std::string("Opening: ") + e.what()); }
    }
    int ncut = 0, nnot = 0; for (auto& s : P.sts) { if (s.kw == "CUT") ncut++; if (s.kw == "NOT") nnot++; }
    // ---- SDD: slot (CUT) / endcut (STI CUT=) / corner notch (NOT R/KS COR=)
    out->hasSdd = true;
    auto inP = [&](P2 q) { return Inside(poly, q); };
    auto v3 = [&](double x, double y) { return To3(PA, 0, x, y); };
    auto profByLP = [&](double lp, Prof& pr, std::string& how) {
        std::string L = JsNum(lp); std::regex re("LP-?" + L + "$");
        for (auto& nm : resOrder) { auto r = res[nm]; if (r && r->status == "ok" && r->hasPlane && r->planeAxis == 'Z') {
            for (auto& st : r->stiffs) if ((st.hasTok && (st.tok == "LP" + L || st.tok == "LP-" + L)) || std::regex_search(st.name, re)) { pr = st.prof; how = "'" + r->name + "' LP" + L + " Longi 단면"; return true; } } }
        return false; };
    auto profByFamily = [&](const std::string& nm, Prof& pr, std::string& how) {
        std::smatch m; if (!std::regex_search(nm, m, std::regex("-(\\D+\\d)"))) return false; std::string fam = m[1];
        std::vector<PanelPtr> all; for (auto& k : resOrder) all.push_back(res[k]); for (auto& k : ghostOrder) all.push_back(ghostMap[k]);
        for (auto& r : all) if (r && r->name.find("-" + fam) != std::string::npos && r->name != nm) {
            const Stiff* st = nullptr; for (auto& s : r->stiffs) if (s.prof.valid && s.prof.type == "T") { st = &s; break; } if (!st && !r->stiffs.empty()) st = &r->stiffs[0];
            if (st) { pr = st->prof; how = "'" + r->name + "'의 " + st->prof.label + " 단면"; return true; } }
        return false; };
    for (auto& st : P.sts) { if (st.kw != "CUT") continue;
        std::vector<std::string> p0 = st.parts.empty() ? std::vector<std::string>() : st.parts[0]; std::string typ = p0.empty() ? "undefined" : p0[0];
        const std::string* q = FindQuoted(p0); std::string nm = q ? Upper(Unq(*q)) : ""; Attrs d = ParseAttrs(p0);
        std::vector<std::string> refs; for (auto& x : p0) if (Rx(x, "^(ST|SL|L)-?\\d")) for (auto& y : Expand(x)) refs.push_back(y);
        std::string collar; for (const char* k : { "PO1", "PO2" }) if (d.has(k)) { if (!collar.empty()) collar += " "; collar += std::string(k) + "=" + d.first(k); }
        for (auto& ref : refs) {
            CrossRes c; try { c = CrossPoint(nm, ref, ctx); } catch (const SchErr& e) { out->sddSkipped.push_back("Slot " + typ + " " + nm + " " + ref + ": " + e.what()); continue; }
            Prof pr; std::string how; bool asm_ = !c.st;
            if (c.st) { pr = c.st->prof; how = "'" + nm + "' " + ref + " 보강재 단면" + (c.ghost ? " (가정 패널)" : ""); }
            if (!pr.valid && (nm == "DMHULL" || StartsWith(nm, "DMS"))) profByLP(JsNumber(ref.substr(1)) / 10, pr, how);
            if (!pr.valid) profByFamily(nm, pr, how);
            if (!pr.valid) { pr.valid = true; pr.type = "FB"; pr.h = 200; pr.tw = 15; pr.label = "FB 200x15"; how = "단면 모름 → FB 200x15 가정"; }
            SlotCat cat = SlotCatalog(pr); double w = cat.uR - cat.uL, dep = cat.depth;
            P2 dir = c.dir; double L0 = std::hypot(dir[0], dir[1]); if (!L0) L0 = 1; dir = P2{ { dir[0] / L0, dir[1] / L0 } };
            if (!inP(P2{ { c.pt[0] + dir[0] * 60, c.pt[1] + dir[1] * 60 } })) dir = P2{ { -dir[0], -dir[1] } };
            double kSh = 0; { double best = 1e9; bool hasEb = false; P2 eb{ { 0, 0 } };
                for (size_t i = 0; i < poly.size(); ++i) { P2 Aa = poly[i], Bb = poly[(i + 1) % poly.size()]; double ex = Bb[0] - Aa[0], ey = Bb[1] - Aa[1], Le = std::hypot(ex, ey); if (Le < 1) continue;
                    double tt = std::max(0.0, std::min(Le, ((c.pt[0] - Aa[0]) * ex + (c.pt[1] - Aa[1]) * ey) / Le)), dd = std::hypot(Aa[0] + ex / Le * tt - c.pt[0], Aa[1] + ey / Le * tt - c.pt[1]);
                    if (dd < best) { best = dd; eb = P2{ { ex / Le, ey / Le } }; hasEb = true; } }
                if (hasEb && best < 200) { P2 ne{ { -eb[1], eb[0] } }, al{ { -dir[1], dir[0] } }; double dn = dir[0] * ne[0] + dir[1] * ne[1]; if (std::fabs(dn) > 0.3) { double k = -(al[0] * ne[0] + al[1] * ne[1]) / dn; if (std::fabs(k) < 1) kSh = k; } } }
            Slot sl; sl.c = to3(c.pt); sl.inward = v3(dir[0], dir[1]); sl.along = v3(-dir[1], dir[0]); sl.w = w; sl.h = dep; sl.typ = typ; sl.ref = nm + " " + ref; sl.collar = collar; sl.prof = pr; sl.how = how;
            sl.approx = asm_ || (ctx.approx.size() > 0 && !nm.empty() && !res.count(nm));
            for (auto& p : cat.pts) sl.shape.push_back(P2{ { p[0], p[1] + kSh * p[0] } }); sl.shear = kSh; sl.cat = cat; sl.src = st.raw;
            sl.res = typ + " · " + nm + " " + ref + " 관통 → 구조상세 Slot 표준 (D " + JsLocale(cat.D) + " · W = d+t+15 = " + JsLocale(cat.W) + " · R " + JsNum(cat.R) + " · R' " + JsNum(cat.Rp) + ") · " + how;
            out->slots.push_back(sl);
        }
    }
    for (auto& s2 : out->stiffs) {
        const Statement* st = nullptr; for (auto* x : stis) if (x->raw == s2.src) { st = x; break; } if (!st) continue;
        Attrs da = ParseAttrs(part0(st)), db = ParseAttrs(part1(st));
        struct E { const Attrs* d; const char* which; P3 at, other; } ends[2] = { { &da, "start", s2.a, s2.b }, { &db, "end", s2.b, s2.a } };
        for (auto& e : ends) if (e.d->has("CUT")) { Endcut ec; ec.stiff = s2.name; ec.which = e.which; ec.at = e.at; ec.other = e.other; ec.down = s2.down; ec.prof = s2.prof;
            ec.code = Join(*e.d->get("CUT"), ","); ec.con = e.d->firstOr("CON", ""); ec.src = st->raw;
            ec.res = s2.name + " " + (std::string(e.which) == "start" ? "시작" : "끝") + " · CUT=" + ec.code + (e.d->has("CON") ? " · CON=" + e.d->first("CON") : "") + " (Endcut 이름 매핑 필요)"; out->endcuts.push_back(ec); }
    }
    for (auto& st : P.sts) { if (st.kw != "NOT") continue;
        std::vector<std::string> p0 = st.parts.empty() ? std::vector<std::string>() : st.parts[0]; std::string typ = p0.empty() ? "" : p0[0]; Attrs d = ParseAttrs(p0); std::smatch m;
        if (!std::regex_match(typ, m, std::regex("^(R|KS)([\\d.]+)$")) || !d.has("COR")) { out->sddSkipped.push_back("Notch " + (p0.empty() ? std::string("undefined") : typ) + " — 위치 형식 미지원 (" + st.raw.substr(std::min<size_t>(5, st.raw.size()), 55) + ")"); continue; }
        for (auto& k : FlatExpand(*d.get("COR"))) { double kk = JsNumber(k); if (std::isnan(kk) || kk != std::floor(kk) || kk - 2 + n < 0) continue; long j = (long)(kk - 2 + n) % n; if (j < 0 || j >= (long)V.size()) continue;
            Notch nt; nt.c = to3(V[j].pt); nt.kind = m[1]; nt.size = JsNumber(m[2]); nt.typ = typ; nt.src = st.raw; nt.res = "코너 " + k + " · " + (nt.kind == "R" ? "라운드 R" + std::string(m[2]) : "모따기 " + std::string(m[2])); out->notches.push_back(nt); }
    }
    if (ncut) out->notes.push_back("Slot(CUT) " + JsNum(ncut) + "문장 → SDD Slot " + JsNum((double)out->slots.size()) + "개");
    if (nnot) out->notes.push_back("Notch " + JsNum(nnot) + "문장 → 코너 " + JsNum((double)out->notches.size()) + "개 (나머지 미표시)");
    out->status = "ok";
    return fin();
}

// ================================================================ order + ghosts + floor copies
Result Resolver::Run() {
    auto isBracket = [&](const std::string& name) {
        return (std::regex_search(name, std::regex("^\\d{3}-[A-Z0-9]+-")) && F.panels.count(std::regex_replace(name, std::regex("-[A-Z0-9]+$"), ""))) || std::regex_search(name, std::regex("-B\\d|-B[A-Z]?\\d*$"));
    };
    auto rankOf = [&](const std::string& name, char axis) { return isBracket(name) ? 3 : axis == 'Z' ? 0 : axis == 'Y' ? 1 : 2; };
    struct Node { std::string name, src; bool ghost = false; int rank = 0; std::vector<std::string> refOrder; std::vector<std::string> deps; };
    std::vector<std::string> nodeOrder; std::map<std::string, Node> nodes;
    auto refsOfPanel = [&](const FolderPanel& P) {
        std::vector<std::string> o; static const std::regex re("'(\\d{3}-[A-Z0-9-]+|DMHULL|DMS\\d+)'", std::regex::icase);
        for (auto& st : P.sts) for (auto it = std::sregex_iterator(st.raw.begin(), st.raw.end(), re); it != std::sregex_iterator(); ++it) {
            std::string r = Upper((*it)[1]); if (r == P.name || StartsWith(r, P.name + "-")) continue; if (std::find(o.begin(), o.end(), r) == o.end()) o.push_back(r); }
        return o; };
    for (auto& nm : F.order) { const FolderPanel& P = F.panels.at(nm); PlaneInfo pi; bool has = PlaneOf(P, pi); Node nd; nd.name = nm; nd.rank = rankOf(nm, has ? pi.axis : 0); nd.refOrder = refsOfPanel(P); nodeOrder.push_back(nm); nodes[nm] = nd; }
    for (auto& nm : F.order) { auto refs = nodes[nm].refOrder; for (auto& r : refs) {
        if (nodes.count(r) || r == "DMHULL" || StartsWith(r, "DMS")) continue; const FolderPanel* s = Sibling(r);
        if (s) { PlaneInfo pi; bool has = PlaneOf(*s, pi); Node nd; nd.name = r; nd.ghost = true; nd.src = s->name; nd.rank = rankOf(r, has ? pi.axis : 0); nd.refOrder = { s->name }; nodeOrder.push_back(r); nodes[r] = nd; } } }
    for (auto& nm : nodeOrder) { Node& nd = nodes[nm]; nd.deps.clear(); for (auto& r : nd.refOrder) if (nodes.count(r)) nd.deps.push_back(r); }
    std::set<std::string> done; std::vector<OrderItem> order;
    auto cmp = [&](const std::string& a, const std::string& b) { const Node& A2 = nodes[a]; const Node& B2 = nodes[b]; if (A2.rank != B2.rank) return A2.rank < B2.rank; return a < b; };
    while (done.size() < nodes.size()) {
        std::vector<std::string> left; for (auto& nm : nodeOrder) if (!done.count(nm)) left.push_back(nm);
        std::vector<std::string> ready; for (auto& nm : left) { bool ok = true; for (auto& d : nodes[nm].deps) if (!done.count(d)) { ok = false; break; } if (ok) ready.push_back(nm); }
        bool cycle = false; if (ready.empty()) { ready = left; cycle = true; }
        std::stable_sort(ready.begin(), ready.end(), cmp);
        Node& nd = nodes[ready[0]]; done.insert(nd.name);
        OrderItem oi; oi.n = (int)order.size() + 1; oi.name = nd.name; oi.ghost = nd.ghost; oi.src = nd.src; oi.rank = nd.rank; oi.cycle = cycle; order.push_back(oi);
        if (!nd.ghost) { ResSet(nd.name, ResolvePanel(F.panels.at(nd.name))); continue; }
        PanelPtr r = ResGet(nd.src); if (!r || r->status != "ok" || r->planeAxis == 'Y') { order.back().skip = true; continue; }
        auto g = std::make_shared<Panel>(); g->name = nd.name; g->file = "(없음 — " + r->file + " 대칭)"; g->status = "ghost"; g->ghost = true; g->hasPlane = r->hasPlane; g->planeAxis = r->planeAxis; g->planeVal = r->planeVal;
        g->assume.push_back("'" + nd.name + "' scheme 없음 → '" + nd.src + "'를 중심선 대칭으로 뒤집어 가정 패널로 먼저 생성 (이 패널을 참조하는 패널보다 앞)");
        auto mir = [](P3 p) { return P3{ { p[0], -p[1], p[2] } }; };
        for (auto q : r->plates) { for (auto& p : q.poly3) p = mir(p); g->plates.push_back(q); }
        for (auto q : r->stiffs) { q.a = mir(q.a); q.b = mir(q.b); if (q.hasTok && StartsWith(q.tok, "LP-")) q.tok = "LP" + q.tok.substr(3); g->stiffs.push_back(q); }
        g->boundary = r->boundary;
        if (!ghostMap.count(nd.name)) ghostOrder.push_back(nd.name); ghostMap[nd.name] = g;
    }
    Result R;
    for (auto& nm : F.order) R.panels.push_back(ResGet(nm));
    for (auto& gn : ghostOrder) { auto g = ghostMap[gn]; bool used = false;
        for (auto& p : R.panels) if (p && p->status == "ok") { for (auto& a : p->assume) if (a.find("'" + gn + "'") != std::string::npos) { used = true; break; } if (used) break; }
        if (used) R.ghosts.push_back(g); }
    std::vector<PanelPtr> copies; PanelPtr src = ResGet("222-FR69A");
    if (opt.floorCopies && src && src->status == "ok") {
        double x0 = src->planeVal; std::vector<int> frs; for (int f : { 68, 69, 70, 71 }) if (T.HasFr(f)) frs.push_back(f);
        for (int side : { 222, 232 }) for (int f : frs) {
            std::string name = std::to_string(side) + "-FR" + std::to_string(f) + "A"; if (F.panels.count(name) || res.count(name) || (side == 222 && f == 69)) continue;
            double dx = T.Fr((double)f) - x0, my = side == 232 ? -1 : 1;
            auto Pf = [&](P3 q) { return P3{ { q[0] + dx, my * q[1], q[2] } }; }; auto Vf = [&](P3 q) { return P3{ { q[0], my * q[1], q[2] } }; };
            auto cp = std::make_shared<Panel>(*src);
            cp->name = name; cp->file = "(없음 — " + src->file + " " + (side == 232 ? "대칭 · " : "") + "FR" + std::to_string(f) + " 복사)"; cp->status = "ghost"; cp->ghost = true; cp->copyOf = src->name;
            cp->planeAxis = 'X'; cp->planeVal = src->planeVal + dx; cp->why.clear(); cp->notes.clear(); cp->approx = src->approx;
            cp->assume = { "'" + name + "' scheme 없음 → '" + src->name + "'를 FR" + std::to_string(f) + "(X " + Rnd(T.Fr((double)f)) + ")로 " + (side == 232 ? "옮기고 중심선 대칭으로 뒤집어" : "옮겨") + " 만든 비교용 가정 Floor — Slot·구멍·보강재 위치는 FR69 기준 그대로" };
            for (auto& q : cp->plates) for (auto& p : q.poly3) p = Pf(p);
            for (auto& q : cp->seams) { q.a = Pf(q.a); q.b = Pf(q.b); }
            for (auto& q : cp->stiffs) { q.a = Pf(q.a); q.b = Pf(q.b); q.down = Vf(q.down); }
            for (auto& q : cp->flanges) for (auto& p : q.path) p = Pf(p);
            for (auto& q : cp->holes) { q.c = Pf(q.c); q.u = Vf(q.u); }
            for (auto& p : cp->boundary.poly) p[0] = my * p[0];
            for (auto& q : cp->slots) { q.c = Pf(q.c); q.inward = Vf(q.inward); q.along = Vf(q.along); }
            for (auto& q : cp->endcuts) { q.at = Pf(q.at); q.other = Pf(q.other); q.down = Vf(q.down); }
            for (auto& q : cp->notches) q.c = Pf(q.c);
            cp->sddSkipped.clear();
            copies.push_back(cp);
        }
    }
    std::vector<OrderItem> ordered; for (auto& o : order) { bool keep = !o.ghost; if (!keep) for (auto& g : R.ghosts) if (g->name == o.name) { keep = true; break; } if (keep) ordered.push_back(o); }
    for (auto& cp : copies) { OrderItem oi; oi.name = cp->name; oi.ghost = true; oi.src = cp->copyOf; oi.rank = 2; ordered.push_back(oi); }
    for (size_t k = 0; k < ordered.size(); ++k) ordered[k].n = (int)k + 1;
    for (auto& cp : copies) R.ghosts.push_back(cp);
    R.order = ordered;
    return R;
}

Result ResolveAll(const Folder& folder, const Tables& T, const ResolveOptions& opt) { Resolver r(folder, T, opt); return r.Run(); }

} // namespace hwosch
