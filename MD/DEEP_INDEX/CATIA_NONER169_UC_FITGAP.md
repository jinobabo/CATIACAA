# 비-ER 169건 StoryBoard V2 — Fit/Gap Deep Index

- 생성일: 2026-10-03
- 원천: `Claude\의장\ER status by Requirement_20260902.xlsx` (3.의장) + HWO 요구사항 PDF (`Claude\의장\SIL\Req from HWO\의장`, 최고 _R 리비전) + CATIA R2026x 매뉴얼 (`D:\Program\Korean`, CATIA 범위)
- 판정 구분: OOTB/Partial/Gap = Derived (매뉴얼 기준), PDF 없는 5건(40,42,43,44,105) = Assumption
- 산출: `OUTPUT\STORYBOARD_ER88\<공종>\*_V2.pptx` (169), `OUTPUT\MAPPING\HWO_NonER169_StoryBoard_V2_FitGap.xlsx`
- 재사용: `_build\build169.py`, `_build\helpers169.py`, `_build\spec169_all.json` (Step/항목/Gap 텍스트 원본)

**합계**: UC 169 / 항목 1019 — OOTB 357 · Partial 528 · Gap 134

## 배관

| NO | 과제명 | OOTB | Partial | Gap | Gap 항목 (p.) | Req PDF |
|---|---|---|---|---|---|---|
| 1 | 실내 온도 분포 해석 | 2 | 1 | 3 | 발열체 모델·온도 지정(p.1); 실내 열유동 CFD 해석(p.1); 온도 Contour·시간변화 표시(p.1) | 실내 온도 분포 해석.pdf |
| 2 | 실내 공기 유동 분석 | 2 | 1 | 2 | 실내 기류 CFD 해석(p.1); 기류 흐름·시간변화 시각화(p.1) | 실내 공기 유동 분석.pdf |
| 3 | 실내 Noise 분포도 해석 | 1 | 2 | 3 | 장비 가동 dB 지정(p.1); 실내 Noise 음향 해석(p.1); Noise 분포도 표시(p.1) | 실내 Noise 분포도 해석.pdf |
| 4 | 배관 진동에 따른 해석 Tool | 2 | 1 | 3 | 배관 FE 해석모델 변환(p.1); 엔진·장비 가진조건 정의(p.1); 배관 진동 해석(p.1) | 배관 진동에 따른 해석 Tool.pdf |
| 10 | Tank List 자동화 | 2 | 3 | 0 | - | Tank List 자동화.pdf |
| 11 | Tag No. 중복 방지 기능 | 1 | 5 | 0 | - | Tag No. 중복 방지 기능.pdf |
| 12 | Tag No. 자동부여 및 활용 시스템 구축 | 2 | 3 | 1 | TAG-Vendor 도면 Link(p.1) | Tag No. 자동부여 및 활용 시스템 구축.pdf |
| 14 | Symbol Tagging 자동화 | 4 | 1 | 1 | 표시 Text 독립 편집(p.1) | Symbol Tagging 자동화.pdf |
| 15 | Symbol 속성 Scoping 기능 | 1 | 3 | 1 | Excel Filter 방식 입력(p.1) | Symbol 속성 Scoping 기능.pdf |
| 16 | Reference와 Duplicate 가시화 | 3 | 3 | 0 | - | Reference와 Duplicate 가시화.pdf |
| 17 | Piping System Code 별 색상 정의 | 4 | 2 | 0 | - | Piping System Code 별 색상 정의.pdf |
| 20 | P&ID 활용 BOM 생성 기능 | 3 | 2 | 1 | PR 생성·ERP 연동(p.1) | P&ID 활용 BOM 생성 기능.pdf |
| 21 | P&ID 자재 Status 가시화 | 1 | 1 | 2 | ERP 구매정보 연동 조회(p.1); 발주·입고 Status Color(p.1) | P&ID 자재 Status 가시화.pdf |
| 23 | P&ID Partial Issue 기능 | 1 | 4 | 0 | - | P&ID Partial Issue 기능.pdf |
| 24 | P&ID Notification 활용 | 1 | 4 | 0 | - | P&ID Notification 활용.pdf |
| 25 | P&ID Data 추출 및 Update | 3 | 2 | 0 | - | P&ID Data 추출 및 Update.pdf |
| 28 | Line Cross 형상변환 기능 | 2 | 2 | 0 | - | Line Cross 형상변환 기능_R1.pdf |
| 30 | Excel과 다이어그램 상호간의 데이터 인터페이스 | 3 | 1 | 0 | - | Excel과 다이어그램 상호간의 데이터 인터페이스.pdf |
| 31 | DnID 작성 기능 | 3 | 4 | 0 | - | DnID 작성 기능.pdf |
| 32 | 속성정보에 따른 Symbol 형상 자동변경 | 2 | 3 | 0 | - | 속성정보에 따른 Symbol 형상 자동변경.pdf |
| 33 | Valve paint code 자동입력 | 2 | 4 | 0 | - | Valve paint code 자동입력.pdf |
| 36 | Valve 및 Line property 입력 최소화 | 3 | 4 | 0 | - | Valve 및 Line property 입력 최소화.pdf |
| 37 | Page No. 자동 입력 및 Cover 목차 List 자동 Update | 1 | 3 | 1 | LIST OF DRAWING 자동 작성(p.1) | Page No. 자동 입력 및 Cover 목차 List에 자동 Page No. Update.pdf |
| 39 | Multi 호선 P&ID Open 기능 | 3 | 1 | 0 | - | 실적호선과 해당호선의 동일 시스템을 한 창에 볼 수 있게 하는 기능.pdf |
| 40 | PLM 데이터 연계 및 계산 | 1 | 3 | 3 | Steam/Heat balance 계산(p.-); Cooling·Boiler 압력 계산(p.-); 발산열량·Recovery time(p.-) | 없음(Assumption) |
| 41 | P&ID 데이터 활용 및 검증 | 0 | 6 | 2 | 유속 기반 Pipe Size 선정(p.7); Main S.W Pipe Size 계산(p.5) | P&ID Data 활용 및 검증_R1.pdf |
| 42 | FLUSHING PLAN 작성 기능 | 4 | 1 | 0 | - | 없음(Assumption) |
| 43 | 장비 데이터 P&ID 자동 연계 | 3 | 2 | 0 | - | 없음(Assumption) |
| 44 | P&ID(+모델링) 정보기반 시뮬레이션 수행 | 0 | 4 | 3 | Orifice Size Calculation(p.-); Pump Suction 계산·검증(p.-); Safety valve Steam flow(p.-) | 없음(Assumption) |
| 46 | LNGC Cargo Support 제작도 자동화(2D, 3D) | 1 | 7 | 0 | - | LNGC Cargo Support 제작도 자동화(2D, 3D).pdf |
| 48 | 배관 중일정 물량 배치 추출 자동화 | 1 | 4 | 2 | 배치 일정 Rule 설정(p.4); BOM/ERP DB 등록(p.1) | 배관 중일정 물량 배치 추출 자동화.pdf |
| 50 | 배관 모델 연결 자동화 및 검증 | 0 | 5 | 1 | 연결 Status 판정 Grid(p.12) | 배관 모델 연결 자동화 및 검증.pdf |
| 51 | 배관 Valve BOM 정보 생성을 위한 1D,2D,3D 연동 | 2 | 4 | 2 | BOM vs 3D 정합성 비교(p.4); Valve 생산정보 등록(p.2) | 배관 Valve BOM 정보 생성을 위한 1D,2D,3D 연동_R2.pdf |
| 52 | 배관 Stub-in Branch 모델링 | 1 | 2 | 1 | Sub Branch 각도 조절(p.2) | 배관 Stub-in Branch 모델링.pdf |
| 53 | 배관 SPOOLING | 2 | 4 | 0 | - | 배관 SPOOLING.pdf |
| 54 | 배관 SPOOL Attached 모델링 | 0 | 7 | 1 | Center Flange Plate 생성(p.3) | 배관 SPOOL Attached 모델링.pdf |
| 55 | 배관 Report 생성 자동화 | 1 | 5 | 1 | Bend Type 반영 길이(p.4) | 배관 Report 생성 자동화.pdf |
| 57 | 배관 Component Library 구축 | 2 | 4 | 0 | - | 배관 Component Library 구축.pdf |
| 58 | 배관 Bolt 모델링 및 물량 산출 자동화 | 0 | 4 | 3 | 특이 Bolt 모델링(p.7); Ghost Model 물량(p.1); Joint Bolt 중복 방지(p.1) | 배관 Bolt 모델링 및 물량 산출 자동화.pdf |
| 59 | 가변형 Fitting 모델링 | 2 | 3 | 0 | - | 가변형 Fitting 모델링.pdf |
| 60 | Tubing 자동 모델링 | 4 | 1 | 1 | Flat Bar 따라 Auto Routing(p.1) | Tubing 자동 모델링.pdf |
| 61 | Tag No. Base Auto Routing | 5 | 1 | 1 | 최단거리 Auto Routing(p.1) | Tag No. Base Auto Routing.pdf |
| 62 | Piping Model 검증 시스템 구축 | 2 | 4 | 1 | BOM 전송 차단 연계(p.3) | Piping Model 검증 시스템 구축_R1.pdf |
| 65 | Pipe Slope 기능 | 3 | 1 | 2 | 수평구간 자동 인식(p.1); Slope Angle 적용 UI(p.1) | Pipe Slope 기능.pdf |
| 71 | Rule 기반 DUCT 길이 - Flange,Angle Support 사이즈 연동 | 3 | 4 | 0 | - | Rule 기반 DUCT 길이 - Flange,Angle Support 사이즈 연동.pdf |
| 72 | Louver Vent 접근용 Hand Grip·Step 모델링 | 1 | 4 | 1 | 추가 Step 자동 이격 생성(p.1) | Louver Vent 접근용 Hand Grip·Step 모델링.pdf |
| 73 | GAS PIPE Fitting Library 구축 및 모델링 | 2 | 4 | 0 | - | GAS PIPE Fitting Library 구축 및 모델링.pdf |
| 74 | HVAC 모델 Report | 2 | 3 | 1 | Append·GASK 포함 옵션(p.1) | DUCT 모델 Report.pdf |
| 75 | HVAC 모델링 | 2 | 6 | 0 | - | DUCT 모델링.pdf |
| 77 | 공조 Component Library 구축 | 4 | 2 | 0 | - | 공조 Component Library 구축.pdf |
| 79 | Bend 및 Elbow 자동 적용 | 3 | 2 | 0 | - | Bend 및 Elbow 자동 적용.pdf |
| 80 | DXF 2D DATA 기반으로 AUTO PIPING MODELING 기능 | 1 | 2 | 2 | 2D View 3D 공간 정렬(p.1); Plan/Section 연계 Z값(p.1) | DXF 2D DATE 기반으로 AUTO PIPING MODELING 기능 .pdf |
| 81 | Penetration for Submarine | 0 | 4 | 2 | 1차/Final 가공모델 구조(p.3); Drill Mark 자동 생성(p.4) | Penetration for Submarine.pdf |
| 82 | 특수선 Model 검증 시스템 구축 | 2 | 6 | 0 | - | 특수선 Model 검증 시스템 구축.pdf |
| 83 | 특수선 Marking Tape Modeling 기능 | 1 | 3 | 2 | Rule 기반 자동 배치(p.1); 최소 길이 Confirm(p.1) | 특수선 Marking Tape Modeling 기능.pdf |
| 86 | LNGC Cargo Pipe Insulation 물량 산출 | 1 | 2 | 4 | Support Table Import(p.7); Line No Service 설정(p.9); 조건별 Insulation 물량 산출(p.6); 산출 결과·Log DB 저장(p.13) | LNGC Cargo Pipe Insulation 물량 산출.pdf |
| 87 | HVAC UI 구성 | 3 | 2 | 0 | - | HVAC UI 구성.pdf |
| 212 | 조정관 모델링 | 1 | 4 | 0 | - | 조정관 모델링.pdf |
| 213 | Multi Piece 모델링 | 1 | 2 | 2 | Line 간 Spool 통합(p.1); 모체/부품 구분(p.1) | Multi Piece 모델링.pdf |
| 215 | 배관 설치도 View 생성 및 라벨, 심볼 자동화 | 2 | 4 | 1 | Label/Symbol 설정 UI(p.2) | 배관 설치도 View 생성 및 라벨, 심볼 자동화.pdf |
| 216 | Support 제작도 자동화(2D, 3D) | 1 | 6 | 1 | ! 버튼 Annotation·이미지(p.12) | Support 제작도 자동화(2D, 3D).pdf |
| 218 | HVAC SPOOL 제작도 자동화 | 2 | 4 | 1 | Spool List·도면 존재 확인(p.4) | DUCT SPOOL 제작도 자동화.pdf |
| 220 | 배관 SPOOL 정보 생성을 위한 Shipyard 특화 데이터베이스 연계 | 1 | 3 | 3 | ERP 호선·선급 Table 연계(p.6); 선급 Cert 자재번호 Conversion(p.5); 송선 코드 등록(p.3) | 배관 SPOOL 정보 생성을 위한 Shipyard 특화 데이터베이스 연계.pdf |
| 221 | 배관 SPOOL 생산 정보 생성 자동화 | 2 | 3 | 2 | Spool NC 데이터(p.8); Spool 용접 데이터(p.9) | 배관 SPOOL 생산 정보 생성 자동화.pdf |
| 222 | 배관 SPOOL 간 연결정보 획득체계 제공(API) | 2 | 2 | 1 | Spool 연결정보 API(p.1) | 배관 SPOOL 간 연결정보 획득체계 제공(API).pdf |
| 226 | HVAC SPOOL 정보 생성 | 3 | 3 | 1 | Stage·STRU/Part 연결(p.2) | DUCT SPOOL 정보 생성.pdf |
| 228 | 관통 PC’S 및 Scupper 삽입시 높이 자동 조절 | 2 | 4 | 0 | - | 관통 PC’S 및 Scupper 삽입시 높이 자동 조절.pdf |

