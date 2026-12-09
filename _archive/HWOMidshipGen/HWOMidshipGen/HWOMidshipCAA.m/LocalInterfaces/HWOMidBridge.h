// =====================================================================
// HWOMidBridge.h  -  v02.2-R2026x (SFD = Structure Functional Design)
//   Thin layer over the published CAA interfaces used by the midship builder.
//
//   v02 = v01 API + the fixes confirmed by CATIA runs of the sister packages (2026-12-08):
//     - header CATLISTV_CATIMmiMechanicalFeature.h (v01 name does not exist; SchemeImport v02.1 build)
//     - SetThrowOrientation only when an orientation is requested; failure = warning (OCX v02.1 run: Unknown always fails)
//     - stiffener: Unknown web / flange orientation not sent; anchor / angle / orientation / material failures = warnings;
//       failing step recorded (SchemeImport v02.3 run); failed stiffener deleted by the builder (v02.4)
//     - opening: OutputProfile mode first, then 3D-object with the 3-argument SetIntersectingElement
//       (1-argument deprecated R421); ExtrusionMode Normal; failed opening removed (OCX v05 / SchemeImport v02.4)
//     - planar contours as SKETCHES on their support plane (OCX v02.1 run: panel limited by one contour sketch = OK);
//       closed GSD polyline kept as option (HWO_MID_CONTOUR=polyline)
//     - material failure non-blocking; lastStep / lastWarn diagnostics; RollbackFrom (one failed panel)
//
// Evidence tags in the .cpp :  [C] Confirmed in Source/win_b64.doc  [R] confirmed by a CATIA R2026x run of a sister
//                              package  [D] Derived  [E] Estimate (check at first run)
//   UC-PNL CAASfdFuncDesign/CAASfdUcCreatePanel.htm    UC-STF CAASfdUcCreateStiffener.htm / CAASfdUcEditStiffener.htm
//   UC-UIA CAAMmrMecMod/CAAMmrUcGetUIActiveObjectCmd.htm   UC-SKT CAASkiBasicGeometries
//   REF    generated/refman/L1Class.txt, CATGSMUseItf, CATStrUseItf, CATSketcherUseItf interface pages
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
#include "CATLISTV_CATIMmiMechanicalFeature.h" // R2026x (built in HWOSchemeImport v02.1 / HWOOcxImport)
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
  CATIMmiMechanicalFeature_var spRefSet;        // HWO_MID_<tag> geometrical set (planes, cylinders, contours)
  CATIMmiMechanicalFeature_var spAxisPlaneX;    // any X (frame) plane : fallback direction of the bilge cylinder axis
  CATListValCATBaseUnknown_var created;         // creation order (rollback)
  int explicitPoints;                           // polyline points : 0 parametric (m) | 1 explicit mm | 2 explicit m  [E]
  CATUnicodeString lastStep;                    // last CAA call of the current Create* (shown when it fails)
  CATUnicodeString lastWarn;                    // non-blocking problem of the current Create*
  HWOMidContext() : explicitPoints(0) {}
};

struct HWOMidPanelSpec
{
  CATUnicodeString  name, material, category;
  double            thicknessMm;
  CATStrOrientation throwOrientation;           // StrSame / StrInvert (relative to the support normal) / Unknown = not sent
  int               centred;                    // 1 -> catStrPlateCenter
  int               concave;                    // CreatePanel iConcaveMode
  HWOMidPanelSpec() : category("SldPanel"), thicknessMm(10.0), throwOrientation(StrUnknownOrientation), centred(0), concave(0) {}
};

struct HWOMidStiffSpec
{
  CATUnicodeString  name, section, material, category, anchor;
  CATStrOrientation web, flange;                // Unknown = not sent
  HWOMidStiffSpec() : anchor("catStrWebCenter"), web(StrUnknownOrientation), flange(StrUnknownOrientation) {}
};

class HWOMidBridge
{
public:
  // UI-active SFD part -> container, factories                                      [C] UC-UIA  [R]
  static HRESULT InitFromActivePart(HWOMidContext &ioCtx, CATUnicodeString &oMsg);
  static CATUnicodeString NameOfObject(const CATBaseUnknown_var &iObj);
  static CATStrOrientation Orientation(const std::string &iName);      // Xp..Zm -> StrGlobalOrientation_*, "" -> Unknown

