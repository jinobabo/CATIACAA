// HWOSrlRuleBook.cpp (OUT-223 v01) — rule book editing, validation and lookup. See HWOSrlModel.h.
#include "HWOSrlModel.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace HWOSRL {

static void Add(Msgs &m, int lvl, const std::string &area, const std::string &t) { Msg x; x.level = lvl; x.area = area; x.text = t; m.push_back(x); }
static std::string Up(std::string s) { for (auto &c : s) c = (char)toupper((unsigned char)c); return s; }
static bool IsUnset(const std::string &s) { std::string u = Up(s); return u.empty() || u == "UNSET" || u == "-"; }
static bool Has(const std::vector<std::string> &v, const std::string &s) { return std::find(v.begin(), v.end(), s) != v.end(); }

Area *FindArea(RuleBook &b, const std::string &n) { for (auto &a : b.areas) if (a.name == n) return &a; return nullptr; }
const Area *FindArea(const RuleBook &b, const std::string &n) { for (auto &a : b.areas) if (a.name == n) return &a; return nullptr; }
const Ancillary *FindAnc(const RuleBook &b, const std::string &c) { for (auto &a : b.catalogue) if (a.code == c) return &a; return nullptr; }
const ProfileSpec *FindProfile(const RuleBook &b, const std::string &n) { for (auto &p : b.profiles) if (p.name == n) return &p; return nullptr; }

// "/SEA60X6.SS400" (HWO equal angle) · "L50x50x6" · "/SCH42X42X2.7" (channel) · "H200x100x5.5x8" · "FB50x6"
ProfileSpec ParseProfileName(const std::string &name)
{
  ProfileSpec p; p.name = name;
  std::string s = Up(name);
  if (!s.empty() && s[0] == '/') s = s.substr(1);
  size_t dot = s.find('.'); std::string body = s;
  // keep decimals inside dimensions ("2.7"): cut at ".<letter>" only
  for (size_t i = 0; i + 1 < s.size(); ++i) if (s[i] == '.' && isalpha((unsigned char)s[i + 1])) { body = s.substr(0, i); break; }
  (void)dot;
  std::string pre; size_t i = 0;
  while (i < body.size() && isalpha((unsigned char)body[i])) pre += body[i++];
  std::vector<double> d; std::string num;
  for (; i <= body.size(); ++i) {
    char c = i < body.size() ? body[i] : 'X';
    if (isdigit((unsigned char)c) || c == '.') num += c;
    else { if (!num.empty()) d.push_back(atof(num.c_str())); num.clear(); }
  }
  if (pre == "SEA" || pre == "L" || pre == "EA" || pre == "ANG") { p.shape = "L"; if (d.size() == 2) { p.h = p.b = d[0]; p.t = d[1]; } else if (d.size() >= 3) { p.h = d[0]; p.b = d[1]; p.t = d[2]; } }
  else if (pre == "SCH" || pre == "C" || pre == "CH" || pre == "CHAN") { p.shape = "C"; if (d.size() >= 3) { p.h = d[0]; p.b = d[1]; p.t = d[2]; } }
  else if (pre == "H" || pre == "HB" || pre == "SH") { p.shape = "H"; if (d.size() >= 3) { p.h = d[0]; p.b = d[1]; p.t = d[2]; } }
  else if (pre == "FB" || pre == "F") { p.shape = "FB"; if (d.size() >= 2) { p.h = d[0]; p.b = d[1]; p.t = d[1]; } }
  else if (pre == "TUBE" || pre == "SHS" || pre == "RHS") { p.shape = "TUBE"; if (d.size() >= 3) { p.h = d[0]; p.b = d[1]; p.t = d[2]; } }
  else { p.shape = pre; if (d.size() >= 1) p.h = p.b = d[0]; if (d.size() >= 2) p.t = d.back(); }
  return p;
}

