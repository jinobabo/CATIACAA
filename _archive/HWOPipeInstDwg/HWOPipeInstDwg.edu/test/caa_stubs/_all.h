// ======================================================================
// Stub CAA headers for HWOPipeInstDwg.edu (v01). Method names and argument types transcribed from the R2026x refman
// (Source/win_b64.doc/generated/refman/L1Class.txt + DraftingUseItf, CATDraftingGenUseItf, CATAnnotationUseItf, CATSketcherUseItf,
//  CATPipeTubeDesignUseItf, CATSrsUseItf, CATPLMComponentInterfaces, PLMModelerBaseInterfaces, KnowledgeInterfaces, Mathematics).
// Purpose: syntax-check that the CAA layer calls documented methods with documented argument types. NOT the real headers.
// Return types not printed by L1Class.txt are marked [E].
// ======================================================================
#pragma once
#include <cstddef>
#include <vector>
#include <string>
typedef long HRESULT;
typedef int CATBoolean;
typedef int boolean;
typedef int CATLONG32;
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
struct IUnknown { virtual ~IUnknown(){} unsigned long Release(); unsigned long AddRef(); HRESULT QueryInterface(const IID&, void**); };
struct CATBaseUnknown : IUnknown {};
template<class T> struct Var {
  CATBaseUnknown* p = nullptr;
  Var() {} Var(int) {} Var(CATBaseUnknown* q) : p(q) {}
  template<class U> Var(const Var<U>& o) : p(o.p) {}
  T* operator->() const { return (T*)p; }
  operator T*() const { return (T*)p; }
  bool operator!() const { return !p; }
};
#define NULL_var 0
template<class T> struct CATList { std::vector<T> v; void Append(const T& x) { v.push_back(x); } int Size() const { return (int)v.size(); } T& operator[](int i) { return v[i - 1]; } };
#define CATLISTV(T) CATList<T>
#define CATLISTP(T) CATList<T*>
typedef Var<CATBaseUnknown> CATBaseUnknown_var;
class CATUnicodeString { public: std::string s; CATUnicodeString() {} CATUnicodeString(const char* c) : s(c ? c : "") {}
  int GetLengthInChar() const { return (int)s.size(); } const char* ConvertToChar() const { return s.c_str(); } void ConvertToWChar(wchar_t*) const; };
