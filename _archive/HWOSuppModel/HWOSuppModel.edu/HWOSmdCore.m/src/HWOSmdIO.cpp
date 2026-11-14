// HWOSmdIO.cpp (OUT-224 v01) — support text (stored in the support as String parameter "<name>_Data"), run dump (.hrun),
// SCTN NC information CSV, summary.
#include "HWOSmdModel.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace HWOSMD {

static std::string N(double v) { char b[40]; snprintf(b, sizeof b, "%.4f", v); std::string s = b; while (s.size() > 1 && s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); return s; }
static std::string P(const V3 &v) { return N(v.x) + "," + N(v.y) + "," + N(v.z); }
static std::vector<std::string> Sp(const std::string &s, char c)
{
  std::vector<std::string> v; std::string cur;
  for (char x : s) { if (x == c) { v.push_back(cur); cur.clear(); } else cur += x; }
  v.push_back(cur); return v;
}
static V3 PV(const std::string &s) { auto f = Sp(s, ','); V3 v; if (f.size() >= 3) { v.x = atof(f[0].c_str()); v.y = atof(f[1].c_str()); v.z = atof(f[2].c_str()); } return v; }
static std::string Trim(const std::string &s) { size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }

std::string ToText(const Support &s)
{
  std::ostringstream o; const Request &q = s.req;
  o << "SUPPORT " << s.name << "\n";
  o << "Area=" << s.area << "\nMain=" << s.mainType << "\nSubtype=" << s.subtype << "\nStatus=" << StatusName(s.status) << "\nMaster=" << s.master << "\n";
  std::string ids; for (auto &i : q.runIds) ids += (ids.empty() ? "" : ",") + i;
  o << "Req.Runs=" << ids << "\nReq.Pick=" << P(q.pick) << "\nReq.Main=" << q.mainType << "\nReq.AncDir=" << (int)q.ancDir << "\nReq.Foot=" << N(q.footLevel) << "\nReq.FootHost=" << q.footHost
    << "\nReq.Opt=" << q.supportDimension << "," << q.ancillaryInfo << "," << q.profilePad << "," << q.weldMark << "," << q.orthogonalToPipe << "," << q.creationByVolume
    << "\nReq.Offset=" << P(q.offset) << "\nReq.Width=" << N(q.widthStart) << "," << N(q.widthEnd) << "\nReq.AdjH=" << N(q.adjustHeight)
    << "\nReq.Subtype=" << q.subtypeOverride << "\nReq.Flip=" << q.flipFlange << "\nReq.Master=" << q.master << "\nReq.Mirror=" << q.mirror << "\nReq.Zigzag=" << q.zigzag << "\n";
  for (auto &kv : q.ancOverride) o << "Req.Anc=" << kv.first << "|" << kv.second << "\n";
  o << "Frame=" << P(s.frame.o) << "|" << P(s.frame.n) << "|" << P(s.frame.w) << "|" << P(s.frame.up) << "\n";
  o << "Geo=" << N(s.spanTop) << "," << N(s.height) << "," << N(s.wStart) << "," << N(s.wEnd) << "\n";
  for (auto &m : s.members) {
    o << "M=" << m.name << "|" << (int)m.role << "|" << m.section << "|" << m.material << "|" << P(m.a) << "|" << P(m.b) << "|" << N(m.snipStart) << "," << N(m.snipEnd)
      << "|" << m.miterStart << "," << m.miterEnd << "|";
    for (size_t i = 0; i < m.holes.size(); ++i) o << (i ? ";" : "") << N(m.holes[i].s) << ":" << N(m.holes[i].dia) << ":" << m.holes[i].forAnc;
    o << "\n";
  }
  for (auto &a : s.anc) o << "A=" << a.runId << "|" << a.code << "|" << a.group << "|" << a.type << "|" << a.material << "|" << a.slidingPad << "|" << P(a.at) << "|" << N(a.rod) << "|" << N(a.hole) << "|" << N(a.od) << "|" << a.nd << "|" << a.name << "|" << a.user << "|" << a.flip << "\n";
  for (auto &e : s.edits) o << "E=" << e << "\n";
  for (auto &p : s.pads) o << "P=" << P(p.at) << "|" << p.spec << "|" << p.forMember << "\n";
  for (auto &r : s.rel) o << "R=" << r.runId << "|" << (int)r.kind << "|" << r.seg << ":" << r.nn << "|" << N(r.t) << "|" << N(r.w) << "|" << N(r.dz) << "|" << N(r.od) << "|" << N(r.h) << "|" << r.nd << "|" << r.spec << "|" << r.system << "|" << r.sig << "\n";
  for (auto &i : s.include) o << "I=" << i << "\n";
  for (auto &n : s.notes) o << "N=" << n << "\n";
  for (auto &kv : s.prod) o << "Prod." << kv.first << "=" << kv.second << "\n";
  o << "Color=" << s.color << "\nPvol=" << s.pvol << "\nEND\n";
  return o.str();
}

