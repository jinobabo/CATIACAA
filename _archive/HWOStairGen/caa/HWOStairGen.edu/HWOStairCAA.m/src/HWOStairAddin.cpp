// HWOStairAddin.cpp — v02 toolbar "HWO Steel Outfitting": "Steel Stair" (SFD part) + "Steel Stair SDD" (SDD products)
#include "HWOStairAddin.h"
#include "CATCreateWorkshop.h"        // NewAccess / SetAccessCommand / AddToolbarView  [D] (CATAfrFoundation)
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOStairAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOStairAddin);
MacDeclareHeader(HWOStairHeader);     // resources: HWOStairHeader.CATNls

HWOStairAddin::HWOStairAddin() : CATBaseUnknown() {}
HWOStairAddin::~HWOStairAddin() {}

void HWOStairAddin::CreateCommands()
{
  new HWOStairHeader("HWOStairHdr",    "HWOStairCAA", "HWOStairCmd",    (void *)NULL);
  new HWOStairHeader("HWOStairSddHdr", "HWOStairCAA", "HWOStairSddCmd", (void *)NULL);   // v02
}

CATCmdContainer * HWOStairAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOStairTlb);
  NewAccess(CATCmdStarter,   pStr, HWOStairStr);
  SetAccessCommand(pStr, "HWOStairHdr");
  SetAccessChild(pTlb, pStr);
  NewAccess(CATCmdStarter,   pSdd, HWOStairSddStr);           // v02
  SetAccessCommand(pSdd, "HWOStairSddHdr");
  SetAccessNext(pStr, pSdd);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
