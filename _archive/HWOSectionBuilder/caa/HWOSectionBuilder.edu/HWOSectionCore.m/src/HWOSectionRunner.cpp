// HWOSectionRunner.cpp — v01
#include "HWOSectionRunner.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>

namespace hwo {

static std::string F(double v) { char b[40]; std::snprintf(b, sizeof b, "%g", v); return b; }
static const char* CK(CstKind k)
{ return k == CK_Horizontal ? "Horizontal" : k == CK_Vertical ? "Vertical" : k == CK_Coincident ? "Coincident" :
         k == CK_Distance ? "Distance" : k == CK_Radius ? "Radius" : "Concentric"; }

void SectionRunner::Add(const std::string& s, const std::string& i, bool ok, const std::string& d)
{ _rep.push_back(ReportLine{s, i, ok ? "OK" : "FAIL", d}); }

BuildSummary SectionRunner::Run(const SectionPlan& P, ISectionBuilder& B, const BuildOptions& o)
{
    _rep.clear(); BuildSummary s; std::string m;
    for (const std::string& w : P.warnings) _rep.push_back(ReportLine{"Plan", P.shape, "WARN", w});
    if (!B.Begin(P, m)) { Add("Begin", P.shape, false, m); s.failed++; return s; }
    Add("Begin", P.shape, true, m);
    // 1. parameters (DT columns first, helpers after)
    for (const ParmDef& p : P.parms) { bool ok = B.CreateParameter(p, m); Add("Parameter", p.name, ok, m); ok ? s.parms++ : s.failed++; }
    // 2. sketch
    if (!B.OpenSketch(m)) { Add("Sketch", "open", false, m); s.failed++; return s; }
    Add("Sketch", "open", true, m);
    for (size_t i = 0; i < P.segs.size(); ++i) { bool ok = B.CreateSegment((int)i, P.segs[i], m); Add("Geometry", "seg" + F((double)i), ok, m); ok ? s.segs++ : s.failed++; }
    for (const CstDef& c : P.csts) {
        bool ok = B.CreateConstraint(c, m);
        Add("Constraint", std::string(CK(c.kind)) + (c.parm.empty() ? "" : " = " + c.parm), ok, m);
        if (!ok) { s.failed++; continue; }
        s.csts++;
        if (!c.parm.empty()) (m.find("UNBOUND") != std::string::npos ? s.cstUnbound : s.cstBound)++;
    }
    for (size_t i = 0; i < P.segs.size(); ++i) { bool ok = B.NameSegment((int)i, P.segs[i], m); Add("Key", P.segs[i].key + "(" + F(P.segs[i].keyNo) + ")", ok, m); ok ? s.names++ : s.failed++; }
    { bool ok = B.CloseSketch(o.isolateSketch, m); Add("Sketch", o.isolateSketch ? "close + isolate" : "close", ok, m); if (!ok) s.failed++; }
    // 3. formulas for helper parameters
    for (const FormulaDef& f : P.formulas) { bool ok = B.CreateFormula(f, m); Add("Formula", f.target + " = " + f.expr, ok, m); ok ? s.formulas++ : s.failed++; }
    // 4. design table
    if (o.linkDesignTable && !o.dtPath.empty()) { bool ok = B.CreateDesignTable(o.dtPath, m); Add("DesignTable", o.dtPath, ok, m); s.dtLinked = ok; if (!ok) s.failed++; }
    { bool ok = B.End(m); Add("End", "update", ok, m); if (!ok) s.failed++; }
    return s;
}

bool SectionRunner::WriteReport(const std::string& p) const
{
    std::ofstream f(p.c_str()); if (!f) return false;
    f << "step,item,status,detail\n";
    for (const ReportLine& r : _rep) {
        std::string d = r.detail; std::replace(d.begin(), d.end(), '"', '\'');
        f << r.step << ",\"" << r.item << "\"," << r.status << ",\"" << d << "\"\n";
    }
    return true;
}

std::string SectionRunner::SummaryText(const SectionPlan& P, const BuildSummary& s, const BuildOptions& o) const
{
    char b[900];
    std::snprintf(b, sizeof b,
        "Shape: %s (%s)  level: %s%s\nInitial row: %s\n\nParameters: %d\nGeometry: %d\nConstraints: %d (driving bound %d / unbound %d)\n"
        "Section keys named: %d\nFormulas: %d\nDesign Table: %s\nFailed steps: %d\n",
        P.shape.c_str(), P.title.c_str(), LevelName(P.level), o.dryRun ? "  [CHECK ONLY - nothing created]" : "",
        P.rowName.c_str(), s.parms, s.segs, s.csts, s.cstBound, s.cstUnbound, s.names, s.formulas,
        o.linkDesignTable ? (s.dtLinked ? "linked" : "NOT linked") : "skipped", s.failed);
    std::string t = b;
    for (const std::string& w : P.warnings) t += "WARN: " + w + "\n";
    if (s.cstUnbound) t += "Unbound dimensions: bind them by hand (dimension > Edit formula), see report.\n";
    t += "\nManual steps left: Simplified Representation, Anchor Points, Components Family Resolve Items.";
    return t;
}

// ------------------------------------------------------------------ recording builder
#define REC(x) do { calls.push_back(x); m = "recorded"; return true; } while (0)
bool RecordingSectionBuilder::Begin(const SectionPlan& p, std::string& m) { REC("Begin " + p.shape); }
bool RecordingSectionBuilder::CreateParameter(const ParmDef& p, std::string& m)
{ REC("Parm " + p.name + (p.kind == PK_String ? " = '" + p.text + "'" : " = " + F(p.value) + (p.kind == PK_Area ? " mm2" : " mm"))); }
bool RecordingSectionBuilder::OpenSketch(std::string& m) { REC("OpenSketch xy"); }
bool RecordingSectionBuilder::CreateSegment(int i, const SegDef& s, std::string& m)
{ REC(s.kind == SK_Line ? "Line" + F(i) + " (" + F(s.a.x) + "," + F(s.a.y) + ")-(" + F(s.b.x) + "," + F(s.b.y) + ")"
                        : "Circle" + F(i) + " c(" + F(s.c.x) + "," + F(s.c.y) + ") r" + F(s.r)); }
bool RecordingSectionBuilder::CreateConstraint(const CstDef& c, std::string& m)
{ REC(std::string("Cst ") + CK(c.kind) + " s" + F(c.s1) + (c.s2 >= 0 ? " s" + F(c.s2) : "") + (c.parm.empty() ? "" : " -> " + c.parm)); }
bool RecordingSectionBuilder::NameSegment(int i, const SegDef& s, std::string& m) { REC("Name seg" + F(i) + " (" + F(s.keyNo) + ") " + s.key); }
bool RecordingSectionBuilder::CloseSketch(bool iso, std::string& m) { REC(iso ? "CloseSketch isolate" : "CloseSketch"); }
bool RecordingSectionBuilder::CreateFormula(const FormulaDef& f, std::string& m) { REC("Formula " + f.target + " = " + f.expr); }
bool RecordingSectionBuilder::CreateDesignTable(const std::string& p, std::string& m) { REC("DesignTable " + p); }
bool RecordingSectionBuilder::End(std::string& m) { REC("End"); }

// ------------------------------------------------------------------ plan tools
static P2 EndPt(const SegDef& s, int e) { return e == 0 ? s.a : s.b; }

std::vector<std::string> PlanTools::SelfCheck(const SectionPlan& P, double tol)
{
    std::vector<std::string> pr;
    std::map<std::string, double> pv; for (const ParmDef& p : P.parms) if (p.kind != PK_String) pv[p.name] = p.value;
    for (const CstDef& c : P.csts) {
        const SegDef& a = P.segs[c.s1];
        if (c.kind == CK_Coincident) {
            P2 p = EndPt(a, c.end1), q = EndPt(P.segs[c.s2], c.end2);
            if (std::hypot(p.x - q.x, p.y - q.y) > tol) pr.push_back("coincident s" + F(c.s1) + "/s" + F(c.s2) + " open");
        } else if (c.kind == CK_Horizontal && std::fabs(a.a.y - a.b.y) > tol) pr.push_back("s" + F(c.s1) + " not horizontal");
        else if (c.kind == CK_Vertical && std::fabs(a.a.x - a.b.x) > tol) pr.push_back("s" + F(c.s1) + " not vertical");
        else if (c.kind == CK_Distance) {
            const SegDef& b = P.segs[c.s2];
            double dx = a.b.x - a.a.x, dy = a.b.y - a.a.y, L = std::hypot(dx, dy);
            double cross = std::fabs(dx * (b.b.y - b.a.y) - dy * (b.b.x - b.a.x));
            if (cross > tol * L * std::hypot(b.b.x - b.a.x, b.b.y - b.a.y) + tol) pr.push_back("distance s" + F(c.s1) + "/s" + F(c.s2) + " lines not parallel");
            double d = std::fabs(dx * (b.a.y - a.a.y) - dy * (b.a.x - a.a.x)) / L;
            if (std::fabs(d - c.value) > 1e-6 * std::max(1.0, c.value)) pr.push_back("distance " + c.parm + ": geometry " + F(d) + " != " + F(c.value));
            if (!c.parm.empty() && pv.count(c.parm) && std::fabs(pv[c.parm] - c.value) > 1e-6 * std::max(1.0, c.value)) pr.push_back("parm " + c.parm + " value differs from dimension");
            if (!c.parm.empty() && !pv.count(c.parm)) pr.push_back("dimension bound to missing parm " + c.parm);
        } else if (c.kind == CK_Radius) {
            if (std::fabs(a.r - c.value) > 1e-6 * std::max(1.0, c.value)) pr.push_back("radius " + c.parm + " mismatch");
            if (!c.parm.empty() && !pv.count(c.parm)) pr.push_back("radius bound to missing parm " + c.parm);
        }
    }
    for (const FormulaDef& f : P.formulas) for (const std::string& in : f.inputs) if (!pv.count(in)) pr.push_back("formula input missing: " + in);
    return pr;
}

std::string PlanTools::Svg(const SectionPlan& P)
{
    double x0 = 1e30, y0 = 1e30, x1 = -1e30, y1 = -1e30;
    for (const SegDef& s : P.segs) {
        if (s.kind == SK_Line) { for (P2 q : {s.a, s.b}) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y); } }
        else { x0 = std::min(x0, s.c.x - s.r); x1 = std::max(x1, s.c.x + s.r); y0 = std::min(y0, s.c.y - s.r); y1 = std::max(y1, s.c.y + s.r); }
    }
    const double W = 360, H = 300, M = 52;
    double sc = std::min((W - 2 * M) / std::max(x1 - x0, 1e-9), (H - 2 * M) / std::max(y1 - y0, 1e-9));
    double ox = M + ((W - 2 * M) - (x1 - x0) * sc) / 2, oy = M + ((H - 2 * M) - (y1 - y0) * sc) / 2;
    auto X = [&](double x) { return ox + (x - x0) * sc; };
    auto Y = [&](double y) { return H - oy - (y - y0) * sc; };
    std::ostringstream o; o.precision(4); o << std::fixed;
    o << "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 " << W << " " << H << "' font-family='monospace'>"
      << "<rect width='100%' height='100%' fill='#f7f9fb'/><text x='8' y='16' font-size='12' font-weight='bold'>" << P.shape << " " << P.rowName
      << "  [" << LevelName(P.level) << "]</text>";
    for (size_t i = 0; i < P.segs.size(); ++i) {
        const SegDef& s = P.segs[i];
        const char* col = s.key == "Inner" ? "#2f9a4a" : (s.key == "Outer" ? "#4d6a86" : "#c46f00");
        if (s.kind == SK_Line) {
            o << "<line x1='" << X(s.a.x) << "' y1='" << Y(s.a.y) << "' x2='" << X(s.b.x) << "' y2='" << Y(s.b.y) << "' stroke='" << col << "' stroke-width='2'/>";
            if (P.segs.size() <= 16) o << "<text x='" << (X(s.a.x) + X(s.b.x)) / 2 + 2 << "' y='" << (Y(s.a.y) + Y(s.b.y)) / 2 - 2 << "' font-size='8' fill='" << col << "'>" << s.keyNo << "</text>";
        } else {
            o << "<circle cx='" << X(s.c.x) << "' cy='" << Y(s.c.y) << "' r='" << s.r * sc << "' fill='none' stroke='" << col << "' stroke-width='2'/>"
              << "<text x='" << X(s.c.x + s.r) + 2 << "' y='" << Y(s.c.y) << "' font-size='8' fill='" << col << "'>" << s.keyNo << "</text>";
        }
    }
    int k = 0;
    for (const CstDef& c : P.csts) if ((c.kind == CK_Distance || c.kind == CK_Radius) && !c.parm.empty())
        o << "<text x='8' y='" << H - 10 - 11 * (k++) << "' font-size='9' fill='#2f6fb5'>" << c.parm << " = " << F(c.value) << " (s" << c.s1 << (c.s2 >= 0 ? "/s" + F(c.s2) : "") << ")</text>";
    o << "<circle cx='" << X(0) << "' cy='" << Y(0) << "' r='3' fill='#c8362f'/></svg>";
    return o.str();
}

