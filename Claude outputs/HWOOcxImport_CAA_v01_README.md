# HWO OCX Import CAA v01 — OCX Check 명령 (HWOOcxImport)

작성일: 2026-12-08 · 대상: 3DEXPERIENCE R2026x (CATIA) · 기준 데이터: `Source/OCX/H2597_A-OCX.doc` (OCX 3.1.0, NAPA Steel)
근거 표시: **[C]** 로컬 CAA 문서(`Source/win_b64.doc`)에서 확인 · **[D]** 문서에서 도출 · **[E]** 첫 실행에서 확인 필요 · **[A]** 가정

## 1. 결과 요약
| 항목 | 내용 |
|---|---|
| 명령 | 툴바 *HWO OCX Import* › **OCX Check** (`HWOOcxCheckCmd`) |
| 동작 | OCX 파일 선택 → CATIA 안에서 읽기·검사 → 결과창(탭 4개: 요약 · 이슈 · 객체 · Panel). **모델은 바꾸지 않습니다** (v01 범위) |
| 확장자 | 무관. 내용(XML 루트 `ocx:ocxXML`)으로 판별 → H2597_A처럼 `.doc` 이름도 읽음 |
| 결과 파일 | `%HWO_OCX_WORKDIR%` (없으면 `%TEMP%\HWO_OCX`)\ `<파일명>_check_report.txt · _issues.csv · _objects.csv · _panels.csv` (UTF-8, CSV는 Excel용 BOM) |
| 읽기 방식 | 자체 스트리밍 XML 리더(외부 라이브러리 없음). 177 MB 합성 파일 1.9초 · 메모리 132 MB |
| 한글 경로 | Windows wide-char API로 열기 → `Source\의장\...` 같은 경로 가능 |
| 검증 (클라우드) | Python 독립 리더와 객체별 dump **바이트 동일**, XML 이상 입력 26건 통과, ASan/UBSan 0건, refman stub 컴파일 OK (Linux + `_WIN32` 경로). **RADE 빌드·CATIA 실행은 아직 안 함** |
| 실제 H2597_A 대조 | **대기** — 원본을 `C:\Claude\Source\OCX\`에 복사하면 `test/run_parity.sh`로 실행 (7절 기대값) |

## 2. 구조
```
HWOOcxImport.edu/
  ProtectedInterfaces/  HWOOcxXml.h  HWOOcxModel.h  HWOOcxReader.h  HWOOcxCheck.h  HWOOcxRun.h
  HWOOcxCore.m/   (순수 C++14, CAA 없음)
    src/HWOOcxXml.cpp      스트리밍 XML 리더 (64 KB 단위, 엔티티·CDATA·주석·DOCTYPE, 줄 번호 오류)
    src/HWOOcxReader.cpp   OCX → 모델 (Panel / Plate / Bracket / Stiffener / EdgeReinforcement / Seam / Hole2DContour, Library, 참조)
    src/HWOOcxCheck.cpp    검사 규칙 + 보고서/CSV
    src/HWOOcxRun.cpp      읽기 + 검사 + 파일 쓰기 (CAA 명령과 CLI 공용)
  HWOOcxCAA.m/
    HWOOcxCheckCmd.*       명령: CATDlgFile → RunCheck → 결과 대화상자
    HWOOcxAddin.*          툴바 Add-in (HWOStairGen과 같은 코드 형태)
  CNext/  dico · CATNls(영문/Korean) · CATRsc · 아이콘 I_HWOOcxCheck.png (32x32)
  IdentityCard/IdentityCard.xml
