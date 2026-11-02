// =====================================================================
// HWOCataBuilderCAA.cpp  (HWO Catalogue Migration v03) — see header
//
// Evidence tags:  [C] signature / statement in the R2026x refman (Source\win_b64.doc\generated\refman)
//                 [D] derived from documented behaviour or from the HWO v05 code that follows the same pattern
//                 [E] estimate — verify at RADE build / first CATIA run
// Refs: REF-GSD  CATGSMUseItf/interface_CATIGSMUseFactory          REF-PDG  CATPartUseItf/interface_CATIPdgUsePrtFactory
//       REF-PRISM CATPartUseItf/interface_CATIPdgUsePrism          REF-REVOL CATPartUseItf/interface_CATIPdgUseRevol
//       REF-LIM  CATPartUseItf/interface_CATIPdgUsePrtSimpleLimit  REF-AXS  CATMecModUseItf/interface_CATIMf3DAxisSystemFactory
//       REF-KREL KnowledgeInterfaces/interface_CATICkeRelationFactory REF-DT KnowledgeInterfaces/interface_CATIDesignTable
//       REF-PIPE CATPipeTubeDesignUseItf/interface_CATIPipPartReference, interface_CATIPipPipingPortRef
// =====================================================================
#include "HWOCataBuilderCAA.h"

#include "CATUnicodeString.h"
#include "CATMathPoint.h"
#include "CATMathVector.h"
#include "CATFrmEditor.h"                     // CATAfrFoundation
#include "CATPathElement.h"                   // CATVisItf
#include "CATIAlias.h"                        // ObjectModelerSystem
#include "CATIUseEntity.h"                    // DataCommonProtocolUse
#include "DataCommonProtocolServices.h"
#include "CATIMmiUsePrtPart.h"                // CATMecModLiveUseItf
#include "CATIMmiUseSetFactory.h"             // CATMecModUseItf
#include "CATIMf3DAxisSystem.h"
#include "CATIGSMUseProceduralView.h"         // CATGSMUseItf
#include "CATIGSMUsePointCoord.h"
#include "CATIGSMUseDirection.h"
#include "CATIGSMUseLinePtDir.h"
#include "CATIGSMUseCircleCenterAxis.h"
#include "CATIGSMUsePlaneEquation.h"
#include "CATIGSMUsePolyline.h"
#include "CATIGSMUseLoft.h"
#include "CATIGSMUseSphere.h"
#include "CATGSMOrientation.h"
#include "CATIPdgUsePrism.h"                  // CATPartUseItf
#include "CATIPdgUseRevol.h"
#include "CATPdgUseLimitDef.h"                // CatLimitMode (catOffsetLimit, catUpToPlaneLimit)  [E] header name
#include "CATICkeRelation.h"                  // KnowledgeInterfaces
#include "CATIDesignTable.h"
#include "CATIPipPipingPortRef.h"             // CATPipeTubeDesignUseItf
#include "CATIPLMNavOccurrence.h"             // CATPLMComponentInterfaces
#include "CATIPLMNavReference.h"
#include "CATError.h"
#include "CATErrorMacros.h"

#include <cmath>
#include <cstdio>

using namespace HWOCata;

// ---------------------------------------------------------------------
// report
// ---------------------------------------------------------------------
std::string HWOCataBuildReport::Text() const
{
  char b[640];
  snprintf(b, sizeof b,
           "Parameters %d  Formulas %d  Rules %d\nPoints %d  Axis systems %d  Connectors %d\n"
           "Pad %d  Pocket %d  Shaft %d  Groove %d  Loft %d  Sphere %d  Close surface %d\n",
           params, formulas, rules, points, axisSystems, connectors, pads, pockets, shafts, grooves, lofts, spheres, closes);
  std::string t(b);
  for (size_t i = 0; i < notes.size(); i++) t += "NOTE  " + notes[i] + "\n";
  for (size_t i = 0; i < errors.size(); i++) t += "ERROR " + errors[i] + "\n";
  return t;
}

// ---------------------------------------------------------------------
// context
// ---------------------------------------------------------------------
HRESULT HWOCataBuilderCAA::InitFromUIActivePart(HWOCataBuildContext &ioCtx, std::string &oMsg)
{
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) { oMsg = "No current editor"; return E_FAIL; }
  CATPathElement path = pEditor->GetUIActiveObject();                        // [C] UC-UIA (as HWOSfdApiBridge)
  path.InitToLeafElement();
  CATBaseUnknown_var spActive = path.NextFatherElement();
  CATIMmiUsePrtPart_var spPrt = spActive;
  if (!spPrt) { oMsg = "The UI-active object is not a 3D Part: open/activate an (empty) 3D Part first"; return E_FAIL; }
  // piping part reference: walk the path up to the product occurrence     [E] CATIPipPartReference on the VPMReference
  for (CATBaseUnknown_var spElt = spActive; !!spElt; spElt = path.NextFatherElement())
  {
    CATIPLMNavOccurrence_var spOcc = spElt;
    if (!spOcc) continue;
    CATIPLMNavReference *pRef = NULL;
    if (SUCCEEDED(spOcc->GetRelatedReference(pRef)) && pRef)
    {
      ioCtx.spPipePart = pRef;
      pRef->Release();
      if (!!ioCtx.spPipePart) break;
    }
  }
  return InitFromPart(ioCtx, spActive, oMsg);
}

