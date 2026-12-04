// HWOMidAddin.cpp - v01 toolbar "HWO Hull Structure" : "Midship SFD"
#include "HWOMidAddin.h"
#include "CATCreateWorkshop.h"        // NewAccess / SetAccessCommand / AddToolbarView  [D] (CATAfrFoundation)
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOMidAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOMidAddin);
MacDeclareHeader(HWOMidHeader);       // resources : HWOMidHeader.CATNls / HWOMidHeader.CATRsc

HWOMidAddin::HWOMidAddin() : CATBaseUnknown() {}
HWOMidAddin::~HWOMidAddin() {}

void HWOMidAddin::CreateCommands()
{
  new HWOMidHeader("HWOMidHdr", "HWOMidshipCAA", "HWOMidCmd", (void *)NULL);
}

CATCmdContainer * HWOMidAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOMidTlb);
  NewAccess(CATCmdStarter,   pStr, HWOMidStr);
  SetAccessCommand(pStr, "HWOMidHdr");
  SetAccessChild(pTlb, pStr);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
