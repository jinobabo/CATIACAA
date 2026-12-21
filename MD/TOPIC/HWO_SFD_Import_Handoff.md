---
Title: HWO SFD Import (AVEVA Hull/STEP → CATIA SFD) 작업 이어받기 메모
Source File: (세션 작업 기록) — 원본 STEP: CARLING_LGSP-3.stp, SDD_Test_A.stp / CAA Encyclopedia R2026x (Source\win_b64.doc\English)
Scan Status: Handoff (2026-10-30 기준)
Last Updated: 2026-10-31 (v05.1: STEP 파일 직접 읽기 + STEP 모델 경로)
---

# HWO SFD Import 이어받기 메모

다음 세션 시작 시 이 파일을 먼저 읽고 이어서 진행한다. 규칙은 PROJECT_KNOWLEDGE_CONTROL.md를 따른다(원본 수정 금지, 결과는 OUTPUT/, 스캔 캐시는 MD/, 버전명 v01→v02…).

## 1. 목표
- AVEVA Hull 구조 모델(STEP, 장기적으로 OCX)을 CATIA 3DEXPERIENCE R2026x **SFD Native 모델**로 생성하는 CAA 프로그램.

## 2. 현재 상태 (2026-10-31)
| 항목 | 상태 | 비고 |
|---|---|---|
| STEP 파서 (Python) | 완료 v03 | Plate/FB/L/T/HP 인식, CSV + _grid.csv, 검증 8/8 ≤0.002 mm |
| CAA 패키지 | v03 (스텁 컴파일 OK, 실제 RADE 빌드 전) | SRS 평면 + SurfSurf Stiffener + 3인자 SetSupport |
| Dry-run | 완료 | SDD_Test_A: 패널 1 + SurfSurf 4 / CARLING: 임시 Support + On Curve 3 |
| 3D 결과 데모 | v03 | OUTPUT/DEMO/HWO_SFD_Import_3D_Result_v03_CATIA-UI.html |
| 미지원 기능 목업 | v01 | OUTPUT/DEMO/HWO_SFD_Unsupported_Features_Mockup_v01_CATIA-UI.html |
| CAA 패키지 v04 (SDD 추가) | 스텁 컴파일 OK, dry-run OK | Import SDD 버튼 + Batch, MAPPING_v04_SDD.md |
| **CAA 패키지 v05 (STEP 모델 직접 Import, C 방식)** | 스텁 컴파일 OK, C++↔Python 바이트 동일, mock CGM OK | 표준 STEP Import → 트리에서 제품 선택 → CAA B-Rep 인식 → SFD/SDD. 명령 3개(Check / SFD / SDD from STEP model). MAPPING_v05_STEP.md |
| **CAA 패키지 v05.1 (STEP 파일 직접 읽기)** | 스텁 컴파일 OK, SDD_Test A.stp 원본에서 C++ 리더·인식기 = Python (dump·Params·Grid 바이트 동일), 조립 시험 파일 OK | C++ STEP 리더(hwo::SfdStepReader) 추가. 명령 3개(Check / SFD / SDD from STEP file): .stp 선택 → 읽기 → 인식 → 생성. 곡면(B-spline)은 STEP 모델 경로 사용 |
| 실제 블록 STEP 테스트 | 보류 (사용자 요청) | |

## 3. 주요 산출물
- OUTPUT/TECHNICAL/HWOSfdImport_CAA_v05.1.zip (최신: SFD + SDD + STEP 파일 직접 읽기 + STEP 모델 경로), HWOSfdImport_CAA_MAPPING_v05.1_STEP.md
- OUTPUT/TECHNICAL/HWOSfdImport_CAA_v05.zip (STEP 모델 경로만), HWOSfdImport_CAA_MAPPING_v05_STEP.md, HWOSfdImport_CAA_v05_STEP_Verification.md
- OUTPUT/TECHNICAL/HWOSfdImport_CAA_v04.zip (SFD + SDD), HWOSfdImport_CAA_MAPPING_v04_SDD.md
- OUTPUT/TECHNICAL/HWOSfdImport_CAA_v03.zip, HWOSfdImport_CAA_MAPPING_v03.md, HWOSfdImport_CAA_Verification_v01.md
- OUTPUT/DEMO/HWO_SFD_Import_3D_Result_v03_CATIA-UI.html, HWO_SFD_Unsupported_Features_Mockup_v01_CATIA-UI.html
- OUTPUT/ANALYSIS/CARLING_LGSP-3_STEP_Model_Info.xlsx
- MD/DEEP_INDEX/CAA_SFD_GSD_R2026x.md (8절: v02 검증, 9절: 미지원 기능 API, 10절: SDD 생성 경로, 11절: STEP Import · B-Rep 읽기 API)
- MD/DOCUMENT/CARLING_LGSP-3.md, SDD_Test_A.md

