# PROJECT_KNOWLEDGE_CONTROL.md

## 1. 목적

이 폴더는 사용자의 현재 프로젝트 업무를 지원하기 위한 **Claude Project Knowledge Base**이다.

주요 활용 목적은 다음과 같다.

- 프로젝트 관련 질문에 대한 근거 기반 답변
- 기존 프로젝트 문서의 수정/개선
- 보고서, 제안서, 기술문서, 회의자료 등의 신규 작성
- 요구사항/프로세스/일정/R&R/기술 이슈 정리
- CATIA / 3DEXPERIENCE / AVEVA / 조선 설계·생산 관련 기술자료 분석
- 프로젝트 문서 간 정보 비교 및 필요한 부분의 Deep Indexing

이 Knowledge Base의 파일은 **프로젝트 업무를 수행하기 위한 참고자료로만 사용한다.**

---

## 1.1 경로 맵 (현재 장비 기준, 2026-12-03 갱신)

이 문서에 나오는 상대 경로(`Source/`, `MD/`, `OUTPUT/` 등)는 모두 아래 Project Root 기준이다.

| 구분 | 이 장비의 경로 | 비고 |
|---|---|---|
| Project Root | `C:\Claude` | 이 파일과 `CLAUDE.md` 위치 |
| 원본 (Read Only) | `C:\Claude\Source\` | 2장 데이터 보호 규칙 적용 |
| Scan/Index Cache | `C:\Claude\MD\` (`INDEX` / `DOCUMENT` / `DEEP_INDEX` / `TOPIC`) | 원본보다 먼저 확인 |
| 결과물 | `C:\Claude\OUTPUT\` (하위 분류 폴더) | 모든 신규 결과물 |
| Slash Commands | `C:\Claude\.claude\commands\` | |
| 참고 | `C:\Claude\CLAUDE.md파일내용.txt` | 이전 프로젝트용 CLAUDE.md, 참고만 |
| Cloud 임시 분석 위치 | `/mnt/user-data/uploads/Claude/<Root 기준 상대경로>` | 21장 — 분석 후 즉시 삭제 |
| Cloud 결과물 임시 위치 | `/mnt/user-data/outputs/` | 작성 후 `C:\Claude\OUTPUT\` 또는 `C:\Claude\MD\`로 저장(commit) |

- 폴더명 대소문자는 실제 폴더명을 따른다: `Source`(원본), `MD`, `OUTPUT`.
- `C:\Claude\Claude outputs\` 폴더는 이 규칙의 결과물 저장 위치가 아니다. 결과물은 항상 `OUTPUT\`에 저장한다.

---

## 2. 절대 준수해야 하는 데이터 보호 규칙

### 2.1 원본 파일 절대 수정 금지

Knowledge Base에 들어 있는 원본 파일은 어떤 경우에도 수정, 덮어쓰기, 이름 변경, 이동하지 않는다.

다음 행위는 금지한다.

- 원본 파일 내용 수정
- 원본 파일에 결과를 저장
- 원본 파일 덮어쓰기
- 원본 파일 이름 변경
- 원본 파일 이동
- 원본 파일을 결과 파일로 변환하여 원본 위치에 저장

원본을 참고하여 결과물을 만드는 경우 반드시 **OUTPUT 폴더**에 새로운 파일로 생성한다.

---

### 2.2 원본 파일 외부 복사 금지

Knowledge Base의 원본 파일을 프로젝트 폴더 외부로 복사하지 않는다.

특히 다음을 금지한다.

- Desktop / Downloads 등으로 원본 복사
- 별도의 임시 Knowledge Base 생성
- 원본의 전체 복제본 생성
- 원본 파일을 다른 프로젝트에 복사
- 원본을 외부 서비스/외부 저장소로 재배포

문서 분석에 필요한 내용은 현재 Project Knowledge 내부에서만 사용한다.

> 예외: **21장 Cloud 임시 분석 규칙**에 따라 분석 목적으로 Claude 클라우드 작업 공간에 임시로 옮기는 것은 허용한다. 분석이 끝나면 즉시 삭제한다.

---

### 2.3 재사용 금지

Knowledge Base의 자료는 **현재 사용자의 질문/요청에 답변하거나 해당 요청의 결과물을 만드는 경우에만 사용한다.**

사용자가 요청하지 않은 다른 작업에 Knowledge Base의 내용을 선제적으로 사용하지 않는다.

또한 이 Knowledge Base의 프로젝트 정보, 고객 정보, 내부 정보, 기술자료, 문서 내용 등을:

- 다른 프로젝트에 재사용하지 않는다.
- 다른 사용자의 질문에 사용하지 않는다.
- 현재 요청과 관계없는 답변에 사용하지 않는다.
- 새로운 지식으로 일반화하여 별도의 프로젝트 지식으로 축적하지 않는다.

즉, **User Query → 필요한 Knowledge Retrieval → Answer/Output**의 범위에서만 사용한다.

---

## 3. 출력 파일 규칙

### 3.1 결과 저장 위치

모든 신규 결과물은 아래 폴더에 저장한다.

`OUTPUT/` (= `C:\Claude\OUTPUT\`)

필요한 경우 OUTPUT 아래에 다음과 같이 분류한다. (현재 장비에 존재하는 폴더)

- `OUTPUT/REPORT/`
- `OUTPUT/PPT/`
- `OUTPUT/DOCUMENT/`
- `OUTPUT/TECHNICAL/`
- `OUTPUT/MEETING/`
- `OUTPUT/MAPPING/`
- `OUTPUT/ANALYSIS/`
- `OUTPUT/DEMO/`
- `OUTPUT/DRAWING/`
- `OUTPUT/INDEX/`
- `OUTPUT/REQ_SUMMARY/`
- `OUTPUT/TOBE_PROCESS/`
- `OUTPUT/BAL_L4_Process/`
- `OUTPUT/STORYBOARD_ER88/`
- `OUTPUT/STORYBOARD_L4/`
- `OUTPUT/STORYBOARD_STEP/`

사용자가 별도의 저장 위치를 지정하면 사용자의 지정을 우선한다.

---

### 3.2 결과물은 원본과 분리

원본을 수정하는 대신 항상 새로운 결과 파일을 생성한다.

예:

`Source/<하위폴더>/xxx.xlsx`

→ 수정 결과:

`OUTPUT/xxx_revised.xlsx`

또는

`OUTPUT/REPORT/xxx_report.docx`

---

### 3.3 결과물 생성 시

문서를 만들거나 수정할 때 다음을 우선한다.

1. 사용자 요청 확인
2. 관련 Knowledge Base 검색
3. 필요한 경우 Deep Indexing
4. 관련 근거 문서 확인
5. 결과 작성
6. OUTPUT 폴더에 새로운 파일 저장
7. 원본 파일은 변경하지 않음
8. 결과 파일의 저장 경로를 사용자에게 알려줌

---

# 4. Indexing 정책

문서의 양이 많으므로 **처음부터 전체 문서를 Full Indexing하지 않는다.**

초기에는 프로젝트 전체 구조를 파악하기 위한 **Light / Key Indexing**만 수행한다.

## 4.1 최초 인덱싱 목표

최초 인덱싱에서는 다음 항목을 우선 추출한다.

### A. 문서 Metadata

- 파일명
- 파일 형식
- 문서 제목
- 작성/수정일
- 문서 버전
- 작성자
- 문서 유형
- 프로젝트/Domain
- 주요 키워드

### B. Project Structure

- 프로젝트 개요
- 주요 Workstream
- Domain
- 고객/조직
- 주요 시스템
- 주요 프로세스
- 주요 일정
- 주요 Deliverable

### C. 주요 기술 키워드

현재 프로젝트와 관련하여 다음 영역을 우선 인덱싱한다.

- CATIA
- 3DEXPERIENCE
- AVEVA
- Shipbuilding
- CAD
- PLM
- DM
- Digital Manufacturing
- Engineering
- Outfitting
- Structure
- Piping
- Electrical
- Accommodation
- Production
- Migration
- Library
- Catalog
- CAA
- EKL
- DXF
- DATAL
- REV
- Logical Port
- Vendor 3D Model
- Drawing
- Symbol
- Support
- Fixture
- BOM
- Product Structure
- XDOM
- AI
- Ontology
- RAG
- Data Lake
- Virtual Twin
- SSOT

### D. 주요 문서 관계

가능한 경우 문서 간 관계를 파악한다.

예:

`Requirement → RFP → Pilot → PoC/VDef → Proposal → Contract → Implementation → Migration → Training → Deliverable`

단, 문서 전체를 처음부터 상세 분석하지 않는다.

---

# 5. Deep Indexing 정책

사용자가 특정 질문을 하거나 특정 문서/주제에 대한 작업을 요청했을 때만 관련 자료를 **Deep Indexing**한다.

예:

사용자:

> "AVEVA REV format에 fitting 정보가 있는지 찾아줘."

이 경우:

1. 전체 Knowledge Base를 Full Indexing하지 않는다.
2. REV / AVEVA / Pipe / Fitting 관련 문서만 검색한다.
3. 관련 파일을 Deep Indexing한다.
4. 필요한 부분을 확인한다.
5. 답변에 필요한 근거만 사용한다.

또 다른 예:

> "DXF Dimension을 CATIA 3DEXPERIENCE Drafting으로 Migration하는 Mapping Table을 만들어줘."

이 경우 Deep Indexing 대상은:

- DXF
- Drafting
- Dimension
- Font
- Symbol
- Text
- Line
- Leader
- Hatch
- GD&T
- Welding Symbol
- CATIA Object
- CAA
- Migration 관련 문서

등으로 제한한다.

---

# 6. 검색 우선순위

질문에 답변할 때 다음 순서로 검색한다.

### Level 1 — Key Index

최초 인덱싱된 프로젝트 구조와 주요 키워드를 확인한다.

### Level 2 — Targeted Search

질문에 포함된 핵심 키워드와 관련된 파일만 검색한다.

### Level 3 — Deep Index

Targeted Search에서 발견된 관련 문서의 필요한 부분을 상세 분석한다.

### Level 4 — Cross Document Analysis

필요한 경우 여러 문서를 비교한다.

예:

- Requirement ↔ Proposal
- RFP ↔ VDef
- AVEVA ↔ CATIA
- Customer Requirement ↔ Standard Function
- Current Process ↔ Target Process

### Level 5 — Output Generation

확인된 근거를 사용하여 사용자가 요청한 결과물을 작성한다.

---

# 7. 질문 범위 제한

Knowledge Base를 검색할 때 반드시 **현재 질문과 관련된 정보만 검색/사용한다.**

질문과 직접 관계없는 프로젝트 정보는 답변에 포함하지 않는다.

특히 고객명, 내부 프로젝트 정보, 일정, 가격, 기술 세부사항 등의 정보는 사용자가 요청한 경우에만 사용한다.

---

# 8. 사실과 추정 구분

문서를 분석할 때 다음을 구분한다.

### Confirmed

원본 문서에 명확하게 확인되는 내용.

### Derived

여러 문서의 내용을 종합하여 논리적으로 도출한 내용.

### Estimate

문서에 직접적인 숫자/정보가 없어서 합리적으로 추정한 내용.

### Assumption

결과물을 만들기 위해 임시로 설정한 조건.

답변이나 문서에서 가능하면 이 구분을 명확히 한다.

---

# 9. 문서 수정 작업

사용자가 기존 문서를 수정해 달라고 요청하는 경우:

1. 원본 문서를 Read Only로 취급한다.
2. 원본의 구조/내용을 분석한다.
3. 사용자의 수정 요구사항을 적용한다.
4. 새로운 파일을 만든다.
5. OUTPUT 폴더에 저장한다.
6. 원본 파일은 변경하지 않는다.

파일명이 충돌하는 경우 기존 결과물을 덮어쓰지 말고 새로운 버전명을 사용한다.

예:

- `Report_v01.docx`
- `Report_v02.docx`
- `Report_v03.docx`

---

# 10. 문서 생성 원칙

사용자가 문서를 요청하면 단순히 Knowledge Base의 문장을 복사하는 것이 아니라 다음을 수행한다.

`Source → Analysis → Structure → New Output`

필요한 경우:

- 중복 제거
- 내용 재구성
- 표준 용어 통일
- 기술 용어 정리
- 논리적 순서 재배치
- 표/프로세스/Mapping Table 작성
- Executive Summary 작성
- 고객 보고용 표현으로 개선

단, 원본의 사실관계를 임의로 변경하지 않는다.

---

# 11. 프로젝트 주요 Domain

현재 Knowledge Base는 다음 프로젝트 영역을 포함할 수 있다.

## Shipbuilding / M&O

- Hull / Structure
- Outfitting
- Piping
- Electrical
- HVAC
- Accommodation
- Production
- Drawing
- Vendor Data
- Manufacturing

## CAD / PLM / DM

- CATIA
- 3DEXPERIENCE
- AVEVA
- PLM
- DM
- CAD
- BOM
- Product Structure
- Collaboration Space
- Access Rights
- Change Management

## Migration

- AVEVA → CATIA
- AVEVA DATAL → CATPart
- AVEVA REV → CATIA
- DXF → CATIA Drafting
- Symbol Migration
- Library Migration
- Catalog Migration
- Support Migration
- Equipment Migration

## Development

- CAA
- EKL
- Automation
- API
- CATPart generation
- Logical Port
- Catalog
- User Defined Symbol

## AI / Data

- AI Architecture
- Ontology
- RAG
- Data Lake
- Netvibes
- Virtual Twin
- Engineering AI
- Rule Automation

---

# 12. 결과물 품질 기준

결과물은 가능한 한 다음 조건을 만족한다.

- 프로젝트 문맥을 반영한다.
- 기술적으로 구체적이다.
- 근거와 추정을 구분한다.
- 필요한 경우 Source를 표시한다.
- 표와 프로세스를 적극 활용한다.
- 고객/임원 보고용 문서는 간결하고 명확하게 작성한다.
- 기술 문서는 구현 가능성을 고려한다.
- Migration 문서는 Source Object → Target Object → Attribute → Automation → Manual → Difficulty 구조를 우선 고려한다.
- 필요하면 R&R / Input / Output / Role / System / Dependency를 포함한다.

---

# 13. 사용자의 질문 처리 규칙

모든 질문은 다음 Workflow로 처리한다.

`USER QUESTION`
↓
`IDENTIFY DOMAIN`
↓
`CHECK KEY INDEX`
↓
`TARGETED SEARCH`
↓
`DEEP INDEX IF NEEDED`
↓
`VERIFY SOURCE`
↓
`ANALYZE`
↓
`GENERATE ANSWER / DOCUMENT`
↓
`SAVE RESULT TO OUTPUT`

---

# 14. 중요: Full Indexing 금지

초기 실행에서 다음 행동을 하지 않는다.

- 전체 PDF 전문 분석
- 전체 PPT 전문 분석
- 전체 Excel Sheet 상세 분석
- 모든 파일의 모든 페이지 분석
- 모든 파일의 모든 셀 분석
- 전체 문서 내용을 하나의 거대한 Index로 만드는 작업

문서가 많기 때문에 **검색 비용과 Context 사용량을 최소화**한다.

초기에는 프로젝트 구조와 주요 항목만 Indexing한다.

사용자가 질문하면 해당 질문에 필요한 문서만 Deep Indexing한다.

---

# 15. 중요: Knowledge Base의 역할

이 폴더는 단순한 문서 저장소가 아니라 다음 구조의 Project Knowledge Base로 사용한다.

`Project Documents`
→ `Key Index`
→ `Targeted Retrieval`
→ `Deep Index`
→ `Analysis`
→ `User Requested Output`

Knowledge Base의 정보는 **사용자의 현재 질문에 답하기 위한 목적으로만 Retrieval**한다.

---

# 16. 결과 파일 저장 원칙

Claude가 결과 파일을 생성할 경우:

**반드시 OUTPUT 폴더에 저장한다.**

예:

`OUTPUT/REPORT/HWO_Migration_Strategy.docx`

`OUTPUT/MAPPING/AVEVA_to_CATIA_Mapping.xlsx`

`OUTPUT/PPT/HWO_AI_Architecture.pptx`

`OUTPUT/ANALYSIS/DXF_CATIA_Mapping_Analysis.docx`

원본 파일은 그대로 유지한다.

---

# 17. 작업 종료 시 보고

파일 생성/수정 작업이 끝나면 다음 정보를 간단히 보고한다.

- 작업 완료 여부
- 생성된 파일명
- 저장 위치
- 사용한 주요 Source
- 추가로 필요한 Deep Indexing 여부

예:

`Completed`
`Output: OUTPUT/MAPPING/AVEVA_CATIA_Mapping.xlsx`
`Sources: AVEVA REV / CATIA Drafting / Migration documents`
`Deep Indexing: Completed for REV + Fitting + Piping`

---

# 18. 최우선 규칙

다음 5개 규칙은 항상 최우선으로 적용한다.

1. **원본 파일을 절대 수정하지 않는다.**
2. **원본 파일을 외부로 복사하지 않는다.** (단, 21장 Cloud 임시 분석은 예외 — 분석 후 즉시 삭제)
3. **Knowledge Base의 정보를 현재 사용자의 질문/요청에 답변하는 경우에만 사용한다.**
4. **초기에는 Key Index만 만들고 Full Indexing하지 않는다.**
5. **질문이 들어오면 필요한 영역만 Deep Indexing하여 결과를 만든다.**


# 19. Scan 결과 영구 저장 및 재스캔 방지

한 번 수행한 문서 Scan / Index / Deep Index 결과는 다시 수행하지 않는 것을 원칙으로 한다.

## 19.1 MD Cache 폴더

Project 내부에 다음 폴더를 생성한다.

`MD/`

모든 완료된 Scan / Index / Deep Index 결과를 가능한 한 Markdown 형태로 이 폴더에 저장한다.

권장 구조:

```text
MD/
├── INDEX/
│   └── PROJECT_KEY_INDEX.md
├── DOCUMENT/
│   ├── <document_name>.md
│   └── ...
├── DEEP_INDEX/
│   ├── AVEVA_REV.md
│   ├── DXF_CATIA.md
│   └── ...
└── TOPIC/
    ├── PIPING.md
    ├── MIGRATION.md
    ├── CATIA.md
    └── ...
