# HWOSuppRule v01 — OUT-223 Area 기반 Support Rule 정의 (3DEXPERIENCE R2026x CAA)

작성: 2026-11-14 · 요구사항: `Source\의장\SIL\Req from HWO\의장\Area기반 Support Rule 정의 시스템 구축_R1.pdf` (15p)
표기: **[C]** R2026x refman 시그니처 확인 · **[D]** CAA 표준 사용법에서 도출 · **[E]** RADE 빌드·CATIA 실행으로 확인 필요 · **[A]** 가정(HWO와 합의 필요)

OUT-223 / 224 / 225를 **별개의 Framework 3개**로 나눴습니다. 이 패키지(223)는 Rule만 정의하고, 같은 Rule 파일(`.hsr`)을 OUT-224(모델링)와 OUT-225(Utility)가 읽습니다.

## 1. HWO 요구사항 ↔ 구현

| HWO 원문 (페이지) | 구현 | 위치 |
|---|---|---|
| p1, p8 Support Area 생성, AREA LIST (Project / Area Name / Description / Min·Max Bore), 구역별 Type (기장·선장·선실) | Create / Modify / Delete, 이름 중복·Min>Max 거부 | `HWOSrlRuleBook.cpp` CreateArea…, Dialog 탭 1 |
| p2, p9 Ancillary Selection — ▶ / ◀ 로 추가·삭제 | AddAncillaries / RemoveAncillaries (카탈로그 밖 코드 거부, 사용 중 코드 제거 시 경고) | 탭 2 (전체 목록 − Area 사용 목록) |
| p3, p10-11 Ancillary Type Common — N/D별 Type, "Apply 해야 update", 새 Pipe Spec 자동 반영 | ApplyCommon (CommonSpecs `*` = 모든 Spec, 이후 추가된 Spec 포함) | 탭 3 |
| p3, p12-13 Specific Rules — Spec 단위 System Code + N/D별 Type | ApplySpecific; 조회 시 Specific(Spec+System) 우선, 없으면 Common | 탭 3 |
| p4, p14 Profile Selection (Span / Leg Profile Spec) | spanProfiles / legProfiles, Type&Size 값과 교차 검증 | 탭 4 |
| p5, p15 Support Type & Size — Max Height key-in, Main Type별, Bore별 Subtype / Span / Leg / Leg Pad, Apply | ApplyTypeSize (Height 구간 오름차순·중복 검사, Bore 행 누락 경고, `Unset` = Rule 미해당) | 탭 5 |
| p7 Sliding Pad Material | Spec → Pad 코드 | 탭 6 |
| p6 실적호선 Export → 타 호선 Import, Practice 문건 생성 | ExportAreas (호선·Area 이름 재매핑, 연관 카탈로그 행 동반) / ImportBook (skip / replace / rename) / PracticeHtml | 탭 7 |
| p8 "Export할 때 해당 Area와 연관된 모든 설정값 추출", Excel Export | ExcelXml (SpreadsheetML, 시트 8개) | 탭 7 |
| (사용자 요청 2026-11-14) 전장 Cable Tray Support | Area별 TrayAnc (폭 → Tray Clamp) + Tray Type&Size (폭 기준) — **[A] HWO 원문에 없음** | 탭 5 체크, 탭 6 |
| (OUT-224 p16) Rule 조회 → Ancillary·재질·Sub Frame 판별, 미해당 시 Warning | `Resolve()` — OUT-224가 호출 | `HWOSrlModel.h` |

v01 범위 밖: Rule을 3DEXPERIENCE DB(Data Setup / Resource Table)에 저장 — v01은 프로젝트 공용 파일 `%HWO_SUPP_RULE%` (.hsr 텍스트, 버전관리 가능). Practice 문건은 HTML(인쇄·PDF 저장).

## 2. 구성
```
HWOSuppRule.edu/
├─ ProtectedInterfaces/HWOSrlModel.h     RuleBook / Area / TypeSize / Query / Decision (C++11, CAA 없음)
├─ HWOSrlCore.m/src/  HWOSrlRuleBook.cpp (편집·검증·조회) · HWOSrlIO.cpp (.hsr, Export/Import) · HWOSrlReport.cpp (Excel, Practice)
├─ HWOSrlCAA.m/src/   HWOSrlDlg.cpp (Design Rules 대화상자 7탭) · HWOSrlCmd.cpp · HWOSrlAddin.cpp (툴바 "HWO Support Rule")
├─ rules/HWO_SupportRule_Sample.hsr      샘플 Rule (Area 3개, 화면 예시 기반 가정값)
├─ data/HWO_Ancillary_Catalogue_Sample.csv  카탈로그 샘플 (HWO 545종 중 일부 형식)
├─ test/hwo_srl_check.cpp, Makefile, caa_stubs/
└─ CNext/, IdentityCard/
results/  selftest_log.txt (30 OK) · validate_log.txt · stub_check_log.txt · Excel / Practice / Export 샘플
```

## 3. 사용법
1. RADE에 `HWOSuppRule.edu` 추가 → mkmk. 환경변수 `HWO_SUPP_RULE` = 프로젝트 Rule 파일 경로 (없으면 파일 대화상자, 새 이름이면 새 Rule).
2. 툴바 **HWO Support Rule › Support Design Rules** → 탭별 입력 → 각 탭의 Apply → 대화상자 Apply / OK 로 파일 저장.
3. 오프라인: `cd test && make && ./hwo_srl_check --selftest ../rules/HWO_SupportRule_Sample.hsr`, `./hwo_srl_check resolve <hsr> <area> <spec> <system> <nd> <height> <main>`

## 4. 검증
| 항목 | 결과 |
|---|---|
| Core self test | **30 OK / 0 FAIL** (편집 거부 조건, Common/Specific 우선순위, Rule 미해당 3종, 왕복 저장, 호선 Export/Import, Excel·Practice, Tray, 샘플 Rule) |
| 샘플 Rule 검증 | 오류 0 |
| CAA 구문 점검 (refman 시그니처 스텁) | STUB CHECK OK — RADE 빌드·CATIA 실행 전 |

## 5. 첫 실행 확인 [E]
- CATDlgMultiList 열 번호: 0부터로 구현(`Cell()`에서 −1). 값이 한 칸 밀리면 그 함수만 고칩니다.
- `CATPipSessionServicesProvider::GetSessionResourcesMgr` 가 Piping 앱 밖에서도 Spec 목록을 주는지. 비면 Rule 파일의 `PipeSpecs=` 사용.
- 모듈 이름(DI0PANV2, CATPipeTubeDesignUseItf) Imakefile 대조.
