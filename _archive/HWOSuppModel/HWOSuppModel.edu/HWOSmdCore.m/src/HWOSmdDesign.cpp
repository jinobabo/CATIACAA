// HWOSmdDesign.cpp (OUT-224 v01) — support design from runs + OUT-223 rule book. See HWOSmdModel.h.
//
// Geometry (Derived from the HWO screens p15-p20 · values marked [A] are demo assumptions to agree with HWO):
//   frame plane : through the cut of Cp1 at the pick (+ FR/LH/LV offset), normal = pipe direction in plan
//                 (Orthogonal to Pipe) or the nearest ship axis (unchecked = "경 방향 수직", p18)
//   w           : horizontal span direction = Z × n ;  legs stay vertical even on a sloped pipe
//   span top    : lowest run bottom (pipe: OD/2 + insulation, tray: H/2) + Adjust Support Height
//   legs        : at outer run centre ∓ Width-Start / Width-End (default OD/2 + insulation + pipe clear + leg width/2)
//   height      : span top → deck (legs down) or ceiling → span top (legs up) = "Height-S/E" used for the rule (p15)
//   main types  : A portal(deck) · B U-frame(ceiling) · D Γ cantilever(deck) · E L cantilever(ceiling) · G T(deck) ·
//                 H post ⊥(deck, base pad) · J wall bracket · K Γ + brace · L single hanger(ceiling) · M B + header ·
//                 N sleeper on deck · O ancillary only                                                        [A]
#include "HWOSmdModel.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>

