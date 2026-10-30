// =====================================================================
// HWOSfdStepFileCmd.h  -  v05 : "Import SFD/SDD from STEP file" (one click, no native import)
// ---------------------------------------------------------------------
// File dialog (*.stp / *.step) -> hwo::SfdStepReader (C++ port of the v03 Python STEP reader)
// -> HWOSfdStepImportCmd::RecognizeAndBuild (recognizer + v03/v04 planner + SFD / SDD builder).
// Scope = what the reader reads: planar faces, straight / circular edges, cylindrical fillets,
// assembly placements. Curved shell plates (B-spline) -> use "from STEP model" (CATIA B-Rep).
// Modes: "SFD" (UI-active SFD part) | "SDD" (current SDD assembly) | "CHECK" (recognize + plan only).
// =====================================================================
#ifndef HWOSfdStepFileCmd_H
#define HWOSfdStepFileCmd_H
#include "CATCommand.h"
#include <string>
class CATDlgFile;

class HWOSfdStepFileCmd : public CATCommand
{
    CATDeclareClass;
public:
    HWOSfdStepFileCmd();                            // SFD
    virtual ~HWOSfdStepFileCmd();
    virtual CATStatusChangeRC Activate(CATCommand* iFromClient, CATNotification* iEvtDat);
    virtual CATStatusChangeRC Cancel(CATCommand* iFromClient, CATNotification* iEvtDat);
    static std::string RunFile(const std::string& iStepPath, const std::string& iMode);
protected:
    explicit HWOSfdStepFileCmd(const char* iMode);  // "SFD" | "SDD" | "CHECK"
    std::string _mode;
private:
    void OnFileOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData);
    std::string Title() const;
    CATDlgFile* _pFileDlg;
};

class HWOSddStepFileCmd : public HWOSfdStepFileCmd
{
    CATDeclareClass;
public:
    HWOSddStepFileCmd();
    virtual ~HWOSddStepFileCmd();
};

class HWOStepFileCheckCmd : public HWOSfdStepFileCmd
{
    CATDeclareClass;
public:
    HWOStepFileCheckCmd();
    virtual ~HWOStepFileCheckCmd();
};
#endif
