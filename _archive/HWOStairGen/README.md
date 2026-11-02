# HWO 파라메트릭 철계단 v02 — SDD(Structure Detail Design) 기준 CAA

작성 2026-11-02 · v01(SFD) 위에 **SDD 경로를 추가**했습니다. SFD 명령은 그대로 남아 있습니다.
- 기준 모델: AVEVA `152UM-FTIL301-P-11A` (v01과 같음, 원본 대조는 `README_v01_SFD.md` 2·5절)
- 대상: 3DEXPERIENCE R2026x **SDD Member Product / Plate Product** (SDD assembly 아래 Product 1개씩)
- 방식: CAA 명령 + 재생성 (같은 Tag의 이전 계단 Product를 지우고 다시 만듦)
- 표기: **[C]** 로컬 CAA 문서 확인 · **[D]** 문서에서 도출 · **[E]** 첫 실행에서 확인 필요

## 1. 결과 요약
| 항목 | 내용 |
|---|---|
| 새 명령 | 툴바 *HWO Steel Outfitting* › **Steel Stair SDD** (`HWOStairSddCmd`). 대화상자·파라미터는 v01과 같음 |
| 생성 (기본값) | **SDD Member Product 30개 + SDD Plate Product 61개 = Product 91개** |
| 기준 형상 | 점 52개 · 평면 109개 → 3D shape Product `HWO_SDD_Ref`의 세트 `HWO_STAIR_<tag>` (없으면 root의 3D Part) |
| 형상 계산 | v01 Planner 그대로 → 원본 대조 결과(0.002 mm 이내) 유지. SFD/SDD 객체 수·좌표 동일 (`test/results/sdd_default_plan.csv`) |
| CAA 호출 검사 | refman 시그니처 stub 컴파일 통과: SFD + SDD (`test/results/stub_check_log.txt`). **RADE 빌드·CATIA 실행 전** |

## 2. SFD → SDD 차이
| 항목 | v01 SFD | v02 SDD | 근거 |
|---|---|---|---|
| 작업 대상 | UI-active SFD 3D Part | **SDD root assembly** (편집기 UI-active 경로의 최상위 occurrence) | [E] (HWOSfdImport v04와 같은 방식) |
| 부재 | `CATISfdUseFunctionFactory::CreateMember` (Part 안 Feature) | `CATISddUseProductFactory::CreateProductMember` → `CATISddUseProductMember::GetMember` | [C] REF + UC-SMBR |
| 판 | `CreatePanel` → `CATISfdUsePlatesMngt::Run` | `CATISddUseProductFactory::CreateProductPlate` → `GetPlate` (Run 불필요) | [C] REF + UC-SPLT |
| 기준 점·평면 | 같은 Part의 `<tag>_REF` 세트 | **다른 Product**(`HWO_SDD_Ref`)의 3D Part → 입력마다 context(Product) 전달 | [C] REF 3인자 시그니처 |
| Support / Limit | `SetSupport(plane, NULL, NULL)` | `SetSupport(plane, refProduct, plateProduct)`, `SetLimitingObject(plane, refProduct, plateProduct, "", -1)` | [C] REF (v04 SDD Import와 같음) |
| 부재 끝점 | `SetStartPoint(pt)` | `SetStartPoint(pt, refProduct, memberProduct)`, 실패 시 1인자 (UC-SMBR 방식) | [C] 두 시그니처 모두 REF |
| 재질 | Feature | **Product** (`CATIStrUseMaterialMngt_var = product`) | [C] UC-SMBR / UC-SPLT |
| 두께 | `ValuateReal("2.3mm")` | `Valuate(0.0023)` (MKS, UC: `Valuate(0.01)` = 10 mm) | [C] UC-SPLT |
| 판 Category | `SldPanel` | **`Panel`** (UC-SPLT 값) | [C] |
| Update | `DataCommonProtocolServices::Update(part)` | 기준 Part Update 후 `CAASddModelServices::UpdateAll(root)` | [C] UC-SGEN (샘플 서비스) |
| 재생성 삭제 | Part의 Members/Panels 이름 | root 자식 중 Member/Plate Product, 이름이 `<tag>_`로 시작 → `Delete`; 기준 세트는 `CATIPartRequest::GetSurfBodies`로 찾아 삭제 | [C] 호출 / [E] occurrence 삭제·이름 |
| 편집 모드 | CSO 경로의 `HWO_STAIR_<tag>` 세트 | CSO 경로의 Product 이름 → `_` 앞부분 중 사양 파일(`HWO_STAIR_<tag>.txt`)이 있는 가장 긴 것 | [D] |

