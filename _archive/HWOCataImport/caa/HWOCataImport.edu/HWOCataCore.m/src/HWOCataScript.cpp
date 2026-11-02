// =====================================================================
// HWOCataScript.cpp (v03) — BuildScript reader + helpers for the CAA builder
// =====================================================================
#include "HWOCataScript.h"
#include "HWOCataInternal.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace HWOCata {

const std::string *ScriptOp::get(const char *k) const
{
  for (size_t i = 0; i < kv.size(); i++) if (kv[i].first == k) return &kv[i].second;
  return NULL;
}

static std::vector<std::string> SplitSp(const std::string &s, size_t maxParts)
{
  std::vector<std::string> out; size_t a = 0;
  while (out.size() + 1 < maxParts)
  {
    size_t b = s.find(' ', a);
    if (b == std::string::npos) break;
    out.push_back(s.substr(a, b - a)); a = b + 1;
  }
  out.push_back(s.substr(a));
  return out;
}

bool ParseScript(const std::vector<std::string> &L, Script &o, std::string &err)
{
  o = Script();
  for (size_t i = 0; i < L.size(); i++)
  {
    const std::string &l = L[i];
    if (l.compare(0, 6, "BUILD ") == 0 || l == "END" || l.empty()) continue;
    if (l.compare(0, 5, "COMP ") == 0)
    {
      std::vector<std::string> w = SplitSp(l, 4);
      if (w.size() < 3) { err = "bad COMP line"; return false; }
      o.comp = w[1]; o.category = w[2]; o.gtyp = w.size() > 3 ? w[3] : std::string();
    }
    else if (l.compare(0, 6, "PARAM ") == 0)
    {
      std::vector<std::string> w = SplitSp(l, 4);
      if (w.size() < 4) { err = "bad PARAM line: " + l; return false; }
      ScriptParam p; p.name = w[1]; p.isString = w[2] == "STRING"; p.sval = w[3]; p.dval = p.isString ? 0 : strtod(w[3].c_str(), NULL);
      o.params.push_back(p);
    }
    else if (l.compare(0, 4, "VAR ") == 0)
    {
      std::vector<std::string> w = SplitSp(l, 5);
      if (w.size() < 5) { err = "bad VAR line: " + l; return false; }
      ScriptVar v; v.name = w[1]; v.kind = w[2].empty() ? 'F' : w[2][0]; v.value = strtod(w[3].c_str(), NULL); v.formula = w[4];
      o.vars.push_back(v);
    }
    else if (l.compare(0, 5, "AXIS ") == 0)
    {
      std::vector<std::string> w = SplitSp(l, 6);
      if (w.size() < 6 || w[1].size() < 2) { err = "bad AXIS line: " + l; return false; }
      ScriptAxis a; a.n = atoi(w[1].c_str() + 1); a.conn = w[2] == "-" ? std::string() : w[2]; a.bore = strtod(w[3].c_str(), NULL);
      std::vector<std::string> p = SplitList(w[4], ','), d = SplitList(w[5], ',');
      if (p.size() != 3 || d.size() != 3) { err = "bad AXIS vector: " + l; return false; }
      for (int k = 0; k < 3; k++) { a.pos[k] = p[k]; a.dir[k] = d[k]; }
      o.axes.push_back(a);
    }
    else if (l.compare(0, 3, "OP ") == 0)
    {
      std::vector<std::string> w = SplitSp(l, 5);
      if (w.size() < 4) { err = "bad OP line: " + l; return false; }
      ScriptOp op; op.kind = w[1]; op.id = w[2]; op.neg = w[3] == "1";
      if (w.size() > 4)
      {
        std::vector<std::string> kvs = SplitSp(w[4], 1000);
        for (size_t k = 0; k < kvs.size(); k++)
        {
          size_t e = kvs[k].find('=');
          if (e == std::string::npos) { err = "bad OP item: " + kvs[k]; return false; }
          op.kv.push_back(std::make_pair(kvs[k].substr(0, e), kvs[k].substr(e + 1)));
        }
      }
      o.ops.push_back(op);
    }
    else if (l.compare(0, 5, "SKIP ") == 0) o.skips.push_back(l.substr(5));
    else if (l.compare(0, 6, "ERROR ") == 0) o.errors.push_back(l.substr(6));
    else { err = "unknown line: " + l; return false; }
  }
  return true;
}

bool TokenNumber(const std::string &t, double &v)
{
  std::string s = t;
  if (s.size() >= 2 && s[0] == '(' && s[s.size() - 1] == ')') s = s.substr(1, s.size() - 2);
  if (s.empty()) return false;
  char *end = NULL; v = strtod(s.c_str(), &end);
  return end && *end == 0 && (isdigit((unsigned char)s[0]) || s[0] == '-' || s[0] == '.' || s[0] == '+');
}
std::vector<std::string> SplitList(const std::string &s, char sep)
{
  std::vector<std::string> out; std::string cur; int depth = 0;
  for (size_t i = 0; i < s.size(); i++)
  {
    char c = s[i];
    if (c == '(') depth++; else if (c == ')') depth--;
    if (c == sep && depth == 0) { out.push_back(cur); cur.clear(); } else cur += c;
  }
  out.push_back(cur);
  return out;
}
bool TokenValue(const Script &s, const std::string &tok, double &v)
{
  if (TokenNumber(tok, v)) return true;
  for (size_t i = 0; i < s.vars.size(); i++) if (s.vars[i].name == tok) { v = s.vars[i].value; return true; }
  for (size_t i = 0; i < s.params.size(); i++) if (s.params[i].name == tok && !s.params[i].isString) { v = s.params[i].dval; return true; }
  return false;
}

