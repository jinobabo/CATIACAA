// =====================================================================
// HWOStairCmd.cpp  —  v02 (v01 + SDD target)
//   Dialog classes / methods / styles checked in generated/refman/Dialog (R2026x):
//     CATDlgDialog(parent, name, style) style CATDlgWndBtnOKApplyClose  [C]
//       GetDiaOKNotification / GetDiaAPPLYNotification / GetDiaCLOSENotification  [C]
//     CATDlgSpinner(parent, name, CATDlgSpnEntry | CATDlgSpnDouble)      [C]
//       SetMinMaxStep(double,double,double,int) / SetValue(double,int) / GetValue() / GetSpinnerModifyNotification  [C]
//     CATDlgCombo SetLine(CATUnicodeString&,int,CATULong) / SetSelect(int,int) / GetSelect / GetComboSelectNotification  [C]
//     CATDlgEditor SetLine / GetLine(CATUnicodeString&,int) / GetEditModifyNotification  [C]
//     CATDlgCheckButton SetState / GetState / GetChkBModifyNotification   [C], state value CATDlgCheck  [D]
//     CATDlgFrame(parent, name, CATDlgGridLayout), SetGridConstraints(row,col,w,h,just)  [C]
//   Spinner values are plain numbers (mm / deg) : no unit magnitude is attached  [E]
// =====================================================================
#include "HWOStairCmd.h"
#include "HWOStairPlanner.h"
#include "HWOIStairBuilder.h"
#include "HWOStairBuilderCAA.h"
#include "HWOStairBridge.h"
#include "HWOStairSddBuilderCAA.h"
#include "HWOStairSddBridge.h"
#include "CATApplicationFrame.h"
#include "CATDlgDialog.h"
#include "CATDlgFrame.h"
#include "CATDlgGridConstraints.h"   // CATGRID_LEFT / CATGRID_4SIDES (R2026x)
#include "CATDlgSpinner.h"
#include "CATDlgEditor.h"
#include "CATDlgCombo.h"
#include "CATDlgCheckButton.h"
#include "CATDlgLabel.h"
#include "CATDlgNotify.h"
#include "CATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include <cstdio>
#include <string>

using namespace hwo::stair;
CATCreateClass(HWOStairCmd);
CATCreateClass(HWOStairSddCmd);

CATImplementClass(HWOStairCmd,    Implementation, CATCommand,  CATNull);
CATImplementClass(HWOStairSddCmd, Implementation, HWOStairCmd, CATNull);

HWOStairSddCmd::HWOStairSddCmd() : HWOStairCmd(HWOStairCmd::TargetSDD) {}
HWOStairSddCmd::~HWOStairSddCmd() {}

// SDD edit mode: the selected product is named <tag>_<ROLE>...; the tag is the longest
// prefix (cut at '_') that has a spec side file written at the last OK / Apply
static std::string TagFromNames(const CATListValCATUnicodeString& names, StairParams& ioP)
{
    for (int i = 1; i <= names.Size(); i++) {
        std::string n = names[i].ConvertToChar();
        const std::string set = "HWO_STAIR_";
        if (n.compare(0, set.size(), set) == 0) n = n.substr(set.size()) + "_";
        for (size_t k = n.rfind('_'); k != std::string::npos && k > 0; k = n.rfind('_', k - 1)) {
            std::string tag = n.substr(0, k);
            StairParams p = ioP;
            if (HWOStairBuilderCAA::ReadSpecFile(tag, p)) { ioP = p; ioP.tag = tag; return tag; }
            if (k == 0) break;
        }
    }
    return "";
}

HWOStairCmd::HWOStairCmd(int iTarget)
  : CATCommand(NULL, iTarget == TargetSDD ? "HWOStairSddCmd" : "HWOStairCmd"), _dlg(NULL), _tag(NULL), _h(NULL), _w(NULL), _a(NULL), _rmax(NULL), _rfix(NULL),
    _x(NULL), _y(NULL), _z(NULL), _mode(NULL), _head(NULL), _rail(NULL), _ends(NULL), _sup(NULL), _lips(NULL), _summary(NULL), _editMode(0), _target(iTarget)
{
    RequestStatusChange(CATCommandMsgRequestExclusiveMode);
}

HWOStairCmd::~HWOStairCmd()
{
    if (_dlg) { _dlg->RequestDelayedDestruction(); _dlg = NULL; }
}

