// =====================================================================
// HWOSfdApiBridge.h  —  v03 (R2026x CAA, verified against local Encyclopedia)
// HWO SFD Import : STEP params -> CATIA Structure Functional Design
//
// History
//   v01  stubs (E_NOTIMPL)
//   v02  CAA mapping (Panel / Stiffener on curve / Plate / GSD ref geometry)
//   v03  verification fixes + Space Reference System (SRS):
//        - SetSupport/GetSupport 3-argument versions (1-arg deprecated R418)
//        - flange orientation + anchor mapping (L / T / HP, WEB_FACE)
//        - SRS planes (DECK.n / LONG.n / CROSS.n) as support / limits
//        - Stiffener SurfSurf (panel DMS x SRS plane) + profile limits
//        - SRS coordinate converter (absolute coordinate -> SRS plane)
//
// Evidence tags in the .cpp :  [C] Confirmed  [D] Derived  [E] Estimate
// Sources (Source/win_b64.doc) :
//   UC  CAASfdUcCreatePanel / CreateStiffener / CreateStiffenerOnCrv / EditStiffener
//   UC  CAASrsUcSpaceReferenceSystem / Creation / CoordinateConverter
//   REF CATStrUseItf, CATSrsUseItf, CATGSMUseItf (generated/refman)
// =====================================================================
#ifndef HWOSfdApiBridge_H
#define HWOSfdApiBridge_H

#include "CATUnicodeString.h"
#include "CATListOfCATUnicodeString.h"
#include "CATIMmiMechanicalFeature.h"          // CATMecModLiveUseItf
#include "CATIMmiPrtContainer.h"               // CATMecModUseItf
#include "CATISfdUsePart.h"                    // CATStrUseItf
#include "CATIGSMUseFactory.h"                 // CATGSMUseItf
#include "CATICkeParmFactory.h"                // KnowledgeItf
#include "CATStrUseOrientation.h"              // CATStrOrientation
#include "CATLISTV_CATBaseUnknown.h"           // System
#include "CATLISTV_CATIMmiMechanicalFeature.h"   // CATMecModLiveUseItf (R2026x; v02 build: CATListOfCATIMmiMechanicalFeature.h does not exist)

// ---------------------------------------------------------------------
// Context resolved once per command run (GetActiveSfdRoot)
// ---------------------------------------------------------------------
struct HWOSfdBridgeContext
{
  CATIMmiMechanicalFeature_var spPart;        // MechanicalPart feature (UI-active)
  CATIMmiPrtContainer_var      spContainer;   // spec container
  CATISfdUsePart_var           spSfdPart;     // SFD system view of the part
  CATIGSMUseFactory_var        spGSMFactory;  // GSD factory (absolute ref geometry)
  CATICkeParmFactory_var       spParmFactory; // Knowledge factory
  CATIMmiMechanicalFeature_var spRefGeomSet;  // "HWO_SFD_Import_Ref" geometrical set

  // SRS plane cache (LoadSrsPlanes)
  int                                    srsLoaded;
  CATListOfCATUnicodeString              srsNames;    // full names, e.g. LONG.14
  CATListValCATIMmiMechanicalFeature_var srsPlanes;   // same index as srsNames

  // features created during the current transaction (for rollback)
  CATListValCATBaseUnknown_var createdObjects;
  int                          transactionOpen;

  HWOSfdBridgeContext() : srsLoaded(0), transactionOpen(0) {}
};

// Section / anchor / orientation input for one stiffener
struct HWOSfdStiffenerSpec
{
  CATUnicodeString  name;              // e.g. DkLStf-L.14
  CATUnicodeString  sectionName;       // HWO catalog name (catalog_name, else recognised section)
  CATUnicodeString  anchorPoint;       // catStrWebCenter | catStrWebSideLeft | catStrWebSideRight ...
  CATStrOrientation webOrientation;    // e.g. StrGlobalOrientation_Zm (web hanging -Z)
  CATStrOrientation flangeOrientation; // e.g. StrGlobalOrientation_Ym (L/T/HP), Unknown for FB
  CATUnicodeString  material;
  CATUnicodeString  category;          // e.g. "Deck Longitudinal Stiffener" (optional)

  HWOSfdStiffenerSpec() : webOrientation(StrUnknownOrientation), flangeOrientation(StrUnknownOrientation) {}
};

// Panel input
struct HWOSfdPanelSpec
{
  CATUnicodeString  name;
  double            thicknessMm;
  CATStrOrientation throwOrientation;  // StrUnknownOrientation = molded conventions
  CATUnicodeString  material;
  CATUnicodeString  category;          // default "SldPanel"

  HWOSfdPanelSpec() : thicknessMm(10.0), throwOrientation(StrUnknownOrientation), category("SldPanel") {}
};

