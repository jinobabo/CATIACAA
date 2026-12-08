// HWOOcxPlan.h - OCX model -> SFD creation plan (v02: plates, v03: + brackets, knuckled plates split in flat facets,
//   v04: + openings = inner loops of the plate contour sketch). Pure C++14, no CAA.
//   One OCX Plate  -> one SFD Panel (category / thickness / material) with
//                     support = a GSD plane Ax+By+Cz=D (shared by coplanar plates) and
//                     limit   = one closed contour sketch on that plane (plate outline, simplified)
//   The CAA builder (HWOOcxSfdBuilder) only executes this plan; the CLI prints it (dry run).
#ifndef HWOOcxPlan_H
#define HWOOcxPlan_H
#include "HWOOcxModel.h"
#include "HWOOcxCheck.h"
#include <map>
#include <string>
#include <vector>

namespace hwo { namespace ocx {

struct SfdOptions {
    std::string prefix;          // name prefix of every created object (regeneration key)
    std::string setName;         // geometrical set for planes / sketches ("" -> HWO_OCX_<vessel>)
    std::string category;        // default SFD panel category
    std::map<std::string, std::string> categoryByDesc;   // OCX Panel Description -> SFD category
    std::map<std::string, std::string> materialMap;      // OCX material name -> 3DX material ("" = do not set)
    double contourTol;           // mm, polyline simplification of the plate outline
    double planeTol;             // mm, coplanar plates share one support plane
    double axisSnap;             // normal within this of an axis -> exact axis plane
    int    throwSign;            // 0 unknown, +1 / -1 along the support normal
    // filters
    std::string descFilter;      // "" = all, else exact OCX Description
    std::string nameFilter;      // substring of panel or plate name ("" = all)
    int    maxPlates;            // 0 = no limit
    bool   includeCurved;        // curved plates on their best-fit plane (approximation)
    // v03
    bool   includeBrackets;      // OCX Bracket -> flat SFD panel (same contour + plane path as a plate)
    std::string bracketCategory; // "" = same category as a plate of that panel
    bool   splitKinked;          // knuckled plate -> one SFD panel per flat facet
    double approxTol;            // mm, planar deviation up to this -> best-fit plane without splitting
    double facetTol;             // mm, point-to-facet distance
    int    maxFacets;            // more facets needed -> treated as a curved plate
    // v04
    bool   includeOpenings;      // OCX Hole2DContour -> inner loop of the host plate contour sketch
    double holeTol;              // mm, chord error of circles / fillets / half-circle ends
    SfdOptions() : prefix("OCX_"), category("SldPanel"), contourTol(5.0), planeTol(0.5), axisSnap(1e-4), throwSign(0),
                   maxPlates(0), includeCurved(false),
                   includeBrackets(true), splitKinked(true), approxTol(15.0), facetTol(1.0), maxFacets(4),
                   includeOpenings(true), holeTol(2.0) {}
};
void LoadSfdOptions(const std::string& text, SfdOptions& o, std::string& err);   // "key = value", map lines "desc: <Description> = <category>"
void LoadMaterialMap(const std::string& csvText, SfdOptions& o);                 // "ocx_name,3dx_material"

struct PlanePlan { std::string name; double a, b, c, d; int uses; };            // d mm, (a,b,c) unit
struct HolePlan { int obj; std::string name, shape; std::vector<Vec3> loop; };   // loop: 3D mm, open polygon
struct PlatePlan {
    int obj;                     // OcxModel::objs index
    Kind kind;                   // kPlate / kBracket
    int facet;                   // 0 = whole plate, 1..n = facet of a knuckled plate
    std::string panelName, ocxName, sfdName, desc, category, material;
    double thk;                  // mm
    int plane;                   // PlanePlan index
    std::vector<Vec3> contour;   // open polygon (no repeated last point), mm
    double planarDev;            // mm
    std::string note;
    std::vector<HolePlan> holes; // v04: inner loops
    std::vector<HolePlan> notches;   // v04: openings across the plate edge, already cut out of `contour` (loop empty)
};
struct SkipInfo { int obj; std::string name, reason; };
struct SfdPlan {
    std::string setName;
    std::vector<PlanePlan> planes;
    std::vector<PlatePlan> plates;
    std::vector<SkipInfo> skipped;
    int contourPtsIn, contourPtsOut;
    int nPlates, nBrackets, nSplit, nFacets, nApprox;   // v03 counters
    int nHoles, nNotches;                                // v04: openings as inner loops / as edge notches
    std::vector<SkipInfo> holeSkipped;                   // v04: openings not placed (host skipped, outside, overlap ...)
    SfdPlan() : contourPtsIn(0), contourPtsOut(0), nPlates(0), nBrackets(0), nSplit(0), nFacets(0), nApprox(0), nHoles(0), nNotches(0) {}
    std::string Csv() const;                     // one line per plate (+ skipped)
    std::string Summary() const;
};

SfdPlan PlanSfdPlates(const OcxModel& m, const CheckResult& r, const SfdOptions& o);
std::string SfdName(const std::string& prefix, const std::string& panel, const std::string& ocxPlateName);   // CATIA-safe name
// v04: outline of an OCX hole shape in its local frame (x = PrimaryAxis = Width, y = SecondaryAxis = Height), mm, open polygon
bool HoleOutline2D(const OcxHoleDef& h, double tol, std::vector<Vec3>& out, std::string& why);
// v04: A - B of two simple polygons (x, y; z ignored). false = degenerate (vertex on edge / collinear edges); empty out = no crossing
bool PolygonDifference2D(const std::vector<Vec3>& A, const std::vector<Vec3>& B, std::vector<std::vector<Vec3> >& out);
// v03: flat facets of a closed 3D contour (knuckled plate). false = not facet-able within tol / maxFacets
bool SplitFacets(const std::vector<Vec3>& loop, double tol, int maxFacets, std::vector<std::vector<Vec3> >& facets);

} }
#endif
