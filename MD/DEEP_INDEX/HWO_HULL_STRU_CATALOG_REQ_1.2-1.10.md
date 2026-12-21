```text
Source File: Source/의장/SIL/Req from HWO/구조/구조_공통_1.2~1.10 PPT 9개 (36 slides) + PPT 내장 OLE 23개
             + Source/CATIA/Program/Korean/SfdUserMap·SddUserMap (Endcut, Slot/Collar, Opening, Scallop, Bracket, Contour, Flange, Chamfer 페이지 21개)
Source Type: HWO 요구 PPT + AM(Tribon M2/M3, DSME) Hull default 파일 + R2026x Korean User Assistance
Scan Status: DEEP_INDEXED (PPT 전체, 내장 DAT 전체 파싱) / PARTIALLY_INDEXED (내장 PDF 6개·DOCX 8개·PPTX 1개는 페이지 수만)
Scan Date: 2026-11-11
Topics: Hole/Notch, Cutout/Clip, Endcut/Connection, Bracket, Bevel, Swage/Folded Flange/Knuckle, 선각화 의장품, 도면 Form, Symbol
Keywords: sbh_hole_ctrl, sbh_notch_ctrl, sbh_cutout_control, SBH_CUTOUT_MACRO, SBH_CLIPS_MACRO, sbh_prof_ctrl, SBH_ENDCUT_CTRL,
          DSMEENDCUTTAB, SBH_CONNECTION_CODES, SBH_FLANGE_CTRL, sbh_bracket_ctrl, SBH_BRACKET_INST, sbh_bevel_ctrl, SBH_BEVEL_TEXT,
          SBH_KNUCKLE_CTRL, Drawing Form SDB, AMSymbol .port, Opening Table, Slot Table, Endcut Table, Collar, PowerCopy, Pub_/Priv_
Used by: OUTPUT/MAPPING/HWO_Hull_Structure_Catalog_1.2-1.10_CATIA_Mapping_v01.xlsx
Related: MD/DEEP_INDEX/HWO_HULL_STRU_CATALOG_REQ_1.1.md (1.1 OI-04 Section Size → sbh_prof_ctrl.dat로 해소)
Cloud copy: 분석 후 삭제 (21장)
```

# 구조_공통 1.2~1.10 카탈로그 요구 + AM 원본 + CATIA 대응 (재스캔 방지 캐시)

## 1. 요구 요약 (Confirmed, PPT)
- 1.2 Hole/Notch: Hole/Scallop Standard Type별 Parametric Catalog, 변형방지 Bridge 시공 + 도면 Hole 표기, Opening 정의 시 Marking/Cutting 선택. (Bridge: line bridge, width, R≥15 권장 / 부재 2000mm 미만·Hole 800mm 기준 표기 규칙)
- 1.3 Cutout/Clip: Profile Type별 형상·Size Catalog, Size/Scallop 유무 Parametric, M1·C·EXC 반영 곡/평부 공용, Plate+Flange 조합 대상, 경사 Stiff Cutout/Clip Bevel → Mfg XML, Wide Bevel 선택. 참고 = S사(타사) FL profile section 컨셉.
- 1.4 Endcut: Profile Type 전체·Size·Endcut·Connection Code, Folded Flange Radius/Endcut, User Defined Endcut, CUT Code Type(예 1302.15.90), 해양 Beam/Channel/Angle Endcut(T.S 가공시공기준 2023), Segment(Web/Flange)별 Bevel 다르게.
- 1.5 Bracket: Touch 면별 Standard Bracket Catalog + Parametric, Stiff 보강 Bracket(Size별 1~2개), 원통 Surface 지지, Folded Flange Bracket, Toe Type, Constraint Dimension Mould/Clearance + SFD→SDD 두께 반영. 담당 김재화.
- 1.6 Bevel: WPS 분류·기호화, Bevel Code로 개선법 정의 + 도면 표기, Chamfer 비·Type(Normal/Wide). AVEVA Bevel Type 10/11/20/30/31/40/41/50/51(Butt), 15/16/17/25/26/35/36/37/39/45/46/47/49/55/56/57/58(Fillet·Auto).
- 1.7 Bending: Swage Type Catalog(S1/S2 등 호선마다 다름), Folded Flange 형상, Corrugated BHD, Swage 2D line+symbol + Mfg Bending line, Knuckle Split/Bend/Ignore/Extend.
- 1.8 선각화 의장품: M/H Cover, V/L, Hand Grip, Slant, Coaming, Non Slip Bar, Protection Bar/Cover Catalog + 모델링 UI(AM Hull Outfitting Modeling 화면), Opening area 3D, V/L Lug 자동 배치, M/H Cover Open 반경 시각화.
- 1.9 도면 FORM: 표준 Form Catalog, 도면 패키지별 표기법, $2000 도면명 등 Rule 자동 기입 ($3009 steel quality … $3999).
- 1.10 Symbol: 표준 Symbol Catalog(3D Annotation·2D 공용), 2D/3D 가시화, Auto positioning + 90° 회전 + 임의 각도.

