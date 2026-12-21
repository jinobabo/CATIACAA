// =====================================================================
// HWOStairRefGeom.h  —  v02   Pure C++ (no CAA)
//   Reference geometry needed to build the stair in CATIA, computed once and
//   shared by every builder (SFD v01 logic, moved here for the SDD builder and the dry run):
//     - points    : member ends (deduplicated, 0.01 mm key)
//     - planes    : plate supports + one limiting plane per plate edge (deduplicated,
//                   canonical sign, 1e-4 normal / 0.1 mm distance key)
//     - throw     : global axis of the plate thickness side (or Unknown for inclined plates)
//   Names : <tag>_P001.. (points), <tag>_PL001.. (planes)  — same as v01
// =====================================================================
#ifndef HWOStairRefGeom_H
#define HWOStairRefGeom_H
#include "HWOStairTypes.h"
#include <map>
#include <string>
#include <vector>

namespace hwo { namespace stair {

// global axis of a unit vector: +X=1 -X=2 +Y=3 -Y=4 +Z=5 -Z=6, 0 = not axis-aligned
int AxisCode(const Vec3& d);

struct RefPlane { std::string name; double a, b, c, d; };            // a x + b y + c z = d (mm)
struct RefPoint { std::string name; Vec3 p; };

struct PlateGeom
{
    int support;                 // index in RefGeomCache::planes
    std::vector<int> limits;     // one per polygon edge, same order as the polygon
    Vec3 normal;                 // Newell normal of the polygon
    int throwAxis;               // AxisCode(throwDir)
};

// v03 : local frame of a flat plate for its contour sketch
//   o = first vertex, h = first edge direction, v = n x h (in plane), uv = 2D vertices (mm), CCW seen from +n
struct PlateFrame { Vec3 o, h, v; std::vector<double> uv; };
bool PlateFrameOf(const PlateSpec& p, const Vec3& n, PlateFrame& oFrame);

class RefGeomCache
{
public:
    explicit RefGeomCache(const std::string& tag) : _tag(tag) {}
    // index of the point / plane, created on first request. oNew = true when created now
    int Point(const Vec3& p, bool& oNew);
    int Plane(double a, double b, double c, double d, bool& oNew);
    // support + edge limits of a flat convex plate (false if degenerate)
    bool Plate(const PlateSpec& p, PlateGeom& oGeom, std::vector<int>& oNewPlanes);

    std::vector<RefPoint> points;
    std::vector<RefPlane> planes;
private:
    std::string _tag;
    std::map<std::string, int> _pkey, _lkey;
};

}}
#endif
