//===========================================================================
// HWOGeneralAdn.cpp
//   General workshop addin of the HWOCAA framework.
//   Adds the "HWO" section to the fixed area of the Action Bar (all apps).
//   New HWO commands: 1) add a header in CreateCommands
//                     2) add a starter in CreateToolbars
//                     3) add Title/Icon in HWOGeneralAddinHeader.CATNls/.CATRsc
//===========================================================================
#include "HWOGeneralAdn.h"

// ApplicationFrame
#include "CATCreateWorkshop.h"
#include "CATAfrCommandHeader.h"

// Implemented interface (TIE provided by AfrInterfaces)
#include <TIE_CATIAfrGeneralWksAddin.h>
TIE_CATIAfrGeneralWksAddin(HWOGeneralAdn);

// Late type "HWOGeneralAddin" is declared in HWOCAA.dico
CATImplementClass(HWOGeneralAdn, DataExtension, CATBaseUnknown, HWOGeneralAddin);

HWOGeneralAdn::HWOGeneralAdn()
{
}

HWOGeneralAdn::~HWOGeneralAdn()
{
}

void HWOGeneralAdn::CreateCommands()
{
  // Header id, library (module), class, argument, resource file, state
  CATAfrCommandHeader::CATCreateCommandHeader("HWOHelloHdr",
                                              "HWOHelloCmd",
                                              "HWOHelloCmd",
                                              (void *)NULL,
                                              "HWOGeneralAddinHeader",
                                              CATFrmAvailable);
}

CATCmdContainer * HWOGeneralAdn::CreateToolbars()
{
  // Section title : HWOGeneralAdn.CATNls (HWOTlb.Title)
  NewAccess(CATCmdContainer, pHWOTlb, HWOTlb);

  NewAccess(CATCmdContainer, pFixedSection, AfrActionBarFixedSection);
  AddAccessChild(pFixedSection, pHWOTlb);

  NewAccess(CATCmdStarter, pHWOHelloStr, HWOHelloStr);
  SetAccessCommand(pHWOHelloStr, "HWOHelloHdr");
  SetAccessChild(pHWOTlb, pHWOHelloStr);

  return pFixedSection;
}
