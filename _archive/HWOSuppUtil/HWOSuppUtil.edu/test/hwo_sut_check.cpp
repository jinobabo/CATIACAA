// hwo_sut_check.cpp (OUT-225 v01) — self test of HWOSutCore on supports made by HWOSmdCore (OUT-224) with the OUT-223 sample rule book.
//   hwo_sut_check --selftest <rule.hsr> <runs.hrun> <outdir>
#include "HWOSutOps.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
using namespace HWOSUT;

static int fails = 0, oks = 0;
#define CHECK(c, what) do { if (c) { ++oks; printf("  OK   %s\n", what); } else { ++fails; printf("  FAIL %s\n", what); } } while (0)
static std::string Load(const char *p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void Show(const Out &o) { for (auto &m : o.msgs) printf("     %s\n", m.c_str()); }
static const Member *M(const Support &s, const char *k) { for (auto &m : s.members) if (m.name == s.name + "_" + k) return &m; return nullptr; }
static int Holes(const Support &s) { int n = 0; for (auto &m : s.members) for (auto &h : m.holes) if (h.dia > 0) ++n; return n; }

int main(int argc, char **argv)
{
  if (argc < 5 || strcmp(argv[1], "--selftest")) { fprintf(stderr, "hwo_sut_check --selftest <rule.hsr> <runs.hrun> <outdir>\n"); return 2; }
  HWOSRL::RuleBook book; std::string err; std::vector<Run> runs;
  if (!HWOSRL::ReadBook(argv[2], book, err) || !RunsFromText(Load(argv[3]), runs, err)) { printf("%s\n", err.c_str()); return 1; }
  std::string od = argv[4];
  printf("HWOSutCore self test\n");
  Ctx c; c.book = &book; c.runs = &runs; c.st.zone = "122UM"; c.st.code = "PM"; c.st.area = "MACH-GEN-STD-R0";
  Request rq; rq.runIds = { "P-FW-101", "P-LO-103" }; rq.pick = V3(12000, 2000, 900); rq.mainType = "A"; rq.footLevel = 0; rq.creationByVolume = true;
  Result r = Design(book, runs, rq, c.st, {});
  CHECK(r.ok, "base support A (OUT-224 Design)");
  Support s = r.sup; c.names = { s.name };
  // ---- Support level ----
  Out o = Move(c, s, 500); Show(o);
  CHECK(o.ok && std::fabs(o.sups[0].frame.o.x - s.frame.o.x - 500) < 0.01 && o.sups[0].name == s.name, "Move 500 along the pipe (Pvol = pipe) → re-designed at X+500, same name");
  o = SetPvol(s, 1); Support sp = o.sups[0]; o = Move(c, sp, 100); Show(o);
  CHECK(o.ok && std::fabs(Dot(o.sups[0].members[0].a - s.members[0].a, s.frame.w) - 100) < 0.01, "Pvol = normal to pipe, Move 100 → rigid lateral move");
  o = Copy(c, s, 3, 1000); Show(o);
  CHECK(o.ok && o.sups.size() == 3 && o.sups[2].name == "122UM-PM-004" && std::fabs(o.sups[2].frame.o.x - s.frame.o.x - 3000) < 0.01, "Multiple Copy 3 × 1000 → 002..004 at +1000/+2000/+3000");
  Request kq = rq; kq.creationByVolume = false; kq.runIds = { "P-FW-101", "P-SW-102" }; kq.mainType = "K";
  Result kr = Design(book, runs, kq, c.st, c.names); Support k = kr.sup;
  o = Flip(c, k, false); Show(o);
  CHECK(o.ok && AbsToFrame(o.sups[0].frame, M(o.sups[0], "LEG1")->a).x > AbsToFrame(k.frame, M(k, "LEG1")->a).x + 100, "Flip Center on K → leg moved to the other side");
  o = Flip(c, s, false); CHECK(!o.ok, "Flip Center on a portal (symmetric) refused");
  o = Flip(c, k, true); Show(o); CHECK(o.ok && o.sups[0].anc.empty(), "Flip Edge → mirrored about the leg, ancillaries detached");
  // ---- Profile level ----
  o = ProfileSize(s, "SPAN", "/SEA90X10.SS400"); CHECK(o.ok && M(o.sups[0], "SPAN")->section == "/SEA90X10.SS400", "Modify Profile: span size (manual, recorded)");
  Support e = o.sups[0];
  o = ExtendProfile(e, "LEG1", 0, -50); CHECK(o.ok && std::fabs(Len(M(o.sups[0], "LEG1")->b - M(o.sups[0], "LEG1")->a) - (Len(M(e, "LEG1")->b - M(e, "LEG1")->a) - 50)) < 0.01, "Profile 길이조정: LEG1 end −50");
  e = o.sups[0];
  o = AddHole(e, "SPAN", 150, 18); CHECK(o.ok && Holes(o.sups[0]) == Holes(e) + 1, "Fitting HOLE added (S150 Ø18)");
  e = o.sups[0];
  o = DeleteHole(e, "SPAN", 150); CHECK(o.ok && Holes(o.sups[0]) == Holes(e) - 1, "Fitting HOLE deleted");
  o = SplitProfile(e, "SPAN", 400); CHECK(o.ok && M(o.sups[0], "SPANB") != nullptr, "Profile Split at 400 → SPAN + SPANB");
  Support sp2 = o.sups[0];
  o = MergeProfiles(sp2, "SPAN", "SPANB"); CHECK(o.ok && M(o.sups[0], "SPANB") == nullptr && std::fabs(Len(M(o.sups[0], "SPAN")->b - M(o.sups[0], "SPAN")->a) - Len(M(e, "SPAN")->b - M(e, "SPAN")->a)) < 0.01, "Profile Merge back → one span, same length");
  o = MirrorCopyProfile(e, "LEG1", "LEG1M"); CHECK(o.ok && M(o.sups[0], "LEG1M") != nullptr, "Mirror (회전) Copy of LEG1");
  o = Stiffeners(e, 0); CHECK(!o.ok, "Stiffener: refused on an angle span (H-BEAM only)");
  { Out h = ProfileSize(e, "SPAN", "/H150X75X5X7.SS400"); Out st2 = Stiffeners(h.sups[0], 0); CHECK(st2.ok && st2.sups[0].pads.size() == h.sups[0].pads.size() + 2, "Stiffener on an H-BEAM span: 2 plates at the leg joints (t = 6 auto)"); }
  o = NoPaint(e, "LEG1", 0, 200, 120); CHECK(o.ok, "No-Paint FITT symbol on the angle leg");
  Support np = o.sups[0];
  o = DeleteNoPaint(np, "LEG1"); CHECK(o.ok && o.sups[0].edits.size() == np.edits.size() - 1, "No-Paint FITT deleted");
  // ---- edits survive the pipe move (Follow of OUT-224) ----
  std::vector<Run> moved = runs; for (auto &x : moved) if (x.kind == HWOSRL::RUN_PIPE) for (auto &p : x.pts) p.y += 200;
  Result f = Follow(book, e, moved, c.st);
  for (auto &m : f.msgs) printf("     %s\n", m.c_str());
  CHECK(f.ok && M(f.sup, "SPAN")->section == "/SEA90X10.SS400" && std::fabs(Len(M(f.sup, "LEG1")->b - M(f.sup, "LEG1")->a) - Len(M(e, "LEG1")->b - M(e, "LEG1")->a)) < 0.01,
        "pipes moved 200 → Follow keeps the manual size and the shortened leg (edits replayed)");
  // ---- Ancillary Manager ----
  o = AncUser(c, s, "P-SW-102", "UBLTA1-MHG"); Show(o);
  bool user = false; for (auto &a : o.sups[0].anc) if (a.runId == "P-SW-102" && a.code == "UBLTA1-MHG" && a.user) user = true;
  CHECK(o.ok && user, "User Selection: SW → UBLTA1-MHG (Rule과 무관하게 연결)");
  Support u = o.sups[0];
  o = AncByRule(c, u); bool back = true; for (auto &a : o.sups[0].anc) if (a.user) back = false; CHECK(o.ok && back, "Design Rule 연결 → back to rule ancillaries");
  o = AncDeleteOne(c, s, "P-LO-103"); CHECK(o.ok && o.sups[0].anc.size() == 2, "Ancillary 1개 삭제 (LO)");
  Support d1 = o.sups[0];
  o = AncInsert(c, d1, "P-LO-103"); CHECK(o.ok && o.sups[0].anc.size() == 3, "Insert Ancillary (LO back)");
  o = AncDeleteAll(s); CHECK(o.ok && o.sups[0].anc.empty() && Holes(o.sups[0]) == 0, "STRU 단위 Ancillary 모두 삭제 (holes removed too)");
  o = AncByRule(c, o.sups[0]); CHECK(o.ok && o.sups[0].anc.size() == 3, "Design Rule 연결 after delete-all → 3 again");
  o = AncZigzag(c, s); int fl = 0; for (auto &a : o.sups[0].anc) fl += a.flip; CHECK(o.ok && fl == 1, "zigzag → every second ancillary flipped");
  // ---- Update Relate (batch / one by one) ----
  std::vector<Support> all = { s, k };
  Ctx cm = c; cm.runs = &moved;
  o = UpdateRelate(cm, all, {}); Show(o); CHECK(o.ok && o.sups.size() == 2, "일괄 Update Relate For PSM: both supports followed the moved pipes");
  o = UpdateRelate(cm, all, { k.name }); CHECK(o.ok && o.sups.size() == 1 && o.sups[0].name == k.name, "One by One Update Relate (selected support only)");
  // ---- Utilities ----
  CHECK(RelatePipes(s).size() == 3, "Relate Pipe 불러오기: 3 pipes");
  std::vector<Support> cp = Copy(c, s, 2, 1000).sups; std::vector<Support> group = { s }; group.insert(group.end(), cp.begin(), cp.end());
  auto ren = SortNumbers(group, "122UM", "PM", 1, false);
  CHECK(ren.size() == 3 && group[0].name == "122UM-PM-003" && M(group[0], "SPAN") != nullptr, "Support No. 정렬 (X descending): first support becomes 003, members renamed");
  o = ProductionInfo(s, { { "ZONE", "122UM" }, { "PAINT", "P31" }, { "STAGE", "UNIT" }, { "PE_BLOCK", "E21P" }, { "POST", "GP" } }); CHECK(o.ok && o.sups[0].prod.size() == 5, "생산정보 등록 (5 items)");
  o = DesignChange(o.sups[0], "CA01", "DA01", "DOC-123"); CHECK(o.ok && o.sups[0].prod["CHG_DOC"] == "DOC-123", "설계변경 code");
  std::string bom = BomCsv({ o.sups[0], k }, "P31", "R0", "Create");
  int lines = 0; for (char ch : bom) lines += ch == '\n';
  CHECK(lines >= 8 && bom.find(";PA;") != std::string::npos && bom.find(";AN;") != std::string::npos, "BOM CSV (PA profiles / AN ancillaries)");
  std::ofstream(od + "/HWO_SUPP_BOM.csv") << bom;
  std::ofstream(od + "/HWO_SUPP_util_report.txt") << Report({ e, f.sup, k });
  printf("%d OK, %d FAIL\n", oks, fails);
  return fails ? 1 : 0;
}
