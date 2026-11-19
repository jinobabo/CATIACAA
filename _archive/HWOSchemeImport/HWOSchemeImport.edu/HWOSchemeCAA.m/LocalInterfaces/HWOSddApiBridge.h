// =====================================================================
// HWOSddApiBridge.h  —  v04  Structure Detail Design (SDD) bridge
//
//   Same role as HWOSfdApiBridge, but every object is a PRODUCT:
//     panel / plate / stiffener  ->  CATISddUseProduct* (one product each, under the root)
//   and every geometric input carries its product occurrence (context):
//     SetSupport(support, ctxOfSupport, ctxOfPanel)          [C] REF CATIStrUsePanelSurf
//     SetLimitingObject(obj, ctxOfObj, ctxOfPanel, key, -1)  [C] REF CATIStrUsePanelLimitMngt
//     SetFirstSurface(panel, panelProduct, stiffenerProduct) [C] UC CAASddCreateStiffener
//     SetSecondSurface(plane, planeProduct, stiffenerProduct)[C] UC CAASddCreateStiffener
//     SetReference / SetCurve (x, ctx, stiffenerProduct)     [C] UC CAASddCreateStiffenerOnCrv
//
//   Doc refs (CAA Encyclopedia R2026x):
//     UC-SPNL = CAASddDetDesign\CAASddUcCreatePanel.htm
//     UC-SPLT = CAASddDetDesign\CAASddUcCreatePlate.htm
//     UC-SSTF = CAASddDetDesign\CAASddUcCreateStiffener.htm
//     UC-SCRV = CAASddDetDesign\CAASddUcCreateStiffenerOnCrv.htm
//     UC-SGEN = CAASddDetDesign\CAASddGeneralities.htm
//     REF     = generated\refman\CATStrUseItf\interface_*.htm
//   Evidence tags : [C] Confirmed  [D] Derived  [E] Estimate (verify at build/run)
// =====================================================================
#ifndef HWOSddApiBridge_H
#define HWOSddApiBridge_H

#include "HWOSfdApiBridge.h"                   // HWOSfdBridgeContext (SRS / ref part), specs, GSD + SRS helpers
#include "CATIPLMNavOccurrence.h"
#include "CATLISTV_CATBaseUnknown.h"
#include <vector>

// a geometric element + the product occurrence it lives in
struct HWOSddGeomRef
{
  CATIMmiMechanicalFeature_var spFeat;
  CATIPLMNavOccurrence_var     spOcc;
  int IsValid() const { return !!spFeat; }
};

// an SDD object : product occurrence + function feature (panel / plate / stiffener)
struct HWOSddObject
{
  CATIPLMNavOccurrence_var spProduct;          // CATISddUseProductPanel / Plate / Stiffener
  CATBaseUnknown_var       spFunction;         // CATISddUsePanel / Plate / Stiffener
  int IsValid() const { return !!spProduct && !!spFunction; }
};

struct HWOSddBridgeContext
{
  CATIPLMNavOccurrence_var spRoot;             // root product occurrence (SDD assembly)
  CATIPLMNavOccurrence_var spSrsOcc;           // product whose 3D part holds the Space Reference System
  HWOSfdBridgeContext      srs;                // only spPart + SRS cache are used (no geometry created there)
  CATIPLMNavOccurrence_var spRefOcc;           // 3D shape product for absolute planes / trace lines
  HWOSfdBridgeContext      ref;                // full context (GSD + Knowledge factories, HWO ref set)
  int                      refReady;
  CATUnicodeString         refTitle;

  CATListValCATBaseUnknown_var createdProducts; // for rollback
  int                          transactionOpen;

  HWOSddBridgeContext() : refReady(0), transactionOpen(0) {}
};

class HWOSddApiBridge
{
public:
  // ---- context ------------------------------------------------------
  // iRoot = NULL_var : take the root of the current editor (interactive)  [E]
  static HRESULT Init(HWOSddBridgeContext &ioCtx, const CATIPLMNavOccurrence_var &iRoot,
                      const CATUnicodeString &iSrsProductTitle, const CATUnicodeString &iRefProductTitle,
                      CATUnicodeString &oMsg);

  // ---- reference geometry ---------------------------------------------
  static HRESULT FindSrsPlane(HWOSddBridgeContext &ioCtx, const CATUnicodeString &iName, HWOSddGeomRef &oPlane);
  static HRESULT CreateRefPlane(HWOSddBridgeContext &ioCtx, double iA, double iB, double iC, double iDmm,
                                const CATUnicodeString &iName, HWOSddGeomRef &oPlane);
  static HRESULT CreateRefLine(HWOSddBridgeContext &ioCtx, const double iP1mm[3], const double iP2mm[3],
                               const CATUnicodeString &iName, HWOSddGeomRef &oLine);

  // ---- plates -----------------------------------------------------------
  // iAsPanel = 1 : CreateProductPanel (CATISddUseProductFactoryExt)  [C] UC-SPNL
  // iAsPanel = 0 : CreateProductPlate (CATISddUseProductFactory)     [C] UC-SPLT + REF
  static HRESULT CreatePlateProduct(HWOSddBridgeContext &ioCtx, int iAsPanel, const HWOSddGeomRef &iSupport,
                                    const std::vector<HWOSddGeomRef> &iLimits, const HWOSfdPanelSpec &iSpec,
                                    HWOSddObject &oObject);
  // seams + generation of the plates (CATISddUsePlatesMngt on the product)   [C] UC-SPNL
  static HRESULT GeneratePlates(HWOSddBridgeContext &ioCtx, const HWOSddObject &iObject,
                                const std::vector<HWOSddGeomRef> &iCuttingElements);
  // existing panel / plate product whose support lies on the given plane     [D]
  static HRESULT FindPlateProductOnPlane(HWOSddBridgeContext &ioCtx, int iAxis, double iValueMm, double iTolMm,
                                         HWOSddObject &oObject);

  // ---- stiffeners ---------------------------------------------------------
  // created from the ROOT occurrence: CATIStrUseStiffenerMngt_var = root   [C] UC-SSTF / UC-SCRV
  static HRESULT CreateStiffenerSurfSurf(HWOSddBridgeContext &ioCtx, const HWOSddObject &iSupport,
                                         const HWOSddGeomRef &iSecondSurface, double iSecondOffsetMm,
                                         const HWOSddGeomRef &iStartLimit, const HWOSddGeomRef &iEndLimit,
                                         const HWOSfdStiffenerSpec &iSpec, HWOSddObject &oStiffener);
  static HRESULT CreateStiffenerOnCurve(HWOSddBridgeContext &ioCtx, const HWOSddObject &iSupport,
                                        const HWOSddGeomRef &iTrace, const HWOSfdStiffenerSpec &iSpec,
                                        HWOSddObject &oStiffener, int iExplicitLimits = 1);
  // iExplicitLimits = 0 : keep the trace extremities (temporary support without limits)

  // ---- misc -----------------------------------------------------------
  static HRESULT BeginTransaction(HWOSddBridgeContext &ioCtx);
  static HRESULT EndTransaction(HWOSddBridgeContext &ioCtx, int iCommit);
  static HRESULT UpdateAll(HWOSddBridgeContext &ioCtx);
};

#endif
