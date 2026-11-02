// =====================================================================
// HWOCataScript.h  (v03) — BuildScript reader shared by the CAA builder, the mock test and tools
//   The BuildScript is written by HWOCata::BuildOne / BuildAll (HWOCataCore.h). CAA-independent.
// =====================================================================
#ifndef HWOCataScript_H
#define HWOCataScript_H

#include "HWOCataCore.h"
#include <map>
#include <set>
#include <string>
#include <vector>

namespace HWOCata {

struct ScriptParam { std::string name; bool isString; std::string sval; double dval; };
struct ScriptVar   { std::string name; char kind; double value; std::string formula; };   // kind F (Formula) / R (Rule)
struct ScriptAxis  { int n; std::string conn; double bore; std::string pos[3], dir[3]; };
struct ScriptOp    { std::string kind, id; bool neg; std::vector<std::pair<std::string, std::string> > kv;
                     const std::string *get(const char *k) const; };
struct Script {
  std::string comp, category, gtyp;
  std::vector<ScriptParam> params; std::vector<ScriptVar> vars; std::vector<ScriptAxis> axes; std::vector<ScriptOp> ops;
  std::vector<std::string> skips, errors;
};

bool ParseScript(const std::vector<std::string> &iLines, Script &oScript, std::string &oErr);

// value tokens of the operations: parameter name | number | (number)
bool TokenNumber(const std::string &tok, double &oVal);
std::vector<std::string> SplitList(const std::string &s, char sep);            // "a,b,c" / "p1;p2"
// current numeric value of a token (numbers, PARAM/VAR values of the script)
bool TokenValue(const Script &s, const std::string &tok, double &oVal);

// identifiers referenced by a Knowledgeware formula (parameters only: functions, units, keywords removed)
std::vector<std::string> FormulaInputs(const std::string &iFormula);
// Rule body for a "R" variable:  if C then A else B   ->   if C { NAME = A } else { NAME = B }
std::string RuleBody(const std::string &iName, const std::string &iFormula);

// structure key of a component (formulas + operations without the row values): rows of a category
// with the same key can share one CATIA part driven by a Design Table
std::string StructureKey(const BuildRow &iRow);

// Design Table of a category: SCOMPONENT names, PARA values and the design defaults of every row
struct DesignTableData { std::vector<std::string> names; std::vector<Para> paras; std::vector<Design> designs; int nPara; };
bool CategoryTable(const Catalogue &iCat, const std::string &iCategory, DesignTableData &oDT);
std::string DesignTableText(const DesignTableData &iDT);                      // tab separated sheet (CATIA text design table)

} // namespace HWOCata
#endif
