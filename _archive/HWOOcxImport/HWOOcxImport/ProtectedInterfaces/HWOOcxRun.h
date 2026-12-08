// HWOOcxRun.h - one call = read + check + write report files. Shared by the CAA command and the CLI (test/ocx_check).
//   Paths are UTF-8. On Windows files are opened through wide-char APIs, so Korean folder names (예: Source\의장) work.
//   Options : %HWO_OCX_CONFIG%\hwo_ocx_options.txt (if present)
//   Output  : %HWO_OCX_WORKDIR% (else %TEMP%\HWO_OCX) \ <file stem>_check_report.txt / _objects.csv / _issues.csv / _panels.csv
#ifndef HWOOcxRun_H
#define HWOOcxRun_H
#include "HWOOcxModel.h"
#include "HWOOcxCheck.h"
#include <string>
#include <vector>

namespace hwo { namespace ocx {

struct RunOutput {
    OcxModel model;
    CheckOptions opt;
    CheckResult result;
    std::string optionsFile, optionsErr;      // options file used ("" = defaults)
    std::string outDir, stem, report;         // report = text of _check_report.txt
    std::vector<std::string> files;           // written files (UTF-8 paths)
    std::string writeErr;
};

// iOutDir empty -> WorkDir(). Returns false when the file cannot be read as OCX (report / files are still written).
bool RunCheck(const std::string& iUtf8Path, RunOutput& out, const std::string& iOutDir = std::string());

std::string WorkDir();                                            // created if missing
bool ReadUtf8File(const std::string& utf8Path, std::string& out);
bool WriteUtf8File(const std::string& utf8Path, const std::string& content);
std::string FileStem(const std::string& utf8Path);                // "C:\a\H2597_A-OCX.doc" -> "H2597_A-OCX"

} }
#endif
