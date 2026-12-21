// HWOSchSlotJson.cpp - slot rules (port of slot_param.js fromRule / generate / genLobe), JSON in / out, report
#include "HWOSchCore.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace hwosch {

static const double PI = 3.14159265358979323846;

// ================================================================ minimal JSON
struct JVal {
    enum T { Null, Bool, Num, Str, Arr, Obj } t = Null;
    bool b = false; double n = 0; std::string s;
    std::vector<JVal> a; std::vector<std::pair<std::string, JVal> > o;
    const JVal* get(const std::string& k) const { for (auto& kv : o) if (kv.first == k) return &kv.second; return nullptr; }
    double num(const std::string& k, double dflt = 0) const { const JVal* v = get(k); return v && v->t == Num ? v->n : dflt; }
    std::string str(const std::string& k) const { const JVal* v = get(k); return v && v->t == Str ? v->s : std::string(); }
    bool isObj(const std::string& k) const { const JVal* v = get(k); return v && v->t == Obj; }
};
struct JParser {
    const std::string& s; size_t i = 0; std::string err;
    explicit JParser(const std::string& x) : s(x) { if (s.size() >= 3 && (unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF) i = 3; }
    void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) ++i; }
    bool lit(const char* w) { size_t n = std::strlen(w); if (s.compare(i, n, w) == 0) { i += n; return true; } return false; }
    bool str(std::string& out) {
        if (s[i] != '"') return false; ++i;
        while (i < s.size() && s[i] != '"') {
            if (s[i] == '\\') { ++i; char c = s[i++];
                if (c == 'n') out += '\n'; else if (c == 't') out += '\t'; else if (c == 'r') out += '\r'; else if (c == 'b') out += '\b'; else if (c == 'f') out += '\f';
                else if (c == 'u') { unsigned cp = (unsigned)std::stoul(s.substr(i, 4), nullptr, 16); i += 4;
                    if (cp >= 0xD800 && cp <= 0xDBFF && s.compare(i, 2, "\\u") == 0) { unsigned lo = (unsigned)std::stoul(s.substr(i + 2, 4), nullptr, 16); i += 6; cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00); }
                    if (cp < 0x80) out += (char)cp; else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
                    else if (cp < 0x10000) { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                    else { out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); } }
                else out += c; }
            else out += s[i++];
        }
        ++i; return true;
    }
    bool val(JVal& v) {
        ws(); if (i >= s.size()) { err = "JSON 끝"; return false; }
        char c = s[i];
        if (c == '{') { v.t = JVal::Obj; ++i; ws(); if (s[i] == '}') { ++i; return true; }
            for (;;) { ws(); std::string k; if (!str(k)) { err = "키 문자열 아님"; return false; } ws(); if (s[i] != ':') { err = "':' 없음"; return false; } ++i; JVal x; if (!val(x)) return false; v.o.push_back({ k, x }); ws(); if (s[i] == ',') { ++i; continue; } if (s[i] == '}') { ++i; return true; } err = "'}' 없음"; return false; } }
        if (c == '[') { v.t = JVal::Arr; ++i; ws(); if (s[i] == ']') { ++i; return true; }
            for (;;) { JVal x; if (!val(x)) return false; v.a.push_back(x); ws(); if (s[i] == ',') { ++i; continue; } if (s[i] == ']') { ++i; return true; } err = "']' 없음"; return false; } }
        if (c == '"') { v.t = JVal::Str; return str(v.s); }
        if (lit("null")) { v.t = JVal::Null; return true; }
        if (lit("true")) { v.t = JVal::Bool; v.b = true; return true; }
        if (lit("false")) { v.t = JVal::Bool; v.b = false; return true; }
        size_t st = i; while (i < s.size() && (std::isdigit((unsigned char)s[i]) || s[i] == '-' || s[i] == '+' || s[i] == '.' || s[i] == 'e' || s[i] == 'E')) ++i;
        if (st == i) { err = "알 수 없는 값"; return false; }
        v.t = JVal::Num; v.n = std::strtod(s.substr(st, i - st).c_str(), nullptr); return true;
    }
};

