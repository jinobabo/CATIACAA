// =====================================================================
// HWOOcxSfdCmd.cpp - v02..v05 (see header; v03: bracket / knuckle-split options; v04/v05: openings)
//   Dialog calls = the forms compiled in HWOStairCmd (R2026x): CATDlgCombo SetLine(u,-1,0)/SetSelect(i,0)/GetSelect,
//   CATDlgSpinner(CATDlgSpnEntry|CATDlgSpnDouble) SetMinMaxStep(a,b,s,0)/SetValue(v,0)/GetValue, CATDlgEditor SetLine/GetLine,
//   CATDlgCheckButton SetState/GetState, CATDlgDialog CATDlgWndBtnOKApplyClose notifications, CATDlgNotify::DisplayBlocked
// =====================================================================
#include "HWOOcxSfdCmd.h"
#include "HWOOcxSfdBuilder.h"
#include "HWOOcxRun.h"
#include "CATApplicationFrame.h"
#include "CATDlgFile.h"
#include "CATDlgDialog.h"
#include "CATDlgGridConstraints.h"
#include "CATDlgFrame.h"
#include "CATDlgCombo.h"
#include "CATDlgEditor.h"
#include "CATDlgSpinner.h"
#include "CATDlgCheckButton.h"
#include "CATDlgLabel.h"
#include "CATDlgNotify.h"
#include "CATUnicodeString.h"
#include "CATString.h"
#include "CATCreateExternalObject.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace hwo::ocx;
CATCreateClass(HWOOcxSfdCmd);
CATImplementClass(HWOOcxSfdCmd, Implementation, CATCommand, CATNull);

static CATUnicodeString U(const std::string& s) { CATUnicodeString u; u.BuildFromUTF8(s.c_str(), s.size()); return u; }
static std::string ToUtf8(const CATUnicodeString& u)
{
#ifdef _WIN32
    int n = u.GetLengthInChar(); if (n <= 0) return std::string();
    std::vector<wchar_t> w((size_t)n * 2 + 2, L'\0'); u.ConvertToWChar(&w[0]);
    int len = WideCharToMultiByte(CP_UTF8, 0, &w[0], -1, NULL, 0, NULL, NULL); if (len <= 1) return std::string();
    std::string s((size_t)len - 1, '\0'); WideCharToMultiByte(CP_UTF8, 0, &w[0], -1, &s[0], len, NULL, NULL); return s;
#else
    return std::string(u.ConvertToChar());
#endif
}
static std::string Join(const std::string& d, const std::string& f) { return d + (d.empty() || d[d.size() - 1] == '\\' || d[d.size() - 1] == '/' ? "" : "\\") + f; }

HWOOcxSfdCmd::HWOOcxSfdCmd() : CATCommand(NULL, "HWOOcxSfdCmd"), _pFileDlg(NULL), _dlg(NULL), _desc(NULL), _mode(NULL), _name(NULL), _max(NULL),
    _del(NULL), _dry(NULL), _curved(NULL), _brk(NULL), _split(NULL), _hole(NULL), _summary(NULL), _run(NULL), _limitMode("contour")
{
    RequestStatusChange(CATCommandMsgRequestExclusiveMode);
}
HWOOcxSfdCmd::~HWOOcxSfdCmd()
{
    if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; }
    if (_dlg) { _dlg->RequestDelayedDestruction(); _dlg = NULL; }
    delete _run; _run = NULL;
}
void HWOOcxSfdCmd::Notify(const std::string& title, const std::string& text)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame(); if (!pFrame) return;
    CATDlgNotify* pN = new CATDlgNotify(pFrame->GetMainWindow(), "HWOOcxSfdResult", CATDlgNfyInformation);
    pN->DisplayBlocked(U(text), U(title));
    pN->RequestDelayedDestruction();
}

CATStatusChangeRC HWOOcxSfdCmd::Activate(CATCommand*, CATNotification*)
{
    std::string why;
    if (!HWOOcxSfdBuilder::ActivePartOk(why)) {                      // fail early, before reading 20 MB
        Notify("HWO OCX → SFD", "SFD 3D Part를 먼저 활성화(UI-active)하세요.\n\n" + why);
        RequestDelayedDestruction(); return CATStatusChangeRCCompleted;
    }
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
    _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOOcxSfdFile", CATDlgWndModal);
    CATUnicodeString names[2] = { U("OCX (*.ocx; *.3docx; *.xml; *.doc)"), U("All files (*.*)") };
    CATString        exts[2]  = { CATString("*.ocx;*.3docx;*.xml;*.doc"), CATString("*.*") };
    _pFileDlg->SetFilterStrings(names, exts, 2);
    _pFileDlg->SetTitle(U("HWO OCX → SFD Plates — OCX 파일 선택"));
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(),     (CATCommandMethod)&HWOOcxSfdCmd::OnFileOK, NULL);
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnFileCancel, NULL);
    _pFileDlg->SetVisibility(CATDlgShow);
    return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOOcxSfdCmd::Cancel(CATCommand*, CATNotification*)
{
    if (_dlg) _dlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction(); return CATStatusChangeRCCompleted;
}
void HWOOcxSfdCmd::OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData) { _pFileDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }

