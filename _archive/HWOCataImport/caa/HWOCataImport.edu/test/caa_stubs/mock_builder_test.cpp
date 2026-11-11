// mock_builder_test.cpp (v03, v04: gUIActive hook) — runs HWOCataBuilderCAA::Build on every BuildScript of a file (default: all 24,381
// components) against recording stubs. Checks the builder logic: every token / formula input resolves to a
// parameter, every operation produces its CATIA features, counts per feature type. Not the real CATIA behaviour.
#include "HWOCataBuilderCAA.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>

static CATBaseUnknown gObj;
static Var<CATBaseUnknown> Obj() { return Var<CATBaseUnknown>(&gObj); }
struct Rec { long lengths = 0, reals = 0, angles = 0, strings = 0, formulas = 0, programs = 0, inputs = 0, points = 0, dirs = 0, lines = 0, circles = 0,
             planes = 0, polylines = 0, lofts = 0, spheres = 0, pads = 0, pockets = 0, shafts = 0, grooves = 0, closes = 0, axes = 0, ports = 0, dts = 0,
             assoc = 0, published = 0, nullInputs = 0; } R;
unsigned long CATBaseUnknown::Release() { return 0; }
HRESULT CATReturnError(CATError*) { return E_FAIL; }
// v04: gUIActive = true simulates a UI-active 3D Part (used by mock_cmd_test.cpp); default as v03 (no editor)
bool gUIActive = false; static int gPathStep = 0;
void CATPathElement::InitToLeafElement() { gPathStep = 0; }
CATBaseUnknown* CATPathElement::NextFatherElement() { return gUIActive && gPathStep++ == 0 ? &gObj : NULL; }
CATFrmEditor* CATFrmEditor::GetCurrentEditor() { static CATFrmEditor e; return gUIActive ? &e : NULL; }
CATPathElement CATFrmEditor::GetUIActiveObject() { return CATPathElement(); }
HRESULT CATIPLMNavOccurrence::GetRelatedReference(CATIPLMNavReference*&) { return E_FAIL; }
void CATIAlias::SetAlias(const CATUnicodeString&) {}
HRESULT DataCommonProtocolServices::Update(const CATIUseEntity_var&) { return S_OK; }
CATICkeParm_var CATICkeParmFactory::CreateLength(const CATUnicodeString&, const double) { R.lengths++; return Obj(); }
CATICkeParm_var CATICkeParmFactory::CreateReal(const CATUnicodeString&, const double) { R.reals++; return Obj(); }
CATICkeParm_var CATICkeParmFactory::CreateAngle(const CATUnicodeString&, const double) { R.angles++; return Obj(); }
CATICkeParm_var CATICkeParmFactory::CreateString(const CATUnicodeString&, const CATUnicodeString&) { R.strings++; return Obj(); }
void CATIParmPublisher::AppendElement(const CATBaseUnknown_var&) { R.published++; }
static void CheckList(const CATCkeListOfParm l) { for (size_t i = 0; i < l->v.size(); i++) { R.inputs++; if (!l->v[i]) R.nullInputs++; } }
CATICkeRelation_var CATICkeRelationFactory::CreateFormula(const CATUnicodeString&, const CATUnicodeString&, const CATUnicodeString&, const CATICkeParm_var& o,
  const CATCkeListOfParm l, const CATUnicodeString&, const CATIParmPublisher_var&, const CATCke::Boolean&) { R.formulas++; if (!o) R.nullInputs++; CheckList(l); return Obj(); }
CATICkeRelation_var CATICkeRelationFactory::CreateProgram(const CATUnicodeString&, const CATUnicodeString&, const CATUnicodeString&, const CATCkeListOfParm l,
  const CATUnicodeString&, const CATIParmPublisher_var&, const CATCke::Boolean&) { R.programs++; CheckList(l); return Obj(); }