bool LoadSlotRules(const std::string& text, SlotRuleTable& out, std::string& err) {
    JParser p(text); JVal root; if (!p.val(root)) { err = p.err; return false; }
    const JVal* top = &root; if (root.t == JVal::Obj && root.isObj("slotTypes")) top = root.get("slotTypes");   // whole build spec also accepted
    if (top->t != JVal::Obj) { err = "slot rule 파일: 객체 아님"; return false; }
    for (auto& kv : top->o) {
        const JVal& e = kv.second; const JVal* r = e.get("rule"); if (!r || r->t != JVal::Obj) continue;
        SlotRuleEntry E; E.code = kv.first; E.fam = e.str("fam"); E.src = e.str("src"); E.prof = e.str("prof");
        SlotRule& R = E.rule; R.valid = true; R.fam = r->str("fam"); R.model = r->str("model");
        R.webClear = r->num("webClear"); R.flangeLow = r->num("flangeLow"); R.flangeTop = r->num("flangeTop"); R.flangeL = r->num("flangeL"); R.flangeR = r->num("flangeR"); R.r = r->num("r"); R.c = r->num("c");
        if (r->isObj("drain")) { const JVal* d = r->get("drain"); R.hasDrain = true; R.dSide = d->num("side"); R.dR = d->num("R"); R.dUc = d->num("uc"); R.dVc = d->num("vc"); R.dUm = d->num("um"); R.dVw = d->num("vw"); }
        if (r->isObj("open")) { const JVal* d = r->get("open"); R.hasOpen = true; R.oSide = d->num("side"); R.oDu = d->num("du"); R.oVTop = d->num("vTop"); }
        if (r->isObj("lobe")) { const JVal* L = r->get("lobe"); R.hasLobe = true;
            if (L->isObj("ends")) { const JVal* en = L->get("ends");
                if (en->isObj("-1")) { const JVal* x = en->get("-1"); R.hasEndL = true; R.eLdu = x->num("du"); R.eLdv = x->num("dv"); R.eLr = x->num("r"); }
                if (en->isObj("1")) { const JVal* x = en->get("1"); R.hasEndR = true; R.eRdu = x->num("du"); R.eRdv = x->num("dv"); R.eRr = x->num("r"); } }
            if (L->isObj("apex")) { R.apexU = L->get("apex")->num("u"); R.apexDv = L->get("apex")->num("dv"); }
            if (L->isObj("oc")) { R.hasOc = true; R.ocR = L->get("oc")->num("r"); R.ocDvS = L->get("oc")->num("dvS"); } }
        out[E.code] = E;
    }
    return true;
}

