```text
Source File: Source/win_b64.doc (CAA C++ Encyclopedia, 3DEXPERIENCE R2026x, English + generated/refman)
Source Type: HTML documentation set
Source Version: refman mtime 2025-08 (CATStrUseItf), install idx 2026-08-27
Scan Status: PARTIALLY_INDEXED (DEEP_INDEXED for SFD create/import scope + SRS + B-Rep read) · UPDATED 2026-10-31 (v05 STEP model)
Scan Date: 2026-10-30
Last Deep Scan Date: 2026-10-31
Topics: SFD Panel/Stiffener creation, GSD ref geometry, UI-active part, Knowledge params, Update/Delete, Add-in, Imakefile modules
Keywords: CAA, SFD, Structure Functional Design, CATStrUseItf, CATISfdUseFunctionFactory, CATIStrUseProfileCrv, CATIStrUseSectionMngt, CATIGSMUseFactory, CATIAfrGeneralWksAddin, Stiffener on curve, Carling
```

# CAA SFD / GSD Deep Index (R2026x) — HWO SFD Import용

## 0. 문서 세트 구조 (재스캔하지 않도록 기록)
- `English/CAASfdFuncDesign/` : **SFD C++ Use Case** (CreatePanel, CreateStiffener, CreateStiffenerOnCrv, CreateMember, Edit*, Opening, Slot, Flange, Endcut, Seam, Break, Generalities)
- `English/CAAScdSfdSFDesign/` : SFD **스크립트(VB/EKL)** Use Case와 3dxml 샘플 (C++ 아님)
- `English/CAASddDetDesign/` : SDD
- `English/CAAMmrMecMod/` : Mechanical Modeler (UI-active object `CAAMmrUcGetUIActiveObjectCmd.htm`, applicative attributes)
- `generated/refman/<Framework>/interface_*.htm` : API 레퍼런스. 각 페이지 하단에 **"include the module: X"**(Imakefile 모듈명)
- `generated/refman/L1Class.txt` : **전체 메서드 시그니처 인덱스** (`Framework Class::Method(args)`) ← 시그니처 조회 1순위
- `generated/refman/visidx.txt.htm` : `Name|kind|path|desc` 인덱스 ← 클래스명으로 페이지 경로 조회
- 설치 refman 중 SFD 관련: `CATStrUseItf`(SFD/SDD 공용), `CATGSMUseItf`. CATSfdUseItf 같은 별도 프레임워크는 없음

## 1. SFD 생성 API (Confirmed)
| 용도 | API | 비고 |
|---|---|---|
| Part → SFD | `CATISfdUsePart_var = mechanicalPart`; `GetPanels(list)`, `GetMembers`, `IsSFDSystem(CATSfdDiscipline&,CATUnicodeString&)`, `SetAsSFDSystem` | enum CATSfdDiscipline: SfdSetDisciplineOK, SfdDisciplineAlreadyStructure, SfdWorkbenchNotStructure … (CATSfdUseDiscipline.h) |
| Panel 생성 | `CATISfdUseFunctionFactory_var = container; CreatePanel(dest, CATISfdUsePanel_var&, CATBoolean concave=FALSE)` | CreateMember, CreateSketchBasedPanel/Plate도 있음 |
| Panel 속성 | `CATIStrUsePanelSurf::SetSupport`, `CATIStrUsePlateExtrusionMngt::GetThickness/GetOffset/SetOffsetMode/SetThrowOrientation`, `CATIStrUsePanelLimitMngt::SetLimitingObject(obj,occ,occ,"")` 다음에 반드시 `SetOrientation(StrUnknownOrientation,-1)` 호출 (필요하면 `InvertLimit(-1)`) | Category 기본값 "SldPanel" |
| Plate 생성 | `CATISfdUsePlatesMngt::SetCuttingElements(list)` → `Run()` (CATTry 권장) → `GetPlates` | |
| Stiffener | `CATIStrUseStiffenerMngt(panel)::AddStiffener(CATBaseUnknown_var&)` → `CATIStrUseProfileType::SetType(catStrProfileCrv / catStrProfileSurfSurf …)` | |
| On-curve | `CATIStrUseProfileCrv::SetReference(panel DMS)` (**DMS 지정 필수**), `SetCurve(curve)`, `GetCurveOffset` | DMS = `CATIStrUsePlate::GetDelimitedSupport` |
| Surf-Surf | `CATIStrUseProfileSurfSurf::SetFirstSurface(DMS)`, `SetSecondSurface(plane)` | |
| Section | `CATIStrUseSectionMngt::SetSectionName` (DB 조회 → SectionProxy 생성), `SetAnchorPoint` (legal: catStrWebSideLeft, catStrWebCenter, catStrBottomCenter …), `SetWebOrientation(CATStrOrientation&, CATBaseUnknown_var&)`, `SetFlangeOrientation`, `SetAngleMode(catStrNormalToPlate / catStrParallelToWebSupport)` | |
| 공통 | `CATIStrUseCategoryMngt::SetCategory(cat, force=FALSE)` (alias를 재설정하므로 이름은 그 뒤에 지정), `SetAutomaticName(FALSE)`, `SetName`; `CATIStrUseMaterialMngt::SetMaterial("Steel A42")` | |
| Limit | `CATIStrUseProfileLimitMngt::SetLimitingObject(CATStrProfileExtremity, feat)`, `SetLimitType`, `ExplicitLimits` | |
| enum CATStrOrientation | StrInvert/Unknown/Same, `StrGlobalOrientation_Xp/Xm/Yp/Ym/Zp/Zm`, Inside/Outside, L/T In/Outboard | CATStrUseOrientation.h |

