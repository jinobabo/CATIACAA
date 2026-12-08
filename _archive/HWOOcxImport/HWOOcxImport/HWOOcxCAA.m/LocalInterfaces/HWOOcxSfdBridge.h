// =====================================================================
// HWOOcxSfdBridge.h  —  HWOOcxImport v02 : copy of HWOStairBridge (HWOStairGen R2026x build, compiled 2026-12-03)
//   renamed + v02 additions : step diagnostics (ioCtx.lastStep), non-blocking material, RollbackFrom, NameOf for sets
//   original header text follows (R2026x CAA, SFD = Structure Functional Design)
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
#ifndef HWOOcxSfdBridge_H
#define HWOOcxSfdBridge_H

#include "CATUnicodeString.h"
#include "CATIMmiMechanicalFeature.h"          // CATMecModLiveUseItf
#include "CATIMmiPrtContainer.h"               // CATMecModUseItf
#include "CATISfdUsePart.h"                    // CATStrUseItf
#include "CATIGSMUseFactory.h"                 // CATGSMUseItf
#include "CATICkeParmFactory.h"                // KnowledgeItf
#include "CATStrUseOrientation.h"              // CATStrOrientation
#include "CATLISTV_CATBaseUnknown.h"
#include "CATLISTV_CATIMmiMechanicalFeature.h"   // CATMecModLiveUseItf (R2026x)

struct HWOOcxSfdContext
{
  CATIMmiMechanicalFeature_var spPart;        // MechanicalPart (UI-active SFD 3D part)
  CATIMmiPrtContainer_var      spContainer;
  CATISfdUsePart_var           spSfdPart;
  CATIGSMUseFactory_var        spGSMFactory;
  CATICkeParmFactory_var       spParmFactory;
  CATListValCATBaseUnknown_var created;       // for rollback
  CATUnicodeString             lastStep;      // v02 : last CAA call of CreatePanel / CreateContourSketch (diagnostic)
  CATUnicodeString             lastWarn;      // v02 : non-blocking problem (e.g. material name not found)
};

struct HWOOcxSfdMemberSpec
{
  CATUnicodeString name, sectionName, anchorPoint, material, category;
  double betaDeg;
  HWOOcxSfdMemberSpec() : category("Beam"), betaDeg(0.0) {}      // "Beam" = UC-MBR category [C]
};

struct HWOOcxSfdPanelSpec
{
  CATUnicodeString  name, material, category;
  double            thicknessMm;
  CATStrOrientation throwOrientation;
  double            supportOffsetMm;          // v03 : offset of the molded surface from the (shared) support plane
  HWOOcxSfdPanelSpec() : category("SldPanel"), thicknessMm(2.3), throwOrientation(StrUnknownOrientation), supportOffsetMm(0.0) {}
};

class HWOOcxSfdBridge
{
public:
  // UI-active SFD part -> container, factories                                  [C] UC-UIA
  static HRESULT InitFromActivePart(HWOOcxSfdContext &ioCtx, CATUnicodeString &oMsg);
  // v02 : any 3D part (no SFD discipline check) -> container, GSD / Knowledge factories.
  //       Used by the SDD path for the reference-geometry part.                       [C] same calls as InitFromActivePart
  static HRESULT InitFromPart(HWOOcxSfdContext &ioCtx, const CATIMmiMechanicalFeature_var &iPart, CATUnicodeString &oMsg);
  // v02 : name of a feature / product (CATIStrUseCategoryMngt name is not readable -> alias)  [E] alias == SetName value
  static CATUnicodeString NameOfObject(const CATBaseUnknown_var &iObj);
  // v02 : geometrical sets of the part named iSetName deleted (with their content [E])
  //       CATIPartRequest::GetSurfBodies("", list) lists the geometrical sets          [C] REF (v05 SFD import)
  static HRESULT DeleteSetByName(HWOOcxSfdContext &ioCtx, const CATUnicodeString &iSetName, int &oDeleted);

  // geometrical set under iFather (part or another set)                          [C] CATIMmiUseSetFactory
  static HRESULT CreateSet(HWOOcxSfdContext &ioCtx, const CATIMmiMechanicalFeature_var &iFather,
                           const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSet);

