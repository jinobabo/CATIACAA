// =====================================================================
// HWOSmdModel.h  (HWO OUT-224  Rule-based Pipe / Cable Tray Support Modeling  v01)
// ---------------------------------------------------------------------
// Pure C++11, no CAA. Implements "Rule기반 Support 모델링 자동화_R1.pdf":
//   p1  SUPP model: Support → Frame (SCTN members) + Ancillaries, separate from steel outfitting
//   p2  Support / ancillary naming          p13-14 Main form + Personal Setting (Zone, Code, Index, FLG gap, Snip, Bracing)
//   p15-19 Create: pipe pick (Cp1, Cp2, Esc), Main frame (12), Ancillary direction, 1st option (Support Dimension,
//          Ancillary Information, Profile Pad, Weld Mark, Orthogonal to Pipe, Creation by Volume), 2nd option
//          (position offset FR/LH/LV, Adjust Support Height, Subtype & Angle, Leg position Width-Start/End, flange direction)
//   p16 rule miss → warning and NO modeling · hole at every frame–ancillary fastening point · SCTN NC information
//   p25 Special support: Master + Include Support / Include Profile
// plus the user requirement of 2026-11-14:
//   * supports for CATIA piping AND electrical cable trays
//   * when the pipe / tray moves, the support follows (Follow(): relate records → re-placed and re-sized support)
// Units mm, absolute ship coordinates: X = longitudinal (FR), Y = transverse, Z = vertical (up).
// =====================================================================
#ifndef HWOSmdModel_H
#define HWOSmdModel_H
#include "HWOSrlModel.h"
#include <map>
#include <string>
#include <vector>

