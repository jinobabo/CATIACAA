---
Source File: Claude\의장\SIL\Req from HWO\의장 (배관 29 UC 요구사항 PDF) + D:\Program\Korean (CATIA R2026x)
Source Type: HWO 요구사항 PDF / CATIA Manual htm·images
Scan Status: DEEP_INDEXED
Scan Date: 2026-10-02
Topics: Piping, P&ID, HVAC, Hanger, ISO, Spool Drawing, Fit/Gap
Keywords: OUT-007~OUT-227 (배관 29), ISOGEN, Multi-Discipline Drafting, Hanger Design, Generative Fluid 3D
---

# 배관 29 UC — HWO 요구항목 ↔ CATIA Fit/Gap (StoryBoard V2)

- Output: OUTPUT\STORYBOARD_ER88\HWO_VC_D6.01_StoryBoard_Outfitting_OUT-###_<Name>_V2.pptx (29개)
- Build: OUTPUT\STORYBOARD_ER88\_build\items_pip.py / imgs_pip.py / build_pip.py
- 판정은 매뉴얼 목차·본문 기준 Derived (R&D 확인 필요). 그림 없는 매뉴얼 페이지는 What's New 등 가장 가까운 그림 사용(슬라이드에 표기).
- OUT-047은 별도 요구 문서 없음 → "PIPE ISO Drawing.pdf"를 관련 문서로 사용 (Assumption).
- 전체 집계: OOTB 33 / Partial 71 / Gap 36 (총 140 항목)

## OUT-007 DUCT Auto Routing & Pressure Loss Check — OOTB 1 / Partial 2 / Gap 2
Req: DUCT Auto Routing 및 Pressure Loss Check.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Start/End Point 지정 — Air Start 지점과 End(토출구) 지점을 3D View에서 지정 | Partial | Route 생성 (Point to Point) | HvaUserMap/fluidicinfra-t-CreateRoute.htm | Start/End 지정 → Auto Routing 입력 UI | p1 |
| 2 | Start Air Pressure 입력 — Start Point의 Air Pressure 값만 입력 (이외 추가 세팅 없음) | Gap | — | - | Pressure 입력 속성 + 계산 연계 | p1 |
| 3 | 간섭 회피 자동 Routing — 기존 Pipe, Cable 등 의장품을 피해 Duct 경로 자동 생성 | Gap | — | - | Auto Routing (장애물 회피) 알고리즘 | p1 |
| 4 | Pressure Loss 계산 — 경로상 Loss 지점·값 계산, End 최종 Pressure(Pa) 산출 | Partial | Pressure Drop Calculator | PipUserMap/fluidicinfra-t-PressureDropCalculator.htm | Duct(공기) 손실계수·End Pressure 산출 | p1 |
| 5 | 경로 검토·조정 — 생성 경로와 Pressure 결과 확인 후 확정 | OOTB | Adjust Layout | HvaUserMap/fluidicinfra-t-Position-AdjustLayout.htm | - | p1 |

## OUT-008 Heat Load Calculation Auto Data Extraction — OOTB 0 / Partial 2 / Gap 3
Req: Heat Load Calculation 정보 자동 추출.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Building Spec 인식 — Building Spec의 Temperature·Humidity·Air Change 정보 인식 | Gap | — | - | AI 문서 인식 (Spec → 설계 조건) | p1 |
| 2 | Accom. Plan 인식 — Ceiling/Wall Panel, Deck Covering, Window 수량·Size, Room Dimension 추출 | Partial | Space 속성 (면적·체적) | LbdUserMap/lbd-c-About-SpaceProperties.htm | Plan → Room 치수·부재 수량 추출 | p1 |
| 3 | 열부하 요소 추출 — Room별 K-Value, Heat Loss/Gain, 인원 발열(Person/Latent), Solar·Lighting 현열 | Gap | — | - | 열부하 계산 Engine (Custom) | p1-2 |
| 4 | Load·Air-Volume 산출 — Cooling/Heating Load와 Room별 Air-Volume 산출 | Gap | — | - | 계산 결과 Report | p2 |
| 5 | Air-Con. 장비 Capacity 검증 — 산출값으로 Air-Con. System 장비 Capacity 검증 | Partial | Expert Check (Rule 검증) | KweUserMap/kwe-c-ExpertCheck-OnExpertCheck.htm | 장비 Capacity 비교 Rule | p2 |

