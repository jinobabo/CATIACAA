// HWOSfdStepImportCmd.cpp  -  v05 (see header)
#include "HWOSfdStepImportCmd.h"
#include "HWOSfdImportCmd.h"              // RunFromParams / ShowText
#include "HWOSfdBrepExtractorCAA.h"
#include "HWOSfdBrepRecognizer.h"
#include "CATCreateExternalObject.h"
#include "CATUnicodeString.h"
#include "CATIAlias.h"                      // ObjectModelerSystem
#include <cctype>
#include <cstdio>
#include <map>
#include <cstdlib>
#include <ctime>
#include <fstream>

CATCreateClass(HWOSfdStepImportCmd);
CATCreateClass(HWOSddStepImportCmd);
CATCreateClass(HWOStepRecognizeCmd);

HWOSfdStepImportCmd::HWOSfdStepImportCmd() : CATCommand(NULL, "HWOSfdStepImportCmd"), _mode("SFD")
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSfdStepImportCmd::HWOSfdStepImportCmd(const char* iMode) : CATCommand(NULL, "HWOSfdStepImportCmd"), _mode(iMode)
{ RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSfdStepImportCmd::~HWOSfdStepImportCmd() {}
HWOSddStepImportCmd::HWOSddStepImportCmd() : HWOSfdStepImportCmd("SDD") {}
HWOSddStepImportCmd::~HWOSddStepImportCmd() {}
HWOStepRecognizeCmd::HWOStepRecognizeCmd() : HWOSfdStepImportCmd("CHECK") {}
HWOStepRecognizeCmd::~HWOStepRecognizeCmd() {}

CATStatusChangeRC HWOSfdStepImportCmd::Activate(CATCommand*, CATNotification*)
{
    std::string title = _mode == "SDD" ? "HWO SDD Import from STEP model"
                      : (_mode == "CHECK" ? "HWO STEP model check" : "HWO SFD Import from STEP model");
    HWOSfdImportCmd::ShowText(title, Run());
    RequestDelayedDestruction();
    return CATStatusChangeRCCompleted;
}

CATStatusChangeRC HWOSfdStepImportCmd::Cancel(CATCommand*, CATNotification*)
{
    RequestDelayedDestruction();
    return CATStatusChangeRCCompleted;
}

static std::string WorkDir()
{
    const char* v = std::getenv("HWO_SFD_WORKDIR");
    if (!v || !*v) v = std::getenv("TEMP");
    if (!v || !*v) v = std::getenv("TMP");
    std::string d = (v && *v) ? v : ".";
    if (!d.empty() && d.back() != '\\' && d.back() != '/') d += "\\";
    return d;
}

static std::string Safe(const std::string& s)
{
    std::string o;
    for (char c : s) o += (std::isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') ? c : '_';
    return o.empty() ? "STEP" : o.substr(0, 60);
}

static void LoadSrsMap(const std::string& path, std::map<std::string, std::string>& m)
{
    std::ifstream in(path.c_str()); std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#' || line.compare(0, 9, "grid_name") == 0) continue;
        size_t c = line.find(','); if (c == std::string::npos) continue;
        std::string a = line.substr(0, c), b = line.substr(c + 1);
        size_t c2 = b.find(','); if (c2 != std::string::npos) b = b.substr(0, c2);
        auto trim = [](std::string s) { while (!s.empty() && s.front() == ' ') s.erase(0, 1); while (!s.empty() && s.back() == ' ') s.pop_back(); return s; };
        m[trim(a)] = trim(b);
    }
}

std::string HWOSfdStepImportCmd::Run()
{
    using namespace hwo;
    // 1. imported STEP root (selected) -> B-Rep
    HWOSfdBrepExtractorCAA ext;
    CATIPLMNavOccurrence_var spRoot; CATUnicodeString msg;
    if (FAILED(ext.GetSelectedRoot(spRoot, msg))) return std::string(msg.ConvertToChar());
    std::vector<BrepSolid> solids;
    ext.Extract(spRoot, solids);
    if (solids.empty())
        return "No solid found under the selected product (" + std::to_string(ext.NbShapes()) + " 3D shapes visited).\n"
               "Check that the STEP import produced solids (not only surfaces).";

    CATIAlias_var spAlias = spRoot;
    std::string rootName = !!spAlias ? std::string(spAlias->GetAlias().ConvertToChar()) : "STEP";
    char info[200];
    std::snprintf(info, sizeof info, "STEP model (imported product): %s\n3D shapes: %d%s", rootName.c_str(), ext.NbShapes(),
                  ext.NbPositionFallback() ? "  (WARNING: some positions not read, see MAPPING_v05 T2)" : "");
    return RecognizeAndBuild(solids, rootName, _mode, info);
}

std::string HWOSfdStepImportCmd::RecognizeAndBuild(std::vector<hwo::BrepSolid>& solids, const std::string& srcName,
                                                   const std::string& mode, const std::string& srcInfo)
{
    using namespace hwo;
    // audit files
    char stamp[32]; std::time_t now = std::time(NULL); std::strftime(stamp, sizeof stamp, "%Y%m%d_%H%M%S", std::localtime(&now));
    std::string work = WorkDir();
    std::string base = work + "HWO_" + Safe(srcName) + "_" + stamp;
    BrepWrite(base + ".brep", solids);

    // recognition (same rules as step_to_sfd_params.py v03)
    RecognizeOptions ro;
    LoadSrsMap(work + "hwo_srs_map.csv", ro.srsMap);
    SfdBrepRecognizer rec(ro);
    rec.Run(solids);
    std::string params = base + "_SFD_Params.csv";
    if (!rec.WriteParamsCsv(params)) return "Cannot write " + params + " (set HWO_SFD_WORKDIR to a writable folder)";
    rec.WriteGridCsv(base + "_SFD_Params_grid.csv");                 // name expected by RunFromParams: <params>_grid.csv

    char head[700];
    std::snprintf(head, sizeof head,
        "%s\nSolids: %d\nRecognized: PLATE %d / STIFFENER %d / REVIEW %d   grid lines: %d%s\n"
        "Files: %s.brep, _SFD_Params.csv, _grid.csv\n\n",
        srcInfo.c_str(), (int)solids.size(),
        rec.CountOf("PLATE"), rec.CountOf("STIFFENER"), rec.CountOf("REVIEW"), (int)rec.Grid().size(),
        ro.srsMap.empty() ? "" : "  (hwo_srs_map.csv applied)", base.c_str());

    // build (or check only) with the v03/v04 planner + builders
    std::string target = mode == "SDD" ? "SDD" : "SFD";
    return std::string(head) + HWOSfdImportCmd::RunFromParams(target, params, mode == "CHECK");
}
