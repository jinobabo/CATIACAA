// ============================================================================
// StormRailAddin.h  —  Toolbar 에 Storm Rail 명령 추가
//   [API 확인] 대상 Workbench 의 Addin Interface 로 바꿔 붙인다.
//   예) 선실/의장 App 의 Workbench Addin Interface. 아래는 범용 CATIAfrGeneralWksAddin 예시.
// ============================================================================
#ifndef StormRailAddin_H
#define StormRailAddin_H

#include "CATBaseUnknown.h"
class CATCmdContainer;

class StormRailAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  StormRailAddin();
  virtual ~StormRailAddin();
  void              CreateCommands();
  CATCmdContainer*  CreateToolbars();
};
#endif
