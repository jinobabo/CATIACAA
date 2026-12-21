// =====================================================================
// HWOMidBridge.cpp  -  v02-R2026x   (evidence tags and v02 changes: see HWOMidBridge.h)
// =====================================================================
#include "HWOMidBridge.h"

#include "CATError.h"
#include "CATErrorMacros.h"                    // CATTry / CATCatch
#include "CATFrmEditor.h"                      // CATAfrFoundation
#include "CATCSO.h"                            // CATAfrFoundation
#include "CATPathElement.h"                    // CATVisItf
#include "CATIAlias.h"                         // ObjectModelerSystem
#include "CATIUseEntity.h"                     // DataCommonProtocolUse
#include "DataCommonProtocolServices.h"
#include "CATIPartRequest.h"                   // CATMecModLiveUseItf
#include "CATIMmiUsePrtPart.h"
#include "CATIMmiUseSetFactory.h"              // CATMecModUseItf
#include "CATIGSMUseProceduralView.h"          // CATGSMUseItf
#include "CATIGSMUsePlaneEquation.h"
#include "CATIGSMUsePointCoord.h"
#include "CATIGSMUsePolyline.h"
#include "CATIGSMUsePoint.h"
#include "CATIGSMUseDirection.h"
#include "CATIGSMUseCylinder.h"
#include "CATIGSMUseExtrude.h"                 // v02.2 bilge arc surface
#include "CATICkeParm.h"                       // KnowledgeItf
#include "CATISfdUseFunctionFactory.h"         // CATStrUseItf
#include "CATISfdUsePanel.h"
#include "CATISfdUsePlatesMngt.h"
#include "CATIStrUsePanelSurf.h"
#include "CATIStrUsePanelLimitMngt.h"
#include "CATIStrUsePlateExtrusionMngt.h"
#include "CATIStrUseCategoryMngt.h"
#include "CATIStrUseMaterialMngt.h"
#include "CATIStrUseStiffenerMngt.h"
#include "CATIStrUseProfileType.h"
#include "CATIStrUseProfileSurfSurf.h"
#include "CATIStrUseProfileLimitMngt.h"
#include "CATIStrUseSectionMngt.h"
#include "CATIStrUsePlate.h"
#include "CATIStrUseOpeningMngt.h"
#include "CATIStrUseOpening3DObject.h"
#include "CATStrUseOpeningCreationMode.h"
#include "CATStrUseProfileCreationMode.h"
#include "CATStrUseProfileExtremity.h"
#include "CATStrUsePlateOffsetMode.h"
#include "CATStrUseSectionOrientationMode.h"
#include "CATStrUseWebAnchorPointOffsetMode.h"
#include "CATSfdUseDiscipline.h"
#include "CATIStrUseOpeningOutputProfile.h"   // v02 openings (OCX v05)
#include "CATIStrUseOpeningExtrusionMngt.h"
#include "CATStrUseOpeningExtrusionMode.h"
#include "CATStrUseOpeningLimitsMode.h"
#include "CATISktUseSketchFactory.h"           // CATSketcherUseItf  (v02 contour sketches, OCX v04)
#include "CATISktUseSketchEditor.h"
#include "CATISktUseSketch.h"
#include "CATISktUse2DWFFactory.h"
#include "CATISktUse2DPoint.h"
#include "CATISktUse2DCurve.h"
#include "CATIMmiUseBasicInsertion.h"          // CATMecModUseItf
#include "CATIPLMNavOccurrence.h"              // CATPLMComponentInterfaces
#include <cstdio>
#include <cmath>

static CATUnicodeString Mm(double v) { char b[64]; std::sprintf(b, "%.6gmm", v); return CATUnicodeString(b); }
static void Track(HWOMidContext &c, const CATBaseUnknown_var &o) { if (!!o) c.created.Append(o); }
#define HWO_STEP(t) ioCtx.lastStep = CATUnicodeString(t)

static void SetName(const CATBaseUnknown_var &iObj, const CATUnicodeString &iName)
{
  if (iName.GetLengthInChar() <= 0) return;
  CATUnicodeString n = iName;                              // local copy : setters take non-const references (L1Class)
  CATIStrUseCategoryMngt_var spCat = iObj;                 // SFD objects  [C] UC-MBR / UC-PNL
  if (!!spCat) { spCat->SetAutomaticName(FALSE); spCat->SetName(n); return; }
  CATIAlias_var spAlias = iObj;                            // GSD features / sets  [C] CATIAlias::SetAlias
  if (!!spAlias) spAlias->SetAlias(n);
}

CATUnicodeString HWOMidBridge::NameOfObject(const CATBaseUnknown_var &iObj)
{
  CATIAlias_var spAlias = iObj;                            // [E] SFD panel alias == SetName value (same as HWOStairGen)
  return !!spAlias ? spAlias->GetAlias() : CATUnicodeString();
}

static int StartsWith(const CATUnicodeString &s, const CATUnicodeString &p)
{
  int n = p.GetLengthInChar();
  return n > 0 && s.GetLengthInChar() >= n && s.SubString(0, n) == p;
}

static HRESULT InsertInSet(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iFeat)
{
  CATIGSMUseProceduralView_var spPV = iFeat;               // factory never aggregates  [C]
  if (!spPV) return E_FAIL;
  CATIMmiMechanicalFeature_var spNone;
  return spPV->InsertInProceduralView(ioCtx.spRefSet, FALSE, spNone);
}

static HRESULT UpdateObj(const CATBaseUnknown_var &iObj)
{
  CATIUseEntity_var spEnt = iObj;
  if (!spEnt) return E_FAIL;
  HRESULT hr = E_FAIL;
  CATTry { hr = DataCommonProtocolServices::Update(spEnt); }            // [C]
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  return hr;
}

