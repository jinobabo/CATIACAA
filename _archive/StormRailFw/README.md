# StormRailFw — OUT-120 Storm Rail 모델링 (ER180829) CAA 프레임워크

3DEXPERIENCE Platform R2026x용 CAA C++ 프레임워크 초안입니다. HWO 원문(Storm rail 모델링.pdf, 2p)의 흐름을 구현합니다.

1. From / To 지정
2. Bottom 기준 높이와 Bracket 간격을 지정하고, 간격을 근사값으로 균등 배분 (양 끝단 End Point)
3. 간섭 Item 지정: 이격값을 포함해 Cutting하고, 잘라낸 길이만큼 반대 면에 생성
4. 1-Piece 최대 6m: 넘으면 등분 (예: 8m → 4m × 2)
5. Deck별 물량 Report: DECK / LENGTH / 수량 / LEFT · CENTER · RIGHT BRACKET

## 구조

```
StormRailFw/
├─ IdentityCard/IdentityCard.h          선행 Framework   [API 확인]
├─ PrivateInterfaces/                   Framework 내부 공용 헤더
│  ├─ StormRailTypes.h                  Params, Obstacle, Piece, Result, ReportRow
│  ├─ StormRailAlgo.h                   계산 함수 선언 (ExportedByStormRailCore)
│  └─ StormRailCore.h                   Export 매크로
├─ StormRailCore.m/                     ★ CAA 비의존 순수 C++ — 계산 전부
│  └─ src/StormRailAlgo.cpp
├─ StormRailCmd.m/                      CAA 층
│  ├─ StormRailCmd     (CATStateCommand) 선택 순서 · OK 시 계산/생성
│  ├─ StormRailDlg     (CATDlgDialog)    생성 조건 · 선택 상태 · 작업 이력
│  ├─ StormRailModeler                   ★ 플랫폼 API 호출을 이 파일에만 모음
│  ├─ StormRailSession                   Session 결과 누적 · TSV Report
│  └─ StormRailAddin                     Toolbar 등록
├─ CNext/code/dictionary/StormRailFw.dico
├─ CNext/resources/msgcatalog/*.CATNls  화면 문자열(한글)
└─ test/test_core.cpp                   Core 단위 테스트 (g++ 로 실행 가능)
```

## 확인 상태

| 영역 | 상태 |
|---|---|
| StormRailCore (계산) | g++ 컴파일, 단위 테스트 6개 통과 (원문 예시 포함) |
| StormRailCmd (CAA) | CAA SDK 없이 Mock 헤더로 C++ 문법만 확인함. **CAA RADE 빌드와 실행은 하지 않음** |

## [API 확인] 목록 — 빌드 전에 R2026x CAA Encyclopedia로 맞춰야 할 부분

| # | 위치 | 확인할 내용 |
|---|---|---|
| 1 | IdentityCard, Imakefile.mk | Framework와 모듈 이름: MecModUseItf, SpaceAnalysisInterfaces 등이 R2026x에서 유효한지 |
| 2 | StormRailModeler::GetPoint / GetPlane | `CATIMeasurablePoint` / `CATIMeasurablePlane`이 3DEXPERIENCE에서도 쓰이는지. 아니라면 `CATIMmiUseGeometricalElement` + CGM 경로로 교체 |
| 3 | StormRailModeler::ApplyContext | Product Instance 위치 행렬을 누적해 World 좌표로 바꾸는 방법 |
| 4 | StormRailModeler::GetBox | `GetBodyResult` 시그니처, Product 단위 간섭 Item의 외형 Box를 얻는 방법 |
| 5 | StormRailCmd::NewPicker | `AddElementType` 선택 Filter 타입 이름 (Point, 평면 Face, 간섭 Item) |
| 6 | **StormRailModeler::CreatePiece** | **Engineering Template 인스턴스화 API (현재 E_NOTIMPL)** — 실제 형상 생성 |
| 7 | StormRailAddin, .dico | 붙일 Workbench의 Addin Interface 이름 |
| 8 | StormRailDlg::GetDeck | CATDlgCombo Entry에 직접 입력한 값 읽기 |

## 형상 생성 방식 (CreatePiece)

- **A (권장): Engineering Template "StormRail_Piece"**
  - 파라미터: Length, EndOffset, Pitch, BracketCount, BracketDir
  - Bracket 형상(원문 도면: 4-Ø4.1 Hole, Counter Sunk)과 Rail 단면은 Template 안에 만들어 둡니다. CAA는 위치와 파라미터만 넘기므로, 형상을 바꿀 때 코드를 고칠 필요가 없습니다.
- **B: CGM으로 Tube · Bracket Body를 직접 만들어 Datum으로 삽입**
  - 파라미터 연관성이 없어서 수정하려면 다시 생성해야 합니다.

## 가정

- From 점은 Bottom(Deck 상면) 위에 찍는다고 보고, 높이를 From 점 Z 기준으로 계산합니다(StormRailCmd::OnOk). 원문의 "Bottom Point 또는 면 지정"을 별도 선택으로 받으려면 State를 하나 추가합니다.
- Rail Ø42.7, 벽면 ~ Rail 축 거리 80 mm, 300 mm 미만의 잔여 구간은 생성 생략합니다.
- 12m를 넘는 Rail은 6m 이하가 될 때까지 등분합니다. 원문에는 "절반으로 분배" 예시만 있습니다.

## 다음 단계

1. 위 [API 확인] 8건 정리 → mkmk 빌드
2. "StormRail_Piece" Engineering Template 구축 → CreatePiece 구현
3. 생성된 Piece 속성(Deck, Length, BracketCount)을 읽어 저장된 모델 기준으로 Report를 다시 추출
4. 같은 로직을 EKL Action으로 만드는 대안 검토 (빌드 · 배포 부담이 적음)

## Core 테스트

```
cd test
g++ -std=c++17 -I../PrivateInterfaces test_core.cpp ../StormRailCore.m/src/StormRailAlgo.cpp -o test_core
./test_core
```
