// HWOSutOps.cpp (OUT-225 v01) — see HWOSutOps.h. [A] = assumption to agree with HWO.
#include "HWOSutOps.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace HWOSUT {

static std::string F(double v) { char b[32]; snprintf(b, sizeof b, "%.1f", v); std::string s = b; if (s.size() > 2 && s.compare(s.size() - 2, 2, ".0") == 0) s.resize(s.size() - 2); return s; }
static Out One(const Support &s, const std::string &msg) { Out o; o.ok = true; o.sups.push_back(s); o.msgs.push_back(s.name + ": " + msg); return o; }
static Out Fail(const std::string &msg) { Out o; o.msgs.push_back(msg); return o; }
static Member *FindM(Support &s, const std::string &key) { for (auto &m : s.members) { size_t u = m.name.rfind('_'); if (m.name == key || (u != std::string::npos && m.name.substr(u + 1) == key)) return &m; } return nullptr; }

Out Redesign(const Ctx &c, const Support &s, const Request &rq)
{
  Settings st = c.st; st.area = s.area;
  std::vector<std::string> others; for (auto &n : c.names) if (n != s.name) others.push_back(n);
  Result r = Design(*c.book, *c.runs, rq, st, others);
  Out o; o.msgs = r.msgs;
  if (!r.ok) { o.msgs.push_back(s.name + ": not changed (re-design failed)"); return o; }
  Support n = r.sup;
  n.name = s.name; n.prod = s.prod; n.color = s.color; n.pvol = s.pvol; n.include = s.include; n.master = s.master; n.edits = s.edits;
  for (auto &m : n.members) { size_t u = m.name.rfind('_'); if (u != std::string::npos) m.name = s.name + m.name.substr(u); }
  for (auto &p : n.pads) { size_t u = p.forMember.rfind('_'); if (u != std::string::npos) p.forMember = s.name + p.forMember.substr(u); }
  ApplyEdits(n);
  for (auto &e : n.editNotes) o.msgs.push_back(s.name + ": " + e);
  n.status = ST_UPTODATE;
  o.ok = true; o.sups.push_back(n);
  return o;
}

static V3 PvolDir(const Support &s) { return s.pvol == 0 ? Unit(V3(s.frame.n.x, s.frame.n.y, 0)) : s.frame.w; }   // p4: Pipe와 동일 방향 / 수직 방향

Out Move(const Ctx &c, const Support &s, double dist)
{
  if (s.pvol == 0) {                                                       // along the pipe: new station, re-designed on the moved plane
    Request rq = s.req; rq.pick = s.frame.o + PvolDir(s) * dist; rq.offset = V3(); rq.creationByVolume = false;
    rq.runIds.clear(); for (auto &r : s.rel) rq.runIds.push_back(r.runId);
    Out o = Redesign(c, s, rq); if (o.ok) o.msgs.push_back(s.name + ": moved " + F(dist) + " along the pipe");
    return o;
  }
  // normal to the pipe: rigid move; pipes that leave the span are reported by the next Update Relate            [A]
  Support n = s; V3 d = PvolDir(s) * dist;
  for (auto &m : n.members) { m.a = m.a + d; m.b = m.b + d; }
  for (auto &a : n.anc) a.at = a.at + d;
  for (auto &p : n.pads) p.at = p.at + d;
  n.frame.o = n.frame.o + d;
  for (auto &r : n.rel) r.w -= dist;
  return One(n, "moved " + F(dist) + " normal to the pipe (Pvol) — ancillaries keep their pipes, check with Update Relate");
}

