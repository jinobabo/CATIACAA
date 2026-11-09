// HWOPidIO.cpp (v01) — rule (.hidr, INI) and model dump (.hmod) reader/writer. Standard C++11, no CAA.
#include "HWOPidModel.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <cctype>

namespace HWOPID {

static std::string Trim(const std::string &s)
{
  size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
static std::string Upper(std::string s) { for (auto &c : s) c = (char)toupper((unsigned char)c); return s; }
static std::vector<std::string> Split(const std::string &s, char sep)
{
  std::vector<std::string> o; std::string cur;
  for (char c : s) { if (c == sep) { o.push_back(Trim(cur)); cur.clear(); } else cur += c; }
  o.push_back(Trim(cur));
  return o;
}
static bool ToBool(const std::string &v) { std::string u = Upper(v); return u == "1" || u == "YES" || u == "TRUE" || u == "ON" || u == "Y"; }
static double ToNum(const std::string &v)
{
  size_t sl = v.find('/');
  if (sl != std::string::npos) { double a = atof(v.substr(0, sl).c_str()), b = atof(v.substr(sl + 1).c_str()); return b != 0 ? a / b : 0; }
  return atof(v.c_str());
}
static bool ToV3(const std::string &v, V3 &o)
{
  std::vector<std::string> p = Split(v, ',');
  if (p.size() != 3) return false;
  o = V3(ToNum(p[0]), ToNum(p[1]), ToNum(p[2]));
  return true;
}

bool ReadRule(const std::string &path, Rule &r, std::string &err)
{
  std::ifstream f(path.c_str(), std::ios::binary);
  if (!f) { err = "cannot open rule file " + path; return false; }
  std::stringstream ss; ss << f.rdbuf();
  return ParseRule(ss.str(), r, err);
}

bool ParseRule(const std::string &text, Rule &r, std::string &err)
{
  r = Rule();
  r.label.spoolFields = { "SYSTEM", "SYSNO", "SERIAL", "INSUL", "SPEC", "SIZE", "POSNO", "MODULE" };
  std::istringstream in(text);
  std::string line, sec; int ln = 0;
  ViewDef *cv = nullptr;
  while (std::getline(in, line))
  {
    ++ln;
    size_t sc = line.find(';'); if (sc != std::string::npos) line = line.substr(0, sc);
    line = Trim(line);
    if (line.empty() || line[0] == '#') continue;
    if (line[0] == '[') {
      sec = Upper(Trim(line.substr(1, line.find(']') - 1)));
      cv = nullptr;
      if (sec == "VIEW") { r.views.push_back(ViewDef()); cv = &r.views.back(); }
      continue;
    }
    size_t eq = line.find('=');
    if (eq == std::string::npos) { err = "line " + std::to_string(ln) + ": key=value expected"; return false; }
    std::string k = Upper(Trim(line.substr(0, eq))), v = Trim(line.substr(eq + 1));
    if (sec == "PROJECT") {
      if (k == "NAME") r.project = v;
      else if (k == "VIEWCOORDSCALED") r.viewCoordScaled = ToBool(v);
    }
    else if (sec == "VIEW" && cv) {
      if (k == "NAME") cv->name = v;
      else if (k == "TYPE") {
        std::string t = Upper(v); cv->type = t.empty() ? 'P' : t[0];
        if (cv->type == 'P') { cv->look = V3(0, 0, -1); cv->up = V3(0, 1, 0); }
        else if (cv->type == 'S') { cv->look = V3(1, 0, 0); cv->up = V3(0, 0, 1); }
        else if (cv->type == 'E') { cv->look = V3(0, 1, 0); cv->up = V3(0, 0, 1); }
        else { err = "line " + std::to_string(ln) + ": Type must be P, S or E"; return false; }
      }
      else if (k == "LOOK") { if (!ToV3(v, cv->look)) { err = "line " + std::to_string(ln) + ": Look=x,y,z"; return false; } }
      else if (k == "UP") { if (!ToV3(v, cv->up)) { err = "line " + std::to_string(ln) + ": Up=x,y,z"; return false; } }
      else if (k == "BOX") {
        std::vector<std::string> p = Split(v, ',');
        if (p.size() != 6) { err = "line " + std::to_string(ln) + ": Box=xmin,ymin,zmin,xmax,ymax,zmax"; return false; }
        V3 a(ToNum(p[0]), ToNum(p[1]), ToNum(p[2])), b(ToNum(p[3]), ToNum(p[4]), ToNum(p[5]));
        cv->boxMin = V3(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z));
        cv->boxMax = V3(std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z));
      }
      else if (k == "SCALE") cv->scale = ToNum(v);
      else if (k == "SHEETPOS") { std::vector<std::string> p = Split(v, ','); if (p.size() == 2) cv->sheetPos = V2(ToNum(p[0]), ToNum(p[1])); }
    }
    else if (sec == "LABEL") {
      LabelOpt &o = r.label;
      if (k == "TEXTHEIGHT") o.textHeight = ToNum(v);
      else if (k == "OFFSETX") o.offX = ToNum(v);
      else if (k == "OFFSETY") o.offY = ToNum(v);
      else if (k == "ITALIC") o.italic = ToBool(v);
      else if (k == "BOXRECT") o.boxRect = ToBool(v);
      else if (k == "UNDERLINE") o.underLine = ToBool(v);
      else if (k == "LEADERLINE") o.leaderLine = ToBool(v);
      else if (k == "DIRECTION") { std::string u = Upper(v); o.direction = u.empty() ? 'F' : u[0]; }
      else if (k == "SPOOLLABEL") o.spoolLabel = ToBool(v);
      else if (k == "SPOOLFIELDS") { o.spoolFields.clear(); for (auto &s : Split(v, ',')) if (!s.empty()) o.spoolFields.push_back(Upper(s)); }
      else if (k == "FIELDSEP") o.fieldSep = v;
      else if (k == "DECKHEIGHT") { std::string u = Upper(v); o.deckHeight = u.empty() ? 'N' : u[0]; }
      else if (k == "DECKHGT") o.deckHgt = ToNum(v);
      else if (k == "SUPPORTLABEL") o.supportLabel = ToBool(v);
      else if (k == "VALVENO") o.valveNo = ToBool(v);
      else if (k == "VALVEPOSTFIX") o.valvePostfix = v;
      else if (k == "GASKETTYPE") o.gasketType = ToBool(v);
      else if (k == "SECTIONMARK") o.sectionMark = ToBool(v);
      else if (k == "INSULATIONMARK") o.insulationMark = ToBool(v);
      else if (k == "SLOPMARK") o.slopMark = ToBool(v);
      else if (k == "SLOPCHKANGLE") o.slopChkDeg = ToNum(v);
      else if (k == "SLOPDISPANGLE") o.slopDispDeg = ToNum(v);
      else if (k == "SLOPMINDN") o.slopMinDN = ToNum(v);
      else if (k == "SLOPMAXDN") o.slopMaxDN = ToNum(v);
      else if (k == "SLOPGAP") o.slopGap = ToNum(v);
      else if (k == "SELECTION") { std::string u = Upper(v); o.selWindow = (u.find("DIGIT") == std::string::npos); }
      else if (k == "SELECT") { o.select.clear(); for (auto &s : Split(v, ',')) if (!s.empty()) o.select.push_back(s); }
    }
    else if (sec == "DIMENSION") {
      DimOpt &d = r.dim;
      if (k == "ENABLE") d.enable = ToBool(v);
      else if (k == "HORIZONTAL") d.horizontal = ToBool(v);
      else if (k == "VERTICAL") d.vertical = ToBool(v);
      else if (k == "OFFSET") d.offset = ToNum(v);
      else if (k == "MINGAP") d.minGap = ToNum(v);
      else if (k == "RULER") d.ruler = ToBool(v);
      else if (k == "RULERGAP") d.rulerGap = ToNum(v);
      else if (k == "RULERAXISNAME") d.rulerAxisName = v;
    }
    else if (sec == "ATTRMAP") r.attrMap[k] = v;
    else if (sec == "GRID") {
      GridCfg &G = r.grid; const char *ax = "XYZ";
      if (k == "SOURCE") G.fromSrs = Upper(v).find("SRS") != std::string::npos;
      else if (k == "PLANE") {
        std::vector<std::string> p = Split(v, ',');
        if (p.size() != 3 || p[0].empty()) { err = "line " + std::to_string(ln) + ": Plane=<X|Y|Z>,<name>,<pos>"; return false; }
        RefPlane rp; rp.axis = (char)toupper((unsigned char)p[0][0]); rp.name = p[1]; rp.pos = ToNum(p[2]); G.planes.push_back(rp);
      }
      else for (int i = 0; i < 3; ++i) {
        std::string a(1, ax[i]);
        if (k == a + "SRSPREFIX") G.srsPrefix[i] = v;
        else if (k == a + "SHOWPREFIX") G.showPrefix[i] = v;
        else if (k == a + "RANGE") { std::vector<std::string> p = Split(v, ','); if (p.size() == 2) { G.from[i] = atoi(p[0].c_str()); G.to[i] = atoi(p[1].c_str()); } }
      }
    }
  }
  if (r.views.empty()) { err = "no [View] section"; return false; }
  for (size_t i = 0; i < r.views.size(); ++i) {
    const ViewDef &d = r.views[i];
    if (d.boxMax.x <= d.boxMin.x || d.boxMax.y <= d.boxMin.y || d.boxMax.z <= d.boxMin.z) { err = "view " + d.name + ": Box is empty"; return false; }
    if (d.scale <= 0) { err = "view " + d.name + ": Scale must be > 0"; return false; }
  }
  return true;
}

