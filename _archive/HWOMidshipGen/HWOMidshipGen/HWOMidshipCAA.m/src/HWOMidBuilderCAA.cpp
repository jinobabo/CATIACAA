// HWOMidBuilderCAA.cpp - v02.2-R2026x (see header)
//   v02 : failure messages carry the failing CAA step (HWOMidBridge lastStep, SchemeImport v02.3 lesson)
//         failed panel  -> deleted with what it created (OCX RollbackFrom)        failed stiffener -> deleted (SchemeImport v02.4)
//         contours      -> sketches on their frame plane (OCX run OK)            openings -> first working mode reused (OCX v05)
#include "HWOMidBuilderCAA.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace hwo::mid;

static int EnvInt(const char* n, int d) { const char* v = std::getenv(n); return v && *v ? std::atoi(v) : d; }
static std::string EnvStr(const char* n) { const char* v = std::getenv(n); return v ? std::string(v) : std::string(); }
static CATUnicodeString U(const std::string& s) { CATUnicodeString u; u.BuildFromUTF8(s.c_str(), s.size()); return u; }   // names are UTF-8 (SchemeImport v02.4)
static std::string S(const CATUnicodeString& u) { const char* c = u.ConvertToChar(); return c ? std::string(c) : std::string(); }
static int Sign(int v) { return v < 0 ? -1 : v > 0 ? 1 : 0; }

HWOMidBuilderCAA::HWOMidBuilderCAA()
  : _plan(0), _limitSign(1), _throwSign(1), _webConcave(0), _rollback(0), _keepFailed(0), _openMode(0), _openUsed(0), _polyline(0),
    _nSketch(0), _nPolyline(0), _bilgeCyl(0), _setReady(false)
{
  _limitSign  = Sign(EnvInt("HWO_MID_LIMIT_SIGN", 1));
  _throwSign  = Sign(EnvInt("HWO_MID_THROW_SIGN", 1));
  _webConcave = EnvInt("HWO_MID_WEB_CONCAVE", 0);
  _rollback   = EnvInt("HWO_MID_ROLLBACK", 0);
  _keepFailed = EnvInt("HWO_MID_KEEP_FAILED", 0);
  _openMode   = EnvInt("HWO_MID_OPENING_MODE", 0); if (_openMode < 0 || _openMode > 2) _openMode = 0;
  std::string bm = EnvStr("HWO_MID_BILGE"); _bilgeCyl = (bm == "cylinder" || bm == "CYLINDER") ? 1 : 0;
  std::string c = EnvStr("HWO_MID_CONTOUR"); _polyline = (c == "polyline" || c == "POLYLINE") ? 1 : 0;
}
HWOMidBuilderCAA::~HWOMidBuilderCAA() {}

void HWOMidBuilderCAA::Warn(const char* iWhat)
{
  if (_ctx.lastWarn.GetLengthInChar() > 0) _warn[std::string(iWhat) + ": " + S(_ctx.lastWarn)]++;
}

std::string HWOMidBuilderCAA::Fail(const char* iWhat, HRESULT hr)
{
  char b[32]; std::snprintf(b, sizeof b, " (hr 0x%08lX)", (unsigned long)hr);
  std::string step = S(_ctx.lastStep);
  _fail[std::string(iWhat) + " at " + step]++;
  return "at " + step + b;
}

bool HWOMidBuilderCAA::Begin(const MidPlan& plan, std::string& oMsg)
{
  _plan = &plan;
  CATUnicodeString msg;
  if (FAILED(HWOMidBridge::InitFromActivePart(_ctx, msg))) { oMsg = S(msg); return false; }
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
  // grid hook : GSD plane. SRS (later) : if p.axis >= 0, look up the CROSS / LONG / DECK plane at p.posMm first
  // (HWOSchemeImport HWOSfdApiBridge::ConvertToSrs + FindSrsPlaneByName, /DHWO_WITH_SRS) and fall back here.
  CATIMmiMechanicalFeature_var f;
  _ctx.lastStep = "CreatePlane";
  HRESULT hr = HWOMidBridge::CreatePlane(_ctx, p.n[0], p.n[1], p.n[2], p.dMm, U(p.name), f);
  if (FAILED(hr)) { oMsg = Fail("plane", hr); return false; }
  _planes[i] = f;
  if (p.axis == 0 && !_ctx.spAxisPlaneX) _ctx.spAxisPlaneX = f;         // cylinder axis fallback
  return true;
}

