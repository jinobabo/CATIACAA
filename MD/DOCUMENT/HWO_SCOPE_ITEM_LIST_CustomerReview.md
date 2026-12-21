# HWO_SCOPE_ITEM_LIST_CustomerReview — Key Index

```text
Source File: 의장/SIL/HWO_SCOPE_ITEM_LIST_CustomerReview.xlsm
Source Type: Excel (.xlsm, VBA macro 포함)
Source Version: file mtime 2026-03-03 (Revision sheet: DS template Rev.4, 2020-05-27)
Scan Status: KEY_INDEXED (구조 전체 + 의장 섹션 통계)
Scan Date: 2026-10-06
Last Deep Scan Date: -
Topics: SIL, Scope Item List, Value Commitment, Quotation Model, 의장/구조/플랫폼/생산/AI
Keywords: L2-L5, ITEM, OOTB, Configuration, Customization, Confidence, Functional/Technical complexity, Trigram, ER
```

## 1. 문서 성격 (Confirmed)
- Dassault Systèmes 표준 **SIL(Scope Item List) 템플릿**에 HWO 요구사항을 채운 것. Value Commitment 종료 시 사용하는 추적표:
  Business Process(L2) → Sub Process(L3) → Activity(L4) → Task=ITEM(L5) + Fit/Gap·복잡도·Quotation.
- 시트: `Document Revision` / `READ_ME`(컬럼 작성 가이드) / `SCOPE ITEM LIST (SIL)`(본문) / `SIL EXEMPLE CHANGE MANAGEMENT`(작성 예시) / `DATA`(hidden, 드롭다운 목록)
- Macro: #1 Quotation 컬럼 검증(OOTB+CONF+CUSTO, 빈칸 → "OK"/"ISSUE"), #2 검증결과 삭제, #3/#4 Quotation_Model_DS_Internal 시트 import/삭제 (해당 시트는 이 파일에 없음).

## 2. SIL 시트 구조 (Confirmed)
Header row 7, 데이터 row 8–1692, freeze Q420, AutoFilter AB7:AB1692.

| 그룹 | 컬럼 | 내용 | 채움 현황 |
|---|---|---|---|
| Value Assessment | A–E | L2 Business Process, ISE, ISE maturity, Client Business Challenge, KVI | A만 (14) |
| Value Definition | F–K | L3 Sub Process, IPE, maturity, coverage, Pains, KPI | F만 (104) |
| Value Commitment | L–N | L4 Activity, Pains, Value contribution | L만 (274) |
| | O | L5 TASK = ITEM | 1,030 |
| Description | P–S | Description, Business Role, BPS Owner/Consumer | P만 (397; L5 하위 ①②③ 세부행 포함) |
| Status & Type | T–U | Item Status, Type | **비어 있음** |
| Priorities | V–X | Customer Priority, VC Priority, Phase Target | **비어 있음** |
| Reference | Y–Z | Proof of Value, DS Best Practices | Z 37건 (ER 번호, "to be created", "New", "O") |
| Solution Path | AA | Solution Convergence Type | **비어 있음** |
| Use Case | AB | Use case To Be Document | 403건, 값 1–5 (의미 불명확 → 확인 필요) |
| DS Role | AC | Trigram (License) | 903 (94종) |
| Complexity | AD–AI | OOTB / Configuration / Customization / Confidence / Functional / Technical | 1,251 |
| Quotation | AJ | OK / NA (macro 결과) | 1,685 |

드롭다운 값 (DATA 시트):
- Item Status: Identified / Analyzed / Explained / Complete / Questions / Reviewed
- Type: Functional / Non Functional / Technical_Interface / Technical_Data Transfer / Technical_Others
- Priority: Must have / Should have / Nice to have
- Solution Convergence: OOTB / OOTB+CONF / OOTB GAP without resolution path yet / OOTB GAP: Customer Process re-engineering / OOTB GAP: ER / OOTB GAP: Tactical / OOTB GAP: Customization / CUSTOMIZATION
- OOTB·Conf·Custo: None / Low / Medium / High / Complete; Confidence & Functional: Low / Medium / High (+Extrem); Technical: Simple / Moderate / Difficult
- Offer Maturity: ENTER / DEVELOP / REFERENCE / REPLICATE

