# HWO Core Material 일괄 생성 — 작업 절차서 (Runbook) v01

- 작성일: 2026-12-04
- 환경: 3DEXPERIENCE R2026x, Material Definition 앱
- 실적: 2026-12-04, 31종(선체 Grade 30종 + SS400) 생성 성공
- 폴더: `C:\Claude\OUTPUT\TECHNICAL\HWO_Material_Batch_v01\`
- 상세 근거: `C:\Claude\MD\DEEP_INDEX\CATIA_MATERIAL_DEFINITION.md` (8~10장)

---

## 1. 개요

CSV에 적은 재질 목록으로 CATIA Core Material을 한 번에 만듭니다. 이 환경에서는 스크립트가 재질을 직접 생성하면(`PLMCreate`) 라이선스 오류로 막힙니다. 그래서 다음 순서로 나눠서 합니다.

| 단계 | 하는 곳 | 내용 |
|---|---|---|
| ① 빈 재질 만들기 | 화면(수동) | Create Material의 **Number of duplicates**로 필요한 개수를 한 번에 생성 |
| ② 이름·물성 채우기 | 스크립트 **v03** | 이름(제목), 설명, Simulation domain(밀도·E·ν) 입력 |
| ③ Reference 밀도 입력 | 스크립트 **v04** | Properties > Reference 탭의 Density(`V_Density`) 입력 |
| ④ 저장 | 화면(수동) | Share > Save > Save with Options |

## 2. 폴더 구성

| 파일 | 용도 | 사용 여부 |
|---|---|---|
| `HWO_Hull_Grade_Materials_v01.csv` | 재질 목록과 물성 | **사용** |
| `HWO_Fill_Hull_Grade_Materials_v03.CATScript` | ② 이름·물성 채우기 | **사용** |
| `HWO_Set_Core_Density_v04.CATScript` | ③ Reference 밀도 입력 | **사용** |
| `HWO_Create_Hull_Grade_Materials_v01/v02.CATScript` | 스크립트로 직접 생성(라이선스 오류로 실패) | 사용 안 함, 이력 보관 |
| `HWO_Material_*.log`, `HWO_Core_Density_*.log` | 실행 로그 | 참고 |
| `README_v01.md` | 최초 설명(v01 기준) | 참고 |

## 3. 사전 조건

- **역할**: 3DEXPERIENCE에 **Leader** 역할로 로그인해야 합니다. Author 역할은 재질을 만들 수는 있지만 저장하지 못합니다.
- **라이선스**: Material Definition 앱과 Simulation domain 라이선스가 필요합니다.
- **스크립트 파일 형식**: 스크립트는 **CP949** 인코딩으로 저장되어 있습니다. 메모장 등에서 UTF-8로 다시 저장하지 마세요.

## 4. CSV 형식

```
Grade,Density_kg_m3,YoungsModulus_Pa,PoissonsRatio,Yield_MPa,Tensile_MPa,Source,Remark
A32,7850,206000000000,0.3,315,440-570,REQ1.1 p1,
SS400,7850,206000000000,0.3,245,400-510,JIS G 3101,
```

| 열 | 입력 위치 | 비고 |
|---|---|---|
| Grade | 재질 **제목**(`V_Name`) | Structure Material Table, AVEVA 접미어(`.SS400`)와 같은 문자열 사용 |
| Density_kg_m3 | Simulation 밀도 **및** Reference `V_Density` | SI 단위 |
| YoungsModulus_Pa | Simulation Elasticity | Pa 단위. Excel 저장 시 `2.06E+11` 형식도 인식됨 |
| PoissonsRatio | Simulation Elasticity | |
| Yield_MPa, Tensile_MPa | 설명(`V_description`)에만 기록 | 해석 물성에는 들어가지 않음 |
| Source, Remark | 기록용 | 스크립트에서 사용하지 않음 |

- 첫 줄은 헤더입니다. `#`으로 시작하는 줄은 무시됩니다.
- 값 안에 쉼표(`,`)를 넣지 마세요.

