// HWOPidCmd.cpp (v01) — see header. Same command / dialog pattern as HWOPipeNative v01.
#include "HWOPidCmd.h"
#include "HWOPidCatia.h"
#include "CATIDftDrawing.h"
#include "CATIDftSheet.h"
#include "CATIDftView.h"
#include "CATIUnknownList.h"
#include "CATIPLMNavOccurrence.h"
#include "CATDlgFile.h"
#include "CATDlgNotify.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include <cstdio>
#include <cstdlib>

CATCreateClass(HWOPidCmd);
CATCreateClass(HWOPidPreviewCmd);

HWOPidCmd::HWOPidCmd() : CATCommand(NULL, "HWOPidCmd"), _write(true), _pFileDlg(NULL) { RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOPidCmd::HWOPidCmd(bool iWrite) : CATCommand(NULL, "HWOPidCmd"), _write(iWrite), _pFileDlg(NULL) { RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOPidCmd::~HWOPidCmd() { if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; } }
HWOPidPreviewCmd::HWOPidPreviewCmd() : HWOPidCmd(false) {}
HWOPidPreviewCmd::~HWOPidPreviewCmd() {}

CATStatusChangeRC HWOPidCmd::Activate(CATCommand *, CATNotification *)
{
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
  _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOPidRuleFile", CATDlgWndModal);
  CATUnicodeString filter[] = { "HWO install drawing rule (*.hidr)" }, ext[] = { "*.hidr" };
  _pFileDlg->SetFilterStrings(filter, ext, 1);
  _pFileDlg->SetTitle(_write ? "Pipe install drawing - select rule" : "Install drawing preview - select rule");
  AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOPidCmd::OnFileOK, NULL);
  AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOPidCmd::OnFileCancel, NULL);
  _pFileDlg->SetVisibility(CATDlgShow);
  return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOPidCmd::Cancel(CATCommand *, CATNotification *) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
void HWOPidCmd::OnFileCancel(CATCommand *, CATNotification *, CATCommandClientData) { _pFileDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }
void HWOPidCmd::OnFileOK(CATCommand *, CATNotification *, CATCommandClientData)
{
  CATUnicodeString path; _pFileDlg->GetSelection(path); _pFileDlg->SetVisibility(CATDlgHide);
  ShowText(_write ? "Pipe install drawing" : "Install drawing preview", Run(path.ConvertToChar(), _write));
  RequestDelayedDestruction();
}
void HWOPidCmd::ShowText(const std::string &iTitle, const std::string &iText)
{
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  std::string t = iText.size() > 6000 ? iText.substr(0, 6000) + "\n... (full text in the report file)" : iText;
  CATDlgNotify *pN = new CATDlgNotify(pFrame ? pFrame->GetMainWindow() : NULL, "HWOPidNotify", CATDlgNfyInformation);
  pN->DisplayBlocked(CATUnicodeString(t.c_str()), CATUnicodeString(iTitle.c_str()));
  pN->RequestDelayedDestruction();
}
static std::string WorkDir()
{
  const char *w = getenv("HWO_PID_WORKDIR"); if (w && *w) return w;
  const char *t = getenv("TEMP"); if (t && *t) return t;
  return ".";
}
static void Save(const std::string &path, const std::string &text) { if (FILE *f = fopen(path.c_str(), "wb")) { fputs(text.c_str(), f); fclose(f); } }

std::string HWOPidCmd::Run(const std::string &iRulePath, bool iWrite)
{
  HWOPidLog log; log.Info("Rule: " + iRulePath);
  HWOPID::Rule R; std::string err;
  if (!HWOPID::ReadRule(iRulePath, R, err)) return log.text + "RULE ERROR: " + err + "\n";

  CATIDftDrawing *drw = NULL; CATIDftSheet *sheet = NULL; CATIDftView *seed = NULL; CATIUnknownList *links = NULL; CATIPLMNavOccurrence *root = NULL;
  std::string out;
  if (SUCCEEDED(HWOPidExtractor::CurrentDrawing(drw, log)) && SUCCEEDED(drw->GetActiveSheet(&sheet)) && sheet &&
      SUCCEEDED(HWOPidExtractor::SeedView(sheet, seed, links, root, log)))
  {
    HWOPID::Model M; HWOPID::Grid G;
    HWOPidExtractor::Extract(root, R, M, log);
    HWOPidExtractor::ReadSrsGrid(R, G, log);
    HWOPID::Plan P = HWOPID::Build(M, G, R);
    log.Info(HWOPID::Summary(P));
    const std::string wd = WorkDir();
    std::string e2; HWOPID::WriteModel(wd + "/HWO_PID_model.hmod", M, G, e2);
    Save(wd + "/HWO_PID_plan.csv", HWOPID::Csv(P));
    for (size_t i = 0; i < P.views.size(); ++i) Save(wd + "/HWO_PID_view" + std::to_string(i + 1) + ".svg", HWOPID::Svg(P, M, R, (int)i));
    log.Info("model dump / plan / preview written to " + wd);
    if (iWrite) {
      HRESULT hr = HWOPidWriter::Write(P, R, sheet, links, log);
      log.Info(SUCCEEDED(hr) ? (hr == S_OK ? "DRAWING OK" : "DRAWING WITH REMARKS") : "DRAWING FAILED");
    }
  }
  if (root) root->Release();
  if (links) links->Release();
  if (seed) seed->Release();
  if (sheet) sheet->Release();
  if (drw) drw->Release();
  out = log.text;
  Save(WorkDir() + "/HWO_PID_Report.txt", out);
  return out;
}