## 2. GSD / Mechanical / Knowledge (Confirmed)
- `CATIGSMUseFactory`: Factory는 집계를 하지 않음 → `CATIGSMUseProceduralView::InsertInProceduralView(father, setCurrent, before)` 후 Update 필요
  - `CreatePlane(A,B,C,D : CATICkeParm_var)` → CATIGSMUsePlaneEquation_var · `CreatePlane(double* root,U,V)` → explicit
  - `CreatePoint(x,y,z : CATICkeParm_var)` → CATIGSMUsePointCoord_var · `CreatePoint(double*)` → explicit
  - `CreateLine(pt1, pt2, support)` → CATIGSMUseLinePtPt_var · `CreateLinePtPt(double*,double*)` → explicit
- `CATIMmiUseSetFactory` (spec container 구현): `CreateGeometricalSet(name, dest, oSet, pos=-1)`
- `CATIMmiMechanicalFeature::GetPrtContainer / GetMechanicalPart`, `CATIMmiPrtContainer::GetMechanicalPart`
- `CATIMmiUseGeometricalElement::GetGeomCharacteristicPoints(center, low, high)`: BBox이며 실제보다 클 수 있음
- `CATICkeParmFactory_var fact = container`: `CreateLength(name, value **in meters**)`, `CreateReal`, `CreateString` → 반드시 `CATIParmPublisher::AppendElement`로 집계해야 함
- `CATICkeParm::ValuateReal("10mm")`, `Valuate(double MKS)`
- `DataCommonProtocolServices::Update/IsUpToDate/CanDelete/Delete(CATIUseEntity*)`

## 3. Interactive / Add-in (Confirmed)
- UI-active: `CATFrmEditor::GetCurrentEditor()->GetUIActiveObject()` (CATPathElement, AddRef 없음) → `InitToLeafElement(); NextFatherElement()` → `CATIMmiUsePrtPart`로 MechanicalPart인지 확인
- PLM 컴포넌트: `CATPLMComponentInterfacesServices::GetPLMComponentOf(obj, CATIPLMComponent_var&)`, `GetEditedRootPLMComponents(editor, list)`
- Add-in: `CATIAfrGeneralWksAddin` (AfrInterfaces, module **CATAfrItf**) = CATIWorkbenchAddin::CreateCommands/CreateToolbars. SFD 전용 add-in 인터페이스는 이 문서 세트에서 확인되지 않음
- Undo: `CATStateCommand::GetGlobalUndo`, `CATUndoableCommand`. 명시적 transaction API는 이 문서 세트에서 확인되지 않음

## 4. Imakefile 모듈 (refman 문구 기준, Confirmed)
CATStrUseItf · CATGSMUseItf · CATMecModUseItf · CATMecModLiveUseItf · KnowledgeItf · DataCommonProtocolUse · ObjectModelerSystem · CATPLMComponentInterfaces · CATProductStructureInterfaces · CATAfrFoundation · CATAfrItf · CATVisItf · CATDialogEngine · CATMathematics

## 5. 미확인 (Estimate)
- `CATIGSMUseFactory_var = container`로 QI가 되는지
- SFD 객체의 CATIParmPublisher 구현 여부
- GetGeomCharacteristicPoints의 좌표 단위
- IsSFDSystem 진단값의 정상 범위

## 6. 미스캔 영역 (필요할 때만 추가 Deep Index)
- CAASfdUcCreateMember / Opening / Slot / Flange / Endcut / Break  (EditStiffener·EditPanel·Seam·Navigate·SketchBasedPanel은 2026-10-30에 스캔 완료 → 8절)
- CAASddDetDesign 전체 (SDD 단계)
- CAAScdSfdSFDesign (스크립트)

