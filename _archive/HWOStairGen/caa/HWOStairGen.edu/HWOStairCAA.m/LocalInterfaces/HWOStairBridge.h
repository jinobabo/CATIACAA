// =====================================================================
// HWOStairBridge.h  —  v02  (R2026x CAA, SFD = Structure Functional Design)
//   Thin layer over the published CAA interfaces used by the stair builder.
//   Patterns reused from HWOSfdImport v05.1 (HWOSfdApiBridge, same evidence tags).
//
// Evidence tags in the .cpp :  [C] Confirmed  [D] Derived  [E] Estimate (verify at build/run)
// Doc refs (Source/win_b64.doc):
//   UC-MBR = English/CAASfdFuncDesign/CAASfdUcCreateMember.htm      (Member Point-Point)
//   UC-PNL = English/CAASfdFuncDesign/CAASfdUcCreatePanel.htm       (Panel, limits, plates)
//   UC-UIA = CAAMmrMecMod/CAAMmrUcGetUIActiveObjectCmd.htm
//   REF    = generated/refman/L1Class.txt (signatures)
// =====================================================================
#ifndef HWOStairBridge_H
#define HWOStairBridge_H

#include "CATUnicodeString.h"
#include "CATIMmiMechanicalFeature.h"          // CATMecModLiveUseItf
#include "CATIMmiPrtContainer.h"               // CATMecModUseItf
#include "CATISfdUsePart.h"                    // CATStrUseItf
#include "CATIGSMUseFactory.h"                 // CATGSMUseItf
#include "CATICkeParmFactory.h"                // KnowledgeItf
#include "CATStrUseOrientation.h"              // CATStrOrientation
#include "CATLISTV_CATBaseUnknown.h"
#include "CATListOfCATIMmiMechanicalFeature.h" // [E] header name of CATLISTV(CATIMmiMechanicalFeature_var)

struct HWOStairContext
{
  CATIMmiMechanicalFeature_var spPart;        // MechanicalPart (UI-active SFD 3D part)
  CATIMmiPrtContainer_var      spContainer;
  CATISfdUsePart_var           spSfdPart;
  CATIGSMUseFactory_var        spGSMFactory;
  CATICkeParmFactory_var       spParmFactory;
  CATListValCATBaseUnknown_var created;       // for rollback
};

struct HWOStairMemberSpec
{
  CATUnicodeString name, sectionName, anchorPoint, material, category;
  double betaDeg;
  HWOStairMemberSpec() : category("Beam"), betaDeg(0.0) {}      // "Beam" = UC-MBR category [C]
};

struct HWOStairPanelSpec
{
  CATUnicodeString  name, material, category;
  double            thicknessMm;
  CATStrOrientation throwOrientation;
  HWOStairPanelSpec() : category("SldPanel"), thicknessMm(2.3), throwOrientation(StrUnknownOrientation) {}
};

class HWOStairBridge
{
public:
  // UI-active SFD part -> container, factories                                  [C] UC-UIA
  static HRESULT InitFromActivePart(HWOStairContext &ioCtx, CATUnicodeString &oMsg);
  // v02 : any 3D part (no SFD discipline check) -> container, GSD / Knowledge factories.
  //       Used by the SDD path for the reference-geometry part.                       [C] same calls as InitFromActivePart
  static HRESULT InitFromPart(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iPart, CATUnicodeString &oMsg);
  // v02 : name of a feature / product (CATIStrUseCategoryMngt name is not readable -> alias)  [E] alias == SetName value
  static CATUnicodeString NameOfObject(const CATBaseUnknown_var &iObj);
  // v02 : geometrical sets of the part named iSetName deleted (with their content [E])
  //       CATIPartRequest::GetSurfBodies("", list) lists the geometrical sets          [C] REF (v05 SFD import)
  static HRESULT DeleteSetByName(HWOStairContext &ioCtx, const CATUnicodeString &iSetName, int &oDeleted);

  // geometrical set under iFather (part or another set)                          [C] CATIMmiUseSetFactory
  static HRESULT CreateSet(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iFather,
                           const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSet);

  // regeneration : every SFD member / panel whose name starts with iPrefix,
  // their geometrical-set fathers, deleted (members, panels, then sets)
  static HRESULT DeleteByPrefix(HWOStairContext &ioCtx, const CATUnicodeString &iPrefix,
                                const CATUnicodeString &iSetName, int &oDeleted);

  // absolute point / plane (parametric: knowledge length / real parameters)      [C] REF CATIGSMUseFactory
  static HRESULT CreatePoint(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                             const double iMm[3], const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPoint);
  static HRESULT CreatePlane(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                             double iA, double iB, double iC, double iDmm,
                             const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPlane);

  // SFD Member Point-Point                                                         [C] UC-MBR
  static HRESULT CreateMemberPtPt(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                                  const CATIMmiMechanicalFeature_var &iStart, const CATIMmiMechanicalFeature_var &iEnd,
                                  const HWOStairMemberSpec &iSpec, CATBaseUnknown_var &oMember);

  // SFD Panel on a support plane limited by planes + plate generation              [C] UC-PNL
  static HRESULT CreatePanel(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iDest,
                             const CATIMmiMechanicalFeature_var &iSupport,
                             const CATListValCATIMmiMechanicalFeature_var &iLimits,
                             const HWOStairPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel);

  // stair spec text as a knowledge string parameter aggregated under iOwner (the stair set, so it is
  // deleted with the stair at regeneration)  [C] CreateString + AppendElement, [E] set implements CATIParmPublisher
  static HRESULT PublishSpec(HWOStairContext &ioCtx, const CATBaseUnknown_var &iOwner,
                             const CATUnicodeString &iName, const CATUnicodeString &iText);

  // tag of the stair the user selected before launching the command (CSO), "" if none
  static CATUnicodeString SelectedStairTag();

  static HRESULT Update(HWOStairContext &ioCtx, const CATBaseUnknown_var &iObject);
  static HRESULT Rollback(HWOStairContext &ioCtx);
};
#endif
