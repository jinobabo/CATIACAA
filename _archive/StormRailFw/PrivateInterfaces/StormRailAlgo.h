// ============================================================================
// StormRailAlgo.h  —  Storm Rail 배치 계산 (CAA 비의존)
// ============================================================================
#ifndef StormRailAlgo_H
#define StormRailAlgo_H

#include "StormRailCore.h"
#include "StormRailTypes.h"

namespace StormRail {

// From/To(s 좌표)와 간섭 Item 목록으로 Rail Piece를 계산한다.
//  1) 높이(y)에 걸리는 활성 간섭 Item 구간 + 이격값을 Cutting
//  2) 잘라낸 구간만큼 반대 면에 Rail 생성 (반대 면 간섭 Item은 다시 제외)
//  3) 각 구간을 maxPieceLen 이하가 되도록 등분 (원문: 8m → 4m × 2)
//  4) Piece별 Bracket 균등 배분 (양 끝 End Point + 근사 간격)
ExportedByStormRailCore Result Compute(const Params& p, double from, double to,
               const std::vector<Obstacle>& obstacles,
               const std::string& namePrefix, int& seq);

// 1-Piece 길이에 대한 Bracket 배분
ExportedByStormRailCore void DistributeBrackets(const Params& p, Piece& pc);

// 여러 Rail 결과를 Deck별로 집계 (같은 길이·같은 Bracket 수 Piece는 수량으로 묶음)
ExportedByStormRailCore std::vector<ReportRow> Aggregate(const std::string& deck,
                                 const std::vector<Result>& results);

// Excel 붙여넣기용 TSV
ExportedByStormRailCore std::string ToTsv(const std::vector<ReportRow>& rows);

// 구간 연산 유틸
ExportedByStormRailCore std::vector<Interval> Merge(std::vector<Interval> iv);
ExportedByStormRailCore std::vector<Interval> Subtract(const Interval& base, const std::vector<Interval>& cuts);

} // namespace StormRail
#endif
