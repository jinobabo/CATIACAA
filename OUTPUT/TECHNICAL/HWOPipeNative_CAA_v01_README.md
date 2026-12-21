# HWOPipeNative v01 — AVEVA REV·DATAL → CATIA Native Piping

작성 2026-11-03 · 기반: `HWO_AVEVA_DesignDATAL_142NM-EG107_Piping_Demo_v01_CATIA-UI` (하드코딩 데모 → 실제 파일을 읽는 변환기)
표기: **[C]** R2026x refman 시그니처·데이터로 확인 · **[D]** 문서/데이터에서 도출 · **[E]** 추정 (RADE 빌드·CATIA 실행으로 확인) · **[G]** 공개 API 없음

## 1. 구성

```
설계 DATAL (*.txt: PIPE/BRANCH/부품/PSPOOL/PPIECE) ─┐
Spec REV  (*.rev: SPRE마다 CNTB 1개, 형상 PRIM)    ─┴► HTML 변환기 (CATIA UI, 브라우저)
                                                          ├─ 3D 확인 · Spec Tree ↔ 3D Cross highlight · 가공 데이터 대조
                                                          └─ Build script (.hnb) · Plan JSON · Report CSV · Part ref. CSV
Build script (.hnb) ──► HWOPipeNativeCore (C++, CAA 무관: 읽기 + 일관성 점검)
                    ──► HWOPipeNativeBuilder (CAA) ──► CATIA: Part reference(형상 + Port) · Part instance(위치) · Rigid pipe(노드 + Bend 반경) · Port 연결
```

| 파일 | 내용 |
|---|---|
| `OUTPUT/DEMO/HWO_AVEVA_REV_DATAL_to_CATIA_Native_Piping_Converter_v01_CATIA-UI.html` | 변환기 (오프라인, three.js 내장). 폴더 선택 → Convert → 내보내기 |
| `HWOPipeNative.edu/ProtectedInterfaces/HWOPipeNativePlan.h` + `HWOPipeNativeCore.m` | .hnb 형식 정의, 읽기, 점검 (표준 C++11) |
| `HWOPipeNative.edu/HWOPipeNativeCAA.m` | `HWOPipeNativeBuilder` (CAA 호출), 명령 2개, 툴바 add-in |
| `HWOPipeNative.edu/test/hwo_pn_check.cpp` | 콘솔 점검: `hwo_pn_check plan.hnb` |
| `HWOPipeNative.edu/test/caa_stubs/` | refman 시그니처 스텁(`_all.h`), 컴파일 점검(`check.sh`), 기록용 mock 실행(`mock_test.sh`) |
| `tools/*.js` | 변환 코어(HTML과 같은 코드)와 `validate_all.js` (Node로 일괄 검증) |
| `results/` | `v01_test_log.txt`, `sample_8lines.hnb` (설계 DATAL 8개로 만든 Build script) |

## 2. 변환 규칙

| AVEVA | CATIA Native | 방법 | |
|---|---|---|---|
| PIPE (PSPE, BORE) | Line ID / Spec | 속성 보고 (생성 API 없음) | [G] |
| BRANCH HPOS → BEND/ELBO POS(코너점) → TPOS | Run 경로 | `CATIPipRigidPipeReference::AddPoint` | [C] |
| BEND (ANGL, RADI) | Rigid pipe의 Bend 노드 | `GetInteriorNode` + `SetBendRadiusOfNode` | [C] |
| ELBO | 코너 부품 (REV 관경·반경 + 경로 각도로 만든 토러스) | Part reference | [D] |
| 부품 SPRE + REV CNTB(`SPRE-TYPE`) | Part reference + 형상 | `CATIPrd3DPartReferenceFactory::Create3DPart`, Shaft/Pad/Loft | [C] |
| REV 축선 Line(로컬 X, 원점 통과) 또는 형상 X 범위 | Port P1·P2 (TEE P3) | `CATIPipPartReference::CreatePort` | [C] / P3 [E] |
| 부품 POS · ORI(`Y is … and Z is …`) | 인스턴스 위치 | `CATIPLMProducts::AddProduct` + `CATIMovable::SetPosition` | [C] |
| 부품 사이 남는 구간 | Rigid pipe (PPIECE와 같은 단위) | `CATIPipFactory::CreateRigidPipe` | [C] |
| 경로 순서상 이웃 | Port 연결 | `CATIPipPartInstance::Connect` / `CATIPipPipeInstance::Connect` | [C] |
| HREF / TREF | Line 간 연결 | 보고 (두 Line을 함께 만든 뒤 연결) | [D] |
| PSPOOL :DWZ* | Spool | 보고 | [G] |
| PPIECE :PFBendAct · :PFCutLength | 가공 검증 | HTML에서 대조 | [D] |
| WELD · ATTA | 표시만 (Part 아님) | — | [D] |

