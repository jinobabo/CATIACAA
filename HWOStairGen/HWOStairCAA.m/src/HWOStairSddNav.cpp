// HWOStairSddNav.cpp  —  v02 (see header; identical to HWOSfdImport v04 HWOSddNav.cpp)
#include "HWOStairSddNav.h"
#include "CATFrmEditor.h"                      // CATAfrFoundation
#include "CATPathElement.h"                    // CATVisItf
#include "CATListPtrCATIPLMNavOccurrence.h"    // [E] header name of CATListPtrCATIPLMNavOccurrence (used in UC CreateStiffener)

// v02-R2026x : the CAADoc sample services (CAASddServices.m, PrivateInterfaces) cannot be used from
// another framework -> same logic implemented here (CAASddNavigationServices / CAASddModelServices).
#include "CATIPLMNavReference.h"
#include "CATIPLMNavRepInstance.h"
#include "CATIPLMNavRepReference.h"
#include "CATIPLMRepInstances.h"
#include "CATIPrdIterator.h"
#include "CATIPsiRepresentationLoadMode.h"
#include "CATIMmiPrtContainer.h"
#include "CATICkeObject.h"
#include "CATCkeObjectAttrReadServices.h"
#include "CATIPLMUpdateEngine.h"
#include "CATPLMUpdateFactory.h"

static CATUnicodeString HWOProductReferenceTitle(const CATIPLMNavOccurrence_var &iOcc)
{
  CATUnicodeString result;
  CATICkeObject_var spCke;
  if (!!iOcc)
  {
    CATIPLMNavReference *piRef = NULL;
    if (SUCCEEDED(iOcc->GetRelatedReference(piRef)) && piRef) spCke = piRef;
    if (piRef) { piRef->Release(); piRef = NULL; }
  }
  if (!!spCke) CATCkeObjectAttrReadServices::GetValueAsString(spCke, "V_Name", result);
  return result;
}

HRESULT HWOStairSddNav::GetActiveRootProduct(CATIPLMNavOccurrence_var &oRoot, CATUnicodeString &oMsg)
{
  oRoot = NULL_var;
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) { oMsg = "No current editor"; return E_FAIL; }
  CATPathElement path = pEditor->GetUIActiveObject();
  path.InitToLeafElement();
  CATBaseUnknown *pElt = NULL;
  while (NULL != (pElt = path.NextFatherElement()))               // walk to the top: keep the outer-most occurrence [E]
  {
    CATIPLMNavOccurrence_var spOcc = pElt;
    if (!!spOcc) oRoot = spOcc;
  }
  if (!oRoot) { oMsg = "No product occurrence in the UI-active path (open the SDD assembly)"; return E_FAIL; }
  return S_OK;
}

HRESULT HWOStairSddNav::ListChildren(const CATIPLMNavOccurrence_var &iFather, CATListValCATBaseUnknown_var &oChildren)
{
  oChildren.RemoveAll();
  if (!iFather) return E_INVALIDARG;
  CATListPtrCATIPLMNavOccurrence children;
  if (FAILED(iFather->ListChildren(children))) return E_FAIL;     // [C] UC CreateStiffener / CreateEndcut
  for (int i = 1; i <= children.Size(); i++)
  {
    CATIPLMNavOccurrence *&p = children[i];
    if (p) { oChildren.Append(CATBaseUnknown_var(p)); p->Release(); p = NULL; }   // UC: release every pointer
  }
  return S_OK;
}

HRESULT HWOStairSddNav::FindProductFromTitle(const CATIPLMNavOccurrence_var &iOrigin, const CATUnicodeString &iTitle,
                                        CATIPLMNavOccurrence_var &oFound)
{
  oFound = NULL_var;
  if (!iOrigin) return E_INVALIDARG;
  if (HWOProductReferenceTitle(iOrigin).Compare(iTitle) == 2) { oFound = iOrigin; return S_OK; }
  CATListPtrCATIPLMNavOccurrence children;
  iOrigin->ListChildren(children);
  for (int i = 1; i <= children.Size(); i++)
  {
    CATIPLMNavOccurrence *&pChild = children[i];
    if (!oFound && pChild) FindProductFromTitle(pChild, iTitle, oFound);
    if (pChild) { pChild->Release(); pChild = NULL; }
  }
  return (!oFound) ? S_FALSE : S_OK;
}