std::vector<int> StandardBores(int mn, int mx)
{
  static const int S[] = { 6, 8, 10, 15, 20, 25, 32, 40, 50, 65, 80, 90, 100, 125, 150, 200, 250, 300, 350, 400, 450, 500, 550, 600, 650, 700, 750, 800, 850, 900, 1000, 1100, 1200 };
  std::vector<int> v; for (int x : S) if (x >= mn && x <= mx) v.push_back(x); return v;
}

// ---------------- Support Area (p8) ----------------
static bool CheckArea(const RuleBook &b, const Area &a, const std::string &oldName, Msgs &m)
{
  bool ok = true;
  if (a.name.empty()) { Add(m, 2, a.name, "Area name is empty"); ok = false; }
  if (a.name.find_first_of(" |;=\t") != std::string::npos) { Add(m, 2, a.name, "Area name must not contain blanks or | ; ="); ok = false; }
  if (a.minBore <= 0 || a.maxBore <= 0 || a.minBore > a.maxBore) { Add(m, 2, a.name, "Min/Max Bore invalid (Min ≤ Max, both > 0)"); ok = false; }
  for (auto &x : b.areas) if (x.name == a.name && x.name != oldName) { Add(m, 2, a.name, "Area name already exists"); ok = false; }
  return ok;
}
bool CreateArea(RuleBook &b, const Area &a, Msgs &m)
{
  if (!CheckArea(b, a, "", m)) return false;
  Area x = a; if (x.project.empty()) x.project = b.project;
  b.areas.push_back(x); Add(m, 0, a.name, "Area created"); return true;
}
bool ModifyArea(RuleBook &b, const std::string &oldName, const Area &a, Msgs &m)
{
  Area *p = FindArea(b, oldName); if (!p) { Add(m, 2, oldName, "Area not found"); return false; }
  if (!CheckArea(b, a, oldName, m)) return false;
  // only the header fields of the Support Area form (Name / Description / Type / Min / Max) — rules are kept
  p->name = a.name; p->desc = a.desc; p->kind = a.kind; p->minBore = a.minBore; p->maxBore = a.maxBore; if (!a.project.empty()) p->project = a.project;
  Add(m, 0, a.name, "Area modified"); return true;
}
bool DeleteArea(RuleBook &b, const std::string &name, Msgs &m)
{
  for (size_t i = 0; i < b.areas.size(); ++i) if (b.areas[i].name == name) { b.areas.erase(b.areas.begin() + i); Add(m, 0, name, "Area deleted"); return true; }
  Add(m, 2, name, "Area not found"); return false;
}

// ---------------- Ancillary Selection (p9) ----------------
int AddAncillaries(RuleBook &b, const std::string &an, const std::vector<std::string> &codes, Msgs &m)
{
  Area *a = FindArea(b, an); if (!a) { Add(m, 2, an, "Area not found"); return 0; }
  int n = 0;
  for (auto &c : codes) {
    if (!FindAnc(b, c)) { Add(m, 1, an, "▶ " + c + ": not in the ancillary catalogue"); continue; }
    if (Has(a->ancSel, c)) continue;
    a->ancSel.push_back(c); ++n;
  }
  return n;
}
int RemoveAncillaries(RuleBook &b, const std::string &an, const std::vector<std::string> &codes, Msgs &m)
{
  Area *a = FindArea(b, an); if (!a) { Add(m, 2, an, "Area not found"); return 0; }
  int n = 0;
  for (auto &c : codes) {
    auto it = std::find(a->ancSel.begin(), a->ancSel.end(), c);
    if (it == a->ancSel.end()) continue;
    // still used by an N/D type → keep the rule consistent: warn (HWO screen keeps the type, it becomes a rule error)
    bool used = false;
    for (auto &kv : a->commonType) if (kv.second == c) used = true;
    for (auto &r : a->specific) for (auto &kv : r.ndType) if (kv.second == c) used = true;
    if (used) Add(m, 1, an, "◀ " + c + ": still used in Ancillary Type — those N/D rows become rule errors");
    a->ancSel.erase(it); ++n;
  }
  return n;
}