## OUT-009 Equipment Nozzle Symbol Spec. Verification & Automation — OOTB 1 / Partial 3 / Gap 1
Req: 장비 Nozzle Symbol Spec. 검증 및 자동화.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Nozzle 정보 Setting — 장비별 Nozzle No., Pressure, Size, Conn. Type을 List로 등록 | Partial | Piping Port 정의 (Port 속성) | PleUserMap/fluidsysteminfra-t-PipingComponents-PipingPortDefine.htm | 장비 Nozzle List 입력 UI | p1 |
| 2 | Line 연결 시 Nozzle 팝업 — 장비 Symbol에 Line 연결 시 Nozzle 정보 팝업 표시 | Gap | — | - | Line 연결 Event → 팝업 UI | p1 |
| 3 | Nozzle 선택·사양 후입력 — List에서 Nozzle 선택, 사양 없는(N/A) Nozzle은 연결 후 설정 | OOTB | Piping 속성 편집 | PleUserMap/fluidsysteminfra-t-Properties-Edit.htm | - | p1 |
| 4 | Nozzle 자동 생성 — 선택한 Nozzle이 Symbol에 자동 생성 | Partial | Piping Port Size 관리 | PleUserMap/fluidsysteminfra-t-PipingComponents-PipingPortManage.htm | 선택 Nozzle → Port 자동 생성 | p1 |
| 5 | 사양 불일치 Warning·색상 — Line과 Nozzle 사양(Pressure/Size/Conn) 불일치 시 Warning + 색상 | Partial | Network 분석 | PleUserMap/diagrample-t-NetworkAnalyze.htm | Spec 비교 → Warning·Coloring | p1 |

## OUT-013 Symbol Editing Functions — OOTB 2 / Partial 1 / Gap 1
Req: Symbol 편집 기능.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Text/Symbol/Line 선택 — 이동할 Text, Symbol, Line 선택 | OOTB | Selecting Objects (Trap) | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | - | p1 |
| 2 | 방향키 이동 단위 설정 — 방향키 1회당 이동 거리(Grid/Step) 설정 | Gap | — | - | 이동 Step 설정 UI | p1 |
| 3 | 방향키 정밀 이동 — 키보드 방향키로 Text/Symbol/Line 위치 정밀 이동 | Partial | Symbol 위치·방향 수정 | PleUserMap/diagramele-t-SymbolPositionModify.htm | 방향키 Nudge 명령 | p1 |
| 4 | 이동 후 연결 유지 — 이동 후에도 Line 연결 관계 유지 | OOTB | Component 이동 (Route 연결 유지) | PleUserMap/diagrample-t-ComponentMove.htm | - | p1 |

## OUT-019 Pipe Line Equal Distribution — OOTB 2 / Partial 1 / Gap 1
Req: Pipe Line 균등 분배 기능.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 대상 Line 선택 — 균등 분배할 Line들을 선택 | OOTB | Selecting Objects (Trap) | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | - | p1 |
| 2 | 분배 영역 드래그 — 균등 분배할 영역을 드래그로 지정 | Gap | — | - | 영역 지정 UI | p1 |
| 3 | 자동 균등 분배 — 선택 영역 기준으로 Line을 등간격 재배치 | Partial | Symbol Align / Snap | EleUserMap/elp-t-SymbolAlignSnap.htm | Line 등간격 분배 Logic | p1 |
| 4 | 배치 결과 수정 — 배치 결과 확인·수정 | OOTB | Route 수정 | PleUserMap/diagrample-t-RouteModify.htm | - | p1 |

## OUT-022 P&ID Comparison System — OOTB 1 / Partial 0 / Gap 3
Req: P&ID 비교시스템 구축.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 비교 REV 선택 — 비교할 기준 REV(REV.0)와 대상 REV(REV.1) 선택 | OOTB | Diagram View Revision 관리 | PleUserMap/diagramele-t-LatestRevisionManage.htm | - | p1 |
| 2 | 속성·연결 기준 비교 — 객체 속성·연결 기준으로 변경 비교 (단순 이동 제외) | Gap | — | - | P&ID Revision 비교 Engine | p1 |
| 3 | 변경 Coloring — 라인 시스템 영향 변경 = 라인 전체, 비영향 변경 = 부분 Coloring | Gap | — | - | 영향도 판정 + Coloring | p1 |
| 4 | Cloud / REV Mark 자동 생성 — 변경 부분에 Cloud Mark와 REV Mark 자동 생성 | Gap | — | - | Mark 자동 배치 | p1 |

## OUT-026 P&ID to 3D Model Tracking — OOTB 1 / Partial 3 / Gap 0
Req: P&ID to 3D Model 추적 기능.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | P&ID Symbol → 3D 조회 — P&ID에서 Symbol 선택 시 연계 3D 모델 조회 | Partial | Open Physical in RFLP | SdpUserMap/sdp-t-OpenPhysicalinRFLP.htm | Symbol 선택 → 3D 자동 Focus | p1 |
| 2 | 주변부 Clipping 형성 — 조회 모델과 주변부를 Clipping으로 표시 | Partial | Clipping (Section Box) | Catc3dUserMap/review-t-Clipping.htm | 조회 모델 기준 Clipping 자동 | p1 |
| 3 | Clipping 조정 — Clipping 범위 조정 | OOTB | Clipping Box 수치 조정 | Catc3dUserMap/review-t-ClippingCustomize.htm | - | p1 |
| 4 | 3D → P&ID 역추적 — 3D 모델 선택 시 해당 P&ID Page Open + Auto Zoom-in | Partial | Open Logical from Physical | SdpUserMap/sdp-t-OpenLogicalFromPhysical.htm | Page Open 후 Auto Zoom-in | p1 |

