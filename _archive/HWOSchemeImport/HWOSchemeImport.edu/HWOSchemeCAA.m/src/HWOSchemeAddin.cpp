// HWOSchemeAddin.cpp - v01 : 3 commands (Check / SFD / SDD from an AM Hull Scheme folder)
#include "HWOSchemeAddin.h"
#include "CATCreateWorkshop.h"        // NewAccess / SetAccessCommand / AddToolbarView  [D] (CATAfrFoundation)
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOSchemeAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOSchemeAddin);
MacDeclareHeader(HWOSchemeHeader);    // HWOSchemeHeader.CATNls / .CATRsc

HWOSchemeAddin::HWOSchemeAddin() : CATBaseUnknown() {}
HWOSchemeAddin::~HWOSchemeAddin() {}

void HWOSchemeAddin::CreateCommands()
{
  new HWOSchemeHeader("HWOSchemeCheckHdr", "HWOSchemeCAA", "HWOSchemeCmd",    (void *)NULL);
  new HWOSchemeHeader("HWOSchemeSfdHdr",   "HWOSchemeCAA", "HWOSchemeSfdCmd", (void *)NULL);
  new HWOSchemeHeader("HWOSchemeSddHdr",   "HWOSchemeCAA", "HWOSchemeSddCmd", (void *)NULL);
}

CATCmdContainer * HWOSchemeAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOSchemeTlb);
  NewAccess(CATCmdStarter, pS1, HWOSchemeCheckStr); SetAccessCommand(pS1, "HWOSchemeCheckHdr"); SetAccessChild(pTlb, pS1);
  NewAccess(CATCmdStarter, pS2, HWOSchemeSfdStr);   SetAccessCommand(pS2, "HWOSchemeSfdHdr");   SetAccessNext(pS1, pS2);
  NewAccess(CATCmdStarter, pS3, HWOSchemeSddStr);   SetAccessCommand(pS3, "HWOSchemeSddHdr");   SetAccessNext(pS2, pS3);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
