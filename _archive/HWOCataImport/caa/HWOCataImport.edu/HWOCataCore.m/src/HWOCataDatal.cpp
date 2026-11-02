// =====================================================================
// HWOCataDatal.cpp — DATAL block reader + Python-compatible text helpers
//   port of paragon.py parse_datal / para_values (v02)
// =====================================================================
#include "HWOCataCore.h"
#include "HWOCataInternal.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

namespace HWOCata {

// ------------------------------------------------------------------ Python str helpers (latin-1 text)
bool PyIsSpace(unsigned char c)
{
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 0x0b || c == 0x0c ||
         (c >= 0x1c && c <= 0x1f) || c == 0x85 || c == 0xa0;
}
bool PyIsWord(unsigned char c)          // re \w on a latin-1 str
{
  if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') return true;
  if (c == 0xaa || c == 0xb5 || c == 0xba || c == 0xb2 || c == 0xb3 || c == 0xb9 || c == 0xbc || c == 0xbd || c == 0xbe) return true;
  if (c >= 0xc0 && c != 0xd7 && c != 0xf7) return true;
  return false;
}
std::string PyStrip(const std::string &s)
{
  size_t a = 0, b = s.size();
  while (a < b && PyIsSpace((unsigned char)s[a])) a++;
  while (b > a && PyIsSpace((unsigned char)s[b - 1])) b--;
  return s.substr(a, b - a);
}
std::string PyRstrip(const std::string &s)
{
  size_t b = s.size();
  while (b > 0 && PyIsSpace((unsigned char)s[b - 1])) b--;
  return s.substr(0, b);
}
std::string PyStripChars(const std::string &s, char c)
{
  size_t a = 0, b = s.size();
  while (a < b && s[a] == c) a++;
  while (b > a && s[b - 1] == c) b--;
  return s.substr(a, b - a);
}
std::vector<std::string> PySplit(const std::string &s)
{
  std::vector<std::string> out; size_t i = 0;
  while (i < s.size())
  {
    while (i < s.size() && PyIsSpace((unsigned char)s[i])) i++;
    if (i >= s.size()) break;
    size_t j = i;
    while (j < s.size() && !PyIsSpace((unsigned char)s[j])) j++;
    out.push_back(s.substr(i, j - i)); i = j;
  }
  return out;
}
bool StartsWith(const std::string &s, const char *p) { return s.compare(0, strlen(p), p) == 0; }
bool EndsWith(const std::string &s, const char *p) { size_t n = strlen(p); return s.size() >= n && s.compare(s.size() - n, n, p) == 0; }
std::string Upper(const std::string &s) { std::string r(s); for (size_t i = 0; i < r.size(); i++) if (r[i] >= 'a' && r[i] <= 'z') r[i] = (char)(r[i] - 32); return r; }
std::string Lower(const std::string &s) { std::string r(s); for (size_t i = 0; i < r.size(); i++) if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] + 32); return r; }

// Python float(str): decimal / inf / nan only (no hex)
bool PyFloat(const std::string &in, double &out)
{
  std::string s = PyStrip(in);
  if (s.empty()) return false;
  size_t i = 0;
  if (s[i] == '+' || s[i] == '-') i++;
  std::string rest = Lower(s.substr(i));
  if (rest == "inf" || rest == "infinity" || rest == "nan") { out = strtod(s.c_str(), NULL); return true; }
  size_t j = i; bool dig = false;
  while (j < s.size() && isdigit((unsigned char)s[j])) { j++; dig = true; }
  if (j < s.size() && s[j] == '.') { j++; while (j < s.size() && isdigit((unsigned char)s[j])) { j++; dig = true; } }
  if (!dig) return false;
  if (j < s.size() && (s[j] == 'e' || s[j] == 'E'))
  {
    size_t k = j + 1;
    if (k < s.size() && (s[k] == '+' || s[k] == '-')) k++;
    size_t k0 = k;
    while (k < s.size() && isdigit((unsigned char)s[k])) k++;
    if (k == k0) return false;
    j = k;
  }
  if (j != s.size()) return false;
  out = strtod(s.c_str(), NULL);
  return true;
}

