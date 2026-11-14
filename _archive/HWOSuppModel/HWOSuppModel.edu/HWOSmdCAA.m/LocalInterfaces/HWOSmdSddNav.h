// =====================================================================
// HWOSmdSddNav.h  —  OUT-224 v01 product-structure helpers (copied from HWOStairGen v02 HWOStairSddNav)
//
//   The SDD Use Cases (CAASddDetDesign) navigate the product model with
//   sample services of the CAADoc framework CAAStructureDetDesign.edu:
//     CAASddNavigationServices::FindProductFromTitle / GetMechanicalPartFromProduct
//     CAASddModelServices::UpdateAll                         [C] CAASddGeneralities.htm
//   These are SAMPLE classes (not public API). This wrapper isolates them so they
//   can be replaced by own code (copy the sample sources into this framework).
//   Build switch: HWO_USE_CAASDD_SAMPLES (default on, see Imakefile.mk)
// =====================================================================
#ifndef HWOSmdSddNav_H
#define HWOSmdSddNav_H

#include "CATUnicodeString.h"
#include "CATIPLMNavOccurrence.h"              // CATPLMComponentInterfaces
#include "CATIMmiMechanicalFeature.h"
#include "CATLISTV_CATBaseUnknown.h"

class HWOSmdSddNav
{
public:
  // root product occurrence of the current editor (top-most CATIPLMNavOccurrence of the UI-active path)  [E]
  static HRESULT GetActiveRootProduct(CATIPLMNavOccurrence_var &oRoot, CATUnicodeString &oMsg);
  // direct children occurrences of iFather (CATIPLMNavOccurrence::ListChildren)          [C] UC usage
  static HRESULT ListChildren(const CATIPLMNavOccurrence_var &iFather, CATListValCATBaseUnknown_var &oChildren);
  // product by title, anywhere below iOrigin                                           [C] sample service
  static HRESULT FindProductFromTitle(const CATIPLMNavOccurrence_var &iOrigin, const CATUnicodeString &iTitle,
                                      CATIPLMNavOccurrence_var &oFound);
  // MechanicalPart of the 3D shape representation of a product occurrence             [C] sample service
  static HRESULT GetMechanicalPart(const CATIPLMNavOccurrence_var &iOcc, CATIMmiMechanicalFeature_var &oPart);
  // update all SDD products below the root                                             [C] sample service
  static HRESULT UpdateAll(const CATIPLMNavOccurrence_var &iRoot);
};
#endif
