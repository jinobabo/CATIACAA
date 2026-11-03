// mock_builder_test.cpp (v01) — runs HWOPipeNativeBuilder::Build on a Build script against recording stubs.
// Checks the builder logic, not CATIA: every REF / PART / PIPE / CONN produces its calls, every connection resolves to two built
// ports, and — from the values the builder passed to the API only (SetCoefficients, CreatePort, AddPoint) — both ports of every
// connection coincide in position and point in opposite directions.
#include "HWOPipeNativeBuilder.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

IID IID_CATIPrd3DPartReferenceFactory = { 1 }, IID_CATIPLMProducts = { 2 }, IID_CATIMmiPrtContainer = { 3 };
// ---- one recording object answers every interface ----
struct Obj : CATIPLMProducts { int kind = 0; std::string alias; double coef[12] = {1,0,0,0,1,0,0,0,1,0,0,0}; Obj *ref = NULL;
  std::vector<std::vector<double> > nodes; std::map<int, double> bend; Obj *end1 = NULL, *end2 = NULL; double p[3] = {0,0,0}, d[3] = {1,0,0}, u[3] = {0,0,1}; Obj *owner = NULL; };
static std::vector<std::unique_ptr<Obj> > gAll;
static Obj *New(int k) { gAll.emplace_back(new Obj); gAll.back()->kind = k; return gAll.back().get(); }
static Obj *O(const void *p) { return (Obj *)p; }
struct Rec { long refs = 0, parts3d = 0, prts = 0, sets = 0, points = 0, lines = 0, polylines = 0, lofts = 0, shafts = 0, pads = 0, closes = 0, ports = 0, adds = 0,
             positions = 0, pipes = 0, addPoints = 0, radii = 0, endPorts = 0, conns = 0, badConn = 0, revolAxis = 0, padOffset = 0; double maxGap = 0, worstDot = -1; } R;
enum { K_FACT = 1, K_REF, K_INST, K_PART, K_PIPEI, K_PIPER, K_PORT, K_FEAT };

