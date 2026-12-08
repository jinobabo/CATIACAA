// =====================================================================
// HWOSddApiBridge.cpp  —  v04  Structure Detail Design bridge (see header)
// Evidence tags :  [C] Confirmed  [D] Derived  [E] Estimate (verify at build/run)
// =====================================================================
#include "HWOSddApiBridge.h"
#include "HWOSddNav.h"

#include "CATError.h"
#include "CATErrorMacros.h"                    // CATTry / CATCatch
#include "CATIUseEntity.h"                     // DataCommonProtocolUse
#include "DataCommonProtocolServices.h"
#include "CATICkeParm.h"

// ---- SDD (CATStrUseItf) ---------------------------------------------------
#include "CATISddUseProductFactory.h"          // CreateProductPlate                 [C] REF
#include "CATISddUseProductFactoryExt.h"       // CreateProductPanel                 [C] REF
#include "CATISddUseProductPanel.h"            // GetPanel                           [C] REF
#include "CATISddUseProductPlate.h"            // GetPlate                           [C] REF
#include "CATISddUseProductStiffener.h"        // GetStiffener                       [C] REF
#include "CATISddUsePanel.h"
#include "CATISddUsePlate.h"
#include "CATISddUseStiffener.h"
#include "CATISddUsePlatesMngt.h"              // SetCuttingElements / Run           [C] REF
#include "CATISddUsePanelLimitDetailMngt.h"    // SetLimitDetailLevel                [C] REF
#include "CATSddUsePanelLimitDetailLevel.h"    // catSddPanelLimitCoarseLevel  [C] refman enum page: header CATSddUsePanelLimitDetailLevel.h
// ---- shared structure interfaces -------------------------------------------
#include "CATIStrUsePanelSurf.h"
#include "CATIStrUsePanelLimitMngt.h"
#include "CATIStrUsePlateExtrusionMngt.h"
#include "CATIStrUseCategoryMngt.h"
#include "CATIStrUseMaterialMngt.h"
#include "CATIStrUseStiffenerMngt.h"
#include "CATIStrUseProfileType.h"
#include "CATIStrUseProfileCrv.h"
#include "CATIStrUseProfileSurfSurf.h"
#include "CATIStrUseProfileLimitMngt.h"
#include "CATIStrUseSectionMngt.h"
#include "CATStrUseProfileCreationMode.h"
#include "CATStrUseSectionOrientationMode.h"
#include "CATStrUsePlateOffsetMode.h"
#include "CATStrUseWebAnchorPointOffsetMode.h"
#include "CATStrUseProfileExtremity.h"

#include <stdio.h>
#include <math.h>

static CATUnicodeString MmStr(double iMm)
{
  char buf[64]; sprintf(buf, "%.6gmm", iMm); return CATUnicodeString(buf);
}

static void Track(HWOSddBridgeContext &ioCtx, const CATBaseUnknown_var &iProduct)
{
  if (ioCtx.transactionOpen && !!iProduct) ioCtx.createdProducts.Append(iProduct);
}

// category first, then the name (SetCategory resets the name)            [C] UC-SPLT / UC-SSTF
static void SetCategoryAndName(const CATBaseUnknown_var &iFunction, const CATUnicodeString &iCategory,
                               const CATUnicodeString &iName)
{
  CATIStrUseCategoryMngt_var spCat = iFunction;
  if (!spCat) return;
  if (iCategory.GetLengthInChar() > 0) spCat->SetCategory(iCategory);
  if (iName.GetLengthInChar() > 0) { spCat->SetAutomaticName(FALSE); spCat->SetName(iName); }
}

