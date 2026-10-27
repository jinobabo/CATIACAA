// ============================================================================
// StormRailDlg.h  —  Storm Rail 생성 조건 입력 Dialog
// ============================================================================
#ifndef StormRailDlg_H
#define StormRailDlg_H

#include "CATDlgDialog.h"
#include "CATUnicodeString.h"
#include "StormRailTypes.h"

class CATDlgEditor;
class CATDlgCombo;
class CATDlgCheckButton;
class CATDlgLabel;
class CATDlgSelectorList;
class CATDlgPushButton;

class StormRailDlg : public CATDlgDialog
{
  DeclareResource(StormRailDlg, CATDlgDialog)
public:
  StormRailDlg(CATDialog* iParent);
  virtual ~StormRailDlg();
  void Build();

  // 입력값
  StormRail::Params GetParams() const;
  CATUnicodeString  GetDeck() const;

  // 선택 상태 표시 (Command가 갱신)
  void SetStep(const CATUnicodeString& iText);
  void SetSelection(int iRow, const CATUnicodeString& iText);   // 0 From, 1 To, 2 벽면, 3 반대면, 4 간섭 Item
  void SetLog(const std::vector<std::string>& iLines);

  // Command가 구독하는 Notification
  CATDlgPushButton* GetSkipButton()   const { return _pSkip; }
  CATDlgPushButton* GetReportButton() const { return _pReport; }

private:
  double ReadReal(CATDlgEditor* iEd, double iDefault) const;

  CATDlgCombo*        _pDeck;
  CATDlgEditor*       _pHeight;
  CATDlgEditor*       _pPitch;
  CATDlgEditor*       _pEndOffset;
  CATDlgEditor*       _pClearance;
  CATDlgEditor*       _pMaxLen;
  CATDlgCheckButton*  _pOpposite;
  CATDlgLabel*        _pStep;
  CATDlgLabel*        _pSel[5];
  CATDlgSelectorList* _pLog;
  CATDlgPushButton*   _pSkip;     // 반대 면 / 간섭 Item 선택 건너뛰기
  CATDlgPushButton*   _pReport;   // Deck별 Report 추출
};
#endif
