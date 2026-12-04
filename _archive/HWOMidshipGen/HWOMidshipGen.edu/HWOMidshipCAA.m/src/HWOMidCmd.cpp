// =====================================================================
// HWOMidCmd.cpp  -  v01
//   Dialog classes / methods checked in generated/refman/Dialog (R2026x) :
//     CATDlgDialog(parent, name, CATDlgWndBtnOKApplyClose | CATDlgGridLayout), GetDiaOK/APPLY/CLOSENotification   [C] (HWOStairGen)
//     CATDlgTabContainer(CATDialog*, CATString&, CATDlgStyle), CATDlgTabPage(CATDlgTabContainer*, CATString&, CATDlgGridLayout)  [C] class pages
//     CATDlgPushButton(CATDialog*, CATString&, CATDlgStyle) + GetPushBActivateNotification                             [C]
//     CATDlgSpinner / CATDlgCombo / CATDlgEditor / CATDlgCheckButton / CATDlgLabel : same calls as HWOStairGen v02     [C]
//   All in module DI0PANV2 ("include the module: DI0PANV2")                                                            [C]
// =====================================================================
#include "HWOMidCmd.h"
#include "HWOMidCore.h"
#include "HWOMidFiles.h"
#include "HWOMidBuilderCAA.h"
#include "HWOMidBridge.h"
#include "CATApplicationFrame.h"
#include "CATDlgDialog.h"
#include "CATDlgFrame.h"
#include "CATDlgTabContainer.h"
#include "CATDlgTabPage.h"
#include "CATDlgSpinner.h"
#include "CATDlgEditor.h"
#include "CATDlgCombo.h"
#include "CATDlgCheckButton.h"
#include "CATDlgPushButton.h"
#include "CATDlgLabel.h"
#include "CATDlgNotify.h"
#include "CATUnicodeString.h"
#include "CATListOfCATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include <cstdio>
#include <ctime>
#include <string>

using namespace hwo::mid;
CATCreateClass(HWOMidCmd);

static CATUnicodeString U(const std::string& s) { CATUnicodeString u; u.BuildFromUTF8(s.c_str(), s.size()); return u; }
static const char* const NLB_TXT[3] = { "0", "1 (CL)", "2 (P/S)" };

HWOMidCmd::HWOMidCmd()
  : CATCommand(NULL, "HWOMidCmd"), _webN(1), _nWeb(1), _dlg(NULL), _preset(NULL), _nLB(NULL), _tag(NULL), _coCont(NULL),
    _oStf(NULL), _oTrans(NULL), _oOpen(NULL), _oSF(NULL), _oDel(NULL), _summary(NULL), _editMode(0), _loading(0)
{
    for (int i = 0; i < 14; i++) { _scT[i] = NULL; _scMat[i] = NULL; _scProf[i] = NULL; }
    RequestStatusChange(CATCommandMsgRequestExclusiveMode);
}
HWOMidCmd::~HWOMidCmd() { if (_dlg) { _dlg->RequestDelayedDestruction(); _dlg = NULL; } }

// ---------------------------------------------------------------------
CATStatusChangeRC HWOMidCmd::Activate(CATCommand*, CATNotification*)
{
    _inp = Preset("bulk");
    LoadConfig(_opt);                                                    // tag / switches / maps from the config folder
    // edit mode : object of an existing midship selected -> its tag -> HWO_MID_<tag>.txt
    CATListOfCATUnicodeString names;
    HWOMidBridge::SelectedObjectNames(names);
    for (int i = 1; i <= names.Size() && !_editMode; i++) {
        std::string n = names[i].ConvertToChar();
        if (n.compare(0, 8, "HWO_MID_") == 0) n = n.substr(8) + "_";
        for (size_t k = n.find('_'); k != std::string::npos && !_editMode; k = n.find('_', k + 1)) {
            std::string tag = n.substr(0, k);
            Inputs p = _inp;
            if (!tag.empty() && ReadSpec(tag, p)) { _inp = p; _opt.tag = tag; _editMode = 1; }
        }
    }
    if (!_editMode) { Inputs last = _inp; if (ReadSpec("last", last)) _inp = last; }
    BuildDialog();
    ToDialog();
    Refresh();
    _dlg->SetVisibility(CATDlgShow);
    return CATStatusChangeRCCompleted;
}

