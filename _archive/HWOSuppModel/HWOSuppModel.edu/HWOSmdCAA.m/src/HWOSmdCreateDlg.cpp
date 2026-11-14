// HWOSmdCreateDlg.cpp (OUT-224 v01) — see header
#include "HWOSmdCreateDlg.h"
#include "CATDlgTabContainer.h"
#include "CATDlgTabPage.h"
#include "CATDlgSelectorList.h"
#include "CATDlgCombo.h"
#include "CATDlgEditor.h"
#include "CATDlgCheckButton.h"
#include "CATDlgPushButton.h"
#include "CATDlgLabel.h"
#include "CATUnicodeString.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

using namespace HWOSMD;
CATImplementClass(HWOSmdCreateDlg, Implementation, CATDlgDialog, CATNull);

static CATUnicodeString U(const std::string &s) { return CATUnicodeString(s.c_str()); }
static std::string S(const CATUnicodeString &u) { return std::string(u.ConvertToChar()); }
static void G(CATDialog *d, int r, int c, int rs = 1, int cs = 1) { d->SetGridConstraints(r, c, rs, cs, CATGRID_4SIDES); }   // [C]
static CATDlgEditor *E(CATDialog *f, const char *id, const char *lab, int r, int c, const std::string &v = "")
{
  CATDlgLabel *l = new CATDlgLabel(f, (std::string("L") + id).c_str()); CATUnicodeString t(lab); l->SetTitle(t); G(l, r, c);
  CATDlgEditor *e = new CATDlgEditor(f, id); e->SetVisibleTextWidth(10); G(e, r, c + 1); CATUnicodeString u = U(v); e->SetText(u, 0); return e;   // [C] SetText
}
static CATDlgCheckButton *C(CATDialog *f, const char *id, const char *lab, int r, int c, bool on)
{
  CATDlgCheckButton *b = new CATDlgCheckButton(f, id); CATUnicodeString t(lab); b->SetTitle(t); G(b, r, c); b->SetState(on ? CATDlgCheck : CATDlgUncheck, 0); return b;   // [C]
}
static std::string T(CATDlgEditor *e) { return S(e->GetText()); }
static double D(CATDlgEditor *e, double def) { std::string t = T(e); return t.empty() ? def : atof(t.c_str()); }
static bool On(CATDlgCheckButton *b) { return b->GetState() == CATDlgCheck; }
static std::string Num(double v) { char b[32]; snprintf(b, sizeof b, "%g", v); return b; }
static const char *kMain[] = { "A  portal (deck)", "B  U-frame (ceiling)", "D  cantilever (deck)", "E  cantilever (ceiling)", "G  T-post (deck)", "H  post + base pad (deck)",
                               "J  wall bracket", "K  cantilever + brace (deck)", "L  single hanger (ceiling)", "M  U-frame + header (ceiling)", "N  sleeper on deck", "O  ancillary only" };

HWOSmdCreateDlg::HWOSmdCreateDlg(CATDialog *iParent) : CATDlgDialog(iParent, "HWOSmdCreateDlg", CATDlgWndBtnOKApplyClose | CATDlgGridLayout), _ready(false) {}
HWOSmdCreateDlg::~HWOSmdCreateDlg() {}

#define CB(w, ntf, fn) AddAnalyseNotificationCB(w, w->ntf(), (CATCommandMethod)&HWOSmdCreateDlg::fn, NULL)