CATIDesignTable_var CATICkeRelationFactory::CreateDesignTable(const CATUnicodeString&, const CATUnicodeString&, const CATUnicodeString&, int, int) { R.dts++; return Obj(); }
CATIDesignTable::DTError CATIDesignTable::AddAssociation(const CATUnicodeString&, const CATICkeParm_var&) { R.assoc++; return CATNoError; }
CATIDesignTable::DTError CATIDesignTable::SetCurrentConfiguration(const int) { return CATNoError; }
HRESULT CATIMmiMechanicalFeature::GetPrtContainer(CATIMmiPrtContainer_var& c) { c = Obj(); return S_OK; }
HRESULT CATIMmiUseSetFactory::CreateGeometricalSet(const CATUnicodeString&, const CATIMmiMechanicalFeature_var&, CATIMmiMechanicalFeature_var& o, int) { o = Obj(); return S_OK; }
HRESULT CATIMf3DAxisSystemFactory::CreateAxisSystem(const CATICkeParm_var c[4][3], CATIMf3DAxisSystem_var& o)
{ for (int i = 0; i < 4; i++) for (int k = 0; k < 3; k++) if (!c[i][k]) return E_INVALIDARG; R.axes++; o = Obj(); return S_OK; }
CATIGSMUsePointCoord_var CATIGSMUseFactory::CreatePoint(const CATICkeParm_var a, const CATICkeParm_var b, const CATICkeParm_var c) { if (!a || !b || !c) return NULL_var; R.points++; return Obj(); }
CATIGSMUseDirection_var CATIGSMUseFactory::CreateDirection(const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var) { R.dirs++; return Obj(); }
CATIGSMUseLinePtDir_var CATIGSMUseFactory::CreateLine(const CATIMmiMechanicalFeature_var p, const CATIGSMUseDirection_var d, const CATICkeParm_var, const CATICkeParm_var,
  const CATGSMOrientation, const CATIMmiMechanicalFeature_var) { if (!p || !d) return NULL_var; R.lines++; return Obj(); }
CATIGSMUseCircleCenterAxis_var CATIGSMUseFactory::CreateCircle(const CATIMmiMechanicalFeature_var a, const CATIMmiMechanicalFeature_var p, const CATICkeParm_var r, CATBoolean)
{ if (!a || !p || !r) return NULL_var; R.circles++; return Obj(); }
CATIGSMUsePlaneEquation_var CATIGSMUseFactory::CreatePlane(const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var) { R.planes++; return Obj(); }
CATIGSMUsePolyline_var CATIGSMUseFactory::CreatePolyline(const CATLISTV(CATIMmiMechanicalFeature_var)& l, const CATCkeListOf(Parm)& r, const CATIMmiMechanicalFeature_var)
{ if (l.v.size() < 3 || r.v.size() != l.v.size()) return NULL_var; R.polylines++; return Obj(); }
HRESULT CATIGSMUsePolyline::SetClosure(const CATBoolean) { return S_OK; }
CATIGSMUseLoft_var CATIGSMUseFactory::CreateLoft(const CATLISTV(CATIMmiMechanicalFeature_var)& s, const CATLISTV(CATIMmiMechanicalFeature_var)&) { if (s.v.size() != 2) return NULL_var; R.lofts++; return Obj(); }
CATIGSMUseSphere_var CATIGSMUseFactory::CreateSphere(const CATIMmiMechanicalFeature_var, const CATIMmiMechanicalFeature_var, const CATICkeParm_var, const CATICkeParm_var,
  const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var) { R.spheres++; return Obj(); }
HRESULT CATIGSMUseProceduralView::InsertInProceduralView(const CATIMmiMechanicalFeature_var&, CATBoolean, const CATIMmiMechanicalFeature_var&) { return S_OK; }
CATIMmiMechanicalFeature_var CATIPdgUsePrtFactory::CreatePad(const CATBaseUnknown_var& p) { if (!p) return NULL_var; R.pads++; return Obj(); }
CATIMmiMechanicalFeature_var CATIPdgUsePrtFactory::CreatePocket(const CATBaseUnknown_var& p) { if (!p) return NULL_var; R.pockets++; return Obj(); }
CATIMmiMechanicalFeature_var CATIPdgUsePrtFactory::CreateShaft(const CATBaseUnknown_var& p) { if (!p) return NULL_var; R.shafts++; return Obj(); }
CATIMmiMechanicalFeature_var CATIPdgUsePrtFactory::CreateGroove(const CATBaseUnknown_var& p) { if (!p) return NULL_var; R.grooves++; return Obj(); }
CATIMmiMechanicalFeature_var CATIPdgUsePrtFactory::CreateCloseSurface(const CATBaseUnknown_var p) { if (!p) return NULL_var; R.closes++; return Obj(); }
void CATIPdgUsePrism::ModifyDirection(const CATBaseUnknown_var&) {}
void CATIPdgUsePrism::ModifyStartType(int) {}
void CATIPdgUsePrism::ModifyStartOffset(double) {}
void CATIPdgUsePrism::ModifyEndType(int) {}
void CATIPdgUsePrism::ModifyEndInit(const CATBaseUnknown_var&) {}
void CATIPdgUseRevol::ModifyAxis(const CATBaseUnknown_var&) {}
void CATIPdgUseRevol::ModifyStartAngle(double) {}
void CATIPdgUseRevol::ModifyEndAngle(double) {}
CATICkeParm_var CATIPdgUseRevol::GetEndAngleParm() { return Obj(); }
static CATIPipPipingPortRef gPort;
HRESULT CATIPipPartReference::CreatePort(const CATMathPoint&, const CATMathVector& a, const CATMathVector& o, const CATIPipPipingPortRef::CATPipGeomPortTypeEnum&,
  const CATUnicodeString&, CATIPipPipingPortRef*& p, CATMathPoint*)
{ double d = a.x * o.x + a.y * o.y + a.z * o.z; if (d > 1e-6 || d < -1e-6) return E_INVALIDARG; R.ports++; p = &gPort; return S_OK; }   // [C] E_INVALIDARG when not orthogonal

