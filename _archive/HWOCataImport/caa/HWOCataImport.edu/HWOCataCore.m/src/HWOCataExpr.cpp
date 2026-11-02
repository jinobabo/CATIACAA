// =====================================================================
// HWOCataExpr.cpp — DATAL expression tokenizer, AST parser, numeric evaluator, axis parser
//   port of paragon.py tokenize / AstParser / ev / dir_ast / eval_dir (v02)
// =====================================================================
#include "HWOCataInternal.h"
#include <cstdlib>
#include <cstring>

namespace HWOCata {

// ------------------------------------------------------------------ python value text
std::string PyStrVal(const Val &v)
{
  if (v.k == Val::STR) return v.s;
  if (v.k == Val::BOOL) return v.b ? "True" : "False";
  return PyRepr(v.d);
}
std::string PyReprVal(const Val &v) { return v.k == Val::STR ? PyReprStr(v.s) : PyStrVal(v); }
double NumOf(const Val &v)
{
  if (v.k == Val::STR)
  {
    double d; if (PyFloat(v.s, d)) return d;
    throw EvalError("non-numeric value " + PyReprStr(v.s));
  }
  if (v.k == Val::BOOL) return v.b ? 1.0 : 0.0;
  return v.d;
}
bool Truthy(const Val &v) { return v.k == Val::STR ? !v.s.empty() : (v.k == Val::BOOL ? v.b : v.d != 0); }
bool PyEq(const Val &a, const Val &b)
{
  if (a.k == Val::STR || b.k == Val::STR) return a.k == b.k && a.s == b.s;
  double x = a.k == Val::BOOL ? (a.b ? 1 : 0) : a.d, y = b.k == Val::BOOL ? (b.b ? 1 : 0) : b.d;
  return x == y;
}

// ------------------------------------------------------------------ tokens
struct Tok { char k; double n; std::string s; };            // k: 'n' number, 'i' identifier, 'o' operator, 0 = None
static std::string TokText(const Tok &t) { return t.k == 0 ? "None" : (t.k == 'n' ? PyRepr(t.n) : t.s); }
static std::string TokRepr(const Tok &t) { return t.k == 0 ? "None" : (t.k == 'n' ? PyRepr(t.n) : PyReprStr(t.s)); }

static std::vector<Tok> Tokenize(const std::string &in)
{
  std::string s = PyStrip(in);
  if (Lower(s) == "unset") s = "UNSET";
  std::vector<Tok> out; size_t pos = 0;
  while (pos < s.size())
  {
    size_t p = pos;
    while (p < s.size() && PyIsSpace((unsigned char)s[p])) p++;
    Tok t; t.k = 0; t.n = 0; size_t e = p;
    if (p < s.size() && isdigit((unsigned char)s[p]))
    {
      while (e < s.size() && isdigit((unsigned char)s[e])) e++;
      if (e < s.size() && s[e] == '.') { e++; while (e < s.size() && isdigit((unsigned char)s[e])) e++; }
      if (e < s.size() && (s[e] == 'e' || s[e] == 'E'))
      {
        size_t q = e + 1; if (q < s.size() && (s[q] == '+' || s[q] == '-')) q++;
        size_t q0 = q; while (q < s.size() && isdigit((unsigned char)s[q])) q++;
        if (q > q0) e = q;
      }
      t.k = 'n'; t.n = strtod(s.substr(p, e - p).c_str(), NULL);
    }
    else if (p + 1 < s.size() && s[p] == '.' && isdigit((unsigned char)s[p + 1]))
    {
      e = p + 1; while (e < s.size() && isdigit((unsigned char)s[e])) e++;
      t.k = 'n'; t.n = strtod(s.substr(p, e - p).c_str(), NULL);
    }
    if (t.k == 'n')
    {
      if (s.compare(e, 2, "mm") == 0) e += 2;
      else if (s.compare(e, 6, "degree") == 0) e += 6;
      else if (s.compare(e, 3, "deg") == 0) e += 3;
    }
    else
    {
      size_t q = p; bool colon = false;
      if (q < s.size() && s[q] == ':') { colon = true; q++; }
      if (q < s.size() && (isalpha((unsigned char)s[q]) || s[q] == '_') && (unsigned char)s[q] < 0x80)
      {
        e = q + 1;
        while (e < s.size() && (unsigned char)s[e] < 0x80 && (isalnum((unsigned char)s[e]) || s[e] == '_')) e++;
        t.k = 'i'; t.s = s.substr(p, e - p); if (!colon) t.s = Upper(t.s);
      }
      else if (p < s.size() && strchr("[](),+-*/", s[p]) && s[p] != 0)
      {
        e = p + 1; t.k = 'o'; t.s = s.substr(p, 1);
      }
    }
    if (t.k == 0) throw EvalError("bad token at " + PyReprStr(s.substr(pos, 12)));
    out.push_back(t); pos = e;
  }
  return out;
}

// ------------------------------------------------------------------ parser -> AST
static AstP Mk(Ast::Kind k) { AstP a(new Ast()); a->k = k; a->num = 0; a->b = false; return a; }
static AstP Mk1(Ast::Kind k, AstP x) { AstP a = Mk(k); a->kids.push_back(x); return a; }
static bool Is(const Tok &t, const char *s) { return (t.k == 'i' || t.k == 'o') && t.s == s; }

struct Parser {
  const std::vector<Tok> &t; size_t i;
  Parser(const std::vector<Tok> &tt) : t(tt), i(0) {}
  Tok peek() const { if (i < t.size()) return t[i]; Tok n; n.k = 0; n.n = 0; return n; }
  Tok take() { Tok r = peek(); i++; return r; }
  void expect(const char *v) { Tok r = take(); if (!Is(r, v)) throw EvalError(std::string("expected ") + v + " got " + TokText(r)); }
  AstP expr()
  {
    AstP a = add(); Tok p = peek();
    if (p.k == 'i' && (p.s == "EQ" || p.s == "NE" || p.s == "GT" || p.s == "LT" || p.s == "GE" || p.s == "LE"))
    { take(); AstP b = add(); AstP r = Mk(Ast::CMP); r->s = p.s; r->kids.push_back(a); r->kids.push_back(b); return r; }
    return a;
  }
  AstP add()
  {
    AstP a = mul();
    while (Is(peek(), "+") || Is(peek(), "-"))
    { std::string op = take().s; AstP b = mul(); AstP r = Mk(Ast::BIN); r->s = op; r->kids.push_back(a); r->kids.push_back(b); a = r; }
    return a;
  }
  AstP mul()
  {
    AstP a = unary();
    while (Is(peek(), "*") || Is(peek(), "/") || Is(peek(), "TIMES"))
    { std::string op = take().s; AstP b = unary(); AstP r = Mk(Ast::BIN); r->s = op == "/" ? "/" : "*"; r->kids.push_back(a); r->kids.push_back(b); a = r; }
    return a;
  }
  AstP unary()
  {
    if (Is(peek(), "-")) { take(); return Mk1(Ast::NEG, unary()); }
    if (Is(peek(), "+")) { take(); return Mk1(Ast::POS, unary()); }
    return primary();
  }
  AstP index() { expect("["); AstP v = expr(); expect("]"); return v; }
  AstP primary()
  {
    Tok tk = take();
    if (tk.k == 'n') { AstP a = Mk(Ast::N); a->num = tk.n; return a; }
    if (Is(tk, "(")) { AstP r = expr(); expect(")"); return r; }
    if (tk.k != 'i') throw EvalError("unexpected " + TokRepr(tk));
    const std::string &v = tk.s;
    if (v == "ATTRIB")
    {
      Tok a = take();
      if (a.k == 'i' || a.k == 'o')
      {
        if (a.s == "PARA") return Mk1(Ast::PARA, index());
        if (a.s == "IPAR") return Mk1(Ast::IPAR, index());
        if (a.s == "DESP") return Mk1(Ast::DESP, index());
        if (a.s == "ANGL" || a.s == "DDANGLE") return Mk(Ast::ANGL);
        if (a.s == "RADI" || a.s == "DDRADIUS") return Mk(Ast::RADI);
        if (a.s == "RPRO") { Tok key = take(); AstP r = Mk(Ast::RPRO); r->s = TokText(key); r->b = key.k == 'i' || key.k == 'o'; return r; }
      }
      throw EvalError("ATTRIB " + TokText(a) + " not supported");
    }
    if (v == "PARAM") return Mk1(Ast::PARA, primary());
    if (v == "IPARAM" || v == "IPAR") return Mk1(Ast::IPAR, primary());
    if (v == "DESP" || v == "DESIGN") return Mk1(Ast::DESP, primary());
    if (v == "DDANGLE") return Mk(Ast::ANGL);
    if (v == "DDRADIUS") return Mk(Ast::RADI);
    if (v == "DDHEIGHT") return Mk(Ast::HEIG);
    if (v == "UNSET" && !Is(peek(), "(")) { AstP a = Mk(Ast::N); a->num = 0.0; return a; }
    if (v == "UNSET")
    {
      expect("("); int depth = 1;
      while (depth)
      {
        Tok q = take();
        if (q.k == 0) throw EvalError("unbalanced UNSET(");
        depth += (Is(q, "(") ? 1 : 0) - (Is(q, ")") ? 1 : 0);
      }
      AstP a = Mk(Ast::BOOL); a->b = false; return a;
    }
    if (v == "TRUE" || v == "FALSE") { AstP a = Mk(Ast::BOOL); a->b = v == "TRUE"; return a; }
    AstP f = Mk(Ast::FN); f->s = v;
    if (v == "SUM" || v == "TANF" || v == "DIFFERENCE" || v == "PRODUCT" || v == "QUOTIENT")
    { AstP a = unary(); AstP b = unary(); f->kids.push_back(a); f->kids.push_back(b); return f; }
    if (v == "TWICE" || v == "HALF" || v == "NEGATE") { f->kids.push_back(unary()); return f; }
    if (v == "SIN" || v == "COS" || v == "TAN" || v == "ASIN" || v == "ACOS" || v == "ATAN" || v == "SQRT" || v == "ABS" || v == "INT" || v == "NINT")
    { expect("("); AstP a = expr(); expect(")"); f->kids.push_back(a); return f; }
    if (v == "POW" || v == "ATANT" || v == "MAX" || v == "MIN")
    { expect("("); AstP a = expr(); expect(","); AstP b = expr(); expect(")"); f->kids.push_back(a); f->kids.push_back(b); return f; }
    if (v == "IFTRUE")
    {
      expect("("); AstP c = expr(); expect(","); AstP a = expr(); expect(","); AstP b = expr(); expect(")");
      AstP r = Mk(Ast::IF); r->kids.push_back(c); r->kids.push_back(a); r->kids.push_back(b); return r;
    }
    throw EvalError("unknown word " + v);
  }
};

AstP AstOf(const std::string &text)
{
  static std::map<std::string, AstP> cache;
  std::map<std::string, AstP>::iterator it = cache.find(text);
  if (it != cache.end()) return it->second;
  AstP r;
  try
  {
    std::vector<Tok> toks = Tokenize(text);
    Parser p(toks); r = p.expr();
    if (p.i != toks.size()) throw EvalError("trailing tokens in " + PyReprStr(text));
  }
  catch (const EvalError &e) { r = Mk(Ast::ERR); r->s = e.msg; }
  cache[text] = r;
  return r;
}

// ------------------------------------------------------------------ axis text -> DirAst
static bool IsAxisLetter(char c) { return c && strchr("XYZENUWSD", c) != NULL; }
static bool AllDigits(const std::string &s, size_t a, size_t b) { if (a >= b) return false; for (size_t i = a; i < b; i++) if (!isdigit((unsigned char)s[i])) return false; return true; }

DirAstP DirOf(const std::string &text)
{
  static std::map<std::string, DirAstP> cache;
  std::map<std::string, DirAstP>::iterator it = cache.find(text);
  if (it != cache.end()) return it->second;
  DirAstP r(new DirAst()); r->a = r->b = 0; r->neg = false;
  try
  {
    std::string s = PyStrip(text);
    if (StartsWith(s, "AXIS") && s.size() > 4 && PyIsSpace((unsigned char)s[4]))
    { size_t k = 4; while (k < s.size() && PyIsSpace((unsigned char)s[k])) k++; s = s.substr(k); }
    // ^FROM\s+PP\s+(\d+)\s+TO\s+PP\s+(\d+)$
    std::vector<std::string> w = PySplit(s);
    bool ft = w.size() == 6 && w[0] == "FROM" && w[1] == "PP" && AllDigits(w[2], 0, w[2].size()) && w[3] == "TO" && w[4] == "PP" && AllDigits(w[5], 0, w[5].size())
              && !PyIsSpace((unsigned char)s[0]) && !PyIsSpace((unsigned char)s[s.size() - 1]);
    size_t pd = (s.size() > 1 && s[0] == '-') ? 1 : 0;
    if (ft) { r->k = DirAst::FT; r->a = atoi(w[2].c_str()); r->b = atoi(w[5].c_str()); }
    else if (s.size() > pd + 1 && s[pd] == 'P' && AllDigits(s, pd + 1, s.size()))
    { r->k = DirAst::PP; r->a = atoi(s.c_str() + pd + 1); r->neg = pd == 1; }
    else
    {
      // compact form  ^(-?[XYZENUWSD])(\d+\.?\d*)(-?[XYZENUWSD])$
      size_t q = 0; std::string a1, num, a2;
      if (q < s.size() && s[q] == '-') q++;
      if (q < s.size() && IsAxisLetter(s[q]))
      {
        a1 = s.substr(0, q + 1); size_t d0 = q + 1, d = d0;
        while (d < s.size() && isdigit((unsigned char)s[d])) d++;
        if (d > d0)
        {
          if (d < s.size() && s[d] == '.') { d++; while (d < s.size() && isdigit((unsigned char)s[d])) d++; }
          num = s.substr(d0, d - d0); size_t e = d;
          if (e < s.size() && s[e] == '-') e++;
          if (e < s.size() && IsAxisLetter(s[e]) && e + 1 == s.size()) { a2 = s.substr(d); s = a1 + " ( " + num + " ) " + a2; }
        }
      }
      std::vector<Tok> toks = Tokenize(s);
      Parser p(toks);
      r->k = DirAst::AX;
      for (bool first = true; first || p.i < toks.size(); first = false)
      {
        if (!first)
        {
          AstP ang;
          if (Is(p.peek(), "(")) { p.take(); ang = p.expr(); p.expect(")"); }
          else ang = p.unary();
          r->angles.push_back(ang);
        }
        int sign = 1;
        if (Is(p.peek(), "-")) { p.take(); sign = -1; }
        Tok t = p.take();
        if (t.k != 'i' || t.s.size() != 1 || !IsAxisLetter(t.s[0])) throw EvalError("bad axis in " + PyReprStr(text));
        r->axes.push_back(std::make_pair(sign, t.s[0]));
      }
    }
  }
  catch (const EvalError &e) { r.reset(new DirAst()); r->k = DirAst::ERR; r->err = e.msg; r->a = r->b = 0; r->neg = false; }
  cache[text] = r;
  return r;
}

// ------------------------------------------------------------------ numeric evaluation
const Val &Ctx::P(int n) const
{
  if (n < 1 || n > (int)para.size()) { char b[64]; snprintf(b, sizeof b, "PARA[%d] not set", n); throw EvalError(b); }
  return para[n - 1];
}

Val Ev(const AstP &n, const Ctx &c)
{
  switch (n->k)
  {
  case Ast::N: return Val::Num(n->num);
  case Ast::ERR: throw EvalError(n->s);
  case Ast::PARA: { double k = NumOf(Ev(n->kids[0], c)); return c.P((int)PyRound(k)); }
  case Ast::IPAR: case Ast::DESP: Ev(n->kids[0], c); return Val::Num(0.0);
  case Ast::ANGL: return Val::Num(c.design.angl);
  case Ast::RADI: return Val::Num(c.design.radi);
  case Ast::HEIG: return Val::Num(c.design.heig);
  case Ast::BOOL: return Val::Bool(n->b);
  case Ast::RPRO:
  {
    std::map<std::string, std::string>::const_iterator it = n->b ? c.rpro.find(n->s) : c.rpro.end();
    if (it == c.rpro.end()) throw EvalError("RPRO " + n->s + " not in DTSET");
    return Ev(AstOf(it->second), c);
  }
  case Ast::NEG: return Val::Num(-NumOf(Ev(n->kids[0], c)));
  case Ast::POS: return Val::Num(NumOf(Ev(n->kids[0], c)));
  case Ast::BIN:
  {
    double a = NumOf(Ev(n->kids[0], c)); double b = NumOf(Ev(n->kids[1], c));
    if (n->s == "+") return Val::Num(a + b);
    if (n->s == "-") return Val::Num(a - b);
    if (n->s == "*") return Val::Num(a * b);
    if (b == 0) throw EvalError("division by zero");
    return Val::Num(a / b);
  }
  case Ast::CMP:
  {
    Val a = Ev(n->kids[0], c); Val b = Ev(n->kids[1], c);
    if (n->s == "EQ") return Val::Bool(PyEq(a, b));
    if (n->s == "NE") return Val::Bool(!PyEq(a, b));
    double x = NumOf(a), y = NumOf(b);
    if (n->s == "GT") return Val::Bool(x > y);
    if (n->s == "LT") return Val::Bool(x < y);
    if (n->s == "GE") return Val::Bool(x >= y);
    return Val::Bool(x <= y);
  }
  case Ast::IF:
  {
    Val cnd = Ev(n->kids[0], c); Val a = Ev(n->kids[1], c); Val b = Ev(n->kids[2], c);
    return Truthy(cnd) ? a : b;
  }
  case Ast::FN:
  {
    std::vector<double> g;
    for (size_t i = 0; i < n->kids.size(); i++) g.push_back(NumOf(Ev(n->kids[i], c)));
    const std::string &f = n->s; double a = g[0];
    if (f == "SUM") return Val::Num(a + g[1]);
    if (f == "DIFFERENCE") return Val::Num(a - g[1]);
    if (f == "PRODUCT") return Val::Num(a * g[1]);
    if (f == "QUOTIENT") { if (g[1] == 0) throw EvalError("float division by zero"); return Val::Num(a / g[1]); }
    if (f == "TANF") return Val::Num(a * std::tan(Radians(g[1]) / 2));
    if (f == "TWICE") return Val::Num(2 * a);
    if (f == "HALF") return Val::Num(a / 2);
    if (f == "NEGATE") return Val::Num(-a);
    if (f == "SIN") return Val::Num(std::sin(Radians(a)));
    if (f == "COS") return Val::Num(std::cos(Radians(a)));
    if (f == "TAN") return Val::Num(std::tan(Radians(a)));
    if (f == "ASIN") { if (a < -1 || a > 1) throw EvalError("math domain error"); return Val::Num(Degrees(std::asin(a))); }
    if (f == "ACOS") { if (a < -1 || a > 1) throw EvalError("math domain error"); return Val::Num(Degrees(std::acos(a))); }
    if (f == "ATAN") return Val::Num(Degrees(std::atan(a)));
    if (f == "SQRT") { if (a < 0) throw EvalError("sqrt of negative"); return Val::Num(std::sqrt(a)); }
    if (f == "ABS") return Val::Num(std::fabs(a));
    if (f == "INT") return Val::Num(std::trunc(a));
    if (f == "NINT") return Val::Num(PyRound(a));
    if (f == "POW") return Val::Num(std::pow(a, g[1]));
    if (f == "ATANT") return Val::Num(Degrees(std::atan2(a, g[1])));
    if (f == "MAX") return Val::Num(g[1] > a ? g[1] : a);
    if (f == "MIN") return Val::Num(g[1] < a ? g[1] : a);
    break;
  }
  }
  throw EvalError("bad node");
}

double EvalNum(const std::string *text, const Ctx &c, const double *dflt)
{
  if (!text) { if (!dflt) throw EvalError("missing value"); return *dflt; }
  Val v = Ev(AstOf(*text), c);
  if (v.k == Val::BOOL) return v.b ? 1.0 : 0.0;
  if (v.k == Val::STR) { double d; if (PyFloat(v.s, d)) return d; throw EvalError("non-numeric " + PyReprStr(v.s)); }
  return v.d;
}

// ------------------------------------------------------------------ vectors / axes
V3 Vunit(const V3 &a) { double l = Vlen(a); if (l < 1e-12) throw EvalError("zero-length direction"); return Vmul(a, 1.0 / l); }
V3 Vperp(const V3 &a) { V3 t = std::fabs(a.z) < 0.9 ? V3{ 0, 0, 1 } : V3{ 1, 0, 0 }; return Vunit(Vcross(t, a)); }
V3 AxisVec(char l)
{
  switch (l) { case 'X': case 'E': return V3{ 1, 0, 0 }; case 'Y': case 'N': return V3{ 0, 1, 0 }; case 'Z': case 'U': return V3{ 0, 0, 1 };
               case 'W': return V3{ -1, 0, 0 }; case 'S': return V3{ 0, -1, 0 }; default: return V3{ 0, 0, -1 }; }
}

DirResult EvalDir(const DirAstP &d, const Ctx &c, const PtMap &ppts)
{
  DirResult r; r.hasOrigin = false; r.origin = V3{ 0, 0, 0 };
  if (d->k == DirAst::ERR) throw EvalError(d->err);
  if (d->k == DirAst::FT)
  {
    PtMap::const_iterator a = ppts.find(d->a), b = ppts.find(d->b);
    if (a == ppts.end() || b == ppts.end()) { char m[96]; snprintf(m, sizeof m, "P-point %d/%d not defined", d->a, d->b); throw EvalError(m); }
    V3 v = Vsub(b->second.pos, a->second.pos);
    if (Vlen(v) < 1e-9) throw Degenerate("FROM/TO points coincide");
    r.hasOrigin = true; r.origin = a->second.pos; r.dir = Vunit(v); return r;
  }
  if (d->k == DirAst::PP)
  {
    PtMap::const_iterator a = ppts.find(d->a);
    if (a == ppts.end()) { char m[64]; snprintf(m, sizeof m, "P%d not defined", d->a); throw EvalError(m); }
    r.hasOrigin = true; r.origin = a->second.pos; r.dir = d->neg ? Vmul(a->second.dir, -1) : a->second.dir; return r;
  }
  std::vector<V3> axes;
  for (size_t i = 0; i < d->axes.size(); i++) axes.push_back(Vmul(AxisVec(d->axes[i].second), (double)d->axes[i].first));
  V3 dv = axes[0];
  for (size_t k = 0; k < d->angles.size(); k++)
  {
    double a = Radians(NumOf(Ev(d->angles[k], c)));
    dv = Vadd(Vmul(dv, std::cos(a)), Vmul(axes[k + 1], std::sin(a)));
  }
  r.dir = Vunit(dv);
  return r;
}

} // namespace HWOCata
