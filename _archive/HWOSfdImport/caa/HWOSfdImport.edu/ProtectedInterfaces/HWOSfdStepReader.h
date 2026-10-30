// =====================================================================
// HWOSfdStepReader.h  -  v05 : STEP (ISO 10303-21) -> neutral B-Rep (CAA-independent)
// Framework : HWOSfdImport.edu   Module : HWOSfdImportCore.m
// ---------------------------------------------------------------------
// C++ port of the STEP reader of tools/step_to_sfd_params.py (class Step + load_solids):
//   * AP203 / AP214 / AP242 MANIFOLD_SOLID_BREP, assembly placements
//     (REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION / ITEM_DEFINED_TRANSFORMATION chain)
//   * faces: PLANE, CYLINDRICAL_SURFACE (others kept as OTHER -> REVIEW)
//   * edges: LINE (and any curve, by its vertices) and CIRCLE (sampled every 10 deg)
//   * solid name = STEP PRODUCT name (fallback B-Rep name, SOLID_<id>)
// Not read (same as the Python tool): B-spline curves/surfaces as exact geometry,
// SHELL_BASED_SURFACE_MODEL (SFD surface export) -> 0 solids.
// =====================================================================
#ifndef HWOSfdStepReader_H
#define HWOSfdStepReader_H

#include "HWOSfdBrepTypes.h"
#include <map>
#include <string>
#include <vector>

namespace hwo {

class SfdStepReader {
public:
    // false: file not readable / no DATA section. solids may be empty (e.g. surface-only STEP).
    bool Read(const std::string& path, std::vector<BrepSolid>& solids, std::vector<std::string>& messages);
    bool ReadText(const std::string& text, std::vector<BrepSolid>& solids, std::vector<std::string>& messages);
    int NbSurfaceModels() const { return nbSurfaceModels_; }   // SHELL_BASED_SURFACE_MODEL count (info)
    std::string Header() const { return header_; }
private:
    std::map<long, std::string> E_;                            // entity id -> collapsed text
    std::string header_;
    int nbSurfaceModels_ = 0;
};

} // namespace hwo
#endif
