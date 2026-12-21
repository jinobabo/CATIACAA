# AVEVA Paragon DATAL → CATIA Native 부품 분석: HSTD-PIPE-FLAN-BWD-B16.5-WN-RTJ

작성 2026-10-31
- Source: `HSTD-PIPE-FLAN-BWD-B16.5-WN-RTJ.txt` (채팅 첨부, 892줄)
- 산출물: Design Table CSV (OUTPUT/MAPPING), 데모 (OUTPUT/DEMO)
- 표기: **[C]** Confirmed (파일 원문 또는 CAA refman) · **[D]** Derived (원문에서 도출) · **[E]** Estimate (확인 필요)

## 1. 결론
- **[C]** 이 파일은 REV(Review 형상)가 아니라 **AVEVA Paragon 카탈로그 DATAL**입니다(`INPUT BEGIN … NEW CATEGORY … INPUT FINISH`).
- 형상 결과가 아니라 **형상을 만드는 식**이 들어 있습니다.
  - GMSET: 도형과 PARA 식
  - PTSET: 연결점(P-point)
  - SCOMPONENT: 부품별 PARA 값
- → 이 파일만으로 **CATIA Native 파라메트릭 부품**(회전 단면 Sketch + Shaft + Piping Port 2개)과 **Design Table 기반 Part Family(45개 부품)** 를 만들 수 있습니다. STEP이나 REV보다 정보가 많고 정확합니다.
- 한계:
  - 볼트 구멍과 Bore는 이 GMSET에 없습니다. AVEVA 형상도 속이 찬 모델입니다.
  - Connection code(FASG, BWD …)를 CATIA End Style에 매핑하는 표는 HWO 기준으로 따로 정해야 합니다.

## 2. 파일 구조 [C]
| 블록 | 내용 |
|---|---|
| CATEGORY | `/HSTD-PIPE-FLAN-BWD-B16.5-WN-RTJ`, GTYP FLAN |
| DTSET | 데이터 키 6개: LENX(PARA6), FLTH(PARA6), FBCD(PARA9), ODIA(PARA5), LENA(PARA7), RFTH(PARA10) |
| TEXT PA1~PA11 | PARA 의미: 1 Nominal Dia · 2 Pipe Dia · 3 Run Conn · 4 Bran Conn · 5 Flange OD · 6 Flange Thk · 7 Total Thk · 8 Hub OD · 9 Bolt circle · 10 RF Thk · 11 RF Dia |
| PTSET | PTAXIS 1 (PDIS 0, −X, PCON PARA3, PBOR PARA1), PTAXIS 2 (PDIS PARA7, +X, PCON PARA4), PTCAR 31/32 (PX −0.1, PZ ∓(PARA5/2 − 0.5)) |
| GMSET | SCYLINDER ×2, LSNOUT ×1, LINE ×2 |
| SCOMPONENT ×45 | DESC, GTYP, PARA 11개. OLD 블록의 PTRE/GMRE/DTRE는 위 SET을 참조하고, BLRF는 Bolt set을 참조 |

## 3. 형상 매핑 (GMSET → CATIA)
| AVEVA 도형 [C] | 평가식 | CATIA Native [D] |
|---|---|---|
| SCYLINDER #1 | PDIS PARAM10, PDIA PARA5 + IPAR1, PHEI PARA6 − PARA10, 축 −P1(+X) | Sketch.1 구간: x = RFThk → FlangeThk, r = FlangeOD/2 (플랜지 원판) |
| SCYLINDER #2 | PDIS 0, PDIA PARA11 + IPAR1, PHEI PARAM10 | x = 0 → RFThk, r = RFDia/2 (RTJ Raised Face) |
| LSNOUT | PBDI PARAM6 → PTDI PARAM7, PBDM PARA8 → PTDM PARA2, POFF 0 | x = FlangeThk → TotalLen, r = HubOD/2 → PipeOD/2 (Hub 원뿔대) |
| LINE ×2 (OBST 0, LEVE 0 11) | P31 → P32 | 3D 형상이 아닙니다. 도면 심볼선이라 Drafting 심볼 매핑 대상입니다. |
| PTAXIS 1 / 2 | 위치·방향·Connection·Bore | Piping Port 1 (x 0, −X) / Port 2 (x TotalLen, +X) |

- 세 도형은 같은 축 위에서 이어지는 회전체입니다. 그래서 CATIA에서는 **회전 단면 Sketch 1개(점 8개) + Shaft 1개**로 정확히 같은 형상이 됩니다.
  - 단면 (x, r): (0,0) → (0,RFDia/2) → (RFThk,RFDia/2) → (RFThk,OD/2) → (FlangeThk,OD/2) → (FlangeThk,HubOD/2) → (TotalLen,PipeOD/2) → (TotalLen,0)