CATStrOrientation HWOMidBridge::Orientation(const std::string &n)
{
  if (n == "Xp") return StrGlobalOrientation_Xp;                      // [C] enum CATStrOrientation
  if (n == "Xm") return StrGlobalOrientation_Xm;
  if (n == "Yp") return StrGlobalOrientation_Yp;
  if (n == "Ym") return StrGlobalOrientation_Ym;
  if (n == "Zp") return StrGlobalOrientation_Zp;
  if (n == "Zm") return StrGlobalOrientation_Zm;
  return StrUnknownOrientation;
}

// =====================================================================
HRESULT HWOMidBridge::InitFromActivePart(HWOMidContext &ioCtx, CATUnicodeString &oMsg)
{
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) { oMsg = "No current editor"; return E_FAIL; }
  CATPathElement activePath = pEditor->GetUIActiveObject();           // [C] UC-UIA (no AddRef)
  activePath.InitToLeafElement();
  CATBaseUnknown_var spActive = activePath.NextFatherElement();
  CATIMmiUsePrtPart_var spPrtPart = spActive;
  if (!spPrtPart) { oMsg = "Activate the SFD 3D Part first (UI-active object is not a 3D Part)"; return E_FAIL; }
  ioCtx.spPart = spActive;
  if (!ioCtx.spPart || FAILED(ioCtx.spPart->GetPrtContainer(ioCtx.spContainer)) || !ioCtx.spContainer)
  { oMsg = "Spec container not found"; return E_FAIL; }
  ioCtx.spSfdPart = ioCtx.spPart;                                      // [C] CATISfdUsePart on the MechanicalPart
  if (!ioCtx.spSfdPart) { oMsg = "Part is not an SFD structure system"; return E_FAIL; }
  CATSfdDiscipline diag; CATUnicodeString other;
  HRESULT hr = ioCtx.spSfdPart->IsSFDSystem(diag, other);              // [C] REF ; [E] diagnostic values
  if (FAILED(hr) || (diag != SfdDisciplineAlreadyStructure && diag != SfdSetDisciplineOK))
  { oMsg = "V_Discipline is not Structure_System ("; oMsg += other; oMsg += ")"; return E_FAIL; }
  ioCtx.spGSMFactory  = ioCtx.spContainer;                             // [E] QI on the spec container (HWOStairGen pattern)
  ioCtx.spParmFactory = ioCtx.spContainer;                             // [C] "fact = cont"
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory) { oMsg = "GSD / Knowledge factory not available"; return E_FAIL; }
  ioCtx.created.RemoveAll();
  oMsg = "OK";
  return S_OK;
}

HRESULT HWOMidBridge::CreateSet(HWOMidContext &ioCtx, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSet)
{
  CATIMmiUseSetFactory_var spSetFactory = ioCtx.spContainer;          // [C] implemented by the spec container
  if (!spSetFactory) return E_FAIL;
  CATUnicodeString n = iName; CATIMmiMechanicalFeature_var spFather = ioCtx.spPart;
  HRESULT hr = spSetFactory->CreateGeometricalSet(n, spFather, oSet, -1);   // [C] REF
  if (FAILED(hr) || !oSet) return E_FAIL;
  Track(ioCtx, oSet);
  return S_OK;
}

// =====================================================================
HRESULT HWOMidBridge::DeletePrevious(HWOMidContext &ioCtx, const CATUnicodeString &iPrefix, const CATUnicodeString &iSetName, int &oDeleted)
{
  oDeleted = 0;
  if (!ioCtx.spSfdPart) return E_FAIL;
  CATListValCATIMmiMechanicalFeature_var panels;
  ioCtx.spSfdPart->GetPanels(panels);                                  // [C]
  for (int i = 1; i <= panels.Size(); i++)
  {
    if (!StartsWith(NameOfObject(panels[i]), iPrefix)) continue;
    CATIUseEntity_var spEnt = panels[i];
    CATBoolean can = FALSE;
    if (!!spEnt && SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, can)) && can)
      if (SUCCEEDED(DataCommonProtocolServices::Delete(spEnt))) oDeleted++;      // [E] stiffeners / openings / plates deleted with the panel
  }
  CATIPartRequest_var spReq = ioCtx.spPart;                             // [C] geometrical sets = surfacic bodies (v05.1)
  if (!!spReq)
  {
    CATListValCATBaseUnknown_var sets;
    CATUnicodeString ctx("MfDefault3DView");
    if (SUCCEEDED(spReq->GetSurfBodies(ctx, sets)))
      for (int i = 1; i <= sets.Size(); i++)
      {
        if (NameOfObject(sets[i]) != iSetName) continue;
        CATIUseEntity_var spEnt = sets[i];
        CATBoolean can = FALSE;
        if (!!spEnt && SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, can)) && can)
          if (SUCCEEDED(DataCommonProtocolServices::Delete(spEnt))) oDeleted++;
      }
  }
  return S_OK;
}

// =====================================================================
HRESULT HWOMidBridge::CreatePlane(HWOMidContext &ioCtx, double iA, double iB, double iC, double iDmm,
                                  const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPlane)
{
  oPlane = NULL_var;
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory) return E_FAIL;
  CATUnicodeString na("A"), nb("B"), nc("C"), nd("D");
  CATIGSMUsePlaneEquation_var spPl = ioCtx.spGSMFactory->CreatePlane(  // Ax+By+Cz=D  [C] REF (4 x CATICkeParm_var)
      ioCtx.spParmFactory->CreateReal(na, iA), ioCtx.spParmFactory->CreateReal(nb, iB),
      ioCtx.spParmFactory->CreateReal(nc, iC), ioCtx.spParmFactory->CreateLength(nd, iDmm / 1000.0));   // CreateLength in METRES [C]
  if (!spPl) return E_FAIL;
  oPlane = spPl;
  if (FAILED(InsertInSet(ioCtx, oPlane))) return E_FAIL;
  SetName(oPlane, iName);
  Track(ioCtx, oPlane);
  return UpdateObj(oPlane);
}

