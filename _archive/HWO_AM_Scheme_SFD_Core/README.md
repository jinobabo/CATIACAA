# HWO AM Hull Scheme → SFD Core v02

- `scheme_core.js` : 브라우저/Node 공용 범용 해석기
  - scheme(*.sch) 문장 → 패널 → FR·LP 위치표로 mm 좌표 → 경계 다각형(평면·다른 패널·곡선·선체 곡면) → Seam → Plate → Stiffener(ST/SL 참조, X1/X2 끝) → Flange → Opening
  - 빠진 패널은 반대 현 블록(222↔232)의 같은 이름 패널로 평면을 가정하고 기록 (assume)
  - 선체 IGES(Type 128 NURBS) 읽기 → 삼각망 → 평면 단면 (SUR='DMHULL' 경계)
  - GenTab FR/LP *.xlsx 읽기 (브라우저 DecompressionStream)
- `node_test.js` : `node node_test.js [hull.igs]` — sch/ 폴더의 13개를 해석, v01 결과와 비교 (Plate·보강재·Opening·Flange 동일 확인)
- `app2.js` + `app_dir.js` + `page2.py` : CATIA 화면 데모 v02 생성