문서 위치 (`Source\win_b64.doc`): UC-SMBR `English/CAASddDetDesign/CAASddUcCreateMember.htm`, UC-SPLT `CAASddUcCreatePlate.htm`, UC-SGEN `CAASddGeneralities.htm`, REF `generated/refman/CATStrUseItf/interface_CATISddUseProductFactory_39004.htm`, `interface_CATISddUseProductMember_36032.htm`.

## 3. CATIA 객체 구조 (SDD)
```
<SDD root product>  (UI-active assembly)
  152UM-FTIL301_STR_L/R, _TOP_L/R, _FOOT_L/R, _RAIL_L1..R4, _RAILM_L/R, _POST_L01..R06, _SUP_1/2   SDD Member Product × 30  (Category Beam, Pt-Pt)
  152UM-FTIL301_TRD_01..18, _LIPF_.., _LIPB_.., _LANDING, _CLIPT/CLIPB_L/R, _BRKT_1/2   SDD Plate Product × 61  (Category Panel)
  HWO_SDD_Ref  (3D shape product, 사용자가 미리 만듦 · 이름은 %HWO_STAIR_REF_PRODUCT%로 변경 가능)
    3D Part
      HWO_STAIR_152UM-FTIL301          Geometrical Set
        152UM-FTIL301_P001..P052       점 (Knowledge Length 파라미터)
        152UM-FTIL301_PL001..PL109     평면 Ax+By+Cz=D
        152UM-FTIL301_Spec             String 파라미터 (세트가 허용할 때)  [E]
```

## 4. 호출 순서 (HWOStairSddBridge.cpp)
| 객체 | 호출 | 근거 |
|---|---|---|
| Member | `CreateProductMember` → `GetMember` → `SetCategory("Beam")` → `SetAutomaticName(FALSE)` → `SetName` → `SetType(catStrProfilePts)` → `SetSectionName` → `SetAnchorPoint` → `GetAngle()->Valuate(rad)` → `GetWebAnchorPointOffset / GetFlangeAnchorPointOffset ->Valuate(0)` → `CATIStrUseProfilePtPt::SetStartPoint / SetEndPoint` → Product `SetMaterial` | [C] UC-SMBR "Pt/Pt" 절 순서 |
| Plate | `CreateProductPlate` → `GetPlate` → `SetCategory("Panel")` → `SetName` → `SetSupport`(3인자) → `GetSupportOffset()->Valuate(0)` → Product `SetMaterial` → `GetThickness()->Valuate(m)` → `GetOffset()->Valuate(0)` → `SetThrowOrientation` → `SetOffsetMode(catStrPlateOffset)` → Limit마다 `SetLimitingObject`(5인자) + `SetOrientation` → `SetLimitDetailLevel(Coarse)` | [C] UC-SPLT 4~9단계, REF |
| 기준 점·평면 | `CATIGSMUseFactory::CreatePoint / CreatePlane` → `InsertInProceduralView` (v01 함수 재사용, 기준 Part의 context) | [C] |
| 마무리 | 기준 Part Update → `UpdateAll(root)` → 사양 파일 저장 | [C] |
| 실패 시 | 만든 Product 역순 Delete + 기준 세트·점·평면 삭제 (`Rollback`) | [E] |

## 5. 빌드 · 실행
1. `caa/HWOStairGen.edu`를 RADE 작업공간에 복사 → mkmk (모듈 `HWOStairCore.m`, `HWOStairCAA.m`)
2. **CAA 샘플 서비스**: `HWOStairSddNav.cpp`가 `CAASddNavigationServices`(FindProductFromTitle, GetMechanicalPartFromProduct), `CAASddModelServices::UpdateAll`을 씁니다 (CAADoc `CAAStructureDetDesign.edu`). `Imakefile.mk`의 `HWO_CAASDD_SAMPLES_MODULE`에 해당 모듈 이름을 넣거나 소스를 복사하세요 (v04 SDD Import와 같음).
3. 단면·재질 매핑: `params/hwo_stair_sections.csv` → `%HWO_STAIR_WORKDIR%`(없으면 `%TEMP%`), 오른쪽 열을 **SDD 단면 카탈로그 이름**으로 수정
4. SDD assembly를 열고, 그 아래에 3D shape Product **`HWO_SDD_Ref`**를 하나 만들어 둡니다 (없으면 root Product의 3D Part 사용)
5. 툴바 **Steel Stair SDD** → 값 입력 → Apply / OK. 수정은 계단 Product 하나를 선택하고 다시 실행
6. 오프라인 확인: `cd test && make && ./stair_plan "H=3500;W=800;A=50" out.csv SDD`