typedef CATList<CATUnicodeString> CATListOfCATUnicodeString;
// ---- Mathematics [C]
struct CATMathPoint { CATMathPoint() {} CATMathPoint(double, double, double) {} double GetX() const; double GetY() const; double GetZ() const; };
struct CATMathVector { CATMathVector() {} CATMathVector(double, double, double) {} };
struct CATMathDirection { CATMathDirection() {} CATMathDirection(double, double, double) {} };
struct CATMathPoint2D { CATMathPoint2D() {} CATMathPoint2D(double, double) {} };
struct CATMathPlane { CATMathPlane() {} CATMathPlane(const CATMathPoint&, const CATMathVector&, const CATMathVector&) {} };   // [D] constructor
struct CATMathTransformation { void GetCoefficients(double[], CATLONG32) const; };
// ---- frame / dialog (same as HWOPipeNative v01 stubs)
struct CATFrmEditor { static CATFrmEditor* GetCurrentEditor(); };
// ---- object modeler / PLM [C]
struct CATIUnknownList : CATBaseUnknown { HRESULT Add(unsigned int, IUnknown*); HRESULT Count(unsigned int*); HRESULT Item(unsigned int, IUnknown**); };
struct CATIAlias : CATBaseUnknown { CATUnicodeString GetAlias(); };
struct CATIPLMComponent : CATBaseUnknown {};
typedef CATList<CATIPLMComponent*> CATListPtrCATIPLMComponent;
struct CATPLMComponentInterfacesServices { static HRESULT GetEditedRootPLMComponents(CATFrmEditor*, CATListPtrCATIPLMComponent&); };
struct CATIPsiRepresentationReference : CATBaseUnknown {};
struct CATIPLMNavReference : CATBaseUnknown {};
struct CATIPLMNavInstance : CATBaseUnknown { HRESULT GetFather(CATIPLMNavReference*&); };
struct CATIPLMNavOccurrence;
typedef CATList<CATIPLMNavOccurrence*> CATListPtrCATIPLMNavOccurrence;
struct CATIPLMNavOccurrence : CATBaseUnknown { HRESULT GetFather(CATIPLMNavOccurrence*&); HRESULT GetRelatedInstance(CATIPLMNavInstance*&); HRESULT ListChildren(CATListPtrCATIPLMNavOccurrence&); };
struct CATIPLMNavEntity : CATBaseUnknown { HRESULT GetPublicAttributes(CATListOfCATUnicodeString&, CATListOfCATUnicodeString&); };
struct CATIMovable; typedef Var<CATIMovable> CATIMovable_var;
struct CATIMovable : CATBaseUnknown { CATMathTransformation GetPosition(CATIMovable_var&); };   // [E] return type
// ---- Knowledge [C]
struct CATICkeParm : CATBaseUnknown { CATUnicodeString Show(); };
// ---- Piping [C]
struct CATIPipPipingPortRef : CATBaseUnknown { HRESULT GetConstraintElements(CATMathPoint*&, CATMathVector*&, CATMathVector*&); };
struct CATIPipPartReference : CATBaseUnknown { HRESULT ListPorts(CATLISTP(CATIPipPipingPortRef)&); HRESULT GetSubTypePart(CATUnicodeString&); };
struct CATIPipPartInstance : CATBaseUnknown { HRESULT GetReference(CATIPipPartReference*&); HRESULT GetLogicalObject(CATBaseUnknown*&); };
struct CATIPipPipeInstance : CATBaseUnknown { HRESULT GetReference(CATBaseUnknown*&); HRESULT GetLogicalObject(CATBaseUnknown*&); };
struct CATIPipRigidPipeReference : CATBaseUnknown { HRESULT GetCoordinateofNode(CATLISTP(CATMathPoint)&, CATBaseUnknown*); };
struct CATIPipSupportInstance : CATBaseUnknown {};
struct CATIPipEquipmentInstance : CATBaseUnknown { HRESULT GetLogicalObject(CATBaseUnknown*&); };
struct CATIPipAttrAccess : CATBaseUnknown { HRESULT GetAttrValue(CATICkeParm*&, CATUnicodeString&); };
// ---- SRS [C]
struct CATISrsUseCoordinateConverter : CATBaseUnknown { HRESULT ConvertSrsCoordToAbsoluteCoord(CATLISTV(CATUnicodeString)&, CATMathPoint&); };
struct CATSrsUseInstantiateService { static HRESULT CreateSrsCoordinateConverter(CATISrsUseCoordinateConverter*&); };
// ---- Drafting [C]
enum DftGenUpdate { DftGenUpdateDummy };
struct CATDftGenViewProperties;
struct CATIDftGenerSpec : CATBaseUnknown { HRESULT GetGenViewLinks(CATIUnknownList**); HRESULT GetRootOccurrence(CATIPLMNavOccurrence**); };
struct CATIDftView : CATBaseUnknown { HRESULT GetGenerSpec(CATIDftGenerSpec**); HRESULT Activate(); HRESULT SetViewName(wchar_t*); HRESULT SetScale(double); };
struct CATIDftSheet : CATBaseUnknown { HRESULT GetViews(CATIUnknownList**); };
struct CATIDftDrawing : CATBaseUnknown { HRESULT GetActiveSheet(CATIDftSheet**); };
struct CATDftDrawingPLMServices { static HRESULT GetDrawingRoot(CATIPsiRepresentationReference*, CATIDftDrawing**); };
struct CATIDftGenViewFactory : CATBaseUnknown { HRESULT CreateFrontView(double*, CATMathPlane, CATIUnknownList*, CATIDftView**, CATUnicodeString, CATBoolean, CATDftGenViewProperties*, CATBoolean); };
struct CATIDftGenViewModification : CATBaseUnknown { HRESULT AddClippingBox(CATMathPoint, CATMathPoint, CATMathPoint, CATMathPoint, CATBoolean); };
struct CATIDftGenViewUpdate : CATBaseUnknown { HRESULT Update(DftGenUpdate); };
// ---- Annotation [C]
enum DftFrameType { DftNone, DftRectangle, DftSquare, DftCircle, DftScoredCircle, DftDiamond, DftTriangle, DftRightFlag, DftLeftFlag, DftBothFlag, DftOblong };
enum CATSymbolType { FULLCIRCLE };                              // [E] value name (Visualization)
enum CATDrwDimType { DrwDimDistance };
enum CATDrwDimRepresentation { DrwDimAuto };
struct CATIDftText : CATBaseUnknown { HRESULT SetString(CATUnicodeString&); }; typedef Var<CATIDftText> CATIDftText_var;
struct CATIDftTextProperties : CATBaseUnknown { HRESULT SetFontSize(double); HRESULT SetFrameType(DftFrameType); HRESULT SetUnderline(boolean); };
struct CATIDftAnnotation : CATBaseUnknown { HRESULT SetOrientation(double); };
struct CATIDftLeader : CATBaseUnknown {};
struct CATIDftElementWithLeader : CATBaseUnknown { HRESULT AddLeader(int, double[2], CATIDftLeader**, CATSymbolType); };
struct CATIDftBaseAnnotationFactory : CATBaseUnknown { HRESULT CreateText(CATMathPoint2D&, CATIDftText_var&); };
struct CATIDftDimensionReference : CATBaseUnknown {}; typedef Var<CATIDftDimensionReference> CATIDftDimensionReference_var;
typedef CATList<CATIDftDimensionReference*> CATListPtrCATIDftDimensionReference;
struct CATIDrwDimDimension : CATBaseUnknown {}; typedef Var<CATIDrwDimDimension> CATIDrwDimDimension_var;
struct CATDimDefinition { CATDrwDimType DimensionType; CATDrwDimRepresentation Orientation; double OrientationAngle; void SetLocationPoint(double*); };
struct CATIDftDimensionFactory : CATBaseUnknown { HRESULT CreateDimensionReference(CATBaseUnknown*, CATMathPoint2D&, CATIDftDimensionReference_var&);
  HRESULT CreateDimension(CATListPtrCATIDftDimensionReference&, CATDimDefinition*, CATIDrwDimDimension_var&); };
