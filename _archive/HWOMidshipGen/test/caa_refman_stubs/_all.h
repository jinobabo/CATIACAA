// ======================================================================
// Stub CAA headers built from the R2026x refman signatures (Source/win_b64.doc)
// Purpose (HWOMidshipGen v01 = HWOStairGen v02 stubs + HWOSchemeImport v01 GSD/opening stubs + v01 additions): compile-check that the midship CAA layer calls the
// documented methods with documented argument types. NOT the real headers.
// ======================================================================
#pragma once
#include <cstddef>
#include <vector>
typedef long HRESULT;
typedef int CATBoolean;
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#define CATFalse 0
#define S_OK 0L
#define S_FALSE 1L
#define E_FAIL ((HRESULT)0x80004005L)
#define E_NOTIMPL ((HRESULT)0x80004001L)
#define E_INVALIDARG ((HRESULT)0x80070057L)
#define FAILED(h) ((h)<0)
#define SUCCEEDED(h) ((h)>=0)
struct CATBaseUnknown { virtual ~CATBaseUnknown(){} unsigned long Release(){return 0;} };
template<class T> struct Var {
  CATBaseUnknown* p = nullptr;
  Var() {}
  Var(int) {}
  Var(CATBaseUnknown* q) : p(q) {}
  template<class U> Var(const Var<U>& o) : p(o.p) {}
  T* operator->() const { return (T*)p; }
  operator T*() const { return (T*)p; }
  bool operator!() const { return !p; }
  template<class U> bool operator==(const Var<U>& o) const { return p == o.p; }
  template<class U> bool operator!=(const Var<U>& o) const { return p != o.p; }
};
#define NULL_var 0
#define CATLISTV(T) CATList<T>
typedef Var<CATBaseUnknown> CATBaseUnknown_var;
class CATUnicodeString {
public:
  CATUnicodeString(); CATUnicodeString(const char*);
  int GetLengthInChar() const; int SearchSubString(const CATUnicodeString&) const;
  CATUnicodeString SubString(int, int) const; const char* ConvertToChar() const; void BuildFromUTF8(const char*, size_t);
  CATUnicodeString& operator+=(const CATUnicodeString&);
  bool operator==(const CATUnicodeString&) const; bool operator!=(const CATUnicodeString&) const;
};
template<class T> struct CATList { void Append(const T&); int Size() const; T& operator[](int) const; void RemoveAll(); };
typedef CATList<CATUnicodeString> CATListValCATUnicodeString;
typedef CATListValCATUnicodeString CATListOfCATUnicodeString;
typedef CATList<double> CATListOfDouble;
typedef CATList<CATBaseUnknown_var> CATListValCATBaseUnknown_var;
struct CATMathPoint { CATMathPoint(); CATMathPoint(double,double,double); void GetCoord(double*) const; void GetCoord(double&,double&,double&) const; };
struct CATMathVector { void GetCoord(double&,double&,double&) const; };
struct CATMath3x3Matrix { void GetCoef(double&,double&,double&,double&,double&,double&,double&,double&,double&) const; };
struct CATMathTransformation { CATMathTransformation(); void GetMatrix(CATMath3x3Matrix&) const; void GetVector(CATMathVector&) const; };
struct CATError {};
HRESULT CATReturnError(CATError*);
#define CATTry try
#define CATCatch(T, v) catch (T* v)
#define CATEndTry
// ---- frame -------------------------------------------------------------
struct CATPathElement { void InitToLeafElement(); CATBaseUnknown* NextFatherElement(); };
struct CATCSO;
struct CATFrmEditor { static CATFrmEditor* GetCurrentEditor(); CATPathElement GetUIActiveObject(); CATCSO* GetCSO(); };
// ---- PLM / object modeler ---------------------------------------------
struct CATIPLMNavOccurrence;
typedef CATList<CATIPLMNavOccurrence*> CATListPtrCATIPLMNavOccurrence;
struct CATIPLMNavReference : CATBaseUnknown {}; typedef Var<CATIPLMNavReference> CATIPLMNavReference_var;
struct CATIPLMNavRepOccurrence;
typedef CATList<CATIPLMNavRepOccurrence*> CATListPtrCATIPLMNavRepOccurrence;
struct CATIPLMNavOccurrence : CATBaseUnknown { HRESULT ListChildren(CATListPtrCATIPLMNavOccurrence&);
  HRESULT ListRepChildren(CATListPtrCATIPLMNavRepOccurrence&); HRESULT GetRelatedReference(CATIPLMNavReference*&);
  HRESULT GetFather(CATIPLMNavOccurrence*&); }; typedef Var<CATIPLMNavOccurrence> CATIPLMNavOccurrence_var;
