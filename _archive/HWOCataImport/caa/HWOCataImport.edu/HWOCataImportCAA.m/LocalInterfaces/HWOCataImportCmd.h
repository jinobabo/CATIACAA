// =====================================================================
// HWOCataImportCmd.h  (v04) — "AVEVA catalogue -> CATIA native part"
// ---------------------------------------------------------------------
// v04: "DATAL 열기" selects a DIRECTORY (CATDlgFile, style CATDlgFolderChooser [C]) instead of one file.
//   directory (+ sub-folders, *.txt *.datal *.dat *.mac) -> HWOCataFolder (classify, load every Paragon
//   catalogue / referenced-set file into one Catalogue, cross-file PTRE/GMRE/DTRE resolved)
//   -> HWOCataSelectDlg (catalogue family + component combos, folder summary)
//   -> HWOCataCore BuildScript -> HWOCataBuilderCAA in the UI-active (empty) 3D Part (unchanged from v03).
// HWOCataCheckCmd: same directory, no geometry: folder report + per-category rows / DATAL errors / structures.
// Environment (optional): HWO_CATA_DATALDIR start directory, HWO_CATA_SUBDIRS=0 no sub-folders,
//   HWO_CATA_CATEGORY / HWO_CATA_ROW pre-selection, HWO_CATA_WORKDIR output folder (design table, reports).
// =====================================================================
#ifndef HWOCataImportCmd_H
#define HWOCataImportCmd_H
#include "CATCommand.h"
#include "HWOCataFolder.h"
#include <string>
class CATDlgFile;
class HWOCataSelectDlg;

class HWOCataImportCmd : public CATCommand
{
  CATDeclareClass;
public:
  HWOCataImportCmd();
  virtual ~HWOCataImportCmd();
  virtual CATStatusChangeRC Activate(CATCommand *iFromClient, CATNotification *iEvtDat);
  virtual CATStatusChangeRC Cancel(CATCommand *iFromClient, CATNotification *iEvtDat);

  // directory -> loaded catalogue (CATLib listing). Also used by batch callers.
  static bool LoadDirectory(const std::string &iDir, HWOCata::FolderLoad &oLoad);
  // one category of a loaded catalogue: compile all rows, pick the row, (build) — the v03 run, now per category
  static std::string RunCategory(const HWOCata::Catalogue &iCat, const HWOCata::CategoryInfo &iCi, bool iBuild, const std::string &iRow);
  // whole directory without geometry (check command)
  static std::string CheckFolder(const HWOCata::FolderLoad &iLoad);
  // v03 entry kept: one DATAL file
  static std::string RunFile(const std::string &iDatal, bool iBuild, const std::string &iCategory, const std::string &iRow);
  static void ShowText(const std::string &iTitle, const std::string &iText);
protected:
  explicit HWOCataImportCmd(bool iBuild);
  bool _build;
private:
  void OnDirOK(CATCommand *, CATNotification *, CATCommandClientData);
  void OnDirCancel(CATCommand *, CATNotification *, CATCommandClientData);
  void OnSelOK(CATCommand *, CATNotification *, CATCommandClientData);
  void OnSelCancel(CATCommand *, CATNotification *, CATCommandClientData);
  const char *Title() const;
  CATDlgFile *_pDirDlg;
  HWOCataSelectDlg *_pSelDlg;
  HWOCata::FolderLoad _load;
};

class HWOCataCheckCmd : public HWOCataImportCmd
{
  CATDeclareClass;
public:
  HWOCataCheckCmd();
  virtual ~HWOCataCheckCmd();
};
#endif