## OUT-027 Open Page Connector (OPC) — OOTB 1 / Partial 2 / Gap 1
Req: Open Page Connector(OPC) 기능.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | System별 OPC 유/무 음영 — 대상 System 선택 시 OPC 유/무를 음영으로 표시 | Gap | — | - | System 기준 OPC 상태 Coloring | p1 |
| 2 | OPC 관리 List — From/To Line No., Spec, Size, DWG No., System Code, Page List | Partial | Unpaired Sheet Connector 목록 | PleUserMap/diagramele-t-UnpairedSheetConnector.htm | From/To 속성 List UI | p1 |
| 3 | Symbol 배치·Text 자동 입력 — List에서 선택해 OPC Symbol 배치, Text 값 자동 입력 | Partial | Sheet Connector로 Routing | PleUserMap/diagramele-t-SheetConnectorRoute.htm | List → 배치 + Text Template | p1 |
| 4 | 연결 Page 이동·Highlight — OPC 선택 시 연결 Page Open, From 형상 선정, Zoom-in, Highlight | OOTB | Locating Linked Sheet Connector | PleUserMap/diagramele-t-Net-SheetConnectorsDisplay.htm | - | p1 |

## OUT-029 Hydro Test Package Data Linkage — OOTB 0 / Partial 2 / Gap 2
Req: Hydro Test Package 데이터연계_R1.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Test 구간 Flag 모델링 — Hydro Test 구간 시작/끝에 Flag 모델링 | Partial | Part 배치 (In Space) | PipUserMap/fluidicinfra-t-Part-InSpacePartPlace.htm | Test Flag 객체 정의 | p1 |
| 2 | Test Package 구성 — Flag 사이 배관을 Test Package로 자동 수집 | Gap | — | - | Flag 간 배관 탐색 → Package | p1 |
| 3 | Test 구간 ISO 자동 생성 — Test 구간 ISO 도면 자동 생성 | Partial | ISOGEN ISO 생성 | PipUserMap/pip-t-ISOGEN-Generate.htm | Test Package 단위 ISO | p1 |
| 4 | P&ID 자동 Marking — P&ID의 해당 Test 구간에 Flag 자동 Marking | Gap | — | - | 3D Package → P&ID Mark | p1 |

## OUT-034 Reducer Auto-Generation — OOTB 2 / Partial 2 / Gap 0
Req: Reducer 자동 생성.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Size 상이 Line 연결 — 100A–80A 연결 시 100/80A Reducer 자동 삽입 (P&ID) | Partial | Reducer Nominal Size 관리 | PleUserMap/fluidsysteminfra-c-ReducerNominalSize.htm | P&ID Reducer 자동 삽입 | p1 |
| 2 | 3D Reducer 자동 삽입 — Size가 다른 연결부에 Reducer 자동 삽입 | OOTB | Inserting Automatic Parts | SdpUserMap/sdp-t-InsertAuto.htm | - | p1 |
| 3 | Line Size 변경 전파 — 100A → 125A 변경 | OOTB | Nominal Size 수정·전파 | PleUserMap/fluidsysteminfra-t-PipingComponents-NominalSizePropagate.htm | - | p1 |
| 4 | Reducer Size 연동 — Reducer가 125/80A로 자동 갱신 | Partial | Nominal Size 전파 (Reducer) | PleUserMap/fluidsysteminfra-c-ReducerNominalSize.htm | Reducer Size 자동 Replace | p1 |

## OUT-035 Auto Pipe Class Reflection by Fluid Info — OOTB 1 / Partial 3 / Gap 1
Req: 유체 정보에 따른 급관 자동 반영.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 유체 정보 입력 — Line에 유체 종류·온도·압력 입력 | OOTB | Line ID 생성 (속성) | PleUserMap/fluidsysteminfra-t-LineID-Create.htm | - | p1 |
| 2 | 급관 자동 적용 — 선급 Table 기준 급관을 Piping Spec에 자동 적용 (PLM 연계) | Partial | Technological Table | EseUserMap/ese-t-Table-Create.htm | 유체·온도·압력 → 급관 Rule | p1 |
| 3 | 불일치 Pipe 검색 — Table과 일치하지 않는 Pipe 검색 | Partial | Expert Check (Rule 검증) | KweUserMap/kwe-c-ExpertCheck-OnExpertCheck.htm | 급관 Check Rule | p1 |
| 4 | Cert. 누락 Valve 검색 — 급관에 연결된 Valve 중 Cert. Property 누락 검색 | Gap | — | - | Valve Cert 판정 Rule | p1 |
| 5 | Valve Cert → BOM — Valve Cert. Property를 BOM에 반영 | Partial | Physical Part Number 할당 | PleUserMap/fluidsysteminfra-t-PhysicalPNAssign.htm | Cert 속성 → BOM 전달 | p1 |

