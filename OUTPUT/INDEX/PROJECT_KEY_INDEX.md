# PROJECT KEY INDEX (Light / Key Indexing)

- 작성일: 2026-09-18
- 인덱싱 방식: PROJECT_KNOWLEDGE_CONTROL.md 4장 정책에 따른 **Key Indexing (Light)**
- 범위: 파일명 / 폴더 구조 / 파일 메타데이터 기반. 문서 본문 상세 분석(Full/Deep Indexing)은 수행하지 않음.
- 대상 루트: `D:\01.Proposal\04 Hanwha OCEAN\000.1 HWO Pilot 2025\02.Project\Claude`

---

## 1. 요약 (Confirmed)

| 항목 | 값 |
|---|---|
| 총 파일 수 | 160개 (제어 문서 1개 제외 시 159개) |
| 최상위 Domain 폴더 | `의장` (Outfitting) 1개 |
| 하위 폴더 수 | 13개 |
| 파일 형식 분포 | .jpg 50, .pdf 37, .xlsx 32, .pptx 21, .vsdx 8, .docx 3, .zip 3, .vsd 2, .xlsm 1, .drawio 1, .mp4 1, .md 1 |
| 최근 수정일 범위 | 2025-10-21 ~ 2026-09-16 |

> **Note (Derived):** 현재 Knowledge Base는 CATIA/3DEXPERIENCE/AVEVA 관련 파일명이 직접 발견되지 않음. 파일명 기준으로는 **BPM(Business Process Management)/ER(Engineering Requirement)/BAL(Business Architecture Leveling) 중심의 의장(Outfitting) 업무 프로세스 혁신·설계협업 프로젝트** 자료로 판단됨 (PROJECT_KNOWLEDGE_CONTROL.md의 CAD/PLM/AVEVA Migration 시나리오와는 다른 스코프일 가능성 — Assumption, 사용자 확인 필요).

---

## 2. Project / Workstream / Domain 구조 (Derived)

```
의장 (Outfitting Domain)
├── AS IS Process           — 현행 프로세스 실사 자료 (사진 46장 + 동영상 1개, 2025-10-21 촬영)
├── To-Be Process           — 목표 프로세스 정의 자료 (PPT/PDF, BAL·Piping·Steel Outfitting 별)
├── last M&O Processes      — 과거(2018~2019) M&O 표준 프로세스 Visio 원본 (Fluid/Electrical/Enterprise Collaboration/Production Engineering)
├── Specification           — 요구사항 명세서 (PES-REQ)
├── 설계추가개발항목_20260910 — 설계 자동화/추가개발 요청 항목 (PDF 30건) + 동일 내용 zip
├── 전장                     — 전기(Electrical) 관련 자료 (Cable List)
├── ref                     — 참고자료 (타사/HHI 사례)
└── (의장 루트)              — BAL, ER List, SIL, 프로세스 리스트, 설계협업계획 등 최상위 관리 문서
```

### Workstream (파일명 기준 Derived)
- **Steel / Steel Outfitting (철의장)** — Steel Layout, Business Architecture Leveling_v0.0.8_Steel Outfitting, To-Be Process Definition_Steel Outfitting
- **Piping (배관)** — Business Architecture Leveling_Piping, To-Be Process Definition_Piping, 배관_설계 협업 상세 계획, Fluid Process(M&O 구자료)
- **Electrical (전장/전기)** — Electrical_Design_L1_L4_Process, CABLE LIST, Electrical_Process(M&O 구자료), 전장_설계 협업 상세 계획
- **Outfitting 공통/BAL (Business Architecture Leveling)** — v0.0.5~v0.0.8, L1~L4 v1~v1.2 시리즈
- **ER (Engineering Requirement) 관리** — HWO_ER_List 시리즈, ER status by Requirement 시리즈
- **Process 혁신/BPMN** — LNGC 기반 AX 전환 TO-BE PROCESS_BPMN, TOBE_하위프로세스_5개도메인
- **Enterprise Collaboration / Production Engineering** — last M&O Processes 하위 Visio 자료

