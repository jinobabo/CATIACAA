// =====================================================================
// HWOPipeNativeBuilder.cpp  (HWO Piping Native v01) — see header
// Evidence tags: [C] refman R2026x signature (Source\win_b64.doc\generated\refman, L1Class.txt + framework pages)
//                [D] derived from refman text / HWO v03-v05 CAA pattern    [E] estimate — verify at RADE build / first run
// Refs: PIPE CATPipeTubeDesignUseItf: CATIPipFactory, CATIPipRigidPipeReference, CATIPipPipeInstance, CATIPipPartInstance, CATIPipPartReference
//       PRD  ProductStructureUseItf: CATPrdFactory, CATIPrd3DPartReferenceFactory, CATIPrdAggregatedRepresentations
//            ProductStructureInterfaces: CATIPLMProducts, CATIPrdIterator · PLMModelerBaseInterfaces: CATIMovable
//       GSD  CATGSMUseItf: CATIGSMUseFactory (CreatePoint(double*), CreateLine(double*,double*), CreatePolyline, CreateLoft)
//       PDG  CATPartUseItf: CATIPdgUsePrtFactory (CreatePad, CreateShaft, CreateCloseSurface), CATIPdgUsePrism, CATIPdgUseRevol
// =====================================================================
#include "HWOPipeNativeBuilder.h"

#include "CATUnicodeString.h"
#include "CATMathPoint.h"
#include "CATMathVector.h"
#include "CATMathDirection.h"
#include "CATMathTransformation.h"
#include "CATFrmEditor.h"                 // CATAfrFoundation
#include "CATPathElement.h"               // CATVisItf
#include "CATIAlias.h"                    // ObjectModelerSystem
#include "CATOmbLifeCycleRootsBag.h"      // ObjectModelerBase
#include "CATIPLMNavOccurrence.h"         // CATPLMComponentInterfaces
#include "CATIPLMNavReference.h"
#include "CATIPLMNavRepReference.h"
#include "CATGlobalFunctions.h"           // KnowledgeInterfaces
#include "CATITypeDictionary.h"
#include "CATIType.h"
#include "CATPrdFactory.h"                // ProductStructureUseItf
#include "CATIPrd3DPartReferenceFactory.h"
#include "CATIPrdAggregatedRepresentations.h"
#include "CATIPrdIterator.h"              // ProductStructureInterfaces
#include "CATIMovable.h"                  // PLMModelerBaseInterfaces
#include "CATIMmiPrtContainer.h"          // CATMecModUseItf
#include "CATIMmiUseSetFactory.h"
#include "CATIGSMUseProceduralView.h"     // CATGSMUseItf
#include "CATIGSMUsePoint.h"
#include "CATIGSMUsePolyline.h"
#include "CATIGSMUseLoft.h"
#include "CATIPdgUsePrism.h"              // CATPartUseItf
#include "CATIPdgUseRevol.h"
#include "CATPdgUseLimitDef.h"            // CatLimitMode  [E] header name (same as HWOCataImport v03)
#include "CATIPipFactory.h"               // CATPipeTubeDesignUseItf
#include "CATIPipPipeInstance.h"
#include "CATIPipPartInstance.h"
#include "CATIPipPipingPortRef.h"

#include <cmath>
#include <cstdio>

using namespace HWOPN;

std::string HWOPNReport::Text() const
{
  char b[700];
  snprintf(b, sizeof b,
           "References %d (failed %d)  Shaft %d  Pad %d  Loft %d  Envelope box %d  shape failures %d  Ports %d (failed %d)\n"
           "Parts %d (failed %d)  Rigid pipes %d (failed %d)  nodes %d  bend radii %d  Connections %d (failed %d)\n",
           refs, refsFail, shafts, pads, lofts, envelopes, opFail, ports, portFail, parts, partFail, pipes, pipeFail, nodes, bendRadii, conns, connFail);
  std::string t(b);
  for (size_t i = 0; i < notes.size(); i++) t += "NOTE  " + notes[i] + "\n";
  for (size_t i = 0; i < errors.size() && i < 200; i++) t += "ERROR " + errors[i] + "\n";
  if (errors.size() > 200) t += "ERROR ... (" + std::to_string(errors.size() - 200) + " more)\n";
  return t;
}

