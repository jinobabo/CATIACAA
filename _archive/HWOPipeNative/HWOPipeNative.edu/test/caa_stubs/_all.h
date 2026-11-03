// ======================================================================
// Stub CAA headers for HWOPipeNative.edu (v01). Method names and argument types transcribed from the R2026x refman
// (Source/win_b64.doc/generated/refman/L1Class.txt and the framework pages: CATPipeTubeDesignUseItf, ProductStructureUseItf,
//  ProductStructureInterfaces, PLMModelerBaseInterfaces, CATPLMComponentInterfaces, CATGSMUseItf, CATPartUseItf, CATMecModUseItf,
//  CATMecModLiveUseItf, KnowledgeInterfaces, Mathematics, ObjectModelerBase/System) + HWO v03/v05 stubs (frame, dialog).
// Purpose: compile-check that the builder calls documented methods with documented argument types, and run the
// builder logic against a recording mock. NOT the real headers. Methods are non-virtual on purpose (the mock defines them).
// ======================================================================
#pragma once
#include <cstddef>
#include <vector>
#include <string>
typedef long HRESULT;
typedef int CATBoolean;
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#define S_OK 0L
#define S_FALSE 1L
#define E_FAIL ((HRESULT)0x80004005L)
#define E_INVALIDARG ((HRESULT)0x80070057L)
#define FAILED(h) ((h)<0)
#define SUCCEEDED(h) ((h)>=0)
struct IID { int id; };
struct CATBaseUnknown { virtual ~CATBaseUnknown(){} unsigned long Release(); unsigned long AddRef(); HRESULT QueryInterface(const IID&, void**); };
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
template<class T> struct CATList { std::vector<T> v; void Append(const T& x) { v.push_back(x); } int Size() const { return (int)v.size(); } T& operator[](int i) { return v[i - 1]; } void RemoveAll() { v.clear(); } };
#define CATLISTV(T) CATList<T>
#define CATLISTP(T) CATList<T*>
typedef Var<CATBaseUnknown> CATBaseUnknown_var;
class CATUnicodeString { public: std::string s; CATUnicodeString() {} CATUnicodeString(const char* c) : s(c ? c : "") {}
  int GetLengthInChar() const { return (int)s.size(); } const char* ConvertToChar() const { return s.c_str(); } bool operator==(const CATUnicodeString& o) const { return s == o.s; } };