params/  hwo_ocx_options.txt
test/    CLI(ocx_check) · dump 비교(run_parity.sh, ref_dump.py) · XML 이상 입력 · 합성 생성기 · refman stub · results/
```

## 3. 빌드 · 실행
1. `HWOOcxImport.edu`를 RADE 작업공간(`C:\CAA_WS\HWO_R2026x`)에 복사 → mkmk (모듈 `HWOOcxCore.m`, `HWOOcxCAA.m`) → `mkCreateRuntimeView`.
2. (선택) `params\hwo_ocx_options.txt`를 원하는 폴더에 두고 `HWO_OCX_CONFIG`로 지정. 결과 폴더를 바꾸려면 `HWO_OCX_WORKDIR`.
   `Run_CATIA_HWO_R2026x.bat`에 아래 2줄을 추가하면 편합니다:
   `set HWO_OCX_CONFIG=C:\CAA_WS\HWOOcxImport_params` · `set HWO_OCX_WORKDIR=C:\Claude\OUTPUT\ANALYSIS\OCX_Check`
3. `Run_CATIA_HWO_R2026x.bat rtv`로 CATIA 실행 → 툴바 *HWO OCX Import* › *OCX Check* → `C:\Claude\Source\OCX\H2597_A-OCX.doc` 선택.
   (3D Part를 열지 않아도 됩니다. 모델을 쓰지 않음)
4. CATIA 없이 확인: `cd test && make ocx_check && ./ocx_check <파일> <출력폴더>` → 같은 4개 파일.

## 4. 검사 규칙
| 코드 | 등급 | 내용 |
|---|---|---|
| E001 | ERROR | XML 오류 / OCX 아님 (줄 번호) — 이후 검사 중단 |
| W002 · I003 | WARN · INFO | schemaVersion 3.x 아님 / DistanceTolerance 없음 |
| E010 · W013 | ERROR · WARN | id 중복 / GUIDRef 중복 |
| E011 · W012 | ERROR · WARN | localRef 대상 없음 / refType과 대상 요소 불일치 |
| E020 · W021 | ERROR · WARN | 판·브래킷 외곽선 점 부족·퇴화 / 시작-끝 안 닫힘 (> closeTol) |
| I022 | INFO | 곡판·꺾인 판 (평면 편차 > planarTol) → 곡면 Support 필요 |
| E023 · W024 | ERROR · WARN | 두께 없음 / 범위 밖 |
| I025 | INFO | InnerContour (판 안쪽 Cut) |
| W026 | WARN | 평판 면적: 외곽 − 배치된 Opening ≠ NetArea (> areaTol). +면 "OCX에 없는 개구부" 추정 |
| W027 | WARN | NetArea × t × ρ ≠ DryWeight (> weightTol) |
| E030 · E031 · W032 · W033 | | TraceLine 없음 / 단면 없음 / Web 방향 없음 / 재질 없음 |
| W040 | WARN | Seam TraceLine 없음 |
| W050 · E051 · W052 · E053 | | 표준이 아닌 Hole2D (Contour) / Hole 정의 없음 / 같은 Panel 판 위에 없음 / 배치 없음 |
| W060 · W061 · I062 | | functionType UNDEFINED (집계 1건) / Plate 없는 Panel / Description 없음 |
| W070 · W071 | WARN | 재질 grade ≠ name (AH32↔A32는 같은 것으로 봄) / 단면 형식·치수 없음 |
| W080 · W090 | WARN | 주요 치수 0 / 알 수 없는 단위 |
| I091 | INFO | v01에서 해석하지 않는 요소 개수 (Pillar, Compartment, FeatureCope, EndCut …) |

"3DX 대상(제안)" 열은 v02 생성 계획용 분류입니다 (**[A]**): 평판 → SFD Plate(평면 Support), 곡판 → SFD Plate(곡면 Support), Bracket → SDD Bracket, 직선 보강재 → SFD Stiffener(SurfSurf), Opening → SFD Opening(표준 형상 / Contour).

## 5. 첫 실행 체크리스트
| # | 확인할 것 | 실패하면 |
|---|---|---|
| E1 | mkmk: `JS0GROUP JS0FM DI0PANV2` 모듈 이름 (HWOStairGen과 같은 목록) | 빌드 로그의 모듈 이름으로 교체 |
| E2 | 툴바·아이콘 표시 (dico `libHWOOcxCAA`, `HWOOcxHeader.CATRsc`) | StairGen v03 README의 "그래도 안 보이면" 절차 |
| E3 | `CATDlgFile::GetDiaOKNotification / GetDiaCANCELNotification` [D] | 파일 선택 후 반응 없으면 알려 주세요 |
| E4 | 필터 `*.ocx;*.3docx;*.xml;*.doc` 한 칸에 여러 패턴 [D] | 안 되면 "All files (*.*)" 선택 |
| E5 | 결과창 한글 표시 (`BuildFromUTF8`) | 깨지면 화면 캡처 |
| E6 | 탭 제목 (`HWOOcxCheckDlg.CATNls`, 키 `Tabs.PgSummary.Title`) | 탭 이름이 내부 이름으로 보이면 키 경로 조정 |
| E7 | MultiList 행 추가 방식 (0열 −1 append, 나머지 열 행 번호) | 열이 어긋나면 캡처 |
| E8 | 큰 파일에서 CATIA 응답 (H2597_A 21 MB ≈ 0.3 s 예상) | — |

## 6. 클라우드 검증 결과 (`test/results/`)
- `parity_log.txt`: C++ 리더 ↔ 독립 Python(ElementTree) 리더, 객체별 dump 비교 — 합성 2종 **동일** (10줄 / 2,401줄)
- `xml_robustness_log.txt`: 26건 통과 (끝 태그 불일치, EOF, 잘못된 엔티티, 따옴표 없음, 중복 속성, 두 번째 루트, 빈 파일, 미종료 주석/CDATA, 숫자 파싱 locale 무관, 비-OCX 루트, OCX 2.8.6 허용, 모든 잘림 위치에서 정상 오류)
- `sanitizer_log.txt`: ASan + UBSan 0건 · `performance_log.txt`: 177 MB / 21,000 객체 1.93 s, 132 MB
- `stub_check_log.txt`: refman 시그니처 stub 컴파일 OK. 음성 대조(잘못된 인자 형식)는 오류로 잡힘

## 7. H2597_A 실제 파일 기대값 (2026-12-07 독립 분석, MD/DEEP_INDEX/OCX_H2597_A.md)
Panel 326 · Plate 412 · Stiffener 946 · Bracket 447 · EdgeReinforcement 72 · Seam 79 · Opening 545 · Material 5 · BarSection 60 · Hole2D 20 · RefPlane 485.
예상 이슈: W060(functionType UNDEFINED 326), W070(E grade=A), W080(BlockCoefficient·DesignSpeed 0), W050(HRM850X2000X15X0 Contour), W026 다수(데모에서 NetArea ±5% 밖 35판), W052 일부(데모에서 판 위 배치 512/545).

## 8. 한계 · 다음 (v02)
- v01은 읽기·검사만. 모델 생성 없음.
- v02 후보: **OCX → SFD** — Panel/Plate(평판부터, Support = 평면 또는 RefPlane/SRS), Stiffener(SurfSurf), Opening(표준 형상). HWOSfdImport v05.1 / HWOSchemeImport v01 Bridge 재사용.
- NURBS는 제어점 폴리라인으로 다룹니다 (H2597_A는 삼중 knot라 외곽과 거의 일치). 일반 NURBS 평가는 v02.
- 리더는 `--->` 같은 비표준 주석도 허용합니다 (엄격한 XML보다 관대).

## 참고 — HWOSchemeImport v01 빌드 주의
`HWOSchemeCmd.cpp`의 `SetFilterStrings(filter, ext, 1)`에서 `ext`가 `CATUnicodeString[]`입니다. R2026x 시그니처는 `SetFilterStrings(CATUnicodeString*, CATString*, int)` [C]라 RADE에서 컴파일 오류가 날 가능성이 큽니다 → `CATString ext[] = { "*.sch" };`로 바꾸세요.