## 7. 사용한 결과물
- OUTPUT/TECHNICAL/HWOSfdImport_CAA_v02.zip (HWOSfdApiBridge v02, CAA_MAPPING_v02.md)


## 8. 추가 Deep Index (2026-10-30, CAA v02 검증)
### 8-1. Deprecated (R418)
- `CATIStrUsePanelSurf::SetSupport(CATIMmiMechanicalFeature_var&)`, `GetSupport(1인자)` → 대체: `SetSupport/GetSupport(CATBaseUnknown_var&, CATIPLMNavOccurrence_var&, CATIPLMNavOccurrence_var&)`
- `CATIStrUsePanelLimitMngt::SetLimitingObject(obj, idx, orient, limitType, key)` → 대체: `SetLimitingObject(obj, occ, occ, key, idx=-1)` + `SetOrientation` + `SetLimitType`
- 현행(비 Deprecated): `CATIStrUseProfileCrv::SetReference/SetCurve`(1인자, 3인자), `CATIStrUseProfileSurfSurf::SetFirst/SecondSurface`(1인자는 SFD 전용, 3인자는 SFD/SDD 겸용)

### 8-2. Stiffener SurfSurf (Grid 연동의 표준 방식) [C] UC CreateStiffener / EditStiffener
- `AddStiffener` → `CATIStrUseProfileType::SetType(catStrProfileSurfSurf)` → `CATIStrUseProfileSurfSurf::SetFirstSurface(패널 DMS)` (**DMS 필수**), `SetSecondSurface(SRS 평면 "LONG.n")`, `GetFirstOffset/GetSecondOffset`(CATICkeParm)
- Section: `SetSectionName`, `SetAnchorPoint`(legal: catStrBottomLeft/Center/Right, catStrCenterLeft/Center/Right, catStrTopLeft/Center/Right, catStrGravity, catStrWebSideLeft, catStrWebCenter, catStrWebSideRight, catStrWebCenterRight, catStrWebCenterLeft), `SetWebOrientation/SetFlangeOrientation(CATStrOrientation, ctx)`, `SetAngleMode(catStrNormalToPlate)`, `SetWebAnchorPointOffsetMode(catStrPlateFace | catStrNeutralFibre)`, `InvertWebOrientation/InvertFlangeOrientation`
- Limit: `CATIStrUseProfileLimitMngt::SetLimitingObject(catStrProfileStart/End, feat)`, `SetLimitType(catStrProfileLimitWeld | ShortPoint | LongPoint | ...)`, `GetOffset/GetNormalOffset`, `Set/GetSolutionIndex`
- Category 예: "Deck Longitudinal Stiffener" (Edit UC에서는 기본값 "SldStiffener")

### 8-3. Panel 두께 [C]
- enum CATStrPlateOffsetMode: catStrPlateOffset(사용자 Offset) / catStrPlateCenter(0.5t) / catStrPlateFlush
- `SetThrowOrientation(CATStrOrientation[, occ])`, `ReverseThrowOrientation`, `GetThicknessDetails`

### 8-4. Space Reference System (SRS) [C] (module **CATSrsUseItf**)
- 기준면 이름: `DECK.n`, `LONG.n`(음수 가능 `LONG.-15`), `CROSS.n`. SFD Support/Limit/Stiffener 두 번째 Surface로 사용
- 생성: `CATSrsUseInstantiateServiceL0::CreateSrsPartFactory` → `CATISrsUsePartFactory::CreateSpaceReferenceSystem(env, attrRef, attrRepRef, oProduct)` → `CATISrsUsePart::CreatePlaneSystems(prefix[], orientation[], symmetry[], spacing[], directionName[], oGridSets)`
- 조회: `CATISrsUsePart::GetGridSets/GetOrigin/SetOrigin/GetMidShip/GetCentreLine/GetReferenceSurface/GetBoundingBox/SetSpecialPlane`; `CATISrsUseGridSet::GetGroupFaces(after,before,offsetsAfter,offsetsBefore)/GetFacesOfGroup/AddGridFace(offset)/GetNamingPrefix/IsSymmetric`; `CATISrsUseGridFace::Get/SetShortName, Get/SetOrientation`
- 좌표 변환: `CATSrsUseInstantiateService::CreateSrsCoordinateConverter` → `CATISrsUseCoordinateConverter::ConvertAbsoluteCoordToSrsCoord(CATMathPoint mm, list)` (출력 순서 CROSS, LONG, DECK; "평면명 + 거리"), `ConvertSrsCoordToAbsoluteCoord`
- SFD Part 쪽: `CATIRfgUsePart::GetPlaneSystems/GetProjectData/GetCentreLinePlane/GetMidShipPlane/GetHull`
- 간격 Setter는 refman에서 확인되지 않음(❓) → SRS 앱에서 하는 작업으로 추정
- 샘플 helper(공개 API 아님): `CAASfdNavigationServices::GetReferencePlaneFromAlias(part, "LONG.1", plane)`, `GetMechanicalPartFromProduct`, `CAASfdModelServices::UpdateAll`, `CAASfdGeneralServices::SaveAll` → 소스는 CAADoc `CAAStructureFuncDesign.edu`에 있음

