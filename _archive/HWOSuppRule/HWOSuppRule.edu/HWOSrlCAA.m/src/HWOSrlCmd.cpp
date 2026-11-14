// HWOSrlCmd.cpp (OUT-223 v01) — see header. Command / file dialog pattern as HWOPipeInstDwg v01.
#include "HWOSrlCmd.h"
#include "HWOSrlDlg.h"
#include "HWOSrlModel.h"
#include "CATDlgFile.h"
#include "CATDlgNotify.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATListOfCATUnicodeString.h"
#include "CATPipSessionServicesProvider.h"      // [C] CATPipeTubeDesignUseItf
#include "CATIPipSessionResourcesMgr.h"         // [C] GetSpecNames(CATListValCATUnicodeString&)
#include "CATCreateExternalObject.h"
#include <cstdlib>
#include <fstream>

CATCreateClass(HWOSrlCmd);

HWOSrlCmd::HWOSrlCmd() : CATCommand(NULL, "HWOSrlCmd"), _pFileDlg(NULL) { RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSrlCmd::~HWOSrlCmd() { if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; } }

std::string HWOSrlCmd::DefaultBookPath()
{
  const char *p = getenv("HWO_SUPP_RULE"); return (p && *p) ? std::string(p) : std::string();
}

std::vector<std::string> HWOSrlCmd::SessionPipeSpecs()
{
  std::vector<std::string> v;
  CATIPipSessionResourcesMgr *mgr = NULL;
  if (SUCCEEDED(CATPipSessionServicesProvider::GetSessionResourcesMgr(mgr)) && mgr) {        // [C]
    CATListValCATUnicodeString names;
    if (SUCCEEDED(mgr->GetSpecNames(names)))                                                 // [C] ; [E] specs of the Piping Design resource set of the session
      for (int i = 1; i <= names.Size(); ++i) v.push_back(names[i].ConvertToChar());
    mgr->Release();
  }
  return v;
}

CATStatusChangeRC HWOSrlCmd::Activate(CATCommand *, CATNotification *)
{
  std::string p = DefaultBookPath();
  if (!p.empty()) { Open(p); RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
  _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOSrlBook", CATDlgWndModal);
  CATUnicodeString filter[] = { "HWO support rule book (*.hsr)" }, ext[] = { "*.hsr" };
  _pFileDlg->SetFilterStrings(filter, ext, 1);
  _pFileDlg->SetTitle("Support Design Rules - rule book (new name = new book)");
  AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOSrlCmd::OnFileOK, NULL);
  AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOSrlCmd::OnFileCancel, NULL);
  _pFileDlg->SetVisibility(CATDlgShow);
  return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOSrlCmd::Cancel(CATCommand *, CATNotification *) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
void HWOSrlCmd::OnFileCancel(CATCommand *, CATNotification *, CATCommandClientData) { _pFileDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }
void HWOSrlCmd::OnFileOK(CATCommand *, CATNotification *, CATCommandClientData)
{
  CATUnicodeString path; _pFileDlg->GetSelection(path); _pFileDlg->SetVisibility(CATDlgHide);
  Open(path.ConvertToChar());
  RequestDelayedDestruction();
}
void HWOSrlCmd::Open(const std::string &iPath)
{
  HWOSRL::RuleBook b; std::string err;
  std::ifstream test(iPath.c_str());
  if (test.good()) { test.close(); if (!HWOSRL::ReadBook(iPath, b, err)) b = HWOSRL::RuleBook(); }
  if (b.project.empty()) { const char *pr = getenv("HWO_PROJECT"); b.project = pr ? pr : "PROJECT"; }
  if (b.ship.empty()) { const char *sh = getenv("HWO_SHIP"); b.ship = sh ? sh : "SHIP"; }
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  HWOSrlDlg *dlg = new HWOSrlDlg(pFrame ? pFrame->GetMainWindow() : NULL, iPath, b, SessionPipeSpecs());
  dlg->Build();
  dlg->SetVisibility(CATDlgShow);
  if (!err.empty()) { CATDlgNotify *n = new CATDlgNotify(pFrame ? pFrame->GetMainWindow() : NULL, "HWOSrlErr", CATDlgNfyInformation);
    n->DisplayBlocked(CATUnicodeString(("Rule book not read: " + err).c_str()), CATUnicodeString("Support Design Rules")); n->RequestDelayedDestruction(); }
}
