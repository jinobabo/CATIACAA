```text
Source File: Source/01.의장SpecCata/{equi-mm, acco, elec, pipe, 경량모델} (목록) + DATAL 샘플 29개 (acco 설비 14 / acco 목의 5 / elec STRU 10)
Scan Status: KEY_INDEXED (목록) + PARTIALLY_INDEXED (DATAL 샘플)
Scan Date: 2026-11-10
Topics: 장비·HVAC·전장·Accommodation 의 3DEXPERIENCE 재생성 소스 가능성
Cloud copy: 분석 후 삭제 (21장)
```

# 장비·HVAC·전장·Accommodation 소스 인벤토리

## 1. 폴더별 보유 형식 [C] (목록은 2,000개 상한으로 일부 잘림)
| 폴더 | DATAL | REV | STP | 기타 |
|---|---|---|---|---|
| equi-mm/일반장비 | 없음 | 70 | 70 | 철의장-일반장비.xlsx |
| acco/equi (선실목의전체 201 · 선실목의표준 66 · 설비장비 75 · 일반장비 17) | 없음 | 359 | 359 | xlsx 3 |
| acco/outf/설비 | 299+ (FVSS/FVDS/PA/PV/EJFB) | 613 | 168 | |
| acco/outf/목의 | 22 (AROOM2xx, AH-00x) | 74 | 63 | |
| acco/hull | 없음 | 5 | 5 | |
| elec/STRU | 260 (EJEW/EJFB/EJCK/EJEL/EJEM/EJEC, CARLING) | 1,504 | 220 | |
| elec/equi (장비-전체, 장비-표준) | 없음 | 있음 | 있음 | 전장-장비.xlsx |
| 경량모델 | | 5485-142_BLK.rev 90 MB | | |
- HVAC 덕트(Duct)·전장 Cable tray/Raceway 설계 DATAL 폴더는 Source에 없음.

## 2. DATAL 샘플 구조 [C]
- acco/outf/설비 (14 샘플): STRUCTURE→FRMWORK→SCTN·PANEL·FIXING(U-bolt·ETFB 등), PVOLUME → 철의장과 같은 구조 요소 (덕트·배관 Support/Seat 성격 [E]).
- elec/STRU (10 샘플): SCTN 99, GENSEC 12(SPINE·CURVE), PANEL 7, FIXING 59, TMPLATE 38 → 철의장과 같은 구조 (전장 장비 Seat·지지대).
- acco/outf/목의 (5 샘플): WALL 26 / STWALL 28 (SPRE SPRFILE /Variable_thk_wall, POSS/POSE, DESP 두께·높이, JUSL), SUBSTRUCTURE→PANEL 32 (PAVERT 3,699), STWALL→FITTING 71 (FUNC '…^Un-Equal Angle^100x75x7^1' = 벽 보강재), TMPLATE→DRAWING (2D 심볼). 선실 벽·패널 요소.

## 3. 판정 [D]
- 전장 Seat·지지대, 설비(덕트/배관 Support) 구조: 철의장 변환기로 재생성 가능 (같은 요소 체계).
- 장비(equi-mm, acco/equi, elec/equi): DATAL 없음 → STP(B-Rep)로 Import, REV/ATT는 이름·위치·계층 매칭용. 노즐·Port·장비 속성은 별도.
- 선실 목의: WALL/STWALL/PANEL DATAL 있음 → 형상 재생성 가능성 높음. 3DEXPERIENCE 대상 앱(벽·패널 객체) 결정 필요.
- HVAC 덕트·전장 Cable tray/케이블: 설계 DATAL 미제공 → 현재 판정 불가 (REV/STP만 있으면 형상 Import 수준).
