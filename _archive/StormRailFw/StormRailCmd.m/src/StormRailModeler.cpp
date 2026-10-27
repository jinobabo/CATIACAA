// ============================================================================
// StormRailModeler.cpp
//
//  ★ 이 파일만 플랫폼 API를 직접 호출한다.
//  ★ [API 확인] 표시는 R2026x CAA Encyclopedia 로 확인 후 맞춰야 하는 부분이다.
//    (Interface 이름, 소속 Framework, IdentityCard 선행 Framework, 시그니처)
// ============================================================================
#include "StormRailModeler.h"

#include "CATPathElement.h"
#include "CATMathConstant.h"
#include "CATMathTransformation.h"
#include <cmath>
#include <cstdio>

// ---- [API 확인] 측정 / 형상 접근 Interface ------------------------------------
// V5 에서는 SpaceAnalysisInterfaces 의 CATIMeasurablePoint / CATIMeasurablePlane 을 썼다.
// 3DEXPERIENCE R2026x 에서 같은 이름이 유지되는지, 혹은 CATIMmiUseGeometricalElement +
// CGM(CATBody, CATPoint, CATPlane) 경로를 써야 하는지 확인 필요.
#include "CATIMeasurablePoint.h"          // [API 확인]
#include "CATIMeasurablePlane.h"          // [API 확인]
#include "CATIMmiUseGeometricalElement.h" // [API 확인] MecModUseItf 계열
#include "CATBody.h"
#include "CATMathBox.h"

const double StormRailModeler::RailOffset = 80.0;
const double StormRailModeler::RailRadius = 21.35;   // Ø42.7 Pipe (가정값)

StormRailModeler::StormRailModeler() {}
StormRailModeler::~StormRailModeler() {}

CATMathPoint StormRailFrame::ToWorld(double s, double y, double nOff) const
{
  // y 는 Bottom 기준 높이 → Origin 기준으로 바꿔 V 방향 이동
  return origin + s * u + (y - bottomOffset) * v + nOff * n;
}

// ----------------------------------------------------------------------------
// 선택 객체 → 수학 객체
// ----------------------------------------------------------------------------
// NOTE: Product 안의 Part 를 선택하면 좌표는 Part 기준이다. 조립 위치(Instance 위치 행렬)를
//       곱해 World 로 바꿔야 한다.  [API 확인] Path 의 Instance 들에서 위치를 누적하는 방법
//       (예: CATIMovable / CATIPLMNavInstance 계열 Position 조회) 확인 필요.
static void ApplyContext(CATPathElement* /*iPath*/, CATMathPoint& /*ioPt*/) { /* [API 확인] */ }

HRESULT StormRailModeler::GetPoint(CATPathElement* iPath, CATMathPoint& oPt)
{
  if (!iPath) return E_INVALIDARG;
  CATBaseUnknown* pLeaf = (*iPath)[iPath->GetSize() - 1];
  if (!pLeaf) return E_FAIL;
  CATIMeasurablePoint* pMeas = NULL;
  HRESULT rc = pLeaf->QueryInterface(IID_CATIMeasurablePoint, (void**)&pMeas);   // [API 확인]
  if (FAILED(rc) || !pMeas) return E_FAIL;
  rc = pMeas->GetPoint(oPt);
  pMeas->Release();
  if (SUCCEEDED(rc)) ApplyContext(iPath, oPt);
  return rc;
}

HRESULT StormRailModeler::GetPlane(CATPathElement* iPath, CATMathPlane& oPlane)
{
  if (!iPath) return E_INVALIDARG;
  CATBaseUnknown* pLeaf = (*iPath)[iPath->GetSize() - 1];
  if (!pLeaf) return E_FAIL;
  CATIMeasurablePlane* pMeas = NULL;
  HRESULT rc = pLeaf->QueryInterface(IID_CATIMeasurablePlane, (void**)&pMeas);   // [API 확인]
  if (FAILED(rc) || !pMeas) return E_FAIL;
  rc = pMeas->GetPlane(oPlane);
  pMeas->Release();
  return rc;   // [API 확인] Context 위치 반영 (ApplyContext 와 동일)
}

