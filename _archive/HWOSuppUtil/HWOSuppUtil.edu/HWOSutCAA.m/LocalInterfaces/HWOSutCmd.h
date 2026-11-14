// HWOSutCmd.h (OUT-225 v01) — command "Support Modify / Utilities" (opens HWOSutDlg)
#ifndef HWOSutCmd_H
#define HWOSutCmd_H
#include "CATCommand.h"
class HWOSutCmd : public CATCommand
{
  CATDeclareClass;
public:
  HWOSutCmd(); virtual ~HWOSutCmd();
  virtual CATStatusChangeRC Activate(CATCommand *, CATNotification *);
};
#endif
