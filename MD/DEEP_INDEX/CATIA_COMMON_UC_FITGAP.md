---
Source File: D:\Program\Korean (CATIA R2026x User Assistance) + Claude\의장\SIL\Req from HWO\의장\*.pdf
Source Type: HTML Help / HWO 요구사항 PDF
Scan Status: DEEP_INDEXED (공통 25 UC 관련 페이지만)
Scan Date: 2026-10-02
Topics: 공통(Common) Use Case Fit/Gap, StoryBoard V2
Keywords: Clipping, Copy/Paste, Selection, Drafting Dimension, Text Find/Replace, Interference, Expert Check, Space Reservation, Penetration Request, DXF
---

# 공통 25 UC — HWO 요구 항목 vs CATIA 매뉴얼 Fit/Gap (Derived)

판정 기준: OOTB=매뉴얼 확인 표준 기능 / Partial=표준+보완 개발 / Gap=표준 기능 없음. 이미지 "closest"=매뉴얼 해당 페이지에 그림이 없어 같은 앱의 가장 가까운 그림 사용.

| UC | Step | 요구 항목 | 판정 | CATIA 기능 | 매뉴얼 페이지 | 이미지 | 개발 필요 | Req page |
|---|---|---|---|---|---|---|---|---|
| OUT-190 | 1 | Vendor PDF 불러오기 | Partial | Sketch Tracer: Image Import | FskUserMap/images-t-Image-Support.htm | ImagesUserImages/Box02NLS.png (closest) | PDF→Diagram 시트 배경 Import | p1 |
| OUT-190 | 2 | 이미지 인식 → Diagram Import | Gap | — | - | - | AI 이미지 인식 엔진 + Diagram 객체 생성 | p1 |
| OUT-190 | 3 | Import 개체 선택·편집 | OOTB | Selecting Objects (공통) | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | EXP3DBasicsUserImages/trap-dual-method01.png | - | p1 |
| OUT-190 | 4 | Symbol 등록 & 사용 | Partial | 2D Component Reference | GdrUserMap/gdr3dmaster-t-2DComponents-2DComponentReference.htm | Gdr3DMasterImages/detailditto04.png | 인식 결과 → Symbol Catalog 자동 등록 | p1 |
| OUT-191 | 1 | Vendor 도면 PDF 불러오기 | Partial | Sketch Tracer: Images onto Planes | FskUserMap/images-t-Image-Plane.htm | ImagesUserImages/Box02NLS.png | PDF 다중 View 자동 배치 | p1 |
| OUT-191 | 2 | View·치수·형상 인식 | Gap | — | - | - | AI 도면 인식 엔진 | p1 |
| OUT-191 | 3 | 3D Model 자동 생성 | Gap | — | - | - | 인식 결과 → Part/Template 자동 생성 | p1 |
| OUT-191 | 4 | 생성 모델 검토·보정 | OOTB | Robot으로 객체 조작 | ComUserMap/com-t-Robot-ObjectManip.htm | ComUserImages/robot_object_manip01.png | - | p1 |
| OUT-194 | 1 | 3D 선택 → Tree 자동 위치 | OOTB | Finding an Object in the Tree | ComUserMap/exp3dbasics-t-Tree-ObjectFind.htm | ComUserImages/findparent01NLS.png (closest) | - | p1 |
| OUT-194 | 2 | Item별 선택 Level 로직 | Partial | Preselection Navigator | ComUserMap/com-t-Select-PreselectNav-New.htm | ComUserImages/new-preselectnav-display.png | Item Type별 선택 Level 규칙 | p1 |
| OUT-194 | 3 | 전체 선택 (Equipment 제외) | Partial | Selecting Using a Filter | ComUserMap/com-t-Select-UserSelFilter.htm | ComUserImages/SelectionFilters.gif | Equipment 제외 Filter 기본값 | p1 |
| OUT-199 | 1 | World(X,Y,Z) Clipping | OOTB | Using Section Planes / Clipping Box | ComUserMap/com-t-View-VisualizationSectioning.htm | ComUserImages/visu-sectioning01.png | - | p1, p5 |
| OUT-199 | 1 | Local(U,V,W) Clipping | OOTB | Clipping Tool (Plane 기준) | Catc3dUserMap/review-t-Clipping.htm | ComUserImages/Clipping_SelectElement2.png | - | p1, p5-6 |
| OUT-199 | 2 | CE 기준 Box + 추가 길이 | Partial | Clipping Box 수치 입력 | Catc3dUserMap/review-t-ClippingCustomize.htm | ComUserImages/Clipping_Box.png (closest) | CE 범위 기준 Box 자동 생성 | p2 |
| OUT-199 | 2 | From/To Position Clipping | Gap | — | - | - | Ship 좌표(Frame/LP) 기반 Box 생성 | p4 |
| OUT-199 | 4 | Box 크기 Step 조절 | Partial | Clipping Preferences | Catc3dUserMap/review-r-ClippingPreferences.htm | ComUserImages/Clipping_Slice.png (closest) | Step 증감 UI | p3 |
| OUT-206 | 1 | 3D·Tree 다중 선택 | OOTB | Selecting Objects | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | EXP3DBasicsUserImages/trap-dual-method01.png | - | p1 |
| OUT-206 | 2 | Copy/Cut & Paste | OOTB | Clipboard Copy/Cut and Paste | ComUserMap/com-t-ClipboardCopyCutPaste.htm | ComUserImages/clipboard.png | - | p1 |
| OUT-206 | 2 | Delete | OOTB | Deleting Objects | ComUserMap/com-t-Edit-Delete.htm | EXP3DBasicsUserImages/context-toolbar.png (closest) | - | p1 |
| OUT-206 | 3 | Level 유지 Paste | Partial | Paste Special | ComUserMap/com-t-SpecialPaste.htm | ComUserImages/Open_MultiInstantiatedNode.png (closest) | Level 규칙 검증 / 일괄 실행 | p1 |
| OUT-207 | 1 | 관통 의장품 자동 선택 | Partial | Penetration Request 기반 Opening | SddUserMap/sfd-c-Opening-PenetrationRequest.htm | InfiUserImages/3DShapeswithin01.png (closest) | 관통 판정·Filter 선택 UI | p3 |
| OUT-207 | 2 | 요청 객체 생성·제출 | Partial | Change Action | Catc3dUserMap/catc3d-c-ChangeAction.htm | InfiUserImages/ExploreCARelations.png (closest) | 요청 객체(속성) 정의 | p3 |
| OUT-207 | 4 | 의장품 형상 기반 Hole 생성 | OOTB | Opening with a 3D Object | SddUserMap/sdd-t-Opening-3DObject.htm | SfdUserImages/opening3dobject01.png | - | p3 |
| OUT-207 | 4 | Carling 추천·자동 배치 | Gap | — | - | - | 강도 해석 연계 + Carling Template | p4 |
| OUT-207 | 5 | 결재·반려·History | Partial | Work Under a Change Action | Catc3dUserMap/workunderCA-c-About.htm | EXP3DBasicsUserImages/NotifyUsersofChangesNLS.gif (closest) | 결재 Route·메일 알림 설정 | p3 |
| OUT-207 | 6 | 변경 시 수정 요청 | Partial | Opening 갱신 (Penetration Request) | SddUserMap/sfd-c-Opening-PenetrationRequest.htm | - | 변경 감지 → 요청 자동 생성 | p3 |
| OUT-236 | 1 | 도장 Spec 관리 Tool | Gap | — | - | - | 도장 Spec DB + 관리 UI | p1 |
| OUT-236 | 2 | CAD 내 도장 Spec 조회 | Partial | Object Properties Panel | ComUserMap/exp3dbasics-r-ui-ObjectProperties.htm | - | 도장 속성 정의·자동 부여 | p1 |
| OUT-236 | 3 | 도장 Spec 도면 추출 | Partial | Attribute Link Text | GdrUserMap/gdr3dmaster-t-AttributeLinksToTextAdd.htm | Gdr3DMasterImages/attributelink02.png | 도장 List Template | p1 |
| OUT-238 | 1 | 설계 문서 학습 | Gap | — | - | - | RAG/AI 학습 Pipeline | p1 |
| OUT-238 | 2 | 대화형 챗봇 질의 | Gap | — | - | - | Chatbot UI (3DEXPERIENCE Platform 연계) | p1 |
| OUT-238 | 3 | 모델 vs 기준 비교 검증 | Partial | Expert Check | KweUserMap/kwe-c-ExpertCheck-OnExpertCheck.htm | KweUserImages/kwe-CheckDoc.png (closest) | AI 결과 → Check Rule 변환 | p1 |
| OUT-238 | 4 | 불일치 결과 제시 | Partial | Rule Set Error Summary | KweUserMap/kwe-t-RuleSet-SummaryErrorAtRuleSetLevelDisplay.htm | KweUserImages/kwe-CheckDocResult.png (closest) | 대화형 결과 표시 | p1 |
| OUT-238 | 5 | 수락 시 모델 자동 반영 | Gap | — | - | - | EKL Action 자동 실행 | p1 |
| OUT-239 | 1 | Check-off 항목·Rule 등록 | Partial | Creating Rule Sets | KweUserMap/kwe-t-RuleSet-RuleSetInteractivelyNew.htm | KweUserImages/OOTBChecka.png (closest) | Check-off List ↔ Rule 매핑 | p1 |
| OUT-239 | 2 | 대상 선택·자동 검토 | Partial | PLM Rule Set on Selection | KweUserMap/knowhow-t-PLMObject-PLMRuleSetFromDatabaseSolve-selection.htm | KweUserImages/OOTBCheckb.png (closest) | 선박 Check-off Rule 개발 | p1 |
| OUT-239 | 2 | Drawing·Diagram 검토 | Gap | — | - | - | Drawing/Diagram용 Check 개발 | p1 |
| OUT-239 | 4 | 결과(Pass/Fail) 확인 | OOTB | Rule Set Error Summary | KweUserMap/kwe-t-RuleSet-SummaryErrorAtRuleSetLevelDisplay.htm | KweUserImages/kwe-CheckDocResult.png (closest) | - | p1-3 |
| OUT-241 | 1 | 3D 모델 치수 정의 | OOTB | 3D Tolerancing & Annotation: Length Dimension | FtaUserMap/fta-t-Dimensions-Length.htm | FtaUserImages/gw081.png | - | p2 |
| OUT-241 | 2 | 형상 연관·자동 갱신 | OOTB | 3D Annotation Associativity | FtaUserMap/fta-c-Associativity.htm | - | - | p2 |
| OUT-241 | 3 | 도면 생성 시 자동 표기 | OOTB | Creating a View from 3D | GdrUserMap/gdr3dmaster-t-ViewFrom3DCreate.htm | - | - | p1-2 |
| OUT-241 | 4 | 불일치 치수 Highlight | Partial | Analyzing Generated Dimensions | GdrUserMap/gdr-t-DimensionGeneration-GeneratedDimensionsAnalyze.htm | GdrUserImages/analyzedimensions06.png | 불일치 판정·표시 기능 | p2 |
| OUT-241 | 5 | 승인 시에만 도면 갱신 | Partial | Quick Generative View (Delayed Update) | GdrUserMap/gdr-t-ViewCreation-DelayedUpdate.htm | GdrUserImages/createview_simplifiedresult01.png | 치수 단위 승인 UI | p2 |
| OUT-244 | 1 | Area Volume·단면 지정 | OOTB | Volume Clipping (Exact View) | GdrUserMap/gdr3dmaster-t-ViewCreation-3DVolumeClipping.htm | Gdr3DMasterImages/3Dvolumeclipping01.png | - | p1 |
| OUT-244 | 2 | Area 내 모델만 View 추출 | OOTB | Views with Object Filters | GdrUserMap/gdr-t-ViewCreation-ViewWithFilters.htm | SdwUserImages/viewfilter01.png (closest) | - | p1 |
| OUT-244 | 3 | 장비 Tag No.·Name 표기 | Partial | Smart Annotation / Annotation Rules | SdwUserMap/sdw-t-AnnotationRules-Create.htm | SdwUserImages/multiobjectannotation01.png (closest) | 선박 Tag 규칙 정의 | p1 |
| OUT-244 | 3 | 구역 기준 위치 Dimension | Partial | Generating Dimensions in One Shot | GdrUserMap/gdr-t-DimensionGeneration-DimensionsInOneShot.htm | GdrUserImages/generatedimensions05.png | 구역별 기준점 치수 Rule | p1 |
| OUT-244 | 3 | 배관 Side View Line No. | Partial | Placing Annotations Along Items | SdwUserMap/sdw-t-PlacementStrategy-AlongItem.htm | SdwUserImages/placementalongitem03.png | 배관 설치도 Template | p1 |
| OUT-246 | 1 | Linear/Radius/Diameter/Angle | OOTB | Creating Dimensions | GdrUserMap/gdr3dmaster-t-Dimensions-Dimension.htm | Gdr3DMasterImages/creatingdimensions05NLS.png | - | p1-5 |
| OUT-246 | 2 | Advanced 설정 | OOTB | Dimension Texts Properties | GdrUserMap/properties-c-ui-DimensionTexts.htm | - | - | p2-3 |
| OUT-246 | 3 | Normal/Chain/Staircase | OOTB | Chained Dimension Systems | GdrUserMap/gdr3dmaster-t-Dimensionsystems-Chained.htm | Gdr3DMasterImages/chaineddim01.png | - | p2 |
| OUT-246 | 4 | 3D Co-ordinate (Frame/LP) | Partial | Coordinate Dimensions | GdrUserMap/gdr3dmaster-t-Dimensions-CoordinateDimension.htm | Gdr3DMasterImages/coordinatedimensions01NLS.png | Ship 좌표계(Frame/LP) 변환 | p11 |
| OUT-246 | 4 | Area / WCOG / Mounting Angle | Gap | — | - | - | 조선 특화 치수 개발 | p8, 13-14 |
| OUT-246 | 5 | Modify Dimension / Move Reference | OOTB | Creating Dimensions (편집) | GdrUserMap/gdr3dmaster-c-Dimensions-Dimension.htm | Gdr3DMasterImages/creatingdimensions15.png | - | p1 |
| OUT-248 | 1 | Search Text (Option) | Partial | Performing an Advanced Search | GdrUserMap/gdr3dmaster-t-Annotations-AdvancedSearch.htm | Gdr3DMasterImages/findingtext04.png (closest) | 현재 View 범위 Option | p2 |
| OUT-248 | 2 | Next Find / Zoom | Partial | Finding and Replacing Text | GdrUserMap/gdr3dmaster-t-Annotations-TextFindReplace.htm | Gdr3DMasterImages/findingtext05.png | Zoom 이동 UI | p2 |
| OUT-248 | 3 | Create Cross Arc | Gap | — | - | - | Cross Arc 명령 개발 | p3 |
| OUT-252 | 2 | Lock U / Lock V | Partial | Constraints in Tools Palette | GdrUserMap/gdr-c-ViewCreation-Constraints.htm | - | Lock U/V Toggle 명령 | p1-2 |
| OUT-252 | 3 | 타 명령 중 Lock 활성 | Partial | SmartPick | GdrUserMap/gdr3dmaster-c-ConstraintsViaSmartPick.htm | - | Transform 연동 | p1 |
| OUT-253 | 2 | Trim to Entity / by Length | OOTB | Trimming Elements | GdrUserMap/dys-t-OperationProfilePerform-ElementTrim.htm | DysUserImages/gw016.png | - | p2-3 |
| OUT-253 | 2 | Create Gap / Cutout | Partial | Breaking and Trimming | GdrUserMap/dys-t-OperationProfilePerform-ElementBreakTrim.htm | DysUserImages/gw021.png | 해법 Yes/No 제시 UI | p4-5 |
| OUT-253 | 3 | Trim Fillet | OOTB | Creating Corners | GdrUserMap/dys-t-OperationProfilePerform-Corner.htm | DysUserImages/CornerTrimOption1.png | - | p6 |
| OUT-253 | 3 | Stretch / Chain / Dechain | Partial | Grouping Sketch Elements | GdrUserMap/dys-t-ConstraintSet-ElementTogetherFix.htm | DysUserImages/GroupSelection.png | Stretch(Node/Elbow) 개발 | p7-11 |
| OUT-253 | 4 | Slice View / Auto Scale / Copy | Partial | Clipping View | GdrUserMap/gdr-t-ViewCreation-ClippingViewClippingViewProfile.htm | GdrUserImages/creatingclippingview01.png | Auto Scale·Copy Model 개발 | p12-14 |
| OUT-253 | 5 | Line Type / Colour 변경 | OOTB | Editing Graphic Properties | ComUserMap/com-t-Edit-GraphicProperties.htm | EXP3DBasicsUserImages/tbobjectproperties.png (closest) | - | p1 |
| OUT-268 | 1 | Obstruction(Hard/Soft/None) 속성 | Partial | Space Reservation Volumes | CATSsrUserMap/catssr-m-Volumes-sb.htm | CATSsrUserImages/ComponentVolume.png (closest) | Obstruction 속성 정의 | p1 |
| OUT-268 | 2 | Dummy(통로·Crane Route) 모델링 | OOTB | Systems Space Reservation | CATSsrUserMap/catssr-m-ba-sb.htm | CATSsrUserImages/WN-PathwayNetworks-FUN121066.png (closest) | - | p1 |
| OUT-268 | 3 | Soft·Insulation 표시·투명도 | Partial | Editing Graphic Properties | ComUserMap/com-t-Edit-GraphicProperties.htm | ComUserImages/wn-transparency-layers.png (closest) | Project/사용자 Preset | p1 |
| OUT-268 | 4 | Clash Level 구분 | Partial | Interference Simulation | AsdUserMap/infi-t-IfSimuCreate.htm | InfiUserImages/clashVolume.png (closest) | Obstruction 기반 Level 판정 | p2 |
| OUT-270 | 2 | 사용자·일시 이력 조회 | Partial | Saving Content As a Revision | ComUserMap/com-t-Save-AsRevision.htm | EXP3DBasicsUserImages/dbsave01NLS.png (closest) | 저장 이력 Log 조회 UI | p1 |
| OUT-270 | 1 | Hierarchy(Site/Zone)별 조회 | Gap | — | - | - | Hierarchy 집계 조회 | p1 |
| OUT-270 | 1 | 도면 Revision별 이력 | Partial | Object Properties Panel | ComUserMap/exp3dbasics-r-ui-ObjectProperties.htm | - | 도면 이력 표시 | p1 |
| OUT-270 | 3 | One-Click 조회 | Gap | — | - | - | Command 개발 | p1 |
| OUT-271 | 1 | Mouse Profile 설정 | Partial | About Mouse Profiles | Catc3dUserMap/d3re-c-AboutMouseProfiles.htm | - | AVEVA Profile 추가 | p1 |
| OUT-271 | 2 | AVEVA 방식 매핑 | Gap | — | - | - | 사용자 정의 Mouse Profile | p1 |
| OUT-271 | 3 | Viewpoint 조작 | OOTB | Manipulating Viewpoints (Mouse/Robot) | ComUserMap/com-t-Robot-ViewpointManip.htm | ComUserImages/discover-robot.png (closest) | - | p1 |
| OUT-272 | 1 | 도면 문자 검색·치환 | OOTB | Finding and Replacing Text | GdrUserMap/gdr3dmaster-t-Annotations-TextFindReplace.htm | Gdr3DMasterImages/findingtext04.png | - | p1 |
| OUT-272 | 2 | 검색 결과 Highlight | Partial | Advanced Search | GdrUserMap/gdr3dmaster-t-Annotations-AdvancedSearch.htm | Gdr3DMasterImages/findingtext05.png | 전체 Page Highlight | p1 |
| OUT-272 | 1 | Ctrl+F 단축키 | Partial | Keyboard Shortcuts | ComUserMap/exp3dbasics-r-ui-KeyboardShortcuts.htm | - | 단축키 할당 | p1 |
| OUT-272 | 2 | 결과 없음 알림 | Gap | — | - | - | 알림 Message | p1 |
| OUT-273 | 3 | UNDO / REDO | OOTB | Standard Section: Undo/Redo | ComUserMap/exp3dbasics-r-ui-ActBar-FixedArea.htm | EXP3DBasicsUserImages/UndoRedoOverview.gif (closest) | - | p1 |
| OUT-273 | 3 | Ctrl+Z / Ctrl+Y | OOTB | Keyboard Shortcuts | ComUserMap/exp3dbasics-r-ui-KeyboardShortcuts.htm | - | - | p1 |
| OUT-273 | 2 | Selection 이력 제외 | Gap | — | - | - | Undo Stack 필터 (R&D) | p1-3 |
| OUT-273 | 1 | 2D·3D·Diagram 공통 사용 | OOTB | Drafting Standard Section | GdrUserMap/gdr3dmaster-r-ui-ActBar-StandardArea.htm | - | - | p1 |
| OUT-273 | 4 | Selection 포함 Option | Gap | — | - | - | Preference 추가 (R&D) | p2 |
| OUT-274 | 1 | Target 지정 (Criteria 등) | Partial | Find... (Advanced Mode) | ComUserMap/com-t-Select-AdvancedModeFind.htm | - | Target Type UI | p2 |
| OUT-274 | 2 | 선체 Seam 데이터 | OOTB | Creating Seams | SddUserMap/sfd-t-SplittingObjects-SeamPlate.htm | SddUserImages/seampanel01.png | - | p3 |
| OUT-274 | 3 | 최소 유지거리 검사 | Partial | Measuring Items | Catc3dUserMap/review-t-Measure.htm | ReviewWidgetImages/Measure01.png | 일괄 거리 검사 엔진 | p1, p11 |
| OUT-274 | 4 | 결과 List·Accept/Reject | Gap | — | - | - | 결과 Panel 개발 | p5-10 |
| OUT-274 | 5 | 3D Focus·Clip·Highlight | Partial | Using Section Planes | ComUserMap/com-t-View-VisualizationSectioning.htm | ComUserImages/visu-sectioning05.png | Error 연동 자동 Clip | p7-8 |
| OUT-276 | 1 | Scope 지정 (CE/Module/DM/View) | Partial | Interference Simulation 생성 | AsdUserMap/infi-t-IfSimuCreate.htm | InfiUserImages/3DShapeswithin02.png (closest) | 조선 Scope 규칙 | p2 |
| OUT-276 | 2 | Clash/Touch/Clearance 판정 | OOTB | Interference Simulation Dialog | AsdUserMap/infi-r-InterferenceSimulationDialogBox.htm | InfiUserImages/ClearanceValue.png (closest) | - | p1 |
| OUT-276 | 2 | 오검출 예외 규칙 | Partial | Interference Check: Computation | PreferencesMap/Interferencepref-c-Computation.htm | InfiUserImages/RuleBased01NLS.png (closest) | 예외 Rule Table | p1, p10 |
| OUT-276 | 3 | Report 생성 | Partial | Interference Report Generation | PreferencesMap/Interferencepref-c-ReportGeneration.htm | InfiUserImages/interferenceMetricDisplay.png (closest) | Report 양식 | p3 |
| OUT-276 | 4 | Zoom·Mark·Remark | Partial | Non-Persistent Results | AsdUserMap/infi-t-NonPersistentCheckResults.htm | InfiUserImages/AllInterferences.png (closest) | Remark 기록 기능 | p3 |
| OUT-276 | 5 | 이미지 포함 Excel Export/Import | Gap | — | - | - | Excel 연계 개발 | p3-4 |
| OUT-277 | 1 | 도면 Migration (DXF/DWG) | Partial | Dealing with DXF/DWG Data | GdrUserMap/dxf-m-DXF-sb.htm | DxfUserImages/TextFontMapping.png (closest) | SDB 변환, Text 보존 | p1 |
| OUT-277 | 2 | Spec Mapping | Gap | — | - | - | Mapping Table/Tool | p1-2 |
| OUT-277 | 3 | 모델 Migration (AVEVA 등) | Gap | — | - | - | 항목별 변환기 (Profile, Pipe, HVAC 등) | p2 |
| OUT-277 | 4 | Text 누락·변형 검증 | Partial | DXF Report File | GdrUserMap/dxf-c-Report.htm | DxfUserImages/DXFPatternMap.png (closest) | Text 비교 검증 | p1 |
| OUT-278 | 1 | 대상 모델 다중 선택 | OOTB | Selecting Objects | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | EXP3DBasicsUserImages/trap-dual-method02.png | - | p3 |
| OUT-278 | 2 | 영역 지정 + 3D Hatch 적용 | Gap | — | - | - | 3D Hatch Feature 개발 | p1-5 |
| OUT-278 | 3 | Hatch Pattern Library | Partial | Pattern Properties (Drafting) | GdrUserMap/properties-c-ui-Pattern.htm | ComUserImages/Lightweight-hatching.png (closest) | 3D 적용 확장 | p1 |
| OUT-278 | 3 | 도면 Hatch 반영 | Partial | Generating Hatched Areas from 3D | GdrUserMap/gdr-t-ViewModification-GenerateHatchedAreas.htm | GdrUserImages/hatchedarea01.png | 3D Hatch → 도면 연계 | p1 |
| OUT-278 | 4 | Field Weld 자동 적용 | Gap | — | - | - | 자동 판정 Rule | p6 |
| OUT-280 | 1 | 알람 규칙 설정 | Gap | — | - | - | Event Rule 정의 (Assumption) | - |
| OUT-280 | 3 | Desktop 알람 표시 | Partial | 3DSwym 메시지 | ComUserMap/exp3dbasics-m-3DMessaging-sb.htm | ComUserImages/3DSwym-Notification1.png (closest) | Event → 알림 연계 | - |
| OUT-280 | 4 | 관련 객체로 이동 | Partial | Opening from Search Results | ComUserMap/exp3dbasics-t-OpenCommand-SearchResultsWindow.htm | EXP3DBasicsUserImages/3dsearch-result-preview.png (closest) | 알람 Link 연결 | - |
