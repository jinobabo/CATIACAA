// =====================================================================
// HWOSchCore.h  -  HWO AM Hull Scheme (.sch) -> SFD / SDD : CAA-independent core
// Framework : HWOSchemeImport.edu   Module : HWOSchemeCore.m
// ---------------------------------------------------------------------
// C++ port of the demo "HWO_AM_Hull_Scheme_to_SFD_Demo_v24" SchemeCore (scheme_core.js)
// + SlotParam.fromRule/build (slot_param.js). Pure C++14, no CAA header.
//   read    : *.sch text -> statements -> panels
//   tables  : GenTab FR / LP (CSV export of the GenTab xlsx: PROJ_NO,FR,X_VALUE / LOC,LP,VALUE)
//   resolve : boundary polygon, seams, plates, stiffeners, flanges, openings,
//             SDD slots (CUT) / endcuts (STI CUT=) / corner notches (NOT COR=)
//   order   : generation order (reference graph, deck -> girder -> floor -> bracket)
// Out of scope here (demo only): REV (AVEVA Review) reading, IGES hull.  Hull boundaries use
// the approximate hull (flat bottom half width + rise angle per frame) exactly like the demo
// with REV switched off.  Slot shape rules (K / KD / OO / ODO) come from a rule file
// (slot_rules.json = "slotTypes" of the demo's SDD build spec export).
// Units: mm. Ship global axes X (aft->fore), Y (port +), Z (up).
// =====================================================================
#ifndef HWOSchCore_H
#define HWOSchCore_H

#include <array>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace hwosch {

typedef std::array<double, 2> P2;
typedef std::array<double, 3> P3;

// error with the same message text as the JS demo (shown in reports)
struct SchErr : public std::runtime_error { explicit SchErr(const std::string& m) : std::runtime_error(m) {} };

// ---------------------------------------------------------------- JS-compatible helpers
std::string JsNum(double v);                   // String(number)
std::string JsFixed(double v, int digits);     // number.toFixed(d)
std::string JsLocale(double v);                // Math.round(v).toLocaleString('en-US')
double      JsRound(double v);                 // Math.round
double      JsNumber(const std::string& s);    // Number(string)
std::string Upper(const std::string& s);
std::string Trim(const std::string& s);

// insertion-ordered unique string set (JS Set<string>)
struct OrderedSet {
    std::vector<std::string> v;
    void add(const std::string& s);
    bool has(const std::string& s) const;
    size_t size() const { return v.size(); }
};

// ---------------------------------------------------------------- text
struct Statement {
    std::string kw, raw;
    std::vector<std::vector<std::string> > parts;   // '/' parts -> ',' args
};
struct Attrs {
    std::map<std::string, std::vector<std::string> > d;
    std::vector<std::string> flags;
    bool has(const std::string& k) const { return d.count(k) != 0; }
    const std::vector<std::string>* get(const std::string& k) const { auto it = d.find(k); return it == d.end() ? nullptr : &it->second; }
    std::string first(const std::string& k) const;               // d[k][0], throws JS-like TypeError text when missing
    std::string firstOr(const std::string& k, const std::string& dflt) const;
};
std::vector<std::string> SplitTop(const std::string& s, char sep);
std::vector<Statement>   Statements(const std::string& text, std::string& nameOut);
Attrs                    ParseAttrs(const std::vector<std::string>& args);
std::vector<std::string> Expand(const std::string& tok);
std::string              Unq(const std::string& s);

// ---------------------------------------------------------------- tables
struct Tables {
    std::map<long long, double> FR, LPY, LPZ;
    std::string proj;
    double Interp(const std::map<long long, double>& tab, double n, const char* what) const;
    double Fr(double n) const;
    double Fr(const std::string& n) const { return Fr(JsNumber(n)); }
    double Lp(double n, char axis) const;
    double Lp(const std::string& n, char axis) const { return Lp(JsNumber(n), axis); }
    bool   HasFr(double n) const;
};
// CSV with header PROJ_NO,FR,X_VALUE  /  LOC,LP,VALUE  (column order free, header names as GenTab)
bool LoadTablesCsv(const std::string& frCsvText, const std::string& lpCsvText, Tables& out, std::string& err);

// ---------------------------------------------------------------- profiles
struct Prof {
    bool        valid = false;
    std::string type;          // FB | T | L
    double      am = 0, h = 0, bf = 0, tw = 0, tf = 0;   // bf / tf = 0 : not defined (FB)
    std::string label, catia;
};
Prof ProfOf(const std::vector<std::string>& pro);

// ---------------------------------------------------------------- 2D elements
struct Element {
    enum Kind { Line, Poly } kind = Line;
    P2 p{ {0, 0} }, d{ {0, 0} };
    std::vector<P2> pts;
    std::string ref, tok, err;
    bool skip = false, hasErr = false, approx = false, hasRef = false;
    int idx = -1;
};
typedef std::shared_ptr<Element> ElementPtr;

// ---------------------------------------------------------------- results
struct Stiff {
    std::string name, tok, qua, src, res;
    bool hasTok = false, rev = false;
    P3 a{ {0, 0, 0} }, b{ {0, 0, 0} }, down{ {0, 0, 0} };
    Prof prof;
    double len = 0;
};
struct Plate {
    std::string pos, qua, msi, side, src, res;
    double mat = 0;
    std::vector<P3> poly3;
    P3 n{ {0, 0, 0} };
};
struct Seam   { P3 a{ {0, 0, 0} }, b{ {0, 0, 0} }; std::string src, res; };
struct Flange { std::vector<P3> path; double w = 0, t = 0; Prof prof; std::string qua, src, res; };
struct Hole   { P3 c{ {0, 0, 0} }, n{ {0, 0, 0} }, u{ {0, 0, 0} }; double w = 0, h = 0; std::string typ, src, res; bool approx = false; };

