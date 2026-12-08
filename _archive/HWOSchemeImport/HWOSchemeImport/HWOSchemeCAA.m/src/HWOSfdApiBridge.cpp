// =====================================================================
// HWOSfdApiBridge.cpp  —  v04 (v03 + InitFromPart for SDD reuse)
//   v04: GetActiveSfdRoot split -> InitFromPart(ctx, part, requireSfd)  (SDD bridge reuses SRS / GSD helpers)
//   v03 changes (see HWOSfdImport_CAA_Verification_v01.md):
//     #3/#4  SetSupport/GetSupport 3-argument versions (1-arg deprecated R418)  [C] REF
//     #5     section helper: anchor + web + flange orientation                 [C] REF SectionMngt
//     new    LoadSrsPlanes / FindSrsPlaneByName / ConvertToSrs / GetPlanePositionMm
//     new    CreateStiffenerSurfSurf (+ profile limits)                         [C] UC-STF, UC-EDT
//
// Evidence tags :  [C] Confirmed  [D] Derived  [E] Estimate (verify at build/run)
// Doc refs (local CAA Encyclopedia, win_b64.doc\English + generated\refman):
//   UC-PNL  = CAASfdFuncDesign\CAASfdUcCreatePanel.htm
//   UC-STF  = CAASfdFuncDesign\CAASfdUcCreateStiffener.htm
//   UC-CRV  = CAASfdFuncDesign\CAASfdUcCreateStiffenerOnCrv.htm
//   UC-GEN  = CAASfdFuncDesign\CAASfdGeneralities.htm
//   UC-EDT  = CAASfdFuncDesign\CAASfdUcEditStiffener.htm
//   UC-SRS  = CAASrsSpaceReferenceSystem\CAASrsUcSpaceReferenceSystem.htm
//   UC-CNV  = CAASrsSpaceReferenceSystem\CAASrsUcCoordinateConverter.htm
//   UC-UIA  = CAAMmrMecMod\CAAMmrUcGetUIActiveObjectCmd.htm
//   REF-xxx = generated\refman\<Framework>\<interface>.htm
// =====================================================================
#include "HWOSfdApiBridge.h"

// ---- System / Math --------------------------------------------------
#include "CATMathPoint.h"                      // CATMathematics
#include "CATError.h"
#include "CATErrorMacros.h"                    // CATTry / CATCatch

// ---- Application frame (interactive) --------------------------------
#include "CATFrmEditor.h"                      // CATAfrFoundation
#include "CATPathElement.h"                    // CATVisItf

// ---- Object modeler / data protocol ---------------------------------
#include "CATIAlias.h"                         // ObjectModelerSystem
#include "CATIUseEntity.h"                     // DataCommonProtocolUse
#include "DataCommonProtocolServices.h"        // DataCommonProtocolUse

// ---- Mechanical modeler ---------------------------------------------
#include "CATIMmiUsePrtPart.h"                 // CATMecModLiveUseItf
#include "CATIMmiUseSetFactory.h"              // CATMecModUseItf
#include "CATIMmiUseGeometricalElement.h"      // CATMecModUseItf

// ---- GSD --------------------------------------------------------------
#include "CATIGSMUseProceduralView.h"          // CATGSMUseItf
#include "CATIGSMUsePlaneEquation.h"
#include "CATIGSMUsePointCoord.h"
#include "CATIGSMUseLinePtPt.h"

// ---- Knowledge --------------------------------------------------------
#include "CATICkeParm.h"                       // KnowledgeItf
#include "CATIParmPublisher.h"                 // KnowledgeItf

// ---- SFD (CATStrUseItf) -----------------------------------------------
#include "CATISfdUseFunctionFactory.h"
#include "CATISfdUsePanel.h"
#include "CATISfdUsePlatesMngt.h"
#include "CATIStrUsePanelSurf.h"
#include "CATIStrUsePanelLimitMngt.h"
#include "CATIStrUsePlateExtrusionMngt.h"
#include "CATIStrUseCategoryMngt.h"
#include "CATIStrUseMaterialMngt.h"
#include "CATIStrUseStiffenerMngt.h"
#include "CATIStrUseProfileType.h"
#include "CATIStrUseProfileCrv.h"
#include "CATIStrUseSectionMngt.h"
#include "CATSfdUseDiscipline.h"               // CATSfdDiscipline
#include "CATStrUseProfileCreationMode.h"      // catStrProfileCrv
#include "CATStrUseSectionOrientationMode.h"   // catStrNormalToPlate
#include "CATStrUsePlateOffsetMode.h"          // catStrPlateOffset ...
#include "CATStrUseWebAnchorPointOffsetMode.h" // catStrPlateFace

#include "CATIStrUsePlate.h"
#include "CATIStrUseProfileSurfSurf.h"
#include "CATIStrUseProfileLimitMngt.h"
#include "CATStrUseProfileExtremity.h"          // catStrProfileStart / End
#include "CATIRfgUsePart.h"                     // CATStrUseItf : GetPlaneSystems

// ---- Space Reference System (CATSrsUseItf) ------------------------------
// v02-R2026x: the SRS grid interfaces (CATSrsUseItf) are not in the installed refman and their link module is unknown
//   -> compiled only with /DHWO_WITH_SRS (and the SRS module added to LINK_WITH). Default: GSD reference planes only.
#ifdef HWO_WITH_SRS
#include "CATListOfDouble.h"
#include "CATISrsUseGridSet.h"
#include "CATISrsUseGridFace.h"
#include "CATISrsUseCoordinateConverter.h"
#include "CATSrsUseInstantiateService.h"
#endif
#include "CATIPLMNavOccurrence.h"               // CATPLMComponentInterfaces

