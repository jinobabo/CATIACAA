# HWO SFD Import: CAA v02 검증 보고서 (v01)

작성일: 2026-10-30
검증 대상: `OUTPUT/TECHNICAL/HWOSfdImport_CAA_v02.zip` (HWOSfdApiBridge v02, Add-in, Imakefile, IdentityCard), `HWOSfdImport_CAA_MAPPING_v02.md`
검증 근거: 로컬 CAA Encyclopedia `Source/win_b64.doc`
- 원문 대조: `English/CAASfdFuncDesign` Use Case 9건, `CAASrsSpaceReferenceSystem` 3건, `generated/refman` 레퍼런스 40여 페이지 (CATStrUseItf, CATSrsUseItf, CATGSMUseItf)

판정 기준:
- ✅ **일치**: 매뉴얼 시그니처와 용법이 v02와 같음
- ⚠️ **수정**: 동작은 하지만 Deprecated이거나 누락된 설정이 있음
- ❌ **설계 변경**: 매뉴얼의 표준 방식과 다름
- ❓ **미확인**: 매뉴얼에 근거가 없음. 첫 빌드나 실행 때 확인

---

## 0. 결론

1. **v02의 CAA 호출은 대부분 매뉴얼과 일치합니다.** Panel, Stiffener(On Curve), Plate, Section, Material, GSD 평면·점·선의 시그니처를 모두 refman 원문으로 확인했습니다. CARLING처럼 Grid가 없는 모델(절대좌표 방식)은 v02 구조 그대로 진행할 수 있습니다.
2. **고칠 것이 4건 있습니다.** Deprecated(R418) 메서드 2건(`SetSupport`/`GetSupport`의 1인자 버전), Flange 방향 미설정(L/T/HP에서 필요), Anchor 매핑 누락입니다.
3. **Grid 연동 설계는 바꿔야 합니다(❌).** 매뉴얼의 SFD 표준은 **Space Reference System(SRS)의 기준면(DECK.n / LONG.n / CROSS.n)**을 Support와 Limit으로 쓰고, Stiffener를 **SurfSurf 타입(패널 DMS × SRS LONG 평면)**으로 만드는 것입니다. 지난번 v3에서 설계한 "Knowledge 파라미터 + GSD Offset 평면 + Formula + 교차선 Trace"는 필요 없으며, SRS로 대체해야 합니다.
4. **v02 Bridge와 Core/Builder(v3)의 인터페이스가 맞지 않습니다.** v02는 v01 README를 기준으로 작성돼서, v3의 Grid 관련 함수 4개가 없고 함수 시그니처도 다릅니다. Builder를 맞추는 작업이 필요합니다.

---

## 1. 함수별 검증

