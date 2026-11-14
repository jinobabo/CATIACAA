// =====================================================================
// HWOSrlCmd.h  (OUT-223 v01) — command "Support Design Rules"
//   1. rule book path = %HWO_SUPP_RULE% (project standard location) else file dialog (*.hsr)
//   2. pipe specs of the session: CATPipSessionServicesProvider::GetSessionResourcesMgr → GetSpecNames   [C]
//   3. opens HWOSrlDlg (non-modal). The same .hsr is read by OUT-224 (HWOSuppModel) and OUT-225 (HWOSuppUtil).
// =====================================================================
#ifndef HWOSrlCmd_H
#define HWOSrlCmd_H
#include "CATCommand.h"
#include <string>
#include <vector>
class CATDlgFile;

class HWOSrlCmd : public CATCommand
{
  CATDeclareClass;
public:
  HWOSrlCmd();
  virtual ~HWOSrlCmd();
  virtual CATStatusChangeRC Activate(CATCommand *iFromClient, CATNotification *iEvtDat);
  virtual CATStatusChangeRC Cancel(CATCommand *iFromClient, CATNotification *iEvtDat);
  static std::vector<std::string> SessionPipeSpecs();
  static std::string DefaultBookPath();
private:
  void Open(const std::string &iPath);
  void OnFileOK(CATCommand *, CATNotification *, CATCommandClientData);
  void OnFileCancel(CATCommand *, CATNotification *, CATCommandClientData);
  CATDlgFile *_pFileDlg;
};
#endif
