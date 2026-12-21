```text
Source File: HSTD-PIPE-FLAN-BWD-B16.5-WN-RTJ.txt (chat upload, AVEVA Paragon catalogue DATAL, 892 lines)
Source Type: AVEVA (PDMS/E3D) Paragon DATAL text
Source Version: :USERMOD up to 2023-11-06
Scan Status: DEEP_INDEXED (this category)
Scan Date: 2026-10-31
Last Deep Scan Date: 2026-10-31
Topics: AVEVA DATAL, Paragon catalogue, Piping component, CATIA Native part, Design Table, Logical Port
Keywords: CATEGORY, SCOMPONENT, GMSET, PTSET, DTSET, SCYLINDER, LSNOUT, PTAXIS, PTCAR, PARA, IPAR, BLRF, FLAN, WN RTJ, B16.5
```

# AVEVA Paragon DATAL: 구조와 CATIA 매핑 (재스캔 방지 캐시)

## 1. 형식 [C]
- `INPUT BEGIN` / `INPUT END` / `INPUT FINISH`로 감쌉니다. `NEW <TYPE> [/name] … END`는 중첩되고, `OLD <TYPE> /name`은 앞에서 만든 요소에 속성(참조)을 덧붙입니다.
- 줄 끝 `$`는 다음 줄로 이어진다는 뜻입니다(PARA 목록).
- 식은 괄호로 묶습니다: `( ATTRIB PARA[5 ] + ATTRIB IPAR[1 ] )`. `PARAM n`은 PARA[n]입니다. 사칙연산과 단항 `-`를 씁니다.
- 요소:
  - CATEGORY: GTYP
  - DTSET/DATA: DKEY, PTYP, PPRO, DPRO, PURP, DTIT
  - TEXT: STEX = PARA 설명
  - PTSET: PTAXIS(NUMB, PCON, PBOR, PDIS, PAXI) / PTCAR(PX, PY, PZ, PTCDI)
  - GMSET:
    - SCYLINDER(PDIS, PDIA, PHEI, PAXI, CLFL, TUFL)
    - LSNOUT(PTDI, PBDI, PTDM, PBDM, PAAX, POFF)
    - LINE(SETP, OBST, LEVE)
  - SCOMPONENT: DESC, GTYP, PARA
  - OLD SCOMPONENT: PTRE, GMRE, DTRE, BLRF
- 축 표기: `PAXI -P1`은 P1 방향의 반대입니다. P1 = −X이므로 +X가 됩니다.

## 2. CATIA 매핑 규칙 [D]
- 같은 축의 SCYLINDER와 LSNOUT 연속 → 회전 단면 Sketch 1개 + Shaft (`CATIPdgUsePrtFactory::CreateShaft` [C])
- PTAXIS → Piping Port (`CATIPipPartReference::CreatePort` [C])
- LINE(OBST 0) → 3D가 아니라 도면 심볼
- IPAR → 단열 파라미터, 강재 형상에서는 0
- SCOMPONENT PARA → Design Table 행

## 3. 이 Category의 결과
- 부품 45개 / 치수 그룹 22개 / 데이터 점검 17건 (PCD < Hub 6, DESC 없음 10, 치수 확인 1)
- Output:
  - OUTPUT/ANALYSIS/HSTD-PIPE-FLAN-BWD-B16.5-WN-RTJ_DATAL_to_CATIA_Analysis_v01.md
  - OUTPUT/MAPPING/HSTD-PIPE-FLAN-BWD-B16.5-WN-RTJ_CATIA_DesignTable_v01.csv
  - OUTPUT/DEMO/HWO_AVEVA_DATAL_Flange_Native_Demo_v01_CATIA-UI.html

## 4. 미스캔 (필요할 때 Deep Index)
- 다른 Paragon 도형: SBOX, SDISH, SCONE, STORUS, SRTORUS, SSPHERE, SEXTRUSION, SREVOLUTION, SSLCYLINDER, NGMSET(음형상)
- BTSET(볼트 세트) 내용, Connection code 정의(CCTA/COCO 표)
- CAA: Design Table 연결, 카탈로그 Family 등록 API

## 5. 설계 모델 DATAL (2026-10-31, PIPE /142NM-EG107)
- Source: `142NM-EG107.txt` (채팅 첨부) — 카탈로그가 아니라 설계 모델 계층(PIPE / BRANCH / FLANGE / BEND / PSLIST·PSPOOL / PPLIST·PPIECE)
- [C] 속성: HPOS/TPOS, HDIR/TDIR(`-X 5 Z` = −X에서 Z 쪽으로 5°), HBOR/TBOR, HCON/TCON, HSTU, PSPE, 부품 POS / ORI(`Y is … and Z is …`) / SPRE / LSTU / ARRI / LEAV / ANGL / RADI, :ISOSHIPCOORD(FR/LP), :PFBendAct(Feed / Rotation / Bend 반복), :PFCutLength
- [C: 계산] BEND POS = 직선 축 교점(코너점). 복원 결과 Bend 각도, Feed 1848.7, Rotation 180°, Cut length 3045가 일치 (Flange 공제 약 9 mm는 [D])
- Output: OUTPUT/ANALYSIS/142NM-EG107_DesignDATAL_to_CATIA_Analysis_v01.md

