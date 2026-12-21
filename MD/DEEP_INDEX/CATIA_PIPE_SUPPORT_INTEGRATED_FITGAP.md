---
Source File: Claude\의장\SIL\Req from HWO\의장 — Area기반 Support Rule 정의 시스템 구축_R1.pdf / Rule기반 Support 모델링 자동화_R1.pdf / Support Utility 기능_R1.pdf / Support 제작도 자동화(2D, 3D).pdf
Source Type: HWO 요구사항 PDF (15p / 25p / 46p / 12p)
Scan Status: DEEP_INDEXED
Scan Date: 2026-10-01
Topics: Pipe Support, Hanger, Area Rule, Support Utility, Support Drawing, Fit/Gap
Keywords: OUT-223, OUT-224, OUT-225, ER184084, SUPP, Ancillary, Sub Frame, PartList, No-Paint FITT
---

# Pipe Support 통합 StoryBoard — HWO 요구항목 ↔ CATIA Fit/Gap

- Output: OUTPUT\STORYBOARD_STEP\HWO_VC_D6.01_StoryBoard_Outfitting_OUT-223+224+225_Pipe Support Rule-Modeling-Utility-Drawing_V1.pptx (18 slides)
- Support 제작도 자동화(2D, 3D).pdf 는 UC/ER 목록에 OUT 번호 없음 (Custom 후보, Derived). 관련 ER: ER184084 HGR Complete hanger solution (223/224/225 등)
- 매뉴얼 이미지: 기존 StoryBoard V4(223/224/225/103/107/130/193/195) 수록 이미지 재사용. D:\Program\Korean 직접 재조회 안 함.
- Multi-Discipline Drafting(SdwUserMap) 판정은 목차(MD/INDEX/CATIA_MANUAL_APP_TOC.md) 기준 Derived — 본문 확인 필요

