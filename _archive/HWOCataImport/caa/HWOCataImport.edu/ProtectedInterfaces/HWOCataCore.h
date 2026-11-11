// =====================================================================
// HWOCataCore.h  (HWO Catalogue Migration v03, unchanged in v04 — folder loading is in HWOCataFolder.h) — CAA-independent core
//
//   AVEVA Paragon catalogue DATAL  ->  numeric Feature Plan       (HWOCata::Plan*)
//                                  ->  parametric BuildScript     (HWOCata::Build*)
//
// Port of the Python reference tools/paragon.py (v02) + tools/hwo_build.py (v03).
// Same rules, same error texts, same output text: the console test checks byte
// parity of all.plan and all.build against the Python files for all 131 DATAL.
// Pure C++17 (no CAA header): compiled in the CAA module HWOCataCore and in the
// console test.
// =====================================================================
#ifndef HWOCataCore_H
#define HWOCataCore_H

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace HWOCata {

// ------------------------------------------------------------------ errors
struct EvalError { std::string msg; explicit EvalError(const std::string &m) : msg(m) {} };
struct Degenerate : EvalError { explicit Degenerate(const std::string &m) : EvalError(m) {} };

// ------------------------------------------------------------------ DATAL blocks
struct Node {
  std::string type, name, file;
  std::vector<std::pair<std::string, std::string> > attrs;
  std::vector<std::shared_ptr<Node> > kids;
  const std::string *get(const std::string &k) const;     // last value or NULL
};
typedef std::shared_ptr<Node> NodeP;
typedef std::map<std::string, std::vector<std::pair<std::string, std::string> > > OldMap;   // OLD name -> attrs (ordered)

// parse one file (latin-1 text); appends top-level nodes and OLD blocks
bool ParseDatal(const std::string &path, std::vector<NodeP> &oNodes, OldMap &ioOld, std::vector<std::string> &ioOldOrder);

// ------------------------------------------------------------------ values / expressions
struct Val {
  enum Kind { NUM, STR, BOOL } k;
  double d; std::string s; bool b;
  Val() : k(NUM), d(0), b(false) {}
  static Val Num(double v) { Val r; r.k = NUM; r.d = v; return r; }
  static Val Str(const std::string &v) { Val r; r.k = STR; r.s = v; return r; }
  static Val Bool(bool v) { Val r; r.k = BOOL; r.b = v; return r; }
};
typedef std::vector<Val> Para;

struct Design { double angl, radi, heig; Design() : angl(90), radi(100), heig(0) {} };

struct Ast;
typedef std::shared_ptr<Ast> AstP;
struct Ast {
  enum Kind { N, ERR, PARA, IPAR, DESP, ANGL, RADI, HEIG, BOOL, RPRO, NEG, POS, BIN, CMP, IF, FN } k;
  double num; std::string s; bool b; std::vector<AstP> kids;
};
AstP AstOf(const std::string &text);                       // cached; parse failure -> ERR node

struct DirAst {                                            // ['ft',a,b] | ['pp',n,neg] | ['ax',axes,angles] | ['err',msg]
  enum Kind { FT, PP, AX, ERR } k;
  int a, b; bool neg; std::string err;
  std::vector<std::pair<int, char> > axes; std::vector<AstP> angles;
};
typedef std::shared_ptr<DirAst> DirAstP;
DirAstP DirOf(const std::string &text);

struct Ctx {
  Para para; Design design;
  std::map<std::string, std::string> rpro;                 // DTSET key -> expression text
  const Val &P(int n) const;
};
Val Ev(const AstP &n, const Ctx &c);
double EvalNum(const std::string *text, const Ctx &c, const double *dflt);

// ------------------------------------------------------------------ vectors
struct V3 { double x, y, z; };

// ------------------------------------------------------------------ numeric plan
struct PPoint { int n; V3 pos, dir; std::string conn; double bore; std::string type; };
struct Feature {                                           // canonical tuple of paragon.py
  std::string t;                                           // CYL SNOUT CTORUS RTORUS DISH SPHERE BOX PYR EXTR REV SKIP
  bool neg;
  std::vector<V3> v;                                       // vector fields in tuple order
  std::vector<double> s;                                   // scalar fields in tuple order
  std::vector<V3> pts;                                     // EXTR/REV profile (x,y,rad)
  std::string prim, why;                                   // SKIP
};
struct Component {
  std::string file, category, gtyp, name, desc;
  Para para; Design design;
  std::vector<PPoint> ppts;                                // insertion order of the OrderedDict
  std::vector<Feature> feats;
  std::vector<std::string> errors;
};

struct Catalogue {
  std::vector<NodeP> nodes;                                // top-level, files in sorted order
  OldMap old; std::vector<std::string> oldOrder;
};
bool LoadFiles(const std::vector<std::string> &paths, Catalogue &oCat);

// numeric evaluation of every SCOMPONENT (paragon.process)
void PlanAll(const Catalogue &iCat, std::vector<Component> &oComps);
std::string DumpPlan(const std::vector<Component> &iComps);                 // paragon.dump text

// ------------------------------------------------------------------ parametric BuildScript (hwo_build)
// one SCOMPONENT row of a category -> BuildScript text lines
struct BuildRow { std::string category, name, gtyp; std::vector<std::string> lines; int nErrors; };
void BuildAll(const Catalogue &iCat, std::vector<BuildRow> &oRows);
std::string DumpBuild(const std::vector<BuildRow> &iRows);

// rows of one category (Design Table) — used by the CAA command
struct CategoryInfo { std::string name, file, gtyp; std::map<int, std::string> texts; std::vector<std::string> rows; };
void ListCategories(const Catalogue &iCat, std::vector<CategoryInfo> &oCats);
bool BuildOne(const Catalogue &iCat, const std::string &iCategory, const std::string &iRow, BuildRow &oRow);

// ------------------------------------------------------------------ Python-compatible formatting (shared)
std::string PyG10(double v);                               // '%.10g'
std::string PyF(double v, int prec);                       // '%.<prec>f' with -0 -> 0
std::string PyRepr(double v);                              // repr(float)
std::string PyReprStr(const std::string &s);               // repr(str)
std::string Utf8FromLatin1(const std::string &s);

} // namespace HWOCata
#endif
