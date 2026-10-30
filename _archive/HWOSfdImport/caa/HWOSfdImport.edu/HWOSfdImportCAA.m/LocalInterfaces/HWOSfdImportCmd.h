// HWOSfdImportCmd.h - interactive command: pick parameter CSV, run import, show report
// v04: target model SFD (this class) or SDD (HWOSddImportCmd)
// v05: RunFromParams() is shared with the STEP-model commands (HWOSfdStepImportCmd)
#ifndef HWOSfdImportCmd_H
#define HWOSfdImportCmd_H
#include "CATCommand.h"
#include <string>
class CATDlgFile;

class HWOSfdImportCmd : public CATCommand
{
    CATDeclareClass;
public:
    HWOSfdImportCmd();
    virtual ~HWOSfdImportCmd();
protected:
    explicit HWOSfdImportCmd(const char* iTarget);   // "SFD" | "SDD"
    std::string _target;
public:
    virtual CATStatusChangeRC Activate(CATCommand* iFromClient, CATNotification* iEvtDat);
    virtual CATStatusChangeRC Cancel(CATCommand* iFromClient, CATNotification* iEvtDat);
    // v05: params CSV (+ <params>_grid.csv) -> planner -> SFD / SDD builder. Returns the result text.
    static std::string RunFromParams(const std::string& iTarget, const std::string& iParamPath, bool iDryRun);
    static void ShowText(const std::string& iTitle, const std::string& iText);
private:
    void OnFileOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData);
    void RunImport(const char* paramPath);
    CATDlgFile* _pFileDlg;
};

// v04: same command, SDD target (one product per plate / stiffener)
class HWOSddImportCmd : public HWOSfdImportCmd
{
    CATDeclareClass;
public:
    HWOSddImportCmd();
    virtual ~HWOSddImportCmd();
};
#endif
