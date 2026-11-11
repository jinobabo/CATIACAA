// mock_cmd_test.cpp (v04) — runs the CATIA command flow of "AVEVA catalogue -> native part" / "AVEVA catalogue check"
// against recording Dialog / CATLib stubs:  directory dialog OK -> HWOCataFolder (CATLib listing) -> selection dialog
// (category / component combos) -> OK -> RunCategory -> HWOCataBuilderCAA (builder mock of mock_builder_test.cpp).
// CATLib directory functions are mapped to POSIX opendir/readdir. Not the real CATIA behaviour.
//   mock_cmd_test <directory> [category-substring] [row]
#define main builder_main
#include "mock_builder_test.cpp"
#undef main
#define private public
#include "HWOCataImportCmd.h"
#include "HWOCataSelectDlg.h"
#undef private
#include <dirent.h>
#include <cstdlib>
#include <string>
#include <vector>

extern bool gUIActive;
static std::string gDir, gLastText; static int gShown = 0;
// ---- System / command ------------------------------------------------------------
CATString::CATString(const char*) {}
CATCommand::CATCommand(CATCommand*, const char*) {}
CATCommand::~CATCommand() {}
void CATCommand::RequestStatusChange(int) {}
void CATCommand::RequestDelayedDestruction() {}
CATStatusChangeRC CATCommand::Activate(CATCommand*, CATNotification*) { return CATStatusChangeRCCompleted; }
CATStatusChangeRC CATCommand::Cancel(CATCommand*, CATNotification*) { return CATStatusChangeRCCompleted; }
CATLibStatus CATOpenDirectory(const char *p, CATDirectory *d) { DIR *h = opendir(p); d->h = h; return h ? CATLibSuccess : CATLibError; }
CATLibStatus CATReadDirectory(CATDirectory *d, CATDirectoryEntry *e, int *end)
{ struct dirent *x = readdir((DIR*)d->h); if (!x) { *end = 1; return CATLibSuccess; } snprintf(e->name, CATMaxPathSize, "%s", x->d_name); return CATLibSuccess; }
CATLibStatus CATCloseDirectory(CATDirectory *d) { closedir((DIR*)d->h); return CATLibSuccess; }
// ---- Dialog -----------------------------------------------------------------------
static CATDlgWindow gMain; static CATApplicationFrame gFrame;
CATApplicationFrame* CATApplicationFrame::GetFrame() { return &gFrame; }
CATDlgWindow* CATApplicationFrame::GetMainWindow() { return &gMain; }
CATDialog::CATDialog() : CATCommand(NULL, "") {}
void CATDialog::SetTitle(const CATUnicodeString&) {}
void CATDialog::SetVisibility(CATULong v) { if (v == CATDlgShow) gShown++; }
void CATDialog::SetGridConstraints(short, short, short, short, unsigned int) {}
CATDlgDialog::CATDlgDialog(CATDialog*, const CATString&, CATDlgStyle) {}
CATNotification* CATDlgDialog::GetDiaOKNotification() { return NULL; }
CATNotification* CATDlgDialog::GetDiaCANCELNotification() { return NULL; }
static std::string gStartDir; static CATDlgStyle gFileStyle = 0;
CATDlgFile::CATDlgFile(CATDialog*, const CATString&, CATDlgStyle s) { gFileStyle = s; }
void CATDlgFile::SetFilterStrings(CATUnicodeString*, CATUnicodeString*, int) {}
CATNotification* CATDlgFile::GetDiaOKNotification() { return NULL; }
CATNotification* CATDlgFile::GetDiaCANCELNotification() { return NULL; }
void CATDlgFile::GetSelection(CATUnicodeString &s) { s = CATUnicodeString(gDir.c_str()); }
void CATDlgFile::SetDirectory(const CATUnicodeString &s) { gStartDir = s.s; }
void CATDlgFile::GetDirectory(CATUnicodeString &s) { s = CATUnicodeString(gDir.c_str()); }
struct ComboData { std::vector<std::string> lines; int sel = -1; };
static std::map<const CATDlgCombo*, ComboData> gCombo;
CATDlgCombo::CATDlgCombo(CATDialog*, const CATString&, CATDlgStyle) {}
void CATDlgCombo::SetLine(const CATUnicodeString &l, int, CATULong) { gCombo[this].lines.push_back(l.s); }
void CATDlgCombo::ClearLine() { gCombo[this].lines.clear(); gCombo[this].sel = -1; }
void CATDlgCombo::SetSelect(int i, int) { gCombo[this].sel = i; }
int CATDlgCombo::GetSelect() { return gCombo[this].sel; }
CATNotification* CATDlgCombo::GetComboSelectNotification() { return NULL; }
void CATDlgCombo::SetVisibleTextWidth(int) {}
CATDlgLabel::CATDlgLabel(CATDialog*, const CATString&, CATDlgStyle) {}
static std::string gInfo;
CATDlgEditor::CATDlgEditor(CATDialog*, const CATString&, CATDlgStyle) {}
void CATDlgEditor::SetText(const CATUnicodeString &t, int) { gInfo = t.s; }
void CATDlgEditor::SetVisibleTextHeight(int) {}
CATDlgNotify::CATDlgNotify(CATDialog*, const CATString&, CATDlgStyle) {}
int CATDlgNotify::DisplayBlocked(const CATUnicodeString &t, const CATUnicodeString&) { gLastText = t.s; return 0; }

