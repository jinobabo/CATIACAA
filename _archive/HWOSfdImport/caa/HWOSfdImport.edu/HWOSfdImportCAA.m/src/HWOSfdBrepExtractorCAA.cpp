// =====================================================================
// HWOSfdBrepExtractorCAA.cpp  -  v05   (see header for API evidence tags)
// Evidence tags :  [C] Confirmed in refman  [D] Derived  [E] Estimate (verify at build/run)
// =====================================================================
#include "HWOSfdBrepExtractorCAA.h"

// ---- frame / selection ---------------------------------------------------
#include "CATFrmEditor.h"                      // CATAfrFoundation   [C] GetCSO
#include "CATCSO.h"                            // CATAfrFoundation   [C] InitElementList / NextElement
#include "CATPathElement.h"                    // CATVisItf

// ---- PLM navigation -------------------------------------------------------
#include "CATIPLMNavReference.h"               // CATPLMComponentInterfaces
#include "CATIPLMNavRepOccurrence.h"           // [C] RetrieveApplicativeContainer
#include "CATListPtrCATIPLMNavOccurrence.h"
#include "CATListPtrCATIPLMNavRepOccurrence.h" // [E] header name (same pattern as CATListPtrCATIPLMNavOccurrence)
#include "CATIMovable.h"                       // CATPLMModelerBaseInterfaces  [C] GetAbsPosition
#include "CATIAlias.h"                         // ObjectModelerSystem

// ---- mechanical modeler ------------------------------------------------------
#include "CATIMmiPrtContainer.h"               // CATMecModUseItf    [C] GetMechanicalPart
#include "CATIMmiMechanicalFeature.h"
#include "CATIPartRequest.h"                   // CATMecModLiveUseItf [C] GetSolidBodies / GetSurfBodies
#include "CATIMmiUseBodyContent.h"             // CATMecModLiveUseItf [C] GetMechanicalFeatures
#include "CATIMmiUseGeometricalElement.h"      // CATMecModUseItf    [C] GetBodyResult
#include "CATListOfCATBaseUnknown_var.h"       // [E] header of CATListValCATBaseUnknown_var

// ---- CGM topology / geometry --------------------------------------------------
#include "CATBody.h"                           // CATGMModelInterfaces
#include "CATCell.h"
#include "CATDomain.h"
#include "CATFace.h"
#include "CATEdge.h"
#include "CATVertex.h"
#include "CATLoop.h"
#include "CATTopDefine.h"                      // CATLocation / CATOrientation  [C]
#include "ListPOfCATCell.h"                    // [E] header of CATLISTP(CATCell)
#include "CATSurface.h"                        // CATGMGeometricInterfaces
#include "CATPlane.h"
#include "CATCylinder.h"
#include "CATElementarySurface.h"
#include "CATEdgeCurve.h"
#include "CATCurve.h"
#include "CATCrvParam.h"
#include "CATPoint.h"
#include "CATGeometryType.h"                   // CATPlaneType / CATCylinderType / CATLineType  [C]

// ---- math ------------------------------------------------------------------------
#include "CATMathTransformation.h"             // CATMathematics
#include "CATMath3x3Matrix.h"
#include "CATMathVector.h"
#include "CATMathPoint.h"

#include <cstdio>

using hwo::Vec3;

static const char *HWO_VIEW_CONTEXT = "MfDefault3DView";      // [C] CATIPartRequest default context

HWOSfdBrepExtractorCAA::HWOSfdBrepExtractorCAA()
  : _nbSamplesCurvedEdge(9), _nbShapes(0), _nbPosFallback(0) {}

// ---------------------------------------------------------------------------
// transformation helpers (GetMatrix + GetVector [C]; GetCoef row order [E])
// ---------------------------------------------------------------------------
static Vec3 Apply(const CATMathTransformation &T, double x, double y, double z)
{
  CATMath3x3Matrix M; T.GetMatrix(M);
  CATMathVector V;    T.GetVector(V);
  double a11, a12, a13, a21, a22, a23, a31, a32, a33;
  M.GetCoef(a11, a12, a13, a21, a22, a23, a31, a32, a33);        // [E] row-major order
  double vx, vy, vz; V.GetCoord(vx, vy, vz);
  return Vec3(a11 * x + a12 * y + a13 * z + vx, a21 * x + a22 * y + a23 * z + vy, a31 * x + a32 * y + a33 * z + vz);
}
static Vec3 ApplyDir(const CATMathTransformation &T, double x, double y, double z)
{
  CATMath3x3Matrix M; T.GetMatrix(M);
  double a11, a12, a13, a21, a22, a23, a31, a32, a33;
  M.GetCoef(a11, a12, a13, a21, a22, a23, a31, a32, a33);
  return Vec3(a11 * x + a12 * y + a13 * z, a21 * x + a22 * y + a23 * z, a31 * x + a32 * y + a33 * z);
}

