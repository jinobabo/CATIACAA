// ============================================================================
// StormRailCmd.cpp  —  OUT-120 Storm Rail 생성 Command (CATStateCommand)
// ============================================================================
#include "StormRailCmd.h"
#include "StormRailDlg.h"
#include "StormRailModeler.h"
#include "StormRailAlgo.h"
#include "StormRailSession.h"

#include "CATDialogAgent.h"
#include "CATDlgPushButton.h"
#include "CATPathElementAgent.h"
#include "CATPathElement.h"
#include "CATApplicationFrame.h"
#include "CATCreateExternalObject.h"
#include "CATUnicodeString.h"
#include "CATMsgCatalog.h"

#include <cstdio>

CATCreateClass(StormRailCmd);

StormRailCmd::StormRailCmd()
  : CATStateCommand("StormRailCmd", CATDlgEngOneShot, CATCommandModeExclusive),
    _pFromAgent(NULL), _pToAgent(NULL), _pWallAgent(NULL), _pOppAgent(NULL), _pItemAgent(NULL),
    _pSkipAgent(NULL), _pSkip2Agent(NULL), _pOkAgent(NULL), _pCancelAgent(NULL), _pReportAgent(NULL),
    _pDlg(NULL), _hasOpp(0), _pContext(NULL)
{
}

StormRailCmd::~StormRailCmd()
{
  CATDialogAgent* agents[] = {_pFromAgent, _pToAgent, _pWallAgent, _pOppAgent, _pItemAgent,
                              _pSkipAgent, _pSkip2Agent, _pOkAgent, _pCancelAgent, _pReportAgent};
  for (int i = 0; i < 10; i++) if (agents[i]) agents[i]->RequestDelayedDestruction();
  if (_pDlg) _pDlg->RequestDelayedDestruction();
  if (_pContext) _pContext->Release();
}

static CATPathElementAgent* NewPicker(const char* iName, const char* iType, int iMulti)
{
  CATPathElementAgent* a = new CATPathElementAgent(iName);
  a->AddElementType(iType);   // [API 확인] 3DEXPERIENCE 선택 Filter 타입 (Point / Planar Face / Product)
  CATDlgEngBehavior b = CATDlgEngWithPrevaluation | CATDlgEngWithCSO | CATDlgEngOneShot;
  if (iMulti) b = CATDlgEngWithPrevaluation | CATDlgEngMultiAcquisition | CATDlgEngWithCSO;
  a->SetBehavior(b);
  return a;
}

