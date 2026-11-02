// HWOStairBuilderCAA.h - IStairBuilder implementation creating SFD objects in the UI-active SFD part
//   tree :  <Part>
//             HWO_STAIR_<tag>            (geometrical set : members, + panels if accepted as destination)
//               <tag>_REF                (points / planes used as member ends, panel supports and limits)
#ifndef HWOStairBuilderCAA_H
#define HWOStairBuilderCAA_H
#include "HWOIStairBuilder.h"
#include "HWOStairPlanner.h"
#include "HWOStairBridge.h"
#include <map>
#include <string>

class HWOStairBuilderCAA : public hwo::stair::IStairBuilder
{
public:
    HWOStairBuilderCAA();
    virtual ~HWOStairBuilderCAA();
    virtual hwo::stair::BuildResult Begin(const hwo::stair::StairPlan& plan, int& oDeleted);
    virtual hwo::stair::BuildResult CreateMember(const hwo::stair::MemberSpec& m);
    virtual hwo::stair::BuildResult CreatePlate(const hwo::stair::PlateSpec& p);
    virtual hwo::stair::BuildResult End(bool commit);

    // %HWO_STAIR_WORKDIR% (else %TEMP%) : hwo_stair_sections.csv, HWO_STAIR_<tag>.txt
    static std::string WorkDir();
    static bool ReadSpecFile(const std::string& tag, hwo::stair::StairParams& ioP);
    static bool WriteSpecFile(const hwo::stair::StairParams& p);
    std::string MapMessage() const { return _mapMsg; }
private:
    HRESULT Point(const hwo::stair::Vec3& p, CATIMmiMechanicalFeature_var& o);
    HRESULT Plane(double a, double b, double c, double d, CATIMmiMechanicalFeature_var& o);
    HWOStairContext _ctx;
    CATIMmiMechanicalFeature_var _set, _ref;
    hwo::stair::StairSectionMap _map;
    hwo::stair::StairParams _params;
    std::string _mapMsg;
    std::map<std::string, CATIMmiMechanicalFeature_var> _points, _planes;
    int _nPt, _nPl;
};
#endif
