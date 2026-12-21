Source File: Source/01.의장SpecCata/outf/stru/rev/*.rev (샘플 5개), outf/표준/PANE-SPEC.rev, GENSEC-SPEC.rev
Source Type: AVEVA Review text export (.rev, ASCII RVM)
Source Version: AVEVA Marine Outfitting Mk12.1.SP4.43 (HEAD), export 2025-02-26
Scan Status: DEEP_INDEXED (형식 구조)
Scan Date: 2026-11-03
Last Deep Scan Date: 2026-11-16 (UPDATED: Source/RVM/223REV 비표준 REV)
Topics: AVEVA REV, RVM, 철의장 3D 뷰어
Keywords: REV, RVM, CNTB, CNTE, PRIM, COLR, FacetGroup, Primitive

# AVEVA REV (텍스트) 형식 — Confirmed

- UTF-8 (BOM 있음), CRLF. 첫 줄 `HEAD`. 키워드 줄 다음에 항상 버전 줄 `1 1` 또는 `1 2`.
- HEAD(1 2): 프로그램 정보 / 빈 줄(note) / 날짜 / 사용자 / 인코딩(`Unicode UTF-8`)
- MODL(1 1): 프로젝트(예: TTH) / 모델(예: /DESI)
- CNTB(1 2): 이름 1줄 / 위치 3개(mm) / 색 번호 1개. CNTE(1 2)로 닫음. 계층 = SITE → ZONE(/142TM-TRAF 등) → STRU → FRMWORK → SCTN/PANE/FIXING …
- PRIM(1 1): Primitive 번호 1줄 / 행렬 3줄(각 줄 r0 r1 r2 t, 회전부 0.001 배율, t는 m) / Local bbox 2줄(min, max) / 파라미터
  - 파라미터 수: 1 Pyramid 7, 2 Box 3, 3 RectTorus 4, 4 CircTorus 3, 5 EllipDish 2, 6 SphereDish 2, 7 Snout 9, 8 Cylinder 2, 9 Sphere 1, 10 Line 2
  - 11 FacetGroup: 면 수 / 면마다 윤곽 수 / 윤곽마다 꼭짓점 수 / 꼭짓점마다 좌표 줄 + 법선 줄
- COLR(1 1): `번호 R G B` (파일 끝부분)
- `END:` + `1 1`로 끝남
- 바이너리 RVM과 레코드 순서·내용이 같음. 행렬은 바이너리의 column-major 12값을 3행으로 쓴 것.

# 검증 — Confirmed

- 샘플 7개: 생성한 형상 범위가 PRIM bbox 변환 합과 오차 0
- 같은 내용을 바이너리 RVM으로 바꿔 읽은 결과와 삼각형 수·계층·색 번호 동일, 좌표 차이 ≤ 4 µm
- stru/rev 샘플 Primitive: 대부분 11(FacetGroup), 일부 2·4·8·10

# 관련 자료

- outf/stru/data/*.txt = DATAL(INPUT BEGIN / NEW SCTN … SPRE, POSS, POSE). ATT(`:=`) 형식이 아니라 v02 뷰어에는 아직 연결 안 함
- 결과물: OUTPUT/DEMO/HWO_AVEVA_RVM_REV_Directory_SteelOutfitting_3D_Demo_v02_CATIA-UI.html

# 비표준 REV 변형 — Confirmed (2026-11-16, Source/RVM/223REV)

- 222-FR70B.REV, 223-TT1A.REV: HEAD·MODL·COLR·END: 없이 CNTB부터 시작하는 부분 추출본 (v04도 222는 읽음)
- 223-TT1A.REV (2.8 MB, CNTB 144 / CNTE 145 / PRIM 149, 모두 11 FacetGroup)
  1. 맨 앞 `CNTB` / `1 2` 두 줄이 없고 이름 `/TT1A`부터 시작 → v04가 "REV 형식이 아닙니다 (HEAD로 시작하지 않음)"로 NG
  2. CNTB 2곳(5485-223-BX1A-P2, 5485-223-TT1A-P1): 이름 다음에 설명 줄 `HPLATE idsp 2001 of HPANEL /…`가 끼고 위치 줄 대신 `1` → 숫자 파싱 오류
  3. PRIM 사이에 키워드 없는 텍스트 2줄 묶음 2곳 (`SUB_PANEL=223-…-SUB2` / `HPLATE idsp …` / 위치 / 색번호) — CNTB 키워드 없음
- 대응(v05 파서): 첫 줄이 "이름/xyz/색번호" 모양이면 최상위 CNTB로 보정, CNTB 머리줄은 다음 키워드까지 숫자만 모아 마지막 값을 색 번호로, 짝 없는 CNTE 무시, 키워드 밖 텍스트 줄은 건너뛰고 경고. 보정 내역은 결과 패널 "보정해서 읽은 파일"에 표시
- 결과: 223-TT1A 노드 145 · Primitive 149 · 삼각형 17,926, 범위 X 95.85–116.00 / Y 11.06–20.33 / Z 0–3.02 m
- 결과물: OUTPUT/DEMO/HWO_AVEVA_RVM_REV_Directory_SteelOutfitting_3D_Demo_v05_CATIA-UI.html

# OBST / INSU 레코드 — Confirmed (2026-11-19, Source/RVM/Sample from Sunghyun/5444-101*-SUPT.rev)
- OBST(1 1)·INSU(1 1)은 PRIM과 같은 순서(번호 / 행렬 3줄 / bbox 2줄) 다음에 **투명도(%) 1줄**(예: `50`)이 더 있고 그 뒤에 파라미터·FacetGroup이 온다. 이 줄을 안 읽으면 "REV 숫자를 읽을 수 없습니다: OBST"로 실패 (v05 파서도 동일 문제)
- SUPT REV의 OBST = SCTN 부재 외곽 장애물 볼륨(부재와 같은 노드, PRIM과 중복) → 화면 표시·치수 계산에서 제외
- 결과물: OUTPUT/DEMO/HWO_Support_3D_InstallDrawing_Viewer_Demo_v01_CATIA-UI.html (파서 보정 반영)
- v05 영향 (2026-11-19 확인, Sample from Sunghyun 50개 + 223REV 2개, WM-TRAF 25 MB는 업로드 실패로 제외): NG 21개 = 모두 OBST 투명도 줄 미처리 (오류 "REV 숫자를 읽을 수 없습니다: OBST", WM-EQUI만 "CNTE"). OBST가 Box·Cylinder 등 단순 Primitive뿐인 파일(TE-EQUI, TM-INST, TM-OBST, UE-EQUI)은 오류 없이 OK로 나오지만 OBST 형상이 한 칸씩 밀려 잘못 그려짐. 투명도 줄을 읽도록 고친 파서로 52개 모두 OK
- v06 (2026-11-19): OUTPUT/DEMO/HWO_AVEVA_RVM_REV_Directory_3D_Demo_v06_CATIA-UI.html — OBST·INSU 투명도 줄 처리, Load 대화상자 옵션 "OBST·INSU: 숨김(기본)/표시", Result에 OBST·INSU 개수 표시. 확인: REV 23개 화면 로드 NG 0 (파서 단독 25개 OK, 숨김·표시 모두). 바이너리 RVM은 원래 OBST 청크를 건너뛰므로 변화 없음