## 5. 재질을 추가하는 절차

### 5.1 CSV 준비
1. **새로 만들 재질만 있는 CSV**를 만듭니다. 예: `HWO_Hull_Grade_Materials_add_YYYYMMDD.csv`
   - 이미 만든 재질 행이 남아 있으면 v03이 그 행에도 빈 재질을 대응시킵니다.
2. v03과 v04 스크립트 상단의 `CSV_PATH`를 이 파일 경로로 바꿉니다(5.3 참조).

### 5.2 빈 재질 만들기 (화면)
1. Material Definition 앱 → Material Tools → **Create Material**
2. 입력값
   - Title: `HWOTMP`
   - Number of duplicates: **CSV 행 수**
   - Domains: **Simulation** 체크. 필요하면 Rendering, Drafting도 체크합니다.
3. 생성되는 이름은 `HWOTMP`, `HWOTMP(1)`, `HWOTMP(2)` … 입니다.
4. **저장하지 말고** 세션에 그대로 둡니다.
   - 세션에 이전에 쓰다 남은 `HWOTMP…` 재질이 없어야 합니다. 있으면 unload합니다.

### 5.3 매크로 등록 (처음 한 번)
1. **Alt+F8**(Tools > Macros...) → **Macro libraries...**
2. 이 폴더를 라이브러리로 등록합니다. **Create new library from files...**로 등록하면 DB 라이브러리로 복사됩니다.
3. 이렇게 복사하면 각 매크로 맨 앞에 `+++ WARNING, this macro has been designed to be used in CATIA V5.` 2줄이 자동으로 붙습니다.
   → **Edit...**에서 이 2줄을 지우고 저장합니다. 지우지 않으면 1번째 줄에서 컴파일 오류가 납니다.
4. 복사된 매크로는 DB 안의 사본입니다. 이후 설정값(`CSV_PATH`, `DRY_RUN` 등)은 **CATIA의 Edit 창에서** 바꿉니다. PC 파일을 고쳐도 반영되지 않습니다.
   - CSV는 스크립트가 PC 경로에서 직접 읽으므로 PC 파일을 고치면 됩니다.

### 5.4 v03 실행 — 이름·물성 채우기
1. `HWO_Fill_Hull_Grade_Materials_v03`의 설정을 확인합니다.
   - `CSV_PATH` = 5.1에서 만든 CSV
   - `TEMPLATE_PREFIX = "HWOTMP"`
2. `DRY_RUN = True`로 Run합니다. 아무것도 바꾸지 않습니다.
   - 로그의 `TEMPLATE found=` 값이 CSV 행 수와 같은지 확인합니다.
   - `MAP HWOTMP… -> Grade` 대응이 맞는지 확인합니다.
3. `DRY_RUN = False`로 바꿔 Run합니다.
   - 로그에 `OK HWOTMP(n) -> Grade`가 행 수만큼 나오면 성공입니다.

### 5.5 v04 실행 — Reference 밀도 입력
1. `HWO_Set_Core_Density_v04`의 `CSV_PATH`를 같은 CSV로 맞춥니다.
2. `PROBE_ONLY = False`로 Run합니다.
   - 2026-12-04에 속성 이름이 `V_Density`로 확인되었으므로 PROBE 단계는 생략해도 됩니다.
3. 로그에 `OK Grade : V_Density 0 -> 7850`이 행 수만큼 나오면 성공입니다.
4. v04는 **제목이 Grade와 같은 재질**을 찾아 입력합니다. 이미 저장된 재질의 밀도를 고칠 때도 쓸 수 있습니다. 재질을 Material Browser에서 세션에 열어 둔 뒤 실행하세요.

### 5.6 확인과 저장
1. 재질 1~2개를 골라 다음을 확인합니다.
   - Properties > Reference: 제목, 설명, **Density**
   - Material Simulation Domain: Density, Young's Modulus, Poisson's Ratio
