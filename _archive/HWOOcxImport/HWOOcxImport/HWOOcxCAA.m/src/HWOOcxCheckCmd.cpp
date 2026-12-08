// =====================================================================
// HWOOcxCheckCmd.cpp - v01 (see header)
//   Dialog classes / methods / styles checked in generated/refman/Dialog (R2026x) and L1Class.txt:
//     CATDlgFile::SetFilterStrings(CATUnicodeString*, CATString*, int) · GetSelection(CATUnicodeString&)            [C]
//     CATDlgDialog styles CATDlgWndBtnClose | CATDlgGridLayout · GetDiaCLOSENotification / GetWindCloseNotification  [C]
//     CATDlgTabContainer(parent, name) / CATDlgTabPage(container, name, style)                                       [C]
//     CATDlgEditor style CATDlgEdtMultiline | CATDlgEdtReadOnly · SetLine(line, -1 = append) · SetVisibleTextHeight/Width [C]
//     CATDlgMultiList SetColumnTitles(n, titles) · SetColumnItem(col, text, row = -1 append, CATDlgDataAdd)
//                     SetVisibleLineCount · SetColumnTextWidth                                                       [C]
//     CATUnicodeString::BuildFromUTF8(char*, size_t) · ConvertToWChar(wchar_t*) · GetLengthInChar()                 [C]
//   Command class registration = HWOStairGen R2026x build: CATDeclareClass + CATCreateClass + CATImplementClass.
// =====================================================================
#include "HWOOcxCheckCmd.h"
#include "HWOOcxRun.h"
#include "CATApplicationFrame.h"
#include "CATDlgFile.h"
#include "CATDlgDialog.h"
#include "CATDlgGridConstraints.h"   // CATGRID_LEFT / CATGRID_4SIDES (R2026x, as in HWOStairCmd)
#include "CATDlgTabContainer.h"
#include "CATDlgTabPage.h"
#include "CATDlgEditor.h"
#include "CATDlgMultiList.h"
#include "CATDlgLabel.h"
#include "CATDlgNotify.h"
#include "CATUnicodeString.h"
#include "CATString.h"
#include "CATCreateExternalObject.h"
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace hwo::ocx;
CATCreateClass(HWOOcxCheckCmd);
CATImplementClass(HWOOcxCheckCmd, Implementation, CATCommand, CATNull);   // R2026x: CATDeclareClass needs it (HWOStairGen fix)

static const int kMaxIssueRows  = 5000;     // dialog only; the CSV files always hold every row
static const int kMaxObjectRows = 30000;

// ---------------------------------------------------------------- strings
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
static std::string Fx(double v, int d) { char b[64]; std::snprintf(b, sizeof b, "%.*f", d, v); return b; }

// ---------------------------------------------------------------- command
HWOOcxCheckCmd::HWOOcxCheckCmd() : CATCommand(NULL, "HWOOcxCheckCmd"), _pFileDlg(NULL), _dlg(NULL)
{
    RequestStatusChange(CATCommandMsgRequestExclusiveMode);
}
HWOOcxCheckCmd::~HWOOcxCheckCmd()
{
    if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; }
    if (_dlg) { _dlg->RequestDelayedDestruction(); _dlg = NULL; }
}

