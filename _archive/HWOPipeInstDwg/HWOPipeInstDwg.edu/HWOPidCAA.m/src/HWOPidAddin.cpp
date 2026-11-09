// HWOPidAddin.cpp (v01) — same pattern as HWOPipeNativeAddin (v01) / HWOCataImportAddin (v03)
#include "HWOPidAddin.h"
#include "CATCreateWorkshop.h"        // [D] NewAccess / SetAccessCommand / AddToolbarView
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOPidAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOPidAddin);
MacDeclareHeader(HWOPidHeader);

HWOPidAddin::HWOPidAddin() : CATBaseUnknown() {}
HWOPidAddin::~HWOPidAddin() {}

void HWOPidAddin::CreateCommands()
{
  new HWOPidHeader("HWOPidHdr",        "HWOPidCAA", "HWOPidCmd",        (void *)NULL);
  new HWOPidHeader("HWOPidPreviewHdr", "HWOPidCAA", "HWOPidPreviewCmd", (void *)NULL);
}

CATCmdContainer *HWOPidAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOPidTlb);
  NewAccess(CATCmdStarter, pStr, HWOPidStr);
  SetAccessCommand(pStr, "HWOPidHdr");
  SetAccessChild(pTlb, pStr);
  NewAccess(CATCmdStarter, pStr2, HWOPidPreviewStr);
  SetAccessCommand(pStr2, "HWOPidPreviewHdr");
  SetAccessNext(pStr, pStr2);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
