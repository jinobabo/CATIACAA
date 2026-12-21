---
Source File: OUTPUT/MAPPING/HWO_Outfitting_FitGap_L4_Req_ER_Mapping_v03.xlsx (Req_L4_ER, Item_Detail)
Source Type: 분석 결과 캐시 (Claude 산출물)
Scan Status: DEEP_INDEXED (의장 공통 L4 9개, UC 64)
Scan Date: 2026-11-07
Topics: L4 기준 Use Case, 의장 공통, 데모, StoryBoard
Keywords: OC.1.1.1, OC.1.1.4, OC.1.2.1, OC.1.2.2, OC.1.2.4, OC.1.2.5, OC.2.1.2, OC.2.1.3, OC.2.2.1, L4 이관
---

# 의장 공통 L4별 데모 + StoryBoard (2026-11-07)

- 파일럿 OC.1.2.5는 `L4_OC125_PLATFORM_MGMT_DEMO_SB.md` 참조
- 이관 UC 배정 (Assumption): 197·205·206 → OC.1.2.5, 274·276 → OC.1.2.4, 211 → OC.2.2.1, 234 → OC.1.2.2, 275 → OC.2.1.3, 267·190 → OC.1.1.1, 191 → OC.1.1.4
- 판정 출처: Fit/Gap L4 매핑 v03 (Derived). (일부) = UC Step 일부만 해당 L4 Step에 배치

## OC.2.2.1 도면 양식/표준 관리 — Step 8 · UC 22 · 항목 135 (OOTB 78 · Partial 49 · Gap 8)
| Step | 이름 | UC |
|---|---|---|
| 1 | 도면 생성·열기 | OUT-255, OUT-254, OUT-245 |
| 2 | Layer·Hatch 표준 | OUT-211 (이관), OUT-247, OUT-278 ER180908 |
| 3 | 기본 Geometry 작도 | OUT-250, OUT-258, OUT-261 |
| 4 | 곡선 Geometry 작도 | OUT-257, OUT-259, OUT-260 |
| 5 | Geometry 편집·변환 | OUT-251, OUT-256, OUT-252 ER180270, OUT-253 ER180834, ER180836, ER180837, ER180904, ER180906 |
| 6 | 치수 기입·검색 | OUT-246 ER180271, ER181395, ER181396, ER181397, ER181440, OUT-248 ER180200 |
| 7 | Symbol·Subpicture | OUT-249, OUT-262 |
| 8 | Text 작성·치환 | OUT-263, OUT-272 ER180005 |
- Demo: OUTPUT/DEMO/HWO_L4_OC.2.2.1_Drawing_Format_and_Standard_Management_Demo_v01_CATIA-UI_Offline.html
- StoryBoard: OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.2.2.1_Drawing Format and Standard Management_V1.pptx

## OC.2.1.3 무도면화를 위한 모델 정보 전달 — Step 5 · UC 5 · 항목 28 (OOTB 13 · Partial 11 · Gap 4)
| Step | 이름 | UC |
|---|---|---|
| 1 | 3D 치수·주석 작성 | OUT-237 |
| 2 | 자재 Status 가시화 | OUT-196 |
| 3 | 연관 문건 Open | OUT-243 |
| 4 | 형상 파일 추출 | OUT-209 |
| 5 | General Report | OUT-275 (이관) |
- Demo: OUTPUT/DEMO/HWO_L4_OC.2.1.3_Model-based_Information_Delivery_Demo_v01_CATIA-UI_Offline.html
- StoryBoard: OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.2.1.3_Model-based Information Delivery_V1.pptx

## OC.2.1.2 제작도/생산도(DN, DW) 자동 생성 — Step 5 · UC 3 · 항목 16 (OOTB 7 · Partial 8 · Gap 1)
| Step | 이름 | UC |
|---|---|---|
| 1 | 3D 치수 정의 | OUT-241 (일부) ER183763 |
| 2 | Area 설치도 View 추출 | OUT-244 (일부) ER181630, ER181631 |
| 3 | Tag·치수 자동 표기 | OUT-244 (일부) ER181630, ER181631, OUT-241 (일부) ER183763 |
| 4 | 치수 불일치 검토·승인 | OUT-241 (일부) ER183763 |
| 5 | 도면 데이터 Office 연계 | OUT-242 |
- Demo: OUTPUT/DEMO/HWO_L4_OC.2.1.2_Automatic_Fabrication_and_Production_Drawings_Demo_v01_CATIA-UI_Offline.html
- StoryBoard: OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.2.1.2_Automatic Fabrication and Production Drawings_V1.pptx