// ---------------------------------------------------------------------------
// selection: the imported STEP root product
// ---------------------------------------------------------------------------
HRESULT HWOSfdBrepExtractorCAA::GetSelectedRoot(CATIPLMNavOccurrence_var &oRoot, CATUnicodeString &oMsg)
{
  oRoot = NULL_var;
  CATFrmEditor *pEditor = CATFrmEditor::GetCurrentEditor();
  if (NULL == pEditor) { oMsg = "No current editor"; return E_FAIL; }
  CATCSO *pCSO = pEditor->GetCSO();                              // [C] AfrFoundation
  if (NULL == pCSO || pCSO->GetSize() < 1)
  { oMsg = "Select the imported STEP root product in the tree, then run the command."; return E_FAIL; }
  pCSO->InitElementList();
  CATPathElement *pPath = (CATPathElement *)pCSO->NextElement();  // [D] CSO elements are CATPathElement
  if (NULL == pPath) { oMsg = "Empty selection"; return E_FAIL; }
  pPath->InitToLeafElement();
  CATBaseUnknown *pElt = NULL;
  while (NULL != (pElt = pPath->NextFatherElement()))            // deepest product occurrence of the path [D]
  {
    CATIPLMNavOccurrence_var spOcc = pElt;
    if (!!spOcc) { oRoot = spOcc; break; }
  }
  if (!oRoot) { oMsg = "The selected object is not a product occurrence"; return E_FAIL; }
  return S_OK;
}

CATUnicodeString HWOSfdBrepExtractorCAA::NameOf(const CATIPLMNavOccurrence_var &iOcc)
{
  // STEP PRODUCT name -> imported Physical Product reference title  [E] (step_to_sfd_params uses PRODUCT name)
  CATIPLMNavReference *piRef = NULL;
  CATUnicodeString name;
  if (!!iOcc && SUCCEEDED(iOcc->GetRelatedReference(piRef)) && piRef)       // [C]
  {
    CATIAlias_var spAlias = piRef;
    if (!!spAlias) name = spAlias->GetAlias();                                // [E] alias of a PLM reference = title
    piRef->Release(); piRef = NULL;
  }
  if (name.GetLengthInChar() == 0)
  {
    CATIAlias_var spAlias = iOcc;
    if (!!spAlias) name = spAlias->GetAlias();
  }
  return name;
}

HRESULT HWOSfdBrepExtractorCAA::Extract(const CATIPLMNavOccurrence_var &iRoot, std::vector<hwo::BrepSolid> &oSolids)
{
  _log.clear(); _nbShapes = 0; _nbPosFallback = 0;
  if (!iRoot) return E_INVALIDARG;
  return VisitOccurrence(iRoot, 0, oSolids);
}

HRESULT HWOSfdBrepExtractorCAA::VisitOccurrence(const CATIPLMNavOccurrence_var &iOcc, int iDepth,
                                               std::vector<hwo::BrepSolid> &oSolids)
{
  if (iDepth > 32) return E_FAIL;
  CATUnicodeString name = NameOf(iOcc);

  // absolute position of this occurrence (part coordinates -> ship coordinates)
  CATMathTransformation pos;                                      // identity
  CATIMovable_var spMov = iOcc;                                   // [E] implemented on the occurrence
  if (!spMov || FAILED(spMov->GetAbsPosition(pos)))               // [C] signature
  { ++_nbPosFallback; pos = CATMathTransformation(); _log.push_back(std::string("WARN position not read, identity used: ") + name.ConvertToChar()); }

  // representations of this occurrence (3D shapes)
  CATListPtrCATIPLMNavRepOccurrence reps;
  if (SUCCEEDED(iOcc->ListRepChildren(reps)))                     // [C]
  {
    for (int i = 1; i <= reps.Size(); i++)
    {
      CATIPLMNavRepOccurrence *&piRep = reps[i];
      if (!piRep) continue;
      ExtractRepOccurrence(piRep, name, pos, oSolids);
      piRep->Release(); piRep = NULL;
    }
  }
  // child products
  CATListPtrCATIPLMNavOccurrence children;
  if (SUCCEEDED(iOcc->ListChildren(children)))                    // [C]
  {
    for (int i = 1; i <= children.Size(); i++)
    {
      CATIPLMNavOccurrence *&piChild = children[i];
      if (!piChild) continue;
      CATIPLMNavOccurrence_var spChild(piChild);
      piChild->Release(); piChild = NULL;
      VisitOccurrence(spChild, iDepth + 1, oSolids);
    }
  }
  return S_OK;
}

