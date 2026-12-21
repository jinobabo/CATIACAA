```text
Source File: Source/01.의장SpecCata/pipe/Spec/pipeSpecData.txt (+ 5485_pipe_spec-list.xlsx: RMS DRM, not readable)
Source Type: AVEVA design-model DATAL (ZONE/PIPE/BRANCH/components) — NOT a SPEC definition
Source Version: file mtime 2025-02-28, :USERMOD 2025-01-24
Scan Status: DEEP_INDEXED
Scan Date: 2026-11-02
Last Deep Scan Date: 2026-11-02
Topics: Piping Spec, SPCOMPONENT naming, Spec↔Catalogue link, JACA3, design DATAL parser test
Keywords: PSPE SPECIFICATION, SPRE SPCOMPONENT, PIPE-SPEC-LINE, bore code, STUBON, Vendor valve, JACA3
```

# pipeSpecData.txt — 스캔 캐시 (재스캔 방지)

## 요약 [C]
- ZONE /PIPE-SPEC-LINE → PIPE 44 (`/PIPE-SPEC-<Spec>`, Spec 43 + 빈 /CADCHVACSPEC) → BRANCH 1개씩 → 부품 764 (SPRE 763).
- 부품은 Spec별로 Y 고정, X 500 mm 간격 배치 = Spec 부품 견본. 치수·CATREF·Bore 표·Connection 정의 없음. ORI/ANGL/RADI 없음, BORE/HBOR 없음, 19개 Branch는 HPOS = TPOS.
- 타입: GASK 152, FLAN 93, VALV 84, TEE 84, ELBO 77, BEND 60, REDU 56, WELD 53, OLET 22, PCOM 18, ATTA 14, COUP 12, FBLI 10, INST 8, TRAP 5, UNIO 5, CAP 5, VTWA 4, FILT 2.

## SPCOMPONENT 이름 [C/D]
- `/<Spec>/<부품코드>-<Bore>-<접미어>`.
- [D] Bore 코드(부품코드 안 같은 문자 2개): 22=15, 44=25, 55=32, 66=40, 77=50, 88=65, 99=80, AA=100, BB=125, CC=150, DD=200, EE=250, GG=350, HH=400, JJ=500. FF는 보류. 00/MM/PP/RR/TT는 Bore 아님.
- [C] Vendor 부품 183개: 접미어를 떼면 카탈로그 SCOMPONENT 이름과 일치 (VALV 82, TEE/STUBON 71, PCOM 9, INST 8, TRAP 5, VTWA 4, FILT 2, ATTA 2).
- [C] 표준 부품 580개: 연결 규칙 없음 (카탈로그 `PFGJCSMMA-100` vs Spec `PFG3W00AAA2-100-FLAN`). WELD 계열(BUTTS/SPLIT/GVPT/FILLF)은 카탈로그에 없음.

## /JACA3 [C]
- 부품 56 (Bore 32~250). 142NM-EG107의 FLAN `PFG3W00AAA2-100-FLAN`, BEND `PPR48PPPAAG-100-BEND`는 있음, Tube `PPR48PPPAA2-100-PIPE`는 없음. 카탈로그 연결 14개(Tee 10, Valve 3, Atta 1).

## 산출물
- OUTPUT/ANALYSIS/pipeSpecData_Spec_Analysis_v01.md
- OUTPUT/MAPPING/HWO_Pipe_Spec_Component_List_v01.csv (764행: Spec, Pipe, 행번호, Type, SPRE, 부품코드, Bore, Bore 코드, 접미어, 카탈로그 연결, POS)
- OUTPUT/DEMO/HWO_AVEVA_DesignDATAL_Directory_Batch_Piping_Demo_v03_CATIA-UI.html (실제 DATAL로 파서 검증, 180° 코너·Bore 추정 수정)

## 미해결
- Spec 정의 DATAL 또는 5485_pipe_spec-list.xlsx DRM 해제본(CSV) 필요 → 표준 부품 카탈로그 연결, Flange/Tube 실제 치수.
