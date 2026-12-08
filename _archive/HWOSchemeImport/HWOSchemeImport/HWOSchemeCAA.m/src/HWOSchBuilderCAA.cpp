// HWOSchBuilderCAA.cpp - v01 (see header)
#include "HWOSchBuilderCAA.h"
#include <cmath>
#include <cstdio>

using namespace hwosch;

static CATUnicodeString U(const std::string& s) { CATUnicodeString u; u.BuildFromUTF8(s.c_str(), s.size()); return u; }   // v02.4: names are UTF-8 (BL1C·LP-1 was garbled)
static std::string Hr(HRESULT hr, const char* what) { char b[200]; std::snprintf(b, sizeof b, "%s failed (hr=0x%08lX)", what, (unsigned long)hr); return b; }
static int AxIdx(char a) { return a == 'X' ? 0 : a == 'Y' ? 1 : 2; }

static HWOSfdStiffenerSpec StiffSpec(const StiffReq& s)
{
  HWOSfdStiffenerSpec sp;
  sp.name = U(s.name); sp.sectionName = U(s.section); sp.anchorPoint = U(s.anchor);
  sp.webOrientation = HWOSchApiBridge::Orient(s.webDir);                    // web hangs along SID (down)       [D]
  sp.flangeOrientation = HWOSchApiBridge::Orient(s.flangeDir);              // L: flange to the mould side     [D]
  sp.material = U(s.material); sp.category = U(s.category);
  return sp;
}
static std::vector<double> Flat(const std::vector<P3>& v) { std::vector<double> o; for (auto& p : v) { o.push_back(p[0]); o.push_back(p[1]); o.push_back(p[2]); } return o; }

// plate matching after the cut: CATIA plate bbox centre -> scheme plate polygon containing it (else nearest centroid)
static int MatchPlate(const double c[3], const std::vector<PlateReq>& pl)
{
  int best = -1; double bd = 1e300;
  for (size_t i = 0; i < pl.size(); ++i) {
    const auto& P = pl[i].poly; if (P.size() < 3) continue;
    int ax = 0; for (int k = 0; k < 3; ++k) { bool same = true; for (auto& q : P) if (std::fabs(q[k] - P[0][k]) > 1) { same = false; break; } if (same) { ax = k; break; } }
    int a = (ax + 1) % 3, b = (ax + 2) % 3; bool in = false;
    for (size_t m = 0, n = P.size() - 1; m < P.size(); n = m++)
      if (((P[m][b] > c[b]) != (P[n][b] > c[b])) && c[a] < (P[n][a] - P[m][a]) * (c[b] - P[m][b]) / (P[n][b] - P[m][b]) + P[m][a]) in = !in;
    if (in) return (int)i;
    double d = std::hypot(std::hypot(pl[i].centroid[0] - c[0], pl[i].centroid[1] - c[1]), pl[i].centroid[2] - c[2]);
    if (d < bd) { bd = d; best = (int)i; }
  }
  return best;
}

// ===================================================================== SFD
bool HWOSchSfdBuilderCAA::Begin(const BuildOptions& o, std::string& msg)
{
  opt_ = o; CATUnicodeString m;
  if (FAILED(HWOSfdApiBridge::GetActiveSfdRoot(ctx_, m))) { msg = std::string("SFD 3D Part 없음 (SFD 3D Part를 활성화): ") + m.ConvertToChar(); return false; }
  HWOSfdApiBridge::BeginTransaction(ctx_);
  HWOSfdApiBridge::LoadSrsPlanes(ctx_);
  char b[96]; std::snprintf(b, sizeof b, "SRS planes indexed: %d", ctx_.srsNames.Size()); msg = b; return true;
}

