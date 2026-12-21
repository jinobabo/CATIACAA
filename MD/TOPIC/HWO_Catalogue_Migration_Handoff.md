---
name: HWO_Catalogue_Migration_Handoff
description: AVEVA Paragon 배관 카탈로그 → CATIA Native 파라메트릭 부품 작업 상태 (v03, 2026-10-31)
---
# HWO 배관 카탈로그 이관 — 인수인계 (v03)

## 상태
- 입력: Source 아래 AVEVA 카탈로그 DATAL 131개, SCOMPONENT 24,381개.
- v01: Python 변환기, 데모(CATIA UI). v02: 수식 AST, CATIA Formula 변환, JS 평가기, 파라메트릭 데모. v03: BuildScript, C++ 코어, CAA 빌더.
- 산출물
  - OUTPUT/DEMO/HWO_AVEVA_Catalogue_to_CATIA_Native_Demo_v01_CATIA-UI.html, …_Parametric_Demo_v02_CATIA-UI.html
  - OUTPUT/TECHNICAL/HWO_Paragon_Catalogue_Converter_v01/v02.py, HWO_Paragon_Eval_v02.js, HWOCataImport_CAA_v03.zip (+ README)
  - OUTPUT/MAPPING/HWO_Pipe_Catalogue_CATIA_Formulas_v02.csv, HWOCataImport_CAA_MAPPING_v03.md
  - OUTPUT/ANALYSIS/HWO_Pipe_Catalogue_Coverage_v01.csv

## 다음
1. RADE 빌드 + CATIA 첫 실행: README §5 체크리스트 9개 [E].
2. 패밀리 분리 10개(카테고리) 처리 규칙: 0 크기 피처 활성/비활성 Rule 또는 별도 부품.
3. Connector를 축계와 연동(수식 따라 이동)하는 방법 확인.
4. SREVOLUTION 축 방향, knuckle 접시(256개) 정밀 형상.
5. 기존 미결: Spec(/JACA3) DATAL 또는 DRM 없는 Spec↔카탈로그 매핑표 (142NM-EG107 데모 v02용).
