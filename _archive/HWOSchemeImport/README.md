# HWOSchemeImport CAA v02.4 — 실패 객체 정리 · 이름 · Opening 진단 (2026-12-08)

## v02.4 (v02.3 실행: 232-TT1A)
- Confirmed: 보강재 30개 전부 `SetSectionName` 실패 = 단면 이름이 이 환경 Structure 카탈로그에 없음 (T600x200x12.5x25 ×12, FB150x12 ×8, FB350x21.5 ×4, FB300x17 ×3, FB150x15 ×2, FB100x12 ×1)
- 실패한 보강재가 StiffenerSet에 빈 객체로 남던 것 → 실패 시 보강재와 trace 선 삭제
- 이름 깨짐(BL1C·LP-1 → 쨌) → UTF-8로 이름 지정
- Opening 28개 `AddOpening3D` 실패 → 실패 단계 표시, 3-인자 SetIntersectingElement(1-인자는 R421 이후 deprecated), ExtrusionMode Normal, 실패 시 Opening·윤곽선 삭제


## v02.3 (v02.2 첫 CATIA 실행: 232-TT1A)
- 빌드·실행 성공: SFD 패널 1 · 판 4 생성. 보강재 58개 전부 `CreateStiffenerOnCurve` E_FAIL (어느 단계인지 표시 없음)
- 실패 메시지에 실패한 CAA 단계 표시 (AddStiffener / SetType / GetDelimitedSupport / SetReference / SetCurve / **SetSectionName(이름)** …)
- 방향 Unknown(FB의 Flange 등)은 SetWeb/FlangeOrientation을 호출하지 않음 (OCX에서 Unknown 호출 실패 확인), Anchor·각도·방향·재질 실패는 경고로만
- 유력 원인 (Estimate): 단면 이름(T600x200x12.5x25, FB350x21.5 …)이 이 환경의 Structure 단면 카탈로그에 없음 — HWO 단면 카탈로그(2026-11-11 설계)는 CATIA에 아직 미배포


## v02.2 (v02.1 빌드 결과)
- 13개 소스 중 12개 컴파일 성공 (SFD·SDD 브리지, 코어 전부). 오류 1개: HWOSchemeCmd.cpp(48) `CATDlgFile::SetFilterStrings` 둘째 인자가 CATString 배열 → 수정 (OCX 명령과 같은 형태)


데모 `HWO_AM_Hull_Scheme_to_SFD_Demo_v24_CATIA-UI`의 CAA 판입니다. v01(2026-11-19)은 Scheme 해석 C++ 코어가 데모와 같음을 확인했지만 **RADE 빌드를 한 번도 하지 않았고**, 오늘 OCX 작업에서 실패가 확인된 옛 구조였습니다. v02는 실제 R2026x에서 빌드·실행된 HWOStairGen / HWOOcxImport 구조로 옮긴 판입니다.

## 0. v02.1 (v02 첫 RADE 빌드 결과, 2026-12-08)
- v02 빌드: 모든 CAA 파일이 `CATListOfCATIMmiMechanicalFeature.h`(없는 헤더)에서 컴파일 중단 → DLL 없음 → 아이콘 안 보임
- 수정: `CATLISTV_CATIMmiMechanicalFeature.h` (OCX/StairGen에서 빌드된 이름), `CATSddPanelLimitDetailLevel.h` → `CATSddUsePanelLimitDetailLevel.h` (refman enum 페이지), `CATListOfDouble.h`는 SRS 선택 컴파일 안으로
- 나머지 헤더: 빌드된 코드에 없는 것 36개를 refman 페이지의 "included in the file"과 대조 — 위 2개 외 불일치 없음
- 빌드 bat: 컴파일 실패해도 "BUILD DONE"이 나오던 문제 → 이전 DLL을 먼저 지우고, DLL이 없으면 `[ERROR] BUILD FAILED`