| # | v02 함수 | v02 구현 | 매뉴얼 근거 (원문 대조) | 판정 | 조치 |
|---|---|---|---|---|---|
| 1 | GetActiveSfdRoot | UI-active → Part → `GetPrtContainer` → `CATISfdUsePart::IsSFDSystem` | REF CATISfdUsePart: `IsSFDSystem(CATSfdDiscipline&,CATUnicodeString&)`, `GetPanels` 존재. UC는 batch 세션(`GetMechanicalPartFromProduct`) 기준 | ✅ / ❓ | 진단값 해석(`SfdDisciplineAlreadyStructure`)은 실행할 때 확인. UI-active 경로(CAAMmrUcGetUIActiveObjectCmd)는 이번에 원문을 대조하지 않았음 |
| 2a | CreateRefPlane | `CATIGSMUseFactory::CreatePlane(A,B,C,D)` + `InsertInProceduralView` + Update | REF CATIGSMUseFactory: `CreatePlane(CATICkeParm_var×4)` 존재. ProceduralView: "Once aggregated the feature has to be updated" | ✅ | Grid 모델에서는 SRS 평면으로 대체 (3절) |
| 2b | CreateRefLine | `CreatePoint(parm×3)` ×2 → `CreateLine(pt,pt,NULL_var)` | REF: `CreatePoint(CATICkeParm_var×3)`, `CreateLine(feat,feat,feat)` 존재 | ✅ | 절대좌표 방식(CARLING)에서만 사용 |
| 2c | GSD Factory 획득 | `CATIGSMUseFactory_var = container` | 매뉴얼에 명시 없음 | ❓ | 첫 빌드 때 QI 확인 |
| 3 | FindPanelOnPlane | `GetPanels` → `CATIStrUsePanelSurf::GetSupport(1인자)` → BBox 비교 | REF: **`GetSupport(CATIMmiMechanicalFeature_var&)`는 R418부터 Deprecated**. 대체: `GetSupport(CATBaseUnknown_var&, occ, occ)` | ⚠️ | 3인자 버전으로 교체. SRS 평면이 Support이면 BBox 대신 **평면 이름(DECK.n) 비교**가 더 정확함 |
| 4 | CreatePanel | Factory `CreatePanel(dest, panel, FALSE)` → Category → `SetSupport(1인자)` → 두께/Offset/Throw → Limit + `SetOrientation(StrUnknownOrientation,-1)` → Material | UC CreatePanel과 순서·호출 일치. REF: **`SetSupport(1인자)`는 R418부터 Deprecated**. `SetLimitingObject(obj,occ,occ,key,idx)` 4~5인자 버전은 현행 | ⚠️ | `SetSupport(spSup, NULL_var, NULL_var)`로 교체. Throw는 UC처럼 `StrSameOrientation`이나 Global(Zp)을 쓰고 결과 확인 |
| 4' | Limit 방향 | 방향 확인을 Builder에 위임 | UC 원문: "an orientation inversion may be needed" → `InvertLimit(-1)` | ❓ | 첫 실행 때 결과를 보고 `InvertLimit` 필요 여부 확정 |
| 5 | CreateStiffener | `AddStiffener` → `SetType(catStrProfileCrv)` → `SetReference(DMS)` + `SetCurve(trace)` → Section(이름, Anchor, Web 방향, AngleMode) → Material | UC CreateStiffenerOnCrv와 일치. REF ProfileCrv: `SetReference`/`SetCurve` 1인자는 현행(Deprecated 아님) | ✅ / ⚠️ | ① **Flange 방향**: v02는 항상 Unknown. L/T/HP는 `StrGlobalOrientation_Ym` 등으로 지정해야 함. ② **Anchor**: v02는 `catStrWebCenter`만 사용. v3의 `WEB_FACE`는 `catStrWebSideLeft/Right`로 매핑해야 함(좌우 기준은 첫 실행 때 확인). ③ Grid 모델은 **SurfSurf 타입**으로 (3절) |
| 5' | Stiffener 길이 | "Trace 끝점 = 길이" 가정 | UC OnCrv에는 Limit 설정 없음. REF ProfileLimitMngt: `SetLimitingObject(catStrProfileStart/End, feat)`, `SetLimitType` | ❓ | 절대 Trace는 그대로 두고, Grid 모델은 CROSS 평면이나 패널 경계로 Limit을 명시 |
| 6 | CreatePlateOnPlane | `SetCuttingElements` → `Run()`(CATTry) → `GetPlates` | UC CreatePanel "Generate the Plate"와 일치 | ✅ | — |
| 7 | SetTraceAttributes | Knowledge String + `CATIParmPublisher::AppendElement` | SFD 객체가 CATIParmPublisher를 구현한다는 근거가 없음 | ❓ | 우선 이름(`SetName`)과 Category로 추적. 속성은 PLM 확장 속성으로 별도 검토 |
| 8 | Transaction / Update | 수동 Rollback(`DataCommonProtocolServices::Delete`), `Update(entity)` | UC는 `CAASfdModelServices::UpdateAll`(샘플 helper)을 사용. 공개 Transaction API는 없음 | ❓ | Update 단위(객체 vs Part 전체)는 첫 실행 때 확인. 샘플 helper 소스는 CAADoc(`CAAStructureFuncDesign.edu`)에 있음 |
| 9 | Imakefile / IdentityCard | LINK_WITH 14개 모듈 | refman 하단 "include the module": **CATStrUseItf**(SFD/SDD), **CATSrsUseItf**(SRS) 확인 | ⚠️ | SRS를 쓰므로 **`CATSrsUseItf` 추가**. `LOCAL_CCFLAGS`의 MAPPED 매크로는 v02 cpp에서 쓰지 않음(삭제 가능). IdentityCard 태그명은 RADE에서 확인 |
| 10 | Add-in | `CATIAfrGeneralWksAddin` + `CATAfrCommandHeader` | REF AfrInterfaces(v02 근거). GSD 전용 `CATIShapeDesignWorkshopAddin`도 존재 | ✅ / ❓ | 헤더 이름 `CATAfrCommandHeader.h`는 빌드 때 확인 |
| 11 | Section 이름 | `SetSectionName(name)` | REF: "DB를 조회해 Section 문서를 찾음" | ✅ | `catalog_name` Mapping(HWO 카탈로그명) 필수 |

