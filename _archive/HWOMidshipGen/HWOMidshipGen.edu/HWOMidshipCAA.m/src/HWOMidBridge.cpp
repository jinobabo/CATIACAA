// =====================================================================
// HWOMidBridge.cpp  -  v01   (evidence tags: see HWOMidBridge.h)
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
#include "CATIPLMNavOccurrence.h"              // CATPLMComponentInterfaces
#include <cstdio>
#include <cmath>

static CATUnicodeString Mm(double v) { char b[64]; std::sprintf(b, "%.6gmm", v); return CATUnicodeString(b); }
static void Track(HWOMidContext &c, const CATBaseUnknown_var &o) { if (!!o) c.created.Append(o); }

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
HRESULT HWOMidBridge::CreateCylinder(HWOMidContext &ioCtx, const double c[3], const double ax[3], double r,
                                     double len1, double len2, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oCyl)
{
  oCyl = NULL_var;
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory) return E_FAIL;
  CATUnicodeString nx("X"), ny("Y"), nz("Z");
  CATIGSMUsePointCoord_var spC = ioCtx.spGSMFactory->CreatePoint(      // [C] CreatePoint(3 x CATICkeParm_var), lengths in metres
      ioCtx.spParmFactory->CreateLength(nx, c[0] / 1000.0), ioCtx.spParmFactory->CreateLength(ny, c[1] / 1000.0),
      ioCtx.spParmFactory->CreateLength(nz, c[2] / 1000.0));
  CATIMmiMechanicalFeature_var spCF = spC;
  if (!spCF || FAILED(InsertInSet(ioCtx, spCF))) return E_FAIL;
  CATUnicodeString cName = iName; cName += CATUnicodeString("_Centre");
  SetName(spCF, cName);
  Track(ioCtx, spCF);
  UpdateObj(spCF);
  CATUnicodeString dx("DX"), dy("DY"), dz("DZ");
  CATIGSMUseDirection_var spDir = ioCtx.spGSMFactory->CreateDirection(  // [C] CreateDirection(X, Y, Z literals) ; [E] Real parameters
      ioCtx.spParmFactory->CreateReal(dx, ax[0]), ioCtx.spParmFactory->CreateReal(dy, ax[1]), ioCtx.spParmFactory->CreateReal(dz, ax[2]));
  if (!spDir) return E_FAIL;
  CATUnicodeString nr("Radius"), n1("Length1"), n2("Length2");
  CATIGSMUseCylinder_var spCyl = ioCtx.spGSMFactory->CreateCylinder(   // [C] REF (iCenter, iDir, iRadius, iLength1, iLength2, iOrientation)
      spCF, spDir, ioCtx.spParmFactory->CreateLength(nr, r / 1000.0),
      ioCtx.spParmFactory->CreateLength(n1, len1 / 1000.0), ioCtx.spParmFactory->CreateLength(n2, len2 / 1000.0), TRUE);
  if (!spCyl) return E_FAIL;
  oCyl = spCyl;
  if (FAILED(InsertInSet(ioCtx, oCyl))) return E_FAIL;
  SetName(oCyl, iName);
  Track(ioCtx, oCyl);
  return UpdateObj(oCyl);
}

