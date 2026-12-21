---
Source File: MD/INDEX/CATIA_MANUAL_APP_TOC.md (D:\Program\Korean\<App>Map\structure.xml, R2026x) + MD/DEEP_INDEX/CATIA_STRUCTURE_PROFILE_MEMBER.md + HQ workshop StoryBoard UC-04 V7 KOR / UC-05 V4 KOR + OUTPUT/PPT/HWO_SteelOutfitting_AsIs_ToBe_RnD_Workshop_v02.pptx (ER 표)
Source Type: CATIA 매뉴얼 목차(TOC Level 1–2) + StoryBoard + 기존 발표자료
Scan Status: DEEP_INDEXED (철의장 Beam/Plate 기능 4개 앱 비교 범위만)
Scan Date: 2026-10-09
Topics: 철의장 통합 앱 제안, Beam/Plate 기능 비교, Structure Design(SDD), Building and Civil Structures Design(BESP), Steel Outfitting Design(SOF), Steel Connection Design(SCD)
Keywords: Member, Plate, Panel, EndCut, Miter, Limit, Break, Split, Merge, GENSEC, Opening, Hole pattern, Cope, Base Plate, Clip Angle, Gusset, Connection Assembly, Weld, Fastener, Railing, Stairwell, Handle, Robot
Used by: OUTPUT/PPT/HWO_SteelOutfitting_UnifiedApp_RnD_Proposal_v01.pptx
---

# 철의장 Beam/Plate 기능 — 4개 앱 비교 (Derived, 매뉴얼 목차 기준)

## 앱 매핑 (사용자 표현 → 매뉴얼 앱)
| 사용자 표현 | 매뉴얼 앱 | Map | 근거 |
|---|---|---|---|
| Structure Detail Design | Structure Design | SddUserMap (CATSDD_AP), 263 topics | Confirmed |
| Building Design | Building and Civil Structures Design (Steel Detailing 포함) — Building 3D Design(Be3dUserMap)은 Railing/Stairwell 위주 | BespUserMap | **Confirmed** (2026-10-12 사용자 확인: "Building" = "Building Design" = "Building & Civil Structures Design" 같은 앱) |
| Steel Outfitting | Steel Outfitting Design | SofUserMap (CATSOF_AP), 89 topics | Confirmed (2026-10-09 D:\Program\Korean\SofUserMap 본문 확인) |
| Steel Connection | Steel Connection Design | CATScdUserMap (CATSCD_AP), 56 topics | Confirmed |

## 기능 비교 (● 있음 / ◐ 일부 / – 목차에 없음 / ? 확인 필요)
| 기능 | SDD | BESP | SOF | SCD | 근거 topic |
|---|---|---|---|---|---|
| Member 생성 방식 | ● 5종 + Chain | ● Column/Beam/Brace, Grid 기반 | ? | ◐ Curve·2 Points | sdd-t-Beams-*, besp-m-Beams-sb, catscd-m-Members-sb |
| Section Spec·Anchor·Twist | ● | ◐ Structural Parameters | ? | ◐ | sfd-m-ad-Section-sb, sdd-t-Beams-Twist |
| 끝단 Limit·EndCut·Miter·Trim | ● Limit Type 11종(Miter 포함), EndCut, Profile Trim | ◐ Cope Tool | ? | ◐ Extremity Manager | sfd-c-Beams-About, sdd-t-Connections-EndCut, besp-t-Using-CopeTool |
| Member Split/Break | ◐ Break Profile(절단 객체: 평면·곡선·면·Stiffener·Plate — member 기준 불가) | ● Splitting a Steel Member | ? | – | sfd-t-SplittingObjects-BreakStiffener, besp-t-Create-MemberSplit |
| Plate Split | ● Break Panel/Plate(절단: 선·평면·면·Structure 객체 Support), Seam(Split Plate) | – | ? | – | sdd-t-PanelPlate-Break, sfd-t-SplittingObjects-SeamPlate |
| Member Merge | – | – | ? | – | 본문 검색(SDD Operation/Detail/Function ActBar, wn, EKL Methods, BESP Steel/SteelDetailing ActBar·wn)에서 Merge 명령 없음 (2026-10-09) |
| 곡 부재(GENSEC·Radius) | – (세그먼트별 Member) | – | ? | – | UC-04 ② |
| Plate/Panel 생성 | ● Panel/Plate, Parametric Plate/Panel, Bracket | ◐ Grid/Member-driven Plate, User Pattern | ? | ◐ 직사각형·L형 Connection Plate | sdd-m-PanelandPlate-sb, besp-t-CreatingGridDrivenPlates, catscd-m-Component-Plates-sb |
| Sketch 기반 자유형상 Plate | – | – | ? | – | UC-05 ② |
| Opening·Hole | ● Opening(Plate/Profile), Slot, Scallop | ● Creating Holes | ? | ● Hole Pattern(사각·원형·Custom) | sfd-m-Opening-sb, besp-t-Create-Holes, catscd-m-Component-Holes-sb |
| Detailing 부품 | ◐ Bracket, Stiffener(Free Edge), Flange, Coping | ● Base Plate, Stiffener, Clip Angle, Member-driven Plate | ? | ● Gusset/Plate Connection | besp-m-SteelDetailing-sb, catscd-m-Assembly-Create-sb |
| 연결부 재사용(Assembly/Template) | ◐ Engineering Template | ◐ Steel Connections | ? | ● Connection Assembly 정의·Instantiate | catscd-m-Assembly-Instantiate-sb, sdd-m-EngineeringTemplates-sb |
| Weld·Fastener | ◐ Structure Fastener | – | ? | ● Weld Component, Fastener 생성 | catscd-t-Component-Weld-Create, catscd-t-Fastener-FastenerGenerate |
| 철의장품(Ladder·Stair·Handrail·Grating) | – | ◐ Railings, Stairwells | ● (Assumption, 앱 명칭) | – | lbd-t-RailingsCreate, besp-t-Stairwell-Create |
| 편집 Handle | ◐ Extremity/Length/Angle Handle (끝점 Snap·2Direction 없음) | ◐ 다중 Member 편집 | ? | – | sfd-r-ui-Manipulator |
| 도면·Report·Naming | ● Drafting Wizard, Report, Naming Rule | ◐ 2D View, Structure Estimator, SDNF | ? | ◐ | sfd-m-ViewGeneration-sb |
| NC·생산 연계 | ◐ DELMIA Part Planning·Workshop Document(Profile XML) | – | ? | – | DelDstUserMap |

