// HWOPipeNativePlan.cpp (v01) — see ProtectedInterfaces/HWOPipeNativePlan.h. C++11, standard library only.
#include "HWOPipeNativePlan.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <cstdio>

namespace HWOPN {

static std::vector<std::string> SplitTab(const std::string &s)
{
  std::vector<std::string> f; std::string cur;
  for (size_t i = 0; i < s.size(); i++) { char c = s[i]; if (c == '\t') { f.push_back(cur); cur.clear(); } else if (c != '\r' && c != '\n') cur += c; }
  f.push_back(cur); return f;
}
static bool Num(const std::vector<std::string> &f, size_t i, double &v)
{
  if (i >= f.size() || f[i].empty()) return false;
  char *e = NULL; v = strtod(f[i].c_str(), &e); return e && *e == 0;
}
static bool Nums(const std::vector<std::string> &f, size_t i, int n, double *v) { for (int k = 0; k < n; k++) if (!Num(f, i + k, v[k])) return false; return true; }

const Ref *Plan::FindRef(const std::string &id) const { for (size_t i = 0; i < refs.size(); i++) if (refs[i].id == id) return &refs[i]; return NULL; }

bool ParsePlan(std::istream &in, Plan &P, std::string &err)
{
  std::string line; int ln = 0; Ref *ref = NULL; Line *L = NULL; Run *R = NULL; Pipe *pipe = NULL; int ptLeft = 0; bool head = false, end = false;
  auto bad = [&](const std::string &m) { char b[64]; snprintf(b, sizeof b, "line %d: ", ln); err = b + m; return false; };
  while (std::getline(in, line))
  {
    ln++;
    if (ln == 1 && line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) line = line.substr(3);
    if (line.empty() || line == "\r") continue;
    std::vector<std::string> f = SplitTab(line); const std::string &k = f[0];
    if (!head) { if (k != "HWOPN" || f.size() < 3 || f[1] != "1" || f[2] != "mm") return bad("not an HWOPN 1 mm build script"); head = true; if (f.size() > 3) P.created = f[3]; continue; }
    if (ptLeft > 0) {
      if (k != "PT") return bad("PT expected");
      Pt p; if (!Nums(f, 1, 3, p.p) || !Num(f, 4, p.r)) return bad("PT: 4 numbers expected"); pipe->pts.push_back(p); ptLeft--; continue;
    }
    if (k == "REF") { if (f.size() < 8) return bad("REF: 8 fields"); P.refs.push_back(Ref()); ref = &P.refs.back(); ref->id = f[1]; ref->type = f[2]; ref->spec = f[3]; Num(f, 4, ref->bore); Num(f, 5, ref->od); ref->src = f[6]; ref->file = f[7]; continue; }
    if (k == "OP") {
      if (!ref || f.size() < 3) return bad("OP outside REF");
      Op o; o.op = f[1]; o.tag = f[2];
      if (o.op == "REV") {
        double n; if (!Nums(f, 3, 3, o.o) || !Nums(f, 6, 3, o.a) || !Nums(f, 9, 3, o.e) || !Num(f, 12, o.ang) || !Num(f, 13, n)) return bad("OP REV header");
        for (int i = 0; i < (int)n; i++) { double r, h; if (!Num(f, 14 + 2 * i, r) || !Num(f, 15 + 2 * i, h)) return bad("OP REV profile"); o.prof.push_back(std::make_pair(r, h)); }
        if (o.prof.size() < 3) return bad("OP REV: profile needs 3 points");
      } else if (o.op == "EXT") {
        double n; if (!Nums(f, 3, 3, o.d) || !Num(f, 6, o.h) || !Num(f, 7, n)) return bad("OP EXT header");
        for (int i = 0; i < (int)n; i++) { std::vector<double> v(3); if (!Nums(f, 8 + 3 * i, 3, &v[0])) return bad("OP EXT polygon"); o.poly.push_back(v); }
        if (o.poly.size() < 3) return bad("OP EXT: polygon needs 3 points");
      } else if (o.op == "LOFT") {
        double n; if (!Num(f, 3, n)) return bad("OP LOFT header");
        for (int i = 0; i < 2 * (int)n; i++) { std::vector<double> v(3); if (!Nums(f, 4 + 3 * i, 3, &v[0])) return bad("OP LOFT section"); (i < n ? o.la : o.lb).push_back(v); }
      } else if (o.op == "ENV") {
        double fc; if (!Nums(f, 3, 3, o.mn) || !Nums(f, 6, 3, o.mx) || !Num(f, 9, fc)) return bad("OP ENV"); o.faces = (int)fc;
      } else return bad("unknown OP " + o.op);
      ref->ops.push_back(o); continue;
    }
    if (k == "PORT") { if (!ref) return bad("PORT outside REF"); Port p; p.name = f[1]; if (!Nums(f, 2, 3, p.p) || !Nums(f, 5, 3, p.d) || !Nums(f, 8, 3, p.u)) return bad("PORT: 9 numbers"); ref->ports.push_back(p); continue; }
    if (k == "ENDREF") { ref = NULL; continue; }
    if (k == "LINE") { if (f.size() < 6) return bad("LINE: 6 fields"); P.lines.push_back(Line()); L = &P.lines.back(); L->id = f[1]; L->spec = f[2]; Num(f, 3, L->bore); L->status = f[4]; L->file = f[5]; continue; }
    if (k == "ATTR") { if (!L) return bad("ATTR outside LINE"); L->attrs.push_back(std::make_pair(f[1], f.size() > 2 ? f[2] : "")); continue; }
    if (k == "SPOOL") { if (!L) return bad("SPOOL outside LINE"); L->spools.push_back(Spool()); L->spools.back().name = f[1]; continue; }
    if (k == "SATTR") { if (!L || L->spools.empty()) return bad("SATTR outside SPOOL"); L->spools.back().attrs.push_back(std::make_pair(f[1], f.size() > 2 ? f[2] : "")); continue; }
    if (k == "RUN") { if (!L || f.size() < 6) return bad("RUN"); L->runs.push_back(Run()); R = &L->runs.back(); R->branch = f[1]; Num(f, 2, R->bore); Num(f, 3, R->od); R->hcon = f[4]; R->tcon = f[5]; continue; }
    if (k == "PART") { if (!R || f.size() < 15) return bad("PART: 15 fields"); Part p; p.id = f[1]; p.ref = f[2]; if (!Nums(f, 3, 9, p.R) || !Nums(f, 12, 3, p.t)) return bad("PART matrix"); p.spre = f.size() > 15 ? f[15] : ""; R->parts.push_back(p); continue; }
    if (k == "PIPE") { if (!R || f.size() < 4) return bad("PIPE"); R->pipes.push_back(Pipe()); pipe = &R->pipes.back(); pipe->id = f[1]; Num(f, 2, pipe->od); double n; if (!Num(f, 3, n) || n < 2) return bad("PIPE needs >= 2 PT"); ptLeft = (int)n; continue; }
    if (k == "CONN") { if (!R || f.size() < 3) return bad("CONN"); Conn c; c.a = f[1]; c.b = f[2]; R->conns.push_back(c); continue; }
    if (k == "XCONN") { if (!R || f.size() < 4) return bad("XCONN"); XConn x; x.kind = f[1]; x.from = f[2]; x.ref = f[3]; x.target = f.size() > 4 ? f[4] : ""; R->xconns.push_back(x); continue; }
    if (k == "ENDRUN") { R = NULL; continue; }
    if (k == "ENDLINE") { L = NULL; continue; }
    if (k == "END") { end = true; break; }
    return bad("unknown record " + k);
  }
  if (!head) { err = "empty file"; return false; }
  if (ptLeft) { err = "file ends inside a PIPE"; return false; }
  if (!end) { err = "END missing (file truncated?)"; return false; }
  return true;
}

bool ReadPlan(const std::string &path, Plan &P, std::string &err)
{
  std::ifstream in(path.c_str(), std::ios::binary); if (!in) { err = "cannot open " + path; return false; }
  return ParsePlan(in, P, err);
}

static void MulR(const double R[9], const double v[3], double o[3]) { for (int i = 0; i < 3; i++) o[i] = R[i * 3] * v[0] + R[i * 3 + 1] * v[1] + R[i * 3 + 2] * v[2]; }
void PartPortWorld(const Part &pt, const Port &p, double oP[3], double oD[3], double oU[3])
{
  MulR(pt.R, p.p, oP); for (int i = 0; i < 3; i++) oP[i] += pt.t[i];
  MulR(pt.R, p.d, oD); MulR(pt.R, p.u, oU);
}

bool EndPoint(const Plan &P, const Run &R, const std::string &ip, double oP[3], double oD[3], std::string &err)
{
  size_t dot = ip.rfind('.'); if (dot == std::string::npos) { err = "no port in " + ip; return false; }
  std::string inst = ip.substr(0, dot), port = ip.substr(dot + 1);
  for (size_t i = 0; i < R.pipes.size(); i++) if (R.pipes[i].id == inst) {
    const Pipe &q = R.pipes[i]; const Pt &a = port == "End1" ? q.pts.front() : q.pts.back(), &b = port == "End1" ? q.pts[1] : q.pts[q.pts.size() - 2];
    double L = 0; for (int k = 0; k < 3; k++) { oP[k] = a.p[k]; oD[k] = a.p[k] - b.p[k]; L += oD[k] * oD[k]; } L = std::sqrt(L); if (L > 0) for (int k = 0; k < 3; k++) oD[k] /= L;
    if (port != "End1" && port != "End2") { err = "pipe port must be End1/End2: " + ip; return false; }
    return true;
  }
  for (size_t i = 0; i < R.parts.size(); i++) if (R.parts[i].id == inst) {
    const Ref *ref = P.FindRef(R.parts[i].ref); if (!ref) { err = "reference not found: " + R.parts[i].ref; return false; }
    for (size_t k = 0; k < ref->ports.size(); k++) if (ref->ports[k].name == port) { double u[3]; PartPortWorld(R.parts[i], ref->ports[k], oP, oD, u); return true; }
    err = "port " + port + " not on " + ref->id; return false;
  }
  err = "instance not found: " + inst; return false;
}

CheckResult Check(const Plan &P, double tol)
{
  CheckResult C; char b[512];
  C.refs = (int)P.refs.size();
  for (size_t i = 0; i < P.refs.size(); i++) { C.ops += (int)P.refs[i].ops.size(); C.ports += (int)P.refs[i].ports.size(); for (size_t k = 0; k < P.refs[i].ops.size(); k++) if (P.refs[i].ops[k].op == "ENV") C.envOps++; }
  for (size_t l = 0; l < P.lines.size(); l++) for (size_t r = 0; r < P.lines[l].runs.size(); r++)
  {
    const Run &R = P.lines[l].runs[r];
    C.parts += (int)R.parts.size(); C.pipes += (int)R.pipes.size(); C.conns += (int)R.conns.size(); C.xconns += (int)R.xconns.size();
    for (size_t i = 0; i < R.parts.size(); i++) if (!P.FindRef(R.parts[i].ref)) { C.refMissing++; C.msgs.push_back("missing reference " + R.parts[i].ref); }
    for (size_t i = 0; i < R.pipes.size(); i++)
    {
      const Pipe &q = R.pipes[i]; C.nodes += (int)q.pts.size();
      // bend node k: tangent length R·tan(θ/2); every leg must hold the tangents of both of its ends
      std::vector<double> tl(q.pts.size(), 0.0);
      for (size_t k = 1; k + 1 < q.pts.size(); k++)
      {
        double a[3], c[3], la = 0, lc = 0, d = 0;
        for (int j = 0; j < 3; j++) { a[j] = q.pts[k].p[j] - q.pts[k - 1].p[j]; c[j] = q.pts[k + 1].p[j] - q.pts[k].p[j]; la += a[j] * a[j]; lc += c[j] * c[j]; d += a[j] * c[j]; }
        double th = std::acos(std::max(-1.0, std::min(1.0, d / (std::sqrt(la * lc) + 1e-30))));
        tl[k] = q.pts[k].r * std::tan(th / 2);
      }
      for (size_t k = 0; k + 1 < q.pts.size(); k++)
      {
        double L = 0; for (int j = 0; j < 3; j++) L += (q.pts[k + 1].p[j] - q.pts[k].p[j]) * (q.pts[k + 1].p[j] - q.pts[k].p[j]);
        L = std::sqrt(L);
        if (L + 0.01 < tl[k] + tl[k + 1]) { C.nodeBad++; snprintf(b, sizeof b, "%s leg %d: length %.2f < tangents %.2f", q.id.c_str(), (int)k + 1, L, tl[k] + tl[k + 1]); C.msgs.push_back(b); }
      }
    }
    for (size_t i = 0; i < R.conns.size(); i++)
    {
      double pa[3], da[3], pb[3], db[3]; std::string e;
      if (!EndPoint(P, R, R.conns[i].a, pa, da, e) || !EndPoint(P, R, R.conns[i].b, pb, db, e)) { C.portMissing++; C.msgs.push_back(R.branch + ": " + e); continue; }
      double g = std::sqrt((pa[0] - pb[0]) * (pa[0] - pb[0]) + (pa[1] - pb[1]) * (pa[1] - pb[1]) + (pa[2] - pb[2]) * (pa[2] - pb[2]));
      double dd = da[0] * db[0] + da[1] * db[1] + da[2] * db[2];
      if (g > C.connMaxGap) C.connMaxGap = g;
      if (g > tol || dd > -0.999) { C.connBad++; snprintf(b, sizeof b, "%s: %s - %s gap %.3f mm, dir dot %.4f", R.branch.c_str(), R.conns[i].a.c_str(), R.conns[i].b.c_str(), g, dd); C.msgs.push_back(b); }
    }
  }
  return C;
}

std::string Summary(const Plan &P, const CheckResult &C)
{
  char b[900];
  snprintf(b, sizeof b,
    "Build script %s\nReferences %d (shape ops %d, envelope boxes %d, ports %d)\nLines %d  Parts %d  Rigid pipes %d (nodes %d)  Connections %d  Cross-line %d\n"
    "Check: connections off > tol %d (max gap %.3f mm) · missing ports %d · missing references %d · bend nodes without room %d\n",
    P.created.c_str(), C.refs, C.ops, C.envOps, C.ports, (int)P.lines.size(), C.parts, C.pipes, C.nodes, C.conns, C.xconns, C.connBad, C.connMaxGap, C.portMissing, C.refMissing, C.nodeBad);
  std::string s(b);
  for (size_t i = 0; i < C.msgs.size() && i < 60; i++) s += "  " + C.msgs[i] + "\n";
  if (C.msgs.size() > 60) s += "  ...\n";
  return s;
}

} // namespace HWOPN
