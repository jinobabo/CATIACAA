# HWO Midship SFD 생성 CAA v01 (HWOMidshipGen)

작성일: 2026-12-04
기준 데모: `OUTPUT/DEMO/HWO_SFD_Midship_Parametric_Demo_v01_CATIA-UI.html`
대상: 3DEXPERIENCE R2026x **Structure Functional Design (SFD)**. 결과는 UI-active SFD 3D Part 안에 만들어집니다.

근거 표시는 다음과 같습니다.
- **[C]** 로컬 CAA 문서(`Source/win_b64.doc`)에서 확인한 내용
- **[D]** 문서에서 도출한 내용
- **[E]** 첫 실행에서 확인해야 하는 내용
- **[A]** 가정

## 1. 결과 요약

| 항목 | 내용 |
|---|---|
| 명령 | 툴바 *HWO Hull Structure* › **Midship SFD** (`HWOMidCmd`) |
| 대화상자 | 탭 4개: 주요 치수 · 구조 배치 · Scantling · 옵션. 선형 Preset, Tag를 입력하고, 실시간 요약(객체 수, Z/Wmin, NG/WARN)을 보여 줍니다. 버튼: *추정값으로 채우기*, *Scantling 자동 조정* |
| 생성 객체 | Plate System(Panel + Plate), 종통재(Stiffener), Floor·Trans. Web(Panel), Manhole(Opening), Side Frame(Stiffener), Deck Transverse(Web + Face Plate Panel) |
| 기준 형상 | 기하 세트 `HWO_MID_<tag>` 하나에 기준 평면, 빌지 원통, 웹 윤곽선을 모두 넣습니다. **SRS는 v02에서 연결합니다** (평면 생성 함수 1곳만 바꾸면 됨, 6절) |
| 계산 코어 | 데모 JS 코어를 C++14로 옮겼습니다. 데모와 **결과가 같습니다**: 259개 사례에서 숫자 1,222,536개와 메시지·CSV를 비교해 **차이 0건**입니다 (`test/results/parity_and_plan_log.txt`) |
| 생성 계획 검사 | 유효 모델 215개 전부에서 Support·Limit·Trace·Contour·Opening 위치 검사를 통과했습니다 |
| CAA 호출 검사 | refman 시그니처 stub으로 컴파일을 통과했습니다 (`test/results/stub_check_log.txt`). **RADE 빌드와 CATIA 실행은 아직 하지 않았습니다** |

### Preset별 생성 개수 (기본값)
| 선형 | Panel | 종통재 | Side Frame | Opening | 기준 평면 | 윤곽선 (점 수) |
|---|---|---|---|---|---|---|
| Bulk Carrier | 43 (종방향 23, 웹·플로어 20) | 172 | 30 | 40 | 166 | 60 (1,000) |
| Tanker | 45 (종방향 25, 웹 10, 갑판 트랜스 웹 5 + Face 5) | 227 | — | 80 | 127 | 95 (1,810) |
| Container | 47 (종방향 37, 웹 10) | 194 | — | 130 | 115 | 140 (2,780) |

## 2. 구조
```
HWOMidshipGen.edu/
  ProtectedInterfaces/  HWOMidTypes.h  HWOMidCore.h  HWOMidPlanner.h  HWOMidFiles.h
  HWOMidshipCore.m/     (순수 C++14, CAA 없음)
    src/HWOMidCore.cpp     데모 CORE 이식: AutoScant · Preset · Build · SectionProps · AutoSize · BuildPlan JSON · Scantling CSV
    src/HWOMidPlanner.cpp  모델 → CATIA 생성 계획 (평면·원통·윤곽선 / Panel·Stiffener·Opening 요청) + 실행 순서·의존성
    src/HWOMidFiles.cpp    작업 폴더 파일 (사양, 옵션, 매핑, 결과)
  HWOMidshipCAA.m/
    HWOMidBridge.*       CAA 호출 (SFD Panel / Stiffener / Opening, GSD 평면·원통·Polyline)
    HWOMidBuilderCAA.*   생성 계획 → Bridge (환경변수 스위치)
    HWOMidCmd.*          명령 + 대화상자
    HWOMidAddin.*        툴바 Add-in
  CNext/  dico · CATNls(영문/Korean) · CATRsc · 아이콘 32x32
params/   hwo_mid_options.txt · hwo_mid_section_map.csv · hwo_mid_material_map.csv
test/     parity(JS↔C++) · plan 검사 · refman stub 검사 · 결과 파일
ref/      midship_core_v01.js (데모에서 추출한 JS 코어, parity 기준)
```

