// HWOCataImportAddin.cpp (v03) — same pattern as HWOSfdImportAddin (v05)
#include "HWOCataImportAddin.h"
#include "CATCreateWorkshop.h"        // [D] NewAccess / SetAccessCommand / AddToolbarView
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOCataImportAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOCataImportAddin);
MacDeclareHeader(HWOCataImportHeader);

HWOCataImportAddin::HWOCataImportAddin() : CATBaseUnknown() {}
HWOCataImportAddin::~HWOCataImportAddin() {}

void HWOCataImportAddin::CreateCommands()
{
  new HWOCataImportHeader("HWOCataImportHdr", "HWOCataImportCAA", "HWOCataImportCmd", (void *)NULL);
  new HWOCataImportHeader("HWOCataCheckHdr",  "HWOCataImportCAA", "HWOCataCheckCmd",  (void *)NULL);
}

CATCmdContainer *HWOCataImportAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOCataImportTlb);
  NewAccess(CATCmdStarter, pStr, HWOCataImportStr);
  SetAccessCommand(pStr, "HWOCataImportHdr");
  SetAccessChild(pTlb, pStr);
  NewAccess(CATCmdStarter, pStr2, HWOCataCheckStr);
  SetAccessCommand(pStr2, "HWOCataCheckHdr");
  SetAccessNext(pStr, pStr2);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
