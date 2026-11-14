// ======================================================================
// Stub CAA headers for the HWO Pipe Support packages (OUT-223 HWOSuppRule, OUT-224 HWOSuppModel, OUT-225 HWOSuppUtil) v01.
// Method names and argument types transcribed from the R2026x refman (Source/win_b64.doc/generated/refman/L1Class.txt and class pages):
//   Dialog, DialogEngine, AfrFoundation, CATPipeTubeDesignUseItf, CATPLMComponentInterfaces, PLMModelerBaseInterfaces,
//   ProductStructureInterfaces, KnowledgeInterfaces, CATMecModLiveUseItf, CATMecModUseItf, CATGSMUseItf, CATStrUseItf,
//   CATPLMUpdateUseItf, Mathematics, VisualizationInterfaces.
// Purpose: compile-check that the CAA layers call documented methods with documented argument types. NOT the real headers.
// Constructors of Dialog classes and style constants are not in L1Class.txt: standard CAA usage [D].
// ======================================================================
#pragma once
#include <cstddef>
#include <vector>
#include <string>
typedef long HRESULT;
typedef int CATBoolean;
typedef int boolean;
typedef int CATLONG32;
typedef unsigned long CATULong;
typedef long CATDlgStyle;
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
#define E_UNEXPECTED ((HRESULT)0x8000FFFFL)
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
  template<class U> bool operator==(const Var<U>& o) const { return p == o.p; }
};
#define NULL_var 0
template<class T> struct CATList { std::vector<T> v; void Append(const T& x) { v.push_back(x); } int Size() const { return (int)v.size(); }
  T& operator[](int i) { return v[i - 1]; } const T& operator[](int i) const { return v[i - 1]; } void RemoveAll() { v.clear(); } };
#define CATLISTV(T) CATList<T>
#define CATLISTP(T) CATList<T*>
typedef Var<CATBaseUnknown> CATBaseUnknown_var;
class CATUnicodeString { public: std::string s; CATUnicodeString() {} CATUnicodeString(const char* c) : s(c ? c : "") {}
  int GetLengthInChar() const { return (int)s.size(); } const char* ConvertToChar() const { return s.c_str(); }
  CATUnicodeString& operator+=(const CATUnicodeString& o) { s += o.s; return *this; } bool operator==(const CATUnicodeString& o) const { return s == o.s; }
  CATUnicodeString SubString(int, int) const; };
typedef CATList<CATUnicodeString> CATListValCATUnicodeString;
typedef CATListValCATUnicodeString CATListOfCATUnicodeString;
typedef CATList<int> CATListOfInt;
typedef CATList<double> CATListOfDouble;
typedef CATList<CATBaseUnknown_var> CATListValCATBaseUnknown_var;
struct CATString { CATString(const char*); };
// ---- Mathematics [C]
struct CATMathPoint { CATMathPoint() {} CATMathPoint(double, double, double) {} double GetX() const; double GetY() const; double GetZ() const; };
struct CATMathVector { CATMathVector() {} CATMathVector(double, double, double) {} };
struct CATMathPlane {};
struct CATMathTransformation { CATMathTransformation(); void GetCoefficients(double[], CATLONG32) const; void SetCoefficients(const double[], CATLONG32); };
struct CATError {};
HRESULT CATReturnError(CATError*);
#define CATTry try
#define CATCatch(T, v) catch (T* v)
#define CATEndTry
// ---- frame / CSO / path [C] AfrFoundation, VisualizationInterfaces
struct CATPathElement { void InitToLeafElement(); CATBaseUnknown* NextFatherElement(); CATBaseUnknown* CurrentElement(); CATBaseUnknown* FindElement(const IID&); };
struct CATCSO { int GetSize(); void InitElementList(); CATBaseUnknown* NextElement(); };
struct CATFrmEditor { static CATFrmEditor* GetCurrentEditor(); CATPathElement GetUIActiveObject(); CATCSO* GetCSO(); };
// ---- PLM / object modeler [C]
struct CATIPLMNavOccurrence;
typedef CATList<CATIPLMNavOccurrence*> CATListPtrCATIPLMNavOccurrence;
struct CATIPLMNavReference : CATBaseUnknown {}; typedef Var<CATIPLMNavReference> CATIPLMNavReference_var;
struct CATIPLMNavInstance : CATBaseUnknown { HRESULT GetFather(CATIPLMNavReference*&); HRESULT GetReferenceInstanceOf(CATIPLMNavReference*&); };
struct CATIPLMNavOccurrence : CATBaseUnknown { HRESULT GetFather(CATIPLMNavOccurrence*&); HRESULT GetRelatedInstance(CATIPLMNavInstance*&);
  HRESULT GetRelatedReference(CATIPLMNavReference*&); HRESULT ListChildren(CATListPtrCATIPLMNavOccurrence&); };
