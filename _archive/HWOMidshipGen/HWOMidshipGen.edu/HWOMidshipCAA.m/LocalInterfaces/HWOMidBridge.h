// =====================================================================
// HWOMidBridge.h  -  v01 (R2026x CAA, SFD = Structure Functional Design)
//   Thin layer over the published CAA interfaces used by the midship builder.
//   Call patterns reused from HWOStairGen v02 (HWOStairBridge) and HWOSchemeImport v01
//   (HWOSfdApiBridge v05.1 / HWOSchApiBridge); new in v01: GSD cylinder (bilge support),
//   closed polyline as panel limit, centred plate offset.
//
// Evidence tags in the .cpp :  [C] Confirmed in Source/win_b64.doc  [D] Derived  [E] Estimate (check at first run)
//   UC-PNL CAASfdFuncDesign/CAASfdUcCreatePanel.htm    UC-STF CAASfdUcCreateStiffener.htm / CAASfdUcEditStiffener.htm
//   UC-UIA CAAMmrMecMod/CAAMmrUcGetUIActiveObjectCmd.htm
//   REF    generated/refman/L1Class.txt, CATGSMUseItf/interface_CATIGSMUseFactory_23619.htm (CreateCylinder,
//          CreateDirection, CreatePolyline), CATStrUseItf/interface_CATIStrUse*.htm
// =====================================================================
#ifndef HWOMidBridge_H
#define HWOMidBridge_H

#include "CATUnicodeString.h"
#include "CATIMmiMechanicalFeature.h"          // CATMecModLiveUseItf
#include "CATIMmiPrtContainer.h"               // CATMecModUseItf
#include "CATISfdUsePart.h"                    // CATStrUseItf
#include "CATIGSMUseFactory.h"                 // CATGSMUseItf
#include "CATICkeParmFactory.h"                // KnowledgeItf
#include "CATStrUseOrientation.h"              // CATStrOrientation
#include "CATLISTV_CATBaseUnknown.h"
#include "CATListOfCATIMmiMechanicalFeature.h" // [E] header name of CATLISTV(CATIMmiMechanicalFeature_var)
#include "CATListOfCATUnicodeString.h"
#include <string>
#include <vector>

struct HWOMidContext
{
  CATIMmiMechanicalFeature_var spPart;          // MechanicalPart (UI-active SFD 3D part)
  CATIMmiPrtContainer_var      spContainer;
  CATISfdUsePart_var           spSfdPart;
  CATIGSMUseFactory_var        spGSMFactory;
  CATICkeParmFactory_var       spParmFactory;
  CATIMmiMechanicalFeature_var spRefSet;        // HWO_MID_<tag> geometrical set (planes, cylinder, contours)
  CATListValCATBaseUnknown_var created;         // for optional rollback
  int explicitPoints;                           // contour points : 0 parametric (lengths in m, [C] units) | 1 explicit mm | 2 explicit m  [E]
  HWOMidContext() : explicitPoints(0) {}
};

struct HWOMidPanelSpec
{
  CATUnicodeString  name, material, category;
  double            thicknessMm;
  CATStrOrientation throwOrientation;           // StrSame / StrInvert (relative to the support normal) / StrUnknown
  int               centred;                    // 1 -> catStrPlateCenter
  int               concave;                    // CreatePanel iConcaveMode
  HWOMidPanelSpec() : category("SldPanel"), thicknessMm(10.0), throwOrientation(StrUnknownOrientation), centred(0), concave(0) {}
};

struct HWOMidStiffSpec
{
  CATUnicodeString  name, section, material, category, anchor;
  CATStrOrientation web, flange;
  HWOMidStiffSpec() : anchor("catStrWebCenter"), web(StrUnknownOrientation), flange(StrUnknownOrientation) {}
};

class HWOMidBridge
{
public:
  // UI-active SFD part -> container, factories                                      [C] UC-UIA
  static HRESULT InitFromActivePart(HWOMidContext &ioCtx, CATUnicodeString &oMsg);
  static CATUnicodeString NameOfObject(const CATBaseUnknown_var &iObj);
  static CATStrOrientation Orientation(const std::string &iName);      // Xp..Zm -> StrGlobalOrientation_*, "" -> Unknown

  // geometrical set under the part                                                 [C] CATIMmiUseSetFactory
  static HRESULT CreateSet(HWOMidContext &ioCtx, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSet);
  // regeneration : SFD panels named <prefix>* (their stiffeners / openings / plates go with them [E]) and the
  // geometrical sets named iSetName                                                [C] GetPanels, CanDelete / Delete
  static HRESULT DeletePrevious(HWOMidContext &ioCtx, const CATUnicodeString &iPrefix, const CATUnicodeString &iSetName, int &oDeleted);

  // reference geometry (all in the reference set)
  static HRESULT CreatePlane(HWOMidContext &ioCtx, double iA, double iB, double iC, double iDmm,
                             const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPlane);
  static HRESULT CreateCylinder(HWOMidContext &ioCtx, const double iCenterMm[3], const double iAxis[3], double iRadiusMm,
                                double iLen1Mm, double iLen2Mm, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oCyl);
  static HRESULT CreateClosedPolyline(HWOMidContext &ioCtx, const std::vector<double> &iXyzMm, const CATUnicodeString &iName,
                                      CATIMmiMechanicalFeature_var &oPolyline);

  // SFD panel : support (plane / cylinder) + limits (planes with a side, or one closed curve) + plate Run
  static HRESULT CreatePanel(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                             const CATListValCATIMmiMechanicalFeature_var &iLimits, const std::vector<int> &iSides,
                             const HWOMidPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel);
  // stiffener SurfSurf : first = panel DMS, second = plane, explicit start / end limits     [C] UC-STF
  static HRESULT CreateStiffenerSurfSurf(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                         const CATIMmiMechanicalFeature_var &iSecond, const CATIMmiMechanicalFeature_var &iStart,
                                         const CATIMmiMechanicalFeature_var &iEnd, const HWOMidStiffSpec &iSpec, CATBaseUnknown_var &oStiffener);
  // opening from a closed contour (3D-object mode)                                  [C] HWOSchemeImport v01
  static HRESULT AddOpening(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel, const CATIMmiMechanicalFeature_var &iContour,
                            const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oOpening);

  // names on the CSO path of the first selected object (edit mode)                  [C] CATCSO / CATPathElement
  static void SelectedObjectNames(CATListOfCATUnicodeString &oNames);

  static HRESULT Update(HWOMidContext &ioCtx, const CATBaseUnknown_var &iObject);
  static HRESULT Rollback(HWOMidContext &ioCtx);
};
#endif
