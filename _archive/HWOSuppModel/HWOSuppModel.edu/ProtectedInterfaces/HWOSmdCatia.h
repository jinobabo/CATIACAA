// =====================================================================
// HWOSmdCatia.h  (OUT-224 v01) — CAA layer of the support modeling, also used by OUT-225 (HWOSuppUtil)
// ---------------------------------------------------------------------
// CATIA objects of one support "<name>" (SDD assembly = UI-active root, same pattern as HWOStairGen v02 SDD):
//   <SDD root>
//     <name>_SPAN, <name>_LEG1.., <name>_BRACE1, <name>_HEAD      SDD Member Products (Pt-Pt, section from the rule)
//     HWO_SUPP_Ref   (3D shape product, %HWO_SUPP_REF_PRODUCT%)
//       3D Part
//         HWO_SUPP_<name>          Geometrical Set
//           <name>_<member>_A / _B  points from 3 Length parameters  ← Follow() only re-valuates these parameters
//         parameter <name>_Data     String = HWOSMD::ToText(support) (request, relate records, production info)
// Ancillaries v01: recorded in <name>_Data (+ NC CSV / report); placing ancillary catalogue parts is v02 [E]
//   (PSM-ANCIL catalogue instantiation API to be selected with the catalogue team — see README §6).
// Follow triggers:
//   (1) "Support Follow" command: every support of the root whose related run changed → Follow + Apply
//   (2) OUT-225 Update Relate (batch / one by one)
//   (3) PLM update actor HWOSmdUpdateActor (CATPLMUpdateActorADP): bound to the SUPP type when HWO's SUPP PLM type exists [E]
// Tags in the .cpp: [C] refman signature / use case · [D] derived from the docs · [E] verify in RADE / CATIA · [A] assumption
// =====================================================================
#ifndef HWOSmdCatia_H
#define HWOSmdCatia_H
#include "CATBaseUnknown.h"
#include "CATIPLMNavOccurrence.h"
#include "CATIMmiMechanicalFeature.h"
#include "CATUnicodeString.h"
#include "HWOSmdModel.h"
#include <string>
#include <vector>

struct HWOSmdLog {
  std::string text; int errors = 0, warnings = 0;
  void Info(const std::string &s) { text += s + "\n"; }
  void Warn(const std::string &s) { text += "WARN  " + s + "\n"; ++warnings; }
  void Err(const std::string &s) { text += "ERROR " + s + "\n"; ++errors; }
};

struct HWOSmdContext {
  CATIPLMNavOccurrence_var spRoot;          // SDD assembly occurrence (UI-active root)
  CATIPLMNavOccurrence_var spRefOcc;        // HWO_SUPP_Ref product occurrence (points + data)
  CATIMmiMechanicalFeature_var spRefPart;   // its 3D part
  HWOSRL::RuleBook book;                    // OUT-223 rule book
  HWOSMD::Settings settings;                // Personal Setting
  std::string bookPath, settingPath;
};

class HWOSmdCatia
{
public:
  // root, reference part, rule book (%HWO_SUPP_RULE%) and Personal Setting (%HWO_SUPP_SETTING%)
  static HRESULT Init(HWOSmdContext &ctx, HWOSmdLog &log);
  // every pipe (CATIPipPipeInstance) and cable tray under the root, absolute coordinates
  static HRESULT ReadRuns(HWOSmdContext &ctx, std::vector<HWOSMD::Run> &oRuns, HWOSmdLog &log);
  // run ids (PLM_ExternalID) of the pipes / trays in the current selection (CSO), in pick order
  static void SelectedRunIds(std::vector<std::string> &oIds, std::vector<HWOSMD::V3> &oNear);
  // supports stored in the reference part (one String parameter <name>_Data each)
  static HRESULT LoadSupports(HWOSmdContext &ctx, std::vector<HWOSMD::Support> &oSups, HWOSmdLog &log);
  // support names in the current selection (member product or reference set picked)
  static void SelectedSupportNames(std::vector<std::string> &oNames);
  // create or update the CATIA objects of a support (members + points + data); same member list → parameters only
  static HRESULT Apply(HWOSmdContext &ctx, const HWOSMD::Support &iSup, HWOSmdLog &log);
  // delete members, set and data of a support (OUT-225 Support Delete)
  static HRESULT Remove(HWOSmdContext &ctx, const std::string &iName, HWOSmdLog &log);
  // SDD update of the root (CAASddModelServices::UpdateAll sample service, as HWOStairGen v02)
  static HRESULT UpdateAll(HWOSmdContext &ctx);
  // follow every support whose runs changed (used by the Support Follow command, OUT-225 Update Relate, the update actor)
  static int FollowAll(HWOSmdContext &ctx, const std::vector<std::string> &iOnly, HWOSmdLog &log);
  static std::string WorkDir();
  static void ShowText(const std::string &iTitle, const std::string &iText);
};
#endif
