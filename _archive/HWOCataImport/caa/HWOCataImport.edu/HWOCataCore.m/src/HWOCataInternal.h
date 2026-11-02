// HWOCataInternal.h — helpers shared by the HWOCataCore sources (not exported)
#ifndef HWOCataInternal_H
#define HWOCataInternal_H
#include "HWOCataCore.h"
#include <cmath>

namespace HWOCata {

bool PyIsSpace(unsigned char c);
bool PyIsWord(unsigned char c);
std::string PyStrip(const std::string &s);
std::string PyRstrip(const std::string &s);
std::string PyStripChars(const std::string &s, char c);
std::vector<std::string> PySplit(const std::string &s);
bool StartsWith(const std::string &s, const char *p);
bool EndsWith(const std::string &s, const char *p);
std::string Upper(const std::string &s);
std::string Lower(const std::string &s);
bool PyFloat(const std::string &s, double &out);
Para ParaValues(const std::string &text);

// python math.radians / math.degrees (CPython constants)
inline double Radians(double x) { static const double k = 3.14159265358979323846 / 180.0; return x * k; }
inline double Degrees(double x) { static const double k = 180.0 / 3.14159265358979323846; return x * k; }
inline double PyRound(double x) { return std::nearbyint(x); }               // half-even (default rounding mode)

// python value formatting in messages
std::string PyStrVal(const Val &v);                                          // str(v)
std::string PyReprVal(const Val &v);                                         // repr(v)
double NumOf(const Val &v);                                                  // _num(): str->float or EvalError
bool Truthy(const Val &v);
bool PyEq(const Val &a, const Val &b);

// vectors
inline V3 Vadd(const V3 &a, const V3 &b) { V3 r = { a.x + b.x, a.y + b.y, a.z + b.z }; return r; }
inline V3 Vsub(const V3 &a, const V3 &b) { V3 r = { a.x - b.x, a.y - b.y, a.z - b.z }; return r; }
inline V3 Vmul(const V3 &a, double s) { V3 r = { a.x * s, a.y * s, a.z * s }; return r; }
inline double Vdot(const V3 &a, const V3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Vcross(const V3 &a, const V3 &b) { V3 r = { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; return r; }
inline double Vlen(const V3 &a) { return std::sqrt(Vdot(a, a)); }
V3 Vunit(const V3 &a);
V3 Vperp(const V3 &a);
V3 AxisVec(char letter);

// numeric direction (paragon.eval_dir); origin valid when hasOrigin
struct DirResult { bool hasOrigin; V3 origin, dir; };
struct PtInfo { V3 pos, dir; };
typedef std::map<int, PtInfo> PtMap;
DirResult EvalDir(const DirAstP &d, const Ctx &c, const PtMap &ppts);

// categories (shared by plan and build)
struct Row { NodeP sc; const std::vector<std::pair<std::string, std::string> > *old; };
struct Cat { NodeP cat; std::string path; std::map<int, std::string> texts; std::vector<NodeP> rows; };
void Categories(const Catalogue &iCat, std::vector<Cat> &oCats,
                std::map<std::string, NodeP> &oSetsPlan, std::map<std::string, NodeP> &oSetsBuild);
const std::string *OldGet(const Catalogue &iCat, const std::string &scName, const char *key);
Design DefaultDesign(const std::map<int, std::string> &texts, const Para &para);
std::map<std::string, std::string> RproOf(const NodeP &dtset);

} // namespace HWOCata
#endif