struct IID { int d; };
struct CATIPLMNavRepOccurrence : CATBaseUnknown { HRESULT RetrieveApplicativeContainer(const CATUnicodeString&, const IID&, void**); };
typedef Var<CATIPLMNavRepOccurrence> CATIPLMNavRepOccurrence_var;
struct CATIAlias : CATBaseUnknown { CATUnicodeString GetAlias(); void SetAlias(const CATUnicodeString&); }; typedef Var<CATIAlias> CATIAlias_var;
struct CATIUseEntity : CATBaseUnknown {}; typedef Var<CATIUseEntity> CATIUseEntity_var;
struct DataCommonProtocolServices {
  static HRESULT Update(const CATIUseEntity_var&); static HRESULT CanDelete(const CATIUseEntity_var&, CATBoolean&);
  static HRESULT Delete(const CATIUseEntity_var&); };
// ---- Knowledge ----------------------------------------------------------
struct CATICkeParm : CATBaseUnknown { void ValuateReal(const CATUnicodeString&); void Valuate(double); }; typedef Var<CATICkeParm> CATICkeParm_var;
struct CATICkeParmFactory : CATBaseUnknown {
  CATICkeParm_var CreateLength(const CATUnicodeString&, double); CATICkeParm_var CreateReal(const CATUnicodeString&, double);
  CATICkeParm_var CreateString(const CATUnicodeString&, const CATUnicodeString&); }; typedef Var<CATICkeParmFactory> CATICkeParmFactory_var;
struct CATIParmPublisher : CATBaseUnknown { CATBoolean AllowUserAppend(); void AppendElement(const CATBaseUnknown_var&); }; typedef Var<CATIParmPublisher> CATIParmPublisher_var;
// ---- Mechanical modeler -------------------------------------------------
struct CATIMmiMechanicalFeature;
struct CATIMmiPrtContainer : CATBaseUnknown { HRESULT GetMechanicalPart(Var<CATIMmiMechanicalFeature>&); }; typedef Var<CATIMmiPrtContainer> CATIMmiPrtContainer_var;
extern IID IID_CATIMmiPrtContainer;
struct CATIMmiMechanicalFeature : CATBaseUnknown { HRESULT GetPrtContainer(CATIMmiPrtContainer_var&); HRESULT GetMechanicalFather(Var<CATIMmiMechanicalFeature>&); }; typedef Var<CATIMmiMechanicalFeature> CATIMmiMechanicalFeature_var;
typedef CATList<CATIMmiMechanicalFeature_var> CATListValCATIMmiMechanicalFeature_var;
struct CATIMmiUsePrtPart : CATBaseUnknown {}; typedef Var<CATIMmiUsePrtPart> CATIMmiUsePrtPart_var;
struct CATIMmiUseSetFactory : CATBaseUnknown { HRESULT CreateGeometricalSet(CATUnicodeString&, CATIMmiMechanicalFeature_var&, CATIMmiMechanicalFeature_var&, int); }; typedef Var<CATIMmiUseSetFactory> CATIMmiUseSetFactory_var;
struct CATBody; typedef Var<CATBody> CATBody_var;
struct CATIMmiUseGeometricalElement : CATBaseUnknown { HRESULT GetGeomCharacteristicPoints(CATMathPoint&, CATMathPoint&, CATMathPoint&); HRESULT GetBodyResult(CATBody_var&); }; typedef Var<CATIMmiUseGeometricalElement> CATIMmiUseGeometricalElement_var;
// ---- GSD (REF CATIGSMUseFactory) ---------------------------------------
struct CATIGSMUsePlaneEquation : CATBaseUnknown {}; typedef Var<CATIGSMUsePlaneEquation> CATIGSMUsePlaneEquation_var;
struct CATIGSMUsePointCoord : CATBaseUnknown {}; typedef Var<CATIGSMUsePointCoord> CATIGSMUsePointCoord_var;
struct CATIGSMUseLinePtPt : CATBaseUnknown {}; typedef Var<CATIGSMUseLinePtPt> CATIGSMUseLinePtPt_var;
struct CATIGSMUsePoint : CATBaseUnknown {}; typedef Var<CATIGSMUsePoint> CATIGSMUsePoint_var;
struct CATIGSMUsePolyline : CATBaseUnknown { HRESULT InsertElement(CATIMmiMechanicalFeature_var, int); HRESULT SetClosure(CATBoolean); }; typedef Var<CATIGSMUsePolyline> CATIGSMUsePolyline_var;
// v01 (HWOMidshipGen) : refman interface_CATIGSMUseFactory_23619.htm - CreateDirection(X,Y,Z literals) -> CATIGSMUseDirection_var,
//   CreateCylinder(iCenter, iSpecDir, iRadius, iLength1, iLength2, iOrientation) -> CATIGSMUseCylinder_var
struct CATIGSMUseDirection : CATBaseUnknown {}; typedef Var<CATIGSMUseDirection> CATIGSMUseDirection_var;
struct CATIGSMUseCylinder : CATBaseUnknown {}; typedef Var<CATIGSMUseCylinder> CATIGSMUseCylinder_var;
struct CATIGSMUseExtrude : CATBaseUnknown {}; typedef Var<CATIGSMUseExtrude> CATIGSMUseExtrude_var;   // v02.2 [C]
struct CATIGSMUseFactory : CATBaseUnknown {
  CATIGSMUsePlaneEquation_var CreatePlane(CATICkeParm_var, CATICkeParm_var, CATICkeParm_var, CATICkeParm_var);
  CATIGSMUsePointCoord_var CreatePoint(CATICkeParm_var, CATICkeParm_var, CATICkeParm_var);
  CATIGSMUseLinePtPt_var CreateLine(CATIMmiMechanicalFeature_var, CATIMmiMechanicalFeature_var, CATIMmiMechanicalFeature_var);
  CATIGSMUsePolyline_var CreatePolyline(); CATIGSMUsePoint_var CreatePoint(double*);
  CATIGSMUseDirection_var CreateDirection(CATICkeParm_var, CATICkeParm_var, CATICkeParm_var);
  CATIGSMUseDirection_var CreateDirection(CATIMmiMechanicalFeature_var);   // v02 [C] line | plane
  CATIGSMUseCylinder_var CreateCylinder(CATIMmiMechanicalFeature_var, CATIGSMUseDirection_var, CATICkeParm_var, CATICkeParm_var, CATICkeParm_var, CATBoolean);
  CATIGSMUseExtrude_var CreateExtrude(CATIMmiMechanicalFeature_var, CATIGSMUseDirection_var, CATICkeParm_var, CATICkeParm_var, CATBoolean); };   // v02.2 [C]