static Status StatusOf(const std::string &n) { for (int i = 0; i <= (int)ST_FAILED; ++i) if (n == StatusName((Status)i)) return (Status)i; return ST_NEW; }

bool FromText(const std::string &t, Support &s, std::string &err)
{
  s = Support(); std::istringstream in(t); std::string line; bool started = false;
  while (std::getline(in, line)) {
    line = Trim(line); if (line.empty()) continue;
    if (line.compare(0, 8, "SUPPORT ") == 0) { s.name = Trim(line.substr(8)); started = true; continue; }
    if (line == "END") return started;
    size_t e = line.find('='); if (e == std::string::npos) continue;
    std::string k = line.substr(0, e), v = line.substr(e + 1); Request &q = s.req;
    if (k == "Area") s.area = v; else if (k == "Main") s.mainType = v; else if (k == "Subtype") s.subtype = v; else if (k == "Status") s.status = StatusOf(v); else if (k == "Master") s.master = v;
    else if (k == "Req.Runs") { q.runIds.clear(); if (!v.empty()) q.runIds = Sp(v, ','); }
    else if (k == "Req.Pick") q.pick = PV(v); else if (k == "Req.Main") q.mainType = v; else if (k == "Req.AncDir") q.ancDir = (Dir)atoi(v.c_str());
    else if (k == "Req.Foot") q.footLevel = atof(v.c_str()); else if (k == "Req.FootHost") q.footHost = v;
    else if (k == "Req.Opt") { auto f = Sp(v, ','); if (f.size() >= 6) { q.supportDimension = f[0] == "1"; q.ancillaryInfo = f[1] == "1"; q.profilePad = f[2] == "1"; q.weldMark = f[3] == "1"; q.orthogonalToPipe = f[4] == "1"; q.creationByVolume = f[5] == "1"; } }
    else if (k == "Req.Offset") q.offset = PV(v); else if (k == "Req.Width") { auto f = Sp(v, ','); if (f.size() >= 2) { q.widthStart = atof(f[0].c_str()); q.widthEnd = atof(f[1].c_str()); } }
    else if (k == "Req.AdjH") q.adjustHeight = atof(v.c_str()); else if (k == "Req.Subtype") q.subtypeOverride = v; else if (k == "Req.Flip") q.flipFlange = v == "1"; else if (k == "Req.Master") q.master = v;
    else if (k == "Req.Mirror") q.mirror = v == "1"; else if (k == "Req.Zigzag") q.zigzag = v == "1";
    else if (k == "Req.Anc") { size_t b = v.find('|'); if (b != std::string::npos) q.ancOverride[v.substr(0, b)] = v.substr(b + 1); }
    else if (k == "E") s.edits.push_back(v);
    else if (k == "Frame") { auto f = Sp(v, '|'); if (f.size() >= 4) { s.frame.o = PV(f[0]); s.frame.n = PV(f[1]); s.frame.w = PV(f[2]); s.frame.up = PV(f[3]); } }
    else if (k == "Geo") { auto f = Sp(v, ','); if (f.size() >= 4) { s.spanTop = atof(f[0].c_str()); s.height = atof(f[1].c_str()); s.wStart = atof(f[2].c_str()); s.wEnd = atof(f[3].c_str()); } }
    else if (k == "M") {
      auto f = Sp(v, '|'); if (f.size() < 9) { err = "bad member line"; return false; }
      Member m; m.name = f[0]; m.role = (MemberRole)atoi(f[1].c_str()); m.section = f[2]; m.material = f[3]; m.a = PV(f[4]); m.b = PV(f[5]);
      auto sn = Sp(f[6], ','); if (sn.size() >= 2) { m.snipStart = atof(sn[0].c_str()); m.snipEnd = atof(sn[1].c_str()); }
      auto mi = Sp(f[7], ','); if (mi.size() >= 2) { m.miterStart = mi[0] == "1"; m.miterEnd = mi[1] == "1"; }
      if (!f[8].empty()) for (auto &h : Sp(f[8], ';')) { auto g = Sp(h, ':'); if (g.size() >= 3) { Hole x; x.s = atof(g[0].c_str()); x.dia = atof(g[1].c_str()); x.forAnc = g[2]; m.holes.push_back(x); } }
      s.members.push_back(m);
    }
    else if (k == "A") { auto f = Sp(v, '|'); if (f.size() >= 12) { AncPlace a; a.runId = f[0]; a.code = f[1]; a.group = f[2]; a.type = f[3]; a.material = f[4]; a.slidingPad = f[5]; a.at = PV(f[6]);
      a.rod = atof(f[7].c_str()); a.hole = atof(f[8].c_str()); a.od = atof(f[9].c_str()); a.nd = atoi(f[10].c_str()); a.name = f[11];
      if (f.size() >= 14) { a.user = f[12] == "1"; a.flip = f[13] == "1"; } s.anc.push_back(a); } }
    else if (k == "P") { auto f = Sp(v, '|'); if (f.size() >= 3) { Pad p; p.at = PV(f[0]); p.spec = f[1]; p.forMember = f[2]; s.pads.push_back(p); } }
    else if (k == "R") {
      size_t pos = 0; std::vector<std::string> f; for (int i = 0; i < 11; ++i) { size_t b = v.find('|', pos); if (b == std::string::npos) break; f.push_back(v.substr(pos, b - pos)); pos = b + 1; }
      if (f.size() < 11) { err = "bad relate line"; return false; }
      Relate r; r.runId = f[0]; r.kind = (HWOSRL::RunKind)atoi(f[1].c_str()); r.seg = atoi(f[2].c_str()); { size_t c = f[2].find(':'); if (c != std::string::npos) r.nn = atoi(f[2].c_str() + c + 1); } r.t = atof(f[3].c_str()); r.w = atof(f[4].c_str()); r.dz = atof(f[5].c_str());
      r.od = atof(f[6].c_str()); r.h = atof(f[7].c_str()); r.nd = atoi(f[8].c_str()); r.spec = f[9]; r.system = f[10]; r.sig = v.substr(pos);
      s.rel.push_back(r);
    }
    else if (k == "I") s.include.push_back(v); else if (k == "N") s.notes.push_back(v);
    else if (k.compare(0, 5, "Prod.") == 0) s.prod[k.substr(5)] = v;
    else if (k == "Color") s.color = v; else if (k == "Pvol") s.pvol = atoi(v.c_str());
  }
  err = started ? "END missing" : "SUPPORT line missing";
  return false;
}

