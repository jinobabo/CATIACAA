# HWO 파라메트릭 철계단 v01 — 높이·폭·각도로 SFD 계단 생성/재생성 (CAA)

작성 2026-11-02
- 기준 모델: AVEVA `152UM-FTIL301-P-11A` (제공자료\poc_20250306\01.의장SpecCata\outf\stru\rvm, ATT·RVM)
- 대상: 3DEXPERIENCE R2026x **SFD(Structure Functional Design) Member / Panel**
- 방식: **CAA 명령 + 재생성**. 값을 바꾸고 OK를 누르면 같은 Tag의 이전 계단을 지우고 다시 만듭니다.
- CAA 근거: 로컬 CAA Encyclopedia `Source\win_b64.doc` (Use Case + refman). 태그 **[C]** 문서 확인 · **[D]** 도출 · **[E]** 첫 실행에서 확인 필요

## 1. 결과 요약
| 항목 | 내용 |
|---|---|
| 입력 | 높이 H, 폭 W, 각도 θ, 단 규칙(최대 단 높이), 배치(상단 기준점 X/Y/Z, 내려가는 방향), 옵션 4개 |
| 생성 (기본값) | Member 30개(Stringer 2, 상부 연장 2, 하부 받침 2, 난간 Rail 10, 중간 Rail 2, 기둥 12) · Panel 61개(디딤판 18, Lip 36, Landing 1, 끝판 4, 브래킷 2) |
| 기준 형상 | 점 52개 · 평면 109개 (중복 제거, `<tag>_REF` 세트) |
| 원본 재현 | 원본 단 규칙(RMODE=1)으로 **모든 부재가 0.002 mm 이내** 일치 (`test/results/parity_summary.txt`) |
| CAA 호출 검사 | refman 시그니처 stub에 대해 컴파일 통과 (`test/caa_refman_stubs/check.sh`). **RADE 빌드·CATIA 실행 전** |

## 2. 원본 분석 (ATT 기준)
| 구성 | AVEVA | 값 |
|---|---|---|
| Stringer | SCTN × 2, `SCC125X50X3.2X20.SS400` | Y 6010 / 6610 (간격 600), 상단 (-33790, 13922.956) → 하단 (-36767.344, 9670.869), **55°**, 길이 5,190.8 |
| 상·하부 | SCTN 상부 수평 80, 하부 수직 140, 6T 끝판 4장 | 하부 바닥 Z 9491.456, 상부 Landing Z 13810.456 → **H = 4,319.0** |
| 디딤판 | 2.3T 절곡판: 상판 600×180 + 앞·뒤 Lip 30 | 18단, 상단부터 229.42 간격 (맨 아래 단만 189.4) |
| 난간 | ERW-SPP-20A: 상부 Rail(GENSEC, 굽힘 3) + 중간 Rail + 기둥 6×2 | Rail Y = Stringer 바깥 25, 기둥 = Stringer 선에 수직 450, 간격 800 |
| 중간 지지 | SEA75X6 앵글 2개 (BANG −35) + 8T 삼각 브래킷 2장 | Stringer 길이의 65.4% 위치, 선 아래 206.9, 오른쪽 Stringer 밖 720까지 |
| 제외 | 6T 경사 Cleat 12장, 1.6T 측판·하부판 4장 | v01 범위 밖 (8절) |

## 3. 파라미터와 규칙
**주 파라미터 (대화상자)**
| 이름 | 기본값 | 정의 |
|---|---|---|
| Tag | 152UM-FTIL301 | 계단 ID. 모든 객체 이름 앞에 붙고, 재생성 때 이 Tag로 이전 계단을 찾습니다 |
| H | 4,319 mm | 하부 바닥 → 상부 Landing 면 |
| W | 600 mm | Stringer Web 사이 = 디딤판 길이 |
| θ | 55° | Stringer 경사 (허용 30~75°, 45~65° 밖이면 경고) |
| 단 규칙 | 단 높이 기준 | **단수 n = ⌈H / 최대 단 높이⌉, 단 높이 = H / n, 단 너비 = 단 높이 / tan θ** (선택하신 규칙). "상단부터 고정 간격"(원본 방식)도 선택 가능 |
| 최대 단 높이 | 230 mm | 기본값에서 19단 × 227.3 mm, 디딤판 18장 |
| 배치 | (-33790, 6010, 13922.956), −X | 왼쪽 Stringer 상단 끝. 높이를 바꾸면 **상단은 고정, 하부 바닥이 내려갑니다** |
| 옵션 | 모두 켬 | 난간 / 상·하부 연결부 / 중간 지지대 / 디딤판 Lip |

