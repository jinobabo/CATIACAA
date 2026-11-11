// HWOSectionCmd.cpp — v01 (dialog pattern = HWOSfdImportCmd v05)
#include "HWOSectionCmd.h"
#include "HWOSectionBuilderCAA.h"
#include "HWODesignTableText.h"
#include "HWOSectionRules.h"
#include "HWOSectionRunner.h"
#include "CATDlgFile.h"
#include "CATDlgNotify.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include <cstdlib>
#include <fstream>

CATCreateClass(HWOSectionBuildCmd);
CATCreateClass(HWOSectionCheckCmd);

HWOSectionBuildCmd::HWOSectionBuildCmd() : CATCommand(NULL, "HWOSectionBuildCmd"), _dry(false), _pFileDlg(NULL)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSectionBuildCmd::HWOSectionBuildCmd(bool d) : CATCommand(NULL, "HWOSectionCheckCmd"), _dry(d), _pFileDlg(NULL)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSectionBuildCmd::~HWOSectionBuildCmd() { if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; } }
HWOSectionCheckCmd::HWOSectionCheckCmd() : HWOSectionBuildCmd(true) {}
HWOSectionCheckCmd::~HWOSectionCheckCmd() {}

CATStatusChangeRC HWOSectionBuildCmd::Activate(CATCommand*, CATNotification*)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
    _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOSectionDTFile", CATDlgWndModal);
    CATUnicodeString filter[] = { "HWO Design Table (DT_HWO_*.txt)" }, ext[] = { "DT_HWO_*.txt" };
    _pFileDlg->SetFilterStrings(filter, ext, 1);
    _pFileDlg->SetTitle(_dry ? "HWO Section - check only: select DT_HWO_<SHAPE>.txt" : "HWO Section - build: select DT_HWO_<SHAPE>.txt");
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOSectionBuildCmd::OnFileOK, NULL);
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOSectionBuildCmd::OnFileCancel, NULL);
    _pFileDlg->SetVisibility(CATDlgShow);
    return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOSectionBuildCmd::Cancel(CATCommand*, CATNotification*) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
void HWOSectionBuildCmd::OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData) { _pFileDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }

void HWOSectionBuildCmd::OnFileOK(CATCommand*, CATNotification*, CATCommandClientData)
{
    CATUnicodeString path; _pFileDlg->GetSelection(path); _pFileDlg->SetVisibility(CATDlgHide);
    std::string text = RunFromDesignTable(path.ConvertToChar(), _dry);
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (pFrame) {
        CATDlgNotify* pN = new CATDlgNotify(pFrame->GetMainWindow(), "HWOSectionResult", CATDlgNfyInformation);
        pN->DisplayBlocked(text.c_str(), _dry ? "HWO Section - check" : "HWO Section - build");
        pN->RequestDelayedDestruction();
    }
    RequestDelayedDestruction();
}

static std::string WorkDir()
{
    const char* d = std::getenv("HWO_SECTION_WORKDIR"); if (!d || !*d) d = std::getenv("TEMP"); if (!d || !*d) d = ".";
    return d;
}

std::string HWOSectionBuildCmd::RunFromDesignTable(const std::string& p, bool dry)
{
    using namespace hwo;
    std::string err, shape = DesignTableText::ShapeFromFileName(p);
    DesignTableText dt;
    if (!dt.Read(p, err)) return "Cannot read design table:\n" + err;
    if (!SectionRules::Find(shape)) return "File name must be DT_HWO_<SHAPE>.txt with a known shape (got '" + shape + "')";
    int row = 0;
    const char* want = std::getenv("HWO_SECTION_ROW");                    // optional: Section size used for the initial sketch values
    if (want && *want) { row = dt.FindRow(want); if (row < 0) return std::string("HWO_SECTION_ROW not found: ") + want; }
    std::map<std::string, double> num; std::map<std::string, std::string> txt; dt.Row(row, num, txt);
    SectionPlan plan;
    if (!SectionRules::BuildPlan(shape, num, txt, plan, err)) return "Plan failed:\n" + err;
    std::vector<std::string> pr = PlanTools::SelfCheck(plan);
    if (!pr.empty()) return "Geometry self-check failed (nothing created):\n" + pr[0];

    BuildOptions o; o.dryRun = dry; o.dtPath = p;
    o.isolateSketch = std::getenv("HWO_SECTION_ISOLATE") != NULL;        // method B (Parametric Section) only
    std::string base = WorkDir() + "/HWO_Section_" + shape;
    SectionRunner run; BuildSummary s;
    if (dry) { RecordingSectionBuilder rb; s = run.Run(plan, rb, o); }
    else     { HWOSectionBuilderCAA cb;   s = run.Run(plan, cb, o); }
    run.WriteReport(base + (dry ? "_check_report.csv" : "_build_report.csv"));
    std::ofstream(base + "_plan.txt") << PlanTools::Text(plan);
    std::ofstream(base + "_plan.svg") << PlanTools::Svg(plan);
    return run.SummaryText(plan, s, o) + "\n\nFiles: " + base + "_*.csv / _plan.txt / _plan.svg";
}