struct CATISktUse2DWFFactory : CATBaseUnknown { CATBaseUnknown_var CreateLine(double*, double*); CATBaseUnknown_var CreatePoint(double*); CATBaseUnknown_var CreateCircle(double*, double); };   // [E] return type
// ---- IIDs
#define DECL_IID(x) extern const IID IID_##x;
DECL_IID(CATIMovable) DECL_IID(CATIPLMNavEntity) DECL_IID(CATIPipAttrAccess) DECL_IID(CATIPipPipeInstance) DECL_IID(CATIPipRigidPipeReference)
DECL_IID(CATIAlias) DECL_IID(CATIPipSupportInstance) DECL_IID(CATIPipEquipmentInstance) DECL_IID(CATIPipPartInstance) DECL_IID(CATIPsiRepresentationReference)
DECL_IID(CATIDftView) DECL_IID(CATIDftGenViewFactory) DECL_IID(CATIDftGenViewModification) DECL_IID(CATIDftGenViewUpdate) DECL_IID(CATIDftBaseAnnotationFactory)
DECL_IID(CATIDftDimensionFactory) DECL_IID(CATISktUse2DWFFactory) DECL_IID(CATIDftTextProperties) DECL_IID(CATIDftAnnotation) DECL_IID(CATIDftElementWithLeader)
// ---- command / dialog (as HWOPipeNative v01 stubs)
struct CATNotification {}; typedef void* CATCommandClientData; enum CATStatusChangeRC { CATStatusChangeRCCompleted };
enum { CATCommandMsgRequestExclusiveMode, CATDlgWndModal, CATDlgShow, CATDlgHide, CATDlgNfyInformation };
struct CATDialog {};
struct CATCommand : CATBaseUnknown { CATCommand(CATCommand*, const char*) {} virtual ~CATCommand() {} void RequestStatusChange(int); void RequestDelayedDestruction();
  typedef void (CATCommand::*CATCommandMethod)(CATCommand*, CATNotification*, CATCommandClientData);
  void AddAnalyseNotificationCB(CATCommand*, CATNotification*, CATCommandMethod, CATCommandClientData); };
typedef CATCommand::CATCommandMethod CATCommandMethod;
struct CATDlgWindow : CATDialog {};
struct CATApplicationFrame { static CATApplicationFrame* GetFrame(); CATDlgWindow* GetMainWindow(); };
struct CATDlgFile : CATCommand { CATDlgFile(CATDialog*, const char*, int) : CATCommand(0, "") {} void SetFilterStrings(CATUnicodeString*, CATUnicodeString*, int); void SetTitle(const char*);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaCANCELNotification(); void SetVisibility(int); void GetSelection(CATUnicodeString&); };
struct CATDlgNotify : CATCommand { CATDlgNotify(CATDialog*, const char*, int) : CATCommand(0, "") {} void DisplayBlocked(const CATUnicodeString&, const CATUnicodeString&); };
#define CATDeclareClass
#define CATCreateClass(x)