// bilge support : cylinder (centre point, direction, radius, lengths on both sides)   [C] REF CreateCylinder
//   direction : CreateDirection(X, Y, Z parameters) [C signature, E Real parameters]; v02 fallback when it returns
//   NULL_var : CreateDirection(plane) of a frame plane (normal = X = cylinder axis of the midship)   [C] REF
HRESULT HWOMidBridge::CreateCylinder(HWOMidContext &ioCtx, const double c[3], const double ax[3], double r,
                                     double len1, double len2, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oCyl)
{
  oCyl = NULL_var;
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory) return E_FAIL;
  CATUnicodeString nx("X"), ny("Y"), nz("Z");
  HWO_STEP("CreatePoint(centre)");
  CATIGSMUsePointCoord_var spC = ioCtx.spGSMFactory->CreatePoint(      // [C] CreatePoint(3 x CATICkeParm_var), lengths in metres
      ioCtx.spParmFactory->CreateLength(nx, c[0] / 1000.0), ioCtx.spParmFactory->CreateLength(ny, c[1] / 1000.0),
      ioCtx.spParmFactory->CreateLength(nz, c[2] / 1000.0));
  CATIMmiMechanicalFeature_var spCF = spC;
  if (!spCF || FAILED(InsertInSet(ioCtx, spCF))) return E_FAIL;
  CATUnicodeString cName = iName; cName += CATUnicodeString("_Centre");
  SetName(spCF, cName);
  Track(ioCtx, spCF);
  UpdateObj(spCF);
  HWO_STEP("CreateDirection");
  CATUnicodeString dx("DX"), dy("DY"), dz("DZ");
  CATIGSMUseDirection_var spDir = ioCtx.spGSMFactory->CreateDirection(  // [C] CreateDirection(X, Y, Z) ; [E] Real parameters
      ioCtx.spParmFactory->CreateReal(dx, ax[0]), ioCtx.spParmFactory->CreateReal(dy, ax[1]), ioCtx.spParmFactory->CreateReal(dz, ax[2]));
  if (!spDir && !!ioCtx.spAxisPlaneX && std::fabs(std::fabs(ax[0]) - 1.0) < 1e-9)
  {
    HWO_STEP("CreateDirection(frame plane)");
    spDir = ioCtx.spGSMFactory->CreateDirection(ioCtx.spAxisPlaneX);    // [C] CreateDirection(CATIMmiMechanicalFeature_var)
  }
  if (!spDir) return E_FAIL;
  HWO_STEP("CreateCylinder");
  CATUnicodeString nr("Radius"), n1("Length1"), n2("Length2");
  CATIGSMUseCylinder_var spCyl = ioCtx.spGSMFactory->CreateCylinder(   // [C] REF (iCenter, iDir, iRadius, iLength1, iLength2, iOrientation)
      spCF, spDir, ioCtx.spParmFactory->CreateLength(nr, r / 1000.0),
      ioCtx.spParmFactory->CreateLength(n1, len1 / 1000.0), ioCtx.spParmFactory->CreateLength(n2, len2 / 1000.0), TRUE);
  if (!spCyl) return E_FAIL;
  oCyl = spCyl;
  if (FAILED(InsertInSet(ioCtx, oCyl))) return E_FAIL;
  SetName(oCyl, iName);
  Track(ioCtx, oCyl);
  HWO_STEP("Update(cylinder)");
  return UpdateObj(oCyl);
}

// closed polyline through parametric points (lengths in metres -> no unit ambiguity)   [C] CreatePolyline / InsertElement / SetClosure
//   v02 : only used with HWO_MID_CONTOUR=polyline (default = sketch)
HRESULT HWOMidBridge::CreateClosedPolyline(HWOMidContext &ioCtx, const std::vector<double> &xyz, const CATUnicodeString &iName,
                                           CATIMmiMechanicalFeature_var &oPolyline)
{
  oPolyline = NULL_var;
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory || xyz.size() < 9) return E_INVALIDARG;
  HWO_STEP("CreatePolyline");
  CATIGSMUsePolyline_var spPoly = ioCtx.spGSMFactory->CreatePolyline();   // [C] empty polyline
  if (!spPoly) return E_FAIL;
  CATUnicodeString nx("X"), ny("Y"), nz("Z");
  HWO_STEP("CreatePoint / InsertElement");
  for (size_t k = 0; k + 2 < xyz.size(); k += 3)
  {
    CATIMmiMechanicalFeature_var spF;
    if (ioCtx.explicitPoints)                                               // lighter : no knowledge parameters
    {                                                                       // [C] CreatePoint(double*) ; [E] model unit
      double s = ioCtx.explicitPoints == 2 ? 0.001 : 1.0, p[3] = { xyz[k] * s, xyz[k + 1] * s, xyz[k + 2] * s };
      CATIGSMUsePoint_var spE = ioCtx.spGSMFactory->CreatePoint(p);
      spF = spE;
    }
    else
    {
      CATIGSMUsePointCoord_var spP = ioCtx.spGSMFactory->CreatePoint(
          ioCtx.spParmFactory->CreateLength(nx, xyz[k] / 1000.0), ioCtx.spParmFactory->CreateLength(ny, xyz[k + 1] / 1000.0),
          ioCtx.spParmFactory->CreateLength(nz, xyz[k + 2] / 1000.0));
      spF = spP;
    }
    if (!spF || FAILED(InsertInSet(ioCtx, spF))) return E_FAIL;
    Track(ioCtx, spF);
    if (FAILED(spPoly->InsertElement(spF, (int)(k / 3) + 1))) return E_FAIL;   // [C] InsertElement(feat, int) ; [E] index base 1
  }
  HWO_STEP("SetClosure");
  if (FAILED(spPoly->SetClosure(TRUE))) return E_FAIL;                       // [C]
  oPolyline = spPoly;
  if (FAILED(InsertInSet(ioCtx, oPolyline))) return E_FAIL;
  SetName(oPolyline, iName);
  Track(ioCtx, oPolyline);
  HWO_STEP("Update(polyline)");
  return UpdateObj(oPolyline);
}