unsigned long CATBaseUnknown::Release() { return 0; }
unsigned long CATBaseUnknown::AddRef() { return 0; }
HRESULT CATReturnError(CATError *) { return E_FAIL; }
void CATPathElement::InitToLeafElement() {}
CATBaseUnknown *CATPathElement::NextFatherElement() { return NULL; }
CATFrmEditor *CATFrmEditor::GetCurrentEditor() { return NULL; }
CATPathElement CATFrmEditor::GetUIActiveObject() { return CATPathElement(); }
HRESULT CATIPLMNavOccurrence::GetRelatedReference(CATIPLMNavReference *&) { return E_FAIL; }
void CATIAlias::SetAlias(const CATUnicodeString &s) { ((Obj *)(CATBaseUnknown *)this)->alias = s.s; }
CATUnicodeString CATIAlias::GetAlias() { return CATUnicodeString(((Obj *)(CATBaseUnknown *)this)->alias.c_str()); }
void CATOmbLifeCycleRootsBag::RemoveAll() {}
static Obj gDic; static Obj gType;
CATITypeDictionary_var CATGlobalFunctions::GetTypeDictionary() { return CATITypeDictionary_var(&gDic); }
HRESULT CATITypeDictionary::FindType(const CATUnicodeString &n, CATIType_var &t) { if (n.s.empty()) return E_FAIL; t = &gType; return S_OK; }
HRESULT CATPrdFactory::CreatePrdFactory(const IID &, void **o) { *o = (CATIPrd3DPartReferenceFactory *)New(K_FACT); return S_OK; }
HRESULT CATIPrd3DPartReferenceFactory::Create3DPart(CATIAdpEnvironment *, CATIType_var &t, CATListValCATICkeParm_var &a, CATListValCATICkeParm_var &b, CATIPLMProducts *&o)
{ if (!t || a.Size() || b.Size() || o) return E_INVALIDARG; o = New(K_REF); R.refs++; return S_OK; }
HRESULT CATIPrdAggregatedRepresentations::Iterator(CATIPrdIterator_var &it) { Obj *i = New(K_FEAT); i->owner = O(this); it = i; return S_OK; }
HRESULT CATIPrdIterator::Next(CATBaseUnknown_var &o) { Obj *i = O(this); if (i->kind != K_FEAT || i->ref) { o = NULL_var; return E_FAIL; } i->ref = i; o = New(K_FEAT); return S_OK; }
HRESULT CATIPLMNavRepReference::RetrieveApplicativeContainer(const CATUnicodeString &n, const IID &, void **o) { if (n.s != "CATPrtCont") return E_FAIL; *o = (CATIMmiPrtContainer *)New(K_FEAT); return S_OK; }
HRESULT CATIMmiPrtContainer::GetMechanicalPart(CATIMmiMechanicalFeature_var &p) { p = New(K_PART); R.prts++; return S_OK; }
HRESULT CATIMmiUseSetFactory::CreateGeometricalSet(const CATUnicodeString &, const CATIMmiMechanicalFeature_var &f, CATIMmiMechanicalFeature_var &o, int) { if (!f) return E_INVALIDARG; o = New(K_FEAT); R.sets++; return S_OK; }
HRESULT CATIGSMUseProceduralView::InsertInProceduralView(const CATIMmiMechanicalFeature_var &, CATBoolean, const CATIMmiMechanicalFeature_var &) { return S_OK; }
CATIGSMUsePointCoord_var CATIGSMUseFactory::CreatePoint(double *c) { Obj *p = New(K_FEAT); for (int k = 0; k < 3; k++) p->p[k] = c[k]; R.points++; return CATIGSMUsePointCoord_var(p); }
CATIGSMUseLinePtPt_var CATIGSMUseFactory::CreateLine(double *a, double *b) { if (std::fabs(a[0] - b[0]) + std::fabs(a[1] - b[1]) + std::fabs(a[2] - b[2]) < 1e-9) return NULL_var; R.lines++; return CATIGSMUseLinePtPt_var(New(K_FEAT)); }
CATIGSMUsePolyline_var CATIGSMUseFactory::CreatePolyline(const CATLISTV(CATIMmiMechanicalFeature_var) &l, const CATCkeListOf(Parm) &r, const CATIMmiMechanicalFeature_var)
{ if (l.v.size() < 3 || r.v.size() != l.v.size()) return NULL_var; for (size_t i = 0; i < l.v.size(); i++) if (!l.v[i]) return NULL_var; R.polylines++; return CATIGSMUsePolyline_var(New(K_FEAT)); }
HRESULT CATIGSMUsePolyline::SetClosure(const CATBoolean) { return S_OK; }
CATIGSMUseLoft_var CATIGSMUseFactory::CreateLoft(const CATLISTV(CATIMmiMechanicalFeature_var) &s, const CATLISTV(CATIMmiMechanicalFeature_var) &) { if (s.v.size() != 2) return NULL_var; R.lofts++; return CATIGSMUseLoft_var(New(K_FEAT)); }
CATIMmiMechanicalFeature_var CATIPdgUsePrtFactory::CreatePad(const CATBaseUnknown_var &p) { if (!p) return NULL_var; R.pads++; return CATIMmiMechanicalFeature_var(New(K_FEAT)); }
CATIMmiMechanicalFeature_var CATIPdgUsePrtFactory::CreateShaft(const CATBaseUnknown_var &p) { if (!p) return NULL_var; R.shafts++; return CATIMmiMechanicalFeature_var(New(K_FEAT)); }
CATIMmiMechanicalFeature_var CATIPdgUsePrtFactory::CreateCloseSurface(const CATBaseUnknown_var p) { if (!p) return NULL_var; R.closes++; return CATIMmiMechanicalFeature_var(New(K_FEAT)); }
void CATIPdgUsePrism::ModifyDirection(const CATMathDirection &) {}
void CATIPdgUsePrism::ModifyStartType(int) {}
void CATIPdgUsePrism::ModifyStartOffset(double) {}
void CATIPdgUsePrism::ModifyEndType(int) {}
void CATIPdgUsePrism::ModifyEndOffset(double h) { if (h > 0) R.padOffset++; }
void CATIPdgUseRevol::ModifyAxis(const CATBaseUnknown_var &a) { if (!!a) R.revolAxis++; }
void CATIPdgUseRevol::ModifyStartAngle(double) {}
void CATIPdgUseRevol::ModifyEndAngle(double) {}
CATICkeParm_var CATICkeParmFactory::CreateLength(const CATUnicodeString &, double v) { Obj *p = New(K_FEAT); p->p[0] = v; return CATICkeParm_var(p); }
void CATMathTransformation::SetCoefficients(const double c_[], CATLONG32 n) { for (int i = 0; i < 12 && i < n; i++) c[i] = c_[i]; }
HRESULT CATIPLMProducts::AddProduct(CATIPLMProducts *ref, CATBaseUnknown *&o, const IID &, CATPrdEditionParameters *) { if (!ref || o) return E_INVALIDARG; Obj *i = New(K_INST); i->ref = O(ref); o = i; R.adds++; return S_OK; }
HRESULT CATIMovable::SetPosition(const CATMathTransformation &t, const CATIMovable_var &) { Obj *i = O(this); for (int k = 0; k < 12; k++) i->coef[k] = t.c[k]; R.positions++; return S_OK; }
HRESULT CATIPipPartReference::CreatePort(const CATMathPoint &P, const CATMathVector &X, const CATMathVector &Z, const CATIPipPipingPortRef::CATPipGeomPortTypeEnum &, const CATUnicodeString &n,
  CATIPipPipingPortRef *&o, CATMathPoint *)
{ double dot = X.x * Z.x + X.y * Z.y + X.z * Z.z; if (std::fabs(dot) > 1e-6 || o) return E_INVALIDARG;     // [C] X and Z must be orthogonal
  Obj *p = New(K_PORT); p->p[0] = P.x; p->p[1] = P.y; p->p[2] = P.z; p->d[0] = X.x; p->d[1] = X.y; p->d[2] = X.z; p->owner = O(this); p->alias = n.s; o = (CATIPipPipingPortRef *)p; R.ports++; return S_OK; }