REV에서 가져오는 것 [C: 데이터 확인]
- CNTB 이름 = `SPRE-TYPE` (예: `/JACA3/PFG3W00AAA2-100-FLAN-FLAN`), CNTB 위치 = Spec 견본 배치 위치 → 로컬 형상 = PRIM − 위치.
- Flange P1–P2 = 축선 Line 0…9 mm → **142NM-EG107 가공 데이터의 공제 9 mm와 일치** (v01 데모의 가정값을 REV 값으로 대체).
- 관 외경 = 같은 Spec·Bore의 ELBO 토러스 관경 (100A → 114.3). RADI 없는 엘보 반경 = REV 엘보 반경.
- PRIM 파라미터 해석은 RVM/REV 뷰어 v02와 같음 (Cylinder 반지름·높이, Snout rBottom·rTop·h·offset, Sphere 지름, Dish 반지름·높이, Pyramid bx·by·tx·ty·ox·oy·h).

## 3. 검증 결과 (`results/v01_test_log.txt`)

| 검증 | 결과 |
|---|---|
| 가공 데이터(PPIECE) 대조 | **142NM-EG107: Feed 189.5 / 1848.7 · Rotation 180° · Bend 30°/30° · Cut 3044.91 ≈ 3045 모두 OK** · 142CM-EG107 OK · 142UM-EG107 Fin 2800 OK · GM431 Cut 2개 OK |
| 가공 데이터 NG | 142CM-AV109 (6개 piece 길이 차이), 142CM-CE201 B3 (Feed 51/100 mm 차이) → 원인 미확인: 소켓 삽입 깊이, Bend 반경(RADI 없음 → 3D 가정) 후보 |
| REV PRIM → Native op (Spec REV 44개 전체, FacetGroup 제외 2,676개) | 2,650 박스 일치(±0.05 mm), 25 REV 박스 안(AVEVA가 부분 토러스 박스를 넉넉히 씀), 1 밖 0.23 mm (높이 > 반지름인 SphereDish) |
| Part ref. Port × 배치 행렬 vs 경로 위의 점 (168 Port) | 166 일치(≤0.5 mm, 방향 ≤0.5°) · 2 = 경로 끝을 넘어선 끝 부품(블라인드, 노즐)의 바깥쪽 Port (연결 없음) |
| Port 연결 114개 | 109 위치 일치 + 방향 반대 · 5 = REV에 형상 없는 부품(/A150, /JABB3) 옆 1.5–3 mm 틈 → WARN 보고 |
| C++ `hwo_pn_check` (.hnb만 읽음) | JS와 같은 5건, 누락 Port·Reference 0, Bend 접선 부족 0 |
| CAA 스텁 컴파일 | OK (경고 0) |
| CAA mock (API로 넘긴 값만으로 위치 재계산) | Reference 40 · Shaft 56 · Envelope 1 · Port 83 · Part 84(위치 84) · Rigid pipe 44 · 노드 105 · Bend 반경 17 · 연결 114 — 기대값과 일치, 연결 위치 결과가 .hnb 점검과 동일 → **MOCK OK** |

Mock은 호출 순서·인자·개수·좌표 흐름을 확인한 것이며 CATIA 실제 동작은 확인하지 않았습니다.
검증에 쓴 설계 DATAL은 `Source/…/pipe/Spec/data/PIPE` 403개 중 8개입니다 (나머지는 폴더 지정 시 변환기가 읽음).

## 4. 사용