CATStatusChangeRC HWOOcxCheckCmd::Activate(CATCommand*, CATNotification*)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
    _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOOcxFile", CATDlgWndModal);
    // OCX exports come with various extensions (.ocx, .3docx, .xml - and .doc for H2597_A): the content decides [D]
    CATUnicodeString names[2] = { U("OCX (*.ocx; *.3docx; *.xml; *.doc)"), U("All files (*.*)") };
    CATString        exts[2]  = { CATString("*.ocx;*.3docx;*.xml;*.doc"), CATString("*.*") };
    _pFileDlg->SetFilterStrings(names, exts, 2);
    _pFileDlg->SetTitle(U("HWO OCX Check — OCX 파일 선택"));
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(),     (CATCommandMethod)&HWOOcxCheckCmd::OnFileOK, NULL);
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOOcxCheckCmd::OnFileCancel, NULL);
    _pFileDlg->SetVisibility(CATDlgShow);
    return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOOcxCheckCmd::Cancel(CATCommand*, CATNotification*)
{
    if (_dlg) _dlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
    return CATStatusChangeRCCompleted;
}
void HWOOcxCheckCmd::OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData)
{
    _pFileDlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
}
void HWOOcxCheckCmd::OnFileOK(CATCommand*, CATNotification*, CATCommandClientData)
{
    CATUnicodeString path; _pFileDlg->GetSelection(path); _pFileDlg->SetVisibility(CATDlgHide);
    RunOutput* r = new RunOutput();                          // model can be large: heap, released after the dialog is filled
    RunCheck(ToUtf8(path), *r);
    ShowResult(*r);
    delete r;
}
void HWOOcxCheckCmd::OnClose(CATCommand*, CATNotification*, CATCommandClientData)
{
    if (_dlg) _dlg->SetVisibility(CATDlgHide);
    RequestDelayedDestruction();
}
std::string HWOOcxCheckCmd::Run(const std::string& iUtf8Path)
{
    RunOutput r; RunCheck(iUtf8Path, r); return r.report;
}

// ---------------------------------------------------------------- result dialog
void HWOOcxCheckCmd::ShowResult(const RunOutput& r)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame(); if (!pFrame) return;
    _dlg = new CATDlgDialog(pFrame->GetMainWindow(), "HWOOcxCheckDlg", CATDlgWndBtnClose | CATDlgGridLayout);
    std::string vessel = r.model.vesselName.empty() ? r.stem : r.model.vesselName;
    _dlg->SetTitle(U("HWO OCX Check — " + vessel + (r.result.fatal ? "  [읽기 실패]" : "  [ERROR " + std::to_string(r.result.nErr) + " · WARN " + std::to_string(r.result.nWarn) + "]")));

    CATDlgLabel* head = new CATDlgLabel(_dlg, "Head", CATDlgLabLeft);
    head->SetGridConstraints(0, 0, 1, 1, CATGRID_4SIDES);
    std::string h = r.result.fatal ? "OCX로 읽지 못했습니다: " + r.model.parseError
        : "Panel " + std::to_string(r.model.panels.size()) + " · Plate " + std::to_string(r.model.Count(kPlate)) + " · Stiffener " + std::to_string(r.model.Count(kStiffener))
          + " · Bracket " + std::to_string(r.model.Count(kBracket)) + " · Seam " + std::to_string(r.model.Count(kSeam)) + " · Opening " + std::to_string(r.model.Count(kHole))
          + "   |   읽기 " + Fx(r.model.seconds, 2) + " s";
    head->SetTitle(U(h));

    CATDlgTabContainer* tabs = new CATDlgTabContainer(_dlg, "Tabs");
    tabs->SetGridConstraints(1, 0, 1, 1, CATGRID_4SIDES);
    CATDlgTabPage* pSum = new CATDlgTabPage(tabs, "PgSummary", CATDlgGridLayout); pSum->SetTitle(U("요약"));
    FillSummary(pSum, r);
    if (!r.result.fatal) {
        CATDlgTabPage* pIss = new CATDlgTabPage(tabs, "PgIssues", CATDlgGridLayout); pIss->SetTitle(U("이슈"));  FillIssues(pIss, r);
        CATDlgTabPage* pObj = new CATDlgTabPage(tabs, "PgObjects", CATDlgGridLayout); pObj->SetTitle(U("객체")); FillObjects(pObj, r);
        CATDlgTabPage* pPan = new CATDlgTabPage(tabs, "PgPanels", CATDlgGridLayout); pPan->SetTitle(U("Panel"));  FillPanels(pPan, r);
    }
    tabs->SetSelectedPage(0, 0);

    CATDlgLabel* foot = new CATDlgLabel(_dlg, "Files", CATDlgLabLeft);
    foot->SetGridConstraints(2, 0, 1, 1, CATGRID_4SIDES);
    std::string f = "결과 파일: " + r.outDir + "  (" + r.stem + "_check_report.txt · _issues.csv · _objects.csv · _panels.csv)";
    if (!r.writeErr.empty()) f += "  — " + r.writeErr;
    foot->SetTitle(U(f));

    AddAnalyseNotificationCB(_dlg, _dlg->GetDiaCLOSENotification(),  (CATCommandMethod)&HWOOcxCheckCmd::OnClose, NULL);
    AddAnalyseNotificationCB(_dlg, _dlg->GetWindCloseNotification(),  (CATCommandMethod)&HWOOcxCheckCmd::OnClose, NULL);
    _dlg->SetVisibility(CATDlgShow);
}