typedef Var<CATIGSMUseFactory> CATIGSMUseFactory_var;
struct CATIGSMUseProceduralView : CATBaseUnknown { HRESULT InsertInProceduralView(const CATIMmiMechanicalFeature_var& = NULL_var, CATBoolean = TRUE, const CATIMmiMechanicalFeature_var& = NULL_var); }; typedef Var<CATIGSMUseProceduralView> CATIGSMUseProceduralView_var;
// ---- CATStrUseItf enums --------------------------------------------------
enum CATStrOrientation { StrInvertOrientation, StrUnknownOrientation, StrSameOrientation, StrGlobalOrientation_Xp, StrGlobalOrientation_Xm,
  StrGlobalOrientation_Yp, StrGlobalOrientation_Ym, StrGlobalOrientation_Zp, StrGlobalOrientation_Zm };
enum CATStrProfileCreationMode { catStrProfileUndefined, catStrProfilePtLength, catStrProfilePtLimit, catStrProfilePts, catStrProfileCrv, catStrProfileSurf2Crvs, catStrProfileSurfSurf, catStrProfileOnOpening, catStrProfileOnLimits };
enum CATStrSectionOrientationMode { catStrSectionOrientationUndefined, catStrNormalToPlate, catStrParallelToWebSupport };
enum CATStrPlateOffsetMode { catStrPlateOffsetUndefined, catStrPlateOffset, catStrPlateCenter, catStrPlateFlush };
enum CATStrWebAnchorPointOffsetMode { catStrWebAnchorPointOffsetModeUndefined, catStrPlateFace, catStrNeutralFibre };
enum CATStrProfileExtremity { catStrProfileExtremityUndefined, catStrProfileStart, catStrProfileEnd };
enum CATSfdDiscipline { SfdSetDisciplineOK, SfdDisciplineAlreadyStructure, SfdWorkbenchNotStructure };
// ---- CATStrUseItf interfaces (REF signatures) ---------------------------
struct CATISfdUsePart : CATBaseUnknown { HRESULT IsSFDSystem(CATSfdDiscipline&, CATUnicodeString&); HRESULT GetPanels(CATListValCATIMmiMechanicalFeature_var&); HRESULT GetMembers(CATListValCATIMmiMechanicalFeature_var&); }; typedef Var<CATISfdUsePart> CATISfdUsePart_var;
struct CATISfdUsePanel : CATBaseUnknown {}; typedef Var<CATISfdUsePanel> CATISfdUsePanel_var;
struct CATISfdUseMember : CATBaseUnknown {}; typedef Var<CATISfdUseMember> CATISfdUseMember_var;
struct CATISfdUseFunctionFactory : CATBaseUnknown { HRESULT CreatePanel(const CATIMmiMechanicalFeature_var&, CATISfdUsePanel_var&, const CATBoolean = FALSE);
  HRESULT CreateMember(CATIMmiMechanicalFeature_var&, CATISfdUseMember_var&); }; typedef Var<CATISfdUseFunctionFactory> CATISfdUseFunctionFactory_var;
struct CATISfdUsePlatesMngt : CATBaseUnknown { HRESULT SetCuttingElements(CATListValCATIMmiMechanicalFeature_var&); HRESULT Run(); HRESULT GetPlates(CATListValCATIMmiMechanicalFeature_var&); }; typedef Var<CATISfdUsePlatesMngt> CATISfdUsePlatesMngt_var;
struct CATIStrUsePanelSurf : CATBaseUnknown {
  HRESULT GetSupport(CATBaseUnknown_var&, CATIPLMNavOccurrence_var&, CATIPLMNavOccurrence_var&);
  HRESULT SetSupport(const CATBaseUnknown_var&, const CATIPLMNavOccurrence_var&, const CATIPLMNavOccurrence_var&);
  HRESULT GetSupportOffset(CATICkeParm_var&); }; typedef Var<CATIStrUsePanelSurf> CATIStrUsePanelSurf_var;
