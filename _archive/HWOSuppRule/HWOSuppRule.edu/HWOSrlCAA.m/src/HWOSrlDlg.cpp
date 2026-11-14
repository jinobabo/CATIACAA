// HWOSrlDlg.cpp (OUT-223 v01) — see HWOSrlDlg.h
#include "HWOSrlDlg.h"
#include "CATDlgTabContainer.h"
#include "CATDlgTabPage.h"
#include "CATDlgMultiList.h"
#include "CATDlgSelectorList.h"
#include "CATDlgCombo.h"
#include "CATDlgEditor.h"
#include "CATDlgPushButton.h"
#include "CATDlgLabel.h"
#include "CATDlgCheckButton.h"
#include "CATDlgFrame.h"
#include "CATUnicodeString.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <fstream>
#include <sstream>
#include <algorithm>

using namespace HWOSRL;

CATImplementClass(HWOSrlDlg, Implementation, CATDlgDialog, CATNull);

static CATUnicodeString U(const std::string &s) { return CATUnicodeString(s.c_str()); }
static std::string S(const CATUnicodeString &u) { return std::string(u.ConvertToChar()); }
static std::vector<std::string> Words(const std::string &s, const char *sep = " ,;\t")
{
  std::vector<std::string> v; std::string c;
  for (char x : s) { if (strchr(sep, x)) { if (!c.empty()) v.push_back(c); c.clear(); } else c += x; }
  if (!c.empty()) v.push_back(c);
  return v;
}
static const char *kKinds[] = { "MACH", "HULL", "ACCOM", "TANK", "OTHER" };
static const char *kMains[] = { "A", "B", "D", "E", "G", "H", "J", "K", "L", "M", "N", "O" };   // Main Frames (12), Rule기반 p15/p20
// grid layout helper                                                                             [C] CATDialog::SetGridConstraints(short x5)
static void G(CATDialog *d, int r, int c, int rs = 1, int cs = 1) { if (d) d->SetGridConstraints(r, c, rs, cs, CATGRID_4SIDES); }
static CATDlgLabel *Lab(CATDialog *f, const char *id, const char *txt, int r, int c)
{
  CATDlgLabel *l = new CATDlgLabel(f, id); CATUnicodeString t(txt); l->SetTitle(t); G(l, r, c); return l;   // [D] ctor / [C] SetTitle
}
static CATDlgEditor *Edt(CATDialog *f, const char *id, int r, int c, int w = 14)
{
  CATDlgEditor *e = new CATDlgEditor(f, id); e->SetVisibleTextWidth(w); G(e, r, c); return e;                // [C] SetVisibleTextWidth
}
static CATDlgPushButton *Btn(CATDialog *f, const char *id, const char *txt, int r, int c)
{
  CATDlgPushButton *b = new CATDlgPushButton(f, id); CATUnicodeString t(txt); b->SetTitle(t); G(b, r, c); return b;
}
static void Titles(CATDlgMultiList *l, std::initializer_list<const char *> t)
{
  CATUnicodeString a[8]; int n = 0; for (auto x : t) a[n++] = CATUnicodeString(x);
  l->SetColumnTitles(n, a);                                                                                    // [C]
}
// Column numbers in this file are 1-based (as on the HWO screens); CAA column index = number - 1  [E] 0-based as in the CAA Dialog samples.
// Rows are filled in order 0,1,2... right after ClearLine: CATDlgDataAdd creates the cell at that row  [C] class page SetColumnItem.
static void Cell(CATDlgMultiList *l, int col, int row, const std::string &v)
{
  CATUnicodeString u = U(v); l->SetColumnItem(col - 1, u, row, CATDlgDataAdd);                              // [C] SetColumnItem(int,CATUnicodeString&,int,CATULong)
}
static void SetCell(CATDlgMultiList *l, int col, int row, const std::string &v)
{
  CATUnicodeString u = U(v); l->SetColumnItem(col - 1, u, row, CATDlgDataModify);                           // [C]
}
static std::string GetCell(CATDlgMultiList *l, int col, int row) { CATUnicodeString u; l->GetColumnItem(col - 1, u, row); return S(u); }   // [C]
static std::vector<int> Selected(CATDlgMultiList *l)
{
  std::vector<int> v; int n = l->GetSelectCount(); if (n <= 0) return v;                                       // [C]
  std::vector<int> t(n); l->GetSelect(t.data(), n); v.assign(t.begin(), t.end()); return v;                  // [C] GetSelect(int*,int)
}
static std::vector<std::string> SelectedLines(CATDlgSelectorList *l)
{
  std::vector<std::string> v; int n = l->GetSelectCount(); if (n <= 0) return v;                              // [C]
  std::vector<int> t(n); l->GetSelect(t.data(), n);
  for (int i : t) { CATUnicodeString u; l->GetLine(u, i); v.push_back(S(u)); }                                // [C] GetLine(CATUnicodeString&,int)
  return v;
}
static std::string ComboText(CATDlgCombo *c) { int i = c->GetSelect(); if (i < 0) return ""; CATUnicodeString u; c->GetLine(u, i); return S(u); }   // [C]
static std::string EdtText(CATDlgEditor *e) { return S(e->GetText()); }                                        // [C] GetText()
static void SetEdt(CATDlgEditor *e, const std::string &s) { CATUnicodeString u = U(s); e->SetText(u, 0); }     // [C] SetText(CATUnicodeString&,int)

