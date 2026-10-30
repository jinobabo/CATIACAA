// =====================================================================
// HWOSfdBrepExtractorCAA.h  -  v05 : imported STEP product -> neutral B-Rep (hwo::BrepSolid)
// ---------------------------------------------------------------------
// The STEP file itself is imported by the standard 3DEXPERIENCE STEP import
// (no public CAA API for STEP file import in the R2026x refman — see MAPPING_v05).
// This class walks the imported product structure and reads the exact B-Rep of
// every solid with the CGM topology API (CATBody / CATVolume / CATFace / CATLoop / CATEdge).
//   occurrence tree   CATIPLMNavOccurrence::ListChildren / ListRepChildren      [C] REF
//   3D shape → Part   CATIPLMNavRepOccurrence::RetrieveApplicativeContainer
//                       ("CATPrtCont", IID_CATIMmiPrtContainer) → GetMechanicalPart  [E] container name
//   bodies            CATIPartRequest::GetSolidBodies / GetSurfBodies("MfDefault3DView")  [C] REF
//   result body       CATIMmiUseGeometricalElement::GetBodyResult                [C] REF
//   topology          CATBody::GetAllCells(list, 3) · CATTopObject::GetNbDomains/GetDomain
//                     CATDomain::GetNbCellUses/GetCell · CATEdge::GetVertices/GetCurve
//                     CATEdge::GetVerticesParamsOnEdgeCurve · CATCurve::CreateParam/EvalPoint  [C] REF
//   geometry type     CATFace::GetSurface()->IsATypeOf(CATPlaneType / CATCylinderType)   [C] REF
//   cylinder          CATCylinder::GetRadius, CATElementarySurface::GetAxis(o, d1, d2, d3)  [C] REF
//   position          CATIMovable::GetAbsPosition(CATMathTransformation&) on the occurrence  [E] implementer
// =====================================================================
#ifndef HWOSfdBrepExtractorCAA_H
#define HWOSfdBrepExtractorCAA_H

#include "HWOSfdBrepTypes.h"
#include "CATBaseUnknown.h"
#include "CATIPLMNavOccurrence.h"
#include "CATUnicodeString.h"
#include <string>
#include <vector>

class CATBody;
class CATMathTransformation;

class HWOSfdBrepExtractorCAA
{
public:
  HWOSfdBrepExtractorCAA();

  // Root = first product occurrence found in the current selection (CSO).
  // The user selects the imported STEP root product in the tree before running the command.
  HRESULT GetSelectedRoot(CATIPLMNavOccurrence_var &oRoot, CATUnicodeString &oMsg);

  // Walks iRoot and all its children; appends one BrepSolid per closed volume.
  HRESULT Extract(const CATIPLMNavOccurrence_var &iRoot, std::vector<hwo::BrepSolid> &oSolids);

  const std::vector<std::string> &Log() const { return _log; }
  int NbShapes() const { return _nbShapes; }
  int NbPositionFallback() const { return _nbPosFallback; }

  // Non-straight edge: number of segments (9 => 10 deg per segment on a quarter-circle fillet,
  // same density as step_to_sfd_params.py)
  int _nbSamplesCurvedEdge;

private:
  HRESULT VisitOccurrence(const CATIPLMNavOccurrence_var &iOcc, int iDepth, std::vector<hwo::BrepSolid> &oSolids);
  HRESULT ExtractRepOccurrence(CATBaseUnknown *iRepOcc, const CATUnicodeString &iName,
                               const CATMathTransformation &iPos, std::vector<hwo::BrepSolid> &oSolids);
  int     ExtractBody(CATBody *iBody, const std::string &iName, const std::string &iSource,
                      const CATMathTransformation &iPos, std::vector<hwo::BrepSolid> &oSolids);
  CATUnicodeString NameOf(const CATIPLMNavOccurrence_var &iOcc);
  std::vector<std::string> _log;
  int _nbShapes, _nbPosFallback;
};

#endif