class HWOSfdApiBridge
{
public:
  // v02.3 diagnostics of the last CreateStiffenerOnCurve / Surf-Surf call
  static const CATUnicodeString &LastStiffenerStep();
  static const CATUnicodeString &LastStiffenerWarning();
  // ---- context ------------------------------------------------------
  static HRESULT GetActiveSfdRoot(HWOSfdBridgeContext &ioCtx, CATUnicodeString &oMsg);
  // v04: initialise a context on any MechanicalPart (requireSfd=0 for SRS / reference parts of an SDD assembly)
  static HRESULT InitFromPart(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iPart,
                              int iRequireSfd, CATUnicodeString &oMsg);

  // ---- Space Reference System (v03) -----------------------------------
  // collect SRS planes visible from the SFD part (plane systems -> grid faces)
  static HRESULT LoadSrsPlanes(HWOSfdBridgeContext &ioCtx);
  // find "LONG.14" / "DECK.5" / "CROSS.26"
  static HRESULT FindSrsPlaneByName(HWOSfdBridgeContext &ioCtx, const CATUnicodeString &iName,
                                    CATIMmiMechanicalFeature_var &oPlane);
  // absolute coordinate -> SRS plane name + distance on one axis (0=X/CROSS 1=Y/LONG 2=Z/DECK)
  static HRESULT ConvertToSrs(HWOSfdBridgeContext &ioCtx, const double iPointMm[3], int iAxis,
                              CATUnicodeString &oPlaneName, double &oDistanceMm);
  // position of a plane normal to iAxis (mm)
  static HRESULT GetPlanePositionMm(const CATBaseUnknown_var &iPlane, int iAxis, double &oPosMm);

  // ---- absolute reference geometry (no SRS plane) ----------------------
  static HRESULT CreateRefPlane(HWOSfdBridgeContext &ioCtx, double iA, double iB, double iC, double iDmm,
                                const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oPlane);
  static HRESULT CreateRefLine(HWOSfdBridgeContext &ioCtx, const double iP1mm[3], const double iP2mm[3],
                               const CATUnicodeString &iName, CATIMmiMechanicalFeature_var &oLine);

  // ---- panels ---------------------------------------------------------
  static HRESULT FindPanelOnPlane(HWOSfdBridgeContext &ioCtx, int iAxis, double iValueMm, double iTolMm,
                                  CATIMmiMechanicalFeature_var &oPanel);
  static HRESULT CreatePanel(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iSupport,
                             const CATListValCATIMmiMechanicalFeature_var &iLimits, const HWOSfdPanelSpec &iSpec,
                             CATIMmiMechanicalFeature_var &oPanel);
  static HRESULT CreatePlateOnPlane(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                    const CATListValCATIMmiMechanicalFeature_var &iCuttingElements);

  // ---- stiffeners -----------------------------------------------------
  // on curve : reference = panel DMS, curve = absolute trace line          (UC CreateStiffenerOnCrv)
  static HRESULT CreateStiffenerOnCurve(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                        const CATIMmiMechanicalFeature_var &iTrace, const HWOSfdStiffenerSpec &iSpec,
                                        CATBaseUnknown_var &oStiffener);
  // surf-surf : first = panel DMS, second = SRS plane (+offset), limits      (UC CreateStiffener / EditStiffener)
  static HRESULT CreateStiffenerSurfSurf(HWOSfdBridgeContext &ioCtx, const CATIMmiMechanicalFeature_var &iPanel,
                                         const CATIMmiMechanicalFeature_var &iSecondSurface, double iSecondOffsetMm,
                                         const CATIMmiMechanicalFeature_var &iStartLimit,
                                         const CATIMmiMechanicalFeature_var &iEndLimit,
                                         const HWOSfdStiffenerSpec &iSpec, CATBaseUnknown_var &oStiffener);

  // ---- misc -----------------------------------------------------------
  static HRESULT SetTraceAttributes(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iObject,
                                    const CATListOfCATUnicodeString &iNames, const CATListOfCATUnicodeString &iValues);
  static HRESULT BeginTransaction(HWOSfdBridgeContext &ioCtx);
  static HRESULT EndTransaction(HWOSfdBridgeContext &ioCtx, int iCommit);
  // v02.4: delete one object created in this run (failed stiffener / opening / trace), DataCommonProtocolServices [C]
  static HRESULT DeleteObject(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iObject);
  static HRESULT Update(HWOSfdBridgeContext &ioCtx, const CATBaseUnknown_var &iObject);
  static HRESULT GetBoundingBoxMm(const CATBaseUnknown_var &iObject, double oLow[3], double oHigh[3]);
};

#endif