// =====================================================================
// v02 : contour sketch ON its support plane = HWOOcxSfdBridge::CreateContourSketch (one loop)        [C] UC-SKT  [R]
//   factory = QI on the spec container, 2D factory = QI on the sketch, points + lines + SetStartPoint / SetEndPoint
//   (closed connected profile), CloseEdition. 2D coordinates are computed in the sketch's own axis (GetAxisData),
//   so whatever origin / H / V CATIA chose for the plane, the profile lands on the real contour.
// =====================================================================
static void Unit3(double v[3])
{
  double l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  if (l > 1e-12) { v[0] /= l; v[1] /= l; v[2] /= l; }
}

HRESULT HWOMidBridge::CreateContourSketch(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                                          const std::vector<double> &xyz, const CATUnicodeString &iName,
                                          CATIMmiMechanicalFeature_var &oSketch)
{
  oSketch = NULL_var;
  const int n = (int)(xyz.size() / 3);
  if (n < 3 || !iSupport) return E_INVALIDARG;
  HWO_STEP("CATISktUseSketchFactory");
  CATISktUseSketchFactory_var spFact = ioCtx.spContainer;                       // [C] UC : QI on CATPrtCont
  if (!spFact) return E_FAIL;
  HWO_STEP("CreateSketch(support)");
  CATBaseUnknown_var spSup = iSupport;
  CATIMmiMechanicalFeature_var spSketch = spFact->CreateSketch(spSup);          // [C] sketch on the support plane  [R]
  if (!spSketch) return E_FAIL;
  oSketch = spSketch;
  Track(ioCtx, oSketch);

  CATIMmiUseBasicInsertion_var spIns = spSketch;                                 // [R] OCX : into the reference set
  if (!!spIns && !!ioCtx.spRefSet) spIns->InsertInside(ioCtx.spRefSet);

  HWO_STEP("GetAxisData");
  CATISktUseSketch_var spSk = spSketch;
  if (!spSk) return E_FAIL;
  double o[3] = { 0, 0, 0 }, h[3] = { 0, 0, 0 }, v[3] = { 0, 0, 0 };
  HRESULT hrAx = spSk->GetAxisData(o, h, v);
  if (FAILED(hrAx) || (h[0] == 0 && h[1] == 0 && h[2] == 0))
  {                                                                              // [E] axis computed at update
    UpdateObj(oSketch);
    hrAx = spSk->GetAxisData(o, h, v);
  }
  if (FAILED(hrAx)) return E_FAIL;
  Unit3(h); Unit3(v);

  HWO_STEP("OpenEdition");
  CATISktUseSketchEditor_var spEd = spSketch;                                    // [C] Open / CloseEdition
  CATISktUse2DWFFactory_var  sp2D = spSketch;                                    // [C] 2D factory = QI on the sketch
  if (!spEd || !sp2D || FAILED(spEd->OpenEdition())) return E_FAIL;

  std::vector<double> uv(2 * n);                                                 // 3D (mm) -> sketch 2D (projection)
  for (int i = 0; i < n; i++)
  {
    double d[3] = { xyz[3 * i] - o[0], xyz[3 * i + 1] - o[1], xyz[3 * i + 2] - o[2] };
    uv[2 * i]     = d[0] * h[0] + d[1] * h[1] + d[2] * h[2];
    uv[2 * i + 1] = d[0] * v[0] + d[1] * v[1] + d[2] * v[2];
  }
  HWO_STEP("CreatePoint / CreateLine (sketch)");
  HRESULT hr = S_OK;
  std::vector<CATISktUse2DPoint_var> pts(n);
  for (int i = 0; i < n && SUCCEEDED(hr); i++)
  {
    pts[i] = sp2D->CreatePoint(&uv[2 * i]);
    if (!pts[i]) hr = E_FAIL;
  }
  for (int i = 0; i < n && SUCCEEDED(hr); i++)
  {
    int j = (i + 1) % n;
    CATISktUse2DCurve_var spCrv = sp2D->CreateLine(&uv[2 * i], &uv[2 * j]);
    if (!spCrv) { hr = E_FAIL; break; }
    spCrv->SetStartPoint(pts[i]);                                                // connected closed profile [C] UC
    spCrv->SetEndPoint(pts[j]);
  }
  spEd->CloseEdition();
  if (FAILED(hr)) return hr;
  SetName(oSketch, iName);
  HWO_STEP("Update(sketch)");
  return UpdateObj(oSketch);
}

// =====================================================================
// v02.2 : bilge support = quarter arc only (v02.1 run: SFD panel on the FULL cylinder, limited by the two planes through
//         the axis, came out uncut = whole cylinder). Here the support itself is the quarter :
//   GSD plane X = centre  ->  sketch on it [R]  ->  sketch arc CreateCircle(centre, r, start, end) [C]
//   (radians, 0 <= start < 2pi, start < end < 4pi, refman CATISktUse2DWFFactory)  ->  CreateExtrude(sketch, direction of the
//   plane = X, len1, len2) [C] (lengths as cylinder, run OK)  ->  panel support ; panel limits = the two frame planes only.
//   iA0Deg -> iA1Deg counter-clockwise in the frame plane, angles from +Y toward +Z (planner RefCylinder).
// =====================================================================
static double Norm2Pi(double a) { const double t = 2 * 3.14159265358979323846; while (a < 0) a += t; while (a >= t) a -= t; return a; }

