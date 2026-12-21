---
Source File: D:\Program\Korean (CATIA R2026x User Assistance) + Claude\의장\SIL\Req from HWO\의장\*.pdf
Source Type: HTML Help / HWO 요구사항 PDF
Scan Status: DEEP_INDEXED (철의장 9 UC 관련 페이지만)
Scan Date: 2026-10-02
Topics: 철의장(Steel Outfitting) Use Case Fit/Gap, StoryBoard V2
Keywords: Structure Design, Member, End Cut, Opening, Split by Volume, Naming Rule, Engineering Template, Drafting BOM, Balloon
---

# 철의장 9 UC — HWO 요구 항목 vs CATIA 매뉴얼 Fit/Gap (Derived)

판정 기준: OOTB=매뉴얼 확인 표준 기능 / Partial=표준+보완 개발 / Gap=표준 기능 없음. 이미지 "closest"=같은 앱의 가장 가까운 그림.
참고: Steel Outfitting 전용 앱 매뉴얼이 아니라 Structure Design / Structure Functional Design / Drafting 기능을 근거로 판정 (Derived).

| UC | Step | 요구 항목 | 판정 | CATIA 기능 | 매뉴얼 페이지 | 이미지 | 개발 필요 | Req page |
|---|---|---|---|---|---|---|---|---|
| OUT-088 | 1 | Category별 Symbol Library | Partial | Engineering Symbols (사용자 정의) | GdrUserMap/standards-t-ad-EngineeringSymbolsCustomize.htm | StandardImages/engineeringsymbolslistcusto.png | 선박 Safety Symbol Library 구축 | p1 |
| OUT-088 | 2 | Symbol Preview·배치 | OOTB | Instantiating a 2D Component | GdrUserMap/gdr3dmaster-t-2DComponents-2DComponentInstantiate.htm | Gdr3DMasterImages/detailditto05.png | - | p1 |
| OUT-088 | 3 | Counting 대상 선택 (다수/그룹) | Partial | Performing an Advanced Search | GdrUserMap/gdr3dmaster-t-Annotations-AdvancedSearch.htm | - | 그룹 단위 선택 Filter | p1 |
| OUT-088 | 4 | Symbol List 자동 작성 | Partial | Bill of Materials (Drawing) | GdrUserMap/gdr3dmaster-t-Annotations-BillofMaterialCreate.htm | Gdr3DMasterImages/billofmaterialcreation01NLS.png | Symbol Counting·구역 집계 Table | p1 |
| OUT-088 | 5 | Layout Symbol–3D 모델 연동 | Gap | — | - | - | Symbol ↔ 3D Object Link | - |
| OUT-091 | 1 | 분할 면·공간 정의 (동일 UI) | Partial | Split by Volume Process | SddUserMap/sfd-c-PB-AboutSplitbyVolumeProcess.htm | SfdUserImages/AboutSplitbyVolumeProcess01NLS.png | Split·정의 UI 통합 | p2 |
| OUT-091 | 2 | 교차 Profile/Plate 물리 분할 | OOTB | Breaking Panels and Plates | SddUserMap/sdd-t-PanelPlate-Break.htm | SfdUserImages/breakplate01.png (closest) | - | p1 |
| OUT-091 | 3 | 비교차 Part Hierarchy 이동 | Gap | — | - | - | Hierarchy 자동 재배치 | p1 |
| OUT-091 | 4 | Merge (Part·Structure 병합) | Gap | — | - | - | Merge 기능 개발 | p1 |
| OUT-093 | 1 | Main/Sub Frame 생성 | OOTB | Creating a Member Using a Curve | SddUserMap/sdd-t-Beams-Curve.htm | SfdUserImages/wnBeamCurve01_NLS.png | - | p2 |
| OUT-093 | 1 | Frame 연결 방식 설정 | Partial | Limiting a Member Extremity | SddUserMap/sdd-t-Member-Trim.htm | SddUserImages/Profile_Trim_01.png | 연결 방식 Template | p2 |
| OUT-093 | 2 | Grating Pane Spec 표시 | Partial | Creating a Plate | SddUserMap/sdd-t-Plate-Create.htm | SddUserImages/plate01NLS.png | Grating 속성·표시 | p3 |
| OUT-093 | 3 | Grating Split / Nesting / Merge | Gap | — | - | - | Grating Nesting 개발 | p4-7 |
| OUT-093 | 4 | Grating Hole·방향 Symbol | Partial | Creating Standard Openings | SddUserMap/sdd-t-Opening-Standard.htm | SddUserImages/standardopening01.png | 방향 Symbol 편집 | p8-9 |
| OUT-093 | 5 | Bracing 모델링 | OOTB | Creating a Member Using Two Points | SddUserMap/sdd-t-Beams-Points.htm | SfdUserImages/wnBeamPointPoint01_NLS.png | - | p10 |
| OUT-093 | 6 | Auto Naming | OOTB | Applying Naming Rule | SddUserMap/sdd-t-NamingRule.htm | - | - | p11 |
| OUT-095 | 1 | Overhaul 대상 조건 추출 | Partial | Find... (Advanced Mode) | ComUserMap/com-t-Select-AdvancedModeFind.htm | - | 조건 Template | p1 |
| OUT-095 | 2 | COG 기준 Lifting Eye 배치 | Partial | Point Using Center of Gravity | CatMuesUserMap/gsd-t-Wireframe-PointUsingCenterOfGravity.htm | GsdImages/Wireframe_PointUsingCenterOfGravity_01.png | Longi 탐색·Type 자동 선택 | p2 |
| OUT-095 | 3 | 이동 경로 추적·추천 | Gap | — | - | - | 경로 탐색 알고리즘 | p3 |
| OUT-095 | 5 | Wire Rope·Obstruction Volume | Partial | Space Reservation Volumes | CATSsrUserMap/catssr-m-Volumes-sb.htm | CATSsrUserImages/ComponentVolume.png (closest) | 자동 생성 Rule | p3 |
| OUT-095 | 5 | Lifting Eye 도면 Symbol | Partial | Engineering Symbols | GdrUserMap/standards-t-ad-EngineeringSymbolsCustomize.htm | StandardImages/engineeringsymbolslistcusto.png (closest) | Symbol 자동 변환 | p3 |
| OUT-095 | 6 | 장비·Lug 구조 해석 | Gap | — | - | - | 해석 연계 (SIMULIA) | - |
| OUT-098 | 1 | Stanchion/Rail Template·Rule | Partial | Engineering Templates | SddUserMap/sdd-t-EngineeringTemplate-ReplaceSRS.htm | SfdUserImages/powercopy01.png (closest) | 선박 Handrail Template·간격 Rule | p1 |
| OUT-098 | 2 | Line / Routing 경로 지정 | Partial | Creating Railings | Be3dUserMap/lbd-t-RailingsCreate.htm | - | Routing 연동 | p2 |
| OUT-098 | 3 | Rule 기반 자동 배치 | Gap | — | - | - | Rule 기반 배치 엔진 | p2 |
| OUT-098 | 4 | 개별 Piece 수정 | OOTB | Robot으로 객체 조작 | ComUserMap/com-t-Robot-ObjectManip.htm | ComUserImages/robot_object_manip01.png | - | p2 |
| OUT-099 | 1 | Single Endcut (Base/Target) | OOTB | Creating End Cuts | SddUserMap/sdd-t-Connections-EndCut.htm | SfdUserImages/endcutparameters01NLS.png (closest) | - | p1-2 |
| OUT-099 | 2 | Extension (단축/연장) | OOTB | Limiting a Member Extremity | SddUserMap/sdd-t-Member-Trim.htm | SddUserImages/Profile_Trim_02.png | - | p2 |
| OUT-099 | 3 | Multiple Endcut | Partial | Creating End Cuts (다중 선택) | SddUserMap/sdd-t-Connections-EndCut.htm | SfdUserImages/endcut01.png (closest) | 일괄 실행 UI | p3 |
| OUT-099 | 4 | Delete / Miter | Partial | Editing and Deleting End Cuts | SddUserMap/sdd-t-Connections-ModifyEndcut.htm | SfdUserImages/Mitercut.png (closest) | Miter 연속 처리 | p4 |
| OUT-099 | 5 | NC용 Endcut 데이터 추출 | Gap | — | - | - | NC 연계 Export | p5 |
| OUT-100 | 1 | Anchoring 배치 설정 입력 | Gap | — | - | - | 설정 UI | p2 |
| OUT-100 | 2 | Rule·수식 기반 자동 배치 | Partial | Engineering Template (Meta Inputs) | SddUserMap/sdd-t-EngineeringTemplate-MetaInputs.htm | SfdUserImages/powercopy01.png (closest) | 배치 Rule 개발 | p1 |
| OUT-100 | 3 | Bell Mouth Parameter 모델링 | Partial | Creating Parametric Plates | SddUserMap/sfd-t-ParametricPlate-Create.htm | SfdUserImages/parametricpanelpreview01.png | 도면 인식 + Bell Mouth Template | p3 |
| OUT-100 | 4 | Anchoring 시뮬레이션 | Gap | — | - | - | 시뮬레이션 개발 | p4 |
| OUT-100 | 5 | VR 확인 | OOTB | Immersive Virtuality | ComUserMap/com-m-ImmersiveVirtuality-sb.htm | ComUserImages/VR-viewpointsNLS.png (closest) | - | p5 |
| OUT-101 | 2 | Hole Type·Parameter | OOTB | Creating Standard Openings | SddUserMap/sdd-t-Opening-Standard.htm | SddUserImages/standardopening01.png | - | p2 |
| OUT-101 | 3 | Hole with Element (관통) | OOTB | Opening with a 3D Object | SddUserMap/sdd-t-Opening-3DObject.htm | SfdUserImages/opening3dobject01.png (closest) | - | p3 |
| OUT-101 | 3 | Hole on Position (UVW Offset) | Partial | Openings with Sketch | SddUserMap/sdd-t-Opening-Sketch.htm | SfdUserImages/openingsketch01.png (closest) | Position 입력 UI | p4 |
| OUT-101 | 5 | Hole List·Modification | OOTB | Managing Openings | SddUserMap/sdd-t-Opening-Manage.htm | - | - | p5 |
| OUT-101 | 5 | Snip / CutOut | Partial | Scallops on Panels and Plates | SddUserMap/sfd-m-Scallop-sb.htm | SfdUserImages/scalloponedge01.png (closest) | 의장 전용 Snip Type | p6 |
| OUT-229 | 2 | 제작도·부품도 생성 | OOTB | Structure Drafting Wizard | SddUserMap/sfd-t-ViewGeneration-DraftingWizard.htm | SfdUserImages/plateviews01NLS.png (closest) | - | p2 |
| OUT-229 | 3 | Rule 기반 Auto Dimension | Partial | Generating Dimensions in One Shot | GdrUserMap/gdr-t-DimensionGeneration-DimensionsInOneShot.htm | GdrUserImages/generatedimensions05.png | Dimension Rule 개발 | p3 |
| OUT-229 | 4 | Part List 추출 | OOTB | Bill of Materials | GdrUserMap/gdr3dmaster-t-Annotations-BillofMaterialCreate.htm | Gdr3DMasterImages/billofmaterialcreation01NLS.png | - | p4 |
| OUT-229 | 4 | Auto Labeling (White Space) | Partial | Generating Balloons | GdrUserMap/gdr3dmaster-t-Annotations-GenerateBalloons.htm | Gdr3DMasterImages/generateballoons02.png | White Space API | p4-5 |
| OUT-229 | 5 | 모델 복사 시 도면 연계 | Partial | Copying View as a Result | SdwUserMap/sdw-c-CopyViewResult.htm | - | 모델-도면 동시 복사 | p2 |
| OUT-229 | 6 | 3D Viewer·STP 출력 | Partial | 3DPlay (Web Viewer) | Catc3dUserMap/X3dplaw-t-Navigate.htm | X3dplayWidgetImages/third-person-perspective.png (closest) | 라이선스 없는 Viewer 배포 | p6-8 |