HRESULT StormRailModeler::GetBox(CATPathElement* iPath, CATMathPoint& oMin, CATMathPoint& oMax)
{
  if (!iPath) return E_INVALIDARG;
  CATBaseUnknown* pLeaf = (*iPath)[iPath->GetSize() - 1];
  if (!pLeaf) return E_FAIL;
  CATIMmiUseGeometricalElement* pGeo = NULL;
  HRESULT rc = pLeaf->QueryInterface(IID_CATIMmiUseGeometricalElement, (void**)&pGeo);  // [API 확인]
  if (FAILED(rc) || !pGeo) return E_FAIL;
  CATBody_var spBody;
  rc = pGeo->GetBodyResult(spBody);                                                   // [API 확인]
  pGeo->Release();
  if (FAILED(rc) || NULL_var == spBody) return E_FAIL;
  CATMathBox box;
  spBody->GetBoundingBox(box);
  double x0, x1, y0, y1, z0, z1;
  box.GetLimits(x0, x1, y0, y1, z0, z1);
  oMin.SetCoord(x0, y0, z0); oMax.SetCoord(x1, y1, z1);
  ApplyContext(iPath, oMin); ApplyContext(iPath, oMax);
  return S_OK;
}

// ----------------------------------------------------------------------------
// 좌표계
// ----------------------------------------------------------------------------
HRESULT StormRailModeler::BuildFrame(const CATMathPoint& iFrom, const CATMathPoint& iTo,
                                     const CATMathPlane& iWall, const CATMathPlane* iOpposite,
                                     double iBottomZ, StormRailFrame& oF, double& oFromS, double& oToS)
{
  // V = 선박 Up(+Z). N = 벽면 법선을 수평으로 투영 후 통로 쪽(반대 면 방향)으로 정렬.
  oF.v.SetCoord(0., 0., 1.);
  CATMathVector nrm = iWall.GetNormal();
  nrm = nrm - (nrm * oF.v) * oF.v;
  if (nrm.Norm() < 1e-6) return E_FAIL;         // 수평면을 벽으로 고른 경우
  nrm.Normalize();

  // From 을 벽면에 투영 → Origin
  CATMathPoint fromOnWall = iWall.Project(iFrom);
  CATMathPoint toOnWall   = iWall.Project(iTo);

  if (iOpposite) {
    CATMathPoint q = iOpposite->Project(fromOnWall);
    CATMathVector d = q - fromOnWall;
    if ((d * nrm) < 0.) nrm = -nrm;
    oF.oppositeDist = std::fabs(d * nrm);
  } else oF.oppositeDist = 0.;
  oF.n = nrm;

  CATMathVector run = toOnWall - fromOnWall;
  run = run - (run * oF.v) * oF.v;              // 수평 성분만
  double len = run.Norm();
  if (len < 1.) return E_FAIL;
  oF.u = run; oF.u.Normalize();
  oF.origin = fromOnWall;
  double ox, oy, oz; fromOnWall.GetCoord(ox, oy, oz);
  oF.bottomOffset = oz - iBottomZ;
  oFromS = 0.; oToS = len;
  return S_OK;
}

