// =====================================================================
// HWOCataBuild.cpp — parametric BuildScript compiler (port of tools/hwo_build.py v03)
//
//   Every value is carried as (number, CATIA Knowledgeware text). Intermediate values become
//   parameters with a Formula ("T<n>", "P1_X", "F3_R" ...). The output text must be byte-identical
//   to the Python reference, so the order in which formulas are created is part of the contract:
//   NOTE: C++ does not fix the evaluation order of function arguments — every call that can create
//   a parameter is sequenced explicitly below (one statement per step, Python left-to-right order).
// =====================================================================
#include "HWOCataInternal.h"
#include <cstdio>
#include <cstdlib>
#include <set>

namespace HWOCata {

std::string DumpFeature(const Feature &f);
bool IsSolid(const Node &g);
std::string ConnOf(const Node &n, const Ctx &c);

namespace {

struct Sym { double v; std::string t; int p; };
typedef Sym SV3[3];
struct Vec { Sym c[3]; };

static bool IsIdent(const std::string &s)
{
  if (s.empty() || !(isalpha((unsigned char)s[0]) || s[0] == '_')) return false;
  for (size_t i = 1; i < s.size(); i++) if (!(isalnum((unsigned char)s[i]) || s[i] == '_')) return false;
  return true;
}
static bool IsNumText(const std::string &s)               // -?[0-9.eE+-]+
{
  size_t i = 0; if (i < s.size() && s[i] == '-') i++;
  if (i >= s.size()) return false;
  for (; i < s.size(); i++) if (!(isdigit((unsigned char)s[i]) || s[i] == '.' || s[i] == 'e' || s[i] == 'E' || s[i] == '+' || s[i] == '-')) return false;
  return true;
}
static std::string G(double v) { return PyG10(v); }
static Sym C(double v) { if (v == 0) v = 0.0; Sym s; s.v = v; s.t = G(v); s.p = (v >= 0) ? 9 : 4; return s; }
static Sym S(double v, const std::string &t, int p) { Sym s; s.v = v; s.t = t; s.p = p; return s; }
static bool IsC(const Sym &a) { return a.p >= 4 && IsNumText(a.t); }
static bool IsRef(const Sym &a) { return IsC(a) || (a.p == 9 && IsIdent(a.t)); }
static std::string Par(const Sym &a, int p, bool right = false) { return (a.p < p || (right && a.p == p)) ? "(" + a.t + ")" : a.t; }

struct X {
  struct Var { std::string name; char kind; double v; std::string t; };
  std::vector<Var> vars; std::map<std::pair<char, std::string>, std::string> cache; int n;
  std::set<int> usedIpar; std::vector<std::string> strct;
  X() : n(0) {}
  Sym var(const Sym &a, const char *name = NULL, char kind = 'F')
  {
    std::string nm;
    if (!name)
    {
      if (a.p == 9 && (IsC(a) || IsIdent(a.t))) return a;
      std::pair<char, std::string> key(kind, a.t);
      std::map<std::pair<char, std::string>, std::string>::iterator it = cache.find(key);
      if (it != cache.end()) return S(a.v, it->second, 9);
      n++; char b[32]; snprintf(b, sizeof b, "T%d", n); nm = b; cache[key] = nm;
    }
    else nm = name;
    Var v; v.name = nm; v.kind = kind; v.v = a.v; v.t = a.t; vars.push_back(v);
    return S(a.v, nm, 9);
  }
  Sym var(const Sym &a, const std::string &name) { return var(a, name.c_str()); }
  struct Mark { size_t nv; int n; std::map<std::pair<char, std::string>, std::string> cache; size_t ns; };
  Mark mark() const { Mark m; m.nv = vars.size(); m.n = n; m.cache = cache; m.ns = strct.size(); return m; }
  void rollback(const Mark &m) { vars.resize(m.nv); n = m.n; cache = m.cache; strct.resize(m.ns); }
};

static const size_t MAXLEN = 90;
static Sym Wrap(X &x, const Sym &a) { return a.t.size() > MAXLEN ? x.var(a) : a; }

static Sym Neg(X &x, const Sym &a)
{
  (void)x;
  if (IsC(a)) return C(-a.v);
  if (a.p == 4 && !a.t.empty() && a.t[0] == '-') { std::string r = a.t.substr(1); return S(-a.v, r, IsIdent(r) ? 9 : 4); }
  return S(-a.v, "-" + Par(a, 4), 4);
}
static Sym Add(X &x, const Sym &a, const Sym &b)
{
  if (IsC(a) && IsC(b)) return C(a.v + b.v);
  if (IsC(b) && b.v == 0) return a;
  if (IsC(a) && a.v == 0) return b;
  if (IsC(b) && b.v < 0) return Wrap(x, S(a.v + b.v, Par(a, 2) + " - " + G(-b.v), 2));
  if (b.p == 4 && !b.t.empty() && b.t[0] == '-' && !IsC(b)) return Wrap(x, S(a.v + b.v, Par(a, 2) + " - " + b.t.substr(1), 2));
  return Wrap(x, S(a.v + b.v, Par(a, 2) + " + " + Par(b, 2, true), 2));
}
static Sym Sub(X &x, const Sym &a, const Sym &b)
{
  if (IsC(a) && IsC(b)) return C(a.v - b.v);
  if (a.t == b.t && a.p == b.p) return C(0.0);
  if (IsC(b) && b.v == 0) return a;
  if (IsC(a) && a.v == 0) return Neg(x, b);
  return Wrap(x, S(a.v - b.v, Par(a, 2) + " - " + Par(b, 2, true), 2));
}
static Sym Mul(X &x, const Sym &a, const Sym &b)
{
  if (IsC(a) && IsC(b)) return C(a.v * b.v);
  const Sym *pr[2][2] = { { &a, &b }, { &b, &a } };
  for (int i = 0; i < 2; i++)
  {
    const Sym &u = *pr[i][0], &w = *pr[i][1];
    if (IsC(u))
    {
      if (u.v == 0) return C(0.0);
      if (u.v == 1) return w;
      if (u.v == -1) return Neg(x, w);
    }
  }
  return Wrap(x, S(a.v * b.v, Par(a, 3) + " * " + Par(b, 3, true), 3));
}
static Sym Div(X &x, const Sym &a, const Sym &b)
{
  if (IsC(b) && b.v == 0) throw EvalError("division by zero");
  if (b.v == 0) throw EvalError("division by zero");
  if (IsC(a) && IsC(b)) return C(a.v / b.v);
  if (IsC(b) && b.v == 1) return a;
  if (IsC(a) && a.v == 0) return C(0.0);
  return Wrap(x, S(a.v / b.v, Par(a, 3) + " / " + Par(b, 3, true), 3));
}
static Sym Fn(X &x, const char *name, const Sym &a, double val) { return Wrap(x, S(val, std::string(name) + "(" + a.t + ")", 9)); }
static Sym SIN(X &x, const Sym &a) { double v = std::sin(Radians(a.v)); return IsC(a) ? C(v) : Wrap(x, S(v, "sin(" + Par(a, 3) + " * 1deg)", 9)); }
static Sym COS(X &x, const Sym &a) { double v = std::cos(Radians(a.v)); return IsC(a) ? C(v) : Wrap(x, S(v, "cos(" + Par(a, 3) + " * 1deg)", 9)); }
static Sym TAN(X &x, const Sym &a) { double v = std::tan(Radians(a.v)); return IsC(a) ? C(v) : Wrap(x, S(v, "tan(" + Par(a, 3) + " * 1deg)", 9)); }
static Sym SQRT(X &x, const Sym &a) { if (a.v < 0) throw EvalError("sqrt of negative"); return IsC(a) ? C(std::sqrt(a.v)) : Fn(x, "sqrt", a, std::sqrt(a.v)); }
static Sym ABS(X &x, const Sym &a) { return IsC(a) ? C(std::fabs(a.v)) : Fn(x, "abs", a, std::fabs(a.v)); }
static double PyMin(double a, double b) { return b < a ? b : a; }
static double PyMax(double a, double b) { return b > a ? b : a; }
static Sym MIN(X &x, const Sym &a, const Sym &b) { return (IsC(a) && IsC(b)) ? C(PyMin(a.v, b.v)) : Wrap(x, S(PyMin(a.v, b.v), "min(" + a.t + ", " + b.t + ")", 9)); }
static Sym MAX(X &x, const Sym &a, const Sym &b) { return (IsC(a) && IsC(b)) ? C(PyMax(a.v, b.v)) : Wrap(x, S(PyMax(a.v, b.v), "max(" + a.t + ", " + b.t + ")", 9)); }
static Sym ACOSD(X &x, const Sym &a)
{
  double v = PyMax(-1.0, PyMin(1.0, a.v));
  double r = Degrees(std::acos(v));
  return IsC(a) ? C(r) : Wrap(x, S(r, "acos(max(-1, min(1, " + a.t + "))) / 1deg", 3));
}

// sev() result: Sym | bool | str | symbolic bool
struct SV { enum K { SYM, BOOL, STR, SBOOL } k; Sym s; bool b; std::string str; bool sbv; std::string sbt; };
static SV SVs(const Sym &s) { SV r; r.k = SV::SYM; r.s = s; r.b = false; r.sbv = false; return r; }
static SV SVb(bool b) { SV r; r.k = SV::BOOL; r.b = b; r.sbv = false; return r; }
static SV SVstr(const std::string &s) { SV r; r.k = SV::STR; r.str = s; r.b = false; r.sbv = false; return r; }

static Sym Num(X &x, const SV &v)
{
  (void)x;
  switch (v.k)
  {
  case SV::SYM: return v.s;
  case SV::BOOL: return C(v.b ? 1.0 : 0.0);
  case SV::SBOOL: throw EvalError("boolean used as number");
  default: { double d; if (PyFloat(v.str, d)) return C(d); throw EvalError("non-numeric value " + PyReprStr(v.str)); }
  }
}

struct Comp {
  X x; const Ctx &c;
  explicit Comp(const Ctx &cc) : c(cc) {}