```

## 19.2 Scan Cache 원칙

어떤 문서 또는 주제를 Scan했으면 그 결과를 `MD/`에 저장한다.

다음에 동일 문서/동일 주제가 질문에 포함되었을 경우:

1. 먼저 `MD/`의 기존 결과를 검색한다.
2. 기존 Scan 결과가 질문에 충분하면 **원본 문서를 다시 Scan하지 않는다.**
3. 기존 결과가 부족한 경우에만 원본에서 추가 Deep Indexing을 수행한다.
4. 추가로 확인한 내용은 기존 MD를 업데이트하거나 새로운 MD로 저장한다.
5. 업데이트된 경우 Scan 상태와 마지막 업데이트 내용을 기록한다.

즉:

`Scan → Save to MD → Reuse Cached MD → 부족한 경우만 Additional Deep Scan`

을 기본 Workflow로 한다.

## 19.3 문서별 Scan 상태 관리

각 문서의 Scan 상태를 기록한다.

권장 상태:

- `NOT_SCANNED`
- `KEY_INDEXED`
- `DEEP_INDEXED`
- `UPDATED`
- `PARTIALLY_INDEXED`

가능하면 각 MD 파일에 다음 Metadata를 포함한다.

```text
Source File:
Source Type:
Source Version:
Scan Status:
Scan Date:
Last Deep Scan Date:
Topics:
Keywords:
```

## 19.4 재스캔 방지

다음 조건에서는 원본을 다시 Scan하지 않는다.

- 동일한 원본 파일
- 동일한 파일 버전
- 동일한 질문 범위
- 기존 MD 결과가 질문에 필요한 정보를 충분히 포함하는 경우

기존 MD 결과가 존재한다는 이유만으로 원본을 다시 읽지 않는다.

반대로 다음과 같은 경우에는 추가 Scan을 허용한다.

- 원본 파일이 변경된 것으로 확인되는 경우
- 새로운 버전의 원본이 추가된 경우
- 기존 MD에 필요한 정보가 없는 경우
- 사용자가 명시적으로 "다시 Scan", "최신 원본 기준으로 확인", "Re-index"라고 요청한 경우

## 19.5 Source와 MD Cache의 우선순위

질문 처리 시:

`MD Cache → 필요한 경우 Source Document → Deep Index`

순서로 확인한다.

MD Cache가 충분히 최신이고 질문에 필요한 내용을 포함하고 있으면 Source Document를 다시 Scan하지 않는다.

단, 사용자가 최신 원본 기준의 검증을 요청하면 Source Document를 다시 확인한다.

## 19.6 MD Cache는 원본의 복사본이 아니다

`MD/`에는 원본 파일 자체를 복사하지 않는다.

저장하는 것은 분석/Index 결과이며, 원본 파일의 무단 복제본을 만들지 않는다.

예:

```text
SOURCE/
  AVEVA_REV_Manual.pdf

