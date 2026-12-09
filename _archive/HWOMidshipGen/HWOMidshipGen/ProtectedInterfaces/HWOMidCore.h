// =====================================================================
// HWOMidCore.h  -  HWO Midship SFD generator v01 : demo core in C++ (pure C++14)
//   Same functions and results as the demo JS core (test/run_parity.sh compares them).
// =====================================================================
#ifndef HWOMidCore_H
#define HWOMidCore_H

#include "HWOMidTypes.h"

namespace hwo { namespace mid {

extern const char* const MATERIALS[5];       // MS AH32 AH36 AH40 EH47
extern const char* const PROFILES[14];       // demo profile list
double MatK(const std::string& mat);         // 0 if unknown

bool      ParseProf(const std::string& name, Profile& oP);
ProfProps ProfPropsOf(const Profile& p);

std::map<std::string, Scant> AutoScant(const Inputs& inp);   // L based estimate (not class rules)
std::vector<std::string> PresetKeys();                       // bulk tanker container
std::string PresetLabel(const std::string& key);
Inputs Preset(const std::string& key);

Model Build(const Inputs& inp);
Props SectionProps(const Model& m);
AutoSizeResult AutoSize(const Inputs& inp);

// demo number format: toLocaleString('en-US', min = max fraction digits = d)
std::string Fmt(double v, int d = 1);

// exports (same content as the demo "Build plan JSON" / "Scantling CSV"; `generated` is given)
std::string BuildPlanJson(const Model& m, const std::string& generatedIso);
std::string ScantCsv(const Model& m);

// spec text (key=value lines) used by the CAA command for edit mode / last values
std::string InputsToText(const Inputs& inp);
bool        InputsFromText(const std::string& text, Inputs& ioInp);

}} // namespace hwo::mid
#endif