HRESULT HWOMidBridge::CreateBilgeArcSurface(HWOMidContext &ioCtx, const double c[3], double r, double iA0Deg, double iA1Deg,
                                            double len1, double len2, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSurf)
{
  oSurf = NULL_var;
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory || r <= 0) return E_INVALIDARG;
  CATUnicodeString pn = iName; pn += CATUnicodeString("_Pln");
  CATIMmiMechanicalFeature_var spPln;
  HWO_STEP("CreatePlane(bilge centre X)");
  if (FAILED(CreatePlane(ioCtx, 1, 0, 0, c[0], pn, spPln)) || !spPln) return E_FAIL;

  HWO_STEP("CreateSketch(bilge)");
  CATISktUseSketchFactory_var spFact = ioCtx.spContainer;
  if (!spFact) return E_FAIL;
  CATBaseUnknown_var spSup = spPln;
  CATIMmiMechanicalFeature_var spSketch = spFact->CreateSketch(spSup);
  if (!spSketch) return E_FAIL;
  Track(ioCtx, spSketch);
  CATIMmiUseBasicInsertion_var spIns = spSketch;
  if (!!spIns && !!ioCtx.spRefSet) spIns->InsertInside(ioCtx.spRefSet);
  CATUnicodeString sn = iName; sn += CATUnicodeString("_Arc");
  SetName(spSketch, sn);

  HWO_STEP("GetAxisData(bilge)");
  CATISktUseSketch_var spSk = spSketch;
  if (!spSk) return E_FAIL;
  double o[3] = { 0, 0, 0 }, h[3] = { 0, 0, 0 }, v[3] = { 0, 0, 0 };
  HRESULT hrAx = spSk->GetAxisData(o, h, v);
  if (FAILED(hrAx) || (h[0] == 0 && h[1] == 0 && h[2] == 0)) { UpdateObj(spSketch); hrAx = spSk->GetAxisData(o, h, v); }
  if (FAILED(hrAx)) return E_FAIL;
  Unit3(h); Unit3(v);
  const double d2r = 3.14159265358979323846 / 180.0;
  // 3D direction at angle a (frame plane) = cos a * Y + sin a * Z  ->  sketch angle atan2(d.v, d.h)
  double a0 = iA0Deg * d2r, a1 = iA1Deg * d2r, am = 0.5 * (a0 + a1);
  double p0 = std::atan2(std::cos(a0) * v[1] + std::sin(a0) * v[2], std::cos(a0) * h[1] + std::sin(a0) * h[2]);
  double p1 = std::atan2(std::cos(a1) * v[1] + std::sin(a1) * v[2], std::cos(a1) * h[1] + std::sin(a1) * h[2]);
  double pm = std::atan2(std::cos(am) * v[1] + std::sin(am) * v[2], std::cos(am) * h[1] + std::sin(am) * h[2]);
  double s = Norm2Pi(p0), sweep = Norm2Pi(p1 - p0);
  if (Norm2Pi(pm - p0) > sweep) { s = Norm2Pi(p1); sweep = Norm2Pi(p0 - p1); }   // sketch axis mirrored -> arc from p1 to p0
  double ctr[2] = { (c[0] - o[0]) * h[0] + (c[1] - o[1]) * h[1] + (c[2] - o[2]) * h[2],
                    (c[0] - o[0]) * v[0] + (c[1] - o[1]) * v[1] + (c[2] - o[2]) * v[2] };

  HWO_STEP("OpenEdition(bilge)");
  CATISktUseSketchEditor_var spEd = spSketch;
  CATISktUse2DWFFactory_var  sp2D = spSketch;
  if (!spEd || !sp2D || FAILED(spEd->OpenEdition())) return E_FAIL;
  HWO_STEP("CreateCircle(arc)");
  CATIMmiMechanicalFeature_var spArc = sp2D->CreateCircle(ctr, r, s, s + sweep);   // [C] 2D arc
  spEd->CloseEdition();
  if (!spArc) return E_FAIL;
  HWO_STEP("Update(bilge sketch)");
  if (FAILED(UpdateObj(spSketch))) return E_FAIL;

  HWO_STEP("CreateDirection(bilge)");
  CATIGSMUseDirection_var spDir = ioCtx.spGSMFactory->CreateDirection(spPln);       // [C] normal of the frame plane = X
  if (!spDir) return E_FAIL;
  HWO_STEP("CreateExtrude(bilge)");
  CATUnicodeString n1("Length1"), n2("Length2");
  CATIGSMUseExtrude_var spEx = ioCtx.spGSMFactory->CreateExtrude(spSketch, spDir,
      ioCtx.spParmFactory->CreateLength(n1, len1 / 1000.0), ioCtx.spParmFactory->CreateLength(n2, len2 / 1000.0), TRUE);   // [C]
  if (!spEx) return E_FAIL;
  oSurf = spEx;
  if (FAILED(InsertInSet(ioCtx, oSurf))) return E_FAIL;
  SetName(oSurf, iName);
  Track(ioCtx, oSurf);
  HWO_STEP("Update(bilge extrude)");
  return UpdateObj(oSurf);
}