static int fails = 0;
static void Expect(bool c, const char *what) { printf("  [%s] %s\n", c ? "ok" : "FAIL", what); if (!c) fails++; }
static bool Has(const std::string &t, const std::string &x) { return t.find(x) != std::string::npos; }

int main(int argc, char **argv)
{
  if (argc < 2) { fprintf(stderr, "usage: mock_cmd_test <directory> [category-substring] [row]\n"); return 2; }
  gDir = argv[1]; std::string want = argc > 2 ? argv[2] : "", row = argc > 3 ? argv[3] : "";
  setenv("HWO_CATA_WORKDIR", "/tmp", 1); gUIActive = true;

  printf("1) native part: Activate -> directory dialog\n");
  HWOCataImportCmd cmd; cmd.Activate(NULL, NULL);
  Expect(gFileStyle & CATDlgFolderChooser, "directory chooser style (CATDlgFolderChooser)");
  cmd.OnDirOK(NULL, NULL, NULL);
  Expect(cmd._pSelDlg != NULL, "selection dialog opened after the directory was read");
  if (!cmd._pSelDlg) return 1;
  const ComboData &cats = gCombo[cmd._pSelDlg->_pCat];
  printf("   families in the Catalogue combo: %zu, components %d, files read %d, skipped %d\n", cats.lines.size(), cmd._load.nRows, cmd._load.nLoaded, cmd._load.nSkipped);
  Expect(cats.lines.size() == cmd._load.cats.size() && !cats.lines.empty(), "one combo line per family");
  int ci = 0; for (size_t i = 0; i < cats.lines.size(); i++) if (!want.empty() && Has(cats.lines[i], want)) { ci = (int)i; break; }
  cmd._pSelDlg->_pCat->SetSelect(ci, 0); cmd._pSelDlg->OnCategory(NULL, NULL, NULL);
  const ComboData &rows = gCombo[cmd._pSelDlg->_pRow];
  Expect(rows.lines.size() == cmd._load.cats[ci].rows.size() + 1, "component combo = (automatic) + rows of the family");
  if (!row.empty()) for (size_t i = 1; i < rows.lines.size(); i++) if (rows.lines[i] == row) cmd._pSelDlg->_pRow->SetSelect((int)i, 0);
  printf("   selected: %s / %s\n", cats.lines[ci].c_str(), cmd._pSelDlg->Row().empty() ? "(automatic)" : cmd._pSelDlg->Row().c_str());
  cmd.OnSelOK(NULL, NULL, NULL);
  printf("---- result text ----\n%s---------------------\n", gLastText.c_str());
  Expect(Has(gLastText, "BUILD OK") || Has(gLastText, "BUILD WITH REMARKS"), "builder ran in the UI-active part");
  Expect(Has(gLastText, "Design table rows:"), "design table of the family");
  Expect(Has(gLastText, "Directory: " + gDir), "report names the directory");

  printf("2) catalogue check on the same directory\n");
  HWOCataCheckCmd chk; chk.Activate(NULL, NULL); chk.OnDirOK(NULL, NULL, NULL);
  Expect(chk._pSelDlg == NULL, "check command reports directly (no selection dialog)");
  Expect(Has(gLastText, "Check per category") && Has(gLastText, "Total: "), "folder check report");
  size_t k = gLastText.find("Total: "); if (k != std::string::npos) printf("   %s", gLastText.substr(k).c_str());

  printf("3) directory without catalogue\n");
  std::string empty = "/tmp/hwo_mock_empty"; system(("mkdir -p " + empty + " && echo hello > " + empty + "/a.txt").c_str());
  gDir = empty; HWOCataImportCmd c3; c3.Activate(NULL, NULL); c3.OnDirOK(NULL, NULL, NULL);
  Expect(c3._pSelDlg == NULL && Has(gLastText, "No AVEVA Paragon catalogue"), "clear message, no dialog");

  printf("4) remembered directory for the next run\n");
  HWOCataImportCmd c4; c4.Activate(NULL, NULL); Expect(gStartDir == empty, "SetDirectory(last directory)");
  printf("%s\n", fails ? "MOCK COMMAND FAIL" : "MOCK COMMAND PASS");
  return fails ? 1 : 0;
}
