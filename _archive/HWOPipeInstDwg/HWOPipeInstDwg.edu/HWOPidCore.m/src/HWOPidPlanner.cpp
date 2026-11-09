// HWOPidPlanner.cpp (v01) — builds the installation drawing plan from model + rule. Standard C++11, no CAA.
// R1: view / label / symbol / position ruler · R2: area box + section + look direction, Line No + H/V installation dims · R3: auto dimension on P/S/E views
#include "HWOPidModel.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <set>
#include <cctype>
#include <map>

namespace HWOPID {

static const double PI = 3.14159265358979323846;
static V3 Add(const V3 &a, const V3 &b) { return V3(a.x + b.x, a.y + b.y, a.z + b.z); }
static V3 Sub(const V3 &a, const V3 &b) { return V3(a.x - b.x, a.y - b.y, a.z - b.z); }
static V3 Mul(const V3 &a, double k) { return V3(a.x * k, a.y * k, a.z * k); }
static double Dot(const V3 &a, const V3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 Cross(const V3 &a, const V3 &b) { return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static double Len(const V3 &a) { return std::sqrt(Dot(a, a)); }
static V3 Unit(const V3 &a) { double l = Len(a); return l > 1e-12 ? Mul(a, 1.0 / l) : V3(0, 0, 0); }
static double Axis(const V3 &p, char a) { return a == 'X' ? p.x : (a == 'Y' ? p.y : p.z); }
static V3 AxisVec(char a) { return a == 'X' ? V3(1, 0, 0) : (a == 'Y' ? V3(0, 1, 0) : V3(0, 0, 1)); }
static std::string Fmt(const char *f, double v) { char b[64]; snprintf(b, sizeof b, f, v); return b; }
static std::string Upper(std::string s) { for (auto &c : s) c = (char)toupper((unsigned char)c); return s; }

void MakeAxes(const ViewDef &d, V3 &U, V3 &V, V3 &N)
{
  N = Unit(Mul(d.look, -1.0));                       // toward the viewer
  V = Unit(Sub(d.up, Mul(N, Dot(d.up, N))));
  if (Len(V) < 0.5) V = Unit(Sub(V3(0, 0, 1), Mul(N, N.z)));  // up parallel to look: fall back to Z (or Y)
  if (Len(V) < 0.5) V = Unit(Sub(V3(0, 1, 0), Mul(N, N.y)));
  U = Cross(V, N);                                   // U x V = N
}
V2 Project(const PView &v, const V3 &p) { V3 d = Sub(p, v.o); return V2(Dot(d, v.U), Dot(d, v.V)); }
double Depth(const PView &v, const V3 &p) { return Dot(Sub(p, v.o), v.N); }
bool InBox(const ViewDef &d, const V3 &p, double t)
{
  return p.x >= d.boxMin.x - t && p.x <= d.boxMax.x + t && p.y >= d.boxMin.y - t && p.y <= d.boxMax.y + t && p.z >= d.boxMin.z - t && p.z <= d.boxMax.z + t;
}

// Liang–Barsky clip of segment a-b against the area box
static bool Clip(const ViewDef &d, const V3 &a, const V3 &b, V3 &ca, V3 &cb)
{
  double t0 = 0, t1 = 1; V3 dd = Sub(b, a);
  const double p[6] = { -dd.x, dd.x, -dd.y, dd.y, -dd.z, dd.z };
  const double q[6] = { a.x - d.boxMin.x, d.boxMax.x - a.x, a.y - d.boxMin.y, d.boxMax.y - a.y, a.z - d.boxMin.z, d.boxMax.z - a.z };
  for (int i = 0; i < 6; ++i) {
    if (std::fabs(p[i]) < 1e-12) { if (q[i] < 0) return false; continue; }
    double t = q[i] / p[i];
    if (p[i] < 0) { if (t > t1) return false; if (t > t0) t0 = t; }
    else { if (t < t0) return false; if (t < t1) t1 = t; }
  }
  ca = Add(a, Mul(dd, t0)); cb = Add(a, Mul(dd, t1));
  return t1 - t0 > 1e-9;
}

std::string LabelText(const Item &it, const LabelOpt &o)
{
  auto get = [&](const std::string &k) { auto f = it.attr.find(k); return f == it.attr.end() ? std::string() : f->second; };
  if (!o.spoolLabel || o.spoolFields.empty()) return get("LINE");
  std::string out;
  for (const std::string &f : o.spoolFields) {            // "SYSTEM+SYSNO" = glue without separator
    std::string part; size_t s = 0;
    while (s <= f.size()) {
      size_t e = f.find('+', s); std::string k = f.substr(s, e == std::string::npos ? std::string::npos : e - s);
      part += get(k);
      if (e == std::string::npos) break;
      s = e + 1;
    }
    if (part.empty()) continue;
    if (!out.empty()) out += o.fieldSep;
    out += part;
  }
  return out.empty() ? get("LINE") : out;
}

// ---------------- placement ----------------
struct Box2 { double u0, v0, u1, v1; };
static bool Overlap(const Box2 &a, const Box2 &b) { return a.u0 < b.u1 && b.u0 < a.u1 && a.v0 < b.v1 && b.v0 < a.v1; }
static bool SegHitsBox(const V2 &a, const V2 &b, const Box2 &r)
{
  double t0 = 0, t1 = 1, du = b.u - a.u, dv = b.v - a.v;
  const double p[4] = { -du, du, -dv, dv }, q[4] = { a.u - r.u0, r.u1 - a.u, a.v - r.v0, r.v1 - a.v };
  for (int i = 0; i < 4; ++i) {
    if (std::fabs(p[i]) < 1e-12) { if (q[i] < 0) return false; continue; }
    double t = q[i] / p[i];
    if (p[i] < 0) { if (t > t1) return false; if (t > t0) t0 = t; } else { if (t < t0) return false; if (t < t1) t1 = t; }
  }
  return true;
}
static Box2 TextBox(const V2 &c, double w, double h, double angDeg)   // AABB of a rotated rectangle centred at c
{
  double a = angDeg * PI / 180.0, cw = std::fabs(std::cos(a)), sw = std::fabs(std::sin(a));
  double hw = 0.5 * (w * cw + h * sw), hh = 0.5 * (w * sw + h * cw);
  Box2 b = { c.u - hw, c.v - hh, c.u + hw, c.v + hh };
  return b;
}
struct Placer {
  std::vector<Box2> boxes;
  std::vector<std::pair<V2, V2> > segs;    // visible pipe segments in this view
  bool Free(const Box2 &b, const V2 *own0 = nullptr, const V2 *own1 = nullptr) const {
    for (auto &x : boxes) if (Overlap(x, b)) return false;
    for (auto &s : segs) {
      if (own0 && own1 && s.first.u == own0->u && s.first.v == own0->v && s.second.u == own1->u && s.second.v == own1->v) continue;
      if (SegHitsBox(s.first, s.second, b)) return false;
    }
    return true;
  }
};
static void TextSize(const std::string &t, double hModel, double &w, double &h)
{
  size_t maxLen = 0, lines = 1, cur = 0;
  for (char c : t) { if (c == '\n') { ++lines; maxLen = std::max(maxLen, cur); cur = 0; } else if ((c & 0xC0) != 0x80) ++cur; }
  maxLen = std::max(maxLen, cur);
  w = 0.72 * hModel * (double)maxLen + 0.6 * hModel;      // [E] average glyph width 0.72 h + frame margin
  h = 1.5 * hModel * (double)lines;
}

// ---------------- build ----------------
Plan Build(const Model &m, const Grid &g0, const Rule &r)
{
  Plan P;
  Grid g = g0;                                         // model / SRS planes + planes listed in the rule
  for (auto &rp : r.grid.planes) {
    bool dup = false; for (auto &q : g.planes) if (q.axis == rp.axis && q.name == rp.name) dup = true;
    if (!dup) g.planes.push_back(rp);
  }
  const LabelOpt &L = r.label;
  std::set<std::string> sel(L.select.begin(), L.select.end());

  for (size_t vi = 0; vi < r.views.size(); ++vi)
  {
    const ViewDef &d = r.views[vi];
    PView pv; pv.def = d;
    MakeAxes(d, pv.U, pv.V, pv.N);
    pv.o = Mul(Add(d.boxMin, d.boxMax), 0.5);
    const double K = 1.0 / d.scale;                      // sheet mm -> model mm
    const double hT = L.textHeight * K;
    double dmin = 1e300, dmax = -1e300;
    pv.umin = pv.vmin = 1e300; pv.umax = pv.vmax = -1e300;
    for (int c = 0; c < 8; ++c) {
      V3 p((c & 1) ? d.boxMax.x : d.boxMin.x, (c & 2) ? d.boxMax.y : d.boxMin.y, (c & 4) ? d.boxMax.z : d.boxMin.z);
      V2 q = Project(pv, p); double z = Depth(pv, p);
      pv.umin = std::min(pv.umin, q.u); pv.umax = std::max(pv.umax, q.u); pv.vmin = std::min(pv.vmin, q.v); pv.vmax = std::max(pv.vmax, q.v);
      dmin = std::min(dmin, z); dmax = std::max(dmax, z);
    }

    // ---- selection + visible geometry
    struct VSeg { int item; V3 a, b, ca, cb; V2 pa, pb; };
    std::vector<VSeg> vsegs; std::vector<int> items;
    for (size_t ii = 0; ii < m.items.size(); ++ii) {
      const Item &it = m.items[ii];
      if (!L.selWindow && !sel.count(it.id)) continue;
      bool in = false;
      if (it.kind == K_PIPE) {
        for (size_t k = 0; k + 1 < it.pts.size(); ++k) {
          VSeg s; s.item = (int)ii; s.a = it.pts[k]; s.b = it.pts[k + 1];
          if (!Clip(d, s.a, s.b, s.ca, s.cb)) continue;
          s.pa = Project(pv, s.ca); s.pb = Project(pv, s.cb);
          vsegs.push_back(s); in = true;
        }
      } else in = InBox(d, it.pts[0]);
      if (in) { items.push_back((int)ii); pv.itemIds.push_back(it.id); }
    }
    P.views.push_back(pv);
    const std::string vn = d.name;

    Placer pl;
    for (auto &s : vsegs) pl.segs.push_back(std::make_pair(s.pa, s.pb));

    auto place = [&](PText t, const V2 &anchor, const V2 &nrm, const V2 &tan, const V2 *own0, const V2 *own1, bool needLeader) {
      TextSize(t.text, t.height * K, t.w, t.h);
      const double step = t.h * 0.5 + 1.0 * K;
      Box2 best = TextBox(anchor, t.w, t.h, t.angleDeg); V2 bestPos = anchor; bool ok = false;
      const double slides[3] = { 0.0, 0.6, -0.6 };
      for (int k = 1; k <= 5 && !ok; ++k)
        for (int sd = 0; sd < 2 && !ok; ++sd)
          for (int sl = 0; sl < 3 && !ok; ++sl) {
            double side = sd == 0 ? 1.0 : -1.0, off = k * step + L.offY * K;
            V2 c(anchor.u + nrm.u * side * off + tan.u * (slides[sl] * t.w + L.offX * K), anchor.v + nrm.v * side * off + tan.v * (slides[sl] * t.w + L.offX * K));
            Box2 b = TextBox(c, t.w, t.h, t.angleDeg);
            if (k == 1 && sd == 0 && sl == 0) { best = b; bestPos = c; }
            if (pl.Free(b, own0, own1)) { best = b; bestPos = c; ok = true; }
          }
      if (!ok) P.notes.push_back("view " + vn + ": " + t.kind + " '" + t.text + "' overlaps (placed at first position)");
      t.pos = bestPos;
      if (needLeader) { t.leader = true; t.leaderTo = anchor; }
      pl.boxes.push_back(best);
      P.texts.push_back(t);
      return bestPos;
    };
    auto deckBelow = [&](double z, std::string &name) {
      double best = -1e300; name.clear();
      for (auto &p : g.planes) if (p.axis == 'Z' && p.pos <= z + 1e-6 && p.pos > best) { best = p.pos; name = p.name; }
      if (name.empty()) { best = L.deckHgt; name = "DECK"; }
      return best;
    };

    // ---- labels / marks per pipe
    for (int ii : items) {
      const Item &it = m.items[ii];
      if (it.kind != K_PIPE) continue;
      int bestSeg = -1, cutIdx = -1; double bestLen = 0;
      for (size_t s = 0; s < vsegs.size(); ++s) {
        if (vsegs[s].item != ii) continue;
        V3 dir = Unit(Sub(vsegs[s].b, vsegs[s].a));
        double plen = std::hypot(vsegs[s].pb.u - vsegs[s].pa.u, vsegs[s].pb.v - vsegs[s].pa.v);
        if (std::fabs(Dot(dir, pv.N)) < 0.9 && plen > bestLen) { bestLen = plen; bestSeg = (int)s; }

        // segment along the view direction: plan → PIPE UP / DOWN section mark (R1 "PIPE UP SYMBOL");
        //                                   section / elevation → pipe cut (circle + centre cross), labelled below if needed
        if (std::fabs(Dot(dir, pv.N)) >= std::cos(15.0 * PI / 180.0)) {
          V2 c = vsegs[s].pa; double rr = std::max(it.od > 0 ? it.od * 0.5 : 0.0, (d.type == 'P' ? 1.2 : 0.6) * hT);
          if (d.type != 'P') {
            PCircle ci; ci.view = vn; ci.kind = "CUT"; ci.c = c; ci.r = rr; P.circles.push_back(ci);
            PLine l1; l1.view = vn; l1.kind = "CUT"; l1.a = V2(c.u - rr * 1.3, c.v); l1.b = V2(c.u + rr * 1.3, c.v); P.lines.push_back(l1);
            PLine l2 = l1; l2.a = V2(c.u, c.v - rr * 1.3); l2.b = V2(c.u, c.v + rr * 1.3); P.lines.push_back(l2);
            Box2 cb = { c.u - rr, c.v - rr, c.u + rr, c.v + rr }; pl.boxes.push_back(cb);
            if (cutIdx < 0) { cutIdx = (int)s; }
            continue;
          }
          if (!L.sectionMark) continue;
          double da = Depth(pv, vsegs[s].a), db = Depth(pv, vsegs[s].b), tol = 1.0;
          std::string mk = std::max(da, db) > dmax + tol ? "UP" : (std::min(da, db) < dmin - tol ? "DN" : "");
          if (mk.empty()) { P.notes.push_back("view " + vn + ": " + it.id + " vertical segment inside the area (no UP/DN mark)"); continue; }
          PCircle ci; ci.view = vn; ci.kind = mk; ci.c = c; ci.r = rr; P.circles.push_back(ci);
          PLine l1; l1.view = vn; l1.kind = mk; l1.a = V2(c.u - rr * 0.7071, c.v - rr * 0.7071); l1.b = V2(c.u + rr * 0.7071, c.v + rr * 0.7071); P.lines.push_back(l1);
          if (mk == "UP") { PLine l2 = l1; l2.a = V2(c.u - rr * 0.7071, c.v + rr * 0.7071); l2.b = V2(c.u + rr * 0.7071, c.v - rr * 0.7071); P.lines.push_back(l2); }
          Box2 cb = { c.u - rr, c.v - rr, c.u + rr, c.v + rr }; pl.boxes.push_back(cb);
          PText t; t.view = vn; t.kind = mk; t.text = mk; t.itemId = it.id; t.height = L.textHeight * 0.8;
          place(t, c, V2(0.7071, 0.7071), V2(1, 0), nullptr, nullptr, false);
        }
      }
      if (bestSeg < 0 && cutIdx >= 0) {                  // pipe only cut by the view: label beside the cut with a leader
        PText t; t.view = vn; t.kind = "LABEL"; t.text = LabelText(it, L); t.itemId = it.id; t.height = L.textHeight;
        if (t.text.empty()) t.text = it.id;
        t.frame = L.boxRect ? 1 : 0; t.underline = L.underLine;
        place(t, vsegs[cutIdx].pa, V2(0, -1), V2(1, 0), nullptr, nullptr, true);
        continue;
      }
      if (bestSeg < 0) continue;
      const VSeg &s = vsegs[bestSeg];
      V2 mid((s.pa.u + s.pb.u) * 0.5, (s.pa.v + s.pb.v) * 0.5);
      double du = s.pb.u - s.pa.u, dv = s.pb.v - s.pa.v, pl2 = std::hypot(du, dv);
      V2 tan(du / pl2, dv / pl2), nrm(-dv / pl2, du / pl2);
      double ang = std::atan2(dv, du) * 180.0 / PI;
      if (ang > 90.0) ang -= 180.0;
      if (ang <= -90.0) ang += 180.0;

      std::string txt = LabelText(it, L);
      if (txt.empty()) { P.notes.push_back("view " + vn + ": " + it.id + " has no label attributes"); txt = it.id; }
      if (L.deckHeight == 'C' || L.deckHeight == 'T') {
        V3 mp = Mul(Add(s.ca, s.cb), 0.5); std::string dn; double dz = deckBelow(mp.z, dn);
        double val = L.deckHeight == 'C' ? mp.z - dz : mp.z - dz - 0.5 * it.od;
        txt += std::string("\n") + (L.deckHeight == 'C' ? "H:" : "BOP:") + Fmt("%.0f", val);
      }
      PText t; t.view = vn; t.kind = "LABEL"; t.text = txt; t.itemId = it.id; t.height = L.textHeight;
      t.angleDeg = L.direction == 'H' ? 0.0 : (L.direction == 'V' ? 90.0 : ang);
      t.frame = L.boxRect ? 1 : 0; t.underline = L.underLine;
      V2 lp = place(t, mid, nrm, tan, &s.pa, &s.pb, L.leaderLine);

      if (L.insulationMark) {
        auto f = it.attr.find("INSUL"); std::string iv = f == it.attr.end() ? "" : Upper(f->second);
        if (!iv.empty() && iv != "N" && iv != "NO" && iv != "0" && iv != "-") {
          PText ti; ti.view = vn; ti.kind = "INSUL"; ti.text = "INS " + f->second; ti.itemId = it.id; ti.height = L.textHeight * 0.8; ti.frame = 4; ti.angleDeg = t.angleDeg;
          place(ti, lp, nrm, tan, &s.pa, &s.pb, false);
        }
      }
      if (L.slopMark) {
        for (size_t k = 0; k < vsegs.size(); ++k) {
          if (vsegs[k].item != ii) continue;
          V3 dd = Sub(vsegs[k].b, vsegs[k].a); double l = Len(dd); if (l < 1e-6) continue;
          double sdeg = std::asin(std::min(1.0, std::fabs(dd.z) / l)) * 180.0 / PI;
          double dn = 0; auto f = it.attr.find("SIZE"); if (f != it.attr.end()) dn = atof(f->second.c_str()); if (dn <= 0) dn = it.od;
          if (sdeg < L.slopChkDeg || sdeg >= 45.0 || dn < L.slopMinDN || dn > L.slopMaxDN) continue;
          if (std::fabs(Dot(Unit(dd), pv.N)) >= 0.9) continue;
          int ratio = (int)std::floor(1.0 / std::tan(sdeg * PI / 180.0) + 0.5);
          V2 a = vsegs[k].pa, b = vsegs[k].pb; if (vsegs[k].a.z < vsegs[k].b.z) std::swap(a, b);   // a = high end → arrow to low end
          double lu = b.u - a.u, lv = b.v - a.v, ll = std::hypot(lu, lv); if (ll < 1e-6) continue;
          V2 tu(lu / ll, lv / ll), nn(-lv / ll, lu / ll), c((a.u + b.u) * 0.5, (a.v + b.v) * 0.5);
          double al = std::min(ll * 0.4, 10.0 * K), g2 = L.slopGap * K;
          V2 s0(c.u - nn.u * g2 - tu.u * al * 0.5, c.v - nn.v * g2 - tu.v * al * 0.5), s1(c.u - nn.u * g2 + tu.u * al * 0.5, c.v - nn.v * g2 + tu.v * al * 0.5);
          PLine ar; ar.view = vn; ar.kind = "SLOPE"; ar.a = s0; ar.b = s1; P.lines.push_back(ar);
          PLine h1 = ar; h1.a = s1; h1.b = V2(s1.u - tu.u * 1.5 * K + nn.u * 0.8 * K, s1.v - tu.v * 1.5 * K + nn.v * 0.8 * K); P.lines.push_back(h1);
          PLine h2 = ar; h2.a = s1; h2.b = V2(s1.u - tu.u * 1.5 * K - nn.u * 0.8 * K, s1.v - tu.v * 1.5 * K - nn.v * 0.8 * K); P.lines.push_back(h2);
          PText ts; ts.view = vn; ts.kind = "SLOPE"; ts.text = "SLOP 1/" + std::to_string(ratio); ts.itemId = it.id; ts.height = L.textHeight * 0.8;
          double sa = std::atan2(lv, lu) * 180.0 / PI; if (sa > 90) sa -= 180; if (sa <= -90) sa += 180; ts.angleDeg = sa;
          place(ts, V2(c.u - nn.u * g2, c.v - nn.v * g2), V2(-nn.u, -nn.v), tu, &vsegs[k].pa, &vsegs[k].pb, false);
        }
      }
    }

    // ---- parts / supports / equipment
    for (int ii : items) {
      const Item &it = m.items[ii];
      if (it.kind == K_PIPE) continue;
      auto get = [&](const char *k) { auto f = it.attr.find(k); return f == it.attr.end() ? std::string() : f->second; };
      V2 c = Project(pv, it.pts[0]);
      PText t; t.view = vn; t.itemId = it.id; t.height = L.textHeight;
      if (it.kind == K_SUPPORT) {
        if (!L.supportLabel) continue;
        t.kind = "SUPPORT"; t.text = get("TAG"); if (t.text.empty()) t.text = it.id; t.frame = 5;
      } else if (it.kind == K_PART && it.subType.find("VALV") != std::string::npos) {
        if (!L.valveNo) continue;
        std::string tag = get("TAG"); if (tag.empty()) { P.notes.push_back("view " + vn + ": valve " + it.id + " has no TAG"); continue; }
        if (!L.valvePostfix.empty() && (tag.size() < L.valvePostfix.size() || tag.compare(tag.size() - L.valvePostfix.size(), L.valvePostfix.size(), L.valvePostfix) != 0)) tag += L.valvePostfix;
        t.kind = "VALVE"; t.text = tag; t.frame = 3;
      } else if (it.kind == K_PART && (it.subType.find("GASK") != std::string::npos || it.subType.find("FLAN") != std::string::npos)) {
        if (!L.gasketType) continue;
        std::string gt = get("GASKET"); if (gt.empty()) continue;
        t.kind = "GASKET"; t.text = gt; t.height = L.textHeight * 0.8;
      } else if (it.kind == K_EQUIPMENT) {
        t.kind = "EQUIPMENT"; t.text = get("TAG"); if (t.text.empty()) continue; t.frame = 1;
      } else continue;
      place(t, c, V2(0.7071, 0.7071), V2(0.7071, -0.7071), nullptr, nullptr, L.leaderLine || it.kind == K_SUPPORT);
    }

    // ---- installation dimensions (SRS reference planes) + position ruler
    if (r.dim.enable) {
      const char axes[3] = { 'X', 'Y', 'Z' };
      int rowsH = 0, rowsV = 0;
      for (char a : axes) {
        V3 av = AxisVec(a);
        double cu = Dot(av, pv.U), cv = Dot(av, pv.V), cn = Dot(av, pv.N);
        if (std::fabs(cn) > 0.1) continue;                 // planes of this axis are not lines in this view
        char dir = std::fabs(cu) >= std::fabs(cv) ? 'H' : 'V';
        if ((dir == 'H' && !r.dim.horizontal) || (dir == 'V' && !r.dim.vertical)) continue;
        double sgn = dir == 'H' ? (cu >= 0 ? 1.0 : -1.0) : (cv >= 0 ? 1.0 : -1.0);
        std::vector<const RefPlane *> planes;
        for (auto &p : g.planes) if (p.axis == a) planes.push_back(&p);
        if (planes.empty()) { P.notes.push_back(std::string("view ") + vn + ": no reference planes on axis " + a + " (no " + (dir == 'H' ? "horizontal" : "vertical") + " dimensions)"); continue; }
        double lo = Axis(d.boxMin, a), hi = Axis(d.boxMax, a), oa = Axis(pv.o, a);

        struct KP { double c; V3 p; std::string id; };
        std::vector<KP> kps;
        for (auto &s : vsegs) {                            // real nodes only (not points created by clipping at the area boundary)
          bool cut = std::fabs(Dot(Unit(Sub(s.b, s.a)), pv.N)) >= std::cos(15.0 * PI / 180.0);   // pipe cut / riser: its projected point counts
          if (cut) { kps.push_back({ Axis(s.ca, a), s.ca, m.items[s.item].id }); continue; }
          if (Len(Sub(s.ca, s.a)) < 1e-3) kps.push_back({ Axis(s.ca, a), s.ca, m.items[s.item].id });
          if (Len(Sub(s.cb, s.b)) < 1e-3) kps.push_back({ Axis(s.cb, a), s.cb, m.items[s.item].id });
        }
        for (int ii : items) { const Item &it = m.items[ii]; if (it.kind == K_SUPPORT || it.kind == K_EQUIPMENT || (it.kind == K_PART && it.subType.find("VALV") != std::string::npos)) kps.push_back({ Axis(it.pts[0], a), it.pts[0], it.id }); }
        std::sort(kps.begin(), kps.end(), [](const KP &x, const KP &y) { return x.c < y.c; });
        std::vector<KP> keep;
        for (auto &k : kps) if (keep.empty() || k.c - keep.back().c >= r.dim.minGap) keep.push_back(k);

        int idx = 0;
        for (auto &k : keep) {
          const RefPlane *bp = nullptr; double bd = 1e300; bool bin = false;
          for (auto p : planes) {
            bool in = p->pos >= lo - 1e-6 && p->pos <= hi + 1e-6; double dd = std::fabs(k.c - p->pos);
            if ((in && !bin) || (in == bin && dd < bd)) { bp = p; bd = dd; bin = in; }
          }
          if (!bp) continue;
          if (std::fabs(k.c - bp->pos) < 1.0) continue;     // on the reference plane: no dimension needed
          PDim dm; dm.view = vn; dm.dir = dir; dm.value = k.c - bp->pos; dm.refName = bp->name; dm.itemId = k.id; dm.pt = Project(pv, k.p);
          double w = (bp->pos - oa) * sgn;
          if (dir == 'H') { dm.ref0 = V2(w, pv.vmin); dm.ref1 = V2(w, pv.vmax); dm.lineOffset = pv.vmin - r.dim.offset * K * (1 + (idx % 4)); }
          else { dm.ref0 = V2(pv.umin, w); dm.ref1 = V2(pv.umax, w); dm.lineOffset = pv.umin - r.dim.offset * K * (1 + (idx % 4)); }
          P.dims.push_back(dm); ++idx;
        }
        if (dir == 'H') rowsH = std::max(rowsH, std::min(idx, 4)); else rowsV = std::max(rowsV, std::min(idx, 4));

        // Position Ruler (FR ticks) along the axis that maps to the sheet
        if (r.dim.ruler && a == 'X') {
          double base = (dir == 'H' ? pv.vmin : pv.umin) - (r.dim.rulerGap + r.dim.offset * (1 + (dir == 'H' ? rowsH : rowsV))) * K;
          double tick = 1.5 * hT;
          PLine bl; bl.view = vn; bl.kind = "RULER";
          if (dir == 'H') { bl.a = V2(pv.umin, base); bl.b = V2(pv.umax, base); } else { bl.a = V2(base, pv.vmin); bl.b = V2(base, pv.vmax); }
          P.lines.push_back(bl);
          for (auto p : planes) {
            if (p->pos < lo - 1e-6 || p->pos > hi + 1e-6) continue;
            double w = (p->pos - oa) * sgn;
            PLine tk; tk.view = vn; tk.kind = "RULER";
            PText tt; tt.view = vn; tt.kind = "RULER"; tt.text = p->name; tt.height = L.textHeight; tt.itemId = "";
            if (dir == 'H') { tk.a = V2(w, base); tk.b = V2(w, base + tick); tt.pos = V2(w, base + tick + hT); tt.angleDeg = 0; }
            else { tk.a = V2(base, w); tk.b = V2(base + tick, w); tt.pos = V2(base + tick + hT, w); tt.angleDeg = 90; }
            TextSize(tt.text, tt.height * K, tt.w, tt.h);
            P.lines.push_back(tk); P.texts.push_back(tt);
          }
        }
      }
    }
  }
  return P;
}

std::string Summary(const Plan &p)
{
  std::string s;
  for (auto &v : p.views) {
    std::map<std::string, int> k;
    for (auto &t : p.texts) if (t.view == v.def.name) k["text " + t.kind]++;
    for (auto &c : p.circles) if (c.view == v.def.name) k["circle " + c.kind]++;
    for (auto &l : p.lines) if (l.view == v.def.name) k["line " + l.kind]++;
    for (auto &d : p.dims) if (d.view == v.def.name) k[std::string("dim ") + d.dir]++;
    char b[256]; snprintf(b, sizeof b, "VIEW %s  type %c  scale 1/%.0f  items %d  area u[%.0f,%.0f] v[%.0f,%.0f]\n", v.def.name.c_str(), v.def.type, 1.0 / v.def.scale, (int)v.itemIds.size(), v.umin, v.umax, v.vmin, v.vmax);
    s += b;
    for (auto &e : k) s += "  " + e.first + ": " + std::to_string(e.second) + "\n";
  }
  s += "NOTES " + std::to_string(p.notes.size()) + "\n";
  for (auto &n : p.notes) s += "  - " + n + "\n";
  return s;
}

std::string Csv(const Plan &p)
{
  std::string s = "type,view,kind,item,text,u,v,angle,frame,leader_u,leader_v,dir,value,ref\n";
  auto q = [](std::string t) { for (auto &c : t) if (c == '\n') c = '|'; std::string o = "\""; for (char c : t) { if (c == '"') o += '"'; o += c; } return o + "\""; };
  char b[512];
  for (auto &t : p.texts) { snprintf(b, sizeof b, "TEXT,%s,%s,%s,%s,%.1f,%.1f,%.1f,%d,%.1f,%.1f,,,\n", q(t.view).c_str(), t.kind.c_str(), q(t.itemId).c_str(), q(t.text).c_str(), t.pos.u, t.pos.v, t.angleDeg, t.frame, t.leader ? t.leaderTo.u : 0.0, t.leader ? t.leaderTo.v : 0.0); s += b; }
  for (auto &d : p.dims) { snprintf(b, sizeof b, "DIM,%s,,%s,,%.1f,%.1f,,,,,%c,%.1f,%s\n", q(d.view).c_str(), q(d.itemId).c_str(), d.pt.u, d.pt.v, d.dir, d.value, d.refName.c_str()); s += b; }
  for (auto &c : p.circles) { snprintf(b, sizeof b, "CIRCLE,%s,%s,,,%.1f,%.1f,,,,,,%.1f,\n", q(c.view).c_str(), c.kind.c_str(), c.c.u, c.c.v, c.r); s += b; }
  return s;
}

} // namespace HWOPID