  // regeneration : every SFD member / panel whose name starts with iPrefix,
  // their geometrical-set fathers, deleted (members, panels, then sets)
  static HRESULT DeleteByPrefix(HWOOcxSfdContext &ioCtx, const CATUnicodeString &iPrefix,
                                const CATUnicodeString &iSetName, int &oDeleted);

  // absolute point / plane (parametric: knowledge length / real parameters)      [C] REF CATIGSMUseFactory
  static HRESULT CreatePoint(HWOOcxSfdContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                             const double iMm[3], const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPoint);
  static HRESULT CreatePlane(HWOOcxSfdContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                             double iA, double iB, double iC, double iDmm,
                             const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPlane);

  // SFD Member Point-Point                                                         [C] UC-MBR
  static HRESULT CreateMemberPtPt(HWOOcxSfdContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                                  const CATIMmiMechanicalFeature_var &iStart, const CATIMmiMechanicalFeature_var &iEnd,
                                  const HWOOcxSfdMemberSpec &iSpec, CATBaseUnknown_var &oMember);

  // SFD Panel on a support plane limited by planes + plate generation              [C] UC-PNL
  static HRESULT CreatePanel(HWOOcxSfdContext &ioCtx, const CATIMmiMechanicalFeature_var &iDest,
                             const CATIMmiMechanicalFeature_var &iSupport,
                             const CATListValCATIMmiMechanicalFeature_var &iLimits,
                             const HWOOcxSfdPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel);

  // stair spec text as a knowledge string parameter aggregated under iOwner (the stair set, so it is
  // deleted with the stair at regeneration)  [C] CreateString + AppendElement, [E] set implements CATIParmPublisher
  static HRESULT PublishSpec(HWOOcxSfdContext &ioCtx, const CATBaseUnknown_var &iOwner,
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
  static HRESULT CreateContourSketch(HWOOcxSfdContext &ioCtx, const CATIMmiMechanicalFeature_var &iSet,
                                     const CATIMmiMechanicalFeature_var &iSupport,
                                     const double *iXYZ, int iNbPoints, const CATUnicodeString &iName,
                                     CATIMmiMechanicalFeature_var &oSketch, CATUnicodeString *oStep = NULL,
                                     const int *iLoopSizes = NULL, int iNbLoops = 0);   // v04: loops = outer + openings (NULL = one loop)
  // v05 : SFD Opening on a Panel from a closed contour sketch (R2026x refman, CATStrUseItf):
  //   [C] CATIStrUseOpeningMngt::AddOpening(CATIMmiMechanicalFeature_var&, CATStrOpeningCreationMode&)  (implemented by SFD Panel)
  //   mode 1 = catStrOpeningOutputProfile : CATIStrUseOpeningOutputProfile SetOutputProfile(sketch) / SetDirection(support plane)
  //            / SetLimitMode(catStrOpeningLimitsThrough)
  //   mode 2 = catStrOpening3DObject      : CATIStrUseOpening3DObject::SetIntersectingElement(sketch, NULL_var, NULL_var)
  //   both   : CATIStrUseOpeningExtrusionMngt::SetExtrusionMode(catStrOpeningExtrusionNormal)  [E] non-blocking
  //   iMode 0 = try 1, then 2 (failed opening removed by CATIStrUseOpeningMngt::RemoveOpening). oUsed = mode that worked.
  static HRESULT CreatePlateOpening(HWOOcxSfdContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                    const CATIMmiMechanicalFeature_var &iSupport, const CATIMmiMechanicalFeature_var &iSketch,
                                    int iMode, int &oUsed, CATUnicodeString &oStep);
  static HRESULT Update(HWOOcxSfdContext &ioCtx, const CATBaseUnknown_var &iObject);
  static HRESULT Rollback(HWOOcxSfdContext &ioCtx);
  // v02 : delete what was created after ioCtx.created[iFrom] (one failed plate), reverse order
  static HRESULT RollbackFrom(HWOOcxSfdContext &ioCtx, int iFrom);
};
#endif
