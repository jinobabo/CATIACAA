---
Title: HWO SFD/SDD Import — CAA API Mapping v04 (SDD 추가)
Source File: CAA Encyclopedia R2026x — CAASddDetDesign Use Cases (CreatePanel, CreatePlate, CreateStiffener, CreateStiffenerOnCrv, Generalities), generated/refman/CATStrUseItf (SDD + 공통 인터페이스)
Scan Status: Partial (SDD 생성 경로에 필요한 UC·REF만 확인)
Version: v04 (v03 SFD 매핑은 HWOSfdImport_CAA_MAPPING_v03.md 유지)
Date: 2026-10-30
---

# HWO SFD/SDD Import — v04 SDD 매핑

표기: **[C]** 매뉴얼 원문 확인 · **[D]** 원문에서 유도 · **[E]** 추정(빌드/실행 시 확인) · **[A]** 사용 전제

## 1. 구조 — 무엇이 바뀌었나

| 계층 | v03 (SFD) | v04 추가 (SDD) | 변경 |
|---|---|---|---|
| STEP 파서 / CSV / Grid | step_to_sfd_params.py | 그대로 사용 | 없음 |
| Core (Planner, Validator) | HWOSfdImportCore.m | 그대로 사용 | `ImportOptions`에 SDD 옵션 4개만 추가 |
| Builder | HWOSfdBuilderCAA | **HWOSddBuilderCAA** | 신규 |
| CAA Bridge | HWOSfdApiBridge | **HWOSddApiBridge**, **HWOSddNav** | 신규 (SFD Bridge는 `InitFromPart` 분리만) |
| 명령 | Import SFD | **Import SDD** (같은 툴바) | 신규 버튼, 같은 CSV |
| Batch | — | **HWOSddImportBatch.m** | 신규 (UC와 같은 mkrun 방식) |

Planner가 만드는 호출 순서(기준면 → 판 → Stiffener)는 SFD와 같고, Builder만 교체됩니다.

## 2. SFD와 SDD 차이 (CAA 기준)

| 항목 | SFD | SDD | 근거 |
|---|---|---|---|
| 생성 위치 | 3D Part 안 Feature | **Root 아래 Product 1개씩** | [C] UC-SPNL/SPLT/SSTF |
| Panel 생성 | `CATISfdUseFunctionFactory::CreatePanel` (container) | `CATISddUseProductFactoryExt::CreateProductPanel` (**root occurrence**) → `GetPanel` | [C] REF + UC-SPNL |
| Plate 생성 | Panel → Run | `CATISddUseProductFactory::CreateProductPlate` → `GetPlate` | [C] REF |
| Support | `SetSupport(plane, NULL, NULL)` | `SetSupport(plane, SRS product, panel product)` — 다른 Part의 면이면 context 필수 | [C] REF PanelSurf |
| Limit | `SetLimitingObject(obj, NULL, NULL, "", -1)` | `SetLimitingObject(obj, obj product, panel product, "", -1)` + `SetOrientation` | [C] REF PanelLimitMngt |
| Limit 상세 수준 | — | `CATISddUsePanelLimitDetailMngt::SetLimitDetailLevel(catSddPanelLimitCoarseLevel)` | [C] UC-SPNL, REF enum |
| Plate 분할 | `CATISfdUsePlatesMngt` (panel) | `CATISddUsePlatesMngt` (**product**) `SetCuttingElements` → `Run` | [C] REF + UC-SPNL |
| Material | Panel feature | **Product** (`CATIStrUseMaterialMngt_var = product`) | [C] UC-SPNL/SSTF |
| Stiffener 생성 | `AddStiffener` on panel | `AddStiffener` on **root occurrence** → `CATISddUseProductStiffener::GetStiffener` | [C] UC-SSTF/SCRV |
| SurfSurf First | panel DMS | **panel/plate function + product + stiffener product** | [C] UC-SSTF 1.4/2.4 |
| SurfSurf Second | SRS plane | SRS plane + **SRS product** + stiffener product | [C] UC-SSTF 1.5/2.5 |
| On Curve | `SetReference(DMS)`, `SetCurve(line)` | `SetReference(plate, product, stf product)`, `SetCurve(line, line product, stf product)` | [C] UC-SCRV, REF |
| Stiffener 길이 | Panel 경계에 자동 | **`ExplicitLimits()` 필요** ("needed in SDD") | [C] UC-SSTF 1.10, REF |
| 명시 Limit | `SetLimitingObject(catStrProfileStart, plane)` | `SetLimitingObject(plane, ctx, stf product, "", 1/2)` | [C] REF / [E] 1=start 2=end |
| Update | `DataCommonProtocolServices::Update` | `CAASddModelServices::UpdateAll(root)` | [C] UC-SGEN (샘플) |

## 3. 기능별 매핑 (HWOSddApiBridge)

