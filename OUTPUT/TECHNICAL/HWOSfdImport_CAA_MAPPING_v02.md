# HWO SFD Import — CAA API Mapping v02 (R2026x)

작성일: 2026-10-30 · 대상: `HWOSfdImportCAA.m/HWOSfdApiBridge.cpp` [VERIFY] 11개 항목
근거: 로컬 CAA Encyclopedia `Source/win_b64.doc` (필요한 부분만 Deep Index → `MD/DEEP_INDEX/CAA_SFD_GSD_R2026x.md`)

표기: **[C] Confirmed** = 매뉴얼에 시그니처와 사용 예가 모두 있음 · **[D] Derived** = 시그니처는 확인됐고, 사용법은 여러 페이지를 조합해 도출 · **[E] Estimate** = 매뉴얼에 명시 없음, 첫 빌드나 실행 때 확인 필요

---

## 1. 체크리스트 매핑 결과

| # | Bridge 함수 | 매핑된 CAA API | 근거 문서 | 수준 |
|---|---|---|---|---|
| 1 | GetActiveSfdRoot | `CATFrmEditor::GetCurrentEditor()` → `GetUIActiveObject()` → `CATPathElement::InitToLeafElement/NextFatherElement` → `CATIMmiUsePrtPart` 확인 → `CATIMmiMechanicalFeature::GetPrtContainer` → `CATISfdUsePart_var = part` → `IsSFDSystem(CATSfdDiscipline&, CATUnicodeString&)` | CAAMmrUcGetUIActiveObjectCmd, CAASfdUcCreateStiffener, REF CATISfdUsePart | C (IsSFDSystem 진단값 해석은 E) |
| 2 | CreateRefPlane | `CATIGSMUseFactory::CreatePlane(CATICkeParm_var A,B,C,D)` → `CATIGSMUsePlaneEquation_var` (D는 Length, **MKS=m**) | REF CATIGSMUseFactory, CATICkeParmFactory | C |
| 2 | CreateRefLine | `CreatePoint(CATICkeParm_var x,y,z)` → `CATIGSMUsePointCoord_var`, `CreateLine(pt,pt,NULL_var)` → `CATIGSMUseLinePtPt_var` | REF CATIGSMUseFactory | C |
| 2 | 삽입 | `CATIGSMUseProceduralView::InsertInProceduralView(father, bSetAsCurrent, before)` (Factory는 집계(aggregate)를 하지 않으므로 직접 삽입해야 함) | REF CATIGSMUseFactory/ProceduralView | C |
| 2 | Factory 획득 | `CATIGSMUseFactory_var = specContainer` | 표준 패턴 | **E** |
| 2 | Ref 형상 세트 | `CATIMmiUseSetFactory::CreateGeometricalSet(name, part, oSet, -1)` (spec container가 구현) | REF CATIMmiUseSetFactory | C |
| 3 | FindPanelOnPlane | `CATISfdUsePart::GetPanels` → `CATIStrUsePanelSurf::GetSupport` → `CATIMmiUseGeometricalElement::GetGeomCharacteristicPoints` (BBox의 고정축 값 비교) | REF CATISfdUsePart, CATIStrUsePanelSurf, CATIMmiUseGeometricalElement | D (BBox 단위 mm 여부는 E) |
| 4 | CreatePanel | `CATISfdUseFunctionFactory::CreatePanel(dest, oPanel, FALSE)` → Category `SldPanel` → `CATIStrUsePanelSurf::SetSupport` → `CATIStrUsePlateExtrusionMngt` (Thickness, Offset, OffsetMode, Throw) → `CATIStrUsePanelLimitMngt::SetLimitingObject` + **`SetOrientation(StrUnknownOrientation,-1)` 필수** → `CATIStrUseMaterialMngt::SetMaterial` | CAASfdUcCreatePanel | C |
| 5 | CreateStiffener | `CATIStrUseStiffenerMngt::AddStiffener` (Panel) → `CATIStrUseProfileType::SetType(catStrProfileCrv)` → `CATIStrUseProfileCrv::SetReference(Panel DMS)` + `SetCurve(trace)` → `CATIStrUseSectionMngt` (SetSectionName, SetAnchorPoint, SetWebOrientation, SetAngleMode `catStrNormalToPlate`) → Material | CAASfdUcCreateStiffenerOnCrv, REF CATIStrUseProfileCrv/SectionMngt | C |
| 6 | CreatePlateOnPlane | `CATISfdUsePlatesMngt::SetCuttingElements(list)` → `Run()` (CATTry 권장) → `GetPlates` | CAASfdUcCreatePanel | C |
| 7 | SetTraceAttributes | `CATICkeParmFactory::CreateString` + `CATIParmPublisher::AppendElement` (불가하면 Part에 `<객체명>\HWO_xxx`로 집계) | REF CATICkeParmFactory, CATIParmPublisher | **E** (SFD 객체가 CATIParmPublisher를 구현하는지 확인 필요) |
| 8 | Begin/EndTransaction | 공개 API 없음 → Commit: interactive command Undo에 위임 / Rollback: `DataCommonProtocolServices::CanDelete/Delete`로 역순 삭제 | REF DataCommonProtocolServices | D / E |
| 8 | Update | `DataCommonProtocolServices::Update(CATIUseEntity*)` | REF DataCommonProtocolServices | C (Stiffener 단위 Update로 충분한지는 E) |
| 9 | Imakefile / IdentityCard | 모듈: `CATStrUseItf, CATGSMUseItf, CATMecModUseItf, CATMecModLiveUseItf, KnowledgeItf, DataCommonProtocolUse, ObjectModelerSystem, CATPLMComponentInterfaces, CATAfrFoundation, CATAfrItf, CATVisItf, CATDialogEngine, CATMathematics` | 각 REF 페이지 하단의 "include the module" 문구 | C (JS0GROUP 등 System 계열은 E) |
| 10 | Add-in | `CATIAfrGeneralWksAddin` (CreateCommands/CreateToolbars, 모듈 `CATAfrItf`, "freely reimplement" 허용). SFD 전용 Add-in 인터페이스는 이 문서 세트에 공개되어 있지 않음 | REF AfrInterfaces | C |
| 11 | Section 카탈로그 | `SetSectionName("…")`이 DB를 조회해 Section 문서를 찾음 → 이름이 HWO Profile 카탈로그와 **정확히 일치**해야 함 | REF CATIStrUseSectionMngt | C (실제 카탈로그 명칭 `FB100x10`은 **고객 확인 필요**) |

