// HWOSectionCmd.h — v01
// HWOSectionBuildCmd : pick DT_HWO_<SHAPE>.txt -> fill the UI-active Structure Section part
// HWOSectionCheckCmd : same file -> plan + self-check + SVG preview only (nothing created)
#ifndef HWOSectionCmd_H
#define HWOSectionCmd_H
#include "CATCommand.h"
#include <string>
class CATDlgFile;

class HWOSectionBuildCmd : public CATCommand
{
    CATDeclareClass;
public:
    HWOSectionBuildCmd();
    virtual ~HWOSectionBuildCmd();
    virtual CATStatusChangeRC Activate(CATCommand*, CATNotification*);
    virtual CATStatusChangeRC Cancel(CATCommand*, CATNotification*);
    // shared by both commands; returns the text shown to the user
    static std::string RunFromDesignTable(const std::string& iPath, bool iDryRun);
protected:
    explicit HWOSectionBuildCmd(bool iDryRun);
    bool _dry;
private:
    void OnFileOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData);
    CATDlgFile* _pFileDlg;
};

class HWOSectionCheckCmd : public HWOSectionBuildCmd
{
    CATDeclareClass;
public:
    HWOSectionCheckCmd();
    virtual ~HWOSectionCheckCmd();
};
#endif
