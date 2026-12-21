# _build — 비-ER 169건 V2 (2026-10-03)

- 대상: 요구사항 279건 중 ER88 + 기존 V4 23건을 제외한 169건
- 산출: 공종 폴더(공통/선실/철의장/전장/배관)에 `*_V2.pptx` 169개 (V2 상세형만; V1 은 임시 생성 후 미배포)
- 구성: Cover → Snake Flow → Fit/Gap Summary → Step 상세(카드) → P&O
- 카드: OOTB/Partial = CATIA 매뉴얼 그림 (없으면 본문 기준 텍스트), Gap = HWO 요구사항 PDF 해당 페이지 그림 + 요구 내용 + 개발 필요
- 스크립트: `build169.py` (spec → V1 임시 → V2), `helpers169.py`, 원본 spec: `spec169_all.json`
- V1 기반 템플릿: STORYBOARD_v2 템플릿 폴더가 현재 없어 동일 템플릿으로 생성된 OUT-007 V1 deck 을 기반 사용 (Derived)
- 판정은 매뉴얼 기준 Derived — R&D 확인 필요