// ---------------------------------------------------------------------
// father product = reference of the UI-active product occurrence
// ---------------------------------------------------------------------
HRESULT HWOPipeNativeBuilder::FatherFromUIActive(CATIPLMProducts_var &oFather, std::string &oMsg)
{
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) { oMsg = "No current editor"; return E_FAIL; }
  CATPathElement path = pEditor->GetUIActiveObject();                    // [C] UI-active path (HWO v05 pattern)
  path.InitToLeafElement();
  for (CATBaseUnknown_var spElt = path.NextFatherElement(); !!spElt; spElt = path.NextFatherElement())
  {
    CATIPLMNavOccurrence_var spOcc = spElt;
    if (!spOcc) continue;
    CATIPLMNavReference *pRef = NULL;
    if (SUCCEEDED(spOcc->GetRelatedReference(pRef)) && pRef)            // [C]
    {
      oFather = pRef;                                                    // [E] QI CATIPLMProducts on the product reference
      pRef->Release();
      if (!!oFather) { oMsg = "OK"; return S_OK; }
    }
  }
  oMsg = "The UI-active object is not a product: open a Physical Product (e.g. a Piping Physical) and make it active";
  return E_FAIL;
}

// ---------------------------------------------------------------------
// 3D shape representation of a reference → its mechanical part
// ---------------------------------------------------------------------
HRESULT HWOPipeNativeBuilder::PartOfReference(CATBaseUnknown *iRef, CATIMmiMechanicalFeature_var &oPart, std::string &oMsg)
{
  CATIPrdAggregatedRepresentations_var spReps = iRef;                     // [C] ProductStructureUseItf
  if (!spReps) { oMsg = "no aggregated representations"; return E_FAIL; }
  CATIPrdIterator_var spIt;
  if (FAILED(spReps->Iterator(spIt)) || !spIt) { oMsg = "representation iterator failed"; return E_FAIL; }
  CATBaseUnknown_var spRep;
  while (SUCCEEDED(spIt->Next(spRep)) && !!spRep)                        // [C] CATIPrdIterator::Next(CATBaseUnknown_var&)
  {
    CATIPLMNavRepReference_var spRepRef = spRep;
    if (!spRepRef) continue;
    CATIMmiPrtContainer *pCont = NULL;
    // [C] RetrieveApplicativeContainer(CATUnicodeString&, IID&, void**)  — container name "CATPrtCont" [E] (usual 3DShape part container)
    if (SUCCEEDED(spRepRef->RetrieveApplicativeContainer("CATPrtCont", IID_CATIMmiPrtContainer, (void **)&pCont)) && pCont)
    {
      HRESULT hr = pCont->GetMechanicalPart(oPart);                       // [C] CATIMmiPrtContainer::GetMechanicalPart
      pCont->Release();
      if (SUCCEEDED(hr) && !!oPart) return S_OK;
    }
  }
  oMsg = "3DShape part container not found";
  return E_FAIL;
}

// ---------------------------------------------------------------------
// shape operations (frame of the reference, mm)
// ---------------------------------------------------------------------
namespace {
struct Geo
{
  CATIGSMUseFactory_var gsm; CATIPdgUsePrtFactory_var prt; CATIMmiMechanicalFeature_var set;
  CATIMmiMechanicalFeature_var Point(double x, double y, double z)
  {
    double c[3] = { x, y, z };
    CATIGSMUsePointCoord_var p = gsm->CreatePoint(c);                     // [C] CreatePoint(double*)
    Insert(p); return p;
  }
  void Insert(const CATBaseUnknown_var &e)
  {
    CATIGSMUseProceduralView_var pv = e;                                  // [C] insert in the geometrical set (HWO v03 pattern)
    if (!!pv) pv->InsertInProceduralView(set);
  }
  CATIMmiMechanicalFeature_var ClosedPolyline(const std::vector<std::vector<double> > &pts)
  {
    CATLISTV(CATIMmiMechanicalFeature_var) l; CATCkeListOf(Parm) radii;
    for (size_t i = 0; i < pts.size(); i++) { l.Append(Point(pts[i][0], pts[i][1], pts[i][2])); radii.Append(NULL_var); }   // [D] no corner radius
    CATIGSMUsePolyline_var pl = gsm->CreatePolyline(l, radii);            // [C]
    if (!pl) return NULL_var;
    pl->SetClosure(TRUE);                                                 // [C]
    Insert(pl); return pl;
  }
};
}

