// =====================================================================
// HWOSrlModel.h  (HWO OUT-223  Area-based Pipe/Tray Support Rule  v01)
// ---------------------------------------------------------------------
// Pure C++11, no CAA. Rule book = what HWO calls "Design Rules" (Area기반 Support Rule 정의 시스템 구축_R1.pdf):
//   p1/p8  Support Area      : Project, Name, Description, Type(구역), Min/Max Bore      → Area
//   p2/p9  Ancillary Selection: ▶ / ◀ between the catalogue and the area list             → Area::ancSel
//   p3/p10 Ancillary Type     : Common specs (System Code 무관), N/D별 type, Apply         → Area::commonSpecs / commonType
//   p12/13 Specific Rules     : per spec, System Codes + N/D별 type                       → Area::specific
//   p4/p14 Profile Selection  : Span / Leg profile spec                                   → Area::spanProfiles / legProfiles
//   p5/p15 Support Type & Size: Max Height ranges, per main type: Bore → Subtype, Span, Leg, Leg Pad → Area::typeSize
//   p7     Sliding Pad Material                                                           → Area::slidingPad
//   p6     Export / Import between ships (AAAA호선 → BBBB호선), Practice 문건 생성         → ExportAreas / ImportBook / PracticeHtml
//   p8     Excel export of everything linked to the area                                   → ExcelXml
// Cable tray (user request 2026-11-14, not in the HWO PDF → Assumption): Area::trayAnc + trayTypeSize keyed by tray width.
// Units: mm. N/D key = nominal bore in mm (15, 20, 25 ...).
// =====================================================================
#ifndef HWOSrlModel_H
#define HWOSrlModel_H
#include <map>
#include <set>
#include <string>
#include <vector>

