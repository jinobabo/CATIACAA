// =====================================================================
// HWOMidCore.cpp  -  v01 : C++ port of the demo core (HWO_SFD_Midship_Parametric_Demo_v01, const CORE)
//   Every function keeps the order and arithmetic of the JS source (ref/midship_core_v01.js) so the
//   parity test can compare the two models value by value.
// =====================================================================
#include "HWOMidCore.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <set>
#include <sstream>

namespace hwo { namespace mid {

static const double PI = 3.14159265358979323846;

// ---------------------------------------------------------------- groups
const char* const GROUP_KEYS[14] = { "bot", "bilge", "side", "deck", "ib", "hop", "is", "top", "lb", "gir", "str", "co", "web", "sf" };
static const GroupInfo GROUPS[14] = {
    { "bot", "Bottom Shell", "선저 외판", "shell" },        { "bilge", "Bilge Plate", "빌지 외판", "shell" },
    { "side", "Side Shell", "선측 외판", "shell" },         { "deck", "Strength Deck", "강력 갑판", "deck" },
    { "ib", "Inner Bottom", "내저판", "inner" },            { "hop", "Hopper Plate", "호퍼 경사판", "inner" },
    { "is", "Inner Side", "내측판", "inner" },              { "top", "Topside Sloping", "톱사이드 경사판", "inner" },
    { "lb", "Long. Bulkhead", "종격벽", "lbhd" },           { "gir", "DB Girder", "이중저 거더", "girder" },
    { "str", "Side Stringer", "사이드 스트링거", "girder" }, { "co", "Hatch Coaming", "해치 코밍", "coaming" },
    { "web", "Floor / Trans. Web", "플로어 · 트랜스 웹", "trans" }, { "sf", "Side Frame", "사이드 프레임", "trans" } };
const GroupInfo* Group(const std::string& key)
{
    for (int i = 0; i < 14; i++) if (key == GROUPS[i].key) return &GROUPS[i];
    return 0;
}

const char* const MATERIALS[5] = { "MS", "AH32", "AH36", "AH40", "EH47" };
static const double MATKV[5] = { 1.0, 0.78, 0.72, 0.68, 0.62 };
double MatK(const std::string& m) { for (int i = 0; i < 5; i++) if (m == MATERIALS[i]) return MATKV[i]; return 0.0; }

const char* const PROFILES[14] = { "FB150x12", "HP200x10", "HP240x11", "HP280x12", "HP320x13", "HP370x13", "HP430x17",
    "T350x11+125x16", "T400x12+150x18", "T450x12+150x20", "T500x12+150x22", "T550x12+150x25", "T600x13+150x25", "T700x13+200x25" };

Inputs::Inputs() : type("bulk"), L(0), B(0), D(0), T(0), Cb(0), hDB(0), wDS(0), R(0), hHop(0), wHop(0), hTop(0), wTop(0),
    hatchW(0), hCo(0), coCont(false), nLB(0), yLB(0), fs(0), webN(1), sB(0), sS(0), sD(0), sG(0), sStr(0), nWeb(1) {}

const Plate* Model::PlateById(const std::string& id) const
{ for (size_t i = 0; i < plates.size(); i++) if (plates[i].id == id) return &plates[i]; return 0; }
const StiffSys* Model::StiffOfPlate(const std::string& pid) const
{ for (size_t i = 0; i < stiffs.size(); i++) if (stiffs[i].plate == pid) return &stiffs[i]; return 0; }
int Model::StiffenerCount() const { int n = 0; for (size_t i = 0; i < stiffs.size(); i++) n += (int)stiffs[i].list.size(); return n; }

// ---------------------------------------------------------------- number format
std::string Fmt(double v, int d)
{
    char b[64];
    std::snprintf(b, sizeof b, "%.*f", d, v);
    std::string s = b, sign;
    if (!s.empty() && s[0] == '-') { sign = "-"; s = s.substr(1); }
    bool allZero = s.find_first_not_of("0.") == std::string::npos;
    if (allZero) sign = "";                        // toLocaleString(-0.0) = "0" / "-0" -> demo values never negative zero [A]
    size_t dot = s.find('.');
    std::string ip = dot == std::string::npos ? s : s.substr(0, dot), fp = dot == std::string::npos ? "" : s.substr(dot);
    std::string g;
    for (size_t i = 0; i < ip.size(); i++) { if (i && (ip.size() - i) % 3 == 0) g += ','; g += ip[i]; }
    return sign + g + fp;
}

// ---------------------------------------------------------------- profiles
static bool Num(const std::string& s, size_t& i, double& v)
{
    size_t j = i; while (j < s.size() && s[j] >= '0' && s[j] <= '9') j++;
    if (j == i) return false;
    v = std::atof(s.substr(i, j - i).c_str()); i = j; return true;
}
bool ParseProf(const std::string& n, Profile& p)
{
    p = Profile(); p.name = n;
    size_t i = 0; double a, b, c, d;
    if (n.compare(0, 2, "FB") == 0) { i = 2; if (Num(n, i, a) && i < n.size() && n[i] == 'x' && Num(n, ++i, b) && i == n.size()) { p.type = "FB"; p.h = a; p.tw = b; return true; } return false; }
    if (n.compare(0, 2, "HP") == 0) { i = 2; if (Num(n, i, a) && i < n.size() && n[i] == 'x' && Num(n, ++i, b) && i == n.size()) { p.type = "HP"; p.h = a; p.tw = b; p.hb = 0.18 * a; p.bw = 1.5 * b; return true; } return false; }
    if (n.compare(0, 1, "T") == 0) {
        i = 1;
        if (Num(n, i, a) && i < n.size() && n[i] == 'x' && Num(n, ++i, b) && i < n.size() && n[i] == '+' && Num(n, ++i, c) && i < n.size() && n[i] == 'x' && Num(n, ++i, d) && i == n.size())
        { p.type = "T"; p.h = a; p.tw = b; p.bf = c; p.tf = d; return true; }
    }
    return false;
}
// rectangles [u0, v0, w, h] mm
static std::vector<std::vector<double> > ProfRects(const Profile& p)
{
    std::vector<std::vector<double> > r;
    if (p.type == "FB") { r.push_back({ -p.tw / 2, 0, p.tw, p.h }); return r; }
    if (p.type == "HP") { r.push_back({ -p.tw / 2, 0, p.tw, p.h }); r.push_back({ p.tw / 2, p.h - p.hb, p.bw, p.hb }); return r; }
    r.push_back({ -p.tw / 2, 0, p.tw, p.h - p.tf }); r.push_back({ -p.bf / 2, p.h - p.tf, p.bf, p.tf }); return r;
}
ProfProps ProfPropsOf(const Profile& p)
{
    std::vector<std::vector<double> > R = ProfRects(p);
    for (size_t i = 0; i < R.size(); i++) for (int k = 0; k < 4; k++) R[i][k] /= 1000;
    double A = 0, e = 0, uc = 0, Is = 0, Iw = 0;
    for (size_t i = 0; i < R.size(); i++) A += R[i][2] * R[i][3];
    for (size_t i = 0; i < R.size(); i++) e += R[i][2] * R[i][3] * (R[i][1] + R[i][3] / 2);
    e /= A;
    for (size_t i = 0; i < R.size(); i++) uc += R[i][2] * R[i][3] * (R[i][0] + R[i][2] / 2);
    uc /= A;
    for (size_t i = 0; i < R.size(); i++) Is += R[i][2] * std::pow(R[i][3], 3) / 12 + R[i][2] * R[i][3] * std::pow(R[i][1] + R[i][3] / 2 - e, 2);
    for (size_t i = 0; i < R.size(); i++) Iw += R[i][3] * std::pow(R[i][2], 3) / 12 + R[i][2] * R[i][3] * std::pow(R[i][0] + R[i][2] / 2 - uc, 2);
    ProfProps o; o.A = A; o.e = e; o.Is = Is; o.Iw = Iw; return o;
}

// ---------------------------------------------------------------- scantling / presets
static double JsRound(double x) { return std::floor(x + 0.5); }         // Math.round
static double R5(double x) { return JsRound(x * 2) / 2; }

std::map<std::string, Scant> AutoScant(const Inputs& inp)
{
    const double L = inp.L;
    std::string big = L < 150 ? "HP280x12" : L < 220 ? "HP370x13" : L < 280 ? "T450x12+150x20" : "T550x12+150x25";
    std::string mid = L < 150 ? "HP240x11" : L < 220 ? "HP320x13" : L < 280 ? "HP430x17" : "T450x12+150x20";
    std::map<std::string, double> t;
    t["bot"] = 0.040 * L + 7; t["bilge"] = 0.040 * L + 7; t["side"] = 0.032 * L + 6; t["deck"] = 0.040 * L + 6; t["ib"] = 0.032 * L + 8;
    t["hop"] = 0.030 * L + 6; t["is"] = 0.028 * L + 6; t["top"] = 0.028 * L + 6; t["lb"] = 0.030 * L + 5; t["gir"] = 0.022 * L + 7;
    t["str"] = 0.020 * L + 6; t["co"] = 0.040 * L + 8; t["web"] = 0.020 * L + 6;
    std::map<std::string, std::string> mat, prof;
    mat["bot"] = "AH36"; mat["bilge"] = "AH36"; mat["deck"] = "AH36"; mat["co"] = "AH36";
    prof["bot"] = big; prof["ib"] = big; prof["bilge"] = big; prof["hop"] = big; prof["side"] = mid; prof["is"] = mid; prof["lb"] = mid;
    prof["deck"] = mid; prof["top"] = mid; prof["sf"] = L >= 200 ? "T450x12+150x20" : "T350x11+125x16";
    std::map<std::string, Scant> sc;
    for (int i = 0; i < 14; i++) {
        std::string k = GROUP_KEYS[i]; Scant s;
        if (t.count(k)) { s.t = R5(t[k]); s.hasT = true; } else { s.t = 0; s.hasT = false; }
        s.mat = mat.count(k) ? mat[k] : "AH32";
        s.prof = prof.count(k) ? prof[k] : "";
        sc[k] = s;
    }
    return sc;
}

std::vector<std::string> PresetKeys() { return { "bulk", "tanker", "container" }; }
std::string PresetLabel(const std::string& k)
{
    if (k == "bulk") return "Bulk Carrier (Capesize급, 단일 선측)";
    if (k == "tanker") return "Crude Oil Tanker (Aframax급, 이중 선체)";
    if (k == "container") return "Container Carrier (8,000 TEU급, 이중 선측)";
    return k;
}
Inputs Preset(const std::string& k)
{
    Inputs p;
    if (k == "tanker") {
        p.type = "tanker"; p.L = 239; p.B = 44; p.D = 21; p.T = 14.8; p.Cb = 0.83;
        p.hDB = 2300; p.wDS = 2300; p.R = 2600; p.hHop = 2800; p.wHop = 2800; p.hTop = 0; p.wTop = 0; p.hatchW = 0; p.hCo = 0; p.coCont = false;
        p.nLB = 1; p.yLB = 0; p.fs = 900; p.webN = 5; p.sB = 900; p.sS = 900; p.sD = 900; p.sG = 4500; p.sStr = 4500; p.nWeb = 5;
    } else if (k == "container") {
        p.type = "container"; p.L = 320; p.B = 42.8; p.D = 24.6; p.T = 14.5; p.Cb = 0.65;
        p.hDB = 2000; p.wDS = 2400; p.R = 1800; p.hHop = 0; p.wHop = 0; p.hTop = 0; p.wTop = 0; p.hatchW = 38000; p.hCo = 2300; p.coCont = true;
        p.nLB = 0; p.yLB = 0; p.fs = 800; p.webN = 4; p.sB = 800; p.sS = 800; p.sD = 800; p.sG = 4000; p.sStr = 3000; p.nWeb = 5;
    } else {
        p.type = "bulk"; p.L = 283; p.B = 45; p.D = 24.8; p.T = 18.1; p.Cb = 0.85;
        p.hDB = 2200; p.wDS = 0; p.R = 2000; p.hHop = 4300; p.wHop = 7000; p.hTop = 6500; p.wTop = 11000; p.hatchW = 23000; p.hCo = 1800; p.coCont = false;
        p.nLB = 0; p.yLB = 0; p.fs = 850; p.webN = 3; p.sB = 850; p.sS = 850; p.sD = 850; p.sG = 4250; p.sStr = 0; p.nWeb = 5;
    }
    p.sc = AutoScant(p);
    if (k == "container") { p.sc["deck"].mat = "EH47"; p.sc["co"].mat = "EH47"; p.sc["side"].mat = "AH40"; p.sc["is"].mat = "AH40"; }
    return p;
}

// ---------------------------------------------------------------- geometry helpers
static double SegLen(const Pt& a, const Pt& b) { return std::hypot(b[0] - a[0], b[1] - a[1]); }
static double PolyLen(const Poly& P) { double s = 0; for (size_t i = 1; i < P.size(); i++) s += SegLen(P[i - 1], P[i]); return s; }
struct PtTan { Pt p, u; };
static PtTan PointAt(const Poly& P, double d)
{
    for (size_t i = 1; i < P.size(); i++) {
        double l = SegLen(P[i - 1], P[i]);
        if (d <= l || i == P.size() - 1) {
            double f = std::min(d / l, 1.0); PtTan r;
            r.p = { P[i - 1][0] + (P[i][0] - P[i - 1][0]) * f, P[i - 1][1] + (P[i][1] - P[i - 1][1]) * f };
            r.u = { (P[i][0] - P[i - 1][0]) / l, (P[i][1] - P[i - 1][1]) / l };
            return r;
        }
        d -= l;
    }
    return PtTan();
}
static bool InPoly(const Pt& pt, const Poly& P)
{
    bool c = false;
    for (size_t i = 0, j = P.size() - 1; i < P.size(); j = i++) {
        const Pt &a = P[i], &b = P[j];
        if ((a[1] > pt[1]) != (b[1] > pt[1]) && pt[0] < (b[0] - a[0]) * (pt[1] - a[1]) / (b[1] - a[1]) + a[0]) c = !c;
    }
    return c;
}
static double Area(const Poly& P)
{
    double s = 0;
    for (size_t i = 0; i < P.size(); i++) { const Pt& p = P[i]; const Pt& q = P[(i + 1) % P.size()]; s += p[0] * q[1] - q[0] * p[1]; }
    return std::fabs(s) / 2;
}
static Poly Mir(const Poly& P) { Poly r; for (size_t i = 0; i < P.size(); i++) r.push_back({ -P[i][0], P[i][1] }); return r; }
static Poly Ellipse(double cy, double cz, double a, double b, int n = 20)
{
    Poly r; for (int i = 0; i < n; i++) { double t = (double)i / n * PI * 2; r.push_back({ cy + a * std::cos(t), cz + b * std::sin(t) }); } return r;
}
static bool Near(double v, const std::vector<double>& arr, double tol = 0.06)
{ for (size_t i = 0; i < arr.size(); i++) if (std::fabs(arr[i] - v) < tol) return true; return false; }

// ---------------------------------------------------------------- build
namespace {
struct Ctx {
    const Inputs& I; Model& M;
    Ctx(const Inputs& i, Model& m) : I(i), M(m) {}
    Plate& Add(const std::string& id, const std::string& grp, const std::string& side, const Poly& pts, const std::string& label = "", int strength = -1)
    {
        const Scant& s = I.sc.at(grp);
        Plate o; o.id = id; o.grp = grp; o.side = side; o.pts = pts; o.t = s.t / 1000; o.mat = s.mat; o.strength = strength < 0 ? true : strength != 0; o.label = label;
        M.plates.push_back(o); return M.plates.back();
    }
    void Pair(const std::string& id, const std::string& grp, const Poly& pts, const std::string& label = "", int strength = -1)
    { Add(id + "-P", grp, "P", pts, label, strength); Add(id + "-S", grp, "S", Mir(pts), label, strength); }
    const Plate* PS(const std::string& id) { return M.PlateById(id); }
    void Sys(const Plate* plate, const std::vector<StiffPos>& list)
    {
        if (!plate) return;
        std::string pn = I.sc.at(plate->grp).prof; if (pn.empty() || list.empty()) return;
        Profile p; if (!ParseProf(pn, p)) return;
        StiffSys s; s.id = "SS-" + plate->id; s.grp = plate->grp; s.side = plate->side; s.plate = plate->id; s.prof = pn; s.P = p; s.pr = ProfPropsOf(p); s.list = list; s.t = plate->t;
        M.stiffs.push_back(s);
    }
};
std::vector<StiffPos> MirS(const std::vector<StiffPos>& l) { std::vector<StiffPos> r; for (size_t i = 0; i < l.size(); i++) r.push_back({ -l[i].y, l[i].z, -l[i].ny, l[i].nz }); return r; }
template<class F> std::vector<StiffPos> Lin(double from, double to, double step, F fn)
{ std::vector<StiffPos> r; for (int k = 1; k * step < to + 1e-9; k++) { double v = k * step; if (v > from) r.push_back(fn(v)); } return r; }
std::vector<double> LinD(double from, double to, double step)
{ std::vector<double> r; for (int k = 1; k * step < to + 1e-9; k++) { double v = k * step; if (v > from) r.push_back(v); } return r; }
bool AnyNG(const std::vector<Issue>& v) { for (size_t i = 0; i < v.size(); i++) if (v[i].lv == "NG") return true; return false; }
}

Model Build(const Inputs& inp)
{
    Model M; M.inp = inp; const Inputs& I = inp;
    std::vector<Issue>& issues = M.issues;
    auto mm = [](double v) { return v / 1000; };
    auto NG = [&](const std::string& m) { issues.push_back({ "NG", m }); };
    auto WN = [&](const std::string& m) { issues.push_back({ "WARN", m }); };
    const double L = I.L, B = I.B, D = I.D, T = I.T, Cb = I.Cb, B2 = B / 2;
    const double hDB = mm(I.hDB), wDS = mm(I.wDS), R = mm(I.R), hHop = mm(I.hHop), wHop = mm(I.wHop), hTop = mm(I.hTop), wTop = mm(I.wTop);
    const double hH = mm(I.hatchW) / 2, hCo = mm(I.hCo), yLB = mm(I.yLB); const int nLB = I.nLB;
    const double fs = mm(I.fs), sB = mm(I.sB), sS = mm(I.sS), sD = mm(I.sD), sG = mm(I.sG), sStr = mm(I.sStr);
    const int webN = std::max(1, I.webN), nWeb = std::max(1, I.nWeb);

    if (!(L > 20 && B > 3 && D > 2)) NG("L·B·D 값을 확인하세요.");
    if (!(T > 0 && T < D)) NG("흘수 T는 0보다 크고 D보다 작아야 합니다.");
    if (!(Cb > 0.4 && Cb < 0.95)) NG("Cb는 0.40~0.95 범위로 입력하세요.");
    if (!(hDB > 0.6 && hDB < D / 3)) NG("이중저 높이(hDB)는 600 mm 이상, D/3 미만이어야 합니다.");
    if (!(R > 0.3 && R < std::min(B2, D) / 2)) NG("빌지 반경 R을 확인하세요 (300 mm 초과, B/4·D/2 미만).");
    if (wDS && wDS < 0.8) NG("이중 선측 폭(wDS)은 0(단일 선측) 또는 800 mm 이상이어야 합니다.");
    { double a[4] = { fs, sB, sS, sD }; bool bad = false; for (int i = 0; i < 4; i++) if (!(a[i] >= 0.3 && a[i] <= 1.5)) bad = true; if (bad) NG("Frame·Longi 간격은 300~1,500 mm 범위로 입력하세요."); }
    if (!(sG >= 1.5)) NG("거더 간격은 1,500 mm 이상이어야 합니다.");
    if (hH && hH > B2 - 0.5) NG("Hatch 폭이 너무 큽니다 (B − 1,000 mm 이하).");
    if (nLB == 2 && !(yLB > 1 && yLB < B2 - wDS - 1)) NG("종격벽 2열이면 CL 거리(yLB)를 내측판 안쪽으로 입력하세요.");
    if (std::fabs(L / B) > 9 || L / D > 18) WN("L/B 또는 L/D 비가 일반 범위를 벗어납니다.");
    if (L < 90) WN("L < 90 m: IACS UR S7 최소 단면계수식 적용 범위 밖입니다.");
    if (AnyNG(issues)) { M.ok = false; return M; }

    const bool ds = wDS > 0; const double yIS = B2 - wDS, ySide = ds ? yIS : B2;
    const bool hop = hHop > 0 && wHop > 0; const double yHS = hop ? ySide - wHop : ySide, zHT = hDB + (hop ? hHop : 0);
    const bool top = hTop > 0 && wTop > 0; const double zTL = D - hTop, yTE = ySide - wTop;
    if (yHS < 1.5) NG("Hopper 폭이 너무 커서 내저판이 남지 않습니다.");
    if (top && zTL < zHT + 1) NG("Topside 하단이 Hopper 상단보다 낮습니다.");
    if (top && hH && std::fabs(hH - yTE) > 0.01 && hH > yTE + 0.01) WN("Hatch 폭이 Topside 안쪽 끝보다 넓습니다.");
    if (!ds && !hop && R >= hDB) NG("단일 선측·Hopper 없음이면 R은 hDB보다 작아야 합니다.");

    Poly arc; for (int i = 0; i <= 12; i++) { double a = -PI / 2 + i / 12.0 * PI / 2; arc.push_back({ B2 - R + R * std::cos(a), R + R * std::sin(a) }); }
    Poly outer; outer.push_back({ 0, 0 }); outer.insert(outer.end(), arc.begin(), arc.end()); outer.push_back({ B2, D }); outer.push_back({ 0, D });
    Poly IC;
    if (ds) { IC.push_back({ 0, hDB }); IC.push_back({ yHS, hDB }); if (hop) IC.push_back({ yIS, zHT }); if (top) { IC.push_back({ yIS, zTL }); IC.push_back({ yTE, D }); } else IC.push_back({ yIS, D }); }
    else { IC.push_back({ 0, hDB }); IC.push_back({ yHS, hDB }); if (hop) IC.push_back({ B2, zHT }); }
    {
        Poly chk; const double fr[5] = { 0.02, 0.25, 0.5, 0.75, 0.98 };
        for (size_t i = 1; i < IC.size(); i++) for (int k = 0; k < 5; k++) chk.push_back({ IC[i - 1][0] + (IC[i][0] - IC[i - 1][0]) * fr[k], IC[i - 1][1] + (IC[i][1] - IC[i - 1][1]) * fr[k] });
        bool out = false; for (size_t i = 0; i < chk.size(); i++) if (!InPoly(chk[i], outer)) out = true;
        if (out) NG("내부 선각(내저판·Hopper·내측판)이 외판 밖으로 나갑니다. 빌지 반경·Hopper 치수를 확인하세요.");
    }
    if (!ds && hop && zHT < R + 0.2) NG("Hopper 상단이 빌지 원호보다 낮습니다 (hDB + Hopper 높이 > R + 200 mm).");
    if (ds) {
        auto segD = [](const Pt& p, const Pt& a, const Pt& b) {
            double dx = b[0] - a[0], dy = b[1] - a[1], l2 = dx * dx + dy * dy, t = std::max(0.0, std::min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2));
            return std::hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy); };
        double dmin = std::numeric_limits<double>::infinity();
        for (size_t i = 1; i < IC.size(); i++) for (double f = 0; f <= 1.0001; f += 0.05) {
            Pt q = { IC[i - 1][0] + (IC[i][0] - IC[i - 1][0]) * f, IC[i - 1][1] + (IC[i][1] - IC[i - 1][1]) * f };
            if (q[1] > D - 0.3) continue;
            for (size_t j = 1; j < outer.size() - 1; j++) dmin = std::min(dmin, segD(q, outer[j - 1], outer[j]));
        }
        if (dmin < 0.5) NG("이중 선체 간격이 " + Fmt(dmin * 1000, 0) + " mm로 너무 좁습니다 (빌지부 확인).");
        else if (dmin < 1.0) WN("이중 선체 최소 간격 " + Fmt(dmin * 1000, 0) + " mm — 1,000 mm 미만입니다 (MARPOL 등 확인 필요).");
        if (I.type == "tanker" && hDB < std::max(1.0, std::min(B / 15, 2.0)) - 1e-6) WN("이중저 높이가 MARPOL 기준값 min(B/15, 2.0 m) = " + Fmt(std::min(B / 15, 2.0), 2) + " m보다 낮습니다.");
    }
    if (AnyNG(issues)) { M.ok = false; return M; }

