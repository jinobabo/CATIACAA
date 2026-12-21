# HWO 건조사양서 → 3D GA 자동 생성 — Handoff

```text
Source File: (없음 — 건조사양서 원본 미확보, 샘플 사양서(가정) 사용)
Source Type: N/A
Scan Status: N/A
Scan Date: 2026-11-24
Topics: Building Specification, 3D GA, Compartment, Hull form, LNGC, Membrane tank, 구조_기본_2.2
Keywords: Cb 근사 선형, 용량 역산, Collision Bhd, Cofferdam, Trunk deck, IGC 2.4, SOLAS II-1/12, SOLAS V/22, Build plan JSON
```

## 요청 (2026-11-24)
- 건조사양서가 있다는 가정 아래 3D GA Model 생성 데모 (CATIA UI HTML)
- 관련 HWO 요구사항: 구조_기본_2.2 선종 특성을 고려한 전선 모델 자동화 (Confirmed: "기본 정보 입력 → Main Object 자동 모델링, G/A·M/A·Compartment 활용, Excel 등 Import")

## 산출물
- `OUTPUT/DEMO/HWO_BuildSpec_to_3D_GA_Demo_v01_CATIA-UI.html` (Offline, three.js r128 내장)
- `OUTPUT/DEMO/HWO_BuildSpec_to_3D_GA_Demo_v02_CATIA-UI.html` (2026-11-24, 실사화 + GA 도면 시트)
- `OUTPUT/DEMO/HWO_BuildSpec_to_3D_GA_Demo_v03_CATIA-UI.html` (2026-11-24, 실선 LNGC 형상 + 선체 구조) ← 최신

## v02 변경 (사용자: "배가 장난감 같다" + 일반 조선소 GA 도면 이미지 참조 요청)
- 선형: Bulbous bow(타원체), Twin skeg + 선미 Keel rise, Transom — Cb 재수렴(0.765)
- 실사 모드(기본): 도장 구분(Antifouling/Boot top/Topside/Deck green), 하늘·바다·그림자·환경광
- 의장품(시각화용 가정): Deck house 창(Room 배치 연동), Wheelhouse 유리·Wing, Radar mast, 경사 Funnel, Free-fall lifeboat·Ramp, Rescue boat, Provision/Hose crane, Cargo manifold, Pipe rack, Vent mast, Windlass·Mooring winch·Bitt, Breakwater, Anchor, Railing, 5날 Propeller, Rudder
- Deck house Room 배치 자동 생성(Poop/A/B/C/Captain/Nav.Bri./Compass) → Cabin 수 ≥ Complement Check 추가 (샘플 64 ≥ 44)
- GA 도면 시트(A1): Profile · Front view · 층별 Deck house 평면 · Compass deck · Fo'c'sle deck · Upper deck · Tank top · Midship · Principal particulars(근거 SPEC/ESTIMATE 표시) · Title block(자체 SAMPLE, 타사 표기 없음) — Zoom(휠)/Pan(드래그)/더블클릭 맞춤, 글자 겹침 0 (260개 검사)
- 참조 이미지는 Chemical tanker GA — 시트 구성·표현만 참고, LNGC 내용으로 작성

## 처리 흐름
1. 사양서 읽기: 규칙(패턴) 기반 24항목 추출 + 근거 줄 번호 (실제 구현은 PDF/Word → AI 추출 → 사람 확정)
2. Design Table: 항목별 근거 등급 Confirmed(사양서) / 사용자 입력 / Estimate / Assumption
3. 구획 배치: 선형 = Cb 근사(평행부 비율 이분 탐색), 격벽 = Collision Bhd(0.06 LBP, Estimate)부터 선미 방향으로 Tank별 목표 용량이 되는 길이를 탐색 → Frame 맞춤, 나머지 = E/R
4. 3D GA·검증: 용량 합계, Cb, Collision Bhd 위치, E/R 소요 길이, IGC 2.4 DB/측부 거리, Δ−DWT, SOLAS V/22 전방 사각

## 샘플 결과 (174K LNGC 가정 사양)
- Cb 0.765 일치, 용량 173,853 / 174,000 m³ (−0.08%), E/R 50.4 m (Fr.10~73), Tank 길이 No.4 48.0 / No.3 48.0 / No.2 49.6 / No.1 43.2 m
- Δ@Ts − DWT = 42,760 t → 경하중량이 실적보다 큼 (근사 선형 Cb 가정 영향, 확인 필요)

## 화면 기능
- 툴바 드롭다운: 표시(전체/외형/구획/기관실), 색상(용도/근거 신뢰도), 화면(3D/Profile/Upper Deck Plan/Midship), 방향
- Spec Tree 선택·Hide/Show·Show Only·Swap·Fit, Dialog 4 Tab(OK/Cancel/Apply, 값 수정 시 실시간 갱신)
- 2D GA 도면: 치수·주석 겹침 없음 (선·글자 모두 회피, 자동 검사 0건)
- Export: Build plan JSON(CAA/EKL 입력 예시), Design Table CSV, Compartment CSV

## 다음 할 일 (후보)
- 실제 건조사양서(호선) 확보 → 추출 패턴/AI 추출 검증, Confirmed 비율 확인
- 계약 GA 도면·Lines 확보 시 격벽 위치·선형을 Confirmed로 교체
- Deck House 파라메트릭 데모(HWO_LNGC_DeckHouse_Parametric_Demo_v03)와 Tier 파라미터 연계
- Deck house 실제 Room 기준(HWO 거주구 표준) 반영 시 Room 배치 규칙 교체
- 3DEXPERIENCE 구현: Build plan JSON → Space(Compartment)·Plane·SFD 기준면 생성 (EKL/CAA)

## v03 변경 (사용자: 실선 LNGC 사진 + 138K LNGC GA 참조, "Longi stiffener, Midship stiffener, tank 등도 만들어줘")
- Trunk: 상갑판(Inner hull 선)에서 경사 Chamfer로 올라가는 실선 형상 (샘플 사양 Trunk 6.0 m, Chamfer 폭 10 m 가정, Hopper 5 m) → 화물창 단면 1,100 m², Tank 38.4/45.6/44.8/44.8 m, 용량 +0.02%, E/R 61.6 m (Aft peak 12 m 가정)
- 도장: 선측 Blue · 선저 Red-brown · 갑판 Green · Trunk White (사진 기준)
- 선체 구조 (Cargo area, Scantling 가정): Longi (Bottom/Inner bottom/Side shell/Inner hull/Hopper/Upper deck, T-bar, @0.85 m) 200 EA, Web frame @3.2 m (4 FS) 51 EA, DB Girder (C.L + 3×2), Side stringer 3×2 → 수량·길이·추정 중량 표
- 표시 모드 "구조 (Structure)", 툴바 "단면" (Tank 중앙/E/R Frame에서 3D 절단 → Midship 구조 보기)
- Midship Section 2D = 구조 단면도 (Longi T 기호, Girder, Stringer, Hopper, Trunk, 치수) — GA 시트 Midship에도 반영
- GA 시트: Cargo tank X 대각선 표기 (Profile·Tank top), Front view Trunk 경사, Upper deck Trunk 상·하단선
- 2D 글자 겹침 검사 0 (Sheet 257, Midship 25)