### 고객/조직 (Confirmed, 폴더/파일명 기준)
- 고객사: Hanwha OCEAN (HWO)
- 프로젝트: HWO Pilot 2025 (제안 단계, `04 Hanwha OCEAN\000.1 HWO Pilot 2025\02.Project`)
- 참고 비교 대상: HHI (현대중공업) ToBe Workshop 자료 1건 (`의장\ref`)

---

## 3. 주요 기술/업무 키워드 (파일명 기반 Derived)

| 구분 | 키워드 |
|---|---|
| 프로세스/방법론 | BAL(Business Architecture Leveling), BPMN, To-Be Process, AS-IS Process, L1~L4 Process Leveling, M&O Process |
| 요구/관리 문서 | ER(Engineering Requirement), ER List, ER status, PES-REQ, SIL(Scope Item List), Scope Item, 설계 협업 상세 계획 |
| 도메인 | Steel/Steel Outfitting(철의장), Piping(배관), Electrical(전장/전기), Fluid, Enterprise Collaboration, Production Engineering |
| 설계 자동화 요청(설계추가개발항목) | Cable Coaming, Cable Tray, JB(Junction Box), P&ID, BOM 연동, Duct Routing, EXP Joint Movement, Fire Detection, ER Flooding Time, GA 도면 연계, Support 모델링, WD 작성 자동화, Block 자동입력, Zone Code, Room Air Balance, Steam Tracing Diagram |
| 산출물 형식 | Storyboard(VC), Use Scenario, Roadmap, SOW(Statement of Work) |

> PROJECT_KNOWLEDGE_CONTROL.md 4.1.C에 정의된 CATIA/3DEXPERIENCE/AVEVA/CAA/EKL/DXF/DATAL/XDOM/RAG/Ontology 등 키워드는 **현재 파일명에서 직접 확인되지 않음 (Estimate: 문서 본문에는 포함되어 있을 수 있으나 Key Indexing 단계에서는 미확인)**.

---

## 4. 주요 요구사항 / Deliverable / 일정 (Confirmed·Derived)

| 유형 | 문서(대표) | 비고 |
|---|---|---|
| Engineering Requirement 목록 | HWO_ER_List_20260703 / 20260827 / 20260827_의장_Priority / 20260831 / 20260903_의장 | 날짜순 버전 진화 (Derived: 7월→9월 지속 업데이트) |
| ER 진행상태 | ER status by Requirement_20260825 / _20260825_Outfitting / _20260902 | |
| Business Architecture Leveling | v0.0.5(07-23) → v0.0.6(07-23) → v0.0.7(09-02) → v0.0.8_Steel Outfitting(07-28); 별도 L1-L4 트랙 v1(08-25)→v1.1(09-02)→v1.2(09-16); Piping v0.6(07-28) | 지속 개정 중인 핵심 산출물 |
| Scope Item / SOW | HWO_NEXT_CAD_PLM_Implementation_Detail_Scope_Item_260606 → _리뷰3_YJG(08-25 검토) → _outfitting(09-11); SOW_전장_Revision_20260910.zip | 사용자 본인(리뷰3_YJG) 검토 이력 포함 |
| 설계 협업 상세 계획 | 설계 협업 상세 계획(08-27) → _20260831 → _0909(09-09); 배관_/전장_철의장_ 버전 별도 | 도메인별 분화 |
| To-Be Process Definition | BAL_v1 / BAL_Ver0.5; Piping_Ver0.1; Steel Outfitting_Ver0.1 (모두 07~09월) | |
| 설계 추가개발 요청 | 설계추가개발항목_20260910 (PDF 30건, 09-11 개별 파일) | 자동화 Function Request 모음 — Deep Indexing 후보 |
| 교육 | DS 교육 계획_의장_V0.1 (09-09) | |
| 인력 | 투입인력 현황 (09-16) | |

**Milestone/일정(Estimate):** 파일 수정일 분포(2025-10 현장실사 → 2026-07~09 집중 산출물 생성)로 볼 때 **AS-IS 실사(2025-10) → BAL/To-Be 정의(2026-07~08) → ER/SOW 확정 및 설계추가개발 항목 정리(2026-09)** 순서의 진행 흐름으로 추정됨. 정확한 계약상 일정은 문서 본문 Deep Indexing 필요.

---

## 5. 문서 간 관계 (Document Relationship, Derived)

