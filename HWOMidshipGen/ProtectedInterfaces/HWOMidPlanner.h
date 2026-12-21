// =====================================================================
// HWOMidPlanner.h  -  HWO Midship SFD generator v02 : model -> CATIA creation plan (pure C++14)
//   The plan is CAA-neutral: reference planes / cylinder / closed contours (mm, absolute) and SFD
//   requests (panel, stiffener, opening) that refer to them by index.
//   HWOIMidBuilder is implemented by the CAA layer (HWOMidBuilderCAA) and by the console test builder.
//
//   Conventions (all [A] = assumption, switchable in PlanOptions / hwo_mid_options.txt):
//     plane      n . x = d  (n unit, x in mm). Limit side +1 keeps n . x >= d, -1 keeps n . x <= d
//     plate      support plane normal = thickness direction; throwSide +1 -> thickness on the normal side
//                stiffened plates: thickness AWAY from the stiffener side (moulded line on the stiffener side)
//                girder / stringer / coaming / long. bulkhead / transverse web : centred on the support
//     stiffener  SurfSurf : first = panel, second = plane through the trace normal to the plate (LONG / DECK
//                plane for flat plates), limits = model end planes; web toward the stiffener side
//     side frame stiffener on the side shell panel, second = frame plane, limits = hopper top / topside bottom
//     web/floor  panel on the frame plane, limit = one closed contour (v02: sketch on the frame plane, v01: polyline) ; manholes = openings
// =====================================================================
#ifndef HWOMidPlanner_H
#define HWOMidPlanner_H

#include "HWOMidTypes.h"

namespace hwo { namespace mid {

struct PlanOptions {
    std::string tag;                         // object name prefix, e.g. MS  ->  MS_BOT, MS_SS-BOT-01 ...
    bool stiffeners, transverse, openings, sideFrames;   // sideFrames = side frames (single side) + deck transverses
    bool tankHoles;                          // v02.3 : lightening holes in the lower hopper / topside tank part of the webs (not in the demo)
    std::string plateThrow;                  // away | toward | unknown   (relative to the stiffener side)
    std::string anchor;                      // stiffener anchor point (CAA legal value), default catStrWebCenter
    std::string hpFlange;                    // cl | down | none  (HP bulb side; T / FB symmetric -> Unknown)
    std::map<std::string, std::string> sectionMap;     // demo profile -> CATIA section name
    std::map<std::string, std::string> materialMap;    // demo grade   -> CATIA material name
    std::map<std::string, std::string> categoryMap;    // group key (bot..web, "stiff", "sf") -> SFD category
    PlanOptions();
    std::string Section(const std::string& demo) const;
    std::string Material(const std::string& demo) const;
    std::string Category(const std::string& grp) const;
};

struct RefPlane {
    std::string key, name;
    double n[3], dMm;                        // n . x = d
    int axis;                                // 0 X (frame) 1 Y (long.) 2 Z (deck) -1 inclined  -> SRS hook (v02)
    double posMm;                            // d along the axis when axis >= 0
};
struct RefCylinder { std::string name; double c[3], axis[3]; double rMm, len1Mm, len2Mm;
                     // v02.2 : bilge arc actually used by the plate, angles in the frame plane measured from +Y toward +Z,
                     //         counter-clockwise from a0 to a1 (port -90 -> 0, starboard 180 -> 270). CAA builds THIS arc as the
                     //         panel support (sketch arc + extrude) instead of the full cylinder (v02.1 run: plate not cut)
                     double a0Deg = 0, a1Deg = 90; };
struct Contour { std::string name; std::vector<double> xyzMm; int plane; Contour() : plane(-1) {} };   // closed contour, x y z triples;
                                                                         // plane = planar support (v02: sketch on it), -1 = none

struct LimitRef { int plane; int side; };

struct PanelReq {
    std::string name, id, grp, side, kind;   // kind : long | trans | flange
    std::string category, material;
    int supportPlane, supportCylinder;       // one of them >= 0
    std::vector<LimitRef> limits;            // plane limits (long. plates, flanges)
    int contour;                             // closed contour limit (transverse webs) or -1
    double tMm;
    int throwSide;                           // +1 same as support normal, -1 opposite, 0 unknown
    bool centred;
    PanelReq() : supportPlane(-1), supportCylinder(-1), contour(-1), tMm(0), throwSide(0), centred(false) {}
};
struct StiffReq {
    std::string name, kind, plateId;         // kind : long | sideframe
    int panel, secondPlane, startLimit, endLimit;
    std::string section, material, category, anchor, web, flange;    // web / flange : Xp Xm Yp Ym Zp Zm or ""
    StiffReq() : panel(-1), secondPlane(-1), startLimit(-1), endLimit(-1) {}
};
struct OpeningReq { std::string name; int panel, contour; };

struct MidPlan {
    std::string tag, setName;                // geometrical set of the reference geometry : HWO_MID_<tag>
    std::vector<RefPlane> planes;
    std::vector<RefCylinder> cylinders;
    std::vector<Contour> contours;
    std::vector<PanelReq> panels;
    std::vector<StiffReq> stiffeners;
    std::vector<OpeningReq> openings;
    std::vector<std::string> notes;
    bool ok;
    MidPlan() : ok(false) {}
};

MidPlan PlanMidship(const Model& m, const PlanOptions& opt);
std::string PlanSummary(const MidPlan& p);
std::string PlanCsv(const MidPlan& p);       // one line per request (offline check)

// options file : key=value  (tag, stiffeners, transverse, openings, sideFrames, plateThrow, anchor, hpFlange,
//                section.<demo>=<catia>, material.<grade>=<catia>, category.<grp>=<category>)
bool LoadOptionsText(const std::string& text, PlanOptions& ioOpt);
std::string OptionsToText(const PlanOptions& opt);

// ------------------------------------------------------------------ builder interface
class HWOIMidBuilder {
public:
    virtual ~HWOIMidBuilder() {}
    virtual bool Begin(const MidPlan& plan, std::string& oMsg) = 0;           // context, reference set
    virtual int  DeletePrevious(const MidPlan& plan) = 0;                     // regeneration (same tag)
    virtual bool Plane(int i, const RefPlane& p, std::string& oMsg) = 0;      // grid hook (GSD plane now, SRS later)
    virtual bool Cylinder(int i, const RefCylinder& c, std::string& oMsg) = 0;
    virtual bool ContourGeom(int i, const Contour& c, std::string& oMsg) = 0;
    virtual bool Panel(int i, const PanelReq& p, std::string& oMsg) = 0;
    virtual bool Stiffener(int i, const StiffReq& s, std::string& oMsg) = 0;
    virtual bool Opening(int i, const OpeningReq& o, std::string& oMsg) = 0;
    virtual void End(bool iOk) = 0;
};

struct BuildSummary {
    bool started;
    int deleted, planesOk, planesFail, geomOk, geomFail, panelsOk, panelsFail, stiffOk, stiffFail, openOk, openFail, skipped;
    std::vector<std::string> log;            // failures / skips (first ones)
    BuildSummary() : started(false), deleted(0), planesOk(0), planesFail(0), geomOk(0), geomFail(0), panelsOk(0), panelsFail(0),
                     stiffOk(0), stiffFail(0), openOk(0), openFail(0), skipped(0) {}
};
BuildSummary BuildMidship(const MidPlan& plan, HWOIMidBuilder& b, bool iDeletePrevious);
std::string SummaryText(const BuildSummary& s);

}} // namespace hwo::mid
#endif