## OUT-038 Multi-User Access on Same Project P&ID — OOTB 1 / Partial 3 / Gap 0
Req: 동일 프로젝트 P&ID 에 여러 유저가 접속하여 작업 가능.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 동일 Diagram 동시 접속 — User 1, User 2가 같은 Diagram(Fuel Oil System) 동시 작업 | Partial | Diagram Editability 제어 | PleUserMap/diagrample-c-Editability.htm | 영역(객체) 단위 동시 편집 | p1 |
| 2 | 동시 편집 — 각자 담당 영역 동시 편집 | Partial | Diagram Editability 제어 | PleUserMap/diagrample-c-Editability.htm | Sheet 내 영역별 Lock | p1 |
| 3 | Lock / 충돌 관리 — 동일 객체 동시 수정 시 Lock·알림 | OOTB | Editability (Lock/Reserve) | ComUserMap/com-t-Editability.htm | - | p1 |
| 4 | 수정 History — 수정 사용자·시간·내용 History 저장 | Partial | Save as Revision | ComUserMap/com-t-Save-AsRevision.htm | 객체 단위 수정 이력 | p1 |

## OUT-045 PIPE ISO Drawing — OOTB 1 / Partial 7 / Gap 3
Req: PIPE ISO Drawing.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | ISO 대상·Split Point — ISO를 생성할 Line/Spool 선택, 분할 지점 지정 | OOTB | Adding Split Points (ISOGEN) | PipUserMap/pip-t-Isogen-AddSplitPoints.htm | - | p2 |
| 2 | 3D 기반 ISO 자동 생성 — CATIA 3D Pipe 정보 기반 PIPE ISO 자동 생성 (ASME/ISO) | Partial | ISOGEN 연계 ISO 생성 (.pcf) | PipUserMap/pip-t-ISOGEN-Generate.htm | ISOGEN Style 구성 또는 자체 생성기 | p2 |
| 2 | Non-Scale View 설정 — Non-Scale View 크기·스케일·회전·배치 설정 | Partial | ISOGEN Setup (Style) | PipAdminMap/pip-t-ad-ISOGEN-SettingUp.htm | 프로젝트별 View 설정 | p3 |
| 3 | Symbol Custom — Fitting/Joint/Valve/Support/Insulation/Tracing Symbol 교체·추가 | Partial | ISO Symbol Mapping Rule | PipAdminMap/system-c-ad-DesignRule-ISOSymbols.htm | Fitting Library ↔ Symbol 매핑 UI | p3-4 |
| 3 | 속성 연동 Annotation Rule — CATIA 속성·사용자 정의·외부 DB 속성 표시, Rule 사용자 정의 | Partial | Annotation Rules | SdwUserMap/sdw-t-AnnotationRules-Create.htm | 외부 DB 속성 연계 | p4 |
| 3 | Dimension Rule·Overlap 방지 — 치수 Rule Custom, Annotation 위치 조정·Overlap 방지, Page 연결 번호 | Partial | No Overlap Success Condition | SdwUserMap/sdw-c-SuccessCondition-NoOverlap.htm | ISO 치수 Rule·Page 연결 표기 | p9 |
| 4 | Support 정보 표기 — Support 기호·치수, 여러 Pipe를 지지하는 Support 정보 표기 | Gap | — | - | Support ISO 표기 Rule | p3 |
| 5 | BOM·Spool·Weld Table — BOM/Spool/Weld Table 자동 생성, View Symbol과 Mapping | Partial | Bill of Material 생성 | GdrUserMap/gdr3dmaster-t-Annotations-BillofMaterialCreate.htm | Spool·Weld Table + Mapping | p5-6 |
| 6 | 도면 Template Custom — 도면 크기·Logo·Frame·Title Block·Table 위치를 일반 사용자가 Custom | Partial | Sheet 생성 (Template) | SdwUserMap/sdw-t-CreateSheets.htm | 전용 Custom UI | p7-8 |
| 6 | Revision·외부 DB 연동 — Rev No/Date/승인자 표기, 첫 Rev + 최신 Rev 표기 규칙, Oracle DB 연동 | Gap | — | - | Revision 표기 Rule + DB I/F | p7 |
| 6 | Rule-driven·API·오류 안내 — Rule/Config 기반 확장, Plug-in, API, 원인·조치 포함 오류 Log | Gap | — | - | Plug-in 구조 + 오류 안내 체계 | p10 |

## OUT-047 P&ID based ISO Drawing Automation — OOTB 2 / Partial 2 / Gap 0
Req: PIPE ISO Drawing.pdf (관련 문서 / related doc)

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | P&ID Line Marking — P&ID에서 도면화할 Line Marking | Partial | Line ID 선택 | PleUserMap/fluidsysteminfra-t-LineID-Select.htm | Marking → 도면화 대상 등록 | p2 |
| 2 | 연계 3D 모델 수집 — Marking Line에 연계된 3D 배관 모델 수집 | OOTB | Logical to Physical Assistant | SdpUserMap/catl2p-t-LogicaltoPhysical-Start.htm | - | p2 |
| 3 | 2D(ISO) 자동 생성 — 수집 모델로 ISO 도면 자동 생성 | Partial | ISOGEN ISO 생성 | PipUserMap/pip-t-ISOGEN-Generate.htm | Marking Line 일괄 ISO | p2 |
| 4 | ISO 도면 Update·저장 — 생성 도면 검토·저장 | OOTB | ISO 도면 Update | PipUserMap/pip-t-ISOGEN-UpdateDrawing.htm | - | p2 |