struct CATIStrUsePanelLimitMngt : CATBaseUnknown {
  HRESULT SetLimitingObject(const CATBaseUnknown_var&, const CATIPLMNavOccurrence_var&, const CATIPLMNavOccurrence_var&, const CATUnicodeString&, int = -1);
  HRESULT SetOrientation(CATStrOrientation, int); HRESULT InvertLimit(int); }; typedef Var<CATIStrUsePanelLimitMngt> CATIStrUsePanelLimitMngt_var;
struct CATIStrUsePlateExtrusionMngt : CATBaseUnknown {
  HRESULT GetThickness(CATICkeParm_var&); HRESULT GetOffset(CATICkeParm_var&); HRESULT SetOffsetMode(CATStrPlateOffsetMode);
  HRESULT SetThrowOrientation(CATStrOrientation&, const CATBaseUnknown_var&); }; typedef Var<CATIStrUsePlateExtrusionMngt> CATIStrUsePlateExtrusionMngt_var;
struct CATIStrUseCategoryMngt : CATBaseUnknown { HRESULT SetCategory(CATUnicodeString&, const CATBoolean = CATFalse);
  HRESULT SetAutomaticName(CATBoolean); HRESULT SetName(CATUnicodeString&); }; typedef Var<CATIStrUseCategoryMngt> CATIStrUseCategoryMngt_var;
struct CATIStrUseMaterialMngt : CATBaseUnknown { HRESULT SetMaterial(CATUnicodeString&); }; typedef Var<CATIStrUseMaterialMngt> CATIStrUseMaterialMngt_var;
struct CATIStrUseStiffenerMngt : CATBaseUnknown { HRESULT AddStiffener(CATBaseUnknown_var&); }; typedef Var<CATIStrUseStiffenerMngt> CATIStrUseStiffenerMngt_var;
struct CATIStrUseProfileType : CATBaseUnknown { HRESULT SetType(CATStrProfileCreationMode); }; typedef Var<CATIStrUseProfileType> CATIStrUseProfileType_var;
struct CATIStrUseProfileCrv : CATBaseUnknown { HRESULT SetReference(const CATIMmiMechanicalFeature_var&); HRESULT SetCurve(const CATIMmiMechanicalFeature_var&);
  HRESULT SetReference(const CATBaseUnknown_var&, const CATIPLMNavOccurrence_var&, const CATIPLMNavOccurrence_var&);
  HRESULT SetCurve(const CATBaseUnknown_var&, const CATIPLMNavOccurrence_var&, const CATIPLMNavOccurrence_var&); }; typedef Var<CATIStrUseProfileCrv> CATIStrUseProfileCrv_var;
struct CATIStrUseProfileSurfSurf : CATBaseUnknown {
  HRESULT SetFirstSurface(const CATBaseUnknown_var&, const CATIPLMNavOccurrence_var&, const CATIPLMNavOccurrence_var&);
  HRESULT SetSecondSurface(const CATBaseUnknown_var&, const CATIPLMNavOccurrence_var&, const CATIPLMNavOccurrence_var&);
  HRESULT GetSecondOffset(CATICkeParm_var&); HRESULT GetFirstOffset(CATICkeParm_var&); }; typedef Var<CATIStrUseProfileSurfSurf> CATIStrUseProfileSurfSurf_var;
struct CATIStrUseProfileLimitMngt : CATBaseUnknown { HRESULT SetLimitingObject(CATStrProfileExtremity, CATIMmiMechanicalFeature_var&);
  HRESULT SetLimitingObject(const CATBaseUnknown_var&, const CATIPLMNavOccurrence_var&, const CATIPLMNavOccurrence_var&, const CATUnicodeString&, int);
  HRESULT ExplicitLimits(const CATStrProfileExtremity = catStrProfileExtremityUndefined); }; typedef Var<CATIStrUseProfileLimitMngt> CATIStrUseProfileLimitMngt_var;
struct CATIStrUseSectionMngt : CATBaseUnknown {
  HRESULT SetSectionName(const CATUnicodeString&); HRESULT SetAnchorPoint(const CATUnicodeString&);
  HRESULT SetWebOrientation(CATStrOrientation&, const CATBaseUnknown_var&); HRESULT SetFlangeOrientation(CATStrOrientation&, const CATBaseUnknown_var&);
  HRESULT SetAngleMode(CATStrSectionOrientationMode); HRESULT GetAngle(CATICkeParm_var&);
  HRESULT GetWebAnchorPointOffset(CATICkeParm_var&); HRESULT GetFlangeAnchorPointOffset(CATICkeParm_var&); HRESULT SetWebAnchorPointOffsetMode(CATStrWebAnchorPointOffsetMode&); }; typedef Var<CATIStrUseSectionMngt> CATIStrUseSectionMngt_var;