// =====================================================================
// Init : root, SRS product, reference-geometry product
// =====================================================================
HRESULT HWOSddApiBridge::Init(HWOSddBridgeContext &ioCtx, const CATIPLMNavOccurrence_var &iRoot,
                              const CATUnicodeString &iSrsProductTitle, const CATUnicodeString &iRefProductTitle,
                              CATUnicodeString &oMsg)
{
  ioCtx.spRoot = iRoot;
  if (!ioCtx.spRoot && FAILED(HWOSddNav::GetActiveRootProduct(ioCtx.spRoot, oMsg))) return E_FAIL;

  // factories are implemented by the root product occurrence                   [C] UC-SPNL / UC-SPLT
  CATISddUseProductFactoryExt_var spFactExt = ioCtx.spRoot;
  if (!spFactExt) { oMsg = "Root product is not an SDD assembly (CATISddUseProductFactoryExt missing)"; return E_FAIL; }

  // SRS : product given by title, else the root product's own 3D part           [C] UC-SGEN / UC-SSTF
  ioCtx.spSrsOcc = ioCtx.spRoot;
  if (iSrsProductTitle.GetLengthInChar() > 0)
  {
    CATIPLMNavOccurrence_var spOcc;
    if (FAILED(HWOSddNav::FindProductFromTitle(ioCtx.spRoot, iSrsProductTitle, spOcc)) || !spOcc)
    { oMsg = "SRS product not found: "; oMsg += iSrsProductTitle; return E_FAIL; }
    ioCtx.spSrsOcc = spOcc;
  }
  CATIMmiMechanicalFeature_var spSrsPart;
  if (FAILED(HWOSddNav::GetMechanicalPart(ioCtx.spSrsOcc, spSrsPart)) || !spSrsPart)
  { oMsg = "No 3D part in the SRS product"; return E_FAIL; }
  ioCtx.srs.spPart = spSrsPart;                    // read only: LoadSrsPlanes / FindSrsPlaneByName
  HWOSfdApiBridge::LoadSrsPlanes(ioCtx.srs);

  ioCtx.refTitle = iRefProductTitle;               // reference product resolved on first use (EnsureRef)
  oMsg = "OK";
  return S_OK;
}

// reference-geometry product: must exist (a 3D shape product created by the user, title = option)  [A]
static HRESULT EnsureRef(HWOSddBridgeContext &ioCtx)
{
  if (ioCtx.refReady) return S_OK;
  CATUnicodeString msg;
  CATIPLMNavOccurrence_var spOcc;
  if (FAILED(HWOSddNav::FindProductFromTitle(ioCtx.spRoot, ioCtx.refTitle, spOcc)) || !spOcc) return E_FAIL;
  CATIMmiMechanicalFeature_var spPart;
  if (FAILED(HWOSddNav::GetMechanicalPart(spOcc, spPart)) || !spPart) return E_FAIL;
  if (FAILED(HWOSfdApiBridge::InitFromPart(ioCtx.ref, spPart, 0, msg))) return E_FAIL;   // GSD + Knowledge factories
  ioCtx.spRefOcc = spOcc;
  ioCtx.refReady = 1;
  return S_OK;
}

HRESULT HWOSddApiBridge::FindSrsPlane(HWOSddBridgeContext &ioCtx, const CATUnicodeString &iName, HWOSddGeomRef &oPlane)
{
  oPlane = HWOSddGeomRef();
  CATIMmiMechanicalFeature_var spPl;
  if (HWOSfdApiBridge::FindSrsPlaneByName(ioCtx.srs, iName, spPl) != S_OK || !spPl) return S_FALSE;
  oPlane.spFeat = spPl;
  oPlane.spOcc  = ioCtx.spSrsOcc;                   // context = product holding the SRS part  [C] UC-SSTF
  return S_OK;
}

HRESULT HWOSddApiBridge::CreateRefPlane(HWOSddBridgeContext &ioCtx, double iA, double iB, double iC, double iDmm,
                                        const CATUnicodeString &iName, HWOSddGeomRef &oPlane)
{
  oPlane = HWOSddGeomRef();
  if (FAILED(EnsureRef(ioCtx))) return E_FAIL;
  CATIMmiMechanicalFeature_var spPl;
  HRESULT hr = HWOSfdApiBridge::CreateRefPlane(ioCtx.ref, iA, iB, iC, iDmm, iName, spPl);
  if (FAILED(hr)) return hr;
  oPlane.spFeat = spPl; oPlane.spOcc = ioCtx.spRefOcc;
  return S_OK;
}

HRESULT HWOSddApiBridge::CreateRefLine(HWOSddBridgeContext &ioCtx, const double iP1mm[3], const double iP2mm[3],
                                       const CATUnicodeString &iName, HWOSddGeomRef &oLine)
{
  oLine = HWOSddGeomRef();
  if (FAILED(EnsureRef(ioCtx))) return E_FAIL;
  CATIMmiMechanicalFeature_var spLn;
  HRESULT hr = HWOSfdApiBridge::CreateRefLine(ioCtx.ref, iP1mm, iP2mm, iName, spLn);
  if (FAILED(hr)) return hr;
  oLine.spFeat = spLn; oLine.spOcc = ioCtx.spRefOcc;     // UC-SCRV: curve taken from the "GSDObjects" product
  return S_OK;
}