### 8-5. GSD 시그니처 원문 확인 [C]
- `CreatePlane(CATICkeParm_var A,B,C,D)`, `CreatePoint(CATICkeParm_var x,y,z)`, `CreateLine(feat,feat,feat support)`, `CreateIntersect(feat,feat,CATBoolean,int)`, `InsertInProceduralView(father=NULL_var, bSetAsCurrent=TRUE, before=NULL_var)` + Update 필요
- GSD 전용 Add-in: `CATIShapeDesignWorkshopAddin`

### 8-6. 검증 결과물
- OUTPUT/TECHNICAL/HWOSfdImport_CAA_Verification_v01.md
- OUTPUT/TECHNICAL/HWOSfdImport_CAA_v03.zip, HWOSfdImport_CAA_MAPPING_v03.md (검증 반영 + SRS/SurfSurf 구현, refman stub 컴파일 통과)

## 9. 미지원 기능 API 조사 (2026-10-30, 목업 v01용)
- Scan Status: Partial (Use Case 원문의 인터페이스·메서드 이름만 추출, refman 시그니처 미확인)
- Source File: CAASfdFuncDesign/CAASfdUc{CreateSketchBasedPanel,SeamPanel,CreateOpeningOnPanel,CreateMember,CreateSlot,CreateEndcut,CreateFlange,TestActionRuleExecutionfromProduct}.htm, CAASddDetDesign/CAASddUc{CreateBracket,CreateSlot,CreateEndcut,CreateScallop}.htm, CAAScdSddSDDesign/CAAScdSddUcTestCollar.htm
- [Confirmed] CreateSketchBasedPanel(part, obj, mode): 3=Bracket on 3D Axis, 4=Bracket on Plate-Stiffener, 5=Sketch Based Panel, 6=Bracket on Multi Limits; CATIStrUseSketchBasedPanelMngt::SetContour("<KB contour name>")
- [Confirmed] Seam: CATIStrUsePanelLimitMngt::SetLimitType/SetLimitingObject(4인자)/InvertLimit/SetOrientation + CATISfdUsePlatesMngt::Run; SetSupport(plane, NULL_var, NULL_var)
- [Confirmed] Opening: CATIStrUseOpeningMngt(GetAvailableStandardContours, GetAvailableStandardPositioningStrategies, GetOpenings), CATIStrUseOpeningStandard::SetContourAndPosStrategy, CATIStrUseOpeningsMgr::GetStandardContourParms, CATIStrUseRefOffset::SetSpecification; CreateOpening은 샘플 함수(공개 API 아님)
- [Confirmed] Member: CATISfdUseFunctionFactory::CreateMember(geomSet, member) — PtLength/PtLimit/PtPt/Surf2Curves/SurfSurf; CATIStrUseProfilePtPt::SetStartPoint/SetEndPoint; CATISfdUseMember
- [Confirmed] Slot/Collar: CATIStrUseSlotMngt::AddSlot/GetSlots, CATIStrUseCollarMngt::AddCollar/RemoveCollar
- [Confirmed] Endcut: CATIStrUseEndcutMngt::AddEndcut(catStrProfileStart|End, endcut), CATIStrUseEndcut::InitByName("WT_snipe_straight")
- [Confirmed] Flange: CATIStrUseFlangeMngt::AddFlange/GetFlanges, CATIStrUseFlange::SetEdges/SetType/SetFlangeStartLimit
- [Confirmed] SDD Bracket: CATISddUseBracket / CATISddUseProductBracket (SetContour, SetLimitingObject, SetThrowOrientation)
- [Confirmed] Action Rules: CATIStrUseActionRules
- Output: OUTPUT/DEMO/HWO_SFD_Unsupported_Features_Mockup_v01_CATIA-UI.html

