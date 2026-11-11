// HWOCataImportCmd.cpp (v04) — see header
// [C] CATDlgFile(CATDialog*, const CATString&, CATDlgStyle) with CATDlgWndModal | CATDlgFolderChooser,
//     SetDirectory / GetSelection(CATUnicodeString&) / GetDirectory, GetDiaOKNotification / GetDiaCANCELNotification (Dialog, DI0PANV2)
// [C] CATOpenDirectory(const char*, CATDirectory*), CATReadDirectory(CATDirectory*, CATDirectoryEntry*, int*),
//     CATCloseDirectory(CATDirectory*), CATDirectoryEntry::name, CATLibSuccess (System, CATLib.h)
// [E] encoding of the char* path (ConvertToChar, same as v03 file path) for folders with non-ASCII names;
//     whether GetSelection returns the folder for CATDlgFolderChooser (GetDirectory is used as fallback).
#include "HWOCataImportCmd.h"
#include "HWOCataSelectDlg.h"
#include "HWOCataBuilderCAA.h"
#include "HWOCataCore.h"
#include "HWOCataScript.h"
#include "CATDlgFile.h"
#include "CATDlgNotify.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include "CATLib.h"
#include <cstdio>
#include <cstdlib>
#include <map>

CATCreateClass(HWOCataImportCmd);
CATCreateClass(HWOCataCheckCmd);

static std::string s_lastDir;               // last DATAL directory of this session

HWOCataImportCmd::HWOCataImportCmd() : CATCommand(NULL, "HWOCataImportCmd"), _build(true), _pDirDlg(NULL), _pSelDlg(NULL)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOCataImportCmd::HWOCataImportCmd(bool iBuild) : CATCommand(NULL, "HWOCataImportCmd"), _build(iBuild), _pDirDlg(NULL), _pSelDlg(NULL)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOCataImportCmd::~HWOCataImportCmd()
{
  if (_pDirDlg) { _pDirDlg->RequestDelayedDestruction(); _pDirDlg = NULL; }
  if (_pSelDlg) { _pSelDlg->RequestDelayedDestruction(); _pSelDlg = NULL; }
}
HWOCataCheckCmd::HWOCataCheckCmd() : HWOCataImportCmd(false) {}
HWOCataCheckCmd::~HWOCataCheckCmd() {}
const char *HWOCataImportCmd::Title() const { return _build ? "HWO catalogue -> CATIA native part" : "HWO catalogue check"; }

