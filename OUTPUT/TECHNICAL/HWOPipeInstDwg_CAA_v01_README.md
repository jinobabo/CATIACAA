# HWOPipeInstDwg v01 — 배관 설치도 자동화 CAA (3DEXPERIENCE R2026x)

작성: 2026-11-09
입력 모델: 3DX Native Piping (Piping Design 앱에서 만든 모델, 또는 HWOPipeNative로 변환한 모델)
표기: **[C]** R2026x refman 시그니처·Use Case 원문으로 확인 · **[D]** 문서에서 도출 · **[E]** 추정이므로 RADE 빌드와 CATIA 실행으로 확인 필요 · **[G]** 공개 API 없음

## 1. HWO 요구사항과 구현 범위

| HWO 요구 (Source/의장/SIL/Req from HWO/의장) | v01 구현 | 비고 |
|---|---|---|
| 배관 설치도 **View 생성** | Rule의 [View]마다 Generative Front View를 만들고 Area Box로 Clipping | P(Plan)/S(Section)/E(Elevation), Look·Up 지정 가능 |
| **Area Volume + 단면·방향 지정** ("3D 모델 기반 설치도 생성 자동화" 1) | `Box=`(xmin..zmax)와 `Type`/`Look`/`Up` | Area 안의 Item만 라벨·치수 대상 |
| **라벨** (Label/Symbol 다이얼로그 항목) | Text 크기·Offset·Italic, Box/Under/Leader, 방향 H/V/Flow, Spool Label 필드(System·SystemNo·Serial·Insul·Spec·Size·PosNo·Module), Deck Height(Top/Btm·Center·None), Support·Valve No(PostFix)·Gasket Type, Selection(Window/Digitize) | 필드 결합 `SYSTEM+SYSNO` → `PY104-17-15A` |
| **심볼** | Plan: Pipe UP/DN Section Mark(원+X/사선 + UP/DN). Section/Elevation: 관 단면(원+십자). Insulation Mark(삼각 Frame), Slop Mark(1/xx + 하향 화살표, 각도·DN 조건) | Ditto 생성 API가 없어 Frame Text·2D 요소로 그림 [G] |
| **Position Ruler** | FR 눈금선 + 이름 (X축이 시트에 놓이는 뷰) | SRS 또는 Rule `Plane=` |
| **설치 치수 가로/세로** ("Auto. Dimension", "설치도 생성" 2) | 배관 노드·관 단면·Support·Valve·장비 위치 → 가장 가까운 FR/LONG/DECK 기준면에서의 Distance 치수 | Area 안의 기준면 우선, `MinGap` 이내 점은 병합, 기준면 위의 점은 생략 |

v01에 포함하지 않은 것 (다음 버전 후보)
- 선실 내부 기준(Panel부터 장비, 장비 간 간격 치수): 현재는 SRS 기준면만 씁니다.
- Bulkhead·Stiffener 실형상을 기준으로 한 치수: 구조 모델의 면 인식이 필요합니다.
- 연속 치수(Dim System), 도곽·Title, 여러 Sheet 자동 배치.

## 2. 구성

```
HWOPipeInstDwg.edu/
├─ ProtectedInterfaces/HWOPidModel.h     Model / Rule / Plan 정의와 API (C++11, CAA 없음)
├─ HWOPidCore.m/src/
│   ├─ HWOPidIO.cpp       Rule(.hidr) 읽기, Model 덤프(.hmod) 읽기·쓰기
│   ├─ HWOPidPlanner.cpp  투영, Area Clipping, 라벨 문안·배치(겹침 회피), UP/DN·단면·Slope·Insul, 치수·Ruler 계획
│   └─ HWOPidSvg.cpp      뷰별 SVG 미리보기 (시트 mm)
├─ HWOPidCAA.m/
│   ├─ src/HWOPidExtractor.cpp  도면 → Seed View(3D 링크·Root Occurrence) → Piping Item 추출, SRS 기준면
│   ├─ src/HWOPidWriter.cpp     Plan → Front View + Clipping Box, Text(Frame·Leader), 2D 선·원, Distance 치수
│   ├─ src/HWOPidCmd.cpp        명령 2개: Pipe install drawing / Install drawing preview
│   └─ src/HWOPidAddin.cpp      툴바 "HWO Pipe Install Drawing"
├─ rules/HWO_PipeInstall_Default.hidr   기본 Rule (HWO 다이얼로그 항목과 같은 키)
├─ test/hwo_pid_check.cpp               오프라인 실행·단위 점검 (CATIA 없이)
├─ test/sample_er_block.hmod            합성 샘플 모델 (HWO 데이터 아님)
├─ test/caa_stubs/                      refman 시그니처 스텁 + check.sh (구문 점검)
└─ CNext/, IdentityCard/                dico, CATNls, 선행 Framework
results/  selftest_log.txt, sample_summary.txt, HWO_PID_plan.csv, HWO_PID_view1~3.svg/.png
```

