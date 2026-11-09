// HWOPidWriter.cpp (v01) — HWOPID::Plan → CATIA drawing objects. See HWOPidCatia.h for the tags.
#include "HWOPidCatia.h"
// Drafting  [C] DraftingUseItf / CATDraftingGenUseItf
#include "CATIDftSheet.h"
#include "CATIDftView.h"
#include "CATIDftGenViewFactory.h"
#include "CATIDftGenViewModification.h"
#include "CATIDftGenViewUpdate.h"
#include "CATIUnknownList.h"
// Annotation  [C] CATAnnotationUseItf
#include "CATIDftBaseAnnotationFactory.h"
#include "CATIDftText.h"
#include "CATIDftTextProperties.h"
#include "CATIDftAnnotation.h"
#include "CATIDftElementWithLeader.h"
#include "CATIDftLeader.h"
#include "CATIDftDimensionFactory.h"
#include "CATIDftDimensionReference.h"
#include "CATIDrwDimDimension.h"
#include "CATDimDefinition.h"
// 2D elements in the view  [C] CATSketcherUseItf
#include "CATISktUse2DWFFactory.h"
#include "CATMathPlane.h"
#include "CATMathPoint.h"
#include "CATMathVector.h"
#include "CATMathPoint2D.h"
#include "CATUnicodeString.h"
#include <cmath>
#include <cstdlib>

using namespace HWOPID;
static const double PI = 3.14159265358979323846;

static DftFrameType Frame(int f)                  // [C] DftFrameType values
{
  switch (f) { case 1: return DftRectangle; case 2: return DftCircle; case 3: return DftRightFlag; case 4: return DftTriangle; case 5: return DftOblong; default: return DftNone; }
}

struct Ctx {
  CATIDftView *view = NULL;
  CATIDftBaseAnnotationFactory *ann = NULL;
  CATIDftDimensionFactory *dim = NULL;
  CATISktUse2DWFFactory *geo = NULL;
  double k = 1.0;                                 // plan coordinates (model mm) → view coordinates
  bool angDeg = false;
  int texts = 0, leaders = 0, lines = 0, circles = 0, dims = 0, fail = 0;
  void P(const V2 &a, double o[2]) const { o[0] = a.u * k; o[1] = a.v * k; }
  void Release() { if (ann) ann->Release(); if (dim) dim->Release(); if (geo) geo->Release(); if (view) view->Release(); ann = NULL; dim = NULL; geo = NULL; view = NULL; }
};

static void WriteText(Ctx &c, const PText &t)
{
  // the plan gives the box centre; CATIA text position = anchor (default bottom-left [E]) → shift by the rotated half box
  double a = t.angleDeg * PI / 180.0, hw = 0.5 * t.w * c.k, hh = 0.5 * t.h * c.k;
  double pos[2]; c.P(t.pos, pos);
  pos[0] -= hw * std::cos(a) - hh * std::sin(a); pos[1] -= hw * std::sin(a) + hh * std::cos(a);
  CATMathPoint2D p2(pos[0], pos[1]);
  CATIDftText_var txt;
  if (FAILED(c.ann->CreateText(p2, txt)) || !txt) { ++c.fail; return; }             // [C] CreateText(CATMathPoint2D&, CATIDftText_var&)
  CATUnicodeString s(t.text.c_str()); txt->SetString(s);                            // [C] ; '\n' = new line [E]
  CATIDftTextProperties *tp = NULL;
  if (SUCCEEDED(txt->QueryInterface(IID_CATIDftTextProperties, (void **)&tp)) && tp) {
    tp->SetFontSize(t.height);                                                      // [C] ; [E] sheet mm in a scaled view
    if (t.frame) tp->SetFrameType(Frame(t.frame));                                  // [C]
    if (t.underline) tp->SetUnderline(TRUE);
    tp->Release();
  }
  CATIDftAnnotation *an = NULL;
  if (std::fabs(t.angleDeg) > 1e-6 && SUCCEEDED(txt->QueryInterface(IID_CATIDftAnnotation, (void **)&an)) && an) {
    an->SetOrientation(c.angDeg ? t.angleDeg : a);                                  // [C] ; [E] unit (HWO_PID_ANGLE_DEG=1 → degrees)
    an->Release();
  }
  if (t.leader) {
    CATIDftElementWithLeader *el = NULL;
    if (SUCCEEDED(txt->QueryInterface(IID_CATIDftElementWithLeader, (void **)&el)) && el) {
      double to[2]; c.P(t.leaderTo, to);
      CATIDftLeader *ld = NULL;
      if (SUCCEEDED(el->AddLeader(0, to, &ld, FULLCIRCLE)) && ld) { ++c.leaders; ld->Release(); }   // [C] AddLeader(int, double[2], CATIDftLeader**, CATSymbolType) ; [E] anchor index 0, FULLCIRCLE
      el->Release();
    }
  }
  ++c.texts;
}