// ---------------------------------------------------------------------
CATStatusChangeRC HWOStairCmd::Activate(CATCommand*, CATNotification*)
{
    // edit mode : a stair member (or its set) selected before launching the command
    CATUnicodeString tag;
    if (_target == TargetSDD) {
        CATListValCATUnicodeString names;
        HWOStairSddBridge::SelectedObjectNames(names);                     // product / feature names on the CSO path
        std::string t = TagFromNames(names, _p);
        if (!t.empty()) { tag = CATUnicodeString(t.c_str()); _editMode = 1; }
    } else tag = HWOStairBridge::SelectedStairTag();
    if (tag.GetLengthInChar() > 0) {
        _p.tag = tag.ConvertToChar();
        if (_target != TargetSDD) _editMode = HWOStairBuilderCAA::ReadSpecFile(_p.tag, _p) ? 1 : 0;   // side file written at the last OK/Apply
    } else {
        StairParams last;
        if (HWOStairBuilderCAA::ReadSpecFile("last", last)) { _p = last; _p.tag += "_NEW"; }  // start from the last stair
    }
    BuildDialog();
    ToDialog(_p);
    Refresh();
    _dlg->SetVisibility(CATDlgShow);
    return CATStatusChangeRCCompleted;
}

CATStatusChangeRC HWOStairCmd::Cancel(CATCommand*, CATNotification*)
{
    if (_dlg) _dlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
    return CATStatusChangeRCCompleted;
}

// ---------------------------------------------------------------------
CATDlgSpinner* HWOStairCmd::Spinner(CATDialog* parent, const char* name, int row, double mn, double mx, double step)
{
    CATDlgLabel* l = new CATDlgLabel(parent, CATString((std::string(name) + "Lbl").c_str()));
    l->SetGridConstraints(row, 0, 1, 1, CATGRID_LEFT);
    CATDlgSpinner* s = new CATDlgSpinner(parent, CATString(name), CATDlgSpnEntry | CATDlgSpnDouble);
    s->SetMinMaxStep(mn, mx, step, 0);
    s->SetGridConstraints(row, 1, 1, 1, CATGRID_4SIDES);
    AddAnalyseNotificationCB(s, s->GetSpinnerModifyNotification(), (CATCommandMethod)&HWOStairCmd::OnModify, NULL);
    return s;
}

