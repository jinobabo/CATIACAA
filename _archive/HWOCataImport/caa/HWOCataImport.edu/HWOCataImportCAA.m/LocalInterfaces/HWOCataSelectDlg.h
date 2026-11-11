// =====================================================================
// HWOCataSelectDlg.h  (v04) — "Catalogue -> Native Part" selection after a DATAL directory was read
//   Directory  : chosen folder + counts (read-only)
//   Catalogue  : combo, one line per category  "GTYP | file | category (rows)"
//   Component  : combo, SCOMPONENT rows of the selected category (default: first row; the command then
//                prefers the first error-free row of the main formula structure, as in v03)
//   Files      : read-only multi-line summary (files read / skipped with reason)
//   OK / Cancel: standard buttons (CATDlgWndBtnOKCancel [C]); the command subscribes to them.
// =====================================================================
#ifndef HWOCataSelectDlg_H
#define HWOCataSelectDlg_H
#include "CATDlgDialog.h"
#include "HWOCataFolder.h"
#include <string>
class CATDlgCombo;
class CATDlgEditor;
class CATDlgLabel;

class HWOCataSelectDlg : public CATDlgDialog
{
public:
  HWOCataSelectDlg(CATDialog *iParent, const HWOCata::FolderLoad &iLoad, bool iBuild);
  virtual ~HWOCataSelectDlg();
  void Build(int iCategory, const std::string &iRow);
  int Category() const;                    // index in FolderLoad::cats
  std::string Row() const;                 // "" = automatic (first error-free row of the main structure)
private:
  void OnCategory(CATCommand *, CATNotification *, CATCommandClientData);
  void FillRows(const std::string &iRow);
  const HWOCata::FolderLoad &_load;
  bool _build;
  CATDlgCombo *_pCat, *_pRow;
  CATDlgEditor *_pDir, *_pInfo;
};
#endif
