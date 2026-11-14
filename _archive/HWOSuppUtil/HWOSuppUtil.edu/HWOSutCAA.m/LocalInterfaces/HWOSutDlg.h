// =====================================================================
// HWOSutDlg.h (OUT-225 v01) — "Support Modeling System" tabs Modify / Ancillary / Utilities (Support Utility 기능_R1 p1, p27, p28)
// Works on the support picked in the 3D (member product of a support) or chosen in the Support combo.
// Every button = one HWOSUT operation → HWOSmdCatia::Apply (OUT-224) → SDD update. Messages in the bottom list.
// =====================================================================
#ifndef HWOSutDlg_H
#define HWOSutDlg_H
#include "CATDlgDialog.h"
#include "HWOSmdCatia.h"
#include "HWOSutOps.h"
#include <map>
#include <string>
#include <vector>
class CATDlgSelectorList; class CATDlgCombo; class CATDlgEditor; class CATDlgCheckButton; class CATDlgPushButton;

class HWOSutDlg : public CATDlgDialog
{
  CATDeclareClass;
public:
  HWOSutDlg(CATDialog *iParent);
  virtual ~HWOSutDlg();
  void Build();
private:
  typedef void (HWOSutDlg::*Op)();
  void Btn(CATDialog *f, const char *id, const char *txt, int r, int c, Op op);
  void OnButton(CATCommand *, CATNotification *, CATCommandClientData);
  void OnSupport(CATCommand *, CATNotification *, CATCommandClientData);
  void OnClose(CATCommand *, CATNotification *, CATCommandClientData);
  void Reload();
  HWOSUT::Ctx Ctx();
  HWOSMD::Support *Cur();
  void Commit(const HWOSUT::Out &o);
  void Log(const std::string &s);
  // operations (one per button)
  void DoPick(); void DoMove(); void DoCopy(); void DoFlipE(); void DoFlipC(); void DoPvol(); void DoColor(); void DoDelete();
  void DoSize(); void DoExtend(); void DoHole(); void DoDelHole(); void DoLug(); void DoSplit(); void DoMerge(); void DoMirror(); void DoMiter(); void DoSnip();
  void DoPad(); void DoStiff(); void DoNoPaint(); void DoDelNoPaint();
  void DoAncRule(); void DoAncUser(); void DoAncInsert(); void DoAncDelOne(); void DoAncDelAll(); void DoZigzag(); void DoRelateAll(); void DoRelateOne();
  void DoRelatePipes(); void DoSort(); void DoProd(); void DoBom(); void DoChange(); void DoNc();

  HWOSmdContext _ctx; bool _ready;
  std::vector<HWOSMD::Support> _sups; std::vector<HWOSMD::Run> _runs;
  std::map<CATCommand *, Op> _ops;
  CATDlgCombo *_sup, *_pvol, *_run, *_sortDir, *_bomMode;
  CATDlgEditor *_dist, *_count, *_color, *_member, *_section, *_dS, *_dE, *_pos, *_dia, *_lug, *_memberB, *_len, *_thk, *_code, *_padSpec;
  CATDlgCheckButton *_mS, *_mE;
  CATDlgEditor *_zone, *_codeG, *_start, *_pZone, *_pPaint, *_pStage, *_pFab, *_pInst, *_pUnit, *_pBlock, *_pPost, *_dept, *_rev, *_chPh, *_chCa, *_chDoc;
  CATDlgSelectorList *_msg;
};
#endif