## 4. 사용자에게서 받을 것 (대기)
- RADE 빌드 로그 / CATIA 실행 결과(Import Report CSV, 화면 캡처) — v05는 Check STEP model 결과창 + %TEMP%의 HWO_*.brep / _SFD_Params.csv
- 원본 STEP: SDD_Test A.stp는 AX 부문\On-Premise\Model Conversion에서 대조 완료(바이트 동일, OUTPUT/TECHNICAL/HWOSfdImport_CAA_v05_STEP_Verification.md). CARLING_LGSP-3.stp는 아직 없음
- SFD_Test A.1.stp(같은 폴더) = SFD 면 모델(OPEN_SHELL, Solid 없음) → 사용자 결정(2026-10-31): 지금은 Solid 방식만 진행, SFD 면 모델 지원은 나중에
- HWO SRS 평면 이름 규칙 (DECK / CROSS / LONG 이름과 번호)
- 단면 카탈로그 이름 (catalog_name 매핑용)
- (선택) CAADoc 샘플 소스 CAAStructureFuncDesign.edu
- (나중) 실제 블록 STEP, 가능하면 AVEVA OCX Export 파일

## 5. 미확인 항목 [Estimate] — 실제 CATIA에서 확인 필요
- (v05) T1 "CATPrtCont" 컨테이너 이름, T2 occurrence의 CATIMovable, T3 GetCoef 순서, T4 Reference alias = STEP PRODUCT 이름, T5 Import 옵션(PartBody/GS), T6 CGM 면 분할·병합, T7 CSO 요소 형식, T8 Batch 미지원
- LoadSrsPlanes의 SRS 면 이름 규칙, Coordinate Converter 출력 문자열 형식·단위
- SurfSurf Offset 부호, Anchor Left/Right와 Global Orientation 효과, Limit/Throw 방향
- GSD Factory QueryInterface 대상, Update 단위, IdentityCard 태그 문법, 모듈 이름

## 6. 확장 계획 (미지원 기능 → 구현 단계)
- 단계 2: 비사각 판(CreateSketchBasedPanel 모드 5 + SetContour), 경사면, Opening(CATIStrUseOpeningMngt/OpeningStandard), Seam(SetLimitType + PlatesMngt::Run)
- 단계 3: 곡 외판 + Longitudinal(SRS Reference Surface + SurfSurf), Bracket(SketchBasedPanel 모드 4 또는 SDD CATISddUseBracket), Member(CreateMember, PtPt)
- 단계 4: Slot·Collar·Endcut(SlotMngt/CollarMngt/EndcutMngt), Action Rules
- 각 API 상세 시그니처는 refman(generated\refman\CATStrUseItf)에서 확인 필요

## 7. 다음에 할 일 (제안 순서)
0. v05.1 첫 실행: 먼저 Check STEP file(.stp 선택)로 인식 결과 확인 → SFD from STEP file. 곡면 블록은 Check STEP model로 T1~T8 확인 (MAPPING_v05.1_STEP.md 8절). CARLING_LGSP-3.stp를 받으면 test/step_parity.sh로 원본 대조
1. 사용자의 RADE 빌드/실행 결과(SFD·SDD·STEP 모델)를 받으면 오류 수정 → v06 (SDD 미확인 S1~S8은 MAPPING_v04_SDD.md 6절)
2. 단계 2 기능 중 우선순위 하나(예: Seam 또는 비사각 판)부터 파서·Planner·Bridge 구현
3. 실제 블록 STEP 또는 OCX 수령 시 전체 변환 테스트