HRESULT HWOPipeNativeBuilder::BuildShape(const Op &op, const CATIMmiMechanicalFeature_var &part, const CATIMmiMechanicalFeature_var &set, HWOPNReport &rep)
{
  Geo g; g.gsm = part; g.prt = part; g.set = set;                         // [E] factories by QI (v03: from the part container)
  if (!g.gsm || !g.prt) { rep.opFail++; rep.errors.push_back("GSD / Part Design factory not available"); return E_FAIL; }
  if (op.op == "REV")
  {
    // profile points: P = o + a·h + e·r   (plane span(a, e)) ; axis = line (o, o + a)
    std::vector<std::vector<double> > pts;
    for (size_t i = 0; i < op.prof.size(); i++) { std::vector<double> p(3); for (int k = 0; k < 3; k++) p[k] = op.o[k] + op.a[k] * op.prof[i].second + op.e[k] * op.prof[i].first; pts.push_back(p); }
    CATIMmiMechanicalFeature_var prof = g.ClosedPolyline(pts);
    double p1[3] = { op.o[0], op.o[1], op.o[2] }, p2[3] = { op.o[0] + op.a[0], op.o[1] + op.a[1], op.o[2] + op.a[2] };
    CATIGSMUseLinePtPt_var axis = g.gsm->CreateLine(p1, p2);              // [C] CreateLine(double*,double*)  [E] return type
    if (!prof || !axis) { rep.opFail++; rep.errors.push_back("REV " + op.tag + ": profile / axis"); return E_FAIL; }
    g.Insert(axis);
    CATIMmiMechanicalFeature_var shaft = g.prt->CreateShaft(prof);        // [C]
    CATIPdgUseRevol_var rv = shaft;
    if (!rv) { rep.opFail++; rep.errors.push_back("REV " + op.tag + ": Shaft"); return E_FAIL; }
    rv->ModifyAxis(axis);                                                 // [C]
    rv->ModifyStartAngle(0.0);                                            // [C] degrees [E unit]
    rv->ModifyEndAngle(op.ang);
    rep.shafts++; return S_OK;
  }
  if (op.op == "EXT" || op.op == "ENV")
  {
    std::vector<std::vector<double> > poly = op.poly; double d[3] = { op.d[0], op.d[1], op.d[2] }, h = op.h;
    if (op.op == "ENV")                                                   // FacetGroup envelope → box (bottom face + height along Z) [D]
    {
      double z = op.mn[2]; poly.clear();
      double c[4][2] = { { op.mn[0], op.mn[1] }, { op.mx[0], op.mn[1] }, { op.mx[0], op.mx[1] }, { op.mn[0], op.mx[1] } };
      for (int i = 0; i < 4; i++) { std::vector<double> p(3); p[0] = c[i][0]; p[1] = c[i][1]; p[2] = z; poly.push_back(p); }
      d[0] = 0; d[1] = 0; d[2] = 1; h = op.mx[2] - op.mn[2];
      if (h <= 0 || op.mx[0] <= op.mn[0] || op.mx[1] <= op.mn[1]) { rep.opFail++; rep.errors.push_back("ENV " + op.tag + ": flat envelope"); return E_FAIL; }
    }
    CATIMmiMechanicalFeature_var prof = g.ClosedPolyline(poly);
    if (!prof) { rep.opFail++; rep.errors.push_back(op.op + " " + op.tag + ": profile"); return E_FAIL; }
    CATIMmiMechanicalFeature_var pad = g.prt->CreatePad(prof);            // [C]
    CATIPdgUsePrism_var pr = pad;
    if (!pr) { rep.opFail++; rep.errors.push_back(op.op + " " + op.tag + ": Pad"); return E_FAIL; }
    CATMathDirection dir(d[0], d[1], d[2]);
    pr->ModifyDirection(dir);                                             // [C] ModifyDirection(CATMathDirection&)
    pr->ModifyStartType(catOffsetLimit); pr->ModifyStartOffset(0.0);      // [C] names, [E] enum values
    pr->ModifyEndType(catOffsetLimit);   pr->ModifyEndOffset(h);          // [C] ModifyEndOffset(double)
    if (op.op == "ENV") rep.envelopes++; else rep.pads++;
    return S_OK;
  }
  if (op.op == "LOFT")
  {
    CATIMmiMechanicalFeature_var a = g.ClosedPolyline(op.la), b = g.ClosedPolyline(op.lb);
    if (!a || !b) { rep.opFail++; rep.errors.push_back("LOFT " + op.tag + ": sections"); return E_FAIL; }
    CATLISTV(CATIMmiMechanicalFeature_var) sec, guides; sec.Append(a); sec.Append(b);
    CATIGSMUseLoft_var loft = g.gsm->CreateLoft(sec, guides);             // [C]
    if (!loft) { rep.opFail++; rep.errors.push_back("LOFT " + op.tag + ": loft"); return E_FAIL; }
    g.Insert(loft);
    CATIMmiMechanicalFeature_var cs = g.prt->CreateCloseSurface(loft);    // [C] (HWO v03: Loft + Close Surface)
    if (!cs) { rep.opFail++; rep.errors.push_back("LOFT " + op.tag + ": close surface"); return E_FAIL; }
    rep.lofts++; return S_OK;
  }
  rep.opFail++; rep.errors.push_back("unknown op " + op.op); return E_FAIL;
}