## 2. PPT 내장 AM 원본 (Confirmed, 파싱 결과)
- sbh_hole_ctrl: 9 Type(D, HO, HOR, HE, HSE, HER, HR, HRM, HT) / 86 Size. sbh_notch_ctrl: 22 Type(KD…KDU) / 121 Size.
- sbh_cutout_control: CUTOUT 308/309(Bulb, A/T), 311, 101 (ARC RAD, GAP DIST, H_LIM). SBH_CUTOUT_MACRO 413행(주석 포함), SBH_CLIPS_MACRO 497행(Clip↔Profile↔Cutout).
- sbh_prof_ctrl: 27 Type / 647 Size. 50~55가 40/43 목록과 동일, 73이 70~72 파이프 목록과 동일 → 복사본 의심.
- SBH_ENDCUT_CTRL: 41 Code(11~17 FB, 21~23 Bulb/Angle, 31~36 T, 173~202 Beam/U). DSMEENDCUTTAB 1,659행(601). SBH_CONNECTION_CODES 858.
- SBH_FLANGE_CTRL: FLA_TYPE 1/2/3/33, FLA_END 14종(R_FILLET, FLA_V, R1, KN_RAD_FACT…).
- sbh_bracket_ctrl (DSME Std Bracket Rev4.0, 2005): Bracket 132, Toe 50, Con 31, Flange 18, Notch 10, Cutout 6. SBH_BRACKET_INST: N/R 65 Instance(A, MAT, QUA, NOTCH=KS10).
- sbh_bevel_ctrl (Tribon M2, DSME 1998~2008): Bevel 459 Code, BASIC_TEXT 72, AUTO_SELECT 74, CHAMFER 18.5. SBH_BEVEL_TEXT 49 기호(AI, VS, VN, AYS, ADYS, 2XS, KSmmNnn …).
- SBH_KNUCKLE_CTRL: 52 Type(Radius, 두께 상한, 각도별 계수).
- Drawing Form.zip: 972 파일(SDB 968). AMSymbol.zip: 121 .port.
- 미분석: Hole_Notch 시공기준.pdf(14p), Profile_EndCut_Type.pdf(40p), UDE-상선.pdf(29p), 2023 T.S가공시공기준.pdf(151p), 개선형상 및 용접법.pdf(18p), 선각화 의장품 Detail.pdf(46p), 1.3 DOCX 8개, 1.5 PPTX 1개.