// ---------------- Ancillary Type (p10-13) ----------------
static bool CheckNdTypes(const RuleBook &b, const Area &a, const std::map<int, std::string> &nd, const std::string &what, Msgs &m)
{
  bool ok = true;
  for (auto &kv : nd) {
    if (IsUnset(kv.second)) continue;
    if (kv.first < a.minBore || kv.first > a.maxBore) Add(m, 1, a.name, what + " N/D " + std::to_string(kv.first) + " outside the area bore range");
    if (!Has(a.ancSel, kv.second)) { Add(m, 2, a.name, what + " N/D " + std::to_string(kv.first) + ": " + kv.second + " is not in the Ancillary Selection of the area"); ok = false; }
    const Ancillary *an = FindAnc(b, kv.second);
    if (an && (kv.first < an->ndMin || kv.first > an->ndMax)) Add(m, 1, a.name, what + " N/D " + std::to_string(kv.first) + ": " + kv.second + " catalogue range " + std::to_string((int)an->ndMin) + "-" + std::to_string((int)an->ndMax));
  }
  return ok;
}
bool ApplyCommon(RuleBook &b, const std::string &an, const std::vector<std::string> &specs, const std::map<int, std::string> &nd, Msgs &m)
{
  Area *a = FindArea(b, an); if (!a) { Add(m, 2, an, "Area not found"); return false; }
  if (!CheckNdTypes(b, *a, nd, "Common", m)) return false;     // Apply refused, like the HWO screen (Apply 해야 update)
  a->commonSpecs = specs; a->commonType = nd;
  for (auto &r : a->specific) if (Has(specs, r.spec)) Add(m, 1, an, "Spec " + r.spec + " is Common and has Specific rules: Specific wins for its System Codes");
  Add(m, 0, an, "Common rules applied (" + std::to_string(nd.size()) + " N/D)"); return true;
}
bool ApplySpecific(RuleBook &b, const std::string &an, const SpecRule &r, Msgs &m)
{
  Area *a = FindArea(b, an); if (!a) { Add(m, 2, an, "Area not found"); return false; }
  if (r.spec.empty() || r.systems.empty()) { Add(m, 2, an, "Specific rule needs a spec and at least one System Code"); return false; }
  if (!CheckNdTypes(b, *a, r.ndType, "Specific " + r.spec, m)) return false;
  for (auto &x : a->specific) if (x.spec == r.spec) { x = r; Add(m, 0, an, "Specific rule " + r.spec + " replaced"); return true; }
  a->specific.push_back(r); Add(m, 0, an, "Specific rule " + r.spec + " added"); return true;
}

// ---------------- Support Type & Size (p15) ----------------
static bool CheckTypeSize(const Area &a, const TypeSize &ts, bool tray, Msgs &m)
{
  bool ok = true; double last = 0;
  if (ts.mainType.empty()) { Add(m, 2, a.name, "Type&Size: main type missing"); return false; }
  if (ts.buckets.empty()) { Add(m, 2, a.name, "Type&Size " + ts.mainType + ": no Max Height"); return false; }
  for (auto &bk : ts.buckets) {
    if (bk.maxH <= last) { Add(m, 2, a.name, "Type&Size " + ts.mainType + ": Max Height " + std::to_string((int)bk.maxH) + " overlaps or is not ascending"); ok = false; }
    last = bk.maxH;
    if (!tray) for (int nd : StandardBores(a.minBore, a.maxBore))
      if (!bk.rows.count(nd)) Add(m, 1, a.name, "Type&Size " + ts.mainType + " H≤" + std::to_string((int)bk.maxH) + ": no row for N/D " + std::to_string(nd) + " (rule miss at modeling)");
  }
  return ok;
}
bool ApplyTypeSize(RuleBook &b, const std::string &an, const TypeSize &ts, Msgs &m, bool tray)
{
  Area *a = FindArea(b, an); if (!a) { Add(m, 2, an, "Area not found"); return false; }
  if (!CheckTypeSize(*a, ts, tray, m)) return false;
  (tray ? a->trayTypeSize : a->typeSize)[ts.mainType] = ts;
  Add(m, 0, an, std::string(tray ? "Tray " : "") + "Type&Size " + ts.mainType + " applied"); return true;
}