## 전장

| NO | 과제명 | OOTB | Partial | Gap | Gap 항목 (p.) | Req PDF |
|---|---|---|---|---|---|---|
| 131 | 장비 및 Cable 정보 On, Off 기능 및 PDF 출력 기능 | 2 | 3 | 0 | - | 장비 및 Cable 정보 On, Off 기능 및 PDF 출력 기능_R1.pdf |
| 132 | 장비 Owner와 도면 Owner가 다를 시 점선 표기 | 3 | 2 | 0 | - | 장비 Owner와 도면 Owner가 다를 시 점선 표기.pdf |
| 135 | 에러체크 기능 | 2 | 4 | 0 | - | 에러체크 기능.pdf |
| 136 | 모바일 연동 | 2 | 1 | 1 | 모바일 결선도 연계 조회(p.1) | 모바일 연동.pdf |
| 138 | Template를 이용한 도면 작도 기능 | 2 | 4 | 0 | - | Template를 이용한 도면 작도 기능_R1.pdf |
| 145 | Fire 장비 3D 배치 시 다이어그램 자동화 | 2 | 2 | 1 | 3D→Diagram Symbol 생성(p.1) | Fire 장비 3D 배치 시 다이어그램 자동화.pdf |
| 146 | Excel로 작성된 File Upload시 다이어그램 자동화 | 1 | 4 | 0 | - | Excel로 작성된 File Upload시 다이어그램 자동화.pdf |
| 148 | Cable 이력관리 기능 | 4 | 1 | 0 | - | Cable 이력관리 기능_R1.pdf |
| 149 | Cable 연결된 장비 정보 확인 기능 | 4 | 1 | 0 | - | Cable 연결된 장비 정보 확인 기능.pdf |
| 153 | Wiring Diagram 기반 EMCY STOP 및 PT LIST List 생성 자동화 | 2 | 3 | 0 | - | Wiring Diagram 기반 EMCY STOP 및 PT LIST List 생성 자동화_R1.pdf |
| 154 | Equipment list 자동 삭제 및 update 기능 | 1 | 3 | 1 | 삭제 필요 자동 Alarm(p.1) | Equipment list 자동 삭제 및 update 기능.pdf |
| 155 | Cable List 추출 기능 | 0 | 5 | 1 | 전압강하 계산·Type 선정(p.1) | Cable List 추출 기능_R1.pdf |
| 156 | 특수 케이블 제한길이 계통도 내 자동 입력 기능 | 1 | 4 | 0 | - | 특수 케이블 제한길이 계통도 내 자동 입력 기능.pdf |
| 158 | Wiring Diagram 기반 NAME PLATE 생성 자동화 | 2 | 3 | 0 | - | Wiring Diagram 기반 NAME PLATE 생성 자동화.pdf |
| 159 | AS BUILT 도면 자동화 | 1 | 4 | 0 | - | AS BUILT 도면 자동화.pdf |
| 160 | Wiring Diagram 기반 MOTOR LIST 생성 자동화 | 2 | 3 | 0 | - | Wiring Diagram 기반 MOTOR LIST 생성 자동화.pdf |
| 161 | 100mk drawing 생성 자동화 | 3 | 1 | 1 | V/D 모델 자동 취합(p.1) | 100mk drawing 생성 자동화.pdf |
| 162 | GA(General Arragement) 도면 자동화 | 3 | 2 | 0 | - | GA(General Arragement) 도면 자동화_R2.pdf |
| 163 | Wiring Diagram 기반 Caution plate 생성 자동화 | 2 | 3 | 0 | - | Wiring Diagram 기반 Caution plate 생성 자동화.pdf |
| 164 | Water Tight 관통 전장품 도면 생성 | 1 | 4 | 1 | Row 선택 Label Zoom-In(p.3) | Water Tight 관통 전장품 도면 생성.pdf |
| 166 | 전장 장비 및 Seat 모델링 | 1 | 6 | 1 | 장비 Hole 기준 Seat Size 조정(p.4) | 전장 장비 및 Seat 모델링_R1.pdf |
| 167 | 세부기자재 자동 모델링 추출 기능 | 2 | 3 | 1 | Earth Boss/Wire 1점 배치(p.1) | 세부기자재 자동 모델링 추출 기능.pdf |
| 168 | Wall&Ceiling Panel 장비(Flush및Surface) Hole Cutting 기능 | 2 | 3 | 0 | - | Wall및Ceiling Panel 장비(Flush및Surface) Hole Cutting 기능.pdf |
| 171 | Cable Auto Routing 기능 | 3 | 5 | 2 | Overfill 구간 Tray Size Up(p.3); Cat.A 관통 Cable Type 변경(p.8) | Cable Auto Routing 기능.pdf |
| 172 | Cable Group별 이격 기능 | 1 | 5 | 1 | 예외 조건 이격 완화(p.1) | Cable Group별 이격 기능_R1.pdf |
| 173 | 함외(outside) 비차폐 Cable 관통 시 설계 자동화 | 2 | 2 | 2 | 차폐 Type 자동 변경·확인창(p.1); 함외 노출 0.91m Penetration(p.2) | 함외(outside) 비차폐 Cable 관통 시 설계 자동화.pdf |
| 174 | 자동 Cable way 및 지전로 구성 기능 | 2 | 3 | 0 | - | 자동 Cable way 및 지전로 구성 기능.pdf |
| 176 | Cable Frame 격자 케이블 모델링 및 수정 기능 | 3 | 3 | 0 | - | Cable Frame 격자 케이블 모델링 및 수정 기능.pdf |
| 177 | 쇼크마운트 장비 및 선체 충격 범위 가시화 및 간섭 식별 기능 | 2 | 3 | 1 | 3방위 충격 Envelope 생성(p.1) | 쇼크마운트 장비 및 선체 충격 범위 가시화 및 간섭 식별 기능.pdf |
| 178 | 특정 구역(Ex. Outside)의 Penetration의 Type 오사용 Check 기능 | 1 | 4 | 0 | - | 특정 구역(Ex. Outside)의 Penetration의 Type 오사용 Check 기능.pdf |
| 180 | 불필요한 모델링 Check하는 기능 | 1 | 4 | 0 | - | 불필요한 모델링 Check하는 기능.pdf |
| 181 | CABLE List 기준 FROM TO 장비의 SEAT 및 전로 연결 반영 유무 산출 기능 | 2 | 3 | 0 | - | CABLE List 기준 FROM TO 장비의 SEAT 및 전로 연결 반영 유무 산출 기능.pdf |
| 182 | GSI 자재 등록 시 호선번호 생성되어 물량 발주 조치하는 기능(Only 특수선) | 2 | 1 | 2 | 자재번호 호선번호 치환(p.1); ERP 발주 연계(p.1) | GSI 자재 등록 시 호선번호 생성되어 물량 발주 조치하는 기능(Only 특수선).pdf |
| 183 | Cable 물량 자동 산출 및 Drum 및 BOM List 생성 기능 | 1 | 3 | 2 | MOQ 기준 조장 산출(p.1); Drum No. 자동 배정(p.1) | Cable 물량 자동 산출 및 Drum 및 BOM List 생성 기능.pdf |
| 186 | 경하중량계산 기능 | 2 | 3 | 0 | - | 경하중량계산 기능.pdf |
| 187 | Tag 관리시스템 구축 | 1 | 4 | 1 | 공용 Tag 관리 시스템(p.1) | Tag 관리시스템 구축.pdf |
| 188 | Symbol 변환 기능 | 3 | 2 | 0 | - | Symbol 변환 기능.pdf |
| 189 | 1D - 2D - 3D 연계 구현 | 4 | 2 | 1 | 3D 기준 Diagram Update(p.1) | 1D - 2D - 3D 연계 구현_R1.pdf |
| 232 | 3D 제작도면 Auto. Dimension | 2 | 3 | 0 | - | 3D 제작도면 Auto. Dimension.pdf |
| 233 | Multi-Cable Transit Coaming 물량 추출 및 도면 생성 기능 | 2 | 3 | 1 | MCT Module 배열 자동 산정(p.1) | Multi-Cable Transit Coaming 물량 추출 및 도면 생성 기능_R1.pdf |