void HWOOcxSfdCmd::OnFileOK(CATCommand*, CATNotification*, CATCommandClientData)
{
    CATUnicodeString path; _pFileDlg->GetSelection(path); _pFileDlg->SetVisibility(CATDlgHide);
    _run = new RunOutput();
    RunCheck(ToUtf8(path), *_run);
    if (_run->result.fatal) { Notify("HWO OCX → SFD", "OCX로 읽지 못했습니다:\n" + _run->model.parseError); RequestDelayedDestruction(); return; }
    // options: %HWO_OCX_CONFIG%\hwo_ocx_sfd_options.txt, hwo_ocx_material_map.csv (optional)
    const char* cfg = std::getenv("HWO_OCX_CONFIG"); std::string txt;
    if (cfg && *cfg) {
        if (ReadUtf8File(Join(cfg, "hwo_ocx_sfd_options.txt"), txt)) LoadSfdOptions(txt, _opt, _optMsg);
        if (ReadUtf8File(Join(cfg, "hwo_ocx_material_map.csv"), txt)) LoadMaterialMap(txt, _opt);
    }
    std::map<std::string, int> cnt;
    for (size_t i = 0; i < _run->model.objs.size(); i++) { const OcxObj& o = _run->model.objs[i];
        if (o.kind == kPlate || o.kind == kBracket) cnt[o.panel >= 0 ? _run->model.panels[o.panel].desc : std::string()]++; }
    for (std::map<std::string, int>::const_iterator i = cnt.begin(); i != cnt.end(); ++i) _descs.push_back(i->first);
    BuildDialog(); Refresh(); _dlg->SetVisibility(CATDlgShow);
}