## 6. 카탈로그 → CATIA 파라메트릭 변환 (2026-10-31, v02)
- [C] 수식은 AST로 보관 (`tools/paragon.py` v02 `ast_of`/`ev`). v01 계산값과 24,381개 덤프가 바이트 단위로 동일.
- [C] JS 포팅 `paragon_eval.js`: Python 결과와 24,381개 모두 일치 (최대 수치차 0).
- [C] CATIA 수식 변환 `catia_formula`: formula 7,483 · 상수 6,723 · 방향 2,874 · Rule(IFTRUE) 4. 변환된 수식 14,284개를 다시 계산해 원 값과 모두 일치.
- 변환 규칙: PARAn → Real 파라미터 `PARAn`, 치수 = `(수식) * 1mm`, SIN(x) → `sin(x * 1deg)`, ATAN → `atan(x) / 1deg`, TANF a b → `a * tan(b * 1deg / 2)`, POW → `**`, IFTRUE → CATIA Rule.
- [E] 빠진 PAXI = Y (B16.9 TEE P3 등). 표준 각도가 아닌 'Angle' PARA는 무시하고 ANGL = 90. DDRADIUS = PARA 'Radius', 없으면 1.5 × PARA[2]. `unset` = 0. IPAR = 0.
- 패밀리 구조: PTSET/GMSET/DTSET은 카테고리 단위로 공유 → CATIA는 수식 1벌 + Design Table(SCOMPONENT 행).
- 미확인: CATIA에서의 단위 검사(Real × 1mm), round/atan2 함수 이름, SREVOLUTION 축 방향.

## 7. C++ 코어 + CAA 빌더 (2026-10-31, v03)
- [C] 패키지 `OUTPUT/TECHNICAL/HWOCataImport_CAA_v03.zip`. C++ 코어(HWOCataCore)는 Python과 all.plan(14.9MB), all.build(39.2MB)가 24,381개 모두 바이트 동일.
- BuildScript = PARAM / VAR(Formula·Rule) / AXIS / OP(PAD, SHAFT, LOFT, SPHERE). 형상 입력은 모두 파라미터 + Formula.
- [C] refman 사실: `CATIPdgUsePrism::GetEndOffset()`는 double 반환 → Pad 길이는 up-to-plane(방정식 평면)으로 파라메트릭화. `CATIPdgUseRevol::GetEndAngleParm()`은 CATICkeParm_var. `CreateAxisSystem(CATICkeParm_var[4][3])`은 부모 없는 파라미터 12개. `CreatePort(point, X, Z, CatPipPartPort, name, out)`은 X·Z가 직교하지 않으면 E_INVALIDARG. `CATCkeListOfParm` = `CATLISTV(CATBaseUnknown_var)*`.
- 검증: 파라메트릭(PARA×1.03, ANGL+7) 24,142 일치·불일치 0. 패밀리 121/131 단일 구조. Mock 빌드 24,381 실패 0.
- 미확인 [E]: 팩토리 QI, CatLimitMode 헤더, GSD 프로파일로 Pad/Shaft 허용, 피처 자동 삽입, Connector 수식 연동 없음.

## 8. 설계 DATAL Directory 일괄 생성 (2026-11-02, 데모 v02)
- Output: OUTPUT/DEMO/HWO_AVEVA_DesignDATAL_Directory_Batch_Piping_Demo_v02_CATIA-UI.html (폴더 지정 → 폴더 안 설계 DATAL 전체 파싱 → Native Piping 일괄 생성 시뮬레이션, Report CSV / Build plan JSON 내보내기)
- 범용 파서 [D]: NEW/OLD … END 중첩, 줄 끝 `$` 이어쓰기, 좌표 X/Y/Z 또는 E/W/N/S/U/D(mm·m), 방향 `A 각 B 각 C` 연쇄, UTF-8 실패 시 CP949. 카탈로그(CATEGORY)·Spec DATAL은 자동 제외.
- 경로 복원: HPOS → BEND/ELBO POS(코너점) → TPOS. RADI 없으면 ELBO 1.5D, BEND 3D [E]. Pipe piece = BEND·ATTA 외 부품에서 절단, Flange 공제 9 mm [D: /142NM-EG107].
- 검증 [C: 계산]: 재구성 샘플에서 v01 값 재현 (Feed 189.5 / 1848.7, Rotation 180°, Bend 30°, Cut 3044.91 ≈ 3045).
- 미확인: 실제 설계 DATAL 여러 개의 줄 형식(HPOS 표기, PPIECE 위치), TEE 분기 Branch의 HREF 표기.
- 2026-11-02 v03: 실제 설계 DATAL(Source/…/pipe/Spec/pipeSpecData.txt)로 파서 검증. 180° 되돌아가는 코너 처리, BORE 없으면 SPRE 이름의 Bore 사용. 상세: DEEP_INDEX/AVEVA_PIPE_SPEC_DATA.md
