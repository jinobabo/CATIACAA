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
#include "CATLISTV_CATIMmiMechanicalFeature.h"   // CATMecModLiveUseItf (R2026x)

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
  double            supportOffsetMm;          // v03 : offset of the molded surface from the (shared) support plane
  HWOStairPanelSpec() : category("SldPanel"), thicknessMm(2.3), throwOrientation(StrUnknownOrientation), supportOffsetMm(0.0) {}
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

  // v04 : closed planar contour (one sketch) drawn ON the plate support, used as the single limit of an SDD plate.
  //   iSupport : support plane feature of the plate -> the sketch is created on it (sketch support = plate support)
  //   iXYZ     : 3 x n absolute coordinates (mm) of the polygon vertices; they are expressed (and projected)
  //              in the sketch's own axis read back with GetAxisData
  //   oStep    : optional, name of the call that failed (diagnostic)
  //   [C] CATISktUseSketchFactory::CreateSketch(CATBaseUnknown_var& support, int)  (L1Class R2026x)
  //   [C] CATISktUseSketch::GetAxisData(oRootPoint, oHAxis, oVAxis) "Returns the position of the sketch in space"
  //   [C] CATISktUseSketchEditor Open/CloseEdition, CATISktUse2DWFFactory::CreatePoint / CreateLine,
  //       CATISktUse2DCurve::SetStartPoint / SetEndPoint (UC CAASkiBasicGeometries)
  //   [C] CATIStrUsePanelLimitMngt : "A limit can be a curve / surface"  [E] one closed curve = whole boundary
  static HRESULT CreateContourSketch(HWOStairContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                                     const CATIMmiMechanicalFeature_var &iSupport,
                                     const double *iXYZ, int iNbPoints, const CATUnicodeString &iName,
                                     CATIMmiMechanicalFeature_var &oSketch, CATUnicodeString *oStep = NULL);
  static HRESULT Update(HWOStairContext &ioCtx, const CATBaseUnknown_var &iObject);
  static HRESULT Rollback(HWOStairContext &ioCtx);
};
#endif
