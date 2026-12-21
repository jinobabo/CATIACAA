---
Source File: D:\Program\Korean (CATIA R2026x User Assistance) — PipUserMap, PipAdminMap, PleUserMap, SdpUserMap, EseUserMap
Source Type: HTML Help pages (본문 Deep Scan)
Source Version: R2026x GA
Scan Status: DEEP_INDEXED (Piping Spec / Line ID / Spec-driven routing 범위)
Scan Date: 2026-09-24
Last Deep Scan Date: 2026-09-24
Topics: Piping, Specification, Line ID, Service, Technological Table, Spec Driven, Comply with Spec
Keywords: Line ID, Pipe Specification, Context Section, Engineering Specification, Technological Table, Part Filter, PipingBRPropagateLineIDInfoToMembers, PLMIdentificationInitialization, Transfer Line ID, Comply with Specifications
Used by: OUTPUT/STORYBOARD_STEP/...OUT-018..._V2.pptx
---

# CATIA Piping — Spec / Line ID Deep Index

## 핵심 개념 (Confirmed)
- **Line ID** = Logical Line 식별 객체. RFLP Logical 트리(System > Subsystem)에 생성. 공통 속성: Standard, Nominal Size, Pipe Specification (+ Operating Pressure/Temperature, Pipe Insulation Specification, Fluid). Pipe 생성·Part 배치 시 Standard/Nominal Size/Pipe Spec 자동 상속. (PipAdminMap/fluidicinfra-c-ad-About-LineID.htm)
- **Line ID 생성**: Create Line ID → Logical reference 선택 → Line Type=Piping Line, Standard, Nominal Size, Pipe Specification → OK (옵션: Launch line ID properties after creation). Spec 정의 시 Standard는 Out-of-spec 불가, Nominal Size는 가능. (PleUserMap/fluidsysteminfra-t-LineID-Create.htm, PipAdminMap/pip-t-PipingLine-CreateLine.htm)
- **Context Section** (Data Information 패널): Discipline → System → Line ID → (Insulation) Specification → Route Type → Standard → Nominal Size. 상위 변경 시 하위 자동 갱신. Line ID 설정 시 Specification이 Line ID 값. Spec 설정 시 Standard는 Spec 속성, Nominal Size는 Spec의 Nominal Size 테이블에서. 괄호 표시: Out Line ID / No resource set. (PipUserMap/CATDataInfoPanel-c-Context.htm)
- **Line ID Properties Section**: Title, Standard, Nominal Size, Pipe Spec, Pipe Insulation Spec, Fluid, Operating Pressure/Temperature. (CATDataInfoPanel-c-LineIDProperties.htm)

## Spec Table 전산화 — Engineering Specification Capture & Reuse (Confirmed)
- Technological Table: 허용 파라미터·기술 솔루션 목록(부품 타입, 사이즈 등). 최대 30,000 rows. Table → Part Filter → Specification 순으로 구성(상호 링크, 불일치 방지). Free Edition Mode, Unset 값, Reference(링크) 컬럼, Key 개념. (ese-c-Table.htm)
- 파일에서 생성: Add > Create Tables from files > From Disk(Input Format, Discipline, Table type, 파일) 또는 From Data Setup(기존 Resource → ESE Table 마이그레이션). (ese-t-Table-CreateFromFile.htm)
- Specification 생성: Add > Content > Piping Physical Engineering Specifications. Piping Specification 속성: Standard, Max/Min Temperature, Max/Min Pressure, Fluid, Fluid Category. (ese-t-Spec-Create.htm, ese-r-PipingEnsSpecification.htm)

## Spec Driven 설계 (Confirmed)
- Route by Spec Driven: Rigid/Flexible Pipe → Select/Query Line ID → (ESE) Part Filter 결과 Pipe 목록 또는 (File-based) Pipe Reference Table → Turn Rule → Min Straight Length → In-spec / Out-of-spec / Non-spec → 라우팅. Low Light, Line ID Usage. 전제: Physical Product가 Logical reference에 Implement 링크, Line ID 1개. (SdpUserMap/sdp-t-CreateRouteBySpecDriven.htm)
- Spec 영향 명령: Automatic parts, End style, Branch rule, Insulation. (sdp-c-MoreAboutSpecDriven.htm)
- Spec 결정 우선순위: Physical 인스턴스 > Logical > Line ID; Line ID와 다르면 Out-of-Spec. (sdp-c-AboutSpecificationOnPhysicalObjects.htm)
- Create Route 일반: Fluid Design > Create Route, Table Browser(Routing Preferences). (PipUserMap/fluidicinfra-t-CreateRoute.htm)

## 속성 전파 / 재부여 (Confirmed)
- Line ID Transfer(PLE): Member 추가/제거. 공통 속성은 Member 값이 Override되지 않은 경우 자동 전파. Business Rule **PipingBRPropagateLineIDInfoToMembers**: Member 추가 시·Line ID 속성 수정 시 전 Member에 실행. (PleUserMap/fluidsysteminfra-t-LineID-Transfer.htm)
- Line ID Propagation: Pipe 연장 시 자동 전파, Branch/Reducer/Equipment/다른 Line ID/네트워크 분기에서 중단. (diagrample-c-LineIDPropagation.htm)
- 3D: Transfer Objects to other LineID (Context에서 대상 Line ID 지정 → Part Mode/Part Selection → Shortcut toolbar). (SdpUserMap/sdp-t-TransferLineID.htm)
- Comply with Specifications: From Object / From LineID, 상태 색상 Grey(적합)/Green(1개 자동)/Yellow(복수 선택)/Red(없음)/Blue(유지). Line ID 또는 Logical part 연결 + Spec 정의 필요. 추가 필터 PipSpecAdditionalFilteringForLogicalAttributes, L2P_ExecutePrePostActionProcess. (SdpUserMap/sdp-t-ComplyWithSpec.htm)
- 명칭 규칙: PLM Opening PLMIdentificationInitialization, 샘플 PipingPipeRefIdentification.CATRule / PipingInstanceIdentification.CATRule (Rule Family PLMBusinessLogicIdentification_Physical_Piping). (PipAdminMap/system-c-ad-DesignRule-ObjectNaming.htm)

## HWO OUT-018 매핑 (Derived)
| UC Step | CATIA 기능 |
|---|---|
| 1 Service 선택 | Line ID(=Service) 선택, Context Section |
| 2 Spec 조회 | ESE Technological Table/Part Filter/Specification, Context Spec |
| 3 Line 배치 | Route by Specification Driven |
| 4 속성 자동 부여 | Line ID 상속 + PipingBRPropagateLineIDInfoToMembers + Naming Rule |
| 5 Service 변경 재부여 | Line ID 속성 수정/Transfer + Comply with Specifications |
| Alt: Spec 없음 | Context "No resource set", Comply Red → 오류/중단은 Customization (Estimate) |

## 사용 이미지 (Manual)
PipAdminImages/wnLineId030NLS, umlBasicConcepts010/020NLS, wnBasicConcepts010NLS; PleUserImages/wnSelectLineID01/02NLS, wnTransferLineID01NLS, wnLID3DLogicalRouting02/04NLS; EseUserImages/Piping_Key_SpoolRule.
