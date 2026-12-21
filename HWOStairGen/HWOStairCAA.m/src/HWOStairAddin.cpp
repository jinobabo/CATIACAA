// HWOStairAddin.cpp - v02-R2026x
//   Action Bar (fixed section) "HWO Steel Outfitting" : Steel Stair (SFD) + Steel Stair SDD
//   Same mechanism as HWOCAA/HWOGeneralAdn (built and run on R2026x 2026-12-03)
#include "HWOStairAddin.h"
#include "CATCreateWorkshop.h"
#include "CATAfrCommandHeader.h"
#include <TIE_CATIAfrGeneralWksAddin.h>

TIE_CATIAfrGeneralWksAddin(HWOStairAddin);
// late type "HWOStairAddin" declared in HWOStairGen.dico
CATImplementClass(HWOStairAddin, DataExtension, CATBaseUnknown, HWOStairAddin);

HWOStairAddin::HWOStairAddin() : CATBaseUnknown() {}
HWOStairAddin::~HWOStairAddin() {}

void HWOStairAddin::CreateCommands()
{
  // header id, library (module), class, argument, resource file (HWOStairHeader.CATNls), state
  CATAfrCommandHeader::CATCreateCommandHeader("HWOStairHdr",    "HWOStairCAA", "HWOStairCmd",
                                              (void *)NULL, "HWOStairHeader", CATFrmAvailable);
  CATAfrCommandHeader::CATCreateCommandHeader("HWOStairSddHdr", "HWOStairCAA", "HWOStairSddCmd",
                                              (void *)NULL, "HWOStairHeader", CATFrmAvailable);
}

CATCmdContainer * HWOStairAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOStairTlb);               // title : HWOStairAddin.CATNls
  NewAccess(CATCmdContainer, pFixedSection, AfrActionBarFixedSection);
  AddAccessChild(pFixedSection, pTlb);

  NewAccess(CATCmdStarter, pStr, HWOStairStr);
  SetAccessCommand(pStr, "HWOStairHdr");
  SetAccessChild(pTlb, pStr);

  NewAccess(CATCmdStarter, pSdd, HWOStairSddStr);
  SetAccessCommand(pSdd, "HWOStairSddHdr");
  SetAccessNext(pStr, pSdd);

  return pFixedSection;
}