HWOSrlDlg::HWOSrlDlg(CATDialog *iParent, const std::string &iPath, const RuleBook &iBook, const std::vector<std::string> &iSpecs)
  : CATDlgDialog(iParent, "HWOSrlDlg", CATDlgWndBtnOKApplyClose | CATDlgGridLayout), _path(iPath), _book(iBook), _specs(iSpecs)   // [D]
{
  for (auto &s : _book.pipeSpecs) if (std::find(_specs.begin(), _specs.end(), s) == _specs.end()) _specs.push_back(s);
  _book.pipeSpecs = _specs;
}
HWOSrlDlg::~HWOSrlDlg() {}

#define CB(w, ntf, fn) AddAnalyseNotificationCB(w, w->ntf(), (CATCommandMethod)&HWOSrlDlg::fn, NULL)

void HWOSrlDlg::Build()
{
  CATUnicodeString title(("Design Rules - " + _book.project + " / " + _book.ship).c_str()); SetTitle(title);
  _tabs = new CATDlgTabContainer(this, "Tabs"); G(_tabs, 0, 0);
  auto Page = [&](const char *id, const char *t) { CATDlgTabPage *p = new CATDlgTabPage(_tabs, id, CATDlgGridLayout); CATUnicodeString u(t); p->SetTitle(u); return p; };
  auto AreaCombo = [&](CATDialog *f, int r) { Lab(f, (std::string("AreaL") + std::to_string(_areaCombos.size())).c_str(), "Support Area", r, 0);
    CATDlgCombo *c = new CATDlgCombo(f, "AreaC", CATDlgCmbDropDown); G(c, r, 1, 1, 3); CB(c, GetComboSelectNotification, OnAreaCombo); _areaCombos.push_back(c); return c; };

  // ---- 1. Support Area (p8) ------------------------------------------------------------------------------
  CATDlgTabPage *pA = Page("PgArea", "Support Area");
  _areaList = new CATDlgMultiList(pA, "AreaList"); G(_areaList, 0, 0, 1, 6);
  Titles(_areaList, { "Project", "Area Name", "Description", "Type", "Min. Bore", "Max. Bore" });
  _areaList->SetVisibleLineCount(10);
  CB(_areaList, GetListSelectNotification, OnAreaSelect);
  Lab(pA, "LName", "Name", 1, 0); _aName = Edt(pA, "AName", 1, 1);
  Lab(pA, "LDesc", "Description", 1, 2); _aDesc = Edt(pA, "ADesc", 1, 3, 28);
  Lab(pA, "LKind", "Type", 1, 4); _aKind = new CATDlgCombo(pA, "AKind", CATDlgCmbDropDown); G(_aKind, 1, 5);
  for (auto k : kKinds) { CATUnicodeString u(k); _aKind->SetLine(u, -1, CATDlgDataAdd); }
  Lab(pA, "LMin", "Min. Bore", 2, 0); _aMin = Edt(pA, "AMin", 2, 1, 6);
  Lab(pA, "LMax", "Max. Bore", 2, 2); _aMax = Edt(pA, "AMax", 2, 3, 6);
  CB(Btn(pA, "BCreate", "Create", 2, 4), GetPushBActivateNotification, OnAreaCreate);
  CB(Btn(pA, "BModify", "Modify", 2, 5), GetPushBActivateNotification, OnAreaModify);
  CB(Btn(pA, "BDelete", "Delete", 3, 5), GetPushBActivateNotification, OnAreaDelete);

  // ---- 2. Ancillary Selection (p9) -----------------------------------------------------------------------
  CATDlgTabPage *pS = Page("PgAnc", "Ancillary Selection");
  AreaCombo(pS, 0);
  Lab(pS, "LFilt", "Ancillary Filter", 1, 0); _ancFilter = Edt(pS, "AncFilter", 1, 1);
  _ancAll = new CATDlgMultiList(pS, "AncAll", CATDlgLstMultisel); G(_ancAll, 2, 0, 4, 2); Titles(_ancAll, { "Catalogue", "Group", "Description" }); _ancAll->SetVisibleLineCount(14);
  CB(Btn(pS, "BAdd", "  >  ", 3, 2), GetPushBActivateNotification, OnAncAdd);      // '▶'
  CB(Btn(pS, "BRem", "  <  ", 4, 2), GetPushBActivateNotification, OnAncRemove);   // '◀'
  _ancSel = new CATDlgMultiList(pS, "AncSel", CATDlgLstMultisel); G(_ancSel, 2, 3, 4, 2); Titles(_ancSel, { "Selected for the area", "Group", "Description" }); _ancSel->SetVisibleLineCount(14);
  CB(_ancFilter, GetEditModifyNotification, OnAreaCombo);

  // ---- 3. Ancillary Type: Common + Specific (p10-p13) ------------------------------------------------------
  CATDlgTabPage *pT = Page("PgType", "Ancillary Type");
  AreaCombo(pT, 0);
  Lab(pT, "LCs", "Common Specs (* = all, new specs included)", 1, 0);
  _commonSpecs = new CATDlgSelectorList(pT, "CommonSpecs", CATDlgLstMultisel); G(_commonSpecs, 2, 0); _commonSpecs->SetVisibleTextHeight(8);
  _commonGrid = new CATDlgMultiList(pT, "CommonGrid"); G(_commonGrid, 2, 1, 1, 3); Titles(_commonGrid, { "N/D", "Ancillary Type", "Description" });
  _commonGrid->SetColumnEditable(2 - 1, TRUE); _commonGrid->SetVisibleLineCount(12);                                   // [C] SetColumnEditable(int,int)
  CB(Btn(pT, "BCApply", "Apply Common", 3, 3), GetPushBActivateNotification, OnCommonApply);
  Lab(pT, "LSp", "Specific Rules: Spec", 4, 0); _specSpec = new CATDlgCombo(pT, "SpecSpec", CATDlgCmbDropDown); G(_specSpec, 4, 1);
  CB(_specSpec, GetComboSelectNotification, OnAreaCombo);
  Lab(pT, "LSy", "System Codes", 4, 2); _specSystems = Edt(pT, "SpecSys", 4, 3, 24);
  _specGrid = new CATDlgMultiList(pT, "SpecGrid"); G(_specGrid, 5, 0, 1, 4); Titles(_specGrid, { "N/D", "Ancillary Type", "Description" });
  _specGrid->SetColumnEditable(2 - 1, TRUE); _specGrid->SetVisibleLineCount(8);
  CB(Btn(pT, "BSApply", "Apply Specific", 6, 3), GetPushBActivateNotification, OnSpecificApply);

  // ---- 4. Profile Selection (p14) -------------------------------------------------------------------------
  CATDlgTabPage *pP = Page("PgProf", "Profile Selection");
  AreaCombo(pP, 0);
  Lab(pP, "LSpan", "Span profiles", 1, 0); Lab(pP, "LLeg", "Leg profiles", 1, 1);
  _spanProf = new CATDlgSelectorList(pP, "SpanProf", CATDlgLstMultisel); G(_spanProf, 2, 0); _spanProf->SetVisibleTextHeight(14);
  _legProf = new CATDlgSelectorList(pP, "LegProf", CATDlgLstMultisel); G(_legProf, 2, 1); _legProf->SetVisibleTextHeight(14);
  CB(Btn(pP, "BPApply", "Apply", 3, 1), GetPushBActivateNotification, OnProfileApply);

  // ---- 5. Support Type & Size (p15) -----------------------------------------------------------------------
  CATDlgTabPage *pZ = Page("PgSize", "Support Type & Size");
  AreaCombo(pZ, 0);
  Lab(pZ, "LMain", "Main Type", 1, 0); _tsMain = new CATDlgCombo(pZ, "TsMain", CATDlgCmbDropDown); G(_tsMain, 1, 1);
  for (auto k : kMains) { CATUnicodeString u(k); _tsMain->SetLine(u, -1, CATDlgDataAdd); }
  _tsTray = new CATDlgCheckButton(pZ, "TsTray"); { CATUnicodeString u("Cable tray table (key = max width)"); _tsTray->SetTitle(u); } G(_tsTray, 1, 2, 1, 2);
  Lab(pZ, "LMaxH", "Max. Height (key in, Practice)", 2, 0); _tsHeights = Edt(pZ, "TsHeights", 2, 1, 30);
  Lab(pZ, "LH", "Max. Height", 3, 0); _tsHeight = new CATDlgCombo(pZ, "TsHeight", CATDlgCmbDropDown); G(_tsHeight, 3, 1);
  Lab(pZ, "LPs", "Profile Spec", 3, 2); _tsProfSpec = Edt(pZ, "TsProfSpec", 3, 3);
  Lab(pZ, "LMat", "Material", 4, 2); _tsMaterial = Edt(pZ, "TsMat", 4, 3);
  CB(Btn(pZ, "BTsShow", "Show", 4, 0), GetPushBActivateNotification, OnTypeSizeShow);
  CB(_tsMain, GetComboSelectNotification, OnTypeSizeShow);
  CB(_tsHeight, GetComboSelectNotification, OnTypeSizeShow);
  _tsGrid = new CATDlgMultiList(pZ, "TsGrid"); G(_tsGrid, 5, 0, 1, 4); Titles(_tsGrid, { "Bore Size", "Subtype", "Span Profile", "Leg Profile", "Leg Pad" });
  for (int c = 2; c <= 5; ++c) _tsGrid->SetColumnEditable(c - 1, TRUE);
  _tsGrid->SetVisibleLineCount(16);
  CB(Btn(pZ, "BTsApply", "Apply", 6, 3), GetPushBActivateNotification, OnTypeSizeApply);

  // ---- 6. Sliding pad / cable tray (p7 "Sliding Pad Material", tray = assumption) --------------------------
  CATDlgTabPage *pD = Page("PgPad", "Sliding Pad & Tray");
  AreaCombo(pD, 0);
  Lab(pD, "LPad", "Sliding Pad  spec:pad, ...   (S11:SL2, L10:TL4)", 1, 0); _padEdit = Edt(pD, "PadEdit", 2, 0, 50);
  Lab(pD, "LTray", "Tray clamp  maxWidth:code, ...  (400:TRCL-A-MG, 900:TRCL-B-MG)", 3, 0); _trayEdit = Edt(pD, "TrayEdit", 4, 0, 50);
  CB(Btn(pD, "BPdApply", "Apply", 5, 0), GetPushBActivateNotification, OnPadTrayApply);

  // ---- 7. Export / Import / Excel / Practice (p6, p8) -----------------------------------------------------
  CATDlgTabPage *pX = Page("PgExp", "Export / Import");
  Lab(pX, "LFile", "File (.hsr / .xml / .html)", 0, 0); _exFile = Edt(pX, "ExFile", 0, 1, 50);
  Lab(pX, "LShip", "Target ship (호선)", 1, 0); _exShip = Edt(pX, "ExShip", 1, 1, 10);
  Lab(pX, "LRen", "Area rename OLD=NEW", 2, 0); _exRename = Edt(pX, "ExRen", 2, 1, 20);
  CB(Btn(pX, "BExp", "Export Data (selected area or all)", 3, 0), GetPushBActivateNotification, OnExport);
  Lab(pX, "LMode", "Import mode", 4, 0); _imMode = new CATDlgCombo(pX, "ImMode", CATDlgCmbDropDown); G(_imMode, 4, 1);
  for (auto t : { "Skip existing area", "Replace existing area", "Rename (<name>_IMP)" }) { CATUnicodeString u(t); _imMode->SetLine(u, -1, CATDlgDataAdd); }
  _imMode->SetSelect(0, 1);
  CB(Btn(pX, "BImp", "Import Data", 5, 0), GetPushBActivateNotification, OnImport);
  CB(Btn(pX, "BXls", "Excel export", 6, 0), GetPushBActivateNotification, OnExcel);
  CB(Btn(pX, "BPrac", "Practice document", 7, 0), GetPushBActivateNotification, OnPractice);
  CB(Btn(pX, "BVal", "Validate all rules", 8, 0), GetPushBActivateNotification, OnValidate);

  _msg = new CATDlgSelectorList(this, "Msg"); G(_msg, 1, 0); _msg->SetVisibleTextHeight(6); _msg->SetVisibleTextWidth(90);
  AddAnalyseNotificationCB(this, GetDiaAPPLYNotification(), (CATCommandMethod)&HWOSrlDlg::OnApply, NULL);
  AddAnalyseNotificationCB(this, GetDiaOKNotification(), (CATCommandMethod)&HWOSrlDlg::OnOK, NULL);
  AddAnalyseNotificationCB(this, GetDiaCLOSENotification(), (CATCommandMethod)&HWOSrlDlg::OnClose, NULL);
  AddAnalyseNotificationCB(this, GetWindCloseNotification(), (CATCommandMethod)&HWOSrlDlg::OnClose, NULL);

  FillAreaList(); FillAreaCombos();
  Log("Rule book " + _path + ": " + std::to_string(_book.areas.size()) + " areas, " + std::to_string(_book.catalogue.size()) + " ancillaries, " + std::to_string(_specs.size()) + " pipe specs");
}