## 10. SDD 생성 경로 (2026-10-30, v04)
- Scan Status: Partial — Source File: CAASddDetDesign/CAASddUc{Generalities,CreatePanel,CreatePlate,CreateStiffener,CreateStiffenerOnCrv,CreateMember}.htm; generated/refman/CATStrUseItf: CATISddUseProductFactory(Ext), CATISddUseProductPanel/Plate/Stiffener, CATISddUsePlatesMngt, CATISddUsePanelLimitDetailMngt, CATSddPanelLimitDetailLevel, CATIStrUsePanelSurf, CATIStrUsePanelLimitMngt, CATIStrUseProfileCrv, CATIStrUseProfileSurfSurf, CATIStrUseProfileLimitMngt, CATIStrUseStiffenerMngt, CATISddUseSupportPlateMngt
- [Confirmed] CATISddUseProductFactoryExt::CreateProductPanel(CATISddUseProductPanel_var&); CATISddUseProductFactory::CreateProductPlate/CreateProductMember/CreateProductBracket(…, CATStrUseBracketPositionMode) — QI on root product occurrence
- [Confirmed] CATIStrUsePanelSurf::SetSupport(support, ctxOfSupport, ctxOfPanel): context NULL_var only if support is in the same part (SDD: SRS product / panel product)
- [Confirmed] CATIStrUsePanelLimitMngt::SetLimitingObject(obj, ctxObj, ctxPanel, key, idx=-1) (ctx NULL_var in SFD)
- [Confirmed] Stiffener: CATIStrUseStiffenerMngt on ROOT → AddStiffener → CATISddUseProductStiffener::GetStiffener; SetFirstSurface(panel/plate function, its product, stiffener product); SetSecondSurface(plane, plane product, stiffener product); CATIStrUseProfileLimitMngt::ExplicitLimits(iExtr=undefined) "needed in SDD"
- [Confirmed] On Curve: SetReference(plate, plate product, stf product), SetCurve(line, line product, stf product)
- [Confirmed] Material on product (CATIStrUseMaterialMngt_var = product); CATISddUsePlatesMngt on product: SetCuttingElements → Run (CATTry); SetLimitDetailLevel(catSddPanelLimitCoarseLevel)
- [Confirmed] Sample services (CAADoc CAAStructureDetDesign.edu): CAASddGeneralServices InitSession/OpenProduct/SaveAll/CloseSession, CAASddNavigationServices FindProductFromTitle/GetMechanicalPartFromProduct/GetReferencePlaneFromAlias, CAASddModelServices::UpdateAll
- Output: OUTPUT/TECHNICAL/HWOSfdImport_CAA_v04.zip, HWOSfdImport_CAA_MAPPING_v04_SDD.md

## 11. STEP 모델 Import · B-Rep 읽기 (2026-10-31, v05 C 방식)
- Scan Status: Partial — Source File: generated/refman/L1Class.txt, visidx.txt.htm, DataExchangeKernelItf.htm, DataExchangeBaseRepsItf.htm, CATDataExchControlUseItf.htm, GMModelInterfaces/{CATFace,CATTopObject,CATLoop,CATEdge,CATDomain,CATTopology,CATBody,CATLocation}, GeometricObjects/{CATGeometricType,CATPlane,CATElementarySurface,CATCylinder,CATPoint,CATEdgeCurve}, PLMModelerBaseInterfaces/CATIMovable, CATMecModLiveUseItf/CATIPartRequest, CATMecModUseItf/CATIMmiUseGeometricalElement, CATPLMComponentInterfaces/CATIPLMNavOccurrence
- [Confirmed] STEP 파일 import용 공개 CAA API 없음. CATIExchange*(DataExchange*Itf)는 변환기 *구현* 쪽 인터페이스이고, CATIDECProductToProduct 등(CATDataExchControlUseItf)은 제품 변환용, CATIMmiUseCreateImport는 Part 간 형상 import용 → STEP Import는 표준 기능으로 하고 CAA는 결과 B-Rep을 읽음
- [Confirmed] 선택: CATFrmEditor::GetCSO → CATCSO::InitElementList/NextElement/GetSize (AfrFoundation)
- [Confirmed] 트리: CATIPLMNavOccurrence::ListChildren / ListRepChildren / GetRelatedReference / GetFather; CATIPLMNavRepOccurrence::RetrieveApplicativeContainer(CATUnicodeString&, IID&, void**) — 컨테이너 이름 "CATPrtCont"는 [E]
- [Confirmed] CATIPartRequest::GetSolidBodies / GetSurfBodies / GetAllBodies / GetMainBody(context, …), 기본 context = "MfDefault3DView"; GetSolidBodies는 Part 바로 아래 root Body만 (operated Body, OGS 안 Body 제외)
- [Confirmed] CATIMmiUseGeometricalElement::GetBodyResult(CATBody_var&); CATIMmiUseBodyContent::GetMechanicalFeatures
- [Confirmed] CGM 토폴로지 (module **CATGMModelInterfaces**): CATTopology::GetAllCells(list, dim) / GetAllDomains; CATTopObject::GetNbDomains / GetDomain(i, CATLocation*) (CATLocationOuter/Inner/full/In3DSpace, CATTopDefine.h); CATDomain::GetNbCellUses / GetCell(i, CATOrientation*) / GetLowDimension; CATEdge::GetVertices / GetCurve / GetVerticesParamsOnEdgeCurve; CATVertex::GetPoint; CATFace::GetSurface / EvalNormal / EstimateCenterParam
- [Confirmed] 기하 (module **CATGMGeometricInterfaces**): CATICGMUnknown::IsATypeOf(CATGeometricType) — CATPlaneType, CATCylinderType, CATLineType, CATCircleType (CATGeometryType.h); CATPlane::GetNormal; CATElementarySurface::GetAxis(o, d1, d2, d3); CATCylinder::GetRadius; CATEdgeCurve::GetRefCurve; CATCurve::CreateParam(double, CATCrvParam&) / EvalPoint; CATCrvParam::GetParam; CATPoint::GetCoord
- [Confirmed] 위치: CATIMovable::GetAbsPosition(CATMathTransformation&) / GetPosition(context) (module **CATPLMModelerBaseInterfaces**) — occurrence에 구현되어 있는지는 [E]
- [Confirmed] 수학: CATMathTransformation::GetMatrix / GetVector, CATMath3x3Matrix::GetCoef(9개, 순서 [E])
- Output: OUTPUT/TECHNICAL/HWOSfdImport_CAA_v05.zip, HWOSfdImport_CAA_MAPPING_v05_STEP.md