#include <stdio.h>
#include <math.h>

// ---------------------------------------------------------------------
// local helpers
// ---------------------------------------------------------------------
static const char *HWO_REF_SET_NAME = "HWO_SFD_Import_Ref";

static CATUnicodeString MmString(double iMm)
{
  char buf[64];
  sprintf(buf, "%.6gmm", iMm);
  return CATUnicodeString(buf);
}

// Knowledge length parameter : value MUST be MKS (meters)  [C] REF-CATICkeParmFactory::CreateLength
static CATICkeParm_var NewLength(HWOSfdBridgeContext &ioCtx, const char *iName, double iMm)
{
  if (!ioCtx.spParmFactory) return NULL_var;
  CATUnicodeString name(iName);
  return ioCtx.spParmFactory->CreateLength(name, iMm / 1000.0);
}

static CATICkeParm_var NewReal(HWOSfdBridgeContext &ioCtx, const char *iName, double iVal)
{
  if (!ioCtx.spParmFactory) return NULL_var;
  CATUnicodeString name(iName);
  return ioCtx.spParmFactory->CreateReal(name, iVal);       // [C] CreateReal(CATUnicodeString&,double)
}

static void SetName(const CATBaseUnknown_var &iObj, const CATUnicodeString &iName)
{
  if (iName.GetLengthInChar() <= 0) return;
  CATIStrUseCategoryMngt_var spCat = iObj;                  // SFD objects: name via category mngt  [C] UC-STF
  if (!!spCat)
  {
    spCat->SetAutomaticName(FALSE);
    spCat->SetName(iName);
    return;
  }
  CATIAlias_var spAlias = iObj;                             // GSD features  [D] REF-CATIAlias::SetAlias
  if (!!spAlias) spAlias->SetAlias(iName);
}

static void Track(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iObj)
{
  if (ioCtx.transactionOpen && !!iObj) ioCtx.createdObjects.Append(iObj);
}

// Insert a GSD feature under the HWO reference geometrical set   [C] REF-CATIGSMUseProceduralView
static HRESULT InsertRef(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iFeat)
{
  CATIGSMUseProceduralView_var spPV = iFeat;
  if (!spPV) return E_FAIL;
  CATIMmiMechanicalFeature_var spFather = ioCtx.spRefGeomSet;
  CATIMmiMechanicalFeature_var spNone;
  return spPV->InsertInProceduralView(spFather, FALSE, spNone);
}

// =====================================================================
// #1 GetActiveSfdRoot
// =====================================================================
HRESULT HWOSfdApiBridge::GetActiveSfdRoot(HWOSfdBridgeContext &ioCtx, CATUnicodeString &oMsg)
{
  // UI-active object -> leaf father = MechanicalPart feature        [C] UC-UIA
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) { oMsg = "No current editor"; return E_FAIL; }

  CATPathElement activePath = pEditor->GetUIActiveObject();      // no AddRef  [C]
  activePath.InitToLeafElement();
  CATBaseUnknown_var spActive = activePath.NextFatherElement();
  if (!spActive) { oMsg = "No UI-active object"; return E_FAIL; }

  CATIMmiUsePrtPart_var spPrtPart = spActive;                     // [C] UC-UIA
  if (!spPrtPart) { oMsg = "UI-active object is not a 3D Part (activate the SFD 3D Part first)"; return E_FAIL; }

  ioCtx.spPart = spActive;                                        // [D]
  if (!ioCtx.spPart) { oMsg = "MechanicalPart not reachable"; return E_FAIL; }
  return InitFromPart(ioCtx, ioCtx.spPart, 1, oMsg);
}

// =====================================================================
// #1b InitFromPart (v04) : container, factories, HWO reference set for a given
//     MechanicalPart. Used by the SFD command (requireSfd=1) and by the SDD
//     bridge for the SRS part and the reference-geometry part (requireSfd=0).
// =====================================================================
HRESULT HWOSfdApiBridge::InitFromPart(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iPart,
                                      int iRequireSfd, CATUnicodeString &oMsg)
{
  ioCtx.spPart = iPart;
  if (!ioCtx.spPart) { oMsg = "MechanicalPart not reachable"; return E_FAIL; }

  if (FAILED(ioCtx.spPart->GetPrtContainer(ioCtx.spContainer)) || !ioCtx.spContainer)   // [C] REF-CATIMmiMechanicalFeature
  { oMsg = "Spec container not found"; return E_FAIL; }

  HRESULT hr = S_OK;
  if (iRequireSfd)
  {
    // SFD view of the part                                           [C] UC-STF: CATISfdUsePart_var = spMechanicalPart
    ioCtx.spSfdPart = ioCtx.spPart;
    if (!ioCtx.spSfdPart) { oMsg = "Part is not an SFD structure system"; return E_FAIL; }

    CATSfdDiscipline diag;
    CATUnicodeString otherDiscipline;
    hr = ioCtx.spSfdPart->IsSFDSystem(diag, otherDiscipline);                    // [C] REF-CATISfdUsePart
    if (FAILED(hr) || (diag != SfdDisciplineAlreadyStructure && diag != SfdSetDisciplineOK))  // [E] diag semantics on IsSFDSystem
    {
      oMsg = "V_Discipline is not Structure_System (";
      oMsg += otherDiscipline; oMsg += ")";
      return E_FAIL;
    }
  }

  // factories implemented by the spec container
  ioCtx.spGSMFactory  = ioCtx.spContainer;                        // [E] standard GSD pattern (QI on spec container)
  ioCtx.spParmFactory = ioCtx.spContainer;                        // [C] REF-CATICkeParmFactory ("fact = cont")
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory)
  { oMsg = "GSD / Knowledge factory not available on container"; return E_FAIL; }

  // reference geometrical set (created once per part)
  if (!ioCtx.spRefGeomSet)
  {
    CATIMmiUseSetFactory_var spSetFactory = ioCtx.spContainer;    // [C] "implemented by the specification container"
    if (!spSetFactory) { oMsg = "Set factory not available"; return E_FAIL; }
    CATUnicodeString setName(HWO_REF_SET_NAME);
    CATIMmiMechanicalFeature_var spDest = ioCtx.spPart;
    hr = spSetFactory->CreateGeometricalSet(setName, spDest, ioCtx.spRefGeomSet, -1);   // [C] REF-CATIMmiUseSetFactory
    if (FAILED(hr) || !ioCtx.spRefGeomSet) { oMsg = "Cannot create HWO reference geometrical set"; return E_FAIL; }
    // NOTE: a second run creates a 2nd set; lookup of an existing set by name is left to Builder (optional)
  }

  oMsg = "OK";
  return S_OK;
}

