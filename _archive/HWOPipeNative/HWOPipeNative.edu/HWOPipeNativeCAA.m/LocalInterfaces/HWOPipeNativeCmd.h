// =====================================================================
// HWOPipeNativeCmd.h  (HWO Piping Native v01)
// ---------------------------------------------------------------------
// "AVEVA REV/DATAL → native piping": file dialog (*.hnb Build script from the HTML converter)
//   → HWOPipeNativePlan (read + consistency check) → HWOPipeNativeBuilder under the UI-active product.
// "Build script check": same file, read + check only (no CATIA object).
// Environment: HWO_PN_PART_TYPE (Knowledge type of part references, default VPMReference),
//              HWO_PN_MAX_LINES (build only the first n lines, default all), HWO_PN_WORKDIR (report folder, default %TEMP%).
// =====================================================================
#ifndef HWOPipeNativeCmd_H
#define HWOPipeNativeCmd_H
#include "CATCommand.h"
#include <string>
class CATDlgFile;

class HWOPipeNativeCmd : public CATCommand
{
  CATDeclareClass;
public:
  HWOPipeNativeCmd();
  virtual ~HWOPipeNativeCmd();
  virtual CATStatusChangeRC Activate(CATCommand *iFromClient, CATNotification *iEvtDat);
  virtual CATStatusChangeRC Cancel(CATCommand *iFromClient, CATNotification *iEvtDat);
  static std::string RunFile(const std::string &iPath, bool iBuild);
  static void ShowText(const std::string &iTitle, const std::string &iText);
protected:
  explicit HWOPipeNativeCmd(bool iBuild);
  bool _build;
private:
  void OnFileOK(CATCommand *, CATNotification *, CATCommandClientData);
  void OnFileCancel(CATCommand *, CATNotification *, CATCommandClientData);
  CATDlgFile *_pFileDlg;
};

class HWOPipeNativeCheckCmd : public HWOPipeNativeCmd
{
  CATDeclareClass;
public:
  HWOPipeNativeCheckCmd();
  virtual ~HWOPipeNativeCheckCmd();
};
#endif
