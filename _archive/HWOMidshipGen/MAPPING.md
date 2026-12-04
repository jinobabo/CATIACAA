# HWOMidshipGen CAA v01: 데모 → SFD 매핑 · 호출 근거 · 첫 실행 체크리스트

근거 표시는 다음과 같습니다.
- **[C]** `Source/win_b64.doc`에서 확인한 내용 (L1Class.txt, interface·class 페이지, Use Case)
- **[D]** 도출한 내용
- **[E]** 첫 실행에서 확인해야 하는 내용
- **[A]** 가정

## 1. 생성 순서 (HWOMidPlanner `BuildMidship`)
1. `Begin`: 아래 순서로 준비합니다. 근거는 [C] UC-UIA와 IsSFDSystem입니다.
   - UI-active 3D Part를 가져옵니다.
   - `CATISfdUsePart::IsSFDSystem`으로 SFD Part인지 확인합니다.
   - 컨테이너에서 GSD Factory와 Knowledge Factory를 얻습니다.
2. `DeletePrevious`: 이름이 `<tag>_`로 시작하는 Panel과 `HWO_MID_<tag>` 세트를 지웁니다.
   - 근거: [C] GetPanels / GetSurfBodies / CanDelete / Delete
   - Stiffener와 Opening은 Panel과 함께 지워진다고 가정했습니다 [E].
3. 기준 평면 → 빌지 원통 → 윤곽선(Polyline) 순서로 만듭니다. 모두 세트 `HWO_MID_<tag>`에 넣습니다.
4. Panel: 종방향 판 → Web·Floor → Face Plate 순서입니다. Panel마다 Plate `Run`을 실행합니다.
5. Stiffener: 종통재 → Side Frame 순서입니다.
6. Opening을 만듭니다.
7. Part 전체를 Update합니다.

의존 객체가 실패하면 그 객체에 기대는 요청은 SKIP하고 보고서에 기록합니다. 예를 들어 Panel 생성이 실패하면 그 Panel의 종통재와 Opening은 만들지 않습니다.

## 2. 호출 (HWOMidBridge.cpp)

| 객체 | 호출 순서 | 근거 |
|---|---|---|
| 기준 평면 | `CATIGSMUseFactory::CreatePlane(A,B,C,D : CATICkeParm_var)` → `InsertInProceduralView(set)` → `SetAlias` → `Update` | [C] REF. D는 `CreateLength`(m 단위) |
| 빌지 원통 | `CreatePoint(x,y,z Length)` → `CreateDirection(CreateReal ×3)` → **`CreateCylinder(center, dir, radius, len1, len2, TRUE)`** → Insert → Update | [C] interface_CATIGSMUseFactory: "iCenter … iSpecDir … iRadius … iLength1 … iLength2". 방향 성분을 Real 파라미터로 주는 것은 [E] |
| 윤곽선 | `CreatePolyline()` → 점마다 `CreatePoint`(Length 파라미터, m) + Insert + `InsertElement(pt, i)` → `SetClosure(TRUE)` → Insert → Update | [C]. InsertElement 인덱스가 1부터인지는 [E] |
| Panel | `CATISfdUseFunctionFactory::CreatePanel(part, panel, iConcave)` → `SetCategory`(기본 SldPanel) → `SetName` → `SetSupport(sup, NULL, NULL)` → `SetOffsetMode(catStrPlateOffset` 또는 **`catStrPlateCenter`**`)` → `SetThrowOrientation` → `GetThickness()->ValuateReal("t mm")` → Limit마다 `SetLimitingObject(obj, NULL, NULL, "")` + `SetOrientation(o, -1)` → `SetMaterial` → `CATISfdUsePlatesMngt::SetCuttingElements(빈 목록)` + `Run` → Update | [C] UC-PNL, REF. "A limit can be: curve / surface" [C] |
| Stiffener | `CATIStrUseStiffenerMngt::AddStiffener` → `SetType(catStrProfileSurfSurf)` → `SetFirstSurface(Panel DMS)` → `SetSecondSurface(평면)` → `CATIStrUseProfileLimitMngt::SetLimitingObject(Start/End, 평면)` → `SetCategory` → `SetName` → `SetSectionName` → `SetAnchorPoint` → `SetWebOrientation` / `SetFlangeOrientation` → `SetAngleMode(catStrNormalToPlate)` → `SetWebAnchorPointOffsetMode(catStrPlateFace)` → `SetMaterial` → Update | [C] UC-STF / UC-EDT (HWOSfdImport v03~v05.1과 같은 순서) |
| Opening | `CATIStrUseOpeningMngt::AddOpening(op, catStrOpening3DObject)` → `CATIStrUseOpening3DObject::SetIntersectingElement(polyline)` → `SetName` → Update | [C] (HWOSchemeImport v01과 같음) |
| 대화상자 | `CATDlgDialog` + **`CATDlgTabContainer` / `CATDlgTabPage(…, CATDlgGridLayout)`** + `CATDlgPushButton::GetPushBActivateNotification` + Spinner / Combo / Editor / CheckButton + `SetOKSensitivity` / `SetAPPLYSensitivity` | [C] Dialog class 페이지와 L1Class. 모듈은 DI0PANV2 |