// =====================================================================
// #2 CreateRefPlane / CreateRefLine
// =====================================================================
HRESULT HWOSfdApiBridge::CreateRefPlane(HWOSfdBridgeContext &ioCtx,
                                        double iA, double iB, double iC, double iDmm,
                                        const CATUnicodeString &iName,
                                        CATIMmiMechanicalFeature_var &oPlane)
{
  oPlane = NULL_var;
  if (!ioCtx.spGSMFactory) return E_FAIL;

  // Plane equation  A x + B y + C z = D ; A,B,C reals, D length   [C] REF-CATIGSMUseFactory::CreatePlane(4 x CATICkeParm_var)
  CATICkeParm_var spA = NewReal  (ioCtx, "A", iA);
  CATICkeParm_var spB = NewReal  (ioCtx, "B", iB);
  CATICkeParm_var spC = NewReal  (ioCtx, "C", iC);
  CATICkeParm_var spD = NewLength(ioCtx, "D", iDmm);
  if (!spA || !spB || !spC || !spD) return E_FAIL;

  CATIGSMUsePlaneEquation_var spPlane = ioCtx.spGSMFactory->CreatePlane(spA, spB, spC, spD);
  if (!spPlane) return E_FAIL;                                    // factory returns NULL_var on failure [C]

  oPlane = spPlane;
  if (FAILED(InsertRef(ioCtx, oPlane))) return E_FAIL;            // factory never aggregates [C]
  SetName(oPlane, iName);
  Track(ioCtx, oPlane);
  return Update(ioCtx, oPlane);                                   // "Once aggregated the feature has to be updated" [C]
}

HRESULT HWOSfdApiBridge::CreateRefLine(HWOSfdBridgeContext &ioCtx,
                                       const double iP1mm[3], const double iP2mm[3],
                                       const CATUnicodeString &iName,
                                       CATIMmiMechanicalFeature_var &oLine)
{
  oLine = NULL_var;
  if (!ioCtx.spGSMFactory) return E_FAIL;

  // parametric points (lengths in m)                              [C] CreatePoint(CATICkeParm_var x3) -> CATIGSMUsePointCoord_var
  CATIGSMUsePointCoord_var spP1 = ioCtx.spGSMFactory->CreatePoint(
      NewLength(ioCtx, "X", iP1mm[0]), NewLength(ioCtx, "Y", iP1mm[1]), NewLength(ioCtx, "Z", iP1mm[2]));
  CATIGSMUsePointCoord_var spP2 = ioCtx.spGSMFactory->CreatePoint(
      NewLength(ioCtx, "X", iP2mm[0]), NewLength(ioCtx, "Y", iP2mm[1]), NewLength(ioCtx, "Z", iP2mm[2]));
  if (!spP1 || !spP2) return E_FAIL;

  CATIMmiMechanicalFeature_var spF1 = spP1, spF2 = spP2;
  if (FAILED(InsertRef(ioCtx, spF1)) || FAILED(InsertRef(ioCtx, spF2))) return E_FAIL;
  Track(ioCtx, spF1); Track(ioCtx, spF2);

  // line point-point                                              [C] CreateLine(pt, pt, support=NULL_var) -> CATIGSMUseLinePtPt_var
  CATIGSMUseLinePtPt_var spLine = ioCtx.spGSMFactory->CreateLine(spF1, spF2, NULL_var);
  if (!spLine) return E_FAIL;

  oLine = spLine;
  if (FAILED(InsertRef(ioCtx, oLine))) return E_FAIL;
  SetName(oLine, iName);
  Track(ioCtx, oLine);
  return Update(ioCtx, oLine);
}