- IPAR1(단열 두께)은 강재 부품에서 0입니다. 단열 표현은 별도 형상(Insulation)으로 처리합니다. [D]
- 생성 API는 로컬 refman 기준 [C]입니다.
  - 형상: `CATIPdgUsePrtFactory::CreateShaft`
  - Port: `CATIPipPartReference::CreatePort(point, dir, up, type, name, port)`
  - 파라미터: `CATICkeParmFactory`
- Design Table 연결 API와 Piping 카탈로그 등록 API는 아직 확인하지 않았습니다. [E] 다음 Deep Index 대상입니다.

## 4. 부품 데이터 [D]
- 부품 45개, 치수 그룹 22개(PARA가 같고 재질 코드만 다른 부품을 묶음)
- Class #2500 26개, #900 6개, #1500 3개, DESC 없음 10개
- 연결: Run(P1)은 FASG/FAQG/FAQB/FARG(플랜지 면), Bran(P2)은 BWD(맞대기 용접)
  - 글자 뜻(FA + 등급 문자 + 면 형식)은 추정입니다. [E] HWO Spec으로 확인이 필요합니다.
- 검증 기준: 부품마다 AVEVA 도형 부피의 합을 Design Table의 `Volume_mm3`로 넣었습니다. CATIA Shaft를 만든 뒤 측정한 부피가 이 값과 같아야 합니다.

## 5. 데이터 점검 (17건, Design Table `DataCheck` 열)
| 유형 | 건수 | 내용 |
|---|---|---|
| Bolt circle < Hub OD | 6 | PFSADSGGS-25/-32, PFSASSWWS-25, PFSASSTTS-25, PFSADPHHS-25, PFSADPGGS-25. PARA9 = 55, 59인데 Hub OD는 57, 73입니다. 형상(GMSET)에는 영향이 없지만 Bolt hole 위치로 쓰면 틀립니다. |
| DESC 없음 | 10 | PFSASSWWS-20, PFSASSRRQ-500, PFSASSEER-50, PFSASSWWR-50, PFSASSGGR-50/-80, PFSASSWWR-80/-100, PFSASSEER-100, PFSADPEER-100 → CATIA 부품 설명과 Class를 채울 수 없습니다. |
| 치수 확인 | 1 | PFSASSHHQ-50 (#900 DN50): FlangeThk 11.6, TotalLen 48이 같은 Class의 다른 크기에 비해 작습니다. |

## 6. 구현 방안 (STEP 작업과 같은 구조)
1. **DATAL 리더 (Core, C++)**
   - 블록 파서(NEW/OLD/END, `$` 줄 이음)와 식 평가(PARA·IPAR·PARAM·사칙연산)를 만듭니다.
   - 이번 Python 파서(`parse_datal.py`)를 기준 구현으로 두고 바이트 대조합니다.
2. **도형 → Feature 규칙**
   - 같은 축의 SCYLINDER, LSNOUT, SDISH, SCONE, STORUS는 회전 단면 Sketch + Shaft로 만듭니다.
   - SBOX, SEXTRUSION, SREVOLUTION은 Pad, Shaft, Pocket으로 만듭니다.
   - 축이 서로 다른 도형은 Body를 나눈 뒤 Boolean으로 합칩니다.
3. **Template Part + Design Table**
   - 파라미터 11개, Port 2개, Design Table 45행으로 만들고, 카탈로그 Family로 등록합니다.
4. **검증**
   - 부품마다 부피와 Port 거리·방향을 AVEVA 평가값과 비교합니다(CSV 리포트).
5. **확장**
   - 같은 방식으로 다른 Category(Elbow = STORUS, Valve, Reducer = LSNOUT …)를 처리합니다. 이 경우 Category 전체 DATAL을 한꺼번에 받으면 효율적입니다.

## 7. 사용자 확인이 필요한 것
- 대상 범위: 배관 카탈로그 전체 DATAL을 받을 수 있는지, 우선순위 Category가 무엇인지
- Connection code → CATIA End Style / Spec 매핑 표 (HWO Piping Spec)
- Bolt hole과 Bore를 형상에 넣을지 여부(AVEVA 원형처럼 속이 찬 모델로 둘지)
- 데이터 점검 17건의 처리 방법(원본 수정 요청 또는 이관할 때 보정)