CATStatusChangeRC HWOMidCmd::Cancel(CATCommand*, CATNotification*)
{
    if (_dlg) _dlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
    return CATStatusChangeRCCompleted;
}

// ---------------------------------------------------------------------
CATDlgSpinner* HWOMidCmd::Spinner(CATDialog* parent, const char* name, int row, int col, double mn, double mx, double step, int)
{
    CATDlgLabel* l = new CATDlgLabel(parent, CATString((std::string(name) + "Lbl").c_str()));
    l->SetGridConstraints(row, col, 1, 1, CATGRID_LEFT);
    CATDlgSpinner* s = new CATDlgSpinner(parent, CATString(name), CATDlgSpnEntry | CATDlgSpnDouble);
    s->SetMinMaxStep(mn, mx, step, 0);
    s->SetGridConstraints(row, col + 1, 1, 1, CATGRID_4SIDES);
    AddAnalyseNotificationCB(s, s->GetSpinnerModifyNotification(), (CATCommandMethod)&HWOMidCmd::OnModify, NULL);
    return s;
}

void HWOMidCmd::BuildDialog()
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    _dlg = new CATDlgDialog(pFrame ? pFrame->GetMainWindow() : NULL, "HWOMidDlg", CATDlgWndBtnOKApplyClose | CATDlgGridLayout);
    // titles : HWOMidDlg.CATNls (English) / Korean/HWOMidDlg.CATNls

    CATDlgFrame* top = new CATDlgFrame(_dlg, "TopFrame", CATDlgGridLayout);
    top->SetGridConstraints(0, 0, 1, 1, CATGRID_4SIDES);
    CATDlgLabel* lp = new CATDlgLabel(top, "PresetLbl"); lp->SetGridConstraints(0, 0, 1, 1, CATGRID_LEFT);
    _preset = new CATDlgCombo(top, "Preset", CATDlgCmbDropDown); _preset->SetGridConstraints(0, 1, 1, 1, CATGRID_4SIDES);
    std::vector<std::string> keys = PresetKeys();
    for (size_t i = 0; i < keys.size(); i++) { CATUnicodeString s = U(PresetLabel(keys[i])); _preset->SetLine(s, -1, 0); }
    { CATUnicodeString s("(current values)"); _preset->SetLine(s, -1, 0); }
    AddAnalyseNotificationCB(_preset, _preset->GetComboSelectNotification(), (CATCommandMethod)&HWOMidCmd::OnPreset, NULL);
    CATDlgLabel* lt = new CATDlgLabel(top, "TagLbl"); lt->SetGridConstraints(1, 0, 1, 1, CATGRID_LEFT);
    _tag = new CATDlgEditor(top, "Tag"); _tag->SetGridConstraints(1, 1, 1, 1, CATGRID_4SIDES);
    AddAnalyseNotificationCB(_tag, _tag->GetEditModifyNotification(), (CATCommandMethod)&HWOMidCmd::OnModify, NULL);

    CATDlgTabContainer* tabs = new CATDlgTabContainer(_dlg, "Tabs");
    tabs->SetGridConstraints(1, 0, 1, 1, CATGRID_4SIDES);
    CATDlgTabPage* pDim = new CATDlgTabPage(tabs, "TabDim", CATDlgGridLayout);
    CATDlgTabPage* pArr = new CATDlgTabPage(tabs, "TabArr", CATDlgGridLayout);
    CATDlgTabPage* pSc  = new CATDlgTabPage(tabs, "TabSc",  CATDlgGridLayout);
    CATDlgTabPage* pOpt = new CATDlgTabPage(tabs, "TabOpt", CATDlgGridLayout);

    _num.clear();
    // --- main dimensions (m)
    NumField f;
    f.isInt = false;
    f.w = Spinner(pDim, "L",  0, 0, 20, 500, 0.1, 1);  f.target = &_inp.L;  _num.push_back(f);
    f.w = Spinner(pDim, "B",  1, 0, 3, 80, 0.01, 2);   f.target = &_inp.B;  _num.push_back(f);
    f.w = Spinner(pDim, "D",  2, 0, 2, 50, 0.01, 2);   f.target = &_inp.D;  _num.push_back(f);
    f.w = Spinner(pDim, "T",  3, 0, 0, 40, 0.01, 2);   f.target = &_inp.T;  _num.push_back(f);
    f.w = Spinner(pDim, "Cb", 4, 0, 0.3, 1, 0.01, 3);  f.target = &_inp.Cb; _num.push_back(f);
    CATDlgLabel* note = new CATDlgLabel(pDim, "DimNote", CATDlgLabLeft); note->SetGridConstraints(5, 0, 2, 1, CATGRID_LEFT);

    // --- arrangement (mm) : 2 columns
    struct A { const char* n; double* t; double mn, mx, st; int r, c; };
    const A arr[] = {
        { "hDB", &_inp.hDB, 0, 10000, 50, 0, 0 }, { "wDS", &_inp.wDS, 0, 6000, 50, 1, 0 }, { "R", &_inp.R, 0, 10000, 50, 2, 0 },
        { "hHop", &_inp.hHop, 0, 15000, 50, 3, 0 }, { "wHop", &_inp.wHop, 0, 20000, 50, 4, 0 }, { "hTop", &_inp.hTop, 0, 15000, 50, 5, 0 },
        { "wTop", &_inp.wTop, 0, 20000, 50, 6, 0 }, { "hatchW", &_inp.hatchW, 0, 70000, 50, 7, 0 }, { "hCo", &_inp.hCo, 0, 5000, 50, 8, 0 },
        { "yLB", &_inp.yLB, 0, 30000, 50, 10, 0 },
        { "fs", &_inp.fs, 0, 1500, 50, 0, 2 }, { "sB", &_inp.sB, 0, 1500, 50, 2, 2 }, { "sS", &_inp.sS, 0, 1500, 50, 3, 2 },
        { "sD", &_inp.sD, 0, 1500, 50, 4, 2 }, { "sG", &_inp.sG, 0, 10000, 50, 5, 2 }, { "sStr", &_inp.sStr, 0, 10000, 50, 6, 2 } };
    for (size_t i = 0; i < sizeof arr / sizeof arr[0]; i++) { f.w = Spinner(pArr, arr[i].n, arr[i].r, arr[i].c, arr[i].mn, arr[i].mx, arr[i].st, 0); f.target = arr[i].t; f.isInt = false; _num.push_back(f); }
    f.w = Spinner(pArr, "webN", 1, 2, 1, 10, 1, 0); f.target = &_webN; f.isInt = true; _num.push_back(f);
    f.w = Spinner(pArr, "nWeb", 7, 2, 1, 15, 1, 0); f.target = &_nWeb; f.isInt = true; _num.push_back(f);
    CATDlgLabel* ln = new CATDlgLabel(pArr, "nLBLbl"); ln->SetGridConstraints(9, 0, 1, 1, CATGRID_LEFT);
    _nLB = new CATDlgCombo(pArr, "nLB", CATDlgCmbDropDown); _nLB->SetGridConstraints(9, 1, 1, 1, CATGRID_4SIDES);
    for (int i = 0; i < 3; i++) { CATUnicodeString s(NLB_TXT[i]); _nLB->SetLine(s, -1, 0); }
    AddAnalyseNotificationCB(_nLB, _nLB->GetComboSelectNotification(), (CATCommandMethod)&HWOMidCmd::OnModify, NULL);
    _coCont = new CATDlgCheckButton(pArr, "coCont"); _coCont->SetGridConstraints(8, 2, 2, 1, CATGRID_LEFT);
    AddAnalyseNotificationCB(_coCont, _coCont->GetChkBModifyNotification(), (CATCommandMethod)&HWOMidCmd::OnModify, NULL);

    // --- scantling : group | t | material | longitudinal profile
    const char* hd[4] = { "ScHdGrp", "ScHdT", "ScHdMat", "ScHdProf" };
    for (int c = 0; c < 4; c++) { CATDlgLabel* h = new CATDlgLabel(pSc, hd[c]); h->SetGridConstraints(0, c, 1, 1, CATGRID_LEFT); }
    for (int i = 0; i < 14; i++) {
        std::string k = GROUP_KEYS[i];
        CATDlgLabel* g = new CATDlgLabel(pSc, CATString(("Sc_" + k).c_str())); g->SetGridConstraints(i + 1, 0, 1, 1, CATGRID_LEFT);
        _scT[i] = new CATDlgSpinner(pSc, CATString(("ScT_" + k).c_str()), CATDlgSpnEntry | CATDlgSpnDouble);
        _scT[i]->SetMinMaxStep(5, 100, 0.5, 0); _scT[i]->SetGridConstraints(i + 1, 1, 1, 1, CATGRID_4SIDES);
        AddAnalyseNotificationCB(_scT[i], _scT[i]->GetSpinnerModifyNotification(), (CATCommandMethod)&HWOMidCmd::OnModify, NULL);
        _scMat[i] = new CATDlgCombo(pSc, CATString(("ScMat_" + k).c_str()), CATDlgCmbDropDown); _scMat[i]->SetGridConstraints(i + 1, 2, 1, 1, CATGRID_4SIDES);
        for (int m = 0; m < 5; m++) { CATUnicodeString s(MATERIALS[m]); _scMat[i]->SetLine(s, -1, 0); }
        AddAnalyseNotificationCB(_scMat[i], _scMat[i]->GetComboSelectNotification(), (CATCommandMethod)&HWOMidCmd::OnModify, NULL);
        _scProf[i] = new CATDlgCombo(pSc, CATString(("ScProf_" + k).c_str()), CATDlgCmbDropDown); _scProf[i]->SetGridConstraints(i + 1, 3, 1, 1, CATGRID_4SIDES);
        { CATUnicodeString s("(none)"); _scProf[i]->SetLine(s, -1, 0); }
        for (int p = 0; p < 14; p++) { CATUnicodeString s(PROFILES[p]); _scProf[i]->SetLine(s, -1, 0); }
        AddAnalyseNotificationCB(_scProf[i], _scProf[i]->GetComboSelectNotification(), (CATCommandMethod)&HWOMidCmd::OnModify, NULL);
        if (k == "sf") _scT[i]->SetSensitivity(CATDlgDisable);                                         // demo : no thickness for side frames
        if (k == "gir" || k == "str" || k == "co" || k == "web") _scProf[i]->SetSensitivity(CATDlgDisable);   // demo : no longitudinals
    }
    CATDlgPushButton* bEst = new CATDlgPushButton(pSc, "BtnEstimate"); bEst->SetGridConstraints(15, 0, 2, 1, CATGRID_LEFT);
    AddAnalyseNotificationCB(bEst, bEst->GetPushBActivateNotification(), (CATCommandMethod)&HWOMidCmd::OnEstimate, NULL);
    CATDlgPushButton* bAuto = new CATDlgPushButton(pSc, "BtnAutoSize"); bAuto->SetGridConstraints(15, 2, 2, 1, CATGRID_LEFT);
    AddAnalyseNotificationCB(bAuto, bAuto->GetPushBActivateNotification(), (CATCommandMethod)&HWOMidCmd::OnAutoSize, NULL);

    // --- options
    _oStf   = new CATDlgCheckButton(pOpt, "OptStiff");    _oStf->SetGridConstraints(0, 0, 1, 1, CATGRID_LEFT);
    _oTrans = new CATDlgCheckButton(pOpt, "OptTrans");    _oTrans->SetGridConstraints(1, 0, 1, 1, CATGRID_LEFT);
    _oOpen  = new CATDlgCheckButton(pOpt, "OptOpen");     _oOpen->SetGridConstraints(2, 0, 1, 1, CATGRID_LEFT);
    _oSF    = new CATDlgCheckButton(pOpt, "OptSideFrame"); _oSF->SetGridConstraints(3, 0, 1, 1, CATGRID_LEFT);
    _oDel   = new CATDlgCheckButton(pOpt, "OptDelete");   _oDel->SetGridConstraints(4, 0, 1, 1, CATGRID_LEFT);
    CATDlgCheckButton* cb[5] = { _oStf, _oTrans, _oOpen, _oSF, _oDel };
    for (int i = 0; i < 5; i++) AddAnalyseNotificationCB(cb[i], cb[i]->GetChkBModifyNotification(), (CATCommandMethod)&HWOMidCmd::OnModify, NULL);
    CATDlgLabel* on = new CATDlgLabel(pOpt, "OptNote", CATDlgLabLeft); on->SetGridConstraints(5, 0, 1, 1, CATGRID_LEFT);

    _summary = new CATDlgLabel(_dlg, "Summary", CATDlgLabLeft);
    _summary->SetGridConstraints(2, 0, 1, 1, CATGRID_4SIDES);

    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaOKNotification(),    (CATCommandMethod)&HWOMidCmd::OnOK, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaAPPLYNotification(), (CATCommandMethod)&HWOMidCmd::OnApply, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaCLOSENotification(), (CATCommandMethod)&HWOMidCmd::OnClose, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetWindCloseNotification(), (CATCommandMethod)&HWOMidCmd::OnClose, NULL);
}

