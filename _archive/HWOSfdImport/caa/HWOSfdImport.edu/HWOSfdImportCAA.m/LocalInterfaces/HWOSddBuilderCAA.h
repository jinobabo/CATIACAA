// HWOSddBuilderCAA.h (v04) - ISfdBuilder implementation producing SDD products (HWOSddApiBridge)
//   Same planner, same CSV: only the target changes (ImportOptions::targetModel = "SDD").
#ifndef HWOSddBuilderCAA_H
#define HWOSddBuilderCAA_H
#include "HWOISfdBuilder.h"
#include "HWOSddApiBridge.h"
#include <map>
#include <string>

class HWOSddBuilderCAA : public hwo::ISfdBuilder
{
public:
    // iRoot = NULL_var -> root product of the current editor (interactive); batch passes the opened root
    explicit HWOSddBuilderCAA(const CATIPLMNavOccurrence_var& iRoot = NULL_var) : root_(iRoot) {}
    hwo::BuildResult Begin(const hwo::ImportOptions& opt) override;
    hwo::BuildResult ResolveSrsPlane(char axis, double value, const std::string& srsNameHint, hwo::SrsRef& out) override;
    hwo::BuildResult CreateRefPlane(char axis, double value, hwo::SrsRef& out) override;
    hwo::BuildResult FindSupportPanel(const hwo::PlaneDef& plane) override;
    hwo::BuildResult CreateSupportPanel(const hwo::PlaneDef& plane, double thickness) override;
    hwo::BuildResult CreatePlate(const hwo::MemberRecord& m, const hwo::PlaneDef& plane, const std::vector<std::string>& limitIds) override;
    hwo::BuildResult CreateStiffener(const hwo::MemberRecord& m, const std::string& supportId, const hwo::TraceDef& trace) override;
    hwo::BuildResult End(bool commit) override;
private:
    CATIPLMNavOccurrence_var             root_;
    hwo::ImportOptions                   opt_;
    HWOSddBridgeContext                  ctx_;
    std::map<std::string, HWOSddGeomRef> planes_;   // plane id -> SRS / reference plane (+ product occurrence)
    std::map<std::string, HWOSddObject>  plates_;   // panel/plate id -> SDD product + function
    HWOSddGeomRef Plane(const std::string& id) const;
    hwo::BuildResult NewPlate(const std::string& id, const HWOSddGeomRef& support, const std::vector<HWOSddGeomRef>& limits,
                              const HWOSfdPanelSpec& spec);
};
#endif
