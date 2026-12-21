# HWO SFD Import: CAA API Mapping v03 (R2026x)

작성일: 2026-10-30
기반: v02 매핑(`HWOSfdImport_CAA_MAPPING_v02.md`)과 검증 보고서(`HWOSfdImport_CAA_Verification_v01.md`)
표기: **[C]** 매뉴얼에 시그니처와 용법이 모두 있음 · **[D]** 여러 페이지를 조합해 도출 · **[E]** 첫 실행 때 확인

## 1. Bridge 함수 ↔ CAA API
| Bridge v03 함수 | CAA API | 근거 | 수준 | v02 대비 |
|---|---|---|---|---|
| GetActiveSfdRoot | UI-active → `CATIMmiUsePrtPart` → `GetPrtContainer` → `CATISfdUsePart::IsSFDSystem` | UC-UIA, REF CATISfdUsePart | C / E(진단값) | 같음 |
| **LoadSrsPlanes** | `CATIRfgUsePart::GetPlaneSystems` → `CATISrsUseGridSet::GetNamingPrefix / GetGroupFaces / GetFacesOfGroup` → `CATISrsUseGridFace::GetShortName`, `CATIAlias::GetAlias`. 원점면은 `GetCentreLinePlane / GetMidShipPlane` | REF CATStrUseItf / CATSrsUseItf | D (이름 형식 E) | 신규 |
| **FindSrsPlaneByName** | 위 캐시에서 `LONG.14` 등을 이름으로 찾음 (샘플 helper `GetReferencePlaneFromAlias`와 같은 역할) | UC CreatePanel / CreateStiffener | D | 신규 |
| **ConvertToSrs** | `CATSrsUseInstantiateService::CreateSrsCoordinateConverter` → `ConvertAbsoluteCoordToSrsCoord(point, list)` (순서 CROSS, LONG, DECK) | REF, UC-CNV | C / E(문자열 형식) | 신규 |
| GetPlanePositionMm | `CATIMmiUseGeometricalElement::GetGeomCharacteristicPoints` | REF | D | 신규 |
| CreateRefPlane / CreateRefLine | `CATIGSMUseFactory::CreatePlane(parm×4)`, `CreatePoint(parm×3)`, `CreateLine(f,f,f)` + `InsertInProceduralView` + Update | REF (원문 확인) | C | 같음 |
| FindPanelOnPlane | `GetPanels` → **`CATIStrUsePanelSurf::GetSupport(CATBaseUnknown_var&, occ, occ)`** → BBox | REF (1인자 버전 R418 Deprecated) | C | **수정** |
| CreatePanel | `CATISfdUseFunctionFactory::CreatePanel` → Category → **`SetSupport(base, NULL_var, NULL_var)`** → 두께/Offset/Throw → `SetLimitingObject(obj,occ,occ,key)` + `SetOrientation(StrUnknownOrientation,-1)` → Material | UC CreatePanel, REF | C | **수정** |
| CreatePlateOnPlane | `CATISfdUsePlatesMngt::SetCuttingElements` → `Run()`(CATTry) → `GetPlates` | UC CreatePanel | C | 같음 |
| CreateStiffenerOnCurve | `AddStiffener` → `SetType(catStrProfileCrv)` → `SetReference(DMS)` + `SetCurve(line)` → ApplyStiffenerSpec | UC CreateStiffenerOnCrv | C | 이름 변경 |
| **CreateStiffenerSurfSurf** | `AddStiffener` → `SetType(catStrProfileSurfSurf)` → `SetFirstSurface(DMS,occ,occ)` + `SetSecondSurface(SRS,occ,occ)` → `GetSecondOffset().ValuateReal` → `CATIStrUseProfileLimitMngt::SetLimitingObject(catStrProfileStart/End, plane)` → ApplyStiffenerSpec | UC CreateStiffener, EditStiffener | C / E(Offset 부호) | 신규 |
| ApplyStiffenerSpec | Category → `SetAutomaticName(FALSE)` + `SetName` → `SetSectionName` → `SetAnchorPoint` → `SetWebOrientation` + **`SetFlangeOrientation(Global)`** → `SetAngleMode(catStrNormalToPlate)` → `SetWebAnchorPointOffsetMode(catStrPlateFace)` → Material | UC CreateStiffener, REF SectionMngt | C / E(방향 결과) | **수정** (Flange, Anchor) |
| SetTraceAttributes / Transaction / Update / GetBoundingBoxMm | v02와 같음 | — | E | 같음 |

## 2. Builder 매핑 규칙 (HWOSfdBuilderCAA)
| 파라미터 | CAA 값 |
|---|---|
| `web` (0,0,-1) | `StrGlobalOrientation_Zm` (방향 벡터 → `StrGlobalOrientation_Xp…Zm`) |
| `flange` (0,-1,0), 단면 L/T/HP | `StrGlobalOrientation_Ym`. FB는 `StrUnknownOrientation` |
| `anchor` WEB_CENTER | `catStrWebCenter` |
| `anchor` WEB_FACE | 재료 쪽이 음수면 `anchorWebFaceNeg`(기본 `catStrWebSideLeft`), 양수면 `anchorWebFacePos`(기본 `catStrWebSideRight`) [E] |
| `throw` 판 법선 기준 | 같은 방향 `StrSameOrientation` / 반대 `StrInvertOrientation` [E] |
| `catalog_name` | `SetSectionName`. 비어 있으면 인식 단면명 사용 |

## 3. 모듈
`CATStrUseItf` · **`CATSrsUseItf`** · `CATGSMUseItf` · `CATMecModUseItf` · `CATMecModLiveUseItf` · `KnowledgeItf` · `DataCommonProtocolUse` · `ObjectModelerSystem` · `CATPLMComponentInterfaces` · `CATAfrFoundation` · `CATAfrItf` · `CATVisItf` · `CATDialogEngine` · `DI0PANV2` · `CATMathematics` · (System: `JS0GROUP`, `JS0FM`)

## 4. 검증 상태
- Core와 Dry-run: g++ 빌드 통과. 두 샘플 모두 생성 계획 정상 (SDD_Test_A: SurfSurf 4개, CARLING: On Curve 3개).
- CAA 호출: refman 원문 시그니처로 만든 stub에 대해 Bridge v03와 Builder가 오류·경고 0으로 컴파일됨 (`test/caa_refman_stubs/check.sh`). 실제 RADE 빌드는 아직 하지 않았음.
