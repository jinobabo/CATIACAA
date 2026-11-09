// =====================================================================
// HWOPidCmd.h  (HWO Pipe Installation Drawing v01)
// ---------------------------------------------------------------------
// "Pipe install drawing"  : rule (.hidr) → drawing in the editor → seed view links → extract piping → plan → create views,
//                           labels, symbols, dimensions, ruler on the active sheet
// "Install drawing preview": same extraction + plan, NO drawing change → .hmod (model dump), plan CSV, SVG per view, report
//                           in HWO_PID_WORKDIR (default %TEMP%). The .hmod can be re-run offline with hwo_pid_check.
// Environment: HWO_PID_WORKDIR, HWO_PID_ANGLE_DEG (1 = annotation angle in degrees [E])
// =====================================================================
#ifndef HWOPidCmd_H
#define HWOPidCmd_H
#include "CATCommand.h"
#include <string>
class CATDlgFile;

class HWOPidCmd : public CATCommand
{
  CATDeclareClass;
public:
  HWOPidCmd();
  virtual ~HWOPidCmd();
  virtual CATStatusChangeRC Activate(CATCommand *iFromClient, CATNotification *iEvtDat);
  virtual CATStatusChangeRC Cancel(CATCommand *iFromClient, CATNotification *iEvtDat);
  static std::string Run(const std::string &iRulePath, bool iWrite);
  static void ShowText(const std::string &iTitle, const std::string &iText);
protected:
  explicit HWOPidCmd(bool iWrite);
  bool _write;
private:
  void OnFileOK(CATCommand *, CATNotification *, CATCommandClientData);
  void OnFileCancel(CATCommand *, CATNotification *, CATCommandClientData);
  CATDlgFile *_pFileDlg;
};

class HWOPidPreviewCmd : public HWOPidCmd
{
  CATDeclareClass;
public:
  HWOPidPreviewCmd();
  virtual ~HWOPidPreviewCmd();
};
#endif