struct SlotCat { std::vector<P2> pts; double D = 0, t = 0, d = 0, tf = 0, R = 0, Rp = 0, W = 0, depth = 0, uL = 0, uR = 0; };

// Slot shape rule (= demo SlotParam rule, from slot_rules.json)
struct SlotRule {
    bool valid = false;
    std::string fam, model;              // K | O ; rect | lobe
    double webClear = 0, flangeLow = 0, flangeTop = 0, flangeL = 0, flangeR = 0, r = 0, c = 0;
    bool hasDrain = false; double dSide = 0, dR = 0, dUc = 0, dVc = 0, dUm = 0, dVw = 0;
    bool hasOpen = false;  double oSide = 0, oDu = 0, oVTop = 0;
    bool hasLobe = false;
    bool hasEndL = false, hasEndR = false; double eLdu = 0, eLdv = 0, eLr = 0, eRdu = 0, eRdv = 0, eRr = 0;
    double apexU = 0, apexDv = 0;
    bool hasOc = false; double ocR = 0, ocDvS = 0;
};
struct SlotRuleEntry { std::string code, fam, src, prof; SlotRule rule; };
typedef std::map<std::string, SlotRuleEntry> SlotRuleTable;   // AM CUT code (e.g. "TG%-8") -> rule

struct Slot {
    P3 c{ {0, 0, 0} }, inward{ {0, 0, 0} }, along{ {0, 0, 0} };
    double w = 0, h = 0, shear = 0;
    std::string typ, ref, collar, how, src, res;
    Prof prof;
    bool approx = false;
    std::vector<P2> shape;
    SlotCat cat;
    bool hasParam = false;               // shape from a slot rule
    std::string paramFam, paramSrc, paramProf;
    SlotRule rule;
};
struct Endcut { std::string stiff, which, code, con, src, res; P3 at{ {0, 0, 0} }, other{ {0, 0, 0} }, down{ {0, 0, 0} }; Prof prof; };
struct Notch  { P3 c{ {0, 0, 0} }; std::string kind, typ, src, res; double size = 0; };

struct Boundary { bool has = false; std::string src, resolved, curve; std::vector<P2> poly; int n = 0; };

struct Panel {
    std::string name, file, status = "need", sym, pan, copyOf;
    bool ghost = false, hasPlane = false, hasSdd = false;
    char planeAxis = 0; double planeVal = 0;
    std::vector<std::string> why, notes, assume, approx;
    std::vector<Plate> plates; std::vector<Seam> seams; std::vector<Stiff> stiffs;
    std::vector<Flange> flanges; std::vector<Hole> holes;
    std::vector<Slot> slots; std::vector<Endcut> endcuts; std::vector<Notch> notches; std::vector<std::string> sddSkipped;
    Boundary boundary;
};
typedef std::shared_ptr<Panel> PanelPtr;

struct SchemeFile { std::string name, text; };
struct FolderPanel { std::string name, file, text; std::vector<Statement> sts; int ncom = 0; };
struct Folder {
    std::vector<std::string> order;                  // insertion order (file order)
    std::map<std::string, FolderPanel> panels;
    std::vector<std::pair<std::string, std::string> > skipped;
    const FolderPanel* Get(const std::string& n) const { auto it = panels.find(n); return it == panels.end() ? nullptr : &it->second; }
};
Folder ReadFolder(const std::vector<SchemeFile>& files);

struct ApproxRow { double fr = 0, yf = 0, deg = 12; };
struct ApproxCfg {
    bool on = true;
    double ttDeg = 10, ttY0 = 11040;
    std::vector<ApproxRow> rows;                     // empty -> DefaultApproxRows
};
std::vector<ApproxRow> DefaultApproxRows(const Tables& T);   // demo defaultRows(): FR67 10,700 -> FR71 16,250, 12 deg

struct OrderItem { int n = 0; std::string name, src; bool ghost = false, cycle = false, skip = false; int rank = 0; };
struct ResolveOptions { ApproxCfg approx; bool floorCopies = true; };
struct Result {
    std::vector<PanelPtr> panels;   // one per scheme file (folder order)
    std::vector<PanelPtr> ghosts;   // mirrored (232 <-> 222) assumption panels + floor copies
    std::vector<OrderItem> order;
};
Result ResolveAll(const Folder& folder, const Tables& T, const ResolveOptions& opt);

// ---------------------------------------------------------------- slot rules (SlotParam)
bool LoadSlotRules(const std::string& jsonText, SlotRuleTable& out, std::string& err);
// demo v23 rule loop: X-plane panels (+ floor copies), slot.typ (CUT code) -> rule -> shape / w / h
int  ApplySlotRules(Result& r, const SlotRuleTable& rules);
std::vector<P2> SlotShapeFromRule(const SlotRule& R, const Prof& pr);   // fromRule + build (u along edge, v into plate)

// ---------------------------------------------------------------- output
std::string DumpCanonicalJson(const Result& r);              // parity dump (same layout as test/js_ref.js)
std::string BuildSpecJson(const Result& r, const std::string& project, const std::string& block, bool includeGhosts);
std::string ReportCsv(const Result& r);                      // one line per panel (status / counts / first reason)

} // namespace hwosch
#endif
