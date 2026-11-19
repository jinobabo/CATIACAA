// HWOSchBuilderCAA.h - v01 : hwosch::ISchBuilder implementations
//   HWOSchSfdBuilderCAA : SFD features in the UI-active SFD 3D Part (HWOSfdApiBridge + HWOSchApiBridge)
//   HWOSchSddBuilderCAA : SDD products under the root of the current editor (HWOSddApiBridge + HWOSchApiBridge)
#ifndef HWOSchBuilderCAA_H
#define HWOSchBuilderCAA_H

#include "HWOSchPlanner.h"
#include "HWOSchApiBridge.h"
#include <map>
#include <string>

class HWOSchSfdBuilderCAA : public hwosch::ISchBuilder
{
public:
  bool Begin(const hwosch::BuildOptions& opt, std::string& msg) override;
  bool Plane(const hwosch::PlaneReq& p, std::string& id, std::string& msg) override;
  bool Panel(const hwosch::PanelReq& p, std::string& id, std::string& msg) override;
  bool Plates(const std::string& panelId, const std::vector<std::string>& cutIds, const std::vector<hwosch::PlateReq>& plates, std::string& msg) override;
  bool Stiffener(const std::string& panelId, const hwosch::StiffReq& s, std::string& id, std::string& msg) override;
  bool Opening(const std::string& panelId, const hwosch::OpeningReq& o, std::string& msg) override;
  bool Slot(const std::string& panelId, const std::string& penetratingId, const hwosch::SlotReq& s, std::string& msg) override;
  bool Endcut(const std::string& stiffId, const hwosch::EndcutReq& e, std::string& msg) override;
  bool End(bool commit, std::string& msg) override;
private:
  hwosch::BuildOptions opt_;
  HWOSfdBridgeContext ctx_;
  std::map<std::string, CATIMmiMechanicalFeature_var> planes_, panels_;
  std::map<std::string, CATBaseUnknown_var> stiffs_;
  int n_ = 0, srsHits_ = 0, refPlanes_ = 0;
};

class HWOSchSddBuilderCAA : public hwosch::ISchBuilder
{
public:
  bool Begin(const hwosch::BuildOptions& opt, std::string& msg) override;
  bool Plane(const hwosch::PlaneReq& p, std::string& id, std::string& msg) override;
  bool Panel(const hwosch::PanelReq& p, std::string& id, std::string& msg) override;
  bool Plates(const std::string& panelId, const std::vector<std::string>& cutIds, const std::vector<hwosch::PlateReq>& plates, std::string& msg) override;
  bool Stiffener(const std::string& panelId, const hwosch::StiffReq& s, std::string& id, std::string& msg) override;
  bool Opening(const std::string& panelId, const hwosch::OpeningReq& o, std::string& msg) override;
  bool Slot(const std::string& panelId, const std::string& penetratingId, const hwosch::SlotReq& s, std::string& msg) override;
  bool Endcut(const std::string& stiffId, const hwosch::EndcutReq& e, std::string& msg) override;
  bool End(bool commit, std::string& msg) override;
private:
  hwosch::BuildOptions opt_;
  HWOSddBridgeContext ctx_;
  std::map<std::string, HWOSddGeomRef> planes_;
  std::map<std::string, HWOSddObject> panels_, stiffs_;
  int n_ = 0, srsHits_ = 0, refPlanes_ = 0;
};

#endif