typedef Var<CATIPLMNavOccurrence> CATIPLMNavOccurrence_var;
struct CATIPLMNavEntity : CATBaseUnknown { HRESULT GetPublicAttributes(CATListOfCATUnicodeString&, CATListOfCATUnicodeString&); };
struct CATIAlias : CATBaseUnknown { CATUnicodeString GetAlias(); void SetAlias(const CATUnicodeString&); }; typedef Var<CATIAlias> CATIAlias_var;
struct CATIMovable; typedef Var<CATIMovable> CATIMovable_var;
struct CATIMovable : CATBaseUnknown { CATMathTransformation GetPosition(CATIMovable_var&); HRESULT GetAbsPosition(CATMathTransformation&);
  HRESULT SetAbsPosition(CATMathTransformation&); HRESULT ApplyTransformation(CATMathTransformation&, CATIMovable_var&); };   // [C] names; [E] return types
struct CATIUseEntity : CATBaseUnknown {}; typedef Var<CATIUseEntity> CATIUseEntity_var;
struct DataCommonProtocolServices { static HRESULT Update(const CATIUseEntity_var&); static HRESULT CanDelete(const CATIUseEntity_var&, CATBoolean&); static HRESULT Delete(const CATIUseEntity_var&); };
// ---- Knowledge [C]
struct CATICkeParm : CATBaseUnknown { CATUnicodeString Show(); void Valuate(double); void Valuate(const CATUnicodeString&); void ValuateReal(const CATUnicodeString&);
  CATUnicodeString Name(); }; typedef Var<CATICkeParm> CATICkeParm_var;
typedef CATList<CATICkeParm_var> CATListValCATICkeParm_var;
struct CATICkeParmFactory : CATBaseUnknown { CATICkeParm_var CreateLength(const CATUnicodeString&, double); CATICkeParm_var CreateReal(const CATUnicodeString&, double);
  CATICkeParm_var CreateString(const CATUnicodeString&, const CATUnicodeString&); CATICkeParm_var CreateInteger(const CATUnicodeString&, int); };
typedef Var<CATICkeParmFactory> CATICkeParmFactory_var;
struct CATIVisitor;
struct CATIVisitor;
struct CATIParmPublisher : CATBaseUnknown { void AppendElement(CATBaseUnknown_var&); void RemoveElement(CATBaseUnknown_var&);
  void VisitChildren(CATIVisitor*, int); }; typedef Var<CATIParmPublisher> CATIParmPublisher_var;
