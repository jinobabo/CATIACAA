// HWOSchPlanner.cpp - see HWOSchPlanner.h
#include "HWOSchPlanner.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <regex>
#include <set>
#include <sstream>

namespace hwosch {

static const double PI = 3.14159265358979323846;
static P3 Sub(P3 a, P3 b) { return P3{ { a[0] - b[0], a[1] - b[1], a[2] - b[2] } }; }
static P3 Add(P3 a, P3 b) { return P3{ { a[0] + b[0], a[1] + b[1], a[2] + b[2] } }; }
static P3 Mul(P3 a, double k) { return P3{ { a[0] * k, a[1] * k, a[2] * k } }; }
static double Dot(P3 a, P3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static P3 Cross(P3 a, P3 b) { return P3{ { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] } }; }
static double Len(P3 a) { return std::sqrt(Dot(a, a)); }
static P3 Unit(P3 a) { double l = Len(a); return l > 0 ? Mul(a, 1 / l) : a; }
static int Dom(P3 v) { int k = 0; for (int i = 1; i < 3; ++i) if (std::fabs(v[i]) > std::fabs(v[k])) k = i; return k; }
static std::string F1(double v) { char b[64]; std::snprintf(b, sizeof b, "%.1f", std::fabs(v) < 0.05 ? 0.0 : v); return b; }
static std::string P3s(P3 p) { return "(" + F1(p[0]) + ", " + F1(p[1]) + ", " + F1(p[2]) + ")"; }
static int AxIdx(char a) { return a == 'X' ? 0 : a == 'Y' ? 1 : 2; }
static void AxPair(char plane, char& a, char& b) { if (plane == 'Z') { a = 'X'; b = 'Y'; } else if (plane == 'Y') { a = 'X'; b = 'Z'; } else { a = 'Y'; b = 'Z'; } }

bool LoadMapCsv(const std::string& text, MapTable& out, std::string& err) {
    std::istringstream is(text); std::string line; int n = 0;
    while (std::getline(is, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() >= 3 && (unsigned char)line[0] == 0xEF) line = line.substr(3);
        std::string t = Trim(line); if (t.empty() || t[0] == '#') continue;
        size_t c = t.find(','); if (c == std::string::npos) continue;
        std::string k = Trim(t.substr(0, c)), v = Trim(t.substr(c + 1)); if (!v.empty() && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
        if (n++ == 0 && (Upper(k) == "KEY" || Upper(k) == "AM" || Upper(k) == "AM_LABEL" || Upper(k) == "AM_CODE")) continue;
        out.m[k] = v;
    }
    err.clear(); return true;
}

P3 MouldDir(const Stiff& s) {
    P3 u = Unit(Sub(s.b, s.a)), w = Unit(Cross(s.down, u)); int k = Dom(w);
    if (w[k] < 0) w = Mul(w, -1);
    if (k == 1 && (s.a[1] + s.b[1]) / 2 < -1) w = Mul(w, -1);            // v24: CL symmetric, outboard both sides
    return s.rev ? Mul(w, -1) : w;
}
std::string OrientName(const P3& v) { if (Len(v) < 1e-9) return ""; int k = Dom(v); return std::string(1, "XYZ"[k]) + (v[k] >= 0 ? "p" : "m"); }
std::string DefaultSectionName(const std::string& l) { std::string o; for (char c : l) if (c != ' ') o += c; return o; }
static std::string MsiDir(const std::string& msi, bool toMsi) {
    std::string t = Upper(Trim(msi.substr(0, msi.find(' '))));
    static const std::map<std::string, std::string> M = { { "BOT", "Zm" }, { "TOP", "Zp" }, { "PS", "Yp" }, { "SB", "Ym" }, { "AFT", "Xm" }, { "FOR", "Xp" } };
    auto it = M.find(t); if (it == M.end()) return "";
    if (toMsi) return it->second; std::string o = it->second; o[1] = o[1] == 'p' ? 'm' : 'p'; return o;
}

// ---------------------------------------------------------------- report
std::string PlanReport::Csv() const {
    std::string s = "\xEF\xBB\xBFPanel,Kind,Name,Status,Message\n";
    auto q = [](const std::string& x) { std::string r = "\""; for (char c : x) { if (c == '"') r += "\"\""; else r += c; } return r + "\""; };
    for (auto& l : lines) s += q(l.panel) + "," + l.kind + "," + q(l.name) + "," + l.status + "," + q(l.msg) + "\n";
    return s;
}
std::string PlanReport::Summary() const {
    char b[512]; std::snprintf(b, sizeof b, "panels %d · plates %d · stiffeners %d · flanges %d · openings %d · slots %d · endcuts %d · skipped %d · failed %d",
        panels, plates, stiffs, flanges, openings, slots, endcuts, skipped, failed);
    return b;
}

// ---------------------------------------------------------------- plan
namespace {
struct Ctx {
    const BuildOptions& o; ISchBuilder& b; PlanReport& rep;
    std::map<std::string, std::string> planeIds;                 // plane key -> builder id
    std::map<std::string, std::string> stiffIds;                 // "PANEL|NAME" / "PANEL|tok:LP13" -> builder id
    std::vector<std::pair<std::string, std::string> > zPanels;   // deck panels already built (for hull longi lookup)
    Ctx(const BuildOptions& oo, ISchBuilder& bb, PlanReport& rr) : o(oo), b(bb), rep(rr) {}
    void Line(const std::string& p, const std::string& k, const std::string& n, const std::string& st, const std::string& m) { rep.lines.push_back(PlanLine{ p, k, n, st, m }); if (st == "SKIP") rep.skipped++; if (st == "FAIL") rep.failed++; }
    std::string PlaneId(PlaneReq pr, std::string& err) {
        if (pr.axisPlane) { pr.key = std::string(1, pr.axis) + "=" + F1(pr.value); pr.name = "HWO_REF_" + pr.key; int k = AxIdx(pr.axis); pr.normal = P3{ { 0, 0, 0 } }; pr.normal[k] = 1; pr.d = pr.value; }
        else { P3 n = Unit(Cross(pr.u, pr.v)); int k = Dom(n); if (n[k] < 0) n = Mul(n, -1); pr.normal = n; pr.d = Dot(n, pr.root);
            pr.key = "N(" + F1(n[0] * 1000) + "," + F1(n[1] * 1000) + "," + F1(n[2] * 1000) + ")=" + F1(pr.d); pr.name = "HWO_REF_" + pr.key; }
        auto it = planeIds.find(pr.key); if (it != planeIds.end()) return it->second;
        std::string id, msg; if (!b.Plane(pr, id, msg)) { err = msg; return ""; }
        planeIds[pr.key] = id; return id;
    }
};
// one edge of a polygon in panel 2D coordinates -> plane perpendicular to the panel
PlaneReq EdgePlane(char axis, double c, P2 p, P2 q, double tol) {
    char ua, va; AxPair(axis, ua, va); PlaneReq r; double du = q[0] - p[0], dv = q[1] - p[1];
    if (std::fabs(du) <= tol) { r.axisPlane = true; r.axis = ua; r.value = (p[0] + q[0]) / 2; return r; }
    if (std::fabs(dv) <= tol) { r.axisPlane = true; r.axis = va; r.value = (p[1] + q[1]) / 2; return r; }
    r.axisPlane = false; P3 root{ { 0, 0, 0 } }, U{ { 0, 0, 0 } }, N{ { 0, 0, 0 } };
    root[AxIdx(axis)] = c; root[AxIdx(ua)] = p[0]; root[AxIdx(va)] = p[1]; U[AxIdx(ua)] = du; U[AxIdx(va)] = dv; N[AxIdx(axis)] = 1;
    r.root = root; r.u = Unit(U); r.v = N; return r;
}
std::vector<P2> Simplify(const std::vector<P2>& P, double tol) {
    std::vector<P2> o;
    for (auto& p : P) if (o.empty() || std::hypot(p[0] - o.back()[0], p[1] - o.back()[1]) > tol) o.push_back(p);
    if (o.size() > 2 && std::hypot(o[0][0] - o.back()[0], o[0][1] - o.back()[1]) <= tol) o.pop_back();
    bool ch = true;
    while (ch && o.size() > 3) { ch = false;
        for (size_t i = 0; i < o.size(); ++i) { P2 a = o[(i + o.size() - 1) % o.size()], b = o[i], c = o[(i + 1) % o.size()];
            double cr = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0]), l1 = std::hypot(b[0] - a[0], b[1] - a[1]), l2 = std::hypot(c[0] - b[0], c[1] - b[1]);
            if (std::fabs(cr) <= tol * std::max(l1, l2)) { o.erase(o.begin() + i); ch = true; break; } } }
    return o;
}
bool Convex(const std::vector<P2>& P) {
    int s = 0; for (size_t i = 0; i < P.size(); ++i) { P2 a = P[i], b = P[(i + 1) % P.size()], c = P[(i + 2) % P.size()];
        double cr = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0]); int t = cr > 1e-6 ? 1 : cr < -1e-6 ? -1 : 0; if (!t) continue; if (!s) s = t; else if (s != t) return false; }
    return true;
}
std::vector<P3> SimplifyOpen(const std::vector<P3>& P, double tol) {   // drop points collinear with their neighbours (open polyline)
    std::vector<P3> o = P; bool ch = true;
    while (ch && o.size() > 2) { ch = false;
        for (size_t i = 1; i + 1 < o.size(); ++i) { P3 a = o[i - 1], b = o[i], c = o[i + 1]; P3 ab = Sub(b, a), bc = Sub(c, b); double l = std::max(Len(ab), Len(bc));
            if (Len(ab) <= tol || Len(Cross(ab, bc)) <= tol * l) { o.erase(o.begin() + i); ch = true; break; } } }
    return o;
}
P2 To2(char axis, P3 q) { char a, b; AxPair(axis, a, b); return P2{ { q[AxIdx(a)], q[AxIdx(b)] } }; }
std::vector<P3> Contour(const Hole& h) {   // closed contour of an opening (w along u, h across), points on the plate plane
    P3 u = Unit(h.u), n = Unit(h.n), v = Unit(Cross(n, u)); std::vector<P3> o; double w = h.w, hh = h.h;
    if (std::fabs(w - hh) < 1e-6) { for (int i = 0; i < 24; ++i) { double a = 2 * PI * i / 24; o.push_back(Add(h.c, Add(Mul(u, w / 2 * std::cos(a)), Mul(v, w / 2 * std::sin(a))))); } return o; }
    bool longU = w >= hh; double R = std::min(w, hh) / 2, L = std::max(w, hh) / 2 - R; P3 A = longU ? u : v, B = longU ? v : u;
    for (int s = 0; s < 2; ++s) { double cx = s == 0 ? L : -L, a0 = s == 0 ? -PI / 2 : PI / 2;
        for (int i = 0; i <= 8; ++i) { double a = a0 + PI * i / 8; o.push_back(Add(h.c, Add(Mul(A, cx + R * std::cos(a)), Mul(B, R * std::sin(a))))); } }
    return o;
}
}