    // ---------- grid ----------
    const double webSp = webN * fs; const int FRm = (int)JsRound(L / 2 / webSp) * webN;
    std::vector<int> webFR; for (int i = 0; i < nWeb; i++) webFR.push_back(FRm + (i - nWeb / 2) * webN);
    const double x0 = webFR.front() * fs - webSp / 2, x1 = webFR.back() * fs + webSp / 2, xm = FRm * fs;
    for (int f = (int)std::ceil(x0 / fs - 1e-6); f * fs <= x1 + 1e-6; f++) {
        Frame F; F.name = "FR" + std::to_string(f); F.fr = f; F.x = f * fs; F.web = std::find(webFR.begin(), webFR.end(), f) != webFR.end(); M.frames.push_back(F);
    }

    // ---------- plate systems ----------
    Ctx C(I, M);
    C.Add("BOT", "bot", "C", { { -(B2 - R), 0 }, { B2 - R, 0 } });
    C.Pair("BLG", "bilge", arc);
    C.Pair("SID", "side", { { B2, R }, { B2, D } });
    if (hH > 0) C.Pair("DCK", "deck", { { hH, D }, { B2, D } }); else C.Add("DCK", "deck", "C", { { -B2, D }, { B2, D } });
    C.Add("IB", "ib", "C", { { -yHS, hDB }, { yHS, hDB } });
    if (hop) C.Pair("HOP", "hop", { { yHS, hDB }, { ySide, zHT } });
    if (ds) C.Pair("INS", "is", { { yIS, zHT }, { yIS, top ? zTL : D } });
    if (top) C.Pair("TSS", "top", { { ySide, zTL }, { yTE, D } });
    std::vector<double> lbY; if (nLB == 1) lbY = { 0 }; else if (nLB == 2) lbY = { yLB, -yLB };
    if (nLB == 1) C.Add("LBH", "lb", "C", { { 0, hDB }, { 0, D } });
    if (nLB == 2) C.Pair("LBH", "lb", { { yLB, hDB }, { yLB, D } });
    std::vector<double> girY = { 0 }; for (int k = 1; k * sG < yHS - 0.4; k++) girY.push_back(k * sG);
    C.Add("GIR-CL", "gir", "C", { { 0, 0 }, { 0, hDB } }, "CL");
    for (size_t i = 1; i < girY.size(); i++) C.Pair("GIR-" + std::to_string(i), "gir", { { girY[i], 0 }, { girY[i], hDB } }, "No." + std::to_string(i));
    std::vector<double> strZ; if (ds && sStr > 0) for (double z = zHT + sStr; z < (top ? zTL : D) - 0.8; z += sStr) strZ.push_back(z);
    for (size_t i = 0; i < strZ.size(); i++) C.Pair("STR-" + std::to_string(i + 1), "str", { { yIS, strZ[i] }, { B2, strZ[i] } }, "No." + std::to_string(i + 1));
    if (hH > 0 && hCo > 0) {
        C.Pair("COA", "co", { { hH, D }, { hH, D + hCo } }, "Side", I.coCont ? 1 : 0);
        C.Pair("COT", "co", { { hH - 0.15, D + hCo }, { hH + 0.75, D + hCo } }, "Top", I.coCont ? 1 : 0);
    }