// ---- Mechanical modeler / GSD [C]
struct CATIMmiMechanicalFeature;
struct CATIMmiPrtContainer : CATBaseUnknown { HRESULT GetMechanicalPart(Var<CATIMmiMechanicalFeature>&); }; typedef Var<CATIMmiPrtContainer> CATIMmiPrtContainer_var;
struct CATIMmiMechanicalFeature : CATBaseUnknown { HRESULT GetPrtContainer(CATIMmiPrtContainer_var&); HRESULT GetMechanicalFather(Var<CATIMmiMechanicalFeature>&); };
typedef Var<CATIMmiMechanicalFeature> CATIMmiMechanicalFeature_var;
typedef CATList<CATIMmiMechanicalFeature_var> CATListValCATIMmiMechanicalFeature_var;
struct CATIMmiUseSetFactory : CATBaseUnknown { HRESULT CreateGeometricalSet(const CATUnicodeString&, const CATIMmiMechanicalFeature_var&, CATIMmiMechanicalFeature_var&, int); }; typedef Var<CATIMmiUseSetFactory> CATIMmiUseSetFactory_var;
struct CATIGSMUsePointCoord : CATBaseUnknown { HRESULT GetCoordinates(CATICkeParm_var&, CATICkeParm_var&, CATICkeParm_var&); }; typedef Var<CATIGSMUsePointCoord> CATIGSMUsePointCoord_var;
struct CATIGSMUseFactory : CATBaseUnknown { CATIGSMUsePointCoord_var CreatePoint(CATICkeParm_var, CATICkeParm_var, CATICkeParm_var); }; typedef Var<CATIGSMUseFactory> CATIGSMUseFactory_var;
struct CATIGSMUseProceduralView : CATBaseUnknown { HRESULT InsertInProceduralView(const CATIMmiMechanicalFeature_var& = NULL_var, CATBoolean = TRUE, const CATIMmiMechanicalFeature_var& = NULL_var); }; typedef Var<CATIGSMUseProceduralView> CATIGSMUseProceduralView_var;
struct CATIPartRequest : CATBaseUnknown { HRESULT GetSurfBodies(const CATUnicodeString&, CATListValCATBaseUnknown_var&); }; typedef Var<CATIPartRequest> CATIPartRequest_var;
// ---- Piping [C] CATPipeTubeDesignUseItf
struct CATIPipPipingPortRef : CATBaseUnknown { HRESULT GetConstraintElements(CATMathPoint*&, CATMathVector*&, CATMathVector*&); };
struct CATIPipSupportReference;
struct CATIPipPipeInstance;
struct CATIPipSupportInstance : CATBaseUnknown { HRESULT GetPipeThroughSection(int, CATIPipPipeInstance*&); HRESULT GetReference(CATIPipSupportReference*&); };
struct CATIPipPipeInstance : CATBaseUnknown { HRESULT GetReference(CATBaseUnknown*&); HRESULT GetLogicalObject(CATBaseUnknown*&);
  HRESULT GetLinkedSupports(CATLISTP(CATIPipSupportInstance)&, CATListOfInt*, CATListOfInt*); };
struct CATIPipRigidPipeReference : CATBaseUnknown { HRESULT GetCoordinateofNode(CATLISTP(CATMathPoint)&, CATBaseUnknown*); };
struct CATIPipAttrAccess : CATBaseUnknown { HRESULT GetAttrValue(CATICkeParm*&, CATUnicodeString&); HRESULT ListAttributeNames(CATListValCATUnicodeString&); };
struct CATIPipSessionResourcesMgr : CATBaseUnknown { HRESULT GetSpecNames(CATListValCATUnicodeString&); };
struct CATPipSessionServicesProvider { static HRESULT GetSessionResourcesMgr(CATIPipSessionResourcesMgr*&); };
// ---- Structure SDD [C] CATStrUseItf
enum CATStrProfileCreationMode { catStrProfileUndefined, catStrProfilePtLength, catStrProfilePtLimit, catStrProfilePts };
struct CATIStrUseCategoryMngt : CATBaseUnknown { HRESULT SetCategory(const CATUnicodeString&, const CATBoolean = CATFalse); HRESULT SetAutomaticName(CATBoolean); HRESULT SetName(const CATUnicodeString&); }; typedef Var<CATIStrUseCategoryMngt> CATIStrUseCategoryMngt_var;
struct CATIStrUseMaterialMngt : CATBaseUnknown { HRESULT SetMaterial(const CATUnicodeString&); }; typedef Var<CATIStrUseMaterialMngt> CATIStrUseMaterialMngt_var;
struct CATIStrUseProfileType : CATBaseUnknown { HRESULT SetType(CATStrProfileCreationMode); }; typedef Var<CATIStrUseProfileType> CATIStrUseProfileType_var;
struct CATIStrUseSectionMngt : CATBaseUnknown { HRESULT SetSectionName(const CATUnicodeString&); HRESULT SetAnchorPoint(const CATUnicodeString&); HRESULT GetAngle(CATICkeParm_var&);
  HRESULT GetWebAnchorPointOffset(CATICkeParm_var&); HRESULT GetFlangeAnchorPointOffset(CATICkeParm_var&); }; typedef Var<CATIStrUseSectionMngt> CATIStrUseSectionMngt_var;