// =====================================================================
// #3 FindPanelOnPlane
//   Panels of the SFD system [C] CATISfdUsePart::GetPanels
//   Support of panel        [C] CATIStrUsePanelSurf::GetSupport
//   Geometry test           [D] CATIMmiUseGeometricalElement::GetGeomCharacteristicPoints
//                               (bounding box; may be larger -> test only the fixed axis)
// =====================================================================
HRESULT HWOSfdApiBridge::FindPanelOnPlane(HWOSfdBridgeContext &ioCtx,
                                          int iAxis, double iValueMm, double iTolMm,
                                          CATIMmiMechanicalFeature_var &oPanel)
{
  oPanel = NULL_var;
  if (!ioCtx.spSfdPart || iAxis < 0 || iAxis > 2) return E_INVALIDARG;

  CATListValCATIMmiMechanicalFeature_var panels;
  if (FAILED(ioCtx.spSfdPart->GetPanels(panels))) return E_FAIL;

  for (int i = 1; i <= panels.Size(); i++)
  {
    CATIStrUsePanelSurf_var spSurf = panels[i];
    if (!spSurf) continue;
    CATBaseUnknown_var spSupport;                                 // v03: 3-arg GetSupport (1-arg deprecated R418) [C]
    CATIPLMNavOccurrence_var spCtxSup, spCtxPanel;
    if (FAILED(spSurf->GetSupport(spSupport, spCtxSup, spCtxPanel)) || !spSupport) continue;

    double lo[3], hi[3];
    if (FAILED(GetBoundingBoxMm(spSupport, lo, hi))) continue;

    // planar support normal to iAxis : thickness of bbox along iAxis ~ 0 and at iValue
    if (fabs(lo[iAxis] - iValueMm) <= iTolMm && fabs(hi[iAxis] - iValueMm) <= iTolMm)
    {
      oPanel = panels[i];
      return S_OK;
    }
  }
  return S_FALSE;   // not found -> Builder decides (createMissingSupport, README A3)
}

// =====================================================================
// #4 CreatePanel                                   [C] UC-PNL (all steps)
// =====================================================================
HRESULT HWOSfdApiBridge::CreatePanel(HWOSfdBridgeContext &ioCtx,
                                     const CATIMmiMechanicalFeature_var &iSupport,
                                     const CATListValCATIMmiMechanicalFeature_var &iLimits,
                                     const HWOSfdPanelSpec &iSpec,
                                     CATIMmiMechanicalFeature_var &oPanel)
{
  oPanel = NULL_var;
  CATISfdUseFunctionFactory_var spSfdFactory = ioCtx.spContainer;           // [C]
  if (!spSfdFactory || !iSupport) return E_FAIL;

  CATIMmiMechanicalFeature_var spDest = ioCtx.spPart;
  CATISfdUsePanel_var spPanel;
  if (FAILED(spSfdFactory->CreatePanel(spDest, spPanel, FALSE)) || !spPanel) return E_FAIL;   // FALSE = split mode (basic)
  oPanel = spPanel;
  Track(ioCtx, oPanel);

  CATIStrUseCategoryMngt_var       spCat   = spPanel;
  CATIStrUsePanelSurf_var          spSurf  = spPanel;
  CATIStrUsePlateExtrusionMngt_var spExtr  = spPanel;
  CATIStrUsePanelLimitMngt_var     spLim   = spPanel;
  CATIStrUseMaterialMngt_var       spMat   = spPanel;
  if (!spCat || !spSurf || !spExtr || !spLim || !spMat) return E_FAIL;

  CATUnicodeString category = iSpec.category;
  if (FAILED(spCat->SetCategory(category, FALSE))) return E_FAIL;          // "SldPanel" default [C]; resets alias -> name set after
  SetName(spPanel, iSpec.name);

  CATBaseUnknown_var spSup = iSupport;                            // v03: 3-arg SetSupport (1-arg deprecated R418) [C]
  CATIPLMNavOccurrence_var spNoOccSup, spNoOccPanel;
  if (FAILED(spSurf->SetSupport(spSup, spNoOccSup, spNoOccPanel))) return E_FAIL;

  // thickness / offset / throw                                        [C]
  CATICkeParm_var spThk, spOff;
  if (FAILED(spExtr->GetThickness(spThk)) || !spThk) return E_FAIL;
  if (FAILED(spExtr->GetOffset(spOff)) || !spOff)   return E_FAIL;
  if (FAILED(spExtr->SetOffsetMode(catStrPlateOffset))) return E_FAIL;
  spOff->ValuateReal(MmString(0.0));                                       // molded face on support
  CATStrOrientation thr = iSpec.throwOrientation;
  CATBaseUnknown_var spNoCtx;
  if (thr != StrUnknownOrientation) spExtr->SetThrowOrientation(thr, spNoCtx);         // v02-R2026x: Unknown fails (OCX run 2026-12-08)
  spThk->ValuateReal(MmString(iSpec.thicknessMm));

  // limits : after each SetLimitingObject, orientation MUST be set    [C] UC-PNL
  for (int i = 1; i <= iLimits.Size(); i++)
  {
    CATBaseUnknown_var spLimitObj = iLimits[i];
    CATIPLMNavOccurrence_var spNoOcc;
    CATUnicodeString noName;
    if (FAILED(spLim->SetLimitingObject(spLimitObj, spNoOcc, spNoOcc, noName))) return E_FAIL;
    if (FAILED(spLim->SetOrientation(StrUnknownOrientation, -1))) return E_FAIL;
    // molded conventions may give the wrong side -> Builder checks result and calls InvertLimit(-1) [C] note
  }

  if (iSpec.material.GetLengthInChar() > 0)
    if (FAILED(spMat->SetMaterial(iSpec.material))) return E_FAIL;

  return S_OK;   // plates are generated by CreatePlateOnPlane (#6)
}

