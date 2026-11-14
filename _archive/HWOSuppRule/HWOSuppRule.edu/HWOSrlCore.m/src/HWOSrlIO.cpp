// HWOSrlIO.cpp (OUT-223 v01) — rule book file (.hsr), catalogue CSV, Export / Import between ships (p6).
//
// .hsr text format (UTF-8, one key per line, '#' comment):
//   [Book]        Project= Ship= PipeSpecs=a,b,c
//   [Catalogue]   code;group;type;material;rod;hole;ndMin;ndMax;desc        (one ancillary per line)
//   [Profiles]    one profile spec name per line (/SEA60X6.SS400 ...)
//   [Area <name>] Project= Description= Kind= MinBore= MaxBore=
//                 Ancillary=c1,c2            CommonSpecs=*|s1,s2         Common=15:c1,20:c1
//                 Specific=<spec>|<sys1,sys2>|15:c,20:c          (repeatable)
//                 SpanProfiles=  LegProfiles=  SlidingPad=S11:SL2,L10:TL4
//                 TypeSize=<main>|<maxH>|<profileSpec>|<material>|<nd>:<subtype>,<span>,<leg>,<pad>;<nd>:...   (one line per height bucket)
//                 TrayAnc=300:TRCL-A,600:TRCL-B      TrayTypeSize=<same as TypeSize, key = max tray width>
#include "HWOSrlModel.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <set>

