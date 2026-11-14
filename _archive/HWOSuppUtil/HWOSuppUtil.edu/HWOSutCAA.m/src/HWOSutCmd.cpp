// HWOSutCmd.cpp (OUT-225 v01)
#include "HWOSutCmd.h"
#include "HWOSutDlg.h"
#include "CATApplicationFrame.h"
#include "CATCreateExternalObject.h"
CATCreateClass(HWOSutCmd);
HWOSutCmd::HWOSutCmd() : CATCommand(NULL, "HWOSutCmd") {}
HWOSutCmd::~HWOSutCmd() {}
CATStatusChangeRC HWOSutCmd::Activate(CATCommand *, CATNotification *)
{
  CATApplicationFrame *f = CATApplicationFrame::GetFrame();
  HWOSutDlg *d = new HWOSutDlg(f ? f->GetMainWindow() : NULL);
  d->Build(); d->SetVisibility(CATDlgShow);
  RequestDelayedDestruction();
  return CATStatusChangeRCCompleted;
}