  SV sev(const AstP &n)
  {
    switch (n->k)
    {
    case Ast::N: return SVs(C(n->num));
    case Ast::ERR: throw EvalError(n->s);
    case Ast::PARA:
    {
      SV iv = sev(n->kids[0]); int k = (int)PyRound(Num(x, iv).v);
      const Val &v = c.P(k);
      if (v.k == Val::STR) return SVstr(v.s);
      char b[32]; snprintf(b, sizeof b, "PARA%d", k);
      return SVs(S(v.k == Val::BOOL ? (v.b ? 1.0 : 0.0) : v.d, b, 9));
    }
    case Ast::IPAR:
    {
      SV iv = sev(n->kids[0]); int k = (int)PyRound(Num(x, iv).v); x.usedIpar.insert(k);
      char b[32]; snprintf(b, sizeof b, "IPAR%d", k); return SVs(S(0.0, b, 9));
    }
    case Ast::DESP: sev(n->kids[0]); return SVs(C(0.0));
    case Ast::ANGL: return SVs(S(c.design.angl, "ANGL", 9));
    case Ast::RADI: return SVs(S(c.design.radi, "DDRADIUS", 9));
    case Ast::HEIG: return SVs(C(c.design.heig));
    case Ast::BOOL: return SVb(n->b);
    case Ast::RPRO:
    {
      std::map<std::string, std::string>::const_iterator it = n->b ? c.rpro.find(n->s) : c.rpro.end();
      if (it == c.rpro.end()) throw EvalError("RPRO " + n->s + " not in DTSET");
      return sev(AstOf(it->second));
    }
    case Ast::NEG: { SV a = sev(n->kids[0]); Sym s = Num(x, a); return SVs(Neg(x, s)); }
    case Ast::POS: { SV a = sev(n->kids[0]); return SVs(Num(x, a)); }
    case Ast::BIN:
    {
      SV va = sev(n->kids[0]); Sym a = Num(x, va);
      SV vb = sev(n->kids[1]); Sym b = Num(x, vb);
      if (n->s == "+") return SVs(Add(x, a, b));
      if (n->s == "-") return SVs(Sub(x, a, b));
      if (n->s == "*") return SVs(Mul(x, a, b));
      return SVs(Div(x, a, b));
    }
    case Ast::CMP:
    {
      SV a = sev(n->kids[0]); SV b = sev(n->kids[1]);
      bool eqne = n->s == "EQ" || n->s == "NE";
      if (eqne && (a.k != SV::SYM || b.k != SV::SYM))
      {
        bool eq;
        if (a.k == SV::SBOOL || b.k == SV::SBOOL) eq = false;                   // python: object comparison
        else if (a.k == SV::STR || b.k == SV::STR) eq = a.k == b.k && a.str == b.str;
        else
        {
          double va = a.k == SV::SYM ? a.s.v : (a.k == SV::BOOL ? (a.b ? 1 : 0) : (a.sbv ? 1 : 0));
          double vb = b.k == SV::SYM ? b.s.v : (b.k == SV::BOOL ? (b.b ? 1 : 0) : (b.sbv ? 1 : 0));
          eq = va == vb;
        }
        return SVb(n->s == "EQ" ? eq : !eq);
      }
      Sym sa = Num(x, a); Sym sb = Num(x, b);
      std::string op = n->s == "EQ" ? "==" : n->s == "NE" ? "<>" : n->s == "GT" ? ">" : n->s == "LT" ? "<" : n->s == "GE" ? ">=" : "<=";
      bool val = n->s == "EQ" ? sa.v == sb.v : n->s == "NE" ? sa.v != sb.v : n->s == "GT" ? sa.v > sb.v : n->s == "LT" ? sa.v < sb.v : n->s == "GE" ? sa.v >= sb.v : sa.v <= sb.v;
      if (IsC(sa) && IsC(sb)) return SVb(val);
      SV r; r.k = SV::SBOOL; r.sbv = val; r.sbt = sa.t + " " + op + " " + sb.t; r.b = false; return r;
    }
    case Ast::IF:
    {
      SV cnd = sev(n->kids[0]); SV a = sev(n->kids[1]); SV b = sev(n->kids[2]);
      if (cnd.k == SV::BOOL || cnd.k == SV::SYM)
      {
        bool v = cnd.k == SV::BOOL ? cnd.b : cnd.s.v != 0;
        return v ? a : b;
      }
      if (cnd.k != SV::SBOOL) throw EvalError("string condition");
      Sym sa = Num(x, a); Sym sb = Num(x, b);
      return SVs(x.var(S(cnd.sbv ? sa.v : sb.v, "if " + cnd.sbt + " then " + sa.t + " else " + sb.t, 0), NULL, 'R'));
    }
    case Ast::FN:
    {
      std::vector<Sym> A;
      for (size_t i = 0; i < n->kids.size(); i++) { SV v = sev(n->kids[i]); A.push_back(Num(x, v)); }
      const std::string &f = n->s; const Sym &a = A[0];
      if (f == "SUM") return SVs(Add(x, a, A[1]));
      if (f == "DIFFERENCE") return SVs(Sub(x, a, A[1]));
      if (f == "PRODUCT") return SVs(Mul(x, a, A[1]));
      if (f == "QUOTIENT") return SVs(Div(x, a, A[1]));
      if (f == "TANF") { Sym h = Div(x, A[1], C(2)); Sym t = TAN(x, h); return SVs(Mul(x, a, t)); }
      if (f == "TWICE") return SVs(Mul(x, C(2), a));
      if (f == "HALF") return SVs(Div(x, a, C(2)));
      if (f == "NEGATE") return SVs(Neg(x, a));
      if (f == "SIN") return SVs(SIN(x, a));
      if (f == "COS") return SVs(COS(x, a));
      if (f == "TAN") return SVs(TAN(x, a));
      if (f == "ASIN" || f == "ACOS")
      {
        if (a.v < -1 || a.v > 1) throw EvalError("math domain error");
        double v = Degrees(f == "ASIN" ? std::asin(a.v) : std::acos(a.v));
        return SVs(IsC(a) ? C(v) : Wrap(x, S(v, (f == "ASIN" ? "asin(" : "acos(") + a.t + ") / 1deg", 3)));
      }
      if (f == "ATAN") { double v = Degrees(std::atan(a.v)); return SVs(IsC(a) ? C(v) : Wrap(x, S(v, "atan(" + a.t + ") / 1deg", 3))); }
      if (f == "SQRT") return SVs(SQRT(x, a));
      if (f == "ABS") return SVs(ABS(x, a));
      if (f == "INT") return SVs(IsC(a) ? C(std::trunc(a.v)) : Fn(x, "int", a, std::trunc(a.v)));
      if (f == "NINT") return SVs(IsC(a) ? C(PyRound(a.v)) : Fn(x, "round", a, PyRound(a.v)));
      if (f == "POW")
      {
        double v = std::pow(a.v, A[1].v);
        if (IsC(a) && IsC(A[1])) return SVs(C(v));
        return SVs(Wrap(x, S(v, Par(a, 5) + " ** " + Par(A[1], 5), 4)));
      }
      if (f == "ATANT")
      {
        double v = Degrees(std::atan2(a.v, A[1].v));
        return SVs((IsC(a) && IsC(A[1])) ? C(v) : Wrap(x, S(v, "atan2(" + a.t + ", " + A[1].t + ") / 1deg", 3)));
      }
      if (f == "MAX") return SVs(MAX(x, a, A[1]));
      if (f == "MIN") return SVs(MIN(x, a, A[1]));
      break;
    }
    }
    throw EvalError("bad node");
  }

