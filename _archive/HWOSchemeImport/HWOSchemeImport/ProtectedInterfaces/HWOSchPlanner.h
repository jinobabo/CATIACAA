// =====================================================================
// HWOSchPlanner.h  -  resolved scheme (HWOSchCore Result) -> ordered SFD / SDD build requests
// Framework : HWOSchemeImport.edu   Module : HWOSchemeCore.m   (pure C++, no CAA header)
// ---------------------------------------------------------------------
// The planner walks the generation order (deck -> girder -> floor -> bracket) and calls an
// ISchBuilder for every object.  Builders:
//   HWOSchSfdBuilderCAA (HWOSchemeCAA.m)  : SFD features in the UI-active SFD 3D Part
//   HWOSchSddBuilderCAA (HWOSchemeCAA.m)  : SDD products in the current SDD assembly
//   ConsoleSchBuilder   (here)            : dry run, prints the creation plan (Check command / tests)
// Geometry choices (all [D] unless noted):
//   panel support      = axis plane X/Y/Z = c  (SRS plane when one lies there, else absolute ref plane)
//   panel limits       = one plane per boundary edge, perpendicular to the panel (axis plane when the
//                        edge is axis-parallel), interior side passed to the builder
//   seams              = cutting planes (same rule as limits)
//   plates             = thickness / material / throw per plate, matched by centroid after the cut
//   stiffeners         = on-curve stiffener on an absolute trace line (moulded line a->b),
//                        web direction = SID (down), thickness side = demo v24 mould rule
//   flanges (FLA)      = flat-bar stiffener along each boundary segment                 [A]
//   openings (HOL)     = 3D-object opening from a closed contour (circle / slot shape)  [C api]
//   slots (CUT)        = Slot on the penetrated panel, penetrating stiffener = created profile, type via map
//   endcuts (STI CUT=) = Endcut initialised by name (AM CUT code -> Data Setup endcut name via map)
// =====================================================================
#ifndef HWOSchPlanner_H
#define HWOSchPlanner_H

#include "HWOSchCore.h"