Out Copy(const Ctx &c, const Support &s, int count, double dist)
{
  Out o; std::vector<std::string> names = c.names;
  for (int k = 1; k <= count; ++k) {
    Request rq = s.req; rq.pick = s.frame.o + PvolDir(s) * (dist * k); rq.offset = V3(); rq.creationByVolume = false;
    rq.runIds.clear(); for (auto &r : s.rel) rq.runIds.push_back(r.runId);
    Settings st = c.st; st.area = s.area;
    Result r = Design(*c.book, *c.runs, rq, st, names);
    for (auto &m : r.msgs) o.msgs.push_back(m);
    if (!r.ok) { o.msgs.push_back("copy " + std::to_string(k) + " at " + F(dist * k) + ": not created"); continue; }
    Support n = r.sup; n.edits = s.edits; n.color = s.color; n.pvol = s.pvol; ApplyEdits(n);
    names.push_back(n.name); o.sups.push_back(n);
    o.msgs.push_back(n.name + ": copy of " + s.name + " at " + F(dist * k));
  }
  o.ok = !o.sups.empty();
  return o;
}

Out Flip(const Ctx &c, const Support &s, bool edge)
{
  const std::string &t = s.mainType;
  bool cant = t == "D" || t == "E" || t == "K" || t == "J";
  if (!edge) {
    if (!cant) return Fail(s.name + ": main type " + t + " is symmetric — Center flip changes nothing (use Edge)");
    Request rq = s.req; rq.mirror = !rq.mirror; rq.creationByVolume = false; rq.runIds.clear(); for (auto &r : s.rel) rq.runIds.push_back(r.runId);
    rq.pick = s.frame.o; rq.offset = V3();
    Out o = Redesign(c, s, rq); if (o.ok) o.msgs.push_back(s.name + ": flipped about the centre (leg on the other side)");
    return o;
  }
  // Edge: mirror about the first leg axis (or the span start), in the frame plane                                [A]
  double wEdge = 0; bool found = false;
  for (auto &m : s.members) if (m.role == ROLE_LEG) { wEdge = AbsToFrame(s.frame, m.a).x; found = true; break; }
  if (!found && !s.members.empty()) wEdge = AbsToFrame(s.frame, s.members[0].a).x;
  Support n = s;
  auto Mir = [&](const V3 &p) { V3 l = AbsToFrame(s.frame, p); l.x = 2 * wEdge - l.x; return FrameToAbs(s.frame, l); };
  for (auto &m : n.members) { m.a = Mir(m.a); m.b = Mir(m.b); }
  for (auto &p : n.pads) p.at = Mir(p.at);
  n.anc.clear(); for (auto &m : n.members) m.holes.erase(std::remove_if(m.holes.begin(), m.holes.end(), [](const Hole &h) { return h.forAnc.find('@') != std::string::npos; }), m.holes.end());
  n.notes.push_back("Edge flip: the span left its pipes — ancillaries removed, re-attach with Ancillary Manager");
  return One(n, "flipped about the edge (w = " + F(wEdge) + ")");
}

Out SetPvol(const Support &s, int pvol) { Support n = s; n.pvol = pvol ? 1 : 0; return One(n, std::string("Pvol = ") + (n.pvol ? "normal to pipe" : "same as pipe")); }
Out SetColor(const Support &s, const std::string &col) { Support n = s; n.color = col; return One(n, "colour " + col); }

