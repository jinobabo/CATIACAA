# pipeSpecData.txt Deep Index — AVEVA 배관 Spec 부품 견본 모델 분석

작성 2026-11-02
- Source: `Source/01.의장SpecCata/pipe/Spec/pipeSpecData.txt` (UTF-8 BOM, CRLF, 7,964줄, 130 KB, 파일 날짜 2025-02-28)
- 표기: **[C]** Confirmed (원문·계산 확인) · **[D]** Derived (도출) · **[E]** Estimate (확인 필요)

## 1. 결론
- **[C] Spec 정의 DATAL이 아닙니다.** `SPEC / SELE / SPCOMPONENT` 요소가 없고, **설계 모델 DATAL**(ZONE → PIPE → BRANCH → 부품)입니다. 각 Spec의 부품을 한 줄로 늘어놓은 **"Spec 부품 견본(sampler)" 모델**로 보입니다(부품 간격 500 mm, 라우팅 아님).
- 그래서 **치수·Bore 표·카탈로그 참조(CATREF)·Connection 정의는 들어 있지 않습니다.** 142NM-EG107 데모의 Flange·Pipe 가정 치수를 이 파일로 대체할 수는 없습니다.
- 대신 얻은 것:
  1. **Spec 43개별 사용 부품 목록**(SPRE 763개) → `OUTPUT/MAPPING/HWO_Pipe_Spec_Component_List_v01.csv`
  2. **Vendor 부품 183개는 카탈로그 SCOMPONENT와 이름으로 연결됨** [C] (SPRE 끝 접미어를 떼면 카탈로그 이름과 일치)
  3. **Spec 부품 코드 안의 Bore 코드 규칙** [D] (예: `PFG3W00`**AA**`2-100` → AA = 100A)
- 표준 부품(FLAN, ELBO, GASK, REDU, BEND 등 580개)은 **이름 규칙이 달라 카탈로그와 연결할 근거가 없습니다.** 연결표는 같은 폴더의 `5485_pipe_spec-list.xlsx`에 있을 것으로 보이지만 **Microsoft RMS(DRM) 암호화**로 읽을 수 없습니다(해제 시도하지 않음).

## 2. 구조 [C]
| 요소 | 개수 | 비고 |
|---|---|---|
| ZONE | 1 | `/PIPE-SPEC-LINE` |
| PIPE | 44 | `/PIPE-SPEC-<Spec>`, `PSPE SPECIFICATION /<Spec>` (Spec 43종 + /CADCHVACSPEC 빈 Pipe) |
| BRANCH | 44 | Pipe당 1개. HPOS/TPOS만 있고 HDIR/TDIR·HBOR·HCON 없음. **19개는 HPOS = TPOS** |
| 부품 | 764 | GASKET 152 · FLANGE 93 · VALVE 84 · TEE 84 · ELBOW 77 · BEND 60 · REDUCER 56 · WELD 53 · OLET 22 · PCOMPONENT 18 · ATTACHMENT 14 · COUPLING 12 · FBLIND 10 · INSTRUMENT 8 · TRAP 5 · UNION 5 · CAP 5 · VTWAY 4 · FILTER 2 |
- 부품 속성은 `POS X … Y … Z …mm`, `SPRE SPCOMPONENT /<Spec>/<code>`, `BUIL/SHOP/DELDSG`뿐입니다. ORI·ANGL·RADI·ARRI/LEAV 없음.
- 부품은 Spec마다 Y 좌표가 다른 줄(예: /JACA3는 Y = −3500)에 X 방향 500 mm 간격으로 놓여 있습니다. → 형상 확인용 견본이며 실제 배관 경로가 아님 [D].
- PIPE·BRANCH 공통 속성: `TEMP -100000degC`, `PRES 0pascal`, `LNTP/DUTY/DSCO/PTSP/INSC unset`, `:USERCRE/:USERMOD`(2025-01-24).

## 3. SPCOMPONENT 이름 규칙
형식 [C]: `/<Spec>/<부품코드>-<Bore>-<접미어>` (3토막 676개, 2토막 72개, 4~5토막 15개)

### 3.1 Bore 코드 [D: 이름 통계]
부품코드 안에 같은 문자 2개로 된 Bore 코드가 들어 있고, 이름의 Bore 값과 일관되게 대응합니다.

| 코드 | 22 | 44 | 55 | 66 | 77 | 88 | 99 | AA | BB | CC | DD | EE | GG | HH | JJ |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Bore (A) | 15 | 25 | 32 | 40 | 50 | 65 | 80 | 100 | 125 | 150 | 200 | 250 | 350 | 400 | 500 |