// ================================================================ SlotParam (u along the plate edge from the web centre, v into the plate)
struct SQ {
    std::string fam, model; double gap0 = 0, gap1 = 0, vB = 0, vT = 0, uL = 0, uR = 0, r = 0, c = 0;
    bool drain = false; double dSide = 0, dR = 0, dUc = 0, dVc = 0, dUm = 0, dVw = 0;
    bool open = false; double oSide = 0, oU = 0, oVTop = 0;
    bool lobe = false, eL = false, eR = false; double Lu = 0, Lv = 0, Lr = 0, Ru = 0, Rv = 0, Rr = 0, apexU = 0, apexV = 0; bool oc = false; double ocR = 0, ocVS = 0;
};
static std::vector<P2> Arc(double cx, double cy, double r, double a0, double a1, int n) {
    std::vector<P2> o; if (n == 0) { o.push_back(P2{ { NAN, NAN } }); return o; }   // JS: (a1-a0)*0/0 = NaN
    for (int i = 0; i <= n; ++i) { double a = a0 + (a1 - a0) * i / n; o.push_back(P2{ { cx + r * std::cos(a), cy + r * std::sin(a) } }); } return o;
}
static void App(std::vector<P2>& o, const std::vector<P2>& x, size_t from = 0) { for (size_t i = from; i < x.size(); ++i) o.push_back(x[i]); }
static std::vector<P2> DrainPts(const SQ& Q, double wallU, double sd) {
    double R = Q.dR, uc = Q.dUc, vc = Q.dVc, um = Q.dUm, vw = Q.dVw; std::vector<P2> o = { P2{ { um, 0 } } };
    double dx = um - uc, v0 = std::fabs(dx) < R ? vc - std::sqrt(R * R - dx * dx) : vc;
    double a0 = std::atan2(v0 - vc, um - uc), dy = vw - vc, ue = std::fabs(dy) < R ? uc - sd * std::sqrt(R * R - dy * dy) : uc - sd * R, a1 = std::atan2(vw - vc, ue - uc);
    if (sd > 0) { while (a1 < a0) a1 += 2 * PI; } else { while (a1 > a0) a1 -= 2 * PI; }
    o.push_back(P2{ { um, v0 } }); App(o, Arc(uc, vc, R, a0, a1, 14), 1); o.push_back(P2{ { wallU, vw } });
    return o;
}
static std::vector<P2> Generate(const SQ& Q) {
    double r = std::min(std::min(Q.r, (Q.vT - Q.vB) / 2), (Q.uR - Q.uL) / 2), H = PI / 2, vB = Q.vB, vT = Q.vT, uL = Q.uL, uR = Q.uR, c = Q.c;
    std::vector<P2> P = { P2{ { uL + r, vB } } };
    App(P, Arc(uL + r, vB + r, r, -H, -PI, 5), 1); P.push_back(P2{ { uL, vT - r } }); App(P, Arc(uL + r, vT - r, r, PI, H, 5), 1);
    P.push_back(P2{ { uR - r, vT } }); App(P, Arc(uR - r, vT - r, r, H, 0, 5), 1); P.push_back(P2{ { uR, vB + r } }); App(P, Arc(uR - r, vB + r, r, 0, -H, 5), 1);
    std::vector<P2> before, after;
    if (Q.open && Q.oSide < 0) { before.push_back(P2{ { Q.oU, 0 } }); before.push_back(P2{ { Q.oU, std::min(Q.oVTop, vB) } }); }
    else { double u = Q.gap0; if (Q.drain && Q.dSide < 0) App(before, DrainPts(Q, u, -1)); else { before.push_back(P2{ { u - c, 0 } }); before.push_back(P2{ { u, c } }); } before.push_back(P2{ { u, vB } }); }
    if (Q.open && Q.oSide > 0) { after.push_back(P2{ { Q.oU, std::min(Q.oVTop, vB) } }); after.push_back(P2{ { Q.oU, 0 } }); }
    else { double u = Q.gap1; after.push_back(P2{ { u, vB } }); if (Q.drain && Q.dSide > 0) { auto dp = DrainPts(Q, u, 1); std::reverse(dp.begin(), dp.end()); App(after, dp); } else { after.push_back(P2{ { u, c } }); after.push_back(P2{ { u + c, 0 } }); } }
    std::vector<P2> o = before; double bl = before.back()[0], af = after[0][0];
    for (auto& p : P) if (!(p[1] <= vB + 0.1 && p[0] > bl && p[0] < af)) o.push_back(p);
    App(o, after); return o;
}
static std::vector<P2> GenLobe(const SQ& Q) {
    double H = PI / 2, vB = Q.vB, c = Q.c; std::vector<P2> o;
    if (Q.open && Q.oSide < 0) { double rr = std::min(Q.ocR, 80.0); o.push_back(P2{ { Q.oU, 0 } }); o.push_back(P2{ { Q.oU, Q.ocVS - rr } }); App(o, Arc(Q.oU + rr, Q.ocVS - rr, rr, PI, H, 6), 1); }
    else { double u = Q.gap0; if (Q.drain && Q.dSide < 0) App(o, DrainPts(Q, u, -1)); else { o.push_back(P2{ { u - c, 0 } }); o.push_back(P2{ { u, c } }); } o.push_back(P2{ { u, vB } });
        if (Q.eL) { double b = std::max(-H, std::min(H, std::asin(std::max(-1.0, std::min(1.0, (vB - Q.Lv) / Q.Lr))))); o.push_back(P2{ { Q.Lu + Q.Lr * std::cos(PI - b), vB } });
            /* two zero-step arcs (NaN points) pushed then popped in the JS */ App(o, Arc(Q.Lu, Q.Lv, Q.Lr, -PI - b, -PI * 1.5, 14)); } }
    o.push_back(P2{ { Q.apexU, Q.apexV } });
    if (Q.eR) { double b = std::asin(std::max(-1.0, std::min(1.0, (vB - Q.Rv) / Q.Rr))); App(o, Arc(Q.Ru, Q.Rv, Q.Rr, H, b, 14)); }
    double u = Q.gap1; if (!(Q.open && Q.oSide > 0)) { o.push_back(P2{ { u, vB } }); if (Q.drain && Q.dSide > 0) { auto dp = DrainPts(Q, u, 1); std::reverse(dp.begin(), dp.end()); App(o, dp); } else { o.push_back(P2{ { u, c } }); o.push_back(P2{ { u + c, 0 } }); } }
    return o;
}
static bool Tr(double x) { return x != 0 && !std::isnan(x); }
std::vector<P2> SlotShapeFromRule(const SlotRule& R, const Prof& pr) {
    double h = pr.h, tf = Tr(pr.tf) ? pr.tf : 0, bf = Tr(pr.bf) ? pr.bf : pr.tw, tw = pr.tw;
    SQ Q; Q.fam = R.fam; Q.model = R.model;
    if (R.fam == "K") { Q.gap0 = -tw / 2 - R.webClear; Q.gap1 = tw / 2 + R.webClear; } else if (R.hasOpen && R.oSide < 0) { Q.gap0 = Q.gap1 = tw / 2; } else { Q.gap0 = Q.gap1 = -tw / 2; }
    Q.vB = h - tf - R.flangeLow; Q.vT = h + R.flangeTop; Q.uL = -bf / 2 - R.flangeL; Q.uR = bf / 2 + R.flangeR; Q.r = R.r; Q.c = R.c;
    if (R.hasDrain) { Q.drain = true; Q.dSide = R.dSide; Q.dR = R.dR; Q.dUc = R.dUc; Q.dVc = R.dVc; Q.dUm = R.dUm; Q.dVw = R.dVw; }
    if (R.hasOpen) { Q.open = true; Q.oSide = R.oSide; Q.oU = -R.oSide * (bf / 2 + R.oDu); Q.oVTop = R.oVTop; }
    if (R.hasLobe) { Q.lobe = true; Q.apexU = R.apexU; Q.apexV = h + R.apexDv; if (R.hasOc) { Q.oc = true; Q.ocR = R.ocR; Q.ocVS = h + R.ocDvS; }
        if (R.hasEndL) { Q.eL = true; Q.Lu = -1 * (bf / 2 + R.eLdu); Q.Lv = h + R.eLdv; Q.Lr = R.eLr; }
        if (R.hasEndR) { Q.eR = true; Q.Ru = 1 * (bf / 2 + R.eRdu); Q.Rv = h + R.eRdv; Q.Rr = R.eRr; } }
    return Q.model == "lobe" && Q.lobe ? GenLobe(Q) : Generate(Q);
}

