// =====================================================================
// HWOStairTypes.h  —  HWO parametric steel stair (v01)
//   Pure C++ (no CAA). Shared by the planner (HWOStairCore.m), the CAA
//   builder (HWOStairCAA.m) and the console test harness (test/).
//
//   Reference model : AVEVA 152UM-FTIL301-P-11A (inclined steel stair,
//   55 deg, 2 x SCC125X50X3.2X20 stringers, 2.3T bent treads, ERW-SPP-20A rails)
//   All lengths in mm, angles in degrees, coordinates = ship coordinates
//   (X fwd, Y port, Z up) as in the AVEVA ATT file.
// =====================================================================
#ifndef HWOStairTypes_H
#define HWOStairTypes_H
#include <string>
#include <vector>

namespace hwo { namespace stair {

struct Vec3 { double x, y, z; Vec3() : x(0), y(0), z(0) {} Vec3(double a, double b, double c) : x(a), y(b), z(c) {} };

// descent direction of the stair (horizontal direction from top to bottom)
enum Heading { HeadingMinusX = 0, HeadingPlusX = 1, HeadingMinusY = 2, HeadingPlusY = 3 };

// tread spacing rule
//   RiseEqual    : n = ceil(H / maxRise), every rise = H / n           (default, chosen by HWO 2026-11-02)
//   RiseFixedTop : constant pitch "fixedRise" from the top landing,     (AVEVA original: 229.42, short last step)
//                  remainder at the bottom
enum RiseMode { RiseEqual = 0, RiseFixedTop = 1 };

struct StairParams
{
  // ---- primary parameters (dialog) ---------------------------------
  std::string tag;          // stair id, used for names: <tag>_STR_L ...
  double heightMm;          // H : lower floor -> upper landing surface
  double widthMm;           // W : clear width between stringer webs (= tread length)
  double angleDeg;          // theta : stringer inclination from horizontal
  double maxRiseMm;         // RiseEqual : n = ceil(H / maxRise)
  int    riseMode;          // RiseMode
  double fixedRiseMm;       // RiseFixedTop pitch
  Vec3   topRef;            // top end of the left stringer reference line (AVEVA SCTN POSS)
  int    heading;           // Heading

  // ---- options -------------------------------------------------------
  bool withHandrail;        // pipe rails + posts (both sides)
  bool withEnds;            // top extension, bottom foot, end clip plates
  bool withSupport;         // middle support angle + bracket plates
  bool withTreadLips;       // 30 mm bent lips (front / back) on every tread

  // ---- detail dimensions (defaults measured on 152UM-FTIL301-P-11A) ---
  double landingDropMm;     // topRef.z - upper landing surface              112.5
  double topExtMm;          // horizontal stringer extension at the top        80
  double bottomEndRiseMm;   // stringer bottom end above the lower floor     179.413
  double footLenMm;         // vertical foot length                           140
  double footBackMm;        // foot offset uphill from the stringer end       125
  double treadDepthMm;      // tread depth                                    180
  double treadNosingMm;     // tread front beyond the stringer line            30
  double treadThkMm;        // tread plate thickness                           2.3
  double lipMm;             // lip height                                      30
  double railOffsetYMm;     // rail plane outside the stringer web plane       25
  double railVertMm;        // vertical height of the top rail above the stringer line  784.55 (= 450 / cos55)
  double postSpacingMm;     // post spacing along the stringer                           800
  double postFirstMm;       // first post, distance from the stringer bottom end (along line) 798.95
  double postMinTopMm;      // no post closer than this to the top end                   200
  double railLegOffsetMm;   // bottom vertical leg of the top rail, beyond the stringer end  13.6
  double railKinkAboveMm;   // top rail kinks where it reaches topRef.z + this         3.75
  double railTopSMm;        // top rail end, horizontal distance from topRef (- = towards landing) -40
  double railTopRiseMm;     // top rail highest point above topRef.z                  1169.25
  double supportRatio;      // middle support station along the stringer (0 = top)   0.65429
  double supportPerpMm;     // support offset normal to the stringer line (- = below) -206.9
  double supportReachMm;    // support angle reach beyond the right stringer web      720
  double bracketAtMm;       // first bracket plate, distance beyond right stringer web 112
  double bracketGapMm;      // gap between the two bracket plates                    16
  double clipThkMm;         // end clip plate thickness                               6
  double bracketThkMm;      // bracket plate thickness                                8
  double webThkMm;          // stringer web thickness (clip plate plane)              3.2

  // ---- AVEVA section / material names (CATIA names: HWOStairSectionMap) --
  std::string secStringer;  // SCC125X50X3.2X20
  std::string secRail;      // ERW-SPP-20A
  std::string secSupport;   // SEA75X6
  std::string material;     // SS400

  StairParams();
};

// one straight member (SFD Member Point-Point)
struct MemberSpec
{
  std::string id;           // <tag>_STR_L
  std::string role;         // STRINGER | TOP_EXT | FOOT | RAIL_TOP | RAIL_MID | POST | SUPPORT
  std::string section;      // AVEVA section name
  std::string anchor;       // CATIA anchor point (catStrTopLeft ...)          [E] tune on first run
  double betaDeg;           // section rotation about the member axis           [E]
  Vec3 p1, p2;              // global, mm
};

// one flat convex plate (SFD Panel on a support plane, limited by edge planes)
struct PlateSpec
{
  std::string id;           // <tag>_TRD_05
  std::string role;         // TREAD | LIP | LANDING | CLIP | BRACKET
  double thkMm;
  std::vector<Vec3> poly;   // global, mm, convex, counter-clockwise seen from the throw side
  Vec3 throwDir;            // unit vector: side to which the thickness is thrown
};

struct StairDerived
{
  double zTop, zLanding, zFloor;   // topRef.z, landing surface, lower floor
  double length;                   // stringer reference line length
  double run;                      // horizontal run of the stringer line
  int    risers;                   // number of rises (floor -> landing)
  int    treads;                   // treads between floor and landing (= risers - 1)
  double rise, going;              // mm
  int    posts;                    // posts per side
  StairDerived() : zTop(0), zLanding(0), zFloor(0), length(0), run(0), risers(0), treads(0), rise(0), going(0), posts(0) {}
};

struct StairPlan
{
  StairParams params;
  StairDerived d;
  std::vector<MemberSpec> members;
  std::vector<PlateSpec>  plates;
  std::vector<std::string> warnings;
  std::vector<std::string> errors;   // not empty -> nothing is built
  bool ok() const { return errors.empty(); }
};

struct BuildResult { bool ok; std::string id; std::string msg; BuildResult() : ok(false) {} BuildResult(bool o, const std::string& i, const std::string& m = "") : ok(o), id(i), msg(m) {} };

struct BuildSummary
{
  int membersOk, membersFailed, platesOk, platesFailed, deletedOld;
  std::vector<std::string> log;
  BuildSummary() : membersOk(0), membersFailed(0), platesOk(0), platesFailed(0), deletedOld(0) {}
};

}} // namespace hwo::stair
#endif
