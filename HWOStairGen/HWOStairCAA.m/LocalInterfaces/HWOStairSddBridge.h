// =====================================================================
// HWOStairSddBridge.h  —  v02  (R2026x CAA, SDD = Structure Detail Design)
//   Same stair, but every member / plate is an SDD PRODUCT under the root assembly:
//     Member : CATISddUseProductFactory::CreateProductMember -> CATISddUseProductMember::GetMember
//              -> category "Beam", name, CATIStrUseProfileType(catStrProfilePts), section, anchor, angle,
//                 web / flange anchor offsets, CATIStrUseProfilePtPt start / end point, material on the PRODUCT
//     Plate  : CATISddUseProductFactory::CreateProductPlate  -> CATISddUseProductPlate::GetPlate
//              -> category, name, support (3-arg, contexts), support offset, material on the PRODUCT,
//                 thickness / offset / throw / offset mode, limits (5-arg, contexts), limit detail level
//   Reference points / planes : GSD features in a 3D shape product (title option, default
//   "HWO_SDD_Ref"; if not found, the root product's own 3D part as in UC-SPLT), inside the
//   geometrical set HWO_STAIR_<tag>.
//
//   Doc refs (Source/win_b64.doc, R2026x) :
//     UC-SMBR = English/CAASddDetDesign/CAASddUcCreateMember.htm   (Member Pt-Pt, product level)
//     UC-SPLT = English/CAASddDetDesign/CAASddUcCreatePlate.htm    (Plate product)
//     UC-SGEN = English/CAASddDetDesign/CAASddGeneralities.htm     (root, navigation, UpdateAll)
//     REF     = generated/refman/CATStrUseItf/interface_CATISddUseProductFactory_39004.htm (CreateProductMember / Plate)
//               interface_CATISddUseProductMember_36032.htm (GetMember)
//     HWOSfdImport v04 HWOSddApiBridge (contextual support / limits, transaction, root of the editor)
//   Evidence tags in the .cpp :  [C] Confirmed  [D] Derived  [E] Estimate (verify at first run)
// =====================================================================
#ifndef HWOStairSddBridge_H
#define HWOStairSddBridge_H

#include "HWOStairBridge.h"                    // HWOStairContext (GSD on the reference part), member / panel specs
#include "CATIPLMNavOccurrence.h"              // CATPLMComponentInterfaces
#include "CATLISTV_CATBaseUnknown.h"
#include "CATListOfCATUnicodeString.h"           // CATListValCATUnicodeString

// an SDD object : product occurrence + its geometric function (member / plate)
struct HWOStairSddObject
{
  CATIPLMNavOccurrence_var spProduct;
  CATBaseUnknown_var       spFunction;
  int IsValid() const { return !!spProduct && !!spFunction; }
};

struct HWOStairSddContext
{
  CATIPLMNavOccurrence_var     spRoot;          // root product occurrence (SDD assembly)
  CATIPLMNavOccurrence_var     spRefOcc;        // product holding the reference points / planes
  HWOStairContext              ref;             // GSD + Knowledge factories on that product's 3D part
  CATUnicodeString             refTitle;
  CATListValCATBaseUnknown_var createdProducts; // rollback
  CATUnicodeString             warning;         // v02-R2026x : non-fatal problem of the last object (material ...)
  CATUnicodeString             lastStep;        // v02-R2026x : step that failed (diagnostics in the result window)
};

class HWOStairSddBridge
{
public:
  // root of the current editor, reference product (title, else root), its 3D part           [C]/[E] see .cpp
  static HRESULT Init(HWOStairSddContext &ioCtx, const CATUnicodeString &iRefProductTitle, CATUnicodeString &oMsg);

  // regeneration : SDD member / plate products below the root whose name starts with iPrefix,
  // plus the geometrical set iSetName of the reference part                                  [C] calls / [E] naming
  static HRESULT DeleteByPrefix(HWOStairSddContext &ioCtx, const CATUnicodeString &iPrefix,
                                const CATUnicodeString &iSetName, int &oDeleted);

  // SDD Member Pt-Pt (points live in the reference product)                                 [C] UC-SMBR
  static HRESULT CreateMemberPtPt(HWOStairSddContext &ioCtx, const CATIMmiMechanicalFeature_var &iStart,
                                  const CATIMmiMechanicalFeature_var &iEnd, const HWOStairMemberSpec &iSpec,
                                  HWOStairSddObject &oMember);

  // SDD Plate on a support plane limited by planes (all in the reference product)           [C] UC-SPLT + REF
  static HRESULT CreatePlate(HWOStairSddContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                             const CATListValCATIMmiMechanicalFeature_var &iLimits, const HWOStairPanelSpec &iSpec,
                             HWOStairSddObject &oPlate);

  // names along the path of the first selected object (edit mode : the command finds the tag)  [C] CATCSO
  static void SelectedObjectNames(CATListValCATUnicodeString &oNames);

  static HRESULT UpdateAll(HWOStairSddContext &ioCtx);                                          // [C] UC-SGEN service
  static HRESULT Rollback(HWOStairSddContext &ioCtx);
  static HRESULT DiscardLast(HWOStairSddContext &ioCtx);                                        // v02-R2026x
};
#endif
