// HWOOcxCheck.h - OCX model checks (references, geometry, thickness, area / weight consistency, openings, library)
//   and report files. Pure C++14. Rule list with codes: README 4절.
#ifndef HWOOcxCheck_H
#define HWOOcxCheck_H
#include "HWOOcxModel.h"
#include <map>
#include <string>
#include <vector>

namespace hwo { namespace ocx {

struct CheckOptions {
    double closeTol;        // mm  : contour start-end gap
    double planarTol;       // mm  : max distance of contour points to the best-fit plane (flat / curved plate)
    double straightTol;     // mm  : stiffener trace -> straight
    double areaTol;         // -   : |(outer - openings) - NetArea| / NetArea
    double weightTol;       // -   : |NetArea * t * density - DryWeight| / DryWeight
    double density;         // kg/m3
    double holePlaneTol;    // mm  : opening origin to plate plane
    double thkMin, thkMax;  // mm
    CheckOptions() : closeTol(1.0), planarTol(5.0), straightTol(1.0), areaTol(0.05), weightTol(0.05), density(7850.0),
                     holePlaneTol(60.0), thkMin(4.0), thkMax(60.0) {}
};
// "key = value" lines, '#' comments. Unknown keys -> err (non fatal).
void LoadOptions(const std::string& text, CheckOptions& o, std::string& err);

enum Sev { kInfo = 0, kWarn = 1, kError = 2 };
const char* SevName(Sev s);           // "INFO" "WARN" "ERROR"

struct Issue { Sev sev; std::string code, object, msg; long line; int obj; };   // obj = index in OcxModel::objs or -1

struct ObjResult {
    Sev status;                       // worst issue on this object (kInfo when none)
    std::string target;               // proposed 3DEXPERIENCE object (v02 planner) - Assumption
    bool flat, straight;
    double planarDev;                 // mm
    double outerArea, holeArea;       // m2 (plates)
    int holes;                        // openings placed on this plate
    int hostPlate;                    // holes: plate index the opening lies on, -1 = none
    ObjResult() : status(kInfo), flat(true), straight(true), planarDev(0), outerArea(-1), holeArea(0), holes(0), hostPlate(-1) {}
};

struct CheckResult {
    std::vector<Issue> issues;
    std::vector<ObjResult> obj;                   // parallel to OcxModel::objs
    std::map<std::string, int> codeCount;
    int nErr, nWarn, nInfo;
    bool fatal;                                   // XML / root error: nothing else checked
    CheckResult() : nErr(0), nWarn(0), nInfo(0), fatal(false) {}
};

CheckResult CheckModel(const OcxModel& m, const CheckOptions& o);

// report files (UTF-8; CSV with BOM for Excel)
std::string ReportText(const OcxModel& m, const CheckResult& r, const CheckOptions& o);
std::string ObjectsCsv(const OcxModel& m, const CheckResult& r);
std::string IssuesCsv(const OcxModel& m, const CheckResult& r);
std::string PanelsCsv(const OcxModel& m, const CheckResult& r);

// geometry helpers (also used by the v02 planner)
double HoleAreaM2(const OcxHoleDef& h);          // parametric holes; -1 for free contours
bool   IsParametricHole(const OcxHoleDef& h);

} }
#endif
