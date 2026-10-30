# HWO SFD/SDD Import v05: STEP 직접 Import (STEP 파일 · STEP 모델)

## v05 추가 ①: STEP 파일 한 번에 (요약)
- **Check / SFD / SDD from STEP file**: .stp를 고르면 C++ STEP 리더(`hwo::SfdStepReader`)가 읽고, 인식한 뒤 SFD/SDD를 생성합니다. 표준 Import도, Python도 필요 없습니다.
- 리더는 Python v03 리더를 그대로 옮긴 것입니다. SDD_Test A.stp에서 dump·Params·Grid가 Python과 바이트 단위로 같습니다.
- 범위: 평면, 직선·원호 Edge, 원통 fillet, 조립 배치. B-spline 곡면(곡 외판)은 아래 ② STEP 모델 경로를 씁니다.
- 시험: `cd test && make && sh step_parity.sh model.stp` (로그: `test/results/v05_step_file_test_log.txt`)

## v05 추가 ②: STEP 모델에서 바로 생성 (요약)
Python 파서를 따로 돌리지 않습니다. **3DEXPERIENCE 표준 STEP Import**로 들여온 제품을 트리에서 선택한 뒤 명령을 실행하면, CAA가 B-Rep(CATBody)을 직접 읽어 판·Stiffener를 인식하고 SFD/SDD를 만듭니다.
- 새 툴바 명령 3개
  - **Check STEP model**: 인식만 하고 아무것도 만들지 않습니다.
  - **SFD from STEP model**
  - **SDD from STEP model**
- 인식기 `hwo::SfdBrepRecognizer`는 Python v03 규칙을 C++로 옮긴 것입니다. 같은 입력에서 Python과 **바이트 단위로 같은** CSV를 냅니다.
- 감사 파일은 `%HWO_SFD_WORKDIR%`(없으면 `%TEMP%`)에 남습니다: `HWO_<root>_<시각>.brep / _SFD_Params.csv / _SFD_Params_grid.csv / _import_report.csv`
- SRS 이름 매핑(선택): 작업 폴더의 `hwo_srs_map.csv`
- [C] 로컬 R2026x refman에는 STEP 파일 import용 공개 CAA API가 없습니다. 그래서 STEP Import 자체는 표준 기능으로 합니다.
- 상세 매핑, 검증 결과, 미확인 항목(T1~T8): **HWOSfdImport_CAA_MAPPING_v05.1_STEP.md**
- 시험: `cd test && make && sh caa_refman_stubs/check.sh && sh caa_refman_stubs/mock_test.sh` (결과: `test/results/v05_test_log.txt`)

---
아래는 v04 설명이며 그대로 유효합니다.

# HWO SFD/SDD Import v04: STEP → CATIA Structure Functional Design / Structure Detail Design (CAA)

## v04 추가: SDD 출력 (요약)
같은 CSV로 **SDD(Structure Detail Design) 모델**도 만듭니다. 툴바에 **Import SDD from STEP params** 버튼이 추가되었습니다.
- SDD는 판·Stiffener마다 Product가 하나씩 생깁니다 (`CATISddUseProductFactoryExt::CreateProductPanel`, root `AddStiffener`).
- 모든 기하 입력에 product context를 함께 넘깁니다 (3인자 SetSupport / SetFirstSurface 등).
- Stiffener 길이는 `ExplicitLimits()`로 판 경계에 맞춥니다 (SDD UC "needed in SDD").
- 실행 전제: SDD assembly를 열고, 필요하면 3D shape product `HWO_SDD_Ref`를 미리 만들어 둡니다.
- Batch: `mkrun -c "HWOSddImportBatch Repository Server LoginTicket RootTitle params.csv [PANEL|PLATE] [SrsProductTitle] [RefProductTitle]"`
- Dry-run: `test/dryrun <csv> <grid|-> <report|-> SDD|SDD_PLATE|SFD`
- 상세 매핑과 미확인 항목: **HWOSfdImport_CAA_MAPPING_v04_SDD.md**

