// =====================================================================
// HWOSddImportBatch.cpp  —  v04  batch SDD import (same pattern as the SDD Use Cases)
//
//   mkrun -c "HWOSddImportBatch Repository Server LoginTicket RootTitle params.csv [PANEL|PLATE] [SrsProductTitle] [RefProductTitle]"
//
//   Session / open / save / close: CAASddGeneralServices (CAADoc sample)    [C] CAASddGeneralities.htm
//   Import: same Core planner + HWOSddBuilderCAA as the interactive command
// =====================================================================
#include "CAASddGeneralServices.h"             // CAADoc\CAAStructureDetDesign.edu sample  [E] location
#include "CATOmbLifeCycleRootsBag.h"           // [E] header name (UC-SGEN OpenProduct signature)
#include "CATIPLMNavOccurrence.h"
#include "HWOSddBuilderCAA.h"
#include "HWOSfdParamReader.h"
#include "HWOSfdGridSnapper.h"
#include "HWOSfdImportPlanner.h"
#include <cstdio>
#include <string>

int main(int argc, char** argv)
{
  if (argc < 6)
  {
    std::printf("usage: HWOSddImportBatch Repository Server LoginTicket RootTitle params.csv [PANEL|PLATE] [SrsProductTitle] [RefProductTitle]\n");
    return 1;
  }
  using namespace hwo;
  std::string csv = argv[5];
  std::string base = csv.size() > 4 ? csv.substr(0, csv.size() - 4) : csv;

  std::vector<MemberRecord> members; std::vector<std::string> errors;
  if (!SfdParamReader().Read(csv, members, errors)) { for (auto& e : errors) std::printf("%s\n", e.c_str()); return 2; }

  if (CAASddGeneralServices::InitSession(argv[1], argv[2], argv[3]) != 0) { std::printf("session failed\n"); return 3; }

  CATIPLMNavOccurrence_var spRoot;
  CATOmbLifeCycleRootsBag bag;
  int rc = CAASddGeneralServices::OpenProduct(argv[4], "", "", spRoot, bag);     // by title (V_Name)  [C] signature
  if (rc != 0 || !spRoot) { std::printf("cannot open root product %s\n", argv[4]); CAASddGeneralServices::CloseSession(); return 4; }

  ImportOptions opt;
  opt.targetModel = "SDD";
  if (argc > 6) opt.sddPlateObject = argv[6];
  if (argc > 7) opt.sddSrsProductTitle = argv[7];
  if (argc > 8) opt.sddRefProductTitle = argv[8];

  GridSnapper grid; std::vector<std::string> gErr;
  grid.Load(base + "_grid.csv", gErr);

  HWOSddBuilderCAA builder(spRoot);
  SfdImportPlanner planner(opt, grid);
  ImportSummary s = planner.Run(members, builder);
  planner.WriteReport(base + "_sdd_import_report.csv");
  std::printf("SDD import: members %d, created %d, skipped %d, failed %d (SurfSurf %d / on curve %d)\n",
              s.total, s.created, s.skipped, s.failed, s.surfSurf, s.onCurve);

  if (s.failed == 0) CAASddGeneralServices::SaveAll();                          // save only a clean run
  else std::printf("not saved: %d failures (see report)\n", s.failed);
  CAASddGeneralServices::CloseSession();
  return s.failed == 0 ? 0 : 5;
}