## 공통

| NO | 과제명 | OOTB | Partial | Gap | Gap 항목 (p.) | Req PDF |
|---|---|---|---|---|---|---|
| 196 | 3D Model 자재 Status 가시화 | 2 | 2 | 1 | ERP 자재 Status 연계(p.1) | 3D Model 자재 Status 가시화.pdf |
| 197 | 실적 Model 재활용 | 3 | 2 | 0 | - | 실적 Model 재활용.pdf |
| 198 | 모델 색상 변경 | 2 | 4 | 0 | - | 모델 색상 변경.pdf |
| 200 | 공종별 UI 기능 | 3 | 1 | 0 | - | 공종별 UI 기능.pdf |
| 201 | System, Block 모델 탐색기 | 2 | 3 | 0 | - | System, Block 모델 탐색기.pdf |
| 204 | Painting 가시화 및 자동화 | 2 | 3 | 0 | - | Painting 가시화 및 자동화_R1.pdf |
| 205 | Multi Model Move | 3 | 3 | 0 | - | Multi Model Move.pdf |
| 208 | Hole및Carling 모델링 | 3 | 3 | 1 | 보강 Carling 자동 추천(p.4) | Hole및Carling 모델링_R1.pdf |
| 209 | CAD Model 형상 파일 추출 | 2 | 2 | 2 | AM 호환 Text Export(p.2); AM 파일 Import(p.3) | CAD Model 형상 파일 추출.pdf |
| 210 | .NET 기반 라이브러리 제공 | 3 | 2 | 0 | - | .NET 기반 라이브러리 제공.pdf |
| 211 | 도면 Layer Color 및 Line Type Rule 적용 | 4 | 2 | 0 | - | 도면 Layer Color 및 Line Type Rule 적용.pdf |
| 234 | 의장품 생산 정보 입력 | 2 | 4 | 0 | - | 의장품 생산 정보 입력.pdf |
| 235 | 생산기술, 선체도면의 CODE 디지털화 | 0 | 3 | 1 | DAP/WSD Code 디지털화(p.1) | 생산기술, 선체도면의 CODE 디지털화.pdf |
| 237 | 3D Dimension 및 Annotation | 4 | 2 | 0 | - | 3D Dimension 및 Annotation.pdf |
| 240 | CAD 메뉴 사용이력 기반 추천 시스템 구축 | 0 | 2 | 2 | 명령 사용 이력 수집(p.1); 추천 Logic 확장 구성(p.1) | CAD 메뉴 사용이력 기반 추천 시스템 구축_R1.pdf |
| 242 | 도면의 데이터(표,텍스트)와 Excel, Word간 Clipboard Inteface | 2 | 3 | 1 | Excel 표 → 도면 Table(p.1) | 도면의 데이터(표,텍스트)와 Excel, Word간 Clipboard Inteface.pdf |
| 243 | 3D 모델 연관 문건 Open | 3 | 1 | 0 | - | 3D 모델 연관 문건 Open.pdf |
| 245 | History Toolbar | 1 | 3 | 1 | 선택 이력 Back/Forward(p.1) | History Toolbar.pdf |
| 247 | Hatch Pattern Toolbar | 4 | 2 | 0 | - | Hatch Pattern Toolbar.pdf |
| 249 | Symbol Toolbar | 4 | 2 | 0 | - | Symbol Toolbar.pdf |
| 250 | Geometry Toolbar | 4 | 3 | 0 | - | Geometry Toolbar.pdf |
| 251 | Geometry Toolbar2 | 4 | 1 | 0 | - | Geometry Toolbar2.pdf |
| 254 | Default Toolbar | 4 | 2 | 0 | - | Default Toolbar.pdf |
| 255 | File Toolbar | 7 | 1 | 0 | - | File Toolbar.pdf |
| 256 | Transformation Toolbar | 6 | 2 | 0 | - | Transformation Toolbar.pdf |
| 257 | Geometry Arc Toolbar | 6 | 2 | 0 | - | Geometry Arc Toolbar.pdf |
| 258 | Geometry Line Toolbar | 7 | 1 | 0 | - | Geometry Line Toolbar.pdf |
| 259 | Geometry Conic Toolbar | 4 | 3 | 0 | - | Geometry Conic Toolbar.pdf |
| 260 | Geometry Polyline Toolbar | 3 | 1 | 1 | Polyline Tolerance(p.2) | Geometry Polyline Toolbar.pdf |
| 261 | Geometry Point Toolbar | 3 | 5 | 0 | - | Geometry Point Toolbar.pdf |
| 262 | Subpicture Toolbar | 3 | 4 | 1 | Split Subpicture(p.9) | Subpicture Toolbar.pdf |
| 263 | Text Toolbar | 5 | 3 | 0 | - | Text Toolbar.pdf |
| 264 | Model Association Manager | 1 | 5 | 1 | 출도 모델 변경 확인(p.1) | Model Association Manager.pdf |
| 265 | Mirror Copy | 3 | 4 | 1 | Mirror Copy Manager Grid(p.9) | Mirror Copy.pdf |
| 266 | List Manager | 3 | 5 | 0 | - | List Manager.pdf |
| 267 | Area 모델링 | 5 | 2 | 1 | 비폐합 형상 Area 생성(p.2) | Area 모델링.pdf |
| 269 | 수식연산 TextBox API | 1 | 3 | 1 | Tab/Enter 즉시 치환(p.1) | 수식연산 TextBox API.pdf |
| 275 | General Report | 2 | 4 | 1 | Attribute-based Aggregation(p.3) | General Report_R1.pdf |
| 279 | Overlap Check | 4 | 2 | 0 | - | Overlap Check.pdf |

