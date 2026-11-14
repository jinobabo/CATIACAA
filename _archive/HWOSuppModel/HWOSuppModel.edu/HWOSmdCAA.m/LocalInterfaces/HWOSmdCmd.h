// HWOSmdCmd.h (OUT-224 v01) — commands of the toolbar "HWO Pipe Support"
//   HWOSmdCreateCmd : opens the Support Modeling System dialog (Create / Settings)
//   HWOSmdFollowCmd : "Support Follow" — supports whose pipes / trays moved are re-placed (all, or the selected supports)
#ifndef HWOSmdCmd_H
#define HWOSmdCmd_H
#include "CATCommand.h"
class HWOSmdCreateCmd : public CATCommand
{
  CATDeclareClass;
public:
  HWOSmdCreateCmd(); virtual ~HWOSmdCreateCmd();
  virtual CATStatusChangeRC Activate(CATCommand *, CATNotification *);
};
class HWOSmdFollowCmd : public CATCommand
{
  CATDeclareClass;
public:
  HWOSmdFollowCmd(); virtual ~HWOSmdFollowCmd();
  virtual CATStatusChangeRC Activate(CATCommand *, CATNotification *);
};
#endif
