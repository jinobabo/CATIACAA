// HWOSutAddin.cpp (OUT-225 v01) — same pattern as HWOPidAddin (v01)
#include "HWOSutAddin.h"
#include "CATCreateWorkshop.h"
#include "CATAfrCommandHeader.h"
#include "TIE_CATIAfrGeneralWksAddin.h"
CATImplementClass(HWOSutAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOSutAddin);
MacDeclareHeader(HWOSutHeader);
HWOSutAddin::HWOSutAddin() : CATBaseUnknown() {}
HWOSutAddin::~HWOSutAddin() {}
void HWOSutAddin::CreateCommands() { new HWOSutHeader("HWOSutHdr", "HWOSutCAA", "HWOSutCmd", (void *)NULL); }
CATCmdContainer *HWOSutAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOSutTlb);
  NewAccess(CATCmdStarter, p1, HWOSutStr); SetAccessCommand(p1, "HWOSutHdr"); SetAccessChild(pTlb, p1);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
