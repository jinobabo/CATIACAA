# HWOSchemeImport CAA v01 — Scheme → SFD/SDD 매핑 · 근거 · 첫 실행 체크리스트

근거 표시: **[C]** refman 확인 (Source/win_b64.doc/generated/refman, 2026-11-19 재확인 포함) · **[D]** 도출 · **[E]** 추정(첫 실행에서 확인) · **[A]** 가정

## 1. Scheme 문장 → 코어 결과 (데모 v24와 결과 같음)

| Scheme | 코어 결과 | 비고 |
|---|---|---|
| PAN X/Y/Z=, P/S/SP/SBP | 패널 평면, 좌·우현 | FR / LP 값은 GenTab 표, 소수 FR은 보간 |
| BOU (평면·곡선·SUR='DMHULL'·CRO 보강재) | 경계 다각형 | 선체 = 근사 선체 단면 (X 평면) / 근사 평저 끝선 (Z=0) [A] |
| CUR / POI (INT, CRO, COR) | 곡선·점 | 여러 구간 곡선은 첫 구간 직선 근사 또는 생략 (데모와 같음) |
| SEA | Seam 선 → 판 분할 | |
| PLA MAT/QUA/MSI/POS | 판 (두께·재질·몰드 쪽) | |
| STI (TAG, LIM/M1, 경사, 다른 패널 보강재 사이) | 보강재 (몰드선 a→b, SID 방향, 단면) | v24 몰드(두께) 쪽: 축 + 방향, Y축이면 CL 기준 바깥쪽, REV면 반대 |
| FLA LIM= | 경계 따라 Flange 경로 | |
| HOL (U/V, 보강재 옆, 경계 LIM) | 구멍 중심·크기·방향 | |
| CUT | SDD Slot (관통 보강재·단면·구조상세 표준 크기) | slot_rules.json이 있으면 K/KD/OO/ODO 규칙으로 폭·깊이 다시 계산 |
| STI CUT= / CON= | Endcut (끝·코드) | |
| NOT R/KS COR= | 코너 Notch | 보고만 함 |
| (참조만 있는 패널) | 대칭 가정 패널 (232↔222) · Floor 복사 (FR68~71) | 기본은 생성하지 않음 (includeAssumed) |

## 2. 생성 계획 → CATIA (SFD / SDD)

| 요청 | SFD (HWOSchSfdBuilderCAA) | SDD (HWOSchSddBuilderCAA) | 근거 |
|---|---|---|---|
| 평면 (축 평면) | SRS 평면(좌표 변환 후 거리 ≤ tol) 없으면 `CreatePlane(A,B,C,D)` 참조면 | 같음 (SRS 제품 / HWO_SDD_Ref 제품) | [C] v05.1 bridge |
| 평면 (경사 경계) | 경계 선 + 패널 법선으로 정한 평면, `CreatePlane(A,B,C,D)` | 같음 | [C]/[D] |
| 패널 | `CATISfdUseFunctionFactory::CreatePanel(dest, panel, iConcaveMode)` → 지지면, Limit N개 | `CreateProductPanel` (v05.1) | [C] |
| Limit 방향 | 패널 안쪽이 Limit 평면 법선 + 쪽이면 `StrSameOrientation`, 아니면 `StrInvertOrientation` | `SetOrientation(o, index)` | **[E]** Same/Invert 의미, SDD index 0/1 기준 |
| 오목 패널 | iConcaveMode = TRUE (Concave Limit, advanced) | — | [C] |
| Seam · 판 | `SetCuttingElements` → `Run` → `GetPlates`, 판 bbox 중심으로 scheme 판을 찾아 `GetThickness`·`SetThrowOrientation`·`SetMaterial` | `GeneratePlates` (판별 두께 미지정, 보고) | [C] / [D] |
| 두께 방향 | MSI 쪽 (BOT→Zm, TOP→Zp, PS→Yp, SB→Ym, AFT→Xm, FOR→Xp) | 같음 | **[D]** 222-000 바닥 외판 MSI=BOT → HWO 확인 |
| 보강재 | 몰드선 참조선(`CreatePoint`+`CreateLine`) + On Curve (`SetReference(DMS)`, `SetCurve`) | On Curve (제품), 참조선 끝 = 길이 | [C] v05.1 |
| 보강재 방향 | Web = SID (`StrGlobalOrientation_*`), Anchor = 몰드 쪽 `catStrWebSideLeft/Right`, L 단면 Flange = 몰드 쪽 | 같음 | **[E]** Left/Right 판정 (invertAnchor) |
| 단면 이름 | section_map.csv (기본: 라벨에서 공백 제거) | 같음 | **[A]** HWO 카탈로그 이름 필요 |
| Flange | 경계 구간마다 FB 보강재 (Web = 패널 법선) | 같음 | **[A]** `CATIStrUseFlangeMngt`(판 Edge 선택 필요)는 v02 |
| Opening | `CreatePolyline()` + `CreatePoint(double*)` + `InsertElement` + `SetClosure(TRUE)` → `AddOpening(op, catStrOpening3DObject)` → `SetIntersectingElement(contour)` | 같음 (3-arg `SetIntersectingElement(feat, occ, occ)`) | [C] 시그니처, **[E]** 점 좌표 단위(mm)·InsertElement index 시작 |
| Opening 모양 | 원(w=h, 24점) / 장공(양 끝 반원) 다각형 | 같음 | [A] AM HOL 형식(D·L 등) → 표준 Contour 매핑은 v02 |
| Slot | `CATIStrUseSlotMngt::AddSlot` → `CATIStrUseSlot::SetPenetratingProfile` → `CATIStrUseDetailFeature::InitByName(slot 이름)` (실패 시 `SetType`) + HWO 파라미터를 문자열 파라미터로 기록 | 같음 (SDD 함수) | [C] 시그니처, **[E]** Slot의 InitByName / 파라미터 반영 |
| 관통 보강재 찾기 | 다른 패널 보강재 이름 (ST / SL / LP tok), 선체 Longi(DMHULL Lnnn) = Z=0 패널의 LPnn 보강재 | 같음 | [D] 데모 profByLP와 같은 규칙 |
| Endcut | `CATIStrUseEndcutMngt::AddEndcut(catStrProfileStart/End, ec)` → `InitByName(endcut 이름)` | 같음 | [C] (Endcut Table 첫 열) |
| Corner Notch · Collar(PO1/PO2) | 보고만 함 | 같음 | Scallop / Collar 위치 전략 미확인 |
| 트랜잭션 | v05.1 Begin/EndTransaction (실패해도 만든 것은 유지, 보고서에 FAIL) | 같음 | |