    // ---------- stiffener systems ----------
    std::vector<double> allG = girY; for (size_t i = 0; i < girY.size(); i++) allG.push_back(-girY[i]);
    const std::vector<double>& lbAll = lbY;
    {
        std::vector<double> ys; for (int k = 1; k * sB < B2 - R - 0.1; k++) ys.push_back(k * sB);
        auto both = [&](const std::vector<double>& v, bool noG) {
            std::vector<double> r = v; for (size_t i = 0; i < v.size(); i++) r.push_back(-v[i]);
            std::vector<double> f; for (size_t i = 0; i < r.size(); i++) if ((!noG || !Near(r[i], allG)) && !Near(r[i], lbAll)) f.push_back(r[i]);
            std::stable_sort(f.begin(), f.end()); return f; };
        std::vector<StiffPos> l;
        for (double y : both(ys, true)) l.push_back({ y, 0, 0, 1 });
        C.Sys(C.PS("BOT"), l);
        std::vector<double> yi; for (size_t i = 0; i < ys.size(); i++) if (ys[i] < yHS - 0.15) yi.push_back(ys[i]);
        l.clear(); for (double y : both(yi, true)) l.push_back({ y, hDB, 0, -1 });
        C.Sys(C.PS("IB"), l);
        if (hH > 0) { std::vector<StiffPos> d = Lin(hH + 0.15, B2 - 0.2, sD, [&](double y) { return StiffPos{ y, D, 0, -1 }; }); C.Sys(C.PS("DCK-P"), d); C.Sys(C.PS("DCK-S"), MirS(d)); }
        else {
            std::vector<double> yd; for (int k = 1; k * sD < B2 - 0.2; k++) yd.push_back(k * sD);
            l.clear(); for (double y : both(yd, false)) l.push_back({ y, D, 0, -1 });
            C.Sys(C.PS("DCK"), l);
        }
    }
    {   // bilge
        double al = PI * R / 2; int n = std::max(0, (int)JsRound(al / sB) - 1); std::vector<StiffPos> l;
        for (int i = 1; i <= n; i++) { double a = -PI / 2 + (double)i / (n + 1) * PI / 2; l.push_back({ B2 - R + R * std::cos(a), R + R * std::sin(a), -std::cos(a), -std::sin(a) }); }
        C.Sys(C.PS("BLG-P"), l); C.Sys(C.PS("BLG-S"), MirS(l));
    }
    {   // side shell
        std::vector<StiffPos> l;
        for (double z : LinD(R + 0.15, D - 0.2, sS)) if ((ds || z < zHT - 0.1 || (top && z > zTL + 0.1)) && !Near(z, strZ, 0.1)) l.push_back({ B2, z, -1, 0 });
        C.Sys(C.PS("SID-P"), l); C.Sys(C.PS("SID-S"), MirS(l));
    }
    if (ds) {
        double zt = top ? zTL : D; std::vector<StiffPos> l;
        for (double z : LinD(zHT + 0.15, zt - 0.2, sS)) if (!Near(z, strZ, 0.1)) l.push_back({ yIS, z, 1, 0 });
        C.Sys(C.PS("INS-P"), l); C.Sys(C.PS("INS-S"), MirS(l));
    }
    auto along = [](const Pt& a, const Pt& b, double step, const Pt& n) {
        Poly P = { a, b }; double Ln = PolyLen(P); std::vector<StiffPos> r;
        for (double d = step; d < Ln - 0.15; d += step) { PtTan q = PointAt(P, d); r.push_back({ q.p[0], q.p[1], n[0], n[1] }); }
        return r; };
    if (hop) { Pt a = { yHS, hDB }, b = { ySide, zHT }; double l0 = SegLen(a, b); Pt n = { (b[1] - a[1]) / l0, -(b[0] - a[0]) / l0 }; std::vector<StiffPos> l = along(a, b, sB, n); C.Sys(C.PS("HOP-P"), l); C.Sys(C.PS("HOP-S"), MirS(l)); }
    if (top) { Pt a = { ySide, zTL }, b = { yTE, D }; double l0 = SegLen(a, b); Pt n = { (b[1] - a[1]) / l0, -(b[0] - a[0]) / l0 }; std::vector<StiffPos> l = along(a, b, sD, n); C.Sys(C.PS("TSS-P"), l); C.Sys(C.PS("TSS-S"), MirS(l)); }
    if (nLB == 1) C.Sys(C.PS("LBH"), Lin(hDB + 0.2, D - 0.2, sS, [&](double z) { return StiffPos{ 0, z, 1, 0 }; }));
    if (nLB == 2) { std::vector<StiffPos> l = Lin(hDB + 0.2, D - 0.2, sS, [&](double z) { return StiffPos{ yLB, z, 1, 0 }; }); C.Sys(C.PS("LBH-P"), l); C.Sys(C.PS("LBH-S"), MirS(l)); }

