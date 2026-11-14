// HWOSmdEdits.cpp (OUT-224 v01) — replay of the OUT-225 manual edits (Support Utility 기능_R1 p6-p26) on a designed support.
// The edits are stored as text in the support, so a pipe move (Follow) re-designs the frame and then re-applies them:
// "Rule과 다른 Size는 수동 변경으로 기록" (manual profile size), extended lengths, added holes / lugs, splits, pads, no-paint ...
#include "HWOSmdModel.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace HWOSMD {

V3 FrameToAbs(const Frame &f, const V3 &l) { return f.o + f.w * l.x + f.up * l.y + f.n * l.z; }
V3 AbsToFrame(const Frame &f, const V3 &p) { V3 d = p - f.o; return V3(Dot(d, f.w), Dot(d, f.up), Dot(d, f.n)); }

static std::vector<std::string> Sp(const std::string &s, char c) { std::vector<std::string> v; std::string cur; for (char x : s) { if (x == c) { v.push_back(cur); cur.clear(); } else cur += x; } v.push_back(cur); return v; }
static V3 PV(const std::string &s) { auto f = Sp(s, ','); return f.size() >= 3 ? V3(atof(f[0].c_str()), atof(f[1].c_str()), atof(f[2].c_str())) : V3(); }
static bool RoleMatch(const Member &m, const std::string &key)
{
  if (key == "ALL") return true;
  if (key == "SPAN") return m.role == ROLE_SPAN;
  if (key == "LEG") return m.role == ROLE_LEG;
  if (key == "BRACE") return m.role == ROLE_BRACE;
  size_t u = m.name.rfind('_'); return m.name == key || (u != std::string::npos && m.name.substr(u + 1) == key);
}

void ApplyEdits(Support &s)
{
  s.editNotes.clear();
  for (auto &e : s.edits) {
    auto f = Sp(e, '|'); if (f.empty()) continue;
    const std::string &op = f[0];
    std::vector<Member *> tg;
    if (f.size() >= 2) for (auto &m : s.members) if (RoleMatch(m, f[1])) tg.push_back(&m);
    auto miss = [&]() { s.editNotes.push_back("edit '" + e + "' not applied: member " + (f.size() > 1 ? f[1] : "?") + " not found"); };
    if (op == "ADDPROF" && f.size() >= 5) {                          // Profile 추가 / 복사 / Mirror (frame-local, follows with the support)
      Member m; m.name = s.name + "_" + f[1]; m.role = ROLE_BRACE; m.section = f[2]; m.material = s.members.empty() ? "SS400" : s.members[0].material;
      m.a = FrameToAbs(s.frame, PV(f[3])); m.b = FrameToAbs(s.frame, PV(f[4])); s.members.push_back(m); continue;
    }
    if (op == "NOANC") {                                              // Ancillary Manager: STRU 단위 Ancillary 모두 삭제
      s.anc.clear(); for (auto &m : s.members) m.holes.erase(std::remove_if(m.holes.begin(), m.holes.end(), [](const Hole &h) { return h.forAnc.find('@') != std::string::npos; }), m.holes.end());
      continue;
    }
    if (tg.empty()) { miss(); continue; }
    if (op == "SECTION" && f.size() >= 3) { for (auto *m : tg) m->section = f[2]; }
    else if (op == "EXTEND" && f.size() >= 4) {                       // Profile 길이조정 / 연장 (+ longer, − shorter)
      for (auto *m : tg) { V3 d = Unit(m->b - m->a); double ds = atof(f[2].c_str()), de = atof(f[3].c_str());
        m->a = m->a - d * ds; m->b = m->b + d * de; for (auto &h : m->holes) h.s += ds; }
    }
    else if (op == "HOLE" && f.size() >= 4) { for (auto *m : tg) { Hole h; h.s = atof(f[2].c_str()); h.dia = atof(f[3].c_str()); h.forAnc = f.size() > 4 ? f[4] : "USER"; m->holes.push_back(h);
      std::sort(m->holes.begin(), m->holes.end(), [](const Hole &a, const Hole &b) { return a.s < b.s; }); } }
    else if (op == "LUG" && f.size() >= 4) { for (auto *m : tg) { Hole h; h.s = atof(f[2].c_str()); h.dia = 0; h.forAnc = "LUG:" + f[3]; m->holes.push_back(h); } }
    else if (op == "DELHOLE" && f.size() >= 3) { double sv = atof(f[2].c_str()); for (auto *m : tg) m->holes.erase(std::remove_if(m->holes.begin(), m->holes.end(), [&](const Hole &h) { return std::fabs(h.s - sv) < 1.0; }), m->holes.end()); }
    else if (op == "MITER" && f.size() >= 4) { for (auto *m : tg) { m->miterStart = f[2] == "1"; m->miterEnd = f[3] == "1"; } }
    else if (op == "SNIP" && f.size() >= 4) { for (auto *m : tg) { m->snipStart = atof(f[2].c_str()); m->snipEnd = atof(f[3].c_str()); } }
    else if (op == "PAD" && f.size() >= 4) { for (auto *m : tg) { Pad p; p.at = f[2] == "1" ? m->b : m->a; p.spec = f[3]; p.forMember = m->name; s.pads.push_back(p); } }
    else if (op == "NOPAINT" && f.size() >= 5) { for (auto *m : tg) { Hole h; h.s = atof(f[2].c_str()); h.dia = -atof(f[4].c_str()); h.forAnc = "NOPAINT:" + f[3]; m->holes.push_back(h); } }   // dia < 0 = symbol, not a hole
    else if (op == "STIFF" && f.size() >= 4) { for (auto *m : tg) { Pad p; double sv = atof(f[2].c_str()); p.at = m->a + Unit(m->b - m->a) * sv; p.spec = "STIFFENER-PL" + f[3]; p.forMember = m->name; s.pads.push_back(p); } }
    else if (op == "SPLIT" && f.size() >= 3) {
      Member *m = tg[0]; double sv = atof(f[2].c_str()), L = Len(m->b - m->a);
      if (sv <= 1 || sv >= L - 1) { s.editNotes.push_back("split position outside " + m->name); continue; }
      Member b = *m; V3 cut = m->a + Unit(m->b - m->a) * sv;
      b.name = m->name + "B"; b.a = cut; b.holes.clear(); m->b = cut;
      std::vector<Hole> keep; for (auto &h : m->holes) { if (h.s < sv) keep.push_back(h); else { Hole x = h; x.s -= sv; b.holes.push_back(x); } }
      m->holes = keep; m->snipEnd = 0; b.snipStart = 0;
      s.members.push_back(b);
    }
    else if (op == "MERGE" && f.size() >= 3) {
      Member *a = tg[0], *b = nullptr; for (auto &m : s.members) if (RoleMatch(m, f[2]) && &m != a) b = &m;
      if (!b) { miss(); continue; }
      V3 da = Unit(a->b - a->a), db = Unit(b->b - b->a);
      if (std::fabs(Dot(da, db)) < 0.9999 || Len(a->b - b->a) > 1.0) { s.editNotes.push_back("merge " + a->name + " + " + b->name + ": not collinear / not touching"); continue; }
      double La = Len(a->b - a->a); for (auto h : b->holes) { h.s += La; a->holes.push_back(h); }
      a->b = b->b; a->snipEnd = b->snipEnd; std::string bn = b->name;
      s.members.erase(std::remove_if(s.members.begin(), s.members.end(), [&](const Member &m) { return m.name == bn; }), s.members.end());
    }
    else s.editNotes.push_back("unknown edit '" + e + "'");
  }
}

} // namespace HWOSMD