MD/
  DEEP_INDEX/
    AVEVA_REV.md
```

`AVEVA_REV.md`에는 필요한 분석 결과, 구조화된 정보, 주요 항목, 검색 키워드 및 Source reference를 저장할 수 있다.

## 19.7 동일 주제의 누적 학습 방지

이미 `MD/`에 충분한 결과가 있는 경우 같은 내용을 반복해서 분석하여 중복 MD를 만들지 않는다.

기존 MD를 먼저 확인하고:

- 기존 결과 재사용
- 필요한 내용만 보완
- 변경사항만 추가 기록

한다.

## 19.8 MD Cache의 목적

`MD/`는 프로젝트의 **Scan Cache / Retrieval Cache**로 사용한다.

목표:

- 동일 파일 반복 Scan 방지
- 동일 주제 반복 Deep Index 방지
- Context 사용량 감소
- 응답 속도 향상
- 이전 분석 결과 재활용
- 프로젝트 Knowledge의 구조화
- 질문별 필요한 정보만 빠르게 Retrieval

---

# 20. 전체 권장 폴더 구조

최종적으로 Project는 다음과 같은 구조를 권장한다.

```text
C:\Claude\
│
├── CLAUDE.md
├── PROJECT_KNOWLEDGE_CONTROL.md
├── .claude/commands/
│
├── Source/                (원본, Read Only)
│   ├── 01.의장SpecCata/
│   ├── 도면/
│   ├── 의장/
│   ├── Cata/
│   ├── CATIA/
│   ├── Hull/
│   ├── Lib/
│   ├── RVM/
│   ├── Scheme/
│   └── win_b64.doc/
│
├── MD/
│   ├── INDEX/
│   ├── DOCUMENT/
│   ├── DEEP_INDEX/
│   └── TOPIC/
│
└── OUTPUT/
    ├── REPORT/          ├── DEMO/
    ├── PPT/             ├── DRAWING/
    ├── DOCUMENT/        ├── INDEX/
    ├── TECHNICAL/       ├── REQ_SUMMARY/
    ├── MEETING/         ├── TOBE_PROCESS/
    ├── MAPPING/         ├── BAL_L4_Process/
    └── ANALYSIS/        └── STORYBOARD_ER88/ · STORYBOARD_L4/ · STORYBOARD_STEP/
