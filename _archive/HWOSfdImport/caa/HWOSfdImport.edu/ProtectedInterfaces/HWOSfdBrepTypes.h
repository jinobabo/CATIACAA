// =====================================================================
// HWOSfdBrepTypes.h  -  v05 : neutral B-Rep (CAA-independent)
// Framework : HWOSfdImport.edu   Module : HWOSfdImportCore.m
// ---------------------------------------------------------------------
// Filled by HWOSfdBrepExtractorCAA (CATBody -> faces/loops) inside CATIA, or by
// tools/step_to_brep_dump.py / test generators outside CATIA.
// Units: mm, ship global coordinates (product positions already applied).
// Text dump format (HWOSfdBrepIO):
//   HWO-BREP 1
//   SOLID <name>|<sourceName>
//   FACE <PLANE|CYLINDER|OTHER> <radius> <ax> <ay> <az>
//   LOOP <OUTER|INNER> <nPoints>
//   <x> <y> <z>          (n lines; closed polygon, last point != first point)
//   ENDSOLID
// =====================================================================
#ifndef HWOSfdBrepTypes_H
#define HWOSfdBrepTypes_H

#include "HWOSfdTypes.h"
#include <string>
#include <vector>

namespace hwo {

enum class BrepSurfKind { Plane, Cylinder, Other };

struct BrepFace {
    BrepSurfKind kind = BrepSurfKind::Other;
    double       radius = 0;                 // CYLINDER
    Vec3         axis;                       // CYLINDER axis (unit)
    std::vector<std::vector<Vec3>> loops;    // loops[0] = outer boundary (edges sampled: arcs every <= 10 deg)
    // derived by BrepComputeFace()
    bool         planar = false;
    Vec3         n;                          // unit normal from the outer loop (Newell)
    double       d = 0;                      // n . P
    double       area = 0;
};

struct BrepSolid {
    std::string name;                        // product (reference) name; made unique by the recognizer
    std::string sourceName;                  // body / B-Rep name
    std::vector<BrepFace> faces;
    Vec3        lo, hi;                      // axis-aligned box (computed)
};

// Normal / planarity / box (same rules as step_to_sfd_params.py load_solids)
void BrepComputeFace(BrepFace& f);
void BrepComputeSolid(BrepSolid& s);

// Text dump (debug / test exchange between CATIA and the offline harness)
bool BrepWrite(const std::string& path, const std::vector<BrepSolid>& solids);
bool BrepRead(const std::string& path, std::vector<BrepSolid>& solids, std::vector<std::string>& errors);

} // namespace hwo
#endif