    // ---------- transverse members ----------
    const double tw = I.sc.at("web").t / 1000;
    std::vector<Poly> holesDB;
    { std::vector<double> bays = girY; bays.push_back(yHS);
      for (size_t i = 0; i + 1 < bays.size(); i++) { double w = bays[i + 1] - bays[i], a = std::min(0.4, w / 2 - 0.3), b = std::min(0.3, hDB / 2 - 0.35); if (a > 0.15 && b > 0.12) holesDB.push_back(Ellipse((bays[i] + bays[i + 1]) / 2, hDB / 2, a, b)); } }
    std::vector<Poly> holesDS;
    if (ds && wDS >= 1.4) {
        std::vector<double> zs = { zHT }; zs.insert(zs.end(), strZ.begin(), strZ.end()); zs.push_back(top ? zTL : D);
        for (size_t i = 0; i + 1 < zs.size(); i++) { double h = zs[i + 1] - zs[i]; if (h > 1.6) holesDS.push_back(Ellipse(yIS + wDS / 2, (zs[i] + zs[i + 1]) / 2, std::min(0.4, wDS / 2 - 0.35), std::min(0.6, h / 2 - 0.5))); }
    }
    std::vector<PolyWithHoles> ringPolys;
    if (ds) {
        Poly inner(IC.rbegin(), IC.rend()), c;
        for (size_t i = 0; i + 1 < outer.size(); i++) if (!(outer[i][0] == B2 && outer[i][1] == D)) c.push_back(outer[i]);
        c.push_back({ B2, D }); c.insert(c.end(), inner.begin(), inner.end());
        PolyWithHoles r; r.c = c; r.h = holesDB; r.h.insert(r.h.end(), holesDS.begin(), holesDS.end()); ringPolys.push_back(r);
    } else {
        Poly lowOuter; lowOuter.push_back({ 0, 0 }); lowOuter.insert(lowOuter.end(), arc.begin(), arc.end()); if (hop) lowOuter.push_back({ B2, zHT });
        Poly low;
        if (hop) { low = lowOuter; low.push_back({ yHS, hDB }); low.push_back({ 0, hDB }); }
        else { for (size_t i = 0; i < lowOuter.size(); i++) if (lowOuter[i][1] <= hDB) low.push_back(lowOuter[i]); low.push_back({ B2, hDB }); low.push_back({ 0, hDB }); }
        PolyWithHoles r; r.c = low; r.h = holesDB; ringPolys.push_back(r);
        if (top) { PolyWithHoles t2; t2.c = { { B2, zTL }, { B2, D }, { yTE, D } }; ringPolys.push_back(t2); }
    }
    double ringArea = 0;
    for (size_t i = 0; i < ringPolys.size(); i++) { double a = 0; for (size_t k = 0; k < ringPolys[i].h.size(); k++) a += Area(ringPolys[i].h[k]); ringArea += Area(ringPolys[i].c) - a; }
    ringArea *= 2;
    for (size_t w = 0; w < webFR.size(); w++) {
        int f = webFR[w]; Member m; m.id = "TW-FR" + std::to_string(f); m.grp = "web"; m.mtype = ds ? "Transverse Web Ring" : "Floor + Hopper/Topside Web";
        m.fr = f; m.x = f * fs; m.t = tw; m.area = ringArea;
        for (size_t i = 0; i < ringPolys.size(); i++) {
            m.polys.push_back(ringPolys[i]);
            PolyWithHoles mr; mr.c = Mir(ringPolys[i].c); for (size_t k = 0; k < ringPolys[i].h.size(); k++) mr.h.push_back(Mir(ringPolys[i].h[k])); m.polys.push_back(mr);
        }
        M.members.push_back(m);
    }
    if (!ds) {
        Profile p; if (!ParseProf(I.sc.at("sf").prof.empty() ? "T450x12+150x20" : I.sc.at("sf").prof, p)) ParseProf("T450x12+150x20", p);
        const double tS = I.sc.at("side").t / 1000, zb = zHT, zt = top ? zTL : D, h = p.h / 1000, t1 = p.tw / 1000;
        const double bf = (p.bf ? p.bf : p.tw * 2.5) / 1000, tf = (p.tf ? p.tf : p.tw) / 1000; (void)bf; (void)t1;
        const double yOut = B2 - tS / 2;
        auto boxes = [&](double s) { std::vector<Box> v;
            v.push_back({ { { s * yOut, zb }, { s * (yOut - h), zb }, { s * (yOut - h), zt }, { s * yOut, zt } }, t1 });
            v.push_back({ { { s * (yOut - h), zb }, { s * (yOut - h + tf), zb }, { s * (yOut - h + tf), zt }, { s * (yOut - h), zt } }, bf });
            return v; };
        const double a1 = ProfPropsOf(p).A * (zt - zb) * 2;
        for (size_t i = 0; i < M.frames.size(); i++) {
            const Frame& F = M.frames[i]; Member m; m.id = "SF-" + F.name; m.grp = "sf"; m.mtype = "Side Frame (P/S)"; m.fr = F.fr; m.x = F.x; m.prof = p.name;
            std::vector<Box> b1 = boxes(1), b2 = boxes(-1); m.boxes = b1; m.boxes.insert(m.boxes.end(), b2.begin(), b2.end());
            m.area = 0; m.vol = a1; m.hasVol = true; M.members.push_back(m);
        }
    }
    if (ds && hH == 0) {
        const double dDT = std::max(0.8, JsRound(0.045 * B * 10) / 10), tD = I.sc.at("deck").t / 1000, zt = D - tD / 2, bf = 0.2, tf = 0.02;
        for (size_t w = 0; w < webFR.size(); w++) {
            int f = webFR[w]; Member m; m.id = "DT-FR" + std::to_string(f); m.grp = "web"; m.mtype = "Deck Transverse"; m.fr = f; m.x = f * fs; m.t = tw;
            m.boxes.push_back({ { { -yIS, zt - dDT }, { yIS, zt - dDT }, { yIS, zt }, { -yIS, zt } }, tw });
            m.boxes.push_back({ { { -yIS, zt - dDT }, { yIS, zt - dDT }, { yIS, zt - dDT + tf }, { -yIS, zt - dDT + tf } }, bf });
            m.area = 0; m.vol = (2 * yIS) * (dDT * tw + bf * tf); m.hasVol = true; M.members.push_back(m);
        }
    }