## 3. L2 / L3 분포 (Confirmed)
| L2 | L4 | L5 |
|---|---|---|
| 구조 (Structure) | 25 | 156 |
| **의장 (Outfitting)** (rows 265–557) | 27 | 188 |
| 플랫폼 (PLM) | 95 | 351 |
| 생산 (DM) | 33 | 165 |
| AI | 30 | 63 |
| Data Modeling | 23 | 72 |
| Infrastructure | 13 | 18 |
| Interface (SCM/SAP/APS/공통) | 19 | 3 |
| Data Migration | 4 | 4 |
| Project Authority | 2 | 9 |
| 표준 템플릿 | 3 | 1 |
| Business Process Scoping & Delivery / Design Authority / Integration Authority | 0 | 0 (제목만) |

## 4. 의장 섹션 (rows 265–557)
L3 → L4 (row):
- Modeling (266): Piping 267, Elec 287, Structure 316, Revision 관리 351, HVAC 364, ACCOM 368, GENERAL 380
- DRAWING (397): Piping 398, Structure 402, Accom 404, General 408
- DIAGRAM (421): Piping 422, Diagram 446, HVAC 473
- SIMULATION (477): ACCOM 478, ELEC 480, GENERAL 483
- ANALYSIS (485): Structure 486, HVAC 489
- UTIL (493): ACCOM 494, HVAC 497, ELEC 499, GENERAL 509
- Digram - PLM / Util - PLM / BOM - PLM (소수 항목)

통계 (평가된 248행 기준):
- Trigram: OU3SM 145, TIC 29, SHE 27, ACDEM 13, TER 8, BCMDC 3 …
- OOTB High 134 / Low 57 / None 50 / Medium 7; Configuration 전부 Low; Customization None 134 / Medium 57 / High 50 / Low 7
- Confidence High 200 / Low 25 / Medium 23; Functional Low 134 / Medium 64 / High 38 / Extrem 12; Technical Simple 136 / Moderate 100 / Difficult 12
- L5 188 + 하위 세부행(①②…) 68

## 5. 관찰 사항 (Derived)
- OOTB↔Customization이 거의 항상 쌍으로 입력됨 (High/None, Low/Medium, None/High, Medium/Low) → 사실상 1개 판정값을 두 컬럼에 펼친 형태.
- Configuration은 거의 일괄 Low → 실질 판정 정보 없음.
- 고객 리뷰 필수 컬럼(Status, Type, Priority, Solution Convergence Type, Business Role)이 전부 비어 있음 → 최종본 작성 시 채워야 할 핵심 영역.
- ER 번호는 Z(DS Best Practices) 컬럼에 일부(약 30건)만 비정형으로 기록됨.
- AB(1–5) 값은 헤더와 의미가 맞지 않음 (우선순위 또는 UC 단계 번호 가능성) → 사용자 확인 필요.

## 6. 산출물 이력
- 2026-10-06 v01: `OUTPUT/DOCUMENT/HWO_SCOPE_ITEM_LIST_Outfitting_v01.xlsm` — 의장 범위만, To-Be L4 기준 골격.
  - Source L1–L4: `OUTPUT/BAL_L4_Process/BAL_Activities_with_Descriptions_의장_L3고정_고객프로세스병합_v1.3_3DX_Req.xlsx` (BAL & Activities 시트, 설명=G열)
  - 매핑: BAL L1 → 섹션 행(A), BAL L2 → SIL L2(A), BAL L3 → SIL L3(F), BAL L4 → SIL L4(L, "L3코드.순번" 부여 — Req_Trace L4 No.와 일치), L4 설명 → P
  - 규모: L1 6 / L2 21 / L3 55 / L4 290 (rows 8–379). L5·Status·Type·Priority·Complexity 등은 공란(사용자 추후 작성)
  - 템플릿(Revision/READ_ME/예시/DATA 시트, 매크로, 버튼) 원본 유지. 드롭다운(T,U,V,AA,AD–AI) 8–379행 재설정, AutoFilter A7:AJ379
  - 같은 v1.3 파일의 Req_Trace 시트(L4 ↔ OUT Scope Item ↔ ER)를 L5/ER 채울 때 활용 가능