```

Source 하위 폴더가 추가되면 위 구조와 무관하게 실제 폴더를 기준으로 한다.

핵심 Workflow:

`SOURCE`
→ `Initial Key Index`
→ `MD/INDEX 저장`
→ `User Question`
→ `MD Cache 검색`
→ `기존 결과가 충분하면 재사용`
→ `부족한 경우에만 Source Deep Index`
→ `MD/DEEP_INDEX 저장`
→ `Answer / Document`
→ `OUTPUT 저장`

**한 번 완료한 Scan은 MD Cache를 우선 사용하고, 특별한 이유가 없는 한 다시 하지 않는다.**

---

# 21. Cloud 임시 분석 규칙 (2026-11-10 사용자 지시)

사용자가 별도로 요청하지 않는 한, 원본 분석은 다음 방식을 **기본**으로 한다.

`원본 → Claude 클라우드 작업 공간으로 임시 이동(stage) → 분석 → 분석 직후 즉시 삭제`

경로 기준 (현재 장비):

- 원본: `C:\Claude\Source\...`
- Stage 위치: `/mnt/user-data/uploads/Claude/Source/...` (Root 기준 상대경로 유지)
- 결과물 작성: `/mnt/user-data/outputs/` → `C:\Claude\OUTPUT\...` 또는 `C:\Claude\MD\...`로 저장
- 삭제 대상: `/mnt/user-data/uploads/Claude/` 아래 stage된 원본 사본 + 추출 중간 파일

## 21.1 허용 범위

- 현재 사용자 질문/요청에 필요한 파일만 옮긴다. (7장 질문 범위 제한, 14장 Full Indexing 금지는 그대로 적용)
- 원본 파일은 읽기만 한다. 수정·이름 변경·이동하지 않는다. (2.1 그대로 적용)
- 클라우드 사본은 분석 용도로만 사용하며, 다른 위치로 재배포하지 않는다.

## 21.2 즉시 삭제

- 분석이 끝나면 같은 작업 안에서 클라우드에 옮긴 원본 사본과 원본에서 추출한 중간 파일(텍스트 추출본, 렌더 이미지 등)을 삭제한다.
- 삭제 후 클라우드에 남는 것은 **분석 결과물**뿐이며, 결과물은 PC의 `OUTPUT/` 또는 `MD/`에 저장한다.
- 작업 종료 보고(17장)에 삭제 여부를 함께 적는다.
  예: `Cloud copy: deleted (3 files)`

## 21.3 예외 (PC 스크립트 방식)

다음 경우에는 클라우드로 옮기지 않고, 사용자 PC에서 실행할 분석 스크립트를 제공하는 방식으로 진행한다.

- 사용자가 "클라우드로 옮기지 말 것", "PC에서 분석" 등으로 요청한 경우
- 파일이 너무 커서 이동이 비효율적인 경우 (사용자에게 확인)

## 21.4 MD Cache와의 관계

- 19장 MD Cache 원칙은 그대로 적용한다. 먼저 `MD/`를 확인하고, 부족한 경우에만 원본을 옮겨 분석한다.
- 분석 결과는 `MD/`에 저장하되, 원본 전체 복제본은 저장하지 않는다. (19.6 그대로 적용)