| 항목 | v01 | v02 (근거) |
|---|---|---|
| 프레임워크 | `HWOSchemeImport.edu` + 코어 DLL 따로 | `HWOSchemeImport` · 코어(순수 C++)를 `HWOSchemeCAA.m` 한 DLL에 합침 — 코어에 export 선언이 없어 따로 두면 링크 실패 (StairGen과 같은 해결) |
| IdentityCard | `<Framework>` 형식 | `codeFramework` 형식 (StairGen/OCX에서 빌드 성공) |
| dico·메시지·아이콘 | `CNext/` | 런타임 데이터 모듈 `HWOSchemeImportRsc.m` (+ CATIWorkbenchAddin 줄, 아이콘 3개) |
| Add-in | MacDeclareHeader + 툴바 | DataExtension + CATCreateCommandHeader + Action Bar 고정 섹션 (OCX와 같음) |
| 명령 클래스 | CATImplementClass 없음 (링크 오류) | 3개 추가 |
| LINK_WITH | refman 프레임워크 이름(CATStrUseItf 등) | 실제 빌드된 모듈 목록 (CATStrUseItfCPP …) + `/utf-8 /wd4828 /DNOMINMAX` |
| SDD 탐색 | CAADoc 샘플(CAASddNavigationServices) 의존 | StairGen에서 빌드된 자체 구현으로 교체 (같은 함수 5개) |
| SRS 평면 | CATSrsUseItf 사용 | 설치된 refman에 SRS 인터페이스 문서가 없고 링크 모듈도 미확인 → 기본 꺼짐(`/DHWO_WITH_SRS`로 켬). 꺼져 있으면 GSD 기준 평면 생성(v01도 SRS 실패 시 같은 경로) |
| 판 두께 방향 | Unknown이어도 SetThrowOrientation 호출 | OCX 실행에서 Unknown이면 전부 실패 확인 → 방향이 있을 때만 호출, 실패는 경고 |
| 결과 폴더 | `%TEMP%\HWO_Scheme` | `%HWO_SCHEME_WORKDIR%` (실행 bat: `C:\Claude\OUTPUT\ANALYSIS\Scheme_Run`) |

## 2. 검증 (클라우드, 2026-12-08)
- C++ 코어 vs 데모 v24 JS 코어, 실제 `Source\Scheme` 13개: 근사 on/off × Slot 규칙 on/off 4회 **차이 0** (숫자 12,500개)
- 생성 계획(드라이런): SFD 패널 12 · 판 29 · 보강재 98 · Flange 36 · Opening 142 · 실패 0 / SDD + Slot 24 (v01과 동일)
- ASan/UBSan 0
- CAA 호출 점검: 사용한 인터페이스 59개의 메서드 이름·인자 수를 설치된 R2026x refman(`Source\win_b64.doc`)과 대조 → 불일치 0 (SRS 4개는 문서 없음 → 위처럼 선택 컴파일)
- refman 스텁 문법 검사 통과. **RADE 빌드는 이번이 처음**

## 3. 빌드 / 실행
1. 설정 폴더: `C:\Claude\OUTPUT\TECHNICAL\HWOSchemeImport_params` (DM222 예: GenTab_FR/LP.csv, slot_rules.json, *_map.csv, hwo_scheme_options.txt)
2. CATIA 종료 → `Build_HWOSchemeImport_v02.bat` → 로그 끝 `[OK] HWOSchemeCAA.dll`
3. `Run_CATIA_HWO_R2026x_Scheme.bat rtv` (처음 한 번 rtv) → Action Bar **HWO AM Scheme**
   - **Scheme Check**: `C:\Claude\Source\Scheme`의 .sch 아무거나 → 해석·계획만 (생성 없음)
   - **Scheme to SFD**: SFD 3D Part 활성화 후 실행
   - **Scheme to SDD**: SDD Assembly(3D Shape `HWO_SDD_Ref` 포함) 연 뒤 실행
4. 결과: `C:\Claude\OUTPUT\ANALYSIS\Scheme_Run\<블록>_report.csv · _buildspec.json · _plan.csv`

## 4. 첫 실행에서 확인할 것 (MAPPING_v01.md 5절 E2~E12 그대로)
판 Limit 방향(E2), 오목 패널(E4), 판 두께 매칭(E5), 두께 방향(E6), 웨브 Anchor(E7), Opening 점 단위(E8), Slot/Endcut/단면 이름(E9~E11 — HWO Data Setup 이름이 필요), SDD 참조 제품(E12).
빌드 오류나 결과 화면을 주시면 v03으로 고칩니다.
