# HWO AI 요구사항 — Deep Index

```text
Source File: Source/의장/SIL/AI Item.xlsx ; HWO_SCOPE_ITEM_LIST_CustomerReview.xlsm (SIL rows 1303–1418, L2=AI) ;
             HWO_NEXT_CAD_PLM_Implementation_Detail_Scope_Item_260606_리뷰3_YJG.xlsx ; 한화오션_차세대CAD_SOW(개발기술서)_V.25_KOR  ENG_최종_ER_20260529_.xlsx
Source Version: AI Item.xlsx mtime 2026-08 / SIL xlsm 2026-03-03 / SOW V.25 최종_ER 2026-05-29
Scan Status: DEEP_INDEXED (AI 범위 한정)
Scan Date: 2026-11-09
Topics: AI, Ontology, sLLM, RAG, 이미지 인식, Rule+AI 자동화, 추천, 최적화
Keywords: AI Item, AI 3D, AI Diagram, Gen AI, ER165658, ERXXXXXX, 온톨로지, sLLM, 챗봇, Check-off, Cable Tray, Duct
Output: OUTPUT/REPORT/HWO_AI_Requirement_Proposal_v01.docx (Claude Docs: https://claude.ai/artifact/TPDf37PjMQdHTMbmkf3zNF)
```

## 1. AI Item.xlsx (HWO 최신 AI 과제 목록, Confirmed) — 55건
- 구조 7: 2.5 장비 Foundation·하부보강 자동화 / 2.14 자연어 기반 모델 생성 / 4.5 해석 자동화 / 14.5 선주·선급 Comment 회신 AI / 16.1 선체 모델링 자연어 리스트 / 16.2 자연어↔파라메트릭 API 매핑 / 16.3 미니 데모용 AI 학습·Agent
- 의장 12: DUCT Auto Routing·Pressure Loss / Heat Load 자동 추출 / P&ID 자동 작성 / Spec 기반 Accom 표준 장비 배치 / 장비 Cable Type·용량 최적화 / Cable 최적화(병합) / PDF 이미지 인식→Model / 실적 Data Cable Tray / Cable List 기준 Cable Tray / 설계 문건 챗봇·RuleCheck / Check-off List 자동 검토 / CAD 메뉴 추천
- PLM 32 (R29–R60): 다국어·번역, AI Agent, Interface(AI Agent 연계), 모델(도면)관리, 변경 영향도 분석, 온톨로지 변경관리, 3D Model Submission, 교신 Library(유사선 추천), 교신 General, Chat, Lessons Learned, 온톨로지 코어, 모델링/저장소(RDF·Property Graph, SPARQL/GraphQL), 공종별 데이터모델, AI&자동화(기자재 ML 분류·중복 탐지·조달 추천), 기기장비재 Lib AI 자동생성(이미지/도면→3D), 건조사양서 I/F·Requirement 추출·설계품질검증(기본/상세), 표준 POS 템플릿·SFI 연계·AI POS 자동생성(기본/상세), 표준 기자재 마스터, Diagram List·Schedule 관리·Validation, DAP/DEP/DOP
- DM 4: AI·Rule 반목 자동 배치 / LUG 자동 배치 / AI·Rule 러그 선정·배치 / 정도관리 앱(AI 계측점)

## 2. SIL L2 "AI" 구조 (Confirmed)
L3: 공통-AX 온톨로지(데이터 모델 정의·구축; "데이터 모델 없이 생성형 AI 자동화 불가", Data Scientist·표준 전문가 집단 요구, O&G CFIHOS 유사 사례) / 공통-LLM 인터페이스(On-Prem sLLM, 엔진 교체 가능, HW 사양 제시, 자연어로 벤더 API 호출) / 구조-AI-신기술(a–g) / 의장-AI-CAD(ELEC a–f, HVAC a–b[ER165360 표기], PIPING 3D→P&ID 역생성, ACCOM 배치, GENERAL a–g: Vendor PDF→표준 Form, Auto Dimension, 대화형 학습, 메뉴 추천, 사용자 가이드, Check-off) / 플랫폼-AI(14 L4: 자동 출도, 설계계획 자동생성, 기자재 Lib Mesh, 승인요청 자동화, POS 기반 기자재 추천, 설계 오류 검출, 공정 난이도, 작업지시서, 해석 자동화 ML/이력, 자동 분류·그래프 영향도·Contextualization, AI Assistant, Rule 등록·시뮬, 이미지 기반 모델 검색/생성) / 생산-AI 6종(조립 최적화, AR 곡률, Line Heating, 협소공간, 해석 기반 배치, 배치계획 최적화)
- 복잡도 열: 대부분 OOTB High / Conf Low / Custo None / Simple 일괄값 (Derived: 실평가 아님). 예외: ELEC a–e Medium/High/Moderate, 배치계획 최적화 None/High/Difficult

## 3. SOW V.25 최종_ER — R&D Discussion (Confirmed)
- 의장 12: R&D 11 (AI 3D 8: Duct, Heat Load, Accom, Cable Type, Tray 실적, Tray Cable List, 챗봇, Check-off / AI Diagram 2: P&ID[Gen 7], Cable 병합 / ER165658 Existing 1: PDF→Model), Services 1 (메뉴 추천 "prevision of next command AI. OOTB"). ER 미등록(ERXXXXXX) 10
- 일정: Tray·Cable 27.06–27.12 / Duct·Heat Load·Accom·챗봇 27.07–27.11 / Check-off 27.01–27.12 / P&ID·PDF 26.03–27.12
- 구조: 2.14, 16.1, 16.2 = Custo. · Gen AI. 16.3 = R27xFD04 (2027)
- Scope Item 260606: "AI or Cloud" 열 표기, AI 과제 일정 대부분 TBD

## 4. 제안 요지 (v01, Derived)
- 3계층: 공통 기반(Platform 데이터 모델 SSOT + 조선 온톨로지 + On-Prem sLLM Gateway) → AI 서비스 4(RAG / 이미지·PDF 인식 / Rule+AI 자동화 / Agent·자연어) → 공종 앱
- 8 클러스터: A 데이터·온톨로지, B 생성형 IF, C 문서·규정 RAG, D 이미지→모델, E Rule+AI 설계자동화, F 추천·예측, G 해석·생산 최적화, H Workflow(AI 아님: 자동 출도, 설계계획, 승인요청, 작업지시서)
- 로드맵: P0 기반 26.Q4–27.Q1 → P1 Quick Win 27.H1 → P2 의장 자동화 27.06–27.12(SOW) → P3 확장 2028– (P0/P1/P3 Estimate)
- 확인 필요: LLM Gateway 구조·Platform Agent 공용 여부, R2026x OOTB AI 범위, 데이터 모델 전문가 투입 범위