// ---------------------------------------------------------------------
// part reference (one per REF = SPRE [+ elbow angle/radius variant])
// ---------------------------------------------------------------------
HRESULT HWOPipeNativeBuilder::BuildReference(const Ref &r, const HWOPNOptions &opt, RefObj &o, HWOPNReport &rep)
{
  CATIPrd3DPartReferenceFactory *pFact = NULL;
  if (FAILED(CATPrdFactory::CreatePrdFactory(IID_CATIPrd3DPartReferenceFactory, (void **)&pFact)) || !pFact)   // [C]
  { rep.refsFail++; rep.errors.push_back(r.id + ": 3DPart factory"); return E_FAIL; }
  CATIType_var spType;
  CATITypeDictionary_var spDic = CATGlobalFunctions::GetTypeDictionary();                                     // [C]
  if (!spDic || FAILED(spDic->FindType(opt.partType.c_str(), spType)) || !spType)                            // [C] FindType(CATUnicodeString&, CATIType_var&)
  { pFact->Release(); rep.refsFail++; rep.errors.push_back(r.id + ": type " + opt.partType + " not found"); return E_FAIL; }
  CATListValCATICkeParm_var noPrd, noShape;                                                                   // [C] "This list must be empty"
  HRESULT hr = pFact->Create3DPart(NULL, spType, noPrd, noShape, o.pRef);                                     // [C]
  pFact->Release();
  if (FAILED(hr) || !o.pRef) { rep.refsFail++; rep.errors.push_back(r.id + ": Create3DPart"); return E_FAIL; }
  rep.refs++;
  CATIAlias_var spAlias = o.pRef; if (!!spAlias) spAlias->SetAlias(r.id.c_str());                            // [C] [E] alias = PLM title of the reference
  if (opt.buildShapes && !r.ops.empty())
  {
    CATIMmiMechanicalFeature_var spPart, spSet; std::string msg;
    if (FAILED(PartOfReference(o.pRef, spPart, msg))) { rep.opFail += (int)r.ops.size(); rep.errors.push_back(r.id + ": " + msg); }
    else
    {
      CATIMmiUseSetFactory_var spSetFact = spPart;                                                            // [E] QI on the part (v03: container)
      if (!!spSetFact) spSetFact->CreateGeometricalSet(opt.profileSet.c_str(), spPart, spSet, -1);             // [C]
      for (size_t i = 0; i < r.ops.size(); i++) BuildShape(r.ops[i], spPart, spSet, rep);
    }
  }
  if (opt.buildPorts)
  {
    CATIPipPartReference_var spPipRef = o.pRef;                                                               // [E] only a Piping part type answers
    if (!spPipRef) { rep.portFail += (int)r.ports.size(); rep.notes.push_back(r.id + ": reference is not a Piping part (" + opt.partType + ") → no ports"); }
    else for (size_t i = 0; i < r.ports.size(); i++)
    {
      const Port &p = r.ports[i];
      CATMathPoint P(p.p[0], p.p[1], p.p[2]); CATMathVector X(p.d[0], p.d[1], p.d[2]), Z(p.u[0], p.u[1], p.u[2]);
      CATIPipPipingPortRef::CATPipGeomPortTypeEnum t = CATIPipPipingPortRef::CatPipPartPort;
      CATIPipPipingPortRef *pPort = NULL;
      if (SUCCEEDED(spPipRef->CreatePort(P, X, Z, t, p.name.c_str(), pPort, NULL)) && pPort) { o.ports[p.name] = pPort; rep.ports++; }   // [C] X ⟂ Z required
      else { rep.portFail++; rep.errors.push_back(r.id + ": CreatePort " + p.name); }
    }
  }
  return S_OK;
}

