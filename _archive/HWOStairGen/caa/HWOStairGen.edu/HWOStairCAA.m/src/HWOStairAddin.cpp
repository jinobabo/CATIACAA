// HWOStairAddin.cpp — toolbar "HWO Steel Outfitting" with the "Steel Stair" command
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
  new HWOStairHeader("HWOStairHdr", "HWOStairCAA", "HWOStairCmd", (void *)NULL);
}

CATCmdContainer * HWOStairAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOStairTlb);
  NewAccess(CATCmdStarter,   pStr, HWOStairStr);
  SetAccessCommand(pStr, "HWOStairHdr");
  SetAccessChild(pTlb, pStr);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
