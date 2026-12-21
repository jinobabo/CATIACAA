---
Source File: Source/CATIA/Program/Korean/SfdUserMap/sfd-c-ad-DrawingProduction-{Stiffener,Seam,Slot,Connection,GVS,AnnotationText}.htm ; SdwUserMap/sdw-c-{StructuralObjectRepresentation2D,StructuralViews,PlacementStrategies,AnnotationRules,SuccessCondition-NoOverlap}.htm, sdw-t-AnnotationRules-Create.htm
Source Type: CATIA R2026x User Assistance (HTML)
Scan Status: KEY_INDEXED (구조 도면 자동화 관련 부분)
Scan Date: 2026-11-12
Topics: Structure Drawing, Generative View Style(GVS), Graphic Replacement, Structural/Logical View, Annotation Rule, Placement Strategy, No Overlap
Keywords: ExtremitySymbol, ExtremitySymbolByEndCutType, MaterialExtrusionSymbol, TickMarkSymbol, FlangeOrientationSymbol, SeamSymbol, SlotContour, AnnotationTextStyle, ATS_Attribute, NearSide, FarSide, Drawing Symbol Structure Catalog, No Overlap
Used by: OUTPUT/DEMO/HWO_AM_Hull_Scheme_to_SFD_Demo_v12~v17 (구조 도면) CAA 가능성 검토
---
# CATIA 구조 도면 (SFD/SDD) — OOTB 표현 규칙 인덱스

## 1. GVS (Generative View Style XML, 관리자) — StructureObjects 아래 [Confirmed]
- Stiffener: ViewType TopView / SideView / EndView / AnyView 별 ResultType, NearSide / FarSide / AcrossSide (선 종류·굵기·색), AnnotationTextStyle
- **ExtremitySymbol**: Draw=Yes → 보강재 양끝 화살표(끝은 trace 대신 laid edge), MinimumLengthRatio(기본 45%), ReferenceScale, ChapterName, DefaultExtremitySymbol
- **ExtremitySymbolByEndCutType**: Snipe / Weld / Trim 3종만 별도 기호
- **MaterialExtrusionSymbol** (두께·throw 방향): Mode 1 Tick mark(true width) / 2 Throw orientation symbol / 3 둘 다, SymbolLocation 1 시작 / 2 가운데 / 3 끝, SymbolName(Drawing Symbol Structure Catalog), TickMarkSymbol 길이(기본 5 mm)
- FlangeOrientationSymbol (Top: 끝에 기호 / Side: 플랜지 offset 표시)
- Plate: SeamSymbol (Chapter Seam, Default_Seam_Symbol, Orientation normal/invert, MinimumDistance 100, Density 1/m), SlotContour(슬롯·칼라 윤곽)
- UserConnection: ConnectionDetail 심볼
- AnnotationTextStyle: Draw, ATS_AutoPosition(지시선), ATS_CharacterOffset, ATS_Attribute(속성명 콤마 구분, 사용자 속성 포함)
- 기호 모양은 **Drawing Symbol Structure Catalog**의 chapter/symbol로 회사가 정의

## 2. Structural View (Multi-Discipline Drafting) [Confirmed]
- 평면 + 공간 Box로 Primary(뷰 평면과 평행 패널) / Secondary(교차 객체) / Isolated 자동 판정, 각도 공차
- 결과 유형: Symbolic / Projection / Cut by Primary / Cut by View Plane, SFD는 단선 · SDD는 몰드 면 기준·두꺼운 판은 이중선
- 보강재 Side view: Near/Far side 선 표현은 GVS 설정을 따름
- 용도: Classification drawing, Structural assembly drawing, Panel drawing

## 3. Annotation Rule + Placement Strategy [Confirmed]
- View Update Rule 안에 Annotation Rule (EKL 조건), 뷰 갱신 때 자동 생성, 수동 이동 위치 유지
- 기본 위치: SddPlate = 판 가운데·수평, SddStiffener = 가운데·보강재 따라, SddPanel = 없음
- 전략: Component Center / Outside View / Along Item / On Item / Along Segment / Component CoG + Recovery
- **No Overlap 조건: 주변 "생성 형상"과의 겹침만 계산, 다른 주석·순수 2D 요소는 무시** (허용 비율 %)

## 4. HWO 데모 기능 대응 [Derived]
- OOTB 설정으로: 양끝 화살표, 앞/뒷면 실선·파선, 두께 방향 기호, Seam ▷, Slot 윤곽, 두께·재질 표기, 기준선(GVS ReferencePlaneSystem)
- CAA 필요: CON 코드별 끝 기호(OOTB는 Snipe/Weld/Trim만), "EXCEPT AS SHOWN" 다수값 판정, 하단 연속 치수, 주석끼리 겹침 금지(OOTB No Overlap은 주석끼리 미검사), 범례