struct CATIStrUseProfilePtPt : CATBaseUnknown { HRESULT SetStartPoint(CATIMmiMechanicalFeature_var&); HRESULT SetEndPoint(CATIMmiMechanicalFeature_var&);
  HRESULT SetStartPoint(CATIMmiMechanicalFeature_var&, CATIPLMNavOccurrence_var&, CATIPLMNavOccurrence_var&);
  HRESULT SetEndPoint(CATIMmiMechanicalFeature_var&, CATIPLMNavOccurrence_var&, CATIPLMNavOccurrence_var&); }; typedef Var<CATIStrUseProfilePtPt> CATIStrUseProfilePtPt_var;
struct CATISddUseMember : CATBaseUnknown {}; typedef Var<CATISddUseMember> CATISddUseMember_var;
struct CATISddUseProductMember : CATIPLMNavOccurrence { HRESULT GetMember(CATISddUseMember_var&); }; typedef Var<CATISddUseProductMember> CATISddUseProductMember_var;
struct CATISddUseProductFactory : CATBaseUnknown { HRESULT CreateProductMember(CATISddUseProductMember_var&); }; typedef Var<CATISddUseProductFactory> CATISddUseProductFactory_var;
struct CAASddNavigationServices { static HRESULT FindProductFromTitle(const CATIPLMNavOccurrence_var&, const CATUnicodeString&, CATIPLMNavOccurrence_var&);
  static HRESULT GetMechanicalPartFromProduct(const CATIPLMNavOccurrence_var&, CATIMmiMechanicalFeature_var&); };
struct CAASddModelServices { static HRESULT UpdateAll(const CATIPLMNavOccurrence_var&); };
// ---- PLM update [C] CATPLMUpdateUseItf
struct CATIPLMUpdateActor : CATBaseUnknown {
  enum CATPLMUpdateStatus { Status_UndefinedStatus, Status_UpToDate, Status_OutOfDate, Status_UpToDateWithWarnings, Status_OutOfDateWithWarnings, Status_Error, Status_DynamicError };
  enum ActorVisibility { NeverVisible, VisibleInList, AlwaysVisible }; };
struct CATPLMUpdateActorADP : CATIPLMUpdateActor { CATPLMUpdateActorADP(); virtual ~CATPLMUpdateActorADP();
  virtual HRESULT GetInDependencies(CATListValCATBaseUnknown_var&, CATListOfInt&); virtual HRESULT GetUnitStatus(CATPLMUpdateStatus&);
  virtual HRESULT UnitPLMUpdate(CATUnicodeString&); virtual HRESULT GetPLMComponentsPotentiallyModifiedByUpdate(CATListValCATBaseUnknown_var&);
  virtual HRESULT GetVisibility(ActorVisibility&); virtual HRESULT IsActive(int&); };
struct CATIPLMUpdateEngine : CATBaseUnknown { enum CATPLMUpdateStatus { Status_UndefinedStatus, Status_UpToDate, Status_OutOfDate, Status_UpToDateWithWarnings, Status_OutOfDateDateWithWarnings, Status_Error };
  HRESULT Init(CATBaseUnknown*); HRESULT GetGlobalPLMStatus(CATPLMUpdateStatus&); HRESULT GlobalPLMUpdate(); };
struct CATPLMUpdateFactory { static HRESULT InstantiateUpdateEngine(CATIPLMUpdateEngine*&); };
// ---- IIDs
#define DECL_IID(x) extern const IID IID_##x;
DECL_IID(CATIMovable) DECL_IID(CATIPLMNavEntity) DECL_IID(CATIPLMNavOccurrence) DECL_IID(CATIPipAttrAccess) DECL_IID(CATIPipPipeInstance) DECL_IID(CATIPipRigidPipeReference)
DECL_IID(CATIAlias) DECL_IID(CATIPipSupportInstance)
// ---- command / dialog engine [C] method names; ctors [D]
struct CATNotification {}; typedef void* CATCommandClientData; enum CATStatusChangeRC { CATStatusChangeRCCompleted, CATStatusChangeRCAborted };
enum { CATCommandMsgRequestExclusiveMode, CATCommandMsgRequestSharedMode };
struct CATDialog;
struct CATCommand : CATBaseUnknown { CATCommand(CATCommand* = 0, const char* = 0) {} virtual ~CATCommand() {} void RequestStatusChange(int); void RequestDelayedDestruction();
  typedef void (CATCommand::*CATCommandMethod)(CATCommand*, CATNotification*, CATCommandClientData);
  void AddAnalyseNotificationCB(CATCommand*, CATNotification*, CATCommandMethod, CATCommandClientData);
  virtual CATStatusChangeRC Activate(CATCommand*, CATNotification*); virtual CATStatusChangeRC Cancel(CATCommand*, CATNotification*); };
