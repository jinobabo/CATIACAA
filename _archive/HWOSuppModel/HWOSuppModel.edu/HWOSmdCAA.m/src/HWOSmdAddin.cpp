// HWOSmdAddin.cpp (OUT-224 v01) — same pattern as HWOPidAddin (v01)
#include "HWOSmdAddin.h"
#include "CATCreateWorkshop.h"
#include "CATAfrCommandHeader.h"
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOSmdAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOSmdAddin);
MacDeclareHeader(HWOSmdHeader);

HWOSmdAddin::HWOSmdAddin() : CATBaseUnknown() {}
HWOSmdAddin::~HWOSmdAddin() {}
void HWOSmdAddin::CreateCommands()
{
  new HWOSmdHeader("HWOSmdCreateHdr", "HWOSmdCAA", "HWOSmdCreateCmd", (void *)NULL);
  new HWOSmdHeader("HWOSmdFollowHdr", "HWOSmdCAA", "HWOSmdFollowCmd", (void *)NULL);
}
CATCmdContainer *HWOSmdAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOSmdTlb);
  NewAccess(CATCmdStarter, p1, HWOSmdCreateStr); SetAccessCommand(p1, "HWOSmdCreateHdr"); SetAccessChild(pTlb, p1);
  NewAccess(CATCmdStarter, p2, HWOSmdFollowStr); SetAccessCommand(p2, "HWOSmdFollowHdr"); SetAccessNext(p1, p2);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
