---
Source File: D:\Program\Korean (CATIA R2026x User Assistance) + Claude\의장\SIL\Req from HWO\의장\*.pdf
Source Type: HTML Help / HWO 요구사항 PDF
Scan Status: DEEP_INDEXED (선실 8 UC 관련 페이지만)
Scan Date: 2026-10-02
Topics: 선실(Accommodation) Use Case Fit/Gap, StoryBoard V2
Keywords: Space Allocation, Buildings Space Planning, Building 3D Design, Insulation Design, Wall, Stair, Railing, Ceiling, Flooring
---

# 선실 8 UC — HWO 요구 항목 vs CATIA 매뉴얼 Fit/Gap (Derived)

판정 기준: OOTB=매뉴얼 확인 표준 기능 / Partial=표준+보완 개발 / Gap=표준 기능 없음. 이미지 "closest"=같은 앱의 가장 가까운 그림.
참고: 선실 기능은 건축용 앱(Buildings Space Planning / Building 3D Design) 기능을 근거로 판정 — 선박 Accommodation 전용 앱 매뉴얼 아님(Derived).

| UC | Step | 요구 항목 | 판정 | CATIA 기능 | 매뉴얼 페이지 | 이미지 | 개발 필요 | Req page |
|---|---|---|---|---|---|---|---|---|
| OUT-109 | 1 | Building Spec 입력·인식 | Gap | — | - | - | AI 문서 인식 (Spec → Item List) | p1 |
| OUT-109 | 2 | Room Area·Cabin Class 입력 | OOTB | Space Reference 속성 | SplUserMap/spl-t-SpaceRefAttrib.htm | SplUserImages/spacereference02.png (closest) | - | p1 |
| OUT-109 | 3 | Class별 Item·수량 기준 등록 | Partial | Importing Space Requirements | LbdUserMap/lbd-t-importing-space-requirements.htm | LbdUserImages/lbd-UiDocSpaceProgram.png (closest) | Spec 인식 결과 → Requirement 변환 | p1 |
| OUT-109 | 4 | 표준 가구 배치 (Bottom Origin) | Partial | Component-based Design (Instantiation) | Be3dUserMap/pattern-t-ContentSpecificationDefine.htm | LbdUserImages/lbd-relativepositioning1.png (closest) | Class별 표준 배치(미러 포함) 구축 | p1 |
| OUT-109 | 4 | 동일 Class Room 일괄 배치 | Gap | — | - | - | Class 기준 일괄 배치 Logic | p1 |
| OUT-109 | 5 | 배치 검토·수정 | OOTB | Robot으로 객체 조작 | ComUserMap/com-t-Robot-ObjectManip.htm | ComUserImages/robot_object_manip01.png | - | p1 |
| OUT-111 | 1 | Room별 Area(Volume) 모델 | OOTB | Space Cells (Cutting Elements) | SplUserMap/spl-t-Create-SpaceCells.htm | SplUserImages/spacecell01.png | - | p1 |
| OUT-111 | 2 | Fire Category 입력 | Partial | Space Reference Extension 속성 | SplUserMap/spl-t-Extensions-Define.htm | SplUserImages/wn-SpaceExtensionsManager.png (closest) | Fire Category 속성 정의 | p1 |
| OUT-111 | 3 | SOLAS Fire Integrity 판정 | Gap | — | - | - | Fire Integrity Rule 엔진 | p1 |
| OUT-111 | 3 | Insulation 자동 생성·450mm 연장 | Partial | Creating Surface Insulation | InsUserMap/ins-t-GenericSurface-Insulation.htm | InsUserImages/wn-Insulation-Layer-Sets.png (closest) | Rule 기반 자동 생성 | p1 |
| OUT-111 | 4 | 방향·자재 변경 (45T→60T) | OOTB | Managing Insulation Layers | InsUserMap/ins-t-Insulation-Manage.htm | InsUserImages/wn-Insulation-Layer-Management.png (closest) | - | p1 |
| OUT-111 | 5 | 2D Hatching Symbol 변환 | Partial | Generating Hatched Areas from 3D | GdrUserMap/gdr-t-ViewModification-GenerateHatchedAreas.htm | GdrUserImages/hatchedarea01.png | Fire Class별 Symbol 규칙 | p2 |
| OUT-111 | 6 | Material별 물량 산출 | Partial | Report of Space Objects | SplUserMap/spl-t-Generate-ReportOfObject.htm | SplUserImages/wn-SpreadsheetNLS.png (closest) | Insulation 물량 Report 양식 | p1 |
| OUT-116 | 1 | Stairway Trunk Area 지정 | OOTB | Creating Stairwells | Be3dUserMap/be3d-t-Stairwell-Create.htm | LbdUserImages/lbd-Stairwell-Walls.png (closest) | - | p1 |
| OUT-116 | 2 | Deck 높이·Platform Size | Partial | Adding a Landing | LbdUserMap/lbd-t-Landing-Adding.htm | LbdUserImages/lbd-StraightStairLanding.png | 선박 Deck 기준 높이 입력 | p1 |
| OUT-116 | 3 | Step 폭·높이 | OOTB | Adding a Straight Stair | LbdUserMap/lbd-t-Adding-Stairs.htm | LbdUserImages/lbd-StraightStairs.png | - | p1 |
| OUT-116 | 3 | Handrail with Stanchion | Partial | Creating Railings | Be3dUserMap/lbd-t-RailingsCreate.htm | - | 선박 Stanchion 표준 | p1 |
| OUT-116 | 4 | Deck별 Unit 일괄 생성 | Gap | — | - | - | Stairway Unit Template | p1 |
| OUT-119 | 1 | Steel Wall 지정 (다중) | Partial | Creating Walls from a Profile or a Body | Be3dUserMap/be3d-t-CreateWall.htm | LbdUserImages/lbd-ExtractedWallCorner.png (closest) | Steel Wall 기준 Offset Line | p1 |
| OUT-119 | 2 | Lining Depth·Material·Height | Partial | Wall Options | LbdUserMap/lbd-r-wall-options-db.htm | LbdUserImages/lbd-PanelOffset.png (closest) | 선박 Panel Material Library | p1 |
| OUT-119 | 3 | Line별 Panel 생성 (병합 X) | OOTB | Creating Walls by Drawing | Be3dUserMap/be3d-t-DrawWall.htm | LbdUserImages/lbd-PanelWall-create.png (closest) | - | p2 |
| OUT-119 | 4 | 다중 Modify·연장 | Partial | Changing Wall Thickness | BespUserMap/lbd-t-Changing-WallThickness.htm | LbdUserImages/lbd-CurtainWall-BlueHandle.png (closest) | 연장 3방식 혼합 UI | p2-3 |
| OUT-119 | 5 | Panel Cutting | OOTB | Splitting Geometry | Be3dUserMap/be3d-t-Geometry-Split.htm | CivilUserImages/MultipleSplit2.png | - | p4-5 |
| OUT-120 | 1 | From/To 지정 Rail 생성 | OOTB | Creating Railings | Be3dUserMap/lbd-t-RailingsCreate.htm | - | - | p1 |
| OUT-120 | 2 | 높이·Bracket 균등 배분 | Partial | Railing 옵션 (Post 간격) | Be3dUserMap/lbd-t-RailingsCreate.htm | - | Bracket 균등 배분 Rule | p1 |
| OUT-120 | 4 | 간섭 구간 Cutting·반대면 생성 | Gap | — | - | - | 간섭 판정·반대면 생성 | p1 |
| OUT-120 | 5 | 6m 분할·Deck별 Report | Gap | — | - | - | 물량 Report 개발 | p2 |
| OUT-122 | 1 | Bulkhead/Deck 면 다중 지정 | OOTB | Creating Surface Insulation | InsUserMap/ins-t-GenericSurface-Insulation.htm | InsUserImages/wn-Insulation-Layer-Sets.png (closest) | - | p1 |
| OUT-122 | 2 | 표준 Material·Multi-Layer | OOTB | Insulation Layer Model | InsUserMap/ins-c-LayerModel-overview.htm | InsUserImages/I_Ins_Insulation_Layer_Model.png | - | p1 |
| OUT-122 | 3 | 부재 Insulation 동시 생성 | Partial | Insulation Template for Profile | InsUserMap/ins-c-InstantiateInsulationTemplate.htm | InsUserImages/Ins_Generic_ProfileInsu01.png | Material별 Mold 형상 Template | p1 |
| OUT-122 | 4 | 끝단 연장/축소 | OOTB | Managing Insulation Extenders | InsUserMap/ins-t-InsulationExtender-Manage.htm | InsUserImages/Ins_Panel_Insulation02.png (closest) | - | p1 |
| OUT-124 | 1 | Layer별 Material·두께 | Partial | Create a Flooring | LbdUserMap/lbd-t-Coverings-Creating.htm | InsUserImages/wn-Specifying-Raw-Materials.png (closest) | 선박 Deck Covering Material Tool | p1 |
| OUT-124 | 2 | 적용 Area(바닥면) 지정 | OOTB | About Floorings | LbdUserMap/lbd-c-Covering-About.htm | - | - | p1 |
| OUT-124 | 3 | 바닥→상부 Layer 생성 | Partial | Insulation Layer Model (다층) | InsUserMap/ins-c-LayerModel-overview.htm | InsUserImages/wn_Insulation_Layer_Model.png (closest) | Covering Layer 적층 생성 | p1 |
| OUT-124 | 4 | Material·면적·Volume 속성 | Partial | Space Properties | LbdUserMap/lbd-c-About-SpaceProperties.htm | LbdUserImages/lbdUiDocSpaceBrowser.png (closest) | 속성 자동 계산 | p1 |
| OUT-125 | 1 | 바닥면 지정 (Covering 상단) | Partial | Creating a Ceiling | LbdUserMap/lbd-t-Ceiling-Creating.htm | SplUserImages/Top_Bottom_Faces_01.png (closest) | Covering 면 기준 지정 | p1 |
| OUT-125 | 2 | Height·Material(두께) | OOTB | About Ceilings | LbdUserMap/lbd-c-Ceilings-About.htm | - | - | p1 |
| OUT-125 | 3 | Ceiling Panel 생성 | OOTB | Creating a Ceiling | LbdUserMap/lbd-t-Ceiling-Creating.htm | - | - | p1 |
| OUT-125 | 4 | Cutting / Decompose | OOTB | Splitting Geometry | Be3dUserMap/be3d-t-Geometry-Split.htm | CivilUserImages/MultipleSplit2.png | - | p1 |