namespace HWOSRL {

static std::string Trim(const std::string &s) { size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
static std::vector<std::string> Split(const std::string &s, char c)
{
  std::vector<std::string> v; std::string cur;
  for (char x : s) { if (x == c) { v.push_back(Trim(cur)); cur.clear(); } else cur += x; }
  v.push_back(Trim(cur));
  if (v.size() == 1 && v[0].empty()) v.clear();
  return v;
}
static std::string Join(const std::vector<std::string> &v, char c) { std::string s; for (size_t i = 0; i < v.size(); ++i) { if (i) s += c; s += v[i]; } return s; }
static std::string Num(double x) { char b[32]; snprintf(b, sizeof b, "%.6g", x); return b; }

static std::map<int, std::string> ParseNdMap(const std::string &s)
{
  std::map<int, std::string> m;
  for (auto &p : Split(s, ',')) { size_t c = p.find(':'); if (c != std::string::npos) m[atoi(p.substr(0, c).c_str())] = Trim(p.substr(c + 1)); }
  return m;
}
static std::string NdMapText(const std::map<int, std::string> &m)
{
  std::string s; for (auto &kv : m) { if (!s.empty()) s += ','; s += std::to_string(kv.first) + ":" + kv.second; } return s;
}
static void ParseBucket(const std::string &s, std::map<std::string, TypeSize> &dst)
{
  auto f = Split(s, '|'); if (f.size() < 4) return;
  TypeSize &ts = dst[f[0]]; ts.mainType = f[0];
  HeightBucket bk; bk.maxH = atof(f[1].c_str()); bk.profileSpec = f[2]; bk.material = f[3];
  if (f.size() >= 5) for (auto &row : Split(f[4], ';')) {
    size_t c = row.find(':'); if (c == std::string::npos) continue;
    auto v = Split(row.substr(c + 1), ',');
    TSRow r; if (v.size() > 0) r.subtype = v[0]; if (v.size() > 1) r.span = v[1]; if (v.size() > 2) r.leg = v[2]; if (v.size() > 3) r.pad = v[3];
    bk.rows[atoi(row.substr(0, c).c_str())] = r;
  }
  ts.buckets.push_back(bk);
}
static void WriteBuckets(std::ostringstream &o, const char *key, const std::map<std::string, TypeSize> &m)
{
  for (auto &kv : m) for (auto &bk : kv.second.buckets) {
    o << key << "=" << kv.first << "|" << Num(bk.maxH) << "|" << bk.profileSpec << "|" << bk.material << "|";
    bool first = true;
    for (auto &r : bk.rows) { if (!first) o << ';'; first = false; o << r.first << ":" << r.second.subtype << "," << r.second.span << "," << r.second.leg << "," << r.second.pad; }
    o << "\n";
  }
}
static Ancillary ParseAnc(const std::string &line)
{
  auto f = Split(line, ';'); Ancillary a;
  f.resize(9);
  a.code = f[0]; a.group = f[1]; a.type = f[2]; a.material = f[3];
  a.rod = atof(f[4].c_str()); a.hole = atof(f[5].c_str());
  if (!f[6].empty()) a.ndMin = atof(f[6].c_str());
  if (!f[7].empty()) a.ndMax = atof(f[7].c_str());
  a.desc = f[8];
  return a;
}
static std::string AncText(const Ancillary &a)
{
  return a.code + ";" + a.group + ";" + a.type + ";" + a.material + ";" + Num(a.rod) + ";" + Num(a.hole) + ";" + Num(a.ndMin) + ";" + (a.ndMax >= 1e9 ? std::string("") : Num(a.ndMax)) + ";" + a.desc;
}

bool ReadBookText(const std::string &text, RuleBook &b, std::string &err)
{
  b = RuleBook();
  std::istringstream in(text); std::string line, sec; Area *cur = nullptr; int ln = 0;
  while (std::getline(in, line)) {
    ++ln; line = Trim(line);
    if (line.empty() || line[0] == '#') continue;
    if (line[0] == '[') {
      size_t e = line.find(']'); if (e == std::string::npos) { err = "line " + std::to_string(ln) + ": bad section"; return false; }
      sec = Trim(line.substr(1, e - 1)); cur = nullptr;
      if (sec.compare(0, 5, "Area ") == 0) { Area a; a.name = Trim(sec.substr(5)); b.areas.push_back(a); cur = &b.areas.back(); sec = "Area"; }
      continue;
    }
    if (sec == "Catalogue") { Ancillary a = ParseAnc(line); if (!a.code.empty()) b.catalogue.push_back(a); continue; }
    if (sec == "Profiles") { b.profiles.push_back(ParseProfileName(line)); continue; }
    size_t eq = line.find('='); if (eq == std::string::npos) { err = "line " + std::to_string(ln) + ": key=value expected"; return false; }
    std::string k = Trim(line.substr(0, eq)), v = Trim(line.substr(eq + 1));
    if (sec == "Book") {
      if (k == "Project") b.project = v; else if (k == "Ship") b.ship = v; else if (k == "PipeSpecs") b.pipeSpecs = Split(v, ',');
    } else if (sec == "Area" && cur) {
      Area &a = *cur;
      if (k == "Project") a.project = v; else if (k == "Description") a.desc = v; else if (k == "Kind") a.kind = v;
      else if (k == "MinBore") a.minBore = atoi(v.c_str()); else if (k == "MaxBore") a.maxBore = atoi(v.c_str());
      else if (k == "Ancillary") a.ancSel = Split(v, ','); else if (k == "CommonSpecs") a.commonSpecs = Split(v, ',');
      else if (k == "Common") a.commonType = ParseNdMap(v);
      else if (k == "Specific") { auto f = Split(v, '|'); if (f.size() >= 3) { SpecRule r; r.spec = f[0]; for (auto &s : Split(f[1], ',')) r.systems.insert(s); r.ndType = ParseNdMap(f[2]); a.specific.push_back(r); } }
      else if (k == "SpanProfiles") a.spanProfiles = Split(v, ','); else if (k == "LegProfiles") a.legProfiles = Split(v, ',');
      else if (k == "SlidingPad") { for (auto &p : Split(v, ',')) { size_t c = p.find(':'); if (c != std::string::npos) a.slidingPad[Trim(p.substr(0, c))] = Trim(p.substr(c + 1)); } }
      else if (k == "TypeSize") ParseBucket(v, a.typeSize);
      else if (k == "TrayAnc") a.trayAnc = ParseNdMap(v);
      else if (k == "TrayTypeSize") ParseBucket(v, a.trayTypeSize);
    }
  }
  for (auto &a : b.areas) for (auto *m : { &a.typeSize, &a.trayTypeSize })
    for (auto &kv : *m) std::sort(kv.second.buckets.begin(), kv.second.buckets.end(), [](const HeightBucket &x, const HeightBucket &y) { return x.maxH < y.maxH; });
  return true;
}

bool ReadBook(const std::string &path, RuleBook &b, std::string &err)
{
  std::ifstream f(path.c_str(), std::ios::binary); if (!f) { err = "cannot open " + path; return false; }
  std::stringstream ss; ss << f.rdbuf();
  return ReadBookText(ss.str(), b, err);
}

std::string WriteBookText(const RuleBook &b)
{
  std::ostringstream o;
  o << "# HWO Support Rule book (.hsr) v1 — OUT-223 Area based Support Rule\n";
  o << "[Book]\nProject=" << b.project << "\nShip=" << b.ship << "\n";
  if (!b.pipeSpecs.empty()) o << "PipeSpecs=" << Join(b.pipeSpecs, ',') << "\n";
  o << "\n[Catalogue]\n# code;group;type;material;rod;hole;ndMin;ndMax;desc\n";
  for (auto &a : b.catalogue) o << AncText(a) << "\n";
  o << "\n[Profiles]\n"; for (auto &p : b.profiles) o << p.name << "\n";
  for (auto &a : b.areas) {
    o << "\n[Area " << a.name << "]\nProject=" << a.project << "\nDescription=" << a.desc << "\nKind=" << a.kind
      << "\nMinBore=" << a.minBore << "\nMaxBore=" << a.maxBore << "\n";
    if (!a.ancSel.empty()) o << "Ancillary=" << Join(a.ancSel, ',') << "\n";
    if (!a.commonSpecs.empty()) o << "CommonSpecs=" << Join(a.commonSpecs, ',') << "\n";
    if (!a.commonType.empty()) o << "Common=" << NdMapText(a.commonType) << "\n";
    for (auto &r : a.specific) { std::vector<std::string> s(r.systems.begin(), r.systems.end()); o << "Specific=" << r.spec << "|" << Join(s, ',') << "|" << NdMapText(r.ndType) << "\n"; }
    if (!a.spanProfiles.empty()) o << "SpanProfiles=" << Join(a.spanProfiles, ',') << "\n";
    if (!a.legProfiles.empty()) o << "LegProfiles=" << Join(a.legProfiles, ',') << "\n";
    if (!a.slidingPad.empty()) { o << "SlidingPad="; bool f = true; for (auto &kv : a.slidingPad) { if (!f) o << ','; f = false; o << kv.first << ":" << kv.second; } o << "\n"; }
    WriteBuckets(o, "TypeSize", a.typeSize);
    if (!a.trayAnc.empty()) o << "TrayAnc=" << NdMapText(a.trayAnc) << "\n";
    WriteBuckets(o, "TrayTypeSize", a.trayTypeSize);
  }
  return o.str();
}

bool WriteBook(const std::string &path, const RuleBook &b, std::string &err)
{
  std::ofstream f(path.c_str(), std::ios::binary); if (!f) { err = "cannot write " + path; return false; }
  f << WriteBookText(b); return true;
}

bool ReadCatalogueCsv(const std::string &path, RuleBook &b, std::string &err)
{
  std::ifstream f(path.c_str()); if (!f) { err = "cannot open " + path; return false; }
  std::string line; int n = 0;
  while (std::getline(f, line)) {
    line = Trim(line); if (line.empty() || line[0] == '#') continue;
    Ancillary a = ParseAnc(line); if (a.code.empty() || a.code == "code") continue;
    bool dup = false; for (auto &x : b.catalogue) if (x.code == a.code) { x = a; dup = true; }
    if (!dup) b.catalogue.push_back(a);
    ++n;
  }
  if (!n) { err = "no ancillary rows in " + path; return false; }
  return true;
}

// ---------------- p6 Export / Import ----------------
RuleBook ExportAreas(const RuleBook &b, const std::vector<std::string> &names, const std::string &newShip, const std::map<std::string, std::string> &ren)
{
  RuleBook o; o.project = b.project; o.ship = newShip.empty() ? b.ship : newShip; o.pipeSpecs = b.pipeSpecs;
  std::set<std::string> anc, prof;
  for (auto &a : b.areas) {
    if (!names.empty() && std::find(names.begin(), names.end(), a.name) == names.end()) continue;
    Area x = a;
    for (auto &kv : ren) if (x.name.compare(0, kv.first.size(), kv.first) == 0) { x.name = kv.second + x.name.substr(kv.first.size()); break; }
    o.areas.push_back(x);
    // "Export할 때, 해당 Area와 연관된 모든 설정값이 추출" (p8): catalogue rows and profiles used by the area travel with it
    for (auto &c : a.ancSel) anc.insert(c);
    for (auto &p : a.spanProfiles) prof.insert(p);
    for (auto &p : a.legProfiles) prof.insert(p);
    for (auto &kv : a.typeSize) for (auto &bk : kv.second.buckets) for (auto &r : bk.rows) { prof.insert(r.second.span); prof.insert(r.second.leg); }
  }
  for (auto &c : b.catalogue) if (anc.count(c.code)) o.catalogue.push_back(c);
  for (auto &p : b.profiles) if (prof.count(p.name)) o.profiles.push_back(p);
  return o;
}

int ImportBook(RuleBook &dst, const RuleBook &src, int mode, Msgs &m)
{
  int n = 0;
  for (auto &c : src.catalogue) { bool have = false; for (auto &x : dst.catalogue) if (x.code == c.code) have = true; if (!have) dst.catalogue.push_back(c); }
  for (auto &p : src.profiles) if (!FindProfile(dst, p.name)) dst.profiles.push_back(p);
  for (auto a : src.areas) {
    Area *ex = FindArea(dst, a.name);
    if (ex && mode == 0) { Msg x; x.level = 1; x.area = a.name; x.text = "exists in target — skipped"; m.push_back(x); continue; }
    if (ex && mode == 1) { *ex = a; ex->project = dst.project.empty() ? a.project : dst.project; ++n; Msg x; x.area = a.name; x.text = "replaced"; m.push_back(x); continue; }
    if (ex && mode == 2) { std::string base = a.name + "_IMP"; a.name = base; for (int k = 2; FindArea(dst, a.name); ++k) a.name = base + std::to_string(k); }
    if (!dst.project.empty()) a.project = dst.project;
    dst.areas.push_back(a); ++n;
    Msg x; x.area = a.name; x.text = "imported from ship " + src.ship; m.push_back(x);
  }
  return n;
}

} // namespace HWOSRL