bool HWOMidBuilderCAA::Cylinder(int i, const RefCylinder& c, std::string& oMsg)
{
  if (!EnsureSet(oMsg)) return false;
  CATIMmiMechanicalFeature_var f;
  // v02.2 : quarter-arc surface (support = exactly the bilge plate); v02.1 full cylinder with HWO_MID_BILGE=cylinder
  HRESULT hr = _bilgeCyl ? HWOMidBridge::CreateCylinder(_ctx, c.c, c.axis, c.rMm, c.len1Mm, c.len2Mm, U(c.name), f)
                         : HWOMidBridge::CreateBilgeArcSurface(_ctx, c.c, c.rMm, c.a0Deg, c.a1Deg, c.len1Mm, c.len2Mm, U(c.name), f);
  if (FAILED(hr)) { oMsg = Fail(_bilgeCyl ? "cylinder" : "bilge arc surface", hr); return false; }
  _cyl[i] = f;
  return true;
}

bool HWOMidBuilderCAA::ContourGeom(int i, const Contour& c, std::string& oMsg)
{
  if (!EnsureSet(oMsg)) return false;
  CATIMmiMechanicalFeature_var f;
  HRESULT hr = E_FAIL;
  bool sketch = !_polyline && c.plane >= 0 && c.plane < (int)_planes.size() && !!_planes[c.plane];
  if (sketch) { hr = HWOMidBridge::CreateContourSketch(_ctx, _planes[c.plane], c.xyzMm, U(c.name), f); if (SUCCEEDED(hr)) _nSketch++; }
  else        { hr = HWOMidBridge::CreateClosedPolyline(_ctx, c.xyzMm, U(c.name), f); if (SUCCEEDED(hr)) _nPolyline++; }
  if (FAILED(hr)) { oMsg = Fail(sketch ? "contour sketch" : "contour polyline", hr); return false; }
  _contours[i] = f;
  return true;
}

bool HWOMidBuilderCAA::Panel(int i, const PanelReq& p, std::string& oMsg)
{
  CATIMmiMechanicalFeature_var sup = p.supportPlane >= 0 ? _planes[p.supportPlane] : _cyl[p.supportCylinder];
  CATListValCATIMmiMechanicalFeature_var limits; std::vector<int> sides;
  for (size_t k = 0; k < p.limits.size(); k++)
  {
    // v02.2 : on the quarter-arc support the Y / Z planes through the bilge axis only touch its edges -> not sent
    if (p.supportCylinder >= 0 && !_bilgeCyl && _plan->planes[p.limits[k].plane].axis != 0) continue;
    limits.Append(_planes[p.limits[k].plane]); sides.push_back(p.limits[k].side * _limitSign);
  }
  if (p.contour >= 0) { limits.Append(_contours[p.contour]); sides.push_back(0); }
  HWOMidPanelSpec s;
  s.name = U(p.name); s.material = U(p.material); s.category = U(p.category); s.thicknessMm = p.tMm; s.centred = p.centred ? 1 : 0;
  int ts = p.throwSide * _throwSign;
  s.throwOrientation = ts > 0 ? StrSameOrientation : ts < 0 ? StrInvertOrientation : StrUnknownOrientation;
  s.concave = (p.kind == "trans" && _webConcave) ? 1 : 0;
  const int mark = _ctx.created.Size();
  CATIMmiMechanicalFeature_var panel;
  HRESULT hr = HWOMidBridge::CreatePanel(_ctx, sup, limits, sides, s, panel);
  if (FAILED(hr))
  {
    oMsg = Fail("panel", hr);
    if (!_keepFailed) HWOMidBridge::RollbackFrom(_ctx, mark);             // no empty / half-built panel left (OCX)
    else oMsg += " (kept: HWO_MID_KEEP_FAILED)";
    return false;
  }
  Warn("panel");
  _panels[i] = panel;
  return true;
}