// ---------------------------------------------------------------------
// part instance with position
// ---------------------------------------------------------------------
HRESULT HWOPipeNativeBuilder::PlacePart(const Part &p, const RefObj &ref, const CATIPLMProducts_var &father, InstObj &o, HWOPNReport &rep)
{
  if (!ref.pRef) { rep.partFail++; rep.errors.push_back(p.id + ": reference not built"); return E_FAIL; }
  CATBaseUnknown *pInst = NULL;
  if (FAILED(father->AddProduct(ref.pRef, pInst, IID_CATIPLMProducts, NULL)) || !pInst)                       // [C] AddProduct(CATIPLMProducts*, CATBaseUnknown*&, IID&, CATPrdEditionParameters*)
  { rep.partFail++; rep.errors.push_back(p.id + ": AddProduct"); return E_FAIL; }
  // world = R · local + t ; R row-major in the script → matrix columns = local X, Y, Z in world
  double coef[12] = { p.R[0], p.R[1], p.R[2], p.R[3], p.R[4], p.R[5], p.R[6], p.R[7], p.R[8], p.t[0], p.t[1], p.t[2] };
  CATMathTransformation T; T.SetCoefficients(coef, 12);                                                      // [C] SetCoefficients(double[], CATLONG32); [E] order = 3x3 row-major then translation (mm)
  CATIMovable_var spMov = pInst;
  if (!spMov || FAILED(spMov->SetPosition(T, NULL_var)))                                                     // [C] SetPosition(CATMathTransformation&, CATIMovable_var&) — context NULL = father [E]
  { rep.partFail++; rep.errors.push_back(p.id + ": SetPosition"); }
  CATIAlias_var spAlias = pInst; if (!!spAlias) spAlias->SetAlias(p.id.c_str());
  o.pInst = pInst; o.isPipe = false; o.ref = &ref; rep.parts++;
  return S_OK;
}

