---
description: HWO Knowledge Base 규칙(PROJECT_KNOWLEDGE_CONTROL.md) 로드 후 요청 처리
argument-hint: [질문 또는 작업 요청]
---

@PROJECT_KNOWLEDGE_CONTROL.md

위 PROJECT_KNOWLEDGE_CONTROL.md 규칙을 이번 작업에 그대로 적용한다.

1. 원본(`Source/`)은 Read Only, 결과물은 `OUTPUT/`에 새 파일로 저장.
2. 먼저 `MD/` 캐시(INDEX → DEEP_INDEX → DOCUMENT → TOPIC)를 검색하고, 부족할 때만 원본을 Deep Index (21장 Cloud 임시 분석 → 즉시 삭제).
3. Confirmed / Derived / Estimate / Assumption 구분.
4. 종료 시 17장 형식으로 보고 (Output / Sources / Deep Indexing / Cloud copy 삭제 여부).

요청: $ARGUMENTS

요청이 비어 있으면 MD 캐시 현황을 한 줄로 요약하고 무엇을 할지 물어본다.
