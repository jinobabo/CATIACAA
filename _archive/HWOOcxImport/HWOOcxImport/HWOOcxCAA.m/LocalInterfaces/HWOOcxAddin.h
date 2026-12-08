// HWOOcxAddin.h - general-workshop add-in (same mechanism as HWOStairGen / HWOMidshipGen)
//   CATIAfrGeneralWksAddin [C] REF AfrInterfaces (module CATAfrItf) : CreateCommands / CreateToolbars
#ifndef HWOOcxAddin_H
#define HWOOcxAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOOcxAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOOcxAddin();
  virtual ~HWOOcxAddin();
  void              CreateCommands();
  CATCmdContainer * CreateToolbars();
};
#endif