namespace hwosch {

struct MapTable {
    std::map<std::string, std::string> m;
    std::string Get(const std::string& key, const std::string& dflt) const { auto it = m.find(key); return it == m.end() ? dflt : it->second; }
    bool Has(const std::string& key) const { return m.count(key) != 0; }
};
// two columns key,value (header row and '#' lines ignored)
bool LoadMapCsv(const std::string& text, MapTable& out, std::string& err);

struct BuildOptions {
    std::string target = "SFD";          // SFD | SDD | CHECK
    bool includeAssumed = false;         // mirrored / copied assumption panels (demo "가정")
    bool skipApprox = false;             // skip panels that use the approximate hull / name rules
    bool openings = true, slots = true, endcuts = true, flanges = true;
    bool msiThrowToMsiSide = true;       // plate thickness towards the MSI side (222-000 bottom: MSI=BOT -> -Z)  [D]
    bool invertAnchor = false;           // flip catStrWebSideLeft / Right after the first CATIA run           [E]
    double tol = 0.5;                    // mm
    MapTable sectionMap;                 // AM label "T 625x200x12.5x25" -> CATIA section name
    MapTable materialMap;                // "AH32" -> CATIA material
    MapTable slotMap;                    // HWO slot family / AM CUT code -> SDD slot name
    MapTable endcutMap;                  // AM endcut CUT code -> Data Setup endcut name
};

struct PlaneReq {
    bool axisPlane = true; char axis = 0; double value = 0;    // axis plane
    P3 root{ {0, 0, 0} }, u{ {0, 0, 0} }, v{ {0, 0, 0} };       // general plane (root + 2 directions)
    P3 normal{ {0, 0, 0} }; double d = 0;                       // n.P = d (unit n)
    std::string key, name;
};
struct PanelReq {
    std::string name, category = "SldPanel", supportId, material, throwDir;   // throwDir: Xp Xm Yp Ym Zp Zm or ""
    std::vector<std::string> limitIds; std::vector<int> limitSide;            // interior on +normal side = 1, else -1
    std::vector<std::string> limitNames;
    bool concave = false; double thickness = 10;
    char axis = 0; double value = 0;
};
struct PlateReq { std::string pos, material, throwDir; double thickness = 0; P3 centroid{ {0, 0, 0} }; std::vector<P3> poly; };
struct StiffReq {
    std::string name, section, sectionLabel, material, category, webDir, flangeDir, anchor;
    P3 a{ {0, 0, 0} }, b{ {0, 0, 0} }, down{ {0, 0, 0} }, mould{ {0, 0, 0} };
    bool isFlange = false;
};
struct OpeningReq { std::string name, typ; P3 c{ {0, 0, 0} }, n{ {0, 0, 0} }, u{ {0, 0, 0} }; double w = 0, h = 0; std::vector<P3> contour; };
struct SlotReq { std::string name, slotType, amCode, fam, penetrating; P3 at{ {0, 0, 0} }; double w = 0, h = 0; std::vector<std::pair<std::string, std::string> > params; };
struct EndcutReq { int extremity = 1; std::string stiffener, name, amCode; };   // 1 start, 2 end

class ISchBuilder {
public:
    virtual ~ISchBuilder() {}
    virtual bool Begin(const BuildOptions& opt, std::string& msg) = 0;
    virtual bool Plane(const PlaneReq& p, std::string& id, std::string& msg) = 0;
    virtual bool Panel(const PanelReq& p, std::string& id, std::string& msg) = 0;
    virtual bool Plates(const std::string& panelId, const std::vector<std::string>& cutIds, const std::vector<PlateReq>& plates, std::string& msg) = 0;
    virtual bool Stiffener(const std::string& panelId, const StiffReq& s, std::string& id, std::string& msg) = 0;
    virtual bool Opening(const std::string& panelId, const OpeningReq& o, std::string& msg) = 0;
    virtual bool Slot(const std::string& panelId, const std::string& penetratingId, const SlotReq& s, std::string& msg) = 0;
    virtual bool Endcut(const std::string& stiffId, const EndcutReq& e, std::string& msg) = 0;
    virtual bool End(bool commit, std::string& msg) = 0;
};

struct PlanLine { std::string panel, kind, name, status, msg; };   // status: OK | SKIP | FAIL
struct PlanReport {
    std::vector<PlanLine> lines;
    int panels = 0, plates = 0, stiffs = 0, flanges = 0, openings = 0, slots = 0, endcuts = 0, skipped = 0, failed = 0;
    std::string Csv() const;
    std::string Summary() const;
};
PlanReport ExecutePlan(const Result& r, const BuildOptions& opt, ISchBuilder& b);

// demo v24 mould (thickness) side of a stiffener web: dominant axis of down x along,
// + side, port / starboard symmetric (Y < 0 -> -Y, outboard from CL), REV flag flips
P3 MouldDir(const Stiff& s);
std::string OrientName(const P3& v);                 // dominant axis -> "Xp" / "Xm" / ...
std::string DefaultSectionName(const std::string& amLabel);   // "T 625x200x12.5x25" -> "T625x200x12.5x25"

class ConsoleSchBuilder : public ISchBuilder {
public:
    std::vector<std::string> log; int n = 0;
    bool Begin(const BuildOptions& opt, std::string& msg) override;
    bool Plane(const PlaneReq& p, std::string& id, std::string& msg) override;
    bool Panel(const PanelReq& p, std::string& id, std::string& msg) override;
    bool Plates(const std::string& panelId, const std::vector<std::string>& cutIds, const std::vector<PlateReq>& plates, std::string& msg) override;
    bool Stiffener(const std::string& panelId, const StiffReq& s, std::string& id, std::string& msg) override;
    bool Opening(const std::string& panelId, const OpeningReq& o, std::string& msg) override;
    bool Slot(const std::string& panelId, const std::string& penetratingId, const SlotReq& s, std::string& msg) override;
    bool Endcut(const std::string& stiffId, const EndcutReq& e, std::string& msg) override;
    bool End(bool commit, std::string& msg) override;
private:
    std::map<std::string, std::string> planes;
};

} // namespace hwosch
#endif
