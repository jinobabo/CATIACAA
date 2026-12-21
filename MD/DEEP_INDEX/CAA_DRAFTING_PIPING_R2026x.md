# CAA Drafting + Piping 조회 Deep Index (R2026x) — HWO 배관 설치도 자동화용

```text
Source File: Source/win_b64.doc/generated/refman/L1Class.txt ; refman/DraftingUseItf.htm, CATDraftingGenUseItf.htm, CATAnnotationUseItf/*, CATPipeTubeDesignUseItf.htm ;
             English/CAADriDrafting/CAADriUc{CreateGenView,CreateGenViewFrom3D,CreateDim,GenViewModification}.htm
Source Version: refman mtime 2025-08, install idx 2026-08-27
Scan Status: DEEP_INDEXED (Drafting 생성 뷰·Annotation·Dimension·Piping 조회 범위)
Scan Date: 2026-11-09
Topics: Generative View 생성, Clipping Box, Text/Leader/Frame, Dimension, 2D 작도 요소, Piping 인스턴스 조회, SRS 좌표 변환
Keywords: CATIDftGenViewFactory, CATIDftGenViewModification, CATIDftGenerSpec, CATIDftBaseAnnotationFactory, CATIDftTextProperties, CATIDftElementWithLeader,
          CATIDftDimensionFactory, CATDimDefinition, CATISktUse2DWFFactory, CATIPipPipeInstance, CATIPipRigidPipeReference, CATIPipAttrAccess, CATISrsUseCoordinateConverter
Output: OUTPUT/TECHNICAL/HWOPipeInstDwg_CAA_v01.zip
```
표기: [C] refman 시그니처·UC 원문 확인 · [D] 문서에서 도출 · [E] 추정(RADE·CATIA에서 확인 필요) · [G] 공개 API 없음

## 1. 도면 진입 [C]
- `CATDftDrawingPLMServices::GetDrawingRoot(CATIPsiRepresentationReference*, CATIDftDrawing**)`, `CreateDrawingRepReference(...)`, `GetAvailableDrawingStandards`, `GetListOfSheetStyles`
- `CATDftGenPLMServices::Load3DDataFromDrawing(CATIPsiRepresentationReference*)` (배치에서 3D 로드)
- `CATIDftDrawing`: GetActiveSheet / GetActiveView / AddSheet(CATIDftSheet**, wchar_t*, CATBoolean) / GetSheets / GetViews
- `CATIDftSheet`: GetViews, GetMainView, GetScale/SetScale, GetFramePoints, CreateView(double*,CATMathPlane,CATDftViewType,CATUnicodeString,CATIDftView**) (비생성 뷰)
- 대화형 [D]: `CATPLMComponentInterfacesServices::GetEditedRootPLMComponents(CATFrmEditor*, list)` → QI `CATIPsiRepresentationReference` → GetDrawingRoot

## 2. Generative View [C]
- Sheet QI `CATIDftGenViewFactory` (UC CAADrwCreateGenView)
  - `CreateFrontView(double* origin2D, CATMathPlane projPlane, CATIUnknownList* links, CATIDftView**, CATUnicodeString style, CATBoolean update, CATDftGenViewProperties*, CATBoolean)`
  - links = `CATOmbObjectInContext::CreateObjectInContext(componentList, NULL, CATIPrdObject_var(root), objCtx)`를 `CATIUnknownListImpl`에 Add
  - `CreateSectionView(origin, CATDftSectionOffset, profile2D, CATMathDirection, parentView, ...)`, `CreateProjectionView`, `CreateSectionViewAlone(...CATMathPlane*...)`, `CreateIsometricView`
- 기존 뷰에서 링크 재사용 [C/D]: `CATIDftView::GetGenerSpec(CATIDftGenerSpec**)` → `GetGenViewLinks(CATIUnknownList**)`, `GetRootOccurrence(CATIPLMNavOccurrence**)`, `GetProjectionPlane(CATMathPlane**)`
- 범위 제한 [C]: view QI `CATIDftGenViewModification::AddClippingBox(CATMathPoint,CATMathPoint,CATMathPoint,CATMathPoint,CATBoolean)` (4점 의미 [E]: 원점 + 3 모서리로 가정), `AddClippingWithProfile`, `SetBox3DOptions`
- 3D 공간 Clipping [C]: `CATIDftGenerSpec::CreateAlone3DSpaceClipping / Set3DSpaceClipping(CATOmbObjectInContext*)`
- 갱신 [C]: `CATIDftGenViewUpdate::Update(DftGenUpdate)`
- 생성 결과 조회 [C]: `CATIDftGenGeomAccess::GetGeneratedItemsFrom3DRepInstance(IID&, CATOmbObjectInContext*, list)`

