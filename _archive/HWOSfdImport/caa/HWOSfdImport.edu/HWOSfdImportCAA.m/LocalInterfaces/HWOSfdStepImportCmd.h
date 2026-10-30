// =====================================================================
// HWOSfdStepImportCmd.h  -  v05 : "Import SFD/SDD from STEP model" (option C)
// ---------------------------------------------------------------------
// Precondition (standard 3DEXPERIENCE, no CAA): the STEP file is imported with
// the native STEP import and the resulting physical product is inserted in the
// session. The user selects that imported root product in the tree, then:
//   1. HWOSfdBrepExtractorCAA   : product tree -> CATBody volumes -> hwo::BrepSolid
//   2. hwo::SfdBrepRecognizer   : solids -> PLATE / FB / L / T / HP / REVIEW rows + grid
//   3. audit files in the work folder (<work>/HWO_<root>_<time>.brep / _SFD_Params.csv / _grid.csv)
//   4. HWOSfdImportCmd::RunFromParams : same planner + builders as v03/v04 (SFD or SDD)
// Work folder : %HWO_SFD_WORKDIR%, else %TEMP%. Optional <work>/hwo_srs_map.csv (grid_name,srs_name).
// Mode "CHECK" recognizes and plans only (dry-run): nothing is created in the model.
// =====================================================================
#ifndef HWOSfdStepImportCmd_H
#define HWOSfdStepImportCmd_H
#include "CATCommand.h"
#include "HWOSfdBrepTypes.h"
#include <string>
#include <vector>

class HWOSfdStepImportCmd : public CATCommand
{
    CATDeclareClass;
public:
    HWOSfdStepImportCmd();                          // SFD
    virtual ~HWOSfdStepImportCmd();
    virtual CATStatusChangeRC Activate(CATCommand* iFromClient, CATNotification* iEvtDat);
    virtual CATStatusChangeRC Cancel(CATCommand* iFromClient, CATNotification* iEvtDat);
    // shared with HWOSfdStepFileCmd: solids -> audit files -> recognizer -> RunFromParams. Returns the result text.
    static std::string RecognizeAndBuild(std::vector<hwo::BrepSolid>& ioSolids, const std::string& iSourceName,
                                         const std::string& iMode, const std::string& iSourceInfo);
protected:
    explicit HWOSfdStepImportCmd(const char* iMode); // "SFD" | "SDD" | "CHECK"
    std::string _mode;
private:
    std::string Run();
};

class HWOSddStepImportCmd : public HWOSfdStepImportCmd
{
    CATDeclareClass;
public:
    HWOSddStepImportCmd();
    virtual ~HWOSddStepImportCmd();
};

class HWOStepRecognizeCmd : public HWOSfdStepImportCmd
{
    CATDeclareClass;
public:
    HWOStepRecognizeCmd();
    virtual ~HWOStepRecognizeCmd();
};
#endif
