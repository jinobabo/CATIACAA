// HWOSmdFollow.cpp (OUT-224 v01) — "배관이 움직이면 Support가 같이 따라간다"
//
// Relate record per run (written by Design): segment index + parameter of the frame-plane cut, lateral position,
// size / spec / system and a geometry signature of the run at the last sync.
// Follow():
//   1. lost runs   : run deleted or no longer crossing the frame → ancillary + holes removed (RUN_LOST); all lost → ORPHAN (unchanged)
//   2. new anchor  : same segment / parameter on the primary run (Cp1, else the first remaining one) → the support keeps its
//                    station on the pipe when the pipe is moved, lifted, rotated or rerouted
//   3. re-design   : the stored Create request at the new anchor (same main type, options, widths, foot level = structure,
//                    which does not move) → span / legs re-cut, ancillaries re-typed when N/D / spec changed (OUT-223 rule)
//   4. rule miss   : rigid fall-back — translate + rotate about the anchor, legs re-cut to the foot level, flagged RIGID_RULE_WARN
// The support name, production information, colour, Pvol and special-support links are kept.
#include "HWOSmdModel.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace HWOSMD {

static std::string F(double v) { char b[32]; snprintf(b, sizeof b, "%.1f", v); return b; }
static const Run *Find(const std::vector<Run> &runs, const std::string &id) { for (auto &r : runs) if (r.id == id) return &r; return nullptr; }

bool NeedsFollow(const Support &s, const std::vector<Run> &runs)
{
  for (auto &rl : s.rel) { const Run *r = Find(runs, rl.runId); if (!r || RunSignature(*r) != rl.sig) return true; }
  return false;
}

static V3 Anchor(const Run &r, const Relate &rl, const V3 &oldO, bool &exact)
{
  exact = false;
  if (rl.nn == (int)r.pts.size() && rl.seg >= 0 && rl.seg + 1 < (int)r.pts.size()) { exact = true; return r.pts[rl.seg] + (r.pts[rl.seg + 1] - r.pts[rl.seg]) * rl.t; }
  // node count changed below the segment: nearest point to the old anchor
  double best = 1e300; V3 q = oldO;
  for (size_t i = 0; i + 1 < r.pts.size(); ++i) {
    V3 a = r.pts[i], d = r.pts[i + 1] - a; double L2 = Dot(d, d); if (L2 < 1e-12) continue;
    double u = std::max(0.0, std::min(1.0, Dot(oldO - a, d) / L2)); V3 c = a + d * u;
    if (Len(c - oldO) < best) { best = Len(c - oldO); q = c; }
  }
  return q;
}

// rotation about Z through c by angle a, then translation d
static V3 Rig(const V3 &p, const V3 &c, double a, const V3 &d)
{
  double ca = std::cos(a), sa = std::sin(a); V3 r = p - c;
  return V3(c.x + ca * r.x - sa * r.y, c.y + sa * r.x + ca * r.y, p.z) + d;
}

