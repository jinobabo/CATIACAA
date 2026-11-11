# HWO 배관 카탈로그 → CATIA Native: BuildScript ↔ CAA 매핑 v03

표기: [C] R2026x refman 시그니처·설명으로 확인 · [D] 유도 · [E] 추정. 출처: `Source\win_b64.doc\generated\refman\<Framework>\<interface>.htm`

## 1. BuildScript 레코드

| 레코드 | 예 | CAA 호출 | 근거 |
|---|---|---|---|
| `PARAM PARA5 REAL 205` | 카탈로그 값 | `CATICkeParmFactory::CreateReal` → `CATIParmPublisher::AppendElement` | [C] KnowledgeInterfaces |
| `PARAM PARA3 STRING FASG` | 연결 코드 | `CreateString` | [C] |
| `VAR F1_R F 102.5 (PARA5 + IPAR1) / 2` | 중간값 + 수식 | `CreateReal` + `CATICkeRelationFactory::CreateFormula(name, "", "", out, &inputs, body, root)` | [C] 시그니처 · 반환 CATICkeRelation_var |
| `VAR T3 R … if PARA7 == 0 then PARA6 else PARA7` | IFTRUE | `CreateProgram(…, body = if … { T3 = … } else { T3 = … })` | [C] (Knowledge Advisor 라이선스) |
| `AXIS P1 FASG 40 0,0,0 (-1),0,0` | P-point | 점 `CreatePoint(3×Length)` + `CATIMf3DAxisSystemFactory::CreateAxisSystem(CATICkeParm_var[4][3])` + `CATIPipPartReference::CreatePort(…, CatPipPartPort, "P1", …)` | [C] 3개 모두 |
| `OP PAD F1 0 prof=CIRCLE c=… n=… r=… len=…` | 원통 | 점·방향·선 `CreateLine(pt, dir, start, end, CATGSMSameOrientation)` · 원 `CreateCircle(axisLine, center, radius, FALSE)` · 끝 평면 `CreatePlane(A,B,C,D)` · `CATIPdgUsePrtFactory::CreatePad(profile)` · `CATIPdgUsePrism::ModifyDirection/ModifyStartType(catOffsetLimit)/ModifyEndType(catUpToPlaneLimit)/ModifyEndInit(plane)` | [C] 시그니처, [E] GSD 프로파일 허용 |
| `OP PAD … prof=POLY pts=…;… rads=… len=…` | SBOX, SEXTRUSION | `CreatePolyline(points, radii, NULL_var)` + `CATIGSMUsePolyline::SetClosure(TRUE)` + Pad | [C] ("Radius can be NULL_var") |
| `OP SHAFT … prof=CIRCLE … ax_o ax_d ang` | 엘보 SCTORUS | 원 + 축선 + `CreateShaft` + `CATIPdgUseRevol::ModifyAxis/ModifyStartAngle(0)/ModifyEndAngle` + Formula on `GetEndAngleParm()` | [C] GetEndAngleParm 반환 CATICkeParm_var |
| `OP SHAFT … prof=POLY …` | LSNOUT(동심), SRTORUS, SREVOLUTION | 닫힌 폴리라인 + Shaft | [C] |
| `OP LOFT … c0 c1 n r0 r1` / `lo hi` | 편심 LSNOUT, LPYRAMID | `CATIGSMUseFactory::CreateLoft(sections, guides)` + `CreateCloseSurface(loft)` | [C] |
| `OP SPHERE … c n r lat0 lat1` | SSPHERE, SDSH | 축계(Z = n) + `CreateSphere(center, axis, r, lat0, lat1, 0°, 360°)` + `CreateCloseSurface` | [C] 시그니처, [E] iAxis = 축계 |
| `OP … 1` (neg) | N* 프리미티브 | Pocket / Groove (Loft·Sphere의 제거는 미구현, 보고) | [C] |
| `SKIP …` | 중심선·비간섭 마커, LINE | 만들지 않음 (보고서에 기록) | — |
| Design Table | 카테고리 행 | 탭 구분 텍스트 시트 → `CreateDesignTable(name, comment, path, 1, 0)` → `AddAssociation("PARAk", parm)` → `SetCurrentConfiguration(row + 2)` | [C] 시그니처, [D] 행 번호 |

## 2. 형상 입력 파라미터 규칙

| 입력 | 파라미터 | Formula |
|---|---|---|
| 좌표, 반지름, 길이 | `CreateLength(name, mm/1000)` | `<VAR> * 1mm` |
| 각도 | `CreateAngle(name, rad)` | `<VAR> * 1deg` |
| 방향 성분, 평면 A·B·C | `CreateReal` | `<VAR>` |
| 끝 평면 D | `CreateLength` | `(nx*px + ny*py + nz*pz + L) * 1mm` |
| 축계 Y, Z 성분 | `CreateReal` | ref×p 정규화식 (p = 주 방향): ref = Z, 단 |pz| ≥ 0.9이면 X |

