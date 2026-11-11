// hwo_cata — console driver of HWOCataCore (no CAA)
//   hwo_cata <DATAL file|directory> [--scan] [--nosub] [--plan out.plan] [--build out.build] [--one <category> <component>]
//   v04: a directory is read the same way as the CATIA command "AVEVA catalogue -> native part" (HWOCataFolder):
//        sub-folders, *.txt *.datal *.dat *.mac, only Paragon catalogue / referenced-set files are loaded.
//   --scan prints the folder report (files read / skipped with reason / categories).
#include "HWOCataCore.h"
#include "HWOCataFolder.h"
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <string>
#include <vector>

static bool PosixList(const std::string &d, std::vector<HWOCata::DirEntry> &out)
{
  DIR *dp = opendir(d.c_str()); if (!dp) return false;
  struct dirent *e;
  while ((e = readdir(dp)))
  {
    std::string n = e->d_name; if (n == "." || n == "..") continue;
    struct stat st; HWOCata::DirEntry x; x.name = n;
    x.isDir = stat((d + "/" + n).c_str(), &st) == 0 && S_ISDIR(st.st_mode);
    out.push_back(x);
  }
  closedir(dp);
  return true;
}
static bool Write(const char *path, const std::string &s) { FILE *f = fopen(path, "wb"); if (!f) return false; fwrite(s.data(), 1, s.size(), f); fclose(f); return true; }

int main(int argc, char **argv)
{
  if (argc < 2) { fprintf(stderr, "usage: hwo_cata <file|directory> [--scan] [--nosub] [--plan out] [--build out] [--one cat comp]\n"); return 2; }
  std::string src = argv[1]; struct stat st;
  HWOCata::FolderOptions opt;
  for (int i = 2; i < argc; i++) if (!strcmp(argv[i], "--nosub")) opt.recursive = false;
  HWOCata::FolderLoad load;
  bool ok = (stat(src.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) ? HWOCata::LoadFolder(src, PosixList, opt, load)
                                                                 : HWOCata::LoadFileList(std::vector<std::string>(1, src), load);
  if (!ok) fprintf(stderr, "warning: no Paragon catalogue category found\n");
  const HWOCata::Catalogue &cat = load.cat;
  for (int i = 2; i < argc; i++)
  {
    if (!strcmp(argv[i], "--scan")) fputs(HWOCata::FolderReport(load).c_str(), stdout);
    else if (!strcmp(argv[i], "--plan") && i + 1 < argc)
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