HRESULT CATIPipPartReference::ListPorts(CATLISTP(CATIPipPipingPortRef) &) { return S_OK; }
HRESULT CATIPipFactory::CreateFactory(CATIPipFactory *&o) { o = (CATIPipFactory *)New(K_FACT); return S_OK; }
HRESULT CATIPipFactory::CreateRigidPipe(CATIPipPipeInstance *&o, CATBaseUnknown *&f, CATIPipRigidPipeReference *&, CATListValCATICkeParm_var *&, CATOmbLifeCycleRootsBag &)
{ if (o || !f) return E_INVALIDARG; Obj *i = New(K_PIPEI); i->ref = New(K_PIPER); o = (CATIPipPipeInstance *)i; R.pipes++; return S_OK; }
HRESULT CATIPipPipeInstance::GetReference(CATBaseUnknown *&r) { r = O(this)->ref; return S_OK; }
HRESULT CATIPipRigidPipeReference::GetNumberOfNode(int &n) { n = (int)O(this)->nodes.size(); return S_OK; }
HRESULT CATIPipRigidPipeReference::AddPoint(CATIGSMUsePoint *&p, int i) { Obj *r = O(this); if (!p || i != (int)r->nodes.size()) return E_INVALIDARG; Obj *q = O(p); r->nodes.push_back(std::vector<double>(q->p, q->p + 3)); R.addPoints++; return S_OK; }
HRESULT CATIPipRigidPipeReference::GetInteriorNode(int i, CATIPipPipingPortRef *&o) { Obj *r = O(this); if (i < 2 || i >= (int)r->nodes.size()) return E_INVALIDARG; Obj *n = New(K_PORT); n->owner = r; n->p[0] = i; o = (CATIPipPipingPortRef *)n; return S_OK; }
HRESULT CATIPipRigidPipeReference::SetBendRadiusOfNode(CATIPipPipingPortRef *&n, CATICkeParm *&v) { if (!n || !v) return E_INVALIDARG; O(O(n)->owner)->bend[(int)O(n)->p[0]] = O(v)->p[0]; R.radii++; return S_OK; }
HRESULT CATIPipRigidPipeReference::GetEndPorts(CATIPipPipingPortRef *&a, CATIPipPipingPortRef *&b)
{ Obj *r = O(this); if (a || b || r->nodes.size() < 2) return E_INVALIDARG; Obj *e1 = New(K_PORT), *e2 = New(K_PORT); size_t n = r->nodes.size();
  for (int k = 0; k < 3; k++) { e1->p[k] = r->nodes[0][k]; e1->d[k] = r->nodes[0][k] - r->nodes[1][k]; e2->p[k] = r->nodes[n - 1][k]; e2->d[k] = r->nodes[n - 1][k] - r->nodes[n - 2][k]; }
  e1->owner = e2->owner = NULL; e1->kind = e2->kind = K_PORT; e1->alias = "End1"; e2->alias = "End2"; a = (CATIPipPipingPortRef *)e1; b = (CATIPipPipingPortRef *)e2; R.endPorts++; return S_OK; }