```
AS IS Process (사진/영상 실사, 2025-10)
   ↓
Business Architecture Leveling v0.0.5 → v0.0.6 → v0.0.7 → v0.0.8(Steel)
   ↓                                              ↘ Piping v0.6
Business Architecture Leveling L1-L4 v1 → v1.1 → v1.2 (Outfitting)
   ↓
To-Be Process Definition (BAL / Piping / Steel Outfitting)  ──┐
   ↓                                                          ├→ LNGC 기반 AX 전환 TO-BE PROCESS_BPMN (+EN) / Roadmap(003)
TOBE_하위프로세스_5개도메인 (+ v2_BAL매핑)  ─────────────────────┘
   ↓
설계 협업 상세 계획 (전체 → 배관 → 전장/철의장 → 날짜별 개정)
   ↓
HWO_ER_List (요구 목록) ↔ ER status by Requirement (진행상태)
   ↓
HWO_NEXT_CAD_PLM_Implementation_Detail_Scope_Item (Scope 정의 → 리뷰 → Outfitting 확정)
   ↓
설계추가개발항목_20260910 (개별 자동화 Function Request, PDF 30건) + SOW_전장_Revision
```

- `LNGC 기반 AX 전환 TO-BE PROCESS_BPMN.pptx` 및 `TOBE_하위프로세스_5개도메인.pptx` / `TOBE_하위프로세스_5개도메인_v2_BAL매핑.pptx`는 **의장 루트와 `To-Be Process` 폴더에 동일 파일명이 중복 존재** — 동일본/버전 확인 필요 (Deep Indexing 후보).
- `의장\ref\HHI ToBe Workshops Piping_last.pptx`는 타사(HHI) 벤치마킹 자료로, HWO Piping To-Be Process와 비교 대상(Level 4 Cross Document Analysis 후보).

---

## 6. Deep Indexing 대상 후보 (미분석, 우선순위 제안)

| 우선순위 | 문서 | 사유 |
|---|---|---|
| High | HWO_NEXT_CAD_PLM_Implementation_Detail_Scope_outfitting.xlsx (최신 09-11) | 구현 Scope의 최종본으로 추정 |
| High | HWO_ER_List_20260903_의장.xlsx, ER status by Requirement_20260902.xlsx | ER 최신본, 요구사항 근거 |
| High | Business Architecture Leveling_L1 to L4_v1.2_outfitting.xlsx | BAL 최신본 |
| High | 설계추가개발항목_20260910 폴더 내 PDF 30건 | 자동화 Function 상세 요구사항, 개별 검토 필요 |
| Medium | To-Be Process Definition_BAL_v1.pptx / Piping_Ver0.1.pptx / Steel Outftting_Ver0.1.pptx | 목표 프로세스 상세 |
| Medium | 설계 협업 상세 계획_0909.xlsx, 배관_/전장_ 버전 | 협업 R&R/일정 상세 |
| Medium | SOW_전장_Revision_20260910.zip (압축 해제 후 확인 필요) | 계약범위(SOW) |
| Medium | PES-REQ ID-Short description V1.0.docx | 요구사항 명세 |
| Low | last M&O Processes\* (2018~2019 구자료) | 과거 표준 프로세스, 배경 참고용 |
| Low | AS IS Process 사진/영상 | 현행 프로세스 근거 이미지, 필요 시 OCR/시각분석 |
| Low | HWO for R&D Cyber Systems June 2026.pptx (22MB) | 스코프 불명확, 확인 필요 |
| Low | 프로세스정의 샘플.zip | 샘플/템플릿 성격 추정 |

---

## 7. 분류 표기 (Section 8 정책 준수)

- **Confirmed**: 파일명, 폴더 구조, 확장자, 수정일자, 파일 개수
- **Derived**: 워크스트림 구분, 문서 버전 흐름, 프로젝트 진행 단계 추정
- **Estimate**: 정확한 일정/계약 범위, CAD/PLM 키워드 존재 여부
- **Assumption**: 없음 (결과물 생성 작업이 아니므로 임시 조건 미설정)

---