// =====================================================================
// Plate / panel product                     [C] UC-SPNL, UC-SPLT, REF PanelSurf / PanelLimitMngt
// =====================================================================
HRESULT HWOSddApiBridge::CreatePlateProduct(HWOSddBridgeContext &ioCtx, int iAsPanel, const HWOSddGeomRef &iSupport,
                                            const std::vector<HWOSddGeomRef> &iLimits, const HWOSfdPanelSpec &iSpec,
                                            HWOSddObject &oObject)
{
  oObject = HWOSddObject();
  if (!iSupport.IsValid()) return E_INVALIDARG;

  if (iAsPanel)
  {
    CATISddUseProductFactoryExt_var spFact = ioCtx.spRoot;                    // [C] UC-SPNL
    CATISddUseProductPanel_var spProdPanel;
    if (!spFact || FAILED(spFact->CreateProductPanel(spProdPanel)) || !spProdPanel) return E_FAIL;
    CATISddUsePanel_var spPanel;
    if (FAILED(spProdPanel->GetPanel(spPanel)) || !spPanel) return E_FAIL;
    oObject.spProduct = spProdPanel; oObject.spFunction = spPanel;
  }
  else
  {
    CATISddUseProductFactory_var spFact = ioCtx.spRoot;                       // [C] REF (UC-SPLT calls it through the Ext handle)
    CATISddUseProductPlate_var spProdPlate;
    if (!spFact || FAILED(spFact->CreateProductPlate(spProdPlate)) || !spProdPlate) return E_FAIL;
    CATISddUsePlate_var spPlate;
    if (FAILED(spProdPlate->GetPlate(spPlate)) || !spPlate) return E_FAIL;
    oObject.spProduct = spProdPlate; oObject.spFunction = spPlate;
  }
  Track(ioCtx, oObject.spProduct);

  CATIStrUsePanelSurf_var          spSurf = oObject.spFunction;
  CATIStrUsePlateExtrusionMngt_var spExtr = oObject.spFunction;
  CATIStrUsePanelLimitMngt_var     spLim  = oObject.spFunction;
  CATIStrUseMaterialMngt_var       spMat  = oObject.spProduct;                // material on the PRODUCT [C] UC-SPNL
  if (!spSurf || !spExtr || !spLim || !spMat) return E_FAIL;

  SetCategoryAndName(oObject.spFunction, iSpec.category, iSpec.name);

  // support with contexts : SRS product + this panel product                  [C] REF (3-arg, contexts mandatory
  //                                                                               when support is in another part)
  CATBaseUnknown_var spSup = iSupport.spFeat;
  if (FAILED(spSurf->SetSupport(spSup, iSupport.spOcc, oObject.spProduct))) return E_FAIL;
  CATICkeParm_var spSupOff;
  if (SUCCEEDED(spSurf->GetSupportOffset(spSupOff)) && !!spSupOff) spSupOff->ValuateReal(MmStr(0.0));  // UC-SPLT initialises it

  if (iSpec.material.GetLengthInChar() > 0 && FAILED(spMat->SetMaterial(iSpec.material))) return E_FAIL;

  // thickness / offset / throw                                                 [C] UC-SPNL
  CATICkeParm_var spThk, spOff;
  if (FAILED(spExtr->GetThickness(spThk)) || !spThk) return E_FAIL;
  if (FAILED(spExtr->GetOffset(spOff)) || !spOff)   return E_FAIL;
  spThk->ValuateReal(MmStr(iSpec.thicknessMm));
  spOff->ValuateReal(MmStr(0.0));
  CATStrOrientation thr = iSpec.throwOrientation;
  CATBaseUnknown_var spTargetProdOcc;                                           // NULL_var as in UC-SPNL
  if (thr != StrUnknownOrientation) spExtr->SetThrowOrientation(thr, spTargetProdOcc); // v02-R2026x: see SFD (OCX run 2026-12-08)
  if (FAILED(spExtr->SetOffsetMode(catStrPlateOffset))) return E_FAIL;

  // limits with contexts, orientation after each new limit                     [C] REF PanelLimitMngt
  for (size_t i = 0; i < iLimits.size(); i++)
  {
    if (!iLimits[i].IsValid()) continue;
    CATBaseUnknown_var spL = iLimits[i].spFeat;
    CATUnicodeString noKey;
    if (FAILED(spLim->SetLimitingObject(spL, iLimits[i].spOcc, oObject.spProduct, noKey, -1))) return E_FAIL;
    if (FAILED(spLim->SetOrientation(StrUnknownOrientation, -1))) return E_FAIL;
    // wrong side -> InvertLimit(-1) after checking the result (UC-SPNL inverts the 2nd and 4th limit) [E]
  }

  // detail level of the limits                                                  [C] UC-SPNL
  CATISddUsePanelLimitDetailMngt_var spDetail = oObject.spFunction;
  if (!!spDetail) spDetail->SetLimitDetailLevel(catSddPanelLimitCoarseLevel);
  return S_OK;
}

