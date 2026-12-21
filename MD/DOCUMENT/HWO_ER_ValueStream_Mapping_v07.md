# HWO ER ↔ Value Stream ↔ Use Case Mapping v07 (의장) — Scan Cache

Source File: OUTPUT/MAPPING/HWO_ER_ValueStream_Mapping_v07_의장_ER_UC.xlsx (Draft v07, 2026-09-28)
Upstream: ER status by Requirement_20260902.xlsx (3.의장 시트) · VS_UC_Mapping_FINAL.xlsx
Version history: v01 (전체) → v02~03 (의장) → v04 (_ER) → v05~07 (_ER_UC)
Scan Status: DEEP (전 시트 집계)
Scan Date: 2026-10-06
Keywords: Value Stream, CAD1/CAD3/CAD5/CAD6, BVS, Use Case, ER 87, Process Stage, Direct/Assigned

## Sheets
README(변경 이력·판정 기준) / Summary(VS별 집계) / Process_Stages(VS×Stage×BAL L3, ER 목록) / UC_Summary(BVS UC별 ER 수) / Mapping(79행 = 과제×VS, Primary 77 + Secondary 2) / ER_List(고유 ER 87)

## 범위·판정 기준
- 대상: 3.의장 ER 등록 과제 77개 / 고유 ER 86 + FINAL 전용 1 (ER184808) = 87. Custom 과제 제외. Coverage 100%
- Direct (D) Derived: 과제 내용이 VS/Stage와 직접 일치 → 과제 54 / ER 52
- Assigned → CAD3 (Common/UX) (A) Assumption: UI·도면 공통·Utility·철의 등 특정 VS 없는 과제를 CAD3에 배치 → 과제 25 / ER 34
- BVS VS = VS_UC_Mapping_FINAL 기준 (C) Confirmed, UC = ER 내용 기준 1:1 (D) Derived
- 집계(v07): ER 1건 1회, 다과제 ER은 최다 연계 Stage 기준

## Summary (Primary VS, ER 기준)
| VS | 이름 (구 VS) | 과제 | ER | Direct | Assigned | H/M/L |
|---|---|---|---|---|---|---|
| CAD1 | Efficient Preliminary Design (구 VS9 Compartment Space) | 9 | 13 | 13 | 0 | 1/10/2 |
| CAD3 | From Logical diagrams to efficient systems routing (구 VS10 Pipe) | 52 | 58 | 23 | 34 | 8/9/6 |
| CAD5 | Flexible electrical modeling (구 VS11 Raceway) | 12 | 11 | 11 | 0 | 6/5/0 |
| CAD6 | Intelligent Insulation and Corrosion Protection (구 VS12 Insulation) | 4 | 5 | 5 | 0 | 5/0/0 |
| 계 | | 77 | 87 | 52 | 34 | 20/24/8 |

## Process Stage별 ER 수 (Primary)
- CAD1: 1 Space&Area 0 · 2 Space Reservation 1 · 3 Attributes&Zones 2 · 4 Space-based Arrangement 8 · 5 Deliverables 2
- CAD3: 1 Setup 2 · 2 P&ID 13 · 3 3D Routing 11 · 4 Model Check 3 · 5 Support 5 · 6 Spool 2 · 7 Drawings&BOM 21 (Assigned 18) · 과제 미연계 1
- CAD5: 2 Tray&Cable Way 4 · 4 Cable Routing 3 · 5 Verification&Change 4 (1/3/6 Stage 0)
- CAD6: 2 Pipe Insulation 3 · 3 Accom Insulation 2

## BVS (FINAL) 분포 — ER 87
CAD3 31 · CAD7 21 · XDOM1 18 · CAD5 6 · XDOM3 6 · DM1 2 · CAD6 1 · XDOM2 1 · DM0 1
- 주요 UC: XDOM1_UC1 Smart 2D Deliverables 17 · CAD7_UC2 Accommodation 14 · CAD3_UC1 Diagrams usability 13 · CAD3_UC4 Network Modeling 9 · CAD7_UC1 Steel Outfitting 7 · XDOM3_UC1 UX 6 · CAD5_UC1 Cableway-Tray 5
- Primary VS ≠ BVS VS: 56건 (N, 검토 대상) / 일치 31건

## ER 상태·우선순위 (ER_List)
- Status: 0.3 Proposed 65 · 0.4 Answered 11 · 0.1 작성·제출 8 · 0.8 Closed 2 · 미기재 1(ER184808)
- Priority: P0 78 · P1 9

## 확인 필요 (README)
- No.241 "모델링 단계 치수 생성" ↔ ER183763 제목 Painting Robot (오기 가능성, FINAL은 DM0)
- ER184808 Welding Seam: FINAL CAD3에만 존재 (No.227 Butt Welding Seam 연관 가능)
- ER180120 / ER183761 Insulation: FINAL CAD3/CAD7 vs 내용상 CAD6_UC1 가능
