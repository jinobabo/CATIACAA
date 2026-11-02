// HWOIStairBuilder.h - abstract builder (v01). The planner output is sent only through this interface.
//   - HWOStairBuilderCAA (HWOStairCAA.m) : creates SFD members / panels in CATIA
//   - ConsoleStairBuilder (test/)        : prints the creation plan (dry run)
#ifndef HWOIStairBuilder_H
#define HWOIStairBuilder_H
#include "HWOStairTypes.h"
namespace hwo { namespace stair {

class IStairBuilder {
public:
    virtual ~IStairBuilder() {}
    // Prepare containers. Deletes every object of a previous stair with the same tag
    // (regeneration). oDeleted = number of deleted objects.
    virtual BuildResult Begin(const StairPlan& plan, int& oDeleted) = 0;
    virtual BuildResult CreateMember(const MemberSpec& m) = 0;
    virtual BuildResult CreatePlate(const PlateSpec& p) = 0;
    // commit=false -> roll back everything created since Begin()
    virtual BuildResult End(bool commit) = 0;
};

// plan -> builder (members first, then plates). Stops nothing on a single failure; returns the summary.
BuildSummary BuildStair(const StairPlan& plan, IStairBuilder& builder, bool rollbackOnFailure = false);

}}
#endif
