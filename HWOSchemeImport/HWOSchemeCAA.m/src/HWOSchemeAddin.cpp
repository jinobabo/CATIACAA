// HWOSchemeAddin.cpp - v02-R2026x
//   Action Bar (fixed section) "HWO AM Scheme" : Scheme Check · Scheme to SFD · Scheme to SDD
//   Same mechanism as HWOStairAddin / HWOOcxAddin (built and run on R2026x 2026-12-03 / 12-08)
#include "HWOSchemeAddin.h"
#include "CATCreateWorkshop.h"
#include "CATAfrCommandHeader.h"
#include <TIE_CATIAfrGeneralWksAddin.h>

TIE_CATIAfrGeneralWksAddin(HWOSchemeAddin);
// late type "HWOSchemeAddin" declared in HWOSchemeImport.dico
CATImplementClass(HWOSchemeAddin, DataExtension, CATBaseUnknown, HWOSchemeAddin);

HWOSchemeAddin::HWOSchemeAddin() : CATBaseUnknown() {}
HWOSchemeAddin::~HWOSchemeAddin() {}

void HWOSchemeAddin::CreateCommands()
{
  // header id, library (module), class, argument, resource file (HWOSchemeHeader.CATNls / .CATRsc), state
  CATAfrCommandHeader::CATCreateCommandHeader("HWOSchemeCheckHdr", "HWOSchemeCAA", "HWOSchemeCmd",
                                              (void *)NULL, "HWOSchemeHeader", CATFrmAvailable);
  CATAfrCommandHeader::CATCreateCommandHeader("HWOSchemeSfdHdr", "HWOSchemeCAA", "HWOSchemeSfdCmd",
                                              (void *)NULL, "HWOSchemeHeader", CATFrmAvailable);
  CATAfrCommandHeader::CATCreateCommandHeader("HWOSchemeSddHdr", "HWOSchemeCAA", "HWOSchemeSddCmd",
                                              (void *)NULL, "HWOSchemeHeader", CATFrmAvailable);
}

CATCmdContainer * HWOSchemeAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOSchemeTlb);               // title : HWOSchemeAddin.CATNls
  NewAccess(CATCmdContainer, pFixedSection, AfrActionBarFixedSection);
  AddAccessChild(pFixedSection, pTlb);

  NewAccess(CATCmdStarter, pChk, HWOSchemeCheckStr);
  SetAccessCommand(pChk, "HWOSchemeCheckHdr");
  SetAccessChild(pTlb, pChk);

  NewAccess(CATCmdStarter, pSfd, HWOSchemeSfdStr);
  SetAccessCommand(pSfd, "HWOSchemeSfdHdr");
  SetAccessNext(pChk, pSfd);

  NewAccess(CATCmdStarter, pSdd, HWOSchemeSddStr);
  SetAccessCommand(pSdd, "HWOSchemeSddHdr");
  SetAccessNext(pSfd, pSdd);

  return pFixedSection;
}
