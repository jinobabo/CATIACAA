// HWOSfdImportAddin.cpp — v05 (v04 + STEP-model commands and STEP-file commands: SFD / SDD / check)
#include "HWOSfdImportAddin.h"
#include "CATCreateWorkshop.h"        // NewAccess / SetAccessCommand / AddToolbarView macros  [D] (CATAfrFoundation)
#include "CATAfrCommandHeader.h"      // [C] CATAfrFoundation
#include "TIE_CATIAfrGeneralWksAddin.h"

CATImplementClass(HWOSfdImportAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(HWOSfdImportAddin);

// Command header : resource file HWOSfdImportHeader.CATNls/.CATRsc (CNext/resources/msgcatalog)
MacDeclareHeader(HWOSfdImportHeader);

HWOSfdImportAddin::HWOSfdImportAddin() : CATBaseUnknown() {}
HWOSfdImportAddin::~HWOSfdImportAddin() {}

void HWOSfdImportAddin::CreateCommands()
{
  // command class HWOSfdImportCmd in library HWOSfdImportCAA, header id "HWOSfdImportHdr"
  new HWOSfdImportHeader("HWOSfdImportHdr", "HWOSfdImportCAA", "HWOSfdImportCmd", (void *)NULL);
  // v04: same CSV, SDD target (run with the SDD assembly open)
  new HWOSfdImportHeader("HWOSddImportHdr", "HWOSfdImportCAA", "HWOSddImportCmd", (void *)NULL);
  // v05 (option C): select the product created by the native STEP import, then run
  new HWOSfdImportHeader("HWOStepCheckHdr",  "HWOSfdImportCAA", "HWOStepRecognizeCmd", (void *)NULL);
  new HWOSfdImportHeader("HWOSfdStepHdr",    "HWOSfdImportCAA", "HWOSfdStepImportCmd", (void *)NULL);
  new HWOSfdImportHeader("HWOSddStepHdr",    "HWOSfdImportCAA", "HWOSddStepImportCmd", (void *)NULL);
  // v05: one click from a .stp file (C++ STEP reader, no native import / selection needed)
  new HWOSfdImportHeader("HWOStepFileCheckHdr", "HWOSfdImportCAA", "HWOStepFileCheckCmd", (void *)NULL);
  new HWOSfdImportHeader("HWOSfdStepFileHdr",   "HWOSfdImportCAA", "HWOSfdStepFileCmd",   (void *)NULL);
  new HWOSfdImportHeader("HWOSddStepFileHdr",   "HWOSfdImportCAA", "HWOSddStepFileCmd",   (void *)NULL);
}

CATCmdContainer * HWOSfdImportAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb,  HWOSfdImportTlb);
  NewAccess(CATCmdStarter,   pStr,  HWOSfdImportStr);
  SetAccessCommand(pStr, "HWOSfdImportHdr");
  SetAccessChild(pTlb, pStr);
  NewAccess(CATCmdStarter,   pStr2, HWOSddImportStr);   // v04
  SetAccessCommand(pStr2, "HWOSddImportHdr");
  SetAccessNext(pStr, pStr2);
  NewAccess(CATCmdStarter,   pStr3, HWOStepCheckStr);   // v05
  SetAccessCommand(pStr3, "HWOStepCheckHdr");
  SetAccessNext(pStr2, pStr3);
  NewAccess(CATCmdStarter,   pStr4, HWOSfdStepStr);
  SetAccessCommand(pStr4, "HWOSfdStepHdr");
  SetAccessNext(pStr3, pStr4);
  NewAccess(CATCmdStarter,   pStr5, HWOSddStepStr);
  SetAccessCommand(pStr5, "HWOSddStepHdr");
  SetAccessNext(pStr4, pStr5);
  NewAccess(CATCmdStarter,   pStr6, HWOStepFileCheckStr); // v05 STEP file
  SetAccessCommand(pStr6, "HWOStepFileCheckHdr");
  SetAccessNext(pStr5, pStr6);
  NewAccess(CATCmdStarter,   pStr7, HWOSfdStepFileStr);
  SetAccessCommand(pStr7, "HWOSfdStepFileHdr");
  SetAccessNext(pStr6, pStr7);
  NewAccess(CATCmdStarter,   pStr8, HWOSddStepFileStr);
  SetAccessCommand(pStr8, "HWOSddStepFileHdr");
  SetAccessNext(pStr7, pStr8);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