HRESULT HWOCataBuilderCAA::InitFromPart(HWOCataBuildContext &ioCtx, const CATIMmiMechanicalFeature_var &iPart, std::string &oMsg)
{
  ioCtx.spPart = iPart;
  if (!ioCtx.spPart) { oMsg = "MechanicalPart not reachable"; return E_FAIL; }
  if (FAILED(ioCtx.spPart->GetPrtContainer(ioCtx.spContainer)) || !ioCtx.spContainer) { oMsg = "Spec container not found"; return E_FAIL; }
  ioCtx.spParmFactory = ioCtx.spContainer;                                    // [C] "fact = cont" (REF CATICkeParmFactory)
  ioCtx.spRelFactory  = ioCtx.spContainer;                                    // [D] same container pattern
  ioCtx.spGSMFactory  = ioCtx.spContainer;                                    // [E] QI on spec container (HWO v05 pattern)
  ioCtx.spPrtFactory  = ioCtx.spContainer;                                    // [E]
  ioCtx.spAxisFactory = ioCtx.spContainer;                                    // [E]
  ioCtx.spPublisher   = ioCtx.spPart;                                         // [D] parameters/relations under the part
  if (!ioCtx.spParmFactory || !ioCtx.spRelFactory || !ioCtx.spGSMFactory || !ioCtx.spPrtFactory || !ioCtx.spAxisFactory || !ioCtx.spPublisher)
  { oMsg = "Knowledge / GSD / Part Design / axis-system factory not available on the part container"; return E_FAIL; }
  oMsg = "OK";
  return S_OK;
}