## 3. 규칙 (생성 계획, [A]: `hwo_mid_options.txt` 또는 환경변수로 변경 가능)

| 항목 | 규칙 |
|---|---|
| 평면 표현 | n·x = d (mm). 첫 번째 0이 아닌 성분이 +가 되도록 정규화합니다. 같은 평면은 하나만 만듭니다 (공유). |
| Limit 쪽 | +1이면 n·x ≥ d 쪽을, −1이면 n·x ≤ d 쪽을 남깁니다. CAA 매핑은 +1 → `StrSameOrientation`, −1 → `StrInvertOrientation` [E3]입니다. |
| 판 두께 방향 | 보강재가 있는 판은 **보강재 반대쪽**으로 두께를 줍니다 (몰드선 = 보강재 쪽, `plateThrow=away`). 이에 따라 외판은 바깥쪽, 갑판은 위쪽, 내저판·내측판은 화물창 쪽으로 두께가 생깁니다. Support 평면 법선은 두께 방향과 같게 만들고 `StrSameOrientation`을 줍니다 [E4]. |
| 두께 중심 | Girder, Stringer, Coaming, 종격벽, Web·Floor는 `catStrPlateCenter`입니다. |
| 빌지 | 원통 Support를 쓰고, 두께는 바깥쪽(away)입니다. 원통 법선이 바깥쪽이라고 가정해 `StrSameOrientation`을 줍니다 [E8]. 원통 길이는 모델 길이 + 양쪽 500 mm입니다. |
| 종통재 둘째 면 | Trace 점을 지나고 판에 수직인 평면입니다 (법선 = 판 접선). 평판에서는 Y = y 또는 Z = z 평면이 되어 다른 판과 공유합니다. |
| Web 방향 | 보강재 쪽 법선의 주축 성분입니다 (`StrGlobalOrientation_*`). Side Frame은 CL 쪽입니다. |
| Flange(Bulb) 방향 | HP는 수평판에서 CL 쪽, 그 밖의 판에서는 −Z입니다 (`hpFlange=cl`). T·FB는 대칭이므로 Unknown입니다 [E10]. |
| Anchor | `catStrWebCenter` (`anchor=`)입니다. |
| Web·Floor 윤곽 | 데모 polys를 그대로 씁니다. 좌현과 우현은 별도 Panel(`-P` / `-S`)로 만들고, Bulk의 Topside Web은 `-T1-P` / `-T1-S`입니다. Manhole은 그 Panel의 Opening이 됩니다. |
| 이름 | `<tag>_<데모 id>`로 짓습니다. 예: `MS_BOT`, `MS_SID-P`, `MS_L-BOT-07`, `MS_TW-FR159-P`, `MS_TW-FR159-P_MH02`, `MS_SF-FR158-S`, `MS_DT-FR135-W/F` |
| 단면·재질 | `hwo_mid_section_map.csv`와 `hwo_mid_material_map.csv`로 매핑합니다. 매핑이 없으면 데모 이름을 그대로 씁니다. |

## 4. 첫 RADE 빌드 · CATIA 실행 체크리스트 [E]