// world position of a port as CATIA would see it, from the recorded API values only
static void World(Obj *inst, Obj *port, double P[3], double D[3])
{
  if (inst->kind == K_PIPEI) { double L = 0; for (int k = 0; k < 3; k++) { P[k] = port->p[k]; D[k] = port->d[k]; L += D[k] * D[k]; } L = std::sqrt(L); for (int k = 0; k < 3; k++) D[k] /= L; return; }
  const double *c = inst->coef;
  for (int i = 0; i < 3; i++) { P[i] = c[i * 3] * port->p[0] + c[i * 3 + 1] * port->p[1] + c[i * 3 + 2] * port->p[2] + c[9 + i]; D[i] = c[i * 3] * port->d[0] + c[i * 3 + 1] * port->d[1] + c[i * 3 + 2] * port->d[2]; }
}
static void CheckPair(Obj *a, CATIPipPipingPortRef *pa, CATBaseUnknown *b, CATIPipPipingPortRef *pb)
{
  double A[3], DA[3], B[3], DB[3]; World(a, O(pa), A, DA); World(O(b), O(pb), B, DB);
  double g = std::sqrt((A[0] - B[0]) * (A[0] - B[0]) + (A[1] - B[1]) * (A[1] - B[1]) + (A[2] - B[2]) * (A[2] - B[2])), dd = DA[0] * DB[0] + DA[1] * DB[1] + DA[2] * DB[2];
  if (g > R.maxGap) R.maxGap = g; if (dd > R.worstDot) R.worstDot = dd;
  if (g > 0.5 || dd > -0.999) R.badConn++;
  R.conns++;
}
HRESULT CATIPipPartInstance::Connect(CATIPipPipingPortRef *a, CATBaseUnknown *b, CATIPipPipingPortRef *c) { if (!a || !b || !c) return E_INVALIDARG; CheckPair(O(this), a, b, c); return S_OK; }
HRESULT CATIPipPipeInstance::Connect(CATIPipPipingPortRef *&a, CATBaseUnknown *&b, CATIPipPipingPortRef *&c) { if (!a || !b || !c) return E_INVALIDARG; CheckPair(O(this), a, b, c); return S_OK; }

int main(int argc, char **argv)
{
  if (argc < 2) { fprintf(stderr, "usage: mock <file.hnb>\n"); return 2; }
  HWOPN::Plan P; std::string err;
  if (!HWOPN::ReadPlan(argv[1], P, err)) { fprintf(stderr, "READ ERROR %s\n", err.c_str()); return 1; }
  HWOPN::CheckResult C = HWOPN::Check(P);
  Obj *father = New(K_INST); HWOPNOptions opt; HWOPNReport rep;
  HRESULT hr = HWOPipeNativeBuilder::Build(P, CATIPLMProducts_var(father), opt, rep);
  // expected counts from the script
  long eOps[4] = {0, 0, 0, 0}, ePorts = 0, eParts = 0, ePipes = 0, eNodes = 0, eRadii = 0, eConns = 0; std::map<std::string, int> used;
  for (auto &L : P.lines) for (auto &Rn : L.runs) { for (auto &p : Rn.parts) { eParts++; used[p.ref]++; } for (auto &q : Rn.pipes) { ePipes++; eNodes += q.pts.size(); for (size_t i = 1; i + 1 < q.pts.size(); i++) if (q.pts[i].r > 0) eRadii++; } eConns += Rn.conns.size(); }
  for (auto &u : used) { const HWOPN::Ref *r = P.FindRef(u.first); for (auto &o : r->ops) eOps[o.op == "REV" ? 0 : o.op == "EXT" ? 1 : o.op == "LOFT" ? 2 : 3]++; ePorts += r->ports.size(); }
  printf("%s", rep.Text().substr(0, rep.Text().find("NOTE")).c_str());
  printf("expected : refs %zu  shaft %ld  pad %ld  loft %ld  env %ld  ports %ld  parts %ld  pipes %ld  nodes %ld  radii %ld  conns %ld\n", used.size(), eOps[0], eOps[1], eOps[2], eOps[3], ePorts, eParts, ePipes, eNodes, eRadii, eConns);
  printf("recorded : refs %ld  shaft %ld  pad %ld  loft %ld  close %ld  ports %ld  parts %ld (positions %ld)  pipes %ld  nodes %ld  radii %ld  conns %ld  axis %ld  padOffset %ld\n",
         R.refs, R.shafts, R.pads, R.lofts, R.closes, R.ports, R.adds, R.positions, R.pipes, R.addPoints, R.radii, R.conns, R.revolAxis, R.padOffset);
  printf("geometry : connections off (>0.5 mm or not opposite) %ld · max gap %.3f mm · worst direction dot %.5f  (script check: %d off)\n", R.badConn, R.maxGap, R.worstDot, C.connBad);
  bool ok = R.refs == (long)used.size() && R.shafts == eOps[0] && R.pads == eOps[1] + eOps[3] && R.lofts == eOps[2] && R.ports == ePorts && R.adds == eParts && R.positions == eParts &&
            R.pipes == ePipes && R.addPoints == eNodes && R.radii == eRadii && R.conns == eConns && R.badConn == C.connBad && rep.errors.empty();
  printf("%s (hr %ld, builder errors %zu)\n", ok ? "MOCK OK" : "MOCK MISMATCH", (long)hr, rep.errors.size());
  for (size_t i = 0; i < rep.errors.size() && i < 10; i++) printf("  %s\n", rep.errors[i].c_str());
  return ok ? 0 : 1;
}
