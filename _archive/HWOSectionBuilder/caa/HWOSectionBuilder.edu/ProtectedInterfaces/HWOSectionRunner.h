// HWOSectionRunner.h — v01
// Runs a SectionPlan through an ISectionBuilder in a fixed order and keeps a report.
// Also: RecordingSectionBuilder (dry run), geometry self-check, SVG preview.
#ifndef HWOSectionRunner_H
#define HWOSectionRunner_H
#include "HWOISectionBuilder.h"
#include <string>
#include <vector>

namespace hwo {

struct ReportLine { std::string step, item, status, detail; };

class SectionRunner {
public:
    BuildSummary Run(const SectionPlan& iPlan, ISectionBuilder& ioBuilder, const BuildOptions& iOpt);
    const std::vector<ReportLine>& Report() const { return _rep; }
    bool WriteReport(const std::string& iCsvPath) const;
    std::string SummaryText(const SectionPlan& iPlan, const BuildSummary& iS, const BuildOptions& iOpt) const;
private:
    void Add(const std::string& s, const std::string& i, bool ok, const std::string& d);
    std::vector<ReportLine> _rep;
};

// Builder that only records the calls (Check command, console tests)
class RecordingSectionBuilder : public ISectionBuilder {
public:
    std::vector<std::string> calls;
    bool Begin(const SectionPlan&, std::string&);
    bool CreateParameter(const ParmDef&, std::string&);
    bool OpenSketch(std::string&);
    bool CreateSegment(int, const SegDef&, std::string&);
    bool CreateConstraint(const CstDef&, std::string&);
    bool NameSegment(int, const SegDef&, std::string&);
    bool CloseSketch(bool, std::string&);
    bool CreateFormula(const FormulaDef&, std::string&);
    bool CreateDesignTable(const std::string&, std::string&);
    bool End(std::string&);
};

class PlanTools {
public:
    // Checks closed contours, axis-aligned H/V, and every bound distance/radius against the geometry. Returns problems.
    static std::vector<std::string> SelfCheck(const SectionPlan& iPlan, double iTol = 1e-6);
    static std::string Svg(const SectionPlan& iPlan);   // sketch preview with key numbers and dimensions
    static std::string Text(const SectionPlan& iPlan);  // human-readable plan
};

} // namespace hwo
#endif