// =====================================================================
// common stiffener settings : category/name, section, anchor, web + flange orientation,
// angle mode, material                                  [C] UC-STF / UC-CRV, REF SectionMngt
// =====================================================================
// v02.3: last step of the stiffener sequence (the result window shows it; v02.2 run: every stiffener E_FAIL, step unknown)
static CATUnicodeString g_stfStep;
static CATUnicodeString g_stfWarn;
const CATUnicodeString &HWOSfdApiBridge::LastStiffenerStep() { return g_stfStep; }
const CATUnicodeString &HWOSfdApiBridge::LastStiffenerWarning() { return g_stfWarn; }
#define HWO_STF(t) g_stfStep = CATUnicodeString(t)

static HRESULT ApplyStiffenerSpec(const CATBaseUnknown_var &iStf, const HWOSfdStiffenerSpec &iSpec)
{
  CATIStrUseCategoryMngt_var spCat = iStf;
  if (!!spCat && iSpec.category.GetLengthInChar() > 0)
  {
    CATUnicodeString cat = iSpec.category;
    spCat->SetCategory(cat, FALSE);                                // resets alias -> SetName after [C]
  }
  SetName(iStf, iSpec.name);

  HWO_STF("QI CATIStrUseSectionMngt");
  CATIStrUseSectionMngt_var spSec = iStf;
  if (!spSec) return E_FAIL;
  CATUnicodeString sec = iSpec.sectionName;                       // DB query of the section document [C]
  g_stfStep = "SetSectionName("; g_stfStep += sec; g_stfStep += ") - section not in the Structure catalog?";
  if (FAILED(spSec->SetSectionName(sec))) return E_FAIL;
  CATUnicodeString anchor = iSpec.anchorPoint.GetLengthInChar() ? iSpec.anchorPoint : CATUnicodeString("catStrWebCenter");
  g_stfStep = "SetAnchorPoint("; g_stfStep += anchor; g_stfStep += ")";
  if (FAILED(spSec->SetAnchorPoint(anchor))) { g_stfWarn = g_stfStep; g_stfWarn += " failed"; }   // v02.3: non-blocking
  CATBaseUnknown_var spNoCtx;
  CATStrOrientation web = iSpec.webOrientation;                   // StrGlobalOrientation_* [C enum]
  CATStrOrientation flg = iSpec.flangeOrientation;                // L/T/HP flange side; FB -> Unknown
  // v02.3: Unknown orientations are not sent (OCX run 2026-12-08: SetThrowOrientation(Unknown) fails), failures = warnings
  HWO_STF("SetWebOrientation");
  if (web != StrUnknownOrientation && FAILED(spSec->SetWebOrientation(web, spNoCtx))) g_stfWarn = "SetWebOrientation failed";
  HWO_STF("SetFlangeOrientation");
  if (flg != StrUnknownOrientation && FAILED(spSec->SetFlangeOrientation(flg, spNoCtx))) g_stfWarn = "SetFlangeOrientation failed";
  HWO_STF("SetAngleMode(NormalToPlate)");
  if (FAILED(spSec->SetAngleMode(catStrNormalToPlate))) g_stfWarn = "SetAngleMode failed";
  CATStrWebAnchorPointOffsetMode offMode = catStrPlateFace;       // anchor offset measured from the plate face [C] UC-STF
  spSec->SetWebAnchorPointOffsetMode(offMode);

  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATIStrUseMaterialMngt_var spMat = iStf;
    HWO_STF("SetMaterial");
    if (!spMat || FAILED(spMat->SetMaterial(iSpec.material))) g_stfWarn = "material not set";   // v02.3: non-blocking
  }
  return S_OK;
}

// =====================================================================
// #5a CreateStiffenerOnCurve                         [C] UC-CRV
// =====================================================================
HRESULT HWOSfdApiBridge::CreateStiffenerOnCurve(HWOSfdBridgeContext &ioCtx,
                                                const CATIMmiMechanicalFeature_var &iPanel,
                                                const CATIMmiMechanicalFeature_var &iTrace,
                                                const HWOSfdStiffenerSpec &iSpec,
                                                CATBaseUnknown_var &oStiffener)
{
  oStiffener = NULL_var; g_stfWarn = "";
  HWO_STF("QI CATIStrUseStiffenerMngt(panel)");
  CATIStrUseStiffenerMngt_var spStfMngt = iPanel;
  if (!spStfMngt || !iTrace) return E_FAIL;
  HWO_STF("AddStiffener");
  if (FAILED(spStfMngt->AddStiffener(oStiffener)) || !oStiffener) return E_FAIL;   // under panel StiffenerSet
  Track(ioCtx, oStiffener);

  CATIStrUseProfileType_var spType = oStiffener;
  HWO_STF("SetType(catStrProfileCrv)");
  if (!spType || FAILED(spType->SetType(catStrProfileCrv))) return E_FAIL;

  CATIStrUsePlate_var spPanelPlate = iPanel;                      // DMS mandatory as reference [C]
  CATIMmiMechanicalFeature_var spDMS;
  HWO_STF("GetDelimitedSupport(panel)");
  if (!spPanelPlate || FAILED(spPanelPlate->GetDelimitedSupport(spDMS)) || !spDMS) return E_FAIL;

  CATIStrUseProfileCrv_var spCrv = oStiffener;
  if (!spCrv) return E_FAIL;
  HWO_STF("ProfileCrv SetReference(DMS)");
  if (FAILED(spCrv->SetReference(spDMS))) return E_FAIL;
  CATIMmiMechanicalFeature_var spTrace = iTrace;
  HWO_STF("ProfileCrv SetCurve(trace)");
  if (FAILED(spCrv->SetCurve(spTrace))) return E_FAIL;

  return ApplyStiffenerSpec(oStiffener, iSpec);   // length = trace extremities (no explicit limits)
}