void HWOStairCmd::BuildDialog()
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    _dlg = new CATDlgDialog(pFrame ? pFrame->GetMainWindow() : NULL, "HWOStairDlg", CATDlgWndBtnOKApplyClose | CATDlgGridLayout);
    // titles come from HWOStairDlg.CATNls (resources/msgcatalog)
    if (_target == TargetSDD) { CATUnicodeString t("HWO Steel Stair - SDD (Structure Detail Design)"); _dlg->SetTitle(t); }

    CATDlgFrame* fMain = new CATDlgFrame(_dlg, "MainFrame", CATDlgGridLayout);
    fMain->SetGridConstraints(0, 0, 1, 1, CATGRID_4SIDES);
    CATDlgLabel* lt = new CATDlgLabel(fMain, "TagLbl"); lt->SetGridConstraints(0, 0, 1, 1, CATGRID_LEFT);
    _tag = new CATDlgEditor(fMain, "Tag"); _tag->SetGridConstraints(0, 1, 1, 1, CATGRID_4SIDES);
    AddAnalyseNotificationCB(_tag, _tag->GetEditModifyNotification(), (CATCommandMethod)&HWOStairCmd::OnModify, NULL);
    _h    = Spinner(fMain, "Height",  1, 500.0, 12000.0, 10.0);
    _w    = Spinner(fMain, "Width",   2, 300.0, 1500.0, 10.0);
    _a    = Spinner(fMain, "Angle",   3, 30.0, 75.0, 1.0);
    CATDlgLabel* lm = new CATDlgLabel(fMain, "RiseModeLbl"); lm->SetGridConstraints(4, 0, 1, 1, CATGRID_LEFT);
    _mode = new CATDlgCombo(fMain, "RiseMode", CATDlgCmbDropDown);
    _mode->SetGridConstraints(4, 1, 1, 1, CATGRID_4SIDES);
    CATUnicodeString m0("Equal rises, count from max rise"), m1("Fixed rise from top (AVEVA original)");
    _mode->SetLine(m0, -1, 0); _mode->SetLine(m1, -1, 0);
    AddAnalyseNotificationCB(_mode, _mode->GetComboSelectNotification(), (CATCommandMethod)&HWOStairCmd::OnModify, NULL);
    _rmax = Spinner(fMain, "MaxRise", 5, 120.0, 350.0, 1.0);
    _rfix = Spinner(fMain, "FixedRise", 6, 120.0, 350.0, 0.1);

    CATDlgFrame* fPos = new CATDlgFrame(_dlg, "PlaceFrame", CATDlgGridLayout);
    fPos->SetGridConstraints(1, 0, 1, 1, CATGRID_4SIDES);
    _x = Spinner(fPos, "TopX", 0, -500000.0, 500000.0, 10.0);
    _y = Spinner(fPos, "TopY", 1, -500000.0, 500000.0, 10.0);
    _z = Spinner(fPos, "TopZ", 2, -500000.0, 500000.0, 10.0);
    CATDlgLabel* lh = new CATDlgLabel(fPos, "HeadingLbl"); lh->SetGridConstraints(3, 0, 1, 1, CATGRID_LEFT);
    _head = new CATDlgCombo(fPos, "Heading", CATDlgCmbDropDown);
    _head->SetGridConstraints(3, 1, 1, 1, CATGRID_4SIDES);
    const char* hd[4] = { "Descend to -X", "Descend to +X", "Descend to -Y", "Descend to +Y" };
    for (int i = 0; i < 4; i++) { CATUnicodeString s(hd[i]); _head->SetLine(s, -1, 0); }
    AddAnalyseNotificationCB(_head, _head->GetComboSelectNotification(), (CATCommandMethod)&HWOStairCmd::OnModify, NULL);

    CATDlgFrame* fOpt = new CATDlgFrame(_dlg, "OptFrame", CATDlgGridLayout);
    fOpt->SetGridConstraints(2, 0, 1, 1, CATGRID_4SIDES);
    _rail = new CATDlgCheckButton(fOpt, "OptRail"); _rail->SetGridConstraints(0, 0, 1, 1, CATGRID_LEFT);
    _ends = new CATDlgCheckButton(fOpt, "OptEnds"); _ends->SetGridConstraints(0, 1, 1, 1, CATGRID_LEFT);
    _sup  = new CATDlgCheckButton(fOpt, "OptSup");  _sup->SetGridConstraints(1, 0, 1, 1, CATGRID_LEFT);
    _lips = new CATDlgCheckButton(fOpt, "OptLips"); _lips->SetGridConstraints(1, 1, 1, 1, CATGRID_LEFT);
    CATDlgCheckButton* cb[4] = { _rail, _ends, _sup, _lips };
    for (int i = 0; i < 4; i++) AddAnalyseNotificationCB(cb[i], cb[i]->GetChkBModifyNotification(), (CATCommandMethod)&HWOStairCmd::OnModify, NULL);

    _summary = new CATDlgLabel(_dlg, "Summary", CATDlgLabLeft);
    _summary->SetGridConstraints(3, 0, 1, 1, CATGRID_4SIDES);

    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaOKNotification(),    (CATCommandMethod)&HWOStairCmd::OnOK, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaAPPLYNotification(), (CATCommandMethod)&HWOStairCmd::OnApply, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaCLOSENotification(), (CATCommandMethod)&HWOStairCmd::OnClose, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetWindCloseNotification(), (CATCommandMethod)&HWOStairCmd::OnClose, NULL);
}

void HWOStairCmd::ToDialog(const StairParams& p)
{
    CATUnicodeString t(p.tag.c_str()); _tag->SetLine(t, 0);
    _h->SetValue(p.heightMm, 0); _w->SetValue(p.widthMm, 0); _a->SetValue(p.angleDeg, 0);
    _mode->SetSelect(p.riseMode, 0); _rmax->SetValue(p.maxRiseMm, 0); _rfix->SetValue(p.fixedRiseMm, 0);
    _x->SetValue(p.topRef.x, 0); _y->SetValue(p.topRef.y, 0); _z->SetValue(p.topRef.z, 0);
    _head->SetSelect(p.heading, 0);
    _rail->SetState(p.withHandrail ? CATDlgCheck : CATDlgUncheck, 0);
    _ends->SetState(p.withEnds ? CATDlgCheck : CATDlgUncheck, 0);
    _sup->SetState(p.withSupport ? CATDlgCheck : CATDlgUncheck, 0);
    _lips->SetState(p.withTreadLips ? CATDlgCheck : CATDlgUncheck, 0);
}

