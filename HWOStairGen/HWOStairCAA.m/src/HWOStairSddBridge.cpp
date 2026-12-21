// =====================================================================
// HWOStairSddBridge.cpp  —  v02  SDD bridge for the parametric stair (see header)
// Evidence tags :  [C] Confirmed in the local R2026x doc  [D] Derived  [E] Estimate (verify at first run)
// =====================================================================
#include "HWOStairSddBridge.h"
#include "HWOStairSddNav.h"

#include "CATError.h"
#include "CATErrorMacros.h"                    // CATTry / CATCatch
#include "CATIUseEntity.h"                     // DataCommonProtocolUse
#include "DataCommonProtocolServices.h"
#include "CATICkeParm.h"
#include "CATFrmEditor.h"
#include "CATCSO.h"
#include "CATPathElement.h"

// ---- SDD (CATStrUseItf) -------------------------------------------------------
#include "CATISddUseProductFactory.h"          // CreateProductMember / CreateProductPlate   [C] REF
#include "CATISddUseProductMember.h"           // GetMember                                  [C] REF
#include "CATISddUseProductPlate.h"            // GetPlate                                   [C] REF
#include "CATISddUseMember.h"
#include "CATISddUsePlate.h"
#include "CATISddUsePanelLimitDetailMngt.h"    // SetLimitDetailLevel                        [C] REF (v04)
#include "CATSddUsePanelLimitDetailLevel.h"     // R2026x file name (enum CATSddPanelLimitDetailLevel)
// ---- shared structure interfaces --------------------------------------------------
#include "CATIStrUseCategoryMngt.h"
#include "CATIStrUseMaterialMngt.h"
#include "CATIStrUseProfileType.h"
#include "CATIStrUseProfilePtPt.h"
#include "CATIStrUseSectionMngt.h"
#include "CATIStrUsePanelSurf.h"
#include "CATIStrUsePanelLimitMngt.h"
#include "CATIStrUsePlateExtrusionMngt.h"
#include "CATStrUseProfileCreationMode.h"      // catStrProfilePts                           [C] REF enum
#include "CATStrUsePlateOffsetMode.h"
#include "CATStrUseOrientation.h"

static const double kPi = 3.14159265358979323846;

static void Track(HWOStairSddContext &ioCtx, const CATBaseUnknown_var &iProduct)
{
  if (!!iProduct) ioCtx.createdProducts.Append(iProduct);
}

static int StartsWith(const CATUnicodeString &iS, const CATUnicodeString &iPrefix)
{
  int n = iPrefix.GetLengthInChar();
  return n > 0 && iS.GetLengthInChar() >= n && iS.SubString(0, n) == iPrefix;
}

// category first, then the name (SetCategory resets the name)            [C] UC-SMBR / UC-SPLT
static HRESULT CategoryAndName(const CATBaseUnknown_var &iFunction, const CATUnicodeString &iCategory,
                               const CATUnicodeString &iName)
{
  CATIStrUseCategoryMngt_var spCat = iFunction;
  if (!spCat) return E_FAIL;
  if (iCategory.GetLengthInChar() > 0 && FAILED(spCat->SetCategory(iCategory))) return E_FAIL;
  if (FAILED(spCat->SetAutomaticName(FALSE))) return E_FAIL;               // UC-SMBR: SetAutomaticName(FALSE)
  if (FAILED(spCat->SetName(iName))) return E_FAIL;
  return S_OK;
}

// name of an SDD product = name of its member / plate function, else the alias of the object  [E]
static CATUnicodeString SddName(const CATBaseUnknown_var &iObj)
{
  CATISddUseProductMember_var spPM = iObj;
  if (!!spPM) { CATISddUseMember_var f; if (SUCCEEDED(spPM->GetMember(f)) && !!f) return HWOStairBridge::NameOfObject(f); }
  CATISddUseProductPlate_var spPP = iObj;
  if (!!spPP) { CATISddUsePlate_var f;  if (SUCCEEDED(spPP->GetPlate(f)) && !!f)  return HWOStairBridge::NameOfObject(f); }
  return HWOStairBridge::NameOfObject(iObj);
}

