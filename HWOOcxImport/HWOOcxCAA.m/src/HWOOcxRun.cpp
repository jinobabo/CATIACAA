// HWOOcxRun.cpp - see HWOOcxRun.h
#include "HWOOcxRun.h"
#include "HWOOcxReader.h"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#endif

namespace hwo { namespace ocx {

#ifdef _WIN32
static std::wstring Wide(const std::string& u)
{
    if (u.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), (int)u.size(), NULL, 0);
    std::wstring w(n, L'\0'); MultiByteToWideChar(CP_UTF8, 0, u.c_str(), (int)u.size(), &w[0], n); return w;
}
static std::string Utf8(const std::wstring& w)
{
    if (w.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
    std::string u(n, '\0'); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &u[0], n, NULL, NULL); return u;
}
static std::string Env(const wchar_t* k) { const wchar_t* v = _wgetenv(k); return v && *v ? Utf8(v) : std::string(); }
static void MakeDir(const std::string& d) { CreateDirectoryW(Wide(d).c_str(), NULL); }
#define HWO_OPEN(stream, path, mode) stream.open(Wide(path).c_str(), mode)      /* MSVC: fstream(const wchar_t*) */
static const char kSep = '\\';
static std::string EnvA(const char* k) { std::wstring w(k, k + strlen(k)); return Env(w.c_str()); }
#else
static std::string EnvA(const char* k) { const char* v = std::getenv(k); return v && *v ? std::string(v) : std::string(); }
static void MakeDir(const std::string& d) { mkdir(d.c_str(), 0755); }
#define HWO_OPEN(stream, path, mode) stream.open(path.c_str(), mode)
static const char kSep = '/';
#endif

static std::string Join(const std::string& d, const std::string& f)
{
    if (d.empty()) return f;
    char e = d[d.size() - 1];
    return d + ((e == '\\' || e == '/') ? "" : std::string(1, kSep)) + f;
}

std::string WorkDir()
{
    std::string d = EnvA("HWO_OCX_WORKDIR");
    if (d.empty()) {
        std::string t = EnvA("TEMP");
        if (t.empty()) t = EnvA("TMP");
        if (t.empty()) t = ".";
        d = Join(t, "HWO_OCX");
    }
    MakeDir(d); return d;
}
bool ReadUtf8File(const std::string& p, std::string& out)
{
    std::ifstream f; HWO_OPEN(f, p, std::ios::binary); if (!f) return false;
    std::stringstream s; s << f.rdbuf(); out = s.str(); return true;
}
bool WriteUtf8File(const std::string& p, const std::string& c)
{
    std::ofstream f; HWO_OPEN(f, p, std::ios::binary | std::ios::trunc); if (!f) return false;
    f.write(c.data(), (std::streamsize)c.size()); return (bool)f;
}
std::string FileStem(const std::string& p)
{
    size_t s = p.find_last_of("\\/"); std::string n = s == std::string::npos ? p : p.substr(s + 1);
    size_t d = n.find_last_of('.'); if (d != std::string::npos && d > 0) n = n.substr(0, d);
    return n.empty() ? std::string("ocx") : n;
}

bool RunCheck(const std::string& path, RunOutput& o, const std::string& outDir)
{
    o = RunOutput();
    o.model.path = path;
    // options
    std::string cfg = EnvA("HWO_OCX_CONFIG"), txt;
    if (!cfg.empty() && ReadUtf8File(Join(cfg, "hwo_ocx_options.txt"), txt)) { o.optionsFile = Join(cfg, "hwo_ocx_options.txt"); LoadOptions(txt, o.opt, o.optionsErr); }
    // read
    bool ok;
    { std::ifstream f; HWO_OPEN(f, path, std::ios::binary);
      if (!f) { o.model.parseError = "파일을 열 수 없습니다: " + path; ok = false; }
      else ok = ReadOcx(f, o.model); }
    o.result = CheckModel(o.model, o.opt);
    // files
    o.outDir = outDir.empty() ? WorkDir() : outDir; o.stem = FileStem(path);
    o.report = ReportText(o.model, o.result, o.opt);
    if (!o.optionsFile.empty()) o.report += "\n옵션 파일: " + o.optionsFile + (o.optionsErr.empty() ? "" : " (" + o.optionsErr + ")") + "\n";
    std::string base = Join(o.outDir, o.stem);
    struct { const char* suffix; std::string text; } F[] = {
        { "_check_report.txt", "\xEF\xBB\xBF" + o.report },
        { "_objects.csv", ObjectsCsv(o.model, o.result) },
        { "_issues.csv", IssuesCsv(o.model, o.result) },
        { "_panels.csv", PanelsCsv(o.model, o.result) } };
    for (size_t i = 0; i < sizeof F / sizeof F[0]; i++) {
        if (o.result.fatal && i > 0) break;                                  // nothing to list
        std::string p = base + F[i].suffix;
        if (WriteUtf8File(p, F[i].text)) o.files.push_back(p); else o.writeErr += "쓰기 실패: " + p + "\n";
    }
    return ok && !o.result.fatal;
}

} }
