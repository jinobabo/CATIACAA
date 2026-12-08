// HWOSchApiBridge.cpp - v01 (see header for the evidence of every call)
#include "HWOSchApiBridge.h"

#include "CATError.h"
#include "CATErrorMacros.h"
#include "CATIAlias.h"
#include "CATICkeParm.h"
#include "CATIGSMUseProceduralView.h"
#include "CATIGSMUsePoint.h"
#include "CATIGSMUsePolyline.h"
#include "CATISfdUseFunctionFactory.h"
#include "CATISfdUsePanel.h"
#include "CATISfdUsePlatesMngt.h"
#include "CATIStrUseCategoryMngt.h"
#include "CATIStrUseDetailFeature.h"
#include "CATIStrUseEndcutMngt.h"
#include "CATIStrUseMaterialMngt.h"
#include "CATIStrUseOpening3DObject.h"
#include "CATIPLMNavOccurrence.h"
#include "CATStrUseOpeningExtrusionMode.h"
#include "CATIStrUseOpeningExtrusionMngt.h"
#include "CATIStrUseOpeningMngt.h"
#include "CATIStrUsePanelLimitMngt.h"
#include "CATIStrUsePanelSurf.h"
#include "CATIStrUsePlateExtrusionMngt.h"
#include "CATIStrUseSlot.h"
#include "CATIStrUseSlotMngt.h"
#include "CATIUseEntity.h"
#include "CATStrUseOpeningCreationMode.h"
#include "CATStrUsePlateOffsetMode.h"
#include "CATStrUseProfileExtremity.h"
#include "DataCommonProtocolServices.h"
#include <cstdio>

static CATUnicodeString Mm(double v) { char b[64]; std::sprintf(b, "%.6gmm", v); return CATUnicodeString(b); }
static void Track(HWOSfdBridgeContext &c, const CATBaseUnknown_var &o) { if (c.transactionOpen && !!o) c.createdObjects.Append(o); }
static void Name(const CATBaseUnknown_var &o, const CATUnicodeString &n)
{
  if (n.GetLengthInChar() <= 0) return;
  CATIStrUseCategoryMngt_var spCat = o;
  if (!!spCat) { spCat->SetAutomaticName(FALSE); spCat->SetName(n); return; }
  CATIAlias_var spAl = o; if (!!spAl) spAl->SetAlias(n);
}
static HRESULT InsertRef(HWOSfdBridgeContext &c, const CATIMmiMechanicalFeature_var &f)
{
  CATIGSMUseProceduralView_var spPV = f; if (!spPV) return E_FAIL;
  CATIMmiMechanicalFeature_var spFather = c.spRefGeomSet, spNone;
  return spPV->InsertInProceduralView(spFather, FALSE, spNone);                       // [C] factory never aggregates
}
static HRESULT UpdateObj(const CATBaseUnknown_var &o) { CATIUseEntity_var e = o; return !e ? E_FAIL : DataCommonProtocolServices::Update(e); }

CATStrOrientation HWOSchApiBridge::Orient(const std::string &n)
{
  if (n == "Xp") return StrGlobalOrientation_Xp; if (n == "Xm") return StrGlobalOrientation_Xm;
  if (n == "Yp") return StrGlobalOrientation_Yp; if (n == "Ym") return StrGlobalOrientation_Ym;
  if (n == "Zp") return StrGlobalOrientation_Zp; if (n == "Zm") return StrGlobalOrientation_Zm;
  return StrUnknownOrientation;
}

