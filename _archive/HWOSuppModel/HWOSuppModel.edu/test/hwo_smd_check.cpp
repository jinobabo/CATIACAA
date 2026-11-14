// hwo_smd_check.cpp (OUT-224 v01) — offline runner / self test for HWOSmdCore (+ HWOSrlCore of OUT-223). No CATIA.
//   hwo_smd_check --selftest <rule.hsr> <runs.hrun> <outdir>
//   hwo_smd_check create <rule.hsr> <runs.hrun> <area> <main> <deckZ> <pickX,pickY,pickZ> <run1,run2,...> [volume]
#include "HWOSmdModel.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
using namespace HWOSMD;

static int fails = 0, oks = 0;
#define CHECK(c, what) do { if (c) { ++oks; printf("  OK   %s\n", what); } else { ++fails; printf("  FAIL %s\n", what); } } while (0)
static std::string Load(const char *p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void Save(const std::string &p, const std::string &t) { std::ofstream f(p.c_str(), std::ios::binary); f << t; }
static Run *R(std::vector<Run> &v, const char *id) { for (auto &r : v) if (r.id == id) return &r; return nullptr; }
static void Move(Run &r, double dx, double dy, double dz) { for (auto &p : r.pts) { p.x += dx; p.y += dy; p.z += dz; } }
static double LegLen(const Support &s) { for (auto &m : s.members) if (m.role == ROLE_LEG) return Len(m.b - m.a); return 0; }
static double SpanLen(const Support &s) { return s.members.empty() ? 0 : Len(s.members[0].b - s.members[0].a); }

// ---- section view SVG of the frame plane (w right, z up): before = grey, after = blue
static void SvgFrame(std::ostringstream &o, const Support &s, const std::vector<Run> &runs, const char *col, double ox, double oz, double sc)
{
  auto W = [&](const V3 &p) { return Dot(p - s.frame.o, s.frame.w); };
  auto X = [&](double w) { return 60 + (w - ox) * sc; };
  auto Y = [&](double z) { return 560 - (z - oz) * sc; };
  for (auto &m : s.members) o << "<line x1='" << X(W(m.a)) << "' y1='" << Y(m.a.z) << "' x2='" << X(W(m.b)) << "' y2='" << Y(m.b.z) << "' stroke='" << col << "' stroke-width='" << (m.role == ROLE_SPAN ? 5 : 4) << "'/>\n";
  for (auto &rl : s.rel) for (auto &r : runs) if (r.id == rl.runId) {
    // centre of the run in this support plane
    for (size_t i = 0; i + 1 < r.pts.size(); ++i) {
      double d0 = Dot(r.pts[i] - s.frame.o, s.frame.n), d1 = Dot(r.pts[i + 1] - s.frame.o, s.frame.n);
      if ((d0 > 0 && d1 > 0) || (d0 < 0 && d1 < 0)) continue;
      double u = std::fabs(d0 - d1) < 1e-9 ? 0 : d0 / (d0 - d1); V3 c = r.pts[i] + (r.pts[i + 1] - r.pts[i]) * u;
      if (r.kind == HWOSRL::RUN_PIPE) o << "<circle cx='" << X(W(c)) << "' cy='" << Y(c.z) << "' r='" << r.od / 2 * sc << "' fill='none' stroke='" << col << "' stroke-width='1.5'/>\n";
      else o << "<rect x='" << X(W(c) - r.od / 2) << "' y='" << Y(c.z + r.h / 2) << "' width='" << r.od * sc << "' height='" << r.h * sc << "' fill='none' stroke='" << col << "'/>\n";
      o << "<text x='" << X(W(c)) << "' y='" << Y(c.z) - r.od / 2 * sc - 4 << "' font-size='10' text-anchor='middle' fill='" << col << "'>" << r.id << "</text>\n";
      break;
    }
  }
  for (auto &a : s.anc) o << "<circle cx='" << X(W(a.at)) << "' cy='" << Y(a.at.z) << "' r='3' fill='" << col << "'/>\n";
}
static void SvgPair(const std::string &path, const char *title, const Support &a, const std::vector<Run> &ra, const Support &b, const std::vector<Run> &rb)
{
  std::ostringstream o; double sc = 0.22, ox = -900, oz = a.req.footLevel - 100;
  if (a.req.ancDir == DIR_UP) oz = a.spanTop - 700;
  o << "<svg xmlns='http://www.w3.org/2000/svg' width='760' height='620' font-family='Arial'><rect width='760' height='620' fill='white'/>\n";
  o << "<text x='20' y='24' font-size='14'>" << title << "</text><text x='20' y='42' font-size='11' fill='#888'>grey = before, blue = after Follow (frame plane of " << a.name << ", w → right, Z ↑, 1px = " << 1 / sc << " mm)</text>\n";
  o << "<line x1='20' y1='" << 560 - (a.req.footLevel - oz) * sc << "' x2='740' y2='" << 560 - (a.req.footLevel - oz) * sc << "' stroke='#a0522d' stroke-width='2' stroke-dasharray='6 4'/>\n";
  // draw "after" in the frame of "before" so the move is visible
  Support bb = b; bb.frame = a.frame;
  SvgFrame(o, a, ra, "#9aa0a6", ox, oz, sc); SvgFrame(o, bb, rb, "#1a73e8", ox, oz, sc);
  o << "<text x='20' y='600' font-size='11'>before: span " << (int)std::round(SpanLen(a)) << ", leg " << (int)std::round(LegLen(a)) << "  |  after: span " << (int)std::round(SpanLen(b)) << ", leg "
    << (int)std::round(LegLen(b)) << "  |  status " << StatusName(b.status) << "</text></svg>\n";
  Save(path, o.str());
}

int main(int argc, char **argv)
{
  if (argc >= 5 && !strcmp(argv[1], "--selftest")) {
    HWOSRL::RuleBook book; std::string err; std::vector<Run> runs0;
    if (!HWOSRL::ReadBook(argv[2], book, err)) { printf("%s\n", err.c_str()); return 1; }
    if (!RunsFromText(Load(argv[3]), runs0, err)) { printf("%s\n", err.c_str()); return 1; }
    std::string od = argv[4];
    printf("HWOSmdCore self test (%d runs)\n", (int)runs0.size());
    Settings st; st.zone = "122UM"; st.code = "PM"; st.area = "MACH-GEN-STD-R0";
    std::vector<Support> made;
    // 1. Portal A on FW/SW/LO by Creation by Volume (Cp1 = FW, Cp2 = LO), deck Z 0
    Request rq; rq.runIds = { "P-FW-101", "P-LO-103" }; rq.pick = V3(12000, 2000, 900); rq.mainType = "A"; rq.footLevel = 0; rq.creationByVolume = true; rq.profilePad = true;
    Result r1 = Design(book, runs0, rq, st, {});
    CHECK(r1.ok, "create A (portal) by volume FW..LO");
    if (!r1.ok) for (auto &m : r1.msgs) printf("     %s\n", m.c_str());
    Support s1 = r1.sup; made.push_back(s1);
    printf("%s", Summary(s1).c_str());
    CHECK(s1.name == "122UM-PM-001", "name Zone-Code-001 (Personal Setting p14)");
    CHECK(s1.anc.size() == 3 && s1.rel.size() == 3, "3 runs in the volume (FW, SW, LO) → 3 ancillaries / relates");
    CHECK(std::fabs(s1.spanTop - (885 - 60.3 / 2)) < 0.01, "span top = lowest run bottom (LO 50A BOP 854.85)");
    CHECK(std::fabs(LegLen(s1) - (s1.spanTop - 75 - 0)) < 0.01, "leg = span bottom → deck");
    CHECK(s1.members[0].holes.size() == 6, "2 holes per U-bolt in the span (Frame–Ancillary 체결 Hole)");
    CHECK(s1.pads.size() == 2, "profile pad at each leg foot (1st option Profile Pad)");
    CHECK(s1.notes.size() == 2 && s1.notes[0].find("P-SW-102") != std::string::npos, "SW 21 mm above the span reported, FW 0.6 mm within tolerance");
    // 2. rule miss → no modeling (90A row Unset in the sample book, as on the HWO p15 screen)
    Request rq2 = rq; rq2.runIds = { "P-FO-104" }; rq2.creationByVolume = false; rq2.pick = V3(12000, 2900, 900);
    Result r2 = Design(book, runs0, rq2, st, { s1.name });
    CHECK(!r2.ok && !r2.msgs.empty(), "rule miss (90A Unset) → warning, NOT modeled");
    // 3. serialization round trip
    Support back; CHECK(FromText(ToText(s1), back, err) && ToText(back) == ToText(s1), "support text write → read → write identical");
    CHECK(!NeedsFollow(s1, runs0), "no run changed → NeedsFollow false");
    // 4. pipes moved sideways (+250 Y) → follows
    std::vector<Run> runs = runs0; for (auto *id : { "P-FW-101", "P-SW-102", "P-LO-103" }) Move(*R(runs, id), 0, 250, 0);
    CHECK(NeedsFollow(s1, runs), "pipes moved → NeedsFollow true (PLM update actor OutOfDate)");
    Result f1 = Follow(book, s1, runs, st);
    for (auto &m : f1.msgs) printf("     %s\n", m.c_str());
    CHECK(f1.ok && f1.sup.status == ST_FOLLOWED && f1.sup.name == s1.name, "move +250 Y → FOLLOWED, name kept");
    CHECK(std::fabs(Dot(f1.sup.members[0].a - s1.members[0].a, V3(0, 1, 0)) - 250) < 0.01 && std::fabs(LegLen(f1.sup) - LegLen(s1)) < 0.01, "span moved 250 in Y, leg length unchanged");
    CHECK(!NeedsFollow(f1.sup, runs), "after Follow the relate is in sync");
    SvgPair(od + "/follow_1_move_side.svg", "Pipes moved +250 mm sideways", s1, runs0, f1.sup, runs);
    // 5. pipes lifted +120 (bucket 800 → 1000) → legs longer, profile re-read from the rule
    runs = runs0; for (auto *id : { "P-FW-101", "P-SW-102", "P-LO-103" }) Move(*R(runs, id), 0, 0, 120);
    Result f2 = Follow(book, s1, runs, st);
    for (auto &m : f2.msgs) printf("     %s\n", m.c_str());
    CHECK(f2.ok && std::fabs(LegLen(f2.sup) - LegLen(s1) - 120) < 0.01, "lift +120 → legs +120 (foot stays on the deck)");
    CHECK(f2.sup.status == ST_RESIZED || f2.sup.status == ST_RETYPED, "lift → RESIZED / RETYPED");
    SvgPair(od + "/follow_2_lift.svg", "Pipes lifted +120 mm", s1, runs0, f2.sup, runs);
    // 6. pipe moved along its axis +1500 X and the line rerouted (extra node in front) → support keeps its station on the segment
    runs = runs0; { Run &fw = *R(runs, "P-FW-101"); fw.pts.insert(fw.pts.begin(), V3(9000, 1500, 900)); fw.pts[1] = V3(10000, 2000, 900); }
    Result f3 = Follow(book, s1, runs, st);
    for (auto &m : f3.msgs) printf("     %s\n", m.c_str());
    CHECK(f3.ok && f3.sup.status != ST_RIGID_RULE_WARN && Len(f3.sup.frame.o - s1.frame.o) < 1, "reroute FW with one more node → nearest station, support stays");
    // 7. FW N/D 80 → 150 (OD 168.3) → ancillary re-typed / resized
    runs = runs0; { Run &fw = *R(runs, "P-FW-101"); fw.nd = 150; fw.od = 168.3; for (auto &p : fw.pts) p.z = 940; }
    Result f4 = Follow(book, s1, runs, st);
    for (auto &m : f4.msgs) printf("     %s\n", m.c_str());
    CHECK(f4.ok && (f4.sup.status == ST_RETYPED || f4.sup.status == ST_RESIZED), "FW 80A → 150A → support re-designed");
    // 8. pipe deleted → RUN_LOST
    runs = runs0; runs.erase(runs.begin() + 2);   // LO deleted
    Result f5 = Follow(book, s1, runs, st);
    for (auto &m : f5.msgs) printf("     %s\n", m.c_str());
    CHECK(f5.ok && f5.sup.status == ST_RUN_LOST && f5.sup.anc.size() == 2 && f5.sup.members[0].holes.size() == 4, "LO deleted → RUN_LOST, its U-bolt and 2 holes removed");
    // 9. pipe rotated 20° in plan around the support → frame rotates with the pipe (Orthogonal to Pipe)
    runs = runs0; for (auto *id : { "P-FW-101", "P-SW-102", "P-LO-103" }) { Run &r = *R(runs, id); for (auto &p : r.pts) { double a = 20 * 3.14159265358979 / 180, x = p.x - 12000, y = p.y - 2000; p.x = 12000 + x * std::cos(a) - y * std::sin(a); p.y = 2000 + x * std::sin(a) + y * std::cos(a); } }
    Result f6 = Follow(book, s1, runs, st);
    for (auto &m : f6.msgs) printf("     %s\n", m.c_str());
    double rot = std::acos(std::max(-1.0, std::min(1.0, Dot(f6.sup.frame.n, s1.frame.n)))) * 180 / 3.14159265358979;
    CHECK(f6.ok && std::fabs(rot - 20) < 0.5, "pipes rotated 20° in plan → support frame rotated 20°");
    // 10. lifted far (height > 3000, beyond the last Max Height) → rule miss → rigid follow with warning
    runs = runs0; for (auto *id : { "P-FW-101", "P-SW-102", "P-LO-103" }) Move(*R(runs, id), 0, 100, 2500);
    Result f7 = Follow(book, s1, runs, st);
    for (auto &m : f7.msgs) printf("     %s\n", m.c_str());
    CHECK(f7.ok && f7.sup.status == ST_RIGID_RULE_WARN && std::fabs(LegLen(f7.sup) - LegLen(s1) - 2500) < 0.01, "height beyond rule → RIGID_RULE_WARN, legs stretched to the deck");
    SvgPair(od + "/follow_3_out_of_rule.svg", "Pipes lifted +2500 mm (outside the area rule)", s1, runs0, f7.sup, runs);
    // 11. all runs deleted → ORPHAN
    runs.clear(); Result f8 = Follow(book, s1, runs, st);
    CHECK(f8.ok && f8.sup.status == ST_ORPHAN, "all pipes deleted → ORPHAN (support kept, flagged)");
    // 12. cable tray: B (U-frame hanging from the ceiling at Z 3600)
    Settings ts = st; ts.code = "PU";
    Request tq; tq.runIds = { "T-EL-201" }; tq.pick = V3(13000, 5000, 2700); tq.mainType = "B"; tq.footLevel = 3600;
    Result t1 = Design(book, runs0, tq, ts, { s1.name });
    for (auto &m : t1.msgs) printf("     %s\n", m.c_str());
    CHECK(t1.ok && t1.sup.anc.size() == 1 && t1.sup.anc[0].group == "TRCL", "tray support B from the ceiling, tray clamp from the tray rule");
    if (t1.ok) {
      printf("%s", Summary(t1.sup).c_str()); made.push_back(t1.sup);
      double sh = HWOSRL::ParseProfileName(t1.sup.members[0].section).h;
      CHECK(std::fabs(t1.sup.spanTop - (2700 - 50)) < 0.01 && std::fabs(LegLen(t1.sup) - (3600 - (2650 - sh))) < 0.01, "tray bottom = span top, legs from the span up to the ceiling");
      runs = runs0; Move(*R(runs, "T-EL-201"), 0, -300, -200);
      Result t2 = Follow(book, t1.sup, runs, ts);
      for (auto &m : t2.msgs) printf("     %s\n", m.c_str());
      CHECK(t2.ok && std::fabs(LegLen(t2.sup) - LegLen(t1.sup) - 200) < 0.01, "tray moved down 200 / side 300 → hanger legs +200, frame follows");
      SvgPair(od + "/follow_4_tray.svg", "Cable tray moved -300 Y, -200 Z (hanger from the ceiling)", t1.sup, runs0, t2.sup, runs);
    }
    // 13. cantilever K with brace, Orthogonal unchecked
    Request kq = rq; kq.creationByVolume = false; kq.runIds = { "P-FW-101", "P-SW-102" }; kq.mainType = "K"; kq.orthogonalToPipe = false; kq.profilePad = false;
    Result k1 = Design(book, runs0, kq, st, { s1.name });
    for (auto &m : k1.msgs) printf("     %s\n", m.c_str());
    CHECK(k1.ok && k1.sup.members.size() == 3 && k1.sup.members[2].role == ROLE_BRACE, "K: span + 1 leg + brace (Bracing Angle / Offset p14)");
    if (k1.ok) { printf("%s", Summary(k1.sup).c_str()); made.push_back(k1.sup); }
    // 14. naming Infill / Append
    Settings ns = st; std::vector<std::string> ex = { "122UM-PM-001", "122UM-PM-003" };
    CHECK(NextName(ns, ex) == "122UM-PM-002", "Infill → 002"); ns.append = true; CHECK(NextName(ns, ex) == "122UM-PM-004", "Append → 004");
    Save(od + "/HWO_SUPP_NC.csv", NcCsv(made));
    std::string all; for (auto &s : made) all += ToText(s);
    Save(od + "/HWO_SUPP_created.hsup", all);
    printf("%d OK, %d FAIL\n", oks, fails);
    return fails ? 1 : 0;
  }
  if (argc >= 9 && !strcmp(argv[1], "create")) {
    HWOSRL::RuleBook book; std::string err; std::vector<Run> runs;
    if (!HWOSRL::ReadBook(argv[2], book, err) || !RunsFromText(Load(argv[3]), runs, err)) { printf("%s\n", err.c_str()); return 1; }
    Settings st; st.area = argv[4]; Request rq; rq.mainType = argv[5]; rq.footLevel = atof(argv[6]);
    sscanf(argv[7], "%lf,%lf,%lf", &rq.pick.x, &rq.pick.y, &rq.pick.z);
    std::string ids = argv[8]; size_t p = 0; while (p <= ids.size()) { size_t e = ids.find(',', p); if (e == std::string::npos) e = ids.size(); rq.runIds.push_back(ids.substr(p, e - p)); p = e + 1; }
    rq.creationByVolume = argc >= 10 && !strcmp(argv[9], "volume");
    Result r = Design(book, runs, rq, st, {});
    for (auto &m : r.msgs) printf("%s\n", m.c_str());
    if (r.ok) printf("%s%s", Summary(r.sup).c_str(), NcCsv({ r.sup }).c_str());
    return r.ok ? 0 : 1;
  }
  fprintf(stderr, "see the header of hwo_smd_check.cpp\n"); return 2;
}
