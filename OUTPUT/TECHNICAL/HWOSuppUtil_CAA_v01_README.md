# HWOSuppUtil v01 — OUT-225 Support Utility (Modify / Ancillary Manager / Utilities) (3DEXPERIENCE R2026x CAA)

작성: 2026-11-14 · 요구사항: `Support Utility 기능_R1.pdf` (46p)
선행: **HWOSuppRule.edu (OUT-223)**, **HWOSuppModel.edu (OUT-224)** — OUT-224가 만든 Support를 수정하고, 배관 이동 갱신(Update Relate)은 OUT-224의 Follow를 그대로 씁니다.
표기: [C] / [D] / [E] / [A] 는 OUT-224 README와 같음.

## 1. 수정이 배관 추종 후에도 남는 구조
Profile 크기 변경, 길이조정, Hole·Lug, Split·Merge, Miter·Snip, Pad, Stiffener, No-Paint, 추가 Profile은 Support 안에 **수정 이력(edits)** 으로 저장됩니다. 배관이 움직여 Follow가 Support를 다시 계산하면 이 이력을 다시 적용합니다 → "Rule과 다른 Size는 수동 변경으로 기록"되고, 배관이 이동해도 사라지지 않습니다 (self test로 확인: 수동 Size + Leg −50 → 배관 200 이동 후 유지).
Ancillary Manager의 User Selection·zigzag·Flip(Center)은 Create 요청에 기록되어 재설계 때 유지됩니다.

## 2. HWO 요구사항 ↔ 구현

| HWO 원문 | 구현 (`HWOSutOps.h`) |
|---|---|
| p2 Support Move / Copy (Offset, 복사 수, 복사 거리, 이동·추가 방향) | `Move`(Pvol=배관 방향: 새 위치에서 재설계 / 수직: 강체 이동), `Copy`(n개, 새 번호) |
| p3 Flip — Edge / Center, Confirm | `Flip(edge)`: Center = 외팔 Leg 반대편으로 재설계, Edge = Leg 축 기준 대칭(배관에서 벗어나므로 Ancillary 해제) |
| p4 Pvol (Pipe와 동일 / 수직 방향) | `SetPvol` — Move·Copy 방향 |
| p5 Color | `SetColor` (부재 그래픽 속성 반영은 v02 [E]) |
| p6 Modify Profile (하나 / Support 전체) | `ProfileSize("SPAN"/"LEG1"/"ALL")` |
| p7-8, p22 길이조정·연장 (값 / 지정 P-Point까지, 여러 개) | `ExtendProfile`, `ExtendToPoint` |
| p9-11 Profile 추가·복사, Mirror(회전) Copy | `MirrorCopyProfile` (Frame 좌표로 저장 → Support와 같이 이동) |
| p12 Miter / EndCut, p15 Snip, p24-25 Miter·Snip·Snod 삭제 | edits `MITER`, `SNIP` (0 = 삭제) |
| p13-14 Pad | edits `PAD` |
| p16-21 Fitting LUG / HOLE 추가·수정·삭제 | `AddLug`, `AddHole`, `DeleteHole` (수정 = 삭제 + 추가) |
| p26 Profile Split / Merge | `SplitProfile`, `MergeProfiles` (일직선·맞닿음 검사) |
| p27 Ancillary Manager: Design Rule 연결 / User Selection / Insert / 1개 삭제 / STRU 단위 삭제 / zigzag / **일괄 Update Relate For PSM / One by One** | `AncByRule`, `AncUser`, `AncInsert`, `AncDeleteOne`, `AncDeleteAll`, `AncZigzag`, `UpdateRelate` (= OUT-224 Follow) |
| p28 Relate Pipe 불러오기, Pvol 삭제 | `RelatePipes`; 공간을 벗어난 배관은 Update Relate가 RUN_LOST로 제거 |
| p29 Support No. 정렬 (Group Code, Start No., X 정렬) | `SortNumbers` (부재 이름·Master/Include 연결 함께 변경) |
| p30-31 생산정보 등록 (Zone, Paint, Stage, 제작도·설치도, Unit No., PE Block, 후처리) | `ProductionInfo` |
| p32 BOM 전송 (부서·분야 Code, Rev, Create/OverWrite/Replace/Cancel, 물량유형) | `BomCsv` — PA(Profile 길이) / AN(Ancillary 개수) / AR(Pad) [A]; SAP I/F 프로그램은 HWO IT |
| p33 설계변경 (현상·원인 Code, 근거 문서) | `DesignChange` |
| p34 Stiffener Modeling (H-BEAM, Size Auto/Key-in) | `Stiffeners` (Leg 접합부마다, Auto = Web 두께, 최소 6 [A]) |
| p35-41 No-Paint FITT (ANG·H-BEAM + TUBE·CHAN, 생성·삭제) | `NoPaint`, `DeleteNoPaint` (기호 데이터; 3D Negative Cylinder 형상은 v02) |
| p42-46 Image Upload, Insert Fixing(TagWeld), Annotation Model, Preview | v01 범위 밖 (제작도·DX Viewer 쪽 작업) |

## 3. 구성
```
HWOSuppUtil.edu/
├─ ProtectedInterfaces/HWOSutOps.h · HWOSutCore.m/src/HWOSutOps.cpp     (C++11, CAA 없음)
├─ HWOSutCAA.m/src/  HWOSutDlg.cpp (탭: Modify-Support / Modify-Profile / Ancillary / Utilities) · HWOSutCmd.cpp · HWOSutAddin.cpp (툴바 "HWO Support Utility")
└─ test/hwo_sut_check.cpp, Makefile, caa_stubs/
results/  selftest_log.txt (33 OK) · HWO_SUPP_BOM.csv · HWO_SUPP_util_report.txt · stub_check_log.txt
```

## 4. 사용법
1. RADE에 세 Framework(HWOSuppRule, HWOSuppModel, HWOSuppUtil)를 함께 추가 → mkmk. 환경변수는 OUT-224와 같음.
2. Support 부재를 3D에서 선택 → **Support Modify / Utilities** → Get selected support → 탭의 버튼. 각 버튼은 바로 모델에 반영되고 SDD Update까지 합니다.
3. 배관을 옮긴 뒤 Ancillary 탭 **일괄 Update Relate For PSM** (또는 선택 Support만 One by One).
4. 오프라인: `cd test && make && ./hwo_sut_check --selftest <223>/rules/HWO_SupportRule_Sample.hsr <224>/test/sample_er_runs.hrun ../results`

## 5. 검증
| 항목 | 결과 |
|---|---|
| Core self test | **33 OK / 0 FAIL** (Move·Copy·Pvol·Flip 2종, Profile 수정 9종, 수정 이력의 배관 추종 유지, Ancillary Manager 7종, Update Relate 일괄·개별, 번호 정렬, 생산정보, 설계변경, BOM) |
| CAA 구문 점검 | STUB CHECK OK — RADE 빌드·CATIA 실행 전 |

## 6. 첫 실행 확인 [E]
- OUT-224 체크리스트 전부 (같은 CAA 계층 사용).
- Support Delete / 번호 정렬은 부재 Product 삭제·재생성 방식 — 도면 연결이 있으면 연결이 끊기므로 번호 정렬은 도면 작성 전 실행 권장 [A].
