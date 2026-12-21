# HWOCataImport v04 — AVEVA Paragon 배관 카탈로그 → CATIA Native 파라메트릭 부품

작성 2026-10-31 · v04 개정 2026-11-11 (DATAL 열기 = Directory 선택) · 범위: HWO 배관 카탈로그 DATAL 131개 파일, SCOMPONENT 24,381개
표기: **[C]** refman 시그니처·문서로 확인 · **[D]** 문서/기존 HWO 코드에서 유도 · **[E]** 추정 (RADE 빌드·CATIA 실행으로 확인 필요)

## 0. v04 변경 — "DATAL 열기"는 Directory를 선택

데모 v04(HWO_AVEVA_Catalogue_to_CATIA_Native_Parametric_Demo_v04_CATIA-UI.html)와 같은 동작.

| 단계 | v03 | v04 |
|---|---|---|
| 1. 열기 | 파일 1개 (`CATDlgFile`, *.txt) | **폴더 1개** (`CATDlgFile` 스타일 `CATDlgWndModal \| CATDlgFolderChooser` [C]). 지난 폴더 기억, `HWO_CATA_DATALDIR`로 시작 폴더 지정 |
| 2. 읽기 | 그 파일만 | 폴더와 하위 폴더(최대 12단계, `HWO_CATA_SUBDIRS=0`이면 끔)의 *.txt *.datal *.dat *.mac. 파일마다 종류를 판정해 **Paragon 카탈로그(NEW CATEGORY)와 참조 Set 파일(PTSET/GMSET/DTSET만 있는 파일)만** 한 Catalogue로 읽음 → 파일 사이 PTRE/GMRE/DTRE 참조도 풀림. Spec·설계(PIPE/BRANCH)·기타 파일은 사유와 함께 제외 |
| 3. 선택 | 환경변수 `HWO_CATA_CATEGORY`/`ROW` 또는 첫 카테고리 | **선택 대화상자 `HWOCataSelectDlg`**: Directory(읽은 수·제외 수), Catalogue 콤보("GTYP \| 파일 \| 카테고리 (행 수)"), Component 콤보("(자동)" + 행), Files(읽음/제외 사유 목록). 환경변수는 미리 선택으로 계속 동작 |
| 4. 생성 | — | v03과 같음 (BuildScript → HWOCataBuilderCAA, Design Table은 같은 수식 구조 행만) |
| 점검 명령 | 파일 1개 보고 | **폴더 전체 보고**: 파일 읽음/제외, 패밀리별 행·DATAL 오류·수식 구조 수, 합계 → `HWO_CatalogueCheck.txt` |

새/바뀐 파일: `ProtectedInterfaces/HWOCataFolder.h`, `HWOCataCore.m/src/HWOCataFolder.cpp`(CAA 무관: 판정·읽기·정렬·보고), `HWOCataImportCAA.m/src/HWOCataImportCmd.cpp`(폴더 선택, CATLib 목록, RunCategory/CheckFolder), `HWOCataSelectDlg.h/.cpp`, `CNext/.../HWOCataSelectDlg.CATNls`, `test/hwo_cata_main.cpp`(`--scan`, `--nosub`), `test/caa_stubs/mock_cmd_test.*`. 빌더(HWOCataBuilderCAA)와 수식 코어는 변경 없음.
폴더 목록은 CATLib `CATOpenDirectory / CATReadDirectory / CATCloseDirectory` [C] (System, CATLib.h). 하위 폴더 판정 = CATOpenDirectory로 열리는지 (문서화된 함수만 사용).

## 1. 구성

```
DATAL 폴더 ──► HWOCataFolder ──► HWOCataCore (C++, CAA 무관) ─┬─► 수치 Feature Plan   (all.plan)    ← Python paragon.py 와 바이트 동일
                                              └─► BuildScript (수식)  (all.build)   ← Python hwo_build.py 와 바이트 동일
BuildScript ──► HWOCataBuilderCAA (CAA) ──► 3D Part: Parameters · Formulas · Rule · Design Table
                                                     GSD 점/방향/선/원/평면/폴리라인 · 축계 · Pad/Pocket/Shaft/Groove/Loft+Close · Piping Connector
```

