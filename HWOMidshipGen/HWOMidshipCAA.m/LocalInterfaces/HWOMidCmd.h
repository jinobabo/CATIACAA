// HWOMidCmd.h - "HWO Midship SFD" command : main dimensions -> SFD midship model in the UI-active SFD 3D part
//   1. (optional) select any object of an existing midship (panel / stiffener / HWO_MID_<tag> set) -> edit mode
//   2. dialog (4 tabs) : Main dimensions · Arrangement · Scantling · Options ; live summary (counts, Z / Wmin, NG / WARN)
//   3. OK / Apply : objects of the same tag are deleted, the model is rebuilt; side files in %HWO_MID_WORKDIR%
#ifndef HWOMidCmd_H
#define HWOMidCmd_H
#include "CATCommand.h"
#include "HWOMidTypes.h"
#include "HWOMidPlanner.h"
#include <string>
#include <vector>
class CATDlgDialog; class CATDlgSpinner; class CATDlgEditor; class CATDlgCombo; class CATDlgCheckButton; class CATDlgLabel;
class CATDlgPushButton; class CATDialog;

class HWOMidCmd : public CATCommand
{
    CATDeclareClass;
public:
    HWOMidCmd();
    virtual ~HWOMidCmd();
    virtual CATStatusChangeRC Activate(CATCommand* iFromClient, CATNotification* iEvtDat);
    virtual CATStatusChangeRC Cancel(CATCommand* iFromClient, CATNotification* iEvtDat);
    // dialog-free entry (tests / batch) : model -> plan -> CATIA ; returns the report text
    static std::string Run(const hwo::mid::Inputs& inp, const hwo::mid::PlanOptions& dialogOpt, bool iDeletePrevious);
private:
    struct NumField { CATDlgSpinner* w; double* target; bool isInt; };
    void BuildDialog();
    void ToDialog();
    void FromDialog();                       // dialog -> _inp / _opt
    void Refresh();
    CATDlgSpinner* Spinner(CATDialog* parent, const char* name, int row, int col, double mn, double mx, double step, int decimals);
    void OnModify(CATCommand*, CATNotification*, CATCommandClientData);
    void OnPreset(CATCommand*, CATNotification*, CATCommandClientData);
    void OnEstimate(CATCommand*, CATNotification*, CATCommandClientData);
    void OnAutoSize(CATCommand*, CATNotification*, CATCommandClientData);
    void OnOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnApply(CATCommand*, CATNotification*, CATCommandClientData);
    void OnClose(CATCommand*, CATNotification*, CATCommandClientData);

    hwo::mid::Inputs _inp;
    hwo::mid::PlanOptions _opt;
    double _webN, _nWeb;                     // integer inputs edited as spinner values
    CATDlgDialog* _dlg;
    CATDlgCombo  *_preset, *_nLB;
    CATDlgEditor *_tag;
    CATDlgCheckButton *_coCont, *_oStf, *_oTrans, *_oOpen, *_oSF, *_oDel;
    std::vector<NumField> _num;
    CATDlgSpinner* _scT[14];
    CATDlgCombo   *_scMat[14], *_scProf[14];
    CATDlgLabel*  _summary;
    int _editMode, _loading;
};
#endif
