// =====================================================================
// HWOCataFolder.h  (HWO Catalogue Migration v04) — "open a DATAL directory"
//
//   directory (+ sub-folders)  ->  DATAL candidates (*.txt *.datal *.dat *.mac)
//                              ->  kind of each file (Paragon catalogue / referenced sets / spec / design / other)
//                              ->  one Catalogue from every catalogue + sets file (cross-file PTRE/GMRE/DTRE resolve)
//                              ->  category list for the selection dialog and the folder report
//
// CAA-independent: the directory listing is supplied by the caller (CATLib in the CAA command,
// dirent in the console test) through ListDirFn, so the filtering / ordering rules live here once.
// Same rules as the browser demo v04 (DATAL 열기 → Directory 선택).
// =====================================================================
#ifndef HWOCataFolder_H
#define HWOCataFolder_H

#include "HWOCataCore.h"
#include <string>
#include <vector>

namespace HWOCata {

enum DatalKind { KIND_CATALOGUE, KIND_SETS, KIND_SPEC, KIND_DESIGN, KIND_OTHER, KIND_UNREADABLE, KIND_SKIPPED };

struct DirEntry { std::string name; bool isDir; };
// list the entries of one directory (no "." / ".."); return false if the directory cannot be opened
typedef bool (*ListDirFn)(const std::string &iDir, std::vector<DirEntry> &oEntries);

struct FolderFile {
  std::string path;          // full path (as passed to ParseDatal)
  std::string rel;           // path relative to the chosen directory, '/' separated
  DatalKind kind;
  std::string why;           // reason when not loaded
  int categories, rows;      // after loading
  FolderFile() : kind(KIND_OTHER), categories(0), rows(0) {}
};

struct FolderOptions {
  bool recursive;            // include sub-folders (env HWO_CATA_SUBDIRS=0 switches it off)
  int maxDepth;              // safety limit for recursion
  FolderOptions() : recursive(true), maxDepth(12) {}
};

struct FolderLoad {
  std::string root;
  std::vector<FolderFile> files;           // every file seen, sorted by rel
  Catalogue cat;                           // catalogue + sets files only
  std::vector<CategoryInfo> cats;          // categories with at least one SCOMPONENT, sorted GTYP / file / name
  int nLoaded, nSkipped, nRows;
  FolderLoad() : nLoaded(0), nSkipped(0), nRows(0) {}
};

bool IsDatalName(const std::string &iName);                 // .txt .datal .dat .mac (case-insensitive)
DatalKind ClassifyDatal(const std::string &iPath);          // reads the file once (NEW CATEGORY / PTSET / SPEC / PIPE ...)
const char *KindText(DatalKind k);

// directory -> FolderLoad. Returns false when no Paragon catalogue category was found (oLoad.files still lists what was seen).
bool LoadFolder(const std::string &iRoot, ListDirFn iList, const FolderOptions &iOpt, FolderLoad &oLoad);
// same for an explicit file list (rel = file name); used by the single-file path and by tests
bool LoadFileList(const std::vector<std::string> &iPaths, FolderLoad &oLoad);

std::string CategoryLabel(const CategoryInfo &c);           // "FLAN | HSTD-PIPE-FLAN-BWD-B16.5-WN-RTJ.txt | /CATNAME (45)"
std::string FolderReport(const FolderLoad &iLoad);          // files read / skipped (+ reason) / categories
std::string JoinPath(const std::string &iDir, const std::string &iName);

} // namespace HWOCata
#endif
