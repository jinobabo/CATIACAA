---
Title: HWO Scheme/REV → SDD 편집 가능 형상 (파라메트릭) 이어받기 메모
Scan Status: Handoff · Last Updated: 2026-11-16 (v23)
---
# 목표 (사용자, 2026-11-16)
REV든 Scheme이든 SDD에서 수정 가능한 형상을 만든다 = 화면용 형상이 아니라 SDD 객체(Plate · Stiffener+Endcut · Slot/Collar · Opening · Bracket)를 카탈로그 형식 + 파라미터로 생성. REV는 형식·파라미터를 뽑고 검증하는 견본으로만 사용.

# 흐름
REV/Scheme → (인식) 형식 + 파라미터 → (규칙) 관통 단면 기준 여유값 → 다시 생성(데모) → REV와 편차 → SDD 사양 JSON → CAA (HWOSfdImport v05.1 확장: CATIStrUseSlotMngt::AddSlot / CollarMngt / EndcutMngt::AddEndcut(InitByName) / OpeningMngt)

# 상태
| 단계 | 상태 |
|---|---|
| 1 Slot 형식·파라미터 | v23 완료: K · KD · OO · ODO, 54/66 ≤ 11.3 mm |
| 1b 빌지 Slot·기타 12개 | 형식 추가 필요 |
| 2 Endcut (CUT=1140 · 11840 등) · 브래킷 Web (223 B1/B2 좁아지는 Web) | 미착수 |
| 3 Opening (REV 판 구멍 → 표준 윤곽 + 크기) | 미착수 |
| 4 SDD 카탈로그 이름 매핑 (HWO_SLOT_* → 실제 SDD Slot 카탈로그) | 사용자 자료 필요 |
| 5 CAA: SDD 사양 JSON → Slot/Endcut/Opening 생성 | 미착수 |

# 파일
- 데모: OUTPUT/DEMO/HWO_AM_Hull_Scheme_to_SFD_Demo_v23_CATIA-UI.html (「REV 대조」 Slot 형식표 · 「SDD 사양 내보내기 (JSON)」)
- 사양 예: OUTPUT/TECHNICAL/HWO_SDD_BuildSpec_DM222_v23_sample.json
- 근거: MD/DEEP_INDEX/HWO_AM_HULL_SCHEME_SAMPLE.md (v21~v23), AVEVA_REV_FORMAT.md, CAA_SFD_GSD_R2026x.md 9·10절

# 받을 것
- 3DEXPERIENCE SDD에서 쓰는 Slot · Endcut · Opening 카탈로그(이름 · Design Table 파라미터) — HWO 표준 또는 OOTB
- 관통 Longi 실제 단면 (222 바닥 T 625x200x12.5x25, Tank top T 600x200x12.5x25는 scheme·REV에서 추정)