## OUT-049 Piping and HVAC Model Splitting Automation — OOTB 1 / Partial 2 / Gap 2
Req: 배관 및 HVAC 모델 Splitting 자동화.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Split 기준 지정 — Block Seam, Fitting, Area 기준 Split | Partial | Splitting a Pipe | PipUserMap/fluidicinfra-t-Pipe-Split.htm | Block Seam / Area 기준 일괄 Split | p1, p10-11 |
| 2 | Split Option 설정 — 새 Pipe 생성 유무, 연결 Branch 포함, 저장공간 Home/Away, 이름 Split-of/Auto | Gap | — | - | Option UI + 저장 구조 규칙 | p4-9 |
| 3 | Joint Fitting Assy 생성 — Flange–Gasket–Flange, Coupling-Weld 등 Joint Assy 생성 | Partial | Pipe에 Part 삽입 | PipUserMap/fluidicinfra-t-Parts-InsertinPipe.htm | Joint Assy 자동 삽입 | p1 |
| 4 | Gasket 소속 규칙 — CASE 1: 분할 Branch 하위 / CASE 2: 원 Branch 잔류 | Gap | — | - | Gasket 귀속 Rule | p10 |
| 5 | Block별 결과 확인 — Block별 분할 결과와 연결성 확인 | OOTB | Network Assistant | PipUserMap/fluidicinfra-t-NetworkAssistant.htm | - | p1 |

## OUT-056 Piping Multi Branch Modeling — OOTB 2 / Partial 1 / Gap 1
Req: 배관 Multi Branch 모델링.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 대상 Line 선택 — 계장 Tubing 여러 가닥 또는 Double Wall 쌍 선택 | OOTB | Selecting Objects (Trap) | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | - | p1 |
| 2 | 간격·정렬 설정 — 가닥 간격, 기준 가닥 Side 배치 설정 | Gap | — | - | Multi Route 배치 UI | p1 |
| 3 | 기준 경로 Routing — 기준 가닥 경로 Routing (Tray 따라 가능) | OOTB | Route 생성 | HvaUserMap/fluidicinfra-t-CreateRoute.htm | - | p1 |
| 4 | 나머지 가닥 동시 생성 — 나머지 가닥 / Inside·Outside Pipe 동시 생성 | Partial | Duplicating Instances | PipUserMap/fluidicinfra-t-DuplicateInstance.htm | Offset Route 동시 생성 | p1 |

## OUT-063 Piping Model Multi Editing — OOTB 3 / Partial 1 / Gap 0
Req: Piping Model Multi 편집기능.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 다중 선택 (점선) — 편집할 배관 다중 선택, 점선 표시 | OOTB | Selecting Objects (Trap) | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | - | p1 |
| 2 | Handler 이동·회전 — Handler로 선택 개체 이동·회전 | OOTB | Part 이동 (Robot) | PipUserMap/fluidicinfra-t-Position-PartMove.htm | - | p1 |
| 3 | 연결 유지·끊김 표시 — 유지 가능 부위는 연결 유지, 불가 부위는 끊김 표시 | Partial | Connecting / Disconnecting Parts | PipUserMap/fluidicinfra-t-Parts-Connect.htm | 끊김 위치 시각 표시 | p1 |
| 4 | 결과 확정 — 편집 결과 확인·확정 | OOTB | Adjust Layout | HvaUserMap/fluidicinfra-t-Position-AdjustLayout.htm | - | p1 |

## OUT-067 LNGC Cargo Support Modeling Automation — OOTB 1 / Partial 3 / Gap 3
Req: LNGC Cargo Support 모델링 자동화.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Load Summary Import — GTT/CAESAR II Load Summary(.xlsx) Import (External/Internal Excel, Current Element) | Gap | — | - | Excel Import + Node Point 매칭 | p2, p5-9 |
| 2 | 야드 Table 계산·수정 — 야드 기준 수식으로 Support별 사양 계산, 수식 수정 가능 | Partial | Technological Table | EseUserMap/ese-t-Table-Create.htm | 야드 Table 수식 편집 UI | p2 |
| 3 | Row Preview·Focus·Clip — UI Row 클릭 시 생성될 Support Preview, 3D Focus, Clip Plane | Gap | — | - | Preview / Navigate 도구 | p4, p14-15 |
| 4 | Support 자동 모델링 — 최적 Cargo Support 모델링, 해석값·Table 값 속성 저장 | Partial | Hanger Instantiate | HgrUserMap/hgr-t-Hanger-Instantiate.htm | Table 기반 Type/Size 결정 | p19-21 |
| 5 | 새 기준 Modify·재계산 — 새 기준(Key-in/Import)으로 기존 Support를 최적 사양으로 수정 | Gap | — | - | 기존 Support Re-sizing | p2, p16 |
| 6 | Support 설계 검증 — Support 최적 상태 검증 | OOTB | Validating Following Support Design | HgrUserMap/hgr-t-Design-Validate.htm | - | p17 |
| 6 | Confirm·Export — Confirm/Reject 상태 관리, Table Excel Export | Partial | Generating a Report | HgrUserMap/hgr-t-GenerateReport.htm | Confirm 상태 + Export 양식 | p10, p17-18 |

