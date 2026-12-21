```text
Source File: Source/01.의장SpecCata/pipe/Spec/rev/*.rev (44), Spec/data/PIPE/*.txt (8 of 403 scanned), refman CATPipeTubeDesignUseItf / ProductStructureUseItf / L1Class.txt
Source Type: AVEVA Review text (REV) + design DATAL + CAA R2026x refman
Scan Status: DEEP_INDEXED (REV↔SPRE link, piping CAA API)
Scan Date: 2026-11-03
Last Deep Scan Date: 2026-11-03
Topics: REV/DATAL → CATIA Native Piping, Part reference, Rigid pipe, Port, CAA piping API
Keywords: CNTB SPRE-TYPE, P1–P2 axial Line, ELBO torus OD, CreateRigidPipe, AddPoint, SetBendRadiusOfNode, CreatePort, Connect, Create3DPart, CATIMovable
```

# REV · DATAL → CATIA Native Piping (재스캔 방지 캐시)

## 1. Spec REV ↔ SPRE [C: 데이터]
- Spec REV(`PIPE-SPEC-<Spec>.rev`) 계층: `/DM-P-PIPETMP` → `/PIPE-SPEC-LINE` → `/PIPE-SPEC-<Spec>` → `/PIPE-SPEC-<Spec>/B1` → **CNTB = `SPRE-TYPE`** (예 `/JACA3/PFG3W00AAA2-100-FLAN-FLAN`, TYPE 3~4자: TEE, CAP 포함). 44개 파일, 764 SPRE.
- CNTB 위치 = `pipeSpecData.txt`의 견본 POS (ORI 없음 = 단위) → 로컬 형상 = PRIM − CNTB 위치.
- Flange: 로컬 X축 위 Line(kind 10) = P1–P2 (JACA3 100A: 0…9 mm) → 142NM-EG107 가공 공제 9 mm와 일치. 나머지 Line(세로)은 심볼.
- ELBO: 원점 = 코너, CircTorus P = [중심선 반경, 관 반경, 각도], 다리 −X / +Y. 관 OD = 2 × 관 반경 (100A 114.3). WELD(BUTTS) 토러스는 용접 링 → OD로 쓰면 안 됨. BEND 견본 토러스는 퇴화(RADI 미지정).
- PRIM 파라미터 (RVM 뷰어 v02와 같음): Cylinder r,h · Snout rb,rt,h,ox,oy · Sphere 지름 · Dish rb,h(밑면 z=0) · Pyramid bx,by,tx,ty,ox,oy,h · Box x,y,z. 2,676 PRIM 중 2,650 박스 일치, 25 REV 박스가 더 넓음(부분 토러스).
- FacetGroup 424개(밸브 몸체 등) — Native 형상 변환은 외곽 박스로 대체.

## 2. 설계 DATAL 추가 사항 [C]
- `OLD PPIECE n of PPLIST m of PIPE /X` (이름 없는 OLD) → n번째 PPIECE에 속성 추가 (AELRFA). 파서 수정 반영.
- PPIECE에 :PFCutLength 없이 :PFFinLength만 있는 경우 多 (GM431, CE201, 142UM).
- `pipeSpecData.txt`(/PIPE-SPEC-*)는 Spec 견본 → 설계 변환에서 제외.

## 3. CAA 공개 API (R2026x refman) [C]
- `CATIPipFactory::CreateFactory`, `CreateRigidPipe(CATIPipPipeInstance*&, CATBaseUnknown*& father, CATIPipRigidPipeReference*& copyAtt, CATListValCATICkeParm_var*&, CATOmbLifeCycleRootsBag&)`
- `CATIPipRigidPipeReference`: AddPoint(CATIGSMUsePoint*&, int) (점은 RoutableGeometricalSet.1 밖), GetNumberOfNode, GetInteriorNode, SetBendRadiusOfNode(CATIPipPipingPortRef*&, CATICkeParm*&), GetEndPorts, CreateBranchPort, AddDirectionalPoint
- `CATIPipPartReference::CreatePort / ListPorts`, `CATIPipPartInstance::Connect(port*, obj*, port*)`, `CATIPipPipeInstance::Connect(&,&,&)`
- 부품 배치: `CATPrdFactory::CreatePrdFactory` → `CATIPrd3DPartReferenceFactory::Create3DPart`, `CATIPLMProducts::AddProduct`, `CATIMovable::SetPosition`, `CATMathTransformation::SetCoefficients(double[], CATLONG32)`
- 3DShape 파트: `CATIPrdAggregatedRepresentations::Iterator` → `CATIPLMNavRepReference::RetrieveApplicativeContainer` → `CATIMmiPrtContainer::GetMechanicalPart`
- **공개 생성 API 없음 [G]**: Logical Line / Line ID, Spool, 카탈로그(Spec) 부품 해석. Spool·LogicalLine 인터페이스는 조회만.

## 4. 결과물 (2026-11-03)
- OUTPUT/DEMO/HWO_AVEVA_REV_DATAL_to_CATIA_Native_Piping_Converter_v01_CATIA-UI.html
- OUTPUT/TECHNICAL/HWOPipeNative_CAA_v01.zip (+ _README.md): .hnb Build script 형식, C++ 코어, CAA 빌더, 스텁·mock, tools/validate_all.js
- 검증: 142NM-EG107 PPIECE 6/6 OK(REV 값만), 연결 114 중 109 일치(5 = REV 없는 부품 틈), mock OK.

