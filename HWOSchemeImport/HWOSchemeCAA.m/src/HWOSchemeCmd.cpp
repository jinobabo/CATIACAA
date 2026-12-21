// HWOSchemeCmd.cpp - v02-R2026x (see header)
#include "HWOSchemeCmd.h"
#include "HWOSchBuilderCAA.h"
#include "HWOSchPlanner.h"
#include "CATDlgFile.h"
#include "CATDlgNotify.h"
#include "CATApplicationFrame.h"
#include "CATUnicodeString.h"
#include "CATString.h"
#include "CATCreateExternalObject.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

// v02-R2026x: CATImplementClass was missing (CATDeclareClass without implementation = link error; fixed the same way in HWOStairGen)
CATImplementClass(HWOSchemeCmd, Implementation, CATCommand, CATNull);
CATImplementClass(HWOSchemeSfdCmd, Implementation, HWOSchemeCmd, CATNull);
CATImplementClass(HWOSchemeSddCmd, Implementation, HWOSchemeCmd, CATNull);
CATCreateClass(HWOSchemeCmd);
CATCreateClass(HWOSchemeSfdCmd);
CATCreateClass(HWOSchemeSddCmd);

using namespace hwosch;

HWOSchemeCmd::HWOSchemeCmd() : CATCommand(NULL, "HWOSchemeCmd"), _mode("CHECK"), _pFileDlg(NULL) { RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSchemeCmd::HWOSchemeCmd(const char* m) : CATCommand(NULL, "HWOSchemeCmd"), _mode(m), _pFileDlg(NULL) { RequestStatusChange(CATCommandMsgRequestExclusiveMode); }
HWOSchemeCmd::~HWOSchemeCmd() { if (_pFileDlg) { _pFileDlg->RequestDelayedDestruction(); _pFileDlg = NULL; } }
HWOSchemeSfdCmd::HWOSchemeSfdCmd() : HWOSchemeCmd("SFD") {}
HWOSchemeSfdCmd::~HWOSchemeSfdCmd() {}
HWOSchemeSddCmd::HWOSchemeSddCmd() : HWOSchemeCmd("SDD") {}
HWOSchemeSddCmd::~HWOSchemeSddCmd() {}

std::string HWOSchemeCmd::Title() const { return _mode == "SFD" ? "HWO Scheme -> SFD" : _mode == "SDD" ? "HWO Scheme -> SDD" : "HWO Scheme Check"; }

CATStatusChangeRC HWOSchemeCmd::Activate(CATCommand*, CATNotification*)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame();
    if (!pFrame) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
    _pFileDlg = new CATDlgFile(pFrame->GetMainWindow(), "HWOSchemeFile", CATDlgWndModal);
    CATUnicodeString filter[] = { "AM Hull Scheme (*.sch)" };
    CATString        ext[]    = { CATString("*.sch") };                         // v02.2: SetFilterStrings(CATUnicodeString*, CATString*, int) [C] build log
    _pFileDlg->SetFilterStrings(filter, ext, 1);
    _pFileDlg->SetTitle(Title().c_str());
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaOKNotification(), (CATCommandMethod)&HWOSchemeCmd::OnFileOK, NULL);
    AddAnalyseNotificationCB(_pFileDlg, _pFileDlg->GetDiaCANCELNotification(), (CATCommandMethod)&HWOSchemeCmd::OnFileCancel, NULL);
    _pFileDlg->SetVisibility(CATDlgShow);
    return CATStatusChangeRCCompleted;
}
CATStatusChangeRC HWOSchemeCmd::Cancel(CATCommand*, CATNotification*) { RequestDelayedDestruction(); return CATStatusChangeRCCompleted; }
void HWOSchemeCmd::OnFileCancel(CATCommand*, CATNotification*, CATCommandClientData) { _pFileDlg->SetVisibility(CATDlgHide); RequestDelayedDestruction(); }
void HWOSchemeCmd::OnFileOK(CATCommand*, CATNotification*, CATCommandClientData)
{
    CATUnicodeString path; _pFileDlg->GetSelection(path); _pFileDlg->SetVisibility(CATDlgHide);
    std::string p = path.ConvertToChar(); size_t s = p.find_last_of("\\/");        // ANSI path: FindFirstFileA / ifstream use the same code page
    ShowText(Title(), RunFolder(s == std::string::npos ? std::string(".") : p.substr(0, s), _mode));
    RequestDelayedDestruction();
}