**파생 규칙 (모두 원본에서 측정)**
- Stringer 하단 = 바닥 + 179.4, 길이 L = (상단 Z − 하단 Z) / sin θ
- 디딤판: Stringer 선과 만나는 점 기준 앞 30(Nosing), 뒤 150 → 깊이 180. Lip은 판 두께만큼 아래에서 30
- 난간: **수직 높이 784.6 유지** (기둥 길이 = 784.6 × cos θ). 기둥은 하단에서 799 지점부터 800 간격. 상부 Rail은 하부 수직 다리 → 경사 → 상단 꺾임 → Landing 위 1,169 → 수직으로 내림
- 지지대: 길이의 65.4% 지점, 앵글 BANG = θ − 90°, 브래킷 삼각형은 각도에 맞춰 회전
- 경고: 단 너비 > 디딤판 깊이(위에서 틈이 보임), 겹침 > 60 mm, 단 사이 높이 < 100 mm

## 4. CATIA 객체와 CAA 호출
```
<Part (SFD 3D Part, UI-active)>
  HWO_STAIR_<tag>          Geometrical Set  — Member (+ Panel, 4절 [E])
    <tag>_REF              Geometrical Set  — 점 <tag>_Pnnn, 평면 <tag>_PLnnn
    <tag>_Spec             String 파라미터 — 계단 사양 문자열 [E]
```
| 객체 | 호출 순서 | 근거 |
|---|---|---|
| 점 / 평면 | `CATIGSMUseFactory::CreatePoint(3×Length)`, `CreatePlane(A,B,C,D)` → `InsertInProceduralView` → Update | [C] REF, v05.1 동일 |
| Member (Stringer, Rail, 기둥, 앵글) | `CATISfdUseFunctionFactory::CreateMember(set)` → `SetCategory("Beam")` → `SetName` → `SetMaterial` → `SetType(catStrProfilePts)` → `SetSectionName` → `SetAnchorPoint` → `GetAngle()->Valuate` → `CATIStrUseProfilePtPt::SetStartPoint/SetEndPoint` | [C] UC CAASfdUcCreateMember (Point-Point 절과 같은 순서), enum은 refman |
| Panel (디딤판, Lip, Landing, 끝판, 브래킷) | `CreatePanel` → `SetCategory` → `SetSupport`(3인자) → 두께·Offset·Throw → 변마다 Limit 평면 `SetLimitingObject` + `SetOrientation(Unknown,-1)` → `SetMaterial` → `CATISfdUsePlatesMngt::Run` | [C] UC CAASfdUcCreatePanel (v05.1 동일) |
| 재생성 | `CATISfdUsePart::GetMembers/GetPanels` → 이름이 `<tag>_`로 시작 → `DataCommonProtocolServices::Delete`, 이어서 아버지 세트 `HWO_STAIR_<tag>` 삭제 | [C] 시그니처 |
| 편집 모드 | 실행 전에 계단 부재를 선택 → CSO 경로에서 `HWO_STAIR_<tag>` 찾기 → 사양 파일 읽기 | [C] CATCSO / CATPathElement (v05.1 동일) |
| 대화상자 | `CATDlgDialog(… CATDlgWndBtnOKApplyClose \| CATDlgGridLayout)`, `CATDlgSpinner(CATDlgSpnEntry\|CATDlgSpnDouble)` + `SetMinMaxStep/SetValue/GetValue`, `CATDlgCombo`, `CATDlgCheckButton`, `CATDlgLabel`, `CATGRID_*` | [C] refman Dialog 클래스 페이지 (`OKApplyCancel` 스타일은 없어서 `OKApplyClose` 사용) |
| 툴바 | `CATIAfrGeneralWksAddin` → "HWO Steel Outfitting › Steel Stair" | [C] v05.1 동일 |

## 5. 검증
- **원본 대조** (`test/stair_parity.py`, RMODE=1): Stringer·상하부·Rail 점·기둥·앵글 0.002 mm 이하, 디딤판·Lip·Landing·끝판·브래킷 0.002 mm 이하 → `test/results/parity_original_rule.csv`
- **변형 시험** (`test/stair_plan`): A=45/60/65/70, H=2000~5200, W=500~800, 방향 4개, 범위 밖 입력 NG 확인. 측면도: `test/results/side_views.png`
- **CAA stub 컴파일**: `sh test/caa_refman_stubs/check.sh` → OK (Bridge·Builder·Command/Dialog). Add-in 매크로는 v05.1과 같이 범위 밖
- 기본값 Plan CSV: `test/results/default_plan.csv` (CATIA에서 만들어질 객체와 좌표 그대로)

