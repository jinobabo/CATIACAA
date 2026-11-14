// HWOSutDlg.cpp (OUT-225 v01) — see header
#include "HWOSutDlg.h"
#include "CATDlgTabContainer.h"
#include "CATDlgTabPage.h"
#include "CATDlgSelectorList.h"
#include "CATDlgCombo.h"
#include "CATDlgEditor.h"
#include "CATDlgCheckButton.h"
#include "CATDlgPushButton.h"
#include "CATDlgLabel.h"
#include "CATUnicodeString.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace HWOSMD;
using namespace HWOSUT;
CATImplementClass(HWOSutDlg, Implementation, CATDlgDialog, CATNull);

static CATUnicodeString U(const std::string &s) { return CATUnicodeString(s.c_str()); }
static std::string S(const CATUnicodeString &u) { return std::string(u.ConvertToChar()); }
static void G(CATDialog *d, int r, int c, int rs = 1, int cs = 1) { d->SetGridConstraints(r, c, rs, cs, CATGRID_4SIDES); }   // [C]
static CATDlgEditor *E(CATDialog *f, const char *id, const char *lab, int r, int c, const std::string &v = "")
{
  CATDlgLabel *l = new CATDlgLabel(f, (std::string("L") + id).c_str()); CATUnicodeString t(lab); l->SetTitle(t); G(l, r, c);
  CATDlgEditor *e = new CATDlgEditor(f, id); e->SetVisibleTextWidth(10); G(e, r, c + 1); CATUnicodeString u = U(v); e->SetText(u, 0); return e;
}
static CATDlgCombo *Cmb(CATDialog *f, const char *id, const char *lab, int r, int c, std::initializer_list<const char *> items)
{
  CATDlgLabel *l = new CATDlgLabel(f, (std::string("L") + id).c_str()); CATUnicodeString t(lab); l->SetTitle(t); G(l, r, c);
  CATDlgCombo *b = new CATDlgCombo(f, id, CATDlgCmbDropDown); G(b, r, c + 1);
  for (auto i : items) { CATUnicodeString u(i); b->SetLine(u, -1, CATDlgDataAdd); } if (items.size()) b->SetSelect(0, 1); return b;
}
static std::string T(CATDlgEditor *e) { return S(e->GetText()); }
static double D(CATDlgEditor *e, double def = 0) { std::string t = T(e); return t.empty() ? def : atof(t.c_str()); }
static std::string CT(CATDlgCombo *c) { int i = c->GetSelect(); if (i < 0) return ""; CATUnicodeString u; c->GetLine(u, i); return S(u); }

HWOSutDlg::HWOSutDlg(CATDialog *p) : CATDlgDialog(p, "HWOSutDlg", CATDlgWndBtnOKApplyClose | CATDlgGridLayout), _ready(false) {}
HWOSutDlg::~HWOSutDlg() {}

void HWOSutDlg::Btn(CATDialog *f, const char *id, const char *txt, int r, int c, Op op)
{
  CATDlgPushButton *b = new CATDlgPushButton(f, id); CATUnicodeString t(txt); b->SetTitle(t); G(b, r, c);
  _ops[b] = op;
  AddAnalyseNotificationCB(b, b->GetPushBActivateNotification(), (CATCommandMethod)&HWOSutDlg::OnButton, NULL);
}
void HWOSutDlg::OnButton(CATCommand *iCmd, CATNotification *, CATCommandClientData)
{
  auto it = _ops.find(iCmd); if (it == _ops.end()) return;
  if (!_ready) { Log("not initialised (rule book / SDD root) — see the first messages"); return; }
  (this->*(it->second))();
}

