// =====================================================================
// HWOCataBuilderCAA.h  (HWO Catalogue Migration v03) — BuildScript -> CATIA native parametric part
//
//   PARAM  -> Knowledge parameter (Real / String) on the part             CATICkeParmFactory          [C]
//   VAR F  -> Real parameter + Formula                                     CATICkeRelationFactory::CreateFormula  [C]
//   VAR R  -> Real parameter + Rule (IFTRUE)                               CATICkeRelationFactory::CreateProgram  [C]
//   AXIS   -> GSD point + parametric axis system (12 parameters) + piping connector
//                                                                          CATIGSMUseFactory / CATIMf3DAxisSystemFactory /
//                                                                          CATIPipPartReference::CreatePort       [C]
//   OP PAD   -> GSD circle / closed polyline + Pad|Pocket, length = up-to-plane on a parametric plane
//   OP SHAFT -> GSD circle / closed polyline + axis line + Shaft|Groove, angle = formula on GetEndAngleParm
//   OP LOFT  -> GSD loft of two sections + Close Surface
//   OP SPHERE-> GSD sphere (axis system Z = axis, parallel angles) + Close Surface
//   Design Table (all rows of the category) -> CATICkeRelationFactory::CreateDesignTable + AddAssociation
//
// Every geometric input is a parameter whose Formula is the BuildScript text, so the part follows
// PARA / ANGL / DDRADIUS / IPAR and the Design Table configuration.
// Evidence tags in the .cpp: [C] refman signature, [D] derived, [E] estimate (verify in RADE / CATIA).
// =====================================================================
#ifndef HWOCataBuilderCAA_H
#define HWOCataBuilderCAA_H

#include "CATBaseUnknown.h"
#include "CATICkeParm.h"
#include "CATICkeParmFactory.h"
#include "CATICkeRelationFactory.h"
#include "CATIParmPublisher.h"
#include "CATIGSMUseFactory.h"
#include "CATIPdgUsePrtFactory.h"
#include "CATIMf3DAxisSystemFactory.h"
#include "CATIMmiMechanicalFeature.h"
#include "CATIMmiPrtContainer.h"
#include "CATIPipPartReference.h"
#include "HWOCataScript.h"
#include <map>
#include <string>
#include <vector>

struct HWOCataBuildContext
{
  CATIMmiMechanicalFeature_var  spPart;          // MechanicalPart feature of the UI-active 3D part
  CATIMmiPrtContainer_var       spContainer;
  CATICkeParmFactory_var        spParmFactory;
  CATICkeRelationFactory_var    spRelFactory;
  CATIGSMUseFactory_var         spGSMFactory;
  CATIPdgUsePrtFactory_var      spPrtFactory;
  CATIMf3DAxisSystemFactory_var spAxisFactory;
  CATIParmPublisher_var         spPublisher;     // the part: parameters / relations are appended to it
  CATIMmiMechanicalFeature_var  spGeomSet;       // "HWO_Catalogue_<component>" geometrical set (wireframe)
  CATIPipPartReference_var      spPipePart;      // NULL_var when the part is not a piping part (connectors skipped)
  std::string                   workDir;         // design table sheet file
};

struct HWOCataBuildReport
{
  int params, formulas, rules, points, axisSystems, connectors, pads, pockets, shafts, grooves, lofts, spheres, closes;
  std::vector<std::string> notes, errors;
  HWOCataBuildReport() : params(0), formulas(0), rules(0), points(0), axisSystems(0), connectors(0), pads(0), pockets(0),
                         shafts(0), grooves(0), lofts(0), spheres(0), closes(0) {}
  std::string Text() const;
};

class HWOCataBuilderCAA
{
public:
  // MechanicalPart of the UI-active object + factories (same pattern as HWOSfdApiBridge::InitFromPart)
  static HRESULT InitFromUIActivePart(HWOCataBuildContext &ioCtx, std::string &oMsg);
  static HRESULT InitFromPart(HWOCataBuildContext &ioCtx, const CATIMmiMechanicalFeature_var &iPart, std::string &oMsg);

  // builds one component; iDT (optional) = design table of the category, iRow = row index of the component in iDT
  static HRESULT Build(HWOCataBuildContext &ioCtx, const HWOCata::Script &iScript,
                       const HWOCata::DesignTableData *iDT, int iRow, HWOCataBuildReport &oReport);
};

#endif
