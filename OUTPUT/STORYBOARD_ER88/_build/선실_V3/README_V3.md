# 선실 StoryBoard V3 — Demo 화면 Update (2026-11-02)

- 대상: `선실/*_V2.pptx` 19건 → `선실/*_V3.pptx` 19건 (V2 원본 유지, 덮어쓰기 없음)
- 변경: Step 슬라이드 93장의 Steps 영역을 재배치
  - 좌측: `OUTPUT/DEMO/HWO_Accommodation_Integrated_Demo_v02_CATIA-UI.html` 실행 화면 캡처 (Spec Tree · 3D/2D 뷰 · Command Dialog · Action Bar · 결과 패널)
  - 캡션: 화면 상태 (UC · 실행 전/후 · 3D/2D · 패널)
  - 하단: V2 원본 그림(CATIA 매뉴얼 / HWO 요구 원문)은 '참고' 썸네일로 축소 유지 (67장)
  - 우측: 기존 Fit/Gap 카드 텍스트 그대로 (위치만 이동, '화면 그림 없음/미수록' 문구 삭제)
  - Source 줄에 `Screen: Accommodation Integrated Demo v02 (CATIA-UI 목업)` 추가, 표지 날짜 Nov. 2026
- 재생성 순서
  1. `python3 specs.py` → specs.json (Step별 화면 상태 정의 [D])
  2. `node shots.js [OUT-xxx ...]` → img/OUT-xxx_n.png (Playwright, 1440×810 @1.5x)
  3. `python3 build_v3.py` → *_V3.pptx + v3_log.json
- 렌더링 주의 [E]: 캡처 환경에서 CDN three.js 접근 불가 → `three-lite.js`(Canvas2D 대체 렌더러, 데모 사용 API 부분집합)로 3D 뷰를 그림.
  화면 구성·수치·2D 도면은 데모와 동일, 3D 음영/가림 처리는 실제 WebGL 화면과 약간 다를 수 있음.
- 화면은 데모 목업이며 실제 CATIA 제품 화면이 아님 (데모 Fit/Gap 탭 문구와 동일)