## 철의장

| NO | 과제명 | OOTB | Partial | Gap | Gap 항목 (p.) | Req PDF |
|---|---|---|---|---|---|---|
| 5 | 의장 모델의 진동 해석 | 1 | 1 | 3 | 고정·진동 경계조건(p.1); 진동 전달 해석(p.1); 구간별 진동 Contour·Probe(p.1) | 의장 모델의 진동 해석.pdf |
| 6 | Foundation, Seat, Support류 모델의 응력 해석 | 2 | 1 | 3 | 고정·하중 경계조건(p.1); 정적 응력 해석(p.1); 응력 Contour·Point 값(p.1) | Foundation, Seat, Support류 모델의 응력 해석.pdf |
| 89 | 의장품 Bolt & Nut 모델링 | 1 | 5 | 1 | Bolt&Nut 전용 UI(p.1) | 의장품 Bolt & Nut 모델링.pdf |
| 90 | 기타 철의장품 모델링 & 제작도면 자동화(Parametric or Template) | 1 | 6 | 2 | 항목별 전용 UI(p.2); Thruster Grid Modeling(p.8) | 기타 철의장품 모델링 & 제작도면 자동화(Parametric or Template)_R1.pdf |
| 92 | Profile & Plate 기반의 Intelligent Template 구현 | 1 | 7 | 0 | - | Profile & Plate 기반의 Intelligent Template 구현_R1.pdf |
| 94 | Mooring 모델링 및 배치 자동화 | 0 | 4 | 2 | Mooring Line 자동 생성(p.3); MEG4 배치 Rule(p.1) | Mooring 모델링 및 배치 자동화.pdf |
| 96 | Inclined & Vertical Ladder 모델링 자동화 | 0 | 6 | 1 | Ladder 전용 UI(p.2) | Inclined & Vertical Ladder 모델링 자동화.pdf |
| 97 | Hull Mark, Ship Name 모델링, 도면 자동화 및 NC Marking 연계 | 1 | 5 | 2 | Text 생성 전용 UI(p.1); NC Marking 연계(p.1) | Hull Mark, Ship Name 모델링, 도면 자동화 및 NC Marking 연계_R1.pdf |
| 102 | Standard Structure, Template 관리 기능 | 2 | 3 | 1 | Item Type 도구상자 Framework(p.1) | Standard Structure, Template 관리 기능.pdf |
| 104 | 장비 체결용 bolt 삽입 가능 여부 체크 기능 | 2 | 3 | 0 | - | 장비 체결용 bolt 삽입 가능 여부 체크 기능.pdf |
| 105 | 철의장 Standard Structure, Template(HOE)구축 | 1 | 3 | 1 | STD 자산 Migration 분석(p.-) | 없음(Assumption) |
| 106 | Structure spec. 구축 | 3 | 4 | 0 | - | Structure spec. 구축.pdf |