// ---------------------------------------------------------------- step 1: choose the DATAL directory
CATStatusChangeRC HWOCataImportCmd::Activate(CATCommand *, CATNotification *)
{
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
  _pDirDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOCataDatalDir", CATDlgWndModal | CATDlgFolderChooser);
  _pDirDlg->SetTitle(CATUnicodeString(_build ? "Open DATAL - select the directory with the Paragon catalogue DATAL" : "Catalogue check - select the DATAL directory"));
  const char *start = getenv("HWO_CATA_DATALDIR");
  std::string d = !s_lastDir.empty() ? s_lastDir : (start ? start : "");
  if (!d.empty()) _pDirDlg->SetDirectory(CATUnicodeString(d.c_str()));
  AddAnalyseNotificationCB(_pDirDlg, _pDirDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOCataImportCmd::OnDirOK, NULL);
  AddAnalyseNotificationCB(_pDirDlg, _pDirDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOCataImportCmd::OnDirCancel, NULL);
  _pDirDlg->SetVisibility(CATDlgShow);
  return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOCataImportCmd::Cancel(CATCommand *, CATNotification *) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
void HWOCataImportCmd::OnDirCancel(CATCommand *, CATNotification *, CATCommandClientData) { _pDirDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }

// ---------------------------------------------------------------- step 2: read every DATAL of the directory
static bool CatLibList(const std::string &iDir, std::vector<HWOCata::DirEntry> &oEntries)
{
  CATDirectory dir;
  if (CATOpenDirectory(iDir.c_str(), &dir) != CATLibSuccess) return false;
  CATDirectoryEntry e; int end = 0;
  while (CATReadDirectory(&dir, &e, &end) == CATLibSuccess && !end)
  {
    std::string n = e.name;
    if (n.empty() || n == "." || n == "..") continue;
    HWOCata::DirEntry x; x.name = n;
    CATDirectory sub;                                       // a directory is what CATOpenDirectory can open
    x.isDir = CATOpenDirectory(HWOCata::JoinPath(iDir, n).c_str(), &sub) == CATLibSuccess;
    if (x.isDir) CATCloseDirectory(&sub);
    oEntries.push_back(x);
  }
  CATCloseDirectory(&dir);
  return true;
}

bool HWOCataImportCmd::LoadDirectory(const std::string &iDir, HWOCata::FolderLoad &oLoad)
{
  HWOCata::FolderOptions opt;
  const char *sub = getenv("HWO_CATA_SUBDIRS"); if (sub && sub[0] == '0') opt.recursive = false;
  return HWOCata::LoadFolder(iDir, CatLibList, opt, oLoad);
}

void HWOCataImportCmd::OnDirOK(CATCommand *, CATNotification *, CATCommandClientData)
{
  CATUnicodeString sel; _pDirDlg->GetSelection(sel);
  if (!sel.GetLengthInChar()) _pDirDlg->GetDirectory(sel);
  _pDirDlg->SetVisibility(CATDlgHide);
  std::string dir = sel.ConvertToChar(); s_lastDir = dir;

  if (!LoadDirectory(dir, _load))
  {
    ShowText(Title(), HWOCata::FolderReport(_load) + "\nNo AVEVA Paragon catalogue (NEW CATEGORY + SCOMPONENT) was found in this directory.\n");
    RequestDelayedDestruction(); return;
  }
  if (!_build) { ShowText(Title(), CheckFolder(_load)); RequestDelayedDestruction(); return; }

  // pre-selection from the environment (v03 behaviour), otherwise the first family
  const char *ec = getenv("HWO_CATA_CATEGORY"), *er = getenv("HWO_CATA_ROW");
  int pre = 0;
  if (ec && *ec) for (size_t c = 0; c < _load.cats.size(); c++) if (_load.cats[c].name == ec) { pre = (int)c; break; }
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  _pSelDlg = new HWOCataSelectDlg(pFrame ? pFrame->GetMainWindow() : NULL, _load, _build);
  _pSelDlg->Build(pre, er ? er : "");
  AddAnalyseNotificationCB(_pSelDlg, _pSelDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOCataImportCmd::OnSelOK, NULL);
  AddAnalyseNotificationCB(_pSelDlg, _pSelDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOCataImportCmd::OnSelCancel, NULL);
  _pSelDlg->SetVisibility(CATDlgShow);
}

// ---------------------------------------------------------------- step 3: family / component chosen -> build
void HWOCataImportCmd::OnSelOK(CATCommand *, CATNotification *, CATCommandClientData)
{
  int c = _pSelDlg->Category(); std::string row = _pSelDlg->Row();
  _pSelDlg->SetVisibility(CATDlgHide);
  if (c >= 0) ShowText(Title(), "Directory: " + _load.root + "\n" + RunCategory(_load.cat, _load.cats[c], _build, row));
  RequestDelayedDestruction();
}
void HWOCataImportCmd::OnSelCancel(CATCommand *, CATNotification *, CATCommandClientData) { _pSelDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }

void HWOCataImportCmd::ShowText(const std::string &iTitle, const std::string &iText)
{
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  std::string t = iText.size() > 6000 ? iText.substr(0, 6000) + "\n... (full text in the report file)" : iText;
  CATDlgNotify *pN = new CATDlgNotify(pFrame ? pFrame->GetMainWindow() : NULL, "HWOCataNotify", CATDlgNfyInformation);
  pN->DisplayBlocked(CATUnicodeString(t.c_str()), CATUnicodeString(iTitle.c_str()));
  pN->RequestDelayedDestruction();
}

static std::string WorkDir()
{
  const char *w = getenv("HWO_CATA_WORKDIR"); if (w && *w) return w;
  const char *t = getenv("TEMP"); if (t && *t) return t;
  return ".";
}
static void WriteText(const std::string &iPath, const std::string &iText) { if (FILE *f = fopen(iPath.c_str(), "wb")) { fputs(iText.c_str(), f); fclose(f); } }

// compile every row of one category: DATAL errors + formula structure (one CATIA part per structure)
struct CatAnalysis { std::vector<HWOCata::BuildRow> rows; std::vector<std::string> keys; std::string mainKey; int best, nErr, pick; };
static void Analyse(const HWOCata::Catalogue &iCat, const HWOCata::CategoryInfo &ci, const std::string &iRow, CatAnalysis &a)
{
  using namespace HWOCata;
  a.rows.assign(ci.rows.size(), BuildRow()); a.keys.assign(ci.rows.size(), std::string());
  std::map<std::string, int> keyCount; a.pick = -1; a.nErr = 0; a.best = 0;
  for (size_t r = 0; r < ci.rows.size(); r++)
  {
    BuildOne(iCat, ci.name, ci.rows[r], a.rows[r]);
    a.keys[r] = StructureKey(a.rows[r]); keyCount[a.keys[r]]++;
    if (a.rows[r].nErrors) a.nErr++;
    if (a.pick < 0 && (iRow.empty() ? a.rows[r].nErrors == 0 : ci.rows[r] == iRow)) a.pick = (int)r;
  }
  if (a.pick < 0) a.pick = 0;
  for (std::map<std::string, int>::iterator it = keyCount.begin(); it != keyCount.end(); ++it) if (it->second > a.best) { a.best = it->second; a.mainKey = it->first; }
  if (!a.keys.empty() && a.keys[a.pick] != a.mainKey && iRow.empty())
    for (size_t r = 0; r < a.keys.size(); r++) if (a.keys[r] == a.mainKey && !a.rows[r].nErrors) { a.pick = (int)r; break; }
}
static int StructureCount(const CatAnalysis &a) { std::map<std::string, int> m; for (size_t i = 0; i < a.keys.size(); i++) m[a.keys[i]]++; return (int)m.size(); }

std::string HWOCataImportCmd::RunCategory(const HWOCata::Catalogue &iCat, const HWOCata::CategoryInfo &ci, bool iBuild, const std::string &iRow)
{
  using namespace HWOCata;
  std::string out = "DATAL: " + ci.file + "\nCategory: " + ci.name + "  GTYP " + ci.gtyp + "  rows " + std::to_string(ci.rows.size()) + "\n";
  if (ci.rows.empty()) return out + "no SCOMPONENT in this category\n";
  CatAnalysis a; Analyse(iCat, ci, iRow, a);
  out += "Rows with DATAL errors: " + std::to_string(a.nErr) + "\n";
  out += "Formula structures: " + std::to_string(StructureCount(a)) + " (main structure covers " + std::to_string(a.best) + " of " + std::to_string(a.rows.size()) + " rows)\n";
  for (size_t r = 0; r < a.keys.size(); r++) if (a.keys[r] != a.keys[a.pick]) out += "  different structure (needs its own part): " + ci.rows[r] + "\n";

  Script s; std::string err;
  if (!ParseScript(a.rows[a.pick].lines, s, err)) return out + "BuildScript error: " + err + "\n";
  out += "Component: " + s.comp + "  parameters " + std::to_string(s.params.size()) + "  formulas " + std::to_string(s.vars.size()) +
         "  P-points " + std::to_string(s.axes.size()) + "  operations " + std::to_string(s.ops.size()) + "\n";
  std::string wd = WorkDir(), comp = s.comp; for (size_t i = 0; i < comp.size(); i++) if (comp[i] == '/' || comp[i] == '\\') comp[i] = '_';
  { std::string t; for (size_t i = 0; i < a.rows[a.pick].lines.size(); i++) t += a.rows[a.pick].lines[i] + "\n"; WriteText(wd + "/HWO_Build" + comp + ".txt", t); }
  if (!iBuild) return out;

  DesignTableData dt; CategoryTable(iCat, ci.name, dt);
  DesignTableData dts; dts.nPara = dt.nPara; int row = 0;          // only rows of the picked structure
  for (size_t r = 0; r < dt.names.size(); r++)
    if (a.keys[r] == a.keys[a.pick]) { if ((int)r == a.pick) row = (int)dts.names.size(); dts.names.push_back(dt.names[r]); dts.paras.push_back(dt.paras[r]); dts.designs.push_back(dt.designs[r]); }

  HWOCataBuildContext ctx; ctx.workDir = wd; std::string msg;
  if (FAILED(HWOCataBuilderCAA::InitFromUIActivePart(ctx, msg))) return out + "CATIA: " + msg + "\n";
  HWOCataBuildReport rep;
  HRESULT hr = HWOCataBuilderCAA::Build(ctx, s, &dts, row, rep);
  out += std::string(SUCCEEDED(hr) ? (hr == S_OK ? "BUILD OK\n" : "BUILD WITH REMARKS\n") : "BUILD FAILED\n") + rep.Text();
  out += "Design table rows: " + std::to_string(dts.names.size()) + " (current " + s.comp + ")\n";
  WriteText(wd + "/HWO_Report" + comp + ".txt", out);
  return out;
}

std::string HWOCataImportCmd::CheckFolder(const HWOCata::FolderLoad &L)
{
  std::string out = HWOCata::FolderReport(L) + "\nCheck per category (rows / rows with DATAL errors / formula structures)\n";
  int rows = 0, err = 0, split = 0;
  for (size_t c = 0; c < L.cats.size(); c++)
  {
    CatAnalysis a; Analyse(L.cat, L.cats[c], "", a);
    int ns = StructureCount(a); rows += (int)a.rows.size(); err += a.nErr; if (ns > 1) split++;
    out += "  " + HWOCata::CategoryLabel(L.cats[c]) + "  errors " + std::to_string(a.nErr) + "  structures " + std::to_string(ns) + "\n";
  }
  out += "\nTotal: " + std::to_string(L.cats.size()) + " families, " + std::to_string(rows) + " components, " + std::to_string(err) +
         " with DATAL errors, " + std::to_string(split) + " families need more than one part\n";
  WriteText(WorkDir() + "/HWO_CatalogueCheck.txt", out);
  return out;
}

std::string HWOCataImportCmd::RunFile(const std::string &iDatal, bool iBuild, const std::string &iCategory, const std::string &iRow)
{
  HWOCata::FolderLoad L;
  if (!HWOCata::LoadFileList(std::vector<std::string>(1, iDatal), L)) return "DATAL: " + iDatal + "\nno CATEGORY with SCOMPONENT in the file\n";
  for (size_t c = 0; c < L.cats.size(); c++)
    if (iCategory.empty() || L.cats[c].name == iCategory) return RunCategory(L.cat, L.cats[c], iBuild, iRow);
  return "DATAL: " + iDatal + "\ncategory not found: " + iCategory + "\n";
}
