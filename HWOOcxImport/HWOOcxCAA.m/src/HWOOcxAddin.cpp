// HWOOcxAddin.cpp - v01.1-R2026x
//   Action Bar (fixed section) "HWO OCX Import" : OCX Check · OCX -> SFD Plates (v02)
//   Same mechanism as HWOStairAddin (built and run on R2026x 2026-12-03)
#include "HWOOcxAddin.h"
#include "CATCreateWorkshop.h"
#include "CATAfrCommandHeader.h"
#include <TIE_CATIAfrGeneralWksAddin.h>

TIE_CATIAfrGeneralWksAddin(HWOOcxAddin);
// late type "HWOOcxAddin" declared in HWOOcxImport.dico
CATImplementClass(HWOOcxAddin, DataExtension, CATBaseUnknown, HWOOcxAddin);

HWOOcxAddin::HWOOcxAddin() : CATBaseUnknown() {}
HWOOcxAddin::~HWOOcxAddin() {}

void HWOOcxAddin::CreateCommands()
{
  // header id, library (module), class, argument, resource file (HWOOcxHeader.CATNls / .CATRsc), state
  CATAfrCommandHeader::CATCreateCommandHeader("HWOOcxCheckHdr", "HWOOcxCAA", "HWOOcxCheckCmd",
                                              (void *)NULL, "HWOOcxHeader", CATFrmAvailable);
  CATAfrCommandHeader::CATCreateCommandHeader("HWOOcxSfdHdr", "HWOOcxCAA", "HWOOcxSfdCmd",
                                              (void *)NULL, "HWOOcxHeader", CATFrmAvailable);       // v02
}

CATCmdContainer * HWOOcxAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, HWOOcxTlb);                  // title : HWOOcxAddin.CATNls
  NewAccess(CATCmdContainer, pFixedSection, AfrActionBarFixedSection);
  AddAccessChild(pFixedSection, pTlb);

  NewAccess(CATCmdStarter, pChk, HWOOcxCheckStr);
  SetAccessCommand(pChk, "HWOOcxCheckHdr");
  SetAccessChild(pTlb, pChk);

  NewAccess(CATCmdStarter, pSfd, HWOOcxSfdStr);                 // v02
  SetAccessCommand(pSfd, "HWOOcxSfdHdr");
  SetAccessNext(pChk, pSfd);

  return pFixedSection;
}