// ===================================================================== SFD
HRESULT HWOSchApiBridge::CreatePanelPoly(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                                         const CATListValCATIMmiMechanicalFeature_var &iLimits, const std::vector<int> &iSides,
                                         int iConcave, const HWOSfdPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel)
{
  oPanel = NULL_var;
  CATISfdUseFunctionFactory_var spFac = ioCtx.spContainer;                              // [C] UC-PNL
  if (!spFac || !iSupport) return E_FAIL;
  CATIMmiMechanicalFeature_var spDest = ioCtx.spPart;
  CATISfdUsePanel_var spPanel;
  if (FAILED(spFac->CreatePanel(spDest, spPanel, iConcave ? TRUE : FALSE)) || !spPanel) return E_FAIL;   // [C] concave = advanced limit mode
  oPanel = spPanel; Track(ioCtx, oPanel);

  CATIStrUseCategoryMngt_var spCat = spPanel; CATIStrUsePanelSurf_var spSurf = spPanel;
  CATIStrUsePlateExtrusionMngt_var spExtr = spPanel; CATIStrUsePanelLimitMngt_var spLim = spPanel; CATIStrUseMaterialMngt_var spMat = spPanel;
  if (!spCat || !spSurf || !spExtr || !spLim || !spMat) return E_FAIL;
  CATUnicodeString cat = iSpec.category;
  if (FAILED(spCat->SetCategory(cat, FALSE))) return E_FAIL;                          // resets alias -> name after [C]
  Name(spPanel, iSpec.name);
  CATBaseUnknown_var spSup = iSupport; CATIPLMNavOccurrence_var noOcc1, noOcc2;
  if (FAILED(spSurf->SetSupport(spSup, noOcc1, noOcc2))) return E_FAIL;               // 3-arg (R418) [C]

  CATICkeParm_var spThk, spOff;
  if (FAILED(spExtr->GetThickness(spThk)) || !spThk || FAILED(spExtr->GetOffset(spOff)) || !spOff) return E_FAIL;
  if (FAILED(spExtr->SetOffsetMode(catStrPlateOffset))) return E_FAIL;
  spOff->ValuateReal(Mm(0.0));                                                         // moulded face on the support
  CATStrOrientation thr = iSpec.throwOrientation; CATBaseUnknown_var noCtx;
  if (thr != StrUnknownOrientation) spExtr->SetThrowOrientation(thr, noCtx);           // v02-R2026x: Unknown fails on every panel (OCX run 2026-12-08); failure = SFD default
  spThk->ValuateReal(Mm(iSpec.thicknessMm));

  for (int i = 1; i <= iLimits.Size(); i++)
  {
    CATBaseUnknown_var spL = iLimits[i]; CATIPLMNavOccurrence_var no; CATUnicodeString noKey;
    if (FAILED(spLim->SetLimitingObject(spL, no, no, noKey))) return E_FAIL;           // [C] then orientation is mandatory
    CATStrOrientation o = StrUnknownOrientation;
    if ((int)iSides.size() >= i) o = iSides[i - 1] > 0 ? StrSameOrientation : StrInvertOrientation;   // [E] Same = keep the + normal side
    if (FAILED(spLim->SetOrientation(o, -1))) return E_FAIL;
  }
  if (iSpec.material.GetLengthInChar() > 0) spMat->SetMaterial(iSpec.material);
  return UpdateObj(oPanel);
}

HRESULT HWOSchApiBridge::RunPlates(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                   const CATListValCATIMmiMechanicalFeature_var &iCuts, CATListValCATIMmiMechanicalFeature_var &oPlates)
{
  CATISfdUsePlatesMngt_var spPl = iPanel; if (!spPl) return E_FAIL;
  CATListValCATIMmiMechanicalFeature_var cuts = iCuts;
  if (FAILED(spPl->SetCuttingElements(cuts))) return E_FAIL;
  HRESULT hr = E_FAIL;
  CATTry { hr = spPl->Run(); }                                                         // [C] inside CATTry
  CATCatch(CATError, pErr) { hr = CATReturnError(pErr); }
  CATEndTry;
  if (FAILED(hr)) return hr;
  if (FAILED(spPl->GetPlates(oPlates))) return E_FAIL;
  for (int i = 1; i <= oPlates.Size(); i++) Track(ioCtx, oPlates[i]);
  return S_OK;
}