    Geo& g = M.geo;
    g.B = B; g.B2 = B2; g.D = D; g.T = T; g.L = L; g.R = R; g.hDB = hDB; g.wDS = wDS; g.yIS = yIS; g.ySide = ySide; g.yHS = yHS; g.zHT = zHT; g.zTL = zTL; g.yTE = yTE;
    g.hH = hH; g.hCo = hCo; g.ds = ds; g.hop = hop; g.top = top; g.arc = arc; g.outer = outer; g.IC = IC; g.girY = girY; g.strZ = strZ; g.lbY = lbY;
    g.x0 = x0; g.x1 = x1; g.xm = xm; g.fs = fs; g.webSp = webSp;
    M.webFR = webFR; M.FRm = FRm; M.ok = true;
    M.props = SectionProps(M);
    double transVol = 0; for (size_t i = 0; i < M.members.size(); i++) transVol += M.members[i].hasVol ? M.members[i].vol : M.members[i].area * M.members[i].t;
    M.props.wTrans = transVol * 7.85 / (x1 - x0);
    if (M.props.rd < 1) WN("갑판 단면계수 부족: Z_deck " + Fmt(M.props.Zd, 2) + " m³ < 최소 " + Fmt(M.props.Wd, 2) + " m³ — \"Scantling 자동 조정\"으로 보강하세요.");
    if (M.props.rb < 1) WN("선저 단면계수 부족: Z_bottom " + Fmt(M.props.Zb, 2) + " m³ < 최소 " + Fmt(M.props.Wb, 2) + " m³.");
    return M;
}