HRESULT HWOSfdBrepExtractorCAA::ExtractRepOccurrence(CATBaseUnknown *iRepOcc, const CATUnicodeString &iName,
                                                    const CATMathTransformation &iPos, std::vector<hwo::BrepSolid> &oSolids)
{
  CATIPLMNavRepOccurrence_var spRep = iRepOcc;
  if (!spRep) return E_FAIL;
  CATIMmiPrtContainer *piCont = NULL;
  HRESULT hr = spRep->RetrieveApplicativeContainer("CATPrtCont", IID_CATIMmiPrtContainer, (void **)&piCont);   // [C] signature, [E] "CATPrtCont"
  if (FAILED(hr) || !piCont) return S_FALSE;                      // not a 3D shape (drawing, logical rep ...)
  CATIMmiMechanicalFeature_var spPart;
  piCont->GetMechanicalPart(spPart);                              // [C]
  piCont->Release(); piCont = NULL;
  CATIPartRequest_var spReq = spPart;                             // [C] implemented on the Part feature
  if (!spReq) return E_FAIL;
  ++_nbShapes;

  std::string nm = iName.ConvertToChar();
  int nbVol = 0;
  // 1) root solid bodies (PartBody, Body.n)
  CATListValCATBaseUnknown_var bodies;
  spReq->GetSolidBodies(HWO_VIEW_CONTEXT, bodies);                // [C]
  for (int i = 1; i <= bodies.Size(); i++)
  {
    CATIMmiUseGeometricalElement_var spGeom = bodies[i];
    CATBody_var spBody;
    if (!spGeom || FAILED(spGeom->GetBodyResult(spBody)) || !spBody) continue;   // [C]
    CATIAlias_var spA = bodies[i];
    std::string src = !!spA ? spA->GetAlias().ConvertToChar() : "Body";
    CATBody *pBody = spBody;                                     // [D] handler -> pointer conversion
    nbVol += ExtractBody(pBody, nm, src, iPos, oSolids);
  }
  // 2) volumes kept in geometrical sets (some STEP import options put the solid there)  [D]
  CATListValCATBaseUnknown_var sets;
  spReq->GetSurfBodies(HWO_VIEW_CONTEXT, sets);                   // [C]
  for (int i = 1; i <= sets.Size(); i++)
  {
    CATIMmiUseBodyContent_var spContent = sets[i];
    if (!spContent) continue;
    CATListValCATBaseUnknown_var feats;
    spContent->GetMechanicalFeatures(feats);                      // [C]
    for (int j = 1; j <= feats.Size(); j++)
    {
      CATIMmiUseGeometricalElement_var spGeom = feats[j];
      CATBody_var spBody;
      if (!spGeom || FAILED(spGeom->GetBodyResult(spBody)) || !spBody) continue;
      CATIAlias_var spA = feats[j];
      std::string src = !!spA ? spA->GetAlias().ConvertToChar() : "Volume";
      CATBody *pBody = spBody;                                   // [D] handler -> pointer conversion
      nbVol += ExtractBody(pBody, nm, src, iPos, oSolids);   // wires / surfaces have no volume: skipped
    }
  }
  if (nbVol == 0) _log.push_back("INFO 3D shape without solid volume: " + nm);
  return S_OK;
}