bool HWOSchSfdBuilderCAA::Plane(const PlaneReq& p, std::string& id, std::string& msg)
{
  id = "PL" + std::to_string(++n_);
  if (p.axisPlane) {                                                         // SRS plane when one lies exactly there  [C] converter
    double pt[3] = { 0, 0, 0 }; int ai = AxIdx(p.axis); pt[ai] = p.value; CATUnicodeString nm; double dist = 0;
    CATIMmiMechanicalFeature_var spSrs;
    if (SUCCEEDED(HWOSfdApiBridge::ConvertToSrs(ctx_, pt, ai, nm, dist)) && std::fabs(dist) <= opt_.tol
        && HWOSfdApiBridge::FindSrsPlaneByName(ctx_, nm, spSrs) == S_OK && !!spSrs) { planes_[id] = spSrs; srsHits_++; return true; }
  }
  CATIMmiMechanicalFeature_var spPl;
  HRESULT hr = HWOSfdApiBridge::CreateRefPlane(ctx_, p.normal[0], p.normal[1], p.normal[2], p.d, U(p.name), spPl);
  if (FAILED(hr) || !spPl) { msg = Hr(hr, "CreateRefPlane"); return false; }
  planes_[id] = spPl; refPlanes_++; return true;
}

bool HWOSchSfdBuilderCAA::Panel(const PanelReq& p, std::string& id, std::string& msg)
{
  id = "PN" + std::to_string(++n_);
  HWOSfdPanelSpec sp; sp.name = U(p.name); sp.thicknessMm = p.thickness; sp.throwOrientation = HWOSchApiBridge::Orient(p.throwDir);
  sp.material = U(p.material); sp.category = U(p.category);
  CATListValCATIMmiMechanicalFeature_var lim;
  for (auto& l : p.limitIds) { auto it = planes_.find(l); if (it == planes_.end()) { msg = "limit plane " + l + " 없음"; return false; } lim.Append(it->second); }
  auto sup = planes_.find(p.supportId); if (sup == planes_.end()) { msg = "support " + p.supportId + " 없음"; return false; }
  CATIMmiMechanicalFeature_var spPanel;
  HRESULT hr = HWOSchApiBridge::CreatePanelPoly(ctx_, sup->second, lim, p.limitSide, p.concave ? 1 : 0, sp, spPanel);
  if (FAILED(hr) || !spPanel) { msg = Hr(hr, "CreatePanelPoly"); return false; }
  panels_[id] = spPanel; return true;
}

