// =====================================================================
// HWOStairBridge.cpp  —  v01
//   Evidence tags : [C] Confirmed in local R2026x doc  [D] Derived  [E] Estimate (check at first run)
//   UC-MBR : CAASfdFuncDesign/CAASfdUcCreateMember.htm
//   UC-PNL : CAASfdFuncDesign/CAASfdUcCreatePanel.htm
//   REF    : generated/refman/L1Class.txt, CATStrUseItf/enum_CATStrProfileCreationMode
// =====================================================================
#include "HWOStairBridge.h"

#include "CATError.h"
#include "CATErrorMacros.h"                    // CATTry / CATCatch
#include "CATFrmEditor.h"                      // CATAfrFoundation
#include "CATIPartRequest.h"                    // CATMecModLiveUseItf  [C] GetSurfBodies (v05.1)
#include "CATCSO.h"                            // CATAfrFoundation  [C] InitElementList / NextElement
#include "CATPathElement.h"                    // CATVisItf
#include "CATIAlias.h"                         // ObjectModelerSystem
#include "CATIUseEntity.h"                     // DataCommonProtocolUse
#include "DataCommonProtocolServices.h"        // DataCommonProtocolUse
#include "CATIMmiUsePrtPart.h"                 // CATMecModLiveUseItf
#include "CATIMmiUseSetFactory.h"              // CATMecModUseItf
#include "CATIGSMUseProceduralView.h"          // CATGSMUseItf
#include "CATIGSMUsePlaneEquation.h"
#include "CATIGSMUsePointCoord.h"
#include "CATICkeParm.h"                       // KnowledgeItf
#include "CATIParmPublisher.h"                 // KnowledgeItf
#include "CATISfdUseFunctionFactory.h"         // CATStrUseItf
#include "CATISfdUseMember.h"
#include "CATISfdUsePanel.h"
#include "CATISfdUsePlatesMngt.h"
#include "CATIStrUsePanelSurf.h"
#include "CATIStrUsePanelLimitMngt.h"
#include "CATIStrUsePlateExtrusionMngt.h"
#include "CATIStrUseCategoryMngt.h"
#include "CATIStrUseMaterialMngt.h"
#include "CATIStrUseProfileType.h"
#include "CATIStrUseProfilePtPt.h"
#include "CATIStrUseSectionMngt.h"
#include "CATStrUseProfileCreationMode.h"      // catStrProfilePts  [C] REF enum
#include "CATStrUsePlateOffsetMode.h"
#include "CATSfdUseDiscipline.h"
#include "CATIPLMNavOccurrence.h"              // CATPLMComponentInterfaces
#include "CATISktUseSketchFactory.h"           // CATSketcherUseItf  (v03 contour plates)
#include "CATISktUseSketchEditor.h"
#include "CATISktUseSketch.h"                  // v04 GetAxisData
#include "CATISktUse2DWFFactory.h"
#include "CATISktUse2DPoint.h"
#include "CATISktUse2DCurve.h"
#include "CATIMmiUseBasicInsertion.h"          // CATMecModUseItf
#include <stdio.h>
#include <math.h>

static CATUnicodeString MmString(double iMm) { char b[64]; sprintf(b, "%.6gmm", iMm); return CATUnicodeString(b); }

static void Track(HWOStairContext &ioCtx, const CATBaseUnknown_var &iObj) { if (!!iObj) ioCtx.created.Append(iObj); }

static void SetName(const CATBaseUnknown_var &iObj, const CATUnicodeString &iName)
{
  if (iName.GetLengthInChar() <= 0) return;
  CATIStrUseCategoryMngt_var spCat = iObj;                  // SFD objects  [C] UC-MBR
  if (!!spCat) { spCat->SetAutomaticName(FALSE); spCat->SetName(iName); return; }
  CATIAlias_var spAlias = iObj;                             // GSD features / sets [C] REF CATIAlias::SetAlias
  if (!!spAlias) spAlias->SetAlias(iName);
}

static CATUnicodeString NameOf(const CATBaseUnknown_var &iObj)
{
  CATIAlias_var spAlias = iObj;                             // [E] SFD member/panel alias == name set by SetName
  if (!spAlias) return CATUnicodeString();
  return spAlias->GetAlias();
}

