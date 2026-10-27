// ============================================================================
// StormRailCmd.h  —  OUT-120 Storm Rail 생성 Command
//
// 흐름 (HWO 원문 p1 순서):
//   1) From Point  →  2) To Point  →  3) 벽면(Face)  →  (반대 면 Face, 생략 가능)
//   →  4) 간섭 Item 다중 선택(생략 가능)  →  OK : 계산 · 생성 · Report 누적
// ============================================================================
#ifndef StormRailCmd_H
#define StormRailCmd_H

#include "CATStateCommand.h"
#include "CATMathPoint.h"
#include "CATMathPlane.h"
#include "StormRailTypes.h"
#include <vector>

class CATPathElementAgent;
class CATDialogAgent;
class CATPathElement;
class StormRailDlg;

class StormRailCmd : public CATStateCommand
{
  CmdDeclareResource(StormRailCmd, CATStateCommand)
public:
  StormRailCmd();
  virtual ~StormRailCmd();

  virtual void              BuildGraph();
  virtual CATStatusChangeRC Activate   (CATCommand* iFrom, CATNotification* iNotif);
  virtual CATStatusChangeRC Desactivate(CATCommand* iFrom, CATNotification* iNotif);
  virtual CATStatusChangeRC Cancel     (CATCommand* iFrom, CATNotification* iNotif);

private:
  CATBoolean OnFrom (void* iData);
  CATBoolean OnTo   (void* iData);
  CATBoolean OnWall (void* iData);
  CATBoolean OnOpp  (void* iData);
  CATBoolean OnItem (void* iData);
  CATBoolean OnSkip (void* iData);
  CATBoolean OnOk   (void* iData);
  CATBoolean OnCancel(void* iData);
  CATBoolean OnReport(void* iData);

  CATPathElementAgent* _pFromAgent;
  CATPathElementAgent* _pToAgent;
  CATPathElementAgent* _pWallAgent;
  CATPathElementAgent* _pOppAgent;
  CATPathElementAgent* _pItemAgent;
  CATDialogAgent*      _pSkipAgent;
  CATDialogAgent*      _pSkip2Agent;
  CATDialogAgent*      _pOkAgent;
  CATDialogAgent*      _pCancelAgent;
  CATDialogAgent*      _pReportAgent;
  StormRailDlg*        _pDlg;

  CATMathPoint  _from, _to;
  CATMathPlane  _wall, _opp;
  int           _hasOpp;
  CATPathElement* _pContext;              // Rail 을 생성할 Product (From 선택 Path 의 상위)
  std::vector<StormRail::Obstacle> _items; // 아직 Frame 이 없으므로 Box 만 보관 후 OK 시 변환
  std::vector<CATMathPoint> _itemMin, _itemMax;
  std::vector<std::string>  _itemId;
};
#endif
