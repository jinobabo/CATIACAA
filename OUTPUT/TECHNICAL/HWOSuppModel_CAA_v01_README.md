# HWOSuppModel v01 — OUT-224 Rule 기반 Pipe / Cable Tray Support 모델링 + 배관 이동 시 Support 추종 (3DEXPERIENCE R2026x CAA)

작성: 2026-11-14 · 요구사항: `Rule기반 Support 모델링 자동화_R1.pdf` (25p) + 사용자 요청 "CATIA 배관·전장 Tray를 받치는 서포트, 배관이 움직이면 같이 따라가게"
선행: **HWOSuppRule.edu (OUT-223)** — Rule 조회(`HWOSRL::Resolve`)를 씁니다.
표기: [C] refman 시그니처 확인 · [D] 도출 · [E] RADE/CATIA에서 확인 필요 · [A] 가정(HWO 합의 필요)

## 1. 배관이 움직이면 Support가 따라가는 방식 (핵심)

Support를 만들 때 배관(또는 Tray)마다 **Relate 기록**을 Support 안에 저장합니다: 배관 ID(PLM_ExternalID), Support 평면이 배관을 자른 위치(구간 번호 + 구간 비율), 폭 방향 위치, 크기·Spec·System, 배관 형상 서명.

`HWOSMD::Follow()` 처리 순서
1. **사라진 배관**: 해당 Ancillary와 Hole 제거 (RUN_LOST). 전부 사라지면 Support는 그대로 두고 ORPHAN 표시.
2. **새 위치**: Cp1 배관에서 같은 구간·같은 비율의 점 → 배관을 옮기거나 들어 올리거나 돌려도 Support가 배관 위 같은 자리에 남습니다. 노드 수가 바뀐 재라우팅은 가장 가까운 점.
3. **재설계**: 처음 Create 요청(Main Type, 옵션, Width, 바닥·천장 높이)을 새 위치에서 다시 계산 → Span·Leg 길이 재계산, N/D·Spec이 바뀌면 OUT-223 Rule로 Ancillary·Profile 재선정. 이름·생산정보·OUT-225 수동 수정(edits)은 유지.
4. **Rule 미해당**(예: 높이가 마지막 Max Height 초과): 강체 이동 + 회전, Leg는 바닥까지 다시 자르고 RIGID_RULE_WARN 표시.

CATIA에서 실행되는 경로 (셋 다 같은 Follow 사용)
| 경로 | 동작 | 상태 |
|---|---|---|
| 툴바 **Support Follow** | Root의 모든 Support(또는 선택한 Support) 중 배관이 바뀐 것만 갱신 | v01 바로 사용 |
| OUT-225 **일괄 Update Relate For PSM / One by One** | HWO p27 요구 그대로 | v01 바로 사용 |
| **PLM Update Actor** `HWOSmdUpdateActor` (CATPLMUpdateActorADP [C]) | 배관을 In-dependency로 등록 → CATIA Update 때 자동 추종 | HWO 요구 **SUPP 신규 PLM Type**(p1)이 생기면 `.dico` 주석 한 줄 해제 [E] |

검증 그림 (`results/`, 회색 = 이동 전, 파랑 = Follow 후): 배관 옆으로 250 → Support 이동·Leg 그대로 / 배관 120 상승 → Leg +120 / Tray 300·200 이동 → 천장 Hanger 따라감 / 2500 상승(Rule 밖) → 강체 이동 + 경고.

## 2. HWO 요구사항 ↔ 구현