Out AddEdit(const Support &s, const std::string &e)
{
  // replay only the new edit on the current geometry (earlier edits are already in it); the full list is kept for Follow
  Support n = s; std::vector<std::string> all = s.edits; all.push_back(e);
  n.edits = { e }; ApplyEdits(n); n.edits = all;
  Out o = One(n, "edit " + e);
  for (auto &x : n.editNotes) o.msgs.push_back(n.name + ": " + x);
  if (!n.editNotes.empty() && n.editNotes.back().find(e) != std::string::npos) { o.ok = false; }
  return o;
}
Out ProfileSize(const Support &s, const std::string &k, const std::string &sec) { return AddEdit(s, "SECTION|" + k + "|" + sec); }
Out ExtendProfile(const Support &s, const std::string &m, double a, double b) { return AddEdit(s, "EXTEND|" + m + "|" + F(a) + "|" + F(b)); }
Out ExtendToPoint(const Support &s, const std::string &key, const V3 &p)
{
  Support n = s; Member *m = FindM(n, key); if (!m) return Fail(s.name + ": member " + key + " not found");
  V3 d = Unit(m->b - m->a); double ta = Dot(p - m->a, d), L = Len(m->b - m->a);
  // the end nearer to the projected point moves to it
  return std::fabs(ta) < std::fabs(ta - L) ? ExtendProfile(s, key, -ta, 0) : ExtendProfile(s, key, 0, ta - L);
}
Out AddHole(const Support &s, const std::string &m, double sp, double dia) { return AddEdit(s, "HOLE|" + m + "|" + F(sp) + "|" + F(dia) + "|USER"); }
Out DeleteHole(const Support &s, const std::string &m, double sp) { return AddEdit(s, "DELHOLE|" + m + "|" + F(sp)); }
Out AddLug(const Support &s, const std::string &m, double sp, const std::string &t) { return AddEdit(s, "LUG|" + m + "|" + F(sp) + "|" + t); }
Out SplitProfile(const Support &s, const std::string &m, double sp) { return AddEdit(s, "SPLIT|" + m + "|" + F(sp)); }
Out MergeProfiles(const Support &s, const std::string &a, const std::string &b) { return AddEdit(s, "MERGE|" + a + "|" + b); }
Out MirrorCopyProfile(const Support &s, const std::string &key, const std::string &nn)
{
  Support t = s; Member *m = FindM(t, key); if (!m) return Fail(s.name + ": member " + key + " not found");
  double wc = 0; if (!s.members.empty()) wc = (AbsToFrame(s.frame, s.members[0].a).x + AbsToFrame(s.frame, s.members[0].b).x) / 2;
  V3 a = AbsToFrame(s.frame, m->a), b = AbsToFrame(s.frame, m->b); a.x = 2 * wc - a.x; b.x = 2 * wc - b.x;
  char e[256]; snprintf(e, sizeof e, "ADDPROF|%s|%s|%.3f,%.3f,%.3f|%.3f,%.3f,%.3f", nn.c_str(), m->section.c_str(), a.x, a.y, a.z, b.x, b.y, b.z);
  return AddEdit(s, e);
}
Out Stiffeners(const Support &s, double t)
{
  Support n = s; int k = 0;
  for (auto &sp : s.members) {
    if (sp.role != ROLE_SPAN) continue;
    HWOSRL::ProfileSpec p = HWOSRL::ParseProfileName(sp.section);
    if (p.shape != "H") { return Fail(s.name + ": span " + sp.section + " is not an H-BEAM — no stiffener needed"); }
    double th = t > 0 ? t : std::max(6.0, p.t);                             // Size Auto = web thickness, min 6  [A]
    for (auto &lg : s.members) if (lg.role == ROLE_LEG) {
      double sv = Dot(lg.a - sp.a, Unit(sp.b - sp.a));
      n.edits.push_back("STIFF|" + sp.name.substr(sp.name.rfind('_') + 1) + "|" + F(sv) + "|" + F(th)); ++k;
    }
  }
  { Support t = n; std::vector<std::string> all = n.edits; t.edits.assign(all.begin() + s.edits.size(), all.end()); ApplyEdits(t); n = t; n.edits = all; }
  return One(n, std::to_string(k) + " stiffener plates on the H-BEAM span");
}
Out NoPaint(const Support &s, const std::string &m, double sp, double len, double dia)
{
  Support t = s; Member *mm = FindM(t, m); if (!mm) return Fail(s.name + ": member " + m + " not found");
  std::string sh = HWOSRL::ParseProfileName(mm->section).shape;
  if (sh != "L" && sh != "H" && sh != "TUBE" && sh != "C") return Fail(s.name + ": no-paint symbol supports ANG, H-BEAM, TUBE, CHAN (got " + mm->section + ")");
  return AddEdit(s, "NOPAINT|" + m + "|" + F(sp) + "|" + F(len) + "|" + F(dia));
}
Out DeleteNoPaint(const Support &s, const std::string &m)
{
  Support n = s; size_t before = n.edits.size();
  n.edits.erase(std::remove_if(n.edits.begin(), n.edits.end(), [&](const std::string &e) { return e.compare(0, 8, "NOPAINT|") == 0 && (m.empty() || e.find("|" + m + "|") != std::string::npos); }), n.edits.end());
  // re-run from the designed geometry: holes with negative diameter are the symbols
  for (auto &mm : n.members) mm.holes.erase(std::remove_if(mm.holes.begin(), mm.holes.end(), [&](const Hole &h) { return h.dia < 0 && (m.empty() || mm.name.find("_" + m) != std::string::npos); }), mm.holes.end());
  return One(n, std::to_string(before - n.edits.size()) + " no-paint symbols deleted");
}

