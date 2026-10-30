// HWOSfdBuilderCAA.h - ISfdBuilder implementation on top of HWOSfdApiBridge v03
#ifndef HWOSfdBuilderCAA_H
#define HWOSfdBuilderCAA_H
#include "HWOISfdBuilder.h"
#include "HWOSfdApiBridge.h"
#include <map>
#include <string>

class HWOSfdBuilderCAA : public hwo::ISfdBuilder
{
public:
    hwo::BuildResult Begin(const hwo::ImportOptions& opt) override;
    hwo::BuildResult ResolveSrsPlane(char axis, double value, const std::string& srsNameHint, hwo::SrsRef& out) override;
    hwo::BuildResult CreateRefPlane(char axis, double value, hwo::SrsRef& out) override;
    hwo::BuildResult FindSupportPanel(const hwo::PlaneDef& plane) override;
    hwo::BuildResult CreateSupportPanel(const hwo::PlaneDef& plane, double thickness) override;
    hwo::BuildResult CreatePlate(const hwo::MemberRecord& m, const hwo::PlaneDef& plane, const std::vector<std::string>& limitIds) override;
    hwo::BuildResult CreateStiffener(const hwo::MemberRecord& m, const std::string& supportId, const hwo::TraceDef& trace) override;
    hwo::BuildResult End(bool commit) override;
private:
    hwo::ImportOptions                                  opt_;
    HWOSfdBridgeContext                                 ctx_;
    std::map<std::string, CATIMmiMechanicalFeature_var> planes_;   // plane id -> SRS / reference plane
    std::map<std::string, CATIMmiMechanicalFeature_var> panels_;   // panel id -> panel
    CATIMmiMechanicalFeature_var Plane(const std::string& id) const;
};
#endif
