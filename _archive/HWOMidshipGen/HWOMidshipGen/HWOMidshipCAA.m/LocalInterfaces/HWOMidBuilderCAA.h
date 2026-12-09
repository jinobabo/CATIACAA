// HWOMidBuilderCAA.h - v02.2-R2026x : HWOIMidBuilder on the UI-active SFD 3D part (HWOMidBridge calls)
//   Reference geometry (planes, bilge cylinders, contour sketches) -> geometrical set HWO_MID_<tag>
//   Grid hook : Plane() creates a GSD plane Ax+By+Cz=D. SRS : look the plane up by name / position first (later, rules needed).
//   Environment switches (first-run tuning, no rebuild) :
//     HWO_MID_BILGE=cylinder     v02.1 behaviour: full cylinder + Y/Z limits (default v02.2: quarter-arc surface)
//     HWO_MID_LIMIT_SIGN=-1      invert the side of every plane limit (0 = Unknown, SFD moulded convention)   (check E3)
//     HWO_MID_THROW_SIGN=-1      invert every plate thickness direction (0 = not sent)                       (check E4)
//     HWO_MID_CONTOUR=polyline   web / opening contours as closed GSD polylines instead of sketches (v01 way) (check E5)
//     HWO_MID_WEB_CONCAVE=1      transverse webs created with iConcaveMode TRUE                              (check E5)
//     HWO_MID_OPENING_MODE=1|2   openings only as OutputProfile (1) / 3D object (2); default 0 = 1 then 2    (check E11)
//     HWO_MID_KEEP_FAILED=1      keep a panel whose creation failed (default : deleted with what it created)
//     HWO_MID_ROLLBACK=1         delete everything created by this run when a panel fails
//     HWO_MID_EXPLICIT_POINTS=1  polyline points explicit in mm (=2 : in m) instead of parametric points       (E9)
#ifndef HWOMidBuilderCAA_H
#define HWOMidBuilderCAA_H

#include "HWOMidPlanner.h"
#include "HWOMidBridge.h"
#include <map>
#include <string>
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
  // v02 : non-blocking problems (material / orientation / anchor / centred offset ...) with their counts,
  //       failure steps with their counts, switches in effect -> report
  std::string Diagnostics() const;
private:
  HWOMidContext _ctx;
  const hwo::mid::MidPlan* _plan;
  std::vector<CATIMmiMechanicalFeature_var> _planes, _cyl, _contours, _panels;
  int _limitSign, _throwSign, _webConcave, _rollback, _keepFailed, _openMode, _openUsed, _polyline;
  int _nSketch, _nPolyline, _bilgeCyl;
  bool _setReady;
  std::map<std::string, int> _warn, _fail;
  bool EnsureSet(std::string& oMsg);
  void Warn(const char* iWhat);
  std::string Fail(const char* iWhat, HRESULT hr);
};
#endif