- 2026-10-06 v02: `OUTPUT/DOCUMENT/HWO_SCOPE_ITEM_LIST_Outfitting_v02.xlsm` — v01 + L5 작업 Step (O열, "L4코드.순번")
  - L4 290개 × 4~7 Step = L5 1,485개 (rows 8–1864). L5는 Claude 초안(Estimate): L4 설명·고객 프로세스 참조(J)·To-Be 방향(K) 기반
  - 반복 Activity(내부 검도/승인, 선주/선급 승인, 배포, POS/TE/PO/V/D, 서포트, 생산정보, 자재수급/변경, 중량, 간섭검토, 승인도 작성)는 공통 Step 패턴 적용
- 2026-11-13 v04: `OUTPUT/DOCUMENT/HWO_SCOPE_ITEM_LIST_Outfitting_v04.xlsm` — L5 기준 OOTB/GAP 판정본 (v03 패키지 XML 직접 편집 → 매크로·버튼·도형 유지)
  - L1~L5: BAL v06 'BAL L5' 시트 (L5 1,553건, rows 8–1974). v02/v03의 Claude L5 초안(1,485)은 대체됨
  - 판정 입력: BAL L5 '고객 Requirement (L5 Mapping)'(요구 265건, L5 159개) × FitGap_L4_Req_ER_Mapping_v03 (Req_L4_ER 280건 · Item_Detail 1,413 항목 · ER 상태 2026-09-02)
  - 요구 판정: ER 연결 → OOTB GAP : ER / Gap 포함 → OOTB GAP : Customization / Partial만 → OOTB+CONF / Fit/Gap 미작성 → OOTB GAP without resolution path yet. L5 = 매핑 요구 중 최중 판정. 요구 없는 L5 = OOTB(Assumption, Status Identified)
  - 결과: L5 1,553 = OOTB 가정 1,394 / CONF 36 / Customization 59 / ER 61 / 판정 필요 3. 요구 280 = CONF 88 / Customization 109 / ER 77 / 판정 필요 6 (L5 미배정 15건은 L4 후보만), OOTB 확인 0
  - SIL 열: T Status, U Type, Z ER(상태), AA Solution Convergence(조건부 서식), AB OUT, AK~AU 추가(공종·L4/L5 No.·요구·ER·Fit/Gap 수·개발 필요 상위 3·판정 근거·공통 그룹). 신규 시트 L5_Summary(수식 194개), Dev_Item_List(요구 280행)
  - 미작성: Priority, Business Role, DS Role, Complexity quotation(AD–AI)
- 2026-11-13 v05: `OUTPUT/DOCUMENT/HWO_SCOPE_ITEM_LIST_Outfitting_v05.xlsm` — v04와 같은 규칙, L5 기준을 사용자 보완본 `BAL_..._v1.3_3DX_Req_1010_AsIs반영_v06-R1PAdd.xlsx`(BAL L5 1,514건, 요구 매핑 L5 307개·OUT 269건, 1 OUT → 복수 L5 매핑 113건)로 교체
  - 결과: L5 1,514 = OOTB 가정 1,207 / CONF 67 / Customization 126 / ER 111 / 판정 필요 3. 요구 280 판정은 v04와 동일(CONF 88 / Customization 109 / ER 77 / 판정 필요 6), L5 미배정 11건(OUT-153·196·207·208·209·210·235·236·267·277·280)
  - OUT-153은 v06에서 L5 매핑이 있었으나 R1PAdd에서 빠짐 (확인 필요). SO L5 292→256, EL 412→409
  - Dev_Item_List: 복수 L5는 L5 열에 줄바꿈으로 모두 표기, 공종은 첫 매핑 L5 기준