void HWOSchemeCmd::ShowText(const std::string& iTitle, const std::string& iText)
{
    CATApplicationFrame* pFrame = CATApplicationFrame::GetFrame(); if (!pFrame) return;
    CATUnicodeString txt; txt.BuildFromUTF8(iText.c_str(), iText.size());              // [E] core messages are UTF-8 (Korean)
    CATDlgNotify* pN = new CATDlgNotify(pFrame->GetMainWindow(), "HWOSchemeResult", CATDlgNfyInformation);
    pN->DisplayBlocked(txt, iTitle.c_str());
    pN->RequestDelayedDestruction();
}

// ------------------------------------------------------------------ files
static std::string ReadFile(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); if (!f) return ""; std::stringstream s; s << f.rdbuf(); return s.str(); }
static std::vector<std::string> ListDir(const std::string& dir)
{
    std::vector<std::string> o;
#ifdef _WIN32
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((dir + "\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) { do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) o.push_back(fd.cFileName); } while (FindNextFileA(h, &fd)); FindClose(h); }
#else
    if (DIR* d = opendir(dir.c_str())) { while (dirent* e = readdir(d)) if (e->d_name[0] != '.') o.push_back(e->d_name); closedir(d); }
#endif
    std::sort(o.begin(), o.end()); return o;
}
static std::string Lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }
static bool EndsWith(const std::string& s, const char* e) { std::string l = Lower(s), x = e; return l.size() >= x.size() && l.compare(l.size() - x.size(), x.size(), x) == 0; }
static std::string Join(const std::string& d, const std::string& f) { return d + (d.empty() || d.back() == '\\' || d.back() == '/' ? "" : "\\") + f; }
static std::string OutDir()
{
    const char* w = std::getenv("HWO_SCHEME_WORKDIR");                                // v02: result folder (else %TEMP%\HWO_Scheme)
    const char* t = std::getenv("TEMP"); std::string d = (w && *w) ? std::string(w) : Join(t ? t : ".", "HWO_Scheme");
#ifdef _WIN32
    CreateDirectoryA(d.c_str(), NULL);
#else
    mkdir(d.c_str(), 0755);
#endif
    return d;
}
static void Options(const std::string& text, BuildOptions& o)
{
    std::istringstream is(text); std::string l;
    while (std::getline(is, l)) { size_t h = l.find('#'); if (h != std::string::npos) l = l.substr(0, h); size_t e = l.find('='); if (e == std::string::npos) continue; std::string k = Trim(l.substr(0, e)), v = Lower(Trim(l.substr(e + 1))); if (v.empty()) continue; bool b = v == "1" || v == "true" || v == "yes";
        if (k == "includeAssumed") o.includeAssumed = b; else if (k == "skipApprox") o.skipApprox = b; else if (k == "openings") o.openings = b; else if (k == "slots") o.slots = b;
        else if (k == "endcuts") o.endcuts = b; else if (k == "flanges") o.flanges = b; else if (k == "msiThrowToMsiSide") o.msiThrowToMsiSide = b; else if (k == "invertAnchor") o.invertAnchor = b;
        else if (k == "tol") o.tol = std::atof(v.c_str()); }
}

std::string HWOSchemeCmd::RunFolder(const std::string& dir, const std::string& mode)
{
    // configuration folder: %HWO_SCHEME_CONFIG% (keeps the scheme source folder untouched), else the scheme folder itself
    const char* ce = std::getenv("HWO_SCHEME_CONFIG"); std::string cfg = (ce && *ce) ? std::string(ce) : dir;
    std::vector<SchemeFile> files; std::string frCsv, lpCsv;
    for (auto& f : ListDir(dir)) if (EndsWith(f, ".sch")) files.push_back({ f, ReadFile(Join(dir, f)) });
    for (const std::string& d : { cfg, dir }) for (auto& f : ListDir(d)) {
        std::string l = Lower(f); if (!EndsWith(f, ".csv") || l.find("gentab") == std::string::npos) continue;
        if (l.find("fr") != std::string::npos && frCsv.empty()) frCsv = Join(d, f); else if (l.find("lp") != std::string::npos && lpCsv.empty()) lpCsv = Join(d, f);
    }
    if (files.empty()) return "*.sch 없음: " + dir;
    if (frCsv.empty() || lpCsv.empty()) return "FR / LP 위치표 없음 — 환경변수 HWO_SCHEME_CONFIG 폴더(또는 scheme 폴더)에 GenTab_FR.csv · GenTab_LP.csv (GenTab xlsx를 CSV로 저장: PROJ_NO,FR,X_VALUE / LOC,LP,VALUE)를 넣으세요";
    auto cfgFile = [&](const char* n) { std::string t = ReadFile(Join(cfg, n)); return t.empty() && cfg != dir ? ReadFile(Join(dir, n)) : t; };
    Tables T; std::string err;
    if (!LoadTablesCsv(ReadFile(frCsv), ReadFile(lpCsv), T, err)) return "위치표 읽기 오류: " + err;
    Folder F = ReadFolder(files);
    Result R = ResolveAll(F, T, ResolveOptions());
    SlotRuleTable rules; int applied = 0; std::string rj = cfgFile("slot_rules.json");
    if (!rj.empty()) { if (LoadSlotRules(rj, rules, err)) applied = ApplySlotRules(R, rules); }
    BuildOptions o; o.target = mode; o.slots = o.endcuts = (mode == "SDD");          // SFD keeps slot / endcut definitions off by default
    Options(cfgFile("hwo_scheme_options.txt"), o);
    LoadMapCsv(cfgFile("section_map.csv"), o.sectionMap, err); LoadMapCsv(cfgFile("material_map.csv"), o.materialMap, err);
    LoadMapCsv(cfgFile("slot_map.csv"), o.slotMap, err); LoadMapCsv(cfgFile("endcut_map.csv"), o.endcutMap, err);

    std::string block; for (auto& p : R.panels) if (p && !p->pan.empty()) { size_t b = p->pan.find("BLO="); if (b != std::string::npos) { block = p->pan.substr(b + 4); block = block.substr(0, block.find(',')); block.erase(std::remove(block.begin(), block.end(), '\''), block.end()); block = Trim(block); break; } }
    if (block.empty()) block = "block";
    std::string od = OutDir(), stem = Join(od, block);
    std::ofstream(stem + "_report.csv", std::ios::binary) << ReportCsv(R);
    std::ofstream(stem + "_buildspec.json", std::ios::binary) << BuildSpecJson(R, T.proj, block, o.includeAssumed);

    PlanReport rep;
    if (mode == "SFD") { HWOSchSfdBuilderCAA b; rep = ExecutePlan(R, o, b); }
    else if (mode == "SDD") { HWOSchSddBuilderCAA b; rep = ExecutePlan(R, o, b); }
    else { ConsoleSchBuilder b; rep = ExecutePlan(R, o, b); std::ofstream f((stem + "_plan_log.txt").c_str(), std::ios::binary); for (auto& l : b.log) f << l << "\n"; }
    std::ofstream(stem + "_plan.csv", std::ios::binary) << rep.Csv();

    int ok = 0, need = 0; for (auto& p : R.panels) if (p) { if (p->status == "ok") ok++; else need++; }
    std::string t = "Folder: " + dir + "\nConfig: " + cfg + " (" + frCsv + ")\nscheme " + std::to_string(files.size()) + " · 생성 가능 " + std::to_string(ok) + " · 자료 필요 " + std::to_string(need)
        + " · 가정 패널 " + std::to_string(R.ghosts.size()) + " · Slot 규칙 적용 " + std::to_string(applied) + (rules.empty() ? " (slot_rules.json 없음)" : "") + "\n";
    t += (mode == "CHECK" ? "계획: " : "생성: ") + rep.Summary() + "\n\n";
    int shown = 0; for (auto& l : rep.lines) if (l.status != "OK" && shown < 25) { t += "[" + l.status + "] " + l.panel + " " + l.kind + " " + l.name + " — " + l.msg + "\n"; shown++; }
    if (shown == 25) t += "...\n";
    t += "\n결과 파일: " + stem + "_report.csv · _buildspec.json · _plan.csv";
    return t;
}
