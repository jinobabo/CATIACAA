# AVEVA 설계 DATAL (PIPE /142NM-EG107) → CATIA Piping Native 분석

작성 2026-10-31
- Source: `142NM-EG107.txt` (채팅 첨부, 164줄)
- 표기: **[C]** Confirmed (원문 또는 계산 확인) · **[D]** Derived (도출) · **[E]** Estimate (확인 필요)

## 1. 결론
- **[C]** 카탈로그가 아니라 **설계 모델 DATAL**입니다. 배관 한 줄의 Pipe → Branch → 부품(FLANGE, BEND, BEND, FLANGE), Spool, 가공(Pipe piece) 정보가 들어 있습니다.
- 위치와 방향만으로 **라우팅을 완전히 복원할 수 있습니다.** 복원한 값이 파일 안의 Bend 가공 데이터와 정확히 일치합니다(3절).
- 그래서 CATIA에서 **Native Piping**(Line ID, Run, Bend, 카탈로그 Flange 배치, Port 연결)으로 만들 수 있습니다.
- 다만 부품 **형상**은 이 파일에 없습니다. SPRE가 Spec `/JACA3`의 카탈로그 부품을 참조하므로, 해당 카탈로그(DATAL 또는 CATIA 매핑)가 함께 있어야 합니다.

## 2. 내용 [C]
| 요소 | 값 |
|---|---|
| PIPE | /142NM-EG107, BORE 100mm, PSPE /JACA3, 시스템 그룹 /STD-EG |
| BRANCH /B1 | HPOS (25143.942, 3594.641, 12307.184), HDIR −X 5 Z / TPOS (22350, 2610, 12551.622), TDIR X 5 −Z, HCON·TCON GYAC, HSTU …PPR48PPPAA2-100-PIPE, DSCO 'MODELONLY', TREF → /142CM-EG107/B1 HEAD |
| FLANGE 1 | POS = Head, SPRE /JACA3/PFG3W00AAA2-100-FLAN, :ISOSHIPCOORD 'X:FR 30-356 / Y:LP 4-85 / Z:LP 43+107' |
| BEND 1 | POS (24886.139, 3594.641, 12329.739), ANGL 30°, RADI 225mm, SPRE …PPR48PPPAAG-100-BEND |
| BEND 2 | POS (23187.181, 2610, 12478.378), ANGL 30°, RADI 225mm |
| FLANGE 2 | POS = Tail, ARRI 2 / LEAV 1 (반대 방향 배치), :ISOSHIPCOORD 'X:FR 26+250 / Y:LP 3-150 / Z:LP 43+352' |
| PSPOOL | /142NM-EG107-1, 도면 DN142P401 등, 설치 단계 C, 도장 K1, Unit UA42, Zone E20 |
| PPIECE | STOCKL 6000, :PFBendAct `189.5 0 30 1848.7 -180 30`, :PFCutLength 3045, :PFFinLength 3046 |

## 3. 복원 검증 [C: 계산]
- Bend POS를 두 직선 축의 교점(코너점)으로 보고 경로를 Head → Bend1 → Bend2 → Tail로 이으면 아래 결과가 나옵니다.

| 항목 | 복원값 | 파일 값 | 판정 |
|---|---|---|---|
| Bend1 / Bend2 각도 | 30.000° / 30.000° | ANGL 30 / 30 | 일치 |
| Head / Tail 경사 | 5.000° / 5.000° | HDIR −X 5 Z / TDIR X 5 −Z | 일치 |
| 두 Bend 사이 직관 (코너 거리 − 2 × R·tan15°) | 1848.70 | PFBendAct 2번째 Feed 1848.7 | **일치** |
| Bend 평면 회전 | 180.0° | PFBendAct Rotation −180 | 일치 |
| 첫 직관 | 198.50 − 9 = 189.50 | PFBendAct 1번째 Feed 189.5 | 일치 (Flange 쪽 9 mm 공제 [D]) |
| 전개 길이 | 3062.91 − 17.91 | PFCutLength 3045 | 일치 (양쪽 Flange 공제 약 9 mm씩 [D]) |

- → 코너점 해석이 맞고, 이 파일만으로 배관 중심선, Bend, Spool 가공 데이터까지 재현할 수 있습니다.
- Flange 공제 9 mm의 근거(Flange 삽입 깊이 / 용접 Gap)는 `PFG3W00AAA2-100-FLAN` 카탈로그로 확인해야 합니다. [E]

## 4. CATIA Native 매핑 [D]
| AVEVA | CATIA 3DEXPERIENCE Piping |
|---|---|
| PIPE /142NM-EG107 (PSPE /JACA3, BORE 100) | Piping Line ID (Spec = JACA3 대응 Spec, NS 100) |
| BRANCH Head/Tail + 부품 순서 | Route(Run): 코너점 4개, Bend radius 225 |
| BEND (ANGL, RADI, SPRE …BEND) | Run 위 Bend 또는 Bendable Pipe (Bend 테이블 R225) |
| FLANGE (SPRE …FLAN, POS, ORI, ARRI/LEAV) | 카탈로그 Flange Part 배치 + Port 연결 (Head: P2→Pipe, Tail: 반대 방향) |
| HCON/TCON GYAC | End Style / Connection 매핑 표 필요 |
| PSPOOL, :DWZ* 속성 | Spool + 사용자 속성(도면번호, 설치 단계, 도장, Unit, Zone) |
| PPIECE :PFBendAct / Cut length | 가공 검증 기준 (CATIA 생성 후 Bend 데이터와 비교) |
| :ISOSHIPCOORD (FR / LP) | SRS 좌표 검증 (FR = CROSS, LP = LONG/DECK) |
| TREF (/142CM-EG107/B1) | 연결 Line(다른 Pipe)과의 Port 연결 |

- CAA 근거(로컬 refman, [C]): `CATIPipFactory::CreateRigidPipe`, `CATIPipPartReference::CreatePort`
- Run / Route 생성, 카탈로그 부품 배치, Spec 지정 API는 아직 확인하지 않았습니다. [E] 다음 Deep Index 대상입니다.

## 5. 필요한 것
1. Spec /JACA3의 카탈로그: `PFG3W00AAA2-100-FLAN`, `PPR48PPPAA2-100-PIPE`, `PPR48PPPAAG-100-BEND` (Category DATAL 또는 CATIA 쪽 대응 부품)
2. AVEVA Spec → CATIA Piping Spec 대응 (JACA3 → ?), Connection code(GYAC) 대응
3. 대상 범위: Pipe 한 줄 / Zone / Unit 단위, 연결 Line(TREF) 포함 여부