bool HWOSchSfdBuilderCAA::Plates(const std::string& pid, const std::vector<std::string>& cutIds, const std::vector<PlateReq>& pl, std::string& msg)
{
  auto it = panels_.find(pid); if (it == panels_.end()) { msg = "panel 없음"; return false; }
  CATListValCATIMmiMechanicalFeature_var cuts, plates;
  for (auto& c : cutIds) { auto f = planes_.find(c); if (f != planes_.end()) cuts.Append(f->second); }
  HRESULT hr = HWOSchApiBridge::RunPlates(ctx_, it->second, cuts, plates);
  if (FAILED(hr)) { msg = Hr(hr, "Plates Run"); return false; }
  int set = 0, miss = 0;
  for (int i = 1; i <= plates.Size(); i++) {
    double lo[3], hi[3]; if (FAILED(HWOSfdApiBridge::GetBoundingBoxMm(plates[i], lo, hi))) { miss++; continue; }
    double c[3] = { (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2 };
    int k = MatchPlate(c, pl); if (k < 0) { miss++; continue; }
    if (SUCCEEDED(HWOSchApiBridge::SetPlateProps(plates[i], pl[k].thickness, HWOSchApiBridge::Orient(pl[k].throwDir), U(pl[k].material)))) set++; else miss++;
  }
  char b[160]; std::snprintf(b, sizeof b, "CATIA plates %d (scheme %d) · 두께 지정 %d%s", plates.Size(), (int)pl.size(), set, miss ? " · 매칭 실패 있음" : ""); msg = b;
  return true;
}

bool HWOSchSfdBuilderCAA::Stiffener(const std::string& pid, const StiffReq& s, std::string& id, std::string& msg)
{
  id = "ST" + std::to_string(++n_);
  auto it = panels_.find(pid); if (it == panels_.end()) { msg = "panel 없음"; return false; }
  double a[3] = { s.a[0], s.a[1], s.a[2] }, b[3] = { s.b[0], s.b[1], s.b[2] };
  CATIMmiMechanicalFeature_var spLine;
  HRESULT hr = HWOSfdApiBridge::CreateRefLine(ctx_, a, b, U("HWO_TRACE_" + s.name), spLine);
  if (FAILED(hr) || !spLine) { msg = Hr(hr, "CreateRefLine"); return false; }
  CATBaseUnknown_var spStf;
  hr = HWOSfdApiBridge::CreateStiffenerOnCurve(ctx_, it->second, spLine, StiffSpec(s), spStf);
  if (FAILED(hr) || !spStf) {
    msg = Hr(hr, "CreateStiffenerOnCurve") + " at " + std::string(HWOSfdApiBridge::LastStiffenerStep().ConvertToChar()) + " (section " + s.section + ")";
    HWOSfdApiBridge::DeleteObject(ctx_, spStf);                                   // v02.4: no empty stiffener left in StiffenerSet
    CATBaseUnknown_var spL = spLine; HWOSfdApiBridge::DeleteObject(ctx_, spL);
    return false; }
  if (HWOSfdApiBridge::LastStiffenerWarning().GetLengthInChar() > 0) msg = std::string("warning: ") + HWOSfdApiBridge::LastStiffenerWarning().ConvertToChar();
  stiffs_[id] = spStf; return true;
}

bool HWOSchSfdBuilderCAA::Opening(const std::string& pid, const OpeningReq& o, std::string& msg)
{
  auto it = panels_.find(pid); if (it == panels_.end()) { msg = "panel 없음"; return false; }
  CATIMmiMechanicalFeature_var spC, spOp;
  HRESULT hr = HWOSchApiBridge::CreateClosedContour(ctx_, Flat(o.contour), U("HWO_HOLE_" + o.name), spC);
  if (FAILED(hr)) { msg = Hr(hr, "CreateClosedContour"); return false; }
  hr = HWOSchApiBridge::AddOpening3D(ctx_, it->second, spC, U(o.name), spOp);
  if (FAILED(hr)) {
    msg = Hr(hr, "AddOpening3D") + " at " + std::string(HWOSchApiBridge::LastOpeningStep().ConvertToChar());
    CATBaseUnknown_var spO = spOp, spCt = spC; HWOSfdApiBridge::DeleteObject(ctx_, spO); HWOSfdApiBridge::DeleteObject(ctx_, spCt);   // v02.4
    return false; }
  return true;
}

bool HWOSchSfdBuilderCAA::Slot(const std::string& pid, const std::string& penId, const SlotReq& s, std::string& msg)
{
  auto it = panels_.find(pid); auto pen = stiffs_.find(penId);
  if (it == panels_.end() || pen == stiffs_.end()) { msg = "panel / 관통 보강재 없음"; return false; }
  CATIMmiMechanicalFeature_var spSlot;
  HRESULT hr = HWOSchApiBridge::AddSlot(ctx_, it->second, pen->second, U(s.slotType), U(s.name), spSlot);
  if (FAILED(hr)) { msg = Hr(hr, "AddSlot"); return false; }
  CATListOfCATUnicodeString nm, val; for (auto& kv : s.params) { nm.Append(U("HWO_" + kv.first)); val.Append(U(kv.second)); }
  HWOSfdApiBridge::SetTraceAttributes(ctx_, spSlot, nm, val);                // HWO slot parameters kept on the slot  [E] publisher
  return true;
}

bool HWOSchSfdBuilderCAA::Endcut(const std::string& sid, const EndcutReq& e, std::string& msg)
{
  auto it = stiffs_.find(sid); if (it == stiffs_.end()) { msg = "보강재 없음"; return false; }
  CATIMmiMechanicalFeature_var spE;
  HRESULT hr = HWOSchApiBridge::AddEndcut(ctx_, it->second, e.extremity, U(e.name), spE);
  if (FAILED(hr)) { msg = Hr(hr, "AddEndcut/InitByName") + " (" + e.name + ")"; return false; }
  return true;
}

bool HWOSchSfdBuilderCAA::End(bool commit, std::string& msg)
{
  HRESULT hr = HWOSfdApiBridge::EndTransaction(ctx_, commit ? 1 : 0);
  char b[128]; std::snprintf(b, sizeof b, "SRS planes used %d · ref planes %d%s", srsHits_, refPlanes_, commit ? "" : " · rolled back"); msg = b;
  return SUCCEEDED(hr);
}

// ===================================================================== SDD
bool HWOSchSddBuilderCAA::Begin(const BuildOptions& o, std::string& msg)
{
  opt_ = o; CATUnicodeString m; CATIPLMNavOccurrence_var noRoot;
  if (FAILED(HWOSddApiBridge::Init(ctx_, noRoot, U(""), U("HWO_SDD_Ref"), m))) { msg = std::string("SDD root 없음: ") + m.ConvertToChar(); return false; }
  HWOSddApiBridge::BeginTransaction(ctx_);
  char b[96]; std::snprintf(b, sizeof b, "SDD root OK · SRS planes indexed: %d", ctx_.srs.srsNames.Size()); msg = b; return true;
}

bool HWOSchSddBuilderCAA::Plane(const PlaneReq& p, std::string& id, std::string& msg)
{
  id = "PL" + std::to_string(++n_);
  if (p.axisPlane) {
    double pt[3] = { 0, 0, 0 }; int ai = AxIdx(p.axis); pt[ai] = p.value; CATUnicodeString nm; double dist = 0; HWOSddGeomRef g;
    if (SUCCEEDED(HWOSfdApiBridge::ConvertToSrs(ctx_.srs, pt, ai, nm, dist)) && std::fabs(dist) <= opt_.tol && HWOSddApiBridge::FindSrsPlane(ctx_, nm, g) == S_OK) { planes_[id] = g; srsHits_++; return true; }
  }
  HWOSddGeomRef g;
  HRESULT hr = HWOSddApiBridge::CreateRefPlane(ctx_, p.normal[0], p.normal[1], p.normal[2], p.d, U(p.name), g);
  if (FAILED(hr) || !g.IsValid()) { msg = Hr(hr, "CreateRefPlane (SDD)"); return false; }
  planes_[id] = g; refPlanes_++; return true;
}

bool HWOSchSddBuilderCAA::Panel(const PanelReq& p, std::string& id, std::string& msg)
{
  id = "PN" + std::to_string(++n_);
  HWOSfdPanelSpec sp; sp.name = U(p.name); sp.thicknessMm = p.thickness; sp.throwOrientation = HWOSchApiBridge::Orient(p.throwDir);
  sp.material = U(p.material); sp.category = U(p.category);
  std::vector<HWOSddGeomRef> lim;
  for (auto& l : p.limitIds) { auto it = planes_.find(l); if (it == planes_.end()) { msg = "limit plane " + l + " 없음"; return false; } lim.push_back(it->second); }
  auto sup = planes_.find(p.supportId); if (sup == planes_.end()) { msg = "support 없음"; return false; }
  HWOSddObject obj;
  HRESULT hr = HWOSddApiBridge::CreatePlateProduct(ctx_, 1, sup->second, lim, sp, obj);
  if (FAILED(hr) || !obj.IsValid()) { msg = Hr(hr, "CreatePlateProduct (panel)"); return false; }
  HWOSchApiBridge::SetLimitSides(obj.spFunction, p.limitSide);               // [E] index base
  panels_[id] = obj; return true;
}

bool HWOSchSddBuilderCAA::Plates(const std::string& pid, const std::vector<std::string>& cutIds, const std::vector<PlateReq>& pl, std::string& msg)
{
  auto it = panels_.find(pid); if (it == panels_.end()) { msg = "panel 없음"; return false; }
  std::vector<HWOSddGeomRef> cuts; for (auto& c : cutIds) { auto f = planes_.find(c); if (f != planes_.end()) cuts.push_back(f->second); }
  HRESULT hr = HWOSddApiBridge::GeneratePlates(ctx_, it->second, cuts);
  if (FAILED(hr)) { msg = Hr(hr, "GeneratePlates (SDD)"); return false; }
  bool differ = false; for (auto& q : pl) if (std::fabs(q.thickness - pl[0].thickness) > 1e-6 || q.material != pl[0].material) differ = true;
  msg = differ ? "SDD: 판 두께 / 재질이 판마다 다름 — 패널 값으로 생성, 판별 값은 보고서 참조 [D]" : "";
  return true;
}

bool HWOSchSddBuilderCAA::Stiffener(const std::string& pid, const StiffReq& s, std::string& id, std::string& msg)
{
  id = "ST" + std::to_string(++n_);
  auto it = panels_.find(pid); if (it == panels_.end()) { msg = "panel 없음"; return false; }
  double a[3] = { s.a[0], s.a[1], s.a[2] }, b[3] = { s.b[0], s.b[1], s.b[2] };
  HWOSddGeomRef line; HRESULT hr = HWOSddApiBridge::CreateRefLine(ctx_, a, b, U("HWO_TRACE_" + s.name), line);
  if (FAILED(hr) || !line.IsValid()) { msg = Hr(hr, "CreateRefLine (SDD)"); return false; }
  HWOSddObject stf;
  hr = HWOSddApiBridge::CreateStiffenerOnCurve(ctx_, it->second, line, StiffSpec(s), stf, 0);   // trace = exact moulded length
  if (FAILED(hr) || !stf.IsValid()) { msg = Hr(hr, "CreateStiffenerOnCurve (SDD)") + " (section " + s.section + ")"; return false; }
  stiffs_[id] = stf; return true;
}

bool HWOSchSddBuilderCAA::Opening(const std::string& pid, const OpeningReq& o, std::string& msg)
{
  auto it = panels_.find(pid); if (it == panels_.end()) { msg = "panel 없음"; return false; }
  HWOSddGeomRef c; HRESULT hr = HWOSchApiBridge::CreateClosedContourSdd(ctx_, Flat(o.contour), U("HWO_HOLE_" + o.name), c);
  if (FAILED(hr)) { msg = Hr(hr, "CreateClosedContour (SDD)"); return false; }
  CATIMmiMechanicalFeature_var spOp; hr = HWOSchApiBridge::AddOpening3DSdd(ctx_, it->second, c, U(o.name), spOp);
  if (FAILED(hr)) { msg = Hr(hr, "AddOpening3D (SDD)"); return false; }
  return true;
}

bool HWOSchSddBuilderCAA::Slot(const std::string& pid, const std::string& penId, const SlotReq& s, std::string& msg)
{
  auto it = panels_.find(pid); auto pen = stiffs_.find(penId);
  if (it == panels_.end() || pen == stiffs_.end()) { msg = "panel / 관통 보강재 없음"; return false; }
  CATIMmiMechanicalFeature_var spSlot;
  HRESULT hr = HWOSchApiBridge::AddSlot(ctx_.ref, it->second.spFunction, pen->second.spFunction, U(s.slotType), U(s.name), spSlot);
  if (FAILED(hr)) { msg = Hr(hr, "AddSlot (SDD)"); return false; }
  CATListOfCATUnicodeString nm, val; for (auto& kv : s.params) { nm.Append(U("HWO_" + kv.first)); val.Append(U(kv.second)); }
  HWOSfdApiBridge::SetTraceAttributes(ctx_.ref, spSlot, nm, val);
  return true;
}

bool HWOSchSddBuilderCAA::Endcut(const std::string& sid, const EndcutReq& e, std::string& msg)
{
  auto it = stiffs_.find(sid); if (it == stiffs_.end()) { msg = "보강재 없음"; return false; }
  CATIMmiMechanicalFeature_var spE;
  HRESULT hr = HWOSchApiBridge::AddEndcut(ctx_.ref, it->second.spFunction, e.extremity, U(e.name), spE);
  if (FAILED(hr)) { msg = Hr(hr, "AddEndcut/InitByName (SDD)") + " (" + e.name + ")"; return false; }
  return true;
}

bool HWOSchSddBuilderCAA::End(bool commit, std::string& msg)
{
  HRESULT hr = HWOSddApiBridge::EndTransaction(ctx_, commit ? 1 : 0);
  if (commit) HWOSddApiBridge::UpdateAll(ctx_);
  char b[128]; std::snprintf(b, sizeof b, "SRS planes used %d · ref planes %d%s", srsHits_, refPlanes_, commit ? "" : " · rolled back"); msg = b;
  return SUCCEEDED(hr);
}