*이 문서는 PROJECT_KNOWLEDGE_CONTROL.md 4장(Indexing 정책)에 따른 최초 Key Index입니다. 원본 파일은 열람만 하였으며 수정·이동·복사하지 않았습니다. 특정 주제 질문 시 6장의 후보 문서를 중심으로 Deep Indexing을 수행합니다.*

---

## 8. [추가] 제안서 원문 — `의장\Proposal\한화오션 차세대 CAD PLM 도입 제안서_제출본.pdf` (2026-09-19 Key Index)

> 최초 Key Index(2026-09-18) 이후 `의장\Proposal` 폴더에서 신규 발견된 문서. 1장에서 "Assumption/Estimate"로 남겨두었던 CATIA/3DEXPERIENCE/PLM 관련 내용을 본 문서가 **Confirmed** 로 해소함.

### 8.1 문서 메타데이터 (Confirmed)

| 항목 | 값 |
|---|---|
| 제목 | HWO 차세대 CAD PLM 도입 제안서 (차세대 CAD/PLM 도입 제안서) |
| 제안사 | 다쏘시스템 (Dassault Systèmes) |
| 대상 고객 | 한화오션 (Hanwha OCEAN) |
| 작성/제출일 | 2026년 1월 (PDF Creation: 2026-01-07) |
| 문서 유형 | 제안서 (제출본, Confidential) — "DASSAULTSYSTÈMES Confidential Information" 전 페이지 명시 |
| 분량 | 758 페이지 (A4), 파일크기 약 124MB |
| Author(메타) | jsn51 (Word 작성자 계정명) |

### 8.2 목차 구조 (Confirmed, Table of Contents 기준)

```
기밀 보장 조항 및 저작권 조항 ........................... p.4
Executive Summary ..................................... p.6
1. 제안사 일반 사항 .................................... p.8
   1.1 일반 현황 / 1.2 회사조직 및 인원 현황 / 1.3 인증 및 기술 역량 / 1.4 관련 프로젝트 실적
2. 추진 전략 ........................................... p.19
   2.1 구축 및 운영 전략 / 2.2 라이선스 및 파트너십 전략
3. 구축 방안 ........................................... p.41
   3.1 시스템 구성 방안 및 사양 / 3.2 시스템/SW 구성도 / 3.3 산출물 정의
4. 사업에 대한 이해 .................................... p.49
   4.1 사업 목표 / 4.2 R&R / 4.3 전략적 제안
5. 주요 구현 항목 및 구현 방안 (솔루션) .................. p.62
   5.1 공통 분야(62) / 5.2 구조 분야(98) / 5.3 의장 분야(232) / 5.4 플랫폼 분야(335) /
   5.5 생산/DM 분야(562) / 5.6 PoC GAP 해소방안(655) / 5.7 정식출시버전·업데이트계획(656)
6. 주요 구현 항목 및 구현 방안 (혁신 및 확장성) ........... p.657
   6.1 공통(657) / 6.2 구조(665) / 6.3 의장(671) / 6.4 플랫폼(678) / 6.5 생산/DM(693)
7. 사업관리 계획 ........................................ p.710
   7.1 추진조직/일정계획 / 7.2 보고 및 의사결정 체계 / 7.3 교육 및 기술이전 계획
8. 제언 ................................................. p.724
   8.1 예상 문제점 및 해결방안 / 8.2 독창적 제안사항 / 8.3 추가 정보 / 8.4 제언
제안서 붙임 ............................................. p.734
```

### 8.3 Executive Summary 핵심 요지 (Confirmed)

다쏘시스템이 제시하는 4대 차별화 요소:
1. **단일 데이터 모델 기반 E2E 통합 플랫폼** — 3DEXPERIENCE(CAD/PLM/DM 단일 DB), SSOT 기반
2. **조선 산업 특화 R&D 및 공동개발** — R&D CSP 프로그램, 대구 R&D 센터(국내 유일 조선/해양 개발센터)
3. **멀티 야드/MRO/특수선 확장성** — 상선·특수선·해양·MRO 전 영역 확장, 글로벌 표준
4. **AI 기반 설계 자동화/지능화** — 실적선 재활용, Rule 기반 설계자동화, BOM-구매 연계, 3D 시뮬레이션 생산공법 최적화

### 8.4 본 프로젝트(의장 Outfitting)와의 직접 연관성 (Derived)

