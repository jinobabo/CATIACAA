// ============================================================================
// StormRailTypes.h  —  OUT-120 Storm Rail 모델링 (ER180829)
// CAA 의존성이 없는 순수 C++ 자료형. Rail 1개(From→To)를 벽면 Local 좌표로 다룬다.
//   s : From 점에서 To 방향으로 잰 거리 (mm)
//   y : Bottom 기준면에서 잰 높이 (mm)
// ============================================================================
#ifndef StormRailTypes_H
#define StormRailTypes_H

#include <string>
#include <vector>

namespace StormRail {

// 생성 조건 (HWO 원문 p1 "3) Storm Rail 생성 위한 조건 지정")
struct Params {
  double height        = 900.0;   // Bottom ~ Bracket Center 높이
  double bracketPitch  = 1200.0;  // Bracket 간격 입력값 (근사값으로 균등 배분)
  double endOffset     = 15.0;    // 양 끝단 End Point Bracket 이격
  double clearance     = 50.0;    // 간섭 Item 끝단에서의 이격 (기본값)
  double maxPieceLen   = 6000.0;  // 1-Piece 최대 길이 (원문 p2: 6m)
  double minSegment    = 300.0;   // 이보다 짧은 잔여 구간은 생성하지 않음 (가정값)
  bool   createOpposite = true;   // 간섭 구간 반대 면에 Cutting 길이만큼 생성
};

enum WallSide { WALL_MAIN = 0, WALL_OPPOSITE = 1 };

// 간섭 Item (Door, Fire Box 등) — 벽면 Local 좌표의 사각 영역
struct Obstacle {
  std::string id;
  WallSide    wall   = WALL_MAIN;
  double      s0 = 0, s1 = 0;     // 길이 방향 범위
  double      y0 = 0, y1 = 0;     // 높이 범위
  bool        active = true;      // 사용자가 "간섭 Item"으로 지정했는지
};

struct Interval { double a = 0, b = 0; double len() const { return b - a; } };

// 생성 결과 1-Piece
struct Piece {
  std::string         name;        // 예: SR-NAV-01
  WallSide            wall = WALL_MAIN;
  double              s0 = 0, s1 = 0;
  double              pitch = 0;   // 실제(균등 배분) Bracket 간격
  int                 leftBracket = 1, centerBracket = 0, rightBracket = 1;
  std::vector<double> bracketS;    // Bracket 위치 (s 좌표)
  bool                opposite = false; // 반대 면 보충 Rail
  bool                split = false;    // 6m 초과로 분할된 Piece
  double length() const { return s1 - s0; }
};

struct Result {
  bool                     ok = false;
  std::vector<Interval>    cuts;      // 본선에서 잘라낸 구간
  std::vector<Piece>       pieces;
  std::vector<std::string> clashes;   // 간섭 지정 해제 Item 중 Rail과 겹치는 것
  std::vector<std::string> log;       // 작업 이력 (Dialog / Report 표시용)
};

// Deck별 물량 Report 1행 (원문 p2 양식)
struct ReportRow {
  std::string deck;
  long        length = 0;   // mm, 반올림
  int         qty = 0;
  int         left = 0, center = 0, right = 0;  // 1-Piece 기준 Bracket 수
};

} // namespace StormRail
#endif