## OUT-068 Insulation Modeling Automation and Editing — OOTB 2 / Partial 2 / Gap 0
Req: Insulation 모델링 자동화 및 편집 기능.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | P&ID 연계 배관 모델링 — P&ID Line 기준 배관 모델링 | OOTB | Logical to Physical Assistant | SdpUserMap/catl2p-t-LogicaltoPhysical-Start.htm | - | p1 |
| 2 | Insulation 자동 생성 — P&ID Line Insulation 속성으로 Insulation 자동 생성 | Partial | Adding Insulation | PipUserMap/fluidicinfra-t-Insulation-Add.htm | Line 속성 → 자동 적용 | p1 |
| 3 | Handler 구간 편집 — Handler로 Insulation 시작/끝 구간 편집 | Partial | Modifying Insulation | PipUserMap/fluidicinfra-t-Insulation-Modify.htm | Handler 구간 편집 | p1 |
| 4 | 3D 단독 적용 — P&ID와 무관하게 3D 모델에만 Insulation 적용 | OOTB | Adding Insulation (3D) | PipUserMap/fluidicinfra-t-Insulation-Add.htm | - | p1 |

## OUT-069 Fire Integrity-based Piping Insulation Modeling and Quantity Calculation — OOTB 0 / Partial 3 / Gap 1
Req: Fire Integrity 기반 배관 Insulation 모델링 및 물량 산출.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Fire Class별 Rule 설정 — Fire Class(A-60 등)별 Insulation 길이(450mm)·사양 Rule | Partial | Technological Table | EseUserMap/ese-t-Table-Create.htm | Fire Class Rule Table | p1 |
| 2 | 관통 배관 자동 탐색 — Fire Integrity Area 기반 Fire Class Wall 관통 배관 탐색 | Gap | — | - | Wall–Pipe 관통 판정 | p1 |
| 3 | Insulation 자동 생성 — Rule대로 관통부 Insulation 생성, Insulation 전용 Tree 하위 | Partial | Adding Insulation | PipUserMap/fluidicinfra-t-Insulation-Add.htm | 관통부 ±길이 자동 + Tree 지정 | p1 |
| 4 | Site/Zone별 물량 산출 — Site/Zone별 Fire Wall 관통 Insulation 총 물량 | Partial | Spreadsheet Export | PipUserMap/InfraSpreadsheet-t-SpreadSheetExport.htm | Zone 집계 Report | p1 |

## OUT-070 Auto SPOOL Cutting — OOTB 1 / Partial 2 / Gap 1
Req: Auto SPOOL Cutting 기능.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Rule Set 설정 — 후처리(도금·인산피막·Aluminizing·Lining 등)·관경별 길이, 급관별 Connection Type | Partial | Technological Table | EseUserMap/ese-t-Table-Create.htm | Practice 형상 Rule UI | p1 |
| 2 | 대상 Line 선택·RUN — Spool Cutting할 Line 선택 후 RUN | OOTB | Creating Spools Automatically | SdpUserMap/fluidicinfra-t-AdvancedSpool-AutomaticSpool.htm | - | p1 |
| 3 | Flange 자동 배치 — Rule 길이에 따라 분할 위치에 Connection(Flange) 자동 모델링 | Partial | Pipe에 Part 삽입 | PipUserMap/fluidicinfra-t-Parts-InsertinPipe.htm | Rule 길이 → Flange 자동 삽입 | p1 |
| 4 | Practice 문건 생성 — 설정 Rule로 Piping Practice 문건 생성 | Gap | — | - | Rule → 문건 Template | p1 |

## OUT-076 HVAC Support Modeling — OOTB 0 / Partial 4 / Gap 2
Req: DUCT Support 모델링.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Insert Hanger 위치 — Offset X/Y/Z 또는 Component 시작/끝 기준 Distance로 위치 지정 | Partial | Standard Placement | HgrUserMap/hgr-t-StandardPlacement.htm | Offset / Distance 입력 | p1-2 |
| 2 | Hanger Type·Parameter — 호선별 Hanger Type 목록, Parameter 입력·형상 Preview | Partial | Hanger Instantiate | HgrUserMap/hgr-t-Hanger-Instantiate.htm | Parameter UI + Preview | p1 |
| 3 | Support 저장공간·Type — Zone/저장공간, Name(Prefix·Serial), Side Width, Height(Pick 최단거리), Gap | Partial | Following Support 생성 | HgrUserMap/hgr-t-PrimarySupport-Create.htm | Height Pick 최단거리, Naming | p3 |
| 4 | Link Spool·Hole·Pad·Snip — Support–Hanger Link(Spool DB·제작도 포함), Hole/Slot, Pad·Snip | Gap | — | - | Option + Utility | p4 |
| 4 | Spiral Duct Support — L/Y/I/T Type, Panel·Pipe 선택 시 치수 자동, Rotate·Flip·Offset·Fixing | Partial | Engineering Templates | HgrUserMap/hgr-t-EngineeringTemplates.htm | Type별 Template + 자동 치수 | p5-10 |
| 5 | Sing Hanger·W/H·Rotate — Sing Hanger(좌→우→양쪽), W/H 교환, 90° Rotate | Gap | — | - | Hanger Utility 버튼 | p1 |