| 모듈 | 파일 | 내용 |
|---|---|---|
| HWOCataCore.m | HWOCataDatal.cpp | DATAL 블록 리더, Python 호환 문자열/숫자 처리 |
| | HWOCataExpr.cpp | 토크나이저, 수식 AST, 수치 평가, 축 표현(PAXI 등) 파서 |
| | HWOCataPlan.cpp | P-point·프리미티브 수치 계산, all.plan 출력 |
| | HWOCataBuild.cpp | 기호 계산(값+CATIA 수식 텍스트) → BuildScript |
| | HWOCataFolder.cpp | (v04) 폴더 읽기: 파일 종류 판정, 카탈로그·참조 Set만 로드, 카테고리 정렬, 폴더 보고 |
| | HWOCataScript.cpp | BuildScript 읽기, 수식 입력 추출, Rule 본문, 패밀리 구조 키, Design Table 시트 |
| HWOCataImportCAA.m | HWOCataBuilderCAA.cpp | BuildScript → CAA 호출 |
| | HWOCataImportCmd.cpp | 명령 2개: 부품 생성 / 점검(형상 없이 보고) — v04: Directory 선택 → 폴더 읽기 → 선택 대화상자 |
| | HWOCataSelectDlg.cpp | (v04) 패밀리·컴포넌트 선택 대화상자 |
| | HWOCataImportAddin.cpp | 툴바 "HWO Catalogue" (CATIAfrGeneralWksAddin) |
| test | hwo_cata_main.cpp | 콘솔: `hwo_cata <파일·폴더> [--scan] [--nosub] --plan --build --one <카테고리> <컴포넌트>` (v04: 폴더는 CATIA 명령과 같은 규칙) |
| | caa_stubs/check.sh | refman 시그니처 스텁으로 CAA 소스 컴파일 점검 |
| | caa_stubs/mock_test.sh | 기록용 스텁으로 빌더를 전 컴포넌트에 실행 |
| | caa_stubs/mock_cmd_test.sh | (v04) 명령 흐름: 폴더 대화상자 → 폴더 읽기 → 선택 대화상자 → 생성 / 점검 |
| tools | paragon.py, hwo_build.py, paragon_eval.js 외 | Python/JS 기준 구현과 검증 스크립트 |

## 2. CATIA에서 만들어지는 것 (부품 1개 = 카탈로그 패밀리 1개)

1. **Parameters**: `PARA1..n` (Real, mm/deg 값 · 문자 PARA는 String), `ANGL`, `DDRADIUS`, 사용 시 `IPAR1..`.
2. **Formulas**: BuildScript의 `VAR` 마다 Real 파라미터 + Formula. 예) `F1_R = (PARA5 + IPAR1) / 2`, `P1_X = DDRADIUS * tan(ANGL / 2 * 1deg)`.
   IFTRUE는 **Rule** (`if … { X = … } else { X = … }`).
3. **형상 입력 파라미터**: 점 좌표·반지름·각도 등은 새 Length/Angle/Real 파라미터 + Formula(`<이름> * 1mm`).
   GSD 요소가 이 파라미터를 직접 받음 [C]. 따라서 PARA를 바꾸면 형상이 따라감.
4. **형상**
   - `PAD` → 원(중심+축선+반지름) 또는 닫힌 폴리라인 + Pad/Pocket. 길이는 **끝 평면(방정식 평면, D = n·P + L)까지** [C 한계형 이름]. Pad 길이 오프셋은 double만 받으므로(`GetEndOffset()`는 double 반환 [C]) 평면 방식으로 길이를 파라메트릭하게 함.
   - `SHAFT` → 원/폴리라인 + 축선 + Shaft/Groove. 각도는 `GetEndAngleParm()` [C]에 Formula.
   - `LOFT` → GSD Loft(단면 2개) + Close Surface (편심 리듀서, LPYRAMID).
   - `SPHERE` → GSD Sphere(축계 Z = 축, 위도 각도) + Close Surface (구, 접시 SDSH).
