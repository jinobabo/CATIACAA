# HWO Profile Section Catalog v01 — CATIA SFD·SDD 공용

출처: AM `sbh_prof_ctrl.dat` (구조_공통_1.4 요구 PPT 내장) · 3DEXPERIENCE R2026x "Managing Sections" 절차
상세 설명: `OUTPUT/MAPPING/HWO_Profile_Section_Catalog_SFD_SDD_v01.xlsx`

## 파일
| 파일 | 용도 |
|---|---|
| `DT_HWO_<Shape>.xlsx` (18개) | Generic Section에 연결할 Design Table. 값만 있음, 첫 열 = Section size, 열 이름 = Section 파라미터 이름(D, Bf, Tw, Tf, C, vxm, WallThickness, A, CatalogName, ProfileType) |
| `EKL_HWO_<Shape>_ConfigRule.txt` (18개) | Parametric Section(방식 B)용 구성 Rule 초안 — 매뉴얼 샘플 형식에 이름만 바꾼 것 |

## Shape (Section Standard = HWO)
FB · BP · JB · EA · UA · L2 · L3 · TR · TW · ZB · RB · HRB · HOB · SQ · HEX · OCT · STP · RTU (401 Size)
보류: UB · IB · IPE · HA · HBB · HM · SQT — AM Size 목록이 다른 Type의 복사본으로 보여 제외 (190 Size)

## 절차 (요약)
1. Shape마다 Structure Section 생성, Section Standard = `HWO`
2. 상세 스케치(SDD) + Simplified Representation(SFD: MoldedFlange1/2, Outer, WebInner) + Section Key + Anchor Point
3. 스케치 치수를 D·Bf·Tw·Tf… 파라미터로 제약 → `DT_HWO_<Shape>.xlsx` Design Table 연결
4. 방식 A: Components Family → Resolve Items(Standard Naming) / 방식 B: Section size 파라미터 + EKL Rule + User Feature
5. Data Setup › Structure Resources에 카탈로그와 Material Table 지정 → SFD·SDD 모두 같은 Section 사용

## 주의 (Assumption / 확인 필요)
- Bulb(BP·JB)는 머리 치수가 없어 규격 치수표가 필요
- Design Table 열 형식(단위 표기, PartNumber 열)은 실기 확인 필요
- Zee·RoundBar·HalfRound·HalfOval·Hexagon·Octagon ProfileType은 사용자 값
- T-bar D는 전체 높이로 가정 (단면적 계산)
