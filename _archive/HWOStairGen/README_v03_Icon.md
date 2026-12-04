# HWOStairGen CAA v03 — 툴바 아이콘 추가 (2026-12-04)

v02_SDD와 코드는 같고, **아이콘 리소스만 추가**한 버전입니다.

## 원인
- v01/v02에는 Command Header의 **CATRsc 파일과 아이콘 PNG가 없었습니다**.
- 그래서 Action Bar에 `Steel Stair` / `Steel Stair SDD` 아이콘이 표시되지 않았습니다.

## 근거
CAA 문서 `English/CAAAfrApplicationFrame/CAAAfrTaStdCommandHeader.htm` [C]
- Header 리소스 파일은 2개입니다. 파일 이름 = `MacDeclareHeader`로 선언한 Header 이름(`HWOStairHeader`).
  - `.CATNls`: 제목·도움말 (이미 있음)
  - `.CATRsc`: 아이콘 등 (**누락되어 있었음**)
- 키 형식: `<Header>.<HeaderID>.Icon.Normal = "<아이콘 파일명(확장자 없이)>";`
- 아이콘 파일: **32x32 PNG**, 위치 `CNext/resources/graphic/icons/normal/`
- Grayed / Pressed / Focused 아이콘은 Normal에서 자동으로 만들어집니다.

## 추가 파일
```
caa/HWOStairGen.edu/CNext/resources/msgcatalog/HWOStairHeader.CATRsc
caa/HWOStairGen.edu/CNext/resources/graphic/icons/normal/I_HWOStair.png      (SFD용, 32x32)
caa/HWOStairGen.edu/CNext/resources/graphic/icons/normal/I_HWOStairSdd.png   (SDD용, 빨간 S 표시, 32x32)
```

## 적용 방법
1. 기존 RADE 작업공간의 `HWOStairGen.edu`에 위 3개 파일을 같은 경로로 복사합니다. 코드는 바뀌지 않았으므로 재컴파일은 필요 없습니다.
2. 리소스를 runtime view에 다시 복사합니다. RADE에서 `mkCreateRuntimeView`(또는 `mkrtv`)를 다시 실행합니다.
   - 확인: `<RuntimeView>\resources\msgcatalog\HWOStairHeader.CATRsc`, `<RuntimeView>\resources\graphic\icons\normal\I_HWOStair*.png`가 생겼는지 봅니다.
3. CATIA를 다시 시작합니다.

## 그래도 안 보이면
- 툴바 자체가 안 보임: Add-in이 로드되지 않은 것입니다. 아이콘 문제가 아니므로 dictionary(`HWOStairGen.edu.dico`)와 `libHWOStairCAA` 로드 여부를 확인하세요.
- 툴바는 보이는데 아이콘 자리가 비어 있음: 파일 이름(대소문자 포함)과 `CATRsc` 값이 같은지, 파일이 runtime view에 복사됐는지 확인하세요.
- 회사 표준 아이콘이 있으면 같은 이름의 32x32 PNG로 교체하면 됩니다.
