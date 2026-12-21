// HWOOcxModel.h - in-memory summary of an OCX (3docx.org) hull-structure file, filled by ReadOcx() (HWOOcxReader.h).
//   Units after reading: length mm, area m2, mass kg, angle rad. Coordinates = OCX global (X fwd, Y port, Z up), mm.
//   Geometry is kept as polylines (NURBS control points, line end points) - enough for checks and for the v02 SFD planner.
#ifndef HWOOcxModel_H
#define HWOOcxModel_H
#include <map>
#include <string>
#include <vector>

namespace hwo { namespace ocx {

struct Vec3 { double x, y, z; Vec3() : x(0), y(0), z(0) {} Vec3(double a, double b, double c) : x(a), y(b), z(c) {} };

enum Kind { kPlate = 0, kBracket, kStiffener, kEdge, kSeam, kHole, kKindCount };
const char* KindName(Kind k);         // "Plate", "Bracket", "Stiffener", "EdgeReinforcement", "Seam", "Hole2DContour"

struct OcxObj {
    Kind kind; int panel;                              // panel index, -1 = outside any panel
    std::string id, name, guid, func;
    long line;
    std::vector<Vec3> pts;                             // OuterContour (plate, bracket) or TraceLine (stiffener, edge, seam)
    int curves;                                        // curve primitives in that contour / trace
    int innerContours;
    double thk;                                        // mm, -1 = missing
    std::string matRef, secRef, holeRef;
    double netArea, weight;                            // m2 / kg, -1 = missing
    bool hasCog; Vec3 cog;                             // mm
    bool hasNormal; Vec3 normal;                       // bracket Plane3D normal
    bool hasWeb, hasFlange; Vec3 web, flange;          // stiffener inclination
    bool hasTransform; Vec3 origin, u, v;              // Hole2DContour placement (origin mm)
    OcxObj() : kind(kPlate), panel(-1), line(0), curves(0), innerContours(0), thk(-1), netArea(-1), weight(-1),
               hasCog(false), hasNormal(false), hasWeb(false), hasFlange(false), hasTransform(false) {}
};

struct OcxPanel {
    std::string id, name, guid, desc, func, tight, surfaceRef;
    long line; int limitedBy;
    std::vector<int> objs;                             // indices in OcxModel::objs
    OcxPanel() : line(0), limitedBy(0) {}
};

struct OcxRefPlane { std::string id, name; char axis; double pos; };   // pos mm
struct OcxMaterial { std::string id, name, grade; long line; };
struct OcxSection  { std::string id, name, type; std::map<std::string, double> dims; long line; };   // dims mm
struct OcxHoleDef  { std::string id, name, type; std::map<std::string, double> dims; long line;
                     std::vector<Vec3> pts; };   // dims mm; pts = Contour hole outline (local 2D, mm; start/end points of its curves, v04)
struct OcxIdDef    { std::string elem; long line; };
struct OcxRef      { std::string localRef, refType, owner; long line; };   // refType without prefix ("Material")

struct OcxModel {
    // file
    std::string path, parseError; long long bytes; double seconds;
    std::string rootName, rootNs, schemaVersion;
    std::map<std::string, std::string> header;         // ocx:Header attributes
    std::string vesselName; double distTol, angleTol;  // mm / rad, -1 = missing
    std::map<std::string, double> particulars;         // PrincipalParticulars: name -> value (length mm, speed kn, Cb -)
    std::map<std::string, std::string> particularUnits;
    // library
    std::vector<OcxRefPlane> refPlanes;
    std::vector<OcxMaterial> materials;
    std::vector<OcxSection> sections;
    std::vector<OcxHoleDef> holes;
    // structure
    std::vector<OcxPanel> panels;
    std::vector<OcxObj> objs;
    // bookkeeping
    std::map<std::string, OcxIdDef> ids;
    std::vector<std::pair<std::string, long> > duplicateIds;
    std::map<std::string, int> guidCount;              // GUIDRef of elements that define an id
    std::vector<OcxRef> refs;
    std::map<std::string, long long> elementCount;     // local element name -> count
    std::map<std::string, std::string> unknownUnits;   // unit -> first element name
    OcxModel() : bytes(0), seconds(0), distTol(-1), angleTol(-1) {}
    int Count(Kind k) const;
};

} }
#endif
