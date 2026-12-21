---
Title: HWO AM Hull Scheme → SFD/SDD CAA (HWOSchemeImport) 이어받기 메모
Scan Status: Handoff · Last Updated: 2026-12-08 (v02-R2026x)
---
# 결정 (사용자, 2026-11-19)
- 데모 HWO_AM_Hull_Scheme_to_SFD_Demo_v23(→ v24 Mould CL 대칭 반영)을 CAA로: 범위 = SFD + SDD, Scheme 해석은 C++에서 직접 (데모 JSON 경유 아님)
- 제외: REV 읽기·대조, IGES 선체, 단면도 → 선체 경계는 근사 선체 (데모 REV off와 같은 결과)

# 산출물 (OUTPUT/TECHNICAL)
- HWOSchemeImport_CAA_v01.zip · _README.md · HWOSchemeImport_CAA_MAPPING_v01.md
- 프레임워크 HWOSchemeImport.edu: HWOSchemeCore.m (순수 C++14 코어 + Planner) / HWOSchemeCAA.m (명령 3개 Check·SFD·SDD, Add-in, SFD·SDD 빌더, HWOSchApiBridge + HWOSfdImport v05.1 bridge 복사)
- 설정 폴더 = 환경변수 HWO_SCHEME_CONFIG (GenTab_FR/LP.csv, slot_rules.json, section/material/slot/endcut_map.csv, options) → Source\Scheme에 쓰지 않음

# 검증 (클라우드)
- C++ 코어 = 데모 v24 JS 코어: 실제 Source\Scheme 13개(CRLF) 4회 + 일부 파일 24회 모두 차이 0 (숫자 12,500, 메시지 포함), ASan/UBSan 0
- 드라이런 DM222: SFD 패널 12 · 판 29 · 보강재 98 · Flange 36 · Opening 142 / SDD + Slot 24 (36 skip: 관통 보강재가 가정 패널·선체 밖)
- CAA 계층: refman 스텁 컴파일 OK. RADE 빌드·CATIA 실행 전

# 다음
- 사용자 RADE 빌드/실행 결과 → MAPPING_v01 5절 E1~E12 보정 → v02
- 받을 것: HWO 단면 카탈로그 이름(section_map), Data Setup Endcut 이름(endcut_map: 1110 1120 1140 11840 1302 3100 3250 3314), SDD Slot 이름(slot_map), SRS 이름 규칙, 222-TT1A/TT1B/GR12A scheme
- v02 후보: Flange API(CATIStrUseFlangeMngt), 표준 Opening Contour 매핑, Corner Notch(Scallop)·Collar, 곡선 경계를 Limit 평면 여러 장 대신 곡면 1장으로, REV 대조·도면

# v02-R2026x (2026-12-08) — 사용자 요청 "v24 데모를 CAA로" → v01이 미빌드라 R2026x 빌드 구조로 이식
- 산출물: HWOSchemeImport_CAA_v02.zip · Build_HWOSchemeImport_v02.bat · Run_CATIA_HWO_R2026x_Scheme.bat · _README.md · HWOSchemeImport_params\ (DM222 설정 8개)
- 구조: 프레임워크 HWOSchemeImport (no .edu) · HWOSchemeCAA.m(코어+CAA 한 DLL) · HWOSchemeImportRsc.m · IdentityCard/LINK_WITH = HWOStairGen/OCX(빌드 성공) 그대로
- 수정: CATImplementClass 3개, Add-in = OCX 패턴, SDD 탐색 = HWOStairSddNav(빌드됨) 이식, SRS = /DHWO_WITH_SRS일 때만, SetThrowOrientation(Unknown) 생략, 결과 폴더 HWO_SCHEME_WORKDIR
- 검증: 코어 parity 4회 차이 0 (Source\Scheme 13개), 드라이런 SFD 12/29/98/36/142, ASan 0, refman 59개 인터페이스 메서드·인자 수 대조 불일치 0, 스텁 문법 OK
- 다음: 사용자 빌드 로그 → 오류 수정 → Check → SFD(222-000) → MAPPING E2~E12 확인. HWO Data Setup 이름(단면·Endcut·Slot) 필요