## OUT-084 Submarine DESIGN TEMPLATE-based BOLT Modeling Automation — OOTB 1 / Partial 3 / Gap 0
Req: 잠수함 DESIGN TEMPLATE 기반 BOLT 모델링 자동화.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Bolt Design Template — Bolt 규격·개수·배열 Template 선택 | Partial | Engineering Templates | HgrUserMap/hgr-t-EngineeringTemplates.htm | Bolt Template 구축 | p1 |
| 2 | Structure 상 위치 지정 — 선체화된 Structure 원하는 위치 지정 | OOTB | Contextual Placement | HgrUserMap/hgr-t-ContextualPlacement.htm | - | p1 |
| 3 | Bolt 모델링 — Template대로 Bolt 배열 모델링 | Partial | Multi-Instantiation | HgrUserMap/asd-t-MultiInstantiation-Define.htm | 배열 자동 + Hole 연계 | p1 |
| 4 | BOM 전송 — Bolt 자재 BOM 전송 | Partial | Generating a Report | HgrUserMap/hgr-t-GenerateReport.htm | EBOM / 발주 연계 | p1 |

## OUT-085 Submarine BANK Support Modeling Program — OOTB 1 / Partial 2 / Gap 1
Req: 잠수함 BANK 서포트 모델링 프로그램.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 대상 배관 선택 — Bank Support로 묶을 배관 다중 선택 | OOTB | Selecting Objects (Trap) | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | - | p1 |
| 2 | Pipe 순서·Plate 방향 — Pipe 순서와 Plate 방향 설정 | Gap | — | - | 순서·방향 설정 UI | p1 |
| 3 | Plate·Hole·Packing 모델링 — Plate에 여러 Hole + Packing 자재 자동 모델링 | Partial | Secondary Support 생성 | HgrUserMap/hgr-t-SecondarySupport-Create.htm | 다중 Hole·Packing 자동 | p1 |
| 4 | Bank Support 제작도 — Bank Support 제작도면 생성 (Sample 형식) | Partial | View from 3D | GdrUserMap/gdr3dmaster-t-ViewFrom3DCreate.htm | 제작도 Template | p1 |

## OUT-108 P&ID Auto-Creation — OOTB 2 / Partial 1 / Gap 3
Req: P&ID 자동 작성 (구현방안 검토 협의 필요).pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 입력 데이터 선택 — 대상 System과 PLM 호선·유사 실적선·Building Spec 데이터 선택 | Gap | — | - | PLM 데이터 수집 I/F | p1 |
| 2 | Rule 기반 초안 — Rule Based Diagram 초안 작성 | Partial | Generating Piping Diagram | PleUserMap/diagrample-t-PipingDiagramGenerate.htm | Rule·실적 기반 생성 Logic | p1 |
| 2 | AI 기반 초안 — AI 기반 Schematic Diagram 작성 | Gap | — | - | AI 생성 모델 | p1 |
| 3 | 부족 데이터 입력 — 필요 시 누락 데이터 추가 입력 | OOTB | Spreadsheet 속성 편집 | PleUserMap/InfraSpreadsheet-t-PropertiesEdit.htm | - | p1 |
| 4 | AI Chatbot 수정 — 설계원 또는 AI Chatbot 명령으로 도면 수정 | Gap | — | - | Chatbot ↔ Diagram API | p1 |
| 5 | 정식 P&ID 확정 — 초안 검토 후 정식 P&ID로 확정 | OOTB | Save as Revision | ComUserMap/com-t-Save-AsRevision.htm | - | p1 |

## OUT-214 Piping Shop Drawing Automation (2D, 3D) — OOTB 1 / Partial 5 / Gap 2
Req: 배관 제작도 자동화 (2D, 3D) .pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Spool 조회 (CE/Query) — CE 지정 후 Query/Indicate, Proj/Dwg/Stage-Block/Rev 필터 | Partial | Pipe Spool Batch | SdwUserMap/sdw-t-Batch-CreatePipeSpoolBatch.htm | HWO 조회 필터 UI | p2 |
| 2 | Sel. ALL·일괄 생성 — 전체 Spool 선택 후 일괄 생성 | OOTB | Automation Process Batch | SdwUserMap/sdw-t-Batch-AutomationProcessBatch.htm | - | p2 |
| 3 | 4 View Template — 4 View Template, Single Line, Bend 직각·Elbow 곡선 | Partial | Creating Views using Automation | SdwUserMap/sdw-t-Views-CreateViewsAutomation.htm | 4 View Template + Single Line | p1, p3, p6 |
| 4 | 2D Auto Dimension·Bending — Fitting 간 치수, Flange Rotate·Slope, Bending 정보(앞/뒷거리) | Partial | Bend Data Table | SdwUserMap/sdw-c-Batch-BendDataTable.htm | 겹침 방지 배치 + 앞거리 표기 | p3, p13-14 |
| 4 | 자재 List·상단/좌측 정보 — 도면번호·Spool Rev·Paint·선급·NDE 등 정보, 자재 Numbering | Partial | Feed and Cutting Table | SdwUserMap/sdw-c-Batch-FeedCuttingTable.htm | HWO Title·자재 코드 매핑 | p9-12 |
| 4 | 특수 표기 (Seam·GVPT 등) — Shipside Bracket, Center Flange, 이중도장, 유첨, Welding Seam, 가접, GVPT, 끝단(PE/BE) | Gap | — | - | HWO 특수 표기 Rule | p4-5 |
| 4 | 3D Auto Dimension — 3D 모델에 2D와 동일 정보 자동 표기 (Whitespace) | Partial | 3D Length Dimension | FtaUserMap/fta-t-Dimensions-Length.htm | 3D 자동 배치 Logic | p16 |
| 5 | PDF·Series Update — PDF 저장 경로·Watermark, Printer/HPGL, Series 호선정보 갱신 | Gap | — | - | 출력 연계 + Series Update | p2, p15 |

