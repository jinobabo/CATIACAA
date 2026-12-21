---
Source File: Claude\Source\의장\SIL\Req from HWO\의장\ (선실 요구사항 PDF 12건)
Source Type: HWO 요구사항 PDF
Scan Status: DEEP_INDEXED (텍스트 요지, 이미지는 미분석)
Scan Date: 2026-10-27
Topics: 선실(Accommodation) 요구사항 요지 — Fit/Gap 미작성 12건
Keywords: OUT-078, 110, 112, 113, 114, 115, 117, 118, 121, 123, 126, 127, Accommodation Demo
---

# 선실 요구사항 요지 (Fit/Gap 미작성 12건) — Confirmed (원문 텍스트 기준)

기존 Fit/Gap 8건(OUT-109, 111, 116, 119, 120, 122, 124, 125)은 `MD/DEEP_INDEX/CATIA_ACCOM_UC_FITGAP.md` 참조.

| UC | 원문 PDF | 쪽 | 요지 |
|---|---|---|---|
| OUT-078 | 선실 Component Library 구축.pdf | 1 | 목의장품 2,584개 / Wheelhouse Window·Ceiling 등 79개 / Wall Panel·Insulation 등 177개 Library 구축 |
| OUT-110 | Longi 및 Frame Ruler.pdf | 1 | Frame 번호 범위(예 #26~46)·간격(800), Longi 범위(L17~L-17)·간격(850) 지정 배치, 5배수 번호 표기, 특정 구간 간격 수정(L1~L-1 = 900) |
| OUT-112 | Color Scheme.pdf | 3 | Material 관리 Tool(Item별 적용 가능 Material, 썸네일, Maker·제품번호), 단일/다중/Hierarchy 적용, Cabin Class·Space별 Color Scheme 도면(Captain/Senior/Sanitary/Sundry) |
| OUT-113 | Accom. Model ↔ Symbol Exchange.pdf | 1 | Library에 모델+Symbol 동시 구축, 도면에서 Wireline ↔ Symbol 양방향·다수 동시 변환, Top/Side 등 여러 View |
| OUT-114 | Accom. Label 및 Hatching Insert.pdf | 7 | Label(Width/Length), Deck Covering Symbol, Wall Mark Symbol, 선실 Hatching Pattern, Seam Line, Wall Insulation Hatching(In/Out) |
| OUT-115 | Radar mast 모델링 및 제작도면 생성을 자동화.pdf | 1 | Frame/Longi 간격·Mast Body 높이(7000/7500/8000H)·Support 위치(800x3 …) 입력, 거주구 Block 진동 값·방향 → Point별 전달 진동 확인, 방진검토 도면 |
| OUT-117 | 선실 Equipment Library(Door, Window, Furniture) 및 배치.pdf | 2 | Auto Naming, 배치 좌표계, 3D 썸네일(회전), Symbol 동시 확인(배치 후 Hide), Group→Category→Type 구조, 관리자 추가/삭제 |
| OUT-118 | Wheelhouse Bulkhead & Window 모델링.pdf | 2 | Steel Wall 지정 → Wall별 Inclined 각도(예 선수·Side 15°, 선미 수직)·Height, Inclined 후 Merge, 한 Plate의 Window 동시 생성(수량·높이·Size·Gap), Auto Naming, Front View(세운 정면) 출력 |
| OUT-121 | Room Name 및 Number 모델링.pdf | 1 | 1-Layer(Class)·2-Layer(Room Name)·3-Layer(Room No.), 다음 번호 자동 Key-In(202 → 203), 도면 변환 동일 표현 |
| OUT-123 | Door Parametric 모델링.pdf | 1 | Fire Class별 Template(A-60, A-0, B-15, Weather Hollow, Steel), Opening 폭·높이 → Blade 자동, Hull Opening 정보로 구조 Hole(관리자 값 변경), Hinge L/R, Sill Camber(양쪽 높이) |
| OUT-126 | 선실 Steel Wall 모델링.pdf | 6 | Ship Grid(Frame·Longi·Height From/To), Steel/Swage Wall, 생성 방향 L/R·Fwd/Aft, At Frame/Half Space, 부재 Un-Equal Angle(125x75x7, 150x90x9, 200x90x10) |
| OUT-127 | Wheelhouse Visibility Line 생성·Blind Sector 산출.pdf | 1 | 기준 위치(높이 포함)·각도(정면 양방향 60°) 지정, 구조물로 가려지는 Blind Sector 산출, Plan·Section 도면 표기, 모델 안에서 검증(별도 Simulation 대체 불가) |

## 산출물 이력
- 2026-10-27: `OUTPUT/DEMO/HWO_Accommodation_Integrated_Demo_v01.html` — 선실 20건 통합 3D/2D 데모 (치수·Rule·자재·Maker는 데모 가정값, Assumption)