---
아래는 v03(SFD) 설명이며 그대로 유효합니다.

# HWO SFD Import v03: STEP → CATIA Structure Functional Design (CAA)

작성 2026-10-30
- 검증 샘플: `CARLING_LGSP-3.stp` (AVEVA, AP203), `SDD_Test_A.stp` (3DEXPERIENCE R2026x SDD, AP242)
- CAA 근거: 로컬 CAA Encyclopedia `Source/win_b64.doc`. 검증 보고서는 `HWOSfdImport_CAA_Verification_v01.md`

## 1. 흐름
```
STEP ─[tools/step_to_sfd_params.py]─> params/<name>_SFD_Params.csv + _grid.csv (srs_name 포함)
     ─[tools/verify_params.py]──────> 원본 STEP 대비 형상 편차
     ─[CATIA 명령 "Import SFD from STEP params"]─> SFD Panel / Stiffener (SRS 연동) + _import_report.csv
```

## 2. v03에서 바뀐 점 (CAA 매뉴얼 검증 반영)
| 항목 | v3 (이전 설계) | **v03 (매뉴얼 방식)** | 근거 |
|---|---|---|---|
| Grid | Knowledge 파라미터 + GSD 평면 + Formula | **SFD Space Reference System(SRS)** 평면 `LONG.n / CROSS.n / DECK.n` | UC CAASfdUcCreatePanel, CAASrsUc* |
| 패널 Support / Limit | GSD 평면 | SRS 평면. 없으면 절대 기준 평면 | UC CreatePanel |
| Stiffener (Grid 있음) | GSD 교차선 + On Curve | **SurfSurf**: 첫째 = 패널 DMS, 둘째 = SRS `LONG.n` (+Offset), Limit = 패널 경계 평면 또는 SRS `CROSS` | UC CreateStiffener, EditStiffener |
| Stiffener (Grid 없음) | On Curve | On Curve (절대 Trace). v02 방식 그대로 | UC CreateStiffenerOnCrv |
| 연동 | Formula로 직접 구현 | **SFD 기본 동작**: SRS가 바뀌면 Update 때 따라감 | — |
| Bridge | v02 | v02 + 수정 4건(3인자 SetSupport/GetSupport, Flange 방향, Anchor 매핑, CATSrsUseItf) + SRS 함수 | Verification_v01 |

## 3. 샘플 결과 (Dry-run, SRS는 grid 파일로 모의)
**SDD_Test_A**: Panel 1개와 SurfSurf Stiffener 4개가 생성됩니다.

| 요소 | 정의 |
|---|---|
| Deck 패널 | Support: 절대 평면 Z=8500 (SRS DECK 이름 미지정 → 5절). Limit: `LONG.-18`, `LONG.18` (SRS), X=15600/34200 (절대) |
| DkLStf-L.17 / .14 / .9 / .4 | SurfSurf: DMS × `LONG.17 / 14 / 9 / 4` (Offset 0). Limit: 패널 경계 평면 X=15600 .. 34200 |

`srs_map`으로 `DECK_Z8500 → DECK.5`를 지정하면 갑판 Support도 SRS 평면이 됩니다 (`test/test_srs_map_example.csv`로 테스트함).

**CARLING_LGSP-3**: Grid가 없어 On Curve 3개와 임시 Support 패널 1개가 만들어집니다 (v02와 동일).

검증: `verify_params.py` 기준 8/8 부재 편차 ≤ 0.002 mm. CAA 호출은 refman 시그니처로 만든 stub에 대해 컴파일됩니다(`test/caa_refman_stubs/check.sh`).

