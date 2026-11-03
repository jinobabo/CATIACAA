// HWOPipeNativeAddin.h (v01) — general-workshop add-in: toolbar "HWO Piping Native"
#ifndef HWOPipeNativeAddin_H
#define HWOPipeNativeAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOPipeNativeAddin : public CATBaseUnknown
{
  CATDeclareClass;
public:
  HWOPipeNativeAddin();
  virtual ~HWOPipeNativeAddin();
  void CreateCommands();
  CATCmdContainer *CreateToolbars();
};
#endif
