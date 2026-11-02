// HWOCataImportCmd.cpp (v03) — see header
#include "HWOCataImportCmd.h"
#include "HWOCataBuilderCAA.h"
#include "HWOCataCore.h"
#include "HWOCataScript.h"
#include "CATDlgFile.h"
#include "CATDlgNotify.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATCreateExternalObject.h"
#include <cstdio>
#include <cstdlib>
#include <map>

CATCreateClass(HWOCataImportCmd);
CATCreateClass(HWOCataCheckCmd);

HWOCataImportCmd::HWOCataImportCmd() : CATCommand(NULL, "HWOCataImportCmd"), _build(true), _pFileDlg(NULL)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOCataImportCmd::HWOCataImportCmd(bool iBuild) : CATCommand(NULL, "HWOCataImportCmd"), _build(iBuild), _pFileDlg(NULL)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOCataImportCmd::~HWOCataImportCmd() { if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; } }
HWOCataCheckCmd::HWOCataCheckCmd() : HWOCataImportCmd(false) {}
HWOCataCheckCmd::~HWOCataCheckCmd() {}

CATStatusChangeRC HWOCataImportCmd::Activate(CATCommand *, CATNotification *)
{
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
  _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOCataDatalFile", CATDlgWndModal);
  CATUnicodeString filter[] = { "AVEVA Paragon DATAL (*.txt)" }, ext[] = { "*.txt" };
  _pFileDlg->SetFilterStrings(filter, ext, 1);
  _pFileDlg->SetTitle(_build ? "HWO catalogue -> CATIA native part" : "HWO catalogue check");
  AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOCataImportCmd::OnFileOK, NULL);
  AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOCataImportCmd::OnFileCancel, NULL);
  _pFileDlg->SetVisibility(CATDlgShow);
  return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOCataImportCmd::Cancel(CATCommand *, CATNotification *) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
void HWOCataImportCmd::OnFileCancel(CATCommand *, CATNotification *, CATCommandClientData) { _pFileDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }
void HWOCataImportCmd::OnFileOK(CATCommand *, CATNotification *, CATCommandClientData)
{
  CATUnicodeString path; _pFileDlg->GetSelection(path); _pFileDlg->SetVisibility(CATDlgHide);
  const char *ec = getenv("HWO_CATA_CATEGORY"), *er = getenv("HWO_CATA_ROW");
  ShowText(_build ? "HWO catalogue -> CATIA native part" : "HWO catalogue check",
           RunFile(path.ConvertToChar(), _build, ec ? ec : "", er ? er : ""));
  RequestDelayedDestruction();
}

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

std::string HWOCataImportCmd::RunFile(const std::string &iDatal, bool iBuild, const std::string &iCategory, const std::string &iRow)
{
  using namespace HWOCata;
  std::string out = "DATAL: " + iDatal + "\n";
  Catalogue cat; std::vector<std::string> files(1, iDatal);
  if (!LoadFiles(files, cat)) return out + "cannot read the file\n";
  std::vector<CategoryInfo> cats; ListCategories(cat, cats);
  if (cats.empty()) return out + "no CATEGORY in the file\n";
  const CategoryInfo *ci = NULL;
  for (size_t i = 0; i < cats.size(); i++) if (iCategory.empty() ? !cats[i].rows.empty() : cats[i].name == iCategory) { ci = &cats[i]; break; }
  if (!ci) return out + "category not found: " + iCategory + "\n";
  out += "Category: " + ci->name + "  GTYP " + ci->gtyp + "  rows " + std::to_string(ci->rows.size()) + "\n";
  if (cats.size() > 1) out += "(file has " + std::to_string(cats.size()) + " categories; set HWO_CATA_CATEGORY to choose)\n";

  // compile every row: errors + structure (one CATIA part per structure)
  std::vector<BuildRow> rows(ci->rows.size());
  std::map<std::string, int> keyCount; std::vector<std::string> keys(rows.size());
  int pick = -1, nErr = 0;
  for (size_t r = 0; r < ci->rows.size(); r++)
  {
    BuildOne(cat, ci->name, ci->rows[r], rows[r]);
    keys[r] = StructureKey(rows[r]); keyCount[keys[r]]++;
    if (rows[r].nErrors) nErr++;
    if (pick < 0 && (iRow.empty() ? rows[r].nErrors == 0 : ci->rows[r] == iRow)) pick = (int)r;
  }
  if (pick < 0) pick = 0;
  std::string mainKey; int best = 0;
  for (std::map<std::string, int>::iterator it = keyCount.begin(); it != keyCount.end(); ++it) if (it->second > best) { best = it->second; mainKey = it->first; }
  if (keys[pick] != mainKey && iRow.empty()) for (size_t r = 0; r < keys.size(); r++) if (keys[r] == mainKey && !rows[r].nErrors) { pick = (int)r; break; }
  out += "Rows with DATAL errors: " + std::to_string(nErr) + "\n";
  out += "Formula structures: " + std::to_string(keyCount.size()) + " (main structure covers " + std::to_string(best) + " of " + std::to_string(rows.size()) + " rows)\n";
  for (size_t r = 0; r < keys.size(); r++) if (keys[r] != keys[pick]) out += "  different structure (needs its own part): " + ci->rows[r] + "\n";

  Script s; std::string err;
  if (!ParseScript(rows[pick].lines, s, err)) return out + "BuildScript error: " + err + "\n";
  out += "Component: " + s.comp + "  parameters " + std::to_string(s.params.size()) + "  formulas " + std::to_string(s.vars.size()) +
         "  P-points " + std::to_string(s.axes.size()) + "  operations " + std::to_string(s.ops.size()) + "\n";
  // the BuildScript is kept next to the design table sheet (traceability)
  std::string wd = WorkDir(), comp = s.comp; for (size_t i = 0; i < comp.size(); i++) if (comp[i] == '/' || comp[i] == '\\') comp[i] = '_';
  if (FILE *f = fopen((wd + "/HWO_Build" + comp + ".txt").c_str(), "wb")) { for (size_t i = 0; i < rows[pick].lines.size(); i++) fprintf(f, "%s\n", rows[pick].lines[i].c_str()); fclose(f); }
  if (!iBuild) return out;

  DesignTableData dt; CategoryTable(cat, ci->name, dt);
  // only the rows of the same structure go into the design table of this part
  DesignTableData dts; dts.nPara = dt.nPara; int row = 0;
  for (size_t r = 0; r < dt.names.size(); r++)
    if (keys[r] == keys[pick]) { if ((int)r == pick) row = (int)dts.names.size(); dts.names.push_back(dt.names[r]); dts.paras.push_back(dt.paras[r]); dts.designs.push_back(dt.designs[r]); }

  HWOCataBuildContext ctx; ctx.workDir = wd; std::string msg;
  if (FAILED(HWOCataBuilderCAA::InitFromUIActivePart(ctx, msg))) return out + "CATIA: " + msg + "\n";
  HWOCataBuildReport rep;
  HRESULT hr = HWOCataBuilderCAA::Build(ctx, s, &dts, row, rep);
  out += std::string(SUCCEEDED(hr) ? (hr == S_OK ? "BUILD OK\n" : "BUILD WITH REMARKS\n") : "BUILD FAILED\n") + rep.Text();
  out += "Design table rows: " + std::to_string(dts.names.size()) + " (current " + s.comp + ")\n";
  if (FILE *f = fopen((wd + "/HWO_Report" + comp + ".txt").c_str(), "wb")) { fputs(out.c_str(), f); fclose(f); }
  return out;
}
