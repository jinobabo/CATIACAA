# HWO SFD/SDD Import v05: STEP 모델 직접 Import (C 방식) 매핑·검증

작성 2026-10-31 · 기준 v04 (SFD + SDD) · 근거: 로컬 CAA Encyclopedia R2026x (`Source/win_b64.doc/generated/refman`)
표기: **[C]** Confirmed (refman 원문) · **[D]** Derived (refman에서 도출) · **[E]** Estimate (RADE 빌드 / CATIA 실행에서 확인 필요)

## 1. 결론 요약
- **[C] 로컬 R2026x refman에 STEP *파일*을 import하는 공개 CAA API는 없습니다.** `DataExchangeKernelItf` / `DataExchangeBaseRepsItf`(CATIExchange*)는 변환기를 *구현*하는 쪽 인터페이스이고, `CATIMmiUseCreateImport`는 Part 간 형상 복사용입니다.
- 그래서 C 방식을 이렇게 구성했습니다.
  1. **STEP import는 3DEXPERIENCE 표준 Import**로 합니다. 결과는 Physical Product / 3D Shape입니다.
  2. **CAA 명령**은 import된 제품을 선택받아 B-Rep(CATBody)을 직접 읽습니다.
  3. Python 파서를 C++로 옮긴 인식기로 판·Stiffener를 인식합니다.
  4. 생성은 v03·v04에서 검증한 Planner와 SFD/SDD Builder를 그대로 씁니다.
- Python 없이 CATIA 안에서 끝납니다. 중간 결과(.brep / _SFD_Params.csv / _grid.csv / _import_report.csv)는 검증용으로 남깁니다.

## 2. 흐름
```
STEP ─[3DEXPERIENCE 표준 STEP Import]─> Physical Product (3D Shape · PartBody · Solid)
     ─[트리에서 import된 Root 선택]──────> 명령 실행
        1 HWOSfdBrepExtractorCAA   occurrence 트리 → CATBody → CATVolume별 Face/Loop/Edge → hwo::BrepSolid
        2 hwo::SfdBrepRecognizer   PLATE / FB / L / T / HP / REVIEW, Support, Moulded face, Grid(L.n), SRS 이름
        3 감사 파일               <work>\HWO_<root>_<시각>.brep / _SFD_Params.csv / _SFD_Params_grid.csv
        4 RunFromParams            v03/v04 Planner → SFD 또는 SDD Builder → _import_report.csv
```
- **작업 폴더**: `%HWO_SFD_WORKDIR%`, 없으면 `%TEMP%`
- **SRS 이름 매핑(선택)**: `<작업 폴더>\hwo_srs_map.csv`에 `grid_name,srs_name` 형식으로 둡니다(예: `DECK_Z8500,DECK.5`).

## 3. 툴바 명령 (HWO SFD Import 툴바에 3개 추가)
| 명령 | 클래스 | 동작 |
|---|---|---|
| Check STEP model | `HWOStepRecognizeCmd` | 인식 + 계획만 수행합니다(dry-run). 모델에는 아무것도 만들지 않습니다. |
| SFD from STEP model | `HWOSfdStepImportCmd` | 인식한 뒤 UI-active SFD Part에 Panel·Stiffener를 생성합니다. |
| SDD from STEP model | `HWOSddStepImportCmd` | 인식한 뒤 SDD Product를 생성합니다(v04 SDD Builder, `HWO_SDD_Ref` 필요). |

v04의 CSV 명령 2개(Import SFD/SDD from STEP params)도 그대로 남아 있습니다.

