```text
Source File: (사용자 첨부 PDF, 21p, "Tribon 도면 Sample + Drawing Symbol Standard", IBM/DS 장표)
Source Type: PDF (PowerPoint 변환)
Scan Status: DEEP_INDEXED
Scan Date: 2026-11-12
Note: 원본 클라우드 사본은 분석 직후 삭제함. 이 문서는 분석 결과만 담음.
Topics: Hull 도면 선 종류, 심볼, Piece Size 표기, 용접 기호, 조립도 심볼
Keywords: Tribon, Hull Structure Drawing, Assembly Drawing, Line type, Weld symbol, Penetration, Seam butt, Compensation
```

# 선체 도면 심볼 작성 기준 (요약)

## 1. 도면 Sample 구성 (p1–7)
- Mid ship Section(Tribon), Block Division, Hull Structure Drawing(FR SEC. 단면, Deck Plan), Assembly Drawing(Plan / Detailed FR41 SEC.)
- Assembly Drawing 상세: 부재명 `-FR41A`, `-BK41B`, piece size, 용접기호 `-S1`/`VS`, 슬롯·manhole, 치수, 컴펜세이션 표기

## 2. 선 종류 (p8–9)
| 선 종류 | 용도 |
|---|---|
| 굵은 실선 | 선체 외판, 판·형강 단면, Web Frame / 앞면 강력 부재(양끝 화살표) |
| 가는 실선 | Seam, Web·Bracket flange 외형, Section line / 앞면 Longi·Frame·Beam, 치수 지시선 |
| 굵은 파선 | Bulkhead, Bracket, Floor, 뒷면 Girder |
| 가는 파선 | 뒷면 구획선 / 뒷면 Longi·Frame·Beam(양끝 화살표) |
| 가는 일점쇄선 | Center line, Symmetry line (Deck plan·Shell expansion에서 대용 가능) |
| 굵은 일점쇄선 | 뒷면 Web frame, Transverse, Girder 등 강력 부재 |
| 가는 이점쇄선 | 가상선, 앞면 구획선 |
| Rail line | 뒷면 W.T./O.T. Bulkhead |

## 3. 부재 끝단 Mark (p10)
Snip `S`, Bracket `B` (뒷면 bracket은 `!B`), Welding 없음 또는 `W`, Clip(Lug) `L`, Lapping `F`

## 4. 형상 심볼 (p11–13)
- Penetration: Cutted stiffener(X 모양), Penetrated stiffener(사선 양방향 화살표)
- Weld line: 외판 일반 Seam butt `///`, Assembly seam butt(빈 삼각형), Block seam butt(채운 삼각형)
- Pillar: `P(A)` 위 / `P(U)` 아래, 원형 또는 H형
- Man/Access/Lighting hole: `가로 * 세로` (예 600*400, 400*600), 원형은 `D500`
- Hatch corner: `A X B ELLIPTICAL (PARABOLIC)`
- Door/Hatch/Engine opening: `가로 X 세로 X R`. Cabin door/Vent: `850 X 1800 X -R`
- Bracket: `A X B X t X FL` (예 500 X 500 X 12.0 X 100FL 또는 (100 X 12FB))

## 5. Piece Size 표기 (p14)
판 두께 `15.0` · Angle `150 X 90 X 9 A`, `200 X 900 X 9/14 A` · Bulb `200 X 100 BP` · Channel `(ㄷ)/CH` · H `(H)` · I `(I)` · Built-up `500 X 12 + 300 X 20 (T)/(L2)/(L3)/(H)`, FL `500 X 11 X 200 FL` · FB `200 X 15 FB` · Pipe `200A X SCH80` · `16 x 16 SB`, `16 RB`, `75 X 37.5 HRB`

## 6. 용접 기호 (p15–18)
- Fillet: 기준선 위 = 화살표 쪽, 아래 = 반대쪽 throat `T`. `R` root opening, `A` bevel angle, `L-P` 단속용접 길이-피치, 꼬리 `[ ]` 특기
- 용접 면: `S` stiffener 쪽(보는 면), `N` 반대쪽. 표기 `-S1`, `-S2`, `VS`, `VN` (같은 판 / 같은 assy 양면 / 다른 assy 양면)
- Butt: `A B C D 2 E F G` = 용접기 종류(A 자동, B 수동, C 복합, S/F 반자동, E 일렉트로슬래그, G 일렉트로가스) + O(편면) + 개선형(I, V, 1/2V, Y, X, K) + 개선 방향 S/N + 양면 개선 시 2/3 깊이 방향 + C(chamfer) + chamfer 면 + flush. 예: `AI`, `AYS`/`AYN`, `SOVS`, `SO1/2VN`, `COVS`

## 7. 조립도 심볼과 Compensation (p19–21)
- 판두께 방향, longi 끝단 6–10 mm 이격, beam flange 반대 방향, mould line = 두께 중앙, 겹침 시 두께 방향, longi 중간 beam 배치
- End compensation: 삼각형 + `4E` (예 `255 – FR120`). Taper margin `nT` (LIM1/3/4 범위)

## 8. 활용 결과물
- OUTPUT/DRAWING/HWO_B21P_FR41_Assembly_Drawing_Sample.pdf / .svg (위 기준 적용 샘플 도면)
