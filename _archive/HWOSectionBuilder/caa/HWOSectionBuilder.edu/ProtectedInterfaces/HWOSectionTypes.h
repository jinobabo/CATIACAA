// HWOSectionTypes.h — v01
// Plan of one Structure Section reference (what the CAA layer must create), CAA-independent.
// Units: lengths in mm, areas in mm2 (the CAA bridge converts to MKS for Knowledge parameters).
#ifndef HWOSectionTypes_H
#define HWOSectionTypes_H
#include <string>
#include <vector>

namespace hwo {

enum ParmKind { PK_Length, PK_Area, PK_String };
struct ParmDef {
    std::string name;      // = Design Table column name (AutomaticAssociations matches by name)
    ParmKind    kind;
    double      value;     // mm or mm2 (initial value = first DT row)
    std::string text;      // PK_String
    bool        helper;    // true = HWO helper parameter driven by a formula (not a DT column)
};

struct P2 { double x, y; };
enum SegKind { SK_Line, SK_Circle };
struct SegDef {
    SegKind     kind;
    P2          a, b;      // line start / end (mm, sketch H/V coordinates)
    P2          c;         // circle centre
    double      r;         // circle radius
    std::string key;       // Section key name (Naming Section Edges), e.g. "MoldedFlange1"
    int         keyNo;     // Section key number (CATStrKeyForSection.KeyN) appended to the feature name "(N)"
};

enum CstKind {
    CK_Horizontal,    // line
    CK_Vertical,      // line
    CK_Coincident,    // end point of s1 (end1: 0 start / 1 end) with end point of s2
    CK_Distance,      // distance between two parallel lines s1, s2   -> bound to parm
    CK_Radius,        // circle s1                                    -> bound to parm
    CK_Concentric     // circles s1, s2
};
struct CstDef {
    CstKind     kind;
    int         s1, end1, s2, end2;
    std::string parm;      // driving parameter name ("" = not bound)
    double      value;     // expected value (mm) — used for self-check and as initial value
};

struct FormulaDef { std::string target, expr; std::vector<std::string> inputs; };

enum PlanLevel { PL_Full, PL_Partial, PL_GeometryOnly };

struct SectionPlan {
    std::string shape;            // FB, TR, ...
    std::string title;            // "Rolled T-bar"
    std::string profileType;      // Tee, Angle, ...
    std::string rowName;          // Section size of the row used for the initial values
    PlanLevel   level;
    std::vector<ParmDef>    parms;
    std::vector<SegDef>     segs;
    std::vector<CstDef>     csts;
    std::vector<FormulaDef> formulas;
    std::vector<std::string> warnings;
};

const char* LevelName(PlanLevel);

} // namespace hwo
#endif