// ---------------------------------------------------------------------
void HWOMidCmd::ToDialog()
{
    _loading = 1;
    _webN = _inp.webN; _nWeb = _inp.nWeb;
    for (size_t i = 0; i < _num.size(); i++) _num[i].w->SetValue(*_num[i].target, 0);
    std::vector<std::string> keys = PresetKeys(); int sel = (int)keys.size();
    for (size_t i = 0; i < keys.size(); i++) if (keys[i] == _inp.type) sel = (int)i;
    _preset->SetSelect(sel, 0);
    CATUnicodeString t = U(_opt.tag); _tag->SetLine(t, 0);
    _nLB->SetSelect(_inp.nLB < 0 ? 0 : _inp.nLB > 2 ? 2 : _inp.nLB, 0);
    _coCont->SetState(_inp.coCont ? CATDlgCheck : CATDlgUncheck, 0);
    for (int i = 0; i < 14; i++) {
        const Scant& s = _inp.sc[GROUP_KEYS[i]];
        _scT[i]->SetValue(s.hasT ? s.t : 5, 0);
        int m = 0; for (int k = 0; k < 5; k++) if (s.mat == MATERIALS[k]) m = k;
        _scMat[i]->SetSelect(m, 0);
        int p = 0; for (int k = 0; k < 14; k++) if (s.prof == PROFILES[k]) p = k + 1;
        _scProf[i]->SetSelect(p, 0);
    }
    _oStf->SetState(_opt.stiffeners ? CATDlgCheck : CATDlgUncheck, 0);
    _oTrans->SetState(_opt.transverse ? CATDlgCheck : CATDlgUncheck, 0);
    _oOpen->SetState(_opt.openings ? CATDlgCheck : CATDlgUncheck, 0);
    _oSF->SetState(_opt.sideFrames ? CATDlgCheck : CATDlgUncheck, 0);
    _oDel->SetState(CATDlgCheck, 0);
    _loading = 0;
}