5. **P-point**: 점 + 파라메트릭 축계(원점·X축 = P 방향, Y·Z는 수식으로 직교화) [C 12 파라미터 축계].
   연결코드(PCON)가 있으면 **Piping Connector** `CATIPipPartReference::CreatePort` [C] (현재 행 값으로 배치 [E]).
6. **Design Table**: 같은 수식 구조인 행 전체(SCOMPONENT 이름, PARA, ANGL, DDRADIUS) → 텍스트 시트 → `CreateDesignTable` + `AddAssociation` [C]. 크기 변경 = CATIA 기본 Design Table 대화상자.

## 3. 검증 결과 (results/v03_test_log.txt)

| 검증 | 결과 |
|---|---|
| C++ 수치 Plan vs Python | 24,381 컴포넌트 **바이트 동일** (14.9 MB) |
| C++ BuildScript vs Python | 24,381 컴포넌트 **바이트 동일** (39.2 MB, Formula 392,062개) |
| A. BuildScript 값 vs 수치 Plan | 24,381 / 24,381 일치 |
| B. Formula 텍스트를 다시 계산 | 24,381 / 24,381 일치 |
| C. 파라메트릭: PARA×1.03, 엘보·벤드 ANGL+7° 후 Formula 재계산 vs 평가기 직접 계산 | 24,142 일치 · 불일치 0 · 239는 원래 DATAL 오류 컴포넌트(토폴로지 변경으로 분류) |
| D. 패밀리 구조(한 부품 + Design Table 가능) | 131 중 121 단일 구조, 10 분리 필요(results/family_split.json) |
| CAA 스텁 컴파일 | OK (빌더 + 명령) |
| Mock 실행 (전 컴포넌트) | 실패 0 · 빌더 오류 0 · Pad 53,736 · Shaft 11,261 · Loft 1,012 · Sphere 1,164 · Close 2,176 · 축계 101,342 · Connector 54,955 · 미해결 입력 0 |

Mock은 호출 순서·파라미터 연결·개수를 확인한 것이며 CATIA 실제 동작(업데이트 성공, 형상 품질)은 확인하지 않았음.

**v04 추가 검증 (results/v04_test_log.txt)** — 시험 폴더: 하위 폴더 9개의 카탈로그 DATAL 9개 + xlsx + 일반 txt + Spec DATAL + 설계 DATAL(.datal, 2단계 하위)

| 검증 | 결과 |
|---|---|
| 폴더 판정 | 13개 파일 중 9 읽음 · 4 제외(파일 형식 / 카탈로그 아님 / Spec / 설계) — 사유 표시 [C] |
| 폴더 읽기 결과 vs Python 기준(같은 9개 파일) | Feature Plan 541 · BuildScript 541 컴포넌트 **모두 동일** (파일 순서만 상대 경로 정렬) |
| 하위 폴더 끄기 | 최상위에 카탈로그 없음 → "No AVEVA Paragon catalogue" 안내, 대화상자 없음 |
| CAA 스텁 컴파일 | OK (빌더 + 명령 + 선택 대화상자) |
| 빌더 Mock (폴더에서 만든 541개) | MOCK BUILD PASS (v03 빌더 그대로) |
| 명령 흐름 Mock | MOCK COMMAND PASS: 폴더 선택 스타일, 패밀리 9줄, 행 콤보, FLAN RTJ 생성(Pad 2 · Shaft 1 · Design Table 45행 = 데모 v04와 같은 결과), 점검 명령 합계, 빈 폴더 안내, 지난 폴더 기억 |

## 4. 빌드·실행

- RADE: `HWOCataImport.edu`를 작업공간에 추가 → mkmk. 의존 프레임워크는 IdentityCard.xml, 모듈은 Imakefile.mk (refman "include the module") [C], 시스템/Dialog 모듈명 [E].
- CATIA: 빈 3D Part 생성·활성화 → 툴바 **HWO Catalogue → AVEVA catalogue → native part** → **DATAL이 있는 폴더 선택**(하위 폴더 포함) → 선택 대화상자에서 Catalogue(패밀리)·Component 선택 → OK.
  - 미리 선택: 환경변수 `HWO_CATA_CATEGORY`, `HWO_CATA_ROW` (없으면 첫 패밀리, Component "(자동)" = 주 구조의 첫 정상 행). 시작 폴더 `HWO_CATA_DATALDIR`, 하위 폴더 끄기 `HWO_CATA_SUBDIRS=0`.
  - 작업 폴더 `HWO_CATA_WORKDIR`(없으면 `%TEMP%`): Design Table 시트, BuildScript, 보고서 저장.
  - Piping Connector를 만들려면 부품이 Piping Part여야 함(아니면 축계만 만들고 보고) [E].
