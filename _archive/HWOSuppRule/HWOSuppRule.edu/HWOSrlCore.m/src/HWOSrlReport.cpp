// HWOSrlReport.cpp (OUT-223 v01) — Excel export (p8 "EXCEL FILE로 EXPORT") and Practice document (p6 "Practice 문건 생성").
// Excel: SpreadsheetML 2003 XML — one worksheet per rule tab; Excel opens it directly (save as .xml or .xls).
#include "HWOSrlModel.h"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace HWOSRL {

static std::string X(const std::string &s)
{
  std::string o; for (char c : s) { if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;"; else o += c; } return o;
}
static bool Want(const std::vector<std::string> &names, const std::string &n) { return names.empty() || std::find(names.begin(), names.end(), n) != names.end(); }
static std::string N(double v) { char b[32]; snprintf(b, sizeof b, "%.6g", v); return b; }

struct Sheet {
  std::ostringstream o;
  void Begin(const char *name, std::initializer_list<const char *> head) {
    o << " <Worksheet ss:Name=\"" << X(name) << "\"><Table>\n  <Row>";
    for (auto h : head) o << "<Cell ss:StyleID=\"h\"><Data ss:Type=\"String\">" << X(h) << "</Data></Cell>";
    o << "</Row>\n";
  }
  void Row(const std::vector<std::string> &c) {
    o << "  <Row>";
    for (auto &v : c) {
      bool num = !v.empty() && v.find_first_not_of("0123456789.-") == std::string::npos && v != "-" && v != ".";
      o << "<Cell><Data ss:Type=\"" << (num ? "Number" : "String") << "\">" << X(v) << "</Data></Cell>";
    }
    o << "</Row>\n";
  }
  void End() { o << " </Table></Worksheet>\n"; }
};

std::string ExcelXml(const RuleBook &b, const std::vector<std::string> &names)
{
  Sheet area, anc, cty, spc, prof, ts, pad, tray;
  area.Begin("Support Area", { "Project", "Area Name", "Description", "Type", "Min. Bore", "Max. Bore" });
  anc.Begin("Ancillary Selection", { "Area", "Code", "Group", "Type", "Material", "Rod", "Hole", "Description" });
  cty.Begin("Ancillary Type (Common)", { "Area", "Common Specs", "N/D", "Ancillary Type", "Description" });
  spc.Begin("Specific Rules", { "Area", "Spec", "System Codes", "N/D", "Ancillary Type" });
  prof.Begin("Profile Selection", { "Area", "Use", "Profile Spec" });
  ts.Begin("Support Type & Size", { "Area", "Main Type", "Max Height", "Profile Spec", "Material", "Bore Size", "Subtype", "Span Profile", "Leg Profile", "Leg Pad" });
  pad.Begin("Sliding Pad Material", { "Area", "Pipe Spec", "Pad" });
  tray.Begin("Cable Tray (assumption)", { "Area", "Main Type", "Max Height", "Max Width", "Clamp / Subtype", "Span", "Leg", "Pad" });
  for (auto &a : b.areas) {
    if (!Want(names, a.name)) continue;
    area.Row({ a.project, a.name, a.desc, a.kind, std::to_string(a.minBore), std::to_string(a.maxBore) });
    for (auto &c : a.ancSel) { const Ancillary *x = FindAnc(b, c); anc.Row({ a.name, c, x ? x->group : "?", x ? x->type : "", x ? x->material : "", x ? N(x->rod) : "", x ? N(x->hole) : "", x ? x->desc : "NOT IN CATALOGUE" }); }
    std::string cs; for (auto &s : a.commonSpecs) cs += (cs.empty() ? "" : ",") + s;
    for (auto &kv : a.commonType) { const Ancillary *x = FindAnc(b, kv.second); cty.Row({ a.name, cs, std::to_string(kv.first), kv.second, x ? x->desc : "" }); }
    for (auto &r : a.specific) { std::string sy; for (auto &s : r.systems) sy += (sy.empty() ? "" : ",") + s; for (auto &kv : r.ndType) spc.Row({ a.name, r.spec, sy, std::to_string(kv.first), kv.second }); }
    for (auto &p : a.spanProfiles) prof.Row({ a.name, "Span", p });
    for (auto &p : a.legProfiles) prof.Row({ a.name, "Leg", p });
    for (auto &kv : a.typeSize) for (auto &bk : kv.second.buckets) for (auto &r : bk.rows)
      ts.Row({ a.name, kv.first, N(bk.maxH), bk.profileSpec, bk.material, std::to_string(r.first), r.second.subtype, r.second.span, r.second.leg, r.second.pad });
    for (auto &kv : a.slidingPad) pad.Row({ a.name, kv.first, kv.second });
    for (auto &kv : a.trayAnc) tray.Row({ a.name, "-", "-", std::to_string(kv.first), kv.second, "", "", "" });
    for (auto &kv : a.trayTypeSize) for (auto &bk : kv.second.buckets) for (auto &r : bk.rows)
      tray.Row({ a.name, kv.first, N(bk.maxH), std::to_string(r.first), r.second.subtype, r.second.span, r.second.leg, r.second.pad });
  }
  for (Sheet *s : { &area, &anc, &cty, &spc, &prof, &ts, &pad, &tray }) s->End();
  std::ostringstream o;
  o << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<?mso-application progid=\"Excel.Sheet\"?>\n"
       "<Workbook xmlns=\"urn:schemas-microsoft-com:office:spreadsheet\" xmlns:ss=\"urn:schemas-microsoft-com:office:spreadsheet\">\n"
       " <Styles><Style ss:ID=\"h\"><Font ss:Bold=\"1\"/><Interior ss:Color=\"#D9E1F2\" ss:Pattern=\"Solid\"/></Style></Styles>\n";
  for (Sheet *s : { &area, &anc, &cty, &spc, &prof, &ts, &pad, &tray }) o << s->o.str();
  o << "</Workbook>\n";
  return o.str();
}

std::string PracticeHtml(const RuleBook &b, const std::vector<std::string> &names)
{
  std::ostringstream o;
  o << "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Pipe Support Practice — " << X(b.project) << " " << X(b.ship) << "</title>"
       "<style>body{font-family:'Malgun Gothic',Arial,sans-serif;font-size:12px;margin:24px;color:#222}h1{font-size:18px}h2{font-size:15px;border-bottom:2px solid #1f4e79;padding-bottom:2px;margin-top:28px}"
       "h3{font-size:13px;margin:14px 0 4px}table{border-collapse:collapse;margin:4px 0 10px}td,th{border:1px solid #999;padding:2px 6px;text-align:left}th{background:#d9e1f2}"
       ".n{color:#666;font-size:11px}</style></head><body>\n";
  o << "<h1>Pipe Support Practice (Support Design Rules)</h1><p class=\"n\">Project " << X(b.project) << " · Ship " << X(b.ship)
    << " · generated from the HWO Support Rule book (OUT-223). Values are the rule book values; this document is regenerated, do not edit.</p>\n";
  for (auto &a : b.areas) {
    if (!Want(names, a.name)) continue;
    o << "<h2>" << X(a.name) << " — " << X(a.desc) << "</h2><p>Type " << X(a.kind) << " · Bore " << a.minBore << " ~ " << a.maxBore << " mm</p>\n";
    o << "<h3>1. Ancillary Type by N/D</h3><table><tr><th>Rule</th><th>Specs / System Codes</th><th>N/D</th><th>Ancillary</th><th>Description</th></tr>\n";
    std::string cs; for (auto &s : a.commonSpecs) cs += (cs.empty() ? "" : ", ") + s;
    for (auto &kv : a.commonType) { const Ancillary *x = FindAnc(b, kv.second); o << "<tr><td>Common</td><td>" << X(cs) << "</td><td>" << kv.first << "</td><td>" << X(kv.second) << "</td><td>" << X(x ? x->desc : "") << "</td></tr>\n"; }
    for (auto &r : a.specific) { std::string sy; for (auto &s : r.systems) sy += (sy.empty() ? "" : ", ") + s;
      for (auto &kv : r.ndType) { const Ancillary *x = FindAnc(b, kv.second); o << "<tr><td>Specific</td><td>" << X(r.spec) << " / " << X(sy) << "</td><td>" << kv.first << "</td><td>" << X(kv.second) << "</td><td>" << X(x ? x->desc : "") << "</td></tr>\n"; } }
    o << "</table>\n<h3>2. Support Type &amp; Size</h3>\n";
    for (auto &kv : a.typeSize) {
      o << "<p>Main type <b>" << X(kv.first) << "</b></p><table><tr><th>Height ≤</th><th>Bore</th><th>Subtype</th><th>Span</th><th>Leg</th><th>Leg Pad</th></tr>\n";
      for (auto &bk : kv.second.buckets) for (auto &r : bk.rows)
        o << "<tr><td>" << N(bk.maxH) << "</td><td>" << r.first << "</td><td>" << X(r.second.subtype) << "</td><td>" << X(r.second.span) << "</td><td>" << X(r.second.leg) << "</td><td>" << X(r.second.pad) << "</td></tr>\n";
      o << "</table>\n";
    }
    if (!a.slidingPad.empty()) { o << "<h3>3. Sliding Pad</h3><table><tr><th>Pipe Spec</th><th>Pad</th></tr>"; for (auto &kv : a.slidingPad) o << "<tr><td>" << X(kv.first) << "</td><td>" << X(kv.second) << "</td></tr>"; o << "</table>\n"; }
    if (!a.trayAnc.empty()) { o << "<h3>4. Cable Tray Support (assumption)</h3><table><tr><th>Max Width</th><th>Clamp</th></tr>"; for (auto &kv : a.trayAnc) o << "<tr><td>" << kv.first << "</td><td>" << X(kv.second) << "</td></tr>"; o << "</table>\n"; }
  }
  o << "</body></html>\n";
  return o.str();
}

} // namespace HWOSRL
