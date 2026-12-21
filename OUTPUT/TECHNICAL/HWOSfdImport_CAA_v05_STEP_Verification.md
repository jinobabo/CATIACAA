# HWO SFD Import v05: 원본 STEP 대조 결과

작성 2026-10-31
- Source: `AX 부문\On-Premise\Model Conversion\SDD_Test A.stp`, `SFD_Test A.1.stp`
- 비교 방법: `step_to_brep_dump.py` → `brep_recognize`(v05 C++ 인식기, CATIA와 같은 코드)와 `step_to_sfd_params.py`(v03 Python 기준)

## 1. SDD_Test A.stp (AP242, 3DEXPERIENCE SDD, Solid 5개)
| 항목 | 결과 |
|---|---|
| Python v03 결과 ↔ C++ v05 결과 (원본 STEP 기준) | **Params CSV 바이트 단위 동일**, Grid CSV 동일 |
| v04 패키지의 SDD_Test_A_SFD_Params.csv와 비교 | 차이 0 (fillet_radii 12.7 / 8 / 7 14 포함) |
| 인식 | Deck PLATE t20, T292.1x320x23.1/41.4 · FB160x10 · HP200x12 · L200x90x10/10, Grid L.n = 600n → SRS LONG.n |

## 2. SFD_Test A.1.stp (AP242, 3DEXPERIENCE SFD 출력)
- **[Confirmed] Solid가 없습니다.** `SHELL_BASED_SURFACE_MODEL` / `OPEN_SHELL` 7개, 면 8개(전부 평면)로만 되어 있습니다.
- 그래서 v05 인식 결과는 Solid 0으로 나옵니다. 정상 동작입니다(v03 Python도 같음).
- 구성:

| Shell | 면 | 범위 (X / Y / Z) | 해석 [Derived] |
|---|---|---|---|
| Deck_1.1 | 1 | 8500~16500 / −4000~4000 / Z 3500 | 갑판 moulded 면 (두께 없음) |
| Deck Longitudinal Stiffener_1 (2 shell) | 1+1 | Y 3701.9 웹 Z 2941.2~3500, 플랜지 Y 3500~3903.9 @ Z 2941.2 | T 또는 L형 웹·플랜지 중립면 |
| Deck Longitudinal Stiffener_2 | 2 | Y 2347.6~2500, Z 3296.8~3500 | 경사면 포함 (HP 계열 추정) |
| Deck Longitudinal Stiffener_3 | 1 | Y 1000, Z 3042.8~3500 | FB 웹 면 |
| Deck Longitudinal Stiffener_5 (2 shell) | 1+1 | Y −1063.9 웹 Z 3434.5~3500, 플랜지 Y −1127.8~−1000 | L 또는 T형 |

- 이 형식에는 판 두께와 단면 두께가 없습니다. 위치·높이·플랜지 폭만 형상에서 읽을 수 있습니다.
- 지원하려면 **면 모델용 인식 규칙**이 따로 필요합니다(Panel = 큰 면, Stiffener = 판에 붙은 웹 면 + 플랜지 면). 두께와 단면 이름은 카탈로그나 속성으로 채워야 합니다.
- → 이 형식 지원 여부는 사용자가 정할 사항입니다(v06 후보).

## 3. 결론
- Solid STEP: v05 C++ 인식기가 원본 STEP 기준으로 v03 Python과 완전히 같은 결과를 냅니다.
- 남은 검증: CATIA 안에서 읽은 B-Rep(T1~T8, MAPPING_v05_STEP.md 8절)
- CARLING_LGSP-3.stp는 이 폴더에도 없어서 원본 대조를 하지 못했습니다.