void HWOOcxCheckCmd::FillSummary(CATDialog* page, const RunOutput& r)
{
    CATDlgEditor* ed = new CATDlgEditor(page, "Report", CATDlgEdtMultiline | CATDlgEdtReadOnly);
    ed->SetGridConstraints(0, 0, 1, 1, CATGRID_4SIDES);
    ed->SetVisibleTextHeight(30); ed->SetVisibleTextWidth(120);
    std::istringstream is(r.report); std::string line;
    while (std::getline(is, line)) { if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1); CATUnicodeString u = U(line); ed->SetLine(u, -1); }
}

// one row = SetColumnItem(0, ..) appends the row, the other columns are set on that row index  [C: iRowIndex -1 = append]
static void AddRow(CATDlgMultiList* ml, int row, const std::vector<std::string>& cells)
{
    for (size_t c = 0; c < cells.size(); c++) { CATUnicodeString u = U(cells[c]); ml->SetColumnItem((int)c, u, c == 0 ? -1 : row, CATDlgDataAdd); }
}
static CATDlgMultiList* NewList(CATDialog* page, const char* name, const std::vector<std::string>& titles, const std::vector<int>& widths)
{
    CATDlgMultiList* ml = new CATDlgMultiList(page, name);
    ml->SetGridConstraints(0, 0, 1, 1, CATGRID_4SIDES);
    std::vector<CATUnicodeString> t; for (size_t i = 0; i < titles.size(); i++) t.push_back(U(titles[i]));
    ml->SetColumnTitles((int)t.size(), &t[0]);
    for (size_t i = 0; i < widths.size(); i++) ml->SetColumnTextWidth((int)i, widths[i]);
    ml->SetVisibleLineCount(28);
    return ml;
}
static void Note(CATDialog* page, const char* name, const std::string& text)
{
    CATDlgLabel* l = new CATDlgLabel(page, name, CATDlgLabLeft); l->SetGridConstraints(1, 0, 1, 1, CATGRID_LEFT); l->SetTitle(U(text));
}

void HWOOcxCheckCmd::FillIssues(CATDialog* page, const RunOutput& r)
{
    std::vector<std::string> t; t.push_back("등급"); t.push_back("코드"); t.push_back("객체"); t.push_back("내용"); t.push_back("줄");
    std::vector<int> w; w.push_back(6); w.push_back(6); w.push_back(26); w.push_back(80); w.push_back(8);
    CATDlgMultiList* ml = NewList(page, "IssueList", t, w);
    const std::vector<Issue>& I = r.result.issues; int row = 0;
    for (int sev = kError; sev >= kInfo && row < kMaxIssueRows; sev--)                     // ERROR first, then WARN, INFO
        for (size_t i = 0; i < I.size() && row < kMaxIssueRows; i++) if (I[i].sev == sev) {
            std::vector<std::string> c; c.push_back(SevName(I[i].sev)); c.push_back(I[i].code); c.push_back(I[i].object); c.push_back(I[i].msg);
            c.push_back(I[i].line > 0 ? std::to_string(I[i].line) : ""); AddRow(ml, row++, c); }
    Note(page, "IssueNote", "ERROR " + std::to_string(r.result.nErr) + " · WARN " + std::to_string(r.result.nWarn) + " · INFO " + std::to_string(r.result.nInfo)
        + ((int)I.size() > kMaxIssueRows ? "  (화면 " + std::to_string(kMaxIssueRows) + "행, 전체는 _issues.csv)" : ""));
}