static int StartsWith(const CATUnicodeString &iS, const CATUnicodeString &iPrefix)
{
  int n = iPrefix.GetLengthInChar();
  return n > 0 && iS.GetLengthInChar() >= n && iS.SubString(0, n) == iPrefix;
}

static HRESULT InsertIn(const CATIMmiMechanicalFeature_var &iFeat, const CATIMmiMechanicalFeature_var &iSet)
{
  CATIGSMUseProceduralView_var spPV = iFeat;                // factory never aggregates  [C]
  if (!spPV) return E_FAIL;
  CATIMmiMechanicalFeature_var spNone;
  return spPV->InsertInProceduralView(iSet, FALSE, spNone);
}

// =====================================================================
HRESULT HWOStairBridge::InitFromPart(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iPart, CATUnicodeString &oMsg)
{
  ioCtx.spPart = iPart;
  if (!ioCtx.spPart || FAILED(ioCtx.spPart->GetPrtContainer(ioCtx.spContainer)) || !ioCtx.spContainer)
  { oMsg = "Spec container not found"; return E_FAIL; }
  ioCtx.spSfdPart = NULL_var;                                     // not used on the SDD reference part
  ioCtx.spGSMFactory  = ioCtx.spContainer;                        // [E] QI on spec container (v05.1 pattern)
  ioCtx.spParmFactory = ioCtx.spContainer;                        // [C] "fact = cont"
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory) { oMsg = "GSD / Knowledge factory not available"; return E_FAIL; }
  ioCtx.created.RemoveAll();
  oMsg = "OK";
  return S_OK;
}

CATUnicodeString HWOStairBridge::NameOfObject(const CATBaseUnknown_var &iObj) { return NameOf(iObj); }

// =====================================================================
HRESULT HWOStairBridge::InitFromActivePart(HWOStairContext &ioCtx, CATUnicodeString &oMsg)
{
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) { oMsg = "No current editor"; return E_FAIL; }
  CATPathElement activePath = pEditor->GetUIActiveObject();      // [C] UC-UIA (no AddRef)
  activePath.InitToLeafElement();
  CATBaseUnknown_var spActive = activePath.NextFatherElement();
  CATIMmiUsePrtPart_var spPrtPart = spActive;
  if (!spPrtPart) { oMsg = "Activate the SFD 3D Part first (UI-active object is not a 3D Part)"; return E_FAIL; }
  ioCtx.spPart = spActive;
  if (!ioCtx.spPart || FAILED(ioCtx.spPart->GetPrtContainer(ioCtx.spContainer)) || !ioCtx.spContainer)
  { oMsg = "Spec container not found"; return E_FAIL; }

  ioCtx.spSfdPart = ioCtx.spPart;                                 // [C] CATISfdUsePart on MechanicalPart
  if (!ioCtx.spSfdPart) { oMsg = "Part is not an SFD structure system"; return E_FAIL; }
  CATSfdDiscipline diag; CATUnicodeString other;
  HRESULT hr = ioCtx.spSfdPart->IsSFDSystem(diag, other);         // [C] REF; [E] diag semantics
  if (FAILED(hr) || (diag != SfdDisciplineAlreadyStructure && diag != SfdSetDisciplineOK))
  { oMsg = "V_Discipline is not Structure_System ("; oMsg += other; oMsg += ")"; return E_FAIL; }

  ioCtx.spGSMFactory  = ioCtx.spContainer;                        // [E] QI on spec container (v05.1 pattern)
  ioCtx.spParmFactory = ioCtx.spContainer;                        // [C] "fact = cont"
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory) { oMsg = "GSD / Knowledge factory not available"; return E_FAIL; }
  ioCtx.created.RemoveAll();
  oMsg = "OK";
  return S_OK;
}

HRESULT HWOStairBridge::CreateSet(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iFather,
                                  const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSet)
{
  CATIMmiUseSetFactory_var spSetFactory = ioCtx.spContainer;      // [C] implemented by the spec container
  if (!spSetFactory) return E_FAIL;
  CATIMmiMechanicalFeature_var spFather = !!iFather ? iFather : ioCtx.spPart;
  HRESULT hr = spSetFactory->CreateGeometricalSet(iName, spFather, oSet, -1);   // [C] REF
  if (FAILED(hr) || !oSet) return E_FAIL;
  Track(ioCtx, oSet);
  return S_OK;
}