## 2. CARLING_LGSP-3 적용 시퀀스 (Builder 호출 순서)

```
BeginTransaction
GetActiveSfdRoot
FindPanelOnPlane(axis=Z, 14550, tol=0.5)
  └ S_FALSE → (createMissingSupport) CreateRefPlane(0,0,1,14550,"HWO_SUPPORT_Z=14550.0")
               CreateRefPlane × 4 (Limit: X=26120±200 / Y=7360-50, 10108+50)   ← A3 임시 Panel 범위
               CreatePanel(plane, limits, {t10, SldPanel})
               CreatePlateOnPlane(panel, {})
for m in 001..003:
  CreateRefLine(P1, P2, "<member>_Trace")         // (26120,7360,14550)→(26120,8268,14550) …
  CreateStiffener(panel, trace, {FB100x10, catStrWebCenter, StrGlobalOrientation_Zm, material})
  SetTraceAttributes(stf, [HWO_SourceName, HWO_SourceFile], [CARLING_LGSP-3_00m, CARLING_LGSP-3.stp])
  Update(stf)
EndTransaction(commit = all OK)
```

Web 방향 −Z는 `StrGlobalOrientation_Zm`(enum CATStrOrientation [C])으로 지정합니다. Anchor는 A2(판두께 중심 Trace)에 맞춰 `catStrWebCenter`로 두었고, 이 이름은 매뉴얼의 legal value 목록에 있습니다. 다만 FB Section sketch에 정의된 anchor 위치는 별도로 확인해야 합니다 [E].

## 3. 첫 빌드와 실행 때 확인할 항목 (E 목록)

1. `CATIGSMUseFactory_var = container` QI가 성공하는지 (실패하면 GSD 공장 획득 경로를 다시 찾아야 함).
2. `IsSFDSystem` 반환 진단값: SFD 3D Part에서 `SfdDisciplineAlreadyStructure`가 나오는지.
3. SFD Stiffener와 Panel이 `CATIParmPublisher`를 구현하고 `AllowUserAppend()`가 TRUE인지. FALSE면 Part 집계 fallback이 동작하는지.
4. `GetGeomCharacteristicPoints`의 좌표 단위(mm 또는 m). m이면 `GetBoundingBoxMm`에서 ×1000 해야 함.
5. 임시 Panel limit의 방향: `SetOrientation(StrUnknownOrientation)` 뒤에도 방향이 반대로 잡히면 `InvertLimit(-1)` 필요 (매뉴얼 경고 사항).
6. 헤더 이름: `CATListOfCATIMmiMechanicalFeature.h`, `CATCreateWorkshop.h`, `TIE_CATIAfrGeneralWksAddin.h`.
7. Rollback 시 Panel을 삭제하면 하위 Stiffener가 이미 함께 지워진 상태 → `Delete` 실패를 허용하도록 처리함.

## 4. 검증 기준 (README §6, 변경 없음)
- Stiffener 3개, Section FB100x10, 길이 908 mm ±0.5 · BBox X 26115–26125, Z 14450–14550 · 중량 ≈ 21.38 kg
- `GetBoundingBoxMm()` helper로 BBox를 리포트 CSV에 기록할 수 있음.

## 5. 산출물
| 파일 | 내용 |
|---|---|
| `HWOSfdImportCAA.m/LocalInterfaces/HWOSfdApiBridge.h` | Bridge 인터페이스 (Context, Spec 구조체) |
| `HWOSfdImportCAA.m/src/HWOSfdApiBridge.cpp` | 11개 항목 매핑 구현, 호출마다 [C]/[D]/[E] 주석 |
| `HWOSfdImportCAA.m/LocalInterfaces/HWOSfdImportAddin.h`, `src/HWOSfdImportAddin.cpp` | General Workshop Add-in |
| `HWOSfdImportCAA.m/Imakefile.mk` | LINK_WITH 모듈, MAPPED 플래그 |
| `IdentityCard/IdentityCard_prereq_v02.xml` | prereq 추가분 |
| `CNext/code/dictionary/HWOSfdImport.edu.dico` | Add-in 등록 |

> 주의: v01의 `HWOSfdApiBridge.h`와 Builder 소스는 이번 세션에서 찾지 못했습니다. 함수 이름은 README §5를 따랐습니다. Builder 쪽 인자 구성이 다르면 함수 시그니처만 맞추면 되고, 내부 CAA 호출은 바꿀 필요가 없습니다.
>
> 문법 검증: 매뉴얼 시그니처로 만든 stub 헤더에 대해 `g++ -fsyntax-only` 통과. 실제 CAA 헤더로 빌드한 것은 아님.