StairParams HWOStairCmd::FromDialog() const
{
    StairParams p = _p;                                   // detail dimensions kept from the loaded spec
    CATUnicodeString t; _tag->GetLine(t, 0); p.tag = t.ConvertToChar();
    p.heightMm = _h->GetValue(); p.widthMm = _w->GetValue(); p.angleDeg = _a->GetValue();
    p.riseMode = _mode->GetSelect(); p.maxRiseMm = _rmax->GetValue(); p.fixedRiseMm = _rfix->GetValue();
    p.topRef = Vec3(_x->GetValue(), _y->GetValue(), _z->GetValue());
    p.heading = _head->GetSelect();
    p.withHandrail = _rail->GetState() == CATDlgCheck; p.withEnds = _ends->GetState() == CATDlgCheck;
    p.withSupport = _sup->GetState() == CATDlgCheck;   p.withTreadLips = _lips->GetState() == CATDlgCheck;
    return p;
}

void HWOStairCmd::Refresh()
{
    StairPlan plan = StairPlanner::Plan(FromDialog());
    std::string s = (_target == TargetSDD ? "[SDD products] " : "[SFD part] ") + StairPlanner::Summary(plan);
    for (size_t i = 0; i < plan.warnings.size(); i++) { s += "\nWARN "; s += plan.warnings[i]; }
    if (_editMode) s += "\n(Edit: OK replaces stair '" + plan.params.tag + "')";
    CATUnicodeString u(s.c_str()); _summary->SetTitle(u);
    _rmax->SetSensitivity(plan.params.riseMode == RiseEqual ? CATDlgEnable : CATDlgDisable);
    _rfix->SetSensitivity(plan.params.riseMode == RiseFixedTop ? CATDlgEnable : CATDlgDisable);
}

void HWOStairCmd::OnModify(CATCommand*, CATNotification*, CATCommandClientData) { Refresh(); }

void HWOStairCmd::OnApply(CATCommand*, CATNotification*, CATCommandClientData)
{
    _p = FromDialog();
    std::string rep = Run(_p, _target);
    _editMode = 1;
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (pFrame) {
        CATDlgNotify* pN = new CATDlgNotify(pFrame->GetMainWindow(), "HWOStairResult", CATDlgNfyInformation);
        CATUnicodeString msg(rep.c_str()), title(_target == TargetSDD ? "HWO Steel Stair (SDD)" : "HWO Steel Stair");
        pN->DisplayBlocked(msg, title);
        pN->RequestDelayedDestruction();
    }
    Refresh();
}

void HWOStairCmd::OnOK(CATCommand* c, CATNotification* n, CATCommandClientData d)
{
    OnApply(c, n, d);
    OnClose(c, n, d);
}

void HWOStairCmd::OnClose(CATCommand*, CATNotification*, CATCommandClientData)
{
    if (_dlg) _dlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
}

// ---------------------------------------------------------------------
std::string HWOStairCmd::Run(const StairParams& p, int iTarget)
{
    StairPlan plan = StairPlanner::Plan(p);
    if (!plan.ok()) return StairPlanner::Summary(plan);
    BuildSummary s;
    std::string mapMsg, where;
    if (iTarget == TargetSDD) {
        HWOStairSddBuilderCAA builder(HWOStairSddBuilderCAA::DefaultRefProductTitle());
        s = BuildStair(plan, builder, false);
        mapMsg = builder.MapMessage();
        where = "SDD root assembly (reference geometry: " + HWOStairSddBuilderCAA::DefaultRefProductTitle() + ")";
    } else {
        HWOStairBuilderCAA builder;
        s = BuildStair(plan, builder, false);
        mapMsg = builder.MapMessage();
        where = "UI-active SFD part";
    }
    char b[800];
    std::snprintf(b, sizeof b, "Stair %s -> %s\n%s\n\nDeleted (previous stair): %d\nMembers: %d created / %d failed\nPlates: %d created / %d failed\nSection map: %s\nSpec file: %s/HWO_STAIR_%s.txt",
                  p.tag.c_str(), where.c_str(), StairPlanner::Summary(plan).c_str(), s.deletedOld, s.membersOk, s.membersFailed,
                  s.platesOk, s.platesFailed, mapMsg.c_str(), HWOStairBuilderCAA::WorkDir().c_str(), p.tag.c_str());
    std::string r = b;
    for (size_t i = 0; i < s.log.size() && i < 15; i++) { r += "\n"; r += s.log[i]; }
    if (s.log.size() > 15) r += "\n...";
    return r;
}