## 3. CATIA R2026x (Confirmed)
- 공통: Add > Content > Structure > Structure Contour/Design Unit/Endcut/Opening/Section/Slot/System. 파라미터 Pub_(수정 가능)/Priv_(고정), PowerCopy 발행. Size 목록은 Data Setup 테이블(Endcut/Slot/Opening Table)이 Design Table 역할. Resources Catalog/Library 미설정 시 More…로 DB 검색.
- Endcut: Built-in(G, Gt, C1, M) / Volume PowerCopy(입력 Shape_Face_Start, Shape_Edge_MoldedFlange1_Start, Plate(n)…). Endcut Table에 DS_LinkToRef, D2/D3. (sfd-c-ad-Endcut-Parameters, sfd-t-ad-Endcut-*, sdd-t-Connections-EndCut)
- Slot/Collar: SlotParameters 기하 세트, Collar_X_(Pub|Priv)_Param, Spec_CollarThickness, Spec_CollarThrowOrientation(0 Invert/1 Normal/2 Centered), Bitmap <Slot>_COLLAR.bmp. (sfd-c-ad-Slot-Collar, sfd-t-ad-Slot-CreateReference)
- Opening: Reference = xy 스케치+파라미터. Standard Opening = Opening Table 목록, Built-in Round/Oblong/Rectangular, Position Offset/Offset, Half Height, Mid Dist, 3D Axis, Forming 옵션. Scallop: Limit/Limit, Limit/Offset, Type Rectangular/Round/Oblong/Catalog/Snipe/Clearance. (sfd-t-Openings-Standard, sdd-c-Opening-Standard, sfd-c-Scallop-AboutScallop)
- Bracket: Function > Bracket, Position End plate/Side profile(WebInner+, MoldedFlange2)/Profile to profile, Contour from Library/Template, Material–Thickness, Throw orientation. Contour Reference = Reference Contour + Limit Surface 2개(1사분면, 원점 통과). (sfd-c-Bracket-About, sfd-t-Brackets-Create, sfd-t-ad-Contour-Reference)
- Flange: Centered/Tangent, Radius, Distance, Knuckle length, End Cut Chain/Independent. (sfd-c-Flange)
- Chamfer(SDD): Split plate 두께차 Chamfer, Contour + Action Rule(Priv_Comp_VL/HL). 용접 개선 Bevel Code 체계는 미확인.
- Key Index만: Weld Design(WdgUserMap), DELMIA Structure Fabrication Bevel UDF(DelDstTuBevelUDFDefine), Drafting Template Design(SdwAdminMap), Symbol Design(SymbUserMap), Engineering Templates.

## 4. 판정 (Derived)
- 1.2 Fit / 1.3·1.4·1.5·1.7·1.8·1.9·1.10 Partial / 1.6 Gap(용접 개선 코드 체계 미확인).
- 카탈로그 그릇(Reference + Data Setup 테이블)은 모두 존재. Partial 원인 = AM 고유 규칙(Connection Code, 곡부 Cutout·Bevel XML, Bracket+Stiff, Swage/Knuckle, 자동 배치, SDB/port 변환).

