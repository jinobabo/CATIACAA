// HWOSectionRules.h — v01
// 18 HWO shapes (Section Standard HWO, AM sbh_prof_ctrl.dat) -> SectionPlan.
// Geometry convention: x = across, y = up from the plate; molded web face on x = 0, plate side on y = 0.
// Section key numbers follow "Naming Section Edges" (CATStrKeyForSection.Key0..25)  [C];
// which key goes on which edge is a proposal to be confirmed with the T/L/I/C figures of that page  [E].
#ifndef HWOSectionRules_H
#define HWOSectionRules_H
#include "HWOSectionTypes.h"
#include <map>

namespace hwo {

struct ShapeInfo { const char* code; const char* title; const char* profileType; PlanLevel level; };

class SectionRules {
public:
    static const std::vector<ShapeInfo>& Shapes();
    static const ShapeInfo* Find(const std::string& code);
    // iRow: one Design Table row (column -> numeric value), iText: string columns (CatalogName, ProfileType, Section size)
    static bool BuildPlan(const std::string& iShape,
                          const std::map<std::string, double>& iRow,
                          const std::map<std::string, std::string>& iText,
                          SectionPlan& oPlan, std::string& oErr);
    // Key table (name -> number), from "Naming Section Edges"  [C]
    static int KeyNo(const std::string& iKeyName);
};

} // namespace hwo
#endif
