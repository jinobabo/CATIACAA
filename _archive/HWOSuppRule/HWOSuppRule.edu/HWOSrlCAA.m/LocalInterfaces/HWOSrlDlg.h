// =====================================================================
// HWOSrlDlg.h  (OUT-223 v01) — "Design Rules" dialog (Area기반 Support Rule 정의 시스템 구축_R1.pdf p7-p15)
// ---------------------------------------------------------------------
// One CATDlgDialog with a tab container; tabs follow the HWO "Main Task" list:
//   Support Area | Ancillary Selection | Ancillary Type (Common / Specific) | Profile Selection | Support Type & Size |
//   Sliding Pad & Tray | Export / Import
// Every Create / Modify / Apply calls the HWOSrlCore API (same rules as the offline tool) and is written to the rule
// book file on Apply / OK. Messages go to the bottom message list (Apply 해야 update 됨, p11/p15).
// Tags: [C] refman method signature (L1Class.txt) · [D] standard CAA Dialog usage (constructor / style names) · [E] verify in RADE
// =====================================================================
#ifndef HWOSrlDlg_H
#define HWOSrlDlg_H
#include "CATDlgDialog.h"
#include "HWOSrlModel.h"
#include <string>
#include <vector>

class CATDlgTabContainer;
class CATDlgTabPage;
class CATDlgMultiList;
class CATDlgSelectorList;
class CATDlgCombo;
class CATDlgEditor;
class CATDlgPushButton;
class CATDlgLabel;
class CATDlgCheckButton;

class HWOSrlDlg : public CATDlgDialog
{
  CATDeclareClass;
public:
  HWOSrlDlg(CATDialog *iParent, const std::string &iBookPath, const HWOSRL::RuleBook &iBook, const std::vector<std::string> &iSessionSpecs);
  virtual ~HWOSrlDlg();
  void Build();
  const HWOSRL::RuleBook &Book() const { return _book; }
  bool Save(std::string &oErr);

private:
  // ---- helpers
  std::string CurArea() const;
  void Log(const HWOSRL::Msgs &m);
  void Log(const std::string &s);
  void FillAreaList();
  void FillAreaCombos();
  void FillAncillary();
  void FillCommon();
  void FillSpecific();
  void FillProfiles();
  void FillTypeSize();
  void FillPadTray();
  void ReadAreaForm(HWOSRL::Area &oA);
  // ---- callbacks (CATCommand notifications)
  void OnAreaSelect(CATCommand *, CATNotification *, CATCommandClientData);
  void OnAreaCreate(CATCommand *, CATNotification *, CATCommandClientData);
  void OnAreaModify(CATCommand *, CATNotification *, CATCommandClientData);
  void OnAreaDelete(CATCommand *, CATNotification *, CATCommandClientData);
  void OnAreaCombo(CATCommand *, CATNotification *, CATCommandClientData);
  void OnAncAdd(CATCommand *, CATNotification *, CATCommandClientData);
  void OnAncRemove(CATCommand *, CATNotification *, CATCommandClientData);
  void OnCommonApply(CATCommand *, CATNotification *, CATCommandClientData);
  void OnSpecificApply(CATCommand *, CATNotification *, CATCommandClientData);
  void OnProfileApply(CATCommand *, CATNotification *, CATCommandClientData);
  void OnTypeSizeShow(CATCommand *, CATNotification *, CATCommandClientData);
  void OnTypeSizeApply(CATCommand *, CATNotification *, CATCommandClientData);
  void OnPadTrayApply(CATCommand *, CATNotification *, CATCommandClientData);
  void OnExport(CATCommand *, CATNotification *, CATCommandClientData);
  void OnImport(CATCommand *, CATNotification *, CATCommandClientData);
  void OnExcel(CATCommand *, CATNotification *, CATCommandClientData);
  void OnPractice(CATCommand *, CATNotification *, CATCommandClientData);
  void OnValidate(CATCommand *, CATNotification *, CATCommandClientData);
  void OnApply(CATCommand *, CATNotification *, CATCommandClientData);
  void OnOK(CATCommand *, CATNotification *, CATCommandClientData);
  void OnClose(CATCommand *, CATNotification *, CATCommandClientData);

  std::string _path;
  HWOSRL::RuleBook _book;
  std::vector<std::string> _specs;      // pipe specs of the session (CATIPipSessionResourcesMgr::GetSpecNames) + book
  CATDlgTabContainer *_tabs;
  // Support Area
  CATDlgMultiList *_areaList; CATDlgEditor *_aName, *_aDesc, *_aMin, *_aMax; CATDlgCombo *_aKind;
  // shared "Support Area" combo on the other tabs
  std::vector<CATDlgCombo *> _areaCombos;
  // Ancillary Selection (catalogue ▶ ◀ area)
  CATDlgEditor *_ancFilter; CATDlgMultiList *_ancAll, *_ancSel;
  // Ancillary Type
  CATDlgSelectorList *_commonSpecs; CATDlgMultiList *_commonGrid;
  CATDlgCombo *_specSpec; CATDlgEditor *_specSystems; CATDlgMultiList *_specGrid;
  // Profile Selection
  CATDlgSelectorList *_spanProf, *_legProf;
  // Support Type & Size
  CATDlgCombo *_tsMain; CATDlgCheckButton *_tsTray; CATDlgEditor *_tsHeights; CATDlgCombo *_tsHeight; CATDlgEditor *_tsProfSpec, *_tsMaterial; CATDlgMultiList *_tsGrid;
  // Sliding pad / tray
  CATDlgEditor *_padEdit, *_trayEdit;
  // Export / Import
  CATDlgEditor *_exShip, *_exRename, *_exFile; CATDlgCombo *_imMode;
  // messages
  CATDlgSelectorList *_msg;
};
#endif