// ---------------------------------------------------------------------------------------------------------------
std::string HWOSrlDlg::CurArea() const { return _areaCombos.empty() ? "" : ComboText(_areaCombos[0]); }
void HWOSrlDlg::Log(const std::string &s) { CATUnicodeString u = U(s); _msg->SetLine(u, -1, CATDlgDataAdd); }
void HWOSrlDlg::Log(const Msgs &m) { std::istringstream in(MsgsText(m)); std::string l; while (std::getline(in, l)) Log(l); }

void HWOSrlDlg::FillAreaList()
{
  _areaList->ClearLine();                                                                                      // [C]
  int r = 0;
  for (auto &a : _book.areas) {
    Cell(_areaList, 1, r, a.project); Cell(_areaList, 2, r, a.name); Cell(_areaList, 3, r, a.desc); Cell(_areaList, 4, r, a.kind);
    Cell(_areaList, 5, r, std::to_string(a.minBore) + "mm"); Cell(_areaList, 6, r, std::to_string(a.maxBore) + "mm"); ++r;
  }
}
void HWOSrlDlg::FillAreaCombos()
{
  std::string keep = CurArea();
  int sel = 0, i = 0;
  for (auto &a : _book.areas) { if (a.name == keep) sel = i; ++i; }
  for (auto *c : _areaCombos) { c->ClearLine(); for (auto &a : _book.areas) { CATUnicodeString u = U(a.name); c->SetLine(u, -1, CATDlgDataAdd); } if (!_book.areas.empty()) c->SetSelect(sel, 1); }
  FillAncillary(); FillCommon(); FillSpecific(); FillProfiles(); FillTypeSize(); FillPadTray();
}
void HWOSrlDlg::ReadAreaForm(Area &a)
{
  a.name = EdtText(_aName); a.desc = EdtText(_aDesc); a.kind = ComboText(_aKind);
  a.minBore = atoi(EdtText(_aMin).c_str()); a.maxBore = atoi(EdtText(_aMax).c_str()); a.project = _book.project;
}
void HWOSrlDlg::FillAncillary()
{
  const Area *a = FindArea(_book, CurArea());
  std::string f = EdtText(_ancFilter); if (f == "*") f.clear();
  _ancAll->ClearLine(); _ancSel->ClearLine();
  int r = 0;
  for (auto &c : _book.catalogue) {
    if (!f.empty() && c.code.find(f) == std::string::npos && c.group.find(f) == std::string::npos) continue;
    if (a && std::count(a->ancSel.begin(), a->ancSel.end(), c.code)) continue;      // "전체 목록 - Area 사용 목록"
    Cell(_ancAll, 1, r, c.code); Cell(_ancAll, 2, r, c.group); Cell(_ancAll, 3, r, c.desc); ++r;
  }
  if (!a) return;
  r = 0;
  for (auto &c : a->ancSel) { const Ancillary *x = FindAnc(_book, c); Cell(_ancSel, 1, r, c); Cell(_ancSel, 2, r, x ? x->group : "?"); Cell(_ancSel, 3, r, x ? x->desc : "NOT IN CATALOGUE"); ++r; }
}
void HWOSrlDlg::FillCommon()
{
  const Area *a = FindArea(_book, CurArea());
  _commonSpecs->ClearLine(); _commonGrid->ClearLine();
  { CATUnicodeString star("*"); _commonSpecs->SetLine(star, -1, CATDlgDataAdd); }
  for (auto &s : _specs) { CATUnicodeString u = U(s); _commonSpecs->SetLine(u, -1, CATDlgDataAdd); }
  if (!a) return;
  std::vector<int> sel; int i = 0;
  if (std::count(a->commonSpecs.begin(), a->commonSpecs.end(), "*")) sel.push_back(0);
  for (auto &s : _specs) { ++i; if (std::count(a->commonSpecs.begin(), a->commonSpecs.end(), s)) sel.push_back(i); }
  if (!sel.empty()) _commonSpecs->SetSelect(sel.data(), (int)sel.size(), 1);                                    // [C] SetSelect(int*,int,int)
  int r = 0;
  for (int nd : StandardBores(a->minBore, a->maxBore)) {
    auto it = a->commonType.find(nd); std::string c = it == a->commonType.end() ? "" : it->second; const Ancillary *x = FindAnc(_book, c);
    Cell(_commonGrid, 1, r, std::to_string(nd) + "mm"); Cell(_commonGrid, 2, r, c); Cell(_commonGrid, 3, r, x ? x->desc : ""); ++r;
  }
}
void HWOSrlDlg::FillSpecific()
{
  const Area *a = FindArea(_book, CurArea());
  std::string spec = ComboText(_specSpec);
  _specSpec->ClearLine(); int sel = 0, i = 0;
  for (auto &s : _specs) { CATUnicodeString u = U(s); _specSpec->SetLine(u, -1, CATDlgDataAdd); if (s == spec) sel = i; ++i; }
  if (!_specs.empty()) _specSpec->SetSelect(sel, 1);
  spec = _specs.empty() ? "" : _specs[sel];
  _specGrid->ClearLine(); SetEdt(_specSystems, "");
  if (!a) return;
  const SpecRule *sr = nullptr; for (auto &r : a->specific) if (r.spec == spec) sr = &r;
  if (sr) { std::string sy; for (auto &s : sr->systems) sy += (sy.empty() ? "" : ",") + s; SetEdt(_specSystems, sy); }
  int r = 0;
  for (int nd : StandardBores(a->minBore, a->maxBore)) {
    std::string c; if (sr) { auto it = sr->ndType.find(nd); if (it != sr->ndType.end()) c = it->second; }
    const Ancillary *x = FindAnc(_book, c);
    Cell(_specGrid, 1, r, std::to_string(nd) + "mm"); Cell(_specGrid, 2, r, c); Cell(_specGrid, 3, r, x ? x->desc : ""); ++r;
  }
}
void HWOSrlDlg::FillProfiles()
{
  const Area *a = FindArea(_book, CurArea());
  _spanProf->ClearLine(); _legProf->ClearLine();
  std::vector<int> s1, s2; int i = 0;
  for (auto &p : _book.profiles) {
    CATUnicodeString u = U(p.name); _spanProf->SetLine(u, -1, CATDlgDataAdd); _legProf->SetLine(u, -1, CATDlgDataAdd);
    if (a && std::count(a->spanProfiles.begin(), a->spanProfiles.end(), p.name)) s1.push_back(i);
    if (a && std::count(a->legProfiles.begin(), a->legProfiles.end(), p.name)) s2.push_back(i);
    ++i;
  }
  if (!s1.empty()) _spanProf->SetSelect(s1.data(), (int)s1.size(), 1);
  if (!s2.empty()) _legProf->SetSelect(s2.data(), (int)s2.size(), 1);
}
void HWOSrlDlg::FillTypeSize()
{
  const Area *a = FindArea(_book, CurArea());
  _tsGrid->ClearLine();
  if (!a) return;
  bool tray = _tsTray->GetState() == CATDlgCheck;                                                              // [C] GetState()
  std::string main = ComboText(_tsMain); if (main.empty()) { _tsMain->SetSelect(0, 1); main = "A"; }
  const auto &tab = tray ? a->trayTypeSize : a->typeSize;
  auto it = tab.find(main);
  std::string hs; if (it != tab.end()) for (auto &bk : it->second.buckets) { char b[32]; snprintf(b, sizeof b, "%g ", bk.maxH); hs += b; }
  if (EdtText(_tsHeights).empty() || it != tab.end()) SetEdt(_tsHeights, hs);
  std::string keepH = ComboText(_tsHeight);
  _tsHeight->ClearLine(); int sel = 0, i = 0;
  for (auto &w : Words(EdtText(_tsHeights))) { CATUnicodeString u = U(w); _tsHeight->SetLine(u, -1, CATDlgDataAdd); if (w == keepH) sel = i; ++i; }
  if (i) _tsHeight->SetSelect(sel, 1);
  double h = atof(ComboText(_tsHeight).c_str());
  const HeightBucket *bk = nullptr; if (it != tab.end()) for (auto &x : it->second.buckets) if (std::fabs(x.maxH - h) < 1e-6) bk = &x;
  SetEdt(_tsProfSpec, bk ? bk->profileSpec : ""); SetEdt(_tsMaterial, bk ? bk->material : "");
  std::vector<int> keys;
  if (tray) { for (auto &kv : a->trayAnc) keys.push_back(kv.first); if (bk) for (auto &r : bk->rows) if (!a->trayAnc.count(r.first)) keys.push_back(r.first); }
  else keys = StandardBores(a->minBore, a->maxBore);
  int r = 0;
  for (int k : keys) {
    TSRow row; if (bk) { auto f = bk->rows.find(k); if (f != bk->rows.end()) row = f->second; }
    Cell(_tsGrid, 1, r, std::to_string(k) + "mm"); Cell(_tsGrid, 2, r, row.subtype.empty() ? "Unset" : row.subtype);
    Cell(_tsGrid, 3, r, row.span.empty() ? "Unset" : row.span); Cell(_tsGrid, 4, r, row.leg.empty() ? "Unset" : row.leg); Cell(_tsGrid, 5, r, row.pad); ++r;
  }
}
void HWOSrlDlg::FillPadTray()
{
  const Area *a = FindArea(_book, CurArea());
  std::string p, t;
  if (a) { for (auto &kv : a->slidingPad) p += (p.empty() ? "" : ",") + kv.first + ":" + kv.second; for (auto &kv : a->trayAnc) t += (t.empty() ? "" : ",") + std::to_string(kv.first) + ":" + kv.second; }
  SetEdt(_padEdit, p); SetEdt(_trayEdit, t);
}