  Sym snum(const std::string *attr, const double *dflt)
  {
    if (!attr) { if (!dflt) throw EvalError("missing value"); return C(*dflt); }
    SV v = sev(AstOf(*attr));
    if (v.k == SV::BOOL) return C(v.b ? 1.0 : 0.0);
    if (v.k == SV::SBOOL) throw EvalError("boolean used as number");
    return Num(x, v);
  }
  Sym snum(const Node &n, const char *k, double d) { return snum(n.get(k), &d); }
  Sym snum(const Node &n, const char *k) { return snum(n.get(k), NULL); }

  // vectors (component order 0,1,2 as the python tuple comprehensions)
  Vec vconst(double a, double b, double cc) { Vec r; r.c[0] = C(a); r.c[1] = C(b); r.c[2] = C(cc); return r; }
  Vec vadd(const Vec &a, const Vec &b) { Vec r; for (int i = 0; i < 3; i++) r.c[i] = Add(x, a.c[i], b.c[i]); return r; }
  Vec vsub(const Vec &a, const Vec &b) { Vec r; for (int i = 0; i < 3; i++) r.c[i] = Sub(x, a.c[i], b.c[i]); return r; }
  Vec vmul(const Vec &a, const Sym &s) { Vec r; for (int i = 0; i < 3; i++) r.c[i] = Mul(x, a.c[i], s); return r; }
  Vec vneg(const Vec &a) { Vec r; for (int i = 0; i < 3; i++) r.c[i] = Neg(x, a.c[i]); return r; }
  Sym vdot(const Vec &a, const Vec &b)
  {
    Sym m0 = Mul(x, a.c[0], b.c[0]); Sym m1 = Mul(x, a.c[1], b.c[1]); Sym s01 = Add(x, m0, m1);
    Sym m2 = Mul(x, a.c[2], b.c[2]); return Add(x, s01, m2);
  }
  Vec vcross(const Vec &a, const Vec &b)
  {
    Vec r;
    { Sym p = Mul(x, a.c[1], b.c[2]); Sym q = Mul(x, a.c[2], b.c[1]); r.c[0] = Sub(x, p, q); }
    { Sym p = Mul(x, a.c[2], b.c[0]); Sym q = Mul(x, a.c[0], b.c[2]); r.c[1] = Sub(x, p, q); }
    { Sym p = Mul(x, a.c[0], b.c[1]); Sym q = Mul(x, a.c[1], b.c[0]); r.c[2] = Sub(x, p, q); }
    return r;
  }
  static double nrm(const Vec &a) { return std::sqrt(a.c[0].v * a.c[0].v + a.c[1].v * a.c[1].v + a.c[2].v * a.c[2].v); }
  Sym vlen(const Vec &a) { Sym d = vdot(a, a); return SQRT(x, d); }
  Vec vunit(const Vec &a)
  {
    if (IsC(a.c[0]) && IsC(a.c[1]) && IsC(a.c[2]))
    {
      double l = nrm(a); if (l < 1e-12) throw EvalError("zero-length direction");
      Vec r; for (int i = 0; i < 3; i++) r.c[i] = C(a.c[i].v / l); return r;
    }
    double l = nrm(a); if (l < 1e-12) throw EvalError("zero-length direction");
    Sym ln = vlen(a); Sym L = x.var(ln);
    Vec r; for (int i = 0; i < 3; i++) r.c[i] = Div(x, a.c[i], L); return r;
  }
  Vec vperp(const Vec &a)
  {
    bool z = std::fabs(a.c[2].v) < 0.9;
    x.strct.push_back(z ? "perp0" : "perp1");
    Vec t = z ? vconst(0, 0, 1) : vconst(1, 0, 0);
    Vec cr = vcross(t, a); return vunit(cr);
  }
  Sym svar(const Sym &a, const std::string &name) { return IsRef(a) ? a : x.var(a, name); }
  Vec vvar(const Vec &a, const std::string &base)
  {
    Vec r; static const char *L[] = { "_X", "_Y", "_Z" };
    for (int i = 0; i < 3; i++) r.c[i] = IsRef(a.c[i]) ? a.c[i] : x.var(a.c[i], base + L[i]);
    return r;
  }

  struct Pt { Vec pos, dir; std::string conn; double bore; };
  std::map<int, Pt> ppts; std::vector<int> order;

  // sdir -> origin (optional) + unit direction
  bool sdir(const DirAstP &d, Vec &origin, Vec &dir)
  {
    if (d->k == DirAst::ERR) throw EvalError(d->err);
    if (d->k == DirAst::FT)
    {
      if (!ppts.count(d->a) || !ppts.count(d->b)) { char m[96]; snprintf(m, sizeof m, "P-point %d/%d not defined", d->a, d->b); throw EvalError(m); }
      Vec v = vsub(ppts[d->b].pos, ppts[d->a].pos);
      if (nrm(v) < 1e-9) throw Degenerate("FROM/TO points coincide");
      origin = ppts[d->a].pos; dir = vunit(v); return true;
    }
    if (d->k == DirAst::PP)
    {
      if (!ppts.count(d->a)) { char m[64]; snprintf(m, sizeof m, "P%d not defined", d->a); throw EvalError(m); }
      origin = ppts[d->a].pos; dir = d->neg ? vneg(ppts[d->a].dir) : ppts[d->a].dir; return true;
    }
    std::vector<Vec> axes;
    for (size_t i = 0; i < d->axes.size(); i++) { V3 a = Vmul(AxisVec(d->axes[i].second), (double)d->axes[i].first); axes.push_back(vconst(a.x, a.y, a.z)); }
    Vec dv = axes[0];
    for (size_t k = 0; k < d->angles.size(); k++)
    {
      SV av = sev(d->angles[k]); Sym a = Num(x, av);
      Sym ca = COS(x, a); Vec p = vmul(dv, ca);
      Sym sa = SIN(x, a); Vec q = vmul(axes[k + 1], sa);
      dv = vadd(p, q);
    }
    dir = vunit(dv); return false;
  }
  bool sdirOf(const Node &n, const char *key, const char *dflt, Vec &o, Vec &d)
  {
    const std::string *t = n.get(key);
    return sdir(DirOf(t ? *t : std::string(dflt)), o, d);
  }
  Vec dirOnly(const std::string &text) { Vec o, d; sdir(DirOf(text), o, d); return d; }

