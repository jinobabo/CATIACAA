// HWOPidAddin.h (v01) — general-workshop add-in: toolbar "HWO Pipe Install Drawing"
#ifndef HWOPidAddin_H
#define HWOPidAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOPidAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOPidAddin();
  virtual ~HWOPidAddin();
  void CreateCommands();
  CATCmdContainer *CreateToolbars();
};
#endif
