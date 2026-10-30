// HWOSfdImportCmd.cpp
#include "HWOSfdImportCmd.h"
#include "HWOSfdBuilderCAA.h"
#include "HWOSddBuilderCAA.h"     // v04
#include "HWOSfdParamReader.h"
#include "HWOSfdImportPlanner.h"
#include "CATDlgFile.h"
#include "CATDlgNotify.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include <string>
#include <cstdio>

CATCreateClass(HWOSfdImportCmd);
CATCreateClass(HWOSddImportCmd);

HWOSfdImportCmd::HWOSfdImportCmd()
  : CATCommand(NULL, "HWOSfdImportCmd"), _target("SFD"), _pFileDlg(NULL)
{
    RequestStatusChange(CATCommandMsgRequestExclusiveMode);
}

HWOSfdImportCmd::HWOSfdImportCmd(const char* iTarget)
  : CATCommand(NULL, "HWOSddImportCmd"), _target(iTarget), _pFileDlg(NULL)
{
    RequestStatusChange(CATCommandMsgRequestExclusiveMode);
}

HWOSddImportCmd::HWOSddImportCmd() : HWOSfdImportCmd("SDD") {}
HWOSddImportCmd::~HWOSddImportCmd() {}

HWOSfdImportCmd::~HWOSfdImportCmd()
{
    if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; }
}

CATStatusChangeRC HWOSfdImportCmd::Activate(CATCommand*, CATNotification*)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
    _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOSfdImportFile", CATDlgWndModal);
    CATUnicodeString filter[] = { "Parameter CSV (*.csv)" }, ext[] = { "*.csv" };
    _pFileDlg->SetFilterStrings(filter, ext, 1);
    _pFileDlg->SetTitle(_target == "SDD" ? "HWO SDD Import - select parameter CSV" : "HWO SFD Import - select parameter CSV");
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(),
                             (CATCommandMethod)&HWOSfdImportCmd::OnFileOK, NULL);
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(),
                             (CATCommandMethod)&HWOSfdImportCmd::OnFileCancel, NULL);
    _pFileDlg->SetVisibility(CATDlgShow);
    return CATStatusChangeRCCompleted;
}

CATStatusChangeRC HWOSfdImportCmd::Cancel(CATCommand*, CATNotification*)
{
    RequestDelayedDestruction();
    return CATStatusChangeRCCompleted;
}

void HWOSfdImportCmd::OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData)
{
    _pFileDlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
}

void HWOSfdImportCmd::OnFileOK(CATCommand*, CATNotification*, CATCommandClientData)
{
    CATUnicodeString path;
    _pFileDlg->GetSelection(path);
    _pFileDlg->SetVisibility(CATDlgHide);
    RunImport(path.ConvertToChar());
    RequestDelayedDestruction();
}

void HWOSfdImportCmd::RunImport(const char* paramPath)
{
    ShowText(_target == "SDD" ? "HWO SDD Import" : "HWO SFD Import", RunFromParams(_target, paramPath, false));
}

std::string HWOSfdImportCmd::RunFromParams(const std::string& iTarget, const std::string& p, bool iDryRun)
{
    using namespace hwo;
    std::string base = p.size() > 4 ? p.substr(0, p.size() - 4) : p;
    std::vector<MemberRecord> members; std::vector<std::string> errors;
    std::string text;

    if (!SfdParamReader().Read(p, members, errors)) {
        text = "Cannot read parameter file:\n"; for (auto& e : errors) { text += e; text += "\n"; }
        return text;
    }
    GridSnapper grid;
    std::vector<std::string> gErr;
    grid.Load(base + "_grid.csv", gErr);          // optional: <params>_grid.csv next to the CSV

    ImportOptions opt;                              // phase-1 defaults (see HWOSfdTypes.h)
    opt.targetModel = iTarget;                      // v04
    opt.dryRun = iDryRun;                           // v05: check-only run (nothing created)
    HWOSfdBuilderCAA sfdBuilder;
    HWOSddBuilderCAA sddBuilder;                    // root = current editor
    ISfdBuilder& builder = (iTarget == "SDD") ? static_cast<ISfdBuilder&>(sddBuilder) : static_cast<ISfdBuilder&>(sfdBuilder);
    SfdImportPlanner planner(opt, grid);
    ImportSummary s = planner.Run(members, builder);
    std::string rep = base + "_import_report.csv";
    planner.WriteReport(rep);

    char b[700];
    std::snprintf(b, sizeof b,
        "Target: %s%s\nMembers: %d\nCreated: %d\nSkipped (validation): %d\nFailed: %d\n"
        "Supports: from plates %d / created %d / reused %d\nPlanes: SRS %d / absolute %d\nStiffeners: SurfSurf (SRS) %d / on curve %d\nGrid: %s\n\nReport: %s",
        iTarget.c_str(), iDryRun ? " (check only, nothing created)" : "", s.total, s.created, s.skipped, s.failed, s.supportsFromPlates, s.supportsCreated, s.supportsFound, s.srsPlanes, s.absPlanes, s.surfSurf, s.onCurve,
        grid.Empty() ? "not loaded (absolute coordinates)" : "loaded", rep.c_str());
    return b;
}

void HWOSfdImportCmd::ShowText(const std::string& iTitle, const std::string& iText)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (!pFrame) return;
    CATDlgNotify* pN = new CATDlgNotify(pFrame->GetMainWindow(), "HWOSfdImportResult", CATDlgNfyInformation);
    pN->DisplayBlocked(iText.c_str(), iTitle.c_str());
    pN->RequestDelayedDestruction();
}
