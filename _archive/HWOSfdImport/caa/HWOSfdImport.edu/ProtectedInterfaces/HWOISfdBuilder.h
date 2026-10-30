// HWOISfdBuilder.h - abstract builder (v03). The planner talks only to this interface.
//   - HWOSfdBuilderCAA (HWOSfdImportCAA.m) : creates real SFD objects in CATIA
//   - ConsoleBuilder  (test/)              : dry-run, prints the creation plan
#ifndef HWOISfdBuilder_H
#define HWOISfdBuilder_H
#include "HWOSfdTypes.h"
namespace hwo {
class ISfdBuilder {
public:
    virtual ~ISfdBuilder() {}
    virtual BuildResult Begin(const ImportOptions& opt) = 0;
    // Resolve the SRS plane (LONG/CROSS/DECK) normal to axis at value.
    //   srsNameHint not empty -> look the plane up by name, offset = value - plane position
    //   empty                 -> builder may resolve by coordinate (SRS coordinate converter)
    // Fails when no SRS plane can be found.
    virtual BuildResult ResolveSrsPlane(char axis, double value, const std::string& srsNameHint, SrsRef& out) = 0;
    // Absolute reference plane (fallback when no SRS plane): axis = value
    virtual BuildResult CreateRefPlane(char axis, double value, SrsRef& out) = 0;
    // Find an existing SFD panel lying on the plane (within tolerance)
    virtual BuildResult FindSupportPanel(const PlaneDef& plane) = 0;
    // Create a temporary support panel on the plane (only if options allow)
    virtual BuildResult CreateSupportPanel(const PlaneDef& plane, double thickness) = 0;
    // Panel + plate. plane.srsId != "" -> SRS plane as support. limitIds: planes from ResolveSrsPlane / CreateRefPlane
    virtual BuildResult CreatePlate(const MemberRecord& m, const PlaneDef& plane, const std::vector<std::string>& limitIds) = 0;
    virtual BuildResult CreateStiffener(const MemberRecord& m, const std::string& supportId, const TraceDef& trace) = 0;
    // commit=false -> roll back everything created since Begin()
    virtual BuildResult End(bool commit) = 0;
};
}
#endif