HRESULT HWOSddApiBridge::GeneratePlates(HWOSddBridgeContext &ioCtx, const HWOSddObject &iObject,
                                        const std::vector<HWOSddGeomRef> &iCuttingElements)
{
  (void)ioCtx;
  CATISddUsePlatesMngt_var spPlates = iObject.spProduct;                       // on the PRODUCT [C] UC-SPNL
  if (!spPlates) return E_FAIL;
  CATLISTV(CATIMmiMechanicalFeature_var) cuts;
  for (size_t i = 0; i < iCuttingElements.size(); i++)
    if (iCuttingElements[i].IsValid()) cuts.Append(iCuttingElements[i].spFeat);   // [E] no context argument in REF
  if (FAILED(spPlates->SetCuttingElements(cuts))) return E_FAIL;
  HRESULT hr = E_FAIL;
  CATTry { hr = spPlates->Run(); }                                              // [C] UC-SPNL (inside CATTry)
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  return hr;
}

HRESULT HWOSddApiBridge::FindPlateProductOnPlane(HWOSddBridgeContext &ioCtx, int iAxis, double iValueMm, double iTolMm,
                                                 HWOSddObject &oObject)
{
  oObject = HWOSddObject();
  if (iAxis < 0 || iAxis > 2) return E_INVALIDARG;
  CATListValCATBaseUnknown_var children;
  if (FAILED(HWOSddNav::ListChildren(ioCtx.spRoot, children))) return E_FAIL;
  for (int i = 1; i <= children.Size(); i++)
  {
    HWOSddObject cand;
    CATISddUseProductPanel_var spPP = children[i];
    CATISddUseProductPlate_var spPL = children[i];
    if (!!spPP) { CATISddUsePanel_var f; if (SUCCEEDED(spPP->GetPanel(f))) { cand.spProduct = spPP; cand.spFunction = f; } }
    else if (!!spPL) { CATISddUsePlate_var f; if (SUCCEEDED(spPL->GetPlate(f))) { cand.spProduct = spPL; cand.spFunction = f; } }
    if (!cand.IsValid()) continue;
    CATIStrUsePanelSurf_var spSurf = cand.spFunction;
    CATBaseUnknown_var spSup; CATIPLMNavOccurrence_var c1, c2;
    if (!spSurf || FAILED(spSurf->GetSupport(spSup, c1, c2)) || !spSup) continue;
    double lo[3], hi[3];
    if (FAILED(HWOSfdApiBridge::GetBoundingBoxMm(spSup, lo, hi))) continue;     // [E] support bbox in assembly axes
    if (fabs(lo[iAxis] - iValueMm) <= iTolMm && fabs(hi[iAxis] - iValueMm) <= iTolMm) { oObject = cand; return S_OK; }
  }
  return S_FALSE;
}

// =====================================================================
// Stiffeners                                   [C] UC-SSTF / UC-SCRV
// =====================================================================
static HRESULT NewStiffenerProduct(HWOSddBridgeContext &ioCtx, HWOSddObject &oStf)
{
  CATIStrUseStiffenerMngt_var spMngt = ioCtx.spRoot;                           // on the ROOT occurrence [C]
  if (!spMngt) return E_FAIL;
  CATBaseUnknown_var spBU;
  if (FAILED(spMngt->AddStiffener(spBU)) || !spBU) return E_FAIL;
  CATISddUseProductStiffener_var spProdStf = spBU;
  if (!spProdStf) return E_FAIL;
  CATISddUseStiffener_var spStf;
  if (FAILED(spProdStf->GetStiffener(spStf)) || !spStf) return E_FAIL;
  oStf.spProduct = spProdStf; oStf.spFunction = spStf;
  Track(ioCtx, oStf.spProduct);
  return S_OK;
}

