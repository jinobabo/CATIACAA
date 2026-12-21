// =====================================================================
// HWOMidFiles.h  -  v01 : side files of the midship command (pure C++14)
//   Work folder   %HWO_MID_WORKDIR%  (else %TEMP% / %TMP%, else current folder)
//     HWO_MID_<tag>.txt              inputs of the last OK / Apply for this tag (edit mode)
//     HWO_MID_last.txt               inputs of the last run (start values of a new run)
//     HWO_MID_<tag>_buildplan.json   demo "Build plan JSON" (same schema)
//     HWO_MID_<tag>_scantling.csv    demo "Scantling CSV"
//     HWO_MID_<tag>_plan.csv         CATIA creation plan (one line per request)
//     HWO_MID_<tag>_report.txt       result of the last run
//   Config folder %HWO_MID_CONFIG%   (else the work folder)
//     hwo_mid_options.txt            PlanOptions (key=value)
//     hwo_mid_section_map.csv        demo profile , CATIA section name
//     hwo_mid_material_map.csv       demo grade   , CATIA material name
// =====================================================================
#ifndef HWOMidFiles_H
#define HWOMidFiles_H

#include "HWOMidPlanner.h"

namespace hwo { namespace mid {

std::string WorkDir();
std::string ConfigDir();
bool ReadTextFile(const std::string& path, std::string& oText);
bool WriteTextFile(const std::string& path, const std::string& text);

bool ReadSpec(const std::string& tag, Inputs& ioInp);          // HWO_MID_<tag>.txt
bool WriteSpec(const std::string& tag, const Inputs& inp);

// options + maps from the config folder; returns a one-line description of what was loaded
std::string LoadConfig(PlanOptions& ioOpt);

// writes the 4 output files, returns the folder
std::string WriteOutputs(const Model& m, const MidPlan& p, const std::string& report, const std::string& isoTime);

}} // namespace hwo::mid
#endif
