# Pipe Support CAA (OUT-223/224/225) — 이어받기 메모 (2026-11-14)

상태: **v01 완료** (오프라인 Core 테스트 + refman 스텁 구문 점검. RADE 빌드·CATIA 실행 전)
산출물 (OUTPUT/TECHNICAL):
- HWOSuppRule_CAA_v01.zip / _README.md — OUT-223 Design Rules (self test 30 OK)
- HWOSuppModel_CAA_v01.zip / _README.md — OUT-224 Support 생성 + 배관·Tray 이동 추종 (29 OK, results/ follow 그림 4장)
- HWOSuppUtil_CAA_v01.zip / _README.md — OUT-225 Modify / Ancillary Manager / Utilities (33 OK)
요구사항 Deep Index: MD/DEEP_INDEX/HWO_PIPE_SUPPORT_REQ_R1_CAA.md (+ 기존 CATIA_PIPE_SUPPORT_INTEGRATED_FITGAP.md)
기존 데모: OUTPUT/DEMO/HWO_Pipe_Support_Automation_Demo_OUT-223-224-225_v03_CATIA-UI.html (JS 데모, CAA와 별개)

## 다음 후보
- RADE 빌드 결과·CATIA 실행 로그 받으면 README §6 체크리스트로 보정 (속성 이름, Tray 인터페이스, SDD 단면 이름, Visitor/파라미터)
- HWO SUPP PLM Type 생성 후 HWOSmdUpdateActor 활성화 (CATIA Update 때 자동 추종)
- v02: Ancillary 3D 부품 배치(PSM-ANCIL 카탈로그), Sub Frame Design Template 인스턴스화, No-Paint 3D 형상, Support 제작도(별도 PDF 요구)
- 데모 v04를 CAA 로직(Design/Follow)과 같은 규칙으로 맞추기 (HWOPipeInstDwg처럼 C++ ↔ JS 일치 검증)
