// =====================================================================
// HWOPidCatia.h  (HWO Pipe Installation Drawing v01) — CAA layer
// ---------------------------------------------------------------------
// HWOPidExtractor : drawing in the editor → seed generative view (links + root occurrence) → piping items (Model)
//                   + SRS reference planes (Grid)
// HWOPidWriter    : Plan → generative views (front view + clipping box), texts with frame / leader, 2D marks,
//                   distance dimensions, position ruler
// Tags in the .cpp: [C] R2026x refman signature / use case · [D] derived from the docs · [E] to confirm in RADE / CATIA · [G] no public API
// =====================================================================
#ifndef HWOPidCatia_H
#define HWOPidCatia_H
#include "CATBaseUnknown.h"      // HRESULT
#include "HWOPidModel.h"
#include <string>

class CATIDftDrawing;
class CATIDftSheet;
class CATIDftView;
class CATIUnknownList;
class CATIPLMNavOccurrence;

struct HWOPidLog {
  std::string text; int errors = 0, warnings = 0;
  void Info(const std::string &s) { text += s + "\n"; }
  void Warn(const std::string &s) { text += "WARN  " + s + "\n"; ++warnings; }
  void Err(const std::string &s) { text += "ERROR " + s + "\n"; ++errors; }
};

class HWOPidExtractor
{
public:
  // Drawing representation edited in the current editor  [D] GetEditedRootPLMComponents → CATIPsiRepresentationReference → GetDrawingRoot
  static HRESULT CurrentDrawing(CATIDftDrawing *&oDrawing, HWOPidLog &log);
  // First generative view of the active sheet = "seed": gives the 3D links and the root occurrence  [C] CATIDftGenerSpec
  static HRESULT SeedView(CATIDftSheet *iSheet, CATIDftView *&oSeed, CATIUnknownList *&oLinks, CATIPLMNavOccurrence *&oRoot, HWOPidLog &log);
  // Piping items under the root occurrence (pipes, parts, supports, equipment) in absolute coordinates
  static HRESULT Extract(CATIPLMNavOccurrence *iRoot, const HWOPID::Rule &iRule, HWOPID::Model &oModel, HWOPidLog &log);
  // FR / LONG / DECK planes from the Space Reference System  [C] CATISrsUseCoordinateConverter
  static HRESULT ReadSrsGrid(const HWOPID::Rule &iRule, HWOPID::Grid &oGrid, HWOPidLog &log);
};

class HWOPidWriter
{
public:
  static HRESULT Write(const HWOPID::Plan &iPlan, const HWOPID::Rule &iRule, CATIDftSheet *iSheet, CATIUnknownList *iLinks, HWOPidLog &log);
};
#endif