## 5. 추가 Deep Index (2026-11-12) — Slot(Cutout) 형상 표준
Source File: Source/의장/SIL/Req from HWO/구조/구조_공통_3.7. CUTOUTCLIP 모델 기능 제공_Cutout_표현_자동화_복사_구조상세.pptx (image3 「DETAIL OF SLOT」), 구조_공통_3.7 (CUTOUT/CLIP 1~7), 구조_공통_1.3 내장 OLE(sbh_cutout_control.dat, SBH_CUTOUT_MACRO.DAT, SBH_CLIPS_MACRO.DAT), 내장 DOCX 8개(CUT & CLIP CODE AA/BA/FA/TA/L2A/L3A/TA7/SPECIAL)
Scan Status: DEEP_INDEXED (3.7 구조상세 표·그림, 1.3 OLE 3개, DOCX 8개 텍스트)
- [Confirmed] DETAIL OF SLOT 표 (D = Longi 깊이): R(scallop) D<140 0 · 140≤D<200 0(Bulb 35) · 200≤D≤350 50 · 350<D≤500 75 · 500<D 100 / R' D<250 35 · 250≤D 50 / C 제한 없음 / H D<150 0 · 150~200 35 · 200~350 50 · 350~500 75 · 500<D 100 / % 300<D≤425 VSA50 · 425<D≤550 VSA75 · 550<D VSA100. 그림: Built-up 폭 d+t+15, 바닥 2R', 플랜지 쪽 R' 감쌈 / Rolled angle R' 3곳.
- [Confirmed] 3.7 구조상세 요구: SFD 단계 Cutout 지정·형상 표현, Rule로 Profile Size별 Cutout Size·Type 자동 선택(Tank boundary = Tight type, Hold = Special type), Slot Type + Parameter 수정, Cutout 속성 Copy & Paste.
- [Confirmed] sbh_cutout_control: CUTOUT 308/309(TYPE 10, Bulb·A/T), 311(TYPE 5), 101(TYPE 20) — ARC(번호별 RAD), GAP(번호별 DIST), H_LIM. SBH_CUTOUT_MACRO: 숫자 코드(81~84 Bulb, 43~49 DHI_T, 1100/1200/204… DSME, 56/561 BEV…) → Macro 이름 · Profile Type.
- [Confirmed] HWO 현행 CUT & CLIP CODE(DOCX): AA(Angle)·BA(Bulb)·FA(FB)·TA(T)·L2A·L3A·TA7(특수선) — CUT 55 / CT1 551~558 / CT2, 특수선 9020/9022/9023/9025, SPECIAL 9010.
- [Derived] 샘플 scheme(DM222)의 CUT 형식 STB*-7 · STB%-7 · STB-7 · STC* · TG%-8/9 · AB* 는 위 숫자 코드·AA~TA 코드 어디에도 없음 → AM 문자형 Slot 형식 ↔ 구조 Catalog 코드 매핑표가 별도로 필요. TG = Tight type일 가능성(3.7 구조상세 "Tank boundary는 Tight type")은 Estimate.
- 사용: OUTPUT/DEMO/HWO_AM_Hull_Scheme_to_SFD_Demo_v09_CATIA-UI.html (Slot 형상 = DETAIL OF SLOT Built-up 규칙)
- Cloud copy: 분석 후 삭제 (21장)

## 6. Stiffener End Connection 도면 기호 (2026-11-12 추가, 1.4 PPT 이미지 + 3.9 End Type PPT)
- [Confirmed] 1.4 「6) CONNECTION TYPE — 많이 사용하는 TYPE」 표 (CON 코드 → 평면 도면 기호):
  - 89 SNIP: 보강재 끝에 「S」 + 끝 굵은 표시, 상대 부재와 간격 38
  - 15 WELD: 「W」
  - 40 BUTT: 끝에 작은 점, 상대 부재에 붙음
  - 4 개선용접 / 6 FILLET 용접(각장 8) / 96 FILLET(THK.<8, 각장 6): 끝 꺾임(⌐) 표시
- [Confirmed] 1.4 「(1) 일반적으로 많이 쓰는 CUT CODE TYPE」: 1401~1407(α 18/30/20/15°), 1302.15.90 · 2303.15.90 · 3311.15.90(30° Snipe, land 15), 1110/1120/1130(R35/50/75), 1140 KS15 · 1190 KS10, 2240·2250·2221·2823 등. AM 화면: End1/End2 Conn·Cut·Par (예 Conn 2424 Profile end/Profile end, Cut 2250, Par 82).
- [Confirmed] 3.9 Stiffener End Type: SNIP / WELDING / LUG TOUCH / BRACKET 선택, Bracket 선택 시 주변 형상 인식해 End Bracket 자동. As-Is AM 도면에 끝 삼각형(▷) 기호 예시.
- [Assumption] 표에 없는 CON(2424, 70 등)의 도면 기호는 미확인 → 데모는 열린 원 + "매핑 필요".
- 사용: OUTPUT/DEMO/HWO_AM_Hull_Scheme_to_SFD_Demo_v13_CATIA-UI.html 「구조 도면」 Endcut 기호
