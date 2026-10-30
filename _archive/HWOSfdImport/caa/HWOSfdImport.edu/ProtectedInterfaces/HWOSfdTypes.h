// =====================================================================
// HWOSfdTypes.h  -  HWO SFD Import : CAA-independent data types
// Framework : HWOSfdImport.edu   Module : HWOSfdImportCore.m
// ---------------------------------------------------------------------
// Pure C++ (no CAA header). Units: mm. Coordinates: ship global system
// (X = longitudinal, Y = transverse, Z = vertical) as exported by AVEVA.
// =====================================================================
#ifndef HWOSfdTypes_H
#define HWOSfdTypes_H

#include <string>
#include <vector>
#include <cmath>

namespace hwo {

struct Vec3 {
    double x = 0, y = 0, z = 0;
    Vec3() {}
    Vec3(double a, double b, double c) : x(a), y(b), z(c) {}
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator*(double s) const { return Vec3(x * s, y * s, z * s); }
    double Dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    double Norm() const { return std::sqrt(Dot(*this)); }
    double Get(char axis) const { return axis == 'X' ? x : (axis == 'Y' ? y : z); }
};

enum class MemberType { Stiffener, Plate, Review, Unknown };

// One row of the parameter CSV (= one structural member from STEP)
struct MemberRecord {
    int         lineNo = 0;
    std::string memberId, sourceName, section;
    std::string sectionType;      // FB | L | T | HP | PLATE
    std::string catalogName;      // HWO SFD catalog item (empty -> use section)
    double      flangeWidth = 0, flangeThickness = 0;   // L / T flange, HP bulb width
    std::string filletRadii;      // informative, e.g. 7 14
    MemberType  type = MemberType::Unknown;
    double      thickness = 0, height = 0, length = 0;
    char        lengthAxis = 0, thicknessAxis = 0, heightAxis = 0;
    // STIFFENER : trace line on support face + web direction (unit)
    Vec3        p0, p1, web;
    // material / flange side seen from the moulded web face (unit, 0 = centred)
    Vec3        flange;
    std::string anchor;           // WEB_FACE (trace on moulded web face) | WEB_CENTER
    // PLATE : support plane (unit normal, offset = n.P) + rectangular contour
    Vec3        planeNormal;
    double      planeOffset = 0;
    Vec3        throwDir;         // plate thickness direction from moulded plane (0 = centred)
    char        uAxis = 0, vAxis = 0;
    double      uMin = 0, uMax = 0, vMin = 0, vMax = 0;
    std::string supportRef, gridRef, material, grade, status, note;
    // v3 associativity
    std::string planeGrid;        // PLATE : grid plane carrying the moulded plane (e.g. DECK_Z8500)
    std::string traceMode;        // STIFFENER : GRID_INTERSECT | ABSOLUTE
    std::string webGrid;          // STIFFENER : grid plane of the moulded web face (e.g. L.14)
    std::string supportGrid;      // STIFFENER : grid plane of the support (e.g. DECK_Z8500)
    std::string endLimit;         // STIFFENER : PANEL_BOUNDARY | ABSOLUTE
};

// Grid line (from <params>_grid.csv): position = base + index * spacing (family) or fixed
struct GridLine {
    char        axis = 0;
    std::string name, family, srsName;    // srsName = SFD SRS plane, e.g. LONG.14 (may be empty)
    int         index = 0;
    double      pos = 0, spacing = 0, base = 0;
    bool        hasFamily = false;
    double      Position() const { return hasFamily ? base + index * spacing : pos; }
};

// A plane resolved in CATIA: SRS plane (srs=true) or absolute reference plane created by the import
struct SrsRef {
    std::string id;          // builder handle
    std::string name;        // LONG.14 / HWO_REF_Z=8500.0
    double      offset = 0;  // requested position - plane position (mm), along the plane normal axis
    bool        srs = false;
};

// How the CAA builder defines a stiffener (v03, CAA Encyclopedia UC CreateStiffener / OnCrv)
struct TraceDef {
    std::string mode = "ON_CURVE";       // SURFSURF : panel DMS x SRS plane | ON_CURVE : panel DMS + absolute line
    std::string webPlaneId;              // SURFSURF : SRS plane of the moulded web face
    std::string webPlaneName;
    double      webOffset = 0;           // SURFSURF : second-surface offset (mm)
    std::string startLimitId, endLimitId;    // optional explicit limits (CROSS planes / panel limits)
    std::string startLimitName, endLimitName;
};

// Plane used as support (stiffener) or moulded plane (plate):  n.P = offset
struct PlaneDef {
    std::string key;          // e.g. "Z=14550"
    Vec3        normal;       // unit, axis-aligned in phase 1
    double      offset = 0;
    std::string gridRef;      // grid / SRS reference text, e.g. LONG.14+0
    std::string srsId;        // builder id of the SRS plane carrying this plane (empty -> absolute plane)
};

struct BuildResult {
    bool        ok = false;
    std::string objectId;     // name / id of created or found object
    std::string message;
    static BuildResult Ok(const std::string& id, const std::string& msg = "") { BuildResult r; r.ok = true; r.objectId = id; r.message = msg; return r; }
    static BuildResult Fail(const std::string& msg) { BuildResult r; r.message = msg; return r; }
};

struct ImportOptions {
    bool        createMissingSupport = true;  // create support panel if none matches
    double      supportPanelThickness = 10.0; // thickness of a created support panel (mm)
    double      coordTolerance = 0.5;         // mm, for support matching & validation
    double      gridSnapTolerance = 1.0;      // mm
    std::string defaultMaterial;              // used when CSV material is empty
    std::string defaultGrade;
    // anchor point used for a WEB_FACE stiffener when the material lies on the negative /
    // positive side of the web axis (CAA legal values; confirm left/right on first run)
    std::string anchorWebFaceNeg = "catStrWebSideLeft";
    std::string anchorWebFacePos = "catStrWebSideRight";
    bool        dryRun = false;               // validate + plan only
    // ---- v04 : target model ------------------------------------------------------
    std::string targetModel = "SFD";          // "SFD" (3D Part features) | "SDD" (one product per object)
    std::string sddPlateObject = "PANEL";     // SDD: "PANEL" (CreateProductPanel + Run) | "PLATE" (CreateProductPlate)
    std::string sddSrsProductTitle;           // SDD: title of the product holding the SRS part ("" = root product part)
    std::string sddRefProductTitle = "HWO_SDD_Ref"; // SDD: 3D shape product receiving absolute ref planes / trace lines
};

} // namespace hwo
#endif
