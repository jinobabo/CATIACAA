---
name: HWO_Profile_Section_Catalog_Handoff
description: HWO 선체 Profile → CATIA SFD/SDD Section 카탈로그 작업 상태 (v01, 2026-11-11)
---
# HWO Profile Section Catalog — 인수인계 (v01)

## 상태
- 입력: AM sbh_prof_ctrl.dat (구조_공통_1.4 PPT 내장) 27 Type / 647 Size → 1.2-1.10 Mapping xlsx 11시트 경유 (원본 재스캔 없음)
- 카탈로그: Section Standard HWO, Shape 18종 / 401 Section. 보류 7종(UB·IB·IPE·HA·HBB·HM·SQT, 190 Size: AM 목록 복사본 의심). STP = AM 70/71/72 통합(56 Size 감소).
- 구조: Shape마다 Generic Section(상세 스케치=SDD + Simplified Representation=SFD) + Design Table → Resolve Items (방식 A) 또는 Section size + EKL Rule (방식 B).
- 산출물
  - OUTPUT/MAPPING/HWO_Profile_Section_Catalog_SFD_SDD_v01.xlsx (Shape 정의, 전체 Section, 절차, 보류, EKL, Open Issues)
  - OUTPUT/TECHNICAL/HWO_Profile_Section_Catalog_v01/ (DT_HWO_<Shape>.xlsx 18, EKL_HWO_<Shape>_ConfigRule.txt 18, README)
  - OUTPUT/DEMO/HWO_Profile_Section_Catalog_SFD_SDD_Demo_v01_CATIA-UI.html (three.js r128 CDN, UI 로직은 headless 테스트 통과, 3D 렌더는 실 브라우저 미확인)

## 가정
- 단면적: T-bar D = 전체 높이, HRB/HOB = 반타원, Bulb 면적·머리 형상 없음(데모는 근사)
- 사용자 ProfileType: Zee, RoundBar, HalfRound, HalfOval, Hexagon, Octagon
- Anchor Point 1~5, Material Table Preference(FB·BP·EA·UA·TR·L2·L3·TW = Yes)는 데모용

## 다음
1. CATIA 실기: TR 1개 Shape로 Generic Section + DT 연결 + Resolve → SFD Stiffener / SDD 상세 확인
2. Bulb 규격 치수표, 보류 7종 실제 Size 목록 (HWO)
3. Design Table 열 형식(PartNumber, 단위) 실기 확인
4. 이후 Endcut·Slot·Opening 카탈로그로 확장 (1.2~1.4)
