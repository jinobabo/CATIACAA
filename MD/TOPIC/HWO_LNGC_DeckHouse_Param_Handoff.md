# HWO LNGC Deck House Parametric Model — Handoff

```text
Source File: (없음 — 원본 도면·사양서 없음, 일반 LNGC 기준 가정)
Source Type: N/A
Scan Status: N/A (Source 미사용)
Scan Date: 2026-11-17
Topics: LNGC, Deck House, Accommodation, Parametric, SFD, 외형+구조, SOLAS V/22, MLC 2006, Air draft
Keywords: Deck House, Tier, Setback, Wheelhouse, Bridge Wing, Engine Casing, Funnel, Compass Deck, Plate System, Stiffener, Girder, Pillar, Design Table, EKL, CAA
```

## 요청 (2026-11-17)
- LNG선 Deck House 파라메트릭 모델 → **CATIA UI 데모(HTML)**, 범위 = **외형 + 구조**
- 원본 자료 없음 → 일반 LNGC 기준 **Assumption** 치수

## 산출물
- `OUTPUT/DEMO/HWO_LNGC_DeckHouse_Parametric_Demo_v01_CATIA-UI.html` (Offline, three.js r128 내장)

## 파라미터 구조 (Design Table)
| 그룹 | 파라미터 |
|---|---|
| 선체(참조) | Lpp, B, D(Upper Deck), fs(Frame 간격) |
| 범위 | frA(후단 FR), frF(전단 FR) |
| Tier (배열) | name, h, w(CL 대칭), sa(후단 Setback), sf(전단 Setback) |
| Bridge | whH, whLen, whW, wingTip, wingLen, bulH, mastH |
| Casing·Funnel | casW, casLen, casXo, fH, fRake, fTopR |
| 구조 | tDeck, tWall, tFront, tCas, tFun, mat, hBeam, webN, hWeb, sG, sWall, hWst, pilEvery, pilB, ceil |
| 창호 | winW, winH, winSill, winPitch, whWinW, whMull, whSill, whTop |
| 검토 | Tb, xBow, obsX, obsZ, eyeH, airLim, hdMin |

Presets (모두 Assumption): 174K LNGC (6 Tier), 200K LNGC (7 Tier), 30K SSC (4 Tier)

## 생성 규칙
- 외형: Tier Envelope · Wheelhouse · Bridge Wing P/S · Funnel(Rake·Taper) · Radar Mast
- 구조: Tier별 Front/Aft/Side Wall(창 개구) + Vertical Stiffener · Roof Deck(Casing 개구) + 매 Frame Deck Beam + Web Frame(webN 주기) + Deck Girder(sG) · Pillar(Web×Girder 교차, pilEvery) · Engine Casing Wall · Wing Deck/Beam/Bracket/Bulwark · Compass Deck · Funnel Shell
- 형상 검사(NG/WARN): 폭 > B, Casing이 Tier 밖, Wheelhouse > Nav Deck, Funnel–Wheelhouse 간섭, Wing 범위, Overhang, 창–Web 간섭

## Rule Check (참고, 기준값은 가정)
SOLAS V/22 전방 사각(≤ min(2L, 500 m)) · Wing 선측 가시 · 전면창 상단 ≥ 2.0 m / 하단 ≤ 1.0 m · MLC 2006 천장고 ≥ 2.03 m · Air draft ≤ 57.9 m · Funnel ≥ Compass + 3 m

## 화면 기능
- 화면 위 툴바(드롭다운): 표시 모드(외형 / 구조 / 외형+구조 / 구조 외판 반투명), 화면(3D / Profile 도면 / 시야 검토), 방향, 평면 절단(Tier별 Z)
- Dialog 실시간 반영, OK/Cancel/Apply, Tier 추가/삭제
- Profile 도면·시야 검토: 치수·주석 충돌 회피(가장 가까운 빈 자리 배치)
- 내보내기: Build plan JSON(CAA/EKL 입력 예시), Design Table CSV

## 다음 할 일 (후보)
- HWO 실제 Deck House 도면/Scheme 확보 시 Preset 교체 (Assumption → Confirmed)
- 3DEXPERIENCE 실제 구현: EKL(Knowledge Pattern) 또는 CAA로 Build plan JSON → SFD Plate/Stiffener 생성
- Accommodation 내부 격벽·Room 배치(Building Design) 연계, 곡면 Front·Camber 반영

## 업데이트 2026-11-17
- v02: CATIA 3DEXPERIENCE 색상(파란 그라데이션·시안 선택·클래식 Dialog), 왼편 View Control(Hide/Show, Show Only, Show/Hide All, Swap Space, Fit, 방향, Render Style), Tree 노드별 눈 아이콘
- v03 (실물 사진 반영 — 현실감):
  - Bridge Wing: Deck House 측벽에서 돌출된 Cantilever 박스 (Root 깊이 wingDr → Tip wingDt 경사 하부), Lightening Hole 관통, 구조 = 전후 Web(Hole)·내부 Web·경사 Bottom·End Plate·Deck·Beam
  - Wheelhouse: 하부 Console 수직벽 + 경사 전면창(whRake°, 바깥으로 기울어짐) + Visor
  - 거주구 창: Cabin pitch 기준 작은 정사각창(winSmall)·큰 창 혼합, 불규칙 배치(winVar, 결정적 seed)
  - Deck Line(층마다 얇은 띠)·Base Band, Hand Rail(Compass·Wing·Nav Deck·노출 Deck), 외부 계단(좌우 후방, 층별 Flight·Landing·Tread·Handrail), Radar Mast(Stay·Platform·Yardarm)·Radar Scanner 2기·Whip Aerial
  - Render Style "Realistic": 도장 색(흰 외벽·녹색 Deck·진한 유리)+햇빛 그림자; 첫 생성 시 외형 모드 + Realistic
  - 174K Preset 조정: Tier 폭 32 m(사진 비율), Wheelhouse 폭 24 m, Wing 길이 5.6 m
  - 새 파라미터: whRake, visor, wingDr, wingDt, winSmall, winVar, extStair (Design Table CSV 포함)
