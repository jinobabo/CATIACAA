// HWOSfdImportAddin.h — v02
// Add-in on the general workshop (available in every app, incl. Structure Functional Design)
//   CATIAfrGeneralWksAddin  [C] REF AfrInterfaces (module CATAfrItf, "you can freely reimplement")
//   methods inherited from CATIWorkbenchAddin : CreateCommands / CreateToolbars  [C]
// SFD-specific add-in interface is not published in this CAA doc set -> general add-in used (README §5-10).
#ifndef HWOSfdImportAddin_H
#define HWOSfdImportAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;

class HWOSfdImportAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOSfdImportAddin();
  virtual ~HWOSfdImportAddin();
  void              CreateCommands();
  CATCmdContainer * CreateToolbars();
private:
  HWOSfdImportAddin(const HWOSfdImportAddin &);
  HWOSfdImportAddin & operator=(const HWOSfdImportAddin &);
};
#endif
