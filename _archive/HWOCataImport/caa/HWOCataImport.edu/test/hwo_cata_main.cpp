// hwo_cata — console driver of HWOCataCore (no CAA)
//   hwo_cata <DATAL file|folder> [--plan out.plan] [--build out.build] [--one <category> <component>]
#include "HWOCataCore.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <string>
#include <vector>

static void Walk(const std::string &d, std::vector<std::string> &out)
{
  DIR *dp = opendir(d.c_str()); if (!dp) return;
  struct dirent *e;
  while ((e = readdir(dp)))
  {
    std::string n = e->d_name; if (n == "." || n == "..") continue;
    std::string p = d + "/" + n; struct stat st;
    if (stat(p.c_str(), &st) != 0) continue;
    if (S_ISDIR(st.st_mode)) Walk(p, out);
    else { std::string l = n; for (size_t i = 0; i < l.size(); i++) l[i] = (char)tolower(l[i]); if (l.size() > 4 && l.compare(l.size() - 4, 4, ".txt") == 0) out.push_back(p); }
  }
  closedir(dp);
}
static bool Write(const char *path, const std::string &s) { FILE *f = fopen(path, "wb"); if (!f) return false; fwrite(s.data(), 1, s.size(), f); fclose(f); return true; }

int main(int argc, char **argv)
{
  if (argc < 2) { fprintf(stderr, "usage: hwo_cata <file|folder> [--plan out] [--build out] [--one cat comp]\n"); return 2; }
  std::string src = argv[1]; std::vector<std::string> paths; struct stat st;
  if (stat(src.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) Walk(src, paths); else paths.push_back(src);
  std::sort(paths.begin(), paths.end());
  HWOCata::Catalogue cat;
  if (!HWOCata::LoadFiles(paths, cat)) fprintf(stderr, "warning: some files could not be read\n");
  for (int i = 2; i < argc; i++)
  {
    if (!strcmp(argv[i], "--plan") && i + 1 < argc)
    {
      std::vector<HWOCata::Component> comps; HWOCata::PlanAll(cat, comps);
      Write(argv[++i], HWOCata::DumpPlan(comps));
      size_t err = 0; for (size_t k = 0; k < comps.size(); k++) if (!comps[k].errors.empty()) err++;
      printf("plan: components %zu  with errors %zu\n", comps.size(), err);
    }
    else if (!strcmp(argv[i], "--build") && i + 1 < argc)
    {
      std::vector<HWOCata::BuildRow> rows; HWOCata::BuildAll(cat, rows);
      Write(argv[++i], HWOCata::DumpBuild(rows));
      size_t err = 0, vars = 0; for (size_t k = 0; k < rows.size(); k++) { if (rows[k].nErrors) err++; for (size_t q = 0; q < rows[k].lines.size(); q++) if (!rows[k].lines[q].compare(0, 4, "VAR ")) vars++; }
      printf("build: components %zu  with errors %zu  formulas %zu\n", rows.size(), err, vars);
    }
    else if (!strcmp(argv[i], "--one") && i + 2 < argc)
    {
      HWOCata::BuildRow r;
      if (!HWOCata::BuildOne(cat, argv[i + 1], argv[i + 2], r)) { fprintf(stderr, "not found\n"); return 1; }
      for (size_t q = 0; q < r.lines.size(); q++) printf("%s\n", r.lines[q].c_str());
      i += 2;
    }
  }
  return 0;
}