namespace HWOSMD {

struct V3 {
  double x = 0, y = 0, z = 0;
  V3() {}
  V3(double a, double b, double c) : x(a), y(b), z(c) {}
  V3 operator+(const V3 &o) const { return V3(x + o.x, y + o.y, z + o.z); }
  V3 operator-(const V3 &o) const { return V3(x - o.x, y - o.y, z - o.z); }
  V3 operator*(double s) const { return V3(x * s, y * s, z * s); }
};
double Dot(const V3 &a, const V3 &b);
V3 Cross(const V3 &a, const V3 &b);
double Len(const V3 &a);
V3 Unit(const V3 &a);

// ---- a routed run: pipe (CATIPipPipeInstance) or cable tray ----
struct Run {
  std::string id;                  // PLM_ExternalID of the occurrence (stable key of the relate)
  HWOSRL::RunKind kind = HWOSRL::RUN_PIPE;
  std::vector<V3> pts;             // centre line nodes (absolute)
  double od = 0;                   // pipe outside diameter (incl. nothing) / tray width
  double h = 0;                    // tray height (0 for pipes)
  double insul = 0;                // insulation thickness (pipe)
  int nd = 0;                      // pipe N/D
  std::string spec, system, line;
  V3 trayUp = V3(0, 0, 1);         // tray "up" (bottom face normal flipped); pipes ignore
};

// ---- Personal Setting (p14) ----
struct Settings {
  std::string zone = "ZONE", code = "PM";   // Code: PA PD PM PG PR PS PT PU PC SP TS (p13)
  int index = 1, indexMax = 999;
  bool append = false, infill = true;       // Infill = first free number, Append = after the last one
  std::string area;                         // Support Area (OUT-223 rule area)
  double tolerance = 6;                     // pipe ↔ angle allowed gap (mm)
  double flgGapH = 10, flgGapV = 75;        // stiffener end ↔ angle (H/V)
  double minSnipOffset = 25, minSnipSize = 10;
  double bracingAngle = 30;                 // deg
  bool bracingProportion = true;            // "A" as proportion of span (else distance)
  double bracingOffset = 0.3;
  double pipeClear = 50;                    // outermost pipe surface → leg flange face (Width-S/E default)
  double maxBand = 1500;                    // Creation by Volume: pipes within ± this height of Cp1
};

enum Dir { DIR_DOWN = 0, DIR_UP = 1, DIR_SIDE = 2 };   // where the frame is fixed: deck (legs down), ceiling (legs up), wall

// ---- Create request (p15-19) ----
struct Request {
  std::vector<std::string> runIds;          // picked Cp1, Cp2, ... (order kept)
  V3 pick;                                   // picked point on Cp1 (station of the support)
  std::string mainType = "A";               // A B D E G H J K L M N O
  Dir ancDir = DIR_DOWN;                    // "Ancillary Direction" (-Z down = deck mounted)
  double footLevel = 0;                     // deck Z (DOWN) / ceiling Z (UP) / wall coordinate along -w (SIDE)
  std::string footHost;                     // structure plate / deck the legs land on (id, for the relate)
  // 1st option
  bool supportDimension = true, ancillaryInfo = true, profilePad = false, weldMark = false, orthogonalToPipe = true, creationByVolume = false;
  // 2nd option
  V3 offset;                                // support position offset in FR / LH / LV (mm) after the pick
  double widthStart = -1, widthEnd = -1;    // leg centre ↔ outermost pipe centre (-1 = from Settings)
  double adjustHeight = 0;                  // Adjust Support Height (+ raises the span)
  std::string subtypeOverride;              // Subtype & Angle (empty = rule)
  bool flipFlange = false;                  // angle flange direction
  // special support (p25)
  std::string master;                       // name of the master support when this one is included
  // OUT-225 modifications that a re-design must keep (Flip, Ancillary Manager "User Selection", zigzag)
  bool mirror = false;                      // cantilever leg on the other side (Flip)
  bool zigzag = false;                      // ancillary direction alternated (Ancillary Manager)
  std::map<std::string, std::string> ancOverride;   // run id → ancillary code chosen by the user (Rule과 무관하게 연결)
};

// ---- result objects ----
enum MemberRole { ROLE_SPAN = 0, ROLE_LEG = 1, ROLE_BRACE = 2, ROLE_HEADER = 3 };
struct Hole { double s = 0; double dia = 0; std::string forAnc; };            // position along the SCTN from its start
struct Member {
  std::string name;                         // <support>_SPAN / _LEG1 / _BRACE1 ...
  MemberRole role = ROLE_SPAN;
  std::string section, material;
  V3 a, b;                                  // axis start / end (anchor = top centre for the span)
  std::vector<Hole> holes;
  double snipStart = 0, snipEnd = 0;        // S40 → 40
  bool miterStart = false, miterEnd = false;
};
struct AncPlace {
  std::string runId, code, group, type, material, slidingPad;
  bool user = false, flip = false;          // user selection (not from the rule) / zigzag direction
  V3 at;                                    // contact point on the span (top of span, under the run)
  double rod = 0, hole = 0, od = 0;
  int nd = 0;
  std::string name;                         // UBLT-J-A2-S6-SL2 style (p2)
};
struct Pad { V3 at; std::string spec; std::string forMember; };
struct Relate {
  std::string runId;
  HWOSRL::RunKind kind = HWOSRL::RUN_PIPE;
  int seg = 0; double t = 0;                 // segment index and parameter of the frame plane cut
  int nn = 0;                                // node count of the run at the last sync (segment index valid only when unchanged)
  double w = 0;                              // lateral position in the support frame
  double dz = 0;                             // run centre height above span top (span axis)
  double od = 0, h = 0; int nd = 0;          // size at the last sync (resize / retype detection)
  std::string spec, system;
  std::string sig;                           // geometry signature of the run at the last sync
};
struct Frame { V3 o, n, w, up; };            // origin = Cp1 cut, n = frame plane normal, w = span direction, up = Z

enum Status { ST_NEW = 0, ST_UPTODATE, ST_FOLLOWED, ST_RESIZED, ST_RETYPED, ST_RIGID_RULE_WARN, ST_RUN_LOST, ST_ORPHAN, ST_FAILED };
const char *StatusName(Status s);

struct Support {
  std::string name;                          // 122UM-PM-001
  std::string area, mainType, subtype;
  Request req;                               // kept: Follow() re-designs with the same request
  Frame frame;
  double spanTop = 0, height = 0, wStart = 0, wEnd = 0;
  std::vector<Member> members;
  std::vector<AncPlace> anc;
  std::vector<Pad> pads;
  std::vector<Relate> rel;
  std::vector<std::string> include;          // special support: included supports / profiles (p25)
  std::string master;
  Status status = ST_NEW;
  std::vector<std::string> notes;            // rule notes / warnings
  // production info (OUT-225 Utilities) travels with the support
  std::map<std::string, std::string> prod;
  std::string color;
  int pvol = 0;                              // OUT-225 Pvol: 0 = same as pipe, 1 = normal to pipe
  // OUT-225 manual edits, replayed after every Design / Follow so they survive the pipe moving:
  //   SECTION|<member|SPAN|LEG|ALL>|<section>   EXTEND|<member>|dStart|dEnd     HOLE|<member>|s|dia|tag   DELHOLE|<member>|s
  //   SPLIT|<member>|s   MERGE|<memberA>|<memberB>   MITER|<member>|0/1|0/1   SNIP|<member>|start|end   PAD|<member>|0/1(end)|spec
  //   LUG|<member>|s|type   NOPAINT|<member>|s|len|dia   STIFF|<member>|s|t   ADDPROF|<name>|<section>|u,v,k|u,v,k (frame-local)   NOANC
  std::vector<std::string> edits;
  std::vector<std::string> editNotes;        // results of the replay (an edit whose member no longer exists is reported)
};

// ---- API ----
struct Result { bool ok = false; Support sup; std::vector<std::string> msgs; };

// Create a support (p16): rule check for every run → NO modeling on any miss
Result Design(const HWOSRL::RuleBook &book, const std::vector<Run> &runs, const Request &rq, const Settings &st,
              const std::vector<std::string> &existingNames);
// Runs a Creation-by-Volume request would include (between Cp1 and Cp2 in the frame plane)
std::vector<std::string> VolumeRuns(const std::vector<Run> &runs, const Request &rq, const Settings &st);
// Follow the related runs (pipe / tray moved, rerouted, resized, deleted). The support keeps its name.
//   rigid fall-back when the re-design misses a rule: translate by the anchor move, legs re-cut to the foot level.
Result Follow(const HWOSRL::RuleBook &book, const Support &old, const std::vector<Run> &runs, const Settings &st);
// true when any related run changed since the last sync (used by the PLM update actor → OutOfDate)
bool NeedsFollow(const Support &s, const std::vector<Run> &runs);
std::string RunSignature(const Run &r);
// Next free support name for Zone/Code (Infill or Append, p14)
std::string NextName(const Settings &st, const std::vector<std::string> &existing);

// ---- serialization (stored in the support as a String parameter, and in files) ----
std::string ToText(const Support &s);
bool FromText(const std::string &t, Support &s, std::string &err);
std::string RunsToText(const std::vector<Run> &runs);           // .hrun test / dump format
bool RunsFromText(const std::string &t, std::vector<Run> &runs, std::string &err);
std::string NcCsv(const std::vector<Support> &sups);            // SCTN NC information (p16) — format to agree with HWO
std::string Summary(const Support &s);
// replay Support::edits on the designed geometry (called by Design and Follow)
void ApplyEdits(Support &s);
V3 FrameToAbs(const Frame &f, const V3 &local);
V3 AbsToFrame(const Frame &f, const V3 &p);
// Personal Setting file (.hss, key=value, p14 'Setting 값 저장')
std::string SettingsToText(const Settings &st);
void SettingsFromText(const std::string &t, Settings &st);

} // namespace HWOSMD
#endif
