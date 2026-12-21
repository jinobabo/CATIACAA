// HWOOcxCheckCmd.h - "OCX Check" command (v01): select an OCX file -> read + check in the CATIA session -> result window.
//   1. CATDlgFile: any extension (H2597_A-OCX.doc is OCX XML with a .doc name)
//   2. hwo::ocx::RunCheck (HWOOcxCore): streaming read, checks, 4 report files in %HWO_OCX_WORKDIR% (else %TEMP%\HWO_OCX)
//   3. result dialog, 4 tabs: Summary (report text) · Issues · Objects · Panels.  Nothing is created in the model (v01).
#ifndef HWOOcxCheckCmd_H
#define HWOOcxCheckCmd_H
#include "CATCommand.h"
#include <string>
class CATDlgFile; class CATDlgDialog; class CATDlgMultiList; class CATDlgEditor; class CATDlgLabel; class CATDialog;
namespace hwo { namespace ocx { struct RunOutput; } }

class HWOOcxCheckCmd : public CATCommand
{
    CATDeclareClass;
public:
    HWOOcxCheckCmd();
    virtual ~HWOOcxCheckCmd();
    virtual CATStatusChangeRC Activate(CATCommand* iFromClient, CATNotification* iEvtDat);
    virtual CATStatusChangeRC Cancel(CATCommand* iFromClient, CATNotification* iEvtDat);
    // dialog-free entry (batch / test): UTF-8 path -> report text (files written as in the command)
    static std::string Run(const std::string& iUtf8Path);
private:
    void OnFileOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData);
    void OnClose(CATCommand*, CATNotification*, CATCommandClientData);
    void ShowResult(const hwo::ocx::RunOutput& r);
    void FillSummary(CATDialog* page, const hwo::ocx::RunOutput& r);
    void FillIssues(CATDialog* page, const hwo::ocx::RunOutput& r);
    void FillObjects(CATDialog* page, const hwo::ocx::RunOutput& r);
    void FillPanels(CATDialog* page, const hwo::ocx::RunOutput& r);
    CATDlgFile*   _pFileDlg;
    CATDlgDialog* _dlg;
};
#endif
