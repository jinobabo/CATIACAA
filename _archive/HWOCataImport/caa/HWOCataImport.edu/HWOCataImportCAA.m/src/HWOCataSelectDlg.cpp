// HWOCataSelectDlg.cpp (v04) — see header
// [C] CATDlgDialog(CATDialog*, const CATString&, CATDlgStyle), CATDlgWndBtnOKCancel, CATDlgCombo(CATDialog*, const CATString&, CATDlgStyle)
//     + SetLine/ClearLine/SetSelect/GetSelect/GetComboSelectNotification/SetVisibleTextWidth, CATDlgLabel, CATDlgEditor
//     (CATDlgEdtReadOnly, CATDlgEdtMultiline, SetText, SetVisibleTextHeight), CATDialog::SetGridConstraints / SetTitle.
// [E] CATDlgGridLayout style name and CATGRID_4SIDES justification constant (usual CAA sample spelling; not in the staged pages).
#include "HWOCataSelectDlg.h"
#include "CATDlgCombo.h"
#include "CATDlgEditor.h"
#include "CATDlgLabel.h"
#include "CATDlgGridConstraints.h"
#include "CATUnicodeString.h"
#include <cstdio>

HWOCataSelectDlg::HWOCataSelectDlg(CATDialog *iParent, const HWOCata::FolderLoad &iLoad, bool iBuild)
  : CATDlgDialog(iParent, "HWOCataSelectDlg", CATDlgWndModal | CATDlgWndBtnOKCancel | CATDlgGridLayout),
    _load(iLoad), _build(iBuild), _pCat(NULL), _pRow(NULL), _pDir(NULL), _pInfo(NULL) {}

HWOCataSelectDlg::~HWOCataSelectDlg() {}

void HWOCataSelectDlg::Build(int iCategory, const std::string &iRow)
{
  SetTitle(CATUnicodeString(_build ? "Catalogue -> Native Part" : "Catalogue check"));
  CATDlgLabel *l0 = new CATDlgLabel(this, "LblDir");  l0->SetTitle(CATUnicodeString("Directory"));  l0->SetGridConstraints(0, 0, 1, 1, CATGRID_LEFT);
  _pDir = new CATDlgEditor(this, "EdtDir", CATDlgEdtReadOnly);                                       _pDir->SetGridConstraints(0, 1, 1, 1, CATGRID_4SIDES);
  char buf[160]; sprintf(buf, "  [%d DATAL read, %d skipped, %d families, %d components]", _load.nLoaded, _load.nSkipped, (int)_load.cats.size(), _load.nRows);
  _pDir->SetText(CATUnicodeString((_load.root + buf).c_str()));

  CATDlgLabel *l1 = new CATDlgLabel(this, "LblCat");  l1->SetTitle(CATUnicodeString("Catalogue"));  l1->SetGridConstraints(1, 0, 1, 1, CATGRID_LEFT);
  _pCat = new CATDlgCombo(this, "CmbCat", CATDlgCmbDropDown);                                        _pCat->SetGridConstraints(1, 1, 1, 1, CATGRID_4SIDES);
  _pCat->SetVisibleTextWidth(60);
  for (size_t c = 0; c < _load.cats.size(); c++) _pCat->SetLine(CATUnicodeString(HWOCata::CategoryLabel(_load.cats[c]).c_str()));
  if (iCategory < 0 || iCategory >= (int)_load.cats.size()) iCategory = 0;
  if (!_load.cats.empty()) _pCat->SetSelect(iCategory, 0);
  AddAnalyseNotificationCB(_pCat, _pCat->GetComboSelectNotification(), (CATCommandMethod)&HWOCataSelectDlg::OnCategory, NULL);

  CATDlgLabel *l2 = new CATDlgLabel(this, "LblRow");  l2->SetTitle(CATUnicodeString("Component"));  l2->SetGridConstraints(2, 0, 1, 1, CATGRID_LEFT);
  _pRow = new CATDlgCombo(this, "CmbRow", CATDlgCmbDropDown);                                        _pRow->SetGridConstraints(2, 1, 1, 1, CATGRID_4SIDES);
  _pRow->SetVisibleTextWidth(60);
  FillRows(iRow);

  CATDlgLabel *l3 = new CATDlgLabel(this, "LblInfo"); l3->SetTitle(CATUnicodeString("Files"));      l3->SetGridConstraints(3, 0, 1, 1, CATGRID_LEFT);
  _pInfo = new CATDlgEditor(this, "EdtInfo", CATDlgEdtReadOnly | CATDlgEdtMultiline);                _pInfo->SetGridConstraints(3, 1, 1, 1, CATGRID_4SIDES);
  _pInfo->SetVisibleTextHeight(10);
  std::string rep = HWOCata::FolderReport(_load);
  if (rep.size() > 8000) rep = rep.substr(0, 8000) + "\n...";
  _pInfo->SetText(CATUnicodeString(rep.c_str()));
}

void HWOCataSelectDlg::FillRows(const std::string &iRow)
{
  _pRow->ClearLine();
  _pRow->SetLine(CATUnicodeString(_build ? "(automatic: first error-free row of the main structure)" : "(all rows)"));
  int c = Category(), sel = 0;
  if (c >= 0)
    for (size_t r = 0; r < _load.cats[c].rows.size(); r++)
    {
      _pRow->SetLine(CATUnicodeString(_load.cats[c].rows[r].c_str()));
      if (!iRow.empty() && _load.cats[c].rows[r] == iRow) sel = (int)r + 1;
    }
  _pRow->SetSelect(sel, 0);
}

void HWOCataSelectDlg::OnCategory(CATCommand *, CATNotification *, CATCommandClientData) { FillRows(""); }

int HWOCataSelectDlg::Category() const
{
  if (!_pCat || _load.cats.empty()) return -1;
  int s = _pCat->GetSelect();
  return (s >= 0 && s < (int)_load.cats.size()) ? s : 0;
}

std::string HWOCataSelectDlg::Row() const
{
  int c = Category(); if (c < 0 || !_pRow) return "";
  int s = _pRow->GetSelect();                // line 0 = automatic
  return (s >= 1 && s <= (int)_load.cats[c].rows.size()) ? _load.cats[c].rows[s - 1] : std::string();
}