**용법 메모 (원문)**
- `SetCategory`를 먼저 호출해야 합니다. Category가 alias를 다시 설정하기 때문에, 이름(`SetAutomaticName(FALSE)` + `SetName`)은 그 뒤에 지정합니다. v02는 이 순서를 지키고 있습니다 ✅.
- SFD Stiffener의 첫 번째 Surface/Reference는 반드시 **패널의 DMS**(`CATIStrUsePlate::GetDelimitedSupport`)여야 합니다. v02는 이를 지키고 있습니다 ✅.

---

## 2. CARLING (절대좌표 방식): v02로 진행 가능

Grid가 없는 모델은 v02 방식(GSD 평면·선 + Stiffener On Curve)이 매뉴얼 Use Case(CreateStiffenerOnCrv)와 같은 구조입니다. 1절의 ⚠️ 항목만 반영하면 됩니다.
- 남는 문제: 임시 Support 패널은 그대로 남습니다. 실제 모델에 갑판 패널이 있으면 `FindPanelOnPlane`이 그 패널을 재사용합니다.

---

## 3. Grid 연동 (SDD_Test_A, v3): 설계 변경 (❌ → SRS 방식)

### 3-1. 매뉴얼의 표준 방식
| 요소 | 매뉴얼 방식 (원문) | v3 설계 (변경 전) |
|---|---|---|
| Grid | **SRS Part**: `CATISrsUsePart::CreatePlaneSystems(prefix, orientation, symmetry, spacing, directionName)`. 평면 이름 `DECK.n / LONG.n / CROSS.n` | Knowledge 파라미터 + GSD Offset 평면 + Formula |
| 패널 Support | `SetSupport(SRS 평면 "DECK.1")` (UC CreatePanel) | Grid 평면(GSD) |
| 패널 Limit | `SetLimitingObject(SRS 평면 "CROSS.10", "LONG.-15" …)` + `SetOrientation` | 절대 경계 |
| Stiffener | **`catStrProfileSurfSurf`**: `SetFirstSurface(패널 DMS)`, `SetSecondSurface(SRS "LONG.1")` (UC CreateStiffener). `GetSecondOffset`으로 Grid 기준 Offset | GSD 교차선 Trace + On Curve |
| Stiffener Limit | `CATIStrUseProfileLimitMngt::SetLimitingObject(Start/End, SRS "CROSS.11"/"CROSS.19")` (UC EditStiffener) | 패널 경계 |
| 좌표 → Grid 이름 | **`CATISrsUseCoordinateConverter::ConvertAbsoluteCoordToSrsCoord(point)`** → "CROSS, LONG, DECK 평면명 + 거리" | 부재 이름(`L.14`)에서 간격 추정 |

### 3-2. 바뀌는 점
- **연동은 SFD가 기본으로 제공합니다.** Stiffener가 SRS 평면을 직접 참조하므로, SRS에서 간격이나 평면을 바꾸면 패널과 Stiffener가 Update 때 따라옵니다. 별도의 Formula나 교차선은 필요 없습니다.
- **Grid 이름은 SRS 이름을 따릅니다.** `L.14` → `LONG.14`, 갑판 → `DECK.n`, 길이 방향 끝 → `CROSS.n`. 이름 대응은 `CoordinateConverter`로 확인하는 게 가장 확실합니다. 이 방식에서는 STEP 부재 이름에서 간격을 추정하는 로직이 검증용으로만 남습니다.
- **SRS가 반드시 있어야 합니다.** 대상 3D Part가 SRS(Project Data)를 참조하고 있어야 합니다. 없으면 `CreatePlaneSystems`로 만들 수 있지만, 통상 프로젝트 표준 SRS를 사용합니다(HWO 기준 확인 필요).
- **간격 변경 API는 확인되지 않았습니다(❓).** refman의 GridSet에는 `AddGridFace`만 있고 간격 Setter가 없습니다. 간격 변경은 CATIA SRS 앱에서 하는 작업으로 보입니다.