typedef CATCommand::CATCommandMethod CATCommandMethod;
struct CATDialogState { void AddDialogAgent(CATBaseUnknown*); };
struct CATStateCondition;
struct CATDiaAction;
struct CATDialogTransition {};
struct CATStateCommand : CATCommand { CATStateCommand(const CATString&, int = 0, int = 0); virtual void BuildGraph(); CATDialogState* GetInitialState(const CATString&);
  CATDialogState* AddDialogState(const CATString&); CATDialogState* GetCancelState();
  CATDialogTransition* AddTransition(CATDialogState*, CATDialogState*, CATStateCondition*, CATDiaAction*);
  CATStateCondition* IsOutputSetCondition(CATCommand*); CATStateCondition* Condition(CATBoolean (CATStateCommand::*)(void*), void* = 0);
  CATDiaAction* Action(CATBoolean (CATStateCommand::*)(void*), CATBoolean (CATStateCommand::*)(void*) = 0, CATBoolean (CATStateCommand::*)(void*) = 0, void* = 0);
  CATFrmEditor* GetEditor(); };
typedef CATBoolean (CATStateCommand::*ActionMethod)(void*);
typedef CATBoolean (CATStateCommand::*ConditionMethod)(void*);
enum { CATDlgEngWithPrevaluation = 1, CATDlgEngMultiAcquisition = 2, CATDlgEngWithCSO = 4, CATDlgEngOneShot = 8, CATDlgEngRepeat = 16 };
struct CATDialogAgent : CATCommand { CATDialogAgent(const CATString&); void InitializeAcquisition(); void SetBehavior(long); };
struct CATPathElementAgent : CATDialogAgent { CATPathElementAgent(const CATString&, int = 0, int = 0); void AddElementType(const IID&); CATPathElement* GetValue();
  void SetValue(CATPathElement*); CATCSO* GetListOfValues(); };
// ---- Dialog widgets (methods [C], ctors / styles [D])
enum { CATDlgWndModal = 1, CATDlgShow = 1, CATDlgHide = 0, CATDlgNfyInformation = 1, CATDlgNfyWarning = 2, CATDlgNfyYesNo = 4 };
const CATDlgStyle CATDlgWndBtnOKApplyClose = 1, CATDlgWndBtnOKCancel = 2, CATDlgGridLayout = 4, CATDlgCmbDropDown = 8, CATDlgLstMultisel = 16, CATDlgCmbEntry = 32, CATDlgWndNoButton = 64;
const CATULong CATDlgCheck = 1, CATDlgUncheck = 0, CATDlgEnable = 1, CATDlgDisable = 0, CATDlgDataAdd = 0, CATDlgDataModify = 1;
const unsigned int CATGRID_4SIDES = 15;
struct CATDialog : CATCommand { void SetGridConstraints(short, short, short, short, unsigned int); void SetTitle(CATUnicodeString&); void SetTitle(const CATUnicodeString&);
  void SetVisibility(CATULong); void SetSensitivity(CATULong); void RequestDelayedDestruction(); };