int Validate(const RuleBook &b, Msgs &m)
{
  int err = 0; size_t start = m.size();
  std::set<std::string> names;
  for (auto &a : b.areas) {
    if (!names.insert(a.name).second) Add(m, 2, a.name, "duplicate area name");
    if (a.minBore <= 0 || a.minBore > a.maxBore) Add(m, 2, a.name, "Min/Max Bore invalid");
    for (auto &c : a.ancSel) if (!FindAnc(b, c)) Add(m, 2, a.name, "selected ancillary " + c + " not in catalogue");
    CheckNdTypes(b, a, a.commonType, "Common", m);
    std::set<std::string> specSeen;
    for (auto &r : a.specific) {
      if (!specSeen.insert(r.spec).second) Add(m, 2, a.name, "spec " + r.spec + " has two Specific rules");
      CheckNdTypes(b, a, r.ndType, "Specific " + r.spec, m);
    }
    if (a.commonSpecs.empty() && a.specific.empty()) Add(m, 1, a.name, "no Common spec and no Specific rule: every pipe will be a rule miss");
    for (auto &n : StandardBores(a.minBore, a.maxBore)) if (!a.commonSpecs.empty() && !a.commonType.count(n)) Add(m, 1, a.name, "Common: no ancillary type for N/D " + std::to_string(n));
    if (a.typeSize.empty()) Add(m, 1, a.name, "no Support Type & Size table");
    for (auto &kv : a.typeSize) CheckTypeSize(a, kv.second, false, m);
    for (auto &kv : a.trayTypeSize) CheckTypeSize(a, kv.second, true, m);
    for (auto &p : a.spanProfiles) if (!FindProfile(b, p)) Add(m, 1, a.name, "span profile " + p + " not in the profile list");
    for (auto &p : a.legProfiles) if (!FindProfile(b, p)) Add(m, 1, a.name, "leg profile " + p + " not in the profile list");
    for (auto &kv : a.typeSize) for (auto &bk : kv.second.buckets) for (auto &r : bk.rows) {
      if (!IsUnset(r.second.span) && !a.spanProfiles.empty() && !Has(a.spanProfiles, r.second.span)) Add(m, 1, a.name, "Type&Size " + kv.first + " N/D " + std::to_string(r.first) + ": span " + r.second.span + " not in Profile Selection");
      if (!IsUnset(r.second.leg) && !a.legProfiles.empty() && !Has(a.legProfiles, r.second.leg)) Add(m, 1, a.name, "Type&Size " + kv.first + " N/D " + std::to_string(r.first) + ": leg " + r.second.leg + " not in Profile Selection");
    }
    for (auto &kv : a.trayAnc) if (!Has(a.ancSel, kv.second)) Add(m, 2, a.name, "tray clamp " + kv.second + " not in the Ancillary Selection");
  }
  for (size_t i = start; i < m.size(); ++i) if (m[i].level == 2) ++err;
  return err;
}