PlanReport ExecutePlan(const Result& r, const BuildOptions& o, ISchBuilder& b) {
    PlanReport rep; Ctx C(o, b, rep); std::string msg;
    if (!b.Begin(o, msg)) { C.Line("", "BEGIN", "", "FAIL", msg); return rep; }
    std::map<std::string, PanelPtr> byName; for (auto& p : r.panels) if (p) byName[p->name] = p; for (auto& g : r.ghosts) byName[g->name] = g;
    for (auto& oi : r.order) {
        auto it = byName.find(oi.name); if (it == byName.end()) continue; const Panel& P = *it->second;
        if (P.ghost && !o.includeAssumed) { C.Line(P.name, "PANEL", P.name, "SKIP", "가정 패널 (" + (P.assume.empty() ? std::string("") : P.assume[0]) + ") — 옵션 includeAssumed"); continue; }
        if (P.status != "ok" && !P.ghost) { C.Line(P.name, "PANEL", P.name, "SKIP", "자료 필요: " + (P.why.empty() ? std::string("") : P.why[0])); continue; }
        if (o.skipApprox && !P.approx.empty()) { C.Line(P.name, "PANEL", P.name, "SKIP", "근사 포함 (" + P.approx[0] + ") — 옵션 skipApprox"); continue; }
        if (!P.hasPlane || !P.boundary.has || P.plates.empty()) { C.Line(P.name, "PANEL", P.name, "SKIP", "경계 / 판 없음"); continue; }
        char ax = P.planeAxis; double cv = P.planeVal; std::string err;
        // ---- support + limits
        PlaneReq sp; sp.axisPlane = true; sp.axis = ax; sp.value = cv; std::string supId = C.PlaneId(sp, err);
        if (supId.empty()) { C.Line(P.name, "PANEL", P.name, "FAIL", "지지 평면: " + err); continue; }
        std::vector<P2> poly = Simplify(P.boundary.poly, o.tol);
        P2 cen{ { 0, 0 } }; for (auto& p : poly) { cen[0] += p[0] / poly.size(); cen[1] += p[1] / poly.size(); }
        PanelReq pr; pr.name = P.name; pr.supportId = supId; pr.axis = ax; pr.value = cv; pr.concave = !Convex(poly);
        pr.thickness = P.plates[0].mat; pr.material = o.materialMap.Get(P.plates[0].qua, P.plates[0].qua); pr.throwDir = MsiDir(P.plates[0].side, o.msiThrowToMsiSide);
        bool limOk = true;
        for (size_t i = 0; i < poly.size(); ++i) { P2 p = poly[i], q = poly[(i + 1) % poly.size()]; PlaneReq lp = EdgePlane(ax, cv, p, q, o.tol);
            std::string id = C.PlaneId(lp, err); if (id.empty()) { C.Line(P.name, "LIMIT", "edge " + std::to_string(i + 1), "FAIL", err); limOk = false; break; }
            P3 c3{ { 0, 0, 0 } }, p3{ { 0, 0, 0 } }; char ua, va; AxPair(ax, ua, va); c3[AxIdx(ax)] = cv; c3[AxIdx(ua)] = cen[0]; c3[AxIdx(va)] = cen[1]; p3 = c3; p3[AxIdx(ua)] = p[0]; p3[AxIdx(va)] = p[1];
            P3 n{ { 0, 0, 0 } }; if (lp.axisPlane) n[AxIdx(lp.axis)] = 1; else { n = Unit(Cross(lp.u, lp.v)); int k = Dom(n); if (n[k] < 0) n = Mul(n, -1); }
            pr.limitIds.push_back(id); pr.limitSide.push_back(Dot(Sub(c3, p3), n) >= 0 ? 1 : -1);
            pr.limitNames.push_back(lp.axisPlane ? std::string(1, lp.axis) + "=" + F1(lp.value) : "edge " + std::to_string(i + 1)); }
        if (!limOk) continue;
        std::string panelId;
        if (!b.Panel(pr, panelId, msg)) { C.Line(P.name, "PANEL", P.name, "FAIL", msg); continue; }
        rep.panels++; C.Line(P.name, "PANEL", P.name, "OK", std::string(1, ax) + "=" + F1(cv) + " · limits " + std::to_string(pr.limitIds.size()) + (pr.concave ? " (concave)" : "") + " · t " + JsNum(pr.thickness) + " " + pr.material + (pr.throwDir.empty() ? "" : " · throw " + pr.throwDir) + (P.approx.empty() ? "" : " · 근사 " + std::to_string(P.approx.size())) + (P.ghost ? " · 가정 패널" : ""));
        if (ax == 'Z') C.zPanels.push_back({ P.name, panelId });
        // ---- seams + plates
        std::vector<std::string> cuts;
        for (auto& sm : P.seams) { PlaneReq lp = EdgePlane(ax, cv, To2(ax, sm.a), To2(ax, sm.b), o.tol); std::string id = C.PlaneId(lp, err); if (id.empty()) { C.Line(P.name, "SEAM", P3s(sm.a), "FAIL", err); continue; } if (std::find(cuts.begin(), cuts.end(), id) == cuts.end()) cuts.push_back(id); }
        std::vector<PlateReq> plates;
        for (auto& pl : P.plates) { PlateReq q; q.pos = pl.pos; q.thickness = pl.mat; q.material = o.materialMap.Get(pl.qua, pl.qua); q.throwDir = MsiDir(pl.side, o.msiThrowToMsiSide); q.poly = pl.poly3;
            for (auto& v : pl.poly3) q.centroid = Add(q.centroid, Mul(v, 1.0 / pl.poly3.size())); plates.push_back(q); }
        if (b.Plates(panelId, cuts, plates, msg)) { rep.plates += (int)plates.size(); C.Line(P.name, "PLATES", std::to_string(plates.size()), "OK", "seams " + std::to_string(cuts.size()) + (msg.empty() ? "" : " · " + msg)); }
        else C.Line(P.name, "PLATES", std::to_string(plates.size()), "FAIL", msg);
        // ---- stiffeners
        for (auto& s : P.stiffs) {
            StiffReq q; q.name = s.name; q.sectionLabel = s.prof.label; q.section = o.sectionMap.Get(s.prof.label, DefaultSectionName(s.prof.label));
            q.material = o.materialMap.Get(s.qua.empty() ? P.plates[0].qua : s.qua, s.qua.empty() ? P.plates[0].qua : s.qua); q.a = s.a; q.b = s.b; q.down = s.down; q.mould = MouldDir(s);
            q.webDir = OrientName(s.down); P3 along = Unit(Sub(s.b, s.a)), left = Unit(Cross(s.down, along)); bool L = Dot(q.mould, left) > 0; if (o.invertAnchor) L = !L;
            q.anchor = L ? "catStrWebSideLeft" : "catStrWebSideRight"; q.flangeDir = s.prof.type == "L" ? OrientName(q.mould) : ""; q.category = "SldStiffener";
            std::string id;
            if (b.Stiffener(panelId, q, id, msg)) { rep.stiffs++; C.stiffIds[P.name + "|" + s.name] = id; if (s.hasTok) C.stiffIds[P.name + "|tok:" + s.tok] = id;
                C.Line(P.name, "STIFFENER", s.name, "OK", q.section + " · " + P3s(s.a) + " → " + P3s(s.b) + " · web " + q.webDir + " · " + q.anchor); }
            else C.Line(P.name, "STIFFENER", s.name, "FAIL", msg);
        }
        if (o.flanges) { int k = 0; for (auto& f : P.flanges) { std::vector<P3> path = SimplifyOpen(f.path, o.tol); for (size_t i = 0; i + 1 < path.size(); ++i) {
            StiffReq q; q.isFlange = true; q.name = "FLA" + std::to_string(++k); q.sectionLabel = f.prof.label; q.section = o.sectionMap.Get(f.prof.label, DefaultSectionName(f.prof.label)); q.material = o.materialMap.Get(f.qua, f.qua);
            q.a = path[i]; q.b = path[i + 1]; P3 pn{ { 0, 0, 0 } }; pn[AxIdx(ax)] = 1; q.down = pn; q.webDir = OrientName(pn); q.anchor = "catStrWebCenter"; q.category = "SldStiffener";
            std::string id; if (b.Stiffener(panelId, q, id, msg)) { rep.flanges++; C.Line(P.name, "FLANGE", q.name, "OK", q.section + " · 경계 따라 FB (Flange API 대신) [A]"); } else C.Line(P.name, "FLANGE", q.name, "FAIL", msg); } } }
        // ---- openings
        if (o.openings) { int k = 0; for (auto& h : P.holes) { OpeningReq q; q.name = h.typ + "_" + std::to_string(++k); q.typ = h.typ; q.c = h.c; q.n = h.n; q.u = h.u; q.w = h.w; q.h = h.h; q.contour = Contour(h);
            if (b.Opening(panelId, q, msg)) { rep.openings++; C.Line(P.name, "OPENING", q.name, "OK", JsNum(h.w) + "x" + JsNum(h.h) + " @ " + P3s(h.c) + (h.approx ? " (위치 근사)" : "")); }
            else C.Line(P.name, "OPENING", q.name, "FAIL", msg); } }
        // ---- slots
        if (o.slots) { int k = 0; for (auto& sl : P.slots) {
            ++k; std::string nm = sl.ref.substr(0, sl.ref.find(' ')), ref = sl.ref.substr(sl.ref.find(' ') + 1), pid;
            if (nm == "DMHULL" || nm.compare(0, 3, "DMS") == 0) { double lp = JsNumber(ref.substr(1)) / 10; std::string L = JsNum(lp);
                for (auto& zp : C.zPanels) { for (const char* t : { "tok:LP", "tok:LP-" }) { auto f = C.stiffIds.find(zp.first + "|" + t + L); if (f != C.stiffIds.end()) { pid = f->second; break; } } if (!pid.empty()) break; } }
            else { auto f = C.stiffIds.find(nm + "|" + ref); if (f != C.stiffIds.end()) pid = f->second;
                if (pid.empty() && ref.compare(0, 2, "SL") == 0) { auto g = C.stiffIds.find(nm + "|tok:LP" + ref.substr(2)); if (g != C.stiffIds.end()) pid = g->second; } }
            std::string sname = "SLOT_" + std::to_string(k) + "_" + sl.typ;
            if (pid.empty()) { C.Line(P.name, "SLOT", sname, "SKIP", "관통 보강재 미생성 (" + sl.ref + ") — 선체 Longi는 Z=0 패널 보강재, 그 외는 해당 패널을 먼저 생성"); continue; }
            SlotReq q; q.name = sname; q.amCode = sl.typ; q.fam = sl.hasParam ? sl.paramFam : ""; q.penetrating = sl.ref; q.at = sl.c; q.w = sl.w; q.h = sl.h;
            q.slotType = o.slotMap.Has(sl.typ) ? o.slotMap.Get(sl.typ, "") : o.slotMap.Get(q.fam.empty() ? "STD" : q.fam, q.fam.empty() ? "HWO_SLOT_STD" : q.fam);
            q.params.push_back({ "AM_CUT", sl.typ }); q.params.push_back({ "SECTION", sl.prof.label }); q.params.push_back({ "W", JsNum(JsRound(sl.w * 10) / 10) }); q.params.push_back({ "H", JsNum(JsRound(sl.h * 10) / 10) });
            if (sl.hasParam) { const SlotRule& R = sl.rule; q.params.push_back({ "FAMILY", sl.paramFam }); q.params.push_back({ "WEB_CLEAR", JsNum(R.webClear) }); q.params.push_back({ "FLANGE_LOW", JsNum(R.flangeLow) });
                q.params.push_back({ "FLANGE_TOP", JsNum(R.flangeTop) }); q.params.push_back({ "FLANGE_L", JsNum(R.flangeL) }); q.params.push_back({ "FLANGE_R", JsNum(R.flangeR) }); q.params.push_back({ "R", JsNum(R.r) }); }
            if (!sl.collar.empty()) q.params.push_back({ "COLLAR", sl.collar });
            if (b.Slot(panelId, pid, q, msg)) { rep.slots++; C.Line(P.name, "SLOT", sname, "OK", q.slotType + " · " + sl.ref + " · " + JsNum(JsRound(sl.w)) + "x" + JsNum(JsRound(sl.h)) + (sl.collar.empty() ? "" : " · Collar " + sl.collar + " (미생성)")); }
            else C.Line(P.name, "SLOT", sname, "FAIL", msg); } }
        // ---- endcuts
        if (o.endcuts) for (auto& e : P.endcuts) {
            auto f = C.stiffIds.find(P.name + "|" + e.stiff); std::string nm = e.stiff + (e.which == "start" ? ".start" : ".end");
            if (f == C.stiffIds.end()) { C.Line(P.name, "ENDCUT", nm, "SKIP", "보강재 미생성"); continue; }
            std::string code = e.code, base = code.substr(0, code.find(',')), en = o.endcutMap.Get(code, o.endcutMap.Get(base, ""));   // map by endcut type (first number); the rest are AM parameters
            if (en.empty()) { C.Line(P.name, "ENDCUT", nm, "SKIP", "Endcut 이름 매핑 없음 (CUT=" + code + (e.con.empty() ? "" : ", CON=" + e.con) + ") — endcut_map.csv 에 " + base + " 추가"); continue; }
            EndcutReq q; q.extremity = e.which == "start" ? 1 : 2; q.stiffener = e.stiff; q.name = en; q.amCode = code;
            if (b.Endcut(f->second, q, msg)) { rep.endcuts++; C.Line(P.name, "ENDCUT", nm, "OK", en + " (CUT=" + code + (code != base ? " — AM 파라미터는 Endcut 표 기본값, 확인 필요" : "") + ")"); } else C.Line(P.name, "ENDCUT", nm, "FAIL", msg); }
        for (auto& n : P.notches) C.Line(P.name, "NOTCH", n.typ, "SKIP", "코너 Notch " + n.kind + JsNum(n.size) + " — Scallop/Corner 표준 매핑 필요");
        for (auto& s : P.sddSkipped) C.Line(P.name, "SDD", "", "SKIP", s);
    }
    std::string m2; if (!b.End(rep.failed == 0 || o.target != "CHECK", m2)) C.Line("", "END", "", "FAIL", m2);
    return rep;
}