// ---------------------------------------------------------------------
// rigid pipe: nodes + bend radius
// ---------------------------------------------------------------------
HRESULT HWOPipeNativeBuilder::CreatePipe(const Pipe &q, const CATIPLMProducts_var &father, InstObj &o, HWOPNReport &rep)
{
  CATIPipFactory *pFact = NULL;
  if (FAILED(CATIPipFactory::CreateFactory(pFact)) || !pFact) { rep.pipeFail++; rep.errors.push_back(q.id + ": CATIPipFactory"); return E_FAIL; }   // [C]
  CATIPipPipeInstance *pPipe = NULL; CATBaseUnknown *pFather = (CATIPLMProducts *)father;
  CATIPipRigidPipeReference *pCopyAtt = NULL;      // [E] catalogue pipe for OD/spec attributes: none in v01 → CATIA default pipe (OD reported)
  CATListValCATICkeParm_var *pAdd = NULL;
  CATOmbLifeCycleRootsBag bag;
  HRESULT hr = pFact->CreateRigidPipe(pPipe, pFather, pCopyAtt, pAdd, bag);                                   // [C]
  pFact->Release();
  if (FAILED(hr) || !pPipe) { rep.pipeFail++; rep.errors.push_back(q.id + ": CreateRigidPipe"); return E_FAIL; }
  if (hr == S_FALSE) rep.notes.push_back(q.id + ": attributes not copied (no catalogue pipe)");
  CATBaseUnknown *pRefUnk = NULL;
  pPipe->GetReference(pRefUnk);                                                                               // [C]
  CATIPipRigidPipeReference_var spRef = pRefUnk;
  CATIMmiMechanicalFeature_var spPart; std::string msg;
  if (!spRef || FAILED(PartOfReference(pRefUnk, spPart, msg)))
  { rep.pipeFail++; rep.errors.push_back(q.id + ": pipe reference / part " + msg); if (pRefUnk) pRefUnk->Release(); o.pInst = pPipe; o.isPipe = true; return E_FAIL; }
  CATIGSMUseFactory_var spGsm = spPart;                                                                       // [E] note: points must NOT be inside RoutableGeometricalSet.1 [C]
  CATIMmiUseSetFactory_var spSetFact = spPart; CATIMmiMechanicalFeature_var spSet;
  if (!!spSetFact) spSetFact->CreateGeometricalSet("HWO_Route_Points", spPart, spSet, -1);
  for (size_t i = 0; i < q.pts.size(); i++)
  {
    double c[3] = { q.pts[i].p[0], q.pts[i].p[1], q.pts[i].p[2] };
    CATIGSMUsePointCoord_var spPt = spGsm->CreatePoint(c);
    CATIGSMUseProceduralView_var pv = spPt; if (!!pv) pv->InsertInProceduralView(spSet);
    CATIGSMUsePoint *pPt = NULL; CATIGSMUsePoint_var spUse = spPt; pPt = spUse;
    int n = 0; spRef->GetNumberOfNode(n);                                                                     // [C]
    if (!pPt || FAILED(spRef->AddPoint(pPt, n))) { rep.pipeFail++; rep.errors.push_back(q.id + ": AddPoint " + std::to_string(i + 1)); break; }   // [C] index = after last
    rep.nodes++;
  }
  // interior nodes: bend radius (Knowledge length parameters are in m [D])
  CATICkeParmFactory_var spParm = spPart;                                                                     // [E] parameter factory by QI (v03: container)
  for (size_t i = 1; i + 1 < q.pts.size(); i++)
  {
    if (q.pts[i].r <= 0) continue;
    CATIPipPipingPortRef *pNode = NULL;
    if (FAILED(spRef->GetInteriorNode((int)i + 1, pNode)) || !pNode) { rep.errors.push_back(q.id + ": interior node " + std::to_string(i + 1)); continue; }   // [C] 1-based route index [E]
    CATICkeParm_var spR = !spParm ? NULL_var : spParm->CreateLength("HWO_BendRadius", q.pts[i].r / 1000.0);  // [C]
    CATICkeParm *pR = spR;
    if (pR && SUCCEEDED(spRef->SetBendRadiusOfNode(pNode, pR))) rep.bendRadii++;                              // [C]
    else rep.errors.push_back(q.id + ": SetBendRadiusOfNode " + std::to_string(i + 1));
    pNode->Release();
  }
  spRef->GetEndPorts(o.pEnd1, o.pEnd2);                                                                       // [C]
  CATIAlias_var spAlias = pPipe; if (!!spAlias) spAlias->SetAlias(q.id.c_str());
  if (pRefUnk) pRefUnk->Release();
  o.pInst = pPipe; o.isPipe = true; rep.pipes++;
  return S_OK;
}

