// ======================================================================
// Stub CAA headers for HWOCataImport.edu (v03), transcribed from the R2026x refman signatures
// (Source/win_b64.doc/generated/refman: CATGSMUseItf, CATPartUseItf, KnowledgeInterfaces, CATMecModUseItf,
//  CATMecModLiveUseItf, CATPipeTubeDesignUseItf, CATPLMComponentInterfaces) + the HWO v05 stubs.
// Purpose: compile-check that the builder calls documented methods with documented argument types,
// and run the builder logic against a recording mock. NOT the real headers.
// Methods are non-virtual on purpose: the mock defines them and records the calls.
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
struct CATBaseUnknown { virtual ~CATBaseUnknown(){} unsigned long Release(); };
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
typedef Var<CATBaseUnknown> CATBaseUnknown_var;
class CATUnicodeString {
public:
  std::string s;
  CATUnicodeString() {} CATUnicodeString(const char* c) : s(c ? c : "") {}
  int GetLengthInChar() const { return (int)s.size(); } const char* ConvertToChar() const { return s.c_str(); }
};
struct CATMathPoint { double x = 0, y = 0, z = 0; CATMathPoint() {} CATMathPoint(double a, double b, double c) : x(a), y(b), z(c) {} };
struct CATMathVector { double x = 0, y = 0, z = 0; CATMathVector() {} CATMathVector(double a, double b, double c) : x(a), y(b), z(c) {} };
struct CATError {};
HRESULT CATReturnError(CATError*);
#define CATTry try
#define CATCatch(T, v) catch (T* v)
#define CATEndTry
// ---- frame ---------------------------------------------------------------
struct CATPathElement { void InitToLeafElement(); CATBaseUnknown* NextFatherElement(); };
struct CATFrmEditor { static CATFrmEditor* GetCurrentEditor(); CATPathElement GetUIActiveObject(); };
// ---- PLM / object modeler ------------------------------------------------
struct CATIPLMNavReference : CATBaseUnknown {}; typedef Var<CATIPLMNavReference> CATIPLMNavReference_var;
struct CATIPLMNavOccurrence : CATBaseUnknown { HRESULT GetRelatedReference(CATIPLMNavReference*&); }; typedef Var<CATIPLMNavOccurrence> CATIPLMNavOccurrence_var;
struct CATIAlias : CATBaseUnknown { void SetAlias(const CATUnicodeString&); }; typedef Var<CATIAlias> CATIAlias_var;
struct CATIUseEntity : CATBaseUnknown {}; typedef Var<CATIUseEntity> CATIUseEntity_var;
struct DataCommonProtocolServices { static HRESULT Update(const CATIUseEntity_var&); };
// ---- KnowledgeInterfaces (REF signatures) ----------------------------------
struct CATICkeParm : CATBaseUnknown {}; typedef Var<CATICkeParm> CATICkeParm_var;
typedef CATLISTV(CATBaseUnknown_var)* CATCkeListOfParm;                    // [C] typedef_CATCkeListOfParm
#define CATCkeListOf(x) CATList<CATICkeParm_var>                            // [E] macro of CATICkeParm.h
struct CATCke { typedef int Boolean; };
struct CATICkeParmFactory : CATBaseUnknown {
  CATICkeParm_var CreateLength(const CATUnicodeString&, const double); CATICkeParm_var CreateReal(const CATUnicodeString&, const double);
  CATICkeParm_var CreateAngle(const CATUnicodeString&, const double); CATICkeParm_var CreateString(const CATUnicodeString&, const CATUnicodeString&); };
typedef Var<CATICkeParmFactory> CATICkeParmFactory_var;
struct CATIParmPublisher : CATBaseUnknown { void AppendElement(const CATBaseUnknown_var&); }; typedef Var<CATIParmPublisher> CATIParmPublisher_var;
struct CATICkeRelation : CATBaseUnknown {}; typedef Var<CATICkeRelation> CATICkeRelation_var;
struct CATIDesignTable : CATBaseUnknown { enum DTError { CATNoError };
  DTError AddAssociation(const CATUnicodeString&, const CATICkeParm_var&); DTError SetCurrentConfiguration(const int); };
