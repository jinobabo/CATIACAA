// =====================================================================
// HWOMidTypes.h  -  HWO Midship SFD generator v01 : data types (pure C++14, no CAA)
//   Port of the demo core  OUTPUT/DEMO/HWO_SFD_Midship_Parametric_Demo_v01_CATIA-UI.html  (const CORE)
//   Units : model geometry in METRES (as the demo), inputs as in the demo dialog
//           (L B D T in m, everything else in mm, plate t in mm).
//   Axes  : X fwd from AP, Y to port, Z up from BL. Section geometry is (y, z).
// =====================================================================
#ifndef HWOMidTypes_H
#define HWOMidTypes_H

#include <map>
#include <string>
#include <vector>

namespace hwo { namespace mid {

typedef std::vector<double> Pt;              // {y, z}  (m)
typedef std::vector<Pt>     Poly;

struct Scant { double t; bool hasT; std::string mat, prof; Scant() : t(0), hasT(true) {} };

// demo groups (order = demo GROUPS)
extern const char* const GROUP_KEYS[14];
struct GroupInfo { const char *key, *en, *ko, *cat; };
const GroupInfo* Group(const std::string& key);

struct Inputs {
    std::string type;                        // bulk | tanker | container | custom
    double L, B, D, T, Cb;                   // m
    double hDB, wDS, R, hHop, wHop, hTop, wTop, hatchW, hCo;   // mm
    bool   coCont;
    int    nLB;
    double yLB, fs;                          // mm
    int    webN;
    double sB, sS, sD, sG, sStr;             // mm
    int    nWeb;
    std::map<std::string, Scant> sc;         // key = group key
    Inputs();
};

struct Issue { std::string lv, msg; };       // lv = "NG" | "WARN"

struct Frame { std::string name; int fr; double x; bool web; };

struct Plate {
    std::string id, grp, side, label;        // side P / S / C
    Poly   pts;                              // section polyline (m)
    double t;                                // m
    std::string mat;
    bool   strength;
};

struct StiffPos { double y, z, ny, nz; };    // position (m) + unit normal toward the stiffener side

struct Profile {                             // parsed demo profile name (mm)
    std::string name, type;                  // FB | HP | T
    double h, tw, hb, bw, bf, tf;
    Profile() : h(0), tw(0), hb(0), bw(0), bf(0), tf(0) {}
};
struct ProfProps { double A, e, Is, Iw; };    // m2, m, m4, m4

struct StiffSys {
    std::string id, grp, side, plate, prof;
    Profile P; ProfProps pr;
    std::vector<StiffPos> list;
    double t;                                // plate thickness (m)
};

struct PolyWithHoles { Poly c; std::vector<Poly> h; };
struct Box { Poly rect; double dx; };

struct Member {
    std::string id, grp, mtype, prof;
    int    fr;
    double x, t;                             // m (t = 0 : none)
    std::vector<PolyWithHoles> polys;        // web / floor rings (P and S)
    std::vector<Box> boxes;                  // side frame / deck transverse boxes
    double area;                             // m2 (rings, holes deducted)
    double vol;  bool hasVol;                // m3 per metre (side frame, deck transverse)
    Member() : fr(0), x(0), t(0), area(0), vol(0), hasVol(false) {}
};

struct Geo {
    double B, B2, D, T, L, R, hDB, wDS, yIS, ySide, yHS, zHT, zTL, yTE, hH, hCo;
    bool ds, hop, top;
    Poly arc, outer, IC;
    std::vector<double> girY, strZ, lbY;
    double x0, x1, xm, fs, webSp;
};

struct Props {
    double A, NA, I, Zd, Zb, cn, kd, kb, Wd, Wb, rd, rb, wLong, wTrans;
    int nEl;
};

struct Model {
    bool ok;
    std::vector<Issue> issues;
    Inputs inp;
    Geo geo;
    std::vector<Frame> frames;
    std::vector<int> webFR;
    int FRm;
    std::vector<Plate> plates;
    std::vector<StiffSys> stiffs;
    std::vector<Member> members;
    Props props;
    Model() : ok(false), FRm(0) {}
    const Plate* PlateById(const std::string& id) const;
    const StiffSys* StiffOfPlate(const std::string& plateId) const;
    int StiffenerCount() const;
};

struct AutoSizeLog { std::string grp; double from, to; };
struct AutoSizeResult { bool ok; Inputs inp; Model model; std::vector<AutoSizeLog> log; };

}} // namespace hwo::mid
#endif
