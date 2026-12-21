// HWOStairPlanner.h - parameters -> stair geometry (members + plates). Pure C++.
#ifndef HWOStairPlanner_H
#define HWOStairPlanner_H
#include "HWOStairTypes.h"
namespace hwo { namespace stair {

class StairPlanner {
public:
    // validate + compute. Never throws. plan.errors not empty -> do not build.
    static StairPlan Plan(const StairParams& p);

    // "key=value;key=value" text (stored with the stair in CATIA and in the side file)
    static std::string ToSpecText(const StairParams& p);
    // reads the keys it knows, keeps defaults for the others. returns number of keys read
    static int FromSpecText(const std::string& text, StairParams& ioP);

    // one line summary for the dialog
    static std::string Summary(const StairPlan& plan);
};

// AVEVA section name -> CATIA section name / anchor (file "hwo_stair_sections.csv", optional)
//   csv : aveva_name,catia_name   (lines starting with # ignored)
class StairSectionMap {
public:
    bool Load(const std::string& path, std::string& oMsg);
    std::string Catia(const std::string& aveva) const;   // unknown -> aveva name unchanged
    int Size() const { return (int)_a.size(); }
private:
    std::vector<std::string> _a, _c;
};

}}
#endif
