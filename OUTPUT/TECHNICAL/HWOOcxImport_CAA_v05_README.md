# HWO OCX Import CAA v05 — 판 안 구멍을 SFD Opening으로 (2026-12-08)

## 1. 왜 바꿨나 (v04 CATIA 실행 결과, Confirmed)
- v04: 판 외곽 스케치 안에 구멍 윤곽을 함께 넣음 → 구멍 있는 판 158개 **전부** `PlatesMngt::Run` 실패 → 안전장치로 구멍 없이 재생성 (판 안 구멍 513개 미반영)
- 가장자리 노치 32개(판 44곳)는 판 외곽선 자체를 자른 것이라 정상 반영
- 결론: SFD Panel 경계는 바깥 윤곽 하나만 받음

## 2. v05 방식 (근거: `C:\Claude\Source\win_b64.doc` R2026x CAA 레퍼런스, CATStrUseItf)
1. Panel = 바깥 윤곽(노치 포함) 스케치 1개 — v02.1~v04에서 성공한 경로 그대로
2. 판 안 구멍마다 같은 지지 평면에 닫힌 스케치 `<판이름>_O01…` 생성
3. `CATIStrUseOpeningMngt::AddOpening(opening, mode)` — SFD Panel이 구현하는 인터페이스
   - 1차 모드 `catStrOpeningOutputProfile`: `CATIStrUseOpeningOutputProfile` SetOutputProfile(스케치) · SetDirection(지지 평면) · SetLimitMode(Through)
   - 실패 시 `catStrOpening3DObject`: `CATIStrUseOpening3DObject::SetIntersectingElement(스케치)` 
   - 공통: `CATIStrUseOpeningExtrusionMngt::SetExtrusionMode(Normal)` (몰드면 수직)
   - 실패한 Opening은 `RemoveOpening`으로 지우고 스케치도 되돌림 → 판은 그대로 남음
4. 처음 성공한 모드를 나머지 구멍에 계속 사용
5. 트리에 SFD Opening 객체가 생김 (Panel의 Opening 세트). 기본은 보강재를 끊지 않는 세트

## 3. 결과 확인
- 완료 메시지: `SFD Opening: 성공 n · 실패 m · 가장자리 노치 32`
- 결과 CSV 새 열: `openings_created`, `notches`. 실패하면 WARN 메시지에 실패 단계와 개수
  (예: `Opening 7/7개 실패: OutputProfile: SetDirection(support) x7`)

## 4. 빌드 / 시험
1. CATIA 종료 → `Build_HWOOcxImport_v05.bat` → 로그 끝 `[OK] HWOOcxCAA.dll`
2. `Run_CATIA_HWO_R2026x_OCX.bat` → 3D Part → OCX → SFD Plates
3. 1차: 이름 포함 `A_DK8600` (구멍 4개), "곡판 포함" 체크 해제
4. 성공하면 전체 실행

## 5. 미확인 (Assumption)
- 레퍼런스에 순서/필수 호출을 보여주는 Use Case가 없어 호출 순서는 추정: AddOpening → 윤곽/방향 설정 → Update
- SetDirection에 평면을 넘김 (문서: "It can be a line or a plane")
- 컴파일은 RADE 빌드에서 처음 확인 (새 헤더 7개: CATIStrUseOpeningMngt.h 등, 모듈 CATStrUseItf — 기존 링크 CATStrUseItfCPP와 같은 프레임워크)