| HWO 원문 | 구현 |
|---|---|
| p1 SUPP Type (철의장 STRU와 구분), Ancillary 한 Type | v01: SDD Member Product `<이름>_SPAN/_LEG1..` + 기준 Part 세트 `HWO_SUPP_<이름>` + String 파라미터 `<이름>_Data`. SUPP PLM Type은 Data Setup 작업 [E] |
| p2 Support / Ancillary Name 체계 | Support `Zone-Code-001` (Infill / Append), Ancillary `UBLT-J-A1-MG-SL2` 형식 [A] Standard 'J' |
| p3-12 Ancillary 545종 · Sub Frame 66종 | Ancillary는 OUT-223 카탈로그 행. Frame은 Main Type 12종을 파라메트릭 형상으로 생성(A 문형, B 천장 U, D/E 외팔, G T형, H 기둥+Pad, J 벽 브래킷, K 외팔+사재, L 단일 Hanger, M U+헤더, N Sleeper, O Ancillary만) [A]. Sub Frame Design Template 인스턴스화는 v02 |
| p13-14 Main Form, Personal Setting (Zone, Code, Index, Append/Infill, Area, Tolerance, FLG Gap, Snip, Bracing Angle·Offset 거리/비율) | Create / Settings 탭, `.hss` 저장 |
| p15-18 Pipe Pick (Cp1, Cp2, Esc), Main Frame, Ancillary Direction, 1차 Option (Support Dimension, Ancillary Information, Profile Pad, Weld Mark, **Orthogonal to Pipe**, **Creation by Volume**) | 선택 순서 = Cp1, Cp2…; Orthogonal 해제 시 선체 축 평면; Volume = Cp1·Cp2 사이 배관 자동 포함 |
| p19 2차 Option (FR/LH/LV Offset, Width-S/E, Adjust Height, Subtype & Angle, Flange 방향) | Request 필드 전부 |
| p16 **Rule 미해당 → Warning, 모델링 안 함** | 배관마다 Resolve → 하나라도 실패하면 생성 안 함 + 이유 출력 |
| p16 **Frame–Ancillary 체결 위치 Hole** | Ancillary 그룹별 Hole 2개 (U-bolt: OD/2+Rod/2) [A], Min Snip Offset 검사 |
| p16 **SCTN 가공정보(NC)** | `HWO_SUPP_NC.csv` (절단 길이, Hole 위치@지름, Snip, Miter) — 형식은 HWO와 합의 [A] |
| p25 Special Support (Master, Include Support) | Master 지정 + 선택 Support 포함 (데이터 연결) |
| 사용자 요청: 전장 **Cable Tray** | Tray도 Run으로 읽음(폭·높이), OUT-223 Tray Rule로 Clamp·Profile 선정 [A] |

v01에 없는 것: Ancillary 3D 부품 배치(카탈로그 인스턴스화 API 선정 필요), Weld Mark·Dimension 도면 표기(제작도 패키지), 수직 배관 Support(벽 브래킷은 수동).

## 3. 구성
```
HWOSuppModel.edu/
├─ ProtectedInterfaces/HWOSmdModel.h   Run / Request / Support / Relate, Design · Follow · NeedsFollow · ApplyEdits API (C++11)
├─ ProtectedInterfaces/HWOSmdCatia.h   CAA 계층 API (OUT-225도 사용): Init, ReadRuns, LoadSupports, Apply, Remove, FollowAll
├─ HWOSmdCore.m/src/  Design · Follow · Edits · IO (Support 텍스트, .hrun, NC CSV, .hss)
├─ HWOSmdCAA.m/src/   HWOSmdCatia (배관·Tray 읽기, SDD Member 생성, 점 파라미터 갱신) · HWOSmdCreateDlg · HWOSmdCmd (Create, Follow)
│                     HWOSmdUpdateActor (PLM Update 자동 추종) · HWOSmdSddNav (HWOStairGen v02와 동일) · HWOSmdAddin (툴바 "HWO Pipe Support")
├─ rules/HWO_Support_PersonalSetting_Sample.hss · data/hwo_supp_sections.csv (Profile → SDD 단면 이름, 오른쪽 열은 가정)
└─ test/hwo_smd_check.cpp, sample_er_runs.hrun (합성 데이터), Makefile, caa_stubs/
```
CATIA 객체: SDD Root 아래 Member Product, 기준 Product `HWO_SUPP_Ref`의 3D Part에 점(길이 파라미터 3개씩)과 데이터 파라미터. Follow는 같은 부재 구성이면 **점 파라미터만 Valuate**하고, 부재 수가 바뀌면 다시 만듭니다.