// closed polyline through parametric points (lengths in metres -> no unit ambiguity)   [C] CreatePolyline / InsertElement / SetClosure
HRESULT HWOMidBridge::CreateClosedPolyline(HWOMidContext &ioCtx, const std::vector<double> &xyz, const CATUnicodeString &iName,
                                           CATIMmiMechanicalFeature_var &oPolyline)
{
  oPolyline = NULL_var;
  if (!ioCtx.spGSMFactory || !ioCtx.spParmFactory || xyz.size() < 9) return E_INVALIDARG;
  CATIGSMUsePolyline_var spPoly = ioCtx.spGSMFactory->CreatePolyline();   // [C] empty polyline
  if (!spPoly) return E_FAIL;
  CATUnicodeString nx("X"), ny("Y"), nz("Z");
  for (size_t k = 0; k + 2 < xyz.size(); k += 3)
  {
    CATIMmiMechanicalFeature_var spF;
    if (ioCtx.explicitPoints)                                               // lighter : no knowledge parameters
    {                                                                       // [C] CreatePoint(double*) ; [E] model unit (HWOSchemeImport E8)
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
  if (FAILED(spPoly->SetClosure(TRUE))) return E_FAIL;                       // [C]
  oPolyline = spPoly;
  if (FAILED(InsertInSet(ioCtx, oPolyline))) return E_FAIL;
  SetName(oPolyline, iName);
  Track(ioCtx, oPolyline);
  return UpdateObj(oPolyline);
}

// =====================================================================
// Panel : UC-PNL sequence (HWOSchApiBridge::CreatePanelPoly + HWOStairBridge::CreatePanel)
// =====================================================================
HRESULT HWOMidBridge::CreatePanel(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                                  const CATListValCATIMmiMechanicalFeature_var &iLimits, const std::vector<int> &iSides,
                                  const HWOMidPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel)
{
  oPanel = NULL_var;
  CATISfdUseFunctionFactory_var spFac = ioCtx.spContainer;            // [C] UC-PNL
  if (!spFac || !iSupport) return E_FAIL;
  CATIMmiMechanicalFeature_var spDest = ioCtx.spPart;
  CATISfdUsePanel_var spPanel;
  if (FAILED(spFac->CreatePanel(spDest, spPanel, iSpec.concave ? TRUE : FALSE)) || !spPanel) return E_FAIL;   // [C]
  oPanel = spPanel; Track(ioCtx, oPanel);

  CATIStrUseCategoryMngt_var spCat = spPanel; CATIStrUsePanelSurf_var spSurf = spPanel;
  CATIStrUsePlateExtrusionMngt_var spExtr = spPanel; CATIStrUsePanelLimitMngt_var spLim = spPanel; CATIStrUseMaterialMngt_var spMat = spPanel;
  if (!spCat || !spSurf || !spExtr || !spLim || !spMat) return E_FAIL;
  CATUnicodeString cat = iSpec.category.GetLengthInChar() ? iSpec.category : CATUnicodeString("SldPanel");
  if (FAILED(spCat->SetCategory(cat, FALSE))) return E_FAIL;          // resets the alias -> name after  [C]
  SetName(spPanel, iSpec.name);

  CATBaseUnknown_var spSup = iSupport; CATIPLMNavOccurrence_var noOcc1, noOcc2;
  if (FAILED(spSurf->SetSupport(spSup, noOcc1, noOcc2))) return E_FAIL;    // 3-arg (1-arg deprecated R418) [C]

  CATICkeParm_var spThk, spOff;
  if (FAILED(spExtr->GetThickness(spThk)) || !spThk || FAILED(spExtr->GetOffset(spOff)) || !spOff) return E_FAIL;
  CATStrPlateOffsetMode mode = iSpec.centred ? catStrPlateCenter : catStrPlateOffset;   // [C] enum CATStrPlateOffsetMode
  if (FAILED(spExtr->SetOffsetMode(mode))) return E_FAIL;
  if (!iSpec.centred) spOff->ValuateReal(Mm(0.0));                     // moulded face on the support
  CATStrOrientation thr = iSpec.throwOrientation; CATBaseUnknown_var noCtx;
  if (FAILED(spExtr->SetThrowOrientation(thr, noCtx))) return E_FAIL; // [E] Same/Invert = relative to the support normal
  spThk->ValuateReal(Mm(iSpec.thicknessMm));                           // [E] editable when the material standard allows it

  for (int i = 1; i <= iLimits.Size(); i++)                            // after each limit : SetOrientation  [C] UC-PNL
  {
    CATBaseUnknown_var spL = iLimits[i]; CATIPLMNavOccurrence_var no; CATUnicodeString noKey;
    if (FAILED(spLim->SetLimitingObject(spL, no, no, noKey))) return E_FAIL;   // plane or closed curve [C] "limit can be curve / surface"
    CATStrOrientation o = StrUnknownOrientation;                        // closed curve : Unknown keeps the inside [E]
    if ((int)iSides.size() >= i && iSides[i - 1] != 0) o = iSides[i - 1] > 0 ? StrSameOrientation : StrInvertOrientation;   // [E] Same = keep + normal side
    if (FAILED(spLim->SetOrientation(o, -1))) return E_FAIL;
  }
  if (iSpec.material.GetLengthInChar() > 0) { CATUnicodeString m = iSpec.material; if (FAILED(spMat->SetMaterial(m))) return E_FAIL; }

  CATISfdUsePlatesMngt_var spPlates = spPanel;                         // plate generation  [C] UC-PNL
  if (!spPlates) return E_FAIL;
  CATListValCATIMmiMechanicalFeature_var noCuts;
  spPlates->SetCuttingElements(noCuts);
  HRESULT hr = E_FAIL;
  CATTry { hr = spPlates->Run(); }
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  if (FAILED(hr)) return hr;
  return UpdateObj(oPanel);
}

// =====================================================================
// Stiffener SurfSurf : UC-STF / UC-EDT sequence (HWOSfdApiBridge v05.1 CreateStiffenerSurfSurf + ApplyStiffenerSpec)
// =====================================================================
HRESULT HWOMidBridge::CreateStiffenerSurfSurf(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                              const CATIMmiMechanicalFeature_var &iSecond, const CATIMmiMechanicalFeature_var &iStart,
                                              const CATIMmiMechanicalFeature_var &iEnd, const HWOMidStiffSpec &iSpec, CATBaseUnknown_var &oStf)
{
  oStf = NULL_var;
  CATIStrUseStiffenerMngt_var spMgt = iPanel;
  if (!spMgt || !iSecond) return E_FAIL;
  if (FAILED(spMgt->AddStiffener(oStf)) || !oStf) return E_FAIL;      // [C]
  Track(ioCtx, oStf);
  CATIStrUseProfileType_var spType = oStf;
  if (!spType || FAILED(spType->SetType(catStrProfileSurfSurf))) return E_FAIL;   // [C]
  CATIStrUsePlate_var spPanelPlate = iPanel;                           // DMS mandatory as first surface [C]
  CATIMmiMechanicalFeature_var spDMS;
  if (!spPanelPlate || FAILED(spPanelPlate->GetDelimitedSupport(spDMS)) || !spDMS) return E_FAIL;
  CATIStrUseProfileSurfSurf_var spSS = oStf;
  if (!spSS) return E_FAIL;
  CATBaseUnknown_var spFirst = spDMS, spSecond = iSecond; CATIPLMNavOccurrence_var no1, no2;
  if (FAILED(spSS->SetFirstSurface(spFirst, no1, no2))) return E_FAIL;     // [C] 3-arg (SFD & SDD)
  if (FAILED(spSS->SetSecondSurface(spSecond, no1, no2))) return E_FAIL;
  CATIStrUseProfileLimitMngt_var spLim = oStf;                          // [C] UC-EDT explicit limits
  if (!!spLim)
  {
    CATIMmiMechanicalFeature_var spS = iStart, spE = iEnd;
    if (!!spS && FAILED(spLim->SetLimitingObject(catStrProfileStart, spS))) return E_FAIL;
    if (!!spE && FAILED(spLim->SetLimitingObject(catStrProfileEnd,   spE))) return E_FAIL;
  }
  CATIStrUseCategoryMngt_var spCat = oStf;
  if (!!spCat && iSpec.category.GetLengthInChar() > 0) { CATUnicodeString c = iSpec.category; spCat->SetCategory(c, FALSE); }
  SetName(oStf, iSpec.name);
  CATIStrUseSectionMngt_var spSec = oStf;
  if (!spSec) return E_FAIL;
  CATUnicodeString sec = iSpec.section;
  if (FAILED(spSec->SetSectionName(sec))) return E_FAIL;               // DB lookup -> the name must exist in the section catalog [C]
  CATUnicodeString anchor = iSpec.anchor;
  if (FAILED(spSec->SetAnchorPoint(anchor))) return E_FAIL;            // legal values in REF [C]
  CATBaseUnknown_var noCtx;
  CATStrOrientation web = iSpec.web, flg = iSpec.flange;
  if (FAILED(spSec->SetWebOrientation(web, noCtx))) return E_FAIL;    // [C] enum ; [E] global orientation effect
  if (FAILED(spSec->SetFlangeOrientation(flg, noCtx))) return E_FAIL;
  if (FAILED(spSec->SetAngleMode(catStrNormalToPlate))) return E_FAIL;
  CATStrWebAnchorPointOffsetMode offMode = catStrPlateFace;            // [C] UC-STF
  spSec->SetWebAnchorPointOffsetMode(offMode);
  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATIStrUseMaterialMngt_var spMat = oStf; CATUnicodeString m = iSpec.material;
    if (!spMat || FAILED(spMat->SetMaterial(m))) return E_FAIL;
  }
  return UpdateObj(oStf);
}

// =====================================================================
HRESULT HWOMidBridge::AddOpening(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel, const CATIMmiMechanicalFeature_var &iContour,
                                 const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oOpening)
{
  oOpening = NULL_var;
  CATIStrUseOpeningMngt_var spMgt = iPanel;                            // [C] Panel / Plate implement it
  if (!spMgt || !iContour) return E_FAIL;
  CATStrOpeningCreationMode mode = catStrOpening3DObject;
  if (FAILED(spMgt->AddOpening(oOpening, mode)) || !oOpening) return E_FAIL;     // [C]
  Track(ioCtx, oOpening);
  CATIStrUseOpening3DObject_var sp3D = oOpening;
  if (!sp3D) return E_FAIL;
  CATIMmiMechanicalFeature_var spC = iContour;
  if (FAILED(sp3D->SetIntersectingElement(spC))) return E_FAIL;       // [C] closed wire in the web plane
  SetName(oOpening, iName);
  return UpdateObj(oOpening);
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

HRESULT HWOMidBridge::Rollback(HWOMidContext &ioCtx)
{
  HRESULT hr = S_OK;
  for (int i = ioCtx.created.Size(); i >= 1; i--)                     // reverse creation order
  {
    CATIUseEntity_var spEnt = ioCtx.created[i];
    CATBoolean can = FALSE;
    if (!!spEnt && SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, can)) && can)
      if (FAILED(DataCommonProtocolServices::Delete(spEnt))) hr = S_FALSE;
  }
  ioCtx.created.RemoveAll();
  return hr;
}