std::string RunsToText(const std::vector<Run> &runs)
{
  std::ostringstream o;
  o << "# HWO run dump (.hrun) v1 — RUN <id> <PIPE|TRAY> <od|width> <trayH> <insul> <nd> <spec> <system> <line>, then P x y z per node\n";
  for (auto &r : runs) {
    o << "RUN " << r.id << " " << (r.kind == HWOSRL::RUN_PIPE ? "PIPE" : "TRAY") << " " << N(r.od) << " " << N(r.h) << " " << N(r.insul) << " " << r.nd << " "
      << (r.spec.empty() ? "-" : r.spec) << " " << (r.system.empty() ? "-" : r.system) << " " << (r.line.empty() ? "-" : r.line) << "\n";
    for (auto &p : r.pts) o << "P " << N(p.x) << " " << N(p.y) << " " << N(p.z) << "\n";
  }
  return o.str();
}

bool RunsFromText(const std::string &t, std::vector<Run> &runs, std::string &err)
{
  runs.clear(); std::istringstream in(t); std::string line; int ln = 0;
  while (std::getline(in, line)) {
    ++ln; line = Trim(line); if (line.empty() || line[0] == '#') continue;
    std::istringstream ls(line); std::string k; ls >> k;
    if (k == "RUN") {
      Run r; std::string kind, sp, sy, li; ls >> r.id >> kind >> r.od >> r.h >> r.insul >> r.nd >> sp >> sy >> li;
      if (!ls) { err = "line " + std::to_string(ln) + ": bad RUN"; return false; }
      r.kind = kind == "TRAY" ? HWOSRL::RUN_TRAY : HWOSRL::RUN_PIPE; r.spec = sp == "-" ? "" : sp; r.system = sy == "-" ? "" : sy; r.line = li == "-" ? "" : li;
      runs.push_back(r);
    } else if (k == "P") {
      if (runs.empty()) { err = "line " + std::to_string(ln) + ": P before RUN"; return false; }
      V3 p; ls >> p.x >> p.y >> p.z; runs.back().pts.push_back(p);
    }
  }
  return true;
}