  // geometrical set under the part                                                 [C] CATIMmiUseSetFactory  [R]
  static HRESULT CreateSet(HWOMidContext &ioCtx, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSet);
  // regeneration : SFD panels named <prefix>* and the geometrical sets named iSetName   [C] GetPanels, CanDelete / Delete
  static HRESULT DeletePrevious(HWOMidContext &ioCtx, const CATUnicodeString &iPrefix, const CATUnicodeString &iSetName, int &oDeleted);

  // reference geometry (all in the reference set)
  static HRESULT CreatePlane(HWOMidContext &ioCtx, double iA, double iB, double iC, double iDmm,
                             const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPlane);           // [R] OCX
  static HRESULT CreateCylinder(HWOMidContext &ioCtx, const double iCenterMm[3], const double iAxis[3], double iRadiusMm,
                                double iLen1Mm, double iLen2Mm, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oCyl);
  // v02.2 : bilge quarter as a surface = sketch arc on a frame plane at iC[0] + extrude along X (default bilge support)
  static HRESULT CreateBilgeArcSurface(HWOMidContext &ioCtx, const double iC[3], double iRadiusMm, double iA0Deg, double iA1Deg,
                                       double iLen1Mm, double iLen2Mm, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSurf);
  static HRESULT CreateClosedPolyline(HWOMidContext &ioCtx, const std::vector<double> &iXyzMm, const CATUnicodeString &iName,
                                      CATIMmiMechanicalFeature_var &oPolyline);
  // v02 : closed contour as a sketch ON iSupport (2D coordinates in the sketch axis read back with GetAxisData)
  //       = HWOOcxSfdBridge::CreateContourSketch (built, run OK as panel limit 2026-12-08)          [C] UC-SKT  [R]
  static HRESULT CreateContourSketch(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                                     const std::vector<double> &iXyzMm, const CATUnicodeString &iName,
                                     CATIMmiMechanicalFeature_var &oSketch);

  // SFD panel : support (plane / cylinder) + limits (planes with a side, or one closed curve) + plate Run   [C] UC-PNL [R]
  //   iSides : +1 keep the normal side (Same) / -1 Invert / 0 Unknown (closed contour, or HWO_MID_LIMIT_SIGN=0)
  static HRESULT CreatePanel(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                             const CATListValCATIMmiMechanicalFeature_var &iLimits, const std::vector<int> &iSides,
                             const HWOMidPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel);
  // stiffener SurfSurf : first = panel DMS, second = plane, explicit start / end limits     [C] UC-STF
  static HRESULT CreateStiffenerSurfSurf(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                         const CATIMmiMechanicalFeature_var &iSecond, const CATIMmiMechanicalFeature_var &iStart,
                                         const CATIMmiMechanicalFeature_var &iEnd, const HWOMidStiffSpec &iSpec, CATBaseUnknown_var &oStiffener);
  // opening from a closed contour on iSupport                                       [C] CATIStrUseOpeningMngt (OCX v05)
  //   iMode 0 = OutputProfile, then 3D-object ; 1 / 2 = only that mode. oUsed = mode that worked. Failed opening removed.
  static HRESULT AddOpening(HWOMidContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel, const CATIMmiMechanicalFeature_var &iSupport,
                            const CATIMmiMechanicalFeature_var &iContour, const CATUnicodeString &iName, int iMode, int &oUsed,
                            CATIMmiMechanicalFeature_var &oOpening);

  // names on the CSO path of the first selected object (edit mode)                  [C] CATCSO / CATPathElement
  static void SelectedObjectNames(CATListOfCATUnicodeString &oNames);

  static HRESULT Update(HWOMidContext &ioCtx, const CATBaseUnknown_var &iObject);
  // v02 : delete one object of this run (failed stiffener)                          [C] DataCommonProtocolServices
  static HRESULT DeleteObject(HWOMidContext &ioCtx, const CATBaseUnknown_var &iObject);
  // v02 : delete what was created after ioCtx.created[iFrom] (one failed panel + its sketch), reverse order
  static HRESULT RollbackFrom(HWOMidContext &ioCtx, int iFrom);
  static HRESULT Rollback(HWOMidContext &ioCtx);
};
#endif
