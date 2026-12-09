# HWOMidshipGen CAA v02.3-R2026x — Midship SFD 파라메트릭 생성 (2026-12-09)

## v02.3 (v02.2 실행 결과 반영, 2026-12-09 13:47)
**v02.2 실행 결과**: 빌지 1/4 원호는 정상적으로 생성됐습니다.

**문제**: Hopper(빌지) 부위의 Web에 구멍이 하나도 없었습니다. 실제 Hopper Web에는 경사판에 평행한 큰 Lightening hole이 있어야 합니다(사용자 도면).
- 원인: 데모 코어는 이중저 Bay와 이중 선측에만 Manhole을 만듭니다. Hopper와 Topside 탱크 영역의 구멍은 처음부터 없었습니다.

**수정 (플래너, `tankHoles=1`, 기본값 켜짐)**: Hopper·Topside 탱크 영역마다 **모서리가 둥근 삼각형 Lightening hole(LH)**을 Opening으로 추가합니다.
- **구멍 모양**: 경계 부재선마다 여유 m(가장 깊은 종통재 높이 + 0.25 m, 최소 0.6 m)만큼 안쪽으로 들어온 반평면들을 교차해서 만듭니다.
  - Lower hopper: Hopper 경사판 아래, 선측(이중 선측이면 내측판) 안쪽, Hopper 시작점 바깥쪽, 선저판 위, 빌지 원 안쪽
  - Topside: 경사판 위, 갑판 아래, 선측 안쪽, 해치 측면 바깥쪽
- **모서리**: R ≤ 0.5 m로 둥글게 처리합니다. 면적이 0.6 m² 미만이거나 폭이 0.6 m 미만이면 만들지 않습니다.
- **이름**: `<Web>_LH01`, `_LH02` …
- **계산 코어**: 데모 코어는 바꾸지 않았습니다. 그래서 parity 결과가 그대로이며, 단면 계산값(Web 면적 등)에도 이 구멍은 반영되지 않습니다.
- **끄는 방법**: `hwo_mid_options.txt`에서 `tankHoles=0`으로 바꾸면 데모와 같은 동작으로 돌아갑니다.
- **검증**:
  - 전체 모델 215개 통과. LH 1,960개(154개 모델)
  - 새 검사 항목: Opening이 Web 윤곽과 교차하지 않음, 같은 Web의 Opening끼리 겹치지 않음, LH가 모든 종통재(Web 높이 + 100 mm)와 떨어져 있음
  - parity 차이 0건, ASan/UBSan 0건, stub 컴파일 OK
  - 그림: `test/results/HWOMidshipGen_v02.3_web_holes.png`
- **Preset별 개수**: Bulk carrier 20개(Hopper와 Topside, 각 Web Frame P/S), Tanker 10개(Hopper), Container 0개(Hopper 없음)


## v02.2 (v02.1 첫 CATIA 실행 결과 반영, 2026-12-09 13:10, Tanker)
**실행 결과**: 기준 평면 127개, Sketch 95개, Panel 45개, Opening 80개는 모두 성공했습니다. 종통재 225개는 단면 이름 때문에 실패했습니다(4절 참고). 두께 방향 경고가 16건 있었습니다.

**문제: 빌지 판이 1/4로 잘리지 않고 원통 전체로 생성됨**
- **원인**: Panel의 Support가 **원통 전체**였습니다. 이것을 원통 축을 지나는 두 평면(`MS_Y19400`, `MS_Z2600`)으로 자르도록 Limit를 줬는데, SFD가 이 두 Limit로 원통을 자르지 못했습니다. 축을 지나는 평면은 닫힌 원통면을 두 직선에서 만나기만 하므로 영역이 나뉘지 않은 것으로 [D] 판단합니다.
- **수정**: Support를 **1/4 원호면** 자체로 바꿨습니다.
  1. 빌지 중심(X)에 GSD 평면을 만듭니다.
  2. 그 평면 위에 Sketch를 만들고, 원호를 그립니다(`CATISktUse2DWFFactory::CreateCircle(center, r, start, end)` [C], 라디안).
  3. 이 Sketch를 X 방향으로 Extrude합니다(`CATIGSMUseFactory::CreateExtrude` [C]).