## HWO 요구 대비 (StoryBoard UC-04 V7 / UC-05 V4, Derived)
- UC-04 Profile 13 작업: OOTB 4, OOTB/GAP 4, GAP 5 (보정 후) → R&D 요청 8건(① 통합 UI ② GENSEC ③ Miter 자동 ④ Snap to Point ⑤ 끝점 Handler ⑥ Split(member 참조) ⑦ Merge ⑧ Beta-angle 증분)
- UC-05 Plate 9 작업: OOTB 2, OOTB/GAP 1, GAP 6 (보정 후) → R&D 요청 7건(① Panel&Hole UI ② Sketch 기반 Plate ③ Plate Routing Handler ④ Offset Line ⑤ Split PANE ⑥ PAVE Handler ⑦ Snip·Fillet·Line to Arc)
- 합계 22 작업: OOTB 6 (27%), OOTB/GAP 5 (23%), GAP 11 (50%); R&D 요청 15건
- 2026-10-09 보정: Split(UC-04 ⑥)·Split PANE(UC-05 ⑤)을 GAP → OOTB/GAP로 변경 (Break Profile·Break Panel/Plate·Seam 존재, member 기준 분할·지점 Pick 방식은 없음). BESP Member Split은 위치점+Gap·Angle·Lateral Offset으로 보조 형상 없이 분할. Merge는 매뉴얼에 없음 — ER180832(Split & Merge) Answered 답변 내용 확인 필요
- 15건 공통 능력 분류: 통합 UI 2 / Handler 4 / 형상 편집 연산 6 / 곡 부재 1 / 생성 자동화 2

## 관련 ER (ER status by Requirement_20260902, 기존 발표자료 v02 표)
ER183526 Profile Modeling & Modify (Answered), ER183519 Connection Endcut·Miter (Answered), ER183523 Structure Hole (Answered), ER180832 Split & Merge (Answered), ER183527 Plate Modeling & Modify (작성·제출). 공통: ER179996 Handler(UC-14, 상태 미확인).

## 확인 필요
- SOF 실제 기능 범위 (매뉴얼 미설치)
- 앱 간 Member/Plate 객체 호환(한 앱에서 만든 객체를 다른 앱 명령으로 편집 가능한지)


