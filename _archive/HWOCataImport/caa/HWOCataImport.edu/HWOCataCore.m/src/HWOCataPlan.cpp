// =====================================================================
// HWOCataPlan.cpp — numeric Feature Plan (port of paragon.py v02 process/eval_ppoints/build_features/dump)
// =====================================================================
#include "HWOCataInternal.h"
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace HWOCata {

// ------------------------------------------------------------------ catalogue structure
static void Walk(const NodeP &n, std::vector<Cat> &cats, std::map<std::string, NodeP> &sp, std::map<std::string, NodeP> &sb)
{
  const std::string &t = n->type;
  if (!n->name.empty() && (t == "PTSET" || t == "GMSET" || t == "DTSET" || t == "NGMSET" || t == "BTSET")) sp[n->name] = n;
  if (!n->name.empty() && (t == "PTSET" || t == "GMSET" || t == "DTSET")) sb[n->name] = n;
  if (t == "CATEGORY")
  {
    Cat c; c.cat = n; c.path = n->file;
    for (size_t i = 0; i < n->kids.size(); i++)
    {
      const NodeP &k = n->kids[i];
      if (k->type == "TEXT")
      {
        size_t p = k->name.rfind("-PA");
        if (p != std::string::npos && p + 3 < k->name.size())
        {
          bool dig = true; for (size_t q = p + 3; q < k->name.size(); q++) if (!isdigit((unsigned char)k->name[q])) dig = false;
          if (dig) { const std::string *st = k->get("STEX"); c.texts[atoi(k->name.c_str() + p + 3)] = PyStripChars(st ? *st : std::string(), '\''); }
        }
      }
      if (k->type == "SCOMPONENT") c.rows.push_back(k);
    }
    cats.push_back(c);
  }
  for (size_t i = 0; i < n->kids.size(); i++) Walk(n->kids[i], cats, sp, sb);
}
void Categories(const Catalogue &iCat, std::vector<Cat> &oCats, std::map<std::string, NodeP> &oSp, std::map<std::string, NodeP> &oSb)
{
  for (size_t i = 0; i < iCat.nodes.size(); i++) Walk(iCat.nodes[i], oCats, oSp, oSb);
}
const std::string *OldGet(const Catalogue &iCat, const std::string &scName, const char *key)
{
  OldMap::const_iterator it = iCat.old.find(scName);
  if (it == iCat.old.end()) return NULL;
  for (size_t i = 0; i < it->second.size(); i++) if (it->second[i].first == key) return &it->second[i].second;
  return NULL;
}
static const Val *PyIndex(const Para &p, int i)            // para[i - 1] with python negative index semantics
{
  int k = i - 1; if (k < 0) k += (int)p.size();
  return (k >= 0 && k < (int)p.size()) ? &p[k] : NULL;
}
Design DefaultDesign(const std::map<int, std::string> &texts, const Para &para)
{
  static const double STD[] = { 11.25, 15.0, 22.5, 30.0, 45.0, 60.0, 90.0, 180.0 };
  Design d; d.angl = 90.0; d.heig = 0;
  for (std::map<int, std::string>::const_iterator it = texts.begin(); it != texts.end(); ++it)
  {
    if (Upper(it->second).find("ANGLE") == std::string::npos || it->first > (int)para.size()) continue;
    const Val *v = PyIndex(para, it->first);
    if (!v || v->k != Val::NUM) continue;
    for (int s = 0; s < 8; s++) if (std::fabs(v->d - STD[s]) < 1e-6) { d.angl = v->d; break; }
    break;
  }
  bool have = false;
  for (std::map<int, std::string>::const_iterator it = texts.begin(); it != texts.end(); ++it)
  {
    if (Upper(it->second).find("RADIUS") == std::string::npos || it->first > (int)para.size()) continue;
    const Val *v = PyIndex(para, it->first);
    if (v && v->k == Val::NUM && v->d > 0) { d.radi = v->d; have = true; break; }
  }
  if (!have) d.radi = (para.size() > 1 && para[1].k == Val::NUM) ? 1.5 * para[1].d : 100.0;
  return d;
}
std::map<std::string, std::string> RproOf(const NodeP &dt)
{
  std::map<std::string, std::string> r;
  if (!dt) return r;
  for (size_t i = 0; i < dt->kids.size(); i++)
  {
    const NodeP &d = dt->kids[i];
    const std::string *k = d->get("DKEY"), *p = d->get("DPRO");
    if (d->type != "DATA" || !k || k->empty() || !p || p->empty()) continue;
    std::string e = PyStrip(*p);
    // re.sub(r'^\(\s*ATTRIB\s+', '( ATTRIB ', e)
    if (!e.empty() && e[0] == '(')
    {
      size_t q = 1; while (q < e.size() && PyIsSpace((unsigned char)e[q])) q++;
      if (e.compare(q, 6, "ATTRIB") == 0 && q + 6 < e.size() && PyIsSpace((unsigned char)e[q + 6]))
      { size_t w = q + 6; while (w < e.size() && PyIsSpace((unsigned char)e[w])) w++; e = "( ATTRIB " + e.substr(w); }
    }
    r[*k] = e;
  }
  return r;
}

// ------------------------------------------------------------------ P-points
static const std::string *A(const Node &n, const char *k) { return n.get(k); }
static DirResult DirText(const std::string *t, const char *dflt, const Ctx &c, const PtMap &pm)
{
  return EvalDir(DirOf(t ? *t : std::string(dflt)), c, pm);
}
static bool IsZeroNumText(const std::string &s)          // re.match(r'^-?\d+(\.0+)?$', s) and float(s) == 0
{
  size_t i = 0; if (i < s.size() && s[i] == '-') i++;
  size_t d0 = i; while (i < s.size() && isdigit((unsigned char)s[i])) i++;
  if (i == d0) return false;
  if (i < s.size() && s[i] == '.') { size_t f0 = ++i; while (i < s.size() && s[i] == '0') i++; if (i == f0) return false; }
  if (i != s.size()) return false;
  return strtod(s.c_str(), NULL) == 0;
}
static bool IsParamRef(const std::string &s, int &k)     // ^PARAM\s+\d+$
{
  if (!StartsWith(s, "PARAM")) return false;
  size_t i = 5, w = i; while (i < s.size() && PyIsSpace((unsigned char)s[i])) i++;
  if (i == w) return false;
  size_t d0 = i; while (i < s.size() && isdigit((unsigned char)s[i])) i++;
  if (i == d0 || i != s.size()) return false;
  k = atoi(s.c_str() + d0); return true;
}
static bool IsPP(const std::string &in, int &k)           // ^PP\s+(\d+)$ on stripped text
{
  std::string s = PyStrip(in);
  if (!StartsWith(s, "PP")) return false;
  size_t i = 2, w = i; while (i < s.size() && PyIsSpace((unsigned char)s[i])) i++;
  if (i == w) return false;
  size_t d0 = i; while (i < s.size() && isdigit((unsigned char)s[i])) i++;
  if (i == d0 || i != s.size()) return false;
  k = atoi(s.c_str() + d0); return true;
}
// conn text of a P-point (shared with the build)
std::string ConnOf(const Node &n, const Ctx &c)
{
  const std::string *p = A(n, "PCON");
  if (!p) return "";
  Val v = Val::Str(*p); int k;
  if (IsParamRef(*p, k)) v = c.P(atoi(PySplit(*p)[1].c_str()));
  if (v.k == Val::STR && (v.s == "NULL" || v.s == "unset")) return "";
  std::string conn = PyStrVal(v);
  if (IsZeroNumText(conn)) return "";
  return conn;
}

static void EvalPpoints(const NodeP &pt, const Ctx &c, std::vector<PPoint> &out, std::vector<std::string> &errors)
{
  PtMap pm; std::vector<NodeP> pending;
  if (pt) pending = pt->kids;
  std::vector<std::pair<NodeP, std::string> > rest;
  for (int it = 0; it < 4; it++)
  {
    rest.clear();
    for (size_t q = 0; q < pending.size(); q++)
    {
      const NodeP &n = pending[q];
      try
      {
        int num = (int)EvalNum(A(*n, "NUMB"), c, NULL);
        V3 pos, d; double zero = 0.0;
        if (n->type == "PTAXIS")
        {
          d = DirText(A(*n, "PAXI"), "Y", c, pm).dir;
          pos = Vmul(d, EvalNum(A(*n, "PDIS"), c, &zero));
        }
        else if (n->type == "PTCAR" || n->type == "PTMIX")
        {
          double x = EvalNum(A(*n, "PX"), c, &zero); double y = EvalNum(A(*n, "PY"), c, &zero); double z = EvalNum(A(*n, "PZ"), c, &zero);
          pos = V3{ x, y, z };
          d = DirText(A(*n, n->type == "PTCAR" ? "PTCDI" : "PAXI"), "X", c, pm).dir;
        }
        else if (n->type == "PTPOS")
        {
          const std::string *tp = A(*n, "PTCPOS"); int k = 0;
          if (!IsPP(tp ? *tp : std::string(), k) || !pm.count(k)) throw EvalError("PTCPOS not resolved yet");
          pos = pm[k].pos;
          try { d = DirText(A(*n, "PTCDI"), "X", c, pm).dir; }
          catch (const Degenerate &) { d = pm[k].dir; }
        }
        else continue;
        std::string conn = ConnOf(*n, c);
        double bore = 0.0;
        try { bore = EvalNum(A(*n, "PBOR"), c, &zero); } catch (const EvalError &) { bore = 0.0; }
        PPoint p; p.n = num; p.pos = pos; p.dir = d; p.conn = conn; p.bore = bore; p.type = n->type;
        bool found = false;
        for (size_t z = 0; z < out.size(); z++) if (out[z].n == num) { out[z] = p; found = true; }
        if (!found) out.push_back(p);
        PtInfo pi; pi.pos = pos; pi.dir = d; pm[num] = pi;
      }
      catch (const EvalError &e) { rest.push_back(std::make_pair(n, e.msg)); }
    }
    if (rest.empty()) return;
    if (rest.size() == pending.size()) break;
    pending.clear(); for (size_t q = 0; q < rest.size(); q++) pending.push_back(rest[q].first);
  }
  for (size_t q = 0; q < rest.size(); q++)
  {
    const std::string *nb = rest[q].first->get("NUMB");
    errors.push_back(rest[q].first->type + " " + (nb ? *nb : std::string("None")) + ": " + rest[q].second);
  }
}

// ------------------------------------------------------------------ primitives
bool IsSolid(const Node &g)
{
  const std::string *tu = g.get("TUFL"), *cl = g.get("CLFL"), *ob = g.get("OBST");
  if (tu && Lower(*tu) == "true") return true;
  if (cl && Lower(*cl) == "true") return false;
  if (ob && PyStrip(*ob) == "0") return false;
  return true;
}
static void TorusFrom(const V3 &pa, const V3 &da, const V3 &pb, const V3 &db, V3 &c, V3 &axis, V3 &sa, double &sweep, double &R)
{
  V3 n = Vcross(da, db);
  if (Vlen(n) < 1e-9)
  {
    V3 w = Vsub(pb, pa); double L = Vlen(w);
    if (L < 1e-6) throw Degenerate("torus ends coincide");
    if (Vdot(da, db) < 0 || std::fabs(Vdot(w, da)) > 1e-3 * L) throw EvalError("torus end directions are parallel");
    c = Vmul(Vadd(pa, pb), 0.5); sa = Vunit(Vsub(pa, c));
    axis = Vunit(Vcross(da, sa)); sweep = 180.0; R = L / 2; return;
  }
  n = Vunit(n);
  V3 ua = Vunit(Vcross(n, da)), ub = Vunit(Vcross(n, db)), w = Vsub(pb, pa);
  double a11 = Vdot(ua, ua), a12 = -Vdot(ua, ub), a22 = Vdot(ub, ub);
  double b1 = Vdot(w, ua), b2 = -Vdot(w, ub);
  double det = a11 * a22 - a12 * a12;
  if (std::fabs(det) < 1e-12) throw EvalError("torus axes do not intersect");
  double s = (b1 * a22 - a12 * b2) / det;
  c = Vadd(pa, Vmul(ua, s));
  double ra = Vlen(Vsub(pa, c)), rb = Vlen(Vsub(pb, c));
  if (ra < 1e-6) throw Degenerate("torus radius 0");
  double tol = 1e-3 * ra; if (tol < 0.5) tol = 0.5;
  if (std::fabs(ra - rb) > tol) { char m[128]; snprintf(m, sizeof m, "torus ends not equidistant (%.3f/%.3f)", ra, rb); throw EvalError(m); }
  sa = Vunit(Vsub(pa, c)); V3 sb = Vunit(Vsub(pb, c));
  axis = Vlen(Vcross(sa, sb)) > 1e-9 ? Vunit(Vcross(sa, sb)) : n;
  sweep = Degrees(std::atan2(Vdot(Vcross(sa, sb), axis), Vdot(sa, sb)));
  if (sweep < 0) { axis = Vmul(axis, -1); sweep = -sweep; }
  R = ra;
}
static std::vector<V3> Profile(const Node &g, const Ctx &c)
{
  const Node *loop = NULL;
  for (size_t i = 0; i < g.kids.size(); i++) if (g.kids[i]->type == "SLOOP") { loop = g.kids[i].get(); break; }
  if (!loop) throw EvalError("no SLOOP");
  std::vector<V3> pts; double zero = 0.0;
  for (size_t i = 0; i < loop->kids.size(); i++)
  {
    const Node &v = *loop->kids[i];
    if (v.type != "SVERTEX") continue;
    double x = EvalNum(v.get("PX"), c, &zero); double y = EvalNum(v.get("PY"), c, &zero); double r = EvalNum(v.get("PRAD"), c, &zero);
    pts.push_back(V3{ x, y, r });
  }
  if (pts.size() < 3) throw EvalError("profile with < 3 vertices");
  return pts;
}

static Feature F(const char *t, bool neg) { Feature f; f.t = t; f.neg = neg; return f; }
static Feature Skip(const std::string &prim, const std::string &why) { Feature f; f.t = "SKIP"; f.neg = false; f.prim = prim; f.why = why; return f; }

static void BuildFeatures(const NodeP &gm, const Ctx &c, const PtMap &pm, std::vector<Feature> &feats, std::vector<std::string> &errors)
{
  if (!gm) return;
  double zero = 0.0, full = 360.0;
  for (size_t gi = 0; gi < gm->kids.size(); gi++)
  {
    const Node &g = *gm->kids[gi]; const std::string &t = g.type;
    try
    {
      if (t == "LINE") { feats.push_back(Skip(t, "drawing symbol line")); continue; }
      if (!IsSolid(g)) { feats.push_back(Skip(t, "centreline / non-obstruction marker")); continue; }
      bool neg = !t.empty() && t[0] == 'N' && t != "NULL";
      std::string bt = neg ? t.substr(1) : t;
      if (bt == "SCYLINDER")
      {
        DirResult dr = DirText(g.get("PAXI"), "Z", c, pm); V3 o = dr.hasOrigin ? dr.origin : V3{ 0, 0, 0 };
        double dist = EvalNum(g.get("PDIS"), c, &zero); double h = EvalNum(g.get("PHEI"), c, NULL); double dia = EvalNum(g.get("PDIA"), c, NULL);
        V3 base = Vadd(o, Vmul(dr.dir, dist));
        if (h < 0) { base = Vadd(base, Vmul(dr.dir, h)); h = -h; }
        Feature f = F("CYL", neg); f.v.push_back(base); f.v.push_back(dr.dir); f.s.push_back(h); f.s.push_back(dia / 2); feats.push_back(f);
      }
      else if (bt == "LCYLINDER")
      {
        DirResult dr = DirText(g.get("PAXI"), "Z", c, pm); V3 o = dr.hasOrigin ? dr.origin : V3{ 0, 0, 0 };
        double b = EvalNum(g.get("PBDI"), c, &zero); double tt = EvalNum(g.get("PTDI"), c, NULL); double dia = EvalNum(g.get("PDIA"), c, NULL);
        double lo = tt < b ? tt : b, hi = b < tt ? tt : b;      // python min(b, tt) / max(b, tt)
        Feature f = F("CYL", neg); f.v.push_back(Vadd(o, Vmul(dr.dir, lo))); f.v.push_back(dr.dir); f.s.push_back(hi - lo); f.s.push_back(dia / 2); feats.push_back(f);
      }
      else if (bt == "LSNOUT")
      {
        DirResult dr = DirText(g.get("PAAX"), "Z", c, pm); V3 o = dr.hasOrigin ? dr.origin : V3{ 0, 0, 0 }; V3 d = dr.dir;
        double b = EvalNum(g.get("PBDI"), c, &zero); double tt = EvalNum(g.get("PTDI"), c, NULL);
        double rb = EvalNum(g.get("PBDM"), c, NULL) / 2; double rt = EvalNum(g.get("PTDM"), c, NULL) / 2;
        double off = EvalNum(g.get("POFF"), c, &zero);
        const std::string *pb = g.get("PBAX");
        V3 bdir = (pb && !pb->empty()) ? EvalDir(DirOf(*pb), c, pm).dir : Vperp(d);
        bdir = Vunit(Vsub(bdir, Vmul(d, Vdot(bdir, d))));
        V3 base = Vadd(o, Vmul(d, b)); double h = tt - b; V3 dd = d;
        if (h < 0) { dd = Vmul(d, -1); h = -h; }
        Feature f = F("SNOUT", neg); f.v.push_back(base); f.v.push_back(dd); f.v.push_back(Vmul(bdir, off));
        f.s.push_back(h); f.s.push_back(rb); f.s.push_back(rt); feats.push_back(f);
      }
      else if (bt == "SCTORUS" || bt == "SRTORUS")
      {
        DirResult ra = DirText(g.get("PAAX"), "Z", c, pm); DirResult rb = DirText(g.get("PBAX"), "Z", c, pm);
        V3 oa = ra.hasOrigin ? ra.origin : V3{ 0, 0, 0 }, ob = rb.hasOrigin ? rb.origin : V3{ 0, 0, 0 };
        V3 cc, ax, st; double sw, R;
        TorusFrom(oa, ra.dir, ob, rb.dir, cc, ax, st, sw, R);
        if (bt == "SCTORUS")
        {
          double r = EvalNum(g.get("PDIA"), c, NULL) / 2;
          Feature f = F("CTORUS", neg); f.v.push_back(cc); f.v.push_back(ax); f.v.push_back(st); f.s.push_back(sw); f.s.push_back(R); f.s.push_back(r); feats.push_back(f);
        }
        else
        {
          double w = EvalNum(g.get("PDIA"), c, NULL); double hh = EvalNum(g.get("PHEI"), c, NULL);
          Feature f = F("RTORUS", neg); f.v.push_back(cc); f.v.push_back(ax); f.v.push_back(st); f.s.push_back(sw); f.s.push_back(R); f.s.push_back(w); f.s.push_back(hh); feats.push_back(f);
        }
      }
      else if (bt == "SDSH")
      {
        DirResult dr = DirText(g.get("PAXI"), "Z", c, pm); V3 o = dr.hasOrigin ? dr.origin : V3{ 0, 0, 0 }; V3 d = dr.dir;
        V3 base = Vadd(o, Vmul(d, EvalNum(g.get("PDIS"), c, &zero)));
        double h = EvalNum(g.get("PHEI"), c, NULL); double dia = EvalNum(g.get("PDIA"), c, NULL); double kr = EvalNum(g.get("PRAD"), c, &zero);
        if (h < 0) { d = Vmul(d, -1); h = -h; }
        Feature f = F("DISH", neg); f.v.push_back(base); f.v.push_back(d); f.s.push_back(h); f.s.push_back(dia / 2); f.s.push_back(kr); feats.push_back(f);
      }
      else if (bt == "SSPHERE")
      {
        DirResult dr = DirText(g.get("PAXI"), "Z", c, pm); V3 o = dr.hasOrigin ? dr.origin : V3{ 0, 0, 0 };
        V3 cen = Vadd(o, Vmul(dr.dir, EvalNum(g.get("PDIS"), c, &zero)));
        double r = EvalNum(g.get("PDIA"), c, NULL) / 2;
        Feature f = F("SPHERE", neg); f.v.push_back(cen); f.s.push_back(r); feats.push_back(f);
      }
      else if (bt == "SBOX")
      {
        double x = EvalNum(g.get("PX"), c, &zero); double y = EvalNum(g.get("PY"), c, &zero); double z = EvalNum(g.get("PZ"), c, &zero);
        double lx = std::fabs(EvalNum(g.get("PXLE"), c, NULL)); double ly = std::fabs(EvalNum(g.get("PYLE"), c, NULL)); double lz = std::fabs(EvalNum(g.get("PZLE"), c, NULL));
        Feature f = F("BOX", neg); f.v.push_back(V3{ x, y, z }); f.s.push_back(lx); f.s.push_back(ly); f.s.push_back(lz); feats.push_back(f);
      }
      else if (bt == "LPYRAMID")
      {
        DirResult dr = DirText(g.get("PAAX"), "Z", c, pm); V3 o = dr.hasOrigin ? dr.origin : V3{ 0, 0, 0 }; V3 Av = dr.dir;
        const std::string *pb = g.get("PBAX"), *pc = g.get("PCAX");
        V3 B = (pb && !pb->empty()) ? EvalDir(DirOf(*pb), c, pm).dir : Vperp(Av);
        B = Vunit(Vsub(B, Vmul(Av, Vdot(B, Av))));
        V3 Cv = (pc && !pc->empty()) ? EvalDir(DirOf(*pc), c, pm).dir : Vcross(Av, B);
        Cv = Vunit(Vsub(Vsub(Cv, Vmul(Av, Vdot(Cv, Av))), Vmul(B, Vdot(Cv, B))));
        static const char *K[] = { "PBDI", "PTDI", "PBBT", "PCBT", "PBTP", "PCTP", "PBOF", "PCOF" };
        Feature f = F("PYR", neg); f.v.push_back(o); f.v.push_back(Av); f.v.push_back(B); f.v.push_back(Cv);
        for (int k = 0; k < 8; k++) f.s.push_back(EvalNum(g.get(K[k]), c, &zero));
        feats.push_back(f);
      }
      else if (bt == "SEXTRUSION" || bt == "SREVOLUTION")
      {
        double x = EvalNum(g.get("PX"), c, &zero); double y = EvalNum(g.get("PY"), c, &zero); double z = EvalNum(g.get("PZ"), c, &zero);
        V3 org{ x, y, z };
        V3 Z = DirText(g.get("PAAX"), "Z", c, pm).dir;
        const std::string *pb = g.get("PBAX");
        V3 X = (pb && !pb->empty()) ? EvalDir(DirOf(*pb), c, pm).dir : Vperp(Z);
        X = Vsub(X, Vmul(Z, Vdot(X, Z)));
        X = Vlen(X) > 1e-9 ? Vunit(X) : Vperp(Z);
        if (bt == "SEXTRUSION")
        {
          double h = EvalNum(g.get("PHEI"), c, NULL);
          std::vector<V3> pts = Profile(g, c);
          if (h < 0) { org = Vadd(org, Vmul(Z, h)); h = -h; }
          Feature f = F("EXTR", neg); f.v.push_back(org); f.v.push_back(Z); f.v.push_back(X); f.s.push_back(h); f.pts = pts; feats.push_back(f);
        }
        else
        {
          std::vector<V3> pts = Profile(g, c);
          double ang = EvalNum(g.get("PANG"), c, &full);
          Feature f = F("REV", neg); f.v.push_back(org); f.v.push_back(Z); f.v.push_back(X); f.s.push_back(ang); f.pts = pts; feats.push_back(f);
        }
      }
      else errors.push_back(t + ": primitive not supported");
    }
    catch (const Degenerate &e) { feats.push_back(Skip(t, "zero size (" + e.msg + ")")); }
    catch (const EvalError &e) { errors.push_back(t + ": " + e.msg); }
  }
}

// ------------------------------------------------------------------ driver
static std::string GtypPlan(const Node &sc, const Node &cat)
{
  const std::string *s = sc.get("GTYP");
  if (s && !s->empty()) return *s;
  const std::string *c = cat.get("GTYP");
  return c ? *c : std::string("None");
}
static NodeP SetRef(const Catalogue &iCat, const std::string &sc, const char *key, const std::map<std::string, NodeP> &sets)
{
  const std::string *r = OldGet(iCat, sc, key);
  if (!r || r->empty()) return NodeP();
  size_t p = r->find(' ');
  std::string name = PyStrip(p == std::string::npos ? *r : r->substr(p + 1));
  std::map<std::string, NodeP>::const_iterator it = sets.find(name);
  return it == sets.end() ? NodeP() : it->second;
}

void PlanAll(const Catalogue &iCat, std::vector<Component> &oComps)
{
  std::vector<Cat> cats; std::map<std::string, NodeP> sp, sb;
  Categories(iCat, cats, sp, sb);
  for (size_t ci = 0; ci < cats.size(); ci++)
  {
    const Cat &cat = cats[ci];
    for (size_t ri = 0; ri < cat.rows.size(); ri++)
    {
      const Node &sc = *cat.rows[ri];
      Component r; r.file = cat.path; r.category = cat.cat->name; r.gtyp = GtypPlan(sc, *cat.cat); r.name = sc.name;
      const std::string *pa = sc.get("PARA"); r.para = ParaValues(pa ? *pa : std::string());
      r.design = DefaultDesign(cat.texts, r.para);
      NodeP pt = SetRef(iCat, sc.name, "PTRE", sp), gm = SetRef(iCat, sc.name, "GMRE", sp), dt = SetRef(iCat, sc.name, "DTRE", sp);
      Ctx c; c.para = r.para; c.design = r.design; c.rpro = RproOf(dt);
      if (!pt) r.errors.push_back("PTSET not found");
      if (!gm) r.errors.push_back("GMSET not found");
      std::vector<std::string> e1, e2;
      if (pt) EvalPpoints(pt, c, r.ppts, e1);
      PtMap pm; for (size_t i = 0; i < r.ppts.size(); i++) { PtInfo pi; pi.pos = r.ppts[i].pos; pi.dir = r.ppts[i].dir; pm[r.ppts[i].n] = pi; }
      if (gm) BuildFeatures(gm, c, pm, r.feats, e2);
      r.errors.insert(r.errors.end(), e1.begin(), e1.end());
      r.errors.insert(r.errors.end(), e2.begin(), e2.end());
      oComps.push_back(r);
    }
  }
}

static std::string f4(double v) { return PyF(v, 4); }
static std::string fv(const V3 &v) { return f4(v.x) + " " + f4(v.y) + " " + f4(v.z); }
std::string DumpFeature(const Feature &f)
{
  if (f.t == "SKIP") return "SKIP " + f.prim + " " + f.why;
  std::string n = f.neg ? " NEG" : "", o;
  if (f.t == "CYL") o = "CYL" + n + " " + fv(f.v[0]) + " " + fv(f.v[1]) + " " + f4(f.s[0]) + " " + f4(f.s[1]);
  else if (f.t == "SNOUT") o = "SNOUT" + n + " " + fv(f.v[0]) + " " + fv(f.v[1]) + " " + f4(f.s[0]) + " " + f4(f.s[1]) + " " + f4(f.s[2]) + " " + fv(f.v[2]);
  else if (f.t == "CTORUS") o = "CTORUS" + n + " " + fv(f.v[0]) + " " + fv(f.v[1]) + " " + fv(f.v[2]) + " " + f4(f.s[0]) + " " + f4(f.s[1]) + " " + f4(f.s[2]);
  else if (f.t == "RTORUS") o = "RTORUS" + n + " " + fv(f.v[0]) + " " + fv(f.v[1]) + " " + fv(f.v[2]) + " " + f4(f.s[0]) + " " + f4(f.s[1]) + " " + f4(f.s[2]) + " " + f4(f.s[3]);
  else if (f.t == "DISH") o = "DISH" + n + " " + fv(f.v[0]) + " " + fv(f.v[1]) + " " + f4(f.s[0]) + " " + f4(f.s[1]) + " " + f4(f.s[2]);
  else if (f.t == "SPHERE") o = "SPHERE" + n + " " + fv(f.v[0]) + " " + f4(f.s[0]);
  else if (f.t == "BOX") o = "BOX" + n + " " + fv(f.v[0]) + " " + f4(f.s[0]) + " " + f4(f.s[1]) + " " + f4(f.s[2]);
  else if (f.t == "PYR")
  {
    o = "PYR" + n + " " + fv(f.v[0]) + " " + fv(f.v[1]) + " " + fv(f.v[2]) + " " + fv(f.v[3]);
    for (size_t i = 0; i < f.s.size(); i++) o += " " + f4(f.s[i]);
  }
  else
  {
    char b[32]; snprintf(b, sizeof b, " %d", (int)f.pts.size());
    o = f.t + n + " " + fv(f.v[0]) + " " + fv(f.v[1]) + " " + fv(f.v[2]) + " " + f4(f.s[0]) + b;
    for (size_t i = 0; i < f.pts.size(); i++) o += " " + f4(f.pts[i].x) + " " + f4(f.pts[i].y) + " " + f4(f.pts[i].z);
  }
  return o;
}

std::string DumpPlan(const std::vector<Component> &iComps)
{
  std::string o;
  for (size_t i = 0; i < iComps.size(); i++)
  {
    const Component &r = iComps[i];
    o += "COMP " + r.name + " " + r.category + " " + r.gtyp + "\n";
    o += "DESIGN ANGL " + f4(r.design.angl) + " RADI " + f4(r.design.radi) + "\n";
    for (size_t k = 0; k < r.ppts.size(); k++)
    {
      const PPoint &p = r.ppts[k]; char nb[16]; snprintf(nb, sizeof nb, "%d", p.n);
      o += std::string(p.conn.empty() ? "PPT " : "PORT ") + nb + " " + fv(p.pos) + " " + fv(p.dir);
      if (!p.conn.empty()) o += " " + p.conn + " " + f4(p.bore);
      o += "\n";
    }
    for (size_t k = 0; k < r.feats.size(); k++) o += DumpFeature(r.feats[k]) + "\n";
    for (size_t k = 0; k < r.errors.size(); k++) o += "ERROR " + r.errors[k] + "\n";
    o += "END\n";
  }
  return Utf8FromLatin1(o);
}

} // namespace HWOCata