## 12. Section 카탈로그 생성용 API 조사 (2026-11-11, Profile Section Catalog)
- Scan Status: Partial — Source File: generated/refman/L1Class.txt (시그니처 인덱스만, refman 본문·Use Case 미확인)
- [Confirmed 시그니처] 사용 측: CATIStrUseSectionMngt::SetSectionName/GetSectionName/GetParameter/SetAnchorPoint, CATIStrUseSectionMngtExt::SetParametricSection(str,str,str)/GetParametricSection/SetSectionName(str,str)
- [Confirmed 시그니처] 범용 생성 블록: CATIPrdRepresentationReferenceFactory::Create3DShape(CATIType_var, attrs, CATIPsiRepresentationReference*&, …) (ProductStructureUseItf, CATPrdFactory::CreatePrdFactory), CATISktUseSketchFactory::CreateSketch, CATISktUseSketch::AttachToPlane, CATISktUse2DWFFactory::CreateLine/CreatePoint/CreateCenterCircle/CreateArc, CATISktUse2DConstraintFactory::CreateConstraint (CATSketcherUseItf), CATICkeParmFactory::CreateLength/CreateString/CreateDimension, CATICkeRelationFactory::CreateDesignTable(…, CATIPsiRepresentationReference_var&, …)/CreateFormula, CATIDesignTable::AddAssociation/AutomaticAssociations/ConfigurationRow, CATAdpMaturityServices::ApplyMaturityTransition, CATAdpOpenSaveServices::Save, CATIPLMNewEnginePublic::SetType/StartNew (CATPLMUIInterfaces)
- [미발견] Structure Section 전용 Reference 생성 API, Section Standard 속성 전용 Setter, Simplified Representation·Anchor Point 정의 API, Components Family 생성·Resolve API ("Family" 검색 결과 없음)
- [Estimate] Create3DShape에 Structure Section PLM 타입을 넘겨 생성 가능한지, Section Key = Feature 이름 변경(별칭)으로 되는지