// ---------------------------------------------------------------------
// connection "inst.port" ↔ "inst.port"
// ---------------------------------------------------------------------
static bool Resolve(const std::string &ip, std::map<std::string, HWOPipeNativeBuilder::InstObj> &inst, HWOPipeNativeBuilder::InstObj *&o, CATIPipPipingPortRef *&port)
{
  size_t d = ip.rfind('.'); if (d == std::string::npos) return false;
  std::map<std::string, HWOPipeNativeBuilder::InstObj>::iterator it = inst.find(ip.substr(0, d)); if (it == inst.end() || !it->second.pInst) return false;
  o = &it->second; std::string pn = ip.substr(d + 1);
  if (o->isPipe) port = pn == "End1" ? o->pEnd1 : o->pEnd2;
  else { std::map<std::string, CATIPipPipingPortRef *>::const_iterator p = o->ref->ports.find(pn); port = p == o->ref->ports.end() ? NULL : p->second; }
  return port != NULL;
}
HRESULT HWOPipeNativeBuilder::ConnectEnds(const std::string &a, const std::string &b, std::map<std::string, InstObj> &inst, HWOPNReport &rep)
{
  InstObj *oa = NULL, *ob = NULL; CATIPipPipingPortRef *pa = NULL, *pb = NULL;
  if (!Resolve(a, inst, oa, pa) || !Resolve(b, inst, ob, pb)) { rep.connFail++; rep.errors.push_back("connect " + a + " - " + b + ": object / port not built"); return E_FAIL; }
  HRESULT hr = E_FAIL;
  if (oa->isPipe) { CATIPipPipeInstance_var sp = oa->pInst; CATBaseUnknown *other = ob->pInst; if (!!sp) hr = sp->Connect(pa, other, pb); }   // [C] CATIPipPipeInstance::Connect(&,&,&)
  else { CATIPipPartInstance_var sp = oa->pInst; if (!!sp) hr = sp->Connect(pa, ob->pInst, pb); }                                            // [C] CATIPipPartInstance::Connect(*,*,*) [E] instance vs occurrence
  if (SUCCEEDED(hr)) rep.conns++; else { rep.connFail++; rep.errors.push_back("connect " + a + " - " + b); }
  return hr;
}

// ---------------------------------------------------------------------
// whole plan
// ---------------------------------------------------------------------
HRESULT HWOPipeNativeBuilder::Build(const Plan &P, const CATIPLMProducts_var &father, const HWOPNOptions &opt, HWOPNReport &rep)
{
  if (!father) { rep.errors.push_back("no father product"); return E_FAIL; }
  // references used by the selected lines only
  std::map<std::string, RefObj> refs;
  size_t nLines = opt.maxLines > 0 ? std::min((size_t)opt.maxLines, P.lines.size()) : P.lines.size();
  for (size_t l = 0; l < nLines; l++) for (size_t r = 0; r < P.lines[l].runs.size(); r++) for (size_t i = 0; i < P.lines[l].runs[r].parts.size(); i++)
  {
    const std::string &id = P.lines[l].runs[r].parts[i].ref;
    if (refs.count(id)) continue;
    const Ref *ref = P.FindRef(id); RefObj o;
    if (!ref) { rep.refsFail++; rep.errors.push_back("reference " + id + " missing in the script"); refs[id] = o; continue; }
    BuildReference(*ref, opt, o, rep); refs[id] = o;
  }
  for (size_t l = 0; l < nLines; l++)
  {
    const Line &L = P.lines[l];
    rep.notes.push_back("Line " + L.id + " (Spec " + L.spec + "): Line ID / Spool have no public creation API → attributes in the report");
    for (size_t r = 0; r < L.runs.size(); r++)
    {
      const Run &R = L.runs[r]; std::map<std::string, InstObj> inst;
      for (size_t i = 0; i < R.parts.size(); i++) { InstObj o; PlacePart(R.parts[i], refs[R.parts[i].ref], father, o, rep); inst[R.parts[i].id] = o; }
      if (opt.buildPipes) for (size_t i = 0; i < R.pipes.size(); i++) { InstObj o; CreatePipe(R.pipes[i], father, o, rep); inst[R.pipes[i].id] = o; }
      if (opt.connect) for (size_t i = 0; i < R.conns.size(); i++) ConnectEnds(R.conns[i].a, R.conns[i].b, inst, rep);
      for (size_t i = 0; i < R.xconns.size(); i++) rep.notes.push_back(R.branch + " " + R.xconns[i].kind + " " + R.xconns[i].ref + (R.xconns[i].target.empty() ? " (target line not in this script)" : " → connect after both lines exist"));
    }
  }
  return rep.errors.empty() ? S_OK : S_FALSE;
}
