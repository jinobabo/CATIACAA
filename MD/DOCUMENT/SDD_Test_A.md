---
Source File: 1793339911141_SDD_Test_A.stp (69,917 bytes)
Source Type: STEP AP242 (3DEXPERIENCE R2026x HotFix 5, AP242 v3)
Source Version: 2026-10-30T05:34:43Z
Scan Status: DEEP_INDEXED
Scan Date: 2026-10-30
Last Deep Scan Date: 2026-10-30
Topics: STEP, 3DEXPERIENCE SDD, Structure, Deck, Stiffener, SFD Migration
Keywords: SDD_Test, Deck spn-49692105-00003356, DkLStf-L.17/L.14/L.9/L.4, T, FB, HP, L, Grid L.n=600n
---

# SDD_Test_A.stp: Scan 결과

## Product Structure (Confirmed)
```
SDD_Test
└── Deck spn-49692105-00003356   (Structure Panel00003356.1, PlateBody_1 t20)
    ├── Plate_1 Structure Plate00002839 (형상은 Deck rep에 포함)
    ├── DkLStf-L.17  (Structure Stiffener00013956.1)
    ├── DkLStf-L.14  (…13957.1)
    ├── DkLStf-L.9   (…13958.1)
    └── DkLStf-L.4   (…13959.1)
```
- 색상: Plate 녹색(RGB 0.196/0.804/0.196), Stiffener yellow

## 부재 (Confirmed: 좌표 계산 / 단면 인식)
| Member | 단면 | Web Moulded 면 | 범위 |
|---|---|---|---|
| Deck | Plate t20 | Z 8500–8520 | X 15600–34200, Y ±10800 |
| L.17 | T 292.1×320×23.1/41.4, r12.7 | Y=10200 | X 15600–34200, Z 8207.9–8500 |
| L.14 | FB160×10 | Y=8400 | Z 8340–8500 |
| L.9  | HP200×12 (bulb 35.8, r8) | Y=5400 | Z 8300–8500 |
| L.4  | L200×90×10/10 (r7, r14) | Y=2400 | Z 8300–8500 |

- Endcut 없음 (양단 X 평면 절단)
- Grid (Derived): L.n = 600·n (Y)

## Output
- `OUTPUT/TECHNICAL/HWO_SFD_Import/params/SDD_Test_A_SFD_Params.csv`, `_grid.csv`, `_verify.txt`, `_dryrun_*`
