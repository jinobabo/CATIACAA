// HWOMidAddin.h - general-workshop add-in (same mechanism as HWOStairGen / HWOSchemeImport)
//   CATIAfrGeneralWksAddin [C] REF AfrInterfaces (module CATAfrItf) : CreateCommands / CreateToolbars
#ifndef HWOMidAddin_H
#define HWOMidAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOMidAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOMidAddin();
  virtual ~HWOMidAddin();
  void              CreateCommands();
  CATCmdContainer * CreateToolbars();
};
#endif