- **Limit**: 빌지 Panel의 Limit는 앞뒤 Frame 평면 2개만 남겼습니다. Y/Z 평면은 원호면의 가장자리에만 닿으므로 보내지 않습니다.
- **원호 범위**: 플래너가 원호 각도를 지정합니다(`RefCylinder.a0Deg/a1Deg`). Port는 −90→0°, Starboard는 180→270°입니다.
- **Sketch 축 처리**: CATIA가 Sketch의 H/V 축을 어떻게 잡든(회전·반전 포함) 같은 원호가 나오도록 계산합니다.
- **검증 추가**:
  - 계획 검사: 원호 양 끝점 = 판 끝점, 원호 중간점 = 판 중간점, 원호 = 90°. 215/215 통과했고, 각도를 일부러 틀리게 넣으면 실패하는 것도 확인했습니다.
  - Sketch 축 무작위 4,000개 매핑 검사: 실패 0건(`test/arc_mapping_test.py`).
  - stub 컴파일 통과, parity 차이 0건.
- **v02.1 방식으로 되돌리기**: `HWO_MID_BILGE=cylinder`
- **다음에 확인할 점 [E]**: Extrude 방향이 + 쪽만이어도 len1/len2를 같은 값으로 주므로 범위는 맞습니다. 빌지 판 두께 방향은 아직 확인하지 않았습니다(두께 방향 경고 16건과 함께 E4로 확인).


## v02.1 (v02 첫 RADE 빌드 결과, 2026-12-09 11:42)
- **v02 빌드 결과**: 8개 소스 가운데 7개가 컴파일에 성공했습니다(Addin, Bridge, BuilderCAA, Core, Planner, Files, 라이선스). `HWOMidCmd.cpp`만 `CATGRID_LEFT` / `CATGRID_4SIDES` 미선언 오류(C2065) 때문에 실패했고, 그래서 DLL이 생기지 않아 Action Bar에 아이콘이 나타나지 않았습니다.
- **수정**: `#include "CATDlgGridConstraints.h"`를 추가했습니다(OCX 명령에서 빌드된 것과 같은 include). `CATString.h`도 명시적으로 include했습니다.
- **스텁 검사 보완**: 스텁에서 `CATGRID_*`는 이제 `CATDlgGridConstraints.h`를 통해서만 정의됩니다. 그래서 include가 빠지면 클라우드 검사에서도 오류가 납니다(include를 빼고 오류가 나는 것, 넣고 통과하는 것을 모두 확인했습니다).
- **그 밖의 내용**: v02와 같습니다(코어 변경 없음 → parity와 계획 검사 결과도 같음). 빌드는 `Build_HWOMidshipGen_v02.3.bat`로 합니다.


기준 데모: `OUTPUT/DEMO/HWO_SFD_Midship_Parametric_Demo_v01_CATIA-UI.html`
대상: 3DEXPERIENCE R2026x **Structure Functional Design (SFD)**, UI-active SFD 3D Part

근거 표시는 다음과 같습니다.
- **[C]** 로컬 CAA 문서(`Source\win_b64.doc`)에서 확인한 내용
- **[R]** 같은 호출을 쓴 다른 HWO 패키지(OCX v02.1~v05, SchemeImport v02.3)를 R2026x에서 실제로 빌드하거나 실행해 확인한 내용
- **[E]** 첫 실행에서 확인해야 하는 내용

## 0. 왜 v02인가
v01(2026-12-04)은 데모 계산 코어를 C++로 옮겨 결과가 데모와 같다는 것까지 확인했습니다. 하지만 **RADE 빌드는 한 번도 하지 않았습니다.** 게다가 12-08 OCX 빌드에서 실패한 옛 구조(`.edu`, `<Framework>` IdentityCard, 코어 DLL 분리)를 쓰고 있었습니다.

