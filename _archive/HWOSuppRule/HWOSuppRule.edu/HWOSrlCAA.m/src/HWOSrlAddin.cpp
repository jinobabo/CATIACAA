// HWOSrlAddin.cpp (OUT-223 v01) — same pattern as HWOPidAddin (v01)
#include "HWOSrlAddin.h"
#include "CATCreateWorkshop.h"        // [D] NewAccess / SetAccessCommand / AddToolbarView
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOSrlAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOSrlAddin);
MacDeclareHeader(HWOSrlHeader);

HWOSrlAddin::HWOSrlAddin() : CATBaseUnknown() {}
HWOSrlAddin::~HWOSrlAddin() {}

void HWOSrlAddin::CreateCommands()
{
  new HWOSrlHeader("HWOSrlHdr", "HWOSrlCAA", "HWOSrlCmd", (void *)NULL);
}

CATCmdContainer *HWOSrlAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOSrlTlb);
  NewAccess(CATCmdStarter, pStr, HWOSrlStr);
  SetAccessCommand(pStr, "HWOSrlHdr");
  SetAccessChild(pTlb, pStr);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
