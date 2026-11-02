// =====================================================================
// HWOCataImportCmd.h  (v03) — "AVEVA catalogue -> CATIA native part"
// ---------------------------------------------------------------------
// File dialog (*.txt Paragon DATAL) -> HWOCataCore (reader, evaluator, BuildScript compiler)
// -> HWOCataBuilderCAA in the UI-active (empty) 3D Part:
//    parameters + formulas + design table of the category + Pad/Shaft/Loft/Close + axis systems/connectors.
// Category / size: environment HWO_CATA_CATEGORY / HWO_CATA_ROW, else the first category of the file and
// its first row without DATAL error. The size is then changed with the native Design Table (one part = family).
// HWOCataCheckCmd: same, but only compiles and reports (no geometry) — family structure, formulas, errors.
// =====================================================================
#ifndef HWOCataImportCmd_H
#define HWOCataImportCmd_H
#include "CATCommand.h"
#include <string>
class CATDlgFile;

class HWOCataImportCmd : public CATCommand
{
  CATDeclareClass;
public:
  HWOCataImportCmd();
  virtual ~HWOCataImportCmd();
  virtual CATStatusChangeRC Activate(CATCommand *iFromClient, CATNotification *iEvtDat);
  virtual CATStatusChangeRC Cancel(CATCommand *iFromClient, CATNotification *iEvtDat);
  // the whole run for one DATAL file (also used by the check command and the batch)
  static std::string RunFile(const std::string &iDatal, bool iBuild, const std::string &iCategory, const std::string &iRow);
  static void ShowText(const std::string &iTitle, const std::string &iText);
protected:
  explicit HWOCataImportCmd(bool iBuild);
  bool _build;
private:
  void OnFileOK(CATCommand *, CATNotification *, CATCommandClientData);
  void OnFileCancel(CATCommand *, CATNotification *, CATCommandClientData);
  CATDlgFile *_pFileDlg;
};

class HWOCataCheckCmd : public HWOCataImportCmd
{
  CATDeclareClass;
public:
  HWOCataCheckCmd();
  virtual ~HWOCataCheckCmd();
};
#endif