1. 변환기 HTML 열기 → **Directory 선택…** → `Source/01.의장SpecCata/pipe/Spec` (하위 `rev/`, `data/PIPE/` 포함) → **OK**.
   - Spec 견본 DATAL(`pipeSpecData.txt`, `/PIPE-SPEC-*`)은 설계 배관이 아니므로 자동 제외.
   - Spec Tree: Directory → Piping Physical → Line ID → Run → Part / Pipe (경로 순서), Part references, Source. 어느 행이든 3D와 Cross highlight, 우클릭 메뉴, H = Hide/Show.
2. **Build script (.hnb)** 내보내기 (CAA 입력). 같은 내용의 Plan JSON, Report CSV, Part ref. CSV도 있음.
3. RADE: `HWOPipeNative.edu`를 작업공간에 추가 → mkmk. 콘솔 점검: `g++ -std=c++11 -I ProtectedInterfaces HWOPipeNativeCore.m/src/*.cpp test/hwo_pn_check.cpp -o hwo_pn_check`
4. CATIA: Physical Product(예: Piping Physical)를 열고 활성화 → 툴바 **HWO Piping Native → AVEVA REV/DATAL -> native piping** → .hnb 선택.
   - 환경변수: `HWO_PN_PART_TYPE` (Part reference의 Knowledge type, 기본 `VPMReference`. Port를 만들려면 Piping 부품 type 필요 [E]),
     `HWO_PN_MAX_LINES` (앞의 n개 Line만, 첫 실행 권장 1), `HWO_PN_WORKDIR` (보고서 폴더).
   - **Build script check** 명령: CATIA 객체 없이 읽기·점검만.

## 5. 첫 CATIA 실행 체크리스트 [E]

1. Part reference type: `VPMReference`로 만들면 `CATIPipPartReference` QI 실패 → Port 없음. Piping 부품 type 이름(PRM/Resource) 확인 후 `HWO_PN_PART_TYPE` 지정.
2. 3DShape 컨테이너 이름 `"CATPrtCont"`와 `RetrieveApplicativeContainer` 사용법, 새 3DPart의 rep이 편집 모드로 로드되는지.
3. GSD / Part Design / 파라미터 팩토리 QI 대상 (v03은 Part 컨테이너, 여기서는 MechanicalPart로 QI) — v03 결과와 맞추기.
4. `CreateLine(double*, double*)` 반환 타입, `CatLimitMode` 헤더·값, Shaft/Pad가 GSD 폴리라인 프로파일을 받는지 (v03 체크리스트 3번과 같음).
5. `CATMathTransformation::SetCoefficients` 12개 순서(3×3 행 우선 + 이동, mm), `CATIMovable::SetPosition`의 context = NULL_var 의미.
6. `CreateRigidPipe`의 `ipCopyAttPipe` = NULL 허용 여부. 외경·Spec은 카탈로그 Rigid pipe에서 복사해야 함 → Spec 매핑(/JACA3 → CATIA Spec) 후 카탈로그 파이프 지정.
7. `AddPoint` 인덱스(0 = 첫 위치, n = 끝), `GetInteriorNode` 번호 규칙(1 = 첫 노드로 가정), Bend 반경 파라미터 단위(m로 가정).
8. `Connect`를 인스턴스로 부르는지 오커런스로 부르는지, 부품 Port ↔ Pipe 끝 Port 연결 후 Pipe 끝이 부품 Port로 스냅되는지.
9. HREF/TREF Line 간 연결, TEE(STUBON)를 Part 대신 `CreateBranchPort`로 만드는 방안.

## 6. 한계·가정

- FacetGroup(밸브 몸체 등, REV 424개 PRIM): 3D 확인은 실제 면 그대로, CAA 생성은 외곽 박스 Pad로 대체 [E].
- REV에 없는 SPRE(예: Spec /A150, /JABB3 일부): 형상 없음, 길이 0 → 연결 틈 WARN.
- 소켓 용접(SW) 부품: Port를 REV 형상 끝에 두므로 삽입 깊이만큼 Pipe가 짧음 (Fin length는 참고 INFO).
- Line ID·Spool·Spec 매핑은 공개 API가 없어 CATIA 생성에서 제외하고 보고서로 넘김 [G].
- 원본 DATAL·REV는 읽기만 하며 복사·수정하지 않음. 변환기는 브라우저 안에서만 읽음.
