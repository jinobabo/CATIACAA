# HWOSectionBuilder CAA v01 — HWO Profile Section 카탈로그 반자동 생성

목적: Structure Section(Section Standard = HWO) 껍데기를 사람이 만들면, CAA가 그 안에 **파라미터 · 구속된 단면 스케치 · Section Key 이름 · 보조 수식 · Design Table 연결**을 채운다.
Resolve(Components Family), Simplified Representation, Anchor Point는 공개 API가 없어 사람이 한다.

- 대상: 3DEXPERIENCE R2026x, Shape 18종 / 401 Size (`data/DT_HWO_<SHAPE>.txt`)
- 근거: Profile 카탈로그 v01 (`OUTPUT/MAPPING/HWO_Profile_Section_Catalog_SFD_SDD_v01.xlsx`), R2026x CAA refman (`MD/DEEP_INDEX/CAA_SFD_GSD_R2026x.md` §12)
- 절차 문서: Claude Doc "HWO TR Section 카탈로그 CATIA 실기 생성 절차" (반자동 CAA 방식 절)

## 1. 구성
| 경로 | 내용 |
|---|---|
| `caa/HWOSectionBuilder.edu/HWOSectionCore.m` | CAA 비의존 C++11: Shape 규칙 18종, DT 텍스트 리더, 실행기, 자체 검산, SVG 미리보기 |
| `caa/HWOSectionBuilder.edu/HWOSectionBuilderCAA.m` | CAA 층: `HWOSectionBuilderCAA`(Sketcher·Knowledge 호출), 명령 2개, Add-in |
| `caa/HWOSectionBuilder.edu/ProtectedInterfaces` | 계획 구조체, 규칙, Builder 인터페이스 |
| `data/DT_HWO_<SHAPE>.txt` (18) | 탭 구분 Design Table (열 이름 = 파라미터 이름, 값 mm) |
| `test/` | `make run` 콘솔 dry-run, `caa_refman_stubs/check.sh` 스텁 컴파일, `results/` 결과 |
| `HWOSectionBuilder_CAA_MAPPING_v01.md` | 단계 ↔ API ↔ [C]/[E] 근거, 실기 확인 목록 |

## 2. 명령 (Add-in 툴바 "HWO Section Catalog")
| 명령 | 동작 |
|---|---|
| **HWO Section - Check** | `DT_HWO_<SHAPE>.txt` 선택 → 계획·검산·SVG만 만듦 (생성 없음) |
| **HWO Section - Build in active section** | 같은 파일 → 활성 Section 3D Part에 생성 |

출력: `%HWO_SECTION_WORKDIR%`(없으면 `%TEMP%`)에 `HWO_Section_<SHAPE>_plan.txt / _plan.svg / _check_report.csv / _build_report.csv`
환경 변수(선택): `HWO_SECTION_ROW` = 스케치 초기값으로 쓸 Section size (기본 첫 행), `HWO_SECTION_ISOLATE` = 설정 시 스케치 Isolate(방식 B용)

## 3. 사용 순서 (Shape 1종)
1. **사람:** Add › Content › Structure › Structure Section, 이름 `HWO_<SHAPE>`, Properties › Section Standard = `HWO`
2. Representation을 열고 3D Part를 활성(UI-active) 상태로 둔다
3. **Check** 실행 → SVG와 계획 확인
4. **Build** 실행 → 결과창과 `_build_report.csv` 확인 (UNBOUND 치수는 치수 › Edit formula로 수동 연결)
5. **사람:** Simplified Representation, Anchor Point 보완 → Share › Save
6. **사람:** Components Family(Generic Model + Table) → 성숙도 SHARED → Resolve Items (Standard Naming, All)

## 4. Shape별 자동화 수준
| 수준 | Shape | 의미 |
|---|---|---|
| Full | FB, EA, UA, L2, L3, TR, TW, ZB, SQ, RTU, RB, STP | 모든 치수를 파라미터로 구속 |
| Partial | HEX, OCT | D만 구속, 정다각형 조건은 수동 |
| GeometryOnly | BP, JB, HRB, HOB | 근사 형상만 (Bulb 머리 치수 없음, 곡선은 선분 근사) → 수동 스케치 권장 |

## 5. 빌드
1. `caa/HWOSectionBuilder.edu`를 RADE Workspace에 복사, `IdentityCard.xml`은 RADE가 만든 카드와 태그 비교 ([E])
2. `HWOSectionCore.m` → `HWOSectionBuilderCAA.m` 순서로 빌드
3. `CNext/code/dictionary/HWOSectionBuilder.edu.dico`로 Add-in 등록 (일반 Workshop Add-in, SFD/SDD 어디서나 보임)

## 6. 검증 결과 (이 환경)
- `test/make run`: 18 Shape, 401행 전부 기하 자체 검산 통과 (`results/dryrun_summary.csv`, `results/*.svg`)
- `test/caa_refman_stubs/check.sh`: CAA 층 스텁 컴파일 통과 — **RADE 빌드·CATIA 실행은 아님**

## 7. 첫 실행에서 확인할 것 (MAPPING §4 상세)
E1 스케치 팩토리·Sketcher 인터페이스의 QI 대상 · E2 기준 평면 순서(xy가 첫 번째) · E3 스케치 좌표 단위(mm) · E4 GetStartPoint 반환형 · E5 치수 구속의 파라미터를 RetrieveDirectChildren으로 찾는지 · E6 CreateFormula 인자 의미 · E7 CreateDesignTable 정수 인자와 텍스트 DT 단위 · E8 AREA 크기 이름 · E9 Section Key 번호 배치(Naming Section Edges 그림과 대조)