void HWOSutDlg::Build()
{
  CATUnicodeString title("Support Modeling System - Modify / Utilities"); SetTitle(title);
  HWOSmdLog log; _ready = SUCCEEDED(HWOSmdCatia::Init(_ctx, log));
  CATDlgLabel *ls = new CATDlgLabel(this, "LSup"); { CATUnicodeString t("Support"); ls->SetTitle(t); } G(ls, 0, 0);
  _sup = new CATDlgCombo(this, "Sup", CATDlgCmbDropDown); G(_sup, 0, 1);
  AddAnalyseNotificationCB(_sup, _sup->GetComboSelectNotification(), (CATCommandMethod)&HWOSutDlg::OnSupport, NULL);
  Btn(this, "BPick", "Get selected support", 0, 2, &HWOSutDlg::DoPick);
  CATDlgTabContainer *tabs = new CATDlgTabContainer(this, "Tabs"); G(tabs, 1, 0, 1, 3);
  auto Page = [&](const char *id, const char *t) { CATDlgTabPage *p = new CATDlgTabPage(tabs, id, CATDlgGridLayout); CATUnicodeString u(t); p->SetTitle(u); return p; };
  // ---- Modify: Support (p2-p5) ----
  CATDlgTabPage *pS = Page("PgSup", "Modify - Support");
  _dist = E(pS, "Dist", "Offset / distance (mm)", 0, 0, "500"); _count = E(pS, "Count", "Number", 0, 2, "1");
  Btn(pS, "BMove", "Move", 1, 0, &HWOSutDlg::DoMove); Btn(pS, "BCopy", "Multiple Copy", 1, 1, &HWOSutDlg::DoCopy);
  Btn(pS, "BFlipE", "Flip (Edge)", 2, 0, &HWOSutDlg::DoFlipE); Btn(pS, "BFlipC", "Flip (Center)", 2, 1, &HWOSutDlg::DoFlipC);
  _pvol = Cmb(pS, "Pvol", "Pvol", 3, 0, { "same as pipe", "normal to pipe" }); Btn(pS, "BPvol", "Set Pvol", 3, 2, &HWOSutDlg::DoPvol);
  _color = E(pS, "Color", "Color", 4, 0, "Yellow"); Btn(pS, "BColor", "Set colour", 4, 2, &HWOSutDlg::DoColor);
  Btn(pS, "BDel", "Support Delete", 5, 0, &HWOSutDlg::DoDelete);
  // ---- Modify: Profile (p6-p26) ----
  CATDlgTabPage *pP = Page("PgProf", "Modify - Profile");
  _member = E(pP, "Mem", "Member (SPAN / LEG1 / ALL)", 0, 0, "SPAN"); _section = E(pP, "Sec", "Size", 0, 2, "/SEA75X6.SS400");
  Btn(pP, "BSize", "Modify Profile (size)", 0, 4, &HWOSutDlg::DoSize);
  _dS = E(pP, "DS", "Start +/-", 1, 0, "0"); _dE = E(pP, "DE", "End +/-", 1, 2, "0"); Btn(pP, "BExt", "Length / 연장", 1, 4, &HWOSutDlg::DoExtend);
  _pos = E(pP, "Pos", "Position s (from start)", 2, 0, "100"); _dia = E(pP, "Dia", "Hole Ø", 2, 2, "18");
  Btn(pP, "BHole", "Fitting HOLE", 2, 4, &HWOSutDlg::DoHole); Btn(pP, "BDelHole", "HOLE delete", 2, 5, &HWOSutDlg::DoDelHole);
  _lug = E(pP, "Lug", "LUG type (A-1..B-2)", 3, 0, "A-1"); Btn(pP, "BLug", "Fitting LUG", 3, 2, &HWOSutDlg::DoLug); Btn(pP, "BSplit", "Split at s", 3, 4, &HWOSutDlg::DoSplit);
  _memberB = E(pP, "MemB", "Second member", 4, 0, "SPANB"); Btn(pP, "BMerge", "Merge", 4, 2, &HWOSutDlg::DoMerge); Btn(pP, "BMirror", "Mirror Copy", 4, 4, &HWOSutDlg::DoMirror);
  _mS = new CATDlgCheckButton(pP, "MS"); { CATUnicodeString t("Miter start"); _mS->SetTitle(t); } G(_mS, 5, 0);
  _mE = new CATDlgCheckButton(pP, "ME"); { CATUnicodeString t("Miter end"); _mE->SetTitle(t); } G(_mE, 5, 1);
  Btn(pP, "BMiter", "Miter / EndCut", 5, 2, &HWOSutDlg::DoMiter); Btn(pP, "BSnip", "Snip (start / end = Start/End fields)", 5, 4, &HWOSutDlg::DoSnip);
  _padSpec = E(pP, "PadSpec", "Pad spec", 6, 0, "/PSM-PAD-01/TRIANGLE-60x60x8"); Btn(pP, "BPad", "Pad at member end", 6, 2, &HWOSutDlg::DoPad);
  _thk = E(pP, "Thk", "Stiffener t (0 = auto)", 7, 0, "0"); Btn(pP, "BStiff", "Stiffener (H-BEAM)", 7, 2, &HWOSutDlg::DoStiff);
  _len = E(pP, "Len", "No-Paint length", 8, 0, "200"); Btn(pP, "BNoP", "No-Paint FITT", 8, 2, &HWOSutDlg::DoNoPaint); Btn(pP, "BDelNoP", "No-Paint delete", 8, 4, &HWOSutDlg::DoDelNoPaint);
  // ---- Ancillary Manager (p27) ----
  CATDlgTabPage *pA = Page("PgAnc", "Ancillary");
  _run = Cmb(pA, "Run", "Pipe / tray", 0, 0, {}); _code = E(pA, "Code", "User Selection code", 0, 2, "UBLTA1-MG");
  Btn(pA, "BRule", "Design Rule 연결", 1, 0, &HWOSutDlg::DoAncRule); Btn(pA, "BUser", "User Selection", 1, 1, &HWOSutDlg::DoAncUser);
  Btn(pA, "BIns", "Insert Ancillary (selected pipe)", 1, 2, &HWOSutDlg::DoAncInsert); Btn(pA, "BDel1", "Ancillary 1개 삭제", 2, 0, &HWOSutDlg::DoAncDelOne);
  Btn(pA, "BDelA", "STRU 단위 모두 삭제", 2, 1, &HWOSutDlg::DoAncDelAll); Btn(pA, "BZig", "zigzag", 2, 2, &HWOSutDlg::DoZigzag);
  Btn(pA, "BUpdAll", "일괄 Update Relate For PSM", 3, 0, &HWOSutDlg::DoRelateAll); Btn(pA, "BUpdOne", "One by One Update Relate", 3, 1, &HWOSutDlg::DoRelateOne);
  // ---- Utilities (p28-p41) ----
  CATDlgTabPage *pU = Page("PgUtil", "Utilities");
  Btn(pU, "BRel", "Relate Pipe 불러오기", 0, 0, &HWOSutDlg::DoRelatePipes); Btn(pU, "BNc", "SCTN NC export", 0, 1, &HWOSutDlg::DoNc);
  _zone = E(pU, "SZone", "Zone", 1, 0, _ctx.settings.zone); _codeG = E(pU, "SCode", "Group Code", 1, 2, _ctx.settings.code); _start = E(pU, "SStart", "Start No.", 2, 0, "1");
  _sortDir = Cmb(pU, "SDir", "Sort", 2, 2, { "X ascending", "X descending" }); Btn(pU, "BSort", "Support No. 정렬", 2, 4, &HWOSutDlg::DoSort);
  _pZone = E(pU, "PZone", "ZONE", 3, 0); _pPaint = E(pU, "PPaint", "Paint", 3, 2); _pStage = E(pU, "PStage", "Stage", 3, 4);
  _pFab = E(pU, "PFab", "제작도", 4, 0); _pInst = E(pU, "PInst", "설치도", 4, 2); _pUnit = E(pU, "PUnit", "Unit No.", 4, 4);
  _pBlock = E(pU, "PBlock", "PE Block", 5, 0); _pPost = E(pU, "PPost", "후처리 PT/PS/GP", 5, 2); Btn(pU, "BProd", "생산정보 등록", 5, 4, &HWOSutDlg::DoProd);
  _dept = E(pU, "Dept", "부서·분야 Code", 6, 0, "P31"); _rev = E(pU, "Rev", "Rev", 6, 2, "R0");
  _bomMode = Cmb(pU, "BMode", "Mode", 7, 0, { "Create", "OverWrite", "Replace", "Cancel" }); Btn(pU, "BBom", "BOM 전송 (CSV)", 7, 2, &HWOSutDlg::DoBom);
  _chPh = E(pU, "ChPh", "현상 Code", 8, 0, "CA01"); _chCa = E(pU, "ChCa", "원인 Code", 8, 2, "DA01"); _chDoc = E(pU, "ChDoc", "근거 문서", 9, 0);
  Btn(pU, "BChg", "설계변경 등록", 9, 2, &HWOSutDlg::DoChange);

  _msg = new CATDlgSelectorList(this, "Msg"); G(_msg, 2, 0, 1, 3); _msg->SetVisibleTextHeight(7); _msg->SetVisibleTextWidth(100);
  AddAnalyseNotificationCB(this, GetDiaOKNotification(), (CATCommandMethod)&HWOSutDlg::OnClose, NULL);
  AddAnalyseNotificationCB(this, GetDiaCLOSENotification(), (CATCommandMethod)&HWOSutDlg::OnClose, NULL);
  AddAnalyseNotificationCB(this, GetWindCloseNotification(), (CATCommandMethod)&HWOSutDlg::OnClose, NULL);
  std::istringstream in(log.text); std::string l; while (std::getline(in, l)) Log(l);
  if (_ready) { Reload(); DoPick(); }
}

