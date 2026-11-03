// HWOPipeNativeCmd.cpp (v01) — see header. Same command / dialog pattern as HWOCataImport v03.
#include "HWOPipeNativeCmd.h"
#include "HWOPipeNativeBuilder.h"
#include "HWOPipeNativePlan.h"
#include "CATDlgFile.h"
#include "CATDlgNotify.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include <cstdio>
#include <cstdlib>

CATCreateClass(HWOPipeNativeCmd);
CATCreateClass(HWOPipeNativeCheckCmd);

HWOPipeNativeCmd::HWOPipeNativeCmd() : CATCommand(NULL, "HWOPipeNativeCmd"), _build(true), _pFileDlg(NULL) { RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOPipeNativeCmd::HWOPipeNativeCmd(bool iBuild) : CATCommand(NULL, "HWOPipeNativeCmd"), _build(iBuild), _pFileDlg(NULL) { RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOPipeNativeCmd::~HWOPipeNativeCmd() { if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; } }
HWOPipeNativeCheckCmd::HWOPipeNativeCheckCmd() : HWOPipeNativeCmd(false) {}
HWOPipeNativeCheckCmd::~HWOPipeNativeCheckCmd() {}

CATStatusChangeRC HWOPipeNativeCmd::Activate(CATCommand *, CATNotification *)
{
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
  _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOPipeNativeFile", CATDlgWndModal);
  CATUnicodeString filter[] = { "HWO piping native build script (*.hnb)" }, ext[] = { "*.hnb" };
  _pFileDlg->SetFilterStrings(filter, ext, 1);
  _pFileDlg->SetTitle(_build ? "AVEVA REV/DATAL -> CATIA native piping" : "HWO piping build script check");
  AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOPipeNativeCmd::OnFileOK, NULL);
  AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOPipeNativeCmd::OnFileCancel, NULL);
  _pFileDlg->SetVisibility(CATDlgShow);
  return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOPipeNativeCmd::Cancel(CATCommand *, CATNotification *) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
void HWOPipeNativeCmd::OnFileCancel(CATCommand *, CATNotification *, CATCommandClientData) { _pFileDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }
void HWOPipeNativeCmd::OnFileOK(CATCommand *, CATNotification *, CATCommandClientData)
{
  CATUnicodeString path; _pFileDlg->GetSelection(path); _pFileDlg->SetVisibility(CATDlgHide);
  ShowText(_build ? "AVEVA REV/DATAL -> CATIA native piping" : "HWO piping build script check", RunFile(path.ConvertToChar(), _build));
  RequestDelayedDestruction();
}
void HWOPipeNativeCmd::ShowText(const std::string &iTitle, const std::string &iText)
{
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  std::string t = iText.size() > 6000 ? iText.substr(0, 6000) + "\n... (full text in the report file)" : iText;
  CATDlgNotify *pN = new CATDlgNotify(pFrame ? pFrame->GetMainWindow() : NULL, "HWOPipeNativeNotify", CATDlgNfyInformation);
  pN->DisplayBlocked(CATUnicodeString(t.c_str()), CATUnicodeString(iTitle.c_str()));
  pN->RequestDelayedDestruction();
}
static std::string WorkDir()
{
  const char *w = getenv("HWO_PN_WORKDIR"); if (w && *w) return w;
  const char *t = getenv("TEMP"); if (t && *t) return t;
  return ".";
}

std::string HWOPipeNativeCmd::RunFile(const std::string &iPath, bool iBuild)
{
  std::string out = "Build script: " + iPath + "\n", err;
  HWOPN::Plan P;
  if (!HWOPN::ReadPlan(iPath, P, err)) return out + "READ ERROR: " + err + "\n";
  HWOPN::CheckResult C = HWOPN::Check(P);
  out += HWOPN::Summary(P, C);
  if (iBuild)
  {
    HWOPNOptions opt;
    if (const char *t = getenv("HWO_PN_PART_TYPE")) if (*t) opt.partType = t;
    if (const char *m = getenv("HWO_PN_MAX_LINES")) opt.maxLines = atoi(m);
    CATIPLMProducts_var spFather; std::string msg;
    if (FAILED(HWOPipeNativeBuilder::FatherFromUIActive(spFather, msg))) return out + "CATIA: " + msg + "\n";
    HWOPNReport rep;
    HRESULT hr = HWOPipeNativeBuilder::Build(P, spFather, opt, rep);
    out += std::string(SUCCEEDED(hr) ? (hr == S_OK ? "BUILD OK\n" : "BUILD WITH REMARKS\n") : "BUILD FAILED\n") + rep.Text();
  }
  if (FILE *f = fopen((WorkDir() + "/HWO_PipeNative_Report.txt").c_str(), "wb")) { fputs(out.c_str(), f); fclose(f); }
  return out;
}