void HWOSmdCreateDlg::Build()
{
  CATUnicodeString title("Support Modeling System"); SetTitle(title);
  HWOSmdLog log; _ready = SUCCEEDED(HWOSmdCatia::Init(_ctx, log));
  const Settings &st = _ctx.settings;
  CATDlgTabContainer *tabs = new CATDlgTabContainer(this, "Tabs"); G(tabs, 0, 0);
  CATDlgTabPage *pc = new CATDlgTabPage(tabs, "PgCreate", CATDlgGridLayout); { CATUnicodeString t("Create"); pc->SetTitle(t); }
  CATDlgTabPage *ps = new CATDlgTabPage(tabs, "PgSet", CATDlgGridLayout); { CATUnicodeString t("Settings"); ps->SetTitle(t); }
  // ---- Create ----
  CATDlgPushButton *bSel = new CATDlgPushButton(pc, "BSel"); { CATUnicodeString t("Get selection (Cp1, Cp2 ...)"); bSel->SetTitle(t); } G(bSel, 0, 0, 1, 2);
  CB(bSel, GetPushBActivateNotification, OnGetSel);
  _runList = new CATDlgSelectorList(pc, "Runs"); G(_runList, 1, 0, 1, 4); _runList->SetVisibleTextHeight(4); _runList->SetVisibleTextWidth(50);
  CATDlgLabel *lm = new CATDlgLabel(pc, "LMain"); { CATUnicodeString t("Main Frames"); lm->SetTitle(t); } G(lm, 2, 0);
  _main = new CATDlgCombo(pc, "Main", CATDlgCmbDropDown); G(_main, 2, 1, 1, 3);
  for (auto m : kMain) { CATUnicodeString u(m); _main->SetLine(u, -1, CATDlgDataAdd); } _main->SetSelect(0, 1);
  _foot = E(pc, "Foot", "Deck / ceiling Z (wall: w)", 3, 0, "0"); _posX = E(pc, "PosX", "Support position X (FR)", 3, 2);
  _oDim = C(pc, "ODim", "Support Dimension", 4, 0, true); _oAnc = C(pc, "OAnc", "Ancillary Information", 4, 1, true);
  _oPad = C(pc, "OPad", "Profile Pad", 4, 2, false); _oWeld = C(pc, "OWeld", "Weld Mark", 5, 0, false);
  _oOrtho = C(pc, "OOrtho", "Orthogonal to Pipe", 5, 1, true); _oVol = C(pc, "OVol", "Creation by Volume", 5, 2, false);
  _offFR = E(pc, "OffFR", "Offset FR", 6, 0, "0"); _offLH = E(pc, "OffLH", "LH", 6, 2, "0"); _offLV = E(pc, "OffLV", "LV", 7, 0, "0");
  _wS = E(pc, "WS", "Width-Start", 7, 2); _wE = E(pc, "WE", "Width-End", 8, 0); _adjH = E(pc, "AdjH", "Adjust Support Height", 8, 2, "0");
  _subtype = E(pc, "Sub", "Subtype (empty = rule)", 9, 0); _flip = C(pc, "Flip", "Flip angle flange", 9, 2, false);
  _master = E(pc, "Master", "Special Support: Master", 10, 0);
  CATDlgPushButton *bInc = new CATDlgPushButton(pc, "BInc"); { CATUnicodeString t("Include Support (selected)"); bInc->SetTitle(t); } G(bInc, 10, 2, 1, 2);
  CB(bInc, GetPushBActivateNotification, OnInclude);
  CATDlgPushButton *bPrev = new CATDlgPushButton(pc, "BPrev"); { CATUnicodeString t("Preview (rule check)"); bPrev->SetTitle(t); } G(bPrev, 11, 0, 1, 2);
  CB(bPrev, GetPushBActivateNotification, OnPreview);
  // ---- Settings (p14) ----
  _zone = E(ps, "Zone", "Support ZONE", 0, 0, st.zone); _code = E(ps, "Code", "Support Code", 0, 2, st.code); _index = E(ps, "Index", "Index", 1, 0, std::to_string(st.index));
  _append = C(ps, "Append", "Append (else Infill)", 1, 2, st.append);
  CATDlgLabel *la = new CATDlgLabel(ps, "LArea"); { CATUnicodeString t("Support Area"); la->SetTitle(t); } G(la, 2, 0);
  _area = new CATDlgCombo(ps, "Area", CATDlgCmbDropDown); G(_area, 2, 1, 1, 3);
  int sel = 0, i = 0; for (auto &a : _ctx.book.areas) { CATUnicodeString u = U(a.name + "  " + a.desc); _area->SetLine(u, -1, CATDlgDataAdd); if (a.name == st.area) sel = i; ++i; }
  if (i) _area->SetSelect(sel, 1);
  _tol = E(ps, "Tol", "Tolerance", 3, 0, Num(st.tolerance)); _clear = E(ps, "Clear", "Pipe clear (Width default)", 3, 2, Num(st.pipeClear));
  _gapH = E(ps, "GapH", "FLG Gap(H)", 4, 0, Num(st.flgGapH)); _gapV = E(ps, "GapV", "FLG Gap(V)", 4, 2, Num(st.flgGapV));
  _snipOff = E(ps, "SnOff", "Min Snip Offset", 5, 0, Num(st.minSnipOffset)); _snipSize = E(ps, "SnSize", "Min Snip Size", 5, 2, Num(st.minSnipSize));
  _brAng = E(ps, "BrAng", "Bracing Angle", 6, 0, Num(st.bracingAngle)); _brOff = E(ps, "BrOff", "Bracing Offset (A)", 6, 2, Num(st.bracingOffset));
  _brProp = C(ps, "BrProp", "A as proportion of L (else distance)", 7, 0, st.bracingProportion);
  CATDlgPushButton *bSave = new CATDlgPushButton(ps, "BSave"); { CATUnicodeString t("Save setting (.hss)"); bSave->SetTitle(t); } G(bSave, 8, 0);
  CB(bSave, GetPushBActivateNotification, OnSaveSetting);

  _msg = new CATDlgSelectorList(this, "Msg"); G(_msg, 1, 0); _msg->SetVisibleTextHeight(7); _msg->SetVisibleTextWidth(90);
  AddAnalyseNotificationCB(this, GetDiaAPPLYNotification(), (CATCommandMethod)&HWOSmdCreateDlg::OnApply, NULL);
  AddAnalyseNotificationCB(this, GetDiaOKNotification(), (CATCommandMethod)&HWOSmdCreateDlg::OnOK, NULL);
  AddAnalyseNotificationCB(this, GetDiaCLOSENotification(), (CATCommandMethod)&HWOSmdCreateDlg::OnClose, NULL);
  AddAnalyseNotificationCB(this, GetWindCloseNotification(), (CATCommandMethod)&HWOSmdCreateDlg::OnClose, NULL);
  std::istringstream in(log.text); std::string l; while (std::getline(in, l)) Log(l);
  OnGetSel(NULL, NULL, NULL);
}