StormRail::Obstacle StormRailModeler::ToObstacle(const char* iId, const CATMathPoint& iMin, const CATMathPoint& iMax,
                                                 const StormRailFrame& iF) const
{
  // Box 8 꼭지점을 Local 로 변환해 s / y / n 범위를 구한다
  StormRail::Obstacle o; o.id = iId ? iId : "ITEM";
  double mn[3], mx[3]; iMin.GetCoord(mn[0], mn[1], mn[2]); iMax.GetCoord(mx[0], mx[1], mx[2]);
  double s0 = 1e30, s1 = -1e30, y0 = 1e30, y1 = -1e30, nMid = 0.;
  for (int k = 0; k < 8; k++) {
    CATMathPoint c((k & 1) ? mx[0] : mn[0], (k & 2) ? mx[1] : mn[1], (k & 4) ? mx[2] : mn[2]);
    CATMathVector d = c - iF.origin;
    double s = d * iF.u, y = d * iF.v + iF.bottomOffset, nn = d * iF.n;
    s0 = (s < s0) ? s : s0;  s1 = (s > s1) ? s : s1;
    y0 = (y < y0) ? y : y0;  y1 = (y > y1) ? y : y1;
    nMid += nn / 8.;
  }
  o.s0 = s0; o.s1 = s1; o.y0 = y0; o.y1 = y1;
  // 본선 벽과 반대 면 중 가까운 쪽에 배정
  o.wall = (iF.oppositeDist > 0. && nMid > iF.oppositeDist / 2.) ? StormRail::WALL_OPPOSITE : StormRail::WALL_MAIN;
  return o;
}

// ----------------------------------------------------------------------------
// 모델 생성
// ----------------------------------------------------------------------------
//  방식 A (권장) — Engineering Template "StormRail_Piece" 인스턴스화
//     Template 입력 : Axis Line(Start, End) 또는 Start Point + Direction
//     Template 파라미터 : Length, EndOffset, Pitch, BracketCount
//     → Bracket 형상(원문 p1 도면: 4-Ø4.1 Hole, Counter Sunk)과 Rail 단면을 Template 안에
//       구축해 두면, CAA 는 위치와 파라미터만 넘기면 된다. 형상 변경 시 코드 수정이 없다.
//  방식 B — CGM 으로 Tube / Bracket Body 를 직접 만들어 Datum Solid 로 삽입
//     (CATCreateSolidCylinder 등). 파라미터 연관성이 없어 수정 시 재생성해야 한다.
//
//  아래는 방식 A 의 호출 순서다. 인스턴스화 API 는 R2026x 문서로 확인해야 한다.
HRESULT StormRailModeler::CreatePiece(CATPathElement* iContext, const StormRail::Piece& iPc,
                                      const StormRailFrame& iF, const StormRail::Params& iP)
{
  const double nOff = (iPc.wall == StormRail::WALL_OPPOSITE) ? iF.oppositeDist - RailOffset : RailOffset;
  // 반대 면 Rail 은 법선 방향이 반대이므로 Bracket 방향도 뒤집는다
  const CATMathVector bracketDir = (iPc.wall == StormRail::WALL_OPPOSITE) ? iF.n : -iF.n;

  CATMathPoint pStart = iF.ToWorld(iPc.s0, iP.height, nOff);
  CATMathPoint pEnd   = iF.ToWorld(iPc.s1, iP.height, nOff);

  // 1) Template Reference 찾기 (Catalog / Resource Table 에 등록된 "StormRail_Piece")  [API 확인]
  // 2) 인스턴스화 Context = iContext(사용자가 선택한 Storm Rail 저장 Product)          [API 확인]
  // 3) 입력 연결 : pStart, pEnd 로 만든 Point/Line 또는 Axis System                    [API 확인]
  // 4) 파라미터 값 설정 :
  //      Length       = iPc.length()
  //      EndOffset    = iP.endOffset
  //      Pitch        = iPc.pitch
  //      BracketCount = iPc.centerBracket + 2
  //      BracketDir   = bracketDir
  // 5) 이름 = iPc.name, 속성 : Deck, Opposite(Y/N), Split(Y/N)  → Report 재추출에 사용
  // 6) Update
  (void)iContext; (void)pStart; (void)pEnd; (void)bracketDir;

  std::printf("[StormRail] %s  L=%.0f  pitch=%.1f  brackets=%d  %s\n",
              iPc.name.c_str(), iPc.length(), iPc.pitch, iPc.centerBracket + 2,
              iPc.opposite ? "(opposite)" : "");
  return E_NOTIMPL;   // 인스턴스화 구현 후 S_OK 반환
}