// ---- Mathematics ---------------------------------------------------------
struct CATMathPoint { double x = 0, y = 0, z = 0; CATMathPoint() {} CATMathPoint(double a, double b, double c) : x(a), y(b), z(c) {} };
struct CATMathVector { double x = 0, y = 0, z = 0; CATMathVector() {} CATMathVector(double a, double b, double c) : x(a), y(b), z(c) {} };
struct CATMathDirection { double x = 0, y = 0, z = 1; CATMathDirection() {} CATMathDirection(double a, double b, double c) : x(a), y(b), z(c) {} };
typedef int CATLONG32;
struct CATMathTransformation { double c[12] = {1,0,0,0,1,0,0,0,1,0,0,0}; void SetCoefficients(const double[], CATLONG32); };   // [C] Mathematics SetCoefficients(double[],CATLONG32)
struct CATError {};
HRESULT CATReturnError(CATError*);
#define CATTry try
#define CATCatch(T, v) catch (T* v)
#define CATEndTry
// ---- frame ---------------------------------------------------------------
struct CATPathElement { void InitToLeafElement(); CATBaseUnknown* NextFatherElement(); };
struct CATFrmEditor { static CATFrmEditor* GetCurrentEditor(); CATPathElement GetUIActiveObject(); };
// ---- object modeler / PLM -----------------------------------------------
struct CATIAlias : CATBaseUnknown { void SetAlias(const CATUnicodeString&); CATUnicodeString GetAlias(); }; typedef Var<CATIAlias> CATIAlias_var;      // [C] ObjectModelerSystem
struct CATOmbLifeCycleRootsBag { void RemoveAll(); };                                                                                             // [C] ObjectModelerBase
struct CATIPLMNavReference : CATBaseUnknown {}; typedef Var<CATIPLMNavReference> CATIPLMNavReference_var;
struct CATIPLMNavOccurrence : CATBaseUnknown { HRESULT GetRelatedReference(CATIPLMNavReference*&); }; typedef Var<CATIPLMNavOccurrence> CATIPLMNavOccurrence_var;
struct CATIPLMNavRepReference : CATBaseUnknown { HRESULT RetrieveApplicativeContainer(const CATUnicodeString&, const IID&, void**); };            // [C]
typedef Var<CATIPLMNavRepReference> CATIPLMNavRepReference_var;
struct CATIAdpEnvironment : CATBaseUnknown {};
struct CATIType : CATBaseUnknown {}; typedef Var<CATIType> CATIType_var;
struct CATITypeDictionary : CATBaseUnknown { HRESULT FindType(const CATUnicodeString&, CATIType_var&); };                                         // [C] KnowledgeInterfaces
typedef Var<CATITypeDictionary> CATITypeDictionary_var;
struct CATGlobalFunctions { static CATITypeDictionary_var GetTypeDictionary(); };                                                                 // [C]
// ---- Knowledge -------------------------------------------------------------
struct CATICkeParm : CATBaseUnknown {}; typedef Var<CATICkeParm> CATICkeParm_var;
typedef CATList<CATICkeParm_var> CATListValCATICkeParm_var;
#define CATCkeListOf(x) CATList<CATICkeParm_var>
struct CATICkeParmFactory : CATBaseUnknown { CATICkeParm_var CreateLength(const CATUnicodeString&, double); };                                     // [C]
typedef Var<CATICkeParmFactory> CATICkeParmFactory_var;
// ---- product structure --------------------------------------------------------
struct CATPrdEditionParameters {};
struct CATIPrdIterator : CATBaseUnknown { HRESULT Next(CATBaseUnknown_var&); }; typedef Var<CATIPrdIterator> CATIPrdIterator_var;               // [C] ProductStructureInterfaces
struct CATIPLMProducts : CATBaseUnknown { HRESULT AddProduct(CATIPLMProducts*, CATBaseUnknown*&, const IID&, CATPrdEditionParameters*); };          // [C]
typedef Var<CATIPLMProducts> CATIPLMProducts_var;
struct CATIPrd3DPartReferenceFactory : CATBaseUnknown { HRESULT Create3DPart(CATIAdpEnvironment*, CATIType_var&, CATListValCATICkeParm_var&, CATListValCATICkeParm_var&, CATIPLMProducts*&); };   // [C]
struct CATIPrdAggregatedRepresentations : CATBaseUnknown { HRESULT Iterator(CATIPrdIterator_var&); };                                             // [C]
typedef Var<CATIPrdAggregatedRepresentations> CATIPrdAggregatedRepresentations_var;
struct CATPrdFactory { static HRESULT CreatePrdFactory(const IID&, void**); };                                                                     // [C]
struct CATIMovable : CATBaseUnknown { HRESULT SetPosition(const CATMathTransformation&, const Var<CATIMovable>&); };                                 // [C] PLMModelerBaseInterfaces
typedef Var<CATIMovable> CATIMovable_var;
extern IID IID_CATIPrd3DPartReferenceFactory, IID_CATIPLMProducts, IID_CATIMmiPrtContainer;
// ---- mechanical modeler ---------------------------------------------------------
struct CATIMmiMechanicalFeature : CATBaseUnknown {}; typedef Var<CATIMmiMechanicalFeature> CATIMmiMechanicalFeature_var;
struct CATIMmiPrtContainer : CATBaseUnknown { HRESULT GetMechanicalPart(CATIMmiMechanicalFeature_var&); }; typedef Var<CATIMmiPrtContainer> CATIMmiPrtContainer_var;   // [C]
struct CATIMmiUseSetFactory : CATBaseUnknown { HRESULT CreateGeometricalSet(const CATUnicodeString&, const CATIMmiMechanicalFeature_var&, CATIMmiMechanicalFeature_var&, int); };   // [C]
typedef Var<CATIMmiUseSetFactory> CATIMmiUseSetFactory_var;
// ---- GSD ------------------------------------------------------------------
struct CATIGSMUsePoint : CATBaseUnknown {}; typedef Var<CATIGSMUsePoint> CATIGSMUsePoint_var;
struct CATIGSMUsePointCoord : CATBaseUnknown {}; typedef Var<CATIGSMUsePointCoord> CATIGSMUsePointCoord_var;
struct CATIGSMUseLinePtPt : CATBaseUnknown {}; typedef Var<CATIGSMUseLinePtPt> CATIGSMUseLinePtPt_var;
struct CATIGSMUsePolyline : CATBaseUnknown { HRESULT SetClosure(const CATBoolean); }; typedef Var<CATIGSMUsePolyline> CATIGSMUsePolyline_var;
struct CATIGSMUseLoft : CATBaseUnknown {}; typedef Var<CATIGSMUseLoft> CATIGSMUseLoft_var;
struct CATIGSMUseFactory : CATBaseUnknown {
  CATIGSMUsePointCoord_var CreatePoint(double*);                                                                                                  // [C] CreatePoint(double*)
  CATIGSMUseLinePtPt_var CreateLine(double*, double*);                                                                                            // [C] CreateLine(double*,double*)
  CATIGSMUsePolyline_var CreatePolyline(const CATLISTV(CATIMmiMechanicalFeature_var)&, const CATCkeListOf(Parm)&, const CATIMmiMechanicalFeature_var = NULL_var);   // [C]
  CATIGSMUseLoft_var CreateLoft(const CATLISTV(CATIMmiMechanicalFeature_var)&, const CATLISTV(CATIMmiMechanicalFeature_var)&); };                  // [C]