  // ---------------------------------------------------------------- P-points
  std::vector<std::string> sppoints(const NodeP &pt)
  {
    std::vector<NodeP> pending; if (pt) pending = pt->kids;
    std::vector<std::pair<NodeP, std::string> > rest;
    for (int it = 0; it < 4; it++)
    {
      rest.clear();
      for (size_t q = 0; q < pending.size(); q++)
      {
        const Node &n = *pending[q];
        X::Mark mk = x.mark();
        try
        {
          int numb = (int)EvalNum(n.get("NUMB"), c, NULL);
          Vec pos, d, o;
          if (n.type == "PTAXIS")
          {
            sdirOf(n, "PAXI", "Y", o, d);
            Sym ds = snum(n, "PDIS", 0.0); pos = vmul(d, ds);
          }
          else if (n.type == "PTCAR" || n.type == "PTMIX")
          {
            pos.c[0] = snum(n, "PX", 0.0); pos.c[1] = snum(n, "PY", 0.0); pos.c[2] = snum(n, "PZ", 0.0);
            sdirOf(n, n.type == "PTCAR" ? "PTCDI" : "PAXI", "X", o, d);
          }
          else if (n.type == "PTPOS")
          {
            const std::string *tp = n.get("PTCPOS"); std::string s = PyStrip(tp ? *tp : std::string());
            int k = -1;
            { std::vector<std::string> w = PySplit(s);
              bool ok = w.size() == 2 && w[0] == "PP" && !w[1].empty() && s.size() > 2 && PyIsSpace((unsigned char)s[2]);
              for (size_t z = 0; ok && z < w[1].size(); z++) if (!isdigit((unsigned char)w[1][z])) ok = false;
              if (ok) k = atoi(w[1].c_str()); }
            if (k < 0 || !ppts.count(k)) throw EvalError("PTCPOS not resolved yet");
            pos = ppts[k].pos;
            try { sdirOf(n, "PTCDI", "X", o, d); }
            catch (const Degenerate &) { d = ppts[k].dir; }
          }
          else continue;
          std::string conn = ConnOf(n, c);
          double bore = 0.0, zero = 0.0;
          try { bore = EvalNum(n.get("PBOR"), c, &zero); } catch (const EvalError &) { bore = 0.0; }
          char b[32]; snprintf(b, sizeof b, "P%d", numb);
          Vec pv = vvar(pos, b); Vec dvv = vvar(d, std::string(b) + "_D");
          Pt p; p.pos = pv; p.dir = dvv; p.conn = conn; p.bore = bore;
          ppts[numb] = p; order.push_back(numb);
        }
        catch (const EvalError &e) { x.rollback(mk); rest.push_back(std::make_pair(pending[q], e.msg)); }
      }
      if (rest.empty()) return std::vector<std::string>();
      if (rest.size() == pending.size()) break;
      pending.clear(); for (size_t q = 0; q < rest.size(); q++) pending.push_back(rest[q].first);
    }
    std::vector<std::string> errs;
    for (size_t q = 0; q < rest.size(); q++)
    { const std::string *nb = rest[q].first->get("NUMB"); errs.push_back(rest[q].first->type + " " + (nb ? *nb : std::string("None")) + ": " + rest[q].second); }
    return errs;
  }

  // ---------------------------------------------------------------- operations
  struct Op { std::string kind, id; bool neg, skip; std::vector<std::pair<std::string, std::string> > kv; std::string prim, why; };
  static std::string fmtv(const Sym &a) { return a.p == 9 ? a.t : "(" + a.t + ")"; }
  static std::string vtxt(const Vec &v) { return fmtv(v.c[0]) + "," + fmtv(v.c[1]) + "," + fmtv(v.c[2]); }
  static std::string ltxt(const std::vector<Vec> &l) { std::string s; for (size_t i = 0; i < l.size(); i++) { if (i) s += ";"; s += vtxt(l[i]); } return s; }
  static std::string stxt(const std::vector<Sym> &l) { std::string s; for (size_t i = 0; i < l.size(); i++) { if (i) s += ";"; s += fmtv(l[i]); } return s; }

  void torus(const Vec &pa, const Vec &da, const Vec &pb, const Vec &db, Vec &cc, Vec &axis, Vec &sa, Sym &sweep, Sym &R)
  {
    Vec n0 = vcross(da, db);
    if (nrm(n0) < 1e-9)
    {
      Vec w = vsub(pb, pa); double L = nrm(w);
      if (L < 1e-6) throw Degenerate("torus ends coincide");
      double dd = da.c[0].v * db.c[0].v + da.c[1].v * db.c[1].v + da.c[2].v * db.c[2].v;
      double wd = w.c[0].v * da.c[0].v + w.c[1].v * da.c[1].v + w.c[2].v * da.c[2].v;
      if (dd < 0 || std::fabs(wd) > 1e-3 * L) throw EvalError("torus end directions are parallel");
      x.strct.push_back("torusU");
      Vec s = vadd(pa, pb); cc = vmul(s, C(0.5));
      Vec t = vsub(pa, cc); sa = vunit(t);
      Vec cr = vcross(da, sa); axis = vunit(cr);
      sweep = C(180.0);
      Sym wl = vlen(w); Sym h = Div(x, wl, C(2)); R = x.var(h);
      return;
    }
    Vec n = vunit(n0);
    Vec t1 = vcross(n, da); Vec ua = vunit(t1);
    Vec t2 = vcross(n, db); Vec ub = vunit(t2);
    Vec w = vsub(pb, pa);
    Sym a11 = vdot(ua, ua); Sym d12 = vdot(ua, ub); Sym a12 = Neg(x, d12); Sym a22 = vdot(ub, ub);
    Sym b1 = vdot(w, ua); Sym d2 = vdot(w, ub); Sym b2 = Neg(x, d2);
    Sym m1 = Mul(x, a11, a22); Sym m2 = Mul(x, a12, a12); Sym det = Sub(x, m1, m2);
    if (std::fabs(det.v) < 1e-12) throw EvalError("torus axes do not intersect");
    Sym p1 = Mul(x, b1, a22); Sym p2 = Mul(x, a12, b2); Sym num = Sub(x, p1, p2); Sym q = Div(x, num, det); Sym s = x.var(q);
    Vec us = vmul(ua, s); cc = vadd(pa, us);
    double ra = std::sqrt((pa.c[0].v - cc.c[0].v) * (pa.c[0].v - cc.c[0].v) + (pa.c[1].v - cc.c[1].v) * (pa.c[1].v - cc.c[1].v) + (pa.c[2].v - cc.c[2].v) * (pa.c[2].v - cc.c[2].v));
    double rb = std::sqrt((pb.c[0].v - cc.c[0].v) * (pb.c[0].v - cc.c[0].v) + (pb.c[1].v - cc.c[1].v) * (pb.c[1].v - cc.c[1].v) + (pb.c[2].v - cc.c[2].v) * (pb.c[2].v - cc.c[2].v));
    if (ra < 1e-6) throw Degenerate("torus radius 0");
    double tol = 1e-3 * ra; if (tol < 0.5) tol = 0.5;
    if (std::fabs(ra - rb) > tol) { char m[128]; snprintf(m, sizeof m, "torus ends not equidistant (%.3f/%.3f)", ra, rb); throw EvalError(m); }
    x.strct.push_back("torus");
    Vec d0 = vsub(pa, cc); Sym rl = vlen(d0); R = x.var(rl);
    Vec d1 = vsub(pa, cc); sa = vunit(d1);
    Vec d3 = vsub(pb, cc); Vec sb = vunit(d3);
    Vec cr = vcross(sa, sb);
    if (nrm(cr) <= 1e-9) throw EvalError("torus sweep undefined");
    axis = vunit(cr);
    Sym dt = vdot(sa, sb); sweep = ACOSD(x, dt);
  }