## 13. Opening · Slot · Endcut · Polyline 시그니처 확인 (2026-11-19, HWOSchemeImport v01) — Status: UPDATED
- Source File: generated/refman/L1Class.txt, CATStrUseItf/interface_CATIStrUse{OpeningMngt,OpeningStandard,Opening3DObject,OpeningExtrusionMngt,OpeningsMgr,SlotMngt,Slot,EndcutMngt,Endcut,DetailFeature,RefOffset,PlateExtrusionMngt}.htm, interface_CATISfdUseFunctionFactory.htm, enum_CATStrOpeningCreationMode.htm, CATGSMUseItf/interface_CATIGSMUseFactory.htm
- [Confirmed] CATISfdUseFunctionFactory::CreatePanel(dest, panel, iConcaveMode=FALSE) — TRUE = Concave Limit(advanced), FALSE = Split(basic); CreateSketchBasedPanel/Plate(dest, obj, iPositionMode 3/4/5/6)
- [Confirmed] CATIStrUseOpeningMngt::AddOpening(op) / AddOpening(op, CATStrOpeningCreationMode&), GetAvailableStandardContours, GetAvailableStandardPositioningStrategies, GetOpenings(list, type 0~3), RemoveOpening — Panel/Plate/Profile 구현
- [Confirmed] enum CATStrOpeningCreationMode: Undefined, OutputProfile, 3DObject, Standard, PartDesign, Slot(SFD는 정의만), Scallop, Pattern, Custom
- [Confirmed] CATIStrUseOpening3DObject::SetIntersectingElement(feat) / (feat, occ, occ); CATIStrUseOpeningExtrusionMngt::Set/GetExtrusionMode (Normal / Directional)
- [Confirmed] CATIStrUseOpeningStandard::SetContourAndPosStrategy(contourType "Str_Round/Str_Rect/Str_Oblong/Catalog", contourName, params(volatile, OpeningsMgr::GetStandardContourParms), posStrategy, posParams), SetOffsetOffsetPosStratParms / SetMidDistOffsetPosStratParms / SetSpacingOffsetPosStratParms(… anchor legal values), SetDirection(line|plane), SetLimitMode
- [Confirmed] CATIStrUseSlotMngt::AddSlot/GetSlots/RemoveSlot (Panel/Plate/Profile); CATIStrUseSlot::Set/GetPenetratingProfile, SetPenetratingCompositeProfile(web, flange), SetOrientation(int), SetSectionName, SetSlotVerticalOrientation
- [Confirmed] CATIStrUseEndcutMngt::AddEndcut/GetEndcut/RemoveEndcut(CATStrProfileExtremity 1 start 2 end, …); limit가 있으면 ShortPoint endcut 자동 생성
- [Confirmed] CATIStrUseDetailFeature: InitByName(Endcut Table 첫 열 이름), InitFromUdf(udf, withLink), SetName/SetType/SetParameters(persistent)/GetParameters, CreateSlotContourBody, Get_SlotContour
- [Confirmed] CATIStrUsePlateExtrusionMngt는 Plate·Panel 모두 구현 (GetThickness, SetThrowOrientation(o) / (o, ctx), GetThicknessDetails)
- [Confirmed] CATIGSMUseFactory::CreatePolyline() / CreatePolyline(points, CATCkeListOf(Parm) radius, support) → CATIGSMUsePolyline::InsertElement(feat, int) / SetPoint / SetRadius / SetClosure(CATBoolean); CreateAssemble(list, devUser, connex) → CATIGSMUseAssemble_var; CreatePoint(double*) → CATIGSMUsePoint_var; CreateLinePtPt(double*, double*)
- [Confirmed] CATIStrUseFlangeMngt::AddFlange/GetFlanges/RemoveFlange, CATIStrUseFlange::SetEdges(list)/SetType(CATStrFlangeType); CATIStrUseCollarMngt::AddCollar; CATIStrUseScallopMngt::AddScallop/GetAvailablePositioningStrategies
- Output: OUTPUT/TECHNICAL/HWOSchemeImport_CAA_v01.zip (HWOSchApiBridge), HWOSchemeImport_CAA_MAPPING_v01.md

## 14. Contour(Sketch) 기반 Plate Limit · 공유 Support + Offset (2026-12-04, HWOStairGen v03) — Status: UPDATED
- Source File: generated/refman/CATStrUseItf/interface_CATIStrUse{PanelLimitMngt,PanelSurf,SketchBasedPanelMngt,SketchBasedDMSMngt}.htm, interface_CATISfdUseSketchBasedPlate.htm, CATSketcherUseItf/interface_CATISktUse{SketchFactory,SketchEditor,2DWFFactory}.htm, English/CAASkiSketcher/CAASkiUcBasicGeometries.htm, L1Class.txt
- [Confirmed] CATIStrUsePanelLimitMngt (SFD panel, SDD panel, SDD plate): "A limit can be: curve / surface"; SetLimitingObject(obj, ctxObj, ctxPanel, key, idx) — obj = surface, curve, plate, profile, CATIMmiUseBRepAccess
- [Confirmed] CATIStrUseSketchBasedPanelMngt = 카탈로그 Contour Product(파라메트릭 스케치) 기반 Plate: SetContour("contour product name"), Set3DAxisSystem, SetLimitingObject, GetContourParameters, ApplyChanges. 임의 다각형용이 아님 (Contour 카탈로그 필요). CATIStrUseSketchBasedDMSMngt::SetSketch는 R418 Deprecated
- [Confirmed] CATIStrUsePanelSurf::GetSupportOffset(CATICkeParm_var&) — "offset applied on the user support … used by the CanonicMoldedSurface"; SetSupport(support, ctxSupport, ctxPanel)
- [Confirmed] Sketch 생성: CATISktUseSketchFactory (QI on CATPrtCont) ::CreateSketch(support=NULL_var, userType) / CreateSketch(const double origin[3], H[3], V[3], userType) → CATIMmiMechanicalFeature_var
- [Confirmed] CATISktUseSketchEditor::OpenEdition(int=0) / CloseEdition(int=0,int=0) / Evaluate / SaveEdition (UC는 구 CATISktUseSketch::OpenEdition 표기)
- [Confirmed] CATISktUse2DWFFactory (QI on sketch): CreatePoint(const double*), CreateLine(start,end), CreatePolyline(nPoints, pts, isClosed), CreateContour; CATISktUse2DCurve::SetStartPoint/SetEndPoint(CATISktUse2DPoint_var) — UC: 점 + 선 + 연결로 닫힌 프로파일
- [Confirmed] CATIMmiUseBasicInsertion::InsertInside / InsertAfter (CATMecModUseItf)
- Module: CATSketcherUseItf (IdentityCard prerequisite CATSketcherUseItf)
- [Estimate → 첫 실행 확인] 닫힌 Contour 1개를 Limit으로 주면 경계 전체로 동작 / StrUnknownOrientation이 안쪽을 남김 / Support Offset +가 평면 법선 방향
- 적용: HWOStairGen v03 — 기본 계단 평면 109 → 3 (법선 방향별 원점 평면) + Plate당 Contour Sketch 1개. Fallback 환경변수 HWO_STAIR_PLATE_LIMITS=planes, HWO_STAIR_SUPPORT=plane, HWO_STAIR_SUPPORT_OFFSET_SIGN=-1
- Output: C:\CAA_WS\HWO_R2026x\HWOStairGen (v03)