static CATBaseUnknown_var Line2D(Ctx &c, const V2 &a, const V2 &b)
{
  double p0[2], p1[2]; c.P(a, p0); c.P(b, p1);
  CATBaseUnknown_var l = c.geo->CreateLine(p0, p1);                                 // [C] CreateLine(double*, double*)
  if (!l) ++c.fail; else ++c.lines;
  return l;
}

static void WriteDim(Ctx &c, const PDim &d)
{
  // reference = short trace of the reference plane from the dimension row to the item level; target = 2D point on the item  [D] UC CAADrwCreateDim
  V2 r0 = d.dir == 'H' ? V2(d.ref0.u, d.lineOffset) : V2(d.lineOffset, d.ref0.v);
  V2 r1 = d.dir == 'H' ? V2(d.ref0.u, d.pt.v) : V2(d.pt.u, d.ref0.v);
  CATBaseUnknown_var ref = Line2D(c, r0, r1);
  double pp[2]; c.P(d.pt, pp);
  CATBaseUnknown_var pt = c.geo->CreatePoint(pp);                                   // [C] CreatePoint(double*)
  if (!ref || !pt) { ++c.fail; return; }
  CATListPtrCATIDftDimensionReference sel;
  CATIDftDimensionReference_var h1, h2;
  double rm[2]; c.P(V2((r0.u + r1.u) * 0.5, (r0.v + r1.v) * 0.5), rm);
  CATMathPoint2D pk1(rm[0], rm[1]), pk2(pp[0], pp[1]);
  if (SUCCEEDED(c.dim->CreateDimensionReference(ref, pk1, h1))) sel.Append(h1);      // [C]
  if (SUCCEEDED(c.dim->CreateDimensionReference(pt, pk2, h2))) sel.Append(h2);
  if (sel.Size() != 2) { ++c.fail; return; }
  CATDimDefinition def;
  def.DimensionType = DrwDimDistance;                                               // [C]
  def.Orientation = DrwDimAuto;                                                     // [C] ; [E] horizontal / vertical value names → Auto + OrientationAngle
  def.OrientationAngle = d.dir == 'H' ? 0.0 : PI / 2.0;                              // [E] radians
  double loc[2]; c.P(d.dir == 'H' ? V2((d.ref0.u + d.pt.u) * 0.5, d.lineOffset) : V2(d.lineOffset, (d.ref0.v + d.pt.v) * 0.5), loc);
  def.SetLocationPoint(loc);                                                        // [C]
  CATIDrwDimDimension_var dm;
  if (SUCCEEDED(c.dim->CreateDimension(sel, &def, dm)) && dm) ++c.dims; else ++c.fail;   // [C]
}