int ApplySlotRules(Result& r, const SlotRuleTable& rules) {
    Prof hull; bool found = false;
    for (auto& p : r.panels) { if (!p || p->name.size() < 4 || p->name.compare(p->name.size() - 4, 4, "-000") != 0) continue; for (auto& s : p->stiffs) if (s.prof.valid && s.prof.type == "T") { hull = s.prof; found = true; break; } if (found) break; }
    if (!found) { hull.valid = true; hull.type = "T"; hull.h = 625; hull.bf = 200; hull.tw = 12.5; hull.tf = 25; hull.label = "T 625x200x12.5x25"; }
    std::vector<PanelPtr> list = r.panels; for (auto& g : r.ghosts) if (!g->copyOf.empty()) list.push_back(g);
    int applied = 0;
    for (auto& p : list) { if (!p || !p->hasSdd || !p->hasPlane || p->planeAxis != 'X') continue;
        for (auto& sl : p->slots) { auto it = rules.find(sl.typ); if (it == rules.end()) continue;
            const Prof& pr = (sl.prof.valid && Tr(sl.prof.h)) ? sl.prof : hull;
            std::vector<P2> b = SlotShapeFromRule(it->second.rule, pr); double sg = sl.along[1] >= 0 ? 1 : -1;
            std::vector<P2> sh; for (auto& q : b) sh.push_back(P2{ { q[0] * sg, q[1] + sl.shear * q[0] * sg } }); if (sh.front()[0] > sh.back()[0]) std::reverse(sh.begin(), sh.end());
            double umin = 1e300, umax = -1e300, vmax = -1e300; bool nan = false; for (auto& q : sh) { if (std::isnan(q[0]) || std::isnan(q[1])) nan = true; umin = std::min(umin, q[0]); umax = std::max(umax, q[0]); vmax = std::max(vmax, q[1]); }
            sl.shape = sh; sl.hasParam = true; sl.rule = it->second.rule; sl.paramFam = it->second.fam; sl.paramSrc = it->second.src; sl.paramProf = pr.label;
            sl.w = nan ? NAN : umax - umin; sl.h = nan ? NAN : vmax;
            sl.res = sl.typ + " · " + sl.ref + " 관통 → Slot 형식 " + it->second.fam + " 규칙 (" + it->second.src + ") + 관통 단면 " + pr.label + " → 폭 " + JsNum(JsRound(sl.w)) + " · 깊이 " + JsNum(JsRound(sl.h));
            applied++; } }
    return applied;
}