## 15. Sketch on support (v04, 2026-12-04) — status: UPDATED (build/run not yet verified)
- 출처: refman L1Class.txt, CATSketcherUseItf/interface_CATISktUseSketch_29513.htm (R2026x B428)
- `CATISktUseSketchFactory::CreateSketch(CATBaseUnknown_var& iSupport, int)` — 평면 support 위에 sketch 생성 (QI on CATPrtCont)
- `CATISktUseSketchFactory::CreateSketch(double[3] origin, double[3] H, double[3] V, int)` — 위치만 지정 (support 없음, v03 방식)
- `CATISktUseSketch::GetAxisData(oRootPoint, oHAxis, oVAxis)` — sketch의 공간 위치(원점/H/V) 반환
- `CATISktUseSketch::AttachToPlane(CATBaseUnknown_var&, iKeepRelativOrientation=0, iSlidingMode=-1)` — 기존 sketch에 planar support 지정 (Sliding)
- `CATISktUseSketch::GetPlanarSupport(CATIMmiMechanicalFeature_var&)`, `SetAxisData`, `GetAbsolute2DAxis`, `GetProfile`
- HWOStairGen v04 적용: plate support plane(plate 자신의 평면) → CreateSketch(support) → GetAxisData → 3D 꼭짓점을 sketch H/V로 투영해 2D 좌표 → closed polyline → plate limit
- 미확인: GetAxisData 단위(mm 가정), axis가 update 전에 유효한지(실패 시 Update 후 재조회하도록 구현)

## 16. GSD 원통 · 방향 · Dialog Tab (2026-12-04, HWOMidshipGen v01) — Status: UPDATED
- Source File: generated/refman/L1Class.txt, CATGSMUseItf/interface_CATIGSMUseFactory_23619.htm, Dialog/class_CATDlg{TabContainer,TabPage,PushButton}.htm
- [Confirmed] `CATIGSMUseFactory::CreateCylinder(CATIMmiMechanicalFeature_var iCenter(point/vertex), CATIGSMUseDirection_var, CATICkeParm_var radius, len1, len2, CATBoolean orientation)` → CATIGSMUseCylinder_var (len1+len2 = 높이)
- [Confirmed] `CreateDirection(CATIMmiMechanicalFeature_var line|plane)` / `CreateDirection(CATICkeParm_var X, Y, Z)` → CATIGSMUseDirection_var ("literal value" 성분; Real 파라미터는 [E])
- [Confirmed] `CreateExtrude(profile, CATIGSMUseDirection_var, len1, len2, CATBoolean)` → CATIGSMUseExtrude_var (곡선 Support용, v01은 미사용)
- [Confirmed] `CATDlgTabContainer(CATDialog*, CATString&, style)`, `CATDlgTabPage(CATDlgTabContainer*, CATString&, CATDlgGridLayout)`, `CATDlgPushButton(CATDialog*, CATString&, style)::GetPushBActivateNotification`, `CATDlgDialog::SetOKSensitivity/SetAPPLYSensitivity(CATULong)` — 모듈 DI0PANV2
- 참고: L1Class.txt는 const를 표기하지 않음 (interface 페이지 원문에는 const 있음) → stub은 non-const 참조로 엄격 검사
- Output: OUTPUT/TECHNICAL/HWOMidshipGen_CAA_v01.zip, HWOMidshipGen_CAA_MAPPING_v01.md
