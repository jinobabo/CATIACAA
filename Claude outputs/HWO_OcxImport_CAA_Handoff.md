---
Title: HWO OCX → CATIA CAA (HWOOcxImport) 이어받기 메모
Scan Status: Handoff · Last Updated: 2026-12-08 (v01)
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

# 다음
1. 원본 복사 후 `test/run_parity.sh C:\...\H2597_A-OCX.doc` 대조 (README 7절 기대값: Panel 326 / Plate 412 / Stiffener 946 / Bracket 447 / Edge 72 / Seam 79 / Opening 545)
2. 사용자 RADE 빌드·실행 결과 → README 5절 E1~E8 보정 → v01.1
3. v02: OCX → SFD 생성 (평판 Panel/Plate, SurfSurf Stiffener, 표준 Opening) — HWOSfdImport v05.1 / HWOSchemeImport Bridge 재사용, SRS 규칙 필요