typedef Var<CATIDesignTable> CATIDesignTable_var;
struct CATICkeRelationFactory : CATBaseUnknown {
  CATICkeRelation_var CreateFormula(const CATUnicodeString&, const CATUnicodeString&, const CATUnicodeString&, const CATICkeParm_var&,
                                    const CATCkeListOfParm, const CATUnicodeString&, const CATIParmPublisher_var& = NULL_var, const CATCke::Boolean& = 1);
  CATICkeRelation_var CreateProgram(const CATUnicodeString&, const CATUnicodeString&, const CATUnicodeString&, const CATCkeListOfParm,
                                    const CATUnicodeString&, const CATIParmPublisher_var& = NULL_var, const CATCke::Boolean& = 1);
  CATIDesignTable_var CreateDesignTable(const CATUnicodeString&, const CATUnicodeString&, const CATUnicodeString&, int = 1, int = 0); };
typedef Var<CATICkeRelationFactory> CATICkeRelationFactory_var;
// ---- mechanical modeler ------------------------------------------------------
struct CATIMmiPrtContainer : CATBaseUnknown {}; typedef Var<CATIMmiPrtContainer> CATIMmiPrtContainer_var;
struct CATIMmiMechanicalFeature : CATBaseUnknown { HRESULT GetPrtContainer(CATIMmiPrtContainer_var&); }; typedef Var<CATIMmiMechanicalFeature> CATIMmiMechanicalFeature_var;
struct CATIMmiUsePrtPart : CATBaseUnknown {}; typedef Var<CATIMmiUsePrtPart> CATIMmiUsePrtPart_var;
struct CATIMmiUseSetFactory : CATBaseUnknown { HRESULT CreateGeometricalSet(const CATUnicodeString&, const CATIMmiMechanicalFeature_var&, CATIMmiMechanicalFeature_var&, int); };
typedef Var<CATIMmiUseSetFactory> CATIMmiUseSetFactory_var;
struct CATIMf3DAxisSystem : CATBaseUnknown {}; typedef Var<CATIMf3DAxisSystem> CATIMf3DAxisSystem_var;
struct CATIMf3DAxisSystemFactory : CATBaseUnknown { HRESULT CreateAxisSystem(const CATICkeParm_var iCoord[4][3], CATIMf3DAxisSystem_var&); };
typedef Var<CATIMf3DAxisSystemFactory> CATIMf3DAxisSystemFactory_var;
// ---- GSD (REF CATIGSMUseFactory) ------------------------------------------------
enum CATGSMOrientation { CATGSMSameOrientation, CATGSMInvertOrientation, CATGSMKoOrientation };       // [C] enum_CATGSMOrientation
struct CATIGSMUsePointCoord : CATBaseUnknown {}; typedef Var<CATIGSMUsePointCoord> CATIGSMUsePointCoord_var;
struct CATIGSMUseDirection : CATBaseUnknown {}; typedef Var<CATIGSMUseDirection> CATIGSMUseDirection_var;
struct CATIGSMUseLinePtDir : CATBaseUnknown {}; typedef Var<CATIGSMUseLinePtDir> CATIGSMUseLinePtDir_var;
struct CATIGSMUseCircleCenterAxis : CATBaseUnknown {}; typedef Var<CATIGSMUseCircleCenterAxis> CATIGSMUseCircleCenterAxis_var;
struct CATIGSMUsePlaneEquation : CATBaseUnknown {}; typedef Var<CATIGSMUsePlaneEquation> CATIGSMUsePlaneEquation_var;
struct CATIGSMUsePolyline : CATBaseUnknown { HRESULT SetClosure(const CATBoolean); }; typedef Var<CATIGSMUsePolyline> CATIGSMUsePolyline_var;
struct CATIGSMUseLoft : CATBaseUnknown {}; typedef Var<CATIGSMUseLoft> CATIGSMUseLoft_var;
struct CATIGSMUseSphere : CATBaseUnknown {}; typedef Var<CATIGSMUseSphere> CATIGSMUseSphere_var;
struct CATIGSMUseFactory : CATBaseUnknown {
  CATIGSMUsePointCoord_var CreatePoint(const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var);
  CATIGSMUseDirection_var CreateDirection(const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var);
  CATIGSMUseLinePtDir_var CreateLine(const CATIMmiMechanicalFeature_var, const CATIGSMUseDirection_var, const CATICkeParm_var, const CATICkeParm_var,
                                     const CATGSMOrientation, const CATIMmiMechanicalFeature_var = NULL_var);
  CATIGSMUseCircleCenterAxis_var CreateCircle(const CATIMmiMechanicalFeature_var, const CATIMmiMechanicalFeature_var, const CATICkeParm_var, CATBoolean);
  CATIGSMUsePlaneEquation_var CreatePlane(const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var);
  CATIGSMUsePolyline_var CreatePolyline(const CATLISTV(CATIMmiMechanicalFeature_var)&, const CATCkeListOf(Parm)&, const CATIMmiMechanicalFeature_var = NULL_var);
  CATIGSMUseLoft_var CreateLoft(const CATLISTV(CATIMmiMechanicalFeature_var)&, const CATLISTV(CATIMmiMechanicalFeature_var)&);
  CATIGSMUseSphere_var CreateSphere(const CATIMmiMechanicalFeature_var, const CATIMmiMechanicalFeature_var, const CATICkeParm_var, const CATICkeParm_var,
                                    const CATICkeParm_var, const CATICkeParm_var, const CATICkeParm_var); };
