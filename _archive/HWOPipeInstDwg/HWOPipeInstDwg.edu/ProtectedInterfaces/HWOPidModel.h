// =====================================================================
// HWOPidModel.h  (HWO Pipe Installation Drawing v01) — CAA-free core (C++11)
// ---------------------------------------------------------------------
// Requirement sources (HWO, Source/의장/SIL/Req from HWO/의장):
//   R1 "배관 설치도 View 생성 및 라벨, 심볼 자동화"  : View / Label / Symbol / Position Ruler + Label dialog options
//   R2 "3D 모델 기반 설치도 생성 자동화"            : Area volume + section plane & look direction → view of items inside the area;
//                                                    Line No. + installation dimensions, horizontal AND vertical
//   R3 "3D 설치도면 Auto. Dimension_R1"             : installation dimensions automatically on Plan / Section / Elevation views
// Flow:  CATIA (HWOPidExtractor) → Model  ─┐
//        .hmod file (model dump)          ─┴→ Rule (.hidr) → Plan (views, labels, symbols, dims, ruler) → HWOPidWriter (CATIA) / SVG preview
// Units: mm, absolute ship coordinates (X = aft→fore, Y = port, Z = up) unless stated.
// =====================================================================
#ifndef HWOPidModel_H
#define HWOPidModel_H
#include <string>
#include <vector>
#include <map>

