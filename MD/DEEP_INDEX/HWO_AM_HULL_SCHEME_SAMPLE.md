# AM Hull Scheme(.sch) 샘플 — Deep Index

- Source File: Claude/Source/Scheme/*.sch (13개, 블록 DM222: 222-000, 222-FR68C, 222-FR69A, 222-FR69B, 222-FR70B, 222-FR70C, 222-FR71B, 222-FR71C, 222-TT1A-B1B, 222-TT1A-B1C, 222-TT1A-B2, 232-GR0A, 232-TT1A)
- Scan Date: 2026-11-11 (REV 대조 추가 2026-11-16) · Scan Status: Full (13개 전부, 364문장) · 원본은 클라우드 분석 후 삭제
- Output: OUTPUT/MAPPING/HWO_AM_Hull_Scheme_to_SFD_SDD_Mapping_v01.xlsx · OUTPUT/TECHNICAL/HWO_AM_Scheme_Reader_v01.py

## 형식 (Confirmed)
- ASCII, CRLF. 1행 = 파일 이름. 이후 `KEYWORD, 인자, … ;` 문장, 줄 이어짐 허용. `/` = 구간(경계 요소, 보강재 양 끝). `'이름'` = 다른 패널·곡면·곡선 참조.
- 반복 표기: `LP1(1)6`, `FR68(1)71-1400`, `L150(10)180`, `ST13(1)16`. 위치 기호: FR(Frame), LP(Longitudinal position), P1(이름 점), L130(선체 Longi), ST/SL(다른 패널 보강재), F1(Flange).
- `COM…` 접두 = 주석 처리 문장 (COMWEL, COMHOL, COMSTI, COM).

## 문장 사용 횟수 (Confirmed)
STI 62 · POI 48 · CUT 39 · HOL 29 · WEL 28 · PLA 27 · NOT 26 · CUR 20 · SEA 15 · EXC 15 · PAN 13 · BOU 13 · COMWEL 8 · SHR 7 · FLA 6 · COMHOL 4 · MAR 2 · COMSTI 1 · COM 1

## 내용 (Derived — 반복 펼침)
- 보강재 101, Plate 27, Hole 29, Notch 26, Slot(CUT) 39, Flange 6. Profile: FB(10) 225x15 27개 등, T 용접(43) 625x200x12.5x25 20개 등.
- 대칭(PAN 플래그, 추정): P 좌현 · S 우현 · SBP 양현 대칭 · SP 중심선.

## 외부 참조 (Confirmed)
- 없는 패널: 222-TT1A(9개 패널이 참조), 222-TT1B, 222-GR12A, 232-000, 722-000
- 선체: DMHULL 곡면 + Longi L130~L220, 곡선 DMS81/DMS89
- 위치표: FR 117회, LP 46회 사용 — 표 없음
- 제공자료 선체 IGES: `POC자료/04.선체/DMHULL (H.5485).IGS` = 암호화(DRM)로 읽지 못함; `DM_Hull.igs` = H.5481, EzSHIP IGES, Type 128 NURBS 곡면 36 + Type 126 곡선 37(abt/awl/ast = Buttock/WL/Station)

## SFD/SDD 판정 요약 (Derived)
- Fit: PAN(패널), SEA(Seam/Plate 분할), STI(보강재) · Partial: BOU, PLA, FLA, HOL, NOT, CUT(Slot) · Gap: MAR · 속성만: WEL, EXC, SHR
- FR·LP 표만 있으면 바로 생성: 232-TT1A. 선체 자료 필요 5, 참조 패널 필요 7.
- 코드 대조: Bevel 코드는 모두 있음(0 제외), Hole/Notch Type 있음(HOT 없음), Profile 7개 Size 표준 목록에 없음, Endcut CUT=1140 등 4~5자리 ↔ SBH_ENDCUT_CTRL 2~3자리 체계 대조 필요.

## REV 실형상 대조 (2026-11-16 · Source/RVM/223REV: 222-FR70B.REV, 223-TT1A.REV) — Status: UPDATED
- 결과물: OUTPUT/DEMO/HWO_AM_Hull_Scheme_to_SFD_Demo_v21_CATIA-UI.html (REV 우선 · 근사는 표시 · 「REV 대조」 보기)
- REV 범위: 222 블록은 FR70B 한 장(X 89,320), 223-TT1A는 이웃 블록(X 95,850~116,000 = FR71+1420부터)
- 선체 단면 (바닥에 닿는 횡방향 Plate 아래 외곽, Confirmed): FR70 평저 반폭 14,100 → Y 16,003에서 Z 293 (곡선 빌지) · FR72 17,006 · TB73 18,376 · FR74 19,864 · FR75 20,216
- v20 가정과 차이 (Confirmed/Derived):
  - 평저 반폭 FR70: 가정 14,863(12° 직선 상승) ↔ REV 14,100(곡선)
  - 222-TT1B: 가정 Y 11,040부터 10° 상승 ↔ REV Z 3,000 평탄 (223-TT1A-K1~K3 Z 3000 두께 20, FR70B 윗변 Z 3000) [Derived: 이웃 블록]
  - 222-GR12A: 이름 규칙 LP12 = 11,040 ↔ REV FR70B 안쪽 수직 변 Y 10,126 [Derived]
  - 222-FR70B 경계: 가정 Y 11,040~20,240 · Z 0~4,622 (면적 32.0 m²) ↔ REV Y 10,126~16,225 · Z 0~3,000 (16.6 m², 몰드 외곽), 최대 벗어남 4,537 mm
  - FR70B 실제: 자유변 Y 16,225 (Flange W1), 윗변 Y 13,556~15,405 구간은 Z 2,400까지 잘림, 수직 FB 6개(Y ≈ 11,02x·11,94x·12,86x·13,78x·14,62x·15,39x) + 수평/경사 FB 4개
  - (정정 2026-11-16) REV Slot의 웨브 변은 Y 11,951 · 12,871 · 13,791 … = LP13·LP14·LP15 → L130 = LP13 규칙과 맞음. REV에는 LP12(Y 11,031) Slot·보강재가 하나 더 있고, 판이 Y 16,225에서 끝나 L180 보강재는 없음 (scheme과 리비전 차이 가능)
- 아직 가정/근사로 남는 것: FR67~69 선체(REV 단면 없음), L220·ST22 위치(이름 규칙), 222-TT1A 보강재(232-TT1A 대칭), Seam(REV에 없음)

## v22 (2026-11-16) — Web·Slot 실제 형상
- 결과물: OUTPUT/DEMO/HWO_AM_Hull_Scheme_to_SFD_Demo_v22_CATIA-UI.html
- SDD 모드: REV 패널은 REV 삼각형 그대로 (Plate 구멍·Slot, 끝이 좁아지는 브래킷 Web, Lug, Collar). REV 면 삼각분할을 ear clipping + 구멍 bridge로 수정 (이전 부채꼴 분할은 오목 면이 깨짐)
- REV에만 있는 부재 묶음도 패널로 생성 (223-FR72A·FR74A·FR75A·TB73A·BK72A/B·BX1A·BL4B·TT1A 등 10개)
- Slot 견본 (Derived): FR70B REV 실제 Slot → 같은 CUT 코드 Slot에 적용 — TG%-9 · TG%-8 · STB%-7 (바닥 Longi, 폭 333~335 · 깊이 662~675), STB*-7 (TT Longi, 폭 245 · 깊이 650); 92곳 적용
- 견본 제외: STB-7 · STC* — 빌지 Longi 웨브 위치가 LP 규칙과 어긋나거나(약 240 mm) REV에 해당 Slot이 없음 → 구조상세 표준 Slot 유지

## v23 (2026-11-16) — Slot 형식·파라미터 (SDD 편집 가능 형상 1단계)
- 결과물: OUTPUT/DEMO/HWO_AM_Hull_Scheme_to_SFD_Demo_v23_CATIA-UI.html · OUTPUT/TECHNICAL/HWO_SDD_BuildSpec_DM222_v23_sample.json (데모 「SDD 사양 내보내기」 결과)
- REV Slot 66개 인식 → 형식 + 파라미터 54개 (REV와 최대 ≤ 11.3 mm, 평균 ≤ 1.0 mm), 형식 없음 12개 (빌지 Slot 등, REV 원형 표시)
  - HWO_SLOT_K 30 (웨브 양쪽 틈 + Flange 주머니, 223 Tank top 쪽) · HWO_SLOT_KD 18 (K + 배수 구멍, 223 바닥) · HWO_SLOT_OO 4 / ODO 2 (한쪽 열림, 222 FR70B)
- 파라미터 = 관통 단면(h·bf·tw·tf) 기준 여유값 (예: 223 K — 웨브 틈 1.8 · Flange 아래 55 · 위 50 · 좌우 50 · 끝 R 49) → 단면이 바뀌어도 같은 규칙으로 다시 생성 (규칙 → 다시 생성 편차 ≤ 0.09 mm)
- scheme Slot 82곳에 규칙 적용: STB%-7 · TG%-8 → HWO_SLOT_ODO, STB*-7 → HWO_SLOT_OO (FR70B REV에서). TG%-9 · STB-7 · STC*는 견본 없음 → 구조상세 표준 Slot
- REV 패널 SDD 판 = 몰드 외곽 + 파라미터 Slot (REV 삼각형은 「REV 겹쳐 보기」로 비교). 보강재·브래킷 Web은 아직 REV 삼각형 (파라메트릭 아님)