숫자 토큰은 Formula 없이 값만 (예: `0`, `(-1)`). 축계 12개 파라미터는 부모가 없어야 함 [C] → 매번 새로 만들어 넘김.

## 3. DATAL 수식 → CATIA Knowledgeware

| DATAL | CATIA |
|---|---|
| `ATTRIB PARA[n]`, `PARAM n` | `PARAn` |
| `ATTRIB IPAR[n]`, `IPARAM n` | `IPARn` |
| `DDANGLE`, `ATTRIB ANGL` | `ANGL` |
| `DDRADIUS` | `DDRADIUS` |
| `TANF a b` | `a * tan(b / 2 * 1deg)` |
| `SIN(x)` / `ATAN(x)` | `sin(x * 1deg)` / `atan(x) / 1deg` |
| `POW(a,b)`, `SQRT`, `ABS`, `MAX`, `MIN` | `a ** b`, `sqrt`, `abs`, `max`, `min` |
| `IFTRUE(c, a, b)` | Rule |
| 음수 높이 등 방향 처리 | `min(h, 0)`, `abs(h)` 로 수식화 (행마다 부호가 달라도 같은 부품) |
| 토러스(엘보) 중심·반경 | 두 P-point 축의 교점 공식 → 중간 파라미터 `T<n>`, `F<k>_C_*`, `F<k>_ANG` |

## 4. 패밀리 분리가 필요한 카테고리 (results/family_split.json)

FBLI P5312S 3종 (크기에 따라 손잡이가 0 크기), VBPUSA 3종 (행마다 다른 형상), REDU P5331S-CON·VALV P5102S·TRAP P5911S-16K·VALV P5216S-U-5K (일부 행 DATAL 오류).
명령은 주 구조의 행만 Design Table에 넣고 나머지 행 이름을 보고서에 적음.

---
## v04 추가 — DATAL Directory 열기 ↔ CAA

| 기능 | CAA (R2026x refman) | 근거 |
|---|---|---|
| 폴더 선택 대화상자 | `CATDlgFile(CATDialog*, const CATString&, CATDlgStyle)` 스타일 `CATDlgWndModal \| CATDlgFolderChooser`; `SetDirectory`, `GetSelection(CATUnicodeString&)`, `GetDirectory` | [C] Dialog/class_CATDlgFile (module DI0PANV2) |
| 폴더 목록 | `CATOpenDirectory(const char*, CATDirectory*)`, `CATReadDirectory(CATDirectory*, CATDirectoryEntry*, int* oEndOfDir)`, `CATCloseDirectory`, `CATDirectoryEntry::name[CATMaxPathSize]` | [C] System (CATLib.h) |
| 하위 폴더 판정 | 항목 경로를 `CATOpenDirectory`로 열 수 있으면 폴더 | [D] 문서화된 함수만 사용 |
| 패밀리·컴포넌트 선택 | `CATDlgDialog(…, CATDlgWndModal \| CATDlgWndBtnOKCancel \| CATDlgGridLayout)`, `CATDlgCombo`(`SetLine`, `ClearLine`, `SetSelect`, `GetSelect`, `GetComboSelectNotification`, 스타일 `CATDlgCmbDropDown`), `CATDlgEditor`(`CATDlgEdtReadOnly \| CATDlgEdtMultiline`, `SetText`, `SetVisibleTextHeight`), `CATDlgLabel`, `CATDialog::SetGridConstraints/SetTitle` | [C] 각 클래스 페이지 · `CATDlgGridLayout`, `CATGRID_*` 상수 [E] |
| 결과 표시 | `CATDlgNotify::DisplayBlocked` (v03과 같음) | [C] |
| 파일 종류 판정·로드 | HWOCataFolder (C++ 표준 라이브러리, CAA 무관) | 브라우저 데모 v04와 같은 규칙 |

규칙: 확장자 *.txt *.datal *.dat *.mac → 첫 `NEW CATEGORY`가 있으면 카탈로그, `NEW SCOMPONENT/PTSET/GMSET/DTSET`만 있으면 참조 Set, `NEW SPEC/SPCOMPONENT`는 Spec, `NEW PIPE/BRANCH/ZONE/SITE`는 설계 DATAL, 그 밖은 제외. 카탈로그 + 참조 Set 파일을 경로 정렬 순서로 한 Catalogue에 읽음(OLD 블록·Set 이름이 파일 사이에서 풀림). 행이 있는 카테고리만 GTYP → 파일 이름 → 카테고리 이름 순으로 표시.