// =====================================================================
// Regeneration : delete the previous stair with the same tag.
//   members / panels by name prefix   [C] CATISfdUsePart::GetMembers / GetPanels
//   their father geometrical sets     [C] CATIMmiMechanicalFeature::GetMechanicalFather
//   deletion                          [C] DataCommonProtocolServices::CanDelete / Delete
//   [E] deleting a panel deletes its plates; deleting a set deletes its reference points / planes
// =====================================================================
HRESULT HWOStairBridge::DeleteByPrefix(HWOStairContext &ioCtx, const CATUnicodeString &iPrefix,
                                       const CATUnicodeString &iSetName, int &oDeleted)
{
  oDeleted = 0;
  if (!ioCtx.spSfdPart) return E_FAIL;
  CATListValCATIMmiMechanicalFeature_var members, panels, victims, sets;
  ioCtx.spSfdPart->GetMembers(members);
  ioCtx.spSfdPart->GetPanels(panels);
  for (int i = 1; i <= members.Size(); i++) if (StartsWith(NameOf(members[i]), iPrefix)) victims.Append(members[i]);
  for (int i = 1; i <= panels.Size(); i++)  if (StartsWith(NameOf(panels[i]),  iPrefix)) victims.Append(panels[i]);

  for (int i = 1; i <= victims.Size(); i++)
  {
    CATIMmiMechanicalFeature_var spFather;
    if (!!victims[i] && SUCCEEDED(victims[i]->GetMechanicalFather(spFather)) && !!spFather && NameOf(spFather) == iSetName)
    {
      int known = 0;
      for (int k = 1; k <= sets.Size(); k++) if (sets[k] == spFather) known = 1;   // [E] _var equality = same object
      if (!known) sets.Append(spFather);
    }
  }
  for (int i = 1; i <= victims.Size(); i++)
  {
    CATIUseEntity_var spEnt = victims[i];
    CATBoolean can = FALSE;
    if (!!spEnt && SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, can)) && can)
      if (SUCCEEDED(DataCommonProtocolServices::Delete(spEnt))) oDeleted++;
  }
  for (int i = 1; i <= sets.Size(); i++)
  {
    CATIUseEntity_var spEnt = sets[i];
    CATBoolean can = FALSE;
    if (!!spEnt && SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, can)) && can)
      if (SUCCEEDED(DataCommonProtocolServices::Delete(spEnt))) oDeleted++;
  }
  return S_OK;
}

// =====================================================================
HRESULT HWOStairBridge::DeleteSetByName(HWOStairContext &ioCtx, const CATUnicodeString &iSetName, int &oDeleted)
{
  oDeleted = 0;
  CATIPartRequest_var spReq = ioCtx.spPart;                        // [C] REF CATIPartRequest on the MechanicalPart
  if (!spReq) return E_FAIL;
  CATListValCATBaseUnknown_var sets;
  CATUnicodeString allViews("MfDefault3DView");                    // [C] default context (v05.1 HWOSfdBrepExtractorCAA)
  if (FAILED(spReq->GetSurfBodies(allViews, sets))) return E_FAIL;
  for (int i = 1; i <= sets.Size(); i++)
  {
    if (NameOf(sets[i]) != iSetName) continue;
    CATIUseEntity_var spEnt = sets[i];
    CATBoolean can = FALSE;
    if (!!spEnt && SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, can)) && can)
      if (SUCCEEDED(DataCommonProtocolServices::Delete(spEnt))) oDeleted++;
  }
  return S_OK;
}

// =====================================================================
HRESULT HWOStairBridge::CreatePoint(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                                    const double iMm[3], const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPoint)
{
  oPoint = NULL_var;
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory) return E_FAIL;
  CATUnicodeString nx("X"), ny("Y"), nz("Z");                     // CreateLength value in METERS [C]
  CATIGSMUsePointCoord_var spP = ioCtx.spGSMFactory->CreatePoint(
      ioCtx.spParmFactory->CreateLength(nx, iMm[0] / 1000.0),
      ioCtx.spParmFactory->CreateLength(ny, iMm[1] / 1000.0),
      ioCtx.spParmFactory->CreateLength(nz, iMm[2] / 1000.0));    // [C] CreatePoint(3 x CATICkeParm_var)
  if (!spP) return E_FAIL;
  oPoint = spP;
  if (FAILED(InsertIn(oPoint, iSet))) return E_FAIL;
  SetName(oPoint, iName);
  Track(ioCtx, oPoint);
  return Update(ioCtx, oPoint);                                   // "aggregated feature has to be updated" [C]
}

