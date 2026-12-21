---
Title: HWO Midship SFD 파라메트릭 데모 → CAA (HWOMidshipGen) 이어받기 메모
Scan Status: Handoff · Last Updated: 2026-12-09 (v02.3-R2026x)
---
# 결정 (사용자, 2026-12-04)
- 데모 OUTPUT/DEMO/HWO_SFD_Midship_Parametric_Demo_v01_CATIA-UI.html → CAA. 범위 = Plate System + 종통재 + Floor/Web + Opening + Side Frame (SFD)
- SRS는 사용자가 나중에 규칙을 알려 주기로 함 → GSD 기준 평면, `HWOMidBuilderCAA::Plane()` 한 곳이 SRS 연결 지점

# v01 (2026-12-04) — 미빌드
- HWOMidshipGen_CAA_v01.zip · HWOMidshipGen_CAA_MAPPING_v01.md (.edu 구조, 코어 DLL 분리)
- 검증: JS↔C++ parity 259 사례 차이 0, 계획 검사 215/215, stub 컴파일 OK

# v02-R2026x (2026-12-09) — 사용자 "데모를 CAA로" → v01이 미빌드·옛 구조라 R2026x 빌드 구조로 이식 (SchemeImport v02와 같은 판단)
- 산출물(OUTPUT/TECHNICAL): HWOMidshipGen_CAA_v02.zip · _v02_README.md · Build_HWOMidshipGen_v02.bat · Run_CATIA_HWO_R2026x_Midship.bat · HWOMidshipGen_params\ (3개)
- 구조: 프레임워크 HWOMidshipGen (no .edu), HWOMidshipCAA.m(코어+CAA 한 DLL), HWOMidshipGenRsc.m, IdentityCard/LINK_WITH = SchemeImport v02.3 + CATSketcherUseItf
- 반영한 실행 교훈: CATImplementClass, CATLISTV_ 헤더, 대화상자 제목 코드 지정, Throw Unknown 미호출, 보강재 단계 표시·Unknown 방향 미전송·경고화·실패 삭제, Opening = OutputProfile→3DObject(3-인자)+RemoveOpening, 실패 Panel RollbackFrom, 윤곽 = Frame 평면 Sketch(OCX 성공 경로, polyline은 HWO_MID_CONTOUR=polyline)
- 플래너 변경: Contour.plane (Sketch 평면) — 그 외 코어 동일
- 검증: parity 259 차이 0, 계획 검사 215/215 (+윤곽 Sketch 평면 검사), ASan/UBSan 0, stub 컴파일 OK. RADE 빌드·CATIA 실행 전
- 결과 폴더 HWO_MID_WORKDIR = C:\Claude\OUTPUT\ANALYSIS\Midship_Run, 설정 HWO_MID_CONFIG = OUTPUT\TECHNICAL\HWOMidshipGen_params

# v02.1 (2026-12-09 11:42 v02 첫 RADE 빌드)
- 결과: 7/8 소스 컴파일 OK, HWOMidCmd.cpp만 C2065 CATGRID_LEFT/CATGRID_4SIDES (CATDlgGridConstraints.h include 누락) → DLL 없음 → Action Bar 아이콘 없음
- 수정: include 추가(OCX SfdCmd와 동일) + CATString.h. 스텁 검사가 CATGRID를 해당 헤더로만 정의하도록 보완(누락 시 클라우드에서도 오류 재현 확인)
- 산출물: HWOMidshipGen_CAA_v02.1.zip · _v02.1_README.md · Build_HWOMidshipGen_v02.1.bat
- 교훈(다른 HWO CAA에도 적용): CATGRID_* 사용 시 CATDlgGridConstraints.h 필수

# v02.2 (2026-12-09 13:10 v02.1 첫 CATIA 실행, Tanker MS)
- 실행: 평면 127 / Sketch 95 / Panel 45 / Opening(OutputProfile) 80 성공, 종통재 225 실패 = SetSectionName(HP430x17 x143, T450x12+150x20 x82), 두께 방향 경고 16
- 문제: 빌지 판이 1/4로 잘리지 않고 원통 전체로 생성 — 원통 전체 Support + 축을 지나는 Y/Z 평면 Limit는 SFD에서 잘리지 않음 [R]
- 수정: Support = 1/4 원호면(X 평면 Sketch에 CreateCircle(c,r,start,end) 원호 + CreateExtrude), Limit = Frame 평면 2개. 플래너 RefCylinder.a0Deg/a1Deg (P -90→0, S 180→270). HWO_MID_BILGE=cylinder = 예전 방식
- 검증: 원호 끝점·중간점 검사 215/215(각도 변조 시 실패 확인), Sketch 축 매핑 4000개 실패 0, stub OK, parity 0
- 교훈: SFD Panel Support로 닫힌 면(원통 전체)을 쓰고 축을 지나는 평면으로 자르는 방식은 쓰지 말 것 → 필요한 범위의 면을 직접 만들 것
- 산출물: HWOMidshipGen_CAA_v02.2.zip · _v02.2_README.md · Build_HWOMidshipGen_v02.2.bat · Run_CATIA_HWO_R2026x_Midship.bat(HWO_MID_BILGE 줄)

# v02.3 (2026-12-09 13:47 v02.2 실행)
- 빌지 1/4 원호 정상 확인. 문제: Hopper/빌지 Web에 구멍 없음 — 데모 코어는 DB Bay·이중 선측 Manhole만 생성
- 수정(플래너, 코어 미변경 → parity 유지): Hopper·Topside 탱크 Lightening hole(LH) = 경계선 반평면 교차(여유 m = 최대 종통재 높이 + 0.25, 최소 0.6) + 빌지 원 접선 5개 + 모서리 R≤0.5. options `tankHoles=1`(기본)
- 검증: 215/215, LH 1960개 / 154개 모델, Opening↔Web 교차 없음, Opening끼리 겹침 없음, LH↔종통재(높이 + 100 mm) 간섭 없음. Preset: Bulk 20 / Tanker 10 / Container 0
- 산출물: HWOMidshipGen_CAA_v02.3.zip · _README · Build_..._v02.3.bat · params/hwo_mid_options.txt(tankHoles 줄) · OUTPUT/ANALYSIS/HWOMidshipGen_v02.3_web_holes.png
- 참고: 데모 HTML에는 LH가 없음 — 필요하면 데모에도 반영

# 다음
- 사용자 빌드 로그 → 오류 수정 → 첫 시험(종통재·Opening·SF 끄고 Bulk) → 보고서 Failure steps로 E3~E12 보정 → v03
- 선행 조건: 단면 이름(section_map) — SchemeImport v02.3 실행에서 FB150x12 등 카탈로그에 없음 확인 → 종통재는 이름 맞추기 전 실패 예상
- SRS 규칙 받으면 Plane()에서 SRS 우선 조회 (HWOSchemeImport /DHWO_WITH_SRS 경로 재사용)
- 후보: 인접 Panel을 Limit으로, Slot/Endcut