v02는 이 코드를 **실제로 빌드·실행에 성공한 R2026x 구조**(HWOSchemeImport v02.3 / HWOOcxImport v05)로 옮겼습니다. 그리고 두 패키지의 CATIA 실행에서 확인된 수정을 모두 반영했습니다. 계산 코어와 생성 계획은 v01과 같습니다.

| 항목 | v01 | v02 (근거) |
|---|---|---|
| 프레임워크 | `HWOMidshipGen.edu` + 코어 DLL 따로 | `HWOMidshipGen`. 코어를 `HWOMidshipCAA.m` 한 DLL에 합쳤습니다 (export 선언이 없어 따로 두면 링크 실패) [R] |
| IdentityCard | `<Framework>` | `codeFramework` [R] |
| dico·메시지·아이콘 | `CNext/` | 런타임 데이터 모듈 `HWOMidshipGenRsc.m` (+ CATIWorkbenchAddin 줄) [R] |
| Add-in | MacDeclareHeader + 툴바 | DataExtension + CATCreateCommandHeader + Action Bar 고정 섹션 **HWO Midship** [R] |
| 명령 클래스 | CATImplementClass 없음 (링크 오류) | 추가 [R] |
| 목록 헤더 | `CATListOfCATIMmiMechanicalFeature.h` (없는 헤더) | `CATLISTV_CATIMmiMechanicalFeature.h` [R] |
| LINK_WITH | refman 프레임워크 이름 | 빌드된 모듈 목록 + CATSketcherUseItf, `/utf-8 /wd4828 /DNOMINMAX`, 소스 BOM [R] |
| 대화상자 글자 | CATNls에만 있음 | **코드에서 SetTitle로 지정**합니다. OCX 실행에서 CATNls가 적용되지 않아 위젯 이름이 그대로 보였기 때문입니다 [R] |
| 판 두께 방향 | Unknown이어도 SetThrowOrientation 호출 | 방향이 있을 때만 호출하고, 실패하면 경고만 남깁니다 (Unknown이면 항상 실패) [R] |
| 웹·플로어 윤곽, Manhole 윤곽 | GSD 닫힌 Polyline | **Frame 평면 위 Sketch**를 씁니다 (OCX에서 Panel 경계로 성공) [R]. Polyline은 옵션으로 남겼습니다 |
| Opening | 3D Object + 1-인자 SetIntersectingElement | OutputProfile을 먼저 쓰고 실패하면 3D Object(3-인자)로 넘어갑니다. ExtrusionMode는 Normal입니다. 실패한 Opening은 RemoveOpening으로 지웁니다 (OCX v05) |
| 보강재 | 단계 하나라도 실패하면 E_FAIL | 실패 **단계 이름을 표시**합니다. Unknown 방향은 보내지 않습니다. Anchor·각도·방향·재질 실패는 경고로만 처리합니다. 실패한 보강재는 삭제합니다 [R] |
| 실패한 Panel | 반쯤 만든 채 남음 | 그 Panel이 만든 객체를 되돌립니다 (`HWO_MID_KEEP_FAILED=1`이면 남김) |
| 결과 보고 | 개수만 | 실패 단계별·경고별 **개수**, 적용된 스위치를 함께 보여 줍니다 |
| 빌드 bat | — | 이전 DLL을 먼저 지웁니다. DLL이 생기지 않으면 `[ERROR] BUILD FAILED`를 냅니다 |

## 1. 기능 (v01과 같음)
- **명령**: Action Bar *HWO Midship* › **Midship SFD**
- **대화상자 탭**: 주요 치수 · 구조 배치 · Scantling · 옵션
  - 선형 Preset과 Tag를 입력합니다.
  - 실시간 요약(객체 수, Z/Wmin, NG/WARN)을 보여 줍니다.
  - 버튼: *추정값으로 채우기*, *Scantling 자동 조정*
