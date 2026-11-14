// HWOSrlAddin.h (OUT-223 v01) — general-workshop add-in: toolbar "HWO Support Rule"
#ifndef HWOSrlAddin_H
#define HWOSrlAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOSrlAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOSrlAddin();
  virtual ~HWOSrlAddin();
  void CreateCommands();
  CATCmdContainer *CreateToolbars();
};
#endif