// ---------------------------------------------------------------------------------------------------------------
void HWOSrlDlg::OnAreaSelect(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::vector<int> s = Selected(_areaList); if (s.empty() || s[0] >= (int)_book.areas.size()) return;
  const Area &a = _book.areas[s[0]];
  SetEdt(_aName, a.name); SetEdt(_aDesc, a.desc); SetEdt(_aMin, std::to_string(a.minBore)); SetEdt(_aMax, std::to_string(a.maxBore));
  for (int i = 0; i < 5; ++i) if (a.kind == kKinds[i]) _aKind->SetSelect(i, 1);
  for (auto *c : _areaCombos) c->SetSelect(s[0], 1);
  FillAncillary(); FillCommon(); FillSpecific(); FillProfiles(); FillTypeSize(); FillPadTray();
}
void HWOSrlDlg::OnAreaCreate(CATCommand *, CATNotification *, CATCommandClientData) { Area a; ReadAreaForm(a); Msgs m; CreateArea(_book, a, m); Log(m); FillAreaList(); FillAreaCombos(); }
void HWOSrlDlg::OnAreaModify(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::vector<int> s = Selected(_areaList); if (s.empty()) { Log("select the area to modify in the list"); return; }
  Area a; ReadAreaForm(a); Msgs m; ModifyArea(_book, _book.areas[s[0]].name, a, m); Log(m); FillAreaList(); FillAreaCombos();
}
void HWOSrlDlg::OnAreaDelete(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::vector<int> s = Selected(_areaList); if (s.empty()) return;
  Msgs m; DeleteArea(_book, _book.areas[s[0]].name, m); Log(m); FillAreaList(); FillAreaCombos();
}
void HWOSrlDlg::OnAreaCombo(CATCommand *iCmd, CATNotification *, CATCommandClientData)
{
  // keep every "Support Area" combo on the same area
  for (auto *c : _areaCombos) if ((CATCommand *)c == iCmd) { int i = c->GetSelect(); for (auto *o : _areaCombos) if (o != c) o->SetSelect(i, 1); }
  FillAncillary(); FillCommon(); FillSpecific(); FillProfiles(); FillTypeSize(); FillPadTray();
}
void HWOSrlDlg::OnAncAdd(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::vector<std::string> codes; for (int r : Selected(_ancAll)) codes.push_back(GetCell(_ancAll, 1, r));
  Msgs m; int n = AddAncillaries(_book, CurArea(), codes, m); Log(m); Log("> " + std::to_string(n) + " ancillaries added"); FillAncillary();
}
void HWOSrlDlg::OnAncRemove(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::vector<std::string> codes; for (int r : Selected(_ancSel)) codes.push_back(GetCell(_ancSel, 1, r));
  Msgs m; int n = RemoveAncillaries(_book, CurArea(), codes, m); Log(m); Log("< " + std::to_string(n) + " ancillaries removed"); FillAncillary();
}
static std::map<int, std::string> GridNd(CATDlgMultiList *g)
{
  std::map<int, std::string> m; int n = g->GetLineCount();                                                     // [C]
  for (int r = 0; r < n; ++r) { std::string c = GetCell(g, 2, r); if (!c.empty()) m[atoi(GetCell(g, 1, r).c_str())] = c; }
  return m;
}
void HWOSrlDlg::OnCommonApply(CATCommand *, CATNotification *, CATCommandClientData)
{
  Msgs m; ApplyCommon(_book, CurArea(), SelectedLines(_commonSpecs), GridNd(_commonGrid), m); Log(m); FillCommon();
}
void HWOSrlDlg::OnSpecificApply(CATCommand *, CATNotification *, CATCommandClientData)
{
  SpecRule r; r.spec = ComboText(_specSpec); for (auto &w : Words(EdtText(_specSystems))) r.systems.insert(w); r.ndType = GridNd(_specGrid);
  Msgs m; ApplySpecific(_book, CurArea(), r, m); Log(m); FillSpecific();
}
void HWOSrlDlg::OnProfileApply(CATCommand *, CATNotification *, CATCommandClientData)
{
  Area *a = FindArea(_book, CurArea()); if (!a) return;
  a->spanProfiles = SelectedLines(_spanProf); a->legProfiles = SelectedLines(_legProf);
  Log("[" + a->name + "] Profile Selection applied: span " + std::to_string(a->spanProfiles.size()) + ", leg " + std::to_string(a->legProfiles.size()));
}
void HWOSrlDlg::OnTypeSizeShow(CATCommand *, CATNotification *, CATCommandClientData) { FillTypeSize(); }
void HWOSrlDlg::OnTypeSizeApply(CATCommand *, CATNotification *, CATCommandClientData)
{
  const Area *a = FindArea(_book, CurArea()); if (!a) return;
  bool tray = _tsTray->GetState() == CATDlgCheck;
  std::string main = ComboText(_tsMain);
  const auto &tab = tray ? a->trayTypeSize : a->typeSize;
  TypeSize ts; auto it = tab.find(main); if (it != tab.end()) ts = it->second; ts.mainType = main;
  // Max Height list from the key-in field: keep rows of heights that stay, add empty buckets for new ones
  std::vector<HeightBucket> nb;
  for (auto &w : Words(EdtText(_tsHeights))) {
    double h = atof(w.c_str()); HeightBucket b; b.maxH = h;
    for (auto &o : ts.buckets) if (std::fabs(o.maxH - h) < 1e-6) b = o;
    nb.push_back(b);
  }
  std::sort(nb.begin(), nb.end(), [](const HeightBucket &x, const HeightBucket &y) { return x.maxH < y.maxH; });
  double cur = atof(ComboText(_tsHeight).c_str());
  for (auto &b : nb) if (std::fabs(b.maxH - cur) < 1e-6) {
    b.profileSpec = EdtText(_tsProfSpec); b.material = EdtText(_tsMaterial); b.rows.clear();
    int n = _tsGrid->GetLineCount();
    for (int r = 0; r < n; ++r) { TSRow row; row.subtype = GetCell(_tsGrid, 2, r); row.span = GetCell(_tsGrid, 3, r); row.leg = GetCell(_tsGrid, 4, r); row.pad = GetCell(_tsGrid, 5, r);
      b.rows[atoi(GetCell(_tsGrid, 1, r).c_str())] = row; }
  }
  ts.buckets = nb;
  Msgs m; ApplyTypeSize(_book, a->name, ts, m, tray); Log(m); FillTypeSize();
}
void HWOSrlDlg::OnPadTrayApply(CATCommand *, CATNotification *, CATCommandClientData)
{
  Area *a = FindArea(_book, CurArea()); if (!a) return;
  a->slidingPad.clear(); for (auto &w : Words(EdtText(_padEdit), ",")) { size_t c = w.find(':'); if (c != std::string::npos) a->slidingPad[w.substr(0, c)] = w.substr(c + 1); }
  std::map<int, std::string> t; for (auto &w : Words(EdtText(_trayEdit), ",")) { size_t c = w.find(':'); if (c != std::string::npos) t[atoi(w.substr(0, c).c_str())] = w.substr(c + 1); }
  Msgs m;
  for (auto &kv : t) if (!std::count(a->ancSel.begin(), a->ancSel.end(), kv.second)) { Msg x; x.level = 2; x.area = a->name; x.text = "tray clamp " + kv.second + " is not in the Ancillary Selection — not applied"; m.push_back(x); }
  bool bad = false; for (auto &x : m) if (x.level == 2) bad = true;
  if (!bad) a->trayAnc = t;
  Log(m); Log("[" + a->name + "] sliding pad " + std::to_string(a->slidingPad.size()) + ", tray clamps " + std::to_string(a->trayAnc.size()));
}
void HWOSrlDlg::OnExport(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::string f = EdtText(_exFile); if (f.empty()) { Log("enter the export file path (.hsr)"); return; }
  std::vector<std::string> areas; std::vector<int> s = Selected(_areaList); for (int i : s) areas.push_back(_book.areas[i].name);
  std::map<std::string, std::string> ren; std::string r = EdtText(_exRename); size_t e = r.find('='); if (e != std::string::npos) ren[r.substr(0, e)] = r.substr(e + 1);
  RuleBook o = ExportAreas(_book, areas, EdtText(_exShip), ren); std::string err;
  Log(WriteBook(f, o, err) ? "exported " + std::to_string(o.areas.size()) + " area(s) with their catalogue rows to " + f : "EXPORT FAILED: " + err);
}
void HWOSrlDlg::OnImport(CATCommand *, CATNotification *, CATCommandClientData)
{
  RuleBook src; std::string err; if (!ReadBook(EdtText(_exFile), src, err)) { Log("IMPORT FAILED: " + err); return; }
  Msgs m; int n = ImportBook(_book, src, _imMode->GetSelect(), m); Log(m); Log(std::to_string(n) + " area(s) imported (Apply / OK to save)");
  FillAreaList(); FillAreaCombos();
}
void HWOSrlDlg::OnExcel(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::string f = EdtText(_exFile); if (f.empty()) { Log("enter the Excel file path (.xml opens in Excel)"); return; }
  std::vector<std::string> areas; for (int i : Selected(_areaList)) areas.push_back(_book.areas[i].name);
  std::ofstream o(f.c_str(), std::ios::binary); o << ExcelXml(_book, areas); Log(o ? "Excel written: " + f : "cannot write " + f);
}
void HWOSrlDlg::OnPractice(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::string f = EdtText(_exFile); if (f.empty()) { Log("enter the Practice file path (.html)"); return; }
  std::vector<std::string> areas; for (int i : Selected(_areaList)) areas.push_back(_book.areas[i].name);
  std::ofstream o(f.c_str(), std::ios::binary); o << PracticeHtml(_book, areas); Log(o ? "Practice written: " + f : "cannot write " + f);
}
void HWOSrlDlg::OnValidate(CATCommand *, CATNotification *, CATCommandClientData) { Msgs m; int e = Validate(_book, m); Log(m); Log(std::to_string(e) + " error(s)"); }
bool HWOSrlDlg::Save(std::string &oErr) { _book.pipeSpecs = _specs; return WriteBook(_path, _book, oErr); }
void HWOSrlDlg::OnApply(CATCommand *, CATNotification *, CATCommandClientData) { std::string e; Log(Save(e) ? "saved " + _path : "SAVE FAILED: " + e); }
void HWOSrlDlg::OnOK(CATCommand *c, CATNotification *n, CATCommandClientData d) { OnApply(c, n, d); OnClose(c, n, d); }
void HWOSrlDlg::OnClose(CATCommand *, CATNotification *, CATCommandClientData) { SetVisibility(CATDlgHide); RequestDelayedDestruction(); }