## 6. 첫 실행에서 확인할 항목 [E]
| # | 항목 | 확인 방법 / 대안 |
|---|---|---|
| D1 | 대화형에서 SDD root occurrence 취득 (UI-active 경로 최상위) | 결과창에 "No product occurrence in the UI-active path"가 나오면 root를 선택·활성화 후 재실행 |
| D2 | `HWO_CAASDD_SAMPLES_MODULE` 모듈 이름 / 헤더 위치 | RADE에서 `CAAStructureDetDesign.edu` 모듈 목록 확인 |
| D3 | 끝점 3인자 `SetStartPoint(pt, refProduct, memberProduct)` 동작 | 실패하면 코드가 1인자(UC 방식)로 다시 시도. 둘 다 실패하면 결과창에 부재 이름 표시 |
| D4 | 단면 이름이 SDD 카탈로그에 있는지 (`SCC125X50X3.2X20`, `ERW-SPP-20A`, `SEA75X6`, `SS400`) | 매핑 CSV 수정 |
| D5 | 판 Category `Panel`이 회사 Resource에 있는지 (UC 값) | 없으면 `HWOStairSddBuilderCAA.cpp`의 `s.category` 변경 (예: Deck/Bulkhead 계열 이름) |
| D6 | Limit 방향 (`SetOrientation(Unknown)`이 다각형 안쪽을 남기는지) | 반대면 `InvertLimit(-1)` 추가 (v01 E5와 같음) |
| D7 | 경사 판의 Throw (`StrUnknownOrientation`) | 두께 방향이 반대면 builder의 Orientation 매핑 수정 |
| D8 | Product 이름 = Member/Plate 이름(SetName)인지, 재생성 때 이름으로 찾아지는지 | 이전 계단이 안 지워지면 `SddName()`에서 Product alias 사용으로 변경 |
| D9 | Product occurrence를 `DataCommonProtocolServices::Delete`로 지울 수 있는지 | 안 되면 PLM 삭제 서비스로 교체 (v04 S6과 같은 항목) |
| D10 | `UpdateAll` 시간 (Product 91개) | 느리면 Product별 Update 후 마지막 UpdateAll 생략 검토 |
| — | v01 항목 E2(Anchor·β), E3(각도 단위), E8, E9, E10 | 그대로 유효 |

## 7. 한계
- SDD 고유 기능(Endcut, Slot, Bracket 객체, Plate 간 연결)은 넣지 않았습니다. 판은 모두 **평면 Plate Product**, 브래킷도 Plate로 만듭니다 (SDD Bracket Product 전환은 다음 단계).
- 상부 Rail 굽힘은 v01과 같이 직선 Member 4개입니다. SDD Member는 Curve 방식(`catStrProfileCrv`)이 있어 다음 단계에서 곡선 Rail로 바꿀 수 있습니다 [C] UC-SMBR "Member with Curve".
- 경사 Cleat 12장, 1.6T 측판·하부판 4장 미생성 (v01과 같음).

## 8. 파일 (v01 대비 변경)
```
신규  ProtectedInterfaces/HWOStairRefGeom.h, HWOStairCore.m/src/HWOStairRefGeom.cpp   기준 점·평면 계산 (SFD 로직 분리, 순수 C++)
신규  HWOStairCAA.m/LocalInterfaces|src/HWOStairSddBridge.*    SDD CAA 호출
신규  HWOStairCAA.m/LocalInterfaces|src/HWOStairSddBuilderCAA.* SDD Builder
신규  HWOStairCAA.m/LocalInterfaces|src/HWOStairSddNav.*       root·Product 탐색 (v04 HWOSddNav와 같음)
변경  HWOStairBridge.*   InitFromPart, NameOfObject, DeleteSetByName 추가 (SFD 동작은 그대로)
변경  HWOStairCmd.*      HWOStairSddCmd 추가, Run(p, target)
변경  HWOStairAddin.cpp, CATNls, Imakefile.mk
신규  test/ConsoleSddStairBuilder.h, stair_plan "... SDD" 모드, results/sdd_*.csv
README_v01_SFD.md       v01 설명 (원본 분석·파라미터·SFD 항목)
```
