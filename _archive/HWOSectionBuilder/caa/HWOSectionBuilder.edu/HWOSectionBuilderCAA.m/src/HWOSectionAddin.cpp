// HWOSectionAddin.cpp — v01
#include "HWOSectionAddin.h"
#include "CATCreateWorkshop.h"        // NewAccess / SetAccessCommand / AddToolbarView  [D] (CATAfrFoundation)
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOSectionAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOSectionAddin);
MacDeclareHeader(HWOSectionHeader);

HWOSectionAddin::HWOSectionAddin() : CATBaseUnknown() {}
HWOSectionAddin::~HWOSectionAddin() {}

void HWOSectionAddin::CreateCommands()
{
    new HWOSectionHeader("HWOSectionCheckHdr", "HWOSectionBuilderCAA", "HWOSectionCheckCmd", (void*)NULL);
    new HWOSectionHeader("HWOSectionBuildHdr", "HWOSectionBuilderCAA", "HWOSectionBuildCmd", (void*)NULL);
}

CATCmdContainer* HWOSectionAddin::CreateToolbars()
{
    NewAccess(CATCmdContainer, pTlb, HWOSectionTlb);
    NewAccess(CATCmdStarter, pS1, HWOSectionCheckStr); SetAccessCommand(pS1, "HWOSectionCheckHdr"); SetAccessChild(pTlb, pS1);
    NewAccess(CATCmdStarter, pS2, HWOSectionBuildStr); SetAccessCommand(pS2, "HWOSectionBuildHdr"); SetAccessNext(pS1, pS2);
    AddToolbarView(pTlb, 1, Right);
    return pTlb;
}