## 3. 입력 파일 형식

- `GenTab_FR.csv`: `PROJ_NO,FR,X_VALUE` (FR 정수) · `GenTab_LP.csv`: `LOC,LP,VALUE` (LOC = Y / Z)
- `slot_rules.json`: `{ "<AM CUT 코드>": { "rule": {fam, model, webClear, flangeLow, flangeTop, flangeL, flangeR, r, c, drain, open, lobe}, "fam": "HWO_SLOT_ODO", "src": … } }` 또는 데모 BuildSpec 전체
- `*_map.csv`: `key,value` (머리글 한 줄과 `#` 줄은 무시)

## 4. 출력 (`%TEMP%\HWO_Scheme\`)

- `<BLO>_report.csv`: 패널별 상태 · 개수 · 첫 사유
- `<BLO>_buildspec.json`: SDD 사양 v0.2 (데모 v0.1에 Seam·Opening·Flange·Notch·순서 추가)
- `<BLO>_plan.csv`: 생성 요청별 OK / SKIP / FAIL + 메시지

## 5. 첫 RADE 빌드 · CATIA 실행 체크리스트 [E]

| # | 확인 | 어떻게 | 틀리면 |
|---|---|---|---|
| E1 | `CATUnicodeString::BuildFromUTF8(const char*, size_t)` const 여부 | 컴파일 | `(char*)` 캐스트 |
| E2 | Limit `StrSame/InvertOrientation`이 "법선 + 쪽 남김"인지 | 222-000 (사각형 4 Limit) Check → SFD | HWOSchApiBridge::CreatePanelPoly에서 부호 반대 |
| E3 | SDD `SetOrientation(o, index)` index 0부터인지 | SDD 패널 1개 | SetLimitSides에서 i+1 |
| E4 | 오목 패널(222-FR70C/71C 브래킷 곡선 18 Limit) iConcaveMode 결과 | 형상 확인 | 곡선 구간을 GSD Polyline + Extrude 1장으로 묶는 방식(v02) |
| E5 | 판 bbox 중심 → scheme 판 매칭 (Seam 2개 이상 패널) | 222-000 판 5장 두께 | 판 매칭을 Seam 순서 기준으로 |
| E6 | 두께 방향 = MSI 쪽 | 222-000 바닥 외판이 Z=0 아래로 | msiThrowToMsiSide=false |
| E7 | Anchor Left/Right | 222-000 Longi 웨브가 몰드선 기준 맞는 쪽에 | invertAnchor=true |
| E8 | `CreatePoint(double*)` 단위(mm), `InsertElement` index 시작 | Opening 1개 | 1000으로 나눔 / index 0 |
| E9 | Slot `InitByName` 이름 체계 | SDD Slot 1개 + slot_map | `SetType`만 사용, Data Setup 이름 확인 |
| E10 | Endcut 이름 (endcut_map) | SDD 보강재 1개 끝 | Data Setup Endcut Table 첫 열 값 |
| E11 | 단면 이름 (section_map) | 보강재 생성 실패 메시지(section …) | HWO 단면 카탈로그 이름으로 채움 |
| E12 | SDD 참조 제품 `HWO_SDD_Ref`, CAADoc 샘플 모듈 (v05.1과 같음) | SDD 실행 | Imakefile `HWO_CAASDD_SAMPLES_MODULE` |
