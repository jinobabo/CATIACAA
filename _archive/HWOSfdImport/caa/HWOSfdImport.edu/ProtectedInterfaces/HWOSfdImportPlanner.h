// HWOSfdImportPlanner.h - orchestration: validate -> group supports -> build -> report
#ifndef HWOSfdImportPlanner_H
#define HWOSfdImportPlanner_H
#include "HWOSfdTypes.h"
#include "HWOISfdBuilder.h"
#include "HWOSfdGridSnapper.h"
namespace hwo {
struct ReportLine { std::string memberId, action, result, objectId, message; };
struct ImportSummary { int total = 0, created = 0, skipped = 0, failed = 0, supportsCreated = 0, supportsFound = 0, supportsFromPlates = 0, srsPlanes = 0, absPlanes = 0, surfSurf = 0, onCurve = 0; };

class SfdImportPlanner {
public:
    SfdImportPlanner(const ImportOptions& o, const GridSnapper& g) : opt_(o), grid_(g) {}
    ImportSummary Run(const std::vector<MemberRecord>& members, ISfdBuilder& builder);
    const std::vector<ReportLine>& Report() const { return report_; }
    bool WriteReport(const std::string& csvPath) const;
    static PlaneDef SupportPlaneOf(const MemberRecord& m);   // stiffener: plane through trace, normal = -web
    static PlaneDef MouldedPlaneOf(const MemberRecord& m);   // plate
private:
    void Add(const std::string& id, const std::string& act, const BuildResult& r);
    ImportOptions opt_;
    const GridSnapper& grid_;
    std::vector<ReportLine> report_;
};
}
#endif
