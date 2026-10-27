#include "StormRailAddin.h"
#include "CATCommandHeader.h"
#include "CATCreateWorkshop.h"

#include "TIE_CATIAfrGeneralWksAddin.h"            // [API 확인]
CATImplementClass(StormRailAddin, Implementation, CATBaseUnknown, CATNull);
TIE_CATIAfrGeneralWksAddin(StormRailAddin);

MacDeclareHeader(StormRailHeader);

StormRailAddin::StormRailAddin() {}
StormRailAddin::~StormRailAddin() {}

void StormRailAddin::CreateCommands()
{
  // HeaderID, 모듈(라이브러리) 이름, Command Class 이름, 인자
  new StormRailHeader("StormRailHdr", "StormRailCmd", "StormRailCmd", (void*)NULL);
}

CATCmdContainer* StormRailAddin::CreateToolbars()
{
  NewAccess(CATCmdContainer, pTlb, StormRailTlb);
  NewAccess(CATCmdStarter,   pStr, StormRailStr);
  SetAccessCommand(pStr, "StormRailHdr");
  SetAccessChild(pTlb, pStr);
  AddToolbarView(pTlb, 1, Right);
  return pTlb;
}