| 함수 | CAA 호출 순서 | 근거 |
|---|---|---|
| `Init` | root(편집기 또는 batch 인자) → `CATISddUseProductFactoryExt` 확인 → SRS product(제목 옵션, 기본 root) → `GetMechanicalPart` → `LoadSrsPlanes` (v03 재사용) | [C]/[E] root 취득 |
| `CreatePlateProduct` | CreateProductPanel/Plate → SetCategory("Panel") → SetAutomaticName(FALSE)+SetName → SetSupport(3인자) → GetSupportOffset=0 → SetMaterial(product) → Thickness/Offset/Throw/OffsetMode → Limit×n(+context, SetOrientation) → LimitDetailLevel=Coarse | [C] UC-SPNL/SPLT |
| `GeneratePlates` | `CATISddUsePlatesMngt`(product) SetCuttingElements → Run (CATTry) | [C] |
| `CreateStiffenerSurfSurf` | root AddStiffener → GetStiffener → SetType(SurfSurf) → SetFirstSurface(3인자) → SetSecondSurface(3인자) → Get First/Second Offset(초기화) → Section/Anchor/Web·Flange Orientation/AngleMode → Material(product) → ExplicitLimits → (명시 Limit) | [C] UC-SSTF |
| `CreateStiffenerOnCurve` | root AddStiffener → SetType(Crv) → SetReference(3인자) → SetCurve(3인자) → Section → Material → ExplicitLimits(임시 Support면 생략) | [C] UC-SCRV |
| `CreateRefPlane / CreateRefLine` | `HWO_SDD_Ref` 3D shape product의 Part에 GSD 생성 (v03 함수 재사용) | [A] product 사전 생성 |
| `FindPlateProductOnPlane` | root `ListChildren` → ProductPanel/Plate → GetSupport(3인자) → bbox | [D] |
| `EndTransaction(rollback)` | 생성한 product 역순 Delete | [E] |

## 4. 옵션 (ImportOptions, v04)

| 옵션 | 기본값 | 의미 |
|---|---|---|
| `targetModel` | `SFD` | `SDD`이면 HWOSddBuilderCAA 사용 (Import SDD 버튼이 설정) |
| `sddPlateObject` | `PANEL` | `PANEL`: Product Panel + Run / `PLATE`: Product Plate |
| `sddSrsProductTitle` | (빈 값) | SRS가 들어 있는 product 제목. 빈 값이면 root product의 Part (UC 예: "Reference Planes System Long Normal") |
| `sddRefProductTitle` | `HWO_SDD_Ref` | 절대 기준면·Trace line을 넣을 3D shape product |

## 5. 사용 전제 [A]

1. SDD assembly(root product)를 연 상태에서 **Import SDD** 실행 (또는 batch).
2. SRS(Space Reference System)가 assembly 안에 있어야 함. 별도 product면 `sddSrsProductTitle` 지정.
3. 절대 기준면이 필요할 수 있으므로 root 아래에 3D shape product **`HWO_SDD_Ref`**를 미리 만들어 둠. (SRS 평면만 쓰는 모델이면 없어도 됨)
4. 단면 이름(`catalog_name`/`section`)이 SDD 단면 카탈로그에 있어야 함 (SetSectionName = DB 조회).
5. CAADoc 샘플 서비스(CAASddNavigationServices / CAASddModelServices / CAASddGeneralServices)를 빌드에 포함하거나, 소스를 이 Framework로 복사.

## 6. 미확인 [E] — 첫 실행에서 확인할 것

| # | 항목 | 확인 방법 |
|---|---|---|
| S1 | 대화형에서 root occurrence 취득 (UI-active path 최상위 occurrence) | Import SDD 실행 → 메시지 "no SDD root" 여부 |
| S2 | CAADoc 샘플 서비스 모듈 이름 (`HWO_CAASDD_SAMPLES_MODULE`) | RADE에서 CAAStructureDetDesign.edu 모듈 목록 확인 |
| S3 | `CATListPtrCATIPLMNavOccurrence` / `CATOmbLifeCycleRootsBag` 헤더 이름 | 빌드 |
| S4 | `SetCuttingElements`에 다른 product의 평면을 context 없이 넘겨도 되는지 | Seam 기능 구현 시 (현재 CSV에는 Seam 없음) |
| S5 | Profile `SetLimitingObject` 5인자의 iExtr 값 (1=start, 2=end) | ABSOLUTE 끝단 부재로 확인 |
| S6 | 생성 product 삭제(rollback) 방식 | 오류 유도 후 확인 |
| S7 | Stiffener ExplicitLimits가 Limit 없는 임시 Support에서 동작하는지 → v04는 생략 | CARLING 실행 |
| S8 | Limit 방향(InvertLimit 필요 여부) — UC는 2·4번째 Limit을 Invert | SDD_Test_A 실행 결과 확인 |
| — | v03 미확인 항목(SRS 이름 규칙, SurfSurf offset 부호, Anchor Left/Right 등) | 그대로 유효 |

## 7. 검증 결과 (로컬)

- Stub 컴파일 (refman 시그니처 기반 stub): **STUB CHECK OK (SFD + SDD)**
- Dry-run (`dryrun <csv> <grid> <report> SDD`)
  - SDD_Test_A → Product Panel 1 (Support: 절대 Z=8500, Limit LONG.±18 + X=15600/34200) + Product Stiffener 4 (SurfSurf LONG.17/14/9/4, ExplicitLimits)
  - CARLING_LGSP-3 → 임시 Support Panel 1 + Product Stiffener 3 (On Curve, Trace 길이 유지)
  - SFD dry-run 결과는 v03과 동일
- 실제 CATIA/RADE 빌드·실행은 미확인

## 8. 파일

- 신규: `LocalInterfaces/HWOSddApiBridge.h`, `HWOSddNav.h`, `HWOSddBuilderCAA.h`, `HWOSfdSpecMap.h`; `src/HWOSddApiBridge.cpp`, `HWOSddNav.cpp`, `HWOSddBuilderCAA.cpp`; `HWOSddImportBatch.m/`; `test/ConsoleSddBuilder.h`
- 변경: `HWOSfdTypes.h`(옵션), `HWOSfdApiBridge.*`(InitFromPart), `HWOSfdBuilderCAA.cpp`(공통 매핑 분리), `HWOSfdImportCmd.*`(Import SDD 명령), `HWOSfdImportAddin.cpp`(버튼), `Imakefile.mk`, `IdentityCard.xml`, `HWOSfdImportHeader.CATNls`, `test/dryrun_main.cpp`, `test/caa_refman_stubs/*`