## 3. Annotation [C]
- view가 `CATIDftBaseAnnotationFactory` 구현 ("a drafting view ... implements this interface"): `CreateText(CATMathPoint2D&, CATIDftText_var&)`, `CreateArrow(head, tail, CATIDftArrow_var&)`, `CreateBalloon`, `CreateTable(pos,rows,cols,..)`, `InstantiateText(template, ..)`, `InstantiateAnnTemplate(..)` (위치 단위 = view coordinates in mm)
- `CATIDftText::SetString(CATUnicodeString&)`, `SetWrappingMode`
- `CATIDftTextProperties` (QI): SetFontSize(double), SetFrameType(DftFrameType: DftNone/DftRectangle/DftSquare/DftCircle/DftScoredCircle/DftDiamond/DftTriangle/DftRightFlag/DftLeftFlag/DftBothFlag/DftOblong/DftEllipse...), SetItalic, SetUnderline, SetJustification, SetAnchorPoint, SetColor
- `CATIDftAnnotation`: SetPosition(double[2], DftAssociativityMode), SetOrientation(double), GetTextBox(4점) ← 겹침 확인
- `CATIDftElementWithLeader::AddLeader(int, double[2], CATIDftLeader**, CATSymbolType)`; `CATIDftLeader::SetTarget(IUnknown*, double[2], int)`, AddPoint, SetSymbolType
- `CATIDftArrow`: AddPoint, SetSymbolType(int, CATDftArrowExtremity), SetTarget
- Ditto(Detail 인스턴스) 생성 API [G]: `CATIDftDitto`는 위치·회전·축척 수정만 있음 → 심볼은 Frame Text·Arrow·2D 요소로 그리거나 템플릿 Text 인스턴스화로 대체

## 4. Dimension [C] (UC CAADrwCreateDim)
- view QI `CATISktUse2DWFFactory` (CATSketcherUseItf): `CreateLine(double*,double*)`, `CreatePoint(double*)` → 2D 작도 요소 (view가 sketch를 상속)
- view QI `CATIDftDimensionFactory`: `CreateDimensionReference(CATBaseUnknown* elem, CATMathPoint2D& pick, ref_var)` → `CreateDimension(CATListPtrCATIDftDimensionReference&, CATDimDefinition*, CATIDrwDimDimension_var&)`
- `CATDimDefinition` 데이터 멤버: DimensionType(CATDrwDimType: DrwDimDistance, DrwDimLength ...), Orientation(CATDrwDimRepresentation: DrwDimAuto ...; 수평·수직 값 이름 [E]), OrientationAngle, OrientationReference, ValueAngle, CumulateMode, HalfDimMode; SetLocationPoint(double*)
- 연속 치수 [C]: `CreateDimSystem(CATIDrwDimDimension*, CATDimSystemDefinition*, ..)`, `CATIDrwDimSystem::AddDimension`
- 생성 형상 대상 치수용 객체 목록 [C]: `CATDftDressUpServices::GetObjectsForDimensioning(CATBaseUnknown*, CATIUnknownList**)`

## 5. Piping 조회 [C] (CATPipeTubeDesignUseItf)
- `CATIPipPipeInstance`: GetReference, GetLogicalObject, GetSpool, GetLinkedSupports(list,..), ListGeometricalBranch
- `CATIPipRigidPipeReference`: GetNumberOfNode, GetCoordinateofNode(CATLISTP(CATMathPoint)&, CATBaseUnknown* context), GetBendRadiusofNode, GetEnds/GetEndPorts, ListBranchPorts
- `CATIPipPartInstance`: GetReference(CATIPipPartReference*&), GetLogicalObject, GetSpool, GetConnectedObject; `CATIPipPartReference::ListPorts`, `GetSubTypePart(CATUnicodeString&)`
- `CATIPipPipingPortRef::GetConstraintElements(CATMathPoint*&, CATMathVector*&, CATMathVector*&)` (Reference 좌표)
- `CATIPipSupportInstance::GetPipeThroughSection(int, CATIPipPipeInstance*&)`
- `CATIPipLogicalLineInstance::GetPhysicalParts(list)`; `CATIPipSpoolInstance::GetMembers`
- 속성 [C]: `CATIPipAttrAccess::ListAttributeNames / GetAttrValue(CATICkeParm*&, name)` → `CATICkeParm::Show()` (속성 이름은 HWO 데이터 모델에 따름 [E])

## 6. 구조 순회·위치 [C]
- `CATIPLMNavOccurrence::ListChildren(CATListPtrCATIPLMNavOccurrence&)`, GetRelatedInstance, GetRelatedReference, GetFather
- `CATIPrdOccurrenceMngt::FromOccurrenceToPathOfInstances(occ, listInst)` → 각 인스턴스 `CATIMovable::GetPosition(CATIMovable_var&)` 곱 = 절대 위치 [D]
- `CATIPLMNavEntity::GetPublicAttributes(names, values)` (PLM_ExternalID 등)

## 7. SRS [C] (CATSrsUseItf, MD/DEEP_INDEX/CAA_SFD_GSD_R2026x.md 8-4절)
- `CATSrsUseInstantiateService::CreateSrsCoordinateConverter(CATISrsUseCoordinateConverter*&)`
- `ConvertAbsoluteCoordToSrsCoord(CATMathPoint& mm, CATLISTV(CATUnicodeString)&)` → 순서 CROSS, LONG, DECK ("평면명 + 거리") / `ConvertSrsCoordToAbsoluteCoord(list, CATMathPoint&)`

## 8. 확인 필요 [E]
- 생성 뷰의 view 좌표가 모델 mm인지(축척 미적용) → Rule `ViewCoordScaled`로 전환 가능하게 구현
- AddClippingBox 4점 의미, CATDrwDimRepresentation 수평/수직 값 이름
- GetCoordinateofNode의 context 인자로 절대 좌표가 나오는지 (아니면 경로 변환 적용)
- CATIPipAttrAccess가 인스턴스와 occurrence 중 어디에 구현되는지