// ---------------------------------------------------------------- section properties
Props SectionProps(const Model& M)
{
    struct El { double A, z, Io; };
    std::vector<El> el;
    for (size_t k = 0; k < M.plates.size(); k++) {
        const Plate& p = M.plates[k]; if (!p.strength) continue;
        for (size_t i = 1; i < p.pts.size(); i++) {
            const Pt &a = p.pts[i - 1], &b = p.pts[i]; double l = SegLen(a, b), A = l * p.t, dz = b[1] - a[1];
            el.push_back({ A, (a[1] + b[1]) / 2, A * dz * dz / 12 });
        }
    }
    for (size_t k = 0; k < M.stiffs.size(); k++) {
        const StiffSys& s = M.stiffs[k];
        for (size_t i = 0; i < s.list.size(); i++) {
            const StiffPos& q = s.list[i]; double z = q.z + q.nz * (s.t / 2 + s.pr.e), nz2 = q.nz * q.nz;
            el.push_back({ s.pr.A, z, s.pr.Is * nz2 + s.pr.Iw * (1 - nz2) });
        }
    }
    double A = 0, Az = 0; for (size_t i = 0; i < el.size(); i++) A += el[i].A;
    for (size_t i = 0; i < el.size(); i++) Az += el[i].A * el[i].z;
    double NA = Az / A, Iy = 0;
    for (size_t i = 0; i < el.size(); i++) Iy += el[i].Io + el[i].A * std::pow(el[i].z - NA, 2);
    const Geo& g = M.geo; const double L = M.inp.L;
    Props P;
    P.A = A; P.NA = NA; P.I = Iy; P.Zd = Iy / (g.D - NA); P.Zb = Iy / NA;
    P.cn = L <= 300 ? 10.75 - std::pow(std::max(0.0, 300 - L) / 100, 1.5) : L <= 350 ? 10.75 : 10.75 - std::pow((L - 350) / 150, 1.5);
    double kd = MatK(M.inp.sc.at("deck").mat), kb = MatK(M.inp.sc.at("bot").mat); if (!kd) kd = 1; if (!kb) kb = 1;
    P.kd = kd; P.kb = kb;
    double W0 = P.cn * L * L * g.B * (M.inp.Cb + 0.7) * 1e-6;
    P.Wd = W0 * kd; P.Wb = W0 * kb; P.rd = P.Zd / P.Wd; P.rb = P.Zb / P.Wb; P.wLong = A * 7.85; P.nEl = (int)el.size(); P.wTrans = 0;
    return P;
}