namespace HWOSRL {

// ---- catalogue (PSM-CATALOGUE / CATA PSM-ANCIL, 545 types at HWO; sample file in data/) ----
struct Ancillary {
  std::string code;        // UBLTA1-MG
  std::string group;       // UBLT / STRP / PLCP / STFF / IDT / SPAD / CLMP / TRCL(tray clamp, assumption) ...
  std::string type;        // A1, A2, B1, C4 ...
  std::string material;    // S4 / S6 / MG / MHG / MB / BR / CP
  double rod = 0;          // rod / bolt diameter (mm)
  double hole = 0;         // hole diameter in the section (mm)  → OUT-224 hole creation
  double ndMin = 0, ndMax = 1e9;   // usable N/D (or tray width) range
  std::string desc;
};
struct ProfileSpec { std::string name; double h = 0, b = 0, t = 0; std::string shape; };   // /SEA60X6.SS400 → 60,60,6,"L"

// ---- Support Type & Size (p15) ----
struct TSRow { std::string subtype, span, leg, pad; };            // "Unset" = not allowed (→ rule miss)
struct HeightBucket { double maxH = 0; std::string profileSpec, material; std::map<int, TSRow> rows; };   // rows keyed by N/D (or width)
struct TypeSize { std::string mainType; std::vector<HeightBucket> buckets; };                         // ascending maxH

struct SpecRule { std::string spec; std::set<std::string> systems; std::map<int, std::string> ndType; };

struct Area {
  std::string project, name, desc, kind;   // kind: MACH(기장) / HULL(선장) / ACCOM(선실) / TANK / OTHER
  int minBore = 0, maxBore = 0;
  std::vector<std::string> ancSel;         // Ancillary Selection (ordered as displayed)
  std::vector<std::string> commonSpecs;    // "*" = every spec (new specs reflected automatically, p3)
  std::map<int, std::string> commonType;   // N/D → ancillary code
  std::vector<SpecRule> specific;          // Specific Rules
  std::vector<std::string> spanProfiles, legProfiles;
  std::map<std::string, TypeSize> typeSize;     // main type (A,B,D,E,G,H,J,K,L,M,N,O) → table
  std::map<std::string, std::string> slidingPad; // pipe spec → pad code (SL2, TL4 ...)
  // ---- cable tray (assumption) ----
  std::map<int, std::string> trayAnc;           // max tray width → clamp code (first key ≥ width)
  std::map<std::string, TypeSize> trayTypeSize; // rows keyed by max tray width
};

struct RuleBook {
  std::string project, ship;               // ship = 호선 (AAAA)
  std::vector<Ancillary> catalogue;
  std::vector<ProfileSpec> profiles;
  std::vector<Area> areas;
  std::vector<std::string> pipeSpecs;      // specs known when the book was saved (CATIA: CATIPipSessionResourcesMgr::GetSpecNames)
};

// ---- messages ----
struct Msg { int level = 0; std::string area, text; };   // 0 info, 1 warning, 2 error
typedef std::vector<Msg> Msgs;

// ---- rule query used by OUT-224 (Rule기반 Support 모델링 자동화_R1 p16) ----
enum RunKind { RUN_PIPE = 0, RUN_TRAY = 1 };
struct Query {
  std::string area, spec, system, mainType;
  RunKind kind = RUN_PIPE;
  int nd = 0;              // pipe N/D (mm)
  double width = 0;        // tray width (mm)
  double height = 0;       // support height (mm) = Height-S/E
};
struct Decision {
  bool ok = false;
  std::string source;      // COMMON / SPECIFIC:<spec> / TRAY
  Ancillary anc;           // resolved ancillary (catalogue row)
  std::string subtype, span, leg, pad, slidingPad, profileSpec, material;
  double bucketMaxH = 0;
  int rowKey = 0;
  std::vector<std::string> why;   // reasons when !ok, notes when ok
};

// ---- API ----
Area *FindArea(RuleBook &b, const std::string &name);
const Area *FindArea(const RuleBook &b, const std::string &name);
const Ancillary *FindAnc(const RuleBook &b, const std::string &code);
const ProfileSpec *FindProfile(const RuleBook &b, const std::string &name);
ProfileSpec ParseProfileName(const std::string &name);   // "/SEA60X6.SS400" "L50x50x6" "SCH42X42X2.7" → dims (best effort)

// Support Area list (p8): Create / Modify / Delete
bool CreateArea(RuleBook &b, const Area &a, Msgs &m);
bool ModifyArea(RuleBook &b, const std::string &oldName, const Area &a, Msgs &m);
bool DeleteArea(RuleBook &b, const std::string &name, Msgs &m);
// Ancillary Selection (p9): ▶ add / ◀ remove
int AddAncillaries(RuleBook &b, const std::string &area, const std::vector<std::string> &codes, Msgs &m);
int RemoveAncillaries(RuleBook &b, const std::string &area, const std::vector<std::string> &codes, Msgs &m);
// Ancillary Type (p10-13): Apply
bool ApplyCommon(RuleBook &b, const std::string &area, const std::vector<std::string> &specs, const std::map<int, std::string> &ndType, Msgs &m);
bool ApplySpecific(RuleBook &b, const std::string &area, const SpecRule &r, Msgs &m);
// Support Type & Size (p15): Apply
bool ApplyTypeSize(RuleBook &b, const std::string &area, const TypeSize &ts, Msgs &m, bool tray = false);
// whole-book check (overlapping / missing height ranges, bores outside the area, unknown ancillaries ...)
int Validate(const RuleBook &b, Msgs &m);
// rule lookup (OUT-224)
Decision Resolve(const RuleBook &b, const Query &q);
// N/D keys an area should cover (area min..max ∩ standard bores)
std::vector<int> StandardBores(int minBore, int maxBore);

// ---- I/O (HWOSrlIO.cpp) ----
bool ReadBook(const std::string &path, RuleBook &b, std::string &err);
bool ReadBookText(const std::string &text, RuleBook &b, std::string &err);
std::string WriteBookText(const RuleBook &b);
bool WriteBook(const std::string &path, const RuleBook &b, std::string &err);
bool ReadCatalogueCsv(const std::string &path, RuleBook &b, std::string &err);   // code;group;type;material;rod;hole;ndMin;ndMax;desc
// p6 Export: areas + everything they use (catalogue rows, profiles). remap: old area name prefix → new prefix (AAAA → BBBB)
RuleBook ExportAreas(const RuleBook &b, const std::vector<std::string> &areas, const std::string &newShip,
                     const std::map<std::string, std::string> &areaRename);
// p6 Import into another ship: mode 0 = skip existing area, 1 = replace, 2 = rename "<name>_IMP"
int ImportBook(RuleBook &dst, const RuleBook &src, int mode, Msgs &m);

// ---- reports (HWOSrlReport.cpp) ----
std::string ExcelXml(const RuleBook &b, const std::vector<std::string> &areas);   // SpreadsheetML 2003 (opens in Excel)
std::string PracticeHtml(const RuleBook &b, const std::vector<std::string> &areas);
std::string MsgsText(const Msgs &m);

} // namespace HWOSRL
#endif
