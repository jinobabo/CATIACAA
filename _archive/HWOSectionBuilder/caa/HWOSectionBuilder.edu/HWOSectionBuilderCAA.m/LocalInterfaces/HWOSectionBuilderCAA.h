// HWOSectionBuilderCAA.h — v01
// ISectionBuilder on the UI-active 3D Part of an opened Structure Section reference.
// Tags in the .cpp: [C] confirmed in the R2026x refman (signature / return type),
//                   [E] estimate to verify at the first RADE build / CATIA run (see MAPPING §4).
#ifndef HWOSectionBuilderCAA_H
#define HWOSectionBuilderCAA_H
#include "HWOISectionBuilder.h"
#include "CATIMmiMechanicalFeature.h"
#include "CATIMmiPrtContainer.h"
#include "CATICkeParmFactory.h"
#include "CATICkeRelationFactory.h"
#include "CATIParmPublisher.h"
#include "CATICkeParm.h"
#include "CATISktUseSketchFactory.h"
#include "CATISktUseSketchEditor.h"
#include "CATISktUse2DWFFactory.h"
#include "CATISktUse2DConstraintFactory.h"
#include <map>
#include <vector>

class HWOSectionBuilderCAA : public hwo::ISectionBuilder
{
public:
    HWOSectionBuilderCAA();
    virtual ~HWOSectionBuilderCAA();
    bool Begin(const hwo::SectionPlan&, std::string&);
    bool CreateParameter(const hwo::ParmDef&, std::string&);
    bool OpenSketch(std::string&);
    bool CreateSegment(int, const hwo::SegDef&, std::string&);
    bool CreateConstraint(const hwo::CstDef&, std::string&);
    bool NameSegment(int, const hwo::SegDef&, std::string&);
    bool CloseSketch(bool, std::string&);
    bool CreateFormula(const hwo::FormulaDef&, std::string&);
    bool CreateDesignTable(const std::string&, std::string&);
    bool End(std::string&);
private:
    bool BindDimension(const CATIMmiMechanicalFeature_var& iCst, const std::string& iParm, std::string& oMsg);
    CATIMmiMechanicalFeature_var  _spPart;
    CATIMmiPrtContainer_var       _spCont;
    CATICkeParmFactory_var        _spParmFact;
    CATICkeRelationFactory_var    _spRelFact;
    CATIParmPublisher_var         _spPub;
    CATIMmiMechanicalFeature_var  _spSketch;
    CATISktUseSketchEditor_var    _spEditor;
    CATISktUse2DWFFactory_var     _spWF;
    CATISktUse2DConstraintFactory_var _spCst;
    std::vector<CATIMmiMechanicalFeature_var> _segs;
    std::vector<hwo::SegDef>                  _segDefs;
    std::map<std::string, CATICkeParm_var>    _parms;
};
#endif