void HWOMidCmd::FromDialog()
{
    for (size_t i = 0; i < _num.size(); i++) *_num[i].target = _num[i].w->GetValue();
    _inp.webN = (int)(_webN + 0.5); _inp.nWeb = (int)(_nWeb + 0.5);
    int sel = _preset->GetSelect(); std::vector<std::string> keys = PresetKeys();
    if (sel < 0 || sel >= (int)keys.size()) _inp.type = "custom";
    else _inp.type = keys[sel];                                           // type drives the tanker MARPOL check (demo)
    CATUnicodeString t; _tag->GetLine(t, 0); _opt.tag = t.ConvertToChar();
    if (_opt.tag.empty()) _opt.tag = "MS";
    _inp.nLB = _nLB->GetSelect(); if (_inp.nLB < 0) _inp.nLB = 0;
    _inp.coCont = _coCont->GetState() == CATDlgCheck;
    for (int i = 0; i < 14; i++) {
        Scant& s = _inp.sc[GROUP_KEYS[i]];
        if (s.hasT) s.t = _scT[i]->GetValue();
        int m = _scMat[i]->GetSelect(); if (m >= 0 && m < 5) s.mat = MATERIALS[m];
        int p = _scProf[i]->GetSelect(); s.prof = p > 0 && p <= 14 ? PROFILES[p - 1] : "";
    }
    _opt.stiffeners = _oStf->GetState() == CATDlgCheck; _opt.transverse = _oTrans->GetState() == CATDlgCheck;
    _opt.openings = _oOpen->GetState() == CATDlgCheck;  _opt.sideFrames = _oSF->GetState() == CATDlgCheck;
}