- **생성 객체**: Plate System(Panel + Plate), 종통재, Floor·Trans. Web, Manhole(Opening), Side Frame, Deck Transverse(Web + Face Plate)
- **기준 형상**: 기하 세트 `HWO_MID_<tag>` 하나에 기준 평면, 빌지 원통, 윤곽 Sketch를 넣습니다.
- **수정(재생성)**: 기존 Midship 객체를 선택한 상태에서 명령을 실행합니다. 같은 Tag의 객체를 지우고 다시 만듭니다.

| 선형 (기본값) | Panel | 종통재 | Side Frame | Opening | 기준 평면 | 윤곽 Sketch |
|---|---|---|---|---|---|---|
| Bulk Carrier | 43 | 172 | 30 | 40 | 166 | 60 |
| Tanker | 45 | 227 | — | 80 | 127 | 95 |
| Container | 47 | 194 | — | 130 | 115 | 140 |

## 2. 검증 (클라우드, 2026-12-09)
- **C++ 코어 ↔ 데모 JS 코어**: 259개 사례, 숫자 1,222,536개를 비교했고 **차이 0건**입니다 (`test/results/parity_and_plan_log.txt`).
- **생성 계획 기하 검사**: 유효 모델 **215/215 통과**, NG 모델 44개입니다 (`plan_check_all_cases.txt`).
  - v02 추가 검사: 모든 윤곽에 Sketch 평면이 있는지, 윤곽 점이 그 평면 위에 있는지, 그 평면이 Panel Support와 같은지 확인합니다.
- **ASan/UBSan**: 오류 0건입니다 (`sanitizer_log.txt`).
- **refman 스텁 컴파일**: bridge, builder, command 모두 통과했습니다. v02에서 새로 쓴 CAA 호출(Sketch, OutputProfile, RemoveOpening, BasicInsertion)은 OCX v05와 **같은 형태**이며, OCX v05는 RADE 빌드에 성공했습니다.
- **아직 하지 않은 것**: 이 패키지의 RADE 빌드와 CATIA 실행

## 3. 빌드 · 실행
1. **설정 폴더**: `C:\Claude\OUTPUT\TECHNICAL\HWOMidshipGen_params`에 파일 3개가 있습니다.
2. **빌드**: CATIA를 종료하고 `Build_HWOMidshipGen_v02.3.bat`를 실행합니다. 로그 끝에 `[OK] HWOMidshipCAA.dll`이 나오면 성공입니다.
3. **CATIA 실행**: 처음 한 번은 `Run_CATIA_HWO_R2026x_Midship.bat rtv`로 실행합니다.
   1. SFD 3D Part를 열고 활성화합니다.
   2. Action Bar **HWO Midship** › **Midship SFD**를 누릅니다.
4. **권장 첫 시험** (작게 시작):
   1. Bulk Carrier를 고르고 *옵션* 탭에서 **종통재·Opening·사이드 프레임을 끈 채** Apply합니다. Plate System과 Web만 만들어집니다.
   2. 결과가 맞으면 Opening을 켭니다.
   3. 그다음 종통재를 켭니다. 단, 단면 이름을 먼저 맞춰야 합니다 (4절).
5. **결과 파일**: `C:\Claude\OUTPUT\ANALYSIS\Midship_Run\HWO_MID_<tag>_{report.txt, plan.csv, buildplan.json, scantling.csv}`

## 4. 확인된 선행 조건 — 단면 이름 (중요)
SchemeImport v02.3 실행(232-TT1A)에서 `FB150x12` 같은 단면 이름은 **이 환경의 Structure 단면 카탈로그에 없었습니다.** 그래서 보강재 30개가 전부 `SetSectionName`에서 실패했습니다.

