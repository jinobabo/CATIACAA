# HWOSchemeImport CAA v01 — AM Hull Scheme(.sch) → 3DEXPERIENCE SFD / SDD

데모 `HWO_AM_Hull_Scheme_to_SFD_Demo_v23/v24_CATIA-UI`의 Scheme 해석 로직을 C++로 옮기고, CATIA 명령에서 SFD·SDD 객체를 만드는 CAA 프레임워크입니다.

- **범위 (사용자 결정 2026-11-19)**: SFD + SDD, Scheme 해석은 C++에서 직접 수행
- **제외**: REV(AVEVA Review) 읽기·대조, IGES 선체, 단면도(Drafting). 데모에서 REV를 끈 상태와 같은 결과를 냅니다. 선체 경계는 근사 선체(Frame별 평저 반폭 + 상승각)를 씁니다.
- **상태**: C++ 코어는 데모 JS와 결과가 같음을 확인했습니다(아래 검증). CATIA 쪽은 refman 시그니처 기준으로 스텁 컴파일만 통과했고, RADE 빌드와 CATIA 실행은 아직입니다.

## 1. 구성

```
HWOSchemeImport.edu/
  ProtectedInterfaces/  HWOSchCore.h      코어 API (읽기 · 위치표 · 해석 · Slot 규칙 · JSON/CSV 출력)
                        HWOSchPlanner.h   해석 결과 → 생성 요청 순서 (ISchBuilder) · 드라이런 빌더
  HWOSchemeCore.m/      순수 C++14 (CAA 헤더 없음)
     HWOSchBase.cpp       JS 호환 숫자·문자열, statements/attrs/expand, GenTab CSV, 단면(PRO)
     HWOSchResolver.cpp   scheme_core.js resolveAll 이식 (경계·Seam·Plate·보강재·Flange·Opening·SDD Slot/Endcut/Notch, 생성 순서, 대칭·복사 가정 패널)
     HWOSchSlotJson.cpp   slot_param.js fromRule/generate/genLobe, slot_rules.json, 비교용 dump, BuildSpec JSON v0.2, 보고서 CSV
     HWOSchPlanner.cpp    생성 계획 (지지면·Limit 평면·Seam·판 두께·보강재·Flange·Opening·Slot·Endcut)
  HWOSchemeCAA.m/       CATIA 쪽
     HWOSchApiBridge      새 CAA 호출 (다각형 Panel, 판별 두께, 닫힌 윤곽 + 3D Object Opening, Slot, Endcut)
     HWOSchBuilderCAA     ISchBuilder 구현 2개: SFD(UI-active SFD 3D Part) / SDD(현재 SDD Assembly)
     HWOSchemeCmd         명령 3개: Scheme Check / Scheme to SFD / Scheme to SDD
     HWOSchemeAddin       툴바 "HWO AM Scheme"
     HWOSfdApiBridge · HWOSddApiBridge · HWOSddNav   ← HWOSfdImport v05.1 복사본 (변경 없음)
  CNext/ (dico, CATNls) · IdentityCard/
sample/   설정 폴더 예 (DM222): GenTab_FR.csv · GenTab_LP.csv · slot_rules.json · *_map.csv · hwo_scheme_options.txt
ref/      데모 v24에서 뽑은 JS 코어(scheme_core.js · slot_param.js) + js_ref.js (비교 기준)
test/     scheme_check_main.cpp · plan_main.cpp · compare_dump.py · run_parity.sh · Makefile
          caa_refman_stubs/ (refman 시그니처 스텁 + check.sh) · results/ (검증 결과)
```

## 2. CATIA에서 쓰는 법

1. **설정 폴더 준비**: `sample/`을 복사해 블록별로 맞춥니다. 환경변수 `HWO_SCHEME_CONFIG`에 그 폴더를 지정하면, scheme 원본 폴더(Source\Scheme)에는 아무것도 쓰지 않습니다.
   - `GenTab_FR.csv` / `GenTab_LP.csv`(필수): GenTab xlsx를 CSV로 저장한 것. 머리글은 `PROJ_NO,FR,X_VALUE` / `LOC,LP,VALUE`
   - `slot_rules.json`: 데모의 「SDD 사양 내보내기」 JSON 전체 또는 그 안의 `slotTypes`(K / KD / OO / ODO 규칙)
   - `section_map.csv`: AM 단면 라벨 → CATIA Section 이름. 기본값은 공백을 뺀 라벨이므로 **HWO 단면 카탈로그 이름으로 채워야 합니다.**
   - `endcut_map.csv`: AM Endcut 형식(CUT= 첫 숫자) → Data Setup Endcut 이름. 비어 있으면 Endcut을 만들지 않고 보고만 합니다.
   - `slot_map.csv` / `material_map.csv` / `hwo_scheme_options.txt`: 3절 참조
