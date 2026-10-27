#include "StormRailSession.h"
#include "StormRailAlgo.h"
#include <cstdio>
#include <cstdlib>

StormRailSession& StormRailSession::Get() { static StormRailSession s; return s; }

HRESULT StormRailSession::ExportTsv(std::string& oPath) const
{
  const char* tmp = std::getenv("TEMP");
  oPath = std::string(tmp ? tmp : ".") + "\\StormRail_Report.tsv";
  std::vector<StormRail::ReportRow> all;
  for (std::map<std::string, std::vector<StormRail::Result> >::const_iterator it = _res.begin(); it != _res.end(); ++it) {
    std::vector<StormRail::ReportRow> rows = StormRail::Aggregate(it->first, it->second);
    all.insert(all.end(), rows.begin(), rows.end());
  }
  FILE* fp = std::fopen(oPath.c_str(), "wb");
  if (!fp) return E_FAIL;
  const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};      // Excel 한글 깨짐 방지
  std::fwrite(bom, 1, 3, fp);
  std::string tsv = StormRail::ToTsv(all);
  std::fwrite(tsv.data(), 1, tsv.size(), fp);
  std::fclose(fp);
  return S_OK;
}
