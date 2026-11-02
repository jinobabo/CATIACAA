// HWOStairSddNav.cpp  —  v02 (see header; identical to HWOSfdImport v04 HWOSddNav.cpp)
#include "HWOStairSddNav.h"
#include "CATFrmEditor.h"                      // CATAfrFoundation
#include "CATPathElement.h"                    // CATVisItf
#include "CATListPtrCATIPLMNavOccurrence.h"    // [E] header name of CATListPtrCATIPLMNavOccurrence (used in UC CreateStiffener)

#ifndef HWO_NO_CAASDD_SAMPLES
#include "CAASddNavigationServices.h"          // CAADoc\CAAStructureDetDesign.edu  (sample)  [E] module/header location
#include "CAASddModelServices.h"
#endif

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
#ifndef HWO_NO_CAASDD_SAMPLES
  return CAASddNavigationServices::FindProductFromTitle(iOrigin, iTitle, oFound);
#else
  (void)iOrigin; (void)iTitle; return E_NOTIMPL;                  // replace with own navigation code
#endif
}

HRESULT HWOStairSddNav::GetMechanicalPart(const CATIPLMNavOccurrence_var &iOcc, CATIMmiMechanicalFeature_var &oPart)
{
  oPart = NULL_var;
#ifndef HWO_NO_CAASDD_SAMPLES
  return CAASddNavigationServices::GetMechanicalPartFromProduct(iOcc, oPart);
#else
  (void)iOcc; return E_NOTIMPL;
#endif
}

HRESULT HWOStairSddNav::UpdateAll(const CATIPLMNavOccurrence_var &iRoot)
{
#ifndef HWO_NO_CAASDD_SAMPLES
  return CAASddModelServices::UpdateAll(iRoot);
#else
  (void)iRoot; return E_NOTIMPL;
#endif
}