// =====================================================================
// Panel : UC-PNL sequence = HWOOcxSfdBridge::CreatePanel (run OK 2026-12-08) + v01 centred offset / limit sides
// =====================================================================
HRESULT HWOMidBridge::CreatePanel(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                                  const CATListValCATIMmiMechanicalFeature_var &iLimits, const std::vector<int> &iSides,
                                  const HWOMidPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel)
{
  oPanel = NULL_var; ioCtx.lastWarn = "";
  HWO_STEP("CATISfdUseFunctionFactory");
  CATISfdUseFunctionFactory_var spFac = ioCtx.spContainer;            // [C] UC-PNL
  if (!spFac || !iSupport) return E_FAIL;
  CATIMmiMechanicalFeature_var spDest = ioCtx.spPart;
  CATISfdUsePanel_var spPanel;
  HWO_STEP("CreatePanel");
  if (FAILED(spFac->CreatePanel(spDest, spPanel, iSpec.concave ? TRUE : FALSE)) || !spPanel) return E_FAIL;   // [C]
  oPanel = spPanel; Track(ioCtx, oPanel);

  HWO_STEP("QueryInterface(panel)");
  CATIStrUseCategoryMngt_var spCat = spPanel; CATIStrUsePanelSurf_var spSurf = spPanel;
  CATIStrUsePlateExtrusionMngt_var spExtr = spPanel; CATIStrUsePanelLimitMngt_var spLim = spPanel; CATIStrUseMaterialMngt_var spMat = spPanel;
  if (!spCat || !spSurf || !spExtr || !spLim || !spMat) return E_FAIL;
  CATUnicodeString cat = iSpec.category.GetLengthInChar() ? iSpec.category : CATUnicodeString("SldPanel");
  ioCtx.lastStep = "SetCategory("; ioCtx.lastStep += cat; ioCtx.lastStep += ")";
  if (FAILED(spCat->SetCategory(cat, FALSE))) return E_FAIL;          // resets the alias -> name after  [C]
  SetName(spPanel, iSpec.name);

  HWO_STEP("SetSupport");
  CATBaseUnknown_var spSup = iSupport; CATIPLMNavOccurrence_var noOcc1, noOcc2;
  if (FAILED(spSurf->SetSupport(spSup, noOcc1, noOcc2))) return E_FAIL;    // 3-arg (1-arg deprecated R418) [C] [R]

  HWO_STEP("Thickness / Offset");
  CATICkeParm_var spThk, spOff;
  if (FAILED(spExtr->GetThickness(spThk)) || !spThk || FAILED(spExtr->GetOffset(spOff)) || !spOff) return E_FAIL;
  CATStrPlateOffsetMode mode = iSpec.centred ? catStrPlateCenter : catStrPlateOffset;   // [C] enum CATStrPlateOffsetMode
  HWO_STEP(iSpec.centred ? "SetOffsetMode(Center)" : "SetOffsetMode(Offset)");
  if (FAILED(spExtr->SetOffsetMode(mode)))
  {
    if (!iSpec.centred) return E_FAIL;                                 // [R] Offset mode works (OCX)
    ioCtx.lastWarn = "centred offset not applied (moulded face on the support)";   // [E] Center mode : warning only
    spExtr->SetOffsetMode(catStrPlateOffset);
  }
  if (!iSpec.centred) spOff->ValuateReal(Mm(0.0));                     // moulded face on the support
  CATStrOrientation thr = iSpec.throwOrientation; CATBaseUnknown_var noCtx;
  if (thr != StrUnknownOrientation)                                    // [R] OCX v02.1 : Unknown always fails -> not sent
  {
    HWO_STEP("SetThrowOrientation");
    if (FAILED(spExtr->SetThrowOrientation(thr, noCtx))) ioCtx.lastWarn = "thickness direction not applied (SFD default)";
  }
  spThk->ValuateReal(Mm(iSpec.thicknessMm));                           // [E] editable when the material standard allows it

  for (int i = 1; i <= iLimits.Size(); i++)                            // after each limit : SetOrientation  [C] UC-PNL
  {
    CATBaseUnknown_var spL = iLimits[i]; CATIPLMNavOccurrence_var no; CATUnicodeString noKey;
    HWO_STEP("SetLimitingObject");
    if (FAILED(spLim->SetLimitingObject(spL, no, no, noKey))) return E_FAIL;   // plane or closed sketch [C] [R]
    CATStrOrientation o = StrUnknownOrientation;                        // closed contour : Unknown keeps the inside [R]
    if ((int)iSides.size() >= i && iSides[i - 1] != 0) o = iSides[i - 1] > 0 ? StrSameOrientation : StrInvertOrientation;   // [E] Same = keep + normal side
    HWO_STEP(o == StrUnknownOrientation ? "SetOrientation(limit, Unknown)" : o == StrSameOrientation ? "SetOrientation(limit, Same)" : "SetOrientation(limit, Invert)");
    if (FAILED(spLim->SetOrientation(o, -1))) return E_FAIL;
  }
  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATUnicodeString m = iSpec.material;
    HWO_STEP("SetMaterial");
    if (FAILED(spMat->SetMaterial(m))) { ioCtx.lastWarn = "material '"; ioCtx.lastWarn += m; ioCtx.lastWarn += "' not set"; }   // [R] non-blocking
  }

  HWO_STEP("PlatesMngt::Run");
  CATISfdUsePlatesMngt_var spPlates = spPanel;                         // plate generation  [C] UC-PNL [R]
  if (!spPlates) return E_FAIL;
  CATListValCATIMmiMechanicalFeature_var noCuts;
  spPlates->SetCuttingElements(noCuts);
  HRESULT hr = E_FAIL;
  CATTry { hr = spPlates->Run(); }
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  if (FAILED(hr)) return hr;
  HWO_STEP("Update(panel)");
  return UpdateObj(oPanel);
}