## Steel Outfitting Design (SofUserMap) — Deep Index (Confirmed, 2026-10-09)
- 개요(sof-c-ov): 철의장 Component 생성·배치, Covering, Steel Outfitting System(Handrail·Catwalk·Windscreen), Foundation, Report, Drawing, 중량/COG
- Action Bar: Component(Standard/Contextual Definition·Instantiation, Engineering Connection) / Function(Panel·Plate·Parametric Plate·Stiffener·SFE·Member 5종) / Detail(Opening on Panel·Plate·Profile) / Operation(Structure Fastener, Advanced Copy) / Grid / Geometric Operations(Point·Line·Plane·Sweep·Extrude·Join·Split·Trim 등)
- Limit Type(sfd-c-Beams-About): Miter 등 포함. EndCut·Break Profile·Break Plate·Bracket·Slot·Flange·Member Trim 명령은 SOF Action Bar에 없음 (TOC에 Seam만 있음)
- Foundation(sof-t-Create-Foundation): Compass로 Structure Design 전환 후 Beam-Curve·End Cut 사용
- Standard Component 배치(sof-t-Position-StandardComponents): Host Type(Point·Axis·Surface·Curve), Robot, Snap Plane, Engineering Connection, Catalog/Library Browser
- Steel Outfitting System: 기능(Base Curve + UDF/Power Copy, GSD) → 상세(Stanchion·Rail Holder Detail Outfitting Product를 Profile에 배치)
- 표준 절차(sof-t-Technique): Product Finder → Part Design Essentials → Generative Wireframe & Surface → Engineering Templates → Structure Design(Foundation EndCut) → Drafting → Quality Rules Reuse
- What's New R2025x GA: "Now you can create structure elements such as panels, plates, stiffeners in Steel Outfitting Design. You no longer need to switch to Structure Design." (Operation·Detail·Geometric Operation 섹션 추가) → 통합 앱 기반으로 SOF 제안 근거
- Ladder·Stair 전용 명령은 매뉴얼에 명시 없음 (Component로 처리 추정 — 확인 필요)


## ER180832 반영 가정 (2026-10-09, v04)
- Merge(Plate·Member)와 Split 시 Assembly BOM 재생성은 ER180832 범위 → 반영 가정 시 Merge OOTB, 22 작업 OOTB 7(32%)·OOTB/GAP 5·GAP 10. 상세: MD/DEEP_INDEX/ER180832_SPLIT_MERGE.md

## 현업 검토 반영 (2026-10-10, 사용자 v06 코멘트 → 발표 v07)
- 명칭: "Structure Detail Design" → "Structure Design"
- Sketch 기반 Plate: Panel은 명령 안에서 Sketch를 Limits로 생성 가능, Plate는 사전 Sketch 필요. Steel Connection(Connect Plate)·Building & Civil도 Sketch 기반 Plate 지원 → 4개 앱 모두 ●, UC-05 ② OOTB
- Detailing(Bracket·Base Plate·Clip): Structure Design·Steel Connection 모두 Bracket 기능으로 지원 → SDD·SOF ●. Parametric Panel(기존 Bracket 개념): R2026x부터 전체 DB에서 Structure Contour 검색, 첫 검색 약 5분, Catalog 방식 폐지 → Library 구축 권장
- SOF 한계 정정: "EndCut·Break·Bracket 없음"은 틀림 → "Structure Design의 Profile Trim(3개 이상 Miter 시 필요) 사용 불가 에러 — Structure Design 전환"
- SOF Data Setup은 Structure Design과 공유 → 선체용 Built-up Profile도 함께 표시
- Building(BESP): Feature 기반 Member, Change Level of Development로 PLM Object Publish, Object Type Content 사전 필요, Grid 기반, Data Setup 없음, Feature 단계 Miter 없음
- Steel Connection: Feature(3D Part)·PLM Object(Physical Product) 모두 지원, Profile을 Data Setup 대신 6tags 검색(형상 변경 시 재검색), Base Plate·Clip은 Parametric Profile Member 필요(Component Family 불가)
- Fit/Gap 재계산: 22 작업 OOTB 7(32%)·OOTB/GAP 5(23%)·GAP 10(45%); ER180832 가정 시 OOTB 8(36%)·GAP 9; 신규 개발 13건(Merge=ER, Sketch Plate=Panel)


## 발표 v09 반영 (2026-10-12)
- 앱 명칭 통일: 문서 전체 "Building Design" 사용, 정식 명칭(Building & Civil Structures Design)은 슬라이드 4 본문·노트에 1회 표기
- 정정: ER183529 = OUT-093 Platform 모델링 자동화 (ER 매핑표 v07 ER_List, Confirmed) — Handrail·Ladder(OUT-096·098) ER 아님 → 슬라이드 8에서 ER 표기 제거
- CAD7_UC1 Steel Outfitting ER 7건: ER180832·183519·183523·183526·183529 Answered, ER183527·183922 Drafted (Beam/Plate 관련 5건 중 4건 Answered)
- 미결(현업 확인 필요): Pump Seat ⑦ Base Plate·Clip을 Building Design에서 처리하는 근거 (Structure Design도 Bracket으로 지원 → 앱 전환 2회 가능성), Steel Outfitting Member Split "–" vs Break 지원, 슬라이드 5 "3D Grid는 Feature 단위에서 Steel Outfitting 기능 사용" 의미