// One BrepSolid per CATVolume of the body (an imported shape may hold several solids)
int HWOSfdBrepExtractorCAA::ExtractBody(CATBody *iBody, const std::string &iName, const std::string &iSource,
                                        const CATMathTransformation &iPos, std::vector<hwo::BrepSolid> &oSolids)
{
  if (!iBody) return 0;
  CATLISTP(CATCell) volumes;
  iBody->GetAllCells(volumes, 3);                                 // [C] CATTopology::GetAllCells(list, dim)
  int created = 0;
  for (int v = 1; v <= volumes.Size(); v++)
  {
    CATCell *pVol = volumes[v];
    if (!pVol) continue;
    hwo::BrepSolid solid;
    solid.name = iName; solid.sourceName = iSource;
    CATLISTP(CATCell) faces;
    pVol->GetAllCells(faces, 2);                                  // [C] faces bounding this volume
    for (int f = 1; f <= faces.Size(); f++)
    {
      CATFace *pFace = (CATFace *)faces[f];
      if (!pFace) continue;
      hwo::BrepFace bf;
      CATSurface *pSurf = pFace->GetSurface();                    // [C]
      if (pSurf && pSurf->IsATypeOf(CATPlaneType)) bf.kind = hwo::BrepSurfKind::Plane;   // [C] CATICGMUnknown::IsATypeOf
      else if (pSurf && pSurf->IsATypeOf(CATCylinderType))
      {
        bf.kind = hwo::BrepSurfKind::Cylinder;
        CATCylinder *pCyl = (CATCylinder *)pSurf;
        bf.radius = pCyl->GetRadius();                            // [C]
        CATMathPoint o; CATMathVector d1, d2, d3;
        pCyl->GetAxis(o, d1, d2, d3);                             // [C] CATElementarySurface; d3 = axis [D]
        double x, y, z; d3.GetCoord(x, y, z);
        Vec3 a = ApplyDir(iPos, x, y, z); double n = a.Norm();
        if (n > 0) bf.axis = a * (1.0 / n);
      }
      // loops: CATTopObject::GetNbDomains / GetDomain (location Outer first)  [C]
      int nbDom = pFace->GetNbDomains();
      std::vector<std::vector<Vec3> > outer, inner;
      for (int d = 1; d <= nbDom; d++)
      {
        CATLocation loc = CATLocationOuter;
        CATDomain *pLoop = pFace->GetDomain(d, &loc);
        if (!pLoop || pLoop->GetLowDimension() != 1) continue;    // edge loops only (skip vertex-in-face)
        std::vector<Vec3> pts;
        int nbUse = pLoop->GetNbCellUses();                        // [C]
        for (int e = 1; e <= nbUse; e++)
        {
          CATOrientation ori = CATOrientationPositive;
          CATEdge *pEdge = (CATEdge *)pLoop->GetCell(e, &ori);     // [C]
          if (!pEdge) continue;
          CATVertex *v0 = NULL, *v1 = NULL;
          pEdge->GetVertices(&v0, &v1);                            // [C]
          CATCrvParam t0, t1;
          pEdge->GetVerticesParamsOnEdgeCurve(&t0, &t1);           // [C]
          CATEdgeCurve *pCrv = pEdge->GetCurve();                  // [C]
          bool straight = pCrv && pCrv->GetRefCurve() && pCrv->GetRefCurve()->IsATypeOf(CATLineType);   // [C] GetRefCurve
          // sample from the start vertex to the end vertex of the edge, then reverse if used negatively
          std::vector<Vec3> seg;
          double x, y, z;
          if (v0 && v0->GetPoint()) { v0->GetPoint()->GetCoord(x, y, z); seg.push_back(Apply(iPos, x, y, z)); }   // [C]
          if (!straight && pCrv)
          {
            double a = t0.GetParam(), b = t1.GetParam();           // [C] CATCrvParam::GetParam
            int n = _nbSamplesCurvedEdge;
            for (int k = 1; k < n; k++)
            {
              CATCrvParam tk; pCrv->CreateParam(a + (b - a) * k / n, tk);   // [C]
              CATMathPoint p = pCrv->EvalPoint(tk);                // [C]
              p.GetCoord(x, y, z); seg.push_back(Apply(iPos, x, y, z));
            }
          }
          if (ori == CATOrientationNegative)                       // edge used reversed in this loop
          {
            if (v1 && v1->GetPoint()) { v1->GetPoint()->GetCoord(x, y, z); seg.push_back(Apply(iPos, x, y, z)); }
            seg.erase(seg.begin());                                // keep start-of-use point only (polygon is closed)
            std::vector<Vec3> rev(seg.rbegin(), seg.rend());
            seg.swap(rev);
          }
          pts.insert(pts.end(), seg.begin(), seg.end());
        }
        if (pts.size() >= 3) (loc == CATLocationOuter ? outer : inner).push_back(pts);
      }
      if (outer.empty() && !inner.empty()) { outer.push_back(inner.front()); inner.erase(inner.begin()); }
      if (outer.empty()) continue;
      bf.loops.push_back(outer.front());
      for (size_t k = 1; k < outer.size(); k++) bf.loops.push_back(outer[k]);
      for (size_t k = 0; k < inner.size(); k++) bf.loops.push_back(inner[k]);
      solid.faces.push_back(bf);
    }
    if (solid.faces.empty()) continue;
    hwo::BrepComputeSolid(solid);
    oSolids.push_back(solid);
    ++created;
  }
  return created;
}