namespace HWOPID {

struct V3 { double x = 0, y = 0, z = 0; V3() {} V3(double a, double b, double c) : x(a), y(b), z(c) {} };
struct V2 { double u = 0, v = 0; V2() {} V2(double a, double b) : u(a), v(b) {} };

// ---------------- 3D model (from CATIA or .hmod) ----------------
enum ItemKind { K_PIPE = 0, K_PART, K_SUPPORT, K_EQUIPMENT };
struct Item {
  ItemKind kind = K_PIPE;
  std::string id;                          // occurrence path / external id
  std::string subType;                     // part sub type: VALVE, FLANGE, GASKET, ELBOW, TEE, REDUCER, SUPPORT ...
  std::map<std::string, std::string> attr; // logical attributes (already mapped to rule keys: LINE, SYSTEM, SYSNO, SERIAL, SPEC, SIZE, POSNO, MODULE, INSUL, TAG, GASKET ...)
  std::vector<V3> pts;                     // PIPE: centreline nodes (incl. bend corner points); PART/SUPPORT/EQUIPMENT: [0] = origin, then port points
  double od = 0;                           // outside diameter (mm), 0 = unknown
};
struct Model {
  std::string name;
  std::vector<Item> items;
};

// SRS reference planes (from CATIA SRS or .hmod): FR (CROSS, x), LONG (y), DECK (z)
struct RefPlane { char axis = 'X'; std::string name; double pos = 0; };
struct Grid { std::vector<RefPlane> planes; };

// ---------------- rule (.hidr) ----------------
struct ViewDef {
  std::string name;                // "PLAN 31050A/B", "SECTION A-A"
  char type = 'P';                 // P = plan (look down -Z), S = section (look along +X or -X), E = elevation (look along +Y or -Y)
  V3 look = V3(0, 0, -1);          // look direction (toward the model)
  V3 up = V3(0, 1, 0);             // sheet "up"
  V3 boxMin, boxMax;               // area volume (absolute)
  double scale = 1.0 / 50.0;       // drawing scale
  V2 sheetPos = V2(200, 200);      // view anchor on the sheet (mm)
};
struct LabelOpt {                  // = HWO "Label/Symbol for Install drawing" dialog
  double textHeight = 2.5;         // TEXT 크기
  double offX = 0, offY = 0;       // TEXT 위치 offset
  bool italic = false;
  bool boxRect = true, underLine = false, leaderLine = true;   // LABEL BOX 형태
  char direction = 'F';            // H = horizontal, V = vertical, F = flow (along the pipe)
  bool spoolLabel = true;          // SPOOL LABEL
  std::vector<std::string> spoolFields;   // ordered: SYSTEM, SYSNO, SERIAL, INSUL, SPEC, SIZE, POSNO, MODULE
  std::string fieldSep = "-";
  char deckHeight = 'N';           // T = top/btm, C = center, N = none  (Deck Height: "H:" text from deck)
  double deckHgt = 0;              // deck level used when no SRS deck is found
  bool supportLabel = false;
  bool valveNo = false; std::string valvePostfix = "V";
  bool gasketType = false;
  bool sectionMark = true;         // PIPE UP/DOWN symbol
  bool insulationMark = false;
  bool slopMark = false; double slopChkDeg = 3.0, slopDispDeg = 3.0, slopMinDN = 0, slopMaxDN = 1000, slopGap = 5.0;
  bool selWindow = true;           // Selection: by window boundary (all in the area) / by digitize (ids listed in Select=)
  std::vector<std::string> select; // ids for "by digitize"
};
struct DimOpt {
  bool enable = true;
  bool horizontal = true, vertical = true;   // R2: both directions
  double offset = 8.0;             // dimension line offset from the item, sheet mm
  double minGap = 50.0;            // merge points closer than this (model mm)
  bool ruler = true;               // Position Ruler (FR ticks)
  double rulerGap = 10.0;          // ruler distance below the view frame, sheet mm
  std::string rulerAxisName = "FR";
};
struct GridCfg {                   // where the reference planes come from
  bool fromSrs = true;             // CATIA: read FR/LONG/DECK positions from the Space Reference System (else only Plane= lines)
  std::string srsPrefix[3] = { "CROSS.", "LONG.", "DECK." };  // SRS plane names per axis X/Y/Z  [E] check naming in the HWO SRS
  std::string showPrefix[3] = { "FR", "LONG", "DECK" };       // names shown on the drawing (CROSS.31 -> FR31)
  int from[3] = { 0, -20, 0 }, to[3] = { 300, 20, 15 };       // index ranges to query
  std::vector<RefPlane> planes;    // Plane=X,FR26,20800 (always added; used offline and when SRS is absent)
};
struct Rule {
  std::string project;
  GridCfg grid;
  std::vector<ViewDef> views;
  LabelOpt label;
  DimOpt dim;
  std::map<std::string, std::string> attrMap;   // rule key -> CATIA attribute name (used by the extractor)
  bool viewCoordScaled = false;    // [E] are generative-view annotation coordinates in model mm (false) or sheet mm (true)?
};

// ---------------- plan (what the writer creates) ----------------
struct PText {                     // label / symbol text
  std::string view, kind;          // kind: LABEL, SUPPORT, VALVE, GASKET, UP, DOWN, INSUL, SLOPE, RULER
  std::string text, itemId;
  V2 pos;                          // view coordinates (model mm unless rule.viewCoordScaled)
  double angleDeg = 0;
  double height = 2.5;             // sheet mm
  int frame = 0;                   // 0 none, 1 rectangle, 2 circle, 3 right flag, 4 triangle
  bool underline = false, leader = false;
  V2 leaderTo;                     // leader target (view coordinates)
  double w = 0, h = 0;             // estimated box size (view coordinates) for overlap control
};
struct PLine { std::string view, kind; V2 a, b; };            // construction / ruler lines, symbol strokes
struct PCircle { std::string view, kind; V2 c; double r = 0; }; // section mark (pipe up/down) circle
struct PDim {                      // distance dimension between a reference line and a point
  std::string view; char dir = 'H';   // H: horizontal distance (measured along u), V: vertical (along v)
  V2 ref0, ref1;                   // reference line (plane trace) in the view
  V2 pt;                           // dimensioned point
  double value = 0;                // model mm
  std::string refName;             // "FR32", "DECK2", "LONG-3"
  std::string itemId;
  double lineOffset = 0;           // where the dimension line sits (view coordinates)
};
struct PView {
  ViewDef def;
  V3 o, U, V, N;                   // projection plane: origin, axes, normal (toward viewer)
  double umin = 0, umax = 0, vmin = 0, vmax = 0;   // area box projected
  std::vector<std::string> itemIds;
};
struct Plan {
  std::vector<PView> views;
  std::vector<PText> texts;
  std::vector<PLine> lines;
  std::vector<PCircle> circles;
  std::vector<PDim> dims;
  std::vector<std::string> notes;  // warnings / remarks
};

// ---------------- API ----------------
bool ReadRule(const std::string &path, Rule &r, std::string &err);
bool ParseRule(const std::string &text, Rule &r, std::string &err);
bool ReadModel(const std::string &path, Model &m, Grid &g, std::string &err);      // .hmod
bool WriteModel(const std::string &path, const Model &m, const Grid &g, std::string &err);
bool ParseModel(const std::string &text, Model &m, Grid &g, std::string &err);

void MakeAxes(const ViewDef &d, V3 &U, V3 &V, V3 &N);                     // U × V = N, N = -look
V2 Project(const PView &v, const V3 &p);                                   // view coordinates (model mm)
double Depth(const PView &v, const V3 &p);
bool InBox(const ViewDef &d, const V3 &p, double tol = 0);

Plan Build(const Model &m, const Grid &g, const Rule &r);
std::string LabelText(const Item &it, const LabelOpt &o);
std::string Summary(const Plan &p);
std::string Csv(const Plan &p);
std::string Svg(const Plan &p, const Model &m, const Rule &r, int viewIndex);

} // namespace HWOPID
#endif
