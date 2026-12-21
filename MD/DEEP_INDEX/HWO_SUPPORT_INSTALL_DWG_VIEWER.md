---
Source File: Claude\Source\RVM\Sample from Sunghyun\5444-101CM/TM/VM-SUPT.rev (+ 101CM/TM-PIPE#.rev 주변 모델), 요구 화면 Req from HWO\의장\Pipe_support.mp4
Source Type: AVEVA REV (text) — Support 모델
Scan Status: DEEP_INDEXED (Support 구조·부재 인식) · Scan Date: 2026-11-19
Topics: DX-Viewer형 Support 3D 설치도, 자동 치수, 부재 번호, BOM 추정
Output: OUTPUT/DEMO/HWO_Support_3D_InstallDrawing_Viewer_Demo_v01_CATIA-UI.html
---
# SUPT REV 구조 — Confirmed
- 계층: SITE(/DM-MP-E20) → ZONE(/101TM-SUPT) → STRUCTURE(/101TM-PM-502, CNTB 위치 = 설치 위치 mm) → PVOLUME 1 of STRUCTURE (형상 없음) + FRMWORK(/101TM-PM-502/MAIN)
- FRMWORK 아래: SCTN(이름 -BAR-n, -Vn, "SCTN n of FRMWORK") = FacetGroup 형강 / PANEL n of FRMWORK = 판 / FITTING 1 of SCTN = 받침판(Pad) / FIXING n → TMPLATE → EXTRUSION(판)·DRAWING(Line, 2D 심볼) / 이름 .1·.2·/DATUM = U-BOLT (CircTorus 2 + Cylinder 6 + Box 1 + FacetGroup 2)
- U-BOLT CircTorus P = [R, r, 각도]: 관 외경 ≈ 2(R−r) → 표준 OD 매칭 (예 R28 r5 → 48.6 = 40A, R147 r10 → 267.4 = 250A), 나사 ≈ M(2r)
- 형강 단면: 길이 중앙 단면(메시 슬라이스)의 축 평행 선분 위치 → EQ.ANGLE 50X50X6, 75X75X6 (끝단 Endcut/Snip 영향 없음). 101CM 79·101TM 12·101VM 12 Support 모두 인식 (F.BAR 1건)
- REV에 없는 것: REV(개정), PNT Code, 재질·SPRE 문구 → DATAL/ATT 필요

# 데모 v01 규칙 (Derived)
- Support 인식: 자식에 PVOLUME 또는 "/<이름>/MAIN"이 있는 노드 (중첩 제외), 없으면 깊이 2
- View: 정면 방향 자동 = 수평 bbox가 넓은 면이 화면 가로 (Y가 넓으면 Looking FWD +X), 수동 ±X·±Y. 3각법 5 View(3D·평면 / 좌측·정면·우측)
- 치수: 가로 Chain(위)·세로 Chain(오른쪽) + 전체. 점 = bbox 끝 + 화면 세로 부재 중심(또는 외곽면) + 가로 부재 중심 + U-BOLT 관 중심, 8 mm 이내 점은 합침. 3D는 r·d·Z 축별, 화면에서 바깥쪽으로 가장 길게 보이는 모서리에 배치
- 겹침 방지: 글자·Balloon 사각형 + 치수선·보조선·지시선 선분 충돌 검사, 후보 자리 순차 시험, 자리 없으면 생략하고 Result에 개수 표시
- 검증(헤드리스 Chrome): 103 Support × 6 View 142~233회 실행, 글자·Balloon 겹침 0, 5 View 일부에서 Balloon 1~2개 생략