void HWOMidCmd::Refresh()
{
    FromDialog();
    Model M = Build(_inp);
    std::string s;
    if (M.ok) {
        MidPlan P = PlanMidship(M, _opt);
        char b[600];
        std::snprintf(b, sizeof b, "Plate systems %d · longitudinals %d · transverse members %d · frames %d\nZ_deck / Wmin %s · Z_bottom / Wmin %s  (NA %s m, I %s m4)\n",
                      (int)M.plates.size(), M.StiffenerCount(), (int)M.members.size(), (int)M.frames.size(),
                      Fmt(M.props.rd, 2).c_str(), Fmt(M.props.rb, 2).c_str(), Fmt(M.props.NA, 3).c_str(), Fmt(M.props.I, 1).c_str());
        s = b + PlanSummary(P);
    }
    for (size_t i = 0; i < M.issues.size() && i < 6; i++) s += "\n" + M.issues[i].lv + " · " + M.issues[i].msg;
    if (_editMode) s += "\n(Edit : OK replaces the objects of tag '" + _opt.tag + "')";
    CATUnicodeString u = U(s); _summary->SetTitle(u);
    _dlg->SetOKSensitivity(M.ok ? CATDlgEnable : CATDlgDisable);         // NG -> no OK / Apply  [C] CATDlgDialog
    _dlg->SetAPPLYSensitivity(M.ok ? CATDlgEnable : CATDlgDisable);
    for (size_t i = 0; i < _num.size(); i++) if (_num[i].target == &_inp.yLB) _num[i].w->SetSensitivity(_inp.nLB == 2 ? CATDlgEnable : CATDlgDisable);
}