  void buildOps(const NodeP &gm, std::vector<Op> &ops, std::vector<std::string> &errors)
  {
    if (!gm) return;
    for (size_t gi = 0; gi < gm->kids.size(); gi++)
    {
      const Node &g = *gm->kids[gi]; const std::string &t = g.type;
      X::Mark mk = x.mark();
      try
      {
        if (t == "LINE") { Op o; o.skip = true; o.neg = false; o.prim = t; o.why = "drawing symbol line"; ops.push_back(o); continue; }
        if (!IsSolid(g)) { Op o; o.skip = true; o.neg = false; o.prim = t; o.why = "centreline / non-obstruction marker"; ops.push_back(o); continue; }
        bool neg = !t.empty() && t[0] == 'N' && t != "NULL";
        std::string bt = neg ? t.substr(1) : t;
        char fb[32]; snprintf(fb, sizeof fb, "F%d", (int)gi + 1); std::string fid = fb;
        Op op; op.skip = false; op.neg = neg; op.id = fid;
        Vec zero3 = vconst(0, 0, 0);
        if (bt == "SCYLINDER" || bt == "LCYLINDER")
        {
          Vec o, d; if (!sdirOf(g, "PAXI", "Z", o, d)) o = zero3;
          Vec base; Sym L;
          if (bt == "SCYLINDER")
          {
            Sym dist = snum(g, "PDIS", 0.0); Sym h = snum(g, "PHEI");
            if (!IsC(h) || h.v < 0)
            {
              Sym mn = MIN(x, h, C(0.0)); Sym sm = Add(x, dist, mn); Vec dm = vmul(d, sm); base = vadd(o, dm);
              L = ABS(x, h);
            }
            else { Vec dm = vmul(d, dist); base = vadd(o, dm); L = h; }
          }
          else
          {
            Sym b = snum(g, "PBDI", 0.0); Sym tt = snum(g, "PTDI");
            Sym mn = MIN(x, b, tt); Vec dm = vmul(d, mn); base = vadd(o, dm);
            Sym df = Sub(x, tt, b); L = ABS(x, df);
          }
          Sym dia = snum(g, "PDIA"); Sym r = Div(x, dia, C(2));
          Vec cv = vvar(base, fid + "_C"); Vec nv = vvar(d, fid + "_N"); Sym rv = svar(r, fid + "_R"); Sym lv = svar(L, fid + "_L");
          op.kind = "PAD"; op.kv.push_back(std::make_pair("prof", "CIRCLE")); op.kv.push_back(std::make_pair("c", vtxt(cv)));
          op.kv.push_back(std::make_pair("n", vtxt(nv))); op.kv.push_back(std::make_pair("r", fmtv(rv))); op.kv.push_back(std::make_pair("len", fmtv(lv)));
        }
        else if (bt == "LSNOUT")
        {
          Vec o, d; if (!sdirOf(g, "PAAX", "Z", o, d)) o = zero3;
          Sym b = snum(g, "PBDI", 0.0); Sym tt = snum(g, "PTDI");
          Sym bdm = snum(g, "PBDM"); Sym rb = Div(x, bdm, C(2));
          Sym tdm = snum(g, "PTDM"); Sym rt = Div(x, tdm, C(2));
          Sym off = snum(g, "POFF", 0.0);
          Vec bdir;
          if (g.get("PBAX")) bdir = dirOnly(*g.get("PBAX")); else bdir = vperp(d);
          { Sym dt = vdot(bdir, d); Vec dm = vmul(d, dt); Vec sv = vsub(bdir, dm); bdir = vunit(sv); }
          Vec c0, c1;
          { Vec dm = vmul(d, b); c0 = vadd(o, dm); }
          { Vec dm = vmul(d, tt); Vec s1 = vadd(o, dm); Vec bo = vmul(bdir, off); c1 = vadd(s1, bo); }
          c0 = vvar(c0, fid + "_C0"); c1 = vvar(c1, fid + "_C1");
          rb = svar(rb, fid + "_R0"); rt = svar(rt, fid + "_R1");
          Vec nd = vvar(d, fid + "_N");
          if (IsC(off) && off.v == 0)
          {
            Vec u = vvar(bdir, fid + "_U");
            std::vector<Vec> pts; pts.push_back(c0);
            { Vec m = vmul(u, rb); pts.push_back(vadd(c0, m)); }
            { Vec m = vmul(u, rt); pts.push_back(vadd(c1, m)); }
            pts.push_back(c1);
            for (size_t i = 0; i < pts.size(); i++) { char q[16]; snprintf(q, sizeof q, "_Q%d", (int)i); pts[i] = vvar(pts[i], fid + q); }
            Vec cr = vcross(nd, u); Vec pn = vvar(cr, fid + "_PN");
            op.kind = "SHAFT";
            op.kv.push_back(std::make_pair("prof", "POLY")); op.kv.push_back(std::make_pair("pts", ltxt(pts))); op.kv.push_back(std::make_pair("n", vtxt(pn)));
            op.kv.push_back(std::make_pair("ax_o", vtxt(c0))); op.kv.push_back(std::make_pair("ax_d", vtxt(nd))); op.kv.push_back(std::make_pair("ang", fmtv(C(360.0))));
            op.kv.push_back(std::make_pair("shape", "SNOUT")); op.kv.push_back(std::make_pair("r0", fmtv(rb))); op.kv.push_back(std::make_pair("r1", fmtv(rt)));
          }
          else
          {
            op.kind = "LOFT";
            op.kv.push_back(std::make_pair("c0", vtxt(c0))); op.kv.push_back(std::make_pair("c1", vtxt(c1))); op.kv.push_back(std::make_pair("n", vtxt(nd)));
            op.kv.push_back(std::make_pair("r0", fmtv(rb))); op.kv.push_back(std::make_pair("r1", fmtv(rt))); op.kv.push_back(std::make_pair("shape", "SNOUT"));
          }
        }
        else if (bt == "SCTORUS" || bt == "SRTORUS")
        {
          Vec oa, da, ob, db;
          if (!sdirOf(g, "PAAX", "Z", oa, da)) oa = zero3;
          if (!sdirOf(g, "PBAX", "Z", ob, db)) ob = zero3;
          Vec cc, ax, st; Sym sw, R;
          torus(oa, da, ob, db, cc, ax, st, sw, R);
          cc = vvar(cc, fid + "_C"); ax = vvar(ax, fid + "_A"); st = vvar(st, fid + "_S");
          sw = svar(sw, fid + "_ANG");
          Vec pa; { Vec m = vmul(st, R); Vec s = vadd(cc, m); pa = vvar(s, fid + "_P"); }
          Vec tn; { Vec cr = vcross(ax, st); tn = vvar(cr, fid + "_N"); }
          op.kind = "SHAFT";
          if (bt == "SCTORUS")
          {
            Sym dia = snum(g, "PDIA"); Sym r = Div(x, dia, C(2)); r = svar(r, fid + "_R");
            op.kv.push_back(std::make_pair("prof", "CIRCLE")); op.kv.push_back(std::make_pair("c", vtxt(pa))); op.kv.push_back(std::make_pair("n", vtxt(tn)));
            op.kv.push_back(std::make_pair("r", fmtv(r))); op.kv.push_back(std::make_pair("ax_o", vtxt(cc))); op.kv.push_back(std::make_pair("ax_d", vtxt(ax)));
            op.kv.push_back(std::make_pair("ang", fmtv(sw))); op.kv.push_back(std::make_pair("shape", "CTORUS")); op.kv.push_back(std::make_pair("R", fmtv(R)));
            op.kv.push_back(std::make_pair("st", vtxt(st)));
          }
          else
          {
            Sym wv = snum(g, "PDIA"); Sym hv = snum(g, "PHEI");
            Sym hw = Div(x, wv, C(2)); Sym hh = Div(x, hv, C(2));
            std::vector<Vec> pts;
            for (int i = 0; i < 4; i++)
            {
              Sym sx, sz;
              if (i == 0) { sx = Neg(x, hw); sz = Neg(x, hh); }
              else if (i == 1) { sx = hw; sz = Neg(x, hh); }
              else if (i == 2) { sx = hw; sz = hh; }
              else { sx = Neg(x, hw); sz = hh; }
              (void)0; pts.push_back(Vec()); pts.back().c[0] = sx; pts.back().c[1] = sz;     // keep (sx, sz) pairs first: python builds the tuple of pairs before the list
            }
            std::vector<Vec> pp;
            for (int i = 0; i < 4; i++)
            {
              Vec m1 = vmul(st, pts[i].c[0]); Vec s1 = vadd(pa, m1); Vec m2 = vmul(ax, pts[i].c[1]); pp.push_back(vadd(s1, m2));
            }
            for (size_t i = 0; i < pp.size(); i++) { char q[16]; snprintf(q, sizeof q, "_Q%d", (int)i); pp[i] = vvar(pp[i], fid + q); }
            Sym wvv = svar(wv, fid + "_W"); Sym hvv = svar(hv, fid + "_H");
            op.kv.push_back(std::make_pair("prof", "POLY")); op.kv.push_back(std::make_pair("pts", ltxt(pp))); op.kv.push_back(std::make_pair("n", vtxt(tn)));
            op.kv.push_back(std::make_pair("ax_o", vtxt(cc))); op.kv.push_back(std::make_pair("ax_d", vtxt(ax))); op.kv.push_back(std::make_pair("ang", fmtv(sw)));
            op.kv.push_back(std::make_pair("shape", "RTORUS")); op.kv.push_back(std::make_pair("R", fmtv(R))); op.kv.push_back(std::make_pair("st", vtxt(st)));
            op.kv.push_back(std::make_pair("w", fmtv(wvv))); op.kv.push_back(std::make_pair("hh", fmtv(hvv)));
          }
        }
        else if (bt == "SDSH" || bt == "SSPHERE")
        {
          Vec o, d; if (!sdirOf(g, "PAXI", "Z", o, d)) o = zero3;
          Vec base; { Sym ds = snum(g, "PDIS", 0.0); Vec m = vmul(d, ds); base = vadd(o, m); }
          Sym dia = snum(g, "PDIA"); Sym rad = Div(x, dia, C(2));
          if (bt == "SSPHERE")
          {
            Vec cv = vvar(base, fid + "_C"); Vec nv = vconst(0, 0, 1); Sym rv = svar(rad, fid + "_R");
            op.kind = "SPHERE";
            op.kv.push_back(std::make_pair("c", vtxt(cv))); op.kv.push_back(std::make_pair("n", vtxt(nv))); op.kv.push_back(std::make_pair("r", fmtv(rv)));
            op.kv.push_back(std::make_pair("lat0", fmtv(C(-90.0)))); op.kv.push_back(std::make_pair("lat1", fmtv(C(90.0)))); op.kv.push_back(std::make_pair("shape", "SPHERE"));
          }
          else
          {
            Sym h = snum(g, "PHEI"); Sym kr = snum(g, "PRAD", 0.0);
            if (h.v < 0 || !IsC(h))
            {
              Sym sg;
              if (!IsC(h)) { Sym ah = ABS(x, h); sg = Div(x, h, ah); } else sg = C(h.v < 0 ? -1.0 : 1.0);
              d = vmul(d, sg); h = ABS(x, h);
            }
            if (h.v <= 1e-9) throw Degenerate("dish height 0");
            Sym Rs; { Sym r2 = Mul(x, rad, rad); Sym h2 = Mul(x, h, h); Sym s2 = Add(x, r2, h2); Sym th = Mul(x, C(2), h); Sym q = Div(x, s2, th); Rs = x.var(q, fid + "_RS"); }
            Vec cen; { Sym hr = Sub(x, h, Rs); Vec m = vmul(d, hr); Vec s = vadd(base, m); cen = vvar(s, fid + "_C"); }
            Sym lat0; { Sym rh = Sub(x, Rs, h); Sym q = Div(x, rh, Rs); Sym ac = ACOSD(x, q); Sym l = Sub(x, C(90.0), ac); lat0 = x.var(l, fid + "_LAT"); }
            Vec nv = vvar(d, fid + "_N"); Vec bv = vvar(base, fid + "_B"); Sym hv = svar(h, fid + "_H"); Sym av = svar(rad, fid + "_A");
            op.kind = "SPHERE";
            op.kv.push_back(std::make_pair("c", vtxt(cen))); op.kv.push_back(std::make_pair("n", vtxt(nv))); op.kv.push_back(std::make_pair("r", fmtv(Rs)));
            op.kv.push_back(std::make_pair("lat0", fmtv(lat0))); op.kv.push_back(std::make_pair("lat1", fmtv(C(90.0)))); op.kv.push_back(std::make_pair("shape", "DISH"));
            op.kv.push_back(std::make_pair("base", vtxt(bv))); op.kv.push_back(std::make_pair("h", fmtv(hv))); op.kv.push_back(std::make_pair("a", fmtv(av)));
            if (kr.v > 0) x.strct.push_back("dishKnuckle");
          }
        }
        else if (bt == "SBOX")
        {
          Sym cx = snum(g, "PX", 0.0); Sym cy = snum(g, "PY", 0.0); Sym cz = snum(g, "PZ", 0.0);
          Sym lx; { Sym v = snum(g, "PXLE"); lx = ABS(x, v); }
          Sym ly; { Sym v = snum(g, "PYLE"); ly = ABS(x, v); }
          Sym lz; { Sym v = snum(g, "PZLE"); lz = ABS(x, v); }
          Sym hx = Div(x, lx, C(2)); Sym hy = Div(x, ly, C(2)); Sym hz = Div(x, lz, C(2));
          Sym z0 = Sub(x, cz, hz);
          // python: ((neg(hx), neg(hy)), (hx, neg(hy)), (hx, hy), (neg(hx), hy)) built first, then the points
          Sym s00 = Neg(x, hx), s01 = Neg(x, hy), s11 = Neg(x, hy), s30 = Neg(x, hx);
          Sym sxs[4] = { s00, hx, hx, s30 }, sys[4] = { s01, s11, hy, hy };
          std::vector<Vec> pts;
          for (int i = 0; i < 4; i++) { Vec p; p.c[0] = Add(x, cx, sxs[i]); p.c[1] = Add(x, cy, sys[i]); p.c[2] = z0; pts.push_back(p); }
          for (size_t i = 0; i < pts.size(); i++) { char q[16]; snprintf(q, sizeof q, "_Q%d", (int)i); pts[i] = vvar(pts[i], fid + q); }
          Vec nv = vconst(0, 0, 1); Sym lv = svar(lz, fid + "_L");
          op.kind = "PAD";
          op.kv.push_back(std::make_pair("prof", "POLY")); op.kv.push_back(std::make_pair("pts", ltxt(pts))); op.kv.push_back(std::make_pair("n", vtxt(nv)));
          op.kv.push_back(std::make_pair("len", fmtv(lv))); op.kv.push_back(std::make_pair("shape", "BOX"));
        }
        else if (bt == "LPYRAMID")
        {
          Vec o, Av; if (!sdirOf(g, "PAAX", "Z", o, Av)) o = zero3;
          Vec B; if (g.get("PBAX")) B = dirOnly(*g.get("PBAX")); else B = vperp(Av);
          { Sym dt = vdot(B, Av); Vec m = vmul(Av, dt); Vec s = vsub(B, m); B = vunit(s); }
          Vec Cv; if (g.get("PCAX")) Cv = dirOnly(*g.get("PCAX")); else Cv = vcross(Av, B);
          { Sym d1 = vdot(Cv, Av); Vec m1 = vmul(Av, d1); Vec s1 = vsub(Cv, m1); Sym d2 = vdot(Cv, B); Vec m2 = vmul(B, d2); Vec s2 = vsub(s1, m2); Cv = vunit(s2); }
          static const char *K[] = { "PBDI", "PTDI", "PBBT", "PCBT", "PBTP", "PCTP", "PBOF", "PCOF" };
          Sym v[8]; for (int k = 0; k < 8; k++) v[k] = snum(g, K[k], 0.0);
          Vec cb; { Vec m = vmul(Av, v[0]); cb = vadd(o, m); }
          Vec ct; { Vec m = vmul(Av, v[1]); Vec s = vadd(o, m); Vec m2 = vmul(B, v[6]); Vec s2 = vadd(s, m2); Vec m3 = vmul(Cv, v[7]); ct = vadd(s2, m3); }
          std::vector<Vec> lo = rect(cb, v[2], v[3], fid, "L", B, Cv);
          std::vector<Vec> hi = rect(ct, v[4], v[5], fid, "H", B, Cv);
          Vec nv = vvar(Av, fid + "_N");
          op.kind = "LOFT";
          op.kv.push_back(std::make_pair("prof", "POLY")); op.kv.push_back(std::make_pair("lo", ltxt(lo))); op.kv.push_back(std::make_pair("hi", ltxt(hi)));
          op.kv.push_back(std::make_pair("n", vtxt(nv))); op.kv.push_back(std::make_pair("shape", "PYR"));
        }
        else if (bt == "SEXTRUSION" || bt == "SREVOLUTION")
        {
          Vec org; org.c[0] = snum(g, "PX", 0.0); org.c[1] = snum(g, "PY", 0.0); org.c[2] = snum(g, "PZ", 0.0);
          Vec o, Z; sdirOf(g, "PAAX", "Z", o, Z);
          Vec Xv; if (g.get("PBAX")) Xv = dirOnly(*g.get("PBAX")); else Xv = vperp(Z);
          { Sym dt = vdot(Xv, Z); Vec m = vmul(Z, dt); Xv = vsub(Xv, m); }
          if (nrm(Xv) > 1e-9) Xv = vunit(Xv); else Xv = vperp(Z);
          const Node *loop = NULL;
          for (size_t i = 0; i < g.kids.size(); i++) if (g.kids[i]->type == "SLOOP") { loop = g.kids[i].get(); break; }
          if (!loop) throw EvalError("no SLOOP");
          std::vector<Sym> px, py, pr;
          for (size_t i = 0; i < loop->kids.size(); i++)
          {
            const Node &vt = *loop->kids[i]; if (vt.type != "SVERTEX") continue;
            Sym a1 = snum(vt, "PX", 0.0); Sym a2 = snum(vt, "PY", 0.0); Sym a3 = snum(vt, "PRAD", 0.0);
            px.push_back(a1); py.push_back(a2); pr.push_back(a3);
          }
          if (px.size() < 3) throw EvalError("profile with < 3 vertices");
          Z = vvar(Z, fid + "_Z"); Xv = vvar(Xv, fid + "_X");
          if (bt == "SEXTRUSION")
          {
            Sym h = snum(g, "PHEI");
            if (h.v < 0 || !IsC(h)) { Sym mn = MIN(x, h, C(0.0)); Vec m = vmul(Z, mn); org = vadd(org, m); h = ABS(x, h); }
            Vec Y; { Vec cr = vcross(Z, Xv); Y = vvar(cr, fid + "_Y"); }
            std::vector<Vec> pts;
            for (size_t i = 0; i < px.size(); i++)
            {
              Vec m1 = vmul(Xv, px[i]); Vec m2 = vmul(Y, py[i]); Vec s = vadd(m1, m2); Vec p = vadd(org, s);
              char q[16]; snprintf(q, sizeof q, "_Q%d", (int)i); pts.push_back(vvar(p, fid + q));
            }
            std::vector<Sym> rads;
            for (size_t i = 0; i < pr.size(); i++) { char q[16]; snprintf(q, sizeof q, "_RAD%d", (int)i); rads.push_back(svar(pr[i], fid + q)); }
            Sym lv = svar(h, fid + "_L"); Vec ov = vvar(org, fid + "_O");
            op.kind = "PAD";
            op.kv.push_back(std::make_pair("prof", "POLY")); op.kv.push_back(std::make_pair("pts", ltxt(pts))); op.kv.push_back(std::make_pair("rads", stxt(rads)));
            op.kv.push_back(std::make_pair("n", vtxt(Z))); op.kv.push_back(std::make_pair("len", fmtv(lv))); op.kv.push_back(std::make_pair("shape", "EXTR"));
            op.kv.push_back(std::make_pair("o", vtxt(ov))); op.kv.push_back(std::make_pair("X", vtxt(Xv)));
          }
          else
          {
            std::vector<Vec> pts;
            for (size_t i = 0; i < px.size(); i++)
            {
              Vec m1 = vmul(Xv, px[i]); Vec m2 = vmul(Z, py[i]); Vec s = vadd(m1, m2); Vec p = vadd(org, s);
              char q[16]; snprintf(q, sizeof q, "_Q%d", (int)i); pts.push_back(vvar(p, fid + q));
            }
            std::vector<Sym> rads;
            for (size_t i = 0; i < pr.size(); i++) { char q[16]; snprintf(q, sizeof q, "_RAD%d", (int)i); rads.push_back(svar(pr[i], fid + q)); }
            Sym ang = snum(g, "PANG", 360.0);
            Vec pn; { Vec cr = vcross(Z, Xv); pn = vvar(cr, fid + "_PN"); }
            Vec ov = vvar(org, fid + "_O"); Sym av = svar(ang, fid + "_ANG");
            op.kind = "SHAFT";
            op.kv.push_back(std::make_pair("prof", "POLY")); op.kv.push_back(std::make_pair("pts", ltxt(pts))); op.kv.push_back(std::make_pair("rads", stxt(rads)));
            op.kv.push_back(std::make_pair("n", vtxt(pn))); op.kv.push_back(std::make_pair("ax_o", vtxt(ov))); op.kv.push_back(std::make_pair("ax_d", vtxt(Z)));
            op.kv.push_back(std::make_pair("ang", fmtv(av))); op.kv.push_back(std::make_pair("shape", "REV")); op.kv.push_back(std::make_pair("X", vtxt(Xv)));
          }
        }
        else { errors.push_back(t + ": primitive not supported"); continue; }
        ops.push_back(op);
      }
      catch (const Degenerate &e)
      {
        x.rollback(mk);
        Op o; o.skip = true; o.neg = false; o.prim = t; o.why = "zero size (" + e.msg + ")"; ops.push_back(o);
      }
      catch (const EvalError &e) { x.rollback(mk); errors.push_back(t + ": " + e.msg); }
    }
  }
  std::vector<Vec> rect(const Vec &cn, const Sym &bl, const Sym &cl, const std::string &fid, const char *tag, const Vec &B, const Vec &Cv)
  {
    Sym hb = Div(x, bl, C(2)); Sym hc = Div(x, cl, C(2));
    // python builds the 4 (sb, sc) pairs inside enumerate(...) before the comprehension body runs
    Sym a0 = Neg(x, hb), b0 = Neg(x, hc), b1 = Neg(x, hc), a3 = Neg(x, hb);
    Sym sb[4] = { a0, hb, hb, a3 }, sc[4] = { b0, b1, hc, hc };
    std::vector<Vec> out;
    for (int i = 0; i < 4; i++)
    {
      Vec m1 = vmul(B, sb[i]); Vec s1 = vadd(cn, m1); Vec m2 = vmul(Cv, sc[i]); Vec s2 = vadd(s1, m2);
      char q[16]; snprintf(q, sizeof q, "_%s%d", tag, i); out.push_back(vvar(s2, fid + q));
    }
    return out;
  }
};

} // anonymous namespace

// ------------------------------------------------------------------ driver
static std::string GtypBuild(const Node &sc, const Node &cat)
{
  const std::string *s = sc.get("GTYP"); if (s && !s->empty()) return *s;
  const std::string *c = cat.get("GTYP"); if (c && !c->empty()) return *c;
  return "";
}
static NodeP SetRefB(const Catalogue &iCat, const std::string &sc, const char *key, const std::map<std::string, NodeP> &sets)
{
  const std::string *r = OldGet(iCat, sc, key);
  if (!r || r->empty()) return NodeP();
  size_t p = r->find(' ');
  std::string name = PyStrip(p == std::string::npos ? *r : r->substr(p + 1));
  std::map<std::string, NodeP>::const_iterator it = sets.find(name);
  return it == sets.end() ? NodeP() : it->second;
}

static void CompileRow(const Catalogue &iCat, const Cat &cat, const Node &sc, const std::map<std::string, NodeP> &sb, BuildRow &o)
{
  o.category = cat.cat->name; o.name = sc.name; o.gtyp = GtypBuild(sc, *cat.cat);
  const std::string *pa = sc.get("PARA");
  Ctx c; c.para = ParaValues(pa ? *pa : std::string()); c.design = DefaultDesign(cat.texts, c.para);
  NodeP pt = SetRefB(iCat, sc.name, "PTRE", sb), gm = SetRefB(iCat, sc.name, "GMRE", sb), dt = SetRefB(iCat, sc.name, "DTRE", sb);
  if (dt && dt->type == "DTSET") c.rpro = RproOf(dt);
  Comp cp(c);
  std::vector<std::string> errs;
  if (!pt) errs.push_back("PTSET not found");
  if (!gm) errs.push_back("GMSET not found");
  std::vector<std::string> e1; if (pt) e1 = cp.sppoints(pt);
  std::vector<Comp::Op> ops; std::vector<std::string> e2;
  if (gm) cp.buildOps(gm, ops, e2);
  errs.insert(errs.end(), e1.begin(), e1.end()); errs.insert(errs.end(), e2.begin(), e2.end());

  std::vector<std::string> &L = o.lines; L.clear();
  L.push_back("BUILD 1");
  L.push_back("COMP " + o.name + " " + o.category + " " + o.gtyp);
  for (size_t k = 0; k < c.para.size(); k++)
  {
    char b[32]; snprintf(b, sizeof b, "PARAM PARA%d ", (int)k + 1);
    L.push_back(std::string(b) + (c.para[k].k == Val::STR ? "STRING " + c.para[k].s : "REAL " + PyG10(c.para[k].d)));
  }
  L.push_back("PARAM ANGL REAL " + PyG10(c.design.angl));
  L.push_back("PARAM DDRADIUS REAL " + PyG10(c.design.radi));
  for (std::set<int>::const_iterator it = cp.x.usedIpar.begin(); it != cp.x.usedIpar.end(); ++it) { char b[48]; snprintf(b, sizeof b, "PARAM IPAR%d REAL 0", *it); L.push_back(b); }
  for (size_t k = 0; k < cp.x.vars.size(); k++)
  {
    const X::Var &v = cp.x.vars[k];
    L.push_back("VAR " + v.name + " " + std::string(1, v.kind) + " " + PyF(v.v, 6) + " " + v.t);
  }
  for (size_t k = 0; k < cp.order.size(); k++)
  {
    const Comp::Pt &p = cp.ppts[cp.order[k]]; char b[32]; snprintf(b, sizeof b, "AXIS P%d ", cp.order[k]);
    L.push_back(std::string(b) + (p.conn.empty() ? std::string("-") : p.conn) + " " + PyG10(p.bore) + " " + Comp::vtxt(p.pos) + " " + Comp::vtxt(p.dir));
  }
  for (size_t k = 0; k < ops.size(); k++)
  {
    const Comp::Op &op = ops[k];
    if (op.skip) { L.push_back("SKIP " + op.prim + " " + op.why); continue; }
    std::string s = "OP " + op.kind + " " + op.id + " " + (op.neg ? "1" : "0") + " ";
    for (size_t q = 0; q < op.kv.size(); q++) { if (q) s += " "; s += op.kv[q].first + "=" + op.kv[q].second; }
    L.push_back(s);
  }
  for (size_t k = 0; k < errs.size(); k++) L.push_back("ERROR " + errs[k]);
  L.push_back("END");
  o.nErrors = (int)errs.size();
}

void BuildAll(const Catalogue &iCat, std::vector<BuildRow> &oRows)
{
  std::vector<Cat> cats; std::map<std::string, NodeP> sp, sb;
  Categories(iCat, cats, sp, sb);
  for (size_t ci = 0; ci < cats.size(); ci++)
    for (size_t ri = 0; ri < cats[ci].rows.size(); ri++)
    { BuildRow r; CompileRow(iCat, cats[ci], *cats[ci].rows[ri], sb, r); oRows.push_back(r); }
}
std::string DumpBuild(const std::vector<BuildRow> &iRows)
{
  std::string o;
  for (size_t i = 0; i < iRows.size(); i++) for (size_t k = 0; k < iRows[i].lines.size(); k++) { o += iRows[i].lines[k]; o += '\n'; }
  return Utf8FromLatin1(o);
}
void ListCategories(const Catalogue &iCat, std::vector<CategoryInfo> &oCats)
{
  std::vector<Cat> cats; std::map<std::string, NodeP> sp, sb;
  Categories(iCat, cats, sp, sb);
  for (size_t i = 0; i < cats.size(); i++)
  {
    CategoryInfo ci; ci.name = cats[i].cat->name; ci.file = cats[i].path; ci.texts = cats[i].texts;
    const std::string *g = cats[i].cat->get("GTYP"); ci.gtyp = g ? *g : std::string();
    for (size_t r = 0; r < cats[i].rows.size(); r++) ci.rows.push_back(cats[i].rows[r]->name);
    if (ci.gtyp.empty() && !cats[i].rows.empty()) { const std::string *rg = cats[i].rows[0]->get("GTYP"); if (rg) ci.gtyp = *rg; }
    oCats.push_back(ci);
  }
}
bool BuildOne(const Catalogue &iCat, const std::string &iCategory, const std::string &iRow, BuildRow &oRow)
{
  std::vector<Cat> cats; std::map<std::string, NodeP> sp, sb;
  Categories(iCat, cats, sp, sb);
  for (size_t ci = 0; ci < cats.size(); ci++)
  {
    if (cats[ci].cat->name != iCategory) continue;
    for (size_t ri = 0; ri < cats[ci].rows.size(); ri++)
      if (cats[ci].rows[ri]->name == iRow) { CompileRow(iCat, cats[ci], *cats[ci].rows[ri], sb, oRow); return true; }
  }
  return false;
}

} // namespace HWOCata