- **5.3 의장 분야 (p.232–334, 약 103페이지)** — 본 Knowledge Base의 `의장` 폴더(BAL/ER/설계협업계획 등)와 가장 직접적으로 매칭되는 솔루션 제안 섹션. **Deep Indexing 최우선 후보.**
- **6.3 의장 분야 — 혁신 및 확장성 (p.671–677)** — 위 5.3의 혁신/확장 버전. 함께 확인 필요.
- **5.6 PoC 과정 GAP 해소방안 (p.655–656)** — 기존 6장 "설계추가개발항목_20260910"(자동화 Function Request 30건)과 대응관계일 가능성 높음 (Cross Document Analysis 후보: 설계추가개발항목 ↔ 본 제안서 GAP 해소방안).
- **4.2 R&R (p.57–58), 7.1 추진조직/일정계획 (p.710–714)** — 기존 "투입인력 현황.xlsx", "설계 협업 상세 계획" 문서와 비교 대상.
- **3.3 산출물 정의 (p.44–48)** — 기존 SIL/Scope Item List, HWO_NEXT_CAD_PLM_Implementation_Detail_Scope 문서와 비교 대상.

### 8.5 Deep Indexing 대상 후보 (우선순위 제안, 미분석)

| 우선순위 | 섹션 | 사유 |
|---|---|---|
| High | 5.3 / 6.3 의장 분야 솔루션 (p.232–334, 671–677) | 본 프로젝트 도메인과 직접 매칭 |
| High | 5.6 PoC GAP 해소방안 (p.655–656) | 설계추가개발항목과 Cross Analysis 대상 |
| Medium | 2.1/2.2 추진·라이선스 전략 (p.19–40), 7장 사업관리계획 (p.710–723) | 일정/R&R/라이선스 조건 확인 필요 |
| Medium | 3장 구축방안 (p.41–48) | 시스템 구성/산출물 정의 |
| Low | 1장 제안사 일반사항 (p.8–18), 8장 제언 (p.724–733) | 회사소개성 내용, 필요시에만 확인 |

### 8.6 주의 (기밀)

본 문서는 페이지마다 "DASSAULTSYSTÈMES Confidential Information"이 명시된 **다쏘시스템의 대외비 제안서**임. PROJECT_KNOWLEDGE_CONTROL.md 2.2/2.3 규정에 따라 본 프로젝트 질문 응답 목적 외 재사용/외부 유출 금지.

*본 섹션은 Table of Contents + Executive Summary 수준의 Key Indexing만 수행하였으며, 5~8장 본문 상세 내용은 Full/Deep Indexing하지 않음. 이후 사용자가 특정 섹션(예: 의장 분야 솔루션 상세, GAP 해소방안 등)을 질문하면 해당 부분만 Deep Indexing하여 답변함.*

---

## 9. [추가] `의장\5.2 Business Processes BPMN Visio Diagrams\` — Key Index (2026-09-19)

> 30개 파일(vsdx 24 + 구버전 vsd 6, LibreOffice로 PDF 변환 후 텍스트 추출), 6개 Domain 폴더로 구성. 프로젝트 문서(BAL/To-Be Process/ER List)가 참조한 것으로 추정되는 **다쏘시스템 3DEXPERIENCE 표준(M&O) 프로세스 템플릿 라이브러리**로 판단됨 (Derived — 대부분 2016~2019년 작성, DAMEN 조선소 표기 다수. `06 Steel Layout v3.4.vsdx`만 최근 수정(2026)됨).

### 9.1 도메인별 구성 (Confirmed: 파일명/폴더 구조 기준)