| # | 확인할 내용 | 확인 방법 | 틀리면 |
|---|---|---|---|
| E1 | `CATUnicodeString::BuildFromUTF8` 시그니처 / const 여부 | 컴파일 | `(char*)` 캐스트 (HWOSchemeImport E1과 같음) |
| E2 | UI-active SFD Part 취득, `IsSFDSystem` 진단값 | 실행 직후 보고서 첫 줄 | SFD Part를 활성화한 뒤 다시 실행 |
| **E3** | 평면 Limit에서 `StrSameOrientation`이 "법선 + 쪽을 남김"인지 | Bulk에서 `MS_BOT`이 B/2−R 폭으로 남는지 확인 | 환경변수 `HWO_MID_LIMIT_SIGN=-1` |
| **E4** | 두께 방향: `MS_BOT` 두께가 BL 아래로, `MS_SID-P`가 바깥으로 생기는지 | 단면을 확인 | 환경변수 `HWO_MID_THROW_SIGN=-1`, 또는 `plateThrow=toward` |
| **E5** | 닫힌 Polyline 1개를 Limit으로 줬을 때 Web Panel이 윤곽 안쪽만 남는지 (U자 Ring은 오목 형상) | Tanker FR135 Web | 환경변수 `HWO_MID_WEB_CONCAVE=1` (iConcaveMode TRUE). 그래도 안 되면 v02에서 Sketch 윤곽(HWOStairGen v04 방식)으로 교체 |
| E6 | 단면 이름 (`HP370x13`, `T550x12+150x25` …)이 카탈로그에 있는지 | 보고서에 `FAIL stiffener … section '…'`이 나오는지 확인 | section_map 수정 |
| E7 | 재질 이름 (AH32 …) | Panel FAIL 메시지 | material_map 수정 |
| E8 | 빌지 원통 법선이 바깥쪽인지, `CreateDirection` 인자 형식 | `MS_BLG-P` 두께 방향 | throwSide 부호 반대로 (빌지만 다르면 v01.1에서 수정) |
| E9 | 윤곽 점 생성 속도 (Container 2,780점, 점마다 Length 파라미터 3개) | 실행 시간 | `HWO_MID_EXPLICIT_POINTS=1`(mm) 또는 `=2`(m)로 명시 좌표 점 사용 |
| E10 | 종통재 Web·Flange 방향, Anchor | 선저 Longi Web이 위(+Z)로 서는지 확인 | `hpFlange`, `anchor` 옵션 |
| E11 | Opening 3D-Object와 Polyline 조합 | Manhole 1개 확인 | HWOSchemeImport E8과 같은 항목 |
| E12 | 재생성: Panel Delete 시 Stiffener·Opening·Plate도 함께 지워지는지, 세트 삭제 | 같은 Tag로 Apply 2번 | 남는 객체가 있으면 Stiffener·Opening 삭제를 추가 |
| E13 | Tab 페이지 CATNls 키 경로 (`Tabs.TabDim.LLbl.Title`) | 라벨 표시 | 키에서 `Tabs.` 제거 |

## 5. 검증 (클라우드, 2026-12-04)
- **Parity**: 데모 JS 코어와 C++ 코어를 비교했습니다. 결과는 `test/results/parity_and_plan_log.txt`에 있습니다.
  - 사례 259개: Preset 3 + 경계 사례 16 + 시드 고정 무작위 240 (유효 215, NG 44)
  - 비교 항목: Plate·Stiffener·Member·윤곽선·단면 특성, AutoSize 결과, BuildPlan JSON, Scantling CSV, NG/WARN 메시지
  - 결과: **차이 0건** (최대 상대오차 2.1e-14)
- **생성 계획 검사**: 유효 215개 사례 모두 통과했습니다 (`plan_check_all_cases.txt`). 검사 항목은 다음과 같습니다.
  - Support 평면이 판 양 끝을 지나는지
  - 판 중앙점이 모든 Limit 안에 있는지
  - 두께가 보강재 반대쪽인지
  - Trace 평면이 판에 수직이고 Limit 안에 있는지
  - 윤곽선이 Frame 평면 위에 있는지
  - Manhole이 Web 윤곽 안에 있는지
- **CAA 호출**: refman 시그니처 stub으로 컴파일을 통과했습니다 (`stub_check_log.txt`). Setter 인자는 non-const 참조로 엄격하게 검사했습니다.
- **ASan / UBSan**: C++ 코어와 Planner에서 오류가 없었습니다.
