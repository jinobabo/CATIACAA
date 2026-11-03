// HWOPipeNativeAddin.cpp (v01) — same pattern as HWOCataImportAddin (v03) / HWOSfdImportAddin (v05)
#include "HWOPipeNativeAddin.h"
#include "CATCreateWorkshop.h"        // [D] NewAccess / SetAccessCommand / AddToolbarView
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOPipeNativeAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOPipeNativeAddin);
MacDeclareHeader(HWOPipeNativeHeader);

HWOPipeNativeAddin::HWOPipeNativeAddin() : CATBaseUnknown() {}
HWOPipeNativeAddin::~HWOPipeNativeAddin() {}

void HWOPipeNativeAddin::CreateCommands()
{
  new HWOPipeNativeHeader("HWOPipeNativeHdr",      "HWOPipeNativeCAA", "HWOPipeNativeCmd",      (void *)NULL);
  new HWOPipeNativeHeader("HWOPipeNativeCheckHdr", "HWOPipeNativeCAA", "HWOPipeNativeCheckCmd", (void *)NULL);
}

CATCmdContainer *HWOPipeNativeAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOPipeNativeTlb);
  NewAccess(CATCmdStarter, pStr, HWOPipeNativeStr);
  SetAccessCommand(pStr, "HWOPipeNativeHdr");
  SetAccessChild(pTlb, pStr);
  NewAccess(CATCmdStarter, pStr2, HWOPipeNativeCheckStr);
  SetAccessCommand(pStr2, "HWOPipeNativeCheckHdr");
  SetAccessNext(pStr, pStr2);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