void HWOOcxSfdCmd::BuildDialog()
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    _dlg = new CATDlgDialog(pFrame ? pFrame->GetMainWindow() : NULL, "HWOOcxSfdDlg", CATDlgWndBtnOKApplyClose | CATDlgGridLayout);
    _dlg->SetTitle(U("HWO OCX → SFD Plates — " + (_run->model.vesselName.empty() ? _run->stem : _run->model.vesselName)));
    CATDlgFrame* f = new CATDlgFrame(_dlg, "SelFrame", CATDlgGridLayout); f->SetGridConstraints(0, 0, 1, 1, CATGRID_4SIDES); f->SetTitle(U("생성 대상"));
    CATDlgLabel* l0 = new CATDlgLabel(f, "DescLbl"); l0->SetGridConstraints(0, 0, 1, 1, CATGRID_LEFT); l0->SetTitle(U("Panel Description"));
    _desc = new CATDlgCombo(f, "Desc", CATDlgCmbDropDown); _desc->SetGridConstraints(0, 1, 1, 1, CATGRID_4SIDES);
    { CATUnicodeString a = U("(전체)"); _desc->SetLine(a, -1, 0); }
    int deck = 0;
    for (size_t i = 0; i < _descs.size(); i++) { CATUnicodeString u = U(_descs[i].empty() ? "(Description 없음)" : _descs[i]); _desc->SetLine(u, -1, 0); if (_descs[i] == "General Deck") deck = (int)i + 1; }
    _desc->SetSelect(deck, 0);                                        // first run: decks only (small, flat, easy to check)
    CATDlgLabel* l1 = new CATDlgLabel(f, "NameLbl"); l1->SetGridConstraints(1, 0, 1, 1, CATGRID_LEFT); l1->SetTitle(U("이름 포함 (예: DKSG)"));
    _name = new CATDlgEditor(f, "Name"); _name->SetGridConstraints(1, 1, 1, 1, CATGRID_4SIDES);
    CATDlgLabel* l2 = new CATDlgLabel(f, "MaxLbl"); l2->SetGridConstraints(2, 0, 1, 1, CATGRID_LEFT); l2->SetTitle(U("최대 개수 (0 = 전체)"));
    _max = new CATDlgSpinner(f, "Max", CATDlgSpnEntry | CATDlgSpnDouble); _max->SetGridConstraints(2, 1, 1, 1, CATGRID_4SIDES);
    _max->SetMinMaxStep(0, 10000, 1, 0); _max->SetValue(_opt.maxPlates, 0);
    CATDlgLabel* l3 = new CATDlgLabel(f, "ModeLbl"); l3->SetGridConstraints(3, 0, 1, 1, CATGRID_LEFT); l3->SetTitle(U("판 경계 방식"));
    _mode = new CATDlgCombo(f, "Mode", CATDlgCmbDropDown); _mode->SetGridConstraints(3, 1, 1, 1, CATGRID_4SIDES);
    { CATUnicodeString a = U("윤곽 스케치 1개 (contour)"), b = U("변마다 평면 (planes, 볼록 판만)"); _mode->SetLine(a, -1, 0); _mode->SetLine(b, -1, 0); _mode->SetSelect(0, 0); }
    CATDlgFrame* g = new CATDlgFrame(_dlg, "OptFrame", CATDlgGridLayout); g->SetGridConstraints(1, 0, 1, 1, CATGRID_4SIDES); g->SetTitle(U("옵션"));
    _del = new CATDlgCheckButton(g, "OptDelete"); _del->SetGridConstraints(0, 0, 1, 1, CATGRID_LEFT); _del->SetState(CATDlgCheck, 0); _del->SetTitle(U("이전 OCX_ 객체와 세트를 먼저 삭제"));
    _curved = new CATDlgCheckButton(g, "OptCurved"); _curved->SetGridConstraints(1, 0, 1, 1, CATGRID_LEFT); _curved->SetState(_opt.includeCurved ? CATDlgCheck : CATDlgUncheck, 0); _curved->SetTitle(U("곡판 포함 (근사 평면)"));
    _brk = new CATDlgCheckButton(g, "OptBracket"); _brk->SetGridConstraints(2, 0, 1, 1, CATGRID_LEFT); _brk->SetState(_opt.includeBrackets ? CATDlgCheck : CATDlgUncheck, 0); _brk->SetTitle(U("브래킷 포함 (평판으로 생성)"));
    _split = new CATDlgCheckButton(g, "OptSplit"); _split->SetGridConstraints(3, 0, 1, 1, CATGRID_LEFT); _split->SetState(_opt.splitKinked ? CATDlgCheck : CATDlgUncheck, 0); _split->SetTitle(U("꺾인 판은 평면 조각으로 나눠 생성"));
    _hole = new CATDlgCheckButton(g, "OptOpening"); _hole->SetGridConstraints(4, 0, 1, 1, CATGRID_LEFT); _hole->SetState(_opt.includeOpenings ? CATDlgCheck : CATDlgUncheck, 0); _hole->SetTitle(U("Opening 포함 (SFD Opening + 가장자리 노치)"));
    _dry = new CATDlgCheckButton(g, "OptDry"); _dry->SetGridConstraints(5, 0, 1, 1, CATGRID_LEFT); _dry->SetState(CATDlgUncheck, 0); _dry->SetTitle(U("계획만 (CSV만 쓰고 생성 안 함)"));
    _summary = new CATDlgLabel(_dlg, "Summary", CATDlgLabLeft); _summary->SetGridConstraints(2, 0, 1, 1, CATGRID_4SIDES);
    AddAnalyseNotificationCB(_desc, _desc->GetComboSelectNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnModify, NULL);
    AddAnalyseNotificationCB(_name, _name->GetEditModifyNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnModify, NULL);
    AddAnalyseNotificationCB(_max, _max->GetSpinnerModifyNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnModify, NULL);
    AddAnalyseNotificationCB(_curved, _curved->GetChkBModifyNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnModify, NULL);
    AddAnalyseNotificationCB(_brk, _brk->GetChkBModifyNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnModify, NULL);
    AddAnalyseNotificationCB(_split, _split->GetChkBModifyNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnModify, NULL);
    AddAnalyseNotificationCB(_hole, _hole->GetChkBModifyNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnModify, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaOKNotification(),    (CATCommandMethod)&HWOOcxSfdCmd::OnOK, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaAPPLYNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnModify, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaCLOSENotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnClose, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetWindCloseNotification(), (CATCommandMethod)&HWOOcxSfdCmd::OnClose, NULL);
}

