// HWOOcxSfdCmd.h - "OCX -> SFD Plates" command (v02)
//   0. the SFD 3D part must be UI-active (checked first)
//   1. CATDlgFile -> OCX read + check (same core as OCX Check)
//   2. dialog : Description filter, name filter, max plates, limit mode, delete previous, plan only; live count
//   3. OK : plan -> SFD panels (one per OCX plate) ; result CSV in %HWO_OCX_WORKDIR% ; summary window
#ifndef HWOOcxSfdCmd_H
#define HWOOcxSfdCmd_H
#include "CATCommand.h"
#include "HWOOcxPlan.h"
#include <string>
#include <vector>
class CATDlgFile; class CATDlgDialog; class CATDlgCombo; class CATDlgEditor; class CATDlgSpinner; class CATDlgCheckButton; class CATDlgLabel;
namespace hwo { namespace ocx { struct RunOutput; } }

class HWOOcxSfdCmd : public CATCommand
{
    CATDeclareClass;
public:
    HWOOcxSfdCmd();
    virtual ~HWOOcxSfdCmd();
    virtual CATStatusChangeRC Activate(CATCommand* iFromClient, CATNotification* iEvtDat);
    virtual CATStatusChangeRC Cancel(CATCommand* iFromClient, CATNotification* iEvtDat);
private:
    void OnFileOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData);
    void OnModify(CATCommand*, CATNotification*, CATCommandClientData);
    void OnOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnClose(CATCommand*, CATNotification*, CATCommandClientData);
    void BuildDialog();
    void FromDialog();
    void Refresh();
    void Notify(const std::string& title, const std::string& text);
    CATDlgFile* _pFileDlg;
    CATDlgDialog* _dlg;
    CATDlgCombo *_desc, *_mode;
    CATDlgEditor* _name;
    CATDlgSpinner* _max;
    CATDlgCheckButton *_del, *_dry, *_curved, *_brk, *_split, *_hole;   // v03: _brk, _split; v04: _hole
    CATDlgLabel* _summary;
    hwo::ocx::RunOutput* _run;
    hwo::ocx::SfdOptions _opt;
    std::vector<std::string> _descs;
    std::string _limitMode, _optMsg;
};
#endif