| No | Step | HWO 요구 항목 | 판정 | CATIA 대응 / 요구사항 요지 | Req |
|---|---|---|---|---|---|
| 1.1 | Support Area·Bore 정의 | Area(Space) 생성 | OOTB | Space Allocation: Space Cell(Area) 생성 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p1, p7-8 |
| 1.2 | Support Area·Bore 정의 | Support Area List | Gap | 요구: AREA 1/2… 생성·수정·삭제 (Project/Name/Description); 기장·선장·선실 등 구역별 Type 설정; Min/Max Bore 입력 후 Create/Modify / 현황: Space는 3D 공간 객체 — Rule 묶음용 Area 목록 없음 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p1, p7-8 |
| 1.3 | Support Area·Bore 정의 | Area별 Bore Min/Max | Partial | Technological Table: 조건 Key·결과 컬럼 / 개발: Area 선택 → Min/Max 입력 UI, Practice 기준값 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p1, p7-8 |
| 1.4 | Support Area·Bore 정의 | Area 설정값 Export | Partial | ESE Export/Import (Table·Filter·Spec) / 개발: Area 연관 설정 전체 추출, Excel Export | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p1, p7-8 |
| 2.1 | Ancillary Selection·Type | Ancillary Catalog / Filter | OOTB | Spec 구성: Part Filter / Filter Unit | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p2-3, p9-13 |
| 2.2 | Ancillary Selection·Type | >> / << Ancillary 선택 UI | Gap | 요구: 전체 목록 - Area 사용 목록 >>/<< 추가·삭제; 선택 결과를 Area Rule에 저장 / 현황: Part Filter 편집 화면에서 조건/목록 지정 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p2-3, p9-13 |
| 2.3 | Ancillary Selection·Type | Common Spec | Partial | Table Key 조합 정의 / 개발: System Code 무관 공통 Spec, 신규 Spec 자동 반영 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p2-3, p9-13 |
| 2.4 | Ancillary Selection·Type | N/D별 Ancillary Type | Partial | Technological Table (N/D Key → Type) / 개발: Area·Spec 선택 → N/D별 Type, Apply 시 update | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p2-3, p9-13 |
| 2.5 | Ancillary Selection·Type | Specific Rules (System Code) | Gap | 요구: Spec 단위로 별도 처리할 System Code 다중 선택; 오른쪽 List로 이동, General 상태에서 Apply 시 활성 / 현황: Spec별 System Code 예외 Rule 구조 없음 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p2-3, p9-13 |
| 3.1 | Profile·Type&Size·Export | Profile Spec 선택 | OOTB | Member 패널: Standard·Shape·Size 선택 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p4-6, p14-15 |
| 3.2 | Profile·Type&Size·Export | Height 범위 정의 | Gap | 요구: Practice 기반 Max Height 구간 입력; Height별 Angle Type 분기; 범위 중복·누락 시 오류 표시 / 현황: Height 구간 Rule 테이블 없음 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p4-6, p14-15 |
| 3.3 | Profile·Type&Size·Export | Bore별 Subtype·Span/Leg·Pad | Partial | Technological Table (Bore Key) / 개발: Type&Size 전용 테이블 UI | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p4-6, p14-15 |
| 3.4 | Profile·Type&Size·Export | Main 12 / Sub Frame 66 | OOTB | Hanger: Following / Secondary Support 구조 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p4-6, p14-15 |
| 3.5 | Profile·Type&Size·Export | Practice 문건 생성 | Partial | Report Generation 템플릿 / 개발: Practice 문건 양식 Template | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p4-6, p14-15 |
| 3.6 | Profile·Type&Size·Export | 호선 간 Export / Import | Partial | Import a file (3D XML) / 개발: .data 형식, AAAA→BBBB호선 Area 재매핑 | "Area기반 Support Rule 정의 시스템 구축_R1.pdf" p4-6, p14-15 |
| 4.1 | Setting·위치·Option 지정 | Support Main Form (4탭) | Gap | 요구: Create/Modify/Utilities/Settings 단일 UI; 새로 고침(Get Work)·Design Rules 호출 / 현황: Hanger Design Action Bar에 명령 분산 | "Rule기반 Support 모델링 자동화_R1.pdf" p13-19, p25 |
| 4.2 | Setting·위치·Option 지정 | Personal Setting | Partial | Naming Rule 적용 / 개발: ZONE·Code(PA~TS)·Index·FLG Gap·Snip·Bracing | "Rule기반 Support 모델링 자동화_R1.pdf" p13-19, p25 |
| 4.3 | Setting·위치·Option 지정 | 위치 지정 (Pipe Pick) | OOTB | Following Support Management | "Rule기반 Support 모델링 자동화_R1.pdf" p13-19, p25 |
| 4.4 | Setting·위치·Option 지정 | 1차 Option | Gap | 요구: Support Dimension·Ancillary 정보 표시; Profile Pad·Weld Mark·Orthogonal to Pipe; Creation by Volume (양끝 Pipe 사이 자동 포함) / 현황: Option 체크형 생성 UI 없음 | "Rule기반 Support 모델링 자동화_R1.pdf" p13-19, p25 |
| 4.5 | Setting·위치·Option 지정 | 2차 Option | Partial | Hanger 분류 (Size / Thickness) / 개발: Offset·Subtype&Angle·Leg 위치·Flange 방향 | "Rule기반 Support 모델링 자동화_R1.pdf" p13-19, p25 |
| 4.6 | Setting·위치·Option 지정 | Special Support (Master) | Gap | 요구: Master 지정 → Include Support / Profile; Beam Support를 Pipe Support에 포함 / 현황: Support Assembly 수동 재구성 | "Rule기반 Support 모델링 자동화_R1.pdf" p13-19, p25 |
| 5.1 | Rule 기반 자동 생성 | SUPP Type 모델 구조 | Partial | Support Assembly / 개발: SUPP 신규 Type | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 5.2 | Rule 기반 자동 생성 | Support Name 체계 | Partial | Identification String 구조 / 개발: UBLT-J-A2-S6-SL2-용도 자동 조합 | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 5.3 | Rule 기반 자동 생성 | Ancillary Catalogue (545종) | OOTB | Hanger Component (Clamp / Shoe) | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 5.4 | Rule 기반 자동 생성 | Area Rule 조회 → 자동 판별 | Gap | 요구: Area·Bore·Pipe Spec → Ancillary Group/Type/재질; Height/Frame Type → Sub Frame 선택 / 현황: Engineering Specification(Head&Foot, Subtype)까지 표준 | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 5.5 | Rule 기반 자동 생성 | Sub Frame Template 적용 | OOTB | Hanger Template 인스턴스화 | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 5.6 | Rule 기반 자동 생성 | Hole 자동 생성 | Gap | 요구: Frame–Ancillary 체결 위치 SCTN에 Hole 생성; 제작도 Hole 치수와 연계 / 현황: Opening 수동 생성 | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 5.7 | Rule 기반 자동 생성 | SCTN 가공정보(NC) 추출 | Partial | Manufactured Part / IPM 생성 / 개발: SCTN NC 코드 출력 포맷 | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 5.8 | Rule 기반 자동 생성 | Rule 미해당 Warning | Gap | 요구: Rule 범위 밖 Bore/Height → Warning; 모델링하지 않고 수동 처리 안내 / 현황: Validate로 사후 검증만 가능 | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 5.9 | Rule 기반 자동 생성 | 설계 검증 / Report | OOTB | Primary Support 설계 검증 | "Rule기반 Support 모델링 자동화_R1.pdf" p1-12, p16, p20-24 |
| 6.1 | Support / Profile Modify | Move / Copy | OOTB | Robot Edit...: 좌표·증분 이동 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.2 | Support / Profile Modify | Multiple Copy (수·거리) | Partial | Advanced Copy (다중 복사) / 개발: 복사 수·거리·방향 지정 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.3 | Support / Profile Modify | Flip (Edge / Center) | Gap | 요구: Edge 또는 Center 기준 반전; Confirm 후 적용 / 현황: Robot 회전으로 수동 반전 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.4 | Support / Profile Modify | Pvol (배치 방향) | Gap | 요구: Pipe와 동일 / 수직 방향 선택; 복사·이동 방향 결정 / 현황: Robot Lock Orientation / Local Axis | "Support Utility 기능_R1.pdf" p1-27 |
| 6.5 | Support / Profile Modify | Color | OOTB | Graphic Properties 색상 선택 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.6 | Support / Profile Modify | Support Delete / Split | Gap | 요구: Support 단위 삭제·분할 아이콘; Esc로 작업 취소 / 현황: 일반 Delete / Break Profile | "Support Utility 기능_R1.pdf" p1-27 |
| 6.7 | Support / Profile Modify | Profile Size (개별/일괄) | Partial | 다중 객체 속성 편집 / 개발: Support 선택 → 하위 Profile 일괄 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.8 | Support / Profile Modify | Profile 길이조정 | Partial | Extremity / Length Handle / 개발: 지정 P-Point까지, 여러 Profile 동시 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.9 | Support / Profile Modify | Profile 추가·복사·이동 | OOTB | Point to Point + Chain mode | "Support Utility 기능_R1.pdf" p1-27 |
| 6.10 | Support / Profile Modify | Profile 연장 / Mirror Copy | Partial | Limit 객체 지정 (Up to Limit) / 개발: Mirror(회전) Copy, Bracing 자동 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.11 | Support / Profile Modify | Miter / EndCut / Cut Back | OOTB | Limit Type Miter / Trim | "Support Utility 기능_R1.pdf" p1-27 |
| 6.12 | Support / Profile Modify | Split / Merge | Partial | Break Profile / 개발: Merge, 위치 값 입력 Split | "Support Utility 기능_R1.pdf" p1-27 |
| 6.13 | Support / Profile Modify | Pad (표준/비표준) | Partial | Plate / Opening / 개발: Pad 전용 명령 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.14 | Support / Profile Modify | Snip | Partial | Scallop (Snip 대체) / 개발: Dist+Angle(I/II), Distance, Radius | "Support Utility 기능_R1.pdf" p1-27 |
| 6.15 | Support / Profile Modify | Fitting LUG / HOLE | Partial | Opening / Hole 형상 / 개발: LUG A-1~B-2, Slot Hole, 번호별 수정·삭제 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.16 | Support / Profile Modify | Miter·Snip·Snod 삭제 | Partial | EndCut Edit / Delete / 개발: Flatten End, SNOD | "Support Utility 기능_R1.pdf" p1-27 |
| 6.17 | Support / Profile Modify | Ancillary Manager | Gap | 요구: Design Rule / User 선택 연결; Zigzag·Profile-Ancillary 기준 위치 수정; 1개 / STRU 단위 삭제, Sliding Pad 수정 / 현황: Hanger Component 수동 배치 | "Support Utility 기능_R1.pdf" p1-27 |
| 6.18 | Support / Profile Modify | Update Relate (PSM) | Gap | 요구: Pipe 이동 시 Support–Ancillary Relate 일괄/개별 Update / 현황: Following Support 연관 갱신 (Estimate) | "Support Utility 기능_R1.pdf" p1-27 |
| 7.1 | 생산정보·BOM·Utility | Relate Pipe / Pvol 일괄 삭제 | Gap | 요구: Support에 연결된 Pipe 호출; Support 공간 밖 Pvol 일괄 삭제; Angle 높이 치수 확인 / 현황: 전용 기능 없음 | "Support Utility 기능_R1.pdf" p28-46 |
| 7.2 | 생산정보·BOM·Utility | Support No. 정렬 | Partial | Naming Rule 재적용 / 개발: Group Code·Start No.·Sort X/Y | "Support Utility 기능_R1.pdf" p28-46 |
| 7.3 | 생산정보·BOM·Utility | 생산정보 등록 | Gap | 요구: Zone·Paint·Stage·제작도/설치도·Unit No.; PE Block·후처리(PT/PS/GP…) 입력; 목록 클릭 시 자동 Zoom / 현황: 속성 편집으로 개별 입력 | "Support Utility 기능_R1.pdf" p28-46 |
| 7.4 | 생산정보·BOM·Utility | BOM 전송 (SAP) | Gap | 요구: 부서·분야 Code, Rev 기준 Create/Over Write/Replace/Cancel; 물량유형 PA/AN/AR, Excel Report / 현황: 3DEXPERIENCE–ERP 연계 별도 | "Support Utility 기능_R1.pdf" p28-46 |
| 7.5 | 생산정보·BOM·Utility | 설계변경 유형 관리 | Gap | 요구: 현상·원인 분류 Code (CA01~, DA01~); 원인 근거 문서번호, 물량유형 매핑 / 현황: Change Action 일반 기능 (Estimate) | "Support Utility 기능_R1.pdf" p28-46 |
| 7.6 | 생산정보·BOM·Utility | Stiffener Modeling | Partial | Stiffener on Free Edge / 개발: H-BEAM 보강 위치 자동, Size Auto/Key-in | "Support Utility 기능_R1.pdf" p28-46 |
| 7.7 | 생산정보·BOM·Utility | No-Paint FITT | Gap | 요구: Negative Cylinder 3D 심볼로 도장보류 범위; ANG·H-BEAM + TUBE·CHAN 지원, 생성/삭제 / 현황: HWO 표기: 공통항목에 포함 | "Support Utility 기능_R1.pdf" p28-46 |
| 7.8 | 생산정보·BOM·Utility | Image Upload / Insert Fixing | Gap | 요구: DX Viewer용 Detail 이미지 (Standard/Local); 가접(TagWeld) 심볼 생성, Model Editor 위치 변경 / 현황: Document 첨부 (Estimate) | "Support Utility 기능_R1.pdf" p28-46 |
| 7.9 | 생산정보·BOM·Utility | Annotation Model / Preview | Partial | Workshop Document (Annotation) / 개발: SNOD Text, Type별 Preview | "Support Utility 기능_R1.pdf" p28-46 |
| 8.1 | 제작도 자동 생성 (2D/3D) | Support Drawing UI | Partial | Drawing Catalog / Drawing Rule / 개발: Dept·Form·Option, DB-Model 중량 Check | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |
| 8.2 | 제작도 자동 생성 (2D/3D) | 3/4 View + ISO 자동 | Partial | Views Automation / View Rules / 개발: 형상별 View 수·ISO Orientation | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |
| 8.3 | 제작도 자동 생성 (2D/3D) | Auto Dimension / White Space | Partial | Zero Point 기준 치수 / 개발: Dimension·Symbol·Label White Space | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |
| 8.4 | 제작도 자동 생성 (2D/3D) | PartList 자동 / Column 정의 | Partial | Title Block Rule (EKL Action) / 개발: Profile=길이, Fixing·Plate=개수 | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |
| 8.5 | 제작도 자동 생성 (2D/3D) | PartList 포함조건 UI | Gap | 요구: 호선별 Row 포함 조건 (예: BEARING_PLATE); Column 추가를 사용자 레벨 UI로 설정 / 현황: Table Template 관리자 편집 | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |
| 8.6 | 제작도 자동 생성 (2D/3D) | No. / View Symbol 매핑 | Partial | Balloon / Annotation / 개발: PartList No. 자동 매핑 | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |
| 8.7 | 제작도 자동 생성 (2D/3D) | Snip · R · Hole 표기 | Gap | 요구: 40x40 Snip → S40, R값 표기; 체결재 Hole 치수 2D/3D 표기 / 현황: Generated Dimension 후 수기 편집 | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |
| 8.8 | 제작도 자동 생성 (2D/3D) | PartList Length (원자재) | Gap | 요구: 가공 전 원자재 Total Length로 표기 / 현황: 모델 길이 기준 표기 | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |
| 8.9 | 제작도 자동 생성 (2D/3D) | 3D 제작도 + ! Annotation | Partial | 3D Annotation / MBD View / 개발: ! 버튼 → Annotation·Image 출력 | "Support 제작도 자동화(2D, 3D).pdf" p1-12 |

