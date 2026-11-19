// HWOSchemeAddin.h - v01 : general-workshop add-in (toolbar "HWO AM Scheme")   [C] CATIAfrGeneralWksAddin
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
    void CreateCommands();
    CATCmdContainer* CreateToolbars();
};
#endif