void StormRailCmd::BuildGraph()
{
  // ---- Dialog -------------------------------------------------------------
  CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
  _pDlg = new StormRailDlg(pFrame ? pFrame->GetMainWindow() : NULL);
  _pDlg->Build();
  _pDlg->SetVisibility(CATDlgShow);

  // ---- 선택 Agent -----------------------------------------------------------
  //  [API 확인] Filter 타입 이름. V5 의 "CATIMeasurablePoint" / "CATIMeasurablePlane" 대신
  //  3DEXPERIENCE 에서 권장하는 Interface(예: CATIMmiUseGeometricalElement + Topology 필터)로 교체 가능.
  _pFromAgent = NewPicker("FromAgent", "CATIMeasurablePoint", 0);
  _pToAgent   = NewPicker("ToAgent",   "CATIMeasurablePoint", 0);
  _pWallAgent = NewPicker("WallAgent", "CATIMeasurablePlane", 0);
  _pOppAgent  = NewPicker("OppAgent",  "CATIMeasurablePlane", 0);
  _pItemAgent = NewPicker("ItemAgent", "CATIMmiUseGeometricalElement", 1);

  // ---- Dialog Agent ---------------------------------------------------------
  _pOkAgent = new CATDialogAgent("OkAgent");
  _pOkAgent->AcceptOnNotify(_pDlg, _pDlg->GetDiaOKNotification());
  _pCancelAgent = new CATDialogAgent("CancelAgent");
  _pCancelAgent->AcceptOnNotify(_pDlg, _pDlg->GetWindCloseNotification());
  _pCancelAgent->AcceptOnNotify(_pDlg, _pDlg->GetDiaCANCELNotification());
  _pSkipAgent = new CATDialogAgent("SkipAgent");
  _pSkipAgent->AcceptOnNotify(_pDlg->GetSkipButton(), _pDlg->GetSkipButton()->GetPushBActivateNotification());
  _pSkip2Agent = new CATDialogAgent("Skip2Agent");
  _pSkip2Agent->AcceptOnNotify(_pDlg->GetSkipButton(), _pDlg->GetSkipButton()->GetPushBActivateNotification());
  _pReportAgent = new CATDialogAgent("ReportAgent");
  _pReportAgent->AcceptOnNotify(_pDlg->GetReportButton(), _pDlg->GetReportButton()->GetPushBActivateNotification());

  // ---- State ----------------------------------------------------------------
  CATDialogState* stFrom = GetInitialState("stFrom");
  stFrom->AddDialogAgent(_pFromAgent);
  CATDialogState* stTo   = AddDialogState("stTo");
  stTo->AddDialogAgent(_pToAgent);
  CATDialogState* stWall = AddDialogState("stWall");
  stWall->AddDialogAgent(_pWallAgent);
  CATDialogState* stOpp  = AddDialogState("stOpp");
  stOpp->AddDialogAgent(_pOppAgent);
  stOpp->AddDialogAgent(_pSkipAgent);
  CATDialogState* stItem = AddDialogState("stItem");
  stItem->AddDialogAgent(_pItemAgent);
  stItem->AddDialogAgent(_pOkAgent);
  stItem->AddDialogAgent(_pSkip2Agent);
  stItem->AddDialogAgent(_pReportAgent);

  // 모든 State 에서 Cancel 가능
  CATDialogState* all[] = {stFrom, stTo, stWall, stOpp, stItem};
  for (int i = 0; i < 5; i++) all[i]->AddDialogAgent(_pCancelAgent);

  AddTransition(stFrom, stTo,   IsOutputSetCondition(_pFromAgent), Action((ActionMethod)&StormRailCmd::OnFrom));
  AddTransition(stTo,   stWall, IsOutputSetCondition(_pToAgent),   Action((ActionMethod)&StormRailCmd::OnTo));
  AddTransition(stWall, stOpp,  IsOutputSetCondition(_pWallAgent), Action((ActionMethod)&StormRailCmd::OnWall));
  AddTransition(stOpp,  stItem, IsOutputSetCondition(_pOppAgent),  Action((ActionMethod)&StormRailCmd::OnOpp));
  AddTransition(stOpp,  stItem, IsOutputSetCondition(_pSkipAgent), Action((ActionMethod)&StormRailCmd::OnSkip));
  AddTransition(stItem, stItem, IsOutputSetCondition(_pItemAgent), Action((ActionMethod)&StormRailCmd::OnItem));
  AddTransition(stItem, stItem, IsOutputSetCondition(_pReportAgent), Action((ActionMethod)&StormRailCmd::OnReport));
  AddTransition(stItem, NULL,   IsOutputSetCondition(_pOkAgent),   Action((ActionMethod)&StormRailCmd::OnOk));
  AddTransition(stItem, NULL,   IsOutputSetCondition(_pSkip2Agent),Action((ActionMethod)&StormRailCmd::OnOk));
  for (int i = 0; i < 5; i++)
    AddTransition(all[i], NULL, IsOutputSetCondition(_pCancelAgent), Action((ActionMethod)&StormRailCmd::OnCancel));

  _pDlg->SetStep("1) From Point 를 선택하세요");
}

CATStatusChangeRC StormRailCmd::Activate(CATCommand*, CATNotification*)
{ if (_pDlg) _pDlg->SetVisibility(CATDlgShow); return CATStatusChangeRCCompleted; }
CATStatusChangeRC StormRailCmd::Desactivate(CATCommand*, CATNotification*)
{ if (_pDlg) _pDlg->SetVisibility(CATDlgHide); return CATStatusChangeRCCompleted; }
CATStatusChangeRC StormRailCmd::Cancel(CATCommand*, CATNotification*)
{ if (_pDlg) _pDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }

// ---------------------------------------------------------------------------
static CATUnicodeString Coord(const CATMathPoint& p)
{ char b[96]; std::snprintf(b, sizeof(b), "%.0f, %.0f, %.0f", p.GetX(), p.GetY(), p.GetZ()); return CATUnicodeString(b); }

CATBoolean StormRailCmd::OnFrom(void*)
{
  StormRailModeler m;
  CATPathElement* path = _pFromAgent->GetValue();
  if (FAILED(m.GetPoint(path, _from))) { _pFromAgent->InitializeAcquisition(); return FALSE; }
  // Rail 을 넣을 Context = 선택 Path 의 Root Product  [API 확인] 별도 선택으로 받을지 결정
  if (path) { _pContext = path; _pContext->AddRef(); }
  _pDlg->SetSelection(0, Coord(_from));
  _pDlg->SetStep("2) To Point 를 선택하세요");
  return TRUE;
}