HRESULT HWOStairBridge::CreatePlane(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                                    double iA, double iB, double iC, double iDmm,
                                    const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPlane)
{
  oPlane = NULL_var;
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory) return E_FAIL;
  CATUnicodeString na("A"), nb("B"), nc("C"), nd("D");
  CATIGSMUsePlaneEquation_var spPl = ioCtx.spGSMFactory->CreatePlane(   // Ax+By+Cz=D  [C] REF (4 x CATICkeParm_var)
      ioCtx.spParmFactory->CreateReal(na, iA), ioCtx.spParmFactory->CreateReal(nb, iB),
      ioCtx.spParmFactory->CreateReal(nc, iC), ioCtx.spParmFactory->CreateLength(nd, iDmm / 1000.0));
  if (!spPl) return E_FAIL;
  oPlane = spPl;
  if (FAILED(InsertIn(oPlane, iSet))) return E_FAIL;
  SetName(oPlane, iName);
  Track(ioCtx, oPlane);
  return Update(ioCtx, oPlane);
}

// =====================================================================
// v04 : contour sketch ON the plate support (sketch support = plate support plane)
//   UC CAASkiBasicGeometries : factory = QI on CATPrtCont, 2D factory = QI on the sketch,
//   points + lines + SetStartPoint / SetEndPoint (closed connected profile), CloseEdition
//   The 2D coordinates are computed in the sketch's own axis (GetAxisData), so whatever
//   origin / H / V CATIA chose for the plane, the profile lands on the real plate outline.
// =====================================================================
static void Unit3(double v[3])
{
  double l = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  if (l > 1e-12) { v[0] /= l; v[1] /= l; v[2] /= l; }
}

HRESULT HWOStairBridge::CreateContourSketch(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                                            const CATIMmiMechanicalFeature_var &iSupport,
                                            const double *iXYZ, int iNbPoints, const CATUnicodeString &iName,
                                            CATIMmiMechanicalFeature_var &oSketch, CATUnicodeString *oStep)
{
#define HWO_STEP(t) if (oStep) *oStep = CATUnicodeString(t)
  oSketch = NULL_var;
  if (iNbPoints < 3 || NULL == iXYZ || !iSupport) return E_INVALIDARG;
  HWO_STEP("CATISktUseSketchFactory");
  CATISktUseSketchFactory_var spFact = ioCtx.spContainer;                       // [C] UC: QI on CATPrtCont
  if (!spFact) return E_FAIL;
  HWO_STEP("CreateSketch(support)");
  CATBaseUnknown_var spSup = iSupport;
  CATIMmiMechanicalFeature_var spSketch = spFact->CreateSketch(spSup);          // [C] sketch on the support plane
  if (!spSketch) return E_FAIL;
  oSketch = spSketch;
  Track(ioCtx, oSketch);

  CATIMmiUseBasicInsertion_var spIns = spSketch;                                 // [E] move it into the stair set
  if (!!spIns && !!iSet) spIns->InsertInside(iSet);

  // sketch axis (origin / H / V) as CATIA placed it on the support
  HWO_STEP("GetAxisData");
  CATISktUseSketch_var spSk = spSketch;
  if (!spSk) return E_FAIL;
  double o[3] = { 0, 0, 0 }, h[3] = { 0, 0, 0 }, v[3] = { 0, 0, 0 };
  HRESULT hrAx = spSk->GetAxisData(o, h, v);
  if (FAILED(hrAx) || (h[0] == 0 && h[1] == 0 && h[2] == 0))
  {                                                                              // [E] axis computed at update
    Update(ioCtx, oSketch);
    hrAx = spSk->GetAxisData(o, h, v);
  }
  if (FAILED(hrAx)) return E_FAIL;
  Unit3(h); Unit3(v);

  HWO_STEP("OpenEdition");
  CATISktUseSketchEditor_var spEd = spSketch;                                    // [C] Open / CloseEdition
  CATISktUse2DWFFactory_var  sp2D = spSketch;                                    // [C] 2D factory = QI on the sketch
  if (!spEd || !sp2D || FAILED(spEd->OpenEdition())) return E_FAIL;

  // 3D (mm) -> sketch 2D : orthogonal projection on the support plane
  double *uv = new double[2 * iNbPoints];
  for (int i = 0; i < iNbPoints; i++)
  {
    double d[3] = { iXYZ[3 * i] - o[0], iXYZ[3 * i + 1] - o[1], iXYZ[3 * i + 2] - o[2] };
    uv[2 * i]     = d[0] * h[0] + d[1] * h[1] + d[2] * h[2];
    uv[2 * i + 1] = d[0] * v[0] + d[1] * v[1] + d[2] * v[2];
  }
  HWO_STEP("CreatePoint/CreateLine");
  HRESULT hr = S_OK;
  CATISktUse2DPoint_var *pts = new CATISktUse2DPoint_var[iNbPoints];
  for (int i = 0; i < iNbPoints; i++)
  {
    pts[i] = sp2D->CreatePoint(uv + 2 * i);
    if (!pts[i]) hr = E_FAIL;
  }
  for (int i = 0; SUCCEEDED(hr) && i < iNbPoints; i++)
  {
    int j = (i + 1) % iNbPoints;
    CATISktUse2DCurve_var spCrv = sp2D->CreateLine(uv + 2 * i, uv + 2 * j);
    if (!spCrv) { hr = E_FAIL; break; }
    spCrv->SetStartPoint(pts[i]);                                                // connected closed profile [C] UC
    spCrv->SetEndPoint(pts[j]);
  }
  delete [] pts;
  delete [] uv;
  spEd->CloseEdition();
  if (FAILED(hr)) return hr;
  SetName(oSketch, iName);
  HWO_STEP("Update(sketch)");
  return Update(ioCtx, oSketch);
#undef HWO_STEP
}