## OC.1.2.2 생산정보 입력 (Stage, 도장사양) — Step 4 · UC 4 · 항목 18 (OOTB 4 · Partial 12 · Gap 2)
| Step | 이름 | UC |
|---|---|---|
| 1 | 도장 Spec 관리 | OUT-236 |
| 2 | Paint Code 입력·가시화 | OUT-204 |
| 3 | 선체 생산 Code 매핑 | OUT-235 |
| 4 | 생산정보 일괄 입력 | OUT-234 (이관) |
- Demo: OUTPUT/DEMO/HWO_L4_OC.1.2.2_Production_Information_Input_Demo_v01_CATIA-UI_Offline.html
- StoryBoard: OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.1.2.2_Production Information Input_V1.pptx

## OC.1.2.1 Hole/Coaming 모델링 — Step 4 · UC 2 · 항목 13 (OOTB 4 · Partial 7 · Gap 2)
| Step | 이름 | UC |
|---|---|---|
| 1 | 관통 요청 생성 | OUT-207 (일부), OUT-208 (일부) |
| 2 | 요청 결재·이력 | OUT-207 (일부), OUT-208 (일부) |
| 3 | Hole·Carling 생성 | OUT-207 (일부), OUT-208 (일부) |
| 4 | 변경 시 갱신 요청 | OUT-207 (일부), OUT-208 (일부) |
- Demo: OUTPUT/DEMO/HWO_L4_OC.1.2.1_Hole_and_Coaming_Modeling_Demo_v01_CATIA-UI_Offline.html
- StoryBoard: OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.1.2.1_Hole and Coaming Modeling_V1.pptx

## OC.1.2.4 간섭/오류 검증 (무결점 검도) — Step 4 · UC 4 · 항목 21 (OOTB 7 · Partial 12 · Gap 2)
| Step | 이름 | UC |
|---|---|---|
| 1 | Obstruction·Dummy 정의 | OUT-268 ER180838 |
| 2 | Clash Check | OUT-276 (이관) ER181633 |
| 3 | Overlap Check | OUT-279 |
| 4 | Welding Seam Check | OUT-274 (이관) |
- Demo: OUTPUT/DEMO/HWO_L4_OC.1.2.4_Interference_and_Error_Verification_Demo_v01_CATIA-UI_Offline.html
- StoryBoard: OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.1.2.4_Interference and Error Verification_V1.pptx

## OC.1.1.1 Rule 정의/모델 속성(TAG) 입력 — Step 5 · UC 3 · 항목 17 (OOTB 6 · Partial 6 · Gap 5)
| Step | 이름 | UC |
|---|---|---|
| 1 | Area 정의·속성 | OUT-267 (일부) (이관) |
| 2 | Area 기반 속성 적용 | OUT-267 (일부) (이관) |
| 3 | Vendor PDF → Diagram | OUT-190 (이관) ER165657 |
| 4 | 설계 문서 학습·질의 | OUT-238 (일부) |
| 5 | AI Rule Check 반영 | OUT-238 (일부) |
- Demo: OUTPUT/DEMO/HWO_L4_OC.1.1.1_Rule_Definition_and_Model_Attribute_Input_Demo_v01_CATIA-UI_Offline.html
- StoryBoard: OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.1.1.1_Rule Definition and Model Attribute Input_V1.pptx

## OC.1.1.4 자동 생성 결과 검증 및 승인 판단 — Step 4 · UC 2 · 항목 8 (OOTB 2 · Partial 3 · Gap 3)
| Step | 이름 | UC |
|---|---|---|
| 1 | Vendor 도면 인식 | OUT-191 (일부) (이관) ER165658 |
| 2 | 3D Model 자동 생성·보정 | OUT-191 (일부) (이관) ER165658 |
| 3 | Check-off Rule 등록 | OUT-239 (일부) |
| 4 | 자동 검토·승인 판단 | OUT-239 (일부) |
- Demo: OUTPUT/DEMO/HWO_L4_OC.1.1.4_Verification_and_Approval_of_Generated_Results_Demo_v01_CATIA-UI_Offline.html
- StoryBoard: OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.1.1.4_Verification and Approval of Generated Results_V1.pptx

## 재생성
- 작업공간 스크립트: cfg.py(L4 Step 정의) → build_all.py(데모) → cap_all.py(캡쳐) → mk_sb_all.py(StoryBoard). 형식 기준 OUT-223 V5