// ---------------- .hmod ----------------
// HMOD 1
// NAME <text>
// PLANE <X|Y|Z> <name> <pos>
// ITEM <PIPE|PART|SUPPORT|EQUIPMENT> <id>
//   SUB <subtype>   ATTR <KEY> <value...>   OD <mm>   PT <x> <y> <z>
// END
bool ParseModel(const std::string &text, Model &m, Grid &g, std::string &err)
{
  m = Model(); g = Grid();
  std::istringstream in(text);
  std::string line; int ln = 0; Item *cur = nullptr; bool head = false;
  while (std::getline(in, line))
  {
    ++ln; line = Trim(line);
    if (line.empty() || line[0] == '#') continue;
    std::istringstream ls(line); std::string kw; ls >> kw; kw = Upper(kw);
    if (kw == "HMOD") { head = true; continue; }
    if (!head) { err = "not an HMOD file (first keyword must be HMOD)"; return false; }
    if (kw == "NAME") { std::getline(ls, m.name); m.name = Trim(m.name); }
    else if (kw == "PLANE") {
      RefPlane p; std::string a; ls >> a >> p.name >> p.pos;
      if (a.empty() || ls.fail()) { err = "line " + std::to_string(ln) + ": PLANE <X|Y|Z> <name> <pos>"; return false; }
      p.axis = (char)toupper((unsigned char)a[0]); g.planes.push_back(p);
    }
    else if (kw == "ITEM") {
      std::string k, id; ls >> k >> id; k = Upper(k);
      Item it; it.id = id;
      if (k == "PIPE") it.kind = K_PIPE; else if (k == "PART") it.kind = K_PART; else if (k == "SUPPORT") it.kind = K_SUPPORT; else if (k == "EQUIPMENT") it.kind = K_EQUIPMENT;
      else { err = "line " + std::to_string(ln) + ": unknown item kind " + k; return false; }
      m.items.push_back(it); cur = &m.items.back();
    }
    else if (!cur) { err = "line " + std::to_string(ln) + ": " + kw + " outside ITEM"; return false; }
    else if (kw == "SUB") { ls >> cur->subType; cur->subType = Upper(cur->subType); }
    else if (kw == "ATTR") { std::string k, v; ls >> k; std::getline(ls, v); cur->attr[Upper(k)] = Trim(v); }
    else if (kw == "OD") ls >> cur->od;
    else if (kw == "PT") { V3 p; ls >> p.x >> p.y >> p.z; if (ls.fail()) { err = "line " + std::to_string(ln) + ": PT x y z"; return false; } cur->pts.push_back(p); }
    else if (kw == "END") cur = nullptr;
    else { err = "line " + std::to_string(ln) + ": unknown keyword " + kw; return false; }
  }
  if (!head) { err = "empty model"; return false; }
  for (auto &it : m.items) if (it.pts.empty()) { err = "item " + it.id + " has no PT"; return false; }
  return true;
}