// =====================================================================
// Member Point-Point : sequence of UC-MBR "Creating SFD member using Point-Point"  [C]
//   CreateMember(geomSet) -> SetCategory("Beam") -> SetAutomaticName(FALSE) -> SetName
//   -> SetMaterial -> SetType(catStrProfilePts) -> SetSectionName -> SetAnchorPoint
//   -> GetAngle()->Valuate -> SetStartPoint / SetEndPoint
// =====================================================================
HRESULT HWOStairBridge::CreateMemberPtPt(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                                         const CATIMmiMechanicalFeature_var &iStart, const CATIMmiMechanicalFeature_var &iEnd,
                                         const HWOStairMemberSpec &iSpec, CATBaseUnknown_var &oMember)
{
  oMember = NULL_var;
  CATISfdUseFunctionFactory_var spFact = ioCtx.spContainer;       // [C] UC-MBR "!(spSfdFunctionFactory = spContainer)"
  if (!spFact || !iStart || !iEnd) return E_FAIL;
  CATIMmiMechanicalFeature_var spDest = iSet;
  CATISfdUseMember_var spMember;
  HRESULT hr = spFact->CreateMember(spDest, spMember);            // [C] REF
  if (FAILED(hr) || !spMember) return E_FAIL;
  oMember = spMember;
  Track(ioCtx, oMember);

  CATIStrUseCategoryMngt_var spCat = spMember;
  if (!spCat) return E_FAIL;
  CATUnicodeString cat = iSpec.category;
  if (FAILED(spCat->SetCategory(cat))) return E_FAIL;             // resets alias -> name after  [C]
  SetName(spMember, iSpec.name);

  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATIStrUseMaterialMngt_var spMat = spMember;
    CATUnicodeString mat = iSpec.material;
    if (!spMat || FAILED(spMat->SetMaterial(mat))) return E_FAIL;
  }
  CATIStrUseProfileType_var spType = spMember;
  if (!spType || FAILED(spType->SetType(catStrProfilePts))) return E_FAIL;   // [C] enum CATStrProfileCreationMode

  CATIStrUseSectionMngt_var spSec = spMember;
  if (!spSec) return E_FAIL;
  CATUnicodeString sec = iSpec.sectionName;
  if (FAILED(spSec->SetSectionName(sec))) return E_FAIL;           // DB lookup of the section [C]; name must exist in resources
  CATUnicodeString anchor = iSpec.anchorPoint.GetLengthInChar() ? iSpec.anchorPoint : CATUnicodeString("catStrGravity");
  if (FAILED(spSec->SetAnchorPoint(anchor))) return E_FAIL;        // legal values listed in REF [C]
  CATICkeParm_var spAngle;
  if (SUCCEEDED(spSec->GetAngle(spAngle)) && !!spAngle)
    spAngle->Valuate(iSpec.betaDeg * 3.14159265358979323846 / 180.0);   // [E] MKS angle = radian (UC uses Valuate(0))

  CATIStrUseProfilePtPt_var spPts = spMember;
  if (!spPts) return E_FAIL;
  CATIMmiMechanicalFeature_var s = iStart, e = iEnd;
  if (FAILED(spPts->SetStartPoint(s))) return E_FAIL;               // [C] REF 1-argument version (same part)
  if (FAILED(spPts->SetEndPoint(e)))   return E_FAIL;
  return S_OK;
}