void HWOOcxSfdCmd::FromDialog()
{
    int d = _desc->GetSelect(); _opt.descFilter = d > 0 && d <= (int)_descs.size() ? _descs[d - 1] : std::string();
    CATUnicodeString nm; _name->GetLine(nm, 0); _opt.nameFilter = ToUtf8(nm);
    _opt.maxPlates = (int)(_max->GetValue() + 0.5);
    _opt.includeCurved = _curved->GetState() == CATDlgCheck;
    _opt.includeBrackets = _brk->GetState() == CATDlgCheck;
    _opt.splitKinked = _split->GetState() == CATDlgCheck;
    _opt.includeOpenings = _hole->GetState() == CATDlgCheck;
    _limitMode = _mode->GetSelect() == 1 ? "planes" : "contour";
}
void HWOOcxSfdCmd::Refresh()
{
    FromDialog();
    SfdPlan p = PlanSfdPlates(_run->model, _run->result, _opt);
    std::string s = "생성 예정: SFD Panel " + std::to_string(p.plates.size()) + " (Plate " + std::to_string(p.nPlates) + " · Bracket " + std::to_string(p.nBrackets)
        + " · 꺾인 판 " + std::to_string(p.nSplit) + "→조각 " + std::to_string(p.nFacets) + ") · 지지 평면 " + std::to_string(p.planes.size())
        + "\nOpening " + std::to_string(p.nHoles + p.nNotches) + " (판 안 구멍 " + std::to_string(p.nHoles) + " · 가장자리 노치 " + std::to_string(p.nNotches) + " · 미반영 " + std::to_string(p.holeSkipped.size()) + ")"
        + " · 제외 " + std::to_string(p.skipped.size()) + "\n이름 접두어 '" + _opt.prefix + "' · 세트 " + p.setName + " · 카테고리 기본 " + _opt.category
        + "\nStiffener · Seam · Edge Reinforcement는 v05에서 만들지 않습니다.";
    if (!_optMsg.empty()) s += "\n옵션: " + _optMsg;
    _summary->SetTitle(U(s));
}
void HWOOcxSfdCmd::OnModify(CATCommand*, CATNotification*, CATCommandClientData) { Refresh(); }
void HWOOcxSfdCmd::OnClose(CATCommand*, CATNotification*, CATCommandClientData) { if (_dlg) _dlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }

void HWOOcxSfdCmd::OnOK(CATCommand* c, CATNotification* n, CATCommandClientData d)
{
    FromDialog();
    SfdPlan plan = PlanSfdPlates(_run->model, _run->result, _opt);
    bool dry = _dry->GetState() == CATDlgCheck, del = _del->GetState() == CATDlgCheck;
    std::string base = Join(_run->outDir, _run->stem);
    if (dry) {
        WriteUtf8File(base + "_sfd_plan.csv", plan.Csv());
        Notify("HWO OCX → SFD (계획만)", plan.Summary() + "\n계획 파일: " + base + "_sfd_plan.csv");
        return;                                                        // dialog stays open
    }
    std::vector<HWOOcxPlateResult> res; int deleted = 0;
    std::string err = HWOOcxSfdBuilder::Execute(plan, _opt, _limitMode, del, res, deleted);
    WriteUtf8File(base + "_sfd_result.csv", HWOOcxSfdBuilder::ResultCsv(plan, res));
    if (!err.empty() && err[0] != '@') { Notify("HWO OCX → SFD", "생성하지 못했습니다: " + err); return; }
    int ok = 0, warn = 0, fail = 0; std::map<std::string, int> steps;
    int oOk = 0, oFail = 0; for (size_t i = 0; i < res.size(); i++) { oOk += res[i].openingsOk; oFail += res[i].openingsFail; }
    for (size_t i = 0; i < res.size(); i++) { if (res[i].status == "OK") ok++; else if (res[i].status == "WARN") warn++; else { fail++; steps[res[i].step]++; } }
    std::string t = "SFD Panel 생성: 성공 " + std::to_string(ok) + " · 경고 " + std::to_string(warn) + " · 실패 " + std::to_string(fail)
        + " / 계획 " + std::to_string(plan.plates.size())
        + "\nSFD Opening: 성공 " + std::to_string(oOk) + " · 실패 " + std::to_string(oFail) + " · 가장자리 노치(외곽선) " + std::to_string(plan.nNotches)
        + "\n이전 객체 삭제 " + std::to_string(deleted) + " · 제외(계획 단계) " + std::to_string(plan.skipped.size()) + "\n";
    if (!err.empty()) t += "\n" + err.substr(1) + "\n";
    if (fail) { t += "\n실패 단계:\n"; for (std::map<std::string, int>::const_iterator i = steps.begin(); i != steps.end(); ++i) t += "  " + i->first + " ×" + std::to_string(i->second) + "\n"; }
    if (warn) { for (size_t i = 0; i < res.size(); i++) if (res[i].status == "WARN") { t += "\n경고 예) " + res[i].sfdName + ": " + res[i].msg + "\n"; break; } }
    t += "\n결과 파일: " + base + "_sfd_result.csv";
    Notify("HWO OCX → SFD", t);
    OnClose(c, n, d);
}
