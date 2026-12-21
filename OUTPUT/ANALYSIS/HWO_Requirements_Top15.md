# HWO Pilot 2025 — 중요 요구사항(Requirement) TOP 15

- 작성일: 2026-09-18
- Source: `의장\HWO_ER_List_20260827_의장_Priority.xlsx` (Sheet: Outfitting, 108개 P0 항목 중 선별)
- 교차 확인: `의장\HWO_ER_List_20260903_의장.xlsx` (최신본, 동일 108개 Activity 목록 확인 — Priority 컬럼만 최신본에는 없음)

## 선정 기준 (Derived — 원본에 자체 순위 없음에 유의)

원본 파일명은 "Priority"이나, 실제 Priority 컬럼 값은 108개 항목 전부 **P0**로 동일하여 그 자체로는 세부 랭킹을 제공하지 않음 (Confirmed). 이에 아래 기준으로 15개를 선별함(Derived):

1. 연계된 ER 번호 개수(범위·복잡도가 큰 항목 우선)
2. AI 기반/전략적 신기능 여부
3. 배관·철의장·전장·선실·공통 공종 간 균형 배분
4. 본 프로젝트(CAD/PLM Migration) 고유 리스크와 직결되는 항목

## TOP 15

| # | NO. | 단계 | 공종 | Level2 | 요구사항(과제명) | 연계 ER 번호 | 선정 사유 |
|---|---|---|---|---|---|---|---|
| 1 | 7 | 상세 | 배관 | AI | DUCT Auto Routing 및 Pressure Loss Check | ER165360 등(AI건 미작성 포함) | AI 기반 자동 라우팅 — 신기술 |
| 2 | 26 | 상세 | 배관 | 다이어그램 | P&ID to 3D Model 추적 기능 | ER165477 (Bidirectional Traceability) | P&ID-3D 양방향 추적, 설계 정합성 핵심 |
| 3 | 38 | 상세 | 배관 | 다이어그램 | 멀티 유저 작업 지원 기능 | ER184159 (Real-Time Multi-User Collaborative Editing) | 협업 생산성에 직접 영향 |
| 4 | 49 | 상세 | 배관 | 모델링 | 배관 및 HVAC 모델 Splitting 자동화 | ER180119 / ER180992 / ER165293 (3건) | 연계 ER 최다 그룹 중 하나, 범위 큼 |
| 5 | 67 | 상세 | 배관 | 모델링 | LNGC Cargo Support 모델링 자동화 | ER184084(HGR) / ER183761(INS) | LNGC 선종 특화 핵심 기능 |
| 6 | 91 | 상세 | 철의(Steel Outfitting) | 모델링 | Structure 모델의 Split 및 Merge | ER180832 | 대형 모델 분할/병합, 구조 설계 생산성 기반 |
| 7 | 93 | 상세 | 철의(Steel Outfitting) | 모델링 | Platform 모델링 자동화 | ER183529 | 철의장 자동화 대표 항목 |
| 8 | 108 | 상세 | 배관 | AI | P&ID 자동 작성 | (AI건 미작성 016) | 다이어그램 자동생성, AI 활용 대표 사례 |
| 9 | 119 | 상세 | 선실(Accomm.) | 모델링 | Wall Panel 모델링 및 Cutting | ER180379 / ER165358 (2건) | 선실 공종 대표, 기존 버그(Wall extension) 포함 |
| 10 | 169 | 상세 | 전장(Electrical) | 모델링 | Cable Way 모델링 | ER184057 / ER184058 / ER164765 (3건) | 연계 ER 최다, 담당자 2명 배정된 핵심 과제 |
| 11 | 231 | 생산 | 전장(Electrical) | AI | Cable List 기준 Cable Tray 모델링 자동화 | Custom 개발 | AI/Auto Routing 관련 R&D 협의 필요 — 전략적 리스크 항목 |
| 12 | 238 | 공통 | 공통(Common) | AI | 설계 문건 기반 챗봇, RuleCheck, 자동화 | Custom 개발 | AI 챗봇/규칙검토, Check Mate 구현 가능성 검증 중 |
| 13 | 246 | 공통 | 공통(Common) | 도면(DWG) | Dimension Toolbar | ER181440 / ER180271 / ER181395 / ER181396 / ER181397 (5건) | 전체 파일 중 연계 ER 최다(5건), 도면 표준화 기반 |
| 14 | 276 | 공통 | 공통(Common) | 유틸리티 | Clash Check | ER181633 | 전 공종 간섭 검토, 품질 리스크 직결 |
| 15 | 277 | 공통 | 공통(Common) | 유틸리티 | CAD 표준 및 실적선 Migration 시스템 구축 | Custom 개발 (Translator와 함께 구축) | 본 프로젝트(레거시→3DEXPERIENCE Migration) 성패 직결 항목 |

## 분류 (PROJECT_KNOWLEDGE_CONTROL.md §8 준수)

- **Confirmed**: 108개 항목의 존재, ER 번호, 담당자, 비고(코멘트), Priority=P0 표기
- **Derived**: 위 15개 항목의 "중요도" 선별 기준 및 순위
- **Estimate/Assumption**: 없음

## 비고

- 108개 P0 항목 전체 목록 및 공종별 분류가 필요하면 별도 Deep Indexing으로 전체 표 제공 가능
- `ER status by Requirement_20260902.xlsx`에는 Common/Structure/Outfitting/Platform/DM 전 영역의 Status(Created→Delivered) 추적 시트가 있어, 요구사항별 진행 상태(제출/답변/검토/납품)를 교차 확인 가능 — 필요 시 추가 Deep Indexing 대상

---
*원본 파일은 읽기 전용으로만 열람하였으며 수정·이동·복사하지 않았습니다.*
