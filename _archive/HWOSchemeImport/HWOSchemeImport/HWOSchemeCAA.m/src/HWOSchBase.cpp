// HWOSchBase.cpp - JS-compatible helpers, scheme text, GenTab tables, profiles, folder
//   port of scheme_core.js : splitTop / statements / attrs / expand / Tables / prof / readFolder
#include "HWOSchCore.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <regex>
#include <sstream>

namespace hwosch {

// ================================================================ JS helpers
static std::string ExpFormat(double v, int prec) { char b[64]; std::snprintf(b, sizeof b, "%.*e", prec, v); return b; }

std::string JsNum(double v) {
    if (std::isnan(v)) return "NaN";
    if (std::isinf(v)) return v > 0 ? "Infinity" : "-Infinity";
    if (v == 0) return "0";
    // shortest round-trip digits
    std::string e;
    for (int p = 0; p <= 16; ++p) { e = ExpFormat(v, p); if (std::strtod(e.c_str(), nullptr) == v) break; }
    bool neg = e[0] == '-'; size_t s = neg ? 1 : 0;
    size_t ep = e.find('e');
    std::string mant = e.substr(s, ep - s); int ex = std::atoi(e.c_str() + ep + 1);
    std::string dg; for (char c : mant) if (c != '.') dg += c;
    while (dg.size() > 1 && dg.back() == '0') dg.pop_back();
    int k = (int)dg.size(), n = ex + 1;      // value = 0.dg * 10^n
    std::string out;
    if (k <= n && n <= 21) { out = dg + std::string(n - k, '0'); }
    else if (0 < n && n <= 21) { out = dg.substr(0, n) + "." + dg.substr(n); }
    else if (-6 < n && n <= 0) { out = "0." + std::string(-n, '0') + dg; }
    else { std::string m = dg.substr(0, 1); if (k > 1) m += "." + dg.substr(1); int x = n - 1; out = m + "e" + (x >= 0 ? "+" : "-") + std::to_string(std::abs(x)); }
    return (neg ? "-" : "") + out;
}

std::string JsFixed(double v, int digits) {
    if (std::isnan(v)) return "NaN";
    if (std::fabs(v) >= 1e21) return JsNum(v);
    bool neg = v < 0; double a = std::fabs(v);
    char b[512]; std::snprintf(b, sizeof b, "%.*f", digits + 40, a);   // exact decimal expansion (glibc / UCRT)
    std::string s = b; size_t dot = s.find('.');
    std::string ip = s.substr(0, dot), fp = s.substr(dot + 1);
    std::string keep = ip + fp.substr(0, digits); bool up = fp[digits] >= '5';   // ties -> larger n (round half up on magnitude)
    if (up) { int i = (int)keep.size() - 1; while (i >= 0) { if (keep[i] == '9') { keep[i] = '0'; --i; } else { keep[i]++; break; } } if (i < 0) keep = "1" + keep; }
    std::string ipart = keep.substr(0, keep.size() - digits), fpart = keep.substr(keep.size() - digits);
    std::string out = ipart + (digits ? "." + fpart : "");
    bool zero = true; for (char c : keep) if (c != '0') zero = false;
    return (neg && !zero ? "-" : (neg && zero ? "-" : "")) + out;   // JS: (-0.04).toFixed(1) = "-0.0"
}

double JsRound(double v) {
    if (std::isnan(v) || std::isinf(v)) return v;
    double r = std::floor(v + 0.5);
    if (r == 0 && (v < 0 || (v == 0 && std::signbit(v)))) return -0.0;
    return r;
}

std::string JsLocale(double v) {
    double r = JsRound(v);
    if (std::isnan(r)) return "NaN";
    if (r == 0) return std::signbit(r) ? "-0" : "0";
    bool neg = r < 0; char b[64]; std::snprintf(b, sizeof b, "%.0f", std::fabs(r));
    std::string s = b, o; int c = 0;
    for (int i = (int)s.size() - 1; i >= 0; --i) { o.insert(o.begin(), s[i]); if (++c % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
    return (neg ? "-" : "") + o;
}

std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

double JsNumber(const std::string& s0) {
    std::string s = Trim(s0);
    if (s.empty()) return 0;
    if (s == "Infinity" || s == "+Infinity") return INFINITY;
    if (s == "-Infinity") return -INFINITY;
    for (char c : s) if (!(std::isdigit((unsigned char)c) || c == '.' || c == '-' || c == '+' || c == 'e' || c == 'E')) return NAN;
    char* e = nullptr; double v = std::strtod(s.c_str(), &e);
    if (!e || *e) return NAN;
    return v;
}

std::string Upper(const std::string& s) { std::string o = s; for (auto& c : o) if (c >= 'a' && c <= 'z') c = (char)(c - 32); return o; }

void OrderedSet::add(const std::string& s) { if (!has(s)) v.push_back(s); }
bool OrderedSet::has(const std::string& s) const { return std::find(v.begin(), v.end(), s) != v.end(); }

// ================================================================ text
std::vector<std::string> SplitTop(const std::string& s, char sep) {
    std::vector<std::string> out; std::string cur; bool q = false; int d = 0;
    for (char ch : s) {
        if (ch == '\'') q = !q;
        if (!q) { if (ch == '(') d++; if (ch == ')') d--; if (ch == sep && d == 0) { out.push_back(cur); cur.clear(); continue; } }
        cur += ch;
    }
    out.push_back(cur); return out;
}

static std::string CollapseWs(const std::string& s) {
    std::string o; bool ws = false;
    for (char c : s) { if (std::isspace((unsigned char)c)) { if (!ws) o += ' '; ws = true; } else { o += c; ws = false; } }
    return o;
}

std::vector<Statement> Statements(const std::string& text0, std::string& nameOut) {
    std::string text; text.reserve(text0.size()); for (char c : text0) if (c != '\r') text += c;
    std::vector<std::string> lines; { std::string cur; for (char c : text) { if (c == '\n') { lines.push_back(cur); cur.clear(); } else cur += c; } lines.push_back(cur); }
    nameOut = lines.empty() ? "" : Trim(lines[0]);
    std::string body; for (size_t i = 1; i < lines.size(); ++i) { if (i > 1) body += ' '; body += Trim(lines[i]); }
    std::vector<Statement> sts;
    for (std::string raw : SplitTop(body, ';')) {
        raw = Trim(raw); if (raw.empty()) continue;
        size_t k = raw.find(','); Statement st;
        st.kw = Upper(Trim(k == std::string::npos ? raw : raw.substr(0, k)));
        std::string rest = k == std::string::npos ? "" : raw.substr(k + 1);
        st.raw = CollapseWs(raw);
        for (const std::string& p : SplitTop(rest, '/')) {
            std::vector<std::string> args;
            for (const std::string& a : SplitTop(p, ',')) { std::string t = Trim(a); if (!t.empty()) args.push_back(t); }
            st.parts.push_back(args);
        }
        sts.push_back(st);
    }
    return sts;
}

std::string Attrs::first(const std::string& k) const {
    auto it = d.find(k);
    if (it == d.end()) throw SchErr("Cannot read properties of undefined (reading '0')");
    if (it->second.empty()) throw SchErr("Cannot read properties of undefined (reading '0')");
    return it->second[0];
}
std::string Attrs::firstOr(const std::string& k, const std::string& dflt) const { auto it = d.find(k); return it == d.end() || it->second.empty() ? dflt : it->second[0]; }

Attrs ParseAttrs(const std::vector<std::string>& args) {
    static const std::regex reKV("^([A-Z][A-Z0-9]*)=(.*)$");
    static const std::regex reCont("^([-+]?[\\d.]|(FR|LP|P|L|ST|SL)-?\\d)");
    static const std::regex reWord("^[A-Z]+$");
    Attrs A; std::string cur; bool hasCur = false;
    for (const std::string& a : args) {
        std::smatch m;
        if (std::regex_match(a, m, reKV)) { cur = m[1]; hasCur = true; A.d[cur].push_back(m[2]); }
        else if (hasCur && std::regex_search(a, reCont) && !(a.size() && a[0] == '\'')) A.d[cur].push_back(a);
        else { A.flags.push_back(a); if ((a.size() && a[0] == '\'') || std::regex_match(a, reWord)) hasCur = false; }
    }
    return A;
}

std::vector<std::string> Expand(const std::string& tok) {
    static const std::regex re("^([A-Z]*)(-?[\\d.]+)\\((-?[\\d.]+)\\)(-?[\\d.]+)(.*)$");
    std::smatch m; if (!std::regex_match(tok, m, re)) return { tok };
    std::string p = m[1], tail = m[5]; double a = JsNumber(m[2]), st = JsNumber(m[3]), b = JsNumber(m[4]);
    double nn = std::max(1.0, JsRound((b - a) / st) + 1);
    std::vector<std::string> out;
    if (std::isnan(JsRound((b - a) / st))) return out;            // Math.max(1, NaN) = NaN -> no element
    for (int i = 0; i < (int)nn; ++i) out.push_back(p + JsNum(JsNumber(JsFixed(a + i * st, 6))) + tail);
    return out;
}

std::string Unq(const std::string& s) { size_t a = 0, b = s.size(); while (a < b && s[a] == '\'') ++a; while (b > a && s[b - 1] == '\'') --b; return s.substr(a, b - a); }

// ================================================================ tables
double Tables::Interp(const std::map<long long, double>& tab, double n, const char* what) const {
    double a = std::floor(n), f = n - a;
    bool okA = !std::isnan(a) && std::fabs(a) < 9e15 && tab.count((long long)a);
    bool needB = (f != 0 && !std::isnan(f));
    if (!okA || (needB && !tab.count((long long)a + 1))) throw SchErr(std::string(what) + JsNum(n) + " 이(가) 위치표에 없음");
    double va = tab.at((long long)a);
    return needB ? va + (tab.at((long long)a + 1) - va) * f : va;
}
double Tables::Fr(double n) const { return Interp(FR, n, "FR"); }
double Tables::Lp(double n, char axis) const { double s = n < 0 ? -1 : 1; return s * Interp(axis == 'Z' ? LPZ : LPY, std::fabs(n), "LP"); }
bool Tables::HasFr(double n) const { try { Fr(n); return true; } catch (...) { return false; } }

static std::vector<std::vector<std::string> > Csv(const std::string& t) {
    std::vector<std::vector<std::string> > rows; std::string line; std::istringstream is(t);
    while (std::getline(is, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) line = line.substr(3);
        if (Trim(line).empty()) continue;
        std::vector<std::string> r; std::string c; bool q = false;
        for (char ch : line) { if (ch == '"') { q = !q; continue; } if (ch == ',' && !q) { r.push_back(Trim(c)); c.clear(); } else c += ch; }
        r.push_back(Trim(c)); rows.push_back(r);
    }
    return rows;
}
static int Col(const std::vector<std::string>& h, const char* k) { for (size_t i = 0; i < h.size(); ++i) if (Upper(Trim(h[i])) == k) return (int)i; return -1; }

bool LoadTablesCsv(const std::string& frText, const std::string& lpText, Tables& T, std::string& err) {
    auto fr = Csv(frText), lp = Csv(lpText);
    if (fr.empty() || lp.empty()) { err = "FR / LP CSV 비어 있음"; return false; }
    int cf = Col(fr[0], "FR"), cx = Col(fr[0], "X_VALUE"), cp = Col(fr[0], "PROJ_NO");
    int cl = Col(lp[0], "LOC"), cn = Col(lp[0], "LP"), cv = Col(lp[0], "VALUE");
    if (cf < 0 || cx < 0) { err = "FR CSV 머리글 FR / X_VALUE 없음"; return false; }
    if (cn < 0 || cv < 0) { err = "LP CSV 머리글 LP / VALUE 없음"; return false; }
    for (size_t i = 1; i < fr.size(); ++i) { const auto& r = fr[i]; if ((int)r.size() <= std::max(cf, cx) || r[cf].empty()) continue; T.FR[(long long)JsNumber(r[cf])] = JsNumber(r[cx]); if (T.proj.empty() && cp >= 0 && (int)r.size() > cp) T.proj = r[cp]; }
    for (size_t i = 1; i < lp.size(); ++i) { const auto& r = lp[i]; if ((int)r.size() <= std::max(cn, cv) || r[cn].empty()) continue; bool z = cl >= 0 && (int)r.size() > cl && Trim(r[cl]) == "Z"; (z ? T.LPZ : T.LPY)[(long long)JsNumber(r[cn])] = JsNumber(r[cv]); }
    return true;
}

// ================================================================ profiles
Prof ProfOf(const std::vector<std::string>& pro) {
    std::vector<double> v; for (auto& s : pro) v.push_back(JsNumber(s));
    auto at = [&](size_t i) { return i < v.size() ? v[i] : NAN; };
    auto S = [&](size_t i) { return i < v.size() ? JsNum(v[i]) : std::string("undefined"); };
    Prof p; p.valid = true; double t = at(0);
    if (t == 10) { p.type = "FB"; p.am = 10; p.h = at(1); p.tw = at(2); p.label = "FB " + S(1) + "x" + S(2); p.catia = "RectangularBar"; return p; }
    if (t == 43 || t == 40) { p.type = "T"; p.am = t; p.h = at(1); p.bf = at(2); p.tw = at(3); p.tf = at(4); p.label = "T " + S(1) + "x" + S(2) + "x" + S(3) + "x" + S(4); p.catia = t == 43 ? "Tee (Built-up)" : "Tee"; return p; }
    if (t >= 20 && t <= 23) { p.type = "FB"; p.am = t; p.h = at(1); p.tw = at(2); p.label = "BP " + S(1) + "x" + S(2); p.catia = "Bulb"; return p; }
    std::string rest; for (size_t i = 1; i < v.size(); ++i) { if (i > 1) rest += "x"; rest += JsNum(v[i]); }
    if (t >= 30 && t <= 38) { p.type = "L"; p.am = t; p.h = at(1); p.bf = at(2); p.tw = at(3); double tf = at(4); p.tf = (tf && !std::isnan(tf)) ? tf : at(3); p.label = "L " + rest; p.catia = "Angle"; return p; }
    p.type = "FB"; p.am = t; double h = at(1); p.h = (h && !std::isnan(h)) ? h : 100; double tw = v.empty() ? NAN : v.back(); p.tw = (tw && !std::isnan(tw)) ? tw : 10;
    p.label = JsNum(t) + " " + rest; p.catia = "?"; return p;
}

// ================================================================ folder
Folder ReadFolder(const std::vector<SchemeFile>& files) {
    Folder F;
    for (const auto& f : files) {
        std::string nm; auto sts = Statements(f.text, nm);
        const Statement* pan = nullptr; for (auto& s : sts) if (s.kw == "PAN") { pan = &s; break; }
        if (!pan) { F.skipped.push_back({ f.name, "PAN 문장 없음" }); continue; }
        if (pan->parts.empty() || pan->parts[0].empty()) { F.skipped.push_back({ f.name, "PAN 이름 없음" }); continue; }
        FolderPanel P; P.name = Upper(Unq(pan->parts[0][0])); P.file = f.name; P.text = f.text;
        for (auto& s : sts) { if (s.kw.compare(0, 3, "COM") == 0) P.ncom++; else P.sts.push_back(s); }
        if (!F.panels.count(P.name)) F.order.push_back(P.name);
        F.panels[P.name] = P;
    }
    return F;
}

std::vector<ApproxRow> DefaultApproxRows(const Tables& T) {
    std::vector<ApproxRow> rows;
    double x67 = T.Fr(67.0), x71 = T.Fr(71.0);
    for (int fr : { 66, 67, 68, 69, 70, 71, 72 }) {
        if (!T.HasFr(fr)) continue;
        ApproxRow r; r.fr = fr; r.yf = JsRound(10700 + (T.Fr((double)fr) - x67) * (16250 - 10700) / (x71 - x67)); r.deg = 12; rows.push_back(r);
    }
    return rows;
}

} // namespace hwosch
