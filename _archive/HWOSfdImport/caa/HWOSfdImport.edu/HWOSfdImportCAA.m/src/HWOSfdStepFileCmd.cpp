// HWOSfdStepFileCmd.cpp  -  v05 (see header)
#include "HWOSfdStepFileCmd.h"
#include "HWOSfdStepImportCmd.h"           // RecognizeAndBuild
#include "HWOSfdImportCmd.h"               // ShowText
#include "HWOSfdStepReader.h"
#include "CATDlgFile.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include <cstdio>

CATCreateClass(HWOSfdStepFileCmd);
CATCreateClass(HWOSddStepFileCmd);
CATCreateClass(HWOStepFileCheckCmd);

HWOSfdStepFileCmd::HWOSfdStepFileCmd() : CATCommand(NULL, "HWOSfdStepFileCmd"), _mode("SFD"), _pFileDlg(NULL)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSfdStepFileCmd::HWOSfdStepFileCmd(const char* iMode) : CATCommand(NULL, "HWOSfdStepFileCmd"), _mode(iMode), _pFileDlg(NULL)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSfdStepFileCmd::~HWOSfdStepFileCmd()
{ if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; } }
HWOSddStepFileCmd::HWOSddStepFileCmd() : HWOSfdStepFileCmd("SDD") {}
HWOSddStepFileCmd::~HWOSddStepFileCmd() {}
HWOStepFileCheckCmd::HWOStepFileCheckCmd() : HWOSfdStepFileCmd("CHECK") {}
HWOStepFileCheckCmd::~HWOStepFileCheckCmd() {}

std::string HWOSfdStepFileCmd::Title() const
{
    return _mode == "SDD" ? "HWO SDD Import from STEP file" : (_mode == "CHECK" ? "HWO STEP file check" : "HWO SFD Import from STEP file");
}

CATStatusChangeRC HWOSfdStepFileCmd::Activate(CATCommand*, CATNotification*)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
    _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOSfdStepFile", CATDlgWndModal);
    CATUnicodeString filter[] = { "STEP (*.stp;*.step)" }, ext[] = { "*.stp;*.step" };    // [E] multi-extension filter syntax
    _pFileDlg->SetFilterStrings(filter, ext, 1);
    _pFileDlg->SetTitle(Title().c_str());
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOSfdStepFileCmd::OnFileOK, NULL);
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOSfdStepFileCmd::OnFileCancel, NULL);
    _pFileDlg->SetVisibility(CATDlgShow);
    return CATStatusChangeRCCompleted;
}

CATStatusChangeRC HWOSfdStepFileCmd::Cancel(CATCommand*, CATNotification*)
{
    RequestDelayedDestruction();
    return CATStatusChangeRCCompleted;
}

void HWOSfdStepFileCmd::OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData)
{
    _pFileDlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
}

void HWOSfdStepFileCmd::OnFileOK(CATCommand*, CATNotification*, CATCommandClientData)
{
    CATUnicodeString path;
    _pFileDlg->GetSelection(path);
    _pFileDlg->SetVisibility(CATDlgHide);
    HWOSfdImportCmd::ShowText(Title(), RunFile(path.ConvertToChar(), _mode));
    RequestDelayedDestruction();
}

std::string HWOSfdStepFileCmd::RunFile(const std::string& stp, const std::string& mode)
{
    using namespace hwo;
    std::vector<BrepSolid> solids; std::vector<std::string> msgs;
    SfdStepReader reader;
    if (!reader.Read(stp, solids, msgs)) {
        std::string t = "Cannot read STEP file " + stp + "\n"; for (auto& m : msgs) t += m + "\n"; return t;
    }
    if (solids.empty()) {
        std::string t = "No solid (MANIFOLD_SOLID_BREP) in " + stp + "\n"; for (auto& m : msgs) t += m + "\n"; return t;
    }
    size_t s = stp.find_last_of("\\/"); std::string file = s == std::string::npos ? stp : stp.substr(s + 1);
    std::string stem = file.substr(0, file.find_last_of('.'));
    std::string info = "STEP file: " + stp;
    for (auto& m : msgs) info += "\n" + m;
    return HWOSfdStepImportCmd::RecognizeAndBuild(solids, stem, mode, info);
}