struct CATIStrUsePlate : CATBaseUnknown { HRESULT GetDelimitedSupport(CATIMmiMechanicalFeature_var&); }; typedef Var<CATIStrUsePlate> CATIStrUsePlate_var;
struct CATIRfgUsePart : CATBaseUnknown { HRESULT GetPlaneSystems(CATListValCATIMmiMechanicalFeature_var&);
  HRESULT GetCentreLinePlane(CATIMmiMechanicalFeature_var&); HRESULT GetMidShipPlane(CATIMmiMechanicalFeature_var&); }; typedef Var<CATIRfgUsePart> CATIRfgUsePart_var;
// ---- CATSrsUseItf (REF) ------------------------------------------------
struct CATISrsUseGridSet : CATBaseUnknown { HRESULT GetNamingPrefix(CATUnicodeString&);
  HRESULT GetGroupFaces(CATListValCATIMmiMechanicalFeature_var&, CATListValCATIMmiMechanicalFeature_var&, CATListOfDouble&, CATListOfDouble&);
  HRESULT GetFacesOfGroup(const CATIMmiMechanicalFeature_var&, CATListValCATIMmiMechanicalFeature_var&); }; typedef Var<CATISrsUseGridSet> CATISrsUseGridSet_var;
struct CATISrsUseGridFace : CATBaseUnknown { HRESULT GetShortName(CATUnicodeString&); }; typedef Var<CATISrsUseGridFace> CATISrsUseGridFace_var;
struct CATISrsUseCoordinateConverter : CATBaseUnknown { HRESULT ConvertAbsoluteCoordToSrsCoord(const CATMathPoint&, CATListValCATUnicodeString&); };
struct CATSrsUseInstantiateService { static HRESULT CreateSrsCoordinateConverter(CATISrsUseCoordinateConverter*&); };

// ---- v04 SDD (refman CATStrUseItf) ---------------------------------------
enum CATSddPanelLimitDetailLevel { catSddPanelLimitUndefinedLevel, catSddPanelLimitCoarseLevel, catSddPanelLimitMediumLevel, catSddPanelLimitFineLevel };
struct CATISddUsePanel : CATBaseUnknown {}; typedef Var<CATISddUsePanel> CATISddUsePanel_var;
struct CATISddUsePlate : CATBaseUnknown {}; typedef Var<CATISddUsePlate> CATISddUsePlate_var;
struct CATISddUseStiffener : CATBaseUnknown {}; typedef Var<CATISddUseStiffener> CATISddUseStiffener_var;
struct CATISddUseProductPanel : CATIPLMNavOccurrence { HRESULT GetPanel(CATISddUsePanel_var&); }; typedef Var<CATISddUseProductPanel> CATISddUseProductPanel_var;
struct CATISddUseProductPlate : CATIPLMNavOccurrence { HRESULT GetPlate(CATISddUsePlate_var&); }; typedef Var<CATISddUseProductPlate> CATISddUseProductPlate_var;
struct CATISddUseProductStiffener : CATIPLMNavOccurrence { HRESULT GetStiffener(CATISddUseStiffener_var&); }; typedef Var<CATISddUseProductStiffener> CATISddUseProductStiffener_var;
struct CATISddUseMember : CATBaseUnknown {}; typedef Var<CATISddUseMember> CATISddUseMember_var;
struct CATISddUseProductMember : CATIPLMNavOccurrence { HRESULT GetMember(CATISddUseMember_var&); }; typedef Var<CATISddUseProductMember> CATISddUseProductMember_var;
struct CATISddUseProductFactory : CATBaseUnknown { HRESULT CreateProductPlate(CATISddUseProductPlate_var&); HRESULT CreateProductMember(CATISddUseProductMember_var&); }; typedef Var<CATISddUseProductFactory> CATISddUseProductFactory_var;
struct CATISddUseProductFactoryExt : CATBaseUnknown { HRESULT CreateProductPanel(CATISddUseProductPanel_var&); }; typedef Var<CATISddUseProductFactoryExt> CATISddUseProductFactoryExt_var;
struct CATISddUsePlatesMngt : CATBaseUnknown { HRESULT SetCuttingElements(CATLISTV(CATIMmiMechanicalFeature_var)&); HRESULT Run(); }; typedef Var<CATISddUsePlatesMngt> CATISddUsePlatesMngt_var;
struct CATISddUsePanelLimitDetailMngt : CATBaseUnknown { HRESULT SetLimitDetailLevel(CATSddPanelLimitDetailLevel); }; typedef Var<CATISddUsePanelLimitDetailMngt> CATISddUsePanelLimitDetailMngt_var;
// ---- CAADoc sample services (CAASddGeneralities.htm signatures) -----------
struct CAASddNavigationServices {
  static HRESULT FindProductFromTitle(const CATIPLMNavOccurrence_var&, const CATUnicodeString&, CATIPLMNavOccurrence_var&);
  static HRESULT GetMechanicalPartFromProduct(const CATIPLMNavOccurrence_var&, CATIMmiMechanicalFeature_var&); };
