# HWO 선체 Grade Core Material 일괄 생성 v01

| 파일 | 내용 |
|---|---|
| `HWO_Create_Hull_Grade_Materials_v01.CATScript` | 일괄 생성 매크로 (CP949, CRLF) |
| `HWO_Hull_Grade_Materials_v01.csv` | 대상 30종 + 물성 (Grade, Density, E, nu, Yield, Tensile) |
| `HWO_Material_Batch_<시각>.log` | 실행할 때마다 CSV와 같은 폴더에 생성 |

## 실행 순서
1. 3DEXPERIENCE CATIA를 **Leader** 역할로 실행합니다. Simulation domain 라이선스가 필요합니다.
2. 스크립트 상단의 `CSV_PATH`를 확인합니다. 기본값은 이 폴더입니다.
3. `DRY_RUN = True`로 1회 실행해 로그에서 30개가 모두 `CHECK`로 나오는지 확인합니다.
4. CSV를 1~2행만 남긴 사본으로 시험 생성합니다. Material Browser에서 이름, Domain, 물성값을 확인합니다.
5. 원래 CSV로 `DRY_RUN = False` 실행 → **Share > Save > Save with Options**로 저장합니다.
6. Drafting domain의 hatch 패턴은 수동으로 지정합니다(API 미확인).

## 데이터 구분 (8장 규칙)
| 항목 | 구분 |
|---|---|
| Grade 이름 30종 | Confirmed. HWO 요구 1.1 p1의 AM Quality 드롭다운 중 **보이는 부분만** 수록 |
| `AH32Z` | 캡처에 찍힌 그대로 수록. `A32Z` 오타 여부 확인 필요 |
| 밀도 7850, E 206 GPa, nu 0.3 | Estimate. 일반 선체강 값 |
| Yield / Tensile | Estimate. 선급 강도 등급(27/32/36/40) 기준 일반값. Description 속성에만 기록되며 해석에는 쓰이지 않음 |
| 접미어 S / Z 의미 | 미확인 |

## API 근거
- CAA Automation 예제 `CAAScdMatCreateMat`, `CAAScdFeaSimulationMaterialDomain` (R2026x)
- 캐시: `MD/DEEP_INDEX/CATIA_MATERIAL_DEFINITION.md` 8.2장

## 실기 확인이 필요한 부분 (Estimate)
- `V_Name`(Title) 속성 이름. 실패하면 WARN 로그를 남기고 계속 진행합니다.
- `PLMPropagateService.Save` 자동 저장. 기본값 `DO_SAVE = False`.
- 중복 검사가 없습니다. 두 번 실행하면 재질이 2개씩 생깁니다.