처리 흐름

```
CATIA 도면(Drafting) ─ Seed Front View ─► Extractor ─► Model(.hmod 덤프) ─┐
                                SRS ─► Grid(FR/LONG/DECK) ─────────────┼─► Core Build(Rule) ─► Plan ─► Writer ─► 도면
                                         Rule(.hidr) ─────────────────┘                       └─► CSV / SVG 미리보기
```

## 3. 사용법

1. RADE 작업공간에 `HWOPipeInstDwg.edu`를 추가하고 mkmk로 빌드합니다. Imakefile의 [E] 모듈명은 refman 페이지 하단의 "include the module" 문구와 대조해 주세요.
2. CATIA에서 설치도 Drawing을 만들고, 배관 Product에서 **Front View를 하나** 만듭니다. 이 뷰가 Seed(3D 링크)이며, 새 뷰는 같은 링크로 만들어집니다.
3. `rules/HWO_PipeInstall_Default.hidr`를 복사해 [View]의 Box·Scale·SheetPos, [AttrMap]의 속성 이름, [Grid]를 프로젝트에 맞게 고칩니다.
4. 툴바 **HWO Pipe Install Drawing**에서 실행합니다.
   - **Install drawing preview**: 도면을 바꾸지 않고 `HWO_PID_WORKDIR`(기본 %TEMP%)에 `HWO_PID_model.hmod`, `HWO_PID_plan.csv`, `HWO_PID_viewN.svg`, `HWO_PID_Report.txt`를 씁니다. 먼저 이것으로 확인하는 것을 권장합니다.
   - **Pipe install drawing**: 활성 Sheet에 뷰, 라벨, 심볼, 치수, Ruler를 만듭니다.
5. Rule 조정은 CATIA 없이 할 수 있습니다: `hwo_pid_check HWO_PID_model.hmod my.hidr outdir` 로 SVG를 다시 만들어 보면서 고칩니다.

오프라인 빌드
```
g++ -std=c++11 -I ProtectedInterfaces HWOPidCore.m/src/*.cpp test/hwo_pid_check.cpp -o hwo_pid_check
hwo_pid_check --selftest
hwo_pid_check test/sample_er_block.hmod rules/HWO_PipeInstall_Default.hidr .
```

## 4. 주요 규칙 (Derived)

- 투영: N = −Look(보는 사람 쪽), V = Up을 N에 직교화, U = V×N. 투영면 원점 = Area 중심 = 시트의 `SheetPos`.
- 라벨: Item마다 투영 길이가 가장 긴 구간(뷰 방향과 거의 평행한 구간 제외) 중앙에 둡니다. 후보 위치(양쪽 1~5단, 중앙·±0.6폭)를 순서대로 시험해 다른 글자상자·배관과 겹치지 않는 첫 위치를 씁니다. 모두 겹치면 첫 위치에 두고 Report NOTES에 남깁니다.
- UP/DN (Plan): 수직 구간이 Area 윗면 밖으로 나가면 UP, 아랫면 밖으로 나가면 DN. Area 안에서 끝나는 수직 구간은 NOTES에 남깁니다.
- Deck Height: Center = 관 중심 − 아래 Deck, Top/Btm = 관 바닥(BOP) − 아래 Deck. Deck은 Grid의 Z 기준면 중 가장 가까운 아래 것이고, 없으면 `DeckHgt`를 씁니다.
- Slope: 수평면과 이루는 각이 `SlopChkAngle` 이상 45° 미만이고 DN이 범위 안이면 `SLOP 1/n` (n = 1/tan θ 반올림).
- 치수: 실제 노드만 씁니다. Area 경계에서 잘린 점은 제외하고, 관 단면·수직관은 투영점을 씁니다. 측정 축이 시트 가로면 H, 세로면 V입니다.

