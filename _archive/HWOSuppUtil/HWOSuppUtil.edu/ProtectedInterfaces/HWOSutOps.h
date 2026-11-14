// =====================================================================
// HWOSutOps.h  (HWO OUT-225  Pipe / Tray Support Utility  v01)
// ---------------------------------------------------------------------
// Pure C++11, no CAA. "Support Utility 기능_R1.pdf" on supports made by OUT-224 (HWOSMD::Support):
//   Support level  p2 Move / Copy (Multiple Copy: number, distance) · p3 Flip (Edge / Center) · p4 Pvol · p5 Color · Delete
//   Profile level  p6 Modify Profile (one / all) · p7-8 길이조정 · p9-11 추가 / 복사 · p12 Miter / EndCut · p13-14 Pad · p15 Snip
//                  p16-21 Fitting LUG / HOLE (add, modify, delete) · p22 연장 · p26 Split / Merge
//   Ancillary      p27 Ancillary Manager: Design Rule 연결 / User Selection / Insert / 1개 삭제 / STRU 단위 삭제 / zigzag,
//                      일괄 Update Relate For PSM / One by One Update Relate   ← the pipe-follow of OUT-224
//   Utilities      p28 Relate Pipe 불러오기 · Pvol 삭제 · p29 Support No. 정렬 · p30-31 생산정보 등록 · p32 BOM 전송 (CSV for SAP I/F)
//                  p33 설계변경 · p34 Stiffener Modeling (H-BEAM) · p35-41 No-Paint FITT
// Geometry edits are stored as Support::edits (OUT-224 ApplyEdits) so that they survive when the pipe moves.
// Not in v01: Image Upload, Insert Fixing (TagWeld), Annotation Model / Preview (p42-46) — drawing side, see README.
// =====================================================================
#ifndef HWOSutOps_H
#define HWOSutOps_H
#include "HWOSmdModel.h"
#include <map>
#include <string>
#include <vector>

namespace HWOSUT {
using namespace HWOSMD;

struct Ctx { const HWOSRL::RuleBook *book = nullptr; const std::vector<Run> *runs = nullptr; Settings st; std::vector<std::string> names; };
struct Out { bool ok = false; std::vector<Support> sups; std::vector<std::string> msgs; std::vector<std::string> removed; };

// re-design with a changed request, keeping name, production info, edits ...
Out Redesign(const Ctx &c, const Support &s, const Request &rq);
// ---- Support level ----
Out Move(const Ctx &c, const Support &s, double dist);                       // along Pvol direction (0: pipe, 1: normal to pipe)
Out Copy(const Ctx &c, const Support &s, int count, double dist);            // Multiple Copy → new supports (new numbers)
Out Flip(const Ctx &c, const Support &s, bool edge);                         // Center: leg side swapped (re-design) · Edge: mirror about the leg axis
Out SetPvol(const Support &s, int pvol);
Out SetColor(const Support &s, const std::string &color);
// ---- Profile level (edits) ----
Out AddEdit(const Support &s, const std::string &edit);                      // generic: appends to Support::edits and replays
Out ProfileSize(const Support &s, const std::string &memberOrAll, const std::string &section);
Out ExtendProfile(const Support &s, const std::string &member, double dStart, double dEnd);
Out ExtendToPoint(const Support &s, const std::string &member, const V3 &p);   // 지정하는 P-Point까지 (nearest end moves)
Out AddHole(const Support &s, const std::string &member, double sPos, double dia);
Out DeleteHole(const Support &s, const std::string &member, double sPos);
Out AddLug(const Support &s, const std::string &member, double sPos, const std::string &type);   // LUG A-1 ~ B-2
Out SplitProfile(const Support &s, const std::string &member, double sPos);
Out MergeProfiles(const Support &s, const std::string &a, const std::string &b);
Out MirrorCopyProfile(const Support &s, const std::string &member, const std::string &newName);   // about the support centre (회전 Copy)
Out Stiffeners(const Support &s, double thickness);                          // H-BEAM: plates at every leg / span joint
Out NoPaint(const Support &s, const std::string &member, double sPos, double len, double dia);   // negative cylinder symbol (ANG, H, TUBE, CHAN)
Out DeleteNoPaint(const Support &s, const std::string &member);
// ---- Ancillary Manager (p27) ----
Out AncByRule(const Ctx &c, const Support &s);                               // Design Rule 연결 (user selections cleared)
Out AncUser(const Ctx &c, const Support &s, const std::string &runId, const std::string &code);
Out AncInsert(const Ctx &c, const Support &s, const std::string &runId);     // pipe added to the support
Out AncDeleteOne(const Ctx &c, const Support &s, const std::string &runId);
Out AncDeleteAll(const Support &s);
Out AncZigzag(const Ctx &c, const Support &s);
Out UpdateRelate(const Ctx &c, const std::vector<Support> &sups, const std::vector<std::string> &only);   // 일괄 / One by One
// ---- Utilities ----
std::vector<std::string> RelatePipes(const Support &s);
std::vector<std::pair<std::string, std::string>> SortNumbers(std::vector<Support> &sups, const std::string &zone, const std::string &code, int start, bool xAscending);
Out ProductionInfo(const Support &s, const std::map<std::string, std::string> &info);   // ZONE, PAINT, STAGE, DWG_FAB, DWG_INST, UNIT, PE_BLOCK, POST(PT/PS/GP)
Out DesignChange(const Support &s, const std::string &phenomenon, const std::string &cause, const std::string &doc);
std::string BomCsv(const std::vector<Support> &sups, const std::string &dept, const std::string &rev, const std::string &mode);   // Create / OverWrite / Replace / Cancel
std::string Report(const std::vector<Support> &sups);

} // namespace HWOSUT
#endif
