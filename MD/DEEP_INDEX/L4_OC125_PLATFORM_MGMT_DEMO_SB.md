---
Source File: OUTPUT/MAPPING/HWO_Outfitting_FitGap_L4_Req_ER_Mapping_v03.xlsx (Req_L4_ER, Item_Detail)
Source Type: 분석 결과 캐시 (Claude 산출물)
Scan Status: DEEP_INDEXED (OC.1.2.5 대상 UC 19건)
Scan Date: 2026-11-07
Topics: L4 기준 Use Case, 의장 공통, 데모, StoryBoard
Keywords: OC.1.2.5, 3DEXPERIENCE Platform 관리 및 표준화, L4 이관, CATIA-UI 데모
---

# L4 OC.1.2.5 데모 + StoryBoard (파일럿, 2026-11-07)

## 범위 결정 (사용자 선택)
- L4 1개 파일럿 → OC.1.2.5 / L4당 통합 데모 1개 / 배관 L4에 매핑된 공통 UC 11건은 공통 L4로 이관
- 이관 배정 (Assumption): 197·205·206 → OC.1.2.5 (이번 반영), 274·276 → OC.1.2.4, 211 → OC.2.2.1, 234 → OC.1.2.2, 190·191·275·267 → 해당 L4 차례에 결정

## L4 Step ↔ UC (Derived)
| Step | 이름 | UC |
|---|---|---|
| 1 | 작업환경 구성 | OUT-200, 271(ER179995), 240 |
| 2 | 모델 탐색·선택 | OUT-201, 194 |
| 3 | 표현·범위 제어 | OUT-198, 199(ER180121) |
| 4 | 실적 모델 재활용 | OUT-197(이관), 277 |
| 5 | 모델 다중 편집 | OUT-205(이관), 206(이관), 265, 273(ER180273) |
| 6 | 연계·일괄 관리 | OUT-264, 266 |
| 7 | 변경 이력·알람 | OUT-270(ER180845), 280(ER179998) |
| 8 | 표준 개발 Library | OUT-210, 269 |

- 합계: UC 19 / 항목 94 — OOTB 34 · Partial 46 · Gap 14 / ER 연결 UC 5
- 참고: 공통 64건 중 ER 연결 UC는 17건(ER 26개). 이전 답변의 25건은 잘못된 수치였고, 17건으로 정정함

## 산출물
- OUTPUT/DEMO/HWO_L4_OC.1.2.5_Platform_Mgmt_Demo_v01_CATIA-UI_Offline.html (three.js 내장, goStep(n) / #step=n)
- OUTPUT/STORYBOARD_L4/HWO_VC_D6.01_StoryBoard_Outfitting_L4_OC.1.2.5_Platform Management and Standardization_V1.pptx (12장: 표지 / Snake 8 / Fit-Gap 19 / Step 8 / P&O)
- 형식 기준: OUT-223 V5 (데모 캡쳐 StoryBoard). Step 장 = 데모 화면(우측 패널 제외 crop) + UC 표 + Gap 목록 + Description/Remarks
- 재생성: Claude 작업공간 스크립트(mk_sb.py, cap.py) — 다른 L4도 STEPS 정의만 바꿔 재사용 가능
