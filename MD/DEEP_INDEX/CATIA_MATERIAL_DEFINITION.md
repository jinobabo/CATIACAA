```text
Source File: Source/CATIA/Program/Korean/MatUserMap/ (structure.xml, mat-c-CoreCoveringMat, mat-t-Material-WithDomain,
             mat-c-MatDomains, mat-t-Edit-DomainAdd, mat-c-MatDomainProp, mat-t-MatPropEdit, mat-c-AccessToContent,
             mat-t-Save, fbdi-r-infra-mat, dbdi-r-infra-mat, eklMAT-r-MaterialPackageFunctions)
             + Source/CATIA/Program/Korean/DSDoc_ContentAndSimulationApps_SIM_TOC.xml (Material Definition 위치 확인)
Source Type: 3DEXPERIENCE R2026x Korean User Assistance (HTML, 본문은 영문)
Scan Status: DEEP_INDEXED (Material 생성/Domain/저장/권한/Import/EKL 페이지만)
Scan Date: 2026-12-04
Topics: Core Material, Covering Material, Material Domain, Material Definition 앱(CATMAT_AP), SS400
Keywords: Create Material, Add Domain, Simulation domain, Drafting domain, Appearance, Leader role, Save with Options,
          FBDI CATMaterial, SetMaterialCore, CATMatReference, Material Table
Related: DEEP_INDEX/HWO_HULL_STRU_CATALOG_REQ_1.1.md (4장 미확인 항목 "Core Material 생성·물성 입력 앱 절차" 해소)
Cloud copy: 분석 후 삭제 (21장)
```

# CATIA Material Definition (Core Material 생성) — 재스캔 방지 캐시

## 1. 앱 위치 (Confirmed)
- 앱: **Material Definition** (my_appid `CATMAT_AP`), 매뉴얼 폴더 `MatUserMap`. TOC상 SIMULIA "물질(Materials)" 그룹 소속
  (같은 그룹: Material Calibration `MatCalibUserMap`, Materials for Simulation `SimMatUserMap`, Material Virtual Exploration `CATMvlUserMap`).
- CATIA Key Index(`INDEX/CATIA_MANUAL_KEY_INDEX.md`)에는 CATIA 브랜드만 들어 있어 이 앱이 빠져 있었음.

## 2. Core / Covering (Confirmed, mat-c-CoreCoveringMat)
- Core = 객체를 구성하는 재질. 객체당 1개만. 사용처:
  - Simulation: Linear Elastic의 Young's modulus, Poisson's ratio
  - Assembly Design: 재질 속성의 **density → 질량 계산**
  - Rendering: Covering이 없을 때 Appearance domain으로 표시
  - Drafting: Drafting domain → 단면 hatching
  - Composite: Composite domain
- Covering = 외면 코팅(렌더링 전용). 객체당 최대 3개. 렌더링에서는 Core보다 우선.

## 3. Domain (Confirmed, mat-c-MatDomains / mat-t-Edit-DomainAdd)
| Domain | 내용 | 대상 |
|---|---|---|
| Appearance | 시각화 속성 | Core·Covering |
| Drafting | hatching 패턴 | Core만 |
| Composite | 적층 복합재 | Core만 |
| Simulation | 물리 속성(해석) | Core만 |
- Domain마다 라이선스가 필요하고, 라이선스가 없으면 목록에 나오지 않음. 같은 종류의 Domain은 재질당 1개만.
- Simulation 속성 상세는 SIMULIA 앱 가이드의 "Defining a Simulation Domain"(SimMatUserMap, 미스캔).
- Drafting 속성은 Drafting > Feature Properties > Pattern Properties(미스캔).

## 4. 생성 절차 (Confirmed, mat-t-Material-WithDomain)
- 방법 A: Top bar **Add > Content** → Materials 카테고리에서 material type 선택.
- 방법 B: Action bar **Material Tools > Create Material** → Core/Covering 영역에 Title, Number of duplicates 입력 → Domains 선택 → Edit Material 대화상자.
- Domain 추가: 트리에서 재질 우클릭 > **Add Domain** (또는 Material Tools > Add Domain).
- Reference 속성: 우클릭 > Definition, 또는 Material Browser > Properties → **Reference 탭**(관리자가 속성 커스터마이즈 가능).
  **Applied Material 탭**은 두께를 지정함(Covering 무게 = 밀도 × 면적 × 두께, EKL/Business Logic로도 지정).
- 저장: **Share > Save > Save with Options**. Control content privileges 설정이 필요할 수 있음.