## OUT-217 DUCT Installation Drawing Utility — OOTB 1 / Partial 3 / Gap 1
Req: DUCT 설치도면 Utility.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | 설치정보 Check 표기 — H값, 가로/세로 Size, Length, Pcs No., Arrow 등 Check 표기 | Partial | Multi-Object Annotation | SdwUserMap/sdw-t-Annotation-MultiObject.htm | Check 항목 선택 UI | p3 |
| 2 | Tag·장비명·Section Mark — Support 번호, Damper Tag, 장비 이름, Section Mark, Inside Radius | Partial | Annotation Rules | SdwUserMap/sdw-t-AnnotationRules-Create.htm | Duct 전용 Rule | p4 |
| 3 | Up/Down·Hatch·Gasket — Up/Down Symbol, Hatch, 면적, Gasket(P/F/R/N) 표기 | Partial | Object Area Fill | SdwUserMap/sdw-t-Annotation-ObjectAreaFill.htm | Up/Down Symbol·Gasket 코드 | p1, p4 |
| 4 | Page No. 자동 생성 — Drawing List 불러와 Create No.로 우측 상단 Page No. 자동 입력 | Gap | — | - | Drawing List 연계 | p2 |
| 5 | Text 일괄 변경 — Option 선택 후 Text 일괄 변경 | OOTB | Find and Replace Text | GdrUserMap/gdr3dmaster-t-Annotations-TextFindReplace.htm | - | p2 |

## OUT-219 Submarine Dedicated SUPPORT Shop Drawing Generation Program — OOTB 1 / Partial 3 / Gap 0
Req: 잠수함 전용 SUPPOORT 제작도 생성 프로그램.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Support 선택 — 제작도를 만들 Support 선택 | OOTB | Selecting Objects (Trap) | ComUserMap/exp3dbasics-t-PointerSelectionTrap.htm | - | p1 |
| 2 | 절대좌표 3각법 View — 원현 선체 Support를 절대좌표 기준 정면·평면·측면 View로 생성 | Partial | View from 3D | GdrUserMap/gdr3dmaster-t-ViewFrom3DCreate.htm | 선체 좌표계 기준 View 자동 | p1-2 |
| 3 | 좌표 치수 — 절대좌표 치수 표기 | Partial | Coordinate Dimension | GdrUserMap/gdr3dmaster-t-Dimensions-CoordinateDimension.htm | 좌표 치수 자동 배치 | p2 |
| 3 | 부품표 — Support 부품표 표기 | Partial | Bill of Material 생성 | GdrUserMap/gdr3dmaster-t-Annotations-BillofMaterialCreate.htm | 부품표 양식 | p2 |

## OUT-227 Butt Welding Pipe Connection Welding Seam Notation Automation — OOTB 0 / Partial 3 / Gap 1
Req: Butt Welding Pipe 의 연결부 Welding Seam 표기 자동화.pdf

| Step | HWO 요구 항목 | 판정 | CATIA 대응 | 매뉴얼 | 개발 필요 | Req p |
|---|---|---|---|---|---|---|
| 1 | Seam 체계 Library — Pipe Spec Component Library를 Welding Seam 체계로 구축 | Partial | Pipe Reference 생성 | PipAdminMap/fluidicinfra-t-ad-PipeReferenceCreate.htm | Seam 형상·각도 Parameter | p2 |
| 2 | Seam 각도 입력·3D 표시 — 사용자 각도 입력, 3D 모델에 Welding Seam 표시 | Gap | — | - | Seam Feature 표시 | p2 |
| 3 | Seam 회전 (Tubi만) — Model Editor로 다른 Fitting 유지한 채 Tubi만 회전 | Partial | Orienting Parts | PipUserMap/fluidicinfra-t-Position-Orient.htm | Pipe 축 회전 (Seam 각도) | p3 |
| 4 | 제작도 Seam 각도 표기 — Spool 제작도에 Welding Seam 각도 자동 표기 | Partial | Seam Data Table | SdwUserMap/sdw-c-Batch-Seam-DataTable.htm | HWO 제작도 Seam 표기 | p4 |