// ================================================================ JSON out
struct JW {
    std::ostringstream o; bool pretty; int prec;
    JW(bool p, int pr) : pretty(p), prec(pr) {}
    static std::string Esc(const std::string& s) { std::string r = "\""; for (unsigned char c : s) { if (c == '"') r += "\\\""; else if (c == '\\') r += "\\\\"; else if (c == '\n') r += "\\n"; else if (c == '\r') r += "\\r"; else if (c == '\t') r += "\\t"; else if (c < 0x20) { char b[8]; std::snprintf(b, 8, "\\u%04x", c); r += b; } else r += (char)c; } return r + "\""; }
    std::string N(double v) const { if (std::isnan(v) || std::isinf(v)) return "null"; if (prec <= 0) return JsNum(v); double f = std::pow(10.0, prec); return JsNum(JsRound(v * f) / f); }
};
static std::string Arr3(const JW& w, const P3& p) { return "[" + w.N(p[0]) + "," + w.N(p[1]) + "," + w.N(p[2]) + "]"; }
static std::string Arr2(const JW& w, const P2& p) { return "[" + w.N(p[0]) + "," + w.N(p[1]) + "]"; }
template <class V, class F> static std::string List(const V& v, F f) { std::string s = "["; for (size_t i = 0; i < v.size(); ++i) { if (i) s += ","; s += f(v[i]); } return s + "]"; }
static std::string Strs(const std::vector<std::string>& v) { return List(v, [](const std::string& s) { return JW::Esc(s); }); }
static std::string ProfJ(const JW& w, const Prof& p) { if (!p.valid) return "null"; return "{\"type\":" + JW::Esc(p.type) + ",\"h\":" + w.N(p.h) + ",\"bf\":" + w.N(Tr(p.bf) ? p.bf : 0) + ",\"tw\":" + w.N(Tr(p.tw) ? p.tw : 0) + ",\"tf\":" + w.N(Tr(p.tf) ? p.tf : 0) + ",\"label\":" + JW::Esc(p.label) + "}"; }

