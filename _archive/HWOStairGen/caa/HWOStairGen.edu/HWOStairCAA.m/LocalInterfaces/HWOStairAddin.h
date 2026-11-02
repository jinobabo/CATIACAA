// HWOStairAddin.h — general-workshop add-in (same mechanism as HWOSfdImport v05.1)
//   CATIAfrGeneralWksAddin [C] REF AfrInterfaces (module CATAfrItf): CreateCommands / CreateToolbars
#ifndef HWOStairAddin_H
#define HWOStairAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOStairAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOStairAddin();
  virtual ~HWOStairAddin();
  void              CreateCommands();
  CATCmdContainer * CreateToolbars();
};
#endif
