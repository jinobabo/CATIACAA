// HWOOcxSfdBuilder.h - executes an SfdPlan (HWOOcxPlan.h) in the UI-active SFD 3D part (v02: plates)
//   tree :  <Part>
//             HWO_OCX_<vessel>            geometrical set : SFD panels (if accepted as destination [E], else under the part)
//               HWO_OCX_<vessel>_REF      support planes (shared) + one contour sketch per plate
#ifndef HWOOcxSfdBuilder_H
#define HWOOcxSfdBuilder_H
#include "HWOOcxPlan.h"
#include <string>
#include <vector>

struct HWOOcxPlateResult { std::string sfdName, ocxName, status, step, msg; int openingsOk, openingsFail;   // v05
                           HWOOcxPlateResult() : openingsOk(0), openingsFail(0) {} };   // status OK / WARN / FAIL

class HWOOcxSfdBuilder
{
public:
    // limitMode "contour" (one sketch per plate, default) or "planes" (one plane per edge, convex plates only)
    // returns "" when the part could be initialised, else the reason; oResults one line per planned plate
    static std::string Execute(const hwo::ocx::SfdPlan& plan, const hwo::ocx::SfdOptions& opt, const std::string& limitMode,
                               bool deletePrevious, std::vector<HWOOcxPlateResult>& oResults, int& oDeleted);
    static std::string ResultCsv(const hwo::ocx::SfdPlan& plan, const std::vector<HWOOcxPlateResult>& r);
    static bool ActivePartOk(std::string& oMsg);            // SFD 3D part UI-active?
};
#endif
