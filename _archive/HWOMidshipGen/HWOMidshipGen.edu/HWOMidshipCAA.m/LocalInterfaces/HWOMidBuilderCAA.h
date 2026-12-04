// HWOMidBuilderCAA.h - v01 : HWOIMidBuilder on the UI-active SFD 3D part (HWOMidBridge calls)
//   Reference geometry (planes, bilge cylinders, contours) -> geometrical set HWO_MID_<tag>
//   Grid hook : Plane() creates a GSD plane Ax+By+Cz=D. v02 (SRS) : look the plane up by name / position first.
//   Environment switches (first-run tuning, no rebuild) :
//     HWO_MID_LIMIT_SIGN=-1      invert the side of every plane limit          (check E3)
//     HWO_MID_THROW_SIGN=-1      invert every plate thickness direction        (check E4)
//     HWO_MID_WEB_CONCAVE=1      transverse webs created with iConcaveMode TRUE (check E5)
//     HWO_MID_ROLLBACK=1         delete everything created by this run when a panel fails
//     HWO_MID_EXPLICIT_POINTS=1  contour points as explicit points in mm (=2 : in m) instead of parametric points (speed, E9)
#ifndef HWOMidBuilderCAA_H
#define HWOMidBuilderCAA_H

#include "HWOMidPlanner.h"
#include "HWOMidBridge.h"
#include <vector>

class HWOMidBuilderCAA : public hwo::mid::HWOIMidBuilder
{
public:
  HWOMidBuilderCAA();
  virtual ~HWOMidBuilderCAA();
  virtual bool Begin(const hwo::mid::MidPlan& plan, std::string& oMsg);
  virtual int  DeletePrevious(const hwo::mid::MidPlan& plan);
  virtual bool Plane(int i, const hwo::mid::RefPlane& p, std::string& oMsg);
  virtual bool Cylinder(int i, const hwo::mid::RefCylinder& c, std::string& oMsg);
  virtual bool ContourGeom(int i, const hwo::mid::Contour& c, std::string& oMsg);
  virtual bool Panel(int i, const hwo::mid::PanelReq& p, std::string& oMsg);
  virtual bool Stiffener(int i, const hwo::mid::StiffReq& s, std::string& oMsg);
  virtual bool Opening(int i, const hwo::mid::OpeningReq& o, std::string& oMsg);
  virtual void End(bool iOk);
private:
  HWOMidContext _ctx;
  const hwo::mid::MidPlan* _plan;
  std::vector<CATIMmiMechanicalFeature_var> _planes, _cyl, _contours, _panels;
  int _limitSign, _throwSign, _webConcave, _rollback;
  bool _setReady;
  bool EnsureSet(std::string& oMsg);
};
#endif