// =====================================================================
// #5b CreateStiffenerSurfSurf                        [C] UC-STF (create) + UC-EDT (limits)
//   first surface  = panel DMS (mandatory for SFD stiffeners)
//   second surface = SRS plane (LONG.n ...), offset = moulded web face - SRS plane
//   start/end limit = panel limit planes or SRS CROSS planes (optional)
// =====================================================================
HRESULT HWOSfdApiBridge::CreateStiffenerSurfSurf(HWOSfdBridgeContext &ioCtx,
                                                 const CATIMmiMechanicalFeature_var &iPanel,
                                                 const CATIMmiMechanicalFeature_var &iSecondSurface,
                                                 double iSecondOffsetMm,
                                                 const CATIMmiMechanicalFeature_var &iStartLimit,
                                                 const CATIMmiMechanicalFeature_var &iEndLimit,
                                                 const HWOSfdStiffenerSpec &iSpec,
                                                 CATBaseUnknown_var &oStiffener)
{
  oStiffener = NULL_var;
  CATIStrUseStiffenerMngt_var spStfMngt = iPanel;
  if (!spStfMngt || !iSecondSurface) return E_FAIL;
  if (FAILED(spStfMngt->AddStiffener(oStiffener)) || !oStiffener) return E_FAIL;   // [C]
  Track(ioCtx, oStiffener);

  CATIStrUseProfileType_var spType = oStiffener;
  if (!spType || FAILED(spType->SetType(catStrProfileSurfSurf))) return E_FAIL;    // [C]

  CATIStrUsePlate_var spPanelPlate = iPanel;
  CATIMmiMechanicalFeature_var spDMS;
  if (!spPanelPlate || FAILED(spPanelPlate->GetDelimitedSupport(spDMS)) || !spDMS) return E_FAIL;

  CATIStrUseProfileSurfSurf_var spSS = oStiffener;
  if (!spSS) return E_FAIL;
  CATBaseUnknown_var spFirst = spDMS, spSecond = iSecondSurface;
  CATIPLMNavOccurrence_var spNoOcc1, spNoOcc2;
  if (FAILED(spSS->SetFirstSurface(spFirst, spNoOcc1, spNoOcc2))) return E_FAIL;   // [C] 3-arg (SFD & SDD)
  if (FAILED(spSS->SetSecondSurface(spSecond, spNoOcc1, spNoOcc2))) return E_FAIL; // [C]
  if (fabs(iSecondOffsetMm) > 1e-6)
  {
    CATICkeParm_var spOff;                                        // [C] GetSecondOffset ; [E] sign convention
    if (SUCCEEDED(spSS->GetSecondOffset(spOff)) && !!spOff) spOff->ValuateReal(MmString(iSecondOffsetMm));
  }

  // explicit limits                                                [C] UC-EDT
  CATIStrUseProfileLimitMngt_var spLim = oStiffener;
  if (!!spLim)
  {
    if (!!iStartLimit && FAILED(spLim->SetLimitingObject(catStrProfileStart, iStartLimit))) return E_FAIL;
    if (!!iEndLimit   && FAILED(spLim->SetLimitingObject(catStrProfileEnd,   iEndLimit)))   return E_FAIL;
  }
  return ApplyStiffenerSpec(oStiffener, iSpec);
}

// =====================================================================
// SRS : planes of the Space Reference System seen from the SFD part
//   CATIRfgUsePart::GetPlaneSystems [C REF] -> CATISrsUseGridSet::GetGroupFaces /
//   GetFacesOfGroup / GetNamingPrefix [C REF] -> CATISrsUseGridFace::GetShortName [C REF]
//   Full name = alias of the face, else prefix + "." + short name   [D]
//   (the CAA sample helper CAASfdNavigationServices::GetReferencePlaneFromAlias does the
//    same lookup; use it instead when the CAADoc sample sources are available)
// =====================================================================
static void AddSrsFace(HWOSfdBridgeContext &ioCtx, const CATUnicodeString &iPrefix, const CATIMmiMechanicalFeature_var &iFace)
{
  if (!iFace) return;
  CATUnicodeString full;
  CATIAlias_var spAlias = iFace;
  if (!!spAlias) full = spAlias->GetAlias();
  CATUnicodeString shortName;
#ifdef HWO_WITH_SRS
  CATISrsUseGridFace_var spGF = iFace;
  if (!!spGF) spGF->GetShortName(shortName);
#endif
  if (full.GetLengthInChar() == 0 || full.SearchSubString(".") < 0)
  {
    full = iPrefix; full += "."; full += shortName;
  }
  ioCtx.srsNames.Append(full);
  ioCtx.srsPlanes.Append(iFace);
  if (shortName.GetLengthInChar() > 0 && shortName != full)        // also index the short name
  {
    ioCtx.srsNames.Append(shortName);
    ioCtx.srsPlanes.Append(iFace);
  }
}

