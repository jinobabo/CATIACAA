# HWO OUT-Req Support 데모·Step StoryBoard 캐시

- 작성: 2026-11-21 · 데모 폴더: `OUTPUT\DEMO\OUT-Req demo\` · Step 문서: `OUTPUT\STORYBOARD_STEP\*_V1.pptx`
- 형식: CATIA UI(Spec Tree·3D·Triad·Dialog OK/Cancel/Apply·Action Bar·Status·Result) + 상단 Toolbar 드롭다운, three.js r128 inline 단일 HTML
- Step 문서: OUT-224 V5 형식 복제(Cover · Snake Flow · Step별 데모 화면/표/Description/Remarks · P&O(ER88 V2 값))
- 검증: Playwright 캡처 전 Step 오버레이 겹침 0 · 도면 Sheet 겹침 0 · 콘솔 오류 0. LibreOffice PDF로 덱 렌더 확인(표 머리글 줄바꿈은 원본 V5와 동일한 LO 폰트 차이)
- 제외: OUT-223/224/225 (기존 데모·Step 덱 존재)

## OUT-006 Foundation, Seat, Support Stress Analysis
- 데모: `HWO_OUT-006_Seat_Stress_Analysis_Demo_v01_CATIA-UI.html` · 요구: "Foundation, Seat, Support류 모델의 응력 해석.pdf"
  1. 해석 대상 모델 선택 — OOTB · CATIA: Structural Model Creation (Simulation) · Gap: -
  2. Auto Mesh 생성 — Partial · CATIA: Octree / Surface Mesher · Gap: 해석 Case 생성 시 Mesh 자동 실행 (Knowledge/CAA)
  3. 경계조건·하중 설정 — OOTB · CATIA: Clamp · Distributed Force · Gap: -
  4. 해석 실행·결과 확인 — Partial · CATIA: Structural Analysis · Results · Gap: Seat 유형별 해석 Template·판정 Report 자동화 (CAA)
  5. 응력 Probe·보강 후 재해석 — Partial · CATIA: Image Probe · 형상 수정 후 Update · Gap: 보강 제안·재해석 Loop 자동화 (CAA)

## OUT-046 LNGC Cargo Support Shop Drawing Automation (2D, 3D)
- 데모: `HWO_OUT-046_LNGC_Cargo_Support_Drawing_Demo_v01_CATIA-UI.html` · 요구: "LNGC Cargo Support 제작도 자동화(2D, 3D).pdf"
  1. Support 도면 대상 선택 — Partial · CATIA: Automation Process Batch · Gap: CE 기준 Support List·일괄 선택 UI (CAA)
  2. 전용 제작도 자동 생성 — Partial · CATIA: Creating Views using Automation · Gap: LNGC Cargo Support 전용 Template (CAA)
  3. 2D Non-Scale Auto Dim. — Partial · CATIA: Generating Dimensions in One Shot · Gap: Non-Scale View 치수 규칙 (CAA)
  4. 3D Auto Dimension — Partial · CATIA: 3D Length Dimension · Gap: 3D 치수 자동 배치 규칙 (CAA)
  5. 야드 Table·Tag 자동 표기 — Partial · CATIA: Annotation Rules · Knowledge Report · Gap: 야드 Table 값 Draw · Tag 자동 정렬 (CAA)
  6. 도면 Touch-Up — OOTB · CATIA: Creating Dimensions (편집) · Gap: -

## OUT-067 LNGC Cargo Support Modeling Automation
- 데모: `HWO_OUT-067_LNGC_Cargo_Support_Modeling_Demo_v01_CATIA-UI.html` · 요구: "LNGC Cargo Support 모델링 자동화.pdf"
  1. Load Summary Import — Gap · CATIA: — · Gap: Load Summary Excel Import + Node Point 매칭 (CAA)
  2. 야드 Table 계산 — Partial · CATIA: Technological Table · Gap: 야드 Table 수식 편집 UI (CAA)
  3. Preview·선택 — Gap · CATIA: — · Gap: Row Preview · 3D Focus · Clip Plane (CAA)
  4. Support 자동 모델링 — Partial · CATIA: Hanger Instantiate · Gap: Table 기반 Type/Size 결정 · 속성 저장 (CAA)
  5. Modify·재계산 — Gap · CATIA: — · Gap: 기존 Support Re-sizing · 일괄 Modify (CAA)
  6. 품질 검증·Export — Partial · CATIA: Validating Support Design · Generating a Report · Gap: Confirm/Reject 상태 + Export 양식 (CAA)

## OUT-071 Rule-based DUCT Length - Flange/Angle Support Size Linkage
- 데모: `HWO_OUT-071_DUCT_Flange_Angle_Size_Rule_Demo_v01_CATIA-UI.html` · 요구: "Rule 기반 DUCT 길이 - Flange,Angle Support 사이즈 연동.pdf"
  1. Flange·Angle Size Rule 정의 — Partial · CATIA: Technological Table · Gap: Rule Table 편집 UI·호선별 저장 (CAA)
  2. RECT Duct 라우팅 — OOTB · CATIA: Route 생성 · Gap: -
  3. Duct 가로/세로 Size 변경 — Partial · CATIA: Knowledge Reaction · Resizing the Network · Gap: Size 변경 Reaction → Flange 교체 (Knowledge/CAA)
  4. Angle Support 배치 — OOTB · CATIA: Hanger Instantiate · Gap: -
  5. Support 길이 변경·Size 연동 — Partial · CATIA: Engineering Templates (Hanger) · Gap: Length Parameter → Angle Size Rule 연동 (Knowledge/CAA)
  6. Rule 적용 결과 검증 — Partial · CATIA: Expert Check · Gap: Size Rule Check 규칙·Report (Knowledge)

## OUT-073 GAS PIPE SUP'T Intelligent Template
- 데모: `HWO_OUT-073_EXH_GAS_PIPE_SUPT_Template_Demo_v01_CATIA-UI.html` · 요구: "HVAC 및 GAS PIPE SUP'T류 Intelligent Template.pdf"
  1. Fitting Library 정의 — Partial · CATIA: Piping Catalog · Specification · Gap: 배기관 전용 Fitting 10종 Catalog 구축
  2. 배기관 모델링 (Auto/Semi/Manual) — Partial · CATIA: Piping Route · Place Part · Gap: 대구경 Miter Bend·Fitting 자동 배치 Rule (CAA)
  3. Rule 기반 Parametric Support — Partial · CATIA: Engineering Templates · Hanger · Gap: Support Type 선정 Rule·Template 자동 배치 (Knowledge/CAA)
  4. Pressure Loss 계산 — Gap · CATIA: - (표준 기능 없음) · Gap: Pressure Loss 계산 모듈·K값 DB (CAA/외부 연계)
  5. 2D/3D 도면 출력 — Partial · CATIA: Drafting · View from 3D · BOM · Gap: Fitting/Support List 양식·자동 치수 (CAA)

## OUT-076 HVAC Support Modeling
- 데모: `HWO_OUT-076_HVAC_Support_Modeling_Demo_v01_CATIA-UI.html` · 요구: "DUCT Support 모델링.pdf"
  1. Hanger 위치 지정 — Partial · CATIA: Standard Placement · Gap: Component 기준 Distance 입력 UI (CAA)
  2. Hanger Type·Parameter — Partial · CATIA: Hanger Instantiate · Gap: 호선별 Type 목록 + Parameter UI·Preview (CAA)
  3. Support 저장공간·Type — Partial · CATIA: Following Support 생성 · Gap: Height Pick 최단거리 · Name Prefix/Serial 자동 (CAA)
  4. Support 생성 — Gap · CATIA: — · Gap: Support–Hanger Link · Spool DB 반영 · Slot Hole (CAA)
  5. Utility 편집 — Gap · CATIA: — · Gap: Sing Hanger(좌→우→양쪽) · W/H 교환 · 90° Rotate 버튼 (CAA)

## OUT-085 Submarine BANK Support Modeling Program
- 데모: `HWO_OUT-085_Submarine_BANK_Support_Demo_v01_CATIA-UI.html` · 요구: "잠수함 BANK 서포트 모델링 프로그램.pdf"
  1. 대상 배관 선택 — OOTB · CATIA: Selecting Objects (Trap) · Gap: -
  2. 순서·방향 설정 — Gap · CATIA: — · Gap: Pipe 순서·Plate 방향 설정 UI (CAA)
  3. Bank Support 모델링 — Partial · CATIA: Secondary Support 생성 · Gap: 다중 Hole·Packing 자동 생성, 간격 Check (CAA)
  4. 제작도 생성 — Partial · CATIA: View from 3D · Gap: Bank Support 제작도 Template (Hole Table·BOM) (CAA)

## OUT-216 Support Shop Drawing Automation (2D, 3D)
- 데모: `HWO_OUT-216_Support_Shop_Drawing_Demo_v01_CATIA-UI.html` · 요구: "Support 제작도 자동화(2D, 3D).pdf"
  1. PartList 기준 설정 — Partial · CATIA: Bill of Material 생성 · Gap: Column 값 규칙·포함 조건 편집 UI (CAA)
  2. 대상 Support 조회·선택 — Partial · CATIA: Automation Process Batch · Gap: Zone/Query 목록 + DB·Rev·Weight 표시 (CAA)
  3. 2D 제작도 View 자동 생성 — Partial · CATIA: Creating Views using Automation · Gap: 형상 판별 → 3/4 View Template 선택 (CAA)
  4. 2D Auto Dimension·표기 — Partial · CATIA: Generating Dimensions in One Shot · Gap: Snip S40·R값·Hole 표기 규칙 (CAA)
  5. PartList 자동 생성 — Partial · CATIA: Generating Balloons · Gap: Balloon–PartList 번호 매핑 · Rule Set 적용 (CAA)
  6. 3D 제작도 생성 — Gap · CATIA: 3D Length Dimension (부분) · Gap: ! 버튼 Annotation·이미지 팝업 (CAA)

## OUT-219 Submarine Dedicated SUPPORT Shop Drawing Generation Program
- 데모: `HWO_OUT-219_Submarine_Support_Drawing_Demo_v01_CATIA-UI.html` · 요구: "잠수함 전용 SUPPOORT 제작도 생성 프로그램.pdf"
  1. Support 선택 — OOTB · CATIA: Selecting Objects (Trap) · Gap: -
  2. 3각법 View 생성 — Partial · CATIA: View from 3D · Gap: 선체 좌표계 기준 View 자동 배치 (CAA)
  3. 치수·부품표 — Partial · CATIA: Coordinate Dimension · Bill of Material · Gap: 좌표 치수 자동 배치 · 부품표 양식 (CAA)
  4. 검토·저장 — OOTB · CATIA: Save · Export (PDF) · Gap: -

## 비고
- OUT-073은 V2 Flow 대신 요구 PDF(Fitting Library 10종·Auto/Semi/Manual·Rule Supt·Pressure Loss·2D/3D 도면) 기준 5 Step으로 재구성
- OUT-006 응력 Contour, OUT-073 Pressure Loss 값은 데모용 근사(Solver/계산 모듈 미연결)