// section / anchor / orientation / angle mode on the stiffener, material on the product  [C] UC-SSTF / UC-SCRV
static HRESULT ApplySddStiffenerSpec(const HWOSddObject &iStf, const HWOSfdStiffenerSpec &iSpec)
{
  SetCategoryAndName(iStf.spFunction, iSpec.category, iSpec.name);
  CATIStrUseSectionMngt_var spSec = iStf.spFunction;
  if (!spSec) return E_FAIL;
  if (FAILED(spSec->SetSectionName(iSpec.sectionName))) return E_FAIL;
  CATUnicodeString anchor = iSpec.anchorPoint.GetLengthInChar() ? iSpec.anchorPoint : CATUnicodeString("catStrWebCenter");
  if (FAILED(spSec->SetAnchorPoint(anchor))) return E_FAIL;
  CATBaseUnknown_var spNoOcc;                                                  // UC: NULL_var target occurrence
  CATStrOrientation web = iSpec.webOrientation, flg = iSpec.flangeOrientation;
  if (web != StrUnknownOrientation) spSec->SetWebOrientation(web, spNoOcc);      // v02.3: Unknown not sent, failure non-blocking (see SFD)
  if (flg != StrUnknownOrientation) spSec->SetFlangeOrientation(flg, spNoOcc);
  if (FAILED(spSec->SetAngleMode(catStrNormalToPlate))) return E_FAIL;
  CATStrWebAnchorPointOffsetMode offMode = catStrPlateFace;
  spSec->SetWebAnchorPointOffsetMode(offMode);
  CATICkeParm_var spAngle; spSec->GetAngle(spAngle);                           // UC: parameter initialisation

  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATIStrUseMaterialMngt_var spMat = iStf.spProduct;                         // on the PRODUCT [C]
    if (!spMat || FAILED(spMat->SetMaterial(iSpec.material))) return E_FAIL;
  }
  return S_OK;
}

HRESULT HWOSddApiBridge::CreateStiffenerSurfSurf(HWOSddBridgeContext &ioCtx, const HWOSddObject &iSupport,
                                                 const HWOSddGeomRef &iSecondSurface, double iSecondOffsetMm,
                                                 const HWOSddGeomRef &iStartLimit, const HWOSddGeomRef &iEndLimit,
                                                 const HWOSfdStiffenerSpec &iSpec, HWOSddObject &oStiffener)
{
  oStiffener = HWOSddObject();
  if (!iSupport.IsValid() || !iSecondSurface.IsValid()) return E_INVALIDARG;
  if (FAILED(NewStiffenerProduct(ioCtx, oStiffener))) return E_FAIL;

  CATIStrUseProfileType_var spType = oStiffener.spFunction;
  if (!spType || FAILED(spType->SetType(catStrProfileSurfSurf))) return E_FAIL;

  CATIStrUseProfileSurfSurf_var spSS = oStiffener.spFunction;
  if (!spSS) return E_FAIL;
  // first = the panel/plate FUNCTION (not its DMS) + its product            [C] UC-SSTF 1.4 / 2.4
  if (FAILED(spSS->SetFirstSurface(iSupport.spFunction, iSupport.spProduct, oStiffener.spProduct))) return E_FAIL;
  // second = SRS plane + product holding it                                    [C] UC-SSTF 1.5 / 2.5
  CATBaseUnknown_var spSecond = iSecondSurface.spFeat;
  if (FAILED(spSS->SetSecondSurface(spSecond, iSecondSurface.spOcc, oStiffener.spProduct))) return E_FAIL;
  CATICkeParm_var spOff1, spOff2;                                               // UC 1.6: initialise both offsets
  spSS->GetFirstOffset(spOff1);
  spSS->GetSecondOffset(spOff2);
  if (!!spOff2 && fabs(iSecondOffsetMm) > 1e-6) spOff2->ValuateReal(MmStr(iSecondOffsetMm));   // [E] sign convention

  if (FAILED(ApplySddStiffenerSpec(oStiffener, iSpec))) return E_FAIL;

  // limits : "needed in SDD" -> ExplicitLimits from the support plates           [C] UC-SSTF 1.10
  CATIStrUseProfileLimitMngt_var spLim = oStiffener.spFunction;
  if (!spLim || FAILED(spLim->ExplicitLimits())) return E_FAIL;
  // optional explicit planes (not panel boundary) : contextual SetLimitingObject, iExtr 1=start 2=end  [C] REF / [E] index
  CATUnicodeString noKey;
  if (iStartLimit.IsValid())
  { CATBaseUnknown_var l = iStartLimit.spFeat; if (FAILED(spLim->SetLimitingObject(l, iStartLimit.spOcc, oStiffener.spProduct, noKey, 1))) return E_FAIL; }
  if (iEndLimit.IsValid())
  { CATBaseUnknown_var l = iEndLimit.spFeat;   if (FAILED(spLim->SetLimitingObject(l, iEndLimit.spOcc,   oStiffener.spProduct, noKey, 2))) return E_FAIL; }
  return S_OK;
}

