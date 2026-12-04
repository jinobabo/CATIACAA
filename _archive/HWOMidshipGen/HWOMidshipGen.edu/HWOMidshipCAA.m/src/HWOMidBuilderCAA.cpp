// HWOMidBuilderCAA.cpp - v01 (see header)
#include "HWOMidBuilderCAA.h"
#include <cstdlib>
#include <string>

using namespace hwo::mid;

static int EnvInt(const char* n, int d) { const char* v = std::getenv(n); return v && *v ? std::atoi(v) : d; }
static CATUnicodeString U(const std::string& s) { CATUnicodeString u; u.BuildFromUTF8(s.c_str(), s.size()); return u; }   // [E] E1 const-ness (HWOSchemeImport)

HWOMidBuilderCAA::HWOMidBuilderCAA() : _plan(0), _limitSign(1), _throwSign(1), _webConcave(0), _rollback(0), _setReady(false)
{
  _limitSign  = EnvInt("HWO_MID_LIMIT_SIGN", 1) < 0 ? -1 : 1;
  _throwSign  = EnvInt("HWO_MID_THROW_SIGN", 1) < 0 ? -1 : 1;
  _webConcave = EnvInt("HWO_MID_WEB_CONCAVE", 0);
  _rollback   = EnvInt("HWO_MID_ROLLBACK", 0);
}
HWOMidBuilderCAA::~HWOMidBuilderCAA() {}

bool HWOMidBuilderCAA::Begin(const MidPlan& plan, std::string& oMsg)
{
  _plan = &plan;
  CATUnicodeString msg;
  if (FAILED(HWOMidBridge::InitFromActivePart(_ctx, msg))) { oMsg = msg.ConvertToChar(); return false; }
  _ctx.explicitPoints = EnvInt("HWO_MID_EXPLICIT_POINTS", 0);
  _planes.assign(plan.planes.size(), NULL_var); _cyl.assign(plan.cylinders.size(), NULL_var);
  _contours.assign(plan.contours.size(), NULL_var); _panels.assign(plan.panels.size(), NULL_var);
  return true;
}

int HWOMidBuilderCAA::DeletePrevious(const MidPlan& plan)
{
  int n = 0;
  HWOMidBridge::DeletePrevious(_ctx, U(plan.tag + "_"), U(plan.setName), n);
  _ctx.created.RemoveAll();
  return n;
}

bool HWOMidBuilderCAA::EnsureSet(std::string& oMsg)
{
  if (_setReady) return true;
  if (FAILED(HWOMidBridge::CreateSet(_ctx, U(_plan->setName), _ctx.spRefSet))) { oMsg = "geometrical set " + _plan->setName + " not created"; return false; }
  _setReady = true;
  return true;
}

bool HWOMidBuilderCAA::Plane(int i, const RefPlane& p, std::string& oMsg)
{
  if (!EnsureSet(oMsg)) return false;
  // grid hook : v01 always creates a GSD plane. v02 : if p.axis >= 0, look up the SRS plane (CROSS / LONG / DECK)
  // at p.posMm first (HWOSfdApiBridge::ConvertToSrs + FindSrsPlaneByName, HWOSchemeImport v01) and fall back here.
  CATIMmiMechanicalFeature_var f;
  if (FAILED(HWOMidBridge::CreatePlane(_ctx, p.n[0], p.n[1], p.n[2], p.dMm, U(p.name), f))) { oMsg = "CreatePlane"; return false; }
  _planes[i] = f;
  return true;
}

bool HWOMidBuilderCAA::Cylinder(int i, const RefCylinder& c, std::string& oMsg)
{
  if (!EnsureSet(oMsg)) return false;
  CATIMmiMechanicalFeature_var f;
  if (FAILED(HWOMidBridge::CreateCylinder(_ctx, c.c, c.axis, c.rMm, c.len1Mm, c.len2Mm, U(c.name), f))) { oMsg = "CreateCylinder"; return false; }
  _cyl[i] = f;
  return true;
}

bool HWOMidBuilderCAA::ContourGeom(int i, const Contour& c, std::string& oMsg)
{
  if (!EnsureSet(oMsg)) return false;
  CATIMmiMechanicalFeature_var f;
  if (FAILED(HWOMidBridge::CreateClosedPolyline(_ctx, c.xyzMm, U(c.name), f))) { oMsg = "CreatePolyline"; return false; }
  _contours[i] = f;
  return true;
}

bool HWOMidBuilderCAA::Panel(int i, const PanelReq& p, std::string& oMsg)
{
  CATIMmiMechanicalFeature_var sup = p.supportPlane >= 0 ? _planes[p.supportPlane] : _cyl[p.supportCylinder];
  CATListValCATIMmiMechanicalFeature_var limits; std::vector<int> sides;
  for (size_t k = 0; k < p.limits.size(); k++) { limits.Append(_planes[p.limits[k].plane]); sides.push_back(p.limits[k].side * _limitSign); }
  if (p.contour >= 0) { limits.Append(_contours[p.contour]); sides.push_back(0); }
  HWOMidPanelSpec s;
  s.name = U(p.name); s.material = U(p.material); s.category = U(p.category); s.thicknessMm = p.tMm; s.centred = p.centred ? 1 : 0;
  int ts = p.throwSide * _throwSign;
  s.throwOrientation = ts > 0 ? StrSameOrientation : ts < 0 ? StrInvertOrientation : StrUnknownOrientation;
  s.concave = (p.kind == "trans" && _webConcave) ? 1 : 0;
  CATIMmiMechanicalFeature_var panel;
  HRESULT hr = HWOMidBridge::CreatePanel(_ctx, sup, limits, sides, s, panel);
  if (!!panel) _panels[i] = panel;
  if (FAILED(hr)) { oMsg = !panel ? "CreatePanel" : "panel created, plate Run / property failed"; return false; }
  return true;
}

bool HWOMidBuilderCAA::Stiffener(int, const StiffReq& r, std::string& oMsg)
{
  HWOMidStiffSpec s;
  s.name = U(r.name); s.section = U(r.section); s.material = U(r.material); s.category = U(r.category);
  if (!r.anchor.empty()) s.anchor = U(r.anchor);
  s.web = HWOMidBridge::Orientation(r.web); s.flange = HWOMidBridge::Orientation(r.flange);
  CATBaseUnknown_var stf;
  if (FAILED(HWOMidBridge::CreateStiffenerSurfSurf(_ctx, _panels[r.panel], _planes[r.secondPlane], _planes[r.startLimit], _planes[r.endLimit], s, stf)))
  { oMsg = !stf ? "AddStiffener" : "section '" + r.section + "' / orientation / limits"; return false; }
  return true;
}

bool HWOMidBuilderCAA::Opening(int, const OpeningReq& o, std::string& oMsg)
{
  CATIMmiMechanicalFeature_var op;
  if (FAILED(HWOMidBridge::AddOpening(_ctx, _panels[o.panel], _contours[o.contour], U(o.name), op))) { oMsg = "AddOpening"; return false; }
  return true;
}

void HWOMidBuilderCAA::End(bool iOk)
{
  if (!iOk && _rollback) { HWOMidBridge::Rollback(_ctx); return; }
  CATBaseUnknown_var none;
  HWOMidBridge::Update(_ctx, none);                                   // whole part
}