// ---------------------------------------------------------------------
// build state
// ---------------------------------------------------------------------
namespace {

struct St
{
  HWOCataBuildContext &c; HWOCataBuildReport &r; const Script &s;
  std::map<std::string, CATICkeParm_var> parms;            // published PARAM + VAR parameters by name
  int seq;
  St(HWOCataBuildContext &cc, HWOCataBuildReport &rr, const Script &ss) : c(cc), r(rr), s(ss), seq(0) {}
  std::string Name(const std::string &base) { char b[16]; snprintf(b, sizeof b, ".%d", ++seq); return base + b; }
};

CATUnicodeString U(const std::string &s) { return CATUnicodeString(s.c_str()); }
std::string Paren(const std::string &tok) { return (!tok.empty() && tok[0] == '-') ? "(" + tok + ")" : tok; }

void SetName(const CATBaseUnknown_var &iObj, const std::string &iName)
{
  CATIAlias_var spAlias = iObj;                                               // [D] REF CATIAlias::SetAlias
  if (!!spAlias) spAlias->SetAlias(U(iName));
}

HRESULT InsertWire(St &st, const CATIMmiMechanicalFeature_var &iFeat, const std::string &iName)
{
  CATIGSMUseProceduralView_var spPV = iFeat;                                  // [C] REF CATIGSMUseProceduralView
  if (!spPV) return E_FAIL;
  CATIMmiMechanicalFeature_var spNone;
  HRESULT hr = spPV->InsertInProceduralView(st.c.spGeomSet, FALSE, spNone);   // factory never aggregates [C]
  SetName(iFeat, iName);
  return hr;
}

// --- Knowledge -------------------------------------------------------
HRESULT Formula(St &st, const CATICkeParm_var &iOut, const std::string &iBody, const std::string &iRel, bool iRule = false, const std::string &iOutName = "")
{
  std::vector<std::string> in = FormulaInputs(iBody);
  CATLISTV(CATBaseUnknown_var) inputs;
  for (size_t i = 0; i < in.size(); i++)
  {
    std::map<std::string, CATICkeParm_var>::iterator it = st.parms.find(in[i]);
    if (it == st.parms.end()) { st.r.errors.push_back("unresolved parameter " + in[i] + " in " + iRel); return E_FAIL; }
    inputs.Append(it->second);
  }
  CATICkeRelation_var spRel;
  if (!iRule)
  {
    spRel = st.c.spRelFactory->CreateFormula(U(iRel), U(""), U(""), iOut, &inputs, U(iBody), st.c.spPublisher);   // [C] REF-KREL
    st.r.formulas++;
  }
  else
  {
    CATICkeParm_var spOut = iOut;                                              // the rule writes its output parameter
    inputs.Append(spOut);
    spRel = st.c.spRelFactory->CreateProgram(U(iRel), U(""), U(""), &inputs, U(RuleBody(iOutName, iBody)), st.c.spPublisher);   // [C] REF-KREL
    st.r.rules++;
  }
  if (!spRel) { st.r.errors.push_back("formula rejected: " + iRel + " = " + iBody); return E_FAIL; }
  st.c.spPublisher->AppendElement(spRel);                                      // [E] aggregation of the relation
  return S_OK;
}

// new (unpublished) parameter for a geometric input: number or "<token> * 1mm" formula
enum Kind { LENGTH, REAL, ANGLE };
CATICkeParm_var Input(St &st, const std::string &tok, Kind k, const std::string &name)
{
  double v = 0;
  bool num = TokenNumber(tok, v);
  if (!num && !TokenValue(st.s, tok, v)) { st.r.errors.push_back("unknown value token " + tok + " (" + name + ")"); return NULL_var; }
  CATICkeParm_var p;
  if (k == LENGTH) p = st.c.spParmFactory->CreateLength(U(name), v / 1000.0);                 // [C] MKS
  else if (k == ANGLE) p = st.c.spParmFactory->CreateAngle(U(name), v * 3.14159265358979323846 / 180.0);   // [C] MKS (radian)
  else p = st.c.spParmFactory->CreateReal(U(name), v);
  if (!p) { st.r.errors.push_back("cannot create parameter " + name); return NULL_var; }
  if (!num)
  {
    std::string body = k == LENGTH ? tok + " * 1mm" : (k == ANGLE ? tok + " * 1deg" : tok);
    if (FAILED(Formula(st, p, body, "HWO_" + name))) return NULL_var;
  }
  return p;
}
// Length parameter from an expression of tokens (value computed by the caller, mm)
CATICkeParm_var LengthExpr(St &st, const std::string &expr, double valueMm, const std::string &name)
{
  CATICkeParm_var p = st.c.spParmFactory->CreateLength(U(name), valueMm / 1000.0);
  if (!p) return NULL_var;
  if (FAILED(Formula(st, p, "(" + expr + ") * 1mm", "HWO_" + name))) return NULL_var;
  return p;
}
CATICkeParm_var RealExpr(St &st, const std::string &expr, double value, const std::string &name)
{
  CATICkeParm_var p = st.c.spParmFactory->CreateReal(U(name), value);
  if (!p) return NULL_var;
  if (FAILED(Formula(st, p, expr, "HWO_" + name))) return NULL_var;
  return p;
}
bool Vals(St &st, const std::vector<std::string> &t, double *v)
{
  for (size_t i = 0; i < t.size(); i++) if (!TokenValue(st.s, t[i], v[i])) { st.r.errors.push_back("unknown value token " + t[i]); return false; }
  return true;
}
std::vector<std::string> V3(const std::string *txt) { return txt ? SplitList(*txt, ',') : std::vector<std::string>(); }

// --- GSD wireframe ----------------------------------------------------
CATIMmiMechanicalFeature_var Point(St &st, const std::vector<std::string> &t, const std::string &name)
{
  if (t.size() != 3) { st.r.errors.push_back("bad point " + name); return NULL_var; }
  CATICkeParm_var x = Input(st, t[0], LENGTH, name + "_X"), y = Input(st, t[1], LENGTH, name + "_Y"), z = Input(st, t[2], LENGTH, name + "_Z");
  if (!x || !y || !z) return NULL_var;
  CATIGSMUsePointCoord_var spP = st.c.spGSMFactory->CreatePoint(x, y, z);   // [C] REF-GSD CreatePoint(3 x CATICkeParm_var)
  CATIMmiMechanicalFeature_var f = spP;
  if (!f || FAILED(InsertWire(st, f, name))) { st.r.errors.push_back("point " + name); return NULL_var; }
  st.r.points++;
  return f;
}
CATIGSMUseDirection_var Direction(St &st, const std::vector<std::string> &t, const std::string &name)
{
  if (t.size() != 3) { st.r.errors.push_back("bad direction " + name); return NULL_var; }
  CATICkeParm_var x = Input(st, t[0], REAL, name + "_DX"), y = Input(st, t[1], REAL, name + "_DY"), z = Input(st, t[2], REAL, name + "_DZ");
  if (!x || !y || !z) return NULL_var;
  return st.c.spGSMFactory->CreateDirection(x, y, z);                         // [C] REF-GSD CreateDirection(3 x CATICkeParm_var); [E] Real components
}
CATIMmiMechanicalFeature_var Line(St &st, const CATIMmiMechanicalFeature_var &pt, const CATIGSMUseDirection_var &dir, const std::string &lenTok, const std::string &name)
{
  CATICkeParm_var s = Input(st, "0", LENGTH, name + "_S"), e = Input(st, lenTok, LENGTH, name + "_E");
  if (!pt || !dir || !s || !e) return NULL_var;
  CATIGSMUseLinePtDir_var spL = st.c.spGSMFactory->CreateLine(pt, dir, s, e, CATGSMSameOrientation, NULL_var);   // [C] REF-GSD
  CATIMmiMechanicalFeature_var f = spL;
  if (!f || FAILED(InsertWire(st, f, name))) { st.r.errors.push_back("line " + name); return NULL_var; }
  return f;
}
// plane  n . X = n . P + off   (equation plane: A,B,C reals, D length [C])
CATIMmiMechanicalFeature_var PlaneAt(St &st, const std::vector<std::string> &n, const std::vector<std::string> &p, const std::string &offTok, const std::string &name)
{
  double nv[3], pv[3], off = 0;
  if (n.size() != 3 || p.size() != 3 || !Vals(st, n, nv) || !Vals(st, p, pv)) return NULL_var;
  if (!offTok.empty() && !TokenValue(st.s, offTok, off)) { st.r.errors.push_back("unknown value token " + offTok); return NULL_var; }
  CATICkeParm_var a = Input(st, n[0], REAL, name + "_A"), b = Input(st, n[1], REAL, name + "_B"), c = Input(st, n[2], REAL, name + "_C");
  std::string expr = Paren(n[0]) + " * " + Paren(p[0]) + " + " + Paren(n[1]) + " * " + Paren(p[1]) + " + " + Paren(n[2]) + " * " + Paren(p[2]);
  if (!offTok.empty()) expr += " + " + Paren(offTok);
  CATICkeParm_var d = LengthExpr(st, expr, nv[0] * pv[0] + nv[1] * pv[1] + nv[2] * pv[2] + off, name + "_D");
  if (!a || !b || !c || !d) return NULL_var;
  CATIGSMUsePlaneEquation_var spPl = st.c.spGSMFactory->CreatePlane(a, b, c, d);   // [C] REF-GSD CreatePlane(A,B,C,D)
  CATIMmiMechanicalFeature_var f = spPl;
  if (!f || FAILED(InsertWire(st, f, name))) { st.r.errors.push_back("plane " + name); return NULL_var; }
  return f;
}
// circle: center point, axis line through the center (plane normal), radius
CATIMmiMechanicalFeature_var Circle(St &st, const std::vector<std::string> &c, const std::vector<std::string> &n, const std::string &rTok,
                                    const std::string &name, CATIMmiMechanicalFeature_var *oCenter = NULL, CATIMmiMechanicalFeature_var *oAxis = NULL)
{
  CATIMmiMechanicalFeature_var ctr = Point(st, c, name + "_Ctr");
  CATIGSMUseDirection_var dir = Direction(st, n, name + "_N");
  CATIMmiMechanicalFeature_var ax = Line(st, ctr, dir, "10", name + "_Ax");
  CATICkeParm_var r = Input(st, rTok, LENGTH, name + "_R");
  if (!ctr || !ax || !r) return NULL_var;
  CATIGSMUseCircleCenterAxis_var spC = st.c.spGSMFactory->CreateCircle(ax, ctr, r, FALSE);   // [C] REF-GSD circle "from point and axis"
  CATIMmiMechanicalFeature_var f = spC;
  if (!f || FAILED(InsertWire(st, f, name))) { st.r.errors.push_back("circle " + name); return NULL_var; }
  if (oCenter) *oCenter = ctr;
  if (oAxis) *oAxis = ax;
  return f;
}
CATIMmiMechanicalFeature_var Polyline(St &st, const std::string *pts, const std::string *rads, const std::string &name)
{
  if (!pts) { st.r.errors.push_back("polyline without points " + name); return NULL_var; }
  std::vector<std::string> P = SplitList(*pts, ';'), R = rads ? SplitList(*rads, ';') : std::vector<std::string>();
  CATLISTV(CATIMmiMechanicalFeature_var) lp;
  CATCkeListOf(Parm) lr;
  for (size_t i = 0; i < P.size(); i++)
  {
    char b[16]; snprintf(b, sizeof b, "_Q%d", (int)i);
    CATIMmiMechanicalFeature_var q = Point(st, SplitList(P[i], ','), name + b);
    if (!q) return NULL_var;
    lp.Append(q);
    double rv = 0;
    if (i < R.size() && TokenValue(st.s, R[i], rv) && rv > 0)
    { char rb[16]; snprintf(rb, sizeof rb, "_RAD%d", (int)i); lr.Append(Input(st, R[i], LENGTH, name + rb)); }
    else lr.Append(NULL_var);                                                  // [C] "Radius can be NULL_var"
  }
  CATIGSMUsePolyline_var spPoly = st.c.spGSMFactory->CreatePolyline(lp, lr, NULL_var);   // [C] REF-GSD CreatePolyline
  if (!spPoly) { st.r.errors.push_back("polyline " + name); return NULL_var; }
  spPoly->SetClosure(TRUE);                                                     // [C] REF CATIGSMUsePolyline::SetClosure
  CATIMmiMechanicalFeature_var f = spPoly;
  if (!f || FAILED(InsertWire(st, f, name))) { st.r.errors.push_back("polyline " + name); return NULL_var; }
  return f;
}

// parametric axis system: origin + primary unit vector p used as X (P-point) or Z (sphere)
//   u = unit(ref x p), w = p x u  (ref = Z, or X when p is close to Z) -> right handed (p,u,w) or (u,w,p)
CATIMf3DAxisSystem_var AxisSystem(St &st, const std::vector<std::string> &o, const std::vector<std::string> &p, bool pIsZ, const std::string &name)
{
  double pv[3];
  if (o.size() != 3 || p.size() != 3 || !Vals(st, p, pv)) return NULL_var;
  std::string a = Paren(p[0]), b = Paren(p[1]), c = Paren(p[2]);
  std::string ut[3], wt[3]; double uv[3], wv[3];
  if (std::fabs(pv[2]) < 0.9)
  {
    double n1 = std::sqrt(pv[0] * pv[0] + pv[1] * pv[1]); std::string N = "sqrt(" + a + " ** 2 + " + b + " ** 2)";
    ut[0] = "-" + b + " / " + N; ut[1] = a + " / " + N; ut[2] = "0";
    wt[0] = "-" + c + " * " + a + " / " + N; wt[1] = "-" + c + " * " + b + " / " + N; wt[2] = "(" + a + " ** 2 + " + b + " ** 2) / " + N;
    uv[0] = -pv[1] / n1; uv[1] = pv[0] / n1; uv[2] = 0;
    wv[0] = -pv[2] * pv[0] / n1; wv[1] = -pv[2] * pv[1] / n1; wv[2] = (pv[0] * pv[0] + pv[1] * pv[1]) / n1;
  }
  else
  {
    double n2 = std::sqrt(pv[1] * pv[1] + pv[2] * pv[2]); std::string N = "sqrt(" + b + " ** 2 + " + c + " ** 2)";
    ut[0] = "0"; ut[1] = "-" + c + " / " + N; ut[2] = b + " / " + N;
    wt[0] = "(" + b + " ** 2 + " + c + " ** 2) / " + N; wt[1] = "-" + a + " * " + b + " / " + N; wt[2] = "-" + a + " * " + c + " / " + N;
    uv[0] = 0; uv[1] = -pv[2] / n2; uv[2] = pv[1] / n2;
    wv[0] = (pv[1] * pv[1] + pv[2] * pv[2]) / n2; wv[1] = -pv[0] * pv[1] / n2; wv[2] = -pv[0] * pv[2] / n2;
  }
  bool constant = true; double tmp;
  for (int i = 0; i < 3; i++) if (!TokenNumber(p[i], tmp)) constant = false;
  CATICkeParm_var prm[4][3];
  static const char *XYZ[] = { "X", "Y", "Z" };
  for (int i = 0; i < 3; i++) prm[0][i] = Input(st, o[i], LENGTH, name + "_O" + XYZ[i]);
  // rows 1..3 = X, Y, Z axes
  for (int i = 0; i < 3; i++)
  {
    CATICkeParm_var P = Input(st, p[i], REAL, name + "_P" + XYZ[i]);
    CATICkeParm_var Uu = constant ? st.c.spParmFactory->CreateReal(U(name + "_U" + XYZ[i]), uv[i]) : RealExpr(st, ut[i], uv[i], name + "_U" + XYZ[i]);
    CATICkeParm_var W = constant ? st.c.spParmFactory->CreateReal(U(name + "_W" + XYZ[i]), wv[i]) : RealExpr(st, wt[i], wv[i], name + "_W" + XYZ[i]);
    if (!pIsZ) { prm[1][i] = P; prm[2][i] = Uu; prm[3][i] = W; }              // X = p, Y = u, Z = w
    else       { prm[1][i] = Uu; prm[2][i] = W; prm[3][i] = P; }              // X = u, Y = w, Z = p
  }
  for (int r = 0; r < 4; r++) for (int i = 0; i < 3; i++) if (!prm[r][i]) return NULL_var;
  CATIMf3DAxisSystem_var spAxis;
  if (FAILED(st.c.spAxisFactory->CreateAxisSystem(prm, spAxis)) || !spAxis)     // [C] REF-AXS CreateAxisSystem(CATICkeParm_var[4][3]) — parameters must have no parent
  { st.r.errors.push_back("axis system " + name); return NULL_var; }
  SetName(spAxis, name);
  st.r.axisSystems++;
  return spAxis;
}

// --- Part Design ------------------------------------------------------
HRESULT Prism(St &st, const ScriptOp &op, const CATBaseUnknown_var &profile, const CATIMmiMechanicalFeature_var &dirLine,
              const CATIMmiMechanicalFeature_var &endPlane)
{
  CATIMmiMechanicalFeature_var f = op.neg ? st.c.spPrtFactory->CreatePocket(profile) : st.c.spPrtFactory->CreatePad(profile);   // [C] REF-PDG; [E] wireframe profile accepted
  CATIPdgUsePrism_var spPr = f;
  if (!spPr) { st.r.errors.push_back(op.id + ": pad/pocket not created"); return E_FAIL; }
  spPr->ModifyDirection(CATBaseUnknown_var(dirLine));                           // [C] REF-PRISM element as direction reference
  spPr->ModifyStartType(catOffsetLimit);                                        // [C] names, REF-LIM CatLimitMode
  spPr->ModifyStartOffset(0.0);                                                 // starts on the profile plane
  spPr->ModifyEndType(catUpToPlaneLimit);                                       // length = parametric end plane
  spPr->ModifyEndInit(CATBaseUnknown_var(endPlane));
  SetName(f, op.id + (op.neg ? "_Pocket" : "_Pad"));
  if (op.neg) st.r.pockets++; else st.r.pads++;
  return S_OK;
}
HRESULT Revol(St &st, const ScriptOp &op, const CATBaseUnknown_var &profile, const CATIMmiMechanicalFeature_var &axisLine, const std::string &angTok)
{
  CATIMmiMechanicalFeature_var f = op.neg ? st.c.spPrtFactory->CreateGroove(profile) : st.c.spPrtFactory->CreateShaft(profile);   // [C] REF-PDG
  CATIPdgUseRevol_var spRv = f;
  if (!spRv) { st.r.errors.push_back(op.id + ": shaft/groove not created"); return E_FAIL; }
  spRv->ModifyAxis(CATBaseUnknown_var(axisLine));                               // [C] REF-REVOL
  spRv->ModifyStartAngle(0.0);
  double ang = 360;
  if (!TokenValue(st.s, angTok, ang)) { st.r.errors.push_back(op.id + ": angle " + angTok); return E_FAIL; }
  spRv->ModifyEndAngle(ang);                                                    // [E] degree value
  double tmp;
  if (!TokenNumber(angTok, tmp))
  {
    CATICkeParm_var spAng = spRv->GetEndAngleParm();                            // [C] "Returns the first angle parameter"
    if (!spAng || FAILED(Formula(st, spAng, angTok + " * 1deg", "HWO_" + op.id + "_Angle"))) st.r.notes.push_back(op.id + ": angle not formula-driven");
  }
  SetName(f, op.id + (op.neg ? "_Groove" : "_Shaft"));
  if (op.neg) st.r.grooves++; else st.r.shafts++;
  return S_OK;
}
HRESULT Close(St &st, const ScriptOp &op, const CATIMmiMechanicalFeature_var &surface, const char *what)
{
  if (op.neg) { st.r.notes.push_back(op.id + ": negative " + std::string(what) + " not built (no remove-volume rule yet)"); return S_FALSE; }
  CATIMmiMechanicalFeature_var f = st.c.spPrtFactory->CreateCloseSurface(CATBaseUnknown_var(surface));   // [C] REF-PDG CreateCloseSurface
  if (!f) { st.r.errors.push_back(op.id + ": close surface"); return E_FAIL; }
  SetName(f, op.id + "_" + what);
  st.r.closes++;
  return S_OK;
}

HRESULT DoOp(St &st, const ScriptOp &op)
{
  const std::string &id = op.id;
  const std::string *prof = op.get("prof");
  if (op.kind == "PAD")
  {
    std::vector<std::string> n = V3(op.get("n"));
    const std::string *len = op.get("len");
    if (!len) { st.r.errors.push_back(id + ": no length"); return E_FAIL; }
    CATIMmiMechanicalFeature_var profile, ctr, base;
    std::vector<std::string> p0;
    if (prof && *prof == "CIRCLE") { p0 = V3(op.get("c")); profile = Circle(st, p0, n, op.get("r") ? *op.get("r") : "", id + "_Prof", &ctr); base = ctr; }
    else
    {
      profile = Polyline(st, op.get("pts"), op.get("rads"), id + "_Prof");
      if (op.get("pts")) p0 = SplitList(SplitList(*op.get("pts"), ';')[0], ',');
      base = Point(st, p0, id + "_Base");
    }
    if (!profile || !base) return E_FAIL;
    CATIGSMUseDirection_var dir = Direction(st, n, id + "_Dir");
    CATIMmiMechanicalFeature_var dirLine = Line(st, base, dir, *len, id + "_DirLine");
    CATIMmiMechanicalFeature_var endPlane = PlaneAt(st, n, p0, *len, id + "_End");
    if (!dirLine || !endPlane) return E_FAIL;
    return Prism(st, op, profile, dirLine, endPlane);
  }
  if (op.kind == "SHAFT")
  {
    CATIMmiMechanicalFeature_var profile;
    if (prof && *prof == "CIRCLE") profile = Circle(st, V3(op.get("c")), V3(op.get("n")), op.get("r") ? *op.get("r") : "", id + "_Prof");
    else profile = Polyline(st, op.get("pts"), op.get("rads"), id + "_Prof");
    CATIMmiMechanicalFeature_var axO = Point(st, V3(op.get("ax_o")), id + "_AxO");
    CATIGSMUseDirection_var axD = Direction(st, V3(op.get("ax_d")), id + "_AxD");
    CATIMmiMechanicalFeature_var axis = Line(st, axO, axD, "10", id + "_Axis");
    if (!profile || !axis || !op.get("ang")) return E_FAIL;
    return Revol(st, op, profile, axis, *op.get("ang"));
  }
  if (op.kind == "LOFT")
  {
    CATLISTV(CATIMmiMechanicalFeature_var) sections, guides;
    const std::string *shape = op.get("shape");
    if (shape && *shape == "PYR")
    {
      CATIMmiMechanicalFeature_var a = Polyline(st, op.get("lo"), NULL, id + "_Lo"), b = Polyline(st, op.get("hi"), NULL, id + "_Hi");
      if (!a || !b) return E_FAIL;
      sections.Append(a); sections.Append(b);
    }
    else
    {
      std::vector<std::string> n = V3(op.get("n"));
      CATIMmiMechanicalFeature_var a = Circle(st, V3(op.get("c0")), n, op.get("r0") ? *op.get("r0") : "", id + "_S0");
      CATIMmiMechanicalFeature_var b = Circle(st, V3(op.get("c1")), n, op.get("r1") ? *op.get("r1") : "", id + "_S1");
      if (!a || !b) return E_FAIL;
      sections.Append(a); sections.Append(b);
    }
    CATIGSMUseLoft_var spLoft = st.c.spGSMFactory->CreateLoft(sections, guides);   // [C] REF-GSD CreateLoft(sections, guides)
    CATIMmiMechanicalFeature_var lf = spLoft;
    if (!lf || FAILED(InsertWire(st, lf, id + "_Loft"))) { st.r.errors.push_back(id + ": loft"); return E_FAIL; }
    st.r.lofts++;
    return Close(st, op, lf, "Loft");
  }
  if (op.kind == "SPHERE")
  {
    std::vector<std::string> c = V3(op.get("c")), n = V3(op.get("n"));
    CATIMmiMechanicalFeature_var ctr = Point(st, c, id + "_Ctr");
    CATIMf3DAxisSystem_var axs = AxisSystem(st, c, n, true, id + "_Axis");
    CATICkeParm_var r = Input(st, op.get("r") ? *op.get("r") : "", LENGTH, id + "_R");
    CATICkeParm_var a1 = Input(st, op.get("lat0") ? *op.get("lat0") : "-90", ANGLE, id + "_Lat0");
    CATICkeParm_var a2 = Input(st, op.get("lat1") ? *op.get("lat1") : "90", ANGLE, id + "_Lat1");
    CATICkeParm_var a3 = Input(st, "0", ANGLE, id + "_Mer0"), a4 = Input(st, "360", ANGLE, id + "_Mer1");
    if (!ctr || !axs || !r || !a1 || !a2 || !a3 || !a4) return E_FAIL;
    CATIMmiMechanicalFeature_var axf = axs;
    CATIGSMUseSphere_var spS = st.c.spGSMFactory->CreateSphere(ctr, axf, r, a1, a2, a3, a4);   // [C] REF-GSD CreateSphere; [E] iAxis = axis system, poles on Z
    CATIMmiMechanicalFeature_var sf = spS;
    if (!sf || FAILED(InsertWire(st, sf, id + "_Sphere"))) { st.r.errors.push_back(id + ": sphere"); return E_FAIL; }
    st.r.spheres++;
    return Close(st, op, sf, "Sphere");
  }
  st.r.errors.push_back(id + ": unknown operation " + op.kind);
  return E_FAIL;
}

HRESULT Connector(St &st, const ScriptAxis &ax)
{
  char nb[16]; snprintf(nb, sizeof nb, "P%d", ax.n);
  std::vector<std::string> o(ax.pos, ax.pos + 3), d(ax.dir, ax.dir + 3);
  CATIMmiMechanicalFeature_var pt = Point(st, o, std::string(nb) + "_Pt");
  CATIMf3DAxisSystem_var axs = AxisSystem(st, o, d, false, nb);                 // X axis = P-point direction
  if (!pt || !axs) return E_FAIL;
  if (ax.conn.empty()) return S_OK;
  if (!st.c.spPipePart) { st.r.notes.push_back(std::string(nb) + " " + ax.conn + ": connector not created (part is not a piping part)"); return S_FALSE; }
  double pv[3], dv[3];
  if (!Vals(st, o, pv) || !Vals(st, d, dv)) return E_FAIL;
  // orientation (Z) = w of the axis system rule (perpendicular to the alignment)
  double wv[3];
  if (std::fabs(dv[2]) < 0.9) { double n1 = std::sqrt(dv[0] * dv[0] + dv[1] * dv[1]); wv[0] = -dv[2] * dv[0] / n1; wv[1] = -dv[2] * dv[1] / n1; wv[2] = (dv[0] * dv[0] + dv[1] * dv[1]) / n1; }
  else { double n2 = std::sqrt(dv[1] * dv[1] + dv[2] * dv[2]); wv[0] = (dv[1] * dv[1] + dv[2] * dv[2]) / n2; wv[1] = -dv[0] * dv[1] / n2; wv[2] = -dv[0] * dv[2] / n2; }
  CATMathPoint org(pv[0], pv[1], pv[2]);                                          // [E] model unit mm
  CATMathVector align(dv[0], dv[1], dv[2]), orient(wv[0], wv[1], wv[2]);
  CATIPipPipingPortRef::CATPipGeomPortTypeEnum type = CATIPipPipingPortRef::CatPipPartPort;
  CATIPipPipingPortRef *pPort = NULL;
  HRESULT hr = st.c.spPipePart->CreatePort(org, align, orient, type, U(nb), pPort);   // [C] REF-PIPE CreatePort
  if (FAILED(hr) || !pPort) { st.r.errors.push_back(std::string(nb) + ": CreatePort failed"); return E_FAIL; }
  pPort->Release();
  st.r.connectors++;
  st.r.notes.push_back(std::string(nb) + " " + ax.conn + ": connector placed at the current configuration (not formula-linked) [E]");
  return S_OK;
}

HRESULT DesignTable(St &st, const DesignTableData &dt, int row)
{
  std::string cat = st.s.category;
  for (size_t i = 0; i < cat.size(); i++) if (cat[i] == '/' || cat[i] == '\\' || cat[i] == ':' || cat[i] == ' ') cat[i] = '_';
  std::string path = st.c.workDir + "/HWO_DT" + cat + ".txt";
  FILE *f = fopen(path.c_str(), "wb");
  if (!f) { st.r.errors.push_back("cannot write design table sheet " + path); return E_FAIL; }
  std::string text = DesignTableText(dt);
  fwrite(text.data(), 1, text.size(), f); fclose(f);
  CATIDesignTable_var spDT = st.c.spRelFactory->CreateDesignTable(U("HWO_DesignTable"), U(st.s.category), U(path), 1, 0);   // [C] REF-KREL (text sheet, embedded)
  if (!spDT) { st.r.errors.push_back("CreateDesignTable failed (" + path + ")"); return E_FAIL; }
  for (int k = 1; k <= dt.nPara; k++)
  {
    char b[16]; snprintf(b, sizeof b, "PARA%d", k);
    std::map<std::string, CATICkeParm_var>::iterator it = st.parms.find(b);
    if (it != st.parms.end()) spDT->AddAssociation(U(b), it->second);          // [C] REF-DT AddAssociation(column, parameter)
  }
  if (st.parms.count("ANGL")) spDT->AddAssociation(U("ANGL"), st.parms["ANGL"]);
  if (st.parms.count("DDRADIUS")) spDT->AddAssociation(U("DDRADIUS"), st.parms["DDRADIUS"]);
  st.c.spPublisher->AppendElement(spDT);                                        // [E] aggregation
  spDT->SetCurrentConfiguration(row + 2);                                       // [D] row 1 = column titles ("rowNb has to be > 1")
  return S_OK;
}

} // namespace