## 5. 권한 (Confirmed, mat-c-AccessToContent)
- 데이터 카테고리는 **Resource**.
- Material/Domain 생성·편집·**저장은 Leader**만 가능. Author는 만들고 적용할 수는 있지만 저장하지 못함.

## 6. 일괄 생성/자동화 관련 (Confirmed / Derived)
- FBDI: V5 CATMaterial 라이브러리 → Catalog, 재질군 → Chapter로 **완전 import**(Use Mapping Tables 필요).
  Analysis → Simulation, Drawing → Drafting, Rendering → Rendering domain으로 import됨. (fbdi-r-infra-mat)
- 3DXML 기본 재질 세트 import와 Export 페이지가 있음(mat-t-ImportExport-3dXml*, 미스캔).
- EKL MaterialPackage: **Get/SetMaterialCore, Get/SetMaterialCovering, RemoveMaterial** = 적용·조회만 가능하고,
  **재질 생성 함수는 없음**. (eklMAT-r-MaterialPackageFunctions)
- Derived: 재질을 대량 생성하려면 V5 CATMaterial + FBDI, 3DXML import, 또는 CAA 중 하나 → 검증 필요.

## 7. SS400 적용 메모 (Derived/Estimate)
- 재질 이름(Title)은 Structure Material Table의 Material 열, AVEVA SPRE 접미어(`.SS400`)와 같은 문자열을 써야 함.
- 물성 값: JIS G 3101 기준 항복 245/235/215/205 N/mm²(두께 구간별), 인장 400~510 N/mm² (Confirmed, 웹).
  E ≈ 206 GPa, ν = 0.3, ρ = 7850 kg/m³, α ≈ 1.2e-5 /K (Estimate: 일반 탄소강 값, JIS에 규정 없음).

## 8. API 일괄 생성 (2026-12-04 추가 Deep Index — Source/win_b64.doc)
Source: English/CAAMatDoc/{CAACreateMaterialReference, CAAMaterialArchitecture, CAASMAMpaMaterials}.htm,
        English/CAAScdMat/{CAAScdMatCreateMatSource, CAAScdFeaSimulationMaterialDomainSource}.htm,
        English/CAAMaterialsWS/CAAMaterialsWSOverview.htm, generated/refman/{CATMatInterfaces, SMAMaterialItf}.htm, L1Class.txt

### 8.1 CAA C++ (Confirmed)
- Use Case: `CAAMatCreateMaterial` (CAACATMatInterfaces.edu, batch `mkrun -c "CAAMatCreateMaterial Repository Server LoginTicket Environment ExternalId"`),
  `CAASMAMpaMaterials` (CAASMAMpaInterfaces.edu, Simulation domain + option + behavior + 적용).
- 생성:
  - `CATMaterialTools::GetMaterialCoreType(type)` → `CATMaterialTools::GetMaterialFactory(CATIMaterialReferenceFactory*&)`
    → `CreateMaterialReference(CATIType_var&, CATIMaterialReference*&, CATLISTV(CATICkeParm_var)* attrs, CATIAdpEnvironment*)`
  - attrs 예: `CATCkeGlobalFunctions::GetVolatileFactory()->CreateString("PLM_ExternalID", name)`
  - 생성 후 속성: `CATIMaterialReference::SetAttributes(names, values)`
- Domain: `CATMaterialTools::GetDomain{Simulation|Rendering|Drafting|Composites|LinearElastic}Type`
  → `CATIMaterialReference::AddMaterialDomain(type, CATIMaterialDomain*&, attrs*, env*)`
- Simulation 값:
  - `pDom->AddApplicativeSpec("SMAMaterialDomain")` → `GetApplicativeSpec(..., CATIMaterialDomainContent*&)` → QI `SMAIMatMaterialDomain`
  - `CreateMaterialOption("SMAMatDensity" | "SMAMatElasticity" ...)` → `SMAIMatDensity` / `SMAIMatElastic` ...
    → `GetMaterialTableColumn(col, CATISimTableColumn_var&)` → `SetCellData(row, double)`
  - `CreateBehavior` → `AddMaterialOption` → `SetDefaultBehavior` / `SyncAllBehaviors`
  - 그 밖의 option 인터페이스: SMAIMatExpansion, SMAIMatPlastic(Isotropic table), SMAIMatUltimateStrength 등.
    허용 문자열 목록은 SMAIMatMaterialDomain 헤더에 있음(미확인).
