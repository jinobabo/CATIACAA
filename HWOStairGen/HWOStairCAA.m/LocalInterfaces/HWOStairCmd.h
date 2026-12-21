// HWOStairCmd.h - "HWO Steel Stair" commands (create / regenerate a parametric stair)
//   HWOStairCmd    : SFD  - members / panels in the UI-active SFD 3D part              (v01)
//   HWOStairSddCmd : SDD  - member / plate PRODUCTS under the SDD root assembly        (v02)
//   1. (optional) select any member of an existing stair -> its parameters are loaded (edit mode)
//   2. dialog : Tag, Height, Width, Angle, rise rule, placement, options; live summary
//   3. OK / Apply : previous stair with the same Tag is deleted, the new one is created
#ifndef HWOStairCmd_H
#define HWOStairCmd_H
#include "CATCommand.h"
#include "HWOStairTypes.h"
#include <string>
class CATDlgDialog; class CATDlgSpinner; class CATDlgEditor; class CATDlgCombo; class CATDlgCheckButton; class CATDlgLabel; class CATDialog;

class HWOStairCmd : public CATCommand
{
    CATDeclareClass;
public:
    explicit HWOStairCmd(int iTarget = 0);          // 0 = SFD, 1 = SDD
    virtual ~HWOStairCmd();
    virtual CATStatusChangeRC Activate(CATCommand* iFromClient, CATNotification* iEvtDat);
    virtual CATStatusChangeRC Cancel(CATCommand* iFromClient, CATNotification* iEvtDat);
    // dialog-free entry (tests / batch): build one stair in the UI-active SFD part, returns the report
    static std::string Run(const hwo::stair::StairParams& p, int iTarget = 0);
    enum { TargetSFD = 0, TargetSDD = 1 };
private:
    void BuildDialog();
    void ToDialog(const hwo::stair::StairParams& p);
    hwo::stair::StairParams FromDialog() const;
    void Refresh();
    void OnModify(CATCommand*, CATNotification*, CATCommandClientData);
    void OnOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnApply(CATCommand*, CATNotification*, CATCommandClientData);
    void OnClose(CATCommand*, CATNotification*, CATCommandClientData);
    CATDlgSpinner* Spinner(CATDialog* parent, const char* name, int row, double mn, double mx, double step);
    hwo::stair::StairParams _p;
    CATDlgDialog*  _dlg;
    CATDlgEditor*  _tag;
    CATDlgSpinner *_h, *_w, *_a, *_rmax, *_rfix, *_x, *_y, *_z;
    CATDlgCombo   *_mode, *_head;
    CATDlgCheckButton *_rail, *_ends, *_sup, *_lips;
    CATDlgLabel*   _summary;
    int _editMode;
    int _target;
};

// SDD variant (own class -> own command header / toolbar button)
class HWOStairSddCmd : public HWOStairCmd
{
    CATDeclareClass;
public:
    HWOStairSddCmd();
    virtual ~HWOStairSddCmd();
};
#endif
