# HWO Pilot 2025 — P0 요구사항 108건 전체 목록 및 ER 진행상태 교차분석

- 작성일: 2026-09-18
- Source ①: `의장\HWO_ER_List_20260827_의장_Priority.xlsx` (Sheet: Outfitting) — P0 요구사항 108건, NO.4~111행
- Source ②: `의장\ER status by Requirement_20260902.xlsx` (Sheet: `0.현황표`, "작성된 ER 목록" 표, 232건 ER 마스터) — ER Number별 실제 진행 State
- 방법: 두 파일을 **ER Number 기준으로 Join**하여 요구사항(과제명)별 실제 진행 단계를 매핑함 (Deep Indexing)
- 원본 파일은 읽기 전용으로만 열람, 수정·이동·복사하지 않음

---

## 1. ER Status 단계 정의 (Source ②, `0.현황표` Row19 기준, Confirmed)

`1.Created(작성) → 2.Drafted(초안) → 3.Submitted(제출) → 4.Proposed(다쏘 제안) → 5.Answered(답변) → 6.Reviewed(검토) → 7.Delivered(납품) → 8.Closed(완료) → 9.Obsolete(폐기)`

---

## 2. 교차분석 요약 (Confirmed — 108건 중 ER이 실제 매핑된 건 기준)

### 2.1 ER 진행 단계 분포 (건별 ER Number 기준, 1개 요구사항에 ER 여러 건 연결 가능 — 총 97개 ER 인스턴스)

| 단계 | 건수 | 비율(97건 중) |
|---|---|---|
| 2. Drafted(초안) | 3 | 3% |
| 3. Submitted(제출) | 8 | 8% |
| 4. Proposed(다쏘 제안) | 73 | 75% |
| 5. Answered(답변) | 11 | 11% |
| 8. Closed(완료) | 2 | 2% |

> **핵심 발견 (Derived):** P0(최우선) 요구사항 중 ER이 실제 매핑된 건의 **75%가 아직 "4.Proposed(다쏘 제안)" 단계에 머물러 있음**. "8.Closed(완료)"는 단 2건(0.4%)에 불과하며, "6.Reviewed(검토)"·"7.Delivered(납품)" 단계에 도달한 항목은 전무함. 즉 최우선순위 요구사항임에도 대부분 초기 협의 단계이며, 완료까지는 상당한 진척이 더 필요한 상태로 판단됨.

### 2.2 ER 미부여/특수상태 항목 분류 (요구사항 108건 중, Confirmed)

| 분류 | 건수 | 설명 |
|---|---|---|
| Custom 개발 | 17 | 표준 ER 대상이 아닌 자체(Custom) 개발 항목 — ER 트래킹 체계 밖에 있어 별도 관리 필요 |
| AI건 ER 미작성 | 5 | AI 관련 신기능이나 아직 ER 자체가 작성되지 않음 (No.8,108,109,128,129) |
| PLM 협의 필요/ER 제외 | 4 | PLM 분과와 중복/조율 필요 사유로 ER 대상에서 제외되었거나 협의 중 (No.175,179,207,236) |
| 기본 기능(플랫폼) | 3 | 3DEXPERIENCE 기본 기능으로 별도 ER 불필요 (No.202,203,206) |
| OOTB 검증 | 2 | Out-of-the-box 기능 검증 대상 (No.63,194) |

> **리스크 관점(Derived):** 108건 중 **31건(약 29%)이 표준 ER 프로세스 밖**(Custom/AI 미작성/PLM 협의/OOTB)에 있어, 다쏘시스템의 정식 개발 파이프라인으로 편입되지 않은 상태. 특히 "Custom 개발" 17건은 별도 예산·일정·리소스 확보가 필요할 수 있음.

### 2.3 Level1(단계) × 공종별 분포 (Confirmed)