// ---------------- Ancillary Manager ----------------
static Request Rq(const Support &s) { Request rq = s.req; rq.pick = s.frame.o; rq.offset = V3(); rq.creationByVolume = false; rq.runIds.clear(); for (auto &r : s.rel) rq.runIds.push_back(r.runId); return rq; }
Out AncByRule(const Ctx &c, const Support &s) { Request rq = Rq(s); rq.ancOverride.clear(); Support t = s; t.edits.erase(std::remove(t.edits.begin(), t.edits.end(), std::string("NOANC")), t.edits.end()); return Redesign(c, t, rq); }
Out AncUser(const Ctx &c, const Support &s, const std::string &run, const std::string &code)
{
  if (!HWOSRL::FindAnc(*c.book, code)) return Fail(code + " not in the ancillary catalogue");
  Request rq = Rq(s); rq.ancOverride[run] = code; return Redesign(c, s, rq);
}
Out AncInsert(const Ctx &c, const Support &s, const std::string &run)
{
  Request rq = Rq(s); if (std::find(rq.runIds.begin(), rq.runIds.end(), run) != rq.runIds.end()) return Fail(run + " is already on " + s.name);
  rq.runIds.push_back(run); return Redesign(c, s, rq);
}
Out AncDeleteOne(const Ctx &c, const Support &s, const std::string &run)
{
  Request rq = Rq(s); auto it = std::find(rq.runIds.begin(), rq.runIds.end(), run);
  if (it == rq.runIds.end()) return Fail(run + " is not on " + s.name);
  if (rq.runIds.size() == 1) return Fail(s.name + ": last pipe — delete the support instead");
  rq.runIds.erase(it); rq.ancOverride.erase(run); return Redesign(c, s, rq);
}
Out AncDeleteAll(const Support &s) { return AddEdit(s, "NOANC"); }
Out AncZigzag(const Ctx &c, const Support &s) { Request rq = Rq(s); rq.zigzag = !rq.zigzag; return Redesign(c, s, rq); }

Out UpdateRelate(const Ctx &c, const std::vector<Support> &sups, const std::vector<std::string> &only)
{
  Out o; o.ok = true;
  for (auto &s : sups) {
    if (!only.empty() && std::find(only.begin(), only.end(), s.name) == only.end()) continue;
    if (!NeedsFollow(s, *c.runs)) { o.msgs.push_back(s.name + ": relate up to date"); continue; }
    Result r = Follow(*c.book, s, *c.runs, c.st);
    for (auto &m : r.msgs) o.msgs.push_back(m);
    if (r.ok && r.sup.status != ST_ORPHAN) o.sups.push_back(r.sup);
  }
  return o;
}

// ---------------- Utilities ----------------
std::vector<std::string> RelatePipes(const Support &s) { std::vector<std::string> v; for (auto &r : s.rel) v.push_back(r.runId); return v; }