// =====================================================================
// Panel : UC-PNL sequence (v05.1 HWOSfdApiBridge::CreatePanel + CreatePlateOnPlane)  [C]
// =====================================================================
HRESULT HWOStairBridge::CreatePanel(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iDest,
                                    const CATIMmiMechanicalFeature_var &iSupport,
                                    const CATListValCATIMmiMechanicalFeature_var &iLimits,
                                    const HWOStairPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel)
{
  oPanel = NULL_var;
  CATISfdUseFunctionFactory_var spFact = ioCtx.spContainer;
  if (!spFact || !iSupport) return E_FAIL;
  CATISfdUsePanel_var spPanel;
  CATIMmiMechanicalFeature_var spDest = !!iDest ? iDest : ioCtx.spPart;
  HRESULT hr = spFact->CreatePanel(spDest, spPanel, FALSE);        // [C] REF; [E] a geometrical set accepted as destination
  if ((FAILED(hr) || !spPanel) && spDest != ioCtx.spPart)
  { spDest = ioCtx.spPart; hr = spFact->CreatePanel(spDest, spPanel, FALSE); }   // v05.1 used the part  [C]
  if (FAILED(hr) || !spPanel) return E_FAIL;
  oPanel = spPanel;
  Track(ioCtx, oPanel);

  CATIStrUseCategoryMngt_var       spCat  = spPanel;
  CATIStrUsePanelSurf_var          spSurf = spPanel;
  CATIStrUsePlateExtrusionMngt_var spExtr = spPanel;
  CATIStrUsePanelLimitMngt_var     spLim  = spPanel;
  CATIStrUseMaterialMngt_var       spMat  = spPanel;
  if (!spCat || !spSurf || !spExtr || !spLim || !spMat) return E_FAIL;

  CATUnicodeString category = iSpec.category;
  if (FAILED(spCat->SetCategory(category, FALSE))) return E_FAIL;
  SetName(spPanel, iSpec.name);

  CATBaseUnknown_var spSup = iSupport;                             // 3-arg SetSupport (1-arg deprecated R418) [C]
  CATIPLMNavOccurrence_var spNo1, spNo2;
  if (FAILED(spSurf->SetSupport(spSup, spNo1, spNo2))) return E_FAIL;

  CATICkeParm_var spThk, spOff;
  if (FAILED(spExtr->GetThickness(spThk)) || !spThk) return E_FAIL;
  if (FAILED(spExtr->GetOffset(spOff)) || !spOff)   return E_FAIL;
  if (FAILED(spExtr->SetOffsetMode(catStrPlateOffset))) return E_FAIL;
  CATUnicodeString zero = MmString(0.0), thk = MmString(iSpec.thicknessMm);
  spOff->ValuateReal(zero);                                        // molded face on the support plane
  CATStrOrientation thr = iSpec.throwOrientation;
  CATBaseUnknown_var spNoCtx;
  if (FAILED(spExtr->SetThrowOrientation(thr, spNoCtx))) return E_FAIL;   // [E] effect of global orientation on throw
  spThk->ValuateReal(thk);                                         // [E] thickness editable once material standard allows

  for (int i = 1; i <= iLimits.Size(); i++)                        // after each limit: SetOrientation  [C] UC-PNL
  {
    CATBaseUnknown_var spL = iLimits[i];
    CATIPLMNavOccurrence_var spNo;
    CATUnicodeString noName;
    if (FAILED(spLim->SetLimitingObject(spL, spNo, spNo, noName))) return E_FAIL;
    if (FAILED(spLim->SetOrientation(StrUnknownOrientation, -1))) return E_FAIL;   // [E] side kept = containing the polygon
  }
  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATUnicodeString mat = iSpec.material;
    if (FAILED(spMat->SetMaterial(mat))) return E_FAIL;
  }

  CATISfdUsePlatesMngt_var spPlates = spPanel;                     // generate the plate  [C] UC-PNL
  if (!spPlates) return E_FAIL;
  CATListValCATIMmiMechanicalFeature_var noCuts;
  spPlates->SetCuttingElements(noCuts);
  hr = E_FAIL;
  CATTry { hr = spPlates->Run(); }
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  return hr;
}