static std::string PanelJ(const JW& w, const PanelPtr& pp) {
    if (!pp) return "null"; const Panel& p = *pp;
    std::string s = "{\"name\":" + JW::Esc(p.name) + ",\"status\":" + JW::Esc(p.status) + ",\"ghost\":" + (p.ghost ? "true" : "false") + ",\"copyOf\":" + JW::Esc(p.copyOf);
    s += ",\"plane\":" + (p.hasPlane ? "[" + JW::Esc(std::string(1, p.planeAxis)) + "," + w.N(p.planeVal) + "]" : std::string("null"));
    s += ",\"why\":" + Strs(p.why) + ",\"notes\":" + Strs(p.notes) + ",\"assume\":" + Strs(p.assume) + ",\"approx\":" + Strs(p.approx);
    s += ",\"boundary\":" + (p.boundary.has ? List(p.boundary.poly, [&](const P2& q) { return Arr2(w, q); }) : std::string("null"));
    s += ",\"plates\":" + List(p.plates, [&](const Plate& q) { return "{\"pos\":" + JW::Esc(q.pos) + ",\"mat\":" + w.N(q.mat) + ",\"qua\":" + JW::Esc(q.qua) + ",\"msi\":" + JW::Esc(q.msi) + ",\"poly3\":" + List(q.poly3, [&](const P3& v) { return Arr3(w, v); }) + "}"; });
    s += ",\"seams\":" + List(p.seams, [&](const Seam& q) { return "{\"a\":" + Arr3(w, q.a) + ",\"b\":" + Arr3(w, q.b) + "}"; });
    s += ",\"stiffs\":" + List(p.stiffs, [&](const Stiff& q) { return "{\"name\":" + JW::Esc(q.name) + ",\"a\":" + Arr3(w, q.a) + ",\"b\":" + Arr3(w, q.b) + ",\"down\":" + Arr3(w, q.down) + ",\"prof\":" + ProfJ(w, q.prof) + ",\"rev\":" + (q.rev ? "true" : "false") + ",\"qua\":" + JW::Esc(q.qua) + "}"; });
    s += ",\"flanges\":" + List(p.flanges, [&](const Flange& q) { return "{\"path\":" + List(q.path, [&](const P3& v) { return Arr3(w, v); }) + ",\"prof\":" + ProfJ(w, q.prof) + "}"; });
    s += ",\"holes\":" + List(p.holes, [&](const Hole& q) { return "{\"c\":" + Arr3(w, q.c) + ",\"w\":" + w.N(q.w) + ",\"h\":" + w.N(q.h) + ",\"u\":" + Arr3(w, q.u) + ",\"typ\":" + JW::Esc(q.typ) + "}"; });
    s += ",\"slots\":" + List(p.slots, [&](const Slot& q) { return "{\"c\":" + Arr3(w, q.c) + ",\"inward\":" + Arr3(w, q.inward) + ",\"along\":" + Arr3(w, q.along) + ",\"w\":" + w.N(q.w) + ",\"h\":" + w.N(q.h) + ",\"typ\":" + JW::Esc(q.typ) + ",\"ref\":" + JW::Esc(q.ref) + ",\"prof\":" + ProfJ(w, q.prof) + ",\"shear\":" + w.N(q.shear) + ",\"fam\":" + JW::Esc(q.hasParam ? q.paramFam : "") + "}"; });
    s += ",\"endcuts\":" + List(p.endcuts, [&](const Endcut& q) { return "{\"stiff\":" + JW::Esc(q.stiff) + ",\"which\":" + JW::Esc(q.which) + ",\"at\":" + Arr3(w, q.at) + ",\"code\":" + JW::Esc(q.code) + ",\"con\":" + JW::Esc(q.con) + "}"; });
    s += ",\"notches\":" + List(p.notches, [&](const Notch& q) { return "{\"c\":" + Arr3(w, q.c) + ",\"kind\":" + JW::Esc(q.kind) + ",\"size\":" + w.N(q.size) + "}"; });
    s += ",\"skipped\":" + Strs(p.sddSkipped) + "}";
    return s;
}

std::string DumpCanonicalJson(const Result& r) {
    JW w(false, 0);
    std::string s = "{\"panels\":" + List(r.panels, [&](const PanelPtr& p) { return PanelJ(w, p); });
    s += ",\"ghosts\":" + List(r.ghosts, [&](const PanelPtr& p) { return PanelJ(w, p); });
    s += ",\"order\":" + List(r.order, [&](const OrderItem& o) { return "{\"n\":" + JsNum(o.n) + ",\"name\":" + JW::Esc(o.name) + ",\"ghost\":" + (o.ghost ? "true" : "false") + ",\"cycle\":" + (o.cycle ? "true" : "false") + "}"; });
    return s + "}";
}