std::string NcCsv(const std::vector<Support> &sups)
{
  // SCTN NC information (p16) — one row per section: cut length, holes (distance from start @ diameter), snips, miters  [A] format
  std::ostringstream o;
  o << "Support;Member;Role;Section;Material;CutLength;Holes(s@dia);SnipStart;SnipEnd;MiterStart;MiterEnd\n";
  static const char *roles[] = { "SPAN", "LEG", "BRACE", "HEADER" };
  for (auto &s : sups) for (auto &m : s.members) {
    o << s.name << ";" << m.name << ";" << roles[m.role] << ";" << m.section << ";" << m.material << ";" << N(std::round(Len(m.b - m.a) * 10) / 10) << ";";
    for (size_t i = 0; i < m.holes.size(); ++i) o << (i ? " " : "") << N(std::round(m.holes[i].s * 10) / 10) << "@" << N(m.holes[i].dia);
    o << ";" << (m.snipStart > 0 ? "S" + N(m.snipStart) : "") << ";" << (m.snipEnd > 0 ? "S" + N(m.snipEnd) : "") << ";" << (m.miterStart ? "Y" : "") << ";" << (m.miterEnd ? "Y" : "") << "\n";
  }
  return o.str();
}

std::string Summary(const Support &s)
{
  std::ostringstream o;
  double L = s.members.empty() ? 0 : Len(s.members[0].b - s.members[0].a);
  o << s.name << "  " << StatusName(s.status) << "  area " << s.area << "  main " << s.mainType << " / " << s.subtype
    << "  span " << N(std::round(L)) << "  height " << N(std::round(s.height)) << "  members " << s.members.size() << "  ancillaries " << s.anc.size() << "\n";
  for (auto &a : s.anc) o << "   " << a.runId << ": " << a.code << " (" << a.name << ") at " << P(a.at) << "\n";
  for (auto &m : s.members) { o << "   " << m.name << " " << m.section << " L=" << N(std::round(Len(m.b - m.a) * 10) / 10); if (!m.holes.empty()) o << " holes " << m.holes.size(); o << "\n"; }
  for (auto &n : s.notes) o << "   note: " << n << "\n";
  return o.str();
}

std::string SettingsToText(const Settings &st)
{
  std::ostringstream o;
  o << "# HWO support Personal Setting (.hss)\nZone=" << st.zone << "\nCode=" << st.code << "\nIndex=" << st.index << "\nIndexMax=" << st.indexMax << "\nAppend=" << st.append << "\nInfill=" << st.infill
    << "\nArea=" << st.area << "\nTolerance=" << N(st.tolerance) << "\nFlgGapH=" << N(st.flgGapH) << "\nFlgGapV=" << N(st.flgGapV) << "\nMinSnipOffset=" << N(st.minSnipOffset)
    << "\nMinSnipSize=" << N(st.minSnipSize) << "\nBracingAngle=" << N(st.bracingAngle) << "\nBracingProportion=" << st.bracingProportion << "\nBracingOffset=" << N(st.bracingOffset)
    << "\nPipeClear=" << N(st.pipeClear) << "\nMaxBand=" << N(st.maxBand) << "\n";
  return o.str();
}
void SettingsFromText(const std::string &t, Settings &st)
{
  std::istringstream in(t); std::string line;
  while (std::getline(in, line)) {
    line = Trim(line); if (line.empty() || line[0] == '#') continue;
    size_t e = line.find('='); if (e == std::string::npos) continue;
    std::string k = Trim(line.substr(0, e)), v = Trim(line.substr(e + 1)); double d = atof(v.c_str());
    if (k == "Zone") st.zone = v; else if (k == "Code") st.code = v; else if (k == "Index") st.index = (int)d; else if (k == "IndexMax") st.indexMax = (int)d;
    else if (k == "Append") st.append = v == "1"; else if (k == "Infill") st.infill = v == "1"; else if (k == "Area") st.area = v;
    else if (k == "Tolerance") st.tolerance = d; else if (k == "FlgGapH") st.flgGapH = d; else if (k == "FlgGapV") st.flgGapV = d;
    else if (k == "MinSnipOffset") st.minSnipOffset = d; else if (k == "MinSnipSize") st.minSnipSize = d; else if (k == "BracingAngle") st.bracingAngle = d;
    else if (k == "BracingProportion") st.bracingProportion = v == "1"; else if (k == "BracingOffset") st.bracingOffset = d;
    else if (k == "PipeClear") st.pipeClear = d; else if (k == "MaxBand") st.maxBand = d;
  }
}

} // namespace HWOSMD
