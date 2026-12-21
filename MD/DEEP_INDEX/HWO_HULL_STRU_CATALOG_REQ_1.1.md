```text
Source File: Source/의장/SIL/Req from HWO/구조/구조_공통_1.1.Material 정의 기능 제공 및 환경 구축.pptx (3 slides)
             + Source/CATIA/Program/Korean/SfdUserMap/ (sfd-m-ad-Section-sb, sfd-c-ad-Section-Parameters, sfd-c-ad-Section-NameConvention,
               sfd-t-ad-Section-Create/SketchProfile/DefineAnchorPoints/ParametricSection/GenericSection/GenerateSection,
               sfd-c-ui-DB-TableBrowserMaterial, sfd-c-ui-DialogBox-Materialtab, sfd-c-DataSetup, sfd-t-StructureResources-Manipulate,
               sfd-t-Slot-CompositeProfile)
Source Type: HWO 요구 PPT + 3DEXPERIENCE R2026x Korean User Assistance (HTML)
Scan Status: DEEP_INDEXED (요구 1.1 전체 / 매뉴얼은 Section·Material 관리 페이지만)
Scan Date: 2026-11-11
Topics: 선체 구조 카탈로그, Grade(재질), Profile Type(단면), Built-up, Structure Section, Material Table, Data Setup
Keywords: Grade Catalog, AM Quality, Type code 10~74, Built-up, Web/Faces, Section Standard, Generic Section, Design Table,
          Components Family, Resolved Section, Parametric Section, ProfileType, D/Bf/Tw/Tf, vxm, WallThickness, Section Key,
          Convert Stiffener, Composite Profile, Material Table, Preference
Used by: OUTPUT/MAPPING/HWO_Hull_Structure_Catalog_CATIA_Mapping_v01.xlsx
Cloud copy: 분석 후 삭제 (21장)
```

# 구조_공통_1.1 선체 구조 카탈로그 요구 + CATIA Section/Material 관리 (재스캔 방지 캐시)

## 1. HWO 요구 (Confirmed)
- p1 **Grade Catalog 구축**: 비중 및 구조 계산에 필요한 속성 정의. 당사 재질과 물성치를 정의할 수 있어야 함.
  - 그림 = AM 속성창 Quality 드롭다운. 보이는 값(일부, 스크롤 중간): A, A27, A27S, A27Z, A32, A32S, AH32Z, A36, A36S, A36Z, A40, A40S, A40Z, B, B27, B27S, B27Z, B32, B32S, B32Z, B36, B36S, B36Z, B40, B40S, B40Z, D, D27, D27S, D27Z (30개). 물성 수치 없음.
  - 같은 창 필드: Quality, Pos. number, Pos. number SB, Destination, Surface treat., Raw plate name, GPS1, GPS3, FRP, Colour, Comment, Functional.
- p2 **Profile Type Catalog 구축** (AM Type code 표, Type code / Description / Shape symbol / Parameters):
  - 10 Flat bar (a×s) · 20/21/23 Bulb BE (a×s) · 30 L equal (a×b×s) · 31 L unequal (a×b×s×t) · 33 Unequal angle welded from 10+31 (a×b×s×t×c×u)
  - 35/36 Angle welded from 10 (a×b×s×t×c) · 37/38 (a×b×s×t) · 40 T-bar (a×b×s×t) · 43 T welded from 10 (a×b×s×t)
  - 50 U (a) · 51 I · 52 IPE · 53 HE-A · 54 HE-B · 55 HE-M (a) · 56 Z (a×b×s×t)
  - 60 Round Ø (a) · 61 Half-round · 62 Half-oval HR (a×s) · 63 Square 4K (a) · 64 Hex 6K (a) · 65 Oct 8K (a)
  - 70/71/72 Tube seamless/welded/cast Ror (a×s) · 73 Square tube RHS (a×s) · 74 Rect tube RHS (a×b×s; 그림 높이 표기 t와 불일치)