static HRESULT DeleteEntity(const CATBaseUnknown_var &iObj)
{
  CATIUseEntity_var spEnt = iObj;                                             // [E] product occurrence deletable this way (v04)
  if (!spEnt) return E_FAIL;
  CATBoolean can = FALSE;
  if (FAILED(DataCommonProtocolServices::CanDelete(spEnt, can)) || !can) return E_FAIL;
  return DataCommonProtocolServices::Delete(spEnt);
}

// =====================================================================
// Init : root of the editor, reference product, GSD factories on its 3D part
// =====================================================================
HRESULT HWOStairSddBridge::Init(HWOStairSddContext &ioCtx, const CATUnicodeString &iRefProductTitle, CATUnicodeString &oMsg)
{
  ioCtx.createdProducts.RemoveAll();
  if (FAILED(HWOStairSddNav::GetActiveRootProduct(ioCtx.spRoot, oMsg))) return E_FAIL;        // [E] top occurrence of UI-active path

  CATISddUseProductFactory_var spFact = ioCtx.spRoot;                                       // [C] UC-SMBR / UC-SPLT
  if (!spFact) { oMsg = "Root product is not an SDD assembly (CATISddUseProductFactory not implemented)"; return E_FAIL; }

  // reference product: title option, else the root product itself (UC-SPLT reads planes in the root's 3D part) [C]
  ioCtx.refTitle = iRefProductTitle;
  ioCtx.spRefOcc = ioCtx.spRoot;
  if (iRefProductTitle.GetLengthInChar() > 0)
  {
    CATIPLMNavOccurrence_var spOcc;
    if (SUCCEEDED(HWOStairSddNav::FindProductFromTitle(ioCtx.spRoot, iRefProductTitle, spOcc)) && !!spOcc)
      ioCtx.spRefOcc = spOcc;
  }
  CATIMmiMechanicalFeature_var spPart;
  if (FAILED(HWOStairSddNav::GetMechanicalPart(ioCtx.spRefOcc, spPart)) || !spPart)
  {
    oMsg = "No 3D part for the reference geometry. Create a 3D shape product titled '";
    oMsg += iRefProductTitle; oMsg += "' under the SDD root (or give the root a 3D shape)";
    return E_FAIL;
  }
  if (FAILED(HWOStairBridge::InitFromPart(ioCtx.ref, spPart, oMsg))) return E_FAIL;
  oMsg = "OK";
  return S_OK;
}

// =====================================================================
// Regeneration
//   SDD products : CATIPLMNavOccurrence::ListChildren of the root                [C] UC (v04 HWOSddNav)
//   name test    : name of the member / plate function starts with "<tag>_"      [E] alias == SetName
//   deletion     : DataCommonProtocolServices::CanDelete / Delete                 [C] signature, [E] on occurrences
//   reference    : geometrical set HWO_STAIR_<tag> in the reference part (children deleted with it [E])
// =====================================================================
HRESULT HWOStairSddBridge::DeleteByPrefix(HWOStairSddContext &ioCtx, const CATUnicodeString &iPrefix,
                                          const CATUnicodeString &iSetName, int &oDeleted)
{
  oDeleted = 0;
  CATListValCATBaseUnknown_var children;
  if (FAILED(HWOStairSddNav::ListChildren(ioCtx.spRoot, children))) return E_FAIL;
  for (int i = 1; i <= children.Size(); i++)
  {
    CATISddUseProductMember_var spPM = children[i];
    CATISddUseProductPlate_var  spPP = children[i];
    if (!spPM && !spPP) continue;                                             // only stair object types
    if (!StartsWith(SddName(children[i]), iPrefix)) continue;
    if (SUCCEEDED(DeleteEntity(children[i]))) oDeleted++;
  }
  // geometrical set of the reference part                                        [C] CATIPartRequest (v02 helper)
  int nSet = 0;
  if (SUCCEEDED(HWOStairBridge::DeleteSetByName(ioCtx.ref, iSetName, nSet))) oDeleted += nSet;
  return S_OK;
}