struct CAASddModelServices { static HRESULT UpdateAll(const CATIPLMNavOccurrence_var&); };

// ---- v05 : STEP model / B-Rep (refman GMModelInterfaces, GeometricObjects, CATMecModLiveUseItf, PLMModelerBaseInterfaces, AfrFoundation)
struct CATCSO { int GetSize(); void InitElementList(); CATBaseUnknown* NextElement(); };
struct CATFrmEditor_v05_dummy {};
struct CATIMovable : CATBaseUnknown { HRESULT GetAbsPosition(CATMathTransformation&) const; }; typedef Var<CATIMovable> CATIMovable_var;
struct CATIPartRequest : CATBaseUnknown { HRESULT GetSolidBodies(const CATUnicodeString&, CATListValCATBaseUnknown_var&);
  HRESULT GetSurfBodies(const CATUnicodeString&, CATListValCATBaseUnknown_var&); }; typedef Var<CATIPartRequest> CATIPartRequest_var;
struct CATIMmiUseBodyContent : CATBaseUnknown { HRESULT GetMechanicalFeatures(CATListValCATBaseUnknown_var&); }; typedef Var<CATIMmiUseBodyContent> CATIMmiUseBodyContent_var;
typedef int CATGeometricType; extern const CATGeometricType CATPlaneType, CATCylinderType, CATLineType;
typedef int CATLocation; const CATLocation CATLocationInner = 0, CATLocationOuter = 1, CATLocationfull = 2, CATLocationIn3DSpace = 3;
typedef int CATOrientation; const CATOrientation CATOrientationNegative = -1, CATOrientationPositive = 1, CATOrientationUnknown = 0;
typedef long CATLONG32;
struct CATICGMUnknown { CATBoolean IsATypeOf(CATGeometricType) const; };
struct CATCrvParam { CATCrvParam(); double GetParam() const; };
struct CATCurve : CATICGMUnknown { void CreateParam(double, CATCrvParam&) const; CATMathPoint EvalPoint(const CATCrvParam&) const; };
struct CATEdgeCurve : CATCurve { CATCurve* GetRefCurve() const; };
struct CATPoint : CATICGMUnknown { void GetCoord(double&, double&, double&) const; };
struct CATSurface : CATICGMUnknown {};
struct CATPlane : CATSurface {};
struct CATElementarySurface : CATSurface { void GetAxis(CATMathPoint&, CATMathVector&, CATMathVector&, CATMathVector&) const; };
struct CATCylinder : CATElementarySurface { double GetRadius() const; };
struct CATCell;
template<class T> struct CATListP { std::vector<T*> v; int Size() const { return (int)v.size(); } T* operator[](int i) const { return v[i - 1]; } };
#define CATLISTP(T) CATListP<T>
struct CATDomain { CATLONG32 GetNbCellUses(); CATCell* GetCell(CATLONG32, CATOrientation* = 0); short GetLowDimension(); };
struct CATTopObject { CATLONG32 GetNbDomains(); CATDomain* GetDomain(CATLONG32, CATLocation* = 0); };
struct CATTopology : CATTopObject { void GetAllCells(CATLISTP(CATCell)&, short = -1); };
struct CATCell : CATTopology {};
struct CATBody : CATTopology, CATBaseUnknown {};
struct CATVertex : CATCell { CATPoint* GetPoint(); };
struct CATFace : CATCell { CATSurface* GetSurface(CATOrientation* = 0); };
struct CATEdge : CATCell { void GetVertices(CATVertex**, CATVertex**); void GetVerticesParamsOnEdgeCurve(CATCrvParam*, CATCrvParam*); CATEdgeCurve* GetCurve(CATOrientation* = 0); };
struct CATLoop : CATDomain {};
// ---- command / dialog (syntax only; not refman-verified) --------------------
enum CATStatusChangeRC { CATStatusChangeRCCompleted };
struct CATNotification {}; typedef void* CATCommandClientData;
enum { CATCommandMsgRequestExclusiveMode };
struct CATCommand : CATBaseUnknown { CATCommand(CATCommand*, const char*); virtual ~CATCommand(); void RequestStatusChange(int); void RequestDelayedDestruction();
  template<class F> void AddAnalyseNotificationCB(void*, CATNotification*, F, void*);
  virtual CATStatusChangeRC Activate(CATCommand*, CATNotification*); virtual CATStatusChangeRC Cancel(CATCommand*, CATNotification*); };