HRESULT HWOPidWriter::Write(const Plan &P, const Rule &R, CATIDftSheet *iSheet, CATIUnknownList *iLinks, HWOPidLog &log)
{
  if (!iSheet || !iLinks) return E_INVALIDARG;
  CATIDftGenViewFactory *fac = NULL;
  if (FAILED(iSheet->QueryInterface(IID_CATIDftGenViewFactory, (void **)&fac)) || !fac) { log.Err("sheet has no CATIDftGenViewFactory"); return E_FAIL; }   // [C] UC CAADrwCreateGenView
  const char *ad = getenv("HWO_PID_ANGLE_DEG");
  int total = 0, totalFail = 0;

  for (const PView &pv : P.views) {
    const ViewDef &d = pv.def;
    Ctx c; c.k = R.viewCoordScaled ? d.scale : 1.0; c.angDeg = ad && *ad == '1';
    // ---- generative view: projection plane through the area centre, U/V = sheet right/up  [C] CreateFrontView
    CATMathPlane plane(CATMathPoint(pv.o.x, pv.o.y, pv.o.z), CATMathVector(pv.U.x, pv.U.y, pv.U.z), CATMathVector(pv.V.x, pv.V.y, pv.V.z));   // [D] constructor (origin, dir1, dir2)
    double org[2] = { d.sheetPos.u, d.sheetPos.v };
    CATUnicodeString style(" ");
    if (FAILED(fac->CreateFrontView(org, plane, iLinks, &c.view, style, FALSE, NULL, FALSE)) || !c.view) { log.Err("view " + d.name + ": CreateFrontView failed"); continue; }   // [C] ; [E] the two CATBoolean (update, ...)
    CATUnicodeString nm(d.name.c_str());
    wchar_t wname[512] = { 0 }; if (nm.GetLengthInChar() < 500) nm.ConvertToWChar(wname);   // [E] CATUnicodeString::ConvertToWChar(wchar_t*)
    c.view->SetViewName(wname);                                                     // [C] SetViewName(wchar_t*)
    c.view->SetScale(d.scale);                                                      // [C]
    // ---- area volume = clipping box  [C] AddClippingBox ; [E] meaning of the 4 points (origin + 3 corners on X, Y, Z)
    CATIDftGenViewModification *mod = NULL;
    if (SUCCEEDED(c.view->QueryInterface(IID_CATIDftGenViewModification, (void **)&mod)) && mod) {
      CATMathPoint p0(d.boxMin.x, d.boxMin.y, d.boxMin.z), px(d.boxMax.x, d.boxMin.y, d.boxMin.z), py(d.boxMin.x, d.boxMax.y, d.boxMin.z), pz(d.boxMin.x, d.boxMin.y, d.boxMax.z);
      if (FAILED(mod->AddClippingBox(p0, px, py, pz, FALSE))) log.Warn("view " + d.name + ": clipping box refused (whole model is projected)");
      mod->Release();
    }
    CATIDftGenViewUpdate *up = NULL;
    if (SUCCEEDED(c.view->QueryInterface(IID_CATIDftGenViewUpdate, (void **)&up)) && up) { up->Update((DftGenUpdate)0); up->Release(); }   // [C] Update(DftGenUpdate) ; [E] enum value 0
    // ---- dress-up in this view
    c.view->Activate();                                                             // [C] 2D elements need the current view (UC CreateDim)
    c.view->QueryInterface(IID_CATIDftBaseAnnotationFactory, (void **)&c.ann);       // [C] a drafting view implements it
    c.view->QueryInterface(IID_CATIDftDimensionFactory, (void **)&c.dim);            // [C]
    c.view->QueryInterface(IID_CATISktUse2DWFFactory, (void **)&c.geo);              // [C] a view inherits from sketch
    if (!c.ann || !c.dim || !c.geo) { log.Err("view " + d.name + ": annotation / dimension / 2D factory missing"); c.Release(); continue; }

    for (auto &l : P.lines) if (l.view == d.name) Line2D(c, l.a, l.b);
    for (auto &ci : P.circles) if (ci.view == d.name) {
      double cc[2]; c.P(ci.c, cc);
      CATBaseUnknown_var g = c.geo->CreateCircle(cc, ci.r * c.k);                    // [C] CreateCircle(double*, double)
      if (!g) ++c.fail; else ++c.circles;
    }
    for (auto &t : P.texts) if (t.view == d.name) WriteText(c, t);
    for (auto &dm : P.dims) if (dm.view == d.name) WriteDim(c, dm);

    log.Info("view " + d.name + ": texts " + std::to_string(c.texts) + " (leaders " + std::to_string(c.leaders) + "), lines " + std::to_string(c.lines) +
             ", circles " + std::to_string(c.circles) + ", dimensions " + std::to_string(c.dims) + (c.fail ? ", FAILED " + std::to_string(c.fail) : std::string()));
    total += c.texts + c.lines + c.circles + c.dims; totalFail += c.fail;
    c.Release();
  }
  fac->Release();
  if (totalFail) log.Warn(std::to_string(totalFail) + " objects could not be created");
  return totalFail ? S_FALSE : S_OK;
}
