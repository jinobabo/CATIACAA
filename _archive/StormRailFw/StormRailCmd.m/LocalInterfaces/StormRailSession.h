// ============================================================================
// StormRailSession.h  —  Session 동안 생성한 Storm Rail 결과를 Deck별로 보관 (Report 용)
//   Session 을 닫으면 사라진다. 저장된 모델에서 다시 집계하려면 Piece 속성(Deck, Length,
//   BracketCount)을 읽어 Aggregate 하는 기능을 추가한다 (README "다음 단계").
// ============================================================================
#ifndef StormRailSession_H
#define StormRailSession_H

#include "CATBaseUnknown.h"
#include "StormRailTypes.h"
#include <map>
#include <string>
#include <vector>

class StormRailSession
{
public:
  static StormRailSession& Get();
  int&    Seq(const std::string& iDeck) { return _seq[iDeck]; }
  void    Add(const std::string& iDeck, const StormRail::Result& iRes) { _res[iDeck].push_back(iRes); }
  HRESULT ExportTsv(std::string& oPath) const;   // %TEMP%\StormRail_Report.tsv
private:
  StormRailSession() {}
  std::map<std::string, int> _seq;
  std::map<std::string, std::vector<StormRail::Result> > _res;
};
#endif