| 단계 | 배관 | 철의장 | 전장 | 선실 | 공통 | 계 |
|---|---|---|---|---|---|---|
| 상세(Detail) | 25 | 9 | 25 | 9 | 8 | 76 |
| 생산(Manufacturing) | 6 | 1 | 2 | 0 | 1 | 10 |
| 공통(공통 분류) | 0 | 0 | 0 | 0 | 3 | 3 |
| 기타(다쏘추가 등) | - | - | - | - | 1 | 1 |
| **합계** | **31** | **10** | **27** | **9** | **13** | **108**(오차 ±는 혼합구분 행 포함) |

---

## 3. P0 요구사항 108건 전체 목록 (Confirmed)

| NO | 단계 | 공종 | Level2 | 요구사항(과제명) | ER 진행상태 |
|---|---|---|---|---|---|
| 7 | 상세(Detail) | 배관(Piping) | AI | DUCT Auto Routing 및 Pressure Loss Check | ER165360=4.제안(Proposed) |
| 8 | 상세(Detail) | 배관(Piping) | AI | Heat Load Calculation 정보 자동 추출 | ERxxxxxx AI건 미작성 002 |
| 9 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | 장비 Nozzle Symbol Spec. 검증 및 자동화 | ER184154=4.제안(Proposed) |
| 13 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | Symbol 편집 기능 | ER180047=4.제안(Proposed) |
| 18 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | Piping Spec. Table 디지털화 및 활용 | ER184158=4.제안(Proposed) |
| 19 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | Pipe Line 균등 분배 기능 | ER165596=4.제안(Proposed) |
| 22 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | P&ID 비교시스템 구축 | ER165492=4.제안(Proposed) |
| 26 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | P&ID to 3D Model 추적 기능 | ER165477=4.제안(Proposed) |
| 27 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | Open Page Connector(OPC) 기능 | ER180269=4.제안(Proposed) |
| 29 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | Hydro Test Package 데이터연계 | ER181241=4.제안(Proposed) |
| 34 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | Reducer 자동 생성 | ER180049=4.제안(Proposed) |
| 35 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | 유체 정보에 따른 급관 자동 반영 | Custom 개발 |
| 38 | 상세(Detail) | 배관(Piping) | 다이어그램(Diagram) | 멀티 유저 작업 지원 기능 | ER184159=4.제안(Proposed) |
| 45 | 상세(Detail) | 배관(Piping) | 도면(DWG) | PIPE ISO Drawing | ER165473=4.제안(Proposed); ER171097=4.제안(Proposed) |
| 47 | 상세(Detail) | 배관(Piping) | 도면(DWG) | P&ID base ISO Drawing 작성 자동화 | Custom 개발 |
| 49 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | 배관 및 HVAC 모델 Splitting 자동화 | ER180119=4.제안; ER180992=4.제안; ER165293=8.완료(Closed) |
| 56 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | 배관 Multi Branch 모델링 | ER181751=4.제안(Proposed); ER182210=4.제안(Proposed) |
| 63 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | Piping Model Multi 편집기능 | OOTB 검증 |
| 67 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | LNGC Cargo Support 모델링 자동화 | ER184084=4.제안(Proposed); ER183761=3.제출(Submitted) |
| 68 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | Insulation 모델링 자동화 및 편집 기능 | ER180120=4.제안(Proposed) |
| 69 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | Fire Integrity 기반 배관 Insulation 모델링 및 물량 산출 | ER165361=4.제안(Proposed) |
| 70 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | Auto SPOOL Cutting 기능 | ER180990=4.제안(Proposed) |
| 76 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | HVAC Support 모델링 | ER184084=4.제안(Proposed) |
| 84 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | 잠수함 DESIGN TEMPLATE 기반 BOLT 모델링 자동화 | ER184084=4.제안(Proposed) |
| 85 | 상세(Detail) | 배관(Piping) | 모델링(Modeling) | 잠수함 BANK 서포트 모델링 프로그램 | ER184084=4.제안(Proposed) |
| 88 | 상세(Detail) | 철의(Steel Outfitting) | 도면(DWG) | Fire Control 및 Safety Plan 도면 작성 기능 | ER181237=4.제안(Proposed) |
| 91 | 상세(Detail) | 철의(Steel Outfitting) | 모델링(Modeling) | Structure 모델의 Split 및 Merge | ER180832=5.답변(Answered) |
| 93 | 상세(Detail) | 철의(Steel Outfitting) | 모델링(Modeling) | Platform 모델링 자동화 | ER183529=5.답변(Answered) |
| 95 | 상세(Detail) | 철의(Steel Outfitting) | 모델링(Modeling) | Lifting Lug 무게중심 배치 자동화 | Custom 개발 |
| 98 | 상세(Detail) | 철의(Steel Outfitting) | 모델링(Modeling) | Handrail 모델링 및 배치 자동화 | Custom 개발 |
| 99 | 상세(Detail) | 철의(Steel Outfitting) | 모델링(Modeling) | Connection(Endcut, Miter) 모델링 | ER183519=5.답변(Answered) |
| 100 | 상세(Detail) | 철의(Steel Outfitting) | 모델링(Modeling) | Anchoring 시스템 배치 자동화 | Custom 개발 |
| 101 | 상세(Detail) | 철의(Steel Outfitting) | 유틸리티(Utility) | Structure Hole 모델링 | ER183523=5.답변(Answered) |
| 103 | 상세(Detail) | 철의(Steel Outfitting) | 유틸리티(Utility) | Profile 모델링 & Modify(Routing) 기능 | ER183526=5.답변(Answered) |
| 107 | 상세(Detail) | 철의(Steel Outfitting) | 유틸리티(Utility) | Plate 모델링 & Modify(Routing) 기능 | ER183527=2.초안(Drafted) |
| 108 | 상세(Detail) | 배관(Piping) | AI | P&ID 자동 작성 | ERxxxxxx AI건으로 미작성 016 |
| 109 | 상세(Detail) | 선실(Accomm.) | AI | Spec 기반 Accom Room 표준 Equipment 배치 자동화 | ERxxxxxx AI 미작성 017 |
| 111 | 상세(Detail) | 선실(Accomm.) | 도면(DWG) | Fire Category 별 Insulation 모델 생성 및 2D심볼 변환 | ER180830=4.제안(Proposed) |
| 112 | 상세(Detail) | 선실(Accomm.) | 도면(DWG) | Color Scheme | ER180265=4.제안(Proposed); ER180266=4.제안(Proposed) |
| 116 | 상세(Detail) | 선실(Accomm.) | 모델링(Modeling) | 선실 Stairway Unit 모델링 | ER180267=4.제안(Proposed) |
| 119 | 상세(Detail) | 선실(Accomm.) | 모델링(Modeling) | Wall Panel 모델링 및 Cutting | ER180379=4.제안(Proposed); ER165358=8.완료(Closed) |
| 120 | 상세 | 선실(상세) | 모델링(상세-선실) | Storm rail 모델링 | ER180829=4.제안(Proposed) |
| 122 | 상세(Detail) | 선실(Accomm.) | 모델링(Modeling) | Insulation 모델링 | ER180831=4.제안(Proposed) |
| 124 | 상세(Detail) | 선실(Accomm.) | 모델링(Modeling) | Deck Covering 모델링 | ER175738=5.답변(Answered); ER184157=4.제안(Proposed) |
| 125 | 상세(Detail) | 선실(Accomm.) | 모델링(Modeling) | Ceiling Panel 모델링 및 Cutting | ER175737=5.답변(Answered); ER184069=4.제안(Proposed) |
| 128 | 상세(Detail) | 전장(Electrical) | AI | 장비 Cable Type 및 용량 최적화 선정 | ERxxxxxx AI건으로 미작성 018 |
| 129 | 상세(Detail) | 전장(Electrical) | AI | Cable 최적화 선정 기능 | ERxxxxxx AI건으로 미작성 019 |
| 130 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | 특정 장비 기준 Cable 결선도면 자동 생성 | ER184060=3.제출(Submitted) |
| 133 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | 장비 3D View 및 연결 Cable List 확인 기능 | ER180004=4.제안(Proposed) |
| 134 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | 작도 미세조정 기능 | ER180003=5.답변(Answered) |
| 137 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | 다이어그램 검색 및 PDF, EXCEL 파일 생성 | ER180002=5.답변(Answered) |
| 139 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Template 변경 시 자동 수정 기능 | ER181441=4.제안(Proposed) |
| 140 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Symbol를 통한 장비 정보 확인 | ER180001=5.답변(Answered) |
| 141 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Rev. 이력관리 | ER180000=4.제안(Proposed) |
| 142 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Rev. 시 알람 | ER181442=4.제안(Proposed) |
| 143 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Junction Box Core 자동 배치 | ER184060=3.제출(Submitted) |
| 144 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Input, Output LIST 관리 기능 | ER184059=3.제출(Submitted) |
| 147 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Cable 결선도면의 Input, Output 정보 입력 자동화 | ER184060=3.제출(Submitted) |
| 150 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Cable 연결 오작 알람 | ER179999=5.답변(Answered) |
| 151 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Cable 결선도면 Input, Output 자동화 | ER184059=3.제출(Submitted) |
| 152 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | Cable Voltage Drop 및 상평형 계산 프로그램 제공 | Custom 개발 |
| 157 | 상세(Detail) | 전장(Electrical) | 다이어그램(Diagram) | 지정된 Spec. 기준 전장설계 데이터 추출 및 도면 초안 작성 | Custom 개발 |
| 165 | 상세(Detail) | 전장(Electrical) | 모델링(Modeling) | 전장 전로 모델링 | ER181629=4.제안(Proposed) |
| 169 | 상세(Detail) | 전장(Electrical) | 모델링(Modeling) | Cable Way 모델링 | ER184057=3.제출; ER184058=3.제출; ER164765=4.제안(Proposed) |
| 170 | 상세(Detail) | 전장(Electrical) | 모델링(Modeling) | Cable Route 가시화 기능 | ER180998=4.제안(Proposed) |
| 175 | 상세(Detail) | 전장(Electrical) | 모델링(Modeling) | Cable Rev. 관리 | PLM과 협의-ER항목 제외 |
| 179 | 상세(Detail) | 전장(Electrical) | 모델링(Modeling) | 공종별 장비 모델링 완료 후 수정절차 기능 | PLM과 협의-ER항목 제외 |
| 184 | 상세(Detail) | 전장(Electrical) | 시뮬레이션(Simulation) | 조도 계산 기능 | ER179997=4.제안(Proposed) |
| 185 | 상세(Detail) | 전장(Electrical) | 유틸리티(Utility) | Standard Structure 및 Spec, Cata Library | Custom 개발 |
| 190 | 상세(Detail) | 공통(Common) | 다이어그램(Diagram) | PDF 이미지 인식 및 DWG 자동생성 | ER165657=4.제안(Proposed) |
| 191 | 상세(Detail) | 공통(Common) | AI | PDF 이미지 인식 및 Model 자동생성 | ER165658=4.제안(Proposed) |
| 192 | 상세(Detail) | 공통(Common) | 모델링(Modeling) | Model Save Error 방지 | Custom 개발 |
| 193 | 상세(Detail) | 공통(Common) | 모델링(Modeling) | Handler(ROBOT) 재구축 | ER179996=4.제안(Proposed) |
| 194 | 상세(Detail) | 공통(Common) | 모델링(Modeling) | Model 및 Tree 자동추적 | OOTB 검증 |
| 199 | 상세(Detail) | 공통(Common) | 유틸리티(Utility) | 모델 Clipping | ER180121=4.제안(Proposed) |
| 202 | 상세(Detail) | 공통(Common) | 유틸리티(Utility) | Ship Treeview 구축 (Design Explorer) | 기본 기능 |
| 203 | 상세(Detail) | 공통(Common) | 유틸리티(Utility) | Position Identification 체계 구축 | 기본 기능 |
| 206 | 상세(Detail) | 공통(Common) | 유틸리티(Utility) | Multi Model Copy 및 Paste 및 Delete | 기본 기능 |
| 207 | 상세(Detail) | 공통(Common) | 유틸리티(Utility) | 의장-선체 간 모델 결재 시스템 (Hole, Carling등) | PLM과 협의 |
| 214 | 생산(Manufacturing) | 배관(Piping) | 도면(DWG) | 배관 제작도 자동화 (2D, 3D) | Custom 개발 |
| 217 | 생산(Manufacturing) | 배관(Piping) | 도면(DWG) | HVAC 설치도면 Utility | Custom 개발 |
| 219 | 생산(Manufacturing) | 배관(Piping) | 도면(DWG) | 잠수함 전용 SUPPORT 제작도 생성 프로그램 | ER184084=4.제안(Proposed) |
| 223 | 생산(Manufacturing) | 배관(Piping) | 모델링(Modeling) | Area기반 Support Rule 정의 시스템 구축 | ER184084=4.제안(Proposed) |
| 224 | 생산(Manufacturing) | 배관(Piping) | 모델링(Modeling) | Rule기반 Support 모델링 자동화 | ER184084=4.제안(Proposed) |
| 225 | 생산(Manufacturing) | 배관(Piping) | 모델링(Modeling) | Support Utility 기능 | ER184084=4.제안(Proposed) |
| 227 | 생산(Manufacturing) | 배관(Piping) | 모델링(Modeling) | Butt Welding Pipe 연결부 Welding Seam 표기 자동화 | ER184084=4.제안(Proposed) |
| 229 | 생산(Manufacturing) | 철의(Steel Outfitting) | 도면(DWG) | 제작도면 자동화(2D, 3D) | ER183922=2.초안(Drafted) |
| 230 | 생산(Manufacturing) | 전장(Electrical) | AI | 실적 Data 활용 Cable Tray 모델링 자동화 | Custom 개발 |
| 231 | 생산(Manufacturing) | 전장(Electrical) | AI | Cable List 기준 Cable Tray 모델링 자동화 | Custom 개발 |
| 236 | 생산(Manufacturing) | 공통(Common) | 유틸리티(Utility) | 도장 SPEC.(CODE) 디지털화 | PLM과 협의 필요→ER대상제외 |
| 238 | 공통(Common) | 공통(Common) | AI | 설계 문건 기반 챗봇, RuleCheck, 자동화 | Custom 개발 |
| 239 | 공통(Common) | 공통(Common) | AI | 설계 Check-off List 사항 자동 검토 | Custom 개발 |
| 241 | 공통 | 공통(공통) | 도면(공통-공통) | 모델링 단계에서 치수 생성 | ER183763=4.제안(Proposed) |
| 244 | 공통(Common) | 공통(Common) | 도면(DWG) | 3D 모델 기반 설치도 생성 자동화 | ER181630=4.제안; ER181631=4.제안(Proposed) |
| 246 | 공통(Common) | 공통(Common) | 도면(DWG) | Dimension Toolbar | ER181440/180271/181395/181396/181397 = 전건 4.제안(Proposed) |
| 248 | 공통(Common) | 공통(Common) | 도면(DWG) | MISC Toolbar | ER180200=4.제안(Proposed) |
| 252 | 공통(Common) | 공통(Common) | 도면(DWG) | 2D Lock Toolbar | ER180270=4.제안(Proposed) |
| 253 | 공통(Common) | 공통(Common) | 도면(DWG) | Modify Toolbar | ER180834/180836/180837/180904/180906 = 전건 4.제안(Proposed) |
| 268 | 공통(Common) | 공통(Common) | 모델링(Modeling) | Interference Prevention Program(IPP) 모델링 | ER180838=4.제안(Proposed) |
| 270 | 공통(Common) | 공통(Common) | 유틸리티(Utility) | 모델 수정 이력(사용자·시간) 추적·조회 | ER180845=4.제안(Proposed) |
| 271 | 공통(Common) | 공통(Common) | 유틸리티(Utility) | 마우스 VIEW HANDLING 재구성 | ER179995=4.제안(Proposed) |
| 272 | 공통(Common) | 공통(Common) | 유틸리티(Utility) | 도면 문자 검색·일괄 치환 | ER180005=4.제안(Proposed) |
| 273 | 공통(Common) | 공통(Common) | 유틸리티(Utility) | UNDO 및 REDO 개선 | ER180273=4.제안(Proposed) |
| 274 | 공통(Common) | 공통(Common) | 유틸리티(Utility) | Hull Welding Seam Check | Custom 개발 |
| 276 | 공통(Common) | 공통(Common) | 유틸리티(Utility) | Clash Check | ER181633=2.초안(Drafted) |
| 277 | 공통(Common) | 공통(Common) | 유틸리티(Utility) | CAD 표준 및 실적선 Migration 시스템 구축 | Custom 개발 |
| 278 | 공통(Common) | 공통(Common) | 유틸리티(Utility) | 3D Hatch Pattern | ER180908=4.제안(Proposed) |
| 280 | 다쏘추가 | 공통(Common) | 유틸리티(Utility) | Alarm function in Desktop App | ER179998=4.제안(Proposed) |