void HWOOcxCheckCmd::FillObjects(CATDialog* page, const RunOutput& r)
{
    std::vector<std::string> t; t.push_back("No"); t.push_back("종류"); t.push_back("이름"); t.push_back("Panel"); t.push_back("두께 / 단면");
    t.push_back("재질"); t.push_back("상태"); t.push_back("3DX 대상 (제안)");
    std::vector<int> w; w.push_back(6); w.push_back(16); w.push_back(30); w.push_back(22); w.push_back(22); w.push_back(7); w.push_back(7); w.push_back(30);
    CATDlgMultiList* ml = NewList(page, "ObjectList", t, w);
    const OcxModel& M = r.model;
    for (size_t i = 0; i < M.objs.size() && (int)i < kMaxObjectRows; i++) {
        const OcxObj& o = M.objs[i]; const ObjResult& q = r.result.obj[i];
        std::string spec = o.thk > 0 ? Fx(o.thk, 1) + " mm" : std::string();
        if (!o.secRef.empty()) for (size_t k = 0; k < M.sections.size(); k++) if (M.sections[k].id == o.secRef) { spec = M.sections[k].name; break; }
        if (!o.holeRef.empty()) for (size_t k = 0; k < M.holes.size(); k++) if (M.holes[k].id == o.holeRef) { spec = M.holes[k].name; break; }
        std::string m; for (size_t k = 0; k < M.materials.size(); k++) if (M.materials[k].id == o.matRef) { m = M.materials[k].name; break; }
        std::vector<std::string> c; c.push_back(std::to_string(i + 1)); c.push_back(KindName(o.kind)); c.push_back(o.name);
        c.push_back(o.panel >= 0 ? M.panels[o.panel].name : ""); c.push_back(spec); c.push_back(m); c.push_back(SevName(q.status)); c.push_back(q.target);
        AddRow(ml, (int)i, c);
    }
    Note(page, "ObjectNote", std::to_string(M.objs.size()) + " objects" + ((int)M.objs.size() > kMaxObjectRows ? "  (화면 " + std::to_string(kMaxObjectRows) + "행, 전체는 _objects.csv)" : "")
        + "  · 3DX 대상은 v02 생성 계획의 제안입니다");
}

void HWOOcxCheckCmd::FillPanels(CATDialog* page, const RunOutput& r)
{
    std::vector<std::string> t; t.push_back("Panel"); t.push_back("Description"); t.push_back("Tight"); t.push_back("Plate"); t.push_back("Stiff.");
    t.push_back("Bracket"); t.push_back("Opening (판 위)"); t.push_back("상태");
    std::vector<int> w; w.push_back(28); w.push_back(18); w.push_back(10); w.push_back(6); w.push_back(6); w.push_back(7); w.push_back(14); w.push_back(7);
    CATDlgMultiList* ml = NewList(page, "PanelList", t, w);
    const OcxModel& M = r.model;
    for (size_t p = 0; p < M.panels.size(); p++) {
        const OcxPanel& P = M.panels[p]; int c[kKindCount] = { 0 }, placed = 0; Sev worst = kInfo;
        for (size_t k = 0; k < P.objs.size(); k++) {
            int i = P.objs[k]; c[M.objs[i].kind]++; const ObjResult& q = r.result.obj[i];
            if (q.status > worst) worst = q.status;
            if (M.objs[i].kind == kHole && q.hostPlate >= 0) placed++;
        }
        std::vector<std::string> v; v.push_back(P.name); v.push_back(P.desc); v.push_back(P.tight); v.push_back(std::to_string(c[kPlate]));
        v.push_back(std::to_string(c[kStiffener] + c[kEdge])); v.push_back(std::to_string(c[kBracket]));
        v.push_back(std::to_string(c[kHole]) + " (" + std::to_string(placed) + ")"); v.push_back(SevName(worst));
        AddRow(ml, (int)p, v);
    }
    Note(page, "PanelNote", std::to_string(M.panels.size()) + " panels");
}
