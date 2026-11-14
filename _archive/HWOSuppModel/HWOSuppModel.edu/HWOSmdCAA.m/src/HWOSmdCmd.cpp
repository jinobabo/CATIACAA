// HWOSmdCmd.cpp (OUT-224 v01) — see header
#include "HWOSmdCmd.h"
#include "HWOSmdCreateDlg.h"
#include "HWOSmdCatia.h"
#include "CATApplicationFrame.h"
#include "CATCreateExternalObject.h"
#include <fstream>

CATCreateClass(HWOSmdCreateCmd);
CATCreateClass(HWOSmdFollowCmd);

HWOSmdCreateCmd::HWOSmdCreateCmd() : CATCommand(NULL, "HWOSmdCreateCmd") {}
HWOSmdCreateCmd::~HWOSmdCreateCmd() {}
CATStatusChangeRC HWOSmdCreateCmd::Activate(CATCommand *, CATNotification *)
{
  CATApplicationFrame *f = CATApplicationFrame::GetFrame();
  HWOSmdCreateDlg *d = new HWOSmdCreateDlg(f ? f->GetMainWindow() : NULL);
  d->Build(); d->SetVisibility(CATDlgShow);
  RequestDelayedDestruction();
  return CATStatusChangeRCCompleted;
}

HWOSmdFollowCmd::HWOSmdFollowCmd() : CATCommand(NULL, "HWOSmdFollowCmd") { RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSmdFollowCmd::~HWOSmdFollowCmd() {}
CATStatusChangeRC HWOSmdFollowCmd::Activate(CATCommand *, CATNotification *)
{
  HWOSmdLog log; HWOSmdContext ctx;
  if (SUCCEEDED(HWOSmdCatia::Init(ctx, log))) {
    std::vector<std::string> only; HWOSmdCatia::SelectedSupportNames(only);
    log.Info(only.empty() ? "all supports of the root" : std::to_string(only.size()) + " selected supports");
    HWOSmdCatia::FollowAll(ctx, only, log);
  }
  std::ofstream(HWOSmdCatia::WorkDir() + "/HWO_SUPP_Follow_Report.txt") << log.text;
  HWOSmdCatia::ShowText("Support Follow", log.text);
  RequestDelayedDestruction();
  return CATStatusChangeRCCompleted;
}