## 4. CAA API 매핑 (HWOSfdBrepExtractorCAA)
| 단계 | API | 근거 | 모듈 |
|---|---|---|---|
| 선택 | `CATFrmEditor::GetCSO()` → `CATCSO::InitElementList / NextElement / GetSize` | [C] | CATAfrFoundation |
| 선택 → 제품 | CSO 요소 = `CATPathElement` → `NextFatherElement()` → `CATIPLMNavOccurrence` | [D] | CATVisItf |
| 트리 탐색 | `CATIPLMNavOccurrence::ListChildren / ListRepChildren / GetRelatedReference` | [C] | CATPLMComponentInterfaces |
| 3D Shape → Part | `CATIPLMNavRepOccurrence::RetrieveApplicativeContainer("CATPrtCont", IID_CATIMmiPrtContainer, …)` → `GetMechanicalPart` | 시그니처 [C], 컨테이너 이름 **[E]** | CATPLMComponentInterfaces, CATMecModUseItf |
| Body 목록 | `CATIPartRequest::GetSolidBodies / GetSurfBodies("MfDefault3DView", list)` | [C] (기본 context 문자열 포함) | CATMecModLiveUseItf |
| GS 안의 Volume | `CATIMmiUseBodyContent::GetMechanicalFeatures` | [C] | CATMecModLiveUseItf |
| 결과 형상 | `CATIMmiUseGeometricalElement::GetBodyResult(CATBody_var&)` | [C] | CATMecModUseItf |
| Volume / Face | `CATTopology::GetAllCells(list, 3)`, `GetAllCells(list, 2)` | [C] | CATGMModelInterfaces |
| Loop | `CATTopObject::GetNbDomains / GetDomain(i, &CATLocation)`. Outer와 Inner는 `CATLocation`으로 구분합니다. | [C] | CATGMModelInterfaces |
| Edge 사용 | `CATDomain::GetNbCellUses / GetCell(i, &CATOrientation)`. 역방향 사용이면 점 순서를 뒤집습니다. | [C] | CATGMModelInterfaces |
| 꼭짓점 | `CATEdge::GetVertices`, `CATVertex::GetPoint()->GetCoord` | [C] | CATGMModelInterfaces, CATGMGeometricInterfaces |
| 곡선 Edge | `CATEdge::GetCurve` → `CATEdgeCurve::GetRefCurve()->IsATypeOf(CATLineType)`. 직선이 아니면 `GetVerticesParamsOnEdgeCurve` → `CATCurve::CreateParam / EvalPoint`로 9분할 샘플링합니다(Python과 같은 10° 간격). | [C] | CATGMGeometricInterfaces |
| 면 종류 | `CATFace::GetSurface()->IsATypeOf(CATPlaneType / CATCylinderType)` | [C] | CATGMGeometricInterfaces |
| Fillet | `CATCylinder::GetRadius`, `CATElementarySurface::GetAxis(o, d1, d2, d3)` (d3 = 축) | [C] / 축 방향 [D] | CATGMGeometricInterfaces |
| 위치 | `CATIMovable::GetAbsPosition(CATMathTransformation&)`. 실패하면 Identity로 처리하고 경고합니다. | 시그니처 [C], occurrence 구현 여부 **[E]** | CATPLMModelerBaseInterfaces |
| 변환 적용 | `CATMathTransformation::GetMatrix / GetVector`, `CATMath3x3Matrix::GetCoef(9개)` | [C], 행/열 순서 **[E]** | CATMathematics |
| 이름 | Reference의 `CATIAlias::GetAlias()`. 없으면 Instance alias를 씁니다. | **[E]** STEP PRODUCT 이름 = Reference title | ObjectModelerSystem |

Imakefile에 추가한 모듈: `CATGMModelInterfaces`, `CATGMGeometricInterfaces`, `CATPLMModelerBaseInterfaces` (refman의 "include the module" 문구 기준 [C]). IdentityCard에 추가한 Prerequisite: `GMModelInterfaces`, `GeometricObjects`, `PLMModelerBaseInterfaces`.

## 5. 인식기 (Core, CAA 비의존)
- `ProtectedInterfaces/HWOSfdBrepTypes.h`, `HWOSfdBrepRecognizer.h`
- `HWOSfdImportCore.m/src/HWOSfdBrepTypes.cpp`, `HWOSfdBrepRecognizer.cpp`
- `tools/step_to_sfd_params.py` v03의 analyse / profile_section / build / add_boundary_lines / grid 출력을 한 줄씩 옮겼습니다. 출력 CSV 열과 숫자 형식도 Python과 같습니다.
- 규칙(변경 없음):
  - 판·FB 구분: H/T > 30 또는 H > 500 mm이면 PLATE입니다.
  - Support는 판 접촉으로 찾습니다. 접촉이 없으면 max 쪽을 Support로 가정합니다.
  - Grid 이름은 `xxx-L.14` 형식에서 읽고, SRS 접두어는 L→LONG, FR→CROSS, DK→DECK입니다.
- Python 파서도 `.brep` dump를 입력으로 받을 수 있게 했습니다(동등성 시험용). STEP 입력 동작은 바뀌지 않습니다.

## 6. 검증 결과 (2026-10-31, `test/results/v05_test_log.txt`)
| 시험 | 내용 | 결과 |
|---|---|---|
| C++ ↔ Python 동등성 | 같은 B-Rep dump를 두 구현에 넣었습니다. SDD_Test_A 9 solids, CARLING_LGSP-3 7 solids(경계 사례 포함). | Params·Grid CSV **바이트 단위로 동일** |
| Round-trip | v03 CSV로 형상을 복원한 뒤 다시 인식하고 v03 CSV와 비교했습니다. | 부재 8개 모두 일치. 차이는 `fillet_radii` 3건뿐입니다(복원 형상에 fillet을 넣지 않았기 때문). |
| 경계 사례 | 이름 중복, 경사 끝단(wedge), 둥근 모서리 FB(CYLINDER 면) | 각각 `_001/_002`, REVIEW, REVIEW로 처리되어 Python과 같습니다. |
| 생성 계획 | dry-run. SDD_Test_A는 인식된 grid로 실행했습니다. | SFD·SDD 모두 7개 생성, REVIEW 2개 제외. SRS 6 / SurfSurf 4 / OnCurve 2 |
| Extractor 로직 | mock CGM 상자(공유 Edge를 +/− 방향으로 사용, occurrence 이동 적용) | 7/7 OK, FB100x10으로 인식 |
| CAA 문법 | refman 시그니처 stub에 대해 SFD/SDD Bridge, Extractor, STEP 명령, CSV 명령을 컴파일했습니다. | STUB CHECK OK |