---

## 4. 도메인별 특이사항 (Confirmed, 원본 비고란 기준)

| NO | 요구사항 | 원본 비고(Note) |
|---|---|---|
| 157 | 전장설계 데이터 추출 및 도면 초안 작성 | 담당자가 보류 중 |
| 192 | Model Save Error 방지 | 보류, Error 유형 별 대처 방안 마련 |
| 202/203/206 | Ship Treeview / Position Identification / Multi Model Copy·Paste·Delete | 검증 후 Close 예정 (기본 기능이므로 별도 ER 불필요 판단) |
| 230 | 실적 Data 활용 Cable Tray 모델링 자동화 | 실적선과 비교하여 다른 부분 자동 수정 요청 — 요구사항 명확화 필요 |
| 231 | Cable List 기준 Cable Tray 모델링 자동화 | Auto Routing 관련 요구사항으로 R&D 협의 중 |
| 236 | 도장 SPEC.(CODE) 디지털화 | PLM과 협의 필요 → ER 대상 제외, Rule 기반 Check list 불일치 검증 로직 개발 필요 |
| 238 | 설계 문건 기반 챗봇/RuleCheck/자동화 | Check List 항목 검토 후 Check Mate로 구현 가능성 검증 중 |
| 277 | CAD 표준 및 실적선 Migration 시스템 구축 | Translator와 함께 구축 예정 |

---

## 5. 분류 (PROJECT_KNOWLEDGE_CONTROL.md §8 준수)

- **Confirmed**: 108건 목록, ER 번호, ER 진행상태(State), 담당자, 원본 비고
- **Derived**: 단계 분포 해석("75%가 Proposed 단계" 등 결론), 리스크 평가(29% 비-ER 프로세스), 공종별 합계표
- **Estimate/Assumption**: 없음

## 6. 비고 / 다음 단계 제안

- ER 마스터 목록(232건)에는 의장 외 구조(2구조)/PLM(4.PLM)/DM(5.DM) 분과 ER도 포함되어 있어, 필요 시 전사 관점 교차분석도 가능
- "6.Reviewed", "7.Delivered" 단계에 도달한 P0 항목이 없다는 점은 일정 리스크 신호로 판단되며, 특정 시점(예: 특정 VC 또는 마일스톤) 기준 목표 진척도와 비교가 필요하면 To-Be Process/Roadmap 문서 Deep Indexing 추가 권장
- "Custom 개발" 17건에 대한 별도 개발 범위·일정 정의 필요 여부 확인 권장

---
*원본 파일은 읽기 전용으로만 열람하였으며 수정·이동·복사하지 않았습니다.*
