// HWOMidAddin.cpp - v02-R2026x
//   Action Bar (fixed section) "HWO Midship" : Midship SFD
//   Same mechanism as HWOSchemeAddin / HWOOcxAddin / HWOStairAddin (built and run on R2026x 2026-12-03 / 12-08)
//   v01 (MacDeclareHeader + Implementation + AddToolbarView) was never built -> replaced.
#include "HWOMidAddin.h"
#include "CATCreateWorkshop.h"
#include "CATAfrCommandHeader.h"
#include <TIE_CATIAfrGeneralWksAddin.h>

TIE_CATIAfrGeneralWksAddin(HWOMidAddin);
// late type "HWOMidAddin" declared in HWOMidshipGen.dico
CATImplementClass(HWOMidAddin, DataExtension, CATBaseUnknown, HWOMidAddin);

HWOMidAddin::HWOMidAddin() : CATBaseUnknown() {}
HWOMidAddin::~HWOMidAddin() {}

void HWOMidAddin::CreateCommands()
{
  // header id, library (module), class, argument, resource file (HWOMidHeader.CATNls / .CATRsc), state
  CATAfrCommandHeader::CATCreateCommandHeader("HWOMidHdr", "HWOMidshipCAA", "HWOMidCmd",
                                              (void *)NULL, "HWOMidHeader", CATFrmAvailable);
}

CATCmdContainer * HWOMidAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOMidTlb);                   // title : HWOMidAddin.CATNls
  NewAccess(CATCmdContainer, pFixedSection, AfrActionBarFixedSection);
  AddAccessChild(pFixedSection, pTlb);

  NewAccess(CATCmdStarter, pStr, HWOMidStr);
  SetAccessCommand(pStr, "HWOMidHdr");
  SetAccessChild(pTlb, pStr);

  return pFixedSection;
}
