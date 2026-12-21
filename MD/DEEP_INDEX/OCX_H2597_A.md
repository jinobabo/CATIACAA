# OCX H2597_A — Key Index

```text
Source File: Source/OCX/H2597_A-OCX.doc (21.1 MB)
Source Type: OCX XML 3.1.0 (확장자만 .doc, 실제는 3docx.org V310 XML 텍스트)
Source Version: Header time_stamp 2026-12-03T11:09:44+09:00
Scan Status: DEEP_INDEXED (요소 수·속성·형상 Contour/TraceLine/Hole 배치 추출)
Last Deep Scan Date: 2026-12-07
Scan Date: 2026-12-07
Topics: OCX, Hull structure exchange, NAPA Steel export
Keywords: ocx:Panel, ocx:Plate, ocx:Stiffener, ocx:Bracket, ocx:Seam, ocx:Hole2D, ocx:EdgeReinforcement, ocx:BarSection, NURBS3D, PhysicalProperties
Related: MD/DEEP_INDEX/OCX_SAMPLE.md (AVEVA E3D export 샘플)
Used by: OUTPUT/DEMO/HWO_OCX_Import_H2597_A_Demo_v01_CATIA-UI.html
```

## Header (Confirmed)
- Vessel name: H2597_A/A
- originating_system: **NAPA Steel**, application_version: NAPA Release B274 2026.1 x64 P
- Tolerance: Distance 1 mm, Angle 0.05 rad
- 좌표계: Global CoordinateSystem, X RefPlane 이름 형식 `X<m>` (예: X0, X0.8, X1.6) — 0.8 m 간격 시작

## Principal Particulars (Confirmed)
Lpp 288.5 m / RuleLength 288.5 m / MouldedBreadth 51 m / MouldedDepth 26.5 m / ScantlingDraught 11.5 m / FreeboardLength 298.8 m / FP 288.5 / AP 0 / Cb·DesignSpeed = 0 (미입력)

## 객체 수 (Confirmed)
| 요소 | 수 |
|---|---|
| Panel | 326 |
| Plate | 412 |
| Stiffener | 946 |
| Bracket | 447 |
| EdgeReinforcement | 72 |
| Seam | 79 |
| Hole2D | 20 |
| RefPlane | 485 |
| BarSection | 60 (FlatBar 46, LBar 9, TBar 3, LBarOW 2) |
| Material | 5 (A, B, D, AH32, E) |
| Pillar / Compartment / Cutout | 0 |
| NURBS3D 곡선 | 2,027 (ControlPoint 156,349) |
| PhysicalProperties (DryWeight, CoG) | 2,203 |

## 속성값 (Confirmed)
- Panel functionType: 전부 "UNDEFINED: Miscellaneous" (326)
- Panel tightness: NonTight 286 / WaterTight 40
- Bracket functionType: "BRACKET" 241 / "BRACKET: Tripping" 206
- Panel Description 예: General Deck, Inner bottom, Bracket
- Panel 이름 예: A_DKSK, A_DKSG, A_ASTR, A_DKUR_BTM/TOP, A_DK8600, A_DKSK_B1_Y10_S, A_DSKG_BKT1_Z10.21_P

## OCX_SAMPLE(AVEVA E3D, AFT.3docx)과 비교 (Derived)
- 동일 스키마 3.1.0, Panel 명명(A_DKSK, A_DKSG) 유사 → 같은 선미(A) 블록 계열로 보임
- 이번 파일은 NAPA Steel 출력, Bracket(447)·Tripping 구분, 중량/무게중심(PhysicalProperties) 포함이 특징

## 형상 구조 (Confirmed, 2026-12-07)
- 좌표 단위 m, OCX Global (X fwd, Y port, Z up). 모델 범위 X -4.5~14.4, Y ±23.19, Z 0~26.75 (선미 Block)
- Plate/Bracket: OuterContour = NURBS3D(degree 3, 삼중 knot → 제어점이 외곽 폴리라인과 거의 일치) 또는 CompositeCurve3D(Line3D)
- Plate 두께: PlateMaterial/Thickness (Plate는 m 단위, Bracket은 mm 단위로 혼재)
- Stiffener: TraceLine + SectionRef + Inclination(WebDirection, FlangeDirection), ConnectionConfiguration(Bracket 연결), Penetration 정보 포함
- Opening: Panel/CutBy/Hole2DContour = HoleRef + Transformation(Origin, PrimaryAxis, SecondaryAxis). Hole2D 20종 (Rectangular, Circle, Symmetrical, Contour 1종)
- Panel Description 분포: Non_Tight Wall 109, Bracket 75, Girder 51, Web frame 51, Tight Wall 26, General Deck 13, Inner bottom 1

## 데모 재생성 검증 (Derived)
- 객체 수 OCX = 3D 전부 일치. Opening 545 중 512 판에 Cut 성공
- Plate 377/412 (91.5%)가 OCX NetArea ±5% 이내. 편차 큰 판(예: A_DKSG_4WEB1_X2_S +85%)은 평면 판인데 NetArea가 외곽 면적보다 작음 → Hole2DContour로 전달되지 않은 개구부 존재 추정
- Material "E"의 ocx:grade가 "A"로 기록됨

## 미확인
- LimitedBy 관계 활용 방안, EndCut/Cope 형상, NetArea 차이 판의 실제 개구부
- Pillar·Compartment는 이 파일에 없음