## 4. 파일
```
tools/step_to_sfd_params.py      STEP → CSV / _grid.csv (srs_name: L→LONG, FR→CROSS, DK→DECK, --srs-map로 지정)
tools/verify_params.py           CSV로 형상을 다시 만들어 원본 STEP과 비교
params/                          두 샘플의 CSV, grid, dry-run 로그·리포트, 검증 결과, srs_map 템플릿
caa/HWOSfdImport.edu/
  ProtectedInterfaces/           Core 헤더 (Types, Reader, Validator, GridSnapper, ISfdBuilder, Planner)
  HWOSfdImportCore.m/            Core 구현 (순수 C++)
  HWOSfdImportCAA.m/
    LocalInterfaces/HWOSfdApiBridge.h, src/HWOSfdApiBridge.cpp   ← v03 CAA 호출 (호출마다 [C]/[D]/[E] 표시)
    src/HWOSfdBuilderCAA.cpp     Planner → Bridge 연결 (Global 방향, Anchor 매핑)
    src/HWOSfdImportCmd.cpp      명령 (CSV 선택 → 실행 → 결과 대화상자)
    src/HWOSfdImportAddin.cpp    General Workshop Add-in (툴바)
    Imakefile.mk                 LINK_WITH (+CATSrsUseItf)
  IdentityCard/IdentityCard.xml  Prerequisite (+CATSrsUseItf)
test/                            Dry-run 하네스, 음수 테스트, refman stub 검사
```

## 5. 사용법
```bash
python3 tools/step_to_sfd_params.py model.stp params/model_SFD_Params.csv [--srs-map srs_map.csv] [--support-side max|min]
python3 tools/verify_params.py      model.stp params/model_SFD_Params.csv
cd test && make && ./dryrun ../params/model_SFD_Params.csv
sh test/caa_refman_stubs/check.sh
```
CATIA 실행 절차:
1. SFD 3D Part를 활성화합니다. 이 Part는 HWO 프로젝트 SRS를 참조하고 있어야 합니다.
2. 툴바 **HWO SFD Import**에서 CSV를 선택합니다.
3. 결과 대화상자와 `_import_report.csv`를 확인합니다.

## 6. 첫 실행 때 확인할 항목 ([E])
1. SRS 평면 이름: `CATIRfgUsePart::GetPlaneSystems` → GridFace 이름이 `LONG.14` 형식으로 찾아지는지 (`LoadSrsPlanes`). 안 되면 CAA 샘플 helper `GetReferencePlaneFromAlias`(CAADoc `CAAStructureFuncDesign.edu`)로 교체
2. `ConvertAbsoluteCoordToSrsCoord`의 출력 문자열 형식과 단위 (UC 전제 조건: 단위 설정, Resource Table)
3. SurfSurf 두 번째 Offset의 부호 (Offset이 있는 부재만 해당. 샘플은 모두 0)
4. Anchor `catStrWebSideLeft/Right`와 Web/Flange `StrGlobalOrientation_*` 결과. Stiffener 1개로 확인한 뒤 `ImportOptions::anchorWebFaceNeg/Pos`를 확정
5. 패널 Limit 방향 (`InvertLimit` 필요 여부), Throw 방향
6. `CATIGSMUseFactory_var = container` QI (절대 기준 평면·선에만 필요)
7. Update 단위, IdentityCard 태그명, `JS0GROUP/JS0FM/DI0PANV2` 모듈명

## 7. Assumption / 한계
- A1. 판이 없는 모델은 Support 면을 `--support-side`로 가정합니다.
- A2. 축 정렬 직선 부재만 대상입니다. 기울어진 부재, 곡 부재, Endcut/Slot이 있는 부재는 REVIEW로 넘깁니다.
- A3. 임시 Support 패널은 Limit 없이 만들어집니다. 실제 갑판 패널로 바꿔야 합니다.
- A4. 재질/Grade와 카탈로그명(`catalog_name`)은 입력이 필요합니다. `SetSectionName`은 DB에서 정확한 이름을 찾습니다.
- A5. SRS 간격을 바꾸는 CAA API는 refman에서 찾지 못했습니다. 간격 변경은 SRS 앱에서 하고, SFD 객체는 Update로 따라옵니다.
