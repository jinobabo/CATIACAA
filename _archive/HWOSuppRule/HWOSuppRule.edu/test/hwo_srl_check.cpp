// hwo_srl_check.cpp (OUT-223 v01) — offline runner and self test for HWOSrlCore (no CATIA).
//   hwo_srl_check --selftest [book.hsr]
//   hwo_srl_check validate <book.hsr>
//   hwo_srl_check resolve  <book.hsr> <area> <spec> <system> <nd> <height> <mainType>
//   hwo_srl_check export   <book.hsr> <out.hsr> <newShip> [AREA1,AREA2] [OLD=NEW]
//   hwo_srl_check import   <target.hsr> <source.hsr> <mode 0|1|2> <out.hsr>
//   hwo_srl_check xls      <book.hsr> <out.xml>
//   hwo_srl_check practice <book.hsr> <out.html>
#include "HWOSrlModel.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
using namespace HWOSRL;

static int fails = 0, oks = 0;
#define CHECK(c, what) do { if (c) { ++oks; printf("  OK   %s\n", what); } else { ++fails; printf("  FAIL %s\n", what); } } while (0)

static std::vector<std::string> SplitC(const std::string &s) { std::vector<std::string> v; std::string c; for (char x : s) { if (x == ',') { v.push_back(c); c.clear(); } else c += x; } if (!c.empty()) v.push_back(c); return v; }
static void Save(const std::string &p, const std::string &t) { std::ofstream f(p.c_str(), std::ios::binary); f << t; }