std::vector<std::pair<std::string, std::string>> SortNumbers(std::vector<Support> &sups, const std::string &zone, const std::string &code, int start, bool asc)
{
  // p29: Group Code + Start No. + sort by X (FR) → new numbers; members / pads renamed, links (master / include) updated
  std::string pre = zone + "-" + code + "-";
  std::vector<Support *> v; for (auto &s : sups) if (s.name.compare(0, pre.size(), pre) == 0) v.push_back(&s);
  std::stable_sort(v.begin(), v.end(), [&](Support *a, Support *b) { return asc ? a->frame.o.x < b->frame.o.x : a->frame.o.x > b->frame.o.x; });
  std::vector<std::pair<std::string, std::string>> ren; int k = start;
  for (auto *s : v) { char b[16]; snprintf(b, sizeof b, "%03d", k++); ren.push_back({ s->name, pre + b }); }
  // two passes so 001 ↔ 002 swaps cannot collide
  for (auto &p : ren) for (auto &s : sups) {
    if (s.name == p.first) {
      for (auto &m : s.members) m.name = p.second + m.name.substr(p.first.size());
      for (auto &pd : s.pads) if (pd.forMember.compare(0, p.first.size(), p.first) == 0) pd.forMember = p.second + pd.forMember.substr(p.first.size());
      s.name = "#" + p.second;
    }
    if (s.master == p.first) s.master = p.second;
    for (auto &i : s.include) if (i == p.first) i = p.second;
  }
  for (auto &s : sups) if (!s.name.empty() && s.name[0] == '#') s.name = s.name.substr(1);
  return ren;
}

Out ProductionInfo(const Support &s, const std::map<std::string, std::string> &info)
{
  Support n = s; for (auto &kv : info) n.prod[kv.first] = kv.second;
  return One(n, std::to_string(info.size()) + " production items registered");
}
Out DesignChange(const Support &s, const std::string &ph, const std::string &cause, const std::string &doc)
{
  Support n = s; n.prod["CHG_PHENOMENON"] = ph; n.prod["CHG_CAUSE"] = cause; n.prod["CHG_DOC"] = doc;
  return One(n, "design change " + ph + "/" + cause + " (" + doc + ")");
}

std::string BomCsv(const std::vector<Support> &sups, const std::string &dept, const std::string &rev, const std::string &mode)
{
  // p32: department / field code, revision, Create / OverWrite / Replace / Cancel; quantity type PA (profile, length), AN (ancillary, ea), AR (pad / plate, ea)  [A] column set
  std::ostringstream o;
  o << "Dept;Rev;Mode;Support;Stage;Zone;Unit;QtyType;Item;Spec;Material;Qty;Unit\n";
  for (auto &s : sups) {
    auto P = [&](const char *k) { auto it = s.prod.find(k); return it == s.prod.end() ? std::string() : it->second; };
    std::string head = dept + ";" + rev + ";" + mode + ";" + s.name + ";" + P("STAGE") + ";" + P("ZONE") + ";" + P("UNIT") + ";";
    for (auto &m : s.members) o << head << "PA;" << m.name << ";" << m.section << ";" << m.material << ";" << F(Len(m.b - m.a)) << ";mm\n";
    std::map<std::string, int> anc; for (auto &a : s.anc) anc[a.code + ";" + a.material]++;
    for (auto &kv : anc) { size_t q = kv.first.find(';'); o << head << "AN;" << kv.first.substr(0, q) << ";" << kv.first.substr(0, q) << ";" << kv.first.substr(q + 1) << ";" << kv.second << ";ea\n"; }
    std::map<std::string, int> pads; for (auto &p : s.pads) pads[p.spec]++;
    for (auto &kv : pads) o << head << "AR;" << kv.first << ";" << kv.first << ";SS400;" << kv.second << ";ea\n";
  }
  return o.str();
}

std::string Report(const std::vector<Support> &sups) { std::string r; for (auto &s : sups) r += Summary(s); return r; }

} // namespace HWOSUT