typedef void (CATCommand::*CATCommandMethod)(CATCommand*, CATNotification*, CATCommandClientData);
#define CATDeclareClass static int _dummyClass
#define CATCreateClass(c) int c::_dummyClass = 0
struct CATDialog; struct CATDlgWindow;
enum { CATDlgWndModal, CATDlgShow, CATDlgHide, CATDlgNfyInformation };
struct CATDlgFile { CATDlgFile(CATDlgWindow*, const char*, int); void SetFilterStrings(CATUnicodeString*, CATUnicodeString*, int); void SetTitle(const char*);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaCANCELNotification(); void SetVisibility(int); void GetSelection(CATUnicodeString&); void RequestDelayedDestruction(); };
struct CATDlgNotify { CATDlgNotify(CATDlgWindow*, const char*, int); int DisplayBlocked(const CATUnicodeString&, const CATUnicodeString&); void RequestDelayedDestruction(); };
struct CATApplicationFrame { static CATApplicationFrame* GetFrame(); CATDlgWindow* GetMainWindow(); };

// ---- HWOStairGen v01 additions (refman CATStrUseItf / Dialog, R2026x) ------------------------
struct CATIStrUseProfilePtPt : CATBaseUnknown { HRESULT SetStartPoint(CATIMmiMechanicalFeature_var&); HRESULT SetEndPoint(CATIMmiMechanicalFeature_var&);
  HRESULT SetStartPoint(CATIMmiMechanicalFeature_var&, CATIPLMNavOccurrence_var&, CATIPLMNavOccurrence_var&);
  HRESULT SetEndPoint(CATIMmiMechanicalFeature_var&, CATIPLMNavOccurrence_var&, CATIPLMNavOccurrence_var&); }; typedef Var<CATIStrUseProfilePtPt> CATIStrUseProfilePtPt_var;
typedef unsigned long CATULong; typedef long CATDlgStyle;
struct CATString { CATString(const char*); };
const CATDlgStyle CATDlgWndBtnOKApplyClose = 1, CATDlgGridLayout = 2, CATDlgSpnEntry = 4, CATDlgSpnDouble = 8, CATDlgCmbDropDown = 16, CATDlgLabLeft = 32;
const CATULong CATDlgCheck = 1, CATDlgUncheck = 0, CATDlgEnable = 1, CATDlgDisable = 0;
// v02.1: CATGRID_* only through CATDlgGridConstraints.h (check.sh) - a missing include now fails like in RADE
struct CATDialog : CATBaseUnknown { void SetGridConstraints(short, short, short, short, unsigned int); void SetTitle(const CATUnicodeString&);
  void SetVisibility(CATULong); void SetSensitivity(CATULong); void RequestDelayedDestruction(); };
struct CATDlgWindow : CATDialog {};
struct CATDlgDialog : CATDialog { CATDlgDialog(CATDlgWindow*, const CATString&, CATDlgStyle = 0);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaAPPLYNotification(); CATNotification* GetDiaCLOSENotification(); CATNotification* GetWindCloseNotification();
  void SetOKSensitivity(CATULong); void SetAPPLYSensitivity(CATULong); };   // v01 [C] L1Class
// v01 : SetName / SetCategory / SetMaterial / CreateGeometricalSet / profile SetLimitingObject take non-const references here
//       (L1Class prints no const) so the check catches temporaries / const arguments
struct CATDlgFrame : CATDialog { CATDlgFrame(CATDialog*, const CATString&, CATDlgStyle = 0); };
struct CATDlgLabel : CATDialog { CATDlgLabel(CATDialog*, const CATString&, CATDlgStyle = 0); };
struct CATDlgSpinner : CATDialog { CATDlgSpinner(CATDialog*, const CATString&, CATDlgStyle = 0); void SetMinMaxStep(double, double, double, int = 1);
  void SetValue(double, int = 1); double GetValue(); CATNotification* GetSpinnerModifyNotification(); };
struct CATDlgEditor : CATDialog { CATDlgEditor(CATDialog*, const CATString&, CATDlgStyle = 0); void SetLine(const CATUnicodeString&, int = -1);
  void GetLine(CATUnicodeString&, int = -1); CATNotification* GetEditModifyNotification(); };
struct CATDlgCombo : CATDialog { CATDlgCombo(CATDialog*, const CATString&, CATDlgStyle = 0); void SetLine(const CATUnicodeString&, int = -1, CATULong = 0);
  void SetSelect(int, int = 1); int GetSelect(); CATNotification* GetComboSelectNotification(); };
struct CATDlgCheckButton : CATDialog { CATDlgCheckButton(CATDialog*, const CATString&, CATDlgStyle = 0); void SetState(CATULong, int = 1); CATULong GetState();
  CATNotification* GetChkBModifyNotification(); };

