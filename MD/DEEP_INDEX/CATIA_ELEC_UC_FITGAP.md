---
Source File: D:\Program\Korean (CATIA R2026x User Assistance) + Claude\의장\SIL\Req from HWO\의장\*.pdf
Source Type: HTML Help / HWO 요구사항 PDF
Scan Status: DEEP_INDEXED (전장 17 UC 관련 페이지만)
Scan Date: 2026-10-02
Topics: 전장(Electrical) Use Case Fit/Gap, StoryBoard V2
Keywords: Electrical Systems Design, Electrical Diagram, Raceway & Conduit, Engineering Spec, Fuse Load, Filling Ratio, Text Template, Change Action
---

# 전장 17 UC — HWO 요구 항목 vs CATIA 매뉴얼 Fit/Gap (Derived)

판정 기준: OOTB=매뉴얼 확인 표준 기능 / Partial=표준+보완 개발 / Gap=표준 기능 없음. 이미지 "closest"=같은 앱의 가장 가까운 그림.
참고: Electrical Systems Design(Ele/Elp), Electrical Diagram(DiagramEle), Raceway & Conduit(Rcw), Electrical Harness(Ehd), Engineering Spec(Ese) 매뉴얼 근거.

| UC | Step | 요구 항목 | 판정 | CATIA 기능 | 매뉴얼 페이지 | 이미지 | 개발 필요 | Req page |
|---|---|---|---|---|---|---|---|---|
| OUT-128 | 1 | W/D 전류·전압·길이 자동 입력 | Partial | Editing Electrical Properties | EleUserMap/ele-t-Properties-Edit.htm | EleUserImages/CableElectricalCalculation.png (closest) | 속성 자동 수집 Logic | p2 |
| OUT-128 | 2 | 허용 전압강하·RUN 조건 | Partial | Creating Technological Tables | EseUserMap/ese-t-Table-Create.htm | EleUserImages/EngSpecTable.png (closest) | 조건 Table 구성 | p2 |
| OUT-128 | 3 | 최저 총비용 Cable 산정 | Gap | — | - | - | Cable 선정 계산 Logic | p1-2 |
| OUT-128 | 4 | Breaker 용량 선정 | Partial | Computing the Total Load on a Fuse | EleUserMap/ele-t-FuseTotalLoadCalculate.htm | EleUserImages/FuseLoadCalculateGauge01.png | 선박 Breaker 선정 Rule | p1 |
| OUT-128 | 5 | 결과 확인·Diagram 반영 | OOTB | Checking Cable Attributes | EleUserMap/ele-c-CableAttributesCheck.htm | EleUserImages/ErrorEngSpec.png (closest) | - | p2 |
| OUT-129 | 1 | From/To 동일 Cable 추출 | Partial | Report Generation (Electrical Data) | EleUserMap/ele-c-ElectricalDataNavigationRGD.htm | EleUserImages/NetToWire_RouteInformation.png (closest) | W/D 횡단 추출 Report | p1 |
| OUT-129 | 2 | Cable 통합 추천 | Gap | — | - | - | 추천 Logic / AI | p1 |
| OUT-129 | 4 | Cable 병합·삭제 | Partial | Linking Wires or Cables to a Cable | EleUserMap/ele-t-Wire-CableManage.htm | EleUserImages/stWiresLinksInsert.png | 일괄 변경 기능 | p1 |
| OUT-133 | 2 | W/D 장비 → 3D View | OOTB | Logical to Physical Assistant | EleUserMap/catl2p-t-LogicaltoPhysical-Start.htm | CATL2PImages/dbL2PAssistant.png (closest) | - | p1 |
| OUT-133 | 3 | 2D Symbol ↔ 3D 동기화 | OOTB | 2D Symbol–3D Entity Synchronization | EleUserMap/elp-t-2D3DSynchronize.htm | DiagramEleImages/diagramele-wn-ManageSymbolsModifications.png (closest) | - | p1 |
| OUT-133 | 4 | 연결 Cable List 표시 | Partial | Network Assistant (Analyze) | EhdAssemblyUserMap/ehd-t-tu-NetworkAssistant-NetworkAnalyze.htm | EhiImages/L2P_CableWay4NLS.png (closest) | 장비 기준 Cable List Panel | p1 |
| OUT-134 | 2 | 키보드 미세 이동 | Gap | — | - | - | 키보드 Nudge 명령 | p1 |
| OUT-134 | 3 | 연결점 Snap 연결 | OOTB | Symbols Position (Align/Snap) | EleUserMap/elp-t-SymbolAlignSnap.htm | ElpUserImages/SymbolAlign01.png | - | p1 |
| OUT-134 | 4 | 사선 → 일직선 자동 Align | Partial | Moving Connected Symbols | EleUserMap/diagramfle-t-ConnectedSymbolsMove.htm | DiagramFleImages/MoveConnectedSymbol01.png | 자동 직교 정렬 | p1 |
| OUT-137 | 1 | Revision·Attribute 검색 | Partial | Managing Latest Revisions | EleUserMap/diagramele-t-LatestRevisionManage.htm | DiagramEleImages/DisplayInfoOnModifiedRoute_wn.png (closest) | Page 단위 검색 UI | p1 |
| OUT-137 | 4 | Partial PDF 출력 | Partial | Printing Diagram View Area | EleUserMap/schematicinfra-t-DiagramViewPrint.htm | DiagramEleImages/FramePlace.png (closest) | Page 일괄 Partial PDF | p1 |
| OUT-137 | 4 | Excel 출력 | Gap | — | - | - | Excel Export 개발 | p1 |
| OUT-139 | 1 | 표준 Page Template | OOTB | Templates for Layout/Sheet/View | EleUserMap/diagramele-t-CreateTemplatesforLayouts.htm | DiagramEleImages/LayoutSheetViewStructure.png | - | p1 |
| OUT-139 | 3 | 참조 도면 자동 반영 | Gap | — | - | - | Template 전파 기능 | p1 |
| OUT-139 | 4 | 구름·Rev. 마크 표기 | Partial | Placing Stamp Symbols | EleUserMap/diagramele-t-AutomaticStampingManage.htm | DiagramEleImages/diagramele-wn-ManageSymbolsModifications.png (closest) | 변경 부위 자동 판정 | p1 |
| OUT-140 | 2 | Symbol → 장비 속성 조회 | OOTB | Accessing Properties for Symbols | EleUserMap/schematicinfra-t-SymbolRoutePropertiesEdit.htm | EleUserImages/rf_equipmentELOG_NLS.png (closest) | - | p1 |
| OUT-140 | 3 | VD·장비 Spec 문서 확인 | Partial | Data Information Panel | RcwUserMap/CATDataInfoPanel-c-General.htm | EXP3DBasicsUserImages/3dsearch-result-preview.png (closest) | 문서 Link 연결 | p1 |
| OUT-141 | 1 | 개정사항 작성 (Revision) | OOTB | Replacing by New Major Revision | EleUserMap/diagramele-t-NewMajorRevisionReplace.htm | DiagramEleImages/DisplayInfoOnModifiedRoute_wn.png (closest) | - | p1 |
| OUT-141 | 2 | Plan History 자동 Update | Gap | — | - | - | Cover 연동 개발 | p1 |
| OUT-141 | 3 | Rev No. 자동 기입 | Partial | Updating Text Templates | EleUserMap/schematicinfra-t-CheckUpdateTextTemplates.htm | DiagramEleImages/diagramele-TextTemplate.png (closest) | Rev No. Text Template | p1 |
| OUT-142 | 2 | 알람 발송 여부 문의 | Gap | — | - | - | Save Hook 개발 | p1 |
| OUT-142 | 3 | 관련자 알람 (E-mail/쪽지) | Partial | 3DSwym 알림 | ComUserMap/exp3dbasics-m-3DMessaging-sb.htm | ComUserImages/3DSwym-Notification1.png (closest) | 알림 대상 Rule | p1 |
| OUT-142 | 4 | 에러 체크 자동 알람 | Partial | Listing Unpaired Sheet Connectors | EleUserMap/diagramele-t-UnpairedSheetConnector.htm | DiagramEleImages/diagramele-DisplaySheetConnector03.png (closest) | 체크 → 알람 연계 | p1 |
| OUT-150 | 2 | Owner 비교 | Partial | Managing Objects Editability | EleUserMap/diagrample-t-SheetDiagramViewEditability.htm | ComUserImages/editability_Forbiddensigns_display.png (closest) | Owner 비교 Logic | p1 |
| OUT-150 | 3 | Owner 자동 알람 | Gap | — | - | - | 알람 개발 | p1 |
| OUT-150 | 4 | Owner 승인/원복 | Partial | Work Under a Change Action | Catc3dUserMap/workunderCA-c-About.htm | EXP3DBasicsUserImages/UndoRedoOverview.gif (closest) | 원복 기능 | p1 |
| OUT-152 | 1 | Cable 길이·Loop Load 수집 | Partial | Computing the Total Load on a Fuse | EleUserMap/ele-t-FuseTotalLoadCalculate.htm | EleUserImages/GaugeComputation_Table.png (closest) | 데이터 수집 Logic | p1 |
| OUT-152 | 2 | Voltage Drop 자동 계산 | Gap | — | - | - | 계산 엔진 | p1 |
| OUT-152 | 3 | 상평형 자동 분배 | Gap | — | - | - | 분배 알고리즘 | p1 |
| OUT-152 | 4 | Power Consumption Table Update | Partial | Knowledge Report in a Representation | GdrUserMap/gdr3dmaster-t-Annotations-KnowledgeReportCreate.htm | DraftingInfraUserImages/knowledgereportcreation01NLS.png | Table 양식 | p1 |
| OUT-157 | 1 | Spec 등록 (Cable 사양·방폭 Zone) | OOTB | Creating Technological Tables | EseUserMap/ese-t-Table-Create.htm | EseUserImages/SSE_SpecView.png (closest) | - | p1 |
| OUT-157 | 2 | 필수 속성·품질 현황 공유 | Partial | Editing Electrical Properties | EleUserMap/ele-t-Properties-Edit.htm | EleUserImages/ElectricalCableSubtypeTable.png (closest) | Dashboard 공유 | p1-3 |
| OUT-157 | 3 | 계통도 장비 정보 자동 표기 | Partial | Text Template Resolution | EleUserMap/diagramele-c-TextTemplateResolution.htm | DiagramEleImages/wn_ComponentGroup_Annotation.png (closest) | Cable Entry 자동 연결 | p1 |
| OUT-157 | 4 | 사양 불일치 시각 알람 | Partial | Checking Cable Attributes | EleUserMap/ele-c-CableAttributesCheck.htm | EleUserImages/ErrorEngSpec.png (closest) | 방폭 Rule Check | p1 |
| OUT-157 | 5 | List·도면 초안 추출 | Gap | — | - | - | 추출 Template 개발 | p1-3 |
| OUT-175 | 1 | Cable Way 이동 | OOTB | Moving a Part | RcwUserMap/fluidicinfra-t-Position-PartMove.htm | RcwUserImages/CreateByManipulation01.png (closest) | - | p1 |
| OUT-175 | 2 | 절단 Order Circuit 확인 | Gap | — | - | - | 생산 Order 연계 | p1 |
| OUT-175 | 3 | 알람·승인 절차 | Partial | Change Action | Catc3dUserMap/catc3d-c-ChangeAction.htm | InfiUserImages/ExploreCARelations.png (closest) | 시점 기준 Lock + 승인 | p1 |
| OUT-175 | 5 | 경로 변경 History Viewing | Partial | Data Information Panel: Version | RcwUserMap/CATDataInfoPanel-c-Version.htm | RcwUserImages/wn_RCW_SpoolRevision.png (closest) | 경로 비교 Viewing | p1 |
| OUT-179 | 1 | 장비 수정 제한 (승인 전) | Partial | Managing Editability | ComUserMap/com-t-Editability.htm | EXP3DBasicsUserImages/editability01NLS.png | 일정 기준 Lock | p1 |
| OUT-179 | 2 | 물량 영향 판단·알람 | Gap | — | - | - | 영향 판단 Logic | p1 |
| OUT-179 | 3 | 승인 Route | Partial | Work Under a Change Action | Catc3dUserMap/workunderCA-c-About.htm | InfiUserImages/ExploreCARelations.png (closest) | Route Template 구성 | p1 |
| OUT-179 | 5 | 최종 승인 후 반영 | OOTB | Change Action | Catc3dUserMap/catc3d-c-ChangeAction.htm | EXP3DBasicsUserImages/NotifyUsersofChangesNLS.gif (closest) | - | p1 |
| OUT-185 | 1 | Component 분류 구축 | Partial | Managing Components in Catalog | EleUserMap/schematicinfra-m-Catalog-sb.htm | EleUserImages/PlaceComponentFromCatalog.png (closest) | 대량 (약 7,900종) 구축 작업 | p1 |
| OUT-185 | 2 | Tray·Penetration Spec·Filter | OOTB | Creating or Editing Part Filters | EseUserMap/ese-t-Filter-CreateEdit.htm | EseUserImages/wn_StandardLibraryPartFilter.png (closest) | - | p1 |
| OUT-185 | 3 | 3D·Symbol Catalog 등록 | OOTB | Standalone Symbol in a Catalog | EleUserMap/schematicinfra-t-StandaloneSymbolCatalogInsert.htm | EleUserImages/wn_ReplaceLibraries.png (closest) | - | p1 |
| OUT-185 | 4 | 설계 시 Library 선택 | OOTB | Designing by Specification Driven | RcwUserMap/fluidicinfra-t-AutomaticDetailDesign.htm | RcwUserImages/DirectionalRouting01.png (closest) | - | p1 |
| OUT-230 | 1 | 실적호선 선택·차이 분석 | Gap | — | - | - | AI 차이 분석 | p1 |
| OUT-230 | 3 | 실적 Route 재사용 | Partial | Duplicating Instances | RcwUserMap/fluidicinfra-t-DuplicateInstance.htm | RcwUserImages/CreateByManipulation02.png (closest) | 호선 간 Route 이관 | p1 |
| OUT-230 | 3 | 차이 부분 Route 자동 수정 | Gap | — | - | - | 자동 수정 Logic | p1 |
| OUT-230 | 4 | 검토·보정 (Adjust Layout) | OOTB | Adjusting the Layout | RcwUserMap/fluidicinfra-t-Position-AdjustLayout.htm | RcwUserImages/GapManagement01.jpg (closest) | - | p1 |
| OUT-231 | 1 | Cable List 인식 | Partial | Using the Network Assistant | RcwUserMap/fluidicinfra-t-NetworkAssistant.htm | EleUserImages/NetToWireAssistant.png (closest) | Cable List → Route 입력 | p1 |
| OUT-231 | 2 | 선체 회피 경로 생성 | Gap | — | - | - | Auto Routing 알고리즘 | p2 |
| OUT-231 | 3 | Over Fill 기반 Size 선정 | Partial | Analyzing Segment Filling Ratio | EhdAssemblyUserMap/ehd-t-tu-NetworkAssistant-RatioAnalyze.htm | CATSsrUserImages/wn_FillingRatio.png (closest) | Size 자동 선정 | p2 |
| OUT-231 | 4 | 검토·확정 | OOTB | Designing by Specification Driven | RcwUserMap/fluidicinfra-t-AutomaticDetailDesign.htm | RcwUserImages/DirectionalRouting02.png (closest) | - | p1 |

집계: OOTB 15 / Partial 29 / Gap 16 (총 60)