**한계**
- 원본 STEP 2개가 이번 세션에 없었습니다. 그래서 STEP 원본 → Python 파서 결과와의 직접 비교는 하지 못했고, v03 CSV로 복원한 형상으로 대신했습니다.
- 원본을 받으면 `tools/step_to_brep_dump.py`로 바로 확인할 수 있습니다(7절).
- 실제 CATIA의 B-Rep(면 분할·병합 방식, 위치·이름)은 첫 실행에서 확인해야 합니다.

## 7. 실행 절차
**CATIA 쪽**
1. RADE에서 v05를 빌드합니다. Imakefile과 IdentityCard에 추가한 모듈이 있는지 확인하세요.
2. SFD 작업 Root를 엽니다. 이 Root는 HWO 프로젝트 SRS를 참조해야 합니다.
3. 표준 Import로 STEP 파일을 가져와 같은 Root 아래에 Insert합니다.
4. SFD Part를 Edit 상태(UI-active)로 둔 채, 트리에서 **import된 STEP Root 제품**을 선택합니다.
5. **Check STEP model**을 먼저 실행해 인식 결과(PLATE/STIFFENER/REVIEW 개수)와 파일 위치를 확인합니다.
6. 결과가 맞으면 **SFD from STEP model**(또는 **SDD from STEP model**)을 실행합니다.

**오프라인 대조(원본 STEP을 받았을 때)**
```bash
python3 tools/step_to_brep_dump.py model.stp model.brep         # Python 리더 → dump
test/brep_recognize model.brep model_cpp.csv                    # CATIA와 같은 C++ 인식기
python3 tools/step_to_sfd_params.py model.stp model_py.csv      # 기존 v03 기준
python3 test/compare_params.py model_py.csv model_cpp.csv
# CATIA가 만든 <work>\HWO_*.brep 도 같은 방법으로 비교할 수 있습니다 (CATIA B-Rep ↔ STEP B-Rep)
```

## 8. 미확인 항목 [E] — 첫 실행에서 확인할 것
| # | 항목 | 확인 방법 / 대안 |
|---|---|---|
| T1 | `"CATPrtCont"` 컨테이너 이름 | Check 결과의 `3D shapes` 개수가 0이면 이름이 틀린 것입니다. CAADoc 샘플에서 `RetrieveApplicativeContainer` 호출을 찾아 맞춥니다. |
| T2 | occurrence의 `CATIMovable` 구현 | 결과창에 position WARNING이 뜨는지 봅니다. 뜨면 Instance 경로를 따라 `GetPosition`을 곱하는 방식으로 바꿉니다. |
| T3 | `CATMath3x3Matrix::GetCoef` 순서 | 회전이 있는 Assembly에서 .brep 좌표를 원본 STEP과 비교합니다. |
| T4 | Reference alias = STEP PRODUCT 이름 | `_SFD_Params.csv`의 member_id를 봅니다. Grid 인식(`-L.14`)이 이 이름에 달려 있습니다. |
| T5 | STEP Import 옵션 | Solid가 PartBody에 오는지, GS의 Volume으로 오는지 확인합니다. 두 경우 모두 처리하지만, 곡면만 오면 Solid 0으로 보고됩니다. |
| T6 | CGM의 Face 분할·병합 | AVEVA STEP에서 나뉘어 있던 면이 CATIA에서 합쳐지거나 더 나뉠 수 있습니다. 인식기는 같은 평면을 하나로 세므로(Python과 같은 규칙) 영향은 작을 것으로 봅니다. .brep을 비교해 확인합니다. |
| T7 | `CATCSO` 요소 형식 | CSO 요소가 CATPathElement가 아니면 선택 오류가 납니다. 이 경우 `CATPathElementAgent`를 쓰는 State Command로 바꿉니다. |
| T8 | Batch 실행 | v05의 STEP 모델 명령은 대화형 선택이 필요합니다. Batch는 v04 CSV Batch를 씁니다. |

## 9. 파일 변경 (v04 → v05)
- **새 파일**
  - Core: `HWOSfdBrepTypes.h/.cpp`, `HWOSfdBrepRecognizer.h/.cpp`
  - CAA: `HWOSfdBrepExtractorCAA.h/.cpp`, `HWOSfdStepImportCmd.h/.cpp`
  - tools: `step_to_brep_dump.py`
  - test: `brep_recognize_main.cpp`, `make_test_brep.py`, `compare_params.py`, `caa_refman_stubs/mock_extractor_test.cpp`, `mock_test.sh`, `results/`
- **수정**
  - `HWOSfdImportCmd`: RunFromParams와 ShowText를 static으로 분리하고 dry-run 인자를 추가했습니다.
  - `HWOSfdImportAddin`: 명령 3개를 추가했습니다.
  - CATNls, `Imakefile.mk`, `IdentityCard.xml`
  - `step_to_sfd_params.py`: `.brep` 입력을 받도록 했습니다.
  - `test/Makefile`, stub 헤더
