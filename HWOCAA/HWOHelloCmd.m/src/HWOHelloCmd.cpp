//===========================================================================
// HWOHelloCmd.cpp
//===========================================================================
#include "HWOHelloCmd.h"

// ApplicationFrame
#include "CATApplicationFrame.h"

// Dialog
#include "CATDlgWindow.h"
#include "CATDlgNotify.h"

// System
#include "CATUnicodeString.h"

// Enables the instantiation of this command by its class name
// (used by the command header).
#include "CATCreateExternalObject.h"
CATCreateClass(HWOHelloCmd);

HWOHelloCmd::HWOHelloCmd() : CATCommand(NULL, "HWOHelloCmd")
{
  CATDlgWindow * pMainWindow = NULL;
  CATApplicationFrame * pFrame = CATApplicationFrame::GetFrame();
  if (NULL != pFrame) pMainWindow = pFrame->GetMainWindow();

  if (NULL != pMainWindow)
  {
    CATDlgNotify * pNotify = new CATDlgNotify(pMainWindow, "HWOHelloNotify",
                                              CATDlgNfyInformation | CATDlgNfyOK);
    pNotify->DisplayBlocked(CATUnicodeString("Hello CAA R2026x!\n\nHWOCAA framework is loaded."),
                            CATUnicodeString("HWO Hello CAA"));
    pNotify->RequestDelayedDestruction();
  }

  // One-shot command
  RequestDelayedDestruction();
}

HWOHelloCmd::~HWOHelloCmd()
{
}