- p3 **Built-up Type**: Manufacturing part가 **Web와 Faces로 분리**되어 정보가 추출되어야 함.
  - T-Type (web 500×11, flange 150×15), L2-Type (동일 + 15 오프셋 표기), L3-Type (동일, web이 flange 끝), H, C, 2/3 H, ½ H, ½ C (치수 없음).

## 2. CATIA R2026x (Confirmed, SfdUserMap)
- Section Reference: Add > Content > Structure > Structure Section. Properties의 **Section Standard** 문자열 = material-section·endcut·slot 테이블의 section standard 열과 일치해야 함.
- 절차: 스케치(xy 평면, V벡터 → MoldedFlange1) → Anchor Point → Simplified Representation → Section 파라미터 → Section Key → Design Table.
- 권장 파라미터: D, Bf, Tf, Tw, A, CatalogName, ProfileType. 해석용: + vxm, WallThickness. 비대칭: Tf_/Bf_Upper·Lower.
- ProfileType 표 (해석 Beam profile): Tee(WT*)·Beam(W*,S*,M*)·RectangularBar(FL*)·Angle(L*)·Bulb(HP*)·Pipe(PIPE*)·RectangularHollow(RECT*,SQUA*)·Channel. ProfileType은 제조 목적에도 사용.
- Convert Stiffener 파라미터: Web_Thickness·Web_Height·Web_Material(필수), Flange_Thickness/Height/Material, Flange_FlatBar_Section/SectionShape/SectionSize, Flange_Anchor_Point(_Offset), Flange_Web_Angle → stiffener를 panel + flat bar로 변환.
- Section Key 0~25 (Start, End, MoldedFlange1/2, Flange1Toe±, WebInner± …, Outer, Inner, WebInner). Simplified에는 MoldedFlange1/2, Outer, WebInner만. 스케치 선 Feature Name에 (키번호) 부여.
- Generic Section = Section + Excel Design Table(DB 저장, 동일 이름 열 자동 연결). Resolved Sections = Components Family(Generic Model+Table) → Generic Model 성숙도 SHARED → Resolve Items (Standard Naming).
- Parametric Section(대안) = TemplateParameters\Section Size + SectionParameters + 구성 Rule(EKL, LocateInColumn) + User Feature.
- Material: Material & Orientation 탭 — Material, Thickness, Section(Standard/Shape/Size), Show Preferred List Only. Material Table이 Data Setup(Structure Resources)에 있어야 Table Browser 사용. 열: Material, Object(두께/Section), Section Standard, Section Shape, Section Size, Applicable, Preference.
- Composite Profile Slot: Web Element(panel) + Flange Element(panel 또는 free-edge stiffener), Section 선택은 material-section table 필요. Composite 이동 시 slot 갱신 안 됨.
- Structure Resources Manager(Operation): Data Setup 리소스 로드/언로드.

## 3. 판정 (Derived)
- Grade → Core Material + Material Table: Fit (물성값·Material 생성 앱은 미확인).
- 표준 단면(FB·L·T·U·I·HE·Pipe·RHS·Square) → Generic Section + DT: Fit. Bulb/U/I/HE는 규격 치수표 필요.
- Z·Round·Half-round/oval·Hex·Oct → User Section: Partial (해석 ProfileType 없음).
- Built-up Web/Face 분리 → ①Convert Stiffener ②Composite Profile ③Section Key 기반 CAA 추출: Partial, 실기 검증 필요.

## 4. 미확인 (다음 Deep Index 후보)
- Data Setup 'Resource Sets and Available Resources' (Material Table·Resources Catalog 정확한 Resource 이름/양식).
- Core Material 생성·물성 입력 앱 절차.
- 같은 폴더 1.2~1.10 (Hole/Notch, Cutout/Clip, Endcut, Bracket, Bevel, Bending, 선각화 의장품, 도면 FORM, Symbol) — 미스캔.
