// HWOISectionBuilder.h — v01
// Builder contract. Implemented by HWOSectionBuilderCAA (CATIA) and RecordingSectionBuilder (dry run / tests).
#ifndef HWOISectionBuilder_H
#define HWOISectionBuilder_H
#include "HWOSectionTypes.h"
#include <string>

namespace hwo {

class ISectionBuilder {
public:
    virtual ~ISectionBuilder() {}
    virtual bool Begin(const SectionPlan& iPlan, std::string& oMsg) = 0;          // UI-active section part, factories
    virtual bool CreateParameter(const ParmDef& iParm, std::string& oMsg) = 0;
    virtual bool OpenSketch(std::string& oMsg) = 0;                                // xy plane, open edition
    virtual bool CreateSegment(int iIdx, const SegDef& iSeg, std::string& oMsg) = 0;
    virtual bool CreateConstraint(const CstDef& iCst, std::string& oMsg) = 0;      // incl. binding to iCst.parm
    virtual bool NameSegment(int iIdx, const SegDef& iSeg, std::string& oMsg) = 0; // "<alias>(<keyNo>)"
    virtual bool CloseSketch(bool iIsolate, std::string& oMsg) = 0;
    virtual bool CreateFormula(const FormulaDef& iF, std::string& oMsg) = 0;
    virtual bool CreateDesignTable(const std::string& iPath, std::string& oMsg) = 0;
    virtual bool End(std::string& oMsg) = 0;                                       // update
};

struct BuildOptions {
    bool        dryRun;
    bool        isolateSketch;   // Parametric Section (method B) needs an isolated sketch  [C] manual
    bool        linkDesignTable;
    std::string dtPath;
    BuildOptions() : dryRun(false), isolateSketch(false), linkDesignTable(true) {}
};

struct BuildSummary {
    int parms, segs, csts, cstBound, cstUnbound, names, formulas, failed;
    bool dtLinked;
    BuildSummary() : parms(0), segs(0), csts(0), cstBound(0), cstUnbound(0), names(0), formulas(0), failed(0), dtLinked(false) {}
};

} // namespace hwo
#endif