// =====================================================================
// Stiffener SurfSurf : UC-STF / UC-EDT sequence + SchemeImport v02.3 / v02.4 run fixes
//   blocking  : AddStiffener, SetType, DMS, first / second surface, limits, SetSectionName (name must exist in the catalog)
//   warnings  : anchor, web / flange orientation (Unknown not sent), angle mode, material
// =====================================================================
HRESULT HWOMidBridge::CreateStiffenerSurfSurf(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                              const CATIMmiMechanicalFeature_var &iSecond, const CATIMmiMechanicalFeature_var &iStart,
                                              const CATIMmiMechanicalFeature_var &iEnd, const HWOMidStiffSpec &iSpec, CATBaseUnknown_var &oStf)
{
  oStf = NULL_var; ioCtx.lastWarn = "";
  HWO_STEP("QI CATIStrUseStiffenerMngt(panel)");
  CATIStrUseStiffenerMngt_var spMgt = iPanel;
  if (!spMgt || !iSecond) return E_FAIL;
  HWO_STEP("AddStiffener");
  if (FAILED(spMgt->AddStiffener(oStf)) || !oStf) return E_FAIL;      // [C]
  Track(ioCtx, oStf);
  HWO_STEP("SetType(catStrProfileSurfSurf)");
  CATIStrUseProfileType_var spType = oStf;
  if (!spType || FAILED(spType->SetType(catStrProfileSurfSurf))) return E_FAIL;   // [C]
  HWO_STEP("GetDelimitedSupport(panel)");
  CATIStrUsePlate_var spPanelPlate = iPanel;                           // DMS mandatory as first surface [C]
  CATIMmiMechanicalFeature_var spDMS;
  if (!spPanelPlate || FAILED(spPanelPlate->GetDelimitedSupport(spDMS)) || !spDMS) return E_FAIL;
  CATIStrUseProfileSurfSurf_var spSS = oStf;
  if (!spSS) return E_FAIL;
  CATBaseUnknown_var spFirst = spDMS, spSecond = iSecond; CATIPLMNavOccurrence_var no1, no2;
  HWO_STEP("SetFirstSurface(DMS)");
  if (FAILED(spSS->SetFirstSurface(spFirst, no1, no2))) return E_FAIL;     // [C] 3-arg (SFD & SDD)
  HWO_STEP("SetSecondSurface(trace plane)");
  if (FAILED(spSS->SetSecondSurface(spSecond, no1, no2))) return E_FAIL;
  CATIStrUseProfileLimitMngt_var spLim = oStf;                          // [C] UC-EDT explicit limits
  if (!!spLim)
  {
    CATIMmiMechanicalFeature_var spS = iStart, spE = iEnd;
    HWO_STEP("SetLimitingObject(start)");
    if (!!spS && FAILED(spLim->SetLimitingObject(catStrProfileStart, spS))) return E_FAIL;
    HWO_STEP("SetLimitingObject(end)");
    if (!!spE && FAILED(spLim->SetLimitingObject(catStrProfileEnd,   spE))) return E_FAIL;
  }
  CATIStrUseCategoryMngt_var spCat = oStf;
  if (!!spCat && iSpec.category.GetLengthInChar() > 0) { CATUnicodeString c = iSpec.category; spCat->SetCategory(c, FALSE); }
  SetName(oStf, iSpec.name);
  HWO_STEP("QI CATIStrUseSectionMngt");
  CATIStrUseSectionMngt_var spSec = oStf;
  if (!spSec) return E_FAIL;
  CATUnicodeString sec = iSpec.section;
  ioCtx.lastStep = "SetSectionName("; ioCtx.lastStep += sec; ioCtx.lastStep += ") - section not in the Structure catalog?";
  if (FAILED(spSec->SetSectionName(sec))) return E_FAIL;               // DB lookup -> the name must exist [C] [R] v02.3 run
  CATUnicodeString anchor = iSpec.anchor.GetLengthInChar() ? iSpec.anchor : CATUnicodeString("catStrWebCenter");
  HWO_STEP("SetAnchorPoint");
  if (FAILED(spSec->SetAnchorPoint(anchor))) { ioCtx.lastWarn = "anchor '"; ioCtx.lastWarn += anchor; ioCtx.lastWarn += "' not set"; }
  CATBaseUnknown_var noCtx;
  CATStrOrientation web = iSpec.web, flg = iSpec.flange;
  HWO_STEP("SetWebOrientation");
  if (web != StrUnknownOrientation && FAILED(spSec->SetWebOrientation(web, noCtx))) ioCtx.lastWarn = "web orientation not set";
  HWO_STEP("SetFlangeOrientation");
  if (flg != StrUnknownOrientation && FAILED(spSec->SetFlangeOrientation(flg, noCtx))) ioCtx.lastWarn = "flange orientation not set";
  HWO_STEP("SetAngleMode(NormalToPlate)");
  if (FAILED(spSec->SetAngleMode(catStrNormalToPlate))) ioCtx.lastWarn = "angle mode not set";
  CATStrWebAnchorPointOffsetMode offMode = catStrPlateFace;            // [C] UC-STF
  spSec->SetWebAnchorPointOffsetMode(offMode);
  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATIStrUseMaterialMngt_var spMat = oStf; CATUnicodeString m = iSpec.material;
    HWO_STEP("SetMaterial");
    if (!spMat || FAILED(spMat->SetMaterial(m))) { ioCtx.lastWarn = "material '"; ioCtx.lastWarn += m; ioCtx.lastWarn += "' not set"; }
  }
  HWO_STEP("Update(stiffener)");
  return UpdateObj(oStf);
}