HRESULT HWOSfdApiBridge::LoadSrsPlanes(HWOSfdBridgeContext &ioCtx)
{
  if (ioCtx.srsLoaded) return S_OK;
  ioCtx.srsLoaded = 1;
  CATIRfgUsePart_var spRfg = ioCtx.spPart;                        // [E] implemented by the SFD part referencing the SRS
  if (!spRfg) return S_FALSE;
#ifdef HWO_WITH_SRS
  CATListValCATIMmiMechanicalFeature_var systems;
  if (FAILED(spRfg->GetPlaneSystems(systems))) return S_FALSE;
  for (int i = 1; i <= systems.Size(); i++)
  {
    CATISrsUseGridSet_var spGS = systems[i];
    if (!spGS) continue;
    CATUnicodeString prefix;
    spGS->GetNamingPrefix(prefix);                                // e.g. LONG
    CATListValCATIMmiMechanicalFeature_var after, before, faces;
    CATListOfDouble offA, offB;
    if (FAILED(spGS->GetGroupFaces(after, before, offA, offB))) continue;   // origin face excluded [C]
    for (int k = 1; k <= after.Size() + before.Size(); k++)
    {
      CATIMmiMechanicalFeature_var spLast = k <= after.Size() ? after[k] : before[k - after.Size()];
      faces.RemoveAll();
      if (SUCCEEDED(spGS->GetFacesOfGroup(spLast, faces)))
        for (int f = 1; f <= faces.Size(); f++) AddSrsFace(ioCtx, prefix, faces[f]);
      AddSrsFace(ioCtx, prefix, spLast);
    }
  }
#endif
  // origin planes (centre line / midship) are reachable through CATIRfgUsePart [C]
  CATIMmiMechanicalFeature_var spCL, spMS;
  if (SUCCEEDED(spRfg->GetCentreLinePlane(spCL)) && !!spCL) AddSrsFace(ioCtx, "LONG", spCL);   // [E] name LONG.0
  if (SUCCEEDED(spRfg->GetMidShipPlane(spMS)) && !!spMS) AddSrsFace(ioCtx, "CROSS", spMS);
  return ioCtx.srsNames.Size() ? S_OK : S_FALSE;
}

HRESULT HWOSfdApiBridge::FindSrsPlaneByName(HWOSfdBridgeContext &ioCtx, const CATUnicodeString &iName,
                                            CATIMmiMechanicalFeature_var &oPlane)
{
  oPlane = NULL_var;
  LoadSrsPlanes(ioCtx);
  for (int i = 1; i <= ioCtx.srsNames.Size(); i++)
    if (ioCtx.srsNames[i] == iName) { oPlane = ioCtx.srsPlanes[i]; return S_OK; }
  return S_FALSE;
}

// absolute point -> "CROSS..., LONG..., DECK..." (plane name + distance)      [C] REF / UC-CNV
// UC-CNV prerequisites: unit setting and resource table attached to the collab space.
HRESULT HWOSfdApiBridge::ConvertToSrs(HWOSfdBridgeContext &ioCtx, const double iPointMm[3], int iAxis,
                                      CATUnicodeString &oPlaneName, double &oDistanceMm)
{
  (void)ioCtx;
  if (iAxis < 0 || iAxis > 2) return E_INVALIDARG;
#ifndef HWO_WITH_SRS
  (void)iPointMm; oPlaneName = ""; oDistanceMm = 0.0;
  return E_NOTIMPL;                                               // v02-R2026x: no SRS -> caller keeps absolute positions
#else
  CATISrsUseCoordinateConverter *pConv = NULL;
  if (FAILED(CATSrsUseInstantiateService::CreateSrsCoordinateConverter(pConv)) || !pConv) return E_FAIL;
  CATMathPoint pt(iPointMm[0], iPointMm[1], iPointMm[2]);
  CATListValCATUnicodeString srs;
  HRESULT hr = pConv->ConvertAbsoluteCoordToSrsCoord(pt, srs);    // order CROSS, LONG, DECK [C]
  pConv->Release(); pConv = NULL;
  if (FAILED(hr) || srs.Size() < 3) return E_FAIL;
  // text format "<plane> <signed distance><unit>" : [E] parsed tolerantly
  CATUnicodeString txt = srs[iAxis + 1];
  int sep = txt.SearchSubString(" ");
  oPlaneName = sep > 0 ? txt.SubString(0, sep) : txt;
  oDistanceMm = 0.0;
  if (sep > 0)
  {
    CATUnicodeString rest = txt.SubString(sep + 1, txt.GetLengthInChar() - sep - 1);
    double v = 0.0;
    if (sscanf(rest.ConvertToChar(), "%lf", &v) == 1)
      oDistanceMm = (rest.SearchSubString("mm") >= 0) ? v : v * 1000.0;   // [E] unit of the string
  }
  return S_OK;
#endif
}

HRESULT HWOSfdApiBridge::GetPlanePositionMm(const CATBaseUnknown_var &iPlane, int iAxis, double &oPosMm)
{
  double lo[3], hi[3];
  if (iAxis < 0 || iAxis > 2 || FAILED(GetBoundingBoxMm(iPlane, lo, hi))) return E_FAIL;
  oPosMm = 0.5 * (lo[iAxis] + hi[iAxis]);                         // planar face normal to iAxis [D]
  return S_OK;
}

// =====================================================================
// #6 CreatePlateOnPlane : generate panel plates     [C] UC-PNL "Generate the Plate"
// =====================================================================
HRESULT HWOSfdApiBridge::CreatePlateOnPlane(HWOSfdBridgeContext &ioCtx,
                                            const CATIMmiMechanicalFeature_var &iPanel,
                                            const CATListValCATIMmiMechanicalFeature_var &iCuttingElements)
{
  CATISfdUsePlatesMngt_var spPlates = iPanel;
  if (!spPlates) return E_FAIL;

  CATListValCATIMmiMechanicalFeature_var cuts = iCuttingElements;
  if (FAILED(spPlates->SetCuttingElements(cuts))) return E_FAIL;

  HRESULT hr = E_FAIL;
  CATTry { hr = spPlates->Run(); }                                // recommended inside CATTry [C]
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  if (FAILED(hr)) return hr;

  CATListValCATIMmiMechanicalFeature_var plates;
  if (SUCCEEDED(spPlates->GetPlates(plates)))
    for (int i = 1; i <= plates.Size(); i++) Track(ioCtx, plates[i]);
  return S_OK;
}