static std::string RuleJ(const JW& w, const SlotRule& R) {
    std::string s = "{\"fam\":" + JW::Esc(R.fam) + ",\"model\":" + JW::Esc(R.model) + ",\"webClear\":" + w.N(R.webClear) + ",\"flangeLow\":" + w.N(R.flangeLow) + ",\"flangeTop\":" + w.N(R.flangeTop)
        + ",\"flangeL\":" + w.N(R.flangeL) + ",\"flangeR\":" + w.N(R.flangeR) + ",\"r\":" + w.N(R.r) + ",\"c\":" + w.N(R.c);
    s += ",\"drain\":" + (R.hasDrain ? "{\"side\":" + w.N(R.dSide) + ",\"R\":" + w.N(R.dR) + ",\"uc\":" + w.N(R.dUc) + ",\"vc\":" + w.N(R.dVc) + ",\"um\":" + w.N(R.dUm) + ",\"vw\":" + w.N(R.dVw) + "}" : std::string("null"));
    s += ",\"open\":" + (R.hasOpen ? "{\"side\":" + w.N(R.oSide) + ",\"du\":" + w.N(R.oDu) + ",\"vTop\":" + w.N(R.oVTop) + "}" : std::string("null"));
    return s + "}";
}

std::string BuildSpecJson(const Result& r, const std::string& project, const std::string& block, bool includeGhosts) {
    JW w(true, 1); std::vector<PanelPtr> list; for (auto& p : r.panels) if (p && p->status == "ok") list.push_back(p); if (includeGhosts) for (auto& g : r.ghosts) list.push_back(g);
    std::string s = "{\n \"format\": \"HWO SDD build spec v0.2 (CAA HWOSchemeImport)\",\n \"project\": " + JW::Esc(project) + ",\n \"block\": " + JW::Esc(block) + ",\n \"note\": \"slot type = HWO Slot 형식 (SDD Slot 카탈로그 이름 매핑 필요) · params = 관통 단면 기준 여유(mm)\",\n \"order\": "
        + List(r.order, [&](const OrderItem& o) { return JW::Esc(o.name); }) + ",\n \"panels\": [";
    bool first = true;
    for (auto& pp : list) { const Panel& p = *pp; s += first ? "\n  " : ",\n  "; first = false;
        s += "{\"name\": " + JW::Esc(p.name) + ", \"source\": " + JW::Esc(p.ghost ? (p.copyOf.empty() ? "assumed (mirror)" : "assumed (copy of " + p.copyOf + ")") : "scheme") + ", \"file\": " + JW::Esc(p.file)
            + ", \"plane\": [" + JW::Esc(std::string(1, p.planeAxis)) + ", " + w.N(p.planeVal) + "], \"approx\": " + (p.approx.empty() ? "false" : "true") + ", \"assume\": " + (p.assume.empty() ? "false" : "true");
        s += ",\n   \"boundary\": " + List(p.boundary.poly, [&](const P2& q) { return Arr2(w, q); });
        s += ",\n   \"plates\": " + List(p.plates, [&](const Plate& q) { return "{\"pos\": " + JW::Esc(q.pos) + ", \"thickness\": " + w.N(q.mat) + ", \"material\": " + JW::Esc(q.qua) + ", \"mouldSide\": " + JW::Esc(q.side) + ", \"boundary\": " + List(q.poly3, [&](const P3& v) { return Arr3(w, v); }) + "}"; });
        s += ",\n   \"seams\": " + List(p.seams, [&](const Seam& q) { return "{\"from\": " + Arr3(w, q.a) + ", \"to\": " + Arr3(w, q.b) + "}"; });
        s += ",\n   \"stiffeners\": " + List(p.stiffs, [&](const Stiff& q) { return "{\"name\": " + JW::Esc(q.name) + ", \"from\": " + Arr3(w, q.a) + ", \"to\": " + Arr3(w, q.b) + ", \"section\": " + JW::Esc(q.prof.label) + ", \"side\": " + Arr3(w, q.down) + ", \"rev\": " + (q.rev ? "true" : "false") + ", \"material\": " + JW::Esc(q.qua) + "}"; });
        s += ",\n   \"flanges\": " + List(p.flanges, [&](const Flange& q) { return "{\"section\": " + JW::Esc(q.prof.label) + ", \"path\": " + List(q.path, [&](const P3& v) { return Arr3(w, v); }) + "}"; });
        s += ",\n   \"openings\": " + List(p.holes, [&](const Hole& q) { return "{\"type\": " + JW::Esc(q.typ) + ", \"center\": " + Arr3(w, q.c) + ", \"w\": " + w.N(q.w) + ", \"h\": " + w.N(q.h) + ", \"u\": " + Arr3(w, q.u) + ", \"approx\": " + (q.approx ? "true" : "false") + "}"; });
        s += ",\n   \"slots\": " + List(p.slots, [&](const Slot& q) { return "{\"type\": " + JW::Esc(q.hasParam ? q.paramFam : q.typ) + ", \"amCode\": " + JW::Esc(q.typ) + ", \"penetrating\": " + JW::Esc(q.ref) + ", \"section\": " + JW::Esc(q.prof.label)
            + ", \"at\": " + Arr3(w, q.c) + ", \"along\": " + Arr3(w, q.along) + ", \"inward\": " + Arr3(w, q.inward) + ", \"w\": " + w.N(q.w) + ", \"h\": " + w.N(q.h) + ", \"collar\": " + JW::Esc(q.collar) + ", \"params\": " + (q.hasParam ? RuleJ(w, q.rule) : std::string("null")) + "}"; });
        s += ",\n   \"endcuts\": " + List(p.endcuts, [&](const Endcut& q) { return "{\"stiffener\": " + JW::Esc(q.stiff) + ", \"end\": " + JW::Esc(q.which) + ", \"amCode\": " + JW::Esc(q.code) + ", \"con\": " + JW::Esc(q.con) + "}"; });
        s += ",\n   \"notches\": " + List(p.notches, [&](const Notch& q) { return "{\"at\": " + Arr3(w, q.c) + ", \"kind\": " + JW::Esc(q.kind) + ", \"size\": " + w.N(q.size) + "}"; });
        s += "}";
    }
    return s + "\n ]\n}\n";
}

