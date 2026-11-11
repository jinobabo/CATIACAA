// ======================================================================
// Stub CAA headers built from the R2026x refman signatures (Source/win_b64.doc)
// Purpose: compile-check that HWOSfdApiBridge v03 / HWOSfdBuilderCAA call the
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
};
#define NULL_var 0
#define CATLISTV(T) CATList<T>
typedef Var<CATBaseUnknown> CATBaseUnknown_var;
class CATUnicodeString {
public:
  CATUnicodeString(); CATUnicodeString(const char*);
  int GetLengthInChar() const; int SearchSubString(const CATUnicodeString&) const;
  CATUnicodeString SubString(int, int) const; const char* ConvertToChar() const;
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
// ---- Knowledge (REF KnowledgeInterfaces) ----------------------------------
typedef const char* CATClassId;
struct CATICkeParm : CATBaseUnknown { static CATClassId ClassName(); void ValuateReal(const CATUnicodeString&); }; typedef Var<CATICkeParm> CATICkeParm_var;
typedef CATList<CATBaseUnknown_var> CATCkeListValOfParm; typedef CATCkeListValOfParm* CATCkeListOfParm;   // [E] list type
struct CATCke { typedef int Boolean; };
struct CATICkeMagnitude : CATBaseUnknown {}; typedef Var<CATICkeMagnitude> CATICkeMagnitude_var;
struct CATIParmDictionary : CATBaseUnknown { CATICkeMagnitude_var FindMagnitude(const CATUnicodeString&); }; typedef Var<CATIParmDictionary> CATIParmDictionary_var;
struct CATICkeParmFactory : CATBaseUnknown {
  CATICkeParm_var CreateLength(const CATUnicodeString&, double); CATICkeParm_var CreateString(const CATUnicodeString&, const CATUnicodeString&);
  CATICkeParm_var CreateDimension(const CATICkeMagnitude_var&, const CATUnicodeString&, double); }; typedef Var<CATICkeParmFactory> CATICkeParmFactory_var;
struct CATIParmPublisher : CATBaseUnknown { CATBoolean AllowUserAppend(); void AppendElement(const CATBaseUnknown_var&); }; typedef Var<CATIParmPublisher> CATIParmPublisher_var;
struct CATCkeGlobalFunctions { static CATIParmDictionary_var GetParmDictionary(); static void AppendElement(const CATIParmPublisher_var&, const CATBaseUnknown_var&); };
struct CATICkeRelation : CATBaseUnknown {}; typedef Var<CATICkeRelation> CATICkeRelation_var;
struct CATIDesignTable : CATBaseUnknown { HRESULT AutomaticAssociations(const CATIParmPublisher_var&, const CATIParmPublisher_var&, CATLISTV(CATBaseUnknown_var)*); }; typedef Var<CATIDesignTable> CATIDesignTable_var;
struct CATICkeRelationFactory : CATBaseUnknown {
  CATICkeRelation_var CreateFormula(const CATUnicodeString&, const CATUnicodeString&, const CATUnicodeString&, const CATICkeParm_var&, CATCkeListOfParm, const CATUnicodeString&, const CATIParmPublisher_var&, const CATCke::Boolean&);  // return type [E]
  HRESULT CreateDesignTable(CATIDesignTable_var&, const CATUnicodeString&, const CATUnicodeString&, const CATUnicodeString&, int, int); }; typedef Var<CATICkeRelationFactory> CATICkeRelationFactory_var;
struct CATIParmDirectAccess : CATBaseUnknown { HRESULT RetrieveDirectChildren(CATClassId, CATLISTV(CATBaseUnknown_var)&); }; typedef Var<CATIParmDirectAccess> CATIParmDirectAccess_var;
// ---- Mechanical modeler -------------------------------------------------
struct CATIMmiMechanicalFeature;
struct CATIMmiPrtContainer : CATBaseUnknown { HRESULT GetMechanicalPart(Var<CATIMmiMechanicalFeature>&); }; typedef Var<CATIMmiPrtContainer> CATIMmiPrtContainer_var;
struct CATIMmiMechanicalFeature : CATBaseUnknown { HRESULT GetPrtContainer(CATIMmiPrtContainer_var&); }; typedef Var<CATIMmiMechanicalFeature> CATIMmiMechanicalFeature_var;
typedef CATList<CATIMmiMechanicalFeature_var> CATListValCATIMmiMechanicalFeature_var;
struct CATIMmiUsePrtPart : CATBaseUnknown { HRESULT RetrieveReferencePlanes(CATListValCATIMmiMechanicalFeature_var&); }; typedef Var<CATIMmiUsePrtPart> CATIMmiUsePrtPart_var;
// ---- Sketcher (REF CATSketcherUseItf, return types read from the refman pages) ----
enum CAT2DCstType { Cst2DType_ERROR, Cst2DType_Distance, Cst2DType_Angle, Cst2DType_Concentric, Cst2DType_Radius, Cst2DType_Parallel, Cst2DType_Perpend,
  Cst2DType_On, Cst2DType_Tangent, Cst2DType_Symmetry, Cst2DType_Length, Cst2DType_Reference, Cst2DType_Horizontal, Cst2DType_Vertical };
struct CATISktUse2DPoint : CATBaseUnknown {}; typedef Var<CATISktUse2DPoint> CATISktUse2DPoint_var;
struct CATISktUse2DCurve : CATBaseUnknown { CATISktUse2DPoint_var GetStartPoint(); CATISktUse2DPoint_var GetEndPoint(); }; typedef Var<CATISktUse2DCurve> CATISktUse2DCurve_var;  // return type [E]
struct CATISktUseSketch : CATBaseUnknown { HRESULT Isolate(); }; typedef Var<CATISktUseSketch> CATISktUseSketch_var;
struct CATISktUseSketchFactory : CATBaseUnknown { CATIMmiMechanicalFeature_var CreateSketch(const CATBaseUnknown_var& = NULL_var, int = 0); }; typedef Var<CATISktUseSketchFactory> CATISktUseSketchFactory_var;
struct CATISktUseSketchEditor : CATBaseUnknown { HRESULT OpenEdition(int); HRESULT CloseEdition(int = 0, int = 0); HRESULT Evaluate(); }; typedef Var<CATISktUseSketchEditor> CATISktUseSketchEditor_var;
struct CATISktUse2DWFFactory : CATBaseUnknown { CATIMmiMechanicalFeature_var CreateLine(double*, double*); CATIMmiMechanicalFeature_var CreateCenterCircle(double*, double); }; typedef Var<CATISktUse2DWFFactory> CATISktUse2DWFFactory_var;
struct CATISktUse2DConstraintFactory : CATBaseUnknown { CATIMmiMechanicalFeature_var CreateConstraint(CATBaseUnknown*, double*, CATBaseUnknown*, double*, CATBaseUnknown*, double*, CATBaseUnknown*, CAT2DCstType, int = 0, int = 1); }; typedef Var<CATISktUse2DConstraintFactory> CATISktUse2DConstraintFactory_var;
enum CATStatusChangeRC { CATStatusChangeRCCompleted };
struct CATNotification {}; typedef void* CATCommandClientData;
enum { CATCommandMsgRequestExclusiveMode };
struct CATCommand : CATBaseUnknown { CATCommand(CATCommand*, const char*); virtual ~CATCommand(); void RequestStatusChange(int); void RequestDelayedDestruction();
  template<class F> void AddAnalyseNotificationCB(void*, CATNotification*, F, void*);
  virtual CATStatusChangeRC Activate(CATCommand*, CATNotification*); virtual CATStatusChangeRC Cancel(CATCommand*, CATNotification*); };
typedef void (CATCommand::*CATCommandMethod)(CATCommand*, CATNotification*, CATCommandClientData);
#define CATDeclareClass static int _dummyClass
#define CATCreateClass(c) int c::_dummyClass = 0
struct CATDlgWindow {};
enum { CATDlgWndModal, CATDlgShow, CATDlgHide, CATDlgNfyInformation };
struct CATDlgFile { CATDlgFile(CATDlgWindow*, const char*, int); void SetFilterStrings(CATUnicodeString*, CATUnicodeString*, int); void SetTitle(const char*);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaCANCELNotification(); void SetVisibility(int); void GetSelection(CATUnicodeString&); void RequestDelayedDestruction(); };
struct CATDlgNotify { CATDlgNotify(CATDlgWindow*, const char*, int); int DisplayBlocked(const CATUnicodeString&, const CATUnicodeString&); void RequestDelayedDestruction(); };
struct CATApplicationFrame { static CATApplicationFrame* GetFrame(); CATDlgWindow* GetMainWindow(); };
