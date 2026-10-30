// mock_extractor_test.cpp (v05) - runs HWOSfdBrepExtractorCAA::ExtractBody on a mock CGM topology
// (shared edges used + / - like a real B-Rep, translated part position) and feeds the result to the
// recognizer. Checks the loop assembly / edge reversal / transform logic, not the real CAA behaviour.
#define private public
#include "HWOSfdBrepExtractorCAA.h"
#undef private
#include "HWOSfdBrepRecognizer.h"
#include <cstdio>
#include <map>
#include <memory>

// ---------------- mock data -------------------------------------------------
struct MPoint : CATPoint { double x, y, z; };
void CATPoint::GetCoord(double& a, double& b, double& c) const { const MPoint* p = (const MPoint*)this; a = p->x; b = p->y; c = p->z; }
struct MVertex : CATVertex { MPoint pt; };
CATPoint* CATVertex::GetPoint() { return &((MVertex*)this)->pt; }
struct MLine : CATEdgeCurve { int type = 0; };
CATCurve* CATEdgeCurve::GetRefCurve() const { return (CATCurve*)this; }
const CATGeometricType CATPlaneType = 1, CATCylinderType = 2, CATLineType = 3;
IID IID_CATIMmiPrtContainer;
CATBoolean CATICGMUnknown::IsATypeOf(CATGeometricType t) const { return t == CATLineType || t == CATPlaneType; }
struct MEdge : CATEdge { MVertex *a, *b; MLine crv; };
void CATEdge::GetVertices(CATVertex** s, CATVertex** e) { MEdge* m = (MEdge*)this; if (s) *s = m->a; if (e) *e = m->b; }
CATCrvParam::CATCrvParam() {}
double CATCrvParam::GetParam() const { return 0; }
void CATEdge::GetVerticesParamsOnEdgeCurve(CATCrvParam*, CATCrvParam*) {}
CATEdgeCurve* CATEdge::GetCurve(CATOrientation*) { return &((MEdge*)this)->crv; }
void CATCurve::CreateParam(double, CATCrvParam&) const {}
CATMathPoint CATCurve::EvalPoint(const CATCrvParam&) const { return CATMathPoint(); }
CATMathPoint::CATMathPoint() {}
struct MLoop : CATDomain { std::vector<std::pair<MEdge*, CATOrientation>> uses; };
CATLONG32 CATDomain::GetNbCellUses() { return (CATLONG32)((MLoop*)this)->uses.size(); }
CATCell* CATDomain::GetCell(CATLONG32 i, CATOrientation* o) { auto& u = ((MLoop*)this)->uses[i - 1]; if (o) *o = u.second; return u.first; }
short CATDomain::GetLowDimension() { return 1; }
struct MPlane : CATPlane {};
struct MFace : CATFace { MLoop loop; MPlane pl; };
CATSurface* CATFace::GetSurface(CATOrientation*) { return &((MFace*)this)->pl; }
struct MVol; struct MBody;
CATLONG32 CATTopObject::GetNbDomains() { return 1; }
CATDomain* CATTopObject::GetDomain(CATLONG32, CATLocation* l) { if (l) *l = CATLocationOuter; return &((MFace*)(CATCell*)(CATTopology*)this)->loop; }
struct MVol : CATCell { std::vector<MFace*> faces; };
struct MBody : CATBody { std::vector<MVol*> vols; };
static MBody* gBody = nullptr;
void CATTopology::GetAllCells(CATLISTP(CATCell)& l, short dim)
{
    l.v.clear();
    if (dim == 3) { for (MVol* v : gBody->vols) l.v.push_back(v); }
    else if (dim == 2) { for (MFace* f : ((MVol*)(CATCell*)this)->faces) l.v.push_back(f); }
}
// translation-only position
static double gT[3] = { 1000, 2000, 3000 };
CATMathTransformation::CATMathTransformation() {}
void CATMathTransformation::GetMatrix(CATMath3x3Matrix&) const {}
void CATMathTransformation::GetVector(CATMathVector& v) const { (void)v; }
void CATMath3x3Matrix::GetCoef(double& a, double& b, double& c, double& d, double& e, double& f, double& g, double& h, double& i) const { a = e = i = 1; b = c = d = f = g = h = 0; }
void CATMathVector::GetCoord(double& x, double& y, double& z) const { x = gT[0]; y = gT[1]; z = gT[2]; }
void CATMathPoint::GetCoord(double&, double&, double&) const {}