// =====================================================================
// Member Pt-Pt (product)                          [C] UC-SMBR "Creating the Member Product with Pt/Pt"
//   CreateProductMember -> GetMember -> SetCategory("Beam") -> SetAutomaticName(FALSE) -> SetName
//   -> SetType(catStrProfilePts) -> SetSectionName -> SetAnchorPoint -> GetAngle / Web / Flange offsets
//   -> CATIStrUseProfilePtPt SetStartPoint / SetEndPoint -> SetMaterial on the PRODUCT
// =====================================================================
HRESULT HWOStairSddBridge::CreateMemberPtPt(HWOStairSddContext &ioCtx, const CATIMmiMechanicalFeature_var &iStart,
                                            const CATIMmiMechanicalFeature_var &iEnd, const HWOStairMemberSpec &iSpec,
                                            HWOStairSddObject &oMember)
{
  oMember = HWOStairSddObject();
  if (!iStart || !iEnd) return E_INVALIDARG;
  CATISddUseProductFactory_var spFact = ioCtx.spRoot;
  CATISddUseProductMember_var spProd;
  ioCtx.warning = "";
  ioCtx.lastStep = CATUnicodeString("CreateProductMember");
  if (!spFact || FAILED(spFact->CreateProductMember(spProd)) || !spProd) return E_FAIL;     // [C] REF / UC-SMBR
  Track(ioCtx, spProd);
  CATISddUseMember_var spMember;
  ioCtx.lastStep = CATUnicodeString("GetMember");
  if (FAILED(spProd->GetMember(spMember)) || !spMember) return E_FAIL;                       // [C]
  oMember.spProduct = spProd; oMember.spFunction = spMember;

  ioCtx.lastStep = CATUnicodeString("SetCategory/SetName (category '") + iSpec.category + "')";
  if (FAILED(CategoryAndName(spMember, iSpec.category, iSpec.name))) return E_FAIL;          // "Beam" [C]

  CATIStrUseProfileType_var spType = spMember;
  ioCtx.lastStep = CATUnicodeString("SetType(catStrProfilePts)");
  if (!spType || FAILED(spType->SetType(catStrProfilePts))) return E_FAIL;                   // [C]

  CATIStrUseSectionMngt_var spSec = spMember;
  if (!spSec) return E_FAIL;
  CATUnicodeString sec = iSpec.sectionName, anchor = iSpec.anchorPoint.GetLengthInChar() ? iSpec.anchorPoint : CATUnicodeString("catStrTopCenter");
  ioCtx.lastStep = CATUnicodeString("SetSectionName('") + sec + "')";
  if (FAILED(spSec->SetSectionName(sec))) return E_FAIL;                                     // DB lookup of the section [C]
  ioCtx.lastStep = CATUnicodeString("SetAnchorPoint('") + anchor + "')";
  if (FAILED(spSec->SetAnchorPoint(anchor))) return E_FAIL;                                  // [C]
  CATICkeParm_var spAngle, spWebOff, spFlgOff;
  ioCtx.lastStep = CATUnicodeString("GetAngle");
  if (FAILED(spSec->GetAngle(spAngle)) || !spAngle) return E_FAIL;                           // [C]
  spAngle->Valuate(iSpec.betaDeg * kPi / 180.0);                                             // [E] MKS angle = radian (UC: Valuate(0))
  if (SUCCEEDED(spSec->GetWebAnchorPointOffset(spWebOff)) && !!spWebOff) spWebOff->Valuate(0.0);      // [C] UC-SMBR
  if (SUCCEEDED(spSec->GetFlangeAnchorPointOffset(spFlgOff)) && !!spFlgOff) spFlgOff->Valuate(0.0);   // [C] UC-SMBR

  // points live in the reference product: contextual version first (point product, member product),
  // UC-SMBR uses the 1-argument version with points of another product -> fallback   [C] both signatures in REF
  CATIStrUseProfilePtPt_var spPts = spMember;
  if (!spPts) return E_FAIL;
  CATIMmiMechanicalFeature_var s = iStart, e = iEnd;
  CATIPLMNavOccurrence_var spPtCtx = ioCtx.spRefOcc, spMbrCtx = spProd;
  ioCtx.lastStep = CATUnicodeString("SetStartPoint");
  if (FAILED(spPts->SetStartPoint(s, spPtCtx, spMbrCtx)) && FAILED(spPts->SetStartPoint(s))) return E_FAIL;
  ioCtx.lastStep = CATUnicodeString("SetEndPoint");
  if (FAILED(spPts->SetEndPoint(e, spPtCtx, spMbrCtx))   && FAILED(spPts->SetEndPoint(e)))   return E_FAIL;

  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATIStrUseMaterialMngt_var spMat = spProd;                                               // on the PRODUCT [C] UC-SMBR
    CATUnicodeString mat = iSpec.material;
    ioCtx.lastStep = CATUnicodeString("SetMaterial('") + mat + "') on member product";
    // v02-R2026x : material not in the catalog -> keep the default material, warn, continue
    if (!spMat || FAILED(spMat->SetMaterial(mat)))
      ioCtx.warning = CATUnicodeString("material '") + mat + "' not found, default material kept";
  }
  ioCtx.lastStep = "";
  return S_OK;
}