int main(int argc, char **argv)
{
  const char *path = argc > 1 ? argv[1] : "all.build";
  std::ifstream f(path); if (!f) { fprintf(stderr, "cannot open %s\n", path); return 2; }
  std::string line; std::vector<std::string> cur; long comps = 0, ok = 0, remarks = 0, failed = 0, catErr = 0, builderErr = 0;
  long opPad = 0, opPocket = 0, opShaft = 0, opGroove = 0, opLoft = 0, opSphere = 0, axesN = 0, conns = 0, vars = 0;
  std::map<std::string, long> errKinds;
  while (std::getline(f, line))
  {
    cur.push_back(line);
    if (line != "END") continue;
    HWOCata::Script s; std::string err;
    if (!HWOCata::ParseScript(cur, s, err)) { fprintf(stderr, "parse: %s\n", err.c_str()); return 1; }
    cur.clear(); comps++;
    for (size_t i = 0; i < s.ops.size(); i++)
    {
      const std::string &k = s.ops[i].kind; bool n = s.ops[i].neg;
      if (k == "PAD") (n ? opPocket : opPad)++; else if (k == "SHAFT") (n ? opGroove : opShaft)++; else if (k == "LOFT") opLoft++; else opSphere++;
    }
    for (size_t i = 0; i < s.axes.size(); i++) { axesN++; if (!s.axes[i].conn.empty()) conns++; }
    vars += (long)s.vars.size();
    HWOCataBuildContext ctx; std::string msg;
    CATIMmiMechanicalFeature_var part = Obj();
    if (FAILED(HWOCataBuilderCAA::InitFromPart(ctx, part, msg))) { fprintf(stderr, "init: %s\n", msg.c_str()); return 1; }
    ctx.spPipePart = Obj(); ctx.workDir = "/tmp";
    HWOCataBuildReport rep;
    HRESULT hr = HWOCataBuilderCAA::Build(ctx, s, NULL, 0, rep);
    if (!s.errors.empty()) catErr++;
    size_t own = 0;
    for (size_t i = 0; i < rep.errors.size(); i++) if (rep.errors[i].compare(0, 10, "catalogue:") != 0) { own++; std::string k = rep.errors[i].substr(0, rep.errors[i].find(' ')); errKinds[k]++;
        if (errKinds[k] < 4) fprintf(stderr, "%s: %s\n", s.comp.c_str(), rep.errors[i].c_str()); }
    if (own) builderErr++;
    if (FAILED(hr)) failed++; else if (hr == S_FALSE) remarks++; else ok++;
  }
  printf("components %ld  build OK %ld  with remarks %ld  failed %ld  (catalogue errors %ld, builder errors %ld)\n", comps, ok, remarks, failed, catErr, builderErr);
  printf("script ops: PAD %ld POCKET %ld SHAFT %ld GROOVE %ld LOFT %ld SPHERE %ld | P-points %ld connectors %ld | VAR %ld\n", opPad, opPocket, opShaft, opGroove, opLoft, opSphere, axesN, conns, vars);
  printf("CATIA calls: Pad %ld Pocket %ld Shaft %ld Groove %ld GSD-Loft %ld GSD-Sphere %ld CloseSurface %ld | AxisSystem %ld Port %ld\n", R.pads, R.pockets, R.shafts, R.grooves, R.lofts, R.spheres, R.closes, R.axes, R.ports);
  printf("Knowledge: Formula %ld Rule %ld inputs %ld (null %ld) | Length %ld Real %ld Angle %ld String %ld | published %ld\n", R.formulas, R.programs, R.inputs, R.nullInputs, R.lengths, R.reals, R.angles, R.strings, R.published);
  printf("GSD: Point %ld Direction %ld Line %ld Circle %ld Plane %ld Polyline %ld\n", R.points, R.dirs, R.lines, R.circles, R.planes, R.polylines);
  for (std::map<std::string, long>::iterator it = errKinds.begin(); it != errKinds.end(); ++it) printf("builder error kind '%s': %ld\n", it->first.c_str(), it->second);
  bool pass = failed == 0 && builderErr == 0 && R.nullInputs == 0 && R.pads == opPad && R.pockets == opPocket && R.shafts == opShaft && R.grooves == opGroove &&
              R.lofts == opLoft && R.spheres == opSphere && R.closes == opLoft + opSphere && R.ports == conns;
  printf("%s\n", pass ? "MOCK BUILD PASS" : "MOCK BUILD FAIL");
  return pass ? 0 : 1;
}