## 6. 빌드 · 실행
1. `caa/HWOStairGen.edu`를 RADE 작업공간에 복사 → mkmk (모듈: `HWOStairCore.m`, `HWOStairCAA.m`)
2. **단면·재질 이름 매핑**: `params/hwo_stair_sections.csv`를 `%HWO_STAIR_WORKDIR%`(없으면 `%TEMP%`)에 복사하고 오른쪽 열을 **실제 Structure Resource 이름**으로 고칩니다 (지금 값은 자리표시)
3. SFD 3D Part를 열어 UI-active로 둡니다 → 툴바 **Steel Stair** → 값 입력 → Apply(결과창, 대화상자 유지) / OK
4. 수정: 계단 부재 하나를 선택 → Steel Stair → 값 변경 → OK (같은 Tag의 이전 계단 삭제 후 재생성)
5. 오프라인 확인: `cd test && make && ./stair_plan "H=3500;W=800;A=50" out.csv`

## 7. 첫 실행에서 확인할 항목 [E]
| # | 항목 | 확인 방법 / 대안 |
|---|---|---|
| E1 | 단면 이름 `SCC125X50X3.2X20`, `ERW-SPP-20A`, `SEA75X6`, 재질 `SS400`의 CATIA 이름 | 매핑 CSV 수정. 없으면 Member 생성이 실패하고 결과창에 단면 이름이 나옵니다 |
| E2 | Anchor (`catStrTopLeft` 등)와 β 각도: AVEVA LTOC/LBOC, BANG 0/180/±90과 같은 방향인지 | Stringer 하나만 보고 `HWOStairPlanner.cpp`의 anchor·beta 수정 |
| E3 | `GetAngle()->Valuate(rad)` 단위 | 90° 입력 시 회전량 확인 |
| E4 | `CreatePanel(dest = Geometrical Set)` 허용 여부 | 실패 시 자동으로 Part에 생성 (재생성 삭제는 이름 기준이라 영향 없음) |
| E5 | Limit `SetOrientation(Unknown)`이 다각형 안쪽을 남기는지 | 반대면 `InvertLimit(-1)` 추가 (v05.1 메모와 같음) |
| E6 | Throw 방향 (디딤판 −Z, Lip ±X, 끝판·브래킷 ±Y) | 판 두께가 반대로 나오면 `throwDir` 부호 변경 |
| E7 | 세트 삭제 시 하위 점·평면까지 지워지는지, `_var` 비교 | 남으면 `<tag>_REF` 세트를 따로 삭제 |
| E8 | 사양 String 파라미터를 세트에 붙일 수 있는지 (`AllowUserAppend`) | 실패해도 사양은 사이드 파일에 남음 |
| E9 | Spinner 값에 단위가 붙는지 (mm 숫자 그대로인지) | 값이 1000배로 보이면 표시용 변환 추가 |
| E10 | Imakefile 모듈 `JS0GROUP JS0FM DI0PANV2`, IdentityCard 태그 문법 | v05.1 빌드 결과와 같게 맞춤 |

## 8. 한계와 다음 단계
- 파라미터 → 형상 연결은 **재생성 방식**입니다. 트리에서 값을 바꿔 바로 Update되는 Knowledge 수식 연동은 아닙니다 (다음 단계: 사양 파라미터를 Reaction/EKL로 묶어 명령 자동 호출)
- 상부 Rail의 굽힘(R 50~100)은 직선 Member 4개로 나눴습니다 (SFD Member에 곡선 경로 Point-Point 없음)
- 6T 경사 Cleat 12장과 1.6T 측판·하부판 4장은 생성하지 않습니다
- 바닥·Landing 구조와의 연결(Limit, Endcut)은 넣지 않았습니다. 상부 기준점은 수치 입력
- SDD(Product 단위)로 만들려면 v05.1의 SDD Bridge 경로를 같은 Planner에 붙이면 됩니다

## 9. 파일
```
caa/HWOStairGen.edu/
  ProtectedInterfaces/HWOStairTypes.h, HWOStairPlanner.h, HWOIStairBuilder.h
  HWOStairCore.m/src/HWOStairPlanner.cpp          파라미터 → 부재·판 (CAA 무관, 시험 가능)
  HWOStairCAA.m/src/HWOStairBridge.cpp            CAA 호출 (근거 태그)
                    HWOStairBuilderCAA.cpp        점·평면 중복 제거, Panel Limit 평면 계산, 사이드 파일
                    HWOStairCmd.cpp               대화상자 + 재생성
                    HWOStairAddin.cpp             툴바
  CNext/…                                         dico, CATNls (영문 + Korean)
params/hwo_stair_sections.csv                      단면·재질 이름 매핑 (자리표시)
test/stair_plan_main.cpp, ConsoleStairBuilder.h    Dry-run
test/stair_parity.py                               원본 ATT 대조
test/caa_refman_stubs/                             refman 시그니처 stub + check.sh
test/results/                                      parity, plan CSV, side_views.png
```
