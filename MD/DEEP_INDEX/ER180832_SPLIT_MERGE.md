---
Source File: Claude/Source/CATIA/ER/PER-ER180832-Split and Merge of Structure Assembly Models.docx
Source Type: DS PER (Enhancement Request) Word
Scan Status: DEEP_INDEXED
Scan Date: 2026-10-09
Topics: ER180832, Split, Merge, Structure Assembly, Assembly BOM, 철의장
Keywords: Break Panel/Plate, Break Profile, Merge Panel/Plate, Merge Member, Split by Volume, Steel Outfitting Designer
Used by: OUTPUT/PPT/HWO_SteelOutfitting_UnifiedApp_RnD_Proposal_v04.pptx (slide 10)
---

# ER180832 — Split and Merge of Structure Assembly Models (Confirmed)
- 대상: Grating·Foundation 등 철의장 Structure Assembly (Plate·Member·기타 Component)
- 요구: Split·Merge 시 Assembly BOM 자동 갱신
- Fit: Structure Design — Break Panel/Plate, Break Profile
- Gap: Panel/Plate Merge 없음, Member Merge 없음, Break 시 Assembly BOM 분리 생성 없음
- Expected behaviors:
  1. Structure Model Split — Split Line에 걸린 Profile·Plate를 물리 분할, Assembly별 BOM 생성 (이미지: SCTN/PANE → STRU 1/STRU 2)
  2. Structure Model Merge — Split의 역방향, Profile·Plate를 단일 Part로, 단일 Assembly BOM
  3. Split using Volume — 평면·공간 기준 분할, BOM 자동 재생성, 전용 Split UI
- Actor: Steel Outfitting Designer / Purpose: Design Steel Structure / Frequency: High
- Benefit: HWO 프로세스 커버리지, 상선 설계 시간 제약 대응
- Template life trace: GF3 Creation V1.0, Maturity "Proposed" (문서 내) — ER List 상태는 Answered (2026-09-02)

## 발표 반영 (Assumption: ER 반영)
- UC-04 ⑦ Merge → OOTB (가정) ⇒ 22 작업 중 OOTB 7 (32%), Gap 10
- OUT-091 Split·Merge·Hierarchy 재배치 Gap 해소 (가정)
- 남는 Gap: member 기준·지점 Pick Split UX (UC-04 ⑥, UC-05 ⑤)