// =====================================================================
// Plate (product)              [C] UC-SPLT steps 4-9, contextual support / limits as HWOSfdImport v04 [C] REF
// =====================================================================
HRESULT HWOStairSddBridge::CreatePlate(HWOStairSddContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                                       const CATListValCATIMmiMechanicalFeature_var &iLimits, const HWOStairPanelSpec &iSpec,
                                       HWOStairSddObject &oPlate)
{
  oPlate = HWOStairSddObject();
  if (!iSupport) return E_INVALIDARG;
  CATISddUseProductFactory_var spFact = ioCtx.spRoot;
  CATISddUseProductPlate_var spProd;
  ioCtx.warning = "";
  ioCtx.lastStep = CATUnicodeString("CreateProductPlate");
  if (!spFact || FAILED(spFact->CreateProductPlate(spProd)) || !spProd) return E_FAIL;       // [C]
  Track(ioCtx, spProd);
  CATISddUsePlate_var spPlate;
  ioCtx.lastStep = CATUnicodeString("GetPlate");
  if (FAILED(spProd->GetPlate(spPlate)) || !spPlate) return E_FAIL;                          // [C]
  oPlate.spProduct = spProd; oPlate.spFunction = spPlate;

  CATIStrUsePanelSurf_var          spSurf = spPlate;                                        // [C] UC-SPLT
  CATIStrUsePlateExtrusionMngt_var spExtr = spPlate;
  CATIStrUsePanelLimitMngt_var     spLim  = spPlate;                                        // [D] UC-SPLT code uses a panel-limit handle
  CATIStrUseMaterialMngt_var       spMat  = spProd;                                         // on the PRODUCT [C]
  ioCtx.lastStep = CATUnicodeString("plate interfaces (PanelSurf/PlateExtrusion/PanelLimit/Material)");
  if (!spSurf || !spExtr || !spLim || !spMat) return E_FAIL;

  ioCtx.lastStep = CATUnicodeString("SetCategory/SetName (category '") + iSpec.category + "')";
  if (FAILED(CategoryAndName(spPlate, iSpec.category, iSpec.name))) return E_FAIL;          // UC-SPLT: "Panel" [C]

  // support in the reference product: support + its product + this plate product        [C] REF (3-arg)
  CATBaseUnknown_var spSup = iSupport;
  CATIPLMNavOccurrence_var spSupCtx = ioCtx.spRefOcc, spPlCtx = spProd;
  ioCtx.lastStep = CATUnicodeString("SetSupport");
  if (FAILED(spSurf->SetSupport(spSup, spSupCtx, spPlCtx))) return E_FAIL;
  CATICkeParm_var spSupOff;
  ioCtx.lastStep = CATUnicodeString("GetSupportOffset");
  if (FAILED(spSurf->GetSupportOffset(spSupOff)) || !spSupOff) {                           // [C] UC-SPLT / REF
    if (iSpec.supportOffsetMm != 0.0) return E_FAIL;                                       // v03 needs the offset
  } else spSupOff->Valuate(iSpec.supportOffsetMm / 1000.0);                                // MKS metre; [E] + = along the plane normal

  if (iSpec.material.GetLengthInChar() > 0)
  {
    CATUnicodeString mat = iSpec.material;
    ioCtx.lastStep = CATUnicodeString("SetMaterial('") + mat + "') on plate product";
    // v02-R2026x : material not in the catalog -> keep the default material, warn, continue
    // (before this change the plate stopped here : thickness 1 mm default, no limits)
    if (FAILED(spMat->SetMaterial(mat)))
      ioCtx.warning = CATUnicodeString("material '") + mat + "' not found, default material kept";
  }

  // thickness (MKS: metre) / offset / throw / offset mode                                     [C] UC-SPLT step 7
  CATICkeParm_var spThk, spOff;
  ioCtx.lastStep = CATUnicodeString("GetThickness");
  if (FAILED(spExtr->GetThickness(spThk)) || !spThk) return E_FAIL;
  spThk->Valuate(iSpec.thicknessMm / 1000.0);                                                // UC: Valuate(0.01) = 10 mm
  if (FAILED(spExtr->GetOffset(spOff)) || !spOff) return E_FAIL;
  spOff->Valuate(0.0);                                                                       // molded face on the support plane
  CATStrOrientation thr = iSpec.throwOrientation;
  CATBaseUnknown_var spNoTarget;                                                             // UC: NULL_var target occurrence
  ioCtx.lastStep = CATUnicodeString("SetThrowOrientation");
  if (FAILED(spExtr->SetThrowOrientation(thr, spNoTarget))) return E_FAIL;                   // [E] global orientation honoured
  ioCtx.lastStep = CATUnicodeString("SetOffsetMode");
  if (FAILED(spExtr->SetOffsetMode(catStrPlateOffset))) return E_FAIL;

  // limits : limit + its product + this plate product, orientation after each              [C] REF (v04)
  for (int i = 1; i <= iLimits.Size(); i++)
  {
    CATBaseUnknown_var spL = iLimits[i];
    CATUnicodeString noKey;
    ioCtx.lastStep = CATUnicodeString("SetLimitingObject");
    if (FAILED(spLim->SetLimitingObject(spL, spSupCtx, spPlCtx, noKey, -1))) return E_FAIL;
    ioCtx.lastStep = CATUnicodeString("SetOrientation(limit)");
    if (FAILED(spLim->SetOrientation(StrUnknownOrientation, -1))) return E_FAIL;             // [E] side kept = polygon side
  }
  CATISddUsePanelLimitDetailMngt_var spDetail = spPlate;                                     // [C] UC-SPLT step 9
  if (!!spDetail) spDetail->SetLimitDetailLevel(catSddPanelLimitCoarseLevel);
  return S_OK;
}