// =====================================================================
// #7 SetTraceAttributes
//   Knowledge string parameters aggregated on the object      [D]
//   CATICkeParmFactory::CreateString [C] + CATIParmPublisher::AppendElement [C]
//   Whether SFD stiffener/panel implements CATIParmPublisher is NOT documented -> [E]
//   Fallback: aggregate under the part (name prefixed by object name).
//   Alternative for PLM-level attributes: Specialization/Extension attributes
//   via PLM attribute services (out of scope of this bridge).
// =====================================================================
HRESULT HWOSfdApiBridge::SetTraceAttributes(HWOSfdBridgeContext &ioCtx,
                                            const CATBaseUnknown_var &iObject,
                                            const CATListOfCATUnicodeString &iNames,
                                            const CATListOfCATUnicodeString &iValues)
{
  if (!ioCtx.spParmFactory || !iObject || iNames.Size() != iValues.Size()) return E_INVALIDARG;

  CATIParmPublisher_var spPub = iObject;
  CATUnicodeString prefix;
  if (!spPub || !spPub->AllowUserAppend())                        // [E] fallback path
  {
    spPub = ioCtx.spPart;
    CATIAlias_var spAlias = iObject;
    if (!!spAlias) { prefix = spAlias->GetAlias(); prefix += "\\"; }
  }
  if (!spPub) return E_FAIL;

  for (int i = 1; i <= iNames.Size(); i++)
  {
    CATUnicodeString name = prefix; name += iNames[i];
    CATUnicodeString val  = iValues[i];
    CATICkeParm_var spP = ioCtx.spParmFactory->CreateString(name, val);
    if (!spP) return E_FAIL;
    CATBaseUnknown_var spElt = spP;
    spPub->AppendElement(spElt);                                  // persistent parameter must be aggregated [C]
    Track(ioCtx, spElt);
  }
  return S_OK;
}

// =====================================================================
// #8 Transaction / Update
//   Interactive command: model changes made in CATStateCommand are
//   recorded by the session undo automatically (whole command = 1 undo step) [E]
//   Public CAA has no explicit begin/commit/rollback API in this doc set
//   -> EndTransaction(commit=0) performs a manual rollback with
//      DataCommonProtocolServices::Delete (reverse creation order)   [C] signature
// =====================================================================
HRESULT HWOSfdApiBridge::BeginTransaction(HWOSfdBridgeContext &ioCtx)
{
  ioCtx.createdObjects.RemoveAll();
  ioCtx.transactionOpen = 1;
  return S_OK;
}

HRESULT HWOSfdApiBridge::EndTransaction(HWOSfdBridgeContext &ioCtx, int iCommit)
{
  HRESULT hr = S_OK;
  if (!iCommit)
  {
    for (int i = ioCtx.createdObjects.Size(); i >= 1; i--)
    {
      CATIUseEntity_var spEnt = ioCtx.createdObjects[i];
      if (!spEnt) continue;
      CATBoolean canDel = FALSE;
      if (SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, canDel)) && canDel)
        if (FAILED(DataCommonProtocolServices::Delete(spEnt))) hr = S_FALSE;
      // note: deleting a parent (panel) may already delete children -> failures tolerated
    }
  }
  ioCtx.createdObjects.RemoveAll();
  ioCtx.transactionOpen = 0;
  return hr;
}

HRESULT HWOSfdApiBridge::DeleteObject(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iObject)
{
  if (!iObject) return S_FALSE;
  CATIUseEntity_var spEnt = iObject;
  if (!spEnt) return E_FAIL;
  CATBoolean canDel = FALSE;
  HRESULT hr = E_FAIL;
  if (SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, canDel)) && canDel) hr = DataCommonProtocolServices::Delete(spEnt);
  CATListValCATBaseUnknown_var keep;                                         // forget it (no second delete at rollback)
  for (int i = 1; i <= ioCtx.createdObjects.Size(); i++)
    if (ioCtx.createdObjects[i] != iObject) keep.Append(ioCtx.createdObjects[i]);
  ioCtx.createdObjects = keep;
  return hr;
}

HRESULT HWOSfdApiBridge::Update(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iObject)
{
  CATBaseUnknown_var spTarget = !!iObject ? iObject : CATBaseUnknown_var(ioCtx.spPart);
  CATIUseEntity_var spEnt = spTarget;
  if (!spEnt) return E_FAIL;
  HRESULT hr = E_FAIL;
  CATTry { hr = DataCommonProtocolServices::Update(spEnt); }      // [C] signature; [E] stiffener-level update sufficiency
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  return hr;
}

// =====================================================================
// verification helper (README §6)
// =====================================================================
HRESULT HWOSfdApiBridge::GetBoundingBoxMm(const CATBaseUnknown_var &iObject,
                                          double oLow[3], double oHigh[3])
{
  CATIMmiUseGeometricalElement_var spGeom = iObject;              // [C] interface; [E] implemented by SFD objects
  if (!spGeom) return E_FAIL;
  CATMathPoint g, lo, hi;
  if (FAILED(spGeom->GetGeomCharacteristicPoints(g, lo, hi))) return E_FAIL;
  lo.GetCoord(oLow);                                              // [E] model unit = mm
  hi.GetCoord(oHigh);
  return S_OK;
}