- **AVEVA catalogue check**: 폴더를 고르면 형상 없이 보고만 (파일 읽음/제외 사유, 패밀리별 행·DATAL 오류·수식 구조, 합계 → `HWO_CatalogueCheck.txt`).
- 콘솔: `g++ -std=c++17 -I ProtectedInterfaces -I HWOCataCore.m/src HWOCataCore.m/src/*.cpp test/hwo_cata_main.cpp -o hwo_cata` → `hwo_cata <DATAL 폴더> --scan`

## 5. 확인 필요 항목 [E] (첫 CATIA 실행 체크리스트)

1. 팩토리 QI: `CATIGSMUseFactory`, `CATIPdgUsePrtFactory`, `CATIMf3DAxisSystemFactory`, `CATICkeRelationFactory`를 Part 컨테이너에서 얻는 방식 (v05 SFD와 같은 패턴).
2. `CatLimitMode` 헤더 이름(`CATPdgUseLimitDef.h`로 가정)과 값. 이름(catOffsetLimit, catUpToPlaneLimit)은 refman [C].
3. Pad/Shaft 프로파일로 GSD 원·폴리라인(스케치 아님) 허용 여부. 안 되면 GSD 곡선을 Sketch에 투영하는 단계 추가.
4. Part Design 피처가 팩토리 생성 시 현재 Body에 자동 삽입되는지 (안 되면 `CATIMmiUseSolidInsertion`).
5. Relation/Design Table의 `AppendElement`로 Relations 노드에 들어가는지, Formula 단위 검사(Real × 1mm = Length).
6. `CreateDirection`의 성분 타입(Real로 가정), `ModifyEndAngle` 단위(도로 가정), `CreateSphere`의 iAxis = 축계.
7. Piping Part 참조 얻기(UI 경로의 제품 오커런스 → 참조 → `CATIPipPartReference`), Connector는 수식 연동 아님.
8. Design Table `SetCurrentConfiguration(row+2)` 행 번호 규칙.
9. CATIA 함수 이름 `round`, `atan2` (카탈로그에서 드물게 사용).
10. (v04) `CATDlgFolderChooser` 대화상자에서 `GetSelection`이 선택 폴더를 돌려주는지 (아니면 `GetDirectory` 사용 — 코드에 대체 경로 있음).
11. (v04) 한글 등 비ASCII 폴더 이름: `ConvertToChar()` 경로로 `CATOpenDirectory`/`ifstream`이 열리는지 (v03 파일 경로와 같은 방식). 안 되면 `ConvertToUTF8` [C] + Windows 와이드 API로 바꿔야 함.
12. (v04) `CATDlgGridLayout` 스타일 이름과 `CATGRID_LEFT / CATGRID_4SIDES` 정렬 상수 (refman 페이지에서 확인 못 함), CATNls 키 형식.
13. (v04) `CATReadDirectory`가 끝에서 `oEndOfDir = 1`과 함께 빈 항목을 주는지 (코드는 끝 표시가 오면 항목을 쓰지 않음).

## 6. 데이터 가정 [E] (카탈로그에 없는 설계값)

ANGL = 90° 또는 표준 각도인 'Angle' PARA · DDRADIUS = 'Radius' PARA, 없으면 1.5 × PARA[2] · IPAR = 0 · `unset` = 0 · 빠진 PAXI = Y · SREVOLUTION 프로파일 x = 반경, y = 축 · knuckle 접시(256개)는 구면 캡으로 근사.
LSNOUT: PTDI < PBDI인 경우 v01은 편심을 반대 끝에 붙였음 → v02에서 수정 (PBDI 끝 기준 유지, 553줄 변경).