static std::string CsvQ(const std::string& s) { std::string r = "\""; for (char c : s) { if (c == '"') r += "\"\""; else r += c; } return r + "\""; }
std::string ReportCsv(const Result& r) {
    std::string s = "\xEF\xBB\xBFPanel,File,Status,Plane,Plates,Seams,Stiffeners,Flanges,Openings,Slots,SlotRule,Endcuts,Notches,Approx,Assume,Reason / Note\n";
    auto row = [&](const PanelPtr& pp) { if (!pp) return; const Panel& p = *pp; int nr = 0; for (auto& sl : p.slots) if (sl.hasParam) nr++;
        std::string why = !p.why.empty() ? p.why[0] : (!p.notes.empty() ? p.notes[0] : "");
        s += CsvQ(p.name) + "," + CsvQ(p.file) + "," + p.status + "," + (p.hasPlane ? std::string(1, p.planeAxis) + "=" + JsNum(JsRound(p.planeVal)) : "") + "," + std::to_string(p.plates.size()) + "," + std::to_string(p.seams.size()) + "," + std::to_string(p.stiffs.size())
            + "," + std::to_string(p.flanges.size()) + "," + std::to_string(p.holes.size()) + "," + std::to_string(p.slots.size()) + "," + std::to_string(nr) + "," + std::to_string(p.endcuts.size()) + "," + std::to_string(p.notches.size())
            + "," + std::to_string(p.approx.size()) + "," + std::to_string(p.assume.size()) + "," + CsvQ(why) + "\n"; };
    for (auto& p : r.panels) row(p); for (auto& g : r.ghosts) row(g);
    return s;
}

} // namespace hwosch