typedef Var<CATIGSMUseFactory> CATIGSMUseFactory_var;
struct CATIGSMUseProceduralView : CATBaseUnknown { HRESULT InsertInProceduralView(const CATIMmiMechanicalFeature_var& = NULL_var, CATBoolean = TRUE, const CATIMmiMechanicalFeature_var& = NULL_var); };
typedef Var<CATIGSMUseProceduralView> CATIGSMUseProceduralView_var;
// ---- Part Design (REF CATIPdgUsePrtFactory / CATIPdgUsePrism / CATIPdgUseRevol) ----------------------
enum CatLimitMode { catOffsetLimit, catUpToNextLimit, catUpToLastLimit, catUpToPlaneLimit, catUpToSurfaceLimit, catUpThruNextLimit };   // names [C], values [E]
struct CATIPdgUsePrtFactory : CATBaseUnknown {
  CATIMmiMechanicalFeature_var CreatePad(const CATBaseUnknown_var& = NULL_var); CATIMmiMechanicalFeature_var CreatePocket(const CATBaseUnknown_var& = NULL_var);
  CATIMmiMechanicalFeature_var CreateShaft(const CATBaseUnknown_var& = NULL_var); CATIMmiMechanicalFeature_var CreateGroove(const CATBaseUnknown_var& = NULL_var);
  CATIMmiMechanicalFeature_var CreateCloseSurface(const CATBaseUnknown_var); };
typedef Var<CATIPdgUsePrtFactory> CATIPdgUsePrtFactory_var;
struct CATIPdgUsePrism : CATBaseUnknown { void ModifyDirection(const CATBaseUnknown_var&); void ModifyStartType(int); void ModifyStartOffset(double);
  void ModifyEndType(int); void ModifyEndInit(const CATBaseUnknown_var&); }; typedef Var<CATIPdgUsePrism> CATIPdgUsePrism_var;
struct CATIPdgUseRevol : CATBaseUnknown { void ModifyAxis(const CATBaseUnknown_var&); void ModifyStartAngle(double); void ModifyEndAngle(double);
  CATICkeParm_var GetEndAngleParm(); }; typedef Var<CATIPdgUseRevol> CATIPdgUseRevol_var;
// ---- Piping (REF CATIPipPartReference / CATIPipPipingPortRef) ---------------------------------------
struct CATIPipPipingPortRef : CATBaseUnknown { enum CATPipGeomPortTypeEnum { CatPipUndefinedPort, CatPipPartPort, CatPip2PartPort, CatPipHolePort,
  CatPip2HolePort, CatPipRouteStartExtremity, CatPipRouteEndExtremity, CatPipRouteBranchPort, CatPipGeometricalMain, CatPipRouteInteriorNode }; };
struct CATIPipPartReference : CATBaseUnknown { HRESULT CreatePort(const CATMathPoint&, const CATMathVector&, const CATMathVector&,
  const CATIPipPipingPortRef::CATPipGeomPortTypeEnum&, const CATUnicodeString&, CATIPipPipingPortRef*&, CATMathPoint* = NULL); };
