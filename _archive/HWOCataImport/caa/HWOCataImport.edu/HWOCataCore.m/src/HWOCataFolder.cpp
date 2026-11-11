// HWOCataFolder.cpp (v04) — see ProtectedInterfaces/HWOCataFolder.h
#include "HWOCataFolder.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>

namespace HWOCata {

static std::string Lower(std::string s) { for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]); return s; }
static bool EndsWithI(const std::string &s, const char *suf)
{ std::string l = Lower(s), x = suf; return l.size() >= x.size() && l.compare(l.size() - x.size(), x.size(), x) == 0; }
static std::string BaseName(const std::string &p) { size_t k = p.find_last_of("/\\"); return k == std::string::npos ? p : p.substr(k + 1); }

std::string JoinPath(const std::string &iDir, const std::string &iName)
{
  if (iDir.empty()) return iName;
  char last = iDir[iDir.size() - 1];
  if (last == '/' || last == '\\') return iDir + iName;
#ifdef _WIN32
  return iDir + "\\" + iName;
#else
  return iDir + "/" + iName;
#endif
}

bool IsDatalName(const std::string &n)
{ return EndsWithI(n, ".txt") || EndsWithI(n, ".datal") || EndsWithI(n, ".dat") || EndsWithI(n, ".mac"); }

const char *KindText(DatalKind k)
{
  switch (k) {
    case KIND_CATALOGUE: return "Paragon catalogue";
    case KIND_SETS: return "referenced sets (PTSET/GMSET/DTSET)";
    case KIND_SPEC: return "spec DATAL (not a catalogue)";
    case KIND_DESIGN: return "design DATAL (PIPE/BRANCH)";
    case KIND_UNREADABLE: return "cannot read";
    case KIND_SKIPPED: return "skipped";
    default: return "not an AVEVA catalogue";
  }
}

DatalKind ClassifyDatal(const std::string &iPath)
{
  std::ifstream f(iPath.c_str(), std::ios::binary);
  if (!f) return KIND_UNREADABLE;
  bool cat = false, sets = false, spec = false, design = false;
  std::string line;
  while (std::getline(f, line))
  {
    size_t a = line.find_first_not_of(" \t\r");
    if (a == std::string::npos || line.compare(a, 4, "NEW ") != 0) continue;
    size_t b = line.find_first_not_of(' ', a + 4), e = line.find_first_of(" \t\r/", b);
    if (b == std::string::npos) continue;
    std::string w = line.substr(b, e == std::string::npos ? std::string::npos : e - b);
    if (w == "CATEGORY") { cat = true; break; }
    if (w == "SCOMPONENT" || w == "PTSET" || w == "GMSET" || w == "DTSET") sets = true;
    else if (w == "SPEC" || w == "SPCOMPONENT") spec = true;
    else if (w == "PIPE" || w == "BRANCH" || w == "ZONE" || w == "SITE") design = true;
  }
  if (cat) return KIND_CATALOGUE;
  if (sets) return KIND_SETS;
  if (spec) return KIND_SPEC;
  if (design) return KIND_DESIGN;
  return KIND_OTHER;
}

static void Walk(const std::string &dir, const std::string &rel, int depth, ListDirFn list, const FolderOptions &opt, std::vector<FolderFile> &out)
{
  std::vector<DirEntry> es;
  if (!list(dir, es)) return;
  for (size_t i = 0; i < es.size(); i++)
  {
    if (es[i].name == "." || es[i].name == "..") continue;
    std::string p = JoinPath(dir, es[i].name), r = rel.empty() ? es[i].name : rel + "/" + es[i].name;
    if (es[i].isDir)
    {
      if (opt.recursive && depth < opt.maxDepth) Walk(p, r, depth + 1, list, opt, out);
      else if (!opt.recursive) { FolderFile ff; ff.path = p; ff.rel = r + "/"; ff.kind = KIND_SKIPPED; ff.why = "sub-folder (option off)"; out.push_back(ff); }
      continue;
    }
    FolderFile ff; ff.path = p; ff.rel = r;
    if (!IsDatalName(es[i].name)) { ff.kind = KIND_SKIPPED; ff.why = "file type"; }
    out.push_back(ff);
  }
}

static bool CatLess(const CategoryInfo &a, const CategoryInfo &b)
{
  if (a.gtyp != b.gtyp) return a.gtyp < b.gtyp;
  std::string fa = BaseName(a.file), fb = BaseName(b.file);
  if (fa != fb) return fa < fb;
  return a.name < b.name;
}
static bool RelLess(const FolderFile &a, const FolderFile &b) { return a.rel < b.rel; }

