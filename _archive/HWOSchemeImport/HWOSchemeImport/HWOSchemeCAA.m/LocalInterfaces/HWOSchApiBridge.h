// =====================================================================
// HWOSchApiBridge.h  -  v01 : scheme-specific CAA calls on top of the HWOSfdImport bridges
//   HWOSfdApiBridge / HWOSddApiBridge / HWOSddNav  = copies of HWOSfdImport v05.1 (unchanged)
//   HWOSchApiBridge                                = what the scheme import needs in addition:
//     polygon panel (N limits, concave mode, limit side), plates after the cut (thickness per plate),
//     closed contour + 3D-object opening, slot (penetrating profile), endcut (by Data Setup name)
// Evidence tags :  [C] refman signature confirmed (Source/win_b64.doc, 2026-11-19)  [D] Derived  [E] Estimate
//   CATISfdUseFunctionFactory::CreatePanel(dest, panel, iConcaveMode)                         [C]
//   CATIStrUseOpeningMngt::AddOpening(op, CATStrOpeningCreationMode) + catStrOpening3DObject   [C]
//   CATIStrUseOpening3DObject::SetIntersectingElement(feat) / (feat, occFeat, occOpening)      [C]
//   CATIGSMUseFactory::CreatePolyline() + CATIGSMUsePolyline::InsertElement / SetClosure        [C]
//   CATIGSMUseFactory::CreatePoint(double*) (explicit point)                                   [C]
//   CATIStrUseSlotMngt::AddSlot(slot), CATIStrUseSlot::SetPenetratingProfile(profile)          [C]
//   CATIStrUseEndcutMngt::AddEndcut(extremity, endcut), CATIStrUseDetailFeature::InitByName    [C]
//   CATIStrUsePlateExtrusionMngt on Plate (GetThickness / SetThrowOrientation)                [C] "Plate / Panel"
// =====================================================================
#ifndef HWOSchApiBridge_H
#define HWOSchApiBridge_H

#include "HWOSfdApiBridge.h"
#include "HWOSddApiBridge.h"
#include <string>
#include <vector>

class HWOSchApiBridge
{
public:
  // "Xp" "Xm" "Yp" "Ym" "Zp" "Zm" -> StrGlobalOrientation_* ; "" -> StrUnknownOrientation
  static CATStrOrientation Orient(const std::string &iName);
  static const CATUnicodeString &LastOpeningStep();   // v02.4 diagnostics

  // ---- SFD ------------------------------------------------------------------
  // panel on iSupport limited by iLimits (one plane per boundary edge).
  //   iSides[i] = +1 : material on the + normal side of limit i, -1 : - side  -> StrSame / StrInvertOrientation [E]
  //   iSides empty   : StrUnknownOrientation (molded conventions, as HWOSfdImport v05)
  static HRESULT CreatePanelPoly(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                                 const CATListValCATIMmiMechanicalFeature_var &iLimits, const std::vector<int> &iSides,
                                 int iConcave, const HWOSfdPanelSpec &iSpec, CATIMmiMechanicalFeature_var &oPanel);
  // seams + Run, returns the plates
  static HRESULT RunPlates(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                           const CATListValCATIMmiMechanicalFeature_var &iCuts, CATListValCATIMmiMechanicalFeature_var &oPlates);
  // thickness / throw / material of one plate (or panel)
  static HRESULT SetPlateProps(const CATBaseUnknown_var &iPlate, double iThicknessMm, CATStrOrientation iThrow,
                               const CATUnicodeString &iMaterial);
  // closed polyline through explicit points, under the HWO reference set
  static HRESULT CreateClosedContour(HWOSfdBridgeContext &ioCtx, const std::vector<double> &iXyzMm,
                                     const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oContour);
  // opening on a panel / plate from a closed contour (3D-object mode, normal extrusion)
  static HRESULT AddOpening3D(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iPanel,
                              const CATIMmiMechanicalFeature_var &iContour, const CATUnicodeString &iName,
                              CATIMmiMechanicalFeature_var &oOpening);
  // slot on the penetrated panel; type = Data Setup slot name (InitByName) [E for slots]
  static HRESULT AddSlot(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iPanel, const CATBaseUnknown_var &iPenetrating,
                         const CATUnicodeString &iType, const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oSlot);
  // endcut at extremity (1 start, 2 end) initialised by its Data Setup name
  static HRESULT AddEndcut(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iProfile, int iExtremity,
                           const CATUnicodeString &iEndcutName, CATIMmiMechanicalFeature_var &oEndcut);

  // ---- SDD (functions of SDD products; geometry in the HWO_SDD_Ref product) -------------
  static HRESULT SetLimitSides(const CATBaseUnknown_var &iPanelFunction, const std::vector<int> &iSides);
  static HRESULT CreateClosedContourSdd(HWOSddBridgeContext &ioCtx, const std::vector<double> &iXyzMm,
                                        const CATUnicodeString &iName, HWOSddGeomRef &oContour);
  static HRESULT AddOpening3DSdd(HWOSddBridgeContext &ioCtx, const HWOSddObject &iPanel, const HWOSddGeomRef &iContour,
                                 const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oOpening);
};

#endif
