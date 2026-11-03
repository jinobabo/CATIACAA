// =====================================================================
// HWOPipeNativeBuilder.h  (HWO Piping Native v01)
// ---------------------------------------------------------------------
// Build script (.hnb, see HWOPipeNativePlan.h) → CATIA native objects under the UI-active product:
//   1. Part reference per REF   : CATIPrd3DPartReferenceFactory::Create3DPart [C]
//                                  shape = Shaft (OP REV) / Pad (OP EXT, ENV) / GSD Loft + Close Surface (OP LOFT)
//                                  ports  = CATIPipPartReference::CreatePort (P1, P2, P3) [C]
//   2. Part instance per PART   : CATIPLMProducts::AddProduct + CATIMovable::SetPosition [C], name = CATIAlias::SetAlias
//   3. Rigid pipe per PIPE      : CATIPipFactory::CreateRigidPipe [C] → CATIPipRigidPipeReference::AddPoint (nodes),
//                                  SetBendRadiusOfNode (interior nodes) [C]
//   4. Connection per CONN      : CATIPipPartInstance::Connect / CATIPipPipeInstance::Connect [C]
// Tags in the .cpp: [C] refman signature · [D] derived from refman text or HWO v03/v05 pattern · [E] verify at RADE build / first run.
// No public API (reported, not built): Logical line / Line ID object, Spool, catalogue (Spec) part resolution.
// =====================================================================
#ifndef HWOPipeNativeBuilder_H
#define HWOPipeNativeBuilder_H
#include "HWOPipeNativePlan.h"
#include "CATIPLMProducts.h"
#include "CATIGSMUseFactory.h"
#include "CATIPdgUsePrtFactory.h"
#include "CATIPipPartReference.h"
#include "CATIPipRigidPipeReference.h"
#include "CATICkeParmFactory.h"
#include <map>
#include <string>
#include <vector>

struct HWOPNOptions
{
  std::string partType = "VPMReference";      // Knowledge type of the part references (env HWO_PN_PART_TYPE) [E] piping part type name
  std::string profileSet = "HWO_REV_Profiles";// geometrical set for the profile curves
  bool buildShapes = true, buildPorts = true, buildPipes = true, connect = true;
  int maxLines = 0;                           // 0 = all
};

struct HWOPNReport
{
  int refs = 0, refsFail = 0, shafts = 0, pads = 0, lofts = 0, envelopes = 0, opFail = 0, ports = 0, portFail = 0;
  int parts = 0, partFail = 0, pipes = 0, pipeFail = 0, nodes = 0, bendRadii = 0, conns = 0, connFail = 0, gaps = 0;
  std::vector<std::string> notes, errors;
  std::string Text() const;
};

class HWOPipeNativeBuilder
{
public:
  // father = product reference that receives the parts and pipes (from the UI-active product occurrence)
  static HRESULT FatherFromUIActive(CATIPLMProducts_var &oFather, std::string &oMsg);
  static HRESULT Build(const HWOPN::Plan &iPlan, const CATIPLMProducts_var &iFather, const HWOPNOptions &iOpt, HWOPNReport &oRep);

  // building blocks (public for the mock test)
  struct RefObj { CATIPLMProducts *pRef = NULL; std::map<std::string, CATIPipPipingPortRef *> ports; };
  struct InstObj { CATBaseUnknown *pInst = NULL; bool isPipe = false; CATIPipPipingPortRef *pEnd1 = NULL, *pEnd2 = NULL; const RefObj *ref = NULL; };
  static HRESULT PartOfReference(CATBaseUnknown *iRef, CATIMmiMechanicalFeature_var &oPart, std::string &oMsg);
  static HRESULT BuildReference(const HWOPN::Ref &iRef, const HWOPNOptions &iOpt, RefObj &oObj, HWOPNReport &oRep);
  static HRESULT BuildShape(const HWOPN::Op &iOp, const CATIMmiMechanicalFeature_var &iPart, const CATIMmiMechanicalFeature_var &iSet, HWOPNReport &oRep);
  static HRESULT PlacePart(const HWOPN::Part &iPart, const RefObj &iRef, const CATIPLMProducts_var &iFather, InstObj &oInst, HWOPNReport &oRep);
  static HRESULT CreatePipe(const HWOPN::Pipe &iPipe, const CATIPLMProducts_var &iFather, InstObj &oInst, HWOPNReport &oRep);
  static HRESULT ConnectEnds(const std::string &iA, const std::string &iB, std::map<std::string, InstObj> &ioInst, HWOPNReport &oRep);
};
#endif