static int SelfTest(const char *bookPath)
{
  printf("HWOSrlCore self test\n");
  // 1. profile name parsing
  ProfileSpec p = ParseProfileName("/SEA60X6.SS400");
  CHECK(p.shape == "L" && p.h == 60 && p.b == 60 && p.t == 6, "profile /SEA60X6.SS400 -> L 60x60x6");
  p = ParseProfileName("/SCH42X42X2.7.SS400");
  CHECK(p.shape == "C" && p.h == 42 && p.t > 2.69 && p.t < 2.71, "profile /SCH42X42X2.7 -> C 42x42x2.7");
  // 2. build a book with the editing API (same steps as the Design Rules screens)
  RuleBook b; b.project = "ZTB"; b.ship = "AAAA";
  Ancillary u; u.code = "UBLTA1-MG"; u.group = "UBLT"; u.type = "A1"; u.material = "MG"; u.rod = 10; u.hole = 12; u.ndMin = 15; u.ndMax = 200; b.catalogue.push_back(u);
  Ancillary s = u; s.code = "STRPA3-MHG"; s.group = "STRP"; s.ndMin = 250; s.ndMax = 650; s.rod = 16; s.hole = 18; b.catalogue.push_back(s);
  b.profiles.push_back(ParseProfileName("/SEA60X6.SS400")); b.profiles.push_back(ParseProfileName("/SEA75X6.SS400"));
  Msgs m; Area a; a.name = "MACH-TEST"; a.desc = "MACHINERY TEST"; a.kind = "MACH"; a.minBore = 15; a.maxBore = 300;
  CHECK(CreateArea(b, a, m), "Create area MACH-TEST");
  Area bad = a; bad.minBore = 400;
  CHECK(!CreateArea(b, bad, m), "Create refused: duplicate name / Min > Max");
  CHECK(AddAncillaries(b, "MACH-TEST", { "UBLTA1-MG", "STRPA3-MHG", "NOPE" }, m) == 2, "▶ adds 2 catalogue ancillaries, refuses unknown");
  std::map<int, std::string> nd; nd[50] = "UBLTA1-MG"; nd[80] = "UBLTA1-MG"; nd[250] = "STRPA3-MHG";
  CHECK(ApplyCommon(b, "MACH-TEST", { "*" }, nd, m), "Apply Common types (all specs)");
  std::map<int, std::string> nd2 = nd; nd2[65] = "XXX";
  CHECK(!ApplyCommon(b, "MACH-TEST", { "*" }, nd2, m), "Apply refused when a type is not in the selection");
  SpecRule sr; sr.spec = "S11"; sr.systems = { "SW" }; sr.ndType[50] = "STRPA3-MHG";
  CHECK(ApplySpecific(b, "MACH-TEST", sr, m), "Apply Specific rule S11 / SW");
  TypeSize ts; ts.mainType = "A";
  HeightBucket b1; b1.maxH = 600; b1.rows[50] = { "PSM-A01", "/SEA60X6.SS400", "/SEA60X6.SS400", "PAD60" }; b1.rows[80] = { "PSM-A01", "/SEA60X6.SS400", "/SEA60X6.SS400", "" };
  HeightBucket b2 = b1; b2.maxH = 1000; b2.rows[80] = { "PSM-A02", "/SEA75X6.SS400", "/SEA75X6.SS400", "" }; b2.rows[250] = { "PSM-A02", "/SEA75X6.SS400", "/SEA75X6.SS400", "" };
  ts.buckets = { b1, b2 };
  CHECK(ApplyTypeSize(b, "MACH-TEST", ts, m), "Apply Support Type & Size A (600 / 1000)");
  TypeSize ts2 = ts; std::swap(ts2.buckets[0], ts2.buckets[1]);
  CHECK(!ApplyTypeSize(b, "MACH-TEST", ts2, m), "Type & Size refused: Max Height not ascending");
  // 3. resolve (OUT-224 lookup)
  Query q; q.area = "MACH-TEST"; q.spec = "C21"; q.system = "FW"; q.nd = 80; q.height = 700; q.mainType = "A";
  Decision d = Resolve(b, q);
  CHECK(d.ok && d.anc.code == "UBLTA1-MG" && d.subtype == "PSM-A02" && d.span == "/SEA75X6.SS400" && d.source == "COMMON", "Resolve 80A H700 -> UBLTA1-MG / PSM-A02 / SEA75X6 (Common)");
  q.spec = "S11"; q.system = "SW"; q.nd = 50; q.height = 500; d = Resolve(b, q);
  CHECK(d.ok && d.anc.code == "STRPA3-MHG" && d.source == "SPECIFIC:S11", "Resolve S11/SW 50A -> Specific STRPA3-MHG");
  q.system = "FW"; d = Resolve(b, q);
  CHECK(d.ok && d.anc.code == "UBLTA1-MG" && d.source == "COMMON", "Resolve S11/FW 50A -> Common (system not in Specific)");
  q.height = 1500; d = Resolve(b, q);
  CHECK(!d.ok && !d.why.empty(), "Rule miss: height above last Max Height -> warning, no modeling");
  q.height = 500; q.nd = 400; d = Resolve(b, q);
  CHECK(!d.ok, "Rule miss: N/D outside area bore range");
  q.nd = 65; d = Resolve(b, q);
  CHECK(!d.ok, "Rule miss: no ancillary type for N/D 65");
  // 4. validation reports missing rows
  Msgs vm; int ne = Validate(b, vm);
  CHECK(ne == 0 && vm.size() > 0, "Validate: no error, warnings for N/D rows not covered");
  // 5. text round trip
  std::string t1 = WriteBookText(b); RuleBook b2r; std::string err;
  CHECK(ReadBookText(t1, b2r, err) && WriteBookText(b2r) == t1, "hsr write -> read -> write identical");
  // 6. export / import between ships (p6)
  RuleBook ex = ExportAreas(b, { "MACH-TEST" }, "BBBB", { { "MACH-", "M2-" } });
  CHECK(ex.ship == "BBBB" && ex.areas.size() == 1 && ex.areas[0].name == "M2-TEST" && ex.catalogue.size() == 2, "Export AAAA->BBBB with area rename and linked catalogue rows");
  RuleBook dst; dst.project = "ZTC"; Msgs im;
  CHECK(ImportBook(dst, ex, 0, im) == 1 && dst.areas[0].project == "ZTC", "Import into empty ship");
  CHECK(ImportBook(dst, ex, 0, im) == 0, "Import again, mode skip -> 0");
  CHECK(ImportBook(dst, ex, 2, im) == 1 && FindArea(dst, "M2-TEST_IMP"), "Import again, mode rename -> M2-TEST_IMP");
  // 7. reports
  std::string x = ExcelXml(b, {}); std::string h = PracticeHtml(b, {});
  CHECK(x.find("Support Type &amp; Size") != std::string::npos && x.find("PSM-A02") != std::string::npos, "Excel XML has Type & Size sheet and rows");
  CHECK(h.find("MACH-TEST") != std::string::npos, "Practice HTML generated");
  // 8. tray rule (assumption)
  Area *ar = FindArea(b, "MACH-TEST"); Ancillary tc = u; tc.code = "TRCL-A"; tc.group = "TRCL"; b.catalogue.push_back(tc); ar->ancSel.push_back("TRCL-A"); ar->trayAnc[600] = "TRCL-A";
  TypeSize tts; tts.mainType = "A"; HeightBucket tb; tb.maxH = 1000; tb.rows[600] = { "PSM-A01", "/SEA75X6.SS400", "/SEA75X6.SS400", "" }; tts.buckets = { tb };
  CHECK(ApplyTypeSize(b, "MACH-TEST", tts, m, true), "Apply tray Type & Size");
  Query tq; tq.area = "MACH-TEST"; tq.kind = RUN_TRAY; tq.width = 450; tq.height = 800; tq.mainType = "A";
  d = Resolve(b, tq);
  CHECK(d.ok && d.anc.code == "TRCL-A" && d.rowKey == 600, "Resolve tray W450 -> TRCL-A, row 600");
  // 9. sample book
  if (bookPath) {
    RuleBook sb; CHECK(ReadBook(bookPath, sb, err), "read sample book");
    Msgs sm; int e = Validate(sb, sm);
    printf("  sample: %d areas, %d catalogue rows, validate errors %d, warnings %d\n", (int)sb.areas.size(), (int)sb.catalogue.size(), e, (int)sm.size() - e);
    CHECK(e == 0, "sample book validates without error");
    Query sq; sq.area = "MACH-GEN-STD-R0"; sq.spec = "C21"; sq.system = "SW"; sq.nd = 150; sq.height = 750; sq.mainType = "A";
    d = Resolve(sb, sq);
    CHECK(d.ok && d.anc.code == "UBLTA1-MG" && d.bucketMaxH == 800, "sample: 150A C21/SW H750 type A -> UBLTA1-MG, bucket 800");
    sq.nd = 90; d = Resolve(sb, sq);
    CHECK(!d.ok, "sample: 90A row Unset (as on the p15 screen) -> rule miss");
  }
  printf("%d OK, %d FAIL\n", oks, fails);
  return fails ? 1 : 0;
}