void HWOSmdCreateDlg::Log(const std::string &s) { CATUnicodeString u = U(s); _msg->SetLine(u, -1, CATDlgDataAdd); }
void HWOSmdCreateDlg::OnGetSel(CATCommand *, CATNotification *, CATCommandClientData)
{
  std::vector<V3> nearPts; HWOSmdCatia::SelectedRunIds(_runIds, nearPts);
  _runList->ClearLine();
  for (size_t i = 0; i < _runIds.size(); ++i) { CATUnicodeString u = U("Cp" + std::to_string(i + 1) + "  " + _runIds[i]); _runList->SetLine(u, -1, CATDlgDataAdd); }
  if (_runIds.empty()) Log("select pipes / trays (Ctrl+click Cp1, Cp2 ...) then press Get selection");
}
void HWOSmdCreateDlg::OnInclude(CATCommand *, CATNotification *, CATCommandClientData)
{
  // p25: Master + Include Support — the selected supports are listed in the master's data; their members stay
  std::string m = T(_master); if (m.empty()) { Log("enter the Master support name first"); return; }
  std::vector<std::string> names; HWOSmdCatia::SelectedSupportNames(names);
  std::vector<Support> sups; HWOSmdLog log; HWOSmdCatia::LoadSupports(_ctx, sups, log);
  Support *ms = nullptr; for (auto &s : sups) if (s.name == m) ms = &s;
  if (!ms) { Log("master " + m + " not found"); return; }
  int n = 0;
  for (auto &nm : names) if (nm != m && std::find(ms->include.begin(), ms->include.end(), nm) == ms->include.end()) {
    ms->include.push_back(nm); ++n;
    for (auto &s : sups) if (s.name == nm) { s.master = m; HWOSmdCatia::Apply(_ctx, s, log); }
  }
  HWOSmdCatia::Apply(_ctx, *ms, log);
  Log(std::to_string(n) + " supports included in master " + m);
}
void HWOSmdCreateDlg::ReadSettings()
{
  Settings &st = _ctx.settings;
  st.zone = T(_zone); st.code = T(_code); st.index = (int)D(_index, 1); st.append = On(_append); st.infill = !st.append;
  int a = _area->GetSelect(); if (a >= 0 && a < (int)_ctx.book.areas.size()) st.area = _ctx.book.areas[a].name;
  st.tolerance = D(_tol, 6); st.pipeClear = D(_clear, 50); st.flgGapH = D(_gapH, 10); st.flgGapV = D(_gapV, 75);
  st.minSnipOffset = D(_snipOff, 25); st.minSnipSize = D(_snipSize, 10); st.bracingAngle = D(_brAng, 30); st.bracingOffset = D(_brOff, 0.3); st.bracingProportion = On(_brProp);
}
void HWOSmdCreateDlg::OnSaveSetting(CATCommand *, CATNotification *, CATCommandClientData)
{
  ReadSettings();
  std::string p = _ctx.settingPath.empty() ? HWOSmdCatia::WorkDir() + "/HWO_Support_PersonalSetting.hss" : _ctx.settingPath;
  std::ofstream f(p.c_str()); f << SettingsToText(_ctx.settings); Log(f ? "setting saved: " + p : "cannot write " + p);
}
bool HWOSmdCreateDlg::MakeRequest(Request &rq, std::vector<Run> &runs, HWOSmdLog &log)
{
  if (!_ready) { log.Err("not initialised (see the first messages)"); return false; }
  if (_runIds.empty()) { log.Err("no pipe / tray selected"); return false; }
  ReadSettings();
  HWOSmdCatia::ReadRuns(_ctx, runs, log);
  rq = Request(); rq.runIds = _runIds;
  int m = _main->GetSelect(); rq.mainType = std::string(1, kMain[m < 0 ? 0 : m][0]);
  rq.footLevel = D(_foot, 0);
  rq.supportDimension = On(_oDim); rq.ancillaryInfo = On(_oAnc); rq.profilePad = On(_oPad); rq.weldMark = On(_oWeld); rq.orthogonalToPipe = On(_oOrtho); rq.creationByVolume = On(_oVol);
  rq.offset = V3(D(_offFR, 0), D(_offLH, 0), D(_offLV, 0)); rq.widthStart = D(_wS, -1); rq.widthEnd = D(_wE, -1); rq.adjustHeight = D(_adjH, 0);
  rq.subtypeOverride = T(_subtype); rq.flipFlange = On(_flip); rq.master = T(_master);
  // station on Cp1: X (FR) entered, else the middle of the longest straight of Cp1                                    [A]
  const Run *c1 = nullptr; for (auto &r : runs) if (r.id == _runIds[0]) c1 = &r;
  if (!c1) { log.Err("Cp1 " + _runIds[0] + " not found among the runs of the root"); return false; }
  size_t best = 0; double bl = -1; for (size_t i = 0; i + 1 < c1->pts.size(); ++i) { double l = Len(c1->pts[i + 1] - c1->pts[i]); if (l > bl) { bl = l; best = i; } }
  rq.pick = (c1->pts[best] + c1->pts[best + 1]) * 0.5;
  std::string px = T(_posX);
  if (!px.empty()) {
    double x = atof(px.c_str()); bool found = false;
    for (size_t i = 0; i + 1 < c1->pts.size() && !found; ++i) { V3 a = c1->pts[i], b = c1->pts[i + 1]; if ((x - a.x) * (x - b.x) <= 0 && std::fabs(b.x - a.x) > 1e-6) { rq.pick = a + (b - a) * ((x - a.x) / (b.x - a.x)); found = true; } }
    if (!found) log.Warn("X " + px + " is not on Cp1 — middle of the longest straight used");
  }
  return true;
}
void HWOSmdCreateDlg::Create(bool iModel)
{
  HWOSmdLog log; Request rq; std::vector<Run> runs;
  if (MakeRequest(rq, runs, log)) {
    std::vector<Support> sups; HWOSmdCatia::LoadSupports(_ctx, sups, log);
    std::vector<std::string> names; for (auto &s : sups) names.push_back(s.name);
    Result r = Design(_ctx.book, runs, rq, _ctx.settings, names);
    for (auto &m : r.msgs) log.Info(m);
    if (r.ok) {
      log.Info(Summary(r.sup));
      if (iModel && SUCCEEDED(HWOSmdCatia::Apply(_ctx, r.sup, log))) {
        HWOSmdCatia::UpdateAll(_ctx);
        std::ofstream(HWOSmdCatia::WorkDir() + "/HWO_SUPP_" + r.sup.name + "_NC.csv") << NcCsv({ r.sup });
        log.Info("modeled " + r.sup.name + " — it follows its pipes / trays (Support Follow, Update Relate, PLM update)");
      }
    }
  }
  std::istringstream in(log.text); std::string l; while (std::getline(in, l)) Log(l);
}
void HWOSmdCreateDlg::OnPreview(CATCommand *, CATNotification *, CATCommandClientData) { Create(false); }
void HWOSmdCreateDlg::OnApply(CATCommand *, CATNotification *, CATCommandClientData) { Create(true); }
void HWOSmdCreateDlg::OnOK(CATCommand *c, CATNotification *n, CATCommandClientData d) { Create(true); OnClose(c, n, d); }
void HWOSmdCreateDlg::OnClose(CATCommand *, CATNotification *, CATCommandClientData) { SetVisibility(CATDlgHide); RequestDelayedDestruction(); }
