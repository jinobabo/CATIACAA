---
Source File: OUTPUT/MAPPING/HWO_Outfitting_FitGap_L4_Req_ER_Mapping_v02.xlsx (Claude 산출물)
Source Type: 분석 결과 캐시
Scan Status: DEEP_INDEXED
Scan Date: 2026-10-12
Topics: Fit/Gap L4 집계, 요구사항→L4, ER→L4
Keywords: L4, BAL v06, Req_Trace, OUT, ER_List, 1,413 항목, 257 UC
Used by: OUTPUT/PPT/HWO_Outfitting_AsIs_ToBe_RnD_Workshop_1h_v05.pptx (S11·19·26·33·40·43)
---

# Fit/Gap L4 기준 재집계 (2026-10-12)

## 원천 (Confirmed: 1h_v04 수치와 일치)
- Fit/Gap 1,413 항목 / 257 UC = NonER169 xlsx 1,019 + Piping29 xlsx 142 + MD 전장17(60)·공통25(108)·선실8(39)·철의장9(47)
- 요구사항→L4: BAL_..._v1.3_3DX_Req_1010_AsIs반영_v06.xlsx 'BAL L5' 시트 '고객 Requirement (L5 Mapping)' → L4 No. (265 OUT, 1:1)
- 주의: 같은 파일 Req_Trace 시트는 1010 재번호 이전 코드 (265건 중 95건 상이) → 사용 금지
- ER: HWO_ER_ValueStream_Mapping_v07 ER_List (87건), 'ER Sheet NO.' = OUT 번호 (복수 번호 있음)

## Assumption 배정 (BAL 미매핑 15 UC, 81 항목)
OUT-020→FL.4.2.1, 048→FL.4.2.2, 081→OC.1.2.1, 186→OC.1.2.3, 187→EL.1.1.4, 196→OC.2.1.3, 207→OC.1.2.1, 208→OC.1.2.1, 209→OC.2.1.3, 210→OC.1.2.5, 235→OC.1.2.2, 236→OC.1.2.2, 267→AC.2.1.1, 277→OC.1.2.5, 280→OC.1.2.5

## 결과 요약
- 1,413 항목 → L4 78개 (전체 L4 325개 중 24%), 요구 연결 L4 84개, ER 72건(Fit/Gap UC 연결)
- 공종(UC) → L4 수 / ER: 배관 28/22 · 전장 25/8 · 철의장 12/6 · 선실 8/10 · 공통 17/26
- Gap 상위 L4: FL.3.1.1 Pipe Routing 17 · OC.1.2.5 Platform 관리 14 · FL.2.2.3 P&ID 12 · FL.3.4.3 진동·구조강도 12
- Gap 비율 최고 L3: 해석 (FL.3.4 50%, HV.2.4 60%)
- 항목 집중 L4: OC.2.2.1(137), FL.2.2.3(107), FL.3.1.1(86), OC.1.2.5 — BAL 배정 재검토 권장
- 공통 UC 53 항목이 FL L4에 연결, 철의장 UC 11 항목이 FL.3.4.3(해석)에 연결 (BAL 매핑 그대로)
