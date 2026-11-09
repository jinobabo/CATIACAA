// hwo_pid_check (v01) — offline run of the HWO pipe installation drawing core (no CATIA).
//   hwo_pid_check <model.hmod> <rule.hidr> [outdir]   → summary, plan CSV, one SVG preview per view
//   hwo_pid_check --selftest                          → unit checks of projection, clipping, labels, marks, dims
#include "HWOPidModel.h"
#include <cstdio>
#include <cmath>
#include <string>
using namespace HWOPID;

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL %s\n", msg); ++fails; } else printf("ok   %s\n", msg); } while (0)

static int SelfTest()
{
  // axes: U x V = N for P / S / E
  const char types[3] = { 'P', 'S', 'E' };
  for (char t : types) {
    Rule r; std::string err;
    std::string txt = std::string("[View]\nName=T\nType=") + t + "\nBox=0,0,0,1000,1000,1000\n";
    CHECK(ParseRule(txt, r, err), "parse minimal rule");
    V3 U, V, N; MakeAxes(r.views[0], U, V, N);
    V3 c(U.y * V.z - U.z * V.y, U.z * V.x - U.x * V.z, U.x * V.y - U.y * V.x);
    CHECK(std::fabs(c.x - N.x) + std::fabs(c.y - N.y) + std::fabs(c.z - N.z) < 1e-9, (std::string("U x V = N for type ") + t).c_str());
  }
  // plan: X -> right, Y -> up ; section (look +X): Y -> left, Z -> up
  {
    Rule r; std::string err; ParseRule("[View]\nName=P\nType=P\nBox=0,0,0,1000,1000,1000\n[View]\nName=S\nType=S\nBox=0,0,0,1000,1000,1000\n", r, err);
    PView p; p.def = r.views[0]; MakeAxes(p.def, p.U, p.V, p.N); p.o = V3(500, 500, 500);
    V2 a = Project(p, V3(600, 700, 0)); CHECK(std::fabs(a.u - 100) < 1e-9 && std::fabs(a.v - 200) < 1e-9, "plan projection X->u, Y->v");
    PView s; s.def = r.views[1]; MakeAxes(s.def, s.U, s.V, s.N); s.o = V3(500, 500, 500);
    V2 b = Project(s, V3(0, 700, 900)); CHECK(std::fabs(b.u + 200) < 1e-9 && std::fabs(b.v - 400) < 1e-9, "section (look +X) projection Y->-u, Z->v");
  }
  // label text with glued fields
  {
    Item it; it.attr["SYSTEM"] = "PY"; it.attr["SYSNO"] = "104"; it.attr["SERIAL"] = "17"; it.attr["SIZE"] = "15"; it.attr["SPEC"] = "A";
    LabelOpt o; o.spoolFields = { "SYSTEM+SYSNO", "SERIAL", "SIZE+SPEC" };
    CHECK(LabelText(it, o) == "PY104-17-15A", "spool label PY104-17-15A");
    o.spoolLabel = false; it.attr["LINE"] = "L-1"; CHECK(LabelText(it, o) == "L-1", "line label when spool label off");
  }
  // plan with UP / DN / slope / dims / ruler
  {
    Model m; Grid g; std::string err;
    std::string mod = "HMOD 1\nPLANE X FR1 800\nPLANE X FR2 1600\nPLANE Y L0 0\nPLANE Z D1 0\nPLANE Z D2 3000\n"
      "ITEM PIPE P1\n ATTR LINE A-1\n OD 60\n PT 0 500 1500\n PT 1200 500 1500\n PT 1200 500 3500\nEND\n"
      "ITEM PIPE P2\n ATTR LINE B-1\n ATTR SIZE 50\n OD 60\n PT 200 900 1200\n PT 1800 900 1100\n PT 1800 900 -500\nEND\n";
    CHECK(ParseModel(mod, m, g, err), "parse model");
    Rule r; ParseRule("[View]\nName=P\nType=P\nBox=0,0,0,2000,1500,3000\nScale=1/20\n[Label]\nSlopMark=1\n[Dimension]\nMinGap=10\n", r, err);
    Plan p = Build(m, g, r);
    int up = 0, dn = 0, slope = 0, lab = 0, rul = 0; for (auto &t : p.texts) { up += t.kind == "UP"; dn += t.kind == "DN"; slope += t.kind == "SLOPE"; lab += t.kind == "LABEL"; rul += t.kind == "RULER"; }
    CHECK(up == 1, "one UP mark (P1 riser leaves the area upward)");
    CHECK(dn == 1, "one DN mark (P2 drop leaves the area downward)");
    CHECK(slope == 1, "one slope mark (P2 100/1600 = 3.6 deg)");
    CHECK(lab == 2, "two line labels");
    CHECK(rul == 2, "ruler FR1, FR2");
    int dh = 0, dv = 0; bool val = false;
    for (auto &d : p.dims) { dh += d.dir == 'H'; dv += d.dir == 'V'; if (d.itemId == "P1" && d.dir == 'H' && d.refName == "FR1" && std::fabs(d.value - 400) < 1e-6) val = true; }
    CHECK(dh > 0 && dv > 0, "horizontal and vertical installation dimensions");
    CHECK(val, "P1 corner x=1200 dimensioned from nearest FR1 (+400)");
    for (auto &t : p.texts) if (t.kind == "SLOPE") CHECK(t.text == "SLOP 1/16", "slope text 1/16");
  }
  printf(fails ? "SELFTEST FAILED (%d)\n" : "SELFTEST OK\n", fails);
  return fails ? 1 : 0;
}

int main(int argc, char **argv)
{
  if (argc >= 2 && std::string(argv[1]) == "--selftest") return SelfTest();
  if (argc < 3) { printf("usage: hwo_pid_check <model.hmod> <rule.hidr> [outdir] | --selftest\n"); return 2; }
  Model m; Grid g; Rule r; std::string err;
  if (!ReadModel(argv[1], m, g, err)) { printf("MODEL ERROR: %s\n", err.c_str()); return 1; }
  if (!ReadRule(argv[2], r, err)) { printf("RULE ERROR: %s\n", err.c_str()); return 1; }
  std::string out = argc > 3 ? argv[3] : ".";
  Plan p = Build(m, g, r);
  printf("MODEL %s: items %d, planes %d\n%s", m.name.c_str(), (int)m.items.size(), (int)g.planes.size(), Summary(p).c_str());
  if (FILE *f = fopen((out + "/HWO_PID_plan.csv").c_str(), "wb")) { fputs(Csv(p).c_str(), f); fclose(f); }
  for (size_t i = 0; i < p.views.size(); ++i) {
    std::string fn = out + "/HWO_PID_view" + std::to_string(i + 1) + ".svg";
    if (FILE *f = fopen(fn.c_str(), "wb")) { fputs(Svg(p, m, r, (int)i).c_str(), f); fclose(f); printf("SVG %s\n", fn.c_str()); }
  }
  return 0;
}