Result Follow(const HWOSRL::RuleBook &book, const Support &old, const std::vector<Run> &runs, const Settings &stIn)
{
  Result R; Settings st = stIn; st.area = old.area;
  if (old.rel.empty()) { R.msgs.push_back("support " + old.name + " has no relate records"); R.sup = old; R.sup.status = ST_FAILED; return R; }
  // 1. lost runs
  std::vector<std::string> keep, lost;
  for (auto &rl : old.rel) (Find(runs, rl.runId) ? keep : lost).push_back(rl.runId);
  if (keep.empty()) { R.sup = old; R.sup.status = ST_ORPHAN; R.msgs.push_back("all related runs of " + old.name + " were deleted — support kept, check / delete it (Utilities)"); R.ok = true; return R; }
  // primary = first kept run in the original order (Cp1 when it still exists)
  const Relate *prim = nullptr; for (auto &rl : old.rel) if (rl.runId == keep[0]) prim = &rl;
  const Run &pr = *Find(runs, prim->runId);
  bool exact = false;
  // old anchor of this primary = the old frame origin shifted by its lateral position (w) and height (dz)
  V3 oldA = old.frame.o + old.frame.w * prim->w; oldA.z = old.spanTop + prim->dz;
  V3 newA = Anchor(pr, *prim, oldA, exact);
  if (!exact) R.msgs.push_back(old.name + ": " + prim->runId + " was rerouted (node count changed) — anchor = nearest point to the old station");

  // 2./3. re-design with the stored request
  Request rq = old.req;
  rq.runIds = keep; rq.pick = newA; rq.offset = V3(); rq.creationByVolume = false;
  if (old.wStart > 0 && rq.widthStart < 0 && prim->runId != old.req.runIds[0]) rq.widthStart = old.wStart;   // keep span sizes when Cp1 was lost
  st.index = 1; st.append = false;
  Result D = Design(book, runs, rq, st, {});
  if (D.ok) {
    Support s = D.sup;
    s.name = old.name; s.prod = old.prod; s.color = old.color; s.pvol = old.pvol; s.include = old.include; s.master = old.master; s.edits = old.edits;
    s.req.runIds = old.req.runIds; s.req.pick = newA;                                 // keep the original pick list for the next follow
    // rename members to the kept name
    for (auto &m : s.members) { size_t u = m.name.rfind('_'); if (u != std::string::npos) m.name = old.name + m.name.substr(u); }
    for (auto &p : s.pads) { size_t u = p.forMember.rfind('_'); if (u != std::string::npos) p.forMember = old.name + p.forMember.substr(u); }
    ApplyEdits(s);                                                                    // OUT-225 manual edits survive the follow
    for (auto &n : s.editNotes) R.msgs.push_back(old.name + ": " + n);
    // classify
    bool retyped = false, resized = false, moved = false;
    for (auto &a : s.anc) { bool same = false; for (auto &o : old.anc) if (o.runId == a.runId && o.code == a.code) same = true; if (!same) retyped = true; }
    if (s.subtype != old.subtype) retyped = true;
    if (!old.members.empty() && !s.members.empty()) {
      if (s.members.size() != old.members.size() || s.members[0].section != old.members[0].section) retyped = true;
      else for (size_t i = 0; i < s.members.size(); ++i) {
        double l0 = Len(old.members[i].b - old.members[i].a), l1 = Len(s.members[i].b - s.members[i].a);
        if (std::fabs(l0 - l1) > 0.5) resized = true;
        if (Len(old.members[i].a - s.members[i].a) > 0.5) moved = true;
      }
    }
    s.status = !lost.empty() ? ST_RUN_LOST : retyped ? ST_RETYPED : resized ? ST_RESIZED : moved ? ST_FOLLOWED : ST_UPTODATE;
    double mv = Len(newA - oldA);
    R.msgs.push_back(old.name + ": " + StatusName(s.status) + " (anchor moved " + F(mv) + " mm, height " + F(old.height) + " → " + F(s.height) + ")");
    for (auto &l : lost) R.msgs.push_back(old.name + ": run " + l + " lost — its ancillary and holes were removed");
    for (auto &n : D.sup.notes) if (n.compare(0, 5, "rule:") != 0) R.msgs.push_back(old.name + ": " + n);
    R.sup = s; R.ok = true; return R;
  }

  // 4. rigid fall-back
  Support s = old;
  V3 tOld = old.frame.n, tNew = old.frame.n;
  if (prim->nn == (int)pr.pts.size() && prim->seg + 1 < (int)pr.pts.size()) { V3 T = pr.pts[prim->seg + 1] - pr.pts[prim->seg]; tNew = Unit(V3(T.x, T.y, 0)); if (Dot(tNew, tOld) < 0) tNew = tNew * -1; }
  double ang = std::atan2(tOld.x * tNew.y - tOld.y * tNew.x, Dot(tOld, tNew));
  if (!old.req.orthogonalToPipe) ang = 0;   // frame was on a ship axis: keep it
  V3 d = newA - oldA;
  double dzSpan = d.z;
  for (auto &m : s.members) {
    m.a = Rig(m.a, oldA, ang, V3(d.x, d.y, 0)); m.b = Rig(m.b, oldA, ang, V3(d.x, d.y, 0));
    if (m.role == ROLE_SPAN || m.role == ROLE_BRACE) { m.a.z += dzSpan; if (m.role == ROLE_SPAN) m.b.z += dzSpan; }
    if (m.role == ROLE_LEG) m.a.z += dzSpan;                         // top (DOWN) or bottom (UP) follows the span, the foot stays
  }
  for (auto &a : s.anc) { a.at = Rig(a.at, oldA, ang, V3(d.x, d.y, 0)); a.at.z += dzSpan; }
  for (auto &p : s.pads) p.at = Rig(p.at, oldA, ang, V3(d.x, d.y, 0));
  s.anc.erase(std::remove_if(s.anc.begin(), s.anc.end(), [&](const AncPlace &a) { return std::find(lost.begin(), lost.end(), a.runId) != lost.end(); }), s.anc.end());
  if (!s.members.empty()) { auto &h = s.members[0].holes; h.erase(std::remove_if(h.begin(), h.end(), [&](const Hole &x) { for (auto &l : lost) if (x.forAnc.find("@" + l) != std::string::npos) return true; return false; }), h.end()); }
  s.frame.o = Rig(old.frame.o, oldA, ang, V3(d.x, d.y, 0)); s.frame.o.z += dzSpan;
  s.frame.n = Unit(Rig(old.frame.o + old.frame.n, oldA, ang, V3()) - Rig(old.frame.o, oldA, ang, V3()));
  s.frame.w = Unit(Cross(s.frame.up, s.frame.n));
  s.spanTop += dzSpan; s.height += (old.req.ancDir == DIR_UP ? -dzSpan : dzSpan);
  // refresh relate signatures so the actor does not loop; keep the rule warning on the support
  for (auto &rl : s.rel) { const Run *r = Find(runs, rl.runId); if (r) rl.sig = RunSignature(*r); }
  s.rel.erase(std::remove_if(s.rel.begin(), s.rel.end(), [&](const Relate &x) { return !Find(runs, x.runId); }), s.rel.end());
  s.status = ST_RIGID_RULE_WARN;
  s.notes.clear();
  for (auto &m : D.msgs) { s.notes.push_back(m); R.msgs.push_back(old.name + ": " + m); }
  R.msgs.push_back(old.name + ": moved rigidly (" + F(Len(d)) + " mm, " + F(ang * 180 / 3.14159265358979) + " deg) — the new position misses the area rule, check it");
  R.sup = s; R.ok = true;
  return R;
}

} // namespace HWOSMD
