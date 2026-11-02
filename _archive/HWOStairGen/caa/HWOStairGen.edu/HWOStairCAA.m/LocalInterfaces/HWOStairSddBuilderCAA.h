// HWOStairSddBuilderCAA.h - v02 IStairBuilder creating the stair as SDD products
//   tree :  <SDD root product>
//             <tag>_STR_L, <tag>_RAIL_..., ...     SDD Member products  (one per planner member)
//             <tag>_TRD_01, <tag>_LIP_..., ...     SDD Plate products   (one per planner plate)
//             HWO_SDD_Ref  (3D shape product, option)   -> 3D part
//               HWO_STAIR_<tag>                   geometrical set : points <tag>_Pnnn, planes <tag>_PLnnn
//                 <tag>_Spec                      string parameter (if the set accepts it)
//   Same planner, same section map, same side files as the SFD builder (v01).
#ifndef HWOStairSddBuilderCAA_H
#define HWOStairSddBuilderCAA_H
#include "HWOIStairBuilder.h"
#include "HWOStairPlanner.h"
#include "HWOStairRefGeom.h"
#include "HWOStairSddBridge.h"
#include <string>
#include <vector>

class HWOStairSddBuilderCAA : public hwo::stair::IStairBuilder
{
public:
    // iRefProductTitle : 3D shape product holding the reference geometry ("" -> root product's 3D part)
    explicit HWOStairSddBuilderCAA(const std::string& iRefProductTitle = "HWO_SDD_Ref");
    virtual ~HWOStairSddBuilderCAA();
    virtual hwo::stair::BuildResult Begin(const hwo::stair::StairPlan& plan, int& oDeleted);
    virtual hwo::stair::BuildResult CreateMember(const hwo::stair::MemberSpec& m);
    virtual hwo::stair::BuildResult CreatePlate(const hwo::stair::PlateSpec& p);
    virtual hwo::stair::BuildResult End(bool commit);

    std::string MapMessage() const { return _mapMsg; }
    // %HWO_STAIR_REF_PRODUCT% overrides the default reference product title
    static std::string DefaultRefProductTitle();
private:
    HRESULT PointFeat(const hwo::stair::Vec3& p, CATIMmiMechanicalFeature_var& o);
    HRESULT PlaneFeat(int index, CATIMmiMechanicalFeature_var& o);
    std::string _refTitle;
    HWOStairSddContext _ctx;
    CATIMmiMechanicalFeature_var _set;
    hwo::stair::StairSectionMap _map;
    hwo::stair::StairParams _params;
    hwo::stair::RefGeomCache* _geom;
    std::vector<CATIMmiMechanicalFeature_var> _ptFeat, _plFeat;   // index = RefGeomCache index
    std::string _mapMsg;
};
#endif