// ---------------------------------------------------------------- console builder (dry run)
bool ConsoleSchBuilder::Begin(const BuildOptions& o, std::string&) { log.push_back("BEGIN target=" + o.target); return true; }
bool ConsoleSchBuilder::Plane(const PlaneReq& p, std::string& id, std::string&) {
    id = "PL" + std::to_string(++n); log.push_back(id + " plane " + (p.axisPlane ? std::string(1, p.axis) + "=" + F1(p.value) : "n" + P3s(p.normal) + " d=" + F1(p.d)) + " (" + p.name + ")"); return true; }
bool ConsoleSchBuilder::Panel(const PanelReq& p, std::string& id, std::string&) {
    id = "PN" + std::to_string(++n); std::string l; for (size_t i = 0; i < p.limitIds.size(); ++i) l += (i ? " " : "") + p.limitIds[i] + (p.limitSide[i] > 0 ? "+" : "-");
    log.push_back(id + " panel " + p.name + " support " + p.supportId + " limits [" + l + "]" + (p.concave ? " concave" : "") + " t=" + JsNum(p.thickness) + " " + p.material + " throw " + p.throwDir); return true; }
bool ConsoleSchBuilder::Plates(const std::string& pid, const std::vector<std::string>& cuts, const std::vector<PlateReq>& pl, std::string&) {
    std::string c; for (auto& x : cuts) c += " " + x; log.push_back("   plates " + pid + " cuts[" + c + " ] -> " + std::to_string(pl.size()) + " plate(s)"); return true; }