// =====================================================================
// Opening = HWOOcxSfdBridge::CreatePlateOpening (v05)                    [C] CATIStrUseOpeningMngt / OutputProfile / 3DObject
//   mode 1 OutputProfile : SetOutputProfile(contour) · SetDirection(support plane) · SetLimitMode(Through)
//   mode 2 3DObject      : SetIntersectingElement(contour, NULL_var, NULL_var)  (1-argument form deprecated R421)
//   both : SetExtrusionMode(Normal) [E] non-blocking ; failed opening -> RemoveOpening
// =====================================================================
HRESULT HWOMidBridge::AddOpening(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel, const CATIMmiMechanicalFeature_var &iSupport,
                                 const CATIMmiMechanicalFeature_var &iContour, const CATUnicodeString &iName, int iMode, int &oUsed,
                                 CATIMmiMechanicalFeature_var &oOpening)
{
  oOpening = NULL_var; oUsed = 0; ioCtx.lastWarn = "";
  HWO_STEP("QI CATIStrUseOpeningMngt(panel)");
  CATIStrUseOpeningMngt_var spMgt = iPanel;                            // [C] Panel / Plate implement it
  if (!spMgt || !iContour) return E_FAIL;
  HRESULT hr = E_FAIL;
  for (int m = 1; m <= 2 && FAILED(hr); m++)
  {
    if (iMode != 0 && iMode != m) continue;
    if (m == 1 && !iSupport) continue;
    CATStrOpeningCreationMode cm = (m == 1) ? catStrOpeningOutputProfile : catStrOpening3DObject;
    CATIMmiMechanicalFeature_var spOpen;
    HWO_STEP(m == 1 ? "AddOpening(OutputProfile)" : "AddOpening(3DObject)");
    hr = E_FAIL;
    CATTry { hr = spMgt->AddOpening(spOpen, cm); }
    CATCatch(CATError, pError) { hr = CATReturnError(pError); }
    CATEndTry;
    if (FAILED(hr) || !spOpen) { hr = E_FAIL; continue; }
    CATIMmiMechanicalFeature_var spC = iContour, spDir = iSupport;
    if (m == 1)
    {
      CATIStrUseOpeningOutputProfile_var spOP = spOpen;
      HWO_STEP("OutputProfile: SetOutputProfile");
      if (!spOP || FAILED(spOP->SetOutputProfile(spC))) hr = E_FAIL;
      if (SUCCEEDED(hr)) { HWO_STEP("OutputProfile: SetDirection(support)"); if (FAILED(spOP->SetDirection(spDir))) hr = E_FAIL; }
      if (SUCCEEDED(hr)) { HWO_STEP("OutputProfile: SetLimitMode(Through)"); spOP->SetLimitMode(catStrOpeningLimitsThrough); }   // [E] non-blocking
    }
    else
    {
      CATIStrUseOpening3DObject_var sp3D = spOpen;
      CATIPLMNavOccurrence_var spNo1, spNo2;
      HWO_STEP("3DObject: SetIntersectingElement");
      if (!sp3D || FAILED(sp3D->SetIntersectingElement(spC, spNo1, spNo2))) hr = E_FAIL;
    }
    if (SUCCEEDED(hr))
    {
      CATIStrUseOpeningExtrusionMngt_var spEx = spOpen;
      if (!!spEx) spEx->SetExtrusionMode(catStrOpeningExtrusionNormal);        // [E] contour projected on the moulded form
      SetName(spOpen, iName);
      HWO_STEP(m == 1 ? "Update(opening OutputProfile)" : "Update(opening 3DObject)");
      hr = UpdateObj(spOpen);
    }
    if (FAILED(hr)) { HRESULT hrRm = E_FAIL; CATTry { hrRm = spMgt->RemoveOpening(spOpen); } CATCatch(CATError, pError) { hrRm = CATReturnError(pError); } CATEndTry; (void)hrRm; }
    else { oUsed = m; oOpening = spOpen; Track(ioCtx, spOpen); }
  }
  return hr;
}

// =====================================================================
void HWOMidBridge::SelectedObjectNames(CATListOfCATUnicodeString &oNames)
{
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) return;
  CATCSO *pCSO = pEditor->GetCSO();
  if (NULL == pCSO || pCSO->GetSize() < 1) return;
  pCSO->InitElementList();
  CATPathElement *pPath = (CATPathElement *)pCSO->NextElement();      // [D] CSO elements are CATPathElement (HWOStairGen)
  if (NULL == pPath) return;
  pPath->InitToLeafElement();
  for (CATBaseUnknown *pObj = pPath->NextFatherElement(); pObj; pObj = pPath->NextFatherElement())
  {
    CATBaseUnknown_var spObj = pObj;
    CATUnicodeString n = NameOfObject(spObj);
    if (n.GetLengthInChar() > 0) oNames.Append(n);
  }
}

HRESULT HWOMidBridge::Update(HWOMidContext &ioCtx, const CATBaseUnknown_var &iObject)
{
  return UpdateObj(!!iObject ? iObject : CATBaseUnknown_var(ioCtx.spPart));
}

static HRESULT DeleteEntity(const CATBaseUnknown_var &iObj)
{
  CATIUseEntity_var spEnt = iObj;
  if (!spEnt) return E_FAIL;
  CATBoolean can = FALSE;
  HRESULT hr = E_FAIL;
  CATTry { if (SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, can)) && can) hr = DataCommonProtocolServices::Delete(spEnt); }   // [C]
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  return hr;
}

HRESULT HWOMidBridge::DeleteObject(HWOMidContext &ioCtx, const CATBaseUnknown_var &iObject)
{
  if (!iObject) return S_FALSE;
  HRESULT hr = DeleteEntity(iObject);
  CATListValCATBaseUnknown_var keep;                                  // forget it (no second delete at rollback)
  for (int i = 1; i <= ioCtx.created.Size(); i++) if (ioCtx.created[i] != iObject) keep.Append(ioCtx.created[i]);
  ioCtx.created = keep;
  return hr;
}

HRESULT HWOMidBridge::RollbackFrom(HWOMidContext &ioCtx, int iFrom)
{
  HRESULT hr = S_OK;
  if (iFrom < 0) iFrom = 0;
  for (int i = ioCtx.created.Size(); i > iFrom; i--)                  // reverse creation order
    if (FAILED(DeleteEntity(ioCtx.created[i]))) hr = S_FALSE;
  CATListValCATBaseUnknown_var keep;
  for (int i = 1; i <= iFrom && i <= ioCtx.created.Size(); i++) keep.Append(ioCtx.created[i]);
  ioCtx.created = keep;
  return hr;
}

HRESULT HWOMidBridge::Rollback(HWOMidContext &ioCtx) { return RollbackFrom(ioCtx, 0); }