std::vector<std::string> FormulaInputs(const std::string &f)
{
  static const char *skip[] = { "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "sqrt", "abs", "min", "max", "int", "round",
                                "if", "then", "else", "true", "false", "mm", "deg", NULL };
  std::vector<std::string> out; std::set<std::string> seen;
  size_t i = 0;
  while (i < f.size())
  {
    unsigned char c = (unsigned char)f[i];
    if (isdigit(c) || c == '.')
    {
      while (i < f.size() && (isalnum((unsigned char)f[i]) || f[i] == '.' || f[i] == '_')) i++;      // number with unit / exponent
      continue;
    }
    if (isalpha(c) || c == '_')
    {
      size_t j = i; while (j < f.size() && (isalnum((unsigned char)f[j]) || f[j] == '_')) j++;
      std::string id = f.substr(i, j - i); i = j;
      bool isFn = false; for (int k = 0; skip[k]; k++) if (id == skip[k]) isFn = true;
      if (!isFn && !seen.count(id)) { seen.insert(id); out.push_back(id); }
      continue;
    }
    i++;
  }
  return out;
}
std::string RuleBody(const std::string &name, const std::string &f)
{
  // "if C then A else B"
  size_t t = f.find(" then "), e = f.rfind(" else ");
  if (f.compare(0, 3, "if ") != 0 || t == std::string::npos || e == std::string::npos || e < t) return name + " = " + f;
  std::string c = f.substr(3, t - 3), a = f.substr(t + 6, e - t - 6), b = f.substr(e + 6);
  return "if " + c + "\n{\n  " + name + " = " + a + "\n}\nelse\n{\n  " + name + " = " + b + "\n}";
}

std::string StructureKey(const BuildRow &r)
{
  std::string k;
  for (size_t i = 2; i < r.lines.size(); i++)
  {
    const std::string &l = r.lines[i];
    if (!l.compare(0, 6, "PARAM ") || !l.compare(0, 6, "ERROR ")) continue;
    if (!l.compare(0, 4, "VAR "))
    {
      std::vector<std::string> w = SplitSp(l, 5);
      if (w.size() == 5) { k += w[1] + " " + w[2] + " " + w[4] + "\n"; continue; }
    }
    if (!l.compare(0, 5, "AXIS "))
    {
      std::vector<std::string> w = SplitSp(l, 6);
      if (w.size() == 6) { k += "AXIS " + w[1] + " " + w[4] + " " + w[5] + "\n"; continue; }
    }
    k += l + "\n";
  }
  return k;
}

bool CategoryTable(const Catalogue &iCat, const std::string &iCategory, DesignTableData &o)
{
  std::vector<Cat> cats; std::map<std::string, NodeP> sp, sb;
  Categories(iCat, cats, sp, sb);
  for (size_t ci = 0; ci < cats.size(); ci++)
  {
    if (cats[ci].cat->name != iCategory) continue;
    o = DesignTableData(); o.nPara = 0;
    for (size_t r = 0; r < cats[ci].rows.size(); r++)
    {
      const Node &sc = *cats[ci].rows[r];
      const std::string *pa = sc.get("PARA");
      Para p = ParaValues(pa ? *pa : std::string());
      o.names.push_back(sc.name); o.paras.push_back(p); o.designs.push_back(DefaultDesign(cats[ci].texts, p));
      if ((int)p.size() > o.nPara) o.nPara = (int)p.size();
    }
    return true;
  }
  return false;
}

std::string DesignTableText(const DesignTableData &dt)
{
  std::string s = "PartNumber";
  for (int k = 1; k <= dt.nPara; k++) { char b[32]; snprintf(b, sizeof b, "\tPARA%d", k); s += b; }
  s += "\tANGL\tDDRADIUS\n";
  for (size_t r = 0; r < dt.names.size(); r++)
  {
    std::string n = dt.names[r]; if (!n.empty() && n[0] == '/') n = n.substr(1);
    s += n;
    for (int k = 0; k < dt.nPara; k++)
    {
      s += "\t";
      if (k < (int)dt.paras[r].size()) s += dt.paras[r][k].k == Val::STR ? dt.paras[r][k].s : PyG10(dt.paras[r][k].d);
    }
    s += "\t" + PyG10(dt.designs[r].angl) + "\t" + PyG10(dt.designs[r].radi) + "\n";
  }
  return s;
}

} // namespace HWOCata
