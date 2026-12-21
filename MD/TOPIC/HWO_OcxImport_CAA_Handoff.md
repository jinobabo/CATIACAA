---
Title: HWO OCX → CATIA CAA (HWOOcxImport) 이어받기 메모
Scan Status: Handoff · Last Updated: 2026-12-08 (v02 OCX → SFD Plates, RADE 빌드 성공)
---
# 결정 (사용자, 2026-12-08)
- OCX(H2597_A, NAPA Steel OCX 3.1.0)를 CATIA에서 돌리기: 방식 = CAA C++ (새 프레임워크 HWOOcxImport)
- v01 범위 = **Check 명령만** (CATIA 안에서 읽기·검증·리포트, 모델 생성 없음)
- 원본은 사용자가 `C:\Claude\Source\OCX\`에 복사 예정 (2026-12-08 기준 아직 없음)

# 산출물 (OUTPUT/TECHNICAL)
- HWOOcxImport_CAA_v01.zip · HWOOcxImport_CAA_v01_README.md
- HWOOcxCore.m: 자체 스트리밍 XML 리더 + OCX 모델 + 검사 규칙(E/W/I 코드, README 4절) + RunCheck(파일 4개)
- HWOOcxCAA.m: HWOOcxCheckCmd (CATDlgFile → 탭 4개 결과창: 요약·이슈·객체·Panel), HWOOcxAddin (툴바 HWO OCX Import)
- 결과 폴더: %HWO_OCX_WORKDIR% (없으면 %TEMP%\HWO_OCX), 옵션: %HWO_OCX_CONFIG%\hwo_ocx_options.txt

# 검증 (클라우드)
- C++ ↔ 독립 Python 리더 dump 동일 (합성 2종), XML 이상 입력 26/26, ASan/UBSan 0, 177 MB 1.93 s / 132 MB
- refman stub 컴파일 OK (Linux + _WIN32). RADE 빌드·CATIA 실행 전
- 발견: HWOSchemeImport v01 `SetFilterStrings`에 CATUnicodeString ext 전달 → R2026x 시그니처는 CATString* (컴파일 오류 예상)

# RADE 빌드 (2026-12-08, v01.1)
- v01(.edu 구조): IdentityCard "Could not find the schema location" → HWOStairGen R2026x 구조로 변경(v01.1): codeFramework IC, 코어 합침, Rsc.m, DataExtension Add-in, CATImplementClass
- MSVC: windows.h min/max 충돌 → (std::max), /DNOMINMAX · 한글 리터럴 → /utf-8 + BOM
- 결과: HWOOcxCAA.dll + RuntimeView OK (OUTPUT/TECHNICAL/Build_HWOOcxImport_v01.1.bat, _log.txt). CATIA 실행 확인 전
- 교훈(다른 HWO CAA 패키지에도 적용): 새 프레임워크는 HWOStairGen 구조(IdentityCard·Rsc.m·Add-in)를 기본 틀로 쓸 것

# v02 (2026-12-08): OCX → SFD Plates
- 사용자: Check 결과 리스트 확인 → "진짜 만들어줘" → v02 = Plate 생성 (Opening·Stiffener는 다음)
- 실제 H2597_A: C++↔Python dump 2,828줄 동일. 계획 Plate 405 / 평면 86 / 제외 7, 점-평면 ≤0.05 mm, 면적 ≤1.7 %, 꼬임 0
- CAA: HWOStairBridge(R2026x 빌드) 복사 → HWOOcxSfdBridge (+ lastStep 진단, 재질 실패 비차단, RollbackFrom)
- 빌드 함정: Windows 매크로 `far` 변수명 충돌(C2513) → iFar. 이전: min/max, /utf-8
- 산출물: OUTPUT/TECHNICAL/HWOOcxImport_CAA_v02.zip, _v02_README.md, Build_HWOOcxImport_v02.bat(+_log)
- 미확인: CATIA에서 실제 생성 (README 3절 F1~F6)

# 다음
1. 원본 복사 후 `test/run_parity.sh C:\...\H2597_A-OCX.doc` 대조 (README 7절 기대값: Panel 326 / Plate 412 / Stiffener 946 / Bracket 447 / Edge 72 / Seam 79 / Opening 545)
2. CATIA 실행(Run_CATIA_HWO_R2026x.bat) → 툴바 HWO OCX Import › OCX Check → README 5절 E2~E8 확인
3. v02: OCX → SFD 생성 (평판 Panel/Plate, SurfSurf Stiffener, 표준 Opening) — HWOSfdImport v05.1 / HWOSchemeImport Bridge 재사용, SRS 규칙 필요

## v02.1 (2026-12-08) — 첫 SFD 판 생성 성공
- 수정: SetThrowOrientation(StrUnknownOrientation)이 R2026x에서 실패 → 방향 옵션 0이면 호출 안 함 (실패 시 경고만). 대화상자/결과 탭 제목을 코드에서 설정(CATNls 미적용 대응). SFD 아이콘 그림형으로 교체.
- 빌드: HWOOcxCAA.dll 12:34 생성 (Derived: dll 시각 > v02.1 zip 시각). v02.1 로그는 12:50 재시도(CATIA 실행 중 중단)로 덮어써짐 — 빌드 전 CATIA 종료 필수.
- 시험 (Confirmed): General Deck, 최대 1판 → OCX_A_DKSK_P1 (13 mm, SldPanel, 34점 윤곽 스케치 경계, 지지면 OCX_PL_001) OK, CATIA에서 판 생성 확인 (화면 위쪽에 있어 처음엔 안 보였음).
- 통과 확인 단계: CreatePanel / SetCategory / SetSupport / Thickness·Offset / SetLimitingObject(스케치) / SetOrientation(limit) / PlatesMngt::Run / Part Update.
- 미확인: 재질(map 비어 있음), 다판(28판) 일괄, 다른 Description, 곡판, Opening/Stiffener/Bracket/Seam.
