# HWO 배관 설치도 요구사항 — Deep Index

```text
Source File: Source/의장/SIL/Req from HWO/의장/
  - 배관 설치도 View 생성 및 라벨, 심볼 자동화.pdf (2p)
  - 3D 모델 기반 설치도 생성 자동화.pdf (1p)
  - 3D 설치도면 Auto. Dimension_R1.pdf (1p)  (같은 폴더에 R0 "3D 설치도면 Auto. Dimension.pdf" 있음)
Source Type: PDF (대부분 이미지)
Scan Status: DEEP_INDEXED (전 페이지 이미지 판독)
Scan Date: 2026-11-09
Topics: 배관 설치도, View 생성, 라벨, 심볼, Position Ruler, Area Volume, 설치 치수
Keywords: Label/Symbol for Install drawing, Spool Label, Deck Height, Valve No PostFix, Gasket Type, Section Mark(Pipe Up), Insulation Mark, Slop Mark, Selection by Digitize/Window, FR ruler
Output: OUTPUT/TECHNICAL/HWOPipeInstDwg_CAA_v01.zip
```

## 1. 배관 설치도 View 생성 및 라벨, 심볼 자동화 (Confirmed)
- p1 현행 설치도 캡처에 4가지 영역 표시: **심볼**(B145/B155 Support 마크, UA45, 밸브·Flow 심볼, A 원형 마크), **View 생성**, **라벨**(Line No + HO 높이, 세로 라벨 묶음, 치수), **Position Ruler**(FR26…FR36 눈금)
- p2 현행 "Label/Symbol for Install drawing" 다이얼로그 (Proj No 8302):
  - TEXT 크기·위치: Text Height 2.0mm, Offset PosX/PosY, Text Italic style
  - LABEL BOX 형태: Box Rect / Under Line / Leader Line
  - LABELING 방향: Horizontal / Vertical / Flow
  - SPOOL & SUPPORT LABELING: Spool Label(System, System No, Serial, Insul., Spec, Size, Pos No, Module), Deck Height(Top/Btm, Center, None, Deck Hgt), Support Label
  - VALVE NO. LABELING(PostFix "V"), GASKET TYPE LABELING
  - PIPE UP SYMBOL 표기 = SECTION MARK, INSULATION MARK 표기
  - SLOP MARK: Min. Chk Slop Angle 3.0°, Min. Disp Slop Angle 3.0°, Min/Max Diam(ND) 0/1000mm, Mark Gap Dist 5.0mm
  - SELECTION 방법: by Digitize / by Window boundary

## 2. 3D 모델 기반 설치도 생성 자동화 (Confirmed)
1) 모델링에서 Area Volume을 지정하고 XY/YZ/XZ 단면과 보는 방향을 지정하면, 지정 Area 안의 모델만 해당 View로 추출 (예: YZ 단면을 X축 방향으로 바라본 View)
2) 장비 Number, Name, 위치 Dimension이 표기된 도면 추출
- 구역별 Dimension 기준이 다름: 선실 내부는 Panel에서 장비, 장비와 장비 간격 / Outside는 Steel Bulkhead, Deck, Stiffener 기준점에서 의장품 설치 위치
- 장비·배관·Duct 등 Item과 상관없이 추출 가능해야 함
- 배관 Side View 예: 배관 Line Number와 설치 정보(Dimension) 표기, Dimension은 **가로·세로 모두** 필요 (B-DECK A/B 30700, A-DECK A/B 27700 표기)

## 3. 3D 설치도면 Auto. Dimension_R1 (Confirmed)
- 3D Model의 설치에 필요한 치수(설치 위치)가 Plan, Section, Elevation View에 자동으로 표기 (예: ACC. UPP DECK PLAN 31050A/B SCALE 1/30, SECTION/ELEVATION 다수)

## 4. 관련 Fit/Gap (MD/DEEP_INDEX/CATIA_PIPING_UC_FITGAP.md)
- OUT-217 DUCT Installation Drawing Utility (Partial 3 / Gap 1), OUT-045 PIPE ISO Drawing — 같은 Annotation 계열 기능
