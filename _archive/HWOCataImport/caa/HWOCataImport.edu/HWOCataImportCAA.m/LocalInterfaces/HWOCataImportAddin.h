// HWOCataImportAddin.h (v03) — general-workshop add-in: toolbar "HWO Catalogue"
#ifndef HWOCataImportAddin_H
#define HWOCataImportAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOCataImportAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOCataImportAddin();
  virtual ~HWOCataImportAddin();
  void CreateCommands();
  CATCmdContainer *CreateToolbars();
};
#endif