## 4. 사용법
1. RADE에 HWOSuppRule.edu, HWOSuppModel.edu 추가 → mkmk. CAADoc `CAAStructureDetDesign.edu` 샘플 서비스 모듈을 `HWO_CAASDD_SAMPLES_MODULE`에 지정 (HWOStairGen과 동일).
2. 환경변수: `HWO_SUPP_RULE`(.hsr), `HWO_SUPP_SETTING`(.hss), `HWO_SUPP_SECTIONMAP`(csv), `HWO_SUPP_ATTRMAP`(배관 속성 이름), `HWO_TRAY_MATCH`(Tray 식별 문자열), `HWO_SUPP_WORKDIR`(리포트).
3. SDD 조립을 열고 그 아래 3D Shape Product `HWO_SUPP_Ref` 생성.
4. 배관/Tray를 Ctrl로 Cp1, Cp2 순서로 선택 → **Support Modeling System** → Get selection → Main Frame·바닥 Z·옵션 → Preview(Rule 검사) → Apply.
5. 배관을 옮긴 뒤 **Support Follow** (또는 OUT-225 Update Relate).
6. 오프라인: `cd test && make && ./hwo_smd_check --selftest <OUT-223>/rules/HWO_SupportRule_Sample.hsr sample_er_runs.hrun ../results`. CATIA 실행 때 `%HWO_SUPP_WORKDIR%/HWO_SUPP_runs.hrun`이 저장되므로 실제 배관으로도 오프라인 재현이 됩니다.

## 5. 검증 (`results/`)
| 항목 | 결과 |
|---|---|
| Core self test | **29 OK / 0 FAIL** — Volume 생성, 이름, Span 높이, Hole 6개, Pad, Rule 미해당 거부, 저장 왕복, Follow 8종(옆 이동, 상승, 재라우팅, 관경 변경, 배관 삭제, 평면 20° 회전, Rule 밖 강체 이동, 전체 삭제), Tray Hanger 생성·추종, K 사재, 번호 Infill/Append |
| CAA 구문 점검 | STUB CHECK OK (HWOSmdCatia, SddNav, CreateDlg, Cmd, UpdateActor) — RADE 빌드·CATIA 실행 전 |
샘플 배관·Rule 값은 합성·가정값이며 HWO 실데이터가 아닙니다.

## 6. 첫 CATIA 실행 체크리스트 [E]
1. 배관 속성 이름: Report의 "Attributes seen" 목록으로 `HWO_SUPP_ATTRMAP` 설정 (N/D, OD, Spec, System).
2. **Tray 읽기**: 3DX Raceway Tray가 `CATIPipPipeInstance`를 구현하는지. 아니면 Tray Reference의 `V_Length/V_Width/V_Height` 속성 + 로컬 X축 경로가 쓰입니다. 둘 다 안 되면 Tray 담당 앱의 CAA 인터페이스 확인 필요.
3. 노드 좌표 단위·좌표계(`GetCoordinateofNode(list, NULL)`)와 `GetCoefficients` 배열 순서 — HWOPipeInstDwg v01과 같은 가정.
4. SDD 단면 이름 (`data/hwo_supp_sections.csv`), Anchor 이름 `catStrTopCenter`/`catStrWebCenter`.
5. 기준 Part의 파라미터 게시(`CATIParmPublisher` on part)와 `CATIVisitor` TIE 구현 — 데이터 파라미터를 못 찾으면 Follow가 Support를 못 읽습니다.
6. PLM Update Actor: SUPP Type 생성 후 `.dico` 주석 해제, `CATImplementClass(..., HWO_SUPP)` late type 이름을 실제 Type으로 변경.
7. Occurrence 삭제(`DataCommonProtocolServices::Delete`) — HWOStairGen D9와 같은 항목.
