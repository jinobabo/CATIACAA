// =====================================================================
// HWOPipeNativePlan.h  (HWO Piping Native v01) — CAA-independent
// ---------------------------------------------------------------------
// Reader + checker of the Build script (.hnb) written by
//   HWO_AVEVA_REV_DATAL_to_CATIA_Native_Piping_Converter_v01_CATIA-UI.html
// Format: one record per line, fields separated by TAB, units mm / degree.
//   HWOPN 1 mm <created>
//   REF  id type spec bore od src file
//     OP REV  tag ox oy oz ax ay az ex ey ez angle n  r1 h1 ... rn hn      (closed profile in the plane span(a,e), revolved about (o,a))
//     OP EXT  tag dx dy dz h n  x1 y1 z1 ... xn yn zn                       (closed planar polygon extruded along d by h)
//     OP LOFT tag n  a1..an (xyz)  b1..bn (xyz)                             (two closed sections → loft + close surface)
//     OP ENV  tag minx miny minz maxx maxy maxz faces                       (FacetGroup envelope → box)
//     PORT name px py pz dx dy dz ux uy uz                                  (reference frame; d = outward port direction)
//   ENDREF
//   LINE id spec bore status file / ATTR k v / SPOOL name / SATTR k v
//     RUN branch bore od hcon tcon
//       PART id ref r00 r01 r02 r10 r11 r12 r20 r21 r22 tx ty tz spre     (world = R * local + t, R row-major)
//       PIPE id od n / PT x y z bendRadius (0 at both ends)
//       CONN inst.port inst.port   (pipe ports are End1 / End2)
//       XCONN HREF|TREF inst.port ref target
//     ENDRUN
//   ENDLINE
//   END
// =====================================================================
#ifndef HWOPipeNativePlan_H
#define HWOPipeNativePlan_H
#include <string>
#include <vector>
#include <utility>
#include <istream>

namespace HWOPN {

struct Op {
  std::string op, tag;                       // REV / EXT / LOFT / ENV
  double o[3] = {0, 0, 0}, a[3] = {0, 0, 1}, e[3] = {1, 0, 0}, ang = 360;
  std::vector<std::pair<double, double> > prof;   // REV: (radius, height)
  double d[3] = {0, 0, 1}, h = 0;
  std::vector<std::vector<double> > poly, la, lb; // EXT polygon / LOFT sections (xyz)
  double mn[3] = {0, 0, 0}, mx[3] = {0, 0, 0}; int faces = 0;
};
struct Port { std::string name; double p[3], d[3], u[3]; };
struct Ref { std::string id, type, spec, src, file; double bore = 0, od = 0; std::vector<Op> ops; std::vector<Port> ports; };
struct Part { std::string id, ref, spre; double R[9], t[3]; };
struct Pt { double p[3]; double r; };
struct Pipe { std::string id; double od = 0; std::vector<Pt> pts; };
struct Conn { std::string a, b; };
struct XConn { std::string kind, from, ref, target; };
struct Run { std::string branch, hcon, tcon; double bore = 0, od = 0; std::vector<Part> parts; std::vector<Pipe> pipes; std::vector<Conn> conns; std::vector<XConn> xconns; };
struct Spool { std::string name; std::vector<std::pair<std::string, std::string> > attrs; };
struct Line { std::string id, spec, status, file; double bore = 0; std::vector<std::pair<std::string, std::string> > attrs; std::vector<Spool> spools; std::vector<Run> runs; };
struct Plan { std::string created; std::vector<Ref> refs; std::vector<Line> lines; const Ref *FindRef(const std::string &id) const; };

bool ParsePlan(std::istream &in, Plan &oPlan, std::string &oErr);
bool ReadPlan(const std::string &iPath, Plan &oPlan, std::string &oErr);

// geometry helpers shared with the builder
void PartPortWorld(const Part &iPart, const Port &iPort, double oP[3], double oD[3], double oU[3]);
bool EndPoint(const Plan &P, const Run &R, const std::string &iInstPort, double oP[3], double oD[3], std::string &oErr);

struct CheckResult {
  int refs = 0, ops = 0, ports = 0, parts = 0, pipes = 0, nodes = 0, conns = 0, xconns = 0;
  int connBad = 0, nodeBad = 0, refMissing = 0, portMissing = 0, envOps = 0;
  double connMaxGap = 0;
  std::vector<std::string> msgs;
};
// independent consistency check: every CONN joins two ports that coincide (part ports placed with the part matrix,
// pipe ends = first / last node), opposite directions; bend nodes have room for their tangents.
CheckResult Check(const Plan &P, double iTolMM = 0.5);
std::string Summary(const Plan &P, const CheckResult &C);

} // namespace HWOPN
#endif