void HWOSutDlg::Log(const std::string &s) { CATUnicodeString u = U(s); _msg->SetLine(u, -1, CATDlgDataAdd); }
void HWOSutDlg::Reload()
{
  HWOSmdLog log; std::string keep = CT(_sup);
  HWOSmdCatia::LoadSupports(_ctx, _sups, log); HWOSmdCatia::ReadRuns(_ctx, _runs, log);
  _sup->ClearLine(); int sel = 0, i = 0;
  for (auto &s : _sups) { CATUnicodeString u = U(s.name); _sup->SetLine(u, -1, CATDlgDataAdd); if (s.name == keep) sel = i; ++i; }
  if (i) _sup->SetSelect(sel, 1);
  OnSupport(NULL, NULL, NULL);
}
void HWOSutDlg::OnSupport(CATCommand *, CATNotification *, CATCommandClientData)
{
  _run->ClearLine(); Support *s = Cur(); if (!s) return;
  for (auto &r : s->rel) { CATUnicodeString u = U(r.runId); _run->SetLine(u, -1, CATDlgDataAdd); }
  if (!s->rel.empty()) _run->SetSelect(0, 1);
}
HWOSMD::Support *HWOSutDlg::Cur() { std::string n = CT(_sup); for (auto &s : _sups) if (s.name == n) return &s; return nullptr; }
HWOSUT::Ctx HWOSutDlg::Ctx() { HWOSUT::Ctx c; c.book = &_ctx.book; c.runs = &_runs; c.st = _ctx.settings; for (auto &s : _sups) c.names.push_back(s.name); return c; }
void HWOSutDlg::Commit(const Out &o)
{
  for (auto &m : o.msgs) Log(m);
  if (!o.ok) { Log("not applied"); return; }
  HWOSmdLog log; int n = 0;
  for (auto &r : o.removed) HWOSmdCatia::Remove(_ctx, r, log);
  for (auto &s : o.sups) if (SUCCEEDED(HWOSmdCatia::Apply(_ctx, s, log))) ++n;
  if (n || !o.removed.empty()) HWOSmdCatia::UpdateAll(_ctx);
  std::istringstream in(log.text); std::string l; while (std::getline(in, l)) Log(l);
  Reload();
}
#define CUR Support *s = Cur(); if (!s) { Log("choose a support first"); return; }
void HWOSutDlg::DoPick()
{
  std::vector<std::string> n; HWOSmdCatia::SelectedSupportNames(n);
  if (n.empty()) { Log("pick a support member in the 3D, then 'Get selected support'"); return; }
  for (int i = 0; i < (int)_sups.size(); ++i) if (_sups[i].name == n[0]) { _sup->SetSelect(i, 1); OnSupport(NULL, NULL, NULL); Log("support " + n[0]); return; }
  Log(n[0] + " is not an HWO support of this root");
}
void HWOSutDlg::DoMove() { CUR Commit(Move(Ctx(), *s, D(_dist))); }
void HWOSutDlg::DoCopy() { CUR Commit(Copy(Ctx(), *s, (int)D(_count, 1), D(_dist))); }
void HWOSutDlg::DoFlipE() { CUR Commit(Flip(Ctx(), *s, true)); }
void HWOSutDlg::DoFlipC() { CUR Commit(Flip(Ctx(), *s, false)); }
void HWOSutDlg::DoPvol() { CUR Commit(SetPvol(*s, _pvol->GetSelect())); }
void HWOSutDlg::DoColor() { CUR Commit(SetColor(*s, T(_color))); Log("colour stored on the support; graphic properties of the members: v02 [E]"); }
void HWOSutDlg::DoDelete() { CUR Out o; o.ok = true; o.removed.push_back(s->name); o.msgs.push_back(s->name + ": deleted (members, reference points, data)"); Commit(o); }
void HWOSutDlg::DoSize() { CUR Commit(ProfileSize(*s, T(_member), T(_section))); }
void HWOSutDlg::DoExtend() { CUR Commit(ExtendProfile(*s, T(_member), D(_dS), D(_dE))); }
void HWOSutDlg::DoHole() { CUR Commit(AddHole(*s, T(_member), D(_pos), D(_dia))); }
void HWOSutDlg::DoDelHole() { CUR Commit(DeleteHole(*s, T(_member), D(_pos))); }
void HWOSutDlg::DoLug() { CUR Commit(AddLug(*s, T(_member), D(_pos), T(_lug))); }
void HWOSutDlg::DoSplit() { CUR Commit(SplitProfile(*s, T(_member), D(_pos))); }
void HWOSutDlg::DoMerge() { CUR Commit(MergeProfiles(*s, T(_member), T(_memberB))); }
void HWOSutDlg::DoMirror() { CUR Commit(MirrorCopyProfile(*s, T(_member), T(_member) + "M")); }
void HWOSutDlg::DoMiter() { CUR Commit(AddEdit(*s, "MITER|" + T(_member) + "|" + (_mS->GetState() == CATDlgCheck ? "1" : "0") + "|" + (_mE->GetState() == CATDlgCheck ? "1" : "0"))); }
void HWOSutDlg::DoSnip() { CUR Commit(AddEdit(*s, "SNIP|" + T(_member) + "|" + T(_dS) + "|" + T(_dE))); }
void HWOSutDlg::DoPad() { CUR Commit(AddEdit(*s, "PAD|" + T(_member) + "|1|" + T(_padSpec))); }
void HWOSutDlg::DoStiff() { CUR Commit(Stiffeners(*s, D(_thk))); }
void HWOSutDlg::DoNoPaint() { CUR Commit(NoPaint(*s, T(_member), D(_pos), D(_len, 200), D(_dia, 100))); }
void HWOSutDlg::DoDelNoPaint() { CUR Commit(DeleteNoPaint(*s, T(_member))); }
void HWOSutDlg::DoAncRule() { CUR Commit(AncByRule(Ctx(), *s)); }
void HWOSutDlg::DoAncUser() { CUR Commit(AncUser(Ctx(), *s, CT(_run), T(_code))); }
void HWOSutDlg::DoAncInsert()
{
  CUR std::vector<std::string> ids; std::vector<V3> nearPts; HWOSmdCatia::SelectedRunIds(ids, nearPts);
  if (ids.empty()) { Log("select the pipe / tray to add"); return; }
  Commit(AncInsert(Ctx(), *s, ids[0]));
}
void HWOSutDlg::DoAncDelOne() { CUR Commit(AncDeleteOne(Ctx(), *s, CT(_run))); }
void HWOSutDlg::DoAncDelAll() { CUR Commit(AncDeleteAll(*s)); }
void HWOSutDlg::DoZigzag() { CUR Commit(AncZigzag(Ctx(), *s)); }
void HWOSutDlg::DoRelateAll() { Commit(UpdateRelate(Ctx(), _sups, {})); }
void HWOSutDlg::DoRelateOne() { CUR Commit(UpdateRelate(Ctx(), _sups, { s->name })); }
void HWOSutDlg::DoRelatePipes() { CUR for (auto &r : RelatePipes(*s)) Log(s->name + " ← " + r); }
void HWOSutDlg::DoSort()
{
  std::vector<Support> all = _sups;
  auto ren = SortNumbers(all, T(_zone), T(_codeG), (int)D(_start, 1), _sortDir->GetSelect() == 0);
  Out o; o.ok = true;
  for (auto &p : ren) { if (p.first == p.second) continue; o.removed.push_back(p.first); for (auto &s : all) if (s.name == p.second) o.sups.push_back(s); o.msgs.push_back(p.first + " → " + p.second); }
  Commit(o);
}
void HWOSutDlg::DoProd()
{
  CUR std::map<std::string, std::string> m;
  auto P = [&](const char *k, CATDlgEditor *e) { std::string v = T(e); if (!v.empty()) m[k] = v; };
  P("ZONE", _pZone); P("PAINT", _pPaint); P("STAGE", _pStage); P("DWG_FAB", _pFab); P("DWG_INST", _pInst); P("UNIT", _pUnit); P("PE_BLOCK", _pBlock); P("POST", _pPost);
  Commit(ProductionInfo(*s, m));
}
void HWOSutDlg::DoBom()
{
  std::string p = HWOSmdCatia::WorkDir() + "/HWO_SUPP_BOM_" + T(_rev) + ".csv";
  std::ofstream f(p.c_str()); f << BomCsv(_sups, T(_dept), T(_rev), CT(_bomMode));
  Log(f ? "BOM written: " + p + " (SAP interface takes this file — I/F program by HWO IT) [A]" : "cannot write " + p);
}
void HWOSutDlg::DoChange() { CUR Commit(DesignChange(*s, T(_chPh), T(_chCa), T(_chDoc))); }
void HWOSutDlg::DoNc() { std::string p = HWOSmdCatia::WorkDir() + "/HWO_SUPP_NC.csv"; std::ofstream f(p.c_str()); f << NcCsv(_sups); Log(f ? "NC information written: " + p : "cannot write " + p); }
void HWOSutDlg::OnClose(CATCommand *, CATNotification *, CATCommandClientData) { SetVisibility(CATDlgHide); RequestDelayedDestruction(); }
