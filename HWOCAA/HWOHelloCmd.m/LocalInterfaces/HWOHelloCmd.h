#ifndef HWOHelloCmd_H
#define HWOHelloCmd_H
//===========================================================================
// HWOHelloCmd
//   One-shot command launched by the "HWOHelloHdr" command header.
//   Shows a modal information box, then destroys itself.
//===========================================================================
#include "CATCommand.h"

class HWOHelloCmd : public CATCommand
{
public:
  HWOHelloCmd();
  virtual ~HWOHelloCmd();

private:
  HWOHelloCmd(const HWOHelloCmd &);
  HWOHelloCmd & operator = (const HWOHelloCmd &);
};
#endif