std::string PyG10(double v)
{
  if (std::isnan(v)) return "nan";
  if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
  char b[64]; snprintf(b, sizeof b, "%.10g", v); return b;
}
std::string PyF(double v, int prec)
{
  char b[400]; snprintf(b, sizeof b, "%.*f", prec, v);
  std::string s(b);
  if (s[0] == '-') { bool zero = true; for (size_t i = 1; i < s.size(); i++) if (s[i] != '0' && s[i] != '.') zero = false; if (zero) s = s.substr(1); }
  return s;
}
std::string PyRepr(double v)
{
  if (std::isnan(v)) return "nan";
  if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
  if (v == 0) return std::signbit(v) ? "-0.0" : "0.0";
  char b[64]; int prec = 1;
  for (; prec <= 17; prec++) { snprintf(b, sizeof b, "%.*e", prec - 1, v); if (strtod(b, NULL) == v) break; }
  // b = [-]d.ddde[+-]XX
  std::string s(b); bool neg = s[0] == '-'; if (neg) s = s.substr(1);
  size_t e = s.find('e'); int exp = atoi(s.c_str() + e + 1);
  std::string digits; for (size_t i = 0; i < e; i++) if (s[i] != '.') digits += s[i];
  while (digits.size() > 1 && digits[digits.size() - 1] == '0') digits.erase(digits.size() - 1);
  std::string out;
  if (exp >= -5 + 1 && exp < 16)        // python: repr uses fixed when -4 <= exp < 16
  {
    if (exp >= 0)
    {
      std::string ip = digits.size() > (size_t)exp + 1 ? digits.substr(0, exp + 1) : digits + std::string(exp + 1 - digits.size(), '0');
      std::string fp = digits.size() > (size_t)exp + 1 ? digits.substr(exp + 1) : "0";
      out = ip + "." + fp;
    }
    else out = "0." + std::string(-exp - 1, '0') + digits;
  }
  else
  {
    out = digits.substr(0, 1); if (digits.size() > 1) out += "." + digits.substr(1);
    char eb[16]; snprintf(eb, sizeof eb, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp); out += eb;
  }
  return (neg ? "-" : "") + out;
}
std::string PyReprStr(const std::string &s)
{
  bool hasS = s.find('\'') != std::string::npos, hasD = s.find('"') != std::string::npos;
  char q = (hasS && !hasD) ? '"' : '\'';
  std::string out(1, q);
  for (size_t i = 0; i < s.size(); i++)
  {
    unsigned char c = (unsigned char)s[i];
    if (c == '\\') out += "\\\\";
    else if (c == (unsigned char)q) { out += '\\'; out += (char)c; }
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else if (c < 0x20 || c == 0x7f || (c >= 0x80 && c <= 0xa0) || c == 0xad) { char b[8]; snprintf(b, sizeof b, "\\x%02x", c); out += b; }
    else out += (char)c;
  }
  out += q;
  return out;
}
std::string Utf8FromLatin1(const std::string &s)
{
  std::string o; o.reserve(s.size());
  for (size_t i = 0; i < s.size(); i++)
  {
    unsigned char c = (unsigned char)s[i];
    if (c < 0x80) o += (char)c; else { o += (char)(0xc0 | (c >> 6)); o += (char)(0x80 | (c & 0x3f)); }
  }
  return o;
}

// ------------------------------------------------------------------ Node
const std::string *Node::get(const std::string &k) const
{
  const std::string *r = NULL;
  for (size_t i = 0; i < attrs.size(); i++) if (attrs[i].first == k) r = &attrs[i].second;
  return r;
}

static bool MatchNew(const std::string &l, std::string &type, std::string &name)
{
  if (!StartsWith(l, "NEW ")) return false;
  size_t i = 4, j = i;
  while (j < l.size() && PyIsWord((unsigned char)l[j])) j++;
  if (j == i) return false;
  type = l.substr(i, j - i); name.clear();
  size_t k = j; while (k < l.size() && PyIsSpace((unsigned char)l[k])) k++;
  if (k < l.size() && l[k] == '/')
  {
    size_t m = k + 1; while (m < l.size() && !PyIsSpace((unsigned char)l[m])) m++;
    if (m > k + 1) { name = l.substr(k, m - k); k = m; }
  }
  while (k < l.size() && PyIsSpace((unsigned char)l[k])) k++;
  return k == l.size();
}
static bool MatchOld(const std::string &l, std::string &name)
{
  if (!StartsWith(l, "OLD ")) return false;
  size_t i = 4, j = i;
  while (j < l.size() && PyIsWord((unsigned char)l[j])) j++;
  if (j == i) return false;
  size_t k = j; while (k < l.size() && PyIsSpace((unsigned char)l[k])) k++;
  if (k == j || k >= l.size() || l[k] != '/') return false;
  size_t m = k + 1; while (m < l.size() && !PyIsSpace((unsigned char)l[m])) m++;
  if (m == k + 1) return false;
  name = l.substr(k, m - k);
  return true;
}
static int CountCh(const std::string &s, char c) { int n = 0; for (size_t i = 0; i < s.size(); i++) if (s[i] == c) n++; return n; }