| 폴더 | 파일 수 | 포함 프로세스 |
|---|---|---|
| 01 Program & Project Management | 6 | Design Reuse, Issue Management, Library Management, Product Configuration Management, Project Management(Scope), Requirements Management(Scope) |
| 02 Enterprise Collaboration | 8 | Design Review, Document Management, Penetration Management, Interference Management(2종), Item Management, Part Management(CATIA/ENOVIA), Manufacturing Collaboration(구 vsd) |
| 04 Naval Architecture | 2 | Concept Development, Hull Form/Initial Layout (v4, v5-2 진행중본) |
| 05 Engineering | 11 | Structure(Basic/Detail Design, v1.0/v1.3/2018), Steel Layout, Accommodation, Fluid/Piping(P&ID·PFD), HVAC, Electrical(Cable/Raceway), Breakdown Structures Management, Steel-Structure CAE/FEM |
| 06 Production Engineering | 1 | 구조/배관/전장/강재의장/비계 등 전 분야 생산엔지니어링 통합 (FDE.PRP, 구 vsd) |
| 07 Manufacturing Operations Management | 2 | Work Order/자재/스케줄링/ERP 연계/생산실행 모니터링 (v1.0/v1.1, 구 vsd) |

### 9.2 공통 패턴 (Derived)

대부분의 05 Engineering 도메인 프로세스가 동일한 5단계 구조를 따름:

```
Setup (카탈로그/사양/Business Rule 정의)
   ↓
Basic Design (Logical/schematic, P&ID·PFD·Cable Diagram)
   ↓
Detail Design (3D Physical Design, Routing, Support/Hanger)
   ↓
Production Engineering / Process Planning (제작사양, NC/Robot Programming, Work Order)
   ↓
Production Execution (생산실행/모니터링, Manufacturing Intelligence)
```

이 구조는 Structure, Steel Layout, Fluid(Piping/HVAC), Electrical, Accommodation 도메인에서 공통적으로 반복됨.

### 9.3 본 프로젝트(의장 Outfitting) 자료와의 대응관계 (Derived, Deep Indexing 후보)

| BPMN 참조 프로세스 | 대응하는 기존 프로젝트 문서 |
|---|---|
| 05 Engineering `FLD.Fluid_Process` (P&ID/PFD/3D Piping) | `BAL_Piping_v0.6`, `배관_설계 협업 상세 계획`, `Process_Requirement Mapping_Outfitting` |
| 05 Engineering `ELE-Electrical_Process` (Cable/Raceway) | `Electrical_Design_L1_L4_Process`, `전장_설계 협업 상세 계획_철의장`, `의장\전장\CABLE LIST` |
| 05 Engineering `06 Steel Layout` | `Business Architecture Leveling_v0.0.8_Steel Outfitting`, `06 Steel Layout v3.4.vsdx`(의장 루트에도 동일 파일 존재) |
| 02 Enterprise Collaboration `Penetration/Interference Management` | `설계추가개발항목_20260910` 중 배관·전장·구조 간섭/개구 관련 항목 다수 (Cable Coaming, Duct Routing, ER Flooding Time 등) |
| 01 PM `Requirements Management` | `HWO_ER_List` 시리즈, `ER status by Requirement` |
| 06/07 Production Engineering / MOM | 프로젝트 내 대응 문서 미확인 (5.5 생산/DM 분야는 제안서 원문 p.562~에 있음, §8 참조) |

### 9.4 확인된 주요 시스템/용어 (Confirmed)

CATIA, ENOVIA(Part/BOM 관리), 3DEXPERIENCE, P&ID, PFD(Process Flow Diagram), Logical/Physical Design, L2P(Logical-to-Physical) Synchronization, DesignBOM/MBOM/EBOM, GAP(General Arrangement Plan — 배치도 의미. 제안서 §5.6의 "GAP(격차)"과 동음이의 주의)

### 9.5 상태 및 주의사항

- 본 인덱싱은 **Light/Key Indexing**(도메인 구조·공통 패턴·프로젝트 문서 대응관계 수준)이며, 개별 다이어그램의 세부 스윔레인(Role)·분기(Decision)·데이터 흐름은 Deep Indexing하지 않음.
- 구버전 6개 `.vsd` 파일은 LibreOffice로 PDF 변환 후 텍스트 추출(Draw 문서 변환 — 도형 위치 정보 손실로 텍스트만 확인 가능, 원본 파일은 미수정).
- 원본 파일은 열람/텍스트 추출만 하였으며 수정·이동·복사하지 않음 (원본 위치 그대로 유지).

*사용자가 특정 도메인/다이어그램을 지정하여 프로세스 문서(정의서, 매핑 테이블 등) 작성을 요청하면 해당 파일만 Deep Indexing하여 OUTPUT 폴더에 결과물을 생성함.*