// box [0,L]x[0,T]x[0,H] with 12 shared edges; each face lists its edges with the B-Rep orientation
static void MakeBox(double L, double T, double H, std::vector<std::unique_ptr<MVertex>>& V, std::vector<std::unique_ptr<MEdge>>& E,
                    std::vector<std::unique_ptr<MFace>>& F, MVol& vol)
{
    double P[8][3] = { {0,0,0},{L,0,0},{L,T,0},{0,T,0},{0,0,H},{L,0,H},{L,T,H},{0,T,H} };
    for (auto& p : P) { V.emplace_back(new MVertex); V.back()->pt.x = p[0]; V.back()->pt.y = p[1]; V.back()->pt.z = p[2]; }
    std::map<std::pair<int,int>, MEdge*> em;
    auto edge = [&](int a, int b) -> std::pair<MEdge*, CATOrientation> {
        auto k = std::make_pair(std::min(a,b), std::max(a,b));
        if (!em.count(k)) { E.emplace_back(new MEdge); E.back()->a = V[k.first].get(); E.back()->b = V[k.second].get(); em[k] = E.back().get(); }
        return std::make_pair(em[k], a < b ? CATOrientationPositive : CATOrientationNegative);
    };
    int quads[6][4] = { {0,3,2,1},{4,5,6,7},{0,1,5,4},{3,7,6,2},{0,4,7,3},{1,2,6,5} };
    for (auto& q : quads) {
        F.emplace_back(new MFace);
        for (int k = 0; k < 4; ++k) F.back()->loop.uses.push_back(edge(q[k], q[(k + 1) % 4]));
        vol.faces.push_back(F.back().get());
    }
}

int main()
{
    std::vector<std::unique_ptr<MVertex>> V; std::vector<std::unique_ptr<MEdge>> E; std::vector<std::unique_ptr<MFace>> F;
    MVol vol; MBody body; gBody = &body; body.vols.push_back(&vol);
    MakeBox(908, 10, 100, V, E, F, vol);            // FB100x10, length along X
    HWOSfdBrepExtractorCAA ex;
    std::vector<hwo::BrepSolid> solids;
    CATMathTransformation pos;
    int n = ex.ExtractBody(&body, "MOCK_FB-L.3", "PartBody", pos, solids);
    int bad = 0;
    auto chk = [&](bool c, const char* what) { std::printf("%-58s %s\n", what, c ? "OK" : "NG"); bad += !c; };
    chk(n == 1 && solids.size() == 1, "one solid per CATVolume");
    const hwo::BrepSolid& s = solids[0];
    chk(s.faces.size() == 6, "6 faces");
    bool loops4 = true, planar = true;
    for (auto& f : s.faces) { loops4 &= f.loops.size() == 1 && f.loops[0].size() == 4; planar &= f.planar; }
    chk(loops4, "each loop = 4 distinct corners (reversed uses handled)");
    chk(planar, "all faces planar");
    // every loop must be a proper rectangle (no repeated / skipped corner)
    bool rect = true;
    for (auto& f : s.faces) for (size_t k = 0; k < 4; ++k) { auto d = f.loops[0][(k + 1) % 4] - f.loops[0][k]; rect &= d.Norm() > 1; }
    chk(rect, "consecutive loop points differ");
    chk(s.lo.x == 1000 && s.lo.y == 2000 && s.lo.z == 3000 && s.hi.x == 1908 && s.hi.y == 2010 && s.hi.z == 3100, "box translated by occurrence position");
    hwo::RecognizeOptions o; hwo::SfdBrepRecognizer rec(o); rec.Run(solids);
    const hwo::ParamRow& r = rec.Rows()[0];
    chk(r.at("member_type") == "STIFFENER" && r.at("section") == "FB100x10", "recognized as FB100x10");
    std::printf("%s\n", bad ? "MOCK EXTRACTOR TEST FAILED" : "MOCK EXTRACTOR TEST OK");
    return bad;
}
