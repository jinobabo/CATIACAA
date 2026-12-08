// =====================================================================
// HWOSchemeCmd.h  -  v01 : "AM Hull Scheme -> SFD / SDD" commands
// ---------------------------------------------------------------------
// Pick any *.sch of a block folder. The command reads every *.sch of that folder and, from the configuration folder
// %HWO_SCHEME_CONFIG% (if set; else the scheme folder itself, so the AM source folder can stay untouched):
//   GenTab_FR.csv / GenTab_LP.csv     FR / LP position tables (CSV export of GenTab: PROJ_NO,FR,X_VALUE / LOC,LP,VALUE)  [required]
//   slot_rules.json                   slot shape rules (demo "SDD 사양 내보내기" JSON or its "slotTypes")          [optional]
//   section_map.csv  material_map.csv  slot_map.csv  endcut_map.csv  (key,value)                                     [optional]
//   hwo_scheme_options.txt            key=value: includeAssumed skipApprox openings slots endcuts flanges
//                                     msiThrowToMsiSide invertAnchor tol                                             [optional]
// Modes:  CHECK = resolve + plan only (nothing created) · SFD = UI-active SFD 3D Part · SDD = current SDD assembly
// Output (always): %TEMP%\HWO_Scheme\<block>_report.csv · _buildspec.json · _plan.csv
// =====================================================================
#ifndef HWOSchemeCmd_H
#define HWOSchemeCmd_H
#include "CATCommand.h"
#include <string>
class CATDlgFile;

class HWOSchemeCmd : public CATCommand
{
    CATDeclareClass;
public:
    HWOSchemeCmd();                                   // CHECK
    virtual ~HWOSchemeCmd();
    virtual CATStatusChangeRC Activate(CATCommand* iFromClient, CATNotification* iEvtDat);
    virtual CATStatusChangeRC Cancel(CATCommand* iFromClient, CATNotification* iEvtDat);
    // whole run on a folder (also usable from a batch); returns the text shown to the user
    static std::string RunFolder(const std::string& iFolder, const std::string& iMode);
    static void ShowText(const std::string& iTitle, const std::string& iUtf8Text);
protected:
    explicit HWOSchemeCmd(const char* iMode);         // "CHECK" | "SFD" | "SDD"
    std::string _mode;
private:
    void OnFileOK(CATCommand*, CATNotification*, CATCommandClientData);
    void OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData);
    std::string Title() const;
    CATDlgFile* _pFileDlg;
};

class HWOSchemeSfdCmd : public HWOSchemeCmd { CATDeclareClass; public: HWOSchemeSfdCmd(); virtual ~HWOSchemeSfdCmd(); };
class HWOSchemeSddCmd : public HWOSchemeCmd { CATDeclareClass; public: HWOSchemeSddCmd(); virtual ~HWOSchemeSddCmd(); };
#endif
