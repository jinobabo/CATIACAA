---
Source File: Claude\Source\의장\SIL\Req from HWO\의장 — DUCT Support 모델링.pdf(10p) / LNGC Cargo Support 모델링 자동화.pdf(21p) / LNGC Cargo Support 제작도 자동화(2D, 3D).pdf(10p) / Foundation, Seat, Support류 모델의 응력 해석.pdf(1p) / 잠수함 BANK 서포트 모델링 프로그램.pdf(1p) / 잠수함 전용 SUPPOORT 제작도 생성 프로그램.pdf(2p) / Rule 기반 DUCT 길이 - Flange,Angle Support 사이즈 연동.pdf(1p) / HVAC 및 GAS PIPE SUP'T류 Intelligent Template.pdf(2p) / Pipe_support.mp4(51s)
Source Type: HWO 요구사항 PDF + 영상 (텍스트 + 페이지 이미지 확인)
Scan Status: DEEP_INDEXED · Scan Date: 2026-11-19
Topics: DUCT Support, Spiral Duct Support, LNGC Cargo Support, Load Summary, 야드테이블, 응력 해석, 잠수함 Bank Support, Exhaust Gas Pipe Supt, DX-Viewer Support 모델
Related: HWO_PIPE_SUPPORT_REQ_R1_CAA.md, CATIA_PIPE_SUPPORT_INTEGRATED_FITGAP.md (OUT-223/224/225)
---
## OUT-076 DUCT Support 모델링 (10p, UC명 HVAC Support Modeling)
- Insert Hanger: 위치 = Pick점 Offset X/Y/Z 또는 Component 시작/끝 기준 Distance; 호선별 Hanger Type 목록, Catalogue Parameter로 형상, 파라미터 UI + 형상 미리보기; Utility Sing Hanger(왼→오→양쪽), W/H 교환, Rotate 90°(W/H 교환 포함)
- New Support: ZONE 선택, 저장공간, Type별 Parameter(Name Prefix+시작번호, Side Width ±X(Type2,3), Height(Pick→최단거리), Gap, Component Spec); Option Link Spool(Spool DB·제작도 포함), Hole(Slot Len → Slot Hole); Create 후 Hanger(STIF) Pick; Insert Pad, Create Snip
- Spiral Duct Support: Name/Start No/Type(L, Y, I, T); Panel(HPlate)·Pipe(TUBI/RDG Valve)·Pipe2(T) 선택 시 치수 자동; Rotate(L: Bracing만, Y/I: CL 기준 전체), Flip; Modify Position = Align Loca. / Align+Weld(SCTN 길이 제한, L) / Offset(±, 우클릭 부호); Options Weld Mark(SNOD), Orthogonal to Panel, Ignore Bracing, SCTN Spref, Number of Fixing(끝 100mm Offset 사이 n등분), Snip Size; 자동 Preview, Delete STRU
## OUT-071 Rule 기반 DUCT 길이 – Flange/Angle Support 연동 (1p)
- Duct 가로/세로 중 하나라도: ≤350 L-40X40X5T, 351~1000 L-50X50X6T, ≥1001 L-75X75X6T (Flange)
- Support 길이 ≤500 L25x25x3T, >500 L40x40x5T (Angle)
## OUT-067 LNGC Cargo Support 모델링 자동화 (21p)
- 흐름: 배관 모델 → 응력해석(GTT=Cargo Tank 관련, CAESAR II=그 외) → Load Summary(.xlsx, 양식 동일) → 야드테이블(수식 Excel) → 모델 → 도면. 입력이 야드테이블→Load Summary로 바뀜, 야드테이블 수식 수정 기능 필요 ("설계 상세 추가 협의 필요" 표기)
- UI: Analysis File/Service/Package No/Data Source(External·Internal Excel·Current Element), Load Data → Node List(Chk/Confirm/Compare/PKG/Node/Status…), Row 클릭 시 3D Preview
- User Defined Data: Service, Insulation, Support Type(STD/RE), Foundation, Pad Type(PTFE), B.P Type, Update Attributes
- Utilities: 3D View Focus, Navigate to ATTA, Clip Plane, 3D Preview, 3D Dimensioning, Set Detail Dimension, Piping ATTA Assignment, Confirm, Reject, Delete 3D Modeling; Export Data(Excel)
- Support Modeling: ATTA Node 기준 STRU/FRMW 생성, Starting No(ZONE·Block 기반 STRU 이름), Default / Detail Mode, Set Support Hierarchy, Auto Naming
## OUT-046 LNGC Cargo Support 제작도 (10p)
- 도면에 야드테이블 정보 표기(Node No., Pipe Size, Support Type RE/STD, *1*2 고정방향)
- Drawing Generation 목록(Add/Remove/Refresh/Open/Delete, DXF Export), Touch-Up: View Move/Section/Delete/Size, Tag Move/Reset Leader/Delete, Dimension Group New/Add Point/Move/Delete, Projection Line Cut, Reset
## OUT-006 Foundation·Seat·Support 응력 해석 (1p)
- 고정부·하중 지정만으로 응력 분포·집중점 해석, Mesh 자동(사용자 작업 X), 지점 클릭 시 응력(MPa) 표시
## 잠수함 (각 1~2p)
- OUT-085 BANK Support: 다수 배관을 한 Plate의 여러 Hole + Packing으로 고정, Pipe 순서·방향 지정 → 모델링 + 도면
- OUT-219 전용 Support 제작도: 원형 선체 부착 Pipe Support, 모델 절대좌표 기준 3각법 도면
## OUT-073 HVAC·GAS PIPE SUP'T Intelligent Template (2p)
- Exhaust Gas Pipe: Rule/Parametric 모델링, Fitting Library(Flange, Gasket, Measuring Flange, Lug, Sleeve, Miter Bending, Drain, Rain Cover, Manhole, Penetration), 자동/반자동/수동, Rule 기반 Supt 모델링, 2D·3D 제작도, Pressure Loss 계산
## Pipe_support.mp4 (51s, DX-Viewer)
- Support Model 목록(501NP-PD-103 등) 선택 → 3D, 부재 하이라이트, Auto Dimension(3D/정면), 하단 Support No/Rev/Q'ty/설치위치(X/Y/Z)/PNT Code + 자재표(PIPE STPG370, U-BOLT SUS316, EQ.ANGLE 65X65X6, ST.PLATE, SUPPORT PAD)