## 3. 빌드 · 실행
1. `HWOMidshipGen.edu`를 RADE 작업공간에 복사한 뒤 mkmk를 실행합니다. 모듈은 `HWOMidshipCore.m`과 `HWOMidshipCAA.m`입니다. 이어서 `mkCreateRuntimeView`를 실행해 리소스(CATNls, CATRsc, 아이콘)를 복사합니다.
2. `params/`의 파일 3개를 `%HWO_MID_CONFIG%`(없으면 `%HWO_MID_WORKDIR%`, 그것도 없으면 `%TEMP%`)에 복사합니다. 그다음 **section_map의 오른쪽 열을 HWO 단면 카탈로그 이름으로** 바꿉니다.
3. SFD 3D Part를 열고 UI-active로 만든 뒤 *Midship SFD*를 실행합니다. 값을 입력하고 Apply 또는 OK를 누릅니다.
4. 수정할 때는 기존 Midship의 Panel이나 Stiffener, 또는 `HWO_MID_<tag>` 세트를 선택한 상태에서 다시 실행합니다. 같은 Tag의 객체를 지우고 새로 만듭니다.
5. 결과 파일은 `%HWO_MID_WORKDIR%\HWO_MID_<tag>_{report.txt, plan.csv, buildplan.json, scantling.csv}`에 생깁니다. buildplan.json과 scantling.csv는 데모 내보내기와 형식이 같습니다.
6. 오프라인 확인(CATIA 없이) 방법:
   - `cd test && make && ./plan_main tanker ../params/hwo_mid_options.txt out.csv`
   - 전체 검증: `./run_parity.sh` (node, python3, g++ 필요)

## 4. 데모 → CATIA 객체
| 데모 | CATIA (SFD) | 방식 |
|---|---|---|
| Grid: Frame System, LP, Deck Plane | 기준 평면 `MS_FR158`, `MS_Y8500`, `MS_Z2200` … | GSD 평면 Ax+By+Cz=D. 이름 규칙: X면 FR 번호, Y·Z면 mm 값 |
| Plate System (평판) | Panel 1개당 Plate 1장 | Support = 평판 평면. Limit = 모델 끝 X 평면 2개 + 판 양 끝 평면 2개 |
| 빌지 판 | Panel (원통 Support) | GSD 원통 (중심·반경 R·X축) + Limit Y=B/2−R, Z=R |
| 종통재 | Stiffener SurfSurf | 첫 면 = Panel DMS. 둘째 면 = Trace를 지나고 판에 수직인 평면 (평판이면 LONG/DECK 평면). Limit = 모델 끝 X 평면 |
| Floor·Trans. Web (+ Hopper/Topside Web) | Panel (Frame 평면) | 닫힌 Polyline 1개로 Limit. 두께는 Frame 면 중심 |
| Manhole·Lightening hole | Opening (3D Object) | 타원 20점 닫힌 Polyline |
| Side Frame (단일 선측) | Stiffener on 선측 Panel | 둘째 면 = Frame 평면. Limit = Hopper 상단·Topside 하단 Z 평면 |
| Deck Transverse (이중 선체, Hatch 없음) | Web Panel + Face Plate Panel | Web은 Frame 평면 Polyline. Face는 수평 판 + 평면 Limit 4개 |
| 단면 특성 (NA·I·Z, IACS S7 Wmin) | 대화상자 요약과 보고서 | CATIA 객체가 아님 (코어 계산값) |

호출 순서와 근거는 `MAPPING.md`에 정리했습니다.

## 5. 첫 실행 체크리스트 (요약, 상세는 MAPPING 4절)
E1 BuildFromUTF8 · E2 UI-active Part/IsSFDSystem · **E3 평면 Limit의 남는 쪽(Same/Invert)** · **E4 두께 방향** · **E5 Polyline 1개 Limit (웹)** · E6 단면 이름 · E7 재질 이름 · E8 빌지 원통 법선 · E9 윤곽 점 속도 · E10 종통재 Web/Flange 방향 · E11 Opening · E12 재생성 삭제.
대부분은 환경변수로 **재빌드 없이** 바꿔 볼 수 있습니다 (`HWO_MID_LIMIT_SIGN`, `HWO_MID_THROW_SIGN`, `HWO_MID_WEB_CONCAVE`, `HWO_MID_EXPLICIT_POINTS`, `HWO_MID_ROLLBACK`). 판 두께 규칙, Anchor, HP Bulb 방향은 `hwo_mid_options.txt`에서 바꿉니다.

## 6. SRS 연결 (v02 예정)
- 기준 평면은 모두 `HWOIMidBuilder::Plane()` 한 곳에서 만듭니다. `RefPlane`에는 이미 축(0 X / 1 Y / 2 Z)과 위치(mm)가 들어 있습니다.
- SRS 규칙(이름 체계, 예: `CROSS.n` / `LONG.n` / `DECK.n`, Frame 번호와 Long 번호의 기준)을 알려 주시면 다음 순서로 바꿉니다.
  1. HWOSchemeImport v01의 `LoadSrsPlanes` / `ConvertToSrs` / `FindSrsPlaneByName`으로 SRS 평면을 먼저 찾습니다.
  2. SRS 평면이 없을 때만 GSD 평면을 만듭니다.
- 경사 평면(Hopper·Topside 판 Support, 경사판 종통재 Trace)은 SRS에 없으므로 계속 GSD 평면으로 만듭니다.

## 7. 한계
- Scantling은 데모와 같은 **가정값**이며, 선급 계산이 아닙니다. 굽힘응력, 좌굴, 피로는 계산하지 않습니다.
- Slot, Collar, Endcut, Bracket, Seam, Camber, Sheer, Bilge keel은 만들지 않습니다. 데모 범위와 같습니다.
- 판과 판은 서로를 Limit으로 쓰지 않고 몰드선 끝 평면으로 자릅니다. 그래서 SFD 연결 정보(판↔판 Limit)는 없습니다. v02에서 "인접 Panel을 Limit으로" 옵션을 추가할 수 있습니다.
- 모델 범위는 데모와 같이 Midship 중심 Web Frame nWeb개 구간입니다.