bool HWOMidBuilderCAA::Stiffener(int, const StiffReq& r, std::string& oMsg)
{
  HWOMidStiffSpec s;
  s.name = U(r.name); s.section = U(r.section); s.material = U(r.material); s.category = U(r.category);
  if (!r.anchor.empty()) s.anchor = U(r.anchor);
  s.web = HWOMidBridge::Orientation(r.web); s.flange = HWOMidBridge::Orientation(r.flange);
  CATBaseUnknown_var stf;
  HRESULT hr = HWOMidBridge::CreateStiffenerSurfSurf(_ctx, _panels[r.panel], _planes[r.secondPlane], _planes[r.startLimit], _planes[r.endLimit], s, stf);
  if (FAILED(hr))
  {
    oMsg = Fail("stiffener", hr);
    if (!!stf) HWOMidBridge::DeleteObject(_ctx, stf);                     // no empty stiffener in the StiffenerSet (SchemeImport v02.4)
    return false;
  }
  Warn("stiffener");
  return true;
}

bool HWOMidBuilderCAA::Opening(int, const OpeningReq& o, std::string& oMsg)
{
  int sp = _plan->panels[o.panel].supportPlane;
  CATIMmiMechanicalFeature_var support = sp >= 0 ? _planes[sp] : CATIMmiMechanicalFeature_var();
  CATIMmiMechanicalFeature_var op; int used = 0;
  int mode = _openMode ? _openMode : _openUsed;                           // first working mode reused (OCX v05)
  HRESULT hr = HWOMidBridge::AddOpening(_ctx, _panels[o.panel], support, _contours[o.contour], U(o.name), mode, used, op);
  if (FAILED(hr) && mode != 0 && !_openMode) hr = HWOMidBridge::AddOpening(_ctx, _panels[o.panel], support, _contours[o.contour], U(o.name), 0, used, op);
  if (FAILED(hr)) { oMsg = Fail("opening", hr); return false; }
  if (!_openUsed) _openUsed = used;
  return true;
}

void HWOMidBuilderCAA::End(bool iOk)
{
  if (!iOk && _rollback) { HWOMidBridge::Rollback(_ctx); return; }
  CATBaseUnknown_var none;
  HWOMidBridge::Update(_ctx, none);                                   // whole part
}

std::string HWOMidBuilderCAA::Diagnostics() const
{
  char b[400];
  std::snprintf(b, sizeof b, "Switches : bilge %s, limit sign %d, throw sign %d, contours %s (sketch %d / polyline %d), web concave %d, opening mode %s, keep failed %d, rollback %d",
                _bilgeCyl ? "cylinder" : "arc", _limitSign, _throwSign, _polyline ? "polyline" : "sketch", _nSketch, _nPolyline, _webConcave,
                _openUsed == 1 ? "OutputProfile" : _openUsed == 2 ? "3DObject" : (_openMode ? "forced" : "-"), _keepFailed, _rollback);
  std::string r = b;
  if (!_fail.empty()) { r += "\nFailure steps :"; for (std::map<std::string, int>::const_iterator it = _fail.begin(); it != _fail.end(); ++it) r += "\n  " + it->first + " x" + std::to_string(it->second); }
  if (!_warn.empty()) { r += "\nWarnings (object created) :"; for (std::map<std::string, int>::const_iterator it = _warn.begin(); it != _warn.end(); ++it) r += "\n  " + it->first + " x" + std::to_string(it->second); }
  return r;
}
