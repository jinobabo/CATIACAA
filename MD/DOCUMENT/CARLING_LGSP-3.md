---
Source File: 1793334563211_CARLING_LGSP-3.stp (78,724 bytes, 1,364 lines)
Source Type: STEP AP203 (CONFIG_CONTROL_DESIGN)
Source Version: 2025-02-25T14:07:16 (AVEVA → HarmonyWare STEP v2.0.2)
Scan Status: DEEP_INDEXED
Scan Date: 2026-10-30
Last Deep Scan Date: 2026-10-30
Topics: STEP, AVEVA, Structure, Carling, SFD Migration
Keywords: CARLING_LGSP-3, FB 100x10, Plate, Stiffener, 5485, elec/STRU
---

# CARLING_LGSP-3.stp — Scan 결과

## Header (Confirmed)
- 원본 경로: `E:\KIGGY\호선자료\5485\elec\STRU\stp\CARLING_LGSP-3.stp`
- Originating System: AVEVA Solutions Limited / Translator: HarmonyWare STEP v2.0.2
- Schema: CONFIG_CONTROL_DESIGN (AP203), 단위 mm, 공차 0.05 mm
- 재질·색상·User Property: 없음

## Product Structure (Confirmed)
```
NONE (Root, detail)
├── CARLING_LGSP-3_001   Identity transform
├── CARLING_LGSP-3_002   Identity transform
└── CARLING_LGSP-3_003   Identity transform
```

## 모델 정보 (Confirmed: 좌표 직접 계산)
| Model | X (mm) | Y (mm) | Z (mm) | T×H×L (mm) | 부피 (mm³) |
|---|---|---|---|---|---|
| _001 | 26115–26125 | 7360–8268 | 14450–14550 | 10×100×908 | 908,000 |
| _002 | 26115–26125 | 8280–9188 | 14450–14550 | 10×100×908 | 908,000 |
| _003 | 26115–26125 | 9200–10108 | 14450–14550 | 10×100×908 | 908,000 |

- 형상: 각 10 Face / 16 Vertex의 직육면체. 면은 1차 B-Spline 평면, 모서리는 직선.
- Face 분할: X=26120(두께 중심), Z=14500(높이 중심) → AVEVA 기준선 흔적 (Derived)
- 부재 간 Y 간격 12 mm ×2 → 관통 부재 사이 Intercostal 배치 (Estimate)
- 중량: 7.13 kg/EA, 합계 21.38 kg (밀도 7.85e-6 kg/mm³ 가정 — Estimate)

## SFD 이관 관점
- 후보: Plate(t10, Mid-plane X=26120) 또는 Stiffener(FB 100×10, Trace Y방향)
- 부족 정보: 재질/Grade, Support Plate, Profile 규격명, Throw/Orientation → AVEVA 속성(OCX 등) 필요

## Output
- `OUTPUT/ANALYSIS/CARLING_LGSP-3_STEP_Model_Info.xlsx`
