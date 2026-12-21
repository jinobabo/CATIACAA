# 배관 설치도 데모 — 이어받기 메모 (2026-11-09 갱신)

상태: **v01 완료**
산출물:
- OUTPUT/DEMO/HWO_Pipe_Install_Drawing_Demo_v01_CATIA-UI.html (three.js r128 CDN, 129 KB)
- OUTPUT/DEMO/HWO_Pipe_Install_Drawing_Demo_v01_CATIA-UI_Offline.html (three.js 내장, 오프라인 발표용, 759 KB)
- 작업 중간본: OUTPUT/DEMO/_WIP_PipeInstDwg/ (body·css, 더 이상 필요 없음 — 사용자가 정리)

## 구성
- CATIA 작업 화면형 UI: Spec Tree / 3D Model ↔ Drawing(A1 Sheet SVG, 줌·팬·클릭 선택) / 화면 위 Install Drawing 툴바(드롭다운) / Command Dialog "Pipe Install Drawing"(P·S·E, Area·단면·보는 방향, Spool 필드, Symbol, Dimension, View 목록, OK/Cancel/Apply) / 결과 패널(생성 결과·라벨·치수·Rule·요구 대응) / Action Bar 4섹션 / Prompt bar
- 데이터: HWOPipeInstDwg_CAA_v01 test/sample_er_block.hmod(합성), rules/HWO_PipeInstall_Default.hidr 원문을 그대로 내장
- 규칙 엔진: HWOPidIO.cpp + HWOPidPlanner.cpp를 JS로 이식(std::sort 동점 순서까지 재현)
- Dialog·툴바 값 → .hidr 텍스트 생성 → 같은 텍스트를 파싱해 실행 (Rule 탭 = CAA에 넣을 Rule 파일)

## 검증 (Confirmed)
- 기본 Rule: JS 결과 CSV 90행 = C++ hwo_pid_check 결과(results/HWO_PID_plan.csv) 완전 일치 (데모 Log에 MATCH 표시)
- 변형 Rule 4종(Direction H/V, DeckHeight Top, Digitize 선택, Scale 1/30·TextHeight 3·Look +Y) C++와 일치
- 데모에서 만든 Rule(.hidr, View 4개)을 C++ hwo_pid_check에 넣어도 같은 CSV
- 브라우저(Chrome) 실행 오류 0

## 다음 후보
- v02 범위(선실 Panel·장비 간 치수, Bulkhead·Stiffener 실형상 기준 치수) 데모 반영
- 실제 RADE 빌드·CATIA 실행 결과가 오면 README §6 체크리스트 값으로 데모 문구 보정