Midship 데모 단면(`FB150x12`, `HP200x10`~`HP430x17`, `T350x11+125x16`~`T700x13+200x25`)도 같은 이유로 실패할 가능성이 높습니다.
- `hwo_mid_section_map.csv`의 오른쪽 열을 **이 환경에 실제로 있는 단면 이름**으로 바꿔 주세요.
- 바꾸지 않으면 Panel·Web·Opening은 만들어지고, 보강재만 실패합니다. 이 경우 보고서에 `stiffener at SetSectionName(<이름>) xN`이 표시됩니다.
- 재질도 같은 방식으로 `hwo_mid_material_map.csv`에서 맞춥니다. 재질은 실패해도 경고로만 남고 객체는 만들어집니다.

## 5. 첫 실행 체크리스트와 스위치 (재빌드 없이 `Run_..._Midship.bat`에서 `rem`을 지우면 적용)
| # | 확인 | 증상 | 스위치 |
|---|---|---|---|
| E2 | UI-active Part / IsSFDSystem | 시작 메시지 | SFD 3D Part를 활성화 |
| E3 | 평면 Limit의 남는 쪽 | 판이 모델 밖으로 남음 | `HWO_MID_LIMIT_SIGN=-1` (0 = Unknown) |
| E4 | 두께 방향 | 두께가 보강재 쪽으로 붙음 | `HWO_MID_THROW_SIGN=-1` (0 = 보내지 않음) |
| E5 | 웹 윤곽 Limit | 웹 Panel `PlatesMngt::Run` 실패 | `HWO_MID_WEB_CONCAVE=1`, 그래도 실패하면 `HWO_MID_CONTOUR=polyline` |
| E6/E7 | 단면·재질 이름 | `SetSectionName(...)` / 재질 경고 | 4절의 map 파일 |
| E8 | 빌지 원호면 | `bilge arc surface at ...` 실패 | `HWO_MID_BILGE=cylinder` (v02.1 원통 방식) |
| E10 | 종통재 Web/Flange 방향 | 방향이 반대 | 경고 확인 후 `hwo_mid_options.txt`의 `hpFlange` |
| E11 | Opening | `opening at ...` | `HWO_MID_OPENING_MODE=2` (3D Object만) |
| E12 | 재생성 삭제 | 이전 객체가 남음 | 보고서의 `Deleted` 개수 |
| — | 실패한 Panel을 직접 보고 싶을 때 | — | `HWO_MID_KEEP_FAILED=1` |

빌드 로그나 결과 보고서(특히 *Failure steps* 부분)를 주시면 그 내용으로 v03을 만듭니다.

## 6. 구조
```
HWOMidshipGen/
  IdentityCard/IdentityCard.xml          codeFramework (SchemeImport v02.3과 같은 prerequisite)
  ProtectedInterfaces/  HWOMidTypes.h HWOMidCore.h HWOMidPlanner.h HWOMidFiles.h
  HWOMidshipCAA.m/      Imakefile.mk (SHARED LIBRARY, LINK_WITH = 빌드된 모듈 목록)
    src/  HWOMidCore.cpp HWOMidPlanner.cpp HWOMidFiles.cpp   (순수 C++14 코어, v01과 같음 + Contour.plane)
          HWOMidBridge.cpp HWOMidBuilderCAA.cpp HWOMidCmd.cpp HWOMidAddin.cpp   (CAA)
  HWOMidshipGenRsc.m/   dico · CATNls · CATRsc · 아이콘
params/  test/ (parity, plan_all, stub check, results)  ref/ (데모 JS 코어)  MAPPING_v01.md (객체 매핑, v01 그대로 유효)
```

## 7. 한계 (v01과 같음)
- Scantling은 데모와 같은 가정값이며, 선급 계산이 아닙니다.
- Slot, Collar, Endcut, Bracket, Seam은 만들지 않습니다.
- SRS 연결은 아직 없습니다 (규칙을 받으면 `HWOMidBuilderCAA::Plane()` 한 곳에 연결합니다).
- 판과 판은 서로를 Limit으로 쓰지 않습니다 (몰드선 끝 평면 Limit).