// ---------------------------------------------------------------- auto size
AutoSizeResult AutoSize(const Inputs& inp)
{
    AutoSizeResult res; Inputs W = inp;
    const char* UPk[5] = { "deck", "top", "side", "is", "co" }; const double UPv[5] = { 50, 35, 45, 45, 90 };
    const char* DNk[3] = { "bot", "bilge", "ib" };             const double DNv[3] = { 40, 40, 40 };
    std::map<std::string, double> before; std::vector<std::string> order;
    for (int i = 0; i < 5; i++) { before[UPk[i]] = W.sc[UPk[i]].t; order.push_back(UPk[i]); }
    for (int i = 0; i < 3; i++) { before[DNk[i]] = W.sc[DNk[i]].t; order.push_back(DNk[i]); }
    Model M = Build(W);
    if (!M.ok) { res.ok = false; res.inp = W; res.model = M; return res; }
    auto has = [&](const std::string& k) { for (size_t i = 0; i < M.plates.size(); i++) if (M.plates[i].grp == k && M.plates[i].strength) return true; return false; };
    auto bump = [&](const char* const* ks, const double* vs, int n) { bool ch = false; for (int i = 0; i < n; i++) if (has(ks[i]) && W.sc[ks[i]].t < vs[i]) { W.sc[ks[i]].t += 0.5; ch = true; } return ch; };
    for (int i = 0; i < 200 && (M.props.rd < 1 || M.props.rb < 1); i++) {
        bool ch = false;
        if (M.props.rd < 1) ch = bump(UPk, UPv, 5) || ch;
        if (M.props.rb < 1) ch = bump(DNk, DNv, 3) || ch;
        if (!ch) break;
        M = Build(W);
    }
    for (size_t i = 0; i < order.size(); i++) if (before[order[i]] != W.sc[order[i]].t) res.log.push_back({ order[i], before[order[i]], W.sc[order[i]].t });
    res.ok = M.props.rd >= 1 && M.props.rb >= 1; res.inp = W; res.model = M;
    return res;
}

// ---------------------------------------------------------------- exports
static std::string JStr(const std::string& s)
{
    std::string r = "\"";
    for (size_t i = 0; i < s.size(); i++) { char c = s[i]; if (c == '"' || c == '\\') { r += '\\'; r += c; } else if (c == '\n') r += "\\n"; else r += c; }
    return r + "\"";
}
static std::string JNum(double v)
{
    if (v == (long long)v && std::fabs(v) < 1e15) return std::to_string((long long)v);
    char b[40]; std::snprintf(b, sizeof b, "%.15g", v); return b;
}
static long long MmI(double m) { return (long long)JsRound(m * 1000); }
static double Fixed(double v, int d) { char b[64]; std::snprintf(b, sizeof b, "%.*f", d, v); return std::atof(b); }

static std::string InputsJson(const Inputs& I)
{
    std::ostringstream o;
    o << "{\"type\":" << JStr(I.type) << ",\"L\":" << JNum(I.L) << ",\"B\":" << JNum(I.B) << ",\"D\":" << JNum(I.D) << ",\"T\":" << JNum(I.T) << ",\"Cb\":" << JNum(I.Cb)
      << ",\"hDB\":" << JNum(I.hDB) << ",\"wDS\":" << JNum(I.wDS) << ",\"R\":" << JNum(I.R) << ",\"hHop\":" << JNum(I.hHop) << ",\"wHop\":" << JNum(I.wHop)
      << ",\"hTop\":" << JNum(I.hTop) << ",\"wTop\":" << JNum(I.wTop) << ",\"hatchW\":" << JNum(I.hatchW) << ",\"hCo\":" << JNum(I.hCo) << ",\"coCont\":" << (I.coCont ? "true" : "false")
      << ",\"nLB\":" << I.nLB << ",\"yLB\":" << JNum(I.yLB) << ",\"fs\":" << JNum(I.fs) << ",\"webN\":" << I.webN << ",\"sB\":" << JNum(I.sB) << ",\"sS\":" << JNum(I.sS)
      << ",\"sD\":" << JNum(I.sD) << ",\"sG\":" << JNum(I.sG) << ",\"sStr\":" << JNum(I.sStr) << ",\"nWeb\":" << I.nWeb << ",\"sc\":{";
    for (int i = 0; i < 14; i++) {
        const Scant& s = I.sc.at(GROUP_KEYS[i]);
        o << (i ? "," : "") << JStr(GROUP_KEYS[i]) << ":{\"t\":" << (s.hasT ? JNum(s.t) : std::string("null")) << ",\"mat\":" << JStr(s.mat) << ",\"prof\":" << JStr(s.prof) << "}";
    }
    o << "}}";
    return o.str();
}

std::string BuildPlanJson(const Model& M, const std::string& gen)
{
    const Geo& g = M.geo; const Inputs& I = M.inp; std::ostringstream o;
    o << "{\"schema\":\"HWO.SFD.Midship.BuildPlan/v1\",\"generated\":" << JStr(gen) << ",\"units\":\"mm\",\"coordinate\":\"X fwd from AP · Y port · Z up from BL\","
      << "\"note\":\"Scantling은 가정값(선급 계산 아님). CAA/EKL로 3DEXPERIENCE SFD 객체 생성 시 입력용.\",\"input\":" << InputsJson(I) << ",\"grid\":{\"frameSystem\":{\"spacing\":" << JNum(I.fs) << ",\"frames\":[";
    for (size_t i = 0; i < M.frames.size(); i++) o << (i ? "," : "") << "{\"name\":" << JStr(M.frames[i].name) << ",\"x\":" << MmI(M.frames[i].x) << ",\"web\":" << (M.frames[i].web ? "true" : "false") << "}";
    o << "]},\"longitudinalPlanes\":[";
    std::vector<long long> ys; std::set<long long> seen;
    for (size_t k = 0; k < M.stiffs.size(); k++) for (size_t i = 0; i < M.stiffs[k].list.size(); i++) {
        const StiffPos& q = M.stiffs[k].list[i];
        if (q.nz != 0 && std::fabs(q.ny) < 1e-6) { long long y = MmI(std::fabs(q.y)); if (seen.insert(y).second) ys.push_back(y); }
    }
    std::sort(ys.begin(), ys.end());
    for (size_t i = 0; i < ys.size(); i++) o << (i ? "," : "") << "{\"name\":\"LP" << (long long)JsRound(ys[i] / I.sB) << "\",\"y\":" << ys[i] << "}";
    o << "],\"deckPlanes\":[{\"name\":\"BL\",\"z\":0},{\"name\":\"IB\",\"z\":" << MmI(g.hDB) << "},{\"name\":\"UD\",\"z\":" << MmI(g.D) << "}]},\"plateSystems\":[";
    for (size_t k = 0; k < M.plates.size(); k++) {
        const Plate& p = M.plates[k];
        o << (k ? "," : "") << "{\"id\":" << JStr(p.id) << ",\"type\":" << JStr(Group(p.grp)->en) << ",\"side\":" << JStr(p.side) << ",\"support\":{\"plane\":\"YZ section\",\"polyline\":[";
        for (size_t i = 0; i < p.pts.size(); i++) o << (i ? "," : "") << "[" << MmI(p.pts[i][0]) << "," << MmI(p.pts[i][1]) << "]";
        o << "]},\"xRange\":[" << MmI(g.x0) << "," << MmI(g.x1) << "],\"thickness\":" << JNum(JsRound(p.t * 10000) / 10) << ",\"material\":" << JStr(p.mat) << ",\"longitudinalStrength\":" << (p.strength ? "true" : "false") << "}";
    }
    o << "],\"stiffenerSystems\":[";
    for (size_t k = 0; k < M.stiffs.size(); k++) {
        const StiffSys& s = M.stiffs[k];
        o << (k ? "," : "") << "{\"id\":" << JStr(s.id) << ",\"onPlate\":" << JStr(s.plate) << ",\"profile\":" << JStr(s.prof) << ",\"count\":" << s.list.size() << ",\"orientation\":\"normal toward stiffener side\",\"positions\":[";
        for (size_t i = 0; i < s.list.size(); i++) o << (i ? "," : "") << "{\"y\":" << MmI(s.list[i].y) << ",\"z\":" << MmI(s.list[i].z) << ",\"n\":[" << JNum(Fixed(s.list[i].ny, 3)) << "," << JNum(Fixed(s.list[i].nz, 3)) << "]}";
        o << "]}";
    }
    o << "],\"members\":[";
    for (size_t k = 0; k < M.members.size(); k++) {
        const Member& m = M.members[k];
        o << (k ? "," : "") << "{\"id\":" << JStr(m.id) << ",\"type\":" << JStr(m.mtype) << ",\"frame\":\"FR" << m.fr << "\",\"x\":" << MmI(m.x) << ",\"thickness\":"
          << (m.t ? JNum(JsRound(m.t * 10000) / 10) : std::string("null")) << ",\"profile\":" << (m.prof.empty() ? std::string("null") : JStr(m.prof)) << "}";
    }
    const Props& P = M.props;
    o << "],\"sectionProperties\":{\"area_m2\":" << JNum(Fixed(P.A, 4)) << ",\"NA_m\":" << JNum(Fixed(P.NA, 3)) << ",\"I_m4\":" << JNum(Fixed(P.I, 3)) << ",\"Zdeck_m3\":" << JNum(Fixed(P.Zd, 3))
      << ",\"Zbottom_m3\":" << JNum(Fixed(P.Zb, 3)) << ",\"WminDeck_m3\":" << JNum(Fixed(P.Wd, 3)) << ",\"WminBottom_m3\":" << JNum(Fixed(P.Wb, 3))
      << ",\"rule\":\"IACS UR S7 Wmin = cn·L²·B·(Cb+0.7)·k (참고용)\"}}";
    return o.str();
}