static bool Finish(FolderLoad &L)
{
  // classify, then load catalogue + sets files in rel order (same order as the console / Python: sorted paths)
  std::vector<std::string> paths;
  for (size_t i = 0; i < L.files.size(); i++)
  {
    FolderFile &f = L.files[i];
    if (f.kind == KIND_SKIPPED) { L.nSkipped++; continue; }
    f.kind = ClassifyDatal(f.path);
    if (f.kind == KIND_CATALOGUE || f.kind == KIND_SETS) paths.push_back(f.path);
    else { f.why = KindText(f.kind); L.nSkipped++; }
  }
  std::vector<std::string> sorted = paths; std::sort(sorted.begin(), sorted.end());
  if (!sorted.empty() && !LoadFiles(sorted, L.cat))
    for (size_t i = 0; i < L.files.size(); i++) if (L.files[i].kind == KIND_CATALOGUE || L.files[i].kind == KIND_SETS)
    { std::ifstream t(L.files[i].path.c_str()); if (!t) { L.files[i].kind = KIND_UNREADABLE; L.files[i].why = KindText(KIND_UNREADABLE); } }
  std::vector<CategoryInfo> all; ListCategories(L.cat, all);
  for (size_t i = 0; i < all.size(); i++) if (!all[i].rows.empty()) L.cats.push_back(all[i]);
  std::stable_sort(L.cats.begin(), L.cats.end(), CatLess);
  for (size_t i = 0; i < L.files.size(); i++)
  {
    FolderFile &f = L.files[i];
    if (f.kind != KIND_CATALOGUE && f.kind != KIND_SETS) continue;
    L.nLoaded++;
    for (size_t c = 0; c < L.cats.size(); c++) if (L.cats[c].file == f.path) { f.categories++; f.rows += (int)L.cats[c].rows.size(); }
    if (f.kind == KIND_CATALOGUE && !f.rows) f.why = "no SCOMPONENT";
  }
  for (size_t c = 0; c < L.cats.size(); c++) L.nRows += (int)L.cats[c].rows.size();
  return !L.cats.empty();
}

bool LoadFolder(const std::string &iRoot, ListDirFn iList, const FolderOptions &iOpt, FolderLoad &oLoad)
{
  oLoad = FolderLoad(); oLoad.root = iRoot;
  Walk(iRoot, "", 0, iList, iOpt, oLoad.files);
  std::sort(oLoad.files.begin(), oLoad.files.end(), RelLess);
  return Finish(oLoad);
}

bool LoadFileList(const std::vector<std::string> &iPaths, FolderLoad &oLoad)
{
  oLoad = FolderLoad();
  for (size_t i = 0; i < iPaths.size(); i++) { FolderFile f; f.path = iPaths[i]; f.rel = BaseName(iPaths[i]); oLoad.files.push_back(f); }
  return Finish(oLoad);
}

std::string CategoryLabel(const CategoryInfo &c)
{
  std::ostringstream o; o << (c.gtyp.empty() ? "?" : c.gtyp) << " | " << BaseName(c.file) << " | " << c.name << " (" << c.rows.size() << ")";
  return o.str();
}

std::string FolderReport(const FolderLoad &L)
{
  std::ostringstream o;
  o << "Directory: " << L.root << "\n";
  o << "Files: " << L.files.size() << "  read: " << L.nLoaded << "  skipped: " << L.nSkipped
    << "  categories: " << L.cats.size() << "  components: " << L.nRows << "\n";
  o << "\nRead\n";
  for (size_t i = 0; i < L.files.size(); i++)
  {
    const FolderFile &f = L.files[i];
    if (f.kind != KIND_CATALOGUE && f.kind != KIND_SETS) continue;
    o << "  " << f.rel << "  ";
    if (f.rows) o << f.categories << " categor" << (f.categories == 1 ? "y" : "ies") << ", " << f.rows << " components\n";
    else o << (f.kind == KIND_SETS ? "referenced sets" : f.why) << "\n";
  }
  bool any = false;
  for (size_t i = 0; i < L.files.size(); i++)
  {
    const FolderFile &f = L.files[i];
    if (f.kind == KIND_CATALOGUE || f.kind == KIND_SETS) continue;
    if (!any) { o << "\nSkipped\n"; any = true; }
    o << "  " << f.rel << "  (" << f.why << ")\n";
  }
  o << "\nCategories\n";
  for (size_t c = 0; c < L.cats.size(); c++) o << "  " << CategoryLabel(L.cats[c]) << "\n";
  return o.str();
}

} // namespace HWOCata