### 3-3. Bridge v03 함수 구성 (제안)
| 함수 | 내용 | 근거 |
|---|---|---|
| `GetSrsPlane(alias)` | SRS GridSet → GridFace `GetShortName`으로 `LONG.14` 등을 검색 (또는 샘플 helper `GetReferencePlaneFromAlias`) | REF CATISrsUseGridSet/GridFace, UC Generalities |
| `ConvertToSrs(point)` | `ConvertAbsoluteCoordToSrsCoord` → 가장 가까운 평면 + Offset | REF CATISrsUseCoordinateConverter |
| `CreatePanel(supportSrs, limitsSrs[], spec)` | v02 #4와 같고, Support/Limit에 SRS 평면 사용 (3인자 SetSupport) | UC CreatePanel |
| `CreateStiffenerSurfSurf(panel, srsPlane, offset, spec, startLim, endLim)` | `SetType(catStrProfileSurfSurf)` → First=DMS, Second=SRS → Offset → Section/Anchor/Web/Flange → Limit | UC CreateStiffener, EditStiffener |
| `CreateStiffenerOnCurve(...)` | v02 #5 유지 (Grid 없는 모델) | UC CreateStiffenerOnCrv |

---

## 4. 수정 목록 (우선순위)

| 순위 | 항목 | 대상 | 난이도 |
|---|---|---|---|
| 1 | Deprecated 교체: `SetSupport`/`GetSupport`를 3인자 버전으로 | Bridge #3, #4 | 낮음 |
| 2 | Flange 방향, Anchor 매핑 추가 (L/T/HP, WEB_FACE) | Bridge #5, Spec 구조체 | 낮음 |
| 3 | `CATSrsUseItf` 추가, 쓰지 않는 MAPPED 플래그 정리 | Imakefile, IdentityCard | 낮음 |
| 4 | SRS 방식 Grid 연동 (3-3절) | Bridge v03, Planner, 파라미터 CSV(`web_grid` → `LONG.n`) | 중간 |
| 5 | v02 Bridge ↔ v3 Builder 시그니처 정합 | HWOSfdBuilderCAA | 중간 |
| 6 | 샘플 helper(`CAASfdNavigationServices`, `CAASfdModelServices`) 확보 | CAADoc `CAAStructureFuncDesign.edu` | 확보 필요 |

---

## 5. 첫 빌드와 실행 때 확인할 항목 (❓)
1. `CATIGSMUseFactory_var = container` QI가 되는지 (절대좌표 방식에서만 필요)
2. `IsSFDSystem` 진단값
3. 패널 Limit 방향 (`InvertLimit` 필요 여부)
4. Anchor `catStrWebSideLeft/Right`와 Web·Flange Global 방향의 실제 결과 (Stiffener 1건으로 확인)
5. Update 단위 (`DataCommonProtocolServices::Update` 객체 단위로 충분한지, Part 전체 Update가 필요한지)
6. 대상 Part에 SRS가 연결돼 있는지, 평면 이름 규칙(`LONG.14` 등)이 HWO 프로젝트 SRS와 같은지

---

## 6. 근거 문서
- UC (C++): CAASfdGeneralities, CAASfdUcCreatePanel, CAASfdUcCreateStiffener, CAASfdUcCreateStiffenerOnCrv, CAASfdUcEditStiffener, CAASfdUcEditPanel, CAASfdUcNavigateFeature, CAASfdUcSeamPanel, CAASfdUcCreateSketchBasedPanel
- UC (SRS): CAASrsUcSpaceReferenceSystem, CAASrsUcSpaceReferenceSystemCreation, CAASrsUcCoordinateConverter
- UC (Script): CAAScdSfdUcCreatePanelSource (`GetReferencePlane(ObjPart, 1, "DECK.1")` 예시)
- REF CATStrUseItf: CATISfdUseFunctionFactory, CATISfdUsePart, CATISfdUsePanel, CATISfdUsePlatesMngt, CATISfdUseNavigation, CATIStrUsePanelSurf, CATIStrUsePlateExtrusionMngt, CATIStrUsePanelLimitMngt, CATIStrUseStiffenerMngt, CATIStrUseProfileType, CATIStrUseProfileSurfSurf, CATIStrUseProfileCrv, CATIStrUseProfileLimitMngt, CATIStrUseSectionMngt(+Ext), CATIStrUseMaterialMngt, CATIStrUseCategoryMngt, CATIStrUsePlate, CATIStrUseReference, CATIRfgUsePart, enum CATStrOrientation / ProfileCreationMode / ProfileLimitType / PlateOffsetMode / SectionOrientationMode / WebAnchorPointOffsetMode / ProfileExtremity
- REF CATSrsUseItf: CATISrsUsePart, GridSet, GridFace, PartFactory, CATSrsUseInstantiateService, CoordinateConverter, CategoryMngt
- REF CATGSMUseItf: CATIGSMUseFactory, CATIGSMUseProceduralView
