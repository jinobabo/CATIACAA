// ======================================================================
// Stub CAA headers for HWOOcxImport v01 - signatures transcribed from the R2026x refman (Source/win_b64.doc/generated/refman:
// L1Class.txt + Dialog class pages, read 2026-12-08). Strict on purpose: only the documented overloads exist, so a wrong
// argument type (e.g. CATUnicodeString* instead of CATString* in SetFilterStrings) fails to compile. NOT the real headers.
// ======================================================================
#pragma once
#include <cstddef>
typedef long HRESULT; typedef int CATBoolean; typedef unsigned long CATULong; typedef long CATDlgStyle; typedef void* CATCommandClientData;
struct CATBaseUnknown { virtual ~CATBaseUnknown() {} };
class CATString { public: CATString(); CATString(const char*); };
class CATUnicodeString {                                   // [C] System: BuildFromUTF8(char*,size_t), ConvertToWChar(wchar_t*), ConvertToChar(), GetLengthInChar()
public:
  CATUnicodeString(); CATUnicodeString(const char*);
  void BuildFromUTF8(const char*, size_t);
  void ConvertToWChar(wchar_t*) const;
  const char* ConvertToChar() const;
  int GetLengthInChar() const;
};
struct CATNotification {};
struct CATCommand;
typedef void (CATCommand::*CATCommandMethod)(CATCommand*, CATNotification*, CATCommandClientData);
enum CATStatusChangeRC { CATStatusChangeRCCompleted };
enum { CATCommandMsgRequestExclusiveMode = 1 };
struct CATCommand : CATBaseUnknown {
  CATCommand(CATCommand*, const char*);
  virtual CATStatusChangeRC Activate(CATCommand*, CATNotification*);
  virtual CATStatusChangeRC Cancel(CATCommand*, CATNotification*);
  void RequestStatusChange(int); void RequestDelayedDestruction();
  void AddAnalyseNotificationCB(CATCommand*, CATNotification*, CATCommandMethod, CATCommandClientData);
};
#define CATDeclareClass static int __dummyDeclare
#define CATCreateClass(C) static int __dummy_##C = 0
#define CATImplementClass(C, T, B, L) static int __dummyImpl_##C = 0
// ---- Dialog [C] class pages
const CATDlgStyle CATDlgWndModal = 0x1, CATDlgWndBtnClose = 0x2, CATDlgGridLayout = 0x4, CATDlgEdtMultiline = 0x8, CATDlgEdtReadOnly = 0x10, CATDlgLabLeft = 0x20;
const CATULong CATDlgDataAdd = 0;
enum { CATDlgShow = 1, CATDlgHide = 0, CATDlgNfyInformation = 2 };
const unsigned int CATGRID_4SIDES = 0xF, CATGRID_LEFT = 0x1;
struct CATDialog : CATCommand {
  CATDialog(); void SetGridConstraints(int, int, int, int, unsigned int); void SetTitle(const CATUnicodeString&);
  void SetVisibility(CATULong); void RequestDelayedDestruction();
};
struct CATDlgWindow : CATDialog { CATNotification* GetWindCloseNotification(); };
struct CATDlgDialog : CATDlgWindow {
  CATDlgDialog(CATDlgWindow*, const CATString&, CATDlgStyle = 0);
  CATNotification* GetDiaCLOSENotification(); CATNotification* GetDiaOKNotification(); CATNotification* GetDiaAPPLYNotification();
};
struct CATDlgFile : CATDlgWindow {
  CATDlgFile(CATDlgWindow*, const CATString&, CATDlgStyle = 0);
  void SetFilterStrings(const CATUnicodeString*, const CATString*, int);       // L1Class: SetFilterStrings(CATUnicodeString*,CATString*,int)
  void GetSelection(CATUnicodeString&);
  CATNotification* GetDiaOKNotification(); CATNotification* GetDiaCANCELNotification();   // [D] (also used by HWOSchemeImport v01)
};
struct CATDlgNotify : CATDlgWindow { CATDlgNotify(CATDlgWindow*, const CATString&, CATDlgStyle = 0); int DisplayBlocked(const CATUnicodeString&, const CATUnicodeString&); };
struct CATDlgLabel : CATDialog { CATDlgLabel(CATDialog*, const CATString&, CATDlgStyle = 0); };
struct CATDlgTabContainer : CATDialog { CATDlgTabContainer(CATDialog*, const CATString&, CATDlgStyle = 0); void SetSelectedPage(int, int = 0); };
struct CATDlgTabPage : CATDialog { CATDlgTabPage(CATDlgTabContainer*, const CATString&, CATDlgStyle = 0); };
struct CATDlgEditor : CATDialog {
  CATDlgEditor(CATDialog*, const CATString&, CATDlgStyle = 0);
  int SetLine(const CATUnicodeString&, int = -1); void SetVisibleTextHeight(int); void SetVisibleTextWidth(int);
};
struct CATDlgMultiList : CATDialog {
  CATDlgMultiList(CATDialog*, const CATString&, CATDlgStyle = 0);
  void SetColumnTitles(int, const CATUnicodeString*);
  void SetColumnItem(int, const CATUnicodeString&, int = -1, CATULong = CATDlgDataAdd);
  void SetColumnTextWidth(int, int); void SetVisibleLineCount(int);
};
struct CATApplicationFrame { static CATApplicationFrame* GetFrame(); CATDlgWindow* GetMainWindow(); };
// ---- Afr add-in (not compiled by check.sh: workshop macros, same as previous packages)