std::string PlanTools::Text(const SectionPlan& P)
{
    std::ostringstream o;
    o << "Shape " << P.shape << " (" << P.title << ", ProfileType " << P.profileType << ") level " << LevelName(P.level) << ", row " << P.rowName << "\n";
    for (const ParmDef& p : P.parms) o << "  parm " << p.name << (p.helper ? " [helper]" : "") << " = " << (p.kind == PK_String ? p.text : F(p.value)) << "\n";
    for (size_t i = 0; i < P.segs.size(); ++i) { const SegDef& s = P.segs[i]; o << "  seg" << i << " " << (s.kind == SK_Line ? "line" : "circle") << " key " << s.key << "(" << s.keyNo << ")\n"; }
    for (const CstDef& c : P.csts) if (c.kind == CK_Distance || c.kind == CK_Radius || c.kind == CK_Concentric) o << "  cst " << CK(c.kind) << " s" << c.s1 << (c.s2 >= 0 ? " s" + F(c.s2) : "") << (c.parm.empty() ? "" : " -> " + c.parm) << "\n";
    for (const FormulaDef& f : P.formulas) o << "  formula " << f.target << " = " << f.expr << "\n";
    for (const std::string& w : P.warnings) o << "  WARN " << w << "\n";
    return o.str();
}

} // namespace hwo
