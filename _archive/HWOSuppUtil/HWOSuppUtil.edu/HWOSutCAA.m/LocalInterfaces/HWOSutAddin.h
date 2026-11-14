// HWOSutAddin.h (OUT-225 v01) — toolbar "HWO Support Utility"
#ifndef HWOSutAddin_H
#define HWOSutAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOSutAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOSutAddin(); virtual ~HWOSutAddin();
  void CreateCommands();
  CATCmdContainer *CreateToolbars();
};
#endif
