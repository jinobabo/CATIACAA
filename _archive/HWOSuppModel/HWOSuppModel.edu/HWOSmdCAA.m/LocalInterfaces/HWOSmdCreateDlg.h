// =====================================================================
// HWOSmdCreateDlg.h (OUT-224 v01) — "Support Modeling System" dialog, tabs Create + Settings
//   (Rule기반 Support 모델링 자동화_R1 p13 main form; Modify / Utilities tabs are OUT-225 HWOSuppUtil)
// Create (p15-p19, p25):
//   Pipe / Tray : "Get selection" takes the selected pipes / trays in pick order (Cp1, Cp2, ...)          [p16 ①-④]
//   Main Frames : 12 types (combo)                Ancillary Direction : from the main type (-Z down / +Z up / wall)
//   Deck / ceiling level Z, Support position X (FR) on Cp1 (empty = middle of the longest straight of Cp1)
//   1st option  : Support Dimension, Ancillary Information, Profile Pad, Weld Mark, Orthogonal to Pipe, Creation by Volume
//   2nd option  : Offset FR / LH / LV, Width-Start / Width-End, Adjust Support Height, Subtype, flange flip
//   Special     : Master + Include Support (selected supports become part of the master)
//   Preview = rule check + geometry in the message list without modeling; Apply / OK = model
// Settings (p14): Zone, Code, Index, Append / Infill, Support Area, Tolerance, FLG Gap H/V, Min Snip, Bracing → .hss
// =====================================================================
#ifndef HWOSmdCreateDlg_H
#define HWOSmdCreateDlg_H
#include "CATDlgDialog.h"
#include "HWOSmdCatia.h"
#include <string>
#include <vector>
class CATDlgTabContainer; class CATDlgSelectorList; class CATDlgCombo; class CATDlgEditor; class CATDlgCheckButton; class CATDlgPushButton;

class HWOSmdCreateDlg : public CATDlgDialog
{
  CATDeclareClass;
public:
  HWOSmdCreateDlg(CATDialog *iParent);
  virtual ~HWOSmdCreateDlg();
  void Build();
private:
  bool MakeRequest(HWOSMD::Request &oRq, std::vector<HWOSMD::Run> &oRuns, HWOSmdLog &log);
  void ReadSettings();
  void Log(const std::string &s);
  void OnGetSel(CATCommand *, CATNotification *, CATCommandClientData);
  void OnPreview(CATCommand *, CATNotification *, CATCommandClientData);
  void OnApply(CATCommand *, CATNotification *, CATCommandClientData);
  void OnOK(CATCommand *, CATNotification *, CATCommandClientData);
  void OnClose(CATCommand *, CATNotification *, CATCommandClientData);
  void OnInclude(CATCommand *, CATNotification *, CATCommandClientData);
  void OnSaveSetting(CATCommand *, CATNotification *, CATCommandClientData);
  void Create(bool iModel);

  HWOSmdContext _ctx; bool _ready;
  std::vector<std::string> _runIds;
  CATDlgSelectorList *_runList, *_msg;
  CATDlgCombo *_main, *_area;
  CATDlgEditor *_foot, *_posX, *_offFR, *_offLH, *_offLV, *_wS, *_wE, *_adjH, *_subtype, *_master;
  CATDlgCheckButton *_oDim, *_oAnc, *_oPad, *_oWeld, *_oOrtho, *_oVol, *_flip;
  CATDlgEditor *_zone, *_code, *_index, *_tol, *_gapH, *_gapV, *_snipOff, *_snipSize, *_brAng, *_brOff, *_clear;
  CATDlgCheckButton *_append, *_brProp;
};
#endif