HRESULT HWOSchApiBridge::SetPlateProps(const CATBaseUnknown_var &iPlate, double t, CATStrOrientation iThrow, const CATUnicodeString &iMat)
{
  CATIStrUsePlateExtrusionMngt_var spE = iPlate; if (!spE) return E_FAIL;              // [C] "Plate / Panel"
  CATICkeParm_var spT; if (FAILED(spE->GetThickness(spT)) || !spT) return E_FAIL;
  spT->ValuateReal(Mm(t));
  if (iThrow != StrUnknownOrientation) { CATStrOrientation o = iThrow; CATBaseUnknown_var noCtx; spE->SetThrowOrientation(o, noCtx); }
  if (iMat.GetLengthInChar() > 0) { CATIStrUseMaterialMngt_var spM = iPlate; if (!!spM) spM->SetMaterial(iMat); }
  return S_OK;
}

HRESULT HWOSchApiBridge::CreateClosedContour(HWOSfdBridgeContext &ioCtx, const std::vector<double> &xyz,
                                             const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oContour)
{
  oContour = NULL_var;
  if (!ioCtx.spGSMFactory || xyz.size() < 9) return E_INVALIDARG;
  CATIGSMUsePolyline_var spPoly = ioCtx.spGSMFactory->CreatePolyline();                // [C] empty polyline
  if (!spPoly) return E_FAIL;
  for (size_t k = 0; k + 2 < xyz.size(); k += 3)
  {
    double p[3] = { xyz[k], xyz[k + 1], xyz[k + 2] };                                  // [E] model unit mm (explicit point)
    CATIGSMUsePoint_var spPt = ioCtx.spGSMFactory->CreatePoint(p);                     // [C] CreatePoint(double*)
    CATIMmiMechanicalFeature_var spF = spPt; if (!spF) return E_FAIL;
    if (FAILED(InsertRef(ioCtx, spF))) return E_FAIL; Track(ioCtx, spF);
    if (FAILED(spPoly->InsertElement(spF, (int)(k / 3) + 1))) return E_FAIL;          // [C] InsertElement(feat, int) - index base [E]
  }
  if (FAILED(spPoly->SetClosure(TRUE))) return E_FAIL;                                 // [C]
  oContour = spPoly;
  if (FAILED(InsertRef(ioCtx, oContour))) return E_FAIL;
  Name(oContour, iName); Track(ioCtx, oContour);
  return UpdateObj(oContour);
}

static CATUnicodeString g_opStep;
const CATUnicodeString &HWOSchApiBridge::LastOpeningStep() { return g_opStep; }

HRESULT HWOSchApiBridge::AddOpening3D(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iPanel,
                                      const CATIMmiMechanicalFeature_var &iContour, const CATUnicodeString &iName,
                                      CATIMmiMechanicalFeature_var &oOpening)
{
  oOpening = NULL_var; g_opStep = "QI CATIStrUseOpeningMngt(panel)";
  CATIStrUseOpeningMngt_var spMgt = iPanel; if (!spMgt || !iContour) return E_FAIL;    // [C] Panel/Plate implement it
  CATStrOpeningCreationMode mode = catStrOpening3DObject;
  g_opStep = "AddOpening(3DObject)";
  if (FAILED(spMgt->AddOpening(oOpening, mode)) || !oOpening) return E_FAIL;          // [C]
  Track(ioCtx, oOpening);
  g_opStep = "QI CATIStrUseOpening3DObject";
  CATIStrUseOpening3DObject_var sp3D = oOpening; if (!sp3D) return E_FAIL;
  CATIMmiMechanicalFeature_var spC = iContour;
  CATIPLMNavOccurrence_var spNo1, spNo2;                                                // v02.4: 3-argument form (1-arg deprecated R421)
  g_opStep = "SetIntersectingElement(closed polyline)";
  if (FAILED(sp3D->SetIntersectingElement(spC, spNo1, spNo2))) return E_FAIL;          // [C] closed wire -> contour
  CATIStrUseOpeningExtrusionMngt_var spEx = oOpening;
  if (!!spEx) spEx->SetExtrusionMode(catStrOpeningExtrusionNormal);                     // [E] projected on the molded form
  Name(oOpening, iName);
  g_opStep = "Update(opening)";
  return UpdateObj(oOpening);
}