struct CATDlgWindow : CATDialog { CATNotification* GetWindCloseNotification(); };
struct CATDlgDialog : CATDlgWindow { CATDlgDialog(CATDialog*, const CATString&, CATDlgStyle = 0);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaAPPLYNotification(); CATNotification* GetDiaCLOSENotification(); CATNotification* GetDiaCANCELNotification(); };
struct CATDlgTabContainer : CATDialog { CATDlgTabContainer(CATDialog*, const CATString&, CATDlgStyle = 0); CATNotification* GetTabSelectNotification(); };
struct CATDlgTabPage : CATDialog { CATDlgTabPage(CATDlgTabContainer*, const CATString&, CATDlgStyle = 0); };
struct CATDlgFrame : CATDialog { CATDlgFrame(CATDialog*, const CATString&, CATDlgStyle = 0); };
struct CATDlgLabel : CATDialog { CATDlgLabel(CATDialog*, const CATString&, CATDlgStyle = 0); };
struct CATDlgPushButton : CATDialog { CATDlgPushButton(CATDialog*, const CATString&, CATDlgStyle = 0); CATNotification* GetPushBActivateNotification(); };
struct CATDlgCheckButton : CATDialog { CATDlgCheckButton(CATDialog*, const CATString&, CATDlgStyle = 0); CATULong GetState(); void SetState(CATULong, int = 1); CATNotification* GetChkBModifyNotification(); };
struct CATDlgEditor : CATDialog { CATDlgEditor(CATDialog*, const CATString&, CATDlgStyle = 0); CATUnicodeString GetText(); void SetText(CATUnicodeString&, int = 1);
  void SetVisibleTextWidth(int); double GetValue(); void SetValue(double, int = 1); CATNotification* GetEditModifyNotification(); };
struct CATDlgCombo : CATDialog { CATDlgCombo(CATDialog*, const CATString&, CATDlgStyle = 0); void SetLine(CATUnicodeString&, int, CATULong); int GetSelect();
  void SetSelect(int, int); void GetLine(CATUnicodeString&, int); void ClearLine(); int GetLineCount(); CATNotification* GetComboSelectNotification(); };
struct CATDlgSelectorList : CATDialog { CATDlgSelectorList(CATDialog*, const CATString&, CATDlgStyle = 0); void SetLine(CATUnicodeString&, int, CATULong); int GetSelectCount();
  int GetSelect(int*, int); void SetSelect(int*, int, int); void GetLine(CATUnicodeString&, int); void ClearLine(); int GetLineCount();
  void SetVisibleTextHeight(int); void SetVisibleTextWidth(int); CATNotification* GetListSelectNotification(); };
struct CATDlgMultiList : CATDialog { CATDlgMultiList(CATDialog*, const CATString&, CATDlgStyle = 0); void SetColumnTitles(int, CATUnicodeString*);
  void SetColumnItem(int, CATUnicodeString&, int, CATULong); void GetColumnItem(int, CATUnicodeString&, int); void SetColumnEditable(int, int);
  int GetSelectCount(); int GetSelect(int*, int); void SetSelect(int*, int, int); void ClearLine(); int GetLineCount(); void SetVisibleLineCount(int);
  CATNotification* GetListSelectNotification(); CATNotification* GetListCellModifyNotification(); };
struct CATApplicationFrame { static CATApplicationFrame* GetFrame(); CATDlgWindow* GetMainWindow(); };
struct CATDlgFile : CATDialog { CATDlgFile(CATDialog*, const char*, int); void SetFilterStrings(CATUnicodeString*, CATUnicodeString*, int); void SetTitle(const char*);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaCANCELNotification(); void GetSelection(CATUnicodeString&); };
struct CATDlgNotify : CATDialog { CATDlgNotify(CATDialog*, const char*, int); int DisplayBlocked(const CATUnicodeString&, const CATUnicodeString&); };
#define CATDeclareClass static int _dummyClass
#define CATCreateClass(c) int c::_dummyClass = 0
#define CATImplementClass(c, a, b, d) int c::_dummyClass = 0
#define HWO_SUPP 0
#define DataExtension 0
#define Implementation 0
#define CATNull 0
// ---- additions for OUT-224 / OUT-225 [C] KnowledgeInterfaces CATIVisitor, CATIParmPublisher::VisitChildren, CATMecModUseItf CATIMmiUseBodyContent
struct CATIVisitor : CATBaseUnknown { HRESULT Visit(CATBaseUnknown*); int SpecialDataNeeded(); };
DECL_IID(CATIVisitor)
struct CATIParmPublisherV : CATIParmPublisher {};
struct CATIMmiUseBodyContent : CATBaseUnknown { HRESULT GetMechanicalFeatures(CATListValCATBaseUnknown_var&); }; typedef Var<CATIMmiUseBodyContent> CATIMmiUseBodyContent_var;
#define TIE_CATIVisitor(c)
#define TIE_CATIAfrGeneralWksAddin(c)