// =====================================================================
// CSO : names of the objects along the path of the first selected element   [C] CATCSO / CATPathElement (v01)
// =====================================================================
void HWOStairSddBridge::SelectedObjectNames(CATListValCATUnicodeString &oNames)
{
  oNames.RemoveAll();
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) return;
  CATCSO *pCSO = pEditor->GetCSO();
  if (NULL == pCSO || pCSO->GetSize() < 1) return;
  pCSO->InitElementList();
  CATPathElement *pPath = (CATPathElement *)pCSO->NextElement();                  // [D] CSO elements are CATPathElement
  if (NULL == pPath) return;
  pPath->InitToLeafElement();
  for (CATBaseUnknown *pObj = pPath->NextFatherElement(); pObj; pObj = pPath->NextFatherElement())
  {
    CATBaseUnknown_var spObj = pObj;
    CATUnicodeString n = SddName(spObj);
    if (n.GetLengthInChar() > 0) oNames.Append(n);
  }
}

// =====================================================================
HRESULT HWOStairSddBridge::UpdateAll(HWOStairSddContext &ioCtx)
{
  HRESULT hr = E_FAIL;
  CATTry { hr = HWOStairSddNav::UpdateAll(ioCtx.spRoot); }                         // [C] UC-SGEN sample service
  CATCatch(CATError, pError) { hr = CATReturnError(pError); }
  CATEndTry;
  return hr;
}

// v02-R2026x : remove the product of a member / plate whose creation failed (no half-built objects left)
HRESULT HWOStairSddBridge::DiscardLast(HWOStairSddContext &ioCtx)
{
  int n = ioCtx.createdProducts.Size();
  if (n < 1) return S_FALSE;
  HRESULT hr = DeleteEntity(ioCtx.createdProducts[n]);
  ioCtx.createdProducts.RemovePosition(n);
  return hr;
}

HRESULT HWOStairSddBridge::Rollback(HWOStairSddContext &ioCtx)
{
  HRESULT hr = S_OK;
  for (int i = ioCtx.createdProducts.Size(); i >= 1; i--)                          // reverse creation order
    if (FAILED(DeleteEntity(ioCtx.createdProducts[i]))) hr = S_FALSE;
  ioCtx.createdProducts.RemoveAll();
  HWOStairBridge::Rollback(ioCtx.ref);                                              // reference points / planes / set
  return hr;
}
