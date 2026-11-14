// =====================================================================
// HWOSmdUpdateActor.h (OUT-224 v01) — native follow: PLM update actor of a support                        [C] CATPLMUpdateActorADP
//   GetInDependencies : the related pipe / tray occurrences (relate records) → updated before the support
//   GetUnitStatus     : OutOfDate when a related run changed (HWOSMD::NeedsFollow)
//   UnitPLMUpdate     : HWOSMD::Follow + HWOSmdCatia::Apply → the support follows on the CATIA Update
// Binding [E]: data extension of HWO's SUPP PLM type (Rule기반 Support 모델링 p1 "SUPP 새로운 Type"), see the commented line in the
// .dico. Until the SUPP type exists the same follow runs from the "Support Follow" command / OUT-225 Update Relate.
// =====================================================================
#ifndef HWOSmdUpdateActor_H
#define HWOSmdUpdateActor_H
#include "CATPLMUpdateActorADP.h"
#include <string>
class HWOSmdUpdateActor : public CATPLMUpdateActorADP
{
  CATDeclareClass;
public:
  HWOSmdUpdateActor(); virtual ~HWOSmdUpdateActor();
  virtual HRESULT GetInDependencies(CATListValCATBaseUnknown_var &oDep, CATListOfInt &oListOfLoadMode);
  virtual HRESULT GetUnitStatus(CATPLMUpdateStatus &oUnitStatus);
  virtual HRESULT UnitPLMUpdate(CATUnicodeString &oDisplayedError);
  virtual HRESULT GetVisibility(ActorVisibility &oVisibility);
private:
  std::string SupportName();
};
#endif
