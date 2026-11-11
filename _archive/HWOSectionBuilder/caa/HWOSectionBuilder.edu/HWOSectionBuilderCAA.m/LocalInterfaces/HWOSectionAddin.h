// HWOSectionAddin.h — v01 : general-workshop add-in (pattern of HWOSfdImportAddin v05)  [C] CATIAfrGeneralWksAddin
#ifndef HWOSectionAddin_H
#define HWOSectionAddin_H
#include "CATBaseUnknown.h"
class CATCmdContainer;
class HWOSectionAddin : public CATBaseUnknown
{
    CATDeclareClass;
public:
    HWOSectionAddin();
    virtual ~HWOSectionAddin();
    void              CreateCommands();
    CATCmdContainer * CreateToolbars();
private:
    HWOSectionAddin(const HWOSectionAddin&);
    HWOSectionAddin& operator=(const HWOSectionAddin&);
};
#endif