void HWOMidCmd::OnModify(CATCommand*, CATNotification*, CATCommandClientData) { if (!_loading) Refresh(); }

void HWOMidCmd::OnPreset(CATCommand*, CATNotification*, CATCommandClientData)
{
    if (_loading) return;
    int sel = _preset->GetSelect(); std::vector<std::string> keys = PresetKeys();
    if (sel < 0 || sel >= (int)keys.size()) { Refresh(); return; }
    FromDialog();
    _inp = Preset(keys[sel]);                                             // demo : every value from the preset
    ToDialog(); Refresh();
}

void HWOMidCmd::OnEstimate(CATCommand*, CATNotification*, CATCommandClientData)
{
    FromDialog(); _inp.sc = AutoScant(_inp); ToDialog(); Refresh();      // demo "추정값으로 채우기"
}

void HWOMidCmd::OnAutoSize(CATCommand*, CATNotification*, CATCommandClientData)
{
    FromDialog();
    AutoSizeResult r = AutoSize(_inp);                                     // demo "Scantling 자동 조정"
    if (r.model.ok) _inp = r.inp;
    ToDialog(); Refresh();
    std::string m = r.log.empty() ? std::string("No change (already satisfied or not possible)") : std::string("Auto size : ");
    for (size_t i = 0; i < r.log.size(); i++) m += (i ? ", " : "") + std::string(Group(r.log[i].grp)->en) + " " + Fmt(r.log[i].from, 1) + "->" + Fmt(r.log[i].to, 1);
    if (!r.log.empty()) m += r.ok ? " mm (Wmin satisfied)" : " mm (still below Wmin at the caps)";
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (pFrame) {
        CATDlgNotify* pN = new CATDlgNotify(pFrame->GetMainWindow(), "HWOMidAuto", CATDlgNfyInformation);
        CATUnicodeString msg = U(m), title("HWO Midship SFD"); pN->DisplayBlocked(msg, title); pN->RequestDelayedDestruction();
    }
}

