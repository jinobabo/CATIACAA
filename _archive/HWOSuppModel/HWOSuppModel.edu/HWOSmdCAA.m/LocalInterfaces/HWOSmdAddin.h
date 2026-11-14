// HWOSmdAddin.h (OUT-224 v01) — general-workshop add-in: toolbar "HWO Pipe Support"
#ifndef HWOSmdAddin_H
#define HWOSmdAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOSmdAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOSmdAddin(); virtual ~HWOSmdAddin();
  void CreateCommands();
  CATCmdContainer *CreateToolbars();
};
#endif
