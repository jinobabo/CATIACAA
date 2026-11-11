# HWOSectionBuilder CAA v01 — 단계 ↔ API Mapping

근거 표기: **[C]** R2026x refman에서 시그니처·반환형 확인 (`L1Class.txt`, `CATSketcherUseItf/*.htm`) · **[E]** 추정, 첫 실행에서 확인 · **[M]** 사용자 매뉴얼(SfdUserMap) 근거

## 1. 수동 / 자동 분담
| 매뉴얼 절차 | 담당 | 이유 |
|---|---|---|
| Structure Section Reference 생성, Section Standard | 사람 | Structure Section 전용 생성 API·Standard Setter 없음 (색인 검색) |
| 단면 스케치·치수 구속 | CAA | CATSketcherUseItf |
| Section 파라미터 (D, Bf, Tw, Tf, C, vxm, WallThickness, A, CatalogName, ProfileType) | CAA | KnowledgeInterfaces |
| Section Key (Feature 이름 "(N)") | CAA | CATIAlias [C], 이름 규칙 [M] |
| Simplified Representation, Anchor Point | 사람 | 전용 API 없음 |
| Design Table 연결 | CAA | CATICkeRelationFactory::CreateDesignTable [C] |
| Components Family, Resolve Items | 사람 | API 없음 ("Family" 검색 결과 없음) |

## 2. 호출 순서 (HWOSectionRunner)
1. Begin — UI-active 3D Part, 컨테이너, 팩토리
2. CreateParameter × n (DT 열 + 보조 파라미터)
3. OpenSketch → CreateSegment × n → CreateConstraint × n (H/V, 끝점 일치, 치수 → 파라미터 연결) → NameSegment × n → CloseSketch
4. CreateFormula (보조: `HWO_Overhang = (Bf - Tw) / 2`, `HWO_InnerR = vxm - WallThickness`)
5. CreateDesignTable (+ AutomaticAssociations)
6. End (Update)

## 3. API 표
| 단계 | API | 근거 |
|---|---|---|
| UI-active Part | `CATFrmEditor::GetUIActiveObject`, `CATIMmiUsePrtPart` | [C] (SFD Import v05와 동일) |
| 컨테이너 | `CATIMmiMechanicalFeature::GetPrtContainer` | [C] |
| 길이 파라미터 | `CATICkeParmFactory::CreateLength(name, m)` — 값은 m | [C] |
| 문자 파라미터 | `CATICkeParmFactory::CreateString` | [C] |
| 면적 파라미터 | `CATCkeGlobalFunctions::GetParmDictionary()->FindMagnitude("AREA")` + `CreateDimension(mag, name, m²)` | [C] 시그니처 / [E] "AREA" |
| 집계 | `CATCkeGlobalFunctions::AppendElement(publisher, elt)` | [C] |
| 기준 평면 | `CATIMmiUsePrtPart::RetrieveReferencePlanes(list)` | [C] / [E] 순서 |
| 스케치 | `CATISktUseSketchFactory::CreateSketch(support, 0)` → `CATIMmiMechanicalFeature_var` | [C] / [E] 팩토리 QI = 컨테이너 |
| 편집 | `CATISktUseSketchEditor::OpenEdition(0) / Evaluate() / CloseEdition(0,0)` | [C] |
| 선·원 | `CATISktUse2DWFFactory::CreateLine(double*,double*)`, `CreateCenterCircle(double*,double)` → `CATIMmiMechanicalFeature_var` | [C] / [E] 단위 mm |
| 구속 | `CATISktUse2DConstraintFactory::CreateConstraint(e1,pt1,e2,pt2,e3,pt3,dir,CAT2DCstType,driven,eval)` → `CATIMmiMechanicalFeature_var` | [C] |
| 구속 종류 | `Cst2DType_Horizontal / Vertical / On / Distance / Radius / Concentric` | [C] enum CAT2DCstType |
| 끝점 | `CATISktUse2DCurve::GetStartPoint / GetEndPoint` | [C] 메서드 / [E] 반환형 |
| 치수 → 파라미터 | `CATIParmDirectAccess::RetrieveDirectChildren(CATICkeParm::ClassName(), list)` → `CATICkeRelationFactory::CreateFormula(name, comment, "", dim, inputs, body, publisher, sys)` | [C] 시그니처 / [E] 구속이 CATIParmDirectAccess를 구현하는지, 인자 의미 |
| Section Key | `CATIAlias::GetAlias / SetAlias("<alias>(N)")` | [C] / [M] "Line.x(3)" |
| Isolate (방식 B) | `CATISktUseSketch::Isolate()` | [C] |
| Design Table | `CATICkeRelationFactory::CreateDesignTable(oDT, name, comment, filePath, int, int)` + `CATIDesignTable::AutomaticAssociations(pub, pub, NULL)` | [C] 시그니처 / [E] 정수 인자, 텍스트 파일 형식 |
| Update | `DataCommonProtocolServices::Update(CATIUseEntity_var)` | [C] |

## 4. 첫 실행 확인 목록
| ID | 확인 | 실패하면 |
|---|---|---|
| E1 | `_spCont`가 CATISktUseSketchFactory, 스케치가 Editor·WF·Cst 팩토리를 구현 | 결과창 "not reachable" → QI 대상을 Part/Body로 바꿔 재빌드 |
| E2 | `RetrieveReferencePlanes` 첫 원소 = xy | 스케치가 다른 평면 → 인덱스 변경 |
| E3 | 스케치 좌표 단위 mm | 단면이 1000배 → `/1000` 적용 |
| E4 | GetStartPoint 반환형 | 컴파일 오류 → 실제 헤더 형식으로 |
| E5 | 치수 구속에서 파라미터를 찾음 | 보고서 UNBOUND → 수동 Edit formula (형상은 이미 맞음) |
| E6 | CreateFormula 인자 | Formula 없음 → 보고서 확인 |
| E7 | Design Table 생성·단위 | 350 m로 해석되면 DT 열 제목을 `D (mm)` 형식으로 |
| E8 | "AREA" 크기 이름 | A 파라미터 실패 → 이름 변경 |
| E9 | Section Key 배치 | Naming Section Edges 그림과 다르면 `HWOSectionRules.cpp` 키 이름만 수정 |

## 5. Section Key 배치 (제안, [E])
| 변 | 키 |
|---|---|
| 판 쪽 바닥 | MoldedFlange1 (3) |
| Web 몰드면 / 반대면 | WebInner+ (12) / WebInner- (13) |
| Flange 윗면 | MoldedFlange2 (22) |
| Flange 아랫면 | Flange2Inner+ (16) / Flange2Inner- (17) |
| Flange 끝 | Flange2Toe+ (18) / Flange2Toe- (19) |
| Z-bar 아래 Flange 윗면 / 끝 | Flange1Inner+ (8) / Flange1Toe+ (4) |
| 닫힌 단면 외곽 / 내곽 | Outer (23) / Inner (24) |