int main(int argc, char **argv)
{
  if (argc >= 2 && !strcmp(argv[1], "--selftest")) return SelfTest(argc >= 3 ? argv[2] : nullptr);
  if (argc < 3) { fprintf(stderr, "see the header of hwo_srl_check.cpp for usage\n"); return 2; }
  std::string cmd = argv[1]; RuleBook b; std::string err;
  if (!ReadBook(argv[2], b, err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
  if (cmd == "validate") { Msgs m; int e = Validate(b, m); printf("%s%d error(s)\n", MsgsText(m).c_str(), e); return e ? 1 : 0; }
  if (cmd == "resolve" && argc >= 9) {
    Query q; q.area = argv[3]; q.spec = argv[4]; q.system = argv[5]; q.nd = atoi(argv[6]); q.height = atof(argv[7]); q.mainType = argv[8];
    Decision d = Resolve(b, q);
    printf("%s source=%s anc=%s group=%s rod=%g hole=%g subtype=%s span=%s leg=%s pad=%s slidingPad=%s bucket<=%g\n", d.ok ? "OK" : "RULE MISS", d.source.c_str(), d.anc.code.c_str(), d.anc.group.c_str(), d.anc.rod, d.anc.hole,
           d.subtype.c_str(), d.span.c_str(), d.leg.c_str(), d.pad.c_str(), d.slidingPad.c_str(), d.bucketMaxH);
    for (auto &w : d.why) printf("  - %s\n", w.c_str());
    return d.ok ? 0 : 1;
  }
  if (cmd == "export" && argc >= 5) {
    std::vector<std::string> areas = argc >= 6 ? SplitC(argv[5]) : std::vector<std::string>();
    std::map<std::string, std::string> ren;
    if (argc >= 7) { std::string r = argv[6]; size_t e = r.find('='); if (e != std::string::npos) ren[r.substr(0, e)] = r.substr(e + 1); }
    RuleBook o = ExportAreas(b, areas, argv[4], ren);
    if (!WriteBook(argv[3], o, err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
    printf("exported %d area(s), %d catalogue rows to %s\n", (int)o.areas.size(), (int)o.catalogue.size(), argv[3]); return 0;
  }
  if (cmd == "import" && argc >= 6) {
    RuleBook src; if (!ReadBook(argv[3], src, err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
    Msgs m; int n = ImportBook(b, src, atoi(argv[4]), m); printf("%s%d area(s) imported\n", MsgsText(m).c_str(), n);
    return WriteBook(argv[5], b, err) ? 0 : 1;
  }
  if (cmd == "xls" && argc >= 4) { Save(argv[3], ExcelXml(b, {})); printf("written %s\n", argv[3]); return 0; }
  if (cmd == "practice" && argc >= 4) { Save(argv[3], PracticeHtml(b, {})); printf("written %s\n", argv[3]); return 0; }
  fprintf(stderr, "unknown command\n"); return 2;
}