// =====================================================================
HRESULT HWOStairBridge::PublishSpec(HWOStairContext &ioCtx, const CATBaseUnknown_var &iOwner,
                                    const CATUnicodeString &iName, const CATUnicodeString &iText)
{
  CATIParmPublisher_var spPub = iOwner;                            // [C] persistent parameter must be aggregated
  if (!spPub || !spPub->AllowUserAppend() || !ioCtx.spParmFactory) return E_FAIL;   // [E] -> spec only in the side file
  CATICkeParm_var spP = ioCtx.spParmFactory->CreateString(iName, iText);   // [C] REF
  if (!spP) return E_FAIL;
  CATBaseUnknown_var spElt = spP;
  spPub->AppendElement(spElt);
  Track(ioCtx, spElt);
  return S_OK;
}

// =====================================================================
// Selected stair : first CSO element; walk the path from leaf to root and
// return the tag of the first object named "HWO_STAIR_<tag>" or "<tag>_<ROLE>..."
//   [C] CATCSO InitElementList / NextElement, CATPathElement Init/NextFatherElement  (v05.1)
// =====================================================================
CATUnicodeString HWOStairBridge::SelectedStairTag()
{
  CATUnicodeString none;
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) return none;
  CATCSO *pCSO = pEditor->GetCSO();
  if (NULL == pCSO || pCSO->GetSize() < 1) return none;
  pCSO->InitElementList();
  CATPathElement *pPath = (CATPathElement *)pCSO->NextElement();  // [D] CSO elements are CATPathElement
  if (NULL == pPath) return none;
  pPath->InitToLeafElement();
  CATUnicodeString setPrefix("HWO_STAIR_");
  for (CATBaseUnknown *pObj = pPath->NextFatherElement(); pObj; pObj = pPath->NextFatherElement())
  {
    CATBaseUnknown_var spObj = pObj;
    CATUnicodeString n = NameOf(spObj);
    if (StartsWith(n, setPrefix)) return n.SubString(setPrefix.GetLengthInChar(), n.GetLengthInChar() - setPrefix.GetLengthInChar());
  }
  return none;
}

// =====================================================================
HRESULT HWOStairBridge::Update(HWOStairContext &ioCtx, const CATBaseUnknown_var &iObject)
{
  CATBaseUnknown_var spTarget = !!iObject ? iObject : CATBaseUnknown_var(ioCtx.spPart);
  CATIUseEntity_var spEnt = spTarget;
  if (!spEnt) return E_FAIL;
  HRESULT hr = E_FAIL;
  CATTry { hr = DataCommonProtocolServices::Update(spEnt); }       // [C] signature
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  return hr;
}

HRESULT HWOStairBridge::Rollback(HWOStairContext &ioCtx)
{
  HRESULT hr = S_OK;
  for (int i = ioCtx.created.Size(); i >= 1; i--)                  // reverse creation order
  {
    CATIUseEntity_var spEnt = ioCtx.created[i];
    CATBoolean can = FALSE;
    if (!!spEnt && SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, can)) && can)
      if (FAILED(DataCommonProtocolServices::Delete(spEnt))) hr = S_FALSE;   // children already gone: tolerated
  }
  ioCtx.created.RemoveAll();
  return hr;
}