## V2 추가 (2026-10-01): Gap 상세 — HWO 원문 페이지 매핑

- Output: OUTPUT\STORYBOARD_STEP\..._V2.pptx (55 slides, Gap 상세 37장: HWO 원문 페이지 1장 = 슬라이드 1장)

| Gap 항목 | HWO 원문 페이지 | 개발 범위(제안, Derived) |
|---|---|---|
| Support Area List | R1 Area기반 Rule p8, R1 Area기반 Rule p1 | Support Area 객체/테이블 (Name, Description, Type, Min/Max Bore); Create / Modify / Delete UI + Excel Export; Area 연관 Rule 일괄 추출 |
| >> / << Ancillary 선택 UI | R1 Area기반 Rule p9, R1 Area기반 Rule p2 | Area 선택 → 전체 / 선택 이중 목록 UI; 선택 결과를 Area Rule(Part Filter)로 저장 |
| Specific Rules (System Code) | R1 Area기반 Rule p13, R1 Area기반 Rule p12 | Specific Rules 탭 (Spec → N/D별 Type → System Code 멀티 선택); Common Rule 대비 우선순위 처리 |
| Height 범위 정의 | R1 Area기반 Rule p15, R1 Area기반 Rule p5 | Support Type & Size 테이블 UI (Area × Main Type × Height × Bore); 범위 중복·누락 검증; Sub Frame Template 매핑 |
| Support Main Form (4탭) | R2 Rule기반 모델링 p13 | Support Modeling System 단일 Form (4탭); Code / Zone / Index 체계 연계 |
| 1차 Option | R2 Rule기반 모델링 p17, R2 Rule기반 모델링 p18 | Create 탭 Support Option 체크박스; Volume 내 Pipe 자동 검색 |
| Special Support (Master) | R2 Rule기반 모델링 p25 | Master 지정 및 Support / Profile 병합 명령 |
| Area Rule 조회 → 자동 판별 | R1 Area기반 Rule p7, R2 Rule기반 모델링 p16 | Area Rule 조회 엔진 (EKL / CAA); Pipe Spec·Bore·Height → Ancillary Group/Type/재질·Sub Frame 결정 |
| Hole 자동 생성 | R2 Rule기반 모델링 p16, Support 제작도 p9 | Ancillary 배치 시 SCTN Hole 자동 생성 (Ancillary 규격 기반 직경); Ancillary 이동·삭제 시 Hole 연동 |
| Rule 미해당 Warning | R2 Rule기반 모델링 p16 | 생성 전 Rule 매칭 검사 + Warning 메시지, 생성 중단 |
| Flip (Edge / Center) | R3 Support Utility p3 | Edge / Center 기준 Flip 명령 |
| Pvol (배치 방향) | R3 Support Utility p4 | Support별 Pvol(방향 기준) 속성 및 설정 명령; Move / Copy 명령과 연동 |
| Support Delete / Split | R3 Support Utility p2, R3 Support Utility p1 | Support 단위 Delete(하위 Profile·Ancillary 포함) / Split 명령 |
| Ancillary Manager | R3 Support Utility p27 | Ancillary Manager 대화상자 (연결·삽입·조회·삭제) |
| Update Relate (PSM) | R3 Support Utility p27 | Pipe 변경 시 Support–Ancillary Relate 일괄 / 개별 갱신 |
| Relate Pipe / Pvol 일괄 삭제 | R3 Support Utility p28 | Utilities 탭 명령군 |
| 생산정보 등록 | R3 Support Utility p30, R3 Support Utility p31 | Insert Support Information 대화상자; 공종 Code 테이블 (P31~P3A, A11~A16 …) |
| BOM 전송 (SAP) | R3 Support Utility p32 | BOM 전송 UI + SAP I/F |
| 설계변경 유형 관리 | R3 Support Utility p33 | 설계변경 Code 테이블 + DB 생성 시 연계 |
| No-Paint FITT | R3 Support Utility p35, R3 Support Utility p41 | No-Paint FITT 생성 / 삭제 명령 (공통항목과 통합 협의) |
| Image Upload / Insert Fixing | R3 Support Utility p42, R3 Support Utility p44 | Annotation Utility (Image 업로드 · TagWeld 심볼) |
| PartList 포함조건 UI | Support 제작도 p4, Support 제작도 p3 | PartList 설정 UI (Column · Row 조건, 호선별 저장) |
| Snip · R · Hole 표기 | Support 제작도 p7, Support 제작도 p9 | Support 전용 표기 Rule (Snip / R / Hole) |
| PartList Length (원자재) | Support 제작도 p10 | Profile 원자재 길이 계산 (Miter·Snip 이전 길이) 속성 |