typedef Var<CATIPipPartReference> CATIPipPartReference_var;
// ---- command / dialog (syntax only; same as HWO v05 stubs) -----------------------------------------
enum CATStatusChangeRC { CATStatusChangeRCCompleted };
struct CATNotification {}; typedef void* CATCommandClientData;
enum { CATCommandMsgRequestExclusiveMode };
struct CATCommand : CATBaseUnknown { CATCommand(CATCommand*, const char*); virtual ~CATCommand(); void RequestStatusChange(int); void RequestDelayedDestruction();
  template<class F> void AddAnalyseNotificationCB(void*, CATNotification*, F, void*) {}
  virtual CATStatusChangeRC Activate(CATCommand*, CATNotification*); virtual CATStatusChangeRC Cancel(CATCommand*, CATNotification*); };
typedef void (CATCommand::*CATCommandMethod)(CATCommand*, CATNotification*, CATCommandClientData);
#define CATDeclareClass static int _dummyClass
#define CATCreateClass(c) int c::_dummyClass = 0
// v04: Dialog classes per refman Dialog framework pages (CATDialog, CATDlgDialog, CATDlgFile, CATDlgCombo, CATDlgLabel, CATDlgEditor)
struct CATString { CATString(const char*); };
typedef unsigned long CATULong; typedef CATULong CATDlgStyle;
enum : CATULong { CATDlgWndModal = 1, CATDlgShow, CATDlgHide, CATDlgNfyInformation, CATDlgFolderChooser = 0x100, CATDlgWndBtnOKCancel = 0x200,
  CATDlgGridLayout = 0x400 /*[E]*/, CATDlgCmbDropDown = 0x800, CATDlgEdtReadOnly = 0x1000, CATDlgEdtMultiline = 0x2000 };
enum : unsigned int { CATGRID_LEFT = 1 /*[E]*/, CATGRID_4SIDES = 15 /*[E]*/ };
struct CATDialog : CATCommand { CATDialog(); void SetTitle(const CATUnicodeString&); void SetVisibility(CATULong);
  void SetGridConstraints(short, short, short, short, unsigned int); };
struct CATDlgWindow : CATDialog {};
struct CATDlgDialog : CATDialog { CATDlgDialog(CATDialog*, const CATString&, CATDlgStyle = 0);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaCANCELNotification(); };
struct CATDlgFile : CATDialog { CATDlgFile(CATDialog*, const CATString&, CATDlgStyle = 0); void SetFilterStrings(CATUnicodeString*, CATUnicodeString*, int);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaCANCELNotification(); void GetSelection(CATUnicodeString&);
  void SetDirectory(const CATUnicodeString&); void GetDirectory(CATUnicodeString&); };
struct CATDlgCombo : CATDialog { CATDlgCombo(CATDialog*, const CATString&, CATDlgStyle = 0); void SetLine(const CATUnicodeString&, int = -1, CATULong = 0);
  void ClearLine(); void SetSelect(int, int = 1); int GetSelect(); CATNotification* GetComboSelectNotification(); void SetVisibleTextWidth(int); };
struct CATDlgLabel : CATDialog { CATDlgLabel(CATDialog*, const CATString&, CATDlgStyle = 0); };
struct CATDlgEditor : CATDialog { CATDlgEditor(CATDialog*, const CATString&, CATDlgStyle = 0); void SetText(const CATUnicodeString&, int = 0); void SetVisibleTextHeight(int); };
struct CATDlgNotify : CATDialog { CATDlgNotify(CATDialog*, const CATString&, CATDlgStyle); int DisplayBlocked(const CATUnicodeString&, const CATUnicodeString&); };
// System CATLib.h [C]
enum CATLibStatus { CATLibSuccess, CATLibError };
#define CATMaxPathSize 1024
struct CATDirectory { void *h; };
struct CATDirectoryEntry { char name[CATMaxPathSize]; };
CATLibStatus CATOpenDirectory(const char*, CATDirectory*);
CATLibStatus CATReadDirectory(CATDirectory*, CATDirectoryEntry*, int*);
CATLibStatus CATCloseDirectory(CATDirectory*);
struct CATApplicationFrame { static CATApplicationFrame* GetFrame(); CATDlgWindow* GetMainWindow(); };