static std::string CsvCell(const std::string& v)
{
    if (v.find_first_of("\",\n") == std::string::npos) return v;
    std::string r = "\""; for (size_t i = 0; i < v.size(); i++) { if (v[i] == '"') r += "\"\""; else r += v[i]; } return r + "\"";
}
static std::string F1(double v) { char b[40]; std::snprintf(b, sizeof b, "%.1f", v); return b; }
std::string ScantCsv(const Model& M)
{
    std::string out = "\xEF\xBB\xBF" "ID,Group,Side,Thickness_mm,Material,Stiffener,Stiffener_Count,Longitudinal_Strength";
    for (size_t k = 0; k < M.plates.size(); k++) {
        const Plate& p = M.plates[k]; const StiffSys* s = M.StiffOfPlate(p.id);
        std::vector<std::string> r = { p.id, Group(p.grp)->en, p.side, F1(p.t * 1000), p.mat, s ? s->prof : "", std::to_string(s ? s->list.size() : 0), p.strength ? "Y" : "N" };
        out += "\r\n"; for (size_t i = 0; i < r.size(); i++) out += (i ? "," : "") + CsvCell(r[i]);
    }
    for (size_t k = 0; k < M.members.size(); k++) {
        const Member& m = M.members[k];
        std::vector<std::string> r = { m.id, m.mtype, "P/S", m.t ? F1(m.t * 1000) : "", m.t ? M.inp.sc.at("web").mat : M.inp.sc.at("sf").mat, m.prof, "", "N" };
        out += "\r\n"; for (size_t i = 0; i < r.size(); i++) out += (i ? "," : "") + CsvCell(r[i]);
    }
    return out;
}

// ---------------------------------------------------------------- spec text
std::string InputsToText(const Inputs& I)
{
    std::ostringstream o; o.precision(15);
    o << "type=" << I.type << "\nL=" << I.L << "\nB=" << I.B << "\nD=" << I.D << "\nT=" << I.T << "\nCb=" << I.Cb << "\nhDB=" << I.hDB << "\nwDS=" << I.wDS << "\nR=" << I.R
      << "\nhHop=" << I.hHop << "\nwHop=" << I.wHop << "\nhTop=" << I.hTop << "\nwTop=" << I.wTop << "\nhatchW=" << I.hatchW << "\nhCo=" << I.hCo << "\ncoCont=" << (I.coCont ? 1 : 0)
      << "\nnLB=" << I.nLB << "\nyLB=" << I.yLB << "\nfs=" << I.fs << "\nwebN=" << I.webN << "\nsB=" << I.sB << "\nsS=" << I.sS << "\nsD=" << I.sD << "\nsG=" << I.sG
      << "\nsStr=" << I.sStr << "\nnWeb=" << I.nWeb << "\n";
    for (int i = 0; i < 14; i++) { const Scant& s = I.sc.at(GROUP_KEYS[i]); o << "sc." << GROUP_KEYS[i] << "=" << (s.hasT ? s.t : -1) << ";" << s.mat << ";" << s.prof << "\n"; }
    return o.str();
}
bool InputsFromText(const std::string& text, Inputs& I)
{
    std::istringstream in(text); std::string line; int n = 0;
    if (I.sc.empty()) I.sc = AutoScant(I);
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t eq = line.find('='); if (eq == std::string::npos || line[0] == '#') continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1); double d = std::atof(v.c_str()); n++;
        if (k == "type") I.type = v; else if (k == "L") I.L = d; else if (k == "B") I.B = d; else if (k == "D") I.D = d; else if (k == "T") I.T = d; else if (k == "Cb") I.Cb = d;
        else if (k == "hDB") I.hDB = d; else if (k == "wDS") I.wDS = d; else if (k == "R") I.R = d; else if (k == "hHop") I.hHop = d; else if (k == "wHop") I.wHop = d;
        else if (k == "hTop") I.hTop = d; else if (k == "wTop") I.wTop = d; else if (k == "hatchW") I.hatchW = d; else if (k == "hCo") I.hCo = d; else if (k == "coCont") I.coCont = d != 0;
        else if (k == "nLB") I.nLB = (int)d; else if (k == "yLB") I.yLB = d; else if (k == "fs") I.fs = d; else if (k == "webN") I.webN = (int)d; else if (k == "sB") I.sB = d;
        else if (k == "sS") I.sS = d; else if (k == "sD") I.sD = d; else if (k == "sG") I.sG = d; else if (k == "sStr") I.sStr = d; else if (k == "nWeb") I.nWeb = (int)d;
        else if (k.compare(0, 3, "sc.") == 0 && Group(k.substr(3))) {
            Scant s; size_t a = v.find(';'), b = a == std::string::npos ? a : v.find(';', a + 1);
            double t = std::atof(v.substr(0, a).c_str()); s.hasT = t >= 0; s.t = s.hasT ? t : 0;
            if (a != std::string::npos) s.mat = v.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
            if (b != std::string::npos) s.prof = v.substr(b + 1);
            I.sc[k.substr(3)] = s;
        } else n--;
    }
    return n > 0;
}

}} // namespace hwo::mid