namespace HWOSMD {

static const double kPi = 3.14159265358979323846;
double Dot(const V3 &a, const V3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(const V3 &a, const V3 &b) { return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
double Len(const V3 &a) { return std::sqrt(Dot(a, a)); }
V3 Unit(const V3 &a) { double l = Len(a); return l < 1e-12 ? V3() : a * (1.0 / l); }

const char *StatusName(Status s)
{
  static const char *n[] = { "NEW", "UPTODATE", "FOLLOWED", "RESIZED", "RETYPED", "RIGID_RULE_WARN", "RUN_LOST", "ORPHAN", "FAILED" };
  return n[(int)s];
}

static std::string F(double v) { char b[32]; snprintf(b, sizeof b, "%.1f", v); return b; }
static const Run *FindRun(const std::vector<Run> &runs, const std::string &id) { for (auto &r : runs) if (r.id == id) return &r; return nullptr; }

std::string RunSignature(const Run &r)
{
  std::ostringstream o; o << (int)r.kind << ';' << F(r.od) << ';' << F(r.h) << ';' << F(r.insul) << ';' << r.nd << ';' << r.spec << ';' << r.system;
  for (auto &p : r.pts) o << ';' << F(p.x) << ',' << F(p.y) << ',' << F(p.z);
  return o.str();
}

// closest point of a polyline to p
static bool Closest(const Run &r, const V3 &p, int &seg, double &t, V3 &q)
{
  double best = 1e300; bool ok = false;
  for (size_t i = 0; i + 1 < r.pts.size(); ++i) {
    V3 a = r.pts[i], d = r.pts[i + 1] - a; double L2 = Dot(d, d); if (L2 < 1e-12) continue;
    double u = std::max(0.0, std::min(1.0, Dot(p - a, d) / L2)); V3 c = a + d * u; double e = Len(p - c);
    if (e < best) { best = e; seg = (int)i; t = u; q = c; ok = true; }
  }
  return ok;
}
// cut of a polyline with the plane (o, n) closest to o
static bool Cut(const Run &r, const V3 &o, const V3 &n, int &seg, double &t, V3 &q)
{
  double best = 1e300; bool ok = false;
  for (size_t i = 0; i + 1 < r.pts.size(); ++i) {
    double d0 = Dot(r.pts[i] - o, n), d1 = Dot(r.pts[i + 1] - o, n);
    if ((d0 > 1e-9 && d1 > 1e-9) || (d0 < -1e-9 && d1 < -1e-9)) continue;
    double u = std::fabs(d0 - d1) < 1e-12 ? 0.0 : d0 / (d0 - d1);
    V3 c = r.pts[i] + (r.pts[i + 1] - r.pts[i]) * u; double e = Len(c - o);
    if (e < best) { best = e; seg = (int)i; t = u; q = c; ok = true; }
  }
  return ok;
}
static V3 Tangent(const Run &r, int seg) { return Unit(r.pts[seg + 1] - r.pts[seg]); }

static double HalfSize(const Run &r) { return r.kind == HWOSRL::RUN_PIPE ? r.od / 2 + r.insul : r.od / 2; }   // lateral half size (tray: W/2)
static double Bottom(const Run &r, double zc) { return r.kind == HWOSRL::RUN_PIPE ? zc - r.od / 2 - r.insul : zc - r.h / 2; }

static Frame MakeFrame(const V3 &o, const V3 &T, bool orthogonal)
{
  Frame f; f.o = o; f.up = V3(0, 0, 1);
  V3 th = Unit(V3(T.x, T.y, 0));
  if (!orthogonal) th = std::fabs(th.x) >= std::fabs(th.y) ? V3(th.x >= 0 ? 1 : -1, 0, 0) : V3(0, th.y >= 0 ? 1 : -1, 0);
  f.n = th; f.w = Unit(Cross(f.up, f.n));
  return f;
}

std::string NextName(const Settings &st, const std::vector<std::string> &existing)
{
  std::string pre = st.zone + "-" + st.code + "-";
  std::set<int> used;
  for (auto &n : existing) if (n.compare(0, pre.size(), pre) == 0) used.insert(atoi(n.c_str() + pre.size()));
  int k = st.index;
  if (st.append && !used.empty()) k = std::max(st.index, *used.rbegin() + 1);
  while (used.count(k) && k <= st.indexMax) ++k;
  char b[16]; snprintf(b, sizeof b, "%03d", k);
  return k > st.indexMax ? std::string() : pre + b;
}

struct Cutted { const Run *r; int seg; double t; V3 c; double w; };

static bool CutRuns(const std::vector<Run> &runs, const std::vector<std::string> &ids, const Frame &f, std::vector<Cutted> &out, std::vector<std::string> &msgs)
{
  out.clear(); bool ok = true;
  for (auto &id : ids) {
    const Run *r = FindRun(runs, id);
    if (!r || r->pts.size() < 2) { msgs.push_back("run " + id + " not found"); ok = false; continue; }
    Cutted c; c.r = r;
    if (!Cut(*r, f.o, f.n, c.seg, c.t, c.c)) { msgs.push_back("run " + id + " does not cross the support plane"); ok = false; continue; }
    if (std::fabs(Dot(Tangent(*r, c.seg), f.up)) > 0.9) { msgs.push_back("run " + id + " is vertical at the support (v01: horizontal / sloped runs only)"); ok = false; continue; }
    c.w = Dot(c.c - f.o, f.w);
    out.push_back(c);
  }
  return ok;
}

std::vector<std::string> VolumeRuns(const std::vector<Run> &runs, const Request &rq, const Settings &st)
{
  std::vector<std::string> ids;
  if (rq.runIds.size() < 2) return rq.runIds;
  const Run *p = FindRun(runs, rq.runIds[0]); if (!p) return rq.runIds;
  int seg; double t; V3 q;
  if (!Closest(*p, rq.pick + rq.offset, seg, t, q)) return rq.runIds;
  Frame f = MakeFrame(q, Tangent(*p, seg), rq.orthogonalToPipe);
  std::vector<std::string> two = { rq.runIds[0], rq.runIds[1] }; std::vector<Cutted> c2; std::vector<std::string> m;
  if (!CutRuns(runs, two, f, c2, m) || c2.size() < 2) return rq.runIds;
  double w0 = std::min(c2[0].w, c2[1].w), w1 = std::max(c2[0].w, c2[1].w), z0 = c2[0].c.z;
  std::vector<std::pair<double, std::string>> v;
  for (auto &r : runs) {
    if (r.kind != p->kind) continue;
    Cutted c; c.r = &r;
    if (!Cut(r, f.o, f.n, c.seg, c.t, c.c)) continue;
    double w = Dot(c.c - f.o, f.w);
    if (w < w0 - 1 || w > w1 + 1 || std::fabs(c.c.z - z0) > st.maxBand) continue;     // "양 끝 Pipe 사이 공간에 위치한 Pipe" (p18)
    v.push_back({ w, r.id });
  }
  std::sort(v.begin(), v.end());
  for (auto &x : v) ids.push_back(x.second);
  // keep Cp1 first (primary of the relate)
  auto it = std::find(ids.begin(), ids.end(), rq.runIds[0]); if (it != ids.end()) { ids.erase(it); ids.insert(ids.begin(), rq.runIds[0]); }
  return ids;
}

static std::string AncName(const HWOSRL::Decision &d)
{
  // p2 naming: Ancillary Group - Standard - Ancillary Type - Material - Sliding Pad (- 용도)   ; Standard 'J' (JIS) [A]
  std::string n = d.anc.group + "-J-" + d.anc.type + "-" + d.anc.material;
  if (!d.slidingPad.empty()) n += "-" + d.slidingPad;
  return n;
}
static double HoleOffset(const AncPlace &a, const Run &r)
{
  // distance from the run centre to each hole along the span                                        [A] agree with the ancillary catalogue
  double half = r.kind == HWOSRL::RUN_PIPE ? r.od / 2 : r.od / 2;
  if (a.group == "UBLT") return half + a.rod / 2;
  if (a.group == "STRP") return half + a.rod / 2 + 5;
  if (a.group == "PLCP" || a.group == "STFF") return half + a.rod / 2 + 10;
  if (a.group == "TRCL") return half + a.rod / 2 + 10;
  return 0;
}

Result Design(const HWOSRL::RuleBook &book, const std::vector<Run> &runs, const Request &rqIn, const Settings &st, const std::vector<std::string> &existing)
{
  Result R; Support &S = R.sup; Request rq = rqIn;
  if (rq.runIds.empty()) { R.msgs.push_back("pick at least one pipe / tray (Cp1)"); return R; }
  if (rq.creationByVolume) rq.runIds = VolumeRuns(runs, rq, st);
  const Run *p = FindRun(runs, rq.runIds[0]);
  if (!p || p->pts.size() < 2) { R.msgs.push_back("Cp1 run " + rq.runIds[0] + " not found"); return R; }
  for (auto &id : rq.runIds) { const Run *r = FindRun(runs, id); if (r && r->kind != p->kind) { R.msgs.push_back("mixed pipe and tray in one support is not allowed (v01)"); return R; } }
  int seg; double t; V3 q;
  Closest(*p, rq.pick + rq.offset, seg, t, q);
  V3 T = Tangent(*p, seg);
  if (std::fabs(Dot(T, V3(0, 0, 1))) > 0.9) { R.msgs.push_back("Cp1 is vertical at the pick: v01 supports horizontal / sloped runs only (use a wall bracket manually)"); return R; }
  Frame f = MakeFrame(q, T, rq.orthogonalToPipe);
  std::vector<Cutted> cuts;
  if (!CutRuns(runs, rq.runIds, f, cuts, R.msgs)) return R;
  f.o = cuts[0].c;   // origin = cut of Cp1 (anchor of the relate)
  for (auto &c : cuts) c.w = Dot(c.c - f.o, f.w);
  std::sort(cuts.begin() + 1, cuts.end(), [](const Cutted &a, const Cutted &b) { return a.w < b.w; });

  // ---- vertical placement ----
  const std::string &mt = rq.mainType;
  bool up = mt == "B" || mt == "E" || mt == "L" || mt == "M";
  bool side = mt == "J";
  bool sleeper = mt == "N", ancOnly = mt == "O";
  if (up) rq.ancDir = DIR_UP; else if (side) rq.ancDir = DIR_SIDE; else rq.ancDir = DIR_DOWN;
  double minBottom = 1e300;
  for (auto &c : cuts) minBottom = std::min(minBottom, Bottom(*c.r, c.c.z));
  double spanTop = minBottom + rq.adjustHeight;
  for (auto &c : cuts) { double gap = Bottom(*c.r, c.c.z) - spanTop; if (gap > st.tolerance) S.notes.push_back("run " + c.r->id + " is " + F(gap) + " mm above the span (shoe / sub frame needed)"); }
  if (rq.adjustHeight > 1e-6) { R.msgs.push_back("Adjust Support Height > 0 puts the span into the lowest run"); return R; }

  double height = 0;
  if (side) height = 0;   // set after the span length is known
  else if (up) height = rq.footLevel - spanTop;
  else height = spanTop - rq.footLevel;
  if (!side && !ancOnly && height < -1e-6) { R.msgs.push_back(std::string(up ? "ceiling" : "deck") + " level is on the wrong side of the span (height " + F(height) + ")"); return R; }

  // ---- rule check for every run (p16: rule miss → warning, NO modeling) ----
  double wMinC = 1e300, wMaxC = -1e300, halfMin = 0, halfMax = 0;
  for (auto &c : cuts) { if (c.w < wMinC) { wMinC = c.w; halfMin = HalfSize(*c.r); } if (c.w > wMaxC) { wMaxC = c.w; halfMax = HalfSize(*c.r); } }
  std::vector<HWOSRL::Decision> dec; int gov = 0; double govKey = -1;
  // J: height for the rule = span length (wall to free end)                                         [A]
  double ruleH = side ? std::fabs(wMaxC + halfMax + st.pipeClear - rq.footLevel) : height;
  for (size_t i = 0; i < cuts.size(); ++i) {
    const Run &r = *cuts[i].r;
    HWOSRL::Query qy; qy.area = st.area; qy.spec = r.spec; qy.system = r.system; qy.mainType = mt; qy.kind = r.kind; qy.nd = r.nd; qy.width = r.od; qy.height = ruleH;
    HWOSRL::Decision d = HWOSRL::Resolve(book, qy);
    auto ov = rq.ancOverride.find(r.id);
    if (ov != rq.ancOverride.end()) {                                                                // Ancillary Manager "User Selection" (Rule과 무관하게 연결)
      const HWOSRL::Ancillary *ua = HWOSRL::FindAnc(book, ov->second);
      if (!ua) R.msgs.push_back("user ancillary " + ov->second + " for " + r.id + " is not in the catalogue");
      else if (d.ok) d.anc = *ua;          // the frame size still comes from the rule (a rule miss stays a miss)
    }
    if (!d.ok) for (auto &w : d.why) R.msgs.push_back("RULE MISS " + r.id + ": " + w);
    double key = r.kind == HWOSRL::RUN_PIPE ? r.nd : r.od;
    if (key > govKey) { govKey = key; gov = (int)i; }
    dec.push_back(d);
  }
  if (!R.msgs.empty()) { R.msgs.push_back("support NOT modeled (Rule기반 Support 모델링 p16) — model it manually or extend the area rule"); return R; }
  const HWOSRL::Decision &G = dec[gov];
  HWOSRL::ProfileSpec spanP = HWOSRL::ParseProfileName(G.span), legP = HWOSRL::ParseProfileName(G.leg.empty() ? G.span : G.leg);
  double spanH = spanP.h > 0 ? spanP.h : 50, legB = legP.b > 0 ? legP.b : 50;

  // ---- span extents and legs ----
  double ws = rq.widthStart >= 0 ? rq.widthStart : halfMin + st.pipeClear + legB / 2;
  double we = rq.widthEnd >= 0 ? rq.widthEnd : halfMax + st.pipeClear + legB / 2;
  double legS = wMinC - ws, legE = wMaxC + we;
  double s0 = legS - legB / 2, s1 = legE + legB / 2;              // span ends (span covers the legs)
  std::vector<double> legs; bool brace = false, header = false;
  bool freeStart = false, freeEnd = false;
  if (mt == "A" || mt == "B" || mt == "M") legs = { legS, legE };
  else if (mt == "D" || mt == "E" || mt == "K") {
    if (!rq.mirror) { legs = { legS }; s1 = wMaxC + halfMax + st.pipeClear; freeEnd = true; }
    else { legs = { legE }; s0 = wMinC - halfMin - st.pipeClear; freeStart = true; }               // OUT-225 Flip (Center)
    brace = mt == "K"; }
  else if (mt == "G" || mt == "H" || mt == "L") { double mid = (wMinC + wMaxC) / 2; legs = { mid }; s0 = wMinC - halfMin - st.pipeClear; s1 = wMaxC + halfMax + st.pipeClear; freeStart = freeEnd = true; }
  else if (side) { s0 = rq.footLevel; s1 = wMaxC + halfMax + st.pipeClear; if (s1 < s0) { std::swap(s0, s1); rq.mirror = true; } if (rq.mirror) freeStart = true; else freeEnd = true; brace = true; ruleH = s1 - s0; }
  else if (sleeper) { s0 = wMinC - halfMin - st.pipeClear; s1 = wMaxC + halfMax + st.pipeClear; spanTop = rq.footLevel + spanH;
    for (auto &c : cuts) { double gap = Bottom(*c.r, c.c.z) - spanTop; if (std::fabs(gap) > st.tolerance) S.notes.push_back("sleeper: run " + c.r->id + " bottom is " + F(gap) + " mm from the sleeper top"); } }
  header = mt == "M";
  if (sleeper) height = spanH;
  if (side) height = ruleH;

  // ---- members ----
  S.area = st.area; S.mainType = mt; S.subtype = rq.subtypeOverride.empty() ? G.subtype : rq.subtypeOverride;
  S.req = rq; S.frame = f; S.spanTop = spanTop; S.height = height; S.wStart = ws; S.wEnd = we; S.master = rq.master;
  std::vector<std::string> ex = existing;
  S.name = NextName(st, ex);
  if (S.name.empty()) { R.msgs.push_back("no free support number for " + st.zone + "-" + st.code); return R; }
  auto At = [&](double w, double z) { V3 p2 = f.o + f.w * w; p2.z = z; return p2; };
  double snip = spanH >= 60 ? 40 : 30;                                                             // [A] HWO drawing shows S40
  snip = std::max(snip, st.minSnipSize);
  std::string mat = G.material.empty() ? "SS400" : G.material;
  if (!ancOnly) {
    Member sp; sp.name = S.name + "_SPAN"; sp.role = ROLE_SPAN; sp.section = G.span; sp.material = mat;
    sp.a = At(s0, spanTop); sp.b = At(s1, spanTop);
    if (freeStart) sp.snipStart = snip;
    if (freeEnd) sp.snipEnd = snip;
    S.members.push_back(sp);
    int k = 1;
    for (double lw : legs) {
      Member lg; lg.name = S.name + "_LEG" + std::to_string(k++); lg.role = ROLE_LEG; lg.section = G.leg; lg.material = mat;
      if (up) { lg.a = At(lw, spanTop - spanH); lg.b = At(lw, rq.footLevel); }
      else { lg.a = At(lw, spanTop - spanH); lg.b = At(lw, rq.footLevel); }
      S.members.push_back(lg);
    }
    if (header && legs.size() == 2) {
      Member hd; hd.name = S.name + "_HEAD"; hd.role = ROLE_HEADER; hd.section = G.span; hd.material = mat;
      hd.a = At(s0, rq.footLevel); hd.b = At(s1, rq.footLevel);
      // header hangs from the ceiling: legs stop under it                                         [A]
      for (auto &m : S.members) if (m.role == ROLE_LEG) m.b.z = rq.footLevel - spanH;
      S.members.push_back(hd);
    }
    if (brace) {
      // p14: "A" from the free end (distance or proportion of L), bracing angle α to the leg / wall
      double L = s1 - s0, A = st.bracingProportion ? st.bracingOffset * L : st.bracingOffset;
      double wTop = freeEnd && !freeStart ? s1 - A : s0 + A;
      double wBase = side ? (rq.mirror ? s1 : s0) : legs[0];
      double run = std::fabs(wTop - wBase), drop = run * std::tan(st.bracingAngle * kPi / 180.0);
      double zTop = spanTop - spanH, zBot = up ? zTop + drop : zTop - drop;
      if (!side && !up && zBot < rq.footLevel) { S.notes.push_back("brace clamped at the deck (leg too short for α " + F(st.bracingAngle) + ")"); zBot = rq.footLevel; }
      Member br; br.name = S.name + "_BRACE1"; br.role = ROLE_BRACE; br.section = G.leg.empty() ? G.span : G.leg; br.material = mat;
      br.a = At(wTop, zTop); br.b = At(wBase, zBot); br.miterStart = br.miterEnd = true;
      S.members.push_back(br);
    }
  }
  // ---- ancillaries + holes in the span (p16) ----
  Member *span = ancOnly ? nullptr : &S.members[0];
  for (size_t i = 0; i < cuts.size(); ++i) {
    const Run &r = *cuts[i].r; const HWOSRL::Decision &d = dec[i];
    AncPlace a; a.runId = r.id; a.code = d.anc.code; a.group = d.anc.group; a.type = d.anc.type; a.material = d.anc.material; a.slidingPad = d.slidingPad;
    a.at = At(cuts[i].w, spanTop); a.rod = d.anc.rod; a.hole = d.anc.hole; a.od = r.od; a.nd = r.nd; a.name = AncName(d);
    a.user = rq.ancOverride.count(r.id) > 0; a.flip = rq.zigzag && (i % 2 == 1);
    S.anc.push_back(a);
    if (span && a.hole > 0) {
      double sc = cuts[i].w - s0, off = HoleOffset(a, r);
      for (double sgn : { -1.0, 1.0 }) {
        if (off <= 0 && sgn > 0) break;
        Hole h; h.s = sc + sgn * off; h.dia = a.hole; h.forAnc = a.code + "@" + r.id;
        if (h.s < st.minSnipOffset || h.s > (s1 - s0) - st.minSnipOffset) S.notes.push_back("hole for " + r.id + " at " + F(h.s) + " is closer than Min Snip Offset to the span end");
        span->holes.push_back(h);
      }
    }
    Relate rl; rl.runId = r.id; rl.kind = r.kind; rl.nn = (int)r.pts.size(); rl.seg = cuts[i].seg; rl.t = cuts[i].t; rl.w = cuts[i].w; rl.dz = cuts[i].c.z - spanTop;
    rl.od = r.od; rl.h = r.h; rl.nd = r.nd; rl.spec = r.spec; rl.system = r.system; rl.sig = RunSignature(r);
    S.rel.push_back(rl);
  }
  if (span) std::sort(span->holes.begin(), span->holes.end(), [](const Hole &a, const Hole &b) { return a.s < b.s; });
  // ---- pads ----
  if (rq.profilePad || mt == "H") for (auto &m : S.members) if (m.role == ROLE_LEG) { Pad pd; pd.at = m.b; pd.spec = G.pad.empty() ? "PAD" : G.pad; pd.forMember = m.name; S.pads.push_back(pd); }
  if (rq.flipFlange) S.notes.push_back("angle flange direction flipped");
  S.notes.push_back("rule: " + G.source + " " + G.anc.code + " / " + S.subtype + " / span " + G.span + " / leg " + G.leg + " / H≤" + F(G.bucketMaxH));
  S.status = ST_NEW;
  R.ok = true;
  return R;   // edits (OUT-225) are replayed by the caller that owns them (Follow / HWOSUT::Redesign)
}

} // namespace HWOSMD