bool ConsoleSchBuilder::Stiffener(const std::string& pid, const StiffReq& s, std::string& id, std::string&) {
    id = "ST" + std::to_string(++n); log.push_back("   " + id + (s.isFlange ? " flange " : " stiffener ") + s.name + " on " + pid + " " + s.section + " " + P3s(s.a) + "->" + P3s(s.b) + " web " + s.webDir + " " + s.anchor); return true; }
bool ConsoleSchBuilder::Opening(const std::string& pid, const OpeningReq& o, std::string&) { log.push_back("   opening " + o.name + " on " + pid + " contour " + std::to_string(o.contour.size()) + " pts"); return true; }
bool ConsoleSchBuilder::Slot(const std::string& pid, const std::string& pen, const SlotReq& s, std::string&) { log.push_back("   slot " + s.name + " on " + pid + " penetrating " + pen + " type " + s.slotType); return true; }
bool ConsoleSchBuilder::Endcut(const std::string& sid, const EndcutReq& e, std::string&) { log.push_back("   endcut " + e.name + " on " + sid + " extremity " + std::to_string(e.extremity)); return true; }
bool ConsoleSchBuilder::End(bool commit, std::string&) { log.push_back(commit ? "END commit" : "END rollback"); return true; }

} // namespace hwosch
