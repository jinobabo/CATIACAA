#ifndef HWOGeneralAdn_H
#define HWOGeneralAdn_H
//===========================================================================
// HWOGeneralAdn
//   Addin of the General workshop (CATIAfrGeneralWksAddin).
//   Visible in every app: adds the "HWO" section (HWO commands are added here).
//===========================================================================
#include "CATBaseUnknown.h"

class CATCmdContainer;

class HWOGeneralAdn : public CATBaseUnknown
{
  CATDeclareClass;

public:
  HWOGeneralAdn();
  virtual ~HWOGeneralAdn();

  // Creates the command headers
  void CreateCommands();

  // Arranges the commands in the Action Bar
  CATCmdContainer * CreateToolbars();

private:
  HWOGeneralAdn(const HWOGeneralAdn &);
  HWOGeneralAdn & operator = (const HWOGeneralAdn &);
};
#endif