HRESULT HWOStairSddNav::GetMechanicalPart(const CATIPLMNavOccurrence_var &iOcc, CATIMmiMechanicalFeature_var &oPart)
{
  oPart = NULL_var;
  if (!iOcc) return E_INVALIDARG;
  CATIPLMRepInstances_var spRef;
  CATIPLMNavReference *piRef = NULL;
  if (SUCCEEDED(iOcc->GetRelatedReference(piRef)) && piRef) spRef = piRef;
  if (piRef) { piRef->Release(); piRef = NULL; }
  if (!spRef) return E_FAIL;

  CATIMmiMechanicalFeature_var spPart;
  CATIPrdIterator *piIt = NULL;
  if (SUCCEEDED(spRef->Iterator(piIt)) && piIt)
  {
    CATBaseUnknown_var spNext;
    while (!spPart && SUCCEEDED(piIt->Next(spNext)))
    {
      CATIPLMNavRepInstance_var spRepInst = spNext;
      if (!spRepInst) continue;
      CATIPLMNavRepReference_var spRepRef;
      CATIPsiRepresentationLoadMode_var spLoad;
      CATIPLMNavRepReference *piRepRef = NULL;
      if (SUCCEEDED(spRepInst->GetRepReferenceInstanceOf(piRepRef)) && !!(spLoad = piRepRef))
        spLoad->ChangeLoadingMode(CATIPsiRepresentationLoadMode::EditMode);
      spRepRef = piRepRef;
      if (piRepRef) { piRepRef->Release(); piRepRef = NULL; }
      if (!spRepRef) continue;
      CATIMmiPrtContainer *piCont = NULL;
      if (SUCCEEDED(spRepRef->RetrieveApplicativeContainer("CATPrtCont", IID_CATIMmiPrtContainer, (void **)&piCont)))
        piCont->GetMechanicalPart(spPart);
      if (piCont) { piCont->Release(); piCont = NULL; }
    }
  }
  if (piIt) { piIt->Release(); piIt = NULL; }
  if (!spPart) return E_FAIL;
  oPart = spPart;
  return S_OK;
}

HRESULT HWOStairSddNav::UpdateAll(const CATIPLMNavOccurrence_var &iRoot)
{
  if (!iRoot) return E_INVALIDARG;
  CATIPLMNavReference_var spRootRef;
  CATIPLMNavReference *piRef = NULL;
  if (SUCCEEDED(iRoot->GetRelatedReference(piRef)) && piRef) spRootRef = piRef;
  if (piRef) { piRef->Release(); piRef = NULL; }
  if (!spRootRef) return E_FAIL;
  CATBaseUnknown_var spActor = spRootRef;

  HRESULT rc = E_FAIL;
  CATIPLMUpdateEngine *piEngine = NULL;
  if (SUCCEEDED(CATPLMUpdateFactory::InstantiateUpdateEngine(piEngine)) && piEngine)
  {
    CATIPLMUpdateEngine::CATPLMUpdateStatus status = CATIPLMUpdateEngine::Status_UndefinedStatus;
    if (SUCCEEDED(piEngine->Init(spActor)) && SUCCEEDED(piEngine->GetGlobalPLMStatus(status)))
    {
      switch (status)
      {
        case CATIPLMUpdateEngine::Status_UpToDate:
        case CATIPLMUpdateEngine::Status_UpToDateWithWarnings:
          rc = S_OK; break;
        case CATIPLMUpdateEngine::Status_OutOfDate:
        case CATIPLMUpdateEngine::Status_OutOfDateDateWithWarnings:
          rc = piEngine->GlobalPLMUpdate(); break;
        default:
          rc = E_FAIL; break;
      }
    }
  }
  if (piEngine) { piEngine->Release(); piEngine = NULL; }
  return rc;
}
