---
Source File: Claude\Source\의장\SIL\Req from HWO\의장 — Area기반 Support Rule 정의 시스템 구축_R1.pdf (15p) / Rule기반 Support 모델링 자동화_R1.pdf (25p) / Support Utility 기능_R1.pdf (46p)
Source Type: HWO 요구사항 PDF (화면 캡처 위주, 텍스트 적음 → 페이지 이미지로 확인)
Scan Status: DEEP_INDEXED (CAA 구현 관점, 2026-11-14 재확인)
Scan Date: 2026-11-14
Topics: OUT-223 / OUT-224 / OUT-225 CAA, Pipe·Tray Support, Follow(배관 추종), Update Relate
Keywords: Design Rules, Support Area, Ancillary Selection ▶◀, Common/Specific Rules, Support Type & Size, Max Height, Sub Frame, SUPP, Cp1 Cp2 Esc, Creation by Volume, Orthogonal to Pipe, Hole, NC, Ancillary Manager, 일괄 Update Relate For PSM
Output: OUTPUT/TECHNICAL/HWOSuppRule_CAA_v01.zip, HWOSuppModel_CAA_v01.zip, HWOSuppUtil_CAA_v01.zip (+ README)
---
기존 통합 Fit/Gap 인덱스: MD/DEEP_INDEX/CATIA_PIPE_SUPPORT_INTEGRATED_FITGAP.md (중복 내용은 거기 참조)

## 원문 화면에서 확인한 구현 근거 (Confirmed)
- 223 p8: Design Rules Main Task 목록 = Support Rule Options / Support Name / Support Area / Ancillary Selection / Ancillary Type / Span Length / Profile Selection / Support Type & Size / Sliding Pad Material. Support Area 열 = Project, Area Name, Description, Min. Bore, Max. Bore. 예: ZTB MACH-TEST-GEN-R0 10~1000mm, ACCOM-GEN-STD 15~800mm
- 223 p11: Ancillary Type 탭 = Set Common Spec / Common Rules / Specific Rules, N/D 50~800mm 행, 예 UBLTA1-MG (50~200), UBLTA1-NFS-S4-2CORE (250~500), STRPA3-MHG (550), UBLTC4-S6-SL4 (700~800), Apply 해야 update
- 223 p15: Support Type & Size = Support Area, Main Type(아이콘 목록), Max. Height key-in "600 800 1000 1200 3000", 열 Bore Size / Subtype(PSM-A01) / Span Profile(/SEA60X6.SS400) / Leg Profile / Leg Pad(/PSM-PAD-01/TRIANGLE-60x60x8), 90mm 행 Unset, Profile Spec DSME-JIS-EQ.ANG, Material SS400
- 224 p1: WORLD-SITE-ZONE-SUPP-FRMW-SCTN(Main)/FIXING, PIPE-BRAN-ATTA; SUPP 신규 Type, Ancillary FIXING/ATTA → 한 Type
- 224 p2: Name = Ancillary Group(UBLT/STRP/PLCP)-Standard(J/A/D/C/GRE)-Type(A1,A2,A21,A23,A4,B1,B2,B21,D1,D2,H1,C1~C5)-재질(S4,S6,MG,MHG,MB,BR,CP)-Sliding Pad(SL2,SL4,TL4,PR10,TL7,PS)-용도
- 224 p13-14: Support Code PA 선실 / PD 선장 / PM 기장 / PG GRE / PR PP-R / PS Pipe / PT Heating Coil / PU Unit / PC Pipe Coaming / SP Stress Analysis / TS Tube; Personal Setting: Support ZONE, Code, Index 001~999, Append/Infill, Support Area(부서별), Tolerance 6, FLG Gap(H) 10 / (V) 75, Min Snip Offset 25, Min Snip Size 10, Bracing Angle 30, Bracing Offset Distance/Proportion 0.3
- 224 p16: Cp1, Cp2(선택), Cp3(선택 안 함), Esc; Rule 미해당 Warning·모델링 안 함; Frame–Ancillary 체결 위치 Hole; SCTN NC 추출
- 224 p17-19: 1차 Option 6개, 2차 Option: Position Format FR/LH/LV Offset, Pick with Offset, Adjust Support Height, Subtype & Size(Supp.Type PSM-A01, Span /SEA75X6.SS400), Dimension Width-Start 170 / Width-End 80 / Height-S/E 562, Support Direction -Y
- 225 p27: Ancillary Manager = Design Rule / User Selection(UBLT-J-B1-MG) / Adjust a Position of SCTN / Adjust a Length of SCTN / Insert Ancillary / Query & Modify(with TAG) / 1개 삭제 / STRU 단위 모두 삭제 / Sliding Pad 수정; 결과: Profile 위치 이동, Profile 길이 연장, Ancillary 체결
- 225 p34-35: Stiffener(H-BEAM, Pick1/Pick2, Auto/Key-in), No-Paint FITT(Negative Cylinder, AM은 ANG·H-BEAM만 → CATIA는 TUBE·CHAN도)

## CAA 결정 (Derived, 2026-11-14)
- 223/224/225를 별개 Framework로 분리: HWOSuppRule(.hsr Rule) → HWOSuppModel(Design + Follow) → HWOSuppUtil(수정·Utility)
- 배관 추종: Relate 기록(구간·비율·폭위치·서명) → Follow(재설계, Rule 밖이면 강체 이동). 실행 경로 3개: Support Follow 명령, 225 Update Relate, PLM Update Actor(CATPLMUpdateActorADP, SUPP Type 생기면 활성화)
- refman 확인: CATIPipSupportInstance는 생성 API 없음 → SDD Member Product(CATISddUseProductFactory::CreateProductMember) + GSD 점 파라미터로 Support 생성
- Tray: 이번 refman에 Raceway 전용 인터페이스 없음(ElecRoutingItf는 Harness) → CATIPipPipeInstance 또는 속성 기반 [E]