// ---------------------------------------------------------------------
HRESULT HWOCataBuilderCAA::Build(HWOCataBuildContext &ioCtx, const Script &s, const DesignTableData *iDT, int iRow, HWOCataBuildReport &oRep)
{
  St st(ioCtx, oRep, s);
  if (!s.errors.empty())
  {
    for (size_t i = 0; i < s.errors.size(); i++) oRep.errors.push_back("catalogue: " + s.errors[i]);
    oRep.notes.push_back("component has DATAL errors: built without the failing primitives / P-points");
  }
  HRESULT hr = S_OK;
  CATTry
  {
    // geometrical set for the wireframe
    CATIMmiUseSetFactory_var spSetFactory = ioCtx.spContainer;                 // [C] implemented by the specification container
    std::string comp = s.comp; if (!comp.empty() && comp[0] == '/') comp = comp.substr(1);
    if (!spSetFactory || FAILED(spSetFactory->CreateGeometricalSet(U("HWO_Catalogue_" + comp), ioCtx.spPart, ioCtx.spGeomSet, -1)) || !ioCtx.spGeomSet)
    { oRep.errors.push_back("cannot create the geometrical set"); return E_FAIL; }

    // 1. user parameters (Design Table columns)
    for (size_t i = 0; i < s.params.size(); i++)
    {
      const ScriptParam &p = s.params[i];
      CATICkeParm_var spP = p.isString ? ioCtx.spParmFactory->CreateString(U(p.name), U(p.sval))     // [C]
                                       : ioCtx.spParmFactory->CreateReal(U(p.name), p.dval);         // [C] Real, value in mm / degree
      if (!spP) { oRep.errors.push_back("parameter " + p.name); continue; }
      ioCtx.spPublisher->AppendElement(spP);                                    // [C] REF CATIParmPublisher::AppendElement
      st.parms[p.name] = spP; oRep.params++;
    }
    // 2. intermediate parameters + formulas (script order = dependency order)
    for (size_t i = 0; i < s.vars.size(); i++)
    {
      const ScriptVar &v = s.vars[i];
      CATICkeParm_var spV = ioCtx.spParmFactory->CreateReal(U(v.name), v.value);
      if (!spV) { oRep.errors.push_back("parameter " + v.name); continue; }
      ioCtx.spPublisher->AppendElement(spV);
      st.parms[v.name] = spV; oRep.params++;
      Formula(st, spV, v.formula, "HWO_" + v.name, v.kind == 'R', v.name);
    }
    // 3. P-points: axis systems + connectors
    for (size_t i = 0; i < s.axes.size(); i++) Connector(st, s.axes[i]);
    // 4. solids
    for (size_t i = 0; i < s.ops.size(); i++) DoOp(st, s.ops[i]);
    for (size_t i = 0; i < s.skips.size(); i++) oRep.notes.push_back("not modelled (AVEVA representation only): " + s.skips[i]);
    // 5. design table of the category
    if (iDT && !iDT->names.empty()) DesignTable(st, *iDT, iRow);
    // 6. update
    CATIUseEntity_var spEnt = ioCtx.spPart;
    if (!!spEnt) hr = DataCommonProtocolServices::Update(spEnt);               // [C] signature (HWO v05)
  }
  CATCatch(CATError, pError)
  {
    oRep.errors.push_back("CATIA error during the build");
    hr = CATReturnError(pError);
  }
  CATEndTry;
  if (SUCCEEDED(hr) && !oRep.errors.empty()) hr = S_FALSE;
  return hr;
}