## 5. 미해결
- 142CM-AV109(6 piece), 142CM-CE201 B3 가공 데이터 불일치 원인.
- 설계 DATAL 403개 전체 일괄 검증 (이번엔 8개).
- Piping 부품 Knowledge type 이름, 카탈로그 Rigid pipe(OD·Spec) 지정 방법, STUBON → CreateBranchPort.

## 6. 설계 REV만으로 변환 (2026-11-03, 변환기 v02) [C: 5444-101WM-PIPE#.rev 구조 스캔]
- 원본은 클라우드로 복사하지 않음 → PC에서 `OUTPUT/TECHNICAL/HWO_REV_Structure_Scan_v02.html`로 구조만 추출해 공유.
- 계층: `PIPE <name>` → `PSPOOL <name>-n` / `ETC` / `VALVE` → `TYPE n of BRANCH /<pipe>/Bk` (밸브는 `/CD073` 같은 태그 이름, Branch 표시 없음). STRUCTURE·EQUIPMENT 노드도 섞여 있음.
- HEAD 내용 줄 수가 0줄인 파일 있음 → HEAD/MODL은 다음 키워드 전까지 읽기 (REV 파서 수정).
- 각 부품 노드 = 본체 + **다음 관(leave tube) = 마지막 Cylinder**. BEND/ELBOW: CircTorus [R, r, 각도], 노드 pos = 코너점. TEE는 본체 형상이 거의 없음(중심점 + leave tube). 플랜지 축선 Line = P1–P2.
- 복원 방법: 관·벤드·엘보(정확한 형상)로 체인 → 체인 끝을 마주 보는 쌍으로 연결하고 그 사이 부품을 투영 순서로 채움 → 체인 내부 접점의 TEE는 체인을 나눠 끼움 → 관 없는 플랜지·가스켓 묶음은 축 정렬 순서로.
- 시험(스캔 값으로 재구성한 REV, 713 노드 중 40 PIPE): 부품 466 중 447 연결, 연결 507 중 502 일치(나머지 ≤0.91 mm는 스캔 출력의 행렬 반올림), CAA mock OK. 실제 REV로는 사용자 PC에서 확인 필요.
- 미해결: TEE 분기 Port(P3), OLET, 이어지는 관이 없는 단독 플랜지 19개, Spec·Bore·PPIECE는 REV에 없음.

## 7. 실제 REV 6개 결과(Report CSV, 2026-11-03) 반영 — 변환기 v03
- 입력: 사용자 PC에서 v02 실행 결과 Report CSV(101AM/CM/TM/UM/VM/WM, Line 168, 행 368). 원본 REV는 클라우드로 옮기지 않음.
- v02 문제점: 부품 없는 관 32개(OD 8.65~152, 대부분 밸브 스템·핸들 원기둥을 관으로 오인), 단독 부품 50개, 관 없는 묶음 55개, 같은 Run 이름 중복 46건, Run 이름 "1"(BRANCH 1 of PIPE 형식), Bore=NaN 표시, WARN 사유(Issues) 공란.
- v03 수정 (rev_plan.js):
  1. 반경 규칙으로만 고른 관 → 양 끝이 어떤 부품·관에도 닿지 않고 (길이 <150 또는 r <0.35·몸체 최대반경)이면 몸체(스템·핸들)로 되돌림 (INFO 기록).
  2. 플랜지 관 규칙 완화: r < 몸체 최대반경 & 길이 ≥100 & 몸체 축방향 범위 밖으로 뻗음 → 관 (BG004처럼 r/rmax 0.62 플랜지 대응, 밸브 몸통 원기둥 오인은 배제).
  3. 같은 BRANCH의 관 반경과 같은 마지막 원기둥 → 관 (OLET·UNION).
  4. 관 없는 부품 묶음: 면간 거리(부품 길이) 기준 union-find로 묶음 (밸브 사이 플랜지 분리 방지).
  5. 단독 부품 메시지에 위치·그룹, 브랜치 전체가 부품 하나면 INFO.
  6. Run 이름 중복 → " #2" 부여, "BRANCH n of PIPE" → /PIPE/Bn, Bore 공란, .hnb RUN Bore NaN→0, 관 없는 Run OD 출처 "— (관 없는 묶음)".
- 재구성 REV(101WM) 비교 v02→v03: Rigid pipe 143→158, 연결 506→547(위치·방향 모두 일치, 최대 0.912 mm = 스캔 소수 5자리 반올림), 단독 부품 19→6, 부품 없는 관 14→2, 중복 Run 15→0, WARN Line 9→2. CAA mock OK.
- 남은 단독 6: 브랜치에 플랜지 하나뿐 2(정상), OLET 위 계기(/CD241 등) 3, /HC051 밸브 1. 남은 부품 없는 관 2(AV117, IG120)는 실제 관일 가능성.
- 산출물: OUTPUT/DEMO/HWO_AVEVA_REV_DATAL_to_CATIA_Native_Piping_Converter_v03_CATIA-UI.html