typedef Var<CATIGSMUseFactory> CATIGSMUseFactory_var;
struct CATIGSMUseProceduralView : CATBaseUnknown { HRESULT InsertInProceduralView(const CATIMmiMechanicalFeature_var& = NULL_var, CATBoolean = TRUE, const CATIMmiMechanicalFeature_var& = NULL_var); };
typedef Var<CATIGSMUseProceduralView> CATIGSMUseProceduralView_var;
// ---- Part Design ------------------------------------------------------------------
enum CatLimitMode { catOffsetLimit, catUpToNextLimit, catUpToLastLimit, catUpToPlaneLimit, catUpToSurfaceLimit, catUpThruNextLimit };          // names [C], values [E]
struct CATIPdgUsePrtFactory : CATBaseUnknown { CATIMmiMechanicalFeature_var CreatePad(const CATBaseUnknown_var&); CATIMmiMechanicalFeature_var CreateShaft(const CATBaseUnknown_var&);
  CATIMmiMechanicalFeature_var CreateCloseSurface(const CATBaseUnknown_var); };                                                                   // [C]
typedef Var<CATIPdgUsePrtFactory> CATIPdgUsePrtFactory_var;
struct CATIPdgUsePrism : CATBaseUnknown { void ModifyDirection(const CATMathDirection&); void ModifyStartType(int); void ModifyStartOffset(double); void ModifyEndType(int); void ModifyEndOffset(double); };   // [C]
typedef Var<CATIPdgUsePrism> CATIPdgUsePrism_var;
struct CATIPdgUseRevol : CATBaseUnknown { void ModifyAxis(const CATBaseUnknown_var&); void ModifyStartAngle(double); void ModifyEndAngle(double); };   // [C]
typedef Var<CATIPdgUseRevol> CATIPdgUseRevol_var;
// ---- Piping (CATPipeTubeDesignUseItf) [C] ---------------------------------------------
struct CATIPipPipingPortRef : CATBaseUnknown { enum CATPipGeomPortTypeEnum { CatPipUndefinedPort, CatPipPartPort, CatPip2PartPort, CatPipHolePort,
  CatPip2HolePort, CatPipRouteStartExtremity, CatPipRouteEndExtremity, CatPipRouteBranchPort, CatPipGeometricalMain, CatPipRouteInteriorNode }; };
struct CATIPipPartReference : CATBaseUnknown {
  HRESULT CreatePort(const CATMathPoint&, const CATMathVector&, const CATMathVector&, const CATIPipPipingPortRef::CATPipGeomPortTypeEnum&, const CATUnicodeString&, CATIPipPipingPortRef*&, CATMathPoint* = NULL);
  HRESULT ListPorts(CATLISTP(CATIPipPipingPortRef)&); };
typedef Var<CATIPipPartReference> CATIPipPartReference_var;
struct CATIPipPartInstance : CATBaseUnknown { HRESULT Connect(CATIPipPipingPortRef*, CATBaseUnknown*, CATIPipPipingPortRef*); };
typedef Var<CATIPipPartInstance> CATIPipPartInstance_var;
struct CATIPipRigidPipeReference : CATBaseUnknown {
  HRESULT AddPoint(CATIGSMUsePoint*&, int); HRESULT GetNumberOfNode(int&); HRESULT GetInteriorNode(int, CATIPipPipingPortRef*&);
  HRESULT SetBendRadiusOfNode(CATIPipPipingPortRef*&, CATICkeParm*&); HRESULT GetEndPorts(CATIPipPipingPortRef*&, CATIPipPipingPortRef*&); };
typedef Var<CATIPipRigidPipeReference> CATIPipRigidPipeReference_var;
struct CATIPipPipeInstance : CATBaseUnknown { HRESULT GetReference(CATBaseUnknown*&); HRESULT Connect(CATIPipPipingPortRef*&, CATBaseUnknown*&, CATIPipPipingPortRef*&); };
typedef Var<CATIPipPipeInstance> CATIPipPipeInstance_var;
struct CATIPipFactory : CATBaseUnknown { static HRESULT CreateFactory(CATIPipFactory*&);
  HRESULT CreateRigidPipe(CATIPipPipeInstance*&, CATBaseUnknown*&, CATIPipRigidPipeReference*&, CATListValCATICkeParm_var*&, CATOmbLifeCycleRootsBag&); };
// ---- command / dialog (syntax only; same as HWO v03/v05 stubs) -----------------------------------------
enum CATStatusChangeRC { CATStatusChangeRCCompleted };
struct CATNotification {}; typedef void* CATCommandClientData;
enum { CATCommandMsgRequestExclusiveMode };
struct CATCommand : CATBaseUnknown { CATCommand(CATCommand*, const char*); virtual ~CATCommand(); void RequestStatusChange(int); void RequestDelayedDestruction();
  template<class F> void AddAnalyseNotificationCB(void*, CATNotification*, F, void*) {}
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