HRESULT HWOSddApiBridge::CreateStiffenerOnCurve(HWOSddBridgeContext &ioCtx, const HWOSddObject &iSupport,
                                                const HWOSddGeomRef &iTrace, const HWOSfdStiffenerSpec &iSpec,
                                                HWOSddObject &oStiffener, int iExplicitLimits)
{
  oStiffener = HWOSddObject();
  if (!iSupport.IsValid() || !iTrace.IsValid()) return E_INVALIDARG;
  if (FAILED(NewStiffenerProduct(ioCtx, oStiffener))) return E_FAIL;

  CATIStrUseProfileType_var spType = oStiffener.spFunction;
  if (!spType || FAILED(spType->SetType(catStrProfileCrv))) return E_FAIL;     // [C] UC-SCRV

  CATIStrUseProfileCrv_var spCrv = oStiffener.spFunction;
  if (!spCrv) return E_FAIL;
  if (FAILED(spCrv->SetReference(iSupport.spFunction, iSupport.spProduct, oStiffener.spProduct))) return E_FAIL;  // [C]
  CATBaseUnknown_var spLine = iTrace.spFeat;
  if (FAILED(spCrv->SetCurve(spLine, iTrace.spOcc, oStiffener.spProduct))) return E_FAIL;                         // [C]

  if (FAILED(ApplySddStiffenerSpec(oStiffener, iSpec))) return E_FAIL;

  if (!iExplicitLimits) return S_OK;                                           // length = trace extremities [E]
  CATIStrUseProfileLimitMngt_var spLim = oStiffener.spFunction;                // [C] UC-SCRV
  if (!spLim || FAILED(spLim->ExplicitLimits())) return E_FAIL;
  return S_OK;
}

// =====================================================================
// transaction / update
// =====================================================================
HRESULT HWOSddApiBridge::BeginTransaction(HWOSddBridgeContext &ioCtx)
{
  ioCtx.createdProducts.RemoveAll();
  ioCtx.transactionOpen = 1;
  return S_OK;
}

HRESULT HWOSddApiBridge::EndTransaction(HWOSddBridgeContext &ioCtx, int iCommit)
{
  HRESULT hr = S_OK;
  if (!iCommit)
    for (int i = ioCtx.createdProducts.Size(); i >= 1; i--)                    // reverse creation order
    {
      CATIUseEntity_var spEnt = ioCtx.createdProducts[i];                      // [E] product occurrence deletable this way
      if (!spEnt) continue;
      CATBoolean canDel = FALSE;
      if (SUCCEEDED(DataCommonProtocolServices::CanDelete(spEnt, canDel)) && canDel)
        if (FAILED(DataCommonProtocolServices::Delete(spEnt))) hr = S_FALSE;
    }
  ioCtx.createdProducts.RemoveAll();
  ioCtx.transactionOpen = 0;
  return hr;
}

HRESULT HWOSddApiBridge::UpdateAll(HWOSddBridgeContext &ioCtx)
{
  HRESULT hr = E_FAIL;
  CATTry { hr = HWOSddNav::UpdateAll(ioCtx.spRoot); }                         // [C] UC-SGEN service
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  return hr;
}
