// HWOSchemeAddin.h - general-workshop add-in (same mechanism as HWOStairGen / HWOOcxImport)
//   CATIAfrGeneralWksAddin [C] REF AfrInterfaces (module CATAfrItf) : CreateCommands / CreateToolbars
#ifndef HWOSchemeAddin_H
#define HWOSchemeAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOSchemeAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOSchemeAddin();
  virtual ~HWOSchemeAddin();
  void              CreateCommands();
  CATCmdContainer * CreateToolbars();
};
#endif
