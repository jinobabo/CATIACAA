// ============================================================================
// StormRailModeler.h  —  3DEXPERIENCE Platform 모델과 Storm Rail 계산 사이의 Adapter
//
//  * 선택한 Point / Face / 간섭 Item 에서 좌표를 읽어 벽면 Local 좌표(s, y)로 바꾸고
//  * 계산 결과 Piece 를 3D 모델로 생성한다.
//
//  플랫폼 API 호출은 이 파일(.cpp)에만 모아 두었다.  [API 확인] 표시가 붙은 곳은
//  R2026x CAA Encyclopedia 에서 Interface 이름 / Framework / 시그니처를 확인해야 한다.
// ============================================================================
#ifndef StormRailModeler_H
#define StormRailModeler_H

#include "CATBaseUnknown.h"
#include "CATMathPoint.h"
#include "CATMathVector.h"
#include "CATMathPlane.h"
#include "StormRailTypes.h"

class CATPathElement;

// 벽면 Local 좌표계: Origin = From, U = From→To(수평), V = Up(Bottom 법선), N = 벽면 → 통로 방향
struct StormRailFrame {
  CATMathPoint  origin;
  CATMathVector u, v, n;
  double        bottomOffset;    // Origin 높이 - Bottom 높이 (V 방향)
  double        oppositeDist;    // 반대 면까지 거리 (N 방향, 없으면 0)
  CATMathPoint  ToWorld(double s, double y, double nOff) const;  // y 는 Bottom 기준
};

class StormRailModeler
{
public:
  StormRailModeler();
  ~StormRailModeler();

  // ---- 선택 객체 → 수학 객체 --------------------------------------------------
  HRESULT GetPoint(CATPathElement* iPath, CATMathPoint& oPt);          // Point / Vertex
  HRESULT GetPlane(CATPathElement* iPath, CATMathPlane& oPlane);       // 평면 Face (벽면)
  HRESULT GetBox  (CATPathElement* iPath, CATMathPoint& oMin, CATMathPoint& oMax); // 간섭 Item 외형

  // ---- 좌표계 구성 / 간섭 Item 변환 -------------------------------------------
  HRESULT BuildFrame(const CATMathPoint& iFrom, const CATMathPoint& iTo,
                     const CATMathPlane& iWall, const CATMathPlane* iOpposite,
                     double iBottomZ, StormRailFrame& oFrame, double& oFromS, double& oToS);
  StormRail::Obstacle ToObstacle(const char* iId, const CATMathPoint& iMin, const CATMathPoint& iMax,
                                 const StormRailFrame& iFrame) const;

  // ---- 모델 생성 ------------------------------------------------------------
  //  Piece 1개 = Rail Tube + Bracket N개.
  //  권장: Engineering Template "StormRail_Piece"(Length, Pitch, BracketCount, EndOffset) 인스턴스화
  HRESULT CreatePiece(CATPathElement* iContext, const StormRail::Piece& iPiece,
                      const StormRailFrame& iFrame, const StormRail::Params& iParams);

  static const double RailOffset;   // 벽면 ~ Rail 축 거리 (Bracket 돌출 길이), mm
  static const double RailRadius;   // Rail 반경, mm
};
#endif
