// ============================================================================
// StormRailDlg.cpp
//   화면 문자열은 CNext/resources/msgcatalog/StormRailDlg.CATNls 에서 읽는다.
// ============================================================================
#include "StormRailDlg.h"

#include "CATDlgCheckButton.h"
#include "CATDlgCombo.h"
#include "CATDlgEditor.h"
#include "CATDlgFrame.h"
#include "CATDlgGridConstraints.h"
#include "CATDlgLabel.h"
#include "CATDlgPushButton.h"
#include "CATDlgSelectorList.h"
#include "CATMsgCatalog.h"

StormRailDlg::StormRailDlg(CATDialog* iParent)
  : CATDlgDialog(iParent, "StormRailDlg", CATDlgWndOK | CATDlgWndCANCEL | CATDlgGridLayout),
    _pDeck(NULL), _pHeight(NULL), _pPitch(NULL), _pEndOffset(NULL), _pClearance(NULL), _pMaxLen(NULL),
    _pOpposite(NULL), _pStep(NULL), _pLog(NULL), _pSkip(NULL), _pReport(NULL)
{
  for (int i = 0; i < 5; i++) _pSel[i] = NULL;
}

StormRailDlg::~StormRailDlg() {}   // 하위 Widget은 Dialog 소멸 시 함께 정리된다

static CATDlgEditor* NewReal(CATDialog* iParent, const char* iName, double iVal, int iRow)
{
  CATDlgLabel*  lb = new CATDlgLabel(iParent, CATString(iName) + "Lb");
  lb->SetGridConstraints(iRow, 0, 1, 1, CATGRID_LEFT);
  CATDlgEditor* ed = new CATDlgEditor(iParent, iName, CATDlgEdtReal);
  ed->SetRealValue(iVal);
  ed->SetVisibleTextWidth(8);
  ed->SetGridConstraints(iRow, 1, 1, 1, CATGRID_4SIDES);
  return ed;
}

void StormRailDlg::Build()
{
  // ---- 생성 조건 -------------------------------------------------------------
  CATDlgFrame* fPar = new CATDlgFrame(this, "ParamFrame", CATDlgGridLayout);
  fPar->SetGridConstraints(0, 0, 1, 1, CATGRID_4SIDES);

  CATDlgLabel* lbDeck = new CATDlgLabel(fPar, "DeckLb");
  lbDeck->SetGridConstraints(0, 0, 1, 1, CATGRID_LEFT);
  _pDeck = new CATDlgCombo(fPar, "Deck", CATDlgCmbEntry);
  const char* decks[] = {"NAV-DK", "A-DK", "B-DK", "C-DK", "D-DK"};
  for (int i = 0; i < 5; i++) _pDeck->SetLine(decks[i]);
  _pDeck->SetSelect(0);
  _pDeck->SetGridConstraints(0, 1, 1, 1, CATGRID_4SIDES);

  StormRail::Params def;
  _pHeight    = NewReal(fPar, "Height",    def.height,       1);
  _pPitch     = NewReal(fPar, "Pitch",     def.bracketPitch, 2);
  _pEndOffset = NewReal(fPar, "EndOffset", def.endOffset,    3);
  _pClearance = NewReal(fPar, "Clearance", def.clearance,    4);
  _pMaxLen    = NewReal(fPar, "MaxLen",    def.maxPieceLen,  5);

  _pOpposite = new CATDlgCheckButton(fPar, "Opposite");
  _pOpposite->SetState(CATDlgCheck);
  _pOpposite->SetGridConstraints(6, 0, 2, 1, CATGRID_LEFT);

  // ---- 선택 진행 상태 ---------------------------------------------------------
  CATDlgFrame* fSel = new CATDlgFrame(this, "SelFrame", CATDlgGridLayout);
  fSel->SetGridConstraints(1, 0, 1, 1, CATGRID_4SIDES);
  _pStep = new CATDlgLabel(fSel, "Step");
  _pStep->SetGridConstraints(0, 0, 2, 1, CATGRID_LEFT);
  const char* rows[] = {"SelFrom", "SelTo", "SelWall", "SelOpp", "SelItems"};
  for (int i = 0; i < 5; i++) {
    CATDlgLabel* t = new CATDlgLabel(fSel, CATString(rows[i]) + "Lb");
    t->SetGridConstraints(i + 1, 0, 1, 1, CATGRID_LEFT);
    _pSel[i] = new CATDlgLabel(fSel, rows[i]);
    _pSel[i]->SetTitle("-");
    _pSel[i]->SetGridConstraints(i + 1, 1, 1, 1, CATGRID_LEFT);
  }
  _pSkip = new CATDlgPushButton(fSel, "Skip");
  _pSkip->SetGridConstraints(6, 0, 1, 1, CATGRID_LEFT);
  _pReport = new CATDlgPushButton(fSel, "Report");
  _pReport->SetGridConstraints(6, 1, 1, 1, CATGRID_LEFT);

  // ---- 작업 이력 -------------------------------------------------------------
  _pLog = new CATDlgSelectorList(this, "Log");
  _pLog->SetVisibleTextWidth(60);
  _pLog->SetVisibleLineCount(8);
  _pLog->SetGridConstraints(2, 0, 1, 1, CATGRID_4SIDES);
}

double StormRailDlg::ReadReal(CATDlgEditor* iEd, double iDefault) const
{
  if (!iEd) return iDefault;
  double v = iEd->GetRealValue();
  return v > 0.0 ? v : iDefault;
}

StormRail::Params StormRailDlg::GetParams() const
{
  StormRail::Params p;
  p.height         = ReadReal(_pHeight,    p.height);
  p.bracketPitch   = ReadReal(_pPitch,     p.bracketPitch);
  p.endOffset      = _pEndOffset ? _pEndOffset->GetRealValue() : p.endOffset;
  p.clearance      = _pClearance ? _pClearance->GetRealValue() : p.clearance;
  p.maxPieceLen    = ReadReal(_pMaxLen,    p.maxPieceLen);
  p.createOpposite = _pOpposite && _pOpposite->GetState() == CATDlgCheck;
  return p;
}

CATUnicodeString StormRailDlg::GetDeck() const
{
  CATUnicodeString s;
  if (_pDeck) _pDeck->GetLine(s, _pDeck->GetSelect());   // [API 확인] Entry 직접 입력값은 GetLine(-1)로 읽는지 확인
  return s.GetLengthInChar() ? s : CATUnicodeString("DECK");
}

void StormRailDlg::SetStep(const CATUnicodeString& iText) { if (_pStep) _pStep->SetTitle(iText); }

void StormRailDlg::SetSelection(int iRow, const CATUnicodeString& iText)
{
  if (iRow >= 0 && iRow < 5 && _pSel[iRow]) _pSel[iRow]->SetTitle(iText);
}

void StormRailDlg::SetLog(const std::vector<std::string>& iLines)
{
  if (!_pLog) return;
  _pLog->ClearLine();
  for (size_t i = 0; i < iLines.size(); i++) {
    CATUnicodeString u; u.BuildFromUTF8(iLines[i].c_str(), iLines[i].size());
    _pLog->SetLine(u);
  }
}