// ---- HWOSchemeImport v01 (refman CATStrUseItf, 2026-11-19) ----------------------------------------
enum CATStrOpeningCreationMode { catStrOpeningUndefined, catStrOpeningOutputProfile, catStrOpening3DObject, catStrOpeningStandard, catStrOpeningPartDesign, catStrOpeningSlot, catStrOpeningScallop, catStrOpeningPattern, catStrOpeningCustom };
struct CATIStrUseOpeningMngt : CATBaseUnknown { HRESULT AddOpening(CATIMmiMechanicalFeature_var&); HRESULT AddOpening(CATIMmiMechanicalFeature_var&, CATStrOpeningCreationMode&); HRESULT RemoveOpening(CATIMmiMechanicalFeature_var&); }; typedef Var<CATIStrUseOpeningMngt> CATIStrUseOpeningMngt_var;
struct CATIStrUseOpening3DObject : CATBaseUnknown { HRESULT SetIntersectingElement(const CATIMmiMechanicalFeature_var&);
  HRESULT SetIntersectingElement(const CATIMmiMechanicalFeature_var&, const CATIPLMNavOccurrence_var&, const CATIPLMNavOccurrence_var&); }; typedef Var<CATIStrUseOpening3DObject> CATIStrUseOpening3DObject_var;
// ---- HWOMidshipGen v01 : Dialog class pages (R2026x, module DI0PANV2) ----------------------------
struct CATDlgTabContainer : CATDialog { CATDlgTabContainer(CATDialog*, const CATString&, CATDlgStyle = 0); };
struct CATDlgTabPage : CATDialog { CATDlgTabPage(CATDlgTabContainer*, const CATString&, CATDlgStyle = 0); };
struct CATDlgPushButton : CATDialog { CATDlgPushButton(CATDialog*, const CATString&, CATDlgStyle = 0); CATNotification* GetPushBActivateNotification(); };

// ---------------------------------------------------------------------------------------------------------
// v02 additions : same calls as HWOOcxImport v05 / HWOSchemeImport v02.4 (compiled by RADE R2026x 2026-12-08)
//   refman : CATSketcherUseItf interface_CATISktUse{SketchFactory,Sketch,SketchEditor,2DWFFactory,2DCurve}.htm,
//            CATMecModUseItf CATIMmiUseBasicInsertion, CATStrUseItf CATIStrUseOpening{OutputProfile,ExtrusionMngt}.htm
// ---------------------------------------------------------------------------------------------------------
#ifndef Implementation
#define Implementation 0
#define DataExtension 1
#define CATNull 0
#endif
#define CATImplementClass(C, T, B, L) static int __dummyImpl_##C = 0
struct CATISktUseSketchFactory : CATBaseUnknown { CATIMmiMechanicalFeature_var CreateSketch(CATBaseUnknown_var&, int = 0);
  CATIMmiMechanicalFeature_var CreateSketch(const double*, const double*, const double*, int = 0); }; typedef Var<CATISktUseSketchFactory> CATISktUseSketchFactory_var;
struct CATISktUseSketch : CATBaseUnknown { HRESULT GetAxisData(double*, double*, double*); }; typedef Var<CATISktUseSketch> CATISktUseSketch_var;
struct CATISktUseSketchEditor : CATBaseUnknown { HRESULT OpenEdition(int = 0); HRESULT CloseEdition(int = 0, int = 0); }; typedef Var<CATISktUseSketchEditor> CATISktUseSketchEditor_var;
struct CATISktUse2DPoint : CATBaseUnknown {}; typedef Var<CATISktUse2DPoint> CATISktUse2DPoint_var;
struct CATISktUse2DCurve : CATBaseUnknown { HRESULT SetStartPoint(const CATISktUse2DPoint_var&); HRESULT SetEndPoint(const CATISktUse2DPoint_var&); }; typedef Var<CATISktUse2DCurve> CATISktUse2DCurve_var;
struct CATISktUse2DWFFactory : CATBaseUnknown { CATISktUse2DPoint_var CreatePoint(const double*); CATISktUse2DCurve_var CreateLine(const double*, const double*);
  CATIMmiMechanicalFeature_var CreateCircle(const double*, const double, const double, const double); }; typedef Var<CATISktUse2DWFFactory> CATISktUse2DWFFactory_var;   // v02.2 CreateCircle = [C] arc, radians
struct CATIMmiUseBasicInsertion : CATBaseUnknown { HRESULT InsertInside(const CATIMmiMechanicalFeature_var&); }; typedef Var<CATIMmiUseBasicInsertion> CATIMmiUseBasicInsertion_var;
enum CATStrOpeningLimitsMode { catStrOpeningLimitsUndef, catStrOpeningLimitsThrough, catStrOpeningLimitsUpTo };
enum CATStrOpeningExtrusionMode { catStrOpeningExtrusionNormal, catStrOpeningExtrusionDirectional };
struct CATIStrUseOpeningOutputProfile : CATBaseUnknown { HRESULT SetOutputProfile(const CATIMmiMechanicalFeature_var&); HRESULT SetDirection(const CATIMmiMechanicalFeature_var&);
  HRESULT SetLimitMode(const CATStrOpeningLimitsMode&); }; typedef Var<CATIStrUseOpeningOutputProfile> CATIStrUseOpeningOutputProfile_var;
struct CATIStrUseOpeningExtrusionMngt : CATBaseUnknown { HRESULT SetExtrusionMode(const CATStrOpeningExtrusionMode&); }; typedef Var<CATIStrUseOpeningExtrusionMngt> CATIStrUseOpeningExtrusionMngt_var;