2. **Share > Save > Save with Options**로 저장합니다. 작업과 무관한 재질은 저장 목록에서 뺍니다.

## 6. 문제 해결 (2026-12-04 실제로 겪은 오류)

| 증상 | 원인 | 조치 |
|---|---|---|
| `Expected statement`, Line 1: `+++ WARNING, this macro has been designed…` | Create new library from files로 등록할 때 경고 문구가 자동 삽입됨 | Edit에서 맨 앞 2줄 삭제 |
| `Invalid procedure call or argument` (WriteLine 줄) | v01이 로그를 ANSI 모드로 열었는데 `Now()`가 '오전/오후'를 반환 | v02부터 수정됨(Unicode 로그, ISO 시각) |
| `Variable is undefined: 'StampNow'` | 수동 편집 중 함수가 지워짐 | 스크립트 전체를 PC 파일 내용으로 다시 붙여넣기 |
| 모든 행 `PLMCreate - Licencing error.` | 스크립트의 직접 생성이 이 환경 라이선스로 막힘(화면 생성은 가능) | v01/v02 대신 5장 절차(화면 복제 + v03 채움) 사용 |
| v03 `TEMPLATE found=0` | 빈 재질이 세션에 없거나 제목이 `HWOTMP`로 시작하지 않음 | 로그의 SESSION 목록에서 실제 이름을 확인하고 `TEMPLATE_PREFIX` 수정 |
| Reference 탭 Density가 0 kg_m3 | Simulation 밀도와 Reference 밀도는 별개 속성 | v04 실행 |
| `FAIL … no Simulation domain and add failed` | Create Material에서 Simulation domain을 안 고름 + 라이선스 없음 | 빈 재질을 만들 때 Simulation domain 체크 |

## 7. 확인된 API·속성 (근거 문서: CAA R2026x)

| 항목 | 값 | 구분 |
|---|---|---|
| 재질 서비스 | `CATIA.GetSessionService("MATPLMService")` | Confirmed |
| 세션 재질 목록 | `GetMaterialsInSession lst` → `lst.Get(i)` | Confirmed(실기) |
| 제목(Title) | `V_Name` | Confirmed(실기) |
| 이름(Name) | `PLM_ExternalID` (예: `matcr-22778072-00000445`) | Confirmed(실기) |
| 설명 | `V_description` | Confirmed(실기) |
| Reference 밀도 | `V_Density` (kg/m3) | Confirmed(실기) |
| Simulation domain | `GetItemByDiscipline("dsc_matref_rep_SmaOptions")`, `Options.Add("SimDensity" / "SimElasticity")` | Confirmed(실기) |
| 직접 생성 | `PLMCreate "dsc_matref_ref_Core"` | 이 환경에서 Licencing error |
| 사용 가능한 Option 문자열 | SimDensity, SimElasticity, SimExpansion, SimPlasticity, SimIsotropicConductivity 등 | Confirmed(문서), 실기 미사용 |

## 8. 남은 일 / 미확인 사항

- **Drafting hatch**: 스크립트로 지정하는 API를 찾지 못했습니다. 도면 단면에 쓸 재질만 화면에서 지정합니다.
- **Structure Material Table**: SFD에서 재질을 고르려면 Data Setup의 Material Table에 재질·두께·Section 행을 등록해야 합니다.
- **HWO 확인 필요**
  - `AH32Z`: 다른 값들의 규칙대로라면 `A32Z`일 수 있습니다. 오타 여부를 확인해야 합니다.
  - 접미어 `S`, `Z`의 의미
  - AM Quality 전체 목록: 이번에는 캡처에 보이는 30종만 반영했습니다.
  - 사내 물성 기준값: 현재 밀도·E·ν와 항복·인장강도는 일반값(Estimate)입니다.
- **선택 사항**: 해석에서 Reference 밀도를 쓰게 하려면 `SimDensity.CoreMaterialDensityFlag = True` 설정이 있습니다. 현재는 쓰지 않고 있습니다.