HRESULT HWOSchApiBridge::AddSlot(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iPanel, const CATBaseUnknown_var &iPen,
                                 const CATUnicodeString &iType, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSlot)
{
  oSlot = NULL_var;
  CATIStrUseSlotMngt_var spMgt = iPanel; if (!spMgt || !iPen) return E_FAIL;           // [C] Panel/Plate/Profile
  if (FAILED(spMgt->AddSlot(oSlot)) || !oSlot) return E_FAIL;                          // [C]
  Track(ioCtx, oSlot);
  CATIStrUseSlot_var spSlot = oSlot; if (!spSlot) return E_FAIL;
  CATIMmiMechanicalFeature_var spP = iPen;
  if (FAILED(spSlot->SetPenetratingProfile(spP))) return E_FAIL;                       // [C]
  CATIStrUseDetailFeature_var spDet = oSlot;
  if (!!spDet && iType.GetLengthInChar() > 0)
    if (FAILED(spDet->InitByName(iType))) spDet->SetType(iType);                       // [E] slot table name / type
  Name(oSlot, iName);
  return S_OK;                                                                         // SFD keeps the definition only (realised in SDD) [C enum doc]
}

HRESULT HWOSchApiBridge::AddEndcut(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iProfile, int iExtr,
                                   const CATUnicodeString &iEndcutName, CATIMmiMechanicalFeature_var &oEndcut)
{
  oEndcut = NULL_var;
  CATIStrUseEndcutMngt_var spMgt = iProfile; if (!spMgt) return E_FAIL;               // [C] SFD/SDD profile
  CATStrProfileExtremity e = iExtr == 2 ? catStrProfileEnd : catStrProfileStart;       // [C] 1 start, 2 end
  if (FAILED(spMgt->AddEndcut(e, oEndcut)) || !oEndcut) return E_FAIL;
  Track(ioCtx, oEndcut);
  CATIStrUseDetailFeature_var spDet = oEndcut; if (!spDet) return E_FAIL;
  return spDet->InitByName(iEndcutName);                                              // [C] Endcut Table first column
}

// ===================================================================== SDD
HRESULT HWOSchApiBridge::SetLimitSides(const CATBaseUnknown_var &iPanelFunction, const std::vector<int> &iSides)
{
  CATIStrUsePanelLimitMngt_var spLim = iPanelFunction; if (!spLim) return E_FAIL;
  for (size_t i = 0; i < iSides.size(); i++)                                           // [E] limit index base 0 (SetOrientation(o, idx))
    spLim->SetOrientation(iSides[i] > 0 ? StrSameOrientation : StrInvertOrientation, (int)i);
  return S_OK;
}

HRESULT HWOSchApiBridge::CreateClosedContourSdd(HWOSddBridgeContext &ioCtx, const std::vector<double> &xyz,
                                                const CATUnicodeString &iName, HWOSddGeomRef &oContour)
{
  oContour = HWOSddGeomRef();
  if (!ioCtx.refReady) return E_FAIL;
  HRESULT hr = CreateClosedContour(ioCtx.ref, xyz, iName, oContour.spFeat);            // geometry in the HWO_SDD_Ref product
  oContour.spOcc = ioCtx.spRefOcc;
  return hr;
}

HRESULT HWOSchApiBridge::AddOpening3DSdd(HWOSddBridgeContext &ioCtx, const HWOSddObject &iPanel, const HWOSddGeomRef &iContour,
                                         const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oOpening)
{
  oOpening = NULL_var;
  CATIStrUseOpeningMngt_var spMgt = iPanel.spFunction; if (!spMgt || !iContour.IsValid()) return E_FAIL;
  CATStrOpeningCreationMode mode = catStrOpening3DObject;
  if (FAILED(spMgt->AddOpening(oOpening, mode)) || !oOpening) return E_FAIL;
  CATIStrUseOpening3DObject_var sp3D = oOpening; if (!sp3D) return E_FAIL;
  CATIMmiMechanicalFeature_var spC = iContour.spFeat;
  CATIPLMNavOccurrence_var spPanelOcc = iPanel.spProduct;
  if (FAILED(sp3D->SetIntersectingElement(spC, iContour.spOcc, spPanelOcc))) return E_FAIL;   // [C] 3-arg (contexts) for SDD
  Name(oOpening, iName);
  return S_OK;
}