void HWOMidCmd::OnApply(CATCommand*, CATNotification*, CATCommandClientData)
{
    FromDialog();
    std::string rep = Run(_inp, _opt, _oDel->GetState() == CATDlgCheck);
    _editMode = 1;
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (pFrame) {
        CATDlgNotify* pN = new CATDlgNotify(pFrame->GetMainWindow(), "HWOMidResult", CATDlgNfyInformation);
        CATUnicodeString msg = U(rep), title("HWO Midship SFD");
        pN->DisplayBlocked(msg, title);
        pN->RequestDelayedDestruction();
    }
    Refresh();
}

void HWOMidCmd::OnOK(CATCommand* c, CATNotification* n, CATCommandClientData d) { OnApply(c, n, d); OnClose(c, n, d); }

void HWOMidCmd::OnClose(CATCommand*, CATNotification*, CATCommandClientData)
{
    if (_dlg) _dlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
}

// ---------------------------------------------------------------------
std::string HWOMidCmd::Run(const Inputs& inp, const PlanOptions& dlg, bool iDelete)
{
    Model M = Build(inp);
    if (!M.ok) { std::string r = "Model has NG items, nothing created:"; for (size_t i = 0; i < M.issues.size(); i++) r += "\n" + M.issues[i].lv + " " + M.issues[i].msg; return r; }
    PlanOptions o; std::string cfg = LoadConfig(o);                     // maps / anchor / throw rule from the config folder
    o.tag = dlg.tag; o.stiffeners = dlg.stiffeners; o.transverse = dlg.transverse; o.openings = dlg.openings; o.sideFrames = dlg.sideFrames;
    MidPlan P = PlanMidship(M, o);
    HWOMidBuilderCAA builder;
    BuildSummary s = BuildMidship(P, builder, iDelete);

    char iso[32]; std::time_t now = std::time(0); std::strftime(iso, sizeof iso, "%Y-%m-%dT%H:%M:%S", std::localtime(&now));
    std::string r = "Midship " + o.tag + " (" + inp.type + ") -> UI-active SFD part\n" + PlanSummary(P) + "\n\n";
    r += s.started ? SummaryText(s) : std::string("NOT STARTED");
    char b[300];
    std::snprintf(b, sizeof b, "\n\nSection : A %s m2, NA %s m, I %s m4, Z_deck %s m3 (Wmin %s), Z_bottom %s m3 (Wmin %s)",
                  Fmt(M.props.A, 3).c_str(), Fmt(M.props.NA, 3).c_str(), Fmt(M.props.I, 2).c_str(), Fmt(M.props.Zd, 2).c_str(), Fmt(M.props.Wd, 2).c_str(),
                  Fmt(M.props.Zb, 2).c_str(), Fmt(M.props.Wb, 2).c_str());
    r += b;
    for (size_t i = 0; i < M.issues.size(); i++) r += "\n" + M.issues[i].lv + " " + M.issues[i].msg;
    r += "\nConfig : " + cfg;
    for (size_t i = 0; i < s.log.size() && i < 15; i++) r += "\n" + s.log[i];
    if (s.log.size() > 15) r += "\n... (" + std::to_string(s.log.size()) + " lines in the report file)";
    WriteSpec(o.tag, inp); WriteSpec("last", inp);
    std::string full = r; for (size_t i = 15; i < s.log.size(); i++) full += "\n" + s.log[i];
    std::string dir = WriteOutputs(M, P, full, iso);
    r += "\nFiles : " + dir + "/HWO_MID_" + o.tag + "_{report.txt, plan.csv, buildplan.json, scantling.csv}";
    return r;
}