bool ParseDatal(const std::string &path, std::vector<NodeP> &oNodes, OldMap &ioOld, std::vector<std::string> &ioOldOrder)
{
  std::ifstream f(path.c_str(), std::ios::binary);
  if (!f) return false;
  std::stringstream ss; ss << f.rdbuf();
  std::string text = ss.str(), clean; clean.reserve(text.size());
  for (size_t i = 0; i < text.size(); i++) if (text[i] != '\r') clean += text[i];
  std::vector<std::string> lines; size_t a = 0;
  for (;;) { size_t b = clean.find('\n', a); if (b == std::string::npos) { lines.push_back(clean.substr(a)); break; } lines.push_back(clean.substr(a, b - a)); a = b + 1; }

  NodeP root(new Node()); root->type = "ROOT"; root->file = path;
  std::vector<NodeP> stack(1, root);
  OldMap local; std::vector<std::string> localOrder;
  std::vector<std::pair<std::string, std::string> > *curOld = NULL;
  size_t i = 0;
  while (i < lines.size())
  {
    std::string l = PyStrip(lines[i]); i++;
    if (l.empty() || StartsWith(l, "INPUT ")) continue;
    std::string t, n;
    if (MatchNew(l, t, n))
    {
      NodeP nd(new Node()); nd->type = t; nd->name = n; nd->file = path;
      stack.back()->kids.push_back(nd); stack.push_back(nd); curOld = NULL; continue;
    }
    if (MatchOld(l, n))
    {
      if (!local.count(n)) localOrder.push_back(n);
      curOld = &local[n]; continue;
    }
    if (l == "END") { if (stack.size() > 1) stack.pop_back(); continue; }
    while ((EndsWith(l, "$") || CountCh(l, '(') > CountCh(l, ')')) && i < lines.size())
    {
      std::string nxt = PyStrip(lines[i]); i++;
      l = (EndsWith(l, "$") ? PyRstrip(l.substr(0, l.size() - 1)) : l) + " " + nxt;
    }
    size_t sp = l.find(' ');
    std::string k = sp == std::string::npos ? l : l.substr(0, sp);
    std::string v = sp == std::string::npos ? std::string() : PyStrip(l.substr(sp + 1));
    if (curOld && stack.size() == 1)
    {
      bool done = false;
      for (size_t q = 0; q < curOld->size(); q++) if ((*curOld)[q].first == k) { (*curOld)[q].second = v; done = true; }
      if (!done) curOld->push_back(std::make_pair(k, v));
    }
    else stack.back()->attrs.push_back(std::make_pair(k, v));
  }
  for (size_t q = 0; q < root->kids.size(); q++) oNodes.push_back(root->kids[q]);
  for (size_t q = 0; q < localOrder.size(); q++)
  {
    if (!ioOld.count(localOrder[q])) ioOldOrder.push_back(localOrder[q]);
    ioOld[localOrder[q]] = local[localOrder[q]];                       // dict.update: replaced as a whole
  }
  return true;
}

bool LoadFiles(const std::vector<std::string> &paths, Catalogue &oCat)
{
  bool ok = true;
  for (size_t i = 0; i < paths.size(); i++) ok = ParseDatal(paths[i], oCat.nodes, oCat.old, oCat.oldOrder) && ok;
  return ok;
}

Para ParaValues(const std::string &text)
{
  Para out; std::vector<std::string> toks = PySplit(text);
  for (size_t i = 0; i < toks.size(); i++)
  {
    std::string t = toks[i]; if (EndsWith(t, "mm")) t = t.substr(0, t.size() - 2);
    double d;
    if (PyFloat(t, d)) out.push_back(Val::Num(d)); else out.push_back(Val::Str(PyStripChars(toks[i], '\'')));
  }
  return out;
}

} // namespace HWOCata