2. **명령 실행**: 툴바 **HWO AM Scheme**에서 명령을 고르고, 블록 폴더의 `.sch` 아무거나 선택합니다(그 폴더의 `.sch` 전체를 읽음).
   - **Scheme Check**: 해석과 계획만 합니다. 아무것도 만들지 않습니다.
   - **Scheme to SFD**: SFD 3D Part를 UI-active로 만든 뒤 실행합니다.
   - **Scheme to SDD**: SDD Assembly를 연 뒤 실행합니다. 참조 형상용 3D Shape `HWO_SDD_Ref`가 필요합니다(v05.1과 같음).
3. **결과 파일**: `%TEMP%\HWO_Scheme\<BLO>_report.csv` · `_buildspec.json` · `_plan.csv`(+ Check는 `_plan_log.txt`). 화면에는 요약과 SKIP/FAIL 25줄을 띄웁니다.

## 3. 옵션 (`hwo_scheme_options.txt`, key=value)

| 키 | 기본 | 뜻 |
|---|---|---|
| includeAssumed | false | 대칭(232↔222)·복사(Floor) **가정 패널**도 생성 |
| skipApprox | false | 근사 선체·이름 규칙을 쓴 패널은 건너뜀 |
| openings / flanges | true | HOL → Opening, FLA → 경계 따라 FB 보강재 |
| slots / endcuts | SDD만 true | CUT → Slot, STI CUT= → Endcut(endcut_map에 있는 형식만) |
| msiThrowToMsiSide | true | 판 두께 방향 = MSI 쪽 (222-000 바닥 외판 MSI=BOT → −Z) [D] |
| invertAnchor | false | 첫 실행에서 웨브가 몰드선 반대쪽에 붙으면 true |
| tol | 0.5 | mm (평면 판정, SRS 평면 일치) |

## 4. 검증 (2026-11-19, 클라우드)

| 항목 | 결과 |
|---|---|
| C++ 코어 vs 데모 v24 JS 코어 · 실제 `Source\Scheme` 13개(CRLF) | approx on/off × Slot 규칙 on/off 4회 모두 **차이 0** (숫자 12,500개 최대 상대오차 4e-16, 상태·사유·가정 문장 전부 같음) — `test/results/parity_real_Source_Scheme.txt` |
| 일부 파일만 넣은 경우 6종 × 4 = 24회 | 모두 **차이 0** (자료 필요·참조 패널 없음 경로 포함) — `parity_variants.txt` |
| AddressSanitizer / UBSan | 12회 실행 오류 0 |
| 생성 계획 (드라이런, DM222) | SFD: 패널 12 · 판 29 · 보강재 98 · Flange 36 · Opening 142 · 실패 0 / SDD: + Slot 24 (나머지 36은 관통 보강재가 가정 패널·선체 바깥) · Endcut은 매핑 후 생성 — `DM222_plan_*.csv` |
| CAA 계층 스텁 컴파일 | `test/caa_refman_stubs/check.sh` → STUB CHECK OK (새 인터페이스는 refman `L1Class.txt`·인터페이스 페이지에서 옮긴 시그니처) |

이식 중 찾아 고친 문제 2건:
- C++ 함수 인자 평가 순서 때문에 오류 메시지 순서가 데모와 달랐습니다.
- 임시 vector를 가리키는 포인터가 남아 있었습니다.

두 건 모두 비교와 Sanitizer로 찾았습니다.

## 5. 다시 검증하기

```
cd test && make            # scheme_check, plan
./run_parity.sh "<Source\Scheme 경로>" ../sample      # g++ · node · python3 필요
./plan "<Source\Scheme>" ../sample SDD plan.csv log.txt
caa_refman_stubs/check.sh
```

## 6. 다음 단계

1. RADE 빌드 → `MAPPING.md` 5절의 [E] 체크리스트를 첫 실행에서 확인. 빌드 로그와 화면을 주시면 v02로 보정합니다.
2. 받을 자료: HWO 단면 카탈로그 이름, Data Setup Endcut / Slot 이름, SRS 평면 이름 규칙, 222-TT1A / 222-TT1B / 222-GR12A scheme(없어서 가정·근사로 처리 중)
3. REV 대조와 단면도 생성은 이번 범위 밖입니다. 필요하면 v02에서 코어에 추가합니다(데모 RevRef·도면 로직).
