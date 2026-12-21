# Architecture vision 부속 Excel 2종 — Scan Cache

Source Files:
- 의장/Architecture vision/프로세스 별 변화포인트 등 정리_v0.3.xlsx (mtime 2025-09-24)
- 의장/Architecture vision/ARCHITECTURE_VISION_SCOPE_ITEM_CAD_v0.3_YJG.xlsx (mtime 2025-12-01)
Source Type: xlsx
Scan Status: KEY_INDEXED (설계/의장 부분 Deep)
Scan Date: 2026-10-03
Topics: L1~L3 Process Tree, 변화포인트, 현재 이슈, 3DS GAP, To-Be Vision, Scope Item
Keywords: VCK Processes, One Model, 실적선, 템플릿, Rule 기반, Maturity, Intelligent P&ID

## 1. 프로세스 별 변화포인트 등 정리_v0.3.xlsx
- Process Tree (241행): L1 | L2 | L3(EN) | L3 한글 | 변화포인트 | 현재 상황 및 이슈 | 3DS 솔루션 GAP
  - L1 담당: PPM/Enterprise/Extended Collab(박성희), Naval Arch·Hull·Fluid·Electrical·Steel&Equipment·Accommodation(정진호), Production/MOM(정호림)
  - 설계 L1만 변화포인트/이슈 기입. 생산·MOM·PPM은 대부분 L3 이름만
  - Fluid 주요 이슈: PFD 미작성(신조만 적용 가능), P&ID는 VISIO→3DX 반입 도구 필요(Vendor 이미지 도면 Intelligent P&ID 변환은 AI 항목), 실적선 Routing path 추출로 자동 생성, 블록 디비전 자동 스풀 프로그램 필요, 서포트 타입 확인 필요, 해석 모델 Maturity 정의 필요
  - Electrical: PFD 미작성, CATIA vs Dymola 전압강하 적용성 검토, 현재 Cable tray 선행 후 Raceway로 Fill ratio 검토 → Raceway–Cable tray 연계 개발 필요
  - Steel&Equipment: 철의장 템플릿 자동화 유형 파악 필요
  - Accommodation: 2D 기반 선주/선급 협업 → 3D 전환 필요하나 최종 2D 도면 필요, 물량 산출 BOM 필요, 선실-공종 협업 방법론 정의 필요
- To-Be (16행): Vision 키워드 — One single data 모델링, 디지털 정보 기반 도면·생산·검수·승인 혁신, 무도면화(제작도/설치도), 장비 모델 정보로 설계 검증(전장 Connection point), Rule/Tag 기반 3D 모델링, 최적 조립순서 3D(DAP), 파라메트릭 철의장, 단일 플랫폼 설계 표준, 실적 기반 표준화, Digital Twin 공정 비용 모니터링, 원가 기반 설계(AI 실적선), 스마트 야드, 설계 자동화/지능화, 구역별 모듈화, 멀티야드
- VCK Processes (322행 x 78열): DS Value Creation Kit L1~L3 코드·설명·Value Stream 매핑 (Key index만)

## 2. ARCHITECTURE_VISION_SCOPE_ITEM_CAD_v0.3_YJG.xlsx
- CAD부문 시트: L1 | L2 | L3 | L3 설명 | Key Notes(=변화포인트) | Comments | IPE Name | Coverage | Fit/Gap 설명 — IPE/Coverage/FitGap 열은 거의 비어 있음
- L3 목록·문구는 ARCHITECTURE_VISION_CAD_v1.1.pptx S5~S12와 동일 (pptx의 원천 표)
- 차이: 선실 '선실 위치 및 레벨 검토', '주요 Access 정의'의 L3 설명 칸이 다른 행 문구로 잘못 들어가 있음(pptx S11이 정정본)
- References/DATA 시트: Coverage(Full/Partial/Low), Maturity·Type·Priority·Convergence(OOTB/OOTB+CONF/GAP/Custo) 드롭다운 값