// ---------------- Resolve (OUT-224 p16) ----------------
static const HeightBucket *Bucket(const TypeSize &ts, double h)
{
  for (auto &b : ts.buckets) if (h <= b.maxH + 1e-6) return &b;
  return nullptr;
}
Decision Resolve(const RuleBook &b, const Query &q)
{
  Decision d;
  const Area *a = FindArea(b, q.area);
  if (!a) { d.why.push_back("area '" + q.area + "' not defined"); return d; }
  std::string code;
  const TypeSize *ts = nullptr;
  int key = 0;
  if (q.kind == RUN_PIPE) {
    if (q.nd < a->minBore || q.nd > a->maxBore) { d.why.push_back("N/D " + std::to_string(q.nd) + " outside area bore " + std::to_string(a->minBore) + "-" + std::to_string(a->maxBore)); return d; }
    const SpecRule *sr = nullptr;
    for (auto &r : a->specific) if (r.spec == q.spec && r.systems.count(q.system)) sr = &r;
    const std::map<int, std::string> *nd = nullptr;
    if (sr) { nd = &sr->ndType; d.source = "SPECIFIC:" + sr->spec; }
    else if (Has(a->commonSpecs, q.spec) || Has(a->commonSpecs, "*")) { nd = &a->commonType; d.source = "COMMON"; }
    else { d.why.push_back("spec " + q.spec + " (system " + q.system + ") is neither Common nor Specific in area " + a->name); return d; }
    auto it = nd->find(q.nd);
    if (it == nd->end() || IsUnset(it->second)) { d.why.push_back("no ancillary type for N/D " + std::to_string(q.nd) + " (" + d.source + ")"); return d; }
    code = it->second;
    auto t = a->typeSize.find(q.mainType);
    if (t == a->typeSize.end()) { d.why.push_back("main type " + q.mainType + " has no Support Type & Size table in " + a->name); return d; }
    ts = &t->second; key = q.nd;
    auto sp = a->slidingPad.find(q.spec); if (sp != a->slidingPad.end()) d.slidingPad = sp->second;
  } else {
    auto it = a->trayAnc.lower_bound((int)std::ceil(q.width - 1e-6));
    if (it == a->trayAnc.end()) { d.why.push_back("tray width " + std::to_string((int)q.width) + " larger than every tray clamp rule"); return d; }
    code = it->second; d.source = "TRAY";
    auto t = a->trayTypeSize.find(q.mainType);
    if (t == a->trayTypeSize.end()) { d.why.push_back("main type " + q.mainType + " has no tray Type & Size table in " + a->name); return d; }
    ts = &t->second; key = it->first;
  }
  if (!std::count(a->ancSel.begin(), a->ancSel.end(), code)) { d.why.push_back(code + " not in the Ancillary Selection of " + a->name); return d; }
  const Ancillary *an = FindAnc(b, code);
  if (!an) { d.why.push_back(code + " not in the ancillary catalogue"); return d; }
  d.anc = *an;
  const HeightBucket *bk = Bucket(*ts, q.height);
  if (!bk) { d.why.push_back("height " + std::to_string((int)std::lround(q.height)) + " above the last Max Height " + std::to_string((int)ts->buckets.back().maxH) + " (" + q.mainType + ")"); return d; }
  const TSRow *row = nullptr;
  if (q.kind == RUN_PIPE) { auto r = bk->rows.find(key); if (r != bk->rows.end()) row = &r->second; }
  else { auto r = bk->rows.lower_bound(key); if (r != bk->rows.end()) { row = &r->second; key = r->first; } }
  if (!row) { d.why.push_back("Type&Size " + q.mainType + " H≤" + std::to_string((int)bk->maxH) + ": no row for " + std::to_string(key)); return d; }
  if (IsUnset(row->subtype) || IsUnset(row->span)) { d.why.push_back("Type&Size " + q.mainType + " H≤" + std::to_string((int)bk->maxH) + " row " + std::to_string(key) + " is Unset"); return d; }
  bool needsLeg = q.mainType != "N" && q.mainType != "O";
  if (needsLeg && IsUnset(row->leg)) { d.why.push_back("Type&Size " + q.mainType + " row " + std::to_string(key) + ": leg profile Unset"); return d; }
  d.subtype = row->subtype; d.span = row->span; d.leg = row->leg; d.pad = IsUnset(row->pad) ? "" : row->pad;
  d.profileSpec = bk->profileSpec; d.material = bk->material; d.bucketMaxH = bk->maxH; d.rowKey = key;
  d.ok = true;
  return d;
}

std::string MsgsText(const Msgs &m)
{
  std::ostringstream o;
  for (auto &x : m) o << (x.level == 2 ? "ERROR " : x.level == 1 ? "WARN  " : "INFO  ") << (x.area.empty() ? "" : "[" + x.area + "] ") << x.text << "\n";
  return o.str();
}

} // namespace HWOSRL