## 선실

| NO | 과제명 | OOTB | Partial | Gap | Gap 항목 (p.) | Req PDF |
|---|---|---|---|---|---|---|
| 78 | 선실 Component Library 구축 | 1 | 4 | 0 | - | 선실 Component Library 구축.pdf |
| 110 | Longi 및 Frame Ruler | 1 | 4 | 0 | - | Longi 및 Frame Ruler.pdf |
| 113 | Accom. Model ↔ Symbol Exchange | 2 | 2 | 2 | Wireline→Symbol 일괄 변환(p.1); Symbol→Wireline 재변환(p.1) | Accom. Model ↔ Symbol Exchange.pdf |
| 114 | Accom. Label 및 Hatching Insert | 0 | 6 | 1 | Line 기반 Insulation Hatching(p.4) | Accom. Label 및 Hatching Insert.pdf |
| 115 | Radar mast 모델링 및 제작도면 생성을 자동화 | 1 | 3 | 1 | 방진(진동) 해석(p.1) | Radar mast 모델링 및 제작도면 생성을 자동화.pdf |
| 117 | 선실 Equipment Library(Door, Window, Furniture) 및 배치 | 1 | 4 | 1 | Accom Equipment 전용 UI(p.1) | 선실 Equipment Library(Door, Window, Furniture) 및 배치.pdf |
| 118 | Wheelhouse Bulkhead & Window 모델링 | 1 | 4 | 3 | Bulkhead 모서리 Merge(p.1); Window 일괄 배열 생성(p.2); 경사 모서리 형상 Adjust(p.2) | Wheelhouse Bulkhead & Window 모델링.pdf |
| 121 | Room Name 및 Number 모델링 | 1 | 4 | 1 | Room Information UI(p.1) | Room Name 및 Number 모델링.pdf |
| 123 | Door Parametric 모델링 | 0 | 7 | 0 | - | Door Parametric 모델링.pdf |
| 126 | 선실 Steel Wall 모델링 | 2 | 4 | 3 | Accom Steel Wall 전용 UI(p.2); Line 형태 Layout 표현(p.1); Line↔3D 모델 전환(p.6) | 선실 Steel Wall 모델링.pdf |
| 127 | Wheelhouse Visibility Line 생성·Blind Sector 산출 | 1 | 3 | 3 | 각도 범위 입력(p.1); Visibility Line 생성(p.1); Blind Sector 산출(p.1) | Wheelhouse Visibility Line 생성·Blind Sector 산출.pdf |