## 5. 검증 결과 (`results/`)

| 검증 | 결과 |
|---|---|
| Core 단위 점검 `--selftest` | 19항목 **OK**: 축 직교(P/S/E), Plan·Section 투영, 라벨 결합, UP 1·DN 1, Slope 1/16, 라벨 2, Ruler 2, H/V 치수, 기준면 값 |
| 샘플 모델 (12 Item, 기준면 37) | Plan: 라벨 5, Support 3, Valve 2, Gasket 1, 장비 1, UP 2, DN 1, Slope 1, Insul 2, 치수 H11·V5, Ruler 12. Section: 관 단면 6, 라벨 5, 치수 H5·V4. Elevation: 라벨 2, 치수 H3·V1, Ruler 12 |
| CAA 계층 구문 점검 (`test/caa_stubs/check.sh`) | **STUB CHECK OK** (Extractor + Writer + Cmd, 경고 0) |

스텁 점검은 문서에 있는 메서드를 문서의 인자 타입으로 부르는지만 확인합니다. RADE 빌드와 CATIA에서의 실제 동작은 확인하지 않았습니다. 샘플 모델은 합성 데이터이며 HWO 실데이터가 아닙니다.

## 6. 첫 CATIA 실행 체크리스트 [E]

1. **좌표 단위**: Preview로 만든 CSV의 라벨 좌표와 CATIA 도면 위치를 비교합니다. 라벨이 뷰 밖으로 축척만큼 벗어나면 `[Project] ViewCoordScaled=1`로 바꿉니다.
2. **Clipping Box 4점 의미**: v01은 (min, +X 모서리, +Y 모서리, +Z 모서리)로 넘깁니다. 범위가 틀리면 `HWOPidWriter.cpp`의 `AddClippingBox` 인자를 조정합니다.
3. **CreateFrontView의 CATBoolean 두 개**: v01은 둘 다 FALSE로 넘기고 이후 `Update`를 호출합니다. `(DftGenUpdate)0` 값도 확인이 필요합니다.
4. **각도 단위**: 라벨이 엉뚱한 각도로 돌면 환경변수 `HWO_PID_ANGLE_DEG=1`을 설정합니다.
5. **Text 위치 기준점**: v01은 bottom-left를 가정해 중심을 보정합니다.
6. **속성 이름**: `[AttrMap]`의 V_LineID 등은 가정값입니다. Preview Report의 "pipes without line attributes" 경고로 확인합니다.
7. **SRS 이름**: `CROSS.n / LONG.n / DECK.n`(기존 SFD Deep Index 기준)과 변환 함수 입력 형식을 확인합니다. 안 되면 `[Grid] Source=Rule`과 `Plane=` 목록으로 대신합니다.
8. **노드 좌표**: `GetCoordinateofNode(list, NULL)`이 Reference 좌표라고 가정하고 Occurrence 경로 변환을 적용했습니다. 이미 절대 좌표라면 변환이 두 번 적용됩니다. Preview SVG에서 배관 위치로 확인합니다.
9. **Leader**: `AddLeader(0, …, FULLCIRCLE)`의 앵커 인덱스와 심볼 값을 확인합니다.
10. **2D 요소**: `CreateLine/CreatePoint/CreateCircle` 반환 타입(스텁은 CATBaseUnknown_var)과 Dimension Reference가 되는지 확인합니다.

## 7. 관련 자료

- 요구사항 Deep Index: `MD/DEEP_INDEX/HWO_PIPE_INSTALL_DWG_REQ.md`
- API Deep Index: `MD/DEEP_INDEX/CAA_DRAFTING_PIPING_R2026x.md`
- 같은 패턴의 이전 패키지: `HWOPipeNative_CAA_v01` (Native Piping 생성), `HWOSfdImport_CAA_v05.1`
