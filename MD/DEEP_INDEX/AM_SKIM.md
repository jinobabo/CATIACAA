# AM SKIM (Skim Data) — Deep Index

```text
Source File: Source/KR20150019079A.pdf
Source Type: 한국 공개특허공보 (A) 10-2015-0019079, 공개 2015-02-25, 출원 2013-08-12
Applicant: 대우조선해양(현 한화오션)
Title: 선체의 스티프너 부재 형상화 시스템 및 그 형상화 방법 (청구항 11)
Scan Status: UPDATED (전문 9p, 도면 2개 확인 / 2026-11-10 사용자 확인: SKIM = Scheme)
Scan Date: 2026-11-10
Topics: SKIM, Stiffener, Panel, Tribon/AM Hull, 부재정보, Striping 절단
Keywords: skim data, panel data, stiffener modeling module, trace면, bevel, ASCII, XML, parser
```

## 1. 결론 (Confirmed)
- 이 특허에는 **SKIM 파일의 내부 구조(레코드/필드/포맷)가 기술되어 있지 않음**.
- SKIM은 "스킴 데이터(skim data)"로만 등장: **스티프너 모델링 모듈이 선체모델(hull model)로부터 판넬 데이터(panel data)와 함께 생성하는 입력 데이터** ([0024], 청구항 1).
- 선체모델은 Tribon 같은 조선 전용 CAD에 저장 후 부재화됨 ([0027]).

## 2. 데이터 흐름 (Confirmed, 도 1·2)
| Step | 구성 | 입력 | 출력 / 형식 |
|---|---|---|---|
| S100 | 데이터 생성부(100) | Hull model (Tribon/AM) | **Skim data + Panel data** |
| S200 / S250 | 데이터 검증부(200) / 데이터 수정부(700) | Skim + Panel | 이상 시 Skim/Panel 수정 후 재생성 |
| S300 | 부재정보 생성부(300) | Skim + Panel | 부재정보 → **ASCII 파일** (어셈블리명·위치번호·무게 중 1개 이상) |
| S400 / S450 | 부재정보 검증부(400) / 수정부(800) | 부재정보 | 이상 시 **Parser**로 분석·수정 → **XML 파일** |
| S500 | 스티프너 부재 형상 추출부(500) | 검증된 부재정보 | 스티프너 형상 (편집 후 추출) |
| S600 | 스트리핑 절단 데이터 생성부(600) | 스티프너 형상 | Striping 절단 데이터 |

## 3. 배경 (Confirmed, [0002]~[0003])
- Plate–Stiffener 용접면 = Trace면. Trace면에 Bevel을 주는 스티프너 모델 시스템이 없어, 판넬로 모델링 방식을 바꿔 스티프너 형상을 작도 → 실수·작업시수·현장 재작업 유발.
- 평판(planar)과 곡외판(curved)은 서로 다른 모듈로 부재정보 생성 ([0027]).

## 4. 해석 (Derived / Estimate)
- Derived: Skim data는 Panel data와 짝을 이루는 **스티프너 단위 기하/정의 데이터**로 보임 (스티프너 모델링 모듈 출력, 부재정보 생성 입력).
- Estimate: Bevel·Trace 정보 처리 목적상 Skim data에 스티프너 Trace 라인·단면(Profile)·Bevel 관련 값이 포함될 가능성. **특허 근거 없음 — 실제 파일 샘플로 확인 필요.**

## 5. 추가 확인 필요
- 실제 SKIM 파일 샘플(확장자, 텍스트/바이너리), HWO 생성 방법(AM 내 프로그램/매크로명)
- 부재정보 ASCII 파일과 XML 파일 샘플

## 6. UPDATE 2026-11-10 — SKIM = Hull Scheme (사용자 확인)
- Confirmed(사용자): 특허의 "스킴 데이터"는 AM(Tribon) Planar Hull의 **Scheme 파일**.
- Confirmed(AVEVA Hull Modelling Design Language 문서): Scheme = Hull Modelling 입력 언어(텍스트). 하나의 Panel domain이 한 개 이상의 Panel을 생성하며, Component statement가 Panel의 각 부분을 생성.
- Scheme 문장 체계 (문서 목차 기준):
  | 구분 | Statement |
  |---|---|
  | 식별/패널 | Identifier, PANEL, ONLY |
  | 외곽 | BOUNDARY (BOU, 반시계 방향, 최대 12개 경계, 예 `BOU, FR105/'TANKTOP'/'BULKH';`) |
  | 판 | SEAM, PLATE |
  | 개구/절결 | NOTCH, HOLE, CUTOUT |
  | 형강 | STIFFENER (일반 / Connection / Curved), FLANGE, BRACKET, PILLAR 등 |
  | 기타 | Marking line, Curve, Point |
- STIFFENER 주요 인자: `<profile>`, symmetry, SBP, `SID=`(방향), `MSIDE=`, pos_no, `TAG=`, AS2~AS4(어셈블리), excess(여장). Bevel side(-1/+1)도 Scheme에서 지정 가능.
- AM DB 대응(E3D Hull Planar): HPANEL 하위 HPANBO(Boundary), HPLATE, HSEAM, HSTIFF, HFLANG, HBRCKT, HHOLE, HNOTCH, HCTOUT, HPILLR, HDOPLA 등; HSTIFF 하위 HPREND/HPRCUT/HPRHOL/HPRNOT.
- Derived: Scheme = 위치·형상의 **설계 의도(참조 기반)**, Panel data = 부재화 결과. 특허 S100은 Scheme + Panel data 추출.
- 3DEXPERIENCE Migration 관점(Derived): Scheme은 참조(Frame/Deck/Panel 이름) 기반이라 좌표 Geometry가 아님 → SFD 재생성 시 Reference 해석(Grid/Frame 시스템, 인접 Panel) 필요.
- 추가 확인 필요: HWO 실제 Scheme 샘플(확장자, 헤더, 문장 순서, 사내 확장 문법).

## 7. UPDATE 2026-11-10 — DATAL 선체 미지원 (사용자 확인)
- Confirmed(사용자): AM DATAL은 선체(Hull)를 지원하지 않음 → 선체/의장 Migration 파이프라인 분리.
- 선체: STEP(형상) + Scheme(의도·속성) + Curved Hull 입력 + AM Hull Profile/Plate 표준(DATAL 대체 소스 필요) [+ Hull XML 확인]
- 의장(철의장 등): DATAL(설계 요소·카탈로그·Spec) + RVM/ATT(검증) [+ STEP 형상 필요 시]
- 결합: 공통 Ship Reference(Frame/Grid)·명명 규칙, 선체 선 Import 후 의장 연결(Support·철의장 부착 참조)