CATBoolean StormRailCmd::OnTo(void*)
{
  StormRailModeler m;
  if (FAILED(m.GetPoint(_pToAgent->GetValue(), _to))) { _pToAgent->InitializeAcquisition(); return FALSE; }
  _pDlg->SetSelection(1, Coord(_to));
  _pDlg->SetStep("3) Storm Rail 을 붙일 벽면(평면 Face)을 선택하세요");
  return TRUE;
}

CATBoolean StormRailCmd::OnWall(void*)
{
  StormRailModeler m;
  if (FAILED(m.GetPlane(_pWallAgent->GetValue(), _wall))) { _pWallAgent->InitializeAcquisition(); return FALSE; }
  _pDlg->SetSelection(2, "OK");
  _pDlg->SetStep("반대 면을 선택하거나 [건너뛰기]를 누르세요");
  return TRUE;
}

CATBoolean StormRailCmd::OnOpp(void*)
{
  StormRailModeler m;
  if (FAILED(m.GetPlane(_pOppAgent->GetValue(), _opp))) { _pOppAgent->InitializeAcquisition(); return FALSE; }
  _hasOpp = 1;
  _pDlg->SetSelection(3, "OK");
  _pDlg->SetStep("4) 간섭 Item(Door 등)을 선택하고 [확인]을 누르세요");
  return TRUE;
}

CATBoolean StormRailCmd::OnSkip(void*)
{
  _hasOpp = 0;
  _pDlg->SetSelection(3, "-");
  _pDlg->SetStep("4) 간섭 Item(Door 등)을 선택하고 [확인]을 누르세요");
  return TRUE;
}

CATBoolean StormRailCmd::OnItem(void*)
{
  StormRailModeler m;
  CATPathElement* path = _pItemAgent->GetValue();
  CATMathPoint mn, mx;
  if (SUCCEEDED(m.GetBox(path, mn, mx))) {
    char id[32]; std::snprintf(id, sizeof(id), "ITEM-%02d", (int)_itemId.size() + 1);  // [API 확인] 실제 객체 이름으로 교체
    _itemId.push_back(id); _itemMin.push_back(mn); _itemMax.push_back(mx);
    char b[32]; std::snprintf(b, sizeof(b), "%d 개", (int)_itemId.size());
    _pDlg->SetSelection(4, b);
  }
  _pItemAgent->InitializeAcquisition();
  return TRUE;
}

CATBoolean StormRailCmd::OnOk(void*)
{
  StormRailModeler m;
  StormRailFrame   f;
  double s0 = 0., s1 = 0.;
  const double bottomZ = _from.GetZ() - 0.;   // [가정] From 점을 Bottom(Deck 상면) 위에 찍는다고 보고 높이 0 기준
  if (FAILED(m.BuildFrame(_from, _to, _wall, _hasOpp ? &_opp : NULL, bottomZ, f, s0, s1))) {
    _pDlg->SetStep("벽면 / From / To 조합이 올바르지 않습니다. 다시 선택하세요");
    return FALSE;
  }

  std::vector<StormRail::Obstacle> obs;
  for (size_t i = 0; i < _itemId.size(); i++) obs.push_back(m.ToObstacle(_itemId[i].c_str(), _itemMin[i], _itemMax[i], f));

  StormRail::Params p = _pDlg->GetParams();
  if (!_hasOpp) p.createOpposite = false;

  CATUnicodeString deck = _pDlg->GetDeck();
  std::string deckStr = deck.ConvertToChar();
  std::string prefix  = "SR-" + deckStr.substr(0, deckStr.find("-DK"));
  int& seq = StormRailSession::Get().Seq(deckStr);

  StormRail::Result r = StormRail::Compute(p, s0, s1, obs, prefix, seq);
  if (r.ok) {
    int made = 0;
    for (size_t i = 0; i < r.pieces.size(); i++)
      if (SUCCEEDED(m.CreatePiece(_pContext, r.pieces[i], f, p))) made++;
    char b[96]; std::snprintf(b, sizeof(b), "MAKE  %d / %d Piece 생성", made, (int)r.pieces.size());
    r.log.push_back(b);
    StormRailSession::Get().Add(deckStr, r);
  }
  _pDlg->SetLog(r.log);
  return TRUE;
}

CATBoolean StormRailCmd::OnReport(void*)
{
  std::string path;
  HRESULT rc = StormRailSession::Get().ExportTsv(path);
  std::vector<std::string> l;
  l.push_back(SUCCEEDED(rc) ? ("REPORT " + path) : std::string("REPORT 저장 실패"));
  _pDlg->SetLog(l);
  _pReportAgent->InitializeAcquisition();
  return TRUE;
}

CATBoolean StormRailCmd::OnCancel(void*)
{
  if (_pDlg) _pDlg->SetVisibility(CATDlgHide);
  return TRUE;
}