bool ReadModel(const std::string &path, Model &m, Grid &g, std::string &err)
{
  std::ifstream f(path.c_str(), std::ios::binary);
  if (!f) { err = "cannot open model file " + path; return false; }
  std::stringstream ss; ss << f.rdbuf();
  return ParseModel(ss.str(), m, g, err);
}

bool WriteModel(const std::string &path, const Model &m, const Grid &g, std::string &err)
{
  FILE *f = fopen(path.c_str(), "wb");
  if (!f) { err = "cannot write " + path; return false; }
  fprintf(f, "HMOD 1\nNAME %s\n", m.name.c_str());
  for (auto &p : g.planes) fprintf(f, "PLANE %c %s %.3f\n", p.axis, p.name.c_str(), p.pos);
  static const char *kn[] = { "PIPE", "PART", "SUPPORT", "EQUIPMENT" };
  for (auto &it : m.items) {
    fprintf(f, "ITEM %s %s\n", kn[it.kind], it.id.c_str());
    if (!it.subType.empty()) fprintf(f, "  SUB %s\n", it.subType.c_str());
    for (auto &a : it.attr) fprintf(f, "  ATTR %s %s\n", a.first.c_str(), a.second.c_str());
    if (it.od > 0) fprintf(f, "  OD %.3f\n", it.od);
    for (auto &p : it.pts) fprintf(f, "  PT %.3f %.3f %.3f\n", p.x, p.y, p.z);
    fprintf(f, "END\n");
  }
  fclose(f);
  return true;
}

} // namespace HWOPID