- 일치율이 높은 코드: 66→40 (60/61), 77→50 (62/62), 99→80 (29/29), DD→200 (12/12). FF(300 추정)는 다른 뜻과 섞여 판단 보류 [E].
- `00 / MM / PP / RR / TT`는 Bore가 아닌 다른 속성(재질·끝단 등) 코드로 보입니다 [E].
- 예: `/JACA3/PFG3W00AAA2-100-FLAN` = PFG(Flange) · 3W00 · **AA(100A)** · 2 / `/JACA3/PPR48PPPAAG-100-BEND` = PPR48PPP · **AA** · G.

### 3.2 카탈로그 연결 [C: 이름 일치]
| 구분 | 개수 | 연결 |
|---|---|---|
| Vendor 부품 (VALVE 82, TEE(STUBON) 71, PCOM 9, INST 8, TRAP 5, VTWAY 4, FILT 2, ATTA 2) | 183 | SPRE 끝 접미어 제거 → 카탈로그 SCOMPONENT 이름과 **정확히 일치** (예: `/YNV/VSTANN325A9-25-YVONFN1` → `/VSTANN325A9-25`, Category `/HSTD-PIPE-VENDOR-YNV-TRAP-YVONFP`) |
| 표준 부품 (GASK 152, FLAN 93, ELBO 77, BEND 60, REDU 56, WELD 52 …) | 580 | **연결 규칙 없음.** 카탈로그는 `PFGJCSMMA-100`(규격 J · 재질 CS · 코드 · 압력등급) 형식, Spec은 `PFG3W00AAA2-100-FLAN` 형식 |
- `BUTTS / BUTTF / SPLIT / GVPT / FILLF`(WELD 계열)는 카탈로그에 해당 이름이 없습니다(용접 기호 계열) [C].

## 4. /JACA3 (142NM-EG107 Spec) [C]
- 부품 56개, Bore 32~250A: WELD 4 · ELBOW 4 · FBLIND 1 · FLANGE 5 · GASKET 12 · PCOMPONENT 4 · BEND 4 · REDUCER 6 · COUPLING 2 · ATTACHMENT 1 · TEE 10 · VALVE 3
- 142NM-EG107이 쓰는 부품:
  | SPRE | 이 파일 | 카탈로그 연결 |
  |---|---|---|
  | `/JACA3/PFG3W00AAA2-100-FLAN` | 있음 (5000, −3500, 0) | 없음 |
  | `/JACA3/PPR48PPPAAG-100-BEND` | 있음 (15500, −3500, 0) | 없음 |
  | `/JACA3/PPR48PPPAA2-100-PIPE` (HSTU) | **없음** — Tube는 견본에 배치되지 않음 | 없음 |
- 연결된 /JACA3 부품은 14개(STUBON Tee 10 + Valve 3 + Attachment 1)뿐입니다.

## 5. 데모 파서 검증 (설계 DATAL 일괄 생성 v03)
실제 AVEVA 설계 DATAL로 처음 시험했습니다.
- [C] 형식 확인: `PSPE SPECIFICATION /x`, `SPRE SPCOMPONENT /x`, `POS X …mm`, ZONE 감싸기 → 모두 정상 파싱. Line 44개.
- 고친 것 (v02 → v03):
  1. 경로가 180° 되돌아가는 코너에서 Tangent 길이가 무한대로 계산되던 문제 → NG "경로가 되돌아감"으로 표시하고 Bend 생략
  2. BORE가 없을 때 100 가정 → **SPRE 이름의 Bore 사용** [D] (이 파일은 BORE/HBOR가 없음)
- 견본 모델이라 41개 Line이 NG(Head = Tail, 되돌아감, 경로 이탈)로 나오는 것이 정상입니다.

## 6. 남은 것 / 필요한 자료
1. **Spec 정의 DATAL** (`NEW SPEC /JACA3 … SPCOMPONENT … CATREF`) 또는 **`5485_pipe_spec-list.xlsx` DRM 해제본(CSV)** → 표준 부품 580개의 카탈로그 연결, 142NM-EG107 Flange·Pipe 실제 치수
2. Tube(`…-PIPE`) 부품의 외경·두께 (Spec의 TUBE 카탈로그)
3. Spec 부품 코드의 Bore 외 자리(3W00, PPP, G/2 등) 의미 → 위 Spec 정의로 확인