- 적용: `CATMatAppliedAccess::SetMaterialCore(CATOmbObjectInContext*, CATIMaterialGeneric*, int& err, int noReplace, CATIMatNewMaterialInstance**)`
- 프레임워크: CATMatInterfaces, SMAMaterialItf, CATSimRepInterfaces(CATISimTableColumn).
- 미확인(Estimate):
  - Imakefile 모듈명
  - batch 저장 API(Use Case는 PLM 세션 open/close만 보여줌. 기존 SFD Import 방식의 저장 API를 재사용할 수 있을 것으로 추정)
  - Drafting domain hatch 속성 API
  - Title(V_Name) 속성 이름

### 8.2 Automation 스크립트 (VB CATScript / Python) (Confirmed) — 컴파일 없이 일괄 생성 가능
- `CATIA.GetSessionService("MATPLMService").PLMCreate "dsc_matref_ref_Core", matRef, editor`
- `matRef.GetDomains list` → `list.Add "dsc_matref_rep_SmaOptions" | "dsc_matref_rep_Rendering" | "dsc_matref_rep_Drafting" | "dsc_matref_rep_Composite"`
- `simDom = domain.MaterialDomainContent`
  - `simDom.Options.Add("SimDensity" | "SimElasticity")`
  - `.GetMaterialTableColumn(SimDensityDensity | SimElasticYoungsModulus | SimElasticPoissonsRatio).SetCellData 1, value`
  - `simDom.Behaviors.Add` → `BehaviorOptions.Add opt, idx` → `DefaultBehavior` / `SyncAllBehaviors`
- 속성: `GetAttributeValue` / `SetAttributeValue` (예: V_description)
- 적용: `MATPLMService.SetMaterialCore link, matRef, applied`
- Python 버전: CAAScdMatCreateMatWithPython*, CAAScdFeaSimulationMaterialDomainWithPython* (미스캔)

### 8.3 제외
- CAAMaterialsWS(REST) = BIOVIA Material/Substance/Lot 객체용. CATIA Core Material 생성용이 아님.
- EKL MaterialPackage = 적용·조회만 가능(6장).

## 9. 매크로 실행 방법 (2026-12-04 추가 — Source/CATIA/Program/Korean/ComUserMap, Confirmed)
- Source: cominfra-t-Macros-Run, cominfra-c-Macros-Concepts, cominfra-r-Macros-KeyboardShortcuts
  (3DEXPERIENCE Desktop Apps 가이드. CATIA Key Index에는 없음)
- 실행: Action bar **Tools > Macros...** (단축키 **Alt+F8**)
  → Macro libraries... → Library type 선택 → Add existing library(폴더)
  → Available macros에서 선택 → **Run**
- 언어/저장 위치:
  | 형식 | 확장자 | 저장 위치 |
  |---|---|---|
  | CATScript | .CATScript | Directory 또는 Document |
  | VBScript | .catvbs | Directory 또는 Document |
  | VBA | .catvba | VBA project |
  | VSTA | C# | — |
- DS 권장: CATScript보다 VBScript를 우선 사용. VBA는 CATMain이 있어야 편집기 밖에서 실행됨. VBA 편집기에서 직접 Run하는 것은 비권장.
- Alt+F11 = VBA 편집기, Alt+F12 = VSTA IDE.
- 트러블슈팅 (2026-12-04 실기 오류, Confirmed — cominfra-t-Macros-CopyFromV5Libraries):
  - 증상: ScriptingERR_1002 "Expected statement, Line 1: +++ WARNING, this macro has been designed to be used in CATIA V5."
  - 원인: 폴더를 **Create new library from files...**(파일 기반 → PLM 매크로 라이브러리 복사)로 등록하면 DS가 각 매크로 맨 앞에 경고 문구 2줄을 자동으로 넣음.
    이 문구는 주석이 아니어서 컴파일 오류가 남. 스크립트 내용의 문제는 아님.
  - 조치: Macros 창 > Edit에서 맨 앞 `+++ WARNING ...` 2줄 삭제 → 저장 → Run.
  - v01 runtime 오류 "Invalid procedure call" (WriteLine): ANSI 로그 + Now()의 '오전/오후' → 로그를 Unicode로 열고 시각은 ISO 형식으로 직접 포맷 (v02).
  - 09:16 실행 결과: CSV 31행(30 + SS400) 파싱 OK. 그러나 모든 행이 `MATPLMService::PLMCreate - Licencing error.`로 실패.
    → 스크립트 문법·CSV 문제는 아님. 현재 세션의 App/Role에 Core Material 생성 라이선스가 없음(원인 상세는 미확인).
    → 진단: 같은 세션에서 수동 Create Material이 되는지 확인 / Material Definition 앱을 활성화한 상태에서 매크로 재실행 / 안 되면 관리자에게 Role(CATMAT_AP 포함) 확인 요청.
